/*
 * character_draw: drawing a battle character and advancing its motion..
 */

#include "battle_setup.h"
#include "battle_object.h"
#include "battle_resource.h"
#include "guest.h"
#include "task.h"
#include "battle_globals.h"
#include "battle_slot.h"
#include "live_hooks.h"

typedef signed short s16;
typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;
typedef signed char s8;
typedef signed int s32;
typedef unsigned short u16;

typedef struct {
    u32 flags_00;
    char pad04[8];
    f32 field_0c;
    char pad10[0x18];
} BattleCharacterDrawForRecordContext;

typedef struct {
    char pad0[0x8];
    u32 flags_08;
    char pad0c[8];
    f32 field_14;
} BattleCharacterDrawForRecordEntry;

typedef struct {
    char pad0[0x5c];
    GuestPtr field_5c;
    GuestPtr field_60;
    char pad64[4];
    f32 field_68;
    char pad6c[4];
    int flag_70;
    char pad74[0x68];
    GuestPtr entries_dc;
    char pade0[8];
    s16 previous_e8;
    s16 current_ea;
    u32 flags_ec;
    char padf0[0x64];
    GuestPtr field_154;
    char pad158[0xc];
    f32 field_164;
} BattleCharacterDrawForRecordState;

typedef struct {
    char pad0[8];
    GuestPtr field_08;
    char pad0c[8];
    s16 type_14;
    char pad16[6];
    f32 vec_1c[3];
    u32 field_28;
    u32 field_2c;
    u32 field_30;
    f32 vec_34[3];
    char pad40[4];
    u8 field_44;
    char pad45[7];
    BattleCharacterDrawForRecordState *state;
} BattleCharacterDrawForRecordInner;

typedef struct {
    char pad0[0x24];
    BattleCharacterDrawForRecordInner *inner;
} BattleCharacterDrawForRecordObj;

typedef struct BattleCharacterHandlerStartMotionTaskState {
    char pad0[0x2];
    s16 field_02;
    char pad04[0xe];
    s16 state_12;
    char pad14[0xd4];
    s16 field_e8;
} BattleCharacterHandlerStartMotionTaskState;

typedef struct BattleCharacterHandlerStartMotionTaskInner {
    char pad0[0x4c];
    BattleCharacterHandlerStartMotionTaskState *state;
} BattleCharacterHandlerStartMotionTaskInner;

typedef struct BattleCharacterHandlerStartMotionTaskPayload {
    char pad0[0x4];
    SkiesTask *object_04;
    SkiesTask *object_08;
    s16 field_0c;
    s16 field_0e;
    s16 field_10;
    s16 field_12;
    s16 field_14;
    s16 field_16;
} BattleCharacterHandlerStartMotionTaskPayload;

typedef struct BattleCharacterHandlerStartMotionTaskTask {
    char pad0[0x24];
    BattleCharacterHandlerStartMotionTaskPayload *payload;
} BattleCharacterHandlerStartMotionTaskTask;

typedef struct BattleCharacterMarkGridCellsActor {
    s8 id_00;
    u8 pad_01[0xEB];
    u32 flags_EC;
} BattleCharacterMarkGridCellsActor;

typedef struct BattleCharacterMarkGridCellsOwner {
    u8 pad_00[0x10];
    GuestPtr record_10;         /* the registry node */
    u8 pad_14[8];
    f32 y_1C;
    u8 pad_20[4];
    f32 x_24;
    u8 pad_28[0x24];
    BattleCharacterMarkGridCellsActor *actor_4C;
} BattleCharacterMarkGridCellsOwner;

typedef struct BattleObjectTableFloatPairData {
    s16 index_00;
} BattleObjectTableFloatPairData;

typedef struct {
    char pad0[0x10];
    float value_10;
    float value_14;
} TableEntry;

typedef struct {
    u8 id;
    char pad1[0xdb];
    GuestPtr table_dc;
    char pade0[0x48];
    float field_128;
    float field_12c;
    float field_130;
    char pad134[0x28];
    char field_15c[1];
} BattleCharacterSeedMotionScalarsState;

typedef struct {
    char pad0[0x4c];
    BattleCharacterSeedMotionScalarsState *state;
} BattleCharacterSeedMotionScalarsInner;

typedef struct {
    char pad0[0x24];
    BattleCharacterSeedMotionScalarsInner *inner;
} BattleCharacterSeedMotionScalarsObj;

typedef struct {
    u32 flags_00;
    char pad04[0x8];
    f32 field_0c;
    char pad10[0x18];
} BattleCharacterDrawSecondPassContext;

typedef struct {
    char pad0[0x5c];
    GuestPtr field_5c;
    GuestPtr field_60;
    char pad64[0x10];
    char field_74[0x10];
    char field_84[0xd0];
    GuestPtr field_154;
    char pad158[0x10c];
    f32 field_264;
    f32 field_268;
    f32 field_26c;
    f32 field_270;
    f32 field_274;
    f32 field_278;
    f32 field_27c;
    int field_280;              /* rotation angles */
    int field_284;
    int field_288;
    u8 field_28c;
} BattleCharacterDrawSecondPassState;

typedef struct {
    GuestPtr field_00;
    char pad04[0x48];
    BattleCharacterDrawSecondPassState *state;
} BattleCharacterDrawSecondPassInner;

typedef struct {
    char pad0[0x24];
    BattleCharacterDrawSecondPassInner *inner;
} BattleCharacterDrawSecondPassObj;

typedef struct {
    char pad0[0x5c];
    GuestPtr field_5c;
    char pad60[0x8];
    f32 field_68;
    char pad6c[0xe8];
    GuestPtr field_154;
} BattleCharacterDrawShadowPassState;

typedef struct {
    char pad0[0x44];
    u8 field_44;
} BattleCharacterDrawShadowPassActor;

typedef struct BattleCharacterPushDrawContextContext {
    u32 flags_00;
    u32 mask_04;
    u32 flags_08;
    f32 field_0C;
    f32 field_10;
    f32 field_14;
    f32 field_18;
    u32 word_1C;
    u32 word_20;
    u32 word_24;
} BattleCharacterPushDrawContextContext;

typedef struct BattleCharacterPushDrawContextArg {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0C;
    char pad_10[8];
    u32 word_18;
    u32 word_1C;
    char pad_20[8];
    int flag_28;
    u32 word_2C;
    int flag_30;
} BattleCharacterPushDrawContextArg;

typedef struct BattleCharacterDrawAndAdvanceRecord {
    u8 pad_00[0x8];
    u32 flags_08;
    u8 pad_0C[0x8];
    f32 step_14;
} BattleCharacterDrawAndAdvanceRecord;

typedef struct BattleCharacterDrawAndAdvanceClip {
    u8 pad_00[0x4];
    u32 count_04;
} BattleCharacterDrawAndAdvanceClip;

typedef struct BattleCharacterDrawAndAdvanceState {
    s8 slot_00;
    u8 pad_01[0x4F];
    u32 flags_50;
    u8 pad_54[0x8];
    GuestPtr clip_5C;
    GuestPtr blend_60;
    u8 pad_64[0x4];
    f32 frame_68;
    f32 rate_6C;
    s32 done_70;
    u8 pose_74[0x10];
    u8 pose_84[0x58];
    GuestPtr records_DC;
    u8 pad_E0[0x8];
    s16 next_E8;
    s16 current_EA;
    u32 flags_EC;
    u32 flags_F0;
    u8 pad_F4[0x48];
    f32 position_13C[3];
    u32 rotation_148[3];
    GuestPtr model_154;
    u8 pad_158[0x8];
    f32 alpha_160;
    f32 value_164;
    u8 pad_168[0x8C];
    GuestPtr resource_1F4;
    u8 pad_1F8[0x4];
    GuestPtr matrix_1FC;
    u8 pad_200[0x96];
    s8 result_296;
} BattleCharacterDrawAndAdvanceState;

typedef struct BattleCharacterDrawAndAdvanceInner {
    u8 pad_00[0x8];
    GuestPtr resource_08;
    u8 pad_0C[0x10];
    f32 position_1C[3];
    s32 rotation_28[3];
    f32 scale_34[3];
    u8 pad_40[0x4];
    u8 id_44;
    u8 pad_45[0x7];
    BattleCharacterDrawAndAdvanceState *state_4C;
} BattleCharacterDrawAndAdvanceInner;

typedef struct BattleCharacterDrawAndAdvanceAux {
    GuestPtr model_00;
    u8 pad_04[0x4];
    GuestPtr resource_08;
    u8 pad_0C[0x38];
    u8 id_44;
} BattleCharacterDrawAndAdvanceAux;

typedef struct BattleCharacterDrawAndAdvanceDraw {
    u32 words_00[3];
    f32 value_0C;
    u32 words_10[6];
} BattleCharacterDrawAndAdvanceDraw;

typedef struct BattleActorDeparturePhasesPath {
    char pad_00[0x10];
    char pad_0c[0x28];
    void *list_30;
} BattleActorDeparturePhasesPath;

typedef struct BattleActorDeparturePhasesState {
    s8 id_00;
    char pad_01[1];
    s16 type_02;
    char pad_04[0x0e];
    s16 state_12;
    char pad_14[0xd0];
    s16 field_e4;
    char pad_e6[6];
    u32 flags_ec;
    u32 flags_f0;
    char pad_f4[0x40];
    s32 field_134;
    s16 field_138;
    char pad_13a[0xa2];
    GuestPtr field_1dc;
    char pad_1e0[0x18];
    s16 field_1f8;
    char pad_1fa[0x12];
    s16 value_20c;
    s16 value_20e;
    s16 value_210;
    s16 value_212;
    char pad_214[0x84];
    GuestPtr field_298;
} BattleActorDeparturePhasesState;

typedef struct BattleActorDeparturePhasesInner {
    char pad_00[0x10];
    GuestPtr path_10;
    char pad_14[0x38];
    BattleActorDeparturePhasesState *state_4c;
} BattleActorDeparturePhasesInner;

typedef struct BattlePartyCharacterWaitingTaskRecord {
    char pad_00[0x10];
    f32 value_10;
    f32 value_14;
} BattlePartyCharacterWaitingTaskRecord;

typedef struct BattlePartyCharacterWaitingTaskState {
    u8 field_00;
    char pad_01[0x1];
    s16 field_02;
    char pad_04[0x2];
    s16 field_06;
    s16 field_08;
    char pad_0A[0x8];
    s16 field_12;
    char pad_14[0x5C];
    s32 field_70;
    char pad_74[0x68];
    GuestPtr records_DC;
    char pad_E0[0x4];
    s16 field_E4;
    s16 field_E6;
    s16 field_E8;
    char pad_EA[0x2];
    u32 flags_EC;
    u32 flags_F0;
    char pad_F4[0x28];
    f32 field_11C;
    f32 field_120;
    f32 field_124;
    f32 field_128;
    f32 field_12C;
    f32 field_130;
    char pad_134[0x28];
    f32 field_15C;
} BattlePartyCharacterWaitingTaskState;

typedef struct BattlePartyCharacterWaitingTaskInner {
    char pad_00[0x2C];
    s32 field_2C;
    char pad_30[0x1C];
    BattlePartyCharacterWaitingTaskState *state_4C;
} BattlePartyCharacterWaitingTaskInner;

typedef SkiesTask SkiesTask;
typedef struct BattleCharacterMotionSequenceTaskPayload {
    s8 index_00;
    char pad_01[0x3];
    SkiesTask *object_04;
    void *object_08;
    s16 values_0C[6];
} BattleCharacterMotionSequenceTaskPayload;

typedef struct BattleCharacterMotionSequenceTaskState {
    char pad_00[0x6];
    s16 field_06;
    char pad_08[0x10];
    s16 field_18;
    s16 field_1A;
    char pad_1C[0xD0];
    u32 flags_EC;
    u32 flags_F0;
    char pad_F4[0x40];
    s32 field_134;
} BattleCharacterMotionSequenceTaskState;

typedef struct BattleCharacterMotionSequenceTaskInner {
    char pad_00[0x4C];
    BattleCharacterMotionSequenceTaskState *state_4C;
} BattleCharacterMotionSequenceTaskInner;

typedef struct BattleCharacterMotionSequenceTaskTask {
    char pad_00[0x18];
    char state_18;
    unsigned char state_19;
    char pad_1A[0xA];
    BattleCharacterMotionSequenceTaskPayload *payload_24;
} BattleCharacterMotionSequenceTaskTask;

typedef struct BattleCharacterHandlerBootstrapDrawAState {
    char pad_00[0x2];
    s16 field_02;
    char pad_04[0x0E];
    s16 state_12;
    char pad_14[0xD4];
    s16 field_E8;
} BattleCharacterHandlerBootstrapDrawAState;

typedef struct BattleCharacterHandlerBootstrapDrawAInner {
    char pad_00[0x4C];
    BattleCharacterHandlerBootstrapDrawAState *state_4C;
} BattleCharacterHandlerBootstrapDrawAInner;

typedef struct BattleCharacterHandlerBootstrapDrawAPayload {
    char pad_00[0x4];
    SkiesTask *object_04;
    SkiesTask *object_08;
    s16 field_0C;
    s16 field_0E;
} BattleCharacterHandlerBootstrapDrawAPayload;

typedef struct BattleCharacterHandlerBootstrapDrawATask {
    char pad_00[0x24];
    BattleCharacterHandlerBootstrapDrawAPayload *payload_24;
} BattleCharacterHandlerBootstrapDrawATask;

typedef struct BattleActorArrivalDeparturePhasesState {
    s8 field_00;
    u8 pad_01[0x1];
    s16 field_02;
    u8 pad_04[0x2];
    s16 field_06;
    s16 field_08;
    u8 pad_0A[0x8];
    s16 field_12;
    u8 pad_14[0x3C];
    u32 flags_50;
    u8 pad_54[0x1C];
    s32 field_70;
    u8 pad_74[0x70];
    s16 field_E4;
    s16 field_E6;
    u8 pad_E8[0x4];
    u32 flags_EC;
    u32 flags_F0;
    u8 pad_F4[0x40];
    s32 field_134;
    s16 field_138;
    u8 pad_13A[0xA2];
    u32 field_1DC;
    u8 pad_1E0[0x18];
    s16 field_1F8;
    u8 pad_1FA[0x9E];
    GuestPtr field_298;
} BattleActorArrivalDeparturePhasesState;

typedef struct BattleActorArrivalDeparturePhasesModel {
    u8 pad_00[0x10];
    char field_0C[0x28];
    void *field_30;
} BattleActorArrivalDeparturePhasesModel;

typedef struct BattleActorArrivalDeparturePhasesInner {
    u8 pad_00[0x10];
    GuestPtr model_10;
    u8 pad_14[0x38];
    BattleActorArrivalDeparturePhasesState *state_4C;
} BattleActorArrivalDeparturePhasesInner;

typedef struct BattleActorArrivalDeparturePhasesObject {
    u8 pad_00[0x24];
    BattleActorArrivalDeparturePhasesInner *inner_24;
} BattleActorArrivalDeparturePhasesObject;

typedef struct BattlePartyCharacterTaskRecord {
    u8 pad_00[0x10];
    f32 value_10;
    f32 value_14;
} BattlePartyCharacterTaskRecord;

typedef struct BattlePartyCharacterTaskPath {
    u8 pad_00[0x30];
    void *resource_30;
} BattlePartyCharacterTaskPath;

typedef union BattlePartyCharacterTaskActorId {
    s8 signed_value;
    u8 unsigned_value;
} BattlePartyCharacterTaskActorId;

typedef struct BattlePartyCharacterTaskState {
    BattlePartyCharacterTaskActorId id_00;
    u8 pad_01;
    s16 animation_02;
    u8 pad_04[2];
    s16 mode_06;
    s16 submode_08;
    u8 pad_0A[8];
    s16 state_12;
    u8 pad_14[0x3C];
    s32 flags_50;
    u8 pad_54[0x88];
    GuestPtr records_DC;
    u8 pad_E0[4];
    s16 animation_E4;
    s16 animation_E6;
    s16 animation_E8;
    u8 pad_EA[2];
    s32 flags_EC;
    s32 flags_F0;
    u8 pad_F4[0x28];
    f32 coordinate_11C;
    f32 coordinate_120;
    f32 coordinate_124;
    f32 value_128;
    f32 value_12C;
    f32 value_130;
    s32 active_134;
    s16 timer_138;
    u8 pad_13A[0x22];
    u8 animation_data_15C[0xB0];
    s16 action_20C;
    s16 argument_20E;
    s16 slot_210;
    s16 extra_212;
    u32 retry_214;
    u8 pad_218[0x80];
    u32 handle_298;
} BattlePartyCharacterTaskState;

typedef struct BattlePartyCharacterTaskInner {
    u8 pad_00[0x10];
    GuestPtr path_10;
    u8 pad_14[0x18];
    s32 field_2C;
    u8 pad_30[0x18];
    GuestPtr field_48;
    BattlePartyCharacterTaskState *state_4C;
} BattlePartyCharacterTaskInner;

typedef struct BattlePartyCharacterTaskObject {
    u8 pad_00[0x24];
    BattlePartyCharacterTaskInner *inner_24;
} BattlePartyCharacterTaskObject;

typedef struct BattleEnemyCharacterTaskState {
    BattlePartyCharacterTaskActorId id_00;
    u8 pad_01;
    s16 animation_02;
    u8 pad_04[2];
    s16 mode_06;
    s16 submode_08;
    u8 pad_0A[8];
    s16 state_12;
    u8 pad_14[0x14];
    s8 bytes_28[10];
    u8 pad_32[0x1E];
    s32 flags_50;
    u8 pad_54[0x1C];
    s32 field_70;
    u8 pad_74[0x68];
    GuestPtr records_DC;
    u8 pad_E0[4];
    s16 animation_E4;
    s16 animation_E6;
    s16 animation_E8;
    u8 pad_EA[2];
    s32 flags_EC;
    s32 flags_F0;
    u8 pad_F4[4];
    f32 destination_F8[3];
    u8 pad_104[0x18];
    f32 coordinate_11C;
    f32 coordinate_120;
    f32 coordinate_124;
    f32 value_128;
    f32 value_12C;
    f32 value_130;
    s32 active_134;
    s16 timer_138;
    u8 pad_13A[0x22];
    u8 animation_data_15C[8];
    f32 timer_164;
    u8 pad_168[0x74];
    GuestPtr owner_1DC;
    u8 pad_1E0[0x10];
    s8 field_1F0;
    s8 field_1F1;
    u8 pad_1F2[0x1A];
    s16 action_20C;
    s16 argument_20E;
    s16 slot_210;
    s16 extra_212;
    u32 retry_214;
    u8 pad_218[0x80];
    u32 handle_298;
} BattleEnemyCharacterTaskState;

typedef struct BattleEnemyCharacterTaskInner {
    u8 pad_00[0x10];
    GuestPtr path_10;
    u8 pad_14[8];
    f32 position_1C;
    u8 pad_20[4];
    f32 position_24;
    u8 pad_28[4];
    u32 field_2C;
    u8 pad_30[0x1C];
    BattleEnemyCharacterTaskState *state_4C;
} BattleEnemyCharacterTaskInner;

typedef struct BattleEnemyCharacterTaskObject {
    u8 pad_00[0x24];
    BattleEnemyCharacterTaskInner *inner_24;
} BattleEnemyCharacterTaskObject;

typedef struct BattlePartyCharacterActingTaskInner {
    u8 pad_00[0x10];
    GuestPtr path_10;
    u8 pad_14[0x18];
    s32 field_2C;
    u8 pad_30[0x1C];
    BattlePartyCharacterTaskState *state_4C;
} BattlePartyCharacterActingTaskInner;

typedef struct BattlePartyCharacterActingTaskObject {
    u8 pad_00[0x24];
    BattlePartyCharacterActingTaskInner *inner_24;
} BattlePartyCharacterActingTaskObject;

typedef struct BattlePartyCharacterActingTaskGlobal {
    u8 pad_00[0x68];
    u32 field_68;
    u8 pad_6C[0x80];
    f32 scale_EC;
} BattlePartyCharacterActingTaskGlobal;

typedef struct {
    char pad_00[0x08];
    u32 flags_08;
    char pad_0C[0x0C];
} IndexedEntry;

typedef struct {
    char pad0[0x10];
    s16 state_10;
} StateRecord;

typedef struct {
    char pad0[0x4c];
    StateRecord *state;
} Inner;

typedef struct {
    char pad0[0x24];
    Inner *inner;
} Outer;

typedef struct BattleActorAnimationInSixGroupsStateRecord {
    char pad0[0x2];
    s16 state_2;
} BattleActorAnimationInSixGroupsStateRecord;

typedef struct BattleActorAnimationInSixGroupsInner {
    char pad0[0x4c];
    BattleActorAnimationInSixGroupsStateRecord *state;
} BattleActorAnimationInSixGroupsInner;

typedef struct BattleCharacterIsActingInner BattleCharacterIsActingInner;

typedef struct BattleCharacterIsActingObject BattleCharacterIsActingObject;

typedef struct BattleCharacterStartQueuedActionState {
    s8 id;
    u8 pad_01[3];
    s8 player;
    u8 pad_05[1];
    s16 mode;
    u8 pad_08[2];
    s16 input;
    u8 pad_0C[6];
    s16 value_12;
    u8 pad_14[8];
    s16 value_1C;
    u8 pad_1E[2];
    s16 value_20;
    u8 pad_22[5];
    s8 sequence[0x12];
    u8 pad_39[0x17];
    u32 flags_50;
    u8 pad_54[0x90];
    s16 value_E4;
    u8 pad_E6[2];
    s16 value_E8;
    u8 pad_EA[2];
    u32 flags_EC;
    u32 flags_F0;
    u8 pad_F4[0x40];
    u32 field_134;
    u8 pad_138[0xA4];
    GuestPtr handle_1DC;
} BattleCharacterStartQueuedActionState;

typedef struct BattleCharacterStartQueuedActionInner {
    u8 pad_00[0x4C];
    BattleCharacterStartQueuedActionState *state;
} BattleCharacterStartQueuedActionInner;

typedef struct BattleActorStateAllowsModeState {
    s8 index_00;
    char pad_01[5];
    s16 mode_06;
    char pad_08[0x42];
    s16 state_4A;
    char pad_4C[0xA4];
    u32 flags_f0;
} BattleActorStateAllowsModeState;

typedef struct BattleActorStateAllowsModeInner {
    char pad_00[0x4C];
    BattleActorStateAllowsModeState *state_4C;
} BattleActorStateAllowsModeInner;

typedef struct FlagBlock {
    char pad0[0xEC];
    u32 flags_ec;
    u32 flags_f0;
    u32 flags_f4;
} FlagBlock;

typedef struct BattleActorClearPendingActionBitsInner {
    char pad0[0x4C];
    FlagBlock *flags;
} BattleActorClearPendingActionBitsInner;

typedef struct BattleActorDeriveRequestBitsFlagBlock {
    char pad0[0x4A];
    s16 mode;
    char pad4C[0xA0];
    u32 flags_ec;
    u32 flags_f0;
    u32 flags_f4;
} BattleActorDeriveRequestBitsFlagBlock;

typedef struct BattleActorDeriveRequestBitsInner {
    char pad0[0x4C];
    BattleActorDeriveRequestBitsFlagBlock *flags;
} BattleActorDeriveRequestBitsInner;

typedef struct BattleObjectSetModeFromRecordEntry {
    char pad0[2];
    s16 type;
    char pad4[4];
    u32 flags;
    char padC[0xC];
} BattleObjectSetModeFromRecordEntry;

typedef BattleResourceEntry BattleObjectSetModeFromRecordLevel3;

typedef BattleResourceNode BattleObjectSetModeFromRecordLevel2;

typedef struct BattleObjectSetModeFromRecordLevel1 {
    char pad0[0x10];
    GuestPtr level2;
    char pad14[0x30];
    unsigned char state44;
} BattleObjectSetModeFromRecordLevel1;

typedef struct BattleActorReactToHitPath {
    char pad_0[0x38];
    void *path;
} BattleActorReactToHitPath;

typedef struct BattleActorReactToHitObj {
    char pad_0[0x24];
    BattleObject *state;
} BattleActorReactToHitObj;

typedef struct BattleCharacterActionArchiveNameHeader {
    u8 pad_00[0x10];
    GuestPtr name_10;           /* the registry node */
    u8 pad_14[0x38];
    s16 *record_4C;
} BattleCharacterActionArchiveNameHeader;

typedef struct BattleCharacterActionArchiveNameObject {
    u8 pad_00[0x24];
    BattleCharacterActionArchiveNameHeader *header_24;
} BattleCharacterActionArchiveNameObject;

typedef struct BattleActorRouteResultFlagsState {
    s8 value_00;
    u8 pad_01[5];
    s16 coordinate_06;
    s16 coordinate_08;
    u8 pad_0A[6];
    s16 selector_10;
    u8 pad_12[2];
    s16 coordinate_14;
    s16 coordinate_16;
    u8 pad_18[0xD4];
    u32 flags_EC;
    u8 pad_F0[0x11C];
    s16 selector_20C;
    s16 value_20E;
} BattleActorRouteResultFlagsState;

typedef struct BattleActorRouteResultFlagsInner {
    u8 pad_00[0x4C];
    BattleActorRouteResultFlagsState* state_4C;
} BattleActorRouteResultFlagsInner;

typedef struct BattleActorRouteResultFlagsGlobalState {
    u8 pad_00[0x3C];
    u32 flags_3C;
} BattleActorRouteResultFlagsGlobalState;

typedef struct BattleActorRouteDispatchState {
    s8 value_00;
    u8 pad_01[5];
    s16 coordinate_06;
    s16 coordinate_08;
    u8 pad_0A[6];
    s16 selector_10;
    u8 pad_12[2];
    s16 coordinate_14;
    s16 coordinate_16;
    u8 pad_18[0x38];
    u32 flags_50;
    u8 pad_54[0x98];
    u32 flags_EC;
    u8 pad_F0[0x11C];
    s16 selector_20C;
    s16 value_20E;
    u8 pad_210[0x88];
    GuestPtr field_298;
} BattleActorRouteDispatchState;

typedef struct BattleActorRouteDispatchInner {
    u8 pad_00[0x10];
    GuestPtr field_10;
    u8 pad_14[0x38];
    BattleActorRouteDispatchState *state_4C;
} BattleActorRouteDispatchInner;

typedef struct BattleActorRouteDispatchOwner {
    u8 pad_00[0x24];
    BattleActorRouteDispatchInner *inner_24;
} BattleActorRouteDispatchOwner;

typedef struct BattleActorStartFollowUpRouteState {
    s8 value_00;
    u8 pad_01[5];
    s16 coordinate_06;
    s16 coordinate_08;
    u8 pad_0A[6];
    s16 selector_10;
    u8 pad_12[2];
    s16 coordinate_14;
    s16 coordinate_16;
    u8 pad_18[0x38];
    u32 flags_50;
    u8 pad_54[0x98];
    u32 flags_EC;
    u8 pad_F0[0x11C];
    s16 selector_20C;
    s16 value_20E;
    u8 pad_210[0x88];
    void *field_298;
} BattleActorStartFollowUpRouteState;

typedef struct BattleActorStartFollowUpRouteInner {
    u8 pad_00[0x10];
    void *field_10;
    u8 pad_14[0x38];
    BattleActorStartFollowUpRouteState *state_4C;
} BattleActorStartFollowUpRouteInner;

typedef struct BattleCharacterFinishHistoryEntryEntry {
    s8 index;
    unsigned char pad_001[0x1F];
    s16 value;
    unsigned char pad_022[0xCA];
    u32 flags;
    unsigned char pad_0F0[0x44];
    u32 state;
    unsigned char pad_138[0xA4];
    GuestPtr handle;
} BattleCharacterFinishHistoryEntryEntry;

typedef struct PositionRecord {
    char pad0[8];
    Vec3f position;
    char pad14[0x20];
} PositionRecord;

typedef struct PositionTable {
    char pad0[0x154];
    GuestPtr records;
} PositionTable;

typedef struct PositionState {
    char pad0[0x14];
    s16 recordNumber;
    char pad16[6];
    Vec3f offset;
    u32 rotation[3];
    char pad34[0x18];
    PositionTable *table;
} PositionState;

_Static_assert(sizeof(BattleCharacterDrawForRecordEntry) == 0x18, "the .std records are 0x18 bytes");
_Static_assert(__builtin_offsetof(BattleCharacterDrawForRecordState, field_154) == 0x154 && __builtin_offsetof(BattleCharacterDrawForRecordState, field_164) == 0x164, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCharacterDrawForRecordInner, vec_34) == 0x34 && __builtin_offsetof(BattleCharacterDrawForRecordInner, field_44) == 0x44, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCharacterDrawForRecordInner, state) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCharacterMarkGridCellsOwner, y_1C) == 0x1C && __builtin_offsetof(BattleCharacterMarkGridCellsOwner, x_24) == 0x24, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCharacterMarkGridCellsOwner, actor_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(TableEntry) == 0x18, "the .std records are 0x18 bytes");
_Static_assert(__builtin_offsetof(BattleCharacterSeedMotionScalarsState, field_128) == 0x128 && __builtin_offsetof(BattleCharacterSeedMotionScalarsState, field_15c) == 0x15C, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCharacterSeedMotionScalarsInner, state) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCharacterDrawSecondPassState, field_74) == 0x74 && __builtin_offsetof(BattleCharacterDrawSecondPassState, field_154) == 0x154, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCharacterDrawSecondPassState, field_264) == 0x264 && __builtin_offsetof(BattleCharacterDrawSecondPassState, field_28c) == 0x28C, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCharacterDrawSecondPassInner, state) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCharacterDrawShadowPassState, field_68) == 0x68, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCharacterDrawShadowPassState, field_154) == 0x154, "the battle state keeps retail offsets");
_Static_assert(sizeof(BattleCharacterDrawAndAdvanceRecord) == 0x18, "the .std records are 0x18 bytes");
_Static_assert(__builtin_offsetof(BattleCharacterDrawAndAdvanceState, records_DC) == 0xDC && __builtin_offsetof(BattleCharacterDrawAndAdvanceState, model_154) == 0x154, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCharacterDrawAndAdvanceState, matrix_1FC) == 0x1FC && __builtin_offsetof(BattleCharacterDrawAndAdvanceState, result_296) == 0x296, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCharacterDrawAndAdvanceInner, position_1C) == 0x1C && __builtin_offsetof(BattleCharacterDrawAndAdvanceAux, id_44) == 0x44, "the model references keep retail offsets");
_Static_assert(__builtin_offsetof(BattleCharacterDrawAndAdvanceInner, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleActorDeparturePhasesPath, pad_0c) == __builtin_offsetof(BattleResourceNode, name_10), "BattleResourceNode");
_Static_assert(__builtin_offsetof(BattleActorDeparturePhasesPath, list_30) == __builtin_offsetof(BattleResourceNode, table_38), "BattleResourceNode");
_Static_assert(__builtin_offsetof(BattleActorDeparturePhasesState, value_20c) == 0x20C, "the queued values are retail +0x20C");
_Static_assert(__builtin_offsetof(BattleActorDeparturePhasesState, field_298) == 0x298, "the state's match list is retail +0x298");
_Static_assert(__builtin_offsetof(BattleActorDeparturePhasesInner, state_4c) == 0x50, "the battle state is host +0x50");
_Static_assert(__builtin_offsetof(BattlePartyCharacterWaitingTaskState, flags_EC) == 0xEC, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattlePartyCharacterWaitingTaskState, field_15C) == 0x15C, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleActorArrivalDeparturePhasesModel, field_0C) == __builtin_offsetof(BattleResourceNode, name_10), "BattleResourceNode");
_Static_assert(__builtin_offsetof(BattleActorArrivalDeparturePhasesModel, field_30) == __builtin_offsetof(BattleResourceNode, table_38), "BattleResourceNode");
_Static_assert(__builtin_offsetof(BattleActorArrivalDeparturePhasesState, field_298) == 0x298, "the state's match list is retail +0x298");
_Static_assert(__builtin_offsetof(BattleActorArrivalDeparturePhasesInner, state_4C) == 0x50, "the battle state is host +0x50");
_Static_assert(sizeof(BattlePartyCharacterTaskState) == 0x29C, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(BattlePartyCharacterTaskInner, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleEnemyCharacterTaskState) == 0x29C, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(BattleEnemyCharacterTaskInner, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattlePartyCharacterActingTaskInner, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCharacterStartQueuedActionState, field_134) == 0x134 && __builtin_offsetof(BattleCharacterStartQueuedActionState, handle_1DC) == 0x1DC, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCharacterStartQueuedActionInner, state) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleObjectSetModeFromRecordEntry) == 0x18, "the .std records are 0x18 bytes");
_Static_assert(__builtin_offsetof(BattleObjectSetModeFromRecordLevel1, state44) == 0x44, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleActorReactToHitPath, path) == __builtin_offsetof(BattleResourceNode, table_38), "BattleResourceNode");
_Static_assert(__builtin_offsetof(BattleCharacterActionArchiveNameHeader, record_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCharacterActionArchiveNameObject, header_24) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(__builtin_offsetof(BattleActorRouteDispatchState, field_298) == 0x298, "the state's match list is retail +0x298");
_Static_assert(__builtin_offsetof(BattleActorRouteDispatchInner, state_4C) == 0x50, "the battle state is host +0x50");
_Static_assert(__builtin_offsetof(struct BattleActorStartFollowUpRouteInner, state_4C) == 0x50, "the battle state is host +0x50");
_Static_assert(__builtin_offsetof(BattleCharacterFinishHistoryEntryEntry, handle) == 0x1DC, "the battle state keeps retail offsets");
_Static_assert(sizeof(PositionRecord) == 0x34, "the model nodes are 0x34 bytes");
_Static_assert(__builtin_offsetof(PositionState, table) == 0x50, "the state is the battle object's host pointer at +0x50");

extern BattleSlotMotion battle_slots[];
extern BattleSetup battle_setup;
extern SkiesTask *battle_character_tasks[];
extern BattleGlobals battle_state;
extern int battle_character_saved_mode;
extern u8 character_pass_blend_low;
extern u8 character_pass_blend_high;
extern s32 current_battle_phase;
extern s32 battle_win_music;
extern s16 battle_slot_wait_bits;
extern void *battle_debug_root;
extern void *task_layer4;
extern unsigned char battle_action_archive_directory;

extern s16 battle_action_id_range_group(s16 animation);
extern s16 battle_match_dispatch_resource_tables(BattleActorReactToHitObj *obj, s32 first, s32 second, void *path, void *node);
extern s16 battle_match_dispatch_list_nodes(void *, int, int, void *, void *);
extern s32 battle_match_dispatch_with_selectors(BattleActorReactToHitObj *obj, s32 a_wide, s32 b_wide, void *path, void *node, s32 build_node);
extern void *battle_match_build_tree(void *resource);
extern s32 battle_match_list_predicate(void *path, s32 first, s32 second, s32 third_wide, s32 fourth_wide, s32 kind_wide, void *list);
extern s32 battle_match_table_count(void *path, s32 first, s32 second, s16 filterFirst_wide, s16 filterSecond_wide);
extern s8 battle_active_status_value(u8 id);
extern s8 battle_active_byte_value_normalised(u8 id);
extern s8 battle_mode_result_code(void);
extern s32 battle_slot_status_bits(u8 id, s32 mask);
extern s32 battle_test_action_modes_in_mode7(BattlePartyCharacterActingTaskObject *object);
extern void battle_character_swap_texture(BattlePartyCharacterActingTaskObject *object, s32 value);
extern s32 battle_input_selected_object_ready(BattlePartyCharacterTaskState *state);
extern int battle_object_slot_active(SkiesTask *);
extern s32 record_present_and_above_one(void *value);
extern u32 battle_route_key_classify(s16 selector, s16 value);
extern s32 battle_character_set_scale_from_record(u8 value);
extern s32 battle_character_record_size(u8 value, f32 *destination);
extern void battle_selection_pair_resolved(s16 *out0, s16 *out1);
extern void battle_character_record_history_value(BattleActorDeparturePhasesState *);
extern void battle_character_history_push(BattleCharacterStartQueuedActionState *state, s8 value);
extern s16 battle_record_find_entry_30032(BattlePartyCharacterActingTaskObject *object, void *resource);
extern void battle_record_apply_entry_30007(BattleActorArrivalDeparturePhasesObject *object, s32 mode, void *value);
extern s8 battle_actor_move_finished(SkiesTask *object);
extern s32 battle_object_state_in_set_4_5_8_15_24(BattlePartyCharacterTaskState *state);
extern void battle_actor_start_motion(SkiesTask *object, s16 value);
extern s8 battle_actor_choose_record_for_motion(BattlePartyCharacterTaskObject *object, s32 action, s16 *output, s32 slot);
extern s32 battle_actor_turn_toward_target(SkiesTask *object);
extern void battle_actor_face_origin(BattleEnemyCharacterTaskObject *object);
extern s16 battle_record_table_first_type0(TableEntry *table);
extern s16 battle_actor_find_record_with_callback(BattlePartyCharacterTaskInner *inner, s32, s32, s32, BattlePartyCharacterTaskRecord *record, f32 scale);
extern s8 battle_name_classify_six_pairs(u8 *record);
extern SkiesTask *battle_character_find_by_id(int index);
extern void battle_actor_restore_pending_and_advance(BattlePartyCharacterActingTaskObject *object);
extern s32 battle_status_window_test_mask(s16 index, u16 mask);
extern s16 battle_slot_activity_mode(s16 index);
extern void battle_status_window_clear_activity(s32 id);
extern s32 battle_status_window_exists(s32 id);
extern void battle_status_window_create_or_reset(s32 id);
extern void battle_actor_resolve_queued_actions_second(BattlePartyCharacterTaskObject *object);
extern s8 battle_object_collect_responders(SkiesTask* owner, u32* result);
extern void battle_object_response_flags(SkiesTask* owner, u32* result);
extern s32 battle_mode_is_not_7(void);
extern s8 battle_slot_status_code(u32 flags, BattleActorRouteDispatchState *state);
extern void battle_work_task_create_derived(BattleActorRouteDispatchOwner *owner);
extern void battle_work_task_create(SkiesTask *, s32, s32, s8);
extern s32 battle_command_source_classify(BattleActorRouteDispatchOwner *owner);
extern void battle_slot_set_activity_mode_guarded(int, s8, int, int);
extern void battle_availability_bit_clear_if_inactive(s32 index);
extern void battle_status_window_dispatch_gated(u8, s16);
extern void battle_status_window_set_mask_gated(u8 index, s32 state);
extern void battle_status_window_show_or_hide_gated(u8 index, int state);
extern void battle_model_dispatch_op1(void *object_tree, int mode);
extern void battle_model_dispatch_op2_scalar(void *owner, void *motion, f32 value, int mode);
extern void battle_model_dispatch_animation(void *object_tree, void *motion, f32 value, int mode);
extern void battle_model_dispatch_op2_scalar_alt(void *object_tree, void *motion_link, f32 value, int mode);
extern void battle_model_dispatch_op3_scalar(void *owner, void *motion, void *shape_motion, f32 value, int mode);
extern void battle_model_dispatch_op3_scalar_alt(void *owner, void *motion_link, void *link_shape_motion, f32 value, int mode);
extern int battle_render_get_secondary_mode(void);
extern void battle_render_set_secondary_mode(int value);
extern void battle_actor_apply_record_selection(void *owner, int selection);
extern void battle_field_transition_start(BattleActorRouteDispatchOwner *owner);
extern void battle_stream_stop_actor(BattlePartyCharacterActingTaskObject *object);
extern s8 battle_actor_request_voice_for_mode(SkiesTask *, s16, s16, s16, s16);
extern int battle_voice_is_ready(SkiesTask *);
extern void battle_active_state_event_publish(BattlePartyCharacterTaskObject *object);
extern s32 battle_character_start_read_ahead(BattlePartyCharacterActingTaskObject *object);
extern void battle_object_submit_glow(BattleCharacterPushDrawContextArg *state);
extern s32 point_in_triangle_xz(void *a, void *b, void *c, Vec3f *point);
extern s32 float_step_toward_limit(f32 *current, f32 limit, f32 delta);
extern void battle_vector_copy_words(u32 *source, u32 *destination);
extern void battle_point_rotate_degrees(Vec3f *input, Vec3f *output, u32 *rotation);
extern int arena_allocate_filled(void **out, int size, unsigned char value);
extern int battle_path_join_and_validate(void* state, void* value);
extern s32 battle_resources_ready(void);
extern s16 battle_resources_pending_total(int);
extern s32 battle_registry_resources_loaded(void);
extern void battle_vector_copy(f32 *source, f32 *destination);
extern void battle_state_free_rotation_track(BattleActorArrivalDeparturePhasesObject *object);
extern void battle_actor_mirror_zero_value_flag(SkiesTask *object);
extern s32 battle_actor_pending_bit31_done(SkiesTask *object);
extern s32 battle_character_restart_looping_motion(SkiesTask *object);
extern void battle_character_start_action_motion(BattlePartyCharacterTaskObject *object, s32 action, s32 slot);
extern s32 battle_character_action_motion_id(BattleActorRouteDispatchOwner *owner, s16 mode, s16 value);
extern unsigned char battle_move_targeting_code(s32 value);
extern int float_store_zero_return_one(f32 *value_out, f32 arg1, f32 arg2);
extern void battle_state_set_bit_800(void *unused, u32 *state);
extern void fog_turn_off(void);
extern void draw_context_copy_current(BattleCharacterPushDrawContextContext *context);
extern s32 draw_context_pop(void *record);
extern int draw_context_push(BattleCharacterDrawForRecordContext *context);
extern void draw_context_init_default(BattleCharacterDrawForRecordContext *context);
extern void deferred_reset_alpha_threshold(void);
extern void deferred_set_alpha_threshold(u8 value);
extern void sound_request_stop_by_id(s32 value);
extern s32 music_queue_request(s32, s32, s32);
extern BattleCharacterHandlerStartMotionTaskTask *task_set_task(void *owner, void (*callback)(void));
extern void fn_8025CB24(char *buffer, char *format, ...);
extern s32 game_rand(void);
extern void fn_8025F120(char *destination, char *source);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern void render_matrix_multiply(void *destination, void *source);
extern void render_matrix_rotate_x(int matrix, int angle);
extern void render_matrix_rotate_zyx(int matrix, u32 x, u32 y, u32 z);
extern void render_matrix_rotate_y(int matrix, int angle);
extern void render_matrix_rotate_z(int matrix, int angle);
extern void render_matrix_scale(int matrix, f32 x, f32 y, f32 z);
extern void render_matrix_translate(int matrix, f32 x, f32 y, f32 z);
extern s32 render_matrix_pop(void);
extern s32 render_matrix_push(void);
extern s32 render_texture_select_list(void *resource);
extern void material_set_blend_override(int value);

void battle_character_draw_for_record(BattleCharacterDrawForRecordObj *obj, int index_wide);
void battle_character_handler_start_motion_task(SkiesTask *object);
s32 battle_grid_collect_triangle(void *a, void *b, void *c, s8 *output);
int battle_grid_character_at(Vec3f *vector, int mode_wide);
int battle_point_xz_within_67_5(Vec3f *vector);
void battle_character_mark_grid_cells(SkiesTask *task);
void battle_grid9_clear_value(int value_wide);
void battle_object_table_float_pair(SkiesTask *object, f32 *first, f32 *second);
void battle_character_seed_motion_scalars(BattleCharacterSeedMotionScalarsObj *obj);
void battle_character_draw_second_pass(BattleCharacterDrawSecondPassObj *obj, f32 frame, int subtype_wide);
void battle_character_draw_shadow_pass(void *owner, BattleCharacterDrawShadowPassState *state, BattleCharacterDrawShadowPassActor *actor);
int battle_character_push_draw_context(BattleCharacterPushDrawContextArg *state);
void battle_character_pop_draw_context(void);
void battle_character_draw_and_advance(SkiesTask *object, int index_wide, int mode_wide, BattleCharacterDrawAndAdvanceAux *aux, int kind_wide);
void battle_actor_departure_phases(SkiesTask *object);
void battle_party_character_waiting_task(SkiesTask *object);
void battle_character_motion_sequence_task(BattleCharacterMotionSequenceTaskTask *task);
void battle_character_handler_bootstrap_draw_a(SkiesTask *object);
void battle_character_handler_bootstrap_draw_b(SkiesTask *object);
void battle_actor_arrival_departure_phases(BattleActorArrivalDeparturePhasesObject *object);
void battle_party_character_task(BattlePartyCharacterTaskObject *object);
void battle_enemy_character_task(BattleEnemyCharacterTaskObject *object);
void battle_party_character_acting_task(BattlePartyCharacterActingTaskObject *object);
int battle_character_must_change_motion(BattleState *state, int entry_index_wide, int expected_state_06_wide, int expected_state_08_wide);
int battle_actor_state_not_10_17_1d(Outer *obj);
int battle_actor_animation_in_six_groups(SkiesTask *obj);
int battle_character_is_acting(int value_wide);
void battle_character_start_queued_action(SkiesTask *root);
int battle_side_with_characters_left(void);
int battle_actor_state_allows_mode(SkiesTask *obj);
void battle_actor_clear_pending_action_bits(SkiesTask *obj);
void battle_actor_derive_request_bits(SkiesTask *obj);
void battle_object_set_mode_from_record(SkiesTask *obj);
void battle_actor_react_to_hit(BattleActorReactToHitObj *obj);
void battle_character_action_archive_name(BattleCharacterActionArchiveNameObject *object, int kind_wide, int variant_wide, char *name);
int battle_character_action_archive_exists(void* first, void* second, void* third);
int battle_actor_route_result_flags(SkiesTask* owner);
void battle_actor_route_dispatch(BattleActorRouteDispatchOwner *owner);
void battle_actor_start_follow_up_route(SkiesTask *owner);
void battle_character_finish_history_entry(BattleCharacterFinishHistoryEntryEntry *entry);
void battle_object_copy_position_1c(SkiesTask* object, float *output);
void battle_character_last_node_position(SkiesTask *object, Vec3f *position);

/* --- 0x80017CB8: draw a battle character for a record and advance its motion --- */

#define ENTRIES(state) ((BattleCharacterDrawForRecordEntry *)HOST((state)->entries_dc))

/*
 * Departure from the decomp: the battle object is the host battle object
 * (battle_object.h): its resource word (+0x08) is a guest address in the retail
 * model reference and its rotation words (+0x28..+0x30) are 32-bit angles (the
 * decomp declares them pointers, which would move the scale and mode), passed to
 * render_matrix_rotate_zyx as such; the state is the host pointer at +0x50. The 0x29C battle
 * state keeps retail layout, so its clip and blend records (+0x5C, +0x60), records
 * (+0xDC) and node table (+0x154) are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Loads the textures, records the record index and, when the fade (+0x164) admits a
 * draw (battle_character_push_draw_context), places the model and draws it with its clip and blend
 * (battle_model_dispatch_op3_scalar), its clip alone (battle_model_dispatch_animation for record flag 0x200000 on this or
 * the previous record, else battle_model_dispatch_op2_scalar_alt, plus a shadow pass for state flag
 * 0x02000000), or without a clip (battle_model_dispatch_op1), with type-specific render modes. It
 * advances the frame by the record's step, wraps or clamps it at the clip's frame
 * count (setting the done flag +0x70, as record flag 0x800000 also does), snaps the
 * height to the ground (float_store_zero_return_one), and when done with state flag 1 clears it and
 * runs battle_character_restart_looping_motion.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Draws an actor for action record `index` and advances its animation
   frame (a reduced form of battle_character_draw_and_advance): pushes the draw context, applies
   translate/rotate/scale, draws through the clip/blend helpers plus an
   optional shadow pass, snaps the height and sets flag_70 when done. */

void battle_character_draw_for_record(BattleCharacterDrawForRecordObj *obj, int index_wide) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleCharacterDrawForRecordContext context;
    BattleCharacterDrawForRecordInner *inner = ((BattleCharacterDrawForRecordInner *)TASK_SLOT0(obj));
    BattleCharacterDrawForRecordState *state = inner->state;
    f32 saved;
    u32 flags;

    render_texture_select_list(HOST(inner->field_08));
    state->current_ea = index;
    /* +0x164: display scalar; at or below -1.0f suppresses the clip draws */
    saved = state->field_164;
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();

    /* pushes the draw context; popped by draw_context_pop(0) below */
    if (battle_character_push_draw_context(&state->field_164) != 0) {
        render_matrix_translate(0, inner->vec_1c[0], inner->vec_1c[1], inner->vec_1c[2]);
        render_matrix_rotate_zyx(0, inner->field_28, inner->field_2c, inner->field_30);
        render_matrix_scale(0, inner->vec_34[0], inner->vec_34[1], inner->vec_34[2]);
        /* save the render flags; restored for the same types below */
        battle_character_saved_mode = battle_render_get_secondary_mode();

        switch (inner->type_14) {
        case 0x4D:
            battle_render_set_secondary_mode(0x8000);
            break;
        case 0x2F:
        case 0x76:
            battle_render_set_secondary_mode(0x20000000);
            break;
        }

        /* +0x5C: animation clip (count at +4), +0x60: blend clip */
        if (state->field_5c != 0) {
            if (state->field_60 != 0) {
                if (saved > -1.0f) {
                    battle_model_dispatch_op3_scalar(HOST(state->field_154), HOST(state->field_5c), HOST(state->field_60), state->field_68, inner->field_44);
                }
            } else {
                if ((ENTRIES(state)[index].flags_08 & 0x200000) ||
                    (ENTRIES(state)[state->previous_e8].flags_08 & 0x200000)) {
                    if (saved > -1.0f) {
                        battle_model_dispatch_animation(HOST(state->field_154), HOST(state->field_5c), state->field_68, inner->field_44);
                    }
                } else if (saved > -1.0f) {
                    battle_model_dispatch_op2_scalar_alt(HOST(state->field_154), HOST(state->field_5c), state->field_68, inner->field_44);
                }

                /* shadow pass: battle_actor_apply_record_selection(obj, -1) also clears this flag */
                if (state->flags_ec & 0x02000000) {
                    battle_actor_apply_record_selection(obj, -1);
                    draw_context_init_default(&context);
                    battle_state_set_bit_800(HOST(state->field_154), (u32 *)&context);
                    context.field_0c = -0.8f;
                    if (draw_context_push(&context) != 0) {
                        battle_model_dispatch_op2_scalar_alt(HOST(state->field_154), HOST(state->field_5c), state->field_68, inner->field_44);
                        draw_context_pop(&context);
                    }
                }
            }

            flags = state->flags_ec;
            /* advance frame +0x68 by the record step +0x14 */
            if (!(flags & 0x20000000) || (flags & 0x10000000)) {
                state->field_68 += ENTRIES(state)[index].field_14;
            }
            if ((state->flags_ec & 0x20000000) && (state->flags_ec & 0x8000000) &&
                state->field_68 >= ENTRIES(state)[index].field_14) {
                state->field_68 -= ENTRIES(state)[index].field_14;
            }

            /* past the last frame: clamp (record flag 0x8000000) or restart */
            if (state->field_68 > (f32)*(u32 *)((char *)HOST(state->field_5c) + 4) - 1.0f) {
                if (ENTRIES(state)[index].flags_08 & 0x8000000) {
                    state->field_68 = (f32)*(u32 *)((char *)HOST(state->field_5c) + 4) - 1.0f;
                } else {
                    state->field_68 = 0.0f;
                }
                state->flag_70 = 1;
            }
            if (ENTRIES(state)[index].flags_08 & 0x800000) {
                state->flag_70 = 1;
            }
        } else {
            battle_model_dispatch_op1(HOST(state->field_154), inner->field_44);
            state->flag_70 = 1;
        }

        {
        f32 value;

        /* retail float_store_zero_return_one takes one argument and always yields 0.0f */
        float_store_zero_return_one(&value, inner->vec_1c[0], inner->vec_1c[2]);
        if (state->flags_ec & 0x200) {
            if (value > inner->vec_1c[1]) {
                inner->vec_1c[1] = value;
            }
        } else {
            inner->vec_1c[1] = value;
        }

        switch (inner->type_14) {
        case 0x2F:
        case 0x4D:
        case 0x76:
            battle_render_set_secondary_mode(battle_character_saved_mode);
            break;
        }
        draw_context_pop(0);
        fog_turn_off();
        }
    }

    render_matrix_pop();
    if (state->flag_70 != 0 && (state->flags_ec & 1)) {
        state->flags_ec &= 0xFFFFFFFE;
        battle_character_restart_looping_motion(obj);
    }
}

/* --- 0x80018084: character handler: start a motion task, then draw --- */

#define BATTLE_CHARACTER_MOTION_SEQUENCE_TASK_PAYLOAD_SIZE 0x28

/*
 * Departure from the decomp: the motion task's payload is the private host record
 * its callback battle_character_motion_sequence_task declares (an index, two host task pointers, six
 * halfwords: 0x28 host bytes), which retail allocates at 0x18; the two pointers
 * would overrun that allocation on the host, so it is allocated at the host size.
 * The battle object's state is the host pointer at +0x50 the decomp's view already
 * compiles to.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header); Decision 0010.
 *
 * In state 0 runs battle_actor_turn_toward_target, then creates a battle_character_motion_sequence_task task whose payload names
 * this character twice with three 0x1E motions, then moves to state 1; every frame
 * draws the character (battle_character_draw_and_advance) with its current motion.
 */

/* battle_character_motion_sequence_task's payload on the host: s8, pad, two task pointers, s16[6]. */

/*
 * battle_character_handler_start_motion_task: character handler: start a motion task, then draw.
 *
 * Game: state 0 turns the character toward its target and creates a battle_character_motion_sequence_task task naming it
 *   with three 0x1E motions; every frame draws it with its current motion.
 * In: the object.
 * Out: none.
 * Side effects: creates a task; draws.
 * Confirmed: read from the code and its existing comment; not traced in a run
 */
void battle_character_handler_start_motion_task(SkiesTask *object) {
    BattleCharacterHandlerStartMotionTaskState *state = ((BattleCharacterHandlerStartMotionTaskInner *)TASK_SLOT0(object))->state;

    switch (state->state_12) {
    case 0: {
        BattleCharacterHandlerStartMotionTaskTask *task;

        battle_actor_turn_toward_target(object);
        task = task_set_task(task_layer4, battle_character_motion_sequence_task);
        arena_allocate_filled((void **)&task->payload, BATTLE_CHARACTER_MOTION_SEQUENCE_TASK_PAYLOAD_SIZE, 0);
        task->payload->object_04 = object;
        task->payload->object_08 = object;
        task->payload->field_0c = 0x1e;
        task->payload->field_12 = 2;
        task->payload->field_0e = 0x1e;
        task->payload->field_14 = 3;
        task->payload->field_10 = 0x1e;
        task->payload->field_16 = 4;
        state->state_12 = 1;
    }
    case 1:
        break;
    }

    ((void (*)(SkiesTask *, s16, int, int, s16))battle_character_draw_and_advance)(object, state->field_e8, 0, 0, state->field_02);
}

/* --- 0x80018178: collect the characters whose cell centre is inside a triangle --- */

/*
 * battle_grid_collect_triangle: who stands inside a triangle on the battle grid.
 *
 * Game: the test behind a sweeping cone ("CONE COLISION", battle_command_sweeping_hit_area_task)
 *   and one of the area questions of battle_area_query_dispatch. Every occupied cell of the 9 by 9
 *   grid is tested by its centre (15 * cell + 7.5 - 67.5 on x and z): a character is
 *   inside when the centre of a cell it occupies is inside the triangle a, b, c.
 * In: three points (x, y, z floats); reads the grid at battle_state +0x14.
 * Out: the count; `output` (14 bytes) holds the ids found, the rest -1.
 * Side effects: none (with --trace-area, the trace lines).
 * Confirmed: read from code (2026-11-16). No move of the party's in two traced
 *   battles reached it (docs/game/battles.md).
 */

/* skies: --trace-area (src/devtools/trace.c). */
extern void skies_trace_area_triangle(const void *a, const void *b, const void *c, const signed char *ids, int count);

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

s32 battle_grid_collect_triangle(void *a, void *b, void *c, s8 *output) {
    s8 row;
    s32 count = 0;
    s8 id;
    s8 column;
    s8 i;
    Vec3f point;

    for (i = 0; i < 14; i++) {
        output[i] = -1;
    }

    for (row = 0; row < 9; row++) {
        f32 z = 15.0f * row + 7.5f - 67.5f;

        for (column = 0; column < 9; column++) {
            id = battle_state.grid[column][row];
            if (id >= 0) {
                point.z = z;
                point.x = 15.0f * column + 7.5f - 67.5f;
                point.y = 0.0f;
                if (point_in_triangle_xz(a, b, c, &point)) {
                    for (i = 0; i < 14; i++) {
                        if (output[i] < 0) {
                            output[i] = id;
                            count++;
                            break;
                        }
                        if (id == output[i]) {
                            break;
                        }
                    }
                }
            }
        }
    }
    skies_trace_area_triangle(a, b, c, output, count); /* skies: --trace-area (src/devtools/trace.c) */
    return count;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80018398: the character in the grid cell under a point --- */

/*
 * battle_grid_character_at: who stands in the battle grid's cell under a world position.
 *
 * Game: the battlefield is 135 units square, centred on the origin, in 9 by 9 cells of
 *   15 units. Every character writes its id into the cell under its feet each frame
 *   (battle_character_mark_grid_cells, a large one into the eight around it as well), and the moves with an
 *   area ask this for the cells they cover.
 * In: a position (x and z are used); mode 0 hides a character with state flag
 *   0x400000, any other mode returns it.
 * Out: the character id in cell ((67.5 + x) / 15, (67.5 + z) / 15), or -1 for an empty
 *   cell or a point off the grid.
 * Side effects: none.
 * Confirmed: a port run on the Mac with --trace-area (2026-11-16): the grid's ids were
 *   at the cells of the characters' positions at every snapshot.
 */

int battle_grid_character_at(Vec3f *vector, int mode_wide) { s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    f32 offset = 67.5f;
    f32 scale = 15.0f;
    s16 x = (s16)((offset + vector->x) / scale);
    s16 z = (s16)((offset + vector->z) / scale);
    s8 index;
    SkiesTask *object;
    BattleState *state;

    if (x < 0 || z < 0 || x >= 9 || z >= 9) {
        return -1;
    }

    index = battle_state.grid[x][z];
    if (index < 0) {
        return (u8)index;
    }

    object = battle_character_find_by_id(index);
    if (object == 0) {
        return (u8)battle_state.grid[x][z];
    }

    state = ((BattleObject *)TASK_SLOT0(object))->state;
    if (mode == 0) {
        if ((state->flags_EC & 0x00400000) != 0) {
            return -1;
        }
        return (u8)battle_state.grid[x][z];
    }

    return (u8)battle_state.grid[x][z];
}

/* --- 0x80018498: test a point's X and Z against the ±67.5 range --- */

/*
 * battle_point_xz_within_67_5: test a point's X and Z against the ±67.5 range.
 *
 * Game: false when x or z is beyond ±67.5.
 * In: the vector.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_point_xz_within_67_5(Vec3f *vector) {
    f32 value = vector->x;
    f32 upper = 67.5f;

    if (value > upper) {
        return 0;
    }
    if (value < -67.5f) {
        return 0;
    }

    value = vector->z;
    if (value > upper) {
        return 0;
    }
    return !(value < -67.5f);
}

/* --- 0x800184F0: mark a battle character's cells in the battle grid --- */

/*
 * Departure from the decomp: the battle object is the host battle object (battle_object.h): its
 * handle word (+0x10) is a guest address in the retail model reference (a host
 * pointer there would move the position at +0x1C), a host registry node
 * (BattleResourceNode, battle_resource.h) whose name (retail +0x0C) is at host
 * +0x10; the state is the host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Unless the character has state flag 0x100 and its model name has no class
 * (battle_name_classify_six_pairs), clears its id from the 9x9 grid (battle_state +0x14) and writes it
 * at the cell under its position ((67.5 + coordinate) / 15), and for a large
 * character (flag 0x200000) into the eight neighbouring cells inside the grid.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline void clear_cells(int id_wide) {
    s8 id = (s8)id_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 i;
    s16 j;

    for (i = 0; i < 9; i++) {
        for (j = 0; j < 9; j++) {
            if (battle_state.grid[i][j] == id) {
                battle_state.grid[i][j] = -1;
            }
        }
    }
}

void battle_character_mark_grid_cells(SkiesTask *task) {
    BattleCharacterMarkGridCellsActor *actor;
    BattleCharacterMarkGridCellsOwner *owner;
    s16 row;
    s16 col;

    owner = ((BattleCharacterMarkGridCellsOwner *)TASK_SLOT0(task));
    actor = owner->actor_4C;

    if ((actor->flags_EC & 0x100) != 0 && battle_name_classify_six_pairs((u8 *)((BattleResourceNode *)HOST(owner->record_10))->name_10) < 0) {
        return;
    }

    row = (67.5f + owner->y_1C) / 15.0f;
    col = (67.5f + owner->x_24) / 15.0f;
    clear_cells(actor->id_00);

    battle_state.grid[row][col] = actor->id_00;
    if ((actor->flags_EC & 0x200000) != 0) {
        if (row >= 1) {
            battle_state.grid[row - 1][col] = actor->id_00;
            if (col >= 1) {
                battle_state.grid[row - 1][col - 1] = actor->id_00;
            }
            if (col < 8) {
                battle_state.grid[row - 1][col + 1] = actor->id_00;
            }
        }
        if (col >= 1) {
            battle_state.grid[row][col - 1] = actor->id_00;
        }
        if (col < 8) {
            battle_state.grid[row][col + 1] = actor->id_00;
        }
        if (row < 8) {
            battle_state.grid[row + 1][col] = actor->id_00;
            if (col >= 1) {
                battle_state.grid[row + 1][col - 1] = actor->id_00;
            }
            if (col < 8) {
                battle_state.grid[row + 1][col + 1] = actor->id_00;
            }
        }
    }
}

/* --- 0x80018700: clear a value from the 9 by 9 slot grid --- */

/*
 * battle_grid9_clear_value: clear a value from the 9 by 9 slot grid.
 *
 * Game: replaces every cell equal to the value (shared state +0x14) with -1.
 * In: the value (8-bit).
 * Out: none.
 * Side effects: writes the grid.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_grid9_clear_value(int value_wide) { s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 row;
    s16 column;

    for (row = 0; row < 9; row++) {
        for (column = 0; column < 9; column++) {
            if (battle_state.grid[row][column] == value) {
                battle_state.grid[row][column] = -1;
            }
        }
    }
}

/* --- 0x80018764: read an object's two floats from the shared table --- */

/*
 * battle_object_table_float_pair: read an object's two floats from the shared table.
 *
 * Game: indexes the shared float table by the object's signed index.
 * In: object, two outputs.
 * Out: none.
 * Side effects: writes the outputs.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_object_table_float_pair(SkiesTask *object, f32 *first, f32 *second) {
    s16 index;

    if (object == 0) {
        return;
    }
    index = ((BattleObjectTableFloatPairData *)TASK_SLOT0(object))->index_00;
    *first = battle_setup.slots[index].x;
    *second = battle_setup.slots[index].z;
}

/* --- 0x80018798: seed a battle character's motion scalars --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout (battle_object.h), so its
 * records (+0xDC) are a guest address (a host pointer there would also move
 * +0x128..+0x15C); the state is the battle object's host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Sets +0x128 and +0x12C from the first type-0 record (battle_record_table_first_type0): its +0x14 and
 * its +0x10 times the battle scale (battle_state +0xEC); +0x130 from the mode-1
 * record (battle_actor_find_record_with_callback) the same way, or +0x12C when that record's +0x10 is
 * lbl_80348294; then refreshes +0x15C (battle_character_record_size) and the scales (battle_character_set_scale_from_record).
 */

/* Seeds actor timing scalars: +0x128/+0x12C from the first type-0 record,
   +0x130 from the kind-1 action record (scaled by battle_state + 0xEC),
   then refreshes +0x15C and the inner vector via battle_character_record_size/battle_character_set_scale_from_record. */
void battle_character_seed_motion_scalars(BattleCharacterSeedMotionScalarsObj *obj) {
    BattleCharacterSeedMotionScalarsInner *inner = ((BattleCharacterSeedMotionScalarsInner *)TASK_SLOT0(obj));
    BattleCharacterSeedMotionScalarsState *state = inner->state;
    TableEntry *table = HOST(state->table_dc);
    TableEntry *entry = table + battle_record_table_first_type0(table);

    state->field_128 = entry->value_14;
    /* battle_state + 0xEC: battle scale (1.5f after battle_field_state_reset) */
    state->field_12c = *(float *)(((u8 *)&battle_state) + 0xec) * entry->value_10;

    entry = table + ((s16 (*)(BattleCharacterSeedMotionScalarsInner *, int, int, int))battle_actor_find_record_with_callback)(inner, 1, -1, 1);
    if (entry->value_10 != 0.0f) {
        state->field_130 = *(float *)(((u8 *)&battle_state) + 0xec) * entry->value_10;
    } else {
        state->field_130 = state->field_12c;
    }

    battle_character_record_size(state->id, state->field_15c);
    battle_character_set_scale_from_record(state->id);
}

/* --- 0x80018868: second-pass draw of a battle character --- */

/*
 * Departure from the decomp: the battle object is the host battle object (battle_object.h): its model word
 * (+0x00) is a guest address in the retail model reference, passed on as a host
 * pointer; the state is the host pointer at +0x50. The 0x29C battle state keeps
 * retail layout, so its clip and blend records (+0x5C, +0x60) and node table
 * (+0x154) are guest addresses, and +0x280..+0x288 are the 32-bit rotation angles
 * render_matrix_rotate_x, render_matrix_rotate_y and render_matrix_rotate_z take (the decomp declares them
 * pointers).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * For a non-negative subtype: sets up a draw context from the node table
 * (battle_state_set_bit_800) with flag 0x8000 and the pass's fade (+0x264), selects the packed
 * blend mode from character_pass_blend_high and character_pass_blend_low (material_set_blend_override) and, when the context
 * accepts it, applies the pass's translation (+0x274), rotation (+0x284/+0x288 for
 * types 0 and 1, +0x280 for 3 and 4) and scale (+0x268), and draws the model with
 * the subtype's helper: the embedded clips at +0x74/+0x84 (0, 1) or the clip and
 * blend records (2, 3, 4).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Second-pass draw of an actor (from battle_character_draw_and_advance when state flag 0x4000000
   of +0x50 is set) with its own transform at +0x264..+0x28C; `subtype` picks
   the draw helper and a negative value skips the pass. */
void battle_character_draw_second_pass(BattleCharacterDrawSecondPassObj *obj, f32 frame, int subtype_wide) {
    s8 subtype = (s8)subtype_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleCharacterDrawSecondPassContext context;
    BattleCharacterDrawSecondPassInner *inner;
    BattleCharacterDrawSecondPassState *state;
    void *owner;
    int high;
    int low;
    u32 flags;
    u32 mask;

    if (subtype >= 0) {
        inner = ((BattleCharacterDrawSecondPassInner *)TASK_SLOT0(obj));
        state = inner->state;
        owner = HOST(inner->field_00);

        draw_context_init_default(&context);
        battle_state_set_bit_800(HOST(state->field_154), (u32 *)&context);
        flags = context.flags_00;
        mask = 0x8000;
        flags |= mask;
        context.field_0c = state->field_264;
        context.flags_00 = flags;

        /* packed selector for material_set_blend_override: bits 11..13 and 8..10 */
        switch (character_pass_blend_high) {
        default:
        case 0:
            high = 0;
            break;
        case 1:
            high = 0x800;
            break;
        case 2:
            high = 0x1000;
            break;
        case 3:
            high = 0x1800;
            break;
        case 4:
            high = 0x2000;
            break;
        case 5:
            high = 0x2800;
            break;
        case 6:
            high = 0x3000;
            break;
        case 7:
            high = 0x3800;
            break;
        }

        switch (character_pass_blend_low) {
        default:
        case 0:
            low = 0;
            break;
        case 1:
            low = 0x100;
            break;
        case 2:
            low = 0x200;
            break;
        case 3:
            low = 0x300;
            break;
        case 4:
            low = 0x400;
            break;
        case 5:
            low = 0x500;
            break;
        case 6:
            low = 0x600;
            break;
        case 7:
            low = 0x700;
            break;
        }

        material_set_blend_override((u16)low | (u16)high);

        if (draw_context_push(&context) != 0) {
            render_matrix_translate(0, state->field_274, state->field_278, state->field_27c);

            /* rotation type: 0/1 rotate Y then Z, 3/4 rotate X */
            switch (state->field_28c) {
            case 0:
            case 1:
                render_matrix_rotate_y(0, state->field_284);
                render_matrix_rotate_z(0, state->field_288);
                break;
            case 3:
            case 4:
                render_matrix_rotate_x(0, state->field_280);
                break;
            }

            render_matrix_scale(0, state->field_268, state->field_26c, state->field_270);

            switch (subtype) {
            case 0:
                battle_model_dispatch_op3_scalar_alt(owner, state->field_74, state->field_84, frame, 1);
                break;
            case 1:
                battle_model_dispatch_op2_scalar(owner, state->field_74, frame, 1);
                break;
            case 2:
                battle_model_dispatch_op3_scalar(owner, HOST(state->field_5c), HOST(state->field_60), frame, 1);
                break;
            case 4:
                battle_model_dispatch_animation(owner, HOST(state->field_5c), frame, 1);
                break;
            case 3:
                battle_model_dispatch_op2_scalar_alt(owner, HOST(state->field_5c), frame, 1);
                break;
            }

            draw_context_pop(&context);
        }
    }
}

/* --- 0x80018AFC: shadow pass of a battle character --- */

/*
 * Departure from the decomp: the
 * 0x29C battle state keeps retail layout (battle_object.h), so its clip (+0x5C) and
 * model (+0x154) are guest addresses, converted where they are passed on; the
 * decomp's host pointers moved the clip frame (+0x68).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Clears the character's record selection (battle_actor_apply_record_selection with -1), sets up the shadow
 * draw context from the model (battle_state_set_bit_800) with the value lbl_8034828C, and when
 * the context applies draws the model's clip frame (battle_model_dispatch_op2_scalar_alt) and restores the
 * context.
 */

/* Shadow pass of battle_character_draw_for_record as a standalone call: clears state flag
   0x02000000 (battle_actor_apply_record_selection) and draws the clip frame with context value -0.8f. */
void battle_character_draw_shadow_pass(void *owner, BattleCharacterDrawShadowPassState *state, BattleCharacterDrawShadowPassActor *actor) {
    BattleCharacterDrawSecondPassContext context;

    battle_actor_apply_record_selection(owner, -1);
    draw_context_init_default(&context);
    battle_state_set_bit_800(HOST(state->field_154), (u32 *)&context);
    context.field_0c = -0.8f;

    if (draw_context_push(&context) != 0) {
        battle_model_dispatch_op2_scalar_alt(HOST(state->field_154), HOST(state->field_5c), state->field_68, actor->field_44);
        draw_context_pop(&context);
    }
}

/* --- 0x80018B80: pushes the draw context for the display block at state (state + 0x164) --- */

/* Pushes the draw context for the display block at state (state + 0x164):
   copies its four floats and words into the current template record and
   applies the colour effect when +0x30 is set. Returns 0 when the stack is
   full; the caller pops with draw_context_pop. */
int battle_character_push_draw_context(BattleCharacterPushDrawContextArg *state) {
    BattleCharacterPushDrawContextContext context;

    draw_context_copy_current(&context);
    context.flags_00 |= 0x800;

    context.field_0C = state->field_00;
    context.field_10 = state->field_04;
    context.field_14 = state->field_08;
    context.field_18 = state->field_0C;

    /* both branches are identical in retail */
    if (battle_debug_root != 0) {
        context.mask_04 &= ~0x700;
    } else {
        context.mask_04 &= ~0x700;
    }

    if (state->field_00 < 0.0f) {
        context.flags_08 |= 0x800;
    } else {
        /* already clear after the ~0x700 above */
        context.mask_04 &= ~0x500;
    }

    if (state->flag_28 != 1) {
        context.flags_00 &= ~0x40;
    }

    context.word_1C = state->word_18;
    context.word_20 = state->word_1C;
    context.word_24 = state->word_2C;

    if (draw_context_push(&context) == 0) {
        return 0;
    }

    if (state->flag_30 != 0) {
        battle_object_submit_glow(state);
    }
    return 1;
}

/* --- 0x80018C94: pops the draw context pushed by battle_character_push_draw_context and resets the colour effect --- */

/* Pops the draw context pushed by battle_character_push_draw_context and resets the colour effect. */
void battle_character_pop_draw_context(void) {
    ((void (*)(int))draw_context_pop)(0);
    fog_turn_off();
}

/* --- 0x80018CBC: draw a battle character and advance its motion --- */

#define RECORDS(state) ((BattleCharacterDrawAndAdvanceRecord *)HOST((state)->records_DC))

/*
 * Departure from the decomp: the battle object is the host battle object (battle_object.h): its
 * resource word (+0x08) is a guest address in the retail model reference, and the
 * state is the host pointer at +0x50. The 0x29C battle state keeps retail layout,
 * so its clip and blend records (+0x5C, +0x60), records (+0xDC), node table
 * (+0x154), overlay resource (+0x1F4) and matrix (+0x1FC) are guest addresses read
 * through HOST(). The optional auxiliary model is a retail model reference too (its
 * model and resource words guest addresses).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Sets the kind's render modes, loads the textures (the overlay resource for flag
 * 0x400, else the object's; mode 1 uses the auxiliary model) and, when the fade
 * (+0x164) admits a draw (battle_character_push_draw_context), places the model (the state's matrix, or
 * position and rotation) and scales it. It draws the embedded poses (flag
 * 0x80000000, blending to frame 1), or the clip with its blend or alone
 * (battle_model_dispatch_op3_scalar, battle_model_dispatch_animation for record flag 0x200000 unless the kind is a selected
 * one, battle_model_dispatch_op2_scalar_alt), with the shadow and overlay passes, advancing, wrapping or
 * clamping the frame by the record's step; without a clip it draws the bare model.
 * It runs the second pass (battle_character_draw_second_pass) for flag 0x4000000, records the pass result
 * (+0x296), snaps the height to the ground, finishes a done motion (battle_character_restart_looping_motion),
 * and unless flag 0x40000000 marks the grid (battle_character_mark_grid_cells) and saves the position
 * and rotation into the state.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_character_draw_and_advance(SkiesTask *object, int index_wide, int mode_wide, BattleCharacterDrawAndAdvanceAux *aux, int kind_wide)
{
    /* skies: narrowed on entry, as on PowerPC */
    s16 index = (s16)index_wide;
    s16 mode = (s16)mode_wide;
    s16 kind = (s16)kind_wide;
    s32 k;
    BattleCharacterDrawAndAdvanceInner *inner;
    BattleCharacterDrawAndAdvanceState *state;
    void *model;
    s32 id;
    s8 result = -1;
    s32 saved;
    s32 selected;
    s32 flag;
    s32 matched;
    u32 *flags;
    BattleCharacterDrawAndAdvanceDraw shadow;
    BattleCharacterDrawAndAdvanceDraw overlay;
    f32 height;
    f32 value;

    saved = battle_render_get_secondary_mode();
    battle_render_set_secondary_mode(saved & ~0x4000);

    k = kind;
    flag = 0;
    switch (k) {
    case 0x23:
    case 0x26:
    case 0x51:
    case 0x89:
    case 0x8A:
    case 0x8B:
        flag = 1;
        deferred_set_alpha_threshold(0xD0);
        break;
    }
    if (flag) {
        battle_render_set_secondary_mode(0x10008000);
    }
    switch (k) {
    case 0x9D:
        battle_render_set_secondary_mode(0);
        break;
    case 0xA2:
    case 0xA7:
    case 0xAC:
    case 0xB1:
        battle_render_set_secondary_mode(0x8000);
        break;
    }

    inner = ((BattleCharacterDrawAndAdvanceInner *)TASK_SLOT0(object));
    state = inner->state_4C;
    switch (mode) {
    case 0:
        if (state->resource_1F4 != 0 && (state->flags_EC & 0x400)) {
            render_texture_select_list(HOST(state->resource_1F4));
        } else {
            render_texture_select_list(HOST(inner->resource_08));
        }
        model = HOST(state->model_154);
        id = inner->id_44;
        break;
    case 1:
        render_texture_select_list(HOST(aux->resource_08));
        model = HOST(aux->model_00);
        id = aux->id_44;
        break;
    }

    state->current_EA = index;
    value = state->value_164;
    if (current_battle_phase != 0 && value < -0.1f) {
        id = 4;
    }

    selected = 0;
    matched = 0;
    switch (k) {
    case 0x1D:
    case 0x1E:
    case 0x29:
    case 0x3A:
    case 0x59:
    case 0x6D:
    case 0x79:
    case 0xFF:
        matched = 1;
        break;
    }
    if (matched) {
        selected = 1;
    }

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    if (battle_character_push_draw_context(&state->value_164) != 0) {
        if (state->matrix_1FC != 0) {
            render_matrix_multiply(0, HOST(state->matrix_1FC));
        } else {
            ((void (*)(void *, f32, f32, f32))render_matrix_translate)(0, inner->position_1C[0], inner->position_1C[1], inner->position_1C[2]);
            ((void (*)(void *, s32, s32, s32))render_matrix_rotate_zyx)(0, inner->rotation_28[0], inner->rotation_28[1], inner->rotation_28[2]);
            if (skies_live_step) {
                skies_live_fighter_drawn(state->slot_00, inner->position_1C, inner->rotation_28); /* skies: live_step.c */
            }
        }
        ((void (*)(void *, f32, f32, f32))render_matrix_scale)(0, inner->scale_34[0], inner->scale_34[1], inner->scale_34[2]);

        if (state->flags_EC & 0x80000000) {
            if (state->blend_60 != 0) {
                if (value > -1.0f) {
                    if (!(state->flags_50 & 0x2000000)) {
                        battle_model_dispatch_op3_scalar_alt(model, state->pose_74, state->pose_84, state->frame_68, id);
                    }
                    result = 0;
                }
            } else {
                if (value > -1.0f) {
                    if (!(state->flags_50 & 0x2000000)) {
                        battle_model_dispatch_op2_scalar(model, state->pose_74, state->frame_68, id);
                    }
                    result = 1;
                }
            }
            state->frame_68 += state->rate_6C;
            if (state->frame_68 > 1.0f) {
                state->frame_68 = 1.0f;
            }
        } else if (state->clip_5C != 0) {
            battle_actor_mirror_zero_value_flag(object);
            if (state->blend_60 != 0) {
                if (value > -1.0f) {
                    if (!(state->flags_50 & 0x2000000)) {
                        battle_model_dispatch_op3_scalar(model, HOST(state->clip_5C), HOST(state->blend_60), state->frame_68, id);
                    }
                    result = 2;
                }
            } else {
                flags = &RECORDS(state)->flags_08;
                if (((flags[index * 6] & 0x200000) ||
                     (flags[state->next_E8 * 6] & 0x200000)) && !selected) {
                    if (value > -1.0f) {
                        if (!(state->flags_50 & 0x2000000)) {
                            battle_model_dispatch_animation(model, HOST(state->clip_5C), state->frame_68, id);
                        }
                        result = 4;
                    }
                } else {
                    if (value > -1.0f) {
                        if (!(state->flags_50 & 0x2000000)) {
                            battle_model_dispatch_op2_scalar_alt(model, HOST(state->clip_5C), state->frame_68, id);
                        }
                        result = 3;
                    }
                }
                if (state->flags_EC & 0x2000000) {
                    battle_actor_apply_record_selection(object, -1);
                    draw_context_init_default(&shadow);
                    battle_state_set_bit_800(HOST(state->model_154), &shadow);
                    shadow.value_0C = -0.8f;
                    if (draw_context_push(&shadow) != 0) {
                        battle_model_dispatch_op2_scalar_alt(HOST(state->model_154), HOST(state->clip_5C), state->frame_68, inner->id_44);
                        draw_context_pop(&shadow);
                    }
                }
            }
            if (state->flags_F0 & 0x1000) {
                draw_context_init_default(&overlay);
                battle_state_set_bit_800(HOST(state->model_154), &overlay);
                overlay.value_0C = state->alpha_160;
                render_texture_select_list(HOST(state->resource_1F4));
                if (draw_context_push(&overlay) != 0) {
                    ((void (*)(void *, f32, f32, f32))render_matrix_scale)(0, 1.0f, 1.0f, 1.0f);
                    if (state->blend_60 != 0) {
                        battle_model_dispatch_op3_scalar(HOST(state->model_154), HOST(state->clip_5C), HOST(state->blend_60), state->frame_68, inner->id_44);
                    } else {
                        battle_model_dispatch_op2_scalar_alt(HOST(state->model_154), HOST(state->clip_5C), state->frame_68, inner->id_44);
                    }
                    draw_context_pop(&overlay);
                }
            }
            if (((!(state->flags_EC & 0x20000000) && !(state->flags_F0 & 0x800)) ||
                 (state->flags_EC & 0x10000000)) && !(state->flags_F0 & 0x2000)) {
                state->frame_68 += RECORDS(state)[index].step_14;
            }
            if ((state->flags_EC & 0x20000000) && (state->flags_EC & 0x8000000)) {
                if (state->frame_68 >= RECORDS(state)[index].step_14) {
                    state->frame_68 -= RECORDS(state)[index].step_14;
                }
            }
            if (state->frame_68 > (f32)((BattleCharacterDrawAndAdvanceClip *)HOST(state->clip_5C))->count_04 - 1.0f) {
                if (RECORDS(state)[index].flags_08 & 0x8000000) {
                    state->frame_68 = (f32)((BattleCharacterDrawAndAdvanceClip *)HOST(state->clip_5C))->count_04 - 1.0f;
                } else {
                    state->frame_68 = 0.0f;
                }
                state->done_70 = 1;
            }
            if ((RECORDS(state)[index].flags_08 & 0x800000) || (state->flags_F0 & 0x800)) {
                state->done_70 = 1;
            }
        } else {
            battle_model_dispatch_op1(model, id);
            state->done_70 = 1;
        }

        if (state->flags_50 & 0x4000000) {
            ((void (*)(SkiesTask *, f32, s8))battle_character_draw_second_pass)(object, state->frame_68, result);
        }
        state->result_296 = result;
        float_store_zero_return_one(&height, inner->position_1C[0], inner->position_1C[2]);
        if (state->flags_EC & 0x200) {
            if (height > inner->position_1C[1]) {
                inner->position_1C[1] = height;
            }
        } else {
            inner->position_1C[1] = height;
        }
        draw_context_pop(0);
        fog_turn_off();
    }
    render_matrix_pop();

    if (state->done_70 != 0 && (state->flags_EC & 1)) {
        state->flags_EC &= 0xFFFFFFFE;
        battle_character_restart_looping_motion(object);
    }
    if (!(state->flags_F0 & 0x40000000)) {
        battle_character_mark_grid_cells(object);
        battle_vector_copy(inner->position_1C, state->position_13C);
        battle_vector_copy_words((u32 *)inner->rotation_28, state->rotation_148);
    }
    battle_render_set_secondary_mode(saved);
    deferred_reset_alpha_threshold();
}

/* --- 0x800193B8: actor departure phase machine --- */

#define PATH(inner) ((BattleActorDeparturePhasesPath *)HOST((inner)->path_10))

/*
 * Departure from the decomp: the battle
 * globals battle_state keep their retail layout (src/game/include/battle_globals.h), so the
 * damage.std entry table at +0x0C and its match tree at +0x180, which the decomp reads
 * as 8-byte pointers at raw offsets, are guest addresses (guest.h) converted with
 * HOST(). The battle object's first 0x4C bytes keep the retail model reference and the
 * battle state keeps retail layout (decision 0010): the model node at object +0x10 and
 * the state's +0x1DC and +0x298 are guest addresses too (as pointers they moved the
 * queued values at +0x20C and the match list on the host); the state pointer is at host
 * +0x50. The model node is the host BattleResourceNode (battle_resource.h): its name
 * (retail +0x0C) is at host +0x10 and its resource table (retail +0x30) at host +0x38.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Phase 0 raises battle flag 0x400 for a named model and starts the voice (phase 1) or
 * not (2); phase 3 places the actor on its route (match 20 on the model's table and the
 * state's list) or starts the exit; phase 4 places it at the global anchor (the
 * damage.std table and tree) when the model has no name, and clears its 9x9 grid cells;
 * phases 5/6 wait and release it; 9/0xB/0xC count down to the exit, clearing flag 0x400.
 * The tail steps field_138 and calls battle_character_draw_and_advance.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* The model node behind the battle object's guest address at +0x10. */

static inline void battle_actor_departure_phases_clear_cells(int member_wide)
{
    s8 member = (s8)member_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 i;
    s16 j;

    for (i = 0; i < 9; i++) {
        for (j = 0; j < 9; j++) {
            if (battle_state.grid[i][j] == member) {
                battle_state.grid[i][j] = -1;
            }
        }
    }
}

void battle_actor_departure_phases(SkiesTask *object) {
    BattleActorDeparturePhasesInner *inner = ((BattleActorDeparturePhasesInner *)TASK_SLOT0(object));
    BattleActorDeparturePhasesState *state = inner->state_4c;
    void *route_list = PATH(inner)->list_30;
    void *list;

    switch (state->state_12) {
    case 0:
        if ((s8)((int (*)(const char *))battle_name_classify_six_pairs)(PATH(inner)->pad_0c) >= 0) {
            *(u32 *)((u8 *)&battle_state + 0x6c) |= 0x400;
        }
        if ((s8)battle_actor_request_voice_for_mode(object, state->value_20c, state->value_20e,
                            state->value_210, state->value_212) != -1) {
            state->state_12 = 1;
        } else {
            state->state_12 = 2;
        }
        break;
    case 1:
        if ((s8)battle_voice_is_ready(object) == 0) {
            break;
        }
        state->state_12 = 2;
        /* fall through */
    case 2:
        state->state_12 = 3;
        break;
    case 3:
        if ((state->flags_f0 & 0x02000000) == 0) {
            if (battle_object_slot_active(object) != 0) {
                state->state_12 = 4;
            } else {
                battle_character_restart_looping_motion(object);
                state->field_1f8 = 0x3c;
                state->state_12 = 0x0c;
            }
            if ((s8)((int (*)(const char *))battle_name_classify_six_pairs)(PATH(inner)->pad_0c) >= 0) {
                battle_match_dispatch_list_nodes(object, 20, -1, route_list, HOST(state->field_298));
            }
        }
        break;
    case 4: {
        battle_slot_wait_bits |= 1 << state->id_00;
        state->flags_ec |= 0x100;
        battle_character_restart_looping_motion(object);
        if ((s8)((int (*)(const char *))battle_name_classify_six_pairs)(PATH(inner)->pad_0c) < 0) {
            list = HOST(*(GuestPtr *)((u8 *)&battle_state + 0x180));
            battle_match_dispatch_list_nodes(object, 20, -1, HOST(*(GuestPtr *)((u8 *)&battle_state + 0x0c)), list);
            battle_status_window_show_or_hide_gated(state->id_00, 1);
            battle_slot_set_activity_mode_guarded(state->id_00, 3, 30, 1);
        }
        battle_actor_departure_phases_clear_cells(state->id_00);
        state->state_12 = 5;
        break;
    }
    case 5:
        if ((state->flags_ec & 0x00040000) == 0 && battle_resources_pending_total(1) == 0) {
            state->state_12 = 6;
        }
        break;
    case 6:
        battle_status_window_show_or_hide_gated(state->id_00, 0);
        if (state->field_1dc != 0) {
            battle_slot_wait_bits &= ~(1 << state->id_00);
            battle_character_record_history_value(state);
        }
        state->field_134 = 1;
        state->state_12 = 9;
        break;
    case 9:
        if ((s8)((int (*)(const char *))battle_name_classify_six_pairs)(PATH(inner)->pad_0c) < 0 &&
            battle_debug_root == 0) {
            state->state_12 = 0x0b;
            state->field_1f8 = 3;
        } else {
            state->state_12 = 0x0c;
        }
        break;
    case 11:
        if (state->field_1f8 == 0) {
            state->flags_ec |= 0x00400000U;
        } else {
            state->field_1f8--;
        }
        return;
    case 12:
        if (state->field_1f8 == 30) {
            battle_status_window_dispatch_gated(state->id_00, 0);
        }
        if (state->field_1f8 == 0) {
            state->field_134 = 1;
            battle_character_record_history_value(state);
            if ((s8)((int (*)(const char *))battle_name_classify_six_pairs)(PATH(inner)->pad_0c) >= 0) {
                *(u32 *)((u8 *)&battle_state + 0x6c) &= 0xfffffbff;
            }
        } else {
            state->field_1f8--;
        }
        break;
    }

    if (state->field_138 != 0) {
        state->field_138--;
    }
    ((void (*)(SkiesTask *, s16, int, void *, s16))battle_character_draw_and_advance)(object, state->field_e4, 0, 0, state->type_02);
}

/* --- 0x8001977C: per-frame handler of a party character waiting in battle --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout (battle_object.h),
 * so its record table (+0xDC) is a guest address; the decomp's host pointer moved
 * every later field by 4. The state is the battle object's host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 sets the character's scales from its first usable record and the globals'
 * scale, loads its animation data and picks its opening: a formation partner's
 * action (battle_actor_choose_record_for_motion) or its own, or its idle motion. The later states wait for
 * the motion to end and pick the next one, then draw the character (battle_character_draw_and_advance),
 * as the decomp does.
 */

void battle_party_character_waiting_task(SkiesTask *object)
{
    BattlePartyCharacterWaitingTaskInner *inner = ((BattlePartyCharacterWaitingTaskInner *)TASK_SLOT0(object));
    BattlePartyCharacterWaitingTaskState *state = inner->state_4C;
    BattlePartyCharacterWaitingTaskRecord *records;
    s16 index;
    s16 result;
    s16 output;
    f32 value;

    switch (state->field_12) {
    case 0: {
        BattleGlobals *global;

        records = (BattlePartyCharacterWaitingTaskRecord *)HOST(state->records_DC);
        index = ((s32 (*)(BattlePartyCharacterWaitingTaskRecord *))battle_record_table_first_type0)(records);
        global = &battle_state;
        state->field_128 = records[index].value_14;
        state->field_12C = global->scale * records[index].value_10;
        index = ((s16 (*)(BattlePartyCharacterWaitingTaskInner *, s16, s16, s8))battle_actor_find_record_with_callback)(inner, 1, -1, 1);
        value = records[index].value_10;
        if (value != 0.0f) {
            state->field_130 = global->scale * records[index].value_10;
        } else {
            state->field_130 = state->field_12C;
        }
        battle_character_record_size(state->field_00, &state->field_15C);
        battle_character_set_scale_from_record(state->field_00);
        state->flags_F0 |= (u32)0x2000 << 16;
        if (battle_actor_turn_toward_target(object) != 0) {
            result = (s8)((s32 (*)(SkiesTask *, s16, s16 *, s16))battle_actor_choose_record_for_motion)(object, 3, &output, -1);
            switch (result) {
            case 2:
                battle_actor_start_motion(object, output);
                state->field_12 = 2;
                goto state_machine_common;
            case 1:
                ((s32 (*)(SkiesTask *, s16, s16))battle_character_start_action_motion)(object, 3, -1);
                break;
            }
            state->field_12 = 1;
            break;
        }
        result = (s8)((s32 (*)(SkiesTask *, s16, s16 *, s16))battle_actor_choose_record_for_motion)(object, state->field_06, &output, state->field_08);
        if (result == 2) {
            battle_actor_start_motion(object, output);
            state->field_12 = 3;
        } else {
            battle_character_restart_looping_motion(object);
            state->field_12 = 4;
        }
        break;
    }

    case 2:
        if (battle_actor_pending_bit31_done(object) == 0) {
            break;
        }
        ((s32 (*)(SkiesTask *, s16, s16))battle_character_start_action_motion)(object, 3, -1);
        state->field_12 = 1;
        break;

    case 1:
        if (float_step_toward_limit(&state->field_11C, state->field_120, state->field_124) != 0) {
            inner->field_2C = (s32)(182.04445f * state->field_120);
            result = (s8)((s32 (*)(SkiesTask *, s16, s16 *, s16))battle_actor_choose_record_for_motion)(object, state->field_06, &output, state->field_08);
            switch (result) {
            case 2:
                battle_actor_start_motion(object, output);
                state->field_12 = 3;
                goto state_machine_common;
            case 1:
                battle_character_restart_looping_motion(object);
                break;
            }
            state->field_12 = 4;
        } else {
            inner->field_2C = (s32)(182.04445f * state->field_11C);
        }
        break;

    case 3:
        if (battle_actor_pending_bit31_done(object) == 0) {
            break;
        }
        battle_character_restart_looping_motion(object);
        state->field_12 = 4;
        break;

    case 4:
        state->field_12 = 5;
    case 5:
        result = battle_actor_move_finished(object);
        switch (result) {
        case 1:
        case 2:
            state->flags_EC |= 1;
            if (((s32 (*)(SkiesTask *, s16, s16))battle_character_start_action_motion)(object, 4, -1) == 0) {
                state->flags_EC &= 0xFFFFFFFE;
            }
            state->field_12 = 7;
            break;
        }
        break;

    case 6:
        break;

    case 7:
        if (state->field_70 == 0) {
            break;
        }
        switch (game_rand() % 3) {
        case 0:
            ((s32 (*)(SkiesTask *, s16, s16))battle_character_start_action_motion)(object, 8, -1);
            break;
        case 1:
            ((s32 (*)(SkiesTask *, s16, s16))battle_character_start_action_motion)(object, 4, -1);
            break;
        case 2:
            ((s32 (*)(SkiesTask *, s16, s16))battle_character_start_action_motion)(object, 0xD, -1);
            break;
        }
        break;
    }

state_machine_common:
    switch (state->field_12) {
    case 7:
        ((void (*)(SkiesTask *, s16, s32, s32, s16))battle_character_draw_and_advance)(object, state->field_E6, 0, 0, state->field_02);
        break;
    default:
        ((void (*)(SkiesTask *, s16, s32, s32, s16))battle_character_draw_and_advance)(object, state->field_E4, 0, 0, state->field_02);
        break;
    }
}

/* --- 0x80019B70: task: play a character's sequence of motions --- */

/*
 * battle_character_motion_sequence_task: task: play a character's sequence of motions.
 *
 * Game: state 0 sets the flags and the first motion; later states advance through the payload's
 *   motions and finish the task.
 * In: the task.
 * Out: none.
 * Side effects: writes the object and task.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_character_motion_sequence_task(BattleCharacterMotionSequenceTaskTask *task) {
    BattleCharacterMotionSequenceTaskPayload *payload = task->payload_24;
    BattleCharacterMotionSequenceTaskState *state = ((BattleCharacterMotionSequenceTaskInner *)TASK_SLOT0(payload->object_04))->state_4C;

    if (payload->values_0C[0] == 0) {
        task->state_19 = 4;
    }

    switch (task->state_19) {
    case 0:
        {
            u32 flags = state->flags_EC;
            flags |= 0x40010000;
            state->flags_EC = flags;
        }
        state->field_134 = 1;
        state->field_18 = payload->values_0C[(s8)payload->index_00];
        state->field_1A = payload->values_0C[(s8)payload->index_00 + 3];
        payload->index_00 = 1;
        task->state_19 = 1;
        return;
    case 1:
        {
            u32 flags = state->flags_EC;
            flags |= 0x40000000;
            state->flags_EC = flags;
        }
        if (state->field_06 != state->field_18) {
            return;
        }
        task->state_19 = 2;
        return;
    case 2:
        {
            u32 flags = state->flags_EC;
            flags |= 0x40000000;
            state->flags_EC = flags;
        }
        if (payload->values_0C[(s8)payload->index_00] == 0) {
            task->state_19 = 4;
            return;
        }
        if (state->field_134 == 0) {
            return;
        }
        state->field_18 = payload->values_0C[(s8)payload->index_00];
        state->field_1A = payload->values_0C[(s8)payload->index_00 + 3];
        payload->index_00++;
        if ((s8)payload->index_00 < 3 &&
            payload->values_0C[(s8)payload->index_00] != 0) {
            return;
        }
        task->state_19 = 3;
        return;
    case 3:
        if ((payload->values_0C[1] == 5 ||
             payload->values_0C[1] == 4) &&
            payload->values_0C[0] == 11) {
            state->flags_F0 |= 4;
        }
        state->flags_EC &= 0xBFFEFFFF;
        task->state_19 = 4;
        return;
    case 4:
        if (state->field_134 == 0) {
            return;
        }
        if (battle_debug_root == 0) {
            if (current_battle_phase != 5) {
                return;
            }
            state->flags_F0 &= 0xFFFFFFFB;
            task->state_18 |= 0x40;
        } else {
            state->flags_F0 &= 0xFFFFFFFB;
            task->state_18 |= 0x40;
        }
        return;
    default:
        return;
    }
}

/* --- 0x80019D7C: character handler: start the bootstrap task, then draw (first copy) --- */

/*
 * Departure from the decomp: the motion task's payload is the private host record
 * its callback battle_character_motion_sequence_task declares (an index, two host task pointers, six
 * halfwords: 0x28 host bytes), which retail allocates at 0x18; the two pointers
 * would overrun that allocation on the host, so it is allocated at the host size.
 * The battle object's state is the host pointer at +0x50 the decomp's view already
 * compiles to.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header); Decision 0010.
 *
 * In state 0 creates a battle_character_motion_sequence_task task whose payload names this character twice
 * with 0x0B, 0x05, then moves to state 1; every frame draws the character
 * (battle_character_draw_and_advance) with its current motion.
 */

/* battle_character_motion_sequence_task's payload on the host: s8, pad, two task pointers, s16[6]. */

/*
 * battle_character_handler_bootstrap_draw_a: character handler: start the bootstrap task, then draw (first copy).
 *
 * Game: in state 0 registers the 0x18-byte bootstrap task; then forwards to
 *   battle_character_draw_and_advance.
 * In: the object.
 * Out: none.
 * Side effects: creates a task; draws.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_character_handler_bootstrap_draw_a(SkiesTask *object) {
    BattleCharacterHandlerBootstrapDrawAState *state = ((BattleCharacterHandlerBootstrapDrawAInner *)TASK_SLOT0(object))->state_4C;

    switch (state->state_12) {
    case 0: {
        BattleCharacterHandlerBootstrapDrawATask *task;

        task = task_set_task(task_layer4, battle_character_motion_sequence_task);
        arena_allocate_filled(&task->payload_24, BATTLE_CHARACTER_MOTION_SEQUENCE_TASK_PAYLOAD_SIZE, 0);
        task->payload_24->object_04 = object;
        task->payload_24->object_08 = object;
        task->payload_24->field_0C = 0x0B;
        task->payload_24->field_0E = 0x05;
        state->state_12 = 1;
    }
    case 1:
        break;
    }

    ((void (*)(SkiesTask *, s16, int, int, s16))battle_character_draw_and_advance)(object, state->field_E8, 0, 0, state->field_02);
}

/* --- 0x80019E44: character handler: start the bootstrap task, then draw (second copy) --- */

/*
 * Departure from the decomp: the motion task's payload is the private host record
 * its callback battle_character_motion_sequence_task declares (an index, two host task pointers, six
 * halfwords: 0x28 host bytes), which retail allocates at 0x18; the two pointers
 * would overrun that allocation on the host, so it is allocated at the host size.
 * The battle object's state is the host pointer at +0x50 the decomp's view already
 * compiles to.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header); Decision 0010.
 *
 * In state 0 creates a battle_character_motion_sequence_task task whose payload names this character twice
 * with 0x0B, 0x04, then moves to state 1; every frame draws the character
 * (battle_character_draw_and_advance) with its current motion.
 */

/* battle_character_motion_sequence_task's payload on the host: s8, pad, two task pointers, s16[6]. */

/*
 * battle_character_handler_bootstrap_draw_b: character handler: start the bootstrap task, then draw (second copy).
 *
 * Game: as battle_character_handler_bootstrap_draw_a.
 * In: the object.
 * Out: none.
 * Side effects: creates a task; draws.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_character_handler_bootstrap_draw_b(SkiesTask *object) {
    BattleCharacterHandlerBootstrapDrawAState *state = ((BattleCharacterHandlerBootstrapDrawAInner *)TASK_SLOT0(object))->state_4C;

    switch (state->state_12) {
    case 0: {
        BattleCharacterHandlerBootstrapDrawATask *task;

        task = task_set_task(task_layer4, battle_character_motion_sequence_task);
        arena_allocate_filled((void * *)&task->payload_24, BATTLE_CHARACTER_MOTION_SEQUENCE_TASK_PAYLOAD_SIZE, 0);
        task->payload_24->object_04 = object;
        task->payload_24->object_08 = object;
        task->payload_24->field_0C = 0x0B;
        task->payload_24->field_0E = 0x04;
        state->state_12 = 1;
    }
    case 1:
        break;
    }

    ((void (*)(SkiesTask *, s16, int, int, s16))battle_character_draw_and_advance)(object, state->field_E8, 0, 0, state->field_02);
}

/* --- 0x80019F0C: actor arrival/departure phase machine --- */

#define MODEL(inner) ((BattleActorArrivalDeparturePhasesModel *)HOST((inner)->model_10))

/*
 * Departure from the decomp: the
 * battle globals battle_state keep their retail layout (src/game/include/battle_globals.h), so
 * the damage.std entry table at +0x0C and its match tree at +0x180 are guest addresses
 * (guest.h); declared as pointers they moved the 9x9 grid to host +0x1C. The battle
 * object's first 0x4C bytes keep the retail model reference and the battle state keeps
 * retail layout (decision 0010): the model node at object +0x10 and the state's match
 * list at +0x298 are guest addresses too, and the state pointer is at host +0x50. All
 * are converted with HOST() where they are followed or passed on. The model node is the
 * host BattleResourceNode (battle_resource.h): its name (retail +0x0C) is at host +0x10
 * and its resource table (retail +0x30) at host +0x38.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Runs battle_character_is_acting, then the thirteen-phase switch on the state's +0x12: the arrival
 * effect (battle_match_list_predicate) and route selection, the approach and placement (battle_match_dispatch_list_nodes,
 * retrying on the global damage.std table and tree when nothing matched and the grid
 * has no room), the 9x9 grid clean-up of this actor's id, the idle wait, the release
 * and registration, and the departure count-down; the common tail steps field_138 and
 * calls battle_character_draw_and_advance.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* The model node behind the battle object's guest address at +0x10. */

/* Clears every grid cell that still refers to this object. */
static inline void battle_actor_arrival_departure_phases_clear_cells(int member_wide)
{
    s8 member = (s8)member_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 i;
    s16 j;

    for (i = 0; i < 9; i++) {
        for (j = 0; j < 9; j++) {
            if (battle_state.grid[i][j] == member) {
                battle_state.grid[i][j] = -1;
            }
        }
    }
}

void battle_actor_arrival_departure_phases(BattleActorArrivalDeparturePhasesObject *object)
{
    BattleActorArrivalDeparturePhasesInner *inner = object->inner_24;
    BattleActorArrivalDeparturePhasesState *state = object->inner_24->state_4C;
    void *model = MODEL(object->inner_24)->field_30;
    s16 output;
    s16 result;
    s16 found;

    ((s32 (*)(s32, BattleActorArrivalDeparturePhasesObject *))battle_character_is_acting)(state->field_00, object);
    switch (state->field_12) {
    case 0xB:
        if (((s8 (*)(BattleActorArrivalDeparturePhasesObject *))battle_voice_is_ready)(object) != 0) {
            state->field_12 = 1;
        }
        break;
    case 0:
        battle_slot_wait_bits |= 1 << state->field_00;
        if (battle_registry_resources_loaded() == 0) {
            break;
        }
        if (battle_match_list_predicate(model, 0xE, -1, 0x3B, 3, 2, HOST(state->field_298)) != 0) {
            state->flags_F0 |= 0x20;
            if (battle_actor_request_voice_for_mode(object, 0xE, -1, 0xE, -1) != -1) {
                state->field_12 = 0xB;
            } else {
                state->field_12 = 1;
            }
            break;
        }
        state->field_12 = 1;
    case 1:
        state->flags_EC |= 0x100;
        state->flags_50 &= ~0xF0000000u;
        state->field_12 = 5;
    case 5:
        if (state->flags_EC & 2) {
            result = (s8)((s32 (*)(BattleActorArrivalDeparturePhasesObject *, s16, s16 *, s16))battle_actor_choose_record_for_motion)(object, state->field_06, &output, state->field_08);
            if (result == 2) {
                battle_actor_start_motion(object, output);
                state->field_12 = 8;
            } else {
                battle_character_restart_looping_motion(object);
                state->field_12 = 2;
            }
        } else {
            result = (s8)((s32 (*)(BattleActorArrivalDeparturePhasesObject *, s16, s16 *, s16))battle_actor_choose_record_for_motion)(object, 7, &output, -1);
            switch (result) {
            case 2:
                battle_actor_start_motion(object, output);
                state->field_12 = 9;
                break;
            case 1:
                ((s32 (*)(BattleActorArrivalDeparturePhasesObject *, s16, s16))battle_character_start_action_motion)(object, 7, -1);
                state->field_E4 = state->field_E6;
            default:
                state->field_12 = 2;
                break;
            }
        }
        break;
    case 8:
        if (battle_actor_pending_bit31_done(object) != 0) {
            battle_character_restart_looping_motion(object);
            state->field_12 = 2;
        }
        break;
    case 9:
        if (battle_actor_pending_bit31_done(object) != 0) {
            ((s32 (*)(BattleActorArrivalDeparturePhasesObject *, s16, s16))battle_character_start_action_motion)(object, 7, -1);
            state->field_E4 = state->field_E6;
            state->field_12 = 2;
        }
        break;
    case 2:
        battle_state_free_rotation_track(object);
        found = battle_match_dispatch_list_nodes(object, state->field_06, state->field_08, MODEL(object->inner_24)->field_30, HOST(state->field_298));
        result = ((s16 (*)(BattleActorArrivalDeparturePhasesInner *, s16, s16, s8))battle_actor_find_record_with_callback)(inner, 0xE, -1, 1);
        if (result < 0 && found == 0 && battle_name_classify_six_pairs(MODEL(inner)->field_0C) < 0 && found == 0) {
            battle_match_dispatch_list_nodes(object, state->field_06, state->field_08, HOST(battle_state.damage_entries), HOST(battle_state.damage_match_tree));
        }
        battle_record_apply_entry_30007(object, 1, MODEL(object->inner_24)->field_30);
        if (battle_name_classify_six_pairs(MODEL(inner)->field_0C) < 0) {
            battle_actor_arrival_departure_phases_clear_cells(state->field_00);
            battle_slot_set_activity_mode_guarded(state->field_00, 3, 0x1E, 1);
        }
        state->field_12 = 3;
        break;
    case 3:
        if (((state->field_70 != 0 && state->field_138 == 0) ||
             ((state->flags_EC & 0x20000000) && state->field_138 == 0)) &&
            !(state->flags_EC & 0x40000)) {
            state->field_12 = 4;
        }
        break;
    case 4:
        if (state->field_1DC != 0) {
            battle_availability_bit_clear_if_inactive(state->field_00);
            state->flags_F0 &= (u32)~1;
            battle_character_record_history_value(state);
        }
        state->field_134 = 1;
        if (battle_name_classify_six_pairs(MODEL(inner)->field_0C) >= 0 && battle_debug_root == 0 &&
            battle_status_window_test_mask(state->field_00, 2) == 0) {
            battle_status_window_set_mask_gated(state->field_00, 2);
            battle_slot_wait_bits |= 1 << state->field_00;
        }
        state->field_12 = 7;
        break;
    case 7:
        if (battle_name_classify_six_pairs(MODEL(inner)->field_0C) < 0 && battle_debug_root == 0) {
            state->field_1F8 = 3;
            if (battle_actor_animation_in_six_groups(object) != 0) {
                state->field_12 = 0xC;
            } else {
                state->field_12 = 0xA;
                return;
            }
        } else if (battle_debug_root == 0) {
            if (battle_slot_activity_mode(state->field_00) != 3) {
                battle_availability_bit_clear_if_inactive(state->field_00);
            }
            state->flags_EC &= 0xFFFFDFFF;
        }
        break;
    case 0xA:
        if (state->field_1F8 == 0) {
            if (battle_resources_ready() != 0) {
                state->flags_EC |= 0x400000u;
            }
        } else {
            state->field_1F8--;
        }
        return;
    case 0xC:
        if (state->field_1F8 == 0) {
            if (battle_resources_ready() != 0) {
                state->flags_EC |= 0x400000u;
                if (battle_actor_animation_in_six_groups(object) != 0) {
                    state->flags_50 |= 0x80000u;
                }
            }
        } else {
            state->field_1F8--;
        }
        break;
    }
    if (state->field_138 != 0) {
        state->field_138--;
    }
    ((void (*)(BattleActorArrivalDeparturePhasesObject *, s16, s32, s32, s16))battle_character_draw_and_advance)(object, state->field_E4, 0, 0, state->field_02);
}

/* --- 0x8001A4F0: per-frame handler of a party character in battle --- */

/*
 * Departure from the decomp: the battle object keeps its model reference in retail layout
 * (battle_object.h): its handle (+0x10, a host registry node, whose resource entry
 * table (retail +0x30) is at host +0x38, battle_resource.h) and secondary resource
 * (+0x48) are guest addresses, so the state is the host pointer at +0x50 where the
 * decomp's pointers put it at +0x58. The 0x29C battle state and the battle globals
 * (battle_state) keep retail layout: the state's records (+0xDC) and match list
 * (+0x298) and the globals' entry tables (+0x0C, +0x10) and match list (+0x184) are
 * guest addresses, passed to the match calls (battle_match_dispatch_list_nodes, battle_record_apply_entry_30007) as host
 * pointers.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Every frame marks the character busy (flag 0x80000). State 0 clears the turn
 * flags, records whether it has a formation partner (battle_actor_turn_toward_target), sets its scales
 * from its first usable record and the globals' scale, loads its animation data,
 * places it (battle_actor_react_to_hit) and attaches the globals' entry table. State 3 waits for
 * the timer, then picks the next state from the flags (guard, counter, run, hit
 * reactions or idle) and plays the matching motion, from the model's own resource
 * when its secondary resource is loaded. The remaining states run the action,
 * defend and recover sequences and the end-of-battle pose, as the decomp does.
 *
 * It is the handler of events 0x0B, the hit reaction, and 0x20, for enemies as well as the party
 * (the event's callback at state +0xE0 in the live battles' traces, 2026-11-16). Its
 * states 2, 8 and 11 hold the pose until battle_input_selected_object_ready: until the
 * character named at the state's +0x48, the striker, has its +0x134 set, which its
 * action's end sets; then it sets its own +0x134 (state 6 or 5). Two reactions waiting
 * for each other never end.
 */

void battle_party_character_task(BattlePartyCharacterTaskObject *object)
{
    BattlePartyCharacterTaskInner *inner;
    BattlePartyCharacterTaskState *state;
    BattlePartyCharacterTaskInner *current_inner;
    BattlePartyCharacterTaskRecord *records;
    BattlePartyCharacterTaskState *current_state;
    BattlePartyCharacterTaskRecord *record;
    s16 record_index;
    f32 scale;
    f32 record_value;
    s16 saved;
    s8 result;
    s16 output;

    inner = object->inner_24;
    state = inner->state_4C;
    state->flags_F0 |= 0x80000;

    switch (state->state_12) {
    case 0:
        state->flags_EC &= ~0x10;
        state->flags_EC &= ~0x100000;
        state->timer_138 = 0;
        if (battle_actor_turn_toward_target(object) != 0) {
            state->flags_F0 |= 0x400;
            state->flags_F0 &= ~0x200;
        } else {
            state->flags_F0 &= ~0x400;
        }
        current_inner = object->inner_24;
        current_state = current_inner->state_4C;
        records = (BattlePartyCharacterTaskRecord *)HOST(current_state->records_DC);
        record_index = battle_record_table_first_type0(records);
        record = (BattlePartyCharacterTaskRecord *)((u8 *)records + record_index * 0x18);
        current_state->value_128 = record->value_14;
        scale = battle_state.scale;
        current_state->value_12C = scale * record->value_10;
        record = records + battle_actor_find_record_with_callback(current_inner, 1, -1, 1, record, scale);
        record_value = record->value_10;
        if (record_value != 0.0f) {
            current_state->value_130 = battle_state.scale * record_value;
        } else {
            current_state->value_130 = current_state->value_12C;
        }
        battle_character_record_size(current_state->id_00.unsigned_value, current_state->animation_data_15C);
        battle_character_set_scale_from_record(current_state->id_00.unsigned_value);
        battle_actor_react_to_hit(object);
        battle_record_apply_entry_30007(object, 0, HOST(battle_state.damage_entries));
        state->state_12 = 3;
        /* fall through */
    case 3:
        state->flags_F0 &= ~0x80000;
        if (state->timer_138 == 0) {
            battle_active_state_event_publish(object);
            state->state_12 = 1;
            if (state->flags_F0 & 0x800) {
                state->state_12 = 11;
            } else if (battle_slot_status_bits(state->id_00.unsigned_value, 0x10) != 0) {
                state->state_12 = 4;
            } else if (state->flags_EC & 0x20) {
                state->state_12 = 4;
                if (battle_actor_state_allows_mode(object) != 0) {
                    battle_match_dispatch_list_nodes(object, 0x1E, 0x29, HOST(battle_state.common_entries), HOST(battle_state.common_match_tree));
                }
            } else if (state->flags_EC & 0x40) {
                battle_character_start_action_motion(object, 0xC, -1);
                if (record_present_and_above_one(HOST(inner->field_48)) != 0) {
                    battle_match_dispatch_list_nodes(object, 0xC, -1, ((BattleResourceNode *)HOST(object->inner_24->path_10))->table_38, HOST(state->handle_298));
                }
            } else if (state->flags_F0 & 0x04000000) {
                battle_character_start_action_motion(object, 0xB, -1);
                if (record_present_and_above_one(HOST(inner->field_48)) != 0) {
                    battle_match_dispatch_list_nodes(object, 0xB, -1, ((BattleResourceNode *)HOST(object->inner_24->path_10))->table_38, HOST(state->handle_298));
                }
            } else {
                state->flags_F0 |= 0x80000;
                battle_character_restart_looping_motion(object);
                state->flags_F0 &= ~0x80000;
                if (record_present_and_above_one(HOST(inner->field_48)) != 0 || battle_action_id_range_group(state->animation_02) == 0xE9) {
                    switch (state->mode_06) {
                    case 0xB:
                        battle_match_dispatch_list_nodes(object, 0xB, -1, ((BattleResourceNode *)HOST(object->inner_24->path_10))->table_38, HOST(state->handle_298));
                        break;
                    default:
                        battle_match_dispatch_list_nodes(object, 0x20, -1, ((BattleResourceNode *)HOST(object->inner_24->path_10))->table_38, HOST(state->handle_298));
                        break;
                    }
                }
                state->animation_E6 = state->animation_E4;
            }
            state->timer_138 = 0;
            battle_record_apply_entry_30007(object, 1, HOST(battle_state.damage_entries));
            battle_actor_resolve_queued_actions_second(object);
        } else {
            state->timer_138--;
        }
        break;

    case 1:
        state->flags_F0 &= ~0x80000;
        saved = state->animation_E4;
        state->animation_E4 = state->animation_E6;
        result = battle_actor_move_finished(object);
        state->animation_E4 = saved;
        if (state->flags_F0 & 0x20000) {
            if (result != 0) {
                state->state_12 = 8;
            }
        } else {
            switch (result) {
            case 2:
                battle_actor_choose_record_for_motion(object, 2, &output, -1);
                state->flags_F0 &= ~0x80000;
                battle_character_start_action_motion(object, 2, -1);
                state->flags_F0 |= 0x80000;
                state->state_12 = 4;
                break;
            case 1:
                state->state_12 = 9;
                break;
            }
        }
        break;

    case 9:
        if (battle_actor_choose_record_for_motion(object, 2, &output, -1) != 0) {
            battle_actor_start_motion(object, output);
            state->state_12 = 10;
        } else {
            state->state_12 = 11;
        }
        break;

    case 10:
        if (battle_actor_pending_bit31_done(object) != 0) {
            state->flags_F0 &= ~0x80000;
            battle_character_start_action_motion(object, 2, -1);
            state->flags_F0 |= 0x80000;
            state->state_12 = 2;
        }
        break;

    case 4:
        if (state->timer_138 == 0) {
            state->state_12 = 2;
        } else {
            state->timer_138--;
        }
        break;

    case 2:
        if (battle_input_selected_object_ready(state) != 0) {
            if ((state->flags_EC & 0x40000000) == 0) {
                battle_character_record_history_value(state);
                if (state->flags_F0 & 0x04000000) {
                    state->flags_F0 |= 1;
                    battle_slot_wait_bits |= 1 << state->id_00.signed_value;
                }
            }
            state->active_134 = 1;
            battle_actor_clear_pending_action_bits(object);
            state->state_12 = 6;
        }
        break;

    case 8:
    case 11:
        if (battle_input_selected_object_ready(state) != 0) {
            if ((state->flags_EC & 0x40000000) == 0) {
                battle_character_record_history_value(state);
                if (state->flags_F0 & 0x04000000) {
                    battle_slot_wait_bits |= 1 << state->id_00.signed_value;
                    state->flags_F0 |= 1;
                }
            }
            state->active_134 = 1;
            battle_actor_clear_pending_action_bits(object);
            state->state_12 = 5;
        }
        break;
    }

    switch (state->state_12) {
    default:
        if (state->animation_E4 != state->animation_E6) {
            ((void (*)(BattlePartyCharacterTaskObject *, s16, s32, s32, s16))battle_character_draw_and_advance)(object, state->animation_E6, 0, 0, state->animation_02);
        } else {
            ((void (*)(BattlePartyCharacterTaskObject *, s16, s32, s32, s16))battle_character_draw_and_advance)(object, state->animation_E4, 0, 0, state->animation_02);
        }
        break;
    case 2:
    case 4:
    case 6:
        ((void (*)(BattlePartyCharacterTaskObject *, s16, s32, s32, s16))battle_character_draw_and_advance)(object, state->animation_E6, 0, 0, state->animation_02);
        break;
    }

    if (state->state_12 >= 7 || state->state_12 < 5) {
        state->flags_F0 |= 0x80000;
    } else {
        state->flags_F0 &= ~0x80000;
    }
}

/* --- 0x8001AB60: per-frame handler of an enemy character in battle --- */

/*
 * Departure from the decomp: the battle object keeps its model reference in retail layout
 * (battle_object.h): its handle (+0x10, a host registry node, whose resource entry
 * table (retail +0x30) is at host +0x38, battle_resource.h) is a guest address and
 * the state stays the host pointer at +0x50. The 0x29C battle state keeps retail
 * layout: its records (+0xDC), owner task (+0x1DC) and match list (+0x298) are
 * guest addresses; battle_match_build_tree's list is stored with GUEST() where the decomp
 * truncates it to u32, and passed to the match calls (battle_match_list_predicate, battle_match_dispatch_list_nodes) as
 * a host pointer.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * Runs the enemy's battle states: state 0 places it, builds its match list from the
 * model's resource (battle_match_build_tree) and checks it for the opening, run and special
 * entries (states 1, 7); states 1 and 2 play the opening; state 3 moves it to its
 * owner's grid slot, resets its targets, picks its idle motion and sets its scales
 * from its first usable record; the later states run its turn, as the decomp does.
 */

void battle_enemy_character_task(BattleEnemyCharacterTaskObject *object)
{
    BattleEnemyCharacterTaskInner *inner;
    BattleEnemyCharacterTaskState *state;
    BattleEnemyCharacterTaskInner *current_inner;
    BattlePartyCharacterTaskRecord *records;
    BattleEnemyCharacterTaskState *current_state;
    s16 result;
    void *resource;
    s32 i;
    s8 *bytes;
    s8 action;
    BattlePartyCharacterTaskRecord *record;
    s16 record_index;
    f32 scale;
    f32 record_value;
    s16 output;
    s16 slot;

    inner = object->inner_24;
    state = inner->state_4C;
    resource = ((BattleResourceNode *)HOST(inner->path_10))->table_38;

    switch (state->state_12) {
    case 7:
        if ((battle_state.flags & 0x40000) == 0) {
            state->state_12 = 3;
        }
        return;

    case 1:
        if ((battle_state.flags & 0x400000) == 0) {
            state->flags_F0 |= 0x20;
            if (battle_actor_request_voice_for_mode(object, 0x1E, 0, -1, -1) == 1) {
                state->state_12 = 2;
                battle_state.flags |= 0x800000;
            } else {
                state->state_12 = 3;
                state->flags_F0 &= ~0x20;
            }
        }
        return;

    case 2:
        if ((s8)battle_voice_is_ready(object) == 1) {
            state->state_12 = 3;
        }
        return;

    case 0:
        battle_object_set_mode_from_record(object);
        state->handle_298 = GUEST(battle_match_build_tree(resource));
        if (battle_match_list_predicate(resource, 0x1E, 0, 0x57, 3, 2, HOST(state->handle_298)) != 0) {
            state->timer_164 = -1.0f;
        }
        if (battle_match_list_predicate(resource, 0x1E, 0, 0x3B, 3, 2, HOST(state->handle_298)) != 0) {
            battle_state.flags |= 0x400000;
            state->state_12 = 1;
            return;
        }
        if (battle_match_list_predicate(resource, 0x1E, 0, 0x58, 3, 2, HOST(state->handle_298)) != 0) {
            battle_state.flags |= 0x40000;
            state->state_12 = 7;
            return;
        }
        state->state_12 = 3;
        /* fall through */
    case 3:
        if (state->owner_1DC != 0) {
            slot = *((s16 *)TASK_SLOT0((SkiesTask *)HOST(state->owner_1DC)));
            inner->position_1C = battle_setup.slots[slot].x;
            inner->position_24 = battle_setup.slots[slot].z;
        }
        battle_vector_copy(&inner->position_1C, state->destination_F8);
        bytes = (s8 *)state;
        for (i = 0; (s8)i < 10; i += 5) {
            bytes[(s8)i + 0x28] = -1;
            bytes[(s8)(i + 1) + 0x28] = -1;
            bytes[(s8)(i + 2) + 0x28] = -1;
            bytes[(s8)(i + 3) + 0x28] = -1;
            bytes[(s8)(i + 4) + 0x28] = -1;
        }
        if (state->owner_1DC != 0) {
            inner->field_2C = battle_setup.slots[state->id_00.signed_value].facing;
        }
        battle_character_restart_looping_motion(object);
        if (battle_name_classify_six_pairs((u8 *)((BattleResourceNode *)HOST(object->inner_24->path_10))->name_10) < 0) {
            battle_match_dispatch_list_nodes(object, 1, -1, resource, HOST(state->handle_298));
            result = battle_match_dispatch_list_nodes(object, 0x1E, 0, resource, HOST(state->handle_298));
        } else {
            result = 0;
            if (state->handle_298 != 0) {
                battle_match_dispatch_list_nodes(object, 1, -1, resource, HOST(state->handle_298));
            } else {
                battle_match_dispatch_with_selectors(object, 1, -1, resource, 0, 1);
            }
        }
        current_inner = object->inner_24;
        current_state = current_inner->state_4C;
        records = (BattlePartyCharacterTaskRecord *)HOST(current_state->records_DC);
        record_index = battle_record_table_first_type0(records);
        record = (BattlePartyCharacterTaskRecord *)((u8 *)records + record_index * 0x18);
        current_state->value_128 = record->value_14;
        scale = battle_state.scale;
        current_state->value_12C = scale * record->value_10;
        record = records + battle_actor_find_record_with_callback(current_inner, 1, -1, 1, record, scale);
        record_value = record->value_10;
        if (record_value != 0.0f) {
            current_state->value_130 = battle_state.scale * record_value;
        } else {
            current_state->value_130 = current_state->value_12C;
        }
        battle_character_record_size(current_state->id_00.unsigned_value, current_state->animation_data_15C);
        battle_character_set_scale_from_record(current_state->id_00.unsigned_value);
        if (battle_status_window_exists(state->id_00.signed_value) == 0) {
            battle_status_window_create_or_reset(state->id_00.signed_value);
        }
        battle_status_window_clear_activity(state->id_00.signed_value);
        state->flags_F0 |= 0x10000000;
        if ((*(u32 *)&battle_debug_root) != 0) {
            state->state_12 = 6;
            break;
        }
        if (result == 0) {
            battle_character_start_action_motion(object, 2, -1);
            state->state_12 = 5;
            state->flags_F0 |= 0x80000000;
            state->timer_164 = -1.0f;
        } else {
            state->flags_F0 |= 0x10000000;
            state->state_12 = 6;
            state->flags_F0 |= 0x80000000;
            state->timer_164 = 0.0f;
            if (battle_match_list_predicate(resource, 0x1E, 0, 0x57, 3, 2, HOST(state->handle_298)) != 0) {
                state->timer_164 = -1.0f;
            }
            battle_state.flags |= 0x800000;
            state->flags_EC |= 0x10;
        }
        state->field_1F0 = battle_active_byte_value_normalised(state->id_00.unsigned_value);
        state->field_1F1 = battle_active_status_value(state->id_00.unsigned_value);
        /* fall through */
    case 5:
        state->timer_164 += 0.05f;
        if (state->timer_164 >= 0.0f) {
            state->timer_164 = 0.0f;
            state->flags_F0 &= 0x7FFFFFFF;
            action = battle_actor_choose_record_for_motion(object, 1, &output, -1);
            switch (action) {
            case 2:
                battle_actor_start_motion(object, output);
                state->state_12 = 4;
                break;
            default:
            case 1:
                battle_character_restart_looping_motion(object);
                /* fall through */
            case 0:
                state->state_12 = 6;
                break;
            }
        }
        break;

    case 4:
        if ((s32)((u32 (*)(BattleEnemyCharacterTaskObject *))battle_actor_pending_bit31_done)(object) != 0) {
            battle_character_restart_looping_motion(object);
            state->state_12 = 6;
        }
        break;

    case 8:
        break;

    case 6:
        if (state->field_70 != 0) {
            if (state->flags_EC & 0x10) {
                battle_state.flags &= 0xFF7FFFFF;
                state->flags_EC &= ~0x10;
            }
            state->active_134 = 1;
            state->flags_50 |= 0x08000000;
        }
        break;
    }

    battle_actor_face_origin(object);
    switch (state->state_12) {
    case 5:
        ((void (*)(BattleEnemyCharacterTaskObject *, s16, s32, s32, s16))battle_character_draw_and_advance)(object, state->animation_E6, 0, 0, state->animation_02);
        break;
    default:
        ((void (*)(BattleEnemyCharacterTaskObject *, s16, s32, s32, s16))battle_character_draw_and_advance)(object, state->animation_E4, 0, 0, state->animation_02);
        break;
    }
}

/* --- 0x8001B1B0: per-frame handler of a party character acting in battle --- */

/*
 * Departure from the decomp: the battle object keeps its model reference in retail layout
 * (battle_object.h): its handle (+0x10, a host registry node, whose resource entry
 * table (retail +0x30) is at host +0x38, battle_resource.h) is a guest address and
 * the state stays the host pointer at +0x50. The 0x29C battle state keeps retail
 * layout: its records (+0xDC) are a guest address.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Runs the party character's action states, from choosing its target and moving to
 * it through the attack, hit and return motions, resetting its scales from its
 * first usable record when the action ends, and the model resource's follow-up
 * sequence (battle_record_find_entry_30032), as the decomp does.
 */

/* skies: whether it is only a stance (events 2 and 7) that has been blended in, while the slot already asks for
 * an action. The game sets the slot's ready byte here all the same, and the action's task takes it for the
 * action's own end: it asks for the stance again before the action has begun, and waits for ever for a stance
 * that is there. It took Hayate's turn when he had just fallen low (2026-12-28): the hurt stance blends in over
 * 8 frames, and his move was asked for on the last of them. With the byte left clear the action begins on the
 * next frame. */
static int stance_ends_under_action(const BattlePartyCharacterTaskState *state)
{
    s8 slot = state->id_00.signed_value;

    if (slot < 0 || slot >= 12 || (state->mode_06 != 2 && state->mode_06 != 7)) {
        return 0;
    }
    switch (battle_slots[slot].state) {
    case 5:
    case 6:
    case 7:
    case 11:
    case 12:
    case 17:
        return 1;
    default:
        return 0;
    }
}

void battle_party_character_acting_task(BattlePartyCharacterActingTaskObject *object)
{
    BattlePartyCharacterTaskState *state;
    BattlePartyCharacterTaskRecord *records;
    BattlePartyCharacterTaskState *current_state;
    BattlePartyCharacterActingTaskInner *inner;
    BattlePartyCharacterActingTaskInner *current_inner;
    BattlePartyCharacterTaskRecord *record;
    s32 eligible;
    s16 output;
    s16 record_index;
    s32 can_advance;
    s8 result;
    f32 scale;
    f32 record_value;

    inner = object->inner_24;
    state = inner->state_4C;
    eligible = ((s32 (*)(s32, BattlePartyCharacterActingTaskObject *))battle_character_is_acting)(state->id_00.signed_value, object);

    switch (state->state_12) {
    case 16:
        if (battle_registry_resources_loaded() != 0) {
            if (battle_actor_request_voice_for_mode(object, state->action_20C, state->argument_20E,
                            state->slot_210, state->extra_212) != -1) {
                state->state_12 = 2;
            } else {
                state->retry_214++;
                if (state->retry_214 > 90) {
                    state->state_12 = 2;
                }
            }
        }
        break;

    case 0:
        state->flags_EC &= ~0x10;
        state->flags_F0 &= ~0x10000040;
        state->flags_F0 &= ~0x10;
        state->state_12 = 1;
        /* fall through */
    case 1:
        if (eligible != 0 &&
            ((BattlePartyCharacterActingTaskGlobal *)((u8 *)&battle_state))->field_68 == 0) {
            if (battle_registry_resources_loaded() != 0) {
                if (battle_character_start_read_ahead(object) != 0) {
                    state->state_12 = 16;
                } else if (battle_actor_request_voice_for_mode(object, state->action_20C,
                                      state->argument_20E, state->slot_210,
                                      state->extra_212) != -1) {
                    state->state_12 = 2;
                } else {
                    state->retry_214++;
                    if (state->retry_214 > 90) {
                        state->state_12 = 2;
                    }
                }

                if (battle_test_action_modes_in_mode7(object) != 0 && state->state_12 == 2) {
                    sound_request_stop_by_id(1);
                    battle_win_music = music_queue_request(0, 1, 18);
                }
            }
        } else {
            if (battle_mode_is_not_7() == 0) {
                break;
            }
            state->state_12 = 2;
        }

        if ((*(u32 *)&battle_debug_root) != 0) {
            can_advance = 0;
        } else {
            switch (state->mode_06) {
            case 2:
            case 7:
                can_advance = 0;
                break;
            default:
                can_advance = 1;
                break;
            }
        }
        if (can_advance != 0) {
            break;
        }
        /* fall through */
    case 2:
        state->retry_214 = 0;
        if (((s8 (*)(BattlePartyCharacterActingTaskObject *))battle_voice_is_ready)(object) == 0) {
            break;
        }
        state->state_12 = 3;
        /* fall through */
    case 3:
        if ((state->flags_F0 & 0x02000000) == 0) {
            s8 action_state;

            current_inner = object->inner_24;
            current_state = current_inner->state_4C;
            records = (BattlePartyCharacterTaskRecord *)HOST(current_state->records_DC);
            record_index = battle_record_table_first_type0(records);
            record = (BattlePartyCharacterTaskRecord *)((u8 *)records + record_index * 0x18);
            current_state->value_128 = record->value_14;
            scale = ((BattlePartyCharacterActingTaskGlobal *)((u8 *)&battle_state))->scale_EC;
            current_state->value_12C = scale * record->value_10;
            record = records +
                     battle_actor_find_record_with_callback(current_inner, 1, -1, 1, record, scale);
            record_value = record->value_10;
            if (record_value != 0.0f) {
                current_state->value_130 =
                    ((BattlePartyCharacterActingTaskGlobal *)((u8 *)&battle_state))->scale_EC * record_value;
            } else {
                current_state->value_130 = current_state->value_12C;
            }
            battle_character_record_size(current_state->id_00.unsigned_value,
                        current_state->animation_data_15C);
            battle_character_set_scale_from_record(current_state->id_00.unsigned_value);

            if (state->flags_F0 & 0x800) {
                action_state = 1;
            } else if (battle_slot_status_bits(state->id_00.unsigned_value, 0x400) != 0 &&
                       (state->flags_EC & 8)) {
                action_state = 2;
            } else {
                action_state = 0;
            }

            if (action_state != 0) {
                state->state_12 = 8;
            } else if (battle_actor_turn_toward_target(object) != 0) {
                battle_character_swap_texture(object, 0);
                result = battle_actor_choose_record_for_motion(object, 3, &output, -1);
                switch (result) {
                case 2:
                    battle_actor_start_motion(object, output);
                    state->state_12 = 5;
                    break;
                case 1:
                    battle_character_start_action_motion(object, 3, -1);
                    /* fall through */
                default:
                    state->state_12 = 4;
                    break;
                }
                state->flags_F0 |= 0x400;
                state->flags_F0 &= ~0x200;
            } else {
                state->flags_F0 &= ~0x400;
                result = battle_actor_choose_record_for_motion(object, state->mode_06, &output,
                                     state->submode_08);
                switch (result) {
                case 2:
                    battle_actor_start_motion(object, output);
                    state->state_12 = 6;
                    break;
                default:
                case 1:
                    battle_character_restart_looping_motion(object);
                    /* fall through */
                case 0:
                    state->state_12 = 8;
                    break;
                }
            }

            if (state->state_12 != 3) {
                state->flags_F0 |= 0x40;
            }
        }
        break;

    case 5:
        if (battle_actor_pending_bit31_done(object) != 0) {
            battle_character_start_action_motion(object, 3, -1);
            state->state_12 = 4;
        }
        break;

    case 4:
        if (float_step_toward_limit(&state->coordinate_11C, state->coordinate_120,
                        state->coordinate_124) != 0) {
            inner->field_2C = (s32)(182.04445f * state->coordinate_120);
            result = battle_actor_choose_record_for_motion(object, state->mode_06, &output,
                                 state->submode_08);
            switch (result) {
            case 2:
                battle_actor_start_motion(object, output);
                state->state_12 = 6;
                break;
            case 1:
                battle_character_restart_looping_motion(object);
                /* fall through */
            default:
                state->state_12 = 8;
                break;
            }
        } else {
            inner->field_2C = (s32)(182.04445f * state->coordinate_11C);
        }
        break;

    case 6:
        if (battle_actor_pending_bit31_done(object) != 0) {
            battle_character_restart_looping_motion(object);
            state->state_12 = 8;
        }
        break;

    case 8:
        state->timer_138 =
            battle_record_find_entry_30032(object, ((BattleResourceNode *)HOST(object->inner_24->path_10))->table_38);
        state->state_12 = 9;
        /* fall through */
    case 9:
        if (state->timer_138 != 0) {
            state->timer_138--;
            break;
        }
        state->state_12 = 10;
        /* fall through */
    case 10:
        state->flags_F0 |= 0x10000000;
        state->state_12 = 11;
        battle_actor_route_dispatch(object);
        battle_character_swap_texture(object, -1);
        if (battle_actor_state_allows_mode(object) != 0) {
            break;
        }
        /* fall through */
    case 11:
    {
        s8 movement_result;
        s8 action_state;

        movement_result = battle_actor_move_finished(object);
        if (state->flags_F0 & 0x800) {
            action_state = 1;
        } else if (battle_slot_status_bits(state->id_00.unsigned_value, 0x400) != 0 &&
                   (state->flags_EC & 8)) {
            action_state = 2;
        } else {
            action_state = 0;
        }
        if (action_state != 0 && movement_result == 2) {
            movement_result = 1;
        }

        switch (movement_result) {
        case 2:
            if (state->flags_F0 & 0x40000) {
                state->state_12 = 17;
            } else if (battle_mode_result_code() != 5) {
                result = battle_actor_choose_record_for_motion(object, 2, &output, -1);
                switch (result) {
                case 1:
                case 2:
                    battle_character_start_action_motion(object, 2, -1);
                    state->state_12 = 12;
                    break;
                default:
                    state->state_12 = 17;
                    break;
                }
            } else {
                state->state_12 = 17;
            }
            break;
        case 1:
            state->state_12 = 17;
            break;
        default:
            break;
        }
        break;
    }

    case 12:
    case 17:
        if ((state->flags_EC & 0x80000) == 0) {
            battle_actor_restore_pending_and_advance(object);
        } else {
            state->flags_EC &= ~0x80000;
        }

        if ((state->flags_EC & 0x40000) == 0) {
            if ((state->flags_EC & 0x40000000) == 0) {
                battle_character_record_history_value(state);
                if (stance_ends_under_action(state)) {
                    battle_slots[state->id_00.signed_value].ready = 0;
                }
                state->flags_F0 |= 0x10;
            } else {
                state->flags_F0 |= 0x10;
            }

            if (battle_mode_result_code() != 5) {
                state->active_134 = 1;
                if (battle_object_state_in_set_4_5_8_15_24(state) != 0) {
                    if (state->state_12 == 12) {
                        state->state_12 = 14;
                    } else {
                        state->state_12 = 15;
                    }
                } else {
                    state->state_12 = 13;
                }
            } else {
                state->state_12 = 13;
            }
        } else {
            state->flags_EC |= 0x10;
            state->state_12 = 15;
        }
        battle_stream_stop_actor(object);
        if (state->state_12 != 15) {
            break;
        }
        /* fall through */
    case 15:
        if (battle_actor_choose_record_for_motion(object, 2, &output, -1) != 0) {
            battle_actor_start_motion(object, output);
            state->state_12 = 7;
        } else {
            state->state_12 = 14;
        }
        break;

    case 7:
        if (battle_actor_pending_bit31_done(object) != 0) {
            battle_character_start_action_motion(object, 2, -1);
            state->state_12 = 14;
        }
        break;

    case 13:
    case 14:
        state->flags_EC |= 0x20000;
        if (state->flags_50 & 0x100000) {
            state->flags_50 &= ~0x100000;
            state->state_12 = 11;
        }
        break;
    }

    switch (state->state_12) {
    case 11:
        battle_actor_face_origin(object);
        break;
    default:
        break;
    }

    switch (state->state_12) {
    case 1:
        ((void (*)(BattlePartyCharacterActingTaskObject *, s16, s32, s32, s16))battle_character_draw_and_advance)(object, state->animation_E8, 0, 0,
                    state->animation_02);
        break;
    default:
        if (state->flags_EC & 1) {
            ((void (*)(BattlePartyCharacterActingTaskObject *, s16, s32, s32, s16))battle_character_draw_and_advance)(object, state->animation_E6, 0, 0,
                        state->animation_02);
        } else {
            ((void (*)(BattlePartyCharacterActingTaskObject *, s16, s32, s32, s16))battle_character_draw_and_advance)(object, state->animation_E4, 0, 0,
                        state->animation_02);
        }
        break;
    case 4:
    case 12:
    case 14:
        ((void (*)(BattlePartyCharacterActingTaskObject *, s16, s32, s32, s16))battle_character_draw_and_advance)(object, state->animation_E6, 0, 0,
                    state->animation_02);
        break;
    }
}

/* --- 0x8001BAC0: test whether a battle character must change its motion --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout (battle_object.h),
 * so its record table (+0xDC) is a guest address; the decomp's host pointer moved
 * the flags at +0xEC.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Returns 1 when the state's motion pair (+0x06, +0x08) differs from the expected
 * one (0x10 and 0x17 accept 0x18), when the current 0x1E/0x23 motion is in a
 * breakable phase, when a 0x1E/0x24..0x25 motion has a different variant, when the
 * record has flag 0x04000000 and the expected motion is not 4, 5, 8, 9 or 10, or
 * when it has flag 0x01000000 and the state has flag 0x20000; else 0.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

int battle_character_must_change_motion(BattleState *state, int entry_index_wide, int expected_state_06_wide, int expected_state_08_wide) {
    /* skies: narrowed on entry, as on PowerPC */
    s16 entry_index = (s16)entry_index_wide;
    s16 expected_state_06 = (s16)expected_state_06_wide;
    s16 expected_state_08 = (s16)expected_state_08_wide;
    int result = 0;

    if (state->event == 0x1E) {
        switch (state->event_alternate) {
        case 0x23:
            switch (state->value_26) {
            case 1:
            case 3:
                switch (state->value_20) {
                case 0:
                case 2:
                    result = 1;
                    break;
                default:
                    break;
                }
                break;
            default:
                break;
            }
            break;
        case 0x24:
        case 0x25:
            if (state->event_alternate != expected_state_08) {
                result = 1;
            }
            break;
        default:
            break;
        }
    }

    if (state->event != expected_state_06) {
        if (expected_state_06 == 0x10 || expected_state_06 == 0x17) {
            if (state->event != 0x18) {
                result = 1;
            }
        } else {
            result = 1;
        }
    }

    if ((((IndexedEntry *)HOST(state->records))[entry_index].flags_08 & 0x04000000) != 0) {
        int valid;

        switch (expected_state_06) {
        case 4:
        case 5:
        case 8:
        case 9:
        case 10:
            valid = 1;
            break;
        default:
            valid = 0;
            break;
        }

        if (valid == 0) {
            result = 1;
        }
    }

    if ((((IndexedEntry *)HOST(state->records))[entry_index].flags_08 & 0x01000000) != 0 &&
        (state->flags_EC & 0x00020000) != 0) {
        result = 1;
    }

    return result;
}

/* --- 0x8001BBF8: reject actor states 0x10, 0x17 and 0x1D --- */

/* Returns 0 when the actor state halfword +0x10 is 0x10, 0x17 or 0x1D, else 1. */
/*
 * battle_actor_state_not_10_17_1d: reject actor states 0x10, 0x17 and 0x1D.
 *
 * Game: reads the s16 at state +0x10.
 * In: the object.
 * Out: 0 for those, else 1.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_actor_state_not_10_17_1d(Outer *obj) {
    s16 state = ((Inner *)TASK_SLOT0(obj))->state->state_10;

    switch (state) {
    case 0x10:
    case 0x17:
    case 0x1d:
        return 0;
    default:
        return 1;
    }
}

/* --- 0x8001BC38: test an actor's animation group against six ids --- */

/* Returns 1 when the actor animation group (battle_action_id_range_group of state +0x02) is
   0x8D, 0x95, 0x97, 0x99, 0x9D or 0xEE, else 0. */
/*
 * battle_actor_animation_in_six_groups: test an actor's animation group against six ids.
 *
 * Game: maps the animation id through battle_action_id_range_group; true for 0x8D, 0x95, 0x97,
 *   0x99, 0x9D and 0xEE.
 * In: the object.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_actor_animation_in_six_groups(SkiesTask *obj) {
    s16 state = ((s16 (*)(int))battle_action_id_range_group)(((BattleActorAnimationInSixGroupsInner *)TASK_SLOT0(obj))->state->state_2);

    switch (state) {
    case 0x8d:
    case 0x95:
    case 0x97:
    case 0x99:
    case 0x9d:
    case 0xee:
        return 1;
    default:
        return 0;
    }
}

/* --- 0x8001BCC8: test whether a battle character is the acting one --- */

#define OBJECT_INNER(object) \
    ((BattleCharacterIsActingInner *)((SkiesTask *)(object))->slots[0])

#define INNER_STATE(inner) \
    ((BattleState *)BATTLE_OBJECT_STATE(inner))

#define STATE_FLAGS_F0(state) \
    (*(u32 *)((u8 *)(state) + 0xF0))

/*
 * Departure from the decomp: the task's slot 0 is at host +0x28 (task.h), where the decomp reads
 * retail +0x24, and the battle object's state is the host pointer at +0x50
 * (battle_object.h), where the decomp reads retail +0x4C.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * In camera mode 7 (current_battle_phase), finds the battle character whose state index is
 * `value` (or index 0) and returns 1 unless its state has flag 0x8000 (+0xF0);
 * otherwise, or then, returns whether the acting character (battle_selection_pair_resolved) is
 * `value`.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline BattleCharacterIsActingObject *find_object(int value_wide) {
    s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 index;

    for (index = 0; index < 14; index++) {
        BattleCharacterIsActingObject *object = (BattleCharacterIsActingObject *)battle_character_tasks[index];

        if (object != 0 && INNER_STATE(OBJECT_INNER(object))->slot == value) {
            return (BattleCharacterIsActingObject *)battle_character_tasks[index];
        }
    }

    return 0;
}

int battle_character_is_acting(int value_wide) {
    s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    int result = 0;
    int valid;
    s16 second;
    s16 first;

    if (current_battle_phase == 7) {
        BattleCharacterIsActingObject *object = find_object((s8)value);

        object = object != 0 ? object : find_object(0);

        if ((STATE_FLAGS_F0(INNER_STATE(OBJECT_INNER(object))) & 0x00008000) == 0) {
            valid = 1;
        } else {
            goto query;
        }
    } else {
query:
        battle_selection_pair_resolved(&first, &second);
        if (first == value) {
            valid = 1;
        } else {
            valid = 0;
        }
    }

    if (valid != 0) {
        result = 1;
    }

    return result;
}

/* --- 0x8001BE2C: start a battle character's queued action --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout (battle_object.h), so its
 * owner task slot (+0x1DC) is a guest address, compared with 0 (a host pointer
 * there would be read at +0x1E0); the state is the battle object's host pointer at
 * +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the queued input has a record (battle_actor_find_record_with_callback), ends the current pose
 * (battle_character_history_push when the state has an owner task, marking battle_slots) and picks
 * the next: in mode 4 pose 0x32, or 0x38 when the last queued step is 0x11, and
 * moves the target character (or character 0) into pose 0x37 unless it is already
 * in 0x34/0x35; otherwise pose 0x33. It then makes the input the mode, sets flag
 * 0x00200000, resets the timers, makes the record current and restarts the motion
 * (battle_character_restart_looping_motion).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline SkiesTask *find_root(int id_wide)
{
    s8 id = (s8)id_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 index;

    for (index = 0; index < 14; index++) {
        SkiesTask *candidate = ((SkiesTask * *)&battle_character_tasks)[index];

        if (candidate != 0 && ((BattleCharacterStartQueuedActionInner *)TASK_SLOT0(candidate))->state->id == id) {
            return ((SkiesTask * *)&battle_character_tasks)[index];
        }
    }
    return 0;
}

static inline SkiesTask *find_root_or_default(int id_wide)
{
    s8 id = (s8)id_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *selected = find_root(id);

    return selected != 0 ? selected : find_root(0);
}

static inline void validate_selected_state(BattleCharacterStartQueuedActionState *state)
{
    if (state->value_20 >= 0x36 || state->value_20 < 0x34) {
        state->value_20 = 0x36;
        if (state->handle_1DC != 0) {
            battle_character_history_push(state, (s8)state->value_20);
            battle_slots[(s8)state->id].ready = 1;
        }
        state->value_20 = 0x37;
        state->flags_50 |= 0x00100000u;
    }
}

void battle_character_start_queued_action(SkiesTask *root)
{
    SkiesTask *selected;
    s8 player;
    BattleCharacterStartQueuedActionInner *inner = ((BattleCharacterStartQueuedActionInner *)TASK_SLOT0(root));
    BattleCharacterStartQueuedActionState *state = inner->state;
    s8 index;
    s16 result = ((s16 (*)(BattleCharacterStartQueuedActionInner *, s16, int, int))battle_actor_find_record_with_callback)(inner, state->input, 0, 0);

    if (result >= 0) {
        switch (state->mode) {
        case 4: {
            s8 value;

            for (index = 0; index < 10; index++) {
                value = state->sequence[index + 1];
                if (value < 0) {
                    if (index != 0) {
                        value = state->sequence[index];
                    } else {
                        value = -1;
                    }
                    goto value_ready;
                }
            }
            value = state->sequence[index];

value_ready:
            if (value != 0x11) {
                if (state->handle_1DC != 0) {
                    battle_character_history_push(state, (s8)state->value_20);
                    battle_slots[(s8)state->id].ready = 1;
                }
                state->value_20 = 0x32;
            } else {
                state->value_20 = 0x38;
            }

            player = ((BattleCharacterStartQueuedActionInner *)TASK_SLOT0(root))->state->player;
            selected = find_root_or_default(player);
            validate_selected_state(((BattleCharacterStartQueuedActionInner *)TASK_SLOT0(selected))->state);
            break;
        }
        default:
            if (state->handle_1DC != 0) {
                battle_character_history_push(state, (s8)state->value_20);
                battle_slots[(s8)state->id].ready = 1;
            }
            state->value_20 = 0x33;
            break;
        }

        state->value_1C = state->mode;
        state->mode = state->input;
        state->flags_50 |= 0x00200000u;
        state->value_12 = 0;
        state->value_E8 = state->value_E4;
        state->value_E4 = result;
        state->field_134 = 0;
        state->flags_EC &= 0x7FFFFFFFu;
        /* skies: a reaction cut off here (its handler, battle_party_character_task, no longer runs)
         * would leave the character busy for good, and battle_actor_may_start_action would refuse all
         * it is asked for: a turn that ended while another fighter still dodged a chance blow froze the
         * battle at that fighter's next action (Kiri-orochi's mist shades, 2026-12-28). */
        state->flags_F0 &= ~0x80000u;
        battle_character_restart_looping_motion(root);
    }
}

/* --- 0x8001C12C: which side has battle characters left --- */

/*
 * Departure from the decomp: the battle object is the host battle object (battle_object.h): its handle word
 * (+0x10) is a guest address in the retail model reference, a host registry node
 * (BattleResourceNode, battle_resource.h) whose name (retail +0x0C) is at host
 * +0x10; the state is the host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Counts the first 12 battle characters not in state 0xE (+0x06) by whether their
 * model name has a class (battle_name_classify_six_pairs): returns 1 when none without a class
 * remains, 0 when both kinds remain, else 2.
 */

int battle_side_with_characters_left(void) {
    BattleState *data;
    s8 index;
    s8 negative_count = 0;
    s8 nonnegative_count = 0;

    for (index = 0; index < 12; index++) {
        SkiesTask *object = ((SkiesTask * *)&battle_character_tasks)[index];

        if (object != 0) {
            BattleObject *inner = ((BattleObject *)TASK_SLOT0(object));
            data = inner->state;

            if (battle_name_classify_six_pairs(((BattleResourceNode *)HOST(inner->ref.resource_node))->name_10) < 0) {
                if (data->event != 0xE) {
                    negative_count++;
                }
            } else if (data->event != 0xE) {
                nonnegative_count++;
            }
        }
    }

    if (negative_count == 0) {
        return 1;
    }

    if (nonnegative_count != 0) {
        return 0;
    }

    return 2;
}

/* --- 0x8001C1F0: test an actor's state against a mode's conditions --- */

/*
 * battle_actor_state_allows_mode: test an actor's state against a mode's conditions.
 *
 * Game: modes 9 and 10 need both status masks; 11 and 0x20 also only states 4, 5 and 8; others as
 *   the decompiled source.
 * In: as the decompiled source.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_actor_state_allows_mode(SkiesTask *obj) {
    BattleActorStateAllowsModeState *state = ((BattleActorStateAllowsModeInner *)TASK_SLOT0(obj))->state_4C;
    s16 mode = state->mode_06;

    switch (mode) {
    default:
        if ((state->flags_f0 & 0x4u) != 0) {
            if (((int (*)(int, u32))battle_slot_status_bits)(state->index_00, 4) != 0) {
                if (((int (*)(int, u32))battle_slot_status_bits)(state->index_00, 0x800000u) != 0) {
                    return 1;
                }
            }
        }

        return 0;
    case 9:
    case 10:
        if (((int (*)(int, u32))battle_slot_status_bits)(state->index_00, 4) != 0) {
            if (((int (*)(int, u32))battle_slot_status_bits)(state->index_00, 0x800000u) != 0) {
                return 1;
            }
        }

        return 0;
    case 11:
    case 0x20:
        if (((int (*)(int, u32))battle_slot_status_bits)(state->index_00, 4) == 0) {
            goto call_failed;
        }

        if (((int (*)(int, u32))battle_slot_status_bits)(state->index_00, 0x800000u) == 0) {
            goto call_failed;
        }

        switch (state->state_4A) {
        case 4:
        case 5:
        case 8:
            return 1;
        default:
            return 0;
        }

call_failed:
        return 0;
    }
}

/* --- 0x8001C31C: clear an actor's pending action request bits --- */

/* Clears the actor's pending action request bits (+0xEC 0x60, +0xF0
   0x04000000) and the request word +0xF4. */
/*
 * battle_actor_clear_pending_action_bits: clear an actor's pending action request bits.
 *
 * Game: clears +0xEC bits 0x60 and +0xF0 bit 0x04000000 and zeroes +0xF4.
 * In: the object.
 * Out: none.
 * Side effects: writes the state.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void battle_actor_clear_pending_action_bits(SkiesTask *obj) {
    u32 zero = 0;
    FlagBlock *flags = ((BattleActorClearPendingActionBitsInner *)TASK_SLOT0(obj))->flags;
    flags->flags_ec &= ~0x60u;
    flags->flags_f0 &= ~0x04000000u;
    flags->flags_f4 = zero;
}

/* --- 0x8001C348: derives request bits from the actor request word +0xF4 --- */

/* Derives request bits from the actor request word +0xF4: bit 31 (cleared
   when battle_actor_state_allows_mode accepts) drives +0xEC 0x40; bit 30 drives +0xEC 0x20 for
   modes 4, 5 and 8. */
void battle_actor_derive_request_bits(SkiesTask *obj) {
    BattleActorDeriveRequestBitsFlagBlock *flags = ((BattleActorDeriveRequestBitsInner *)TASK_SLOT0(obj))->flags;

    if (battle_actor_state_allows_mode(obj) != 0) {
        flags->flags_f4 &= 0x7FFFFFFFu;
    }

    if (flags->flags_f4 & 0x80000000u) {
        flags->flags_ec |= 0x40;
    } else {
        flags->flags_ec &= ~0x40u;
    }

    if (flags->flags_f4 & 0x40000000u) {
        s16 mode = flags->mode;

        switch (mode) {
        case 4:
        case 5:
        case 8:
            flags->flags_ec |= 0x20;
            break;
        default:
            flags->flags_ec &= ~0x20u;
            break;
        }
    } else {
        flags->flags_ec &= ~0x20u;
    }
}

/* --- 0x8001C410: set a battle object's mode from its first type-0 record --- */

/*
 * Departure from the decomp: the battle object is the host battle object
 * (battle_object.h): its handle word (+0x10) is a guest address in the retail model
 * reference, a host registry node (BattleResourceNode, battle_resource.h) whose
 * resource entry table (retail +0x30) is at host +0x38. The table keeps retail
 * layout (BattleResourceEntry): entry 0's payload, the .std records, is a guest
 * address.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Finds the first record of type 0 in the object's .std records (stopping at type
 * 3; retail then indexes record -1) and, when it has flag 0x40000, sets the
 * object's mode byte (+0x44) to 4.
 */

/* The registry node's resource entry table: entry 0 (kind 1) holds the .std records. */

static inline s16 battle_object_set_mode_from_record_find_index(BattleObjectSetModeFromRecordEntry *entry) {
    s16 index = 0;

    for (;;) {
        s16 type = entry->type;

        if (type == 3) {
            break;
        }

        if (type == 0) {
            return index;
        }

        entry++;
        index++;
    }

    return -1;
}

void battle_object_set_mode_from_record(SkiesTask *obj) {
    BattleObjectSetModeFromRecordLevel1 *level1 = ((BattleObjectSetModeFromRecordLevel1 *)TASK_SLOT0(obj));
    BattleObjectSetModeFromRecordLevel2 *level2 = HOST(level1->level2);
    BattleObjectSetModeFromRecordLevel3 *level3 = level2->table_38;
    BattleObjectSetModeFromRecordEntry *first = HOST(level3->payload_0C);
    s16 index = battle_object_set_mode_from_record_find_index(first);
    u32 flags = first[index].flags;

    if ((flags & 0x40000) != 0) {
        level1->state44 = 4;
    }
}

/* --- 0x8001C474: actor reaction to a hit --- */

/*
 * Departure from the decomp: the battle globals
 * battle_state keep their retail layout (src/game/include/battle_globals.h). The decomp reads
 * them as a `void *` table, so indexes 3, 4 and 0x60 meant retail +0x0C, +0x10 and
 * +0x180 but read host +0x18/+0x20/+0x300; they are 32-bit guest addresses (guest.h) of
 * the damage.std and common.std entry tables and the damage.std match tree, read as a
 * GuestPtr table at the same indexes and converted with HOST() for the match calls. The
 * battle object's first 0x4C bytes keep the retail model reference and the battle state
 * keeps retail layout (decision 0010): the model node at object +0x10 and the state's
 * match list at +0x298 are guest addresses too; the state pointer is at host +0x50. The
 * model node is the host BattleResourceNode (battle_resource.h): its name (retail
 * +0x0C) is at host +0x10 and its resource table (retail +0x30) at host +0x38.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * For a hittable actor, plays the hit reaction (0x1E, 0x26) from the model's table when
 * it has one (battle_match_list_predicate), else from the common.std table, and notes whether its
 * partner is in a holding mode. Unless held (flag 0x2000) or so paired, a guarding actor
 * replays the reaction; otherwise the actor's mode reaction runs from the damage.std
 * table and tree (battle_match_dispatch_resource_tables), falling back to mode 0x20.
 */

/* battle_state as 32-bit words: [3] retail +0x0C, [4] +0x10, [0x60] +0x180. */

static inline BattleActorReactToHitObj *find_player(BattleState *actor) {
    s8 player = actor->reaction_waits_for;
    s8 i;

    for (i = 0; i < 14; i++) {
        BattleActorReactToHitObj *entry = ((BattleActorReactToHitObj * *)&battle_character_tasks)[i];

        if (entry != 0 && (s8)entry->state->state->slot_unsigned == player) {
            return ((BattleActorReactToHitObj * *)&battle_character_tasks)[i];
        }
    }

    return 0;
}

void battle_actor_react_to_hit(BattleActorReactToHitObj *obj) {
    BattleState *actor;
    s32 should_clear;

    should_clear = 0;
    actor = obj->state->state;

    if (battle_slot_status_bits(actor->slot_unsigned, 0x10) != 0) {
        void *path = ((BattleActorReactToHitPath *)HOST(obj->state->ref.resource_node))->path;

        if (battle_match_list_predicate(path, 0x1E, 0x26, -1, -1, 0, HOST(actor->list_298)) != 0) {
            battle_match_dispatch_with_selectors(obj, 0x1E, 0x26, path, 0, 1);
        } else {
            battle_match_dispatch_with_selectors(obj, 0x1E, 0x26, HOST(battle_state.common_entries), 0, 1);
        }

        {
            BattleActorReactToHitObj *found = find_player(actor);

            if (found != 0) {
                s16 mode = actor->value_4A;

                switch (mode) {
                case 4:
                case 5:
                case 9:
                case 10:
                    should_clear = 1;
                    break;
                }
            }
        }
    }

    if ((actor->flags_EC & 0x2000) != 0 || should_clear != 0) {
        actor->flags_EC &= ~0x2000u;
        return;
    }

    if ((actor->flags_F0 & 0x04000000u) == 0 && actor->value_204 != 0 &&
        (actor->flags_F4 & 0x04000000u) != 0) {
        battle_match_dispatch_with_selectors(obj, 0x1E, 0x26, HOST(battle_state.common_entries), 0, 1);
        return;
    }

    actor->flags_EC |= 0x800;
    if ((s16)battle_match_dispatch_resource_tables(obj, actor->value_4A, actor->value_4C, HOST(battle_state.damage_entries), HOST(battle_state.damage_match_tree)) == 0) {
        actor->flags_EC |= 0x1000;
        battle_match_dispatch_resource_tables(obj, 0x20, actor->value_4C, HOST(battle_state.damage_entries), HOST(battle_state.damage_match_tree));
        actor->flags_EC &= ~0x1000u;
    }
    actor->flags_EC &= ~0x800u;
}

/* --- 0x8001C6CC: build a battle character's action archive name --- */

/*
 * Departure from the decomp: the battle object is the host battle object (battle_object.h): its
 * handle word (+0x10) is a guest address in the retail model reference, a host
 * registry node (BattleResourceNode, battle_resource.h) whose name (retail +0x0C)
 * is at host +0x10; the state is the host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Writes the archive name for an action kind: "D%02d%03d00.MLK" for kind 0x18,
 * "PCWIN.MLK" for 0x1A..0x1C, else "%c%02d%03d%02X.MLK" with 'D' for a character
 * whose model name has a class (else 'F'), the kind, the variant (at least 0) and
 * the state's id mapped by battle_action_id_range_group.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_character_action_archive_name(BattleCharacterActionArchiveNameObject *object, int kind_wide, int variant_wide, char *name)
{
    s16 kind = (s16)kind_wide; s16 variant = (s16)variant_wide; /* skies: narrowed on entry, as on PowerPC */
    char letter;
    s16 *record;
    s16 clamped;

    letter = 'D';
    if (battle_name_classify_six_pairs(((BattleResourceNode *)HOST(object->header_24->name_10))->name_10) < 0) {
        letter = 'F';
    }
    record = object->header_24->record_4C;
    switch (kind) {
    case 0x18:
        fn_8025CB24(name, "D%02d%03d00.MLK", kind, variant);
        break;
    case 0x1A:
    case 0x1B:
    case 0x1C:
        fn_8025F120(name, "PCWIN.MLK");
        break;
    default:
        clamped = variant;
        if (clamped < 0) {
            clamped = 0;
        }
        fn_8025CB24(name, "%c%02d%03d%02X.MLK", letter, kind, clamped,
                    battle_action_id_range_group(record[1]));
        break;
    }
}

/* --- 0x8001C7B8: formats the object's .MLK name (battle_character_action_archive_name) and checks "/BEFF/" + name via battle_path_join_and_validate --- */

/*
 * battle_character_action_archive_exists: whether a character's action archive is on the disc.
 *
 * Game: formats the object's .MLK name (battle_character_action_archive_name) and asks whether
 *   "/BEFF/" + name exists; battle_action_collect_candidates loads the archive only when it does.
 * In: the object and the two action selectors, as battle_character_action_archive_name takes them.
 * Out: battle_path_join_and_validate's result: nonzero when the archive exists.
 * Side effects: none beyond the lookup.
 * Confirmed: retail leaves file_exists_on_disc's result in r3 through both functions, and
 *   battle_action_collect_candidates reads it as this function's return value. The copy was
 *   declared void and returned it only while the host compiler left x0 alone; it returns it
 *   outright since the function trace build (the development notes, "Host runtime and
 *   aurora"; 2026-11-16).
 */
int battle_character_action_archive_exists(void* first, void* second, void* third) {
    unsigned int value[4];
    ((void (*)(void *, void *, void *, void *))battle_character_action_archive_name)(first, second, third, value);
    /* battle_action_archive_directory: "/BEFF/" */
    return battle_path_join_and_validate(&battle_action_archive_directory, value);
}

/* --- 0x8001C7E8: validate an actor's route and apply the result flag --- */

/*
 * battle_actor_route_result_flags: validate an actor's route and apply the result flag.
 *
 * Game: checks the route selector and coordinate pair, rejects the masked state and picks the
 *   result by global mode or player type.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: writes the state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_actor_route_result_flags(SkiesTask* owner) {
    u32 flags = 0;
    BattleActorRouteResultFlagsState* state = ((BattleActorRouteResultFlagsInner *)TASK_SLOT0(owner))->state_4C;
    int valid;
    s16 first;
    s16 second;

    if ((state->flags_EC & 0x8000u) != 0) {
        first = state->coordinate_14;
        second = state->coordinate_16;
    } else {
        first = state->coordinate_06;
        second = state->coordinate_08;
    }

    switch (state->selector_20C) {
    case 0x1D:
        if (battle_route_key_classify(0x1D, state->value_20E) != 0) {
            valid = 1;
            break;
        }
        goto compare_first;
    default:
    compare_first:
        if (first != 0x18) {
            valid = 0;
            break;
        }

        {
            int first_result = ((int (*)(void *, int, int))battle_character_action_motion_id)(owner, 21, -1);
            int second_result = ((int (*)(void *, int, int))battle_character_action_motion_id)(owner, first, second);

            if ((s16)first_result == (s16)second_result) {
                valid = 1;
            } else {
                valid = 0;
            }
        }
        break;
    }

    if (valid == 0) {
        return 1;
    }

    switch (((BattleActorRouteResultFlagsInner *)TASK_SLOT0(owner))->state_4C->selector_10) {
    case 0x10:
    case 0x17:
    case 0x1D:
        valid = 0;
        break;
    default:
        valid = 1;
        break;
    }

    if (valid == 0) {
        return 1;
    }

    if (((int (*)(int, u32))battle_slot_status_bits)((u8)state->value_00, 0x200) != 0) {
        return 0;
    }

    if ((((BattleActorRouteResultFlagsInner *)TASK_SLOT0(owner))->state_4C->flags_EC & 0x8000u) != 0) {
        second = ((BattleActorRouteResultFlagsInner *)TASK_SLOT0(owner))->state_4C->coordinate_14;
        first = ((BattleActorRouteResultFlagsInner *)TASK_SLOT0(owner))->state_4C->coordinate_16;
    } else {
        second = ((BattleActorRouteResultFlagsInner *)TASK_SLOT0(owner))->state_4C->coordinate_06;
        first = ((BattleActorRouteResultFlagsInner *)TASK_SLOT0(owner))->state_4C->coordinate_08;
    }

    switch (((BattleActorRouteResultFlagsInner *)TASK_SLOT0(owner))->state_4C->selector_20C) {
    case 0x1D:
        if (battle_route_key_classify(0x1D, ((BattleActorRouteResultFlagsInner *)TASK_SLOT0(owner))->state_4C->value_20E) != 0) {
            valid = 1;
            break;
        }
        goto compare_second;
    default:
    compare_second:
        if (second != 0x18) {
            valid = 0;
            break;
        }

        {
            int first_result = ((int (*)(void *, int, int))battle_character_action_motion_id)(owner, 21, -1);
            int second_result = ((int (*)(void *, int, int))battle_character_action_motion_id)(owner, second, first);

            if ((s16)first_result == (s16)second_result) {
                valid = 1;
            } else {
                valid = 0;
            }
        }
        break;
    }

    if (valid != 0) {
        goto global_check;
    }
    valid = 0;
    goto final_checks;

global_check:
    if ((*(SkiesTask* *)&battle_debug_root) != 0) {
        if ((((BattleActorRouteResultFlagsGlobalState *)TASK_SLOT0(*(SkiesTask* *)&battle_debug_root))->flags_3C & 0x40000u) != 0) {
            valid = 1;
        } else {
            goto invalid_result;
        }
    } else {
        switch ((u8)battle_move_targeting_code(((BattleActorRouteResultFlagsInner *)TASK_SLOT0(owner))->state_4C->value_00)) {
        case 2:
        case 4:
        case 6:
            valid = 1;
            break;
        default:
        invalid_result:
            valid = 0;
            break;
        }
    }

final_checks:
    if (valid != 0) {
        if ((s8)battle_object_collect_responders(owner, &flags) == 1) {
            return 0;
        }
    } else {
        battle_object_response_flags(owner, &flags);
        if ((flags & 0x20000000u) != 0) {
            return 0;
        }
    }

    return 1;
}

/* --- 0x8001CAA8: actor route dispatch and interaction gating --- */

/*
 * Departure from the decomp: the battle globals battle_state keep their retail layout
 * (src/game/include/battle_globals.h). The decomp reads them as a `void *` table, so indexes 4
 * and 0x61 meant retail +0x10 and +0x184 but read host +0x20/+0x308; they are 32-bit
 * guest addresses (guest.h) of the common.std entry table and its match tree, read as a
 * GuestPtr table at the same indexes and converted with HOST(). The table was passed to
 * battle_match_dispatch_list_nodes through an int, which cannot carry a host pointer; battle_match_dispatch_list_nodes takes
 * pointers (its override). The battle object's first 0x4C bytes keep the retail model
 * reference and the battle state keeps retail layout (decision 0010): the model node at
 * object +0x10 and the state's match list at +0x298 are guest addresses too; the state
 * pointer is at host +0x50. The node's table is read as the pointer it is, not
 * truncated to an s32. The model node is the host BattleResourceNode
 * (battle_resource.h): its name (retail +0x0C) is at host +0x10 and its resource table
 * (retail +0x30) at host +0x38.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Type 2 clears pending flag 0x08000000 and returns; types 2/7 and type 30 subtypes
 * 35..37 skip the dispatch. Otherwise runs either the special route (30, 42) on the
 * common.std table and tree or the current route on the model's table and the state's
 * list (then battle_field_transition_start). Flag 0x00100000 and types 6/12/13 stop there. The coordinate
 * predicate and a global flag gate battle_command_source_classify/battle_actor_start_follow_up_route and flag 0x00020000; the
 * other path checks battle_object_response_flags/battle_slot_status_code and the selector exclusions, then starts
 * battle_work_task_create_derived when battle_match_table_count finds records in the common.std table, setting flag
 * 0x00080000.
 */

/* battle_state as 32-bit words: [4] retail +0x10, [0x61] +0x184. */

static inline int coordinate_match(BattleActorRouteDispatchOwner *owner)
{
    BattleActorRouteDispatchState *current;
    s16 first;
    s16 second;
    int valid;
    current = owner->inner_24->state_4C;
    if ((current->flags_EC & 0x8000u) != 0) {
        first = current->coordinate_14;
        second = current->coordinate_16;
    } else {
        first = current->coordinate_06;
        second = current->coordinate_08;
    }

    switch (current->selector_20C) {
    case 0x1D:
        if (battle_route_key_classify(0x1D, current->value_20E) != 0) {
            valid = 1;
            break;
        }
        goto compare_first;
    default:
    compare_first:
        if (first != 0x18) {
            valid = 0;
            break;
        }

        {
            s32 first_result = battle_character_action_motion_id(owner, 21, -1);
            s32 second_result = battle_character_action_motion_id(owner, first, second);

            if ((s16)first_result == (s16)second_result) {
                valid = 1;
            } else {
                valid = 0;
            }
        }
        break;
    }

    return valid;
}

void battle_actor_route_dispatch(BattleActorRouteDispatchOwner *owner)
{
    u32 flags = 0;
    BattleActorRouteDispatchState *state = owner->inner_24->state_4C;
    int valid;
    s32 first;
    s32 second;

    if (state->coordinate_06 == 2) {
        if ((state->flags_50 & 0x08000000u) != 0) {
            state->flags_50 &= ~0x08000000u;
            return;
        }
    }

    switch (state->coordinate_06) {
    case 2:
    case 7:
        return;
    case 30:
        switch (state->coordinate_08) {
        case 35:
        case 36:
        case 37:
            return;
        default:
            break;
        }
        break;
    default:
        break;
    }

    if (battle_actor_state_allows_mode(owner) != 0) {
        battle_match_dispatch_list_nodes(owner, 30, 42, HOST(battle_state.common_entries), HOST(battle_state.common_match_tree));
    } else {
        battle_match_dispatch_list_nodes(owner, state->coordinate_06, state->coordinate_08,
                    ((BattleResourceNode *)HOST(owner->inner_24->field_10))->table_38, HOST(state->field_298));
        battle_field_transition_start(owner);
    }

    if ((state->flags_EC & 0x00100000u) != 0) {
        return;
    }

    switch (state->coordinate_06) {
    case 12:
    case 6:
    case 13:
        return;
    }

    battle_match_dispatch_list_nodes(owner, state->coordinate_06, state->coordinate_08, HOST(battle_state.common_entries),
                HOST(battle_state.common_match_tree));

    valid = coordinate_match(owner);

    if (valid != 0) {
        goto global_check;
    }
    valid = 0;
    goto first_final;

global_check:
    if ((*(SkiesTask * *)&battle_debug_root) != 0) {
        if ((((BattleActorRouteResultFlagsGlobalState *)TASK_SLOT0(*(SkiesTask * *)&battle_debug_root))->flags_3C & 0x40000u) != 0) {
            valid = 1;
        } else {
            goto invalid_global;
        }
    } else {
        switch ((u8)battle_move_targeting_code(owner->inner_24->state_4C->value_00)) {
        case 2:
        case 4:
        case 6:
            valid = 1;
            break;
        default:
        invalid_global:
            valid = 0;
            break;
        }
    }

first_final:
    if (valid != 0) {
        battle_command_source_classify(owner);
        battle_actor_start_follow_up_route(owner);
        state->flags_50 |= 0x00020000u;
        return;
    }

    state->flags_50 &= ~0x00020000u;

    if ((owner->inner_24->state_4C->flags_EC & 0x8000u) != 0) {
        first = owner->inner_24->state_4C->coordinate_14;
        second = owner->inner_24->state_4C->coordinate_16;
    } else {
        first = owner->inner_24->state_4C->coordinate_06;
        second = owner->inner_24->state_4C->coordinate_08;
    }

    flags = 0;
    if (battle_command_source_classify(owner) != 0) {
        battle_object_response_flags(owner, &flags);
    }

    if (battle_slot_status_code(flags, state) != 0) {
        switch (owner->inner_24->state_4C->selector_10) {
        case 0x17:
        case 0x10:
        case 0x1D:
            valid = 0;
            break;
        default:
            valid = 1;
            break;
        }

        if (valid != 0) {
            goto second_check;
        }
        valid = 0;
        goto second_result;

    second_check:
        valid = coordinate_match(owner);

    second_result:
        if (valid != 0) {
            return;
        }
    }

    if ((s16)battle_match_table_count(HOST(battle_state.common_entries), first, second, -1, -1) == 0) {
        return;
    }
    battle_work_task_create_derived(owner);
    state->flags_EC |= 0x00080000u;
    return;
}

/* --- 0x8001CED0: start an actor's follow-up route when its records allow it --- */

/*
 * Departure from the decomp: the battle globals battle_state keep their retail layout
 * (src/game/include/battle_globals.h). The decomp reads them as a `void *` table, so index 4
 * meant retail +0x10 but read host +0x20; it is the 32-bit guest address (guest.h) of
 * the common.std entry table, read as a GuestPtr table at the same index and converted
 * with HOST() for battle_match_table_count. The battle object (slot 0, task.h) and its state pointer
 * at host +0x50 (decision 0010) are where the decomp's views put them; this unit does
 * not read the guest-address slots the views declare as pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Gets the interaction mode and flags (battle_object_collect_responders). When battle_slot_status_code accepts them and
 * the coordinate predicate holds for an eligible selector, starts battle_work_task_create with the
 * coordinates and mode if the common.std table has records for them, clearing flag
 * 0x8000. Otherwise starts battle_work_task_create_derived when the table has records for the coordinates,
 * setting flag 0x80000.
 */

/* battle_state as 32-bit words: [4] is retail +0x10. */

static inline int battle_actor_start_follow_up_route_coordinate_match(SkiesTask *owner) {
    BattleActorStartFollowUpRouteState *current;
    s16 first;
    s16 second;
    int valid;
    current = ((BattleActorStartFollowUpRouteInner *)TASK_SLOT0(owner))->state_4C;
    if ((current->flags_EC & 0x8000u) != 0) {
        first = current->coordinate_14;
        second = current->coordinate_16;
    } else {
        first = current->coordinate_06;
        second = current->coordinate_08;
    }

    switch (current->selector_20C) {
    case 0x1D:
        if (battle_route_key_classify(0x1D, current->value_20E) != 0) {
            valid = 1;
            break;
        }
        goto compare_first;
    default:
    compare_first:
        if (first != 0x18) {
            valid = 0;
            break;
        }

        {
            s32 first_result = battle_character_action_motion_id(owner, 21, -1);
            s32 second_result = battle_character_action_motion_id(owner, first, second);

            if ((s16)first_result == (s16)second_result) {
                valid = 1;
            } else {
                valid = 0;
            }
        }
        break;
    }

    return valid;
}

/* Retail passes sign-extended coordinates and the mode in full registers. */
static inline int eligible(SkiesTask *owner) {
    switch (((BattleActorStartFollowUpRouteInner *)TASK_SLOT0(owner))->state_4C->selector_10) {
    case 0x10:
    case 0x17:
    case 0x1D:
        return 0;
    default:
        return 1;
    }
}
void battle_actor_start_follow_up_route(SkiesTask *owner) {
    u32 flags = 0;
    BattleActorStartFollowUpRouteState *state = ((BattleActorStartFollowUpRouteInner *)TASK_SLOT0(owner))->state_4C;
    s8 mode = battle_object_collect_responders(owner, &flags);
    int valid;
    s32 first, second;
    if (!eligible(owner))
        flags &= ~0x20000000u;
    if (mode == 2)
        mode = 1;
    if (battle_slot_status_code(flags, state)) {
        if (eligible(owner))
            goto coordinate_check;
        valid = 0;
        goto coordinate_result;
    coordinate_check:
        valid = battle_actor_start_follow_up_route_coordinate_match(owner);
    coordinate_result:
        if (valid) {
            BattleActorStartFollowUpRouteState *current = ((BattleActorStartFollowUpRouteInner *)TASK_SLOT0(owner))->state_4C;
            if (current->flags_EC & 0x8000u) {
                first = current->coordinate_14;
                second = current->coordinate_16;
            } else {
                first = current->coordinate_06;
                second = current->coordinate_08;
            }
            if ((s16)battle_match_table_count(HOST(battle_state.common_entries), first, second, -1, -1) == 0)
                return;
            battle_work_task_create(owner, first, second, mode);
            state->flags_EC &= ~0x8000u;
            return;
        }
    }
    {
        BattleActorStartFollowUpRouteState *current = ((BattleActorStartFollowUpRouteInner *)TASK_SLOT0(owner))->state_4C;
        if (current->flags_EC & 0x8000u) {
            first = current->coordinate_14;
            second = current->coordinate_16;
        } else {
            first = current->coordinate_06;
            second = current->coordinate_08;
        }
        if ((s16)battle_match_table_count(HOST(battle_state.common_entries), first, second, -1, -1)) {
            battle_work_task_create_derived(owner);
            state->flags_EC |= 0x80000u;
        }
    }
}

/* --- 0x8001D14C: finish a battle character's pending history entry --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout (battle_object.h), so
 * its owner task word (+0x1DC) is a guest address, tested against 0 at its retail
 * offset; the decomp's host pointer read it at +0x1E0.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When flag 0x10 is set: if the character has an owner task, pushes its value
 * (+0x20) into the recent-entry history (battle_character_history_push) and marks its slot record in
 * battle_slots active; then clears flag 0x10 and sets +0x134 to 1. Always clears
 * flag 0x40000.
 */

void battle_character_finish_history_entry(BattleCharacterFinishHistoryEntryEntry *entry)
{
    if ((entry->flags & 0x10) != 0) {
        if (entry->handle != 0) {
            battle_character_history_push(entry, (s8)entry->value);
            battle_slots[entry->index].ready = 1;
        }
        entry->flags &= 0xFFFFFFEFu;
        entry->state = 1;
    }
    entry->flags &= 0xFFFBFFFFu;
}

/* --- 0x8001D1D8: copy an object's position at payload +0x1C --- */

/*
 * battle_object_copy_position_1c: copy an object's position at payload +0x1C.
 *
 * Game: calls battle_vector_copy(payload + 0x1C, destination).
 * In: object, destination.
 * Out: none.
 * Side effects: writes the destination.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_object_copy_position_1c(SkiesTask* object, float *output) {
    battle_vector_copy(((u8 *)TASK_SLOT0(object)) + 0x1C, output);
}

/* --- 0x8001D200: a battle character's last node position --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout (battle_object.h), so its
 * node table (+0x154) is a guest address; the state is the battle object's host
 * pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Rotates the position of the model's last node (the state's node table +0x154,
 * index count - 1) by the object's rotation (battle_point_rotate_degrees) and adds the object's
 * position, into *position.
 */

void battle_character_last_node_position(SkiesTask *object, Vec3f *position)
{
    PositionState *state = ((PositionState *)TASK_SLOT0(object));
    PositionRecord *record =
        &((PositionRecord *)HOST(state->table->records))[state->recordNumber - 1];

    battle_point_rotate_degrees(&record->position, position, state->rotation);
    position->x += state->offset.x;
    position->y += state->offset.y;
    position->z += state->offset.z;
}
