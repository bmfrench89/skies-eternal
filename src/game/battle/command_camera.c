/*
 * command_camera: the "SYSTEM CAMERA" command task and the battle camera's action modes..
 */

#include "guest.h"
#include "battle_camera.h"
#include "battle_object.h"
#include "task.h"
#include "battle_resource.h"
#include "battle_globals.h"
#include "command_camera_work.h"
#include "live_hooks.h"

typedef unsigned char u8;
typedef signed short s16;
typedef unsigned int u32;
typedef signed char s8;
typedef signed int s32;
typedef float f32;
typedef unsigned short u16;

typedef BattleVec3 Vec3;

typedef struct Actor {
    u8 id;
    u8 unknown1[0xEB];
    u32 flagsEC, flagsF0;
} Actor;

typedef struct ActorBody {
    u8 unknown0[0x3C];
    u32 flags3C;
    u8 unknown40[0xC];
    Actor *actor;
} ActorBody;

typedef struct Action {
    u8 unknown0[0x10];
    u32 flags;
    u8 unknown14[4];
    s16 start;
    u8 unknown1A[2];
    s16 end;
    u8 unknown1E[4];
    s16 mode;
} Action;

typedef struct Task {
    u8 unknown0[0x18];
    u8 flags, state;
    u8 unknown1A[0xA];
    BattleCameraBody *body;
} Task;

typedef BattleVec3 BattleCameraChooseOrbitSpeedVec3;

typedef struct BattleCameraChooseOrbitSpeedOwner {
    u8 pad_00[0x24];
    BattleObject *middle_24;
} BattleCameraChooseOrbitSpeedOwner;

typedef struct BattleCameraChooseOrbitSpeedBody {
    u8 pad_00[0x2C];
    BattleCameraChooseOrbitSpeedVec3 direction_2C;
    BattleCameraChooseOrbitSpeedVec3 rotation_38;
    u8 pad_44[0x30];
    GuestPtr owner_74;
    u8 pad_78[0x10];
    f32 amplitude_88;
    BattleCameraChooseOrbitSpeedVec3 first_8C;
    BattleCameraChooseOrbitSpeedVec3 second_98;
    u8 pad_A4[0x30];
    f32 angle_D4;
    f32 speed_D8;
    f32 acceleration_DC;
    u8 pad_E0[0x14];
    BattleCameraChooseOrbitSpeedVec3 goal_F4;
} BattleCameraChooseOrbitSpeedBody;

typedef struct Angles {
    s32 x;
    s32 y;
    s32 z;
} Angles;

typedef struct BattleCameraActionSetupState {
    char pad_00[0x10];
    s32 flags_10;
    char pad_14[0x0E];
    s16 mode_22;
} BattleCameraActionSetupState;

typedef struct BattleCameraActionSetupObject {
    char pad_00[0x20];
    BattleCameraChooseOrbitSpeedVec3 field_20;
    BattleCameraChooseOrbitSpeedVec3 field_2C;
    BattleCameraChooseOrbitSpeedVec3 field_38;
    char pad_44[0x24];
    u32 flags_68;
    char pad_6C[8];
    GuestPtr context_74;
    char pad_78[4];
    s8 indices_7C[8];
    f32 field_84;
    f32 field_88;
    BattleCameraChooseOrbitSpeedVec3 first_8C;
    BattleCameraChooseOrbitSpeedVec3 second_98;
    char pad_A4[0x30];
    f32 field_D4;
    f32 field_D8;
    char pad_DC[0x0C];
    BattleCameraChooseOrbitSpeedVec3 field_E8;
    char pad_F4[0x80];
    s16 field_174;
    GuestPtr state_178;
} BattleCameraActionSetupObject;

typedef struct BattleCameraHighestOfCandidatesObject {
    char pad_00[0x24];
    BattleObject *middle_24;
} BattleCameraHighestOfCandidatesObject;

typedef struct BattleCameraFarthestPairOfCandidatesState {
    u8 index_00;
} BattleCameraFarthestPairOfCandidatesState;

typedef struct BattleCameraFarthestPairOfCandidatesInner {
    char pad_00[0x4C];
    BattleCameraFarthestPairOfCandidatesState *state_4C;
} BattleCameraFarthestPairOfCandidatesInner;

typedef struct BattleCameraActionSwingAroundPointState {
    char pad_00[0x10];
    u32 flags_10;
    f32 value_14;
    s16 start_18;
    s16 end_1C;
} BattleCameraActionSwingAroundPointState;

typedef struct Matrix {
    f32 values[4][4];
} Matrix;

typedef struct {
    s8 id;
    u8 unknown1[3];
    /* Calls consume both the signed selector and its raw byte value. */
    union {
        s8 kind;
        u8 raw;
    } other;
    u8 unknown5;
    s16 type;
    u8 unknown8[0x290];
    u32 value298;
} BattleCameraActionGlideToTargetActor;

typedef struct {
    u8 unknown0[0x10];
    GuestPtr link;
    u8 unknown14[0x38];
    BattleCameraActionGlideToTargetActor *actor;
} Inner;

typedef struct {
    u8 unknown0[0x24];
    Inner *inner;
} Object;

typedef struct {
    u8 unknown0[0x10];
    u32 flags;
    u8 unknown14[4];
    s16 start;
    u8 unknown1a[4];
    s16 wait;
    s16 duration;
    u8 unknown22[2];
} BattleCameraActionGlideToTargetAction;

typedef struct BattleCameraActionFramePairSideOtherState {
    u8 pad_00[0x10];
    u32 flags_10;
    u8 pad_14[4];
    s16 start_18;
} BattleCameraActionFramePairSideOtherState;

typedef struct BattleCameraActionFramePairSideObject {
    u8 pad_00[0x20];
    BattleCameraChooseOrbitSpeedVec3 position_20;
    BattleCameraChooseOrbitSpeedVec3 direction_2C;
    BattleCameraChooseOrbitSpeedVec3 endpoint_38;
    u8 pad_44[0x2C];
    s16 frame_70;
    u8 pad_72[2];
    GuestPtr owner_74;
    u8 pad_78[0x60];
    f32 random_D8;
    u8 pad_DC[4];
    f32 height_E0;
    u8 pad_E4[0x2A];
    s16 state_10E;
    u8 pad_110[0x64];
    union {
        s8 kind;
        u8 raw;
    } first_174;
    union {
        s8 kind;
        u8 raw;
    } second_175;
    u8 pad_176[2];
    GuestPtr state_178;
} BattleCameraActionFramePairSideObject;

typedef struct BattleCameraActionFramePairSideOther {
    u8 pad_00[0x20];
    u8 pad_20[0x50];
    BattleCameraActionFramePairSideOtherState *state_70;
} BattleCameraActionFramePairSideOther;

typedef struct BattleCameraActionOrbitThenCutState {
    char pad_00[0x18];
    s16 start_18;
    char pad_1A[2];
    s16 field_1C;
    s16 field_1E;
    s16 field_20;
} BattleCameraActionOrbitThenCutState;

typedef struct BattleCameraActionOrbitThenCutSourceState {
    s8 first_00;
    char pad_01[3];
    s8 second_04;
    char pad_05[0x17];
    s16 kind_1C;
} BattleCameraActionOrbitThenCutSourceState;

typedef struct BattleCameraActionOrbitThenCutSourceOwner {
    char pad_00[0x4C];
    BattleCameraActionOrbitThenCutSourceState *state_4C;
} BattleCameraActionOrbitThenCutSourceOwner;

typedef struct BattleCameraActionTrackToPartnerResource {
    s8 kind_00;
    u8 pad_01[3];
    s8 kind_04;
    u8 pad_05[0x10B];
    BattleCameraChooseOrbitSpeedVec3 angles_110;
} BattleCameraActionTrackToPartnerResource;

typedef struct BattleCameraActionTrackToPartnerInner {
    u8 pad_00[0x1C];
    BattleCameraChooseOrbitSpeedVec3 position_1C;
    u8 pad_28[0x04];
    u32 angle_2C;
    u8 pad_30[0x1C];
    BattleCameraActionTrackToPartnerResource *resource_4C;
} BattleCameraActionTrackToPartnerInner;

typedef struct BattleCameraActionTrackToPartnerRoot {
    u8 pad_00[0x24];
    BattleCameraActionTrackToPartnerInner *inner_24;
} BattleCameraActionTrackToPartnerRoot;

typedef struct BattleCameraActionTrackToPartnerState {
    u8 pad_00[0x18];
    s16 start_18;
    u8 pad_1A[0x04];
    s16 end_1E;
    s16 count_20;
    u8 pad_22[0x156];
} BattleCameraActionTrackToPartnerState;

typedef struct State {
    char pad_00[0x10];
    u32 flags_10;
    f32 value_14;
    s16 start_18;
    char pad_1A[2];
    s16 end_1C;
    char pad_1E[4];
    s16 kind_22;
} State;

typedef struct Source {
    char pad_00[0x24];
    BattleObject *owner_24;
} Source;

typedef struct BattleCameraActionOrbitResumeState {
    u8 pad_00[0x10];
    u32 flags_10;
    f32 value_14;
    s16 start_18;
    u8 pad_1A[8];
    s16 kind_22;
} BattleCameraActionOrbitResumeState;

typedef struct BattleCameraActionStartTaskInner BattleCameraActionStartTaskInner;
typedef struct BattleCameraActionStartTaskInner {
    char pad_00[0x1C];
    char vector_1C[0x10];
    char pad_2C[0x20];
    struct BattleState *state_4C;
} BattleCameraActionStartTaskInner;

typedef struct BattleCameraActionStartTaskCommand {
    char pad_00[0x1E];
    s16 value_1E;
    s16 value_20;
    s16 type_22;
} BattleCameraActionStartTaskCommand;

typedef struct BattleCameraActionStartTaskTask {
    char pad_00[0x24];
    BattleCameraBody *data_24;
} BattleCameraActionStartTaskTask;

typedef struct BattleCameraHeightOffsetObject {
    char pad_00[0x24];
    BattleObject *inner_24;
} BattleCameraHeightOffsetObject;

typedef struct BattleCameraHeightOffsetTask {
    char pad_00[0x74];
    GuestPtr context_74;
} BattleCameraHeightOffsetTask;

typedef struct BattleCommandAreaEffectTaskState {
    char pad_00[4];
    u8 type_04;
    char pad_05[0x55];
    u8 index_5A;
    char pad_5B[0x91];
    s32 flags_EC;
} BattleCommandAreaEffectTaskState;

typedef struct BattleCommandAreaEffectTaskStateHolder {
    char pad_00[0x4C];
    BattleCommandAreaEffectTaskState *state_4C;
} BattleCommandAreaEffectTaskStateHolder;

typedef struct BattleCommandAreaEffectTaskResource BattleCommandAreaEffectTaskResource;
typedef struct BattleCommandAreaEffectTaskPayload {
    s16 cursor_00;
    s16 values_02[8];
    u8 count_12;
    u8 pad_13;
    s8 index_14;
    char pad_15[3];
    SkiesTask *object_18;
    char pad_1C[4];
    struct BattleCommandAreaEffectTaskResource *resource_20;
} BattleCommandAreaEffectTaskPayload;

typedef struct BattleCommandAreaEffectTaskResource {
    char pad_00[6];
    s16 flags_06;
    char pad_08[8];
    u32 flags_10;
    s16 min_14;
    s16 max_16;
    s16 x_18;
    s16 y_1A;
    char pad_1C[4];
    s16 x_20;
    s16 y_22;
} BattleCommandAreaEffectTaskResource;

typedef struct BattleCommandAreaEffectTaskTask {
    char pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    char pad_1A[0xA];
    BattleCommandAreaEffectTaskPayload *payload_24;
} BattleCommandAreaEffectTaskTask;

typedef struct BattleCommandCharashadowTaskParams {
    u8 pad_00[0x10];
    u32 resource_10;            /* attach flags / render flags */
    s16 ids_14[3];
    u8 pad_1A[2];
    BattleCameraChooseOrbitSpeedVec3 points_1C[3]; /* +0x20 is the staggered height */
    s16 kind_40;
    u8 pad_42[2];
    f32 depth_44;
    BattleCameraChooseOrbitSpeedVec3 scale_48;     /* +0x50 (scale_48.z) is the depth scale */
} BattleCommandCharashadowTaskParams;

typedef struct BattleCommandCharashadowTaskWork {
    f32 depth_00;
    GuestPtr actor_04;
    GuestPtr matrices_08[3];
    u8 slot_14;
    u8 pad_15[3];
    GuestPtr params_18;
} BattleCommandCharashadowTaskWork;

typedef struct BattleCommandCharashadowTaskObject {
    GuestPtr model_00;
    u32 word_04;
    GuestPtr resource_08;
    u32 word_0C;
    GuestPtr handle_10;
    u8 pad_14[8];
    BattleCameraChooseOrbitSpeedVec3 position_1C;
    s32 angle_28[3];
    BattleCameraChooseOrbitSpeedVec3 scale_34;
    u32 word_40;
    u8 output_44;
    u8 pad_45[7];
    void *state_50;             /* the work record, or the actor's battle state */
} BattleCommandCharashadowTaskObject;

typedef struct BattleCommandCharashadowTaskActorState {
    u8 index_00;
    u8 pad_01[0x4F];
    u32 flags_50;
    u8 pad_54[0x98];
    u32 flags_EC;
    u8 pad_F0[0x74];
    f32 limit_164;
    u8 pad_168[0xA0];
    f32 limit_208;
} BattleCommandCharashadowTaskActorState;

typedef struct BattleCommandCharashadowTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0xA];
    BattleCommandCharashadowTaskObject *payload_24;
} BattleCommandCharashadowTaskTask;

typedef struct BattleCommandCharashadowTaskRender {
    u32 words[11];
} BattleCommandCharashadowTaskRender;

typedef struct BattleCommandSetPauseExTaskConfig {
    u8 pad_00[0x14];
    s16 action_14[10];
    s16 slot_28[10];
    s16 frame_3C[10];
} BattleCommandSetPauseExTaskConfig;

typedef struct BattleCommandSetPauseExTaskInner {
    u8 pad_00[6];
    s16 kind_06;
    u8 pad_08[0xE4];
    u32 flags_EC;
    u32 flags_F0;
} BattleCommandSetPauseExTaskInner;

typedef struct BattleCommandSetPauseExTaskRecord {
    u8 pad_00[0x30];
    void *field_30;
} BattleCommandSetPauseExTaskRecord;

typedef struct BattleCommandSetPauseExTaskOuter {
    u8 pad_00[0x10];
    GuestPtr record_10;
    u8 pad_14[0x38];
    BattleCommandSetPauseExTaskInner *inner_4C;
} BattleCommandSetPauseExTaskOuter;

typedef struct BattleCommandSetPauseExTaskObject {
    u8 pad_00[0x24];
    BattleCommandSetPauseExTaskOuter *outer_24;
} BattleCommandSetPauseExTaskObject;

typedef struct BattleCommandSetPauseExTaskData {
    s16 timer_00;
    s16 end_02;
    GuestPtr source_04;
    GuestPtr actor_08;
    GuestPtr inner_0C;
    GuestPtr config_10;
} BattleCommandSetPauseExTaskData;

typedef struct BattleCommandSetPauseExTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandSetPauseExTaskData *data_24;
} BattleCommandSetPauseExTaskTask;

typedef struct BattleCommandSetPauseTaskConfig {
    u8 pad_00[0x14];
    s16 action_14[10];
    s16 frame_28[10];
} BattleCommandSetPauseTaskConfig;

typedef struct BattleCommandCharaBreakTaskEntity {
    u8 index_00;
    char pad_01[0x4F];
    u32 flags_50;
    char pad_54[0x98];
    u32 flags_EC;
    u32 flags_F0;
    char pad_F4[0x70];
    float value_164;
} BattleCommandCharaBreakTaskEntity;

typedef struct BattleCommandCharaBreakTaskMiddle BattleCommandCharaBreakTaskMiddle;
typedef struct BattleCommandCharaBreakTaskMiddle {
    char pad_00[0x4C];
    BattleCommandCharaBreakTaskEntity *entity_4C;
} BattleCommandCharaBreakTaskMiddle;

typedef struct BattleCommandCharaBreakTaskConfig {
    char pad_00[0x10];
    u32 flags_10;
    s16 start_14;
    s16 end_16;
    char pad_18[0x12];
    s16 end_2A;
} BattleCommandCharaBreakTaskConfig;

typedef struct BattleCommandCharaBreakTaskTask {
    char pad_00[0x19];
    u8 state_19;
    char pad_1A[0xA];
    BattleCommandCharaBreakTaskMiddle *middle_24;
} BattleCommandCharaBreakTaskTask;

_Static_assert(__builtin_offsetof(ActorBody, actor) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(Task, body) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleCameraChooseOrbitSpeedBody, amplitude_88) == 0x88, "the camera body keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCameraChooseOrbitSpeedBody, goal_F4) == 0xF4, "the camera body keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCameraChooseOrbitSpeedOwner, middle_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleCameraActionSetupObject, field_174) == 0x174, "the camera body keeps retail offsets");
_Static_assert(sizeof(BattleCameraActionSetupObject) == 0x17C, "the camera body is 0x17C retail bytes");
_Static_assert(sizeof(BattleCameraActionGlideToTargetActor) == 0x29C, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(Inner, actor) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(Object, inner) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleCameraActionFramePairSideObject) == 0x17C, "the camera body is 0x17C retail bytes");
_Static_assert(__builtin_offsetof(BattleCameraActionFramePairSideObject, state_10E) == 0x10E, "the camera body keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCameraActionOrbitThenCutSourceOwner, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCameraActionTrackToPartnerInner, resource_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCameraActionTrackToPartnerRoot, inner_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(Source, owner_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleCameraActionStartTaskInner, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCameraActionStartTaskTask, data_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleCameraHeightOffsetTask, context_74) == 0x74, "the camera body keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCameraHeightOffsetObject, inner_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleCommandAreaEffectTaskPayload, resource_20) == 0x28, "battle_command_rangehit_start stores the params at host +0x28");
_Static_assert(__builtin_offsetof(BattleCommandAreaEffectTaskStateHolder, state_4C) == 0x50, "the battle state is host +0x50");
_Static_assert(sizeof(BattleCommandCharashadowTaskWork) == 0x1C, "the work record is 0x1C retail bytes (battle_command_charashadow_start)");
_Static_assert(__builtin_offsetof(BattleCommandCharashadowTaskWork, params_18) == 0x18, "the work record keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCommandCharashadowTaskParams, kind_40) == 0x40, "the params keep retail offsets");
_Static_assert(__builtin_offsetof(BattleCommandCharashadowTaskParams, scale_48) == 0x48, "params +0x48");
_Static_assert(__builtin_offsetof(BattleCommandCharashadowTaskObject, output_44) == 0x44, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCommandCharashadowTaskObject, state_50) == __builtin_offsetof(BattleObject, state),
               "the work record / state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCommandCharashadowTaskActorState, limit_208) == 0x208, "the battle state keeps retail offsets");
_Static_assert(sizeof(BattleCommandSetPauseExTaskData) == 0x14, "the payload is 0x14 retail bytes (battle_command_set_pause_ex_start)");
_Static_assert(__builtin_offsetof(BattleCommandSetPauseExTaskInner, flags_F0) == 0xF0, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCommandSetPauseExTaskOuter, inner_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCommandSetPauseExTaskObject, outer_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleCommandSetPauseExTaskTask, data_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleCommandSetPauseExTaskData) == 0x14, "battle_command_set_pause_start allocates the payload at 0x14 retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandCharaBreakTaskEntity, value_164) == 0x164, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(BattleCommandCharaBreakTaskMiddle, entity_4C) == 0x50, "the work record is the payload's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCommandCharaBreakTaskTask, middle_24) == 0x28, "slot 0 of the host task header (task.h)");

extern u8 battle_charashadow_counts[];
extern BattleCameraGlobals battle_camera_globals;
extern BattleGlobals battle_state;
extern u8 pad_inputs[];
extern u32 battle_debug_flags;
extern void *battle_debug_root;

extern void battle_match_dispatch_list_nodes(SkiesTask *object, int x, int y, void *field_0C, void *field_180);
extern int battle_match_list_predicate(void *, int, int, int, int, int, void *);
extern void battle_match_dispatch_entries_temporary(BattleCommandSetPauseExTaskObject *object, s16 action, s16 slot, s32 kind, s32 mode, void *arg);
extern void battle_characters_set_fade_near_eye(int, int);
extern void battle_characters_unfade_all(int);
extern void battle_character_unfade(int, int);
extern f32 battle_camera_nearest_candidate_radius(BattleCameraChooseOrbitSpeedVec3 *position, s16 index, BattleCameraChooseOrbitSpeedVec3 *object_position, s8 *result);
extern void battle_camera_copy_state_64(f32 *);
extern void battle_camera_copy_target(f32 *);
extern void battle_camera_copy_eye(f32 *);
extern void battle_camera_vector_step_and_forward(BattleCameraChooseOrbitSpeedVec3 *current, BattleCameraChooseOrbitSpeedVec3 *delta, void *context, f32 y, f32 z);
extern f32 battle_camera_extent_selector_1(BattleCameraChooseOrbitSpeedVec3 *destination, f32 *magnitude);
extern f32 battle_camera_extent_selector_0(BattleCameraChooseOrbitSpeedVec3 *destination, f32 *magnitude);
extern void battle_camera_release_body(int, BattleCameraBody *);
extern void battle_camera_install_body(int, BattleCameraBody *);
extern void battle_area_query_lanes(SkiesTask *context, s8 *indices, s16 count, s16 mode_wide);
extern void battle_pair_distance_transform(int first_index, int second_index, BattleCameraChooseOrbitSpeedVec3 *first_output, BattleCameraChooseOrbitSpeedVec3 *second_output);
extern int battle_character_exists(int value);
extern void battle_grid9_clear_value(u8 index);
extern void battle_character_finish_history_entry(BattleCommandAreaEffectTaskState *state);
extern void battle_character_last_node_position(void *, BattleCameraChooseOrbitSpeedVec3 *);
/* skies: the definition's unused `source` pointer is passed (0), so the floats reach the registers Windows x64 reads them from (the development notes, "Windows x64 numbers argument registers by position") */
extern void battle_character_scaled_position(BattleCameraChooseOrbitSpeedVec3 *, int, void *, f32, f32);
extern s16 battle_selection_pair_resolved(s16 *, s16 *);
extern u8 battle_grid_collect_rectangle(SkiesTask *object, s16 *values, s8 x, s8 y, void *origin, s8 enabled);
extern void *battle_character_record_history_value(void *obj);
extern BattleCameraChooseOrbitSpeedOwner *battle_character_resolve_partner(BattleCameraChooseOrbitSpeedOwner *owner);
extern void battle_object_local_to_world(void *input, void *output, void *object);
extern void battle_character_local_position_to_world(BattleCameraChooseOrbitSpeedVec3 *output, s8 index);
extern void battle_object_prepare_update(SkiesTask *object, s16 x, s16 y, s32 one);
extern int battle_name_classify_six_pairs(void *name);
extern BattleCameraHighestOfCandidatesObject *battle_character_find_by_id_or_first(int index);
extern int battle_character_id_exists(s8 index);
extern void battle_status_window_reset_forward(void);
extern void battle_status_window_set_step_gated(s8, int);
extern void battle_status_window_show_or_hide_gated(s8, int);
extern void battle_model_reference_draw_attached(BattleCommandCharashadowTaskObject *object, int index, void *matrix, void *value0, void *value1, int flag, f32 phase);
extern int battle_render_get_secondary_mode(void);
extern void battle_render_set_secondary_mode(int mode);
extern void battle_command_task_abort_check(Action *, u8 *);
extern BattleCameraActionStartTaskTask *battle_task_node_create_counted(void *handler);
extern void battle_effect_render_context_init(BattleCommandCharashadowTaskRender *render, f32 amount, u32 flags, u8 *output);
extern void battle_effect_attachment_matrix_free(u32 flags, void *owner, u32 index, void **handle);
extern void battle_effect_attachment_matrix_create(u32 flags, void *owner, u32 index, void **handle);
extern void matrix_translate_then_rotate(Matrix *, BattleCameraChooseOrbitSpeedVec3 *, BattleCameraChooseOrbitSpeedVec3 *, int);
extern void battle_random_camera_angle(f32 *value);
extern void battle_vector_subtract(Vec3 *, Vec3 *, Vec3 *);
extern f32 u16_scale_to_float_wrapped(u16 value);
extern int vec3_step_toward_target(BattleCameraChooseOrbitSpeedVec3 *current, BattleCameraChooseOrbitSpeedVec3 *target, BattleCameraChooseOrbitSpeedVec3 *delta);
extern void vec3_scaled_gap_reduce(BattleCameraChooseOrbitSpeedVec3 *first, BattleCameraChooseOrbitSpeedVec3 *second, BattleCameraChooseOrbitSpeedVec3 *output);
extern void battle_vector_copy_words(Vec3 *, Vec3 *);
extern void battle_point_transform_optional(BattleCameraChooseOrbitSpeedVec3 *, BattleCameraChooseOrbitSpeedVec3 *, Matrix *);
extern void battle_camera_offset_with_z_and_rotation(Vec3 *, Vec3 *, Vec3 *, float, float, float);
extern void battle_camera_offset_from_two_points(BattleCameraChooseOrbitSpeedVec3 *, BattleCameraChooseOrbitSpeedVec3 *, BattleCameraChooseOrbitSpeedVec3 *, f32, f32);
extern void arena_allocate_filled(void *result, s32 size, s32 alignment);
extern int battle_resources_ready(void);
extern void battle_mld_file_id_release(int);
extern void battle_mld_add_reference(int);
extern void battle_vector_add(Vec3 *, Vec3 *);
extern void battle_vector_copy(BattleCameraChooseOrbitSpeedVec3 *source, BattleCameraChooseOrbitSpeedVec3 *destination);
extern float battle_distance_3d(Vec3 *, Vec3 *);
extern void direction_angles_from_a_to_b(Vec3 *, Vec3 *, Vec3 *);
extern s32 battle_character_start_action_motion(BattleCommandSetPauseExTaskObject *object, s16 action, s16 slot);
extern void draw_context_pop(int value);
extern int draw_context_push(BattleCommandCharashadowTaskRender *render);
extern void draw_context_init_default(BattleCommandCharashadowTaskRender *render);
extern void deferred_sort_by_distance(void);
extern void deferred_sort_as_nearest(void);
extern void arena_free_list0_clone(void *);
extern void *arena_allocate_tracked(s32 size);
extern int capture_find_or_setup_texture(int value);
extern int game_rand(void);
extern void curve_cubic_bezier(f32, BattleCameraChooseOrbitSpeedVec3 *, BattleCameraChooseOrbitSpeedVec3 *, int);
extern float angle_sine_16bit(int);
extern void render_matrix_invert(Matrix *);
extern void render_texture_select_list(void *resource);

void battle_command_system_camera_task(Task *task);
void battle_camera_choose_orbit_speed(BattleCameraChooseOrbitSpeedBody *body);
void battle_camera_action_setup(BattleCameraActionSetupObject *object);
f32 battle_camera_highest_of_candidates(BattleCameraHighestOfCandidatesObject *object, s8 *indices, BattleCameraChooseOrbitSpeedVec3 *output);
f32 battle_camera_farthest_pair_of_candidates(SkiesTask *object, s8 *indices, BattleCameraChooseOrbitSpeedVec3 *first_output, BattleCameraChooseOrbitSpeedVec3 *second_output);
void battle_camera_action_swing_around_point(BattleCameraBody *object);
void battle_camera_action_swing_to_actor_point(u8 *object);
void battle_camera_action_glide_to_target(BattleCameraBody *body);
void battle_camera_action_frame_pair_side(BattleCameraActionFramePairSideObject *object);
void battle_camera_action_orbit_then_cut(BattleCameraBody *object);
void battle_camera_action_track_to_partner(BattleCameraBody *work);
void battle_camera_action_look_at(BattleCameraBody *object);
void battle_camera_action_orbit_resume(BattleCameraBody *object);
void battle_camera_action_start_task(s32 index, int force_wide);
f32 battle_camera_height_offset(BattleCameraHeightOffsetTask *task);
void battle_command_area_effect_task(BattleCommandAreaEffectTaskTask *task);
void battle_command_charashadow_task(BattleCommandCharashadowTaskTask *task);
void battle_command_set_pause_ex_task(BattleCommandSetPauseExTaskTask *task);
void battle_command_set_pause_task(BattleCommandSetPauseExTaskTask *task);
void battle_command_chara_break_task(BattleCommandCharaBreakTaskTask *task);
void battle_camera_capture_current_and_previous(Vec3* current, Vec3* previous, SkiesTask* source, float value);
int capture_texture_setup_retry(void);
void battle_command_offset_move_task(u8 *task);

/* --- 0x80051264: per-frame handler of the "SYSTEM CAMERA" camera/actor action task --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the 0x17C-byte camera body (allocated by battle_command_system_camera_start
 * and battle_command_sample_start, copied whole into the camera globals) keeps retail layout, as
 * battle_camera_action_glide_to_target and battle_camera_action_swing_to_actor_point read it: its owner task (+0x74) and action params
 * (+0x178, the resource entry's payload or a copy) are guest addresses. The owner's
 * battle object state is its host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * See the comment above the function.
 */

/*
 * Per-frame callback of the camera/actor action task ("SYSTEM CAMERA",
 * spawned by battle_command_system_camera_start): runs the command's mode handler, or a built-in
 * orbit for unlisted modes, until its end frame, then restores the mode
 * and finishes.
 */
void battle_command_system_camera_task(Task *task) {
    BattleCameraBody *body = task->body;
    Actor *actor = ((ActorBody *)TASK_SLOT0((SkiesTask *)HOST(body->owner)))->actor;
    /* Actor flag forces teardown. */
    if (actor->flagsEC & 0x00400000U)
        task->state = 250;
    else
        battle_character_resolve_partner(((SkiesTask *)HOST(body->owner)));
    switch (task->state) {
    case 0:
        /* Debug controls cancel the task (state 3). */
        if (((*(SkiesTask * *)&battle_debug_root) && (((ActorBody *)TASK_SLOT0(*(SkiesTask * *)&battle_debug_root))->flags3C & 0x80)) ||
            (battle_debug_flags & 0x40000000U)) {
            task->state = 3;
            return;
        }
        battle_camera_action_setup(body);
        if ((((Action *)HOST(body->action))->flags & 0x80000000U) && !(*(SkiesTask * *)&battle_debug_root))
            battle_mld_add_reference(1);
        task->state = 1;
        /* fall through */
    case 1:
        battle_characters_unfade_all(0);
        switch (((Action *)HOST(body->action))->mode) {
        case 16:
            if (!(((Action *)HOST(body->action))->flags & 0x10000000U))
                ((void (*)(u8, int))battle_status_window_show_or_hide_gated)(actor->id, 0);
            break;
        }
        if (((Action *)HOST(body->action))->mode == 17) {
            task->state = 2;
            body->saved_mode = ((Action *)HOST(body->action))->mode;
        } else if (actor->flagsF0 & 0x10000000U) {
            task->state = 2;
            switch (((Action *)HOST(body->action))->mode) {
            case 0:
                /* Mode 0 becomes mode 14 half the time. */
                if (game_rand() % 2 == 0 && !(*(SkiesTask * *)&battle_debug_root))
                    ((Action *)HOST(body->action))->mode = 14;
                body->saved_mode = 0;
                break;
            default:
                body->saved_mode = ((Action *)HOST(body->action))->mode;
                break;
            }
        } else
            break;
        body->id_112 = ((Action *)HOST(body->action))->mode;
        /* fall through */
    case 2:
        if (((Action *)HOST(body->action))->start < ((Action *)HOST(body->action))->end &&
            body->frame_70 >= ((Action *)HOST(body->action))->end) {
            task->state = 250;
            return;
        }
        if (body->flags_68 & 0x20000000U) {
            task->state = 250;
            return;
        }
        switch (((Action *)HOST(body->action))->mode) {
        case 7:
        case 8:
        case 9:
        case 18:
            battle_camera_action_look_at(body);
            break;
        case 15:
        case 16:
            battle_camera_action_orbit_resume(body);
            break;
        case 2:
            battle_camera_action_track_to_partner(body);
            break;
        case 1:
            battle_camera_action_glide_to_target(body);
            break;
        case 0:
            battle_camera_action_orbit_then_cut(body);
            break;
        case 14:
            battle_camera_action_frame_pair_side(body);
            break;
        case 10:
        case 11:
            battle_camera_action_swing_around_point(body);
            break;
        case 17:
            battle_camera_action_swing_to_actor_point(body);
            break;
        default:
            actor = ((ActorBody *)TASK_SLOT0((SkiesTask *)HOST(body->owner)))->actor;
            battle_character_resolve_partner(((SkiesTask *)HOST(body->owner)));
            switch (body->phase) {
            case 0:
                if (body->frame_70 < ((Action *)HOST(body->action))->start)
                    break;
                /* Install this body in the primary slot. */
                battle_camera_install_body(1, body);
                body->phase = 1;
                /* fall through */
            case 1: {
                float distance = battle_distance_3d(&body->vector_8C, &body->vector_98);
                battle_camera_offset_with_z_and_rotation(&body->vector_20, &body->vector_8C, &body->vector_98, 0.0f,
                            body->value_D8, 0.5f * (body->distance - distance));
                body->value_D8 += body->value_DC;
                /* Vertical bob: lbl_80348754 = 182.04445 (degrees to binary angle). */
                body->vector_20.y +=
                    body->distance * angle_sine_16bit((int)(182.04445f * body->angle_degrees)) +
                    30.0f;
                if (body->vector_20.y < 3.75f)
                    body->vector_20.y = 3.75f;
                direction_angles_from_a_to_b(&body->vector_2C, &body->vector_38, &body->vector_20);
                battle_characters_set_fade_near_eye(actor->id, -1);
                break;
            }
            }
            break;
        }
        if (body->vector_20.y < 1.0f)
            body->vector_20.y = 1.0f;
        break;
    case 249:
    case 250:
        /* Teardown: restore the command record's mode. */
        ((Action *)HOST(body->action))->mode = body->saved_mode;
        battle_camera_release_body(1, body);
        if ((((Action *)HOST(body->action))->flags & 0x80000000U) && !(*(SkiesTask * *)&battle_debug_root))
            battle_mld_file_id_release(1);
        switch (((Action *)HOST(body->action))->mode) {
        case 17:
            if (actor->flagsF0 & 0x02000000U)
                actor->flagsF0 &= ~0x02000000U;
            break;
        }
        if (body->flags_6C & 0x80000000U)
            arena_free_list0_clone(((Action *)HOST(body->action)));
        task->flags |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    case 3:
        task->flags |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    }
    if (((Action *)HOST(body->action))->start < ((Action *)HOST(body->action))->end && body->frame_70 >= ((Action *)HOST(body->action))->end) {
        task->state = 250;
        return;
    }
    if (body->flags_68 & 0x20000000U) {
        task->state = 250;
        return;
    }
    switch (task->state) {
    case 0:
    case 1:
        break;
    default:
        body->frame_70++;
        break;
    }
    /* Advance the command script. */
    battle_command_task_abort_check(((Action *)HOST(body->action)), &task->state);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8005174C: choose the battle camera orbit speed that best frames the actor pair --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the 0x17C-byte camera body keeps retail layout
 * (battle_command_system_camera_task and battle_camera_action_glide_to_target read it so): its owner task (+0x74) is a guest
 * address, where the decomp's view put a host pointer that moved every later field.
 * The actors' battle objects keep retail offsets below +0x4C and their states at
 * host +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Tries twelve orbit speeds from the body's current one in lbl_80348760 steps,
 * placing the camera for each (orbit around the two points, bob by the angle, floor
 * 3.75) and scoring how well it sees the owner and its partner (battle_camera_nearest_candidate_radius); keeps
 * the best-scoring speed and places the camera with it.
 */

static inline void battle_camera_choose_orbit_speed_place(BattleCameraChooseOrbitSpeedBody *body)
{
    f32 distance = battle_distance_3d(&body->first_8C, &body->second_98);

    battle_camera_offset_with_z_and_rotation(&body->goal_F4, &body->first_8C, &body->second_98, 0.0f, body->speed_D8,
                0.5f * (body->amplitude_88 - distance));
    body->speed_D8 += body->acceleration_DC;
    body->goal_F4.y += body->amplitude_88 * angle_sine_16bit((s32)(182.04445f * body->angle_D4)) + 30.0f;
    if (body->goal_F4.y < 3.75f) {
        body->goal_F4.y = 3.75f;
    }
    direction_angles_from_a_to_b(&body->direction_2C, &body->rotation_38, &body->goal_F4);
}

void battle_camera_choose_orbit_speed(BattleCameraChooseOrbitSpeedBody *body)
{
    s8 result;
    BattleCameraChooseOrbitSpeedOwner *other;
    BattleCameraChooseOrbitSpeedOwner *owner;
    s16 i;
    s16 owner_id;
    s16 other_id;
    f32 speed;
    f32 best_speed;
    f32 best;
    f32 score;

    best = 0.0f;
    speed = body->speed_D8;
    owner = ((BattleCameraChooseOrbitSpeedOwner *)HOST(body->owner_74));
    best_speed = speed;
    other = battle_character_resolve_partner(owner);
    owner_id = owner->middle_24->state->slot;
    other_id = other->middle_24->state->slot;
    for (i = 0; i < 12; i++) {
        body->speed_D8 = speed;
        battle_camera_choose_orbit_speed_place(body);
        score = battle_camera_nearest_candidate_radius(&owner->middle_24->ref.position, owner_id, &body->goal_F4, &result);
        score += battle_camera_nearest_candidate_radius(&other->middle_24->ref.position, other_id, &body->goal_F4, &result);
        if (score >= best) {
            best_speed = speed;
            best = score;
        }
        speed += 10.0f;
    }
    body->speed_D8 = best_speed;
    battle_camera_choose_orbit_speed_place(body);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800519F4: set up a battle camera action from the actor pair --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the 0x17C-byte camera body keeps retail layout (battle_command_system_camera_task and
 * battle_camera_action_glide_to_target read it so, and it is copied whole into the camera globals at +0x88):
 * its owner task (+0x74) and action params (+0x178) are guest addresses, where the
 * decomp's view put host pointers that moved the params past the body. The actors'
 * battle object states are their host pointers at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * By the action's mode (+0x22 of the params): collects the actor (modes 0, 1) or
 * its targets (battle_area_query_lanes, modes 4, 5) and their bounds (battle_camera_farthest_pair_of_candidates,
 * battle_camera_highest_of_candidates); for modes 1, 4, 5 aims the camera between the two points with a
 * random distance; for mode 0 picks one of twelve angles from the height difference
 * to the actor's partner. Sets the camera position (+0x38) and angles (+0xD4,
 * +0xD8).
 */

void battle_camera_action_setup(BattleCameraActionSetupObject *object)
{
    BattleState *inner_state = ((BattleObject *)TASK_SLOT0((SkiesTask *)HOST(object->context_74)))->state;
    s16 angle = 0;
    f32 other_value;

    switch (((BattleCameraActionSetupState *)HOST(object->state_178))->mode_22) {
    case 0: case 1: {
        int i;
        for (i = 0; i < 8; i++) object->indices_7C[i] = -1;
        object->indices_7C[0] = inner_state->secondary_04_unsigned;
        object->field_88 = battle_camera_farthest_pair_of_candidates(((SkiesTask *)HOST(object->context_74)), object->indices_7C,
                                     &object->first_8C, &object->second_98);
        break;
    }
    case 4:
        battle_area_query_lanes(((SkiesTask *)HOST(object->context_74)), object->indices_7C, 1, 0);
        object->field_88 = battle_camera_farthest_pair_of_candidates(((SkiesTask *)HOST(object->context_74)), object->indices_7C,
                                     &object->first_8C, &object->second_98);
        break;
    case 5:
        battle_area_query_lanes(((SkiesTask *)HOST(object->context_74)), object->indices_7C, 3, 0);
        object->field_88 = battle_camera_farthest_pair_of_candidates(((SkiesTask *)HOST(object->context_74)), object->indices_7C,
                                     &object->first_8C, &object->second_98);
        break;
    }

    switch (((BattleCameraActionSetupState *)HOST(object->state_178))->mode_22) {
    case 0: case 1: case 4: case 5:
        object->field_88 += 0.6f * object->field_88 + 22.5f;
        battle_camera_highest_of_candidates(((SkiesTask *)HOST(object->context_74)), object->indices_7C, &object->field_E8);
        break;
    }

    switch (((BattleCameraActionSetupState *)HOST(object->state_178))->mode_22) {
    case 1: case 4: case 5: {
        Angles angles;
        BattleCameraChooseOrbitSpeedVec3 first;
        vec3_scaled_gap_reduce(&object->first_8C, &object->second_98, &object->field_38);
        battle_vector_copy(&object->second_98, &first);
        first.y = object->field_E8.y;
        direction_angles_from_a_to_b(&angles, &object->field_38, &first);
        object->field_D4 = (f32)(360.0 * (double)(s32)(u16)angles.x / 65536.0);
        object->field_D4 *= 0.5f;
        object->field_D8 = 45.0f * (f32)(game_rand() % 7) + 45.0f;
        break;
    }
    case 0: {
        BattleState *other_state =
            ((BattleObject *)TASK_SLOT0(((SkiesTask * (*)(u8))battle_character_find_by_id_or_first)(inner_state->secondary_04_unsigned)))->state;
        f32 other_height = other_state->height;
        f32 own_height = inner_state->height;
        f32 difference = own_height - other_height;
        other_value = other_height;
        if (difference < 0.0f) difference = -1.0f * difference;
        if (difference < 3.75f) {
            other_value *= 0.5f;
            angle = (s16)(game_rand() % 4 + 8);
        } else if (own_height > other_height) {
            angle = (s16)(game_rand() % 2 + 4);
        } else {
            angle = (s16)(game_rand() % 2 + 2);
        }
        switch (angle) {
        case 0: case 4: case 8:
            object->field_D8 = 200.0f;
            break;
        case 1: case 5: case 9:
            object->field_D8 = 160.0f;
            break;
        case 2: case 6: case 10:
            object->field_D8 = 20.0f;
            break;
        case 3: case 7: case 11:
            object->field_D8 = 340.0f;
            break;
        }
        break;
    }
    }

    switch (((BattleCameraActionSetupState *)HOST(object->state_178))->mode_22) {
    case 1: case 4: case 5: {
        BattleCameraChooseOrbitSpeedVec3 first, second;
        battle_vector_copy(&object->first_8C, &first);
        first.y = inner_state->height;
        battle_vector_copy(&object->second_98, &second);
        second.y = object->field_E8.y;
        vec3_scaled_gap_reduce(&first, &second, &object->field_38);
        object->field_38.y *= 0.5f;
        break;
    }
    case 0: {
        BattleCameraChooseOrbitSpeedVec3 first, second;
        battle_vector_copy(&object->first_8C, &first);
        first.y = inner_state->height;
        battle_vector_copy(&object->second_98, &second);
        second.y = other_value;
        vec3_scaled_gap_reduce(&first, &second, &object->field_38);
        break;
    }
    }

    switch (((BattleCameraActionSetupState *)HOST(object->state_178))->mode_22) {
    case 0: {
        Angles angles;
        switch (angle) {
        case 0: case 1: case 6: case 7:
            direction_angles_from_a_to_b(&angles, &object->field_38, &object->field_E8);
            break;
        default:
            direction_angles_from_a_to_b(&angles, &object->field_E8, &object->field_38);
            break;
        }
        object->field_D4 = (f32)(360.0 * (double)(s32)(u16)angles.x / 65536.0);
        break;
    }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80051EC8: take the highest point among an object and listed candidates --- */

/*
 * battle_camera_highest_of_candidates: take the highest point among an object and listed candidates.
 *
 * Game: copies the start object's vector and height and replaces them by any of up to eight listed
 *   candidates that is higher.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the outputs.
 * Confirmed: read from the decompiled source; not traced in a run
 */
f32 battle_camera_highest_of_candidates(BattleCameraHighestOfCandidatesObject *object, s8 *indices, BattleCameraChooseOrbitSpeedVec3 *output)
{
    BattleObject *middle = object->middle_24;
    BattleState *state = middle->state;
    f32 value;
    f32 maximum = state->height;
    s16 i;

    battle_vector_copy(&middle->ref.position, output);
    output->y = maximum;

    i = 0;
    while (i < 8) {
        BattleCameraHighestOfCandidatesObject *candidate;

        if (indices[i] < 0) {
            break;
        }

        candidate = battle_character_find_by_id_or_first(indices[i]);
        if (candidate != 0) {
            BattleState *candidate_state = candidate->middle_24->state;

            value = candidate_state->height;
            if (maximum < value) {
                maximum = value;
                battle_vector_copy(&candidate->middle_24->ref.position, output);
                output->y = value;
            }
        }

        i++;
    }

    return maximum;
}

/* --- 0x80051FA0: find the farthest point pair among listed candidates --- */

/*
 * battle_camera_farthest_pair_of_candidates: find the farthest point pair among listed candidates.
 *
 * Game: walks up to eight indices, measures each pair and keeps the widest.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the outputs.
 * Confirmed: read from the decompiled source; not traced in a run
 */
f32 battle_camera_farthest_pair_of_candidates(SkiesTask *object, s8 *indices,
                BattleCameraChooseOrbitSpeedVec3 *first_output, BattleCameraChooseOrbitSpeedVec3 *second_output)
{
    BattleCameraFarthestPairOfCandidatesInner *inner = ((BattleCameraFarthestPairOfCandidatesInner *)TASK_SLOT0(object));
    s16 i;
    BattleCameraFarthestPairOfCandidatesState *state = inner->state_4C;
    f32 maximum = 0.0f;
    BattleCameraChooseOrbitSpeedVec3 first;
    BattleCameraChooseOrbitSpeedVec3 second;

    i = 0;
    while (i < 8) {
        if (indices[i] < 0) {
            break;
        }

        battle_pair_distance_transform(state->index_00, indices[i], &first, &second);
        {
            f32 distance = battle_distance_3d(&first.x, &second.x);
            if (distance > maximum) {
                maximum = distance;
                battle_vector_copy(&first, first_output);
                battle_vector_copy(&second, second_output);
            }
        }
        i++;
    }

    return maximum;
}

/* --- 0x80052058: battle camera action modes 10/11: swing the camera around a point --- */

/*
 * Departure from the decomp: the 0x17C-byte camera body keeps retail layout
 * (battle_command_system_camera_task and battle_camera_action_glide_to_target read it so): its owner task (+0x74) and action
 * params (+0x178) are guest addresses, where the decomp's view put host pointers
 * that grew the body to 0x188; it is published whole into the camera globals at
 * +0x88, which keep the retail 0x17C body there.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Refreshes the owner's partner (battle_character_resolve_partner). From the action's start frame takes
 * the primary camera (battle_camera_install_body), sets the swing centre and radius (battle_camera_extent_selector_1
 * for params flag 0x800, else battle_camera_extent_selector_0) and the angle speed (params value, zero,
 * or random with flag 0x04000000); each frame swings the camera (battle_camera_vector_step_and_forward),
 * accelerating for flag 0x20000000, and publishes the body to the camera globals
 * (+0x88).
 */

void battle_camera_action_swing_around_point(BattleCameraBody *object) {
    battle_character_resolve_partner(((void *)HOST(object->owner)));

    switch (object->phase) {
    case 0:
        object->phase = 1;
    case 1:
        if (object->frame_70 < ((BattleCameraActionSwingAroundPointState *)HOST(object->action))->start_18) {
            return;
        }

        battle_camera_install_body(1, object);
        if (((BattleCameraActionSwingAroundPointState *)HOST(object->action))->flags_10 & 0x00000800) {
            battle_camera_extent_selector_1(&object->vector_38, &object->distance);
        } else {
            battle_camera_extent_selector_0(&object->vector_38, &object->distance);
        }
        object->phase = 2;

        if (((BattleCameraActionSwingAroundPointState *)HOST(object->action))->flags_10 & 0x20000000) {
            if (((BattleCameraActionSwingAroundPointState *)HOST(object->action))->flags_10 & 0x04000000) {
                battle_random_camera_angle(&object->value_D8);
            } else {
                object->value_D8 = 0.0f;
            }
        } else if (((BattleCameraActionSwingAroundPointState *)HOST(object->action))->flags_10 & 0x04000000) {
            battle_random_camera_angle(&object->value_D8);
        } else {
            object->value_D8 = ((BattleCameraActionSwingAroundPointState *)HOST(object->action))->value_14;
        }
    case 2:
        battle_camera_vector_step_and_forward(&object->vector_20, &object->vector_38, &object->vector_2C,
                    object->distance, object->value_D8);
        if (((BattleCameraActionSwingAroundPointState *)HOST(object->action))->flags_10 & 0x20000000) {
            object->value_D8 += 1.0f;
        }

        battle_camera_globals.body = *object;
        return;
    default:
        return;
    }
}

/* --- 0x800521C4: battle camera action mode 17: swing from the current view to the actor's camera point --- */

/*
 * Departure from the decomp: the camera body keeps retail
 * layout (it is copied whole into the camera globals), so its owner task (+0x74)
 * and action params (+0x178) words are guest addresses where the decomp reads raw
 * 8-byte pointers. The owner's slot 0 is at host +0x28 (task.h) and its battle
 * object's state is the host pointer at +0x50 (battle_object.h), where the decomp
 * reads raw retail +0x24 and +0x4C.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * Phase 0, from the action's start frame, takes the primary camera (battle_camera_install_body),
 * reads the current view and the actor's camera point (battle_character_scaled_position, battle_character_last_node_position).
 * When they already match it settles for 5 frames (phase 2); otherwise phase 1
 * swings both camera points along two curves (battle_camera_offset_from_two_points, curve_cubic_bezier) over 15
 * frames, sets the turn value (+0xDC) by the side of the actor the camera ends on,
 * and clears the actor's flag 0x02000000. Phases 2 and 3 follow the actor's camera
 * point. Each frame it refreshes the actor's id slot (battle_characters_set_fade_near_eye).
 */

void battle_camera_action_swing_to_actor_point(u8 *object) {
    u8 *context;
    u8 *resource;
    context = (u8 *)HOST(*(GuestPtr *)(object + 0x74));
    resource = (u8 *)BATTLE_OBJECT_STATE(((SkiesTask *)context)->slots[0]);

    switch (*(s16 *)(object + 0x10E)) {
    case 0:
        if (*(s16 *)(object + 0x70) < *(s16 *)(((u8 *)HOST(*(GuestPtr *)(object + 0x178))) + 0x18)) {
            goto state_one_check;
        }

        battle_camera_install_body(1, object);
        battle_camera_copy_eye((f32 *)(object + 0x20));
        battle_camera_copy_target((f32 *)(object + 0x38));
        battle_camera_copy_state_64((f32 *)(object + 0x2C));
        battle_vector_copy((BattleCameraChooseOrbitSpeedVec3 *)(object + 0x20), (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x8C));
        battle_vector_copy((BattleCameraChooseOrbitSpeedVec3 *)(object + 0x20), (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x114));
        battle_character_scaled_position((BattleCameraChooseOrbitSpeedVec3 *)(object + 0x98),
                    *(signed char *)BATTLE_OBJECT_STATE(((SkiesTask *)context)->slots[0]), 0,
                    0.0f, 0.0f);
        battle_character_last_node_position(context, (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x100));

        {
            u8 *point = object;
            s16 index = 0;

            for (; index < 3; index++) {
                if (*(f32 *)(point + 0x20) != *(f32 *)(point + 0x98) ||
                    *(f32 *)(point + 0x38) != *(f32 *)(point + 0x100)) {
                    break;
                }
                point += 4;
            }

            if (index == 3) {
                *(f32 *)(object + 0xD8) = 0.0f;
                *(s16 *)(object + 0x10E) = 2;
                *(s16 *)(object + 0x10C) = 5;
                goto state_zero_finish;
            }
        }

        *(s16 *)(object + 0x10E) = 1;
        battle_vector_copy((BattleCameraChooseOrbitSpeedVec3 *)(object + 0x98), (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x138));
        battle_camera_offset_from_two_points((BattleCameraChooseOrbitSpeedVec3 *)(object + 0x120), (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x8C),
                    (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x98), 0.0f, 60.0f);
        battle_camera_offset_from_two_points((BattleCameraChooseOrbitSpeedVec3 *)(object + 0x12C), (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x8C),
                    (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x98), 0.0f, 120.0f);
        battle_vector_copy((BattleCameraChooseOrbitSpeedVec3 *)(object + 0x38), (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x8C));
        battle_vector_copy((BattleCameraChooseOrbitSpeedVec3 *)(object + 0x38), (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x144));
        battle_vector_copy((BattleCameraChooseOrbitSpeedVec3 *)(object + 0x100), (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x168));
        battle_camera_offset_from_two_points((BattleCameraChooseOrbitSpeedVec3 *)(object + 0x150), (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x8C),
                    (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x100), 0.0f, 60.0f);
        battle_camera_offset_from_two_points((BattleCameraChooseOrbitSpeedVec3 *)(object + 0x15C), (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x8C),
                    (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x100), 0.0f, 120.0f);
        *(s16 *)(object + 0x10C) = 15;
        *(s16 *)(((u8 *)HOST(*(GuestPtr *)(object + 0x178))) + 0x20) = 15;
    state_zero_finish:
        if ((*(u32 *)(((u8 *)HOST(*(GuestPtr *)(object + 0x178))) + 0x10) & 0x10000000) == 0) {
            battle_status_window_reset_forward();
        }
        *(f32 *)(object + 0xD8) = 0.0f;

    state_one_check:
        if (*(s16 *)(object + 0x10E) != 1) {
            goto dispatch_end;
        }

    case 1:
        if (*(s16 *)(object + 0x10C) != 0) {
            curve_cubic_bezier(*(f32 *)(object + 0xD8), (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x144), (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x38),
                        0);
            curve_cubic_bezier(*(f32 *)(object + 0xD8), (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x114), (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x20),
                        0);
            *(f32 *)(object + 0xD8) += 0.06666667f;
            *(s16 *)(object + 0x10C) -= 1;
            goto state_one_finish;
        }

        {
            Matrix local;
            BattleCameraChooseOrbitSpeedVec3 result;
            u8 *resource_owner = (u8 *)((SkiesTask *)context)->slots[0];

            matrix_translate_then_rotate(&local, (BattleCameraChooseOrbitSpeedVec3 *)(resource_owner + 0x1C),
                        (BattleCameraChooseOrbitSpeedVec3 *)(resource_owner + 0x28), 0);
            render_matrix_invert(&local);
            battle_point_transform_optional((BattleCameraChooseOrbitSpeedVec3 *)(object + 0x20), &result, &local);
            if (result.x >= 0.0f) {
                *(f32 *)(object + 0xDC) = -2.0f;
            } else {
                *(f32 *)(object + 0xDC) = 2.0f;
            }
            battle_vector_copy((BattleCameraChooseOrbitSpeedVec3 *)(object + 0x98), (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x20));
            battle_vector_copy((BattleCameraChooseOrbitSpeedVec3 *)(object + 0x100), (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x38));
            *(f32 *)(object + 0xD8) = 0.0f;
            *(u32 *)(resource + 0xF0) &= ~0x02000000U;
            *(s16 *)(object + 0x10E) = 3;
        }

    state_one_finish:
        direction_angles_from_a_to_b((BattleCameraChooseOrbitSpeedVec3 *)(object + 0x2C), (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x38),
                    (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x20));
        battle_status_window_reset_forward();
        goto dispatch_end;

    case 2:
        battle_status_window_reset_forward();
        if (*(s16 *)(object + 0x10C) != 0) {
            battle_character_scaled_position((BattleCameraChooseOrbitSpeedVec3 *)(object + 0x20),
                        *(signed char *)BATTLE_OBJECT_STATE(((SkiesTask *)context)->slots[0]), 0,
                        *(f32 *)(object + 0xD8), 0.0f);
            battle_character_last_node_position(context, (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x38));
            direction_angles_from_a_to_b((BattleCameraChooseOrbitSpeedVec3 *)(object + 0x2C), (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x38),
                        (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x20));
            *(s16 *)(object + 0x10C) -= 1;
            goto dispatch_end;
        }
        *(u32 *)(resource + 0xF0) &= ~0x02000000U;
        *(s16 *)(object + 0x10E) = 3;

    case 3:
        battle_character_scaled_position((BattleCameraChooseOrbitSpeedVec3 *)(object + 0x20),
                    *(signed char *)BATTLE_OBJECT_STATE(((SkiesTask *)context)->slots[0]), 0,
                    *(f32 *)(object + 0xD8), 0.0f);
        battle_character_last_node_position(context, (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x38));
        direction_angles_from_a_to_b((BattleCameraChooseOrbitSpeedVec3 *)(object + 0x2C), (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x38),
                    (BattleCameraChooseOrbitSpeedVec3 *)(object + 0x20));
        goto dispatch_end;
    }

dispatch_end:
    battle_characters_set_fade_near_eye(*(u8 *)(resource + 0x00), -1);
}

/* --- 0x8005259C: battle camera action mode 1: glide from the actor's camera point to the target view --- */

#define OWNER(body) ((Object *)HOST((body)->owner))

#define ACTION(body) ((BattleCameraActionGlideToTargetAction *)HOST((body)->action))

/*
 * Departure from the decomp: the 0x17C-byte camera body keeps
 * retail layout (it is copied whole into the camera globals battle_camera_globals + 0x88),
 * so its owner task (+0x74) and action params (+0x178) words are guest addresses.
 * The owner's battle object keeps its model reference in retail layout
 * (battle_object.h): its handle (+0x10) is a guest address of a host registry node
 * whose resource entry table (retail +0x30) is at host +0x38; the 0x29C battle
 * state keeps retail layout, so its match list (+0x298) is a guest address, passed
 * to the match call battle_match_list_predicate as a host pointer (its last parameter is a pointer
 * on the host).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Treats a type-4 actor whose match list has entry 42/3 (battle_match_list_predicate) as special.
 * Phase 0, from the action's start frame, takes the primary camera (battle_camera_install_body,
 * keeping the global body when battle_selection_pair_resolved reports a hold and the actor is not
 * special), sets the target view, places the camera at the actor's camera point
 * (battle_character_scaled_position, battle_character_last_node_position) and computes per-frame steps over the action's
 * duration. Phase 1 waits `wait` frames hiding the actor's partner, then phase 2
 * shows them and steps the camera toward the target. Each frame it publishes the
 * body to the camera globals (battle_camera_globals + 0x88), or, during a hold, takes the
 * globals' view.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline int special_type(int type_wide) {
    s16 type = (s16)type_wide; /* skies: narrowed on entry, as on PowerPC */
    switch (type) {
    case 4:
    case 5:
    case 9:
    case 10:
        return 1;
    default:
        return 0;
    }
}
void battle_camera_action_glide_to_target(BattleCameraBody *body) {
    Object *object = OWNER(body);
    BattleCameraActionGlideToTargetActor *actor = object->inner->actor;
    int special = 0;
    s16 first, second;
    BattleCameraBody saved;
    battle_character_resolve_partner(object);
    if (actor->type == 4 && battle_match_list_predicate(((BattleResourceNode *)HOST(object->inner->link))->table_38, 4,
                                        0, 42, 3, 2, HOST(actor->value298)))
        special = 1;
    switch (body->phase) {
    case 0:
        if (body->frame_70 < ACTION(body)->start)
            break;
        if (battle_selection_pair_resolved(&first, &second) && !special) {
            saved = battle_camera_globals.body;
            battle_camera_install_body(1, body);
            battle_camera_globals.body = saved;
        } else
            battle_camera_install_body(1, body);
        battle_camera_choose_orbit_speed(body);
        battle_vector_copy(&body->vector_38, &body->vector_100);
        object = OWNER(body);
        battle_character_scaled_position(&body->vector_20, object->inner->actor->id, 0, 0.0f,
                    0.0f);
        battle_character_last_node_position(object, &body->vector_38);
        if (ACTION(body)->duration) {
            battle_vector_subtract(&body->vector_20, &body->vector_F4, &body->vector_A4);
            body->vector_A4.x /= ACTION(body)->duration;
            body->vector_A4.y /= ACTION(body)->duration;
            body->vector_A4.z /= ACTION(body)->duration;
            battle_vector_subtract(&body->vector_38, &body->vector_100, &body->vector_B0);
            body->vector_B0.x /= ACTION(body)->duration;
            body->vector_B0.y /= ACTION(body)->duration;
            body->vector_B0.z /= ACTION(body)->duration;
        } else {
            battle_vector_copy(&body->vector_F4, &body->vector_20);
            battle_vector_copy(&body->vector_100, &body->vector_38);
        }
        direction_angles_from_a_to_b(&body->vector_2C, &body->vector_38, &body->vector_20);
        body->countdown_10C = ACTION(body)->wait;
        ((void (*)(int, int))battle_characters_set_fade_near_eye)(actor->id, -1);
        body->phase = 1;
    case 1:
        if (body->countdown_10C) {
            body->countdown_10C--;
            ((void (*)(int, int))battle_characters_set_fade_near_eye)(actor->id, -1);
            battle_character_unfade(actor->id, 0);
            battle_status_window_show_or_hide_gated(actor->id, 0);
        } else {
            body->countdown_10C = ACTION(body)->duration;
            ((void (*)(int, int))battle_characters_set_fade_near_eye)(actor->id, actor->other.raw);
            battle_character_unfade(actor->id, 0);
            battle_character_unfade(actor->other.kind, 0);
            body->phase = 2;
            if (special_type(actor->type))
                battle_status_window_show_or_hide_gated(actor->id, 1);
            battle_status_window_set_step_gated(actor->id, 1);
        }
        break;
    case 2:
        if (body->countdown_10C) {
            ((void (*)(int, int))battle_characters_set_fade_near_eye)(actor->id, actor->other.raw);
            battle_character_unfade(actor->id, 0);
            battle_character_unfade(actor->other.kind, 1);
            battle_vector_add(&body->vector_A4, &body->vector_20);
            battle_vector_add(&body->vector_B0, &body->vector_38);
            direction_angles_from_a_to_b(&body->vector_2C, &body->vector_38, &body->vector_20);
            body->countdown_10C--;
        } else {
            ((void (*)(int, int))battle_characters_set_fade_near_eye)(actor->id, actor->other.raw);
            battle_character_unfade(actor->id, 0);
            battle_character_unfade(actor->other.kind, 1);
            if (!(ACTION(body)->flags & 0x10000000) && special_type(actor->type))
                battle_status_window_show_or_hide_gated(actor->other.kind, 1);
        }
        break;
    }
    if (battle_selection_pair_resolved(&first, &second) && !special) {
        battle_vector_copy(&battle_camera_globals.body.vector_20, &body->vector_20);
        battle_vector_copy(&battle_camera_globals.body.vector_38, &body->vector_38);
        battle_vector_copy_words(&battle_camera_globals.body.vector_2C, &body->vector_2C);
    } else
        battle_camera_globals.body = *body;
}

/* --- 0x80052B24: battle camera action mode 14: frame the actor pair from the side --- */

/*
 * Departure from the decomp: the 0x17C-byte camera body keeps retail layout
 * (battle_command_system_camera_task and battle_camera_action_glide_to_target read it so): its owner task (+0x74) and action
 * params (+0x178) are guest addresses, where the decomp's view put host pointers
 * that moved every later field. The actors' battle objects keep retail offsets
 * below +0x4C and their states at host +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Ends (state 3) when either actor of the pair leaves (battle_character_exists). From the
 * action's start frame records the pair, takes the primary camera with a random
 * side distance and focuses the pair; then places the camera beside the line
 * between them (battle_pair_distance_transform, battle_camera_offset_with_z_and_rotation), raising it over any third actor in view
 * (battle_camera_nearest_candidate_radius) and aiming it between them.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

void battle_camera_action_frame_pair_side(BattleCameraActionFramePairSideObject *object) {
    BattleState *data = ((BattleObject *)TASK_SLOT0((SkiesTask *)HOST(object->owner_74)))->state;
    BattleCameraChooseOrbitSpeedVec3 first;
    BattleCameraChooseOrbitSpeedVec3 second;
    BattleCameraChooseOrbitSpeedVec3 delta;
    BattleCameraChooseOrbitSpeedVec3 first_result;
    BattleCameraChooseOrbitSpeedVec3 second_result;
    f32 distance;
    f32 first_height;
    f32 second_height;
    s8 result1, result2;

    battle_character_resolve_partner(((SkiesTask *)HOST(object->owner_74)));

    if (object->state_10E != 0 && (battle_character_exists(object->first_174.kind) == 0 ||
                                   battle_character_exists(object->second_175.kind) == 0)) {
        object->state_10E = 3;
    }

    switch (object->state_10E) {
    case 0:
        if (object->frame_70 >= ((BattleCameraActionFramePairSideOtherState *)HOST(object->state_178))->start_18) {
            object->first_174.raw = data->slot_unsigned;
            object->second_175.raw = data->secondary_04_unsigned;
            battle_camera_install_body(1, object);
            object->random_D8 = 90.0f * (f32)(game_rand() % 4) + 45.0f;
            ((void (*)(int, int))battle_characters_set_fade_near_eye)(data->slot_unsigned, data->secondary_04_unsigned);
            if ((((BattleCameraActionFramePairSideOtherState *)HOST(object->state_178))->flags_10 & 0x10000000U) == 0) {
                ((void (*)(u8, int))battle_status_window_set_step_gated)((u8)object->first_174.raw, 1);
                ((void (*)(u8, int))battle_status_window_show_or_hide_gated)((u8)object->first_174.raw, 1);
                ((void (*)(u8, int))battle_status_window_show_or_hide_gated)((u8)object->second_175.raw, 1);
            }
            object->state_10E = 1;
        } else {
            ((void (*)(u8, int))battle_status_window_show_or_hide_gated)((u8)object->first_174.raw, 0);
            ((void (*)(u8, int))battle_status_window_show_or_hide_gated)((u8)object->second_175.raw, 0);
            break;
        }

    case 1:
    case 2: {

        battle_character_local_position_to_world(&first, object->first_174.kind);
        ((void (*)(u8, u8, BattleCameraChooseOrbitSpeedVec3 *, BattleCameraChooseOrbitSpeedVec3 *))battle_pair_distance_transform)(object->first_174.raw, object->second_175.raw, &first, &second);
        distance = battle_distance_3d(&first.x, &second.x);
        battle_camera_offset_with_z_and_rotation(&object->position_20, &first, &second, 0.0f,
                    object->random_D8, 0.4f * distance + 15.0f);

        switch (object->state_10E) {
        case 1: {
            s8 second_index, first_index;
            first_index = object->first_174.kind;
            second_index = object->second_175.kind;
            battle_character_local_position_to_world(&first_result, first_index);
            battle_camera_nearest_candidate_radius(&first_result, first_index, &object->position_20, &result1);
            if ((s8)result1 >= 0 && (s8)result1 != second_index) {
                SkiesTask *owner = battle_character_find_by_id_or_first((u8)result1);
                BattleState *other = ((BattleObject *)TASK_SLOT0(owner))->state;

                battle_vector_copy((BattleCameraChooseOrbitSpeedVec3 *)((u8 *)((BattleObject *)TASK_SLOT0(owner)) + 0x1C), &first_result);
                first_height = other->height;
                first_result.y = first_height;
            } else {
                first_height = 0.0f;
            }

            second_index = object->second_175.kind;
            first_index = object->first_174.kind;
            battle_character_local_position_to_world(&second_result, second_index);
            battle_camera_nearest_candidate_radius(&second_result, second_index, &object->position_20, &result2);
            if ((s8)result2 >= 0 && (s8)result2 != first_index) {
                SkiesTask *owner = battle_character_find_by_id_or_first((u8)result2);
                BattleState *other = ((BattleObject *)TASK_SLOT0(owner))->state;

                battle_vector_copy((BattleCameraChooseOrbitSpeedVec3 *)((u8 *)((BattleObject *)TASK_SLOT0(owner)) + 0x1C), &second_result);
                second_height = other->height;
                second_result.y = second_height;
            } else {
                second_height = 0.0f;
            }

            if (first_height >= second_height)
                object->height_E0 = first_height;
            else
                object->height_E0 = second_height;
            object->state_10E = 2;
            break;
        }
        }

        object->position_20.y += object->height_E0;
        object->position_20.y +=
            15.0f * (distance / 72.0f) + 7.5f;
        vec3_scaled_gap_reduce(&first, &second, &delta);
        battle_character_last_node_position(battle_character_find_by_id_or_first(object->first_174.raw), &first);
        battle_character_last_node_position(battle_character_find_by_id_or_first(object->second_175.raw), &second);
        vec3_scaled_gap_reduce(&first, &second, &object->endpoint_38);
        object->endpoint_38.x = delta.x;
        object->endpoint_38.z = delta.z;
        direction_angles_from_a_to_b(&object->direction_2C, &object->endpoint_38, &object->position_20);
    }

    case 3:
        battle_characters_unfade_all(0);
        ((void (*)(int, int))battle_characters_set_fade_near_eye)(data->slot_unsigned, data->secondary_04_unsigned);
        break;
    }
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x80052ECC: battle camera action mode 0: orbit in, then cut to the actor pair --- */

/*
 * Departure from the decomp: the 0x17C-byte camera body keeps retail layout
 * (battle_command_system_camera_task and battle_camera_action_glide_to_target read it so): its owner task (+0x74) and action
 * params (+0x178) are guest addresses, where the decomp's view put host pointers
 * that moved every later field. The actors' battle object states are their host
 * pointers at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Ends (state 3) when either actor of the pair leaves (battle_character_exists). From the
 * action's start frame records the pair, takes the primary camera and computes the
 * orbit point; it starts from the current camera (kind 6) or the actor's camera
 * point (battle_character_scaled_position, battle_character_last_node_position) and steps toward the orbit over the action's
 * count after a delay, focusing the actor, then the pair (battle_characters_set_fade_near_eye, battle_status_window_show_or_hide_gated,
 * battle_status_window_set_step_gated).
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
void battle_camera_action_orbit_then_cut(BattleCameraBody *object) {
    BattleCameraActionOrbitThenCutSourceState *source_state = ((BattleCameraActionOrbitThenCutSourceOwner *)TASK_SLOT0((SkiesTask *)HOST(object->owner)))->state_4C;

    battle_character_resolve_partner(((SkiesTask *)HOST(object->owner)));

    if (object->phase != 0) {
        if (!battle_character_exists(object->kind_174) || !battle_character_exists(object->kind_175)) {
            object->phase = 3;
        }
    }

    switch (object->phase) {
    case 0:
        if (object->frame_70 < ((BattleCameraActionOrbitThenCutState *)HOST(object->action))->start_18) {
            goto function_end;
        }

        object->kind_174 = source_state->first_00;
        object->kind_175 = source_state->second_04;
        battle_camera_install_body(1, object);
        {
            f32 distance = battle_distance_3d(&object->vector_8C.x, &object->vector_98.x);
            battle_camera_offset_with_z_and_rotation(&object->vector_F4, &object->vector_8C, &object->vector_98,
                        0.0f, object->value_D8,
                        0.5f * (object->distance - distance));
        }
        object->value_D8 += object->value_DC;
        object->vector_F4.y +=
            object->distance * angle_sine_16bit((int)(182.04445f * object->angle_degrees)) +
            30.0f;
        if (object->vector_F4.y < 3.75f) {
            object->vector_F4.y = 3.75f;
        }
        direction_angles_from_a_to_b(&object->vector_2C, &object->vector_38, &object->vector_F4);
        battle_vector_copy(&object->vector_38, &object->vector_100);

        if (source_state->kind_1C == 6) {
            battle_camera_copy_eye(&object->vector_20);
            battle_camera_copy_target(&object->vector_38);
            if (((BattleCameraActionOrbitThenCutState *)HOST(object->action))->field_20 != 0) {
                battle_vector_subtract(&object->vector_20, &object->vector_F4, &object->vector_A4);
                object->vector_A4.x /= ((BattleCameraActionOrbitThenCutState *)HOST(object->action))->field_20;
                object->vector_A4.y /= ((BattleCameraActionOrbitThenCutState *)HOST(object->action))->field_20;
                object->vector_A4.z /= ((BattleCameraActionOrbitThenCutState *)HOST(object->action))->field_20;
                battle_vector_subtract(&object->vector_38, &object->vector_100, &object->vector_B0);
                object->vector_B0.x /= ((BattleCameraActionOrbitThenCutState *)HOST(object->action))->field_20;
                object->vector_B0.y /= ((BattleCameraActionOrbitThenCutState *)HOST(object->action))->field_20;
                object->vector_B0.z /= ((BattleCameraActionOrbitThenCutState *)HOST(object->action))->field_20;
            } else {
                battle_vector_copy(&object->vector_F4, &object->vector_20);
                battle_vector_copy(&object->vector_100, &object->vector_38);
            }
            direction_angles_from_a_to_b(&object->vector_2C, &object->vector_38, &object->vector_20);
            object->countdown_10C = ((BattleCameraActionOrbitThenCutState *)HOST(object->action))->field_1E;
            goto state1_setup;
        } else {
            SkiesTask *source = ((SkiesTask *)HOST(object->owner));
            battle_character_scaled_position(&object->vector_20, ((BattleCameraActionOrbitThenCutSourceOwner *)TASK_SLOT0(source))->state_4C->first_00, 0,
                        0.0f, 0.0f);
            battle_character_last_node_position(source, &object->vector_38);
            if (((BattleCameraActionOrbitThenCutState *)HOST(object->action))->field_20 != 0) {
                battle_vector_subtract(&object->vector_20, &object->vector_F4, &object->vector_A4);
                object->vector_A4.x /= ((BattleCameraActionOrbitThenCutState *)HOST(object->action))->field_20;
                object->vector_A4.y /= ((BattleCameraActionOrbitThenCutState *)HOST(object->action))->field_20;
                object->vector_A4.z /= ((BattleCameraActionOrbitThenCutState *)HOST(object->action))->field_20;
                battle_vector_subtract(&object->vector_38, &object->vector_100, &object->vector_B0);
                object->vector_B0.x /= ((BattleCameraActionOrbitThenCutState *)HOST(object->action))->field_20;
                object->vector_B0.y /= ((BattleCameraActionOrbitThenCutState *)HOST(object->action))->field_20;
                object->vector_B0.z /= ((BattleCameraActionOrbitThenCutState *)HOST(object->action))->field_20;
            } else {
                battle_vector_copy(&object->vector_F4, &object->vector_20);
                battle_vector_copy(&object->vector_100, &object->vector_38);
            }
            direction_angles_from_a_to_b(&object->vector_2C, &object->vector_38, &object->vector_20);
            object->countdown_10C = ((BattleCameraActionOrbitThenCutState *)HOST(object->action))->field_1E;
        }

    state1_setup:
        ((void (*)(int, int))battle_characters_set_fade_near_eye)(source_state->first_00, -1);
        object->phase = 1;
    case 1:
        if (object->countdown_10C != 0) {
            object->countdown_10C--;
            ((void (*)(int, int))battle_characters_set_fade_near_eye)(source_state->first_00, -1);
            battle_character_unfade(source_state->first_00, 0);
            battle_status_window_show_or_hide_gated(source_state->first_00, 0);
            goto function_end;
        }
        object->countdown_10C = ((BattleCameraActionOrbitThenCutState *)HOST(object->action))->field_20;
        ((void (*)(int, int))battle_characters_set_fade_near_eye)(source_state->first_00, source_state->second_04);
        battle_character_unfade(source_state->first_00, 0);
        battle_character_unfade(source_state->second_04, 0);
        object->phase = 2;
        battle_status_window_show_or_hide_gated(source_state->first_00, 1);
        battle_status_window_set_step_gated(source_state->first_00, 1);
        goto function_end;
    case 2:
        if (object->countdown_10C != 0) {
            ((void (*)(int, int))battle_characters_set_fade_near_eye)(source_state->first_00, source_state->second_04);
            battle_vector_add(&object->vector_A4.x, &object->vector_20);
            battle_vector_add(&object->vector_B0.x, &object->vector_38);
            direction_angles_from_a_to_b(&object->vector_2C, &object->vector_38, &object->vector_20);
            object->countdown_10C--;
        } else {
            ((void (*)(int, int))battle_characters_set_fade_near_eye)(source_state->first_00, source_state->second_04);
            battle_status_window_show_or_hide_gated(source_state->second_04, 1);
        }
        goto state2_done;
    case 3:
        goto state2_done;
    default:
        goto function_end;
    }

state2_done:
    battle_character_unfade((int)source_state->first_00, 0);
    battle_character_unfade((int)source_state->second_04, 0);

function_end:;
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x800534B0: battle camera action mode 2: track from the actor to its partner --- */

/*
 * Departure from the decomp: the 0x17C-byte camera body keeps retail layout
 * (battle_command_system_camera_task and battle_camera_action_glide_to_target read it so): its owner task (+0x74) and action
 * params (+0x178) are guest addresses, where the decomp's view put host pointers
 * that moved every later field. The actors' battle objects keep retail offsets
 * below +0x4C and their states at host +0x50.
 * u16_scale_to_float_wrapped is declared with the u16 its definition takes, so the angle is
 * truncated as retail's callee did (the host callee does not narrow it).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Without a distinct partner picks mode 10 or 15 at random. Mode 0, from the
 * action's start frame, takes the primary camera and moves its target from the
 * owner to its partner (battle_character_last_node_position) in the action's count of steps, keeping the
 * camera behind the owner facing the partner (battle_character_scaled_position, battle_camera_height_offset) and
 * focusing both; mode 2 (and 15, from the origin) keeps it there; modes 10/11 place
 * it on the owner's orbit aimed at the owner.
 */

void battle_camera_action_track_to_partner(BattleCameraBody *work)
{
    BattleCameraActionTrackToPartnerInner *inner = ((BattleCameraActionTrackToPartnerRoot *)HOST(work->owner))->inner_24;
    BattleCameraActionTrackToPartnerRoot *root = ((BattleCameraActionTrackToPartnerRoot *)HOST(work->owner));
    BattleCameraActionTrackToPartnerRoot *resolved;
    BattleCameraActionTrackToPartnerResource *resource;
    s32 angles[3];
    f32 value;

    resource = inner->resource_4C;
    resolved = battle_character_resolve_partner(root);

    if (root == resolved && work->phase == 0) {
        if ((game_rand() % 2) != 0) {
            work->phase = 10;
        } else {
            work->phase = 15;
        }
    }

    switch (work->phase) {
    case 0:
        if (work->frame_70 < ((BattleCameraActionTrackToPartnerState *)HOST(work->action))->start_18) {
            break;
        }
        battle_camera_install_body(1, work);
        battle_vector_copy(&root->inner_24->position_1C, &work->vector_38);
        battle_character_last_node_position(resolved, &work->vector_100);
        battle_vector_subtract(&work->vector_38, &work->vector_100,
                    (BattleCameraChooseOrbitSpeedVec3 *)&work->vector_B0.x);
        if (((BattleCameraActionTrackToPartnerState *)HOST(work->action))->count_20 != 0) {
            work->vector_B0.x /= ((BattleCameraActionTrackToPartnerState *)HOST(work->action))->count_20;
            work->vector_B0.y /= ((BattleCameraActionTrackToPartnerState *)HOST(work->action))->count_20;
            work->vector_B0.z /= ((BattleCameraActionTrackToPartnerState *)HOST(work->action))->count_20;
        }
        direction_angles_from_a_to_b(angles, &work->vector_100, &resource->angles_110);
        value = u16_scale_to_float_wrapped(angles[1]);
        value += 180.0f;
        work->value_E4 = u16_scale_to_float_wrapped(((BattleCameraActionTrackToPartnerRoot *)HOST(work->owner))->inner_24->angle_2C);
        work->value_D8 = value - work->value_E4;
        battle_character_scaled_position(&work->vector_20, resource->kind_00, 0,
                    work->value_D8, 0.0f);
        work->vector_20.y += battle_camera_height_offset(work);
        work->phase = 1;
        work->countdown_10C = ((BattleCameraActionTrackToPartnerState *)HOST(work->action))->end_1E;
    case 1:
        u16_scale_to_float_wrapped(root->inner_24->angle_2C);
        if (work->countdown_10C != 0) {
            battle_vector_copy(&root->inner_24->position_1C, &work->vector_38);
            battle_vector_subtract(&work->vector_38, &work->vector_100,
                        (BattleCameraChooseOrbitSpeedVec3 *)&work->vector_B0.x);
            work->vector_B0.x /= ((BattleCameraActionTrackToPartnerState *)HOST(work->action))->count_20;
            work->vector_B0.y /= ((BattleCameraActionTrackToPartnerState *)HOST(work->action))->count_20;
            work->vector_B0.z /= ((BattleCameraActionTrackToPartnerState *)HOST(work->action))->count_20;
            work->countdown_10C--;
        } else if (vec3_step_toward_target(&work->vector_38, &work->vector_100,
                               (BattleCameraChooseOrbitSpeedVec3 *)&work->vector_B0.x)) {
            work->phase = 2;
        }
        battle_character_scaled_position(&work->vector_20, resource->kind_00, 0,
                    work->value_D8, 0.0f);
        work->vector_20.y += battle_camera_height_offset(work);
        direction_angles_from_a_to_b((s32 *)&work->vector_2C, &work->vector_38,
                    &work->vector_20);
        battle_characters_set_fade_near_eye((u8)resource->kind_00, (u8)resource->kind_04);
        battle_character_unfade(resource->kind_00, 0);
        battle_character_unfade(resource->kind_04, 0);
        break;
    case 15:
        battle_camera_install_body(1, work);
        work->vector_100.z = 0.0f;
        work->vector_100.y = 0.0f;
        work->vector_100.x = 0.0f;
        work->phase = 2;
    case 2:
        u16_scale_to_float_wrapped(root->inner_24->angle_2C);
        direction_angles_from_a_to_b(angles, &work->vector_100,
                    &((BattleCameraActionTrackToPartnerRoot *)HOST(work->owner))->inner_24->position_1C);
        value = u16_scale_to_float_wrapped(angles[1]);
        value += 180.0f;
        work->value_E4 = u16_scale_to_float_wrapped(((BattleCameraActionTrackToPartnerRoot *)HOST(work->owner))->inner_24->angle_2C);
        work->value_D8 = value - work->value_E4;
        battle_character_scaled_position(&work->vector_20, resource->kind_00, 0,
                    work->value_D8, 0.0f);
        work->vector_20.y += battle_camera_height_offset(work);
        direction_angles_from_a_to_b((s32 *)&work->vector_2C, &work->vector_38,
                    &work->vector_20);
        battle_characters_set_fade_near_eye((u8)resource->kind_00, (u8)resource->kind_04);
        battle_character_unfade(resource->kind_00, 0);
        battle_character_unfade(resource->kind_04, 0);
        break;
    case 10:
        battle_camera_install_body(1, work);
        work->phase = 11;
    case 11:
        battle_character_scaled_position(&work->vector_20,
                    root->inner_24->resource_4C->kind_00, 0,
                    0.0f, 0.0f);
        battle_character_last_node_position(root, &work->vector_38);
        direction_angles_from_a_to_b((s32 *)&work->vector_2C, &work->vector_38,
                    &work->vector_20);
        battle_characters_set_fade_near_eye((u8)resource->kind_00, -1);
        break;
    default:
        break;
    }
}

/* --- 0x80053964: battle camera action modes 7/8/9/18: look at the actor or its partner --- */

/*
 * Departure from the decomp: the 0x17C-byte camera body keeps retail layout
 * (battle_command_system_camera_task and battle_camera_action_glide_to_target read it so): its owner task (+0x74) and action
 * params (+0x178) are guest addresses, where the decomp's view put host pointers
 * that moved every later field. The actors' battle objects keep retail offsets
 * below +0x4C and their states at host +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Picks the owner or its partner (battle_character_resolve_partner) by the action's kind and flag
 * 0x40000000. From the action's start frame takes the primary camera (battle_camera_install_body),
 * places it at the actor's camera point (battle_character_scaled_position) raised by the params' height,
 * aims it at the actor (battle_character_last_node_position, or the owner's position for flag 0x08000000)
 * and focuses the actor (battle_characters_set_fade_near_eye, battle_status_window_reset_forward); each frame keeps it aimed,
 * orbiting for flag 0x20000000, and shows or hides the actor's partner unless flag
 * 0x10000000 (battle_status_window_show_or_hide_gated).
 */

static inline Source *ChooseMotionSource(BattleCameraBody *object) {
    switch (((State *)HOST(object->action))->kind_22) {
    case 7: case 8:
        if (((State *)HOST(object->action))->flags_10 & 0x40000000) return ((Source *)HOST(object->owner));
        return (Source *)battle_character_resolve_partner(((Source *)HOST(object->owner)));
    default:
        if (((State *)HOST(object->action))->flags_10 & 0x40000000) return (Source *)battle_character_resolve_partner(((Source *)HOST(object->owner)));
        return ((Source *)HOST(object->owner));
    }
}

void battle_camera_action_look_at(BattleCameraBody *object) {
    Source *source;
    BattleState *source_state;
    f32 scale;

    source = ChooseMotionSource(object);

    source_state = source->owner_24->state;

    switch (((State *)HOST(object->action))->kind_22) {
    case 7: case 9: default:
        scale = 45.0f;
        break;
    case 8: case 18:
        scale = 75.0f;
        break;
    }
    scale *= 1.5f;

    switch (object->phase) {
    case 0:
        if (object->frame_70 < ((State *)HOST(object->action))->start_18) {
            break;
        }

        battle_camera_install_body(1, object);
        object->value_D8 = 0.0f;
        battle_character_scaled_position(&object->vector_20, source_state->slot, 0,
                    object->value_D8, scale);
        object->vector_20.y += ((State *)HOST(object->action))->value_14;

        if (((State *)HOST(object->action))->flags_10 & 0x08000000) {
            object->vector_20.y = ((State *)HOST(object->action))->value_14;
            battle_vector_copy(&((Source *)HOST(object->owner))->owner_24->ref.position,
                        &object->vector_38);
            object->vector_38.y += ((State *)HOST(object->action))->value_14;
        } else {
            battle_character_last_node_position(source, &object->vector_38);
        }

        direction_angles_from_a_to_b(&object->vector_2C, &object->vector_38,
                    &object->vector_20);
        ((void (*)(int, s32))battle_characters_set_fade_near_eye)(source_state->slot, -1);
        if (!(((State *)HOST(object->action))->flags_10 & 0x10000000)) {
            battle_status_window_reset_forward();
        }
        object->phase = 1;
        /* fall through */
    case 1:
        ((void (*)(int, s32))battle_characters_set_fade_near_eye)(source_state->slot, -1);
        if (((State *)HOST(object->action))->flags_10 & 0x20000000) {
            battle_character_scaled_position(&object->vector_20, source_state->slot, 0,
                        object->value_D8, scale);
            object->vector_20.y += ((State *)HOST(object->action))->value_14;
            if (((State *)HOST(object->action))->flags_10 & 0x08000000) {
                object->vector_20.y = ((State *)HOST(object->action))->value_14;
                battle_vector_copy(&((Source *)HOST(object->owner))->owner_24->ref.position,
                            &object->vector_38);
                object->vector_38.y += ((State *)HOST(object->action))->value_14;
            } else {
                battle_character_last_node_position(source, &object->vector_38);
            }
            object->value_D8 += 1.0f;
        }

        direction_angles_from_a_to_b(&object->vector_2C, &object->vector_38,
                    &object->vector_20);
        if (!(((State *)HOST(object->action))->flags_10 & 0x10000000)) {
            if (!(object->flags_68 & 0x20000000)) {
                battle_status_window_show_or_hide_gated(source_state->slot, 1);
            } else {
                battle_status_window_show_or_hide_gated(source_state->slot, 0);
            }
        }
        break;
    }

    battle_character_unfade(source_state->slot, 0);
}

/* --- 0x80053C48: battle camera action modes 15/16: orbit the actor, resuming a saved angle --- */

/*
 * Departure from the decomp: the 0x17C-byte camera body keeps retail
 * layout (battle_command_system_camera_task and battle_camera_action_glide_to_target read it so): its owner task (+0x74) and
 * action params (+0x178) are guest addresses, where the decomp's view put host
 * pointers that grew the body to 0x188; the camera globals (battle_camera_globals, 0x244
 * retail bytes) keep the retail body at +0x88 and their tail at +0x204. The actors'
 * battle object states are their host pointers at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Picks the owner or its partner (flag 0x40000000, battle_character_resolve_partner). From the action's
 * start frame resumes the orbit angle of the body saved in the camera globals when
 * it is the same mode (0xF, 0x10) and actor, takes the primary camera
 * (battle_camera_install_body), places it on the actor's orbit (battle_character_scaled_position) aimed at it
 * (battle_character_last_node_position) and focuses the actor; each frame keeps it aimed, orbiting for flag
 * 0x20000000 by the params' step (flag 0x02000000) or lbl_8034875C, shows or hides
 * the partner, and saves the body to the camera globals (+0x88).
 */

static inline BattleCameraBody *battle_camera_action_orbit_resume_saved(BattleCameraBody *object)
{
    s16 id;

    id = object->id_112;
    if (battle_camera_globals.body.id_112 != id) {
        return 0;
    }
    switch (id) {
    case 0xF:
    case 0x10:
        if (object->kind_174 != battle_camera_globals.body.kind_174) {
            return 0;
        }
        return &battle_camera_globals.body;
    }
    return 0;
}

void battle_camera_action_orbit_resume(BattleCameraBody *object)
{
    SkiesTask *source;
    BattleState *source_state;
    BattleCameraBody *saved;

    if (((BattleCameraActionOrbitResumeState *)HOST(object->action))->flags_10 & 0x40000000) {
        source = battle_character_resolve_partner(((SkiesTask *)HOST(object->owner)));
    } else {
        source = ((SkiesTask *)HOST(object->owner));
    }
    source_state = ((BattleObject *)TASK_SLOT0(source))->state;
    if ((((BattleCameraActionOrbitResumeState *)HOST(object->action))->flags_10 & 0x01000000) && object->phase != 0 && (source_state->flags_50 & 0x40000000)) {
        object->flags_68 |= 0x20000000U;
    }

    switch (object->phase) {
    case 0:
        if (object->frame_70 < ((BattleCameraActionOrbitResumeState *)HOST(object->action))->start_18) {
            break;
        }
        saved = battle_camera_action_orbit_resume_saved(object);
        if (saved != 0) {
            object->value_D8 = saved->value_D8;
        } else {
            object->value_D8 = 0.0f;
        }
        battle_camera_install_body(1, object);
        object->kind_174 = source_state->slot;
        battle_character_scaled_position(&object->vector_20, ((BattleObject *)TASK_SLOT0(source))->state->slot, 0, object->value_D8, 0.0f);
        battle_character_last_node_position(source, &object->vector_38);
        direction_angles_from_a_to_b(&object->vector_2C, &object->vector_38, &object->vector_20);
        ((void (*)(int, s32))battle_characters_set_fade_near_eye)(source_state->slot, -1);
        if (!(((BattleCameraActionOrbitResumeState *)HOST(object->action))->flags_10 & 0x10000000)) {
            battle_status_window_reset_forward();
        }
        object->phase = 1;
        /* fall through */
    case 1:
        ((void (*)(int, s32))battle_characters_set_fade_near_eye)(source_state->slot, -1);
        if (((BattleCameraActionOrbitResumeState *)HOST(object->action))->flags_10 & 0x20000000) {
            battle_character_scaled_position(&object->vector_20, ((BattleObject *)TASK_SLOT0(source))->state->slot, 0, object->value_D8, 0.0f);
            battle_character_last_node_position(source, &object->vector_38);
            if (((BattleCameraActionOrbitResumeState *)HOST(object->action))->flags_10 & 0x02000000) {
                object->value_D8 += ((BattleCameraActionOrbitResumeState *)HOST(object->action))->value_14;
            } else {
                object->value_D8 += 1.0f;
            }
        }
        direction_angles_from_a_to_b(&object->vector_2C, &object->vector_38, &object->vector_20);
        if (!(((BattleCameraActionOrbitResumeState *)HOST(object->action))->flags_10 & 0x10000000)) {
            switch (((BattleCameraActionOrbitResumeState *)HOST(object->action))->kind_22) {
            case 0x10:
                battle_status_window_show_or_hide_gated(source_state->slot, 0);
                break;
            default:
                if (!(object->flags_68 & 0x20000000)) {
                    battle_status_window_show_or_hide_gated(source_state->slot, 1);
                } else {
                    battle_status_window_show_or_hide_gated(source_state->slot, 0);
                }
                break;
            }
        }
        battle_camera_globals.body = *object;
        break;
    }

    if (object->phase != 0) {
        battle_character_unfade(source_state->slot, 0);
    }
}

/* --- 0x80053F38: start the battle camera action task for an actor --- */

/*
 * Departure from the decomp: the 0x17C-byte camera body it allocates for battle_command_system_camera_task keeps retail
 * layout (battle_command_system_camera_task and battle_camera_action_glide_to_target read it so): the owner task (+0x74) and the
 * 0x24-byte command record (+0x178, allocated here; battle_command_system_camera_task frees it for body
 * flag 0x80000000) are stored as guest addresses, where the decomp's view put host
 * pointers at +0x78 and +0x180, past the allocation. The actor's battle object
 * state is its host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Unless the actor's state has flag 0x100000 of +0xEC, picks the camera mode from
 * its type (2 with a frame count from the distance to its target over its speed,
 * 0xE, 1, 0xF or 0x10; `force` picks 0x11 and sets flag 0x02000000 of +0xF0),
 * allocates a 0x24-byte command record for it and starts a battle_command_system_camera_task task
 * (battle_task_node_create_counted) with a 0x17C-byte camera body holding the command and the actor,
 * flagged 0x80000000 so the command is freed with it.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_camera_action_start_task(s32 index, int force_wide)
{
    s8 force = (s8)force_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleState *state;
    BattleCameraActionStartTaskInner *inner;
    BattleCameraActionStartTaskCommand *command;
    BattleCameraActionStartTaskTask *task;
    BattleCameraBody *data;
    SkiesTask *object;
    s32 type;
    s16 value = 1;
    u32 sign;

    object = battle_character_find_by_id_or_first(index);
    if (object == 0) {
        return;
    }

    inner = ((struct BattleCameraActionStartTaskInner *)TASK_SLOT0(object));
    state = inner->state_4C;
    if ((state->flags_EC & 0x00100000) != 0) {
        return;
    }

    if (force == 0) {
        switch (state->event) {
        default:
        case 6:
        case 7:
        case 9:
        case 10:
        case 11:
        case 13:
        case 14:
        case 15:
        case 16:
        case 18:
        case 19:
        case 20:
        case 21:
        case 22:
        case 23:
        case 24:
        case 25:
        case 26:
        case 27:
        case 28:
            type = 2;
            value = (s16)(battle_distance_3d((f32 *)inner->vector_1C,
                                      (f32 *)((u8 *)state + 0x110)) /
                              state->value_12C);
            value = (s16)(value - (((value & 1) ^ (value < 0)) -
                                   (value < 0)));
            break;
        case 4:
        case 8:
            type = 0x0E;
            break;
        case 5:
            type = 1;
            break;
        case 29:
            type = 1;
            break;
        case 12:
            type = 0x0F;
            break;
        case 17:
            type = 0x10;
            break;
        }
    } else {
        type = 0x11;
        state->flags_F0 = state->flags_F0 | 0x02000000;
        if ((state->flags_F0 & 0x00000004) != 0) {
            type = 0x11;
        }
    }

    arena_allocate_filled(&command, 0x24, 0);
    command->type_22 = type;
    switch ((s16)type) {
    default:
        break;
    case 6:
        {
            s32 rounded = value;

            sign = (u32)rounded >> 31;
            sign += rounded;
        }
        value = (s16)((s32)sign >> 1);
        command->value_1E = value;
        command->value_20 = value;
        break;
    }

    task = battle_task_node_create_counted((void *)battle_command_system_camera_task);
    arena_allocate_filled(&task->data_24, 0x17C, 0);
    data = task->data_24;
    data->action = GUEST(command);
    data->owner = GUEST(object);
    data->flags_6C |= 0x80000000;
}

/* --- 0x800540DC: height offset for the battle camera from the actor pair --- */

/*
 * Departure from the decomp: the 0x17C-byte camera body keeps retail layout (battle_command_system_camera_task and
 * battle_camera_action_glide_to_target read it so): its owner task (+0x74) is a guest address, where the
 * decomp's view put a host pointer at host +0x78. The actors' battle objects keep
 * retail offsets below +0x4C and their states at host +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Takes the owner's pair (+0x00/+0x04 of its state) and their positions at their
 * heights (+0x15C; the origin when the pair is one actor); when the first stands
 * higher, returns the distance between them times the sine of the angle down to the
 * second, else 0.
 */

f32 battle_camera_height_offset(BattleCameraHeightOffsetTask *task)
{
    BattleObject *inner = ((BattleCameraHeightOffsetObject *)HOST(task->context_74))->inner_24;
    Angles angles;
    BattleCameraChooseOrbitSpeedVec3 first;
    BattleCameraChooseOrbitSpeedVec3 second;
    f32 distance;
    f32 angle;
    BattleState *object_state;
    BattleState *state = inner->state;

    {
        BattleCameraHeightOffsetObject *object = ((BattleCameraHeightOffsetObject * (*)(u8))battle_character_find_by_id_or_first)(state->slot_unsigned);
        object_state = object->inner_24->state;

        battle_vector_copy(&object->inner_24->ref.position, &first);
        first.y = object_state->height;
    }

    if ((s8)state->secondary_04_unsigned == (s8)state->slot_unsigned) {
        second.z = 0.0f;
        second.y = 0.0f;
        second.x = 0.0f;
    } else {
        BattleCameraHeightOffsetObject *object = ((BattleCameraHeightOffsetObject * (*)(u8))battle_character_find_by_id_or_first)(state->secondary_04_unsigned);

        object_state = object->inner_24->state;
        battle_vector_copy(&object->inner_24->ref.position, &second);
        second.y = object_state->height;
    }

    if (first.y > second.y) {
        second.y = 0.0f;
        direction_angles_from_a_to_b(&angles, &second, &first);
        distance = battle_distance_3d(&first.x, &second.x);
        angle = angle_sine_16bit(angles.x);
        distance = angle * distance;
        return distance;
    }

    return 0.0f;
}

/* --- 0x800541E0: command task: apply an effect to the actors in an area --- */

/*
 * Departure from the decomp: the battle globals battle_state keep their retail layout
 * (src/game/include/battle_globals.h), so the damage.std entry table at +0x0C and its match
 * tree at +0x180 are guest addresses (guest.h); declared as pointers they moved the
 * pending count and the command flags to host +0x1D0/+0x1D8, past the block. They are
 * converted with HOST() for battle_match_dispatch_list_nodes. The payload's host view (actor +0x18, params
 * +0x28) is what its creator battle_command_rangehit_start allocates; the tasks' slot 0 (task.h) and the
 * battle state at host +0x50 (decision 0010) are where the decomp's views put them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * State 0 holds the actor (flags 0x80000/0x40000) and collects the actors in the
 * params' area (battle_grid_collect_rectangle). State 2 runs the area match on the actor's own index at
 * the start frame; state 3, at the end frame, runs it on each collected actor (unless
 * flag 0x8000) and applies the result (battle_object_prepare_update); state 5 waits for command flag
 * 0x20; 0xFA releases the actor, ends the task and drops the pending count. Command
 * scripts (params +0x06 flag 0x2000) step the task through the shared command flags.
 */

void battle_command_area_effect_task(BattleCommandAreaEffectTaskTask *task)
{
    s8 enabled = 0;
    BattleCommandAreaEffectTaskPayload *payload = task->payload_24;
    BattleCommandAreaEffectTaskState *state = ((BattleCommandAreaEffectTaskStateHolder *)TASK_SLOT0(payload->object_18))->state_4C;

    switch (task->state_19) {
    case 0:
        state->flags_EC |= 0x00080000;
        state->flags_EC |= 0x00040000;
        payload->index_14 = state->type_04;
        {
            BattleCommandAreaEffectTaskResource *resource = payload->resource_20;
            if ((resource->flags_10 & 0x00004000) != 0) {
                enabled = 1;
            }
            payload->count_12 = battle_grid_collect_rectangle(
                payload->object_18, payload->values_02,
                (s8)resource->x_20, (s8)resource->y_22, 0, (s8)enabled);
        }
        task->state_19 = 2;
        goto advance;

    case 2:
        if (payload->resource_20->min_14 < payload->resource_20->max_16) {
            if (payload->cursor_00 >= payload->resource_20->min_14) {
                SkiesTask *object = ((SkiesTask * (*)(s8))battle_character_find_by_id_or_first)(payload->index_14);
                battle_match_dispatch_list_nodes(object, payload->resource_20->x_18,
                            payload->resource_20->y_1A,
                            HOST(battle_state.damage_entries),
                            HOST(battle_state.damage_match_tree));
                task->state_19 = 3;
            } else {
                goto advance;
            }
        } else {
            task->state_19 = 3;
        }
        /* fall through */

    case 3:
        if (payload->cursor_00 == payload->resource_20->max_16) {
            BattleCommandAreaEffectTaskState *object_state = state;
            s16 i = 0;
            while (i < (s8)payload->count_12) {
                SkiesTask *object =
                    ((SkiesTask * (*)(s8))battle_character_find_by_id_or_first)((s8)payload->values_02[i]);
                if ((payload->resource_20->flags_10 & 0x00008000) == 0) {
                    battle_match_dispatch_list_nodes(object, payload->resource_20->x_18,
                                (s16)(payload->resource_20->y_1A + 0x64),
                                HOST(battle_state.damage_entries),
                                HOST(battle_state.damage_match_tree));
                }
                object_state->index_5A = (u8)payload->values_02[i];
                object_state->flags_EC |= 0x80;
                battle_object_prepare_update(payload->object_18, payload->resource_20->x_18,
                            payload->resource_20->y_1A, 1);
                ++i;
                object_state->flags_EC &= ~0x80;
            }
            task->state_19 = 0xFA;
        }
        goto advance;

    case 5:
        if ((battle_state.command_flags & 0x20) != 0) {
            task->state_19 = 3;
            payload->cursor_00 = payload->resource_20->max_16;
        }
        goto advance;

    case 0xFA:
        battle_character_finish_history_entry(state);
        task->flags_18 |= 0x40;
        --battle_state.pending_command_tasks;
        break;

    default:
    advance:
        ++payload->cursor_00;
        if ((payload->resource_20->flags_06 & 0x2000) != 0) {
            if ((s32)task->state_19 >= 4 || (s32)task->state_19 < 2) {
                battle_state.command_flags |= 0x10;
            }
            if ((battle_state.command_flags & 0x80) != 0 &&
                (battle_state.command_flags & 0x20) == 0) {
                switch ((s32)task->state_19) {
                case 2:
                case 3:
                    task->state_19 = 5;
                    break;
                }
                goto advance_done;
            }
        }
        break;
    }

advance_done:
    ;
}

/* --- 0x800544C4: per-frame handler of the "CHARASHADOW" attached effect task: set-up, draw and teardown --- */

/*
 * Whole-function asm in the decomp, written from
 * its C reference and the asm's control flow. The payload is
 * a host battle object (battle_object.h): its model reference keeps retail layout
 * (texture word +0x08 a guest address) and the work record is the host pointer at
 * +0x50. The 0x1C-byte work record (battle_command_charashadow_start allocates it at retail size) keeps
 * retail layout, so its actor task (+0x04), its three matrices (+0x08..+0x10) and the
 * params (+0x18) are guest addresses; the matrices pass through a host local
 * (battle_effect_attachment_matrix_create, battle_effect_attachment_matrix_free take a host `void **`). The actor's slot 0 is at host
 * +0x28 (task.h), its state is the host pointer at +0x50, and its handle (+0x10) is a
 * host registry node whose name is at host +0x10 (battle_resource.h).
 * porting rules: "Assembly-owned replacement boundaries" (battle_command_charashadow_task); "ABI and data
 * assumptions to preserve now"; Decision 0008; Decision
 * 0009 (task header); Decision 0010.
 *
 * When the actor's state has flag 0x400000 at +0xEC but not 0x80000 at +0x50, the
 * task goes to 0xFA. State 0 records the actor's index as the spawn slot. The set-up
 * (states 0, 1) staggers the params' height by the slot's counter in battle_charashadow_counts
 * (0.01 * count + 0.02, a fused multiply-add, the counter read before it is raised;
 * retail converts it through the GQR2 u8 fast cast, which is exact), then by kind:
 * 1 attaches up to three matrices to the actor's joints (battle_effect_attachment_matrix_create) for the non-zero
 * ids; 0, or 2 with id 0, builds one matrix from the actor's position and rotation
 * (matrix_translate_then_rotate) and copies the params' first point to the object; 2 with an id
 * attaches one. It copies the params' scale to the object, takes the start depth and
 * moves to state 3. States 3 and 5 take d = min(depth, state +0x164, state +0x208);
 * in state 5, d <= -0.8 ends the effect. While d > -1 the effect is drawn on the
 * 0x8004000 layer: kind 0 at the params' point through the actor's matrix; kinds 1
 * and 2 at a point between two points (the three params points through their
 * matrices, or the first point and the actor), turned toward the second, its depth
 * scale p+0x50 * distance / 15 (battle_model_reference_draw_attached inside a battle_effect_render_context_init render state, the
 * output byte +0x44 restored); then the effect ends when the debug object is up and
 * pad_inputs +0x48 has bits 0x1000 and 0x20, and goes to state 5 when the actor has
 * flag 0x100 and its model has no level (battle_name_classify_six_pairs < 0). State 0xFA releases the
 * matrices as they were made, frees the work record and sets task flag 0x40; the
 * pending count is not touched (battle_command_charashadow_start raises and lowers it at once).
 */

/* The params (the command's resource entry payload, retail). */

/* The work record, 0x1C retail bytes (battle_command_charashadow_start). */

/* A battle object (the payload, and the actor's slot 0). */

/* The actor's battle state, retail layout. */

/* Draws the effect object inside a pushed render state, keeping its output byte. */
static void draw_effect(BattleCommandCharashadowTaskObject *obj, BattleCommandCharashadowTaskParams *p, f32 d, void *matrix)
{
    BattleCommandCharashadowTaskRender render;
    u8 saved = obj->output_44;

    draw_context_init_default(&render);
    battle_effect_render_context_init(&render, d, p->resource_10, &obj->output_44);
    if (draw_context_push(&render) != 0) {
        render_texture_select_list(HOST(obj->resource_08));
        battle_model_reference_draw_attached(obj, 0, matrix, 0, 0, 0, 0.0f);
        draw_context_pop(0);
    }
    obj->output_44 = saved;
}

/* Kinds 1 and 2: turn toward the second point and scale the depth by the distance. */
static void place_between(BattleCommandCharashadowTaskObject *obj, BattleCommandCharashadowTaskParams *p, BattleCameraChooseOrbitSpeedVec3 *points)
{
    direction_angles_from_a_to_b(obj->angle_28, &points[1], &points[0]);
    obj->scale_34.z = p->scale_48.z * battle_distance_3d(&points[0], &points[1]) / 15.0f;
    obj->scale_34.x = p->scale_48.x;
    obj->angle_28[0] = 0;
    obj->angle_28[2] = 0;
}

void battle_command_charashadow_task(BattleCommandCharashadowTaskTask *task)
{
    BattleCommandCharashadowTaskObject *obj = task->payload_24;
    BattleCommandCharashadowTaskWork *w = (BattleCommandCharashadowTaskWork *)obj->state_50;
    SkiesTask *actor = (SkiesTask *)HOST(w->actor_04);
    BattleCommandCharashadowTaskObject *actor_object = (BattleCommandCharashadowTaskObject *)actor->slots[0];
    BattleCommandCharashadowTaskActorState *ad = (BattleCommandCharashadowTaskActorState *)actor_object->state_50;
    BattleCommandCharashadowTaskParams *p;
    void *matrix;
    s16 i;
    u8 state;

    if ((ad->flags_EC & 0x400000) != 0 && (ad->flags_50 & 0x80000) == 0) {
        task->state_19 = 0xFA;
    }

    state = task->state_19;
    switch (state) {
    case 0:
        task->state_19 = 1;
        w->slot_14 = ad->index_00;
        /* fall through */
    case 1: {
        u8 count = battle_charashadow_counts[w->slot_14];

        battle_charashadow_counts[w->slot_14] = count + 1;
        p = (BattleCommandCharashadowTaskParams *)HOST(w->params_18);
        p->points_1C[0].y = __builtin_fmaf(0.01f, (f32)count, 0.02f);
        switch (p->kind_40) {
        case 2:
            if (p->ids_14[0] != 0) {
                matrix = HOST(w->matrices_08[0]);
                battle_effect_attachment_matrix_create(p->resource_10, actor, p->ids_14[0], &matrix);
                w->matrices_08[0] = GUEST(matrix);
                break;
            }
            /* fall through */
        case 0:
            w->matrices_08[0] = GUEST(arena_allocate_tracked(0x40));
            matrix_translate_then_rotate(HOST(w->matrices_08[0]), &actor_object->position_1C, actor_object->angle_28, 0);
            battle_vector_copy(&p->points_1C[0], &obj->position_1C);
            break;
        case 1:
            for (i = 0; i < 3; i++) {
                if (p->ids_14[i] != 0) {
                    matrix = HOST(w->matrices_08[i]);
                    battle_effect_attachment_matrix_create(p->resource_10, actor, p->ids_14[i], &matrix);
                    w->matrices_08[i] = GUEST(matrix);
                }
            }
            break;
        }
        battle_vector_copy(&p->scale_48, &obj->scale_34);
        w->depth_00 = p->depth_44;
        task->state_19 = 3;
        break;
    }

    case 3:
    case 5: {
        f32 d;
        int layer;
        BattleCameraChooseOrbitSpeedVec3 points[3];

        d = (w->depth_00 <= ad->limit_164) ? w->depth_00 : ad->limit_164;
        if (!(ad->limit_208 >= d)) {
            d = ad->limit_208;
        }
        if (state == 5 && d <= -0.8f) {
            task->state_19 = 0xFA;
            break;
        }
        if (d <= -1.0f) {
            break;
        }

        if (skies_live_step) {
            skies_live_fighter_carries(actor); /* skies: live_step.c */
        }
        layer = battle_render_get_secondary_mode();
        battle_render_set_secondary_mode(0x8004000);
        deferred_sort_as_nearest();
        p = (BattleCommandCharashadowTaskParams *)HOST(w->params_18);
        switch (p->kind_40) {
        case 0:
            battle_vector_copy(&p->points_1C[0], &obj->position_1C);
            battle_vector_copy(&p->scale_48, &obj->scale_34);
            if (w->matrices_08[0] != 0) {
                matrix_translate_then_rotate(HOST(w->matrices_08[0]), &actor_object->position_1C, actor_object->angle_28, 0);
            }
            draw_effect(obj, p, d, HOST(w->matrices_08[0]));
            break;
        case 1:
            for (i = 0; i < 3; i++) {
                if (w->matrices_08[i] != 0) {
                    battle_point_transform_optional(&p->points_1C[i], &points[i], HOST(w->matrices_08[i]));
                } else {
                    battle_vector_copy(&p->points_1C[i], &points[i]);
                }
                points[i].y = p->points_1C[0].y;
            }
            battle_vector_copy(&points[0], &obj->position_1C);
            place_between(obj, p, points);
            draw_effect(obj, p, d, 0);
            break;
        case 2:
            if (w->matrices_08[0] != 0) {
                battle_point_transform_optional(&p->points_1C[0], &points[0], HOST(w->matrices_08[0]));
            } else {
                battle_vector_copy(&p->points_1C[0], &points[0]);
            }
            points[0].y = p->points_1C[0].y;
            battle_vector_copy(&points[0], &obj->position_1C);
            battle_vector_copy(&actor_object->position_1C, &points[1]);
            points[1].y = points[0].y;
            place_between(obj, p, points);
            draw_effect(obj, p, d, 0);
            break;
        }
        if (layer != -1) {
            battle_render_set_secondary_mode(layer);
            deferred_sort_by_distance();
        }

        if (battle_debug_root != 0 && (*(u32 *)(pad_inputs + 0x48) & 0x1000) != 0 &&
            (*(u32 *)(pad_inputs + 0x48) & 0x20) != 0) {
            task->state_19 = 0xFA;
        }
        if ((ad->flags_EC & 0x100) != 0 &&
            (s8)battle_name_classify_six_pairs(((BattleResourceNode *)HOST(actor_object->handle_10))->name_10) < 0) {
            task->state_19 = 5;
        }
        break;
    }

    case 0xFA:
        p = (BattleCommandCharashadowTaskParams *)HOST(w->params_18);
        switch (p->kind_40) {
        case 2:
            if (w->matrices_08[0] != 0) {
                matrix = HOST(w->matrices_08[0]);
                battle_effect_attachment_matrix_free(p->resource_10, actor, p->ids_14[0], &matrix);
            }
            break;
        case 0:
            if (w->matrices_08[0] != 0) {
                arena_free_list0_clone(HOST(w->matrices_08[0]));
            }
            break;
        case 1:
            for (i = 0; i < 3; i++) {
                if (w->matrices_08[i] != 0) {
                    matrix = HOST(w->matrices_08[i]);
                    battle_effect_attachment_matrix_free(p->resource_10, actor, p->ids_14[i], &matrix);
                }
            }
            break;
        }
        arena_free_list0_clone(w);
        task->flags_18 |= 0x40;
        break;

    default:
        break;
    }
}

/* --- 0x80054B74: per-frame handler of the "SET PAUSE EX" command task: queue a member's actions at set frames --- */

#define ACTOR(d) ((BattleCommandSetPauseExTaskObject *)HOST((d)->actor_08))

#define INNER(d) ((BattleCommandSetPauseExTaskInner *)HOST((d)->inner_0C))

#define CONFIG(d) ((BattleCommandSetPauseExTaskConfig *)HOST((d)->config_10))

/*
 * Departure from the decomp: the 0x14-byte payload
 * keeps retail layout (battle_command_set_pause_ex_start allocates it at retail size), so its source task
 * (+0x04), actor task (+0x08), actor state (+0x0C) and params (+0x10) words are
 * guest addresses. The actor's battle object keeps its model reference in retail
 * layout (battle_object.h): its handle (+0x10) is a guest address of a host
 * registry node whose resource entry table (retail +0x30) is at host +0x38, and its
 * state is the host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 ends at once when the params list no frames; otherwise it takes the last
 * listed frame as the end, resolves the actor (battle_character_resolve_partner on the source) and its
 * state. State 1 runs until the end frame or until the actor's kind is 0xE: at each
 * listed frame it tries the listed action and slot (battle_character_start_action_motion, holding flag 1);
 * when accepted it sets the actor's flag 8 and runs the entry dispatch for kind 0xE
 * and, unless flag 0x800, kind 0x36 (battle_match_dispatch_entries_temporary, action 0xE becoming 0x20 without
 * flag 0x100) over the model's resource entry table. States 0xF9/0xFA kill the task
 * and lower the pending count.
 */

void battle_command_set_pause_ex_task(BattleCommandSetPauseExTaskTask *task) {
    BattleCommandSetPauseExTaskData *d = task->data_24;
    BattleCommandSetPauseExTaskInner *inner;
    BattleCommandSetPauseExTaskObject *actor;
    s16 action;
    s16 slot;
    s16 frame;
    s16 i;

    switch (task->state_19) {
    case 0:
        for (i = 0; i < 10; i++) {
            if (CONFIG(d)->frame_3C[i] == 0) {
                if (i == 0) {
                    task->state_19 = 0xFA;
                    return;
                }
                d->end_02 = CONFIG(d)->frame_3C[i - 1];
                break;
            }
        }
        d->actor_08 = GUEST(((BattleCommandSetPauseExTaskObject * (*)(BattleCommandSetPauseExTaskObject *))battle_character_resolve_partner)((BattleCommandSetPauseExTaskObject *)HOST(d->source_04)));
        d->inner_0C = GUEST(ACTOR(d)->outer_24->inner_4C);
        task->state_19 = 1;
    case 1:
        if (d->timer_00 > d->end_02 || INNER(d)->kind_06 == 0xE) {
            task->state_19 = 0xFA;
        } else {
            for (i = 0; i < 10; i++) {
                frame = CONFIG(d)->frame_3C[i];
                if (frame != 0 && d->timer_00 == frame) {
                    INNER(d)->flags_EC |= 1;
                    if (battle_character_start_action_motion(ACTOR(d), CONFIG(d)->action_14[i], CONFIG(d)->slot_28[i]) == 0) {
                        INNER(d)->flags_EC &= ~1U;
                    } else {
                        actor = ACTOR(d);
                        inner = actor->outer_24->inner_4C;
                        slot = CONFIG(d)->slot_28[i];
                        action = CONFIG(d)->action_14[i];
                        inner->flags_F0 |= 8;
                        battle_match_dispatch_entries_temporary(actor, action, slot, 0xE, 3, ((BattleResourceNode *)HOST(actor->outer_24->record_10))->table_38);
                        if ((inner->flags_F0 & 0x800) == 0) {
                            if (action == 0xE && (inner->flags_EC & 0x100) == 0) {
                                action = 0x20;
                            }
                            battle_match_dispatch_entries_temporary(actor, action, slot, 0x36, 3, ((BattleResourceNode *)HOST(actor->outer_24->record_10))->table_38);
                        }
                    }
                }
            }
        }
        break;
    case 0xF9:
    case 0xFA:
        task->flags_18 |= 0x40;
        (*(s32 *)(((u8 *)&battle_state) + 0x1C4))--;
        return;
    }
    d->timer_00++;
    battle_command_task_abort_check(CONFIG(d), &task->state_19);
}

/* --- 0x80054DD8: per-frame handler of the "SET PAUSE" command task: plays scheduled actions --- */

/*
 * Departure from the decomp: the command payload (allocated 0x14
 * retail bytes by battle_command_set_pause_start) keeps retail layout, so its source task, actor task,
 * battle state and config words (+0x04..+0x10) are guest addresses. The actor's
 * battle object (task slot 0, host +0x28) keeps its model reference in retail
 * layout (battle_object.h): its handle (+0x10) is a guest address of a host
 * registry node, whose resource entry table (retail +0x30) is at host +0x38
 * (battle_resource.h), and its state stays the host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 finds the last scheduled frame in the config (killing the task when there
 * is none), resolves the actor task (battle_character_resolve_partner) and its battle state. State 1
 * counts frames until the last one, or until the state's kind is 0xE: at each
 * scheduled frame it sets state flag 1 and tries the action (battle_character_start_action_motion); on
 * success it sets flag 8 in +0xF0 and plays the action on match channels 0xE and
 * 0x36 (0x20 instead of 0xE without flag 0x100) unless flag 0x800 is set, else
 * clears flag 1. States 0xF9/0xFA kill the task and release a pending command
 * count.
 */

void battle_command_set_pause_task(BattleCommandSetPauseExTaskTask *task) {
    BattleCommandSetPauseExTaskData *d = task->data_24;
    BattleCommandSetPauseExTaskInner *inner;
    BattleCommandSetPauseExTaskObject *actor;
    s16 action;
    s16 frame;
    s16 i;

    switch (task->state_19) {
    case 0:
        for (i = 0; i < 10; i++) {
            if (((BattleCommandSetPauseTaskConfig *)HOST(d->config_10))->frame_28[i] == 0) {
                if (i == 0) {
                    task->state_19 = 0xFA;
                    return;
                }
                d->end_02 = ((BattleCommandSetPauseTaskConfig *)HOST(d->config_10))->frame_28[i - 1];
                break;
            }
        }
        if (i == 10) {
            d->end_02 = ((BattleCommandSetPauseTaskConfig *)HOST(d->config_10))->frame_28[i - 1];
        }
        d->actor_08 = GUEST(((BattleCommandSetPauseExTaskObject * (*)(BattleCommandSetPauseExTaskObject *))battle_character_resolve_partner)((BattleCommandSetPauseExTaskObject *)HOST(d->source_04)));
        d->inner_0C = GUEST(((BattleCommandSetPauseExTaskObject *)HOST(d->actor_08))->outer_24->inner_4C);
        task->state_19 = 1;
    case 1:
        if (d->timer_00 > d->end_02 || ((BattleCommandSetPauseExTaskInner *)HOST(d->inner_0C))->kind_06 == 0xE) {
            task->state_19 = 0xFA;
        } else {
            for (i = 0; i < 10; i++) {
                frame = ((BattleCommandSetPauseTaskConfig *)HOST(d->config_10))->frame_28[i];
                if (frame != 0 && d->timer_00 == frame) {
                    ((BattleCommandSetPauseExTaskInner *)HOST(d->inner_0C))->flags_EC |= 1;
                    if (battle_character_start_action_motion((BattleCommandSetPauseExTaskObject *)HOST(d->actor_08), ((BattleCommandSetPauseTaskConfig *)HOST(d->config_10))->action_14[i], -1) == 0) {
                        ((BattleCommandSetPauseExTaskInner *)HOST(d->inner_0C))->flags_EC &= ~1U;
                    } else {
                        actor = (BattleCommandSetPauseExTaskObject *)HOST(d->actor_08);
                        action = ((BattleCommandSetPauseTaskConfig *)HOST(d->config_10))->action_14[i];
                        inner = actor->outer_24->inner_4C;
                        inner->flags_F0 |= 8;
                        battle_match_dispatch_entries_temporary(actor, action, 0, 0xE, 3, ((BattleResourceNode *)HOST(actor->outer_24->record_10))->table_38);
                        if ((inner->flags_F0 & 0x800) == 0) {
                            if (action == 0xE && (inner->flags_EC & 0x100) == 0) {
                                action = 0x20;
                            }
                            battle_match_dispatch_entries_temporary(actor, action, 0, 0x36, 3, ((BattleResourceNode *)HOST(actor->outer_24->record_10))->table_38);
                        }
                    }
                }
            }
        }
        break;
    case 0xF9:
    case 0xFA:
        task->flags_18 |= 0x40;
        (*(s32 *)(((u8 *)&battle_state) + 0x1C4))--;
        return;
    }
    d->timer_00++;
    battle_command_task_abort_check((BattleCommandSetPauseTaskConfig *)HOST(d->config_10), &task->state_19);
}

/* --- 0x80055058: per-frame handler of the "CHARA BREAK" command task --- */

/*
 * Departure from the decomp: the task's payload is object-shaped (decision 0010; battle_command_chara_break_start
 * allocates it at sizeof(BattleObject)) and its 0x18-byte work record is the host
 * pointer at +0x50; the work record keeps retail layout, so its target task (+0x04)
 * and params (+0x14, the resource entry's payload) are guest addresses, where the
 * decomp's view put host pointers at +0x08 and +0x18, past the allocation. The
 * target's battle object state is its host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Holds the target (flag 0x40000 of its +0xEC) while its slot stays live
 * (battle_character_id_exists). At the params' start frame starts breaking it apart (flags
 * 0x20000000 of +0xEC, 0x80000000 of +0xF0, 0x40000 of +0x50) and fades its +0x164
 * value until the end frame; after the params' last frame (+0x2A) restores it, or
 * for params flag 0x40000000 waits for the model loader (battle_resources_ready) and removes
 * the target (battle_character_record_history_value, battle_grid9_clear_value, flag 0x400000). Frees the work record and
 * decrements the pending count when done.
 */

void battle_command_chara_break_task(BattleCommandCharaBreakTaskTask *task) {
    u8 state = task->state_19;
    CommandCameraWork *work = (CommandCameraWork *)task->middle_24->entity_4C;

    switch (state) {
    case 0:
    {
        BattleCommandCharaBreakTaskEntity *entity = ((struct BattleCommandCharaBreakTaskMiddle *)TASK_SLOT0((SkiesTask *)HOST(work->target)))->entity_4C;
        entity->flags_EC |= 0x00040000;
        work->index = entity->index_00;
        task->state_19 = 1;
    }
    case 1:
        if (!battle_character_id_exists(work->index)) {
            task->state_19 = 0xFA;
            goto finish;
        }
        {
            BattleCommandCharaBreakTaskConfig *config = (BattleCommandCharaBreakTaskConfig *)HOST(work->target_14);
            BattleCommandCharaBreakTaskEntity *current = ((struct BattleCommandCharaBreakTaskMiddle *)TASK_SLOT0((SkiesTask *)HOST(work->target)))->entity_4C;
            if (work->counter == config->start_14) {
                work->step = -1.0f /
                                (float)(config->end_16 - config->start_14);
                current->flags_EC |= 0x20000000;
                current->flags_F0 |= 0x80000000;
                current->flags_50 |= 0x00040000;
                task->state_19 = 3;
            } else {
                current->value_164 = 0.0f;
                goto tick;
            }
        }
    case 3:
        if (!battle_character_id_exists(work->index)) {
            task->state_19 = 0xFA;
            goto finish;
        }
        {
            BattleCommandCharaBreakTaskEntity *current = ((struct BattleCommandCharaBreakTaskMiddle *)TASK_SLOT0((SkiesTask *)HOST(work->target)))->entity_4C;
            if (work->counter >= ((BattleCommandCharaBreakTaskConfig *)HOST(work->target_14))->end_16) {
                task->state_19 = 4;
                current->value_164 = -1.0f;
            } else {
                if (work->progress > -1.0f) {
                    work->progress += work->step;
                }
                current->value_164 = work->progress;
                goto tick;
            }
        }
    case 4:
        if (work->counter < ((BattleCommandCharaBreakTaskConfig *)HOST(work->target_14))->end_2A) {
            goto tick;
        }
        task->state_19 = 0xFA;
        /* fall through */
    case 0xFA:
        if (battle_character_id_exists(work->index)) {
            BattleCommandCharaBreakTaskEntity *owner = ((struct BattleCommandCharaBreakTaskMiddle *)TASK_SLOT0((SkiesTask *)HOST(work->target)))->entity_4C;
            if (battle_debug_root != 0) {
                owner->value_164 = 0.0f;
                owner->flags_EC &= ~0x20000000;
            }
            owner->flags_EC &= ~0x00040000;
            if ((((BattleCommandCharaBreakTaskConfig *)HOST(work->target_14))->flags_10 & 0x40000000) != 0) {
                task->state_19 = 5;
                owner->flags_EC |= 0x00000100;
                goto finish;
            }
        }
        arena_free_list0_clone(work);
        *((u8 *)task + 0x18) |= 0x40;
        battle_state.pending_command_tasks--;
        goto done;
    case 2:
        break;
    case 5:
        if (battle_resources_ready()) {
            BattleCommandCharaBreakTaskEntity *current = ((struct BattleCommandCharaBreakTaskMiddle *)TASK_SLOT0((SkiesTask *)HOST(work->target)))->entity_4C;
            battle_character_record_history_value(current);
            battle_grid9_clear_value(current->index_00);
            current->flags_EC |= 0x00400000;
            arena_free_list0_clone(work);
            *((u8 *)task + 0x18) |= 0x40;
            battle_state.pending_command_tasks--;
            goto done;
        }
        goto done;
    default:
        break;
    }

tick:
    work->counter++;
    return;

finish:
done:
    return;
}

/* --- 0x8005535C: derive a current position from a source and keep it as the previous --- */

/*
 * battle_camera_capture_current_and_previous: derive a current position from a source and keep it as the previous.
 *
 * Game: computes the current vector from the source's kind and then stores the source's resulting
 *   position as previous.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes both vectors.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_camera_capture_current_and_previous(Vec3* current, Vec3* previous, SkiesTask* source,
                 float value)
{
    ((void (*)(Vec3 *, int, SkiesTask *, float, float))battle_character_scaled_position)(current, ((BattleObject *)TASK_SLOT0(source))->state->slot, source, value,
                0.0f);
    battle_character_last_node_position(source, previous);
}

/* --- 0x800553B4: set up the capture texture, retrying once --- */

/*
 * capture_texture_setup_retry: set up the capture texture, retrying once.
 *
 * Game: calls capture_find_or_setup_texture(1) and once more on zero.
 * In: none.
 * Out: 1 on success.
 * Side effects: as the callee.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int capture_texture_setup_retry(void) {
    int result;

    if (capture_find_or_setup_texture(1) == 0) {
        result = capture_find_or_setup_texture(1) != 0;
    } else {
        result = 1;
    }
    return result;
}

/* --- 0x800553FC: "OFFSET MOVE" task: temporarily displace an actor --- */

#define SLOT0(task) ((u8 *)((SkiesTask *)(task))->slots[0])

/*
 * Departure from the decomp: the task's slot 0 (its work payload) and the target battle actor's slot 0
 * (its battle object) are at host +0x28, as the host header (task.h) has it, where the
 * decomp reads retail +0x24. The battle object's state pointer is at host +0x50
 * (decision 0010), where the decomp reads retail +0x4C. The work payload is private
 * to this unit and its creator battle_command_offset_move_start, which allocates its 0x28-byte host view:
 * frame +0x00, target actor +0x08, saved position +0x10, params +0x20 (retail +0x00,
 * +0x04, +0x08, +0x14). The params and the state keep their retail offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010.
 *
 * See the comment above the function.
 */

/* Slot 0 of a task. */

/*
 * "OFFSET MOVE" task: at the start frame, move the target to the
 * config offset transformed through it (saving the old position); at
 * the end frame, restore it and finish.
 */
void battle_command_offset_move_task(u8 *task) {
    u8 *work;
    u8 temp[0x10];
    u8 *obj;
    u8 *flags;

    work = SLOT0(task);
    switch (task[0x19]) {
        case 0:
            if (*(u16 *)(work + 0x0) != *(s16 *)(*(u8 **)(work + 0x20) + 0x14)) {
                break;
            }

            /* Save the target position. */
            battle_vector_copy(SLOT0(*(u8 **)(work + 0x8)) + 0x1C, work + 0x10);
            /* Offset (config +0x18) in target space -> world. */
            battle_object_local_to_world(*(u8 **)(work + 0x20) + 0x18, temp, *(void **)(work + 0x8));
            battle_vector_copy(temp, SLOT0(*(u8 **)(work + 0x8)) + 0x1C);

            obj = SLOT0(*(u8 **)(work + 0x8));
            flags = *(u8 **)(obj + 0x50);
            *(u32 *)(flags + 0xF0) |= 0x40000000;
            task[0x19] = 1;
            /* fallthrough */
        case 1:
            /* End frame reached: restore the position. */
            if (*(u16 *)(work + 0x0) == *(s16 *)(*(u8 **)(work + 0x20) + 0x16)) {
                battle_vector_copy(work + 0x10, SLOT0(*(u8 **)(work + 0x8)) + 0x1C);

                obj = SLOT0(*(u8 **)(work + 0x8));
                flags = *(u8 **)(obj + 0x50);
                *(u32 *)(flags + 0xF0) &= ~0x40000000;
                task[0x19] = 0xFA;
            }
            break;
        case 0xF9:
        case 0xFA:
            task[0x18] |= 0x40;
            *(u32 *)(((u8 *)&battle_state) + 0x1C4) -= 1;
            return;
    }

    *(u16 *)(work + 0x0) += 1;
    battle_command_task_abort_check(*(void **)(work + 0x20), task + 0x19);
}
