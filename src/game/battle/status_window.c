/*
 * status_window: the battle status window, and resolving an actor's queued actions..
 */

#include "battle_setup.h"
#include "battle_stage_files.h"
#include "battle_camera.h"
#include "guest.h"
#include "battle_stage.h"
#include "task.h"
#include "battle_object.h"
#include "battle_resource.h"
#include "widescreen_pin.h" /* skies: --widescreen edge pins */
#include "battle_globals.h"
#include "battle_data.h"
#include "battle_command.h"
#include "battle_slot.h"
#include "battle_party.h"
#include "enemy_move.h"
#include "coloured_vertex.h"

typedef signed short s16;
typedef signed int s32;
typedef float f32;
typedef unsigned int u32;
typedef signed char s8;
typedef double f64;
typedef unsigned short u16;
typedef unsigned char u8;

typedef struct BattleStatusWindowAvoidOverlapObj {
    s32 flags;
    s32 active;
    s32 type;
    char padC[4];
    s16 index;
    s16 state;
    char pad14[0x44];
    f32 value58;
    f32 value5C;
    char pad60[4];
    f32 value64;
    char pad68[8];
    s16 count70;
} BattleStatusWindowAvoidOverlapObj;

typedef struct Vec2f {
    f32 x, y;
} Vec2f;

typedef struct Matrix34 {
    f32 m[3][4];
} Matrix34;

typedef struct BattleNameLabelPlaceObj {
    u32 flags;
    s32 state;
    s32 field_08;
    s16 field_0C;
    s16 field_0E;
    s16 mode;
    s16 field_12;
    s32 field_14;
    char pad_18[0x34];
    f32 x;
    f32 y;
    f32 z;
    f32 target_x;
    f32 target_y;
    f32 target_z;
    f32 field_64;
    f32 delta_y;
    char pad_6C[0x1C];
    f32 output_x;
    f32 output_y;
    char pad_90[0x164];
    void *owner;
    s16 field_1F8;
} BattleNameLabelPlaceObj;

typedef struct BattleStatusWindowBuildEntriesEntry {
    char pad0[0x1A];
    s16 state;
    char pad1[2];
    s16 mode;
    char pad2[2];
    u8 id;
    char pad3[1];
} BattleStatusWindowBuildEntriesEntry;

typedef struct BattleStatusWindowBuildEntriesObject {
    char pad0[8];
    s32 active;
    char padC[4];
    s16 state;
    s16 mode;
    char pad14[0x28];
    u16 flags3C;
    u16 flags3E;
    u16 flags40;
    char pad42[0x2A];
    s16 value6C;
    char pad6E[0x2E];
    BattleStatusWindowBuildEntriesEntry entries[8];
} BattleStatusWindowBuildEntriesObject;

typedef struct BattleStatusWindowTaskWindow {
    u32 flags_00;
    s32 visible_04;
    s32 alive_08;
    f32 height_0C;
    s16 slot_10;
    s16 layout_12;
    s32 step_14;
    s32 direction_18;
    s32 pending_1C;
    f32 shown_20;
    f32 speed_24;
    s32 target_28;
    s32 maximum_2C;
    u8 pad_30[8];
    s32 pending_target_38;
    u16 blink_3C;
    u16 blink_3E;
    u16 blink_mask_40;
    s16 timer_42;
    s16 fade_44;
    s16 fade_frames_46;
    s16 fade_delay_48;
    s16 mode_4A;
    f32 position_4C[3];
    u8 pad_58[0x10];
    f32 lift_68;
    s16 value_6C;
    s16 alpha_6E;
    s16 other_count_70;
    s16 value_72;
    GuestPtr textures_74;
    char text_78[0x10];
    f32 x_88;
    f32 y_8C;
    u8 pad_90[8];
    GuestPtr textures_98;
    u8 pad_9C[0x148];
    f32 ratio_1E4;
    f32 height_1E8;
    s16 value_1EC;
    s16 sign_1EE;
    u8 alpha_1F0;
    u8 pad_1F1[3];
    u8 pad_1F4[4];
    void *owner_1F8;            /* retail +0x1F4 */
    s16 kind_200;               /* retail +0x1F8 */
    u8 pad_202[2];
    s16 count_204;              /* retail +0x1FC */
    s16 armed_206;              /* retail +0x1FE */
    s16 timer_208;              /* retail +0x200 */
    u8 pad_20A[2];
} BattleStatusWindowTaskWindow;

typedef struct BattleSharedModelLoadRecord {
    u8 pad_00[0x20];
    GuestPtr table_20;
    u8 pad_24[0x44];
} BattleSharedModelLoadRecord;

typedef struct BattleSharedModelLoadModel {
    u32 count_00;
    GuestPtr records_04;
} BattleSharedModelLoadModel;

typedef struct BattleDrawConnectorContext {
    u32 words[10];
} BattleDrawConnectorContext;

typedef struct {
    u8 pad0[0x72];
    s16 table_index;
    GuestPtr table;
    u8 pad78[0x188];
    s16 state;
} BattleDrawSlotPanelsObject;

typedef struct {
    char pad0[0x72];
    s16 chance;
    s16 value0;
    s16 value1;
} BattleEnemyRollDropRowEntry;

typedef int (*BattleEnemyRollDropRowHandler)(void);

typedef struct {
    char pad0[0x1e];
    u16 field_1e;
    u16 field_20;
} BattleMemberRetireDefeatedSub;

typedef struct Effect {
    s16 target;
    u8 pad2[4];
    s16 kind;
    int amount, other;
} Effect;

typedef struct {
    char pad0[0x24];
    void *sub;
} BattleMemberStartDeltasEntry;

typedef struct {
    char pad0[0x3c];
    int value_3c;
} BattleMemberStartDeltasSub;

typedef struct {
    char pad0[0x46];
    short field_46;
} BattleEffectDamageAndClearStatus40000Inner;

typedef struct {
    char pad0[0x24];
    BattleEffectDamageAndClearStatus40000Inner* inner;
} BattleEffectDamageAndClearStatus40000Outer;

typedef struct {
    char pad0[0x3c];
    int target_value;
} BattleEffectSetStatus40000HeldObjSub;

typedef struct {
    char pad0[0x8];
    int value_delta;
} BattleEffectHandlerKind77State;

typedef struct {
    char pad0[0x44];
    short timer;
} BattleEffectHandlerKind77Sub;

typedef struct {
    char pad0[0x46];
    short timer;
} BattleEffectHandlerKind72ObjSub;

typedef struct {
    char pad0[0x8];
    int value_delta;
    int byte_delta;
} BattleEffectHandlerKind5051State;

typedef struct {
    char pad[0x8];
    int value_delta;
} BattleEffectHandlerKind4849State;

typedef struct {
    s16 state_00;
    s16 timer_02;
    u32 flags_04;
    s32 amount_08;
} BattleEffectHealPartyElseDamageInput;

typedef struct {
    s16 state;
    s16 timer;
    char pad4[4];
    s32 amount;
} BattleMemberResetTransientFlagsInput;

typedef struct BattleEffectAddSpiritSetStatus1Input {
    char pad_0[8];
    s32 delta_8;
} BattleEffectAddSpiritSetStatus1Input;

typedef struct BattleEffectAddSpiritInput {
    char pad_0[8];
    s32 delta;
} BattleEffectAddSpiritInput;

typedef struct BattleEffectSetStatus40000Inner {
    char pad_0[0x3C];
    int field_3C;
} BattleEffectSetStatus40000Inner;

typedef struct {
    short field_0;
    short field_2;
    char pad4[4];
    int field_8;
} BattleEffectHealAndClearStatusesInput;

typedef struct {
    char pad0[0x34];
    short field_34[6];
    char pad40[0x20];
    short field_60[16];
    char pad80[0xa];
    short field_8a[5];
    char pad94[0xc];
    short field_a0[6];
} BattleRecordZeroModifiersObj;

typedef struct {
    s16 field_0;
    s16 field_2;
    char pad4;
    s8 field_5;
    u8 field_6;
    char pad7;
    s16 field_8;
    s16 field_a;
    char padc[0x1c];
    s16 field_28[6];
    s16 field_34[6];
    s16 field_40[16];
    s16 field_60[16];
    s16 field_80[5];
    s16 field_8a[5];
    s16 field_94[6];
    s16 field_a0[6];
    char padac[0xc];
    s8 field_b8;
    s8 field_b9;
    s16 field_ba;
    s16 field_bc[6];
    s16 field_c8[16];
    s16 field_e8[5];
    s16 field_f2[6];
} BattleRecordRecomputeDerivedStatsObj;

typedef struct {
    char pad0[2];
    s16 field_2;
    char pad4[4];
    int field_8;
} BattleEffectDamageMemberObjInput;

typedef struct {
    char pad0[0x3c];
    int field_3c;
    int field_40;
} BattleEffectApplyToSlotObjInner;

typedef struct {
    char pad0[0x24];
    BattleEffectApplyToSlotObjInner* inner;
} BattleEffectApplyToSlotObjOuter;

typedef struct {
    s16 field_0;
    s16 field_2;
    s16 field_4;
    s16 field_6;
    int field_8;
    int field_c;
} BattleEffectApplyToSlotObjCmd;

typedef struct {
    char pad0[0x24];
    BattleObject *mid;
} BattleActorResolveQueuedActionsObjContext;

typedef struct BattleActorApplyActionValueState {
    s8 index;
    char pad_01[0x33];
    s16 action;
    char pad_36[2];
    s32 value;
    s16 queued_actions[3];
    s8 state;
    char pad_43[0xAD];
    u32 flags;
} BattleActorApplyActionValueState;

typedef struct BattleActorApplyActionValueHolder {
    char pad_00[0x4C];
    BattleActorApplyActionValueState *state;
} BattleActorApplyActionValueHolder;

typedef struct BattleActorResolveQueuedActionsSecondState {
    u8 index;
    char pad_01[0x3B];
    s16 actions[3];
    u8 selected;
    char pad_43[0xA9];
    u32 flags_ec;
    u32 flags_f0;
    u32 flags_f4;
    char pad_f8[0xE4];
    GuestPtr action_data;
} BattleActorResolveQueuedActionsSecondState;

typedef struct BattleActorResolveQueuedActionsSecondMiddle {
    char pad_00[0x4C];
    BattleActorResolveQueuedActionsSecondState *state;
} BattleActorResolveQueuedActionsSecondMiddle;

typedef struct Middle {
    u8 pad0[0x3C];
    u32 flags;
    u8 pad40[0xC];
    BattleState *state;
} Middle;

typedef struct BattleActorApplyActionEventMiddle {
    char pad_00[0x44];
    s16 slot_44;
    s16 slot_46;
    s16 slot_48;
    char pad_4A[2];
    BattleState *state_4C;
} BattleActorApplyActionEventMiddle;

typedef struct BattleActorReadActionFlagsInner {
    unsigned char pad00[0x32];
    s16 value32;
    unsigned char pad34[0x1DC - 0x34];
    GuestPtr field1DC;
} BattleActorReadActionFlagsInner;

typedef struct BattleActorReadActionFlagsMiddle {
    unsigned char pad00[0x3C];
    u32 flags3C;
    unsigned char pad40[0x4C - 0x40];
    BattleActorReadActionFlagsInner *inner4C;
} BattleActorReadActionFlagsMiddle;

typedef struct BattleObjectCollectRespondersInner {
    u8 kind_00;
    u8 pad_01[3];
    u8 target_04;
} BattleObjectCollectRespondersInner;

typedef struct BattleObjectCollectRespondersState {
    u8 pad_00[0x4C];
    BattleObjectCollectRespondersInner *inner_4C;
} BattleObjectCollectRespondersState;

typedef struct BattleObjectCollectRespondersPair {
    u32 flags_00;
    s32 kind_04;
} BattleObjectCollectRespondersPair;

typedef struct BattleActorCollectFlagsMiddle {
    unsigned char pad_00[0x3C];
    u32 flags_3C;
    unsigned char pad_40[0x0C];
    BattleState *inner_4C;
} BattleActorCollectFlagsMiddle;

typedef struct BattleMusicStepQueueAdvanceEntry {
    u32 flags_00;
    u32 pad_04;
    u32 first_08;
    u32 second_0C;
    u8 pad_10[0x14];
} BattleMusicStepQueueAdvanceEntry;

typedef struct BattleMusicStepQueueAdvanceStep {
    u16 id_00;
    s16 delay_02;
} BattleMusicStepQueueAdvanceStep;

typedef struct BattleMusicStepQueueAdvanceTrack {
    s16 position_00;
    u8 pad_02[2];
    BattleMusicStepQueueAdvanceStep *steps_04;
} BattleMusicStepQueueAdvanceTrack;

typedef struct BattleMusicStepQueueAdvanceQueue {
    u8 pad_00[4];
    s16 countdown_04;
    u8 pad_06[6];
    BattleMusicStepQueueAdvanceTrack tracks_0C[1];
} BattleMusicStepQueueAdvanceQueue;

typedef struct BattleStateFlagsAllSetForRowMasks {
    u32 masks[3][10];
} BattleStateFlagsAllSetForRowMasks;

typedef struct BattleFrameEndRecord {
    u8 pad_00[8];
    u32 resource_08;
    u8 pad_0C[0x18];
} BattleFrameEndRecord;

typedef struct BattleQueueCharacterModelsState {
    s16 mode_00;
    s16 value_02;
} BattleQueueCharacterModelsState;

typedef struct BattleRegisterCharacterModelsState {
    s16 value_00;
    s16 value_02;
    s32 resources[0x80];
} BattleRegisterCharacterModelsState;

typedef struct ObjectState {
    s16 value_00;
    s16 value_02;
} ObjectState;

typedef struct BattleRegisterEnemyModelLinksObjectState {
    unsigned char pad_00[2];
    s16 value_02;
} BattleRegisterEnemyModelLinksObjectState;

typedef struct BattleDeferredQueueAppendNode BattleDeferredQueueAppendNode;
typedef struct BattleDeferredQueueAppendNode {
    void *callback;
    void *argument;
    BattleDeferredQueueAppendNode *previous;
    BattleDeferredQueueAppendNode *next;
    int flags;
} BattleDeferredQueueAppendNode;

typedef void (*BattleDeferredQueueRunCallback)(void *argument);

typedef struct BattleDeferredQueueRunNode BattleDeferredQueueRunNode;
typedef struct BattleDeferredQueueRunNode {
    BattleDeferredQueueRunCallback callback;
    void *argument;
    BattleDeferredQueueRunNode *previous;
    BattleDeferredQueueRunNode *next;
    u32 flags;
} BattleDeferredQueueRunNode;

typedef struct BattleFieldStateResetRuntime {
    u8 pad_00[0x88];
    u32 flags_88;
} BattleFieldStateResetRuntime;

typedef struct BattleResourcesCountPendingRecord {
    u8 pad_00[0x04];
    void *owner_04;
    u8 pad_08[0x10];
    s32 key_18;
} BattleResourcesCountPendingRecord;

typedef struct BattleIntroTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    s32 *payload_24;
} BattleIntroTaskTask;

typedef struct BattleIntroTaskRecord {
    u32 flags_00;
    u8 pad_04[0x20];
} BattleIntroTaskRecord;

typedef struct BattleMainCreateTaskNode {
    char pad00[0x24];
    void *payload24;
} BattleMainCreateTaskNode;

typedef struct BattleFrameRunTasksNode BattleFrameRunTasksNode;
typedef struct BattleFrameRunTasksNode {
    void (*callback)(void *);
    void *object;
    char pad_08[4];
    BattleFrameRunTasksNode *next;
} BattleFrameRunTasksNode;

typedef struct BattleSlotStatusCodeArg {
    u8 index_0;
} BattleSlotStatusCodeArg;

typedef struct {
    u8 pad0[0x4];
    u8 unk4;
    u8 pad5[0x1];
    s16 unk6;
    s16 unk8;
    u8 padA[0x16];
    s16 unk20;
    u8 pad22[0xCA];
    u32 flags;
} BattlePairTaskLaunchLeftInner;

typedef struct {
    u8 unk0;
} BattlePairTaskLaunchLeftRight_inner;

typedef struct {
    u8 pad0[0x4C];
    BattlePairTaskLaunchLeftInner *unk4C;
} BattlePairTaskLaunchLeftActor_data;

typedef struct {
    u8 pad0[0x4C];
    BattlePairTaskLaunchLeftRight_inner *unk4C;
} BattlePairTaskLaunchLeftRight_actor_data;

typedef struct {
    u8 pad0[0x24];
    BattlePairTaskLaunchLeftActor_data *unk24;
} BattlePairTaskLaunchLeftActor;

typedef struct {
    u8 pad0[0x24];
    BattlePairTaskLaunchLeftRight_actor_data *unk24;
} BattlePairTaskLaunchLeftRight_actor;

typedef struct {
    BattlePairTaskLaunchLeftActor *actor0;
    BattlePairTaskLaunchLeftRight_actor *actor4;
    s16 timer;
    s16 x;
    s16 y;
} BattlePairTaskLaunchLeftWork;

typedef struct {
    u8 pad0[0x18];
    u8 flags18;
    u8 state;
    u8 pad1A[0xA];
    BattlePairTaskLaunchLeftWork *work;
} BattlePairTaskLaunchLeftObj;

typedef struct {
    u8 pad0[0x24];
    BattleObject *unk24;
} BattlePairTaskLaunchBothActor;

typedef struct {
    BattlePairTaskLaunchBothActor *actor0;
    BattlePairTaskLaunchBothActor *actor4;
    s16 timer;
} BattlePairTaskLaunchBothWork;

typedef struct {
    u8 pad0[0x18];
    u8 flags18;
    u8 state;
    u8 pad1A[0xA];
    BattlePairTaskLaunchBothWork *work;
} BattlePairTaskLaunchBothObj;

typedef struct BattleWorkTaskCreateDerivedPayload {
    void *source_00;
    void *resolved_04;
    u16 state_08;
    s16 value_0A;
    s16 value_0C;
    u16 state_0E;
} BattleWorkTaskCreateDerivedPayload;

typedef struct BattleWorkTaskCreatePayload {
    void *resolved_00;
    void *source_04;
    u16 state_08;
    s16 value_0A;
    s16 value_0C;
    u16 state_0E;
} BattleWorkTaskCreatePayload;

typedef struct Obj315FCData {
    s8 index;
} Obj315FCData;

typedef struct Obj315FCInner {
    char pad0[0x10];
    GuestPtr path;
    char pad14[0x38];
    Obj315FCData *data;
} Obj315FCInner;

typedef struct Obj315FCLoopState {
    Obj315FCData *data;
    SkiesTask **table;
} Obj315FCLoopState;

typedef struct BattleActorStartActionWorkSource {
    char pad_00[0x3C];
    s16 value_3C;
    s16 value_3E;
    s16 value_40;
} BattleActorStartActionWorkSource;

typedef struct BattleActorStartActionWorkInner {
    char pad_00[0x4C];
    BattleActorStartActionWorkSource *source_4C;
} BattleActorStartActionWorkInner;

typedef struct BattleActorStartActionWorkPayload {
    s8 action_00;
    char pad_01;
    s16 value_02;
    s16 value_04;
    s16 value_06;
    char pad_08[4];
    SkiesTask *context_0C;
} BattleActorStartActionWorkPayload;

typedef struct BattleActorStartActionWorkNode {
    char pad_00[0x24];
    BattleActorStartActionWorkPayload *payload_24;
} BattleActorStartActionWorkNode;

typedef struct BattleActorActionWorkItemSource {
    s8 id_00;
    char pad_01[0x37];
    s32 amount_38;
    s16 actions_3C[3];
    char pad_42[6];
    s8 other_id_48;
    char pad_49[7];
    s32 flags_50;
    char pad_54[0x1C];
    s32 ready_70;
    char pad_74[0x7C];
    u32 flags_F0;
    char pad_F4[0xE8];
    GuestPtr live_1DC;
} BattleActorActionWorkItemSource;

typedef struct BattleActorActionWorkItemPath {
    char pad_00[0x10];
    char name_0C[1];
} BattleActorActionWorkItemPath;

typedef struct BattleActorActionWorkItemInner {
    char pad_00[0x10];
    GuestPtr path_10;
    char pad_14[0x38];
    BattleActorActionWorkItemSource *source_4C;
} BattleActorActionWorkItemInner;

typedef struct BattleActorActionWorkItemContext {
    char pad_00[0x24];
    BattleActorActionWorkItemInner *inner_24;
} BattleActorActionWorkItemContext;

typedef struct BattleActorActionWorkItemPayload {
    s8 action_00;
    s8 actor_id_01;
    s16 actions_02[3];
    s16 timer_08;
    char pad_0A[2];
    BattleActorActionWorkItemContext *context_0C;
} BattleActorActionWorkItemPayload;

typedef struct BattleActorActionWorkItemTask {
    char pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    char pad_1A[0xA];
    BattleActorActionWorkItemPayload *payload_24;
} BattleActorActionWorkItemTask;

typedef struct BattleActorActionWorkItemOwnerInner {
    char pad_00[0x3C];
    u32 flags_3C;
} BattleActorActionWorkItemOwnerInner;

typedef struct Inner {
    unsigned char pad_00[0x3C];
    u32 flags_3C;
} Inner;

typedef struct BattleActorReleaseVertexTableState {
    char pad_00[0x06];
    s16 mode_06;
    char pad_08[0xE4];
    u32 flags_EC;
    u32 flags_F0;
    char pad_F4[0x100];
    GuestPtr resource_1F4;
} BattleActorReleaseVertexTableState;

typedef struct BattleActorReleaseVertexTableMiddle {
    char pad_00[0x4C];
    BattleActorReleaseVertexTableState *state_4C;
} BattleActorReleaseVertexTableMiddle;

typedef struct BattleNinjaTreeWriteMaterialWordNode {
    char pad_00[0x2C];
    GuestPtr child_2C;
    GuestPtr child_30;
} BattleNinjaTreeWriteMaterialWordNode;

typedef struct Work {
    char pad[0x58];
    int identifier;
    int mask;
} Work;

typedef struct MaskEntry {
    int identifier;
    int mask;
} MaskEntry;

typedef struct Color { u8 red; u8 green; u8 blue; u8 alpha; } Color;

typedef struct RenderState { u32 values[10]; } RenderState;

typedef struct EffectPacket {
    u32 header; Vec3f position; Vec3f direction;
    u32 field_1c; u32 field_20; u32 field_24;
    f32 lower; f32 upper; u32 resource; s16 count;
    u16 state_36; u16 state_38; u16 state_3a;
    Color colors[4]; void *owner;
} EffectPacket;

typedef struct EffectSource {
    u32 field_00; u32 field_04; GuestPtr field_08; u32 field_0c;
    u32 field_10; u32 field_14; u32 field_18; Vec3f position;
    u32 field_28; u32 field_2c; u32 field_30; f32 scale;
} EffectSource;

typedef struct BattleDrawColouredLineColor {
    u8 bytes[4];
} BattleDrawColouredLineColor;

typedef struct BattleDrawColouredLinePacket {
    Vec3f *positions;
    u32 *colors; /* packed ARGB words */
    void *extra;
    u32 count;
} BattleDrawColouredLinePacket;

_Static_assert(__builtin_offsetof(BattleStatusWindowTaskWindow, textures_74) == 0x74, "retail +0x74");
_Static_assert(__builtin_offsetof(BattleStatusWindowTaskWindow, textures_98) == 0x98, "retail +0x98");
_Static_assert(__builtin_offsetof(BattleStatusWindowTaskWindow, ratio_1E4) == 0x1E4, "retail +0x1E4");
_Static_assert(__builtin_offsetof(BattleStatusWindowTaskWindow, alpha_1F0) == 0x1F0, "retail +0x1F0");
_Static_assert(__builtin_offsetof(BattleStatusWindowTaskWindow, owner_1F8) == 0x1F8, "battle_status_window_create_or_reset's host owner");
_Static_assert(__builtin_offsetof(BattleStatusWindowTaskWindow, kind_200) == 0x200, "battle_status_window_create_or_reset's host kind");
_Static_assert(sizeof(BattleStatusWindowTaskWindow) == 0x210, "battle_status_window_create_or_reset allocates 0x210 host bytes");
_Static_assert(sizeof(BattleSharedModelLoadRecord) == 0x68, "model records are 0x68 bytes");
_Static_assert(__builtin_offsetof(BattleDrawSlotPanelsObject, state) == 0x200, "battle_status_window_create_or_reset's host kind (retail +0x1F8)");
_Static_assert(__builtin_offsetof(BattleActorResolveQueuedActionsSecondState, action_data) == 0x1DC, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleActorResolveQueuedActionsSecondMiddle, state) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(Middle, state) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleActorApplyActionEventMiddle, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleActorReadActionFlagsInner, field1DC) == 0x1DC, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleActorReadActionFlagsMiddle, inner4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleActorCollectFlagsMiddle, inner_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleFrameEndRecord) == 0x24, "an input record is 0x24 bytes");
_Static_assert(__builtin_offsetof(BattleMainCreateTaskNode, payload24) == __builtin_offsetof(SkiesTask, slots),
               "the payload is slot 0 of the host task header");
_Static_assert(__builtin_offsetof(Obj315FCInner, path) == 0x10, "the battle object keeps retail offsets below +0x4C");
_Static_assert(__builtin_offsetof(Obj315FCInner, data) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleActorStartActionWorkPayload) == 0x18, "the payload's host view is 0x18 bytes");
_Static_assert(__builtin_offsetof(BattleActorStartActionWorkInner, source_4C) == 0x50, "the battle state is host +0x50");
_Static_assert(__builtin_offsetof(BattleActorStartActionWorkNode, payload_24) == __builtin_offsetof(SkiesTask, slots),
               "the payload is slot 0 of the host task header");
_Static_assert(__builtin_offsetof(BattleActorActionWorkItemPath, name_0C) == __builtin_offsetof(BattleResourceNode, name_10), "BattleResourceNode");
_Static_assert(__builtin_offsetof(BattleActorActionWorkItemSource, live_1DC) == 0x1DC, "the state's +0x1DC is retail");
_Static_assert(__builtin_offsetof(BattleActorActionWorkItemInner, source_4C) == 0x50, "the battle state is host +0x50");
_Static_assert(__builtin_offsetof(BattleActorActionWorkItemContext, inner_24) == __builtin_offsetof(SkiesTask, slots),
               "the battle object is slot 0 of the host task header");
_Static_assert(__builtin_offsetof(BattleActorActionWorkItemTask, payload_24) == __builtin_offsetof(SkiesTask, slots),
               "the payload is slot 0 of the host task header");
_Static_assert(__builtin_offsetof(BattleActorActionWorkItemPayload, context_0C) == 0x10, "battle_actor_start_action_work allocates this host view");
_Static_assert(__builtin_offsetof(BattleActorReleaseVertexTableState, flags_EC) == 0xEC, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleActorReleaseVertexTableState, resource_1F4) == 0x1F4, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleActorReleaseVertexTableMiddle, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleNinjaTreeWriteMaterialWordNode, child_2C) == 0x2C, "child at retail +0x2C");
_Static_assert(__builtin_offsetof(BattleNinjaTreeWriteMaterialWordNode, child_30) == 0x30, "sibling at retail +0x30");
_Static_assert(__builtin_offsetof(Work, identifier) == __builtin_offsetof(BattleObject, tail_58), "the resource id is the retail tail at host +0x58");
_Static_assert(__builtin_offsetof(EffectSource, position) == 0x1C, "the source keeps the retail model reference layout");
_Static_assert(__builtin_offsetof(EffectSource, scale) == 0x34, "the source keeps the retail model reference layout");
_Static_assert(__builtin_offsetof(EffectPacket, count) == 0x34, "the packet matches battle_draw_camera_facing_quad's view");
_Static_assert(__builtin_offsetof(EffectPacket, colors) == 0x3C, "the packet matches battle_draw_camera_facing_quad's view");

extern u32 battle_slot_panel_colors[][2];
extern char battle_shared_model_directory[];
extern char battle_shared_model_name[];
extern const BattleStateFlagsAllSetForRowMasks battle_row_flag_masks;
extern char battle_party_piece_model_format[];
extern char battle_enemy_model_link_format[];
extern EnemyMove enemy_moves[];
extern u32 battle_slot_panel_texts[];
extern void (*battle_effect_handlers[])(Effect *, s16);
extern BattleEnemyRollDropRowHandler battle_drop_chance_predicates[];
extern void* battle_kind_task_callbacks[];
extern MaskEntry battle_resource_draw_masks[];
extern float status_quad_vertices[24];
extern BattleStatusWindowAvoidOverlapObj *battle_status_windows[];
extern BattleMusicStepQueueAdvanceQueue battle_music_step_queue;
extern s32 battle_two_pass_state[];
extern s32 lbl_80309118[];
extern Vec3f lbl_80309168;
extern BattleCommandRecord battle_command_records[];
extern SkiesTask *battle_piece_tasks[];
extern BattleSlotMotion battle_slots[];
extern BattleSetup battle_setup;
extern BattleStageFiles battle_stage_files;
extern s16 battle_slot_characters[];
extern SkiesBattleMember* battle_members[];
extern void *battle_character_tasks[];
extern BattleStageState battle_stage_state;
extern BattleCameraGlobals battle_camera_globals;
extern BattleGlobals battle_state;
extern BattleMusicStepQueueAdvanceEntry pad_inputs[];
extern BattleFieldStateResetRuntime event_flag_bits;
extern s16 target_box_pulse;
extern s32 battle_target_box_pulse_direction;
extern int battle_secondary_render_flags;
extern void *status_window_textures;
extern s32 battle_intro_event9_frames;
extern int battle_draw_mask_saved;
extern void *battle_workspace_snapshot;
extern s32 lbl_803472F0;
extern s32 battle_debug_flags;
extern s32 lbl_803472F8;
extern s32 battle_previous_selected_slot;
extern s32 battle_selected_slot;
extern s32 battle_turn_slot;
extern u8 acting_battle_slot;
extern s32 current_battle_phase;
extern s16 battle_slot_wait_bits;
extern s32 battle_mode_state;
extern BattleParty *party_spirit;
extern SkiesTask *battle_debug_root;
extern void *battle_resource_registry;
extern s32 active_pad_index;
extern void *task_layer4;
extern char battle_status_step_zero_text[];
extern char battle_status_step_format[];
extern const s16 battle_reaction_modes[2];
extern const char battle_queue_character_models_format[];
extern const char battle_register_character_models_format[];

extern s16 battle_action_id_range_group(int value);
extern void battle_match_dispatch_list_nodes(void *actor, s32 first, s32 second, void *third, void *list);
extern int battle_resource_register_id(void *entries, s32 key, s32 payload);
extern void battle_resource_load_common_tables(void);
extern f32 battle_vector_magnitude(Vec3f *value);
extern void battle_stage_load_models_and_buffers(void);
extern s8 battle_e99_resources_register(void *entries, char *name, int value_02, int value_00, s32 resource);
extern void battle_slot_update_low_value_flag(int index);
extern void battle_slot_advance_accumulator(int index);
extern void battle_camera_copy_target(Vec3f *out);
extern void battle_camera_copy_eye(Vec3f *out);
extern void battle_camera_create_target_task(void);
extern void battle_camera_apply_body(void);
extern void battle_objects_dispatch_missing_capabilities(void);
extern int battle_slot_status_bits(u8, u32);
extern void battle_slot_group_dispatch_capabilities(int enemies_wide);
extern void battle_slot_dispatch_missing_capabilities(int index);
extern void battle_members_copy_colours(void);
extern void battle_member_copy_colour(int index);
extern s16 battle_texture_find_by_prefix(void *table, signed char *text);
extern void battle_frame_end_hook_empty(void);
extern s32 battle_character_exists_s8(s8 value);
extern int battle_character_exists(int value);
extern s32 battle_actor_state_not_10_17_1d(SkiesTask *object);
extern s8 battle_side_with_characters_left(void);
extern void battle_character_finish_history_entry(BattlePairTaskLaunchLeftRight_inner *inner);
extern s32 battle_characters_on_opposite_sides(u8 id_wide, BattlePairTaskLaunchLeftActor *actor);
extern void battle_character_record_history_value(BattleState *state);
extern SkiesTask *battle_character_resolve_partner(SkiesTask *);
extern s8 battle_actor_move_finished(BattlePairTaskLaunchLeftActor *actor);
extern void battle_character_face_character(u8 first_id_wide, u8 slot_unsigned);
extern s16 battle_actor_find_record_with_callback(BattleObject *middle, int mode, int sentinel, int skip_side_effects);
extern s32 battle_actor_route_state_eligible(SkiesTask *object);
extern void battle_actor_commit_pending_mode(BattleState *);
extern void battle_actor_effective_mode(SkiesTask *object, s16 *type, s16 *subtype);
extern s8 battle_name_classify_six_pairs(char *value);
extern int battle_character_apply_mode_by_id(u8, int, s16);
extern int battle_character_switch_event_by_id(u8, s16, int);
extern void *battle_character_find_by_id(u8);
extern SkiesTask *battle_character_find_by_id_or_first(int index);
extern void battle_character_attach_records(char *path, char *name);
extern s16 battle_slot_activity_mode(s32 index_wide);
extern void battle_status_window_set_pending_step(s16 index, s32 value);
extern void battle_status_window_clear_or_latch_mask(s16 index, unsigned short mask, s32 mode);
extern void battle_status_window_setters(int value, u16 other);
extern void battle_status_window_set_activity(s32 index_wide, int mode_wide, s32 value1, s32 value2);
extern void battle_status_window_set_state(int value, int state);
extern void battle_status_window_clear_all_activity(void);
extern void battle_status_window_clear_activity(s16 index);
extern void battle_status_window_mark_active(int index);
extern void battle_draw_camera_facing_quad(EffectPacket *packet, s16 index, void *transform, int mode);
extern void battle_texture_list_select_clamped(void *table, s16 index);
extern BattleActorStartActionWorkNode *battle_task_node_create_counted(void (*callback)(void));
extern void battle_member_action_sound_publish(BattleState *, u8);
extern void battle_route_event_create_for_state(SkiesTask *object, u8 action);
extern void battle_parse_save_command_name(char *name, s32 *result);
extern void battle_rumble_packet_flush(void);
extern void battle_string_strip_extension(char *name);
extern void arena_allocate_filled(void *out, int size, int value);
extern void battle_character_load_records_from_registry(char *path, char *name);
extern s16 battle_cupil_models_register(SkiesTask *object, s32 count);
extern int battle_target_is_special_model(s32 target);
extern void battle_cupil_model_name(char *name);
extern int battle_cupil_model_index(s16 object_index);
extern void battle_float_states_init(void);
extern void battle_light_registry_reset(void);
extern void battle_resource_entries_clear(void);
extern void battle_queue_crew_archive(void);
extern void battle_queue_model_archives(s32 mode_wide, s32 arg_wide);
extern void battle_resource_directory_prefix(char *path, char *name);
extern void battle_resource_node_destroy(void *resource, s32 mode);
extern s32 battle_resources_ready(void);
extern s16 battle_resources_pending_total(s32);
extern s32 battle_registry_resources_loaded(void);
extern void battle_start_resource_table_loader(void);
extern int battle_start_character_file_loader(void);
extern void battle_registry_register_name(void *entries, const char *name, s32 owner);
extern short battle_resource_node_from_memory(void *path, void *name, BattleResourceNode **resource, void *handle);
extern short battle_resource_node_find_or_load_empty(void *path, void *name, BattleResourceNode **resource);
extern void battle_resource_allocate_lists(void);
extern void battle_vector_copy(Vec3f *source, Vec3f *destination);
extern int battle_character_restart_looping_motion(SkiesTask *root);
extern int battle_character_record_flag_80000(SkiesTask *root);
extern void battle_motion_matrix_reset_list(void);
extern s16 battle_resource_class_byte(int subtype);
extern s16 battle_weapon_class_byte(int subtype);
extern s16 battle_slot_command_class(s32 index);
extern s32 battle_slot_payload_pointer(s32 index);
extern void battle_slot_apply_pending_effect(int index, int action);
extern s32 draw_context_pop(void *state);
extern s32 draw_context_push(const void *state);
extern void draw_context_init_default(BattleDrawConnectorContext *context);
extern void fade_start_from_black(f32 value);
extern void deferred_replay_sorted(int value);
extern void video_end_frame(void);
extern void boot_set_depth_state_and_quad(void);
extern f32 screen_depth_map_range(f32 value);
extern void debug_print_compiled_out(const char *format, ...);
extern void arena_free_list0_clone(BattleEffectApplyToSlotObjCmd* cmd);
extern BattleEffectApplyToSlotObjCmd* arena_allocate_tracked(int size);
extern void arena_move_to_list(int mode, void *handle);
extern int colour_is_translucent(u32 color);
extern void status_window_draw_layout(BattleStatusWindowTaskWindow *window, void *resource, s16 layout);
extern void task_run_scheduler_pass(void);
extern BattleMainCreateTaskNode *task_set_task(void *pool, void (*callback)(void));
extern void capture_copy_frame(void);
extern void capture_release_texture(void);
extern void capture_find_or_setup_texture(s32 value);
extern void texture_cache_register_list(void *model);
extern void texture_cache_reset(s32 unused);
extern void camera_reset_module(void);
extern void chunk_edit_write_material_words(BattleNinjaTreeWriteMaterialWordNode *object, int flags, int first, int second, int layer, int unused);
extern s32 fn_8025CB24(char *destination, const char *format, ...);
extern int game_rand(void);
extern char *fn_8025F120(char *destination, const char *source);
extern double fn_802623AC(double value);
extern double fn_80262990(double value);
extern void primitive_draw_lines_2d(f32 *points, int count, f32 depth);
extern void primitive_end_lines_2d(void);
extern void primitive_setup_lines(u32 color, int mode, f32 width);
extern void primitive_coloured_strip_2d(ColouredVertex *vertices, int count, int mode);
extern void primitive_textured_strip_2d(float *vertices, int count, int mode);
extern f32 vector_dot_product(const Vec3f *a, const Vec3f *b);
extern void render_matrix_project_to_screen(Matrix34 *matrix, const Vec3f *input, Vec2f *output);
extern void motion_draw_tree_set3(void *object_tree, void *motion, float value);
extern void render_texture_select_list(void *table);
extern void material_set_blend_override(int value);
extern void line_mesh_draw(BattleDrawColouredLinePacket *packet, u32 vertex_count, u32 mode);
extern void *memset(void *destination, int value, u32 size);

void battle_status_window_avoid_overlap(BattleStatusWindowAvoidOverlapObj *self);
void battle_name_label_place(BattleNameLabelPlaceObj *obj, int command_wide, u32 token);
u8 battle_status_window_build_entries(BattleStatusWindowBuildEntriesObject *object, s32 enabled);
void battle_status_window_task(SkiesTask *task);
void battle_shared_model_load(void);
void battle_draw_connector(int x1_wide, int y1_wide, int x2_wide, int y2_wide, int alternate);
void battle_target_box_pulsing(s32 left, s32 top, s32 right, s32 bottom, s32 highlight);
void battle_draw_slot_panels(int alternate);
void battle_draw_textured_quad(float *draw, float *vertices, u32 color, float depth);
void battle_enemy_roll_drop_row(int index_wide);
int battle_drop_chance_104(void);
int battle_drop_chance_103(void);
int battle_drop_chance_102(void);
int battle_drop_chance_101(void);
void battle_member_retire_defeated(int index_wide);
void battle_effect_apply(Effect *effect);
void battle_member_start_deltas(void *unused, int index_wide);
void battle_effect_damage_and_clear_status_40000(void* effect, int index_wide);
void battle_effect_damage_forward_a(void *object, int index_wide);
void battle_effect_set_status_40000_held(void* unused, int index_wide);
void battle_effect_handler_kind_77(BattleEffectHandlerKind77State* state, int index_wide);
void battle_effect_set_status_400000(void* effect, int index_wide);
void battle_effect_handler_kind_72(void* unused, int index_wide);
void battle_effect_kind0_then_flag_reset(void* unused, int index_wide);
void battle_effect_damage_and_set_status_400(void* effect, int index_wide);
void battle_effect_damage_then_defeat(void* effect, int index_wide);
void battle_effect_handler_kind_50_51(BattleEffectHandlerKind5051State* state, int index_wide);
void battle_effect_handler_kind_48_49(BattleEffectHandlerKind4849State* state, int index_wide);
void battle_effect_set_status_10_and_4(void* unused, int index_wide);
void battle_effect_heal_party_else_damage(BattleEffectHealPartyElseDamageInput *input, int index_wide);
void battle_effect_damage_forward_b(void* effect, int index_wide);
void battle_member_reset_transient_flags(BattleMemberResetTransientFlagsInput *input, int index_wide);
void battle_effect_fill_value_set_status_4(void* effect, int index_wide);
void battle_effect_damage_forward_c(void* effect, int index_wide);
void battle_effect_set_status_40(void *unused, int index_wide);
void battle_effect_add_spirit_set_status_1(BattleEffectAddSpiritSetStatus1Input *input, int index_wide);
void battle_effect_set_status_10(void* context, int index_wide);
void battle_effect_set_status_8(void* context, int index_wide);
void battle_effect_fill_value_set_status_3(void *context, int index_wide);
void battle_effect_handler_kind_37(void* unused, int index_wide);
void battle_effect_handler_kind_36(void* unused, int index_wide);
void battle_effect_add_spirit(BattleEffectAddSpiritInput *input);
void battle_effect_set_status_40000(void *unused, int index_wide);
void battle_effect_clear_statuses_keep_boosts(void *unused, int index_wide);
void battle_effect_heal_and_clear_statuses(BattleEffectHealAndClearStatusesInput* input, int index_wide);
void battle_effect_handler_kind_26(void* unused, int index_wide);
void battle_effect_handler_kind_25(void* unused, int index_wide);
void battle_effect_handler_kind_24(void* unused, int index_wide);
void battle_effect_handler_kind_23(void* unused, int index_wide);
void battle_effect_handler_kind_22(void* unused, int index_wide);
void battle_effect_handler_kind_21(void* unused, int index_wide);
void battle_effect_handler_kind_20(void* unused, int index_wide);
void battle_effect_handler_kind_19(void* unused, int index_wide);
void battle_effect_handler_kind_18(void* unused, int index_wide);
void battle_effect_handler_kind_17(void* effect, int index_wide);
void battle_effect_handler_kind_16(void* unused, int index_wide);
void battle_effect_handler_kind_15(void);
void battle_effect_handler_kind_14(void* unused, int index_wide);
void battle_effect_handler_kind_12_13(void* unused, int index_wide);
void battle_effect_handler_kind_11(void* unused, int index_wide);
void battle_effect_handler_kind_9_10(void* unused, int index_wide);
void battle_effect_handler_kind_8(void* effect, int index_wide);
void battle_effect_handler_kind_7(void* unused, int index_wide);
void battle_record_zero_modifiers(BattleRecordZeroModifiersObj* obj);
void battle_record_recompute_derived_stats(BattleRecordRecomputeDerivedStatsObj* obj);
void battle_effect_handler_kind_6(void* effect, int index_wide);
void battle_effect_handler_kind_5(void* unused, int index_wide);
void battle_effect_handler_kind_4(void* effect, int index_wide);
void battle_effect_handler_kind_3(void* unused, int index_wide);
void battle_effect_handler_kind_31_32(BattleEffectHealAndClearStatusesInput* input, int index_wide);
void battle_effect_damage_member(BattleEffectDamageMemberObjInput* input, int index_wide);
void battle_effect_handler_noop(void);
void battle_effect_apply_to_slot(int index_wide, int hit_kind_wide, int effect_kind_wide);
void battle_actor_resolve_queued_actions(BattleActorResolveQueuedActionsObjContext *context, s32 clear_flag, s32 action);
void battle_actor_apply_action_value(SkiesTask *context, int action_wide);
void battle_actor_resolve_queued_actions_second(SkiesTask *context);
int battle_actor_run_action_step(SkiesTask *object);
void battle_reaction_mode_pick(int index_wide, int action_wide);
void battle_actor_apply_action_event(BattleState *input, s32 index);
extern int skies_live_battle_event_begin(int attacker, int target);
extern void skies_live_battle_event_end(void);
extern int skies_live_battle_quiet_hit(int target);
extern int skies_new_game_plus_exp(int exp, int so_far); /* New Game+ (docs/new-game-plus.md) */
extern void skies_slow_time_before_tasks(void);
extern int skies_easy_battles_holds(int slot);
extern int skies_easy_battles_spare(int slot);
int battle_actor_read_action_flags(SkiesTask *root);
s32 battle_object_collect_responders(SkiesTask *object, u32 *flags_out);
void battle_actors_collect_flags_all(void);
void battle_object_response_flags(void* object, void* value);
void battle_actor_collect_flags(SkiesTask *root, s32 *result);
void battle_music_step_queue_advance(void);
void battle_two_pass_advance_counter(void);
s32 battle_two_pass_fill_sizes(s32 *out, s32 *isFirst);
void battle_two_pass_model_draw(void *object_tree, void *motion, float value);
s32 battle_two_pass_enabled(void);
void battle_two_pass_enable(void);
void battle_two_pass_reset(void);
s32 battle_state_flags_all_set_for_row(int index_wide);
void battle_state_flags_clear(void);
void battle_setup_hook_empty(void);
s32 battle_mode_is_not_7(void);
void battle_frame_end(void);
s32 battle_queue_character_models(int kind_wide, SkiesTask *owner);
int battle_register_character_models(int group_wide, int register_default, SkiesTask *object);
void battle_queue_party_piece_models(void);
void battle_register_enemy_model_links(void);
void battle_deferred_queue_append(void *callback, void *argument, int flags);
void battle_deferred_queue_run(void);
void* battle_task_kind_callback(int index_wide);
void battle_resource_tables_reset(void);
void battle_field_state_reset(void);
void battle_character_reload_model(s32 target);
s32 battle_resources_count_pending(s32 *keys, s32 create_missing);
void battle_intro_task(BattleIntroTaskTask *task);
void battle_main_create_task(void);
int battle_character_model_name_format(char *out, int value_wide, int mode_wide);
void battle_stage_load_and_init_states(void);
void battle_frame_run_tasks(void);
void battle_start_reset_subsystems(void);
s8 battle_slot_status_code(u32 flags, const BattleSlotStatusCodeArg *arg);
void battle_pair_task_launch_left(BattlePairTaskLaunchLeftObj *obj);
void battle_pair_task_launch_both(BattlePairTaskLaunchBothObj *obj);
void battle_pair_task_coordinated(SkiesTask *object);
void battle_work_task_create_derived(void *source);
void battle_work_task_create(void *source, int value_a_wide, int value_c_wide);
int battle_command_source_classify(void *source);
int battle_action_reverses_value(int action_wide);
int battle_action_is_1f_or_20(int value_wide);
int battle_id_in_listed_groups(int value_wide);
void battle_slot_set_activity_mode_guarded(s32 slot, int mode_wide, s32 action, s32 enabled);
void battle_actors_mark_by_model_kind(void);
void battle_actor_start_action_work(SkiesTask *context, int action_wide);
void battle_availability_bit_clear_if_inactive(int index);
void battle_slots_refresh_unless_suppressed(void);
void battle_actor_action_work_item(BattleActorActionWorkItemTask *task);
void battle_status_window_dispatch_gated(int value, int state_wide);
void battle_actor_release_vertex_table(SkiesTask *root);
void battle_ninja_tree_write_material_word(BattleNinjaTreeWriteMaterialWordNode *object, int flags, int first, int second);
void battle_ninja_tree_write_material_word_forward(void* object, unsigned int flags, int first, int second);
void battle_status_window_set_mask_gated(int value, int other);
void battle_status_window_reset_forward(void);
void battle_status_window_set_step_gated(int value, int state);
void battle_status_window_show_or_hide_gated(int value, int state);
void battle_wait_fallback_hook_empty(void);
void battle_effect_set_draw_mask(int enabled, SkiesTask *task);
void battle_object_bind_texture_list(void* object);
void battle_effect_draw_quad(int variant, EffectSource *source, int count_wide, f32 intensity, void *transform, int color_index_wide, int mode);
void battle_draw_coloured_line(const Vec3f *first_position, const Vec3f *second_position, const BattleDrawColouredLineColor *first_color, const BattleDrawColouredLineColor *second_color);

/* --- 0x80029980: keep a status window from overlapping its neighbours --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * battle_status_window_avoid_overlap: keep a status window from overlapping its neighbours.
 *
 * Game: compares the window with the up to 12 others in battle_status_windows; where one of lower order is
 *   close on both axes it pushes this window's offset speed away, clamps it and advances the
 *   offset.
 * In: the window object.
 * Out: none.
 * Side effects: writes the object.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_status_window_avoid_overlap(BattleStatusWindowAvoidOverlapObj *self) {
    s32 i;

    if (self->state != 2 && self->active == 1) {
        for (i = 0; i < 12; i++) {
            f32 delta;
            f32 angle;

            if (battle_status_windows[i] == 0 || i == self->index ||
                self->count70 >= battle_status_windows[i]->count70 ||
                battle_status_windows[i]->type != 1 || battle_status_windows[i]->active != 1) {
                continue;
            }

            delta = (f32)fn_802623AC(self->value58 - battle_status_windows[i]->value58);
            angle = (f32)fn_802623AC(self->value5C - battle_status_windows[i]->value5C);
            if ((f32)__fabs(delta) < 96.0f &&
                (f32)__fabs(angle) < 24.0f) {
                if (angle < 0.0f) {
                    if (1.0f == self->value64) {
                        self->value64 = 0.0f;
                    }
                    if (self->value64 <= 0.0f) {
                        self->value64 = (-1.0f + self->value64) +
                            self->value64;
                    } else {
                        self->value64 -= 1.0f;
                    }
                    if (self->value64 < -(24.0f + angle)) {
                        self->value64 = -(24.0f + angle);
                    }
                } else {
                    if (-1.0f == self->value64) {
                        self->value64 = 0.0f;
                    }
                    if (self->value64 >= 0.0f) {
                        self->value64 = (1.0f + self->value64) +
                            self->value64;
                    } else {
                        self->value64 += 1.0f;
                    }
                    if (self->value64 > 24.0f) {
                        self->value64 = 24.0f;
                    }
                }
            }
        }
        self->value5C += self->value64;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80029B70: place an object's name label on screen --- */

#pragma STDC FP_CONTRACT ON /* skies: on */

/*
 * battle_name_label_place: place an object's name label on screen.
 *
 * Game: tests whether the camera faces the object, projects a point above it to the screen and
 *   stores the label position; mode 1 adds the vertical delta first.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the label position. With --widescreen the x clamps that keep a label
 *   on the 640-wide screen keep it on the wide frame instead (port only, off by default).
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void battle_name_label_place(BattleNameLabelPlaceObj *obj, int command_wide, u32 token) { s8 command = (s8)command_wide; /* skies: narrowed on entry, as on PowerPC */
    Vec2f projected;
    Vec3f point, look, eye, direction, to_object;
    f32 length, angle;
    int visible, i;
    int horizontal;
    s16 vertical;
    obj->flags &= 0x7fffffffu;
    switch (command) {
    case 1:
        obj->y += obj->delta_y;
    case 0:
        if (obj->state == 0)
            visible = 1;
        else {
            battle_camera_copy_eye(&eye);
            battle_camera_copy_target(&look);
            direction.x = look.x - eye.x;
            direction.y = look.y - eye.y;
            direction.z = look.z - eye.z;
            to_object.x = obj->x - eye.x;
            to_object.y = obj->y - eye.y;
            to_object.z = obj->z - eye.z;
            length = battle_vector_magnitude(&direction) * battle_vector_magnitude(&to_object);
            angle = (float)fn_80262990(vector_dot_product(&direction, &to_object) / length);
            if (0.005493164f * (float)(int)(10430.381f * angle) <= 90.0f)
                visible = 1;
            else
                visible = 0;
        }
        if (visible == 1 || ((obj->flags & 0x40000000) && obj->field_1F8 != 1) ||
            (obj->flags & 0x3fe00000) || obj->field_08 == 0) {
            point.x = obj->x;
            point.y = obj->delta_y * 0.25f + obj->y;
            point.z = obj->z;
            render_matrix_project_to_screen(0, &point, &projected);
            horizontal = (int)(float)fn_802623AC(projected.x);
            vertical = (float)fn_802623AC(projected.y);
            if (command == 1)
                vertical -= ((token >> 2) & 0x3f) * 24 + 8;
        } else {
            obj->flags |= 0x80000000u;
            if (obj->flags & 0x40000000)
                ((unsigned char *)obj->owner)[0x19] = 1;
            break;
        }
        if (((obj->flags & 0x40000000) && obj->field_1F8 != 1) ||
            (obj->flags & 0x3fe00000) || obj->field_08 == 0) {
            if (vertical > 400)
                vertical = 400;
            else if (vertical < 96)
                vertical = 96;
        } else if (vertical > 400 && vertical < 500)
            vertical = 400;
        obj->target_x = (s16)((u32)horizontal - 48u);
        obj->target_y = vertical;
        battle_status_window_avoid_overlap(obj);
        {
            /* skies: --widescreen: the window follows its actor into the wide frame's side
             * areas, so it is kept inside the wide frame, not the 4:3 one: each bound moves
             * out by (k - 1) * 320, 0 with the feature off (port only; docs/widescreen.md
             * "Windows over the actors"). */
            const f32 side = (skies_widescreen_factor() - 1.0f) * 320.0f;

            if ((obj->flags & 0x40000000) || obj->flags != 0 || obj->field_08 == 0) {
                if (obj->target_x <= 0.0f - side)
                    obj->target_x = 0.0f - side;
                else if (obj->target_x >= 544.0f + side)
                    obj->target_x = 544.0f + side;
            } else {
                if (-96.0f - side <= obj->target_x && obj->target_x <= 0.0f - side)
                    obj->target_x = 0.0f - side;
                else if (544.0f + side <= obj->target_x && obj->target_x <= 640.0f + side)
                    obj->target_x = 544.0f + side;
            }
        }
        break;
    case 2:
        if (obj->mode < 4) {
            vertical = obj->mode * 40 + 74;
            if (obj->mode == battle_selected_slot && battle_previous_selected_slot != obj->mode)
                obj->state = 0;
        } else {
            vertical = 74;
            for (i = 0; i < obj->mode - 4; i++) {
                if (((BattleNameLabelPlaceObj * *)&battle_status_windows)[i + 4] == 0)
                    vertical += 30;
                else if (((BattleNameLabelPlaceObj * *)&battle_status_windows)[i + 4]->field_1F8 == 3)
                    vertical += 38;
                else
                    vertical += 30;
            }
        }
        obj->target_x = 502.0f;
        obj->target_y = vertical;
        break;
    }
    obj->output_x = obj->target_x;
    obj->output_y = obj->target_y;
    if (obj->state == 0) {
        obj->target_x = 0.0f;
        obj->target_y = 0.0f;
        obj->target_z = 0.0f;
        obj->field_64 = 0.0f;
        obj->field_14 = 0;
    }
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x8002A034: build a status window's icon entries --- */

/*
 * battle_status_window_build_entries: build a status window's icon entries.
 *
 * Game: makes up to eight entries from the window's enabled flag mask: each holds its bit number,
 *   the window's current value or 0xFF, and a mode; unused entries get state -1.
 * In: the window object, whether enabled.
 * Out: the entry count.
 * Side effects: writes the entries.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
u8 battle_status_window_build_entries(BattleStatusWindowBuildEntriesObject *object, s32 enabled) {
    BattleStatusWindowBuildEntriesEntry *entry = object->entries;
    s16 mode = 0;
    u8 count = 0;
    u16 flags;

    if (enabled != 0) {
        if (object->state < 4 && object->active == 0) {
            object->flags3C &= 2;
        }
        if (object->mode != 4 && object->mode != 5) {
            flags = object->flags3C;
        } else {
            flags = object->flags3E;
            if (flags != 0) {
                mode = 1;
            }
        }

        if (flags & 1) {
            entry[count].state = 0;
            if (object->flags40 & 1) {
                entry[count].id = (u8)object->value6C;
                entry[count].mode = 2;
            } else {
                entry[count].id = 0xFF;
                entry[count].mode = mode;
            }
            count++;
            if (count >= 8) return 8;
        }
        if (flags & 2) {
            entry[count].state = 1;
            if (object->flags40 & 2) {
                entry[count].id = (u8)object->value6C;
                entry[count].mode = 2;
            } else {
                entry[count].id = 0xFF;
                entry[count].mode = mode;
            }
            count++;
            if (count >= 8) return 8;
        }
        if (flags & 4) {
            entry[count].state = 2;
            if (object->flags40 & 4) {
                entry[count].id = (u8)object->value6C;
                entry[count].mode = 2;
            } else {
                entry[count].id = 0xFF;
                entry[count].mode = mode;
            }
            count++;
            if (count >= 8) return 8;
        }
        if (flags & 8) {
            entry[count].state = 3;
            if (object->flags40 & 8) {
                entry[count].id = (u8)object->value6C;
                entry[count].mode = 2;
            } else {
                entry[count].id = 0xFF;
                entry[count].mode = mode;
            }
            count++;
            if (count >= 8) return 8;
        }
        if (flags & 0x10) {
            entry[count].state = 4;
            if (object->flags40 & 0x10) {
                entry[count].id = (u8)object->value6C;
                entry[count].mode = 2;
            } else {
                entry[count].id = 0xFF;
                entry[count].mode = mode;
            }
            count++;
            if (count >= 8) return 8;
        }
        if (flags & 0x20) {
            entry[count].state = 5;
            if (object->flags40 & 0x20) {
                entry[count].id = (u8)object->value6C;
                entry[count].mode = 2;
            } else {
                entry[count].id = 0xFF;
                entry[count].mode = mode;
            }
            count++;
            if (count >= 8) return 8;
        }
        if (flags & 0x40) {
            entry[count].state = 6;
            if (object->flags40 & 0x40) {
                entry[count].id = (u8)object->value6C;
                entry[count].mode = 2;
            } else {
                entry[count].id = 0xFF;
                entry[count].mode = mode;
            }
            count++;
            if (count >= 8) return 8;
        }
        if (flags & 0x80) {
            entry[count].state = 7;
            if (object->flags40 & 0x80) {
                entry[count].id = (u8)object->value6C;
                entry[count].mode = 2;
            } else {
                entry[count].id = 0xFF;
                entry[count].mode = mode;
            }
            count++;
            if (count >= 8) return 8;
        }
        if (flags & 0x100) {
            entry[count].state = 8;
            if (object->flags40 & 0x100) {
                entry[count].id = (u8)object->value6C;
                entry[count].mode = 2;
            } else {
                entry[count].id = 0xFF;
                entry[count].mode = mode;
            }
            count++;
            if (count >= 8) return 8;
        }
        if (flags & 0x200) {
            entry[count].state = 9;
            if (object->flags40 & 0x200) {
                entry[count].id = (u8)object->value6C;
                entry[count].mode = 2;
            } else {
                entry[count].id = 0xFF;
                entry[count].mode = mode;
            }
            count++;
            if (count >= 8) return 8;
        }
        if (flags & 0x400) {
            entry[count].state = 10;
            if (object->flags40 & 0x400) {
                entry[count].id = (u8)object->value6C;
                entry[count].mode = 2;
            } else {
                entry[count].id = 0xFF;
                entry[count].mode = mode;
            }
            count++;
            if (count >= 8) return 8;
        }
    } else {
        entry[0].state = 0xB;
        entry[0].id = 0xFF;
        entry[0].mode = 3;
        count = 1;
    }

    {
        u8 i;
        for (i = count; i < 8; i++) {
            entry[i].state = -1;
        }
    }
    if (object->value6C <= 0) {
        object->flags40 = 0;
    }
    return count;
}

/* --- 0x8002A574: battle status-window task: gauge roll, fade and draw --- */

/*
 * Whole-function asm in the decomp, written from its C reference
 * and the arithmetic of the asm. The window is the host window battle_status_window_create_or_reset allocates:
 * retail layout up to +0x1F4 (the texture list at +0x74 is a guest address, copied
 * as a word to +0x98), the owner task a host pointer at +0x1F8 and the retail tail
 * +0x1F8..+0x203 at host +0x200..+0x20B, so the kind and the alert timers retail reads
 * at +0x1F8/+0x1FC/+0x1FE/+0x200 are at host +0x200/+0x204/+0x206/+0x208. The task's
 * window is slot 0 (host +0x28, task.h), and the battle task battle_character_find_by_id_or_first returns holds
 * its battle object there too (battle_object.h; the position words keep their retail
 * offsets). The s16 conversions retail does through the GQR5 fast cast (psq_st)
 * truncate toward zero and saturate; `256 / frames` with no fade frames, which the
 * PowerPC divw leaves undefined (0 on the console for a positive dividend), is 0. The
 * fused multiply-adds retail uses (fnmsubs, fmadds) are kept fused.
 * porting rules: "Assembly-owned replacement boundaries" (battle_status_window_task); "ABI and data
 * assumptions to preserve now"; Decision 0008; Decision 0009;
 * Decision 0010.
 *
 * State 2 ends the task, state 1 clears flag 0x40000000. Otherwise the task priority
 * follows the window's height; the alert timer arms at 300 frames while any of flags
 * 0x3FC00000 is set and clears 0x3FE00000 when it runs out (a second count under
 * 0x200000 does the same); the highlight rows come from battle_status_window_build_entries and set the slot
 * window's height; a live slot copies its actor's position and computes the gauge
 * value (a pending +/- step in battle phase 6), starts a roll toward a changed target,
 * runs battle_name_label_place, formats the text, moves the displayed value and its ratio, resets
 * blinking, fades the alpha and, when visible, draws the window (status_window_draw_layout) with the
 * layout-2 box and leader line.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* battle_status_window_create_or_reset's window (its BattleStatusWindowCreateOrResetObjView), host layout. */

/* The member record, retail layout (decision 0010): +0x14 the gauge's current value. */

/* The GQR5 s16 fast cast (psq_st): toward zero, saturated. */
static s16 fast_s16(f32 value)
{
    if (!(value == value)) {
        return 0;
    }
    if (value >= 32767.0f) {
        return 32767;
    }
    if (value <= -32768.0f) {
        return -32768;
    }
    return (s16)value;
}

/* fctiwz: toward zero, saturated to s32. */
static s32 to_s32(f32 value)
{
    if (!(value == value)) {
        return (s32)0x80000000;
    }
    if (value >= 2147483647.0f) {
        return 0x7FFFFFFF;
    }
    if (value <= -2147483648.0f) {
        return (s32)0x80000000;
    }
    return (s32)value;
}

/* 256 / frames as the PowerPC divw gives it; no frames gives 0. */
static s32 fade_step(int frames_wide)
{
    s16 frames = (s16)frames_wide; /* skies: narrowed on entry, as on PowerPC */
    return frames != 0 ? 0x100 / frames : 0;
}

static void update_alerts(BattleStatusWindowTaskWindow *w)
{
    if (w->armed_206 == 0) {
        if ((w->flags_00 & 0x3FC00000) != 0) {
            w->armed_206 = 1;
            w->timer_208 = 300;
        }
    } else if ((w->flags_00 & 0x3FC00000) == 0 || w->alive_08 == 0) {
        w->armed_206 = 0;
    } else {
        w->timer_208--;
        if (w->timer_208 < 0) {
            w->flags_00 &= ~0x3FE00000u;
            w->armed_206 = 0;
        }
    }
    if ((w->flags_00 & 0x00200000) != 0) {
        w->armed_206 = 0;
        w->count_204--;
        if (w->count_204 < 0) {
            w->flags_00 &= ~0x3FE00000u;
        }
    }
}

/* The highlight rows; sets the slot window's height. */
static u8 update_highlight(BattleStatusWindowTaskWindow *w)
{
    u8 highlight;
    s16 layout = w->layout_12;
    f32 base;
    BattleStatusWindowTaskWindow *slot_window;

    if (layout == 9) {
        battle_status_window_build_entries(w, 0);
        return 0;
    }
    highlight = battle_status_window_build_entries(w, 1);
    layout = w->layout_12;
    if (layout == 5 || layout == 3 || layout == 7 || layout == 10) {
        return 0;
    }
    base = (layout != 2 && highlight != 0) ? -2.0f : -1.1f;
    slot_window = ((BattleStatusWindowTaskWindow * *)&battle_status_windows)[w->slot_10];
    if (slot_window != 0) {
        slot_window->height_0C = -__builtin_fmaf(0.1f, (f32)w->slot_10, -base);
    }
    return highlight;
}

/* The gauge value of a live slot, or the window's own; 0 when the slot has no actor
 * (the task then returns at once, as retail does). */
static s32 gauge_value(BattleStatusWindowTaskWindow *w, s32 *value)
{
    SkiesTask *actor;
    BattleObject *object;
    s32 v;

    actor = ((SkiesTask * (*)(s8))battle_character_find_by_id_or_first)((s8)w->slot_10);
    if (actor == 0) {
        return 0;
    }
    object = actor->slots[0];
    w->position_4C[0] = object->ref.position.x;
    w->position_4C[1] = object->ref.position.y;
    w->position_4C[2] = object->ref.position.z;

    if ((*(void * *)&battle_debug_root) == 0) {
        v = battle_members[w->slot_10]->hp;
        if (v > w->maximum_2C) {
            v = w->maximum_2C;
        }
    } else {
        v = 0xFF;
    }

    if (current_battle_phase == 6 && w->step_14 != 0 && v == w->target_28 && w->direction_18 == 0 &&
        w->pending_1C == 0) {
        if (w->sign_1EE == 1) {
            v -= w->step_14;
            if (v < 0) {
                v = 0;
            }
            w->pending_target_38 = v;
            w->pending_1C = 1;
        } else if (w->sign_1EE == 2) {
            v += w->step_14;
            if (v > w->maximum_2C) {
                v = w->maximum_2C;
            }
            w->pending_target_38 = v;
            w->pending_1C = 1;
        }
    }

    if (w->slot_10 < 4) {
        w->alive_08 = v > 0 ? 1 : 0;
    }

    if (w->layout_12 == 7 || w->layout_12 < 3 || w->layout_12 >= 9) {
        if (w->visible_04 == 0) {
            w->pending_1C = 0;
            w->direction_18 = 0;
        }
    } else if (w->visible_04 == 1) {
        if (w->pending_1C == 1) {
            v = w->pending_target_38;
        }
        if (w->target_28 != v) {
            if (w->target_28 > v) {
                w->direction_18 = 1;
            } else if (w->target_28 < v) {
                w->direction_18 = 2;
            }
            w->speed_24 = (f32)fast_s16(__builtin_fabsf((f32)(w->target_28 - v))) / 20.0f;
            w->target_28 = v;
        }
    } else {
        w->pending_1C = 0;
        w->direction_18 = 0;
    }
    *value = v;
    return 1;
}

/* Snaps the displayed value to the target when they differ. */
static void snap_to_target(BattleStatusWindowTaskWindow *w)
{
    if (w->visible_04 == 1 && w->shown_20 != (f32)w->target_28) {
        w->shown_20 = (f32)w->target_28;
    }
}

static void update_text(BattleStatusWindowTaskWindow *w, s32 value)
{
    s16 layout = w->layout_12;

    if (layout == 3 || layout == 4 || layout == 5 || layout == 6 || layout == 8) {
        if ((layout == 6 || layout == 8) && w->step_14 == 0) {
            fn_8025CB24(w->text_78, battle_status_step_zero_text);
        } else {
            fn_8025CB24(w->text_78, battle_status_step_format, w->step_14);
        }
        if (w->visible_04 != 1) {
            return;
        }
        if (w->direction_18 == 1) {
            w->shown_20 = w->shown_20 - w->speed_24;
            if (w->shown_20 <= (f32)value) {
                w->shown_20 = (f32)value;
                w->direction_18 = 10;
            }
        } else if (w->direction_18 == 2) {
            w->shown_20 = w->shown_20 + w->speed_24;
            if (!(w->shown_20 <= (f32)value)) {
                w->shown_20 = (f32)value;
                w->direction_18 = 10;
            }
        }
    } else if (layout == 10) {
        fn_8025CB24(w->text_78, battle_status_step_format, w->step_14);
        w->sign_1EE = 3;
        snap_to_target(w);
    } else {
        fn_8025CB24(w->text_78, battle_status_step_zero_text);
        snap_to_target(w);
    }
}

/* Fades the window's alpha into its nine vertex-alpha bytes. */
static void update_fade(SkiesTask *task, BattleStatusWindowTaskWindow *w)
{
    u8 *window = (u8 *)w;
    s32 i;

    if (w->fade_44 == 0) {
        w->alpha_1F0 = 0xFF;
        return;
    }
    if (w->fade_delay_48 > 0) {
        w->fade_delay_48--;
        w->alpha_1F0 = w->fade_44 == 1 ? 0 : 0xFF;
        return;
    }
    if (w->fade_44 == 1) {
        f32 step = (f32)fn_802623AC((f64)(f32)fade_step(w->fade_frames_46));

        w->alpha_6E = (s16)to_s32((f32)w->alpha_6E + step);
        if (w->alpha_6E >= 0xFF) {
            w->alpha_6E = 0xFF;
            w->fade_44 = 0;
        }
    } else {
        f32 step = (f32)fn_802623AC((f64)(f32)fade_step(w->fade_frames_46));

        w->alpha_6E = (s16)to_s32((f32)w->alpha_6E - step);
        if (w->alpha_6E <= 0) {
            w->alpha_6E = 0;
            w->fade_44 = 0;
            w->visible_04 = 0;
            if ((w->flags_00 & 0x40000000) != 0) {
                task->state = 1;
            }
        }
    }
    w->alpha_1F0 = (u8)w->alpha_6E;
    for (i = 0; i < 8; i++) {
        window[0xBE + i * 0x24] = (u8)w->alpha_6E;
    }
}

/* The layout-2 box and the leader line to the actor. */
static void draw_box(BattleStatusWindowTaskWindow *w, int highlight_wide)
{
    u8 highlight = (u8)highlight_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 left = fast_s16(w->x_88);
    s16 top = fast_s16(w->y_8C - 16.0f);
    s16 right = (s16)(left + 0x80);
    s16 bottom;
    s32 alternate = w->slot_10 >= 4 ? 1 : 0;
    Vec3f point;
    Vec2f screen;

    if (highlight == 0) {
        if (w->kind_200 == 1 || w->kind_200 == 3) {
            bottom = (s16)(top + 0x30);
        } else {
            bottom = (s16)(top + 0x28);
        }
    } else {
        s32 rows = highlight >= 8 ? 2 : ((highlight >> 2) & 0x3F) + 1;

        bottom = (s16)(top + rows * 0x18 + 0x18);
    }
    battle_draw_slot_panels(alternate);
    battle_target_box_pulsing(left, top, right, bottom, alternate);

    point.x = w->position_4C[0];
    point.y = __builtin_fmaf(w->lift_68, 0.5f, w->position_4C[1]);
    point.z = w->position_4C[2];
    render_matrix_project_to_screen(0, &point, &screen);
    {
        /* skies: --widescreen edge pin: the line's box end moves with the box, its actor
         * end stays on the actor (port only, off by default). */
        const s16 shift = (s16)skies_widescreen_pin_shift(left, right);
        const int skies_pin = skies_widescreen_pin(SKIES_PIN_STAY);
        ((void (*)(s16, s16, s16, s16, s32))battle_draw_connector)((s16)(fast_s16(w->x_88) + shift), (s16)to_s32(w->y_8C), (s16)to_s32(screen.x), (s16)to_s32(screen.y),
                    alternate);
        skies_widescreen_pin(skies_pin);
    }
}

static void clear_blink(BattleStatusWindowTaskWindow *w)
{
    w->value_6C = 0;
    w->blink_3C &= ~w->blink_mask_40;
    w->blink_mask_40 = 0;
}

/*
 * battle_status_window_task: a battle status window task.
 * Game: a field battle's status window: for a target, the box at the top right with
 *   its name, HP gauge and turn icons (layout 2); otherwise a window with a name and HP
 *   gauge over its actor, placed where the actor projects (battle_name_label_place).
 * In: task (state; the window at slots[0]).
 * Out: nothing.
 * Side effects: rolls the gauge, fades and draws the window, as above. With
 *   --widescreen (port only, off by default): in the target box each piece in the
 *   screen's outer quarters is drawn at that side of the wide frame and anything nearer
 *   the centre stays centred (skies_widescreen_pin, SKIES_PIN_NEAREST), and its leader
 *   line moves its box end with the box and keeps its other end on the actor
 *   (skies_widescreen_pin_shift); a window over an actor is drawn where it is, whole and
 *   uncut by the 4:3 edges (SKIES_PIN_STAY). Under NEAREST such a window was split, its
 *   outer pieces moved to the frame's side and the rest left over the actor (a player's
 *   report, 2026-12-20: "Soldier" and its gauge apart on the Thor's 16:9 screen).
 * Confirmed: the opening replay's first battle (frames 9092-9200) at 4:3, 16:9 and
 *   21:9; docs/widescreen.md "Edge pinning" and "Windows over the actors". Windows over
 *   actors whole at 16:9 in the opening (9500, 21760, 28900) and s35-sail (16700, 17440)
 *   replays, the target box unchanged (opening 9100-9300); the replay suite at 4:3
 *   matches main (2026-12-20).
 */
void battle_status_window_task(SkiesTask *task)
{
    BattleStatusWindowTaskWindow *w = task->slots[0];
    /* skies: --widescreen edge pin: the target box (layout 2) by its pieces' sides; a
     * window over an actor drawn where its actor is, as one piece */
    const int skies_pin = skies_widescreen_pin(w != 0 && w->layout_12 != 2 ? SKIES_PIN_STAY : SKIES_PIN_NEAREST);
    s32 value = 0;
    u8 highlight;
    s8 mode;

    switch (task->state) {
    case 2:
        task->flags |= 0x40;
        { skies_widescreen_pin(skies_pin); return; }
    case 1:
        w->flags_00 &= ~0x40000000u;
        { skies_widescreen_pin(skies_pin); return; }
    default:
        break;
    }

    task->priority = w->height_0C;
    update_alerts(w);

    mode = w->layout_12 == 2 ? 2 : 0;
    highlight = update_highlight(w);

    if (w->slot_10 >= 4 && battle_character_exists_s8((s8)w->slot_10) == 0 && 0.0f == w->shown_20) {
        w->alive_08 = 0;
    }
    if (w->slot_10 < 4 || w->alive_08 != 0) {
        if (!gauge_value(w, &value)) {
            { skies_widescreen_pin(skies_pin); return; }
        }
    }

    ((void (*)(BattleStatusWindowTaskWindow *, s8, u32))battle_name_label_place)(w, mode, highlight);
    if (w->alive_08 == 0) {
        value = 0;
    }
    update_text(w, value);

    w->ratio_1E4 = w->shown_20 / (f32)w->maximum_2C;

    if (w->visible_04 == 1 && (w->flags_00 & 0x80000000) != 0 &&
        (w->flags_00 & (0x20000000 | 0x08000000 | 0x02000000 | 0x00800000)) != 0) {
        w->flags_00 &= ~(0x20000000u | 0x08000000u | 0x02000000u | 0x00800000u);
        if (w->blink_mask_40 != 0) {
            clear_blink(w);
            highlight = battle_status_window_build_entries(w, 1);
        }
    }

    if (w->visible_04 == 1 && (w->flags_00 & 0x80000000) == 0) {
        update_fade(task, w);
        w->height_1E8 = w->height_0C;
        w->textures_98 = w->textures_74;
        w->value_1EC = w->value_72;
        status_window_draw_layout(w, status_window_textures, w->layout_12);
        if (w->layout_12 == 2) {
            draw_box(w, highlight);
        }
    }

    if ((w->flags_00 & 0x08000000) == 0 && (w->flags_00 & 0x04000000) == 0 && w->blink_mask_40 != 0) {
        clear_blink(w);
    }
    skies_widescreen_pin(skies_pin);
}

/* --- 0x8002B124: load the battle's shared model and register its textures --- */

/*
 * Departure from the decomp: the resource node is the host node of battle_resource.h (its model at
 * +0x08), and the relocated model file keeps its retail layout (model_data.h), so its
 * records word and record 0's texture list (+0x20) are guest addresses; the decomp's
 * view read host pointers at +0x08 and +0x20 of 8-byte slots. The read-ahead copy is
 * passed to battle_resource_node_from_memory as a pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Finds or loads the model battle_shared_model_name under battle_shared_model_directory: by name (battle_resource_node_find_or_load_empty), or,
 * when a read-ahead copy waits in battle_stage_files (owned[2], retail +0x40C: the third file the
 * field reads ahead, stsicon.mld), from that copy (arena_move_to_list,
 * battle_resource_node_from_memory), which is then cleared. Until the stage files had one type
 * the port read host +0x410, owned[1] (the stage's .sst), because the decomp's view put its
 * pointer after 0x40C bytes of padding and the host aligns it to 8; no run has filled the
 * table (encounter_scheduler_state, which turns the read-ahead on, is only ever cleared), so it never showed. Record 0's texture list goes to status_window_textures and
 * is registered (texture_cache_register_list); the twelve slots of battle_status_windows are cleared.
 */

/* model_data.h's file header and 0x68-byte record, retail layout. */

void battle_shared_model_load(void) {
    BattleResourceNode *resource;
    void *handle;
    void *model;
    int index;

    handle = battle_stage_files.owned[2];
    if (handle == 0) {
        battle_resource_node_find_or_load_empty(battle_shared_model_directory, battle_shared_model_name, &resource);
    } else {
        arena_move_to_list(0, handle);
        battle_resource_node_from_memory(battle_shared_model_directory, battle_shared_model_name, &resource,
                    handle);
        battle_stage_files.owned[2] = 0;
    }

    model = HOST(((BattleSharedModelLoadRecord *)HOST(((BattleSharedModelLoadModel *)resource->model_08)->records_04))->table_20);
    status_window_textures = model;
    texture_cache_register_list(model);
    for (index = 0; index < 12; index++) {
        ((void * *)&battle_status_windows)[index] = 0;
    }
    return;
}

/* --- 0x8002B200: draw a coloured connector between two screen points --- */

/*
 * battle_draw_connector: draw a coloured connector between two screen points.
 *
 * Game: sets up a draw context and draws the line with one of two colour sets.
 * In: x1, y1, x2, y2 (16-bit), alternate.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_draw_connector(int x1_wide, int y1_wide, int x2_wide, int y2_wide, int alternate)
{ s16 x1 = (s16)x1_wide; s16 y1 = (s16)y1_wide; s16 x2 = (s16)x2_wide; s16 y2 = (s16)y2_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleDrawConnectorContext context;
    ColouredVertex vertices[3];
    f32 line[4];
    u32 color;
    u32 base;
    int mode;
    f32 depth;

    draw_context_init_default(&context);
    context.words[7] = 8;
    context.words[8] = 10;

    base = 0xFF9632;
    if (alternate == 0) {
        base = 0x32FF32;
    }
    color = base | ((u32)target_box_pulse << 24);
    mode = colour_is_translucent(color);
    depth = screen_depth_map_range(-1.0f);

    if ((f32)__fabs((f32)(x1 - x2)) > 16.0f) {
        vertices[0].position.x = x1;
        vertices[0].position.y = y1;
        vertices[0].position.z = depth;
        vertices[0].color = color;
        vertices[1].position.x = x2;
        vertices[1].position.y = y2;
        vertices[1].position.z = depth;
        vertices[1].color = color;
        vertices[2].position.x = vertices[0].position.x;
        vertices[2].position.y = vertices[0].position.y - 16.0f;
        vertices[2].position.z = depth;
        vertices[2].color = color;
        primitive_coloured_strip_2d(vertices, 3, mode);
    } else {
        line[0] = x1;
        line[1] = y1;
        line[2] = x2;
        line[3] = y2;
        primitive_setup_lines(color, mode, 1.0f);
        primitive_draw_lines_2d(line, 2, depth);
        primitive_end_lines_2d();
    }
    draw_context_pop(0);
}

/* --- 0x8002B40C: pulsing battle target box --- */

/*
 * Whole-function asm in the decomp, written from its C reference and the
 * arithmetic of the asm. The render-state record is the 0x28-byte block of ten words
 * the render-state helpers take.
 * porting rules: "Assembly-owned replacement boundaries" (battle_target_box_pulsing) (see
 * the development notes).
 *
 * Initialises a render-state record (draw_context_init_default) with words +0x1C/+0x20 = 8/10 and
 * returns when its push (draw_context_push) fails. Otherwise the shared alpha
 * `target_box_pulse` moves by 3 per call between 10 and 100, falling while
 * `battle_target_box_pulse_direction` is set, which flips at either end with the value clamped. The colour
 * is (highlight ? 0xFF9632 : 0x32FF32) | alpha << 24; colour_is_translucent(colour) gives the
 * blend argument and the four {x, y, z, colour} vertices (left, top) (left, bottom)
 * (right, top) (right, bottom) at z = screen_depth_map_range(lbl_803484D8) go to primitive_coloured_strip_2d;
 * then the render state is popped (draw_context_pop(0)). Retail keeps the low halfwords
 * of the corner arguments and reads them through the GQR5 s16 fast cast (psq_l), an
 * exact conversion.
 */

void battle_target_box_pulsing(s32 left, s32 top, s32 right, s32 bottom, s32 highlight)
{
    ColouredVertex vertices[4];
    u32 state[10];
    u32 color;
    s32 blend;
    f32 z;
    s32 i;

    draw_context_init_default(state);
    state[7] = 8;
    state[8] = 10;
    if (draw_context_push(state) == 0) {
        return;
    }

    if (battle_target_box_pulse_direction != 0) {
        target_box_pulse = (s16)(target_box_pulse - 3);
        if (target_box_pulse <= 10) {
            target_box_pulse = 10;
            battle_target_box_pulse_direction = 0;
        }
    } else {
        target_box_pulse = (s16)(target_box_pulse + 3);
        if (target_box_pulse >= 100) {
            target_box_pulse = 100;
            battle_target_box_pulse_direction = 1;
        }
    }

    color = (highlight != 0 ? 0x00FF9632u : 0x0032FF32u) | ((u32)(s32)target_box_pulse << 24);
    blend = colour_is_translucent(color);
    z = screen_depth_map_range(-1.0f);

    vertices[0].position.x = (f32)(s16)left;
    vertices[0].position.y = (f32)(s16)top;
    vertices[1].position.x = (f32)(s16)left;
    vertices[1].position.y = (f32)(s16)bottom;
    vertices[2].position.x = (f32)(s16)right;
    vertices[2].position.y = (f32)(s16)top;
    vertices[3].position.x = (f32)(s16)right;
    vertices[3].position.y = (f32)(s16)bottom;
    for (i = 0; i < 4; i++) {
        vertices[i].position.z = z;
        vertices[i].color = color;
    }

    primitive_coloured_strip_2d(vertices, 4, blend);
    draw_context_pop(0);
}

/* --- 0x8002B584: draw the layered actor-slot panels --- */

/*
 * Departure from the decomp: the
 * battle member keeps its retail 0x114-byte layout, so its config slot at +0x110
 * holds a guest address (guest.h) instead of a pointer, which on the host would
 * grow the member past its allocation (decision 0010); the config is read through
 * HOST(), in host byte order (battle_data.h). The text table battle_slot_panel_texts is retail
 * data whose words are guest addresses of the strings, read through HOST(). The
 * status windows (battle_status_windows) are battle_status_window_create_or_reset's host windows: the texture list at
 * +0x74 is a guest address, and the kind (retail +0x1F8) is at host +0x200 behind
 * the host owner pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * For the party (slots 0..3) or the enemies (4..11), draws each occupied slot's
 * panel: a highlighted or plain frame by the status window's state, a coloured box
 * whose colour index is the party member's +0x100 byte or the enemy config's +0x17
 * (clamped to 0..5), and the slot's icon from its status window's table.
 */

void battle_draw_slot_panels(int alternate)
{
    BattleDrawConnectorContext context;
    float draw[4];
    float vertices[8];
    float step;
    float third;
    float middle;
    int selected;
    s16 *kind_ptr;
    BattleDrawSlotPanelsObject **object_ptr;
    SkiesBattleMember **record_ptr;
    int i;
    int limit;
    int start;
    u32 *text;

    draw_context_init_default(&context);
    if (draw_context_push(&context) == 0) {
        return;
    }

    if (alternate == 0) {
        start = 0;
        limit = 4;
    } else {
        start = 4;
        limit = 12;
    }

    kind_ptr = battle_slot_characters + start;
    object_ptr = ((BattleDrawSlotPanelsObject * *)&battle_status_windows) + start;
    record_ptr = battle_members + start;

    draw[0] = 74.0f;
    step = 0.0f;
    text = battle_slot_panel_texts;
    for (i = start; i < limit; kind_ptr++, object_ptr++, record_ptr++, i++) {
        int color_index;

        if (*kind_ptr == -1) {
            continue;
        }

        draw[0] += step;

        if ((*object_ptr)->state == 1 || (*object_ptr)->state == 3) {
            draw[2] = 598.0f;
            draw[1] = 32.0f + draw[0];
            if (i < 4) {
                step = 40.0f;
            } else {
                step = 38.0f;
            }

            if (*kind_ptr == -3) {
                continue;
            }

            vertices[0] = 0.0f;
            third = 0.5019608f;
            vertices[1] = 0.0f;
            middle = 1.0f;
            vertices[2] = 0.0f;
            vertices[3] = 0.5f;
            vertices[4] = 0.5f;
            vertices[5] = 0.0f;
            vertices[6] = 0.5f;
            vertices[7] = 0.5f;
            selected = battle_texture_find_by_prefix(status_window_textures, (signed char *)HOST(text[3]));
        } else {
            draw[2] = 606.0f;
            draw[1] = 24.0f + draw[0];
            step = 30.0f;
            if (*kind_ptr == -3) {
                continue;
            }

            third = 0.37647063f;
            vertices[0] = 0.5019608f;
            middle = 0.75294125f;
            vertices[1] = 0.0f;
            vertices[2] = 0.5019608f;
            vertices[3] = 0.37647063f;
            vertices[4] = 0.87843144f;
            vertices[5] = 0.0f;
            vertices[6] = 0.87843144f;
            vertices[7] = 0.37647063f;
            selected = battle_texture_find_by_prefix(status_window_textures, (signed char *)HOST(text[4]));
        }

        draw[3] = 630.0f;
        if (*kind_ptr == -2) {
            render_texture_select_list(status_window_textures);
            battle_texture_list_select_clamped(status_window_textures,
                        battle_texture_find_by_prefix(status_window_textures, (signed char *)HOST(text[2])));
            battle_draw_textured_quad(draw, vertices, 0xFEFFFFFF, screen_depth_map_range(-1.3f));
        }

        render_texture_select_list(status_window_textures);
        battle_texture_list_select_clamped(status_window_textures, selected);

        if (alternate == 0) {
            color_index = *(s8 *)&(*record_ptr)->weapon_element;
        } else {
            color_index = *(s8 *)((char *)HOST((*record_ptr)->config) + 0x17);
        }
        if (color_index > 5 || color_index < 0) {
            color_index = 5;
        }

        {
            u32 color;

            if (*kind_ptr == -2) {
                color = battle_slot_panel_colors[color_index][0];
            } else {
                color = battle_slot_panel_colors[color_index][1];
            }

            vertices[0] = 0.0f;
            vertices[1] = 0.0f;
            vertices[2] = 0.0f;
            vertices[3] = middle;
            vertices[4] = middle;
            vertices[5] = 0.0f;
            vertices[6] = middle;
            vertices[7] = middle;
            battle_draw_textured_quad(draw, vertices, color, screen_depth_map_range(-1.5f));
        }

        if (*object_ptr != 0) {
            if ((*object_ptr)->table != 0) {
                render_texture_select_list(HOST((*object_ptr)->table));
                battle_texture_list_select_clamped(HOST((*object_ptr)->table), (*object_ptr)->table_index);
            } else {
                render_texture_select_list(HOST(((BattleDrawSlotPanelsObject * *)&battle_status_windows)[0]->table));
                battle_texture_list_select_clamped(HOST(((BattleDrawSlotPanelsObject * *)&battle_status_windows)[0]->table), ((BattleDrawSlotPanelsObject * *)&battle_status_windows)[0]->table_index);
            }
        } else {
            render_texture_select_list(HOST(((BattleDrawSlotPanelsObject * *)&battle_status_windows)[0]->table));
            battle_texture_list_select_clamped(HOST(((BattleDrawSlotPanelsObject * *)&battle_status_windows)[0]->table), ((BattleDrawSlotPanelsObject * *)&battle_status_windows)[0]->table_index);
        }

        {
            u32 color;

            color = 0xFFFFFFFF;
            if (*kind_ptr == -2)
                color = 0xFE808080;
            vertices[0] = 0.0f;
            vertices[1] = 0.0f;
            vertices[2] = 0.0f;
            vertices[3] = third;
            vertices[4] = third;
            vertices[5] = 0.0f;
            vertices[6] = third;
            vertices[7] = third;
            battle_draw_textured_quad(draw, vertices, color, screen_depth_map_range(-2.0f));
        }
    }

    draw_context_pop(0);
}

/* --- 0x8002B970: draw a four-corner textured quad --- */

/*
 * battle_draw_textured_quad: draw a four-corner textured quad.
 *
 * Game: fills the shared float buffer status_quad_vertices from two float arrays, a packed colour and a
 *   depth, and submits it.
 * In: two float arrays, colour, depth.
 * Out: none.
 * Side effects: writes status_quad_vertices; draws.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_draw_textured_quad(float *draw, float *vertices, u32 color, float depth) {
    int mode;

    mode = colour_is_translucent(color);

    status_quad_vertices[0] = draw[2];
    status_quad_vertices[1] = draw[0];
    status_quad_vertices[2] = depth;
    *(u32 *)&status_quad_vertices[5] = color;

    status_quad_vertices[6] = draw[2];
    status_quad_vertices[7] = draw[1];
    status_quad_vertices[8] = depth;
    *(u32 *)&status_quad_vertices[11] = color;

    status_quad_vertices[12] = draw[3];
    status_quad_vertices[13] = draw[0];
    status_quad_vertices[14] = depth;
    *(u32 *)&status_quad_vertices[17] = color;

    status_quad_vertices[18] = draw[3];
    status_quad_vertices[19] = draw[1];

    status_quad_vertices[2] = depth;
    status_quad_vertices[3] = vertices[0];
    status_quad_vertices[4] = vertices[1];
    *(u32 *)&status_quad_vertices[5] = color;

    status_quad_vertices[8] = depth;
    status_quad_vertices[9] = vertices[2];
    status_quad_vertices[10] = vertices[3];
    *(u32 *)&status_quad_vertices[11] = color;

    status_quad_vertices[14] = depth;
    status_quad_vertices[15] = vertices[4];
    status_quad_vertices[16] = vertices[5];
    *(u32 *)&status_quad_vertices[17] = color;

    status_quad_vertices[20] = depth;
    status_quad_vertices[21] = vertices[6];
    status_quad_vertices[22] = vertices[7];
    *(u32 *)&status_quad_vertices[23] = color;

    primitive_textured_strip_2d(status_quad_vertices, 4, mode);
}

/* --- 0x8002BA8C: roll an enemy's drop row --- */

/*
 * Departure from the decomp: the battle
 * member keeps its retail 0x114-byte layout, so its config slot at +0x110 holds a
 * guest address (guest.h) instead of a pointer, which on the host would grow the
 * member past its allocation (decision 0010); the config is read through HOST(), in
 * host byte order (battle_data.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Walks the four 6-byte rows at the enemy config's +0x72: a row whose chance byte
 * is not 0xFF is taken when the chance (<= 100) beats a random percentage, or when
 * the special handler battle_drop_chance_predicates[chance - 101] returns non-zero; its two
 * halfwords go to party_spirit halfwords index * 2 - 1 and index * 2.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_enemy_roll_drop_row(int index_wide) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember *record;
    BattleEnemyRollDropRowEntry *entries;
    BattleEnemyRollDropRowEntry *entry;
    int i;

    record = battle_members[index];
    entries = (BattleEnemyRollDropRowEntry *)HOST(record->config);
    entry = entries;
    i = 0;
    do {
        u8 chance = (u8)entry->chance;

        if (chance != 0xff) {
            if (chance <= 100) {
                if (game_rand() % 100 < chance) {
                    party_spirit->drops[index - 4].count =
                        ((BattleEnemyRollDropRowEntry *)((char *)entries + i * 6))->value0;
                    party_spirit->drops[index - 4].id =
                        ((BattleEnemyRollDropRowEntry *)((char *)entries + i * 6))->value1;
                    return;
                }
            } else if (battle_drop_chance_predicates[chance - 101]()) {
                party_spirit->drops[index - 4].count =
                    ((BattleEnemyRollDropRowEntry *)((char *)entries + i * 6))->value0;
                party_spirit->drops[index - 4].id =
                    ((BattleEnemyRollDropRowEntry *)((char *)entries + i * 6))->value1;
                return;
            }
        }

        i++;
        entry = (BattleEnemyRollDropRowEntry *)((char *)entry + 6);
    } while (i < 4);
}

/* --- 0x8002BBAC: special drop-chance predicate for chance 104 --- */

/*
 * Special drop-chance predicate for chance 104 (battle_drop_chance_predicates[3],
 * used by battle_enemy_roll_drop_row): never.
 */
int battle_drop_chance_104(void) {
    return 0;
}

/* --- 0x8002BBB4: special drop-chance predicate for chance 103 --- */

/*
 * Special drop-chance predicate for chance 103 (battle_drop_chance_predicates[2]):
 * true one time in five.
 */
int battle_drop_chance_103(void) {
    return game_rand() % 5 == 0;
}

/* --- 0x8002BBFC: special drop-chance predicate for chance 102 --- */

/*
 * Special drop-chance predicate for chance 102 (battle_drop_chance_predicates[1]):
 * true one time in ten.
 */
int battle_drop_chance_102(void) {
    return game_rand() % 10 == 0;
}

/* --- 0x8002BC44: special drop-chance predicate for chance 101 --- */

/*
 * Special drop-chance predicate for chance 101 (battle_drop_chance_predicates[0]):
 * always.
 */
int battle_drop_chance_101(void) {
    return 1;
}

/* --- 0x8002BC4C: retire a defeated battle member --- */

/*
 * Departure from the decomp: the
 * battle member keeps its retail 0x114-byte layout, so its config slot at +0x110
 * holds a guest address (guest.h) instead of a pointer, which on the host would
 * grow the member past its allocation (decision 0010); the config is read through
 * HOST(), in host byte order (battle_data.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * When the member's +0x14 is at most 0, keeps only flag 8 and sets 0x100, clears
 * its state, and for an enemy slot counts the kill, adds the config's +0x1E and
 * +0x20 halfwords to party_spirit's +0x30/+0x34 totals, rolls its drop
 * (battle_enemy_roll_drop_row) and credits the acting party slot's +0x108; a party slot bumps its
 * +0x106 counter.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/*
 * Handles a battle record whose value +0x14 has reached zero: resets its
 * status and modifiers, then updates the shared counters. Slots 4 and
 * above also accumulate the record data's +0x1E/+0x20 and roll a row via
 * battle_enemy_roll_drop_row.
 */
/*
 * battle_member_retire_defeated: the bookkeeping of a knock-out.
 *
 * Game: called after every HP loss; does nothing while HP (+0x14) is above 0. At 0 the
 *   member keeps only flag 8 and gains 0x100 ("down", which battle_slot_is_able
 *   tests), and its statuses, timers and stat modifiers are cleared. A fallen enemy
 *   counts as a kill (party_spirit +0x0C), adds its config's two rewards (+0x1E, +0x20)
 *   to the battle's totals (+0x30, +0x34), rolls its drop (battle_enemy_roll_drop_row)
 *   and credits the acting slot's kill counter (+0x108) when that is a party slot. A
 *   fallen party member counts its own knock-outs (+0x106). The fall and the removal
 *   of the model are not here: the slot's piece task plays them
 *   (battle_slot_task_interaction, or battle_phase_upkeep's states 10 and 11). On the
 *   host, --easy-battles first puts a party member it holds up back at full HP and
 *   returns (skies_easy_battles_spare), so a hit or an instant knock-out status (effect
 *   kinds 5 and 6, battle_effect_damage_then_defeat) never knocks the party out.
 * In: the slot; the acting slot acting_battle_slot (a negative one is not rejected).
 * Out: none.
 * Side effects: the member record, the battle totals, the drop table.
 * Confirmed: read from code (2026-11-16) for the live battles design; not traced in a run
 */
void battle_member_retire_defeated(int index_wide) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* record;
    BattleMemberRetireDefeatedSub* sub;
    BattleParty* stats;
    s16 current_index;

    /* skies: --easy-battles holds the party up: a party member whose HP reached 0 is put
     * back at its maximum and nothing is knocked out (src/features/cheats/easy_battles.c);
     * 0 without the cheat. */
    if (skies_easy_battles_spare(index)) {
        return;
    }
    record = battle_members[index];
    if (record->hp <= 0) {
        /* Keep only flag bit 3, then set 0x100. */
        record->status &= 0x8;
        record->status |= 0x100;
        record->field_0E = 0;
        battle_record_zero_modifiers(record);
        record->state = 0;
        record->timer = 0;
        record->flag_04 = 0;
        record->visible = 0;
        record->flag_06 = 0;
        record->field_0C = 1;

        /* Slots 4..11; slots 0..3 take the else branch. */
        if (index >= 4) {
            stats = party_spirit;
            sub = (BattleMemberRetireDefeatedSub *)HOST(record->config);
            if (stats->enemies_defeated < 0x7fff) {
                stats->enemies_defeated++;
            }
            stats = party_spirit;
            stats->experience += skies_new_game_plus_exp(sub->field_1e, stats->experience); /* skies: New Game+ */
            stats = party_spirit;
            stats->money += sub->field_20;
            ((void (*)(s16))battle_enemy_roll_drop_row)(index);
            current_index = (s8)acting_battle_slot;
            /* Credits the acting slot; a negative index is not rejected. */
            if (current_index <= 3) {
                record = battle_members[current_index];
                if (record->enemies_defeated < 0x7fff) {
                    record->enemies_defeated++;
                }
            }
        /* Slots 0..3: saturating byte counter. */
        } else if (record->knock_outs != 0xff) {
            record->knock_outs++;
        }
    }
}

/*
 * skies_effect_damage_and_silence (port): battle effect 0x47, damage that may leave silence.
 *
 * The game has every part of it but the last: the rules roll its damage and its status
 * (battle_action_handler_mode_47), the immunities below know it, and the status window has its
 * sign, between sleep (0x45), confusion (0x46) and the one of 0x48. Its place in
 * battle_effect_handlers holds the no-op, and no move of the disc has it. A mod's move with it (the
 * pagoda's Hushing Mist and Glint) showed its number and took nothing; and one that showed enough to knock
 * its target out left the battle waiting for ever for a fall that never came (seen 2026-12-28). It
 * does what the others of its row do: the damage, then the status when the roll gave one
 * (battle_effect_handler_kind_72, with the status of kinds 12 and 13).
 */
static void skies_effect_damage_and_silence(void *effect, int target) {
    battle_effect_damage_member(effect, target);
    if ((battle_members[target]->status & 0x100) == 0 &&
        ((BattleEffectHandlerKind72ObjSub *)((void *)TASK_SLOT0(battle_piece_tasks[target])))->timer != -1) {
        battle_effect_handler_kind_12_13(effect, target);
    }
}

/* --- 0x8002BD88: apply one battle effect record --- */

static inline EnemyMove *item_at(int index) { return &enemy_moves[index]; }
static inline s16 capped_add(int value_wide, int amount, int maximum_wide)
{ s16 value = (s16)value_wide; s16 maximum = (s16)maximum_wide; /* skies: narrowed on entry, as on PowerPC */
    value += amount;
    if (maximum < value)
        value = maximum;
    return value;
}
/*
 * battle_effect_apply: apply one battle effect record.
 *
 * Game: kinds 100 and 101 take from or add to the party's Spirit (party_spirit, capped at its
 *   maximum); kinds 0 to 78 go to their handler in battle_effect_handlers. Only while an action
 *   plays (phase 4) the record is filtered first: a target with flag 0x40 takes the
 *   listed status kinds as plain damage or not at all; a target with flag 0x10 takes
 *   nothing; a target with flag 8 takes nothing from Magic or from an enemy action of
 *   type 1; and plain damage from an Attack does nothing to a target whose motion
 *   record says it takes nothing (kind 4). An effect applied in any other phase skips
 *   all four tests.
 * In: the effect record; the battle phase current_battle_phase and the acting slot
 *   acting_battle_slot.
 * Out: none.
 * Side effects: writes the Spirit and member records.
 * Confirmed: read from code (2026-11-16) for the live battles design; not traced in a run
 */
void battle_effect_apply(Effect *effect)
{
    s16 target = effect->target;
    switch (effect->kind) {
    case 100: {
        s16 value = party_spirit->current;
        value -= effect->amount;
        if (value < 0)
            value = 0;
        party_spirit->current = value;
        party_spirit->display = value;
        break;
    }
    case 101: {
        s16 value =
            capped_add(party_spirit->current, effect->amount, party_spirit->limit);
        party_spirit->current = value;
        party_spirit->display = value;
        break;
    }
    default:
        if (current_battle_phase == 4) {
            if (battle_members[target]->status & 0x40) {
                switch (effect->kind) {
                case 4:
                case 6:
                case 8:
                case 10:
                case 13:
                case 62:
                case 68:
                case 69:
                case 70:
                case 71:
                case 72:
                case 73:
                    effect->kind = 0;
                    break;
                case 3:
                case 5:
                case 7:
                case 9:
                case 11:
                case 12:
                case 14:
                case 26:
                    effect->amount = 0;
                    effect->other = 0;
                    return;
                }
            }
            if (battle_members[target]->status & 0x10) {
                effect->amount = 0;
                effect->other = 0;
                return;
            }
            switch (battle_command_records[(*(s8 *)&acting_battle_slot)].kind) {
            case 12:
                if ((battle_members[target]->status & 8) &&
                    (int)item_at(battle_command_records[(*(s8 *)&acting_battle_slot)].value + 36)->spell == 1) {
                    effect->amount = 0;
                    effect->other = 0;
                    return;
                }
                break;
            case 1:
                if (battle_members[target]->status & 8) {
                    effect->amount = 0;
                    effect->other = 0;
                    return;
                }
                break;
            case 3:
                switch (battle_slots[target].kind_08) {
                case 4:
                    if (effect->kind == 0) {
                        effect->amount = 0;
                        effect->other = 0;
                        return;
                    }
                    break;
                }
                break;
            }
        }
        if (effect->kind == 0x47)
            skies_effect_damage_and_silence(effect, target);
        else if (effect->kind >= 0 && effect->kind <= 78)
            battle_effect_handlers[effect->kind](effect, target);
    }
}

/* --- 0x8002C010: start a battle member's target and motion deltas --- */

/*
 * Departure from the decomp: the member table battle_members and the slot-task table battle_piece_tasks are
 * host pointer arrays (config/retail_data.json), so they are indexed by element
 * instead of at retail byte offset index * 4, which on the host lands inside the
 * previous 8-byte pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010.
 *
 * Sets the member's flag 0x200 / 0x00040000 and both +0x00/+0x02 halfwords from the
 * slot task's battle object (slot 0, host +0x28 as `pad[0x24]; void *` puts it) word
 * +0x3C; then flag 0x8 / 0x00100000 with a quarter of +0xF2/+0xF4 added to
 * +0x94/+0x96; then flag 0x4 / 0x00200000 with half of +0xF0 added to +0x88.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_member_start_deltas(void *unused, int index_wide) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember *obj;

    (void)unused;

    obj = battle_members[index];
    obj->field_0E |= 0x200;
    obj->status |= 0x00040000u;
    obj->timer = ((BattleMemberStartDeltasSub *)((void *)TASK_SLOT0(((BattleMemberStartDeltasEntry * *)&battle_piece_tasks)[index])))->value_3c;
    obj->state = obj->timer;

    obj = battle_members[index];
    obj->field_0E |= 0x8;
    obj->status |= 0x00100000u;
    obj->extra_bonuses[0] = obj->base_extras[0] / 4;
    obj->extras[0] += obj->extra_bonuses[0];
    obj->extra_bonuses[1] = obj->base_extras[1] / 4;
    obj->extras[1] += obj->extra_bonuses[1];

    obj = battle_members[index];
    obj->field_0E |= 0x4;
    obj->status |= 0x00200000u;
    obj->stat_bonuses[4] = obj->base_stats[4] / 2;
    obj->stats[4] += obj->stat_bonuses[4];
}

/* --- 0x8002C0FC: battle effect: damage, clearing status 0x40000 --- */

/*
 * battle_effect_damage_and_clear_status_40000: battle effect: damage, clearing status 0x40000.
 *
 * Game: when the slot task's timer is live sets flag 0x80, clears flag 0x200 and status bits
 *   0x40000 and 0x400 and both leading halfwords; then applies the damage (battle_effect_damage_member). A
 *   handler of the effect table battle_effect_handlers, called by battle_effect_apply; the member record is
 *   battle_members[slot] (HP +0x14, max HP +0x18, status word +0x1C, flags +0x0E).
 * In: the effect record (amount +8, timer +2), the target slot.
 * Out: none.
 * Side effects: writes the member record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_effect_damage_and_clear_status_40000(void* effect, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleEffectDamageAndClearStatus40000Inner* inner;
    SkiesBattleMember* obj;

    inner = ((BattleEffectDamageAndClearStatus40000Inner *)TASK_SLOT0(((BattleEffectDamageAndClearStatus40000Outer* *)&battle_piece_tasks)[index]));
    obj = battle_members[index];
    if (inner->field_46 != -1) {
        obj->status |= 0x80;
        obj->field_0E &= ~0x200;
        obj->status &= ~0x00040000u;
        obj->timer = 0;
        obj->state = 0;
        obj->status &= ~0x400u;
    }
    battle_effect_damage_member(effect, index);
}

/* --- 0x8002C188: battle effect: damage (forwarder) --- */

/*
 * battle_effect_damage_forward_a: battle effect: damage (forwarder).
 *
 * Game: calls battle_effect_damage_member. A handler of the effect table battle_effect_handlers, called by battle_effect_apply; the
 *   member record is battle_members[slot] (HP +0x14, max HP +0x18, status word +0x1C, flags +0x0E).
 * In: the effect record (amount +8, timer +2), the target slot.
 * Out: none.
 * Side effects: writes the member record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_effect_damage_forward_a(void *object, int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    battle_effect_damage_member(object, index);
}

/* --- 0x8002C1A8: battle effect: set status 0x40000 with 0x400 and 0x1000000 --- */

/*
 * battle_effect_set_status_40000_held: battle effect: set status 0x40000 with 0x400 and 0x1000000.
 *
 * Game: sets those status bits and flag 0x200 and copies the slot task's target value into both
 *   leading halfwords. A handler of the effect table battle_effect_handlers, called by battle_effect_apply; the
 *   member record is battle_members[slot] (HP +0x14, max HP +0x18, status word +0x1C, flags +0x0E).
 * In: the effect record (amount +8, timer +2), the target slot.
 * Out: none.
 * Side effects: writes the member record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_effect_set_status_40000_held(void* unused, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* obj;
    BattleEffectSetStatus40000HeldObjSub* sub;

    (void)unused;

    obj = battle_members[index];
    obj->status |= 0x01000000u;
    obj->status |= 0x400;
    obj->status |= 0x00040000u;
    obj->field_0E |= 0x200;
    sub = ((void *)TASK_SLOT0(battle_piece_tasks[index]));
    obj->timer = sub->target_value;
    obj->state = obj->timer;
}

/* --- 0x8002C210: effect handler for kind 77 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kind 77 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). Capped add of the amount to s8
 * +0xFE (max +0xFF), sets flags 0x10|0x4 and arms the slot timer (0x30).
 */
void battle_effect_handler_kind_77(BattleEffectHandlerKind77State* state, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* record;
    int delta;
    short value;
    signed char max_value;

    delta = state->value_delta;
    record = battle_members[index];
    value = record->mp;
    max_value = record->max_mp;
    value += delta;

    if (max_value < value) {
        value = max_value;
    }
    record->mp = value;
    battle_members[index]->status |= 0x10;
    battle_members[index]->status |= 0x4;
    ((BattleEffectHandlerKind77Sub*)((void *)TASK_SLOT0(battle_piece_tasks[index])))->timer = 0x30;
}

/* --- 0x8002C28C: battle effect: set status 0x400000 --- */

/*
 * battle_effect_set_status_400000: battle effect: set status 0x400000.
 *
 * Game: sets the bit. A handler of the effect table battle_effect_handlers, called by battle_effect_apply; the
 *   member record is battle_members[slot] (HP +0x14, max HP +0x18, status word +0x1C, flags +0x0E).
 * In: the effect record (amount +8, timer +2), the target slot.
 * Out: none.
 * Side effects: writes the member record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_effect_set_status_400000(void* effect, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    battle_members[index]->status |= 0x00400000U;
}

/* --- 0x8002C2B0: battle effect kind 72 --- */

/*
 * Departure from the decomp: the member table
 * battle_members and the slot-task table battle_piece_tasks are host pointer arrays
 * (config/retail_data.json), so they are indexed by element instead of at retail
 * byte offset index * 4, which on the host lands inside the previous 8-byte pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010.
 *
 * Effect handler for kind 72 of battle_effect_handlers, called by battle_effect_apply as
 * handler(effect, target). Applies the kind-0 effect, then, when the slot gate is open
 * (the slot task's battle object, slot 0 at host +0x28, has +0x46 != -1), clears
 * transient state and sets bit 0x1000.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_effect_handler_kind_72(void* unused, int index_wide) {
    short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* obj;
    unsigned int flags2;

    obj = battle_members[index];
    battle_effect_damage_member(unused, index);

    if (((BattleEffectHandlerKind72ObjSub*)((void *)TASK_SLOT0(battle_piece_tasks[index])))->timer != -1) {
        /* Same body as kind 14 (battle_effect_handler_kind_14). */
        obj->status &= ~0x400u;

        flags2 = obj->status;
        if (flags2 & 0x01000000u) {
            obj->status = flags2 & ~0x01000000u;
            obj->field_0E &= ~0x200;
            obj->status &= ~0x00040000u;
            obj->timer = 0;
            obj->state = 0;
        }

        obj->status |= 0x1000;
    }
}

/* --- 0x8002C360: battle effect: the kind-0 effect, then the gated flag reset --- */

/*
 * Departure from the decomp: the member table battle_members and the slot-task table
 * battle_piece_tasks are host pointer arrays (config/retail_data.json), so they are
 * indexed by element instead of at retail byte offset index * 4, which on the host
 * lands inside the previous 8-byte pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010.
 *
 * Applies the kind-0 effect (battle_effect_damage_member), then, when the slot gate is open (the slot
 * task's battle object, slot 0 at host +0x28, has +0x46 != -1), clears transient
 * state, sets bit 0x800 and clears bit 1 of the member's +0x1C flags.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_effect_kind0_then_flag_reset(void* unused, int index_wide) {
    short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* obj;
    unsigned int flags2;

    obj = battle_members[index];
    battle_effect_damage_member(unused, index);

    if (((BattleEffectHandlerKind72ObjSub*)((void *)TASK_SLOT0(battle_piece_tasks[index])))->timer != -1) {
        obj->status &= ~0x400u;

        flags2 = obj->status;
        if (flags2 & 0x01000000u) {
            obj->status = flags2 & ~0x01000000u;
            obj->field_0E &= ~0x200;
            obj->status &= ~0x00040000u;
            obj->timer = 0;
            obj->state = 0;
        }

        obj->status |= 0x800;
        obj->status &= ~1u;
    }
}

/* --- 0x8002C41C: battle effect: damage, then status 0x400 --- */

/*
 * battle_effect_damage_and_set_status_400: battle effect: damage, then status 0x400.
 *
 * Game: applies the damage; when the slot task's timer is live sets status 0x400 and clears 0x1
 *   and 0x1000. A handler of the effect table battle_effect_handlers, called by battle_effect_apply; the member
 *   record is battle_members[slot] (HP +0x14, max HP +0x18, status word +0x1C, flags +0x0E).
 * In: the effect record (amount +8, timer +2), the target slot.
 * Out: none.
 * Side effects: writes the member record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_effect_damage_and_set_status_400(void* effect, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* record;

    record = battle_members[index];
    battle_effect_damage_member(effect, index);

    if (((BattleEffectHandlerKind72ObjSub*)((void *)TASK_SLOT0(battle_piece_tasks[index])))->timer != -1) {
        record->status |= 0x400;
        record->status &= ~1U;
        record->status &= ~0x1000U;
    }
}

/* --- 0x8002C4A0: battle effect: damage, then defeat outright --- */

/*
 * battle_effect_damage_then_defeat: battle effect: damage, then defeat outright.
 *
 * Game: applies the damage; when the slot task's timer is live sets HP to 0 and retires the
 *   member. A handler of the effect table battle_effect_handlers, called by battle_effect_apply; the member record
 *   is battle_members[slot] (HP +0x14, max HP +0x18, status word +0x1C, flags +0x0E).
 * In: the effect record (amount +8, timer +2), the target slot.
 * Out: none.
 * Side effects: writes the member record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_effect_damage_then_defeat(void* effect, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* record;

    record = battle_members[index];
    battle_effect_damage_member(effect, index);

    if (((BattleEffectHandlerKind72ObjSub*)((void *)TASK_SLOT0(battle_piece_tasks[index])))->timer != -1) {
        record->hp = 0;
        battle_member_retire_defeated(index);
    }
}

/* --- 0x8002C51C: effect handler for kinds 50/51 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kinds 50/51 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). Capped adds: `other` to s8 +0xFE
 * (max +0xFF) and the amount to +0x14 (max +0x18), then battle_slot_update_low_value_flag.
 */
void battle_effect_handler_kind_50_51(BattleEffectHandlerKind5051State* state, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* record;
    short byte_value;
    signed char max_byte_value;
    int max_value;
    int value;

    record = battle_members[index];
    byte_value = record->mp;
    max_byte_value = record->max_mp;
    byte_value += state->byte_delta;

    if (max_byte_value < byte_value) {
        byte_value = max_byte_value;
    }
    record->mp = byte_value;

    record = battle_members[index];
    value = record->hp;
    max_value = record->hp_max;
    value += state->value_delta;

    if (max_value < value) {
        value = max_value;
    }
    record->hp = value;
    battle_slot_update_low_value_flag(index);
}

/* --- 0x8002C5A4: effect handler for kinds 48/49 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kinds 48/49 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). Capped add of the amount to s8 +0xFE
 * (max +0xFF).
 */
void battle_effect_handler_kind_48_49(BattleEffectHandlerKind4849State* state, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* record;
    int delta;
    short value;
    signed char max_value;

    delta = state->value_delta;
    record = battle_members[index];
    value = record->mp;
    max_value = record->max_mp;
    value += delta;

    if (max_value < value) {
        value = max_value;
    }
    record->mp = value;
}

/* --- 0x8002C5E8: battle effect: set status 0x10 and 0x4 --- */

/*
 * battle_effect_set_status_10_and_4: battle effect: set status 0x10 and 0x4.
 *
 * Game: sets both bits. A handler of the effect table battle_effect_handlers, called by battle_effect_apply; the
 *   member record is battle_members[slot] (HP +0x14, max HP +0x18, status word +0x1C, flags +0x0E).
 * In: the effect record (amount +8, timer +2), the target slot.
 * Out: none.
 * Side effects: writes the member record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_effect_set_status_10_and_4(void* unused, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    (void)unused;

    battle_members[index]->status |= 0x10;
    battle_members[index]->status |= 0x4;
}

/* --- 0x8002C61C: battle effect: heal a party member, damage an enemy --- */

/*
 * battle_effect_heal_party_else_damage: battle effect: heal a party member, damage an enemy.
 *
 * Game: for slots 0 to 3 adds the amount to HP up to the maximum and sets the effect timer to 30;
 *   other slots take it as damage. A handler of the effect table battle_effect_handlers, called by
 *   battle_effect_apply; the member record is battle_members[slot] (HP +0x14, max HP +0x18, status word
 *   +0x1C, flags +0x0E).
 * In: the effect record (amount +8, timer +2), the target slot.
 * Out: none.
 * Side effects: writes the member record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_effect_heal_party_else_damage(BattleEffectHealPartyElseDamageInput *input, int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (index < 4) {
        s32 value;
        SkiesBattleMember *record;
        s32 limit;

        record = battle_members[index];
        value = record->hp;
        value += input->amount_08;
        limit = record->hp_max;
        if (limit < value) {
            value = limit;
        }
        record->hp = value;
        battle_slot_update_low_value_flag(index);
        input->timer_02 = 30;
    } else {
        battle_effect_damage_member(input, index);
    }
}

/* --- 0x8002C698: battle effect: damage (forwarder) --- */

/*
 * battle_effect_damage_forward_b: battle effect: damage (forwarder).
 *
 * Game: calls battle_effect_damage_member. A handler of the effect table battle_effect_handlers, called by battle_effect_apply; the
 *   member record is battle_members[slot] (HP +0x14, max HP +0x18, status word +0x1C, flags +0x0E).
 * In: the effect record (amount +8, timer +2), the target slot.
 * Out: none.
 * Side effects: writes the member record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_effect_damage_forward_b(void* effect, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    battle_effect_damage_member(effect, index);
}

/* --- 0x8002C6B8: reset a battle member's transient flags and advance its capped value --- */

/*
 * Departure from the decomp: the member table battle_members is a host pointer
 * array (config/retail_data.json), so it is indexed by element instead of at retail
 * byte offset index * 4, which on the host lands inside the previous 8-byte pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010.
 *
 * Marks flag 0x02000000 when 0x800 is set, clears the status bits of the member's
 * +0x1C flags and bit 0x100 of +0x0E, settles it (battle_record_zero_modifiers), advances the +0x88 and
 * +0x94/+0x96 accumulators for flags 0x4 and 0x8, adds the input's amount to +0x14 capped at
 * +0x18, refreshes the member (battle_slot_update_low_value_flag) and sets the input's timer to 30.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_member_reset_transient_flags(BattleMemberResetTransientFlagsInput *input, int index_wide) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 value;
    SkiesBattleMember *record;
    s32 limit;
    SkiesBattleMember *obj;

    obj = battle_members[index];
    if (obj->status & 0x00000800u) {
        obj->status |= 0x02000000u;
    }
    battle_members[index]->status &= ~0x00000100u;
    battle_members[index]->status &= ~0x00085E80u;
    obj->field_0E &= ~0x100;

    battle_record_zero_modifiers(obj);

    if (obj->field_0E & 0x4) {
        obj->stat_bonuses[4] += obj->base_stats[4] / 2;
        obj->stats[4] += obj->stat_bonuses[4];
    }
    if (obj->field_0E & 0x8) {
        obj->extra_bonuses[0] += obj->base_extras[0] / 4;
        obj->extras[0] += obj->extra_bonuses[0];
        obj->extra_bonuses[1] += obj->base_extras[1] / 4;
        obj->extras[1] += obj->extra_bonuses[1];
    }

    record = battle_members[index];
    value = record->hp;
    value += input->amount;
    limit = record->hp_max;
    if (limit < value) {
        value = limit;
    }
    record->hp = value;
    battle_slot_update_low_value_flag(index);
    input->timer = 30;
}

/* --- 0x8002C810: battle effect: fill the +8 value to 100 with status 0x4 --- */

/*
 * battle_effect_fill_value_set_status_4: battle effect: fill the +8 value to 100 with status 0x4.
 *
 * Game: stores 100 minus the old value at +0xA and 100 at +8; also sets status 0x800000 for a
 *   party slot, 0x2 for an enemy. A handler of the effect table battle_effect_handlers, called by
 *   battle_effect_apply; the member record is battle_members[slot] (HP +0x14, max HP +0x18, status word
 *   +0x1C, flags +0x0E).
 * In: the effect record (amount +8, timer +2), the target slot.
 * Out: none.
 * Side effects: writes the member record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_effect_fill_value_set_status_4(void* effect, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* record;

    record = battle_members[index];
    record->status |= 4;
    record->field_0A = 100 - record->rank;
    record->rank = 100;

    if (index < 4) {
        battle_members[index]->status |= 0x00800000U;
    } else {
        battle_members[index]->status |= 2;
    }
}

/* --- 0x8002C874: battle effect: damage (forwarder) --- */

/*
 * battle_effect_damage_forward_c: battle effect: damage (forwarder).
 *
 * Game: calls battle_effect_damage_member. A handler of the effect table battle_effect_handlers, called by battle_effect_apply; the
 *   member record is battle_members[slot] (HP +0x14, max HP +0x18, status word +0x1C, flags +0x0E).
 * In: the effect record (amount +8, timer +2), the target slot.
 * Out: none.
 * Side effects: writes the member record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_effect_damage_forward_c(void* effect, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    battle_effect_damage_member(effect, index);
}

/* --- 0x8002C894: battle effect: set status 0x40 and clear its 16 values --- */

/*
 * battle_effect_set_status_40: battle effect: set status 0x40 and clear its 16 values.
 *
 * Game: sets the bit and zeroes the 16 halfwords at +0x40. A handler of the effect table
 *   battle_effect_handlers, called by battle_effect_apply; the member record is battle_members[slot] (HP +0x14, max
 *   HP +0x18, status word +0x1C, flags +0x0E).
 * In: the effect record (amount +8, timer +2), the target slot.
 * Out: none.
 * Side effects: writes the member record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_effect_set_status_40(void *unused, int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember *record = battle_members[index];
    int i;

    (void)unused;
    record->status |= 0x40;
    for (i = 0; i < 16; i++) {
        record->resistances[i] = 0;
    }
}

/* --- 0x8002C8FC: battle effect: add Spirit and set status 0x1 --- */

static inline s16 clamp_delta(int limit_wide, int current_wide, s32 delta) { s16 limit = (s16)limit_wide; s16 current = (s16)current_wide; /* skies: narrowed on entry, as on PowerPC */
    current += delta;
    if (limit < current) {
        current = limit;
    }
    return current;
}

/*
 * battle_effect_add_spirit_set_status_1: battle effect: add Spirit and set status 0x1.
 *
 * Game: adds the amount to the party's Spirit (party_spirit) up to its maximum. A handler of the
 *   effect table battle_effect_handlers, called by battle_effect_apply; the member record is battle_members[slot] (HP
 *   +0x14, max HP +0x18, status word +0x1C, flags +0x0E).
 * In: the effect record (amount +8, timer +2), the target slot.
 * Out: none.
 * Side effects: writes the member record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_effect_add_spirit_set_status_1(BattleEffectAddSpiritSetStatus1Input *input, int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember *record = battle_members[index];
    s16 result;

    record->status |= 1;
    result = clamp_delta(party_spirit->limit, party_spirit->current, input->delta_8);
    party_spirit->current = result;
    party_spirit->display = result;
}

/* --- 0x8002C950: battle effect: set status 0x10 --- */

/*
 * battle_effect_set_status_10: battle effect: set status 0x10.
 *
 * Game: sets the bit. A handler of the effect table battle_effect_handlers, called by battle_effect_apply; the
 *   member record is battle_members[slot] (HP +0x14, max HP +0x18, status word +0x1C, flags +0x0E).
 * In: the effect record (amount +8, timer +2), the target slot.
 * Out: none.
 * Side effects: writes the member record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_effect_set_status_10(void* context, int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    (void)context;
    battle_members[index]->status |= 0x10;
}

/* --- 0x8002C974: battle effect: set status 0x8 --- */

/*
 * battle_effect_set_status_8: battle effect: set status 0x8.
 *
 * Game: sets the bit. A handler of the effect table battle_effect_handlers, called by battle_effect_apply; the
 *   member record is battle_members[slot] (HP +0x14, max HP +0x18, status word +0x1C, flags +0x0E).
 * In: the effect record (amount +8, timer +2), the target slot.
 * Out: none.
 * Side effects: writes the member record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_effect_set_status_8(void* context, int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    (void)context;
    battle_members[index]->status |= 8;
}

/* --- 0x8002C998: battle effect: fill the +8 value to 100 with status 0x1 and 0x2 --- */

/*
 * battle_effect_fill_value_set_status_3: battle effect: fill the +8 value to 100 with status 0x1 and 0x2.
 *
 * Game: stores 100 minus the old value at +0xA and 100 at +8. A handler of the effect table
 *   battle_effect_handlers, called by battle_effect_apply; the member record is battle_members[slot] (HP +0x14, max
 *   HP +0x18, status word +0x1C, flags +0x0E).
 * In: the effect record (amount +8, timer +2), the target slot.
 * Out: none.
 * Side effects: writes the member record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_effect_fill_value_set_status_3(void *context, int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember *record;

    (void)context;
    record = battle_members[index];
    record->status |= 2;
    record->status |= 1;
    record->field_0A = 100 - record->rank;
    record->rank = 100;
}

/* --- 0x8002C9DC: effect handler for kind 37 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kind 37 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). Sets +0x8 to 100 and stores the
 * change in +0xA.
 */
void battle_effect_handler_kind_37(void* unused, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* obj;

    (void)unused;

    obj = battle_members[index];
    obj->field_0E |= 0x800;
    obj->field_0A = 100 - obj->rank;
    obj->rank = 100;
}

/* --- 0x8002CA14: effect handler for kind 36 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kind 36 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). Grows +0xA by 10 and adds it to +0x8.
 */
void battle_effect_handler_kind_36(void* unused, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* obj;

    (void)unused;

    obj = battle_members[index];
    obj->field_0E |= 0x400;
    obj->field_0A += 10;
    obj->rank += obj->field_0A;
}

/* --- 0x8002CA54: battle effect: add Spirit --- */

/*
 * battle_effect_add_spirit: battle effect: add Spirit.
 *
 * Game: adds the amount to the party's Spirit (party_spirit: maximum [3], current [4], shown [5])
 *   up to its maximum.
 * In: the effect record.
 * Out: none.
 * Side effects: writes the Spirit.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_effect_add_spirit(BattleEffectAddSpiritInput *input) {
    s16 result = clamp_delta(party_spirit->limit, party_spirit->current, input->delta);

    party_spirit->current = result;
    party_spirit->display = result;
}

/* --- 0x8002CA88: battle effect: set status 0x40000 --- */

/*
 * battle_effect_set_status_40000: battle effect: set status 0x40000.
 *
 * Game: sets it with flag 0x200 and copies the slot object's +0x3C word into both leading
 *   halfwords. A handler of the effect table battle_effect_handlers, called by battle_effect_apply; the member
 *   record is battle_members[slot] (HP +0x14, max HP +0x18, status word +0x1C, flags +0x0E).
 * In: the effect record (amount +8, timer +2), the target slot.
 * Out: none.
 * Side effects: writes the member record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_effect_set_status_40000(void *unused, int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember *record = battle_members[index];

    (void)unused;
    record->field_0E |= 0x200;
    record->status |= 0x40000;
    record->timer = ((BattleEffectSetStatus40000Inner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->field_3C;
    record->state = record->timer;
}

/* --- 0x8002CAD8: battle effect: clear the member's statuses and stat changes, keeping two boosts --- */

/*
 * battle_effect_clear_statuses_keep_boosts: battle effect: clear the member's statuses and stat changes, keeping two boosts.
 *
 * Game: clears status bits 0x85E80 (marking 0x2000000 if 0x800 was set) and flag 0x100, zeroes the
 *   stat modifiers, then re-applies the boosts whose flags 0x4 (Quick) and 0x8 (magic and magic
 *   defence) were set. A handler of the effect table battle_effect_handlers, called by battle_effect_apply; the
 *   member record is battle_members[slot] (HP +0x14, max HP +0x18, status word +0x1C, flags +0x0E).
 * In: the effect record (amount +8, timer +2), the target slot.
 * Out: none.
 * Side effects: writes the member record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_effect_clear_statuses_keep_boosts(void *unused, int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember *obj;
    s16 flags;

    (void)unused;

    obj = battle_members[index];
    if (obj->status & 0x800u) {
        obj->status |= 0x02000000u;
    }
    obj->status &= ~0x00085e80u;

    flags = obj->field_0E;
    obj->field_0E &= ~0x100;
    battle_record_zero_modifiers(obj);

    if ((flags >> 2) & 1) {
        obj->field_0E |= 0x4;
        obj->stat_bonuses[4] += obj->base_stats[4] / 2;
        obj->stats[4] += obj->stat_bonuses[4];
    }

    if (flags & 0x8) {
        obj->field_0E |= 0x8;
        obj->extra_bonuses[0] += obj->base_extras[0] / 4;
        obj->extras[0] += obj->extra_bonuses[0];
        obj->extra_bonuses[1] += obj->base_extras[1] / 4;
        obj->extras[1] += obj->extra_bonuses[1];
    }
}

/* --- 0x8002CBF8: battle effect: heal and clear every status but 0x8 --- */

/*
 * battle_effect_heal_and_clear_statuses: battle effect: heal and clear every status but 0x8.
 *
 * Game: keeps only status bit 0x8, adds the amount to HP up to the maximum and sets the effect
 *   timer to 30. A handler of the effect table battle_effect_handlers, called by battle_effect_apply; the member
 *   record is battle_members[slot] (HP +0x14, max HP +0x18, status word +0x1C, flags +0x0E).
 * In: the effect record (amount +8, timer +2), the target slot.
 * Out: none.
 * Side effects: writes the member record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_effect_heal_and_clear_statuses(BattleEffectHealAndClearStatusesInput* input, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    int value;
    SkiesBattleMember* state;
    int max;

    battle_members[index]->status &= 0x8;
    state = battle_members[index];
    value = state->hp;
    value += input->field_8;
    max = state->hp_max;
    if (max < value) {
        value = max;
    }
    state->hp = value;
    battle_slot_update_low_value_flag(index);
    input->field_2 = 0x1e;
}

/* --- 0x8002CC74: effect handler for kind 26 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kind 26 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). Clears status modifiers and sets each
 * of the six +0xA0 modifiers to -base/4 (flag 0x80000), then recomputes.
 */
void battle_effect_handler_kind_26(void* unused, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* obj;
    int delta;

    (void)unused;

    obj = battle_members[index];
    battle_record_zero_modifiers(obj);
    obj->field_0E &= ~0x8;
    obj->field_0E &= ~0x4;
    obj->status &= ~0x00100000u;
    obj->status &= ~0x00200000u;
    obj->status &= ~0x00000400u;

    if (obj->status & 0x01000000u) {
        obj->status &= ~0x01000000u;
        obj->field_0E &= ~0x200;
        obj->status &= ~0x00040000u;
        obj->timer = 0;
        obj->state = 0;
    }

    /* The 0x4/0x8 clears below repeat the ones above (retail). */
    obj->field_0E |= 0x100;
    obj->field_0E &= ~0x4;
    obj->field_0E &= ~0x8;
    obj->status |= 0x00080000u;

    /* Modifiers +0xA0 were just zeroed: each becomes -base/4. */
    delta = obj->base_extras[0] / 4;
    obj->extra_bonuses[0] -= delta;
    delta = obj->base_extras[1] / 4;
    obj->extra_bonuses[1] -= delta;
    delta = obj->base_extras[2] / 4;
    obj->extra_bonuses[2] -= delta;
    delta = obj->base_extras[3] / 4;
    obj->extra_bonuses[3] -= delta;
    delta = obj->base_extras[4] / 4;
    obj->extra_bonuses[4] -= delta;
    delta = obj->base_extras[5] / 4;
    obj->extra_bonuses[5] -= delta;
    battle_record_recompute_derived_stats(obj);
}

/* --- 0x8002CDF0: effect handler for kind 25 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kind 25 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). Halves element 4 of the five-entry
 * stats (modifier +0x92 -= base/2), then adds it to derived +0x88.
 */
void battle_effect_handler_kind_25(void* unused, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* obj;
    int delta;

    (void)unused;

    obj = battle_members[index];
    obj->field_0E |= 0x80;
    delta = obj->base_stats[4] / 2;
    obj->stat_bonuses[4] -= delta;
    obj->stats[4] += obj->stat_bonuses[4];
}

/* --- 0x8002CE40: effect handler for kind 24 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kind 24 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). Quarter penalty on element 1 of the
 * six-entry stats (modifier +0xA2, derived +0x96).
 */
void battle_effect_handler_kind_24(void* unused, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* obj;
    int delta;

    (void)unused;

    obj = battle_members[index];
    obj->field_0E |= 0x40;
    delta = obj->base_extras[1] / 4;
    obj->extra_bonuses[1] -= delta;
    obj->extras[1] += obj->extra_bonuses[1];
}

/* --- 0x8002CE8C: effect handler for kind 23 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kind 23 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). Quarter penalty on element 0 of the
 * six-entry stats (modifier +0xA0, derived +0x94).
 */
void battle_effect_handler_kind_23(void* unused, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* obj;
    int delta;

    (void)unused;

    obj = battle_members[index];
    obj->field_0E |= 0x20;
    delta = obj->base_extras[0] / 4;
    obj->extra_bonuses[0] -= delta;
    obj->extras[0] += obj->extra_bonuses[0];
}

/* --- 0x8002CED8: effect handler for kind 22 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kind 22 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). Adds base/4 to all six +0xA0 modifiers
 * and recomputes the derived stats.
 */
void battle_effect_handler_kind_22(void* unused, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember** table;
    SkiesBattleMember* obj;

    (void)unused;

    table = battle_members;
    obj = table[index];
    obj->field_0E |= 0x10;
    obj->extra_bonuses[0] += obj->base_extras[0] / 4;
    obj->extra_bonuses[1] += obj->base_extras[1] / 4;
    obj->extra_bonuses[2] += obj->base_extras[2] / 4;
    obj->extra_bonuses[3] += obj->base_extras[3] / 4;
    obj->extra_bonuses[4] += obj->base_extras[4] / 4;
    obj->extra_bonuses[5] += obj->base_extras[5] / 4;
    battle_record_recompute_derived_stats(obj);
}

/* --- 0x8002CFA8: effect handler for kind 21 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kind 21 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). Sets the +0xA0/+0xA2 modifiers to base/4
 * (flag 0x100000) and adds them to derived +0x94/+0x96.
 */
void battle_effect_handler_kind_21(void* unused, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* obj;

    (void)unused;

    obj = battle_members[index];
    obj->field_0E |= 0x8;
    obj->status |= 0x100000;
    obj->extra_bonuses[0] = obj->base_extras[0] / 4;
    obj->extras[0] += obj->extra_bonuses[0];
    obj->extra_bonuses[1] = obj->base_extras[1] / 4;
    obj->extras[1] += obj->extra_bonuses[1];
}

/* --- 0x8002D018: effect handler for kind 20 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kind 20 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). Sets modifier +0x92 to base +0xF0 / 2
 * (flag 0x200000) and adds it to derived +0x88.
 */
void battle_effect_handler_kind_20(void* unused, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* obj;

    (void)unused;

    obj = battle_members[index];
    obj->field_0E |= 0x4;
    obj->status |= 0x200000;
    obj->stat_bonuses[4] = obj->base_stats[4] / 2;
    obj->stats[4] += obj->stat_bonuses[4];
}

/* --- 0x8002D06C: effect handler for kind 19 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kind 19 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). Adds base/4 to modifier +0xA2 (element 1)
 * and adds the modifier to derived +0x96.
 */
void battle_effect_handler_kind_19(void* unused, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* obj;
    int delta;

    (void)unused;

    obj = battle_members[index];
    obj->field_0E |= 0x2;
    delta = obj->base_extras[1] / 4;
    obj->extra_bonuses[1] += delta;
    obj->extras[1] += obj->extra_bonuses[1];
}

/* --- 0x8002D0B8: effect handler for kind 18 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kind 18 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). Adds base/4 to modifier +0xA0 (element 0)
 * and adds the modifier to derived +0x94.
 */
void battle_effect_handler_kind_18(void* unused, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* obj;
    int delta;

    (void)unused;

    obj = battle_members[index];
    obj->field_0E |= 0x8;
    delta = obj->base_extras[0] / 4;
    obj->extra_bonuses[0] += delta;
    obj->extras[0] += obj->extra_bonuses[0];
}

/* --- 0x8002D104: effect handler for kind 17 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kind 17 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). Clears the kind 20/21 bonuses (keeping the
 * kind-26 penalty), then applies the kind-0 effect (battle_effect_damage_member).
 */
void battle_effect_handler_kind_17(void* effect, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* obj;
    unsigned int flags2;
    int delta;

    obj = battle_members[index];
    flags2 = obj->status;
    if ((flags2 & 0x00100000u) || (flags2 & 0x00200000u)) {
        battle_record_zero_modifiers(obj);
    }

    /* Kind-26 penalty still active: re-apply it after the reset. */
    if (obj->status & 0x00080000u) {
        battle_record_zero_modifiers(obj);
        delta = obj->base_extras[0] / 4;
        obj->extra_bonuses[0] -= delta;
        delta = obj->base_extras[1] / 4;
        obj->extra_bonuses[1] -= delta;
        delta = obj->base_extras[2] / 4;
        obj->extra_bonuses[2] -= delta;
        delta = obj->base_extras[3] / 4;
        obj->extra_bonuses[3] -= delta;
        delta = obj->base_extras[4] / 4;
        obj->extra_bonuses[4] -= delta;
        delta = obj->base_extras[5] / 4;
        obj->extra_bonuses[5] -= delta;
        battle_record_recompute_derived_stats(obj);
    }

    obj->field_0E &= ~0x8;
    obj->field_0E &= ~0x4;
    obj->field_0E &= ~0x200;
    obj->status &= ~0x00100000u;
    obj->status &= ~0x00200000u;
    obj->status &= ~0x00040000u;
    obj->timer = 0;
    obj->state = 0;
    battle_effect_damage_member(effect, index);
}

/* --- 0x8002D27C: effect handler for kind 16 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kind 16 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). Clears the kind 20/21 bonuses and re-applies
 * the kind-26 penalty while flag 0x80000 is set.
 */
void battle_effect_handler_kind_16(void* unused, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* obj;
    unsigned int flags2;
    int delta;

    (void)unused;

    obj = battle_members[index];
    flags2 = obj->status;
    if ((flags2 & 0x00100000u) || (flags2 & 0x00200000u)) {
        battle_record_zero_modifiers(obj);
    }

    /* Kind-26 penalty still active: re-apply it after the reset. */
    if (obj->status & 0x00080000u) {
        battle_record_zero_modifiers(obj);
        delta = obj->base_extras[0] / 4;
        obj->extra_bonuses[0] -= delta;
        delta = obj->base_extras[1] / 4;
        obj->extra_bonuses[1] -= delta;
        delta = obj->base_extras[2] / 4;
        obj->extra_bonuses[2] -= delta;
        delta = obj->base_extras[3] / 4;
        obj->extra_bonuses[3] -= delta;
        delta = obj->base_extras[4] / 4;
        obj->extra_bonuses[4] -= delta;
        delta = obj->base_extras[5] / 4;
        obj->extra_bonuses[5] -= delta;
        battle_record_recompute_derived_stats(obj);
    }

    obj->field_0E &= ~0x8;
    obj->field_0E &= ~0x4;
    obj->field_0E &= ~0x200;
    obj->status &= ~0x00100000u;
    obj->status &= ~0x00200000u;
    obj->status &= ~0x00040000u;
    obj->timer = 0;
    obj->state = 0;
}

/* --- 0x8002D3D0: effect handler for kind 15 of battle_effect_handlers --- */

/* Effect handler for kind 15 of battle_effect_handlers: no-op. */
void battle_effect_handler_kind_15(void) {
}

/* --- 0x8002D3D4: effect handler for kind 14 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kind 14 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). Clears transient state and sets status bit
 * 0x1000. The ungated form of kind 72.
 */
void battle_effect_handler_kind_14(void* unused, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* obj;
    unsigned int flags2;

    (void)unused;

    obj = battle_members[index];
    obj->status &= ~0x400u;
    flags2 = obj->status;
    if (flags2 & 0x01000000u) {
        obj->status = flags2 & ~0x01000000u;
        obj->field_0E &= ~0x200;
        obj->status &= ~0x00040000u;
        obj->timer = 0;
        obj->state = 0;
    }
    obj->status |= 0x1000;
}

/* --- 0x8002D43C: effect handler for kinds 12/13 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kinds 12/13 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). Clears transient state and sets status
 * bit 0x200.
 */
void battle_effect_handler_kind_12_13(void* unused, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* obj;
    unsigned int flags2;

    (void)unused;

    obj = battle_members[index];
    obj->status &= ~0x400u;
    flags2 = obj->status;
    if (flags2 & 0x01000000u) {
        obj->status = flags2 & ~0x01000000u;
        obj->field_0E &= ~0x200;
        obj->status &= ~0x00040000u;
        obj->timer = 0;
        obj->state = 0;
    }
    obj->status |= 0x200;
}

/* --- 0x8002D4A4: effect handler for kind 11 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kind 11 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). Clears transient state, sets status bit
 * 0x800 and clears bit 0x1.
 */
void battle_effect_handler_kind_11(void* unused, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* obj;
    unsigned int flags2;

    (void)unused;

    obj = battle_members[index];
    obj->status &= ~0x400u;
    flags2 = obj->status;
    if (flags2 & 0x01000000u) {
        obj->status = flags2 & ~0x01000000u;
        obj->status &= ~0x00040000u;
        obj->field_0E &= ~0x200;
        obj->timer = 0;
        obj->state = 0;
    }
    obj->status |= 0x800;
    obj->status &= ~1u;
}

/* --- 0x8002D518: effect handler for kinds 9/10 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kinds 9/10 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). Sets status bit 0x400 and clears bits
 * 0x1 and 0x1000 in +0x1C.
 */
void battle_effect_handler_kind_9_10(void* unused, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* obj;

    (void)unused;

    obj = battle_members[index];
    obj->status |= 0x400;
    obj->status &= ~1u;
    obj->status &= ~0x1000u;
}

/* --- 0x8002D554: effect handler for kind 8 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kind 8 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). When the gate is open, enters status state 3
 * (the kind-7 body), then always applies the kind-0 effect.
 */
void battle_effect_handler_kind_8(void* effect, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleEffectDamageAndClearStatus40000Inner* inner;
    SkiesBattleMember* obj;

    inner = ((BattleEffectDamageAndClearStatus40000Inner *)TASK_SLOT0(((BattleEffectDamageAndClearStatus40000Outer* *)&battle_piece_tasks)[index]));
    /* Gate: halfword +0x46 of the slot's sub-object is not -1. */
    if (inner->field_46 != -1) {
        obj = battle_members[index];
        if (obj->status & 0x800u) {
            obj->status |= 0x02000000u;
        }
        obj->field_0E = 0;
        obj->status &= 8u;
        obj->status |= 0x4000u;
        obj->flag_04 = 3;
        obj->timer = 0;
        obj->state = 0;
        battle_record_zero_modifiers(obj);
    }
    battle_effect_damage_member(effect, index);
}

/* --- 0x8002D60C: effect handler for kind 7 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kind 7 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). Enters status state 3: keeps only flag bit 3,
 * sets 0x4000 and byte +0x4 = 3, and resets the stat modifiers.
 */
void battle_effect_handler_kind_7(void* unused, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* obj;
    unsigned int flags;

    (void)unused;

    obj = battle_members[index];
    flags = obj->status;
    if (flags & 0x800u) {
        obj->status = flags | 0x02000000u;
    }
    obj->field_0E = 0;
    obj->status &= 8u;
    obj->status |= 0x4000u;
    obj->flag_04 = 3;
    obj->timer = 0;
    obj->state = 0;
    battle_record_zero_modifiers(obj);
}

/* --- 0x8002D684: zero a battle record's stat modifiers and recompute --- */

/*
 * Zeroes a battle record's stat modifier arrays (+0x34[6], +0x60[16],
 * +0x8A[5], +0xA0[6]) and recomputes the derived stats.
 */
/*
 * battle_record_zero_modifiers: zero a battle record's stat modifiers and recompute.
 *
 * Game: clears the modifier arrays at +0x34, +0x60, +0x8A and +0xA0 and calls battle_record_recompute_derived_stats.
 * In: the member record.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_record_zero_modifiers(BattleRecordZeroModifiersObj* obj) {
    obj->field_34[0] = 0;
    obj->field_34[1] = 0;
    obj->field_34[2] = 0;
    obj->field_34[3] = 0;
    obj->field_34[4] = 0;
    obj->field_34[5] = 0;
    obj->field_60[0] = 0;
    obj->field_60[1] = 0;
    obj->field_60[2] = 0;
    obj->field_60[3] = 0;
    obj->field_60[4] = 0;
    obj->field_60[5] = 0;
    obj->field_60[6] = 0;
    obj->field_60[7] = 0;
    obj->field_60[8] = 0;
    obj->field_60[9] = 0;
    obj->field_60[10] = 0;
    obj->field_60[11] = 0;
    obj->field_60[12] = 0;
    obj->field_60[13] = 0;
    obj->field_60[14] = 0;
    obj->field_60[15] = 0;
    obj->field_8a[0] = 0;
    obj->field_8a[1] = 0;
    obj->field_8a[2] = 0;
    obj->field_8a[3] = 0;
    obj->field_8a[4] = 0;
    obj->field_a0[0] = 0;
    obj->field_a0[1] = 0;
    obj->field_a0[2] = 0;
    obj->field_a0[3] = 0;
    obj->field_a0[4] = 0;
    obj->field_a0[5] = 0;
    battle_record_recompute_derived_stats(obj);
}

/* --- 0x8002D72C: recomputes a battle record's derived stats as clamp(modifier + base) --- */

/*
 * Recomputes a battle record's derived stats as clamp(modifier + base).
 * Each sum is truncated to s16 (s8 for +0x5) before it is clamped.
 */
void battle_record_recompute_derived_stats(BattleRecordRecomputeDerivedStatsObj* obj) {
    s16 value;
    s8 byte_value;
    int i;

    value = obj->field_2 + obj->field_b8;
    if (value < 0) {
        value = 0;
    }
    obj->field_0 = value;

    byte_value = obj->field_6 + obj->field_b9;
    if (byte_value < 1) {
        byte_value = 1;
    } else if (byte_value > obj->field_b9 * 2) {
        byte_value = obj->field_b9 * 2;
    }
    obj->field_5 = byte_value;

    value = obj->field_a + obj->field_ba;
    if (value < 1) {
        value = 1;
    } else if (value > obj->field_ba * 2) {
        value = obj->field_ba * 2;
    }
    obj->field_8 = value;

    /* +0x28[6] = clamp(+0x34 + +0xBC, 0, 255) */
    for (i = 0; i < 6; i++) {
        value = obj->field_34[i] + obj->field_bc[i];
        if (value < 0) {
            value = 0;
        } else if (value > 255) {
            value = 255;
        }
        obj->field_28[i] = value;
    }

    /* +0x40[16] = clamp(+0x60 + +0xC8, 0, 255) */
    for (i = 0; i < 16; i++) {
        value = obj->field_60[i] + obj->field_c8[i];
        if (value < 0) {
            value = 0;
        } else if (value > 255) {
            value = 255;
        }
        obj->field_40[i] = value;
    }

    /* +0x80[5] = clamp(+0x8A + +0xE8, 1, 2 * base) */
    for (i = 0; i < 5; i++) {
        value = obj->field_8a[i] + obj->field_e8[i];
        if (value < 1) {
            value = 1;
        } else if (value > obj->field_e8[i] * 2) {
            value = obj->field_e8[i] * 2;
        }
        obj->field_80[i] = value;
    }

    /* +0x94[6] = clamp(+0xA0 + +0xF2, 1, 2 * base) */
    for (i = 0; i < 6; i++) {
        value = obj->field_a0[i] + obj->field_f2[i];
        if (value < 1) {
            value = 1;
        } else if (value > obj->field_f2[i] * 2) {
            value = obj->field_f2[i] * 2;
        }
        obj->field_94[i] = value;
    }
}

/* --- 0x8002DA24: effect handler for kind 6 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kind 6 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). Gate open: zero +0x14 and run battle_member_retire_defeated;
 * otherwise apply the kind-0 effect (battle_effect_damage_member).
 */
void battle_effect_handler_kind_6(void* effect, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleEffectDamageAndClearStatus40000Inner* inner;
    SkiesBattleMember* obj;

    inner = ((BattleEffectDamageAndClearStatus40000Inner *)TASK_SLOT0(((BattleEffectDamageAndClearStatus40000Outer* *)&battle_piece_tasks)[index]));
    if (inner->field_46 != -1) {
        obj = battle_members[index];
        obj->hp = 0;
        battle_member_retire_defeated(index);
    } else {
        battle_effect_damage_member(effect, index);
    }
}

/* --- 0x8002DA88: effect handler for kind 5 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kind 5 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). Zeroes the record value +0x14 and runs
 * battle_member_retire_defeated.
 */
void battle_effect_handler_kind_5(void* unused, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* obj;

    (void)unused;

    obj = battle_members[index];
    obj->hp = 0;
    battle_member_retire_defeated(index);
}

/* --- 0x8002DAC8: effect handler for kind 4 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kind 4 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). When the gate is open, sets status bit 0x80
 * and clears transient state (kind-3 body), then applies the kind-0 effect.
 */
void battle_effect_handler_kind_4(void* effect, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleEffectDamageAndClearStatus40000Inner* inner;
    SkiesBattleMember* obj;

    inner = ((BattleEffectDamageAndClearStatus40000Inner *)TASK_SLOT0(((BattleEffectDamageAndClearStatus40000Outer* *)&battle_piece_tasks)[index]));
    obj = battle_members[index];
    if (inner->field_46 != -1) {
        obj->status |= 0x80;
        obj->field_0E &= ~0x200;
        obj->status &= ~0x00040000u;
        obj->timer = 0;
        obj->state = 0;
        obj->status &= ~0x400u;
    }
    battle_effect_damage_member(effect, index);
}

/* --- 0x8002DB54: effect handler for kind 3 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kind 3 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). Sets status bit 0x80 and clears transient
 * state. The ungated form of kind 4.
 */
void battle_effect_handler_kind_3(void* unused, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* obj;

    (void)unused;

    obj = battle_members[index];
    obj->status |= 0x80;
    obj->field_0E &= ~0x200;
    obj->status &= ~0x00040000u;
    obj->timer = 0;
    obj->state = 0;
    obj->status &= ~0x400u;
}

/* --- 0x8002DBA8: effect handler for kinds 31/32 of battle_effect_handlers, called by battle_effect_apply as handler(effect, target) --- */

/*
 * Effect handler for kinds 31/32 of battle_effect_handlers, called by
 * battle_effect_apply as handler(effect, target). Capped add of the amount to +0x14
 * (max +0x18), battle_slot_update_low_value_flag, then effect+0x2 = 0x1E.
 */
void battle_effect_handler_kind_31_32(BattleEffectHealAndClearStatusesInput* input, int index_wide) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* state;
    int max;
    int value;

    state = battle_members[index];
    value = state->hp;
    value += input->field_8;
    max = state->hp_max;
    if (max < value) {
        value = max;
    }
    state->hp = value;
    battle_slot_update_low_value_flag(index);
    input->field_2 = 0x1e;
}

/* --- 0x8002DC14: battle effect: take the amount from a member's HP --- */

/*
 * battle_effect_damage_member: battle effect: take the amount from a member's HP.
 *
 * Game: where a hit's damage leaves HP (effect kind 0). In order: the member's running
 *   counter chance rises (battle_slot_advance_accumulator); a hit that was not a miss
 *   (its command record's result +0x08) wakes it (clears statuses 0xC00 and the held
 *   0x40000 state); a member under status 0x800 has its command replaced by a plain
 *   attack on nobody; HP (+0x14) drops by the amount, down to 0; a member at 0 is
 *   retired (battle_member_retire_defeated); the low-HP flag is refreshed; and pending
 *   bit 1 of +0x10 is set (and bit 2 when the acting slot's command is Magic).
 * In: the effect record (amount +8, +2), the target slot; the acting slot
 *   acting_battle_slot, which must be a real slot (it indexes the command records).
 * Out: none.
 * Side effects: writes the member and command records.
 * Confirmed: read from code (2026-11-16) for the live battles design; not traced in a run
 */
void battle_effect_damage_member(BattleEffectDamageMemberObjInput* input, int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* obj;
    int value;
    int input_delta;
    s16 signed_index;

    battle_slot_advance_accumulator(index);
    signed_index = index;
    obj = battle_members[signed_index];
    value = obj->hp;

    if (battle_command_records[signed_index].result_08 != 0) {
        u32 flags2;

        flags2 = obj->status;
        if (flags2 & 0x800) {
            battle_members[signed_index]->status |= 0x02000000U;
        }
        obj->status &= ~0xc00U;
        if (obj->status & 0x01000000U) {
            obj->status &= ~0x01000000U;
            obj->status &= ~0x00040000U;
            obj->field_0E &= ~0x200;
            obj->timer = 0;
            obj->state = 0;
        }
    }

    input_delta = input->field_8;
    if (obj->status & 0x800) {
        battle_command_records[signed_index].kind = 3;
        battle_command_records[signed_index].target = -1;
        battle_command_records[signed_index].value = 0;
    }

    value -= input_delta;
    if (value < 0) {
        value = 0;
    }
    obj->hp = value;
    battle_member_retire_defeated(index);
    battle_slot_update_low_value_flag(index);
    input->field_2 = 0;
    battle_members[signed_index]->round_flags |= 1;
    if (battle_command_records[(s8)acting_battle_slot].kind == 1) {
        battle_members[signed_index]->round_flags |= 2;
    }
}

/* --- 0x8002DD88: no-op effect handler --- */

/* No-op effect handler: fills 18 kind slots of battle_effect_handlers, the effect-kind
   table battle_effect_apply dispatches through as void (*)(Effect *, s16). */
void battle_effect_handler_noop(void) {
}

/* --- 0x8002DD8C: build and apply an effect record for a slot --- */

/* Builds a 0x10-byte effect record for actor `index` (kind = effect_kind, amount and
   other from the actor's +0x24->+0x3C/+0x40), applies it with battle_effect_apply and
   frees it. Kind 0x2C, and kinds 0x3D/0x3E on the current actor, then apply a
   second record to the current actor (acting_battle_slot). */
/*
 * battle_effect_apply_to_slot: applies the result held in a slot's piece as one effect.
 *
 * Game: the one call that turns a resolved result into a change (docs/game/battles.md,
 *   "When the damage lands"). It builds a 0x10-byte effect record (target; the amount
 *   and second amount from the piece's +0x3C and +0x40; the kind) and gives it to
 *   battle_effect_apply, whose handler for the kind changes the member: kind 0 takes the
 *   amount from HP (battle_effect_damage_member), 31 and 32 add it, 5 and 6 take all of
 *   it, the status kinds set their status. Kind 0x2C then gives the acting slot its own
 *   piece's amount as HP (kind 0x1F: a drain); kinds 0x3D and 0x3E, applied to the
 *   acting slot, then take all of the acting slot's HP.
 * In: the target slot, a value for the record's +0x02 (the handlers overwrite it and
 *   the record is freed, so nothing later reads it), the effect kind (16-bit); the
 *   acting slot acting_battle_slot for the two follow-ups.
 * Out: none.
 * Side effects: allocates and frees the record; writes member records.
 * Confirmed: read from code (2026-11-16) for the live battles design; not traced in a
 *   run. The upkeep (battle_phase_upkeep) calls it with kind 0 outside any action, for
 *   a charging member's cost.
 */
void battle_effect_apply_to_slot(int index_wide, int hit_kind_wide, int effect_kind_wide) { s16 index = (s16)index_wide; s16 hit_kind = (s16)hit_kind_wide; s16 effect_kind = (s16)effect_kind_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleEffectApplyToSlotObjInner* inner;
    BattleEffectApplyToSlotObjCmd* cmd;
    BattleEffectApplyToSlotObjCmd* cmd2;

    inner = ((BattleEffectApplyToSlotObjInner *)TASK_SLOT0(((BattleEffectApplyToSlotObjOuter* *)&battle_piece_tasks)[index]));
    /* Zero-filled; field_6 is the effect kind read by battle_effect_apply. */
    cmd = arena_allocate_tracked(0x10);
    cmd->field_0 = index;
    cmd->field_8 = inner->field_3c;
    cmd->field_c = inner->field_40;
    cmd->field_2 = hit_kind;
    cmd->field_4 = 0xf;
    cmd->field_6 = effect_kind;
    battle_effect_apply(cmd);
    /* Frees the record; the field_6 stores below write to freed memory. */
    arena_free_list0_clone(cmd);

    /* Kinds 0x3D/0x3E (current actor only) and 0x2C add a follow-up. */
    if (effect_kind >= 0x3d) {
        goto upper_range;
    }
    if (effect_kind == 0x2c) {
        goto player_case;
    }
    goto done;

upper_range:
    if (effect_kind >= 0x3f) {
        goto done;
    }
    if (index != (s8)acting_battle_slot) {
        goto done;
    }
    cmd->field_6 = 0;
    cmd2 = arena_allocate_tracked(0x10);
    cmd2->field_0 = (s8)acting_battle_slot;
    /* Follow-up kind 0: amount from the current actor slot +0x14. */
    cmd2->field_8 = battle_members[(s8)acting_battle_slot]->hp;
    cmd2->field_2 = hit_kind;
    cmd2->field_4 = 0xf;
    cmd2->field_6 = 0;
    battle_effect_apply(cmd2);
    arena_free_list0_clone(cmd2);
    goto done;

player_case:
    cmd->field_6 = 0;
    inner = ((BattleEffectApplyToSlotObjInner *)TASK_SLOT0(((BattleEffectApplyToSlotObjOuter* *)&battle_piece_tasks)[(s8)acting_battle_slot]));
    cmd2 = arena_allocate_tracked(0x10);
    cmd2->field_0 = (s8)acting_battle_slot;
    cmd2->field_8 = inner->field_3c;
    cmd2->field_2 = hit_kind;
    cmd2->field_4 = 0xf;
    /* Follow-up kind 0x1F for the current actor. */
    cmd2->field_6 = 0x1f;
    battle_effect_apply(cmd2);
    arena_free_list0_clone(cmd2);

done:
    return;
}

/* --- 0x8002DF0C: resolve a battle actor's queued actions --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout (battle_object.h), so its
 * owner word (+0x1DC, tested only against 0) is a guest address, where the decomp's
 * view declared a host pointer that the host put at +0x1E0. battle_slot_set_activity_mode_guarded is declared
 * with its prototype (the decomp declares it without one).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Reports the action to the actor's member (battle_slot_set_activity_mode_guarded, or battle_status_window_show_or_hide_gated when it is
 * 0). With an owner (+0x1DC) applies the result kind (+0x42): HP changes by the
 * value (+0x38, battle_status_window_set_pending_step), the member's display state (battle_status_window_set_step_gated), status
 * masks (battle_status_window_clear_or_latch_mask) and, for kind 3, the status flags of each of the three queued
 * actions (+0x3C, each then reset to -1). Clears flag 0x08000000 of +0xF0 when
 * `clear_flag` is set and resets the value and the result kind to -1.
 */

void battle_actor_resolve_queued_actions(BattleActorResolveQueuedActionsObjContext *context, s32 clear_flag, s32 action) {
    BattleState *state;
    s16 i;

    state = ((BattleObject *)TASK_SLOT0(context))->state;
    if ((s16)action != 0) {
        ((void (*)(s32, s8, s32, s32))battle_slot_set_activity_mode_guarded)(state->slot, 1, action, 1);
    } else {
        ((void (*)(unsigned char, s32))battle_status_window_show_or_hide_gated)(state->slot, 1);
    }

    if (state->owner_1DC != 0) {
        switch (state->state_42) {
        case 6:
            if (state->value_38 >= 0) {
                battle_status_window_set_pending_step(state->slot, state->value_38);
            }
            ((void (*)(unsigned char, s32))battle_status_window_set_step_gated)(state->slot, 6);
            battle_status_window_clear_or_latch_mask(state->slot, 0xfd, 1);
            break;
        case 2:
            ((void (*)(unsigned char, s32))battle_status_window_set_step_gated)(state->slot, 3);
            if (state->value_38 >= 0) {
                battle_status_window_set_pending_step(state->slot, state->value_38);
            } else {
                battle_status_window_set_pending_step(state->slot, 0);
            }
            break;
        case 1:
            if (state->value_38 >= 0) {
                battle_status_window_set_pending_step(state->slot, -state->value_38);
            } else {
                battle_status_window_set_pending_step(state->slot, 0);
            }
        case 0:
            ((void (*)(unsigned char, s32))battle_status_window_set_step_gated)(state->slot, 6);
            battle_status_window_clear_or_latch_mask(state->slot, 0x700, 1);
            break;
        case 8:
            if (state->value_38 >= 0) {
                battle_status_window_set_pending_step(state->slot, state->value_38);
            } else {
                battle_status_window_set_pending_step(state->slot, 0);
            }
            ((void (*)(unsigned char, s32))battle_status_window_set_step_gated)(state->slot, 6);
            battle_status_window_clear_or_latch_mask(state->slot, 0xff, 1);
            break;
        case 4:
            if (state->value_38 >= 0) {
                ((void (*)(unsigned char, s32))battle_status_window_set_step_gated)(state->slot, 4);
                battle_status_window_set_pending_step(state->slot, -state->value_38);
            } else {
                ((void (*)(unsigned char, s32))battle_status_window_set_step_gated)(state->slot, 5);
            }
            battle_status_window_clear_or_latch_mask(state->slot, 0x7fb, 0);
            ((void (*)(unsigned char, s32))battle_status_window_set_mask_gated)(state->slot, 4);
            break;
        case 5:
            if (state->value_38 >= 0) {
                ((void (*)(unsigned char, s32))battle_status_window_set_step_gated)(state->slot, 4);
                battle_status_window_set_pending_step(state->slot, -state->value_38);
            } else {
                ((void (*)(unsigned char, s32))battle_status_window_set_step_gated)(state->slot, 5);
            }
            battle_status_window_clear_or_latch_mask(state->slot, 0x7ff, 0);
            ((void (*)(unsigned char, s32))battle_status_window_set_mask_gated)(state->slot, 2);
            break;
        case 3:
            if (state->value_38 >= 0) {
                ((void (*)(unsigned char, s32))battle_status_window_set_step_gated)(state->slot, 4);
                battle_status_window_set_pending_step(state->slot, -state->value_38);
            } else {
                ((void (*)(unsigned char, s32))battle_status_window_set_step_gated)(state->slot, 5);
            }
            for (i = 0; i < 3; i++) {
                switch (state->values_3C[i]) {
                case 3:
                case 4:
                case 62:
                    ((void (*)(unsigned char, s32))battle_status_window_set_mask_gated)(state->slot, 1);
                    break;
                case 63:
                    ((void (*)(unsigned char, s32))battle_status_window_set_mask_gated)(state->slot, 0x100);
                case 9:
                case 10:
                case 69:
                    ((void (*)(unsigned char, s32))battle_status_window_set_mask_gated)(state->slot, 8);
                    break;
                case 11:
                case 70:
                    ((void (*)(unsigned char, s32))battle_status_window_set_mask_gated)(state->slot, 0x10);
                    break;
                case 12:
                case 13:
                case 71:
                    ((void (*)(unsigned char, s32))battle_status_window_set_mask_gated)(state->slot, 0x20);
                    break;
                case 14:
                case 72:
                    ((void (*)(unsigned char, s32))battle_status_window_set_mask_gated)(state->slot, 0x40);
                    break;
                case 15:
                    ((void (*)(unsigned char, s32))battle_status_window_set_mask_gated)(state->slot, 1);
                    ((void (*)(unsigned char, s32))battle_status_window_set_mask_gated)(state->slot, 8);
                    ((void (*)(unsigned char, s32))battle_status_window_set_mask_gated)(state->slot, 0x20);
                    break;
                case 20:
                    ((void (*)(unsigned char, s32))battle_status_window_set_mask_gated)(state->slot, 0x400);
                    break;
                case 21:
                    ((void (*)(unsigned char, s32))battle_status_window_set_mask_gated)(state->slot, 0x200);
                    break;
                case 26:
                case 73:
                    ((void (*)(unsigned char, s32))battle_status_window_set_mask_gated)(state->slot, 0x80);
                    break;
                case 27:
                case 28:
                    ((void (*)(unsigned char, s32))battle_status_window_set_step_gated)(state->slot, 6);
                    battle_status_window_clear_or_latch_mask(state->slot, 2, 1);
                    break;
                case 33:
                    ((void (*)(unsigned char, s32))battle_status_window_set_mask_gated)(state->slot, 0x100);
                    break;
                }
                state->values_3C[i] = -1;
            }
            break;
        }
    }

    if (clear_flag != 0) {
        state->flags_F0 &= ~0x08000000u;
    }
    state->value_38 = -1;
    state->state_42 = -1;
}

/* --- 0x8002E320: apply a finished action's value and start the follow-up --- */

/*
 * battle_actor_apply_action_value: apply a finished action's value and start the follow-up.
 *
 * Game: when the action reverses its value (battle_action_reverses_value, or state 5 with a positive value) or is
 *   0x1F or 0x20, shows the window and sends the value (negated when reversed) as the status
 *   window's pending step; otherwise falls back to action 7 when no action is queued. Starts the
 *   action work unless the action is 2 or flag 0x4000000 is set.
 * In: the context, the action (8-bit).
 * Out: none.
 * Side effects: writes the actor state and status window.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_actor_apply_action_value(SkiesTask *context, int action_wide) { s8 action = (s8)action_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 value = 0;
    s32 reverse = 0;
    BattleActorApplyActionValueState *state = ((BattleActorApplyActionValueHolder *)TASK_SLOT0(context))->state;

    switch (state->state) {
    case 5:
        if (state->value > 0) {
            reverse = 1;
        }
        break;
    default:
        reverse = battle_action_reverses_value((s8)state->action);
        break;
    }

    if (reverse != 0 || battle_action_is_1f_or_20((s8)state->action) != 0) {
        value = state->value;
        if (value < 0) {
            value = 0;
        }

        ((void (*)(u8, s32))battle_status_window_show_or_hide_gated)(state->index, 1);
        ((void (*)(u8, s32))battle_status_window_set_step_gated)(state->index, 4);

        if (state->action == 0x42 && (s8)state->index < 4) {
            reverse = 0;
        }
        if (reverse != 0) {
            value *= -1;
        }

        ((void (*)(int, s32))battle_status_window_set_pending_step)(state->index, value);
        state->value = -1;
    } else if ((s8)action != 9) {
        BattleActorApplyActionValueState *cursor = state;
        s8 i = 0;

        while (i < 3) {
            if (cursor->queued_actions[0] >= 0) {
                value = (s8)(value + 1);
            }
            cursor = (BattleActorApplyActionValueState *)((char *)cursor + 2);
            i++;
        }
        if ((s8)value == 0) {
            action = 7;
        }
    }

    if ((s8)action != 2 && (state->flags & 0x04000000) == 0) {
        battle_actor_start_action_work(context, action);
    }
}

/* --- 0x8002E48C: resolve a battle actor's queued actions (second form --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout (battle_object.h), so
 * its owner word (+0x1DC, tested only against 0) is a guest address, where the
 * decomp's view declared a host pointer that the host put at +0x1E0.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Unless the state has flag 0x100000 of +0xEC: with an owner (+0x1DC) and flag
 * 0x08000000 of +0xF0, picks the result kind from the first decisive queued action
 * (+0x3C; 9 when flag 0x800000 of +0xF4 is set), stores it (+0x42) and, unless flag
 * 0x800000 of +0xF0 is set, applies it (battle_actor_apply_action_value). Without an owner, clears the
 * member's state (battle_status_window_show_or_hide_gated) or turns flag 0x800000 of +0xF0 into 0x08000000.
 */

void battle_actor_resolve_queued_actions_second(SkiesTask *context) {
    BattleActorResolveQueuedActionsSecondState *state = ((BattleActorResolveQueuedActionsSecondMiddle *)TASK_SLOT0(context))->state;
    s8 i;
    s8 selected = 2;

    if ((state->flags_ec & 0x00100000u) != 0) {
        return;
    }

    if (state->action_data != 0) {
        if ((state->flags_f0 & 0x08000000u) != 0) {
            i = 0;
            while (i < 3) {
                switch (state->actions[i] + 1) {
                case 0:
                    break;
                case 30:
                case 31:
                    selected = 6;
                    i = 99;
                    break;
                case 17:
                    selected = 0;
                    i = 99;
                    break;
                case 18:
                    selected = 1;
                    i = 99;
                    break;
                case 28:
                case 29:
                case 48:
                    selected = 8;
                    i = 99;
                    break;
                case 9:
                    selected = 4;
                    i = 99;
                    break;
                case 7:
                    selected = 5;
                    i = 99;
                    break;
                case 4:
                case 5:
                case 6:
                case 8:
                case 10:
                case 11:
                case 12:
                case 13:
                case 14:
                case 15:
                case 16:
                case 21:
                case 22:
                case 27:
                case 34:
                case 45:
                case 49:
                case 50:
                case 63:
                case 64:
                case 69:
                case 70:
                case 71:
                case 72:
                case 73:
                case 74:
                    selected = 3;
                    break;
                default:
                    selected = 2;
                    break;
                }
                i++;
            }

            if ((state->flags_f4 & 0x00800000u) != 0) {
                selected = 9;
            }
            state->selected = selected;
            if ((state->flags_f0 & 0x00800000u) == 0) {
                ((void (*)(SkiesTask *, s8))battle_actor_apply_action_value)(context, selected);
            }
        }
    } else if ((state->flags_f0 & 0x00800000u) == 0) {
        ((void (*)(u8, s32))battle_status_window_show_or_hide_gated)(state->index, 1);
    } else {
        state->flags_f0 &= ~0x00800000u;
        state->flags_f0 |= 0x08000000u;
    }
}

/* --- 0x8002E5D0: run a battle actor's action step --- */

/*
 * Departure from the decomp: the
 * 0x29C battle state keeps retail layout (battle_object.h), so its owner word
 * (+0x1DC, tested only against 0) is a guest address, where the decomp's view
 * declared a host pointer that the host put at +0x1E0.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Runs one action step for the actor and its partner (battle_character_resolve_partner) by the action
 * mode (+0x06): mode 24 collects the target's response flags (battle_actor_collect_flags) and
 * applies the action (battle_pair_task_coordinated); mode 29 collects the partner's flags, applies
 * the action event (battle_actor_apply_action_event) and resolves the queued actions (battle_character_apply_mode_by_id,
 * battle_actor_resolve_queued_actions_second); modes 4, 5, 8..10 apply the event, derive the response flags from
 * the partner's +0x50 flags, then counter, guard or resolve the action
 * (battle_character_switch_event_by_id, battle_character_apply_mode_by_id, battle_status_window_dispatch_gated, battle_member_action_sound_publish); mode 17 clears the member's
 * display state when its flag 0x1000 is set. The actor's owner word (+0x1DC)
 * chooses the enable test (battle_id_in_listed_groups, else flag 0x400 of the main battle task),
 * and the partner's gates the event steps. Returns 1.
 */

static inline int no_positive_slots(BattleState *s, u32 flags) {
    s8 i;
    if (flags & 0x08000000U) {
        for (i = 0; i < 3; i++)
            if (s->values_3C[i] > 0)
                return 0;
        return 1;
    }
    return 0;
}
int battle_actor_run_action_step(SkiesTask *object) {
    int enabled;
    SkiesTask *partner;
    BattleState *peer;
    BattleState *state;
    int done;
    u8 index;
    int hasresource;
    u8 original;
    u32 flags = 0;
    done = 0;
    hasresource = 0;
    state = ((Middle *)TASK_SLOT0(object))->state;
    battle_actor_commit_pending_mode(state);
    partner = battle_character_resolve_partner(object);
    peer = ((Middle *)TASK_SLOT0(partner))->state;
    index = state->secondary_04_unsigned;
    if (((Middle *)TASK_SLOT0(object))->state->owner_1DC)
        enabled = ((int (*)(s16))battle_id_in_listed_groups)(((Middle *)TASK_SLOT0(object))->state->value_32);
    else if (((Middle *)TASK_SLOT0(*(SkiesTask * *)&battle_debug_root))->flags & 0x400)
        enabled = 1;
    else
        enabled = 0;
    if (peer->owner_1DC)
        hasresource = 1;
    flags = peer->flags_F4;
    switch (state->event) {
    case 24:
        if (state->flags_EC & 0x80) {
            BattleState *alternate;
            SkiesTask *target;
            original = state->secondary_04_unsigned;
            state->secondary_04_unsigned = state->byte_5A;
            target = battle_character_resolve_partner(object);
            alternate = ((Middle *)TASK_SLOT0(target))->state;
            alternate->flags_F4 = 0;
            battle_actor_collect_flags(target, &alternate->flags_F4);
            battle_pair_task_coordinated(object);
            state->secondary_04_unsigned = original;
        } else
            battle_pair_task_coordinated(object);
        break;
    case 29:
        if (state->flags_EC & 0x80) {
            original = state->secondary_04_unsigned;
            state->secondary_04_unsigned = state->byte_5A;
            partner = battle_character_resolve_partner(object);
            peer = ((Middle *)TASK_SLOT0(partner))->state;
        }
        flags = 0;
        battle_actor_collect_flags(partner, &flags);
        {
            u8 current = state->secondary_04_unsigned;
            if (battle_character_find_by_id(current)) {
                if (hasresource) {
                    battle_actor_apply_action_event(state, current);
                    if (peer->flags_50 & 0x40000000U)
                        peer->flags_F0 |= 0x04000000U;
                    peer->flags_F4 = flags;
                    if ((s8)state->secondary_04_unsigned == (s8)state->slot_unsigned && peer->value_38 <= 0 &&
                        peer->values_3C[0] < 0 && peer->values_3C[1] < 0 &&
                        peer->values_3C[2] < 0) {
                        done = 1;
                        enabled = 0;
                    }
                }
                if (!done && ((int (*)(s8))battle_action_reverses_value)((s8)peer->value_34))
                    done = battle_character_apply_mode_by_id(state->secondary_04_unsigned, state->slot_unsigned, state->event);
                if (enabled) {
                    if (no_positive_slots(peer, flags))
                        peer->flags_F4 |= 0x00800000U;
                    if (!done) {
                        done = battle_character_apply_mode_by_id(state->secondary_04_unsigned, state->slot_unsigned, state->event);
                        if (done)
                            peer->flags_EC |= 0x20;
                    }
                }
                if (!done && ((int (*)(s8))battle_action_reverses_value)((s8)peer->value_34))
                    done = battle_character_apply_mode_by_id(state->secondary_04_unsigned, state->slot_unsigned, state->event);
                if (!done && (s8)state->secondary_04_unsigned == (s8)state->slot_unsigned)
                    battle_actor_resolve_queued_actions_second(partner);
            }
        }
        if (state->flags_EC & 0x80)
            state->secondary_04_unsigned = original;
        break;
    case 4:
    case 5:
    case 8:
    case 9:
    case 10:
        if (!(state->flags_EC & 0x100000U) && hasresource) {
            BattleState *target;
            battle_actor_apply_action_event(state, index);
            target = ((Middle *)TASK_SLOT0(partner))->state;
            target->flags_F4 &= 0x7BFFFFFFU;
            target->flags_F4 &= ~0x01000000U;
            if (battle_slot_status_bits(target->slot_unsigned, 1))
                target->flags_F4 |= 0x80000000U;
            flags = peer->flags_F4;
            if (peer->flags_50 & 0x80000000U)
                flags |= 0x01000000U;
            else if (peer->flags_50 & 0x40000000U)
                peer->flags_F0 |= 0x04000000U;
            else if (peer->flags_50 & 0x20000000U)
                flags |= 0x04000000U;
            peer->flags_F4 = flags;
        }
        if (state->flags_EC & 0x100000U) {
            battle_reaction_mode_pick(index, state->slot_unsigned);
            state->flags_EC &= ~0x100000U;
            break;
        }
        /* skies: --live-battles' quiet light blows (a busy target takes the damage and the
         * number and carries on) skip the reaction; 0 without them (src/features/live_battle). */
        if (skies_live_battle_quiet_hit(index)) {
            break;
        }
        if (flags & 0x01000000U) {
            if (!battle_character_switch_event_by_id(index, 13, state->slot_unsigned))
                battle_character_apply_mode_by_id(index, state->slot_unsigned, state->event);
            ((void (*)(s32, s16))battle_status_window_dispatch_gated)(index, 0);
            battle_member_action_sound_publish(state, index);
            break;
        }
        {
            int result;
            if (flags & 0x04000000U) {
                switch (state->event) {
                case 5:
                    result = battle_character_switch_event_by_id(index, 10, state->slot_unsigned);
                    break;
                case 4:
                case 8:
                    result = battle_character_switch_event_by_id(index, 9, state->slot_unsigned);
                    break;
                default:
                    result = battle_character_apply_mode_by_id(index, state->slot_unsigned, state->event);
                    break;
                }
                if ((*(SkiesTask * *)&battle_debug_root))
                    ((Middle *)TASK_SLOT0(*(SkiesTask * *)&battle_debug_root))->flags &= ~0x1000U;
            } else
                result = battle_character_apply_mode_by_id(index, state->slot_unsigned, state->event);
            if (enabled) {
                if (flags & 0x08000000U)
                    peer->flags_F4 |= 0x00800000U;
                else if (!result)
                    result = battle_character_apply_mode_by_id(index, state->slot_unsigned, state->event);
            }
            if (!result)
                battle_character_apply_mode_by_id(index, state->slot_unsigned, state->event);
        }
        break;
    case 17:
        if (battle_slot_status_bits(state->slot_unsigned, 0x1000))
            ((void (*)(s32, s16))battle_status_window_dispatch_gated)(state->slot_unsigned, 0);
        break;
    }
    return 1;
}

/* --- 0x8002EB4C: reaction mode pick (counter) --- */

/*
 * Departure from the decomp: the
 * two candidate modes are the halfwords of battle_reaction_modes (0x000D, then 0x000C). The
 * decomp copies the word into a u32 and reads it through an s16 pointer, which on
 * the big-endian console yields the high halfword first. On the little-endian host
 * the copy read the low halfword first, so the actor probed the modes in the other
 * order and a random pick of 0 chose mode 0x0C where retail chose 0x0D (the counter
 * attack on Alfonso's ship). The table is declared as the two halfwords it is, so
 * the loader swaps each one and they are read in retail order.
 * Port rule: preserve retail ABI and data assumptions (Endianness and
 * serialized data; see the development notes); "Retail bugs the port must handle".
 *
 * Saves the actor's mode (+0x06) as its previous mode (+0x0A), probes the two modes
 * (battle_actor_find_record_with_callback); when either is available, picks one at random until battle_actor_find_record_with_callback
 * accepts it, else takes mode 3. Applies it (battle_character_switch_event_by_id), marks the state (flag 8
 * of +0xEC), runs the follow-up (battle_route_event_create_for_state) when +0x164 exceeds -1.0, stores the
 * reaction code 0x34 or 0x35 (+0x20) for a random pick of 0 or 1, and turns the actor
 * (battle_character_face_character). When no random pick happens, retail switches on whatever
 * its caller (battle_actor_run_action_step) left in r31; the port stores no reaction code then.
 */

/* The two reaction modes, as halfwords (retail 00 0D 00 0C). */

/*
 * battle_reaction_mode_pick: picks a battle actor's reaction mode (whether it counters).
 *
 * Game: decides whether an actor that is hit answers with a counter attack (mode 0x0D) or
 *   a plain attack (0x0C), by a random pick among the modes battle_actor_find_record_with_callback allows, else mode
 *   3. The choice also drives the camera: battle_camera_request_mode11 picks up flag 8 at +0xEC
 *   on the way to camera mode 11 (which battle_camera_overview writes).
 * In: index_wide, the actor index; action_wide, the action. Reads the mode pair
 *   battle_reaction_modes {0x000D, 0x000C} and the battle RNG (game_rand).
 * Out: none. Retail leaves battle_character_face_character's r3, which its one caller
 *   (battle_actor_run_action_step) ignores; it returned that register until
 *   tools/port/voidresult.py flagged it (2026-11-16).
 * Side effects: stores the previous mode (+0x0A), applies the mode (battle_character_switch_event_by_id), sets
 *   flag 8 at +0xEC, runs battle_route_event_create_for_state when +0x164 > -1.0, writes the reaction code 0x34
 *   or 0x35 at +0x20.
 * Confirmed: Dolphin vs port RNG logs of the random battle on Alfonso's ship: the port
 *   read the pair in host order and chose 0x0C where retail countered; after the fix all
 *   1,138 RNG calls match (the development notes,
 *   the development notes).
 */
void battle_reaction_mode_pick(int index_wide, int action_wide)
{
    u8 index = (u8)index_wide;
    u8 action = (u8)action_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 random_index = -1;       /* retail: the caller's r31 when no random pick happens */
    SkiesTask *owner;
    BattleState *state;
    s16 selected = -1;
    s16 result;
    s16 i;

    owner = battle_character_find_by_id_or_first(index);
    state = ((BattleObject *)TASK_SLOT0(owner))->state;

    state->saved_event = state->event;
    for (i = 0; i < 2; i++) {
        result = battle_actor_find_record_with_callback(((BattleObject *)TASK_SLOT0(owner)), battle_reaction_modes[i], -1, 1);
        if (result >= 0) {
            break;
        }
    }
    if (result < 0) {
        selected = 3;
    }

    while (selected < 0) {
        random_index = (s16)(game_rand() % 2);
        result = battle_actor_find_record_with_callback(((BattleObject *)TASK_SLOT0(owner)), battle_reaction_modes[random_index], -1, 1);
        if (result >= 0) {
            selected = battle_reaction_modes[random_index];
        }
    }

    ((s16 (*)(int, int, int))battle_character_switch_event_by_id)(index, selected, action);
    state->flags_EC |= 8;
    if (state->fade > -1.0f) {
        battle_route_event_create_for_state(owner, action);
    }

    switch (random_index) {
    case 0:
        state->value_20 = 0x34;
        break;
    case 1:
        state->value_20 = 0x35;
        break;
    default:
        break;
    }
    battle_character_face_character(index, action);
}

/* --- 0x8002ECA4: apply a battle actor's action event --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout (battle_object.h), so its owner word
 * (+0x1DC, tested only against 0) is a guest address, where the decomp's view
 * declared a host pointer that the host put at +0x1E0.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * For the piece at `index` with an owner (+0x1DC): notifies it (battle_slot_apply_pending_effect), sets
 * flag 0x08000000 of +0xF0, records the damage value (battle_slot_payload_pointer), the piece's
 * three action slots and the input's event, sets flag 0x100 of +0xF0 for mode 0x18,
 * and, when the actor is not the input's, derives the +0x50 response flags from the
 * grid slot's mode and flags (counter, guard, mark).
 */
/*
 * battle_actor_apply_action_event: a character's hit event reaches its target.
 *
 * Game: the attacking character's action step (battle_actor_run_action_step, modes 4,
 *   5, 8, 9, 10 and 29) calls this for the character it is hitting. It lands the result
 *   the rules left in the target's piece (battle_slot_apply_pending_effect: HP,
 *   statuses, a knock-out), then hands the target's character what it needs to show
 *   it: the amount (+0x38, from the piece's +0x3C), the three status results and the
 *   event, and a response flag from the target's motion record (kind 0, a miss:
 *   0x80000000; kind 5, knocked out: 0x40000000 when the amount is at least its HP
 *   before the hit, or a status of kind 5, 6 or 0x44 came with it; a counter or link
 *   byte: 0x20000000). On the host, a party member --easy-battles holds up takes the
 *   hit standing: no 0x40000000 (skies_easy_battles_holds).
 * In: the attacker's character state (its id and event), the target slot.
 * Out: none.
 * Side effects: the target's member record through the pending effect; the target's
 *   character state.
 * Confirmed: read from code (2026-11-16) for the live battles design; not traced in a run.
 *   The two skies_live_battle_event_ calls are --live-battles' light hits (a blow rolled
 *   when its swing lands; a late event after the mode landed the blow itself is
 *   swallowed) and change nothing without it.
 */

void battle_actor_apply_action_event(BattleState *input, s32 index) {
    SkiesTask *actor;
    BattleState *state;
    s32 profile_value;
    s32 busy;
    s8 mode;
    s8 i;
    int live;

    actor = battle_character_find_by_id_or_first(index);
    state = ((BattleActorApplyActionEventMiddle *)TASK_SLOT0(actor))->state_4C;

    if (((SkiesTask * *)&battle_piece_tasks)[(s8)index] == 0) {
        return;
    }
    if (state->owner_1DC == 0) {
        return;
    }

    /* skies: --live-battles' light hits roll their blow here, with the attacker made the
     * acting slot until the landing is over (src/features/live_battle); 0 without them. */
    live = skies_live_battle_event_begin(input->slot, (s8)index);
    if (live < 0) {
        /* A light swing's late hit event, after the mode landed its blow: nothing lands twice. */
        return;
    }
    profile_value = battle_members[(s8)state->slot]->hp;
    battle_slot_apply_pending_effect((s8)index, 1);
    state->flags_F0 |= 0x08000000u;
    state->value_38 = battle_slot_payload_pointer((s8)index);
    state->values_3C[0] = ((BattleActorApplyActionEventMiddle *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[(s8)index]))->slot_44;
    state->values_3C[1] = ((BattleActorApplyActionEventMiddle *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[(s8)index]))->slot_46;
    state->values_3C[2] = ((BattleActorApplyActionEventMiddle *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[(s8)index]))->slot_48;
    state->value_34 = input->value_32;

    switch (input->event) {
    case 0x18:
        state->flags_F0 |= 0x00000100;
        break;
    default:
        state->flags_F0 &= ~0x00000100u;
        break;
    }

    state->flags_50 &= 0x0FFFFFFFu;
    if ((s8)index == input->slot) {
        if (live) {
            skies_live_battle_event_end();
        }
        return;
    }

    mode = battle_slots[(s8)index].kind_08;
    switch (mode) {
    case 0:
        state->flags_50 |= 0x80000000u;
        break;
    case 5:
        busy = 0;
        if (profile_value > state->value_38) {
            for (i = 0; i < 3; i++) {
                if (state->values_3C[i] == 5 || state->values_3C[i] == 6 || state->values_3C[i] == 0x44) {
                    busy = 1;
                    break;
                }
            }
        } else {
            if (profile_value == 0) {
                busy = 0;
            } else {
                busy = 1;
            }
        }
        /* skies: --easy-battles kept the member up (battle_member_retire_defeated), so it
         * takes the hit standing (src/features/cheats/easy_battles.c). */
        if (busy != 0 && !skies_easy_battles_holds((s8)index)) {
            state->flags_50 |= 0x40000000u;
        }
        break;
    }

    if (battle_slots[(s8)index].flag_0A != 0) {
        state->flags_50 |= 0x20000000u;
    }
    if (live) {
        skies_live_battle_event_end();
    }
}

/* --- 0x8002EEB0: read a battle actor's action flags --- */

/*
 * Departure from the decomp: the
 * 0x29C battle state keeps retail layout (battle_object.h), so its owner word
 * (+0x1DC, tested only against 0) is a guest address, where the decomp's view
 * declared a host pointer that the host put at +0x1E0.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Returns battle_id_in_listed_groups of the state's +0x32 action when the actor has an owner
 * (+0x1DC), else flag 0x400 of the main battle task's +0x3C word.
 */

int battle_actor_read_action_flags(SkiesTask *root) {
    BattleActorReadActionFlagsInner *inner = ((BattleActorReadActionFlagsMiddle *)TASK_SLOT0(root))->inner4C;

    if (inner->field1DC != 0) {
        return ((int (*)(s16))battle_id_in_listed_groups)(inner->value32);
    }
    return (((BattleActorReadActionFlagsMiddle *)TASK_SLOT0(*(SkiesTask * *)&battle_debug_root))->flags3C >> 10) & 1;
}

/* --- 0x8002EEFC: collect the members that respond to an object --- */

/*
 * battle_object_collect_responders: collect the members that respond to an object.
 *
 * Game: by the object's subtype matches members on the same or the opposite side, makes each the
 *   object's target in turn, gathers its response flags and combines them; re-targets to the last
 *   member carrying bit 0x20000000.
 * In: the object, the output flags.
 * Out: 1 when that bit remains set, else as the decompiled source.
 * Side effects: writes the object's target.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
s32 battle_object_collect_responders(SkiesTask *object, u32 *flags_out)
{
    s16 type;
    s16 value;
    u32 flags;
    BattleObjectCollectRespondersPair pairs[14];
    BattleObjectCollectRespondersPair *base;
    BattleObjectCollectRespondersInner *inner;
    s16 i;
    s16 count;
    u32 combined;
    s8 mode;
    s32 matched;
    BattleObjectCollectRespondersInner *other;
    s32 result;

    count = 0;
    combined = 0;
    inner = ((BattleObjectCollectRespondersState *)TASK_SLOT0(object))->inner_4C;
    battle_actor_effective_mode(object, &type, &value);
    switch (value) {
    case 0:
    case 1:
    case 6:
    case 7:
    case 8:
    case 9:
    case 13:
    case 14:
    case 15:
    case 16:
        mode = 0;
        break;
    default:
        mode = 1;
        break;
    }
    base = pairs;
    for (i = 0; i < 12; i++) {
        flags = 0;
        if (((SkiesTask * *)&battle_character_tasks)[i] != 0) {
            other = ((BattleObjectCollectRespondersState *)TASK_SLOT0(((SkiesTask * *)&battle_character_tasks)[i]))->inner_4C;
            switch (mode) {
            case 0:
                if (((s32 (*)(int, SkiesTask *))battle_characters_on_opposite_sides)(other->kind_00, object) == 0) {
                    matched = 1;
                } else {
                    matched = 0;
                }
                break;
            case 1:
                if (((s32 (*)(int, SkiesTask *))battle_characters_on_opposite_sides)(other->kind_00, object) != 0) {
                    matched = 1;
                } else {
                    matched = 0;
                }
                break;
            }
            if (matched) {
                inner->target_04 = other->kind_00;
                battle_actor_collect_flags(battle_character_resolve_partner(object), &flags);
                base[count].flags_00 = flags;
                combined |= flags;
                base[count].kind_04 = (s8)other->kind_00;
                count++;
            }
        }
    }
    *flags_out = combined;
    if (battle_actor_state_not_10_17_1d(object) == 0) {
        *flags_out &= ~0x20000000;
    }
    result = 0;
    if (*flags_out & 0x20000000) {
        result = 1;
        for (i = 0; i < count; base++, i++) {
            if (base->flags_00 & 0x20000000) {
                inner->target_04 = (u8)base->kind_04;
            }
        }
    }
    return result;
}

/* --- 0x8002F0E0: collect the flags of every battle actor --- */

/*
 * battle_actors_collect_flags_all: collect the flags of every battle actor.
 *
 * Game: calls battle_actor_collect_flags for each of the 12 objects in battle_character_tasks, discarding
 *   the value.
 * In: none.
 * Out: none.
 * Side effects: as the callee.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_actors_collect_flags_all(void) {
    s16 i;

    for (i = 0; i < 12; i++) {
        s32 value = 0;
        void *object = battle_character_tasks[i];

        if (object != 0) {
            battle_actor_collect_flags(object, &value);
        }
    }
}

/* --- 0x8002F154: computes response flags for the object table entry that battle_character_resolve_partner resolves from `object` (callers --- */

/* Computes response flags for the object table entry that battle_character_resolve_partner
   resolves from `object` (callers: battle_actor_route_result_flags, battle_actor_route_dispatch). */
void battle_object_response_flags(void* object, void* value) {
    battle_actor_collect_flags(battle_character_resolve_partner(object), value);
}

/* --- 0x8002F188: collect a battle actor's flags --- */

/*
 * Departure from the decomp: the
 * 0x29C battle state keeps retail layout (battle_object.h), so its owner word
 * (+0x1DC, tested only against 0) is a guest address, where the decomp's view
 * declared a host pointer that the host put at +0x1E0.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * See the comment above the function.
 */

/* ORs response bits (0x80000000..0x01000000) into *result for the actor under
   root->+0x24->+0x4C and caches the word in the actor's +0xF4. The source is
   per-actor flags (battle_slot_status_bits) when resource_1DC is set, else global flags. */
void battle_actor_collect_flags(SkiesTask *root, s32 *result)
{
    BattleState *inner = ((BattleActorCollectFlagsMiddle *)TASK_SLOT0(root))->inner_4C;
    int value = inner->slot;

    /* battle_slot_status_bits: battle_members[value]->+0x1C & mask (0 if index >= 12). */
    if (inner->owner_1DC != 0) {
        if (((int (*)(s8, int))battle_slot_status_bits)(value, 1) != 0) {
            *result |= 0x80000000;
        }
        if (((int (*)(s8, int))battle_slot_status_bits)(value, 4) != 0) {
            *result |= 0x40000000;
        }
        if (((int (*)(s8, int))battle_slot_status_bits)(value, 8) != 0) {
            *result |= 0x20000000;
        }
        if (((int (*)(s8, int))battle_slot_status_bits)(value, 0x40) != 0) {
            *result |= 0x08000000;
        }
    } else {
        if ((((BattleActorCollectFlagsMiddle *)TASK_SLOT0(*(struct BattleActorCollectFlagsGlobal { unsigned char pad_00[0x24]; BattleActorCollectFlagsMiddle *middle_24; } * *)&battle_debug_root))->flags_3C & 0x20000) != 0) {
            *result |= 0x80000000;
        }
        if ((((BattleActorCollectFlagsMiddle *)TASK_SLOT0(*(struct BattleActorCollectFlagsGlobal { unsigned char pad_00[0x24]; BattleActorCollectFlagsMiddle *middle_24; } * *)&battle_debug_root))->flags_3C & 0x10000) != 0) {
            *result |= 0x40000000;
        }
        if ((((BattleActorCollectFlagsMiddle *)TASK_SLOT0(*(struct BattleActorCollectFlagsGlobal { unsigned char pad_00[0x24]; BattleActorCollectFlagsMiddle *middle_24; } * *)&battle_debug_root))->flags_3C & 0x8000) != 0) {
            if ((((BattleActorCollectFlagsMiddle *)TASK_SLOT0(*(struct BattleActorCollectFlagsGlobal { unsigned char pad_00[0x24]; BattleActorCollectFlagsMiddle *middle_24; } * *)&battle_debug_root))->flags_3C & 0x100) != 0) {
                /* With 0x100 set, only odd actor indices receive 0x20000000. */
                if (inner->slot % 2 != 0) {
                    *result |= 0x20000000;
                }
            } else {
                *result |= 0x20000000;
            }
        }
        if ((((BattleActorCollectFlagsMiddle *)TASK_SLOT0(*(struct BattleActorCollectFlagsGlobal { unsigned char pad_00[0x24]; BattleActorCollectFlagsMiddle *middle_24; } * *)&battle_debug_root))->flags_3C & 0x2000) != 0) {
            *result |= 0x08000000;
        }
        if ((((BattleActorCollectFlagsMiddle *)TASK_SLOT0(*(struct BattleActorCollectFlagsGlobal { unsigned char pad_00[0x24]; BattleActorCollectFlagsMiddle *middle_24; } * *)&battle_debug_root))->flags_3C & 0x1000) != 0) {
            *result |= 0x04000000;
        }
        if ((((BattleActorCollectFlagsMiddle *)TASK_SLOT0(*(struct BattleActorCollectFlagsGlobal { unsigned char pad_00[0x24]; BattleActorCollectFlagsMiddle *middle_24; } * *)&battle_debug_root))->flags_3C & 0x800) != 0) {
            *result |= 0x01000000;
        }
    }

    inner->flags_F4 = *result;
}

/* --- 0x8002F35C: advance the battle's music step queue --- */

/*
 * battle_music_step_queue_advance: advance the battle's music step queue.
 *
 * Game: clears the current entry of pad_inputs (setting battle_mode_state to 8 when it was flagged
 *   0x1000) and, in mode 1, counts down and moves to the queue's next track.
 * In: none.
 * Out: none.
 * Side effects: writes the queue battle_music_step_queue.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void battle_music_step_queue_advance(void)
{
    BattleMusicStepQueueAdvanceTrack *track;
    BattleMusicStepQueueAdvanceStep *step;
    s16 countdown;
    u16 id;

    if (pad_inputs[active_pad_index].flags_00 & 0x1000) {
        battle_mode_state = 8;
    }
    pad_inputs[active_pad_index].flags_00 = 0;
    pad_inputs[active_pad_index].first_08 = 0;
    pad_inputs[active_pad_index].second_0C = 0;
    if (current_battle_phase != 1) {
        return;
    }
    countdown = battle_music_step_queue.countdown_04;
    battle_music_step_queue.countdown_04 = countdown - 1;
    if (countdown > 0) {
        return;
    }
    track = &battle_music_step_queue.tracks_0C[battle_turn_slot];
    step = &track->steps_04[track->position_00++];
    id = step->id_00;
    if (id == 0xFFFF) {
        track->position_00 = 0;
        step = &track->steps_04[track->position_00++];
        id = step->id_00;
    }
    battle_music_step_queue.countdown_04 = step->delay_02;
    pad_inputs[active_pad_index].flags_00 = id;
    pad_inputs[active_pad_index].first_08 = id;
    pad_inputs[active_pad_index].second_0C = id;
}

/* --- 0x8002F448: advances the two-pass render counter (battle_two_pass_state[1]) while the mode is enabled --- */

/* Advances the two-pass render counter (battle_two_pass_state[1]) while the mode is
   enabled (battle_two_pass_state[0]); called after battle_draw_fullscreen_fade's fade quad. */
void battle_two_pass_advance_counter(void) {
    s32 *state = battle_two_pass_state;

    if (state[0] != 0) {
        state[1]++;
    }
}

/* --- 0x8002F46C: fill the render sizes for the current pass --- */

/* Selects pass counter % 2, writes that pass's size words into render-context
   words 7 and 8, reports whether it is the first pass, and returns the pass's
   draw flag (all set up by battle_two_pass_reset). */
/*
 * battle_two_pass_fill_sizes: fill the render sizes for the current pass.
 *
 * Game: picks the pass from the two-pass counter (battle_two_pass_state[1] modulo 2), stores its two size
 *   words and whether it is the first.
 * In: output words, output flag.
 * Out: the pass's state word.
 * Side effects: writes the outputs.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
s32 battle_two_pass_fill_sizes(s32 *out, s32 *isFirst) {
    s32 *state = battle_two_pass_state;
    s32 value = state[1];
    s32 sign = (s32)((u32)value >> 31);
    /* Signed counter % 2. */
    s32 index = ((value & 1) ^ sign) - sign;

    out[7] = state[4 + index * 2];
    out[8] = state[5 + index * 2];
    *isFirst = index == 0;
    return state[2 + index];
}

/* --- 0x8002F4BC: two-pass model draw --- */

/* Two-pass model draw: sets the material_set_blend_override selector from state words 8/9
   (0x2500 by default) and dispatches motion_draw_tree_set3 (from battle_ext_chara_deferred_draw). */
void battle_two_pass_model_draw(void *object_tree, void *motion, float value) {
    s32 *state = battle_two_pass_state;

    material_set_blend_override((state[8] << 11) | (state[9] << 8));
    motion_draw_tree_set3(object_tree, motion, value);
}

/* --- 0x8002F52C: two-pass render enable flag --- */

/*
 * Departure from the decomp: the state
 * block battle_two_pass_state is s32[10] (battle_two_pass_advance_counter, battle_two_pass_fill_sizes, battle_two_pass_model_draw, battle_two_pass_enable,
 * battle_two_pass_reset and the overrides of battle_deferred_queue_run and battle_intro_task; laid out as words in
 * config/data_layouts.json), so the flag is read as an s32, where the decomp's
 * `void *[]` view read 8 host bytes that took in the pass counter at element 1. It
 * returns s32, as its callers (battle_draw_fullscreen_fade, battle_ext_chara_deferred_draw) declare it.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Returns battle_two_pass_state[0], set by battle_two_pass_enable and cleared by battle_two_pass_reset.
 */

s32 battle_two_pass_enabled(void) {
    return battle_two_pass_state[0];
}

/* --- 0x8002F53C: enables the two-pass render mode (from battle_command_ext_chara_task, resource kind 157) --- */

/* Enables the two-pass render mode (from battle_command_ext_chara_task, resource kind 157). */
void battle_two_pass_enable(void) {
    battle_two_pass_state[0] = 1;
}

/* --- 0x8002F54C: resets the two-pass render state block battle_two_pass_state --- */

/* Resets the two-pass render state block battle_two_pass_state: disabled, counter 0,
   draw flags 1/1, per-pass size pairs (8, 6), selector fields 4/5. */
void battle_two_pass_reset(void) {
    s32 *state = battle_two_pass_state;

    /* Enable flag and pass counter. */
    state[0] = 0;
    state[1] = 0;
    /* Per-pass values returned by battle_two_pass_fill_sizes. */
    state[2] = 1;
    state[3] = 1;
    /* Per-pass render-context words 7/8. */
    state[4] = 8;
    state[5] = 6;
    state[6] = 8;
    state[7] = 6;
    /* Selector fields: material_set_blend_override((4 << 11) | (5 << 8)). */
    state[8] = 4;
    state[9] = 5;
}

/* --- 0x8002F598: test that a row's ten state flags are all set --- */

static inline s32 battle_state_flags_all_set_for_row_scan(BattleStateFlagsAllSetForRowMasks masks, int index_wide) { s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 *mask = masks.masks[index];
    s8 count = 0;

    for (; count < 10; count++) {
        if ((battle_state.input_history[count] & *mask) == 0) {
            break;
        }
        mask++;
    }
    return count >= 10;
}

/*
 * battle_state_flags_all_set_for_row: test that a row's ten state flags are all set.
 *
 * Game: checks the ten words at battle_state +0x194 against the row's masks in battle_row_flag_masks.
 * In: the row (8-bit).
 * Out: 1 when all ten intersect.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
s32 battle_state_flags_all_set_for_row(int index_wide) { s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    return battle_state_flags_all_set_for_row_scan(battle_row_flag_masks, index);
}

/* --- 0x8002F630: clear the ten state flags --- */

/*
 * battle_state_flags_clear: clear the ten state flags.
 *
 * Game: zeroes the ten words at battle_state +0x194.
 * In: none.
 * Out: none.
 * Side effects: writes them.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_state_flags_clear(void) {
    s8 index;

    for (index = 0; index < 10; index += 5) {
        battle_state.input_history[index + 0] = 0;
        battle_state.input_history[index + 1] = 0;
        battle_state.input_history[index + 2] = 0;
        battle_state.input_history[index + 3] = 0;
        battle_state.input_history[index + 4] = 0;
    }
}

/* --- 0x8002F670: empty setup hook called by battle_shared_state_init_for_index --- */

/* Empty setup hook called by battle_shared_state_init_for_index. */
/*
 * battle_setup_hook_empty: empty setup hook called by battle_shared_state_init_for_index.
 *
 * Game: does nothing in the retail build.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_setup_hook_empty(void) {
}

/* --- 0x8002F674: returns 1 unless the global mode is 7 --- */

/* Returns 1 unless the global mode is 7; in mode 7 it requires the
   battle_state+0x68 word clear and battle_registry_resources_loaded() ready (from battle_party_character_acting_task). */
s32 battle_mode_is_not_7(void) {
    switch (current_battle_phase) {
    case 7:
        /* battle_state + 0x68. */
        if (((u32 *)&battle_state)[0x1A] == 0 && battle_registry_resources_loaded() != 0) {
            return 1;
        }
        return 0;
    default:
        return 1;
    }
}

/* --- 0x8002F6D4: end of the battle frame: release the slots' held resources and record the input history --- */

/*
 * Departure from the decomp: the battle globals battle_state keep
 * their retail layout (src/game/include/battle_globals.h). The ten history words at +0x194 are
 * the input records' word +0x08, which battle_state_flags_all_set_for_row and battle_state_flags_clear read back as u32
 * flags; the decomp declares both as `void *`, which on the host moved the timer and
 * cursor and gave the 0x24-byte input records pad_inputs a 0x28-byte stride. Both are
 * u32 here. The battle state behind each slot's task (slot 0, task.h; the state at host
 * +0x50 of the battle object, decision 0010) keeps retail layout, so its held resource
 * at +0x228 is a guest address (guest.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Runs battle_frame_end_hook_empty; in battle state 3 releases every slot's held resource
 * (battle_resource_node_destroy(resource, 1)) and clears it; runs battle_actors_mark_by_model_kind. A non-zero input word is
 * appended to the ten-entry history (wrapping) and resets the timer; otherwise after 60
 * idle frames the timer and cursor reset.
 */

/* Releases every character slot's held resource and stores the replacement;
 * inlined here as in retail (the replacement argument is the retail zero
 * register copied from the loop index). */
static inline void release_resources(void *replacement)
{
    s16 i;
    SkiesTask *entry;
    BattleState *inner;

    for (i = 0; i < 12; i++) {
        entry = ((SkiesTask * *)&battle_character_tasks)[i];
        if (entry != 0) {
            inner = ((BattleObject *)TASK_SLOT0(entry))->state;
            if (inner->resource_228 != 0) {
                battle_resource_node_destroy(HOST(inner->resource_228), 1);
                inner->resource_228 = GUEST(replacement);
            }
        }
    }
}

void battle_frame_end(void)
{
    u32 resource;

    battle_frame_end_hook_empty();
    switch (current_battle_phase) {
    case 3:
        release_resources(0);
        break;
    }
    battle_actors_mark_by_model_kind();
    resource = ((BattleFrameEndRecord *)&pad_inputs)[active_pad_index].resource_08;
    if (resource != 0) {
        battle_state.input_history[battle_state.input_cursor] = resource;
        battle_state.input_cursor++;
        if (battle_state.input_cursor >= 10) {
            battle_state.input_cursor = 0;
        }
        battle_state.input_timer = 0;
    } else {
        battle_state.input_timer++;
        if (battle_state.input_timer > 60) {
            battle_state.input_timer = 0;
            battle_state.input_cursor = 0;
        }
    }
}

/* --- 0x8002F80C: queue the model files of a range of battle characters --- */

static const u32 pool_head[30] = { 0x00000002, 0x00000002, 0x00000001, 0x00000001, 0x00000008, 0x00000004, 0x00000008, 0x00000004, 0x00000002, 0x00000001, 0x00000008, 0x00000001, 0x00000008, 0x00000002, 0x00000004, 0x00000004, 0x00000008, 0x00000004, 0x00000001, 0x00000002, 0x00000008, 0x00000008, 0x00000004, 0x00000004, 0x00000002, 0x00000001, 0x00000002, 0x00000001, 0x00000004, 0x00000008 };

/* Matching-only emission-order aid: the translation-unit pool `battle_row_flag_masks`
 * opens with battle_state_flags_all_set_for_row's 0x78-byte mask table; the function selector drops
 * this copy and the unit owns no literal bytes. */

/* Same steps as battle_character_model_name_format, inlined here as in retail. */
static inline int format_name(char *out, int value_wide, int mode_wide)
{ s16 value = (s16)value_wide; s16 mode = (s16)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    if (mode < 4) {
        fn_8025CB24(out, "MA%03d.MLD", value);
    } else {
        if (value < 0) {
            debug_print_compiled_out("incorrect load chara No[%d]", value);
        }
        if (value < 0x80) {
            fn_8025CB24(out, "MB%03d.MLD", value);
        } else {
            s16 mapped = battle_action_id_range_group(value);
            fn_8025CB24(out, "MG%03d.MLD", mapped - 0x80);
        }
    }
    return 1;
}

static inline s32 needs_load(s32 *list, s32 resolved)
{
    s16 j;
    s32 *p;

    for (j = 0, p = list + 1; j < 0x80; p++, j++) {
        if (resolved == *p) {
            return 0;
        }
        if (*p == 0) {
            return 1;
        }
    }
    return 1;
}

/*
 * battle_queue_character_models: queue the model files of a range of battle characters.
 *
 * Game: formats each live character's model name (MA, MB or MG and a number, .MLD) and adds it to
 *   the owner's load list unless already there.
 * In: kind (0 party, 1 enemies, else all), the owner.
 * Out: how many it queued.
 * Side effects: writes the owner's list.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
s32 battle_queue_character_models(int kind_wide, SkiesTask *owner)
{ s8 kind = (s8)kind_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 count;
    s32 resolved;
    char temp[0x20];
    char path[0x20];
    char name[0x24];
    SkiesTask *entry;
    s8 start;
    s8 end;
    s16 i;
    BattleQueueCharacterModelsState *state;

    count = 0;
    battle_resource_entries_clear();
    switch (kind) {
    case 0:
        start = 0;
        end = 4;
        break;
    case 1:
        start = 4;
        end = 12;
        break;
    case 2:
    default:
        start = 0;
        end = 12;
        break;
    }
    for (i = start; i < end; i++) {
        entry = ((SkiesTask * *)&battle_piece_tasks)[i];
        if (entry != 0) {
            state = ((BattleQueueCharacterModelsState *)TASK_SLOT0(entry));
            format_name(name, state->value_02, state->mode_00);
            fn_8025F120(temp, name);
            fn_8025F120(path, name);
            battle_string_strip_extension(temp);
            battle_parse_save_command_name(name, &resolved);
            if (needs_load(((s32 *)TASK_SLOT0(owner)), resolved)) {
                fn_8025CB24(name, battle_queue_character_models_format, temp);
                battle_registry_register_name(battle_resource_registry, name, resolved);
                count++;
            }
        }
    }
    battle_start_resource_table_loader();
    return count;
}

/* --- 0x8002FA00: register the model files of a range of battle characters --- */

static const char default_model[] = "E1800000.MLD";

static const char model_g[] = "MG%03d.MLD";

static const char model_b[] = "MB%03d.MLD";

static const char bad_model[] = "incorrect load chara No[%d]";

static const char model_a[] = "MA%03d.MLD";

/* Matching-only emission-order aid (as in battle_queue_character_models): the translation-unit
 * pool `battle_row_flag_masks` opens with battle_state_flags_all_set_for_row's 0x78-byte mask table, so this
 * copy places the format strings below at their retail pool offsets. The
 * function selector drops the unit's .rodata; it owns no literal bytes. */
/* Named in retail pool order; inline literals would emit the default model
 * name first and shift the other formats. */

static inline int battle_register_character_models_format_name(char *out, int value_wide, int mode_wide)
{ s16 value = (s16)value_wide; s16 mode = (s16)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    if (mode < 4) {
        fn_8025CB24(out, model_a, value);
    } else {
        if (value < 0) {
            debug_print_compiled_out(bad_model, value);
        }
        if (value < 0x80) {
            fn_8025CB24(out, model_b, value);
        } else {
            s16 mapped = battle_action_id_range_group(value);

            fn_8025CB24(out, model_g, mapped - 0x80);
        }
    }
    return 1;
}

static inline s32 battle_register_character_models_needs_load(s32 *list, s32 resource)
{
    s16 i;
    s32 *p;

    for (i = 0, p = list; i < 0x80; p++, i++) {
        if (resource == *p) {
            return 0;
        }
        if (*p == 0) {
            return 1;
        }
    }
    return 1;
}

static inline s32 register_default_model(void)
{
    void *entries;
    s32 resolved;

    entries = battle_resource_registry;
    battle_parse_save_command_name(default_model, &resolved);
    return battle_resource_register_id(entries, resolved, -1) != 0;
}

/*
 * battle_register_character_models: register the model files of a range of battle characters.
 *
 * Game: registers each character's model with the resource loader and stores the handles in the
 *   owner's list, optionally the default model first.
 * In: group, whether to register the default, the owner.
 * Out: how many it queued.
 * Side effects: writes the owner's list and the resource table.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_register_character_models(int group_wide, int register_default, SkiesTask *object)
{ s8 group = (s8)group_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 resource;
    char name[0x20];
    char base_name[0x20];
    char trimmed_name[0x20];
    s8 first;
    s8 last;
    s16 count;
    s32 processed;
    s16 index;
    s16 resources_added;
    BattleRegisterCharacterModelsState *state;

    processed = 0;
    resources_added = 0;
    battle_resource_entries_clear();

    if (register_default != 0 && register_default_model()) {
        resources_added = 1;
    }

    switch (group) {
    case 0:
    case 3:
    case 5:
        first = 0;
        last = 4;
        break;
    case 1:
    case 4:
        first = 4;
        last = 12;
        break;
    default:
        first = 0;
        last = 12;
        break;
    }

    for (index = first; index < last; index++) {
        SkiesTask *current = ((SkiesTask * *)&battle_piece_tasks)[index];

        if (current == 0) {
            continue;
        }

        state = ((BattleRegisterCharacterModelsState *)TASK_SLOT0(current));
        battle_register_character_models_format_name(name, state->value_02, state->value_00);

        fn_8025F120(base_name, name);
        fn_8025F120(trimmed_name, name);
        battle_string_strip_extension(base_name);
        battle_parse_save_command_name(name, &resource);

        if (battle_register_character_models_needs_load(((BattleRegisterCharacterModelsState *)TASK_SLOT0(object))->resources, resource)) {
            if (group < 5) {
                battle_resource_register_id(battle_resource_registry, resource, resource);
                ((BattleRegisterCharacterModelsState *)TASK_SLOT0(object))->resources[resources_added] = resource;
                fn_8025CB24(name, battle_register_character_models_format, base_name);
                battle_registry_register_name(battle_resource_registry, name, resource);
                ((BattleRegisterCharacterModelsState *)TASK_SLOT0(object))->resources[(s16)(resources_added + 1)] = resource;
                resources_added += 2;

                if (group < 3) {
                    fn_8025CB24(name, battle_queue_character_models_format, base_name);
                    battle_registry_register_name(battle_resource_registry, name, resource);
                    ((BattleRegisterCharacterModelsState *)TASK_SLOT0(object))->resources[resources_added] = resource;
                    resources_added++;
                }
            }

            count = battle_e99_resources_register(battle_resource_registry, trimmed_name, state->value_02,
                                state->value_00, resource);
            for (; count != 0; count--) {
                ((BattleRegisterCharacterModelsState *)TASK_SLOT0(object))->resources[resources_added] = resource;
                resources_added++;
            }
            processed++;
        }

        if (state->value_02 == 2 && state->value_00 < 4) {
            resources_added = battle_cupil_models_register(object, resources_added);
        }
    }

    battle_start_character_file_loader();
    return processed;
}

/* --- 0x8002FD58: queue the models of the party pieces --- */

/*
 * Departure from the decomp: the
 * piece task keeps its grid piece at slot 0, host +0x28 (task.h), where the decomp
 * reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header); Decision 0010.
 *
 * For each of the four party pieces in state 2 with value < 4, formats the model name
 * of battle_cupil_model_index(index) (15..25) and registers it (battle_registry_register_name).
 */

void battle_queue_party_piece_models(void) {
    char name[0x20];
    s16 index;

    for (index = 0; index < 4; index++) {
        if (((void * *)&battle_piece_tasks)[index] != 0) {
            ObjectState *state =
                *(ObjectState **)((unsigned char *)((void * *)&battle_piece_tasks)[index] + 0x28);

            if (state->value_02 == 2 && state->value_00 < 4) {
                s16 model_index = battle_cupil_model_index(index);

                if (model_index >= 15 && model_index < 26) {
                    fn_8025CB24(name, battle_party_piece_model_format, model_index);
                    ((void (*)(void *, const char *, void *))battle_registry_register_name)(battle_resource_registry, name, 0);
                }
            }
        }
    }
}

/* --- 0x8002FE10: register the enemies' model link files --- */

/*
 * battle_register_enemy_model_links: register the enemies' model link files.
 *
 * Game: for each live slot 4 to 11 formats F05000xx.MLK from the enemy's mapped kind and registers
 *   it in battle_resource_registry.
 * In: none.
 * Out: none.
 * Side effects: writes the resource table.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_register_enemy_model_links(void) {
    char name[0x20];
    s16 index;

    for (index = 4; index < 12; index++) {
        if (((SkiesTask * *)&battle_piece_tasks)[index] != 0) {
            fn_8025CB24(name, battle_enemy_model_link_format,
                        battle_action_id_range_group(
                            ((BattleRegisterEnemyModelLinksObjectState *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->value_02));
            ((void (*)(void *, const char *, void *))battle_registry_register_name)(battle_resource_registry, name, 0);
        }
    }
}

/* --- 0x8002FEB0: append a callback to the deferred queue --- */

/*
 * Departure from the decomp: the
 * battle globals battle_state keep their retail layout (src/game/include/battle_globals.h), so
 * the queue head at +0xC4 is a guest address (guest.h) in its 32-bit slot. The decomp
 * allocates the first node straight into the head through its address, which would
 * write an 8-byte host pointer there; the node is allocated into a local and its guest
 * address stored. The nodes are host heap records private to this unit and
 * battle_deferred_queue_run, allocated at their host size.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Allocates and zeroes a node (arena_allocate_filled); with an empty queue the node becomes the
 * head, otherwise it is linked after the tail (previous link set). Stores the callback,
 * argument and flags.
 */

void battle_deferred_queue_append(void *callback, void *argument, int flags) {
    BattleGlobals *global = &battle_state;
    GuestPtr *head = &global->deferred_callbacks;
    BattleDeferredQueueAppendNode *tail = (BattleDeferredQueueAppendNode *)HOST(*head);
    BattleDeferredQueueAppendNode *node;

    if (tail == 0) {
        arena_allocate_filled(&node, sizeof(BattleDeferredQueueAppendNode), 0);
        *head = GUEST(node);
        node->callback = callback;
        node->argument = argument;
        node->flags = flags;
        return;
    }

    for (;;) {
        BattleDeferredQueueAppendNode *next = tail->next;

        if (next == 0) {
            break;
        }
        tail = next;
    }

    arena_allocate_filled(&node, sizeof(BattleDeferredQueueAppendNode), 0);
    tail->next = node;
    node->previous = tail;
    node->callback = callback;
    node->argument = argument;
    node->flags = flags;
}

/* --- 0x8002FF70: run and free the deferred callback queue --- */

/*
 * Departure from the decomp: the battle globals battle_state keep their retail layout (src/game/include/battle_globals.h),
 * so the queue head at +0xC4 is a guest address (guest.h); declared as a pointer it
 * moved past +0xC8 on the host. The nodes are host heap records private to this unit
 * and battle_deferred_queue_append.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Runs the queued callbacks flagged bit 31 first; runs capture_copy_frame under battle flag
 * bit 30; with battle_two_pass_state[0] set swaps the second and third nodes; then, if anything
 * is queued, prepares drawing (deferred_replay_sorted(1), video_end_frame, boot_set_depth_state_and_quad) and runs the
 * others. Frees every node, empties the queue, clears battle flag bit 29 outside battle
 * state 5 and finishes with battle_rumble_packet_flush.
 */

void battle_deferred_queue_run(void) {
    BattleDeferredQueueRunNode *node;
    BattleDeferredQueueRunNode *second;
    BattleDeferredQueueRunNode *third;
    BattleDeferredQueueRunNode *first;

    node = (BattleDeferredQueueRunNode *)HOST(battle_state.deferred_callbacks);
    while (node != 0) {
        if (node->flags & 0x80000000u) {
            node->callback(node->argument);
        }
        node = node->next;
    }

    if (battle_state.flags & 0x40000000u) {
        capture_copy_frame();
    }

    if (battle_two_pass_state[0] != 0) {
        first = (BattleDeferredQueueRunNode *)HOST(battle_state.deferred_callbacks);
        if (first != 0) {
            second = first->next;
            third = second->next;
            if (second != 0 && third != 0) {
                battle_state.deferred_callbacks = GUEST(first);
                first->next = third;
                third->next = second;
                second->next = 0;
            }
        }
    }

    node = (BattleDeferredQueueRunNode *)HOST(battle_state.deferred_callbacks);
    if (node != 0) {
        deferred_replay_sorted(1);
        video_end_frame();
        boot_set_depth_state_and_quad();
        while (node != 0) {
            if ((node->flags & 0x80000000u) == 0) {
                node->callback(node->argument);
            }
            node = node->next;
        }
    }

    node = (BattleDeferredQueueRunNode *)HOST(battle_state.deferred_callbacks);
    while (node != 0) {
        BattleDeferredQueueRunNode *current = node;
        node = node->next;
        arena_free_list0_clone(current);
    }
    battle_state.deferred_callbacks = 0;

    if (current_battle_phase != 5) {
        battle_state.flags &= ~0x20000000u;
    }
    battle_rumble_packet_flush();
}

/* --- 0x800300C4: look up the task callback of a kind --- */

/*
 * battle_task_kind_callback: look up the task callback of a kind.
 *
 * Game: returns battle_kind_task_callbacks[kind] (22 entries, unchecked).
 * In: the kind (16-bit).
 * Out: the callback.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void* battle_task_kind_callback(int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    return battle_kind_task_callbacks[index];
}

/* --- 0x800300DC: resets the shared resource-entry tables (battle state 1) --- */

/* Resets the shared resource-entry tables (battle state 1);
   texture_cache_reset ignores its argument. */
void battle_resource_tables_reset(void) {
    texture_cache_reset(1000);
}

/* --- 0x80030100: reset the battle field state --- */

/*
 * Departure from the decomp: the
 * entry table battle_character_tasks holds 14 host pointers, and battle_debug_root and the workspace
 * snapshot battle_workspace_snapshot (battle_field_transition_start frees and reallocates it, battle_slots_reset_from_snapshot reads it)
 * are host pointers (config/retail_data.json lays them out at host size); the decomp
 * declares them as 0x38 bytes and `s32`s, which would clear only half of each. They
 * are declared with their pointer types here, and the table is cleared at its host
 * size. The stage state battle_stage_state (retail 0x2C) ends in the host pointer to its
 * stage entries at +0x28 (0x30 host bytes, battle_stage_load_models_and_buffers), so it is cleared at its host
 * size too; retail's 0x2C would leave the pointer's upper half.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009; Decision 0010.
 *
 * Clears the battle work blocks and field globals, sets the default flags, scale,
 * slot and count, marks the 9x9 grid empty and zeroes the position and the 20-word
 * table.
 */

/* battle_stage_state: scalars to +0x27, then the stage entries (a host pointer). */

void battle_field_state_reset(void)
{
    s16 i;
    s16 j;
    s8 k;
    s32 index;
    s32 *row;

    memset(&battle_camera_globals, 0, sizeof(battle_camera_globals));
    battle_resource_allocate_lists();
    memset(&battle_stage_state, 0, sizeof(battle_stage_state));
    memset(battle_character_tasks, 0, 14 * sizeof(battle_character_tasks[0]));
    memset(&battle_state, 0, 0x1D0);
    battle_workspace_snapshot = 0;
    if (!(event_flag_bits.flags_88 & 0x10)) {
        battle_state.flags |= 0x10000u;
    }
    battle_state.scale = 1.5f;
    battle_state.slot_72 = -1;
    battle_state.count_70 = 7;
    for (i = 0; i < 9; i++) {
        for (index = 0; (s16)index < 9; index += 3) {
            battle_state.grid[i][index] = -1;
            battle_state.grid[i][(s16)(index + 1)] = -1;
            battle_state.grid[i][(s16)(index + 2)] = -1;
        }
    }
    (*(void * *)&battle_debug_root) = 0;
    lbl_803472F8 = 0;
    battle_debug_flags = 0;
    lbl_803472F0 = 0;
    lbl_80309168.x = 0.0f;
    lbl_80309168.y = 0.0f;
    lbl_80309168.z = 0.0f;
    for (k = 0; k < 20; k += 5) {
        row = &lbl_80309118[k];
        row[0] = 0;
        row[1] = 0;
        row[2] = 0;
        row[3] = 0;
        row[4] = 0;
    }
}

/* --- 0x80030280: reload the model of the character with a given key --- */

/*
 * Departure from the decomp: the battle globals battle_state keep their retail layout
 * (src/game/include/battle_globals.h), so the character task published at +0x08 is a guest
 * address (guest.h) in its 32-bit slot. The piece tasks' payload is slot 0 of the host
 * header (task.h), where the decomp's `pad[0x24]; State *` view puts it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * When the key is not the special model (battle_target_is_special_model), walks the twelve piece tasks,
 * formats each one's model name (MA/MB/MG%03d.MLD), and for the one whose key matches
 * publishes the task at +0x08 and reloads its model and .std records (battle_resource_directory_prefix,
 * battle_character_attach_records). Otherwise reloads the special model through battle_character_load_records_from_registry.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Matching-only emission-order aid: the translation-unit pool `battle_row_flag_masks`
 * opens with battle_state_flags_all_set_for_row's 0x78-byte mask table; the function selector drops
 * this copy and the unit owns no literal bytes. */

/* Same steps as battle_character_model_name_format, inlined here as in retail. */

void battle_character_reload_model(s32 target)
{
    s32 resolved;
    char path[0x20];
    char name[0x24];
    SkiesTask *entry;
    s16 i;
    BattleQueueCharacterModelsState *state;

    if (battle_target_is_special_model(target) == 0) {
        for (i = 0; i < 12; i++) {
            entry = ((SkiesTask * *)&battle_piece_tasks)[i];
            if (entry != 0) {
                state = ((BattleQueueCharacterModelsState *)TASK_SLOT0(entry));
                format_name(name, state->value_02, state->mode_00);
                battle_parse_save_command_name(name, &resolved);
                if (resolved == target) {
                    battle_state.current_character_task = GUEST(entry);
                    battle_resource_directory_prefix(path, name);
                    battle_character_attach_records(path, name);
                }
            }
        }
    } else {
        battle_cupil_model_name(name);
        battle_parse_save_command_name(name, &resolved);
        if (resolved == target) {
            battle_resource_directory_prefix(path, name);
            battle_character_load_records_from_registry(path, name);
        }
    }
}

/* --- 0x800303EC: count the keyed resources still loading --- */

static inline void battle_resources_count_pending_clear(s32 *keys, s32 key, s32 value)
{
    s16 index;
    s32 *cursor;

    cursor = keys;
    for (index = 0; index < 0x80; index++) {
        if (key == *cursor) {
            *cursor = value;
        }
        cursor++;
    }
}

/*
 * battle_resources_count_pending: count the keyed resources still loading.
 *
 * Game: counts the non-zero keys of a 128-entry list that still have an unowned record in
 *   battle_resource_registry; optionally requests a missing one and clears its key.
 * In: the keys, whether to create missing ones.
 * Out: the pending count.
 * Side effects: may request resources and write the keys.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
s32 battle_resources_count_pending(s32 *keys, s32 create_missing)
{
    s32 *key_ptr;
    s16 index;
    s32 missing;
    s32 key;
    BattleResourcesCountPendingRecord *candidate;
    s16 slot;

    key_ptr = keys;
    missing = 0;
    for (index = 0; index < 0x80; index++) {
        key = *key_ptr;
        if (key != 0) {
            candidate = (*(BattleResourcesCountPendingRecord * *)&battle_resource_registry);
            for (slot = 0; slot < 0x80; slot++) {
                if (key == candidate->key_18 && candidate->owner_04 == 0) {
                    break;
                }
                candidate++;
            }
            if (slot == 0x80) {
                if (create_missing != 0) {
                    battle_character_reload_model(key);
                    battle_resources_count_pending_clear(keys, key, 0);
                }
            } else {
                missing++;
            }
        }
        key_ptr++;
    }
    return missing;
}

/* --- 0x800304DC: battle intro task --- */

/*
 * Departure from the decomp: the battle globals battle_state keep their
 * retail layout (src/game/include/battle_globals.h). The decomp declares the task at +0x68 as a
 * pointer, which on the host moved the flags word to +0x70; the slot is a guest address
 * (guest.h), only ever cleared here, and the flags stay at retail +0x6C.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * States 0..17 wait for the loader claim (flag bit 31) to clear between each step: the
 * ARAM resource tables (battle_resource_load_common_tables), the party and enemy models (battle_queue_character_models,
 * battle_register_character_models), the loader tasks (battle_queue_model_archives, battle_queue_crew_archive), and finally, once
 * battle_resources_ready reports ready, battle state 5.
 */

/*
 * battle_intro_task: the battle intro task: loads the battle data in order, then starts the
 *   phase loop.
 *
 * Game: runs while a battle opens: the ARAM resource tables, the party and enemy models
 *   and the loader tasks, each step waiting for the loader; then battle state 5. Pressing
 *   A cuts the intro countdown short in state 17.
 * In: task, the intro task. Reads the battle globals battle_state (flags at retail +0x6C,
 *   bit 31 the loader claim) and battle_resources_ready's ready flag.
 * Out: nothing.
 * Side effects: starts the loads (battle_resource_load_common_tables, battle_queue_character_models, battle_register_character_models, battle_queue_model_archives,
 *   battle_queue_crew_archive), clears the task slot at +0x68, sets the battle state.
 * Confirmed: Dolphin vs port comparison of the battle on Alfonso's ship: route A presses
 *   that land earlier in the port cut state 17 short and ran the battle 3 frames ahead
 *   (the development notes).
 */
void battle_intro_task(BattleIntroTaskTask *task) {
    s32 *payload;
    BattleIntroTaskTask *self = task;

    payload = self->payload_24;

    switch (self->state_19) {
    case 0:
        self->state_19 = 1;
        payload[0] = 0x1E;
        capture_find_or_setup_texture(1);
        battle_intro_event9_frames = 0;
        break;
    case 1:
        if ((battle_state.flags & 0x80000000) != 0) {
            break;
        }
        battle_state.main_task = 0;
        self->state_19 = 2;
        break;
    case 2:
        if ((battle_state.flags & 0x80000000) != 0) {
            break;
        }
        battle_resource_load_common_tables();
        battle_state.main_task = 0;
        battle_queue_character_models(2, self);
        self->state_19 = 3;
        break;
    case 3:
        if ((battle_state.flags & 0x80000000) != 0) {
            break;
        }
        fade_start_from_black(30.0f);
        self->state_19 = 4;
        break;
    case 4:
        battle_state.main_task = 0;
        battle_queue_model_archives(0, 0);
        self->state_19 = 5;
        break;
    case 5:
        if ((battle_state.flags & 0x80000000) != 0) {
            break;
        }
        self->state_19 = 8;
        break;
    case 6:
        if ((battle_state.flags & 0x80000000) != 0) {
            break;
        }
        battle_state.main_task = 0;
        battle_register_character_models(4, 1, self);
        self->state_19 = 7;
        break;
    case 7:
        if (((s16 (*)(s32 *, s32))battle_resources_count_pending)(payload + 1, 1) != 0) {
            break;
        }
        ((s16 (*)(s32 *, s32))battle_resources_count_pending)(payload + 1, 1);
        self->state_19 = 0xB;
        break;
    case 8:
        if ((battle_state.flags & 0x80000000) != 0) {
            break;
        }
        battle_state.main_task = 0;
        battle_register_character_models(3, 0, self);
        self->state_19 = 9;
        break;
    case 9:
        if (((s16 (*)(s32 *, s32))battle_resources_count_pending)(payload + 1, 1) != 0) {
            break;
        }
        ((s16 (*)(s32 *, s32))battle_resources_count_pending)(payload + 1, 1);
        self->state_19 = 6;
        break;
    case 11:
        self->state_19 = 0xC;
        break;
    case 12:
        self->state_19 = 0xA;
        break;
    case 10:
        battle_state.main_task = 0;
        battle_queue_crew_archive();
        self->state_19 = 0xD;
        break;
    case 13:
        if ((battle_state.flags & 0x80000000) != 0) {
            break;
        }
        if ((battle_state.flags & 0x00400000) != 0) {
            battle_state.flags &= ~0x00400000U;
            self->state_19 = 0xF;
        } else if ((battle_state.flags & 0x00040000) != 0) {
            battle_state.flags &= ~0x00040000U;
            self->state_19 = 0x10;
        } else {
            self->state_19 = 0x11;
        }
        break;
    case 14:
        break;
    case 15:
        if ((battle_state.flags & 0x00800000) != 0) {
            self->state_19 = 0x11;
        }
        break;
    case 16:
        self->state_19 = 0x11;
        break;
    case 17:
        if ((battle_state.flags & 0x00800000) != 0) {
            payload[0] = 0;
            break;
        }
        if (payload[0] != 0) {
            payload[0]--;
            if ((((BattleIntroTaskRecord *)&pad_inputs)[active_pad_index].flags_00 & 0x00000100) == 0) {
                break;
            }
            payload[0] = 0;
            break;
        }
        if (battle_resources_ready() == 0) {
            break;
        }
        if (battle_setup.event == 9 && battle_intro_event9_frames < 0x5A) {
            battle_intro_event9_frames++;
            break;
        }
        battle_mode_state = 5;
        battle_state.main_task = 0;
        self->flags_18 |= 0x40;
        capture_release_texture();
        battle_state.flags |= 0x800;
        battle_two_pass_state[0] = 0;
        break;
    default:
        break;
    }

    if ((battle_state.flags & 0x00800000) != 0) {
        payload[0] = 0;
    }
}

/* --- 0x800308A8: create the battle main task --- */

/*
 * Departure from the decomp: the battle
 * globals battle_state keep their retail layout (src/game/include/battle_globals.h), so the
 * task published at +0x68 is stored as a guest address (guest.h) in its 32-bit slot.
 * The task's payload is slot 0 of the host header (task.h), where the decomp's
 * `pad[0x24]; void *` view already puts it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Allocates a task from task_layer4 with callback battle_intro_task, zero-initializes its
 * 0x204-byte payload and publishes the task at battle_state + 0x68.
 */

void battle_main_create_task(void) {
    BattleMainCreateTaskNode *node = task_set_task(task_layer4, battle_intro_task);
    arena_allocate_filled(&node->payload24, 0x204, 0);
    battle_state.main_task = GUEST(node);
}

/* --- 0x800308FC: format a character's model file name --- */

/*
 * battle_character_model_name_format: format a character's model file name.
 *
 * Game: modes below 4 use the party template; otherwise ids below 0x80 use one template and larger
 *   ids, mapped by group, another.
 * In: output, id (16-bit), mode (16-bit).
 * Out: 1.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_character_model_name_format(char *out, int value_wide, int mode_wide) { s16 value = (s16)value_wide; s16 mode = (s16)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    char *strings = ((char *)&battle_row_flag_masks);

    if (mode < 4) {
        fn_8025CB24(out, strings + 0x78, value);
    } else {
        if (value < 0) {
            debug_print_compiled_out(strings + 0x84, value);
        }
        if (value < 0x80) {
            fn_8025CB24(out, strings + 0xA0, value);
        } else {
            s16 mapped = battle_action_id_range_group(value);
            fn_8025CB24(out, strings + 0xAC, mapped - 0x80);
        }
    }
    return 1;
}

/* --- 0x800309C0: load the stage models, then initialise six float states --- */

/*
 * battle_stage_load_and_init_states: load the stage models, then initialise six float states.
 *
 * Game: calls battle_stage_load_models_and_buffers and battle_float_states_init.
 * In: none.
 * Out: none.
 * Side effects: as the callees.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_stage_load_and_init_states(void) {
    battle_stage_load_models_and_buffers();
    battle_float_states_init();
}

/* --- 0x800309E4: battle frame: run the tasks and the queued callbacks --- */

/*
 * Departure from the decomp: the battle globals battle_state keep their retail layout
 * (src/game/include/battle_globals.h), so the per-frame callback list at +0xC8 is a guest
 * address (guest.h); declared as a pointer it moved to host +0xD0. No decomp unit adds
 * to this list; its nodes would be host heap records.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Clears battle flags 0x800 and 0x200, runs battle_actors_collect_flags_all in battle state 3 or
 * battle_objects_dispatch_missing_capabilities in state 2, then battle_camera_apply_body and the scheduler (task_run_scheduler_pass); runs every
 * node's callback on its object, frees the nodes, empties the list and finishes with
 * battle_deferred_queue_run.
 */

void battle_frame_run_tasks(void) {
    BattleFrameRunTasksNode *node;

    if (battle_state.flags & 0x800) {
        battle_state.flags &= ~0x800U;
    }
    battle_state.flags &= ~0x200U;

    switch (current_battle_phase) {
    case 3:
        battle_actors_collect_flags_all();
        break;
    case 2:
        battle_objects_dispatch_missing_capabilities();
        break;
    default:
        break;
    }

    battle_camera_apply_body();
    skies_slow_time_before_tasks(); /* skies: --live-battles, the ring open (src/features/live_battle/slow_time.c) */
    task_run_scheduler_pass();

    node = (BattleFrameRunTasksNode *)HOST(battle_state.frame_callbacks);
    while (node != 0) {
        node->callback(node->object);
        node = node->next;
    }

    node = (BattleFrameRunTasksNode *)HOST(battle_state.frame_callbacks);
    while (node != 0) {
        BattleFrameRunTasksNode *current = node;
        node = node->next;
        arena_free_list0_clone(current);
    }
    battle_state.frame_callbacks = 0;
    battle_deferred_queue_run();
}

/* --- 0x80030ABC: battle-start subsystem resets --- */

/* Battle-start subsystem resets: camera module, global payload object,
   battle_light_registry_reset state block and the battle_motion_matrix_reset_list list (battle state 3). */
void battle_start_reset_subsystems(void) {
    /* Camera module reset. */
    camera_reset_module();
    battle_camera_create_target_task();
    battle_light_registry_reset();
    battle_motion_matrix_reset_list();
}

/* --- 0x80030AE8: give a slot's status code from its flags --- */

/*
 * battle_slot_status_code: give a slot's status code from its flags.
 *
 * Game: returns 2 when the slot's member has status 0x200, otherwise bit 29 of the flags.
 * In: flags, a pointer to the slot index byte.
 * Out: 0, 1 or 2 (8-bit).
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
s8 battle_slot_status_code(u32 flags, const BattleSlotStatusCodeArg *arg) {
    if (((s32 (*)(s32, u32))battle_slot_status_bits)(arg->index_0, 0x200) != 0) {
        return 2;
    }

    return (flags >> 29) & 1;
}

/* --- 0x80030B34: actor-pair task: launch the left actor's action when ready --- */

/*
 * Departure from the decomp: the battle globals
 * battle_state keep their retail layout (src/game/include/battle_globals.h), so the resource
 * entry tables at +0x0C/+0x10 and their match trees at +0x180/+0x184 are guest addresses
 * (guest.h). The decomp reads them as s32 and passes them to battle_match_dispatch_list_nodes as ints, which
 * cannot carry a host pointer; they are converted with HOST() and battle_match_dispatch_list_nodes takes
 * pointers (its override). The task's slot 0 (task.h) and the battle state at host +0x50
 * of the battle object (decision 0010) are where the decomp's views put them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * State 0 sets the left state's flag 0x40000; state 1 waits for the right actor's subtype
 * 0xD readiness (or 100 frames), copies the work values into the left state, clears
 * 0x8000 and runs the match (battle_match_dispatch_list_nodes) on the common.std table and tree; state 2
 * ends the task. Other paths count the timer.
 */

void battle_pair_task_launch_left(BattlePairTaskLaunchLeftObj *obj) {
    BattlePairTaskLaunchLeftObj *self = obj;
    BattlePairTaskLaunchLeftInner *left = ((BattlePairTaskLaunchLeftActor_data *)TASK_SLOT0(self->work->actor0))->unk4C;
    BattlePairTaskLaunchLeftRight_inner *right = ((BattlePairTaskLaunchLeftRight_actor_data *)TASK_SLOT0(self->work->actor4))->unk4C;
    s32 ready = 0;

    switch (self->state) {
    case 0:
        left->flags = left->flags | (4 << 16);
        self->state = 1;
    case 1:
        switch (left->unk20) {
        case 0xD:
            if (battle_actor_move_finished(self->work->actor0) != 0) {
                ready = 1;
            }
            break;
        default:
            if (self->work->timer >= 100) {
                ready = 1;
            }
            break;
        }

        if (ready != 0) {
            left->unk6 = self->work->x;
            left->unk8 = self->work->y;
            left->unk4 = right->unk0;
            left->flags &= ~0x8000U;
            battle_match_dispatch_list_nodes(self->work->actor0, left->unk6, left->unk8, HOST(battle_state.common_entries), HOST(battle_state.common_match_tree));
            self->state = 2;
        }
        break;
    case 2:
        self->flags18 |= 0x40;
        return;
    default:
        break;
    }

    self->work->timer++;
}

/* --- 0x80030C94: actor-pair task: launch both actors' actions --- */

/*
 * Departure from the decomp: the battle globals
 * battle_state keep their retail layout (src/game/include/battle_globals.h), so the resource
 * entry tables at +0x0C/+0x10 and their match trees at +0x180/+0x184 are guest addresses
 * (guest.h). The decomp reads them as s32 and passes them to battle_match_dispatch_list_nodes as ints, which
 * cannot carry a host pointer; they are converted with HOST() and battle_match_dispatch_list_nodes takes
 * pointers (its override). The task's slot 0 (task.h) and the battle state at host +0x50
 * of the battle object (decision 0010) are where the decomp's views put them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * State 0 sets two flags on the right actor's state; state 1 waits 90 frames, syncs the
 * state bytes, launches the left action on the common.std table and the right action on
 * the damage.std table, or the latter on every compatible active actor; state 2
 * finalises the right state and ends the task. Other paths count the timer.
 */

void battle_pair_task_launch_both(BattlePairTaskLaunchBothObj *obj) {
    BattlePairTaskLaunchBothObj *self = obj;
    BattleState *left = ((BattleObject *)TASK_SLOT0(self->work->actor0))->state;
    BattlePairTaskLaunchBothActor *actor;
    BattleState *right = ((BattleObject *)TASK_SLOT0(self->work->actor4))->state;
    s16 i;
    s8 result;

    switch (self->state) {
    case 0:
        right->flags_EC = right->flags_EC | (8 << 16);
        right->flags_EC = right->flags_EC | (4 << 16);
        self->state = 1;
    case 1:
        switch (self->work->timer) {
        case 90:
            goto ready;
        default:
            break;
        }
        break;

ready:
        battle_character_face_character(left->slot_unsigned, right->slot_unsigned);
        battle_match_dispatch_list_nodes(self->work->actor0, 0x1E, 0x2B, HOST(battle_state.common_entries), HOST(battle_state.common_match_tree));

        result = battle_slot_status_bits(right->slot_unsigned, 0x200) ? 2 : 0;
        if (result == 2) {
            battle_match_dispatch_list_nodes(self->work->actor4, 0x1E, 0x19, HOST(battle_state.damage_entries), HOST(battle_state.damage_match_tree));
        } else {
            for (i = 0; i < 12; i++) {
                actor = ((BattlePairTaskLaunchBothActor * *)&battle_character_tasks)[i];
                if (actor != 0) {
                    BattleState *inner = ((BattleObject *)TASK_SLOT0(actor))->state;
                    if (battle_characters_on_opposite_sides(inner->slot_unsigned, self->work->actor0) == 0) {
                        battle_match_dispatch_list_nodes(actor, 0x23, -1, HOST(battle_state.damage_entries), HOST(battle_state.damage_match_tree));
                    }
                }
            }
        }
        self->state = 2;
        break;
    case 2:
        battle_character_finish_history_entry(right);
        self->flags18 |= 0x40;
        return;
    default:
        break;
    }

    self->work->timer++;
}

/* --- 0x80030E5C: paired actor task: coordinated action, notification or cleanup --- */

/*
 * Departure from the decomp: the battle globals battle_state keep their retail layout
 * (src/game/include/battle_globals.h), so the damage.std entry table at +0x0C and its match tree
 * at +0x180 are guest addresses (guest.h). The decomp reads them as s32 and passes them
 * to battle_match_dispatch_list_nodes as ints, which cannot carry a host pointer; they are converted with
 * HOST() and battle_match_dispatch_list_nodes takes pointers (its override). The battle object (slot 0,
 * task.h) and its state at host +0x50 (decision 0010) are where the decomp's views put
 * them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Resolves the partner, clears its flag 0x20000000 when it is not ready, and by the
 * signed state byte either launches action 0x23 on the partner or 0x1E on the actor,
 * sends mode 0x18 notifications, or dispatches the stored values; updates the partner's
 * +0x134 and flags +0xEC/+0xF4, the actor's flags +0xF0, and cleans up the pair.
 */

void battle_pair_task_coordinated(SkiesTask *object)
{
    SkiesTask *partner;
    BattleState *state;
    BattleState *partner_state;
    u32 flags;
    s32 initial;
    s32 ready;
    u8 index;

    state = ((BattleObject *)TASK_SLOT0(object))->state;

    switch ((s8)state->value_32) {
    case 0:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 24:
    case 25:
    case 26:
    case 0x41:
    case 0x44:
    case 0x45:
    case 0x46:
    case 0x47:
    case 0x48:
    case 0x49:
        initial = 1;
        break;
    default:
        initial = 0;
        break;
    }
    ready = initial;
    partner = (SkiesTask *)battle_character_resolve_partner(object);
    index = state->secondary_04_unsigned;
    partner_state = ((BattleObject *)TASK_SLOT0(partner))->state;

    if (battle_actor_state_not_10_17_1d(object) == 0) {
        partner_state->flags_F4 &= ~0x20000000u;
    }

    flags = partner_state->flags_F4;
    if (state->value_32 == 0x42) {
        if (battle_characters_on_opposite_sides(partner_state->slot_unsigned, object) != 0) {
            ready = 1;
        } else {
            ready = 0;
        }
    }

    if (ready != 0) {
        if (battle_slot_status_bits(state->slot_unsigned, 0x200) != 0) {
            ready = 2;
        } else if ((flags & 0x20000000u) != 0) {
            ready = 1;
        } else {
            ready = 0;
        }

        if ((flags & 0x20000000u) != 0 && battle_actor_route_state_eligible(object) != 0) {
            goto first_action;
        }
        if (battle_actor_route_state_eligible(object) == 0 || (s8)ready != 2) {
            goto first_no_action;
        }
first_action:
            if ((s8)ready == 1) {
                battle_match_dispatch_list_nodes(partner, 0x23, -1, HOST(battle_state.damage_entries),
                             HOST(battle_state.damage_match_tree));
            } else if ((s8)ready == 2) {
                battle_match_dispatch_list_nodes(object, 0x1E, 0x19, HOST(battle_state.damage_entries),
                             HOST(battle_state.damage_match_tree));
            }
            battle_character_record_history_value(partner_state);
            partner_state->action_ended = 1;
            goto first_common;
first_no_action:
        {
            if (battle_actor_read_action_flags(object) != 0) {
                switch ((s8)state->value_32) {
                case 0:
                case 4:
                case 6:
                case 8:
                case 0x11:
                case 0x2C:
                case 0x3E:
                case 0x41:
                case 0x42:
                case 0x44:
                case 0x45:
                case 0x46:
                case 0x47:
                case 0x48:
                case 0x49:
                    ready = 1;
                    break;
                default:
                    ready = 0;
                    break;
                }
                if ((flags & 0x08000000u) != 0) {
                    partner_state->flags_F4 |= 0x00800000u;
                }
                ((void (*)(u8, int, s32))battle_character_apply_mode_by_id)(state->secondary_04_unsigned, state->slot_unsigned,
                            0x18);
                if (ready == 0) {
                    partner_state->flags_EC |= 0x20;
                }
            } else {
                ((void (*)(u8, int, s32))battle_character_apply_mode_by_id)(state->secondary_04_unsigned, state->slot_unsigned,
                            0x18);
            }
        }
first_common:
        ((void (*)(BattleState *, u8))battle_actor_apply_action_event)(state, index);
        if ((state->flags_50 & 0x40000000u) != 0) {
            state->flags_F0 |= 0x04000000u;
        }
        ;
    } else {
        if (battle_slot_status_bits(state->slot_unsigned, 0x200) != 0) {
            ready = 2;
        } else if ((flags & 0x20000000u) != 0) {
            ready = 1;
        } else {
            ready = 0;
        }

        if ((flags & 0x20000000u) != 0 && battle_actor_route_state_eligible(object) != 0) {
            goto second_action;
        }
        if (battle_actor_route_state_eligible(object) == 0 || (s8)ready != 2) {
            goto second_no_action;
        }
second_action:
            if ((s8)ready == 1) {
                battle_match_dispatch_list_nodes(partner, 0x23, -1, HOST(battle_state.damage_entries),
                             HOST(battle_state.damage_match_tree));
            } else if ((s8)ready == 2) {
                battle_match_dispatch_list_nodes(object, 0x1E, 0x19, HOST(battle_state.damage_entries),
                             HOST(battle_state.damage_match_tree));
            }
            battle_character_record_history_value(partner_state);
            partner_state->action_ended = 1;
            goto second_done;
second_no_action:
        battle_match_dispatch_list_nodes(partner, state->event, state->event_alternate,
                    HOST(battle_state.damage_entries), HOST(battle_state.damage_match_tree));
        partner_state->action_ended = 1;
        ((void (*)(BattleState *, u8))battle_actor_apply_action_event)(state, index);
        battle_actor_resolve_queued_actions_second(partner);
        battle_character_record_history_value(partner_state);
second_done:
        ;
    }
}

/* --- 0x80031254: create a work task after deriving two values from a source object --- */

#define BATTLE_WORK_TASK_CREATE_DERIVED_PAYLOAD(task) ((BattleWorkTaskCreateDerivedPayload *)(task)->slots[0])

/*
 * Departure from the decomp: the decomp declares retail's full task header with
 * 8-byte host pointers, which put the payload slot at host +0x38; the task is the host
 * SkiesTask (task.h), whose slot 0 (the payload) is at host +0x28. The payload keeps
 * the view the decomp declares, whose two host pointers make it 0x18 bytes, so it is
 * allocated at its host size instead of retail 0x10 (its callback reads the same
 * host view).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010.
 *
 * Obtains two s16 values through battle_actor_effective_mode, resolves the source through
 * battle_character_resolve_partner, registers battle_pair_task_launch_left under task_layer4, allocates and clears a
 * payload and stores the source, resolved pointer and the two values.
 */

void battle_work_task_create_derived(void *source)
{
    s16 value_a;
    s16 value_c;
    void *resolved;
    SkiesTask *task;

    battle_actor_effective_mode(source, &value_a, &value_c);
    resolved = battle_character_resolve_partner(source);
    task = task_set_task(task_layer4, battle_pair_task_launch_left);
    arena_allocate_filled(&task->slots[0], sizeof(BattleWorkTaskCreateDerivedPayload), 0);
    BATTLE_WORK_TASK_CREATE_DERIVED_PAYLOAD(task)->source_00 = source;
    BATTLE_WORK_TASK_CREATE_DERIVED_PAYLOAD(task)->resolved_04 = resolved;
    BATTLE_WORK_TASK_CREATE_DERIVED_PAYLOAD(task)->value_0A = value_a;
    BATTLE_WORK_TASK_CREATE_DERIVED_PAYLOAD(task)->value_0C = value_c;
}

/* --- 0x800312F0: create a work task for a source object --- */

#define BATTLE_WORK_TASK_CREATE_PAYLOAD(task) ((BattleWorkTaskCreatePayload *)(task)->slots[0])

/*
 * Departure from the decomp: the decomp declares retail's full task header with 8-byte host pointers, which put
 * the payload slot at host +0x38; the task is the host SkiesTask (task.h), whose slot
 * 0 (the payload) is at host +0x28. The payload keeps the view the decomp declares, whose
 * two host pointers make it 0x18 bytes, so it is allocated at its host size instead
 * of retail 0x10 (its callback reads the same host view).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010.
 *
 * Resolves the source through battle_character_resolve_partner, registers battle_pair_task_launch_both under task_layer4,
 * allocates and clears the payload and stores the resolved pointer, the
 * source and the two s16 values.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_work_task_create(void *source, int value_a_wide, int value_c_wide)
{
    s16 value_a = (s16)value_a_wide; s16 value_c = (s16)value_c_wide; /* skies: narrowed on entry, as on PowerPC */
    void *resolved = battle_character_resolve_partner(source);
    SkiesTask *task = task_set_task(task_layer4, battle_pair_task_launch_both);

    arena_allocate_filled(&task->slots[0], sizeof(BattleWorkTaskCreatePayload), 0);
    BATTLE_WORK_TASK_CREATE_PAYLOAD(task)->resolved_00 = resolved;
    BATTLE_WORK_TASK_CREATE_PAYLOAD(task)->source_04 = source;
    BATTLE_WORK_TASK_CREATE_PAYLOAD(task)->value_0A = value_a;
    BATTLE_WORK_TASK_CREATE_PAYLOAD(task)->value_0C = value_c;
}

/* --- 0x8003136C: classify a command source's state --- */

#define BATTLE_COMMAND_SOURCE_CLASSIFY_POINTER(base, offset, type) \
    (*(type **)((u8 *)(base) + (offset)))

#define BATTLE_COMMAND_SOURCE_CLASSIFY_INDEX(object) (*(s8 *)((u8 *)(object) + 0x00))

#define BATTLE_COMMAND_SOURCE_CLASSIFY_STATE(object) (*(s16 *)((u8 *)(object) + 0x32))

#define BATTLE_COMMAND_SOURCE_CLASSIFY_RESOURCE(object) \
    (*(unsigned int *)((u8 *)(object) + 0x1DC))

/*
 * Departure from the decomp: the
 * battle task keeps its battle object at slot 0, host +0x28 (task.h), where the
 * decomp reads retail +0x24, and the object keeps its state as a host pointer at
 * +0x50 (battle_object.h), where the decomp reads retail +0x4C. The state's +0x1DC
 * word is a guest address (battle_object.h), tested against 0 as a u32.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header); Decision 0010.
 *
 * Reads the source's type and subtype (battle_actor_effective_mode); with a resource at state +0x1DC
 * it sets the state halfword +0x32 from battle_weapon_class_byte (type 0x18), battle_resource_class_byte (0x1D)
 * or battle_slot_command_class of the state's index, else 0, and returns 1 for the listed states.
 */

int battle_command_source_classify(void *source)
{
    s16 type;
    s16 subtype;
    void *inner;
    void *object;
    s8 state;

    battle_actor_effective_mode(source, &type, &subtype);
    inner = BATTLE_COMMAND_SOURCE_CLASSIFY_POINTER(source, 0x28, void);
    object = BATTLE_COMMAND_SOURCE_CLASSIFY_POINTER(inner, 0x50, void);

    if (BATTLE_COMMAND_SOURCE_CLASSIFY_RESOURCE(object) != 0) {
        switch (type) {
        case 0x18:
            BATTLE_COMMAND_SOURCE_CLASSIFY_STATE(object) = battle_weapon_class_byte(subtype);
            break;
        case 0x1D:
            BATTLE_COMMAND_SOURCE_CLASSIFY_STATE(object) = battle_resource_class_byte(subtype);
            break;
        default:
            BATTLE_COMMAND_SOURCE_CLASSIFY_STATE(object) =
                battle_slot_command_class(BATTLE_COMMAND_SOURCE_CLASSIFY_INDEX(object));
            break;
        }
    } else {
        BATTLE_COMMAND_SOURCE_CLASSIFY_STATE(object) = 0;
    }

    state = (s8)BATTLE_COMMAND_SOURCE_CLASSIFY_STATE(object);
    switch (state) {
    case 0:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 24:
    case 25:
    case 26:
    case 65:
    case 68:
    case 69:
    case 70:
    case 71:
    case 72:
    case 73:
        return 1;
    default:
        return 0;
    }
}

/* --- 0x8003146C: test whether an action's value is applied reversed --- */

/*
 * battle_action_reverses_value: test whether an action's value is applied reversed.
 *
 * Game: true for action codes 0, 4, 6, 8, 17, 44, 62, 65, 66 and 68 onward as listed in the decomp
 *   note; battle_actor_apply_action_value negates the value for these.
 * In: the action (8-bit).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_action_reverses_value(int action_wide)
{ s8 action = (s8)action_wide; /* skies: narrowed on entry, as on PowerPC */
    switch (action) {
    case 0:
    case 4:
    case 6:
    case 8:
    case 17:
    case 44:
    case 62:
    case 65:
    case 66:
    case 68:
    case 69:
    case 70:
    case 71:
    case 72:
    case 73:
        return 1;
    default:
        return 0;
    }
}

/* --- 0x800314FC: test for actions 0x1F and 0x20 --- */

/* Returns 1 for actions 0x1F and 0x20, else 0 (caller: battle_actor_apply_action_value). */
/*
 * battle_action_is_1f_or_20: test for actions 0x1F and 0x20.
 *
 * Game: battle_actor_apply_action_value applies the action value for these as well.
 * In: the action (8-bit).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_action_is_1f_or_20(int value_wide) { signed char value = (signed char)value_wide; /* skies: narrowed on entry, as on PowerPC */
    switch (value) {
    case 0x1F:
    case 0x20:
        return 1;
    default:
        return 0;
    }
}

/* --- 0x80031524: test an id against several ranges --- */

/*
 * battle_id_in_listed_groups: test an id against several ranges.
 *
 * Game: true for 3 to 17, 24 to 26, 62 and 68 to 73.
 * In: the id (16-bit).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_id_in_listed_groups(int value_wide) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    switch (value) {
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 24:
    case 25:
    case 26:
    case 62:
    case 68:
    case 69:
    case 70:
    case 71:
    case 72:
    case 73:
        return 1;
    default:
        return 0;
    }
}

/* --- 0x80031580: set a slot's activity mode unless mode 2 is blocked --- */

/* Forwards to battle_status_window_set_activity (set actor activity mode), except that mode 2 is
   skipped while battle_slot_activity_mode reports a nonzero state (including -1 for a
   missing actor). */
/*
 * battle_slot_set_activity_mode_guarded: set a slot's activity mode unless mode 2 is blocked.
 *
 * Game: reads the slot's current mode (battle_slot_activity_mode) and forwards to battle_status_window_set_activity as
 *   the decompiled source describes.
 * In: slot, mode (8-bit), two values.
 * Out: none.
 * Side effects: writes the status window.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_slot_set_activity_mode_guarded(s32 slot, int mode_wide, s32 action, s32 enabled) { s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 value = battle_slot_activity_mode(slot);

    switch (mode) {
    case 2:
        if (value != 0) {
            return;
        }
        break;
    }

    battle_status_window_set_activity(slot, mode, action, enabled);
}

/* --- 0x800315FC: mark battle actors by their model kind --- */

/*
 * Departure from the decomp: the battle object keeps its model reference in retail layout (battle_object.h),
 * so its handle (+0x10) is a guest address naming a host registry node, whose name
 * (retail +0x0C) is at host +0x10 (battle_resource.h).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When battle_side_with_characters_left reports a mode, walks the twelve actors in battle_character_tasks and, for
 * those whose model name battle_name_classify_six_pairs does not classify (mode 2) or does classify
 * (mode 1), refreshes the member's status (battle_slot_activity_mode) and sets its display
 * (battle_status_window_set_activity(index, 3, 30, 1)).
 */

void battle_actors_mark_by_model_kind(void) {
    s8 mode = battle_side_with_characters_left();
    Obj315FCLoopState state;
    s8 i;

    if (mode != 0) {
        state.table = ((SkiesTask * *)&battle_character_tasks);
        for (i = 0; i < 12; i++) {
            SkiesTask *obj = state.table[i];

            if (obj != 0) {
                Obj315FCInner *inner = ((Obj315FCInner *)TASK_SLOT0(obj));
                state.data = inner->data;

                if (battle_name_classify_six_pairs(((BattleResourceNode *)HOST(inner->path))->name_10) < 0) {
                    if (mode == 2) {
                        s32 index = state.data->index;
                        battle_slot_activity_mode(index);
                        ((void (*)(s32, s8, s32, s32))battle_status_window_set_activity)(index, 3, 30, 1);
                    }
                } else if (mode == 1) {
                    s32 index = state.data->index;
                    battle_slot_activity_mode(index);
                    ((void (*)(s32, s8, s32, s32))battle_status_window_set_activity)(index, 3, 30, 1);
                }
            }
        }
    }
}

/* --- 0x800316F8: start an actor's action work item --- */

/*
 * Departure from the decomp: the
 * 0x10-byte payload is private to this unit and its callback battle_actor_action_work_item; its context
 * pointer at retail +0x0C lands at host +0x10, which makes the host view 0x18 bytes, so
 * the payload is allocated at its host size instead of 0x10. The context's slot 0
 * (task.h) and the battle state at host +0x50 (decision 0010) are where the decomp's
 * views put them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010.
 *
 * Creates a battle_actor_action_work_item work item (battle_task_node_create_counted) with a zeroed payload holding the
 * action, the state's three action ids (+0x3C/+0x3E/+0x40) and the context.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_actor_start_action_work(SkiesTask *context, int action_wide) {
    s8 action = (s8)action_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleActorStartActionWorkSource *source = ((BattleActorStartActionWorkInner *)TASK_SLOT0(context))->source_4C;
    BattleActorStartActionWorkNode *node = battle_task_node_create_counted(battle_actor_action_work_item);
    BattleActorStartActionWorkPayload *payload;

    arena_allocate_filled(&node->payload_24, sizeof(BattleActorStartActionWorkPayload), 0);
    payload = node->payload_24;
    payload->value_02 = source->value_3C;
    payload->value_04 = source->value_3E;
    payload->value_06 = source->value_40;
    payload->action_00 = action;
    payload->context_0C = context;
}

/* --- 0x80031788: clear a slot's availability bit when its state bit is clear --- */

/*
 * battle_availability_bit_clear_if_inactive: clear a slot's availability bit when its state bit is clear.
 *
 * Game: clears bit index of battle_slot_wait_bits when the same bit of battle_state +0xF4 is 0.
 * In: the index.
 * Out: none.
 * Side effects: writes battle_slot_wait_bits.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_availability_bit_clear_if_inactive(int index) {
    if (!(battle_state.actor_mask_F4 & (1U << (s16)index))) {
        battle_slot_wait_bits &= ~(1U << (s16)index);
    }
}

/* --- 0x800317B8: refresh the slot states unless suppressed --- */

/* Unless battle_state flag 0x10000000 is set, refreshes slots 0..3 and
   4..11 (battle_slot_group_dispatch_capabilities) and the twelve-slot field (battle_members_copy_colours). */
/*
 * battle_slots_refresh_unless_suppressed: refresh the slot states unless suppressed.
 *
 * Game: when bit 0x10000000 of battle_state +0x6C is clear refreshes slots 0 to 3, 4 to 11 and the
 *   shared field.
 * In: none.
 * Out: none.
 * Side effects: as the callees.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_slots_refresh_unless_suppressed(void) {
    if (!(battle_state.flags & 0x10000000)) {
        battle_slot_group_dispatch_capabilities(0);
        battle_slot_group_dispatch_capabilities(1);
        battle_members_copy_colours();
    }
}

/* --- 0x800317FC: actor action work item --- */

/*
 * Departure from the decomp: the battle globals
 * battle_state keep their retail layout (src/game/include/battle_globals.h), so the damage.std
 * entry table at +0x0C and its match tree at +0x180 are guest addresses (guest.h). The
 * decomp reads them as s32 and passes them to battle_match_dispatch_list_nodes as ints, which cannot carry a
 * host pointer; they are converted with HOST() and battle_match_dispatch_list_nodes takes pointers (its
 * override). The battle object's first 0x4C bytes keep the retail model reference and
 * the battle state keeps retail layout (decision 0010): the model path at object +0x10
 * and the state's +0x1DC are guest addresses, and the state pointer is at host +0x50.
 * The payload's host view (context at host +0x10) is what battle_actor_start_action_work allocates. The
 * model node is the host BattleResourceNode (battle_resource.h): its name (retail
 * +0x0C) is at host +0x10 and its resource table (retail +0x30) at host +0x38.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Abandons the item (state 6) when the actor is gone or its state's +0x1DC is clear.
 * State 0 marks the actor in the mask at +0xF4 and waits for battle_resources_pending_total and the
 * exclusive flag 0x20000000; the action states launch match 33 or 30 on the damage.std
 * table, run the per-kind effects and wait for them; state 6 clears the actor's mask
 * bit, ends the task and drops the pending count at +0x1C4.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Payload allocated by battle_actor_start_action_work. */

/* Scheduler task; task_run_scheduler_pass calls the callback with the task in r3. */

/* Retail forwards the zero-extended byte; battle_character_find_by_id sign-extends it. */

/* Same bodies as the unit's battle_status_window_set_step_gated, battle_status_window_set_mask_gated and battle_status_window_show_or_hide_gated. */
static inline void set_actor_state(int value_wide, int state)
{
    u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *owner = (*(SkiesTask * *)&battle_debug_root);

    if ((owner != 0 && (((BattleActorActionWorkItemOwnerInner *)TASK_SLOT0(owner))->flags_3C & 0x10) != 0) ||
        (owner == 0 && (s8)value >= 0)) {
        ((void (*)(int, int))battle_status_window_set_state)((s8)value, state);
    }
}

static inline void set_actor_mask(int value_wide, int other)
{
    u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *owner = (*(SkiesTask * *)&battle_debug_root);

    if ((owner != 0 && (((BattleActorActionWorkItemOwnerInner *)TASK_SLOT0(owner))->flags_3C & 0x10) != 0) ||
        (owner == 0 && (s8)value >= 0)) {
        battle_status_window_setters((s8)value, (u16)other);
    }
}

static inline void activate_actor(int value_wide, int state)
{
    u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *owner = (*(SkiesTask * *)&battle_debug_root);

    if ((owner != 0 && (((BattleActorActionWorkItemOwnerInner *)TASK_SLOT0(owner))->flags_3C & 0x10) != 0) ||
        (owner == 0 && (s8)value >= 0)) {
        s8 index = (s8)value;
        s16 kind = ((s16 (*)(s16))battle_slot_activity_mode)(index);

        if (kind >= 3 || kind < 1) {
            if (state != 0) {
                if (current_battle_phase >= 10 || current_battle_phase < 7) {
                    ((void (*)(s16))battle_status_window_mark_active)(index);
                }
            } else {
                battle_status_window_clear_activity(index);
            }
        }
    }
}

void battle_actor_action_work_item(BattleActorActionWorkItemTask *task)
{
    BattleActorActionWorkItemPayload *payload = task->payload_24;
    BattleActorActionWorkItemSource *source;
    s16 i;
    int pending = -1;

    if (task->state_19 != 0 && battle_character_exists(payload->actor_id_01) == 0) {
        task->state_19 = 6;
        source = 0;
    } else {
        source = task->payload_24->context_0C->inner_24->source_4C;
        if (source->live_1DC == 0) {
            task->state_19 = 6;
        }
    }

    switch (task->state_19) {
    case 0:
        battle_slot_wait_bits |= 1 << source->id_00;
        source->flags_50 |= 0x01000000;
        payload->actor_id_01 = source->id_00;
        battle_state.actor_mask_F4 |= 1 << payload->actor_id_01;
        if (current_battle_phase != 5) {
            break;
        }
        if (battle_resources_pending_total(1) != 0 && !(battle_state.flags & 0x20000000)) {
            break;
        }
        if (source->ready_70 == 0) {
            break;
        }
        task->state_19 = 1;
        battle_state.flags |= 0x20000000;
        /* fall through */
    case 1:
        task->state_19 = 3;
        activate_actor(source->id_00, 1);
        switch (payload->action_00) {
        case 9:
            activate_actor(source->id_00, 0);
            battle_match_dispatch_list_nodes(task->payload_24->context_0C, 33, -1,
                        HOST(battle_state.damage_entries), HOST(battle_state.damage_match_tree));
            task->state_19 = 2;
            /* fall through */
        case 7: {
            u8 id = source->id_00;

            set_actor_state(id, 9);
            activate_actor(id, 1);
            break;
        }
        case 6:
            set_actor_state(source->id_00, 6);
            battle_status_window_clear_or_latch_mask(source->id_00, 0xFD, 1);
            break;
        case 1:
            if (source->amount_38 >= 0) {
                battle_status_window_set_pending_step(source->id_00, -source->amount_38);
            } else {
                battle_status_window_set_pending_step(source->id_00, 0);
            }
            /* fall through */
        case 0:
            set_actor_state(source->id_00, 6);
            battle_status_window_clear_or_latch_mask(source->id_00, 0x700, 1);
            break;
        case 8:
            if (source->amount_38 >= 0) {
                battle_status_window_set_pending_step(source->id_00, source->amount_38);
            } else {
                battle_status_window_set_pending_step(source->id_00, 0);
            }
            set_actor_state(source->id_00, 6);
            battle_status_window_clear_or_latch_mask(source->id_00, 0xFF, 1);
            break;
        case 4:
            battle_status_window_clear_or_latch_mask(source->id_00, 0x7FB, 0);
            set_actor_mask(source->id_00, 4);
            pending = 22;
            break;
        case 5:
            if (source->amount_38 >= 0) {
                set_actor_state(source->id_00, 4);
                battle_status_window_set_pending_step(source->id_00, -source->amount_38);
            } else {
                set_actor_state(source->id_00, 5);
            }
            battle_status_window_clear_or_latch_mask(source->id_00, 0x7FF, 0);
            set_actor_mask(source->id_00, 2);
            break;
        case 3:
            for (i = 0; i < 3; i++) {
                switch (payload->actions_02[i]) {
                case 48:
                case 49:
                    set_actor_state(source->id_00, 10);
                    break;
                case 44:
                    set_actor_state(source->other_id_48, 4);
                    break;
                default:
                    if (payload->actions_02[i] >= 0) {
                        set_actor_state(source->id_00, 5);
                    }
                    break;
                }

                switch (payload->actions_02[i]) {
                case 48:
                case 49:
                    battle_status_window_set_pending_step(source->id_00, source->amount_38);
                    break;
                case 44: {
                    s16 value = battle_slot_payload_pointer(source->id_00);

                    activate_actor(source->other_id_48, 1);
                    battle_status_window_set_pending_step(source->other_id_48, value);
                    task->state_19 = 4;
                    break;
                }
                case 3:
                case 4:
                case 62:
                    set_actor_mask(source->id_00, 1);
                    pending = 20;
                    break;
                case 63:
                    set_actor_mask(source->id_00, 0x100);
                    /* fall through */
                case 9:
                case 10:
                case 69:
                    set_actor_mask(source->id_00, 8);
                    pending = 23;
                    break;
                case 11:
                case 70:
                    set_actor_mask(source->id_00, 0x10);
                    pending = 24;
                    break;
                case 12:
                case 13:
                case 71:
                    set_actor_mask(source->id_00, 0x20);
                    pending = 25;
                    break;
                case 14:
                case 72:
                    set_actor_mask(source->id_00, 0x40);
                    pending = 26;
                    break;
                case 20:
                    set_actor_mask(source->id_00, 0x400);
                    break;
                case 21:
                    set_actor_mask(source->id_00, 0x200);
                    break;
                case 26:
                case 73:
                    set_actor_mask(source->id_00, 0x80);
                    pending = 28;
                    break;
                case 27:
                case 28:
                    battle_status_window_clear_or_latch_mask(source->id_00, 2, 0);
                    break;
                case 33:
                    set_actor_mask(source->id_00, 0x100);
                    break;
                case 7:
                    battle_status_window_clear_or_latch_mask(source->id_00, 0x7FB, 0);
                    set_actor_mask(source->id_00, 4);
                    pending = 22;
                    break;
                case 5:
                case 6:
                case 68:
                    battle_status_window_clear_or_latch_mask(source->id_00, 0x7FD, 0);
                    set_actor_mask(source->id_00, 2);
                    pending = 21;
                    break;
                }
                source->actions_3C[i] = -1;
            }
            break;
        }

        /* Retail compares the halfword view but passes the full register. */
        if ((s16)pending != 21 && (s16)pending >= 0) {
            if (battle_name_classify_six_pairs(((BattleActorActionWorkItemPath *)HOST(task->payload_24->context_0C->inner_24->path_10))->name_0C) >= 0) {
                if (battle_side_with_characters_left() == 1) {
                    pending = -1;
                }
            }
        }
        if ((s16)pending >= 0) {
            switch ((s16)pending) {
            case 22:
                battle_match_dispatch_list_nodes(task->payload_24->context_0C, 30, pending,
                            HOST(battle_state.damage_entries), HOST(battle_state.damage_match_tree));
                task->state_19 = 2;
                break;
            default:
                if (!(source->flags_F0 & 0x100)) {
                    battle_match_dispatch_list_nodes(task->payload_24->context_0C, 30, pending,
                                HOST(battle_state.damage_entries), HOST(battle_state.damage_match_tree));
                    task->state_19 = 2;
                }
                break;
            }
        }
        break;
    case 2:
        if (battle_resources_pending_total(1) == 0) {
            task->state_19 = 5;
        }
        break;
    case 3:
        if (payload->timer_08 >= 20) {
            task->state_19 = 5;
        } else {
            payload->timer_08++;
        }
        break;
    case 4:
        if (((s16 (*)(s16))battle_slot_activity_mode)(source->other_id_48) != 3) {
            task->state_19 = 5;
        }
        break;
    case 5:
        if (((s16 (*)(s16))battle_slot_activity_mode)(source->id_00) != 3) {
            source->flags_50 &= ~0x01000000;
            battle_slot_dispatch_missing_capabilities((u8)source->id_00);
            battle_member_copy_colour((u8)source->id_00);
            task->state_19 = 6;
        }
        break;
    case 6:
        battle_slot_wait_bits &= ~(1 << payload->actor_id_01);
        battle_state.actor_mask_F4 &= ~(1 << payload->actor_id_01);
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        break;
    }
}

/* --- 0x800324B8: send a status window its step 9 and state, gated --- */

/*
 * battle_status_window_dispatch_gated: send a status window its step 9 and state, gated.
 *
 * Game: sends step 9 through the gate, then with a state sets the activity mode, else shows the
 *   window when its mode and the battle mode allow. Gate: with an owner (battle_debug_root) its object
 *   must have bit 0x10 at +0x3C; without one the index must not be negative.
 * In: index, state (16-bit).
 * Out: none.
 * Side effects: writes the status window.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_status_window_dispatch_gated(int value, int state_wide)
{ s16 state = (s16)state_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *owner = battle_debug_root;

    if ((owner != 0 && (((Inner *)TASK_SLOT0(owner))->flags_3C & 0x10) != 0) ||
        (owner == 0 && (s8)value >= 0)) {
        battle_status_window_set_state((s8)value, 9);
    }

    if (state != 0) {
        s8 index = (s8)value;

        battle_slot_activity_mode(index);
        ((void (*)(int, int, s16, int))battle_status_window_set_activity)(index, 1, state, 1);
    } else {
        owner = battle_debug_root;
        if ((owner != 0 && (((Inner *)TASK_SLOT0(owner))->flags_3C & 0x10) != 0) ||
            (owner == 0 && (s8)value >= 0)) {
            s8 index = (s8)value;
            s16 kind = battle_slot_activity_mode(index);

            if (kind >= 3 || kind < 1) {
                if (current_battle_phase >= 10 || current_battle_phase < 7) {
                    battle_status_window_mark_active(index);
                }
            }
        }
    }
}

/* --- 0x800325B8: release a battle actor's private vertex table --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout (battle_object.h), so its
 * vertex table (+0x1F4) is a guest address, where the decomp's view put a host
 * pointer at +0x1F8; the table is the retail 8-byte {entries, count} record
 * battle_command_copy_texture_task builds, so its entries word is a guest address too.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Clears flag 0x400 of +0xEC and 0x800 of +0xF0, frees the state's vertex table
 * (+0x1F4) and its entries (arena_free_list0_clone) and clears the slot, then, unless the
 * actor's kind (+0x06) is 0x0B or 0x20, restores its model (battle_character_restart_looping_motion when
 * battle_character_record_flag_80000 reports none).
 */

void battle_actor_release_vertex_table(SkiesTask *root) {
    BattleActorReleaseVertexTableState *state = ((BattleActorReleaseVertexTableMiddle *)TASK_SLOT0(root))->state_4C;

    state->flags_EC &= ~0x400u;
    state->flags_F0 &= ~0x800u;

    if (state->resource_1F4 != 0) {
        if (*(GuestPtr *)HOST(state->resource_1F4) != 0) {
            arena_free_list0_clone(HOST(*(GuestPtr *)HOST(state->resource_1F4)));
        }
        if (state->resource_1F4 != 0) {
            arena_free_list0_clone(HOST(state->resource_1F4));
        }
        state->resource_1F4 = 0;
    }

    if (state->mode_06 != 0x20) {
        if (state->mode_06 < 0x20) {
            if (state->mode_06 == 0x0B) {
                goto done;
            }
        }
        if (battle_character_record_flag_80000(root) == 0) {
            battle_character_restart_looping_motion(root);
        }
    }

done:
    return;
}

/* --- 0x8003266C: write a material word across a whole Ninja object tree --- */

/*
 * Departure from the decomp: the objects keep their retail layout (model_data.h), so the child
 * and sibling links (+0x2C, +0x30) are guest addresses, followed with HOST(); host
 * pointers put them at +0x30 and +0x38.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Applies chunk_edit_write_material_words(object, flags, first, second, 3, 0x11) to a non-null object (the
 * +4 word of its kind-0x11 material chunks), then recurses into the child and the
 * sibling (retail reads the links without the null test).
 */

void battle_ninja_tree_write_material_word(BattleNinjaTreeWriteMaterialWordNode *object, int flags, int first, int second)
{
    if (object != 0) {
        chunk_edit_write_material_words(object, flags, first, second, 3, 0x11);
    }

    if (object->child_2C != 0) {
        battle_ninja_tree_write_material_word(HOST(object->child_2C), flags, first, second);
    }
    if (object->child_30 != 0) {
        battle_ninja_tree_write_material_word(HOST(object->child_30), flags, first, second);
    }
}

/* --- 0x80032AD8: forward to battle_ninja_tree_write_material_word --- */

/* Wrapper for battle_ninja_tree_write_material_word, the recursive hierarchy tint/colour walk
   (callers pass 0xFFFFFF00 | alpha, -1, 0). */
/*
 * battle_ninja_tree_write_material_word_forward: forward to battle_ninja_tree_write_material_word.
 *
 * Game: a tail wrapper used by the model fade task.
 * In: object, flags, two values.
 * Out: none.
 * Side effects: as the callee.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_ninja_tree_write_material_word_forward(void* object, unsigned int flags, int first, int second) {
    battle_ninja_tree_write_material_word(object, flags, first, second);
}

/* --- 0x80032AF8: set a status window's mask, gated --- */

/*
 * battle_status_window_set_mask_gated: set a status window's mask, gated.
 *
 * Game: calls battle_status_window_setters(index, mask). Gate: with an owner (battle_debug_root) its
 *   object must have bit 0x10 at +0x3C; without one the index must not be negative.
 * In: index, mask.
 * Out: none.
 * Side effects: writes the status window.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_status_window_set_mask_gated(int value, int other) {
    SkiesTask* state = (*(SkiesTask* *)&battle_debug_root);

    if ((state != 0 && (((Inner *)TASK_SLOT0(state))->flags_3C & 0x10) != 0) ||
        (state == 0 && (s8)value >= 0)) {
        ((void (*)(int, int))battle_status_window_setters)((s8)value, (u16)other);
    }
}

/* --- 0x80032B4C: forward to the status window reset --- */

/*
 * battle_status_window_reset_forward: forward to the status window reset.
 *
 * Game: calls battle_status_window_clear_all_activity.
 * In: none.
 * Out: none.
 * Side effects: as the callee.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_status_window_reset_forward(void) {
    battle_status_window_clear_all_activity();
}

/* --- 0x80032B6C: send a status window a step, gated --- */

/*
 * battle_status_window_set_step_gated: send a status window a step, gated.
 *
 * Game: calls battle_status_window_set_state(index, state). Gate: with an owner (battle_debug_root) its object must have
 *   bit 0x10 at +0x3C; without one the index must not be negative.
 * In: index, state.
 * Out: none.
 * Side effects: writes the status window.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_status_window_set_step_gated(int value, int state)
{
    SkiesTask *owner = battle_debug_root;

    if ((owner != 0 && (((Inner *)TASK_SLOT0(owner))->flags_3C & 0x10) != 0) ||
        (owner == 0 && (s8)value >= 0)) {
        battle_status_window_set_state((s8)value, state);
    }
}

/* --- 0x80032BBC: show or hide a status window, gated --- */

/*
 * battle_status_window_show_or_hide_gated: show or hide a status window, gated.
 *
 * Game: only for activity modes below 1 or at least 3: state 0 hides it (battle_status_window_clear_activity); otherwise
 *   shows it (battle_status_window_mark_active) unless the battle mode is 7 to 9. Gate: with an owner (battle_debug_root)
 *   its object must have bit 0x10 at +0x3C; without one the index must not be negative.
 * In: index, state.
 * Out: none.
 * Side effects: writes the status window.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_status_window_show_or_hide_gated(int value, int state)
{
    SkiesTask *owner = battle_debug_root;

    if ((owner != 0 && (((Inner *)TASK_SLOT0(owner))->flags_3C & 0x10) != 0) ||
        (owner == 0 && (s8)value >= 0)) {
        s8 index = (s8)value;
        s16 kind = battle_slot_activity_mode(index);

        if (kind >= 3 || kind < 1) {
            if (state != 0) {
                if (current_battle_phase >= 10 || current_battle_phase < 7) {
                    battle_status_window_mark_active(index);
                }
            } else {
                ((void (*)(int))battle_status_window_clear_activity)(index);
            }
        }
    }
}

/* --- 0x80032C68: empty hook called when the battle resources are not ready --- */

/* Empty hook called when battle_registry_resources_loaded() reports not ready
   (battle_cut_lead_task, battle_character_turn_start_task). */
/*
 * battle_wait_fallback_hook_empty: empty hook called when the battle resources are not ready.
 *
 * Game: does nothing in the retail build; two battle tasks call it while they wait.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_wait_fallback_hook_empty(void) {
}

/* --- 0x80032C6C: set or restore the draw mask for an effect object --- */

/*
 * Departure from the decomp: the object is an effect task's object-shaped payload, which keeps
 * the host battle object shape (battle_object.h): its retail tail +0x50/+0x54 (the
 * resource id and the cached mask) is at host +0x58/+0x5C, behind the host pointer
 * at +0x50; the decomp's view read the two halves of that pointer. Its callers
 * (battle_attached_effect_model_task, battle_configured_effect_model_task, battle_command_effect_model_task, battle_attached_effect_tweaked_task) store the tail there.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0010.
 *
 * When enabling, saves the draw mask battle_secondary_render_flags and picks one for the object's
 * resource id: 0 for the id ranges and ids that suppress it, 0x20000000 for
 * 5200000..5200999, else 0x85000; a cached mask (+0x54, looked up in battle_resource_draw_masks
 * once) overrides it. When disabling, restores the saved mask.
 */

static inline int suppress_default_mask(int identifier) {
    int suppress = 0;

    switch (identifier) {
    case 0x194B8: case 0x194B9: case 0x194BC:
    case 0x19BB9: case 0x19BBA: case 0x19BBB: case 0x19BBC:
    case 0x19BCB: case 0x16EFE0: case 0x175A8F:
    case 0x75F544: case 0x75F545: case 0x75F546: case 0x75F547: case 0x75F548:
        suppress = 1;
        break;
    }
    return suppress;
}

static inline int find_mask(int identifier) {
    const MaskEntry *entry = battle_resource_draw_masks;
    int i = 0;
    int result = -1;

    do {
        if (identifier == entry->identifier) {
            result = battle_resource_draw_masks[i].mask;
            break;
        }
        ++i;
        ++entry;
    } while (entry->identifier != -1);
    return result;
}

void battle_effect_set_draw_mask(int enabled, SkiesTask *task) {
    if (enabled) {
        Work *work;

        battle_draw_mask_saved = battle_secondary_render_flags;
        work = ((Work *)TASK_SLOT0(task));
        if (0x195DC <= work->identifier && work->identifier <= 0x1963F) {
            battle_secondary_render_flags = 0;
        } else if (0x198FC <= work->identifier && work->identifier <= 0x1995F) {
            battle_secondary_render_flags = 0;
        } else if (suppress_default_mask(work->identifier)) {
            battle_secondary_render_flags = 0;
        } else if (5200000 <= work->identifier && work->identifier <= 5200999) {
            battle_secondary_render_flags = 0x20000000;
        } else {
            battle_secondary_render_flags = 0x85000;
        }

        if (((Work *)TASK_SLOT0(task))->mask == -1) {
            ((Work *)TASK_SLOT0(task))->mask = find_mask(((Work *)TASK_SLOT0(task))->identifier);
        }
        if (((Work *)TASK_SLOT0(task))->mask != -1) {
            battle_secondary_render_flags = ((Work *)TASK_SLOT0(task))->mask;
        }
    } else {
        battle_secondary_render_flags = battle_draw_mask_saved;
    }
}

/* --- 0x80032E44: binds `object` into the render state with render_texture_select_list when it and its +4 word are non-null --- */

/* Binds `object` into the render state with render_texture_select_list when it and its
   +4 word are non-null. */
void battle_object_bind_texture_list(void* object) {
    if (object != 0 && *(void**)((unsigned char*)object + 4) != 0) {
        render_texture_select_list(object);
    }
}

/* --- 0x80032E78: draw an effect quad for a battle object --- */

/*
 * Departure from the decomp: the source is an object-shaped battle payload whose first 0x4C bytes
 * keep the retail model reference (battle_object.h): its +0x08 resource word is a
 * guest address, converted to the host pointer the packet's owner holds
 * (battle_draw_camera_facing_quad draws with it), and its +0x30 word is the s32 roll battle_draw_camera_facing_quad
 * reads, not a pointer. Declared as pointers, both moved the later fields of the
 * source and of the packet away from battle_draw_camera_facing_quad's view. The last three parameters
 * are battle_draw_camera_facing_quad's transform, s16 entry index and s32 mode, typed as battle_draw_camera_facing_quad and
 * the callers (battle_configured_effect_model_task, battle_command_rising_particles_task, battle_attached_effect_tweaked_task, ...) declare them: the decomp's
 * `void *` would read an s16 or int argument as a whole host pointer register.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * See the comment above the function.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Pushes a render context, builds a white effect-quad packet from `source`
   (red channel shaded by `intensity`) and draws it with battle_draw_camera_facing_quad. */
void battle_effect_draw_quad(int variant, EffectSource *source, int count_wide,
                 f32 intensity, void *transform, int color_index_wide, int depth_mode) {
    s16 count = (s16)count_wide; s16 color_index = (s16)color_index_wide; /* skies: narrowed on entry, as on PowerPC */
    RenderState state;
    EffectPacket packet;
    int shade;

    draw_context_init_default(&state);
    if (variant != 0) {
        /* Variant size words, as in battle_two_pass_fill_sizes. */
        state.values[7] = 8;
        state.values[8] = 10;
    }
    if (draw_context_push(&state) != 0) {
        memset(&packet, 0, sizeof(packet));
        packet.lower = source->scale;
        packet.upper = source->scale;
        packet.owner = HOST(source->field_08);
        if (count < 0) count = 0;
        packet.count = count;
        /* battle_draw_camera_facing_quad reads this packet word (+0x30) as the s32 roll. */
        packet.resource = source->field_30;
        battle_vector_copy(&source->position, &packet.position);
        battle_camera_copy_eye(&packet.direction);
        /* 255.0f; 0xFF + shade, truncated to u8, is the red channel. */
        shade = (s16)(255.0f * intensity);
        shade += 0xff;
        packet.colors[0].red = (u8)shade;
        packet.colors[0].green = 0xff;
        packet.colors[0].blue = 0xff;
        packet.colors[0].alpha = 0xff;
        packet.colors[1].red = (u8)shade;
        packet.colors[1].green = 0xff;
        packet.colors[1].blue = 0xff;
        packet.colors[1].alpha = 0xff;
        packet.colors[2].red = (u8)shade;
        packet.colors[2].green = 0xff;
        packet.colors[2].blue = 0xff;
        packet.colors[2].alpha = 0xff;
        packet.colors[3].red = (u8)shade;
        packet.colors[3].green = 0xff;
        packet.colors[3].blue = 0xff;
        packet.colors[3].alpha = 0xff;
        /* color_index: uv/roll index, transform: transform or 0, depth_mode: depth mode. */
        battle_draw_camera_facing_quad(&packet, color_index, transform, depth_mode);
        draw_context_pop(0);
    }
}

/* --- 0x80032FC4: draw a two-point coloured line --- */

/*
 * Departure from the decomp: the two
 * colours are four-byte records (alpha, red, green, blue in memory order; its callers
 * battle_area_query_triangle, battle_command_draqma_hand_task and battle_command_sweeping_hit_area_task fill them byte by byte) that line_mesh_draw
 * reads as u32 words, so the packet holds their packed ARGB words; copied as bytes on
 * a little-endian host the alpha landed in blue, and the Draqma hand's opaque black
 * line (FF,00,00,00) drew as a transparent blue one.
 * Port rule: preserve retail ABI and data assumptions (endianness); "Packed
 * color conversion and equality contracts".
 */

/* skies: the word retail reads from the colour's four bytes. */
static u32 color_word(const BattleDrawColouredLineColor *color) {
    return (u32)color->bytes[0] << 24 | (u32)color->bytes[1] << 16 | (u32)color->bytes[2] << 8 |
           color->bytes[3];
}

/*
 * battle_draw_coloured_line: draws one coloured line between two points.
 *
 * Game: the line the Draqma hand draws, and two debug shapes (callers battle_area_query_triangle,
 *   battle_command_draqma_hand_task, battle_command_sweeping_hit_area_task).
 * In: two positions (three floats each) and two colours, four bytes each in retail order
 *   (alpha, red, green, blue).
 * Out: nothing.
 * Side effects: copies the positions and colours into a two-vertex packet on the stack and
 *   draws it as one line (line_mesh_draw mode 0x40).
 * Confirmed: read from code in the caller sweep of the line emitter line_mesh_draw, the fourth
 *   round of the colour hunt. The black line drew as a
 *   transparent blue one before the fix; see header.
 */
void battle_draw_coloured_line(const Vec3f *first_position, const Vec3f *second_position,
                 const BattleDrawColouredLineColor *first_color, const BattleDrawColouredLineColor *second_color) {
    Vec3f positions[2];
    BattleDrawColouredLinePacket packet;
    u32 colors[2];
    double extra;

    packet.positions = positions;
    packet.colors = colors;
    packet.extra = &extra;
    packet.count = 2;

    positions[0].x = first_position->x;
    positions[0].y = first_position->y;
    positions[0].z = first_position->z;
    positions[1].x = second_position->x;
    positions[1].y = second_position->y;
    positions[1].z = second_position->z;
    colors[0] = color_word(first_color);
    colors[1] = color_word(second_color);

    line_mesh_draw(&packet, 2, 0x40);
}
