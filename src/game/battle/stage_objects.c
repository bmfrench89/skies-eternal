/*
 * stage_objects: stage objects: their paths and their per-frame draw..
 */

#include "battle_object.h"
#include "guest.h"
#include "battle_stage.h"
#include "render_state.h"
#include "battle_resource.h"
#include "task.h"
#include "battle_data.h"
#include "battle_slot.h"
#include "battle_party.h"
#include "game_progress.h"
#include "effect_animation.h"

typedef float f32;
typedef signed short s16;
typedef unsigned char u8;
typedef signed int s32;
typedef unsigned int u32;
typedef unsigned short u16;
typedef signed char s8;

typedef struct SourceData {
    char pad_00[0x1C];
    Vec3f vector;
} SourceData;

typedef struct OutputData {
    char pad_00[0x10];
    f32 value_10;
} OutputData;

typedef struct TaskPayload {
    GuestPtr source;            /* a stage object */
    GuestPtr output;            /* its 0x54-byte extra */
    char pad_08[2];
    s16 limit;
    char pad_0C[0xC];
    Vec3f vector;
    char pad_24[0x20];
    f32 value_44;
    s16 mode_48;
    s16 pad_4A;
    s16 counter;
    s16 field_4E;
} TaskPayload;

typedef struct TaskInner {
    char pad_00[0x4C];
    TaskPayload *payload;
} TaskInner;

typedef struct TaskObject {
    char pad_00[0x19];
    u8 state;
    char pad_1A[0xA];
    TaskInner *inner;
} TaskObject;

typedef struct BattleNinjaHasChunkTag2aNested {
    u32 header_00;              /* retail halfwords tag (+0x00) and size (+0x02) */
} BattleNinjaHasChunkTag2aNested;

typedef struct BattleNinjaHasChunkTag2aLink {
    GuestPtr nested_00;
} BattleNinjaHasChunkTag2aLink;

typedef struct BattleNinjaHasChunkTag2aObject {
    unsigned char pad_00[4];
    GuestPtr link_04;
} BattleNinjaHasChunkTag2aObject;

typedef struct BattleStagePathHandlerOutputData {
    char pad_00[0x10];
    f32 value_10;
    char pad_14[0x3C];
    s32 flags_50;
} BattleStagePathHandlerOutputData;

typedef struct Motion {
    s16 mode_00;
    s16 limit_02;
    Vec3f position_04;
    Vec3f target_10;
    s16 steps_1C;
    s16 count_1E;
    s16 wait_20;
} Motion;

typedef struct BattleStagePathHandlerTaskPayload {
    GuestPtr source;            /* a stage object */
    GuestPtr output;            /* its 0x54-byte extra */
    Motion motion_08;
    Vec3f step_2C;
    Vec3f origin_38;
    f32 speed_44;
    s16 mode_48;
    s16 axis_4A;
    s16 counter;
    s16 field_4E;
} BattleStagePathHandlerTaskPayload;

typedef struct BattleStagePathHandlerTaskInner {
    char pad_00[0x4C];
    BattleStagePathHandlerTaskPayload *payload;
} BattleStagePathHandlerTaskInner;

typedef struct BattleStagePathHandlerTaskObject {
    char pad_00[0x18];
    u8 flags_18;
    u8 state;
    char pad_1A[0xA];
    BattleStagePathHandlerTaskInner *inner;
} BattleStagePathHandlerTaskObject;

typedef struct Vec3AdvanceWithEndpointModeRecord {
    u8 pad_00[0x08];
    s32 mode_08;
    Vec3f vector_0C;
    u8 pad_18[0x04];
    Vec3f vector_1C;
    Vec3f vector_28;
    s16 transition_34;
} Vec3AdvanceWithEndpointModeRecord;

typedef struct RegistrySlot {
    void *field_00;
    SkiesTask *field_04;
    void *field_08;
    u8 field_0C;
    char pad_0D[3];
} RegistrySlot;

typedef struct RegistryEntry {
    char pad_00[0x24];
    u32 field_24;
    char pad_28[8];
    s16 field_30;
    char pad_32[0x32];
    char data_64[4];
} RegistryEntry;

typedef struct PositionObject {
    char pad_00[0x3C];
    Vec3f position;
} PositionObject;

typedef struct BattleObjectGlideTaskTaskPayload {
    char pad_00[4];
    GuestPtr object;
    s32 mode;
    Vec3f target;
    s16 frame_count;
    char pad_1E[2];
    Vec3f delta;
    Vec3f vector;
    s16 reversed;
} BattleObjectGlideTaskTaskPayload;

typedef struct BattleObjectGlideTaskTaskInner {
    char pad_00[0x4C];
    BattleObjectGlideTaskTaskPayload *payload;
} BattleObjectGlideTaskTaskInner;

typedef struct BattleObjectGlideTaskTaskObject {
    char pad_00[0x18];
    u8 flags;
    u8 state;
    char pad_1A[0xA];
    BattleObjectGlideTaskTaskInner *inner;
} BattleObjectGlideTaskTaskObject;

typedef struct BattleStageHeadingTaskRecord {
    u8 pad_00[8];
    f32 x_08;
    f32 y_0C;
    f32 z_10;
    u8 pad_14[4];
} BattleStageHeadingTaskRecord;

typedef struct BattleStageHeadingTaskHolder {
    GuestPtr records_00;
    u8 pad_04[4];
    f32 x_08;
    f32 y_0C;
    f32 z_10;
} BattleStageHeadingTaskHolder;

typedef struct BattleStageHeadingTaskNode {
    u8 pad_00[4];
    GuestPtr holder_04;
    f32 position_08[3];
    u8 pad_14[0x18];
    GuestPtr next_2C;
} BattleStageHeadingTaskNode;

typedef struct BattleStageHeadingTaskAnchor {
    GuestPtr node_00;
    u8 pad_04[0x18];
    f32 offset_1C[3];
    u8 pad_28[4];
    s32 heading_2C;
} BattleStageHeadingTaskAnchor;

typedef struct BattleStageHeadingTaskPayload {
    GuestPtr anchor_00;
    s16 direction_04;
} BattleStageHeadingTaskPayload;

typedef struct BattleStageHeadingTaskInner {
    u8 pad_00[0x4C];
    BattleStageHeadingTaskPayload *payload_4C;
} BattleStageHeadingTaskInner;

typedef struct BattleStageHeadingTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0xA];
    BattleStageHeadingTaskInner *inner_24;
} BattleStageHeadingTaskTask;

typedef struct BattleStageHeadingTaskPose {
    u8 pad_00[4];
    s32 angle_04;
    u8 pad_08[8];
} BattleStageHeadingTaskPose;

typedef struct BattleEffectQuadStepAtlasVertex {
    s16 index_00;
    s16 u_02;
    s16 v_04;
} BattleEffectQuadStepAtlasVertex;

typedef struct BattleEffectQuadStepAtlasMesh {
    u8 pad_00[0x18];
    BattleEffectQuadStepAtlasVertex vertices_18[4];
} BattleEffectQuadStepAtlasMesh;

typedef struct BattleEffectQuadStepAtlasObject {
    u8 pad_00[4];
    GuestPtr mesh_04;
} BattleEffectQuadStepAtlasObject;

typedef struct BattleEffectQuadStepAtlasOwner {
    u8 pad_00[4];
    GuestPtr object_04;
} BattleEffectQuadStepAtlasOwner;

typedef struct BattleEffectQuadStepAtlasPayload {
    s16 width_00;
    s16 height_02;
    s16 extent_04;
    s16 count_06;
    s16 delay_08;
    s16 tick_0A;
    s16 frame_0C;
} BattleEffectQuadStepAtlasPayload;

typedef struct BattleEffectQuadStepAtlasInner {
    GuestPtr owner_00;
    u8 pad_04[0x48];
    BattleEffectQuadStepAtlasPayload *payload_4C;
} BattleEffectQuadStepAtlasInner;

typedef struct BattleEffectQuadStepAtlasTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0xA];
    BattleEffectQuadStepAtlasInner *inner_24;
} BattleEffectQuadStepAtlasTask;

typedef struct OutputState {
    GuestPtr owner;
    char pad_04[0x1C];
    f32 value_20;
} OutputState;

typedef struct AnglePayload {
    f32 scale;
    f32 step;
    f32 angle;
    GuestPtr output;
} AnglePayload;

typedef struct BattleStageSineBobTaskTaskInner {
    char pad_00[0x4C];
    AnglePayload *payload;
} BattleStageSineBobTaskTaskInner;

typedef struct BattleStageSineBobTaskTaskObject {
    char pad_00[0x18];
    u8 flags;
    u8 state;
    char pad_1A[0xA];
    BattleStageSineBobTaskTaskInner *inner;
} BattleStageSineBobTaskTaskObject;

typedef struct StepPayload {
    f32 step;
    s16 mode;
    char pad_06[2];
    GuestPtr output;
} StepPayload;

typedef struct BattleStageStepTaskTaskInner {
    char pad_00[0x4C];
    StepPayload *payload;
} BattleStageStepTaskTaskInner;

typedef struct BattleStageStepTaskTaskObject {
    char pad_00[0x18];
    u8 flags;
    u8 state;
    char pad_1A[0xA];
    BattleStageStepTaskTaskInner *inner;
} BattleStageStepTaskTaskObject;

typedef struct PositionState {
    GuestPtr owner;
    char pad_04[0x24];
    s32 x_28;
    s32 y_2C;
    s32 z_30;
} PositionState;

typedef struct PositionPayload {
    s32 x_step;
    s32 y_step;
    s32 z_step;
    s32 reverse;
    char pad_10[0xC];
    GuestPtr position;
} PositionPayload;

typedef struct BattleStageRotationTaskTaskInner {
    char pad_00[0x4C];
    PositionPayload *payload;
} BattleStageRotationTaskTaskInner;

typedef struct BattleStageRotationTaskTaskObject {
    char pad_00[0x18];
    u8 flags;
    u8 state;
    char pad_1A[0xA];
    BattleStageRotationTaskTaskInner *inner;
} BattleStageRotationTaskTaskObject;

typedef struct DelayPayload {
    u16 counter;
    u16 limit;
    char dispatch_data[1];
} DelayPayload;

typedef struct BattleStageDelayedMotionTaskTaskInner {
    GuestPtr owner;
    char pad_04[0x48];
    DelayPayload *payload;
} BattleStageDelayedMotionTaskTaskInner;

typedef struct BattleStageDelayedMotionTaskTaskObject {
    char pad_00[0x18];
    u8 flags;
    u8 state;
    char pad_1A[0xA];
    BattleStageDelayedMotionTaskTaskInner *inner;
} BattleStageDelayedMotionTaskTaskObject;

typedef struct BattleStageVectorStreamTaskWork {
    u16 counter;
    u16 limit;
    s16 wait_id;
    char pad_06[2];
    u32 field_08;
    u8 payload[0x14];
    GuestPtr resource_20;       /* path +0x14: chunk_edit_measure_vertex_distances's distances */
    char pad_24[8];
    GuestPtr resource_2C;       /* path +0x20: chunk_edit_copy_vertex_positions's points */
} BattleStageVectorStreamTaskWork;

typedef struct BattleStageVectorStreamTaskInner {
    GuestPtr target;
    char pad_04[0x48];
    BattleStageVectorStreamTaskWork *work;
} BattleStageVectorStreamTaskInner;

typedef struct BattleStageVectorStreamTaskState {
    char pad_00[0x18];
    u8 flags;
    u8 mode;
    char pad_1A[0xA];
    BattleStageVectorStreamTaskInner *inner;
} BattleStageVectorStreamTaskState;

typedef struct BattleStageDrawFadedContext {
    u32 flags_00;
    u32 word_04;
    u32 flags_08;
    f32 value_0C;
    f32 value_10;
    f32 value_14;
    f32 value_18;
    u32 word_1C;
    u32 word_20;
    u32 word_24;
} BattleStageDrawFadedContext;

typedef struct BattleStageDrawFadedSubObject {
    char pad_00[8];
    f32 x;
    f32 y;
    f32 z;
    char pad_14[0x18];
    GuestPtr field_2C;
} BattleStageDrawFadedSubObject;

typedef struct BattleStageDrawFadedObject {
    BattleStageDrawFadedSubObject *field_00;
    char pad_04[4];
    void *field_08;
} BattleStageDrawFadedObject;

typedef struct BattleStageDrawFadedWork {
    char pad_00[0x0C];
    f32 value_0C;
    f32 value_10;
    f32 value_14;
    f32 value_18;
    f32 value_1C;
    f32 value_20;
    f32 value_24;
    f32 value_28;
    char pad_2C[0x14];
    int field_40;
    u32 field_44;
    f32 value_48;
    GuestPtr field_4C;          /* the alpha tree (battle_model_tree_build_alpha_table) */
    int flags_50;
} BattleStageDrawFadedWork;

typedef struct BattleStageDrawFadedInner {
    GuestPtr object;
    char pad_04[4];
    GuestPtr field_08;
    char pad_0C[0xC];
    s16 kind_18;
    char pad_1A[2];
    f32 x, y, z;
    char pad_28[0x1C];
    u8 kind_44;
    char pad_45[7];
    BattleStageDrawFadedWork *work;
} BattleStageDrawFadedInner;

typedef struct BattleStageDrawFadedState {
    char pad_00[0x18];
    u8 flags;
    u8 state;
    char pad_1A[0x0A];
    BattleStageDrawFadedInner *inner;
} BattleStageDrawFadedState;

typedef struct E664Payload {
    f32 value_00;
    char pad_04[0x0C];
    f32 x_10;
    f32 y_14;
    f32 z_18;
    f32 w_1C;
    char pad_20[0x20];
    int mode_40;
    u32 callback_44;
    f32 callback_value_48;
    GuestPtr callback_4C;       /* the alpha tree (battle_model_tree_build_alpha_table) */
    int flags_50;
} E664Payload;

typedef struct E664Auxiliary {
    u32 pad_00;
    u32 limit;
} E664Auxiliary;

typedef struct E664Inner {
    GuestPtr object;
    char pad_04[4];
    u32 flags_08;
    GuestPtr auxiliary;
    GuestPtr resource;
    char pad_14[2];
    s16 record_index;
    s16 kind_18;
    char pad_1A[2];
    f32 x_1C;
    f32 y_20;
    f32 z_24;
    u32 rotation[3];
    f32 scale_x_34;
    f32 scale_y_38;
    f32 scale_z_3C;
    char pad_40[4];
    u8 mode_44;
    char pad_45[7];
    E664Payload *payload;
} E664Inner;

typedef struct E664Task {
    char pad_00[0x18];
    u8 flags;
    u8 state;
    char pad_1A[0x0A];
    E664Inner *inner;
} E664Task;

typedef struct E664Record {
    u32 words[3];
    f32 values[4];
    u32 tail[3];
} E664Record;

typedef struct E968Payload {
    f32 value_00;
    char pad_04[0x08];
    f32 value_0C;
    f32 x_10;
    f32 y_14;
    f32 z_18;
    f32 w_1C;
    char pad_20[0x20];
    int mode_40;
    u32 callback_44;
    f32 callback_value_48;
} E968Payload;

typedef struct E968Position {
    char pad_00[8];
    f32 x_08;
    f32 y_0C;
    f32 z_10;
} E968Position;

typedef struct E968Object {
    char pad_00[8];
    f32 x_08;
    f32 y_0C;
    f32 z_10;
    char pad_14[0x18];
    GuestPtr parent_2C;
} E968Object;

typedef struct E968Inner {
    GuestPtr object;
    char pad_04[4];
    GuestPtr resource_08;
    GuestPtr auxiliary;
    char pad_10[8];
    s16 kind_18;
    char pad_1A[2];
    f32 x_1C;
    f32 y_20;
    f32 z_24;
    char pad_28[0x1C];
    u8 mode_44;
    char pad_45[7];
    E968Payload *payload;
} E968Inner;

typedef struct E968Task {
    char pad_00[0x19];
    u8 state;
    char pad_1A[0x0A];
    E968Inner *inner;
} E968Task;

typedef struct E968Lookup {
    E968Position *position;
    Vec3f world;
} E968Lookup;

typedef struct BattleMaModelCopyTextureWordCopySourceInner {
    char pad_0[0x8];
    u32 value;
} BattleMaModelCopyTextureWordCopySourceInner;

typedef struct BattleMaModelCopyTextureWordCopySource {
    GuestPtr inner;
} BattleMaModelCopyTextureWordCopySource;

typedef struct BattleMaModelCopyTextureWordMatchData {
    char pad_0[0xC];
} BattleMaModelCopyTextureWordMatchData;

typedef struct BattleMaModelCopyTextureWordMiddle {
    char pad_0[0x8];
    GuestPtr copy_source;       /* the texture list */
    char pad_C[0x4];
    GuestPtr match_data;        /* the registry node */
} BattleMaModelCopyTextureWordMiddle;

typedef struct BattleMaModelCopyTextureWordEntry {
    char pad_0[0x24];
    BattleMaModelCopyTextureWordMiddle *middle;
} BattleMaModelCopyTextureWordEntry;

typedef struct BattleMaModelCopyTextureWordArg {
    GuestPtr dest;
} BattleMaModelCopyTextureWordArg;

typedef struct BattleMaModelCopyTextureWordLoopState {
    u8 index;
    BattleMaModelCopyTextureWordEntry *current_entry;
    BattleMaModelCopyTextureWordEntry *found_entry;
} BattleMaModelCopyTextureWordLoopState;

typedef struct MatchData {
    char pad_00[0xC];
} MatchData;

typedef struct Entry {
    char pad_00[0x24];
    BattleObject *middle;
} Entry;

typedef struct BattleNinjaTreeApplyColourNode {
    char pad_00[0x2C];
    GuestPtr child_2C;
    GuestPtr child_30;
} BattleNinjaTreeApplyColourNode;

typedef struct ColorTriplet {
    float red;
    float green;
    float blue;
} ColorTriplet;

typedef struct ColorTable {
    ColorTriplet values[6];
} ColorTable;

typedef struct ColorBytes {
    u8 alpha;
    u8 red;
    u8 green;
    u8 blue;
} ColorBytes;

typedef struct BattleActiveStatusValueData {
    u8 padding_00[0x5C];
    s16 value_5C;
} BattleActiveStatusValueData;

typedef struct BattleActiveByteValueNormalisedData {
    u8 pad_00[0x5A];
    s16 value_5A;
} BattleActiveByteValueNormalisedData;

typedef struct {
    char pad0[0x1e0];
    GuestPtr value_1e0;
    GuestPtr value_1e4;
} ValueBlock;

typedef struct {
    char pad0[0x4c];
    ValueBlock *values;
} Inner;

typedef struct {
    char pad0[0x24];
    Inner *inner;
} Outer;

typedef struct ChildValueBlock {
    char pad0[0x28];
    u32 flags_28;
} ChildValueBlock;

typedef struct ChildInner {
    char pad0[0x4c];
    ChildValueBlock *values;
} ChildInner;

typedef struct BattleCharacterFlagAttachmentTasksValueBlock {
    char pad0[0x1e0];
    GuestPtr value_1e0;
    GuestPtr value_1e4;
    GuestPtr value_1e8;
} BattleCharacterFlagAttachmentTasksValueBlock;

typedef struct BattleCharacterFlagAttachmentTasksInner {
    char pad0[0x4c];
    BattleCharacterFlagAttachmentTasksValueBlock *values;
} BattleCharacterFlagAttachmentTasksInner;

typedef struct {
  u8 unknown00[8];
  void *model;
  char name[1];
} Resource;

typedef struct {
  GuestPtr handle;
  u8 unknown04[4];
  GuestPtr texture;
  GuestPtr animation;
  GuestPtr resource;
  u16 unknown14;
  s16 selector;
  u8 unknown18[4];
  Vec3f position;
  int rotation[3];
  u8 unknown34[0x10];
  u8 opacity;
  u8 unknown45[7];
} Model;

typedef struct Actor {
  s8 index;
  u8 unknown01[0x153];
  GuestPtr model;
  u8 unknown158[12];
  float opacity;
  u8 unknown168[0x78];
  GuestPtr first, second, third;
  u32 flags;
  s8 variant, color;
} Actor;

typedef struct {
  Model model;
  Actor *actor;
} OwnerPayload;

typedef struct {
  u8 unknown00[0x24];
  OwnerPayload *payload;
} OwnerTask;

typedef struct {
  s16 frame;
  u8 unknown02[2];
  u32 flags;
  GuestPtr owner;
  GuestPtr controller;
  float opacity;
  s16 counter;
  u8 unknown16[0x12];
  u32 options;
  s16 transform;
  u8 unknown2E[2];
  Vec3f position, rotation;
  s16 variant;
  s8 color;
  u8 unknown4B;
  float animation;
} State;

typedef struct {
  Model model;
  State *state;
} Payload;

typedef struct Task {
  u8 unknown00[0x18];
  u8 flags, phase;
  u8 unknown1A[10];
  Payload *payload;
} Task;

typedef struct {
  u8 unknown00[0x5C];
  s16 color;
} SelectedPayload;

typedef struct {
  u8 unknown00[0x24];
  SelectedPayload *payload;
} Selected;

typedef struct {
  u32 words[10];
} Context;

typedef struct BattleSlotUpdateLowValueFlagInner {
    s16 pad_00;
    s16 state_02;
} BattleSlotUpdateLowValueFlagInner;

_Static_assert(sizeof(TaskPayload) == 0x50, "the path payload keeps its retail 0x50 bytes");
_Static_assert(__builtin_offsetof(TaskInner, payload) == 0x50, "the payload is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(TaskObject, inner) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(sizeof(BattleStagePathHandlerTaskPayload) == 0x50, "the path payload keeps its retail 0x50 bytes");
_Static_assert(__builtin_offsetof(BattleStagePathHandlerTaskPayload, step_2C) == 0x2C, "retail +0x2C");
_Static_assert(__builtin_offsetof(BattleStagePathHandlerTaskInner, payload) == 0x50, "the payload is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleStagePathHandlerTaskObject, inner) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(__builtin_offsetof(RegistryEntry, field_30) == 0x30 && __builtin_offsetof(RegistryEntry, data_64) == 0x64, "the control record keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleObjectGlideTaskTaskPayload, delta) == 0x1C && __builtin_offsetof(BattleObjectGlideTaskTaskPayload, reversed) == 0x34, "the glide payload keeps retail offsets (vec3_advance_with_endpoint_mode)");
_Static_assert(__builtin_offsetof(BattleObjectGlideTaskTaskInner, payload) == 0x50, "the payload is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleObjectGlideTaskTaskObject, inner) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(sizeof(BattleStageHeadingTaskNode) == 0x30, "Ninja objects keep their retail layout");
_Static_assert(__builtin_offsetof(BattleStageHeadingTaskAnchor, heading_2C) == 0x2C, "the stage object keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleStageHeadingTaskInner, payload_4C) == 0x50, "the payload is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleStageHeadingTaskTask, inner_24) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(__builtin_offsetof(BattleEffectQuadStepAtlasInner, payload_4C) == 0x50, "the payload is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleEffectQuadStepAtlasTask, inner_24) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(sizeof(AnglePayload) == 0x10, "the payload keeps its retail 0x10 bytes");
_Static_assert(__builtin_offsetof(OutputState, value_20) == 0x20, "the stage object keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleStageSineBobTaskTaskInner, payload) == 0x50, "the payload is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleStageSineBobTaskTaskObject, inner) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(sizeof(StepPayload) == 0xC, "the payload keeps its retail 0xC bytes");
_Static_assert(__builtin_offsetof(BattleStageStepTaskTaskInner, payload) == 0x50, "the payload is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleStageStepTaskTaskObject, inner) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(sizeof(PositionPayload) == 0x20, "the payload keeps its retail 0x20 bytes");
_Static_assert(__builtin_offsetof(PositionState, x_28) == 0x28, "the stage object keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleStageRotationTaskTaskInner, payload) == 0x50, "the payload is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleStageRotationTaskTaskObject, inner) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(__builtin_offsetof(BattleStageDelayedMotionTaskTaskInner, payload) == 0x50, "the payload is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleStageDelayedMotionTaskTaskObject, inner) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(__builtin_offsetof(BattleStageVectorStreamTaskWork, resource_2C) == 0x2C, "the work record keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleStageVectorStreamTaskInner, work) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleStageVectorStreamTaskState, inner) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(sizeof(BattleStageDrawFadedWork) == 0x54, "the stage extra keeps its retail 0x54 bytes");
_Static_assert(__builtin_offsetof(BattleStageDrawFadedSubObject, field_2C) == 0x2C, "Ninja objects keep retail offsets");
_Static_assert(__builtin_offsetof(BattleStageDrawFadedInner, kind_18) == 0x18 && __builtin_offsetof(BattleStageDrawFadedInner, kind_44) == 0x44, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleStageDrawFadedInner, work) == 0x50, "the extra is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleStageDrawFadedState, inner) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(sizeof(E664Payload) == 0x54, "the stage extra keeps its retail 0x54 bytes");
_Static_assert(__builtin_offsetof(E664Inner, kind_18) == 0x18 && __builtin_offsetof(E664Inner, mode_44) == 0x44, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(E664Inner, payload) == 0x50, "the extra is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(E664Task, inner) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(__builtin_offsetof(E968Payload, callback_value_48) == 0x48, "the stage extra keeps retail offsets");
_Static_assert(__builtin_offsetof(E968Object, parent_2C) == 0x2C, "Ninja objects keep retail offsets");
_Static_assert(__builtin_offsetof(E968Inner, kind_18) == 0x18 && __builtin_offsetof(E968Inner, mode_44) == 0x44, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(E968Inner, payload) == 0x50, "the extra is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(E968Task, inner) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(__builtin_offsetof(BattleMaModelCopyTextureWordMiddle, match_data) == 0x10, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleMaModelCopyTextureWordEntry, middle) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(__builtin_offsetof(Entry, middle) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(__builtin_offsetof(BattleNinjaTreeApplyColourNode, child_2C) == 0x2C, "child at retail +0x2C");
_Static_assert(__builtin_offsetof(BattleNinjaTreeApplyColourNode, child_30) == 0x30, "sibling at retail +0x30");
_Static_assert(__builtin_offsetof(ValueBlock, value_1e4) == 0x1E4, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(Inner, values) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCharacterFlagAttachmentTasksValueBlock, value_1e8) == 0x1E8, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCharacterFlagAttachmentTasksInner, values) == 0x50 && __builtin_offsetof(ChildInner, values) == 0x50, "the records are the battle objects' host pointers at +0x50");
_Static_assert(sizeof(Model) == 0x4C, "the model reference keeps retail layout");
_Static_assert(__builtin_offsetof(Actor, model) == 0x154 && __builtin_offsetof(Actor, first) == 0x1E0 && __builtin_offsetof(Actor, flags) == 0x1EC, "the battle state keeps retail offsets");
_Static_assert(sizeof(State) == 0x50, "the attachment record keeps its retail 0x50 bytes");
_Static_assert(__builtin_offsetof(Resource, model) == __builtin_offsetof(BattleResourceNode, model_08) && __builtin_offsetof(Resource, name) == __builtin_offsetof(BattleResourceNode, name_10), "the node view matches the host registry node");
_Static_assert(__builtin_offsetof(OwnerPayload, actor) == 0x50 && __builtin_offsetof(Payload, state) == 0x50, "the records are the battle objects' host pointers at +0x50");
_Static_assert(__builtin_offsetof(Task, payload) == 0x28 && __builtin_offsetof(OwnerTask, payload) == 0x28, "task slot 0 is at host +0x28");

extern const ColorTable ninja_tree_primary_colors;
extern const ColorTable ninja_tree_secondary_colors;
extern const char battle_e99_level_name_format[];
extern const char battle_e99_name_format[];
extern u8 vyse_titles[];
extern void* battle_stage_kind_callbacks[];
extern SkiesTask *battle_piece_tasks[];
extern BattleSlotMotion battle_slots[];
extern SkiesBattleMember *battle_members[];
extern SkiesTask *battle_character_tasks[];
extern BattleStageState battle_stage_state;
extern RegistrySlot battle_light_registry[];
extern int battle_attachment_saved_mode;
extern u32 attachment_model_loading;
extern int battle_initiative;
extern BattleParty *party_spirit;
extern SkiesTask *battle_debug_root;

extern s16 battle_action_id_range_group(int value);
extern int battle_resource_register_id(void *entries, int key, void *payload);
extern int battle_stage_edge_approach_factor(Vec3f *vector, f32 *out, u8 mode);
extern void battle_stage_wave_vertices(void *target, void *payload, float value);
extern void battle_stage_object_draw_animated(void *value, f32 amount);
extern void battle_stage_object_draw(BattleStageDrawFadedInner *object);
extern void battle_model_tree_fade_vertex_alpha(void *field, void *object, f32 fade);
extern int battle_model_fade_channel_step(BattleStageDrawFadedState *state, s16 mode);
extern void battle_camera_copy_state_64(BattleStageHeadingTaskPose *pose);
extern int name_is_ma1_or_ma2(void *);
extern int battle_character_exists(int value);
extern void battle_character_pop_draw_context(void);
extern s8 battle_name_classify_six_pairs(const char *value);
extern void battle_model_reference_draw_with_motion(Model *, int, void *, EffectAnimation *, float);
extern int battle_render_get_secondary_mode(void);
extern void battle_render_set_secondary_mode(int value);
extern void battle_model_reference_load_by_id(int, Model *);
extern void battle_effect_render_context_init(Context *, float, u32, u8 *);
extern u8 battle_parse_save_command_name(s8 *name, s32 *output);
extern s16 battle_ninja_count_texture_chunks(BattleNinjaHasChunkTag2aObject *object);
extern void battle_object_submit_glow(void *work);
extern void *battle_light_registry_get_value(s32 index);
extern PositionObject *battle_descriptor_registry_entry(s32 index);
extern void battle_model_record_read_chunk_value(void *, GuestPtr *, int, int);
extern void battle_resource_node_drop_reference(Resource *, int);
extern void battle_vector_copy(Vec3f *dst, Vec3f *src);
extern int battle_object_operation_return_one(void *object, BattleStageDrawFadedSubObject **output);
extern void battle_motion_matrix_remove_by_node(void *, void *, u16);
extern void battle_motion_matrix_push(void *, void *, u16, int);
extern void fog_turn_off(void);
extern int draw_context_pop(E664Record *record);
extern int draw_context_push(BattleStageDrawFadedContext *context);
extern void draw_context_init_default(BattleStageDrawFadedContext *context);
extern void arena_free_list0_clone(void *resource);
extern void *arena_allocate_tracked(int);
extern s8 party_work_out_vyse_title(void);
extern void chunk_edit_write_material_words(BattleNinjaTreeApplyColourNode *object, int value, int channel, int mode, int layer, int unused);
extern int chunk_edit_find_next_chunk(int kind, BattleNinjaTreeApplyColourNode *object, void **current, void **next, int first, int lo_wide, int hi_wide);
extern void chunk_edit_copy_vertex_positions(void *target, void *payload);
extern void chunk_edit_measure_vertex_distances(void *target, void *payload);
extern void *chunk_edit_first_drawable_forward(void *target, void *payload, int mode);
extern void fn_80232E94(void *address, u32 length);
extern void fn_8024DA8C(void);
extern int fn_8025CB24(char *destination, const char *format, ...);
extern int game_rand(void);
extern f32 angle_sine_16bit(s32 angle);
extern void vector_normalise(Vec3f *vector);
extern int render_texture_select_list(void *value);

void battle_stage_path_start_next_segment(TaskObject *task);
s32 battle_ninja_has_chunk_tag_2a(BattleNinjaHasChunkTag2aObject *object);
void battle_stage_path_handler(BattleStagePathHandlerTaskObject *task);
void vec3_advance_with_endpoint_mode(Vec3AdvanceWithEndpointModeRecord *state, Vec3f *value);
void battle_object_glide_task(BattleObjectGlideTaskTaskObject *task);
void battle_stage_heading_task(BattleStageHeadingTaskTask *task);
void battle_effect_quad_step_atlas(BattleEffectQuadStepAtlasTask *task);
void battle_stage_sine_bob_task(BattleStageSineBobTaskTaskObject *task);
void battle_stage_step_task(BattleStageStepTaskTaskObject *task);
void battle_stage_rotation_task(BattleStageRotationTaskTaskObject *task);
void battle_stage_delayed_motion_task(BattleStageDelayedMotionTaskTaskObject *task);
void battle_stage_vector_stream_task(BattleStageVectorStreamTaskState *state);
void battle_stage_draw_faded(BattleStageDrawFadedState *state);
void battle_stage_draw_animated(E664Task *task);
void battle_stage_draw_collision_faded(E968Task *task);
void battle_stage_draw_fixed_mode(E664Task *task);
void* battle_stage_task_kind_callback(int index_wide);
void battle_render_mode_from_scene(void);
void battle_ma_model_copy_texture_word(BattleMaModelCopyTextureWordArg *copy);
int battle_ma_model_find_first(Entry **out);
void battle_ninja_tree_apply_colour(BattleNinjaTreeApplyColourNode *root, int mask, void *value, int mode, int flags);
void ninja_tree_apply_value_forward(void *root, int mask, void *value, int mode, int flags);
u32 battle_palette_colour(int index_wide, int alternate_wide, ColorBytes *out);
s32 battle_active_status_value(int index_wide);
void battle_model_apply_palette_colour(void *object_tree, void *palette);
s8 battle_e99_resources_register(void *entries, const char *name, int unused_wide, int kind_wide, s32 payload);
s8 battle_active_byte_value_normalised(int index_wide);
int battle_character_attachment_task(Outer *obj, void **out, int mode);
void battle_character_flag_attachment_tasks(SkiesTask *obj);
void battle_attachment_model_task(Task *task);
int battle_character_attachment_object(void *owner, int selector_wide, void **output);
int battle_slot_random_progress_test(int index);
void battle_slot_update_low_value_flag(int index_wide);
void battle_slot_advance_accumulator(int index_wide);

/* --- 0x8000CEE8: start the next segment of a stage object path --- */

/*
 * Departure from the decomp: the 0x50-byte path payload (the stage object's +0x4C record, created by
 * battle_stage_effect_create_kind_c) keeps retail layout, so its stage object and extra words (+0x00,
 * +0x04) are guest addresses; the payload itself is the stage object's host pointer
 * at +0x50 (battle_object.h).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Counts the segment; past the limit (unless it is -1) the task goes to state 3.
 * Otherwise it clears the wait, sets the fade mode (0 with the extra's value at
 * lbl_80348138 when the speed is not lbl_80348140, else 1), copies the stage
 * object's position into the payload (battle_vector_copy) and goes to state 2.
 */

void battle_stage_path_start_next_segment(TaskObject *task) {
    TaskPayload *payload = task->inner->payload;
    SourceData *source = HOST(payload->source);
    OutputData *output = HOST(payload->output);

    payload->counter++;
    if (payload->limit != -1 && payload->counter > payload->limit) {
        task->state = 3;
    } else {
        payload->field_4E = 0;
        if (0.0f != payload->value_44) {
            output->value_10 = -1.0f;
            payload->mode_48 = 0;
        } else {
            payload->mode_48 = 1;
        }
        battle_vector_copy(&payload->vector, &source->vector);
        task->state = 2;
    }
}

/* --- 0x8000CF94: test a Ninja object's vertex list for chunk tag 0x2A --- */

/*
 * Departure from the decomp: the object is model file data at its retail layout (model_data.h), so its
 * model word (+0x04) and the model's vertex list word (+0x00) hold guest addresses,
 * read through HOST() (host pointers would read the model at +0x08). The vertex list is
 * host-order 32-bit words, so retail's halfword load of the chunk header (+0x00) is the
 * high half of its first word, as battle_model_tree_build_alpha_table and battle_model_tree_fade_vertex_alpha read it. battle_stage_object_create
 * passes the object as a host pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Returns 1 when the object has a model, battle_ninja_count_texture_chunks counts at least one chunk and the
 * low byte of the vertex list's chunk header is 0x2A; 0 otherwise.
 */

s32 battle_ninja_has_chunk_tag_2a(BattleNinjaHasChunkTag2aObject *object)
{
    if (object->link_04 != 0 && battle_ninja_count_texture_chunks(object) != 0) {
        switch ((u8)(((BattleNinjaHasChunkTag2aNested *)HOST(((BattleNinjaHasChunkTag2aLink *)HOST(object->link_04))->nested_00))->header_00 >> 16)) {
        case 0x2A:
            return 1;
        }
    }

    return 0;
}

/* --- 0x8000CFFC: stage object path handler --- */

/*
 * Departure from the decomp: the 0x50-byte path payload (the stage object's +0x4C record, created by
 * battle_stage_effect_create_kind_c) keeps retail layout, so its stage object and extra words (+0x00,
 * +0x04) are guest addresses; the payload itself is the stage object's host pointer
 * at +0x50 (battle_object.h).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Sets extra flag 0x80000000. State 0 derives the per-step vector from the
 * segment's start and target (normalised, vector_normalise, times the step count), the
 * origin and the moving axis, the fade speed and mode, and goes to state 2 (state 3
 * when there are no steps). State 2 fades the extra's value in or out, or, when
 * holding, clears the flag and waits for the object to pass the target on the
 * moving axis, then either waits (state 1) or starts the next segment
 * (battle_stage_path_start_next_segment); it moves the object by the step. State 1 counts the wait; state 3
 * sets the value to lbl_80348138; state 4 sets task flag 0x40.
 */

static inline void scale_vector(Vec3f *vector, Vec3f *source, Motion *motion)
{
    vector->x = source->x * (f32)motion->steps_1C;
    vector->y = source->y * (f32)motion->steps_1C;
    vector->z = source->z * (f32)motion->steps_1C;
}

static inline s32 reached_target(BattleStagePathHandlerTaskPayload *payload, Motion *motion, SourceData *source)
{
    s32 axis = payload->axis_4A;
    f32 position = (&motion->position_04.x)[axis];
    f32 current = (&source->vector.x)[axis];
    if (position > (&motion->target_10.x)[axis]) {
        if (current >= position) {
            return 1;
        }
    } else if (current <= position) {
        return 1;
    }
    return 0;
}

static inline void finish_segment(BattleStagePathHandlerTaskObject *task, BattleStagePathHandlerTaskPayload *payload, Motion *motion)
{
    if (motion->wait_20 != 0) {
        payload->field_4E = 0;
        task->state = 1;
    } else {
        battle_stage_path_start_next_segment(task);
    }
}

/*
 * battle_stage_path_handler: per-frame handler that moves a battle stage object along a path.
 *
 * Game: drives a stage object of the battle scene segment by segment, fading its extra
 *   value in or out and waiting between segments (game meaning of the object inferred
 *   only from battle_object.h).
 * In: task, the stage object's task; its path payload (0x50 bytes, made by battle_stage_effect_create_kind_c).
 * Out: nothing.
 * Side effects: moves the object by the per-step vector, writes the extra's value (+0x10)
 *   and flag 0x80000000, starts the next segment (battle_stage_path_start_next_segment), sets task flag 0x40 in
 *   state 4.
 * Confirmed: read from code. Its step and fade arithmetic contracts to fused multiply-adds
 *   as retail's fp_contract pragma asks (0 before the 2026-10-08 rewrite, 2 after; PR #70,
 *   decision 0013, the development notes "#pragma fp_contract on").
 */
#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
void battle_stage_path_handler(BattleStagePathHandlerTaskObject *task)
{
    SourceData *source;
    BattleStagePathHandlerTaskPayload *payload;
    Motion *motion;
    BattleStagePathHandlerOutputData *output;
    Vec3f delta;
    s32 i;

    payload = task->inner->payload;
    output = HOST(payload->output);
    motion = &payload->motion_08;
    source = HOST(payload->source);
    output->flags_50 |= 0x80000000;

    switch (task->state) {
    case 0:
        if (motion->steps_1C == 0) {
            task->state = 3;
        }
        delta.x = motion->position_04.x - motion->target_10.x;
        delta.y = motion->position_04.y - motion->target_10.y;
        delta.z = motion->position_04.z - motion->target_10.z;
        vector_normalise(&delta);
        scale_vector(&payload->step_2C, &delta, motion);
        for (i = 0; i < 3; i++) {
            (&payload->origin_38.x)[i] = (&motion->position_04.x)[i] - (&payload->step_2C.x)[i] * (f32)motion->count_1E;
            if ((&motion->position_04.x)[i] != (&motion->target_10.x)[i]) {
                payload->axis_4A = i;
            }
        }
        if (motion->mode_00 == 0 && motion->count_1E != 0) {
            payload->speed_44 = 1.0f / (f32)motion->count_1E;
        }
        if (0.0f != payload->speed_44) {
            output->value_10 = -1.0f;
            payload->mode_48 = 0;
        } else {
            payload->mode_48 = 1;
        }
        task->state = 2;
        break;

    case 2:
        switch (payload->mode_48) {
        case 0:
            output->value_10 += payload->speed_44;
            if (output->value_10 >= 0.0f) {
                output->value_10 = 0.0f;
                payload->mode_48 = 1;
            }
            break;
        case 1:
            output->flags_50 &= 0x7FFFFFFF;
            if (0.0f != payload->speed_44) {
                if (reached_target(payload, motion, source) == 1) {
                    payload->mode_48 = 2;
                }
            } else {
                if (reached_target(payload, motion, source) == 1) {
                    finish_segment(task, payload, motion);
                }
            }
            break;
        case 2:
            output->value_10 -= payload->speed_44;
            if (output->value_10 <= -1.0f) {
                output->value_10 = -1.0f;
                finish_segment(task, payload, motion);
            }
            break;
        }
        source->vector.x += payload->step_2C.x;
        source->vector.y += payload->step_2C.y;
        source->vector.z += payload->step_2C.z;
        break;

    case 1:
        payload->field_4E++;
        if (payload->field_4E >= motion->wait_20) {
            battle_stage_path_start_next_segment(task);
        }
        break;

    case 3:
        output->value_10 = -1.0f;
        break;

    case 4:
        task->flags_18 |= 0x40;
        break;
    }
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x8000D488: advance a value by its velocity with endpoint behaviour --- */

/*
 * vec3_advance_with_endpoint_mode: advance a value by its velocity with endpoint behaviour.
 *
 * Game: adds the velocity, picks the non-zero axis and applies the mode at the endpoint; ping-pong
 *   flips the endpoint and reverses.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: writes the value.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void vec3_advance_with_endpoint_mode(Vec3AdvanceWithEndpointModeRecord *state, Vec3f *value)
{
    s16 index;
    index = 0;

    value->x += state->vector_1C.x;
    value->y += state->vector_1C.y;
    value->z += state->vector_1C.z;

    if (state->vector_1C.x != 0.0f) {
        index = 0;
    } else if (state->vector_1C.y != 0.0f) {
        index = 1;
    } else if (state->vector_1C.z != 0.0f) {
        index = 2;
    }

    switch (state->mode_08) {
    case 0:
        if ((&state->vector_1C.x)[index] >= 0.0f) {
            if ((&value->x)[index] >= (&state->vector_0C.x)[index]) {
                battle_vector_copy(&state->vector_28, value);
            }
        } else if ((&value->x)[index] <= (&state->vector_0C.x)[index]) {
            battle_vector_copy(&state->vector_28, value);
        }
        break;
    case 1:
        if ((&state->vector_1C.x)[index] >= 0.0f) {
            if ((&value->x)[index] >= (&state->vector_28.x)[index]) {
                battle_vector_copy(&state->vector_0C, value);
            }
        } else if ((&value->x)[index] <= (&state->vector_28.x)[index]) {
            battle_vector_copy(&state->vector_0C, value);
        }
        break;
    case 2:
        {
        s32 changed = 0;

        if (state->transition_34 == 0) {
            if ((&state->vector_1C.x)[index] >= 0.0f) {
                if ((&value->x)[index] >= (&state->vector_0C.x)[index]) {
                    battle_vector_copy(&state->vector_0C, value);
                    state->transition_34 = 1;
                    changed = 1;
                }
            } else if ((&value->x)[index] <= (&state->vector_0C.x)[index]) {
                battle_vector_copy(&state->vector_0C, value);
                state->transition_34 = 1;
                changed = 1;
            }
        } else if ((&state->vector_1C.x)[index] >= 0.0f) {
            if ((&value->x)[index] >= (&state->vector_28.x)[index]) {
                battle_vector_copy(&state->vector_28, value);
                state->transition_34 = 0;
                changed = 1;
            }
        } else if ((&value->x)[index] <= (&state->vector_28.x)[index]) {
            battle_vector_copy(&state->vector_28, value);
            state->transition_34 = 0;
            changed = 1;
        }

        if (changed == 1) {
            state->vector_1C.x = -1.0f * state->vector_1C.x;
            state->vector_1C.y = -1.0f * state->vector_1C.y;
            state->vector_1C.z = -1.0f * state->vector_1C.z;
        }
        }
        break;
    }
}

/* --- 0x8000D734: object glide task step --- */

/*
 * Departure from the decomp: the 0x38-byte
 * glide payload (the stage object's +0x4C record, created by battle_stage_effect_create_kind_b and read
 * by vec3_advance_with_endpoint_mode at retail offsets) keeps retail layout, so the glided object's
 * word (+0x04) is a guest address; the payload itself is the stage object's host
 * pointer at +0x50 (battle_object.h). The control record behind the registry slot's
 * task (battle_light_registry) is read at its retail offsets (battle_light_task_type2 places the control
 * at +0x28 of it), so its +0x24 word is declared 32 bits instead of a host pointer
 * that would move +0x30 and +0x64.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Does nothing while battle_stage_state flag 0x02000000 is set. State 0 takes registry
 * slot 0's object (battle_descriptor_registry_entry), saves its position (+0x3C), sets the per-frame
 * delta to (target - position) / frame count, or for mode 1 snaps the object to the
 * target and negates the delta, then falls into state 1. State 1, unless the slot
 * is busy (battle_light_registry_get_value), advances the glide with vec3_advance_with_endpoint_mode on the control
 * record's +0x64. State 3 sets task flag 0x40.
 */

void battle_object_glide_task(BattleObjectGlideTaskTaskObject *task)
{
    RegistryEntry *entry;
    BattleObjectGlideTaskTaskPayload *payload;

    if ((battle_stage_state.flags & 0x02000000) != 0) {
        return;
    }

    payload = task->inner->payload;
    entry = (RegistryEntry *)((void *)TASK_SLOT0(battle_light_registry[0].field_04));

    switch (task->state) {
    case 0: {
        PositionObject *object;

        payload->object = GUEST(battle_descriptor_registry_entry(0));
        battle_vector_copy(&((PositionObject *)HOST(payload->object))->position.x, &payload->vector.x);
        object = HOST(payload->object);
        {
            f32 dx = payload->target.x - object->position.x;
            f32 dy = payload->target.y - object->position.y;
            f32 dz = payload->target.z - object->position.z;
            payload->delta.x = dx / (f32)payload->frame_count;
            payload->delta.y = dy / (f32)payload->frame_count;
            payload->delta.z = dz / (f32)payload->frame_count;
        }
        if (payload->mode == 1) {
            battle_vector_copy(&payload->target.x, &((PositionObject *)HOST(payload->object))->position.x);
            payload->delta.x = -1.0f * payload->delta.x;
            payload->delta.y = -1.0f * payload->delta.y;
            payload->delta.z = -1.0f * payload->delta.z;
            payload->reversed = 1;
        } else {
            payload->reversed = 0;
        }
        task->state = 1;
        /* Initialization also performs the state-1 update. */
    }
    case 1:
        if (battle_light_registry_get_value(entry->field_30) == 0) {
            vec3_advance_with_endpoint_mode(payload, entry->data_64);
        }
        break;
    case 2:
        break;
    case 3:
        task->flags |= 0x40;
        break;
    }
}

/* --- 0x8000D8FC: stage object heading task --- */

/*
 * Departure from the decomp: the 8-byte
 * payload (the object's +0x4C record, created by battle_stage_run_command_list command 9) keeps
 * retail layout, so its stage object word (+0x00) is a guest address; the payload
 * is the object's host pointer at +0x50 (battle_object.h). The stage object's model
 * word (+0x00) and the model data it reaches (the Ninja objects' model and child
 * words, +0x04 and +0x2C, and the model's vertex list word, +0x00) keep retail
 * layout (model_data.h), so they are guest addresses read through HOST().
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 (on a model with a root node) folds the positions of the model's first
 * three nodes, the object's offset and the third node's model centre x and z into
 * the object's offset, subtracting the centre from the first four vertices and
 * zeroing the node positions and centre; then state 1 sets the object's heading
 * from the camera angle (battle_camera_copy_state_64) for the payload's direction (0..3: +0x8000,
 * +0x4000, +0, -0x4000). A model without a root node goes to state 3, which sets
 * task flag 0x40. As in retail, the node chain is read before the root is tested.
 */

void battle_stage_heading_task(BattleStageHeadingTaskTask *task)
{
    BattleStageHeadingTaskPayload *payload = task->inner_24->payload_4C;
    BattleStageHeadingTaskAnchor *anchor = HOST(payload->anchor_00);
    BattleStageHeadingTaskNode *node = HOST(anchor->node_00);
    BattleStageHeadingTaskNode *second = HOST(node->next_2C);
    BattleStageHeadingTaskNode *third = HOST(second->next_2C);
    BattleStageHeadingTaskHolder *holder = HOST(third->holder_04);
    BattleStageHeadingTaskRecord *records = HOST(holder->records_00);
    BattleStageHeadingTaskPose pose;
    f32 sum[3];
    s32 i;

    if (node == 0) {
        task->state_19 = 3;
    }

    switch (task->state_19) {
    case 0:
        for (i = 0; i < 3; i++) {
            sum[i] = anchor->offset_1C[i] + node->position_08[i] +
                     second->position_08[i] +
                     third->position_08[i];
            if (i == 0) {
                records[0].x_08 -= holder->x_08;
                records[1].x_08 -= holder->x_08;
                records[2].x_08 -= holder->x_08;
                records[3].x_08 -= holder->x_08;
                sum[i] += holder->x_08;
                holder->x_08 = 0.0f;
            } else if (i == 2) {
                records[0].z_10 -= holder->z_10;
                records[1].z_10 -= holder->z_10;
                records[2].z_10 -= holder->z_10;
                records[3].z_10 -= holder->z_10;
                sum[i] += holder->z_10;
                holder->z_10 = 0.0f;
            }
            node->position_08[i] = 0.0f;
            second->position_08[i] = 0.0f;
            third->position_08[i] = 0.0f;
            anchor->offset_1C[i] = sum[i];
        }
        task->state_19 = 1;
    case 1:
        battle_camera_copy_state_64(&pose);
        switch (payload->direction_04) {
        case 0:
            anchor->heading_2C = pose.angle_04 + 0x8000;
            break;
        case 1:
            anchor->heading_2C = pose.angle_04 + 0x4000;
            break;
        case 2:
            anchor->heading_2C = pose.angle_04;
            break;
        case 3:
            anchor->heading_2C = pose.angle_04 - 0x4000;
            break;
        }
        break;
    case 3:
        task->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x8000DB88: step an effect quad through a texture atlas's cells --- */

/*
 * Departure from the decomp: the
 * object is the host battle object (battle_object.h): its model word (+0x00) is a
 * guest address in the retail model reference and its 0x10-byte cell record is the
 * host pointer at +0x50. The model data keeps retail layout (model_data.h), so the
 * Ninja object's model word (+0x04) and the model's mesh word (+0x04) are guest
 * addresses; the flush length is a byte difference instead of a difference of
 * truncated pointers. The mesh is a polygon list whose strip vertices' two texture
 * units stay big-endian (GX reads them as an array, model_data.h), so each is loaded
 * and stored big-endian around the same s16 comparisons; the vertex index is host
 * order and not touched. Stored in host order they reached GX byte-swapped, a cell
 * of 0x3F read as 0x3F00: the Daccat's Island battle fire drew stretched, flickering
 * rectangles of the whole atlas.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * A missing model sends the task to state 3, which sets task flag 0x40. State 0
 * holds the last cell for the delay, then steps the frame (wrapping at the count),
 * computes the new cell's texture rectangle in a 256-unit texture of `extent`
 * cells, moves each of the mesh's four corner coordinates to the new cell's edge on
 * the side it held in the old one, and flushes the mesh (fn_80232E94, fn_8024DA8C).
 */

/* A texture unit of the polygon list is big-endian (GX reads it as an array). */
static inline s16 LoadUnit(const s16 *unit) {
    const unsigned char *bytes = (const unsigned char *)unit;
    return (s16)(bytes[0] << 8 | bytes[1]);
}

static inline void StoreUnit(s16 *unit, s32 value) {
    unsigned char *bytes = (unsigned char *)unit;
    bytes[0] = (unsigned char)(value >> 8);
    bytes[1] = (unsigned char)value;
}

/*
 * Game: animates a battle effect's textured quad through the cells of a texture atlas,
 * like the torch flames and their glow on the walls of the Daccat's Island battle.
 * In: the task's state (+0x19) and battle object (+0x28 on the host); the object's
 *     cell record {cell width, height, atlas extent in cells, cell count, delay at the
 *     last cell, tick, frame}; its model's first strip of four vertices (mesh +0x18).
 * Out: none.
 * Side effects: steps the record's frame and tick; rewrites the four vertices' texture
 *     units (big-endian) to the new cell; flushes the mesh from the data cache; sets
 *     task flag 0x40 when the object has no model.
 * Confirmed: a page-protection write watch on the flame strip's texture array in a
 *     replay of session 30 caught only this function writing it; the units it stored
 *     host-order read back as 0x3F00 for 0x3F. Fixed in the fire pull request;
 *     lessons-learned "Battle torch fire".
 */
void battle_effect_quad_step_atlas(BattleEffectQuadStepAtlasTask *task)
{
    BattleEffectQuadStepAtlasInner *inner = task->inner_24;
    BattleEffectQuadStepAtlasPayload *payload = inner->payload_4C;
    BattleEffectQuadStepAtlasOwner *owner = HOST(inner->owner_00);
    BattleEffectQuadStepAtlasMesh *mesh;
    s16 previous;
    s16 frame;
    s32 per_row;
    s32 per_column;
    s16 cell_width;
    s16 cell_height;
    s16 left;
    s16 right;
    s16 top;
    s16 bottom;
    s16 old_u;
    s16 old_v;
    s32 i;

    if (owner == 0) {
        task->state_19 = 3;
    }

    switch (task->state_19) {
    case 0:
        if (payload->frame_0C == payload->count_06 - 1) {
            if (payload->tick_0A >= payload->delay_08) {
                payload->tick_0A = 0;
            } else {
                payload->tick_0A++;
                return;
            }
        }
        previous = payload->frame_0C;
        payload->tick_0A = 0;
        payload->frame_0C++;
        if (payload->frame_0C >= payload->count_06) {
            payload->frame_0C = 0;
        }
        frame = payload->frame_0C;

        mesh = HOST(((BattleEffectQuadStepAtlasObject *)HOST(owner->object_04))->mesh_04);
        cell_width = payload->width_00 * (256 / payload->extent_04);
        per_row = payload->extent_04 / payload->width_00;
        left = cell_width * (frame % per_row);
        right = left + (cell_width - 1);
        cell_height = payload->height_02 * (256 / payload->extent_04);
        per_column = payload->extent_04 / payload->height_02;
        top = cell_height * (frame / per_column);
        bottom = top + (cell_height - 1);
        old_u = payload->width_00 / 2 + cell_width * (previous % per_row);
        old_v = payload->height_02 / 2 + cell_height * (previous / per_column);

        /* Move each corner to the new cell's edge on the side it held in the old cell. */
        for (i = 0; i < 4; i++) {
            if (LoadUnit(&mesh->vertices_18[i].u_02) <= old_u) {
                StoreUnit(&mesh->vertices_18[i].u_02, left);
            } else {
                StoreUnit(&mesh->vertices_18[i].u_02, right);
            }
            if (LoadUnit(&mesh->vertices_18[i].v_04) <= old_v) {
                StoreUnit(&mesh->vertices_18[i].v_04, top);
            } else {
                StoreUnit(&mesh->vertices_18[i].v_04, bottom);
            }
        }

        fn_80232E94(mesh, (u32)((u8 *)&mesh->vertices_18[3].v_04 - (u8 *)mesh));
        fn_8024DA8C();
        break;
    case 3:
        task->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x8000DDFC: stage object sine-bob task --- */

/*
 * Departure from the decomp: the
 * 0x10-byte payload (the object's +0x4C record, created by battle_stage_run_command_list command 7)
 * keeps retail layout, so its target word (+0x0C, a stage object from the entry's
 * object table) is a guest address; the payload is the object's host pointer at
 * +0x50 (battle_object.h). The target is read at its retail model-reference
 * offsets, its model word (+0x00) a guest address compared with 0.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * A target without a model sends the task to state 3, which sets task flag 0x40.
 * State 0 advances the angle by the step (wrapping at 360) and sets the target's
 * +0x20 (its position y) to scale * sin(angle) (angle_sine_16bit on the angle in units
 * of lbl_80348154).
 */

void battle_stage_sine_bob_task(BattleStageSineBobTaskTaskObject *task)
{
    AnglePayload *payload = task->inner->payload;
    OutputState *output = HOST(payload->output);
    f32 angle;
    f32 step;

    if (output->owner == 0) {
        task->state = 3;
    }

    switch (task->state) {
    case 0:
        angle = payload->angle;
        step = payload->step;
        payload->angle = angle + step;
        if (payload->angle >= 360.0f) {
            payload->angle -= 360.0f;
        }
        output->value_20 =
            payload->scale * angle_sine_16bit((s32)(182.04445f * payload->angle));
        break;
    case 3:
        task->flags |= 0x40;
        break;
    }
}

/* --- 0x8000DEC8: stage object step task --- */

/*
 * Departure from the decomp: the 0xC-byte
 * payload (the object's +0x4C record, created by battle_stage_run_command_list command 6) keeps
 * retail layout, so its target word (+0x08, a stage object from the entry's object
 * table) is a guest address; the payload is the object's host pointer at +0x50
 * (battle_object.h). The target is read at its retail model-reference offsets, its
 * model word (+0x00) a guest address compared with 0.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * A target without a model sends the task to state 3, which sets task flag 0x40. In
 * state 0 with mode 1, the target's +0x20 (its position y) moves by the step: up
 * while at or below lbl_80348140, else down.
 */

void battle_stage_step_task(BattleStageStepTaskTaskObject *task) {
    StepPayload *payload = task->inner->payload;
    OutputState *output = HOST(payload->output);

    if (output->owner == 0) {
        task->state = 3;
    }

    switch (task->state) {
    case 0:
        if (payload->mode != 1) {
            return;
        }
        if (output->value_20 <= 0.0f) {
            output->value_20 += payload->step;
        } else {
            output->value_20 -= payload->step;
        }
        return;
    case 3:
        task->flags |= 0x40;
        return;
    }
}

/* --- 0x8000DF50: stage object rotation task --- */

/*
 * Departure from the decomp: the
 * 0x20-byte payload (the object's +0x4C record, created by battle_stage_rotation_create) keeps
 * retail layout, so its target word (+0x1C, a stage object from the entry's object
 * table) is a guest address; the payload is the object's host pointer at +0x50
 * (battle_object.h). The target is read at its retail model-reference offsets, its
 * model word (+0x00) a guest address compared with 0.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * A target without a model sends the task to state 3, which sets task flag 0x40.
 * State 0 adds (or, with the reverse word set, subtracts) the per-axis steps to the
 * target's rotation (+0x28..+0x30).
 */

void battle_stage_rotation_task(BattleStageRotationTaskTaskObject *task) {
    PositionState *position;
    PositionPayload *payload;

    payload = task->inner->payload;
    position = HOST(payload->position);

    if (position->owner == 0) {
        task->state = 3;
    }

    switch (task->state) {
    case 0:
        if (payload->reverse == 0) {
            position->x_28 += payload->x_step;
        } else {
            position->x_28 -= payload->x_step;
        }
        if (payload->reverse == 0) {
            position->y_2C += payload->y_step;
        } else {
            position->y_2C -= payload->y_step;
        }
        if (payload->reverse == 0) {
            position->z_30 += payload->z_step;
        } else {
            position->z_30 -= payload->z_step;
        }
        return;
    case 3:
        task->flags |= 0x40;
        return;
    }
}

/* --- 0x8000E02C: stage object delayed motion task --- */

/*
 * Departure from the decomp: the
 * object is the host battle object (battle_object.h): its model word (+0x00) is a
 * guest address in the retail model reference, passed to chunk_edit_first_drawable_forward as a host
 * pointer, and its payload is the host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * An object without a model sends the task to state 3, which sets task flag 0x40.
 * State 0 counts up to the payload's limit, then state 1 runs chunk_edit_first_drawable_forward on the
 * model with the payload's data (+0x04) every frame.
 */

void battle_stage_delayed_motion_task(BattleStageDelayedMotionTaskTaskObject *task) {
    BattleStageDelayedMotionTaskTaskInner *inner = task->inner;
    DelayPayload *payload = inner->payload;

    if (inner->owner == 0) {
        task->state = 3;
    }
    switch (task->state) {
    case 0:
        if (payload->counter >= payload->limit) {
            task->state = 1;
        } else {
            payload->counter++;
        }
        break;
    case 1:
        chunk_edit_first_drawable_forward(HOST(inner->owner), payload->dispatch_data, 0);
        break;
    case 3:
        task->flags |= 0x40;
        break;
    }
}

/* --- 0x8000E0D8: stage object vector-stream motion task --- */

/*
 * Departure from the decomp: the object is the host battle object (battle_object.h): its model word (+0x00) is
 * a guest address in the retail model reference, passed on as a host pointer, and
 * its 0x4C-byte work record (created by battle_stage_run_command_list command 2) is the host pointer
 * at +0x50. The work record keeps retail layout, so the path record inside it
 * (+0x0C, filled by chunk_edit_measure_vertex_distances and chunk_edit_copy_vertex_positions) holds its distance and point
 * arrays (work +0x20, +0x2C) as guest addresses, freed through HOST().
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * An object without a model goes to state 3. State 0 counts to the limit, then
 * saves the model's +0x04 word and goes to state 1, which builds the path's
 * distances and points from the model's first vector stream (chunk_edit_measure_vertex_distances,
 * chunk_edit_copy_vertex_positions) and goes to state 2. State 2 moves the model along the path at the
 * counter (battle_stage_wave_vertices), advancing it by lbl_8034813C, and ends (state 3) when the
 * awaited id (>= 0) is no longer active (battle_character_exists). State 3 frees the two arrays
 * and sets task flag 0x40.
 */

void battle_stage_vector_stream_task(BattleStageVectorStreamTaskState *state) {
    BattleStageVectorStreamTaskInner *inner = state->inner;
    void *target = HOST(inner->target);
    BattleStageVectorStreamTaskWork *work = inner->work;

    if (target == 0) {
        state->mode = 3;
    }

    switch (state->mode) {
    case 0:
        if (work->counter >= work->limit) {
            state->mode = 1;
            work->field_08 = *(u32 *)((char *)target + 4);
        } else {
            work->counter++;
        }
        break;
    case 1:
        chunk_edit_measure_vertex_distances(target, work->payload);
        chunk_edit_copy_vertex_positions(target, work->payload);
        state->mode = 2;
        break;
    case 2:
        if (work->wait_id >= 0 && battle_character_exists(work->wait_id) == 0) {
            state->mode = 3;
        }
        battle_stage_wave_vertices(target, work->payload, (float)work->counter);
        work->counter = (u16)(int)((float)work->counter + 1.0f);
        break;
    case 3:
        if (work->resource_20 != 0) {
            arena_free_list0_clone(HOST(work->resource_20));
        }
        if (work->resource_2C != 0) {
            arena_free_list0_clone(HOST(work->resource_2C));
        }
        state->flags |= 0x40;
        break;
    }
}

/*
 * skies: a port addition: what the four drawers below add to a piece's draw flags when the stage is a
 * mod's. Its pieces carry their light as colours at their corners (tools/models/stage.py), and the
 * game's fade passes such corners by, so a wall in the camera's way and a stage that a move fades out
 * would stay whole and then vanish at once. The disc's stages are drawn as the disc draws them.
 */
static u32 mod_stage_flags(void)
{
    return battle_stage_state.stage_number >= SKIES_FIRST_MOD_STAGE ? SKIES_DRAW_FADE_CORNERS : 0;
}

/* --- 0x8000E258: per-frame draw of a faded stage object --- */

#define BATTLE_STAGE_DRAW_FADED_OBJECT(inner) ((BattleStageDrawFadedSubObject *)HOST((inner)->object))

#define BATTLE_STAGE_DRAW_FADED_CHILD(inner) ((BattleStageDrawFadedSubObject *)HOST(BATTLE_STAGE_DRAW_FADED_OBJECT(inner)->field_2C))

/*
 * Departure from the decomp: the object is the host battle object shape (battle_object.h): its model and
 * resource words (+0x00, +0x08) are guest addresses in the retail model reference,
 * and its 0x54-byte stage extra is the host pointer at +0x50. The extra keeps
 * retail layout (battle_stage_object_create allocates 0x54 bytes), so its alpha tree word (+0x4C)
 * is a guest address and its flags stay at +0x50. The model keeps retail layout
 * (model_data.h), so the Ninja object's child word (+0x2C) is a guest address.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * States 0 and 1 reset the fade and advance. Later frames set up the draw context,
 * mirror the stage flag 0x08000000 and its colour values into the extra, and unless
 * flag 0x04000000 is set, place the probe at the model's first child plus the
 * object's and model's positions and the node found by battle_object_operation_return_one, and take the
 * collision fade (battle_stage_edge_approach_factor; stages 32 and 63 stop there). For faded models (flag
 * 0x40000000) the alpha tree is applied (battle_model_tree_fade_vertex_alpha) while the fade is between 0
 * and -1 and once more when it returns to 0. When visible and the context accepts
 * it, the object is drawn (battle_stage_object_draw) with the stage's render mode, after loading
 * its textures (render_texture_select_list).
 */

void battle_stage_draw_faded(BattleStageDrawFadedState *state)
{
    BattleStageDrawFadedInner *inner;
    BattleStageDrawFadedWork *work;
    int visible;
    int collision;
    BattleStageDrawFadedContext context;
    Vec3f position;
    Vec3f world;
    BattleStageDrawFadedSubObject *target;
    f32 amount;

    collision = 0;
    inner = state->inner;
    work = inner->work;
    switch (state->state) {
    case 0:
        state->state = 1;
        work->value_0C = 0.0f;
        break;
    case 1:
        state->state = 2;
        break;
    default:
        draw_context_init_default(&context);
        inner->kind_44 = 2;
        context.flags_00 |= 0x800 | mod_stage_flags();
        context.flags_08 |= 0x100;
        if (0.0f != work->value_10)
            context.flags_08 |= 0x800;
        visible = battle_model_fade_channel_step(state, 1);
        if (!(battle_stage_state.flags & 0x01000000)) {
            if (battle_stage_state.flags & 0x08000000) {
                work->field_40 = 1;
                work->field_44 = battle_stage_state.tint_color;
                work->value_48 = battle_stage_state.tint_level;
            } else {
                work->field_40 = 0;
                work->value_48 = 0.0f;
            }
        }
        if (!(battle_stage_state.flags & 0x04000000)) {
            u8 mode;
            /* Retail keeps world at sp+0x10..0x18 (stfs after the sums) yet schedules the
             * target loads freely around those stores: world is read through a local
             * view whose address never escapes (as point_rotate_about_xz; standing allowance). */
            Vec3f *view = &world;
            battle_object_operation_return_one(HOST(inner->object), &target);
            mode = 4;
            world.x = BATTLE_STAGE_DRAW_FADED_CHILD(inner)->x + (inner->x + BATTLE_STAGE_DRAW_FADED_OBJECT(inner)->x);
            world.y = BATTLE_STAGE_DRAW_FADED_CHILD(inner)->y + (inner->y + BATTLE_STAGE_DRAW_FADED_OBJECT(inner)->y);
            world.z = BATTLE_STAGE_DRAW_FADED_CHILD(inner)->z + (inner->z + BATTLE_STAGE_DRAW_FADED_OBJECT(inner)->z);
            position.x = target->x + view->x;
            position.y = target->y + view->y;
            position.z = target->z + view->z;
            if (inner->kind_18 != 14) mode = (u8)(inner->kind_18 - 9);
            if (battle_stage_edge_approach_factor(&position, &amount, mode)) {
                if (battle_stage_state.stage_number == 32) return;
                if (battle_stage_state.stage_number == 63) return;
                collision = 1;
                if (!(battle_stage_state.flags & 0x01000000)) {
                    if (battle_stage_state.flags & 0x40000000) {
                        if (amount < work->value_10) {
                            work->value_10 = amount;
                            battle_stage_state.flags &= ~0x40000000U;
                        }
                    } else work->value_10 = amount;
                }
                work->value_10 = amount;
                if (work->value_10 <= -1.0f) {
                    work->value_10 = -1.0f;
                    visible = 0;
                }
            } else work->value_10 = 0.0f;
        }
        if (!(battle_stage_state.flags & 0x01000000) && (work->flags_50 & 0x40000000)) {
            if (0.0f == work->value_10) {
                if (work->flags_50 & 0x20000000) {
                    battle_model_tree_fade_vertex_alpha(HOST(work->field_4C), HOST(inner->object), work->value_10);
                    work->flags_50 &= ~0x20000000U;
                }
            } else if (work->value_10 < 0.0f && work->value_10 > -1.0f) {
                battle_model_tree_fade_vertex_alpha(HOST(work->field_4C), HOST(inner->object), work->value_10);
                work->flags_50 |= 0x20000000;
            }
        }
        context.value_0C = work->value_10;
        context.value_10 = work->value_14;
        context.value_14 = work->value_18;
        context.value_18 = work->value_1C;
        if (context.value_0C <= -1.0f) visible = 0;
        if (work->field_40 && visible == 1) battle_object_submit_glow(&work->value_10);
        if (visible == 1 && draw_context_push(&context)) {
            int mode = battle_render_get_secondary_mode();
            if (!collision) {
                u16 value = battle_stage_state.stage_number;
                if (value == 15 || value == 16 || value == 26 || value == 31)
                    battle_render_set_secondary_mode(0x08004000);
                else if (value == 3) battle_render_set_secondary_mode(0x08200000);
                else if (value == 30) battle_render_set_secondary_mode(0x10008000);
                else battle_render_set_secondary_mode(0x08000000);
            } else {
                u16 value = battle_stage_state.stage_number;
                if (value == 53) battle_render_set_secondary_mode(0x08000000);
                else if (value == 137) battle_render_set_secondary_mode(0x08000000);
                else battle_render_set_secondary_mode(0x80004000);
            }
            render_texture_select_list(HOST(inner->field_08));
            battle_stage_object_draw(inner);
            battle_character_pop_draw_context();
            battle_render_set_secondary_mode(mode);
        }
        break;
    }
    fog_turn_off();
}

/* --- 0x8000E664: per-frame draw of an animated stage object --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the object is the host battle object shape (battle_object.h): its model,
 * resource, auxiliary and node words (+0x00, +0x08, +0x0C, +0x10) are guest
 * addresses in the retail model reference, and its 0x54-byte stage extra is the
 * host pointer at +0x50. The extra keeps retail layout (battle_stage_object_create allocates 0x54
 * bytes): +0x44 is the 4-byte word copied from battle_stage_state +0x18 (declared 32 bits
 * instead of a host pointer that would move +0x48..+0x50) and the alpha tree word
 * (+0x4C) is a guest address.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * States 0 and 1 reset the fade and advance. Later frames set up the draw context
 * with the extra's colour, mirror the stage flag 0x08000000 and its colour values
 * into the extra and, for faded models (flag 0x40000000), apply the alpha tree
 * (battle_model_tree_fade_vertex_alpha) while the fade is between 0 and -1 and once more when it returns to
 * 0. When visible and the context accepts it, the object is drawn: kind 6 as a
 * model (battle_stage_object_draw), kinds 8 and 0x10 as an animated model (battle_stage_object_draw_animated) whose
 * frame advances by lbl_8034813C, kind 8 wrapping at the auxiliary record's frame
 * count and kind 0x10 holding at its end (stage 6 draws kind 8 with render mode
 * 0x5000).
 */

void battle_stage_draw_animated(E664Task *task) {
    E664Inner *inner;
    E664Payload *payload;
    E664Record record;
    f32 zero;
    int active;

    inner = task->inner;
    payload = inner->payload;

    switch (task->state) {
    case 0:
        task->state = 1;
        *(f32 *)((char *)payload + 0x0C) = 0.0f;
        goto done;
    case 1:
        task->state = 2;
        goto done;
    default:
        break;
    }

    draw_context_init_default(&record);
    inner->mode_44 = 2;
    zero = 0.0f;
    record.words[0] |= 0x800 | mod_stage_flags();
    record.words[2] |= 0x300;
    if (zero != payload->x_10) {
        record.words[2] |= 0x800;
    }

    active = ((int (*)(void *, int))battle_model_fade_channel_step)(task, 0);
    record.values[0] = payload->x_10;
    record.values[1] = payload->y_14;
    record.values[2] = payload->z_18;
    record.values[3] = payload->w_1C;
    if ((battle_stage_state.flags & 0x01000000) == 0) {
        if (battle_stage_state.flags & 0x08000000) {
            payload->mode_40 = 1;
            payload->callback_44 = *(u32 *)((char *)&battle_stage_state + 0x18);
            payload->callback_value_48 = *(f32 *)((char *)&battle_stage_state + 0x1C);
        } else {
            payload->mode_40 = 0;
            payload->callback_value_48 = 0.0f;
        }
        if (payload->flags_50 & 0x40000000) {
        if (0.0f == payload->x_10) {
            if (payload->flags_50 & 0x20000000) {
                battle_model_tree_fade_vertex_alpha(HOST(payload->callback_4C), HOST(inner->object), payload->x_10);
                payload->flags_50 &= 0xDFFFFFFF;
            }
        } else if (payload->x_10 < 0.0f && payload->x_10 > -1.0f) {
            battle_model_tree_fade_vertex_alpha(HOST(payload->callback_4C), HOST(inner->object), payload->x_10);
            payload->flags_50 |= 0x20000000;
        }
        }
    }

    if (payload->x_10 <= -1.0f) {
        active = 0;
    }
    if (payload->mode_40 != 0 && active == 1) {
        battle_object_submit_glow(&payload->x_10);
    }
    if (active == 1 && draw_context_push(&record)) {
        active = battle_render_get_secondary_mode();
        battle_render_mode_from_scene();
        render_texture_select_list(HOST(inner->flags_08));
        if (inner->kind_18 == 6) {
            battle_stage_object_draw(&inner->object);
        } else if (inner->kind_18 == 8) {
            if (battle_stage_state.stage_number == 6) {
                battle_render_set_secondary_mode(0x5000);
            }
            battle_stage_object_draw_animated(inner, payload->value_00);
            payload->value_00 += 1.0f;
            if (payload->value_00 >= (f32)((E664Auxiliary *)HOST(inner->auxiliary))->limit) {
                payload->value_00 -= (f32)((E664Auxiliary *)HOST(inner->auxiliary))->limit;
            }
        } else if (inner->kind_18 == 0x10) {
            battle_stage_object_draw_animated(inner, payload->value_00);
            if (payload->value_00 < (f32)((E664Auxiliary *)HOST(inner->auxiliary))->limit - 1.0f) {
                payload->value_00 += 1.0f;
            }
        }
        battle_render_set_secondary_mode(active);
        draw_context_pop(&record);
    }

done:
    fog_turn_off();
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8000E968: per-frame draw of a collision-faded stage object --- */

#define BATTLE_STAGE_DRAW_COLLISION_FADED_OBJECT(inner) ((E968Object *)HOST((inner)->object))

#define BATTLE_STAGE_DRAW_COLLISION_FADED_CHILD(inner) ((E968Position *)HOST(BATTLE_STAGE_DRAW_COLLISION_FADED_OBJECT(inner)->parent_2C))

/*
 * Departure from the decomp: the object is the host battle object shape (battle_object.h): its
 * model, resource and auxiliary words (+0x00, +0x08, +0x0C) are guest addresses in
 * the retail model reference, and its 0x54-byte stage extra is the host pointer at
 * +0x50. The extra keeps retail layout, so +0x44, the 4-byte word copied from
 * battle_stage_state +0x18, is declared 32 bits, as is that word in the stage state (a
 * host pointer there would move +0x1C). The model keeps retail layout
 * (model_data.h), so the Ninja object's child word (+0x2C) is a guest address.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * States 0 and 1 reset the fade and advance. Later frames set up the draw context
 * (blended when the object's mode is 2, cleared for the draw and restored after
 * it), mirror the stage flag 0x08000000 and its colour values into the extra and,
 * unless flag 0x04000000 is set, take the collision fade at the model's first child
 * plus the object's and model's positions and the node found by battle_object_operation_return_one
 * (battle_stage_edge_approach_factor). When visible and the context accepts it, the textures are loaded
 * (render_texture_select_list) and the object is drawn with the stage's render mode: as a model
 * (battle_stage_object_draw) without an auxiliary record, else, unless a hit in stages 0x49,
 * 0x80, 0x82, 0x92..0x95 holds it, as an animated model (battle_stage_object_draw_animated) whose frame
 * advances by lbl_8034813C and wraps at the record's frame count.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Matching-only stack grouping: retail stores the selected pointer at sp+0x0C
 * and the intermediate world vector at sp+0x10..0x18. The lookup callee
 * receives only &position and never writes world. These vector stores are
 * retained layout evidence, not an expanded callee output contract. */

static inline u8 hit_mode(int kind_wide)
{
    s16 kind = (s16)kind_wide; /* skies: narrowed on entry, as on PowerPC */
    if (kind == 0xD) {
        return 4;
    }
    if (kind <= 5) {
        return (u8)(kind - 2);
    }
    return (u8)(kind - 0x11);
}

void battle_stage_draw_collision_faded(E968Task *task)
{
    E968Inner *inner;
    E968Payload *payload;
    E664Record record;
    Vec3f target;
    Vec3f world;
    E968Position *node;
    Vec3f *view;
    f32 out;
    int active;
    int mask;
    u8 was_open;
    int hit;
    u16 id;

    was_open = 0;
    hit = 0;
    inner = task->inner;
    payload = inner->payload;

    switch (task->state) {
    case 0:
        task->state = 1;
        payload->value_0C = 0.0f;
        return;
    case 1:
        task->state = 2;
        return;
    default:
        break;
    }

    draw_context_init_default(&record);
    record.words[0] |= 0x800 | mod_stage_flags();
    if (inner->mode_44 == 2) {
        was_open = 1;
        record.words[2] |= 0x200;
        if (0.0f != payload->x_10) {
            record.words[2] |= 0x800;
        }
        inner->mode_44 = 0;
    } else {
        record.words[1] &= 0xFFFFF8FF;
        if (0.0f != payload->x_10) {
            record.words[2] |= 0x800;
        }
    }

    active = battle_model_fade_channel_step(task, 1);
    if ((battle_stage_state.flags & 0x01000000) == 0) {
        if (battle_stage_state.flags & 0x08000000) {
            payload->mode_40 = 1;
            payload->callback_44 = battle_stage_state.tint_color;
            payload->callback_value_48 = battle_stage_state.tint_level;
        } else {
            payload->mode_40 = 0;
            payload->callback_value_48 = 0.0f;
        }
    }

    if ((battle_stage_state.flags & 0x04000000) == 0) {
        /* Retail stores world to the stack but schedules the node loads across those
         * stores: world is read through a non-escaping view (standing allowance). */
        view = &world;
        battle_object_operation_return_one(BATTLE_STAGE_DRAW_COLLISION_FADED_OBJECT(inner), &node);
        world.x = BATTLE_STAGE_DRAW_COLLISION_FADED_CHILD(inner)->x_08 + (inner->x_1C + BATTLE_STAGE_DRAW_COLLISION_FADED_OBJECT(inner)->x_08);
        world.y = BATTLE_STAGE_DRAW_COLLISION_FADED_CHILD(inner)->y_0C + (inner->y_20 + BATTLE_STAGE_DRAW_COLLISION_FADED_OBJECT(inner)->y_0C);
        world.z = BATTLE_STAGE_DRAW_COLLISION_FADED_CHILD(inner)->z_10 + (inner->z_24 + BATTLE_STAGE_DRAW_COLLISION_FADED_OBJECT(inner)->z_10);
        target.x = node->x_08 + view->x;
        target.y = node->y_0C + view->y;
        target.z = node->z_10 + view->z;
        if (battle_stage_edge_approach_factor(&target, &out, hit_mode(inner->kind_18)) != 0) {
            hit = 1;
            if ((battle_stage_state.flags & 0x01000000) == 0) {
                if (battle_stage_state.flags & 0x40000000) {
                    if (out < payload->x_10) {
                        payload->x_10 = out;
                        battle_stage_state.flags &= 0xBFFFFFFF;
                    }
                } else {
                    payload->x_10 = out;
                }
            }
            payload->x_10 = out;
            if (payload->x_10 <= -1.0f) {
                payload->x_10 = -1.0f;
                active = 0;
            }
        } else {
            payload->x_10 = 0.0f;
        }
    }

    record.values[0] = payload->x_10;
    record.values[1] = payload->y_14;
    record.values[2] = payload->z_18;
    record.values[3] = payload->w_1C;
    if (payload->x_10 <= -1.0f) {
        active = 0;
    }
    if (payload->mode_40 != 0 && active == 1) {
        battle_object_submit_glow(&payload->x_10);
    }
    if (active == 1 && draw_context_push(&record)) {
        render_texture_select_list(HOST(inner->resource_08));
        mask = battle_render_get_secondary_mode();
        if (hit == 0) {
            id = battle_stage_state.stage_number;
            if (id == 0xF || id == 0x10 || id == 0x1A || id == 0x1F) {
                battle_render_set_secondary_mode(0x08004000);
            } else if (id == 3) {
                battle_render_set_secondary_mode(0x08200000);
            } else if (id == 0x1E) {
                battle_render_set_secondary_mode(0x10008000);
            } else {
                battle_render_set_secondary_mode(0x08000000);
            }
        } else {
            battle_render_set_secondary_mode(0x80004000);
        }
        if (inner->auxiliary == 0) {
            battle_stage_object_draw(inner);
        } else {
            battle_render_set_secondary_mode(0x08000000);
            id = *(u16 *)&battle_stage_state;
            if ((id != 0x82 && id != 0x80 && (u16)(id - 0x92) > 2 && id != 0x49 && id != 0x95) || hit == 0) {
                battle_stage_object_draw_animated(inner, payload->value_00);
                payload->value_00 += 1.0f;
                if (payload->value_00 >= (f32)((E664Auxiliary *)HOST(inner->auxiliary))->limit) {
                    payload->value_00 -= (f32)((E664Auxiliary *)HOST(inner->auxiliary))->limit;
                }
            }
        }
        battle_render_set_secondary_mode(mask);
        draw_context_pop(&record);
    }
    fog_turn_off();
    if (was_open == 1) {
        inner->mode_44 = 2;
    }
}

/* --- 0x8000EDE4: per-frame draw of a stage object with a fixed render mode --- */

/*
 * Departure from the decomp: the object is the host battle object shape (battle_object.h):
 * its model, resource, auxiliary and node words (+0x00, +0x08, +0x0C, +0x10) are
 * guest addresses in the retail model reference, and its 0x54-byte stage extra is
 * the host pointer at +0x50. The extra keeps retail layout (battle_stage_object_create allocates
 * 0x54 bytes): +0x44 is the 4-byte word copied from battle_stage_state +0x18 (declared 32
 * bits instead of a host pointer that would move +0x48..+0x50) and the alpha tree
 * word (+0x4C) is a guest address.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * States 0 and 1 reset the fade and advance. Later frames set up the draw context
 * (blended when the object's mode is 2, which is cleared for the draw and restored
 * after it) with the extra's colour and mirror the stage flag 0x08000000 and its
 * colour values into the extra. When visible and the context accepts it, the object
 * is drawn: kind 1 as a model (battle_stage_object_draw), kinds 7 and 0xF as an animated model
 * (battle_stage_object_draw_animated) whose frame advances by 1, kind 7 wrapping at the auxiliary
 * record's frame count and kind 0xF holding at its end.
 */

void battle_stage_draw_fixed_mode(E664Task *task) {
    E664Inner *inner;
    E664Payload *payload;
    E664Record record;
    f32 zero;
    int active;
    int saved_mode;
    u8 restore_mode = 0;

    inner = task->inner;
    payload = inner->payload;

    switch (task->state) {
    case 0:
        task->state = 1;
        *(f32 *)((char *)payload + 0x0C) = 0.0f;
        return;
    case 1:
        task->state = 2;
        return;
    default:
        break;
    }

    draw_context_init_default(&record);
    record.words[0] |= 0x800 | mod_stage_flags();
    if (inner->mode_44 == 2) {
        restore_mode = 1;
        record.words[2] |= 0x200;
        if (0.0f != payload->x_10) record.words[2] |= 0x800;
        inner->mode_44 = 0;
    } else {
        record.words[1] &= 0xFFFFF8FF;
        if (0.0f != payload->x_10) record.words[2] |= 0x800;
    }

    active = ((int (*)(void *, int))battle_model_fade_channel_step)(task, 0);
    if ((battle_stage_state.flags & 0x01000000) == 0) {
        if (battle_stage_state.flags & 0x08000000) {
            payload->mode_40 = 1;
            payload->callback_44 = *(u32 *)((char *)&battle_stage_state + 0x18);
            payload->callback_value_48 = *(f32 *)((char *)&battle_stage_state + 0x1C);
        } else {
            payload->mode_40 = 0;
            payload->callback_value_48 = 0.0f;
        }
    }

    record.values[0] = payload->x_10;
    record.values[1] = payload->y_14;
    record.values[2] = payload->z_18;
    record.values[3] = payload->w_1C;
    if (payload->x_10 <= -1.0f) {
        active = 0;
    }
    if (payload->mode_40 != 0 && active == 1) {
        battle_object_submit_glow(&payload->x_10);
    }
    saved_mode = battle_render_get_secondary_mode();
    battle_render_mode_from_scene();
    if (active == 1 && draw_context_push(&record)) {
        render_texture_select_list(HOST(inner->flags_08));
        if (inner->kind_18 == 1) {
            battle_stage_object_draw(inner);
        } else if (inner->kind_18 == 7) {
            battle_stage_object_draw_animated(inner, payload->value_00);
            payload->value_00 += 1.0f;
            if (payload->value_00 >= (f32)((E664Auxiliary *)HOST(inner->auxiliary))->limit) {
                payload->value_00 -= (f32)((E664Auxiliary *)HOST(inner->auxiliary))->limit;
            }
        } else if (inner->kind_18 == 0xF) {
            battle_stage_object_draw_animated(inner, payload->value_00);
            if (payload->value_00 < (f32)((E664Auxiliary *)HOST(inner->auxiliary))->limit - 1.0f) {
                payload->value_00 += 1.0f;
            }
        }
        draw_context_pop(&record);
    }

    battle_render_set_secondary_mode(saved_mode);
    fog_turn_off();
    if (restore_mode == 1) inner->mode_44 = 2;
}

/* --- 0x8000F0A4: look up the stage task callback of a kind --- */

/*
 * battle_stage_task_kind_callback: look up the stage task callback of a kind.
 *
 * Game: returns battle_stage_kind_callbacks[kind].
 * In: the kind.
 * Out: the callback.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void* battle_stage_task_kind_callback(int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    return battle_stage_kind_callbacks[index];
}

/* --- 0x8000F0BC: choose the secondary render mode from the scene mode --- */

/* Selects the global mode word for battle_render_set_secondary_mode from the u16 mode at
   battle_stage_state + 0x0. */
/*
 * battle_render_mode_from_scene: choose the secondary render mode from the scene mode.
 *
 * Game: maps the u16 at battle_stage_state to a mode word and stores it in battle_secondary_render_flags.
 * In: none.
 * Out: none.
 * Side effects: writes battle_secondary_render_flags.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void battle_render_mode_from_scene(void) {
    BattleStageState *state = &battle_stage_state;
    u16 value = state->stage_number;

    if (value == 0xf || value == 0x10 || value == 0x1f) {
        battle_render_set_secondary_mode(0x10004000);
    } else if (value == 0x6e || value == 0x71 || value == 0x74 || value == 0x78 || value == 0x80 || value == 0x82) {
        battle_render_set_secondary_mode(0x10104000);
    } else if (value == 0x1e) {
        battle_render_set_secondary_mode(0x10008000);
    } else {
        battle_render_set_secondary_mode(0x08000000);
    }
}

/* --- 0x8000F168: copy the texture resource word of the first "MA?1"/"MA?2" battle model --- */

/*
 * Departure from the decomp: the battle object is the host battle object
 * (battle_object.h): its resource and handle words (+0x08, +0x10) are guest
 * addresses in the retail model reference. The handle is a host registry node
 * (BattleResourceNode, battle_resource.h) whose name (retail +0x0C) is at host
 * +0x10. The texture lists (the object's and the caller's) keep retail layout, so
 * their entry words are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Scans the 14 battle tasks (battle_character_tasks) for the first whose model name passes
 * name_is_ma1_or_ma2 ("MA?1"/"MA?2", either case) and copies its texture list's first
 * entry's resource word (+0x08) into the caller's list's first entry; with no match
 * nothing is written.
 */

void battle_ma_model_copy_texture_word(BattleMaModelCopyTextureWordArg *copy) {
    BattleMaModelCopyTextureWordLoopState state;
    int found;

    for (state.index = 0; state.index < 14; state.index++) {
        state.current_entry = (BattleMaModelCopyTextureWordEntry *)battle_character_tasks[state.index];

        if (state.current_entry != 0 &&
            name_is_ma1_or_ma2(((BattleResourceNode *)HOST(state.current_entry->middle->match_data))->name_10) != 0) {
            state.found_entry = state.current_entry;
            found = 1;
            goto done;
        }
    }
    found = 0;

done:
    if (found != 0) {
        ((BattleMaModelCopyTextureWordCopySourceInner *)HOST(copy->dest))->value =
            ((BattleMaModelCopyTextureWordCopySourceInner *)HOST(((BattleMaModelCopyTextureWordCopySource *)HOST(
                state.found_entry->middle->copy_source))->inner))->value;
    }
}

/* --- 0x8000F208: find the first "MA?1"/"MA?2" battle model --- */

/*
 * Departure from the decomp: the battle object is the host battle object (battle_object.h): its handle
 * word (+0x10) is a guest address in the retail model reference, a host registry
 * node (BattleResourceNode, battle_resource.h) whose name (retail +0x0C) is at host
 * +0x10.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Scans the 14 battle tasks (battle_character_tasks) for the first whose model name passes
 * name_is_ma1_or_ma2 ("MA?1"/"MA?2", either case), stores it in *out and returns 1;
 * returns 0 when none does.
 */

int battle_ma_model_find_first(Entry **out) {
    Entry *entry;
    u8 index;

    for (index = 0; index < 14; index++) {
        entry = ((Entry * *)&battle_character_tasks)[index];
        if (entry != 0 && name_is_ma1_or_ma2(((BattleResourceNode *)HOST(entry->middle->ref.resource_node))->name_10) != 0) {
            *out = entry;
            return 1;
        }
    }
    return 0;
}

/* --- 0x8000F2A0: apply a colour to the masked objects of a Ninja object tree --- */

/*
 * Departure from the decomp: the objects keep their retail layout (model_data.h), so the child
 * and sibling links (+0x2C, +0x30) are guest addresses, followed with HOST(); host
 * pointers put them at +0x30 and +0x38. The colour is a packed 32-bit word that
 * battle_model_apply_palette_colour carries in the pointer-typed `value`; its low 32 bits are passed on.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * For an object whose polygon list has a chunk of the mask's kind (chunk_edit_find_next_chunk), writes
 * the colour into the mode-0 and mode-1 material words of its material chunks
 * (chunk_edit_write_material_words, writing where the word differs from `mode` unless `flags` is set), then
 * recurses into the child and the sibling.
 */

void battle_ninja_tree_apply_colour(BattleNinjaTreeApplyColourNode *root, int mask, void *value,
                 int mode, int flags)
{
    void *current;
    void *next;

    current = 0;
    if (chunk_edit_find_next_chunk(mask, root, &current, &next, 1, 0, 0) != 0) {
        chunk_edit_write_material_words(root, (int)(__UINTPTR_TYPE__)value, mode, flags, 0, 0);
        chunk_edit_write_material_words(root, (int)(__UINTPTR_TYPE__)value, mode, flags, 1, 0);
    }

    if (root->child_2C != 0) {
        battle_ninja_tree_apply_colour(HOST(root->child_2C), mask, value, mode, flags);
    }
    if (root->child_30 != 0) {
        battle_ninja_tree_apply_colour(HOST(root->child_30), mask, value, mode, flags);
    }
}

/* --- 0x8000F6F8: forward to the recursive hierarchy value operation --- */

/*
 * ninja_tree_apply_value_forward: forward to the recursive hierarchy value operation.
 *
 * Game: calls battle_ninja_tree_apply_colour(root, mask, value, mode, flags).
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the tree.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ninja_tree_apply_value_forward(void *root, int mask, void *value, int mode, int flags) {
    battle_ninja_tree_apply_colour(root, mask, value, mode, flags);
}

/* --- 0x8000F718: pick a palette colour and pack it --- */

/*
 * battle_palette_colour: pick a palette colour and pack it.
 *
 * Game: selects one of two six-entry RGB tables, converts the entry to bytes, optionally writes
 *   them and returns the packed colour.
 * In: index, table, output.
 * Out: the colour.
 * Side effects: may write the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
u32 battle_palette_colour(int index_wide, int alternate_wide, ColorBytes *out) { s8 index = (s8)index_wide; s8 alternate = (s8)alternate_wide; /* skies: narrowed on entry, as on PowerPC */
    ColorTable primary = ninja_tree_primary_colors;
    ColorTable secondary = ninja_tree_secondary_colors;
    int red;
    int green;
    int blue;
    int alpha;

    if (index > 5) {
        index = 5;
    }

    if (alternate == 0) {
        red = primary.values[index].red * 255.0f;
        green = primary.values[index].green * 255.0f;
        blue = primary.values[index].blue * 255.0f;
        alpha = 0x7F;
    } else {
        red = secondary.values[index].red * 255.0f;
        green = secondary.values[index].green * 255.0f;
        blue = secondary.values[index].blue * 255.0f;
        alpha = 0x7F;
    }

    if (out != 0) {
        out->red = red;
        out->green = green;
        out->blue = blue;
    }

    return ((u32)(u8)blue << 24) | ((u8)green << 16) | ((u8)red << 8) | (u8)alpha;
}

/* --- 0x8000F86C: read the active object's status value, or a table fallback --- */

/*
 * battle_active_status_value: read the active object's status value, or a table fallback.
 *
 * Game: with an active root (battle_debug_root) returns the signed low byte of its +0x5C halfword;
 *   otherwise the indexed table entry.
 * In: as the decompiled source.
 * Out: the value.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 battle_active_status_value(int index_wide) { s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 value;

    if (battle_debug_root != 0) {
        value = ((BattleActiveStatusValueData *)TASK_SLOT0(battle_debug_root))->value_5C;
        return value;
    }
    return (u8)battle_members[index]->weapon_element; /* retail reads this byte unsigned here */
}

/* --- 0x8000F8A4: apply a palette colour to a model --- */

/* Applies primary palette colour `palette` (a signed index) to the nodes of
   model hierarchy `object_tree` that carry mask 0x40. */
/*
 * battle_model_apply_palette_colour: apply a palette colour to a model.
 *
 * Game: takes the packed colour of the primary palette entry and applies it to the nodes carrying
 *   mask 0x40.
 * In: model, colour (8-bit).
 * Out: none.
 * Side effects: writes the model.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void battle_model_apply_palette_colour(void *object_tree, void *palette) {
    void *value = ((void * (*)(void *, int, int))battle_palette_colour)(palette, 0, 0);
    ninja_tree_apply_value_forward(object_tree, 0x40, value, -1, 0);
}

/* --- 0x8000F8F8: register the E99 effect resources of a group --- */

/* "E99%02d%02d%d" and "E99%02d00%d" */

/* Defined as int (returns -1 or 0..5); callers declare the byte-sized
 * result, and retail sign-extends the returned register (extsb.) itself. */

/* Registers the numeric E99 commands for a classified resource name and
 * returns the number of registrations attempted (0 when unclassified). */
/*
 * battle_e99_resources_register: register the E99 effect resources of a group.
 *
 * Game: registers the group's count of resources ({2, 2, 0, 1, 1, 1}).
 * In: the group.
 * Out: how many it attempted.
 * Side effects: writes the resource table.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s8 battle_e99_resources_register(void *entries, const char *name, int unused_wide, int kind_wide, s32 payload)
{ s16 unused = (s16)unused_wide; s16 kind = (s16)kind_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 handle;
    u8 counts[6] = {2, 2, 0, 1, 1, 1};
    char text[0x24];
    s8 count;
    s8 result;
    s32 level;
    s32 group;
    s8 i;
    s32 index;

    result = battle_name_classify_six_pairs(name);
    if (result < 0) {
        goto fail;
    }
    group = result;
    if (group == 2) {
        goto fail;
    }
    level = battle_active_byte_value_normalised(kind);
    count = counts[result];
    for (i = 0; i < count; i++) {
        index = i;
        switch (index) {
        case 0:
            fn_8025CB24(text, battle_e99_level_name_format, group, level, index);
            break;
        default:
            switch (level) {
            case 0x10:
            case 0x11:
                fn_8025CB24(text, battle_e99_level_name_format, group, level, index);
                break;
            default:
                fn_8025CB24(text, battle_e99_name_format, group, index);
                break;
            }
            break;
        }
        battle_parse_save_command_name((s8 *)text, &handle);
        battle_resource_register_id(entries, handle, (void *)(__INTPTR_TYPE__)payload);
    }
    return i;
fail:
    return 0;
}

/* --- 0x8000FA30: read a byte value from the live record or its fallback --- */

/*
 * battle_active_byte_value_normalised: read a byte value from the live record or its fallback.
 *
 * Game: picks the live nested record when the root exists, else the indexed fallback, and
 *   normalises the byte.
 * In: as the decompiled source.
 * Out: the value.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s8 battle_active_byte_value_normalised(int index_wide) { s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 value;

    if ((*(SkiesTask * *)&battle_debug_root) == 0) {
    value = battle_members[index]->weapon;
    if (value < 0 || value >= 0x10) {
        if (value >= 0x10 && value < 0x20) {
            value = value - 0x10;
        } else if (value >= 0x20 && value < 0x30) {
            value = value - 0x20;
        } else if (value >= 0x30 && value < 0x3A) {
            value = value - 0x30;
        } else if (value >= 0x3A && value < 0x40) {
            value = value - 0x3A;
        } else if (value >= 0x40 && value < 0x47) {
            value = value - 0x40;
        } else if (value == 0x47 || value == 0x48) {
            value = 0x10;
        } else if (value == 0x49) {
            value = 0x11;
        } else {
            value = -1;
        }
    }

    if (value < 0) {
        value = 0;
    }
    if (value > 0x11) {
        value = 0x11;
    }
    return value;
    }

    value = ((BattleActiveByteValueNormalisedData *)TASK_SLOT0(*(SkiesTask * *)&battle_debug_root))->value_5A;
    return value;
}

/* --- 0x8000FB4C: fetch a battle character's attachment task --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout (battle_object.h), so its child
 * task slots (+0x1E0, +0x1E4) are guest addresses, returned through *out as host
 * pointers; the state is the battle object's host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * For mode 1 or 2 stores the state's first or second child task (+0x1E0, +0x1E4) in
 * *out and returns 1 when it is set; otherwise returns 0.
 */

/* Returns attachment slot 1 (+0x1E0) or 2 (+0x1E4) of an object through
   *out. Returns 0 when the slot is empty or the mode is unknown. */

int battle_character_attachment_task(Outer *obj, void **out, int mode) {
    s16 narrowed = (s16)mode;
    ValueBlock *values = ((Inner *)TASK_SLOT0(obj))->values;
    GuestPtr value;

    switch (narrowed) {
    case 1:
        value = values->value_1e0;
        if (value != 0) {
            *out = HOST(value);
            return 1;
        }
        break;
    case 2:
        value = values->value_1e4;
        if (value != 0) {
            *out = HOST(value);
            return 1;
        }
        break;
    }

    return 0;
}

/* --- 0x8000FBA8: flag a battle character's attachment tasks --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout (battle_object.h), so its
 * child task slots (+0x1E0..+0x1E8) are guest addresses; each child's record is its
 * object's host pointer at +0x50, as is the state.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Sets flag 0x00400000 (+0x28) in the record of each of the state's three child
 * tasks (+0x1E0, +0x1E4, +0x1E8) that is set.
 */

/* Sets flag 0x00400000 on each of the object's three attachment objects
   (+0x1E0/+0x1E4/+0x1E8). */

void battle_character_flag_attachment_tasks(SkiesTask *obj) {
    BattleCharacterFlagAttachmentTasksValueBlock *values;
    SkiesTask *child;

    values = ((BattleCharacterFlagAttachmentTasksInner *)TASK_SLOT0(obj))->values;

    child = HOST(values->value_1e0);
    if (child != 0) {
        ((ChildInner *)TASK_SLOT0(child))->values->flags_28 |= 0x00400000u;
    }

    child = HOST(values->value_1e4);
    if (child != 0) {
        ((ChildInner *)TASK_SLOT0(child))->values->flags_28 |= 0x00400000u;
    }

    child = HOST(values->value_1e8);
    if (child != 0) {
        ((ChildInner *)TASK_SLOT0(child))->values->flags_28 |= 0x00400000u;
    }
}

/* --- 0x8000FC14: per-frame handler of a battle character's attachment model --- */

#define OWNER(state) ((OwnerTask *)HOST((state)->owner))

#define RESOURCE(model) ((Resource *)HOST((model)->resource))

/*
 * Departure from the decomp: the attachment and its owner are host battle
 * objects (battle_object.h): their model references keep retail layout, so the
 * model, texture, motion and node words (+0x00, +0x08, +0x0C, +0x10) are guest
 * addresses (the node is a host registry node, BattleResourceNode, whose model and
 * name are at host +0x08 and +0x10), and their records are the host pointers at
 * +0x50. The owner's 0x29C battle state keeps retail layout: its model (+0x154) and
 * attachment task slots (+0x1E0..+0x1E8) are guest addresses. The attachment's
 * 0x50-byte record keeps retail layout, so its owner task (+0x08) and controller
 * block (+0x0C) are guest addresses. battle_model_record_read_chunk_value stores a 32-bit word into the
 * motion slot, and battle_parse_save_command_name returns the model id battle_model_reference_load_by_id takes as a 32-bit
 * value, which the decomp passes through a pointer.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 takes the owner's variant and colour (applying the colour to the model,
 * battle_model_apply_palette_colour), allocates the 0x40-byte controller and binds it to the owner's
 * model (battle_motion_matrix_push), places the model, registers the task in the owner's first
 * free attachment slot (flags 0x80000000, 0x40000000, 0x20000000) and looks up its
 * motion (battle_model_record_read_chunk_value). State 2 follows the owner's opacity, draws the model with
 * its motion while the owner is visible and enabled (else state 3), advances the
 * motion frame, switches to state 4 when the owner's variant changes (or state 5 on
 * option 0x00400000) and follows colour changes. State 4 reloads the model for the
 * new variant (battle_parse_save_command_name, battle_model_reference_load_by_id). State 3 waits to be enabled again; state
 * 5 unbinds the controller, frees the record and sets task flag 0x40.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline int enabled(State *state, Actor *actor) {
  if (state->flags & 0x80000000u) {
    if (actor->flags & 0x80000000u)
      return 0;
    return 1;
  }
  if (state->flags & 0x40000000u) {
    if (actor->flags & 0x40000000u)
      return 0;
    return 1;
  }
  return 1;
}
static inline s8 color(int index_wide) {
  s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
  if ((*(Selected * *)&battle_debug_root))
    return (s8)((SelectedPayload *)TASK_SLOT0(*(Selected * *)&battle_debug_root))->color;
  return battle_members[index]->weapon_element;
}

void battle_attachment_model_task(Task *task) {
  char *formats = ((char *)&ninja_tree_primary_colors);
  Actor *actor;
  Payload *payload;
  State *state;
  OwnerPayload *owner_payload;
  payload = task->payload;
  state = payload->state;
  owner_payload = ((OwnerPayload *)TASK_SLOT0(OWNER(state)));
  actor = owner_payload->actor;
  switch (task->phase) {
  case 0: {
    Actor *owner;
    state->variant = actor->variant;
    state->color = actor->color;
    ((void (*)(void *, s8))battle_model_apply_palette_colour)(HOST(payload->model.handle), state->color);
    state->controller = GUEST(arena_allocate_tracked(0x40));
    owner = ((OwnerPayload *)TASK_SLOT0(OWNER(state)))->actor;
    battle_motion_matrix_push(HOST(state->controller), HOST(owner->model), (u16)state->transform, 0);
    battle_vector_copy(&state->position, &payload->model.position);
    payload->model.rotation[0] = (int)(182.04445f * state->rotation.x);
    payload->model.rotation[1] = (int)(182.04445f * state->rotation.y);
    payload->model.rotation[2] = (int)(182.04445f * state->rotation.z);
    state->counter = 5;
    if (!owner->first) {
      owner->first = GUEST(task);
      state->flags |= 0x80000000u;
    } else if (!owner->second) {
      owner->second = GUEST(task);
      state->flags |= 0x40000000u;
    } else if (!owner->third) {
      owner->third = GUEST(task);
      state->flags |= 0x20000000u;
    }
    battle_model_record_read_chunk_value(RESOURCE(&payload->model)->model, &payload->model.animation, 0,
                payload->model.selector);
    task->phase = 2;
    break;
  }
  case 2: {
    s8 variant, selected_color;
    if (!(state->flags & 0x08000000u))
      state->opacity = actor->opacity;
    if (enabled(state, ((OwnerPayload *)TASK_SLOT0(OWNER(state)))->actor) &&
        state->opacity > -1.0f) {
      Context context;
      u8 opacity;
      draw_context_init_default(&context);
      battle_attachment_saved_mode = 0;
      if (battle_members[actor->index]->weapon == 29) {
        battle_attachment_saved_mode = ((u32 (*)(void))battle_render_get_secondary_mode)();
        battle_render_set_secondary_mode(0x40000000u);
      }
      opacity = payload->model.opacity;
      battle_effect_render_context_init(&context, state->opacity, state->options,
                  &payload->model.opacity);
      if (draw_context_push(&context)) {
        render_texture_select_list(HOST(payload->model.texture));
        battle_model_reference_draw_with_motion(&payload->model, -1, HOST(state->controller),
                    HOST(payload->model.animation), state->animation);
        ((void (*)(int))draw_context_pop)(0);
      }
      payload->model.opacity = opacity;
      if (battle_attachment_saved_mode)
        battle_render_set_secondary_mode(battle_attachment_saved_mode);
    } else
      task->phase = 3;
    if (state->options & 0x00400000u)
      task->phase = 5;
    if (payload->model.animation) {
      state->animation += 1.0f;
      if (state->animation >=
          (float)((EffectAnimation *)HOST(payload->model.animation))->frame_count_04 - 1.0f)
        state->animation = 0.0f;
    }
    variant = ((s8 (*)(s8))battle_active_byte_value_normalised)(actor->index);
    if ((variant == 16 || variant == 17) && variant != actor->variant)
      task->phase = 4;
    else if ((actor->variant == 16 || actor->variant == 17) &&
             variant != actor->variant)
      task->phase = 4;
    else if ((state->flags & 0x80000000u) && variant != actor->variant)
      task->phase = 4;
    selected_color = color(actor->index);
    if (selected_color != state->color) {
      state->color = selected_color;
      ((void (*)(void *, s8))battle_model_apply_palette_colour)(HOST(payload->model.handle), state->color);
      actor->color = selected_color;
    }
    break;
  }
  case 4: {
    s8 owner_id = battle_name_classify_six_pairs(RESOURCE(&owner_payload->model)->name);
    s8 variant = ((s8 (*)(s8))battle_active_byte_value_normalised)(actor->index);
    if (variant != state->variant) {
      char name[32];
      int resource;
      Model replacement;
      battle_resource_node_drop_reference(RESOURCE(&payload->model), 1);
      if (state->flags & 0x80000000u)
        fn_8025CB24(name, formats + 0xAC, owner_id, variant);
      else if (variant == 16 || variant == 17)
        fn_8025CB24(name, formats + 0xBC, owner_id, variant);
      else
        fn_8025CB24(name, formats + 0xCC, owner_id);
      battle_parse_save_command_name(name, &resource);
      attachment_model_loading = 1;
      battle_model_reference_load_by_id(resource, &replacement);
      attachment_model_loading = 0;
      payload->model = replacement;
      battle_vector_copy(&state->position, &payload->model.position);
      payload->model.rotation[0] = (int)(182.04445f * state->rotation.x);
      payload->model.rotation[1] = (int)(182.04445f * state->rotation.y);
      payload->model.rotation[2] = (int)(182.04445f * state->rotation.z);
      battle_model_record_read_chunk_value(RESOURCE(&payload->model)->model, &payload->model.animation, 0,
                  payload->model.selector);
      state->variant = variant;
      actor->variant = variant;
      state->color = color(actor->index);
      ((void (*)(void *, s8))battle_model_apply_palette_colour)(HOST(payload->model.handle), state->color);
    }
    task->phase = 2;
    break;
  }
  case 3:
    if (enabled(state, actor))
      task->phase = 2;
    break;
  case 5:
    if (state->controller)
      battle_motion_matrix_remove_by_node(HOST(state->controller), HOST(actor->model), (u16)state->transform);
    arena_free_list0_clone(state);
    task->flags |= 0x40;
    break;
  }
  state->frame++;
}

/* --- 0x800102C8: fetch the object of a battle character's attachment task --- */

/*
 * Departure from the decomp: the task's slot 0 is at host +0x28 (task.h), where the decomp
 * reads retail +0x24, for both the owner and the attachment task; the owner's
 * object is the host battle object (battle_object.h), whose state is the host
 * pointer at +0x50 where the decomp reads retail +0x4C; the 0x29C battle state
 * keeps retail layout, so its attachment task slots (+0x1E0, +0x1E4) are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * For selector 1 or 2 stores the slot-0 payload of the owner state's first or
 * second attachment task (+0x1E0, +0x1E4) in *output and returns 1 when that task
 * is set; otherwise returns 0.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

int battle_character_attachment_object(void *owner, int selector_wide, void **output)
{
    s16 selector = (s16)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 *state;
    void *candidate;
    void *entry;
    int found;

    state = (u8 *)BATTLE_OBJECT_STATE(((SkiesTask *)owner)->slots[0]);

    switch (selector) {
    case 1:
        candidate = HOST(((BattleState *)state)->tasks_1E0[0]);
        if (candidate == 0) {
            goto not_found;
        }
        entry = candidate;
        found = 1;
        break;
    case 2:
        candidate = HOST(((BattleState *)state)->tasks_1E0[1]);
        if (candidate == 0) {
            goto not_found;
        }
        entry = candidate;
        found = 1;
        break;
    default:
not_found:
        found = 0;
        break;
    }

    if (found != 0) {
        *output = ((SkiesTask *)entry)->slots[0];
        return 1;
    }

    return 0;
}

/* --- 0x80010340: roll a slot's progress threshold --- */

/*
 * battle_slot_random_progress_test: roll a slot's progress threshold.
 *
 * Game: draws a random number modulo 101 and compares it with the slot's threshold, by the rules
 *   for party and enemy slots.
 * In: the slot.
 * Out: 1 or 0.
 * Side effects: draws a random number.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_slot_random_progress_test(int index)
{
    int value;
    int ratio;
    int remainder = game_rand() % 101;

    if (index < 4) {
        if (battle_initiative == 2) {
            return 1;
        }

        value = party_spirit->value_02;
        if (value == -1) {
            int state_value = party_spirit->formation;
            int slot = (s8)((u8 *)&game_progress)[0x328 + index];
            int slot_index = slot;
            s8 level = (s8)((u8 *)&game_progress)[(slot_index * 0x5C) + 0xB];

            value = (0x50 - state_value) + (level << 2);
            if (*(s8 *)(((u8 *)&game_progress) + 0x328 + index) == 0) {
                value += *(s16 *)(vyse_titles + ((s8)party_work_out_vyse_title() * 0x22) + 0x20);
            }
        }
    } else {
        value = party_spirit->value_03;
        if (value == -1) {
            int numerator = battle_members[0]->stats[4];
            int denominator = battle_members[index]->stats[4];

            ratio = numerator * 0x64;
            ratio /= denominator;
            value = 0xC8 - ratio;
        }
    }

    return value >= remainder;
}

/* --- 0x80010474: update a slot's flag from its value against a scaled threshold --- */

/*
 * battle_slot_update_low_value_flag: update a slot's flag from its value against a scaled threshold.
 *
 * Game: maps the slot's state and sets or clears the record flag by whether the value is under the
 *   threshold; called after every HP change.
 * In: the slot (16-bit).
 * Out: none.
 * Side effects: writes the member record.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_slot_update_low_value_flag(int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 value;

    value = battle_members[index]->hp_max;

    if (battle_action_id_range_group(((BattleSlotUpdateLowValueFlagInner *)TASK_SLOT0(battle_piece_tasks[index]))->state_02) == 0xC6) {
        value /= 2;
    } else {
        value /= 4;
    }

    if (value >= battle_members[index]->hp) {
        battle_members[index]->status |= 0x8000;
    } else {
        battle_members[index]->status &= ~0x8000;
    }
}

/* --- 0x80010538: advance a slot's accumulator unless it is in an excluded state --- */

/*
 * battle_slot_advance_accumulator: advance a slot's accumulator unless it is in an excluded state.
 *
 * Game: builds the chance of a counterattack. Each time a member takes damage
 *   (battle_effect_damage_member), unless the blow was a miss or one it takes nothing
 *   from (kinds 0 and 4 of its motion record, battle_slots +0x08), its running chance
 *   (+0xB4) rises by its counter value (+0x08). The counter roll
 *   (battle_slot_try_status_on_target) tests a random 0..99 against the running
 *   chance and sets it back to 0 when the counter happens, so a counter grows more
 *   likely with every hit taken since the last one.
 * In: the slot (16-bit).
 * Out: none.
 * Side effects: writes the member record.
 * Confirmed: read from code (2026-11-16) for the live battles design
 *   (docs/game/battles.md, "When the damage lands"); not traced in a run
 */
void battle_slot_advance_accumulator(int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    int state = battle_slots[index].kind_08;
    SkiesBattleMember *record;

    if (state == 0) {
        return;
    }
    if (state == 4) {
        return;
    }

    record = battle_members[index];
    record->counter_chance += record->rank;
}
