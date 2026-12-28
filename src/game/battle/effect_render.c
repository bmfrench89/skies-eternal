/*
 * effect_render: an effect's render context and particle groups..
 */

#include "battle_object.h"
#include "task.h"
#include "battle_resource.h"
#include "guest.h"
#include "battle_globals.h"
#include "model_parts.h"   /* skies: a part shown by a scene */
#include "live_hooks.h"

typedef float f32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef unsigned short u16;
typedef signed short s16;
typedef signed int s32;
typedef signed char s8;
typedef double f64;

typedef struct {
    u32 flags_00;
    u32 flags_04;
    u32 flags_08;
    f32 value_0C;
} BattleEffectRenderContextInitState;

typedef struct {
    char pad0[0x154];
    GuestPtr field_154;
} BattleEffectAttachmentMatrixFreeInner;

typedef struct {
    char pad0[0x4C];
    BattleEffectAttachmentMatrixFreeInner *field_4C;
} BattleEffectAttachmentMatrixFreeMid;

typedef struct {
    char pad0[0x24];
    BattleEffectAttachmentMatrixFreeMid *field_24;
} BattleEffectAttachmentMatrixFreeObj;

typedef struct {
    char pad0[0x1C];
    f32 field_1C;
    f32 field_20;
    f32 field_24;
    char pad28[0x4];
    int field_2C;
    char pad30[0x1C];
    BattleEffectAttachmentMatrixFreeInner *field_4C;
} BattleEffectAttachmentMatrixCreateMid;

typedef struct {
    char pad0[0x24];
    BattleEffectAttachmentMatrixCreateMid *field_24;
} BattleEffectAttachmentMatrixCreateObj;

typedef struct BattleEffectKeyframeValueEntry {
    s16 value;
    s16 duration;
} BattleEffectKeyframeValueEntry;

typedef struct BattleParticleSpawnTrailingCopyInner {
    s16 field_00;
    s16 field_02;
    s16 field_04;
    char pad_06[0x0E];
    f32 field_14;
    f32 field_18;
    f32 field_1C;
    char pad_20[0x0C];
    f32 field_2C;
    f32 field_30;
    char pad_34[0x0C];
    u32 flags_40;
    char pad_44[0x05];
    u8 byte_49;
    char pad_4A[0x1A6];
} BattleParticleSpawnTrailingCopyInner;

typedef struct BattleParticleSpawnTrailingCopyPayload {
    char pad_00[0x4C];
    BattleParticleSpawnTrailingCopyInner *inner_4C;
} BattleParticleSpawnTrailingCopyPayload;

typedef struct BattleParticleSpawnTrailingCopyNode {
    char pad_00[0x24];
    BattleParticleSpawnTrailingCopyPayload *payload_24;
} BattleParticleSpawnTrailingCopyNode;

typedef struct Owner { u32 pad0; u32 count; } Owner;

typedef struct Color { u8 red; u8 green; u8 blue; u8 alpha; } Color;

typedef struct RenderState { u32 values[10]; } RenderState;

typedef struct EffectPacket {
    u32 header; Vec3f position; Vec3f direction;
    u32 field_1c; u32 field_20; u32 field_24;
    f32 lower; f32 upper; u32 resource; s16 count;
    u16 state_36; u32 state_38;
    Color colors[4]; void *owner;
} EffectPacket;

typedef struct Payload Payload;
typedef struct Task {
    char pad0[0x18];
    u8 flags;
    u8 state;
    char pad1a[0xA];
    struct Payload *payload;
} Task;

typedef struct Resource Resource;
typedef struct Payload {
    char pad0[8];
    GuestPtr owner;
    char pad0c[0x10];
    Vec3f position;
    char pad28[0x24];
    struct Resource *resource;
    s32 handle;
    s32 value;
} Payload;

typedef struct Callback {
    char pad0[6];
    s16 flags;
} Callback;

typedef struct Resource {
    s16 start, end, current, frame;
    GuestPtr owner; GuestPtr transform; f32 angle; u8 alpha, alpha_step; s16 index;
    f32 radius; u32 rotation[3]; Callback callback; s32 handle;
    u32 unknown34, flags, unknown3C; s16 divisor; u8 pad42[2]; Vec3f position;
    s16 selector; u8 pad52[4]; s16 count;
    f32 velocity, angle_step, acceleration, scale, scale_step, z, z_step;
    Vec3f degrees; u8 transforms[0x100]; s16 transform_start, transform_end;
} Resource;

typedef struct Config {
    u8 pad00[8]; u32 model; u8 pad0C[4]; u32 flags;
    s16 activation, start, duration, initial_flag, fade_duration, selector;
    Vec3f position; float speed; u8 pad30[0x14]; s16 interval;
} Config;

typedef struct State {
    s16 current, tick; GuestPtr handle; GuestPtr owner; float intensity;
    s16 angle; u8 pad12[2]; float value14; Vec3f position, velocity;
    s16 remaining; u8 pad32[2]; GuestPtr config;
} State;

typedef struct Snapshot { u8 bytes[0x4C]; } Snapshot;

typedef struct BattleHomingProjectileEmitterTaskPayload { Snapshot snapshot; State *state; u32 model; int marker; } BattleHomingProjectileEmitterTaskPayload;

typedef struct BattleHomingProjectileEmitterTaskTask { u8 pad00[0x18]; u8 flags, phase; u8 pad1A[0xA]; BattleHomingProjectileEmitterTaskPayload *payload; } BattleHomingProjectileEmitterTaskTask;

typedef struct BattleHomingProjectileSpriteTaskConfig {
    char pad0[8];
    u32 resource;
    char pad0C[4];
    u32 flags;
    char pad14[2];
    s16 start;
    s16 end;
    s16 initialFlag;
    s16 fadeDuration;
    s16 index;
    Vec3f position;
    f32 scale;
    f32 step;
    s16 threshold;
    s16 pad36;
    f32 limit;
    f32 initial;
    s16 lower;
    s16 upper;
    s16 pad44;
    s16 angleBase;
    char pad48[0xFE];
    s16 angleX;
    s16 angleY;
} BattleHomingProjectileSpriteTaskConfig;

typedef struct BattleHomingProjectileSpriteTaskPayload {
    u32 field0;
    u32 field4;
    GuestPtr field8;
    u32 fieldC;
    u32 field10;
    u32 field14;
    u32 field18;
    Vec3f position;
    f32 field28;
    f32 field2C;
    GuestPtr field30;
    f32 scale;
    f32 field38;
    f32 field3C;
    f32 field40;
    f32 field44;
    f32 field48;
    void *resource;
    u32 field50;
    s32 field54;
    f32 field58;
} BattleHomingProjectileSpriteTaskPayload;

typedef struct BattleHomingProjectileSpriteTaskResource {
    s16 current;
    s16 tick;
    GuestPtr handle;
    GuestPtr object;
    f32 intensity;
    s16 angle;
    s16 pad12;
    f32 value14;
    Vec3f position;
    Vec3f velocity;
    s16 value30;
    GuestPtr config;
} BattleHomingProjectileSpriteTaskResource;

typedef struct BattleHomingProjectileSpriteTaskTask {
    char pad0[0x18];
    u8 flags;
    u8 state;
    char pad1A[0x0A];
    BattleHomingProjectileSpriteTaskPayload *payload;
} BattleHomingProjectileSpriteTaskTask;

typedef struct BattleProjectileSpawnerTaskAngles {
    u32 x;
    u32 y;
    u32 z;
} BattleProjectileSpawnerTaskAngles;

typedef struct BattleProjectileSpawnerTaskRecord {
    u32 words[4];
} BattleProjectileSpawnerTaskRecord;

typedef struct BattleProjectileSpawnerTaskResource {
    s16 current;
    s16 tick;
    char pad4[4];
    GuestPtr handle;
    GuestPtr source;
    BattleProjectileSpawnerTaskRecord record;
    u32 flags;
    s16 start;
    s16 end;
    s16 value;
    s16 step;
    s16 value2;
    s16 index;
    Vec3f position;
    Vec3f angles;
    float scale;
    Vec3f vector4C;
    Vec3f source58;
    s16 value64;
    s16 value66;
    Vec3f source68;
    s16 value74;
    s16 value76;
    float scale78;
    s16 value7C;
    s16 value7E;
    s16 value80;
    s16 value82;
    s16 divisor84;
    s16 value86;
    s16 value88;
} BattleProjectileSpawnerTaskResource;

typedef struct BattleProjectileSpawnerTaskChild {
    char pad0[4];
    GuestPtr handle;
    char pad8[0x14];
    BattleProjectileSpawnerTaskRecord record;
    u32 flags2C;
    char pad30[2];
    s16 value32;
    char pad34[2];
    s16 value36;
    s16 value38;
    s16 value3A;
    Vec3f vector3C;
    float value48;
    float value4C;
    float value50;
    float value54;
    float value58;
    float value5C;
    Vec3f vector60;
    Vec3f vector6C;
    s16 value78;
    s16 value7A;
    Vec3f vector7C;
    char pad88[0x10];
    s16 value98;
    s16 value9A;
    float value9C;
    s16 valueA0;
    s16 valueA2;
    s16 valueA4;
    s16 valueA6;
    s16 valueA8;
    s16 valueAA;
} BattleProjectileSpawnerTaskChild;

typedef struct BattleProjectileSpawnerTaskSnapshot {
    char bytes[0x4C];
} BattleProjectileSpawnerTaskSnapshot;

typedef struct BattleProjectileSpawnerTaskPayload {
    BattleProjectileSpawnerTaskSnapshot snapshot;
    BattleProjectileSpawnerTaskResource *resource;
    u32 handle;
    int handleStatus;
} BattleProjectileSpawnerTaskPayload;

typedef struct BattleProjectileSpawnerTaskOutputPayload {
    BattleProjectileSpawnerTaskSnapshot snapshot;
    BattleProjectileSpawnerTaskChild *child;
} BattleProjectileSpawnerTaskOutputPayload;

typedef struct BattleProjectileSpawnerTaskTask {
    char pad0[0x18];
    u8 flags;
    u8 state;
    char pad1A[0x0A];
    BattleProjectileSpawnerTaskPayload *payload;
} BattleProjectileSpawnerTaskTask;

typedef struct BattleProjectileSpawnerTaskNode {
    char pad0[0x24];
    BattleProjectileSpawnerTaskOutputPayload *payload;
} BattleProjectileSpawnerTaskNode;

typedef struct {
    u32 pad_00;
    u32 count_04;
} BattleModelProjectileTaskAuxiliary;

typedef struct BattleModelProjectileTaskState BattleModelProjectileTaskState;
typedef struct {
    GuestPtr object_00;
    GuestPtr context_04;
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
    BattleModelProjectileTaskState *state_4C;
    u32 resource_50;
    int marker_54;
} BattleModelProjectileTaskPayload;

typedef struct {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleModelProjectileTaskPayload *payload_24;
} BattleModelProjectileTaskTask;

typedef struct BattleModelProjectileTaskState {
    s16 frame_00;
    s16 count_02;
    GuestPtr context_04;
    GuestPtr value_08;
    GuestPtr allocated_0C;
    float progress_10;
    float phase_14;
    GuestPtr handle_18;
    u8 callback_1C[8];
    u32 resource_24;
    u8 pad_28[4];
    u32 flags_2C;
    s16 start_30;
    s16 end_32;
    s16 active_34;
    s16 fade_in_36;
    s16 fade_out_38;
    s16 parameter_3A;
    Vec3f vector_3C;
    Vec3f initial_48;
    Vec3f velocity_54;
    Vec3f word_delta_60;
    Vec3f vector_delta_6C;
    s16 vector_start_78;
    s16 vector_count_7A;
    u8 callback_7C[0x18];
    s16 second_start_94;
    s16 second_count_96;
    s16 pair_98[2];
    float phase_step_9C;
    s16 word_start_A0;
    s16 word_end_A2;
    s16 active_end_A4;
    s16 active_reset_A6;
    s16 interval_A8;
    u8 pad_AA[2];
} BattleModelProjectileTaskState;

typedef struct {
    u32 words[10];
} RenderContext;

typedef SkiesTask BattleParticleGroupSpawnTwoLevelTask;

typedef struct {
    s16 count_00;
    char pad02[0x2];
    GuestPtr owner_04;
    char pad08[0x84];
    GuestPtr table_8C;
} BattleParticleGroupSpawnTwoLevelResource;

typedef struct BattleParticleGroupSpawnTwoLevelTable {
    char pad00[6];
    s16 flags_06;
    u32 magic_08;
    char pad0C[0x08];
    s16 start_14;
    s16 span_16;
    s16 offset_18;
    s16 pad_1A;
    s16 stride_1C;
    s16 angle_1E;
    f32 value_20;
    f32 value_24;
    f32 value_28;
    f32 value_2C;
    f32 value_30;
    f32 value_34;
    f32 value_38;
    s16 value_3C;
    char pad3E[0x104];
    s16 limit_142;
    f32 scale_144;
    f32 scale_148;
    f32 scale_14C;
    f32 scale_150;
    f32 lower_154;
    f32 upper_158;
} BattleParticleGroupSpawnTwoLevelTable;

typedef struct {
    BattleProjectileSpawnerTaskSnapshot copy;
    BattleParticleGroupSpawnTwoLevelResource *resource_4C;
} BattleParticleGroupSpawnTwoLevelObject;

typedef struct {
    char pad00[0x4];
    GuestPtr owner_04;
    char pad08[0x8];
    f32 angle_10;
    f32 phase_14;
    char pad18[0x08];
    GuestPtr table_20;
    s16 index_24;
    s16 start_26;
    s16 end_28;
    f32 x_2C;
    f32 y_30;
    f32 z_34;
    f32 scale_38;
    f32 scale_3C;
} BattleParticleGroupSpawnTwoLevelChild;

typedef struct {
    BattleProjectileSpawnerTaskSnapshot copy;
    BattleParticleGroupSpawnTwoLevelChild *child_4C;
} BattleParticleGroupSpawnTwoLevelPayload;

typedef struct {
    char pad00[0x24];
    BattleParticleGroupSpawnTwoLevelPayload *payload_24;
} BattleParticleGroupSpawnTwoLevelNode;

typedef enum BattleDriftingSpriteTaskResource {
    BATTLE_DRIFTING_SPRITE_TASK_RESOURCE_19729 = 0x19729
} BattleDriftingSpriteTaskResource;

typedef struct BattleDriftingSpriteTaskObject {
    char pad0[0x1C];
    f32 value1C;
    f32 value20;
    f32 value24;
    char pad28[0xC];
    f32 value34;
    char pad38[0x2C];
} BattleDriftingSpriteTaskObject;

typedef struct BattleDriftingSpriteTaskConfig {
    char pad0[0x6];
    s16 resourceFlags06;
    BattleDriftingSpriteTaskResource resource;
    char padC[4];
    u32 flags;
    char pad14[6];
    s16 divisor;
    char pad1C[4];
    f32 value20;
    f32 value24;
    f32 value28;
    f32 value2C;
    char pad30[0xE];
    s16 effectTable3E[0x80];
    s16 value13E;
    s16 value140;
    char pad142[0x1A];
    s16 value15C;
    char pad15E[2];
    Vec3f vector160;
} BattleDriftingSpriteTaskConfig;

typedef struct BattleDriftingSpriteTaskState {
    s16 current;
    s16 tick;
    GuestPtr angleContext;
    char pad8[4];
    u8 count;
    u8 divisor;
    char padE[2];
    f32 value10;
    f32 value14;
    s16 result18;
    char pad1A[6];
    GuestPtr config20;
    s16 frame24;
    s16 end26;
    s16 threshold28;
    char pad2A[2];
    f32 offset2C;
    f32 offset30;
    f32 value34;
    f32 value38;
    f32 step3C;
    s16 value40;
    char pad42[2];
    f32 value44;
} BattleDriftingSpriteTaskState;

typedef struct BattleDriftingSpriteTaskPayload {
    char pad0[0x1C];
    f32 value1C;
    f32 value20;
    f32 value24;
    char pad28[0xC];
    f32 value34;
    char pad38[0x14];
    BattleDriftingSpriteTaskState *state4C;
    u32 resource50;
    s32 resource54;
} BattleDriftingSpriteTaskPayload;

typedef struct BattleDriftingSpriteTaskTask {
    char pad0[0x18];
    u8 flags;
    u8 state;
    char pad1A[0xA];
    BattleDriftingSpriteTaskPayload *payload24;
} BattleDriftingSpriteTaskTask;

typedef struct ControlledObject {
    u8 pad_00[0x04];
    u8 status_04;
    u8 pad_05[0x13];
    s16 value_18;
    u8 pad_1A[0x36];
    u32 transition_flags_50;
    u8 pad_54[0x06];
    u8 status_5A;
    u8 pad_5B[0x91];
    u32 flags_EC;
} ControlledObject;

typedef struct NestedPayload {
    u8 pad_00[0x4C];
    ControlledObject *object_4C;
} NestedPayload;

typedef struct BattleCommandSetCommandTaskPayload {
    u8 pad_00[2];
    s16 argument_02;
    s16 argument_04;
    s16 status_06;
    GuestPtr owner_08;
    GuestPtr handle_0C;
    u8 copied_config_10[0x06];
    s16 sync_flags_16;
    u8 pad_18[0x08];
    u32 options_20;
    s16 countdown_24;
    s16 value_26;
    u8 pad_28[0x04];
} BattleCommandSetCommandTaskPayload;

typedef struct BattleCommandSetCommandTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandSetCommandTaskPayload *payload_24;
} BattleCommandSetCommandTaskTask;

typedef struct BattleParticleBurstEmitterTaskSnapshot {
    u8 pad_00[0x08];
    u32 field_08;
    u8 pad_0C[0x10];
    Vec3f position_1C;
    u8 pad_28[0x24];
} BattleParticleBurstEmitterTaskSnapshot;

typedef struct Emitter {
    s16 current_00;
    s16 tick_02;
    GuestPtr owner_04;
    GuestPtr transform_08;
    Vec3f position_0C;
    Vec3f direction_18;
    u8 mode_24;
    u8 pad_25[3];
    BattleProjectileSpawnerTaskRecord callback_28;
    u32 flags_38;
    s16 end_3C;
    s16 child_value_3E;
    s16 child_index_40;
    u8 pad_42[2];
    Vec3f velocity_44;
    Vec3f base_50;
    s16 spawn_count_5C;
    s16 random_delay_5E;
    s16 effect_axis_60;
    u8 pad_62[2];
    f32 phase_divisor_64;
    f32 effect_amount_68;
    f32 child_value_6C;
    Vec3f direction_scale_70;
    Vec3f child_motion_7C;
    u8 child_blob_88[0x100];
    s16 blob_tail_188;
    s16 blob_tail_18A;
} Emitter;

typedef struct BattleParticleBurstEmitterTaskPayload {
    BattleParticleBurstEmitterTaskSnapshot snapshot_00;
    Emitter *emitter_4C;
    u32 registered_50;
    s32 status_54;
} BattleParticleBurstEmitterTaskPayload;

typedef struct BattleParticleBurstEmitterTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleParticleBurstEmitterTaskPayload *payload_24;
} BattleParticleBurstEmitterTaskTask;

typedef struct ChildState {
    s16 current_00;
    s16 delay_02;
    s16 end_04;
    u8 pad_06[2];
    Vec3f position_08;
    Vec3f direction_14;
    Vec3f pad_vector_20;
    f32 motion_2C;
    f32 scale_30;
    f32 initial_34;
    u32 snapshot_field_38;
    u8 pad_3C[4];
    u32 flags_40;
    u32 context_flags_44;
    u8 phase_48;
    u8 phase_limit_49;
    s16 pad_4A;
    s16 child_value_4C;
    u8 pad_4E[2];
    f32 value_50;
    u8 pad_54[0x44];
    f32 effect_x_98;
    f32 effect_y_9C;
    f32 effect_z_A0;
    u8 pad_A4[0x30];
    u8 blob_D4[0x100];
    s16 blob_tail_1D4;
    s16 blob_tail_1D6;
    u8 pad_1D8[4];
    u32 helper_1DC;
    BattleProjectileSpawnerTaskRecord callback_1E0;
} ChildState;

typedef struct ChildPayload {
    BattleParticleBurstEmitterTaskSnapshot snapshot_00;
    ChildState *state_4C;
    u32 resource_50;
    s32 status_54;
} ChildPayload;

typedef struct ChildTask {
    u8 pad_00[0x24];
    ChildPayload *payload_24;
} ChildTask;

typedef struct {
    char pad0[0x6];
    s16 flags;
} BattleFallingModelPieceTaskCallback;

typedef struct {
    s16 current;
    s16 start;
    s16 end;
    char pad6[2];
    f32 value8;
    f32 valueC;
    f32 value10;
    f32 value14;
    f32 value18;
    f32 value1C;
    f32 value20;
    f32 value24;
    f32 value28;
    f32 step2C;
    f32 scale30;
    char pad34[4];
    GuestPtr resource38;
    char pad3C[4];
    u32 flags40;
    u8 phase44;
    u8 phaseLimit45;
    s16 bounce46;
    s16 bounceLimit48;
    char pad4A[2];
    u32 effect4C;
    GuestPtr object50;
    char pad54[0x78];
    s16 tickCC;
    char padCE[2];
    s32 resourceD0;
    s32 enabledD4;
    BattleFallingModelPieceTaskCallback callbackD8;
} BattleFallingModelPieceTaskState;

typedef struct BattleFallingModelPieceTaskPayload BattleFallingModelPieceTaskPayload;
typedef struct {
    char pad0[0x18];
    u8 flags;
    u8 state;
    char pad1A[0xA];
    struct BattleFallingModelPieceTaskPayload *payload;
} BattleFallingModelPieceTaskTask;

typedef struct BattleFallingModelPieceTaskPayload {
    char pad0[0x20];
    Vec3f vector20;
    char pad2C[0x20];
    BattleFallingModelPieceTaskState *state4C;
    s32 resource50;
    s32 resource54;
} BattleFallingModelPieceTaskPayload;

typedef struct {
    char pad0[0x18];
    Vec3f position18;
    char pad24[0xC];
    f32 output30;
    f32 output34;
    f32 output38;
} BattleFallingModelPieceTaskObject;

typedef struct Particle {
    s16 current;
    s16 start;
    s16 end;
    char pad6[2];
    Vec3f position8;
    Vec3f base14;
    Vec3f velocity20;
    f32 step2C;
    f32 scale30;
    f32 size34;
    GuestPtr owner38;
    s16 index3C;
    char pad3E[2];
    u32 flags40;
    u32 flags44;
    u8 alpha48;
    u8 alphaStep49;
    s16 bounce4A;
    s16 bounceLimit4C;
    char pad4E[6];
    f32 effect54;
    GuestPtr object58;
    char pad5C[0x178];
    s16 first1D4;
    s16 last1D6;
    s16 tick1D8;
    char pad1DA[2];
    s32 resource1DC;
    Callback callback1E0;
} Particle;

typedef struct BattleFallingParticleTaskPayload {
    char pad0[8];
    GuestPtr resource8;
    char padC[0x14];
    Vec3f vector20;
    char pad2C[0x20];
    Particle *particle;
    s32 handle;
    s32 value;
} BattleFallingParticleTaskPayload;

typedef struct BattleFallingParticleTaskTask {
    char pad0[0x18];
    u8 flags;
    u8 state;
    char pad1A[0xA];
    BattleFallingParticleTaskPayload *payload;
} BattleFallingParticleTaskTask;

typedef struct Object {
    char pad0[0x18];
    Vec3f position18;
} Object;

typedef struct BattleAnimatedSpriteRingTaskResource {
    s16 current;
    u16 pad02;
    GuestPtr context;
    GuestPtr transform;
    f32 base;
    u8 alpha;
    u8 alpha_step;
    s16 index;
    f32 elevation;
    u32 rotation[3];
    Callback callback;
    s32 handle;
    u32 pad30;
    u32 flags;
    s16 start;
    s16 end;
    s16 divisor;
    u16 pad3e;
    Vec3f position;
    s16 transform_index;
    u16 pad4e;
    u16 pad50;
    s16 count;
    f32 y_velocity;
    f32 base_step;
    f32 y_accel;
    f32 scale;
    f32 scale_step;
    f32 variation;
    f32 variation_step;
    Vec3f degrees;
} BattleAnimatedSpriteRingTaskResource;

typedef struct BattleAnimatedSpriteRingTaskPayload {
    char pad0[8];
    GuestPtr owner;
    char pad0c[0x10];
    Vec3f position;
    char pad28[0x24];
    struct BattleAnimatedSpriteRingTaskResource *resource;
    s32 handle;
    s32 value;
} BattleAnimatedSpriteRingTaskPayload;

typedef struct BattleAnimatedSpriteRingTaskTask {
    char pad0[0x18];
    u8 flags;
    u8 state;
    char pad1a[0xA];
    struct BattleAnimatedSpriteRingTaskPayload *payload;
} BattleAnimatedSpriteRingTaskTask;

typedef struct BattleRisingSpriteRingTaskResource {
    s16 current;
    char pad2[2];
    GuestPtr transform;
    f32 base;
    u8 alpha;
    u8 alpha_step;
    s16 index;
    Callback callback;
    s32 handle;
    char pad1c[4];
    u32 flags;
    s16 start;
    s16 end;
    s16 divisor;
    Vec3f position;
    char pad3c[4];
    s16 count;
    char pad3e[2];
    f32 y_velocity;
    f32 base_step;
    f32 y_accel;
    f32 scale;
    f32 variation;
} BattleRisingSpriteRingTaskResource;

typedef struct BattleRisingSpriteRingTaskPayload {
    char pad0[8];
    GuestPtr owner;
    char pad0c[0x10];
    Vec3f position;
    char pad28[0x24];
    struct BattleRisingSpriteRingTaskResource *resource;
    s32 handle;
    s32 value;
} BattleRisingSpriteRingTaskPayload;

typedef struct BattleRisingSpriteRingTaskTask {
    char pad0[0x18];
    u8 flags;
    u8 state;
    char pad1a[0xA];
    struct BattleRisingSpriteRingTaskPayload *payload;
} BattleRisingSpriteRingTaskTask;

typedef struct PayloadObject {
    char pad_00[4];
    u32 limit;
} PayloadObject;

typedef struct BattleDriftingAnimatedSpriteTaskPayload {
    u32 field_00;
    u32 field_04;
    GuestPtr field_08;
    u8 field_0c;
    u8 field_0d;
    char pad_0e[2];
    u32 field_10;
    u32 field_14;
    u32 field_18;
    Vec3f position;
    u32 field_28;
    u32 field_2c;
    GuestPtr field_30;
    f32 scale;
    char pad_38[0x14];
    void *state;
    u32 handle;
    s32 handle_status;
} BattleDriftingAnimatedSpriteTaskPayload;

typedef struct BattleDriftingAnimatedSpriteTaskTask {
    char pad_00[0x18];
    u8 flags;
    u8 state;
    char pad_1a[0xa];
    BattleDriftingAnimatedSpriteTaskPayload *payload;
} BattleDriftingAnimatedSpriteTaskTask;

typedef struct ObjectLeaf {
    char pad_00[0x154];
    GuestPtr field_154;
} ObjectLeaf;

typedef struct ObjectMid {
    char pad_00[0x4c];
    ObjectLeaf *field_4c;
} ObjectMid;

typedef struct BattleDriftingAnimatedSpriteTaskObject {
    char pad_00[0x24];
    ObjectMid *field_24;
} BattleDriftingAnimatedSpriteTaskObject;

typedef struct BattleDriftingAnimatedSpriteTaskState {
    s16 current;
    char pad_02[2];
    GuestPtr object;
    GuestPtr handle;
    u8 alpha;
    u8 alpha_step;
    char pad_0e[0xe];
    s16 count;
    char pad_1e[2];
    char pad_20[8];
    u32 resource;
    char pad_2c[4];
    u32 flags;
    s16 end;
    s16 delay;
    s16 divisor;
    s16 index;
    Vec3f position;
    char pad_48[4];
    f32 scale;
    f32 velocity_x;
    f32 velocity_y;
    f32 velocity_z;
    f32 timer;
    f32 limit;
    f32 step;
    s16 frame;
    s16 frame_limit;
} BattleDriftingAnimatedSpriteTaskState;

typedef struct BattleAttachedEffectModelTaskState BattleAttachedEffectModelTaskState;
typedef struct {
    GuestPtr object_00;
    GuestPtr context_04;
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
    BattleAttachedEffectModelTaskState *state_4C;
    u32 resource_50;
    int marker_54;
} BattleAttachedEffectModelTaskPayload;

typedef struct {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleAttachedEffectModelTaskPayload *payload_24;
} BattleAttachedEffectModelTaskTask;

typedef struct BattleAttachedEffectModelTaskState {
    s16 frame_00;
    s16 count_02;
    GuestPtr context_04;
    GuestPtr value_08;
    float progress_0C;
    s16 computed_10;
    u8 pad_12[2];
    float phase_14;
    GuestPtr handle_18;
    u8 callback_1C[8];
    u32 resource_24;
    u8 pad_28[4];
    u32 flags_2C;
    u16 control_flags_30;
    s16 start_32;
    s16 end_34;
    s16 active_36;
    s16 fade_in_38;
    s16 fade_out_3A;
    s16 parameter_3C;
    u8 pad_3E[2];
    Vec3f vector_40;
    Vec3f initial_4C;
    u8 transform_58[0x100];
    s16 transform_start_158;
    s16 transform_end_15A;
    Vec3f velocity_15C;
    Vec3f word_delta_168;
    Vec3f vector_delta_174;
    s16 vector_start_180;
    s16 vector_count_182;
    u8 callback_184[0x0C];
    s16 pair_190[2];
    float phase_step_194;
    s16 word_start_198;
    s16 word_end_19A;
    s16 render_value_19C;
    u8 pad_19E[2];
    u8 special_parameters_1A0[0x0C];
    float special_amount_1AC;
    s16 special_value_1B0;
    s16 special_value_1B2;
    s16 active_end_1B4;
    s16 active_reset_1B6;
    s16 periodic_1B8;
    u8 pad_1BA[2];
    int lazy_handle_1BC;
} BattleAttachedEffectModelTaskState;

typedef struct BattleCommandEffectModelTaskState BattleCommandEffectModelTaskState;
typedef struct {
    GuestPtr object_00;
    GuestPtr context_04;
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
    BattleCommandEffectModelTaskState *state_4C;
    u32 resource_50;
    int marker_54;
} BattleCommandEffectModelTaskPayload;

typedef struct {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandEffectModelTaskPayload *payload_24;
} BattleCommandEffectModelTaskTask;

typedef struct BattleCommandEffectModelTaskState {
    s16 frame_00;
    s16 count_02;
    GuestPtr context_04;
    GuestPtr value_08;
    float progress_0C;
    s16 computed_10;
    u8 pad_12[2];
    float phase_14;
    GuestPtr handle_18;
    u8 callback_1C[8];
    u32 resource_24;
    u8 pad_28[4];
    u32 flags_2C;
    s16 start_30;
    s16 end_32;
    s16 active_34;
    s16 fade_in_36;
    s16 fade_out_38;
    s16 parameter_3A;
    Vec3f vector_3C;
    Vec3f initial_48;
    u8 transform_54[0x100];
    s16 transform_start_154;
    s16 transform_end_156;
    Vec3f velocity_158;
    Vec3f word_delta_164;
    Vec3f vector_delta_170;
    s16 vector_start_17C;
    s16 vector_count_17E;
    u8 callback_180[0x0C];
    Vec3f second_delta_18C;
    s16 second_start_198;
    s16 second_count_19A;
    s16 pair_19C[2];
    float phase_step_1A0;
    s16 word_start_1A4;
    s16 word_end_1A6;
    s16 render_value_1A8;
    s16 special_frame_1AA;
    u8 special_parameters_1AC[0x0C];
    float special_amount_1B8;
    s16 special_value_1BC;
    s16 special_value_1BE;
    s16 active_end_1C0;
    s16 active_reset_1C2;
} BattleCommandEffectModelTaskState;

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
} BattleConfiguredEffectModelTaskOwner;

typedef struct BattleAttachedEffectTaskState BattleAttachedEffectTaskState;
typedef struct {
    GuestPtr object_00;
    GuestPtr context_04;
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
} BattleConfiguredEffectModelTaskPayload;

typedef struct {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleConfiguredEffectModelTaskPayload *payload_24;
} BattleConfiguredEffectModelTaskTask;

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

_Static_assert(__builtin_offsetof(BattleEffectAttachmentMatrixFreeInner, field_154) == 0x154, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleEffectAttachmentMatrixFreeMid, field_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleEffectAttachmentMatrixFreeObj, field_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleEffectAttachmentMatrixCreateMid, field_2C) == 0x2C, "the rotation word is retail +0x2C");
_Static_assert(__builtin_offsetof(BattleEffectAttachmentMatrixCreateMid, field_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleEffectAttachmentMatrixCreateObj, field_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleParticleSpawnTrailingCopyInner) == 0x1F0, "the particle keeps its retail 0x1F0 bytes");
_Static_assert(__builtin_offsetof(BattleParticleSpawnTrailingCopyPayload, inner_4C) == 0x50, "the particle is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleParticleSpawnTrailingCopyNode, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(EffectPacket, count) == 0x34, "battle_draw_camera_facing_quad's packet: count at +0x34");
_Static_assert(__builtin_offsetof(Payload, position) == 0x1C, "retail +0x1C of the model reference");
_Static_assert(__builtin_offsetof(Payload, resource) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(Payload, handle) == 0x58, "the retail tail is at host +0x58");
_Static_assert(__builtin_offsetof(Resource, handle) == 0x30, "the work record keeps retail offsets");
_Static_assert(__builtin_offsetof(Resource, position) == 0x44, "retail +0x44");
_Static_assert(sizeof(Resource) == 0x184, "the work record is 0x184 retail bytes");
_Static_assert(__builtin_offsetof(Task, payload) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(State) == 0x38, "the work record is 0x38 retail bytes");
_Static_assert(__builtin_offsetof(State, config) == 0x34, "the work record keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleHomingProjectileEmitterTaskPayload, state) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleHomingProjectileEmitterTaskPayload, model) == 0x58, "the retail tail is at host +0x58");
_Static_assert(__builtin_offsetof(struct BattleHomingProjectileEmitterTaskTask, payload) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleHomingProjectileSpriteTaskPayload, position) == 0x1C, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleHomingProjectileSpriteTaskPayload, scale) == 0x34, "retail +0x34");
_Static_assert(__builtin_offsetof(BattleHomingProjectileSpriteTaskPayload, resource) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleHomingProjectileSpriteTaskPayload, field50) == 0x58, "the retail tail is at host +0x58");
_Static_assert(sizeof(BattleHomingProjectileSpriteTaskResource) == 0x38, "the work record is 0x38 retail bytes (battle_homing_projectile_emitter_task)");
_Static_assert(__builtin_offsetof(BattleHomingProjectileSpriteTaskResource, position) == 0x18, "the work record keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleHomingProjectileSpriteTaskTask, payload) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleProjectileSpawnerTaskResource) == 0x8C, "the work record is 0x8C retail bytes");
_Static_assert(__builtin_offsetof(BattleProjectileSpawnerTaskResource, record) == 0x10, "the work record keeps retail offsets");
_Static_assert(sizeof(BattleProjectileSpawnerTaskChild) == 0xAC, "the projectile record is 0xAC retail bytes");
_Static_assert(__builtin_offsetof(BattleProjectileSpawnerTaskChild, record) == 0x1C, "the projectile record keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleProjectileSpawnerTaskPayload, resource) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleProjectileSpawnerTaskPayload, handle) == 0x58, "the retail tail is at host +0x58");
_Static_assert(__builtin_offsetof(BattleProjectileSpawnerTaskOutputPayload, child) == 0x50, "the projectile record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleProjectileSpawnerTaskTask, payload) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleProjectileSpawnerTaskNode, payload) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleModelProjectileTaskPayload, vector_1C) == 0x1C, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleModelProjectileTaskPayload, output_44) == 0x44, "retail +0x44");
_Static_assert(__builtin_offsetof(BattleModelProjectileTaskPayload, state_4C) == 0x50, "the record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleModelProjectileTaskPayload, resource_50) == 0x58, "the retail tail is at host +0x58");
_Static_assert(__builtin_offsetof(BattleModelProjectileTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(struct BattleModelProjectileTaskState, resource_24) == 0x24, "the record keeps retail offsets");
_Static_assert(__builtin_offsetof(struct BattleModelProjectileTaskState, callback_7C) == 0x7C, "retail +0x7C");
_Static_assert(sizeof(struct BattleModelProjectileTaskState) == 0xAC, "the record is 0xAC retail bytes");
_Static_assert(__builtin_offsetof(BattleParticleGroupSpawnTwoLevelChild, scale_3C) == 0x3C && sizeof(BattleParticleGroupSpawnTwoLevelChild) <= 0x48,
               "the child keeps its retail offsets within its 0x48 bytes");
_Static_assert(__builtin_offsetof(BattleParticleGroupSpawnTwoLevelResource, table_8C) == 0x8C, "the table is retail +0x8C");
_Static_assert(__builtin_offsetof(BattleParticleGroupSpawnTwoLevelPayload, child_4C) == __builtin_offsetof(BattleObject, state),
               "the child pointer is where a battle object's state is");
_Static_assert(__builtin_offsetof(BattleParticleGroupSpawnTwoLevelNode, payload_24) == __builtin_offsetof(SkiesTask, slots),
               "a child task's slot 0 is at host +0x28");
_Static_assert(sizeof(BattleDriftingSpriteTaskState) == 0x48, "the work record is 0x48 retail bytes");
_Static_assert(__builtin_offsetof(BattleDriftingSpriteTaskState, config20) == 0x20, "the work record keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleDriftingSpriteTaskPayload, state4C) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleDriftingSpriteTaskPayload, resource50) == 0x58, "the retail tail is at host +0x58");
_Static_assert(__builtin_offsetof(BattleDriftingSpriteTaskTask, payload24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleCommandSetCommandTaskPayload) == 0x2C, "battle_command_set_command_start allocates the payload at 0x2C retail bytes");
_Static_assert(__builtin_offsetof(ControlledObject, flags_EC) == 0xEC, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(NestedPayload, object_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCommandSetCommandTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleParticleBurstEmitterTaskSnapshot) == 0x4C, "the model snapshot keeps retail layout");
_Static_assert(__builtin_offsetof(BattleParticleBurstEmitterTaskPayload, emitter_4C) == 0x50, "the emitter is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleParticleBurstEmitterTaskPayload, registered_50) == 0x58, "the retail tail is at host +0x58");
_Static_assert(__builtin_offsetof(ChildPayload, resource_50) == 0x58, "the retail tail is at host +0x58");
_Static_assert(__builtin_offsetof(Emitter, position_0C) == 0x0C, "the emitter keeps retail offsets");
_Static_assert(sizeof(Emitter) == 0x18C, "the emitter is 0x18C retail bytes");
_Static_assert(sizeof(ChildState) == 0x1F0, "the particle is allocated at 0x1F0 retail bytes");
_Static_assert(__builtin_offsetof(BattleParticleBurstEmitterTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(ChildTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleFallingModelPieceTaskState) == 0xE0, "the work record is 0xE0 retail bytes");
_Static_assert(__builtin_offsetof(BattleFallingModelPieceTaskState, object50) == 0x50, "the work record keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleFallingModelPieceTaskState, resourceD0) == 0xD0, "retail +0xD0");
_Static_assert(__builtin_offsetof(BattleFallingModelPieceTaskPayload, state4C) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleFallingModelPieceTaskPayload, resource50) == 0x58, "the retail tail is at host +0x58");
_Static_assert(__builtin_offsetof(BattleFallingModelPieceTaskTask, payload) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(Particle, object58) == 0x58, "the particle keeps retail offsets");
_Static_assert(__builtin_offsetof(Particle, first1D4) == 0x1D4, "retail +0x1D4");
_Static_assert(sizeof(Particle) == 0x1E8, "the particle is 0x1E8 retail bytes");
_Static_assert(__builtin_offsetof(BattleFallingParticleTaskPayload, vector20) == 0x20, "retail +0x20 of the model reference");
_Static_assert(__builtin_offsetof(BattleFallingParticleTaskPayload, particle) == 0x50, "the particle is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleFallingParticleTaskPayload, handle) == 0x58, "the retail tail is at host +0x58");
_Static_assert(__builtin_offsetof(BattleFallingParticleTaskTask, payload) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleAnimatedSpriteRingTaskPayload, position) == 0x1C, "retail +0x1C of the model reference");
_Static_assert(__builtin_offsetof(BattleAnimatedSpriteRingTaskPayload, resource) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleAnimatedSpriteRingTaskPayload, handle) == 0x58, "the retail tail is at host +0x58");
_Static_assert(__builtin_offsetof(BattleAnimatedSpriteRingTaskResource, handle) == 0x2C, "the work record keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleAnimatedSpriteRingTaskResource, position) == 0x40, "retail +0x40");
_Static_assert(sizeof(BattleAnimatedSpriteRingTaskResource) == 0x7C, "the work record is 0x7C retail bytes");
_Static_assert(__builtin_offsetof(BattleAnimatedSpriteRingTaskTask, payload) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleRisingSpriteRingTaskPayload, position) == 0x1C, "retail +0x1C of the model reference");
_Static_assert(__builtin_offsetof(BattleRisingSpriteRingTaskPayload, resource) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleRisingSpriteRingTaskPayload, handle) == 0x58, "the retail tail is at host +0x58");
_Static_assert(__builtin_offsetof(BattleRisingSpriteRingTaskResource, handle) == 0x18, "the work record keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleRisingSpriteRingTaskResource, position) == 0x2C, "retail +0x2C");
_Static_assert(sizeof(BattleRisingSpriteRingTaskResource) == 0x54, "the work record is 0x54 retail bytes");
_Static_assert(__builtin_offsetof(BattleRisingSpriteRingTaskTask, payload) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleDriftingAnimatedSpriteTaskPayload, position) == 0x1C, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleDriftingAnimatedSpriteTaskPayload, scale) == 0x34, "retail +0x34");
_Static_assert(__builtin_offsetof(BattleDriftingAnimatedSpriteTaskPayload, state) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleDriftingAnimatedSpriteTaskPayload, handle) == 0x58, "the retail tail is at host +0x58");
_Static_assert(__builtin_offsetof(BattleDriftingAnimatedSpriteTaskTask, payload) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(ObjectMid, field_4c) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleDriftingAnimatedSpriteTaskState, resource) == 0x28, "the work record keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleDriftingAnimatedSpriteTaskState, position) == 0x3C, "retail +0x3C");
_Static_assert(sizeof(BattleDriftingAnimatedSpriteTaskState) == 0x6C, "the work record is 0x6C retail bytes");
_Static_assert(__builtin_offsetof(BattleAttachedEffectModelTaskPayload, vector_1C) == 0x1C, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleAttachedEffectModelTaskPayload, output_44) == 0x44, "retail +0x44");
_Static_assert(__builtin_offsetof(BattleAttachedEffectModelTaskPayload, state_4C) == 0x50, "the record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleAttachedEffectModelTaskPayload, resource_50) == 0x58, "the retail tail is at host +0x58");
_Static_assert(__builtin_offsetof(BattleAttachedEffectModelTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(struct BattleAttachedEffectModelTaskState, resource_24) == 0x24, "the record keeps retail offsets");
_Static_assert(__builtin_offsetof(struct BattleAttachedEffectModelTaskState, transform_58) == 0x58, "retail +0x58");
_Static_assert(__builtin_offsetof(struct BattleAttachedEffectModelTaskState, special_parameters_1A0) == 0x1A0, "retail +0x1A0");
_Static_assert(sizeof(struct BattleAttachedEffectModelTaskState) == 0x1C0, "the record is 0x1C0 retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandEffectModelTaskPayload, vector_1C) == 0x1C, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCommandEffectModelTaskPayload, output_44) == 0x44, "retail +0x44");
_Static_assert(__builtin_offsetof(BattleCommandEffectModelTaskPayload, state_4C) == 0x50, "the record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCommandEffectModelTaskPayload, resource_50) == 0x58, "the retail tail is at host +0x58");
_Static_assert(__builtin_offsetof(BattleCommandEffectModelTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(struct BattleCommandEffectModelTaskState, callback_1C) == 0x1C, "the record keeps retail offsets (battle_command_start_effect_task copies the params here)");
_Static_assert(__builtin_offsetof(struct BattleCommandEffectModelTaskState, transform_54) == 0x54, "retail +0x54");
_Static_assert(__builtin_offsetof(struct BattleCommandEffectModelTaskState, special_parameters_1AC) == 0x1AC, "retail +0x1AC");
_Static_assert(sizeof(struct BattleCommandEffectModelTaskState) == 0x1C4, "the record is 0x1C4 retail bytes (battle_command_start_effect_task)");
_Static_assert(__builtin_offsetof(BattleConfiguredEffectModelTaskPayload, vector_1C) == 0x1C, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleConfiguredEffectModelTaskPayload, state_4C) == 0x50, "the record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleConfiguredEffectModelTaskPayload, resource_50) == 0x58, "the retail tail is at host +0x58");
_Static_assert(__builtin_offsetof(BattleConfiguredEffectModelTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleConfiguredEffectModelTaskOwner, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(OwnerPayload, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(OwnerState, resource_154) == 0x154, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(struct BattleAttachedEffectTaskState, auxiliary_snapshot_2C) == 0x2C, "the record keeps retail offsets");
_Static_assert(__builtin_offsetof(struct BattleAttachedEffectTaskState, previous_48) == 0x48, "retail +0x48");
_Static_assert(sizeof(struct BattleAttachedEffectTaskState) == 0x6C, "the record is 0x6C retail bytes");

extern BattleGlobals battle_state;
extern int battle_projectile_saved_mode;

extern u8 battle_key_animation_step_one_stream(void *);
extern void battle_camera_copy_eye(Vec3f *);
extern int battle_point_xz_within_67_5(void *vector);
extern void battle_character_pop_draw_context(void);
extern void battle_character_finish_history_entry(ControlledObject *object);
extern void battle_character_last_node_position(BattleEffectAttachmentMatrixCreateObj *obj, Vec3f *out);
extern int battle_character_partner_property(void *context, int mode);
extern int battle_slot_show_part(int slot, int number, int shown); /* skies: battle_access.c */
extern void battle_object_copy_registry_position(BattleHomingProjectileEmitterTaskTask *, Vec3f *);
extern SkiesTask *battle_character_resolve_partner(SkiesTask *owner);
extern void battle_character_aim_at_last_node(void *source, void *destination, void *context);
extern void battle_character_transform_point(Vec3f *source, Vec3f *destination, void *context);
extern void battle_actor_transform_point_by_record(Vec3f *source, Vec3f *destination, void *context);
extern void battle_object_local_to_world(Vec3f *, Vec3f *, void *);
extern void battle_actor_effective_mode(SkiesTask *owner, s16 *argument_02, s16 *argument_04);
extern void battle_object_prepare_update(SkiesTask *owner, s16 argument_02, s16 argument_04, s32 helper_flag);
extern void battle_effect_set_draw_mask(int enabled, BattleAttachedEffectModelTaskTask *task);
extern void battle_object_bind_texture_list(void *);
extern void battle_effect_draw_quad(int special, BattleAttachedEffectModelTaskPayload *payload, s16 computed, float progress, void *value, s16 render_value, int mode);
extern void battle_draw_record_init_constants(u32 *);
extern void battle_draw_camera_facing_quad(EffectPacket *, s16, void *, int);
extern void battle_model_reference_draw_blended(BattleModelProjectileTaskPayload *, int, void *, void *, void *, float);
extern void battle_model_reference_draw_attached(BattleConfiguredEffectModelTaskPayload *, int, void *, void *, void *, int, float);
extern void battle_model_reference_draw_with_motion(BattleModelProjectileTaskPayload *, int, void *, void *, float, void *);
extern int battle_render_get_secondary_mode(void);
extern void battle_render_set_secondary_mode(int value);
extern int battle_command_task_abort_check(void *object, u8 *state);
extern BattleParticleSpawnTrailingCopyNode *battle_task_node_create_counted(void (*callback)(void));
extern void battle_fragments_draw(f32 amount, f32 *value);
extern void battle_shatter_spawn_task(BattleAttachedEffectModelTaskPayload *payload, void *value, float amount, s16 frame, void *parameters, s16 value_a, s16 value_b, int special, void *callback, float progress);
extern void battle_trail_task_spawn_from_record(BattleModelProjectileTaskTask *task);
extern void battle_trail_task_spawn_from_record_fields(BattleAttachedEffectModelTaskTask *task);
extern void battle_bouncing_debris_task(void *task);
extern void battle_vector_subtract(Vec3f *, Vec3f *, Vec3f *);
extern void battle_point_transform_optional(Vec3f *, Vec3f *, void *);
extern void battle_camera_offset_from_two_points(void *object, Vec3f *first, Vec3f *second, f32 value10, f32 value14);
extern void vector_z_rotate_by_mode(Vec3f *, s8, f32, f32, f32);
extern void vector_yz_rotate_then_apply_rotation(Vec3f *, u32 *, f32, f32, f32);
extern void arena_allocate_filled(void *out, int size, int value);
extern void battle_model_record_read_chunk_value(void *object, void *destination, int mode, int value);
extern int battle_mld_file_id_release(int value);
extern int battle_mld_add_reference(int value);
extern void battle_vector_add(void *, void *);
extern void battle_vector_copy(Vec3f *, Vec3f *);
extern void direction_angles_from_a_to_b(void *context, Vec3f *previous, Vec3f *current);
extern void battle_vector_normalise(Vec3f *);
extern void battle_object_operation_return_one(void *object, void *destination);
extern void battle_motion_matrix_remove_by_node(void *transform, void *object_tree, u16 node_index_wide);
extern int battle_motion_matrix_push(void *payload, void *object_tree, u16 node_index_wide, u8 state);
extern int float_store_zero_return_one(f32 *vector, f32 x, f32 z);
extern int draw_context_pop(int);
extern int draw_context_push(RenderState *);
extern void draw_context_init_default(void *);
extern void arena_free_list0_clone(void *value);
extern void *arena_allocate_tracked(int size);
extern void chunk_edit_set_texture_flags_file(void *object, int value);
extern void chunk_edit_first_drawable_chunk(void *handle, s16 *values, int mode);
extern int game_rand(void);
extern void render_matrix_rotate_y(void *matrix, int angle);
extern void render_matrix_translate_by_vector(void *matrix, Vec3f *position);
extern void render_matrix_set_identity(void *matrix);
extern void render_texture_select_list(void *value);
extern void *memcpy(void *destination, const void *source, u32 size);
extern void *memset(void *, int, u32);

void battle_effect_render_context_init(BattleEffectRenderContextInitState *state, f32 value, u32 flags, u8 *out);
void battle_effect_attachment_matrix_free(u32 flags, BattleEffectAttachmentMatrixFreeObj *obj, u32 joint, void **handle);
void battle_effect_attachment_matrix_create(u32 flags, BattleEffectAttachmentMatrixCreateObj *obj, u32 joint, void **handle);
void battle_effect_joint_matrix_free(void *model, u32 joint, void **handle);
void battle_effect_joint_matrix_create(void *model, u32 joint, void **handle);
s16 battle_effect_keyframe_value(int tick_wide, BattleEffectKeyframeValueEntry *table, int first_wide, int last_wide);
void battle_particle_spawn_trailing_copy(BattleParticleSpawnTrailingCopyInner *record, int value_wide);
void battle_sprite_ring_rotating_task(Task *task);
void battle_homing_projectile_emitter_task(BattleHomingProjectileEmitterTaskTask *task);
void battle_homing_projectile_sprite_task(BattleHomingProjectileSpriteTaskTask *task);
void battle_projectile_spawner_task(BattleProjectileSpawnerTaskTask *task);
void battle_model_projectile_task(BattleModelProjectileTaskTask *task);
void battle_particle_group_spawn_two_level(BattleParticleGroupSpawnTwoLevelTask *task);
void battle_drifting_sprite_task(BattleDriftingSpriteTaskTask *task);
void battle_command_set_command_task(BattleCommandSetCommandTaskTask *task);
void battle_particle_burst_emitter_task(BattleParticleBurstEmitterTaskTask *task);
void battle_falling_model_piece_task(BattleFallingModelPieceTaskTask *task);
void battle_falling_particle_task(BattleFallingParticleTaskTask *task);
void battle_animated_sprite_ring_task(BattleAnimatedSpriteRingTaskTask *task);
void battle_rising_sprite_ring_task(BattleRisingSpriteRingTaskTask *task);
void battle_drifting_animated_sprite_task(BattleDriftingAnimatedSpriteTaskTask *task);
void battle_attached_effect_model_task(BattleAttachedEffectModelTaskTask *task);
void battle_command_effect_model_task(BattleCommandEffectModelTaskTask *task);
void battle_configured_effect_model_task(BattleConfiguredEffectModelTaskTask *task);

/* --- 0x80040044: initialise an effect render context from the fade value and the effect header flags --- */

/*
 * Initialise an effect render context from the fade value and the
 * effect header flags; *out receives 2 for the 0x00800000 and
 * 0x01000000 header bits.
 */
void battle_effect_render_context_init(BattleEffectRenderContextInitState *state, f32 value, u32 flags, u8 *out) {
    u32 flags_00 = state->flags_00;
    f32 zero = 0.0f;

    state->flags_00 = flags_00 | 0x800;
    state->value_0C = value;

    /* Non-zero fade: overwrite flags_08. */
    if (zero != value) {
        state->flags_08 = 0x800;
    }

    state->flags_04 &= ~0x200u;
    state->flags_00 &= ~0x100u;

    if (flags & 0x00800000) {
        *out = 2;
        state->flags_08 |= 0x300;
    }

    if (flags & 0x01000000) {
        state->flags_04 &= ~0x700u;
        state->flags_08 = 0x4000;
        *out = 2;
    }

    if (flags & 0x20000000) {
        state->flags_08 |= 0x800;
    }
}

/* --- 0x800400D8: free an effect attachment matrix --- */

/*
 * Departure from the decomp: the
 * 0x29C battle state keeps retail layout (battle_object.h), so its model table
 * (+0x154) is a guest address; the decomp's `void *` view would read it at host
 * +0x158. The state stays the battle object's host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When *handle is set: for attach modes other than 0, 4 and 5 (flags & 0xF)
 * unregisters it from joint joint of the owner's model (battle_motion_matrix_remove_by_node), then frees it.
 * *handle is not cleared. The handle stays a host `void **` (callers pass a host
 * local).
 */

/*
 * Teardown counterpart of battle_effect_attachment_matrix_create: unregister a joint-attached
 * matrix (modes other than 0/4/5) and free the buffer. *handle is
 * not cleared.
 */
void battle_effect_attachment_matrix_free(u32 flags, BattleEffectAttachmentMatrixFreeObj *obj, u32 joint, void **handle) {
    void *value = *handle;

    if (value != 0) {
        switch (flags & 0xF) {
        /* World-space matrices: nothing to unregister. */
        case 0:
        case 4:
        case 5:
            break;
        default:
            battle_motion_matrix_remove_by_node(value, HOST(obj->field_24->field_4C->field_154), (u16)joint);
            break;
        }

        arena_free_list0_clone(*handle);
    }
}

/* --- 0x80040150: create an effect attachment matrix --- */

/*
 * Departure from the decomp: the
 * owner's battle object keeps its model reference in retail layout
 * (battle_object.h): its rotation word (+0x2C) is the s32 angle render_matrix_rotate_y takes,
 * where the decomp declares a pointer that would move it to host +0x30; the 0x29C
 * battle state (host pointer at +0x50) keeps retail layout, so its model table
 * (+0x154) is a guest address.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * By attach mode (flags & 0xF): 0 (unless flags bit 26) builds a 0x40-byte matrix
 * translated to the owner's position and rotated about Y by its heading; 4 does the
 * same at the owner's attach point (battle_character_last_node_position), and 5 at that point with the
 * owner's own height; 2 registers a new matrix on joint joint of the owner's model
 * (battle_motion_matrix_push). Other modes leave *handle unwritten. The handle stays a host `void
 * **` (callers pass a host local).
 */

/*
 * Create the 0x40-byte effect attachment matrix for attach mode
 * flags & 0xF: 0/4/5 build translate + Y-rotate world matrices, 2
 * registers the buffer on model joint `index`; other modes do nothing.
 */
void battle_effect_attachment_matrix_create(u32 flags, BattleEffectAttachmentMatrixCreateObj *obj, u32 joint, void **handle) {
    void **out = handle;
    u32 index = joint;
    BattleEffectAttachmentMatrixCreateObj *object = obj;

    switch (flags & 0xF) {
    case 0:
        /* Mode 0 is suppressed by this flag. */
        if (flags & 0x04000000) {
            break;
        } else {
            Vec3f position;

            position.x = object->field_24->field_1C;
            /* Mode 5 keeps the object's own height. */
            position.y = object->field_24->field_20;
            position.z = object->field_24->field_24;

            *out = arena_allocate_tracked(0x40);
            render_matrix_set_identity(*out);
            /* Translation (PSMTXTrans + concat). */
            render_matrix_translate_by_vector(*out, &position);
            /* Y rotation by the integer heading +0x2C in degrees. */
            render_matrix_rotate_y(*out, object->field_24->field_2C);
        }
        break;
    case 2:
        if (skies_live_step) {
            skies_live_fighter_carries(object); /* skies: live_step.c */
        }
        *out = arena_allocate_tracked(0x40);
        /* Joint-attached: model at state +0x4C->+0x154. */
        battle_motion_matrix_push(*out, HOST(object->field_24->field_4C->field_154), (u16)index, 0);
        break;
    case 4:
        {
            Vec3f temp;
            Vec3f position;

            battle_character_last_node_position(object, &temp);
            position.x = temp.x;
            position.y = temp.y;
            position.z = temp.z;

            *out = arena_allocate_tracked(0x40);
            render_matrix_set_identity(*out);
            render_matrix_translate_by_vector(*out, &position);
            render_matrix_rotate_y(*out, object->field_24->field_2C);
        }
        break;
    case 5:
        {
            Vec3f temp;
            Vec3f position;

            battle_character_last_node_position(object, &temp);
            position.x = temp.x;
            position.y = object->field_24->field_20;
            position.z = temp.z;

            *out = arena_allocate_tracked(0x40);
            render_matrix_set_identity(*out);
            render_matrix_translate_by_vector(*out, &position);
            render_matrix_rotate_y(*out, object->field_24->field_2C);
        }
        break;
    }
}

/* --- 0x800402FC: free a matrix attached to a model joint --- */

/*
 * Unregister a joint-attached matrix from `model`'s joint `joint` and
 * free it (explicit-model form of battle_effect_attachment_matrix_free mode 2).
 */
/*
 * battle_effect_joint_matrix_free: free a matrix attached to a model joint.
 *
 * Game: the explicit-model form of battle_effect_attachment_matrix_free mode 2: detaches the
 *   matrix from the joint and frees it. The held-actor effects use it.
 * In: model (the model), joint (the joint), handle (the matrix pointer, may hold null).
 * Out: none.
 * Side effects: unregisters the matrix (battle_motion_matrix_remove_by_node) and frees it.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void battle_effect_joint_matrix_free(void *model, u32 joint, void **handle) {
    void *value = *handle;

    if (value != 0) {
        ((void (*)(void *, void *, int))battle_motion_matrix_remove_by_node)(value, model, (u16)joint);
        arena_free_list0_clone(*handle);
    }
}

/* --- 0x8004034C: attach a new matrix to a model joint --- */

/*
 * Allocate a 0x40-byte matrix into *handle and register it on joint
 * `joint` of model `model` (explicit-model form of battle_effect_attachment_matrix_create mode 2).
 */
/*
 * battle_effect_joint_matrix_create: attach a new matrix to a model joint.
 *
 * Game: the explicit-model form of battle_effect_attachment_matrix_create mode 2: allocates a
 *   0x40-byte matrix that follows a joint of the model, so an effect can ride on it.
 * In: model (the model), joint (the joint), handle (receives the matrix).
 * Out: none.
 * Side effects: allocates and registers the matrix (battle_motion_matrix_push).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void battle_effect_joint_matrix_create(void *model, u32 joint, void **handle) {
    *handle = arena_allocate_tracked(0x40);
    ((int (*)(void *, void *, int, int))battle_motion_matrix_push)(*handle, model, (u16)joint, 0);
}

/* --- 0x800403AC: value of a looping keyframe table at a tick --- */

static inline s16 find_loop_entry(BattleEffectKeyframeValueEntry *table, int first_wide, int last_wide, int loop_tick_wide)
{ s16 first = (s16)first_wide; s16 last = (s16)last_wide; s16 loop_tick = (s16)loop_tick_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 duration;
    s16 sum;
    BattleEffectKeyframeValueEntry *entry;

    sum = 0;
    entry = &table[first];
    while ((duration = entry->duration) != 0 && first <= last) {
        sum += duration;
        if (sum > loop_tick) {
            return table[first].value;
        }
        entry++;
        first++;
    }
    return -1;
}

/*
 * battle_effect_keyframe_value: value of a looping keyframe table at a tick.
 *
 * Game: battle effects animate sprites from tables of {value, duration} pairs ended by a zero
 *   duration. This finds the value in force at a tick; past the end it loops over entries first
 *   to last, or holds the last value when there is no loop.
 * In: tick, table, first, last (the loop range).
 * Out: the value; -1 for an empty table, or one whose only entry is {0, 1}.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s16 battle_effect_keyframe_value(int tick_wide, BattleEffectKeyframeValueEntry *table, int first_wide, int last_wide)
{ s16 tick = (s16)tick_wide; s16 first = (s16)first_wide; s16 last = (s16)last_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleEffectKeyframeValueEntry *entry;
    s16 duration;
    s16 i;
    s16 total;
    s16 loop_duration;

    if (table[0].duration == 0 || (table[1].duration == 0 && table[0].duration == 1 && table[0].value == 0)) {
        return -1;
    }
    entry = table;
    i = 0;
    total = 0;
    loop_duration = 0;
    while ((duration = entry->duration) != 0 && i < 64) {
        total += duration;
        if (total > tick) {
            return table[i].value;
        }
        if (i >= first && i <= last) {
            loop_duration += duration;
        }
        entry++;
        i++;
    }
    if (first >= last) {
        return table[i - 1].value;
    }
    tick -= total;
    tick %= loop_duration;
    return find_loop_entry(table, first, last, tick);
}

/* --- 0x80040508: spawn a trailing copy of a falling particle (battle_falling_particle_task task --- */

/*
 * Departure from the decomp: the new task's payload is a host battle object
 * (battle_object.h) with the particle as the host pointer at +0x50, allocated at
 * sizeof(BattleObject) instead of retail 0x58; the 0x1F0-byte particle keeps retail
 * layout and is copied whole.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Creates a battle_falling_particle_task task (battle_task_node_create_counted) with a zeroed payload and a copy of the
 * particle, restarted: frame counters cleared, flag 0x08000000 cleared, fade step
 * 0xFF / value, velocity and motion step zeroed and the scale set to lbl_80348658.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_particle_spawn_trailing_copy(BattleParticleSpawnTrailingCopyInner *record, int value_wide) {
    s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleParticleSpawnTrailingCopyNode *node = battle_task_node_create_counted(battle_falling_particle_task);
    BattleParticleSpawnTrailingCopyInner *inner;

    arena_allocate_filled(&node->payload_24, sizeof(BattleObject), 0);
    arena_allocate_filled(&node->payload_24->inner_4C, 0x1F0, 0);
    inner = node->payload_24->inner_4C;
    *inner = *record;
    inner->field_00 = 0;
    {
        f32 value_30;
        f32 zero;

        zero = 0.0f;
        inner->field_02 = 0;
        value_30 = 1.0f;
        inner->flags_40 &= 0xF7FFFFFF;
        inner->field_04 = 0;
        inner->byte_49 = (u8)(0xFF / value);
        inner->field_14 = zero;
        inner->field_18 = zero;
        inner->field_1C = zero;
        inner->field_30 = value_30;
        inner->field_2C = zero;
    }
}

/* --- 0x800405EC: per-frame handler of a rotating ring of sprite particles --- */

/*
 * Departure from the decomp: the payload is a host battle object (battle_object.h): its
 * texture word (+0x08) is a guest address, the work record is the host pointer at
 * +0x50 and the retail tail (+0x50 resource id, +0x54 marker) is at host +0x58,
 * where the decomp's `void *` id would move the marker. The 0x184-byte work record
 * keeps retail layout: its owner task (+0x08) and attachment matrix (+0x0C) are
 * guest addresses, and its resource word (+0x30) is a 32-bit id the decomp declares
 * as a pointer. The matrix passes through a host local (battle_effect_attachment_matrix_create takes a host
 * `void **`), and the owner's state model table (+0x154) is a guest address. The
 * local draw packet's +0x30 word is battle_draw_camera_facing_quad's 32-bit roll, so the packet lines
 * up with battle_draw_camera_facing_quad's host view.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 references the work's resource (battle_mld_add_reference) and records it in the
 * payload tail. At the start frame it sets full opacity and the fade step, attaches
 * the matrix to the owner (battle_effect_attachment_matrix_create) and converts the ring rotation to angle
 * units. Each frame until the end it fades out over the last `divisor` frames and
 * draws `count` billboards (battle_draw_camera_facing_quad) evenly around the ring (vector_yz_rotate_then_apply_rotation), in
 * world space (mode 1) or through the matrix, with the frame from its frame table
 * (battle_effect_keyframe_value); the radius, speed, height and scale grow by their steps and the
 * ring turns. States 249/250 release the resource, detach and free the matrix, free
 * the work, kill the task and lower the pending count.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

static inline int EffectType(u32 flags) {
    if(flags & 0x80) return 1;
    if(flags & 0x40) return 2;
    if(flags & 0x10) return 3;
    return 0;
}
static inline void release_transform(u32 flags, Task *owner, int selector_wide, void **handle)
{
    s16 selector = (s16)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    void *transform = *handle;
    if (transform != 0) {
        switch (flags & 15) {
        case 0: case 4: case 5: break;
        default:
            battle_motion_matrix_remove_by_node(transform, HOST(*(GuestPtr *)((u8 *)owner->payload->resource + 0x154)), (u16)selector);
            break;
        }
        arena_free_list0_clone(*handle);
    }
}
void battle_sprite_ring_rotating_task(Task *task)
{
    Payload *payload = task->payload;
    Resource *resource = payload->resource;
    int mode;
    void *transform;
    switch (task->state) {
    case 0:
        battle_mld_add_reference(resource->handle);
        task->state = 1;
        task->payload->handle = resource->handle;
        task->payload->value = -1;
    case 1:
        if (resource->current < resource->start) break;
        task->state = 2;
        resource->alpha = 255;
        resource->alpha_step = 255 / resource->divisor;
        transform = HOST(resource->transform);
        battle_effect_attachment_matrix_create(resource->flags, (Task *)HOST(resource->owner), resource->selector, &transform);
        resource->transform = GUEST(transform);
        resource->rotation[0] = (int)(182.04445f * resource->degrees.x);
        resource->rotation[1] = (int)(182.04445f * resource->degrees.y);
        resource->rotation[2] = (int)(182.04445f * resource->degrees.z);
        break;
    case 2: {
        RenderState state;
        EffectPacket packet;
        Vec3f position;
        s16 i;
        if (resource->end >= 0 && resource->current >= resource->end) {
            task->state = 250;
        } else {
            if (resource->current >= resource->end - resource->divisor) {
                if (resource->alpha >= resource->alpha_step) resource->alpha -= resource->alpha_step;
                else { resource->alpha = 0; task->state = 250; }
            }
            draw_context_init_default(&state);
            if (resource->flags & 0x20000000) { state.values[7] = 8; state.values[8] = 10; }
            mode = EffectType(resource->flags);
            if (draw_context_push(&state) != 0) {
                memset(&packet, 0, sizeof(packet));
                resource->index = ((s16 (*)(s16, void *, s16, s16))battle_effect_keyframe_value)(resource->frame, resource->transforms, resource->transform_start, resource->transform_end);
                packet.state_38 = 0;
                packet.lower = resource->scale;
                packet.upper = resource->scale;
                packet.owner = HOST(payload->owner);
                packet.count = resource->index;
                battle_camera_copy_eye(&packet.direction);
            packet.colors[0].red = 0xff;
            packet.colors[0].green = 0xff;
            packet.colors[0].blue = 0xff;
            packet.colors[0].alpha = 0xff;
            packet.colors[0].red = resource->alpha;
            packet.colors[1].red = 0xff;
            packet.colors[1].green = 0xff;
            packet.colors[1].blue = 0xff;
            packet.colors[1].alpha = 0xff;
            packet.colors[1].red = resource->alpha;
            packet.colors[2].red = 0xff;
            packet.colors[2].green = 0xff;
            packet.colors[2].blue = 0xff;
            packet.colors[2].alpha = 0xff;
            packet.colors[2].red = resource->alpha;
            packet.colors[3].red = 0xff;
            packet.colors[3].green = 0xff;
            packet.colors[3].blue = 0xff;
            packet.colors[3].alpha = 0xff;
            packet.colors[3].red = resource->alpha;

                for (i = 0; i < resource->count; i++) {
                    vector_yz_rotate_then_apply_rotation(&position, resource->rotation,
                        resource->angle + (f32)i * (360.0f / (f32)resource->count), resource->z, resource->radius);
                    position.x += resource->position.x;
                    position.y += resource->position.y;
                    position.z += resource->position.z;
                    switch (resource->flags & 15) {
                    case 1: battle_vector_copy(&position, &packet.position); break;
                    default: battle_point_transform_optional(&position, &packet.position, HOST(resource->transform)); break;
                    }
                    battle_draw_camera_facing_quad(&packet, 0, 0, mode);
                }
                resource->radius += resource->velocity;
                resource->velocity += resource->acceleration;
                resource->z += resource->z_step;
                resource->scale += resource->scale_step;
                ((int (*)(void *))draw_context_pop)(0);
            }
            resource->angle += resource->angle_step;
        }
        resource->frame++;
        break;
    }
    case 249:
    case 250:
        battle_mld_file_id_release(resource->handle);
        transform = HOST(resource->transform);
        release_transform(resource->flags, (Task *)HOST(resource->owner), resource->selector, &transform);
        arena_free_list0_clone(resource);
        task->flags |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    }
    resource->current++;
    battle_command_task_abort_check(&resource->callback, &task->state);
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x80040AA0: per-frame handler of a homing projectile emitter --- */

#define BATTLE_HOMING_PROJECTILE_EMITTER_TASK_STATE_CONFIG(state) ((Config *)HOST((state)->config))

/*
 * Departure from the decomp: the payload is a host battle object (battle_object.h): the model
 * snapshot keeps retail layout, the work record is the host pointer at +0x50 and
 * the retail tail (model id, marker) is at host +0x58. The 0x38-byte work record
 * keeps retail layout (it is also the projectiles' record, battle_homing_projectile_sprite_task), so its
 * attachment matrix (+0x04), owner task (+0x08) and params (+0x34) are guest
 * addresses; the matrix passes through a host local (battle_effect_attachment_matrix_create takes a host `void
 * **`), and the owner's state model table (+0x154) is a guest address. The
 * projectiles' payloads are allocated at sizeof(BattleObject) instead of 0x58.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Phase 0 references the params' model and records it in the payload tail. At the
 * activation frame phase 1 attaches the matrix to the owner (battle_effect_attachment_matrix_create) and loads
 * the duration. Phase 3, every `interval` frames until start + duration, spawns a
 * battle_homing_projectile_sprite_task projectile from the params position (through the matrix) toward the
 * owner's attach point (battle_object_copy_registry_position) at the params speed, with the snapshot, owner,
 * params and remaining count; after the start frame each spawn uses up `interval`
 * of the duration. Phases 249/250 release the model, detach and free the matrix,
 * free the work, kill the task and lower the pending count.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline void battle_homing_projectile_emitter_task_release_transform(u32 flags, BattleHomingProjectileEmitterTaskTask *owner, int selector_wide, void **handle)
{
    s16 selector = (s16)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    void *transform = *handle;
    if (transform != 0) {
        switch (flags & 15) {
        case 0: case 4: case 5: break;
        default:
            battle_motion_matrix_remove_by_node(transform, HOST(*(GuestPtr *)((u8 *)owner->payload->state + 0x154)), (u16)selector);
            break;
        }
        arena_free_list0_clone(*handle);
    }
}
void battle_homing_projectile_emitter_task(BattleHomingProjectileEmitterTaskTask *task)
{
    BattleHomingProjectileEmitterTaskPayload *payload = task->payload;
    State *state = payload->state;
    void *transform;
    switch (task->phase) {
    case 0:
        battle_mld_add_reference(BATTLE_HOMING_PROJECTILE_EMITTER_TASK_STATE_CONFIG(state)->model);
        task->phase = 1;
        task->payload->model = BATTLE_HOMING_PROJECTILE_EMITTER_TASK_STATE_CONFIG(state)->model;
        task->payload->marker = -1;
    case 1:
        if (state->current < BATTLE_HOMING_PROJECTILE_EMITTER_TASK_STATE_CONFIG(state)->activation) break;
        task->phase = 3;
        transform = HOST(state->handle);
        battle_effect_attachment_matrix_create(BATTLE_HOMING_PROJECTILE_EMITTER_TASK_STATE_CONFIG(state)->flags, (BattleHomingProjectileEmitterTaskTask *)HOST(state->owner), BATTLE_HOMING_PROJECTILE_EMITTER_TASK_STATE_CONFIG(state)->selector, &transform);
        state->handle = GUEST(transform);
        state->remaining = BATTLE_HOMING_PROJECTILE_EMITTER_TASK_STATE_CONFIG(state)->duration;
        break;
    case 3:
        if (state->current >= BATTLE_HOMING_PROJECTILE_EMITTER_TASK_STATE_CONFIG(state)->start + BATTLE_HOMING_PROJECTILE_EMITTER_TASK_STATE_CONFIG(state)->duration) {
            task->phase = 250;
        } else if (state->tick % BATTLE_HOMING_PROJECTILE_EMITTER_TASK_STATE_CONFIG(state)->interval == 0) {
            Vec3f origin, target, direction;
            BattleHomingProjectileEmitterTaskTask *child;
            BattleHomingProjectileEmitterTaskPayload *child_payload;
            State *child_state;
            battle_point_transform_optional(&BATTLE_HOMING_PROJECTILE_EMITTER_TASK_STATE_CONFIG(state)->position, &origin, HOST(state->handle));
            battle_object_copy_registry_position((BattleHomingProjectileEmitterTaskTask *)HOST(state->owner), &target);
            battle_vector_subtract(&origin, &target, &direction);
            battle_vector_normalise(&direction);
            child = battle_task_node_create_counted(battle_homing_projectile_sprite_task);
            arena_allocate_filled(&child->payload, sizeof(BattleObject), 0);
            child_payload = child->payload;
            child_payload->snapshot = payload->snapshot;
            arena_allocate_filled(&child_payload->state, 0x38, 0);
            child_state = child_payload->state;
            child_state->owner = state->owner;
            child_state->config = state->config;
            battle_vector_copy(&origin, &child_state->position);
            child_state->velocity.x = direction.x * BATTLE_HOMING_PROJECTILE_EMITTER_TASK_STATE_CONFIG(state)->speed;
            child_state->velocity.y = direction.y * BATTLE_HOMING_PROJECTILE_EMITTER_TASK_STATE_CONFIG(state)->speed;
            child_state->velocity.z = direction.z * BATTLE_HOMING_PROJECTILE_EMITTER_TASK_STATE_CONFIG(state)->speed;
            child_state->remaining = state->remaining;
            if (state->current >= BATTLE_HOMING_PROJECTILE_EMITTER_TASK_STATE_CONFIG(state)->start) {
                state->remaining -= BATTLE_HOMING_PROJECTILE_EMITTER_TASK_STATE_CONFIG(state)->interval;
                if (state->remaining < 0) task->phase = 250;
            }
        }
        state->tick++;
        break;
    case 249:
    case 250:
        battle_mld_file_id_release(BATTLE_HOMING_PROJECTILE_EMITTER_TASK_STATE_CONFIG(state)->model);
        transform = HOST(state->handle);
        battle_homing_projectile_emitter_task_release_transform(BATTLE_HOMING_PROJECTILE_EMITTER_TASK_STATE_CONFIG(state)->flags, (BattleHomingProjectileEmitterTaskTask *)HOST(state->owner), BATTLE_HOMING_PROJECTILE_EMITTER_TASK_STATE_CONFIG(state)->selector, &transform);
        arena_free_list0_clone(state);
        task->flags |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    }
    state->current++;
    battle_command_task_abort_check(BATTLE_HOMING_PROJECTILE_EMITTER_TASK_STATE_CONFIG(state), &task->phase);
}

/* --- 0x80040DC4: per-frame handler of a homing projectile sprite (battle_homing_projectile_emitter_task's projectiles --- */

#define BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource) ((BattleHomingProjectileSpriteTaskConfig *)HOST((resource)->config))

/*
 * Departure from the decomp: the payload is a host battle object
 * (battle_object.h): its texture (+0x08) and +0x30 words are 4-byte slots in the
 * retail model reference, so the position stays at +0x1C and the scale at +0x34;
 * the work record is the host pointer at +0x50 and the retail tail (+0x50 resource
 * id, +0x54 marker) is at host +0x58, where the decomp's view read the record from
 * the tail and wrote past the object. The 0x38-byte work record (battle_homing_projectile_emitter_task) keeps
 * retail layout, so its matrix (+0x04), owner task (+0x08) and params (+0x34) are
 * guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 references the params' resource and records it in the payload tail. State
 * 1 sets the starting fade and size and fixes the params' move window. States 3 and
 * 4 fade in, fade out after the projectile's remaining count, copy its position
 * into the payload, grow its size to the params limit after the threshold frame,
 * pick the sprite frame (battle_effect_keyframe_value) and draw it (battle_effect_draw_quad), move it by its
 * velocity inside the move window, and in state 3, when it drops below the ground
 * height (float_store_zero_return_one), bounce it off in a random horizontal direction (state 4).
 * States 0xF9/0xFA release the resource, free the work, kill the task and lower the
 * pending count.
 */

void battle_homing_projectile_sprite_task(BattleHomingProjectileSpriteTaskTask *task) {
    BattleHomingProjectileSpriteTaskPayload *payload = task->payload;
    BattleHomingProjectileSpriteTaskResource *resource = (BattleHomingProjectileSpriteTaskResource *)payload->resource;
    f32 result;

    switch (task->state) {
    case 0:
        battle_mld_add_reference(BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource)->resource);
        task->state = 1;
        task->payload->field50 = BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource)->resource;
        task->payload->field54 = -1;
        /* fall through */
    case 1:
        if (BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource)->initialFlag != 0) {
            resource->intensity = -1.0f;
        } else {
            resource->intensity = 0.0f;
        }
        resource->value14 = BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource)->initial;
        if (BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource)->lower >= BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource)->upper) {
            BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource)->upper = BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource)->start;
        }
        task->state = 3;
        goto run_state3;

    case 2:
        goto advance;

    case 3:
    case 4:
    run_state3:
        if (resource->intensity < 0.0f && resource->current < resource->value30) {
            f32 amount = 1.0f / (f32)(s32)BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource)->initialFlag;
            resource->intensity += amount;
            if (resource->intensity > 0.0f) {
                resource->intensity = 0.0f;
            }
        }
        if (resource->current >= resource->value30) {
            if (BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource)->fadeDuration != 0) {
                resource->intensity -= 1.0f / (f32)(s32)BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource)->fadeDuration;
                if (resource->intensity <= -1.0f) {
                    resource->intensity = -1.0f;
                    task->state = 0xFA;
                }
            } else {
                task->state = 0xFA;
            }
        }

        battle_vector_copy(&resource->position, &payload->position);
        if (resource->value14 < BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource)->limit &&
            resource->current >= BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource)->threshold) {
            resource->value14 += BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource)->step;
        }
        resource->angle = ((s16 (*)(s16, s16 *, s16, s16))battle_effect_keyframe_value)(resource->tick, &BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource)->angleBase,
                                      BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource)->angleX, BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource)->angleY);
        {
            int variant = 0;
            if (BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource)->flags & 0x20000000) {
                variant = 1;
            }
            if (resource->angle < 0) {
                resource->angle = 0;
            }
            payload->scale = resource->value14;
            {
                int effectType;
                if (BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource)->flags & 0x00000080) {
                    effectType = 1;
                } else if (BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource)->flags & 0x00000040) {
                    effectType = 2;
                } else if (BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource)->flags & 0x00000010) {
                    effectType = 3;
                } else {
                    effectType = 0;
                }
                ((void (*)(int, BattleHomingProjectileSpriteTaskPayload *, s16, f32, void *, void *, int))battle_effect_draw_quad)(variant, payload, resource->angle, resource->intensity, 0, 0,
                            effectType);
            }
        }
        if (resource->current >= BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource)->lower &&
            resource->current < BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource)->upper) {
            resource->position.x += resource->velocity.x;
            resource->position.y += resource->velocity.y;
            resource->position.z += resource->velocity.z;
        }
        switch (task->state) {
        case 3:
            goto random_block;
        default:
            goto advance_tick;
        }
    random_block: {
        float_store_zero_return_one(&result, payload->position.x, payload->position.z);
        if (payload->position.y < result) {
            payload->position.y = resource->value14;
            {
                resource->velocity.x = (3.0517578e-5f * (f32)game_rand()) * 0.5f;
            }
            if (game_rand() % 2 != 0) {
                resource->velocity.x *= -1.0f;
            }
            {
                resource->velocity.z = (3.0517578e-5f * (f32)game_rand()) * 0.5f;
            }
            if (game_rand() % 2 != 0) {
                resource->velocity.z *= -1.0f;
            }
            resource->velocity.y = 0.0f;
            task->state = 4;
        }
    }
    advance_tick:
        resource->tick++;
        break;

    case 0xF9:
    case 0xFA:
        battle_mld_file_id_release(BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource)->resource);
        arena_free_list0_clone(resource);
        task->flags |= 0x40;
        battle_state.pending_command_tasks--;
        return;

    default:
        goto advance;
    }

advance:
    resource->current++;
    battle_command_task_abort_check(BATTLE_HOMING_PROJECTILE_SPRITE_TASK_CONFIG(resource), &task->state);
}

/* --- 0x80041238: per-frame handler of a projectile spawner --- */

/*
 * Departure from the decomp: the payload is a host battle object (battle_object.h): the model
 * snapshot keeps retail layout, the work record is the host pointer at +0x50 and
 * the retail tail (resource id, marker) is at host +0x58. The 0x8C-byte work record
 * keeps retail layout, so its owner task (+0x08) and attachment matrix (+0x0C) are
 * guest addresses; the matrix passes through a host local (battle_effect_attachment_matrix_create takes a host
 * `void **`). The projectiles' payloads are allocated at sizeof(BattleObject)
 * instead of 0x58, and their 0xAC-byte records (battle_model_projectile_task) keep retail layout
 * with the owner task (+0x04) as a guest address. The cleanup reads the owner's
 * slot 0 at host +0x28 (task.h), its state at host +0x50 and the state's model
 * table (+0x154, a guest address), where the decomp reads raw retail offsets.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * State 0 references the work's resource and records it in the payload tail. At the
 * start frame state 1 attaches the matrix to the owner (battle_effect_attachment_matrix_create). State 3,
 * every `divisor` frames until the end frame, spawns a battle_model_projectile_task projectile at
 * the work position (through the matrix), aimed at the owner's attach point
 * (battle_object_copy_registry_position), with the snapshot and an 0xAC-byte record: owner, callback record,
 * flags in world mode 1, the aim angles in degrees, the scaled direction and the
 * work's motion and frame values. States 0xF9/0xFA release the resource, detach and
 * free the matrix, free the work, kill the task and lower the pending count.
 */

void battle_projectile_spawner_task(BattleProjectileSpawnerTaskTask *task) {
    BattleProjectileSpawnerTaskPayload *payload = task->payload;
    BattleProjectileSpawnerTaskResource *resource = payload->resource;
    void *source;

    switch (task->state) {
    case 0:
        battle_mld_add_reference(resource->record.words[2]);
        task->state = 1;
        task->payload->handle = resource->record.words[2];
        task->payload->handleStatus = -1;
        /* fall through */
    case 1:
        if (resource->current < resource->start) {
            break;
        }
        task->state = 3;
        source = HOST(resource->source);
        battle_effect_attachment_matrix_create(resource->flags, HOST(resource->handle), resource->index,
                    &source);
        resource->source = GUEST(source);
        break;

    case 3:
        if (resource->current >= resource->end) {
            task->state = 0xFA;
        } else if ((resource->tick % resource->divisor84) == 0) {
            Vec3f third;
            Vec3f second;
            Vec3f fourth;
            BattleProjectileSpawnerTaskAngles first;
            BattleProjectileSpawnerTaskNode *node;
            BattleProjectileSpawnerTaskOutputPayload *output;
            BattleProjectileSpawnerTaskChild *child;

            battle_point_transform_optional(&resource->position, &third, HOST(resource->source));
            battle_object_copy_registry_position(HOST(resource->handle), &second);
            direction_angles_from_a_to_b(&first, &second, &third);
            battle_vector_subtract(&third, &second, &fourth);
            battle_vector_normalise(&fourth);

            node = battle_task_node_create_counted(battle_model_projectile_task);
            arena_allocate_filled(&node->payload, sizeof(BattleObject), 0);
            output = node->payload;
            output->snapshot = payload->snapshot;
            arena_allocate_filled(&output->child, 0xAC, 0);
            child = output->child;
            child->handle = resource->handle;
            child->record = resource->record;
            child->flags2C = resource->flags;
            child->flags2C &= ~0xFU;
            child->flags2C |= 1;
            child->value32 = resource->value;
            child->value36 = resource->step;
            child->value38 = resource->value2;
            child->value3A = resource->index;
            battle_vector_copy(&third, &child->vector3C);
            child->value48 = (float)((360.0 * (double)(s32)(u16)first.x) /
                                      65536.0);
            child->value4C = (float)((360.0 * (double)(s32)(u16)first.y) /
                                      65536.0);
            child->value50 = (float)((360.0 * (double)(s32)(u16)first.z) /
                                      65536.0);
            child->value54 = fourth.x * resource->scale;
            child->value58 = fourth.y * resource->scale;
            child->value5C = fourth.z * resource->scale;
            battle_vector_copy(&resource->vector4C, &child->vector60);
            battle_vector_copy(&resource->source58, &child->vector6C);
            child->value78 = resource->value64;
            child->value7A = resource->value66;
            battle_vector_copy(&resource->source68, &child->vector7C);
            if (resource->tick == 0) {
                child->value98 = resource->value74;
                child->value9A = resource->value76;
            }
            child->value9C = resource->scale78;
            child->valueA0 = resource->value7C;
            child->valueA2 = resource->value7E;
            child->valueA4 = resource->value80;
            child->valueA6 = resource->value82;
            child->valueA8 = resource->value86;
            child->valueAA = resource->value88;
        }
        resource->tick++;
        break;

    case 0xF9:
    case 0xFA:
        battle_mld_file_id_release(resource->record.words[2]);
        {
            s16 index = resource->index;
            void *handle = HOST(resource->handle);
            u32 flags = resource->flags;

            if (resource->source != 0) {
                switch (flags & 0xF) {
                case 0:
                case 4:
                case 5:
                    break;
                default:
                    battle_motion_matrix_remove_by_node(HOST(resource->source),
                        HOST(BATTLE_OBJECT_STATE(((SkiesTask *)handle)->slots[0])->model),
                        (u16)index);
                    break;
                }
                arena_free_list0_clone(HOST(resource->source));
            }
        }
        arena_free_list0_clone(resource);
        task->flags |= 0x40;
        battle_state.pending_command_tasks--;
        return;

    default:
        break;
    }

    resource->current++;
    battle_command_task_abort_check((Callback *)&resource->record, &task->state);
}

/* --- 0x80041664: per-frame handler of a model projectile / effect model --- */

/*
 * Departure from the decomp: the payload is a host battle object (battle_object.h): the model
 * reference keeps retail layout, so its model (+0x00), texture (+0x08), motion
 * (+0x0C, the 32-bit word battle_model_record_read_chunk_value stores) and handle (+0x10, a host registry
 * node whose model file is at +0x08) words are guest addresses; the record is the
 * host pointer at +0x50 and the retail tail (resource id, marker) is at host +0x58,
 * the id 32 bits where the decomp declares a pointer. The 0xAC-byte record
 * (battle_projectile_spawner_task and others) keeps retail layout: the owner task (+0x04), attachment
 * matrix (+0x08), model matrix (+0x0C) and model node (+0x18) are guest addresses,
 * the resource word (+0x24) a 32-bit id. The matrix and node pass through host
 * locals (battle_effect_attachment_matrix_create, battle_object_operation_return_one write host pointers), and battle_model_record_read_chunk_value's second
 * record value through a 32-bit local. The cleanup reads the owner's slot 0 at host
 * +0x28 (task.h), its state at host +0x50 and the state's model table (+0x154, a
 * guest address), where the decomp reads raw retail offsets.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * State 0 references the record's resource and records it in the payload tail. At
 * the start frame state 1 attaches the matrix to the owner (battle_effect_attachment_matrix_create),
 * optionally builds a model matrix (flag 0x8000), converts the start rotation, sets
 * the fade-in, copies the scale, loads the motion from the model (battle_model_record_read_chunk_value) and,
 * with a texture-animation pair, finds the textured node (battle_object_operation_return_one). State 3
 * fades in and out, places the model relative to the owner (by attach mode) or the
 * matrix, moves it, spins it, grows the scale in two stages, steps the motion phase
 * (looping unless flag 0x08000000), animates the texture (chunk_edit_first_drawable_chunk), and draws
 * the model with the render state from battle_effect_render_context_init (battle_model_reference_draw_blended with a second
 * motion, else battle_model_reference_draw_with_motion), with a special blend for resources 0x195DD..0x195F9;
 * every `interval` frames it spawns a trail (battle_trail_task_spawn_from_record). States 0xF9/0xFA release
 * the resource, detach and free both matrices, free the record, kill the task and
 * lower the pending count.
 */

void battle_model_projectile_task(BattleModelProjectileTaskTask *task)
{
    BattleModelProjectileTaskPayload *payload = task->payload_24;
    BattleModelProjectileTaskState *state = payload->state_4C;
    void *pointer;

    switch (task->state_19) {
    case 0:
        battle_mld_add_reference(state->resource_24);
        task->state_19 = 1;
        task->payload_24->resource_50 = state->resource_24;
        task->payload_24->marker_54 = -1;
        /* fall through */
    case 1:
        if (state->frame_00 < state->start_30) {
            break;
        }

        task->state_19 = 3;
        pointer = HOST(state->value_08);
        ((void (*)(u32, void *, int, void *))battle_effect_attachment_matrix_create)(state->flags_2C, HOST(state->context_04),
                    state->parameter_3A, &pointer);
        state->value_08 = GUEST(pointer);
        if ((state->flags_2C & 0x8000) != 0) {
            void *source = HOST(payload->object_00);
            state->allocated_0C = GUEST(arena_allocate_tracked(0x40));
            ((void (*)(void *, void *, int, int))battle_motion_matrix_push)(HOST(state->allocated_0C), source, 0, 0);
        }

        {
            float factor = 182.04445f;
            payload->words_28[0] = (int)(factor * state->initial_48.x);
            payload->words_28[1] = (int)(factor * state->initial_48.y);
            payload->words_28[2] = (int)(factor * state->initial_48.z);
        }

        if (state->frame_00 >= state->active_34) {
            if (state->fade_in_36 != 0) {
                state->progress_10 = -1.0f +
                                     1.0f / (float)state->fade_in_36;
            } else {
                state->progress_10 = -1.0f;
            }
        } else {
            state->progress_10 = -1.0f;
        }

        battle_vector_copy(&state->callback_7C, &payload->vector_34);
        battle_model_record_read_chunk_value(((BattleResourceNode *)HOST(payload->nested_10))->model_08,
                    &payload->auxiliary_0C, 0, payload->value_16);
        if (state->pair_98[0] != 0 || state->pair_98[1] != 0) {
            battle_object_operation_return_one(HOST(payload->object_00), &pointer);
            state->handle_18 = GUEST(pointer);
            chunk_edit_set_texture_flags_file(HOST(payload->object_00), 0);
        }
        if (state->active_end_A4 < state->active_reset_A6) {
            break;
        }
        state->active_reset_A6 = state->end_32;
        break;

    case 3:
        if (state->frame_00 >= state->active_34 &&
            state->progress_10 < 0.0f &&
            state->frame_00 < state->end_32) {
            state->progress_10 += 1.0f / (float)state->fade_in_36;
            if (state->progress_10 > 0.0f) {
                state->progress_10 = 0.0f;
            }
        }

        if (state->frame_00 >= state->end_32 &&
            state->start_30 < state->end_32) {
            if (state->fade_out_38 != 0) {
                state->progress_10 -= 1.0f / (float)state->fade_out_38;
                if (state->progress_10 <= -1.0f) {
                    state->progress_10 = -1.0f;
                    task->state_19 = 0xFA;
                }
            } else {
                task->state_19 = 0xFA;
            }
        }

        if (state->value_08 == 0) {
            switch (state->flags_2C & 0xF) {
            case 3:
                battle_character_aim_at_last_node(&state->vector_3C, &payload->vector_1C,
                            HOST(state->context_04));
                break;
            case 0:
                battle_object_local_to_world(&state->vector_3C, &payload->vector_1C,
                            HOST(state->context_04));
                break;
            case 1:
                battle_vector_copy(&state->vector_3C, &payload->vector_1C);
                break;
            }
        } else {
            battle_vector_copy(&state->vector_3C, &payload->vector_1C);
        }

        if ((state->flags_2C & 0xF) != 3 &&
            state->frame_00 >= state->active_end_A4 &&
            state->frame_00 < state->active_reset_A6) {
            state->vector_3C.x += state->velocity_54.x;
            state->vector_3C.y += state->velocity_54.y;
            state->vector_3C.z += state->velocity_54.z;
        }

        if (state->word_start_A0 == state->word_end_A2 ||
            (state->word_end_A2 > state->frame_00 &&
             state->word_start_A0 <= state->frame_00)) {
            float factor = 182.04445f;
            payload->words_28[0] += (int)(factor * state->word_delta_60.x);
            payload->words_28[1] += (int)(factor * state->word_delta_60.y);
            payload->words_28[2] += (int)(factor * state->word_delta_60.z);
        }

        if (state->vector_count_7A > 0 &&
            state->frame_00 >= state->vector_start_78) {
            payload->vector_34.x += state->vector_delta_6C.x;
            payload->vector_34.y += state->vector_delta_6C.y;
            payload->vector_34.z += state->vector_delta_6C.z;
            state->vector_count_7A--;
        }

        if (state->second_count_96 > 0 &&
            state->frame_00 >= state->second_start_94) {
            payload->vector_34.x += *(float *)((u8 *)state + 0x88);
            payload->vector_34.y += *(float *)((u8 *)state + 0x8C);
            payload->vector_34.z += *(float *)((u8 *)state + 0x90);
            state->second_count_96--;
        }

        if (payload->vector_34.x < 0.0f) payload->vector_34.x = 0.0f;
        if (payload->vector_34.y < 0.0f) payload->vector_34.y = 0.0f;
        if (payload->vector_34.z < 0.0f) payload->vector_34.z = 0.0f;

        if (payload->auxiliary_0C != 0) {
            {
                float phase = state->phase_14;
                phase += state->phase_step_9C;
                state->phase_14 = phase;
            }
            if (state->phase_14 >=
                (float)((BattleModelProjectileTaskAuxiliary *)HOST(payload->auxiliary_0C))->count_04 - 1.0f) {
                if ((state->flags_2C & 0x08000000) != 0) {
                    state->phase_14 =
                        (float)((BattleModelProjectileTaskAuxiliary *)HOST(payload->auxiliary_0C))->count_04 - 1.0f;
                } else {
                    state->phase_14 = 0.0f;
                }
            }
        }

        if (state->pair_98[0] != 0 || state->pair_98[1] != 0) {
            s16 values[2];
            values[0] = state->pair_98[0];
            values[1] = state->pair_98[1];
            chunk_edit_first_drawable_chunk(HOST(state->handle_18), values, 0);
        }

        if ((int)payload->resource_50 > 0x195DC &&
            (int)payload->resource_50 < 0x195FA) {
            battle_projectile_saved_mode = battle_render_get_secondary_mode();
            battle_render_set_secondary_mode(0x01000000);
        }
        {
            RenderContext context;
            u8 saved_output;
            void *result;
            GuestPtr found;

            draw_context_init_default(&context);
            saved_output = payload->output_44;
            battle_effect_render_context_init(&context, state->progress_10, state->flags_2C,
                        &payload->output_44);
            if (draw_context_push(&context) != 0) {
                render_texture_select_list(HOST(payload->value_08));
                found = 0;
                battle_model_record_read_chunk_value(((BattleResourceNode *)HOST(payload->nested_10))->model_08,
                            &found, 1, payload->value_16);
                result = HOST(found);
                if (result != 0) {
                    battle_model_reference_draw_blended(payload, -1, HOST(state->value_08),
                                HOST(payload->auxiliary_0C), result, state->phase_14);
                } else {
                    battle_model_reference_draw_with_motion(payload, -1, HOST(state->value_08),
                                HOST(payload->auxiliary_0C), state->phase_14, result);
                }
                draw_context_pop(0);
            }
            payload->output_44 = saved_output;
        }

        if (state->interval_A8 != 0 &&
            state->count_02 % state->interval_A8 == 0) {
            battle_trail_task_spawn_from_record(task);
        }
        if ((int)payload->resource_50 > 0x195DC &&
            (int)payload->resource_50 < 0x195FA) {
            battle_render_set_secondary_mode(battle_projectile_saved_mode);
        }
        state->count_02++;
        break;

    case 0xF9:
    case 0xFA:
        battle_mld_file_id_release(state->resource_24);
        {
            s16 index = state->parameter_3A;
            void *handle = HOST(state->context_04);
            u32 flags = state->flags_2C;

            if (state->value_08 != 0) {
                switch (flags & 0xF) {
                case 0:
                case 4:
                case 5:
                    break;
                default:
                battle_motion_matrix_remove_by_node(HOST(state->value_08),
                    HOST(BATTLE_OBJECT_STATE(((SkiesTask *)handle)->slots[0])->model),
                    (u16)index);
                    break;
                }
                arena_free_list0_clone(HOST(state->value_08));
            }
        }
        if (state->allocated_0C != 0) {
            battle_motion_matrix_remove_by_node(HOST(state->allocated_0C), HOST(payload->object_00), 0);
            arena_free_list0_clone(HOST(state->allocated_0C));
        }
        arena_free_list0_clone(state);
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    state->frame_00++;
    battle_command_task_abort_check(&state->callback_1C, &task->state_19);
}

/* --- 0x80041E64: spawn a two-level particle group after its start tick --- */

#define TABLE(resource) ((BattleParticleGroupSpawnTwoLevelTable *)HOST((resource)->table_8C))

/*
 * Departure from the decomp: the decomp's task view follows the 8-byte callback pointer with a
 * 0x12-byte gap, which put the flags and state at host +0x1C/+0x1D; the task is the
 * host SkiesTask (task.h), with flags and state at their retail +0x18/+0x19 and the
 * payload in slot 0 at host +0x28. The payloads, the resource and its table keep the
 * views the decomp declares, at their retail layout (decision 0010): the resource's
 * owner (+0x04) and table (+0x8C) and the child's owner (+0x04) and table (+0x20) are
 * guest addresses (guest.h), copied as they are from the resource to each child and
 * converted where the table is read; as pointers they moved the child's fields past
 * its retail 0x48 bytes. The child payload is object-shaped and allocated at
 * sizeof(BattleObject) (battle_object.h), its child pointer at host +0x50.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * State 0 waits until the resource's tick reaches the table's start, then spawns
 * limit x stride child tasks (battle_task_node_create_counted with battle_drifting_sprite_task), each with a copy of the
 * parent payload's 0x4C-byte header and a 0x48-byte child carrying randomised timing,
 * position, size and frame values, and goes to state 250; while waiting, table magic
 * 0x19729 sets flag 0x2000. States 249/250 free the resource and end the task.
 */

/* The resource's table, a guest address at +0x8C. */

void battle_particle_group_spawn_two_level(BattleParticleGroupSpawnTwoLevelTask *task) {
    BattleParticleGroupSpawnTwoLevelObject *object = task->slots[0];
    BattleParticleGroupSpawnTwoLevelResource *resource = object->resource_4C;
    switch (task->state) {
    case 0:
        if (resource->count_00 >= TABLE(resource)->start_14) {
            s16 outer, inner;
            for (outer = 0; outer < TABLE(resource)->limit_142; outer++) {
                s16 base;
                f32 random_x, random_y, random_z, random_w, angle;
                u8 index;
                if (TABLE(resource)->span_16 != 0)
                    base = game_rand() % TABLE(resource)->span_16;
                else
                    base = 0;
                {
                    f32 random = 0.000030517578125f * (f32)game_rand();
                    random_x = TABLE(resource)->scale_14C * random;
                }
                {
                    f32 random = 0.000030517578125f * (f32)game_rand();
                    random_y = TABLE(resource)->scale_150 * random;
                }
                random_z = 0.000030517578125f * (f32)game_rand();
                random_w = 0.000030517578125f * (f32)game_rand();
                angle = 0.000030517578125f * (f32)game_rand();
                if (random_w < 0.8f)
                    random_w = 0.8f;
                if (TABLE(resource)->value_3C == 8)
                    index = game_rand() % 4;
                else
                    index = TABLE(resource)->value_3C;
                angle = 360.0f * angle;
                for (inner = 0; inner < TABLE(resource)->stride_1C; inner++) {
                    BattleParticleGroupSpawnTwoLevelNode *node = battle_task_node_create_counted(battle_drifting_sprite_task);
                    BattleParticleGroupSpawnTwoLevelPayload *payload;
                    BattleParticleGroupSpawnTwoLevelChild *child;
                    arena_allocate_filled(&node->payload_24, sizeof(BattleObject), 0);
                    payload = node->payload_24;
                    payload->copy = object->copy;
                    arena_allocate_filled(&payload->child_4C, 0x48, 0);
                    child = payload->child_4C;
                    child->table_20 = resource->table_8C;
                    child->owner_04 = resource->owner_04;
                    child->start_26 = base + TABLE(resource)->angle_1E * inner;
                    child->end_28 =
                        TABLE(resource)->angle_1E * inner + base +
                        (TABLE(resource)->offset_18 - TABLE(resource)->start_14);
                    child->x_2C = TABLE(resource)->scale_144 + random_x;
                    child->y_30 = TABLE(resource)->scale_148 + random_y;
                    child->angle_10 =
                        TABLE(resource)->lower_154 - TABLE(resource)->upper_158;
                    if (child->angle_10 < 0.0f)
                        child->angle_10 *= -1.0f;
                    child->angle_10 *= random_z;
                    if (TABLE(resource)->lower_154 < TABLE(resource)->upper_158)
                        child->angle_10 += TABLE(resource)->lower_154;
                    else
                        child->angle_10 += TABLE(resource)->upper_158;
                    child->phase_14 = angle;
                    child->index_24 = index;
                    child->z_34 = TABLE(resource)->value_30 * random_w;
                    child->scale_38 = TABLE(resource)->value_34 * random_w;
                    child->scale_3C = TABLE(resource)->value_38 * random_w;
                }
            }
            task->state = 250;
            return;
        }
        switch (TABLE(resource)->magic_08) {
        case 0x19729:
            TABLE(resource)->flags_06 |= 0x2000;
            break;
        }
        break;
    case 249:
    case 250:
        arena_free_list0_clone(resource);
        task->flags |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }
    resource->count_00++;
    battle_command_task_abort_check(TABLE(resource), &task->state);
}

/* --- 0x800422D0: per-frame handler of a drifting sprite effect --- */

#define battle_drifting_sprite_task_config ((BattleDriftingSpriteTaskConfig *)HOST(state->config20))

/*
 * Departure from the decomp: the payload is the host battle object (battle_object.h): its retail
 * model reference, the work record as the host pointer at +0x50 and the retail tail
 * at host +0x58, as the decomp's view puts them. The 0x48-byte work record keeps
 * retail layout, so its owner task (+0x04) and params (+0x20) words are guest
 * addresses, converted at each use.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 references the params' resource and records it in the payload tail. At
 * the start frame state 1 sets full opacity and the fade step and places the sprite
 * between two points around the params position (world, or relative to the owner by
 * attach mode, offset in depth and height) (battle_camera_offset_from_two_points). State 3 runs until the
 * end frame: fades out over the last `divisor` frames, grows the scale to its
 * limit, jitters the sprite sideways at random and lifts it with growing speed,
 * picks the frame from its frame table (battle_effect_keyframe_value) and draws it (battle_effect_draw_quad).
 * States 0xF9/0xFA release the resource, free the work, kill the task and lower the
 * pending count.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

void battle_drifting_sprite_task(BattleDriftingSpriteTaskTask *task) {
    BattleDriftingSpriteTaskPayload *payload = task->payload24;
    BattleDriftingSpriteTaskState *state = payload->state4C;
    int variant;

    switch (task->state) {
    case 0:
        battle_mld_add_reference(battle_drifting_sprite_task_config->resource);
        task->state = 1;
        task->payload24->resource50 = battle_drifting_sprite_task_config->resource;
        task->payload24->resource54 = -1;
        /* fall through */
    case 1:
        {
            Vec3f first;
            Vec3f second;
        if (state->current >= state->end26) {
            state->value40 = battle_drifting_sprite_task_config->value15C;
            state->value40 = 0xFF;
            state->count = state->value40;
            state->value44 = battle_drifting_sprite_task_config->value28;
            state->divisor = state->count / battle_drifting_sprite_task_config->divisor;
            switch (battle_drifting_sprite_task_config->flags & 0xF) {
            case 1:
                battle_vector_copy(&battle_drifting_sprite_task_config->vector160, &first);
                battle_vector_copy(&battle_drifting_sprite_task_config->vector160, &second);
                break;
            case 0:
                battle_object_local_to_world(&battle_drifting_sprite_task_config->vector160, &first, HOST(state->angleContext));
                battle_object_local_to_world(&battle_drifting_sprite_task_config->vector160, &second, HOST(state->angleContext));
                break;
            case 4:
                battle_actor_transform_point_by_record(&battle_drifting_sprite_task_config->vector160, &first, HOST(state->angleContext));
                battle_actor_transform_point_by_record(&battle_drifting_sprite_task_config->vector160, &second, HOST(state->angleContext));
                break;
            case 5:
                battle_character_transform_point(&battle_drifting_sprite_task_config->vector160, &first, HOST(state->angleContext));
                battle_character_transform_point(&battle_drifting_sprite_task_config->vector160, &second, HOST(state->angleContext));
                break;
            default:
                break;
            }
            first.z -= state->offset2C;
            second.z += state->offset2C;
            first.y += state->offset30;
            second.y += state->offset30;
            battle_camera_offset_from_two_points(&payload->value1C, &first, &second,
                        state->value10, state->value14);
            task->state = 3;
        }
        switch (battle_drifting_sprite_task_config->resource) {
        case BATTLE_DRIFTING_SPRITE_TASK_RESOURCE_19729:
            battle_drifting_sprite_task_config->resourceFlags06 |= 0x2000;
            break;
        default:
            break;
        }
        break;
        }

    case 3:
        {
        if (state->threshold28 >= 0 && state->current >= state->threshold28) {
            task->state = 0xFA;
        } else {
            variant = 0;
            if (state->current >= state->threshold28 - battle_drifting_sprite_task_config->divisor) {
                if (state->count >= state->divisor) {
                    state->count -= state->divisor;
                } else {
                    state->count = 0;
                    task->state = 0xFA;
                }
            }
            state->value34 += state->step3C;
            if (state->value34 >= state->value38) {
                state->value34 = state->value38;
            }
            {
                f32 intensity = 1.0f;
                if ((3.0517578e-5f * (f32)game_rand()) >= 0.5f) {
                    intensity *= -1.0f;
                }
                payload->value1C = payload->value1C + intensity *
                    (battle_drifting_sprite_task_config->value24 *
                     (3.0517578e-5f * (f32)game_rand()));
                payload->value20 += state->value44;
                if ((3.0517578e-5f * (f32)game_rand()) >= 0.5f) {
                    intensity *= -1.0f;
                }
                payload->value24 = payload->value24 + intensity *
                    (battle_drifting_sprite_task_config->value2C *
                     (3.0517578e-5f * (f32)game_rand()));
                state->value44 += battle_drifting_sprite_task_config->value20;
            }
            variant = 0;
            state->result18 = ((s16 (*)(s16, s16 *, s16, s16))battle_effect_keyframe_value)(state->tick, battle_drifting_sprite_task_config->effectTable3E,
                                          battle_drifting_sprite_task_config->value13E, battle_drifting_sprite_task_config->value140);
            if (battle_drifting_sprite_task_config->flags & 0x20000000U) {
                variant = 1;
            }
            if (state->result18 < 0) {
                state->result18 = 0;
            }
            payload->value34 = state->value34;
            {
                u32 flags = battle_drifting_sprite_task_config->flags;
                int mode;
                if (flags & 0x80) {
                    mode = 1;
                } else if (flags & 0x40) {
                    mode = 2;
                } else if (flags & 0x10) {
                    mode = 3;
                } else {
                    mode = 0;
                }
                ((void (*)(int, void *, s16, f32, void *, s16, int))battle_effect_draw_quad)(variant, payload,
                            state->result18, -1.0f + ((f32)state->count /
                                            255.0f), 0, state->frame24,
                            mode);
            }
        }
        state->tick++;
        break;
        }

    case 0xF9:
    case 0xFA:
        battle_mld_file_id_release(battle_drifting_sprite_task_config->resource);
        arena_free_list0_clone(state);
        task->flags |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    state->current++;
    battle_command_task_abort_check(battle_drifting_sprite_task_config, &task->state);
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x8004281C: per-frame handler of the "SET COMMAND" command task --- */

/*
 * Departure from the decomp: the command payload (allocated 0x2C retail bytes by battle_command_set_command_start)
 * keeps retail layout, so its owner task (+0x08) and partner task (+0x0C) are guest
 * addresses, where the decomp's view put host pointers that moved the params copy
 * (+0x10) and every later field. The actors' battle object states are their host
 * pointers at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Ends when the owner's state has flag 0x200000 of +0x50. State 0 records the
 * partner (battle_character_resolve_partner), sets the hold flags the params ask for and saves the
 * owner's current command (battle_actor_effective_mode); after the params' delay it either replays
 * the saved command with the owner's status (battle_object_prepare_update, params flag 0x20000000)
 * or gives the partner the params' value with flag 0x40000000 of +0xEC, then
 * finishes (battle_character_finish_history_entry for flag 0x10000000). With params flag 0x2000 it
 * synchronises with the field save transition (battle_state +0x1CC).
 */

void battle_command_set_command_task(BattleCommandSetCommandTaskTask *task)
{
    BattleCommandSetCommandTaskPayload *payload = task->payload_24;
    ControlledObject *controlled =
        ((NestedPayload *)TASK_SLOT0((SkiesTask *)HOST(payload->owner_08)))->object_4C;
    s32 helper_flag = 0;

    if ((controlled->transition_flags_50 & 0x00200000U) != 0) {
        switch (task->state_19) {
        case 0:
            task->state_19 = 0xFA;
            break;
        case 3:
            break;
        default:
            task->state_19 = 4;
            break;
        }
    }

    switch (task->state_19) {
    case 0:
        payload->handle_0C = GUEST(battle_character_resolve_partner((SkiesTask *)HOST(payload->owner_08)));
        task->state_19 = 1;

        if ((payload->options_20 & 0x20000000U) != 0) {
            controlled->flags_EC |= 0x00080000U;
        }
        if ((payload->options_20 & 0x10000000U) != 0) {
            controlled->flags_EC |= 0x00040000U;
        }

        battle_actor_effective_mode(((SkiesTask *)HOST(payload->owner_08)), &payload->argument_02,
                    &payload->argument_04);
        payload->status_06 = (s8)controlled->status_04;
        break;

    case 1:
        if (payload->countdown_24 != 0) {
            payload->countdown_24--;
            break;
        }
        task->state_19 = 2;
        /* fall through */

    case 2:
        if ((payload->options_20 & 0x20000000U) != 0) {
            if ((payload->options_20 & 0x00000400U) != 0) {
                helper_flag = 1;
            }

            controlled->flags_EC |= 0x00000080U;
            controlled->status_5A = (u8)payload->status_06;
            battle_object_prepare_update(((SkiesTask *)HOST(payload->owner_08)), payload->argument_02,
                        payload->argument_04, helper_flag);
            controlled->flags_EC &= ~0x00000080U;
            task->state_19 = 3;
        } else if (skies_set_command_is_part(payload->options_20, payload->argument_02, payload->argument_04)) {
            /* Port addition: a mod's own move shows a part of the one who makes it, or hides it. */
            battle_slot_show_part(((BattleObject *)TASK_SLOT0((SkiesTask *)HOST(payload->owner_08)))->state->slot,
                                  payload->value_26 < 0 ? -payload->value_26 : payload->value_26,
                                  payload->value_26 > 0);
            task->state_19 = 3;
        } else {
            ControlledObject *secondary =
                ((NestedPayload *)TASK_SLOT0((SkiesTask *)HOST(payload->handle_0C)))->object_4C;
            secondary->value_18 = payload->value_26;
            secondary->flags_EC |= 0x40000000U;
            task->state_19 = 3;
        }
        break;

    case 3:
        if ((payload->options_20 & 0x10000000U) != 0) {
            battle_character_finish_history_entry(((NestedPayload *)TASK_SLOT0((SkiesTask *)HOST(payload->owner_08)))->object_4C);
        }
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;

    case 5:
        if ((battle_state.command_flags & 0x20) != 0) {
            task->state_19 = 1;
            payload->countdown_24 = 0;
        }
        break;

    case 4:
        if ((payload->options_20 & 0x20000000U) != 0) {
            controlled->flags_EC &= ~0x00080000U;
        }
        if ((payload->options_20 & 0x10000000U) != 0) {
            controlled->flags_EC &= ~0x00040000U;
        }
        /* fall through */

    case 0xFA:
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;

    default:
        break;
    }

    if ((payload->sync_flags_16 & 0x2000) != 0) {
        if ((s32)task->state_19 != 1) {
            battle_state.command_flags |= 0x10;
        }

        if ((battle_state.command_flags & 0x80) != 0 &&
            (battle_state.command_flags & 0x20) == 0) {
            if ((s32)task->state_19 == 1) {
                goto begin_synchronized_state;
            }
        }
    }
    return;

begin_synchronized_state:
    task->state_19 = 5;
}

/* --- 0x80042B10: per-frame handler of a particle burst emitter --- */

/*
 * Departure from the decomp: the payload is a host battle object (battle_object.h): its 0x4C-byte
 * model snapshot keeps retail layout (the texture word +0x08 a guest address), the
 * emitter is the host pointer at +0x50 and the retail tail is at host +0x58. The
 * 0x18C-byte emitter keeps retail layout, so its owner task (+0x04) and attachment
 * matrix (+0x08) are guest addresses; the matrix passes through a host local
 * (battle_effect_attachment_matrix_create takes a host `void **`). The children's payloads are allocated at
 * sizeof(BattleObject) instead of 0x58, with the tail's resource word as 32 bits.
 * The cleanup reads the owner's slot 0 at host +0x28 (task.h), its state at host
 * +0x50 and the state's model table (+0x154, a guest address), where the decomp
 * reads raw retail offsets.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * State 0 references the emitter's resource and records it in the payload tail;
 * state 1 attaches the emitter's matrix to its owner (battle_effect_attachment_matrix_create; mode 3 becomes
 * 0). At the start frame state 2 computes the burst origin and up to four spread
 * directions, in world space (mode 1, moving by the velocity) or through the
 * matrix. State 3 spawns spawn_count particle tasks (battle_falling_particle_task, or battle_bouncing_debris_task
 * with flag 0x200), each with the snapshot and a 0x1F0-byte particle: texture,
 * position, a random direction scaled per axis, motion values, flags, a random
 * delay, its frame table and effect axis. States 0xF9/0xFA detach and free the
 * matrix, release the resource, free the emitter, kill the task and lower the
 * pending count.
 */

void battle_particle_burst_emitter_task(BattleParticleBurstEmitterTaskTask *task)
{
    BattleParticleBurstEmitterTaskPayload *payload = task->payload_24;
    Emitter *emitter = payload->emitter_4C;
    Vec3f candidate_1;
    Vec3f candidate_0;
    Vec3f candidate_2;
    Vec3f difference_2;
    Vec3f candidate_3;
    Vec3f difference_3;
    void *cleanup_owner;
    void *transform;
    s16 cleanup_child_index;
    u32 cleanup_flags;

    switch (task->state_19) {
    case 0:
        battle_mld_add_reference(emitter->callback_28.words[2]);
        task->state_19 = 1;
        task->payload_24->registered_50 = emitter->callback_28.words[2];
        task->payload_24->status_54 = -1;
        /* fall through */
    case 1:
        task->state_19 = 2;
        switch (emitter->flags_38 & 0xF) {
        case 3:
            emitter->flags_38 &= ~0xFU;
            break;
        default:
            break;
        }
        transform = HOST(emitter->transform_08);
        battle_effect_attachment_matrix_create(emitter->flags_38, HOST(emitter->owner_04),
                    emitter->child_index_40, &transform);
        emitter->transform_08 = GUEST(transform);
        emitter->mode_24 = 0xFF;
        break;

    case 2:
        if (emitter->current_00 < emitter->end_3C) {
            break;
        }

        switch (emitter->flags_38 & 0xF) {
        case 1:
            battle_vector_copy(&emitter->velocity_44, &payload->snapshot_00.position_1C);
            battle_vector_copy(&emitter->base_50, &emitter->position_0C);
            battle_vector_copy(&emitter->base_50, &candidate_0);
            candidate_0.x *= -1.0f;
            battle_vector_copy(&candidate_0, &candidate_1);
            if ((emitter->flags_38 & 0x00080000) != 0) {
                f32 swap = candidate_0.x;
                candidate_0.x = candidate_0.z;
                candidate_0.z = swap;
                battle_vector_copy(&candidate_0, &candidate_2);
                candidate_0.z *= -1.0f;
                battle_vector_copy(&candidate_0, &candidate_3);
            }

            emitter->position_0C.x += emitter->velocity_44.x;
            candidate_3.x += emitter->velocity_44.x;
            candidate_1.x += emitter->velocity_44.x;
            candidate_2.x += emitter->velocity_44.x;
            emitter->position_0C.y += emitter->velocity_44.y;
            candidate_3.y += emitter->velocity_44.y;
            candidate_1.y += emitter->velocity_44.y;
            candidate_2.y += emitter->velocity_44.y;
            emitter->position_0C.z += emitter->velocity_44.z;
            candidate_3.z += emitter->velocity_44.z;
            candidate_1.z += emitter->velocity_44.z;
            candidate_2.z += emitter->velocity_44.z;
            break;

        default:
            battle_point_transform_optional(&emitter->velocity_44,
                        &payload->snapshot_00.position_1C,
                        HOST(emitter->transform_08));
            battle_point_transform_optional(&emitter->base_50, &emitter->position_0C,
                        HOST(emitter->transform_08));
            battle_vector_copy(&emitter->base_50, &candidate_0);
            candidate_0.x *= -1.0f;
            battle_point_transform_optional(&candidate_0, &candidate_1, HOST(emitter->transform_08));
            if ((emitter->flags_38 & 0x00080000) != 0) {
                f32 swap = candidate_0.x;
                candidate_0.x = candidate_0.z;
                candidate_0.z = swap;
                battle_point_transform_optional(&candidate_0, &candidate_2, HOST(emitter->transform_08));
                candidate_0.z *= -1.0f;
                battle_point_transform_optional(&candidate_0, &candidate_3, HOST(emitter->transform_08));
            }
            break;
        }
        task->state_19 = 3;
        /* fall through */

    case 3: {
        s16 i;

        task->state_19 = 0xFA;
        if (emitter->transform_08 == 0 && (emitter->flags_38 & 0xF) != 1) {
            break;
        }

        battle_vector_subtract(&payload->snapshot_00.position_1C,
                    &emitter->position_0C, &emitter->direction_18);
        battle_vector_subtract(&payload->snapshot_00.position_1C,
                    &candidate_1, &candidate_0);
        if ((emitter->flags_38 & 0x00080000) != 0) {
            battle_vector_subtract(&payload->snapshot_00.position_1C,
                        &candidate_2, &difference_2);
            battle_vector_subtract(&payload->snapshot_00.position_1C,
                        &candidate_3, &difference_3);
        }

        for (i = 0; i < emitter->spawn_count_5C; i++) {
            ChildTask *child_task;
            ChildState *child;

            if ((emitter->flags_38 & 0x200) != 0) {
                child_task = battle_task_node_create_counted(battle_bouncing_debris_task);
            } else {
                child_task = battle_task_node_create_counted(battle_falling_particle_task);
            }
            arena_allocate_filled(&child_task->payload_24, sizeof(BattleObject), 0);
            arena_allocate_filled(&child_task->payload_24->state_4C, 0x1F0, 0);
            child_task->payload_24->snapshot_00 = payload->snapshot_00;
            child = child_task->payload_24->state_4C;

            child->snapshot_field_38 = payload->snapshot_00.field_08;
            battle_vector_copy(&payload->snapshot_00.position_1C, &child->position_08);
            child->callback_1E0 = emitter->callback_28;
            child->context_flags_44 = emitter->flags_38;

            if ((emitter->flags_38 & 0x00080000) != 0) {
                switch (game_rand() % 4) {
                case 0: battle_vector_copy(&emitter->direction_18, &child->direction_14); break;
                case 1: battle_vector_copy(&candidate_0, &child->direction_14); break;
                case 2: battle_vector_copy(&difference_2, &child->direction_14); break;
                case 3: battle_vector_copy(&difference_3, &child->direction_14); break;
                }
            } else if ((game_rand() % 2) != 0) {
                battle_vector_copy(&emitter->direction_18, &child->direction_14);
            } else {
                battle_vector_copy(&candidate_0, &child->direction_14);
            }

            child->direction_14.x *= emitter->direction_scale_70.x;
            child->direction_14.y *= emitter->direction_scale_70.y;
            child->direction_14.z *= emitter->direction_scale_70.z;
            child->direction_14.x *=
                3.0517578e-5f * (f32)game_rand();
            child->direction_14.y *=
                3.0517578e-5f * (f32)game_rand();
            child->direction_14.z *=
                3.0517578e-5f * (f32)game_rand();

            child->motion_2C = emitter->child_motion_7C.x;
            child->scale_30 = emitter->child_motion_7C.y;
            child->initial_34 = emitter->child_motion_7C.z;
            if ((emitter->flags_38 & 0x00008000) == 0) {
                child->flags_40 = 0xA0000000;
                child->child_value_4C = 3;
            }
            if ((emitter->flags_38 & 0x20000000) != 0) {
                child->flags_40 |= 0x10000000U;
            }

            if (emitter->random_delay_5E == 0) {
                child->delay_02 = 0;
            } else {
                child->delay_02 = game_rand() % emitter->random_delay_5E;
            }
            child->end_04 = emitter->child_value_3E;
            child->phase_48 = 0xFF;
            if (0.0f != emitter->phase_divisor_64) {
                child->phase_limit_49 =
                    (u8)(s32)(255.0f / emitter->phase_divisor_64);
            } else {
                child->phase_limit_49 = 5;
            }
            child->blob_tail_1D4 = emitter->blob_tail_188;
            child->blob_tail_1D6 = emitter->blob_tail_18A;
            memcpy(child->blob_D4, emitter->child_blob_88, 0x100);

            if ((emitter->flags_38 & 0x200) != 0) {
                switch (emitter->effect_axis_60) {
                case 0:
                    child->flags_40 |= 0x02000000U;
                    child->effect_x_98 = emitter->effect_amount_68;
                    break;
                case 1:
                    child->flags_40 |= 0x01000000U;
                    child->effect_y_9C = emitter->effect_amount_68;
                    break;
                case 2:
                    child->flags_40 |= 0x00800000U;
                    child->effect_z_A0 = emitter->effect_amount_68;
                    break;
                case 3:
                    child->flags_40 |= 0x00400000U;
                    switch (game_rand() % 3) {
                    case 0: child->effect_x_98 = emitter->effect_amount_68; break;
                    case 1: child->effect_y_9C = emitter->effect_amount_68; break;
                    case 2: child->effect_z_A0 = emitter->effect_amount_68; break;
                    }
                    break;
                }
            }
            child->value_50 = emitter->child_value_6C;
            child->helper_1DC = emitter->callback_28.words[2];
        }
        break;
    }

    case 0xF9:
    case 0xFA:
        cleanup_child_index = emitter->child_index_40;
        cleanup_owner = HOST(emitter->owner_04);
        cleanup_flags = emitter->flags_38;
        if (emitter->transform_08 != 0) {
            switch (cleanup_flags & 0xF) {
            case 0:
            case 4:
            case 5:
                break;
            default:
                battle_motion_matrix_remove_by_node(HOST(emitter->transform_08),
                    HOST(BATTLE_OBJECT_STATE(((SkiesTask *)cleanup_owner)->slots[0])->model),
                    (u16)cleanup_child_index);
                break;
            }
            arena_free_list0_clone(HOST(emitter->transform_08));
        }
        battle_mld_file_id_release(emitter->callback_28.words[2]);
        arena_free_list0_clone(emitter);
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    }

    emitter->current_00++;
    battle_command_task_abort_check(&emitter->callback_28, &task->state_19);
}

/* --- 0x8004335C: per-frame handler of a falling, bouncing model piece --- */

/*
 * Departure from the decomp: the payload is the host battle object (battle_object.h): the work
 * record is the host pointer at +0x50 and the retail tail (+0x50 resource id, +0x54
 * marker) is at host +0x58, the id 32 bits where the decomp declares a pointer. The
 * 0xE0-byte work record keeps retail layout, so its texture (+0x38) and object
 * (+0x50) words are guest addresses. battle_fragments_draw is declared and called in its
 * definition's order (amount first); the decomp's (f32 *, f32) order is the same
 * PowerPC registers only.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); "Caller-side parameter interleaving"; Decision 0008;
 * Decision 0010.
 *
 * State 0 references the work's resource and records it in the payload tail. From
 * the start frame the piece moves by its velocity under gravity and drag and fades
 * out after the end frame. With flag 0x04000000 it bounces on the ground height
 * (flag 0x80000000, float_store_zero_return_one), moves its object, spins it by the velocity when
 * enabled, and draws it with its texture and an effect amount from the opacity
 * (battle_fragments_draw, battle_character_pop_draw_context). With flag 0x20000000 it ends after its bounce limit.
 * States 0xF9/0xFA release the resource, free the work, kill the task and lower the
 * pending count.
 */

void battle_falling_model_piece_task(BattleFallingModelPieceTaskTask *task) {
    BattleFallingModelPieceTaskPayload *payload = task->payload;
    BattleFallingModelPieceTaskState *state = payload->state4C;

    switch (task->state) {
    case 0:
        ((void * (*)(s32))battle_mld_add_reference)(state->resourceD0);
        task->state = 1;
        task->payload->resource50 = state->resourceD0;
        task->payload->resource54 = -1;
        /* fall through */
    case 1:
        if (state->current < state->start) {
            break;
        }
        task->state = 2;
        battle_vector_copy(&state->value14, &state->value20);
        /* fall through */
    case 2:
        state->value8 += state->value20;
        state->valueC += state->value24;
        state->value10 += state->value28;
        if (state->flags40 & 0x04000000) {
            state->value24 += state->step2C;
        } else {
            state->value20 *= state->scale30;
            state->value24 += state->step2C;
            state->value28 *= state->scale30;
        }

        if (state->current >= state->end) {
            if (state->phase44 <= state->phaseLimit45) {
                state->phase44 = 0;
                task->state = 0xFA;
            } else {
                state->phase44 -= state->phaseLimit45;
            }
        }

        if (state->flags40 & 0x04000000) {
            if (state->flags40 & 0x80000000) {
                float_store_zero_return_one(&payload->vector20, state->value8, state->value10);
                if (payload->vector20.x >= state->valueC) {
                    state->value20 *= state->scale30;
                    state->value28 *= state->scale30;
                    state->valueC = payload->vector20.x;
                    state->value18 *= state->scale30;
                    state->value24 = state->value18;
                    if (state->value24 < 0.000030517578125f) {
                        state->value24 *= -1.0f;
                    }
                    state->bounce46++;
                }
            }
            battle_vector_copy(&state->value8, &((BattleFallingModelPieceTaskObject *)HOST(state->object50))->position18.x);
            if (state->enabledD4 != 0) {
                f32 scale = 10.0f;
                f32 factor = 182.04445f;
                ((BattleFallingModelPieceTaskObject *)HOST(state->object50))->output30 +=
                    (f32)(s32)(factor * (scale * state->value20));
                ((BattleFallingModelPieceTaskObject *)HOST(state->object50))->output34 +=
                    (f32)(s32)(factor * (scale * state->value24));
                ((BattleFallingModelPieceTaskObject *)HOST(state->object50))->output38 +=
                    (f32)(s32)(factor * (scale * state->value28));
            }
            {
                u32 record[10];
                render_texture_select_list(HOST(state->resource38));
                draw_context_init_default(record);
                if (draw_context_push(record) != 0) {
                    f32 amount = ((f32)state->phase44 + -255.0f) / 255.0f;
                    battle_fragments_draw(amount, (f32 *)&state->effect4C);
                    battle_character_pop_draw_context();
                }
            }
        }
        state->tickCC++;
        break;
    case 0xF9:
    case 0xFA:
        ((void * (*)(s32))battle_mld_file_id_release)(state->resourceD0);
        arena_free_list0_clone(state);
        task->flags |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    state->current++;
    if (state->flags40 & 0x20000000) {
        if (state->bounce46 >= state->bounceLimit48) {
            state->current = state->end;
        }
    }
    battle_command_task_abort_check(&state->callbackD8, &task->state);
}

/* --- 0x80043730: per-frame handler of a falling, bouncing particle --- */

/*
 * Departure from the decomp: the payload is a host battle object (battle_object.h): its texture
 * word (+0x08) is a guest address, the particle is the host pointer at +0x50 and
 * the retail tail (+0x50 resource id, +0x54 marker) is at host +0x58, where the
 * decomp's `void *` id would move the marker. The 0x1E8-byte particle (battle_particle_burst_emitter_task,
 * battle_particle_spawn_trailing_copy) keeps retail layout, so its texture (+0x38) and object (+0x58) words
 * are guest addresses. The local draw packet's +0x30 word is battle_draw_camera_facing_quad's 32-bit
 * roll, not a pointer, so the packet's later fields line up with battle_draw_camera_facing_quad's host
 * view. battle_fragments_draw is declared and called in its definition's order (amount
 * first); the decomp's (f32 *, f32) order is the same PowerPC registers only.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); "Caller-side parameter interleaving"; Decision 0008;
 * Decision 0010.
 *
 * State 0 references the particle's resource (battle_mld_add_reference) and records it in the
 * payload tail. From its start frame the particle moves by its velocity under
 * gravity and drag, fades out after its end frame or below the floor, and (flag
 * 0x80000000) bounces on the ground height (float_store_zero_return_one). With flag 0x04000000 it
 * moves its object and draws the payload's model with an effect amount; otherwise
 * it picks the frame from its frame table (battle_effect_keyframe_value) and draws a billboard with
 * its texture (battle_draw_camera_facing_quad), spawning a trailing copy (battle_particle_spawn_trailing_copy) with flag
 * 0x08000000. States 0xF9/0xFA release the resource, free the particle, kill the
 * task and lower the pending count.
 */

static inline int BattleFallingParticleTaskEffectType(u32 flags) {
    if (flags & 0x80) return 1;
    if (flags & 0x40) return 2;
    if (flags & 0x10) return 3;
    return 0;
}

void battle_falling_particle_task(BattleFallingParticleTaskTask *task) {
    BattleFallingParticleTaskPayload *payload = task->payload;
    Particle *particle = payload->particle;
    RenderState record;
    EffectPacket packet;
    int mode;
    s32 i;

    switch (task->state) {
    case 0:
        battle_mld_add_reference(particle->resource1DC);
        task->state = 1;
        task->payload->handle = particle->resource1DC;
        task->payload->value = -1;
        /* fall through */
    case 1:
        if (particle->current < particle->start) {
            break;
        }
        task->state = 2;
        battle_vector_copy(&particle->base14, &particle->velocity20);
        /* fall through */
    case 2:
        particle->position8.x += particle->velocity20.x;
        particle->position8.y += particle->velocity20.y;
        particle->position8.z += particle->velocity20.z;
        if (particle->flags40 & 0x04000000) {
            particle->velocity20.y += particle->step2C;
        } else {
            particle->velocity20.x *= particle->scale30;
            particle->velocity20.y += particle->step2C;
            particle->velocity20.z *= particle->scale30;
        }

        if (particle->current >= particle->end || particle->position8.y < 0.0f) {
            if (particle->alpha48 <= particle->alphaStep49) {
                particle->alpha48 = 0;
                task->state = 0xFA;
            } else {
                particle->alpha48 -= particle->alphaStep49;
            }
        }

        if (particle->flags40 & 0x04000000) {
            if (particle->flags40 & 0x80000000) {
                float_store_zero_return_one(&payload->vector20, particle->position8.x, particle->position8.z);
                if (payload->vector20.x >= particle->position8.y) {
                    particle->velocity20.x *= particle->scale30;
                    particle->velocity20.z *= particle->scale30;
                    particle->position8.y = payload->vector20.x;
                    particle->base14.y *= particle->scale30;
                    particle->velocity20.y = particle->base14.y;
                    if (particle->velocity20.y < 0.0f) {
                        particle->velocity20.y *= -1.0f;
                    }
                    particle->bounce4A++;
                }
            }
            battle_vector_copy(&particle->position8, &((struct Object *)HOST(particle->object58))->position18);
            {
                render_texture_select_list(HOST(payload->resource8));
                draw_context_init_default(&record);
                if (draw_context_push(&record) != 0) {
                    f32 amount = (-255.0f + (f32)particle->alpha48) / 255.0f;
                    battle_fragments_draw(amount, &particle->effect54);
                    battle_character_pop_draw_context();
                }
            }
        } else {
            particle->index3C = ((s16 (*)(s16, s16 *, s16, s16))battle_effect_keyframe_value)(particle->tick1D8, &particle->first1D4 - 0x80,
                                            particle->first1D4, particle->last1D6);
            if (particle->flags40 & 0x80000000) {
                float_store_zero_return_one(&payload->vector20, particle->position8.x, particle->position8.z);
                if (payload->vector20.x >= particle->position8.y) {
                    particle->position8.y = payload->vector20.x;
                    particle->velocity20.y = particle->base14.y * particle->scale30;
                    if (particle->velocity20.y < 0.0f) {
                        particle->velocity20.y *= -1.0f;
                    }
                    particle->bounce4A++;
                }
            }
            draw_context_init_default(&record);
            battle_draw_record_init_constants(&record.values[1]);
            if (particle->flags40 & 0x10000000) {
                record.values[7] = 8;
                record.values[8] = 10;
            }
            mode = BattleFallingParticleTaskEffectType(particle->flags44);
            if (draw_context_push(&record) != 0) {
                memset(&packet, 0, sizeof(packet));
                packet.state_38 = 0;
                packet.lower = particle->size34;
                packet.upper = particle->size34;
                packet.owner = HOST(particle->owner38);
                if (particle->index3C < 0) {
                    particle->index3C = 0;
                }
                packet.count = particle->index3C;
                battle_camera_copy_eye(&packet.direction);
                for (i = 0; i < 4; i++) {
                    packet.colors[i].red = 0xff;
                    packet.colors[i].green = 0xff;
                    packet.colors[i].blue = 0xff;
                    packet.colors[i].alpha = 0xff;
                    packet.colors[i].red = particle->alpha48;
                }
                battle_vector_copy(&particle->position8, &packet.position);
                battle_draw_camera_facing_quad(&packet, 0, 0, mode);
                draw_context_pop(0);
            }
            if (particle->flags40 & 0x08000000) {
                ((void (*)(Particle *, s16))battle_particle_spawn_trailing_copy)(particle, 10);
            }
        }
        particle->tick1D8++;
        break;
    case 0xF9:
    case 0xFA:
        battle_mld_file_id_release(particle->resource1DC);
        arena_free_list0_clone(particle);
        task->flags |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    particle->current++;
    if (particle->flags40 & 0x20000000) {
        if (particle->bounce4A >= particle->bounceLimit4C) {
            particle->current = particle->end;
        }
    }
    battle_command_task_abort_check(&particle->callback1E0, &task->state);
}

/* --- 0x80043C24: per-frame handler of an animated sprite ring --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the payload is a host battle object (battle_object.h): its texture word
 * (+0x08, an animated texture list whose frame count is at +0x04) is a guest
 * address, the work record is the host pointer at +0x50 and the retail tail (+0x50
 * resource id, +0x54 marker) is at host +0x58, where the decomp's `void *` id would
 * move the marker. The 0x7C-byte work record keeps retail layout: its owner task
 * (+0x04) and attachment matrix (+0x08) are guest addresses, and its resource word
 * (+0x2C) is a 32-bit id the decomp declares as a pointer. The matrix passes
 * through a host local (battle_effect_attachment_matrix_create takes a host `void **`), and the owner's state
 * model table (+0x154) is a guest address. The local draw packet's +0x30 word is
 * battle_draw_camera_facing_quad's 32-bit roll, so the packet lines up with battle_draw_camera_facing_quad's host view.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 references the work's resource and records it in the payload tail. At the
 * start frame it sets full opacity and the fade step, picks a random first texture
 * frame, attaches the matrix to the owner (battle_effect_attachment_matrix_create) and converts the ring
 * rotation to angle units. Each frame until the end it fades out over the last
 * `divisor` frames, advances the texture frame (wrapping at the texture's count)
 * and draws `count` billboards (battle_draw_camera_facing_quad) evenly around the ring (vector_yz_rotate_then_apply_rotation),
 * in world space (mode 1) or through the matrix; the height, speed, spread and
 * scale grow by their steps and the ring turns. States 0xF9/0xFA release the
 * resource, detach and free the matrix, free the work, kill the task and lower the
 * pending count.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline void battle_animated_sprite_ring_task_release_transform(u32 flags, BattleAnimatedSpriteRingTaskTask *owner, int selector_wide, void **handle)
{
    s16 selector = (s16)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    void *transform = *handle;
    if (transform != 0) {
        switch (flags & 15) {
        case 0: case 4: case 5: break;
        default:
            battle_motion_matrix_remove_by_node(transform, HOST(*(GuestPtr *)((u8 *)owner->payload->resource + 0x154)), (u16)selector);
            break;
        }
        arena_free_list0_clone(*handle);
    }
}
void battle_animated_sprite_ring_task(BattleAnimatedSpriteRingTaskTask *task) {
    BattleAnimatedSpriteRingTaskPayload *payload = task->payload;
    BattleAnimatedSpriteRingTaskResource *resource = payload->resource;
    int mode;
    void *transform;

    switch (task->state) {
    case 0:
        battle_mld_add_reference(resource->handle);
        task->state = 1;
        task->payload->handle = resource->handle;
        task->payload->value = -1;
        /* fall through */
    case 1:
        if (resource->current < resource->start) {
            break;
        }
        task->state = 2;
        resource->alpha = 0xff;
        resource->alpha_step = (u8)(0xff / resource->divisor);

        {
            f32 random = 3.0517578e-5f * (f32)game_rand();
            resource->index = (s16)((f32)(((Owner *)HOST(payload->owner))->count - 1) * random);
        }
        transform = HOST(resource->transform);
        battle_effect_attachment_matrix_create(resource->flags, HOST(resource->context), resource->transform_index, &transform);
        resource->transform = GUEST(transform);
        resource->rotation[0] = (s32)(182.04445f * resource->degrees.x);
        resource->rotation[1] = (s32)(182.04445f * resource->degrees.y);
        resource->rotation[2] = (s32)(182.04445f * resource->degrees.z);
        break;
    case 2: {
        RenderState state;
        EffectPacket packet;
        Vec3f random;
        s16 i;

        if (resource->end >= 0 && resource->current >= resource->end) {
            task->state = 0xfa;
            break;
        }
        if (resource->current >= resource->end - resource->divisor) {
            if (resource->alpha >= resource->alpha_step) {
                resource->alpha -= resource->alpha_step;
            } else {
                resource->alpha = 0;
                task->state = 0xfa;
            }
        }

        draw_context_init_default(&state);
        if ((resource->flags & 0x20000000) != 0) {
            state.values[7] = 8;
            state.values[8] = 10;
        }
        mode = EffectType(resource->flags);
        if ((s8)mode == 0) {
            ((f32 *)state.values)[3] = (f32)resource->alpha / 255.0f;
            ((f32 *)state.values)[4] = 1.0f;
            ((f32 *)state.values)[5] = 1.0f;
            ((f32 *)state.values)[6] = 1.0f;
        }
        if (draw_context_push(&state) != 0) {
            memset(&packet, 0, sizeof(packet));
            packet.state_38 = 0;
            packet.lower = resource->scale;
            packet.upper = resource->scale;
            packet.owner = HOST(payload->owner);
            packet.count = resource->index;
            battle_camera_copy_eye(&packet.direction);
            packet.colors[0].red = 0xff;
            packet.colors[0].green = 0xff;
            packet.colors[0].blue = 0xff;
            packet.colors[0].alpha = 0xff;
            packet.colors[0].red = resource->alpha;
            packet.colors[1].red = 0xff;
            packet.colors[1].green = 0xff;
            packet.colors[1].blue = 0xff;
            packet.colors[1].alpha = 0xff;
            packet.colors[1].red = resource->alpha;
            packet.colors[2].red = 0xff;
            packet.colors[2].green = 0xff;
            packet.colors[2].blue = 0xff;
            packet.colors[2].alpha = 0xff;
            packet.colors[2].red = resource->alpha;
            packet.colors[3].red = 0xff;
            packet.colors[3].green = 0xff;
            packet.colors[3].blue = 0xff;
            packet.colors[3].alpha = 0xff;
            packet.colors[3].red = resource->alpha;
            resource->index++;
            if (resource->index >= ((Owner *)HOST(payload->owner))->count) {
                resource->index = 0;
            }
            for (i = 0; i < resource->count; i++) {
                vector_yz_rotate_then_apply_rotation(&random, resource->rotation,
                    resource->base + (f32)i * (360.0f / (f32)resource->count),
                    resource->variation, resource->elevation);
                random.x += resource->position.x;
                random.y += resource->position.y;
                random.z += resource->position.z;
                switch (resource->flags & 0xf) {
                case 1: battle_vector_copy(&random, &packet.position); break;
                default: battle_point_transform_optional(&random, &packet.position, HOST(resource->transform)); break;
                }
                battle_draw_camera_facing_quad(&packet, 0, 0, mode);
            }
            resource->elevation += resource->y_velocity;
            resource->y_velocity += resource->y_accel;
            resource->variation += resource->variation_step;
            resource->scale += resource->scale_step;
            ((int (*)(void *))draw_context_pop)(0);
        }
        resource->base += resource->base_step;
        break;
    }
    case 0xf9:
    case 0xfa:
        battle_mld_file_id_release(resource->handle);
        transform = HOST(resource->transform);
        battle_animated_sprite_ring_task_release_transform(resource->flags, (BattleAnimatedSpriteRingTaskTask *)HOST(resource->context), resource->transform_index, &transform);
        arena_free_list0_clone(resource);
        task->flags |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    resource->current++;
    battle_command_task_abort_check(&resource->callback, &task->state);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80044178: per-frame handler of a rising animated sprite ring --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the payload is a host battle object (battle_object.h): its texture
 * word (+0x08, an animated texture list whose frame count is at +0x04) is a guest
 * address, the work record is the host pointer at +0x50 and the retail tail (+0x50
 * resource id, +0x54 marker) is at host +0x58, where the decomp's `void *` id would
 * move the marker. The 0x54-byte work record keeps retail layout: its owner task
 * (+0x04) is a guest address and its resource word (+0x18) is a 32-bit id the
 * decomp declares as a pointer. The local draw packet's +0x30 word is battle_draw_camera_facing_quad's
 * 32-bit roll, so the packet lines up with battle_draw_camera_facing_quad's host view.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 references the work's resource and records it in the payload tail. At the
 * start frame it sets full opacity and the fade step, then picks a random first
 * texture frame. Each frame until the end it fades out over the last `divisor`
 * frames, advances the texture frame (wrapping at the texture's count), places the
 * ring centre in world space (mode 1) or relative to the owner (battle_object_local_to_world) and
 * draws `count` billboards (battle_draw_camera_facing_quad) evenly around it (vector_z_rotate_by_mode); the ring
 * rises with growing speed and turns. States 0xF9/0xFA release the resource, free
 * the work, kill the task and lower the pending count.
 */

void battle_rising_sprite_ring_task(BattleRisingSpriteRingTaskTask *task) {
    BattleRisingSpriteRingTaskPayload *payload = task->payload;
    BattleRisingSpriteRingTaskResource *resource = payload->resource;
    int mode;

    switch (task->state) {
    case 0:
        battle_mld_add_reference(resource->handle);
        task->state = 1;
        task->payload->handle = resource->handle;
        task->payload->value = -1;
        /* fall through */
    case 1:
        if (resource->current < resource->start) {
            break;
        }
        task->state = 2;
        resource->alpha = 0xff;
        resource->alpha_step = (u8)(0xff / resource->divisor);
        break;
    case 2:
        task->state = 3;
        {
            f32 random = 3.0517578e-5f * (f32)game_rand();
            resource->index = (s16)((f32)(((Owner *)HOST(payload->owner))->count - 1) * random);
        }
        break;
    case 3: {
        RenderState state;
        EffectPacket packet;
        Vec3f random;
        Vec3f base;
        s16 i;

        if (resource->end >= 0 && resource->current >= resource->end) {
            task->state = 0xfa;
            break;
        }
        if (resource->current >= resource->end - resource->divisor) {
            if (resource->alpha >= resource->alpha_step) {
                resource->alpha -= resource->alpha_step;
            } else {
                resource->alpha = 0;
                task->state = 0xfa;
            }
        }

        draw_context_init_default(&state);
        if ((resource->flags & 0x20000000) != 0) {
            state.values[7] = 8;
            state.values[8] = 10;
        }
        mode = EffectType(resource->flags);
        if (draw_context_push(&state) != 0) {
            memset(&packet, 0, sizeof(packet));
            packet.state_38 = 0;
            packet.lower = resource->scale;
            packet.upper = resource->scale;
            packet.owner = HOST(payload->owner);
            packet.count = resource->index;
            battle_camera_copy_eye(&packet.direction);
            packet.colors[0].red = 0xff;
            packet.colors[0].green = 0xff;
            packet.colors[0].blue = 0xff;
            packet.colors[0].alpha = 0xff;
            packet.colors[0].red = resource->alpha;
            packet.colors[1].red = 0xff;
            packet.colors[1].green = 0xff;
            packet.colors[1].blue = 0xff;
            packet.colors[1].alpha = 0xff;
            packet.colors[1].red = resource->alpha;
            packet.colors[2].red = 0xff;
            packet.colors[2].green = 0xff;
            packet.colors[2].blue = 0xff;
            packet.colors[2].alpha = 0xff;
            packet.colors[2].red = resource->alpha;
            packet.colors[3].red = 0xff;
            packet.colors[3].green = 0xff;
            packet.colors[3].blue = 0xff;
            packet.colors[3].alpha = 0xff;
            packet.colors[3].red = resource->alpha;
            resource->index++;
            if (resource->index >= ((Owner *)HOST(payload->owner))->count) {
                resource->index = 0;
            }
            switch(resource->flags & 0xf) {
            case 1:
                battle_vector_copy(&resource->position, &base);
                break;
            default:
                battle_object_local_to_world(&resource->position, &base, HOST(resource->transform));
                break;
            }
            for (i = 0; i < resource->count; i++) {
                vector_z_rotate_by_mode(&random, 0, 0.01f,
                             resource->base +
                                 (f32)i * (360.0f / (f32)resource->count),
                             resource->variation);
                payload->position.x = random.x + base.x;
                payload->position.y = random.y + base.y;
                payload->position.z = random.z + base.z;
                battle_vector_copy(&payload->position, &packet.position);
                battle_draw_camera_facing_quad(&packet, 0, 0, mode);
            }
            resource->position.y += resource->y_velocity;
            resource->y_velocity += resource->y_accel;
            ((int (*)(void *))draw_context_pop)(0);
        }
        resource->base += resource->base_step;
        break;
    }
    case 0xf9:
    case 0xfa:
        battle_mld_file_id_release(resource->handle);
        arena_free_list0_clone(resource);
        task->flags |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    resource->current++;
    battle_command_task_abort_check(&resource->callback, &task->state);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800445D4: per-frame handler of a drifting animated sprite --- */

#define STATE_OBJECT(state) ((BattleDriftingAnimatedSpriteTaskObject *)HOST((state)->object))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the payload is a host battle object (battle_object.h): its texture word
 * (+0x08, an animated texture list whose frame count is at +0x04) and the +0x30
 * word are guest addresses in the retail model reference, the work record is the
 * host pointer at +0x50 and the retail tail at host +0x58. The 0x6C-byte work
 * record keeps retail layout, so its owner task (+0x04) and joint matrix (+0x08)
 * words are guest addresses. The owner task's slot 0 and state are where the
 * decomp's views put them (host +0x28, +0x50), and the state's model table (+0x154)
 * is a guest address.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * BattleDriftingAnimatedSpriteTaskState 0 references the work's resource and records it in the payload tail. At the
 * start frame state 1 builds a joint matrix on the owner's model for attach mode 2
 * (battle_motion_matrix_push) and sets the opacity and fade step. BattleDriftingAnimatedSpriteTaskState 2 places the sprite once,
 * through the joint matrix (then released) or relative to the owner by attach mode,
 * or in world space, and picks a random first texture frame. BattleDriftingAnimatedSpriteTaskState 3 runs until the
 * end frame: fades out over the last `divisor` frames, grows the scale to its
 * limit, jitters the sprite sideways at random and lifts it with growing speed,
 * advances the texture frame and draws it (battle_effect_draw_quad). States 0xF9/0xFA release
 * the resource, free the work, kill the task and lower the pending count.
 */

void battle_drifting_animated_sprite_task(BattleDriftingAnimatedSpriteTaskTask *task) {
    BattleDriftingAnimatedSpriteTaskPayload *payload = task->payload;
    BattleDriftingAnimatedSpriteTaskState *state = (BattleDriftingAnimatedSpriteTaskState *)payload->state;

    switch (task->state) {
    case 0:
        ((void * (*)(s32))battle_mld_add_reference)((s32)state->resource);
        task->state = 1;
        task->payload->handle = state->resource;
        task->payload->handle_status = -1;
    case 1:
        if (state->current < state->end) {
            break;
        }
        task->state = 2;
        if ((state->flags & 0xf) == 2) {
            state->handle = GUEST(arena_allocate_tracked(0x40));
            battle_motion_matrix_push(HOST(state->handle), HOST(STATE_OBJECT(state)->field_24->field_4c->field_154),
                        (u16)state->index, 0);
        }
        if (state->frame_limit == 0 || state->frame_limit > 0xff) {
            state->frame_limit = 0xff;
        }
        state->alpha = (u8)state->frame_limit;
        state->alpha_step = (u8)(state->alpha / state->divisor);
        break;
    case 2:
        task->state = 3;
        if (state->handle != 0) {
            battle_motion_matrix_remove_by_node(HOST(state->handle), HOST(STATE_OBJECT(state)->field_24->field_4c->field_154),
                        (u16)state->index);
            battle_point_transform_optional(&state->position, &payload->position, HOST(state->handle));
            arena_free_list0_clone(HOST(state->handle));
        } else {
            switch (state->flags & 0xf) {
            case 3:
                battle_character_aim_at_last_node(&state->position, &payload->position, HOST(state->object));
                break;
            case 0:
                battle_object_local_to_world(&state->position, &payload->position, HOST(state->object));
                break;
            case 4:
                battle_actor_transform_point_by_record(&state->position, &payload->position, HOST(state->object));
                break;
            case 5:
                battle_character_transform_point(&state->position, &payload->position, HOST(state->object));
                break;
            case 1:
                battle_vector_copy(&state->position, &payload->position);
                break;
            default:
                break;
            }
        }
        {
            f32 random = 3.0517578e-5f * (f32)game_rand();
            state->count = (s16)((f32)(((PayloadObject *)HOST(payload->field_08))->limit - 1) * random);
        }
        break;
    case 3: {
        s16 delay = state->delay;
        if (delay >= 0 && state->current >= delay) {
            task->state = 0xfa;
        } else {
            if (state->current >= state->delay - state->divisor) {
                if (state->alpha >= state->alpha_step) {
                    state->alpha -= state->alpha_step;
                } else {
                    state->alpha = 0;
                    task->state = 0xfa;
                }
            }
            state->timer += state->step;
            if (state->timer >= state->limit) {
                state->timer = state->limit;
            }
            {
                f32 random_scale = 1.0f;
                if ((3.0517578e-5f * (f32)game_rand()) >= 0.5f) {
                    random_scale *= -1.0f;
                }
                payload->position.x =
                    payload->position.x +
                    random_scale * (state->velocity_x * (3.0517578e-5f * (f32)game_rand()));
                payload->position.y += state->velocity_y;
                if ((3.0517578e-5f * (f32)game_rand()) >= 0.5f) {
                    random_scale *= -1.0f;
                }
                payload->position.z =
                    payload->position.z +
                    random_scale * (state->velocity_z * (3.0517578e-5f * (f32)game_rand()));
                state->velocity_y += state->scale;
            }
            {
                int variant = 0;
                if ((state->flags & 0x20000000) != 0) {
                    variant = 1;
                }
                if (state->count < 0) {
                    state->count = 0;
                }
                payload->scale = state->timer;
                state->count++;
                if ((u32)state->count >= ((PayloadObject *)HOST(payload->field_08))->limit) {
                    state->count = 0;
                }
                {
                    u32 selector;
                    if (state->flags & 0x80) {
                        selector = 1;
                    } else if (state->flags & 0x40) {
                        selector = 2;
                    } else if (state->flags & 0x10) {
                        selector = 3;
                    } else {
                        selector = 0;
                    }
                    ((void (*)(int, BattleDriftingAnimatedSpriteTaskPayload *, s16, f32, void *, s16, int))battle_effect_draw_quad)(variant, payload, state->count, ((f32)(u32)state->alpha / 255.0f) + (-1.0f), 0, state->frame,
                                selector);
                }
            }
        }
    } break;
    case 0xf9:
    case 0xfa:
        ((void * (*)(s32))battle_mld_file_id_release)((s32)state->resource);
        arena_free_list0_clone(state);
        task->flags |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    state->current++;
    battle_command_task_abort_check(&state->pad_20, &task->state);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80044B24: per-frame handler of an attached effect model or sprite --- */

/*
 * Departure from the decomp: the payload is a host battle object (battle_object.h): the
 * model reference keeps retail layout, so its model (+0x00), texture (+0x08),
 * motion (+0x0C, the 32-bit word battle_model_record_read_chunk_value stores) and handle (+0x10, a host
 * registry node whose model file is at +0x08) words are guest addresses; the record
 * is the host pointer at +0x50 and the retail tail (resource id, marker) is at host
 * +0x58, the id 32 bits where the decomp declares a pointer. The 0x1C0-byte record
 * keeps retail layout: the owner task (+0x04), attachment matrix (+0x08) and model
 * node (+0x18) are guest addresses, the resource word (+0x24) a 32-bit id. The
 * matrix and node pass through a host local (battle_effect_attachment_matrix_create, battle_object_operation_return_one write host
 * pointers), and battle_model_record_read_chunk_value's second record value through a 32-bit local. The
 * cleanup reads the owner's slot 0 at host +0x28 (task.h), its state at host +0x50
 * and the state's model table (+0x154, a guest address), where the decomp reads raw
 * retail offsets.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * Each frame first latches the owner's condition (battle_character_partner_property, mode by control flag
 * 0x1000). State 0 references the record's resource and records it in the payload
 * tail; with control flag 0x8000 state 1 waits for the condition. State 2 attaches
 * the matrix to the owner on the first frame (battle_effect_attachment_matrix_create) and at the start frame
 * converts the start rotation, sets the fade-in, copies the scale, loads the motion
 * (battle_model_record_read_chunk_value) and finds the textured node (battle_object_operation_return_one). State 3 fades in and out
 * (also on the condition), places the effect relative to the owner or the matrix
 * and ends it when off screen (battle_point_xz_within_67_5), moves, spins and grows it while
 * active, picks the sprite frame (battle_effect_keyframe_value), steps the motion phase, animates
 * the texture, and draws it as a sprite (battle_effect_draw_quad; flag 0x04000000 or no model)
 * or a model (battle_shatter_spawn_task for the special form, else battle_model_reference_draw_blended / battle_model_reference_draw_with_motion);
 * periodically it spawns a trail (battle_trail_task_spawn_from_record_fields). States 0xF9/0xFA release the
 * resource, detach and free the matrix, free the record, kill the task and lower
 * the pending count.
 *
 * The condition is the owner's partner (the character its +0x48 names, the one it is
 * striking) in a hit reaction or a dodge (battle_character_partner_property mode 0). A
 * swing's effect without control flag 0x8000 plays until then and fades out, one with it
 * waits for it to start, and either holds its MLD file meanwhile, which
 * battle_resources_ready waits for: a blow that starts no reaction leaves it for good
 * (the live battles' light hits end such effects: the development notes).
 */

void battle_attached_effect_model_task(BattleAttachedEffectModelTaskTask *task)
{
    BattleAttachedEffectModelTaskPayload *payload;
    BattleAttachedEffectModelTaskState *state;
    int event;
    int special;
    void *pointer;

    event = 0;
    special = 0;
    payload = task->payload_24;
    state = payload->state_4C;
    if ((state->flags_2C & 0x200) != 0) {
        special = 1;
    }

    if (state->lazy_handle_1BC == 0) {
        if ((state->control_flags_30 & 0x1000) != 0) {
            state->lazy_handle_1BC = battle_character_partner_property(HOST(state->context_04), 1);
        } else {
            state->lazy_handle_1BC = battle_character_partner_property(HOST(state->context_04), 0);
        }
    }

    switch (task->state_19) {
    case 0:
        battle_mld_add_reference(state->resource_24);
        task->state_19 = 1;
        task->payload_24->resource_50 = state->resource_24;
        task->payload_24->marker_54 = -1;
        /* fall through */
    case 1:
        if ((state->control_flags_30 & 0x8000) != 0) {
            if (state->lazy_handle_1BC == 0) {
                break;
            }
            task->state_19 = 2;
        } else {
            task->state_19 = 2;
        }
        /* fall through */

    case 2:
        if (state->frame_00 == 0) {
            pointer = HOST(state->value_08);
            ((void (*)(u32, void *, int, void *))battle_effect_attachment_matrix_create)(state->flags_2C, HOST(state->context_04),
                        state->parameter_3C, &pointer);
            state->value_08 = GUEST(pointer);
        }
        if (state->frame_00 < state->start_32) {
            break;
        }

        {
            task->state_19 = 3;
            payload->words_28[0] =
                (int)(182.04445f * state->initial_4C.x);
            payload->words_28[1] =
                (int)(182.04445f * state->initial_4C.y);
            payload->words_28[2] =
                (int)(182.04445f * state->initial_4C.z);
        }

        if (state->frame_00 >= state->active_36) {
            if (state->fade_in_38 != 0) {
                state->progress_0C = -1.0f +
                                     1.0f / (float)state->fade_in_38;
            } else {
                state->progress_0C = -1.0f;
            }
        } else {
            state->progress_0C = -1.0f;
        }

        battle_vector_copy(&state->callback_184, &payload->vector_34);
        battle_model_record_read_chunk_value(((BattleResourceNode *)HOST(payload->nested_10))->model_08,
                    &payload->auxiliary_0C, 0, payload->value_16);
        if (state->pair_190[0] != 0 || state->pair_190[1] != 0) {
            battle_object_operation_return_one(HOST(payload->object_00), &pointer);
            state->handle_18 = GUEST(pointer);
            chunk_edit_set_texture_flags_file(HOST(payload->object_00), 0);
        }
        if (state->active_end_1B4 < state->active_reset_1B6) {
            break;
        }
        state->active_reset_1B6 = state->end_34;
        if (state->active_reset_1B6 == 0) {
            state->active_reset_1B6 = 999;
        }
        break;

    case 3:
        if (state->frame_00 >= state->active_36 &&
            state->progress_0C < 0.0f &&
            ((state->frame_00 < state->end_34 &&
              (state->control_flags_30 & 0x8000) != 0) ||
             (state->lazy_handle_1BC == 0 &&
              (state->control_flags_30 & 0x8000) == 0))) {
            state->progress_0C += 1.0f / (float)state->fade_in_38;
            if (state->progress_0C > 0.0f) {
                state->progress_0C = 0.0f;
            }
        }

        if (state->frame_00 >= state->end_34 ||
            (state->lazy_handle_1BC != 0 &&
             (state->control_flags_30 & 0x8000) == 0)) {
            if (state->fade_out_3A != 0) {
                state->progress_0C -= 1.0f / (float)state->fade_out_3A;
                if (state->progress_0C <= -1.0f) {
                    state->progress_0C = -1.0f;
                    task->state_19 = 0xFA;
                }
            } else {
                task->state_19 = 0xFA;
            }
        }

        if (state->value_08 == 0) {
            switch (state->flags_2C & 0xF) {
            case 3:
                battle_character_aim_at_last_node(&state->vector_40, &payload->vector_1C,
                            HOST(state->context_04));
                break;
            case 0:
                battle_object_local_to_world(&state->vector_40, &payload->vector_1C,
                            HOST(state->context_04));
                break;
            case 1:
                battle_vector_copy(&state->vector_40, &payload->vector_1C);
                break;
            }
            if (battle_point_xz_within_67_5(&payload->vector_1C) == 0) {
                task->state_19 = 0xFA;
            }
        } else {
            Vec3f transformed;

            battle_vector_copy(&state->vector_40, &payload->vector_1C);
            battle_point_transform_optional(&payload->vector_1C, &transformed, HOST(state->value_08));
            if (battle_point_xz_within_67_5(&transformed) == 0) {
                task->state_19 = 0xFA;
            }
        }

        if ((state->flags_2C & 0x8000) != 0 &&
            state->lazy_handle_1BC != 0) {
            event = 1;
        }
        if ((state->flags_2C & 0x8000) == 0 &&
            state->lazy_handle_1BC == 0) {
            event = 1;
        }

        if (event != 0 &&
            state->frame_00 >= state->active_end_1B4 &&
            state->frame_00 < state->active_reset_1B6) {
            state->vector_40.x += state->velocity_15C.x;
            state->vector_40.y += state->velocity_15C.y;
            state->vector_40.z += state->velocity_15C.z;
        }

        if (state->word_start_198 == state->word_end_19A ||
            (state->word_end_19A > state->frame_00 &&
             state->word_start_198 <= state->frame_00 && event != 0)) {
            float factor = 182.04445f;
            payload->words_28[0] += (int)(factor * state->word_delta_168.x);
            payload->words_28[1] += (int)(factor * state->word_delta_168.y);
            payload->words_28[2] += (int)(factor * state->word_delta_168.z);
        }

        if (state->vector_count_182 > 0 &&
            state->frame_00 >= state->vector_start_180 && event != 0) {
            payload->vector_34.x += state->vector_delta_174.x;
            payload->vector_34.y += state->vector_delta_174.y;
            payload->vector_34.z += state->vector_delta_174.z;
            state->vector_count_182--;
        }

        if (payload->vector_34.x < 0.0f) payload->vector_34.x = 0.0f;
        if (payload->vector_34.y < 0.0f) payload->vector_34.y = 0.0f;
        if (payload->vector_34.z < 0.0f) payload->vector_34.z = 0.0f;

        if (event != 0) {
            state->computed_10 =
                ((s16 (*)(s16, void *, s16, s16))battle_effect_keyframe_value)(state->count_02, state->transform_58,
                            state->transform_start_158,
                            state->transform_end_15A);
        }

        if (payload->auxiliary_0C != 0 && event != 0) {
            float phase = state->phase_14 + state->phase_step_194;
            state->phase_14 = phase;
            if (state->phase_14 >=
                (float)((BattleModelProjectileTaskAuxiliary *)HOST(payload->auxiliary_0C))->count_04 - 1.0f) {
                if ((state->flags_2C & 0x08000000) != 0) {
                    state->phase_14 =
                        (float)((BattleModelProjectileTaskAuxiliary *)HOST(payload->auxiliary_0C))->count_04 - 1.0f;
                } else {
                    state->phase_14 = 0.0f;
                }
            }
        }

        if (state->pair_190[0] != 0 || state->pair_190[1] != 0) {
            s16 values[2];
            values[0] = state->pair_190[0];
            values[1] = state->pair_190[1];
            if (event != 0) {
                chunk_edit_first_drawable_chunk(HOST(state->handle_18), values, 0);
            }
        }

        if ((state->flags_2C & 0x04000000) != 0 || payload->object_00 == 0) {
            int direct = 0;
            int mode;
            if ((state->flags_2C & 0x20000000) != 0) {
                direct = 1;
            }
            if (state->computed_10 < 0) {
                state->computed_10 = 0;
            }
            if ((state->flags_2C & 0x80) != 0) {
                mode = 1;
            } else if ((state->flags_2C & 0x40) != 0) {
                mode = 2;
            } else if ((state->flags_2C & 0x10) != 0) {
                mode = 3;
            } else {
                mode = 0;
            }
            battle_effect_draw_quad(direct, payload, state->computed_10, state->progress_0C,
                        HOST(state->value_08), state->render_value_19C, mode);
        } else {
            RenderContext context;
            u8 saved_output;
            void *result;
            GuestPtr found;

            draw_context_init_default(&context);
            saved_output = payload->output_44;
            battle_effect_render_context_init(&context, state->progress_0C, state->flags_2C,
                        &payload->output_44);
            if (draw_context_push(&context) != 0) {
                render_texture_select_list(HOST(payload->value_08));
                result = 0;
                if ((state->control_flags_30 & 0x2000) != 0 &&
                    state->lazy_handle_1BC != 0) {
                    battle_shatter_spawn_task(payload, HOST(state->value_08),
                                state->special_amount_1AC, 0,
                                state->special_parameters_1A0,
                                state->special_value_1B0,
                                state->special_value_1B2, special,
                                state->callback_1C,
                                state->progress_0C);
                    task->state_19 = 0xFA;
                } else {
                    found = 0;
                    battle_model_record_read_chunk_value(((BattleResourceNode *)HOST(payload->nested_10))->model_08,
                                &found, 1, payload->value_16);
                    result = HOST(found);
                    if (result != 0) {
                        battle_model_reference_draw_blended(payload, state->computed_10,
                                    HOST(state->value_08), HOST(payload->auxiliary_0C),
                                    result, state->phase_14);
                    } else {
                        battle_model_reference_draw_with_motion(payload, state->computed_10,
                                    HOST(state->value_08), HOST(payload->auxiliary_0C),
                                    state->phase_14, result);
                    }
                }
                draw_context_pop(0);
            }
            payload->output_44 = saved_output;
        }
        if (state->periodic_1B8 != 0 &&
            state->frame_00 >= state->active_end_1B4 &&
            state->frame_00 < state->active_reset_1B6 &&
            state->count_02 % state->periodic_1B8 == 0 && event != 0) {
            battle_trail_task_spawn_from_record_fields(task);
        }
        state->count_02++;
        break;

    case 0xF9:
    case 0xFA:
        battle_mld_file_id_release(state->resource_24);
        {
            s16 index = state->parameter_3C;
            void *handle = HOST(state->context_04);
            u32 flags = state->flags_2C;

            if (state->value_08 != 0) {
                switch (flags & 0xF) {
                case 0:
                case 4:
                case 5:
                    break;
                default:
                    battle_motion_matrix_remove_by_node(HOST(state->value_08),
                        HOST(BATTLE_OBJECT_STATE(((SkiesTask *)handle)->slots[0])->model),
                        (u16)index);
                    break;
                }
                arena_free_list0_clone(HOST(state->value_08));
            }
        }
        arena_free_list0_clone(state);
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    if (task->state_19 > 1) {
        state->frame_00++;
    }
    battle_command_task_abort_check(&state->callback_1C, &task->state_19);
}

/* --- 0x800454A0: per-frame handler of a command effect model or sprite --- */

/*
 * Departure from the decomp: the payload is a host battle object (battle_object.h): the
 * model reference keeps retail layout, so its model (+0x00), texture (+0x08),
 * motion (+0x0C, the 32-bit word battle_model_record_read_chunk_value stores) and handle (+0x10, a host
 * registry node whose model file is at +0x08) words are guest addresses; the record
 * is the host pointer at +0x50 and the retail tail (resource id, marker) is at host
 * +0x58, the id 32 bits where the decomp declares a pointer. The 0x1C4-byte record
 * (battle_command_start_effect_task) keeps retail layout: the owner task (+0x04), attachment matrix
 * (+0x08) and model node (+0x18) are guest addresses, the resource word (+0x24) a
 * 32-bit id. The matrix and node pass through a host local (battle_effect_attachment_matrix_create,
 * battle_object_operation_return_one write host pointers), and battle_model_record_read_chunk_value's second record value through a
 * 32-bit local. The cleanup reads the owner's slot 0 at host +0x28 (task.h), its
 * state at host +0x50 and the state's model table (+0x154, a guest address), where
 * the decomp reads raw retail offsets.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * State 0 references the record's resource and records it in the payload tail. At
 * the start frame state 1 attaches the matrix to the owner (battle_effect_attachment_matrix_create), converts
 * the start rotation, sets the fade-in, copies the scale, loads the motion
 * (battle_model_record_read_chunk_value) and finds the textured node (battle_object_operation_return_one). State 3 fades in and
 * out, places the effect relative to the owner by attach mode or through the
 * matrix, moves, spins and grows it in two stages, picks the sprite frame
 * (battle_effect_keyframe_value), steps the motion phase, animates the texture, and draws it as a
 * sprite (battle_effect_draw_quad; flag 0x04000000 or no model) or a model (battle_shatter_spawn_task at the
 * special frame, else battle_model_reference_draw_blended / battle_model_reference_draw_with_motion). States 0xF9/0xFA release the
 * resource, detach and free the matrix, free the record, kill the task and lower
 * the pending count.
 */

void battle_command_effect_model_task(BattleCommandEffectModelTaskTask *task)
{
    BattleCommandEffectModelTaskPayload *payload;
    BattleCommandEffectModelTaskState *state;
    int special;
    void *pointer;

    special = 0;
    payload = task->payload_24;
    state = payload->state_4C;
    if ((state->flags_2C & 0x200) != 0) {
        special = 1;
    }

    switch (task->state_19) {
    case 0:
        battle_mld_add_reference(state->resource_24);
        task->state_19 = 1;
        task->payload_24->resource_50 = state->resource_24;
        task->payload_24->marker_54 = -1;
        /* fall through */
    case 1:
        if (state->frame_00 < state->start_30) {
            break;
        }

        task->state_19 = 3;
        pointer = HOST(state->value_08);
        ((void (*)(u32, void *, int, void *))battle_effect_attachment_matrix_create)(state->flags_2C, HOST(state->context_04),
                    state->parameter_3A, &pointer);
        state->value_08 = GUEST(pointer);
        {
            float factor = 182.04445f;
            payload->words_28[0] = (int)(factor * state->initial_48.x);
            payload->words_28[1] = (int)(factor * state->initial_48.y);
            payload->words_28[2] = (int)(factor * state->initial_48.z);
        }

        if (state->frame_00 >= state->active_34) {
            if (state->fade_in_36 != 0) {
                state->progress_0C = -1.0f +
                                     1.0f / (float)state->fade_in_36;
            } else {
                state->progress_0C = -1.0f;
            }
        } else {
            state->progress_0C = -1.0f;
        }

        battle_vector_copy(&state->callback_180, &payload->vector_34);
        battle_model_record_read_chunk_value(((BattleResourceNode *)HOST(payload->nested_10))->model_08,
                    &payload->auxiliary_0C, 0, payload->value_16);
        if (state->pair_19C[0] != 0 || state->pair_19C[1] != 0) {
            battle_object_operation_return_one(HOST(payload->object_00), &pointer);
            state->handle_18 = GUEST(pointer);
            chunk_edit_set_texture_flags_file(HOST(payload->object_00), 0);
        }
        if (state->active_end_1C0 < state->active_reset_1C2) {
            break;
        }
        state->active_reset_1C2 = state->end_32;
        break;

    case 3:
        if (state->frame_00 >= state->active_34 &&
            state->progress_0C < 0.0f &&
            state->frame_00 < state->end_32) {
            state->progress_0C += 1.0f / (float)state->fade_in_36;
            if (state->progress_0C > 0.0f) {
                state->progress_0C = 0.0f;
            }
        }

        if (state->frame_00 >= state->end_32 &&
            state->start_30 < state->end_32) {
            if (state->fade_out_38 != 0) {
                state->progress_0C -= 1.0f / (float)state->fade_out_38;
                if (state->progress_0C <= -1.0f) {
                    state->progress_0C = -1.0f;
                    task->state_19 = 0xFA;
                }
            } else {
                task->state_19 = 0xFA;
            }
        }

        if (state->value_08 == 0) {
            switch (state->flags_2C & 0xF) {
            case 3:
                battle_character_aim_at_last_node(&state->vector_3C, &payload->vector_1C,
                            HOST(state->context_04));
                break;
            case 0:
                battle_object_local_to_world(&state->vector_3C, &payload->vector_1C,
                            HOST(state->context_04));
                break;
            case 1:
                battle_vector_copy(&state->vector_3C, &payload->vector_1C);
                break;
            }
        } else {
            battle_vector_copy(&state->vector_3C, &payload->vector_1C);
        }

        if ((state->flags_2C & 0xF) != 3 &&
            state->frame_00 >= state->active_end_1C0 &&
            state->frame_00 < state->active_reset_1C2) {
            state->vector_3C.x += state->velocity_158.x;
            state->vector_3C.y += state->velocity_158.y;
            state->vector_3C.z += state->velocity_158.z;
        }

        if (state->word_start_1A4 == state->word_end_1A6 ||
            (state->word_end_1A6 > state->frame_00 &&
             state->word_start_1A4 <= state->frame_00)) {
            float factor = 182.04445f;
            payload->words_28[0] += (int)(factor * state->word_delta_164.x);
            payload->words_28[1] += (int)(factor * state->word_delta_164.y);
            payload->words_28[2] += (int)(factor * state->word_delta_164.z);
        }

        if (state->vector_count_17E > 0 &&
            state->frame_00 >= state->vector_start_17C) {
            payload->vector_34.x += state->vector_delta_170.x;
            payload->vector_34.y += state->vector_delta_170.y;
            payload->vector_34.z += state->vector_delta_170.z;
            state->vector_count_17E--;
        }

        if (state->second_count_19A > 0 &&
            state->frame_00 >= state->second_start_198) {
            payload->vector_34.x += state->second_delta_18C.x;
            payload->vector_34.y += state->second_delta_18C.y;
            payload->vector_34.z += state->second_delta_18C.z;
            state->second_count_19A--;
        }

        if (payload->vector_34.x < 0.0f) payload->vector_34.x = 0.0f;
        if (payload->vector_34.y < 0.0f) payload->vector_34.y = 0.0f;
        if (payload->vector_34.z < 0.0f) payload->vector_34.z = 0.0f;

        state->computed_10 = ((s16 (*)(s16, void *, s16, s16))battle_effect_keyframe_value)(state->count_02, state->transform_54,
                                         state->transform_start_154,
                                         state->transform_end_156);

        if (payload->auxiliary_0C != 0) {
            float phase = state->phase_14 + state->phase_step_1A0;
            state->phase_14 = phase;
            if (state->phase_14 >=
                (float)((BattleModelProjectileTaskAuxiliary *)HOST(payload->auxiliary_0C))->count_04 - 1.0f) {
                if ((state->flags_2C & 0x08000000) != 0) {
                    state->phase_14 =
                        (float)((BattleModelProjectileTaskAuxiliary *)HOST(payload->auxiliary_0C))->count_04 - 1.0f;
                } else {
                    state->phase_14 = 0.0f;
                }
            }
        }

        if (state->pair_19C[0] != 0 || state->pair_19C[1] != 0) {
            s16 values[2];
            values[0] = state->pair_19C[0];
            values[1] = state->pair_19C[1];
            chunk_edit_first_drawable_chunk(HOST(state->handle_18), values, 0);
        }

        battle_effect_set_draw_mask(1, task);
        if ((state->flags_2C & 0x04000000) != 0 || payload->object_00 == 0) {
            int direct = 0;
            int mode;
            if ((state->flags_2C & 0x20000000) != 0) {
                direct = 1;
            }
            if (state->computed_10 < 0) {
                state->computed_10 = 0;
            }
            if ((state->flags_2C & 0x80) != 0) {
                mode = 1;
            } else if ((state->flags_2C & 0x40) != 0) {
                mode = 2;
            } else if ((state->flags_2C & 0x10) != 0) {
                mode = 3;
            } else {
                mode = 0;
            }
            battle_effect_draw_quad(direct, payload, state->computed_10, state->progress_0C,
                        HOST(state->value_08), state->render_value_1A8, mode);
        } else {
            RenderContext context;
            u8 saved_output;
            void *result;
            GuestPtr found;

            draw_context_init_default(&context);
            saved_output = payload->output_44;
            battle_effect_render_context_init(&context, state->progress_0C, state->flags_2C,
                        &payload->output_44);
            if (draw_context_push(&context) != 0) {
                render_texture_select_list(HOST(payload->value_08));
                result = 0;
                if (state->special_frame_1AA != 0 &&
                    state->frame_00 >= state->special_frame_1AA) {
                    battle_shatter_spawn_task(payload, HOST(state->value_08),
                                state->special_amount_1B8,
                                state->special_frame_1AA,
                                state->special_parameters_1AC,
                                state->special_value_1BC,
                                state->special_value_1BE, special,
                                state->callback_1C,
                                state->progress_0C);
                    task->state_19 = 0xFA;
                } else {
                    found = 0;
                    battle_model_record_read_chunk_value(((BattleResourceNode *)HOST(payload->nested_10))->model_08,
                                &found, 1, payload->value_16);
                    result = HOST(found);
                    if (result != 0) {
                        battle_model_reference_draw_blended(payload, state->computed_10,
                                    HOST(state->value_08), HOST(payload->auxiliary_0C),
                                    result, state->phase_14);
                    } else {
                        battle_model_reference_draw_with_motion(payload, state->computed_10,
                                    HOST(state->value_08), HOST(payload->auxiliary_0C),
                                    state->phase_14, result);
                    }
                }
                draw_context_pop(0);
            }
            payload->output_44 = saved_output;
        }
        battle_effect_set_draw_mask(0, task);
        state->count_02++;
        break;

    case 0xF9:
    case 0xFA:
        battle_mld_file_id_release(state->resource_24);
        {
            s16 index = state->parameter_3A;
            void *handle = HOST(state->context_04);
            u32 flags = state->flags_2C;

            if (state->value_08 != 0) {
                switch (flags & 0xF) {
                case 0:
                case 4:
                case 5:
                    break;
                default:
                    battle_motion_matrix_remove_by_node(HOST(state->value_08),
                        HOST(BATTLE_OBJECT_STATE(((SkiesTask *)handle)->slots[0])->model),
                        (u16)index);
                    break;
                }
                arena_free_list0_clone(HOST(state->value_08));
            }
        }
        arena_free_list0_clone(state);
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    state->frame_00++;
    battle_command_task_abort_check(&state->callback_1C, &task->state_19);
}

/* --- 0x80045CD8: per-frame handler of a configured effect model or sprite --- */

#define battle_configured_effect_model_task_config ((BattleAttachedEffectTaskConfig *)HOST(state->config_68))

#define NODE_FLAGS(payload) (((BattleResourceNode *)HOST((payload)->nested_10))->flags_50)

/*
 * Departure from the decomp: the payload is a host battle object (battle_object.h): the
 * model reference keeps retail layout, so its model (+0x00), texture (+0x08),
 * motion (+0x0C, the 32-bit word battle_model_record_read_chunk_value stores) and handle (+0x10, a host
 * registry node: model file at +0x08, flags (retail +0x3C) at host +0x50) words are
 * guest addresses; the record is the host pointer at +0x50 and the retail tail
 * (resource id, marker) is at host +0x58, the id 32 bits where the decomp declares
 * a pointer. The 0x6C-byte record keeps retail layout: the owner task (+0x04),
 * attachment matrix (+0x08), model node (+0x28), the motion word of its key-stream
 * state (+0x2C) and the params (+0x68) are guest addresses, and the params'
 * resource word (+0x08) is read as 32 bits. The matrix and node pass through a host
 * local (battle_effect_attachment_matrix_create, battle_object_operation_return_one write host pointers), and battle_model_record_read_chunk_value's second
 * record value through a 32-bit local. The owner's slot 0 and state are where the
 * decomp's views put them (host +0x28, +0x50), and the state's model table (+0x154)
 * is a guest address.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 references the params' resource and records it in the payload tail. At
 * the start frame state 1 attaches the matrix to the owner (battle_effect_attachment_matrix_create), converts
 * the start rotation, sets the fade-in, sets the scale and its step counts, loads
 * the motion (battle_model_record_read_chunk_value) into the payload and the record's key-stream state,
 * finds the textured node (battle_object_operation_return_one) and sets the start position. State 3
 * follows the motion for sprites (battle_key_animation_step_one_stream), fades in and out, places the effect
 * relative to the owner by attach mode or through the matrix, moves, spins and
 * grows it, picks the sprite frame (battle_effect_keyframe_value), steps the motion phase unless the
 * node's flag 0x40000000 is set, animates the texture once per node (flag
 * 0x80000000 latch), and draws it as a sprite (battle_effect_draw_quad; flag 0x04000000 or no
 * model) or a model (battle_model_reference_draw_attached; output 0 for eight resources) between battle_effect_set_draw_mask
 * calls. States 0xF9/0xFA clear the latch, release the resource, detach and free
 * the matrix, free the record, kill the task and lower the pending count.
 */

void battle_configured_effect_model_task(BattleConfiguredEffectModelTaskTask *task)
{
    BattleConfiguredEffectModelTaskPayload *payload = task->payload_24;
    BattleAttachedEffectTaskState *state = payload->state_4C;
    void *pointer;

    switch (task->state_19) {
    case 0:
        battle_mld_add_reference(*(u32 *)((u8 *)battle_configured_effect_model_task_config + 8));
        task->state_19 = 1;
        task->payload_24->resource_50 =
            *(u32 *)((u8 *)battle_configured_effect_model_task_config + 8);
        task->payload_24->marker_54 = -1;
        /* fall through */
    case 1:
        if (state->frame_00 < battle_configured_effect_model_task_config->start_014) {
            break;
        }

        pointer = HOST(state->value_08);
        ((void (*)(u32, void *, int, void *))battle_effect_attachment_matrix_create)(battle_configured_effect_model_task_config->flags_010, HOST(state->owner_04),
                    battle_configured_effect_model_task_config->parameter_01E, &pointer);
        state->value_08 = GUEST(pointer);
        {
            float factor = 182.04445f;
            payload->words_28[0] = (int)(factor * battle_configured_effect_model_task_config->initial_02C.x);
            payload->words_28[1] = (int)(factor * battle_configured_effect_model_task_config->initial_02C.y);
            payload->words_28[2] = (int)(factor * battle_configured_effect_model_task_config->initial_02C.z);
        }
        if (state->frame_00 >= battle_configured_effect_model_task_config->active_018) {
            if (battle_configured_effect_model_task_config->fade_in_01A != 0) {
                state->progress_0C = -1.0f +
                    1.0f / (float)battle_configured_effect_model_task_config->fade_in_01A;
            } else {
                state->progress_0C = -1.0f;
            }
        } else {
            state->progress_0C = -1.0f;
        }
        battle_vector_copy(&battle_configured_effect_model_task_config->initial_vector_164, &payload->vector_34);
        state->vector_count_18 = battle_configured_effect_model_task_config->vector_count_162;
        state->second_count_1A = battle_configured_effect_model_task_config->second_count_17E;
        battle_model_record_read_chunk_value(((BattleResourceNode *)HOST(payload->nested_10))->model_08,
                    &payload->auxiliary_0C, 0, payload->value_16);
        *(GuestPtr *)&state->auxiliary_snapshot_2C[0] = payload->auxiliary_0C;
        state->phase_step_40 = battle_configured_effect_model_task_config->phase_step_184;
        if (battle_configured_effect_model_task_config->pair_180[0] != 0 || battle_configured_effect_model_task_config->pair_180[1] != 0) {
            battle_object_operation_return_one(HOST(payload->object_00), &pointer);
            state->handle_28 = GUEST(pointer);
            chunk_edit_set_texture_flags_file(HOST(payload->object_00), 0);
        }
        battle_vector_copy(&battle_configured_effect_model_task_config->base_020, &state->current_1C);
        if (battle_configured_effect_model_task_config->active_end_18E >= battle_configured_effect_model_task_config->active_reset_190) {
            battle_configured_effect_model_task_config->active_reset_190 = battle_configured_effect_model_task_config->end_016;
        }
        task->state_19 = 3;
        break;

    case 3: {
        battle_vector_copy(&state->current_1C, &state->working_54);
        if ((battle_configured_effect_model_task_config->flags_010 & 0x04000000) != 0 || payload->object_00 == 0) {
            if (payload->auxiliary_0C != 0) {
                if (battle_key_animation_step_one_stream(&state->auxiliary_snapshot_2C) == 1 &&
                    (battle_configured_effect_model_task_config->flags_010 & 0x08000000) == 0) {
                    state->reset_value_44 = 0.0f;
                    state->reset_38 = 0;
                }
                battle_vector_copy(&state->previous_48, &state->current_1C);
                battle_vector_add(&state->working_54, &state->current_1C);
            }
        }

        if (state->frame_00 >= battle_configured_effect_model_task_config->active_018 &&
            state->progress_0C < 0.0f &&
            state->frame_00 < battle_configured_effect_model_task_config->end_016) {
            state->progress_0C += 1.0f / (float)battle_configured_effect_model_task_config->fade_in_01A;
            if (state->progress_0C > 0.0f) {
                state->progress_0C = 0.0f;
            }
        }
        if (state->frame_00 >= battle_configured_effect_model_task_config->end_016 &&
            battle_configured_effect_model_task_config->start_014 < battle_configured_effect_model_task_config->end_016) {
            if (battle_configured_effect_model_task_config->fade_out_01C != 0) {
                state->progress_0C -= 1.0f / (float)battle_configured_effect_model_task_config->fade_out_01C;
                if (state->progress_0C <= -1.0f) {
                    state->progress_0C = -1.0f;
                    task->state_19 = 0xFA;
                }
            } else {
                task->state_19 = 0xFA;
            }
        }

        if (state->value_08 == 0) {
            switch (battle_configured_effect_model_task_config->flags_010 & 0xF) {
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

        if ((battle_configured_effect_model_task_config->flags_010 & 0xF) != 3 &&
            state->frame_00 >= battle_configured_effect_model_task_config->active_end_18E &&
            state->frame_00 < battle_configured_effect_model_task_config->active_reset_190) {
            state->current_1C.x += battle_configured_effect_model_task_config->velocity_13C.x;
            state->current_1C.y += battle_configured_effect_model_task_config->velocity_13C.y;
            state->current_1C.z += battle_configured_effect_model_task_config->velocity_13C.z;
        }
        if (battle_configured_effect_model_task_config->word_start_188 == battle_configured_effect_model_task_config->word_end_18A ||
            (battle_configured_effect_model_task_config->word_end_18A > state->frame_00 &&
             battle_configured_effect_model_task_config->word_start_188 <= state->frame_00)) {
            float factor = 182.04445f;
            payload->words_28[0] += (int)(factor * battle_configured_effect_model_task_config->word_delta_148.x);
            payload->words_28[1] += (int)(factor * battle_configured_effect_model_task_config->word_delta_148.y);
            payload->words_28[2] += (int)(factor * battle_configured_effect_model_task_config->word_delta_148.z);
        }
        if (state->vector_count_18 > 0 &&
            state->frame_00 >= battle_configured_effect_model_task_config->vector_start_160) {
            payload->vector_34.x += battle_configured_effect_model_task_config->vector_delta_154.x;
            payload->vector_34.y += battle_configured_effect_model_task_config->vector_delta_154.y;
            payload->vector_34.z += battle_configured_effect_model_task_config->vector_delta_154.z;
            state->vector_count_18--;
        }
        if (state->second_count_1A > 0 &&
            state->frame_00 >= battle_configured_effect_model_task_config->second_start_17C) {
            payload->vector_34.x += battle_configured_effect_model_task_config->second_delta_170.x;
            payload->vector_34.y += battle_configured_effect_model_task_config->second_delta_170.y;
            payload->vector_34.z += battle_configured_effect_model_task_config->second_delta_170.z;
            state->second_count_1A--;
        }
        if (payload->vector_34.x < 0.0f) payload->vector_34.x = 0.0f;
        if (payload->vector_34.y < 0.0f) payload->vector_34.y = 0.0f;
        if (payload->vector_34.z < 0.0f) payload->vector_34.z = 0.0f;

        state->computed_10 = ((s16 (*)(s16, void *, s16, s16))battle_effect_keyframe_value)(state->gate_count_02,
                                         battle_configured_effect_model_task_config->transform_038,
                                         battle_configured_effect_model_task_config->transform_start_138,
                                         battle_configured_effect_model_task_config->transform_end_13A);
        if (payload->auxiliary_0C != 0 &&
            (NODE_FLAGS(payload) & 0x40000000) == 0) {
            float phase = state->phase_14 + battle_configured_effect_model_task_config->phase_step_184;
            state->phase_14 = phase;
            if (state->phase_14 >=
                (float)((BattleModelProjectileTaskAuxiliary *)HOST(payload->auxiliary_0C))->count_04 - 1.0f) {
                if ((battle_configured_effect_model_task_config->flags_010 & 0x08000000) != 0) {
                    state->phase_14 =
                        (float)((BattleModelProjectileTaskAuxiliary *)HOST(payload->auxiliary_0C))->count_04 - 1.0f;
                } else {
                    state->phase_14 = 0.0f;
                }
            }
        }
        if (battle_configured_effect_model_task_config->pair_180[0] != 0 || battle_configured_effect_model_task_config->pair_180[1] != 0) {
            s16 values[2];
            if (state->latch_64 != 0 ||
                (NODE_FLAGS(payload) & 0x80000000) == 0) {
                if (state->latch_64 == 0 && (battle_configured_effect_model_task_config->flags_010 & 0x20) != 0) {
                    state->latch_64 = 1;
                    NODE_FLAGS(payload) |= 0x80000000;
                }
                values[0] = battle_configured_effect_model_task_config->pair_180[0];
                values[1] = battle_configured_effect_model_task_config->pair_180[1];
                chunk_edit_first_drawable_chunk(HOST(state->handle_28), values, 0);
            }
        }

        battle_effect_set_draw_mask(1, task);
        if ((battle_configured_effect_model_task_config->flags_010 & 0x04000000) != 0 || payload->object_00 == 0) {
            int special = 0;
            int mode;

            if ((battle_configured_effect_model_task_config->flags_010 & 0x20000000) != 0) special = 1;
            if (state->computed_10 < 0) state->computed_10 = 0;
            if ((battle_configured_effect_model_task_config->flags_010 & 0x80) != 0) mode = 1;
            else if ((battle_configured_effect_model_task_config->flags_010 & 0x40) != 0) mode = 2;
            else if ((battle_configured_effect_model_task_config->flags_010 & 0x10) != 0) mode = 3;
            else mode = 0;
            battle_effect_draw_quad(special, payload, state->computed_10,
                        state->progress_0C, HOST(state->value_08),
                        battle_configured_effect_model_task_config->render_value_18C, mode);
        } else {
            RenderContext context;
            u8 saved_output;
            void *result;
            GuestPtr found;
            int render_flag;

            draw_context_init_default(&context);
            saved_output = payload->output_44;
            battle_effect_render_context_init(&context, state->progress_0C, battle_configured_effect_model_task_config->flags_010,
                        &payload->output_44);
            switch ((u32)task->payload_24->resource_50) {
            case 0x175130:
            case 0x17520A:
            case 0x1755DE:
            case 0x1D01C9:
            case 0x1D01CA:
            case 0x1D01CB:
            case 0x1D2CC1:
            case 0x1D2CC2:
                payload->output_44 = 0;
                break;
            }
            if (draw_context_push(&context) != 0) {
                battle_object_bind_texture_list(HOST(payload->value_08));
                found = 0;
                battle_model_record_read_chunk_value(((BattleResourceNode *)HOST(payload->nested_10))->model_08,
                            &found, 1, payload->value_16);
                result = HOST(found);
                render_flag = 0;
                if ((battle_configured_effect_model_task_config->flags_010 & 0x2000) != 0) render_flag = 1;
                battle_model_reference_draw_attached(payload, state->computed_10, HOST(state->value_08),
                            HOST(payload->auxiliary_0C), result, render_flag,
                            state->phase_14);
                draw_context_pop(0);
            }
            payload->output_44 = saved_output;
        }
        battle_effect_set_draw_mask(0, task);
        state->gate_count_02++;
        break;
    }

    case 0xF9:
    case 0xFA:
        if (state->latch_64 != 0) {
            u32 flags = NODE_FLAGS(payload);
            NODE_FLAGS(payload) =
                (flags << 1) >> 1;
        }
        battle_mld_file_id_release(*(u32 *)((u8 *)battle_configured_effect_model_task_config + 8));
        {
            s16 index;
            BattleConfiguredEffectModelTaskOwner *handle;
            u32 flags;
            BattleAttachedEffectTaskConfig *cleanup_config;

            cleanup_config = battle_configured_effect_model_task_config;
            index = cleanup_config->parameter_01E;
            handle = (BattleConfiguredEffectModelTaskOwner *)HOST(state->owner_04);
            flags = cleanup_config->flags_010;

            if (state->value_08 != 0) {
                switch (flags & 0xF) {
                case 0:
                case 4:
                case 5:
                    break;
                default:
                    battle_motion_matrix_remove_by_node(HOST(state->value_08),
                        HOST(handle->payload_24->state_4C->resource_154),
                        (u16)index);
                    break;
                }
                arena_free_list0_clone(HOST(state->value_08));
            }
        }
        arena_free_list0_clone(state);
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;

    default:
        break;
    }

    state->frame_00++;
    battle_command_task_abort_check(battle_configured_effect_model_task_config, &task->state_19);
}
