/*
 * command_fades: the "RANGE FADE" command task and "CALL CHARA", which loads and summons a character..
 */

#include "guest.h"
#include "battle_object.h"
#include "battle_resource.h"
#include "task.h"
#include "battle_files.h"
#include "battle_globals.h"
#include "battle_slot.h"

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef float f32;
typedef signed int s32;

typedef struct BattleCommandRangeFadeTaskActor {
    s8 id;
    u8 pad_01[0xEF];
    u32 flags_F0;
    u8 pad_F4[0x70];
    f32 value_164;
} BattleCommandRangeFadeTaskActor;

typedef struct BattleCommandRangeFadeTaskPayload {
    u8 pad_00[0x4C];
    BattleCommandRangeFadeTaskActor *actor_4C;
} BattleCommandRangeFadeTaskPayload;

typedef struct BattleCommandRangeFadeTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 phase_19;
    u8 pad_1A[10];
    void *payload_24;
} BattleCommandRangeFadeTaskTask;

typedef struct BattleCommandRangeFadeTaskConfig {
    u8 pad_00[0x10];
    u32 flags_10;
    s16 start1_14;
    s16 duration1_16;
    s16 start2_18;
    s16 duration2_1A;
    u16 mode_1C;
    s16 arg_1E;
    u32 pad_20;
    f32 radius_24;
} BattleCommandRangeFadeTaskConfig;

typedef struct BattleCommandRangeFadeTaskState {
    u16 frame_00;
    u16 pad_02;
    GuestPtr owner_04;
    f32 step2_08;
    f32 step1_0C;
    s8 ids_10[13];
    s8 count_1D;
    u16 pad_1E;
    GuestPtr config_20;
} BattleCommandRangeFadeTaskState;

typedef struct BattleCommandSeRequestTaskState {
    u8 pad_00[0xEC];
    u32 flags_EC;
    u32 flags_F0;
} BattleCommandSeRequestTaskState;

typedef struct BattleCommandSeRequestTaskModel {
    u8 pad_00[0xC];
    u8 name_0C[1];
} BattleCommandSeRequestTaskModel;

typedef struct BattleCommandSeRequestTaskActor {
    u8 pad_00[0x10];
    GuestPtr model_10;
    u8 pad_14[0x38];
    BattleCommandSeRequestTaskState *state_4C;
} BattleCommandSeRequestTaskActor;

typedef struct BattleCommandSeRequestTaskOwner {
    u8 pad_00[0x24];
    BattleCommandSeRequestTaskActor *actor_24;
} BattleCommandSeRequestTaskOwner;

typedef struct BattleCommandSeRequestTaskSource {
    u8 pad_00[0x10];
    u32 flags_10;
    u8 pad_14[4];
    s16 kind_18;
    s16 start_1A;
    s16 end_1C;
    s16 index_1E;
    s16 sound_20;
    s16 priority_22;
    s16 sound_24;
    s16 sound_26;
} BattleCommandSeRequestTaskSource;

typedef struct BattleCommandSeRequestTaskPayload {
    u16 frame_00;
    u8 pad_02[2];
    s32 handle_04;
    GuestPtr owner_08;
    GuestPtr source_0C;
} BattleCommandSeRequestTaskPayload;

typedef struct BattleCommandSeRequestTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0xA];
    BattleCommandSeRequestTaskPayload *payload_24;
} BattleCommandSeRequestTaskTask;

typedef struct Config {
    u8 unknown00[8];
    u32 model;
    u8 unknown0C[4];
    u32 flags;
    s16 start, end, fade_out, fade_in;
    float scale, limit, step;
    s16 attachment;
    u8 unknown2A[0x104];
    s16 count;
    float radius, height, height_range;
    u8 unknown13C[8];
    s16 opacity;
    u8 unknown146[2];
    Vec3f origin;
    float oscillation, angle_step;
} Config;

typedef struct {
    s16 frame;
    u8 unknown02[2];
    GuestPtr owner, attachment;
    u8 opacity, fade_out, fade_in, unknown0F;
    u8 unknown10[12];
    s16 texture_frame;
    u8 unknown1E[2];
    GuestPtr positions;
    GuestPtr angles;
    float scale;
    GuestPtr config;
} State;

typedef struct {
    u32 unknown00, frames;
} Texture;

typedef struct {
    u8 unknown00[8];
    GuestPtr texture;
    u8 unknown0C[0x10];
    Vec3f position;
    u8 unknown28[0x24];
    State *state;
} Payload;

typedef struct {
    u8 unknown00[0x18];
    u8 flags, phase;
    u8 unknown1A[10];
    Payload *payload;
} Task;

typedef struct {
    u32 words[10];
} Context;

typedef struct BattleCommandSweepingHitAreaTaskColor {
    u8 red;
    u8 green;
    u8 blue;
    u8 alpha;
} BattleCommandSweepingHitAreaTaskColor;

typedef struct BattleCommandSweepingHitAreaTaskConfig {
    u8 pad_00[6];
    s16 flags_06;
    u8 pad_08[8];
    s32 flags_10;
    s16 start_14;
    s16 limit_16;
    s16 kind_18;
    u8 pad_1A[2];
    Vec3f origin_1C;
    f32 speed_28;
    u32 flags_2C;
    f32 scale_30;
} BattleCommandSweepingHitAreaTaskConfig;

typedef struct BattleCommandSweepingHitAreaTaskActor {
    s8 id_00;
    u8 pad_01[0x59];
    s8 target_5A;
    u8 pad_5B[0x91];
    u32 flags_EC;
    u8 pad_F0[0x64];
    GuestPtr model_154;
} BattleCommandSweepingHitAreaTaskActor;

typedef struct BattleCommandSweepingHitAreaTaskInner {
    u8 pad_00[0x4C];
    BattleCommandSweepingHitAreaTaskActor *actor_4C;
} BattleCommandSweepingHitAreaTaskInner;

typedef struct BattleCommandSweepingHitAreaTaskPayload {
    u16 tick_00;
    u8 pad_02[2];
    GuestPtr object_04;
    GuestPtr controller_08;
    s8 seen_0C[14];
    s16 x_1A;
    s16 y_1C;
    u8 pad_1E[2];
    Vec3f ends_20[2];
    Vec3f velocity_38;
    GuestPtr config_44;
} BattleCommandSweepingHitAreaTaskPayload;

typedef struct BattleCommandSweepingHitAreaTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandSweepingHitAreaTaskPayload *payload_24;
} BattleCommandSweepingHitAreaTaskTask;

typedef struct BattleCommandSweepingHitAreaTaskDebug {
    u8 pad_00[0x3C];
    u32 flags_3C;
} BattleCommandSweepingHitAreaTaskDebug;

typedef struct Model {
    u8 pad[8];
    void *resource;
} Model;

typedef struct Clip {
    u32 unknown, length;
} Clip;

typedef struct Sequence {
    u8 pad[8];
    int resource;
    u32 unknown, flags;
    s16 start, end, unknown18, fade_duration, release;
    u8 pad1E[2];
    f32 rotation[3], frame;
} Sequence;

typedef struct Callback {
    GuestPtr owner;
    GuestPtr clip;
    GuestPtr model;
    f32 frame, alpha;
} Callback;

typedef struct Data {
    u8 pad[12];
    GuestPtr clip;
    GuestPtr model;
    s16 unknown14, part;
    u8 pad18[16];
    int rotation[3];
    u8 pad34[24];
    f32 frame;
    s16 tick;
    u8 pad52[6];
    f32 alpha;
    u8 pad5C[4];
    Callback callback;
    u8 pad74[24];
    GuestPtr sequence;
} Data;

typedef struct Object {
    u8 pad[24];
    u8 flags, state;
    u8 pad1A[10];
    Data *data;
} Object;

typedef struct {
    s16 frame, start, end;
    u8 pad06[2];
    float radius, height;
    s16 render;
    u8 pad12[2];
    float scale, limit, delta;
    s16 counter;
    u8 pad22[2];
    GuestPtr owner;
    u8 pad28[4];
    u8 opacity, fade_in, fade_out, pad2F;
    float interpolation, angle, velocity;
    s16 transform;
    u8 pad3E[2];
    GuestPtr config;
} BattleCommandRisingParticlesTaskState;

typedef struct BattleCommandRisingParticlesTaskConfig {
    u8 pad00[8];
    u32 model;
    u8 pad0C[4];
    u32 flags;
    u8 pad14[6];
    s16 fade_in, fade_out;
    u8 pad1E[6];
    float acceleration, jitter_x, speed_y, jitter_z;
    u8 pad34[0x10E];
    s16 transform_start, transform_end;
    u8 pad146[0x1A];
    s16 opacity;
    u8 pad162[2];
    Vec3f position;
    float oscillation, angle_step;
} BattleCommandRisingParticlesTaskConfig;

typedef struct {
    u8 pad00[0x1C];
    Vec3f position;
    u8 pad28[0xC];
    float scale;
    u8 pad38[0x14];
    BattleCommandRisingParticlesTaskState *state;
    u32 model;
    int marker;
} BattleCommandRisingParticlesTaskPayload;

typedef struct {
    u8 pad00[0x18];
    u8 flags, phase;
    u8 pad1A[0xA];
    BattleCommandRisingParticlesTaskPayload *payload;
} BattleCommandRisingParticlesTaskTask;

typedef struct BattleCommandIconControllTaskConfig {
    u8 pad_00[0x10];
    u32 flags_10;
    s16 start_14;
    s16 end_16;
    u8 pad_18[0x02];
    s16 duration_1A;
    s16 action_1C;
} BattleCommandIconControllTaskConfig;

typedef struct BattleCommandIconControllTaskPayload {
    s16 frame_00;
    s16 countdown_02;
    GuestPtr owner_04;
    GuestPtr config_08;
} BattleCommandIconControllTaskPayload;

typedef struct BattleCommandIconControllTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandIconControllTaskPayload *payload_24;
} BattleCommandIconControllTaskTask;

typedef struct BattleCommandHoldAtAttachmentTaskObject {
    u8 pad_00[0x24];
    BattleObject *middle_24;
} BattleCommandHoldAtAttachmentTaskObject;

typedef struct BattleCommandHoldAtAttachmentTaskConfig {
    u8 pad_00[0x10];
    u32 flags_10;
    u8 pad_14[0x04];
    s16 first_18;
    s16 second_1A;
    s16 callback_1C;
} BattleCommandHoldAtAttachmentTaskConfig;

typedef struct BattleCommandHoldAtAttachmentTaskPayload {
    s16 count_00;
    u8 pad_02[0x02];
    GuestPtr object_04;
    GuestPtr handle_08;
    Vec3f vector_0C;
    u32 words_18[3];
    GuestPtr config_24;
    int ready_28;
} BattleCommandHoldAtAttachmentTaskPayload;

typedef struct BattleCommandHoldAtAttachmentTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandHoldAtAttachmentTaskPayload *payload_24;
} BattleCommandHoldAtAttachmentTaskTask;

typedef struct BattleCommandCharaPressTaskConfig {
    u8 pad_00[0x18];
    s16 start_18;
    s16 duration_1A;
    s16 finish_1C;
    s16 curve_start_1E;
    s16 curve_end_20;
    Vec3f scale_24;
    float rate_30;
    float rate_34;
    float rate_38;
} BattleCommandCharaPressTaskConfig;

typedef struct BattleCommandCharaPressTaskPayload {
    s16 count_00;
    u8 pad_02[0x02];
    GuestPtr source_04;
    Vec3f position_08;
    Vec3f delta_14;
    Vec3f target_20;
    s16 curve_tick_2C;
    u8 pad_2E[0x02];
    float rate_30;
    float rate_34;
    float rate_38;
    float curve_scale_3C;
    float curve_value_40;
    u16 curve_count_44;
    u8 pad_46[0x02];
    GuestPtr config_48;
} BattleCommandCharaPressTaskPayload;

typedef struct BattleCommandCharaPressTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandCharaPressTaskPayload *payload_24;
} BattleCommandCharaPressTaskTask;

typedef struct BattleCommandCharaPressTaskResolved {
    u8 pad_00[0x24];
    BattleObject *inner_24;
} BattleCommandCharaPressTaskResolved;

typedef struct BattleCommandPauseRangeTaskConfig {
    u8 pad_00[0x14];
    s16 action_14;
    s16 modulus_16;
    s16 base_18;
    s16 x_1A;
    s16 y_1C;
    u8 pad_1E[2];
    u8 extra_20[4];
} BattleCommandPauseRangeTaskConfig;

typedef struct BattleCommandPauseRangeTaskData {
    s16 timer_00;
    u8 pad_02[2];
    GuestPtr object_04;
    u8 pad_08[8];
    GuestPtr config_10;
    s16 ids_14[8];
    s16 slots_24[8];
    s8 count_34;
} BattleCommandPauseRangeTaskData;

typedef struct BattleCommandPauseRangeTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandPauseRangeTaskData *data_24;
} BattleCommandPauseRangeTaskTask;

typedef struct BattleCommandParkMembersTaskModel {
    u8 pad_00[0x30];
    s32 value_30;
} BattleCommandParkMembersTaskModel;

typedef struct BattleCommandParkMembersTaskOwner {
    u8 pad_00[0x24];
    BattleObject *middle_24;
} BattleCommandParkMembersTaskOwner;

typedef struct BattleCommandParkMembersTaskResource {
    u8 pad_00[0x54];
    s16 action_54;
    u8 pad_56[0x06];
    s16 slot_5C;
    u8 pad_5E[0x06];
    s16 threshold_64;
    s16 threshold_66;
} BattleCommandParkMembersTaskResource;

typedef struct BattleCommandParkMembersTaskPayload {
    s16 count_00;
    u8 pad_02[0x02];
    GuestPtr owner_04;
    Vec3f vectors_08[4];
    f32 values_38[4];
    s8 ids_48[4];
    BattleCommandParkMembersTaskResource *resource_4C;
} BattleCommandParkMembersTaskPayload;

typedef struct BattleCommandParkMembersTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandParkMembersTaskPayload *payload_24;
} BattleCommandParkMembersTaskTask;

typedef struct {
    s16 start,end,frame; u8 pad06[2]; float radius,height; s16 render; u8 pad12[2];
    float scale,limit,delta,interpolation; Vec3f fallback;
    s16 counter; u8 pad32[2]; GuestPtr owner;
    u8 opacity,fade_in,fade_out,pad3b; float angle,velocity;
    Vec3f pivot; s16 transform; u8 pad52[2]; GuestPtr config;
} BattleRisingRotatedParticleTaskState;

typedef struct BattleRisingRotatedParticleTaskConfig {
    u8 pad00[8];
    u32 model;
    u8 pad0C[4];
    u32 flags;
    u8 pad14[6];
    s16 fade_in, fade_out;
    u8 pad1E[6];
    float acceleration, jitter_x, speed_y, jitter_z;
    u8 pad34[0x10E];
    s16 transform_start, transform_end;
    u8 pad146[0x1A];
    s16 opacity;
    u8 pad162[2];
    Vec3f position;
    float oscillation, angle_step;
    Vec3f rotation;
} BattleRisingRotatedParticleTaskConfig;

typedef struct {
    u8 pad00[0x1C];
    Vec3f position;
    u8 pad28[0xC];
    float scale;
    u8 pad38[0x14];
    BattleRisingRotatedParticleTaskState *state;
    u32 model;
    int marker;
} BattleRisingRotatedParticleTaskPayload;

typedef struct {
    u8 pad00[0x18];
    u8 flags, phase;
    u8 pad1A[0xA];
    BattleRisingRotatedParticleTaskPayload *payload;
} BattleRisingRotatedParticleTaskTask;

typedef struct RenderState { u32 values[10]; } RenderState;

typedef struct EffectPacket {
    u32 header; Vec3f position; Vec3f direction;
    u32 field_1c; u32 field_20; u32 field_24;
    float lower; float upper; u32 resource; s16 count;
    unsigned short state_36; u32 state_38;
    BattleCommandSweepingHitAreaTaskColor colors[4]; void *owner;
} EffectPacket;

typedef struct BattleCommandParticleBurstTaskTask {
    void *callback;
    char pad08[0x10];
    u8 flags_18;
    u8 state_19;
    char pad1A[0x0A];
    void *payload_24;
} BattleCommandParticleBurstTaskTask;

typedef struct {
    s16 count_00;
    s16 remaining_02;
    GuestPtr slots_04;
    GuestPtr owner_08;
    GuestPtr handle_0C;
    GuestPtr table_10;
} BattleCommandParticleBurstTaskResource;

typedef struct BattleCommandParticleBurstTaskTable {
    char pad00[8];
    u32 model_08;
    char pad0C[4];
    u32 field_10;
    s16 start_14;
    s16 span_16;
    s16 offset_18;
    char pad1A[4];
    s16 stride_1E;
    s16 step_20;
    char pad22[0x12];
    f32 value_34;
    f32 value_38;
    f32 value_3C;
    s16 variant_40;
    char pad42[0x104];
    s16 limit_146;
    f32 base_x_148;
    f32 base_y_14C;
    f32 scale_x_150;
    f32 scale_y_154;
    f32 lower_158;
    f32 upper_15C;
    char pad160[0x24];
    s16 field_184;
} BattleCommandParticleBurstTaskTable;

typedef struct {
    char bytes[0x4C];
} BattleCommandParticleBurstTaskCopy;

typedef struct {
    BattleCommandParticleBurstTaskCopy copy;
    BattleCommandParticleBurstTaskResource *resource_4C;
    u32 model_50;
    s32 marker_54;
} BattleCommandParticleBurstTaskObject;

typedef struct {
    s16 start_00;
    s16 end_02;
    char pad04[4];
    f32 x_08;
    f32 y_0C;
    s16 variant_10;
    char pad12[2];
    f32 scale_14;
    f32 limit_18;
    f32 delta_1C;
    f32 interpolation_20;
    Vec3f fallback_24;
    char pad30[4];
    GuestPtr owner_34;
    char pad38[4];
    f32 angle_3C;
    char pad40[0x14];
    GuestPtr table_54;
} BattleCommandParticleBurstTaskChild;

typedef struct {
    BattleCommandParticleBurstTaskCopy copy;
    BattleCommandParticleBurstTaskChild *child_4C;
} BattleCommandParticleBurstTaskPayload;

typedef struct {
    char pad00[0x24];
    BattleCommandParticleBurstTaskPayload *payload_24;
} BattleCommandParticleBurstTaskNode;

typedef struct BattleCharacterStartReadAheadRecord {
    u8 index_0;
    char pad_01[5];
    s16 first_6;
    s16 second_8;
} BattleCharacterStartReadAheadRecord;

typedef struct BattleCharacterStartReadAheadData {
    char pad_00[0x38];
    BattleCharacterStartReadAheadRecord *records_30;
} BattleCharacterStartReadAheadData;

typedef struct BattleCharacterStartReadAheadState {
    char pad_00[0x10];
    GuestPtr data_10;
    char pad_14[0x38];
    BattleCharacterStartReadAheadRecord *record_4C;
} BattleCharacterStartReadAheadState;

typedef struct BattleCharacterStartReadAheadObject {
    char pad_00[0x24];
    BattleCharacterStartReadAheadState *state_24;
} BattleCharacterStartReadAheadObject;

typedef struct BattleCharacterStartReadAheadGlobalState {
    s16 mode_0;
    s16 value_2;
} BattleCharacterStartReadAheadGlobalState;

typedef struct BattleCharacterStartReadAheadPayload {
    char name[0x10];
    s16 variant_10;
    char pad_12[6];
    void *operation_18;
} BattleCharacterStartReadAheadPayload;

typedef struct BattleCharacterStartReadAheadNode {
    char pad_00[0x24];
    BattleCharacterStartReadAheadPayload *payload_24;
} BattleCharacterStartReadAheadNode;

typedef struct BattleCharacterReadFilesAheadTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    void *payload_24;
} BattleCharacterReadFilesAheadTask;

typedef struct BattleCharacterReadFilesAheadPayload {
    u8 pad_00[0x10];
    s16 index_10;
    u8 pad_12[0x02];
    void *operation_14;
} BattleCharacterReadFilesAheadPayload;

typedef struct BattleCharacterReadFilesAheadTableState {
    u8 pad_00[0x02];
    s16 value_02;
} BattleCharacterReadFilesAheadTableState;

typedef struct WaitInfo {
    u8 pad_00[0x14];
    s16 ready_14;
    s16 value_16;
    s16 value_18;
} WaitInfo;

typedef struct ObjectState {
    s16 value_00;
    s16 value_02;
    u8 pad_04[0x1E];
    s16 slot_22;
} ObjectState;

typedef struct PlayerData {
    s8 index_00;
    u8 pad_01[0x1DB];
    GuestPtr resource_1DC;
} PlayerData;

typedef struct PlayerOwner2 {
    u8 pad_00[0x4C];
    PlayerData *data_4C;
} PlayerOwner2;

typedef struct BattleCommandCallCharaTaskPayload {
    s8 slot_00;
    s8 player_01;
    u8 pad_02[0x02];
    SkiesTask *owner_04;
    s16 progress_08;
    char name_0A[0x12];
    void *operation_1C;
    WaitInfo *wait_20;
} BattleCommandCallCharaTaskPayload;

typedef struct { u32 pad_00; u32 count_04; } Auxiliary;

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
    GuestPtr resource_50;
    int marker_54;
} BattleAttachedEffectTaskPayload;

typedef struct {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleAttachedEffectTaskPayload *payload_24;
} BattleAttachedEffectTaskTask;

typedef struct OuterState {
    u8 pad_000[6];
    s16 code_06;
    s16 code_08;
    u8 pad_00A[0x10 - 0x0A];
    GuestPtr nested_10;
    u8 pad_014[0xEC - 0x14];
    u32 flags_EC;
    u32 flags_F0;
    u8 pad_0F4[0x164 - 0xF4];
    float terminal_164;
} OuterState;

typedef struct {
    u8 pad_00[0x10];
    GuestPtr condition_10;
    u8 pad_14[0x4C - 0x14];
    OuterState *state_4C;
} OuterPayload;

typedef struct { u8 pad_00[0x10]; BattleCommandSweepingHitAreaTaskDebug *nested_10; u8 pad_14[0x10]; OuterPayload *payload_24; } Owner;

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
} BattleAttachedEffectTaskState;

typedef struct BattleAttachedEffectTaskConfig {
    u8 pad_000[0x10];
    u32 flags_010;
    s16 start_014;
    s16 end_016;
    s16 active_018;
    s16 fade_in_01A;
    s16 fade_out_01C;
    s16 parameter_01E;
    Vec3f base_020;
    Vec3f initial_02C;
    u8 transform_038[0x100];
    s16 transform_start_138;
    s16 transform_end_13A;
    Vec3f velocity_13C;
    Vec3f word_delta_148;
    Vec3f vector_delta_154;
    s16 vector_start_160;
    s16 vector_count_162;
    Vec3f initial_vector_164;
    Vec3f second_delta_170;
    s16 second_start_17C;
    s16 second_count_17E;
    s16 pair_180[2];
    float phase_step_184;
    s16 word_start_188;
    s16 word_end_18A;
    s16 render_value_18C;
    s16 active_end_18E;
    s16 active_reset_190;
} BattleAttachedEffectTaskConfig;

typedef struct BattleCommandNodeColourAnimationTaskResourceEntry {
    u8 id;
    u8 pad_01[0x05];
    s16 flags;
    u8 pad_08[0x10];
    s16 index;
    s16 first;
    s16 second;
} BattleCommandNodeColourAnimationTaskResourceEntry;

typedef struct BattleCommandNodeColourAnimationTaskResourceState {
    u8 id;
    u8 pad_01[0x153];
    GuestPtr target_base;
} BattleCommandNodeColourAnimationTaskResourceState;

typedef struct BattleCommandNodeColourAnimationTaskResourceGroup {
    u8 pad_00[0x4C];
    BattleCommandNodeColourAnimationTaskResourceState *state;
} BattleCommandNodeColourAnimationTaskResourceGroup;

typedef struct BattleCommandNodeColourAnimationTaskPayload {
    s8 id;
    u8 pad_01[0x03];
    GuestPtr context;
    GuestPtr target;
    GuestPtr entry;
} BattleCommandNodeColourAnimationTaskPayload;

typedef struct BattleCommandNodeColourAnimationTaskTask {
    u8 pad_00[0x18];
    u8 flags;
    u8 state;
    u8 pad_1A[0x0A];
    BattleCommandNodeColourAnimationTaskPayload *payload;
} BattleCommandNodeColourAnimationTaskTask;

typedef struct BattleBouncingDebrisTaskCallback {
    u8 pad_00[0x06];
    s16 flags_06;
} BattleBouncingDebrisTaskCallback;

typedef struct BattleBouncingDebrisTaskState {
    s16 current_00;
    s16 start_02;
    s16 end_04;
    u8 pad_06[0x02];
    Vec3f value_08;
    Vec3f value_14;
    Vec3f value_20;
    f32 step_2C;
    f32 scale_30;
    f32 initial_34;
    u8 pad_38[0x08];
    u32 flags_40;
    u32 context_flags_44;
    u8 phase_48;
    u8 phase_limit_49;
    s16 bounce_4A;
    s16 bounce_limit_4C;
    f32 value_50;
    u8 pad_54[0x44];
    f32 value_98;
    f32 value_9C;
    f32 value_A0;
    u8 pad_A4[0x138];
    int helper_1DC;
    BattleBouncingDebrisTaskCallback callback_1E0;
} BattleBouncingDebrisTaskState;

typedef struct BattleBouncingDebrisTaskPayload {
    u8 pad_00[0x08];
    GuestPtr value_08;
    u8 pad_0C[0x10];
    Vec3f vector_1C;
    u32 words_28[3];
    f32 values_34[3];
    u8 pad_40[0x04];
    u8 output_44;
    u8 pad_45[0x07];
    BattleBouncingDebrisTaskState *state_4C;
    u32 resource_50;
    s32 resource_54;
} BattleBouncingDebrisTaskPayload;

typedef struct BattleBouncingDebrisTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleBouncingDebrisTaskPayload *payload_24;
} BattleBouncingDebrisTaskTask;

typedef struct BattleEffectHoldMemberTaskCopy {
    GuestPtr value_00;
    u8 pad_04[0x04];
    GuestPtr value_08;
    GuestPtr value_0C;
    GuestPtr root_10;
    u8 pad_14[0x02];
    s16 index_16;
    u8 pad_18[0x04];
    Vec3f vector_1C;
    u32 words_28[3];
    u8 pad_34[0x18];
} BattleEffectHoldMemberTaskCopy;

typedef struct BattleEffectHoldMemberTaskRoot {
    u8 pad_00[0x08];
    void *values_08;
} BattleEffectHoldMemberTaskRoot;

typedef struct BattleEffectHoldMemberTaskResolvedInner {
    u8 pad_00[0x1C];
    Vec3f vector_1C;
    u32 words_28[3];
    u8 pad_34[0x18];
    void *state_4C;
} BattleEffectHoldMemberTaskResolvedInner;

typedef struct BattleEffectHoldMemberTaskResolved {
    u8 pad_00[0x24];
    BattleEffectHoldMemberTaskResolvedInner *inner_24;
} BattleEffectHoldMemberTaskResolved;

typedef struct BattleEffectHoldMemberTaskOwner {
    u8 pad_00[0x08];
    int helper_08;
    u32 flags_0C;
    u32 flags_10;
    u8 pad_14[0x04];
    s16 id_18;
    u8 pad_1A[0x02];
    Vec3f vector_1C;
    f32 values_28[3];
    f32 step_34;
    s16 threshold_38;
    s16 threshold_3A;
} BattleEffectHoldMemberTaskOwner;

typedef struct BattleEffectHoldMemberTaskInner {
    s16 count_00;
    u8 pad_02[0x06];
    GuestPtr handle_08;
    f32 value_0C;
    u8 pad_10[0x0C];
    Vec3f vector_1C;
    u32 words_28[3];
    GuestPtr owner_34;
    s32 ready_38;
} BattleEffectHoldMemberTaskInner;

typedef struct BattleEffectHoldMemberTaskPayload {
    BattleEffectHoldMemberTaskCopy copy_00;
    BattleEffectHoldMemberTaskInner *inner_4C;
    int helper_50;
    int value_54;
} BattleEffectHoldMemberTaskPayload;

typedef struct BattleEffectHoldMemberTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleEffectHoldMemberTaskPayload *payload_24;
} BattleEffectHoldMemberTaskTask;

typedef struct BattleCommandFadeModelTaskSettings {
    u8 pad_00[0x14];
    s16 start_14;
    u8 pad_16[0x02];
    s16 divisor_18;
    u8 pad_1A[0x02];
    u8 target_1C;
} BattleCommandFadeModelTaskSettings;

typedef struct BattleCommandFadeModelTaskModel {
    GuestPtr display_00;
    u8 pad_04[0x40];
    u8 mode_44;
    u8 pad_45[0x07];
    u8 *kind_4C;
} BattleCommandFadeModelTaskModel;

typedef struct BattleCommandFadeModelTaskObject {
    u8 pad_00[0x24];
    BattleCommandFadeModelTaskModel *payload_24;
} BattleCommandFadeModelTaskObject;

typedef struct BattleCommandFadeModelTaskPayload {
    u8 pad_00[0x4C];
    s16 frame_4C;
    u8 alpha_4E;
    u8 pad_4F[0x01];
    GuestPtr object_50;
    GuestPtr settings_54;
} BattleCommandFadeModelTaskPayload;

typedef struct BattleCommandFadeModelTaskNode {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandFadeModelTaskPayload *payload_24;
} BattleCommandFadeModelTaskNode;

typedef struct BattleCommandCopyTextureTaskTable {
    GuestPtr entries_00;
    u32 count_04;
} BattleCommandCopyTextureTaskTable;

typedef struct BattleCommandCopyTextureTaskState {
    s8 kind_00;
    u8 pad_01[5];
    s16 variant_06;
    u8 pad_08[0x60];
    f32 speed_68;
    u8 pad_6C[0x80];
    u32 flags_EC;
    u32 flags_F0;
    u8 pad_F4[0x64];
    GuestPtr resource_158;
    u8 pad_15C[4];
    f32 blend_160;
    u8 pad_164[0x90];
    GuestPtr table_1F4;
} BattleCommandCopyTextureTaskState;

typedef struct BattleCommandCopyTextureTaskModel {
    u8 pad_00[0x2C];
    u8 *records_2C;
} BattleCommandCopyTextureTaskModel;

typedef struct BattleCommandCopyTextureTaskActor {
    u8 pad_00[8];
    GuestPtr table_08;
    u8 pad_0C[4];
    GuestPtr model_10;
    s16 count_14;
    u8 pad_16[0x36];
    BattleCommandCopyTextureTaskState *state_4C;
} BattleCommandCopyTextureTaskActor;

typedef struct BattleCommandCopyTextureTaskSource {
    u8 pad_00[8];
    s32 resource_08;
    u8 pad_0C[4];
    u32 flags_10;
    s16 start_14;
    u8 pad_16[6];
    u8 level_1C;
    u8 pad_1D[0xF];
    u32 selection_2C[8];
    u8 pad_4C[2];
    s16 length_4E;
} BattleCommandCopyTextureTaskSource;

typedef struct BattleCommandCopyTextureTaskPayload {
    s16 frame_00;
    u8 pad_02[2];
    GuestPtr owner_04;
    f32 value_08;
    f32 rate_0C;
    u8 pad_10[0xC];
    GuestPtr vector_1C;
    u8 pad_20[0x40];
    GuestPtr source_60;
} BattleCommandCopyTextureTaskPayload;

typedef struct BattleCommandCopyTextureTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0xA];
    BattleCommandCopyTextureTaskPayload *payload_24;
} BattleCommandCopyTextureTaskTask;

typedef struct BattleCommandScreenBullerTaskCopy {
    GuestPtr value_00;
    u8 pad_04[0x24];
    u32 words_28[3];
    u32 pad_34[6];
} BattleCommandScreenBullerTaskCopy;

typedef struct BattleCommandScreenBullerTaskOwner {
    u8 pad_00[0x08];
    int helper_08;
    u8 pad_0C[0x04];
    u32 flags_10;
    u8 pad_14[0x04];
    s16 threshold_18;
    s16 threshold_1A;
    u8 pad_1C[0x02];
    s16 mode_1E;
    f32 value_20;
    f32 value_24;
    f32 value_28;
    f32 step_2C;
    f32 value_30;
    f32 value_34;
    f32 value_38;
} BattleCommandScreenBullerTaskOwner;

typedef struct BattleCommandScreenBullerTaskPayload {
    BattleCommandScreenBullerTaskCopy copy_00;
    u32 pad_4C;
    s16 count_50;
    u8 pad_52[0x02];
    GuestPtr source_54;
    f32 value_58;
    GuestPtr callback_5C;
    int callback_state_60;
    u8 pad_64[0x08];
    f32 vector_6C[4];
    u8 pad_7C[0x0C];
    GuestPtr callback_88;
    int callback_flags_8C;
    f32 value_90;
    f32 value_94;
    f32 value_98;
    f32 value_9C;
    f32 value_A0;
    f32 value_A4;
    u8 pad_A8[0x0C];
    GuestPtr owner_B4;
} BattleCommandScreenBullerTaskPayload;

typedef struct BattleCommandScreenBullerTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandScreenBullerTaskPayload *payload_24;
} BattleCommandScreenBullerTaskTask;

typedef struct BattleCommandMotionPause2TaskConfig {
    u8 pad_00[0x06];
    s16 flags_06;
    int helper_08;
} BattleCommandMotionPause2TaskConfig;

typedef struct BattleCommandMotionPause2TaskPayload {
    s16 count_00;
    u8 pad_02[0x16];
    GuestPtr resource_18;
    u8 pad_1C[0x38];
    BattleCommandMotionPause2TaskConfig config_54;
    u8 pad_60[0x08];
    s16 threshold_68;
    s16 threshold_6A;
} BattleCommandMotionPause2TaskPayload;

typedef struct BattleCommandMotionPause2TaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandMotionPause2TaskPayload *payload_24;
} BattleCommandMotionPause2TaskTask;

typedef struct BattleEffectHoldSourceActorTaskResolved {
    u8 pad_00[0x24];
    BattleObject *inner_24;
} BattleEffectHoldSourceActorTaskResolved;

typedef struct BattleEffectHoldSourceActorTaskOwner {
    u8 pad_00[0x08];
    int helper_08;
    u8 pad_0C[0x04];
    u32 flags_10;
    u8 pad_14[0x04];
    Vec3f vector_18;
    f32 step_24;
    s16 threshold_28;
    s16 threshold_2A;
    u8 pad_2C[0x08];
    void *state_34;
} BattleEffectHoldSourceActorTaskOwner;

typedef struct BattleEffectHoldSourceActorTaskInner {
    s16 count_00;
    GuestPtr source_04;
    GuestPtr handle_08;
    f32 value_0C;
    Vec3f vector_10;
    Vec3f vector_1C;
    u32 words_28[3];
    GuestPtr owner_34;
    s32 ready_38;
} BattleEffectHoldSourceActorTaskInner;

typedef struct BattleEffectHoldSourceActorTaskPayload {
    BattleEffectHoldMemberTaskCopy copy_00;
    BattleEffectHoldSourceActorTaskInner *inner_4C;
    int helper_50;
    int value_54;
} BattleEffectHoldSourceActorTaskPayload;

typedef struct BattleEffectHoldSourceActorTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleEffectHoldSourceActorTaskPayload *payload_24;
} BattleEffectHoldSourceActorTaskTask;

typedef struct BattleCommandCameraEffectTaskCurve {
    f32 a;
    f32 b;
    f32 c;
    f32 d;
    f32 e;
} BattleCommandCameraEffectTaskCurve;

typedef struct BattleCommandCameraEffectTaskSource {
    u8 pad_00[0x14];
    u32 flags_14;
    s16 first_frame_18;
    s16 last_frame_1A;
    f32 position_1C[3];
} BattleCommandCameraEffectTaskSource;

typedef struct BattleCommandCameraEffectTaskPayload {
    s16 frame_00;
    u8 pad_02[0x06];
    s16 curve_index_08;
    u8 pad_0A[0x02];
    BattleCommandCameraEffectTaskCurve curve_0C;
    u16 curve_count_20;
    u8 pad_22[0x02];
    GuestPtr source_24;
} BattleCommandCameraEffectTaskPayload;

typedef struct BattleCommandCameraEffectTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandCameraEffectTaskPayload *payload_24;
} BattleCommandCameraEffectTaskTask;

typedef struct BattleCommandTokushutaikiTaskResource {
    u8 pad_00[0x10];
    u32 flags_10;
    s16 first_14;
    s16 second_16;
} BattleCommandTokushutaikiTaskResource;

typedef struct BattleCommandTokushutaikiTaskState {
    u8 index_00;
    u8 pad_01[0x05];
    s16 mode_06;
    u8 pad_08[0x48];
    u32 flags_50;
    u8 pad_54[0x9C];
    u32 flags_F0;
    u8 pad_F4[0x110];
    s16 alternate_204;
} BattleCommandTokushutaikiTaskState;

typedef struct BattleCommandTokushutaikiTaskMiddle {
    u8 pad_00[0x4C];
    BattleCommandTokushutaikiTaskState *state_4C;
} BattleCommandTokushutaikiTaskMiddle;

typedef struct BattleCommandTokushutaikiTaskPayload {
    u8 pad_00[0x04];
    GuestPtr owner_04;
    u8 pad_08[0x04];
    GuestPtr resource_0C;
} BattleCommandTokushutaikiTaskPayload;

typedef struct BattleCommandTokushutaikiTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandTokushutaikiTaskPayload *payload_24;
} BattleCommandTokushutaikiTaskTask;

typedef struct BattleCommandDragonmoveTaskResource {
    u8 pad_00[0x10];
    u16 mode_10;
    u16 count_12;
    Vec3f vectors_14[4];
    f32 values_44[51];
} BattleCommandDragonmoveTaskResource;

typedef struct BattleCommandDragonmoveTaskState {
    u8 pad_00[0xF0];
    u32 flags_F0;
    u8 pad_F4[0x1C];
    Vec3f vector_110;
} BattleCommandDragonmoveTaskState;

typedef struct BattleCommandDragonmoveTaskObject {
    u8 pad_00[0x1C];
    Vec3f vector_1C;
    u8 pad_28[0x04];
    s32 result_2C;
    u8 pad_30[0x1C];
    BattleCommandDragonmoveTaskState *state_4C;
} BattleCommandDragonmoveTaskObject;

typedef struct BattleCommandDragonmoveTaskOwner {
    u8 pad_00[0x24];
    BattleCommandDragonmoveTaskObject *object_24;
} BattleCommandDragonmoveTaskOwner;

typedef struct BattleCommandDragonmoveTaskPayload {
    u8 pad_00[0x04];
    GuestPtr owner_04;
    GuestPtr resource_08;
} BattleCommandDragonmoveTaskPayload;

typedef struct BattleCommandDragonmoveTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandDragonmoveTaskPayload *payload_24;
} BattleCommandDragonmoveTaskTask;

typedef struct BattleCommandStreamSetTaskRecord {
    u8 kind_00;
    u8 pad_01[0x05];
    s16 type_06;
} BattleCommandStreamSetTaskRecord;

typedef struct BattleCommandStreamSetTaskModel {
    u8 pad_00[0x4C];
    BattleCommandStreamSetTaskRecord *record_4C;
} BattleCommandStreamSetTaskModel;

typedef struct BattleCommandStreamSetTaskOwner {
    u8 pad_00[0x1C];
    s16 end_1C;
} BattleCommandStreamSetTaskOwner;

typedef struct BattleCommandStreamSetTaskPayload {
    s16 frame_00;
    s16 slot_02;
    GuestPtr object_04;
    GuestPtr owner_08;
} BattleCommandStreamSetTaskPayload;

typedef struct BattleCommandStreamSetTaskNode {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandStreamSetTaskPayload *payload_24;
} BattleCommandStreamSetTaskNode;

typedef struct BattleCommandMagicHaichiTaskContext {
    s32 value_00;
    s32 value_04;
    s32 value_08;
} BattleCommandMagicHaichiTaskContext;

typedef struct BattleCommandMagicHaichiTaskOwner {
    u8 pad_00[0x24];
    BattleObject *middle_24;
} BattleCommandMagicHaichiTaskOwner;

typedef struct BattleCommandMagicHaichiTaskResource {
    u8 pad_00[0x14];
    u32 flags_14;
    s16 threshold_18;
    s16 threshold_1A;
    f32 value_1C;
    f32 value_20;
    s8 count_24;
} BattleCommandMagicHaichiTaskResource;

typedef struct BattleCommandMagicHaichiTaskPayload {
    s16 count_00;
    u8 pad_02[0x02];
    GuestPtr owner_04;
    s8 ids_08[8];
    Vec3f vectors_10[8];
    s32 values_70[8];
    GuestPtr resource_90;
} BattleCommandMagicHaichiTaskPayload;

typedef struct BattleCommandMagicHaichiTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandMagicHaichiTaskPayload *payload_24;
} BattleCommandMagicHaichiTaskTask;

typedef struct BattleMemberApplyModelRecordsValue {
    u8 pad_00[0x0C];
    s8 mode_0C;
    u8 pad_0D[0x1F];
    u8* flags_2C;
} BattleMemberApplyModelRecordsValue;

typedef struct BattleMemberApplyModelRecordsObject {
    u8 pad_00[0x24];
    BattleObject* owner_24;
} BattleMemberApplyModelRecordsObject;

typedef struct BattleCommandReviveStopTaskResource {
    u8 pad_00[0x14];
    s16 threshold_14;
    s16 threshold_16;
} BattleCommandReviveStopTaskResource;

typedef struct BattleCommandReviveStopTaskPayload {
    u8 pad_00[0x04];
    s16 count_04;
    u8 pad_06[0x02];
    GuestPtr resource_08;
} BattleCommandReviveStopTaskPayload;

typedef struct BattleCommandReviveStopTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandReviveStopTaskPayload *payload_24;
} BattleCommandReviveStopTaskTask;

_Static_assert(sizeof(BattleCommandRangeFadeTaskState) == 0x24, "battle_command_range_fade_start allocates the payload at 0x24 retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandRangeFadeTaskActor, value_164) == 0x164, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(BattleCommandRangeFadeTaskPayload, actor_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCommandRangeFadeTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleCommandSeRequestTaskPayload) == 0x10, "battle_command_se_request_start allocates the payload at 0x10 retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandSeRequestTaskActor, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(State) == 0x30, "battle_command_particle_spr_start allocates the work record at 0x30 retail bytes");
_Static_assert(__builtin_offsetof(Payload, position) == 0x1C, "the payload's model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(Payload, state) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCommandSweepingHitAreaTaskActor, model_154) == 0x154, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(BattleCommandSweepingHitAreaTaskInner, actor_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleCommandSweepingHitAreaTaskPayload) == 0x48, "battle_command_cone_colision_start allocates the payload at 0x48 retail bytes");
_Static_assert(__builtin_offsetof(Data, rotation) == 0x28, "the model record keeps retail offsets");
_Static_assert(__builtin_offsetof(Data, callback) == 0x60, "the payload keeps retail offsets");
_Static_assert(sizeof(Data) == 0x90, "battle_command_screenshot_start allocates the payload at 0x90 retail bytes");
_Static_assert(sizeof(Callback) == 0x14, "the input block's first 0x14 bytes keep battle_command_screen_effect's layout");
_Static_assert(__builtin_offsetof(Object, data) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleCommandRisingParticlesTaskState) == 0x44, "battle_command_upsmoke_sp_start allocates the work record at 0x44 retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandRisingParticlesTaskPayload, state) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCommandRisingParticlesTaskPayload, model) == 0x58, "the retail tail follows the work record");
_Static_assert(sizeof(BattleCommandIconControllTaskPayload) == 0xC, "battle_command_icon_controll_start allocates the payload at 0xC retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandIconControllTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleCommandHoldAtAttachmentTaskPayload) == 0x2C, "battle_command_model_bind_start allocates the payload at 0x2C retail bytes");
_Static_assert(sizeof(BattleCommandCharaPressTaskPayload) == 0x4C, "battle_command_chara_press_start allocates the payload at 0x4C retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandCharaPressTaskResolved, inner_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleCommandPauseRangeTaskData) == 0x38, "battle_command_pause_range_start allocates the payload at 0x38 retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandPauseRangeTaskTask, data_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleCommandParkMembersTaskPayload, resource_4C) == 0x50, "the config is the payload's host pointer at +0x50");
_Static_assert(sizeof(BattleRisingRotatedParticleTaskState) == 0x58, "battle_command_particle_burst_task allocates the work record at 0x58 retail bytes");
_Static_assert(__builtin_offsetof(BattleRisingRotatedParticleTaskState, owner) == 0x34, "the work record keeps retail layout");
_Static_assert(__builtin_offsetof(BattleRisingRotatedParticleTaskPayload, state) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleRisingRotatedParticleTaskPayload, model) == 0x58, "the retail tail follows the work record");
_Static_assert(__builtin_offsetof(EffectPacket, count) == 0x34, "battle_draw_camera_facing_quad's packet: count at +0x34");
_Static_assert(__builtin_offsetof(BattleCommandParticleBurstTaskTask, flags_18) == 0x18, "the host task header keeps flags at +0x18");
_Static_assert(__builtin_offsetof(BattleCommandParticleBurstTaskTask, payload_24) == 0x28, "slot 0 is at host +0x28");
_Static_assert(sizeof(BattleCommandParticleBurstTaskResource) == 0x14, "battle_command_upsmoke_dx_start allocates the work record at 0x14 retail bytes");
_Static_assert(sizeof(BattleCommandParticleBurstTaskChild) == 0x58, "the particle work record is 0x58 retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandParticleBurstTaskObject, resource_4C) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCommandParticleBurstTaskObject, model_50) == 0x58, "the retail tail follows the work record");
_Static_assert(__builtin_offsetof(BattleCommandParticleBurstTaskPayload, child_4C) == 0x50, "the particle work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCharacterStartReadAheadData, records_30) == __builtin_offsetof(BattleResourceNode, table_38), "BattleResourceNode");
_Static_assert(__builtin_offsetof(BattleCharacterStartReadAheadState, record_4C) == 0x50, "the battle state is host +0x50");
_Static_assert(sizeof(BattleCharacterStartReadAheadPayload) == 0x20, "the payload is battle_character_read_files_ahead's host view");
_Static_assert(__builtin_offsetof(BattleCharacterStartReadAheadObject, state_24) == __builtin_offsetof(SkiesTask, slots),
               "the battle object is slot 0 of the host task header");
_Static_assert(__builtin_offsetof(BattleCharacterStartReadAheadNode, payload_24) == __builtin_offsetof(SkiesTask, slots),
               "the payload is slot 0 of the host task header");
_Static_assert(sizeof(BattleCharacterReadFilesAheadPayload) == 0x20, "battle_character_start_read_ahead allocates this host view");
_Static_assert(__builtin_offsetof(BattleCharacterReadFilesAheadTask, payload_24) == __builtin_offsetof(SkiesTask, slots),
               "the payload is slot 0 of the host task header");
_Static_assert(__builtin_offsetof(PlayerData, resource_1DC) == 0x1DC, "the state's resource is retail +0x1DC");
_Static_assert(__builtin_offsetof(PlayerOwner2, data_4C) == 0x50, "the battle state is host +0x50");
_Static_assert(sizeof(BattleAttachedEffectTaskState) == 0x6C, "battle_command_putmodel_sp_start allocates the work record at 0x6C retail bytes");
_Static_assert(__builtin_offsetof(BattleAttachedEffectTaskState, auxiliary_snapshot_2C) == 0x2C, "the animation record battle_key_animation_step_one_stream steps is at +0x2C");
_Static_assert(__builtin_offsetof(BattleAttachedEffectTaskPayload, state_4C) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleAttachedEffectTaskPayload, resource_50) == 0x58, "the retail tail follows the work record");
_Static_assert(__builtin_offsetof(OuterState, flags_EC) == 0xEC, "the owner's battle state keeps retail layout");
_Static_assert(__builtin_offsetof(OuterPayload, state_4C) == 0x50, "the owner's state is its battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleCommandNodeColourAnimationTaskPayload) == 0x10, "battle_command_chara_uv_start allocates the payload at 0x10 retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandNodeColourAnimationTaskResourceState, target_base) == 0x154, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(BattleCommandNodeColourAnimationTaskResourceGroup, state) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleBouncingDebrisTaskPayload, vector_1C) == 0x1C, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleBouncingDebrisTaskPayload, state_4C) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleBouncingDebrisTaskPayload, resource_54) == 0x5C, "the retail tail follows the work record");
_Static_assert(sizeof(BattleEffectHoldMemberTaskCopy) == 0x4C, "the model reference is 0x4C retail bytes");
_Static_assert(sizeof(BattleEffectHoldMemberTaskInner) == 0x3C, "battle_command_motion_bind_plus_start allocates the work record at 0x3C retail bytes");
_Static_assert(__builtin_offsetof(BattleEffectHoldMemberTaskPayload, inner_4C) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleEffectHoldMemberTaskPayload, helper_50) == 0x58, "the retail tail follows the work record");
_Static_assert(__builtin_offsetof(BattleEffectHoldMemberTaskResolvedInner, state_4C) == 0x50, "the member's state is its battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleCommandFadeModelTaskPayload) == 0x58, "battle_command_envtexfade_start allocates the payload at 0x58 retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandFadeModelTaskModel, kind_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleCommandCopyTextureTaskPayload) == 0x64, "battle_command_texcopymodel_start allocates the payload at 0x64 retail bytes");
_Static_assert(sizeof(BattleCommandCopyTextureTaskTable) == 8, "the texture list header is 8 retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandCopyTextureTaskState, table_1F4) == 0x1F4, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(BattleCommandCopyTextureTaskActor, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleCommandScreenBullerTaskCopy) == 0x4C, "the model record is 0x4C retail bytes");
_Static_assert(sizeof(BattleCommandScreenBullerTaskPayload) == 0xB8, "battle_command_screen_buller_start allocates the payload at 0xB8 retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandScreenBullerTaskPayload, callback_5C) == 0x5C, "the payload keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCommandScreenBullerTaskPayload, callback_88) == 0x88, "the payload keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCommandScreenBullerTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleCommandMotionPause2TaskPayload) == 0x6C, "battle_command_motion_pause2_start allocates the payload at 0x6C retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandMotionPause2TaskPayload, config_54) == 0x54, "the payload keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCommandMotionPause2TaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleEffectHoldSourceActorTaskInner) == 0x3C, "battle_command_motion_bind_start allocates the work record at 0x3C retail bytes");
_Static_assert(__builtin_offsetof(BattleEffectHoldSourceActorTaskPayload, inner_4C) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleEffectHoldSourceActorTaskPayload, helper_50) == 0x58, "the retail tail follows the work record");
_Static_assert(sizeof(BattleCommandCameraEffectTaskPayload) == 0x28, "battle_command_camera_effect_start allocates the payload at 0x28 retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandCameraEffectTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleCommandTokushutaikiTaskPayload) == 0x10, "battle_command_tokushutaiki_start allocates the payload at 0x10 retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandTokushutaikiTaskState, alternate_204) == 0x204, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(BattleCommandTokushutaikiTaskMiddle, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCommandTokushutaikiTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleCommandDragonmoveTaskPayload) == 0xC, "battle_command_dragonmove_start allocates the payload at 0xC retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandDragonmoveTaskState, vector_110) == 0x110, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(BattleCommandDragonmoveTaskObject, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCommandDragonmoveTaskOwner, object_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleCommandDragonmoveTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleCommandStreamSetTaskPayload) == 0xC, "battle_command_stream_set_start allocates the payload at 0xC retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandStreamSetTaskModel, record_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCommandStreamSetTaskNode, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleCommandMagicHaichiTaskPayload) == 0x94, "battle_command_magic_haichi_start allocates the payload at 0x94 retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandMagicHaichiTaskOwner, middle_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleCommandMagicHaichiTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleCommandReviveStopTaskPayload) == 0xC, "battle_command_revive_stop_start allocates the payload at 0xC retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandReviveStopTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");

extern u32 battle_attachment_hold_initial[3];
extern const char battle_chara_file_format[];
extern SkiesTask *battle_piece_tasks[];
extern BattleSlotMotion battle_slots[];
extern SkiesTask *battle_character_tasks[];
extern BattleGlobals battle_state;
extern int battle_debris_saved_mode;
extern u32 battle_debug_flags;
extern s32 current_battle_phase;
extern s16 battle_slot_wait_bits;
extern SkiesTask *battle_debug_root;
extern void *task_layer4;
extern const char battle_character_read_files_ahead_format[];

extern s16 battle_action_id_range_group(s16 value);
extern s16 battle_match_dispatch_list_nodes(BattleCommandParkMembersTaskOwner *object, s32 action, s32 slot, void *value, void *list);
extern int battle_match_table_find(BattleCharacterStartReadAheadRecord *, int, int, s16, s16, s8, BattleCharacterStartReadAheadRecord **);
extern u8 battle_key_animation_step_one_stream(void *);
extern void battle_camera_shake_set_angles(f32 *value);
extern void battle_camera_shake_set_offset(f32 *value);
extern void battle_camera_copy_eye(Vec3f *);
extern s32 battle_slot_status_bits(u8 kind, s32 flag);
extern void battle_actor_mask_clear_low(void);
extern void battle_actor_mask_set_low(void);
extern int battle_object_is_ma_model(BattleCommandRangeFadeTaskTask *task);
extern int battle_area_query_dispatch(BattleCommandRangeFadeTaskTask *owner, int id, int arg, int a, int b, int mode, f32 radius);
extern void battle_characters_clear_control_flag(void);
extern int battle_character_exists(int value);
extern s8 battle_grid_collect_triangle(Vec3f *a, Vec3f *b, Vec3f *c, s8 *output);
extern s32 battle_point_xz_within_67_5(Vec3f *point);
extern void battle_character_finish_history_entry(BattleCommandSweepingHitAreaTaskActor *actor);
extern u8 battle_grid_collect_rectangle(void *object, s16 *values, s8 x, s8 y, u8 *extra, s8 enabled);
extern s32 battle_characters_on_opposite_sides(s8 target, SkiesTask *object);
extern s32 battle_actor_state_byte_equals(s8 target, SkiesTask *object);
extern void *battle_character_resolve_partner(BattleCommandSeRequestTaskOwner *owner);
extern void battle_character_aim_at_last_node(void *, void *, void *);
extern void battle_character_transform_point(void *, void *, void *);
extern void battle_actor_transform_point_by_record(void *, void *, void *);
extern void battle_object_local_to_world(Vec3f *, Vec3f *, void *);
extern s32 battle_actor_find_record(BattleCommandTokushutaikiTaskMiddle *middle, s16 first, s16 second);
extern void battle_actor_effective_mode(SkiesTask *object, s16 *x, s16 *y);
extern void battle_object_prepare_update(SkiesTask *object, s16 x, s16 y, s32 option);
extern s8 battle_name_classify_six_pairs(u8 *name);
extern SkiesTask *battle_character_find_by_id(u8);
extern SkiesTask *battle_character_find_by_id_or_first(s8 index);
extern void battle_character_attach_records(const char *, const char *);
extern void battle_character_load_records(const char *, const char *);
extern s16 battle_slot_activity_mode(s16 id);
extern void battle_actor_resolve_queued_actions(SkiesTask *actor, s32 clear_flag, s32 duration);
extern s32 battle_state_flags_all_set_for_row(s32 index);
extern void battle_state_flags_clear(void);
extern void battle_deferred_queue_append(void (*)(void *), void *, int);
extern int battle_character_model_name_format(char *, s16, s16);
extern void battle_slot_set_activity_mode_guarded(s32 id, s8 mode, s32 action, s32 enabled);
extern void battle_status_window_dispatch_gated(u8 index, s16 duration);
extern void battle_actor_release_vertex_table(SkiesTask *owner);
extern void battle_ninja_tree_write_material_word_forward(void *display, u32 colour, u32 mask, s32 mode);
extern void battle_status_window_set_step_gated(u8 index, s32 state);
extern void battle_status_window_show_or_hide_gated(u8 index, s32 state);
extern void battle_object_bind_texture_list(void *);
extern void battle_effect_draw_quad(int, BattleCommandRisingParticlesTaskPayload *, s16, float, void *, s16, int);
extern void battle_draw_coloured_line(const Vec3f *first, const Vec3f *second, const BattleCommandSweepingHitAreaTaskColor *color_a, const BattleCommandSweepingHitAreaTaskColor *color_b);
extern void battle_draw_camera_facing_quad(EffectPacket *,s16,void *,int);
extern void battle_command_screen_effect(void *);
extern void battle_model_reference_draw_attached(void *value, int index_wide, void *matrix, void *value0, void *value1, int render_flag, f32 amount);
extern void battle_texture_list_select_clamped(Texture *, s16);
extern int battle_render_get_submit_flags(void);
extern void battle_render_set_submit_flags(int);
extern int battle_render_get_secondary_mode(void);
extern void battle_render_set_secondary_mode(int value);
extern s8 battle_table_first_null_slot(void);
extern int battle_command_task_abort_check(BattleCommandIconControllTaskConfig *config, u8 *state);
extern BattleCommandParticleBurstTaskNode *battle_task_node_create_counted(void (*callback)(BattleCommandParticleBurstTaskTask *));
extern s16 battle_action_sound_id_at(s32 sound);
extern int battle_effect_flags_to_render_mode(u32);
extern void battle_effect_render_context_init(Context *, float, u32, u8 *);
extern void battle_effect_attachment_matrix_free(u32, void *, s16, void *);
extern void battle_effect_attachment_matrix_create(u32, void *, int, void *);
extern void battle_effect_joint_matrix_free(void *source, u32 value, void **handle);
extern void battle_effect_joint_matrix_create(void *source, u32 value, void **handle);
extern s16 battle_effect_keyframe_value(s16, void *, s16, s16);
extern void battle_character_enable_action_state(SkiesTask *object);
extern int capture_texture_setup_retry(void);
extern void battle_spread_to_xz_direction(Vec3f *out, f32 value);
extern void battle_vector_subtract(Vec3f *first, Vec3f *second, Vec3f *difference);
extern void battle_string_strip_extension(char *text);
extern void battle_vector_copy_words(u32 *source, u32 *destination);
extern void battle_point_transform_optional(Vec3f *, Vec3f *, void *);
extern void point_rotate_about_pivot_by_angles(Vec3f *,Vec3f *,Vec3f *,Vec3f *,void *);
extern void battle_camera_offset_from_two_points(Vec3f *, Vec3f *, Vec3f *, float, float);
extern void vector_z_rotate_by_mode(Vec3f *, int, float, float, float);
extern void arena_allocate_filled(void *, int, int);
extern void battle_resource_directory_prefix(char *out, BattleCharacterReadFilesAheadPayload *payload);
extern void battle_model_record_read_chunk_value(void *, void *, int, int);
extern s16 battle_resources_pending_total(s32);
extern int battle_mld_file_id_release(int);
extern int battle_mld_add_reference(int);
extern s32 battle_mld_file_id_is_special(s32 resource);
extern void battle_archive_load_all_models(void *resource);
extern int battle_resource_node_name_exists(const char *);
extern void battle_vector_add(Vec3f *source, Vec3f *destination);
extern void battle_vector_copy(Vec3f *source, Vec3f *destination);
extern void direction_angles_from_b_to_a(void *angles_out, Vec3f *point_a, Vec3f *point_b);
extern void ninja_node_arrays_hide_node(u8* left, u8* right, s16 index);
extern void ninja_records_apply_selection_bitset(u8 *src, u8 *dst, s16 count, u32 *selection, s16 requested);
extern void battle_object_operation_return_one(void *, void *);
extern s32 battle_character_motion_matches_action(void *object, s16 kind, s16 value);
extern s32 battle_character_restart_looping_motion(BattleCommandParkMembersTaskOwner *object);
extern s32 battle_character_start_action_motion(SkiesTask *object, s16 action, s16 slot);
extern void battle_motion_matrix_remove_by_node(void *controller, void *model, u16 kind);
extern s32 battle_motion_matrix_push(void *controller, void *model, u16 kind, u8 state);
extern int float_store_zero_return_one(f32 *value, f32 x, f32 z);
extern void draw_context_pop(int);
extern int draw_context_push(Context *);
extern void draw_context_init_default(Context *);
extern void *file_request_take_result(void *operation);
extern int file_request_is_complete(void *operation);
extern void *file_request_queue_read(const char *path);
extern int file_exists_on_disc(const char *text);
extern void deferred_file_last_list(int, float);
extern void deferred_open_recording_mode3(void);
extern void arena_free_list0_clone(void *value);
extern void *arena_allocate_tracked(u32 size);
extern void audio_stream_start_by_handle(u32 handle);
extern s32 sound_handle_is_playing(s32 handle);
extern void sound_handle_set_volume(s32 handle, s32 value);
extern void sound_request_stop_by_id(s32 handle);
extern s32 sound_effect_play(s32 priority, s8 index, s8 variant);
extern BattleCharacterStartReadAheadNode *task_set_task(void *, void (*)(void));
extern void capture_release_texture(void);
extern int capture_find_or_setup_texture(int);
extern int oscillation_count_settle_steps(void *curve);
extern s32 oscillation_after_steps(const BattleCommandCameraEffectTaskCurve *curve, int index, f32 *value);
extern void chunk_edit_set_texture_flags_file(void *, int);
extern void chunk_edit_set_texture_flags_list(void *target, int mode);
extern void chunk_edit_first_drawable_chunk(void *, s16 *, int);
extern int fn_8025CB24(char *out, const char *format, ...);
extern s32 game_rand(void);
extern char *fn_8025F120(char *, const char *);
extern float angle_sine_16bit(int);
extern void primitive_draw_textured_points(Vec3f *, int, float, float);
extern void primitive_end_textured_points(void);
extern void primitive_begin_textured_points(int, u32, int);
extern void render_set_depth_test(int, int, int);
extern void render_texture_select_list(Texture *);
extern void display_list_note_drawn(int);
extern void *memcpy(void *dst, const void *src, u32 size);
extern void *memset(void *, int, u32);

void battle_command_range_fade_task(BattleCommandRangeFadeTaskTask *task);
void battle_command_se_request_task(BattleCommandSeRequestTaskTask *task);
void battle_command_debug_frame_task(u8 *task);
void battle_command_zoom_screen_task(u8 *task);
void battle_command_particle_spr_task(Task *task);
void battle_command_sweeping_hit_area_task(BattleCommandSweepingHitAreaTaskTask *task);
void battle_command_screenshot_task(Object *object);
int fade_value_step_toward_zero(f32 *value, int steps_wide);
void fade_value_select_start(f32 *dst, int value_wide);
int fade_value_step_toward_minus_one(f32 *value, int steps_wide);
void battle_command_rising_particles_task(BattleCommandRisingParticlesTaskTask *task);
void battle_command_icon_controll_task(BattleCommandIconControllTaskTask *task);
void battle_command_hold_at_attachment_task(BattleCommandHoldAtAttachmentTaskTask *task);
void battle_command_chara_press_task(BattleCommandCharaPressTaskTask *task);
void battle_command_pause_range_task(BattleCommandPauseRangeTaskTask *task);
void battle_command_park_members_task(BattleCommandParkMembersTaskTask *task);
void battle_rising_rotated_particle_task(BattleRisingRotatedParticleTaskTask *task);
void battle_command_particle_burst_task(BattleCommandParticleBurstTaskTask *task);
int battle_character_start_read_ahead(BattleCharacterStartReadAheadObject *object);
void battle_character_read_files_ahead(BattleCharacterReadFilesAheadTask *task);
void battle_command_call_chara_task(BattleCharacterReadFilesAheadTask *task);
void battle_attached_effect_task(BattleAttachedEffectTaskTask *task);
void battle_command_node_colour_animation_task(BattleCommandNodeColourAnimationTaskTask *task);
void battle_bouncing_debris_task(BattleBouncingDebrisTaskTask *task);
void battle_effect_hold_member_task(BattleEffectHoldMemberTaskTask *task);
void battle_command_fade_model_task(BattleCommandFadeModelTaskNode *node);
void battle_command_copy_texture_task(BattleCommandCopyTextureTaskTask *task);
void battle_command_screen_buller_task(BattleCommandScreenBullerTaskTask *task);
void battle_command_motion_pause2_task(BattleCommandMotionPause2TaskTask *task);
void battle_effect_hold_source_actor_task(BattleEffectHoldSourceActorTaskTask *task);
void battle_command_camera_effect_task(BattleCommandCameraEffectTaskTask *task);
void battle_command_tokushutaiki_task(BattleCommandTokushutaikiTaskTask *task);
void battle_command_dragonmove_task(BattleCommandDragonmoveTaskTask *task);
void battle_command_stream_set_task(BattleCommandStreamSetTaskNode *node);
void battle_command_magic_haichi_task(BattleCommandMagicHaichiTaskTask *task);
void battle_member_apply_model_records(int index_wide);
void battle_command_revive_stop_task(BattleCommandReviveStopTaskTask *task);

/* --- 0x80055558: per-frame handler of the "RANGE FADE" command task --- */

/*
 * Departure from the decomp: the command payload (allocated 0x24 retail bytes by battle_command_range_fade_start)
 * keeps retail layout, so its owner task (+0x04) and params (+0x20, the resource
 * entry's payload) are guest addresses, where the decomp's view put host pointers
 * that moved every field after +0x04. The actors' battle object states are their
 * host pointers at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Selects the other live actors in range of the owner (battle_area_query_dispatch by the params'
 * mode, inverted by flag 0x10000000, filtered by side with battle_characters_on_opposite_sides and flags
 * 0x80000000/0x40000000). In the params' two windows it fades their +0x164 value by
 * the window's step (clamped to [lbl_803487E0, lbl_803487D8]) with flag 0x80000000
 * of +0xF0 set, then clears the flag and ends. Advances the command script each
 * frame.
 */

void battle_command_range_fade_task(BattleCommandRangeFadeTaskTask *task)
{
    BattleCommandRangeFadeTaskState *state = task->payload_24;
    BattleCommandRangeFadeTaskTask *owner = (BattleCommandRangeFadeTaskTask *)HOST(state->owner_04);
    BattleCommandRangeFadeTaskConfig *config = (BattleCommandRangeFadeTaskConfig *)HOST(state->config_20);
    BattleCommandRangeFadeTaskActor *self = ((BattleCommandRangeFadeTaskPayload *)owner->payload_24)->actor_4C;
    f32 delta = 0.0f;
    s16 i;
    s16 j;
    s16 count = 0;
    int selected = 0;
    BattleCommandRangeFadeTaskActor *actor;

    switch (task->phase_19) {
    case 0:
        for (i = 0; i < 12; i++) {
            if (battle_character_tasks[i] && !battle_object_is_ma_model((BattleCommandRangeFadeTaskTask *)battle_character_tasks[i])) {
                actor = ((BattleCommandRangeFadeTaskPayload *)((void *)TASK_SLOT0(battle_character_tasks[i])))->actor_4C;
                switch (config->mode_1C) {
                case 0:
                    selected = battle_area_query_dispatch(owner, actor->id, config->arg_1E, 0, 0, 0, 0.0f);
                    break;
                case 1:
                    selected = battle_area_query_dispatch(owner, actor->id, 0, 0, 0, 3, config->radius_24);
                    break;
                }
                if (selected) {
                    if (config->flags_10 & 0x10000000) {
                        selected = 0;
                    }
                } else {
                    if (config->flags_10 & 0x10000000) {
                        selected = 1;
                    }
                }
                if (selected) {
                    if (!(config->flags_10 & 0x80000000) && !((int (*)(u8, BattleCommandRangeFadeTaskTask *))battle_characters_on_opposite_sides)((u8)actor->id, owner)) {
                        selected = 0;
                    }
                    if (!(config->flags_10 & 0x40000000) && ((int (*)(u8, BattleCommandRangeFadeTaskTask *))battle_characters_on_opposite_sides)((u8)actor->id, owner)) {
                        selected = 0;
                    }
                }
                if (actor->id == self->id) {
                    selected = 0;
                }
                if (selected) {
                    state->ids_10[count++] = actor->id;
                }
            }
        }
        state->count_1D = count;
        task->phase_19 = 1;
    case 1:
        if (state->frame_00 >= config->start2_18 && config->duration2_1A != 0) {
            if (state->frame_00 == config->start2_18) {
                state->step2_08 = 1.0f / config->duration2_1A;
            }
            if (state->frame_00 < config->start2_18 + config->duration2_1A) {
                delta = state->step2_08;
            }
        } else if (state->frame_00 >= config->start1_14 && config->duration1_16 != 0) {
            if (state->frame_00 == config->start1_14) {
                state->step1_0C = -1.0f / config->duration1_16;
            }
            if (state->frame_00 < config->start1_14 + config->duration1_16) {
                delta = state->step1_0C;
            }
        }
        if (state->frame_00 >= config->start1_14 + config->duration1_16 &&
            state->frame_00 >= config->start2_18 + config->duration2_1A) {
            task->phase_19 = 250;
            for (i = 0; i < 12; i++) {
                if (battle_character_tasks[i] && !battle_object_is_ma_model((BattleCommandRangeFadeTaskTask *)battle_character_tasks[i])) {
                    actor = ((BattleCommandRangeFadeTaskPayload *)((void *)TASK_SLOT0(battle_character_tasks[i])))->actor_4C;
                    for (j = 0; j < state->count_1D; j++) {
                        if (state->ids_10[j] == actor->id) {
                            actor->flags_F0 &= ~0x80000000u;
                        }
                    }
                }
            }
        }
        if (delta != 0.0f) {
            for (i = 0; i < 12; i++) {
                if (battle_character_tasks[i] && !battle_object_is_ma_model((BattleCommandRangeFadeTaskTask *)battle_character_tasks[i])) {
                    actor = ((BattleCommandRangeFadeTaskPayload *)((void *)TASK_SLOT0(battle_character_tasks[i])))->actor_4C;
                    if (actor->value_164 > 0.0f) {
                        actor->value_164 = 0.0f;
                    }
                    for (j = 0; j < state->count_1D; j++) {
                        if (state->ids_10[j] == actor->id) {
                            actor->value_164 += delta;
                            actor->flags_F0 |= 0x80000000u;
                        }
                    }
                    if (actor->value_164 <= -1.0f) {
                        actor->value_164 = -1.0f;
                    } else if (actor->value_164 > 0.0f) {
                        actor->value_164 = 0.0f;
                    }
                }
            }
        }
        break;
    case 249:
    case 250:
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    }
    state->frame_00++;
    battle_command_task_abort_check(config, &task->phase_19);
}

/* --- 0x80055A38: per-frame handler of the "SE REQUEST" command task: plays a sound effect --- */

/*
 * Departure from the decomp: the command payload (allocated 0x10 retail
 * bytes by battle_command_se_request_start) keeps retail layout, so its owner task and command source
 * words (+0x08, +0x0C) are guest addresses. The owner's battle object (task slot 0,
 * host +0x28) keeps its model reference in retail layout (battle_object.h): its
 * handle (+0x10) is a guest address of a host registry node, whose name (retail
 * +0x0C) is at host +0x10 (battle_resource.h), and its state stays the host pointer
 * at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Unless the command is kind 1, waits for its start frame, then starts the sound
 * (sound_effect_play) with the command's priority and channel (the globals' +0x70 when
 * 0): kind 6 picks one of up to three variants at random, kinds 4 and 5 wait for a
 * trigger. Then, per kind, it stops the sound when the owner's state flags say so
 * (kinds 2, 3), starts it on flag 0x100000 (kind 5) or on action 0xB/0x20 (kind 4,
 * until the end frame), and lowers it while state flag 0x100000 is set. With
 * command flag 0x8000 it waits for the sound to finish, raising globals flag 0x200.
 * It ends when the owner's model is gone (state flag 0x100), stopping the sound and
 * releasing a pending command count.
 */

void battle_command_se_request_task(BattleCommandSeRequestTaskTask *task)
{
    BattleCommandSeRequestTaskPayload *payload;
    BattleCommandSeRequestTaskState *state;
    BattleCommandSeRequestTaskSource *source;
    s16 choices[3];
    s16 count;
    s16 pick;
    s32 variant;
    void *object;
    BattleCommandSeRequestTaskOwner *owner;

    count = 0;
    payload = task->payload_24;
    owner = (BattleCommandSeRequestTaskOwner *)HOST(payload->owner_08);
    state = owner->actor_24->state_4C;
    switch (task->state_19) {
    case 0:
        if (((BattleCommandSeRequestTaskSource *)HOST(payload->source_0C))->kind_18 == 1) {
            task->state_19 = 0xFA;
            return;
        }
        task->state_19 = 1;
        if (((BattleCommandSeRequestTaskSource *)HOST(payload->source_0C))->index_1E == 0) {
            ((BattleCommandSeRequestTaskSource *)HOST(payload->source_0C))->index_1E = battle_state.count_70;
        }
        /* fall through */
    case 1:
        if (payload->frame_00 != ((BattleCommandSeRequestTaskSource *)HOST(payload->source_0C))->start_1A) {
            break;
        }
        variant = battle_action_sound_id_at(((BattleCommandSeRequestTaskSource *)HOST(payload->source_0C))->sound_20);
        source = (BattleCommandSeRequestTaskSource *)HOST(payload->source_0C);
        switch (source->kind_18) {
        case 6:
            if (source->sound_20 != 0) {
                choices[count] = battle_action_sound_id_at(source->sound_20);
                count++;
            }
            if (((BattleCommandSeRequestTaskSource *)HOST(payload->source_0C))->sound_24 != 0) {
                choices[count] = battle_action_sound_id_at(((BattleCommandSeRequestTaskSource *)HOST(payload->source_0C))->sound_24);
                count++;
            }
            if (((BattleCommandSeRequestTaskSource *)HOST(payload->source_0C))->sound_26 != 0) {
                choices[count] = battle_action_sound_id_at(((BattleCommandSeRequestTaskSource *)HOST(payload->source_0C))->sound_26);
                count++;
            }
            if (count != 0) {
                pick = game_rand() % count;
            } else {
                pick = 0;
            }
            source = (BattleCommandSeRequestTaskSource *)HOST(payload->source_0C);
            payload->handle_04 = sound_effect_play(source->priority_22, (s8)source->index_1E, (s8)choices[pick]);
            break;
        case 4:
        case 5:
            break;
        default:
            payload->handle_04 = sound_effect_play(source->priority_22, (s8)source->index_1E, (s8)variant);
            break;
        }
        task->state_19 = 2;
        break;
    case 2:
        source = (BattleCommandSeRequestTaskSource *)HOST(payload->source_0C);
        switch (source->kind_18) {
        default:
            task->state_19 = 0xFA;
            break;
        case 2:
            if (state->flags_EC & 0x20000) {
                sound_request_stop_by_id(payload->handle_04);
                task->state_19 = 0xFA;
            }
            break;
        case 3:
            if (state->flags_F0 & 0x200000) {
                state->flags_F0 &= ~0x200000U;
                sound_request_stop_by_id(payload->handle_04);
                task->state_19 = 0xFA;
            }
            break;
        case 5:
            if (state->flags_F0 & 0x100000) {
                variant = battle_action_sound_id_at(source->sound_20);
                state->flags_F0 &= ~0x100000U;
                source = (BattleCommandSeRequestTaskSource *)HOST(payload->source_0C);
                payload->handle_04 = sound_effect_play(source->priority_22, (s8)source->index_1E, (s8)variant);
                task->state_19 = 0xFA;
            }
            break;
        case 4:
            object = battle_character_resolve_partner(owner);
            if (battle_character_motion_matches_action(object, 0xB, -1) != 0 || battle_character_motion_matches_action(object, 0x20, -1) != 0) {
                variant = battle_action_sound_id_at(((BattleCommandSeRequestTaskSource *)HOST(payload->source_0C))->sound_20);
                source = (BattleCommandSeRequestTaskSource *)HOST(payload->source_0C);
                payload->handle_04 = sound_effect_play(source->priority_22, (s8)source->index_1E, (s8)variant);
                task->state_19 = 0xFA;
            }
            if (payload->frame_00 >= ((BattleCommandSeRequestTaskSource *)HOST(payload->source_0C))->end_1C) {
                task->state_19 = 0xFA;
            }
            break;
        }
        if (payload->handle_04 != 0 && (state->flags_EC & 0x100000)) {
            sound_handle_set_volume(payload->handle_04, -0x20);
        }
        if (task->state_19 == 0xFA && payload->handle_04 != 0 && (((BattleCommandSeRequestTaskSource *)HOST(payload->source_0C))->flags_10 & 0x8000)) {
            battle_state.flags |= 0x200;
            task->state_19 = 3;
        }
        break;
    case 3:
        if (sound_handle_is_playing(payload->handle_04) == 0) {
            task->state_19 = 0xFA;
        } else {
            battle_state.flags |= 0x200;
            break;
        }
        /* fall through */
    case 0xF9:
        if (payload->handle_04 != 0) {
            sound_request_stop_by_id(payload->handle_04);
        }
        /* fall through */
    case 0xFA:
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    }
    payload->frame_00++;
    if ((state->flags_EC & 0x100) && battle_name_classify_six_pairs((u8 *)((BattleResourceNode *)HOST(((BattleCommandSeRequestTaskOwner *)HOST(payload->owner_08))->actor_24->model_10))->name_10) < 0) {
        task->state_19 = 0xFA;
    }
    battle_command_task_abort_check((BattleCommandSeRequestTaskSource *)HOST(payload->source_0C), &task->state_19);
}

/* --- 0x80055E94: "DEBUG FRAME" task callback --- */

/*
 * "DEBUG FRAME" task callback: finish immediately (done flag 0x40,
 * pending count -1).
 */
void battle_command_debug_frame_task(u8 *task) {
    u32 *counter;

    task[0x18] |= 0x40;
    counter = (u32 *)(((u8 *)&battle_state) + 0x1C4);
    *counter -= 1;
}

/* --- 0x80055EB8: "ZOOM SCREEN" task callback --- */

/*
 * Departure from the decomp: the task's
 * slot 0 (its payload) is at host +0x28, as the host header (task.h) has it, where the
 * decomp reads retail +0x24. The payload's block pointer follows `pad[0x4C]` in its
 * creator battle_command_zoom_screen_start's view, which puts it at host +0x50 (as the battle object's state,
 * decision 0010); it is read there instead of at raw +0x4C.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010.
 *
 * See the comment above the function.
 */

/*
 * "ZOOM SCREEN" task callback: free the payload's +0x4C block and
 * finish (done flag 0x40, pending count -1).
 */
void battle_command_zoom_screen_task(u8 *task) {
    u32 *counter;

    arena_free_list0_clone(*(void **)((u8 *)((SkiesTask *)task)->slots[0] + 0x50));
    task[0x18] |= 0x40;
    counter = (u32 *)(((u8 *)&battle_state) + 0x1C4);
    *counter -= 1;
}

/* --- 0x80055F0C: per-frame handler of the "PARTICLE SPR" command task: draws a field of sprite particles --- */

/*
 * Departure from the decomp: the payload is a host battle
 * object (battle_object.h): its texture word (+0x08, from battle_model_reference_load_by_id's model
 * reference) is a guest address and its 0x30-byte work record (allocated by
 * battle_command_particle_spr_start) is the host pointer at +0x50. The work record keeps retail layout,
 * so its owner, attachment, position and angle buffers and config words (+0x04,
 * +0x08, +0x20, +0x24, +0x2C) are guest addresses; the buffers (arena_allocate_filled) and
 * the attachment matrix (battle_effect_attachment_matrix_create, battle_effect_attachment_matrix_free take a host `void **`) pass
 * through host locals.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Phase 0 allocates the particle positions (and angles when the config oscillates),
 * references the config's model and attaches to the owner (battle_effect_attachment_matrix_create). Phase 1
 * waits for the start frame and sets up the opacity fades and scale. Phase 2
 * scatters the particles in a ring around the config's origin, placed relative to
 * the owner or the attachment. Phase 3 runs until the end frame: fades, grows the
 * scale to its limit, oscillates the particles and draws them as point sprites with
 * the payload's texture. Phases 249/250 free the buffers, detach (battle_effect_attachment_matrix_free),
 * release the model, free the work record and kill the task.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

void battle_command_particle_spr_task(Task *task) {
    Payload *payload = task->payload;
    State *state = payload->state;
    Vec3f position;
    Context context;
    Config *config = (Config *)HOST(state->config);
    void *buffer;
    void *attachment;
    s16 i;
    u32 color;
    switch (task->phase) {
    case 0:
        arena_allocate_filled(&buffer, config->count * sizeof(Vec3f), 0);
        state->positions = GUEST(buffer);
        if (config->oscillation != 0.0f) {
            arena_allocate_filled(&buffer, config->count * sizeof(float), 0);
            state->angles = GUEST(buffer);
        }
        battle_mld_add_reference(config->model);
        attachment = HOST(state->attachment);
        battle_effect_attachment_matrix_create(config->flags, HOST(state->owner), config->attachment,
                    &attachment);
        state->attachment = GUEST(attachment);
        task->phase = 1;
        break;
    case 1:
        if (state->frame < config->start)
            break;
        task->phase = 2;
        if (config->opacity == 0 || config->opacity > 255)
            config->opacity = 255;
        state->opacity = config->opacity;
        state->fade_out = state->opacity / config->fade_out;
        if (config->fade_in != 0) {
            state->fade_in = state->opacity / config->fade_in;
            state->opacity = 0;
        }
        state->scale = config->scale;
        break;
    case 2:
        for (i = 0; i < config->count; i++) {
            float radius = config->radius * (3.0517578e-5f * game_rand());
            vector_z_rotate_by_mode(&position, 0, 0.0f, 360.0f * (3.0517578e-5f * game_rand()),
                        radius);
            ((Vec3f *)HOST(state->positions))[i].x = position.x + config->origin.x;
            ((Vec3f *)HOST(state->positions))[i].y = config->height +
                                    config->height_range * (3.0517578e-5f * game_rand());
            ((Vec3f *)HOST(state->positions))[i].z = position.z + config->origin.z;
            ((float *)HOST(state->angles))[i] = 360.0f * (3.0517578e-5f * game_rand());
            position.x = ((Vec3f *)HOST(state->positions))[i].x;
            position.y = ((Vec3f *)HOST(state->positions))[i].y;
            position.z = ((Vec3f *)HOST(state->positions))[i].z;
            if (state->attachment == 0) {
                switch (config->flags & 15) {
                case 0:
                    battle_object_local_to_world(&position, &payload->position, HOST(state->owner));
                    ((Vec3f *)HOST(state->positions))[i].x = payload->position.x;
                    ((Vec3f *)HOST(state->positions))[i].y = payload->position.y;
                    ((Vec3f *)HOST(state->positions))[i].z = payload->position.z;
                    break;
                }
            } else {
                battle_point_transform_optional(&position, &payload->position, HOST(state->attachment));
                ((Vec3f *)HOST(state->positions))[i].x = payload->position.x;
                ((Vec3f *)HOST(state->positions))[i].y = payload->position.y;
                ((Vec3f *)HOST(state->positions))[i].z = payload->position.z;
            }
        }
        task->phase = 3;
    case 3:
        if (config->end >= 0 && state->frame >= config->end) {
            task->phase = 250;
            break;
        }
        if (state->frame >= config->end - config->fade_out) {
            if (state->opacity >= state->fade_out)
                state->opacity -= state->fade_out;
            else {
                state->opacity = 0;
                task->phase = 250;
            }
        }
        if (state->frame < config->start + config->fade_in) {
            if (state->opacity + state->fade_in < config->opacity)
                state->opacity += state->fade_in;
            else
                state->opacity = config->opacity;
        }
        state->scale += config->step;
        if (state->scale >= config->limit)
            state->scale = config->limit;
        if (config->oscillation != 0.0f) {
            for (i = 0; i < config->count; i++) {
                ((Vec3f *)HOST(state->positions))[i].x += config->oscillation *
                                         angle_sine_16bit((int)(182.04445f * ((float *)HOST(state->angles))[i]));
                ((float *)HOST(state->angles))[i] += config->angle_step;
                if (((float *)HOST(state->angles))[i] > 360.0f)
                    ((float *)HOST(state->angles))[i] = 0.0f;
            }
        }
        draw_context_init_default(&context);
        if (config->flags & 0x20000000) {
            context.words[7] = 8;
            context.words[8] = 10;
        }
        if (draw_context_push(&context)) {
            color = 0xFFFFFF00 | state->opacity;
            state->texture_frame++;
            if (state->texture_frame >= ((Texture *)HOST(payload->texture))->frames)
                state->texture_frame = 0;
            render_texture_select_list((Texture *)HOST(payload->texture));
            battle_texture_list_select_clamped((Texture *)HOST(payload->texture), state->texture_frame);
            deferred_open_recording_mode3();
            render_set_depth_test(1, 3, 0);
            primitive_begin_textured_points(state->texture_frame, color, 1);
            primitive_draw_textured_points((Vec3f *)HOST(state->positions), config->count, 0.01f + state->scale,
                        state->scale);
            primitive_end_textured_points();
            render_set_depth_test(1, 3, 1);
            display_list_note_drawn(1);
            deferred_file_last_list(7, 100.0f);
            display_list_note_drawn(0);
            draw_context_pop(0);
        }
        break;
    case 249:
    case 250:
        arena_free_list0_clone(HOST(state->positions));
        if (state->angles)
            arena_free_list0_clone(HOST(state->angles));
        attachment = HOST(state->attachment);
        battle_effect_attachment_matrix_free(config->flags, HOST(state->owner), config->attachment,
                    &attachment);
        battle_mld_file_id_release(config->model);
        arena_free_list0_clone(state);
        task->flags |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    }
    state->frame++;
    battle_command_task_abort_check(config, &task->phase);
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x800565B0: per-frame handler of a sweeping hit-area command task --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the command payload (allocated 0x48 retail bytes by battle_command_cone_colision_start)
 * keeps retail layout, so its owner task, attachment matrix and config words
 * (+0x04, +0x08, +0x44) are guest addresses. The owner's battle state (the battle
 * object's host pointer at +0x50) keeps retail layout: its model table (+0x154) is
 * a guest address, which the host view would move to +0x158.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 marks the owner busy and records its grid cell. State 1 waits for the
 * start frame, attaches a matrix to the owner's model joint in mode 2 and sets the
 * sweep's two ends and velocity. State 2 transforms the triangle (origin and the
 * two ends) by the matrix or the owner, finds the members inside it (battle_grid_collect_triangle)
 * and applies the hit to each new one (battle_actor_state_byte_equals, or battle_characters_on_opposite_sides with flag
 * 0x2000), knocking back or moving the target per the config flags, draws the
 * triangle in debug, and widens the ends until the limit frame; it ends when the
 * triangle leaves the field. State 0xFA detaches and frees the matrix and kills the
 * task. Flag 0x2000 pauses the sweep with the globals' +0x1CC flags.
 */

void battle_command_sweeping_hit_area_task(BattleCommandSweepingHitAreaTaskTask *task) {
    s16 i;
    s8 found;
    Vec3f *third;
    s16 k;
    s8 id;
    BattleCommandSweepingHitAreaTaskPayload *payload;
    SkiesTask *object;
    BattleCommandSweepingHitAreaTaskConfig *config;
    BattleCommandSweepingHitAreaTaskActor *actor;
    s16 count;
    s32 option;
    Vec3f transformed[2];
    Vec3f base;
    s8 targets[14];
    Vec3f reference;
    Vec3f output;
    BattleCommandSweepingHitAreaTaskColor color_a;
    BattleCommandSweepingHitAreaTaskColor color_b;

    option = 0;
    payload = task->payload_24;
    object = (SkiesTask *)HOST(payload->object_04);
    config = (BattleCommandSweepingHitAreaTaskConfig *)HOST(payload->config_44);
    actor = ((BattleCommandSweepingHitAreaTaskInner *)TASK_SLOT0(object))->actor_4C;
    if (config->flags_10 & 0x400) {
        option = 1;
    }
    switch (task->state_19) {
    case 0:
        actor->flags_EC |= 0x80000;
        actor->flags_EC |= 0x40000;
        battle_characters_clear_control_flag();
        battle_actor_effective_mode(object, &payload->x_1A, &payload->y_1C);
        task->state_19 = 1;
    case 1:
        if (payload->tick_00 < config->start_14) {
            break;
        }
        task->state_19 = 2;
        switch (config->flags_10 & 0xF) {
        case 2:
            payload->controller_08 = GUEST(arena_allocate_tracked(0x40));
            battle_motion_matrix_push(HOST(payload->controller_08), HOST(actor->model_154), config->kind_18, 0);
            break;
        }
        battle_vector_copy(&config->origin_1C, &payload->ends_20[0]);
        battle_vector_copy(&config->origin_1C, &payload->ends_20[1]);
        battle_spread_to_xz_direction(&payload->velocity_38, config->scale_30);
        break;
    case 2:
        count = 3;
        for (i = 0; i < 2; i++) {
            if (payload->controller_08 != 0) {
                battle_point_transform_optional(&payload->ends_20[i], &transformed[i], HOST(payload->controller_08));
                battle_point_transform_optional(&config->origin_1C, &base, HOST(payload->controller_08));
            } else {
                battle_object_local_to_world(&payload->ends_20[i], &transformed[i], object);
                battle_object_local_to_world(&config->origin_1C, &base, object);
            }
            if (battle_point_xz_within_67_5(&transformed[i]) == 0) {
                count--;
            }
        }
        battle_vector_copy(&payload->ends_20[0], &reference);
        reference.x = 0.0f;
        if (payload->controller_08 != 0) {
            battle_point_transform_optional(&reference, &output, HOST(payload->controller_08));
        } else {
            battle_object_local_to_world(&reference, &output, object);
        }
        if (battle_point_xz_within_67_5(&output) == 0) {
            count--;
        }
        third = &transformed[1];
        found = battle_grid_collect_triangle(&base, &transformed[0], third, targets);
        for (k = 0; k < found; k++) {
            id = targets[k];
            if (id < 0) {
                break;
            }
            if (id == actor->id_00) {
                continue;
            }
            if (payload->seen_0C[id] != 0) {
                continue;
            }
            payload->seen_0C[id] = 1;
            actor->target_5A = targets[k];
            if (battle_actor_state_byte_equals(targets[k], object) != 0) {
                if (!(config->flags_2C & 0x4000)) {
                    task->state_19 = 0xFA;
                }
                if (config->flags_2C & 0x400) {
                    battle_character_enable_action_state(object);
                } else {
                    actor->flags_EC |= 0x80;
                    battle_object_prepare_update(object, payload->x_1A, payload->y_1C, option);
                    actor->flags_EC &= ~0x80;
                }
            } else if (config->flags_2C & 0x2000) {
                if (battle_characters_on_opposite_sides(targets[k], object) != 0) {
                    if (config->flags_2C & 0x400) {
                        battle_character_enable_action_state(object);
                    } else {
                        actor->flags_EC |= 0x80;
                        battle_object_prepare_update(object, payload->x_1A, payload->y_1C, option);
                        actor->flags_EC &= ~0x80;
                    }
                }
            }
            if (config->flags_2C & 0x8000) {
                task->state_19 = 0xFA;
            }
        }
        if (((*(SkiesTask * *)&battle_debug_root) != 0 && (((BattleCommandSweepingHitAreaTaskDebug *)TASK_SLOT0(*(SkiesTask * *)&battle_debug_root))->flags_3C & 0x40)) ||
            (battle_debug_flags & 0x20000000)) {
            color_a.red = 0xFF;
            color_a.green = 0xFF;
            color_a.blue = 0;
            color_a.alpha = 0;
            color_b.red = 0xFF;
            color_b.green = 0xFF;
            color_b.blue = 0;
            color_b.alpha = 0;
            battle_draw_coloured_line(&base, &transformed[0], &color_a, &color_b);
            battle_draw_coloured_line(&base, third, &color_a, &color_b);
            battle_draw_coloured_line(&transformed[0], third, &color_a, &color_b);
        }
        if (payload->tick_00 < config->limit_16 || config->limit_16 == 0) {
            payload->ends_20[0].x += payload->velocity_38.x * config->speed_28;
            payload->ends_20[0].z += payload->velocity_38.z * config->speed_28;
            payload->ends_20[1].x -= payload->velocity_38.x * config->speed_28;
            payload->ends_20[1].z += payload->velocity_38.z * config->speed_28;
        }
        if (count <= 0) {
            task->state_19 = 0xFA;
        }
        break;
    case 3:
        break;
    case 4:
        if (battle_state.command_flags & 0x20) {
            task->state_19 = 1;
            payload->tick_00 = config->start_14;
        }
        break;
    case 0xFA:
        battle_character_finish_history_entry(actor);
        if (payload->controller_08 != 0) {
            battle_motion_matrix_remove_by_node(HOST(payload->controller_08), HOST(actor->model_154), config->kind_18);
            arena_free_list0_clone(HOST(payload->controller_08));
        }
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    }
    payload->tick_00++;
    if (config->flags_06 & 0x2000) {
        if ((s32)task->state_19 != 1) {
            battle_state.command_flags |= 0x10;
        }
        if ((battle_state.command_flags & 0x80) && !(battle_state.command_flags & 0x20)) {
            switch (task->state_19) {
            case 1:
                task->state_19 = 4;
                break;
            }
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80056B6C: per-frame handler of the "SCREENSHOT" command task --- */

/*
 * Departure from the decomp: the command payload (allocated 0x90 retail bytes by battle_command_screenshot_start)
 * keeps retail layout: its first 0x4C bytes are the model record (battle_object.h),
 * whose motion word (+0x0C, an MLD value battle_model_record_read_chunk_value stores as a guest address) and
 * registry node (+0x10) are guest addresses; the battle_command_screen_effect input block at +0x60
 * holds guest addresses (the payload, the two motions), and the params word (+0x8C,
 * the resource entry's payload) is one too. The registry node keeps its host layout
 * (battle_resource.h), its MLD file the host pointer at +0x08.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Takes the params' MLD (battle_mld_add_reference) and sets the model record's rotation from the
 * params. At the start frame claims the screen overlay (flag 0x40000000) and
 * fetches the part's motion (battle_model_record_read_chunk_value); then each frame advances the motion
 * frame (holding the last frame for params flag 0x08000000, else looping), fetches
 * the second motion and queues a battle_command_screen_effect draw of the payload's model record;
 * from the end frame fades the alpha over the params' fade duration, then releases
 * the overlay (capture_release_texture) and the MLD and decrements the pending count.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Preserve both readiness queries and their separate boolean branches. */
static inline int ready(void) {
    int result;
    if (capture_find_or_setup_texture(1) == 0) {
        if (capture_find_or_setup_texture(1) != 0)
            result = 1;
        else
            result = 0;
    } else
        result = 1;
    return result;
}
/* A zero duration completes immediately; the stored fade floor is -1. */
static inline int fade(Data *data, int duration_wide) {
    s16 duration = (s16)duration_wide; /* skies: narrowed on entry, as on PowerPC */
    if (duration == 0)
        return 0;
    data->alpha -= 1.0f / (f32)duration;
    if (data->alpha <= -1.0f) {
        data->alpha = -1.0f;
        return 0;
    }
    return 1;
}
void battle_command_screenshot_task(Object *object) {
    Data *data = object->data;
    Sequence *sequence = (Sequence *)HOST(data->sequence);
    switch (object->state) {
    case 0:
        battle_mld_add_reference(sequence->resource);
        data->rotation[0] = (int)(182.04444885253906f * sequence->rotation[0]);
        data->rotation[1] = (int)(182.04444885253906f * sequence->rotation[1]);
        data->rotation[2] = (int)(182.04444885253906f * sequence->rotation[2]);
        object->state = 1;
        if (!ready()) {
            object->state = 3;
            return;
        }
    case 1:
        if (data->tick != sequence->start)
            break;
        battle_state.flags |= 0x40000000u;
        battle_model_record_read_chunk_value(((Model *)HOST(data->model))->resource, &data->clip, 0, data->part);
        data->frame = sequence->frame;
        if (!ready()) {
            object->state = 3;
            return;
        }
        object->state = 2;
    case 2:
        if (data->tick == sequence->release && sequence->release != 0)
            battle_state.flags &= ~0x40000000u;
        if (data->tick >= sequence->start) {
            if (data->clip != 0) {
                data->frame += 1.0f;
                if (data->frame >= (f32)((Clip *)HOST(data->clip))->length - 1.0f) {
                    if (sequence->flags & 0x08000000)
                        data->frame = (f32)((Clip *)HOST(data->clip))->length - 1.0f;
                    else
                        data->frame = 0.0f;
                }
            }
            data->callback.clip = data->clip;
            battle_model_record_read_chunk_value(((Model *)HOST(data->model))->resource, &data->callback.model, 1, data->part);
            data->callback.owner = GUEST(data);
            data->callback.frame = data->frame;
            battle_deferred_queue_append(battle_command_screen_effect, &data->callback, 0);
        }
        if (data->tick >= sequence->end) {
            if (!fade(data, sequence->fade_duration)) {
                battle_state.flags &= ~0x40000000u;
                object->state = 250;
            }
            data->callback.alpha = data->alpha;
        }
        break;
    case 249:
        battle_state.flags &= ~0x40000000u;
    case 250:
        capture_release_texture();
    case 3:
        battle_mld_file_id_release(sequence->resource);
        object->flags |= 0x40;
        --battle_state.pending_command_tasks;
        return;
    }
    ++data->tick;
    battle_command_task_abort_check(sequence, &object->state);
}

/* --- 0x80056F30: step a fade value up toward 0.0 --- */

/*
 * fade_value_step_toward_zero: step a fade value up toward 0.0.
 *
 * Game: adds 1 / steps, clamps at 0.0 and reports whether more remains; rejects zero steps.
 * In: value pointer, steps.
 * Out: 1 while more remains.
 * Side effects: writes the value.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int fade_value_step_toward_zero(f32 *value, int steps_wide) { s16 steps = (s16)steps_wide; /* skies: narrowed on entry, as on PowerPC */
    if (steps == 0) {
        return 0;
    }

    *value += 1.0f / (f32)steps;

    if (*value >= 0.0f) {
        *value = 0.0f;
        return 0;
    }

    return 1;
}

/* --- 0x80056FA4: store one of two start constants --- */

/*
 * fade_value_select_start: store one of two start constants.
 *
 * Game: stores lbl_803487E0 when the selector is non-zero, else lbl_803487D8.
 * In: destination, selector.
 * Out: none.
 * Side effects: writes the destination.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void fade_value_select_start(f32 *dst, int value_wide) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    if (value != 0) {
        *dst = -1.0f;
        return;
    }

    *dst = 0.0f;
}

/* --- 0x80056FC4: step a fade value down toward -1.0 --- */

/*
 * fade_value_step_toward_minus_one: step a fade value down toward -1.0.
 *
 * Game: subtracts 1 / steps, clamps at -1.0 and reports whether more remains.
 * In: value pointer, steps.
 * Out: 1 while more remains.
 * Side effects: writes the value.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int fade_value_step_toward_minus_one(f32 *value, int steps_wide) { s16 steps = (s16)steps_wide; /* skies: narrowed on entry, as on PowerPC */
    if (steps == 0) {
        return 0;
    }

    *value -= 1.0f / (f32)steps;

    if (*value <= -1.0f) {
        *value = -1.0f;
        return 0;
    }

    return 1;
}

/* --- 0x80057038: per-frame handler of a rising sprite-particle command task --- */

/*
 * Departure from the decomp: the payload is a host battle object
 * (battle_object.h): its work record is the host pointer at +0x50 and its retail
 * tail (+0x50 model id, +0x54 marker) is at host +0x58, as the decomp's view
 * already puts it. The 0x44-byte work record (allocated by battle_command_upsmoke_sp_start) keeps
 * retail layout, so its owner task and config words (+0x24, +0x40) are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Phase 0 references the config's model and records its id in the payload. Phase 1
 * waits for the start frame, sets the opacity fades, places the particle between
 * two points around the config position (relative to the owner per the attach mode)
 * and picks a random phase. Phase 3 runs until the end frame: fades, grows the
 * scale, drifts the particle upward with random sideways jitter and optional
 * oscillation, picks the transform frame (battle_effect_keyframe_value) and draws it (battle_effect_draw_quad).
 * Phases 249/250 release the model, free the work record and kill the task.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

void battle_command_rising_particles_task(BattleCommandRisingParticlesTaskTask *task) {
    BattleCommandRisingParticlesTaskPayload *payload = task->payload;
    BattleCommandRisingParticlesTaskState *state = payload->state;
    BattleCommandRisingParticlesTaskConfig *config = (BattleCommandRisingParticlesTaskConfig *)HOST(state->config);
    float saved_y = 0.0f;
    float direction;
    int variant, saved_render;
    Vec3f low, high;
    switch (task->phase) {
    case 0:
        battle_mld_add_reference(config->model);
        task->phase = 1;
        task->payload->model = config->model;
        task->payload->marker = -1;
    case 1:
        if (state->frame < state->start)
            break;
        if (config->opacity == 0 || config->opacity > 255)
            config->opacity = 255;
        state->opacity = config->opacity;
        state->fade_out = state->opacity / config->fade_out;
        if (config->fade_in != 0) {
            state->fade_in = state->opacity / config->fade_in;
            state->opacity = 0;
        }
        switch (config->flags & 15) {
        case 1:
            battle_vector_copy(&config->position, &low);
            battle_vector_copy(&config->position, &high);
            break;
        case 0:
            battle_object_local_to_world(&config->position, &low, HOST(state->owner));
            battle_object_local_to_world(&config->position, &high, HOST(state->owner));
            break;
        case 4:
            battle_actor_transform_point_by_record(&config->position, &low, HOST(state->owner));
            battle_actor_transform_point_by_record(&config->position, &high, HOST(state->owner));
            break;
        case 5:
            battle_character_transform_point(&config->position, &low, HOST(state->owner));
            battle_character_transform_point(&config->position, &high, HOST(state->owner));
            break;
        }
        low.z -= state->radius;
        high.z += state->radius;
        low.y += state->height;
        high.y += state->height;
        battle_camera_offset_from_two_points(&payload->position, &low, &high, state->interpolation,
                    state->angle);
        state->angle = 360.0f * (3.0517578e-5f * game_rand());
        state->velocity = config->speed_y;
        task->phase = 3;
        break;
    case 3:
        if (state->end >= 0 && state->frame >= state->end) {
            task->phase = 250;
        } else {
            if (state->frame >= state->end - config->fade_out) {
                if (state->opacity >= state->fade_out)
                    state->opacity -= state->fade_out;
                else {
                    state->opacity = 0;
                    task->phase = 250;
                }
            }
            if (state->frame < state->start + config->fade_in) {
                if (state->opacity + state->fade_in < config->opacity)
                    state->opacity += state->fade_in;
                else
                    state->opacity = config->opacity;
            } else if (state->frame == state->start + config->fade_in)
                state->opacity = config->opacity;
            state->scale += state->delta;
            if (state->scale >= state->limit)
                state->scale = state->limit;
            direction = 1.0f;
            if (3.0517578e-5f * game_rand() >= 0.5f)
                direction *= -1.0f;
            payload->position.x +=
                direction * (config->jitter_x * (3.0517578e-5f * game_rand()));
            payload->position.y += state->velocity;
            if (3.0517578e-5f * game_rand() >= 0.5f)
                direction *= -1.0f;
            payload->position.z +=
                direction * (config->jitter_z * (3.0517578e-5f * game_rand()));
            state->velocity += config->acceleration;
            if (config->oscillation != 0.0f) {
                saved_y = payload->position.y;
                payload->position.y += config->oscillation *
                                       angle_sine_16bit((int)(182.04445f * state->angle));
                state->angle += config->angle_step;
                if (state->angle > 360.0f)
                    state->angle = 0.0f;
            }
            variant = 0;
            if (task->payload->model == 0x170175) {
                saved_render = battle_render_get_submit_flags();
                battle_render_set_submit_flags(0x4000);
            }
            state->transform = battle_effect_keyframe_value(state->counter, (u8 *)config + 0x42,
                                           config->transform_start,
                                           config->transform_end);
            if (config->flags & 0x20000000)
                variant = 1;
            if (state->transform < 0)
                state->transform = 0;
            payload->scale = state->scale;
            battle_effect_draw_quad(variant, payload, state->transform,
                        -1.0f + (float)state->opacity / 255.0f, 0,
                        state->render, battle_effect_flags_to_render_mode(config->flags));
            if (payload->model == 0x170175)
                battle_render_set_submit_flags(saved_render);
            if (config->oscillation != 0.0f)
                payload->position.y = saved_y;
        }
        state->counter++;
        break;
    case 249:
    case 250:
        battle_mld_file_id_release(config->model);
        arena_free_list0_clone(state);
        task->flags |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    }
    state->frame++;
    battle_command_task_abort_check(config, &task->phase);
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x800576B0: per-frame handler of the "ICON CONTROLL" command task --- */

/*
 * Departure from the decomp: the command payload (allocated 0xC retail bytes by battle_command_icon_controll_start)
 * keeps retail layout, so its owner task (+0x04) and params (+0x08, the resource
 * entry's payload) are guest addresses, where the decomp's view put host pointers
 * at +0x08 and +0x10, past the allocation. The actors' battle object states are
 * their host pointers at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Ends when the main battle task lacks flag 0x10. Drives the members' status icons
 * by the params' flags: 0x20000000 shows the owner's icon (battle_status_window_dispatch_gated) from the
 * start frame to the end frame and then plays the params' action (battle_slot_set_activity_mode_guarded,
 * waiting out battle_slot_activity_mode state 3) or clears it; 0x40000000 sets the owner's icon
 * at the start frame; otherwise marks every actor (flag 0x800000 of +0xF0), starts
 * their pending transitions at the start frame (battle_actor_resolve_queued_actions) and settles them at
 * the end frame, holding the icons (battle_actor_mask_set_low, battle_actor_mask_clear_low) for flag 0x80000000.
 * Advances the command script each frame.
 */

static inline void mark_actor(SkiesTask *actor) {
    if (actor != 0) {
        BattleState *actor_resource = ((BattleObject *)TASK_SLOT0(actor))->state;
        actor_resource->flags_F0 |= 0x00800000U;
    }
}

static inline void begin_actor_transition(SkiesTask *actor,
                                          BattleCommandIconControllTaskPayload *payload) {
    if (actor != 0) {
        BattleState *actor_resource = ((BattleObject *)TASK_SLOT0(actor))->state;
        if ((actor_resource->flags_F0 & 0x08000000) != 0) {
            battle_actor_resolve_queued_actions(actor, 0, ((BattleCommandIconControllTaskConfig *)HOST(payload->config_08))->duration_1A);
        }
    }
}

void battle_command_icon_controll_task(BattleCommandIconControllTaskTask *task) {
    BattleState *actor_resource;
    s16 i;
    BattleState *resource;
    BattleCommandIconControllTaskPayload *payload = task->payload_24;

    resource = ((BattleObject *)TASK_SLOT0((SkiesTask *)HOST(payload->owner_04)))->state;

    if (battle_debug_root != 0 && (((BattleCommandSweepingHitAreaTaskDebug *)TASK_SLOT0(battle_debug_root))->flags_3C & 0x10) == 0) {
        task->state_19 = 0xFA;
        return;
    }

    switch (task->state_19) {
    case 0:
        if ((((BattleCommandIconControllTaskConfig *)HOST(payload->config_08))->flags_10 & 0x20000000) == 0 &&
            (((BattleCommandIconControllTaskConfig *)HOST(payload->config_08))->flags_10 & 0x40000000) == 0) {
            s16 slot;
            for (slot = 0; slot < 12; slot++) {
                SkiesTask *actor = ((SkiesTask * *)&battle_character_tasks)[slot];
                if (actor != 0) {
                    mark_actor(actor);
                }
            }
        }
        task->state_19 = 2;
        /* fall through */
    case 2:
        if ((((BattleCommandIconControllTaskConfig *)HOST(payload->config_08))->flags_10 & 0x20000000) != 0) {
            BattleState *owner_resource =
                ((BattleObject *)TASK_SLOT0((SkiesTask *)HOST(payload->owner_04)))->state;

            if ((((BattleCommandIconControllTaskConfig *)HOST(payload->config_08))->flags_10 & 0x80000000) != 0) {
                battle_slot_wait_bits |= 1 << owner_resource->slot;
            }
            if (payload->frame_00 >= ((BattleCommandIconControllTaskConfig *)HOST(payload->config_08))->start_14) {
                battle_status_window_dispatch_gated(owner_resource->slot, ((BattleCommandIconControllTaskConfig *)HOST(payload->config_08))->duration_1A);
                task->state_19 = 3;
            } else {
                battle_status_window_show_or_hide_gated(owner_resource->slot, 0);
            }
            break;
        }

        if ((((BattleCommandIconControllTaskConfig *)HOST(payload->config_08))->flags_10 & 0x40000000) != 0) {
            if (payload->frame_00 == ((BattleCommandIconControllTaskConfig *)HOST(payload->config_08))->start_14) {
                s16 action = ((BattleCommandIconControllTaskConfig *)HOST(payload->config_08))->action_1C;
                if (action != 0) {
                    battle_slot_set_activity_mode_guarded(resource->slot, 2, action, 1);
                } else {
                    battle_status_window_show_or_hide_gated(resource->slot, 0);
                }
            }
            break;
        }

        if (payload->frame_00 >= ((BattleCommandIconControllTaskConfig *)HOST(payload->config_08))->start_14 &&
            payload->frame_00 <= ((BattleCommandIconControllTaskConfig *)HOST(payload->config_08))->end_16 &&
            (((BattleCommandIconControllTaskConfig *)HOST(payload->config_08))->flags_10 & 0x80000000) != 0) {
            battle_actor_mask_set_low();
        }

        if (payload->frame_00 == ((BattleCommandIconControllTaskConfig *)HOST(payload->config_08))->start_14) {
            s16 slot;
            for (slot = 0; slot < 12; slot++) {
                SkiesTask *actor = ((SkiesTask * *)&battle_character_tasks)[slot];
                if (actor != 0) {
                    begin_actor_transition(actor, payload);
                }
            }
        } else if (payload->frame_00 == ((BattleCommandIconControllTaskConfig *)HOST(payload->config_08))->end_16) {
            task->state_19 = 0xFA;
            for (i = 0; i < 12; i++) {
                SkiesTask *actor = ((SkiesTask * *)&battle_character_tasks)[i];
                if (actor != 0) {
                    if (actor != 0) {
                        actor_resource = ((BattleObject *)TASK_SLOT0(actor))->state;
                        if ((actor_resource->flags_F0 & 0x08000000) != 0) {
                            s16 action = ((BattleCommandIconControllTaskConfig *)HOST(payload->config_08))->action_1C;
                            if (action != 0) {
                                battle_slot_set_activity_mode_guarded(actor_resource->slot, 2, action, 1);
                            } else {
                                battle_status_window_show_or_hide_gated(actor_resource->slot, 0);
                            }
                        }
                        actor_resource->flags_F0 &= ~0x08000000U;
                    }
                }
            }
            if ((((BattleCommandIconControllTaskConfig *)HOST(payload->config_08))->flags_10 & 0x80000000) != 0) {
                battle_actor_mask_clear_low();
            }
        }
        break;
    case 3:
        if ((((BattleCommandIconControllTaskConfig *)HOST(payload->config_08))->flags_10 & 0x80000000) != 0) {
            battle_slot_wait_bits |= 1 << resource->slot;
        }
        if (payload->frame_00 >= ((BattleCommandIconControllTaskConfig *)HOST(payload->config_08))->end_16) {
            if (((BattleCommandIconControllTaskConfig *)HOST(payload->config_08))->action_1C != 0) {
                task->state_19 = 4;
            } else {
                if ((((BattleCommandIconControllTaskConfig *)HOST(payload->config_08))->flags_10 & 0x80000000) != 0) {
                    battle_slot_wait_bits &= ~(1 << resource->slot);
                }
                battle_status_window_show_or_hide_gated(resource->slot, 0);
                task->state_19 = 0xFA;
            }
        }
        break;
    case 4:
        if (battle_slot_activity_mode(resource->slot) == 3) {
            break;
        }
        battle_slot_set_activity_mode_guarded(resource->slot, 2, ((BattleCommandIconControllTaskConfig *)HOST(payload->config_08))->action_1C, 1);
        payload->countdown_02 = ((BattleCommandIconControllTaskConfig *)HOST(payload->config_08))->action_1C;
        task->state_19 = 5;
        /* fall through */
    case 5:
        if (payload->countdown_02 == 0) {
            if ((((BattleCommandIconControllTaskConfig *)HOST(payload->config_08))->flags_10 & 0x80000000) != 0) {
                battle_slot_wait_bits &= ~(1 << resource->slot);
            }
            task->state_19 = 0xFA;
        } else {
            payload->countdown_02--;
        }
        break;
    case 0xF9:
        battle_slot_wait_bits &= ~(1 << resource->slot);
        battle_actor_mask_clear_low();
        battle_status_window_set_step_gated(resource->slot, 1);
        resource->flags_F0 &= ~0x00800000U;
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    case 0xFA:
        if (battle_slot_activity_mode(resource->slot) != 3) {
            battle_status_window_set_step_gated(resource->slot, 1);
            task->flags_18 |= 0x40;
            battle_state.pending_command_tasks--;
        }
        return;
    }

    payload->frame_00++;
    battle_command_task_abort_check((BattleCommandIconControllTaskConfig *)HOST(payload->config_08), &task->state_19);
}

/* --- 0x80057BD0: per-frame handler of a command task that holds an actor at an attachment matrix --- */

/*
 * Departure from the decomp: the command payload (allocated 0x2C
 * retail bytes by battle_command_model_bind_start) keeps retail layout, so its owner task, attachment
 * matrix and config words (+0x04, +0x08, +0x24) are guest addresses; the matrix
 * (battle_effect_attachment_matrix_create, battle_effect_attachment_matrix_free take a host `void **`) passes through a host local. The
 * actor's battle state (the battle object's host pointer at +0x50) keeps retail
 * layout: its matrix word (+0x1FC) is a guest address, which the host view would
 * move to +0x200.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 attaches a matrix to the owner (battle_effect_attachment_matrix_create). At the first frame it saves
 * the actor's position and rotation (unless another holder has, state flag
 * 0x40000000), takes the hold and publishes the matrix in the actor's state
 * (+0x1FC); at the second frame it restores what it saved, releases the hold and
 * clears the matrix. In debug it transforms a probe point by the matrix. States
 * 0xF9/0xFA detach the matrix and kill the task.
 */

void battle_command_hold_at_attachment_task(BattleCommandHoldAtAttachmentTaskTask *task) {
    BattleCommandHoldAtAttachmentTaskPayload *payload = task->payload_24;
    BattleCommandHoldAtAttachmentTaskObject *object = battle_character_resolve_partner((BattleCommandHoldAtAttachmentTaskObject *)HOST(payload->object_04));
    BattleState *resource = object->middle_24->state;
    BattleCommandHoldAtAttachmentTaskConfig *config = (BattleCommandHoldAtAttachmentTaskConfig *)HOST(payload->config_24);
    void *handle;

    switch (task->state_19) {
    case 0:
        handle = HOST(payload->handle_08);
        ((void (*)(u32, BattleCommandHoldAtAttachmentTaskObject *, u32, void **))battle_effect_attachment_matrix_create)(config->flags_10, (BattleCommandHoldAtAttachmentTaskObject *)HOST(payload->object_04),
                    config->callback_1C, &handle);
        payload->handle_08 = GUEST(handle);
        task->state_19 = 1;
        break;
    case 1:
        if (payload->count_00 >= config->first_18) {
            if ((resource->flags_F0 & 0x40000000) == 0) {
                battle_vector_copy(&object->middle_24->ref.position, &payload->vector_0C);
                battle_vector_copy_words(object->middle_24->ref.rotation_words, payload->words_18);
                {
                    u32 flags = resource->flags_F0;
                    flags |= 0x40000000;
                    resource->flags_F0 = flags;
                }
                payload->ready_28 = 1;
            } else {
                payload->ready_28 = 0;
            }
            resource->matrix_1FC = payload->handle_08;
            task->state_19 = 2;
        } else {
            goto common;
        }
    case 2:
        if (payload->count_00 >= config->second_1A) {
            if (payload->ready_28 != 0) {
                battle_vector_copy(&payload->vector_0C, &((BattleCommandHoldAtAttachmentTaskObject *)HOST(payload->object_04))->middle_24->ref.position);
                battle_vector_copy_words(payload->words_18, ((BattleCommandHoldAtAttachmentTaskObject *)HOST(payload->object_04))->middle_24->ref.rotation_words);
                resource->flags_F0 &= ~0x40000000u;
            }
            resource->matrix_1FC = 0;
            task->state_19 = 0xFA;
        }
        if (battle_debug_root != 0 &&
            (((BattleCommandSweepingHitAreaTaskDebug *)TASK_SLOT0(battle_debug_root))->flags_3C & 0x40) != 0 &&
            payload->handle_08 != 0) {
            u32 output[3];
            u32 initial[3];

            initial[0] = battle_attachment_hold_initial[0];
            initial[1] = battle_attachment_hold_initial[1];
            initial[2] = battle_attachment_hold_initial[2];
            battle_point_transform_optional(output, initial, HOST(payload->handle_08));
        }
    default:
        break;
    case 0xF9:
    case 0xFA:
        handle = HOST(payload->handle_08);
        ((void (*)(u32, BattleCommandHoldAtAttachmentTaskObject *, u32, void **))battle_effect_attachment_matrix_free)(config->flags_10, (BattleCommandHoldAtAttachmentTaskObject *)HOST(payload->object_04),
                    config->callback_1C, &handle);
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    }

common:
    payload->count_00++;
    battle_command_task_abort_check(config, &task->state_19);
}

/* --- 0x80057DFC: per-frame handler of the "CHARA PRESS" command task --- */

/*
 * Departure from the decomp: the command payload (allocated 0x4C retail bytes by battle_command_chara_press_start)
 * keeps retail layout, so its owner task (+0x04) and params (+0x48, the resource
 * entry's payload) are guest addresses, where the decomp's view put host pointers
 * that moved every field after +0x04. The owner's battle object keeps its scale at
 * +0x34 and its state at host +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Squashes the owner (or its partner, battle_character_resolve_partner; ends when none): from the
 * params' start frame steps its scale (+0x34) toward the params' scale over their
 * duration, at the finish frame bounces its height scale along a curve
 * (oscillation_count_settle_steps, oscillation_after_steps, at most 100 samples) and then restores the original
 * scale; sets flag 0x20000000 of the state's +0xEC within the params' curve window.
 * Advances the command script each frame.
 */

void battle_command_chara_press_task(BattleCommandCharaPressTaskTask *task) {
    BattleCommandCharaPressTaskPayload *payload = task->payload_24;
    BattleState *resource;
    BattleCommandCharaPressTaskConfig *config = (BattleCommandCharaPressTaskConfig *)HOST(payload->config_48);
    BattleCommandCharaPressTaskResolved *resolved = battle_character_resolve_partner(HOST(payload->source_04));

    if (resolved == 0) {
        task->state_19 = 0xFA;
        resource = 0;
    } else {
        resource = resolved->inner_24->state;
    }

    switch (task->state_19) {
    case 0:
        payload->target_20.x = resolved->inner_24->ref.scale[0] * config->scale_24.x;
        payload->target_20.y = resolved->inner_24->ref.scale[1] * config->scale_24.y;
        payload->target_20.z = resolved->inner_24->ref.scale[2] * config->scale_24.z;
        battle_vector_copy((Vec3f *)&resolved->inner_24->ref.scale[0],
                    &payload->position_08);
        battle_vector_subtract(&payload->position_08, &payload->target_20,
                    &payload->delta_14);
        payload->delta_14.x /= config->duration_1A;
        payload->delta_14.y /= config->duration_1A;
        payload->delta_14.z /= config->duration_1A;
        payload->rate_30 = config->rate_30;
        payload->rate_34 = config->rate_34;
        payload->rate_38 = config->rate_38;
        payload->curve_scale_3C = 1.0f;
        payload->curve_value_40 = 0.0f;
        payload->curve_count_44 = oscillation_count_settle_steps(&payload->rate_30);
        if (payload->curve_count_44 > 100) {
            payload->curve_count_44 = 100;
        }
        task->state_19 = 1;
    case 1:
        if (payload->count_00 >= config->start_18 &&
            payload->count_00 < config->start_18 + config->duration_1A) {
            battle_vector_add(&payload->delta_14,
                        (Vec3f *)&resolved->inner_24->ref.scale[0]);
            break;
        }
        if (payload->count_00 < config->start_18 + config->duration_1A) {
            break;
        }
        task->state_19 = 2;
    case 2:
        if (payload->count_00 == config->finish_1C) {
            payload->curve_tick_2C = 0;
            task->state_19 = 4;
        } else {
            break;
        }
    case 4:
        if (payload->curve_tick_2C >= payload->curve_count_44) {
            task->state_19 = 5;
        } else {
            float value;
            oscillation_after_steps(&payload->rate_30, payload->curve_tick_2C, &value);
            resolved->inner_24->ref.scale[1] = payload->position_08.y + value;
        }
        payload->curve_tick_2C++;
        break;
    case 5:
        if (config->curve_start_1E < config->curve_end_20) {
            if (payload->count_00 <= config->curve_end_20) {
                break;
            }
            battle_vector_copy(&payload->position_08,
                        (Vec3f *)&resolved->inner_24->ref.scale[0]);
            task->state_19 = 0xFA;
        } else {
            battle_vector_copy(&payload->position_08,
                        (Vec3f *)&resolved->inner_24->ref.scale[0]);
            task->state_19 = 0xFA;
        }
        break;
    case 0xF9:
        battle_vector_copy(&payload->position_08,
                    (Vec3f *)&resolved->inner_24->ref.scale[0]);
        resource->flags_EC &= ~0x20000000u;
    case 0xFA:
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    if (config->curve_start_1E < config->curve_end_20) {
        if (payload->count_00 == config->curve_start_1E) {
            resource->flags_EC |= 0x20000000u;
        } else if (payload->count_00 == config->curve_end_20) {
            resource->flags_EC &= ~0x20000000u;
        }
    }
    payload->count_00++;
    battle_command_task_abort_check(config, &task->state_19);
}

/* --- 0x800581B8: per-frame handler of the "PAUSE RANGE" command task --- */

/*
 * Departure from the decomp: the command payload (allocated 0x38 retail bytes by battle_command_pause_range_start)
 * keeps retail layout, so its owner task (+0x04) and params (+0x10, the resource
 * entry's payload) are guest addresses, where the decomp's view put host pointers
 * that moved every field after +0x04. The actors' battle object states are their
 * host pointers at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Collects the members in the params' range around the owner (battle_grid_collect_rectangle) and
 * gives each a random frame from the params' base plus a random offset; at each
 * member's frame, unless its kind is 0xE, starts the params' action on it
 * (battle_character_start_action_motion) with flag 1 of +0xEC held while it starts. Ends when every member
 * has run. Advances the command script each frame.
 */

void battle_command_pause_range_task(BattleCommandPauseRangeTaskTask *task) {
    BattleCommandPauseRangeTaskData *d = task->data_24;
    BattleCommandPauseRangeTaskConfig *config;
    SkiesTask *object;
    BattleState *inner;
    s8 alive = 0;
    s8 i;
    s32 random;

    switch (task->state_19) {
    case 0:
        config = ((BattleCommandPauseRangeTaskConfig *)HOST(d->config_10));
        d->count_34 = battle_grid_collect_rectangle(HOST(d->object_04), d->ids_14, config->x_1A, config->y_1C, config->extra_20, 0);
        if (d->count_34 == 0) {
            task->state_19 = 0xFA;
            break;
        }
        task->state_19 = 1;
    case 1:
        for (i = 0; i < d->count_34; i++) {
            config = ((BattleCommandPauseRangeTaskConfig *)HOST(d->config_10));
            random = game_rand();
            random %= config->modulus_16;
            d->slots_24[i] = config->base_18 + random;
        }
        task->state_19 = 2;
    case 2:
        if (d->timer_00 >= ((BattleCommandPauseRangeTaskConfig *)HOST(d->config_10))->base_18) {
            for (i = 0; i < d->count_34; i++) {
                if (d->slots_24[i] == d->timer_00 && d->ids_14[i] >= 0) {
                    object = battle_character_find_by_id_or_first(d->ids_14[i]);
                    if (object != 0) {
                        inner = ((BattleObject *)TASK_SLOT0(object))->state;
                        if (inner->event != 0xE) {
                            inner->flags_EC |= 1;
                            if (battle_character_start_action_motion(object, ((BattleCommandPauseRangeTaskConfig *)HOST(d->config_10))->action_14, -1) == 0) {
                                inner->flags_EC &= ~1U;
                            }
                        }
                    }
                    d->ids_14[i] = -1;
                }
                if (d->ids_14[i] >= 0) {
                    alive++;
                }
            }
            if (alive == 0) {
                task->state_19 = 0xFA;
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
    battle_command_task_abort_check(((BattleCommandPauseRangeTaskConfig *)HOST(d->config_10)), &task->state_19);
}

/* --- 0x800583D4: per-frame handler of a command task that parks the other members off the field --- */

/*
 * Departure from the decomp: the command payload is a host battle
 * object shape (battle_object.h; battle_command_gattai_haichi_start allocates it): its owner word (+0x04)
 * is a guest address and the command config stays the host pointer at +0x50, where
 * the decomp's host pointer at +0x04 would move it to +0x58. The members' battle
 * objects keep their model reference in retail layout: the handle (+0x10) is a
 * guest address of a host registry node, whose resource entry table (retail +0x30)
 * is at host +0x38 (battle_resource.h). Their 0x29C battle states keep retail
 * layout: the match list (+0x298) is a guest address. battle_match_dispatch_list_nodes takes the table
 * and the list as host pointers (F1's match-call convention), so its fourth
 * parameter is a pointer here.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 records up to four members the owner may affect (battle_characters_on_opposite_sides returns 0).
 * At the first threshold frame it saves each one's position and rotation, moves it
 * to the far point lbl_80348820, holds it (state flag 0x40000000) and, for the
 * members other than the owner, plays the config's action (battle_character_start_action_motion) and its
 * match entry (battle_match_dispatch_list_nodes). At the second threshold it restores them, releases the
 * hold and returns the others to idle (battle_character_restart_looping_motion). States 0xF9/0xFA kill the
 * task.
 */

void battle_command_park_members_task(BattleCommandParkMembersTaskTask *task) {
    BattleCommandParkMembersTaskPayload *payload = task->payload_24;
    BattleState *state = ((BattleCommandParkMembersTaskOwner *)HOST(payload->owner_04))->middle_24->state;
    s16 i;
    s16 count;
    BattleCommandParkMembersTaskOwner *member;
    BattleState *member_state;
    s16 saved;

    switch (task->state_19) {
    case 0:
        count = 0;
        payload->ids_48[0] = -1;
        payload->ids_48[1] = -1;
        payload->ids_48[2] = -1;
        payload->ids_48[3] = -1;
        for (i = 0; i < 12; i++) {
            member = ((BattleCommandParkMembersTaskOwner * *)&battle_character_tasks)[i];
            if (member != 0 && count < 4) {
                member_state = member->middle_24->state;
                if (battle_characters_on_opposite_sides(member_state->slot, (BattleCommandParkMembersTaskOwner *)HOST(payload->owner_04)) == 0) {
                    payload->ids_48[count] = member_state->slot;
                    count++;
                }
            }
            if (count >= 8) {
                break;
            }
        }
        task->state_19 = 1;
        break;

    case 1:
        if (payload->count_00 < payload->resource_4C->threshold_64) {
            break;
        }
        saved = 0;
        for (i = 0; i < 4; i++) {
            if (payload->ids_48[i] >= 0) {
                BattleCommandParkMembersTaskOwner *candidate = battle_character_find_by_id_or_first(payload->ids_48[i]);
                member_state = candidate->middle_24->state;
                battle_vector_copy(&candidate->middle_24->ref.position, &payload->vectors_08[i]);
                payload->values_38[saved] = (f32)candidate->middle_24->ref.rotation[1];
                candidate->middle_24->ref.position.x = 0.0f;
                candidate->middle_24->ref.position.y = 0.0f;
                candidate->middle_24->ref.position.z = 0.0f;
                candidate->middle_24->ref.rotation[1] = 0;
                member_state->flags_F0 |= 0x40000000u;
                if (payload->ids_48[i] != state->slot) {
                    battle_character_start_action_motion(candidate, payload->resource_4C->action_54,
                                payload->resource_4C->slot_5C);
                    battle_match_dispatch_list_nodes(candidate, payload->resource_4C->action_54,
                                payload->resource_4C->slot_5C,
                                ((BattleResourceNode *)HOST(candidate->middle_24->ref.resource_node))->table_38,
                                HOST(member_state->list_298));
                }
                saved++;
            }
        }
        task->state_19 = 2;

    case 2:
        if (payload->count_00 == payload->resource_4C->threshold_66) {
            for (i = 0; i < 4; i++) {
                if (payload->ids_48[i] >= 0) {
                    member = battle_character_find_by_id_or_first(payload->ids_48[i]);
                    member_state = member->middle_24->state;

                    battle_vector_copy(&payload->vectors_08[i], &member->middle_24->ref.position);
                    member->middle_24->ref.rotation[1] = (s32)payload->values_38[i];
                    member_state->flags_F0 &= ~0x40000000u;
                    if (payload->ids_48[i] != state->slot) {
                        battle_character_restart_looping_motion(member);
                    }
                }
            }
            task->state_19 = 0xFA;
        }
        break;

    case 0xF9:
    case 0xFA:
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;

    }

    payload->count_00++;
    battle_command_task_abort_check(payload->resource_4C, &task->state_19);
}

/* --- 0x800586F4: per-frame handler of a rising, rotated sprite-particle effect task --- */

/*
 * Departure from the decomp: the payload is a host battle object
 * (battle_object.h): its texture word (+0x08, from battle_model_reference_load_by_id's model reference)
 * is a guest address, its work record is the host pointer at +0x50 and its retail
 * tail (+0x50 model id, +0x54 marker) is at host +0x58, as the view puts it. The
 * 0x58-byte work record (allocated by battle_command_particle_burst_task) keeps retail layout, so its
 * owner and config words (+0x34, +0x54) are guest addresses. The local draw
 * packet's +0x30 word is battle_draw_camera_facing_quad's 32-bit roll, not a pointer, so the packet's
 * later fields line up with battle_draw_camera_facing_quad's host view.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Phase 0 references the config's model and records its id in the payload. Phase 1
 * waits for the start frame, sets the opacity fades, places the particle between
 * two points around the config position (per the attach mode, or the fallback
 * point) and records the pivot. Phase 3 runs until the end frame: fades, grows the
 * scale, drifts the particle upward with random sideways jitter and optional
 * oscillation, rotates it about the pivot by the config rotation and draws it as a
 * billboard with the payload's texture (battle_draw_camera_facing_quad). Phases 249/250 release the
 * model, free the work record and kill the task.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

void battle_rising_rotated_particle_task(BattleRisingRotatedParticleTaskTask *task) {
    BattleRisingRotatedParticleTaskPayload *payload = task->payload;
    BattleRisingRotatedParticleTaskState *state = payload->state;
    BattleRisingRotatedParticleTaskConfig *config = (BattleRisingRotatedParticleTaskConfig *)HOST(state->config);
    float saved_y = 0.0f;
    float direction;
    int variant;
    Vec3f low, high;
    switch (task->phase) {
    case 0:
        battle_mld_add_reference(config->model);
        task->phase = 1;
        task->payload->model = config->model;
        task->payload->marker = -1;
    case 1:
        if (state->frame < state->start)
            break;
        if (config->opacity == 0 || config->opacity > 255)
            config->opacity = 255;
        state->opacity = config->opacity;
        state->fade_out = state->opacity / config->fade_out;
        if (config->fade_in != 0) {
            state->fade_in = state->opacity / config->fade_in;
            state->opacity = 0;
        }
        switch (config->flags & 15) {
        case 1:
            battle_vector_copy(&config->position, &low);
            battle_vector_copy(&config->position, &high);
            break;
        case 0:
            battle_object_local_to_world(&config->position, &low, HOST(state->owner));
            battle_vector_copy(&low, &high);
            break;
        case 4:
            battle_actor_transform_point_by_record(&config->position, &low, HOST(state->owner));
            battle_vector_copy(&low, &high);
            break;
        case 5:
            battle_character_transform_point(&config->position, &low, HOST(state->owner));
            battle_vector_copy(&low, &high);
            break;
        default:
            battle_vector_copy(&state->fallback, &low);
            battle_vector_copy(&low, &high);
            break;
        }
        battle_vector_copy(&low, &state->pivot);
        state->pivot.y += state->height;
        low.z -= state->radius;
        high.z += state->radius;
        low.y += state->height;
        high.y += state->height;
        battle_camera_offset_from_two_points(&payload->position, &low, &high, state->interpolation,
                    state->angle);
        state->angle = 360.0f * (3.0517578e-5f * game_rand());
        state->velocity = config->speed_y;
        task->phase = 3;
        break;
    case 3:
        if (state->end >= 0 && state->frame >= state->end) {
            task->phase = 250;
            break;
        }
        if (state->end >= 0 && state->frame >= state->end) {
            task->phase = 250;
        } else {
            if (state->frame >= state->end - config->fade_out) {
                if (state->opacity >= state->fade_out)
                    state->opacity -= state->fade_out;
                else {
                    state->opacity = 0;
                    task->phase = 250;
                }
            }
            if (state->frame < state->start + config->fade_in) {
                if (state->opacity + state->fade_in < config->opacity)
                    state->opacity += state->fade_in;
                else
                    state->opacity = config->opacity;
            }
            state->scale += state->delta;
            if (state->scale >= state->limit)
                state->scale = state->limit;
            direction = 1.0f;
            if (3.0517578e-5f * game_rand() >= 0.5f)
                direction *= -1.0f;
            payload->position.x +=
                direction * (config->jitter_x * (3.0517578e-5f * game_rand()));
            payload->position.y += state->velocity;
            if (3.0517578e-5f * game_rand() >= 0.5f)
                direction *= -1.0f;
            payload->position.z +=
                direction * (config->jitter_z * (3.0517578e-5f * game_rand()));
            state->velocity += config->acceleration;
            if (config->oscillation != 0.0f) {
                saved_y = payload->position.y;
                payload->position.y += config->oscillation *
                                       angle_sine_16bit((int)(182.04445f * state->angle));
                state->angle += config->angle_step;
                if (state->angle > 360.0f)
                    state->angle = 0.0f;
            }
            {
                RenderState render;
                EffectPacket packet;
                Vec3f point;
                draw_context_init_default(&render);
                if (config->flags & 0x20000000) {
                    render.values[7] = 8; render.values[8] = 10;
                }
                variant = battle_effect_flags_to_render_mode(config->flags);
                if (draw_context_push(&render)) {
                    memset(&packet, 0, sizeof(packet));
                    packet.state_38 = 0;
                    packet.lower = state->scale;
                    packet.upper = state->scale;
                    packet.owner = HOST(*(GuestPtr *)((u8 *)payload + 8));
                    packet.count = state->transform;
                    if ((u32)packet.count >= *(u32 *)((u8 *)packet.owner + 4)) packet.count = 0;
                    battle_vector_copy(&payload->position, &point);
                    point_rotate_about_pivot_by_angles(&point, &state->pivot, &config->rotation, &packet.position, HOST(state->owner));
                    battle_camera_copy_eye(&packet.direction);
                    packet.colors[0].red = 255;
                    packet.colors[0].green = 255;
                    packet.colors[0].blue = 255;
                    packet.colors[0].alpha = 255;
                    packet.colors[0].red = state->opacity;
                    packet.colors[1].red = 255;
                    packet.colors[1].green = 255;
                    packet.colors[1].blue = 255;
                    packet.colors[1].alpha = 255;
                    packet.colors[1].red = state->opacity;
                    packet.colors[2].red = 255;
                    packet.colors[2].green = 255;
                    packet.colors[2].blue = 255;
                    packet.colors[2].alpha = 255;
                    packet.colors[2].red = state->opacity;
                    packet.colors[3].red = 255;
                    packet.colors[3].green = 255;
                    packet.colors[3].blue = 255;
                    packet.colors[3].alpha = 255;
                    packet.colors[3].red = state->opacity;
                    state->transform = battle_effect_keyframe_value(state->counter, (u8 *)config + 0x42, config->transform_start, config->transform_end);
                    battle_draw_camera_facing_quad(&packet, state->render, 0, variant);
                    ((int (*)(void *))draw_context_pop)(0);
                }
            }
            if (config->oscillation != 0.0f)
                payload->position.y = saved_y;
        }
        state->counter++;
        break;
    case 249:
    case 250:
        battle_mld_file_id_release(config->model);
        arena_free_list0_clone(state);
        task->flags |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    }
    state->frame++;
    battle_command_task_abort_check(config, &task->phase);
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x80058E20: per-frame handler of a particle-burst command task: spawns battle_rising_rotated_particle_task particles --- */

/*
 * Departure from the decomp: the task view's flags and state are
 * at +0x18/+0x19 as on the host header (task.h), where the decomp's 8-byte callback
 * and 0x14-byte pad would put them at +0x1C. The payload is a host battle object
 * (battle_object.h): its 0x14-byte work record (allocated by battle_command_upsmoke_dx_start) is the
 * host pointer at +0x50 and its retail tail (+0x50 model id, +0x54 marker) is at
 * host +0x58. The work record keeps retail layout, so its delay table, owner task,
 * attachment matrix and config words (+0x04..+0x10) are guest addresses; the table
 * (arena_allocate_filled) and the matrix (battle_effect_attachment_matrix_create, battle_effect_attachment_matrix_free take a host `void **`)
 * pass through host locals. Each particle's payload is a host battle object too,
 * allocated at sizeof(BattleObject) instead of retail 0x58, with its 0x58-byte work
 * record in retail layout (owner +0x34 and config +0x54 guest addresses, as
 * battle_rising_rotated_particle_task reads them).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * State 0 references the config's model, attaches a matrix to the owner
 * (battle_effect_attachment_matrix_create) and gives each of the config's bursts a random start frame. State
 * 1, at each burst's frame, finds the spawn point (through the matrix, or the
 * origin), picks random sizes, phase and variant, and starts the config's count of
 * battle_rising_rotated_particle_task particle tasks staggered by its step, each with a copy of the model
 * reference and its own work record. When every burst has fired (or at 249/250) it
 * releases the model, detaches the matrix, frees the table and the work record and
 * kills the task.
 */

void battle_command_particle_burst_task(BattleCommandParticleBurstTaskTask *task) {
    BattleCommandParticleBurstTaskObject *object = task->payload_24;
    BattleCommandParticleBurstTaskResource *resource = object->resource_4C;
    BattleCommandParticleBurstTaskTable *table = (BattleCommandParticleBurstTaskTable *)HOST(resource->table_10);
    s16 *slots = (s16 *)HOST(resource->slots_04);
    void *buffer;
    s16 outer, inner;
    switch (task->state_19) {
    case 0: {
        battle_mld_add_reference(table->model_08);
        buffer = HOST(resource->handle_0C);
        battle_effect_attachment_matrix_create(table->field_10, HOST(resource->owner_08),
                    table->field_184, &buffer);
        resource->handle_0C = GUEST(buffer);
        arena_allocate_filled(&buffer, table->limit_146 * 2, 0);
        resource->slots_04 = GUEST(buffer);
        slots = (s16 *)buffer;
        for (outer = 0; outer < table->limit_146; outer++) {
            if (table->span_16 == 0)
                slots[outer] = table->start_14;
            else
                slots[outer] = table->start_14 +
                                            game_rand() % table->span_16;
            if (slots[outer] == 0)
                slots[outer] = 1;
        }
        resource->remaining_02 = table->limit_146;
        task->state_19 = 1;
        ((BattleCommandParticleBurstTaskObject *)task->payload_24)->model_50 = table->model_08;
        ((BattleCommandParticleBurstTaskObject *)task->payload_24)->marker_54 = -1;
        break;
    }
    case 1: {
        for (outer = 0; outer < table->limit_146; outer++) {
            if (resource->count_00 == slots[outer]) {
                Vec3f position, spawn;
                f32 random_x, random_y, random_z, random_w, angle;
                u8 index;
                slots[outer] = -1;
                resource->remaining_02--;
                position.x = 0.0f;
                position.y = 0.0f;
                position.z = 0.0f;
                if (resource->handle_0C != 0)
                    battle_point_transform_optional(&position, &spawn, HOST(resource->handle_0C));
                else
                    battle_vector_copy(&position, &spawn);
                {
                    f32 random = 3.0517578e-5f * (f32)game_rand();
                    random_x = table->scale_x_150 * random;
                }
                {
                    f32 random = 3.0517578e-5f * (f32)game_rand();
                    random_y = table->scale_y_154 * random;
                }
                random_z = 3.0517578e-5f * (f32)game_rand();
                random_w = 3.0517578e-5f * (f32)game_rand();
                angle = 3.0517578e-5f * (f32)game_rand();
                if (random_w < 0.8f)
                    random_w = 0.8f;
                if (table->variant_40 == 8)
                    index = game_rand() % 4;
                else
                    index = table->variant_40;
                angle = 360.0f * angle;
                for (inner = 0; inner < table->stride_1E; inner++) {
                    BattleCommandParticleBurstTaskNode *node = battle_task_node_create_counted(battle_rising_rotated_particle_task);
                    BattleCommandParticleBurstTaskPayload *payload;
                    BattleCommandParticleBurstTaskChild *child;
                    arena_allocate_filled(&node->payload_24, sizeof(BattleObject), 0);
                    payload = node->payload_24;
                    payload->copy = object->copy;
                    arena_allocate_filled(&payload->child_4C, 0x58, 0);
                    child = payload->child_4C;
                    child->table_54 = resource->table_10;
                    child->owner_34 = resource->owner_08;
                    battle_vector_copy(&spawn, &child->fallback_24);
                    child->start_00 = table->step_20 * inner;
                    child->end_02 = table->offset_18 +
                                    table->step_20 * inner - resource->count_00;
                    child->x_08 = table->base_x_148 + random_x;
                    child->y_0C = table->base_y_14C + random_y;
                    child->interpolation_20 =
                        table->lower_158 - table->upper_15C;
                    if (child->interpolation_20 < 0.0f)
                        child->interpolation_20 *= -1.0f;
                    child->interpolation_20 *= random_z;
                    if (table->lower_158 < table->upper_15C)
                        child->interpolation_20 += table->lower_158;
                    else
                        child->interpolation_20 += table->upper_15C;
                    child->angle_3C = angle;
                    child->variant_10 = index;
                    child->scale_14 = table->value_34 * random_w;
                    child->limit_18 = table->value_38 * random_w;
                    child->delta_1C = table->value_3C * random_w;
                }
            }
        }
        if (resource->remaining_02 <= 0)
            task->state_19 = 250;
        break;
    }
    case 249:
    case 250:
        battle_mld_file_id_release(table->model_08);
        buffer = HOST(resource->handle_0C);
        battle_effect_attachment_matrix_free(table->field_10, HOST(resource->owner_08),
                    table->field_184, &buffer);
        if (resource->slots_04 != 0)
            arena_free_list0_clone(slots);
        arena_free_list0_clone(resource);
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }
    resource->count_00++;
    battle_command_task_abort_check(table, &task->state_19);
}

/* --- 0x800593AC: start the read-ahead of the acting character's model --- */

/*
 * Departure from the decomp: the 0x18-byte payload is private to this unit and its callback
 * battle_character_read_files_ahead, whose host view keeps the read operation at host +0x18 and is 0x20
 * bytes; the payload is allocated at that size (the view gains the operation member).
 * The battle object's first 0x4C bytes keep the retail model reference (decision 0010),
 * so its word at +0x10 is a guest address (guest.h), converted before it is followed;
 * its state pointer is at host +0x50, where the decomp's view puts it. The tasks' slot
 * 0 is host +0x28 (task.h). The model node is the host BattleResourceNode
 * (battle_resource.h): its name (retail +0x0C) is at host +0x10 and its resource table
 * (retail +0x30) at host +0x38.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * When the state's record matches a 0x49 command (battle_match_table_find), names the model of the
 * character in the record's slot (battle_character_model_name_format); if that model is not loaded
 * (battle_resource_node_name_exists), starts a battle_character_read_files_ahead task with the name and slot, sets the loader claim
 * (battle flag bit 31) and returns 1; otherwise returns 0.
 */

int battle_character_start_read_ahead(BattleCharacterStartReadAheadObject *object) {
    BattleCharacterStartReadAheadRecord *record = object->state_24->record_4C;
    s8 variant;
    BattleCharacterStartReadAheadRecord *match;
    char name[0x18];

    if (battle_match_table_find(((BattleCharacterStartReadAheadData *)HOST(object->state_24->data_10))->records_30,
                    record->first_6, record->second_8,
                    0x49, 3, 2, &match) != 0) {
        variant = battle_slots[(s8)record->index_0].target;
        if (battle_piece_tasks[variant] != 0) {
            BattleCharacterStartReadAheadGlobalState *global_state = ((BattleCharacterStartReadAheadGlobalState *)TASK_SLOT0(battle_piece_tasks[variant]));
            battle_character_model_name_format(name, global_state->value_2,
                        global_state->mode_0);
        }

        if (battle_resource_node_name_exists(name) != 0) {
            return 0;
        }

        {
            BattleCharacterStartReadAheadNode *node = task_set_task(task_layer4, battle_character_read_files_ahead);
            arena_allocate_filled(&node->payload_24, sizeof(BattleCharacterStartReadAheadPayload), 0);
            fn_8025F120(node->payload_24->name, name);
            node->payload_24->variant_10 = variant;
            battle_state.flags |= 0x80000000;
        }
        return 1;
    }

    return 0;
}

/* --- 0x800594CC: read the character's files ahead --- */

/*
 * Departure from the decomp: the battle
 * globals battle_state keep their retail layout (src/game/include/battle_globals.h), so the four
 * read-ahead files at +0xF8..+0x104 are guest addresses (guest.h); declared as pointers
 * they moved to host +0xF8..+0x110. The payload's host view (operation at host +0x18,
 * 0x20 bytes) is what its creator battle_character_start_read_ahead allocates. The tasks' slot 0 is host +0x28
 * (task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * The read-ahead .std record table (+0xFC) and resource table (+0x100) arrive
 * big-endian and are converted to host order as soon as they are read (battle_files.h);
 * the model file (+0xF8) and the archive (+0x104) are converted by their consumers.
 *
 * State 0 starts reading the model file when the slot's piece exists; states 1..3 store
 * each file and start the next (.std, resource table, then the archive named after the
 * slot's key, skipped when absent); state 4 consumes the archive at once (battle_archive_load_all_models,
 * then freed). States 5/6 clear the loader claim (battle flag bit 31) and end the
 * task.
 */

/* Converts a read-ahead .std file to host order in place (a converted one is left alone). */
static void convert_std(GuestPtr file)
{
    skies_battle_std_to_host(HOST(file), battle_block_length(HOST(file)));
}

void battle_character_read_files_ahead(BattleCharacterReadFilesAheadTask *task) {
    BattleCharacterReadFilesAheadPayload *payload = task->payload_24;
    const char *format = battle_chara_file_format;
    char scratch[0x10];
    char name[0x40];
    char path[0x40];

    switch (task->state_19) {
    case 0:
        if (((SkiesTask * *)&battle_piece_tasks)[payload->index_10] != 0) {
            battle_resource_directory_prefix(scratch, payload);
            fn_8025CB24(name, battle_character_read_files_ahead_format, scratch, payload);
            payload->operation_14 = file_request_queue_read(name);
            task->state_19 = 1;
        } else {
            task->state_19 = 6;
        }
        break;
    case 1:
        if (file_request_is_complete(payload->operation_14) == 1) {
            battle_state.read_ahead_model = GUEST(file_request_take_result(payload->operation_14));
            fn_8025F120(path, (char *)payload);
            battle_string_strip_extension(path);
            fn_8025CB24(name, format + 0x18, path);
            payload->operation_14 = file_request_queue_read(name);
            task->state_19 = 2;
        }
        break;
    case 2:
        if (file_request_is_complete(payload->operation_14) == 1) {
            battle_state.read_ahead_std = GUEST(file_request_take_result(payload->operation_14));
            convert_std(battle_state.read_ahead_std);
            fn_8025F120(path, (char *)payload);
            battle_string_strip_extension(path);
            fn_8025CB24(name, format + 0x28, path);
            payload->operation_14 = file_request_queue_read(name);
            task->state_19 = 3;
        }
        break;
    case 3:
        if (file_request_is_complete(payload->operation_14) == 1) {
            SkiesTask *object;

            battle_state.read_ahead_resources = GUEST(file_request_take_result(payload->operation_14));
            convert_std(battle_state.read_ahead_resources);
            object = ((SkiesTask * *)&battle_piece_tasks)[payload->index_10];
            if (object != 0) {
                fn_8025CB24(path, format + 0x38,
                            battle_action_id_range_group(((BattleCharacterReadFilesAheadTableState *)TASK_SLOT0(object))->value_02));
                fn_8025CB24(name, format + 0x48, path);
                if (file_exists_on_disc(name) == 0) {
                    task->state_19 = 5;
                    break;
                }
                payload->operation_14 = file_request_queue_read(name);
                task->state_19 = 4;
            } else {
                task->state_19 = 6;
            }
        }
        break;
    case 4:
        if (file_request_is_complete(payload->operation_14) == 1) {
            battle_state.read_ahead_archive = GUEST(file_request_take_result(payload->operation_14));
            battle_archive_load_all_models(HOST(battle_state.read_ahead_archive));
            arena_free_list0_clone(HOST(battle_state.read_ahead_archive));
            task->state_19 = 5;
        }
        break;
    case 5:
    case 6:
        battle_state.flags &= ~0x80000000u;
        task->flags_18 |= 0x40;
        return;
    default:
        break;
    }
}

/* --- 0x80059788: "CALL CHARA" task: load and summon a character --- */

/*
 * Departure from the decomp: the battle globals battle_state keep their retail layout
 * (src/game/include/battle_globals.h), so the character task at +0x08, the entry table at
 * +0x10, the read-ahead files at +0xF8..+0x104 and the match tree at +0x184 are guest
 * addresses (guest.h); declared as pointers they moved every later field, the pending
 * count at +0x1C4 included. The battle state (host +0x50 of the battle object, decision
 * 0010) keeps retail layout, so its resource at +0x1DC is a guest address too, tested
 * against 0 here. The 0x24-byte payload is private to this unit and its creator
 * battle_command_call_chara_start, which allocates this host view at its size; the tasks' slot 0 is where
 * the decomp's views put it (task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * The read-ahead .std record table (+0xFC) and resource table (+0x100) arrive
 * big-endian and are converted to host order as soon as they are read (battle_files.h);
 * the model file (+0xF8) and the archive (+0x104) are converted by their consumers.
 *
 * State 0 names the character's model (from its slot, or from the wait record) and goes
 * to 3 when the model is loaded or a summon owner exists, else 12. States 3/11 attach the
 * model to the summon owner's next slot or publish the character at +0x08 and load its
 * .std records (battle_character_attach_records). States 6..10 read the model, .std, resource and archive
 * files ahead into +0xF8..+0x104 (the archive is consumed at once). State 1 runs the
 * summon match (0x1E, 0x28) on the common.std table; state 5 waits for battle_resources_pending_total;
 * 0xFA ends the task and drops the pending count.
 */

/* Converts a read-ahead .std file to host order in place (a converted one is left alone). */

void battle_command_call_chara_task(BattleCharacterReadFilesAheadTask *task) {
    BattleCommandCallCharaTaskPayload *payload = task->payload_24;
    const char *format = battle_chara_file_format;
    char scratch[0x10];
    char name[0x40];
    char path[0x40];

    switch (task->state_19) {
    case 0: {
        PlayerData *player = ((PlayerOwner2 *)TASK_SLOT0(payload->owner_04))->data_4C;
        payload->player_01 = player->index_00;
        if (player->resource_1DC != 0) {
            SkiesTask *object;
            battle_slot_wait_bits |= 1 << player->index_00;
            payload->slot_00 = battle_slots[player->index_00].target;
            object = ((SkiesTask * *)&battle_piece_tasks)[payload->slot_00];
            if (object != 0) {
                battle_character_model_name_format(payload->name_0A, ((ObjectState *)TASK_SLOT0(object))->value_02,
                            ((ObjectState *)TASK_SLOT0(object))->value_00);
            }
        } else {
            battle_character_model_name_format(payload->name_0A, payload->wait_20->value_18,
                        payload->wait_20->value_16);
        }
        if (battle_resource_node_name_exists(payload->name_0A) != 0 || (*(BattleCharacterReadFilesAheadTask * *)&battle_debug_root) != 0) {
            task->state_19 = 3;
        } else {
            task->state_19 = 12;
        }
        break;
    }
    case 3:
        if (payload->progress_08 >= payload->wait_20->ready_14) {
            if ((*(BattleCharacterReadFilesAheadTask * *)&battle_debug_root) != 0) {
                ObjectState *state = ((ObjectState *)TASK_SLOT0((SkiesTask *)(*(BattleCharacterReadFilesAheadTask * *)&battle_debug_root)));
                if (state->slot_22 < 8) {
                    battle_character_load_records(format + 0x54, payload->name_0A);
                    state->slot_22 = battle_table_first_null_slot();
                    payload->slot_00 = state->slot_22 - 1;
                    task->state_19 = 1;
                } else {
                    task->state_19 = 0xFA;
                }
            } else {
                SkiesTask *object = ((SkiesTask * *)&battle_piece_tasks)[payload->slot_00];
                if (object != 0) {
                    if (battle_character_model_name_format(payload->name_0A,
                                    ((ObjectState *)TASK_SLOT0(object))->value_02,
                                    ((ObjectState *)TASK_SLOT0(object))->value_00) != 0) {
                        battle_state.current_character_task = GUEST(object);
                        battle_character_attach_records(format + 0x54, payload->name_0A);
                    }
                    task->state_19 = 4;
                } else {
                    task->state_19 = 0xFA;
                }
            }
        }
        break;
    case 6:
        if (payload->progress_08 >= payload->wait_20->ready_14) {
            if (((SkiesTask * *)&battle_piece_tasks)[payload->slot_00] != 0) {
                battle_resource_directory_prefix(scratch, payload->name_0A);
                fn_8025CB24(name, battle_character_read_files_ahead_format, scratch, payload->name_0A);
                payload->operation_1C = file_request_queue_read(name);
                task->state_19 = 7;
            } else {
                task->state_19 = 0xFA;
            }
        }
        break;
    case 7:
        if (file_request_is_complete(payload->operation_1C) == 1) {
            battle_state.read_ahead_model = GUEST(file_request_take_result(payload->operation_1C));
            fn_8025F120(path, payload->name_0A);
            battle_string_strip_extension(path);
            fn_8025CB24(name, format + 0x18, path);
            payload->operation_1C = file_request_queue_read(name);
            task->state_19 = 8;
        }
        break;
    case 8:
        if (file_request_is_complete(payload->operation_1C) == 1) {
            battle_state.read_ahead_std = GUEST(file_request_take_result(payload->operation_1C));
            convert_std(battle_state.read_ahead_std);
            fn_8025F120(path, payload->name_0A);
            battle_string_strip_extension(path);
            fn_8025CB24(name, format + 0x28, path);
            payload->operation_1C = file_request_queue_read(name);
            task->state_19 = 9;
        }
        break;
    case 9:
        if (file_request_is_complete(payload->operation_1C) == 1) {
            SkiesTask *object;
            battle_state.read_ahead_resources = GUEST(file_request_take_result(payload->operation_1C));
            convert_std(battle_state.read_ahead_resources);
            object = ((SkiesTask * *)&battle_piece_tasks)[payload->slot_00];
            if (object != 0) {
                fn_8025CB24(path, format + 0x38,
                            battle_action_id_range_group(((ObjectState *)TASK_SLOT0(object))->value_02));
                fn_8025CB24(name, format + 0x48, path);
                if (file_exists_on_disc(name) == 0) {
                    task->state_19 = 11;
                    break;
                }
                payload->operation_1C = file_request_queue_read(name);
                task->state_19 = 10;
            } else {
                task->state_19 = 0xFA;
            }
        }
        break;
    case 10:
        if (file_request_is_complete(payload->operation_1C) == 1) {
            battle_state.read_ahead_archive = GUEST(file_request_take_result(payload->operation_1C));
            battle_archive_load_all_models(HOST(battle_state.read_ahead_archive));
            arena_free_list0_clone(HOST(battle_state.read_ahead_archive));
            task->state_19 = 11;
        }
        break;
    case 11: {
        SkiesTask *object = ((SkiesTask * *)&battle_piece_tasks)[payload->slot_00];
        if (object != 0) {
            if (((SkiesTask * *)&battle_piece_tasks)[payload->slot_00] != 0) {
                battle_state.current_character_task = GUEST(object);
                battle_character_attach_records(format + 0x54, payload->name_0A);
            }
            task->state_19 = 4;
        } else {
            task->state_19 = 0xFA;
        }
        break;
    }
    case 12:
        if (payload->progress_08 >= payload->wait_20->ready_14) {
            task->state_19 = 11;
        }
        break;
    case 4:
        task->state_19 = 1;
        break;
    case 1: {
        SkiesTask *object = battle_character_find_by_id(payload->slot_00);
        if (object != 0) {
            battle_match_dispatch_list_nodes(object, 0x1E, 0x28, HOST(battle_state.common_entries),
                        HOST(battle_state.common_match_tree));
        }
        if ((*(BattleCharacterReadFilesAheadTask * *)&battle_debug_root) != 0) {
            task->state_19 = 0xFA;
        } else {
            task->state_19 = 5;
        }
        break;
    }
    case 5:
        if (battle_resources_pending_total(1) == 0) {
            battle_slot_wait_bits &= ~(1 << payload->player_01);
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
    payload->progress_08++;
}

/* --- 0x80059D6C: per-frame handler of a model or billboard effect attached to a battle actor --- */

/*
 * Departure from the decomp: the payload is a host battle object
 * (battle_object.h): its model, resource, animation and handle words (+0x00, +0x08,
 * +0x0C, +0x10) are guest addresses in the retail model reference, its 0x6C-byte
 * work record (allocated by battle_command_putmodel_sp_start) is the host pointer at +0x50 and its
 * retail tail is at host +0x58. The handle is a host registry node
 * (BattleResourceNode): its model file is at host +0x08 and its flags (retail
 * +0x3C) at host +0x50. The work record keeps retail layout, so its owner,
 * attachment matrix, node and config words (+0x04, +0x08, +0x28, +0x68) are guest
 * addresses, and the animation record embedded at +0x2C starts with battle_model_record_read_chunk_value's
 * 32-bit guest address; battle_effect_attachment_matrix_create, battle_effect_attachment_matrix_free and battle_object_operation_return_one write host
 * pointers, so they go through a host local. The owner's battle object and state
 * keep their retail layouts (the handle and the state's +0x10 word are guest
 * addresses).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Ends (state 4, fading out) when the owner's model is gone. State 1 waits for the
 * start frame, attaches a matrix to the owner (battle_effect_attachment_matrix_create), sets the rotation,
 * fade, scale counts and animation (battle_model_record_read_chunk_value) from the config, and finds the
 * model's first node for the colour pair. States 3 and 4 gate the drawing on the
 * owner's action, step the animation (battle_key_animation_step_one_stream) or follow the owner per the
 * attach mode, move, rotate and scale the effect by the config's deltas, pick its
 * transform frame and draw it as a billboard (battle_effect_draw_quad) or a model
 * (battle_model_reference_draw_attached); state 4 ends when faded. State 5 restores the node flag, detaches
 * the matrix, frees the work record and kills the task.
 */

void battle_attached_effect_task(BattleAttachedEffectTaskTask *task) {
    BattleAttachedEffectTaskPayload *payload = task->payload_24;
    BattleAttachedEffectTaskState *state;
    OuterState *outer;
    BattleAttachedEffectTaskConfig *config;
    void *pointer;
    int gate = 1;
    float render_progress;

    state = payload->state_4C;
    config = (BattleAttachedEffectTaskConfig *)HOST(state->config_68);
    outer = ((Owner *)HOST(state->owner_04))->payload_24->state_4C;

    if ((outer->flags_EC & 0x100) != 0 &&
        battle_name_classify_six_pairs(((BattleResourceNode *)HOST(((Owner *)HOST(state->owner_04))->payload_24->condition_10))->name_10) < 0 &&
        task->state_19 != 5) {
        task->state_19 = 4;
    }

    switch (task->state_19) {
    case 0:
        task->state_19 = 1;
        /* fall through */
    case 1: {
        if (state->frame_00 < config->start_014) {
            break;
        }

        pointer = HOST(state->value_08);
        battle_effect_attachment_matrix_create(config->flags_010, HOST(state->owner_04),
                    config->parameter_01E, &pointer);
        state->value_08 = GUEST(pointer);
        {
            float factor = 182.04445f;
            payload->words_28[0] = (int)(factor * config->initial_02C.x);
            payload->words_28[1] = (int)(factor * config->initial_02C.y);
            payload->words_28[2] = (int)(factor * config->initial_02C.z);
        }
        if (state->frame_00 >= config->active_018) {
            if (config->fade_in_01A != 0) {
                state->progress_0C = -1.0f +
                    1.0f / (float)config->fade_in_01A;
            } else {
                state->progress_0C = -1.0f;
            }
        } else {
            state->progress_0C = -1.0f;
        }
        battle_vector_copy(&config->initial_vector_164, &payload->vector_34);
        state->vector_count_18 = config->vector_count_162;
        state->second_count_1A = config->second_count_17E;
        battle_model_record_read_chunk_value(((BattleResourceNode *)HOST(payload->nested_10))->model_08,
                    &payload->auxiliary_0C, 0, payload->value_16);
        *(GuestPtr *)&state->auxiliary_snapshot_2C[0] = payload->auxiliary_0C;
        state->phase_step_40 = config->phase_step_184;
        if (config->pair_180[0] != 0 || config->pair_180[1] != 0) {
            pointer = HOST(state->handle_28);
            battle_object_operation_return_one(HOST(payload->object_00), &pointer);
            state->handle_28 = GUEST(pointer);
            chunk_edit_set_texture_flags_file(HOST(payload->object_00), 0);
        }
        battle_vector_copy(&config->base_020, &state->current_1C);
        if (config->active_end_18E >= config->active_reset_190) {
            config->active_reset_190 = config->end_016;
        }
        task->state_19 = 3;
        break;
    }

    case 3:
    case 4: {
        if (state->progress_0C > outer->terminal_164) {
            render_progress = outer->terminal_164;
        } else {
            render_progress = state->progress_0C;
        }
        if (task->state_19 == 4 && render_progress <= -0.8f) {
            task->state_19 = 5;
            return;
        }

        switch (outer->code_06) {
        case 0x1E:
            switch (outer->code_08) {
            case 2:
                if ((outer->flags_F0 & 0x10000000) != 0) {
                    if (state->gate_count_02 > 0) {
                        gate = 0;
                    } else {
                        state->gate_count_02++;
                    }
                }
                break;
            case 3:
            case 4:
                state->gate_count_02 = 0;
                gate = 0;
                break;
            default:
                break;
            }
            break;
        default:
            break;
        }

        battle_vector_copy(&state->current_1C, &state->working_54);
        if ((config->flags_010 & 0x04000000) != 0 || payload->object_00 == 0) {
            if (payload->auxiliary_0C != 0) {
                if (battle_key_animation_step_one_stream(&state->auxiliary_snapshot_2C) == 1 &&
                    (config->flags_010 & 0x08000000) == 0) {
                    state->reset_value_44 = 0.0f;
                    state->reset_38 = 0;
                }
                battle_vector_copy(&state->previous_48, &state->current_1C);
                battle_vector_add(&state->working_54, &state->current_1C);
            }
        }

        if (state->frame_00 >= config->active_018 &&
            state->progress_0C < 0.0f && state->frame_00 < config->end_016) {
            state->progress_0C += 1.0f / (float)config->fade_in_01A;
            if (state->progress_0C > 0.0f) state->progress_0C = 0.0f;
        }

        switch (config->flags_010 & 0xF) {
            case 3:
                battle_character_aim_at_last_node(&config->base_020,
                            &payload->vector_1C, HOST(state->owner_04));
                break;
            case 0:
                battle_object_local_to_world(&config->base_020,
                            &payload->vector_1C, HOST(state->owner_04));
                state->value_08 = 0;
                break;
            case 1:
            default:
                battle_vector_copy(&state->current_1C, &payload->vector_1C);
                break;
        }
        battle_vector_copy(&state->working_54, &state->current_1C);

        if ((config->flags_010 & 0xF) != 3 &&
            state->frame_00 >= config->active_end_18E &&
            state->frame_00 < config->active_reset_190) {
            state->current_1C.x += config->velocity_13C.x;
            state->current_1C.y += config->velocity_13C.y;
            state->current_1C.z += config->velocity_13C.z;
        }
        if (config->word_start_188 == config->word_end_18A ||
            (config->word_end_18A > state->frame_00 &&
             config->word_start_188 <= state->frame_00)) {
            float factor = 182.04445f;
            payload->words_28[0] += (int)(factor * config->word_delta_148.x);
            payload->words_28[1] += (int)(factor * config->word_delta_148.y);
            payload->words_28[2] += (int)(factor * config->word_delta_148.z);
        }
        if (state->vector_count_18 > 0 &&
            state->frame_00 >= config->vector_start_160) {
            payload->vector_34.x += config->vector_delta_154.x;
            payload->vector_34.y += config->vector_delta_154.y;
            payload->vector_34.z += config->vector_delta_154.z;
            state->vector_count_18--;
        }
        if (state->second_count_1A > 0 &&
            state->frame_00 >= config->second_start_17C) {
            payload->vector_34.x += config->second_delta_170.x;
            payload->vector_34.y += config->second_delta_170.y;
            payload->vector_34.z += config->second_delta_170.z;
            state->second_count_1A--;
        }
        if (payload->vector_34.x < 0.0f) payload->vector_34.x = 0.0f;
        if (payload->vector_34.y < 0.0f) payload->vector_34.y = 0.0f;
        if (payload->vector_34.z < 0.0f) payload->vector_34.z = 0.0f;

        state->computed_10 = battle_effect_keyframe_value(state->frame_00, config->transform_038,
                                         config->transform_start_138,
                                         config->transform_end_13A);
        if (payload->auxiliary_0C != 0 &&
            (((BattleResourceNode *)HOST(payload->nested_10))->flags_50 & 0x40000000) == 0) {
            state->phase_14 += config->phase_step_184;
            if (state->phase_14 >=
                (float)((Auxiliary *)HOST(payload->auxiliary_0C))->count_04 - 1.0f) {
                if ((config->flags_010 & 0x08000000) != 0) {
                    state->phase_14 =
                        (float)((Auxiliary *)HOST(payload->auxiliary_0C))->count_04 - 1.0f;
                } else {
                    state->phase_14 = 0.0f;
                }
            }
        }

        if (config->pair_180[0] != 0 || config->pair_180[1] != 0) {
            s16 values[2];
            if (state->latch_64 != 0 ||
                (((BattleResourceNode *)HOST(payload->nested_10))->flags_50 & 0x80000000) == 0) {
                if (state->latch_64 == 0 &&
                    (config->flags_010 & 0x20) != 0) {
                    state->latch_64 = 1;
                    ((BattleResourceNode *)HOST(payload->nested_10))->flags_50 |= 0x80000000;
                }
                values[0] = config->pair_180[0];
                values[1] = config->pair_180[1];
                chunk_edit_first_drawable_chunk(HOST(state->handle_28), values, 0);
            }
        }

        if ((config->flags_010 & 0x04000000) != 0 || payload->object_00 == 0) {
            int variant = 0;
            int mode;
            if ((config->flags_010 & 0x20000000) != 0) {
                variant = 1;
            }
            if (state->computed_10 < 0) state->computed_10 = 0;
            if (gate != 0) {
                mode = battle_effect_flags_to_render_mode(config->flags_010);
                battle_effect_draw_quad(variant, payload, state->computed_10,
                            render_progress, HOST(state->value_08),
                            config->render_value_18C,
                            mode);
            }
        } else {
            Context context;
            u8 saved_output;
            GuestPtr result;

            draw_context_init_default(&context);
            saved_output = payload->output_44;
            battle_effect_render_context_init(&context, render_progress, config->flags_010,
                        &payload->output_44);
            if (draw_context_push(&context) != 0) {
                int render_flag;
                battle_object_bind_texture_list(HOST(payload->value_08));
                result = 0;
                battle_model_record_read_chunk_value(((BattleResourceNode *)HOST(payload->nested_10))->model_08,
                            &result, 1, payload->value_16);
                render_flag = 0;
                if ((config->flags_010 & 0x2000) != 0) {
                    render_flag = 1;
                }
                if (gate != 0) {
                    ((void (*)(BattleAttachedEffectTaskPayload *, int, void *, void *, void *, int, float))battle_model_reference_draw_attached)(payload, state->computed_10, HOST(state->value_08),
                                HOST(payload->auxiliary_0C), HOST(result), render_flag,
                                state->phase_14);
                }
                draw_context_pop(0);
            }
            payload->output_44 = saved_output;
        }
        break;
    }

    case 5: {
        if (state->latch_64 != 0) {
            u32 flags = ((BattleResourceNode *)HOST(payload->nested_10))->flags_50;
            ((BattleResourceNode *)HOST(payload->nested_10))->flags_50 = (flags << 1) >> 1;
        }
        pointer = HOST(state->value_08);
        battle_effect_attachment_matrix_free(config->flags_010, HOST(state->owner_04),
                    config->parameter_01E, &pointer);
        arena_free_list0_clone(state);
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    }
    default:
        break;
    }

    state->frame_00++;
}

/* --- 0x8005A694: per-frame handler of a command task that plays a node colour animation on an actor --- */

/*
 * Departure from the decomp: the command payload (allocated 0x10
 * retail bytes by battle_command_chara_uv_start) keeps retail layout, so its owner task, target node
 * and command words (+0x04, +0x08, +0x0C) are guest addresses. The owner's battle
 * state (the battle object's host pointer at +0x50) keeps retail layout: its node
 * table (+0x154) is a guest address, which the host view would move to +0x158.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 picks the command's node (0x34-byte stride) from the owner's node table,
 * resets its colour animation (chunk_edit_set_texture_flags_list) and records the owner's index. State 1
 * plays the command's colour pair on the node (chunk_edit_first_drawable_chunk) while the owner exists
 * (battle_character_exists). States 0xF9/0xFA kill the task.
 */

void battle_command_node_colour_animation_task(BattleCommandNodeColourAnimationTaskTask *task) {
    BattleCommandNodeColourAnimationTaskPayload *payload = task->payload;

    switch (task->state) {
    case 0: {
        SkiesTask *context = (SkiesTask *)HOST(payload->context);
        BattleCommandNodeColourAnimationTaskResourceEntry *entry = (BattleCommandNodeColourAnimationTaskResourceEntry *)HOST(payload->entry);
        BattleCommandNodeColourAnimationTaskResourceState *state = ((BattleCommandNodeColourAnimationTaskResourceGroup *)TASK_SLOT0(context))->state;

        payload->target = GUEST((u8 *)HOST(state->target_base) + entry->index * 0x34);
        chunk_edit_set_texture_flags_list(HOST(payload->target), 0);
        payload->id = state->id;
        task->state = 1;
    }
    case 1: {
        s16 params[2];

        if (battle_character_exists(payload->id) == 0) {
            task->state = 0xFA;
            break;
        }

        params[0] = ((BattleCommandNodeColourAnimationTaskResourceEntry *)HOST(payload->entry))->first;
        params[1] = ((BattleCommandNodeColourAnimationTaskResourceEntry *)HOST(payload->entry))->second;
        chunk_edit_first_drawable_chunk(HOST(payload->target), params, 0);
        break;
    }
    case 0xF9:
    case 0xFA:
        task->flags |= 0x40;
        battle_state.pending_command_tasks -= 1;
        return;
    default:
        break;
    }

    battle_command_task_abort_check((BattleCommandNodeColourAnimationTaskResourceEntry *)HOST(payload->entry), &task->state);
}

/* --- 0x8005A7B8: per-frame handler of a bouncing debris model effect task --- */

/*
 * Departure from the decomp: the payload is a host battle object (battle_object.h): its
 * resource word (+0x08) is a guest address in the retail model reference, its work
 * record is the host pointer at +0x50, and its retail tail (+0x50 model id, +0x54
 * marker) is at host +0x58: the decomp's `void *` model id there would move the
 * marker to +0x60, so it is the 32-bit id it holds.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 references the model, sets the scale and spin and records the model id in
 * the payload. From the start frame it moves the debris by its velocity, applies
 * drag and gravity, bounces it on the ground height (float_store_zero_return_one) with damping,
 * optionally moving its spin to a random axis, and fades it out after the end
 * frame; it draws the model (battle_model_reference_draw_attached) with the fade, switching the render mode
 * for model 0x1D3C61. States 0xF9/0xFA release the model, free the work record and
 * kill the task.
 */

void battle_bouncing_debris_task(BattleBouncingDebrisTaskTask *task) {
    BattleBouncingDebrisTaskPayload *payload = task->payload_24;
    BattleBouncingDebrisTaskState *state = payload->state_4C;
    f32 saved = 0.0f;

    switch (task->state_19) {
    case 0:
        battle_mld_add_reference(state->helper_1DC);
        payload->values_34[0] = state->initial_34;
        payload->values_34[1] = state->initial_34;
        payload->values_34[2] = state->initial_34;
        payload->words_28[0] += (s32)(182.04445f * state->value_98);
        payload->words_28[1] += (s32)(182.04445f * state->value_9C);
        payload->words_28[2] += (s32)(182.04445f * state->value_A0);
        task->state_19 = 1;
        task->payload_24->resource_50 = (u32)state->helper_1DC;
        task->payload_24->resource_54 = -1;
        /* fall through */
    case 1:
        if (state->current_00 < state->start_02) {
            break;
        }
        task->state_19 = 2;
        battle_vector_copy(&state->value_14, &state->value_20);
        /* fall through */
    case 2:
        payload->words_28[0] += (s32)(182.04445f * state->value_98);
        payload->words_28[1] += (s32)(182.04445f * state->value_9C);
        payload->words_28[2] += (s32)(182.04445f * state->value_A0);
        state->value_08.x += state->value_20.x;
        state->value_08.y += state->value_20.y;
        state->value_08.z += state->value_20.z;
        state->value_20.x *= state->scale_30;
        state->value_20.y += state->step_2C;
        state->value_20.z *= state->scale_30;

        if (state->current_00 >= state->end_04) {
            if (state->phase_48 <= state->phase_limit_49) {
                state->phase_48 = 0;
                task->state_19 = 0xFA;
            } else {
                state->phase_48 -= state->phase_limit_49;
            }
        }

        if ((state->flags_40 & 0x80000000) != 0) {
            float_store_zero_return_one(&payload->vector_1C.y, state->value_08.x, state->value_08.z);
            if (payload->vector_1C.y >= state->value_08.y) {
                state->value_08.y = payload->vector_1C.y;
                if (state->value_14.y < 0.0f) {
                    if (state->value_50 != 0.0f) {
                        state->value_20.y *= state->value_50;
                    } else {
                        state->value_20.y *= state->scale_30;
                    }
                } else if (state->value_50 != 0.0f) {
                    state->value_20.y = state->value_14.y * state->value_50;
                } else {
                    state->value_20.y = state->value_14.y * state->scale_30;
                }
                if (state->value_20.y < 0.0f) {
                    state->value_20.y *= -1.0f;
                }
                state->value_08.y = 0.0f;
                state->bounce_4A++;
            }
            if ((state->flags_40 & 0x00400000) != 0) {
                f32 candidate;

                candidate = state->value_98;
                if (candidate == 0.0f)
                    goto select_second;
                saved = candidate;
                state->value_98 = 0.0f;
                goto select_done;

            select_second:
                candidate = state->value_9C;
                if (candidate == 0.0f)
                    goto select_third;
                saved = candidate;
                state->value_9C = 0.0f;
                goto select_done;

            select_third:
                candidate = state->value_A0;
                if (candidate == 0.0f)
                    goto select_done;
                saved = candidate;
                state->value_A0 = 0.0f;

            select_done:

                switch (game_rand() % 3) {
                case 0:
                    state->value_98 = saved;
                    break;
                case 1:
                    state->value_9C = saved;
                    break;
                case 2:
                    state->value_A0 = saved;
                    break;
                }
            }
        }

        battle_vector_copy(&state->value_08, &payload->vector_1C);
        if ((u32)task->payload_24->resource_50 - 0x001D0000u == 0x3C61u) {
            battle_debris_saved_mode = battle_render_get_secondary_mode();
            battle_render_set_secondary_mode(0x01004000);
        }
        {
            Context context;
            u8 saved_output;

            draw_context_init_default(&context);
            saved_output = payload->output_44;
            battle_effect_render_context_init(&context,
                        ((f32)state->phase_48 / 255.0f) + (-1.0f),
                        state->context_flags_44, &payload->output_44);
            if (draw_context_push(&context) != 0) {
                battle_object_bind_texture_list(HOST(payload->value_08));
                battle_model_reference_draw_attached(payload, -1, 0, 0, 0, 0, 0.0f);
                draw_context_pop(0);
            }
            payload->output_44 = saved_output;
        }
        if ((u32)task->payload_24->resource_50 - 0x001D0000u == 0x3C61u) {
            battle_render_set_secondary_mode(battle_debris_saved_mode);
        }
        break;
    case 0xF9:
    case 0xFA:
        battle_mld_file_id_release(state->helper_1DC);
        arena_free_list0_clone(state);
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    state->current_00++;
    if ((state->flags_40 & 0x20000000) != 0) {
        if (state->bounce_4A >= state->bounce_limit_4C) {
            state->current_00 = state->end_04;
        }
    }
    battle_command_task_abort_check(&state->callback_1E0, &task->state_19);
}

/* --- 0x8005ACD4: per-frame handler of an animated model effect that holds a member at an attachment matrix --- */

/*
 * Departure from the decomp: the payload is a host battle
 * object (battle_object.h): its model, resource, animation and handle words (+0x00,
 * +0x08, +0x0C, +0x10) are guest addresses in the retail model reference
 * (battle_model_record_read_chunk_value stores the animation's 32-bit guest address there), its 0x3C-byte
 * work record (allocated by battle_command_motion_bind_plus_start) is the host pointer at +0x50 and its
 * retail tail is at host +0x58. The handle is a host registry node, whose model
 * file is at host +0x08 (BattleResourceNode). The work record keeps retail layout,
 * so its matrix and config words (+0x08, +0x34) are guest addresses; battle_effect_joint_matrix_create
 * and battle_effect_joint_matrix_free write a host pointer, so the matrix goes through a host local.
 * The member's battle state keeps retail layout: its matrix word (+0x1FC) is a
 * guest address.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Follows the member named by the config (battle_character_find_by_id), ending when it is gone.
 * State 0 references the model, attaches a matrix to the model (battle_effect_joint_matrix_create), loads
 * its animation (battle_model_record_read_chunk_value) and sets the position and rotation from the config.
 * At the first threshold it saves the member's position and rotation (unless
 * another holder has, state flag 0x40000000), takes the hold and publishes the
 * matrix in the member's state (+0x1FC); state 2 advances the animation and, at the
 * second threshold, clears the matrix and restores what it saved. Every frame it
 * draws the animated model (battle_model_reference_draw_attached). States 0xF9/0xFA release the model,
 * detach the matrix, free the work record and kill the task.
 */

void battle_effect_hold_member_task(BattleEffectHoldMemberTaskTask *task) {
    BattleEffectHoldMemberTaskPayload *payload = task->payload_24;
    BattleEffectHoldMemberTaskInner *inner = payload->inner_4C;
    BattleEffectHoldMemberTaskOwner *owner = (BattleEffectHoldMemberTaskOwner *)HOST(inner->owner_34);
    void *handle;
    void *resolved_state = 0;
    BattleEffectHoldMemberTaskResolved *resolved =
        ((BattleEffectHoldMemberTaskResolved * (*)(s8))battle_character_find_by_id)((s8)owner->id_18);

    if (resolved != 0) {
        resolved_state = resolved->inner_24->state_4C;
    }

    switch (task->state_19) {
    case 0:
        if (resolved == 0) {
            task->state_19 = 3;
            return;
        }
        battle_mld_add_reference(owner->helper_08);
        handle = HOST(inner->handle_08);
        battle_effect_joint_matrix_create(HOST(payload->copy_00.value_00), 0, &handle);
        inner->handle_08 = GUEST(handle);
        ((void (*)(void *, s32 *, u32, s32))battle_model_record_read_chunk_value)(((BattleResourceNode *)HOST(payload->copy_00.root_10))->model_08,
                    (s32 *)&payload->copy_00.value_0C, 0,
                    payload->copy_00.index_16);
        battle_vector_copy(&owner->vector_1C, &payload->copy_00.vector_1C);
        payload->copy_00.words_28[0] =
            (s32)(182.04445f * owner->values_28[0]);
        payload->copy_00.words_28[1] =
            (s32)(182.04445f * owner->values_28[1]);
        payload->copy_00.words_28[2] =
            (s32)(182.04445f * owner->values_28[2]);
        task->state_19 = 1;
        task->payload_24->helper_50 = owner->helper_08;
        task->payload_24->value_54 = -1;
        break;
    case 1:
        if (resolved == 0) {
            task->state_19 = 0xFA;
            return;
        }
        if (inner->count_00 < owner->threshold_38) {
            break;
        }
        if ((*(u32 *)((u8 *)resolved_state + 0xF0) & 0x40000000) == 0) {
            battle_vector_copy(&resolved->inner_24->vector_1C, &inner->vector_1C);
            battle_vector_copy_words(resolved->inner_24->words_28, inner->words_28);
            *(u32 *)((u8 *)resolved_state + 0xF0) |= 0x40000000;
            inner->ready_38 = 1;
        } else {
            inner->ready_38 = 0;
        }
        *(GuestPtr *)((u8 *)resolved_state + 0x1FC) = inner->handle_08;
        task->state_19 = 2;
    case 2:
        if (resolved == 0) {
            task->state_19 = 0xFA;
            return;
        }
        if (payload->copy_00.value_0C != 0) {
            inner->value_0C += owner->step_34;
            if (inner->value_0C >=
                (f32)*(u32 *)((u8 *)HOST(payload->copy_00.value_0C) + 4) -
                1.0f) {
                if ((owner->flags_10 & 0x08000000) != 0) {
                    inner->value_0C =
                        (f32)*(u32 *)((u8 *)HOST(payload->copy_00.value_0C) + 4) -
                        1.0f;
                } else {
                    inner->value_0C = 0.0f;
                }
            }
        }
        if (inner->count_00 < owner->threshold_3A) {
            break;
        }
        *(u32 *)((u8 *)resolved_state + 0x1FC) = 0;
        if (inner->ready_38 != 0) {
            battle_vector_copy(&inner->vector_1C, &resolved->inner_24->vector_1C);
            battle_vector_copy_words(inner->words_28, resolved->inner_24->words_28);
            *(u32 *)((u8 *)resolved_state + 0xF0) &= ~0x40000000;
        }
        task->state_19 = 0xFA;
        break;
    case 0xF9:
        if (resolved_state != 0) {
            *(u32 *)((u8 *)resolved_state + 0x1FC) = 0;
        }
    case 0xFA:
        battle_mld_file_id_release(owner->helper_08);
        handle = HOST(inner->handle_08);
        battle_effect_joint_matrix_free(HOST(payload->copy_00.value_00), 0, &handle);
        arena_free_list0_clone(inner);
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    case 3:
        arena_free_list0_clone(inner);
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    {
        Context context;

        draw_context_init_default(&context);
        if (draw_context_push(&context) != 0) {
            battle_object_bind_texture_list(HOST(payload->copy_00.value_08));
            battle_model_reference_draw_attached(payload, -1, 0,
                         HOST(payload->copy_00.value_0C), 0, 0, inner->value_0C);
            draw_context_pop(0);
        }
    }
    inner->count_00++;
    battle_command_task_abort_check(owner, &task->state_19);
}

/* --- 0x8005B094: per-frame handler of a command task that fades an actor's model in and out --- */

/*
 * Departure from the decomp: the command payload (allocated 0x58 retail
 * bytes by battle_command_envtexfade_start) keeps retail layout: its +0x4C word is the frame counter,
 * not a pointer, so the payload is not a battle object, and its owner task and
 * settings words (+0x50, +0x54) are guest addresses. The owner's battle object
 * keeps its model reference in retail layout (battle_object.h): its model word
 * (+0x00) is a guest address and its state stays the host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 waits for the start frame, then raises the model's alpha toward the
 * target by target/divisor per frame (at once with no divisor), capped at 0xFE,
 * drawing it translucent (mode 4) until the target is reached. State 1 restores the
 * opaque colour once the owner's kind no longer has status 0x10 (battle_slot_status_bits).
 * State 2 fades the alpha out by 10 per frame. State 3 kills the task.
 */

void battle_command_fade_model_task(BattleCommandFadeModelTaskNode *node)
{
    BattleCommandFadeModelTaskPayload *payload = node->payload_24;
    u8 *kind = ((BattleCommandFadeModelTaskObject *)HOST(payload->object_50))->payload_24->kind_4C;
    BattleCommandFadeModelTaskSettings *settings;
    s16 divisor;
    u8 target;
    s32 alpha;
    s32 step;

    switch (node->state_19) {
    case 0:
        settings = (BattleCommandFadeModelTaskSettings *)HOST(payload->settings_54);
        if (payload->frame_4C >= settings->start_14) {
            divisor = settings->divisor_18;
            if (divisor != 0) {
                target = settings->target_1C;
                alpha = payload->alpha_4E;
                step = target / divisor;
                if ((u16)(alpha + (u16)step) >= target) {
                    payload->alpha_4E = target;
                    node->state_19 = 1;
                } else {
                    payload->alpha_4E = alpha + (u8)step;
                }
                if (payload->alpha_4E >= ((BattleCommandFadeModelTaskSettings *)HOST(payload->settings_54))->target_1C) {
                    node->state_19 = 1;
                }
            } else {
                node->state_19 = 1;
                payload->alpha_4E = ((BattleCommandFadeModelTaskSettings *)HOST(payload->settings_54))->target_1C;
            }
        }
        if (payload->alpha_4E > 0xFE) {
            payload->alpha_4E = 0xFE;
        }
        battle_ninja_tree_write_material_word_forward(HOST(((BattleCommandFadeModelTaskObject *)HOST(payload->object_50))->payload_24->display_00), payload->alpha_4E | 0xFFFFFF00, 0xFFFFFFFF, 0);
        ((BattleCommandFadeModelTaskObject *)HOST(payload->object_50))->payload_24->mode_44 = 4;
        break;
    case 1:
        if (battle_slot_status_bits(*kind, 0x10) == 0) {
            battle_ninja_tree_write_material_word_forward(HOST(((BattleCommandFadeModelTaskObject *)HOST(payload->object_50))->payload_24->display_00), 0xFFFFFF00, 0xFFFFFFFF, 0);
            ((BattleCommandFadeModelTaskObject *)HOST(payload->object_50))->payload_24->mode_44 = 0;
            node->state_19 = 3;
        }
        break;
    case 2:
        if (payload->alpha_4E > 10) {
            payload->alpha_4E -= 10;
        } else {
            payload->alpha_4E = 0;
        }
        if (payload->alpha_4E == 0) {
            payload->alpha_4E = 0;
            ((BattleCommandFadeModelTaskObject *)HOST(payload->object_50))->payload_24->mode_44 = 0;
            node->state_19 = 3;
        }
        battle_ninja_tree_write_material_word_forward(HOST(((BattleCommandFadeModelTaskObject *)HOST(payload->object_50))->payload_24->display_00), payload->alpha_4E | 0xFFFFFF00, 0xFFFFFFFF, 0);
        break;
    case 3:
        node->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    payload->frame_4C++;
}

/* --- 0x8005B2C8: per-frame handler of a command task that dresses an actor in a copied model's texture --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the command payload (allocated
 * 0x64 retail bytes by battle_command_texcopymodel_start) keeps retail layout, so its owner and config
 * words (+0x04, +0x60) are guest addresses, and +0x1C is the resource word of the
 * model reference copied at +0x14 (a guest address of its texture list). The
 * owner's battle object keeps its model reference in retail layout
 * (battle_object.h): its texture list (+0x08) and handle (+0x10) are guest
 * addresses, the handle naming a host registry node whose name and records (retail
 * +0x0C, +0x2C) are at host +0x10 and +0x30 (BattleResourceNode). Its battle state
 * keeps retail layout: the records (+0x158) and the private texture list (+0x1F4)
 * are guest addresses, and the 8-byte texture list {entries, count} (0xC-byte
 * entries) is relocated model data with a guest-address entries word; arena_allocate_filled's
 * results are stored through a host local.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Ends (state 4) when the owner's model is gone. State 0 references the config's
 * model. At the start frame it gives the owner's state a private copy of the
 * model's texture list (once), every entry set to the copied model's first texture,
 * sets the blend start and step from the config's level and length, and selects the
 * morph records (ninja_records_apply_selection_bitset). State 2 steps the blend over the length, publishing
 * it in the state (+0x160, flag 0x1000) and releasing the model when done. State 3
 * waits for status 0x4000 to clear (or scene 7). State 4 restores the owner
 * (battle_actor_release_vertex_table) and kills the task.
 */

void battle_command_copy_texture_task(BattleCommandCopyTextureTaskTask *task)
{
    BattleCommandCopyTextureTaskActor *actor;
    BattleCommandCopyTextureTaskPayload *payload;
    BattleCommandCopyTextureTaskState *state;
    BattleCommandCopyTextureTaskSource *source;
    BattleCommandCopyTextureTaskTable *table;
    BattleCommandCopyTextureTaskTable *own;
    void *block;
    s16 i;

    payload = task->payload_24;
    actor = ((BattleCommandCopyTextureTaskActor *)TASK_SLOT0((SkiesTask *)HOST(payload->owner_04)));
    state = actor->state_4C;
    source = (BattleCommandCopyTextureTaskSource *)HOST(payload->source_60);
    if ((state->flags_EC & 0x100) != 0 && (s8)((s32 (*)(const char *))battle_name_classify_six_pairs)(((BattleResourceNode *)HOST(actor->model_10))->name_10) < 0) {
        task->state_19 = 4;
    }
    switch (task->state_19) {
    case 0:
        battle_mld_add_reference(source->resource_08);
        task->state_19 = 1;
    case 1:
        if (payload->frame_00 < source->start_14) {
            break;
        }
        if (state->table_1F4 == 0) {
            table = (BattleCommandCopyTextureTaskTable *)HOST(actor->table_08);
            ((s32 (*)(void *, s32, u8))arena_allocate_filled)(&block, 8, 0);
            state->table_1F4 = GUEST(block);
            own = (BattleCommandCopyTextureTaskTable *)block;
            *own = *table;
            ((s32 (*)(void *, s32, u8))arena_allocate_filled)(&block, table->count_04 * 0xC, 0);
            own->entries_00 = GUEST(block);
            memcpy(HOST(own->entries_00), HOST(table->entries_00), table->count_04 * 0xC);
            for (i = 0; i < table->count_04; i++) {
                ((Vec3f *)HOST(own->entries_00))[i] =
                    *(Vec3f *)HOST(*(GuestPtr *)HOST(payload->vector_1C));
            }
        }
        payload->value_08 = -1.0f + (f32)source->level_1C / 255.0f;
        ((void (*)(f32 *, s16))fade_value_select_start)(&payload->value_08, source->length_4E);
        task->state_19 = 2;
        if ((source->flags_10 & 0x80000000) != 0) {
            payload->rate_0C = state->speed_68;
        }
        ninja_records_apply_selection_bitset(((BattleResourceNode *)HOST(actor->model_10))->records_30, HOST(state->resource_158), actor->count_14, source->selection_2C, 0x100);
    case 2:
        if (payload->frame_00 < source->start_14 + source->length_4E) {
            /* The duration is also the live r4 argument in retail. */
            ((s32 (*)(f32 *, s16))fade_value_step_toward_zero)(&payload->value_08, source->length_4E);
        }
        state->blend_160 = payload->value_08;
        state->flags_F0 |= 0x1000;
        if (0.0f == payload->value_08) {
            state->flags_F0 &= ~0x1000U;
            state->flags_EC |= 0x400;
            state->flags_F0 |= 0x800;
        }
        if (payload->value_08 >= 0.0f) {
            task->state_19 = 3;
        }
        if (battle_mld_file_id_is_special(source->resource_08) != 0 && payload->value_08 >= 0.0f) {
            battle_mld_file_id_release(source->resource_08);
        }
        break;
    case 3:
        if ((s32)((u32 (*)(s8, u32))battle_slot_status_bits)(state->kind_00, 0x4000) == 0) {
            if (current_battle_phase != 4) {
                task->state_19 = 4;
            } else {
                switch (state->variant_06) {
                case 0xE:
                    task->state_19 = 4;
                    break;
                }
            }
        }
        switch (current_battle_phase) {
        case 7:
            task->state_19 = 4;
            break;
        }
        break;
    case 4:
        battle_actor_release_vertex_table((SkiesTask *)HOST(payload->owner_04));
        task->state_19 = 0xFA;
    case 0xFA:
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    }
    payload->frame_00++;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8005B648: per-frame handler of the "SCREEN BULLER" command task --- */

/*
 * Departure from the decomp: the command payload (allocated 0xB8 retail bytes by battle_command_screen_buller_start)
 * keeps retail layout: the model record's model word (+0x00), the owner task
 * (+0x54), the two battle_command_screen_effect input blocks' model references (+0x5C, +0x88) and
 * the params (+0xB4, the resource entry's payload) are guest addresses, where the
 * decomp's view put host pointers that moved every field after +0x00.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Takes the params' MLD (battle_mld_add_reference, id 1 by default) and sets the model's
 * rotation from the params. At the params' start frame claims the screen overlay
 * (flag 0x40000000, capture_texture_setup_retry) and queues two battle_command_screen_effect draws of the payload's
 * model record each frame (+0x5C and +0x88 blocks), fading the second by the
 * params' step until the end frame; then releases the overlay (capture_release_texture) and the
 * MLD, sets battle flag 0x800 for params flag 0x8000 and decrements the pending
 * count.
 */

void battle_command_screen_buller_task(BattleCommandScreenBullerTaskTask *task) {
    BattleCommandScreenBullerTaskPayload *payload = task->payload_24;
    BattleCommandScreenBullerTaskPayload *active = 0;
    BattleCommandScreenBullerTaskOwner *owner = (BattleCommandScreenBullerTaskOwner *)HOST(payload->owner_B4);

    if (payload->copy_00.value_00 != 0) {
        active = payload;
    }

    switch (task->state_19) {
    case 0:
        if (owner->helper_08 != 0) {
            battle_mld_add_reference(owner->helper_08);
        } else {
            battle_mld_add_reference(1);
        }
        if (active != 0) {
            active->copy_00.words_28[0] =
                (s32)(182.04445f * owner->value_30);
            active->copy_00.words_28[1] =
                (s32)(182.04445f * owner->value_34);
            active->copy_00.words_28[2] =
                (s32)(182.04445f * owner->value_38);
        }
        task->state_19 = 1;
        if (capture_texture_setup_retry() == 0) {
            task->state_19 = 3;
            return;
        }
        /* fall through */
    case 1:
        if (payload->count_50 != owner->threshold_18) {
            goto advance;
        }
        if (capture_texture_setup_retry() == 0) {
            task->state_19 = 3;
            return;
        }
        battle_state.flags |= 0x40000000;
        payload->callback_state_60 = 0;
        payload->callback_5C = GUEST(active);
        payload->vector_6C[0] = 0.0f;
        payload->vector_6C[1] = 1.0f;
        payload->vector_6C[2] = 1.0f;
        payload->vector_6C[3] = 1.0f;
        battle_deferred_queue_append(battle_command_screen_effect, &payload->callback_5C, 0);
        payload->callback_flags_8C = 0;
        payload->callback_88 = GUEST(active);
        payload->value_98 = owner->step_2C;
        if (payload->value_98 < -1.0f) {
            payload->value_98 = -1.0f;
        }
        if (payload->value_98 > 0.0f) {
            payload->value_98 = 0.0f;
        }
        payload->value_9C = 1.0f + owner->value_20;
        payload->value_A0 = 1.0f + owner->value_24;
        payload->value_A4 = 1.0f;
        task->state_19 = 2;
        if (owner->mode_1E != 0) {
            payload->value_58 = owner->value_28;
            goto advance;
        } else {
            payload->value_58 = owner->step_2C;
            goto advance;
        }
        /* fall through */
    case 2:
        if (payload->count_50 == owner->mode_1E &&
            owner->mode_1E != 0) {
            battle_state.flags &= ~0x40000000u;
        }
        if (payload->count_50 >= owner->threshold_18) {
            battle_deferred_queue_append(battle_command_screen_effect, &payload->callback_88, 0x80000000);
            if ((battle_state.flags & 0x40000000U) != 0) {
                battle_deferred_queue_append(battle_command_screen_effect, &payload->callback_5C, 0);
            }
        }
        if (payload->count_50 >=
            owner->threshold_1A +
                (s16)(-1.0f * (1.0f / payload->value_58))) {
            battle_state.flags &= ~0x40000000u;
            task->state_19 = 4;
        }
        if (payload->count_50 < owner->threshold_1A) {
            goto advance;
        }
        payload->value_98 += payload->value_58;
        if (payload->value_98 < -1.0f) {
            payload->value_98 = -1.0f;
        }
        if (payload->value_98 > 0.0f) {
            payload->value_98 = 0.0f;
        }
        goto advance;
    case 0xF9:
        battle_state.flags &= ~0x40000000u;
        /* fall through */
    case 4:
        capture_release_texture();
        /* fall through */
    case 3:
        if (owner->helper_08 != 0) {
            battle_mld_file_id_release(owner->helper_08);
        } else {
            battle_mld_file_id_release(1);
        }
        if ((owner->flags_10 & 0x00008000) != 0) {
            battle_state.flags |= 0x800;
        }
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    case 5:
        capture_release_texture();
        if ((owner->flags_10 & 0x00008000) != 0) {
            battle_state.flags |= 0x800;
        }
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        goto advance;
    }

advance:
    payload->count_50++;
    battle_command_task_abort_check(owner, &task->state_19);
}

/* --- 0x8005BAA0: per-frame handler of the "MOTION PAUSE2" command task --- */

/*
 * Departure from the decomp: the command payload (allocated 0x6C retail bytes by battle_command_motion_pause2_start)
 * keeps retail layout: it holds the owner task (+0x04), the params' model record
 * (+0x08..+0x53, battle_object.h), whose registry node word (record +0x10, payload
 * +0x18) is a guest address, and a copy of the params at +0x54. The registry node
 * keeps its host layout (battle_resource.h), so its flags (retail +0x3C) are at
 * host +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Takes the params' MLD (battle_mld_add_reference), sets flag 0x40000000 on the model's registry
 * node from the params' start frame (+0x14) to their end frame (+0x16), then
 * releases the MLD and decrements the pending count; advances the command script
 * each frame.
 */

void battle_command_motion_pause2_task(BattleCommandMotionPause2TaskTask *task) {
    BattleCommandMotionPause2TaskPayload *payload = task->payload_24;

    switch (task->state_19) {
    case 0:
        battle_mld_add_reference(payload->config_54.helper_08);
        task->state_19 = 1;
        /* fall through */
    case 1:
        if (payload->count_00 < payload->threshold_68) {
            break;
        }
        ((BattleResourceNode *)HOST(payload->resource_18))->flags_50 |= 0x40000000;
        task->state_19 = 2;
        /* fall through */
    case 2:
        if (payload->count_00 >= payload->threshold_6A) {
            ((BattleResourceNode *)HOST(payload->resource_18))->flags_50 &= ~0x40000000u;
            task->state_19 = 0xFA;
        }
        break;
    case 0xF9:
        ((BattleResourceNode *)HOST(payload->resource_18))->flags_50 &= ~0x40000000u;
        /* fall through */
    case 0xFA:
        battle_mld_file_id_release(payload->config_54.helper_08);
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    payload->count_00++;
    battle_command_task_abort_check(&payload->config_54, &task->state_19);
}

/* --- 0x8005BBC4: per-frame handler of an animated model effect that holds its source actor at an attachment matrix --- */

/*
 * Departure from the decomp: the payload is a
 * host battle object (battle_object.h): its model, resource, animation and handle
 * words (+0x00, +0x08, +0x0C, +0x10) are guest addresses in the retail model
 * reference (battle_model_record_read_chunk_value stores the animation's 32-bit guest address there), its
 * 0x3C-byte work record (allocated by battle_command_motion_bind_start) is the host pointer at +0x50 and
 * its retail tail is at host +0x58. The handle is a host registry node, whose model
 * file is at host +0x08 (BattleResourceNode). The work record keeps retail layout,
 * so its source task, matrix and config words (+0x04, +0x08, +0x34) are guest
 * addresses; battle_effect_joint_matrix_create and battle_effect_joint_matrix_free write a host pointer, so the matrix goes
 * through a host local. The source's battle state is read at the battle object's
 * +0x50 (where the decomp reads retail +0x4C) and keeps retail layout: its matrix
 * word (+0x1FC) is a guest address.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Follows the source actor (battle_character_resolve_partner), ending when it is gone. State 0
 * references the model, attaches a matrix to the model (battle_effect_joint_matrix_create), loads its
 * animation (battle_model_record_read_chunk_value) and takes the config position. At the first threshold it
 * saves the source's position and rotation (unless another holder has, state flag
 * 0x40000000), takes the hold and publishes the matrix in the source's state
 * (+0x1FC); state 2 keeps the effect at the config position, advances the animation
 * and, at the second threshold, clears the matrix and restores what it saved. Every
 * frame it draws the animated model (battle_model_reference_draw_attached). States 0xF9/0xFA release the
 * model, detach the matrix, free the work record and kill the task.
 */

void battle_effect_hold_source_actor_task(BattleEffectHoldSourceActorTaskTask *task) {
    BattleEffectHoldSourceActorTaskPayload *payload = task->payload_24;
    BattleEffectHoldSourceActorTaskInner *inner = payload->inner_4C;
    BattleEffectHoldSourceActorTaskOwner *owner = (BattleEffectHoldSourceActorTaskOwner *)HOST(inner->owner_34);
    void *handle;
    void *resolved_state = 0;
    BattleEffectHoldSourceActorTaskResolved *resolved = battle_character_resolve_partner(HOST(inner->source_04));

    if (resolved != 0) {
        resolved_state = BATTLE_OBJECT_STATE(resolved->inner_24);
    }

    switch (task->state_19) {
    case 0:
        if (resolved == 0) {
            task->state_19 = 3;
            return;
        }
        battle_mld_add_reference(owner->helper_08);
        handle = HOST(inner->handle_08);
        battle_effect_joint_matrix_create(HOST(payload->copy_00.value_00), 0, &handle);
        inner->handle_08 = GUEST(handle);
        ((void (*)(void *, s32 *, u32, s32))battle_model_record_read_chunk_value)(((BattleResourceNode *)HOST(payload->copy_00.root_10))->model_08,
                    (s32 *)&payload->copy_00.value_0C, 0,
                    payload->copy_00.index_16);
        battle_vector_copy(&owner->vector_18, &inner->vector_10);
        task->state_19 = 1;
        task->payload_24->helper_50 = owner->helper_08;
        task->payload_24->value_54 = -1;
        break;
    case 1:
        if (resolved == 0) {
            task->state_19 = 0xFA;
            return;
        }
        if (inner->count_00 < owner->threshold_28) {
            break;
        }
        if ((*(u32 *)((u8 *)resolved_state + 0xF0) & 0x40000000) == 0) {
            battle_vector_copy(&resolved->inner_24->ref.position, &inner->vector_1C);
            battle_vector_copy_words(resolved->inner_24->ref.rotation_words, inner->words_28);
            *(u32 *)((u8 *)resolved_state + 0xF0) |= 0x40000000;
            inner->ready_38 = 1;
        } else {
            inner->ready_38 = 0;
        }
        *(GuestPtr *)((u8 *)resolved_state + 0x1FC) = inner->handle_08;
        task->state_19 = 2;
    case 2:
        if (resolved == 0) {
            task->state_19 = 0xFA;
            return;
        }
        battle_vector_copy(&inner->vector_10, &payload->copy_00.vector_1C);
        if (payload->copy_00.value_0C != 0) {
            inner->value_0C += owner->step_24;
            if (inner->value_0C >=
                (f32)*(u32 *)((u8 *)HOST(payload->copy_00.value_0C) + 4) -
                1.0f) {
                if ((owner->flags_10 & 0x08000000) != 0) {
                    inner->value_0C =
                        (f32)*(u32 *)((u8 *)HOST(payload->copy_00.value_0C) + 4) -
                        1.0f;
                } else {
                    inner->value_0C = 0.0f;
                }
            }
        }
        if (inner->count_00 < owner->threshold_2A) {
            break;
        }
        *(u32 *)((u8 *)resolved_state + 0x1FC) = 0;
        if (inner->ready_38 != 0) {
            battle_vector_copy(&inner->vector_1C, &resolved->inner_24->ref.position);
            battle_vector_copy_words(inner->words_28, resolved->inner_24->ref.rotation_words);
            *(u32 *)((u8 *)resolved_state + 0xF0) &= ~0x40000000;
        }
        task->state_19 = 0xFA;
        break;
    case 0xF9:
        if (resolved_state != 0) {
            *(u32 *)((u8 *)resolved_state + 0x1FC) = 0;
        }
    case 0xFA:
        battle_mld_file_id_release(owner->helper_08);
        handle = HOST(inner->handle_08);
        battle_effect_joint_matrix_free(HOST(payload->copy_00.value_00), 0, &handle);
        arena_free_list0_clone(inner);
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    case 3:
        arena_free_list0_clone(inner);
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    {
        Context context;

        draw_context_init_default(&context);
        if (draw_context_push(&context) != 0) {
            battle_object_bind_texture_list(HOST(payload->copy_00.value_08));
            battle_model_reference_draw_attached(payload, -1, 0,
                         HOST(payload->copy_00.value_0C), 0, 0, inner->value_0C);
            draw_context_pop(0);
        }
    }
    inner->count_00++;
    battle_command_task_abort_check(owner, &task->state_19);
}

/* --- 0x8005BF30: per-frame handler of the "CAMERA EFFECT" command task --- */

/*
 * Departure from the decomp: the command payload (allocated 0x28 retail bytes by battle_command_camera_effect_start)
 * keeps retail layout, so its owner task word (+0x04, inside the pad) and its
 * params word (+0x24, the resource entry's payload) are guest addresses, where the
 * decomp's view put a host pointer at +0x28, past the allocation.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Builds a curve from the params' three values (oscillation_count_settle_steps, at most 300 samples).
 * From the params' first frame applies one sample per frame to the camera shake
 * axes the params' flags select (battle_camera_shake_set_offset, battle_camera_shake_set_angles) until the curve or the
 * params' last frame ends, then clears the shake and decrements the pending count;
 * advances the command script each frame.
 */

void battle_command_camera_effect_task(BattleCommandCameraEffectTaskTask *task) {
    f32 value;
    f32 first[3] = {0.0f, 0.0f, 0.0f};
    f32 second[3] = {0.0f, 0.0f, 0.0f};
    BattleCommandCameraEffectTaskPayload *payload = task->payload_24;
    BattleCommandCameraEffectTaskSource *source = (BattleCommandCameraEffectTaskSource *)HOST(payload->source_24);

    switch (task->state_19) {
    case 0: {
        payload->curve_0C.a = source->position_1C[0];
        payload->curve_0C.b = source->position_1C[1];
        payload->curve_0C.c = source->position_1C[2];
        payload->curve_0C.d = 0.0f;
        payload->curve_0C.e = 0.1f;
        payload->curve_count_20 = oscillation_count_settle_steps(&payload->curve_0C);
        if (payload->curve_count_20 > 0x12C) {
            payload->curve_count_20 = 0x12C;
        }
        task->state_19 = 1;
    }
        /* fall through */
    case 1: {
        if (payload->frame_00 >= source->first_frame_18) {
            if (payload->curve_index_08 >= payload->curve_count_20) {
                task->state_19 = 0xFA;
            } else {
                oscillation_after_steps(&payload->curve_0C, payload->curve_index_08, &value);
                if ((source->flags_14 & 0x40000000) != 0) {
                    first[0] = value;
                }
                if ((source->flags_14 & 0x80000000) != 0) {
                    first[1] = value;
                }
                if ((source->flags_14 & 0x20000000) != 0) {
                    first[2] = value;
                }
                battle_camera_shake_set_offset(first);
                if ((source->flags_14 & 0x08000000) != 0) {
                    second[0] = value;
                }
                if ((source->flags_14 & 0x10000000) != 0) {
                    second[1] = value;
                }
                if ((source->flags_14 & 0x04000000) != 0) {
                    second[2] = value;
                }
                battle_camera_shake_set_angles(second);
            }
            payload->curve_index_08++;
        }
        if (source->first_frame_18 < source->last_frame_1A &&
            payload->frame_00 >= source->last_frame_1A) {
            task->state_19 = 0xFA;
        }
        break;
    }
    case 0xF9:
    case 0xFA:
        battle_camera_shake_set_offset(first);
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    payload->frame_00++;
    battle_command_task_abort_check(source, &task->state_19);
}

/* --- 0x8005C188: per-frame handler of the "TOKUSHUTAIKI" command task --- */

/*
 * Departure from the decomp: the command payload (allocated 0x10 retail bytes by battle_command_tokushutaiki_start)
 * keeps retail layout, so its owner task (+0x04) and params (+0x0C, the resource
 * entry's payload) are guest addresses, where the decomp's view put host pointers
 * at +0x08 and +0x18. The owner's battle object state is its host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Looks up the owner's record for the params' id pair (battle_actor_find_record); when found,
 * stores it as the alternate record (+0x204) and sets the stance flags of +0xF0 the
 * params ask for (0x40000, 0x20000), else ends. In battle phase 5 it then waits
 * until the owner is free (member flag 2 clear, +0xF0 flag 0x80000 clear), clears
 * the stance and the alternate record, restores the idle model (battle_character_restart_looping_motion) unless
 * the owner is down (0x0B, 0x20) and ends; it ends early on +0x50 flag 0x40000000
 * or +0xF0 flag 0x04000000.
 */

void battle_command_tokushutaiki_task(BattleCommandTokushutaikiTaskTask *task) {
    BattleCommandTokushutaikiTaskPayload *payload = task->payload_24;
    BattleCommandTokushutaikiTaskResource *resource = (BattleCommandTokushutaikiTaskResource *)HOST(payload->resource_0C);
    BattleCommandTokushutaikiTaskMiddle *middle = ((BattleCommandTokushutaikiTaskMiddle *)TASK_SLOT0((SkiesTask *)HOST(payload->owner_04)));
    BattleCommandTokushutaikiTaskState *state = middle->state_4C;

    switch (task->state_19) {
    case 0: {
        s32 index = battle_actor_find_record(middle, resource->first_14,
                                resource->second_16);

        if ((s16)index >= 0) {
            if ((resource->flags_10 & 0x80000000) != 0) {
                state->flags_F0 |= 4u << 16;
            }
            if ((resource->flags_10 & 0x40000000) != 0) {
                state->flags_F0 |= 2u << 16;
            }
            state->alternate_204 = (s16)index;
        } else {
            task->state_19 = 0xFA;
            break;
        }
        if (current_battle_phase == 5) {
            task->state_19 = 1;
        }
        break;
    }
    case 1:
        if ((state->flags_50 & 0x40000000) != 0) {
            task->state_19 = 0xFA;
            break;
        }
        if (battle_slot_status_bits(state->index_00, 2) != 0) {
            break;
        }
        if ((state->flags_F0 & 0x00080000) != 0) {
            break;
        }
        if ((state->flags_F0 & 0x04000000) != 0) {
            task->state_19 = 0xFA;
            break;
        }
        state->flags_F0 &= ~(4u << 16);
        state->flags_F0 &= ~(2u << 16);
        state->alternate_204 = 0;
        switch (state->mode_06) {
        case 0x20:
        case 0x0B:
            break;
        default:
            battle_character_restart_looping_motion((SkiesTask *)HOST(payload->owner_04));
            break;
        }
        task->state_19 = 0xFA;
        break;
    case 0xFA:
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        break;
    default:
        break;
    }
}

/* --- 0x8005C328: per-frame handler of the "DRAGONMOVE" command task --- */

/*
 * Departure from the decomp: the command payload (allocated 0xC retail bytes by battle_command_dragonmove_start)
 * keeps retail layout, so its owner task (+0x04) and params (+0x08, the resource
 * entry's payload) are guest addresses, where the decomp's view put host pointers
 * at +0x08 and +0x10, past the allocation. The owner's battle object keeps retail
 * offsets below +0x4C and its state at host +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Mode 0 sets flag 0x40000000 of the owner's +0xF0 and moves the owner to one of
 * the params' positions at random, with its heading; mode 1 clears the flag and
 * returns the owner to its home position (+0x110 of its state) facing 0. Then the
 * task ends.
 */

void battle_command_dragonmove_task(BattleCommandDragonmoveTaskTask *task) {
    BattleCommandDragonmoveTaskPayload *payload = task->payload_24;
    BattleCommandDragonmoveTaskOwner *owner = (BattleCommandDragonmoveTaskOwner *)HOST(payload->owner_04);
    BattleCommandDragonmoveTaskResource *resource = (BattleCommandDragonmoveTaskResource *)HOST(payload->resource_08);
    BattleCommandDragonmoveTaskState *state = owner->object_24->state_4C;

    switch (task->state_19) {
    case 0:
        switch (resource->mode_10) {
        case 0: {
            s8 index;

            state->flags_F0 |= 0x4000u << 16;
            index = game_rand() % resource->count_12;
            battle_vector_copy(&resource->vectors_14[index],
                        &owner->object_24->vector_1C);
            owner->object_24->result_2C =
                (s32)(182.04445f * resource->values_44[index]);
            break;
        }
        case 1:
            state->flags_F0 &= ~0x40000000u;
            battle_vector_copy(&state->vector_110,
                        &owner->object_24->vector_1C);
            owner->object_24->result_2C = 0;
            break;
        default:
            break;
        }
        task->state_19 = 0xFA;
        break;
    case 0xFA:
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        break;
    default:
        break;
    }
}

/* --- 0x8005C480: per-frame handler of the "STREAM SET" command task --- */

/*
 * Departure from the decomp: the command payload (allocated 0xC retail bytes by battle_command_stream_set_start)
 * keeps retail layout, so its owner task (+0x04) and params (+0x08, the resource
 * entry's payload) are guest addresses, where the decomp's view put host pointers
 * at +0x08 and +0x10, past the allocation. The owner's battle object state is its
 * host pointer at +0x50; the battle globals' stream slots (+0xCC) hold
 * sound-manager handles, not addresses (battle_globals.h).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Finds the cached stream (battle_state +0xCC) that belongs to the owner's member
 * and action type (else ends); takes MLD 1, starts the stream at the params' end
 * frame (audio_stream_start_by_handle), waits for it to finish (sound_handle_is_playing) and frees the slot;
 * teardown stops a playing stream (sound_request_stop_by_id), releases the MLD and decrements
 * the pending count. Advances the command script each frame.
 */

void battle_command_stream_set_task(BattleCommandStreamSetTaskNode *node)
{
    BattleCommandStreamSetTaskPayload *payload;
    BattleCommandStreamSetTaskRecord *record;
    s8 i;
    s8 found;
    s32 matched;

    found = -1;
    matched = 0;
    payload = node->payload_24;
    record = ((BattleCommandStreamSetTaskModel *)TASK_SLOT0((SkiesTask *)HOST(payload->object_04)))->record_4C;
    switch (node->state_19) {
    case 0:
        for (i = 0; i < 2; i++) {
            if ((s8)record->kind_00 == battle_state.streams[i].selector_04 && battle_state.streams[i].handle_00 != 0) {
                switch (battle_state.streams[i].variant_05) {
                case 5:
                    if (record->type_06 == 1) {
                        matched = 1;
                    }
                    break;
                default:
                    if (battle_state.streams[i].first_06 == record->type_06) {
                        matched = 1;
                    } else if (record->type_06 == 0x17 && battle_state.streams[i].first_06 == 0x10) {
                        matched = 1;
                    }
                    break;
                }
                if (matched != 0) {
                    found = i;
                    break;
                }
            }
        }
        if (found < 0) {
            node->state_19 = 4;
        } else {
            payload->slot_02 = found;
        }
        break;
    }

    switch (node->state_19) {
    case 0:
        battle_mld_add_reference(1);
        node->state_19 = 1;
        /* fall through */
    case 1:
        if (payload->frame_00 >= ((BattleCommandStreamSetTaskOwner *)HOST(payload->owner_08))->end_1C) {
            audio_stream_start_by_handle(battle_state.streams[payload->slot_02].handle_00);
            node->state_19 = 3;
        }
        break;
    case 3:
        if (sound_handle_is_playing(battle_state.streams[payload->slot_02].handle_00) == 0) {
            battle_state.streams[payload->slot_02].handle_00 = 0;
            battle_state.streams[payload->slot_02].selector_04 = -1;
            node->state_19 = 250;
        }
        break;
    case 249:
        if (sound_handle_is_playing(battle_state.streams[payload->slot_02].handle_00) != 0) {
            sound_request_stop_by_id(battle_state.streams[payload->slot_02].handle_00);
        }
        battle_state.streams[payload->slot_02].handle_00 = 0;
        battle_state.streams[payload->slot_02].selector_04 = -1;
        /* fall through */
    case 250:
        battle_mld_file_id_release(1);
        /* fall through */
    case 4:
        node->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    payload->frame_00++;
    battle_command_task_abort_check(HOST(payload->owner_08), &node->state_19);
}

/* --- 0x8005C73C: per-frame handler of the "MAGIC HAICHI" command task --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the command payload (allocated 0x94 retail bytes by battle_command_magic_haichi_start)
 * keeps retail layout, so its owner task (+0x04) and params (+0x90, the resource
 * entry's payload) are guest addresses, where the decomp's view put host pointers
 * that moved every field after +0x04. The actors' battle objects keep retail
 * offsets below +0x4C and their states at host +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Collects up to eight other actors that battle_characters_on_opposite_sides relates to the owner (the
 * params' flag 0x40000000 picks the relation). From the params' start frame saves
 * their positions and headings and places them on a ring around the owner (or its
 * partner, flag 0x80000000) at the params' radius and angle, facing its centre
 * (flag 0x20000000) or the owner's heading, flagging them 0x40000000 of +0xF0; at
 * the end frame restores them and ends. Advances the command script each frame.
 */

void battle_command_magic_haichi_task(BattleCommandMagicHaichiTaskTask *task) {
    BattleCommandMagicHaichiTaskTask *self = task;
    BattleCommandMagicHaichiTaskPayload *payload = task->payload_24;
    BattleCommandMagicHaichiTaskOwner *owner = (BattleCommandMagicHaichiTaskOwner *)HOST(payload->owner_04);
    BattleCommandMagicHaichiTaskResource *resource = (BattleCommandMagicHaichiTaskResource *)HOST(payload->resource_90);
    BattleObject *middle = owner->middle_24;
    BattleState *state = middle->state;
    BattleState *candidate_state;
    s16 i;
    s16 count = 0;

    switch (self->state_19) {
    case 0:
        payload->ids_08[0] = -1;
        payload->ids_08[1] = -1;
        payload->ids_08[2] = -1;
        payload->ids_08[3] = -1;
        payload->ids_08[4] = -1;
        payload->ids_08[5] = -1;
        payload->ids_08[6] = -1;
        payload->ids_08[7] = -1;
        for (i = 0; i < 12; i++) {
            BattleCommandMagicHaichiTaskOwner *candidate = ((BattleCommandMagicHaichiTaskOwner * *)&battle_character_tasks)[i];
            if (candidate != 0) {
                candidate_state = candidate->middle_24->state;
                if (state->slot != candidate_state->slot) {
                    if ((resource->flags_14 & 0x40000000) != 0) {
                        if (battle_characters_on_opposite_sides(candidate_state->slot,
                                       owner) != 0) {
                            payload->ids_08[count] = candidate_state->slot;
                            count++;
                        }
                    } else {
                        if (battle_characters_on_opposite_sides(candidate_state->slot,
                                       owner) == 0) {
                            payload->ids_08[count] = candidate_state->slot;
                            count++;
                        }
                    }
                }
            }
            if (count >= 8) {
                break;
            }
        }
        self->state_19 = 1;
        break;

    case 1: {
        Vec3f delta;
        Vec3f transformed;
        BattleCommandMagicHaichiTaskContext context;
        Vec3f source;
        s32 selected_value;
        BattleCommandMagicHaichiTaskOwner *selected;
        f32 step;

        if (payload->count_00 < resource->threshold_18) {
            break;
        }
        step = 360.0f / (f32)resource->count_24;
        if ((resource->flags_14 & 0x80000000) != 0) {
            selected = battle_character_resolve_partner(owner);
        } else {
            selected = owner;
        }
        battle_vector_copy(&selected->middle_24->ref.position, &source);
        selected_value = selected->middle_24->ref.rotation[1];
        for (i = 0; i < 8; i++) {
            if (payload->ids_08[i] >= 0) {
                BattleCommandMagicHaichiTaskOwner *candidate = battle_character_find_by_id_or_first(payload->ids_08[i]);
                candidate_state = candidate->middle_24->state;
                battle_vector_copy(&candidate->middle_24->ref.position,
                            &payload->vectors_10[i]);
                payload->values_70[count] = candidate->middle_24->ref.rotation[1];
                ((void (*)(Vec3f *, s8, f32, f32, f32))vector_z_rotate_by_mode)(&delta, 0, 0.0f,
                            (f32)i * step + resource->value_20,
                            resource->value_1C);
                battle_object_local_to_world(&delta, &transformed, selected);
                battle_vector_copy(&transformed, &candidate->middle_24->ref.position);
                if ((resource->flags_14 & 0x20000000) != 0) {
                    direction_angles_from_b_to_a(&context, &transformed, &source);
                    candidate->middle_24->ref.rotation[1] = context.value_04;
                } else {
                    candidate->middle_24->ref.rotation[1] = selected_value;
                }
                {
                    u32 flags = candidate_state->flags_F0;
                    flags |= 0x40000000;
                    candidate_state->flags_F0 = flags;
                }
                count++;
            }
        }
        self->state_19 = 2;
    }

    case 2:
        if (payload->count_00 == resource->threshold_1A) {
            for (i = 0; i < 8; i++) {
                if (payload->ids_08[i] >= 0) {
                    BattleCommandMagicHaichiTaskOwner *candidate = battle_character_find_by_id_or_first(payload->ids_08[i]);
                    candidate_state = candidate->middle_24->state;
                    battle_vector_copy(&payload->vectors_10[i],
                                &candidate->middle_24->ref.position);
                    candidate->middle_24->ref.rotation[1] = payload->values_70[i];
                    candidate_state->flags_F0 &= ~0x40000000u;
                }
            }
            self->state_19 = 0xFA;
        }
        break;

    case 0xF9:
    case 0xFA:
        self->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;

    default:
        break;
    }

    payload->count_00++;
    battle_command_task_abort_check(resource, &self->state_19);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8005CAF4: apply a member's model records to its node table once, on input --- */

/*
 * Departure from the decomp: the member's battle object keeps its model reference
 * in retail layout (battle_object.h): its handle (+0x10) is a guest address of a
 * host registry node, whose name and records (retail +0x0C, +0x2C) are at host
 * +0x10 and +0x30 (BattleResourceNode), and its state stays the host pointer at
 * +0x50. The 0x29C battle state keeps retail layout: its node table (+0x154) is a
 * guest address, which the host view would move to +0x158.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Looks up the member (battle_character_find_by_id_or_first) and the mode its model name gives
 * (battle_name_classify_six_pairs). In mode 0, once (state flag 0x8000) and when the input allows it
 * (battle_state_flags_all_set_for_row), applies record 0x50 of the model's records to its node table
 * (ninja_node_arrays_hide_node), plays sound 6 and acknowledges the input.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_member_apply_model_records(int index_wide) {
    s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleMemberApplyModelRecordsObject* object;
    BattleState* state;
    s32 mode;

    object = battle_character_find_by_id_or_first(index);
    state = object->owner_24->state;
    mode = ((s32 (*)(void *))battle_name_classify_six_pairs)(((BattleResourceNode *)HOST(object->owner_24->ref.resource_node))->name_10);

    if ((s8)mode < 0) {
        return;
    }

    switch ((s8)mode) {
        default:
            return;
        case 0:
            if ((state->flags_50 & 0x8000) == 0 && battle_state_flags_all_set_for_row(0) != 0) {
                ninja_node_arrays_hide_node(((BattleResourceNode *)HOST(object->owner_24->ref.resource_node))->records_30,
                            HOST(state->model), 0x50);
                state->flags_50 |= 0x8000;
                ((void (*)(s32, s32, s32))sound_effect_play)(0, 3, 6);
                battle_state_flags_clear();
            }
    }
}

/* --- 0x8005CBA4: per-frame handler of the "REVIVE STOP" command task --- */

/*
 * Departure from the decomp: the command payload (allocated 0xC retail bytes by battle_command_revive_stop_start)
 * keeps retail layout, so its params word (+0x08, the resource entry's payload) is
 * a guest address, where the decomp's view put a host pointer at +0x08 that overran
 * the allocation.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Counts frames: from the params' start frame (+0x14) sets flag 0x100 of the battle
 * flags (battle_state +0x6C) until their end frame (+0x16), advancing the command
 * script (battle_command_task_abort_check) each frame; the task ends by decrementing the pending count.
 */

void battle_command_revive_stop_task(BattleCommandReviveStopTaskTask *task) {
    BattleCommandReviveStopTaskPayload *payload = task->payload_24;

    switch (task->state_19) {
    case 0:
        if (payload->count_04 >= ((BattleCommandReviveStopTaskResource *)HOST(payload->resource_08))->threshold_14) {
            battle_state.flags |= 0x100;
            task->state_19 = 1;
        }
        break;
    case 1:
        if (payload->count_04 >= ((BattleCommandReviveStopTaskResource *)HOST(payload->resource_08))->threshold_16) {
            battle_state.flags &= ~0x100u;
            task->state_19 = 0xFA;
        }
        break;
    case 0xF9:
        battle_state.flags &= ~0x100u;
        /* fall through */
    case 0xFA:
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    payload->count_04++;
    battle_command_task_abort_check(HOST(payload->resource_08), &task->state_19);
}
