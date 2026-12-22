/*
 * command_screen: the "ALL FADE OUT" and "PUL PACK" command tasks..
 */

#include "battle_camera.h"
#include "guest.h"
#include "battle_stage.h"
#include "battle_object.h"
#include "battle_resource.h"
#include "battle_globals.h"
#include "battle_command.h"
#include "task.h"

typedef signed int s32;
typedef signed short s16;
typedef unsigned char u8;
typedef float f32;
typedef signed char s8;
typedef unsigned int u32;
typedef double f64;
typedef unsigned short u16;

typedef struct BattleCommandAllFadeOutTaskResource {
    u8 pad_00[0x14];
    s16 threshold_14;
    s16 threshold_16;
} BattleCommandAllFadeOutTaskResource;

typedef struct BattleCommandAllFadeOutTaskPayload {
    u8 pad_00[0x04];
    s16 count_04;
    u8 pad_06[0x02];
    GuestPtr resource_08;
} BattleCommandAllFadeOutTaskPayload;

typedef struct BattleCommandAllFadeOutTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandAllFadeOutTaskPayload *payload_24;
} BattleCommandAllFadeOutTaskTask;

typedef struct BattleCommandSysCamera2TaskTargetValue BattleCommandSysCamera2TaskTargetValue;
typedef struct BattleCommandSysCamera2TaskTargetInner {
    u8 pad_00[0x4C];
    struct BattleCommandSysCamera2TaskTargetValue *value_4C;
} BattleCommandSysCamera2TaskTargetInner;

typedef struct BattleCommandSysCamera2TaskSource {
    u8 pad_00[0x10];
    u32 flags_10;
    s16 value_14;
    s16 value_16;
    u8 pad_18[0x4C];
    s16 value_64;
    u8 pad_66[0x12];
    s16 value_78;
} BattleCommandSysCamera2TaskSource;

typedef struct BattleCommandSysCamera2TaskPayload {
    u8 pad_00[0x68];
    u32 flags_68;
    u8 pad_6C[0x04];
    s16 count_70;
    s16 mode_72;
    u8 pad_74[0x04];
    GuestPtr target_78;
    u8 data_7C[0x38];          /* +0x7C: the attachment matrix, a guest address */
    GuestPtr source_B4;
} BattleCommandSysCamera2TaskPayload;

typedef struct BattleCommandSysCamera2TaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandSysCamera2TaskPayload *payload_24;
} BattleCommandSysCamera2TaskTask;

typedef struct BattleCommandSysCamera2TaskTargetValue {
    s8 byte_00;
    u8 pad_01[0xEB];
    u32 flags_EC;
} BattleCommandSysCamera2TaskTargetValue;

typedef struct BattleCommandSysCamera2TaskGlobalObjectPayload {
    u8 pad_00[0x3C];
    u32 flags_3C;
} BattleCommandSysCamera2TaskGlobalObjectPayload;

typedef struct BattleCameraMode1OrbitFromParamsSettings {
    u8 pad_00[0x10];
    u32 flags_10;
    s16 start_14;
    u8 pad_16[0x02];
    s16 duration_18;
    u8 pad_1A[0x02];
    Vec3f origin_1C;
    Vec3f offset_28;
    Vec3f target_34;
    Vec3f shift_40;
    f32 angle_4C;
    u8 pad_50[0x18];
    u8 path_68[0x0C];
    f32 angle_step_74;
} BattleCameraMode1OrbitFromParamsSettings;

typedef struct BattleCameraMode1OrbitFromParamsRecord {
    s8 kind_00;
} BattleCameraMode1OrbitFromParamsRecord;

typedef struct BattleCameraMode1OrbitFromParamsModel {
    u8 pad_00[0x4C];
    BattleCameraMode1OrbitFromParamsRecord *record_4C;
} BattleCameraMode1OrbitFromParamsModel;

typedef struct BattleCameraMode1OrbitFromParamsTask {
    u8 pad_00[0x20];
    Vec3f output_20;
    Vec3f context_2C;
    Vec3f position_38;
    u8 pad_44[0x2C];
    s16 frame_70;
    s16 state_72;
    u8 pad_74[0x04];
    GuestPtr object_78;
    GuestPtr handle_7C;
    f32 start_80;
    f32 end_84;
    f32 distance_88;
    f32 distance_step_8C;
    f32 angle_90;
    f32 height_step_94;
    f32 angle_step_98;
    u8 pad_9C[0x10];
    f32 depth_step_AC;
    u8 pad_B0[0x04];
    GuestPtr settings_B4;
} BattleCameraMode1OrbitFromParamsTask;

typedef struct BattleCameraMode0PlaceFromParamsState {
    char pad_00[0x10];
    u32 flags_10;
    s16 threshold_14;
    char pad_16[0x06];
    Vec3f vector_1C;
    Vec3f vector_28;
    Vec3f vector_34;
    Vec3f vector_40;
    Vec3f vector_4C;
    Vec3f vector_58;
    char pad_64[0x04];
    Vec3f vector_68;
} BattleCameraMode0PlaceFromParamsState;

typedef struct BattleCameraMode0PlaceFromParamsObject {
    char pad_00[0x20];
    Vec3f vector_20;
    Vec3f vector_2C;
    Vec3f vector_38;
    char pad_44[0x2C];
    s16 field_70;
    s16 state_72;
    s8 mode_74;
    char pad_75[0x03];
    GuestPtr transform_78;
    GuestPtr constraint_7C;
    char pad_80[0x34];
    GuestPtr state_B4;
} BattleCameraMode0PlaceFromParamsObject;

typedef struct BattleCommandExtCharaTaskResource {
    u8 pad_00[0x02];
    s16 kind_02;
    u8 pad_04[0x4C];
    s32 flags_50;
    u8 pad_54[0x10C];
    f32 value_160;
    f32 value_164;
    u8 pad_168[0x12E];
    u8 mode_296;
} BattleCommandExtCharaTaskResource;

typedef struct BattleCommandExtCharaTaskMiddle {
    u8 pad_00[0x4C];
    BattleCommandExtCharaTaskResource *resource_4C;
} BattleCommandExtCharaTaskMiddle;

typedef struct BattleCommandExtCharaTaskConfig {
    u8 pad_00[0x10];
    u32 value_10;
    s16 threshold_14;
    s16 threshold_16;
    f32 value_18;
    f32 value_1C;
    s16 value_20;
    s16 value_22;
    s16 value_24;
    s16 value_26;
    s16 value_28;
    s16 threshold_2A;
} BattleCommandExtCharaTaskConfig;

typedef struct BattleCommandExtCharaTaskPayload {
    s16 count_00;
    u8 pad_02[0x02];
    GuestPtr object_04;
    GuestPtr object_08;
    u8 value_0C;
    u8 value_0D;
    u8 pad_0E[0x02];
    u32 value_10;
    u8 pad_14[0x04];
    f32 value_18;
    s32 value_1C;
    GuestPtr config_20;
} BattleCommandExtCharaTaskPayload;

typedef struct BattleCommandExtCharaTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandExtCharaTaskPayload *payload_24;
} BattleCommandExtCharaTaskTask;

typedef struct BattleExtCharaDeferredDrawContext {
    u32 flags_00;
    u8 pad_04[0x08];
    f32 alpha_0C;
    u8 pad_10[0x18];
} BattleExtCharaDeferredDrawContext;

typedef struct BattleExtCharaDeferredDrawState {
    u8 pad_00[0x5C];
    GuestPtr field_5C;
    GuestPtr field_60;
    u8 pad_64[0x04];
    f32 scale_68;
    u8 pad_6C[0x08];
    u8 field_74[0x10];
    u8 field_84[0xD0];
    GuestPtr field_154;
} BattleExtCharaDeferredDrawState;

typedef struct BattleExtCharaDeferredDrawInner {
    GuestPtr owner_00;
    u8 pad_04[0x04];
    GuestPtr model_08;
    u8 pad_0C[0x10];
    f32 position_1C[3];
    s32 rotation_28[3];
    f32 scale_34[3];
    u8 pad_40[0x0C];
    BattleExtCharaDeferredDrawState *state_4C;
} BattleExtCharaDeferredDrawInner;

typedef struct BattleExtCharaDeferredDrawObject {
    u8 pad_00[0x24];
    BattleExtCharaDeferredDrawInner *inner_24;
} BattleExtCharaDeferredDrawObject;

typedef struct BattleExtCharaDeferredDrawTask {
    GuestPtr object_00;
    s8 subtype_04;
    u8 mode_05;
    u8 pad_06[2];
    u32 flags_08;
    u8 pad_0C[4];
    f32 alpha_10;
    s32 value_14;
} BattleExtCharaDeferredDrawTask;

typedef struct BattleCommandScreenEffTaskResource {
    u8 pad_00[0x10];
    u32 flags_10;
    s16 threshold_14;
    s16 threshold_16;
    u8 pad_18[0x04];
    s16 start_1C;
    s16 end_1E;
    s16 initial_20;
    s16 initial_22;
    s16 initial_24;
    u8 pad_26[0x02];
    f32 value_28;
    f32 scale_2C;
    s16 angle_x_30;
    s16 angle_y_32;
    s16 duration_x_34;
    s16 duration_y_36;
    f32 value_38;
    f32 delta_3C;
    f32 value_40;
} BattleCommandScreenEffTaskResource;

typedef struct BattleCommandScreenEffTaskPayload {
    s16 count_00;
    u8 pad_02[0x1E];
    f32 value_20;
    f32 value_24;
    f32 value_28;
    f32 value_2C;
    f32 value_30;
    s16 value_34;
    s16 value_36;
    s16 value_38;
    u8 pad_3A[0x02];
    GuestPtr resource_3C;
} BattleCommandScreenEffTaskPayload;

typedef struct BattleCommandScreenEffTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandScreenEffTaskPayload *payload_24;
} BattleCommandScreenEffTaskTask;

typedef struct Packet {
    u8 bytes[8];
} Packet;

typedef struct Config {
    u8 pad0[0x10];
    u32 flags;
    u8 pad14[4];
    s16 minimum, period, start, end, delay, mode, maximum;
    u8 pad26[2];
    f32 a, b, c, d, e;
} Config;

typedef struct Data {
    s16 frame;
    u8 pad2[2];
    GuestPtr source;
    s16 timer;
    u8 padA[2];
    f32 curve[5];
    u8 pad20[4];
    f32 first, second, third;
    Packet packet;
    GuestPtr config;
} Data;

typedef struct Object {
    u8 pad0[0x18];
    u8 flags, state;
    u8 pad1A[0xA];
    Data *data;
} Object;

typedef struct Angles {
    s32 x, y, z;
} Angles;

typedef struct BattleCommandSetPoseTaskConfig {
    u8 pad0[0x18];
    s16 start;
    s16 end;
    Vec3f base;
    s16 ids[2];
    Vec3f points[2];
    s16 mode;
    u8 pad46[2];
    f32 scale;
    Vec3f offset;
    u8 pad58[0x14];
    u8 records[1];
} BattleCommandSetPoseTaskConfig;

typedef struct Entity {
    u8 id;
    u8 pad1[0x4F];
    u32 flags;
    u8 pad54[0x98];
    u32 flagsEC;
    u8 padF0[0x174];
    f32 scale;
    Vec3f vector;
    Vec3f base;
    Angles angles;
    u8 mode;
    u8 pad28D[3];
    GuestPtr records;
} Entity;

typedef struct OwnerData {
    GuestPtr model;
    u8 pad4[0x10];
    s16 count;
    u8 pad16[0x16];
    s32 angle;
    u8 pad30[0x1C];
    Entity *entity;
} OwnerData;

typedef struct Owner {
    u8 pad0[0x24];
    OwnerData *data;
} Owner;

typedef struct BattleCommandSetPoseTaskData {
    s16 frame;
    u8 pad2[2];
    f32 scale;
    GuestPtr owner;
    GuestPtr handles[2];
    u8 id;
    u8 pad15[3];
    Angles angles;
    Vec3f vector;
    s16 mode;
    u8 pad32[2];
    GuestPtr records;
    GuestPtr config;
} BattleCommandSetPoseTaskData;

typedef struct Task {
    u8 pad0[0x18];
    u8 flags;
    u8 state;
    u8 pad1A[0xA];
    BattleCommandSetPoseTaskData *data;
} Task;

typedef struct { u32 pad_00; u32 count_04; } Auxiliary;

typedef struct {
    u8 pad_000[0x154];
    GuestPtr resource_154;
} OwnerState;

typedef struct {
    u8 pad_00[0x4C];
    OwnerState *state_4C;
} OwnerPayload;

typedef struct {
    u8 pad_00[0x10];
    void *nested_10;
    u8 pad_14[0x10];
    OwnerPayload *payload_24;
} BattleAttachedEffectTweakedTaskOwner;

typedef struct BattleAttachedEffectTaskState BattleAttachedEffectTaskState;
typedef struct {
    GuestPtr object_00;
    u32 context_04;
    GuestPtr value_08;
    GuestPtr auxiliary_0C;
    GuestPtr nested_10;
    u8 pad_14[2];
    s16 value_16;
    u8 pad_18[4];
    Vec3f vector_1C;
    u32 words_28[3];
    Vec3f vector_34;
    u8 pad_40[4];
    u8 output_44;
    u8 pad_45[7];
    BattleAttachedEffectTaskState *state_4C;
    u32 resource_50;
    int marker_54;
} Payload;

typedef struct {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    Payload *payload_24;
} BattleAttachedEffectTweakedTaskTask;

typedef struct BattleAttachedEffectTaskState {
    s16 frame_00;
    s16 gate_count_02;
    GuestPtr owner_04;
    GuestPtr value_08;
    float progress_0C;
    s16 computed_10;
    u8 pad_12[2];
    float phase_14;
    s16 vector_count_18;
    s16 second_count_1A;
    Vec3f current_1C;
    GuestPtr handle_28;
    u8 auxiliary_snapshot_2C[0x0C];
    u32 reset_38;
    u8 pad_3C[4];
    float phase_step_40;
    float reset_value_44;
    Vec3f previous_48;
    Vec3f working_54;
    u8 pad_60[4];
    int latch_64;
    GuestPtr config_68;
    u32 field_6C;
} BattleAttachedEffectTaskState;

typedef struct BattleAttachedEffectTaskConfig {
    u8 pad_000[6];
    s16 field_006;
    u8 pad_008[8];
    u32 flags_010;
    s16 start_014;
    s16 end_016;
    s16 active_018;
    s16 fade_in_01A;
    s16 fade_out_01C;
    s16 parameter_01E;
    Vec3f base_020;
    Vec3f initial_02C;
    Vec3f velocity_038;
    Vec3f word_delta_044;
    Vec3f vector_delta_050;
    s16 vector_start_05C;
    s16 vector_count_05E;
    Vec3f initial_vector_060;
    Vec3f second_delta_06C;
    s16 second_start_078;
    s16 second_count_07A;
    s16 pair_07C[2];
    float phase_step_080;
    s16 word_start_084;
    s16 word_end_086;
    s16 render_value_088;
    s16 active_end_08A;
    s16 active_reset_08C;
} BattleAttachedEffectTaskConfig;

typedef struct { u32 words[10]; } RenderContext;

typedef union BattleCommandCopyPoseAndTextureTaskActorId {
    s8 signed_value;
    u8 unsigned_value;
} BattleCommandCopyPoseAndTextureTaskActorId;

typedef struct BattleCommandCopyPoseAndTextureTaskTable {
    BattleCommandCopyPoseAndTextureTaskActorId index_00;
    u8 pad_01[7];
    GuestPtr left_08;
    u8 pad_0C[0x38];
    u8 mode_44;
    u8 pad_45[0x10F];
    GuestPtr resource_154;
} BattleCommandCopyPoseAndTextureTaskTable;

struct BattleCommandCopyPoseAndTextureTaskControl {
    s16 limit_00;
    u8 pad_02[4];
    s16 flags_06;
    GuestPtr left_08;
    u8 pad_0C[0x08];
    s16 limit_14;
};

typedef struct BattleCommandCopyPoseAndTextureTaskState {
    s16 counter_00;
    u8 mode_02;
    u8 pad_03;
    GuestPtr left_04;
    GuestPtr left_08;
    GuestPtr saved_0C;
    GuestPtr outer_10;
    GuestPtr control_14;
} BattleCommandCopyPoseAndTextureTaskState;

typedef struct BattleCommandCopyPoseAndTextureTaskContainer {
    GuestPtr left_00;
    u8 pad_04[4];
    GuestPtr left_08;
    u8 pad_0C[0x38];
    u8 mode_44;
    u8 pad_45[7];
    BattleCommandCopyPoseAndTextureTaskState *state_4C;
} BattleCommandCopyPoseAndTextureTaskContainer;

struct BattleCommandCopyPoseAndTextureTaskTableContainer {
    u8 pad_00[0x08];
    GuestPtr left_08;
    u8 pad_0C[0x38];
    u8 mode_44;
    u8 pad_45[7];
    BattleCommandCopyPoseAndTextureTaskTable *table_4C;
};

typedef struct BattleCommandCopyPoseAndTextureTaskOuter {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandCopyPoseAndTextureTaskContainer *node_24;
} BattleCommandCopyPoseAndTextureTaskOuter;

typedef struct {
    float x[3];
} BattleCommandStageLight2TaskVec3;

typedef struct {
    u8 pad_00[0x14];
    s16 start_14, ends_16[3], first_duration_1C, durations_1E[3], resource_24;
    u8 pad_26[2];
    BattleCommandStageLight2TaskVec3 first_28[3], second_4C[3];
    s16 jitter_start_70[3], jitter_end_76[3];
    float jitter_scale_7C[3];
    s16 jitter_step_88[3], jitter_base_8E[3], period_94[3], count_9A;
} BattleCommandStageLight2TaskConfig;

typedef struct {
    s16 frame, tick;
    u8 pad04[4];
    BattleCommandStageLight2TaskVec3 first_step, second_step, third_step, first_value, second_value, third_value;
    BattleCommandStageLight2TaskVec3 first_target, second_target, third_target, third_default;
    u8 control;
    u8 pad81[3];
    u32 control_flags;
    s16 resource;
    u8 pad8A[2];
    BattleCommandStageLight2TaskVec3 control_third;
    u8 pad98[0x18];
    BattleCommandStageLight2TaskVec3 control_first, control_second;
    u8 padC8[0x1C];
    s16 segment;
    u8 padE6[2];
    int owns_resource, saved_resource;
    GuestPtr config;
} Work;

typedef struct {
    u8 pad[0x18];
    u8 flags, state;
    u8 pad1A[0xA];
    Work *work;
} BattleCommandStageLight2TaskTask;

typedef struct {
    u8 pad[0xC];
    BattleCommandStageLight2TaskVec3 third;
    u8 pad18[0x18];
    BattleCommandStageLight2TaskVec3 second, first;
} BattleCommandStageLight2TaskObject;

typedef struct BattleCommandGatherRingTaskTableEntry {
    u8 pad_00[0x08];
    u32 flags_08;
    u8 pad_0C[0x0C];
} BattleCommandGatherRingTaskTableEntry;

typedef struct BattleCommandGatherRingTaskObject {
    u8 pad_00[0x24];
    BattleObject *inner_24;
} BattleCommandGatherRingTaskObject;

typedef struct BattleCommandGatherRingTaskResource {
    u8 pad_00[0x14];
    u32 flags_14;
    s16 threshold_18;
    s16 threshold_1A;
    f32 value_1C;
    f32 value_20;
} BattleCommandGatherRingTaskResource;

typedef struct BattleCommandGatherRingTaskPayload {
    s16 count_00;
    u8 pad_02[0x02];
    GuestPtr target_04;
    s8 count_08;
    s8 indices_09[8];
    u8 pad_11[3];
    Vec3f positions_14[9];
    s32 rotations_80[8];
    u8 pad_A0[0x04];
    GuestPtr resource_A4;
} BattleCommandGatherRingTaskPayload;

typedef struct BattleCommandGatherRingTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandGatherRingTaskPayload *payload_24;
} BattleCommandGatherRingTaskTask;

typedef struct BattleCommandFreezeNodeChannelsTaskResource {
    u8 pad_00[0x14];
    s16 threshold_14;
    s16 threshold_16;
    s16 index_18;
} BattleCommandFreezeNodeChannelsTaskResource;

typedef struct BattleCommandFreezeNodeChannelsTaskOwner BattleCommandFreezeNodeChannelsTaskOwner;
typedef struct BattleCommandFreezeNodeChannelsTaskInner {
    u8 pad_00[0x4C];
    struct BattleCommandFreezeNodeChannelsTaskOwner *owner_4C;
} BattleCommandFreezeNodeChannelsTaskInner;

typedef struct BattleCommandFreezeNodeChannelsTaskArg1 {
    u8 pad_00[0x24];
    BattleCommandFreezeNodeChannelsTaskInner *inner_24;
} BattleCommandFreezeNodeChannelsTaskArg1;

typedef struct BattleCommandFreezeNodeChannelsTaskOwner {
    u8 pad_00[0x154];
    GuestPtr table_154;
} BattleCommandFreezeNodeChannelsTaskOwner;

typedef struct BattleCommandFreezeNodeChannelsTaskEntry {
    u8 pad_00[0x34];
} BattleCommandFreezeNodeChannelsTaskEntry;

typedef struct BattleCommandFreezeNodeChannelsTaskPayload {
    s16 count_00;
    u8 pad_02[0x02];
    GuestPtr arg1_04;
    GuestPtr data_08;
    s16 count_0C;
    s16 count_0E;
    GuestPtr resource_10;
} BattleCommandFreezeNodeChannelsTaskPayload;

typedef struct BattleCommandFreezeNodeChannelsTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandFreezeNodeChannelsTaskPayload *payload_24;
} BattleCommandFreezeNodeChannelsTaskTask;

_Static_assert(sizeof(BattleCommandAllFadeOutTaskPayload) == 0xC, "battle_command_all_fade_out_start allocates the payload at 0xC retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandAllFadeOutTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleCommandSysCamera2TaskPayload) == 0xB8, "battle_command_sys_camera2_start allocates the camera body at 0xB8 retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandSysCamera2TaskPayload, data_7C) == 0x7C, "the camera body keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCommandSysCamera2TaskTargetInner, value_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCommandSysCamera2TaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleCameraMode1OrbitFromParamsTask) == 0xB8, "the camera body is 0xB8 retail bytes");
_Static_assert(__builtin_offsetof(BattleCameraMode1OrbitFromParamsTask, start_80) == 0x80, "the camera body keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCameraMode1OrbitFromParamsModel, record_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleCameraMode0PlaceFromParamsObject) == 0xB8, "the camera body is 0xB8 retail bytes");
_Static_assert(__builtin_offsetof(BattleCameraMode0PlaceFromParamsObject, state_B4) == 0xB4, "the camera body keeps retail offsets");
_Static_assert(sizeof(BattleCommandExtCharaTaskPayload) == 0x24, "battle_command_ext_chara_start allocates the payload at 0x24 retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandExtCharaTaskResource, mode_296) == 0x296, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(BattleCommandExtCharaTaskMiddle, resource_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCommandExtCharaTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleExtCharaDeferredDrawTask) == 0x18, "the render block is battle_command_ext_chara_task's payload +0x08..+0x1F");
_Static_assert(__builtin_offsetof(BattleExtCharaDeferredDrawState, field_154) == 0x154, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(BattleExtCharaDeferredDrawInner, scale_34) == 0x34, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleExtCharaDeferredDrawInner, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleCommandScreenEffTaskPayload) == 0x40, "battle_command_screen_eff_start allocates the payload at 0x40 retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandScreenEffTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(Data) == 0x3C, "battle_command_pul_pack_start allocates the payload at 0x3C retail bytes");
_Static_assert(__builtin_offsetof(Data, packet) == 0x30, "the payload keeps retail offsets");
_Static_assert(__builtin_offsetof(Object, data) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleCommandSetPoseTaskData) == 0x3C, "battle_command_high_shd_start allocates the payload at 0x3C retail bytes");
_Static_assert(__builtin_offsetof(Entity, records) == 0x290, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(OwnerData, angle) == 0x2C, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(OwnerData, entity) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleAttachedEffectTaskState) == 0x70, "battle_command_putmodel_minus_start allocates the work record at 0x70 retail bytes");
_Static_assert(__builtin_offsetof(BattleAttachedEffectTaskState, auxiliary_snapshot_2C) == 0x2C, "the animation record battle_key_animation_step_one_stream steps is at +0x2C");
_Static_assert(__builtin_offsetof(Payload, state_4C) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(Payload, marker_54) == 0x5C, "the retail tail follows the work record");
_Static_assert(__builtin_offsetof(OwnerState, resource_154) == 0x154, "the owner's battle state keeps retail layout");
_Static_assert(__builtin_offsetof(OwnerPayload, state_4C) == 0x50, "the owner's state is its battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleCommandCopyPoseAndTextureTaskState) == 0x18, "battle_command_duplimotion_start allocates the work record at 0x18 retail bytes");
_Static_assert(__builtin_offsetof(struct BattleCommandCopyPoseAndTextureTaskControl, limit_14) == 0x14, "the config keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCommandCopyPoseAndTextureTaskTable, resource_154) == 0x154, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(BattleCommandCopyPoseAndTextureTaskContainer, state_4C) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(struct BattleCommandCopyPoseAndTextureTaskTableContainer, table_4C) == 0x50, "the target's state is its battle object's host pointer at +0x50");
_Static_assert(sizeof(Work) == 0xF4, "battle_command_stage_light2_start allocates the payload at 0xF4 retail bytes");
_Static_assert(__builtin_offsetof(Work, control) == 0x80, "the payload keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCommandStageLight2TaskTask, work) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleCommandGatherRingTaskPayload) == 0xA8, "battle_command_magic_haichi2_start allocates the payload at 0xA8 retail bytes");
_Static_assert(sizeof(BattleCommandFreezeNodeChannelsTaskPayload) == 0x14, "battle_command_parts_switch_start allocates the payload at 0x14 retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandFreezeNodeChannelsTaskOwner, table_154) == 0x154, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(BattleCommandFreezeNodeChannelsTaskInner, owner_4C) == 0x50, "the state is the battle object's host pointer at +0x50");

extern const u8 battle_gather_ring_start[12];
extern Vec3f battle_orbit_camera_origin;
extern BattleCommandRecord battle_command_records[];
extern SkiesTask *battle_character_tasks[];
extern BattleStageState battle_stage_state;
extern BattleCameraGlobals battle_camera_globals;
extern BattleGlobals battle_state;
extern u8 pad_inputs[];
extern u32 battle_debug_flags;
extern u8 acting_battle_slot;
extern s32 battle_mode_state;
extern void *battle_debug_root;
extern s32 screen_fading;
extern f32 fade_level;

extern void battle_ma_model_copy_texture_word(void *);
extern void battle_characters_set_fade_near_eye(s32 first, s32 second);
extern void battle_character_unfade(s32 first, s32 second);
extern u8 battle_key_animation_step_one_stream(void *);
extern void battle_camera_release_body(s32 kind, BattleCommandSysCamera2TaskPayload *payload);
extern void battle_camera_install_body(s32 selector, void *object);
extern int battle_slot_status_bits(u8 index, unsigned int mask);
extern void battle_character_swap_texture(void *value, int index);
extern int battle_character_is_acting(s32 value, SkiesTask *link);
extern void battle_object_copy_position_1c(SkiesTask *object, Vec3f *result);
/* skies: the definition's unused `source` pointer is passed (0), so the floats reach the registers Windows x64 reads them from (the development notes, "Windows x64 numbers argument registers by position") */
extern void battle_character_scaled_position(Vec3f *output, s32 kind, void *source, f32 angle, f32 distance);
extern s32 battle_characters_on_opposite_sides(u8 index, BattleCommandGatherRingTaskObject *target);
extern void *battle_character_resolve_partner(void *);
extern void battle_character_aim_at_last_node(void *, void *, void *);
extern void battle_object_local_to_world(Vec3f *input, Vec3f *output, SkiesTask *object);
extern BattleCommandGatherRingTaskObject *battle_character_find_by_id_or_first(s8 index);
extern void battle_two_pass_model_draw(void *owner, void *motion, f32 scale);
extern s32 battle_two_pass_enabled(void);
extern void battle_two_pass_enable(void);
extern void battle_deferred_queue_append(void (*callback)(void), void *argument, s32 flags);
extern void battle_ninja_tree_write_material_word_forward(void *owner, u32 color, s32 first, s32 second);
extern void battle_effect_set_draw_mask(int, BattleAttachedEffectTweakedTaskTask *);
extern void battle_object_bind_texture_list(void *);
extern void battle_effect_draw_quad(int, Payload *, s16, float, void *, s16, int);
extern void battle_draw_fullscreen_fade(void);
extern void battle_model_reference_draw_attached(Payload *, int, void *, void *, void *, int, float);
extern void battle_model_dispatch_op2_scalar(void *owner, void *motion, f32 scale, s32 mode);
extern void battle_model_dispatch_animation(void *owner, void *motion, f32 scale, s32 mode);
extern void battle_model_dispatch_op2_scalar_alt(void *owner, void *motion_link, f32 scale, s32 mode);
extern void battle_model_dispatch_op3_scalar(void *owner, void *motion, void *shape_motion, f32 scale, s32 mode);
extern void battle_model_dispatch_op3_scalar_alt(void *owner, void *motion_link, void *link_shape_motion, f32 scale, s32 mode);
extern void battle_render_set_secondary_mode(u32);
extern int battle_command_task_abort_check(BattleCommandExtCharaTaskConfig *config, u8 *state);
extern int battle_effect_flags_to_render_mode(u32);
extern void battle_effect_render_context_init(RenderContext *, float, u32, u8 *);
extern void battle_effect_attachment_matrix_free(s32 kind, SkiesTask *target, s16 value, void **handle);
extern void battle_effect_attachment_matrix_create(s32 kind, SkiesTask *target, int value, void **handle);
extern s16 battle_effect_keyframe_value(s16, void *, s16, s16);
extern void vec3_interpolation_deltas(BattleCommandStageLight2TaskObject *, BattleCommandStageLight2TaskVec3 *, BattleCommandStageLight2TaskVec3 *, const BattleCommandStageLight2TaskVec3 *, s16, signed char);
extern void battle_command_light_default_vector(BattleCommandStageLight2TaskVec3 *);
extern int capture_texture_setup_retry(void);
extern void battle_rumble_packet_set(const Packet *);
extern void battle_rumble_refresh_availability(void);
extern void battle_point_transform_optional(void *path, Vec3f *position, void *handle);
extern void vector_z_rotate_by_mode(Vec3f *value, s8 mode, f32 x, f32 z, f32 y);
extern int arena_allocate_filled(void **out, int size, u8 value);
extern int battle_light_registry_slot_is_free(s16);
extern void battle_light_registry_set_value(s16, int);
extern int battle_light_registry_get_value(s16);
extern BattleCommandStageLight2TaskObject *battle_descriptor_registry_entry(s16);
extern void battle_effect_channels_apply(void *);
extern void battle_model_record_read_chunk_value(void *, void *, int, int);
extern void battle_mld_file_id_release(s32 value);
extern s32 battle_mld_add_reference(s32 count);
extern void battle_vector_add(const Vec3f *source, Vec3f *destination);
extern void battle_vector_copy(const Vec3f *source, Vec3f *destination);
extern f32 battle_distance_xz(Vec3f *origin, Vec3f *point);
extern void direction_angles_from_a_to_b(Vec3f *context, Vec3f *previous, Vec3f *current);
extern void battle_ninja_trees_swap_models_with_scratch(void *left, void *right, s8 mode, void **scratch_out);
extern void ninja_records_apply_selection_bitset(void *model, void *records, s16 count, void *source, s16 size);
extern void ninja_records_allocate_from_object(void *model, void **records);
extern void battle_object_operation_return_one(void *, void *);
extern s32 battle_character_motion_matches_action(void *, s16, s16);
extern void battle_motion_matrix_remove_by_node(void *, void *, u16);
extern void battle_state_set_bit_800(void *unused, u32 *state);
extern void draw_context_pop(BattleExtCharaDeferredDrawContext *context);
extern s32 draw_context_push(BattleExtCharaDeferredDrawContext *context);
extern void draw_context_init_default(BattleExtCharaDeferredDrawContext *context);
extern void fade_start_from_black(f32 value);
extern void fade_start_to_black(f32 value);
extern void fade_request_step_flag(void);
extern void fade_restart_with_idle_dimmer(void);
extern void arena_free_list0_clone(void *records);
extern void capture_release_texture(void);
extern s32 oscillation_step(const f32 *, s32, f32 *, f32 *, f32 *, f32 *);
extern s16 chunk_edit_material_words_count_save_restore(BattleCommandFreezeNodeChannelsTaskEntry *entry, void *buffer, int channel, int mode);
extern void chunk_edit_write_material_words(BattleCommandFreezeNodeChannelsTaskEntry *entry, int value, int channel, int mode, int layer, int unused);
extern void chunk_edit_set_texture_flags_file(void *, int);
extern void chunk_edit_strip_header_bits(BattleCommandFreezeNodeChannelsTaskEntry *entry, int value, u8 mode);
extern void chunk_edit_first_drawable_chunk(void *, s16 *, int);
extern s32 game_rand(void);
extern f64 fn_802629B0(double y, double x);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern f32 angle_sine_16bit(s32 angle);
extern void render_matrix_rotate_zyx(s32 matrix, s32 x, s32 y, s32 z);
extern void render_matrix_scale(s32 matrix, f32 x, f32 y, f32 z);
extern void render_matrix_translate(s32 matrix, f32 x, f32 y, f32 z);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void render_texture_select_list(void *model);
extern void material_set_blend_override(s32 value);
extern void *memset(void *dst, s32 value, u32 size);

void battle_command_all_fade_out_task(BattleCommandAllFadeOutTaskTask *task);
void battle_command_sys_camera2_task(BattleCommandSysCamera2TaskTask *task);
void battle_camera_mode1_orbit_from_params(BattleCameraMode1OrbitFromParamsTask *task);
void battle_camera_mode0_place_from_params(BattleCameraMode0PlaceFromParamsObject *params);
void battle_command_ext_chara_task(BattleCommandExtCharaTaskTask *task);
void battle_ext_chara_deferred_draw(BattleExtCharaDeferredDrawTask *task);
void battle_command_screen_eff_task(BattleCommandScreenEffTaskTask *task);
void battle_command_pul_pack_task(Object *o);
void battle_command_set_pose_task(Task *task);
void battle_attached_effect_tweaked_task(BattleAttachedEffectTweakedTaskTask *task);
void battle_command_copy_pose_and_texture_task(BattleCommandCopyPoseAndTextureTaskOuter *outer);
void battle_command_stage_light2_task(BattleCommandStageLight2TaskTask *task);
void battle_command_gather_ring_task(BattleCommandGatherRingTaskTask *task);
void battle_command_freeze_node_channels_task(BattleCommandFreezeNodeChannelsTaskTask *task);

/* --- 0x8005CCB0: per-frame handler of the "ALL FADE OUT" command task --- */

/*
 * Departure from the decomp: the command payload (allocated 0xC retail bytes by battle_command_all_fade_out_start)
 * keeps retail layout, so its params word (+0x08, the resource entry's payload) is
 * a guest address, where the decomp's view put a host pointer at +0x08 that overran
 * the allocation.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Counts frames: at the params' start frame (+0x14) fades the screen out
 * (fade_restart_with_idle_dimmer, fade_start_to_black) and, when a main battle task exists (battle_debug_root),
 * fades it back in at their end frame (+0x16); the task ends by decrementing the
 * pending count.
 */

void battle_command_all_fade_out_task(BattleCommandAllFadeOutTaskTask *task) {
    BattleCommandAllFadeOutTaskPayload *payload = task->payload_24;

    switch (task->state_19) {
    case 0:
        if (payload->count_04 >= ((BattleCommandAllFadeOutTaskResource *)HOST(payload->resource_08))->threshold_14) {
            fade_restart_with_idle_dimmer();
            fade_start_to_black(7.5f);
            screen_fading = 1;
            fade_level = 0.0f;
            if (battle_debug_root == 0) {
                task->state_19 = 0xFA;
            } else {
                task->state_19 = 2;
            }
        }
        break;
    case 1:
        break;
    case 2:
        if (payload->count_04 >= ((BattleCommandAllFadeOutTaskResource *)HOST(payload->resource_08))->threshold_16) {
            fade_start_from_black(30.0f);
            screen_fading = 1;
            fade_level = 0.0f;
            task->state_19 = 0xFA;
        }
        break;
    case 3:
        if (screen_fading == 0) {
            fade_request_step_flag();
            task->state_19 = 0xFA;
        }
        break;
    case 0xFA:
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    payload->count_04++;
}

/* --- 0x8005CDF0: per-frame handler of the "SYS CAMERA2" camera task --- */

/*
 * Departure from the decomp: the 0xB8-byte camera body (allocated by battle_command_sys_camera2_start) keeps retail
 * layout, as battle_camera_mode1_orbit_from_params and battle_camera_mode0_place_from_params read it: its target task (+0x78),
 * attachment matrix (+0x7C) and command params (+0xB4, the resource entry's
 * payload) are guest addresses. battle_effect_attachment_matrix_create and battle_effect_attachment_matrix_free take a host `void **`
 * for the matrix, so it passes through a host local. The target's battle object
 * state is its host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Ends when the target's state has flag 0x400000 of +0xEC. State 0 (cancelled by
 * debug controls) takes the camera MLD (battle_mld_add_reference) for params flag 0x80000000
 * without a main task and attaches a matrix to the target for flag 0x80000
 * (battle_effect_attachment_matrix_create); then each frame, until the params' end frame or body flag
 * 0x20000000, runs camera mode 0 (battle_camera_mode0_place_from_params) or 1 (battle_camera_mode1_orbit_from_params), sets the camera
 * actor (battle_characters_set_fade_near_eye, battle_character_unfade) and advances the command script (battle_command_task_abort_check).
 * Teardown detaches the matrix (battle_effect_attachment_matrix_free), releases the camera (battle_camera_release_body) and
 * its MLD and decrements the pending count.
 */

void battle_command_sys_camera2_task(BattleCommandSysCamera2TaskTask *task)
{
    BattleCommandSysCamera2TaskPayload *payload = task->payload_24;
    BattleCommandSysCamera2TaskSource *source = (BattleCommandSysCamera2TaskSource *)HOST(payload->source_B4);
    SkiesTask *initial_target = (SkiesTask *)HOST(payload->target_78);
    void *handle;
    BattleCommandSysCamera2TaskTargetInner *inner = ((BattleCommandSysCamera2TaskTargetInner *)TASK_SLOT0(initial_target));
    BattleCommandSysCamera2TaskTargetValue *value = inner->value_4C;

    if ((value->flags_EC & 0x00400000) != 0) {
        task->state_19 = 0xFA;
    } else {
        battle_character_resolve_partner(initial_target);
    }

    switch (task->state_19) {
    case 0:
        if (((*(SkiesTask * *)&battle_debug_root) != 0 &&
             (((BattleCommandSysCamera2TaskGlobalObjectPayload *)TASK_SLOT0(*(SkiesTask * *)&battle_debug_root))->flags_3C & 0x80) != 0) ||
            (battle_debug_flags & 0x40000000) != 0) {
            task->state_19 = 3;
            return;
        }
        if ((source->flags_10 & 0x80000000) != 0 && (*(SkiesTask * *)&battle_debug_root) == 0) {
            battle_mld_add_reference(1);
        }
        task->state_19 = 2;
        if ((source->flags_10 & 0x00080000) != 0) {
            handle = HOST(*(GuestPtr *)payload->data_7C);
            battle_effect_attachment_matrix_create(2, (SkiesTask *)HOST(payload->target_78), source->value_64, &handle);
            *(GuestPtr *)payload->data_7C = GUEST(handle);
            goto update;
        }
        goto state2;
    case 1:
        goto update;
    case 2:
    state2:
        if (payload->count_70 >= source->value_14 &&
            (source->flags_10 & 0x80000000) != 0 && (*(SkiesTask * *)&battle_debug_root) == 0) {
            u32 flags = battle_camera_globals.flags;
            flags |= 0x40000000;
            battle_camera_globals.flags = flags;
        }
        if (source->value_14 < source->value_16 &&
            payload->count_70 >= source->value_16) {
            task->state_19 = 0xFA;
            return;
        }
        if ((payload->flags_68 & 0x20000000) != 0) {
            task->state_19 = 0xFA;
            return;
        }
        switch (source->value_78) {
        case 0:
            battle_camera_mode0_place_from_params(payload);
            break;
        case 1:
            battle_camera_mode1_orbit_from_params(payload);
            break;
        default:
            break;
        }
        if ((source->flags_10 & 0x8000) == 0) {
            battle_characters_set_fade_near_eye(((u8 *)value)[0], -1);
            battle_character_unfade(value->byte_00, 0);
        } else {
            battle_characters_set_fade_near_eye(-1, -1);
        }
        goto update;
    case 0xF9:
    case 0xFA:
        handle = HOST(*(GuestPtr *)payload->data_7C);
        battle_effect_attachment_matrix_free(2, (SkiesTask *)HOST(payload->target_78), source->value_64, &handle);
        battle_camera_release_body(1, payload);
        if ((source->flags_10 & 0x80000000) != 0 && (*(SkiesTask * *)&battle_debug_root) == 0) {
            battle_mld_file_id_release(1);
        }
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    case 3:
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

update:
    if (source->value_14 < source->value_16 &&
        payload->count_70 >= source->value_16) {
        task->state_19 = 0xFA;
        return;
    }
    if ((payload->flags_68 & 0x20000000) != 0) {
        task->state_19 = 0xFA;
        return;
    }
    if ((s32)task->state_19 >= 2 || (s32)task->state_19 < 0) {
        payload->count_70++;
    }
    battle_command_task_abort_check(source, (u8 *)&task->state_19);
}

/* --- 0x8005D108: battle camera mode 1: orbit the target from the command params --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the 0xB8-byte camera body (allocated by battle_command_sys_camera2_start,
 * run by battle_command_sys_camera2_task) keeps retail layout: its target task (+0x78), attachment
 * matrix (+0x7C) and command params (+0xB4) are guest addresses, where the decomp's
 * view put host pointers that moved every field after +0x78. The target's battle
 * object state is its host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * From the params' start frame takes the primary camera (battle_camera_install_body) and sets up
 * an orbit: start and end distance from the params' origin and target, height and
 * depth steps over their duration, start angle and angle step (randomly reversed
 * for flag 0x2000). Each frame places the camera at the orbit angle and distance
 * around the target (battle_character_scaled_position), sets its height, follows the attachment matrix
 * (battle_point_transform_optional), the depth step or the target's position (battle_object_local_to_world, battle_object_copy_position_1c)
 * for the look-at point, builds the view (direction_angles_from_a_to_b) and advances distance and
 * angle.
 */

void battle_camera_mode1_orbit_from_params(BattleCameraMode1OrbitFromParamsTask *task)
{
    BattleCameraMode1OrbitFromParamsRecord *record;
    BattleCameraMode1OrbitFromParamsSettings *settings;
    Vec3f origin;
    Vec3f probe;

    origin = battle_orbit_camera_origin;
    record = ((BattleCameraMode1OrbitFromParamsModel *)TASK_SLOT0((SkiesTask *)HOST(task->object_78)))->record_4C;
    switch (task->state_72) {
    case 0:
        if (task->frame_70 < ((BattleCameraMode1OrbitFromParamsSettings *)HOST(task->settings_B4))->start_14) {
            return;
        }
        battle_camera_install_body(1, task);
        task->start_80 = battle_distance_xz(&origin, &((BattleCameraMode1OrbitFromParamsSettings *)HOST(task->settings_B4))->origin_1C);
        if (((BattleCameraMode1OrbitFromParamsSettings *)HOST(task->settings_B4))->flags_10 & 0x40000) {
            task->end_84 = battle_distance_xz(&origin, &((BattleCameraMode1OrbitFromParamsSettings *)HOST(task->settings_B4))->target_34);
            task->distance_step_8C = (task->end_84 - task->start_80) / (f32)((BattleCameraMode1OrbitFromParamsSettings *)HOST(task->settings_B4))->duration_18;
        }
        settings = ((BattleCameraMode1OrbitFromParamsSettings *)HOST(task->settings_B4));
        if (settings->flags_10 & 0x4000) {
            task->height_step_94 = (settings->target_34.y - settings->origin_1C.y) / (f32)settings->duration_18;
        }
        settings = ((BattleCameraMode1OrbitFromParamsSettings *)HOST(task->settings_B4));
        if (settings->flags_10 & 0x20000) {
            task->depth_step_AC = (settings->shift_40.y - settings->offset_28.y) / (f32)settings->duration_18;
            battle_object_copy_position_1c(((SkiesTask *)HOST(task->object_78)), &probe);
            task->position_38.x = probe.x;
            task->position_38.z = probe.z;
            task->position_38.y = ((BattleCameraMode1OrbitFromParamsSettings *)HOST(task->settings_B4))->offset_28.y;
        }
        if (((BattleCameraMode1OrbitFromParamsSettings *)HOST(task->settings_B4))->angle_4C != 0.0f) {
            task->angle_90 = ((BattleCameraMode1OrbitFromParamsSettings *)HOST(task->settings_B4))->angle_4C;
        }
        task->angle_step_98 = ((BattleCameraMode1OrbitFromParamsSettings *)HOST(task->settings_B4))->angle_step_74;
        if ((((BattleCameraMode1OrbitFromParamsSettings *)HOST(task->settings_B4))->flags_10 & 0x2000) && game_rand() % 2 != 0) {
            task->angle_step_98 = -1.0f * ((BattleCameraMode1OrbitFromParamsSettings *)HOST(task->settings_B4))->angle_step_74;
        }
        task->distance_88 = task->start_80;
        task->state_72 = 1;
        /* fall through */
    case 1:
        battle_character_scaled_position(&task->output_20, record->kind_00, 0, task->angle_90, task->distance_88);
        task->output_20.y = ((BattleCameraMode1OrbitFromParamsSettings *)HOST(task->settings_B4))->origin_1C.y;
        if (((BattleCameraMode1OrbitFromParamsSettings *)HOST(task->settings_B4))->flags_10 & 0x4000) {
            task->output_20.y = task->height_step_94 * (f32)(task->frame_70 - ((BattleCameraMode1OrbitFromParamsSettings *)HOST(task->settings_B4))->start_14) + task->output_20.y;
        }
        settings = ((BattleCameraMode1OrbitFromParamsSettings *)HOST(task->settings_B4));
        if ((settings->flags_10 & 0x80000) && HOST(task->handle_7C) != 0) {
            battle_point_transform_optional(settings->path_68, &task->position_38, HOST(task->handle_7C));
        } else if (settings->flags_10 & 0x20000) {
            if (task->frame_70 < settings->start_14 + settings->duration_18) {
                task->position_38.y += task->depth_step_AC;
            }
        } else {
            battle_object_local_to_world(&settings->offset_28, &task->position_38, ((SkiesTask *)HOST(task->object_78)));
            battle_object_copy_position_1c(((SkiesTask *)HOST(task->object_78)), &probe);
            task->position_38.x = probe.x;
            task->position_38.z = probe.z;
        }
        direction_angles_from_a_to_b(&task->context_2C, &task->position_38, &task->output_20);
        settings = ((BattleCameraMode1OrbitFromParamsSettings *)HOST(task->settings_B4));
        if (task->frame_70 < settings->start_14 + settings->duration_18 && (settings->flags_10 & 0x40000)) {
            task->distance_88 += task->distance_step_8C;
        }
        task->angle_90 += task->angle_step_98;
        break;
    default:
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8005D47C: battle camera mode 0: place the camera from the command params --- */

/*
 * Departure from the decomp: the 0xB8-byte camera body (allocated by battle_command_sys_camera2_start,
 * run by battle_command_sys_camera2_task) keeps retail layout: its target task (+0x78), attachment
 * matrix (+0x7C) and command params (+0xB4) are guest addresses, where the decomp's
 * view put host pointers that moved the params to +0xC0.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * From the params' start frame takes the primary camera (battle_camera_install_body), picking one
 * of three eye/target pairs at random for params flag 0x2000. Each frame places the
 * eye and target: as given for flag 0x10000, else relative to the target
 * (battle_object_local_to_world), the target point following the attachment matrix (battle_point_transform_optional) for
 * flag 0x80000; then builds the view (direction_angles_from_a_to_b).
 */

void battle_camera_mode0_place_from_params(BattleCameraMode0PlaceFromParamsObject *params)
{
    BattleCameraMode0PlaceFromParamsState *state;
    u32 flags;
    const Vec3f *previous;
    const Vec3f *current;
    BattleCameraMode0PlaceFromParamsObject *object = params;

    switch (object->state_72) {
    case 0:
        if (object->field_70 < ((BattleCameraMode0PlaceFromParamsState *)HOST(object->state_B4))->threshold_14) {
            return;
        }
        battle_camera_install_body(1, object);
        object->state_72 = 1;
        if ((((BattleCameraMode0PlaceFromParamsState *)HOST(object->state_B4))->flags_10 & 0x2000) != 0) {
            object->mode_74 = game_rand() % 3;
        }
        /* fall through */
    case 1:
        state = ((BattleCameraMode0PlaceFromParamsState *)HOST(object->state_B4));
        flags = state->flags_10;
        if ((flags & 0x2000) != 0) {
            switch (object->mode_74) {
            case 0:
                previous = &state->vector_1C;
                current = &state->vector_28;
                break;
            case 1:
                previous = &state->vector_34;
                current = &state->vector_40;
                break;
            case 2:
                previous = &state->vector_4C;
                current = &state->vector_58;
                break;
            }
        } else {
            previous = &state->vector_1C;
            current = &state->vector_28;
        }

        if ((flags & 0x10000) != 0) {
            battle_vector_copy(previous, &object->vector_20);
            battle_vector_copy(current, &object->vector_38);
        } else {
            battle_object_local_to_world(previous, &object->vector_20, HOST(object->transform_78));
            if ((((BattleCameraMode0PlaceFromParamsState *)HOST(object->state_B4))->flags_10 & 0x80000) != 0 &&
                HOST(object->constraint_7C) != 0) {
                battle_point_transform_optional(&((BattleCameraMode0PlaceFromParamsState *)HOST(object->state_B4))->vector_68, &object->vector_38,
                             HOST(object->constraint_7C));
            } else {
                battle_object_local_to_world(current, &object->vector_38, HOST(object->transform_78));
            }
        }

        direction_angles_from_a_to_b(&object->vector_2C, &object->vector_38, &object->vector_20);
        break;
    default:
        break;
    }
}

/* --- 0x8005D614: per-frame handler of the "EXT CHARA" command task --- */

/*
 * Departure from the decomp: the command payload (allocated 0x24 retail bytes by battle_command_ext_chara_start)
 * keeps retail layout: its owner task (+0x04), the render block's object (+0x08,
 * read by battle_ext_chara_deferred_draw as a guest address) and its params (+0x20, the resource
 * entry's payload) are guest addresses. The owner's battle object state is its host
 * pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * See the comment above the function.
 */

/*
 * "EXT CHARA" task: after the start threshold, queue the battle_ext_chara_deferred_draw
 * model render each frame with a sine-driven alpha, until the config
 * end frame (+0x16, < 900).
 */
void battle_command_ext_chara_task(BattleCommandExtCharaTaskTask *task) {
    BattleCommandExtCharaTaskPayload *payload = task->payload_24;
    BattleCommandExtCharaTaskConfig *config = (BattleCommandExtCharaTaskConfig *)HOST(payload->config_20);
    SkiesTask *object = (SkiesTask *)HOST(payload->object_04);
    BattleCommandExtCharaTaskResource *resource = ((BattleCommandExtCharaTaskMiddle *)TASK_SLOT0(object))->resource_4C;

    switch (task->state_19) {
    case 0:
        payload->object_08 = GUEST(object);
        /* The payload from +0x08 is the battle_ext_chara_deferred_draw render block. */
        payload->value_1C = config->value_26 << 11;
        payload->value_1C |= config->value_28 << 8;
        payload->value_18 = config->value_1C;
        payload->value_0D = config->value_20;
        payload->value_10 = config->value_10;
        task->state_19 = 1;
        /* fall through */
    case 1:
        if (payload->count_00 >= config->threshold_14) {
            task->state_19 = 2;
            resource->flags_50 |= 0x02000000;
        }
        break;
    case 2: {
        f32 current_value;
        if (config->threshold_2A != 0 &&
            payload->count_00 >= config->threshold_2A) {
            current_value = payload->value_18;
            if (current_value >= 0.0f) {
                payload->value_18 = 0.0f;
                goto update_resource;
            }
        }
        {
            /* lbl_80348888 = 182.04445, lbl_80348884 = 1.5, lbl_80348880 = 1.0. */
            s32 frame = (s32)(182.04445f * payload->count_00);
            f32 frame_value = (f32)frame;
            s32 angle =
                (s32)(frame_value * config->value_18 * 1.5f);
            payload->value_18 = 1.0f - angle_sine_16bit(angle);
            if (payload->value_18 > 0.0f) {
                if (config->threshold_2A != 0 &&
                    payload->count_00 >= config->threshold_2A) {
                    payload->value_18 = 0.0f;
                } else {
                    /* lbl_80348874 = -1.0. */
                    payload->value_18 *= -1.0f;
                }
            }
        }
    update_resource:
        resource->flags_50 |= 0x02000000;
        payload->value_0C = resource->mode_296;
        if (config->value_22 > config->threshold_14 &&
            payload->count_00 >= config->value_22) {
            payload->value_0D = config->value_24;
        }
        /* End frame +0x16; 900 or more means no end frame. */
        if (payload->count_00 >= config->threshold_16 &&
            config->threshold_16 < 900) {
            resource->flags_50 &= ~0x02000000u;
            resource->value_164 = 0.0f;
            task->state_19 = 0xFA;
        }
        battle_deferred_queue_append(battle_ext_chara_deferred_draw, &payload->object_08, 0);
        /* Battle phase 4, kind 157: extra hook (meaning unknown). */
        if (battle_mode_state == 4 && resource->kind_02 == 157) {
            battle_two_pass_enable();
        }
        break;
    }
    case 0xF9:
        resource->flags_50 &= ~0x02000000u;
        /* fall through */
    case 0xFA:
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    payload->count_00++;
    battle_command_task_abort_check(config, &task->state_19);
}

/* --- 0x8005D8F8: deferred draw of an "EXT CHARA" command's extra copy of a character model --- */

/*
 * Departure from the decomp: the render block is battle_command_ext_chara_task's
 * command payload from +0x08 in retail layout, so its object word (+0x00) is a
 * guest address. The object's battle object keeps its model reference in retail
 * layout (battle_object.h): its model and resource words (+0x00, +0x08) are guest
 * addresses, its rotation (+0x28) is three 32-bit angles (render_matrix_rotate_zyx takes them as
 * ints; the decomp declares pointers, which would move every later field), and its
 * state stays the host pointer at +0x50. The 0x29C battle state keeps retail
 * layout: its animation records (+0x5C, +0x60) and node table (+0x154) are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * For a non-negative subtype, loads the object's textures and draws its model again
 * with the block's alpha: with flag 0x8000 as a translucent colour (battle_ninja_tree_write_material_word_forward),
 * else with the state's node colours (battle_state_set_bit_800). It sets the block's blend
 * value, builds the model matrix from the object's position, rotation and scale,
 * and draws the model per subtype (static, posed or animated with the state's
 * animation records), or through battle_two_pass_model_draw when battle_two_pass_enabled says so.
 */

void battle_ext_chara_deferred_draw(BattleExtCharaDeferredDrawTask *task)
{
    BattleExtCharaDeferredDrawContext context;
    BattleExtCharaDeferredDrawInner *inner;
    BattleExtCharaDeferredDrawObject *object;
    BattleExtCharaDeferredDrawState *state;
    u8 mode;
    void *owner;
    f32 scale;
    u8 alpha;

    if (task->subtype_04 >= 0) {
        object = (BattleExtCharaDeferredDrawObject *)HOST(task->object_00);
        inner = object->inner_24;
        state = inner->state_4C;
        render_texture_select_list(HOST(inner->model_08));
        scale = state->scale_68;
        owner = HOST(object->inner_24->owner_00);
        draw_context_init_default(&context);
        if ((task->flags_08 & 0x8000) == 0) {
            battle_state_set_bit_800(HOST(state->field_154), (u32 *)&context);
            context.alpha_0C = task->alpha_10;
        } else {
            alpha = 0xFF - (s32)(255.0f * task->alpha_10);
            if (alpha >= 0xFF) {
                alpha = 0xFE;
            }
            battle_ninja_tree_write_material_word_forward(owner, 0xFFFFFF00 | alpha, -1, 0);
        }
        mode = task->mode_05;
        context.flags_00 |= 0x8000U;
        material_set_blend_override(task->value_14);
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        if (draw_context_push(&context) != 0) {
            render_matrix_translate(0, inner->position_1C[0], inner->position_1C[1], inner->position_1C[2]);
            render_matrix_rotate_zyx(0, inner->rotation_28[0], inner->rotation_28[1], inner->rotation_28[2]);
            render_matrix_scale(0, inner->scale_34[0], inner->scale_34[1], inner->scale_34[2]);
            if (battle_two_pass_enabled() != 0) {
                battle_two_pass_model_draw(owner, HOST(state->field_5C), scale);
            } else {
                switch (task->subtype_04) {
                case 0:
                    battle_model_dispatch_op3_scalar_alt(owner, state->field_74, state->field_84, scale, mode);
                    break;
                case 1:
                    battle_model_dispatch_op2_scalar(owner, state->field_74, scale, mode);
                    break;
                case 2:
                    battle_model_dispatch_op3_scalar(owner, HOST(state->field_5C), HOST(state->field_60), scale, mode);
                    break;
                case 4:
                    battle_model_dispatch_animation(owner, HOST(state->field_5C), scale, mode);
                    break;
                case 3:
                    battle_model_dispatch_op2_scalar_alt(owner, HOST(state->field_5C), scale, mode);
                    break;
                }
            }
            draw_context_pop(&context);
        }
        render_matrix_pop();
    }
}

/* --- 0x8005DB1C: per-frame handler of the "SCREEN EFF" command task --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the command payload (allocated 0x40 retail bytes by battle_command_screen_eff_start)
 * keeps retail layout, so its params word (+0x3C, the resource entry's payload) is
 * a guest address, where the decomp's view put a host pointer at +0x40, past the
 * allocation. The owner task word at +0x04 is not read here.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Sets up a screen overlay from the params (size, three colour values, alpha); from
 * the params' start frame claims the overlay (flag 0x40000000 of the battle flags,
 * capture_texture_setup_retry) and each frame sways its position by the params' amplitudes
 * (angle_sine_16bit), fades its alpha over the params' fade window and queues
 * battle_draw_fullscreen_fade with the block at +0x10, until the end frame or the flag is cleared.
 * Teardown releases the overlay for params flag 0x8000 (capture_release_texture) and decrements
 * the pending count.
 */

void battle_command_screen_eff_task(BattleCommandScreenEffTaskTask *task) {
    BattleCommandScreenEffTaskPayload *payload = task->payload_24;
    BattleCommandScreenEffTaskResource *resource = (BattleCommandScreenEffTaskResource *)HOST(payload->resource_3C);

    switch (task->state_19) {
    case 0:
        payload->value_20 = resource->value_28;
        payload->value_34 = resource->initial_20;
        payload->value_36 = resource->initial_22;
        payload->value_38 = resource->initial_24;
        payload->value_30 = resource->value_38;
        task->state_19 = 1;
        if (capture_texture_setup_retry() == 0) {
            task->state_19 = 3;
            return;
        }
        /* fall through */
    case 1:
        if (payload->count_00 < resource->threshold_14) {
            break;
        }
        if ((battle_state.flags & 0x40000000) == 0) {
            if (capture_texture_setup_retry() == 0) {
                task->state_19 = 3;
                return;
            }
            task->state_19 = 2;
            battle_state.flags |= 0x40000000;
        } else {
            task->state_19 = 2;
        }
        /* fall through */
    case 2:
        payload->value_24 = (f32)resource->angle_x_30;
        payload->value_28 = (f32)resource->angle_y_32;
        if (resource->duration_x_34 != 0) {
            f32 angle = angle_sine_16bit(
                (s32)(resource->scale_2C * (f32)payload->count_00 *
                      182.04445f));
            payload->value_24 = (f32)resource->duration_x_34 * angle +
                                payload->value_24;
        }
        if (resource->duration_y_36 != 0) {
            f32 angle = angle_sine_16bit(
                (s32)(resource->scale_2C * (f32)payload->count_00 *
                      182.04445f));
            payload->value_28 = (f32)resource->duration_y_36 * angle +
                                payload->value_28;
        }
        if (payload->count_00 == resource->start_1C &&
            resource->value_38 != resource->value_40) {
            if (resource->delta_3C == 0.0f) {
            } else {
                payload->value_30 = resource->value_40;
            }
        }
        if (payload->count_00 >= resource->start_1C &&
            payload->count_00 < resource->end_1E) {
            payload->value_30 += resource->delta_3C;
        }
        if ((battle_state.flags & 0x40000000) == 0) {
            task->state_19 = 0xFA;
            break;
        }
        if (payload->count_00 >= resource->threshold_16 &&
            resource->threshold_16 < 0x384) {
            task->state_19 = 0xFA;
        }
        battle_deferred_queue_append(battle_draw_fullscreen_fade, (u8 *)payload + 0x10, 0);
        break;
    case 0xF9:
    case 0xFA:
        if ((resource->flags_10 & 0x00008000) != 0) {
            battle_state.flags &= ~0x40000000u;
            capture_release_texture();
        }
        /* fall through */
    case 3:
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    payload->count_00++;
    battle_command_task_abort_check(resource, &task->state_19);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8005DEB8: per-frame handler of the "PUL PACK" command task (controller rumble --- */

/*
 * Departure from the decomp: the command payload (allocated 0x3C retail
 * bytes by battle_command_pul_pack_start) keeps retail layout, so its owner task (+0x04) and params
 * (+0x38, the resource entry's payload) are guest addresses, where the decomp's
 * view put host pointers that moved every field after +0x04.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Unless battle flag 0x10000 is set, starts rumble (battle_rumble_refresh_availability) and waits for the
 * params' delay or, with params flag 0x8000, for the owner to enter action 11, 32
 * or 12. Then plays the params' rumble curve (oscillation_step) or fixed pattern (modes
 * 2/3/6/7) into the rumble packet (battle_rumble_packet_set) every period frames until the end
 * frame, stops it and decrements the pending count; advances the command script
 * each frame.
 */

void battle_command_pul_pack_task(Object *o) {
    Data *d = o->data;
    Config *config = (Config *)HOST(d->config);
    s32 ready = 0;
    Packet packet = d->packet;
    f32 value;
    switch (o->state) {
    case 0:
        if (*(u32 *)(((u8 *)&battle_state) + 0x6C) & 0x10000) {
            o->state = 250;
            return;
        }
        battle_rumble_refresh_availability();
        o->state = 1;
    case 1:
        if (config->flags & 0x8000) {
            void *source = battle_character_resolve_partner(HOST(d->source));
            if (battle_character_motion_matches_action(source, 11, -1) || battle_character_motion_matches_action(source, 32, -1) ||
                battle_character_motion_matches_action(source, 12, -1))
                ready = 1;
        } else if (d->frame >= config->delay)
            ready = 1;
        if (ready) {
            d->curve[0] = config->a;
            d->curve[3] = config->d;
            d->curve[1] = config->b;
            d->curve[2] = config->c;
            if (!(config->flags & 0x2000))
                d->curve[4] = config->e;
            d->timer = config->period;
            d->frame = 0;
            if (config->start != 0) {
                switch (config->mode) {
                case 0:
                case 1:
                case 4:
                case 5: {
                    s16 i;
                    value = 0.0f;
                    for (i = 0; i < config->start; i++)
                        oscillation_step(d->curve, i, &d->first, &d->second, &d->third,
                                    &value);
                    if (i)
                        d->frame = 1;
                    break;
                }
                }
            }
            o->state = 2;
        } else
            d->frame++;
        break;
    case 2:
        if (d->frame >= config->end - config->start) {
            o->state = 250;
            packet.bytes[1] = 0;
            packet.bytes[2] = 0;
            packet.bytes[4] = 0;
            battle_rumble_packet_set(&packet);
        } else {
            switch (config->mode) {
            case 0:
            case 1:
            case 4:
            case 5:
                value = (s8)packet.bytes[2];
                if (!oscillation_step(d->curve, d->frame, &d->first, &d->second, &d->third,
                                 &value)) {
                    packet.bytes[2] = 0;
                    packet.bytes[1] = 0;
                    packet.bytes[4] = 0;
                    o->state = 250;
                } else {
                    packet.bytes[1] = 0;
                    packet.bytes[4] = 0;
                    switch (config->mode) {
                    default:
                    case 0:
                    case 4:
                        packet.bytes[2] = (s32)value;
                        if (config->mode < 4)
                            packet.bytes[1] = 1;
                        break;
                    case 1:
                    case 5:
                        packet.bytes[2] = (s32)value;
                        if ((s8)packet.bytes[2] < 0)
                            packet.bytes[2] *= -1;
                        if (config->mode < 4)
                            packet.bytes[1] = 1;
                        break;
                    }
                }
                break;
            default:
                packet.bytes[2] = (s32)config->c;
                packet.bytes[4] = config->maximum;
                switch (config->mode) {
                case 2:
                case 6:
                    if (config->mode < 4)
                        packet.bytes[1] = 9;
                    else
                        packet.bytes[1] = 8;
                    break;
                case 3:
                case 7:
                    if (config->mode < 4)
                        packet.bytes[1] = 0x81;
                    else
                        packet.bytes[1] = 0x80;
                    break;
                }
                o->state = 3;
                break;
            }
        }
        packet.bytes[3] = config->minimum;
        d->packet = packet;
        battle_rumble_packet_set(&packet);
        d->timer--;
        if (d->timer <= 0) {
            d->frame++;
            d->timer = config->period;
        }
        break;
    case 3:
        if (d->frame >= config->end - config->start) {
            o->state = 250;
            packet.bytes[1] = 0;
            packet.bytes[2] = 0;
            packet.bytes[4] = 0;
            battle_rumble_packet_set(&packet);
        }
        d->timer--;
        if (d->timer <= 0) {
            d->frame++;
            d->timer = config->period;
        }
        break;
    case 249:
        packet.bytes[1] = 0;
        packet.bytes[2] = 0;
        packet.bytes[4] = 0;
        battle_rumble_packet_set(&packet);
    case 250:
        o->flags |= 0x40;
        (*(s32 *)(((u8 *)&battle_state) + 0x1C4))--;
        return;
    }
    battle_command_task_abort_check(config, &o->state);
}

/* --- 0x8005E42C: per-frame handler of a command task that sets an actor's pose records and orientation --- */

/*
 * Departure from the decomp: the command payload (allocated
 * 0x3C retail bytes by battle_command_high_shd_start) keeps retail layout, so its owner task, two
 * attachment matrices, pose records and config words (+0x08, +0x0C, +0x10, +0x34,
 * +0x38) are guest addresses; battle_effect_attachment_matrix_create, battle_effect_attachment_matrix_free and ninja_records_allocate_from_object write host
 * pointers, so they go through a host local. The owner's battle object keeps its
 * model reference in retail layout (battle_object.h): its model word (+0x00) is a
 * guest address and its state stays the host pointer at +0x50. The battle state
 * keeps retail layout: its pose records (+0x290) are a guest address.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Ends when the owner's state has flag 0x400000 without 0x80000. State 0 attaches
 * matrices to the config's two joints (modes 0, 1), sets the scale and base, builds
 * the pose records from the owner's model (ninja_records_allocate_from_object), publishes them in the
 * state (+0x290) and applies the config's records (ninja_records_apply_selection_bitset). State 1, from the
 * start frame, sets the orientation per mode: along the line between the two joint
 * points (modes 0, 1) or a fixed axis (2, 3, 4). State 2 marks the state (flag
 * 0x04000000), follows scale and mode changes and copies the orientation into the
 * state until the end frame. States 249/250 detach the matrices, free the records
 * (unpublishing them) and kill the task.
 */

void battle_command_set_pose_task(Task *task)
{
    BattleCommandSetPoseTaskData *d = task->data;
    Owner *owner = (Owner *)HOST(d->owner);
    BattleCommandSetPoseTaskConfig *config = (BattleCommandSetPoseTaskConfig *)HOST(d->config);
    void *handle;
    Entity *e = owner->data->entity;
    /* Matching-only storage: retail's frame is 0x50
     * (stmw r25 at +0x34) but only the two points at +0x08/+0x14 are used.  The
     * locals block must be 29..44 bytes and CW drops unused locals that are not
     * address-taken, so the address-taken array carries the reservation.
     * Element 2 is never accessed. */
    Vec3f points[3];
    s16 i;

    if ((e->flagsEC & 0x400000) && !(e->flags & 0x80000)) {
        task->state = 250;
    }

    switch (task->state) {
    case 0:
        d->id = e->id;
        switch (config->mode) {
        case 0:
        case 1:
            for (i = 0; i < 2; i++) {
                if (config->ids[i]) {
                    handle = HOST(d->handles[i]);
                    ((void (*)(u32, Owner *, u32, void **))battle_effect_attachment_matrix_create)(2, owner, config->ids[i], &handle);
                    d->handles[i] = GUEST(handle);
                }
            }
            break;
        }
        d->scale = config->scale;
        e->scale = config->scale;
        d->scale = config->scale;
        battle_vector_copy(&config->base, &e->base);
        ninja_records_allocate_from_object(HOST(owner->data->model), &handle);
        d->records = GUEST(handle);
        e->records = d->records;
        ninja_records_apply_selection_bitset(HOST(owner->data->model), HOST(d->records), owner->data->count, config->records, 0x1E0);
        task->state = 1;
        break;
    case 1:
        if (d->frame < config->start) {
            break;
        }
        e->mode = config->mode;
        d->mode = config->mode;
        switch (e->mode) {
        case 0:
        case 1:
            for (i = 0; i < 2; i++) {
                if (d->handles[i]) {
                    battle_point_transform_optional(&config->points[i], &points[i], HOST(d->handles[i]));
                } else {
                    battle_vector_copy(&config->points[i], &points[i]);
                }
                points[i].y = config->points[0].y;
            }
            direction_angles_from_a_to_b(&d->angles, &points[0], &points[1]);
            d->angles.y -= owner->data->angle;
            switch (e->mode) {
            case 0:
                d->angles.z = 0x4000;
                break;
            default:
                d->angles.z = -0x4000;
                break;
            }
            d->vector.x = 0.0f;
            d->vector.y = 1.0f;
            d->vector.z = 1.0f;
            break;
        case 3:
            d->angles.x = 0x4000;
            d->vector.x = 1.0f;
            d->vector.y = 1.0f;
            d->vector.z = 0.0f;
            break;
        case 4:
            d->angles.x = -0x4000;
            d->vector.x = 1.0f;
            d->vector.y = 1.0f;
            d->vector.z = 0.0f;
            break;
        case 2:
            d->vector.x = 1.0f;
            d->vector.y = 0.0f;
            d->vector.z = 1.0f;
            break;
        }
        battle_vector_add(&config->offset, &d->vector);
        task->state = 2;
    case 2:
        e->flags |= 0x04000000U;
        if (d->frame >= config->end && config->end > config->start) {
            task->state = 250;
        }
        if (config->scale != d->scale) {
            e->scale = config->scale;
            d->scale = config->scale;
        }
        if (e->mode != d->mode) {
            switch (e->mode) {
            case 0:
            case 1:
                for (i = 0; i < 2; i++) {
                    if (!d->handles[i]) {
                        if (config->ids[i]) {
                            handle = HOST(d->handles[i]);
                            ((void (*)(u32, Owner *, u32, void **))battle_effect_attachment_matrix_create)(2, owner, config->ids[i], &handle);
                            d->handles[i] = GUEST(handle);
                        }
                    }
                }
                break;
            }
            task->state = 1;
            d->mode = e->mode;
            return;
        }
        switch (e->mode) {
        case 0:
        case 1:
            d->vector.x = 0.0f;
            d->vector.y = 1.0f;
            d->vector.z = 1.0f;
            break;
        case 3:
            d->angles.x = 0x4000;
            d->vector.x = 1.0f;
            d->vector.y = 1.0f;
            d->vector.z = 0.0f;
            break;
        case 4:
            d->angles.x = -0x4000;
            d->vector.x = 1.0f;
            d->vector.y = 1.0f;
            d->vector.z = 0.0f;
            break;
        case 2:
            d->vector.x = 1.0f;
            d->vector.y = 0.0f;
            d->vector.z = 1.0f;
            break;
        }
        battle_vector_add(&config->offset, &d->vector);
        battle_vector_copy(&d->vector, &e->vector);
        battle_vector_copy(&config->base, &e->base);
        e->angles.x = d->angles.x;
        e->angles.y = d->angles.y;
        e->angles.z = d->angles.z;
        d->mode = e->mode;
        break;
    case 249:
    case 250:
        for (i = 0; i < 2; i++) {
            if (d->handles[i]) {
                handle = HOST(d->handles[i]);
                ((void (*)(u32, Owner *, u32, void **))battle_effect_attachment_matrix_free)(2, owner, config->ids[i], &handle);
            }
        }
        if (d->records) {
            if (e->records == d->records) {
                e->records = 0;
            }
            arena_free_list0_clone(HOST(d->records));
        }
        e->flags &= ~0x04000000U;
        task->flags |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    }
    d->frame++;
    battle_command_task_abort_check(config, &task->state);
}

/* --- 0x8005E9D4: per-frame handler of a model or billboard effect attached to a battle actor, with per-model render tweaks --- */

#define battle_attached_effect_tweaked_task_config ((BattleAttachedEffectTaskConfig *)HOST(state->config_68))

/*
 * Departure from the decomp: the
 * payload is a host battle object (battle_object.h): its model, resource, animation
 * and handle words (+0x00, +0x08, +0x0C, +0x10) are guest addresses in the retail
 * model reference, its 0x70-byte work record (allocated by battle_command_putmodel_minus_start) is the host
 * pointer at +0x50 and its retail tail is at host +0x58: the model id there (+0x50,
 * the battle_attached_effect_tweaked_task_config's +0x08 word) is 32 bits, not a pointer, and battle_mld_add_reference/battle_mld_file_id_release
 * take it as an id. The handle is a host registry node (BattleResourceNode): its
 * model file is at host +0x08 and its flags (retail +0x3C) at host +0x50. The work
 * record keeps retail layout, so its owner, attachment matrix, node and battle_attached_effect_tweaked_task_config
 * words (+0x04, +0x08, +0x28, +0x68) are guest addresses, and the animation record
 * embedded at +0x2C starts with battle_model_record_read_chunk_value's 32-bit guest address; battle_effect_attachment_matrix_create,
 * battle_effect_attachment_matrix_free and battle_object_operation_return_one write host pointers, so they go through a host local.
 * The resource's first word (a guest address in the relocated model data) is read
 * with HOST(). The owner's battle state keeps retail layout (+0x154 a guest
 * address).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 references the battle_attached_effect_tweaked_task_config's model, records its id in the payload and, for a
 * colour-held model (flag 0x8000), saves the resource's colour word. State 1, from
 * the start frame, attaches a matrix to the owner (battle_effect_attachment_matrix_create), sets the rotation,
 * fade, scale counts and animation (battle_model_record_read_chunk_value) from the battle_attached_effect_tweaked_task_config and finds the
 * model's first node for the colour pair; two models get battle_attached_effect_tweaked_task_config flag 0x2000. State
 * 3 steps the animation (battle_key_animation_step_one_stream) or follows the owner per the attach mode,
 * fades in and out (ending after the fade-out), moves, rotates and scales the
 * effect by the battle_attached_effect_tweaked_task_config's deltas and draws it as a billboard (battle_effect_draw_quad) or a
 * model (battle_model_reference_draw_attached), with per-model output, blend and height tweaks. States
 * 0xF9/0xFA restore the colour word and node flag, release the model, detach the
 * matrix, free the work record and kill the task.
 */

void battle_attached_effect_tweaked_task(BattleAttachedEffectTweakedTaskTask *task)
{
    Payload *payload = task->payload_24;
    BattleAttachedEffectTaskState *state = payload->state_4C;
    int saved_output;
    void *pointer;
    {
    int restore_position = 0;
    float saved_position;

    switch (task->state_19) {
    case 0:
        battle_mld_add_reference(*(u32 *)((u8 *)battle_attached_effect_tweaked_task_config + 8));
        if ((battle_attached_effect_tweaked_task_config->flags_010 & 0x00008000) != 0 &&
            (battle_attached_effect_tweaked_task_config->flags_010 & 0x04000000) == 0 &&
            payload->object_00 != 0) {
            state->field_6C = *(u32 *)((u8 *)HOST(*(GuestPtr *)HOST(payload->value_08)) + 8);
        }
        task->state_19 = 1;
        task->payload_24->resource_50 =
            *(u32 *)((u8 *)battle_attached_effect_tweaked_task_config + 8);
        task->payload_24->marker_54 = -1;
        /* fall through */
    case 1:
        if (state->frame_00 >= battle_attached_effect_tweaked_task_config->start_014) {
            pointer = HOST(state->value_08);
            battle_effect_attachment_matrix_create(battle_attached_effect_tweaked_task_config->flags_010, HOST(state->owner_04),
                    battle_attached_effect_tweaked_task_config->parameter_01E, &pointer);
            state->value_08 = GUEST(pointer);
        {
            float factor = 182.04445f;
            payload->words_28[0] = (int)(factor * battle_attached_effect_tweaked_task_config->initial_02C.x);
            payload->words_28[1] = (int)(factor * battle_attached_effect_tweaked_task_config->initial_02C.y);
            payload->words_28[2] = (int)(factor * battle_attached_effect_tweaked_task_config->initial_02C.z);
        }
        if (state->frame_00 >= battle_attached_effect_tweaked_task_config->active_018) {
            if (battle_attached_effect_tweaked_task_config->fade_in_01A != 0) {
                state->progress_0C = -1.0f +
                    1.0f / (float)battle_attached_effect_tweaked_task_config->fade_in_01A;
            } else {
                state->progress_0C = -1.0f;
            }
        } else {
            state->progress_0C = -1.0f;
        }
        battle_vector_copy(&battle_attached_effect_tweaked_task_config->initial_vector_060, &payload->vector_34);
        state->vector_count_18 = battle_attached_effect_tweaked_task_config->vector_count_05E;
        state->second_count_1A = battle_attached_effect_tweaked_task_config->second_count_07A;
        battle_model_record_read_chunk_value(((BattleResourceNode *)HOST(payload->nested_10))->model_08,
                    &payload->auxiliary_0C, 0, payload->value_16);
        *(GuestPtr *)&state->auxiliary_snapshot_2C[0] = payload->auxiliary_0C;
        state->phase_step_40 = battle_attached_effect_tweaked_task_config->phase_step_080;
        if (battle_attached_effect_tweaked_task_config->pair_07C[0] != 0 || battle_attached_effect_tweaked_task_config->pair_07C[1] != 0) {
            pointer = HOST(state->handle_28);
            battle_object_operation_return_one(HOST(payload->object_00), &pointer);
            state->handle_28 = GUEST(pointer);
            chunk_edit_set_texture_flags_file(HOST(payload->object_00), 0);
        }
        battle_vector_copy(&battle_attached_effect_tweaked_task_config->base_020, &state->current_1C);
        if (battle_attached_effect_tweaked_task_config->active_end_08A >= battle_attached_effect_tweaked_task_config->active_reset_08C) {
            battle_attached_effect_tweaked_task_config->active_reset_08C = battle_attached_effect_tweaked_task_config->end_016;
        }
            task->state_19 = 3;
        }
        switch ((int)payload->resource_50) {
        case 0x1972B:
        case 0x1970F:
            battle_attached_effect_tweaked_task_config->field_006 |= 0x2000;
            break;
        }
        break;

    case 3: {
        battle_vector_copy(&state->current_1C, &state->working_54);
        if ((battle_attached_effect_tweaked_task_config->flags_010 & 0x04000000) != 0 || payload->object_00 == 0) {
            if (payload->auxiliary_0C != 0) {
                if (battle_key_animation_step_one_stream(&state->auxiliary_snapshot_2C) == 1 &&
                    (battle_attached_effect_tweaked_task_config->flags_010 & 0x08000000) == 0) {
                    state->reset_value_44 = 0.0f;
                    state->reset_38 = 0;
                }
                battle_vector_copy(&state->previous_48, &state->current_1C);
                battle_vector_add(&state->working_54, &state->current_1C);
            }
        }

        if (state->frame_00 >= battle_attached_effect_tweaked_task_config->active_018 &&
            state->progress_0C < 0.0f &&
            state->frame_00 < battle_attached_effect_tweaked_task_config->end_016) {
            state->progress_0C += 1.0f / (float)battle_attached_effect_tweaked_task_config->fade_in_01A;
            if (state->progress_0C > 0.0f) {
                state->progress_0C = 0.0f;
            }
        }
        if (state->frame_00 >= battle_attached_effect_tweaked_task_config->end_016 &&
            battle_attached_effect_tweaked_task_config->start_014 < battle_attached_effect_tweaked_task_config->end_016) {
            if (battle_attached_effect_tweaked_task_config->fade_out_01C != 0) {
                state->progress_0C -= 1.0f / (float)battle_attached_effect_tweaked_task_config->fade_out_01C;
                if (state->progress_0C <= -1.0f) {
                    state->progress_0C = -1.0f;
                    task->state_19 = 0xFA;
                }
            } else {
                task->state_19 = 0xFA;
            }
        }

        if (state->value_08 == 0) {
            switch (battle_attached_effect_tweaked_task_config->flags_010 & 0xF) {
            case 3:
                battle_character_aim_at_last_node(&state->current_1C, &payload->vector_1C,
                            HOST(state->owner_04));
                break;
            case 0:
                battle_object_local_to_world(&state->current_1C, &payload->vector_1C,
                            HOST(state->owner_04));
                break;
            case 1:
                battle_vector_copy(&state->current_1C, &payload->vector_1C);
                break;
            }
        } else {
            battle_vector_copy(&state->current_1C, &payload->vector_1C);
        }
        battle_vector_copy(&state->working_54, &state->current_1C);

        if ((battle_attached_effect_tweaked_task_config->flags_010 & 0xF) != 3 &&
            state->frame_00 >= battle_attached_effect_tweaked_task_config->active_end_08A &&
            state->frame_00 < battle_attached_effect_tweaked_task_config->active_reset_08C) {
            state->current_1C.x += battle_attached_effect_tweaked_task_config->velocity_038.x;
            state->current_1C.y += battle_attached_effect_tweaked_task_config->velocity_038.y;
            state->current_1C.z += battle_attached_effect_tweaked_task_config->velocity_038.z;
        }
        if (battle_attached_effect_tweaked_task_config->word_start_084 == battle_attached_effect_tweaked_task_config->word_end_086 ||
            (battle_attached_effect_tweaked_task_config->word_end_086 > state->frame_00 &&
             battle_attached_effect_tweaked_task_config->word_start_084 <= state->frame_00)) {
            float factor = 182.04445f;
            payload->words_28[0] += (int)(factor * battle_attached_effect_tweaked_task_config->word_delta_044.x);
            payload->words_28[1] += (int)(factor * battle_attached_effect_tweaked_task_config->word_delta_044.y);
            payload->words_28[2] += (int)(factor * battle_attached_effect_tweaked_task_config->word_delta_044.z);
        }
        if (state->vector_count_18 > 0 &&
            state->frame_00 >= battle_attached_effect_tweaked_task_config->vector_start_05C) {
            payload->vector_34.x += battle_attached_effect_tweaked_task_config->vector_delta_050.x;
            payload->vector_34.y += battle_attached_effect_tweaked_task_config->vector_delta_050.y;
            payload->vector_34.z += battle_attached_effect_tweaked_task_config->vector_delta_050.z;
            state->vector_count_18--;
        }
        if (state->second_count_1A > 0 &&
            state->frame_00 >= battle_attached_effect_tweaked_task_config->second_start_078) {
            payload->vector_34.x += battle_attached_effect_tweaked_task_config->second_delta_06C.x;
            payload->vector_34.y += battle_attached_effect_tweaked_task_config->second_delta_06C.y;
            payload->vector_34.z += battle_attached_effect_tweaked_task_config->second_delta_06C.z;
            state->second_count_1A--;
        }
        if (payload->vector_34.x < 0.0f) payload->vector_34.x = 0.0f;
        if (payload->vector_34.y < 0.0f) payload->vector_34.y = 0.0f;
        if (payload->vector_34.z < 0.0f) payload->vector_34.z = 0.0f;

        state->computed_10 = -1;
        if (payload->auxiliary_0C != 0 &&
            (((BattleResourceNode *)HOST(payload->nested_10))->flags_50 & 0x40000000) == 0) {
            float phase = state->phase_14 + battle_attached_effect_tweaked_task_config->phase_step_080;
            state->phase_14 = phase;
            if (state->phase_14 >=
                (float)((Auxiliary *)HOST(payload->auxiliary_0C))->count_04 - 1.0f) {
                if ((battle_attached_effect_tweaked_task_config->flags_010 & 0x08000000) != 0) {
                    state->phase_14 =
                        (float)((Auxiliary *)HOST(payload->auxiliary_0C))->count_04 - 1.0f;
                } else {
                    state->phase_14 = 0.0f;
                }
            }
        }
        if (battle_attached_effect_tweaked_task_config->pair_07C[0] != 0 || battle_attached_effect_tweaked_task_config->pair_07C[1] != 0) {
            s16 values[2];
            if (state->latch_64 != 0 ||
                (((BattleResourceNode *)HOST(payload->nested_10))->flags_50 & 0x80000000) == 0) {
                if (state->latch_64 == 0 && (battle_attached_effect_tweaked_task_config->flags_010 & 0x20) != 0) {
                    state->latch_64 = 1;
                    ((BattleResourceNode *)HOST(payload->nested_10))->flags_50 |= 0x80000000;
                }
                values[0] = battle_attached_effect_tweaked_task_config->pair_07C[0];
                values[1] = battle_attached_effect_tweaked_task_config->pair_07C[1];
                chunk_edit_first_drawable_chunk(HOST(state->handle_28), values, 0);
            }
        }

        battle_effect_set_draw_mask(1, task);
        if ((battle_attached_effect_tweaked_task_config->flags_010 & 0x04000000) != 0 || payload->object_00 == 0) {
            int special = 0;
            int mode;

            if ((battle_attached_effect_tweaked_task_config->flags_010 & 0x20000000) != 0) special = 1;
            if (state->computed_10 < 0) state->computed_10 = 0;
            mode = battle_effect_flags_to_render_mode(battle_attached_effect_tweaked_task_config->flags_010);
            battle_effect_draw_quad(special, payload, state->computed_10,
                        state->progress_0C, HOST(state->value_08),
                        battle_attached_effect_tweaked_task_config->render_value_088, mode);
        } else {
            RenderContext context;
            GuestPtr result;
            int render_flag;

            draw_context_init_default(&context);
            saved_output = payload->output_44;
            battle_effect_render_context_init(&context, state->progress_0C, battle_attached_effect_tweaked_task_config->flags_010,
                        &payload->output_44);
            switch ((u32)payload->resource_50) {
            case 0x198FC:
            case 0x19908:
            case 0x199D3:
            case 0x19D6F:
            case 0x4F5880:
            case 0x4F58F0:
            case 0x4F5954:
            case 0x4F59AC:
            case 0x4F5A1C:
            case 0x4F5A79:
                payload->output_44 = 0;
                break;
            case 0x1912C:
            case 0x19578:
            case 0x19579:
            case 0x1957A:
            case 0x1958E:
            case 0x19643:
            case 0x19783:
            case 0x19834:
            case 0x19835:
            case 0x19866:
            case 0x19913:
            case 0x19964:
            case 0x19C31:
            case 0x19C80:
            case 0x19C87:
            case 0x19CED:
            case 0x16EC73:
            case 0x16EC88:
                context.words[2] |= 0x800;
                break;
            }
            if (draw_context_push(&context) != 0) {
                if (0x927C0 <= (int)payload->resource_50 &&
                    (int)payload->resource_50 <= 0x92838) {
                    saved_position = payload->vector_1C.y;
                    restore_position = 1;
                    payload->vector_1C.y += 0.2f;
                }
                {
                    int index = (s8)acting_battle_slot;
                    if (battle_command_records[index].value == 0x1B &&
                        index == 4) {
                        if ((u32)task->payload_24->resource_50 == 0x19838) {
                            saved_position = payload->vector_1C.y;
                            restore_position = 1;
                            payload->vector_1C.y -= 0.4f;
                        }
                        if ((u32)task->payload_24->resource_50 == 0x19835) {
                            battle_render_set_secondary_mode(0x20004000);
                        }
                    }
                }
                if ((battle_attached_effect_tweaked_task_config->flags_010 & 0x8000) != 0) {
                    battle_ma_model_copy_texture_word(HOST(payload->value_08));
                }
                battle_object_bind_texture_list(HOST(payload->value_08));
                result = 0;
                battle_model_record_read_chunk_value(((BattleResourceNode *)HOST(payload->nested_10))->model_08,
                            &result, 1, payload->value_16);
                render_flag = 0;
                if ((battle_attached_effect_tweaked_task_config->flags_010 & 0x2000) != 0) render_flag = 1;
                battle_model_reference_draw_attached(payload, state->computed_10, HOST(state->value_08),
                            HOST(payload->auxiliary_0C), HOST(result), render_flag,
                            state->phase_14);
                ((void (*)(int))draw_context_pop)(0);
                if (restore_position != 0) {
                    payload->vector_1C.y = saved_position;
                }
            }
            payload->output_44 = saved_output;
        }
        battle_effect_set_draw_mask(0, task);
        state->gate_count_02++;
        break;
    }

    case 0xF9:
    case 0xFA:
        if ((battle_attached_effect_tweaked_task_config->flags_010 & 0x00008000) != 0 &&
            (battle_attached_effect_tweaked_task_config->flags_010 & 0x04000000) == 0 &&
            payload->object_00 != 0) {
            *(u32 *)((u8 *)HOST(*(GuestPtr *)HOST(payload->value_08)) + 8) = state->field_6C;
        }
        if (state->latch_64 != 0) {
            u32 flags = ((BattleResourceNode *)HOST(payload->nested_10))->flags_50;
            ((BattleResourceNode *)HOST(payload->nested_10))->flags_50 =
                (flags << 1) >> 1;
        }
        battle_mld_file_id_release(*(u32 *)((u8 *)battle_attached_effect_tweaked_task_config + 8));
        pointer = HOST(state->value_08);
        battle_effect_attachment_matrix_free(battle_attached_effect_tweaked_task_config->flags_010, HOST(state->owner_04),
                    battle_attached_effect_tweaked_task_config->parameter_01E, &pointer);
        arena_free_list0_clone(state);
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;

    default:
        break;
    }

    state->frame_00++;
    battle_command_task_abort_check(battle_attached_effect_tweaked_task_config, &task->state_19);
    }
}

/* --- 0x8005F640: per-frame handler of a command task that dresses the target in a copied model's pose and texture --- */

/*
 * Departure from the decomp: the payload is a host
 * battle object (battle_object.h): its model and resource words (+0x00, +0x08) are
 * guest addresses in the retail model reference and its 0x18-byte work record
 * (allocated by battle_command_duplimotion_start) is the host pointer at +0x50. The work record keeps
 * retail layout, so its pose buffers, saved resource, target task and config words
 * (+0x04..+0x14) are guest addresses; ninja_records_allocate_from_object and battle_ninja_trees_swap_models_with_scratch write host
 * pointers, so they go through host locals. The target's battle object keeps its
 * model reference in retail layout (its resource word +0x08 is swapped as a guest
 * address) and its 0x29C battle state keeps retail layout: its node table (+0x154)
 * is a guest address, which the host view would move to +0x158. The config's +0x08
 * word is a 4-byte slot, so its +0x14 limit stays at retail +0x14.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * At the config's frame it saves the target's resource and draw mode, builds pose
 * records from the payload's model (ninja_records_allocate_from_object), maps them onto the target's node
 * table (battle_ninja_trees_swap_models_with_scratch mode 0), and gives the target the payload's resource in draw
 * mode 4. State 2 ends the effect when the target loses status 0x10 (or the debug
 * flag is set). State 250 restores the target's resource, pose and mode, frees the
 * buffers and the work record and kills the task. With config flag 0x2000 it
 * reports activity through the globals' +0x1CC flags and can pause in state 3.
 */

void battle_command_copy_pose_and_texture_task(BattleCommandCopyPoseAndTextureTaskOuter *outer) {
    BattleCommandCopyPoseAndTextureTaskState *state;
    BattleCommandCopyPoseAndTextureTaskContainer *container;
    BattleCommandCopyPoseAndTextureTaskTable *table;
    struct BattleCommandCopyPoseAndTextureTaskTableContainer *node;
    struct BattleCommandCopyPoseAndTextureTaskControl *control;
    void *pose;
    void *scratch;

    container = outer->node_24;
    state = container->state_4C;
    control = (struct BattleCommandCopyPoseAndTextureTaskControl *)HOST(state->control_14);
    node = ((struct BattleCommandCopyPoseAndTextureTaskTableContainer *)TASK_SLOT0((SkiesTask *)HOST(state->outer_10)));
    table = node->table_4C;

    switch (outer->state_19) {
    case 0:
        outer->state_19 = 1;
        /* fall through */
    case 1:
        if (state->counter_00 < control->limit_14) {
            break;
        }
        outer->state_19 = 2;
        container->mode_44 = 4;
        state->saved_0C = ((struct BattleCommandCopyPoseAndTextureTaskTableContainer *)TASK_SLOT0((SkiesTask *)HOST(state->outer_10)))->left_08;
        state->mode_02 = ((struct BattleCommandCopyPoseAndTextureTaskTableContainer *)TASK_SLOT0((SkiesTask *)HOST(state->outer_10)))->mode_44;
        ninja_records_allocate_from_object(HOST(container->left_00), &pose);
        state->left_08 = GUEST(pose);
        scratch = HOST(state->left_04);
        battle_ninja_trees_swap_models_with_scratch(pose, HOST(table->resource_154), 0,
                    &scratch);
        state->left_04 = GUEST(scratch);
        ((struct BattleCommandCopyPoseAndTextureTaskTableContainer *)TASK_SLOT0((SkiesTask *)HOST(state->outer_10)))->left_08 = container->left_08;
        ((struct BattleCommandCopyPoseAndTextureTaskTableContainer *)TASK_SLOT0((SkiesTask *)HOST(state->outer_10)))->mode_44 = 4;
        /* fall through */
    case 2:
        if (battle_debug_root != 0) {
            if ((*(u32 *)(pad_inputs + 0x78) & 0x20) != 0) {
                outer->state_19 = 250;
            }
        } else if (battle_slot_status_bits(table->index_00.unsigned_value, 0x10) == 0) {
            outer->state_19 = 250;
        }
        break;
    case 3:
        if ((battle_state.command_flags & 0x40) == 0) {
            break;
        }
        outer->state_19 = 1;
        state->counter_00 = control->limit_14;
        break;

    case 250:
        node->left_08 = state->saved_0C;
        battle_character_swap_texture(HOST(state->outer_10), -1);
        ((struct BattleCommandCopyPoseAndTextureTaskTableContainer *)TASK_SLOT0((SkiesTask *)HOST(state->outer_10)))->mode_44 = state->mode_02;
        scratch = HOST(state->left_04);
        battle_ninja_trees_swap_models_with_scratch(HOST(state->left_08), HOST(table->resource_154), 2,
                    &scratch);
        arena_free_list0_clone(HOST(state->left_04));
        arena_free_list0_clone(HOST(state->left_08));
        arena_free_list0_clone(state);
        outer->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;

    default:
        break;
    }

    state->counter_00++;
    if ((control->flags_06 & 0x2000) != 0) {
        switch (outer->state_19) {
        case 2:
            if (battle_character_is_acting(table->index_00.signed_value, (SkiesTask *)HOST(state->outer_10)) == 0) {
                break;
            }
            /* fall through */
        default:
            battle_state.command_flags |= 0x10;
            break;
        case 1:
            break;
        }

        if ((battle_state.command_flags & 0x80) != 0 &&
            (battle_state.command_flags & 0x40) == 0) {
            switch (outer->state_19) {
            case 1:
                outer->state_19 = 3;
                break;
            default:
                break;
            }
        }
    }

    return;
}

/* --- 0x8005F8D8: per-frame handler of the "STAGE LIGHT2" command task --- */

/*
 * Departure from the decomp: the command payload (allocated 0xF4 retail bytes by battle_command_stage_light2_start)
 * keeps retail layout, so its owner task word (+0x04, inside the pad) and its
 * params word (+0xF0, the resource entry's payload) are guest addresses, where the
 * decomp's view put a host pointer at +0xF0 that overran the allocation.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * From the params' start frame takes stage light `resource` (+0x24; only light 0 is
 * driven, saving and claiming it on the first segment) and, per segment,
 * interpolates its three vectors (vec3_interpolation_deltas) toward the params' values over the
 * segment's duration, then back to the saved values on the last one; each frame
 * publishes them with a period flag and a sine jitter in the params' window
 * (battle_effect_channels_apply), and advances the command script. Teardown restores the light,
 * clears stage flag 0x02000000 and decrements the pending count.
 */

void battle_command_stage_light2_task(BattleCommandStageLight2TaskTask *task) {
    Work *w = task->work;
    BattleCommandStageLight2TaskConfig *config = (BattleCommandStageLight2TaskConfig *)HOST(w->config);
    s16 index = config->resource_24;
    BattleCommandStageLight2TaskObject *object;
    s16 i;
    switch (task->state) {
    case 0:
        if (w->frame < config->start_14)
            break;
        if (battle_light_registry_slot_is_free(index) == 0) {
            battle_stage_state.flags |= 0x02000000U;
            if (index == 0) {
                if (w->segment == 0) {
                    w->saved_resource = battle_light_registry_get_value(index);
                    w->owns_resource = 1;
                    battle_light_registry_set_value(index, 1);
                }
                battle_command_light_default_vector(&w->third_default);
                object = battle_descriptor_registry_entry(index);
                if (w->segment == 0) {
                    battle_vector_copy(&object->first, &w->second_target);
                    battle_vector_copy(&object->second, &w->first_target);
                    battle_vector_copy(&object->third, &w->third_target);
                }
                if (config->first_duration_1C != 0 && w->segment == 0) {
                    vec3_interpolation_deltas(object, &w->second_step, &w->second_value,
                                &config->second_4C[w->segment], config->first_duration_1C,
                                0);
                    vec3_interpolation_deltas(object, &w->first_step, &w->first_value,
                                &config->first_28[w->segment], config->first_duration_1C,
                                1);
                    vec3_interpolation_deltas(object, &w->third_step, &w->third_value, &w->third_default,
                                config->first_duration_1C, 2);
                } else {
                    w->first_value.x[0] = config->first_28[w->segment].x[0];
                    w->second_value.x[0] = config->second_4C[w->segment].x[0];
                    w->third_value.x[0] = w->third_default.x[0];
                    w->first_value.x[1] = config->first_28[w->segment].x[1];
                    w->second_value.x[1] = config->second_4C[w->segment].x[1];
                    w->third_value.x[1] = w->third_default.x[1];
                    w->first_value.x[2] = config->first_28[w->segment].x[2];
                    w->second_value.x[2] = config->second_4C[w->segment].x[2];
                    w->third_value.x[2] = w->third_default.x[2];
                }
            } else {
                task->state = 0xFA;
                return;
            }
        }
        task->state = 2;
        break;
    case 2:
        if (w->segment == 0 && w->frame < config->start_14 + config->first_duration_1C) {
            w->first_value.x[0] += w->first_step.x[0];
            w->second_value.x[0] += w->second_step.x[0];
            w->third_value.x[0] += w->third_step.x[0];
            w->first_value.x[1] += w->first_step.x[1];
            w->second_value.x[1] += w->second_step.x[1];
            w->third_value.x[1] += w->third_step.x[1];
            w->first_value.x[2] += w->first_step.x[2];
            w->second_value.x[2] += w->second_step.x[2];
            w->third_value.x[2] += w->third_step.x[2];
        }
        if (w->frame >= config->ends_16[w->segment] + config->durations_1E[w->segment]) {
            w->segment++;
            if (w->segment >= config->count_9A) {
                if (w->owns_resource)
                    battle_light_registry_set_value(index, w->saved_resource);
                task->state = 0xFA;
            } else
                task->state = 0;
        } else if (w->frame == config->ends_16[w->segment]) {
            object = battle_descriptor_registry_entry(index);
            if (config->durations_1E[w->segment] != 0) {
                if (battle_light_registry_slot_is_free(index) == 0) {
                    if (config->count_9A != 0) {
                        if (config->count_9A - 1 == w->segment) {
                            vec3_interpolation_deltas(object, &w->second_step, &w->second_value,
                                        &w->second_target, config->durations_1E[w->segment],
                                        4);
                            vec3_interpolation_deltas(object, &w->first_step, &w->first_value,
                                        &w->first_target, config->durations_1E[w->segment],
                                        4);
                            vec3_interpolation_deltas(object, &w->third_step, &w->third_value,
                                        &w->third_target, config->durations_1E[w->segment],
                                        4);
                        } else {
                            vec3_interpolation_deltas(object, &w->second_step, &w->second_value,
                                        &config->second_4C[w->segment + 1],
                                        config->durations_1E[w->segment], 4);
                            vec3_interpolation_deltas(object, &w->first_step, &w->first_value,
                                        &config->first_28[w->segment + 1],
                                        config->durations_1E[w->segment], 4);
                            vec3_interpolation_deltas(object, &w->third_step, &w->third_value,
                                        &w->third_value, config->durations_1E[w->segment],
                                        4);
                        }
                    } else {
                        vec3_interpolation_deltas(object, &w->second_step, &w->second_value,
                                    &w->second_target, config->durations_1E[w->segment], 4);
                        vec3_interpolation_deltas(object, &w->first_step, &w->first_value, &w->first_target,
                                    config->durations_1E[w->segment], 4);
                        vec3_interpolation_deltas(object, &w->third_step, &w->third_value, &w->third_target,
                                    config->durations_1E[w->segment], 4);
                    }
                }
            } else {
                w->segment++;
                if (w->segment >= config->count_9A)
                    task->state = 0xFA;
                else
                    task->state = 0;
            }
        } else if (w->frame > config->ends_16[w->segment]) {
            for (i = 0; i < 3; i++) {
                w->first_value.x[i] += w->first_step.x[i];
                w->second_value.x[i] += w->second_step.x[i];
                w->third_value.x[i] += w->third_step.x[i];
                if (config->count_9A - 1 == w->segment) {
                    if (w->first_step.x[i] > 0.0f) {
                        if (w->first_value.x[i] > w->first_target.x[i])
                            w->first_value.x[i] = w->first_target.x[i];
                    } else if (w->first_step.x[i] < 0.0f) {
                        if (w->first_value.x[i] < w->first_target.x[i])
                            w->first_value.x[i] = w->first_target.x[i];
                    }
                    if (w->second_step.x[i] > 0.0f) {
                        if (w->second_value.x[i] > w->second_target.x[i])
                            w->second_value.x[i] = w->second_target.x[i];
                    } else if (w->second_step.x[i] < 0.0f) {
                        if (w->second_value.x[i] < w->second_target.x[i])
                            w->second_value.x[i] = w->second_target.x[i];
                    }
                    if (w->third_step.x[i] > 0.0f) {
                        if (w->third_value.x[i] > w->third_target.x[i])
                            w->third_value.x[i] = w->third_target.x[i];
                    } else if (w->third_step.x[i] < 0.0f) {
                        if (w->third_value.x[i] < w->third_target.x[i])
                            w->third_value.x[i] = w->third_target.x[i];
                    }
                }
            }
        }
        w->control_flags = 0;
        w->control = 4;
        w->resource = config->resource_24;
        battle_vector_copy(&w->second_value, &w->control_second);
        battle_vector_copy(&w->first_value, &w->control_first);
        battle_vector_copy(&w->third_value, &w->control_third);
        if (config->period_94[w->segment] != 0) {
            if (w->tick % config->period_94[w->segment] == 0)
                w->control_flags |= 0x40000000U;
        } else
            w->control_flags |= 0x40000000U;
        if (w->frame >= config->jitter_start_70[w->segment] &&
            w->frame < config->jitter_end_76[w->segment]) {
            float jitter =
                config->jitter_scale_7C[w->segment] *
                angle_sine_16bit(
                    (int)(182.04445f * (config->jitter_base_8E[w->segment] +
                                          w->tick * config->jitter_step_88[w->segment])));
            w->control_second.x[0] += jitter;
            w->control_second.x[1] += jitter;
            w->control_second.x[2] += jitter;
            w->control_first.x[0] += jitter;
            w->control_first.x[1] += jitter;
            w->control_first.x[2] += jitter;
        }
        battle_effect_channels_apply(&w->control);
        w->tick++;
        break;
    case 0xF9:
        if (w->owns_resource)
            battle_light_registry_set_value(index, w->saved_resource);
    case 3:
    case 0xFA:
        battle_stage_state.flags &= ~0x02000000U;
        task->flags |= 0x40;
        (*(struct { u8 pad[0x1C4]; int pending; } *)&battle_state).pending--;
        return;
    default:
        break;
    }
    w->frame++;
    battle_command_task_abort_check(config, &task->state);
}

/* --- 0x800601C0: per-frame handler of a command task that gathers members in a ring around the target --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the command payload (allocated 0xA8
 * retail bytes by battle_command_magic_haichi2_start) keeps retail layout, so its target task and config
 * words (+0x04, +0xA4) are guest addresses. The members' 0x29C battle states keep
 * retail layout: their records (+0xDC) are a guest address, which the host view
 * would move to +0xE0 along with every later field.
 * The SDK's atan2 is declared with the double parameters the bridge defines
 * (decision 0013).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 picks up to eight members: those the target affects (config flag
 * 0x40000000), else those it does not affect whose current record lacks flag
 * 0x01000000. At the first threshold it saves each one's position and rotation,
 * places them evenly on a ring of the config's radius (the target at the centre
 * with flag 0x08000000), optionally facing the centre, and holds them (state flag
 * 0x40000000). At the second threshold it restores them. States 0xF9/0xFA kill the
 * task.
 */

void battle_command_gather_ring_task(BattleCommandGatherRingTaskTask *task) {
    Vec3f value;
    BattleCommandGatherRingTaskPayload *payload;
    BattleCommandGatherRingTaskObject *target;
    BattleObject *target_inner;
    BattleState *target_state;
    BattleState *candidate_state;
    BattleCommandGatherRingTaskResource *resource;
    s16 selected = 0;
    s16 i;

    value = *(const Vec3f *)battle_gather_ring_start;
    payload = task->payload_24;
    target = (BattleCommandGatherRingTaskObject *)HOST(payload->target_04);
    resource = (BattleCommandGatherRingTaskResource *)HOST(payload->resource_A4);
    target_inner = target->inner_24;
    target_state = target_inner->state;

    switch (task->state_19) {
    case 0:
        battle_mld_add_reference(1);
        payload->indices_09[0] = -1;
        payload->indices_09[1] = -1;
        payload->indices_09[2] = -1;
        payload->indices_09[3] = -1;
        payload->indices_09[4] = -1;
        payload->indices_09[5] = -1;
        payload->indices_09[6] = -1;
        payload->indices_09[7] = -1;
        for (i = 0; i < 12; i++) {
            BattleCommandGatherRingTaskObject *object = (BattleCommandGatherRingTaskObject *)battle_character_tasks[i];
            if (object != 0) {
                candidate_state = object->inner_24->state;
                if ((resource->flags_14 & 0x40000000) != 0) {
                    if (battle_characters_on_opposite_sides(candidate_state->slot, target) != 0) {
                        payload->indices_09[selected++] = candidate_state->slot;
                    }
                } else if (battle_characters_on_opposite_sides(candidate_state->slot, target) == 0 &&
                           (((BattleCommandGatherRingTaskTableEntry *)HOST(candidate_state->records))[candidate_state->record_index].flags_08 & 0x01000000) == 0) {
                    payload->indices_09[selected++] = candidate_state->slot;
                }
            }
            if (selected >= 8) {
                break;
            }
        }
        payload->count_08 = selected;
        task->state_19 = 1;
        break;

    case 1:
        if (payload->count_00 < resource->threshold_18) {
            break;
        }
        {
            f32 fraction;
            s16 position;
            if ((resource->flags_14 & 0x40000000) == 0 &&
                (resource->flags_14 & 0x08000000) != 0) {
                fraction = 360.0f / (f32)(payload->count_08 - 1);
            } else {
                fraction = 360.0f / (f32)payload->count_08;
            }
            for (i = 0, position = 0; i < 8; i++) {
                if (payload->indices_09[i] >= 0) {
                    BattleCommandGatherRingTaskObject *object = battle_character_find_by_id_or_first(payload->indices_09[i]);
                    candidate_state = object->inner_24->state;
                    battle_vector_copy(&object->inner_24->ref.position, &payload->positions_14[i]);
                    payload->rotations_80[selected] = object->inner_24->ref.rotation[1];
                    memset(&value, 0, 12);
                    if (payload->count_08 > 1) {
                        if ((resource->flags_14 & 0x40000000) == 0 &&
                            (resource->flags_14 & 0x08000000) != 0 &&
                            candidate_state->slot == target_state->slot) {
                            battle_vector_copy(&value, &object->inner_24->ref.position);
                        } else {
                            vector_z_rotate_by_mode(&value, 0, 0.0f,
                                         (f32)position * fraction + resource->value_20,
                                         resource->value_1C);
                            battle_vector_copy(&value, &object->inner_24->ref.position);
                            position++;
                        }
                    } else {
                        battle_vector_copy(&value, &object->inner_24->ref.position);
                    }
                    if ((resource->flags_14 & 0x20000000) != 0) {
                        f32 angle = (f32)fn_802629B0(value.x, -value.z);
                        object->inner_24->ref.rotation[1] = -(s32)(10430.381f * angle);
                    } else {
                        object->inner_24->ref.rotation[1] = 0;
                    }
                    candidate_state->flags_F0 |= 0x40000000;
                    candidate_state->fade = 0.0f;
                    selected++;
                }
            }
        }
        task->state_19 = 2;
        /* fall through */

    case 2:
        if (payload->count_00 == resource->threshold_1A) {
            for (i = 0; i < 8; i++) {
                if (payload->indices_09[i] >= 0) {
                    BattleCommandGatherRingTaskObject *object = battle_character_find_by_id_or_first(payload->indices_09[i]);
                    candidate_state = object->inner_24->state;
                    battle_vector_copy(&payload->positions_14[i], &object->inner_24->ref.position);
                    object->inner_24->ref.rotation[1] = payload->rotations_80[i];
                    candidate_state->flags_F0 &= ~0x40000000;
                }
            }
            task->state_19 = 0xFA;
        }
        break;

    case 0xF9:
    case 0xFA:
        battle_mld_file_id_release(1);
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;

    default:
        break;
    }

    payload->count_00++;
    battle_command_task_abort_check(resource, &task->state_19);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8006065C: per-frame handler of a command task that freezes a node's animation channels for a while --- */

/*
 * Departure from the decomp: the command payload (allocated
 * 0x14 retail bytes by battle_command_parts_switch_start) keeps retail layout, so its owner task,
 * saved-key buffer and config words (+0x04, +0x08, +0x10) are guest addresses;
 * arena_allocate_filled's buffer is stored through a host local. The owner's 0x29C battle
 * state keeps retail layout: its node table (+0x154) is a guest address, which the
 * host view would move to +0x158.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Works on the config's node (0x34-byte stride) of the owner's node table. State 0
 * saves the node's two animation channels into a buffer (chunk_edit_material_words_count_save_restore mode 0),
 * ending at once when they are empty. At the first threshold it sets the node's
 * flag 0x800 and holds both layers (chunk_edit_write_material_words); at the second it restores the
 * channels from the buffer. States 0xF9/0xFA restore if needed, free the buffer and
 * kill the task.
 */

void battle_command_freeze_node_channels_task(BattleCommandFreezeNodeChannelsTaskTask *task) {
    BattleCommandFreezeNodeChannelsTaskPayload *payload = task->payload_24;
    BattleCommandFreezeNodeChannelsTaskResource *resource = (BattleCommandFreezeNodeChannelsTaskResource *)HOST(payload->resource_10);
    BattleCommandFreezeNodeChannelsTaskEntry *entry = (BattleCommandFreezeNodeChannelsTaskEntry *)HOST(((BattleCommandFreezeNodeChannelsTaskArg1 *)HOST(payload->arg1_04))->inner_24->owner_4C->table_154) +
                             resource->index_18;
    void *data;

    switch (task->state_19) {
    case 0:
        payload->count_0C = chunk_edit_material_words_count_save_restore(entry, 0, 0, 0);
        payload->count_0E += chunk_edit_material_words_count_save_restore(entry, 0, 1, 0);
        if ((payload->count_0C + payload->count_0E) == 0) {
            task->state_19 = 0xFA;
            return;
        }

        arena_allocate_filled(&data,
                    (payload->count_0C + payload->count_0E) * 4, 0);
        payload->data_08 = GUEST(data);
        chunk_edit_material_words_count_save_restore(entry, HOST(payload->data_08), 0, 0);
        chunk_edit_material_words_count_save_restore(entry, (u8 *)HOST(payload->data_08) + payload->count_0C * 4, 1, 0);
        task->state_19 = 1;
        break;

    case 1:
        if (payload->count_00 >= resource->threshold_14) {
            chunk_edit_strip_header_bits(entry, 0x800, 0);
            chunk_edit_write_material_words(entry, -0x100, 0, 1, 0, 0);
            chunk_edit_write_material_words(entry, -0x100, 0, 1, 1, 0);
            task->state_19 = 2;
            break;
        }
        break;

    case 2:
        if (payload->count_00 >= resource->threshold_16) {
            chunk_edit_material_words_count_save_restore(entry, HOST(payload->data_08), 0, 1);
            chunk_edit_material_words_count_save_restore(entry, (u8 *)HOST(payload->data_08) + payload->count_0C * 4, 1, 1);
            task->state_19 = 0xFA;
            break;
        }
        break;

    case 0xF9:
        chunk_edit_material_words_count_save_restore(entry, HOST(payload->data_08), 0, 1);
        chunk_edit_material_words_count_save_restore(entry, (u8 *)HOST(payload->data_08) + payload->count_0C * 4, 1, 1);
        /* fall through */
    case 0xFA:
        if (payload->data_08 != 0) {
            arena_free_list0_clone(HOST(payload->data_08));
        }
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;

    default:
        break;
    }

    payload->count_00++;
    battle_command_task_abort_check(resource, &task->state_19);
}
