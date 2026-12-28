/*
 * script_targets: script commands and updates that turn, align and place a target, and the handlers they install..
 */

#include "guest.h"
#include "vec3f.h"
#include "field_actor.h"
#include "live_camera.h"
#include "attachment_draw_root.h"
#include "scene_hooks.h"

typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef float f32;

typedef struct ScriptTargetFacePlayerData {
    s32 count_00;
    u8 pad_04[0x20];
    s32 id_24;
} ScriptTargetFacePlayerData;

typedef struct ScriptTargetFacePlayerChild {
    u8 pad_00[0x10];
    GuestPtr data_10;
} ScriptTargetFacePlayerChild;

typedef struct ScriptTargetFacePlayerInner {
    u8 pad_000[0x38];
    Vec3f position_38;
    Vec3f target_44;
    u8 pad_050[0xC0];
    s32 goal_110;
    s32 goal_114;
    s32 goal_118;
    u8 pad_11C[0x4C];
    s16 state_168;
    u8 pad_16A[8];
    u16 motion_172;
    u8 pad_174[0x1C];
    f32 rate_190;
    u8 pad_194[0x34];
    GuestPtr child_1C8;
} ScriptTargetFacePlayerInner;

typedef struct ScriptTargetFacePlayerOuter {
    u32 flags_00;
    u8 pad_04[4];
    GuestPtr inner_08;
    u8 pad_0C[0x10];
    u16 kind_1C;
    u8 pad_1E[2];
    f32 value_20;
} ScriptTargetFacePlayerOuter;

typedef struct ScriptCmdTweenNodeAnglesInner {
    u8 pad_000[0x168];
    s16 state_168;
} ScriptCmdTweenNodeAnglesInner;

typedef struct ScriptCmdTweenNodeAnglesOuter {
    u8 pad_00[8];
    GuestPtr inner_08;
    u8 pad_0C[0x54];
    s32 x_60;
    s32 y_64;
    s32 z_68;
} ScriptCmdTweenNodeAnglesOuter;

typedef struct ScriptCmdTweenNodeAnglesSelf {
    u8 pad_000[0x1D8];
    GuestPtr outer_1D8;
} ScriptCmdTweenNodeAnglesSelf;

typedef struct ScriptCmdTweenNodeAnglesTarget {
    u8 pad_00[0x14];
    s32 x_14;
    s32 y_18;
    s32 z_1C;
    u8 pad_20[0x0C];
    GuestPtr child_2C;
} ScriptCmdTweenNodeAnglesTarget;

typedef struct ScriptCmdTweenNodeAnglesArg {
    u8 pad_00[0x1C];
    u32 mode_1C;
    f32 dx_20;
    f32 dy_24;
    f32 dz_28;
    f32 sx_2C;
    f32 sy_30;
    f32 sz_34;
    s32 ease_38;
    u32 count_3C;
    u32 step_40;
} ScriptCmdTweenNodeAnglesArg;

typedef struct OwnerWithTarget {
    char pad00[0x1D8];
    unsigned int target /* guest address: void * */;
} OwnerWithTarget;

typedef struct SourceValue {
    char pad00[0x1C];
    u32 value;
} SourceValue;

typedef struct ScriptCmdMovePartTimedOuter {
    u8 pad_00[0x08];
    unsigned int inner_08 /* guest address: ScriptCmdTweenNodeAnglesInner * */;
} ScriptCmdMovePartTimedOuter;

typedef struct ScriptCmdMovePartTimedSelf {
    u8 pad_000[0x17A];
    u16 id_17A;
    u8 pad_17C[0x5C];
    unsigned int outer_1D8 /* guest address: ScriptCmdMovePartTimedOuter * */;
} ScriptCmdMovePartTimedSelf;

typedef struct ScriptCmdMovePartTimedParts {
    u8 pad_00[0x20];
    Vec3f position_20;
} ScriptCmdMovePartTimedParts;

typedef struct ScriptCmdMovePartTimedArg {
    u8 pad_00[0x1A];
    u16 part_1A;
    Vec3f step_1C;
    u32 count_28;
    ScriptCmdMovePartTimedParts *parts_2C;
} ScriptCmdMovePartTimedArg;

typedef struct ScriptCmdMovePositionTimedData {
    char pad_00[0x50];
    f32 x_50;
    f32 y_54;
    f32 z_58;
    char pad_5C[0x168 - 0x5C];
    s16 phase_168;
} ScriptCmdMovePositionTimedData;

typedef struct ScriptCmdMovePositionTimedContext {
    char pad_00[0x08];
    unsigned int data_08 /* guest address: ScriptCmdMovePositionTimedData * */;
} ScriptCmdMovePositionTimedContext;

typedef struct ScriptCmdMovePositionTimedObject {
    char pad_00[0x1D8];
    unsigned int context_1D8 /* guest address: ScriptCmdMovePositionTimedContext * */;
} ScriptCmdMovePositionTimedObject;

typedef struct ScriptCmdMovePositionTimedMotion {
    char pad_00[0x1C];
    f32 x_1C;
    f32 y_20;
    f32 z_24;
    u32 steps_28;
} ScriptCmdMovePositionTimedMotion;

typedef struct ActorFadeProgressDownInner {
    u8 pad0[0x1c];
    float progress;
    u8 pad20[0x148];
    s16 state;
    u8 pad16A[0x52];
    unsigned int resource /* guest address: void * */;
} ActorFadeProgressDownInner;

typedef struct ActorFadeProgressDownOuter {
    u32 flags;
    u8 pad4[4];
    unsigned int inner /* guest address: ActorFadeProgressDownInner * */;
} ActorFadeProgressDownOuter;

typedef struct ActorFadeProgressDownSelf {
    u8 pad0[0x1d8];
    unsigned int outer /* guest address: ActorFadeProgressDownOuter * */;
} ActorFadeProgressDownSelf;

typedef struct ActorFadeProgressDownArg {
    u8 pad0[0x1c];
    u32 duration;
} ActorFadeProgressDownArg;

typedef struct ScriptCmdFadeValueUpInner {
    u8 pad_000[0x1C];
    float progress_01C;
    u8 pad_020[0x148];
    s16 state_168;
    u8 pad_16A[0x52];
    GuestPtr resource_1BC;
} ScriptCmdFadeValueUpInner;

typedef struct ScriptCmdFadeValueUpOuter {
    u32 flags_000;
    u8 pad_004[4];
    GuestPtr inner_008;
} ScriptCmdFadeValueUpOuter;

typedef struct ScriptCmdFadeValueUpSelf {
    u8 pad_000[0x1BC];
    GuestPtr resource_1BC;
    u8 pad_1C0[0x18];
    GuestPtr outer_1D8;
} ScriptCmdFadeValueUpSelf;

typedef struct ScriptCmdFadeValueUpArg {
    u8 pad_000[0x1C];
    u32 duration_01C;
} ScriptCmdFadeValueUpArg;

typedef struct ScriptCmdFadeValueDownInner {
    u8 pad_000[0x1C];
    f32 value_01C;
    u8 pad_020[0x148];
    s16 state_168;
    u8 pad_16A[0x52];
    GuestPtr resource_1BC;
} ScriptCmdFadeValueDownInner;

typedef struct ScriptCmdFadeValueDownArg {
    u8 pad_000[0x1C];
    u32 frames_01C;
} ScriptCmdFadeValueDownArg;

typedef struct ScriptCmdInstallTextureSlotContext {
    u8 pad_000[0x08];
    unsigned int inner_008 /* guest address: void * */;
    u8 pad_00C[0x88];
    s32 active_094;
    u8 pad_098[0x40];
    unsigned int resource_0D8 /* guest address: void * */;
    unsigned int request_0DC /* guest address: void * */;
    s32 active_0E0;
    u8 pad_0E4[0x40];
    unsigned int resource_124 /* guest address: void * */;
    unsigned int request_128 /* guest address: void * */;
    s32 active_12C;
    u8 pad_130[0x40];
    unsigned int resource_170 /* guest address: void * */;
    unsigned int request_174 /* guest address: void * */;
} ScriptCmdInstallTextureSlotContext;

typedef struct ScriptCmdInstallTextureSlotSelf {
    u8 pad_000[0x17A];
    u16 id_17A;
    u8 pad_17C[0x5C];
    unsigned int context_1D8 /* guest address: ScriptCmdInstallTextureSlotContext * */;
} ScriptCmdInstallTextureSlotSelf;

typedef struct ScriptCmdInstallTextureSlotArgs {
    u8 pad_000[0x1C];
    s32 state_01C;
    u32 index_020;
} ScriptCmdInstallTextureSlotArgs;

typedef struct {
    char pad_0[0x1c];
    int count;
} ScriptCmdWaitFramesState;

typedef struct ScriptCmdTurnByDegreesInner {
    u8 pad0[0x64];
    int counter;
    u8 pad68[0x7C];
    unsigned int unkE4 /* guest address: void * */;
    u8 padE8[0x80];
    s16 state;
} ScriptCmdTurnByDegreesInner;

typedef struct ScriptCmdTurnByDegreesOuter {
    u8 pad0[0x8];
    unsigned int inner /* guest address: ScriptCmdTurnByDegreesInner * */;
    u8 padC[0x58];
    int counter;
} ScriptCmdTurnByDegreesOuter;

typedef struct ScriptCmdTurnByDegreesSelf {
    u8 pad0[0x1D8];
    unsigned int outer /* guest address: ScriptCmdTurnByDegreesOuter * */;
} ScriptCmdTurnByDegreesSelf;

typedef struct ScriptCmdTurnByDegreesArg {
    u8 pad0[0x1C];
    float value;
} ScriptCmdTurnByDegreesArg;

typedef struct ScriptCmdPlaceFacingGroundQuery {
    Vec3f vec;
    float value;
    s16 valid;
    u16 selector_12;
    u16 pool_selector_14;
    u16 resource_selector_16;
} ScriptCmdPlaceFacingGroundQuery;

typedef struct ScriptCmdPlaceFacingInner {
    u8 pad0[0x38];
    float x;
    float y;
    float z;
    Vec3f delta;
    u8 pad50[0x168];
    GuestPtr unk1B8;
} ScriptCmdPlaceFacingInner;

typedef struct ScriptCmdPlaceFacingOuter {
    u8 pad0[0x8];
    GuestPtr inner;
} ScriptCmdPlaceFacingOuter;

typedef struct ScriptCmdPlaceFacingSelf {
    u8 pad0[0x38];
    float x;
    float y;
    float z;
    u8 pad44[0xC0];
    float prevX;
    float prevY;
    float prevZ;
    u8 pad110[0xC8];
    GuestPtr outer;
} ScriptCmdPlaceFacingSelf;

typedef struct ScriptCmdPlaceFacingArg {
    u8 pad0[0x1C];
    float x;
    float y;
    float z;
    float targetX;
    float targetY;
    float targetZ;
    u32 unk34;
} ScriptCmdPlaceFacingArg;

typedef struct ScriptCmdPlaceRotationInner {
    u8 pad0[0x38];
    float x;
    float y;
    float z;
    int rotX;
    int rotY;
    int rotZ;
    u8 pad50[0x168];
    GuestPtr unk1B8;
} ScriptCmdPlaceRotationInner;

typedef struct ScriptCmdPlaceRotationArg {
    u8 pad0[0x1C];
    float x;
    float y;
    float z;
    float rotX;
    float rotY;
    float rotZ;
    u32 unk34;
} ScriptCmdPlaceRotationArg;

typedef struct ScriptCmdCopyModelVectorVec {
    int x;
    int y;
    int z;
} ScriptCmdCopyModelVectorVec;

typedef struct ScriptCmdCopyModelVectorInner {
    u8 pad0[0x8];
    GuestPtr unk8;
    u8 padC[0x60];
    GuestPtr unk6C;
    u8 pad70[0x4];
    GuestPtr unk74;
} ScriptCmdCopyModelVectorInner;

typedef struct ScriptCmdCopyModelVectorVecOwnerInner {
    GuestPtr vec;
    unsigned int count;
} ScriptCmdCopyModelVectorVecOwnerInner;

typedef struct ScriptCmdCopyModelVectorVecOwner {
    u8 pad0[0x20];
    GuestPtr inner;
} ScriptCmdCopyModelVectorVecOwner;

typedef struct ScriptCmdCopyModelVectorSelf {
    u8 pad0[0x1C8];
    GuestPtr vecOwner;
    u8 pad1CC[0xC];
    GuestPtr inner;
} ScriptCmdCopyModelVectorSelf;

typedef struct ScriptCmdCopyModelVectorArg {
    u8 pad0[0x1C];
    int index;
} ScriptCmdCopyModelVectorArg;

typedef struct ScriptCmdSetEntryIndexVec {
    u32 x;
    u32 y;
    u32 z;
} ScriptCmdSetEntryIndexVec;

typedef struct ScriptCmdSetEntryIndexInner {
    u8 pad0[0x1E];
    s16 index;
    u8 pad20[0x58];
    ScriptCmdSetEntryIndexVec vec;
} ScriptCmdSetEntryIndexInner;

struct ScriptCmdClearFlag80StructInner {
    u32 flags;
};

struct ScriptCmdClearFlag80Struct {
    u8 unk0[0x1D8];
    unsigned int inner /* guest address: struct ScriptCmdClearFlag80StructInner * */;
};

struct ScriptCmdSetFlag80ValueStructInner {
    u32 flags;
    u8 unk4[0x198];
    float value;
};

struct ScriptCmdSetFlag80ValueStructArg {
    u8 unk0[0x1C];
    float value;
};

typedef struct ActorMorphStepEntry {
    s32 x;
    s32 y;
    s32 z;
} ActorMorphStepEntry;

typedef struct ActorMorphStepTable {
    GuestPtr entries_00;
    u32 count_04;
} ActorMorphStepTable;

typedef struct ActorMorphStepModel {
    u8 pad_00[0x20];
    GuestPtr table_20;
} ActorMorphStepModel;

typedef struct ActorMorphStepLink {
    u8 pad_00[0x2C];
    GuestPtr record_2C;
} ActorMorphStepLink;

typedef struct ActorMorphStepMorph {
    u32 flags_00;
    GuestPtr argument_04;
    GuestPtr target_08;
    u8 pad_0C[0x10];
    u16 state_1C;
    s16 index_1E;
    f32 speed_20;
    u8 pad_24[0x18];
    s32 angles_3C[3];
    u8 pad_48[0x18];
    s32 offsets_60[3];
    u8 pad_6C[8];
    GuestPtr entry_74;
    u8 pad_78[0x0C];
    GuestPtr link_84;
    u8 pad_88[0x0C];
    s32 field_94;
    u8 pad_98[0x48];
    s32 field_E0;
    u8 pad_E4[0x48];
    s32 field_12C;
    u8 pad_130[0x1A4 - 0x130];
    u8 tail_1A4[0xBC];
    u8 pad_260[0x31C - 0x260];
    GuestPtr callback_31C;
} ActorMorphStepMorph;

typedef struct ActorMorphStepObject ActorMorphStepObject;
typedef void (*ActorMorphStepCallback)(void *argument, ActorMorphStepObject *target);

typedef struct ActorMorphStepObject {
    u8 pad_00[0x1C];
    f32 blend_1C;
    u8 pad_20[0x18];
    Vec3f position_38;
    s32 rotation_44[3];
    Vec3f scale_50;
    s32 pad_5C[3];
    s32 pad_68[3];
    u8 pad_74[0x74];
    s32 field_E8;
    s32 pad_EC;
    s32 field_F0;
    u8 pad_F4[0x1C];
    s32 target_110[3];
    u8 pad_11C[0x4C];
    s16 phase_168;
    u8 pad_16A[0x22];
    f32 field_18C;
    f32 rate_190;
    u8 pad_194[0x0C];
    f32 field_1A0;
    u8 pad_1A4[0x14];
    GuestPtr resource_1B8;
    GuestPtr render_1BC;
    u8 pad_1C0[8];
    GuestPtr model_1C8;
    u8 pad_1CC[8];
    s32 field_1D4;
    GuestPtr morph_1D8;
} ActorMorphStepObject;

typedef struct ActorScriptStateCopyCreateState {
    u8 pad_000[0x1C];
    f32 fade_1C;
    u8 pad_020[0xCC];
    s32 field_EC;
    s32 field_F0;
    u8 pad_0F4[0x74];
    s16 field_168;
    u8 pad_16A[8];
    s16 slot_172;
    u8 pad_174[0x44];
    unsigned int texture_1B8 /* guest address: void * */;
    s32 field_1BC;
} ActorScriptStateCopyCreateState;

typedef struct ActorScriptStateCopyCreateLink {
    s32 flags_00;
    u8 pad_04[4];
    unsigned int state_08 /* guest address: ActorScriptStateCopyCreateState * */;
    s16 slot_0C;
    u8 pad_0E[0x0A];
    s16 kind_18;
    u8 pad_1A[0x0A];
    f32 x_24;
    f32 y_28;
    f32 z_2C;
    f32 prev_x_30;
    f32 prev_y_34;
    f32 prev_z_38;
    s32 a_3C;
    s32 b_40;
    s32 c_44;
    u8 pad_48[0x0C];
    u8 first_54[0x0C];
    u8 second_60[0x0C];
} ActorScriptStateCopyCreateLink;

typedef struct ActorScriptStateCopyCreateObject {
    u8 pad_000[0x38];
    f32 x_38;
    f32 y_3C;
    f32 z_40;
    s32 a_44;
    s32 b_48;
    s32 c_4C;
    u8 pad_050[0xB4];
    /* Previous position: script_cmd_place_facing/script_cmd_place_rotation copy +0x38..+0x40 here. */
    f32 prev_x_104;
    f32 prev_y_108;
    f32 prev_z_10C;
    u8 pad_110[0xC4];
    s32 started_1D4;
    unsigned int link_1D8 /* guest address: ActorScriptStateCopyCreateLink * */;
} ActorScriptStateCopyCreateObject;

typedef struct FadeTarget {
    u8 pad0[0x1c];
    float value;
} FadeTarget;

typedef struct ActorTargetResolvePlacementQuery {
    s32 kind_00;
    s32 id_04;
    u32 flags_08;
    s32 pad_0C;
} ActorTargetResolvePlacementQuery;

typedef struct ActorTargetResolvePlacementData {
    u8 pad_00[0x1C];
    s32 threshold_1C;
} ActorTargetResolvePlacementData;

typedef struct ActorTargetResolvePlacementFound {
    u8 pad_00[8];
    u32 index_08;
    GuestPtr data_0C;
} ActorTargetResolvePlacementFound;

typedef struct ActorTargetResolvePlacementTarget {
    u8 pad_00[0x0E];
    s16 state_0E;
    s32 mode_10;
    s16 id_14;
    s16 value_16;
} ActorTargetResolvePlacementTarget;

typedef struct ActorTargetResolvePlacementOwner {
    u8 pad_00[0x1D8];
    GuestPtr target_1D8;
} ActorTargetResolvePlacementOwner;

typedef struct ScriptActorStepMessage {
    u32 state_00;
    s32 owner_04;
    s16 value_08;
    u8 pad_0A[2];
    s32 value_0C;
    u32 value_10;
} ScriptActorStepMessage;

typedef struct ScriptActorStepRecord {
    u32 kind_00;
    u32 id_04;
    u32 value_08;
    GuestPtr message_0C;
} ScriptActorStepRecord;

typedef struct ScriptActorStepTarget {
    u8 pad_000[0x1C];
    f32 value_1C;
    u8 pad_020[0x0C];
    u32 value_2C;
    u8 pad_030[8];
    f32 x_38;
    u8 pad_03C[4];
    f32 z_40;
    u8 pad_044[0x124];
    s16 value_168;
    u8 pad_16A[0x1A];
    u32 value_184;
} ScriptActorStepTarget;

typedef struct ScriptActorStepState {
    u32 flags_00;
    u8 pad_004[4];
    GuestPtr target_08;
    s16 count_0C;
    u16 mode_0E;
    u8 pad_010[0x0A];
    s16 value_1A;
    u16 value_1C;
    u8 pad_01E[0x186];
    GuestPtr slots_1A4[0x2F];
    GuestPtr callbacks_260[48];
} ScriptActorStepState;

typedef s32 (*ScriptActorStepHandler)(FieldActor *actor, ScriptActorStepMessage *message);

typedef void (*ScriptActorStepUpdate)(FieldActor *actor, ScriptActorStepTarget *target);

typedef void (*ScriptActorStepFinish)(FieldActor *actor, ScriptActorStepMessage *message);

typedef struct ScriptActorStepKind {
    u32 value_00;
    s32 chain_04;
} ScriptActorStepKind;

typedef struct ScriptActorStepRuntime {
    u8 pad_00[0x88];
    u32 flags_88;
} ScriptActorStepRuntime;

typedef struct ScriptActorStepRoute {
    u8 pad_00[4];
    s32 route_id_04;
    u8 pad_08[0x18];
} ScriptActorStepRoute;

typedef void (*Callback)(void);

typedef struct CallbackPair {
    GuestPtr primary;
    GuestPtr secondary;
} CallbackPair;

typedef struct RouteData {
    unsigned char state_000[0x260];
    GuestPtr callbacks[48];
} RouteData;

typedef struct ActorScriptStateFreeEntry {
    GuestPtr value_00;
    u32 value_04;
    u32 value_08;
    u8 pad_0c[0x08];
    u32 value_14;
    u32 value_18;
    u32 value_1c;
} ActorScriptStateFreeEntry;

typedef struct ActorScriptStateFreeTriple {
    GuestPtr value_00;
    u32 value_04;
    u32 value_08;
} ActorScriptStateFreeTriple;

typedef struct ActorScriptStateFreeState {
    u32 value_00;
    GuestPtr callback_arg;
    GuestPtr resource_08;
    u8 pad_0c[0x3c];
    u32 value_48;
    u32 value_4c;
    u32 value_50;
    u32 value_54;
    u32 value_58;
    u32 value_5c;
    u8 pad_60[0x14];
    GuestPtr lookup_key;
    ActorScriptStateFreeTriple values_78;
    GuestPtr node_84;
    u8 pad_88[0x0c];
    u32 value_94;
    u8 pad_98[0x48];
    u32 resource_e0;
    u8 pad_e4[0x48];
    u32 value_12c;
    u8 pad_130[0x1ec];
    GuestPtr callback_31c;
} ActorScriptStateFreeState;

typedef void (*ActorScriptStateFreeHook)(void *, void *);

typedef struct ActorScriptStateFreeNodeValue {
    u8 pad_00[0x2c];
    ActorScriptStateFreeEntry *entry_2c;
} ActorScriptStateFreeNodeValue;

typedef struct ActorScriptStateFreeNode {
    u8 pad_00[0x20];
    GuestPtr value_20;
} ActorScriptStateFreeNode;

typedef struct ActorScriptStateFreeStateNode {
    u8 pad_00[0x2c];
    GuestPtr entry_2c;
} ActorScriptStateFreeStateNode;

typedef struct ActorScriptStateFreeTableEntry {
    u32 active;
    u32 identifier;
} ActorScriptStateFreeTableEntry;

typedef struct ActorScriptStateFreeTable {
    u8 pad_00[0x18];
    ActorScriptStateFreeTableEntry entries[0x100];
} ActorScriptStateFreeTable;

typedef struct ActorScriptStateCreateModel {
    u8 pad_00[0x14];
    u32 x_14;
    u32 y_18;
    u32 z_1C;
} ActorScriptStateCreateModel;

typedef struct ActorScriptStateCreateResource {
    u8 pad_00[0x2C];
    GuestPtr model_2C;
} ActorScriptStateCreateResource;

typedef struct ActorScriptStateCreateData {
    u32 flags_00;
    GuestPtr owner_04;
    u32 word_08;
    s16 half_0C;
    s16 half_0E;
    s32 kind_10;
    s16 half_14;
    s16 half_16;
    s16 half_18;
    u8 pad_1A[4];
    s16 half_1E;
    u8 pad_20[0x28];
    u32 x_48;
    u32 y_4C;
    u32 z_50;
    u8 pad_54[0x18];
    u32 word_6C;
    u32 word_70;
    u32 word_74;
    u8 bytes_78[0xC];
    GuestPtr resource_84;
    GuestPtr resource_88;
    GuestPtr resource_8C;
    u32 word_90;
    u32 word_94;
    u8 pad_98[0x40];
    u32 word_D8;
    u8 pad_DC[4];
    u32 word_E0;
    u8 pad_E4[0x40];
    u32 word_124;
    u8 pad_128[4];
    u32 word_12C;
    u8 pad_130[0x40];
    u32 word_170;
    u8 pad_174[4];
    u32 word_178;
    u32 word_17C;
    u32 word_180;
    u8 pad_184[0x18];
    f32 scale_19C;
    u8 pad_1A0[4];
    u8 block_1A4[0xBC];
    GuestPtr callbacks_260[48];
} ActorScriptStateCreateData;

typedef struct ActorScriptStateCreateRoute {
    u8 pad_00[0x2A];
    u16 id_2A;
} ActorScriptStateCreateRoute;

typedef struct ActorScriptStateCreateSource {
    u8 pad_00[0x20];
    GuestPtr resource_20;
    char name_24[1];
} ActorScriptStateCreateSource;

typedef struct ActorScriptStateCreateOwner {
    u8 pad_000[0xE4];
    GuestPtr value_E4;
    u8 pad_0E8[0x92];
    u16 id_17A;
    u8 pad_17C[0x3C];
    GuestPtr route_1B8;
    u8 pad_1BC[0xC];
    GuestPtr source_1C8;
    u8 pad_1CC[0xC];
    GuestPtr data_1D8;
} ActorScriptStateCreateOwner;

typedef struct ActorScriptStateCreateTask {
    u8 pad_00[0x24];
    ActorScriptStateCreateOwner *owner_24;
} ActorScriptStateCreateTask;

typedef struct ActorScriptTargetChild {
    char pad_0[8];
    unsigned int value /* guest address: void * */;
} ActorScriptTargetChild;

typedef struct ActorFindByIdObj {
    char pad_00[0x24];
    void* route_24;
} ActorFindByIdObj;

typedef struct ActorHasScriptTargetChild {
    char pad_00[0x8];
    u32 value_08;
} ActorHasScriptTargetChild;

typedef struct ActorPollSyncRecordChild {
    u8 pad_00[0x04];
    u32 id_04;
} ActorPollSyncRecordChild;

typedef struct ActorPollSyncRecordPayload {
    s32 mode_00;
    s32 value_04;
} ActorPollSyncRecordPayload;

typedef struct ActorPollSyncRecordRecord {
    u32 kind_00;
    u32 id_04;
    u32 packed_08;
    GuestPtr payload_0C;
} ActorPollSyncRecordRecord;

typedef struct ActorPlacementRecordMatchRecord {
    u32 kind_00;
    u32 id_04;
    u32 packed_08;
} ActorPlacementRecordMatchRecord;

typedef struct AttachmentNodeDrawHookChild {
    u8 pad_00[0x2C];
    unsigned int value_2C /* guest address: void * */;
} AttachmentNodeDrawHookChild;

typedef struct ActorDrawAttachmentsChild {
    u8 pad_00[0x2C];
    GuestPtr flags_2C;
} ActorDrawAttachmentsChild;

typedef struct ActorDrawAttachmentsRoot {
    u32 flags_00;
    u8 pad_004[0x80];
    GuestPtr child_84;
    GuestPtr child_88;
    GuestPtr child_8C;
    u8 pad_090[0x04];
    s32 enabled_94;
    u8 matrix_98[0x40];
    GuestPtr value_D8;
    GuestPtr payload_DC;
    s32 enabled_E0;
    u8 matrix_E4[0x40];
    GuestPtr value_124;
    GuestPtr payload_128;
    s32 enabled_12C;
    u8 matrix_130[0x40];
    GuestPtr value_170;
    GuestPtr payload_174;
    u8 pad_178[0xE8];
    GuestPtr callback_260;
} ActorDrawAttachmentsRoot;

typedef void (*ActorDrawAttachmentsCallback)(FieldActor*, s32);

typedef struct PoseLinkEndChild {
    char pad_000[0x178];
    s32 state_178;
} PoseLinkEndChild;

typedef struct PoseLinkEndRoot {
    char pad_000[0x16C];
    u16 flag_16C;
    char pad_16E[0x6A];
    unsigned int child_1D8 /* guest address: PoseLinkEndChild * */;
} PoseLinkEndRoot;

_Static_assert(__builtin_offsetof(ScriptTargetFacePlayerChild, data_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(ScriptTargetFacePlayerInner, goal_110) == 0x110, "actor +0x110 keeps its retail offset");
_Static_assert(__builtin_offsetof(ScriptTargetFacePlayerInner, rate_190) == 0x190, "actor +0x190 keeps its retail offset");
_Static_assert(__builtin_offsetof(ScriptTargetFacePlayerInner, child_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(ScriptTargetFacePlayerInner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScriptTargetFacePlayerOuter, inner_08) == 0x08, "script state target is retail +0x08");
_Static_assert(__builtin_offsetof(ScriptTargetFacePlayerOuter, value_20) == 0x20, "script state +0x20 keeps its retail offset");
_Static_assert(sizeof(ScriptTargetFacePlayerOuter) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdTweenNodeAnglesInner, state_168) == 0x168, "actor +0x168 keeps its retail offset");
_Static_assert(sizeof(ScriptCmdTweenNodeAnglesInner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdTweenNodeAnglesOuter, inner_08) == 0x08, "script state target is retail +0x08");
_Static_assert(__builtin_offsetof(ScriptCmdTweenNodeAnglesOuter, z_68) == 0x68, "script state +0x68 keeps its retail offset");
_Static_assert(sizeof(ScriptCmdTweenNodeAnglesOuter) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdTweenNodeAnglesSelf, outer_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(sizeof(ScriptCmdTweenNodeAnglesSelf) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdTweenNodeAnglesTarget, child_2C) == 0x2C, "Ninja object child is retail +0x2C");
_Static_assert(__builtin_offsetof(ScriptCmdFadeValueUpInner, state_168) == 0x168, "actor +0x168 keeps its retail offset");
_Static_assert(__builtin_offsetof(ScriptCmdFadeValueUpInner, resource_1BC) == 0x1BC, "actor volume list slot is retail +0x1BC");
_Static_assert(sizeof(ScriptCmdFadeValueUpInner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdFadeValueUpOuter, inner_008) == 0x08, "script state target is retail +0x08");
_Static_assert(sizeof(ScriptCmdFadeValueUpOuter) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdFadeValueUpSelf, resource_1BC) == 0x1BC, "actor volume list slot is retail +0x1BC");
_Static_assert(__builtin_offsetof(ScriptCmdFadeValueUpSelf, outer_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(sizeof(ScriptCmdFadeValueUpSelf) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdFadeValueDownInner, state_168) == 0x168, "actor +0x168 keeps its retail offset");
_Static_assert(__builtin_offsetof(ScriptCmdFadeValueDownInner, resource_1BC) == 0x1BC, "actor volume list slot is retail +0x1BC");
_Static_assert(sizeof(ScriptCmdFadeValueDownInner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(ScriptCmdPlaceFacingGroundQuery) == 0x18, "ground query results are 0x18 bytes (ground_floor_in_pool)");
_Static_assert(__builtin_offsetof(ScriptCmdPlaceFacingInner, x) == 0x38, "actor position is retail +0x38");
_Static_assert(__builtin_offsetof(ScriptCmdPlaceFacingInner, unk1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(sizeof(ScriptCmdPlaceFacingInner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdPlaceFacingOuter, inner) == 0x08, "script state target is retail +0x08");
_Static_assert(sizeof(ScriptCmdPlaceFacingOuter) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdPlaceFacingSelf, prevX) == 0x104, "actor +0x104 keeps its retail offset");
_Static_assert(__builtin_offsetof(ScriptCmdPlaceFacingSelf, outer) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(sizeof(ScriptCmdPlaceFacingSelf) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdPlaceRotationInner, x) == 0x38, "actor position is retail +0x38");
_Static_assert(__builtin_offsetof(ScriptCmdPlaceRotationInner, unk1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(sizeof(ScriptCmdPlaceRotationInner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdCopyModelVectorInner, unk8) == 0x08, "script state target is retail +0x08");
_Static_assert(__builtin_offsetof(ScriptCmdCopyModelVectorInner, unk6C) == 0x6C, "script state entry is retail +0x6C");
_Static_assert(__builtin_offsetof(ScriptCmdCopyModelVectorInner, unk74) == 0x74, "script state named entry is retail +0x74");
_Static_assert(sizeof(ScriptCmdCopyModelVectorInner) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(sizeof(ScriptCmdCopyModelVectorVecOwnerInner) == 8, "texture lists are 8 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdCopyModelVectorVecOwner, inner) == 0x20, "record texture list is retail +0x20");
_Static_assert(__builtin_offsetof(ScriptCmdCopyModelVectorSelf, vecOwner) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ScriptCmdCopyModelVectorSelf, inner) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(sizeof(ScriptCmdCopyModelVectorSelf) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdSetEntryIndexInner, index) == 0x1E, "script state +0x1E keeps its retail offset");
_Static_assert(__builtin_offsetof(ScriptCmdSetEntryIndexInner, vec) == 0x78, "script state entry copy is retail +0x78");
_Static_assert(sizeof(ScriptCmdSetEntryIndexInner) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(sizeof(ActorMorphStepEntry) == 0xC, "texture list records are 12 bytes");
_Static_assert(sizeof(ActorMorphStepTable) == 8, "texture lists are 8 bytes");
_Static_assert(__builtin_offsetof(ActorMorphStepModel, table_20) == 0x20, "record texture list is retail +0x20");
_Static_assert(__builtin_offsetof(ActorMorphStepLink, record_2C) == 0x2C, "Ninja objects keep their retail layout");
_Static_assert(__builtin_offsetof(ActorMorphStepMorph, argument_04) == 0x04, "script state task is retail +0x04");
_Static_assert(__builtin_offsetof(ActorMorphStepMorph, target_08) == 0x08, "script state target is retail +0x08");
_Static_assert(__builtin_offsetof(ActorMorphStepMorph, entry_74) == 0x74, "script state named entry is retail +0x74");
_Static_assert(__builtin_offsetof(ActorMorphStepMorph, link_84) == 0x84, "script state resource is retail +0x84");
_Static_assert(__builtin_offsetof(ActorMorphStepMorph, field_12C) == 0x12C, "script state +0x12C keeps its retail offset");
_Static_assert(__builtin_offsetof(ActorMorphStepMorph, tail_1A4) == 0x1A4, "script state messages are retail +0x1A4");
_Static_assert(__builtin_offsetof(ActorMorphStepMorph, callback_31C) == 0x31C, "script state slot-47 hook is retail +0x31C");
_Static_assert(sizeof(ActorMorphStepMorph) == 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(ActorMorphStepObject, field_E8) == 0x0E8, "actor +0xE8 keeps its retail offset");
_Static_assert(__builtin_offsetof(ActorMorphStepObject, phase_168) == 0x168, "actor +0x168 keeps its retail offset");
_Static_assert(__builtin_offsetof(ActorMorphStepObject, resource_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(ActorMorphStepObject, render_1BC) == 0x1BC, "actor render slot is retail +0x1BC");
_Static_assert(__builtin_offsetof(ActorMorphStepObject, model_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ActorMorphStepObject, morph_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(sizeof(ActorMorphStepObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(ActorTargetResolvePlacementFound) == 0x10, "a queue record is 0x10 bytes");
_Static_assert(__builtin_offsetof(ActorTargetResolvePlacementTarget, value_16) == 0x16, "script state +0x16 keeps its retail offset");
_Static_assert(sizeof(ActorTargetResolvePlacementTarget) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(ActorTargetResolvePlacementOwner, target_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(sizeof(ActorTargetResolvePlacementOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(ScriptActorStepMessage) == 0x14, "a message header is 0x14 bytes");
_Static_assert(sizeof(ScriptActorStepRecord) == 0x10, "a queue record is 0x10 bytes");
_Static_assert(__builtin_offsetof(ScriptActorStepTarget, value_184) == 0x184, "actor +0x184 keeps its retail offset");
_Static_assert(sizeof(ScriptActorStepTarget) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScriptActorStepState, target_08) == 0x08, "script state target is retail +0x08");
_Static_assert(__builtin_offsetof(ScriptActorStepState, value_1C) == 0x1C, "script state +0x1C keeps its retail offset");
_Static_assert(__builtin_offsetof(ScriptActorStepState, slots_1A4) == 0x1A4, "script state messages are retail +0x1A4");
_Static_assert(sizeof(((ScriptActorStepState *)0)->slots_1A4) == 0xBC, "the message slots are 0xBC bytes");
_Static_assert(__builtin_offsetof(ScriptActorStepState, callbacks_260) == 0x260, "script state callbacks are retail +0x260");
_Static_assert(sizeof(ScriptActorStepState) == 0x320, "the script state is 0x320 bytes");
_Static_assert(sizeof(ScriptActorStepKind) == 8, "actor_message_table pairs are two retail words");
_Static_assert(sizeof(CallbackPair) == 8, "actor_message_table pairs are two retail words");
_Static_assert(sizeof(RouteData) == 0x320, "the script state is 0x320 bytes");
_Static_assert(sizeof(ActorScriptStateFreeTriple) == 0xC, "texture name records are 12 bytes");
_Static_assert(__builtin_offsetof(ActorScriptStateFreeState, lookup_key) == 0x74, "script state lookup key is retail +0x74");
_Static_assert(__builtin_offsetof(ActorScriptStateFreeState, node_84) == 0x84, "script state resource slot is retail +0x84");
_Static_assert(__builtin_offsetof(ActorScriptStateFreeState, resource_e0) == 0xE0, "script state +0xE0 keeps its retail offset");
_Static_assert(__builtin_offsetof(ActorScriptStateFreeState, value_12c) == 0x12C, "script state +0x12C keeps its retail offset");
_Static_assert(__builtin_offsetof(ActorScriptStateFreeState, callback_31c) == 0x31C, "script state hook is retail +0x31C");
_Static_assert(sizeof(ActorScriptStateFreeState) == 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(ActorScriptStateFreeEntry, value_14) == 0x14, "Ninja objects keep their retail layout");
_Static_assert(__builtin_offsetof(ActorScriptStateFreeStateNode, entry_2c) == 0x2C, "Ninja objects keep their retail layout");
_Static_assert(__builtin_offsetof(ActorScriptStateCreateResource, model_2C) == 0x2C, "Ninja objects keep their retail layout");
_Static_assert(__builtin_offsetof(ActorScriptStateCreateData, owner_04) == 0x04, "script state task slot is retail +0x04");
_Static_assert(__builtin_offsetof(ActorScriptStateCreateData, resource_84) == 0x84, "script state resource slots are retail +0x84");
_Static_assert(__builtin_offsetof(ActorScriptStateCreateData, word_D8) == 0xD8, "script state +0xD8 keeps its retail offset");
_Static_assert(__builtin_offsetof(ActorScriptStateCreateData, scale_19C) == 0x19C, "script state +0x19C keeps its retail offset");
_Static_assert(__builtin_offsetof(ActorScriptStateCreateData, block_1A4) == 0x1A4, "script state messages are retail +0x1A4");
_Static_assert(__builtin_offsetof(ActorScriptStateCreateData, callbacks_260) == 0x260, "script state callbacks are retail +0x260");
_Static_assert(sizeof(ActorScriptStateCreateData) == 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(ActorScriptStateCreateSource, name_24) == 0x24, "record name is retail +0x24");
_Static_assert(__builtin_offsetof(ActorScriptStateCreateOwner, value_E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(ActorScriptStateCreateOwner, id_17A) == 0x17A, "actor id is retail +0x17A");
_Static_assert(__builtin_offsetof(ActorScriptStateCreateOwner, route_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(ActorScriptStateCreateOwner, source_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ActorScriptStateCreateOwner, data_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(sizeof(ActorScriptStateCreateOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ActorScriptStateCreateTask, owner_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(sizeof(ActorPollSyncRecordRecord) == 0x10, "a queue record is 0x10 bytes");
_Static_assert(__builtin_offsetof(ActorDrawAttachmentsChild, flags_2C) == 0x2C, "Ninja objects keep their retail layout");
_Static_assert(__builtin_offsetof(ActorDrawAttachmentsRoot, child_84) == 0x84, "script state resource slots are retail +0x84");
_Static_assert(__builtin_offsetof(ActorDrawAttachmentsRoot, value_D8) == 0xD8, "script state channel 1 is retail +0xD8");
_Static_assert(__builtin_offsetof(ActorDrawAttachmentsRoot, payload_DC) == 0xDC, "script state channel 1 is retail +0xDC");
_Static_assert(__builtin_offsetof(ActorDrawAttachmentsRoot, payload_128) == 0x128, "script state channel 2 is retail +0x128");
_Static_assert(__builtin_offsetof(ActorDrawAttachmentsRoot, payload_174) == 0x174, "script state channel 3 is retail +0x174");
_Static_assert(__builtin_offsetof(ActorDrawAttachmentsRoot, callback_260) == 0x260, "script state callbacks are retail +0x260");
_Static_assert(sizeof(ActorDrawAttachmentsRoot) <= 0x320, "the script state is 0x320 bytes");

extern CallbackPair actor_message_table[];
extern char script_target_face_player_message[];
extern char script_cmd_move_part_timed_message[];
extern const char script_cmd_install_texture_slot_message[];
extern ActorScriptStateFreeTable field_script_state;
extern ScriptActorStepRuntime event_flag_bits;
extern LiveCamera live_camera;
extern ScriptActorStepRoute party_route;
extern int float_nan[];
extern int fdlibm_huge_value[];
extern AttachmentDrawRoot* attachment_draw_root;
extern s32 player_script_held;
extern void* player_input_diverted;
extern FieldActor *player_actor;
extern s32 fade_toward_black;

extern double __frsqrte(double);
extern void camera_look_mode_leave(void);
extern void *actor_node_pose_sample_at(void *object, s32 mode, f32 *first, s32 first_mode, f32 *second, s32 *second_mode, s32 flag);
extern void attached_actor_pose(FieldActor *actor);
extern ScriptActorStepRecord *field_record_find_lowest_from(u32 kind, u32 id, u32 minimum);
extern ActorPollSyncRecordRecord* field_record_find_lowest(s32 kind, u32 id);
extern ActorTargetResolvePlacementFound *field_record_find_matching_below(void *match, ActorTargetResolvePlacementQuery *query, s32 cursor);
extern s32 gate_id_block(int id);
extern u16 route_id_tens_digit(int id);
extern u16 gate_id_hundreds(int id);
extern s32 route_threshold_compare(s32 mode, s32 value, s32 threshold);
extern s32 route_gate_id_valid(int id);
extern ActorFindByIdObj* field_index_spawned_object(u32 id);
extern void player_object_draw(FieldActor* target);
extern void follower_place_beside_ship(FieldActor* target);
extern void actor_script_reset_finish(ActorMorphStepObject *target);
extern void points_to_rotation_checked(Vec3f *from, Vec3f *to, s32 *out);
extern s32 actor_angle_delta_unwind_step(ActorMorphStepObject *object, s32 axis);
extern int actor_angle_step_to_target(ScriptCmdTurnByDegreesSelf *self, int arg);
extern void actor_angle_turn_arm(ScriptCmdTurnByDegreesSelf *self, int value, int arg);
extern s32 actor_look_angles_clamp(FieldActor *self, Vec3f *direction);
extern u32 rotation_max_difference_steps(Vec3f *target, s32 *goal);
extern void angle_triple_set_steps(ActorMorphStepObject *target, s32 value);
extern s32 actor_step_angles_publish(ScriptTargetFacePlayerInner *inner, f32 value);
extern void angle_step_minimum(ScriptTargetFacePlayerInner *inner, void *target, u32 value, void *owner);
extern void actor_sync_collision_list(ScriptCmdPlaceFacingInner *inner);
extern ActorScriptStateCreateResource *ninja_tree_find_material_key(void *value, u32 mask);
extern void actor_angle_deltas_discard(ActorFadeProgressDownSelf *self);
extern void actor_snap_to_named_floor(ScriptCmdPlaceFacingInner *inner, u32 arg);
extern ScriptCmdCopyModelVectorVec *actor_chain_find_entry(ScriptCmdCopyModelVectorSelf *self, int index);
extern ScriptCmdCopyModelVectorVec *actor_chain_find_texture_name(ScriptCmdCopyModelVectorSelf *self, ScriptCmdCopyModelVectorVec *vec);
extern void *actor_chain_chunk_payload(void *inner, s32 index);
extern void *actor_chain_chunk_first_word(ScriptCmdInstallTextureSlotSelf *self, s32 index);
extern void frame_callbacks_remove(void (*callback)(void*));
extern void frame_callbacks_add(void (*callback)(void*));
extern void *model_chunk_skip_known_header(void *value);
extern void draw_context_pop(s32 value);
extern void debug_print_compiled_out(char *format, ...);
extern void words_copy_block(void *destination, const void *source, s32 size);
extern void *words_clear_block(void *destination, s32 size);
extern void arena_free_list0(void *resource);
extern void *arena_allocate_counted_list0(s32 heap, u32 size);
extern void model_draw_with_staged_command(int id, u32 payload);
extern void route_object_push_draw_context(FieldActor* target);
extern void actor_switch_motion(s32 motion, ScriptTargetFacePlayerInner *inner, f32 rate);
extern s16 script_slot_find_by_id(int id);
extern s32 script_object_queue_tag22(u32 identifier, s32 field_1C, s32 field_38, s32 field_3C, f32 first, f32 second, f32 third);
extern void script_task_destruct_detach(s32 index, FieldActor *actor);
extern void script_task_destruct(s32 index);
extern void script_task_destruct_by_id(u16 id);
extern f32 easing_ratio(f32 value, f32 duration, s32 mode);
extern void direction_to_rotation(Vec3f *delta, Vec3f *out);
extern void collision_list_unlink(void *resource);
extern void collision_sorted_node_insert(void *resource);
extern int ground_heights_below(int selector, ScriptCmdPlaceFacingGroundQuery *query, int count);
extern int ground_floor_position(float *vec, void *arg);
extern void *ground_probe_state_new(s32 first, s32 second, s32 third);
extern void texture_cache_release_list(void *resource, s32 mode);
extern void texture_cache_register_list(void *resource);
extern s32 fn_8025EF88(const char *left, const char *right);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern void render_matrix_copy_current_out(void* matrix);
extern void render_matrix_copy(s32 destination, void* source);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void render_texture_select_list(void* value);
extern void *memset(void *destination, int value, u32 size);

s32 script_target_face_player(FieldActor *self);
s32 script_cmd_tween_node_angles(ScriptCmdTweenNodeAnglesSelf *self, ScriptCmdTweenNodeAnglesArg *arg);
int script_cmd_set_state_word18(OwnerWithTarget *owner, SourceValue *source);
s32 script_cmd_move_part_timed(ScriptCmdMovePartTimedSelf *self, ScriptCmdMovePartTimedArg *arg);
s32 script_cmd_move_position_timed(ScriptCmdMovePositionTimedObject *object, ScriptCmdMovePositionTimedMotion *motion);
int actor_fade_progress_down(ActorFadeProgressDownSelf *self, ActorFadeProgressDownArg *arg);
int script_cmd_fade_value_up(ScriptCmdFadeValueUpSelf *self, ScriptCmdFadeValueUpArg *arg);
s32 script_cmd_fade_value_down(ScriptCmdTweenNodeAnglesSelf *self, ScriptCmdFadeValueDownArg *arg);
s32 script_cmd_install_texture_slot(ScriptCmdInstallTextureSlotSelf *self, ScriptCmdInstallTextureSlotArgs *args);
int script_cmd_wait_frames(void *unused, ScriptCmdWaitFramesState *state);
int script_cmd_turn_by_degrees(ScriptCmdTurnByDegreesSelf *self, ScriptCmdTurnByDegreesArg *arg);
int script_cmd_place_facing(ScriptCmdPlaceFacingSelf *self, ScriptCmdPlaceFacingArg *arg);
int script_cmd_place_rotation(ScriptCmdPlaceFacingSelf *self, ScriptCmdPlaceRotationArg *arg);
int script_cmd_copy_model_vector(ScriptCmdCopyModelVectorSelf *self, ScriptCmdCopyModelVectorArg *arg);
int script_cmd_set_entry_index(ScriptCmdCopyModelVectorSelf *self, ScriptCmdCopyModelVectorArg *arg);
int script_cmd_clear_flag80(struct ScriptCmdClearFlag80Struct *self);
int script_cmd_set_flag80_value(struct ScriptCmdClearFlag80Struct *self, struct ScriptCmdSetFlag80ValueStructArg *arg);
s32 actor_morph_step(ActorMorphStepObject *object);
s32 actor_script_state_copy_create(ActorScriptStateCopyCreateObject *object);
int script_cmd_nop(void);
void actor_fade_step(u8* owner);
void actor_target_resolve_placement(ActorTargetResolvePlacementOwner *owner);
s32 script_actor_step(FieldActor *object);
void script_handler_install(FieldActor *owner, s32 route, Callback callback);
void actor_script_state_free(FieldActor *owner);
s32 actor_script_state_create(ActorScriptStateCreateTask *task);
void *actor_script_target(FieldActor *root);
void* actor_find_by_id(u32 id);
u32 actor_has_script_target(FieldActor* root);
s32 actor_poll_sync_record(FieldActor* root);
s32 actor_placement_record_match(ActorPlacementRecordMatchRecord* lhs, ActorPlacementRecordMatchRecord* rhs);
void attachment_node_draw_hook(void* value);
void actor_draw_attachments(FieldActor* target, ActorDrawAttachmentsRoot* root);
void pose_link_end(PoseLinkEndRoot* root);

/* --- 0x8015C95C: script update: turn the target toward the player or align it with a ship --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its script
 * state (actor +0x1D8, 0x320 bytes) keep their retail layout, so the state slot, the
 * state's target (+0x08, another actor) and the target's field record slot (+0x1C8)
 * hold guest addresses (guest.h); the record (model_data.h) keeps its parameter list
 * (+0x10) as a guest address too, read through HOST(). player_actor stays a host
 * pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

s32 script_target_face_player(FieldActor *self)
{
    ScriptTargetFacePlayerOuter *outer;
    ScriptTargetFacePlayerInner *inner;
    ScriptTargetFacePlayerData *data;
    u32 value;
    Vec3f focus;
    Vec3f delta;
    Vec3f direction;
    Vec3f goal;
    Vec3f mine;

    outer = (ScriptTargetFacePlayerOuter *)HOST(self->node_1D8);
    inner = (ScriptTargetFacePlayerInner *)HOST(outer->inner_08);
    if (player_actor == (FieldActor *)self) {
        return 0;
    }
    switch (inner->state_168) {
    case 0:
        data = (ScriptTargetFacePlayerData *)HOST(((ScriptTargetFacePlayerChild *)HOST(inner->child_1C8))->data_10);
        outer->kind_1C = data->count_00 > 8 ? data->id_24 : 0;
        actor_switch_motion(inner->motion_172, inner, inner->rate_190);
        switch (outer->kind_1C) {
        case 0xA:
            if (player_actor == 0) {
                angle_step_minimum(inner, &inner->target_44, 1, &outer->value_20);
            } else {
                focus.x = player_actor->position.x;
                focus.y = inner->position_38.y;
                focus.z = player_actor->position.z;
                points_to_rotation_checked(&inner->position_38, &focus, &inner->goal_110);
                value = rotation_max_difference_steps(&inner->target_44, &inner->goal_110);
                angle_step_minimum(inner, &inner->goal_110, value, &outer->value_20);
                outer->flags_00 |= 4;
            }
            break;
        case 0xB:
            actor_node_pose_sample_at(player_actor, 0, &goal.x, 0, 0, 0, 1);
            actor_node_pose_sample_at(inner, 0, &mine.x, 0, 0, 0, 1);
            outer->flags_00 |= 4;
            delta.x = goal.x - mine.x;
            delta.y = goal.y - mine.y;
            delta.z = goal.z - mine.z;
            direction_to_rotation(&delta, &direction);
            if (actor_look_angles_clamp(self, &direction) == 0) {
                debug_print_compiled_out(script_target_face_player_message, self->id_17A);
            }
            script_object_queue_tag22(self->id_17A, 0, 3, 0xA, 0.005493164f * (f32)inner->goal_110, 0.005493164f * (f32)inner->goal_114, 0.005493164f * (f32)inner->goal_118);
            return 0;
        case 0xC:
        default:
            return 0;
        }
        inner->state_168 = 1;
    case 1:
        switch (outer->kind_1C) {
        case 0xA:
            return actor_step_angles_publish(inner, outer->value_20) == 0;
        case 0xc:
        case 0xd:
        default:
            return 0;
        }
    default:
        return 1;
    }
}

/* Port: the scene is told before a script writes three words of a character's model (a node's
 * angles or scale, a texture's name record): the character was drawn before, perhaps not yet
 * (decision 0054). */
static void model_words_edit(void *words) {
    if (skies_scene_live != 0) {
        skies_scene_edit(words, 12);
    }
}

/* --- 0x8015CC20: script command: tween a model node's angles --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its script state (actor +0x1D8, 0x320
 * bytes) keep their retail layout, so the state slot and the state's target (+0x08,
 * another actor) hold guest addresses (guest.h), read through HOST(). The node
 * (actor_node_pose_sample_at) is a Ninja object of the model file, which keeps its retail layout
 * (ninja_tree_find_material_key, collision_list_build_attach): its child link (+0x2C) is a guest address, read through
 * HOST(). The command's object keeps the host view the decomp declares.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Without a node it returns 0 (modes below 1000 use the node's child). State 0 sets
 * the angles at once for one step (and, for mode 0, the state's mirror at +0x60),
 * else captures the start, turns the goal into a delta and moves to state 1, which
 * eases from start to start + delta (easing_ratio) over the steps, returning 0 at the
 * end and 1 while running.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
s32 script_cmd_tween_node_angles(ScriptCmdTweenNodeAnglesSelf *self, ScriptCmdTweenNodeAnglesArg *arg)
{
    ScriptCmdTweenNodeAnglesOuter *outer;
    ScriptCmdTweenNodeAnglesInner *inner;
    ScriptCmdTweenNodeAnglesTarget *target;
    f32 t;
    f32 dx;
    f32 dy;
    f32 dz;

    outer = (ScriptCmdTweenNodeAnglesOuter *)HOST(self->outer_1D8);
    inner = (ScriptCmdTweenNodeAnglesInner *)HOST(outer->inner_08);
    target = actor_node_pose_sample_at(inner, arg->mode_1C, 0, 0, 0, 0, 0);
    if (target == 0) {
        return 0;
    }
    if (arg->mode_1C < 1000) {
        target = (ScriptCmdTweenNodeAnglesTarget *)HOST(target->child_2C);
    }
    model_words_edit(&target->x_14);
    switch (inner->state_168) {
    case 0:
        if (arg->count_3C <= 1) {
            target->x_14 = 182.04445f * arg->dx_20;
            target->y_18 = 182.04445f * arg->dy_24;
            target->z_1C = 182.04445f * arg->dz_28;
            if (arg->mode_1C == 0) {
                outer->x_60 = 182.04445f * arg->dx_20;
                outer->y_64 = 182.04445f * arg->dy_24;
                outer->z_68 = 182.04445f * arg->dz_28;
            }
            return 0;
        }
        arg->sx_2C = 0.005493164f * (f32)target->x_14;
        arg->sy_30 = 0.005493164f * (f32)target->y_18;
        arg->sz_34 = 0.005493164f * (f32)target->z_1C;
        dx = arg->dx_20 - arg->sx_2C;
        dy = arg->dy_24 - arg->sy_30;
        dz = arg->dz_28 - arg->sz_34;
        arg->dx_20 = dx;
        arg->dy_24 = dy;
        arg->dz_28 = dz;
        arg->step_40 = 0;
        inner->state_168 = 1;
    case 1:
        if (++arg->step_40 == arg->count_3C) {
            target->x_14 = 182.04445f * (arg->sx_2C + arg->dx_20);
            target->y_18 = 182.04445f * (arg->sy_30 + arg->dy_24);
            target->z_1C = 182.04445f * (arg->sz_34 + arg->dz_28);
            if (arg->mode_1C == 0) {
                outer->x_60 = target->x_14;
                outer->y_64 = target->y_18;
                outer->z_68 = target->z_1C;
            }
            return 0;
        }
        t = easing_ratio((f32)arg->step_40, (f32)arg->count_3C, arg->ease_38);
        target->x_14 = 182.04445f * (arg->dx_20 * t + arg->sx_2C);
        target->y_18 = 182.04445f * (arg->dy_24 * t + arg->sy_30);
        target->z_1C = 182.04445f * (arg->dz_28 * t + arg->sz_34);
        if (arg->mode_1C == 0) {
            outer->x_60 = target->x_14;
            outer->y_64 = target->y_18;
            outer->z_68 = target->z_1C;
        }
        break;
    }
    return 1;
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x8015CF8C: actor script command: store a halfword in the script link (0x2A) --- */

/*
 * Script command 0x2A (actor_message_table): stores the argument's low halfword in
 * the script state's +0x18. Finishes at once.
 */
/*
 * script_cmd_set_state_word18: actor script command: store a halfword in the script link (0x2A).
 *
 * Game: stores the argument's low halfword at script link +0x18.
 * In: actor (its script link at +0x1D8), message (the command record of the actor message table
 *   actor_message_table).
 * Out: 1 while the command is still running, 0 when it has finished.
 * Side effects: writes the link.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int script_cmd_set_state_word18(OwnerWithTarget *owner, SourceValue *source) {
    /* owner->target is the script state (+0x1D8), not the state's target. */
    *(u16 *)((char *)((void *)skies_host_address(owner->target)) + 0x18) = source->value;
    return 0;
}

/* --- 0x8015CFA0: actor script command: move a part to a point over N frames --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * script_cmd_move_part_timed: actor script command: move a part to a point over N frames.
 *
 * Game: first call: resolves the numbered part (actor_node_pose_sample_at) and turns the target into a per-frame
 *   step, distance / frames (at least 1 frame); then adds the step to the part's position (+0x20)
 *   each frame.
 * In: actor (its script link at +0x1D8), message (the command record of the actor message table
 *   actor_message_table).
 * Out: 1 while the command is still running, 0 when it has finished.
 * Side effects: moves the part; rewrites the message's vector as the step.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_move_part_timed(ScriptCmdMovePartTimedSelf *self, ScriptCmdMovePartTimedArg *arg) {
    ScriptCmdTweenNodeAnglesInner *inner = ((ScriptCmdTweenNodeAnglesInner *)skies_host_address(((ScriptCmdMovePartTimedOuter *)skies_host_address(self->outer_1D8))->inner_08));
    ScriptCmdMovePartTimedParts *parts;
    f32 delta[3];
    s32 i;
    f32 scale;
    f32 x;
    f32 z;
    f32 vz;
    f32 y;
    f32 vx;
    f32 vy;

    switch (inner->state_168) {
    case 0:
        if (arg->count_28 < 1) {
            arg->count_28 = 1;
        }
        parts = ((ScriptCmdMovePartTimedParts * (*)(ScriptCmdTweenNodeAnglesInner *, s32, void *, s32, void *, void *, u32))actor_node_pose_sample_at)(inner, arg->part_1A, 0, 0, 0, 0, 1);
        arg->parts_2C = parts;
        if (parts == 0) {
            debug_print_compiled_out(script_cmd_move_part_timed_message, self->id_17A);
            return 0;
        }
        /* setup reuses the case-1 locals: x/vz hold the target's y/z */
        x = arg->step_1C.y;
        vz = arg->step_1C.z;
        y = parts->position_20.y;
        z = parts->position_20.z;
        delta[0] = arg->step_1C.x - parts->position_20.x;
        delta[1] = x - y;
        delta[2] = vz - z;
        scale = 1.0f / (f32)arg->count_28;
        for (i = 0; i < 3; i++) {
            f32 d = delta[i];
            (&arg->step_1C.x)[i] = d * scale;
        }
        inner->state_168 = 1;
    case 1:
        parts = arg->parts_2C;
        x = parts->position_20.x;
        y = parts->position_20.y;
        z = parts->position_20.z;
        vx = arg->step_1C.x;
        vy = arg->step_1C.y;
        vz = arg->step_1C.z;
        model_words_edit(&parts->position_20);
        parts->position_20.z = z + vz;
        parts->position_20.y = y + vy;
        parts->position_20.x = x + vx;
        if (arg->count_28 <= 1) {
            return 0;
        }
        arg->count_28--;
        break;
    default:
        break;
    }
    return 1;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8015D124: actor script command: move the actor to a point over N steps --- */

/*
 * script_cmd_move_position_timed: actor script command: move the actor to a point over N steps.
 *
 * Game: with one step or fewer, copies the target to the state's position (+0x50..+0x58) at once;
 *   otherwise turns the target into a per-step delta and adds it each frame until the steps run
 *   out.
 * In: actor (its script link at +0x1D8), message (the command record of the actor message table
 *   actor_message_table).
 * Out: 1 while the command is still running, 0 when it has finished.
 * Side effects: moves the position; rewrites the message's vector as the step.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_move_position_timed(ScriptCmdMovePositionTimedObject *object, ScriptCmdMovePositionTimedMotion *motion)
{
    ScriptCmdMovePositionTimedData *data = ((ScriptCmdMovePositionTimedData *)skies_host_address(((ScriptCmdMovePositionTimedContext *)skies_host_address(object->context_1D8))->data_08));
    f32 scale;
    f32 x;
    f32 y;
    f32 z;
    f32 vx;
    f32 vy;
    f32 vz;

    switch (data->phase_168) {
    case 0:
        if (motion->steps_28 <= 1) {
            x = motion->x_1C;
            y = motion->y_20;
            z = motion->z_24;
            data->z_58 = z;
            data->y_54 = y;
            data->x_50 = x;
            return 0;
        }
        x = motion->x_1C - data->x_50;
        y = motion->y_20 - data->y_54;
        z = motion->z_24 - data->z_58;
        scale = 1.0f / (f32)motion->steps_28;
        motion->x_1C = x * scale;
        motion->y_20 = y * scale;
        motion->z_24 = z * scale;
        data->phase_168 = 1;
    case 1:
        x = data->x_50;
        y = data->y_54;
        z = data->z_58;
        vx = motion->x_1C;
        vy = motion->y_20;
        vz = motion->z_24;
        data->z_58 = z + vz;
        data->y_54 = y + vy;
        data->x_50 = x + vx;
        if (motion->steps_28 <= 1) {
            return 0;
        }
        motion->steps_28--;
        break;
    }
    return 1;
}

/* --- 0x8015D234: fade an actor's progress value down to -1 --- */

/*
 * actor_fade_progress_down: fade an actor's progress value down to -1.
 *
 * Game: with a duration of 0 sets the progress to -1 at once; otherwise lowers it by 1 / duration
 *   a frame until it reaches -1. Either way frees the state's collision resource (collision_list_unlink)
 *   and sets link flag 8. script_cmd_fade_value_up and _down call it.
 * In: actor (its script link at +0x1D8), message (the command record of the actor message table
 *   actor_message_table).
 * Out: 1 while the command is still running, 0 when it has finished.
 * Side effects: writes the state and link; discards the pending angle deltas
 *   (actor_angle_deltas_discard) on the first call.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int actor_fade_progress_down(ActorFadeProgressDownSelf *self, ActorFadeProgressDownArg *arg) {
    ActorFadeProgressDownOuter *outer = ((ActorFadeProgressDownOuter *)skies_host_address(self->outer));
    ActorFadeProgressDownInner *inner = ((ActorFadeProgressDownInner *)skies_host_address(outer->inner));
    float amount;
    float limit;

    if (arg->duration == 0) {
        inner->progress = -1.0f;
        outer->flags |= 8;
        collision_list_unlink(((void *)skies_host_address(inner->resource)));
        inner->resource = 0;
        return 0;
    }

    switch (inner->state) {
    case 0:
        actor_angle_deltas_discard(self);
        collision_list_unlink(((void *)skies_host_address(inner->resource)));
        inner->resource = 0;
        outer->flags |= 8;
        inner->state = 1;
    case 1:
        limit = -1.0f;
        amount = 1.0f / arg->duration;
        inner->progress -= amount;
        if (inner->progress < limit) {
            inner->progress = limit;
            return 0;
        }
        break;
    default:
        break;
    }
    return 1;
}

/* --- 0x8015D340: script command: fade the target's value up to zero, attaching the actor's volume list --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and
 * its script state (actor +0x1D8, 0x320 bytes) keep their retail layout, so the state
 * slot, the state's target (+0x08, another actor) and both actors' volume list slots
 * (+0x1BC) hold guest addresses (guest.h); the list is inserted into the sorted node list
 * (collision_sorted_node_insert) through its host pointer and copied to the target as the guest address it is.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * A zero-duration request snaps the value to zero and clears state flags 0x8 and
 * 0x100. Otherwise state 0 resets the counters (actor_angle_deltas_discard), gives the target the
 * actor's volume list when it has none, clears flag 0x8 and moves to state 1, which
 * steps the value up by 1/duration, clamping at zero (0 when done, else 1).
 *
 * The source writes 1.0f for the snap and the clamp, but retail loads lbl_8034AA48
 * (0.0) for both: the value runs from -1 (hidden, actor_fade_progress_down) up to 0 (shown). A
 * matching build never compares a literal's value, only the label it is loaded from
 * (the same class as the `retail-literal` transform rule).
 */

int script_cmd_fade_value_up(ScriptCmdFadeValueUpSelf *self, ScriptCmdFadeValueUpArg *arg) {
    ScriptCmdFadeValueUpOuter *outer = (ScriptCmdFadeValueUpOuter *)HOST(self->outer_1D8);
    ScriptCmdFadeValueUpInner *inner = (ScriptCmdFadeValueUpInner *)HOST(outer->inner_008);
    float limit;
    float amount;

    if (arg->duration_01C == 0) {
        inner->progress_01C = 0.0f; /* skies: retail snaps to lbl_8034AA48 (0.0), not 1.0 */
        outer->flags_000 = outer->flags_000 & 0xFFFFFFF7;
        outer->flags_000 = outer->flags_000 & 0xFFFFFEFF;
        return 0;
    }

    switch (inner->state_168) {
    case 0:
        actor_angle_deltas_discard(self);
        if (inner->resource_1BC == 0) {
            collision_sorted_node_insert(HOST(self->resource_1BC));
            inner->resource_1BC = self->resource_1BC;
        }
        outer->flags_000 = outer->flags_000 & 0xFFFFFFF7;
        inner->state_168 = 1;
    case 1:
        amount = 1.0f / arg->duration_01C;
        limit = 0.0f; /* skies: retail clamps at lbl_8034AA48 (0.0), not 1.0 */
        inner->progress_01C += amount;
        if (inner->progress_01C >= limit) {
            inner->progress_01C = limit;
            return 0;
        }
    default:
        return 1;
    }
}

/* --- 0x8015D464: script command: fade the target's value down to minus one and unlink its volume list --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its
 * script state (actor +0x1D8, 0x320 bytes) keep their retail layout, so the state
 * slot, the state's target (+0x08, another actor) and the target's volume list slot
 * (+0x1BC) hold guest addresses (guest.h), read through HOST(); the list is removed from
 * the sorted node list (collision_list_unlink) through its host pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Marks the state with flag 0x100; a zero-frame request snaps the value to minus
 * one and completes. Otherwise state 0 resets the counters (actor_angle_deltas_discard), unlinks and clears
 * the volume list and moves to state 1, which steps the value down by 1/frames,
 * clamping at minus one (0 when done, else 1).
 *
 * The source writes 0.0f for the snap and the clamp, but retail loads lbl_8034AA44
 * (-1.0) for both, the hidden end of the -1..0 range actor_fade_progress_down and script_cmd_fade_value_up use.
 */

s32 script_cmd_fade_value_down(ScriptCmdTweenNodeAnglesSelf *self, ScriptCmdFadeValueDownArg *arg)
{
    ScriptCmdFadeValueUpOuter *outer = (ScriptCmdFadeValueUpOuter *)HOST(self->outer_1D8);
    ScriptCmdFadeValueDownInner *inner = (ScriptCmdFadeValueDownInner *)HOST(outer->inner_008);
    f32 amount;
    f32 limit;

    outer->flags_000 |= 0x100;
    if (arg->frames_01C == 0) {
        inner->value_01C = -1.0f; /* skies: retail snaps to lbl_8034AA44 (-1.0), not 0.0 */
        return 0;
    }

    switch (inner->state_168) {
    case 0:
        actor_angle_deltas_discard(self);
        collision_list_unlink(HOST(inner->resource_1BC));
        inner->resource_1BC = 0;
        inner->state_168 = 1;
    case 1:
        limit = -1.0f; /* skies: retail clamps at lbl_8034AA44 (-1.0), not 0.0 */
        amount = 1.0f / arg->frames_01C;
        inner->value_01C -= amount;
        if (inner->value_01C < limit) {
            inner->value_01C = limit;
            return 0;
        }
    default:
        return 1;
    }
}

/* --- 0x8015D54C: actor script command: install a texture resource in one of three slots --- */

/*
 * script_cmd_install_texture_slot: actor script command: install a texture resource in one of three slots.
 *
 * Game: by the message's slot (0, 1, 2) takes the numbered chunk of the actor's chain, registers
 *   its texture list and stores resource, request and an "active" word in the link (slot 0:
 *   +0x124, +0x128, +0xE0; slot 1: +0x170, +0x174, +0x12C; slot 2: +0xD8, +0xDC, +0x94). Chunk 0
 *   clears the slot's active word.
 * In: actor (its script link at +0x1D8), message (the command record of the actor message table
 *   actor_message_table).
 * Out: 1 while the command is still running, 0 when it has finished.
 * Side effects: registers textures; writes the link. Always answers 0.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_install_texture_slot(ScriptCmdInstallTextureSlotSelf *self, ScriptCmdInstallTextureSlotArgs *args)
{
    ScriptCmdInstallTextureSlotContext *context = ((ScriptCmdInstallTextureSlotContext *)skies_host_address(self->context_1D8));
    void *inner = ((void *)skies_host_address(context->inner_008));
    void *request = actor_chain_chunk_first_word(self, args->index_020);

    if (request == 0) {
        debug_print_compiled_out(script_cmd_install_texture_slot_message, self->id_17A);
        return 0;
    }

    switch (args->state_01C) {
    case 0:
        if (args->index_020 == 0) {
            context->active_0E0 = 0;
            break;
        }
        context->resource_124 = skies_guest_address(actor_chain_chunk_payload(inner, args->index_020));
        texture_cache_register_list(((void *)skies_host_address(context->resource_124)));
        context->request_128 = skies_guest_address(request);
        context->active_0E0 = 1;
        break;
    case 1:
        if (args->index_020 == 0) {
            context->active_12C = 0;
            break;
        }
        context->resource_170 = skies_guest_address(actor_chain_chunk_payload(inner, args->index_020));
        texture_cache_register_list(((void *)skies_host_address(context->resource_170)));
        context->request_174 = skies_guest_address(request);
        context->active_12C = 1;
        break;
    case 2:
        if (args->index_020 == 0) {
            context->active_094 = 0;
            break;
        }
        context->resource_0D8 = skies_guest_address(actor_chain_chunk_payload(inner, args->index_020));
        texture_cache_register_list(((void *)skies_host_address(context->resource_0D8)));
        context->request_0DC = skies_guest_address(request);
        context->active_094 = 1;
        break;
    }

    return 0;
}

/* --- 0x8015D688: actor script command: wait N frames (0x1C) --- */

/*
 * Script command 0x1C (actor_message_table): waits; decrements the count and
 * returns 1 (keep running) until it reaches zero.
 */
/*
 * script_cmd_wait_frames: actor script command: wait N frames (0x1C).
 *
 * Game: decrements the message's count and answers 1 until it reaches 0.
 * In: actor (its script link at +0x1D8), message (the command record of the actor message table
 *   actor_message_table).
 * Out: 1 while the command is still running, 0 when it has finished.
 * Side effects: writes the count.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int script_cmd_wait_frames(void *unused, ScriptCmdWaitFramesState *state) {
    int count = state->count - 1;
    int negated = -count;

    state->count = count;
    return (unsigned int)(negated | count) >> 31;
}

/* --- 0x8015D6A4: actor script command: turn by an angle in degrees (8) --- */

/*
 * Script command 8 (actor_message_table): turns the target by `arg` degrees on
 * angle channel 1 and returns 1 until the step completes.
 */
/*
 * script_cmd_turn_by_degrees: actor script command: turn by an angle in degrees (8).
 *
 * Game: converts the degrees to angle units (65536/360), arms the turn on channel 1
 *   (actor_angle_turn_arm) and steps it each frame (actor_angle_step_to_target) until it arrives.
 * In: actor (its script link at +0x1D8), message (the command record of the actor message table
 *   actor_message_table).
 * Out: 1 while the command is still running, 0 when it has finished.
 * Side effects: turns the actor.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int script_cmd_turn_by_degrees(ScriptCmdTurnByDegreesSelf *self, ScriptCmdTurnByDegreesArg *arg) {
    ScriptCmdTurnByDegreesOuter *outer = ((ScriptCmdTurnByDegreesOuter *)skies_host_address(self->outer));
    ScriptCmdTurnByDegreesInner *inner = ((ScriptCmdTurnByDegreesInner *)skies_host_address(outer->inner));
    int value;

    switch (inner->state) {
    case 0:
        /* lbl_8034AA30 = 65536/360: degrees to angle units. */
        value = 182.04445f * arg->value;
        if (inner->unkE4 != 0) {
            actor_angle_turn_arm(self, value, 1);
        }
        outer->counter += value;
        inner->state = 1;
    /* Case 0 falls through: phase 1 steps the angle. */
    case 1:
        return actor_angle_step_to_target(self, 1) == 0;
    default:
        return 0;
    }
}

/* --- 0x8015D768: script command 5: place the target and face it toward a point --- */

/*
 * Departure from the decomp: the
 * actor (a 0x270-byte payload) and its script state (actor +0x1D8, 0x320 bytes) keep
 * their retail layout, so the actor's state slot, the state's target (+0x08, another
 * actor) and the target's collision slot (+0x1B8, a ground_probe_state_new pool node) hold guest
 * addresses (guest.h), read through HOST().
 * The ground query (ground_heights_below) is a 0x18-byte result that ground_floor_in_pool fills up to
 * +0x16 (selectors at +0x12, +0x14, +0x16); the decomp's local stopped at 0x14 bytes,
 * so the host stored selectors past it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

/*
 * Script command 5 (actor_message_table): places the target (FLT_MAX keeps x/z,
 * FLT_MIN snaps y to the ground), then faces it toward the message point.
 */
int script_cmd_place_facing(ScriptCmdPlaceFacingSelf *self, ScriptCmdPlaceFacingArg *arg) {
    ScriptCmdPlaceFacingOuter *outer = (ScriptCmdPlaceFacingOuter *)HOST(self->outer);
    ScriptCmdPlaceFacingInner *inner = (ScriptCmdPlaceFacingInner *)HOST(outer->inner);
    float oldY;
    float value;
    ScriptCmdPlaceFacingGroundQuery groundQuery;
    Vec3f delta;

    if (3.4028235e38f != arg->x) {
        inner->x = arg->x;
    }
    if (3.4028235e38f != arg->y) {
        inner->y = arg->y;
    }
    if (3.4028235e38f != arg->z) {
        inner->z = arg->z;
    }

    /* A FLT_MIN y has already been stored above, so oldY is the sentinel. */
    oldY = inner->y;
    if (1.1754944e-38f == arg->y) {
        if (inner->unk1B8 != 0) {
            if (ground_floor_position(&inner->x, HOST(inner->unk1B8)) == 0) {
                inner->y = oldY;
            }
        } else {
            groundQuery.vec.x = inner->x;
            groundQuery.vec.y = oldY;
            groundQuery.vec.z = inner->z;
            if (ground_heights_below(0xFFFF, &groundQuery, 1) != 0) {
                if (groundQuery.valid != 0) {
                    value = groundQuery.value;
                } else {
                    value = oldY;
                }
                inner->y = value;
            }
        }
    } else {
        inner->y = arg->y;
    }

    if (arg->unk34 != 0x7FFFFFFF) {
        actor_snap_to_named_floor(inner, arg->unk34);
    }

    /* A FLT_MIN target y keeps the direction level (0.0). */
    delta.x = arg->targetX - inner->x;
    if (1.1754944e-38f == arg->targetY) {
        value = 0.0f;
    } else {
        value = arg->targetY - inner->y;
    }
    delta.y = value;
    delta.z = arg->targetZ - inner->z;
    direction_to_rotation(&delta, &inner->delta);
    actor_sync_collision_list(inner);

    self->prevX = self->x;
    self->prevY = self->y;
    self->prevZ = self->z;
    return 0;
}

/* --- 0x8015D910: script command 4: place the target and set its rotation --- */

/*
 * Departure from the decomp: the
 * actor (a 0x270-byte payload) and its script state (actor +0x1D8, 0x320 bytes) keep
 * their retail layout, so the actor's state slot, the state's target (+0x08, another
 * actor) and the target's collision slot (+0x1B8, a ground_probe_state_new pool node) hold guest
 * addresses (guest.h), read through HOST().
 * The ground query (ground_heights_below) is a 0x18-byte result that ground_floor_in_pool fills up to
 * +0x16 (selectors at +0x12, +0x14, +0x16); the decomp's local stopped at 0x14 bytes,
 * so the host stored selectors past it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

/*
 * Script command 4 (actor_message_table): places the target (FLT_MAX keeps x/z,
 * FLT_MIN snaps y to the ground) and sets its rotation from degrees.
 */
int script_cmd_place_rotation(ScriptCmdPlaceFacingSelf *self, ScriptCmdPlaceRotationArg *arg) {
    ScriptCmdPlaceFacingOuter *outer = (ScriptCmdPlaceFacingOuter *)HOST(self->outer);
    ScriptCmdPlaceRotationInner *inner = (ScriptCmdPlaceRotationInner *)HOST(outer->inner);
    float oldY;
    float value;
    ScriptCmdPlaceFacingGroundQuery groundQuery;

    if (arg->unk34 != 0x7FFFFFFF) {
        actor_snap_to_named_floor(inner, arg->unk34);
    }

    if (3.4028235e38f != arg->x) {
        inner->x = arg->x;
    }

    oldY = inner->y;
    if (1.1754944e-38f == arg->y) {
        if (inner->unk1B8 != 0) {
            if (ground_floor_position(&inner->x, HOST(inner->unk1B8)) == 0) {
                inner->y = oldY;
            }
        } else {
            groundQuery.vec.x = inner->x;
            groundQuery.vec.y = oldY;
            groundQuery.vec.z = inner->z;
            if (ground_heights_below(0xFFFF, &groundQuery, 1) != 0) {
                if (groundQuery.valid != 0) {
                    value = groundQuery.value;
                } else {
                    value = oldY;
                }
                inner->y = value;
            }
        }
    } else {
        inner->y = arg->y;
    }

    if (3.4028235e38f != arg->z) {
        inner->z = arg->z;
    }
    /* Degrees to 65536-per-turn units (lbl_8034AA30 = 182.044). */
    if (3.4028235e38f != arg->rotX) {
        inner->rotX = 182.04445f * arg->rotX;
    }
    if (3.4028235e38f != arg->rotY) {
        inner->rotY = 182.04445f * arg->rotY;
    }
    if (3.4028235e38f != arg->rotZ) {
        inner->rotZ = 182.04445f * arg->rotZ;
    }
    actor_sync_collision_list(inner);

    self->prevX = self->x;
    self->prevY = self->y;
    self->prevZ = self->z;
    return 0;
}

/* --- 0x8015DACC: script command 3: copy a model vector entry into the state's named entry --- */

#define FIRST_ENTRY(self) ((ScriptCmdCopyModelVectorVec *)HOST(((ScriptCmdCopyModelVectorVecOwnerInner *)HOST( \
    ((ScriptCmdCopyModelVectorVecOwner *)HOST((self)->vecOwner))->inner))->vec))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its script
 * state (actor +0x1D8, 0x320 bytes) keep their retail layout, so the state slot, the
 * state's target (+0x08), its current entry (+0x6C) and its cached named entry (+0x74)
 * hold guest addresses (guest.h); so do the actor's field record slot (+0x1C8), the
 * record's texture list (+0x20) and the list's entries word (texture_cache_register_list's retail
 * {entries, count} list of 12-byte records). Entries come back from actor_chain_find_entry and
 * actor_chain_find_texture_name as host pointers and are stored as guest addresses; actor_chain_find_texture_name reads the
 * name word of the first entry it is given.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

/* The first entry of the actor's record texture list. */

/*
 * script_cmd_copy_model_vector: script command 3 (actor_message_table): sets a character's facial expression.
 *
 * Game: how event scenes change a face. A face is one painted texture (eyes and mouth in
 *   it, tkCCCVVV for party member CCC, docs/game/faces.md); the scene's model file lists
 *   the expressions it uses, and this copies one of them over the face entry of the actor's
 *   texture list, so the next draw shows it. Scripts run it once per line, on the line's
 *   first frame; nothing changes while the text types (--lip-sync adds that).
 * In: self, the actor (script state +0x1D8, field record +0x1C8); arg->index, the entry of
 *   the record's texture list (+0x20) to show, 0 for the list's first entry. Reads the
 *   state's cached face entry (+0x74).
 * Out: 0, so the command finishes at once.
 * Side effects: on first use finds the face entry, the actor's texture-list entry whose
 *   name is a prefix of the first expression's (actor_chain_find_texture_name), and caches it at +0x74;
 *   copies the 12-byte name record (name, flags, cache record) over it; keeps the source
 *   entry at +0x6C. Port addition: with --lip-sync, reports the face now shown and the
 *   actor's expression list to lip sync's learn mode (skies_lip_sync_expression).
 * Confirmed: an lldb watchpoint on Alfonso's face entry in the opening route (Alfonso's
 *   room, port frames 3,500 to 16,600) stopped here, and a trace showed Vyse's face go
 *   tk000000 -> tk000192 -> tk000183, the change at frame 16,329 one frame after his line
 *   began; Dolphin shows the same faces (lip sync survey, 2026-11-15, docs/lip-sync.md).
 */
/* --lip-sync's learn mode (src/features/dialogue/lip_sync.c, docs/lip-sync.md): a port
 * addition. */
extern int skies_lip_sync_enabled;
extern void skies_lip_sync_expression(const void *entries, unsigned int count, const void *face);

static void lip_sync_expression(ScriptCmdCopyModelVectorSelf *self, GuestPtr face)
{
    ScriptCmdCopyModelVectorVecOwnerInner *list = (ScriptCmdCopyModelVectorVecOwnerInner *)HOST(
        ((ScriptCmdCopyModelVectorVecOwner *)HOST(self->vecOwner))->inner);
    skies_lip_sync_expression(HOST(list->vec), list->count, HOST(face));
}

int script_cmd_copy_model_vector(ScriptCmdCopyModelVectorSelf *self, ScriptCmdCopyModelVectorArg *arg) {
    ScriptCmdCopyModelVectorInner *inner = (ScriptCmdCopyModelVectorInner *)HOST(self->inner);
    int index = arg->index;
    ScriptCmdCopyModelVectorVec *vec;

    if (inner->unk8 == 0) {
        return 0;
    }

    if (actor_chain_find_entry(self, index) == 0) {
        return 0;
    }

    if (inner->unk74 == 0) {
        inner->unk74 = GUEST(actor_chain_find_texture_name(self, FIRST_ENTRY(self)));
    }

    if (index == 0) {
        vec = (ScriptCmdCopyModelVectorVec *)HOST(inner->unk74);
        if (vec != 0) {
            model_words_edit(vec);
            *vec = *FIRST_ENTRY(self);
            if (skies_lip_sync_enabled) {
                lip_sync_expression(self, inner->unk74); /* skies: --lip-sync learn= */
            }
        }
        return 0;
    }

    if (inner->unk74 != 0) {
        inner->unk6C = GUEST(actor_chain_find_entry(self, index));
        vec = (ScriptCmdCopyModelVectorVec *)HOST(inner->unk6C);
        if (vec != 0) {
            model_words_edit(HOST(inner->unk74));
            *(ScriptCmdCopyModelVectorVec *)HOST(inner->unk74) = *vec;
            if (skies_lip_sync_enabled) {
                lip_sync_expression(self, inner->unk74); /* skies: --lip-sync learn= */
            }
        }
    }

    return 0;
}

/* --- 0x8015DBE4: script command 0x2D: set the state's entry index and seed its inline entry --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its
 * script state (actor +0x1D8, 0x320 bytes) keep their retail layout, so the state slot,
 * the actor's field record slot (+0x1C8), the record's texture list (+0x20) and the
 * list's entries word (texture_cache_register_list's retail {entries, count} list) hold guest
 * addresses (guest.h), read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

/*
 * Script command 0x2D (actor_message_table): sets the state's entry index (+0x1E)
 * and seeds the inline entry copy at +0x78 when it is still empty.
 */
int script_cmd_set_entry_index(ScriptCmdCopyModelVectorSelf *self, ScriptCmdCopyModelVectorArg *arg) {
    ScriptCmdSetEntryIndexInner *inner = (ScriptCmdSetEntryIndexInner *)HOST(self->inner);
    ScriptCmdSetEntryIndexVec *vec;

    inner->index = arg->index;
    if (inner->vec.x == 0) {
        vec = actor_chain_find_texture_name(self, (ScriptCmdSetEntryIndexVec *)HOST(((ScriptCmdCopyModelVectorVecOwnerInner *)HOST(
            ((ScriptCmdCopyModelVectorVecOwner *)HOST(self->vecOwner))->inner))->vec));
        if (vec != 0) {
            inner->vec = *vec;
        }
    }
    return 0;
}

/* --- 0x8015DC54: actor script command: clear link flag 0x80 (0x2C) --- */

/*
 * Script command 0x2C (actor_message_table): clears state flag 0x80.
 */
/*
 * script_cmd_clear_flag80: actor script command: clear link flag 0x80 (0x2C).
 *
 * Game: clears bit 0x80 of the script link's flags.
 * In: actor (its script link at +0x1D8), message (the command record of the actor message table
 *   actor_message_table).
 * Out: 1 while the command is still running, 0 when it has finished.
 * Side effects: writes the link. Always answers 0.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int script_cmd_clear_flag80(struct ScriptCmdClearFlag80Struct *self) {
    struct ScriptCmdClearFlag80StructInner *inner = ((struct ScriptCmdClearFlag80StructInner *)skies_host_address(self->inner));
    int result = 0;

    inner->flags &= ~0x80;
    return result;
}

/* --- 0x8015DC6C: actor script command: set link flag 0x80 and a float (0x2B) --- */

/*
 * Script command 0x2B (actor_message_table): sets state flag 0x80 and stores the
 * argument float at +0x19C.
 */
/*
 * script_cmd_set_flag80_value: actor script command: set link flag 0x80 and a float (0x2B).
 *
 * Game: sets bit 0x80 of the script link's flags and stores the argument float at +0x19C.
 * In: actor (its script link at +0x1D8), message (the command record of the actor message table
 *   actor_message_table).
 * Out: 1 while the command is still running, 0 when it has finished.
 * Side effects: writes the link. Always answers 0.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int script_cmd_set_flag80_value(struct ScriptCmdClearFlag80Struct *self, struct ScriptCmdSetFlag80ValueStructArg *arg) {
    struct ScriptCmdSetFlag80ValueStructInner *inner = ((struct ScriptCmdSetFlag80ValueStructInner *)skies_host_address(self->inner));
    int result = 0;

    inner->flags |= 0x80;
    inner->value = arg->value;
    return result;
}

/* --- 0x8015DC8C: step an actor's morph into its script target --- */

#define TABLE(object) ((ActorMorphStepTable *)HOST(((ActorMorphStepModel *)HOST((object)->model_1C8))->table_20))

#define ENTRIES(table) ((ActorMorphStepEntry *)HOST((table)->entries_00))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its script state (actor +0x1D8, 0x320
 * bytes) keep their retail layout, so the actor's collision (+0x1B8), render (+0x1BC),
 * field record (+0x1C8) and state (+0x1D8) slots, and the state's task (+0x04), target
 * (+0x08, another actor), named entry (+0x74), first resource (+0x84) and slot-47 hook
 * (+0x31C, a retail function called through HOST()) hold guest addresses (guest.h). So
 * do the record's texture list (+0x20) and its entries word (texture_cache_register_list's retail
 * {entries, count} list), and the resource's child link (+0x2C: a Ninja object of the
 * model file, retail layout as actor_script_state_create reads it). The entry actor_chain_find_texture_name returns is
 * stored as its guest address.
 * Retail clears the object's +0x1D4 after it frees the target; the port clears it
 * just before, because the object can be the target itself (below).
 * Port rule: preserve retail ABI and data assumptions and "Retail bugs the port
 * must handle"; Decision 0008 and Decision 0009 (actor
 * layout).
 *
 * actor_morph_step: finishes an actor's script morph and hands the target's pose back.
 *
 * Game: a field script moves or turns an actor through a stand-in: actor_script_state_copy_create copies
 *   the actor into a new 0x270-byte target (script state +0x08) and sets the actor's
 *   +0x1D4. This finishes that: once the target has turned to the state's angles
 *   (flag 4) and its resource phase is done, the actor takes the target's position,
 *   rotation, scale and render handle, the slot-47 hook runs, and the target is freed.
 *   The discovery task (script_cmd_hakken) calls it for a discovery's actors as the find's
 *   scene starts.
 * In: object, an actor whose +0x1D8 holds the script state. The copy shares that
 *   state, so when a caller resolves the actor through actor_script_target (script_cmd_hakken does)
 *   object is the target itself: it copies the target onto itself, frees it, and the
 *   actor keeps its own pose and its +0x1D4.
 * Out: 0 with no target or once finished; 1 while the target is still turning or
 *   its resource is still moving.
 * Side effects: the target (actor_script_reset_finish; turn state at +0x1C, speed at +0x20), the
 *   state's entry +0x74 and channels (+0x94, +0xE0, +0x12C); when finished, the
 *   object's pose, +0xF0, +0x1A0, blend +0x1C and render handle (collision_sorted_node_insert or
 *   collision_list_unlink), the target's collision (flag 2, arena_free_list0), the hook
 *   callback_31C(task, target), the target's free, the state's 0xBC-byte tail, flag
 *   4, the object's +0x1D4 and player_script_held for the player.
 * Confirmed: an ASan run of the regress suite's s35-sail replay stopped at frame
 *   9246 on the +0x1D4 store into a freed 0x270 actor (poisoned span + 0x214 = cell
 *   and arena headers 0x40 + 0x1D4), called from script_cmd_hakken; a log there showed
 *   object == target (0x91977BE0). Retail's order read from the decomp (fn_8015DC8C.c,
 *   fn_8020DD1C.c, fn_8015F180.c). With +0x1D4 stored first the ASan run reaches
 *   13500 cleanly, its RNG trace identical to 9246
 *   (the development notes).
 */

s32 actor_morph_step(ActorMorphStepObject *object)
{
    ActorMorphStepMorph *morph;
    ActorMorphStepObject *target;
    ActorMorphStepTable *table;
    ActorMorphStepEntry *entry;
    s32 *record;
    s32 value;
    s32 result;
    f32 x;
    f32 y;
    f32 z;

    morph = (ActorMorphStepMorph *)HOST(object->morph_1D8);
    target = (ActorMorphStepObject *)HOST(morph->target_08);
    if (target == 0) {
        return 0;
    }
    actor_script_reset_finish(target);
    morph->field_12C = 0;
    morph->field_E0 = 0;
    morph->field_94 = 0;
    table = TABLE(object);
    if (table != 0) {
        if (morph->index_1E == -1) {
            entry = (ActorMorphStepEntry *)HOST(morph->entry_74);
            if (entry != 0) {
                model_words_edit(entry);
                *entry = ENTRIES(table)[0];
            }
        } else {
            entry = (ActorMorphStepEntry *)HOST(morph->entry_74);
            if (entry != 0) {
                model_words_edit(entry);
                *entry = ENTRIES(table)[morph->index_1E];
            } else {
                morph->entry_74 = GUEST(((ActorMorphStepEntry * (*)(ActorMorphStepObject *, ActorMorphStepEntry *))actor_chain_find_texture_name)(object, ENTRIES(table)));
                entry = (ActorMorphStepEntry *)HOST(morph->entry_74);
                if (entry != 0) {
                    model_words_edit(entry);
                    *entry = ENTRIES(TABLE(object))[morph->index_1E];
                }
            }
        }
    }
    if ((morph->flags_00 & 4) != 0) {
        if (target->position_38.x == object->position_38.x &&
            target->position_38.y == object->position_38.y &&
            target->position_38.z == object->position_38.z) {
            switch (morph->state_1C) {
            case 0:
                memset(target->pad_68, 0, 0xC);
                memset(target->pad_5C, 0, 0xC);
                target->rotation_44[0] = (s16)target->rotation_44[0];
                target->rotation_44[1] = (s16)target->rotation_44[1];
                target->rotation_44[2] = (s16)target->rotation_44[2];
                target->target_110[0] = (s16)morph->angles_3C[0];
                target->target_110[1] = (s16)morph->angles_3C[1];
                target->target_110[2] = (s16)morph->angles_3C[2];
                value = ((s32 (*)(s32 *, s32 *))rotation_max_difference_steps)(target->rotation_44, target->target_110);
                angle_triple_set_steps(target, value);
                morph->speed_20 = target->rate_190;
                target->rate_190 = target->rate_190 / 2.0f;
                morph->state_1C = 1;
            case 1:
                if (fade_toward_black == 0) {
                    if (((s32 (*)(ActorMorphStepObject *, f32))actor_step_angles_publish)(target, morph->speed_20) != 0) {
                        morph->state_1C = 2;
                    }
                } else {
                    object->rotation_44[0] = morph->angles_3C[0];
                    object->rotation_44[1] = morph->angles_3C[1];
                    object->rotation_44[2] = morph->angles_3C[2];
                    morph->state_1C = 2;
                }
                break;
            case 2:
            default:
                break;
            }
        }
    } else {
        morph->state_1C = 2;
    }
    if (morph->link_84 != 0) {
        switch (target->phase_168) {
        case 0:
            target->phase_168 = 1;
        case 1:
            if (fade_toward_black == 0) {
                if (actor_angle_delta_unwind_step(object, 0) != 0 && actor_angle_delta_unwind_step(object, 1) != 0) {
                    return 1;
                }
                if (actor_angle_delta_unwind_step(object, 0) != 0) {
                    return 1;
                }
                if (actor_angle_delta_unwind_step(object, 1) != 0) {
                    return 1;
                }
            } else if (morph->link_84 != 0) {
                record = (s32 *)HOST(((ActorMorphStepLink *)HOST(morph->link_84))->record_2C);
                if (record != 0) {
                    model_words_edit(&record[5]);
                    record[5] -= morph->offsets_60[0];
                    record[6] -= morph->offsets_60[1];
                    record[7] -= morph->offsets_60[2];
                }
            }
            target->phase_168 = 2;
            break;
        case 2:
        default:
            break;
        }
    } else {
        target->phase_168 = 2;
    }
    if (morph->state_1C != 2 || target->phase_168 != 2) {
        result = 1;
    } else {
        x = target->position_38.x;
        y = target->position_38.y;
        z = target->position_38.z;
        object->position_38.z = z;
        object->position_38.y = y;
        object->position_38.x = x;
        object->rotation_44[0] = target->rotation_44[0];
        object->rotation_44[1] = target->rotation_44[1];
        object->rotation_44[2] = target->rotation_44[2];
        x = target->scale_50.x;
        y = target->scale_50.y;
        z = target->scale_50.z;
        object->scale_50.z = z;
        object->scale_50.y = y;
        object->scale_50.x = x;
        object->field_F0 = target->field_E8;
        object->field_1A0 = target->field_18C;
        if ((morph->flags_00 & 8) == 0) {
            if (target->render_1BC == 0) {
                collision_sorted_node_insert(HOST(object->render_1BC));
                target->render_1BC = object->render_1BC;
            }
            object->blend_1C = 0.0f;
        } else {
            collision_list_unlink(HOST(object->render_1BC));
            target->render_1BC = 0;
            object->blend_1C = -1.0f;
        }
        if ((morph->flags_00 & 2) != 0) {
            if (target->resource_1B8 != 0) {
                arena_free_list0(HOST(target->resource_1B8));
                target->resource_1B8 = 0;
            }
            morph->flags_00 &= 0xFFFFFFFD;
        }
        if (morph->callback_31C != 0) {
            ((ActorMorphStepCallback)HOST(morph->callback_31C))(HOST(morph->argument_04), target);
        }
        /* Retail clears +0x1D4 after it frees the target, which is the object itself
           when the caller passed the target (actor_script_target): cleared first, so the freed
           block ends with the same bytes (porting rules: "Retail bugs the port must
           handle"; the development notes). */
        object->field_1D4 = 0;
        if (morph->target_08 != 0) {
            arena_free_list0(HOST(morph->target_08));
            morph->target_08 = 0;
        }
        words_clear_block(morph->tail_1A4, 0xBC);
        morph->flags_00 &= 0xFFFFFFFB;
        if ((*(ActorMorphStepObject * *)&player_actor) == object) {
            player_script_held = 0;
        }
        result = 0;
    }
    return result;
}

/* --- 0x8015E174: create an actor's script state copy --- */

/*
 * actor_script_state_copy_create: create an actor's script state copy.
 *
 * Game: when the link has no state yet, allocates 0x270 bytes and copies the actor into it, the
 *   copy the script commands move while the actor follows; remembers the actor's position,
 *   previous position and rotation in the link. For the player it first leaves the first-person
 *   look and sets player_script_held. Gives the copy a collision resource (ground_probe_state_new) when it has
 *   none.
 * In: the actor.
 * Out: 0.
 * Side effects: allocates; writes the link and the actor's started word (+0x1D4).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 actor_script_state_copy_create(ActorScriptStateCopyCreateObject *object)
{
    ActorScriptStateCopyCreateState *state;
    ActorScriptStateCopyCreateLink *link;
    f32 x;
    f32 y;
    f32 z;

    link = ((ActorScriptStateCopyCreateLink *)skies_host_address(object->link_1D8));
    if (link->state_08 == 0) {
        if ((*(ActorScriptStateCopyCreateObject * *)&player_actor) == object) {
            link->flags_00 &= ~0x100;
            player_script_held = 1;
            camera_look_mode_leave();
        }
        link->state_08 = skies_guest_address(arena_allocate_counted_list0(1, 0x270));
        state = ((ActorScriptStateCopyCreateState *)skies_host_address(link->state_08));
        if (state != 0) {
            words_copy_block(state, object, 0x270);
            state->field_F0 = 0;
            state->field_168 = 0;
            link->flags_00 &= ~4;
            if (state->texture_1B8 == 0) {
                state->texture_1B8 = skies_guest_address(ground_probe_state_new(0xFFFF, 0xFFFF, 4));
                link->flags_00 |= 2;
            }
            x = object->x_38;
            y = object->y_3C;
            z = object->z_40;
            link->z_2C = z;
            link->y_28 = y;
            link->x_24 = x;
            x = object->prev_x_104;
            y = object->prev_y_108;
            z = object->prev_z_10C;
            link->prev_z_38 = z;
            link->prev_y_34 = y;
            link->prev_x_30 = x;
            if (link->flags_00 & 8) {
                state->field_1BC = 0;
                state->fade_1C = -1.0f;
            }
            memset(link->first_54, 0, 0xC);
            memset(link->second_60, 0, 0xC);
            link->a_3C = object->a_44;
            link->b_40 = object->b_48;
            link->c_44 = object->c_4C;
            if (link->kind_18 != -1) {
                state->slot_172 = link->kind_18;
            } else {
                state->slot_172 = 0;
            }
            state->field_EC = 0;
            object->started_1D4 = 1;
            link->slot_0C = 0;
        }
    }
    return 0;
}

/* --- 0x8015E30C: actor script command: do nothing (1) --- */

/*
 * Script command 1 (actor_message_table): no-op that finishes at once.
 */
/*
 * script_cmd_nop: actor script command: do nothing (1).
 *
 * Game: finishes at once.
 * In: actor (its script link at +0x1D8), message (the command record of the actor message table
 *   actor_message_table).
 * Out: 1 while the command is still running, 0 when it has finished.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int script_cmd_nop(void) {
    return 0;
}

/* --- 0x8015E314: step an actor's fade --- */

/*
 * Departure from the decomp: the actor (a
 * 0x270-byte payload) and its script state (actor +0x1D8, 0x320 bytes) keep their
 * retail layout, so the raw reads of the state slot (+0x1D8) and of the state's
 * target (+0x08) read 4-byte guest addresses (guest.h) and go through HOST(), where
 * the decomp read 8-byte pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * For a state with fade flag 0x10, steps the fade of the target's (or, without one,
 * the actor's) +0x1C by the state's +0x0E mode: 2 fades out to 3, 1 fades in to 0,
 * 3 and 0 snap and go to 4.
 */

void actor_fade_step(u8* owner) {
    u8* owner_alias = owner;
    s16 mode;
    u8* state = (u8*)HOST(*(GuestPtr*)(owner_alias + 0x1d8));
    FadeTarget* target;

    if (!(*(u32*)state & 0x10)) {
        return;
    }

    mode = *(s16*)(state + 0xe);
    target = (FadeTarget*)HOST(*(GuestPtr*)(state + 8));
    if (mode == 0) {
        return;
    }

    switch (mode) {
    case 0:
        if (target != 0) {
            target->value = 0.0f;
        } else {
            *(float*)(owner + 0x1c) = 0.0f;
        }
        *(s16*)(state + 0xe) = 4;
        return;
    case 2:
        if (target != 0) {
            float value = target->value;
            if (value > -1.0f) {
                target->value = value - 0.04f;
                return;
            }
            *(s16*)(state + 0xe) = 3;
            return;
        }
        {
            float value = *(float*)(owner + 0x1c);
            if (value > -1.0f) {
                *(float*)(owner + 0x1c) = value - 0.04f;
                return;
            }
        }
        *(s16*)(state + 0xe) = 3;
        return;
    case 1:
        if (target != 0) {
            float value = target->value;
            if (value < 0.0f) {
                target->value = value + 0.04f;
                return;
            }
            *(s16*)(state + 0xe) = 0;
            return;
        }
        {
            float value = *(float*)(owner + 0x1c);
            if (value < 0.0f) {
                *(float*)(owner + 0x1c) = value + 0.04f;
                return;
            }
        }
        *(s16*)(state + 0xe) = 0;
        return;
    case 3:
        if (target != 0) {
            target->value = -1.0f;
        } else {
            *(float*)(owner + 0x1c) = -1.0f;
        }
        *(s16*)(state + 0xe) = 4;
        return;
    case 4:
    default:
        return;
    }
}

/* --- 0x8015E470: resolve an actor target's placement from kind-7 records --- */

/*
 * Departure from the decomp: the field message queue field_message_queue keeps its retail 0x10-byte
 * records of four u32 words, so the posted object at +0x0C is a guest address
 * (guest.h), as script_command_post_object posts it, instead of a pointer that would make the
 * record 0x18 bytes on a 64-bit host. The kind-7 object's +0x1C threshold is a
 * 32-bit word, which the decomp declares `void *` as a carrier; on the host that
 * reads +0x20, so it is an s32 here. The actor (a 0x270-byte payload) and its script
 * state (actor +0x1D8, 0x320 bytes) keep their retail layout, so the state slot
 * holds a guest address, read through HOST(), and the state's +0x10 mode is the s32
 * word route_threshold_compare takes (`int mode`), not a `void *` that moved +0x14/+0x16.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Builds three kind-7 queries for the target's id with flag words 0x40000, 0 and
 * 0x10000 and walks the queue with field_record_find_matching_below and the actor_placement_record_match predicate, each
 * from a cursor that starts at 0xFFFF and moves below every hit's low-16 index.
 * Every hit compares the target's mode and value against the hit object's threshold
 * (route_threshold_compare) and stores state 1 or 2 in the target's +0x0E (inverted for the
 * third query). It repeats until each query has missed once.
 */

/* route_threshold_compare is the route threshold compare `int (int mode, int value,
   int threshold)`; declared here as it is defined. */

void actor_target_resolve_placement(ActorTargetResolvePlacementOwner *owner)
{
    ActorTargetResolvePlacementQuery second;
    ActorTargetResolvePlacementQuery first;
    ActorTargetResolvePlacementQuery third;
    ActorTargetResolvePlacementTarget *target;
    ActorTargetResolvePlacementFound *found;
    s32 cursor;
    s32 missFirst;
    s32 missSecond;
    s32 missThird;
    s16 state;
    s32 result;

    cursor = 0xFFFF;
    missThird = 0;
    missSecond = 0;
    missFirst = 0;
    target = (ActorTargetResolvePlacementTarget *)HOST(owner->target_1D8);
    first.kind_00 = second.kind_00 = third.kind_00 = 7;
    first.id_04 = second.id_04 = third.id_04 = target->id_14;
    first.flags_08 = 0x40000;
    second.flags_08 = 0;
    third.flags_08 = 0x10000;
    do {
        found = field_record_find_matching_below(actor_placement_record_match, &first, cursor);
        if (found != 0) {
            result = route_threshold_compare(target->mode_10, target->value_16, ((ActorTargetResolvePlacementData *)HOST(found->data_0C))->threshold_1C);
            state = 1;
            if (result == 1) {
                state = 2;
            }
            target->state_0E = state;
            cursor = (u16)found->index_08 - 1;
        } else {
            missFirst++;
        }
        found = field_record_find_matching_below(actor_placement_record_match, &second, cursor);
        if (found != 0) {
            result = route_threshold_compare(target->mode_10, target->value_16, ((ActorTargetResolvePlacementData *)HOST(found->data_0C))->threshold_1C);
            state = 1;
            if (result == 1) {
                state = 2;
            }
            target->state_0E = state;
            cursor = (u16)found->index_08 - 1;
        } else {
            missSecond++;
        }
        found = field_record_find_matching_below(actor_placement_record_match, &third, cursor);
        if (found != 0) {
            result = route_threshold_compare(target->mode_10, target->value_16, ((ActorTargetResolvePlacementData *)HOST(found->data_0C))->threshold_1C);
            state = 2;
            if (result == 1) {
                state = 1;
            }
            target->state_0E = state;
            cursor = (u16)found->index_08 - 1;
        } else {
            missThird++;
        }
    } while (missFirst == 0 || missSecond == 0 || missThird == 0);
}

/* --- 0x8015E600: script actor step and message dispatch --- */

#define NAN_VALUE (*(float *)float_nan)

#define HUGE_VALUE (*(float *)fdlibm_huge_value)

#define TARGET(state) ((ScriptActorStepTarget *)HOST((state)->target_08))

#define SLOT_MESSAGE(word) ((ScriptActorStepMessage *)HOST(word))

/*
 * Departure from the decomp: the
 * field message queue field_message_queue keeps its retail 0x10-byte records of four u32
 * words, so the posted object at +0x0C is a guest address (guest.h), as script_command_post_object
 * posts it, instead of a pointer that would make the record 0x18 bytes on a 64-bit
 * host. The posted object keeps its retail 0x14-byte header: +0x04 is the task
 * record's index, which script_command_parse stores there and script_task_destruct_detach takes as an s32;
 * the decomp's `void *` would move +0x04..+0x10 on the host. The actor (a 0x270-byte
 * payload) and its script state (actor +0x1D8, 0x320 bytes) keep their retail
 * layout, so the state slot, the state's target (+0x08), its 47 message slots
 * (+0x1A4, cleared as retail's 0xBC bytes) and its 48 callback slots (+0x260: the
 * kind handlers, with the update callback in [1] and the finish callback in [2])
 * hold guest addresses; the callbacks are retail functions, called through HOST().
 * actor_message_table holds retail words (config/data_layouts.json), read here as {value,
 * chain} pairs at the retail 8-byte stride.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Returns 0 without an actor or script state. It refreshes the state's target
 * (position, the player's distance-driven mode, actor_draw_attachments and the update
 * callback). Outside route ids 500..599 (or while the actor is not busy) it installs
 * the actor's kind-6 messages into the per-kind slots in ascending priority
 * (field_record_find_lowest_from), finishing a replaced message and its task (script_task_destruct_detach), then
 * dispatches each message to its kind handler, saving the handler's progress in the
 * message or finishing it and its task; kind 2 runs the finish callback and kind 0xD
 * ends the walk. It then clears the slots, runs actor_target_resolve_placement and actor_fade_step outside
 * that route range, and returns 1 at a kind-0xD stop or when the target exists.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

static inline double inline_sqrt(double value)
{
    if (value > 0.0) {
        double estimate = __frsqrte(value);
        estimate = .5 * estimate * (3.0 - estimate * estimate * value);
        estimate = .5 * estimate * (3.0 - estimate * estimate * value);
        estimate = .5 * estimate * (3.0 - estimate * estimate * value);
        estimate = .5 * estimate * (3.0 - estimate * estimate * value);
        return value * estimate;
    } else if (value == 0) {
        return 0;
    } else if (value) {
        return NAN_VALUE;
    }

    return HUGE_VALUE;
}

static inline u32 script_actor_step_install(ScriptActorStepState *state, FieldActor *actor, u32 id, s32 *kind_out)
{
    u32 count;
    GuestPtr *slot;
    u32 index;
    ScriptActorStepMessage *message;
    ScriptActorStepRecord *record;
    s32 kind;

    index = count = 0;
    for (;;) {
        record = field_record_find_lowest_from(6, id, index);
        if (record == 0) {
            if (count != 0) {
                index = 1;
            }
            break;
        }
        message = (ScriptActorStepMessage *)HOST(record->message_0C);
        count++;
        index = (record->value_08 & 0xFFFF) + 1;
        if (message == 0) {
            continue;
        }
        kind = record->value_08 >> 16;
        *kind_out = kind;
        if (kind >= 0x2F) {
            continue;
        }
        if (kind == 2) {
            continue;
        }
        slot = &state->slots_1A4[kind];
        if (*slot != 0 && kind != 0xE) {
            SLOT_MESSAGE(*slot)->state_00 = 2;
            script_task_destruct_detach(SLOT_MESSAGE(*slot)->owner_04, actor);
        }
        *slot = GUEST(message);
        if (((const ScriptActorStepKind *)&actor_message_table)[kind].chain_04 == 0) {
            index = 1;
            break;
        }
    }
    return index;
}

extern int skies_load_where_saved_skip_move(const void *actor, int kind, const u8 *message);

/*
 * script_actor_step: a script-driven actor's step and message dispatch.
 *
 * Game: runs a field actor's event-script work each frame: messages posted to it by script
 *   commands (the field message queue field_message_queue) go to its kind handlers.
 * In: object (the actor; its script state at +0x1D8, 0x320 bytes); the queue field_message_queue and
 *   actor_message_table.
 * Out: 0 without an actor or script state; 1 at a kind-0xD stop or when the target exists.
 * Side effects: refreshes the script state's target (position, distance mode, update callback),
 *   installs the actor's messages into the 47 per-kind slots (outside routes 500..599), runs each
 *   handler, finishes completed messages and their tasks (script_task_destruct_detach), runs the finish callback
 *   for kind 2, then clears the slots and runs actor_target_resolve_placement/actor_fade_step.
 * Confirmed: read from code; the heap check now treats a value passed to its actor parameter as
 *   the actor, which is how fld_colorsky2_dome was traced (PR #46, the development notes).
 */
s32 script_actor_step(FieldActor *object)
{
    u32 index;
    ScriptActorStepMessage *message;
    ScriptActorStepState *state;
    s32 kind = 0x2F;
    u32 id;
    s32 missing = 0;
    FieldActor *actor;
    ScriptActorStepRecord *record;
    ScriptActorStepTarget *target;
    u32 current;
    f32 dx;
    f32 dz;

    actor = object;
    if (actor == 0) {
        return 0;
    }
    if (actor->node_1D8 == 0) {
        return 0;
    }
    attached_actor_pose(actor);
    state = (ScriptActorStepState *)HOST(actor->node_1D8);
    if (state->target_08 != 0) {
        if (!(state->flags_00 & 0x10)) {
            TARGET(state)->value_1C = actor->fade;
        }
        if ((*(FieldActor * *)&player_actor) == actor) {
            if (event_flag_bits.flags_88 & 2) {
                target = TARGET(state);
                dx = live_camera.position.x - target->x_38;
                dz = live_camera.position.z - target->z_40;
                if ((f32)inline_sqrt(dx * dx + dz * dz) <= 14.0f) {
                    state->mode_0E = 4;
                    TARGET(state)->value_1C = -1.0f;
                } else if (!(state->flags_00 & 0x100) && !(state->flags_00 & 8)) {
                    state->mode_0E = 4;
                    TARGET(state)->value_1C = 0.0f;
                }
            } else if (!(state->flags_00 & 0x100) && !(state->flags_00 & 8)) {
                state->mode_0E = 4;
                TARGET(state)->value_1C = 0.0f;
            }
        }
        TARGET(state)->value_184 = 0;
        TARGET(state)->value_2C = actor->render_value_2C;
        actor_draw_attachments(TARGET(state), state);
        ((ScriptActorStepUpdate)HOST(state->callbacks_260[1]))(actor, TARGET(state));
    } else {
        missing = 1;
    }

    {
        s32 in_special_range = 0;
        if (party_route.route_id_04 >= 500 && party_route.route_id_04 < 600) {
            in_special_range = 1;
        }
        in_special_range = in_special_range != 0;
        if (!in_special_range || actor->marker_26C == 0) {
            if ((*(FieldActor * *)&player_actor) == actor) {
                id = 0xFFFF;
            } else {
                id = actor->id_17A;
            }
            index = script_actor_step_install(state, actor, id, &kind);
            if (index != 0) {
                index = 0;
                for (;;) {
                    record = field_record_find_lowest_from(6, id, index);
                    if (record == 0) {
                        state->count_0C = 0;
                        break;
                    }
                    current = record->value_08 >> 16;
                    if (current == 0xD && state->count_0C != 0) {
                        state->count_0C = 0;
                        break;
                    }
                    message = (ScriptActorStepMessage *)HOST(record->message_0C);
                    index = (record->value_08 & 0xFFFF) + 1;
                    if (state->target_08 != 0 && message != 0) {
                        kind = current;
                        if (kind != 2) {
                            message->state_00 = 1;
                            TARGET(state)->value_168 = message->value_08;
                            state->value_1A = message->value_0C;
                            state->value_1C = message->value_10;
                            if (state->callbacks_260[kind] != 0) {
                                /* skies: --load-where-saved (src/features/saves/load_where_saved.c, decision
                                 * 0033): a loaded scene's walk-in is taken as done. */
                                if (skies_load_where_saved_skip_move(actor, kind, (const u8 *)message) ||
                                    ((ScriptActorStepHandler)HOST(state->callbacks_260[kind]))(actor, message) == 0) {
                                    if (state->target_08 != 0) {
                                        TARGET(state)->value_168 = 0;
                                    }
                                    if (state->count_0C > 0) {
                                        state->count_0C--;
                                    }
                                    state->slots_1A4[kind] = 0;
                                    message->state_00 = 2;
                                    script_task_destruct_detach(message->owner_04, actor);
                                } else {
                                    state->count_0C++;
                                    if (state->target_08 != 0) {
                                        message->value_08 = TARGET(state)->value_168;
                                        message->value_0C = state->value_1A;
                                        message->value_10 = state->value_1C;
                                    }
                                }
                            }
                            if (((const ScriptActorStepKind *)&actor_message_table)[kind].chain_04 == 0) {
                                state->count_0C = 0;
                                break;
                            }
                        } else {
                            message->state_00 = 2;
                        }
                    } else if (current == 2) {
                        ((ScriptActorStepFinish)HOST(state->callbacks_260[2]))(actor, message);
                        message->state_00 = 2;
                        state->slots_1A4[2] = 0;
                        script_task_destruct_detach(message->owner_04, actor);
                        actor_draw_attachments(TARGET(state), state);
                    } else if (current == 0xD) {
                        message->state_00 = 2;
                    }
                }
                words_clear_block(state->slots_1A4, sizeof(state->slots_1A4));
            }
        }
    }

    {
        s32 in_special_range = 0;
        if (party_route.route_id_04 >= 500 && party_route.route_id_04 < 600) {
            in_special_range = 1;
        }
        if ((in_special_range ? 1 : 0) == 0) {
            if ((state->flags_00 & 0x40) && (*(FieldActor * *)&player_actor) != actor) {
                actor_target_resolve_placement(actor);
            }
            actor_fade_step(actor);
        }
    }

    if (kind == 0xD && missing == 0) {
        return 1;
    }
    if (state->target_08 == 0) {
        return 0;
    }
    return 1;
}

/* --- 0x8015EB8C: install or reset a script handler --- */

/*
 * Departure from the decomp: the
 * actor (a 0x270-byte payload) and its script state (0x320 bytes) keep their retail
 * layout, so the state slot (+0x1D8) and the state's 48 callback slots (+0x260)
 * hold guest addresses (guest.h). A handler goes in as its guest address, which is
 * its retail address (it must be a retail function); a reset copies the default from
 * actor_message_table, whose words are already the defaults' retail addresses
 * (config/data_layouts.json).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * A null callback resets slot `route` to its default (without a null check of the
 * state, as retail). Otherwise, with a state: route 13 installs the slot-47 hook;
 * routes 2 and 47 and above are ignored; the rest install the handler.
 */

void script_handler_install(FieldActor *owner, s32 route, Callback callback)
{
    RouteData *route_data = (RouteData *)HOST(owner->node_1D8);

    if (callback == 0) {
        route_data->callbacks[route] = actor_message_table[route].primary;
        return;
    }

    if (route_data == 0) {
        return;
    }

    if (route == 13) {
        route_data->callbacks[47] = GUEST((void *)callback);
        return;
    }

    if (route == 2 || route >= 47) {
        return;
    }

    route_data->callbacks[route] = GUEST((void *)callback);
}

/* --- 0x8015EBF4: free an actor's script state --- */

#define NODE(state) ((struct ActorScriptStateFreeStateNode *)HOST((state)->node_84))

/*
 * Departure from the decomp: the actor
 * (a 0x270-byte payload) and its script state (0x320 bytes) keep their retail
 * layout, so the actor's field record (+0x1C8) and state (+0x1D8) slots and the
 * state's task (+0x04), target (+0x08), lookup key (+0x74), saved texture name
 * (+0x78, a 12-byte retail name record whose name word is a guest address), resource
 * (+0x84) and slot-47 hook (+0x31C) hold guest addresses (guest.h), read through
 * HOST(); +0xE0 is a u32 word, which the decomp declares `void *` and only clears.
 * The hook is called through its retail address. The record keeps its retail layout
 * (model_data.h): its texture list (+0x20) is a guest address. The resource is a
 * Ninja object of the model file, which keeps its retail layout (collision_list_from_tree,
 * collision_list_build_attach): its child link (+0x2C) is a guest address, and the child's angles
 * are its retail +0x14..+0x1C words. The decomp's actor view runs past the payload
 * (to +0x3D4); its tail padding stops at 0x270.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * With a state: finishes a pending morph (actor_script_reset_finish), writes the morph angles back
 * to the resource's entry, clears the channels, restores the saved texture name into
 * the actor's texture lists (actor_chain_find_texture_name), calls the hook with the task and the
 * target, frees the target, releases the record's texture list, frees the state,
 * stops the actor's script (script_task_destruct_by_id), deactivates its field script slot and
 * clears +0x1D4.
 */

void actor_script_state_free(FieldActor *owner)
{
    ActorScriptStateFreeState *state = (ActorScriptStateFreeState *)HOST(owner->node_1D8);
    void *resource;
    ActorScriptStateFreeEntry *entry;
    s16 index;

    if (state == 0) {
        return;
    }

    resource = HOST(state->resource_08);
    actor_script_reset_finish(owner);

    if (state->node_84 != 0 && NODE(state)->entry_2c != 0) {
        model_words_edit(&((ActorScriptStateFreeEntry *)HOST(NODE(state)->entry_2c))->value_14);
        ((ActorScriptStateFreeEntry *)HOST(NODE(state)->entry_2c))->value_14 = state->value_48;
        ((ActorScriptStateFreeEntry *)HOST(NODE(state)->entry_2c))->value_18 = state->value_4c;
        ((ActorScriptStateFreeEntry *)HOST(NODE(state)->entry_2c))->value_1c = state->value_50;
    }

    state->value_5c = 0;
    state->value_58 = 0;
    state->value_54 = 0;
    state->value_12c = 0;
    state->resource_e0 = 0;
    state->value_94 = 0;

    if (state->values_78.value_00 != 0 && state->lookup_key != 0) {
        entry = actor_chain_find_texture_name(owner, (const char **)HOST(state->lookup_key));
        model_words_edit(entry);
        *(ActorScriptStateFreeTriple *)entry = state->values_78;
    }

    if (state->callback_31c != 0 && resource != 0) {
        ((ActorScriptStateFreeHook)HOST(state->callback_31c))(HOST(state->callback_arg), resource);
    }

    if (state->resource_08 != 0) {
        arena_free_list0(HOST(state->resource_08));
        state->resource_08 = 0;
    }

    if (owner->node_1D8 != 0 && owner->input != 0 &&
        ((ActorScriptStateFreeNode *)HOST(owner->input))->value_20 != 0) {
        texture_cache_release_list(HOST(((ActorScriptStateFreeNode *)HOST(owner->input))->value_20), 0);
    }

    if (owner->node_1D8 != 0) {
        arena_free_list0(HOST(owner->node_1D8));
        owner->node_1D8 = 0;
    }

    script_task_destruct_by_id(owner->id_17A);
    index = script_slot_find_by_id(owner->id_17A);
    if (index != -1) {
        field_script_state.entries[index].active = 0;
    }
    owner->value_1D4 = 0;
}

/* --- 0x8015ED90: create an actor's script state --- */

#define SOURCE(owner) ((ActorScriptStateCreateSource *)HOST((owner)->source_1C8))

#define RESOURCE(word) ((ActorScriptStateCreateResource *)HOST(word))

/*
 * Departure from the decomp: the
 * actor (a 0x270-byte payload) and its script state (0x320 bytes, allocated here)
 * keep their retail layout, so the actor's model (+0xE4), collision (+0x1B8), field
 * record (+0x1C8) and state (+0x1D8) slots and the state's task (+0x04), resource
 * (+0x84/+0x88/+0x8C) and callback (+0x260) slots hold guest addresses (guest.h).
 * The task goes in as its guest address; the callbacks are copied from actor_message_table,
 * whose words are the default handlers' retail addresses (config/data_layouts.json),
 * so they need no conversion. The record keeps its retail layout (model_data.h): its
 * texture list (+0x20) is a guest address. The resources are Ninja objects of the
 * model file (ninja_tree_find_material_key finds them), which keep their retail layout (collision_list_from_tree,
 * collision_list_build_attach): the child link at +0x2C is a guest address, read through HOST().
 * Task slot 0 is at host +0x28, as the host header (task.h) has it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Reports a second call. Allocates the 800-byte state when missing (0 on failure),
 * binds the task, installs the 47 default handlers and clears the hook, resets the
 * counters, flags and channels, sets the large-actor flag and scale for ids
 * 3000..3999 and 0xC3B4..50999 and "man" records, starts the record's texture list,
 * looks the kind, class and voice up by the collision id (or the actor id), sets
 * the talk flag 0x40 and mode, finds the three attachment resources of the model
 * (ninja_tree_find_material_key by mask), clears the installed messages (words_clear_block) and takes the
 * first resource's model position. Returns 1.
 */

s32 actor_script_state_create(ActorScriptStateCreateTask *task)
{
    ActorScriptStateCreateOwner *owner;
    ActorScriptStateCreateData *data;
    u16 id;
    s16 value;
    s32 i;

    owner = task->owner_24;
    if (owner->data_1D8 != 0) {
        debug_print_compiled_out("ERROR:scptTskInit twice call!! #%d (%s)", owner->id_17A, SOURCE(owner)->name_24);
    }
    if (owner->data_1D8 == 0) {
        owner->data_1D8 = GUEST(arena_allocate_counted_list0(1, 800));
        if (owner->data_1D8 == 0) {
            return 0;
        }
    }
    data = (ActorScriptStateCreateData *)HOST(owner->data_1D8);
    data->owner_04 = GUEST(task);
    for (i = 0; i < 47; i++) {
        data->callbacks_260[i] = actor_message_table[i].primary;
    }
    data->callbacks_260[47] = 0;
    data->word_08 = 0;
    data->word_90 = 0;
    data->half_18 = -1;
    data->flags_00 &= ~0x100U;
    data->flags_00 &= ~0x8U;
    data->flags_00 &= ~0x2U;
    data->flags_00 &= ~0x80U;
    data->word_178 = 0;
    data->word_180 = 0;
    data->word_17C = 0;
    if (owner->source_1C8 != 0) {
        if ((owner->id_17A >= 3000 && owner->id_17A <= 3999) || (owner->id_17A >= 0xC3B4 && owner->id_17A <= 50999) || fn_8025EF88("man", SOURCE(owner)->name_24) == 0) {
            data->flags_00 |= 0x80;
            data->scale_19C = 1.0f;
        }
    }
    data->half_1E = -1;
    data->word_6C = 0;
    data->word_70 = 1;
    data->word_74 = 0;
    memset(data->bytes_78, 0, 0xC);
    if (SOURCE(owner)->resource_20 != 0) {
        texture_cache_register_list(HOST(SOURCE(owner)->resource_20));
    }
    if (owner->route_1B8 != 0) {
        id = ((ActorScriptStateCreateRoute *)HOST(owner->route_1B8))->id_2A;
        if (id == 0xFFFF) {
            id = owner->id_17A;
        }
    } else {
        id = owner->id_17A;
    }
    data->kind_10 = gate_id_block(id);
    data->half_14 = gate_id_hundreds(id);
    data->half_16 = route_id_tens_digit(id);
    data->half_0E = 0;
    if (route_gate_id_valid(id) != 0) {
        data->flags_00 |= 0x40;
    } else {
        data->flags_00 &= ~0x40U;
    }
    if ((data->flags_00 & 0x40) != 0) {
        value = 0;
        if (data->kind_10 == 1) {
            value = 3;
        }
        data->half_0E = value;
    }
    data->flags_00 |= 0x10;
    data->resource_84 = GUEST(ninja_tree_find_material_key(model_chunk_skip_known_header(HOST(owner->value_E4)), 0xFF0000));
    data->resource_88 = GUEST(ninja_tree_find_material_key(model_chunk_skip_known_header(HOST(owner->value_E4)), 0xFF00));
    data->resource_8C = GUEST(ninja_tree_find_material_key(model_chunk_skip_known_header(HOST(owner->value_E4)), 0xFF));
    data->word_E0 = 0;
    data->word_12C = 0;
    data->word_94 = 0;
    data->word_124 = 0;
    data->word_170 = 0;
    data->word_D8 = 0;
    data->half_0C = 0;
    words_clear_block(data->block_1A4, 0xBC);
    if (data->resource_84 != 0 && RESOURCE(data->resource_84)->model_2C != 0) {
        data->x_48 = ((ActorScriptStateCreateModel *)HOST(RESOURCE(data->resource_84)->model_2C))->x_14;
        data->y_4C = ((ActorScriptStateCreateModel *)HOST(RESOURCE(data->resource_84)->model_2C))->y_18;
        data->z_50 = ((ActorScriptStateCreateModel *)HOST(RESOURCE(data->resource_84)->model_2C))->z_1C;
    }
    return 1;
}

/* --- 0x8015F180: returns the actor's script target (+0x1D8 -> +0x08), or the actor itself --- */

/*
 * Returns the actor's script target (+0x1D8 -> +0x08), or the actor itself.
 */
void *actor_script_target(FieldActor *root) {
    ActorScriptTargetChild *child = ((ActorScriptTargetChild *)skies_host_address(root->node_1D8));

    if (child == 0) {
        return root;
    }

    if (child->value == 0) {
        return root;
    }

    return ((void *)skies_host_address(child->value));
}

/* --- 0x8015F1A0: looks up an actor by 16-bit id --- */

/*
 * Looks up an actor by 16-bit id: 0xFFFF is the player (player_actor),
 * otherwise the +0x24 object of field_index_spawned_object(id), or 0.
 */
void* actor_find_by_id(u32 id) {
    ActorFindByIdObj* obj;
    void* route;

    id = (u16)id;
    if (id == 0xFFFF) {
        return (*(void* *)&player_actor);
    }

    obj = field_index_spawned_object(id);
    if (obj != 0) {
        route = obj->route_24;
        if (route != 0) {
            return route;
        }
    }

    return 0;
}

/* --- 0x8015F1F0: returns 1 when the actor has a script state with a target, else 0 --- */

/*
 * Returns 1 when the actor has a script state with a target, else 0.
 */
u32 actor_has_script_target(FieldActor* root) {
    ActorHasScriptTargetChild* child = ((ActorHasScriptTargetChild *)skies_host_address(root->node_1D8));

    if (child != 0) {
        u32 value = child->value_08;
        return (-value | value) >> 31;
    }

    return 0;
}

/* --- 0x8015F218: poll an actor's kind-9 sync record --- */

/*
 * Departure from the decomp: the
 * field message queue field_message_queue keeps its retail 0x10-byte records of four u32
 * words, so the posted object at +0x0C is a guest address (guest.h), as script_command_post_object
 * posts it, instead of a pointer that would make the record 0x18 bytes on a 64-bit
 * host. The kind-9 object keeps its retail header: +0x00 the state word and +0x04
 * the task record's index, which script_command_parse stores there and script_task_destruct takes as
 * an s32; the decomp's `void *` would read +0x08 on the host. The actor (a 0x270-byte
 * payload) keeps its retail layout, so its field record slot (+0x1C8) holds a guest
 * address, read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Returns 0 without an actor, context or record. Otherwise it marks the record's
 * object with state 2 (no null check, as in retail), takes the status from the high
 * half of +0x08, and for statuses below 3 destroys the object's script task
 * (script_task_destruct) before returning the status.
 */

/*
 * Polls the kind-9 sync record of an actor's +0x1C8 context and returns its
 * status (high half of +0x08), or 0 when the actor, context or record is
 * missing. Statuses below 3 also destroy the record's script task.
 */
s32 actor_poll_sync_record(FieldActor* root) {
    ActorPollSyncRecordChild* child;
    ActorPollSyncRecordRecord* record;
    ActorPollSyncRecordPayload* payload;
    s32 result;

    if (root == 0) {
        goto fail;
    }

    child = (ActorPollSyncRecordChild *)HOST(root->input);
    if (child == 0) {
        goto fail;
    }

    record = field_record_find_lowest(9, child->id_04 & 0xFFFF);
    if (record == 0) {
        goto fail;
    }

    payload = (ActorPollSyncRecordPayload *)HOST(record->payload_0C);
    /* Always marks the payload with mode 2; payload_0C is not null-checked. */
    payload->mode_00 = 2;
    result = record->packed_08 >> 16;
    /* Statuses 0..2: destroy the script task (script_task_destruct = scptTskDestruct). */
    if (result < 3) {
        script_task_destruct(payload->value_04);
    }

    return result;

fail:
    return 0;
}

/* --- 0x8015F298: pool predicate: same kind 7 record --- */

/*
 * Pool-walker predicate for actor_target_resolve_placement: true when both records are kind 7
 * with the same id and the same high half of packed_08 (the low half is the
 * priority field_record_find_matching_below orders by).
 */
/*
 * actor_placement_record_match: pool predicate: same kind 7 record.
 *
 * Game: true when both records are kind 7 with the same id and the same high half of the packed
 *   word at +8. actor_target_resolve_placement passes it to the pool walker.
 * In: two records.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 actor_placement_record_match(ActorPlacementRecordMatchRecord* lhs, ActorPlacementRecordMatchRecord* rhs) {
    if (lhs->kind_00 != rhs->kind_00) {
        goto fail;
    }
    if (lhs->kind_00 != 7) {
        goto fail;
    }
    if (lhs->id_04 != rhs->id_04) {
        goto fail;
    }
    if ((lhs->packed_08 & 0xFFFF0000) != (rhs->packed_08 & 0xFFFF0000)) {
        goto fail;
    }

    return 1;

fail:
    return 0;
}

/* --- 0x8015F2E8: node-draw hook registered by actor_draw_attachments during the target's model draw --- */

/*
 * Node-draw hook registered by actor_draw_attachments during the target's model draw:
 * when the drawn node is an enabled attachment slot's node, snapshots the
 * current 0x30-byte matrix into that slot's block (render_matrix_copy_current_out).
 */
void attachment_node_draw_hook(void* value) {
    AttachmentDrawRoot* root = attachment_draw_root;
    AttachmentNodeDrawHookChild* child;

    if (root != 0) {
        child = ((AttachmentNodeDrawHookChild *)skies_host_address(root->child_8C));
        if (child != 0 && ((void *)skies_host_address(child->value_2C)) == value && root->enabled_12C != 0) {
            render_matrix_copy_current_out(root->matrix_130);
        }

        /* The later slots re-read attachment_draw_root but test the enable flags through root. */
        child = ((AttachmentNodeDrawHookChild *)skies_host_address(attachment_draw_root->child_88));
        if (child != 0 && ((void *)skies_host_address(child->value_2C)) == value && root->enabled_E0 != 0) {
            render_matrix_copy_current_out(root->matrix_E4);
        }

        child = ((AttachmentNodeDrawHookChild *)skies_host_address(attachment_draw_root->child));
        if (child != 0 && ((void *)skies_host_address(child->value_2C)) == value && root->enabled != 0) {
            render_matrix_copy_current_out(root->matrix);
        }
    }
}

/* Port: whether the hook above waits for this node, for the 2.0 scene (scene_hooks.h). */
int skies_attachment_wants_matrix(const void *node) {
    const AttachmentDrawRoot *root = attachment_draw_root;
    const AttachmentNodeDrawHookChild *child;

    if (root == 0) {
        return 0;
    }
    child = (const AttachmentNodeDrawHookChild *)skies_host_address(root->child_8C);
    if (child != 0 && skies_host_address(child->value_2C) == node && root->enabled_12C != 0) {
        return 1;
    }
    child = (const AttachmentNodeDrawHookChild *)skies_host_address(root->child_88);
    if (child != 0 && skies_host_address(child->value_2C) == node && root->enabled_E0 != 0) {
        return 1;
    }
    child = (const AttachmentNodeDrawHookChild *)skies_host_address(root->child);
    return child != 0 && skies_host_address(child->value_2C) == node && root->enabled != 0;
}

/* --- 0x8015F3B0: draw an actor with its attachment models --- */

#define CHILD(word) ((ActorDrawAttachmentsChild*)HOST(word))

/*
 * Departure from the decomp: the script state (actor +0x1D8, 0x320 bytes) keeps its retail layout, so
 * its attachment resource slots (+0x84/+0x88/+0x8C), the channels' texture lists
 * (+0xD8/+0x124/+0x170) and models (+0xDC/+0x128/+0x174) and its first callback slot
 * (+0x260) hold guest addresses (guest.h); the callback is a retail function, called
 * through HOST(). A channel's model goes to model_draw_with_staged_command, which defines its model as
 * a 32-bit handle, as its guest address. The attachment resources are Ninja objects
 * of the model file, which keep their retail layout (collision_list_from_tree, collision_list_build_attach): the
 * child link at +0x2C is a guest address, read through HOST() to reach the child's
 * evaluation flags. attachment_draw_root keeps the state as a host pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * See the comment above the function.
 */

/* render_matrix_copy(destination, source): copies the matrix `source` into
   `destination`, or into the current matrix when `destination` is 0. */

/*
 * Game: draws an actor (player_object_draw) and what a script hung on it (a cutscene's swords),
 *   up to three models. Called from script_actor_step.
 * In: the actor (none: nothing is drawn), its script state.
 * Out: none.
 * Side effects: with a slot enabled, flags the slots' nodes for the draw, whose callback
 *   (attachment_node_draw_hook) copies the matrix each is drawn under into the slot, then clears the flag and
 *   draws each slot's model at its matrix; player_input_diverted is 0 meanwhile. An actor faded to -1 or
 *   below draws nothing. A state with its own draw callback runs that alone. Port: the actor's draw is an
 *   item of the 2.0 scene drawn within its call (skies_scene_in_turn), since the matrices are read straight after.
 * Confirmed: ja-battle, ticks 7093 to 7110 (2026-12-25): Vyse and his two swords, by the draws' call chains
 */
void actor_draw_attachments(FieldActor* target, ActorDrawAttachmentsRoot* root) {
    void* saved;

    if (root->callback_260 != 0) {
        ((ActorDrawAttachmentsCallback)HOST(root->callback_260))(target, 0);
        return;
    }

    if (target == 0) {
        return;
    }

    /* lbl_8034AA44 is -1.0f; value_1C == -1 marks a hidden actor. */
    if ((root->flags_00 & 0x80) != 0 && target->fade >= -1.0f) {
        follower_place_beside_ship(target);
    }

    if (root->enabled_94 == 0 && root->enabled_12C == 0 && root->enabled_E0 == 0) {
        goto fallback;
    }

    if (!(target->fade > -1.0f)) {
        return;
    }

    saved = player_input_diverted;
    (*(ActorDrawAttachmentsRoot* *)&attachment_draw_root) = root;
    player_input_diverted = 0;

    if (root->enabled_94 != 0) {
        ActorDrawAttachmentsChild* child = CHILD(root->child_84);
        if (child != 0) {
            u32* flags = (u32*)HOST(child->flags_2C);
            /* Bit 0x8 makes the draw call the attachment_node_draw_hook hook for this node. */
            *flags |= 8;
        }
    }
    if (root->enabled_12C != 0) {
        ActorDrawAttachmentsChild* child = CHILD(root->child_8C);
        if (child != 0) {
            u32* flags = (u32*)HOST(child->flags_2C);
            *flags |= 8;
        }
    }
    if (root->enabled_E0 != 0) {
        ActorDrawAttachmentsChild* child = CHILD(root->child_88);
        if (child != 0) {
            u32* flags = (u32*)HOST(child->flags_2C);
            *flags |= 8;
        }
    }

    /* Register the matrix-capture hook only for the target's draw. */
    skies_scene_in_turn(1); /* port: the matrices the hook copies are read below (decision 0054) */
    frame_callbacks_add(attachment_node_draw_hook);
    player_object_draw(target);
    frame_callbacks_remove(attachment_node_draw_hook);
    skies_scene_in_turn(0);

    if (root->enabled_94 != 0) {
        ActorDrawAttachmentsChild* child = CHILD(root->child_84);
        if (child != 0) {
            u32* flags = (u32*)HOST(child->flags_2C);
            /* Retail toggles the bit off; a bit set before the call also ends cleared. */
            *flags = *flags ^ 8;
        }
    }
    if (root->enabled_12C != 0) {
        ActorDrawAttachmentsChild* child = CHILD(root->child_8C);
        if (child != 0) {
            u32* flags = (u32*)HOST(child->flags_2C);
            *flags = *flags ^ 8;
        }
    }
    if (root->enabled_E0 != 0) {
        ActorDrawAttachmentsChild* child = CHILD(root->child_88);
        if (child != 0) {
            u32* flags = (u32*)HOST(child->flags_2C);
            *flags = *flags ^ 8;
        }
    }

    route_object_push_draw_context(target);
    /* Push the matrix stack; render_matrix_pop below pops it. */
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();

    if (root->enabled_94 != 0) {
        render_texture_select_list(HOST(root->value_D8));
        /* Load the captured slot matrix as the current matrix. */
        render_matrix_copy(0, root->matrix_98);
        model_draw_with_staged_command(target->draw, root->payload_DC);
    }
    if (root->enabled_12C != 0) {
        render_texture_select_list(HOST(root->value_170));
        render_matrix_copy(0, root->matrix_130);
        model_draw_with_staged_command(target->draw, root->payload_174);
    }
    if (root->enabled_E0 != 0) {
        render_texture_select_list(HOST(root->value_124));
        render_matrix_copy(0, root->matrix_E4);
        model_draw_with_staged_command(target->draw, root->payload_128);
    }

    render_matrix_pop();
    draw_context_pop(0);

    player_input_diverted = saved;
    (*(ActorDrawAttachmentsRoot* *)&attachment_draw_root) = 0;
    return;

    /* No slot enabled: plain draw with player_input_diverted zeroed (value_1C not tested). */
fallback:
    {
        void* fallback_saved = player_input_diverted;
        player_input_diverted = 0;
        player_object_draw(target);
        player_input_diverted = fallback_saved;
    }
}

/* --- 0x8015F654: ends the actor's pose link (record at +0x1D8, read by attached_actor_pose) --- */

/*
 * Ends the actor's pose link (record at +0x1D8, read by attached_actor_pose): an
 * active link (state 1 or 3) runs one pose update in state 2, then goes to
 * state 0 and clears the root's +0x16C flag.
 */
void pose_link_end(PoseLinkEndRoot* root) {
    PoseLinkEndChild* child = ((PoseLinkEndChild *)skies_host_address(root->child_1D8));

    if (child != 0) {
        s32 state = child->state_178;
        if (state == 1 || state == 3) {
            child->state_178 = 2;
            attached_actor_pose(root);
            child->state_178 = 0;
            root->flag_16C = 0;
        }
    }
}
