/*
 * command_actions: the "FP FADE" command task, and installing a character's record for an action..
 */

#include "battle_setup.h"
#include "guest.h"
#include "battle_object.h"
#include "task.h"
#include "battle_resource.h"
#include "battle_globals.h"
#include "battle_data.h"
#include "battle_command.h"
#include "battle_slot.h"
#include "battle_party.h"
#include "enemy_move.h"
#include "magic_record.h"
#include "item_record.h"
#include "game_progress.h"
#include "battle_cut_record.h"

typedef signed char s8;
typedef signed short s16;
typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;
typedef unsigned short u16;
typedef signed int s32;
typedef double f64;

typedef struct BattleCommandFpFadeTaskAction {
    char pad_00[0x10];
    s16 mode;
    s16 timer_limit;
    s16 duration;
} BattleCommandFpFadeTaskAction;

typedef struct BattleCommandFpFadeTaskWork {
    char pad_00[4];
    GuestPtr action;
    f32 step;
    s16 timer;
} BattleCommandFpFadeTaskWork;

typedef struct BattleCommandFpFadeTaskArg {
    char pad_00[0x18];
    u8 flags;
    u8 state;
    char pad_1A[0xA];
    BattleCommandFpFadeTaskWork *work;
} BattleCommandFpFadeTaskArg;

typedef struct BattleCommandTaskSharedCountdownTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
} BattleCommandTaskSharedCountdownTask;

typedef struct BattleCutPublishModeTaskValue {
    u8 pad_00[4];
    u32 value_04;
} BattleCutPublishModeTaskValue;

typedef struct BattleCutPublishModeTaskResource {
    u8 pad_00[6];
    s16 value_06;
    u8 pad_08[0x54];
    GuestPtr value_5C;
    u8 pad_60[8];
    f32 value_68;
} BattleCutPublishModeTaskResource;

typedef struct BattleCutPublishModeTaskInner {
    u8 pad_00[0x4C];
    BattleCutPublishModeTaskResource *value_4C;
} BattleCutPublishModeTaskInner;

typedef struct BattleCutPublishModeTaskPayload {
    GuestPtr context_00;
    s16 value_04;
    s16 value_06;
    s16 value_08;
    s16 value_0A;
} BattleCutPublishModeTaskPayload;

typedef struct BattleCutPublishModeTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCutPublishModeTaskPayload *payload_24;
} BattleCutPublishModeTaskTask;

typedef struct BattleCommandNomdamageTaskResource {
    u8 pad_00[6];
    s16 value_06;
} BattleCommandNomdamageTaskResource;

typedef struct BattleCommandNomdamageTaskInner {
    u8 pad_00[0x4C];
    BattleCommandNomdamageTaskResource *value_4C;
} BattleCommandNomdamageTaskInner;

typedef struct BattleCommandNomdamageTaskPayload {
    GuestPtr context_00;
    s16 value_04;
    u8 pad_06[2];
} BattleCommandNomdamageTaskPayload;

typedef struct BattleCommandNomdamageTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandNomdamageTaskPayload *payload_24;
} BattleCommandNomdamageTaskTask;

typedef struct BattleCommandFpDamageTaskPayload {
    GuestPtr context_00;
    f32 value_04;
    f32 value_08;
    s16 value_0C;
    s16 value_0E;
    s16 value_10;
} BattleCommandFpDamageTaskPayload;

typedef struct BattleCommandFpDamageTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandFpDamageTaskPayload *payload_24;
} BattleCommandFpDamageTaskTask;

typedef struct Record {
    u8 pad_00[6];
    s16 mode_06;
    u8 pad_08[0xE8];
    u32 flags_F0;
} Record;

typedef struct ContextInner {
    u8 pad_00[0x4C];
    Record *record_4C;
} ContextInner;

typedef struct Payload {
    GuestPtr context_00;
    s16 desired_mode_04;
    s16 previous_mode_06;
} Payload;

typedef struct Task {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    Payload *payload_24;
} Task;

typedef struct BattleCommandFpFloatTaskPayload {
    GuestPtr context_00;
    f32 value_04;
    s16 value_08;
    u8 pad_0A[2];
} BattleCommandFpFloatTaskPayload;

typedef struct BattleCommandFpFloatTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandFpFloatTaskPayload *payload_24;
} BattleCommandFpFloatTaskTask;

typedef struct BattleCutSweepCameraTaskRecordValue {
    u8 pad_00[4];
    s32 value_04;
} BattleCutSweepCameraTaskRecordValue;

typedef struct BattleCutSweepCameraTaskRecord {
    u8 pad_00[6];
    s16 value_06;
    u8 pad_08[0x54];
    GuestPtr value_5C;
} BattleCutSweepCameraTaskRecord;

typedef struct BattleCutSweepCameraTaskInner {
    u8 pad_00[0x4C];
    BattleCutSweepCameraTaskRecord *value_4C;
} BattleCutSweepCameraTaskInner;

typedef struct BattleCutSweepCameraTaskPayload {
    GuestPtr context_00;
    f32 value_04;
    f32 value_08;
    s16 value_0C;
    s16 value_0E;
    s16 value_10;
    s16 value_12;
    s16 value_14;
} BattleCutSweepCameraTaskPayload;

typedef struct BattleCutSweepCameraTaskNode {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCutSweepCameraTaskPayload *payload_24;
} BattleCutSweepCameraTaskNode;

typedef struct BattleCutCarryActorTaskTiming {
    u8 pad_00[0x04];
    u32 frames_04;
} BattleCutCarryActorTaskTiming;

typedef struct BattleCutCarryActorTaskPayload {
    GuestPtr context_00;
    f32 start_04[3];
    f32 target_10[3];
    f32 delta_1c[3];
    u8 pad_28[0x0C];
    f32 step_34[3];
    f32 current_40[3];
    f32 center_4c[3];
    f32 offset_58[3];
    f32 scale_64[3];
    f32 radius_70;
    f32 factor_74;
    f32 height_78;
    f32 ground_7c;
    s16 duration_80;
    s16 frames_82;
    s16 mode_84;
    s16 counter_86;
    GuestPtr matrix_88;
    s32 rotation_8c[3];
    s16 anim_98;
    s16 anim_9a;
    s16 phase_9c;
    s16 timing_9e;
    s32 grounded_a0;
} BattleCutCarryActorTaskPayload;

typedef struct BattleCutCarryActorTaskNode {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a[0x0A];
    BattleCutCarryActorTaskPayload *payload_24;
} BattleCutCarryActorTaskNode;

typedef struct CallbackPayload {
    GuestPtr context_00;
    u8 pad_04[0x20];
    f32 values_24[3];
    u8 pad_30[0x50];
    s16 value_80;
} CallbackPayload;

typedef struct CallbackNode {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    CallbackPayload *payload_24;
} CallbackNode;

typedef struct BattleCommandInitPosTaskCallbackPayload BattleCommandInitPosTaskCallbackPayload;

typedef struct BattleCommandInitPosTaskCallbackNode BattleCommandInitPosTaskCallbackNode;

typedef struct SharedTransform SharedTransform;

typedef struct BattleCommandSetAng2TaskCallbackPayload {
    GuestPtr context_00;
    u8 pad_04[0x38];
    f32 values_3C[3];
    u8 pad_48[0x38];
    s16 value_80;
} BattleCommandSetAng2TaskCallbackPayload;

typedef struct BattleCommandSetAng2TaskCallbackNode {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandSetAng2TaskCallbackPayload *payload_24;
} BattleCommandSetAng2TaskCallbackNode;

typedef struct BattleCommandBoundTaskCallbackPayload {
    GuestPtr context_00;
    u8 pad_04[0x60];
    f32 value_64;
    f32 value_68;
    u8 pad_6C[0x14];
    s16 value_80;
} BattleCommandBoundTaskCallbackPayload;

typedef struct BattleCommandBoundTaskCallbackNode {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandBoundTaskCallbackPayload *payload_24;
} BattleCommandBoundTaskCallbackNode;

typedef struct BattleCommandSetPosTaskCallbackPayload {
    GuestPtr context_00;
    u8 pad_04[4];
    f32 values_08[3];
    u8 pad_14[0x0C];
    f32 value_20;
    f32 values_24[3];
    u8 pad_30[0x0C];
    f32 values_3C[3];
    u8 pad_48[0x38];
    s16 value_80;
    u8 pad_82[2];
    s16 value_84;
} BattleCommandSetPosTaskCallbackPayload;

typedef struct BattleCommandSetPosTaskCallbackNode {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandSetPosTaskCallbackPayload *payload_24;
} BattleCommandSetPosTaskCallbackNode;

typedef struct BattleCommandSetPosTaskSharedState {
    u8 pad_00[8];
    f32 values_08[3];
    f32 value_14;
    f32 value_18;
    f32 value_1C;
    f32 values_20[3];
    u8 pad_2C[0x10];
    f32 values_3C[3];
    u8 pad_48[0x18];
    u32 value_60;
    u8 pad_64[0x18];
    u32 flags_7C;
} BattleCommandSetPosTaskSharedState;

typedef struct SharedStateElement {
    u8 pad_00[8];
    f32 value_08;
    u8 pad_0C[8];
    f32 value_14;
} SharedStateElement;

typedef struct BattleCutCameraSyncYawAction {
    u8 pad_00[0x06];
    s16 kind_06;
} BattleCutCameraSyncYawAction;

typedef struct BattleCutCameraSyncYawPayload {
    u8 pad_00[0x2C];
    s32 angle_2C;
    u8 pad_30[0x1C];
    BattleCutCameraSyncYawAction *action_4C;
} BattleCutCameraSyncYawPayload;

typedef struct BattleCutCopyTextureEntryList {
    char pad_00[8];
    u32 field_08;
} BattleCutCopyTextureEntryList;

typedef struct BattleCutCopyTextureEntryHandle {
    GuestPtr entries;
} BattleCutCopyTextureEntryHandle;

typedef struct BattleCutCopyTextureEntrySlot {
    char pad_00[8];
    GuestPtr dst;
    char pad_0C[0x3c];
    GuestPtr source;
} BattleCutCopyTextureEntrySlot;

typedef struct BattleCutAdvanceAnimationFrameEntry {
    char pad_00[8];
    u32 flags;
    char pad_0C[8];
    f32 step;
} BattleCutAdvanceAnimationFrameEntry;

typedef struct BattleCutAdvanceAnimationFrameCount {
    char pad_00[4];
    u32 value;
} BattleCutAdvanceAnimationFrameCount;

typedef struct BattleCutAdvanceAnimationFrameObject {
    char pad_00[0x5c];
    GuestPtr count;
    char pad_60[8];
    f32 position;
    char pad_6C[4];
    u32 changed;
    char pad_74[0x68];
    GuestPtr entries;
    char pad_E0[0xc];
    u32 flags;
} BattleCutAdvanceAnimationFrameObject;

typedef struct BattleCutAdvanceAnimationFrameInner {
    char pad_00[0x4c];
    BattleCutAdvanceAnimationFrameObject* object;
} BattleCutAdvanceAnimationFrameInner;

typedef struct Rotation {
    int x, y, z;
} Rotation;

typedef struct Entry {
    u32 field00;
    u32 field04;
    u32 flags;
    u32 field0c;
    u32 field10;
    float step;
} Entry;

typedef struct RenderState {
    float visibility;
    float field_04;
    float field_08;
    float field_0C;
    char unknown_10[8];
    u32 word_18;
    u32 word_1C;
    char unknown_20[8];
    int flag_28;
    u32 word_2C;
    int flag_30;
} RenderState;

typedef struct BattleCutDrawCharacterPayload {
    char unknown_00[0x6];
    s16 type;
    char unknown_08[0x54];
    GuestPtr animation;
    GuestPtr secondary;
    char unknown_64[0x4];
    float position;
    float step;
    int changed;
    u32 inline_primary[4];
    u32 inline_secondary[4];
    char unknown_94[0x48];
    GuestPtr entries;
    char unknown_e0[0x8];
    s16 previous_index;
    s16 index;
    u32 flags;
    char unknown_f0[0x64];
    GuestPtr resource;
    char unknown_158[0xc];
    RenderState render;
    char unknown_198[0x5c];
    GuestPtr model;
    char unknown_1f8[0x4];
    GuestPtr matrix;
} BattleCutDrawCharacterPayload;

typedef struct Container {
    char unknown_00[0x8];
    GuestPtr model;
    char unknown_0c[0x10];
    Vec3f position;
    Rotation rotation;
    Vec3f scale;
    char unknown_40[0x4];
    u8 mode;
    char unknown_45[0x7];
    BattleCutDrawCharacterPayload * payload;
} Container;

typedef struct BattleCutObjectTaskPayload {
    char pad_00[0x12];
    s16 state;
    char pad_14[0xd0];
    s16 field_E4;
    char pad_E6[6];
    u32 flags;
    char pad_F0[0x44];
    u32 field_134;
    s16 field_138;
    char pad_13a[0xbe];
    s16 field_1f8;
} BattleCutObjectTaskPayload;

typedef struct BattleCutObjectTaskNested {
    char pad_00[0x30];
    void* field_30;
} BattleCutObjectTaskNested;

typedef struct BattleCutObjectTaskContainer {
    char pad_00[0x10];
    GuestPtr field_10;
    char pad_14[0x38];
    BattleCutObjectTaskPayload* field_4c;
} BattleCutObjectTaskContainer;

typedef struct BattleCutObjectTaskArg {
    char pad_00[0x24];
    BattleCutObjectTaskContainer* field_24;
} BattleCutObjectTaskArg;

typedef struct BattleCutPartnerTaskPayload {
    char pad_00[0x12];
    s16 state_12;
    char pad_14[0xD0];
    s16 field_E4;
    s16 field_E6;
    char pad_E8[8];
    u32 flags_F0;
    char pad_F4[4];
    Vec3f position_F8;
    char pad_104[0x30];
    u32 field_134;
} BattleCutPartnerTaskPayload;

typedef struct BattleCutPartnerTaskNested {
    char pad_00[0x30];
    void *field_30;
} BattleCutPartnerTaskNested;

typedef struct BattleCutPartnerTaskContainer {
    char pad_00[0x10];
    GuestPtr field_10;
    char pad_14[8];
    Vec3f position_1C;
    char pad_28[4];
    s32 field_2C;
    char pad_30[0x1C];
    void *field_4C;
} BattleCutPartnerTaskContainer;

typedef struct BattleCutPartnerTaskObject {
    char pad_00[0x24];
    BattleCutPartnerTaskContainer *field_24;
} BattleCutPartnerTaskObject;

typedef struct Resource {
    u8 pad_00[0x30];
    void *data_30;
} Resource;

typedef struct BattleCutLeadTaskObject {
    u8 pad_00[0x24];
    BattleObject *actor_24;
} BattleCutLeadTaskObject;

typedef void (*ActorCallback)(void *);

typedef struct BattleCharacterInstallActionCallbackEntry {
    s16 type_00;
    s16 kind_02;
    s16 callback_index_04;
    u8 pad_06[0x06];
    s16 alternate_0C;
    u8 pad_0E[0x0A];
} BattleCharacterInstallActionCallbackEntry;

typedef struct RecordEntry {
    char pad_00[8];
    u32 flags_08;
    char pad_0C[0x0C];
} RecordEntry;

typedef struct Fn6782CArg {
    char pad_00[0x18];
    u8 field_18;
    u8 state;
    char pad_1A[0x0a];
    BattleObject *outer;
} Fn6782CArg;

typedef struct Fn6782CManager {
    char pad_00[0x2c];
    void *resource;
} Fn6782CManager;

typedef struct Fn6782CContainer {
    char pad_00[0x4c];
    BattleObject *outer;
} Fn6782CContainer;

typedef struct NameTable { const char *names[16]; } NameTable;

typedef struct BattleEffectCharacterCreateRecord {
    u8 pad_00[4];
    s16 kind_04;
    u8 pad_06[0x0A];
    f32 value_10;
    f32 value_14;
} BattleEffectCharacterCreateRecord;

typedef BattleStdCall BattleEffectCharacterCreateSource;

typedef BattleStdRecord BattleEffectCharacterCreateContext;

typedef BattleState BattleEffectCharacterCreateState;

typedef BattleObject BattleEffectCharacterCreateInner;

typedef SkiesTask BattleEffectCharacterCreateObject;

typedef struct BattleCharacterLoadRecordsFromRegistryEntry {
    s16 type_00;
    s16 subtype_02;
    u32 field_04;
    u32 field_08;
    u32 field_0C;
    u32 field_10;
    u32 field_14;
} BattleCharacterLoadRecordsFromRegistryEntry;

typedef struct BattleCupilModelNameInner {
    s16 type;
    s16 state;
} BattleCupilModelNameInner;

typedef struct BattleActionDispatchState {
    u8 pad_00[0x3C];
    s32 result_3C;
    u8 pad_40[4];
    s16 value_44;
    s16 value_46;
    s16 value_48;
    s16 value_4A;
} BattleActionDispatchState;

typedef struct BattleActionTimedResult500Inner {
    unsigned char pad_00[0x3C];
    int timer;
    unsigned char pad_40[4];
    s16 first_value;
    s16 second_value;
    s16 third_value;
} BattleActionTimedResult500Inner;

typedef struct BattleActionEffectWithWeaponLevelInner {
    char pad0[0x3C];
    int word;
    char pad40[4];
    s16 value;
} BattleActionEffectWithWeaponLevelInner;

typedef struct PlayerInner {
    u8 pad_00[0x44];
    s16 field_44;
} PlayerInner;

typedef struct BattleActionHandlerMode2aInner {
    char pad_0[0x3c];
    int word;
    char pad_40[4];
    s16 value;
} BattleActionHandlerMode2aInner;

typedef struct BattleActionHandlerMode27Inner {
    char pad[0x44];
    s16 value;
} BattleActionHandlerMode27Inner;

typedef struct BattleActionHandlerMode49Inner {
    char pad_00[0x3c];
    s32 field_3C;
    char pad_40[4];
    s16 field_44;
    s16 field_46;
    s16 field_48;
    s16 field_4A;
} BattleActionHandlerMode49Inner;

typedef struct BattleActionSummonAndDismissOthersState {
    unsigned char pad_00[2];
    s16 resource_value;
    unsigned char pad_04[0x40];
    s16 value;
} BattleActionSummonAndDismissOthersState;

typedef struct BattleActionSummonAndDismissOthersObject {
    unsigned char pad_00[0x18];
    u8 flags;
    unsigned char pad_19[0xB];
    BattleActionSummonAndDismissOthersState *state;
} BattleActionSummonAndDismissOthersObject;

typedef struct BattleActionHoldTargetState {
    unsigned char pad_00[0x3C];
    int resource_value;
    unsigned char pad_40[4];
    s16 value;
} BattleActionHoldTargetState;

typedef struct BattleActionFullRestoreAmountsMiddle {
    unsigned char pad_00[0x3C];
    s32 delta0;
    s32 delta1;
    s16 value;
} BattleActionFullRestoreAmountsMiddle;

typedef struct BattleActionItemParametersPayload {
    u8 pad_00[0x3C];
    s32 first_3C;
    s32 second_40;
    s16 flag_44;
} BattleActionItemParametersPayload;

typedef struct BattleActionByteGapAmountMiddle {
    unsigned char pad_00[0x3C];
    s32 delta;
    unsigned char pad_40[4];
    s16 value;
} BattleActionByteGapAmountMiddle;

typedef struct BattleActionPublishPowerResult {
    u8 pad_00[0x3C];
    s32 damage_3C;
    u8 pad_40[0x04];
    s16 value_44;
} BattleActionPublishPowerResult;

typedef struct BattleSummonEnemyResult {
    u8 pad_00[0x44];
    s16 value_44;
} BattleSummonEnemyResult;

typedef struct BattleSummonEnemyStats {
    u8 pad_00[0x56];
    s16 cost_56;
} BattleSummonEnemyStats;

typedef struct BattleSummonEnemyResource {
    u8 pad_00[0x18];
    s16 spawn_18;
    u8 pad_1A[0xA];
} BattleSummonEnemyResource;

typedef struct BattleActionDamageOnRollBitsState {
    char pad_00[0x3c];
    s32 position;
    char pad_40[4];
    s16 value;
} BattleActionDamageOnRollBitsState;

typedef struct BattleActionStatusRollActor {
    u8 pad_00[0x1C];
    u32 flags_1C;
    u8 pad_20[0x20];
    s16 resistances_40[32];
    s16 stats_80[32];
} BattleActionStatusRollActor;

typedef struct BattleActionRolledResultBothState {
    unsigned char pad_00[0x3C];
    s32 result;
    unsigned char pad_40[4];
    s16 value;
} BattleActionRolledResultBothState;

typedef struct BattleActionLookupAmountDoubledState {
    unsigned char pad_00[0x3C];
    s32 position;
    unsigned char pad_40[4];
    s16 value;
} BattleActionLookupAmountDoubledState;

typedef struct BattleActionPowerLookupKind4State {
    u8 pad_00[0x3C];
    s32 result_3C;
    u8 pad_40[4];
    s16 value_44;
} BattleActionPowerLookupKind4State;

typedef struct BattleActionPowerLookupResource {
    u8 pad_00[0x18];
    s16 power_18;
    u8 pad_1A[0xA];
} BattleActionPowerLookupResource;

typedef struct BattleActionEffect1eOrStatusRollObject {
    u8 pad_00[0x3C];
    s32 field_3C;
    u8 pad_40[4];
    s16 field_44;
} BattleActionEffect1eOrStatusRollObject;

typedef enum BattleActionEffectCodesFrom12Bool {
    BATTLE_ACTION_EFFECT_CODES_FROM_12_BOOL_FALSE,
    BATTLE_ACTION_EFFECT_CODES_FROM_12_BOOL_TRUE
} BattleActionEffectCodesFrom12Bool;

typedef struct BattleActionDamageWithPendingEffectState {
    unsigned char pad_00[0x3C];
    s32 position;
    unsigned char pad_40[4];
    s16 value;
    s16 pending;
    s16 lower;
    s16 upper;
} BattleActionDamageWithPendingEffectState;

typedef struct BattleActionEffectUnless2100Inner {
    char pad_00[0x3C];
    int word_3C;
    char pad_40[4];
    s16 value_44;
} BattleActionEffectUnless2100Inner;

typedef struct BattleActionRollThreeStatusEffectsActor {
    u8 pad_00[0x1C];
    u32 flags_1C;
    u8 pad_20[0x20];
    s16 skill_40;
    u8 pad_42[0x04];
    s16 skill_46;
    s16 skill_48;
    u8 pad_4A[0x2A];
    s16 stats_74[6];
    s16 stats_80[1];
    s16 attack_82;
    u8 pad_84[0x14];
    s16 defense_98;
} BattleActionRollThreeStatusEffectsActor;

typedef struct BattleActionRollThreeStatusEffectsResult {
    u8 pad_00[0x44];
    s16 value_44;
    s16 first_46;
    s16 second_48;
    s16 third_4A;
} BattleActionRollThreeStatusEffectsResult;

typedef struct BattleActionStatusRollThenDamage2150Inner {
    char pad_00[0x3C];
    s32 field_3C;
    char pad_40[4];
    s16 field_44;
    s16 field_46;
    s16 field_48;
    s16 field_4A;
} BattleActionStatusRollThenDamage2150Inner;

typedef struct BattleActionLinkedEffectOrDamageState {
    unsigned char pad_00[0x46];
    s16 value;
} BattleActionLinkedEffectOrDamageState;

typedef struct BattleActionStatusRollThenDamage61d0State {
    char pad_00[0x3C];
    s32 position;
    char pad_40[4];
    s16 value;
    s16 pending;
    s16 lower;
    s16 upper;
} BattleActionStatusRollThenDamage61d0State;

typedef struct BattleActionResolvePowerResource {
    u8 pad_00[0x18];
    s16 power_18;
    u8 pad_1A[0x0A];
} BattleActionResolvePowerResource;

typedef struct BattleActionDamageProfile {
    u8 pad_00[0x17];
    s8 element_17;
} BattleActionDamageProfile;

typedef struct BattleActionDamageResult {
    u8 pad_00[0x3C];
    s32 damage_3C;
    u8 pad_40[4];
    s16 value_44;
} BattleActionDamageResult;

typedef struct BattleActionDamageRank {
    u8 pad_00[0x1C];
    s16 bonus_1C;
    u8 pad_1E[4];
} BattleActionDamageRank;

_Static_assert(sizeof(BattleCommandFpFadeTaskWork) == 0x10, "battle_command_fp_fade_fp_start allocates the payload at 0x10 retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandFpFadeTaskArg, work) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleCutPublishModeTaskResource, value_68) == 0x68, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(BattleCutPublishModeTaskPayload, value_04) == 4, "the payload keeps retail layout");
_Static_assert(__builtin_offsetof(BattleCutPublishModeTaskInner, value_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleCommandNomdamageTaskPayload) == 8, "battle_command_nomdamage_fp_start allocates the payload at 8 retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandNomdamageTaskInner, value_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCommandNomdamageTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleCommandFpDamageTaskPayload) == 0x14, "battle_command_fp_damage_fp_start allocates the payload at 0x14 retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandFpDamageTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(Payload) == 8, "battle_command_fp_wait_fp_start allocates the payload at 8 retail bytes");
_Static_assert(__builtin_offsetof(Record, flags_F0) == 0xF0, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(ContextInner, record_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(Task, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleCommandFpFloatTaskPayload) == 0xC, "battle_command_fp_float_fp_start allocates the payload at 0xC retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandFpFloatTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleCutSweepCameraTaskPayload) == 0x18, "battle_command_fp_drop_fp_start allocates the payload at 0x18 retail bytes");
_Static_assert(__builtin_offsetof(BattleCutSweepCameraTaskRecord, value_5C) == 0x5C, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(BattleCutSweepCameraTaskInner, value_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleCutCarryActorTaskPayload) == 0xA4, "battle_command_fp_attack_fp_start allocates the payload at 0xA4 retail bytes");
_Static_assert(__builtin_offsetof(struct CallbackPayload, value_80) == 0x80, "the payload keeps retail layout");
_Static_assert(__builtin_offsetof(struct BattleCommandNomdamageTaskInner, value_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(struct CallbackNode, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(struct BattleCommandSetAng2TaskCallbackPayload, value_80) == 0x80, "the payload keeps retail layout");
_Static_assert(__builtin_offsetof(struct BattleCommandSetAng2TaskCallbackNode, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(struct BattleCommandBoundTaskCallbackPayload, value_80) == 0x80, "the payload keeps retail layout");
_Static_assert(__builtin_offsetof(struct BattleCommandBoundTaskCallbackNode, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(struct BattleCommandSetPosTaskCallbackPayload, values_08) == 0x08, "the payload keeps retail layout");
_Static_assert(__builtin_offsetof(struct BattleCommandSetPosTaskCallbackPayload, value_84) == 0x84, "the payload keeps retail layout");
_Static_assert(__builtin_offsetof(struct BattleCommandSetPosTaskCallbackNode, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleCutCopyTextureEntrySlot, source) == 0x48, "the model reference keeps retail offsets");
_Static_assert(sizeof(BattleCutCopyTextureEntryList) == 0xC, "texture entries are 0xC retail bytes");
_Static_assert(__builtin_offsetof(BattleCutAdvanceAnimationFrameObject, position) == 0x68, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(BattleCutAdvanceAnimationFrameObject, flags) == 0xEC, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(BattleCutAdvanceAnimationFrameInner, object) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCutDrawCharacterPayload, render) == 0x164, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(BattleCutDrawCharacterPayload, matrix) == 0x1FC, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(Container, scale) == 0x34, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(Container, payload) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCutObjectTaskContainer, field_4c) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCutPartnerTaskContainer, field_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleCharacterInstallActionCallbackEntry) == 0x18, "records are 0x18 retail bytes");

extern EnemyMove enemy_moves[];
extern char battle_cut_texture_prefixes[];
extern NameTable battle_cut_character_names;
extern const char battle_cut_message[];
extern BattleActionDamageRank vyse_titles[];
extern void (*effect_character_kind_callbacks[])(void *);
extern void (*battle_action_handlers[])(s16 source, s16 target, s32 kind, s8 mode);
extern BattleCommandRecord battle_command_records[];
extern SkiesTask *battle_piece_tasks[];
extern BattleSlotMotion battle_slots[];
extern BattleSetup battle_setup;
extern s16 battle_slot_characters[];
extern SkiesBattleMember *battle_members[];
extern int skies_easy_battles_holds(int slot);
extern int skies_rule_blue_rogues_power(void); /* src/features/scripting/mod_rules.c */
extern int skies_rule_prophecy_power(void);
extern void *battle_character_tasks[];
extern BattleGlobals battle_state;
extern BattleCutRecord *battle_cut_record;
extern u32 battle_debug_flags;
extern s16 battle_turn_wait_bits;
extern s16 battle_slot_wait_bits;
extern BattleParty *party_spirit;
extern void *battle_debug_root;
extern void *battle_resource_registry;
extern void *task_layer4;
extern const char battle_character_load_records_from_registry_format[];
extern const char battle_registry_name_suffix[];
extern const char battle_cupil_models_register_format[];
extern char battle_cupil_name;

extern f64 __fabs(f64 value);
extern void battle_match_dispatch_entry_table(const BattleCutObjectTaskArg* owner, void* entries);
extern s16 battle_match_dispatch_temporary_selectors(BattleCutPartnerTaskObject *object, s32 kind, s32 flag, void *data);
extern void battle_match_set_group_filter(u16 mode);
extern s32 battle_resource_register_id(void *entries, s32 key, s32 payload);
extern void battle_resource_attach_dispatch_pair(void *value, BattleStdRecord *record);
extern short battle_roll_scaled_amount(s32 angle, int mode, SkiesBattleMember *source, SkiesBattleMember *target);
extern int battle_party_slot_record_value_1c(int value);
extern s32 battle_roll_success_scaled(int attack, int defense, int skill, int element);
extern s32 battle_randomised_threshold_check(int strength, int defense, int resistance, int threshold);
extern s8 battle_mode_result_code(void);
extern s32 battle_object_test_state_bit21(u8 index);
extern s16 battle_object_mode_from_status_bits(BattleState *record);
extern s16 battle_texture_find_by_prefix(BattleCutCopyTextureEntryHandle* handle, char* text);
extern f32 battle_character_height_above_position(u8 index, f32 *position);
extern void battle_object_table_float_pair(BattleCutPartnerTaskObject *object, f32 *first, f32 *second);
extern void battle_character_seed_motion_scalars(BattleCutPartnerTaskObject *object);
extern void battle_character_draw_shadow_pass(SkiesTask *object, BattleCutDrawCharacterPayload *payload, Container *container);
extern int battle_character_push_draw_context(RenderState *);
extern void battle_character_pop_draw_context(void);
extern s32 battle_actor_state_allows_mode(SkiesTask *source);
extern void battle_character_finish_history_entry(BattleState *record);
extern void battle_character_last_node_position(void *object, f32 *out);
extern s16 battle_record_find_entry_30032(BattleCutLeadTaskObject *object, void *data);
extern void *battle_character_resolve_partner(SkiesTask *source);
extern void battle_character_copy_rotation(void *output, s8 index_wide);
extern void battle_character_local_position_to_world(void *output, s8 index_wide);
extern s8 battle_actor_move_finished(BattleCutLeadTaskObject *object);
extern void battle_actor_start_motion(BattleCutPartnerTaskObject *object, s16 slot);
extern s8 battle_actor_choose_record_for_motion(BattleCutPartnerTaskObject *object, s32 kind, s16 *slot, s32 value);
extern s32 battle_character_face_character(u8 index, u8 action);
extern s32 battle_scene_node_transfer_to_target(BattleCutLeadTaskObject *other, BattleCutLeadTaskObject *object);
extern s16 battle_record_table_first_type0(BattleEffectCharacterCreateRecord *records);
extern s32 battle_actor_id_is_current(s32 id);
extern void battle_actor_substitute_action(s16 *type, s16 *alternate, SkiesTask *source);
extern void battle_object_prepare_update(void *owner, s16 anim_a, s16 anim_b, s32 flags);
extern void battle_character_remove_from_registry(void *task);
extern SkiesTask *battle_character_find_by_id_or_first(s8 index);
extern s16 battle_slot_capability_code(BattleState *record);
extern void battle_wait_fallback_hook_empty(void);
extern void battle_model_dispatch_op1(void *resource, int mode);
extern void battle_model_dispatch_op2(void *resource, void *primary, int mode, float position);
extern void battle_model_dispatch_op2_scalar(void *resource, void *primary, float position, int mode);
extern void battle_model_dispatch_op2_scalar_alt(void *resource, void *primary, float position, int mode);
extern void battle_model_dispatch_op3_scalar(void *resource, void *primary, void *secondary, float position, int mode);
extern void battle_model_dispatch_op3_scalar_alt(void *resource, void *primary, void *secondary, float position, int mode);
extern void battle_resource_load_character_table(char *name, void *out);
extern void battle_parse_save_command_name(const char *name, s32 *result);
extern void matrix_translate_then_rotate(void *matrix, f32 *position, s32 *rotation, s32 mode);
extern void battle_string_strip_extension(char *string);
extern s32 float_step_toward_limit(f32 *current, f32 limit, f32 delta);
extern void vec3_scaled_gap_reduce(f32 *first, f32 *second, f32 *output);
extern void battle_vector_copy_words(Rotation *,Rotation *);
extern void battle_point_rotate_degrees(Vec3f *input, f32 *output, s32 *rotation);
extern int arena_allocate_filled(void **out, s32 size, u8 value_wide);
extern s32 battle_resources_ready(void);
extern void *battle_record_table_find_named_payload(const char *path);
extern s32 battle_registry_resources_loaded(void);
extern void battle_registry_register_name(void *entries, const char *name, s32 owner);
extern int battle_resource_has_single_reference(BattleResourceNode *node);
extern s32 battle_heading_to_point(void *object, f32 x, f32 y);
extern void battle_vector_copy(f32 *src, f32 *dst);
extern f32 battle_distance_3d(Vec3f *a, Vec3f *b);
extern void ninja_records_allocate_from_object(void *source, void **records);
extern BattleResourceNode *battle_model_reference_fill(void *path, const char *suffix, BattleModelRef *buffer, s16 id, u8 mode);
extern s32 battle_actor_pending_bit31_done(BattleCutPartnerTaskObject *object);
extern void battle_character_restart_looping_motion(SkiesTask *object);
extern int battle_character_start_action_motion(SkiesTask *context, int action, int slot);
extern void battle_member_init_enemy(SkiesBattleMember *record, void *config);
extern void *battle_enemy_config_lookup(u8 index);
extern s32 battle_slot_is_able(int index);
extern void battle_stage_node_create_kind5(s16* task);
extern void battle_stage_node_create_kind4(s16* task);
extern void battle_stage_lights_start_from_record(s16* task);
extern void battle_stage_load_entry_records(s16* header);
extern void battle_board_restore_footprint(int index);
extern void battle_board_place_ship_randomly(s32 slot);
extern void battle_board_create_grid_piece(s16 slot);
extern void debug_error_screen_stub(const char *message, const char *detail, const char *source, const char *fallback);
extern void arena_free_list0_clone(void *matrix);
extern void *arena_allocate_tracked(u32 size);
extern s8 party_work_out_vyse_title(void);
extern s32 flags_count_set_of_22(void);
extern BattleEffectCharacterCreateObject *task_set_task(void *pool, void (*callback)(void *));
extern int fn_8025CB24(char *destination, const char *format, ...);
extern s32 fn_8025EF88(const char *arg0, const char *arg1);
extern char *fn_8025F0B0(char *destination, const char *source);
extern char *fn_8025F120(char *destination, const char *source);
extern double fn_8026216C(double value);
extern f64 fn_80262990(double value);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern f32 angle_sine_16bit(s32 phase);
extern void render_matrix_multiply(void *matrix_stack, void *matrix);
extern void render_matrix_rotate_zyx(void *matrix, s32 x, s32 y, s32 z);
extern void render_matrix_rotate_y(void *matrix_stack, int angle);
extern void render_matrix_rotate_z(void *matrix_stack, int angle);
extern void render_matrix_scale(void *matrix_stack, float x, float y, float z);
extern void render_matrix_translate(void *matrix, f32 x, f32 y, f32 z);
extern int render_matrix_pop(void);
extern int render_matrix_push(void);
extern int render_texture_select_list(void *);
extern void simple_light2_set_gains(f32 x, f32 y);
extern void *memcpy(void *dst, const void *src, u32 size);

void battle_command_fp_fade_task(BattleCommandFpFadeTaskArg *task);
void battle_command_task_shared_countdown(BattleCommandTaskSharedCountdownTask *task);
void battle_cut_publish_mode_task(BattleCutPublishModeTaskTask *task);
void battle_command_nomdamage_task(BattleCommandNomdamageTaskTask *task);
void battle_command_fp_damage_task(BattleCommandFpDamageTaskTask *task);
void battle_command_fp_wait_task(Task *task);
void battle_command_fp_float_task(BattleCommandFpFloatTaskTask *task);
void battle_cut_sweep_camera_task(BattleCutSweepCameraTaskNode *node);
void battle_cut_carry_actor_task(BattleCutCarryActorTaskNode *node);
void battle_command_pub_ang_task(CallbackNode *node);
void battle_command_init_pos_task(BattleCommandInitPosTaskCallbackNode *node);
void battle_command_set_ang2_task(BattleCommandSetAng2TaskCallbackNode *node);
void battle_command_set_ang1_task(BattleCommandSetAng2TaskCallbackNode *node);
void battle_command_bound_task(BattleCommandBoundTaskCallbackNode *node);
void battle_command_set_pos_task(BattleCommandSetPosTaskCallbackNode *node);
int battle_main_always_ready(void);
void battle_cut_camera_sync_yaw(SkiesTask *node, SkiesTask *source);
void battle_target_classify_record_flags(void);
void battle_cut_copy_texture_entry(int entry_index_wide);
void battle_cut_advance_animation_frame(SkiesTask* task, int index_wide);
void battle_cut_draw_character(SkiesTask *object, int index_wide);
void battle_cut_object_task(const BattleCutObjectTaskArg* task);
void battle_cut_partner_task(BattleCutPartnerTaskObject *object);
void battle_cut_lead_task(BattleCutLeadTaskObject *object);
s32 battle_character_install_action_callback(BattleObject *outer, int type_wide, int alternate_wide, int probe_only_wide);
s32 battle_cut_pick_next_action(SkiesTask *source);
void battle_cut_character_task(Fn6782CArg *task);
void battle_effect_character_create(BattleEffectCharacterCreateContext *context);
void battle_record_dispatch_key_pair(s16* record);
void battle_character_load_records_from_registry(s8 *path, const char *suffix);
s16 battle_cupil_models_register(SkiesTask *owner, s32 index);
int battle_target_is_special_model(int target);
void battle_cupil_model_name(char *name);
int battle_cupil_model_index(int object_index_wide);
s32 battle_action_dispatch(int source_wide, int target_wide, s32 kind, int mode_wide);
s32 battle_action_validate_target(int source_wide, int target_wide);
void battle_action_timed_result_500(int unused0, int raw_index, int unused2, int unused3_wide);
void battle_action_effect_with_weapon_level(int entry_wide, int index_wide, int mode, int value_wide);
void battle_action_result_set_effect(void* context, int index_wide, void* unused, int value_wide);
void battle_action_handler_mode_2a(int source, int index_wide, int kind, int value_wide);
void battle_action_handler_mode_27(int source, int index_wide, int kind, int value_wide);
void battle_action_handler_mode_49(s32 source, int index_wide, s32 kind, s32 mode);
void battle_action_handler_mode_48(s32 source, int index_wide, s32 kind, s32 mode);
void battle_action_handler_mode_47(s32 source, int index_wide, s32 kind, s32 mode);
void battle_action_status_roll_then_damage_6950(s32 source, int index_wide, s32 kind, s32 mode);
void battle_action_handler_mode_45(s32 source, int index_wide, s32 kind, s32 mode);
void battle_action_handler_mode_44(s32 source, int index_wide, s32 kind, s32 mode);
void battle_action_summon_and_dismiss_others(int source_wide, int target_wide, int kind, int value_wide);
void battle_action_hold_target(int slot_wide, int index_wide, int unused2, int value_wide);
void battle_action_roll_then_source_all_hp(s32 index, int other_index_wide, s32 kind, s32 value);
void battle_action_damage_then_source_all_hp(int index_wide, void *target, void *kind);
void battle_action_full_restore_amounts(int unused0, int index_wide, int unused2, int value_wide);
void battle_action_item_parameters(int source_wide, int target_wide, s32 kind, int mode_wide);
void battle_action_byte_gap_amount(int unused0, int index_wide, int unused2, int value_wide);
void battle_action_publish_power(int source_wide, int target_wide, s32 kind, int flag_wide, int value_wide);
void battle_summon_enemy(int source_wide, int target_wide, s32 unused, int flag_wide);
int battle_enemy_slot_fallen(int slot); /* board_ai.c (fork) */
int battle_board_place_at_home(int slot); /* battle_access.c (fork) */
void battle_action_damage_on_roll_bits(s32 source, int index_wide, s32 kind);
void battle_action_damage_value_0(void* object, int first, int second);
void battle_action_status_roll(int source_wide, int target_wide, s32 kind, int value_wide);
void battle_action_restore_all_hp(int unused0, int index_wide, int unused2, int value_wide);
void battle_action_rolled_result_both(int source_wide, int target_wide, int unused2, int value_wide);
void battle_action_lookup_amount_doubled(int lookup_wide, int index_wide, int unused2, int value_wide);
void battle_action_effect_unless_6100(int source, int index_wide, int kind, int value_wide);
void battle_action_restore_all_spirit(int unused0, int index_wide, int unused2, int value_wide);
void battle_action_power_lookup_kind4(int source_wide, int target_wide, s32 kind, int mode_wide);
void battle_action_power_lookup(int source_wide, int target_wide, s32 kind, int mode_wide);
void battle_action_effect_1e_or_status_roll(u32 source, int index_wide, u32 kind, int code_wide);
void battle_action_revive_full_hp(int unused0, int index_wide, int unused2, int value_wide);
void battle_action_revive_roll_half_hp(int source, int index_wide, int kind, int value_wide);
void battle_action_effect_codes_from_12(int source_slot, int index_wide, int kind, int value_wide);
void battle_action_damage_with_pending_effect(int source, int index_wide, int kind, int value_wide);
void battle_action_effect_unless_2100(int source, int index_wide, int kind, int value_wide);
void battle_action_roll_three_status_effects(int source_wide, int target_wide, s32 kind, int flag_wide);
void battle_action_status_roll_unless_7150(void *context, int index_wide, void *kind, void *mode);
void battle_action_status_roll_unless_6350(void *context, int index_wide, void *kind, void *mode);
void battle_action_status_roll_link_value_a( int sourceIndex, int index_wide, int kind, int value_wide);
void battle_action_status_roll_link_value_b( int sourceIndex, int index_wide, int kind, int value_wide);
void battle_action_status_roll_link_value_c( int sourceIndex, int index_wide, int kind, int value_wide);
void battle_action_status_roll_then_damage_2150(s32 source, int index_wide, s32 kind, s32 mode);
void battle_action_status_roll_unless_2150(void *context, int index_wide, void *kind, void *mode);
void battle_action_linked_effect_or_damage(s32 source_slot, int index_wide, s32 kind, int value_wide);
void battle_action_run_and_flag_hit(void *context, int index_wide, void *kind, void *mode);
void battle_action_status_roll_then_damage_61d0(s32 source, int index_wide, s32 kind, s32 value);
void battle_action_status_roll_unless_61d0(void *context, int index_wide, void *kind, void *mode);
void battle_action_restore_all_hp_twin(int unused0, int index_wide, int unused2, int value_wide);
void battle_action_resolve_power(int source_wide, int target_wide, s32 kind, int flag_wide);
void battle_action_damage(int source_wide, int target_wide, s32 kind, int value_wide);
void battle_action_set_status_1(void* context, int index_wide);
void battle_action_handler_noop(void);

/* --- 0x80061FCC: per-frame handler of the "FP FADE(FP --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the command payload (allocated 0x10 retail bytes by battle_command_fp_fade_fp_start)
 * keeps retail layout, so its params word (+0x04, the resource entry's payload) is
 * a guest address and the step and timer follow at +0x08 and +0x0C.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Without a cut record (battle_cut_record) ends at once. State 0 flags the cut actor
 * (battle_character_find_by_id_or_first of the record's +0x94 index) with 0x80000000 for mode 0, sets the
 * fade step from the params' duration and waits (states 1, 2: the params' timer,
 * cut short by input flag 0x80 without 0x10); state 3 fades the record's +0x6C
 * toward -1 (mode 0) or 0 (otherwise); state 4 clears the actor's flag for mode 1.
 * The task ends by decrementing the pending count at battle_state + 0x1C4.
 */

void battle_command_fp_fade_task(BattleCommandFpFadeTaskArg *task) {
    BattleCommandFpFadeTaskWork *work;
    BattleCommandFpFadeTaskAction *action;
    BattleState *flags;

    if ((*(BattleCutRecord * *)&battle_cut_record) == 0) {
        task->state = 0xFA;
    } else {
        work = task->work;
        action = (BattleCommandFpFadeTaskAction *)HOST(work->action);
        flags = ((BattleObject *)TASK_SLOT0(battle_character_find_by_id_or_first((s8)(*(BattleCutRecord * *)&battle_cut_record)->index_92)))->state;
    }

    switch (task->state) {
        case 0:
            switch (action->mode) {
            case 0:
                flags->flags_F0 |= 0x80000000;
                break;
            default:
                goto after_high_flag;
            }
after_high_flag:

            if (action->duration > 0) {
                work->step = 1.0f / (f32)action->duration;
            } else {
                work->step = 1.0f;
            }

            if (action->timer_limit != 0) {
                work->timer = 0;
                task->state = 1;
            } else {
                work->timer = 0;
                task->state = 3;
            }
            break;

        case 1:
            if ((battle_state.command_flags & 0x80) && !(battle_state.command_flags & 0x10)) {
                if (action->timer_limit > work->timer + 30) {
                    work->timer = 30;
                    task->state = 2;
                }
            }

            if (work->timer >= action->timer_limit - 1) {
                work->timer = 0;
                task->state = 3;
            }
            work->timer++;
            break;

        case 2:
            work->timer--;
            if (work->timer == 0) {
                task->state = 3;
            }
            break;

        case 3:
            if (action->mode == 0) {
                f32 step = work->step;
                f32 current = (*(BattleCutRecord * *)&battle_cut_record)->fade_6C;
                f32 limit = -1.0f;
                f32 value = current - step;
                (*(BattleCutRecord * *)&battle_cut_record)->fade_6C = value;
                if ((*(BattleCutRecord * *)&battle_cut_record)->fade_6C <= limit) {
                    (*(BattleCutRecord * *)&battle_cut_record)->fade_6C = limit;
                }
            } else {
                f32 step = work->step;
                f32 current = (*(BattleCutRecord * *)&battle_cut_record)->fade_6C;
                f32 limit = 0.0f;
                f32 value = current + step;
                (*(BattleCutRecord * *)&battle_cut_record)->fade_6C = value;
                if ((*(BattleCutRecord * *)&battle_cut_record)->fade_6C >= limit) {
                    (*(BattleCutRecord * *)&battle_cut_record)->fade_6C = limit;
                }
            }

            if (work->timer >= action->duration) {
                task->state = 4;
            }
            work->timer++;
            break;

        case 4:
            if (action->mode == 1) {
                flags->flags_F0 = flags->flags_F0 << 1 >> 1;
            }
            task->state = 0xFA;
            /* fallthrough */
        case 0xFA:
            task->flags |= 0x40;
            battle_state.pending_command_tasks--;
            break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8006228C: command task: count a shared value down to zero --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * battle_command_task_shared_countdown: command task: count a shared value down to zero.
 *
 * Game: state 0 and 1 take 10 a frame from the float at +0x28 of the shared state until it reaches
 *   0, then states 2 and 3 finish and flag the task.
 * In: the task.
 * Out: none.
 * Side effects: writes the shared state and the task.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_command_task_shared_countdown(BattleCommandTaskSharedCountdownTask *task)
{
    switch (task->state_19) {
    case 0:
        task->state_19 = 1;
        /* fall through */
    case 1:
        (*(BattleCutRecord * *)&battle_cut_record)->target.y -= 10.0f;
        if ((*(BattleCutRecord * *)&battle_cut_record)->target.y <= 0.0f) {
            (*(BattleCutRecord * *)&battle_cut_record)->target.y = 0.0f;
            task->state_19 = 3;
        }
        break;
    case 2:
        task->state_19 = 3;
        break;
    case 3:
        task->flags_18 |= 0x40;
        break;
    default:
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80062318: per-frame handler of a camera-cut command task: publishes the cut mode while the actor keeps its action --- */

/*
 * Departure from the decomp: the
 * command payload (allocated 0x14 retail bytes by battle_command_mot_play_fp_start) keeps retail layout,
 * so its owner task word (+0x00) is a guest address and the cut values follow at
 * +0x04. The owner's 0x29C battle state keeps retail layout: its animation record
 * (+0x5C) is a guest address, which the host view would move to +0x60 along with
 * the frame value at +0x68.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 publishes the cut mode and its two values in the cut record battle_cut_record
 * (+0x88..+0x8C) and sets the owner's animation frame: the animation's last frame
 * (mode 2) or the given frame (mode 3). When the owner's action changes it clears
 * the mode (state 2) and kills the task (state 3).
 */

void battle_cut_publish_mode_task(BattleCutPublishModeTaskTask *task)
{
    BattleCutPublishModeTaskPayload *payload = task->payload_24;
    BattleCutPublishModeTaskResource *resource = ((BattleCutPublishModeTaskInner *)TASK_SLOT0((SkiesTask *)HOST(payload->context_00)))->value_4C;

    if (task->state_19 != 3 && resource->value_06 != payload->value_04) {
        task->state_19 = 2;
    }

    switch (task->state_19) {
    case 0:
        task->state_19 = 1;
        battle_cut_record->phase_88 = payload->value_06;
        battle_cut_record->lower = payload->value_08;
        battle_cut_record->upper = payload->value_0A;

        switch (payload->value_06) {
        case 2:
            resource->value_68 = (f32)((BattleCutPublishModeTaskValue *)HOST(resource->value_5C))->value_04 - 1.0f;
            break;
        case 3:
            resource->value_68 = (f32)payload->value_08;
            break;
        }
        break;
    case 2:
        battle_cut_record->phase_88 = 0;
        task->state_19 = 3;
        break;
    case 3:
        task->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x80062444: per-frame handler of the "NOMDAMAGE(FP --- */

/*
 * Departure from the decomp: the command payload (allocated 8 retail bytes by battle_command_nomdamage_fp_start)
 * keeps retail layout, so its owner task word (+0x00) is a guest address and the
 * action id follows at +0x04.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Ends the task (state 2) once the owner's action (+0x06 of its state) differs from
 * the payload's. State 0 starts action 0x20 on the owner (battle_character_start_action_motion) and sets cut
 * mode 1, step 0, length 0xF in the cut record battle_cut_record; states 2 and 3 kill
 * the task.
 */

void battle_command_nomdamage_task(BattleCommandNomdamageTaskTask *task)
{
    BattleCommandNomdamageTaskPayload *payload = task->payload_24;

    if (((BattleCommandNomdamageTaskInner *)TASK_SLOT0((SkiesTask *)HOST(payload->context_00)))->value_4C->value_06 != payload->value_04) {
        task->state_19 = 2;
    }

    switch (task->state_19) {
    case 0:
        task->state_19 = 1;
        battle_character_start_action_motion(HOST(payload->context_00), 0x20, -1);
        battle_cut_record->phase_88 = 1;
        battle_cut_record->lower = 0;
        battle_cut_record->upper = 0xF;
        break;
    case 2:
    case 3:
        task->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x800624FC: per-frame handler of the "FP DAMAGE(FP --- */

/*
 * Departure from the decomp: the command payload (allocated 0x14 retail bytes by battle_command_fp_damage_fp_start)
 * keeps retail layout, so its owner task word (+0x00) is a guest address and the
 * steps and frame counts follow at +0x04.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 computes a falling and a rising step from the cut record's span (+0x18 +
 * +0x0C) over the payload's frame counts. State 1 lowers the cut record's +0x20
 * until it reaches -(+0x0C), then starts action 0xF on the owner (battle_character_start_action_motion);
 * state 2 raises it back to +0x18; then the task ends.
 */

void battle_command_fp_damage_task(BattleCommandFpDamageTaskTask *task)
{
    BattleCommandFpDamageTaskPayload *payload = task->payload_24;
    void *context = HOST(payload->context_00);

    switch (task->state_19) {
    case 0:
        task->state_19 = 1;
        payload->value_04 = ((*(BattleCutRecord * *)&battle_cut_record)->value_18 + (*(BattleCutRecord * *)&battle_cut_record)->rotation.y) /
            (f32)payload->value_0E;
        payload->value_08 = ((*(BattleCutRecord * *)&battle_cut_record)->value_18 + (*(BattleCutRecord * *)&battle_cut_record)->rotation.y) /
            (f32)(payload->value_10 - payload->value_0E);
    case 1:
        (*(BattleCutRecord * *)&battle_cut_record)->height -= payload->value_04;
        if ((*(BattleCutRecord * *)&battle_cut_record)->height + (*(BattleCutRecord * *)&battle_cut_record)->rotation.y <= 0.0f) {
            (*(BattleCutRecord * *)&battle_cut_record)->height = -(*(BattleCutRecord * *)&battle_cut_record)->rotation.y;
            task->state_19 = 2;
            battle_character_start_action_motion(context, 0xF, -1);
        }
        break;
    case 2:
        (*(BattleCutRecord * *)&battle_cut_record)->height += payload->value_08;
        if ((*(BattleCutRecord * *)&battle_cut_record)->height >= (*(BattleCutRecord * *)&battle_cut_record)->value_18) {
            (*(BattleCutRecord * *)&battle_cut_record)->height = (*(BattleCutRecord * *)&battle_cut_record)->value_18;
            task->state_19 = 3;
        }
        break;
    case 3:
        task->state_19 = 4;
        break;
    case 4:
        task->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x80062674: per-frame handler of the "FP WAIT(FP --- */

/*
 * Departure from the decomp: the command payload (allocated 8 retail bytes by battle_command_fp_wait_fp_start)
 * keeps retail layout, so its owner task word (+0x00) is a guest address and the
 * two modes follow at +0x04 and +0x06.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Runs the cut camera's idle motion for the owner while the cut mode (battle_cut_record
 * +0x8E) holds: it starts the mode's owner action (battle_character_start_action_motion 0x1D or 2), sways or
 * zooms the camera values (+0x0C, +0x10, +0x28, +0x40, +0x44, phase +0x60) per
 * mode, restarts when the mode changes, and eases everything back before ending
 * when the owner's action (+0x06 of its state) leaves the payload's or turns to a
 * down action (0x0B..0x0D, 0x20; 0x1A..0x1C also set flag 0x80000000 of the owner's
 * +0xF0).
 */

void battle_command_fp_wait_task(Task *task)
{
    Payload *payload = task->payload_24;
    SkiesTask *context = (SkiesTask *)HOST(payload->context_00);
    Record *record = ((ContextInner *)TASK_SLOT0(context))->record_4C;
    s32 done;
    u32 flags;

    switch (payload->previous_mode_06) {
    case 3:
        switch (record->mode_06) {
        case 0x1A:
        case 0x1B:
        case 0x1C:
            (*(BattleCutRecord * *)&battle_cut_record)->flags_7C &= 0xBFFFFFFF;
            record->flags_F0 |= 0x80000000;
            (*(BattleCutRecord * *)&battle_cut_record)->phase_88 = 0;
            (*(BattleCutRecord * *)&battle_cut_record)->flags_7C &= 0xF7FFFFFF;
            task->state_19 = 6;
            break;
        default:
            if ((*(BattleCutRecord * *)&battle_cut_record)->command_8E != payload->previous_mode_06) {
                (*(BattleCutRecord * *)&battle_cut_record)->flags_7C &= 0xBFFFFFFF;
                if (record->mode_06 != payload->desired_mode_04 &&
                    task->state_19 != 6) {
                    task->state_19 = 5;
                } else {
                    task->state_19 = 0;
                    (*(BattleCutRecord * *)&battle_cut_record)->phase_88 = 0;
                }
            }
            break;
        }
        break;
    default:
        switch (record->mode_06) {
        case 0x0B:
        case 0x0C:
        case 0x0D:
        case 0x20:
            (*(BattleCutRecord * *)&battle_cut_record)->phase = 0;
            (*(BattleCutRecord * *)&battle_cut_record)->rotation.y = 0.0f;
            (*(BattleCutRecord * *)&battle_cut_record)->rotation.z = 0.0f;
            (*(BattleCutRecord * *)&battle_cut_record)->rate[2] = 0.0f;
            (*(BattleCutRecord * *)&battle_cut_record)->rate[1] = 0.0f;
            (*(BattleCutRecord * *)&battle_cut_record)->phase_88 = 0;
            (*(BattleCutRecord * *)&battle_cut_record)->flags_7C &= 0xF7FFFFFF;
            task->state_19 = 6;
            break;
        case 0x1A:
        case 0x1B:
        case 0x1C:
            record->flags_F0 |= 0x80000000;
            (*(BattleCutRecord * *)&battle_cut_record)->phase_88 = 0;
            (*(BattleCutRecord * *)&battle_cut_record)->flags_7C &= 0xF7FFFFFF;
            task->state_19 = 6;
            break;
        default:
            if (record->mode_06 != payload->desired_mode_04 &&
                task->state_19 != 6) {
                task->state_19 = 5;
            }
            break;
        }
        break;
    }

    switch (task->state_19) {
    case 1:
        task->state_19 = 0;
        (*(BattleCutRecord * *)&battle_cut_record)->rotation.y = 0.0f;
        (*(BattleCutRecord * *)&battle_cut_record)->rate[2] = 0.0f;
        (*(BattleCutRecord * *)&battle_cut_record)->rate[1] = 0.0f;
        (*(BattleCutRecord * *)&battle_cut_record)->phase_88 = 0;
        (*(BattleCutRecord * *)&battle_cut_record)->flags_7C &= 0xF7FFFFFF;
        break;

    case 2:
        switch ((*(BattleCutRecord * *)&battle_cut_record)->command_8E) {
        case 4:
            done = 0;
            (*(BattleCutRecord * *)&battle_cut_record)->rotation.y -= 0.2f;
            if ((*(BattleCutRecord * *)&battle_cut_record)->rotation.y <= -3.2f) {
                (*(BattleCutRecord * *)&battle_cut_record)->rotation.y = -3.2f;
                done = 1;
            }
            (*(BattleCutRecord * *)&battle_cut_record)->rotation.z += 0.2f;
            if ((*(BattleCutRecord * *)&battle_cut_record)->rotation.z >= 3.2f) {
                (*(BattleCutRecord * *)&battle_cut_record)->rotation.z = 3.2f;
                done++;
            }
            (*(BattleCutRecord * *)&battle_cut_record)->target.y -= 10.0f;
            if ((*(BattleCutRecord * *)&battle_cut_record)->target.y <= 0.0f) {
                (*(BattleCutRecord * *)&battle_cut_record)->target.y = 0.0f;
                done++;
            }
            if (done == 3) {
                task->state_19 = 3;
            }
            break;
        default:
            task->state_19 = 4;
            break;
        }
        break;

    case 3:
        switch ((*(BattleCutRecord * *)&battle_cut_record)->command_8E) {
        case 4:
            (*(BattleCutRecord * *)&battle_cut_record)->rotation.x = 4.0f;
            (*(BattleCutRecord * *)&battle_cut_record)->rate[1] -= 10.0f;
            if ((*(BattleCutRecord * *)&battle_cut_record)->rate[1] <= -90.0f) {
                (*(BattleCutRecord * *)&battle_cut_record)->rate[1] = -90.0f;
                battle_character_start_action_motion(context, 0x1D, (*(BattleCutRecord * *)&battle_cut_record)->command_8E);
                task->state_19 = 3;
            }
            break;
        default:
            task->state_19 = 4;
            break;
        }
        break;

    case 0:
        (*(BattleCutRecord * *)&battle_cut_record)->phase_88 = 0;
        (*(BattleCutRecord * *)&battle_cut_record)->rotation.y = 0.0f;
        payload->previous_mode_06 = (*(BattleCutRecord * *)&battle_cut_record)->command_8E;

        switch ((*(BattleCutRecord * *)&battle_cut_record)->command_8E) {
        case 4:
            task->state_19 = 2;
            battle_character_start_action_motion(context, 2, -1);
            break;
        case -1:
            task->state_19 = 4;
            battle_character_start_action_motion(context, 2, -1);
            break;
        case 3:
            flags = (*(BattleCutRecord * *)&battle_cut_record)->flags_7C;
            (*(BattleCutRecord * *)&battle_cut_record)->flags_7C = flags | 0x40000000U;
            (*(BattleCutRecord * *)&battle_cut_record)->phase_88 = 4;
        case 1:
        case 7:
            flags = (*(BattleCutRecord * *)&battle_cut_record)->flags_7C;
            (*(BattleCutRecord * *)&battle_cut_record)->flags_7C = flags | 0x08000000U;
        default:
            battle_character_start_action_motion(context, 0x1D, (*(BattleCutRecord * *)&battle_cut_record)->command_8E);
            task->state_19 = 4;
            break;
        }

        /* fall through */
    case 4:
        if ((*(BattleCutRecord * *)&battle_cut_record)->command_8E != payload->previous_mode_06) {
            task->state_19 = 1;
        }
        switch ((*(BattleCutRecord * *)&battle_cut_record)->command_8E) {
        case -1:
        case 6:
            (*(BattleCutRecord * *)&battle_cut_record)->target.y -= 5.0f;
            while ((*(BattleCutRecord * *)&battle_cut_record)->target.y < 0.0f) {
                (*(BattleCutRecord * *)&battle_cut_record)->target.y += 360.0f;
            }
            (*(BattleCutRecord * *)&battle_cut_record)->rotation.y =
                0.5f * angle_sine_16bit((s32)(*(BattleCutRecord * *)&battle_cut_record)->phase);
            (*(BattleCutRecord * *)&battle_cut_record)->phase += 0x5B0;
            break;
        case 1:
        case 7:
            (*(BattleCutRecord * *)&battle_cut_record)->target.y -= 2.5f;
            while ((*(BattleCutRecord * *)&battle_cut_record)->target.y < 0.0f) {
                (*(BattleCutRecord * *)&battle_cut_record)->target.y += 360.0f;
            }
            (*(BattleCutRecord * *)&battle_cut_record)->rotation.y =
                2.0f * angle_sine_16bit((s32)(*(BattleCutRecord * *)&battle_cut_record)->phase);
            (*(BattleCutRecord * *)&battle_cut_record)->phase += 0x2D8;
            (*(BattleCutRecord * *)&battle_cut_record)->rate[2] -= 2.0f;
            if ((*(BattleCutRecord * *)&battle_cut_record)->rate[2] < 0.0f) {
                (*(BattleCutRecord * *)&battle_cut_record)->rate[2] += 360.0f;
            }
            break;
        case 3:
            break;
        }
        break;

    case 5:
        switch (payload->previous_mode_06) {
        case 3:
            (*(BattleCutRecord * *)&battle_cut_record)->phase_88 = 0;
            task->state_19 = 6;
            break;
        case 1:
        case 7:
            done = 0;
            if (0.0f == (*(BattleCutRecord * *)&battle_cut_record)->rotation.y ||
                record->mode_06 == 0x0C) {
                done = 1;
            } else if ((*(BattleCutRecord * *)&battle_cut_record)->rotation.y > 0.0f) {
                (*(BattleCutRecord * *)&battle_cut_record)->rotation.y =
                    2.0f * angle_sine_16bit((s32)(*(BattleCutRecord * *)&battle_cut_record)->phase);
                (*(BattleCutRecord * *)&battle_cut_record)->phase += 0x71C;
                if ((*(BattleCutRecord * *)&battle_cut_record)->rotation.y <= 0.0f) {
                    (*(BattleCutRecord * *)&battle_cut_record)->phase = 0;
                    (*(BattleCutRecord * *)&battle_cut_record)->rotation.y = 0.0f;
                    done = 1;
                }
            } else {
                (*(BattleCutRecord * *)&battle_cut_record)->rotation.y =
                    2.0f * angle_sine_16bit((s32)(*(BattleCutRecord * *)&battle_cut_record)->phase);
                (*(BattleCutRecord * *)&battle_cut_record)->phase += 0x71C;
                if ((*(BattleCutRecord * *)&battle_cut_record)->rotation.y >= 0.0f) {
                    (*(BattleCutRecord * *)&battle_cut_record)->phase = 0;
                    (*(BattleCutRecord * *)&battle_cut_record)->rotation.y = 0.0f;
                    done = 1;
                }
            }
            if ((*(BattleCutRecord * *)&battle_cut_record)->rate[2] <= 0.0f) {
                (*(BattleCutRecord * *)&battle_cut_record)->rate[2] = 0.0f;
                done++;
            } else {
                (*(BattleCutRecord * *)&battle_cut_record)->rate[2] -= 10.0f;
            }
            if (done == 2) {
                (*(BattleCutRecord * *)&battle_cut_record)->phase_88 = 0;
                (*(BattleCutRecord * *)&battle_cut_record)->flags_7C &= 0xF7FFFFFF;
                task->state_19 = 6;
            }
            break;
        case 4:
            if (record->mode_06 == 0x0C) {
                (*(BattleCutRecord * *)&battle_cut_record)->phase_88 = 0;
                task->state_19 = 6;
            } else {
                done = 0;
                (*(BattleCutRecord * *)&battle_cut_record)->rotation.y += 0.2f;
                if ((*(BattleCutRecord * *)&battle_cut_record)->rotation.y >= 0.0f) {
                    (*(BattleCutRecord * *)&battle_cut_record)->rotation.y = 0.0f;
                    done = 1;
                }
                (*(BattleCutRecord * *)&battle_cut_record)->rotation.z -= 0.2f;
                if ((*(BattleCutRecord * *)&battle_cut_record)->rotation.z <= 0.0f) {
                    (*(BattleCutRecord * *)&battle_cut_record)->rotation.z = 0.0f;
                    done++;
                }
                (*(BattleCutRecord * *)&battle_cut_record)->rate[1] += 10.0f;
                if ((*(BattleCutRecord * *)&battle_cut_record)->rate[1] >= 0.0f) {
                    (*(BattleCutRecord * *)&battle_cut_record)->rate[1] = 0.0f;
                    done++;
                }
                if (done == 3) {
                    task->state_19 = 6;
                    (*(BattleCutRecord * *)&battle_cut_record)->phase_88 = 0;
                }
            }
            break;
        default:
            (*(BattleCutRecord * *)&battle_cut_record)->phase_88 = 0;
            task->state_19 = 6;
            break;
        }
        break;

    case 6:
        task->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x80062E94: per-frame handler of the "FP FLOAT(FP --- */

/*
 * Departure from the decomp: the command payload (allocated 0xC retail bytes by battle_command_fp_float_fp_start)
 * keeps retail layout, so its owner task word (+0x00) is a guest address and the
 * step and frame count follow at +0x04 and +0x08.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 clears the cut mode of battle_cut_record and sets the step to (+0x18 - +0x20)
 * / frame count; state 1 raises the cut record's +0x20 by the step until it reaches
 * +0x18; states 2 and 3 end the task.
 */

void battle_command_fp_float_task(BattleCommandFpFloatTaskTask *task)
{
    BattleCommandFpFloatTaskPayload *payload = task->payload_24;

    switch (task->state_19) {
    case 0:
        task->state_19 = 1;
        (*(BattleCutRecord * *)&battle_cut_record)->phase_88 = 0;
        payload->value_04 = (f32)(((*(BattleCutRecord * *)&battle_cut_record)->value_18 - (*(BattleCutRecord * *)&battle_cut_record)->height) /
                                  (f32)payload->value_08);
        /* fall through */
    case 1:
        (*(BattleCutRecord * *)&battle_cut_record)->height += payload->value_04;
        if ((*(BattleCutRecord * *)&battle_cut_record)->height >= (*(BattleCutRecord * *)&battle_cut_record)->value_18) {
            (*(BattleCutRecord * *)&battle_cut_record)->height = (*(BattleCutRecord * *)&battle_cut_record)->value_18;
            task->state_19 = 2;
        }
        break;
    case 2:
        task->state_19 = 3;
        break;
    case 3:
        task->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x80062F70: per-frame handler of a camera-cut command task that sweeps the cut camera in --- */

/*
 * Departure from the decomp: the command payload (allocated 0x18
 * retail bytes by battle_command_fp_drop_fp_start) keeps retail layout, so its owner task word (+0x00)
 * is a guest address and the values follow at +0x04. The owner's 0x29C battle state
 * keeps retail layout: its animation record (+0x5C) is a guest address.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 starts cut mode 1 in the cut record battle_cut_record and computes the
 * per-frame steps that bring the camera angle (+0x28) to 0 or 180 and the distance
 * (+0x20) to the near limit over the payload's frame count. State 1 applies them;
 * when the distance arrives it publishes the second value and the owner's animation
 * frame count and ends (states 3, 4). State 2 clears the mode when the owner's
 * action changes.
 */

void battle_cut_sweep_camera_task(BattleCutSweepCameraTaskNode *node)
{
    BattleCutSweepCameraTaskPayload *payload = node->payload_24;
    BattleCutSweepCameraTaskRecord *record = ((BattleCutSweepCameraTaskInner *)TASK_SLOT0((SkiesTask *)HOST(payload->context_00)))->value_4C;

    switch (node->state_19) {
    case 0:
        node->state_19 = 1;
        (*(BattleCutRecord * *)&battle_cut_record)->phase_88 = 1;
        (*(BattleCutRecord * *)&battle_cut_record)->lower = 0;
        (*(BattleCutRecord * *)&battle_cut_record)->upper_u16 = payload->value_0E;
        if ((*(BattleCutRecord * *)&battle_cut_record)->target.y >= 180.0f) {
            payload->value_14 = 1;
            payload->value_08 = (*(BattleCutRecord * *)&battle_cut_record)->target.y - 180.0f;
        } else {
            payload->value_14 = 2;
            payload->value_08 = (*(BattleCutRecord * *)&battle_cut_record)->target.y;
        }
        payload->value_04 = ((*(BattleCutRecord * *)&battle_cut_record)->value_18 + (*(BattleCutRecord * *)&battle_cut_record)->rotation.y) /
            (f32)payload->value_0C;
        /* fall through */
    case 1:
        if (payload->value_14 != 0) {
            (*(BattleCutRecord * *)&battle_cut_record)->target.y -= payload->value_08 / (f32)payload->value_0C;
            switch (payload->value_14) {
            case 2:
                if ((*(BattleCutRecord * *)&battle_cut_record)->target.y <= 0.0f) {
                    (*(BattleCutRecord * *)&battle_cut_record)->target.y = 0.0f;
                    payload->value_14 = 0;
                }
                break;
            case 1:
                if ((*(BattleCutRecord * *)&battle_cut_record)->target.y <= 180.0f) {
                    (*(BattleCutRecord * *)&battle_cut_record)->target.y = 180.0f;
                    payload->value_14 = 0;
                }
                break;
            }
        }
        (*(BattleCutRecord * *)&battle_cut_record)->height -= payload->value_04;
        if ((*(BattleCutRecord * *)&battle_cut_record)->height + (*(BattleCutRecord * *)&battle_cut_record)->rotation.y <= 0.0f) {
            (*(BattleCutRecord * *)&battle_cut_record)->height = -(*(BattleCutRecord * *)&battle_cut_record)->rotation.y;
            node->state_19 = 3;
            (*(BattleCutRecord * *)&battle_cut_record)->lower = payload->value_10;
            (*(BattleCutRecord * *)&battle_cut_record)->upper_u16 = ((BattleCutSweepCameraTaskRecordValue *)HOST(record->value_5C))->value_04;
        }
        break;
    case 2:
        if (record->value_06 != payload->value_12) {
            (*(BattleCutRecord * *)&battle_cut_record)->phase_88 = 0;
            node->state_19 = 3;
        }
        break;
    case 3:
        node->state_19 = 4;
        break;
    case 4:
        node->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x800631B0: per-frame handler of a camera-cut command task that carries the actor around its partner --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the command payload
 * (allocated 0xA4 retail bytes by battle_command_fp_attack_fp_start) keeps retail layout, so its owner
 * task and matrix words (+0x00, +0x88) are guest addresses and the vectors follow
 * at +0x04. The 0x29C battle states keep retail layout: the animation record
 * (+0x5C) and the partner's matrix word (+0x1FC) are guest addresses, which the
 * host view would move along with every later field.
 * The SDK's acos is declared with the double parameters the bridge defines (decision
 * 0013).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Drives a two-character camera cut through the cut record battle_cut_record: it starts
 * the cut, publishes the frame count, and moves the actor along a path relative to
 * the leader's partner, through a matrix it allocates and publishes in the
 * partner's state (+0x1FC), with ground clamping, scaling and the actor's actions;
 * at the end it unpublishes and frees the matrix, restores the actor and kills the
 * task, as the decomp does.
 */

void battle_cut_carry_actor_task(BattleCutCarryActorTaskNode *node)
{
    BattleObject *partner_actor;
    BattleCutCarryActorTaskPayload *payload;
    SkiesTask *context;
    void *partner;
    SkiesTask *leader_context;
    BattleState *record;
    BattleState *partner_record;
    BattleState *leader;
    BattleObject *actor;
    Vec3f near;
    Vec3f far;
    s32 offset[3];
    s32 i;

    payload = node->payload_24;
    context = (SkiesTask *)HOST(payload->context_00);
    record = ((BattleObject *)TASK_SLOT0((SkiesTask *)HOST(payload->context_00)))->state;
    actor = ((BattleObject *)TASK_SLOT0(context));
    leader_context = battle_character_find_by_id_or_first((*(BattleCutRecord * *)&battle_cut_record)->index);
    leader = ((BattleObject *)TASK_SLOT0(leader_context))->state;
    partner = battle_character_resolve_partner(leader_context);
    partner_actor = ((BattleObject *)TASK_SLOT0((SkiesTask *)partner));
    partner_record = partner_actor->state;
    (*(BattleCutRecord * *)&battle_cut_record)->flags_7C &= 0xFDFFFFFF;
    switch (node->state_19) {
    case 0:
        (*(BattleCutRecord * *)&battle_cut_record)->flags_7C |= 0x2000000u;
        node->state_19 = 1;
        (*(BattleCutRecord * *)&battle_cut_record)->active = 1;
        (*(BattleCutRecord * *)&battle_cut_record)->value_86 = payload->frames_82;
        payload->counter_86 = 0;
        leader->flags_EC |= 0x80000u;
        leader->flags_EC |= 0x40000u;
        payload->anim_98 = leader->event;
        payload->anim_9a = leader->event_alternate;
        (*(BattleCutRecord * *)&battle_cut_record)->phase_88 = 0;
        record->flags_F0 |= 0x80000000u;
        if ((*(BattleCutRecord * *)&battle_cut_record)->flags_7C & 0x80000000) {
            payload->grounded_a0 = 1;
        } else {
            payload->grounded_a0 = 0;
        }
        battle_slot_wait_bits |= 1 << (*(BattleCutRecord * *)&battle_cut_record)->index;
        if (payload->mode_84 == 1) {
            if (battle_object_test_state_bit21(record->secondary_04_unsigned) != 1) {
                break;
            }
            battle_character_face_character(record->secondary_04_unsigned, leader->slot_unsigned);
            break;
        }
    case 1:
        (*(BattleCutRecord * *)&battle_cut_record)->flags_7C |= 0x2000000u;
        switch (payload->mode_84) {
        case 0:
        case 3:
        case 5:
        case 6:
            node->state_19 = 3;
            break;
        default:
            node->state_19 = 2;
            break;
        }
        (*(BattleCutRecord * *)&battle_cut_record)->lock = 0;
        battle_vector_copy(actor->ref.position_xyz, payload->start_04);
        offset[0] = (s32)(182.04445f * (*(BattleCutRecord * *)&battle_cut_record)->target.x) + actor->ref.rotation[0];
        offset[1] = (s32)(182.04445f * (*(BattleCutRecord * *)&battle_cut_record)->target.y) + actor->ref.rotation[1];
        offset[2] = (s32)(182.04445f * (*(BattleCutRecord * *)&battle_cut_record)->target.z) + actor->ref.rotation[2];
        battle_point_rotate_degrees(&(*(BattleCutRecord * *)&battle_cut_record)->rotation, payload->offset_58, offset);
        switch (payload->mode_84) {
        default:
            if (payload->mode_84 != 6) {
                battle_character_last_node_position(partner, payload->target_10);
                payload->target_10[0] -= payload->offset_58[0];
                payload->target_10[2] -= payload->offset_58[2];
                if (payload->mode_84 != 3) {
                    payload->target_10[1] -= (*(BattleCutRecord * *)&battle_cut_record)->height - (*(BattleCutRecord * *)&battle_cut_record)->rotation.y;
                } else {
                    payload->target_10[1] -= ((*(BattleCutRecord * *)&battle_cut_record)->height - (*(BattleCutRecord * *)&battle_cut_record)->rotation.y) - payload->height_78;
                }
            } else {
                battle_character_height_above_position(record->secondary_04_unsigned, payload->target_10);
                payload->target_10[0] -= payload->offset_58[0];
                payload->target_10[1] -= ((*(BattleCutRecord * *)&battle_cut_record)->height + (*(BattleCutRecord * *)&battle_cut_record)->rotation.y) - payload->height_78;
                payload->target_10[2] -= payload->offset_58[2];
            }
            for (i = 0; i < 3; i++) {
                payload->delta_1c[i] = payload->target_10[i] - payload->start_04[i];
                if (0.0f == payload->delta_1c[i]) {
                    payload->step_34[i] = 0.0f;
                } else {
                    payload->step_34[i] = payload->delta_1c[i] / (f32)payload->frames_82;
                }
                if ((f32)__fabs(payload->step_34[i]) <= 0.01f) {
                    payload->step_34[i] = 0.0f;
                }
            }
            vec3_scaled_gap_reduce(payload->start_04, payload->target_10, payload->center_4c);
            break;
        case 4:
            battle_character_height_above_position(record->secondary_04_unsigned, payload->target_10);
            payload->target_10[0] -= payload->offset_58[0];
            payload->target_10[1] -= ((*(BattleCutRecord * *)&battle_cut_record)->height + (*(BattleCutRecord * *)&battle_cut_record)->rotation.y) - payload->height_78;
            payload->target_10[2] -= payload->offset_58[2];
            near.x = 10.0f;
            near.y = 0.0f;
            near.z = near.y;
            battle_point_rotate_degrees(&near, payload->delta_1c, actor->ref.rotation);
            payload->step_34[0] = payload->delta_1c[0] / 10.0f;
            if ((f32)__fabs(payload->step_34[0]) <= 0.01f) {
                payload->step_34[0] = 0.0f;
            }
            payload->step_34[1] = 0.0f;
            payload->step_34[2] = payload->delta_1c[2] / 10.0f;
            if ((f32)__fabs(payload->step_34[2]) <= 0.01f) {
                payload->step_34[2] = 0.0f;
            }
            payload->delta_1c[0] += payload->target_10[0];
            payload->delta_1c[1] += payload->target_10[1];
            payload->delta_1c[2] += payload->target_10[2];
            vec3_scaled_gap_reduce(payload->target_10, payload->delta_1c, payload->center_4c);
            break;
        case 5:
            if (payload->grounded_a0 == 1) {
                payload->matrix_88 = GUEST(arena_allocate_tracked(0x40));
                matrix_translate_then_rotate(HOST(payload->matrix_88), partner_actor->ref.position_xyz, partner_actor->ref.rotation, 0);
                partner_record->flags_F0 |= 0x40000000u;
                partner_record->matrix_1FC = payload->matrix_88;
            }
            battle_vector_copy(partner_actor->ref.position_xyz, payload->target_10);
            payload->target_10[0] -= payload->offset_58[0];
            payload->target_10[2] -= payload->offset_58[2];
            for (i = 0; i < 3; i++) {
                payload->delta_1c[i] = payload->target_10[i] - payload->start_04[i];
                payload->step_34[i] = payload->delta_1c[i] / 37.0f;
                if ((f32)__fabs(payload->step_34[i]) <= 0.01f) {
                    payload->step_34[i] = 0.0f;
                }
                payload->scale_64[i] = partner_actor->ref.scale[i];
            }
            vec3_scaled_gap_reduce(payload->start_04, payload->target_10, payload->center_4c);
            payload->ground_7c = partner_record->value_208;
            break;
        }
        near.x = payload->center_4c[0];
        near.y = 0.0f;
        near.z = payload->center_4c[2];
        far.x = payload->target_10[0];
        far.y = near.y;
        far.z = payload->target_10[2];
        payload->radius_70 = battle_distance_3d(&near, &far);
        payload->counter_86 = 0;
        payload->phase_9c = 0;
        if (payload->mode_84 == 3 || payload->mode_84 == 6) {
            battle_character_start_action_motion(context, 0x1D, 0);
            payload->anim_98 = record->event;
            payload->anim_9a = record->event_alternate;
        } else if (payload->mode_84 == 2) {
            (*(BattleCutRecord * *)&battle_cut_record)->phase_88 = 1;
            (*(BattleCutRecord * *)&battle_cut_record)->lower = 0;
            (*(BattleCutRecord * *)&battle_cut_record)->upper = (f32)((BattleCutCarryActorTaskTiming *)HOST(record->clip))->frames_04 - 1.0f;
        }
        break;
    case 2:
        (*(BattleCutRecord * *)&battle_cut_record)->flags_7C |= 0x2000000u;
        payload->counter_86++;
        switch (payload->mode_84) {
        case 2:
            (*(BattleCutRecord * *)&battle_cut_record)->rotation.y += payload->height_78 / (f32)payload->duration_80;
            break;
        }
        if (payload->counter_86 >= payload->duration_80) {
            node->state_19 = 3;
            payload->counter_86 = 0;
        }
        break;
    case 3:
        (*(BattleCutRecord * *)&battle_cut_record)->flags_7C |= 0x2000000u;
        switch (payload->mode_84) {
        case 1:
            (*(BattleCutRecord * *)&battle_cut_record)->roll += 30.0f;
        case 0:
            payload->counter_86++;
            for (i = 0; i < 3; i++) {
                f32 goal;

                actor->ref.position_xyz[i] += payload->step_34[i];
                goal = payload->target_10[i];
                if ((s32)goal == (s32)payload->start_04[i] || (f32)__fabs(payload->step_34[i]) <= 0.01f) {
                    continue;
                }
                if (goal >= payload->start_04[i]) {
                    if (actor->ref.position_xyz[i] > goal && payload->grounded_a0 == 1) {
                        actor->ref.position_xyz[i] = goal;
                    }
                } else if (actor->ref.position_xyz[i] < goal && payload->grounded_a0 == 1) {
                    actor->ref.position_xyz[i] = goal;
                }
            }
            if (payload->counter_86 >= payload->frames_82) {
                if (payload->grounded_a0 == 1) {
                    node->state_19 = 4;
                    payload->counter_86 = 0;
                    battle_vector_copy(actor->ref.position_xyz, payload->current_40);
                    battle_object_prepare_update(leader_context, payload->anim_98, payload->anim_9a, 0);
                } else {
                    if (payload->counter_86 == payload->frames_82) {
                        battle_object_prepare_update(leader_context, payload->anim_98, payload->anim_9a, 0);
                    }
                    (*(BattleCutRecord * *)&battle_cut_record)->fade_6C -= 0.2f;
                    if ((*(BattleCutRecord * *)&battle_cut_record)->fade_6C <= -1.0f) {
                        (*(BattleCutRecord * *)&battle_cut_record)->fade_6C = -1.0f;
                        node->state_19 = 5;
                        payload->counter_86 = 0;
                        battle_vector_copy(payload->start_04, actor->ref.position_xyz);
                        (*(BattleCutRecord * *)&battle_cut_record)->roll = 0.0f;
                        if ((*(BattleCutRecord * *)&battle_cut_record)->command_8E == -1) {
                            battle_character_start_action_motion(context, 2, -1);
                        } else {
                            battle_character_start_action_motion(context, 0x1D, (*(BattleCutRecord * *)&battle_cut_record)->command_8E);
                        }
                        (*(BattleCutRecord * *)&battle_cut_record)->lock = -1;
                    }
                }
                battle_character_finish_history_entry(leader);
            }
            break;
        case 2:
        case 7:
            payload->counter_86++;
            if (payload->counter_86 > 0x14 && payload->counter_86 < payload->timing_9e) {
                (*(BattleCutRecord * *)&battle_cut_record)->rotation.y -= (10.0f + payload->height_78) / (f32)(payload->timing_9e - 0x14);
            } else if (payload->counter_86 == payload->timing_9e) {
                battle_object_prepare_update(leader_context, payload->anim_98, payload->anim_9a, 0);
            }
            if (payload->counter_86 > payload->frames_82) {
                battle_character_finish_history_entry(leader);
                node->state_19 = 4;
                payload->counter_86 = 0;
                (*(BattleCutRecord * *)&battle_cut_record)->lock = -1;
            }
            break;
        case 3:
        case 6:
            switch (payload->phase_9c) {
            case 0:
                payload->counter_86++;
                if (payload->counter_86 > 7) {
                    (*(BattleCutRecord * *)&battle_cut_record)->fade_6C -= 0.125f;
                }
                if (payload->counter_86 > 0xF) {
                    payload->phase_9c++;
                    payload->counter_86 = 0;
                    (*(BattleCutRecord * *)&battle_cut_record)->fade_6C = -1.0f;
                    actor->ref.position_xyz[0] = payload->target_10[0] - payload->offset_58[0] * payload->factor_74;
                    actor->ref.position_xyz[1] = payload->target_10[1];
                    actor->ref.position_xyz[2] = payload->target_10[2] - payload->offset_58[2] * payload->factor_74;
                    battle_character_start_action_motion(context, payload->anim_98, payload->anim_9a);
                    (*(BattleCutRecord * *)&battle_cut_record)->phase_88 = 4;
                }
                break;
            case 1:
                (*(BattleCutRecord * *)&battle_cut_record)->fade_6C += 1.0f / (f32)payload->duration_80;
                if ((*(BattleCutRecord * *)&battle_cut_record)->fade_6C >= 0.0f) {
                    payload->phase_9c++;
                    (*(BattleCutRecord * *)&battle_cut_record)->fade_6C = 0.0f;
                    if (payload->mode_84 != 6 || payload->grounded_a0 != 0) {
                        (*(BattleCutRecord * *)&battle_cut_record)->phase_88 = 0;
                    } else {
                        (*(BattleCutRecord * *)&battle_cut_record)->phase_88 = 1;
                        (*(BattleCutRecord * *)&battle_cut_record)->lower = 0;
                        (*(BattleCutRecord * *)&battle_cut_record)->upper = 0x1B;
                    }
                }
                break;
            default:
                payload->counter_86++;
                if (payload->counter_86 == payload->timing_9e) {
                    battle_object_prepare_update(leader_context, payload->anim_98, payload->anim_9a, 0);
                }
                if (payload->counter_86 > payload->frames_82) {
                    battle_character_finish_history_entry(leader);
                    node->state_19 = 4;
                }
                break;
            }
            break;
        case 4:
            switch (payload->counter_86) {
            case 0:
                (*(BattleCutRecord * *)&battle_cut_record)->fade_6C -= 1.0f / (f32)payload->duration_80;
                if ((*(BattleCutRecord * *)&battle_cut_record)->fade_6C <= -1.0f) {
                    payload->counter_86++;
                    record->fade = -1.0f;
                    (*(BattleCutRecord * *)&battle_cut_record)->fade_6C = -1.0f;
                    actor->ref.position_xyz[0] = payload->target_10[0];
                    actor->ref.position_xyz[1] = 32.0f + payload->target_10[1];
                    actor->ref.position_xyz[2] = payload->target_10[2];
                }
                break;
            case 1:
                (*(BattleCutRecord * *)&battle_cut_record)->fade_6C = 0.0f;
            default:
                actor->ref.position_xyz[1] = (32.0f + payload->target_10[1]) -
                                       0.5f * (f32)(payload->counter_86 * payload->counter_86);
                payload->counter_86++;
                if (payload->grounded_a0 == 1) {
                    if (actor->ref.position_xyz[1] <= payload->target_10[1]) {
                        actor->ref.position_xyz[1] = payload->target_10[1];
                        payload->counter_86 = 0;
                        battle_vector_copy(actor->ref.position_xyz, payload->current_40);
                        node->state_19 = 4;
                        battle_object_prepare_update(leader_context, payload->anim_98, payload->anim_9a, 0);
                        battle_character_finish_history_entry(leader);
                    }
                } else {
                    if (payload->counter_86 == 8) {
                        battle_object_prepare_update(leader_context, payload->anim_98, payload->anim_9a, 0);
                        battle_character_finish_history_entry(leader);
                    }
                    if (actor->ref.position_xyz[1] <= payload->height_78 - (*(BattleCutRecord * *)&battle_cut_record)->height) {
                        actor->ref.position_xyz[1] = payload->height_78 - (*(BattleCutRecord * *)&battle_cut_record)->height;
                        payload->counter_86 = 0;
                        node->state_19 = 4;
                    }
                }
                break;
            }
            break;
        case 5: {
            s16 counter = payload->counter_86;

            if (counter <= 0x11) {
                actor->ref.position_xyz[1] += 0.5f;
                actor->ref.scale[0] += 0.2f;
                actor->ref.scale[1] += 0.2f;
                actor->ref.scale[2] += 0.2f;
            } else if (counter <= 0x36) {
                if (counter == 0x12) {
                    ((BattleObject *)TASK_SLOT0((SkiesTask *)partner))->ref.rotation[1] =
                        battle_heading_to_point(((BattleObject *)TASK_SLOT0((SkiesTask *)partner)), ((BattleObject *)TASK_SLOT0(context))->ref.position_xyz[0],
                                    ((BattleObject *)TASK_SLOT0(context))->ref.position_xyz[2]);
                }
                if (payload->grounded_a0 == 1) {
                    matrix_translate_then_rotate(HOST(payload->matrix_88), partner_actor->ref.position_xyz, partner_actor->ref.rotation, 0);
                    payload->current_40[0] = 0.0f;
                    payload->current_40[1] = 26.0f;
                    payload->current_40[2] = 0.0f;
                    render_matrix_translate(HOST(payload->matrix_88), payload->current_40[0], payload->current_40[1], payload->current_40[2]);
                    payload->current_40[0] = 0.0f;
                    payload->current_40[1] = 26.0f * (((f32)payload->counter_86 - 18.0f) / 36.0f) +
                                            (-26.0f);
                    payload->current_40[2] = (payload->radius_70 * (f32)(payload->counter_86 - 0x12)) / 18.0f;
                    payload->rotation_8c[0] = 0;
                    payload->rotation_8c[1] = 0;
                    payload->rotation_8c[2] += (s32)(182.04445f * ((f32)payload->counter_86 - 18.0f));
                    render_matrix_rotate_zyx(HOST(payload->matrix_88), payload->rotation_8c[0], payload->rotation_8c[1],
                                payload->rotation_8c[2]);
                    render_matrix_translate(HOST(payload->matrix_88), payload->current_40[0], payload->current_40[1], payload->current_40[2]);
                    partner_actor->ref.scale[0] = payload->scale_64[0] - payload->scale_64[0] * (((f32)payload->counter_86 - 18.0f) / 37.0f);
                    partner_actor->ref.scale[1] = payload->scale_64[1] - payload->scale_64[1] * (((f32)payload->counter_86 - 18.0f) / 37.0f);
                    partner_actor->ref.scale[2] = payload->scale_64[2] - payload->scale_64[2] * (((f32)payload->counter_86 - 18.0f) / 37.0f);
                    partner_record->value_208 -= (1.0f + payload->ground_7c) / 10.0f;
                    if (partner_record->value_208 <= -1.0f) {
                        partner_record->value_208 = -1.0f;
                    }
                } else if (payload->counter_86 == 0x13) {
                    battle_object_prepare_update(leader_context, payload->anim_98, payload->anim_9a, 0);
                }
            } else if (counter > 0x51) {
                if (counter <= 0x58) {
                    if (payload->grounded_a0 == 1) {
                        matrix_translate_then_rotate(HOST(payload->matrix_88), partner_actor->ref.position_xyz, partner_actor->ref.rotation, 0);
                        payload->current_40[0] = 0.0f;
                        payload->current_40[1] = 26.0f - 26.0f * (((f32)payload->counter_86 - 82.0f) / 6.0f);
                        payload->current_40[2] = 2.0f * payload->radius_70 -
                                                (payload->radius_70 * (f32)(payload->counter_86 - 0x52)) / 3.0f;
                        render_matrix_translate(HOST(payload->matrix_88), payload->current_40[0], payload->current_40[1], payload->current_40[2]);
                        partner_actor->ref.scale[0] = payload->scale_64[0] * (((f32)payload->counter_86 - 82.0f) / 7.0f);
                        partner_actor->ref.scale[1] = payload->scale_64[1] * (((f32)payload->counter_86 - 82.0f) / 7.0f);
                        partner_actor->ref.scale[2] = payload->scale_64[2] * (((f32)payload->counter_86 - 82.0f) / 7.0f);
                        partner_record->value_208 += (1.0f + payload->ground_7c) / 5.0f;
                        if (partner_record->value_208 >= payload->ground_7c) {
                            partner_record->value_208 = payload->ground_7c;
                        }
                    }
                } else {
                    battle_character_finish_history_entry(leader);
                    node->state_19 = 4;
                    payload->counter_86 = 0;
                    (*(BattleCutRecord * *)&battle_cut_record)->lock = -1;
                    partner_record->flags_F0 &= 0xBFFFFFFF;
                    partner_actor->ref.scale[0] = payload->scale_64[0];
                    partner_actor->ref.scale[1] = payload->scale_64[1];
                    partner_actor->ref.scale[2] = payload->scale_64[2];
                    partner_record->matrix_1FC = 0;
                    if (payload->grounded_a0 == 1) {
                        battle_object_prepare_update(leader_context, payload->anim_98, payload->anim_9a, 0);
                    }
                }
            }
            payload->counter_86++;
            break;
        }
        }
        break;
    case 4:
        (*(BattleCutRecord * *)&battle_cut_record)->flags_7C |= 0x2000000u;
        switch (payload->mode_84) {
        case 0: {
            f32 angle;

            for (i = 0; i < 3; i++) {
                f32 home;

                payload->current_40[i] -= payload->step_34[i];
                actor->ref.position_xyz[i] = payload->current_40[i];
                home = payload->start_04[i];
                if ((s32)home == (s32)payload->target_10[i] || (f32)__fabs(payload->step_34[i]) <= 0.01f) {
                    continue;
                }
                if (home < payload->target_10[i]) {
                    if (actor->ref.position_xyz[i] < home) {
                        payload->current_40[i] = home;
                        actor->ref.position_xyz[i] = home;
                    }
                } else if (actor->ref.position_xyz[i] > home) {
                    payload->current_40[i] = home;
                    actor->ref.position_xyz[i] = home;
                }
            }
            payload->counter_86++;
            near.x = payload->center_4c[0];
            near.y = 0.0f;
            near.z = payload->center_4c[2];
            far.x = actor->ref.position_xyz[0];
            far.y = near.y;
            far.z = actor->ref.position_xyz[2];
            angle = fn_80262990(battle_distance_3d(&near, &far) / payload->radius_70);
            actor->ref.position_xyz[1] =
                0.5f * (payload->radius_70 * angle_sine_16bit((s32)(10430.381f * angle))) + actor->ref.position_xyz[1];
            if (payload->counter_86 >= payload->frames_82) {
                node->state_19 = 6;
                (*(BattleCutRecord * *)&battle_cut_record)->lock = -1;
            }
            break;
        }
        case 1:
            (*(BattleCutRecord * *)&battle_cut_record)->roll += 30.0f;
        case 3:
        case 6:
            payload->counter_86++;
            if (payload->counter_86 > payload->duration_80) {
                (*(BattleCutRecord * *)&battle_cut_record)->fade_6C -= 1.0f / (f32)payload->frames_82;
                if ((*(BattleCutRecord * *)&battle_cut_record)->fade_6C <= -1.0f) {
                    (*(BattleCutRecord * *)&battle_cut_record)->fade_6C = -1.0f;
                    actor->ref.position_xyz[0] = payload->start_04[0];
                    actor->ref.position_xyz[1] = payload->start_04[1];
                    actor->ref.position_xyz[2] = payload->start_04[2];
                    node->state_19 = 5;
                    payload->counter_86 = 0;
                    if ((*(BattleCutRecord * *)&battle_cut_record)->command_8E == -1) {
                        battle_character_start_action_motion(context, 2, -1);
                    } else {
                        battle_character_start_action_motion(context, 0x1D, (*(BattleCutRecord * *)&battle_cut_record)->command_8E);
                    }
                    (*(BattleCutRecord * *)&battle_cut_record)->phase_88 = 0;
                    (*(BattleCutRecord * *)&battle_cut_record)->lock = -1;
                    (*(BattleCutRecord * *)&battle_cut_record)->roll = 0.0f;
                }
            }
            break;
        case 2:
        case 7:
            payload->counter_86++;
            (*(BattleCutRecord * *)&battle_cut_record)->rotation.y += 10.0f / (f32)payload->duration_80;
            if ((*(BattleCutRecord * *)&battle_cut_record)->rotation.y >= 0.0f) {
                (*(BattleCutRecord * *)&battle_cut_record)->rotation.y = 0.0f;
            }
            if (payload->counter_86 > payload->duration_80) {
                node->state_19 = 6;
                (*(BattleCutRecord * *)&battle_cut_record)->phase_88 = 0;
            }
            break;
        case 4:
            if (payload->grounded_a0 == 1) {
                f32 distance;

                payload->current_40[0] += payload->step_34[0];
                actor->ref.position_xyz[0] = payload->current_40[0];
                payload->current_40[1] += payload->step_34[1];
                actor->ref.position_xyz[1] = payload->current_40[1];
                payload->current_40[2] += payload->step_34[2];
                actor->ref.position_xyz[2] = payload->current_40[2];
                (*(BattleCutRecord * *)&battle_cut_record)->roll -= 10.0f;
                near.x = payload->center_4c[0];
                near.y = 0.0f;
                near.z = payload->center_4c[2];
                far.x = actor->ref.position_xyz[0];
                far.y = near.y;
                far.z = actor->ref.position_xyz[2];
                distance = battle_distance_3d(&near, &far);
                actor->ref.position_xyz[1] += 5.0f - 0.2f * distance * distance;
            }
            if (payload->counter_86 > 10) {
                (*(BattleCutRecord * *)&battle_cut_record)->fade_6C -= 0.2f;
                if ((*(BattleCutRecord * *)&battle_cut_record)->fade_6C <= -1.0f) {
                    (*(BattleCutRecord * *)&battle_cut_record)->fade_6C = -1.0f;
                    actor->ref.position_xyz[0] = payload->start_04[0];
                    actor->ref.position_xyz[1] = payload->start_04[1];
                    actor->ref.position_xyz[2] = payload->start_04[2];
                    (*(BattleCutRecord * *)&battle_cut_record)->roll = 0.0f;
                    node->state_19 = 5;
                    payload->counter_86 = 0;
                    if ((*(BattleCutRecord * *)&battle_cut_record)->command_8E == -1) {
                        battle_character_start_action_motion(context, 2, -1);
                    } else {
                        battle_character_start_action_motion(context, 0x1D, (*(BattleCutRecord * *)&battle_cut_record)->command_8E);
                    }
                    (*(BattleCutRecord * *)&battle_cut_record)->lock = -1;
                }
            }
            payload->counter_86++;
            break;
        case 5:
            actor->ref.position_xyz[1] -= 0.9f;
            actor->ref.scale[0] -= 0.36f;
            actor->ref.scale[1] -= 0.36f;
            actor->ref.scale[2] -= 0.36f;
            payload->counter_86++;
            if (payload->counter_86 >= 10) {
                partner_record->matrix_1FC = 0;
                actor->ref.position_xyz[0] = payload->start_04[0];
                actor->ref.position_xyz[1] = payload->start_04[1];
                actor->ref.position_xyz[2] = payload->start_04[2];
                actor->ref.scale[0] = 1.0f;
                actor->ref.scale[1] = 1.0f;
                actor->ref.scale[2] = 1.0f;
                node->state_19 = 6;
                payload->counter_86 = 0;
            }
            break;
        default:
            actor->ref.position_xyz[0] = payload->start_04[0];
            actor->ref.position_xyz[1] = payload->start_04[1];
            actor->ref.position_xyz[2] = payload->start_04[2];
            (*(BattleCutRecord * *)&battle_cut_record)->lock = -1;
            break;
        }
        break;
    case 5:
        (*(BattleCutRecord * *)&battle_cut_record)->flags_7C |= 0x2000000u;
        (*(BattleCutRecord * *)&battle_cut_record)->fade_6C += 1.0f / (f32)payload->duration_80;
        if ((*(BattleCutRecord * *)&battle_cut_record)->fade_6C >= 0.0f) {
            (*(BattleCutRecord * *)&battle_cut_record)->fade_6C = 0.0f;
            node->state_19 = 6;
        }
        break;
    case 6:
        (*(BattleCutRecord * *)&battle_cut_record)->flags_7C |= 0x2000000u;
        (*(BattleCutRecord * *)&battle_cut_record)->rate[1] -= 9.0f;
        if ((*(BattleCutRecord * *)&battle_cut_record)->rate[1] <= 0.0f) {
            (*(BattleCutRecord * *)&battle_cut_record)->rate[1] = 0.0f;
            node->state_19 = 7;
        }
        break;
    case 7:
        record->flags_F0 &= ~0x80000000;
        battle_slot_wait_bits &= ~(1 << (*(BattleCutRecord * *)&battle_cut_record)->index);
        if (payload->matrix_88 != 0) {
            arena_free_list0_clone(HOST(payload->matrix_88));
            payload->matrix_88 = 0;
        }
        (*(BattleCutRecord * *)&battle_cut_record)->active = 0;
        node->flags_18 |= 0x40;
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80064AC8: per-frame handler of the "PUB ANG(FP --- */

/*
 * Departure from the decomp: the command payload (allocated 0x98 retail bytes by battle_command_pub_ang_fp_start)
 * keeps retail layout, so its owner task word (+0x00) is a guest address and the
 * angle steps (+0x24) and action id (+0x80) stay at their retail offsets.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Ends the task once the owner's action (+0x06 of its state) differs from the
 * payload's. Unless the cut record battle_cut_record has flag 0x40000000, adds the
 * payload's three angle steps to the cut record's angles (+0x24) each frame,
 * wrapping them into [lbl_803488F0, lbl_80348928).
 */

void battle_command_pub_ang_task(CallbackNode *node)
{
    CallbackPayload *payload = node->payload_24;
    BattleCommandNomdamageTaskResource *record = ((BattleCommandNomdamageTaskInner *)TASK_SLOT0((SkiesTask *)HOST(payload->context_00)))->value_4C;
    int i;

    if (node->state_19 != 3 && record->value_06 != payload->value_80) {
        node->state_19 = 2;
    }

    if (((*(BattleCutRecord * *)&battle_cut_record)->flags_7C & 0x40000000) != 0) {
        return;
    }

    switch (node->state_19) {
    case 0:
        node->state_19 = 1;
        /* fall through */
    case 1:
        for (i = 0; i < 3; i++) {
            (*(BattleCutRecord * *)&battle_cut_record)->target_xyz[i] += payload->values_24[i];
            if (payload->values_24[i] > 0.0f) {
                while ((*(BattleCutRecord * *)&battle_cut_record)->target_xyz[i] >= 360.0f) {
                    (*(BattleCutRecord * *)&battle_cut_record)->target_xyz[i] -= 360.0f;
                }
            } else {
                while ((*(BattleCutRecord * *)&battle_cut_record)->target_xyz[i] < 0.0f) {
                    (*(BattleCutRecord * *)&battle_cut_record)->target_xyz[i] += 360.0f;
                }
            }
        }
        break;
    case 2:
        node->state_19 = 3;
        break;
    case 3:
        node->flags_18 |= 0x40;
        break;
    default:
        break;
    }
}

/* --- 0x80064C00: per-frame handler of the "INIT POS(FP --- */

/*
 * Departure from the decomp: the task's slot 0 (its payload) is at host +0x28, as the host
 * header (task.h) has it, where the decomp reads raw retail +0x24. The payload
 * (0x98 retail bytes from battle_command_init_pos_fp_start) keeps retail layout, so the position it
 * copies stays at +0x14.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header); Decision 0010.
 *
 * In state 0 copies the payload's position (+0x14..+0x1C) into both position
 * triples of the cut record battle_cut_record (+0x08 and +0x14), sets its +0x0C to
 * lbl_803488F0 and its +0x20 to the payload's y, then ends the task; state 2 ends
 * it at once.
 */

void battle_command_init_pos_task(BattleCommandInitPosTaskCallbackNode *node)
{
    BattleCommandInitPosTaskCallbackPayload *payload =
        (BattleCommandInitPosTaskCallbackPayload *)((SkiesTask *)node)->slots[0];

    switch (*((u8 *)node + 0x19)) {
    case 0:
        break;
    case 2:
        goto set_flag;
    default:
        goto done;
    }

    *(float *)((u8 *)(*(SharedTransform * *)&battle_cut_record) + 0x08) =
        *(float *)((u8 *)payload + 0x14);
    *(float *)((u8 *)(*(SharedTransform * *)&battle_cut_record) + 0x14) =
        *(float *)((u8 *)payload + 0x14);
    *(float *)((u8 *)(*(SharedTransform * *)&battle_cut_record) + 0x0C) =
        *(float *)((u8 *)payload + 0x18);
    *(float *)((u8 *)(*(SharedTransform * *)&battle_cut_record) + 0x18) =
        *(float *)((u8 *)payload + 0x18);
    *(float *)((u8 *)(*(SharedTransform * *)&battle_cut_record) + 0x10) =
        *(float *)((u8 *)payload + 0x1C);
    *(float *)((u8 *)(*(SharedTransform * *)&battle_cut_record) + 0x1C) =
        *(float *)((u8 *)payload + 0x1C);
    *(float *)((u8 *)(*(SharedTransform * *)&battle_cut_record) + 0x0C) = 0.0f;
    *(float *)((u8 *)(*(SharedTransform * *)&battle_cut_record) + 0x20) =
        *(float *)((u8 *)payload + 0x18);
    *((u8 *)node + 0x19) = 2;

set_flag:
    *((u8 *)node + 0x18) |= 0x40;

done:
    return;
}

/* --- 0x80064CA4: per-frame handler of the "SET ANG2(FP --- */

/*
 * Departure from the decomp: the command payload (allocated 0x98 retail bytes by battle_command_set_ang2_fp_start)
 * keeps retail layout, so its owner task word (+0x00) is a guest address and the
 * angle speeds (+0x3C) and action id (+0x80) stay at their retail offsets.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the owner's action (+0x06 of its state) leaves the payload's: for action 7
 * zeroes the cut record's angle speeds (+0x3C) and ends, else eases them back to
 * zero by lbl_80348900 per frame before ending. Unless battle_cut_record has flag
 * 0x40000000, adds the payload's three angle speeds to the cut record's each frame
 * meanwhile.
 */

void battle_command_set_ang2_task(BattleCommandSetAng2TaskCallbackNode *node)
{
    BattleCommandSetAng2TaskCallbackPayload *payload = node->payload_24;
    BattleCommandNomdamageTaskResource *record = ((BattleCommandNomdamageTaskInner *)TASK_SLOT0((SkiesTask *)HOST(payload->context_00)))->value_4C;

    if (node->state_19 != 3 && record->value_06 != payload->value_80) {
        if (payload->value_80 != 7) {
            node->state_19 = 2;
        } else {
            (*(BattleCutRecord * *)&battle_cut_record)->rate[0] = 0.0f;
            (*(BattleCutRecord * *)&battle_cut_record)->rate[1] = 0.0f;
            (*(BattleCutRecord * *)&battle_cut_record)->rate[2] = 0.0f;
            node->state_19 = 3;
        }
    }

    if (((*(BattleCutRecord * *)&battle_cut_record)->flags_7C & 0x40000000) != 0) {
        return;
    }

    switch (node->state_19) {
    case 0:
        node->state_19 = 1;
        /* fall through */
    case 1:
        (*(BattleCutRecord * *)&battle_cut_record)->rate[0] += payload->values_3C[0];
        (*(BattleCutRecord * *)&battle_cut_record)->rate[1] += payload->values_3C[1];
        (*(BattleCutRecord * *)&battle_cut_record)->rate[2] += payload->values_3C[2];
        return;
    case 2: {
        int i;
        int count = 0;

        for (i = 0; i < 3; i++) {
            if ((*(BattleCutRecord * *)&battle_cut_record)->rate[i] > 0.0f) {
                (*(BattleCutRecord * *)&battle_cut_record)->rate[i] += 10.0f;
                if ((*(BattleCutRecord * *)&battle_cut_record)->rate[i] >= 360.0f) {
                    (*(BattleCutRecord * *)&battle_cut_record)->rate[i] = 0.0f;
                    count++;
                }
            } else {
                (*(BattleCutRecord * *)&battle_cut_record)->rate[i] -= 10.0f;
                if ((*(BattleCutRecord * *)&battle_cut_record)->rate[i] <= 0.0f) {
                    (*(BattleCutRecord * *)&battle_cut_record)->rate[i] = 0.0f;
                    count++;
                }
            }
        }
        if (count == 3) {
            node->state_19 = 3;
        }
        return;
    }
    case 3:
        node->flags_18 |= 0x40;
        return;
    default:
        return;
    }
}

/* --- 0x80064E38: per-frame handler of the "SET ANG1(FP --- */

/*
 * Departure from the decomp: the command payload (allocated 0x98 retail bytes by battle_command_set_ang1_fp_start)
 * keeps retail layout, so its owner task word (+0x00) is a guest address and the
 * target angles (+0x3C) and action id (+0x80) stay at their retail offsets.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 moves each of the cut record's three angles (+0x3C) toward the payload's
 * by lbl_80348924 per frame and holds once all three arrive. When the owner's
 * action (+0x06 of its state) differs from the payload's, state 2 eases the angles
 * back to lbl_803488F0 the same way and then ends the task.
 */

void battle_command_set_ang1_task(BattleCommandSetAng2TaskCallbackNode *node)
{
    BattleCommandSetAng2TaskCallbackPayload *payload = node->payload_24;
    BattleCommandNomdamageTaskResource *record = ((BattleCommandNomdamageTaskInner *)TASK_SLOT0((SkiesTask *)HOST(payload->context_00)))->value_4C;
    int i;
    int count;

    if (node->state_19 != 3 && record->value_06 != payload->value_80) {
        node->state_19 = 2;
    }

    switch (node->state_19) {
    case 0:
        count = 0;

        for (i = 0; i < 3; i++) {
            if ((*(BattleCutRecord * *)&battle_cut_record)->rate[i] > payload->values_3C[i]) {
                (*(BattleCutRecord * *)&battle_cut_record)->rate[i] -= 5.0f;
                if ((*(BattleCutRecord * *)&battle_cut_record)->rate[i] <= payload->values_3C[i]) {
                    (*(BattleCutRecord * *)&battle_cut_record)->rate[i] = payload->values_3C[i];
                    count++;
                }
            } else {
                (*(BattleCutRecord * *)&battle_cut_record)->rate[i] += 5.0f;
                if ((*(BattleCutRecord * *)&battle_cut_record)->rate[i] >= payload->values_3C[i]) {
                    (*(BattleCutRecord * *)&battle_cut_record)->rate[i] = payload->values_3C[i];
                    count++;
                }
            }
        }

        if (count == 3) {
            node->state_19 = 1;
        }
        return;
    case 2:
        count = 0;

        for (i = count; i < 3; i++) {
            if ((*(BattleCutRecord * *)&battle_cut_record)->rate[i] > 0.0f) {
                (*(BattleCutRecord * *)&battle_cut_record)->rate[i] -= 5.0f;
                if ((*(BattleCutRecord * *)&battle_cut_record)->rate[i] <= 0.0f) {
                    (*(BattleCutRecord * *)&battle_cut_record)->rate[i] = 0.0f;
                    count++;
                }
            } else {
                (*(BattleCutRecord * *)&battle_cut_record)->rate[i] += 5.0f;
                if ((*(BattleCutRecord * *)&battle_cut_record)->rate[i] >= 0.0f) {
                    (*(BattleCutRecord * *)&battle_cut_record)->rate[i] = 0.0f;
                    count++;
                }
            }
        }

        if (count == 3) {
            node->state_19 = 3;
        }
        return;
    case 3:
        node->flags_18 |= 0x40;
        return;
    default:
        return;
    }
}

/* --- 0x80064FE0: per-frame handler of the "BOUND(FP --- */

/*
 * Departure from the decomp: the command payload (allocated 0x98 retail bytes by battle_command_bound_fp_start)
 * keeps retail layout, so its owner task word (+0x00) is a guest address and the
 * bounce speed and height (+0x64, +0x68) and action id (+0x80) stay at their retail
 * offsets.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Bounces the cut record's +0x0C by the payload's height times the sine
 * (angle_sine_16bit) of a phase (+0x60) advanced by the payload's speed. When the
 * owner's action leaves the payload's, action 7 resets the bounce at once; others
 * finish the current half-wave (phase step 0x71C) before ending. Pauses while
 * battle_cut_record has flag 0x40000000.
 */

void battle_command_bound_task(BattleCommandBoundTaskCallbackNode *node)
{
    BattleCommandBoundTaskCallbackPayload *payload = node->payload_24;
    BattleCommandNomdamageTaskResource *record = ((BattleCommandNomdamageTaskInner *)TASK_SLOT0((SkiesTask *)HOST(payload->context_00)))->value_4C;

    if (record->value_06 != payload->value_80 && node->state_19 != 3) {
        if (payload->value_80 != 7) {
            node->state_19 = 2;
        } else {
            (*(BattleCutRecord * *)&battle_cut_record)->rotation.y = 0.0f;
            (*(BattleCutRecord * *)&battle_cut_record)->phase_s32 = 0;
            node->state_19 = 3;
        }
    }
    if (((*(BattleCutRecord * *)&battle_cut_record)->flags_7C & 0x40000000) != 0) return;

    switch (node->state_19) {
    case 0:
        node->state_19 = 1;
    case 1:
        (*(BattleCutRecord * *)&battle_cut_record)->rotation.y = payload->value_68 * angle_sine_16bit((*(BattleCutRecord * *)&battle_cut_record)->phase_s32);
        (*(BattleCutRecord * *)&battle_cut_record)->phase_s32 += (s32)(182.04445f * payload->value_64);
        return;
    case 2:
        if ((*(BattleCutRecord * *)&battle_cut_record)->rotation.y > 0.0f) {
            (*(BattleCutRecord * *)&battle_cut_record)->rotation.y = angle_sine_16bit((*(BattleCutRecord * *)&battle_cut_record)->phase_s32) * payload->value_68;
            (*(BattleCutRecord * *)&battle_cut_record)->phase_s32 += 0x71C;
            if ((*(BattleCutRecord * *)&battle_cut_record)->rotation.y <= 0.0f) {
                (*(BattleCutRecord * *)&battle_cut_record)->rotation.y = 0.0f;
                (*(BattleCutRecord * *)&battle_cut_record)->phase_s32 = 0;
                node->state_19 = 3;
            }
        } else {
            (*(BattleCutRecord * *)&battle_cut_record)->rotation.y = angle_sine_16bit((*(BattleCutRecord * *)&battle_cut_record)->phase_s32) * payload->value_68;
            (*(BattleCutRecord * *)&battle_cut_record)->phase_s32 += 0x71C;
            if ((*(BattleCutRecord * *)&battle_cut_record)->rotation.y >= 0.0f) {
                (*(BattleCutRecord * *)&battle_cut_record)->rotation.y = 0.0f;
                (*(BattleCutRecord * *)&battle_cut_record)->phase_s32 = 0;
                node->state_19 = 3;
            }
        }
        return;
    case 3:
        node->flags_18 |= 0x40;
        return;
    default:
        return;
    }
}

/* --- 0x800651D0: per-frame handler of the "SET POS(FP --- */

/*
 * Departure from the decomp: the command payload (allocated 0x98 retail bytes by battle_command_set_pos_fp_start)
 * keeps retail layout, so its owner task word (+0x00) is a guest address and the
 * positions (+0x08, +0x20, +0x24, +0x3C), action id (+0x80) and counter (+0x84),
 * which this unit also reads at raw retail offsets, stay where retail has them. The
 * store past values_20 (+0x2C) is spelled as a byte offset.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 copies the payload's camera positions into the cut record battle_cut_record
 * (+0x08, +0x20..+0x2C, +0x3C). When the owner's action leaves the payload's (or
 * the cut record has flag 0x20000000), state 2 moves them back over five frames and
 * ends; flag 0x04000000 resets them at once and ends.
 */

void battle_command_set_pos_task(BattleCommandSetPosTaskCallbackNode *node)
{
    BattleCommandSetPosTaskCallbackPayload *payload = node->payload_24;
    BattleCommandNomdamageTaskResource *record = ((BattleCommandNomdamageTaskInner *)TASK_SLOT0((SkiesTask *)HOST(payload->context_00)))->value_4C;
    BattleCommandSetPosTaskSharedState *shared;
    u32 flags;

    if (node->state_19 != 3) {
        shared = (*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record);
        flags = shared->flags_7C;
        if ((flags & 0x04000000) == 0) {
            if (record->value_06 == payload->value_80 &&
                (flags & 0x20000000) == 0) {
                goto state_dispatch;
            }

            shared->flags_7C &= 0xDFFFFFFF;
            node->state_19 = 2;
        } else {
            shared->flags_7C = flags & ~0x04000000;
            (*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record)->flags_7C &= 0xDFFFFFFF;
            (*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record)->values_08[0] = 0.0f;
            (*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record)->values_20[1] = 0.0f;
            (*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record)->values_3C[0] = 0.0f;
            (*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record)->values_08[1] = 0.0f;
            (*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record)->values_20[2] = 0.0f;
            (*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record)->values_3C[1] = 0.0f;
            (*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record)->values_08[2] = 0.0f;
            *(f32 *)((u8 *)(*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record) + 0x2C) = 0.0f; /* values_20[3]: +0x2C */
            (*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record)->values_3C[2] = 0.0f;
            (*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record)->values_08[0] = (*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record)->value_14;
            (*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record)->values_20[0] = (*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record)->value_18;
            (*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record)->value_60 = 0;
            node->state_19 = 3;
        }
    }

state_dispatch:
    switch (node->state_19) {
    case 0:
        {
        int i;
        for (i = 0; i < 3; i++) {
            (*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record)->values_08[i] = payload->values_08[i];
            (*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record)->values_20[i + 1] = payload->values_24[i];
            (*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record)->values_3C[i] = payload->values_3C[i];
        }
        (*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record)->values_20[0] = payload->value_20;
        node->state_19 = 1;
        payload->value_84 = 0;
        return;
        }
    case 2:
        if (payload->value_84 < 5) {
            int offset;
            u8 *cursor;
            int i;
            cursor = (u8 *)payload;
            i = 0;
            offset = 0;

            for (; i < 3; i++) {
                f32 *value;
                f32 *value_24;
                f32 *value_3C;

                if (i == 0) {
                    SharedStateElement *element =
                        (SharedStateElement *)((u8 *)(*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record) + offset);
                    element->value_08 -=
                        (*(f32 *)(cursor + 8) - element->value_14) /
                        5.0f;
                } else {
                    value = (f32 *)((u8 *)(*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record) + offset + 8);
                    *value -= *(f32 *)(cursor + 8) / 5.0f;
                }
                value_24 = (f32 *)((u8 *)(*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record) + offset + 0x24);
                *value_24 -= *(f32 *)(cursor + 0x24) / 5.0f;
                value_3C = (f32 *)((u8 *)(*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record) + offset + 0x3C);
                *value_3C -= *(f32 *)(cursor + 0x3C) / 5.0f;
                offset += 4;
                cursor += 4;
            }
            shared = (*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record);
            shared->values_20[0] -=
                (payload->value_20 - shared->value_18) / 5.0f;
        } else if (payload->value_84 == 5) {
            shared = (*(BattleCommandSetPosTaskSharedState * *)&battle_cut_record);
            shared->value_60 = 0;
            node->state_19 = 3;
        }
        payload->value_84++;
        return;
    case 3:
        node->flags_18 |= 0x40;
        return;
    default:
        return;
    }
}

/* --- 0x80065490: always-ready predicate for the battle main state machine --- */

/* Always-ready predicate for the battle main state machine; returns 1. */
int battle_main_always_ready(void) {
    return 1;
}

/* --- 0x80065498: match the cut camera's yaw target to a character's angle --- */

/*
 * battle_cut_camera_sync_yaw: match the cut camera's yaw target to a character's angle.
 *
 * Game: copies the payload's angle into the shared camera state (battle_cut_record) yaw target, or
 *   zeroes the rotation vectors for the fixed-angle actions.
 * In: two callback nodes.
 * Out: none.
 * Side effects: writes battle_cut_record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_cut_camera_sync_yaw(SkiesTask *node, SkiesTask *source)
{
    BattleCutCameraSyncYawPayload *payload = ((BattleCutCameraSyncYawPayload *)TASK_SLOT0(node));
    BattleCutCameraSyncYawPayload *other = ((BattleCutCameraSyncYawPayload *)TASK_SLOT0(source));
    s32 fixed;
    f32 current;
    f32 previous;

    switch (((BattleCutCameraSyncYawPayload *)TASK_SLOT0(node))->action_4C->kind_06) {
    case 0x1A:
    case 0x1B:
    case 0x1C:
        fixed = 1;
        break;
    default:
        fixed = 0;
        break;
    }
    if (fixed == 1) {
        (*(BattleCutRecord * *)&battle_cut_record)->rotation.x = 0.0f;
        (*(BattleCutRecord * *)&battle_cut_record)->target.x = 0.0f;
        (*(BattleCutRecord * *)&battle_cut_record)->rate_vec.x = 0.0f;
        (*(BattleCutRecord * *)&battle_cut_record)->rotation.y = 0.0f;
        (*(BattleCutRecord * *)&battle_cut_record)->target.y = 0.0f;
        (*(BattleCutRecord * *)&battle_cut_record)->rate_vec.y = 0.0f;
        (*(BattleCutRecord * *)&battle_cut_record)->rotation.z = 0.0f;
        (*(BattleCutRecord * *)&battle_cut_record)->target.z = 0.0f;
        (*(BattleCutRecord * *)&battle_cut_record)->rate_vec.z = 0.0f;
        (*(BattleCutRecord * *)&battle_cut_record)->height = 0.0f;
    } else if (payload->angle_2C != other->angle_2C) {
        current = (360.0f / 65536.0f) * (f32)other->angle_2C;
        previous = (360.0f / 65536.0f) * (f32)(*(BattleCutRecord * *)&battle_cut_record)->angle;
        if (current > previous) {
            (*(BattleCutRecord * *)&battle_cut_record)->target.y -= current - previous;
            while ((*(BattleCutRecord * *)&battle_cut_record)->target.y < 0.0f) {
                (*(BattleCutRecord * *)&battle_cut_record)->target.y += 360.0f;
            }
        } else {
            (*(BattleCutRecord * *)&battle_cut_record)->target.y += previous - current;
            while ((*(BattleCutRecord * *)&battle_cut_record)->target.y > 360.0f) {
                (*(BattleCutRecord * *)&battle_cut_record)->target.y -= 360.0f;
            }
        }
        payload->angle_2C = other->angle_2C;
    }
}

/* --- 0x80065608: classify the current battle target's record flags into battle_cut_record->result (+0x8E) --- */

/*
 * Classify the current battle target's record flags into
 * battle_cut_record->result (+0x8E); the first matching bit wins, else -1.
 */
void battle_target_classify_record_flags(void) {
    BattleCutRecord* state = (*(BattleCutRecord* *)&battle_cut_record);
    u32 flags = battle_members[state->index]->status;

    if (flags & 0x4000) {
        state->command_8E = 3;
        return;
    }

    if (flags & 0x800) {
        state->command_8E = 5;
        return;
    }

    if (flags & 0x400) {
        state->command_8E = 4;
        return;
    }

    if (flags & 0x200) {
        state->command_8E = 6;
        return;
    }

    if (flags & 0x1000) {
        state->command_8E = 7;
        return;
    }

    if (flags & 0x80) {
        state->command_8E = 1;
        return;
    }

    state->command_8E = -1;
}

/* --- 0x800656A8: copy one of six named texture entries of the cut character's secondary texture list into its own --- */

/*
 * Departure from the decomp: the cut record
 * battle_cut_record holds its task at +0x00 as a guest address (battle_cut_character_task stores it
 * with GUEST()). The task's battle object keeps its model reference in retail
 * layout (battle_object.h): its resource and secondary words (+0x08, +0x48) are
 * guest addresses, where the decomp's host pointers would put the secondary at
 * +0x50 (the state). The texture lists they name are relocated model data, so their
 * entries word is a guest address too.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Looks up the "tw01000x" name selected by `entry_index` in the secondary texture list
 * (battle_texture_find_by_prefix) and copies that entry's +0x08 word (the texture) into the first
 * entry of the object's own list. With no match the index is -1, read out of bounds
 * as retail does.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/*
 * Look up the "tw01000x" entry selected by `entry_index` in the slot's source
 * list and copy its +0x08 word into the destination's first entry.
 */
void battle_cut_copy_texture_entry(int entry_index_wide) {
    s16 entry_index = (s16)entry_index_wide; /* skies: narrowed on entry, as on PowerPC */
    char* base = battle_cut_texture_prefixes;
    BattleCutCopyTextureEntrySlot* slot = ((BattleCutCopyTextureEntrySlot *)TASK_SLOT0((SkiesTask *)HOST((*(BattleCutRecord* *)&battle_cut_record)->root_00)));
    s16 index;

    switch (entry_index) {
        /* Prefixes at battle_cut_texture_prefixes + 0x100..0x13C: "tw010003", "tw010000", "tw010001", "tw010004", "tw010002", "tw010005". */
        case 0:
            index = battle_texture_find_by_prefix((BattleCutCopyTextureEntryHandle *)HOST(slot->source), base + 0x100);
            break;
        case 1:
            index = battle_texture_find_by_prefix((BattleCutCopyTextureEntryHandle *)HOST(slot->source), base + 0x10c);
            break;
        case 2:
            index = battle_texture_find_by_prefix((BattleCutCopyTextureEntryHandle *)HOST(slot->source), base + 0x118);
            break;
        case 3:
            index = battle_texture_find_by_prefix((BattleCutCopyTextureEntryHandle *)HOST(slot->source), base + 0x124);
            break;
        case 4:
            index = battle_texture_find_by_prefix((BattleCutCopyTextureEntryHandle *)HOST(slot->source), base + 0x130);
            break;
        case 5:
        default:
            index = battle_texture_find_by_prefix((BattleCutCopyTextureEntryHandle *)HOST(slot->source), base + 0x13c);
            break;
    }

    if (slot->source != 0) {
        /* index is -1 when no name matches (out-of-bounds read). */
        ((BattleCutCopyTextureEntryList *)HOST(((BattleCutCopyTextureEntryHandle *)HOST(slot->dst))->entries))->field_08 =
            ((BattleCutCopyTextureEntryList *)HOST(((BattleCutCopyTextureEntryHandle *)HOST(slot->source))->entries))[index].field_08;
    }
}

/* --- 0x800657A0: advance the cut character's animation frame by its current record's step and wrap or clamp it --- */

/*
 * Departure from the decomp: the 0x29C battle state
 * keeps retail layout (battle_object.h): its animation record (+0x5C) and records
 * (+0xDC) are guest addresses, which the host view would move along with the frame
 * (+0x68), the changed flag (+0x70) and the flags (+0xEC).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Steps the frame by record `index`'s step (scaled when the cut record has flag
 * 0x08000000), backwards in cut modes 2 and 3, unless the state holds it (flag
 * 0x20000000 without 0x10000000), wrapping within one step when flag 0x08000000 is
 * also set. It then wraps or clamps (record flag 0x08000000) the frame to the cut's
 * range (modes 1, 3) or the animation's frame count, and sets the changed flag when
 * it does, or always with record flag 0x00800000.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_cut_advance_animation_frame(SkiesTask* task, int index_wide) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleCutAdvanceAnimationFrameObject* object = ((BattleCutAdvanceAnimationFrameInner *)TASK_SLOT0(task))->object;
    f32 step = ((BattleCutAdvanceAnimationFrameEntry *)HOST(object->entries))[index].step;

    if ((*(BattleCutRecord* *)&battle_cut_record)->flags_7C & 0x08000000) {
        step *= 0.5f;
    }

    switch ((*(BattleCutRecord* *)&battle_cut_record)->phase_88) {
        case 2:
        case 3:
            if (!(object->flags & 0x20000000) || (object->flags & 0x10000000)) {
                object->position -= step;
            }
            if ((object->flags & 0x20000000) && (object->flags & 0x08000000) &&
                object->position <= ((BattleCutAdvanceAnimationFrameEntry *)HOST(object->entries))[index].step) {
                object->position += ((BattleCutAdvanceAnimationFrameEntry *)HOST(object->entries))[index].step;
            }
            break;
        case 4:
            break;
        default:
            if (!(object->flags & 0x20000000) || (object->flags & 0x10000000)) {
                object->position += step;
            }
            if ((object->flags & 0x20000000) && (object->flags & 0x08000000) &&
                object->position >= ((BattleCutAdvanceAnimationFrameEntry *)HOST(object->entries))[index].step) {
                object->position -= ((BattleCutAdvanceAnimationFrameEntry *)HOST(object->entries))[index].step;
            }
            break;
    }

    switch ((*(BattleCutRecord* *)&battle_cut_record)->phase_88) {
        case 1:
            if (object->position > (*(BattleCutRecord* *)&battle_cut_record)->upper - 1.0f) {
                if (((BattleCutAdvanceAnimationFrameEntry *)HOST(object->entries))[index].flags & 0x08000000) {
                    object->position = (*(BattleCutRecord* *)&battle_cut_record)->upper - 1.0f;
                } else {
                    object->position = (*(BattleCutRecord* *)&battle_cut_record)->lower;
                }
                object->changed = 1;
            }
            break;
        case 3:
            if (object->position < 1.0f + (*(BattleCutRecord* *)&battle_cut_record)->upper) {
                if (((BattleCutAdvanceAnimationFrameEntry *)HOST(object->entries))[index].flags & 0x08000000) {
                    object->position = 1.0f + (*(BattleCutRecord* *)&battle_cut_record)->upper;
                } else {
                    object->position = (*(BattleCutRecord* *)&battle_cut_record)->lower;
                }
                object->changed = 1;
            }
            break;
        case 2: {
            f32 position = object->position;
            if (position < 0.0f) {
                if (((BattleCutAdvanceAnimationFrameEntry *)HOST(object->entries))[index].flags & 0x08000000) {
                    object->position = 0.0f;
                } else {
                    object->position = ((BattleCutAdvanceAnimationFrameCount *)HOST(object->count))->value - 1.0f;
                }
                object->changed = 1;
            }
            break;
        }
        case 0:
        default:
            if (object->position > ((BattleCutAdvanceAnimationFrameCount *)HOST(object->count))->value - 1.0f) {
                if (((BattleCutAdvanceAnimationFrameEntry *)HOST(object->entries))[index].flags & 0x08000000) {
                    object->position = ((BattleCutAdvanceAnimationFrameCount *)HOST(object->count))->value - 1.0f;
                } else {
                    object->position = 0.0f;
                }
                object->changed = 1;
            }
            break;
    }

    if (((BattleCutAdvanceAnimationFrameEntry *)HOST(object->entries))[index].flags & 0x00800000) {
        object->changed = 1;
    }
}

/* --- 0x80065AB0: draw the cut character relative to the cut's partner and advance its animation --- */

/*
 * Departure from the decomp: the battle object keeps its model
 * reference in retail layout (battle_object.h): its resource word (+0x08) is a
 * guest address and its state stays the host pointer at +0x50. The 0x29C battle
 * state keeps retail layout: its animation records (+0x5C, +0x60), records (+0xDC),
 * node table (+0x154), model (+0x1F4) and matrix (+0x1FC) are guest addresses,
 * which the host view would move along with every later field.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Loads the textures of the partner's model (cut modes 1-3) or its own, takes the
 * visibility and position from the partner or the cut record, matches the partner's
 * rotation for types 26-28 (else faces it, battle_cut_camera_sync_yaw), and draws its model under
 * its matrix or the cut camera's transform: blending inline poses (state flag
 * 0x80000000), playing the animation records and stepping them (battle_cut_advance_animation_frame), or
 * drawing it static. When the animation reports a change with state flag 1 it
 * returns the character to idle (battle_character_restart_looping_motion).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Caller-side order puts the float before the mode (ABI-identical to the
   accepted definition battle_model_dispatch_op2(void *, void *, int, float)); retail loads
   f1 before r5 at the only call site. */

static inline int special_type(int type_wide)
{
    s16 type = (s16)type_wide; /* skies: narrowed on entry, as on PowerPC */
    switch (type) {
    case 26:
    case 27:
    case 28:
        return 1;
    default:
        return 0;
    }
}

static inline int fixed_type(int type_wide)
{
    s16 type = (s16)type_wide; /* skies: narrowed on entry, as on PowerPC */
    switch (type) {
    case 4:
    case 5:
    case 8:
        return 1;
    default:
        return 0;
    }
}

void battle_cut_draw_character(SkiesTask *object, int index_wide)
{
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *other;
    Container *container;
    BattleCutDrawCharacterPayload *payload;
    Container *other_container;
    BattleCutDrawCharacterPayload *other_payload;
    Vec3f position;
    Rotation rotation;
    float visibility;

    container = ((Container *)TASK_SLOT0(object));
    payload = container->payload;
    other = battle_character_find_by_id_or_first((signed char)(*(BattleCutRecord * *)&battle_cut_record)->index);
    other_container = ((Container *)TASK_SLOT0(other));
    other_payload = ((Container *)TASK_SLOT0(other))->payload;

    if ((*(BattleCutRecord * *)&battle_cut_record)->command_8E & 3) {
        if (other_payload->model) {
            render_texture_select_list(HOST(other_payload->model));
        } else {
            render_texture_select_list(HOST(container->model));
        }
    } else {
        render_texture_select_list(HOST(container->model));
    }

    payload->index = index;
    if (other_payload->render.visibility < 0.0f && !((*(BattleCutRecord * *)&battle_cut_record)->flags_7C & 0x10000000)) {
        payload->render.visibility = other_payload->render.visibility;
    } else {
        payload->render.visibility = (*(BattleCutRecord * *)&battle_cut_record)->fade_6C;
    }
    visibility = payload->render.visibility;

    if (!((*(BattleCutRecord * *)&battle_cut_record)->flags_7C & 0x02000000)) {
        battle_vector_copy(&other_container->position, &position);
    } else {
        battle_vector_copy(&container->position, &position);
    }

    if (special_type(payload->type) == 1) {
        battle_vector_copy_words(&other_container->rotation, &container->rotation);
    } else if (payload->type != 6 && payload->type != 19 && fixed_type(payload->type) != 1) {
        battle_cut_camera_sync_yaw(object, other);
    }
    battle_vector_copy_words(&container->rotation, &rotation);

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    if (battle_character_push_draw_context(&payload->render)) {
        if (payload->matrix) {
            render_matrix_multiply(0, HOST(payload->matrix));
        } else {
            render_matrix_translate(0, position.x, position.y, position.z);
            render_matrix_rotate_zyx(0, rotation.x, rotation.y, rotation.z);
            render_matrix_translate(0, 0.0f, (*(BattleCutRecord * *)&battle_cut_record)->height, 0.0f);
            render_matrix_rotate_y(0, (int)(182.04445f * (*(BattleCutRecord * *)&battle_cut_record)->target.y));
            render_matrix_translate(0, (*(BattleCutRecord * *)&battle_cut_record)->rotation.x, (*(BattleCutRecord * *)&battle_cut_record)->rotation.y,
                        (*(BattleCutRecord * *)&battle_cut_record)->rotation.z);
            render_matrix_rotate_zyx(0, (int)(182.04445f * (*(BattleCutRecord * *)&battle_cut_record)->rate_vec.x),
                        (int)(182.04445f * (*(BattleCutRecord * *)&battle_cut_record)->rate_vec.y),
                        (int)(182.04445f * (*(BattleCutRecord * *)&battle_cut_record)->rate_vec.z));
            render_matrix_rotate_z(0, (int)(182.04445f * (*(BattleCutRecord * *)&battle_cut_record)->roll));
        }
        render_matrix_scale(0, container->scale.x, container->scale.y, container->scale.z);

        if (payload->flags & 0x80000000) {
            if (payload->secondary) {
                if (visibility > -1.0f) {
                    battle_model_dispatch_op3_scalar_alt(HOST(payload->resource), payload->inline_primary, payload->inline_secondary,
                                payload->position, container->mode);
                }
            } else if ((((Entry *)HOST(payload->entries))[index].flags & 0x00200000) ||
                       (((Entry *)HOST(payload->entries))[payload->previous_index].flags & 0x00200000)) {
                if (visibility > -1.0f) {
                    battle_model_dispatch_op2(HOST(payload->resource), payload->inline_primary, container->mode,
                                payload->position);
                }
            } else {
                if (visibility > -1.0f) {
                    battle_model_dispatch_op2_scalar(HOST(payload->resource), payload->inline_primary, payload->position,
                                container->mode);
                }
            }
            payload->position += payload->step;
            if (payload->position > 1.0f) {
                payload->position = 1.0f;
            }
        } else if (payload->animation) {
            if (payload->secondary) {
                if (visibility > -1.0f) {
                    battle_model_dispatch_op3_scalar(HOST(payload->resource), HOST(payload->animation), HOST(payload->secondary),
                                payload->position, container->mode);
                }
            } else {
                if (visibility > -1.0f) {
                    battle_model_dispatch_op2_scalar_alt(HOST(payload->resource), HOST(payload->animation), payload->position,
                                container->mode);
                }
                if (payload->flags & 0x02000000) {
                    battle_character_draw_shadow_pass(object, payload, container);
                }
            }
            ((void (*)(SkiesTask *, s16))battle_cut_advance_animation_frame)(object, index);
        } else {
            battle_model_dispatch_op1(HOST(payload->resource), container->mode);
            payload->changed = 1;
        }
        battle_character_pop_draw_context();
    }
    render_matrix_pop();

    if (payload->changed && (payload->flags & 1)) {
        payload->flags &= ~1u;
        battle_character_restart_looping_motion(object);
    }
}

/* --- 0x80065F1C: per-frame handler of a kind-15 battle cut object --- */

/*
 * Departure from the decomp: the battle object keeps its model reference in retail layout
 * (battle_object.h): its handle (+0x10, a host registry node whose resource entry
 * table, retail +0x30, is at host +0x38 in battle_resource.h) is a guest address,
 * so its state stays the host pointer at +0x50 where the decomp's pointer would
 * move it to +0x58.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Steps its states: after two idle frames it starts its motion (battle_character_restart_looping_motion) and
 * loads its match list from the model's resource table (battle_match_dispatch_entry_table), waits for
 * flag 0x40000 to clear, marks itself done (+0x134) and parks in state 7; in state
 * 9 it counts down +0x1F8 and then sets flag 0x400000. Otherwise it counts down
 * +0x138 and draws the object (battle_cut_draw_character).
 */

/*
 * Kind-15 battle object task (effect_character_kind_callbacks entry 15): steps states
 * 0 -> 1 -> 2 (start transition and action list) -> 3 (wait for flag
 * 0x40000) -> 4 -> 7, counts down in state 9, and draws each frame
 * through battle_cut_draw_character.
 */
void battle_cut_object_task(const BattleCutObjectTaskArg* task) {
    BattleCutObjectTaskPayload* payload = task->field_24->field_4c;

    switch (payload->state) {
        case 0:
            payload->state = 1;
            break;
        case 1:
            payload->state = 2;
            break;
        case 2:
            battle_character_restart_looping_motion(task);
            battle_match_dispatch_entry_table(task, ((BattleResourceNode *)HOST(task->field_24->field_10))->table_38);
            payload->state = 3;
            break;
        case 3:
            if (!(payload->flags & 0x00040000)) {
                payload->state = 4;
            }
            break;
        case 4:
            payload->field_134 = 1;
            payload->state = 7;
            break;
        case 9:
            if (payload->field_1f8 == 0) {
                u32 flags = payload->flags;
                /* Sets flag 0x00400000. */
                flags |= 0x40 << 16;
                payload->flags = flags;
            } else {
                payload->field_1f8--;
            }
            return;
    }

    if (payload->field_138 != 0) {
        payload->field_138--;
    }
    ((void (*)(const BattleCutObjectTaskArg *, s16))battle_cut_draw_character)(task, payload->field_E4);
}

/* --- 0x80066028: per-frame handler of the camera-cut partner character --- */

/*
 * Departure from the decomp: the battle object keeps its model reference in retail layout
 * (battle_object.h): its handle (+0x10, a host registry node whose resource entry
 * table, retail +0x30, is at host +0x38 in battle_resource.h) is a guest address
 * and its state stays the host pointer at +0x50; the 0x29C battle state keeps
 * retail layout, so the acting member's owner task (+0x1DC) is a guest address.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 places the character beside the acting member (battle_object_table_float_pair on its owner,
 * the grid word from battle_setup), starts its motion, loads its match list from
 * the model's resource table (battle_match_dispatch_entry_table, battle_match_dispatch_temporary_selectors) and plays the cut's motion
 * or its own; state 2 fades the cut timer in and then picks its next action; state
 * 1 waits for the motion; state 3 marks it done. Every frame draws it
 * (battle_cut_draw_character).
 */

void battle_cut_partner_task(BattleCutPartnerTaskObject *object)
{
    BattleCutPartnerTaskContainer *container;
    BattleCutPartnerTaskPayload *payload;
    BattleState *target;
    s16 result;
    s16 slot;

    container = object->field_24;
    payload = container->field_4C;
    target = ((BattleCutPartnerTaskObject * (*)(s8))battle_character_find_by_id_or_first)((s8)(*(BattleCutRecord * *)&battle_cut_record)->index)->field_24->field_4C;
    switch (payload->state_12) {
    case 0:
        battle_object_table_float_pair((BattleCutPartnerTaskObject *)HOST(target->owner_1DC), &container->position_1C.x, &container->position_1C.z);
        battle_vector_copy(&container->position_1C, &payload->position_F8);
        if (target->owner_1DC != 0) {
            container->field_2C = battle_setup.slots[target->slot].facing;
        }
        battle_character_restart_looping_motion(object);
        battle_match_dispatch_entry_table(object, ((BattleResourceNode *)HOST(object->field_24->field_10))->table_38);
        result = battle_match_dispatch_temporary_selectors(object, 0x1E, 0, ((BattleResourceNode *)HOST(object->field_24->field_10))->table_38);
        battle_character_seed_motion_scalars(object);
        if (battle_debug_root != 0) {
            payload->state_12 = 2;
            break;
        }
        if (result == 0) {
            if ((*(BattleCutRecord * *)&battle_cut_record)->command_8E == -1) {
                battle_character_start_action_motion(object, 2, -1);
            } else {
                battle_character_start_action_motion(object, 0x1D, (*(BattleCutRecord * *)&battle_cut_record)->command_8E);
            }
            payload->state_12 = 2;
            payload->flags_F0 |= 0x80000000;
        } else {
            payload->flags_F0 |= 0x10000000U;
            payload->state_12 = 2;
            payload->flags_F0 |= 0x80000000;
        }
        /* fall through */
    case 2:
        (*(BattleCutRecord * *)&battle_cut_record)->fade_6C += 0.05f;
        if ((*(BattleCutRecord * *)&battle_cut_record)->fade_6C >= 0.0f) {
            (*(BattleCutRecord * *)&battle_cut_record)->fade_6C = 0.0f;
            payload->flags_F0 &= ~0x80000000;
            (*(BattleCutRecord * *)&battle_cut_record)->flags_7C &= ~0x10000000U;
            if (battle_actor_choose_record_for_motion(object, 1, &slot, -1) == 2) {
                battle_actor_start_motion(object, slot);
                payload->state_12 = 1;
            } else {
                battle_character_restart_looping_motion(object);
                payload->state_12 = 3;
            }
        }
        break;
    case 1:
        if (battle_actor_pending_bit31_done(object) != 0) {
            battle_character_restart_looping_motion(object);
            payload->state_12 = 3;
        }
        break;
    case 3:
        payload->field_134 = 1;
        break;
    case 4:
        break;
    }
    switch (payload->state_12) {
    case 2:
        ((void (*)(BattleCutPartnerTaskObject *, s16))battle_cut_draw_character)(object, payload->field_E6);
        break;
    default:
        ((void (*)(BattleCutPartnerTaskObject *, s16))battle_cut_draw_character)(object, payload->field_E4);
        break;
    }
}

/* --- 0x800662BC: per-frame handler of the camera-cut lead character --- */

/*
 * Departure from the decomp: the battle object keeps its model reference in retail layout
 * (battle_object.h, not included here since the unit names its own BattleCutLeadTaskBattleState):
 * its handle (+0x10, a host registry node whose resource entry table, retail +0x30,
 * is at host +0x38 in battle_resource.h) is a guest address, so its state stays the
 * host pointer at +0x50 where the decomp's pointer would move it to +0x58.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Follows the acting member the cut names (battle_character_find_by_id_or_first): retries the loader until
 * the character is ready, takes the member's group and the cut's group flag, waits
 * for the member's signal (flag 0x40 and the mode's condition), turns the cut
 * camera (battle_cut_record) from the member's angle, plays the cut's action or its own
 * (battle_actor_choose_record_for_motion), runs the model resource's sequence (battle_record_find_entry_30032) and its timer,
 * plays the match list (battle_match_dispatch_entry_table), then follows the camera or the partner
 * (battle_cut_camera_sync_yaw) until battle_actor_move_finished reports done.
 */

void battle_cut_lead_task(BattleCutLeadTaskObject *object)
{
    BattleState *state;
    s32 eligible;
    BattleObject *other_actor;
    BattleCutLeadTaskObject *other;
    BattleObject *actor;
    BattleState *other_state;
    s32 in_range;
    s32 reached;
    s8 ready;
    s8 result;
    s16 slot;
    s16 steps;
    f32 distance;
    f32 step;
    f32 target;
    f32 current;
    f32 new_angle;
    f32 old_angle;
    f32 angle;

    actor = object->actor_24;
    state = actor->state;
    eligible = 0;
    if (battle_actor_id_is_current(state->slot)) {
        eligible = 1;
    }
    other = battle_character_find_by_id_or_first((s8)(*(BattleCutRecord * *)&battle_cut_record)->index);
    other_actor = other->actor_24;
    other_state = other_actor->state;

    switch (state->event_step) {
    case 0:
        state->flags_F0 &= ~0x10000000;
        state->flags_F0 &= ~0x40;
        if (eligible && (*(struct { u8 pad_00[0x68]; u32 busy_68; } *)&battle_state).busy_68 == 0) {
            if (battle_registry_resources_loaded()) {
                state->event_step = 1;
            } else {
                battle_wait_fallback_hook_empty();
                break;
            }
        } else {
            state->event_step = 1;
        }
        /* fall through */
    case 1:
        if (!(other_state->flags_F0 & 0x02000000)) {
            state->secondary_04 = other_state->secondary_04;
            switch (state->event) {
            case 4:
            case 5:
            case 8:
                in_range = 1;
                break;
            default:
                in_range = 0;
                break;
            }
            if (in_range && battle_debug_root == 0) {
                if (battle_slots[other_state->secondary_04].kind_08) {
                    (*(BattleCutRecord * *)&battle_cut_record)->flags_7C_s32 |= 0x80000000;
                } else {
                    (*(BattleCutRecord * *)&battle_cut_record)->flags_7C_s32 &= ~0x80000000;
                }
            }
            state->event_step = 2;
        }
        break;

    case 2:
        ready = 0;
        if (other_state->flags_F0 & 0x40) {
            switch (state->event) {
            case 11:
            case 12:
            case 32:
                if (other_state->timer_138 == 0) {
                    ready = 1;
                }
                break;
            case 15:
                if (!(other_state->flags_EC & 0x20000000)) {
                    ready = 1;
                }
                break;
            default:
                ready = 1;
                break;
            }
        }
        if (ready != 1) {
            break;
        }
        (*(BattleCutRecord * *)&battle_cut_record)->angle = actor->ref.rotation[1];
        battle_character_seed_motion_scalars(object);
        if (battle_scene_node_transfer_to_target(other, object)) {
            step = state->yaw_step;
            target = state->yaw_target;
            current = state->yaw;
            if (step > 0.0f) {
                distance = target - current;
            } else {
                distance = current - target;
            }
            steps = (f32)fn_8026216C(distance / (f32)__fabs(step));
            if (steps > 0) {
                (*(BattleCutRecord * *)&battle_cut_record)->spin = (*(BattleCutRecord * *)&battle_cut_record)->target.y / (f32)steps;
            } else {
                (*(BattleCutRecord * *)&battle_cut_record)->spin = 0.0f;
            }
            switch (battle_actor_choose_record_for_motion(object, 3, &slot, -1)) {
            case 2:
                battle_actor_start_motion(object, slot);
                state->event_step = 6;
                break;
            case 1:
                battle_character_start_action_motion(object, 3, -1);
                /* fall through */
            default:
                state->event_step = 3;
                break;
            }
        } else {
            switch (state->event) {
            case 2:
            case 11:
            case 13:
            case 16:
            case 32:
                new_angle = (360.0f / 65536.0f) * (f32)actor->ref.rotation[1];
                old_angle = (360.0f / 65536.0f) * (f32)(*(BattleCutRecord * *)&battle_cut_record)->angle;
                if (new_angle > old_angle) {
                    (*(BattleCutRecord * *)&battle_cut_record)->target.y -= new_angle - old_angle;
                    while ((*(BattleCutRecord * *)&battle_cut_record)->target.y < 0.0f) {
                        (*(BattleCutRecord * *)&battle_cut_record)->target.y += 360.0f;
                    }
                } else {
                    (*(BattleCutRecord * *)&battle_cut_record)->target.y += old_angle - new_angle;
                    while ((*(BattleCutRecord * *)&battle_cut_record)->target.y > 360.0f) {
                        (*(BattleCutRecord * *)&battle_cut_record)->target.y -= 360.0f;
                    }
                }
                break;
            }
            switch (state->event) {
            case 4:
            case 5:
            case 8:
                in_range = 1;
                break;
            default:
                in_range = 0;
                break;
            }
            if (in_range) {
                angle = (*(BattleCutRecord * *)&battle_cut_record)->target.y;
                if (0.0f <= angle && angle < 270.0f) {
                    (*(BattleCutRecord * *)&battle_cut_record)->speed = 90.0f + angle;
                } else if (270.0f <= angle && angle <= 360.0f) {
                    (*(BattleCutRecord * *)&battle_cut_record)->speed = angle - 270.0f;
                } else {
                    while ((*(BattleCutRecord * *)&battle_cut_record)->target.y > 360.0f) {
                        (*(BattleCutRecord * *)&battle_cut_record)->target.y -= 360.0f;
                    }
                    while ((*(BattleCutRecord * *)&battle_cut_record)->target.y < 0.0f) {
                        (*(BattleCutRecord * *)&battle_cut_record)->target.y += 360.0f;
                    }
                    angle = (*(BattleCutRecord * *)&battle_cut_record)->target.y;
                    if (0.0f <= angle && angle < 270.0f) {
                        (*(BattleCutRecord * *)&battle_cut_record)->speed = 90.0f + angle;
                    } else if (270.0f <= angle && angle <= 360.0f) {
                        (*(BattleCutRecord * *)&battle_cut_record)->speed = angle - 270.0f;
                    }
                }
                state->event_step = 4;
                break;
            }
            switch (state->event) {
            case 26:
            case 27:
            case 28:
                in_range = 1;
                break;
            default:
                in_range = 0;
                break;
            }
            if (!in_range) {
                if (state->event != 2 || (*(BattleCutRecord * *)&battle_cut_record)->command_8E == -1) {
                    result = battle_actor_choose_record_for_motion(object, state->event, &slot, state->event_alternate);
                } else {
                    result = battle_actor_choose_record_for_motion(object, 0x1D, &slot, (*(BattleCutRecord * *)&battle_cut_record)->command_8E);
                }
            } else {
                result = 1;
            }
            switch (result) {
            case 2:
                battle_actor_start_motion(object, slot);
                state->event_step = 7;
                break;
            default:
                if (state->event != 2 || (*(BattleCutRecord * *)&battle_cut_record)->command_8E != -1) {
                    battle_character_restart_looping_motion(object);
                    switch (state->event) {
                    case 26:
                    case 27:
                    case 28:
                        in_range = 1;
                        break;
                    default:
                        in_range = 0;
                        break;
                    }
                    if (in_range == 1) {
                        (*(BattleCutRecord * *)&battle_cut_record)->rotation.x = 0.0f;
                        (*(BattleCutRecord * *)&battle_cut_record)->target.x = 0.0f;
                        (*(BattleCutRecord * *)&battle_cut_record)->rate_vec.x = 0.0f;
                        (*(BattleCutRecord * *)&battle_cut_record)->rotation.y = 0.0f;
                        (*(BattleCutRecord * *)&battle_cut_record)->target.y = 0.0f;
                        (*(BattleCutRecord * *)&battle_cut_record)->rate_vec.y = 0.0f;
                        (*(BattleCutRecord * *)&battle_cut_record)->rotation.z = 0.0f;
                        (*(BattleCutRecord * *)&battle_cut_record)->target.z = 0.0f;
                        (*(BattleCutRecord * *)&battle_cut_record)->rate_vec.z = 0.0f;
                        (*(BattleCutRecord * *)&battle_cut_record)->height = 0.0f;
                    }
                }
                state->event_step = 9;
                break;
            }
        }
        if (state->event != 12) {
            break;
        }
        battle_character_restart_looping_motion(object);
        state->event_step = 9;
        /* retail branches over cases 6, 3, 4, 5 and 7 into case 9 */
        goto load_timer;

    case 6:
        if (battle_actor_pending_bit31_done(object)) {
            battle_character_start_action_motion(object, 3, -1);
            state->event_step = 3;
        }
        break;

    case 3:
        reached = float_step_toward_limit(&state->yaw, state->yaw_target, state->yaw_step);
        if ((*(BattleCutRecord * *)&battle_cut_record)->spin != 0.0f) {
            float_step_toward_limit(&(*(BattleCutRecord * *)&battle_cut_record)->target.y, 0.0f, -(*(BattleCutRecord * *)&battle_cut_record)->spin);
        }
        if (reached == 1) {
            actor->ref.rotation[1] = (s32)((65536.0f / 360.0f) * state->yaw_target);
            (*(BattleCutRecord * *)&battle_cut_record)->target.y = 0.0f;
            switch (state->event) {
            case 4:
            case 5:
            case 8:
                in_range = 1;
                break;
            default:
                in_range = 0;
                break;
            }
            if (in_range) {
                (*(BattleCutRecord * *)&battle_cut_record)->speed = 90.0f;
                state->event_step = 4;
                break;
            }
            switch (battle_actor_choose_record_for_motion(object, state->event, &slot, state->event_alternate)) {
            case 2:
                battle_actor_start_motion(object, slot);
                state->event_step = 7;
                break;
            case 1:
                battle_character_restart_looping_motion(object);
                /* fall through */
            default:
                state->event_step = 9;
                break;
            }
        } else {
            actor->ref.rotation[1] = (s32)((65536.0f / 360.0f) * state->yaw);
        }
        break;

    case 4:
        if ((*(BattleCutRecord * *)&battle_cut_record)->speed <= 0.0f) {
            (*(BattleCutRecord * *)&battle_cut_record)->speed = 360.0f;
        }
        angle = (*(BattleCutRecord * *)&battle_cut_record)->target.y;
        if (0.0f <= angle && angle < 270.0f) {
            (*(BattleCutRecord * *)&battle_cut_record)->target.y = angle - (*(BattleCutRecord * *)&battle_cut_record)->speed / 10.0f;
            if ((*(BattleCutRecord * *)&battle_cut_record)->target.y <= 0.0f) {
                (*(BattleCutRecord * *)&battle_cut_record)->target.y += 360.0f;
            }
        } else {
            (*(BattleCutRecord * *)&battle_cut_record)->target.y -= (*(BattleCutRecord * *)&battle_cut_record)->speed / 10.0f;
            if ((*(BattleCutRecord * *)&battle_cut_record)->target.y <= 270.0f) {
                (*(BattleCutRecord * *)&battle_cut_record)->target.y = 270.0f;
                state->event_step = 5;
            }
        }
        break;

    case 5:
        (*(BattleCutRecord * *)&battle_cut_record)->rate_vec.y += 9.0f;
        if ((*(BattleCutRecord * *)&battle_cut_record)->rate_vec.y >= 90.0f) {
            (*(BattleCutRecord * *)&battle_cut_record)->rate_vec.y = 90.0f;
            result = battle_actor_choose_record_for_motion(object, state->event, &slot, state->event_alternate);
            (*(BattleCutRecord * *)&battle_cut_record)->phase_88 = 4;
            switch (result) {
            case 2:
                battle_actor_start_motion(object, slot);
                state->event_step = 7;
                break;
            case 1:
                battle_character_restart_looping_motion(object);
                /* fall through */
            default:
                state->event_step = 9;
                break;
            }
        }
        break;

    case 7:
        if (battle_actor_pending_bit31_done(object)) {
            battle_character_restart_looping_motion(object);
            state->event_step = 9;
        }
        break;

    case 9:
    load_timer:
        state->timer_138 = other_state->timer_138;
        state->timer_138 = battle_record_find_entry_30032(object, ((BattleResourceNode *)HOST(object->actor_24->ref.resource_node))->table_38);
        state->event_step = 10;
        /* fall through */
    case 10:
        if (state->timer_138 != 0) {
            state->timer_138--;
            break;
        }
        state->event_step = 11;
        /* fall through */
    case 11:
        state->flags_F0 |= 0x10000000;
        state->event_step = 12;
        switch (state->event) {
        case 12:
            actor->ref.rotation[1] = other_actor->ref.rotation[1];
            break;
        case 6:
        case 19:
            (*(BattleCutRecord * *)&battle_cut_record)->speed = (*(BattleCutRecord * *)&battle_cut_record)->target.y / 5.0f;
            break;
        }
        if (!((*(BattleCutRecord * *)&battle_cut_record)->flags_7C_s32 & 0x80000000) && (*(BattleCutRecord * *)&battle_cut_record)->view_94 >= 9 &&
            (*(BattleCutRecord * *)&battle_cut_record)->view_94 <= 14) {
            battle_match_set_group_filter(5);
        }
        battle_match_dispatch_entry_table(object, ((BattleResourceNode *)HOST(object->actor_24->ref.resource_node))->table_38);
        battle_match_set_group_filter(0);
        /* fall through */
    case 12:
        if (state->flags_EC & 0x80000000) {
            state->flags_EC &= ~0x80000000;
            battle_character_restart_looping_motion(object);
        }
        if ((*(BattleCutRecord * *)&battle_cut_record)->lock != -1) {
            break;
        }
        switch (state->event) {
        case 6:
        case 19:
            (*(BattleCutRecord * *)&battle_cut_record)->target.y -= (*(BattleCutRecord * *)&battle_cut_record)->speed;
            if ((*(BattleCutRecord * *)&battle_cut_record)->target.y <= 0.0f) {
                (*(BattleCutRecord * *)&battle_cut_record)->target.y = 0.0f;
            }
            break;
        case 2:
            if ((*(BattleCutRecord * *)&battle_cut_record)->command_8E == 4) {
                actor->ref.rotation[1] = other_actor->ref.rotation[1];
                (*(BattleCutRecord * *)&battle_cut_record)->target.y = 0.0f;
            }
            break;
        default:
            battle_cut_camera_sync_yaw(object, other);
            break;
        }
        result = battle_actor_move_finished(object);
        if (result != 0 && state->event == 12) {
            (*(BattleCutRecord * *)&battle_cut_record)->flags_7C_s32 |= 0x20000000;
        }
        switch (result) {
        case 2:
            if ((*(BattleCutRecord * *)&battle_cut_record)->command_8E == -1) {
                result = battle_actor_choose_record_for_motion(object, 2, &slot, -1);
            } else {
                result = battle_actor_choose_record_for_motion(object, 0x1D, &slot, (*(BattleCutRecord * *)&battle_cut_record)->command_8E);
            }
            switch (result) {
            case 1:
            case 2:
                if ((*(BattleCutRecord * *)&battle_cut_record)->command_8E == -1) {
                    battle_character_start_action_motion(object, 2, -1);
                } else {
                    battle_character_start_action_motion(object, 0x1D, (*(BattleCutRecord * *)&battle_cut_record)->command_8E);
                }
                state->event_step = 13;
                break;
            default:
                state->event_step = 17;
                break;
            }
            break;
        case 1:
            state->event_step = 17;
            break;
        }
        break;

    case 13:
    case 17:
        if (!(state->flags_EC & 0x80000)) {
            if (state->flags_F0 & 0x4000) {
                state->flags_F0 &= ~0x4000;
            }
        } else {
            state->flags_EC &= ~0x80000;
        }
        if (!(state->flags_EC & 0x40000)) {
            if (battle_mode_result_code() != 5) {
                state->action_ended = 1;
                switch (state->event) {
                case 4:
                case 5:
                case 8:
                case 16:
                    in_range = 1;
                    break;
                default:
                    in_range = 0;
                    break;
                }
                if (in_range) {
                    if (state->event_step == 13) {
                        state->event_step = 15;
                    } else {
                        state->event_step = 16;
                    }
                } else {
                    state->event_step = 14;
                }
            } else {
                state->event_step = 14;
            }
        } else {
            state->flags_EC |= 0x10;
            state->event_step = 16;
        }
        break;

    case 16:
        if ((*(BattleCutRecord * *)&battle_cut_record)->command_8E == -1) {
            result = battle_actor_choose_record_for_motion(object, 2, &slot, -1);
        } else {
            result = battle_actor_choose_record_for_motion(object, 0x1D, &slot, (*(BattleCutRecord * *)&battle_cut_record)->command_8E);
        }
        if (result) {
            battle_actor_start_motion(object, slot);
            state->event_step = 8;
        } else {
            state->event_step = 14;
        }
        break;

    case 8:
        if (battle_actor_pending_bit31_done(object)) {
            if ((*(BattleCutRecord * *)&battle_cut_record)->command_8E == -1) {
                battle_character_start_action_motion(object, 2, -1);
            } else {
                battle_character_start_action_motion(object, 0x1D, (*(BattleCutRecord * *)&battle_cut_record)->command_8E);
            }
            state->event_step = 15;
        }
        break;

    case 14:
    case 15:
        state->flags_EC |= 0x20000;
        break;
    }

    switch (state->event_step) {
    case 0:
        ((void (*)(BattleCutLeadTaskObject *, s16))battle_cut_draw_character)(object, state->previous_record_index);
        break;
    default:
        if (state->flags_EC & 1) {
            ((void (*)(BattleCutLeadTaskObject *, s16))battle_cut_draw_character)(object, state->record_E6);
        } else {
            ((void (*)(BattleCutLeadTaskObject *, s16))battle_cut_draw_character)(object, state->record_index);
        }
        break;
    case 3:
    case 13:
    case 15:
        ((void (*)(BattleCutLeadTaskObject *, s16))battle_cut_draw_character)(object, state->record_E6);
        break;
    }

    if ((battle_debug_flags & 0x10000000) && eligible) {
        battle_resources_ready();
    }
}

/* --- 0x800670E4: find a battle character's record for an action and install its per-frame callback --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail
 * layout (battle_object.h): its records (+0xDC) are a guest address and its
 * callback (+0xE0) is a retail function address, so the callback taken from the
 * host table effect_character_kind_callbacks is stored with GUEST().
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Walks the state's records (ended by kind 3) for the first one of `type` (types
 * 0x18, 0x19, 0x1D, 0x1E also match `alternate` at +0x0C) and, unless probing,
 * installs the callback effect_character_kind_callbacks names for it; returns its index. With no
 * record, types 0xE and 0x25 install callbacks 13 and 14 and return 0; otherwise
 * -1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Find the entry for (type, alternate) in the record's kind-3-terminated
 * entry table; unless probe_only, install that entry's callback. */
s32 battle_character_install_action_callback(BattleObject *outer, int type_wide, int alternate_wide, int probe_only_wide) {
    /* skies: narrowed on entry, as on PowerPC */
    s16 type = (s16)type_wide;
    s16 alternate = (s16)alternate_wide;
    s8 probe_only = (s8)probe_only_wide;
    BattleState *record = outer->state;
    BattleCharacterInstallActionCallbackEntry *entries = (BattleCharacterInstallActionCallbackEntry *)HOST(record->records);
    s32 index;

    for (index = 0; entries[index].kind_02 != 3; index++) {
        if (type == entries[index].type_00) {
            switch (type) {
            case 0x18:
            case 0x19:
            case 0x1D:
            case 0x1E:
                if (alternate == entries[index].alternate_0C) {
                    if (probe_only == 0) {
                        record->event_handler = GUEST((void *)((ActorCallback *)&effect_character_kind_callbacks)[entries[(s16)index].callback_index_04]);
                    }
                    return index;
                }
                break;
            default:
                if (probe_only == 0) {
                    record->event_handler = GUEST((void *)((ActorCallback *)&effect_character_kind_callbacks)[entries[(s16)index].callback_index_04]);
                }
                return index;
            }
        }
    }
    if (type == 0xE && probe_only == 0) {
        record->event_handler = GUEST((void *)((ActorCallback *)&effect_character_kind_callbacks)[13]);
        return 0;
    }
    if (type == 0x25 && probe_only == 0) {
        record->event_handler = GUEST((void *)((ActorCallback *)&effect_character_kind_callbacks)[14]);
        return 0;
    }
    return -1;
}

/* --- 0x8006721C: pick the cut character's next action from its partner's --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout
 * (battle_object.h): its records (+0xDC) are a guest address, which the host view
 * would move to +0xE0 along with every later field.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Compares the character's action with its partner's (the cut record's +0x90
 * member): a partner in action 0x33 makes it take action 2 once; otherwise, when a
 * transition is allowed, it maps the partner's action to its own (grid moves, hits
 * and guards by the partner's state, special types by their alternate), lets
 * battle_actor_substitute_action adjust it, finds the record (battle_character_install_action_callback, with fallbacks for 5, 8 and
 * 0x13) and switches to it when the action or the record's flags call for it,
 * marking the partner for actions 4, 5 and 8. Returns 1 when it switched.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline s32 is_special_type(int type_wide)
{
    s16 type = (s16)type_wide; /* skies: narrowed on entry, as on PowerPC */
    switch (type) {
    case 0x1A:
    case 0x1B:
    case 0x1C:
        return 1;
    default:
        return 0;
    }
}

s32 battle_cut_pick_next_action(SkiesTask *source)
{
    s16 next_type;
    s16 alternate = -1;
    BattleObject * const outer = ((BattleObject *)TASK_SLOT0(source));
    BattleState * const current = outer->state;
    SkiesTask *target_source;
    BattleObject *target_outer;
    BattleState *target;
    s16 result;

    target_source = battle_character_find_by_id_or_first((s8)(*(BattleCutRecord * *)&battle_cut_record)->index);
    target_outer = ((BattleObject *)TASK_SLOT0(target_source));
    target = target_outer->state;

    if (current->event == 0xC && target->value_20 == 0x33 &&
        !((*(BattleCutRecord * *)&battle_cut_record)->flags_7C & 0x04000000u)) {
        result = ((s16 (*)(BattleObject *, s16, s16, s32))battle_character_install_action_callback)(outer, 2, 0, 0);
        (*(BattleCutRecord * *)&battle_cut_record)->flags_7C |= 0x04000000u;
        if (result >= 0) {
            current->previous_event = current->event;
            current->event = 2;
            current->event_step = 0;
            current->previous_record_index = current->record_index;
            current->record_index = result;
            current->action_ended = 0;
            current->flags_EC &= 0x7FFFFFFFu;
            battle_character_restart_looping_motion(source);
        }
        return 0;
    }

    if (is_special_type(target->event) == 1 &&
        is_special_type(current->event) == 0) {
        (*(BattleCutRecord * *)&battle_cut_record)->flags_7C &= ~0x04000000u;
    } else {
        s16 current_type;
        s16 target_type;
        BattleCutRecord *transition_state;

        (*(BattleCutRecord * *)&battle_cut_record)->flags_7C &= ~0x04000000u;
        if (current->action_ended == 0 ||
            (transition_state = (*(BattleCutRecord * *)&battle_cut_record))->active == 1) {
            goto transition_failed;
        }
        current_type = current->event;
        target_type = target->event;
        if (current_type == target_type && target->action_ended != 0) {
            goto transition_failed;
        }
        if (current_type == 0xC &&
            (target_type == 0xB || target_type == 0x20)) {
            goto transition_failed;
        }
        if ((transition_state->flags_7C & 0x40000000u) &&
            target_type != 0xE && is_special_type(target_type) != 1) {
            goto transition_failed;
        }
    }
    goto transition_allowed;

transition_failed:
    return 0;

transition_allowed:

    if (current->flags_EC & 0x40000000u) {
        s32 target_type = target->event;

        next_type = (s16)target_type;
        if (target_type < 0x1D) {
            switch (target_type) {
            case 0x15:
            case 0x16:
            case 0x17:
            case 0x18:
            case 0x19:
                goto lower_type_selected;
            }
        } else {
            if (target_type >= 0x1F) {
                goto default_type_selected;
            }
            goto alternate_type_selected;
        }
        goto default_type_selected;

    lower_type_selected:
        next_type = 0x10;
        alternate = -1;
        goto transition_type_selected;

    alternate_type_selected:
        alternate = target->scripted_event_alternate;
        goto transition_type_selected;

    default_type_selected:
        alternate = -1;
        goto transition_type_selected;
    } else {
        s16 current_type;

        next_type = target->event;
        current_type = current->event;
        if ((current_type == 0xB || current_type == 0x20) &&
            next_type != current_type) {
            current->flags_EC &= ~0x20u;
        }

        switch (next_type) {
        case 9:
        case 10:
            next_type = 2;
            break;
        case 4:
        case 5:
            if (battle_actor_state_allows_mode(target_source) == 1) {
                next_type = 2;
            }
            break;
        case 11:
        case 32:
            if (battle_actor_state_allows_mode(target_source) == 1) {
                next_type = 2;
                break;
            }
            if (target->flags_50 & 0x40000000u) {
                next_type = 0xB;
                break;
            }
            result = battle_object_mode_from_status_bits(target);
            switch (result) {
            case 0:
            default:
                switch (target->event_step) {
                case 2:
                case 4:
                case 6:
                    next_type = 2;
                    break;
                default:
                    if (target->flags_F4 & 0x80000000u) {
                        next_type = 0xC;
                    }
                    break;
                }
                break;
            case 1:
                current->flags_EC |= 0x20u;
                next_type = 2;
                break;
            case 2:
                next_type = 0xC;
                break;
            }
            break;
        case 0x15:
        case 0x16:
        case 0x17:
        case 0x18:
        case 0x19:
            next_type = 0x10;
            alternate = -1;
            break;
        case 0x1E:
            alternate = battle_slot_capability_code(target);
            switch (alternate) {
            case 0x23:
            case 0x24:
            case 0x25:
                next_type = 2;
                break;
            }
            break;
        case 0x1D:
            break;
        default:
            alternate = -1;
            break;
        }
    }

transition_type_selected:
    if (current->event == 0xE && next_type != 0xF) {
        char message[0x44];
        fn_8025CB24(message, battle_cut_message);
        return 0;
    }

    if (battle_debug_root == 0) {
        switch (current->event) {
        case 0x1A:
        case 0x1B:
        case 0x1C:
            return 0;
        }
    }

    result = ((s16 (*)(BattleObject *, s16, s16, s32))battle_character_install_action_callback)(outer, next_type, alternate, 1);
    if (result >= 0) {
        battle_actor_substitute_action(&next_type, &alternate, source);
    }

    result = ((s16 (*)(BattleObject *, s16, s16, s32))battle_character_install_action_callback)(outer, next_type, alternate, 0);
    if (result < 0) {
        switch (next_type) {
        case 5:
        case 8:
            next_type = 4;
            break;
        case 0x13:
            next_type = 6;
            break;
        }
        result = ((s16 (*)(BattleObject *, s16, s16, s32))battle_character_install_action_callback)(outer, next_type, alternate, 0);
    }

    if (result >= 0) {
        s32 changed = 0;
        s32 mark_target;

        if (current->event != next_type) {
            changed = 1;
        }

        if (((RecordEntry *)HOST(current->records))[result].flags_08 & 0x04000000u) {
            changed = 1;
        }
        if ((((RecordEntry *)HOST(current->records))[result].flags_08 & 0x01000000u) &&
            (current->flags_EC & 0x00020000u)) {
            changed = 1;
        }

        if (changed) {
            current->secondary_04_unsigned = target->secondary_04_unsigned;
            current->previous_event = current->event;
            current->event = next_type;
            current->event_alternate = alternate;
            current->event_step = 0;
            current->previous_record_index = current->record_index;
            current->record_index = result;
            if (current->event != 2) {
                current->action_ended = 0;
            }
            switch (current->event) {
            case 4:
            case 5:
            case 8:
                mark_target = 1;
                break;
            default:
                mark_target = 0;
                break;
            }
            if (mark_target != 0) {
                target->flags_EC |= 0x00080000u;
            }
            current->flags_EC &= ~0x00020000u;
            return 1;
        }
    }

    if (current->flags_EC & 0x00008000u) {
        current->flags_EC &= ~0x00008000u;
    }
    return 0;
}

/* --- 0x8006782C: per-frame handler of the battle camera-cut character --- */

/*
 * Departure from the decomp: the battle object keeps its model reference in retail
 * layout (battle_object.h): its handle (+0x10, a host registry node,
 * BattleResourceNode: its records and name are at host +0x30 and +0x10) is a guest
 * address and the state stays the host pointer at +0x50. The 0x29C battle state
 * keeps retail layout: its callback (+0xE0, a retail function address), record
 * tables (+0x154, +0x158; ninja_records_allocate_from_object returns them through a host local) and model
 * (+0x1F4) are guest addresses. The cut record's task word (battle_cut_record +0x00, a
 * u32) holds the task's guest address where the decomp truncates the host pointer.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 loads both record tables from the model, records the height
 * (battle_character_height_above_position), starts mode 1 (battle_character_install_action_callback), allocates the 0x98-byte cut record
 * battle_cut_record with this task and the character's kind, and finds the model name in
 * battle_cut_character_names. State 1 picks the acting member (the first of kind 2, or the last
 * registry entry, whose position it copies) and loads its cut (battle_cut_copy_texture_entry). State
 * 2 updates the cut (battle_cut_pick_next_action), follows the acting member's flag 0x80 and
 * position, and runs the state's callback until flag 0x400000. State 3 detaches,
 * frees the state and kills the task.
 */

void battle_cut_character_task(Fn6782CArg *task) {
    int i;
    const char **name;
    BattleObject *outer = task->outer;
    BattleState *record = outer->state;
    switch (task->state) {
    case 0: {
        f32 temp[3];
        NameTable names;
        BattleState *transition;
        s16 result;
        void *records;
        task->state = 1;
        ninja_records_allocate_from_object(((BattleResourceNode *)HOST(outer->ref.resource_node))->records_30, &records);
        record->model = GUEST(records);
        ninja_records_allocate_from_object(((BattleResourceNode *)HOST(outer->ref.resource_node))->records_30, &records);
        record->resource_158 = GUEST(records);
        record->height = battle_character_height_above_position(record->slot_unsigned, temp);
        record->event = 1;
        transition = outer->state;
        result = ((s16 (*)(BattleObject *, s16, s16, s32))battle_character_install_action_callback)(outer, transition->event, 0, 0);
        if (result >= 0) {
            transition->previous_event = transition->event;
            transition->event_step = 0;
            transition->previous_record_index = transition->record_index;
            transition->record_index = result;
            transition->action_ended = 0;
        }
        record->action_ended = 0;
        outer->ref.mode_44 = 2;
        record->flags_178 &= ~0x700u;
        record->flags_174 |= 0x4000;
        simple_light2_set_gains(0.2f, 0.8f);
        arena_allocate_filled((void **)&(*(BattleCutRecord * *)&battle_cut_record), 0x98, 0);
        /* The cleared field and the name search index share one zero. */
        (*(BattleCutRecord * *)&battle_cut_record)->active_u32 = i = 0;
        (*(BattleCutRecord * *)&battle_cut_record)->lock = -1;
        (*(BattleCutRecord * *)&battle_cut_record)->root_00 = GUEST(task);
        (*(BattleCutRecord * *)&battle_cut_record)->fade_6C = -1.0f;
        record->flags_F0 |= 0x80000000u;
        (*(BattleCutRecord * *)&battle_cut_record)->flags_7C |= 0x10000000u;
        (*(BattleCutRecord * *)&battle_cut_record)->index_92 = (s8)record->slot_unsigned;
        (*(BattleCutRecord * *)&battle_cut_record)->command_8E = -1;
        names = battle_cut_character_names;
        for (name = names.names; i < 16; i++, name++) {
            if (fn_8025EF88(((BattleResourceNode *)HOST(outer->ref.resource_node))->name_10, *name) == 0) {
                (*(BattleCutRecord * *)&battle_cut_record)->view_94 = i;
                break;
            }
        }
        break;
    }
    case 1: {
        int index = 0;
        s16 kind;
        if (battle_debug_root == 0) {
            for (;;) {
                if (battle_slot_characters[index] == 2) {
                    kind = battle_members[index]->weapon_element;
                    (*(BattleCutRecord * *)&battle_cut_record)->index = index;
                    break;
                }
                index++;
            }
        } else {
            for (;;) {
                if (battle_character_tasks[index] == 0) {
                    (*(BattleCutRecord * *)&battle_cut_record)->index = index - 1;
                    break;
                }
                index++;
            }
            battle_character_local_position_to_world(outer->ref.position_xyz, (s8)(*(BattleCutRecord * *)&battle_cut_record)->index);
            battle_character_copy_rotation((char *)outer + 0x28, (s8)(*(BattleCutRecord * *)&battle_cut_record)->index);
            kind = 1;
        }
        ((void (*)(s16))battle_cut_copy_texture_entry)(kind);
        task->state = 2;
    }
    /* Initialization of the selected actor falls through to its first update. */
    case 2: {
        BattleState *current_record;
        BattleObject *current;
        SkiesTask *source;
        BattleObject *source_outer;
        BattleState *source_record;
        void (*callback)(Fn6782CArg *);
        if (battle_debug_root == 0) {
            battle_target_classify_record_flags();
            ((void (*)(s16))battle_cut_copy_texture_entry)(battle_members[(*(BattleCutRecord * *)&battle_cut_record)->index]->weapon_element);
        }
        battle_cut_pick_next_action(task);
        if (record->event == 7) {
            source = battle_character_find_by_id_or_first((s8)(*(BattleCutRecord * *)&battle_cut_record)->index);
            source_record = ((BattleObject *)TASK_SLOT0(source))->state;
            if (((*(BattleCutRecord * *)&battle_cut_record)->command_8E & 3) && source_record->model_1F4) {
                (*(BattleCutRecord * *)&battle_cut_record)->flags_7C |= 0x40000000u;
                (*(BattleCutRecord * *)&battle_cut_record)->phase_88 = 4;
            } else {
                (*(BattleCutRecord * *)&battle_cut_record)->flags_7C &= ~0x40000000u;
                (*(BattleCutRecord * *)&battle_cut_record)->phase_88 = 0;
            }
        }
        current = task->outer;
        callback = (void (*)(Fn6782CArg *))HOST(record->event_handler);
        current_record = current->state;
        source = battle_character_find_by_id_or_first((s8)(*(BattleCutRecord * *)&battle_cut_record)->index);
        source_outer = ((BattleObject *)TASK_SLOT0(source));
        source_record = source_outer->state;
        if (current_record->flags_F0 & 0x80) {
            if (!(source_record->flags_F0 & 0x80)) {
                battle_vector_copy(source_outer->ref.position_xyz, current->ref.position_xyz);
                current_record->flags_F0 &= ~0x80u;
            }
        } else if (source_record->flags_F0 & 0x80) {
            battle_vector_copy(source_outer->ref.position_xyz, current->ref.position_xyz);
            current_record->flags_F0 |= 0x80;
        }
        callback(task);
        if (record->flags_EC & 0x400000) task->state = 3;
        break;
    }
    case 3:
        battle_character_remove_from_registry(task);
        arena_free_list0_clone(record);
        simple_light2_set_gains(0.5f, 0.2f);
        task->field_18 |= 0x40;
        break;
    }
}

/* --- 0x80067CA4: create a battle effect-character object from its records --- */

/*
 * Departure from the decomp: the object is the host battle object (battle_object.h),
 * allocated at sizeof(BattleObject) instead of retail 0x58, with the copied model
 * reference at +0x00 and the state as a host pointer at +0x50. The 0x29C state keeps
 * retail layout, so the records it stores are a guest address. The input is the retail .std
 * record (BattleStdRecord, battle_resource.h), whose call pair and records are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * Finds the first usable record (battle_record_table_first_type0, spinning on none as retail does),
 * creates a task with the effect_character_kind_callbacks callback for the record's kind, allocates the
 * object, copies the source's 0x4C-byte model reference and allocates the state with
 * the records and the record's two values. With battle_debug_root clear the object is
 * registry entry 12; otherwise it takes the first free entry of the twelve. Either
 * way the state's slot is that index and its counter 0.
 */

/* The .std record (retail, battle_resource.h): +0x04 the {node, model reference}
 * pair and +0x0C the records, both guest addresses. */

void battle_effect_character_create(BattleEffectCharacterCreateContext *context)
{
    BattleEffectCharacterCreateRecord *records;
    BattleEffectCharacterCreateObject *object;
    BattleEffectCharacterCreateInner *inner;
    BattleEffectCharacterCreateSource *source;
    BattleEffectCharacterCreateState *state;
    s16 index;
    s8 i;

    records = (BattleEffectCharacterCreateRecord *)HOST(context->records_0C);
    source = (BattleEffectCharacterCreateSource *)HOST(context->call_04);
    index = battle_record_table_first_type0(records);
    while (index < 0) {
    }
    object = task_set_task(task_layer4, effect_character_kind_callbacks[records[index].kind_04]);
    ((void (*)(void *, s32, s32))arena_allocate_filled)(&object->slots[0], sizeof(BattleEffectCharacterCreateInner), 0);
    inner = (BattleEffectCharacterCreateInner *)object->slots[0];
    *(BattleModelRef *)&inner->ref = *(BattleModelRef *)source->lookup_08;
    ((void (*)(void *, s32, s32))arena_allocate_filled)(&inner->state, 0x29C, 0);
    state = inner->state;
    state->records = GUEST(records);
    state->value_128 = records[index].value_14;
    state->value_12C = records[index].value_10;
    if (battle_debug_root == 0) {
        ((BattleEffectCharacterCreateObject * *)&battle_character_tasks)[12] = object;
        state->slot = 12;
        state->id_02 = 0;
    } else {
        for (i = 0; i < 12; i++) {
            if (((BattleEffectCharacterCreateObject * *)&battle_character_tasks)[i] == 0) {
                ((BattleEffectCharacterCreateObject * *)&battle_character_tasks)[i] = object;
                state->slot = i;
                state->id_02 = 0;
                break;
            }
        }
    }
}

/* --- 0x80067DFC: dispatch a record by its halfword pair --- */

/*
 * battle_record_dispatch_key_pair: dispatch a record by its halfword pair.
 *
 * Game: ignores a negative first halfword, packs the second into the key's high half and routes
 *   the supported keys to their resource and player handlers.
 * In: the pair.
 * Out: none.
 * Side effects: as the handlers.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_record_dispatch_key_pair(s16* record) {
    s16 first = record[0];
    s16 second = record[1];

    if (first >= 0) {
        switch ((second << 16) | first) {
        case 0:
            battle_stage_load_entry_records(record);
            break;
        case 1:
            battle_stage_lights_start_from_record(record);
            break;
        case 2:
            battle_stage_node_create_kind4(record);
            break;
        case 3:
            battle_stage_node_create_kind5(record);
            break;
        case 4:
            break;
        case 0x10000:
            battle_effect_character_create(record);
            break;
        }
    }
}

/* --- 0x80067E8C: load a character's .std record table from the registry --- */

/*
 * Departure from the decomp: the file arrived in host byte order (battle_loader_fetch_character_files_task converts it as it
 * loads it; battle_files.h); the record header keeps its retail layout
 * (battle_resource.h, BattleStdRecord), so its records word is a guest address and the
 * {node, model reference} pair handed to the dispatch through its +0x04 word is a
 * BattleStdCall allocated in MEM1 for the call (retail passes a stack address, which has
 * no guest address); the resource node is the host node of battle_resource.h, whose
 * resource table (retail +0x30) is at host +0x38.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Finds or loads the model `suffix` (battle_model_reference_fill, mode 3); none returns. A node loaded
 * just now (one reference, battle_resource_has_single_reference) gets its record table: the registry's
 * "<name>.STD" file (battle_record_table_find_named_payload) is copied into a 0x20-byte record header and count + 1
 * records, the extra one a terminator {0x26, 3}, and freed; the header's dispatch state
 * is reset, the pair attached (battle_resource_attach_dispatch_pair) and the record dispatched (battle_record_dispatch_key_pair); the
 * header becomes the node's table, and battle_resource_load_character_table replaces it with "<name>0.STD"'s
 * resource table, the header in its entry 0. A node already loaded only re-dispatches
 * its table.
 */

void battle_character_load_records_from_registry(s8 *path, const char *suffix)
{
    BattleStdCall *call;
    BattleResourceNode *node;
    BattleModelRef result;
    char short_name[0x20];
    char file_path[0x20];

    node = battle_model_reference_fill(path, suffix, &result, 0, 3);
    if (node == 0) {
        return;
    }

    call = arena_allocate_tracked(sizeof(BattleStdCall));
    call->node_00 = node;
    call->lookup_08 = &result;
    if (battle_resource_has_single_reference(node) != 0) {
        char *body;
        char *image;
        void *object;
        BattleStdRecord *record;
        BattleCharacterLoadRecordsFromRegistryEntry *entries;

        fn_8025F120(short_name, suffix);
        battle_string_strip_extension(short_name);

        fn_8025CB24(file_path, battle_character_load_records_from_registry_format, short_name);
        image = battle_record_table_find_named_payload(file_path);
        object = image;
        record = arena_allocate_tracked(0x20);
        memcpy(record, image, 0x10);
        body = image + 0x10;

        entries = arena_allocate_tracked((record->count_08 + 1) * 0x18);
        memcpy(entries, body, record->count_08 * 0x18);
        entries[record->count_08].type_00 = 0x26;
        entries[record->count_08].subtype_02 = 3;
        arena_free_list0_clone(object);

        record->records_0C = GUEST(entries);
        record->state_10 = -1;
        record->state_12 = -1;
        record->word_14 = 0;
        record->word_18 = 0;
        record->word_1C = 0;
        battle_resource_attach_dispatch_pair(call, record);
        battle_record_dispatch_key_pair(record);
        node->table_38 = record;
        fn_8025F0B0(short_name, battle_registry_name_suffix);
        battle_resource_load_character_table(short_name, &node->table_38);
    } else {
        battle_resource_attach_dispatch_pair(call, node->table_38);
        battle_record_dispatch_key_pair(node->table_38);
    }
    arena_free_list0_clone(call);
}

/* --- 0x8006801C: register Cupil's model set --- */

/*
 * battle_cupil_models_register: register Cupil's model set.
 *
 * Game: takes the model name from battle_cupil_model_name (MA and a number chosen by Fina's weapon), registers
 *   it and its two .STD files and stores the handles in the owner's list after index.
 * In: the owner, index.
 * Out: none.
 * Side effects: writes the owner's list and the resource table.
 * Confirmed: the decompiled source, which calls it the pet model chosen by Fina's weapon
 *   number; not traced in a run
 */
s16 battle_cupil_models_register(SkiesTask *owner, s32 index)
{
    char name[0x28];
    char base[0x20];
    char copy[0x20];
    s32 resolved;

    battle_cupil_model_name(name);
    fn_8025F120(base, name);
    fn_8025F120(copy, name);
    battle_string_strip_extension(base);
    battle_parse_save_command_name(name, &resolved);
    battle_resource_register_id(battle_resource_registry, resolved, resolved);
    ((s32 *)TASK_SLOT0(owner))[index + 1] = resolved;
    index++;
    fn_8025CB24(name, battle_character_load_records_from_registry_format, base);
    battle_registry_register_name(battle_resource_registry, name, resolved);
    ((s32 *)TASK_SLOT0(owner))[index + 1] = resolved;
    index++;
    fn_8025CB24(name, battle_cupil_models_register_format, base);
    battle_registry_register_name(battle_resource_registry, name, resolved);
    ((s32 *)TASK_SLOT0(owner))[index + 1] = resolved;
    index++;
    return index;
}

/* --- 0x80068128: test whether a target is the special model --- */

/*
 * Departure from the decomp: battle_parse_save_command_name writes its parsed value as an s32, and the caller battle_character_reload_model
 * passes the target as an s32, so both are ints here; the decomp kept the value in a
 * `void *` local (battle_parse_save_command_name filled only its low half, leaving the high half
 * undefined) and took the target as a pointer. Signature change:
 * `int battle_target_is_special_model(int target)`, as its caller declares it.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Names the current model (battle_cupil_model_name); unless it is the special name battle_cupil_name,
 * parses it (battle_parse_save_command_name) and returns whether its value equals target; returns 0 for
 * the special name.
 */

int battle_target_is_special_model(int target)
{
    int resolved;
    char name[0x28];

    battle_cupil_model_name(name);
    if (fn_8025EF88(name, ((char *)&battle_cupil_name)) != 0) {
        battle_parse_save_command_name(name, &resolved);
        return target == resolved;
    }

    return 0;
}

/* --- 0x80068190: format the selected model's file name --- */

/*
 * Build the pet model file name "MA%03d.MLD" from Fina's weapon number
 * (record +0xB6, minus 22, valid 10..25, else 10) for the first active
 * party object; writes "" when none.
 */
/*
 * battle_cupil_model_name: format the selected model's file name.
 *
 * Game: finds the first active of twelve objects, takes its model number less 22 (falling back to
 *   10 when out of range) and formats the name; empty when none is active.
 * In: output.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_cupil_model_name(char *name)
{
    char detail[0x100];
    char *strings = battle_cut_texture_prefixes;
    s16 selected = -1;
    int index;

    for (index = 0; index < 12; index++) {
        SkiesTask *object = ((SkiesTask * *)&battle_piece_tasks)[index];

        /* Active party object (type < 4). */
        if (object != 0 && ((BattleCupilModelNameInner *)TASK_SLOT0(object))->state == 2 &&
            ((BattleCupilModelNameInner *)TASK_SLOT0(object))->type < 4) {
            selected = index;
            break;
        }
    }

    if (selected != -1) {
        s16 source_model = battle_members[selected]->weapon;
        s16 model_index = source_model;
        model_index -= 22;

        if (model_index < 10 || model_index > 25) {
            model_index = 10;
            /* "Fina weapon number %d" (Shift-JIS). */
            fn_8025CB24(detail, strings + 0x160, source_model);
            /* "Pet number error:" / "press B on controller 3 to resume"; debug_error_screen_stub is an empty stub in retail. */
            debug_error_screen_stub(strings + 0x174, detail,
                        strings + 0x188, &battle_cupil_name);
        }

        /* "MA%03d.MLD". */
        fn_8025CB24(name, strings + 0x1A4, model_index);
    } else {
        fn_8025CB24(name, &battle_cupil_name);
    }
}

/* --- 0x80068348: convert a stored model number to the model table index --- */

/*
 * battle_cupil_model_index: convert a stored model number to the model table index.
 *
 * Game: returns the +0xB6 halfword less 22 when it is 10 to 25, else reports it and returns the
 *   fallback.
 * In: the record.
 * Out: the index.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_cupil_model_index(int object_index_wide)
{ s16 object_index = (s16)object_index_wide; /* skies: narrowed on entry, as on PowerPC */
    char detail[0x100];
    char *strings = battle_cut_texture_prefixes;
    s16 source_model = battle_members[object_index]->weapon;
    int model_index;

    model_index = source_model - 22;

    if ((s16)model_index < 10 || (s16)model_index > 25) {
        model_index = 10;
        fn_8025CB24(detail, strings + 0x160, source_model);
        debug_error_screen_stub(strings + 0x174, detail,
                    strings + 0x188, &battle_cupil_name);
    }

    return model_index;
}

/* --- 0x800683D8: validate and dispatch a battle action on a target --- */

/*
 * battle_action_dispatch: validate and dispatch a battle action on a target.
 *
 * Game: resets the target's result record, checks the target is present (but for modes 0x1B, 0x1C,
 *   0x27 and 0x2F) and not flagged 0x10, runs the hit check battle_action_validate_target for kinds 1 to 3 where
 *   the weapon or resource asks for it, then calls battle_action_handlers[mode](source, target, kind,
 *   mode).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result and slot records.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s32 battle_action_dispatch(int source_wide, int target_wide, s32 kind, int mode_wide) { s16 source = (s16)source_wide; s16 target = (s16)target_wide; s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    ((BattleActionDispatchState *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->value_44 = -1;
    ((BattleActionDispatchState *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->value_46 = -1;
    ((BattleActionDispatchState *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->value_48 = -1;
    ((BattleActionDispatchState *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->value_4A = -1;
    ((BattleActionDispatchState *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->result_3C = -1;
    if (mode != 0x1B && mode != 0x1C && mode != 0x2F && mode != 0x27 && battle_slot_is_able(target) == 0) {
        return 0;
    }
    if (battle_members[target]->status & 0x10) {
        battle_slots[target].kind_08 = 4;
        return 0;
    }
    if (kind == 1 || kind == 2 || kind == 3) {
        s16 resource;

        battle_slots[source].kind_08 = 1;
        resource = battle_command_records[source].value;
        if (source < 4) {
            MagicRecord *weapon = magic_records + resource;

            if (weapon->kind == 0 && battle_action_validate_target(source, target) == 0) {
                return 0;
            }
        } else {
            EnemyMove *entry = enemy_moves + resource;

            if (entry->spell == 1 && battle_action_validate_target(source, target) == 0) {
                return 0;
            }
        }
    }
    if (kind == 5) {
        EnemyMove *resource = enemy_moves + (battle_command_records[source].value + 0x24);

        if (resource->spell == 1 && battle_action_validate_target(source, target) == 0) {
            return 0;
        }
    }
    if (mode < 0) {
        return 0;
    }
    if (mode >= 0 && mode <= 0x4E) {
        battle_action_handlers[mode](source, target, kind, mode);
        return 1;
    }
    return 0;
}

/* --- 0x80068640: check that an action from source can act on target --- */

/*
 * battle_action_validate_target: check that an action from source can act on target.
 *
 * Game: records the failure kind in the per-slot status byte (battle_slots +8): 0 when the source
 *   has status 0x200, 6 when a party source lacks the Spirit its weapon needs, and the other
 *   cases of the decompiled source.
 * In: source, target (16-bit).
 * Out: 1 when valid, else 0.
 * Side effects: writes the slot status bytes.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
s32 battle_action_validate_target(int source_wide, int target_wide) { s16 source = (s16)source_wide; s16 target = (s16)target_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember *source_data = battle_members[source];
    SkiesBattleMember *target_data = battle_members[target];

    battle_slots[target].kind_08 = 1;
    if (source_data->status & 0x200) {
        battle_slots[target].kind_08 = 0;
        battle_slots[source].kind_08 = 0;
        return 0;
    }
    if (source <= 3) {
        MagicRecord *resource = &magic_records[battle_command_records[source].value];

        if (resource->sp > party_spirit->current) {
            battle_slots[target].kind_08 = 6;
            battle_slots[source].kind_08 = 6;
            return 0;
        }
    }
    if (target_data->status & 8) {
        battle_slots[target].kind_08 = 4;
        return 0;
    }
    if (source <= 3) {
        if (target <= 3) {
            return 1;
        }
    } else if (target >= 4) {
        return 1;
    }
    if (target_data->status & 0x10) {
        battle_slots[target].kind_08 = 2;
        return 0;
    }
    if (target_data->status & 8) {
        battle_slots[target].kind_08 = 3;
    }
    return 1;
}

/* --- 0x80068778: battle action: give the target a timed result --- */

/*
 * battle_action_timed_result_500: battle action: give the target a timed result.
 *
 * Game: unless the member's flag bit 3 (+0x0E) is set stores timer 500 at +0x3C and the values 33,
 *   21 and 20 at +0x44 to +0x48, and marks the slot hit. A handler of the action table
 *   battle_action_handlers, called by battle_action_dispatch as (source, target, kind, mode). The target's result
 *   record is battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44 (-1 for none); its member
 *   record is battle_members[target] (HP +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result and slot records.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_timed_result_500(int unused0, int raw_index, int unused2, int unused3_wide)
{ s8 unused3 = (s8)unused3_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 index = raw_index;
    int disabled = (battle_members[index]->field_0E >> 3) & 1;

    if (disabled) {
        return;
    }

    ((BattleActionTimedResult500Inner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->timer = 500;
    ((BattleActionTimedResult500Inner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->first_value = 33;
    ((BattleActionTimedResult500Inner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->second_value = 21;
    ((BattleActionTimedResult500Inner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->third_value = 20;
    ((unsigned char *)&battle_command_records)[index * 0x20 + 8] = 1;
    battle_slots[index].kind_08 = 1;

    (void)unused0;
    (void)unused2;
    (void)unused3;
}

/* --- 0x80068810: battle action: set the effect with the weapon's level as amount --- */

/*
 * battle_action_effect_with_weapon_level: battle action: set the effect with the weapon's level as amount.
 *
 * Game: stores -1 as amount; the effect is the mode unless the target has status 0x6100; for kind
 *   1 the amount then becomes the level byte of the source's weapon row (magic_records). A handler
 *   of the action table battle_action_handlers, called by battle_action_dispatch as (source, target, kind, mode). The
 *   target's result record is battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44 (-1 for
 *   none); its member record is battle_members[target] (HP +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_effect_with_weapon_level(int entry_wide, int index_wide, int mode, int value_wide) { short entry = (short)entry_wide; short index = (short)index_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 level;
    int slot;
    const MagicRecord *kind;

    switch (mode) {
    case 1:
        kind = magic_records + battle_command_records[entry].value;
        level = kind->power;
        break;
    }
    slot = index;
    {
        ((BattleActionEffectWithWeaponLevelInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[slot]))->word = -1;

        if (battle_members[slot]->status & 0x6100) {
            ((BattleActionEffectWithWeaponLevelInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[slot]))->value = -1;
        } else {
            ((BattleActionEffectWithWeaponLevelInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[slot]))->value = value;
        }

        if (((BattleActionEffectWithWeaponLevelInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[slot]))->value == value) {
            ((BattleActionEffectWithWeaponLevelInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[slot]))->word = level;
        }
    }
}

/* --- 0x800688C4: store an effect code in a slot's result record --- */

/*
 * battle_action_result_set_effect: store an effect code in a slot's result record.
 *
 * Game: writes the value at +0x44.
 * In: the slot, the value (8-bit).
 * Out: none.
 * Side effects: writes the result record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_result_set_effect(void* context, int index_wide, void* unused, int value_wide) { s16 index = (s16)index_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    (void)context;
    (void)unused;
    ((PlayerInner *)TASK_SLOT0(((SkiesTask* *)&battle_piece_tasks)[index]))->field_44 = value;
}

/* --- 0x800688E8: battle action handler for mode 0x2A --- */

/*
 * Battle action handler for mode 0x2A (battle_action_handlers entry 42): clear
 * the damage marker and store `value` as the effect, or -1 when the
 * target record's flags contain 0x6100.
 */
void battle_action_handler_mode_2a(int source, int index_wide, int kind, int value_wide) { short index = (short)index_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    int slot = index;

    ((BattleActionHandlerMode2aInner *)TASK_SLOT0(((SkiesTask* *)&battle_piece_tasks)[slot]))->word = -1;

    if (battle_members[slot]->status & 0x6100) {
        ((BattleActionHandlerMode2aInner *)TASK_SLOT0(((SkiesTask* *)&battle_piece_tasks)[slot]))->value = -1;
        return;
    }

    ((BattleActionHandlerMode2aInner *)TASK_SLOT0(((SkiesTask* *)&battle_piece_tasks)[slot]))->value = value;
}

/* --- 0x80068944: battle action handler for mode 0x27 --- */

/*
 * Battle action handler for mode 0x27 (battle_action_handlers entry 39): store
 * `value` as the effect and set the target's hit flag and status state.
 */
void battle_action_handler_mode_27(int source, int index_wide, int kind, int value_wide) { short index = (short)index_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    int slot = index;
    BattleActionHandlerMode27Inner* inner = ((BattleActionHandlerMode27Inner *)TASK_SLOT0(((SkiesTask* *)&battle_piece_tasks)[slot]));

    inner->value = value;
    /* Party-slot hit flag and status state (as battle_action_damage). */
    ((unsigned char *)&battle_command_records)[slot * 0x20 + 8] = 1;
    battle_slots[slot].kind_08 = 1;
}

/* --- 0x80068994: battle action handler for mode 0x49 --- */

/*
 * Battle action handler for mode 0x49 (battle_action_handlers entry 73): unless the
 * target record's flags hit mask 0x7150, roll the status effect; then roll
 * the damage and clear the effect fields when the hit is lethal.
 */
void battle_action_handler_mode_49(s32 source, int index_wide, s32 kind, s32 mode) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 slot = index;
    SkiesTask **table = ((SkiesTask * *)&battle_piece_tasks);
    SkiesBattleMember **records = battle_members;
    BattleActionHandlerMode49Inner *inner;

    inner = ((BattleActionHandlerMode49Inner *)TASK_SLOT0(table[slot]));

    /* Blocked: no status effect and no damage marker. */
    if (records[slot]->status & 0x7150) {
        inner->field_44 = -1;
        inner->field_3C = -1;
    } else {
        /* Status-effect roll; writes value_44 / damage_3C of the result record. */
        battle_action_status_roll(source, index, kind, mode);
        inner->field_46 = inner->field_44;
    }

    /* Damage roll; writes damage_3C. */
    battle_action_damage(source, index, kind, 0);

    /* Lethal hit (hp +0x14 minus damage): cancel the effect fields. */
    if ((records[slot]->hp - ((BattleActionHandlerMode49Inner *)TASK_SLOT0(table[slot]))->field_3C) <= 0) {
        inner->field_44 = 0;
        inner->field_46 = -1;
        inner->field_48 = -1;
        inner->field_4A = -1;
    }
}

/* --- 0x80068A58: battle action handler for mode 0x48 --- */

/*
 * Battle action handler for mode 0x48 (battle_action_handlers entry 72): unless the
 * target record's flags hit mask 0x7150, roll the status effect; then roll
 * the damage and clear the effect fields when the hit is lethal.
 */
void battle_action_handler_mode_48(s32 source, int index_wide, s32 kind, s32 mode) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 slot = index;
    SkiesTask **table = ((SkiesTask * *)&battle_piece_tasks);
    SkiesBattleMember **records = battle_members;
    BattleActionHandlerMode49Inner *inner;

    inner = ((BattleActionHandlerMode49Inner *)TASK_SLOT0(table[slot]));

    /* Blocked: no status effect and no damage marker. */
    if (records[slot]->status & 0x7150) {
        inner->field_44 = -1;
        inner->field_3C = -1;
    } else {
        /* Status-effect roll; writes value_44 / damage_3C of the result record. */
        battle_action_status_roll(source, index, kind, mode);
        inner->field_46 = inner->field_44;
    }

    /* Damage roll; writes damage_3C. */
    battle_action_damage(source, index, kind, 0);

    /* Lethal hit (hp +0x14 minus damage): cancel the effect fields. */
    if ((records[slot]->hp - ((BattleActionHandlerMode49Inner *)TASK_SLOT0(table[slot]))->field_3C) <= 0) {
        inner->field_44 = 0;
        inner->field_46 = -1;
        inner->field_48 = -1;
        inner->field_4A = -1;
    }
}

/* --- 0x80068B1C: battle action handler for mode 0x47 --- */

/*
 * Battle action handler for mode 0x47 (battle_action_handlers entry 71): unless the
 * target record's flags hit mask 0x6350, roll the status effect; then roll
 * the damage and clear the effect fields when the hit is lethal.
 */
void battle_action_handler_mode_47(s32 source, int index_wide, s32 kind, s32 mode) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 slot = index;
    SkiesTask **table = ((SkiesTask * *)&battle_piece_tasks);
    SkiesBattleMember **records = battle_members;
    BattleActionHandlerMode49Inner *inner;

    inner = ((BattleActionHandlerMode49Inner *)TASK_SLOT0(table[slot]));

    /* Blocked: no status effect and no damage marker. */
    if (records[slot]->status & 0x6350) {
        inner->field_44 = -1;
        inner->field_3C = -1;
    } else {
        /* Status-effect roll; writes value_44 / damage_3C of the result record. */
        battle_action_status_roll(source, index, kind, mode);
        inner->field_46 = inner->field_44;
    }

    /* Damage roll; writes damage_3C. */
    battle_action_damage(source, index, kind, 0);

    /* Lethal hit (hp +0x14 minus damage): cancel the effect fields. */
    if ((records[slot]->hp - ((BattleActionHandlerMode49Inner *)TASK_SLOT0(table[slot]))->field_3C) <= 0) {
        inner->field_44 = 0;
        inner->field_46 = -1;
        inner->field_48 = -1;
        inner->field_4A = -1;
    }
}

/* --- 0x80068BE0: battle action: roll a status effect, then damage --- */

/*
 * battle_action_status_roll_then_damage_6950: battle action: roll a status effect, then damage.
 *
 * Game: a target with status 0x6950 (and not 0x800) gets no effect; otherwise the status roll
 *   battle_action_status_roll runs and its effect is kept at +0x46. Then the damage is rolled, and when it
 *   would empty the target's HP the effects are cleared. A handler of the action table
 *   battle_action_handlers, called by battle_action_dispatch as (source, target, kind, mode). The target's result
 *   record is battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44 (-1 for none); its member
 *   record is battle_members[target] (HP +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_status_roll_then_damage_6950(s32 source, int index_wide, s32 kind, s32 mode) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 slot = index;
    SkiesTask * const *table = ((SkiesTask * *)&battle_piece_tasks);
    SkiesBattleMember * const *records = battle_members;
    BattleActionHandlerMode49Inner *inner;

    inner = ((BattleActionHandlerMode49Inner *)TASK_SLOT0(table[slot]));

    if ((records[slot]->status & 0x6950) && !(records[slot]->status & 0x800)) {
        inner->field_44 = -1;
        inner->field_3C = -1;
    } else {
        battle_action_status_roll(source, index, kind, mode);
        inner->field_46 = inner->field_44;
    }

    battle_action_damage(source, index, kind, 0);

    if ((records[slot]->hp - ((BattleActionHandlerMode49Inner *)TASK_SLOT0(table[slot]))->field_3C) <= 0) {
        inner->field_44 = 0;
        inner->field_46 = -1;
        inner->field_48 = -1;
        inner->field_4A = -1;
    }
}

/* --- 0x80068CB8: battle action handler for mode 0x45 --- */

/*
 * Battle action handler for mode 0x45 (battle_action_handlers entry 69): unless the
 * target record's flags hit mask 0x6950, roll the status effect; then roll
 * the damage and clear the effect fields when the hit is lethal.
 */
void battle_action_handler_mode_45(s32 source, int index_wide, s32 kind, s32 mode) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 slot = index;
    SkiesTask **table = ((SkiesTask * *)&battle_piece_tasks);
    SkiesBattleMember **records = battle_members;
    BattleActionHandlerMode49Inner *inner;

    inner = ((BattleActionHandlerMode49Inner *)TASK_SLOT0(table[slot]));

    /* Blocked: no status effect and no damage marker. */
    if (records[slot]->status & 0x6950) {
        inner->field_44 = -1;
        inner->field_3C = -1;
    } else {
        /* Status-effect roll; writes value_44 / damage_3C of the result record. */
        battle_action_status_roll(source, index, kind, mode);
        inner->field_46 = inner->field_44;
    }

    /* Damage roll; writes damage_3C. */
    battle_action_damage(source, index, kind, 0);

    /* Lethal hit (hp +0x14 minus damage): cancel the effect fields. */
    if ((records[slot]->hp - ((BattleActionHandlerMode49Inner *)TASK_SLOT0(table[slot]))->field_3C) <= 0) {
        inner->field_44 = 0;
        inner->field_46 = -1;
        inner->field_48 = -1;
        inner->field_4A = -1;
    }
}

/* --- 0x80068D7C: battle action handler for mode 0x44 --- */

/*
 * Battle action handler for mode 0x44 (battle_action_handlers entry 68): roll
 * the status effect and the damage without a record-flag mask, then
 * clear the effect fields when the hit is lethal.
 */
void battle_action_handler_mode_44(s32 source, int index_wide, s32 kind, s32 mode) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 slot = index;
    SkiesTask **table = ((SkiesTask * *)&battle_piece_tasks);
    BattleActionHandlerMode49Inner *inner = ((BattleActionHandlerMode49Inner *)TASK_SLOT0(table[slot]));

    /* Status-effect roll; writes value_44 / damage_3C of the result record. */
    battle_action_status_roll(source, index, kind, mode);
    inner->field_46 = inner->field_44;
    /* Damage roll; writes damage_3C. */
    battle_action_damage(source, index, kind, 0);

    /* Lethal hit (hp +0x14 minus damage): cancel the effect fields. */
    if ((battle_members[slot]->hp - ((BattleActionHandlerMode49Inner *)TASK_SLOT0(table[slot]))->field_3C) <= 0) {
        inner->field_44 = 0;
        inner->field_46 = -1;
        inner->field_48 = -1;
        inner->field_4A = -1;
    }
}

/* --- 0x80068E20: battle action: summon an enemy and dismiss those of another kind --- */

/*
 * battle_action_summon_and_dismiss_others: battle action: summon an enemy and dismiss those of another kind.
 *
 * Game: runs battle_summon_enemy; when it succeeded, every other present enemy whose result amount
 *   differs from the summon's resource value is flagged 0x2000 (and 0x100), given -3 in
 *   battle_slot_characters and removed from the board. A handler of the action table battle_action_handlers, called
 *   by battle_action_dispatch as (source, target, kind, mode). The target's result record is
 *   battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44 (-1 for none); its member record is
 *   battle_members[target] (HP +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the slot tables, battle_turn_wait_bits and the board.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_summon_and_dismiss_others(int source_wide, int target_wide, int kind, int value_wide)
{ s16 source = (s16)source_wide; s16 target = (s16)target_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    int index;
    EnemyMove *resource;
    s16 resource_value;

    battle_summon_enemy(source, target, kind, value);
    if (((BattleActionSummonAndDismissOthersState *)TASK_SLOT0(battle_piece_tasks[target]))->value == -1) {
        return;
    }

    resource = &enemy_moves[(s16)(
        battle_command_records[source].value + 0x24)];
    resource_value = resource->value_18;
    if (battle_setup.event != -1) {
        /* Port addition: the enemy summon_instead named stays too (the pieces know its model's kind). */
        resource_value = skies_enemy_event_model_kind(skies_enemy_event_summon_kind(battle_setup.event, resource_value));
    }

    for (index = 4; index <= 11; index++) {
        if (battle_slot_is_able((s8)index) != 0 &&
            ((BattleActionSummonAndDismissOthersState *)TASK_SLOT0(battle_piece_tasks[index]))->resource_value != resource_value) {
            battle_slot_characters[index] = -3;
            battle_members[index]->status |= 0x2000;

            if (source != index) {
                battle_board_restore_footprint(index);
                battle_piece_tasks[index]->flags |= 0x40;
                ((BattleActionSummonAndDismissOthersObject * *)&battle_piece_tasks)[index] = 0;
                battle_turn_wait_bits &= ~(1 << index);
                battle_members[index]->status |= 0x100;
            }
        }
    }
}

/* --- 0x80068F68: battle action: hold the target --- */

/*
 * battle_action_hold_target: battle action: hold the target.
 *
 * Game: stores the mode as the source's effect and the resource row's +0x18 value as its amount,
 *   and sets the target's status bits 0x1000000, 0x400 and 0x40000. A handler of the action table
 *   battle_action_handlers, called by battle_action_dispatch as (source, target, kind, mode). The target's result
 *   record is battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44 (-1 for none); its member
 *   record is battle_members[target] (HP +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result and member records.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_hold_target(int slot_wide, int index_wide, int unused2, int value_wide)
{ s16 slot = (s16)slot_wide; s16 index = (s16)index_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    EnemyMove *resource =
        &enemy_moves[(s16)(battle_command_records[slot].value + 0x24)];

    ((BattleActionHoldTargetState *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[slot]))->value = value;
    ((BattleActionHoldTargetState *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[slot]))->resource_value = resource->value_18;
    battle_members[index]->status |= 0x01000000;
    battle_members[index]->status |= 0x00000400;
    battle_members[index]->status |= 0x00040000;
    (void)unused2;
}

/* --- 0x80069008: battle action: status roll and damage, then the source gives up all its HP --- */

/*
 * Departure from the decomp: the piece task keeps its grid piece at slot 0, host +0x28 (task.h), where
 * the decomp reads retail +0x24. The piece keeps its retail layout (battle_piece.h),
 * whose +0x3C is a 32-bit value: retail copies the member's hp word (+0x14) into it
 * with a pointer-sized move, which on the host would copy 8 bytes and overwrite
 * +0x40, so the word is copied as an s32.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header); Decision 0010.
 *
 * Runs battle_action_status_roll_then_damage_61d0, then clears the piece's result halfword +0x44 and copies the
 * member's +0x14 word into the piece's +0x3C.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/*
 * battle_action_roll_then_source_all_hp: battle action: status roll and damage, then the source gives up all its HP.
 *
 * Game: runs battle_action_status_roll_then_damage_61d0, then sets the source's own result to effect 0 with its whole HP as the
 *   amount. A handler of the action table battle_action_handlers, called by battle_action_dispatch as (source, target,
 *   kind, mode). The target's result record is battle_piece_tasks[target] +0x24: amount +0x3C, effect
 *   +0x44 (-1 for none); its member record is battle_members[target] (HP +0x14, max HP +0x18,
 *   status word +0x1C).
 * In: source, target (16-bit), kind, mode.
 * Out: none.
 * Side effects: writes the result records.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_roll_then_source_all_hp(s32 index, int other_index_wide, s32 kind, s32 value) {
    s16 other_index = (s16)other_index_wide; /* skies: narrowed on entry, as on PowerPC */
    ((void (*)(s32, s16, s32, s32))battle_action_status_roll_then_damage_61d0)(index, other_index, kind, value);

    *(s16 *)(*(u8 **)(((u8 * *)&battle_piece_tasks)[(s16)index] + 0x28) + 0x44) = 0;
    *(s32 *)(*(u8 **)(((u8 * *)&battle_piece_tasks)[(s16)index] + 0x28) + 0x3C) =
        *(s32 *)(((u8 * *)&battle_members)[(s16)index] + 0x14);
}

/* --- 0x80069070: battle action: damage, then the source gives up all its HP --- */

/*
 * Departure from the decomp: the piece task keeps its grid piece at slot 0, host +0x28 (task.h), where
 * the decomp reads retail +0x24. The piece keeps its retail layout (battle_piece.h),
 * whose +0x3C is a 32-bit value: retail copies the member's hp word (+0x14) into it
 * with a pointer-sized move, which on the host would copy 8 bytes and overwrite
 * +0x40, so the word is copied as an s32.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header); Decision 0010.
 *
 * Runs battle_action_damage, then clears the piece's result halfword +0x44 and copies the
 * member's +0x14 word into the piece's +0x3C.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/*
 * battle_action_damage_then_source_all_hp: battle action: damage, then the source gives up all its HP.
 *
 * Game: rolls the damage with value 0, then sets the source's own result to effect 0 with its
 *   whole HP as the amount. A handler of the action table battle_action_handlers, called by battle_action_dispatch as
 *   (source, target, kind, mode). The target's result record is battle_piece_tasks[target] +0x24:
 *   amount +0x3C, effect +0x44 (-1 for none); its member record is battle_members[target] (HP
 *   +0x14, max HP +0x18, status word +0x1C).
 * In: source, target, kind.
 * Out: none.
 * Side effects: writes the result records.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_damage_then_source_all_hp(int index_wide, void *target, void *kind) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    ((void (*)(s16, void *, void *, int))battle_action_damage)(index, target, kind, 0);

    *(s16 *)(*(u8 **)(((u8 * *)&battle_piece_tasks)[index] + 0x28) + 0x44) = 0;
    *(s32 *)(*(u8 **)(((u8 * *)&battle_piece_tasks)[index] + 0x28) + 0x3C) =
        *(s32 *)(((u8 * *)&battle_members)[index] + 0x14);
}

/* --- 0x800690DC: battle action: amounts for a full restore --- */

/*
 * battle_action_full_restore_amounts: battle action: amounts for a full restore.
 *
 * Game: stores max HP less HP at +0x3C, the gap between two bytes of the member record at +0x40,
 *   and the mode as the effect. A handler of the action table battle_action_handlers, called by battle_action_dispatch
 *   as (source, target, kind, mode). The target's result record is battle_piece_tasks[target] +0x24:
 *   amount +0x3C, effect +0x44 (-1 for none); its member record is battle_members[target] (HP
 *   +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_full_restore_amounts(int unused0, int index_wide, int unused2, int value_wide)
{ s16 index = (s16)index_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    ((BattleActionFullRestoreAmountsMiddle *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->delta0 =
        (s16)(battle_members[index]->hp_max - battle_members[index]->hp);
    ((BattleActionFullRestoreAmountsMiddle *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->delta1 =
        (s16)(battle_members[index]->max_mp - battle_members[index]->mp);
    ((BattleActionFullRestoreAmountsMiddle *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->value = value;
    (void)unused0;
    (void)unused2;
}

/* --- 0x80069150: battle action: copy an item's two parameters to the target --- */

/*
 * Battle action handler (battle_action_handlers table entry, called as (source, target, kind, mode)).
 * Kind 4 reads the source slot's item (item_records[slot.item_06 - 0xF0]) and publishes its two
 * s16 values to the target's result payload. Other kinds store never-assigned `first`/`second`
 * (retail UB: whatever r5/r9 hold) — recovered as retail does, no initialiser.
 */
/*
 * battle_action_item_parameters: battle action: copy an item's two parameters to the target.
 *
 * Game: entry 50: for kind 4 copies the item row's +0x1C and +0x1E (item_records, item id less
 *   0xF0) to +0x3C and +0x40 and stores the mode; for other kinds retail stores two unset locals.
 *   A handler of the action table battle_action_handlers, called by battle_action_dispatch as (source, target, kind,
 *   mode). The target's result record is battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44
 *   (-1 for none); its member record is battle_members[target] (HP +0x14, max HP +0x18, status word
 *   +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result record.
 * Confirmed: read from the decompiled source and the code; not traced in a run. The
 *   port's copy read +0x1E as a host halfword, where the loader leaves the item record's
 *   +0x1E and +0x1F as bytes, so the second parameter came out byte-swapped; it now builds
 *   retail's big-endian halfword from the two bytes (found merging the item table's views,
 *   2026-12-09; read from code, not yet seen in a run).
 */
void battle_action_item_parameters(int source_wide, int target_wide, s32 kind, int mode_wide)
{ s16 source = (s16)source_wide; s16 target = (s16)target_wide; s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 first;
    s16 second;

    switch (kind) {
    case 4: {
        const ItemRecord *item = item_records + (battle_command_records[source].value - 0xF0);
        first = item->power;
        /* Retail reads +0x1E and +0x1F as one big-endian halfword. The loader leaves them
         * bytes on the host (the item table swaps no halfword there: config/retail_data.json),
         * so the halfword is built from them as retail sees it (porting rules "ABI and data
         * assumptions to preserve now": endianness and serialized data). */
        second = (s16)(((u8)item->value_1E << 8) | (u8)item->value_1F);
        break;
    }
    }
    ((BattleActionItemParametersPayload *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->first_3C = first;
    ((BattleActionItemParametersPayload *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->second_40 = second;
    ((BattleActionItemParametersPayload *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->flag_44 = mode;
}

/* --- 0x800691D8: battle action: amount from the gap between two member bytes --- */

/*
 * battle_action_byte_gap_amount: battle action: amount from the gap between two member bytes.
 *
 * Game: stores the member record's +0xFF byte less its +0xFE byte as the amount and the mode as
 *   the effect. A handler of the action table battle_action_handlers, called by battle_action_dispatch as (source,
 *   target, kind, mode). The target's result record is battle_piece_tasks[target] +0x24: amount +0x3C,
 *   effect +0x44 (-1 for none); its member record is battle_members[target] (HP +0x14, max HP
 *   +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_byte_gap_amount(int unused0, int index_wide, int unused2, int value_wide)
{ s16 index = (s16)index_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    ((BattleActionByteGapAmountMiddle *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->delta =
        (s16)(battle_members[index]->max_mp - battle_members[index]->mp);
    ((BattleActionByteGapAmountMiddle *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->value = value;
    (void)unused0;
    (void)unused2;
}

/* --- 0x8006922C: store an action's power and flag in the target's result --- */

/*
 * battle_action_publish_power: store an action's power and flag in the target's result.
 *
 * Game: kind 4 reads the item row's power, kind 1 the weapon row's, others keep the caller's
 *   value; stores it as the amount and the flag as the effect.
 * In: source, target (16-bit), kind, flag (8-bit), value (16-bit).
 * Out: none.
 * Side effects: writes the result record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_publish_power(int source_wide, int target_wide, s32 kind, int flag_wide, int value_wide)
{ s16 source = (s16)source_wide; s16 target = (s16)target_wide; s8 flag = (s8)flag_wide; s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    switch (kind) {
    case 4: {
        s32 index = battle_command_records[source].value - 0xF0;
        const ItemRecord *item = item_records + index;

        value = item->power;
        break;
    }
    case 1: {
        s32 index = battle_command_records[source].value;
        const MagicRecord *weapon = magic_records + index;

        value = weapon->power;
        break;
    }
    }
    ((BattleActionPublishPowerResult *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->damage_3C = value;
    ((BattleActionPublishPowerResult *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->value_44 = flag;
}

/* --- 0x800692D8: summon an enemy into a free slot --- */

/*
 * Departure from the decomp: the
 * member keeps its retail 0x114-byte layout, so its config slot at +0x110 holds a
 * guest address (guest.h) instead of a pointer (decision 0010); the cost is read
 * through HOST(). battle_enemy_config_lookup returns a host pointer (its override).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Resolves the source slot's resource (battle_command_records[source].resource_06 + 0x24) to a
 * formation entry of enemy_moves and its spawn id (+0x18), then walks enemy slots
 * 4..11 summing the cost (config +0x56) of each slot that has an object, until the
 * sum exceeds 3000 (unless the flag is 0x40): the first empty slot gets the spawn's
 * config (battle_enemy_config_lookup), its id in battle_slot_characters, a fresh member (battle_member_init_enemy), an
 * object when it has none (battle_board_place_ship_randomly, battle_board_create_grid_piece), the source slot's owner byte
 * and the target's result value (+0x44) = flag. With no slot free, the resource id
 * is remapped, the owner byte set to the source and the result value to -1. Fork: in a
 * story battle whose row a mod wrote with summons_fill_fallen = true, the slot of an enemy
 * that fell counts as empty
 * (battle_enemy_slot_fallen): the spawn gets a fresh member there and a new piece, on the square that
 * slot's enemy began on when it is free, so a mod's enemy can call a fallen ally back
 * (docs/twin-dragon-pagoda.md, slice 2). Also fork: in
 * a story battle whose row a mod wrote with summon_instead = { [spawn] = other }, a summon of
 * that spawn brings the other enemy (the mod's own copy of it) instead of the move table's, and
 * in one whose row a mod wrote with summons_hp = N it comes with N in a hundred of its HP.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Fills the first free enemy slot with the formation's spawn. Port addition: one that takes a fallen one's slot
 * (`again`, a mod's story battle only) stands where that slot's enemy began the battle, when nobody is there. The
 * row's places are made for the fight, and a random square can be under the coils of one drawn wider than its own. */
static inline void spawn_into(s32 slot, s32 spawn, int source_wide, int target_wide, int flag_wide, int again)
{
    /* skies: narrowed on entry, as on PowerPC */
    s16 source = (s16)source_wide;
    s16 target = (s16)target_wide;
    s8 flag = (s8)flag_wide;
    void *config = battle_enemy_config_lookup(spawn);
    SkiesBattleMember *record;

    battle_slot_characters[slot] = spawn;
    record = arena_allocate_tracked(0x114);
    battle_members[slot] = record;
    battle_member_init_enemy(record, config);
    /* Port addition: a mod's story battle may bring the ones it summons weakened (summons_hp). */
    if (battle_setup.event != -1) {
        const int percent = skies_enemy_event_summons_hp(battle_setup.event);
        if (percent < 100) {
            const int hp = (int)((long long)record->hp_max * percent / 100);
            record->hp = hp > 0 ? hp : 1;
        }
    }
    if (((SkiesTask * *)&battle_piece_tasks)[slot] == 0) {
        if (!again || !battle_board_place_at_home(slot)) {
            battle_board_place_ship_randomly(slot);
        }
        battle_board_create_grid_piece(slot);
    }
    battle_command_records[source].target = slot;
    ((BattleSummonEnemyResult *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->value_44 = flag;
}

void battle_summon_enemy(int source_wide, int target_wide, s32 unused, int flag_wide)
{
    /* skies: narrowed on entry, as on PowerPC */
    s16 source = (s16)source_wide;
    s16 target = (s16)target_wide;
    s8 flag = (s8)flag_wide;
    s32 slot;
    s32 spawn;
    s16 resource;
    s16 total;
    s16 mapped;
    const BattleSummonEnemyResource *entry;

    resource = battle_command_records[source].value + 0x24;
    entry = &((const BattleSummonEnemyResource *)&enemy_moves)[resource];
    spawn = entry->spawn_18;
    if (battle_setup.event != -1) {
        s32 chosen = skies_enemy_event_summon_kind(battle_setup.event, spawn);
        if (chosen != spawn) {
            extern void skies_log(int level, const char *module, const char *format, ...);
            skies_log(1 /* SKIES_LOG_INFO */, "skies::battle",
                      "story battle %d: a summon of enemy %d brings enemy %d (summon_instead)",
                      (int)battle_setup.event, (int)spawn, (int)chosen);
            spawn = chosen;
        }
    }
    total = 0;

    for (slot = 4; slot < 12; slot++) {
        if (total > 3000 && flag != 0x40) {
            break;
        }
        if (battle_members[slot] == 0) {
            spawn_into(slot, spawn, source, target, flag, 0);
            return;
        }
        if (battle_enemy_slot_fallen(slot)) {
            extern void skies_log(int level, const char *module, const char *format, ...);
            skies_log(1 /* SKIES_LOG_INFO */, "skies::battle", "story battle %d: enemy %d takes the slot of the one that fell (slot %d)",
                      (int)battle_setup.event, (int)spawn, (int)slot);
            /* The round's order may still name this slot, with the command the fallen one chose:
             * like an enemy in a new slot, this one acts from the next round on (11: no turn). */
            battle_command_records[slot].kind = 11;
            spawn_into(slot, spawn, source, target, flag, 1);
            return;
        }
        if (((SkiesTask * *)&battle_piece_tasks)[slot] != 0) {
            total += ((BattleSummonEnemyStats *)HOST(battle_members[slot]->config))->cost_56;
        }
    }

    switch (resource) {
    case 0x67:
        mapped = 0x72;
        break;
    case 0x62:
        mapped = 0x6B;
        break;
    case 0xEC:
    case 0xED:
        mapped = 0x6C;
        break;
    case 0x7C:
    case 0x7D:
        mapped = 0x73;
        break;
    case 0x40:
        mapped = 0x6E;
        break;
    case 0x41:
        mapped = 0x62;
        break;
    case 0x7B:
        mapped = 0x6B;
        break;
    case 0x6E:
    case 0x85:
        mapped = 0x70;
        break;
    case 0x68:
        mapped = 0x6A;
        break;
    case 0x55:
    case 0x56:
        mapped = 0x71;
        break;
    case 0x76:
        mapped = 0x62;
        break;
    case 0x72:
        mapped = 0x6F;
        break;
    case 0x69:
    case 0x6D:
        mapped = 0x6D;
        break;
    default:
        mapped = resource;
        break;
    }
    battle_command_records[source].value = mapped;
    battle_command_records[source].target = source;
    ((BattleSummonEnemyResult *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->value_44 = -1;
}

/* --- 0x800695A0: battle action: damage only when a rolled byte is non-zero --- */

static inline void invalidate_state(s32 index) {
    ((BattleActionDamageOnRollBitsState *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->value = -1;
    ((BattleActionDamageOnRollBitsState *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->position = -1;
}

/*
 * battle_action_damage_on_roll_bits: battle action: damage only when a rolled byte is non-zero.
 *
 * Game: a party target tests bits 8 to 15 of flags_count_set_of_22 and resolves power with mode 0x1F; an
 *   enemy target tests bits 0 to 7 and rolls damage; then, or when the byte is clear, the result
 *   is set to none. A handler of the action table battle_action_handlers, called by battle_action_dispatch as (source,
 *   target, kind, mode). The target's result record is battle_piece_tasks[target] +0x24: amount +0x3C,
 *   effect +0x44 (-1 for none); its member record is battle_members[target] (HP +0x14, max HP
 *   +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_damage_on_roll_bits(s32 source, int index_wide, s32 kind) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 flags = flags_count_set_of_22();

    if (index <= 3) {
        if (flags & 0xFF00) {
            battle_action_resolve_power(source, index, kind, 0x1F);
        } else {
            invalidate_state(index);
        }
    } else if (flags & 0xFF) {
        battle_action_damage(source, index, kind, 0);
    } else {
        invalidate_state(index);
    }
}

/* --- 0x80069684: battle action: roll damage with value 0 --- */

/* Battle action handler for mode 0x41 (battle_action_handlers[65], called by
   battle_action_dispatch as (source, target, kind, mode)): damage roll with value 0. */
/*
 * battle_action_damage_value_0: battle action: roll damage with value 0.
 *
 * Game: entry 0x41: calls battle_action_damage(source, target, kind, 0). A handler of the action
 *   table battle_action_handlers, called by battle_action_dispatch as (source, target, kind, mode). The target's
 *   result record is battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44 (-1 for none); its
 *   member record is battle_members[target] (HP +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_damage_value_0(void* object, int first, int second) {
    ((void (*)(void *, int, int, int))battle_action_damage)(object, first, second, 0);
}

/* --- 0x800696A8: battle action: roll whether a status effect lands --- */

/* Stat indices 16 and above live six slots lower (the enemy/special stat block). */
static inline s16 actor_stat(BattleActionStatusRollActor *actor, s32 index)
{
    if (index < 16) {
        return actor->stats_80[index];
    }
    return actor->stats_80[index - 6];
}

/*
 * Resolves whether a status effect `value` lands on `target`. Targets flagged 0x40 are immune to effects
 * 3..14, 0x1A, 0x3E and 0x44..0x49 (value and damage set to -1). Kind 0 applies the effect directly; kinds 1
 * (weapon or enemy attack), 4 (item) and 5 (special attack) gather strength, defense, resistance and threshold
 * and roll battle_randomised_threshold_check, unless the attack has no source stat (always lands). Kinds 2, 3, 6 and others roll with
 * never-assigned inputs, as retail does.
 */
/*
 * battle_action_status_roll: battle action: roll whether a status effect lands.
 *
 * Game: kind 0 always lands; kind 1 uses the source's weapon or resource row and the other kinds
 *   theirs, against the target's resistance; a target with status 0x40 is immune to effects 3 to
 *   14, 0x1A, 0x3E and 0x44 to 0x49. Stores the effect or -1, and -1 as amount. A handler of the
 *   action table battle_action_handlers, called by battle_action_dispatch as (source, target, kind, mode). The
 *   target's result record is battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44 (-1 for
 *   none); its member record is battle_members[target] (HP +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result record; draws random numbers.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_status_roll(int source_wide, int target_wide, s32 kind, int value_wide)
{ s16 source = (s16)source_wide; s16 target = (s16)target_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleActionStatusRollActor *defender;
    BattleActionStatusRollActor *attacker;
    s32 guaranteed;
    EnemyMove *attack;
    MagicRecord *weapon;
    ItemRecord *item;
    s16 strength, defense, resistance, threshold;

    if (((BattleActionStatusRollActor * *)&battle_members)[target]->flags_1C & 0x40) {
        switch (value) {
        case 3: case 4: case 5: case 6: case 7: case 8: case 9:
        case 10: case 11: case 12: case 13: case 14:
        case 0x1A: case 0x3E:
        case 0x44: case 0x45: case 0x46: case 0x47: case 0x48: case 0x49:
            ((BattleActionPublishPowerResult *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->value_44 = -1;
            ((BattleActionPublishPowerResult *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->damage_3C = -1;
            return;
        }
    }

    guaranteed = 0;
    defender = ((BattleActionStatusRollActor * *)&battle_members)[target];
    attacker = ((BattleActionStatusRollActor * *)&battle_members)[source];
    switch (kind) {
    case 1:
        if (source < 4) {
            weapon = &magic_records[battle_command_records[source].value];
            if (weapon->kind == 0) {
                if (value == 0x1B) {
                    strength = attacker->stats_80[3];
                    defense = strength;
                } else {
                    strength = attacker->stats_80[1];
                    defense = defender->stats_80[12];
                }
            } else if (((s8 *)&game_progress)[source + 0x328] == 2 || ((s8 *)&game_progress)[source + 0x328] == 1) {
                strength = attacker->stats_80[1];
                defense = defender->stats_80[12];
            } else {
                strength = attacker->stats_80[10];
                defense = defender->stats_80[11];
            }
            if (weapon->status == -1) {
                resistance = 10;
            } else {
                resistance = defender->resistances_40[weapon->status];
            }
            threshold = weapon->status_chance;
        } else {
            attack = &enemy_moves[battle_command_records[source].value];
            if (attack->source_stat == -1) {
                guaranteed = 1;
            } else {
                strength = actor_stat(attacker, attack->source_stat);
                defense = actor_stat(defender, attack->target_stat);
                if (attack->status == -1) {
                    resistance = 0;
                } else {
                    resistance = defender->resistances_40[attack->status];
                }
                threshold = attack->status_chance;
            }
        }
        break;
    case 4:
        item = &item_records[battle_command_records[source].value - 0xF0];
        strength = attacker->stats_80[3];
        defense = 20;
        if (value == 0x1B) {
            defense = strength;
        }
        if ((s8)item->status == -1) {
            resistance = 10;
        } else {
            resistance = defender->resistances_40[(s8)item->status];
        }
        threshold = item->status_chance;
        break;
    case 5:
        attack = &enemy_moves[(s16)(battle_command_records[source].value + 0x24)];
        if (attack->source_stat == -1) {
            guaranteed = 1;
        } else {
            strength = actor_stat(attacker, attack->source_stat);
            defense = actor_stat(defender, attack->target_stat);
            if (attack->status == -1) {
                resistance = 0;
            } else {
                resistance = defender->resistances_40[attack->status];
            }
            threshold = attack->status_chance;
        }
        break;
    case 0:
        ((BattleActionPublishPowerResult *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->value_44 = value;
        return;
    case 2:
        break;
    case 6:
        break;
    default:
        break;
    }

    if (guaranteed == 1) {
        ((BattleActionPublishPowerResult *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->value_44 = value;
    } else if (battle_randomised_threshold_check(strength, defense, resistance, threshold) == 1) {
        ((BattleActionPublishPowerResult *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->value_44 = value;
    } else {
        ((BattleActionPublishPowerResult *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->value_44 = -1;
    }
    ((BattleActionPublishPowerResult *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->damage_3C = -1;
}

/* --- 0x80069AE4: battle action: restore all of the target's HP --- */

/*
 * battle_action_restore_all_hp: battle action: restore all of the target's HP.
 *
 * Game: stores max HP less HP as the amount and the mode as the effect, and marks the slot hit. A
 *   handler of the action table battle_action_handlers, called by battle_action_dispatch as (source, target, kind,
 *   mode). The target's result record is battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44
 *   (-1 for none); its member record is battle_members[target] (HP +0x14, max HP +0x18, status word
 *   +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result and slot records.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_restore_all_hp(int unused0, int index_wide, int unused2, int value_wide)
{ s16 index = (s16)index_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    ((BattleActionByteGapAmountMiddle *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->delta =
        battle_members[index]->hp_max - battle_members[index]->hp;
    ((BattleActionByteGapAmountMiddle *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->value = value;
    battle_command_records[index].result_08 = 1;
    battle_slots[index].kind_08 = 1;
    (void)unused0;
    (void)unused2;
}

/* --- 0x80069B58: battle action: store one rolled result on source and target --- */

/*
 * battle_action_rolled_result_both: battle action: store one rolled result on source and target.
 *
 * Game: calls battle_roll_scaled_amount with twice the source's +0x84 stat and the resource row's mode, and
 *   stores the result as the amount of both; the mode is the target's effect. A handler of the
 *   action table battle_action_handlers, called by battle_action_dispatch as (source, target, kind, mode). The
 *   target's result record is battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44 (-1 for
 *   none); its member record is battle_members[target] (HP +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_rolled_result_both(int source_wide, int target_wide, int unused2, int value_wide)
{ s16 source = (s16)source_wide; s16 target = (s16)target_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    EnemyMove *resource;
    s32 result;

    resource = &enemy_moves[
        (s16)(battle_command_records[source].value + 0x24)];
    result = battle_roll_scaled_amount(
        (s16)(battle_members[source]->stats[2] * 2), (s8)resource->element,
        battle_members[source], battle_members[target]);
    ((BattleActionRolledResultBothState *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[source]))->result = result;
    ((BattleActionRolledResultBothState *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->result = result;
    ((BattleActionRolledResultBothState *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->value = value;
    (void)unused2;
}

/* --- 0x80069C24: battle action: amount from a lookup, doubled --- */

/*
 * battle_action_lookup_amount_doubled: battle action: amount from a lookup, doubled.
 *
 * Game: a target with status 0x6100 or 0x1000 gets no effect; otherwise the amount is twice
 *   battle_party_slot_record_value_1c(source) and the effect is the mode. A handler of the action table battle_action_handlers,
 *   called by battle_action_dispatch as (source, target, kind, mode). The target's result record is
 *   battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44 (-1 for none); its member record is
 *   battle_members[target] (HP +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_lookup_amount_doubled(int lookup_wide, int index_wide, int unused2, int value_wide)
{ s16 lookup = (s16)lookup_wide; s16 index = (s16)index_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 flags;

    ((BattleActionLookupAmountDoubledState *)TASK_SLOT0(battle_piece_tasks[index]))->position = 0;
    flags = battle_members[index]->status;

    if ((flags & 0x6100) || (flags & 0x1000)) {
        ((BattleActionLookupAmountDoubledState *)TASK_SLOT0(battle_piece_tasks[index]))->value = -1;
    } else {
        ((BattleActionLookupAmountDoubledState *)TASK_SLOT0(battle_piece_tasks[index]))->position =
            (s16)battle_party_slot_record_value_1c(lookup) << 1;
        ((BattleActionLookupAmountDoubledState *)TASK_SLOT0(battle_piece_tasks[index]))->value = value;
    }
    (void)unused2;
}

/* --- 0x80069CD8: battle action: set the effect unless the target has status 0x6100 --- */

/*
 * battle_action_effect_unless_6100: battle action: set the effect unless the target has status 0x6100.
 *
 * Game: stores -1 as amount and the mode, or -1, as the effect. A handler of the action table
 *   battle_action_handlers, called by battle_action_dispatch as (source, target, kind, mode). The target's result
 *   record is battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44 (-1 for none); its member
 *   record is battle_members[target] (HP +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_effect_unless_6100(int source, int index_wide, int kind, int value_wide) { short index = (short)index_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    int slot = index;

    ((BattleActionEffectWithWeaponLevelInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[slot]))->word = -1;

    if (battle_members[slot]->status & 0x6100) {
        ((BattleActionEffectWithWeaponLevelInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[slot]))->value = -1;
        return;
    }

    ((BattleActionEffectWithWeaponLevelInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[slot]))->value = value;
}

/* --- 0x80069D34: battle action: restore all of the party's Spirit --- */

/*
 * battle_action_restore_all_spirit: battle action: restore all of the party's Spirit.
 *
 * Game: stores the Spirit's maximum less its current value (party_spirit +6 and +8) as the amount
 *   and the mode as the effect, and marks the slot hit. A handler of the action table
 *   battle_action_handlers, called by battle_action_dispatch as (source, target, kind, mode). The target's result
 *   record is battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44 (-1 for none); its member
 *   record is battle_members[target] (HP +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result and slot records.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_restore_all_spirit(int unused0, int index_wide, int unused2, int value_wide) { s16 index = (s16)index_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleActionByteGapAmountMiddle *state = ((BattleActionByteGapAmountMiddle *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]));

    state->delta = party_spirit->limit - party_spirit->current;
    ((BattleActionByteGapAmountMiddle *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->value = value;
    battle_command_records[index].result_08 = 1;
    battle_slots[index].kind_08 = 1;
    (void)unused0;
    (void)unused2;
}

/* --- 0x80069DA0: battle action: store the action's power, no status check --- */

static inline s16 GetSpecialPower(int source_wide) { s16 source = (s16)source_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 index = battle_command_records[source].value - 0xF0;
    const ItemRecord *special = item_records + index;

    return special->power;
}

/*
 * battle_action_power_lookup_kind4: battle action: store the action's power, no status check.
 *
 * Game: kind 4 takes the item row's power, other kinds the kind itself; stores it with the mode
 *   and marks the slot hit. A handler of the action table battle_action_handlers, called by battle_action_dispatch as
 *   (source, target, kind, mode). The target's result record is battle_piece_tasks[target] +0x24:
 *   amount +0x3C, effect +0x44 (-1 for none); its member record is battle_members[target] (HP
 *   +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result and slot records.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_power_lookup_kind4(int source_wide, int target_wide, s32 kind, int mode_wide) { s16 source = (s16)source_wide; s16 target = (s16)target_wide; s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 power;

    switch (kind) {
    case 3:
        power = kind;
        break;
    case 4:
        power = GetSpecialPower(source);
        break;
    default:
        power = kind;
        break;
    }
    ((BattleActionPowerLookupKind4State *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->result_3C = (s16)power;
    ((BattleActionPowerLookupKind4State *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->value_44 = mode;
    battle_command_records[target].result_08 = 1;
    battle_slots[target].kind_08 = 1;
}

/* --- 0x80069E4C: battle action: store the action's power unless the target is excluded --- */

/*
 * battle_action_power_lookup: battle action: store the action's power unless the target is excluded.
 *
 * Game: a target with status 0x46190 gets none; otherwise the power comes from the weapon, enemy
 *   resource, item or offset resource row by kind, stored with the mode. A handler of the action
 *   table battle_action_handlers, called by battle_action_dispatch as (source, target, kind, mode). The target's
 *   result record is battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44 (-1 for none); its
 *   member record is battle_members[target] (HP +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result and slot records.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_power_lookup(int source_wide, int target_wide, s32 kind, int mode_wide) { s16 source = (s16)source_wide; s16 target = (s16)target_wide; s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    /* Retail leaves r11 uninitialized for every kind except 1, 4 and 5. */
    s16 power;

    if (battle_members[target]->status & 0x46190) {
        ((BattleActionPowerLookupKind4State *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->value_44 = -1;
        ((BattleActionPowerLookupKind4State *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->result_3C = -1;
        return;
    }
    switch (kind) {
    case 1:
        if (source < 4) {
            s32 index = battle_command_records[source].value;
            const MagicRecord *weapon = magic_records + index;

            power = weapon->power;
        } else {
            s32 index = battle_command_records[source].value;
            const BattleActionPowerLookupResource *resource = ((const BattleActionPowerLookupResource *)&enemy_moves) + index;

            power = resource->power_18;
        }
        break;
    case 4: {
        s32 index = battle_command_records[source].value - 0xF0;
        const ItemRecord *special = item_records + index;

        power = special->power;
        break;
    }
    case 5: {
        s16 index = battle_command_records[source].value + 0x24;
        const BattleActionPowerLookupResource *resource = ((const BattleActionPowerLookupResource *)&enemy_moves) + index;

        power = resource->power_18;
        break;
    }
    case 2:
    case 6:
    default:
        break;
    }
    ((BattleActionPowerLookupKind4State *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->result_3C = power;
    ((BattleActionPowerLookupKind4State *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->value_44 = mode;
    battle_command_records[target].result_08 = 1;
    battle_slots[target].kind_08 = 1;
}

/* --- 0x80069FF4: battle action: effect 0x1E directly, others by status roll --- */

/*
 * battle_action_effect_1e_or_status_roll: battle action: effect 0x1E directly, others by status roll.
 *
 * Game: a target with status 0x2100 gets none; mode 0x1E is stored as it is; any other goes
 *   through battle_action_status_roll. A handler of the action table battle_action_handlers, called by battle_action_dispatch as
 *   (source, target, kind, mode). The target's result record is battle_piece_tasks[target] +0x24:
 *   amount +0x3C, effect +0x44 (-1 for none); its member record is battle_members[target] (HP
 *   +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_effect_1e_or_status_roll(u32 source, int index_wide, u32 kind, int code_wide)
{ s16 index = (s16)index_wide; s8 code = (s8)code_wide; /* skies: narrowed on entry, as on PowerPC */
    ((BattleActionEffect1eOrStatusRollObject *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->field_3C = -1;

    if ((battle_members[index]->status & 0x2100) != 0) {
        ((BattleActionEffect1eOrStatusRollObject *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->field_44 = -1;
    } else if (code == 0x1E) {
        ((BattleActionEffect1eOrStatusRollObject *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->field_44 = code;
    } else {
        battle_action_status_roll(source, index, kind, code);
    }
}

/* --- 0x8006A078: battle action: revive the target with full HP --- */

/*
 * battle_action_revive_full_hp: battle action: revive the target with full HP.
 *
 * Game: only for a target with status 0x2100 (out of the battle): stores the mode and max HP as
 *   the amount and marks the slot hit; others get none. A handler of the action table
 *   battle_action_handlers, called by battle_action_dispatch as (source, target, kind, mode). The target's result
 *   record is battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44 (-1 for none); its member
 *   record is battle_members[target] (HP +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result and slot records.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_revive_full_hp(int unused0, int index_wide, int unused2, int value_wide)
{ s16 index = (s16)index_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    ((BattleActionLookupAmountDoubledState *)TASK_SLOT0(battle_piece_tasks[index]))->position = -1;

    if (!(battle_members[index]->status & 0x2100)) {
        ((BattleActionLookupAmountDoubledState *)TASK_SLOT0(battle_piece_tasks[index]))->value = -1;
        return;
    }

    ((BattleActionLookupAmountDoubledState *)TASK_SLOT0(battle_piece_tasks[index]))->value = value;
    ((BattleActionLookupAmountDoubledState *)TASK_SLOT0(battle_piece_tasks[index]))->position = battle_members[index]->hp_max;
    battle_command_records[index].result_08 = 1;
    battle_slots[index].kind_08 = 1;
    (void)unused0;
    (void)unused2;
}

/* --- 0x8006A114: battle action: roll to revive the target with half HP --- */

/*
 * battle_action_revive_roll_half_hp: battle action: roll to revive the target with half HP.
 *
 * Game: only for a target with status 0x2100: runs the status roll and, when it lands, stores half
 *   of max HP as the amount and marks the slot hit. A handler of the action table battle_action_handlers,
 *   called by battle_action_dispatch as (source, target, kind, mode). The target's result record is
 *   battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44 (-1 for none); its member record is
 *   battle_members[target] (HP +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result and slot records.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_revive_roll_half_hp(int source, int index_wide, int kind, int value_wide)
{ s16 index = (s16)index_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleActionLookupAmountDoubledState *state;

    ((BattleActionLookupAmountDoubledState *)TASK_SLOT0(battle_piece_tasks[index]))->position = -1;

    if (!(battle_members[index]->status & 0x2100)) {
        ((BattleActionLookupAmountDoubledState *)TASK_SLOT0(battle_piece_tasks[index]))->value = -1;
        return;
    }

    battle_action_status_roll(source, index, kind, value);
    state = ((BattleActionLookupAmountDoubledState *)TASK_SLOT0(battle_piece_tasks[index]));

    if (state->value != -1) {
        state->position = battle_members[index]->hp_max / 2;
        battle_command_records[index].result_08 = 1;
        battle_slots[index].kind_08 = 1;
    }
}

/* --- 0x8006A1F4: battle action: effects 0x12 onward, each blockable by the target --- */

/*
 * battle_action_effect_codes_from_12: battle action: effects 0x12 onward, each blockable by the target.
 *
 * Game: a target with status 0x6100, or with the code's bit (1 << (code - 0x12)) in its mask, gets
 *   none; codes 0x14 and 0x15 are stored directly unless mask bit 0x100 is set; others go through
 *   the status roll. A handler of the action table battle_action_handlers, called by battle_action_dispatch as
 *   (source, target, kind, mode). The target's result record is battle_piece_tasks[target] +0x24:
 *   amount +0x3C, effect +0x44 (-1 for none); its member record is battle_members[target] (HP
 *   +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_effect_codes_from_12(int source_slot, int index_wide, int kind, int value_wide)
{ s16 index = (s16)index_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember *source = battle_members[index];

    if (!(source->status & 0x6100)) {
        BattleActionEffectCodesFrom12Bool codeBlocked =
            (source->field_0E & (1 << (value - 0x12))) != 0;

        if (!codeBlocked) {
            switch (value) {
            case 0x14:
            case 0x15:
                if (!(source->field_0E & 0x100)) {
                    ((BattleActionLookupAmountDoubledState *)TASK_SLOT0(battle_piece_tasks[index]))->value = value;
                    ((BattleActionLookupAmountDoubledState *)TASK_SLOT0(battle_piece_tasks[index]))->position = -1;
                    return;
                }
                break;
            default:
                battle_action_status_roll(source_slot, index, kind, value);
                return;
            }
        }
    }

    ((BattleActionLookupAmountDoubledState *)TASK_SLOT0(battle_piece_tasks[index]))->value = -1;
    ((BattleActionLookupAmountDoubledState *)TASK_SLOT0(battle_piece_tasks[index]))->position = -1;
}

/* --- 0x8006A2C8: battle action: damage, keeping the effect pending --- */

/*
 * battle_action_damage_with_pending_effect: battle action: damage, keeping the effect pending.
 *
 * Game: a target with status 0x2100 gets none; otherwise the mode is stored at +0x46 and the
 *   damage rolled; when it would empty the target's HP the effects are cleared. A handler of the
 *   action table battle_action_handlers, called by battle_action_dispatch as (source, target, kind, mode). The
 *   target's result record is battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44 (-1 for
 *   none); its member record is battle_members[target] (HP +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_damage_with_pending_effect(int source, int index_wide, int kind, int value_wide)
{ s16 index = (s16)index_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleActionDamageWithPendingEffectState *state = ((BattleActionDamageWithPendingEffectState *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]));

    if (battle_members[index]->status & 0x2100) {
        state->value = -1;
        state->position = -1;
    } else {
        state->pending = value;
    }

    battle_action_damage(source, index, kind, 0);

    if (battle_members[index]->hp -
            ((BattleActionDamageWithPendingEffectState *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->position <= 0) {
        state->value = 0;
        state->pending = -1;
        state->lower = -1;
        state->upper = -1;
    }
}

/* --- 0x8006A388: battle action: set the effect unless the target has status 0x2100 --- */

/*
 * battle_action_effect_unless_2100: battle action: set the effect unless the target has status 0x2100.
 *
 * Game: stores -1 as amount and the mode, or -1, as the effect. A handler of the action table
 *   battle_action_handlers, called by battle_action_dispatch as (source, target, kind, mode). The target's result
 *   record is battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44 (-1 for none); its member
 *   record is battle_members[target] (HP +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_effect_unless_2100(int source, int index_wide, int kind, int value_wide) { short index = (short)index_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    int slot = index;

    ((BattleActionEffectUnless2100Inner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[slot]))->word_3C = -1;
    if (battle_members[slot]->status & 0x2100) {
        ((BattleActionEffectUnless2100Inner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[slot]))->value_44 = -1;
        return;
    }
    ((BattleActionEffectUnless2100Inner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[slot]))->value_44 = value;
}

/* --- 0x8006A3E4: battle action: roll the three status effects of an attack --- */

static inline void battle_action_roll_three_status_effects_stat(s16 *stat, BattleActionRollThreeStatusEffectsActor *actor, s32 index)
{
    if (index < 0x10) {
        *stat = actor->stats_80[index];
    } else {
        *stat = actor->stats_74[index];
    }
}

/*
 * battle_action_roll_three_status_effects: battle action: roll the three status effects of an attack.
 *
 * Game: takes attack, defence and element from the attack kind (weapon, enemy resource, item or
 *   offset resource) and rolls each of the three effects against the target. A handler of the
 *   action table battle_action_handlers, called by battle_action_dispatch as (source, target, kind, mode). The
 *   target's result record is battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44 (-1 for
 *   none); its member record is battle_members[target] (HP +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result record; draws random numbers.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_roll_three_status_effects(int source_wide, int target_wide, s32 kind, int flag_wide)
{ s16 source = (s16)source_wide; s16 target = (s16)target_wide; s8 flag = (s8)flag_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleActionRollThreeStatusEffectsActor *attacker;
    BattleActionRollThreeStatusEffectsActor *defender;
    s16 attack;
    s16 defense;
    s8 element;
    BattleActionRollThreeStatusEffectsResult *result;

    attacker = ((BattleActionRollThreeStatusEffectsActor * *)&battle_members)[source];
    defender = ((BattleActionRollThreeStatusEffectsActor * *)&battle_members)[target];
    switch (kind) {
    case 1:
        if (source < 4) {
            s32 index = battle_command_records[source].value;
            MagicRecord *weapon = magic_records + index;

            attack = attacker->attack_82;
            defense = defender->defense_98;
            element = (s8)weapon->status_chance;
        } else {
            s32 index = battle_command_records[source].value;
            EnemyMove *resource = enemy_moves + index;

            battle_action_roll_three_status_effects_stat(&attack, attacker, resource->source_stat);
            battle_action_roll_three_status_effects_stat(&defense, defender, resource->target_stat);
            element = (s8)resource->status_chance;
        }
        break;
    case 4: {
        s32 index = battle_command_records[source].value - 0xF0;
        ItemRecord *item = item_records + index;

        attack = 1;
        defense = 1;
        element = (s8)item->status_chance;
        break;
    }
    case 5: {
        s16 index = battle_command_records[source].value + 0x24;
        EnemyMove *resource = enemy_moves + index;

        battle_action_roll_three_status_effects_stat(&attack, attacker, resource->source_stat);
        battle_action_roll_three_status_effects_stat(&defense, defender, resource->target_stat);
        element = (s8)resource->status_chance;
        break;
    }
    case 2:
    case 6:
    default:
        break;
    }
    result = ((BattleActionRollThreeStatusEffectsResult *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]));
    result->value_44 = -1;
    if (((BattleActionRollThreeStatusEffectsActor * *)&battle_members)[target]->flags_1C & 0x61D0) {
        result->first_46 = -1;
    } else if (battle_roll_success_scaled(attack, defense, (s8)defender->skill_40, element) == 1) {
        result->value_44 = flag;
        result->first_46 = 3;
    } else {
        result->first_46 = -1;
    }
    if (((BattleActionRollThreeStatusEffectsActor * *)&battle_members)[target]->flags_1C & 0x6950) {
        result->second_48 = -1;
    } else if (battle_roll_success_scaled(attack, defense, (s8)defender->skill_46, element) == 1) {
        result->value_44 = flag;
        result->second_48 = 9;
    } else {
        result->second_48 = -1;
    }
    if (((BattleActionRollThreeStatusEffectsActor * *)&battle_members)[target]->flags_1C & 0x6950) {
        result->third_4A = -1;
    } else if (battle_roll_success_scaled(attack, defense, (s8)defender->skill_48, element) == 1) {
        result->value_44 = flag;
        result->third_4A = 0xB;
    } else {
        result->third_4A = -1;
    }
}

/* --- 0x8006A70C: battle action: status roll unless the target has status 0x7150 --- */

/*
 * Departure from the decomp: the
 * piece task keeps its grid piece at slot 0, host +0x28 (task.h), where the decomp
 * reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header); Decision 0010.
 *
 * When the member's flags (+0x1C) match the unit's mask, sets the piece's result
 * (+0x44 halfword, +0x3C word) to -1; otherwise runs battle_action_status_roll.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline unsigned char *object_state(void *object) {
    return *(unsigned char **)((unsigned char *)object + 0x28);
}

/*
 * battle_action_status_roll_unless_7150: battle action: status roll unless the target has status 0x7150.
 *
 * Game: a target with any of those status bits gets none; otherwise forwards to battle_action_status_roll. A
 *   handler of the action table battle_action_handlers, called by battle_action_dispatch as (source, target, kind,
 *   mode). The target's result record is battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44
 *   (-1 for none); its member record is battle_members[target] (HP +0x14, max HP +0x18, status word
 *   +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_status_roll_unless_7150(void *context, int index_wide, void *kind, void *mode) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    unsigned char *data = (unsigned char *)((void * *)&battle_members)[index];

    if ((*(u32 *)(data + 0x1C) & 0x7150) != 0) {
        unsigned char *state = object_state(((void * *)&battle_piece_tasks)[index]);

        *(s16 *)(state + 0x44) = -1;
        state = object_state(((void * *)&battle_piece_tasks)[index]);
        *(int *)(state + 0x3C) = -1;
    } else {
        ((void (*)(void *, s16, void *, void *))battle_action_status_roll)(context, index, kind, mode);
    }
}

/* --- 0x8006A774: battle action: status roll unless the target has status 0x6350 --- */

/*
 * Departure from the decomp: the
 * piece task keeps its grid piece at slot 0, host +0x28 (task.h), where the decomp
 * reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header); Decision 0010.
 *
 * When the member's flags (+0x1C) match the unit's mask, sets the piece's result
 * (+0x44 halfword, +0x3C word) to -1; otherwise runs battle_action_status_roll.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/*
 * battle_action_status_roll_unless_6350: battle action: status roll unless the target has status 0x6350.
 *
 * Game: a target with any of those status bits gets none; otherwise forwards to battle_action_status_roll. A
 *   handler of the action table battle_action_handlers, called by battle_action_dispatch as (source, target, kind,
 *   mode). The target's result record is battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44
 *   (-1 for none); its member record is battle_members[target] (HP +0x14, max HP +0x18, status word
 *   +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_status_roll_unless_6350(void *context, int index_wide, void *kind, void *mode) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    unsigned char *data = (unsigned char *)((void * *)&battle_members)[index];

    if ((*(u32 *)(data + 0x1C) & 0x6350) != 0) {
        unsigned char *state = object_state(((void * *)&battle_piece_tasks)[index]);

        *(s16 *)(state + 0x44) = -1;
        state = object_state(((void * *)&battle_piece_tasks)[index]);
        *(int *)(state + 0x3C) = -1;
    } else {
        ((void (*)(void *, s16, void *, void *))battle_action_status_roll)(context, index, kind, mode);
    }
}

/* --- 0x8006A7DC: battle action: status roll, then copy a value from the source (copy a) --- */

/*
 * battle_action_status_roll_link_value_a: battle action: status roll, then copy a value from the source (copy a).
 *
 * Game: a target with status 0x6950 gets none; otherwise runs the status roll and, when the effect
 *   landed, copies a value from the source's member record into the target's. Three table entries
 *   share this body with different fields. A handler of the action table battle_action_handlers, called by
 *   battle_action_dispatch as (source, target, kind, mode). The target's result record is
 *   battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44 (-1 for none); its member record is
 *   battle_members[target] (HP +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result and member records.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_status_roll_link_value_a(
    int sourceIndex, int index_wide, int kind, int value_wide)
{ s16 index = (s16)index_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember *source = battle_members[index];

    if (source->status & 0x6950) {
        ((BattleActionLookupAmountDoubledState *)TASK_SLOT0(battle_piece_tasks[index]))->value = -1;
        ((BattleActionLookupAmountDoubledState *)TASK_SLOT0(battle_piece_tasks[index]))->position = -1;
    } else {
        battle_action_status_roll(sourceIndex, index, kind, value);
    }

    if (value == ((BattleActionLookupAmountDoubledState *)TASK_SLOT0(battle_piece_tasks[index]))->value) {
        source->field_0C =
            battle_members[(s16)sourceIndex]->stats[1];
    }
}

/* --- 0x8006A8A8: battle action: status roll, then copy a value from the source (copy b) --- */

/*
 * battle_action_status_roll_link_value_b: battle action: status roll, then copy a value from the source (copy b).
 *
 * Game: a target with status 0x6950 gets none; otherwise runs the status roll and, when the effect
 *   landed, copies a value from the source's member record into the target's. Three table entries
 *   share this body with different fields. A handler of the action table battle_action_handlers, called by
 *   battle_action_dispatch as (source, target, kind, mode). The target's result record is
 *   battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44 (-1 for none); its member record is
 *   battle_members[target] (HP +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result and member records.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_status_roll_link_value_b(
    int sourceIndex, int index_wide, int kind, int value_wide)
{ s16 index = (s16)index_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember *source = battle_members[index];

    if (source->status & 0x6950) {
        ((BattleActionLookupAmountDoubledState *)TASK_SLOT0(battle_piece_tasks[index]))->value = -1;
        ((BattleActionLookupAmountDoubledState *)TASK_SLOT0(battle_piece_tasks[index]))->position = -1;
    } else {
        battle_action_status_roll(sourceIndex, index, kind, value);
    }

    if (value == ((BattleActionLookupAmountDoubledState *)TASK_SLOT0(battle_piece_tasks[index]))->value) {
        source->field_0C =
            battle_members[(s16)sourceIndex]->stats[1];
    }
}

/* --- 0x8006A974: battle action: status roll, then copy a value from the source (copy c) --- */

/*
 * battle_action_status_roll_link_value_c: battle action: status roll, then copy a value from the source (copy c).
 *
 * Game: a target with status 0x6950 gets none; otherwise runs the status roll and, when the effect
 *   landed, copies a value from the source's member record into the target's. Three table entries
 *   share this body with different fields. A handler of the action table battle_action_handlers, called by
 *   battle_action_dispatch as (source, target, kind, mode). The target's result record is
 *   battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44 (-1 for none); its member record is
 *   battle_members[target] (HP +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result and member records.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_status_roll_link_value_c(
    int sourceIndex, int index_wide, int kind, int value_wide)
{ s16 index = (s16)index_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember *source = battle_members[index];

    if (source->status & 0x6950) {
        ((BattleActionLookupAmountDoubledState *)TASK_SLOT0(battle_piece_tasks[index]))->value = -1;
        ((BattleActionLookupAmountDoubledState *)TASK_SLOT0(battle_piece_tasks[index]))->position = -1;
    } else {
        battle_action_status_roll(sourceIndex, index, kind, value);
    }

    if (value == ((BattleActionLookupAmountDoubledState *)TASK_SLOT0(battle_piece_tasks[index]))->value) {
        source->field_0C =
            battle_members[(s16)sourceIndex]->stats[1];
    }
}

/* --- 0x8006AA40: battle action: roll a status effect, then damage (status mask 0x2150) --- */

/*
 * battle_action_status_roll_then_damage_2150: battle action: roll a status effect, then damage (status mask 0x2150).
 *
 * Game: as battle_action_status_roll_then_damage_6950 with the mask 0x2150. A handler of the action table battle_action_handlers, called by
 *   battle_action_dispatch as (source, target, kind, mode). The target's result record is
 *   battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44 (-1 for none); its member record is
 *   battle_members[target] (HP +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_status_roll_then_damage_2150(s32 source, int index_wide, s32 kind, s32 mode) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 slot = index;
    SkiesTask **table = ((SkiesTask * *)&battle_piece_tasks);
    SkiesBattleMember **records = battle_members;
    BattleActionStatusRollThenDamage2150Inner *inner = ((BattleActionStatusRollThenDamage2150Inner *)TASK_SLOT0(table[slot]));

    if (records[slot]->status & 0x2150) {
        inner->field_44 = -1;
        inner->field_3C = -1;
    } else {
        battle_action_status_roll(source, index, kind, mode);
        inner->field_46 = inner->field_44;
    }

    battle_action_damage(source, index, kind, 0);
    if ((records[slot]->hp - ((BattleActionStatusRollThenDamage2150Inner *)TASK_SLOT0(table[slot]))->field_3C) <= 0) {
        inner->field_44 = 0;
        inner->field_46 = -1;
        inner->field_48 = -1;
        inner->field_4A = -1;
    }
}

/* --- 0x8006AB04: battle action: status roll unless the target has status 0x2150 --- */

/*
 * Departure from the decomp: the
 * piece task keeps its grid piece at slot 0, host +0x28 (task.h), where the decomp
 * reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header); Decision 0010.
 *
 * When the member's flags (+0x1C) match the unit's mask, sets the piece's result
 * (+0x44 halfword, +0x3C word) to -1; otherwise runs battle_action_status_roll.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/*
 * battle_action_status_roll_unless_2150: battle action: status roll unless the target has status 0x2150.
 *
 * Game: a target with any of those status bits gets none; otherwise forwards to battle_action_status_roll. A
 *   handler of the action table battle_action_handlers, called by battle_action_dispatch as (source, target, kind,
 *   mode). The target's result record is battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44
 *   (-1 for none); its member record is battle_members[target] (HP +0x14, max HP +0x18, status word
 *   +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_status_roll_unless_2150(void *context, int index_wide, void *kind, void *mode) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    unsigned char *data = (unsigned char *)((void * *)&battle_members)[index];

    if ((*(u32 *)(data + 0x1C) & 0x2150) != 0) {
        unsigned char *state = object_state(((void * *)&battle_piece_tasks)[index]);

        *(s16 *)(state + 0x44) = -1;
        state = object_state(((void * *)&battle_piece_tasks)[index]);
        *(int *)(state + 0x3C) = -1;
    } else {
        ((void (*)(void *, s16, void *, void *))battle_action_status_roll)(context, index, kind, mode);
    }
}

/* --- 0x8006AB6C: battle action: set the effect when the target has a linked value, else damage --- */

/*
 * battle_action_linked_effect_or_damage: battle action: set the effect when the target has a linked value, else damage.
 *
 * Game: with a linked value and without status 0x40 stores the mode and slot status 5; otherwise
 *   rolls damage with value 0 and stores no effect. A handler of the action table battle_action_handlers,
 *   called by battle_action_dispatch as (source, target, kind, mode). The target's result record is
 *   battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44 (-1 for none); its member record is
 *   battle_members[target] (HP +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result and slot records.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_linked_effect_or_damage(s32 source_slot, int index_wide, s32 kind, int value_wide)
{ s16 index = (s16)index_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember *source;
    s32 slot = index;
    SkiesTask **objects = ((SkiesTask * *)&battle_piece_tasks);
    SkiesBattleMember **sources = battle_members;
    BattleActionLinkedEffectOrDamageState *state = ((BattleActionLinkedEffectOrDamageState *)TASK_SLOT0(objects[slot]));
    source = sources[slot];

    if (source->resistances[1] != 0 && !(source->status & 0x40)) {
        state->value = value;
        battle_slots[slot].kind_08 = 5;
    } else {
        value = 0;
        battle_action_damage(source_slot, index, kind, value);
        state->value = -1;
    }
}

/* --- 0x8006AC00: run an action and flag a hit --- */

/*
 * Departure from the decomp: the piece
 * task keeps its grid piece at slot 0, host +0x28 (task.h), where the decomp reads
 * retail +0x24.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header); Decision 0010.
 *
 * Runs battle_action_status_roll; when the piece's result (+0x44) is not -1, sets
 * battle_slots[index] byte 8 to 5.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_action_run_and_flag_hit(void *context, int index_wide, void *kind, void *mode) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 *state;

    ((void (*)(void *, s16, void *, void *))battle_action_status_roll)(context, index, kind, mode);

    state = *(u8 **)(((u8 * *)&battle_piece_tasks)[index] + 0x28);
    if (*(s16 *)(state + 0x44) != -1) {
        battle_slots[index].kind_08 = 5;
    }
}

/* --- 0x8006AC68: battle action: roll a status effect, then damage (status mask 0x61D0) --- */

/*
 * battle_action_status_roll_then_damage_61d0: battle action: roll a status effect, then damage (status mask 0x61D0).
 *
 * Game: a target with status 0x61D0 gets no effect; otherwise the status roll runs and is kept at
 *   +0x46; the damage is rolled with the mode, or 0 when no effect landed, and when it would
 *   empty the target's HP the effects are cleared. A handler of the action table battle_action_handlers,
 *   called by battle_action_dispatch as (source, target, kind, mode). The target's result record is
 *   battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44 (-1 for none); its member record is
 *   battle_members[target] (HP +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_status_roll_then_damage_61d0(s32 source, int index_wide, s32 kind, s32 value)
{ s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 slot = index;
    SkiesTask **objects = ((SkiesTask * *)&battle_piece_tasks);
    SkiesBattleMember **sources = battle_members;
    BattleActionStatusRollThenDamage61d0State *state = ((BattleActionStatusRollThenDamage61d0State *)TASK_SLOT0(objects[slot]));

    if (sources[slot]->status & 0x61D0) {
        state->value = -1;
        state->position = -1;
        value = 0;
    } else {
        battle_action_status_roll(source, index, kind, value);
        state->pending = state->value;
        if (state->value == -1) {
            value = 0;
        }
    }

    battle_action_damage(source, index, kind, value);

    if (sources[slot]->hp - ((BattleActionStatusRollThenDamage61d0State *)TASK_SLOT0(objects[slot]))->position <= 0) {
        state->value = 0;
        state->pending = -1;
        state->lower = -1;
        state->upper = -1;
    }
}

/* --- 0x8006AD44: battle action: status roll unless the target has status 0x61D0 --- */

/*
 * Departure from the decomp: the
 * piece task keeps its grid piece at slot 0, host +0x28 (task.h), where the decomp
 * reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header); Decision 0010.
 *
 * When the member's flags (+0x1C) match the unit's mask, sets the piece's result
 * (+0x44 halfword, +0x3C word) to -1; otherwise runs battle_action_status_roll.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/*
 * battle_action_status_roll_unless_61d0: battle action: status roll unless the target has status 0x61D0.
 *
 * Game: a target with any of those status bits gets none; otherwise forwards to battle_action_status_roll. A
 *   handler of the action table battle_action_handlers, called by battle_action_dispatch as (source, target, kind,
 *   mode). The target's result record is battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44
 *   (-1 for none); its member record is battle_members[target] (HP +0x14, max HP +0x18, status word
 *   +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_status_roll_unless_61d0(void *context, int index_wide, void *kind, void *mode) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    unsigned char *data = (unsigned char *)((void * *)&battle_members)[index];

    if ((*(u32 *)(data + 0x1C) & 0x61D0) != 0) {
        unsigned char *state = object_state(((void * *)&battle_piece_tasks)[index]);

        *(s16 *)(state + 0x44) = -1;
        state = object_state(((void * *)&battle_piece_tasks)[index]);
        *(int *)(state + 0x3C) = -1;
    } else {
        ((void (*)(void *, s16, void *, void *))battle_action_status_roll)(context, index, kind, mode);
    }
}

/* --- 0x8006ADAC: battle action: restore all of the target's HP (second copy) --- */

/*
 * battle_action_restore_all_hp_twin: battle action: restore all of the target's HP (second copy).
 *
 * Game: as battle_action_restore_all_hp with the stores in another order. A handler of the action table
 *   battle_action_handlers, called by battle_action_dispatch as (source, target, kind, mode). The target's result
 *   record is battle_piece_tasks[target] +0x24: amount +0x3C, effect +0x44 (-1 for none); its member
 *   record is battle_members[target] (HP +0x14, max HP +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result and slot records.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_restore_all_hp_twin(int unused0, int index_wide, int unused2, int value_wide)
{ s16 index = (s16)index_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 delta = battle_members[index]->hp_max - battle_members[index]->hp;

    battle_command_records[index].result_08 = 1;
    battle_slots[index].kind_08 = 1;
    ((BattleActionByteGapAmountMiddle *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->delta = delta;
    ((BattleActionByteGapAmountMiddle *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->value = value;
    (void)unused0;
    (void)unused2;
}

/* --- 0x8006AE20: battle action: work out an attack's power and mark the target hit --- */

/*
 * battle_action_resolve_power: battle action: work out an attack's power and mark the target hit.
 *
 * Game: kind 1 reads the weapon row (party) or enemy resource row; kind 3 is the Spirit level word
 *   times a rolled byte times 10; kind 4 the item row; kind 5 the offset resource row; stores it
 *   with the flag. A handler of the action table battle_action_handlers, called by battle_action_dispatch as (source,
 *   target, kind, mode). The target's result record is battle_piece_tasks[target] +0x24: amount +0x3C,
 *   effect +0x44 (-1 for none); its member record is battle_members[target] (HP +0x14, max HP
 *   +0x18, status word +0x1C).
 * In: source, target (16-bit), kind, mode (8-bit).
 * Out: none.
 * Side effects: writes the result and slot records.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_resolve_power(int source_wide, int target_wide, s32 kind, int flag_wide)
{ s16 source = (s16)source_wide; s16 target = (s16)target_wide; s8 flag = (s8)flag_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 value;
    s32 roll;

    switch (kind) {
    case 1:
        if (source < 4) {
            s32 index = battle_command_records[source].value;
            const MagicRecord *weapon = magic_records + index;

            value = weapon->power;
        } else {
            s32 index = battle_command_records[source].value;
            const BattleActionResolvePowerResource *resource = ((const BattleActionResolvePowerResource *)&enemy_moves) + index;

            value = resource->power_18;
        }
        break;
    case 3:
        roll = flags_count_set_of_22();
        /* skies: mod rules: 10 on the console (mod_rules.h, blue_rogues_power). */
        value = party_spirit->limit * ((roll >> 8) & 0xFF) * skies_rule_blue_rogues_power();
        break;
    case 4: {
        s32 index = battle_command_records[source].value - 0xF0;
        const ItemRecord *item = item_records + index;

        value = item->power;
        break;
    }
    case 5: {
        s16 index = battle_command_records[source].value + 0x24;
        const BattleActionResolvePowerResource *resource = ((const BattleActionResolvePowerResource *)&enemy_moves) + index;

        value = resource->power_18;
        break;
    }
    case 2:
    case 6:
    default:
        break;
    }
    battle_command_records[target].result_08 = 1;
    battle_slots[target].kind_08 = 1;
    ((BattleActionPublishPowerResult *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->damage_3C = value;
    ((BattleActionPublishPowerResult *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->value_44 = flag;
}

/* --- 0x8006AFD0: damage of one battle action --- */

/*
 * Departure from the decomp: the
 * battle member keeps its retail 0x114-byte layout, so its config slot at +0x110
 * holds a guest address (guest.h) instead of a pointer, which on the host would
 * grow the member past its allocation (decision 0010); the config is read through
 * HOST(), in host byte order (battle_data.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Computes the power of an attack of the given kind (weapon, level-based, item or
 * attack-table move; kind 5 falls back to the attacker config's +0x17 element),
 * resolves it with battle_roll_scaled_amount and records the damage and value in the target's
 * result record, setting its hit and status state.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/*
 * battle_action_damage: works out the damage of one battle action and records it on the target.
 *
 * Game: every attack, magic, item or move that hits in a battle: how much damage it does.
 * In: source and target (battle member indices into battle_members: attack +0x82, magic
 *   +0x94, magic defence +0x96, defence +0x98, HP s32 +0x14), kind (1 weapon or enemy
 *   attack, 2 and 3 level-based, 4 item, 5 attack-table move), value (stored as is).
 * Out: nothing.
 * Side effects: sets the target's hit flag (battle_command_records +0x08) and state (battle_slots
 *   +0x08: 1, or 5 when the damage is at least its HP), and writes the damage and value to
 *   its result record (+0x3C, +0x44). It does not change HP. On the host, --easy-battles
 *   never sets 5 for a party member it holds up (skies_easy_battles_holds).
 * Confirmed: read from code. The member's HP at +0x14 is the field --cheat writes target
 *   (docs/cheats.md, "Mirroring a Dolphin write"). The 5 is the knock-out a single hit
 *   bigger than a member's whole HP makes: Fina fell to one under --easy-battles, which
 *   only refills HP between frames (Endymion's play session, 2026-11-17).
 */
void battle_action_damage(int source_wide, int target_wide, s32 kind, int value_wide)
{
    /* skies: narrowed on entry, as on PowerPC */
    s16 source = (s16)source_wide;
    s16 target = (s16)target_wide;
    s8 value = (s8)value_wide;
    SkiesBattleMember *attacker;
    SkiesBattleMember *defender;
    s32 element;
    MagicRecord *weapon;
    EnemyMove *attack;
    s32 strength;
    ItemRecord *item;
    s16 style;
    s32 base;
    s32 sum;
    s32 stat;
    s32 flags;
    s32 power;
    s32 damage;

    attacker = battle_members[source];
    defender = battle_members[target];

    switch (kind) {
    case 1:
        if (source < 4) {
            weapon = &magic_records[battle_command_records[source].value];
            style = ((s8 *)&game_progress)[source + 0x328];
            element = weapon->element;
            if (element < 0 || element > 5) {
                element = battle_members[source]->weapon_element;
            }
            if (weapon->kind == 0) {
                sum = attacker->stats[1];
                sum += weapon->power;
                power = sum * 2 - defender->extras[2];
            } else if (style == 2 || style == 1) {
                sum = attacker->stats[1];
                sum += weapon->power;
                power = sum * 2 - defender->extras[2];
            } else {
                base = attacker->extras[0];
                if (style == 0) {
                    base += vyse_titles[(s8)party_work_out_vyse_title()].bonus_1C;
                }
                sum = base * 2;
                power = sum - defender->extras[1];
                power *= weapon->power;
                power /= 10;
            }
        } else {
            attack = &enemy_moves[battle_command_records[source].value];
            element = attack->element;
            if (attack->physical != 0) {
                sum = battle_members[source]->stats[1];
                sum += attack->power;
                power = sum * 2 - defender->extras[2];
            } else {
                sum = battle_members[source]->extras[0] * 2;
                power = sum - defender->extras[1];
                power *= attack->power;
                power /= 10;
            }
        }
        break;
    case 3:
        element = magic_records[60].element;
        flags = flags_count_set_of_22();
        /* skies: mod rules: 10 on the console (mod_rules.h, blue_rogues_power). */
        power = (s16)(party_spirit->limit * (u8)flags * skies_rule_blue_rogues_power());
        break;
    case 2:
        element = magic_records[61].element;
        /* skies: mod rules: 100 on the console (mod_rules.h, prophecy_power). */
        power = party_spirit->limit * skies_rule_prophecy_power();
        break;
    case 4:
        item = &item_records[battle_command_records[source].value - 0xF0];
        strength = item->power;
        element = item->value_1E;
        if (element < 0 || element > 5) {
            element = battle_members[source]->weapon_element;
        }
        if (item->value_1F != 0) {
            stat = defender->extras[2];
        } else {
            stat = defender->extras[1];
        }
        power = strength * 2 - stat;
        break;
    case 5:
        attack = &enemy_moves[(s16)(battle_command_records[source].value + 0x24)];
        element = attack->element;
        if (element < 0 || element > 5) {
            element = ((BattleActionDamageProfile *)HOST(attacker->config))->element_17;
        }
        if (attack->physical != 0) {
            sum = attacker->stats[1];
            sum += attack->power;
            power = sum * 2 - defender->extras[2];
        } else {
            sum = attacker->extras[0] * 2;
            power = sum - defender->extras[1];
            power *= attack->power;
            power /= 10;
        }
        break;
    case 6:
        break;
    }

    damage = ((s16 (*)(s32, s32, SkiesBattleMember *, SkiesBattleMember *))battle_roll_scaled_amount)((s16)power, (s16)element, attacker, defender);
    battle_command_records[target].result_08 = 1;
    battle_slots[target].kind_08 = 1;
    /* skies: --easy-battles holds the party up, so no hit knocks a party member out
     * (src/features/cheats/easy_battles.c). */
    if (battle_members[target]->hp <= damage && !skies_easy_battles_holds(target)) {
        battle_slots[target].kind_08 = 5;
    }
    ((BattleActionDamageResult *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->damage_3C = damage;
    ((BattleActionDamageResult *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->value_44 = value;
}

/* --- 0x8006B3C4: battle action: set the target's status bit 0x1 --- */

/*
 * battle_action_set_status_1: battle action: set the target's status bit 0x1.
 *
 * Game: sets the bit in the member record.
 * In: unused, the slot (16-bit).
 * Out: none.
 * Side effects: writes the member record.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_action_set_status_1(void* context, int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    (void)context;
    battle_members[index]->status |= 1;
}

/* --- 0x8006B3E8: no-op battle action handler --- */

/* No-op battle action handler: battle_action_handlers entries for modes 2, 0x2D,
   0x34..0x3C, 0x4B and 0x4C (dispatched by battle_action_dispatch). */
void battle_action_handler_noop(void) {
}
