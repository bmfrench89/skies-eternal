/*
 * character_state: battle characters: sides, facing and their records..
 */

#include "battle_setup.h"
#include "battle_object.h"
#include "battle_resource.h"
#include "guest.h"
#include "task.h"
#include "battle_files.h"
#include "battle_globals.h"
#include "battle_slot.h"
#include "battle_command.h"
#include "game_progress.h"

typedef signed char s8;
typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;
typedef signed short s16;
typedef signed int s32;

typedef struct BattleCharacterScaledPositionObject {
    u8 pad_00[0x24];
    BattleObject *middle_24;
} BattleCharacterScaledPositionObject;

typedef struct SelectionBytes {
    s8 primary;
    char pad1[3];
    s8 secondary;
} SelectionBytes;

typedef struct SelectionLeaf {
    char pad0[0x4C];
    SelectionBytes *values;
} SelectionLeaf;

typedef struct SelectionLink {
    char pad0[0x50];
    SkiesTask *branch;
} SelectionLink;

typedef struct BattleGridCollectRectangleActor {
    char pad_00[0x24];
    BattleObject *body_24;
} BattleGridCollectRectangleActor;

typedef struct BattleCharactersOnOppositeSidesResource {
    u8 pad_00[0xC];
    char name_0C[1];
} BattleCharactersOnOppositeSidesResource;

typedef struct BattleCharactersOnOppositeSidesBody {
    u8 pad_00[0x10];
    GuestPtr resource_10;       /* the registry node */
    u8 pad_14[0x28];
    u32 flags_3C;
    u8 pad_40[0xC];
    BattleState *actor_4C;
} BattleCharactersOnOppositeSidesBody;

typedef struct BattleCharactersOnOppositeSidesObject {
    u8 pad_00[0x24];
    BattleCharactersOnOppositeSidesBody *body_24;
} BattleCharactersOnOppositeSidesObject;

typedef struct State {
    char pad0[0x4];
    u8 field4;
} State;

typedef struct Inner {
    char pad0[0x4C];
    State *state;
} Inner;

typedef struct BattleCharacterRecordHistoryValueObj {
    u8 slot;
    char pad01[0x1F];
    s16 value_20;
    char pad22[0x1BA];
    GuestPtr field_1DC;
} BattleCharacterRecordHistoryValueObj;

typedef struct BattleCharacterHistoryPushState {
    u8 pad_00[6];
    s16 kind_06;
    u8 pad_08[0x20];
    s8 slots_28[10];
} BattleCharacterHistoryPushState;

typedef struct MatchResource {
    char pad_00[0x10];
    s16 value_10;
} MatchResource;

typedef struct MatchEntry {
    s16 first_00;
    s16 second_02;
    char pad_04[8];
    unsigned int resource_0C /* guest address: MatchResource * */;
} MatchEntry;

typedef struct MatchState {
    char pad_00[0x4C];
    void *value_4C;
} MatchState;

typedef struct BattleRecordApplyEntry30007MatchResource {
    char pad_00[0x10];
    s16 value_10;
    s16 value_12;
} BattleRecordApplyEntry30007MatchResource;

typedef struct MatchValue {
    char pad_00[0x138];
    s16 field_138;
} MatchValue;

typedef struct BattleRecordApplyEntry30007MatchState {
    char pad_00[0x4C];
    MatchValue *value_4C;
} BattleRecordApplyEntry30007MatchState;

typedef struct BattleObjectCopyRegistryPositionObject BattleObjectCopyRegistryPositionObject;

typedef struct BattleCharacterResolvePartnerSourceState {
    char pad_00[4];
    s8 index_04;
} BattleCharacterResolvePartnerSourceState;

typedef struct BattleCharacterResolvePartnerSourceInner {
    char pad_00[0x4C];
    BattleCharacterResolvePartnerSourceState *state_4C;
} BattleCharacterResolvePartnerSourceInner;

typedef struct BattleCharacterAngleAndScaledVectorObject {
    char pad_00[0x24];
    BattleObject *state_24;
} BattleCharacterAngleAndScaledVectorObject;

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

typedef struct TransformState {
    char pad0[0x1C];
    Vec3f offset;
    u32 rotation[3];
} TransformState;

typedef struct BattleCharacterCopyPositionObject {
    char pad_00[0x24];
    BattleObject *middle_24;
} BattleCharacterCopyPositionObject;

typedef struct BattleCharacterLocalPositionToWorldObject {
    char pad_00[0x24];
    BattleObject *middle_24;
} BattleCharacterLocalPositionToWorldObject;

typedef struct BattleActorMoveFinishedEntry {
    u8 pad_00[8];
    u32 flags_08;
    u8 pad_0C[0xC];
} BattleActorMoveFinishedEntry;

typedef struct BattleActorMoveFinishedState {
    u8 pad_00[6];
    s16 mode_06;
    u8 pad_08[0x48];
    u32 flags_50;
    u8 pad_54[0x1C];
    s32 field_70;
    u8 pad_74[0x68];
    GuestPtr entries_DC;
    u8 pad_E0[4];
    s16 index_E4;
    u8 pad_E6[0xA];
    u32 flags_F0;
    u8 pad_F4[0x10];
    Vec3f velocity_104;
    f32 target_x_110;
    u8 pad_114[4];
    f32 target_z_118;
    u8 pad_11C[0xDC];
    s16 counter_1F8;
} BattleActorMoveFinishedState;

typedef struct BattleActorMoveFinishedOwner {
    u8 pad_00[0x1C];
    Vec3f position_1C;
    u8 pad_28[0x24];
    BattleActorMoveFinishedState *state_4C;
} BattleActorMoveFinishedOwner;

typedef struct BattleObjectStateInSet4581524Object {
    u8 padding_00[6];
    s16 state_06;
} BattleObjectStateInSet4581524Object;

typedef struct BattleActorStartMotionRecord {
    s16 field_00;
    s16 type_02;
    s16 field_04;
    s16 value_06;
    u32 flags_08;
    s16 field_0C;
    s16 field_0E;
    f32 value_10;
    u32 field_14;
} BattleActorStartMotionRecord;

typedef struct BattleActorStartMotionState {
    unsigned char pad_00[0x06];
    s16 type_06;
    unsigned char pad_08[0x5C];
    s16 value_64;
    unsigned char pad_66[0x76];
    GuestPtr records_DC;
    unsigned char pad_E0[0x0C];
    u32 flags_EC;
    u32 flags_F0;
    unsigned char pad_F4[0x110];
    s16 alternate_204;
} BattleActorStartMotionState;

typedef struct BattleActorStartMotionMiddle {
    unsigned char pad_00[0x4C];
    BattleActorStartMotionState *state_4C;
} BattleActorStartMotionMiddle;

typedef struct BattleActorChooseRecordForMotionRecord {
    s16 kind_00;
    s16 type_02;
    u8 pad_04[8];
    s16 value_0C;
    u8 pad_0E[2];
    f32 weight_10;
    u8 pad_14[4];
} BattleActorChooseRecordForMotionRecord;

typedef struct BattleActorChooseRecordForMotionState {
    u8 pad_00[0x5C];
    GuestPtr owner_5C;
    u8 pad_60[4];
    s16 current_64;
    u8 pad_66[0x76];
    GuestPtr records_DC;
    u8 pad_E0[0x10];
    u32 flags_F0;
    u8 pad_F4[0x110];
    s16 override_204;
} BattleActorChooseRecordForMotionState;

typedef struct BattleActorChooseRecordForMotionMiddle {
    u8 pad_00[0x4C];
    BattleActorChooseRecordForMotionState *state_4C;
} BattleActorChooseRecordForMotionMiddle;

typedef struct BattleActorFindTargetPositionRoute {
    u8 pad_00[0x8];
    u32 flags_08;
    u8 pad_0C[0xC];
} BattleActorFindTargetPositionRoute;

typedef struct BattleActorFindTargetPositionState {
    s8 id_00;
    u8 pad_01[0x3];
    s8 target_04;
    u8 pad_05[0x1];
    s16 kind_06;
    u8 pad_08[0x18];
    s16 mode_20;
    u8 pad_22[0x26];
    s8 leader_48;
    u8 pad_49[0x93];
    GuestPtr routes_DC;
    u8 pad_E0[0x4];
    s16 route_E4;
    u8 pad_E6[0xF6];
    u32 field_1DC;
} BattleActorFindTargetPositionState;

typedef struct BattleActorFindTargetPositionInner {
    u8 pad_00[0x1C];
    Vec3f position_1C;
    u8 pad_28[0x24];
    BattleActorFindTargetPositionState *state_4C;
} BattleActorFindTargetPositionInner;

typedef struct BattleActorFindTargetPositionObject {
    u8 pad_00[0x24];
    BattleActorFindTargetPositionInner *inner_24;
} BattleActorFindTargetPositionObject;

typedef struct BattleActorFindOrFreeEntryState {
    s8 id_00;
    u8 pad_01[0x3];
    s8 target_04;
    u8 pad_05[0x1];
    s16 kind_06;
    u8 pad_08[0x40];
    s8 leader_48;
    u8 pad_49[0xAF];
    f32 x_F8;
    u8 pad_FC[0x4];
    f32 z_100;
} BattleActorFindOrFreeEntryState;

typedef struct BattleActorFindOrFreeEntryInner {
    u8 pad_00[0x1C];
    Vec3f position_1C;
    u8 pad_28[0x24];
    BattleActorFindOrFreeEntryState *state_4C;
} BattleActorFindOrFreeEntryInner;

typedef struct BattleActorFindOrFreeEntryRecord {
    u32 flags_00;
    u8 pad_04[0x20];
} BattleActorFindOrFreeEntryRecord;

typedef struct BattleActorFindOrFreeEntryObject {
    u8 pad_00[0x24];
    BattleActorFindOrFreeEntryInner *inner_24;
} BattleActorFindOrFreeEntryObject;

typedef struct SceneNode SceneNode;

typedef struct SceneState SceneState;

typedef struct BattleActorTurnTowardTargetEntry {
    s16 kind_00;
    u8 pad_02[6];
    u32 flags_08;
    u8 pad_0C[0xC];
} BattleActorTurnTowardTargetEntry;

typedef struct BattleActorTurnTowardTargetState {
    u8 pad_00[6];
    s16 mode_06;
    u8 pad_08[0xD4];
    GuestPtr entries_DC;
    u8 pad_E0[4];
    s16 index_E4;
    u8 pad_E6[6];
    u32 flags_EC;
    u32 flags_F0;
    u8 pad_F4[0x10];
    Vec3f step_104;
    Vec3f target_110;
    f32 from_11C;
    f32 to_120;
    f32 rate_124;
    f32 limit_128;
    f32 speed_12C;
    f32 fast_130;
} BattleActorTurnTowardTargetState;

typedef struct BattleActorTurnTowardTargetOwner {
    u8 pad_00[0x1C];
    f32 x_1C;
    u8 pad_20[4];
    f32 z_24;
    u8 pad_28[4];
    s32 heading_2C;
    u8 pad_30[0x1C];
    BattleActorTurnTowardTargetState *state_4C;
} BattleActorTurnTowardTargetOwner;

typedef struct BattleActorFaceOriginRecord {
    s16 kind_00;
    s16 state_02;
    u32 value_04;
    u32 flags_08;
    s16 value_0C;
    char reserved_0E[0xA];
} BattleActorFaceOriginRecord;

typedef struct BattleActorFaceOriginState {
    char reserved_00[0xDC];
    GuestPtr records_DC;
    u32 value_E0;
    s16 index_E4;
} BattleActorFaceOriginState;

typedef struct BattleActorFaceOriginMiddle {
    char reserved_00[0x1C];
    f32 coordinate_1C;
    u32 value_20;
    f32 coordinate_24;
    u32 value_28;
    s32 result_2C;
    char reserved_30[0x1C];
    BattleActorFaceOriginState *state_4C;
} BattleActorFaceOriginMiddle;

typedef struct BattleActorFindRecordEntry {
    s16 id_00;
    s16 kind_02;
    u8 pad_04[0x08];
    s16 sub_0C;
    u8 pad_0E[0x0A];
} BattleActorFindRecordEntry;

typedef struct BattleActorFindRecordTable {
    u8 pad_00[0xDC];
    GuestPtr entries_DC;
} BattleActorFindRecordTable;

typedef struct BattleActorFindRecordObject {
    u8 pad_00[0x4C];
    BattleActorFindRecordTable *table_4C;
} BattleActorFindRecordObject;

typedef struct Record { s16 kind, type, slot, reserved; u32 flags; u32 word0C; float first, second; } Record;

typedef BattleModelRef Header;

typedef BattleState BattleCharacterCreateObjectState;

typedef BattleObject Payload;

typedef SkiesTask Node;

typedef BattleStdCall Descriptor;

typedef BattleStdRecord Input;

typedef struct ParentState { s16 kind, id; } ParentState;

typedef struct {
    char pad0[2];
    s16 kind;
    char pad4[0x14];
} Entry;

typedef struct BattleActorFindRecordWithCallbackRecord {
    s16 kind_00;
    s16 type_02;
    s16 slot_04;
    u8 pad_06[6];
    s16 value_0C;
    u8 pad_0E[0x0A];
} BattleActorFindRecordWithCallbackRecord;

typedef struct BattleActorFindRecordWithCallbackState {
    u8 pad_00[0xDC];
    GuestPtr records_DC;
    GuestPtr resource_E0;
    u8 pad_E4[8];
    u32 flags_EC;
} BattleActorFindRecordWithCallbackState;

typedef struct BattleActorFindRecordWithCallbackMiddle {
    u8 pad_00[0x4C];
    BattleActorFindRecordWithCallbackState *state_4C;
} BattleActorFindRecordWithCallbackMiddle;

typedef struct Event {
    u8 pad[8];
    u32 flags;
    u8 rest[12];
} Event;

typedef struct Middle {
    u8 pad[0x4C];
    u8 *actor;
} Middle;

typedef struct BattleActorMayStartActionState {
    char pad_00[0x06];
    s16 mode_06;
    char pad_08[0x12C];
    s32 state_134;
    char pad_138[0xB8];
    u32 flags_1F0;
} BattleActorMayStartActionState;

typedef struct BattleActorMayStartActionInner {
    char pad_00[0x4C];
    BattleActorMayStartActionState *state_4C;
} BattleActorMayStartActionInner;

typedef struct BattleActorIdIsCurrentInner BattleActorIdIsCurrentInner;

typedef struct BattleActorIdIsCurrentObject BattleActorIdIsCurrentObject;

typedef struct BattleActorRouteAvailableState {
    u8 pad_00[0x20C];
    s16 selector_20C;
    s16 value_20E;
} BattleActorRouteAvailableState;

typedef struct BattleActorRouteAvailableInner {
    u8 pad_00[0x4C];
    BattleActorRouteAvailableState* state_4C;
} BattleActorRouteAvailableInner;

typedef struct BattleActorRouteStateEligibleState {
    u8 pad_00[6];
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
} BattleActorRouteStateEligibleState;

typedef struct BattleActorRouteStateEligibleInner {
    u8 pad_00[0x4C];
    BattleActorRouteStateEligibleState* state_4C;
} BattleActorRouteStateEligibleInner;

typedef struct BattleActorSubstituteActionState {
    s8 index_00;
    u8 pad_01[0x13];
    s16 value_14;
    s16 value_16;
    u8 pad_18[0xD4];
    u32 flags_EC;
    u8 pad_F0[0xEC];
    GuestPtr field_1DC;
    u8 pad_1E0[0x2C];
    s16 selector_20C;
    s16 value_20E;
} BattleActorSubstituteActionState;

typedef struct BattleActorSubstituteActionInner {
    u8 pad_00[0x4C];
    BattleActorSubstituteActionState* state_4C;
} BattleActorSubstituteActionInner;

typedef struct BattleActorSubstituteActionFallbackInner {
    u8 pad_00[0x6E];
    s16 value_6E;
} BattleActorSubstituteActionFallbackInner;

typedef struct BattleActorRestorePendingAndAdvanceState {
    char pad_00[6];
    s16 field_06;
    s16 field_08;
    char pad_0A[0xA];
    s16 field_14;
    s16 field_16;
    char pad_18[0xD4];
    u32 flags_EC;
} BattleActorRestorePendingAndAdvanceState;

typedef struct BattleActorRestorePendingAndAdvanceMiddle {
    char pad_00[0x4C];
    BattleActorRestorePendingAndAdvanceState *state_4C;
} BattleActorRestorePendingAndAdvanceMiddle;

typedef struct BattleCharacterAttachRecordsEntry {
    s16 type_00;
    s16 subtype_02;
    u32 field_04;
    u32 field_08;
    u32 field_0C;
    u32 field_10;
    u32 field_14;
} BattleCharacterAttachRecordsEntry;

typedef struct BattleCharacterAttachRecordsNode {
    u32 field_00;
    s16 state_04;
    s16 field_06;
    void *payload_08;
    u32 field_0C;
    u32 field_10;
    u32 field_14;
    u32 field_18;
    u32 field_1C;
    u32 field_20;
    u32 field_24;
    u32 field_28;
    u32 field_2C;
    BattleStdRecord *record_30;
} BattleCharacterAttachRecordsNode;

typedef struct BattleCharacterAttachRecordsCall {
    BattleCharacterAttachRecordsNode *node;
    BattleModelRef *lookup;
} BattleCharacterAttachRecordsCall;

typedef struct BattleCharacterLoadRecordsLookup {
    u32 words[0x13];
} BattleCharacterLoadRecordsLookup;

typedef struct BattleModelObjectDrawState {
    s16 record_index_00;
    f32 frame_04;
} BattleModelObjectDrawState;

typedef struct BattleActorResolveModeChangeState {
    char pad_00[0x4];
    u8 field_04;
    char pad_05[0x1];
    s16 field_06;
    s16 field_08;
    char pad_0A[0x8];
    s16 field_12;
    char pad_14[0x4];
    s16 field_18;
    s16 field_1A;
    s16 field_1C;
    char pad_1E[0xC6];
    s16 field_E4;
    char pad_E6[0x2];
    s16 field_E8;
    char pad_EA[0x2];
    u32 flags_EC;
    char pad_F0[0x44];
    s32 field_134;
} BattleActorResolveModeChangeState;

typedef struct BattleActorResolveModeChangeOwner {
    char pad_00[0x4C];
    BattleActorResolveModeChangeState *state_4C;
} BattleActorResolveModeChangeOwner;

_Static_assert(__builtin_offsetof(BattleCharactersOnOppositeSidesBody, flags_3C) == 0x3C, "the payload keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCharactersOnOppositeSidesBody, actor_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCharactersOnOppositeSidesObject, body_24) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(__builtin_offsetof(BattleCharacterRecordHistoryValueObj, field_1DC) == 0x1DC, "the battle state keeps retail offsets");
_Static_assert(sizeof(PositionRecord) == 0x34, "the model nodes are 0x34 bytes");
_Static_assert(__builtin_offsetof(PositionState, table) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(PositionRecord) == 0x34, "records keep their retail 0x34 stride");
_Static_assert(__builtin_offsetof(PositionState, rotation) == 0x28, "the battle object keeps retail offsets below +0x4C");
_Static_assert(__builtin_offsetof(BattleActorMoveFinishedState, index_E4) == 0xE4, "the entry index is retail +0xE4");
_Static_assert(__builtin_offsetof(BattleActorMoveFinishedState, counter_1F8) == 0x1F8, "the counter is retail +0x1F8");
_Static_assert(__builtin_offsetof(BattleActorMoveFinishedOwner, state_4C) == 0x50, "the battle state is host +0x50");
_Static_assert(sizeof(BattleActorStartMotionRecord) == 0x18, "records keep their retail 0x18 stride");
_Static_assert(__builtin_offsetof(BattleActorStartMotionState, records_DC) == 0xDC, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleActorStartMotionState, flags_EC) == 0xEC, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleActorStartMotionState, alternate_204) == 0x204, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleActorStartMotionMiddle, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleActorChooseRecordForMotionRecord) == 0x18, "records keep their retail 0x18 stride");
_Static_assert(__builtin_offsetof(BattleActorChooseRecordForMotionState, current_64) == 0x64, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleActorChooseRecordForMotionState, records_DC) == 0xDC, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleActorChooseRecordForMotionState, flags_F0) == 0xF0, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleActorChooseRecordForMotionState, override_204) == 0x204, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleActorChooseRecordForMotionMiddle, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleActorFindTargetPositionRoute) == 0x18, "records keep their retail 0x18 stride");
_Static_assert(__builtin_offsetof(BattleActorFindTargetPositionState, routes_DC) == 0xDC, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleActorFindTargetPositionState, route_E4) == 0xE4, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleActorFindTargetPositionState, field_1DC) == 0x1DC, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleActorFindTargetPositionInner, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleActorTurnTowardTargetEntry) == 0x18, "records keep their retail 0x18 stride");
_Static_assert(__builtin_offsetof(BattleActorTurnTowardTargetState, entries_DC) == 0xDC, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleActorTurnTowardTargetState, flags_EC) == 0xEC, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleActorTurnTowardTargetState, target_110) == 0x110, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleActorTurnTowardTargetState, fast_130) == 0x130, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleActorTurnTowardTargetOwner, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleActorFaceOriginRecord) == 0x18, "records keep their retail 0x18 stride");
_Static_assert(__builtin_offsetof(BattleActorFaceOriginState, records_DC) == 0xDC, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleActorFaceOriginState, index_E4) == 0xE4, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleActorFaceOriginMiddle, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleActorFindRecordEntry) == 0x18, "records keep their retail 0x18 stride");
_Static_assert(__builtin_offsetof(BattleActorFindRecordTable, entries_DC) == 0xDC, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleActorFindRecordObject, table_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleActorFindRecordWithCallbackRecord) == 0x18, "records keep their retail 0x18 stride");
_Static_assert(__builtin_offsetof(BattleActorFindRecordWithCallbackState, resource_E0) == 0xE0, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleActorFindRecordWithCallbackState, flags_EC) == 0xEC, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleActorFindRecordWithCallbackMiddle, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleActorMayStartActionInner, state_4C) == 0x50, "the battle state is host +0x50");
_Static_assert(__builtin_offsetof(struct BattleActorSubstituteActionState, flags_EC) == 0xEC, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(struct BattleActorSubstituteActionState, field_1DC) == 0x1DC, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(struct BattleActorSubstituteActionState, selector_20C) == 0x20C, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(struct BattleActorSubstituteActionInner, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCharacterAttachRecordsNode, record_30) == __builtin_offsetof(BattleResourceNode, table_38),
               "the node's table (retail +0x30) is host +0x38");

extern char battle_character_name_strings[];
extern const char battle_character_records_format[];
extern BattleCommandRecord battle_command_records[];
extern BattleSlotMotion battle_slots[];
extern BattleSetup battle_setup;
extern SkiesTask *battle_character_tasks[];
extern BattleGlobals battle_state;
/* skies: --trace-area (src/devtools/trace.c). */
extern int skies_trace_area_on(void);
extern void skies_trace_area_centre(int collector, int target, int width, int height, int centred_on, float x, float z);
extern void skies_trace_area_collected(const short *ids, int count);
extern BattleActorFindOrFreeEntryRecord pad_inputs[];
extern s32 battle_previous_selected_slot;
extern s32 battle_turn_slot;
extern s8 acting_battle_slot;
extern s32 current_battle_phase;
extern SkiesTask *battle_debug_root;
extern void *battle_resource_registry;
extern void *task_layer4;
extern const char battle_character_attach_records_format[];
extern const char battle_character_name_suffix[];
extern const char battle_character_path_start[];
extern const char battle_character_path_suffix[];

extern s16 battle_match_dispatch_list_nodes(void *object, s32 first, s32 second, void *third, void *list);
extern void battle_record_dispatch_unless_negative(BattleStdRecord *record);
extern int battle_action_collect_candidates(SkiesTask *, void *, s16, int);
extern void battle_std_table_load(s8 *path, const char *suffix, void *output);
extern void battle_resource_attach_dispatch_pair(void *value, BattleStdRecord *record);
extern void battle_character_flag_attachment_tasks(void *object);
extern void battle_camera_copy_eye(Vec3f *destination);
extern s32 battle_slot_status_bits(u8 id, u32 mask);
extern u32 battle_route_key_classify(s16 selector, s16 value);
extern int battle_item_mapped_value(s16 value);
extern s8 battle_character_find_by_class(int value);
extern s8 battle_actor_classify_state_record(BattleState *state);
extern s8 battle_grid_character_at(Vec3f *position, int mode);
extern s32 battle_actor_state_allows_mode(SkiesTask *object);
extern void battle_actor_derive_request_bits(SkiesTask *);
extern void battle_actor_run_action_step(SkiesTask *object);
extern void *battle_task_kind_callback(s16);
extern void battle_model_dispatch_op1(void *object, s32 mode);
extern void battle_model_dispatch_op2_scalar_alt(void *object, void *selected, f32 frame, s32 mode);
extern void battle_resource_load_character_table(char *name, void *out);
extern s32 battle_command_params_apply_to_actor(void *resource, void *value);
extern void battle_string_strip_extension(char *string);
extern s32 battle_headings_to_common_range(f32 *lhs, f32 *rhs);
extern f32 u16_scale_to_float_wrapped(unsigned short angle);
extern s32 vec3_step_xz_toward_targets(Vec3f *current, Vec3f *delta, f32 target_x, f32 target_z);
extern void battle_vector_copy_words(u32 *source, u32 *destination);
extern void battle_point_transform_optional( const Vec3f *source, Vec3f *destination, void *constraint);
extern void battle_point_rotate_degrees(Vec3f *input, Vec3f *output, u32 *rotation);
extern void vector_z_rotate_by_mode(Vec3f *value, int mode, f32 x, f32 z, f32 y);
extern void arena_allocate_filled(void *, int, int);
extern s32 battle_model_record_read_chunk_value(void *root, GuestPtr *out, u32 value_index, s32 record_index);
extern s32 battle_resources_ready(void);
extern void *battle_record_table_find_named_payload(const char *path);
extern int battle_start_character_file_loader(void);
extern int battle_resource_has_single_reference(BattleCharacterAttachRecordsNode *node);
extern void battle_vector_from_angle(f32 *out, f32 scale, s32 angle);
extern s32 heading_between_xz_points(f32 x0, f32 z0, f32 x1, f32 z1);
extern s32 battle_heading_to_point(f32 *object, f32 x, f32 y);
extern void battle_vector_copy(Vec3f *source, Vec3f *destination);
extern void position_offset_along_angles(Vec3f *output, Vec3f *position, f32 scale, void *angles);
extern void direction_angles_from_a_to_b( void *context, const Vec3f *previous, const Vec3f *current);
extern void battle_state_unwrap_rotation_keys(SkiesTask *root);
extern BattleCharacterAttachRecordsNode *battle_model_reference_fill(void *path, const char *suffix, BattleModelRef *buffer, int id_wide, int mode_wide);
extern s32 battle_actor_pending_bit31_done(SkiesTask *object);
extern int battle_character_action_motion_id(void* object, int mode, int value);
extern int battle_character_blend_into_motion(BattleActorStartMotionMiddle *middle, s16 value, int entry, int variant, f32 first, f32 speed);
extern u8 battle_move_targeting_code(s32 id);
extern f32 float_store_zero_return_one(f32 *value, f32 x, f32 z);
extern int file_load_into_buffer_waiting(void *object, void *buffer, int size);
extern void stepped_loader_release_forward(void *object);
extern void *file_open_forward(const char *path);
extern void arena_free_list0_clone(void *p);
extern void *arena_allocate_tracked(int size);
extern Node *task_set_task(void *, void *);
extern int fn_8025CB24(char *destination, const char *format, ...);
extern int fn_8025EF88(const char *left, const char *right);
extern char *fn_8025F0B0(char *destination, const char *source);
extern char *fn_8025F120(char *destination, const char *source);
extern int fn_8025F1F4(const char *);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern void render_matrix_rotate_zyx(s32 matrix, s32 x, s32 y, s32 z);
extern void render_matrix_scale(s32 matrix, f32 x, f32 y, f32 z);
extern void render_matrix_translate(s32 matrix, f32 x, f32 y, f32 z);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern s32 render_texture_select_list(void *resource);
extern void *memcpy(void *dst, const void *src, u32 size);

void battle_character_scaled_position(Vec3f *current, int kind_wide, void *source, f32 value, f32 scale);
int battle_selection_pair_resolved(s16 *primary, s16 *secondary);
void battle_selection_pair(s16 *primary, s16 *secondary);
s8 battle_grid_collect_rectangle(BattleGridCollectRectangleActor *actor, s16 *ids, int width_wide, int height_wide, Vec3f *origin, int mode_wide);
s32 battle_characters_on_opposite_sides(int id_wide, BattleCharactersOnOppositeSidesObject *object);
int battle_character_partner_property(SkiesTask *object, int mode_wide);
int battle_actor_state_byte_equals(int value_wide, SkiesTask *obj);
void battle_character_record_history_value(BattleCharacterRecordHistoryValueObj *obj);
void battle_character_history_push(BattleCharacterHistoryPushState *state, int value_wide);
s32 battle_record_find_entry_30032(SkiesTask *object, MatchEntry *entries);
void battle_record_apply_entry_30007(SkiesTask *object, int mode_wide, MatchEntry *entries);
s32 battle_object_copy_registry_position(BattleObjectCopyRegistryPositionObject *object, Vec3f *output);
void *battle_character_resolve_partner(SkiesTask *source);
void battle_context_apply_vector_pair( void *context, const Vec3f *source, void *constraint);
void battle_character_angle_and_scaled_vector(Vec3f *transform, Vec3f *output, BattleCharacterAngleAndScaledVectorObject *object, Vec3f *position);
void battle_character_aim_at_last_node(Vec3f *offsets, Vec3f *position_out, SkiesTask *task);
void battle_character_transform_point(Vec3f *input, Vec3f *output, SkiesTask *object);
void battle_actor_transform_point_by_record(Vec3f *input, Vec3f *output, SkiesTask *object);
void battle_object_local_to_world(Vec3f *input, Vec3f *output, SkiesTask *object);
void battle_object_rotate_about_pivot(Vec3f *input, Vec3f *output, SkiesTask *object);
void battle_character_copy_rotation(u32 *output, int index_wide);
void battle_character_copy_position(Vec3f *destination, int index_wide);
void battle_character_local_position_to_world(Vec3f *output, int index_wide);
s32 battle_actor_move_finished(SkiesTask *task);
int battle_object_state_in_set_4_5_8_15_24(BattleObjectStateInSet4581524Object *object);
int battle_actor_start_motion(SkiesTask *root, int mode_wide);
s32 battle_actor_choose_record_for_motion(SkiesTask *object, int kind_wide, s16 *out, int value_wide);
s32 battle_actor_find_target_position(BattleActorFindTargetPositionObject *object, Vec3f *out);
s32 battle_actor_find_or_free_entry(BattleActorFindOrFreeEntryObject *object, Vec3f *out);
void battle_character_face_character(int first_id_wide, int second_id_wide);
int battle_scene_node_transfer_to_target(SceneNode *current, SceneNode *target);
s32 battle_actor_turn_toward_target(SkiesTask *task);
void battle_actor_face_origin(SkiesTask *object);
s32 battle_actor_find_record(BattleActorFindRecordObject *object, int id_wide, int sub_wide);
void battle_character_create_object(Input *input);
int battle_record_table_first_type0(Entry *entry);
s16 battle_actor_find_record_with_callback(BattleActorFindRecordWithCallbackMiddle *middle, int kind_wide, int value_wide, int flag_wide);
int battle_object_switch_to_event(SkiesTask *object, int event_wide, int value_wide);
int battle_actor_may_start_action(SkiesTask *object, int mode_wide);
int battle_actor_id_is_current(int value_wide);
int battle_actor_route_available(int action_wide, int slot_wide, SkiesTask* owner);
int battle_actor_route_state_eligible(SkiesTask* owner);
void battle_actor_substitute_action(s16 *first, s16 *second, SkiesTask *owner);
void battle_actor_commit_pending_mode(BattleState *state);
void battle_actor_effective_mode(SkiesTask *obj, s16 *out0, s16 *out1);
void battle_object_prepare_update(SkiesTask *object, int x_wide, int y_wide, int select_sibling);
void battle_character_remove_from_registry(void *object);
int battle_name_classify_six_pairs(const char *value);
int battle_party_mask_code(void);
u32 battle_party_member_mask(int mode);
int battle_character_apply_mode_by_id(int key_wide, int value_wide, int mode_wide);
int battle_character_switch_event_by_id(int value_wide, int event_wide, s32 argument);
SkiesTask *battle_character_find_by_id(int index_wide);
SkiesTask *battle_character_find_by_id_or_first(int index_wide);
int battle_character_id_exists(int index_wide);
void battle_actor_restore_pending_and_advance(SkiesTask *object);
s32 battle_selector_result_code(u32 type, u32 *flags);
int battle_slot_capability_code(BattleState *object);
void battle_character_attach_records(s8 *path, const char *suffix);
void battle_character_load_records(s8 *path, const char *suffix);
void battle_model_object_draw(void *object);
s32 battle_actor_resolve_mode_change(SkiesTask *object);

/* --- 0x8001D288: build a character's transformed position --- */

static inline BattleCharacterScaledPositionObject *find_object(int kind_wide)
{ s8 kind = (s8)kind_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 index;

    for (index = 0; index < 14; index++) {
        BattleCharacterScaledPositionObject *candidate = ((BattleCharacterScaledPositionObject * *)&battle_character_tasks)[index];

        if (candidate != 0 &&
            candidate->middle_24->state->slot == kind) {
            return ((BattleCharacterScaledPositionObject * *)&battle_character_tasks)[index];
        }
    }
    return 0;
}

static inline BattleCharacterScaledPositionObject *find_object_or_default(int kind_wide)
{ s8 kind = (s8)kind_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleCharacterScaledPositionObject *selected = find_object(kind);

    return selected != 0 ? selected : find_object(0);
}

/*
 * battle_character_scaled_position: build a character's transformed position.
 *
 * Game: resolves the character by id and transforms a position with the caller's scale, or the
 *   default scale (doubled when the selected state has flag 0x200000). The registry is the 14
 *   battle character objects of battle_character_tasks, looked up by the signed id byte of their state,
 *   falling back to id 0.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_character_scaled_position(Vec3f *current, int kind_wide, void *source, f32 value,
                 f32 scale)
{ s8 kind = (s8)kind_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleCharacterScaledPositionObject *selected = find_object_or_default(kind);
    BattleState *state = selected->middle_24->state;
    f32 factor;
    Vec3f local;

    if (scale != 0.0f) {
        factor = scale;
    } else {
        factor = 30.0f;
        if ((state->flags_EC & 0x00200000u) != 0) {
            factor *= 2.0f;
        }
    }

    vector_z_rotate_by_mode(&local, 0, 0.0f, value, factor);
    battle_point_rotate_degrees(&local, current, &selected->middle_24->ref.rotation_words[0]);
    current->x += selected->middle_24->ref.position.x;
    current->y = state->height;
    current->z += selected->middle_24->ref.position.z;
}

/* --- 0x8001D41C: read the selection pair, deriving it when no live selection exists --- */

static inline SkiesTask *battle_selection_pair_resolved_find_object(int value_wide)
{ s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 index;

    for (index = 0; index < 14; index++) {
        SkiesTask *entry = ((SkiesTask * *)&battle_character_tasks)[index];

        if (entry != 0 && ((BattleObject *)TASK_SLOT0(entry))->state->slot == value) {
            return ((SkiesTask * *)&battle_character_tasks)[index];
        }
    }

    return 0;
}

/*
 * battle_selection_pair_resolved: read the selection pair, deriving it when no live selection exists.
 *
 * Game: returns the live pair, else derives the primary selector and a validated second slot and
 *   swaps them when the selected state has flag 0x4. The registry is the 14 battle character
 *   objects of battle_character_tasks, looked up by the signed id byte of their state, falling back to id
 *   0.
 * In: two outputs.
 * Out: none.
 * Side effects: writes the outputs.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_selection_pair_resolved(s16 *primary, s16 *secondary)
{
    if (battle_debug_root != 0) {
        SelectionBytes *values =
            ((SelectionLeaf *)TASK_SLOT0(((SelectionLink *)TASK_SLOT0(battle_debug_root))->branch))->values;
        *primary = values->primary;
        *secondary = values->secondary;
        goto done;
    }

    if (current_battle_phase <= 0) {
        *primary = 0;
        *secondary = 0;
        return -1;
    }

    *primary = acting_battle_slot;
    *secondary = battle_slots[*primary].target;
    if (*secondary < 0 || *secondary >= 12) {
        *secondary = *primary;
    }

    {
        s16 requested = *secondary;
        SkiesTask *entry = battle_selection_pair_resolved_find_object((s8)requested);

        entry = entry != 0 ? entry : battle_selection_pair_resolved_find_object(0);
        if ((((BattleObject *)TASK_SLOT0(entry))->state->flags_F0 & 0x4u) != 0) {
            s16 saved = *primary;
            *secondary = saved;
            *primary = requested;
            return 1;
        }
    }

done:
    return 0;
}

/* --- 0x8001D5C0: read the current selection pair --- */

/*
 * battle_selection_pair: read the current selection pair.
 *
 * Game: returns bytes +0 and +4 of the live selection state, or validated global defaults without
 *   one.
 * In: two outputs.
 * Out: none.
 * Side effects: writes the outputs.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_selection_pair(s16 *primary, s16 *secondary)
{
    if (battle_debug_root != 0) {
        SelectionBytes *values =
            ((SelectionLeaf *)TASK_SLOT0(((SelectionLink *)TASK_SLOT0(battle_debug_root))->branch))->values;
        *primary = values->primary;
        *secondary = values->secondary;
        return;
    }

    *primary = battle_turn_slot;
    *secondary = battle_previous_selected_slot;
    if (*secondary < 0 || *secondary >= 12) {
        *secondary = *primary;
    }
}

/* --- 0x8001D628: collect the characters in a rectangle of grid cells --- */

/*
 * battle_grid_collect_rectangle: who stands in a rectangle of the battle grid's cells.
 *
 * Game: how a move with a square area picks who it reaches (the Wevl spells, an
 *   enemy's blast on the party): the "RANGEHIT" and "PAUSE RANGE" effect commands call
 *   it. The rectangle is `width` by `height` cells of 15 units, lined up with the
 *   stage, centred on the character's picked target (mode 0), on the character itself
 *   (mode not 0) or on `origin`. Each cell is looked up in the 9 by 9 grid (battle_grid_character_at)
 *   and whoever stands there joins the list when it is on the other side from `actor`.
 *   Cells off the grid hold nobody.
 * In: the acting character's task; the rectangle in cells; an optional centre point;
 *   the mode. Reads the grid at battle_state +0x14 and the character tasks battle_character_tasks.
 * Out: the count; `ids` holds the character ids found, ended by -1. Centred on the
 *   target, the target is always first, in the rectangle or not.
 * Side effects: none (with --trace-area, the trace lines).
 * Confirmed: a port run on the Mac with --trace-area (2026-11-16). In the deck battle
 *   of session 35 the boss's move 22 took 3 by 3 around its target seven times, and
 *   each time exactly the collected party members lost HP; Wevli, Wevles and Wevlen
 *   took 3 by 3, 5 by 5 and 7 by 7 (docs/game/battles.md, "Who is inside an area").
 */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

static inline BattleGridCollectRectangleActor *FindActorByKind(int kind_wide) { s8 kind = (s8)kind_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 index;

    for (index = 0; index < 14; index++) {
        BattleGridCollectRectangleActor *entry = ((BattleGridCollectRectangleActor * *)&battle_character_tasks)[index];

        if (entry != 0 && entry->body_24->state->slot == kind) {
            return ((BattleGridCollectRectangleActor * *)&battle_character_tasks)[index];
        }
    }
    return 0;
}

s8 battle_grid_collect_rectangle(BattleGridCollectRectangleActor *actor, s16 *ids, int width_wide, int height_wide, Vec3f *origin, int mode_wide) { s8 width = (s8)width_wide; s8 height = (s8)height_wide; s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleState *data = actor->body_24->state;
    Vec3f position;
    s8 count = 1;
    s8 found;
    s8 column;
    s8 row;
    s16 self;
    s8 slot;
    f32 start_x;
    s32 unique;

    if (origin == 0) {
        if (mode == 0) {
            BattleGridCollectRectangleActor *leader;
            self = data->secondary_04;
            ids[0] = self;
            leader = FindActorByKind(actor->body_24->state->secondary_04);
            leader = leader != 0 ? leader : FindActorByKind(0);
            if (leader != 0) {
                battle_vector_copy(&leader->body_24->ref.position, &position);
            }
        } else {
            battle_vector_copy(&actor->body_24->ref.position, &position);
            self = data->slot;
            count = 0;
        }
    } else {
        self = data->slot;
        battle_vector_copy(origin, &position);
        count = 0;
    }

    if (skies_trace_area_on()) { /* skies: --trace-area (src/devtools/trace.c) */
        skies_trace_area_centre(data->slot, data->secondary_04, width, height, origin != 0 ? 2 : mode != 0 ? 1 : 0,
                                position.x, position.z);
    }

    start_x = position.x = position.x - 15.0f * (f32)(width / 2);
    position.z = position.z - 15.0f * (f32)(height / 2);
    for (row = 0; row < height; row++) {
        for (column = 0; column < width; column++) {
            found = battle_grid_character_at(&position, 0);
            if (found >= 0) {
                if (found != self && found < 12 && battle_characters_on_opposite_sides(found, actor) != 0) {
                    unique = 1;
                    for (slot = 0; slot < count; slot++) {
                        if (found == ids[slot]) {
                            unique = 0;
                            break;
                        }
                    }
                    if (unique) {
                        ids[count] = found;
                        count++;
                    }
                }
            }
            position.x += 15.0f;
        }
        position.x = start_x;
        position.z += 15.0f;
    }
    ids[count] = -1;
    if (skies_trace_area_on()) { /* skies: --trace-area */
        skies_trace_area_collected(ids, count);
    }
    return count;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8001D944: whether two battle characters are on opposite sides --- */

/*
 * Departure from the decomp: the battle object is the host battle object (battle_object.h):
 * its handle word (+0x10) is a guest address in the retail model reference (a host
 * pointer there would move +0x3C), a host registry node (BattleResourceNode,
 * battle_resource.h) whose name (retail +0x0C) is at host +0x10; the state is the
 * host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Returns 0 for the character itself. Without an owner task (+0x1DC), compares
 * whether the two characters' model names have a class (battle_name_classify_six_pairs; the other is
 * character `id`, or 0): different sides give 1, inverted by the selection screen's
 * flag 0x4000 (battle_debug_root +0x3C). With one, the sides are the member indices
 * below and from 4, inverted outside the selection screen when the character has
 * flag 0x400000 (battle_slot_status_bits).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline BattleCharactersOnOppositeSidesObject *battle_characters_on_opposite_sides_find_object(int id_wide)
{
    s8 id = (s8)id_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 index;

    for (index = 0; index < 14; index++) {
        BattleCharactersOnOppositeSidesObject *object;

        object = ((BattleCharactersOnOppositeSidesObject * *)&battle_character_tasks)[index];
        if (object != 0 && object->body_24->actor_4C->slot == id) {
            return ((BattleCharactersOnOppositeSidesObject * *)&battle_character_tasks)[index];
        }
    }
    return 0;
}

s32 battle_characters_on_opposite_sides(int id_wide, BattleCharactersOnOppositeSidesObject *object)
{
    s8 id = (s8)id_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 result;
    s8 kind;
    BattleState *actor;

    result = 0;
    actor = object->body_24->actor_4C;
    kind = actor->slot;
    if (kind == id) {
        return 0;
    }
    if (actor->owner_1DC == 0) {
        BattleCharactersOnOppositeSidesObject *other;
        s8 first;
        s8 second;

        other = battle_characters_on_opposite_sides_find_object(id);
        other = other != 0 ? other : battle_characters_on_opposite_sides_find_object(0);
        first = ((s8 (*)(char *))battle_name_classify_six_pairs)(((BattleResourceNode *)HOST(object->body_24->resource_10))->name_10);
        second = ((s8 (*)(char *))battle_name_classify_six_pairs)(((BattleResourceNode *)HOST(other->body_24->resource_10))->name_10);
        if ((first < 0 && second < 0) || (first >= 0 && second >= 0)) {
            result = 0;
        } else {
            result = 1;
        }
        if ((*(BattleCharactersOnOppositeSidesObject * *)&battle_debug_root)->body_24->flags_3C & 0x4000) {
            if (result == 1) {
                result = 0;
            } else {
                result = 1;
            }
        }
        return result;
    } else {
        if (kind < 4 && id >= 4) {
            result = 1;
        }
        if (kind >= 4 && id < 4) {
            result = 1;
        }
        if ((*(BattleCharactersOnOppositeSidesObject * *)&battle_debug_root) == 0 && battle_slot_status_bits(kind, 0x400000) != 0) {
            if (result == 1) {
                result = 0;
            } else {
                result = 1;
            }
        }
    }
    return result;
}

/* --- 0x8001DB44: test a property of the character named by an object's second id --- */

static inline SkiesTask *battle_character_partner_property_find_object(int selector_wide)
{ s8 selector = (s8)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 index;

    for (index = 0; index < 14; index++) {
        SkiesTask *candidate = ((SkiesTask * *)&battle_character_tasks)[index];

        if (candidate != 0 && ((BattleObject *)TASK_SLOT0(candidate))->state->slot == selector) {
            return ((SkiesTask * *)&battle_character_tasks)[index];
        }
    }
    return 0;
}

/*
 * battle_character_partner_property: test a property of the character named by an object's second id.
 *
 * Game: mode 0 is true when that character's state is 11 or 32, mode 1 tests flag 0x400000, as the
 *   decompiled source. The registry is the 14 battle character objects of battle_character_tasks, looked up by
 *   the signed id byte of their state, falling back to id 0.
 * In: object, mode.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_character_partner_property(SkiesTask *object, int mode_wide)
{ s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *selected;
    BattleState *state;
    s8 query = ((BattleObject *)TASK_SLOT0(object))->state->secondary_04;

    selected = battle_character_partner_property_find_object(query);
    selected = selected != 0 ? selected : battle_character_partner_property_find_object(0);
    state = ((BattleObject *)TASK_SLOT0(selected))->state;

    switch (mode) {
    case 0:
        if (state->event == 11 || state->event == 32) {
            return 1;
        }
        break;
    case 1:
        if ((state->flags_F0 & 0x400000) != 0) {
            return 1;
        }
        break;
    }
    return 0;
}

/* --- 0x8001DC7C: returns whether `value` equals the actor state byte +0x04 --- */

/* Returns whether `value` equals the actor state byte +0x04. */
int battle_actor_state_byte_equals(int value_wide, SkiesTask *obj) { s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    return value == (s8)((Inner *)TASK_SLOT0(obj))->state->field4;
}

/* --- 0x8001DCA0: record a battle character's value in the recent-entry history --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout
 * (battle_object.h), so its owner task word (+0x1DC) is a guest address, tested
 * against 0 at its retail offset; the decomp's host pointer read it at +0x1E0.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the character has an owner task (+0x1DC), pushes its value (+0x20) into the
 * recent-entry history (battle_character_history_push) and sets byte +0x09 of its slot record in
 * battle_slots.
 */

/* When the state has +0x1DC, pushes value_20 into the recent-entry history
   and sets byte +0x09 of the actor's 16-byte slot record in battle_slots. */
void battle_character_record_history_value(BattleCharacterRecordHistoryValueObj *obj) {
    if (obj->field_1DC != 0) {
        ((void (*)(BattleCharacterRecordHistoryValueObj *, s8))battle_character_history_push)(obj, obj->value_20);
        battle_slots[(s8)obj->slot].ready = 1;
    }
}

/* --- 0x8001DD00: push an entry id on a character's ten-slot history --- */

/*
 * battle_character_history_push: push an entry id on a character's ten-slot history.
 *
 * Game: for record kinds 0xB and 0x20 an id of 3 or less is replaced by a fixed id.
 * In: the state, the id.
 * Out: none.
 * Side effects: writes the history ring.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_character_history_push(BattleCharacterHistoryPushState *state, int value_wide) { s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 i;
    s8 k;
    s8 entry;

    switch (state->kind_06) {
    case 0xb:
    case 0x20:
        if (value <= 3) {
            entry = 0x12;
        }
        break;
    default:
        entry = value;
        break;
    }
    for (i = 0; i < 10; i++) {
        if (state->slots_28[i] < 0) {
            state->slots_28[i] = entry;
            break;
        }
    }
    if (i != 10) {
        return;
    }
    for (k = 0; k < 9; k++) {
        state->slots_28[k] = state->slots_28[k + 1];
    }
    state->slots_28[k] = entry;
}

/* --- 0x8001DDE0: find the first qualifying 0x30032 entry of a record list --- */

/*
 * battle_record_find_entry_30032: find the first qualifying 0x30032 entry of a record list.
 *
 * Game: returns the entry's signed resource value.
 * In: as the decompiled source.
 * Out: the value.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 battle_record_find_entry_30032(SkiesTask *object, MatchEntry *entries) {
    MatchEntry *entry;
    void *value;
    MatchResource *resource;

    value = ((MatchState *)TASK_SLOT0(object))->value_4C;
    if (entries != 0) {
        entry = entries;
        while (1) {
            s32 first = entry->first_00;
            s32 second = entry->second_02;

            if ((s16)first < 0) {
                break;
            }

            if (((u32)second << 16 | (u32)first) == 0x30032) {
                resource = ((MatchResource *)skies_host_address(entry->resource_0C));

                if (battle_command_params_apply_to_actor(resource, value) != 0) {
                    return resource->value_10;
                }
            }

            entry++;
        }
    }

    return 0;
}

/* --- 0x8001DE78: apply a 0x30007 entry's value to the active object --- */

/*
 * battle_record_apply_entry_30007: apply a 0x30007 entry's value to the active object.
 *
 * Game: finds the entry, validates its resource and writes one of its two values by mode 0 or 1.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the object's comparison field.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_record_apply_entry_30007(SkiesTask *object, int mode_wide, MatchEntry *entries) { s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    MatchEntry *entry;
    MatchValue *value;
    BattleRecordApplyEntry30007MatchResource *resource;

    value = ((BattleRecordApplyEntry30007MatchState *)TASK_SLOT0(object))->value_4C;
    if (entries != 0) {
        entry = entries;
        while (1) {
            s32 first = entry->first_00;
            s32 second = entry->second_02;

            if ((s16)first < 0) {
                break;
            }

            if ((second << 16 | first) == 0x30007) {
                resource = ((BattleRecordApplyEntry30007MatchResource *)skies_host_address(entry->resource_0C));

                if (battle_command_params_apply_to_actor(resource, value) != 0) {
                    switch (mode) {
                    default:
                        return;
                    case 0:
                        value->field_138 = resource->value_10;
                        return;
                    case 1:
                        value->field_138 = resource->value_12;
                        return;
                    }
                }
            }

            entry++;
        }
    }
}

/* --- 0x8001DF44: copy the position of the registry object matching an object's secondary id --- */

#define SLOT0(object) ((u8 *)((SkiesTask *)(object))->slots[0])

/*
 * Departure from the decomp: the object and the registry entries
 * (battle_character_tasks) are battle actor tasks whose slot 0 (the battle object) is at host
 * +0x28, as the host header (task.h) has it, where the decomp reads retail +0x24. The
 * battle object keeps its state as a host pointer at +0x50, where the decomp reads
 * retail +0x4C (battle_object.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010.
 *
 * Scans the fourteen-entry registry for the object's secondary id (state +0x04),
 * falls back to id 0, returns 0 when neither exists, else copies the selected
 * object's position (+0x1C) to `output` and returns 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline BattleObjectCopyRegistryPositionObject *battle_object_copy_registry_position_find_object(int id_wide)
{
    s8 id = (s8)id_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 index;

    for (index = 0; index < 14; index++) {
        BattleObjectCopyRegistryPositionObject *candidate = ((BattleObjectCopyRegistryPositionObject * *)&battle_character_tasks)[index];

        if (candidate != 0 &&
            *(s8 *)BATTLE_OBJECT_STATE(SLOT0(candidate)) == id) {
            return ((BattleObjectCopyRegistryPositionObject * *)&battle_character_tasks)[index];
        }
    }

    return 0;
}

s32 battle_object_copy_registry_position(BattleObjectCopyRegistryPositionObject *object, Vec3f *output)
{
    s8 id;
    BattleObjectCopyRegistryPositionObject *selected;

    id = *(s8 *)((u8 *)BATTLE_OBJECT_STATE(SLOT0(object)) + 4);
    selected = battle_object_copy_registry_position_find_object(id);
    selected = selected != 0 ? selected : battle_object_copy_registry_position_find_object(0);
    if (selected == 0) {
        return 0;
    }

    battle_vector_copy(
        (Vec3f *)(SLOT0(selected) + 0x1C), output);
    return 1;
}

/* --- 0x8001E05C: resolve an object's partner character --- */

static inline SkiesTask *find_entry(int value_wide)
{ s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 index;

    for (index = 0; index < 14; index++) {
        SkiesTask *entry = ((SkiesTask * *)&battle_character_tasks)[index];

        if (entry != 0 &&
            ((BattleObject *)TASK_SLOT0(entry))->state->slot == value) {
            return ((SkiesTask * *)&battle_character_tasks)[index];
        }
    }

    return 0;
}

/*
 * battle_character_resolve_partner: resolve an object's partner character.
 *
 * Game: looks the object's selector byte up in the registry. The registry is the 14 battle
 *   character objects of battle_character_tasks, looked up by the signed id byte of their state, falling
 *   back to id 0.
 * In: the object.
 * Out: the character, or null.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void *battle_character_resolve_partner(SkiesTask *source)
{
    SkiesTask *entry;
    s8 index = ((BattleCharacterResolvePartnerSourceInner *)TASK_SLOT0(source))->state_4C->index_04;

    entry = find_entry(index);
    entry = entry != 0 ? entry : find_entry(0);
    return entry;
}

/* --- 0x8001E138: prepare a previous and current vector and apply them to a context --- */

/*
 * battle_context_apply_vector_pair: prepare a previous and current vector and apply them to a context.
 *
 * Game: the previous vector comes from the source through the constraint (or a plain copy), the
 *   current one from the shared default.
 * In: context, source, constraint.
 * Out: none.
 * Side effects: writes the context.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_context_apply_vector_pair(
    void *context, const Vec3f *source, void *constraint)
{
    Vec3f current;
    Vec3f previous;

    if (constraint != 0) {
        battle_point_transform_optional(source, &previous, constraint);
    } else {
        battle_vector_copy(source, &previous);
    }
    battle_camera_copy_eye(&current);
    direction_angles_from_a_to_b(context, &previous, &current);
}

/* --- 0x8001E19C: derive an angle from a translated vector and write a scaled vector --- */

/*
 * battle_character_angle_and_scaled_vector: derive an angle from a translated vector and write a scaled vector.
 *
 * Game: as the decompiled source.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the outputs.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_character_angle_and_scaled_vector(Vec3f *transform, Vec3f *output, BattleCharacterAngleAndScaledVectorObject *object,
                 Vec3f *origin)
{
    Vec3f source;
    Vec3f copy;
    Vec3f position;
    Vec3f angles;

    battle_vector_copy(&object->state_24->ref.position, &position);
    position.y += transform->y;
    battle_vector_copy(origin, &source);
    direction_angles_from_a_to_b(&angles, origin, &position);
    position_offset_along_angles(output, &position, transform->x, &angles);
    battle_vector_copy(output, &copy);
}

/* --- 0x8001E238: aim a point at a battle character's last node --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout (battle_object.h), so its node
 * table (+0x154) is a guest address; the state is the battle object's host pointer
 * at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Takes the object's last node position as battle_character_last_node_position does, raised by offsets's y,
 * computes the angles from the camera position (battle_camera_copy_eye, direction_angles_from_a_to_b) to it and
 * writes the point offsets->x along them from it into position_out (position_offset_along_angles).
 */

void battle_character_aim_at_last_node(Vec3f *offsets, Vec3f *position_out, SkiesTask *task)
{
    Vec3f position;
    Vec3f output;
    Vec3f angles;
    PositionState *state = ((PositionState *)TASK_SLOT0(task));
    PositionRecord *record =
        &((PositionRecord *)HOST(state->table->records))[state->recordNumber - 1];

    battle_point_rotate_degrees(&record->position, &position, state->rotation);
    position.x += state->offset.x;
    position.y += state->offset.y;
    position.z += state->offset.z;
    position.y += offsets->y;
    battle_camera_copy_eye(&output);
    direction_angles_from_a_to_b(&angles, &output, &position);
    position_offset_along_angles(position_out, &position, offsets->x, &angles);
}

/* --- 0x8001E308: transform a point into a battle character's frame --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout (battle_object.h),
 * so its node table (+0x154) is a guest address; the state is the battle object's
 * host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Rotates the input by the object's rotation (battle_point_rotate_degrees) and adds the rotated
 * last node position plus the object's position in x and z, and the object's
 * position in y.
 */

void battle_character_transform_point(Vec3f *input, Vec3f *output, SkiesTask *object)
{
    Vec3f recordPosition;
    PositionRecord *record;
    PositionState *state;
    PositionState *initialState = ((PositionState *)TASK_SLOT0(object));

    battle_point_rotate_degrees(input, output, initialState->rotation);

    state = ((PositionState *)TASK_SLOT0(object));
    record = &((PositionRecord *)HOST(state->table->records))[state->recordNumber - 1];

    battle_point_rotate_degrees(&record->position, &recordPosition, state->rotation);
    recordPosition.x += state->offset.x;
    recordPosition.y += state->offset.y;
    recordPosition.z += state->offset.z;

    output->x += recordPosition.x;
    output->y += initialState->offset.y;
    output->z += recordPosition.z;
}

/* --- 0x8001E3D8: transform a point by a battle actor and its current record --- */

/*
 * Departure from the decomp: the battle object's state keeps retail layout
 * (battle_object.h), so its record table (+0x154) is a guest address; the state
 * itself is the object's host pointer at +0x50 and the object is the task's slot 0
 * at host +0x28 (task.h), where the decomp's views put them.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * Rotates `input` into `output` by the object's rotation (battle_point_rotate_degrees), then adds
 * the position of the object's current record (1-based index at +0x14 into the
 * state's record table), rotated the same way and offset by the object's position
 * (+0x1C).
 */

void battle_actor_transform_point_by_record(Vec3f *input, Vec3f *output, SkiesTask *object)
{
    Vec3f recordPosition;
    PositionRecord *record;
    PositionState *state = ((PositionState *)TASK_SLOT0(object));

    battle_point_rotate_degrees(input, output, state->rotation);

    state = ((PositionState *)TASK_SLOT0(object));
    record = &((PositionRecord *)HOST(state->table->records))[state->recordNumber - 1];

    battle_point_rotate_degrees(&record->position, &recordPosition, state->rotation);
    recordPosition.x += state->offset.x;
    recordPosition.y += state->offset.y;
    recordPosition.z += state->offset.z;

    output->x += recordPosition.x;
    output->y += recordPosition.y;
    output->z += recordPosition.z;
}

/* --- 0x8001E4A0: transform a point by an object's rotation and add its position --- */

/*
 * battle_object_local_to_world: transform a point by an object's rotation and add its position.
 *
 * Game: rotates through the state at +0x28 and adds the floats at +0x1C to +0x24.
 * In: object, input, output.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_object_local_to_world(Vec3f *input, Vec3f *output, SkiesTask *object)
{
    TransformState *state = ((TransformState *)TASK_SLOT0(object));

    battle_point_rotate_degrees(input, output, state->rotation);
    output->x += state->offset.x;
    output->y += state->offset.y;
    output->z += state->offset.z;
}

/* --- 0x8001E50C: rotate a point around an object's position --- */

/*
 * battle_object_rotate_about_pivot: rotate a point around an object's position.
 *
 * Game: subtracts the position, rotates through the object's state and adds the position back.
 * In: object, input, output.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_object_rotate_about_pivot(Vec3f *input, Vec3f *output,
                 SkiesTask *object)
{
    Vec3f relative;
    TransformState *state = ((TransformState *)TASK_SLOT0(object));

    battle_vector_copy(input, &relative);
    relative.x -= state->offset.x;
    relative.y -= state->offset.y;
    relative.z -= state->offset.z;

    state = ((TransformState *)TASK_SLOT0(object));
    battle_point_rotate_degrees(&relative, output, state->rotation);
    output->x += state->offset.x;
    output->y += state->offset.y;
    output->z += state->offset.z;
}

/* --- 0x8001E5C8: copy a character's three-word vector at +0x28 --- */

static inline SkiesTask *battle_character_copy_rotation_find_object(int value_wide)
{ s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 index;

    for (index = 0; index < 14; index++) {
        SkiesTask *object = ((SkiesTask * *)&battle_character_tasks)[index];

        if (object != 0 && ((BattleObject *)TASK_SLOT0(object))->state->slot == value) {
            return ((SkiesTask * *)&battle_character_tasks)[index];
        }
    }

    return 0;
}

/*
 * battle_character_copy_rotation: copy a character's three-word vector at +0x28.
 *
 * Game: resolves the character by state id (or the first with id 0) and copies the vector; clears
 *   the output when none. The registry is the 14 battle character objects of battle_character_tasks, looked
 *   up by the signed id byte of their state, falling back to id 0.
 * In: id, output.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_character_copy_rotation(u32 *output, int index_wide)
{ s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *object = battle_character_copy_rotation_find_object(index);

    object = object != 0 ? object : battle_character_copy_rotation_find_object(0);
    if (object == 0) {
        output[0] = 0;
        output[1] = 0;
        output[2] = 0;
    }

    battle_vector_copy_words(((BattleObject *)TASK_SLOT0(object))->ref.rotation_words, output);
}

/* --- 0x8001E6DC: copy a character's position --- */

static inline BattleCharacterCopyPositionObject *battle_character_copy_position_find_object(int value_wide)
{ s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 index;

    for (index = 0; index < 14; index++) {
        BattleCharacterCopyPositionObject *object = ((BattleCharacterCopyPositionObject * *)&battle_character_tasks)[index];

        if (object != 0 && object->middle_24->state->slot == value) {
            return ((BattleCharacterCopyPositionObject * *)&battle_character_tasks)[index];
        }
    }

    return 0;
}

/*
 * battle_character_copy_position: copy a character's position.
 *
 * Game: resolves the character by id and copies its position vector. The registry is the 14 battle
 *   character objects of battle_character_tasks, looked up by the signed id byte of their state, falling
 *   back to id 0.
 * In: id, output.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_character_copy_position(Vec3f *destination, int index_wide)
{ s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleCharacterCopyPositionObject *object;

    object = battle_character_copy_position_find_object(index);
    object = object != 0 ? object : battle_character_copy_position_find_object(0);

    if (object == 0) {
        destination->x = 0.0f;
        destination->y = 0.0f;
        destination->z = 0.0f;
    } else {
        battle_vector_copy(&object->middle_24->state->position_13C,
                    destination);
    }
}

/* --- 0x8001E7F8: transform a character's local position to the world --- */

static inline BattleCharacterLocalPositionToWorldObject *battle_character_local_position_to_world_find_object(int value_wide)
{ s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 index;

    for (index = 0; index < 14; index++) {
        BattleCharacterLocalPositionToWorldObject *object = ((BattleCharacterLocalPositionToWorldObject * *)&battle_character_tasks)[index];

        if (object != 0 && object->middle_24->state->slot == value) {
            return ((BattleCharacterLocalPositionToWorldObject * *)&battle_character_tasks)[index];
        }
    }

    return 0;
}

/*
 * battle_character_local_position_to_world: transform a character's local position to the world.
 *
 * Game: resolves the character by id and transforms its local position into the output. The
 *   registry is the 14 battle character objects of battle_character_tasks, looked up by the signed id byte
 *   of their state, falling back to id 0.
 * In: id, output.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_character_local_position_to_world(Vec3f *output, int index_wide)
{ s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleCharacterLocalPositionToWorldObject *object = battle_character_local_position_to_world_find_object(index);

    object = object != 0 ? object : battle_character_local_position_to_world_find_object(0);
    if (object == 0) {
        float zero = 0.0f;

        output->x = zero;
        output->y = zero;
        output->z = zero;
    } else {
        battle_vector_copy(&object->middle_24->ref.position, output);
    }
}

/* --- 0x8001E910: is the actor's current move finished --- */

#define ENTRIES(state) ((BattleActorMoveFinishedEntry *)HOST((state)->entries_DC))

/*
 * Departure from the decomp: the
 * battle globals battle_state keep their retail layout (src/game/include/battle_globals.h), so
 * the common.std entry table at +0x10 and its match tree at +0x184 are guest addresses
 * (guest.h), converted with HOST() for battle_match_dispatch_list_nodes. The battle state keeps retail
 * layout (decision 0010): its .std entry list at +0xDC is a guest address too; declared
 * as a pointer it moved the index and every later field on the host. The battle object
 * (slot 0, task.h) and its state pointer at host +0x50 are where the decomp's views put
 * them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Modes 0x15/0x16 count 100 frames and then, for a flagged actor, run match (30, 43) on
 * the common.std table; modes 0x10/0x17 wait for battle_resources_ready and the actor's +0x70.
 * Otherwise steps the position by the velocity (scaled in mode 0x13) towards the target
 * when the current .std entry asks for it, and reports 0, 1 or 2 from the entry's
 * flags.
 */

/* The state's .std entry list, a guest address at +0xDC. */

s32 battle_actor_move_finished(SkiesTask *task)
{
    BattleActorMoveFinishedOwner *owner = ((BattleActorMoveFinishedOwner *)TASK_SLOT0(task));
    BattleActorMoveFinishedState *state = owner->state_4C;
    Vec3f delta;
    s32 done;

    switch (state->mode_06) {
    case 0x15:
    case 0x16:
        if (state->counter_1F8 == 0) {
            state->counter_1F8 = 100;
            done = 0;
        } else {
            state->counter_1F8--;
            if (state->counter_1F8 == 0) {
                done = 1;
            } else {
                done = 0;
            }
        }
        if ((s8)done != 0) {
            if ((state->flags_50 & 0x00800000) != 0 && (state->flags_50 & 0x00020000) == 0) {
                battle_match_dispatch_list_nodes(task, 30, 43, HOST(battle_state.common_entries), HOST(battle_state.common_match_tree));
            }
        }
        return done;
    case 0x10:
    case 0x17:
        if (battle_resources_ready() != 0 && state->field_70 != 0) {
            return 1;
        }
        return 0;
    case 0x13:
        delta.x = 0.5f * state->velocity_104.x;
        delta.y = 0.5f * state->velocity_104.y;
        delta.z = 0.5f * state->velocity_104.z;
        break;
    default:
        delta.x = state->velocity_104.x;
        delta.y = state->velocity_104.y;
        delta.z = state->velocity_104.z;
        break;
    }

    if ((state->flags_50 & 0x00010000) != 0) {
        return 1;
    }

    if (state->field_70 != 0) {
        if ((ENTRIES(state)[state->index_E4].flags_08 & 0x08000000) != 0) {
            return ((ENTRIES(state)[state->index_E4].flags_08 >> 25) & 1) + 1;
        }
        if ((ENTRIES(state)[state->index_E4].flags_08 & 0x01000000) != 0 ||
            (state->flags_F0 & 0x20000000) != 0) {
            if (vec3_step_xz_toward_targets(&owner->position_1C, &delta, state->target_x_110, state->target_z_118) != 0) {
                return ((ENTRIES(state)[state->index_E4].flags_08 >> 25) & 1) + 1;
            }
            return 0;
        }
        return 1;
    }

    if ((ENTRIES(state)[state->index_E4].flags_08 & 0x01000000) != 0) {
        if (vec3_step_xz_toward_targets(&owner->position_1C, &delta, state->target_x_110, state->target_z_118) != 0) {
            return ((ENTRIES(state)[state->index_E4].flags_08 >> 25) & 1) + 1;
        }
        return 0;
    }
    return 0;
}

/* --- 0x8001EB6C: test an object's state against five values --- */

/*
 * battle_object_state_in_set_4_5_8_15_24: test an object's state against five values.
 *
 * Game: true for states 4, 5, 8, 15 and 24 (the s16 at +6).
 * In: the object.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_object_state_in_set_4_5_8_15_24(BattleObjectStateInSet4581524Object *object) {
    switch (object->state_06) {
    case 4:
    case 5:
    case 8:
    case 15:
    case 24:
        return 1;
    default:
        return 0;
    }
}

/* --- 0x8001EBA4: start a battle actor's motion for a record --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout (battle_object.h), so its
 * record table (+0xDC) is a guest address, where the decomp's view put a host
 * pointer at +0xE0 and moved the flags after it.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Returns 0 when the state's current record (+0x64) is already `mode`. Else takes
 * the motion value of record `mode` (or of the alternate record +0x204 for kinds 2
 * and 7 when set), scales its speed by the record's value (5 when below 1 and flag
 * 0x40000 of +0xF0 is set), starts the motion (battle_character_blend_into_motion); on success sets flag
 * 0x80000000 of +0xEC and runs battle_state_unwrap_rotation_keys. Resets the current record to -1 and
 * returns 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Same ABI as the battle_character_blend_into_motion definition (middle, index, entry, variant, first, speed);
   this unit declares the float arguments first, which sets their evaluation order. */

int battle_actor_start_motion(SkiesTask *root, int mode_wide) {
    s16 mode = (s16)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleActorStartMotionMiddle *middle = ((BattleActorStartMotionMiddle *)TASK_SLOT0(root));
    BattleActorStartMotionState *state = middle->state_4C;
    BattleActorStartMotionRecord *records = (BattleActorStartMotionRecord *)HOST(state->records_DC);
    s16 value;
    f32 scale;

    if (state->value_64 == mode) {
        return 0;
    }

    if ((state->type_06 == 2 || state->type_06 == 7) && state->alternate_204 != 0) {
        value = records[state->alternate_204].value_06;
    } else {
        value = records[mode].value_06;
    }

    scale = records[mode].value_10;
    if (scale < 1.0f && (state->flags_F0 & 0x40000)) {
        scale = 5.0f;
    }
    if (battle_character_blend_into_motion(middle, value, records[mode].field_00, records[mode].field_0C,
                    0.0f, 1.0f / scale) != 0) {
        state->flags_EC |= 0x80000000;
        battle_state_unwrap_rotation_keys(root);
    }
    state->value_64 = -1;
    return 1;
}

/* --- 0x8001ECB4: choose a battle actor's record for a motion kind --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout (battle_object.h), so
 * its +0x5C record and its record table (+0xDC) are guest addresses, where the
 * decomp's view put host pointers that moved every later field.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Finds the first record (up to the type-3 terminator) of `kind` (0x16 counts as
 * 0x15) and, when `value` is not negative, that value. Returns 0 when there is
 * none, when battle_actor_state_allows_mode refuses, or when the state has a +0x5C record and its
 * current record (+0x64) is already battle_character_action_motion_id's choice. Kinds 2 and 7 use the
 * override record (+0x204) when set. Returns 2 with the index in `*out` when the
 * record's weight differs from lbl_803482D0 or flag 0x40000 of +0xF0 is set, else
 * 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline s16 battle_actor_choose_record_for_motion_find(BattleActorChooseRecordForMotionState *state, int kind_wide, int value_wide)
{
    s16 kind = (s16)kind_wide; s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleActorChooseRecordForMotionRecord *records;
    s16 i;

    records = (BattleActorChooseRecordForMotionRecord *)HOST(state->records_DC);
    for (i = 0; records[i].type_02 != 3; i++) {
        if (((BattleActorChooseRecordForMotionRecord *)HOST(state->records_DC))[i].kind_00 == kind) {
            if (value >= 0) {
                if (((BattleActorChooseRecordForMotionRecord *)HOST(state->records_DC))[i].value_0C == value) {
                    return i;
                }
            } else {
                return i;
            }
        }
    }
    return -1;
}

s32 battle_actor_choose_record_for_motion(SkiesTask *object, int kind_wide, s16 *out, int value_wide)
{
    s16 kind = (s16)kind_wide; s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleActorChooseRecordForMotionState *state;
    s16 index;
    s16 result;
    f32 weight;

    state = ((BattleActorChooseRecordForMotionMiddle *)TASK_SLOT0(object))->state_4C;
    if (kind == 0x16) {
        kind = 0x15;
    }
    index = battle_actor_choose_record_for_motion_find(state, kind, value);
    if (index < 0) {
        return 0;
    }
    if (battle_actor_state_allows_mode(object) != 0) {
        return 0;
    }
    result = ((s16 (*)(SkiesTask *, s16, s16))battle_character_action_motion_id)(object, kind, value);
    if (state->owner_5C != 0 && state->current_64 == result) {
        return 0;
    }
    if (kind == 2 || kind == 7) {
        if (state->override_204 != 0) {
            index = state->override_204;
        }
    }
    weight = ((BattleActorChooseRecordForMotionRecord *)HOST(state->records_DC))[index].weight_10;
    if (weight != 0.0f || (state->flags_F0 & 0x40000)) {
        *out = index;
        return 2;
    }
    return 1;
}

/* --- 0x8001EE24: find a battle actor's target position --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout (battle_object.h), so its record table
 * (+0xDC) is a guest address, where the decomp's view put a host pointer that moved
 * the route index (+0xE4) and the owner word (+0x1DC).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Without an owner (+0x1DC) defers to battle_actor_find_or_free_entry. In battle phase 8 aims at the
 * target actor's position (lifted by lbl_803482D0) scaled from the actor by
 * lbl_803482FC. Otherwise by kind (+0x06): stage spots for kinds 6 and 0x13; for
 * kind 2 the origin when the current record (+0xE4) has flag 0x10000, else the grid
 * target's position in modes 2 and 3; the target actor's position for kinds 4, 5, 8
 * and (when battle_move_targeting_code allows) 0x10, 0x15..0x18, 0x1D; the leader's position for
 * kinds 9..0xB, 0xD, 0x20. Returns 1 when it wrote a position, else 0.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Finds the actor with this id in the actor table, else the first free entry. */
static inline BattleActorFindTargetPositionObject *battle_actor_find_target_position_find(BattleActorFindTargetPositionObject **slot, int id_wide)
{
    s8 id = (s8)id_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleActorFindTargetPositionObject **cursor = slot;
    BattleActorFindTargetPositionObject *found;
    s8 i;

    for (i = 0; i < 14; cursor++, i++) {
        if (*cursor != 0 && (*cursor)->inner_24->state_4C->id_00 == id) {
            found = ((BattleActorFindTargetPositionObject * *)&battle_character_tasks)[i];
            goto done;
        }
    }
    found = 0;
done:
    if (found != 0) {
        return found;
    }
    for (i = 0; i < 14; slot++, i++) {
        if (*slot != 0 && (*slot)->inner_24->state_4C->id_00 == 0) {
            return ((BattleActorFindTargetPositionObject * *)&battle_character_tasks)[i];
        }
    }
    return 0;
}

s32 battle_actor_find_target_position(BattleActorFindTargetPositionObject *object, Vec3f *out)
{
    BattleActorFindTargetPositionInner *inner = object->inner_24;
    BattleActorFindTargetPositionState *state = object->inner_24->state_4C;
    BattleActorFindTargetPositionObject *found;
    Vec3f *position;
    Vec3f result;
    Vec3f delta;
    Vec3f target;
    Vec3f saved;
    Vec3f from;
    s32 ok;
    s32 kind;

    if (state->field_1DC == 0) {
        return battle_actor_find_or_free_entry(object, out);
    }
    if (current_battle_phase == 8) {
        found = battle_actor_find_target_position_find(((BattleActorFindTargetPositionObject * *)&battle_character_tasks), state->target_04);
        position = &inner->position_1C;
        battle_vector_copy(&found->inner_24->position_1C, &target);
        target.y += 0.0f;
        battle_vector_copy(position, &from);
        direction_angles_from_a_to_b(&delta, position, &target);
        ((void (*)(Vec3f *, Vec3f *, f32, Vec3f *))position_offset_along_angles)(&result, &target, 8.0f, &delta);
        battle_vector_copy(&result, &saved);
        battle_vector_copy(&result, out);
        return 1;
    }
    switch (state->kind_06) {
    default:
        return 0;
    case 6:
    case 0x13:
        out->x = battle_setup.slots[state->id_00].x;
        out->z = battle_setup.slots[state->id_00].z;
        out->y = 0.0f;
        return 1;
    case 2:
        if (((BattleActorFindTargetPositionRoute *)HOST(state->routes_DC))[state->route_E4].flags_08 & 0x10000) {
            out->z = 0.0f;
            out->y = 0.0f;
            out->x = 0.0f;
            return 1;
        }
        if (state->mode_20 == 2 || state->mode_20 == 3) {
            found = battle_actor_find_target_position_find(((BattleActorFindTargetPositionObject * *)&battle_character_tasks), battle_slots[state->id_00].value_0D);
            battle_vector_copy(&found->inner_24->position_1C, out);
            return 1;
        }
        return 0;
    case 0x10:
    case 0x15:
    case 0x16:
    case 0x17:
    case 0x18:
    case 0x1D:
        kind = (u8)battle_move_targeting_code(inner->state_4C->id_00);
        switch (kind) {
        case 1:
        case 3:
            ok = 1;
            break;
        default:
            if (kind >= 0x20 && kind < 0x40) {
                ok = 1;
            } else if (kind >= 0x60 && kind < 0xC8) {
                ok = 1;
            } else {
                ok = 0;
            }
            break;
        }
        if (!ok) {
            return 0;
        }
    case 4:
    case 5:
    case 8:
        found = battle_actor_find_target_position_find(((BattleActorFindTargetPositionObject * *)&battle_character_tasks), object->inner_24->state_4C->target_04);
        battle_vector_copy(&found->inner_24->position_1C, out);
        return 1;
    case 9:
    case 0xA:
    case 0xB:
    case 0xD:
    case 0x20:
        found = battle_actor_find_target_position_find(((BattleActorFindTargetPositionObject * *)&battle_character_tasks), inner->state_4C->leader_48);
        battle_vector_copy(&found->inner_24->position_1C, out);
        return 1;
    }
}

/* --- 0x8001F3F0: finds the actor with this id in the actor table, else the first free entry --- */

/* Finds the actor with this id in the actor table, else the first free entry. */
static inline BattleActorFindOrFreeEntryObject *battle_actor_find_or_free_entry_find(BattleActorFindOrFreeEntryObject **slot, int id_wide)
{ s8 id = (s8)id_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleActorFindOrFreeEntryObject **cursor = slot;
    BattleActorFindOrFreeEntryObject *found;
    s8 i;

    for (i = 0; i < 14; cursor++, i++) {
        if (*cursor != 0 && (*cursor)->inner_24->state_4C->id_00 == id) {
            found = ((BattleActorFindOrFreeEntryObject * *)&battle_character_tasks)[i];
            goto done;
        }
    }
    found = 0;
done:
    if (found != 0) {
        return found;
    }
    for (i = 0; i < 14; slot++, i++) {
        if (*slot != 0 && (*slot)->inner_24->state_4C->id_00 == 0) {
            return ((BattleActorFindOrFreeEntryObject * *)&battle_character_tasks)[i];
        }
    }
    return 0;
}

s32 battle_actor_find_or_free_entry(BattleActorFindOrFreeEntryObject *object, Vec3f *out)
{
    BattleActorFindOrFreeEntryInner *inner = object->inner_24;
    BattleActorFindOrFreeEntryState *state = object->inner_24->state_4C;
    BattleActorFindOrFreeEntryObject *found;
    Vec3f offset;
    u32 rotation[3];

    switch (state->kind_06) {
    default:
        return 0;
    case 6:
    case 0x13:
        if (state->x_F8 == inner->position_1C.x && state->z_100 == inner->position_1C.z) {
            if (pad_inputs[2].flags_00 & 0x40) {
                vector_z_rotate_by_mode(&offset, 0, 0.1f, 90.0f, 30.0f);
            } else {
                vector_z_rotate_by_mode(&offset, 0, 0.1f, 45.0f, 40.0f);
            }
            rotation[0] = 0;
            offset.y += 10.0f;
            rotation[1] = 0;
            rotation[2] = 0;
            battle_point_rotate_degrees(&offset, out, rotation);
            out->x += inner->position_1C.x;
            out->y += inner->position_1C.y;
            out->z += inner->position_1C.z;
        } else {
            out->x = state->x_F8;
            out->y = inner->position_1C.y;
            out->z = state->z_100;
        }
        break;
    case 2:
        if (pad_inputs[2].flags_00 & 0x40) {
            found = battle_actor_find_or_free_entry_find(((BattleActorFindOrFreeEntryObject * *)&battle_character_tasks), state->target_04);
            battle_vector_copy(&found->inner_24->position_1C, out);
        } else {
            return 0;
        }
        break;
    case 4:
    case 5:
    case 8:
    case 0x10:
    case 0x15:
    case 0x16:
    case 0x17:
    case 0x18:
    case 0x1D:
        found = battle_actor_find_or_free_entry_find(((BattleActorFindOrFreeEntryObject * *)&battle_character_tasks), inner->state_4C->target_04);
        battle_vector_copy(&found->inner_24->position_1C, out);
        break;
    case 9:
    case 0xA:
    case 0xB:
    case 0xD:
    case 0x20:
        found = battle_actor_find_or_free_entry_find(((BattleActorFindOrFreeEntryObject * *)&battle_character_tasks), inner->state_4C->leader_48);
        battle_vector_copy(&found->inner_24->position_1C, out);
        break;
    }
    return 1;
}

/* --- 0x8001F814: turn one character toward another --- */

static inline SkiesTask *find_actor(int id_wide)
{ s8 id = (s8)id_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 index;

    for (index = 0; index < 14; index++) {
        SkiesTask *candidate = ((SkiesTask * *)&battle_character_tasks)[index];

        if (candidate != 0 && ((BattleObject *)TASK_SLOT0(candidate))->state->slot == id) {
            return ((SkiesTask * *)&battle_character_tasks)[index];
        }
    }
    return 0;
}

static inline SkiesTask *find_actor_or_default(int id_wide)
{ s8 id = (s8)id_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *selected = find_actor(id);

    return selected != 0 ? selected : find_actor(0);
}

/*
 * battle_character_face_character: turn one character toward another.
 *
 * Game: resolves both ids and, when the first is in the eligible state, sets its angle from the
 *   second's position. The registry is the 14 battle character objects of battle_character_tasks, looked up
 *   by the signed id byte of their state, falling back to id 0.
 * In: two ids.
 * Out: none.
 * Side effects: writes the first character's angle.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_character_face_character(int first_id_wide, int second_id_wide)
{ s8 first_id = (s8)first_id_wide; s8 second_id = (s8)second_id_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *first = find_actor_or_default(first_id);

    if (battle_actor_classify_state_record(((BattleObject *)TASK_SLOT0(first))->state) == 0) {
        SkiesTask *second = find_actor_or_default(second_id);

        ((BattleObject *)TASK_SLOT0(first))->ref.rotation[1] =
            battle_heading_to_point((f32 *)((BattleObject *)TASK_SLOT0(first)),
                        ((BattleObject *)TASK_SLOT0(second))->ref.position.x,
                        ((BattleObject *)TASK_SLOT0(second))->ref.position.z);
    }
}

/* --- 0x8001FA18: transfer vectors and a word from the current scene node to the target --- */

/*
 * Departure from the decomp: both nodes are battle actor tasks whose slot 0 (the
 * battle object) is at host +0x28, as the host header (task.h) has it, where the
 * decomp reads retail +0x24. The battle object keeps its state as a host pointer at
 * +0x50, where the decomp reads retail +0x4C (battle_object.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010.
 *
 * Copies the current state's vectors at +0x110, +0x104 and +0x11C to the target's;
 * with bit 0x200 of the current state's +0xF0 also copies the current object's word
 * +0x2C to the target object. Returns 1 when bit 0x400 is set there, else 0.
 */

int battle_scene_node_transfer_to_target(SceneNode *current, SceneNode *target)
{
    SceneState *target_state;
    SceneState *current_state;
    void *target_inner;
    void *current_inner;

    target_inner = ((SkiesTask *)target)->slots[0];
    current_inner = ((SkiesTask *)current)->slots[0];
    target_state = (SceneState *)BATTLE_OBJECT_STATE(target_inner);
    current_state = (SceneState *)BATTLE_OBJECT_STATE(current_inner);

    battle_vector_copy((u8 *)current_state + 0x110,
                (u8 *)target_state + 0x110);
    battle_vector_copy((u8 *)current_state + 0x104,
                (u8 *)target_state + 0x104);
    battle_vector_copy((u8 *)current_state + 0x11C,
                (u8 *)target_state + 0x11C);

    if ((*(u32 *)((u8 *)current_state + 0xF0) & 0x200) != 0) {
        *(u32 *)((u8 *)target_inner + 0x2C) =
            *(u32 *)((u8 *)((SkiesTask *)current)->slots[0] + 0x2C);
    }

    if ((*(u32 *)((u8 *)current_state + 0xF0) & 0x400) == 0) {
        return 0;
    }
    return 1;
}

/* --- 0x8001FABC: turn a battle actor toward its target --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout (battle_object.h), so its record table
 * (+0xDC) is a guest address, where the decomp's view put a host pointer that moved
 * every later field (the record index, flags, target and turn values).
 * u16_scale_to_float_wrapped is declared with the u16 its definition takes, so the angle is
 * truncated as retail's callee did (the host callee does not narrow it).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Gets the actor's target position (battle_actor_find_target_position; 0 when none) and stores it in the
 * state (+0x110). Returns 0 when the current record (+0xE4) has flag 0x10000000,
 * the state has flag 0x800000 of +0xEC, battle_actor_classify_state_record refuses, or the actor is
 * already there. Computes the heading to the target (away from it for record kind
 * 0x13), sets the step from the speed when the record or the state asks for it,
 * faces the origin for flag 0x10000, and for kinds 0xB..0xD, 0x20 with flag
 * 0x40000000 stops. When the turn is below the limit (+0x128), or for kinds 9..0xD,
 * 0x20, sets the heading at once, sets flag 0x200 of +0xF0 and returns 0; else
 * stores the turn's from/to angles and rate and returns 1.
 */

s32 battle_actor_turn_toward_target(SkiesTask *task)
{
    BattleActorTurnTowardTargetState *state;
    BattleActorTurnTowardTargetOwner *owner;
    s32 heading;
    s16 kind;
    s32 initial;
    Vec3f target;
    f32 delta;

    owner = ((BattleActorTurnTowardTargetOwner *)TASK_SLOT0(task));
    state = owner->state_4C;

    if (battle_actor_find_target_position(task, &target) == 0) {
        return 0;
    }
    battle_vector_copy(&target, &state->target_110);

    if ((((BattleActorTurnTowardTargetEntry *)HOST(state->entries_DC))[state->index_E4].flags_08 & 0x10000000) != 0 ||
        (state->flags_EC & 0x00800000) != 0 || battle_actor_classify_state_record(state) != 0) {
        return 0;
    }
    if (target.x == owner->x_1C && target.z == owner->z_24) {
        return 0;
    }

    kind = ((BattleActorTurnTowardTargetEntry *)HOST(state->entries_DC))[state->index_E4].kind_00;
    heading = battle_heading_to_point((f32 *)owner, target.x, target.z);
    initial = heading;
    switch (kind) {
    case 0x13:
        heading = heading_between_xz_points(target.x, target.z, owner->x_1C, owner->z_24);
        break;
    }

    if ((((BattleActorTurnTowardTargetEntry *)HOST(state->entries_DC))[state->index_E4].flags_08 & 0x01000000) != 0 ||
        (state->flags_F0 & 0x20000000) != 0) {
        switch (state->mode_06) {
        case 0x13:
            battle_vector_from_angle(&state->step_104.x, state->fast_130, initial);
            break;
        default:
            battle_vector_from_angle(&state->step_104.x, state->speed_12C, initial);
            break;
        }
    }

    if ((((BattleActorTurnTowardTargetEntry *)HOST(state->entries_DC))[state->index_E4].flags_08 & 0x00010000) != 0) {
        heading = battle_heading_to_point((f32 *)owner, 0.0f, 0.0f);
    }

    switch (kind) {
    case 0xB:
    case 0xC:
    case 0xD:
    case 0x20:
        if ((state->flags_F0 & 0x40000000) != 0) {
            state->flags_F0 |= 0x200;
            return 0;
        }
        break;
    }

    delta = u16_scale_to_float_wrapped(heading - owner->heading_2C);
    if (delta < 0.0f) {
        delta = -1.0f * delta;
    }
    if (delta < state->limit_128) {
        owner->heading_2C = heading;
        state->flags_F0 |= 0x200;
        return 0;
    }

    switch (kind) {
    case 0x9:
    case 0xA:
    case 0xB:
    case 0xC:
    case 0xD:
    case 0x20:
        state->from_11C = u16_scale_to_float_wrapped(owner->heading_2C);
        state->to_120 = u16_scale_to_float_wrapped(heading);
        state->rate_124 = 0.0f;
        owner->heading_2C = heading;
        state->flags_F0 |= 0x200;
        return 0;
    }

    state->from_11C = u16_scale_to_float_wrapped(owner->heading_2C);
    state->to_120 = u16_scale_to_float_wrapped(heading);
    battle_headings_to_common_range(&state->from_11C, &state->to_120);
    if (state->to_120 - state->from_11C < 0.0f) {
        state->rate_124 = -1.0f * state->limit_128;
    } else {
        state->rate_124 = state->limit_128;
    }
    return 1;
}

/* --- 0x8001FD7C: face a battle actor to the origin when its record asks --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout (battle_object.h),
 * so its record table (+0xDC) is a guest address, where the decomp's view put a
 * host pointer that moved the record index (+0xE4).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the actor's current record (+0xE4) has flag 0x10000, sets the actor's
 * heading (+0x2C) to face the origin (battle_heading_to_point).
 */

void battle_actor_face_origin(SkiesTask *object) {
    BattleActorFaceOriginMiddle *middle = ((BattleActorFaceOriginMiddle *)TASK_SLOT0(object));
    BattleActorFaceOriginState *state = middle->state_4C;

    if (((BattleActorFaceOriginRecord *)HOST(state->records_DC))[state->index_E4].flags_08 & 0x10000) {
        middle->result_2C =
            battle_heading_to_point((f32 *)middle, 0.0f, 0.0f);
    }
}

/* --- 0x8001FDD8: find a battle actor's record by id and sub value --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout (battle_object.h), so its
 * record table (+0xDC) is a guest address.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Walks the state's 0x18-byte records up to the kind-3 terminator and returns the
 * index of the first with id `id` (and, when `sub` is not negative, sub value `sub`
 * at +0x0C), else -1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 battle_actor_find_record(BattleActorFindRecordObject *object, int id_wide, int sub_wide)
{
    s16 id = (s16)id_wide; s16 sub = (s16)sub_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 offset;
    BattleActorFindRecordEntry *entry;
    u8 *base;
    s32 i;

    i = 0;
    base = (u8 *)HOST(object->table_4C->entries_DC);
    offset = 0;
    entry = (BattleActorFindRecordEntry *)base;
    while (entry->kind_02 != 3) {
        BattleActorFindRecordEntry *row = (BattleActorFindRecordEntry *)(base + offset);
        if (id == row->id_00) {
            if (sub >= 0) {
                if (sub == row->sub_0C) {
                    return i;
                }
            } else {
                return i;
            }
        }
        offset += 0x18;
        entry++;
        i++;
    }
    return -1;
}

/* --- 0x8001FE44: create a battle character object from its .std records --- */

#define PAYLOAD(node) ((Payload *)(node)->slots[0])

/*
 * Departure from the decomp: the object is the host battle object (battle_object.h), allocated at
 * sizeof(BattleObject) instead of retail 0x58, with the model reference in retail
 * layout (its handle word a guest address) and the state as a host pointer at +0x50.
 * The 0x29C state keeps retail layout, so the records and the parent task it stores
 * are guest addresses. The parent comes from the battle globals' retail +0x08 word
 * (battle_state, a guest address). The input is the retail .std record
 * (BattleStdRecord, battle_resource.h), whose call pair and records are guest
 * addresses; the model reference's handle is a host registry node
 * (BattleResourceNode), whose name (retail +0x0C) is at host +0x10, so the decomp's
 * name bytes at retail +13..+16 are name_10[1..4].
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * Finds the first record of type 0 (spinning on none, as retail does), creates a task
 * whose callback battle_task_kind_callback picks for the record's slot, allocates the object, copies
 * the descriptor's model reference into it and allocates the state, which takes the
 * records, the record's two scale values and flag 0x200000 from record flag 0x400000.
 * Slot 0x11 is registry entry 13 (kind 13, id 0); any other slot takes the first free
 * entry of the twelve, records the globals' parent task and inherits its kind and id,
 * or, with no parent, parses the id from the model name's digits at +14..+16 (+0x80
 * for a 'g'/'G' variant at +13).
 */

/* The .std record (retail, battle_resource.h): +0x04 the {node, model reference}
 * pair (a guest address), +0x0C the records (a guest address). */
/* The battle globals keep retail layout (decision 0010): +0x08 is a guest address. */

static inline s16 first_record(Record *record)
{
    s16 i;
    i = 0;
    for (;;) {
        if (record->type == 3) break;
        if (record->type == 0) return i;
        record++;
        i++;
    }
    return -1;
}

void battle_character_create_object(Input *input)
{
    Record *records;
    s16 index;
    Node *node;
    Payload *payload;
    BattleCharacterCreateObjectState *state;
    s16 slot;
    s8 i;
    char digits[4];
    int id;
    Descriptor *descriptor;

    descriptor = (Descriptor *)HOST(input->call_04);
    records = (Record *)HOST(input->records_0C);
    index = first_record(records);
    while (index < 0) {}
    slot = records[index].slot;
    node = task_set_task(task_layer4, battle_task_kind_callback(slot));
    arena_allocate_filled(&node->slots[0], sizeof(Payload), 0);
    payload = PAYLOAD(node);
    payload->ref = *(Header *)descriptor->lookup_08;
    arena_allocate_filled(&payload->state, 0x29C, 0);
    state = payload->state;
    state->records = GUEST(records);
    state->value_128 = records[index].second;
    state->value_12C = records[index].first;
    if (records[index].flags & 0x400000) state->flags_EC |= 0x200000;
    switch (slot) {
    case 0x11:
        ((Node * *)&battle_character_tasks)[13] = node;
        state->slot = 13;
        state->id_02 = 0;
        break;
    default:
        for (i = 0; i < 12; i++) {
            if (((Node * *)&battle_character_tasks)[i] == 0) {
                ((Node * *)&battle_character_tasks)[i] = node;
                break;
            }
        }
        state->owner_1DC = battle_state.current_character_task;
        if (state->owner_1DC) {
            ParentState *parent;
            parent = (ParentState *)((Node *)HOST(state->owner_1DC))->slots[0];
            state->slot = parent->kind;
            state->id_02 = parent->id;
        } else {
            char *name;
            name = ((BattleResourceNode *)HOST(PAYLOAD(node)->ref.resource_node))->name_10;
            digits[0] = name[2];
            digits[1] = name[3];
            digits[2] = name[4];
            digits[3] = 10;
            id = fn_8025F1F4(digits);
            switch ((s8)((BattleResourceNode *)HOST(PAYLOAD(node)->ref.resource_node))->name_10[1]) {
            case 'g': case 'G': id += 0x80; break;
            }
            state->id_02 = id;
        }
        break;
    }
}

/* --- 0x80020060: find the first type-0 record of an action record table --- */

/* Returns the index of the first 0x18-byte action record of type 0, or -1
   when the type-3 terminator comes first. */
/*
 * battle_record_table_first_type0: find the first type-0 record of an action record table.
 *
 * Game: walks 0x18-byte records; -1 when the type-3 terminator comes first.
 * In: the table.
 * Out: the index, or -1.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_record_table_first_type0(Entry *entry) {
    int index = 0;

    for (;;) {
        s16 kind = entry->kind;

        if (kind == 3) {
            break;
        }

        if (kind == 0) {
            return index;
        }

        entry++;
        index++;
    }

    return -1;
}

/* --- 0x80020094: find a battle actor's record for a motion kind and pick its callback --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout
 * (battle_object.h), so its record table (+0xDC) and its callback (+0xE0, a
 * function from battle_kind_task_callbacks stored as its retail address, as battle_party_character_frame_task calls it)
 * are guest addresses, where the decomp's view put host pointers that moved the
 * flags (+0xEC).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Finds the first record (up to the type-3 terminator) of `kind` (0x16 counts as
 * 0x15; kinds 0x18, 0x1D, 0x1E also match `value` at +0x0C) and returns its index;
 * unless `flag` is set, stores the callback for it in the state (+0xE0):
 * battle_kind_task_callbacks[slot +0x04], or a fixed one for kinds 9, 0xA and 0xE (with `flag`,
 * kind 0xE sets flag 2 of +0xEC instead). Without a record, kinds 0xE and 0x25
 * store their fixed callback and return 0; else returns -1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s16 battle_actor_find_record_with_callback(BattleActorFindRecordWithCallbackMiddle *middle, int kind_wide, int value_wide, int flag_wide)
{
    /* skies: narrowed on entry, as on PowerPC */
    s16 kind = (s16)kind_wide;
    s16 value = (s16)value_wide;
    s8 flag = (s8)flag_wide;
    s16 i;
    BattleActorFindRecordWithCallbackState *state;
    BattleActorFindRecordWithCallbackRecord *records;

    i = 0;
    state = middle->state_4C;
    if (kind == 0x16) {
        kind = 0x15;
    }
    records = (BattleActorFindRecordWithCallbackRecord *)HOST(state->records_DC);
    for (; records[i].type_02 != 3; i++) {
        if (records[i].kind_00 == kind) {
            switch (kind) {
            case 0x18:
            case 0x1D:
            case 0x1E:
                if (records[i].value_0C != value) {
                    continue;
                }
                if (flag == 0) {
                    state->resource_E0 = GUEST(battle_task_kind_callback(records[i].slot_04));
                }
                return i;
            case 0x0E:
                if (flag == 0) {
                    state->resource_E0 = GUEST(battle_task_kind_callback(0x0D));
                } else {
                    state->flags_EC |= 2;
                }
                return i;
            case 0x09:
                if (flag == 0) {
                    state->resource_E0 = GUEST(battle_task_kind_callback(0x0B));
                }
                return i;
            case 0x0A:
                if (flag == 0) {
                    state->resource_E0 = GUEST(battle_task_kind_callback(0x0C));
                }
                return i;
            default:
                if (flag == 0) {
                    state->resource_E0 = GUEST(battle_task_kind_callback(records[i].slot_04));
                }
                return i;
            }
        }
    }
    if (kind == 0x0E && flag == 0) {
        state->resource_E0 = GUEST(battle_task_kind_callback(0x0D));
        return 0;
    }
    if (kind == 0x25 && flag == 0) {
        state->resource_E0 = GUEST(battle_task_kind_callback(0x0E));
        return 0;
    }
    return -1;
}

/* --- 0x80020250: switch a battle object to an event --- */

/*
 * Departure from the decomp: the
 * battle task keeps its battle object at slot 0, host +0x28 (task.h), where the
 * decomp reads retail +0x24, and the object keeps its state as a host pointer at
 * +0x50 (battle_object.h), where the decomp reads retail +0x4C. The state's event
 * records (+0xDC) are a guest address (battle_object.h), read through HOST().
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header); Decision 0010.
 *
 * When the state takes the event (battle_actor_find_record_with_callback), records the previous and new event
 * and index, takes the event source's halfwords and, in battle mode 7, refreshes the
 * resources (battle_action_collect_candidates, battle_start_character_file_loader); then restarts the motion (battle_actor_derive_request_bits) and
 * returns 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline SkiesTask *battle_object_switch_to_event_find_object(int value_wide) {
    s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 i;
    for (i = 0; i < 14; i++) {
        SkiesTask *o = ((SkiesTask * *)&battle_character_tasks)[i];
        if (o && *(s8 *)((Middle *)TASK_SLOT0(o))->actor == value)
            return ((SkiesTask * *)&battle_character_tasks)[i];
    }
    return 0;
}
static inline SkiesTask *find_default(int value_wide) {
    s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *o = battle_object_switch_to_event_find_object(value);
    return o ? o : battle_object_switch_to_event_find_object(0);
}
int battle_object_switch_to_event(SkiesTask *object, int event_wide, int value_wide) {
    s16 event = (s16)event_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    Middle *middle = ((Middle *)TASK_SLOT0(object));
    u8 *actor = middle->actor;
    s16 index;
    if (*(u32 *)(actor + 0xEC) & 0x100) {
        if (event != 15)
            return 0;
        *(u32 *)(actor + 0xEC) &= ~0x100U;
    }
    index = ((s16 (*)(Middle *, s16, int, int))battle_actor_find_record_with_callback)(middle, event, 0, 0);
    if (index >= 0) {
        if (*(s16 *)(actor + 6) != event ||
            (((Event *)HOST(*(GuestPtr *)(actor + 0xDC)))[index].flags & 0x4000000)) {
            u8 *source;
            *(s16 *)(actor + 0x1C) = *(s16 *)(actor + 6);
            *(s16 *)(actor + 6) = event;
            *(s16 *)(actor + 8) = -1;
            *(s16 *)(actor + 0x12) = 0;
            *(s16 *)(actor + 0xE8) = *(s16 *)(actor + 0xE4);
            *(s16 *)(actor + 0xE4) = index;
            *(int *)(actor + 0x134) = 0;
            *(s16 *)(actor + 0x20C) = event;
            *(s16 *)(actor + 0x20E) = -1;
            *(s8 *)(actor + 0x48) = value;
            source = ((Middle *)TASK_SLOT0(find_default(value)))->actor;
            *(s16 *)(actor + 0x4A) = *(s16 *)(source + 6);
            *(s16 *)(actor + 0x4C) = *(s16 *)(source + 8);
            if (current_battle_phase == 7 && !(*(u32 *)(actor + 0xF0) & 0x8000)) {
                if (battle_action_collect_candidates(object, battle_resource_registry, event, -1))
                    battle_start_character_file_loader();
            }
            battle_actor_derive_request_bits(object);
            return 1;
        }
    }
    return 0;
}

/* --- 0x80020470: may the actor start an action of this mode --- */

/*
 * Departure from the decomp: the battle globals battle_state keep their retail layout
 * (src/game/include/battle_globals.h), so the task at +0x68 (the main task or the loader that
 * holds the claim) is a guest address (guest.h), only tested against 0 here; declared
 * as a pointer it moved the flags word to host +0x70. The battle object (slot 0,
 * task.h) and its state pointer at host +0x50 (decision 0010) are where the decomp's
 * views put them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Refuses while the actor is busy (battle_actor_pending_bit31_done), mode 0x0E under battle flag 0x20000,
 * an inactive or held actor, and the 0x100 hand-off except for mode 0x0F without battle
 * flag 0x100 (which clears it); with +0x68 set only modes 2 and 7 pass; without a
 * summon owner, state modes 0x1A..0x1C refuse.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

int battle_actor_may_start_action(SkiesTask *object, int mode_wide)
{
    s16 mode = (s16)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleActorMayStartActionState *state = ((BattleActorMayStartActionInner *)TASK_SLOT0(object))->state_4C;

    if (battle_actor_pending_bit31_done(object) == 0) {
        return 0;
    }

    if (mode == 0x0E && (battle_state.flags & 0x00020000) != 0) {
        return 0;
    }

    if ((state->state_134 == 0 &&
         (*(u32 *)((u8 *)state + 0xEC) & 1) == 0) ||
        (*(u32 *)((u8 *)state + 0xF0) & 0x00080000) != 0) {
        return 0;
    }

    if ((*(u32 *)((u8 *)state + 0xEC) & 0x00000100) != 0) {
        if (mode != 0x0F) {
            return 0;
        }
        if ((battle_state.flags & 0x00000100) != 0) {
            return 0;
        }
        *(u32 *)((u8 *)state + 0xEC) &= ~0x00000100u;
    }

    if (battle_state.main_task == 0) {
        goto resource_allowed;
    }
    if (mode == 7) {
        goto resource_allowed;
    }
    if (mode < 7) {
        if (mode == 2) {
            goto resource_allowed;
        }
    }
    goto resource_rejected;

resource_rejected:
    return 0;

resource_allowed:

    if ((*(void * *)&battle_debug_root) == 0) {
        switch (state->mode_06) {
        case 0x1A:
        case 0x1B:
        case 0x1C:
            return 0;
        default:
            break;
        }
    }

    return 1;
}

/* --- 0x800205B8: test whether a battle actor id is the current actor --- */

#define OBJECT_INNER(object) \
    ((BattleActorIdIsCurrentInner *)((SkiesTask *)(object))->slots[0])

#define INNER_STATE(inner) \
    ((BattleState *)BATTLE_OBJECT_STATE(inner))

#define STATE_FLAGS_F0(state) \
    (*(u32 *)((u8 *)(state) + 0xF0))

/*
 * Departure from the decomp: a battle actor is a task whose slot 0 (its battle object) is at
 * host +0x28, as the host header (task.h) has it, and the battle object's state is
 * its host pointer at +0x50 (battle_object.h), where the decomp's offset macros
 * read retail +0x24 and +0x4C.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header); Decision 0010.
 *
 * In battle phase 7 finds the actor with this id in battle_character_tasks (else the one with
 * id 0) and returns 1 when its state lacks flag 0x8000 of +0xF0. Otherwise returns
 * 1 when `value` is the first id battle_selection_pair_resolved reports, else 0.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Retail stores the behavior-bearing links at these explicit offsets. */

static inline BattleActorIdIsCurrentObject *battle_actor_id_is_current_find_object(int value_wide) {
    s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 index;

    for (index = 0; index < 14; index++) {
        BattleActorIdIsCurrentObject *object = ((BattleActorIdIsCurrentObject * *)&battle_character_tasks)[index];

        if (object != 0 && INNER_STATE(OBJECT_INNER(object))->slot == value) {
            return ((BattleActorIdIsCurrentObject * *)&battle_character_tasks)[index];
        }
    }

    return 0;
}

int battle_actor_id_is_current(int value_wide) {
    s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    if (current_battle_phase == 7) {
        BattleActorIdIsCurrentObject *object = battle_actor_id_is_current_find_object((s8)value);

        object = object != 0 ? object : battle_actor_id_is_current_find_object(0);

        if ((STATE_FLAGS_F0(INNER_STATE(OBJECT_INNER(object))) & 0x00008000) == 0) {
            return 1;
        }
    }

    {
        s16 first;
        s16 second;

        battle_selection_pair_resolved(&first, &second);
        if (first == value) {
            return 1;
        }
        return 0;
    }
}

/* --- 0x80020700: test whether the requested route is available to an actor --- */

/*
 * battle_actor_route_available: test whether the requested route is available to an actor.
 *
 * Game: for state 0x1D asks battle_route_key_classify; otherwise as the decompiled source.
 * In: as the decompiled source.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_actor_route_available(int action_wide, int slot_wide, SkiesTask* owner) { s16 action = (s16)action_wide; s16 slot = (s16)slot_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleActorRouteAvailableState* state = ((BattleActorRouteAvailableInner *)TASK_SLOT0(owner))->state_4C;

    switch (state->selector_20C) {
    case 0x1D:
        if (battle_route_key_classify(0x1D, state->value_20E) != 0) {
            return 1;
        }
        break;
    default:
        break;
    }

    if (action != 0x18) {
        return 0;
    }

    {
        int first = battle_character_action_motion_id(owner, 21, -1);
        int second = battle_character_action_motion_id(owner, action, slot);

        return (s16)first == (s16)second;
    }
}

/* --- 0x800207C8: test whether an actor's route state allows a coordinate comparison --- */

/*
 * battle_actor_route_state_eligible: test whether an actor's route state allows a coordinate comparison.
 *
 * Game: false for states 0x10, 0x17 and 0x1D; otherwise compares the pending or current pair as
 *   the decompiled source.
 * In: as the decompiled source.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_actor_route_state_eligible(SkiesTask* owner) {
    BattleActorRouteStateEligibleState* state = ((BattleActorRouteStateEligibleInner *)TASK_SLOT0(owner))->state_4C;
    int invalid;
    s16 first;
    s16 second;

    switch (state->selector_10) {
    case 0x10:
    case 0x17:
    case 0x1D:
        invalid = 0;
        break;
    default:
        invalid = 1;
        break;
    }

    if (invalid == 0) {
        return 0;
    }

    if ((state->flags_EC & 0x8000) != 0) {
        first = state->coordinate_14;
        second = state->coordinate_16;
    } else {
        first = state->coordinate_06;
        second = state->coordinate_08;
    }

    switch (state->selector_20C) {
    case 0x1D:
        if (battle_route_key_classify(0x1D, state->value_20E) != 0) {
            return 1;
        }
        break;
    default:
        break;
    }

    if (first != 0x18) {
        return 0;
    }

    {
        int first_result = battle_character_action_motion_id(owner, 21, -1);
        int second_result = battle_character_action_motion_id(owner, first, second);

        if ((s16)first_result != (s16)second_result) {
            goto comparison_failed;
        }

        return 1;

    comparison_failed:
        return 0;
    }
}

/* --- 0x800208F4: substitute a battle actor's action --- */

/*
 * Departure from the decomp: the
 * 0x29C battle state keeps retail layout (battle_object.h), so its owner word
 * (+0x1DC) is a guest address, where the decomp's view put a host pointer that
 * moved the selector (+0x20C) and its value.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Unless the state already has flag 0x8000 of +0xEC: action 0x18 aimed at the
 * actor's own target (or the state's 0x1D selector applies) becomes 0x15 (0x16 with
 * flag 0x200000), saving the original pair at +0x14/+0x16; action 0x19 becomes 0x10
 * (0x17 for members with flag +0x0E in battle_command_records) and saves 0x18 with the
 * resolved value (battle_item_mapped_value with an owner, else battle_debug_root's +0x6E); action
 * 0x1D saves the same when battle_route_key_classify accepts it. Each substitution sets flag
 * 0x8000.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Shared target predicate also recovered in battle_actor_route_state_eligible. */
static inline int same_target(SkiesTask *owner, BattleActorSubstituteActionState *state, int first_wide, int second_wide) {
    s16 first = (s16)first_wide; s16 second = (s16)second_wide; /* skies: narrowed on entry, as on PowerPC */
    int first_result, second_result;
    switch (state->selector_20C) {
    case 0x1D:
        if (battle_route_key_classify(0x1D, state->value_20E) != 0) return 1;
        break;
    default: break;
    }
    if (first != 0x18) return 0;
    first_result = ((int (*)(void *, s16, s16))battle_character_action_motion_id)(owner, 21, -1);
    second_result = ((int (*)(void *, s16, s16))battle_character_action_motion_id)(owner, first, second);
    if ((s16)first_result != (s16)second_result) goto comparison_failed;
    return 1;
comparison_failed:
    return 0;
}
/* Preserve the full-width lookup result; the caller performs the 16-bit store. */
static inline int resolve_value(SkiesTask *owner, int value_wide) {
    s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    if (((BattleActorSubstituteActionInner *)TASK_SLOT0(owner))->state_4C->field_1DC != 0) return battle_item_mapped_value(value);
    if ((*(SkiesTask* *)&battle_debug_root) != 0) return ((BattleActorSubstituteActionFallbackInner *)TASK_SLOT0(*(SkiesTask* *)&battle_debug_root))->value_6E;
    return 0;
}
void battle_actor_substitute_action(s16 *first, s16 *second, SkiesTask *owner) {
    BattleActorSubstituteActionState *state = ((BattleActorSubstituteActionInner *)TASK_SLOT0(owner))->state_4C;
    if (state->flags_EC & 0x8000) return;
    switch (*first) {
    case 0x18:
        if (same_target(owner, state, *first, *second)) {
            state->flags_EC |= 0x8000U;
            state->value_14 = *first;
            state->value_16 = *second;
            if (state->flags_EC & 0x200000) *first = 0x16;
            else *first = 0x15;
            *second = -1;
        }
        break;
    case 0x19:
        state->flags_EC |= 0x8000U;
        state->value_14 = 0x18;
        state->value_16 = resolve_value(owner, *second);
        *first = 0x10;
        if (battle_command_records[state->index_00].field_0E != 0) *first = 0x17;
        *second = -1;
        break;
    case 0x1D:
        if (battle_route_key_classify(0x1D, *second) != 0) {
            state->flags_EC |= 0x8000U;
            state->value_14 = 0x18;
            state->value_16 = resolve_value(owner, *second);
        }
        break;
    }
}

/* --- 0x80020B28: commit an actor's pending mode and value --- */

/* Commits the pending pair +0x14/+0x16 into +0x06/+0x08 when flag 0x8000 of
   +0xEC is set, clearing the flag. */
/*
 * battle_actor_commit_pending_mode: commit an actor's pending mode and value.
 *
 * Game: when flag 0x8000 of +0xEC is set clears it and copies +0x14/+0x16 into +0x06/+0x08.
 * In: the state.
 * Out: none.
 * Side effects: writes the state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_actor_commit_pending_mode(BattleState *state) {
    u32 flags = state->flags_EC;

    if (flags & 0x00008000u) {
        state->flags_EC = flags & ~0x00008000u;
        state->event = state->event_14;
        state->event_alternate = state->alternate_16;
    }
}

/* --- 0x80020B50: read an actor's effective mode and value --- */

/* Reads the effective pair: pending +0x14/+0x16 while flag 0x8000 of +0xEC
   is set, else current +0x06/+0x08. */
/*
 * battle_actor_effective_mode: read an actor's effective mode and value.
 *
 * Game: gives the pending pair when flag 0x8000 is set, else the current pair.
 * In: object, two outputs.
 * Out: none.
 * Side effects: writes the outputs.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_actor_effective_mode(SkiesTask *obj, s16 *out0, s16 *out1) {
    BattleState *state = ((BattleObject *)TASK_SLOT0(obj))->state;

    if (state->flags_EC & 0x00008000u) {
        *out0 = state->event_14;
        *out1 = state->alternate_16;
        return;
    }

    *out0 = state->event;
    *out1 = state->event_alternate;
}

/* --- 0x80020B8C: prepare an object for an update, optionally flagging its sibling --- */

static inline SkiesTask *battle_object_prepare_update_find_object(int id_wide)
{ s8 id = (s8)id_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 index;

    for (index = 0; index < 14; index++) {
        SkiesTask *candidate = ((SkiesTask * *)&battle_character_tasks)[index];

        if (candidate != 0 && ((BattleObject *)TASK_SLOT0(candidate))->state->slot == id) {
            return ((SkiesTask * *)&battle_character_tasks)[index];
        }
    }
    return 0;
}

static inline SkiesTask *battle_object_prepare_update_find_object_or_default(int id_wide)
{ s8 id = (s8)id_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *selected = battle_object_prepare_update_find_object(id);

    return selected != 0 ? selected : battle_object_prepare_update_find_object(0);
}

static inline void normalize_coordinates(SkiesTask *object)
{
    BattleState *state = ((BattleObject *)TASK_SLOT0(object))->state;
    u32 flags = state->flags_EC;

    if (flags & 0x00008000u) {
        state->flags_EC = flags & ~0x00008000u;
        state->event = state->event_14;
        state->event_alternate = state->alternate_16;
    }
}

/*
 * battle_object_prepare_update: prepare an object for an update, optionally flagging its sibling.
 *
 * Game: with sibling selection resolves the object's key (+0x04, or +0x5A with flag 0x80) and sets
 *   flag 0x2000 on that character. The registry is the 14 battle character objects of
 *   battle_character_tasks, looked up by the signed id byte of their state, falling back to id 0.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the objects.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_object_prepare_update(SkiesTask *object, int x_wide, int y_wide, int select_sibling)
{ s16 x = (s16)x_wide; s16 y = (s16)y_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleState *state = ((BattleObject *)TASK_SLOT0(object))->state;

    if (select_sibling != 0) {
        s8 key = state->secondary_04;
        SkiesTask *selected;

        if (state->flags_EC & 0x00000080u) {
            key = state->byte_5A_signed;
        }
        selected = battle_object_prepare_update_find_object_or_default(key);
        ((BattleObject *)TASK_SLOT0(selected))->state->flags_EC |= 0x00002000u;
    }

    if (state->flags_EC & 0x00008000u) {
        normalize_coordinates(object);
        battle_actor_run_action_step(object);
    } else {
        s16 saved_x = state->event;
        s16 saved_y = state->event_alternate;

        state->event = x;
        state->event_alternate = y;
        normalize_coordinates(object);
        battle_actor_run_action_step(object);
        state->event = saved_x;
        state->event_alternate = saved_y;
    }
}

/* --- 0x80020D50: remove a character from the registry --- */

/*
 * battle_character_remove_from_registry: remove a character from the registry.
 *
 * Game: flags its attachment tasks, clears its slot of battle_character_tasks and closes the gap.
 * In: the object.
 * Out: none.
 * Side effects: writes battle_character_tasks.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_character_remove_from_registry(void *object)
{
    s8 index;

    battle_character_flag_attachment_tasks(object);

    for (index = 0; index < 14; index++) {
        if (((void * *)&battle_character_tasks)[index] == object) {
            s8 shift;

            ((void * *)&battle_character_tasks)[index] = 0;
            for (shift = index; shift < 11; shift++) {
                ((void * *)&battle_character_tasks)[shift] = ((void * *)&battle_character_tasks)[shift + 1];
            }
            if (index < 12) {
                ((void * *)&battle_character_tasks)[shift] = 0;
            }
        }
    }
}

/* --- 0x80020E10: classify a name against six pairs of strings --- */

/*
 * battle_name_classify_six_pairs: classify a name against six pairs of strings.
 *
 * Game: compares with the pairs at battle_character_name_strings +0x30 onward and returns the first matching pair's
 *   index.
 * In: the string.
 * Out: 0 to 5, else as the decompiled source.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_name_classify_six_pairs(const char *value) {
    char *table = battle_character_name_strings;

    if (fn_8025EF88(value, table + 0x30) == 0 ||
        fn_8025EF88(value, table + 0x3C) == 0) {
        return 0;
    }

    if (fn_8025EF88(value, table + 0x48) == 0 ||
        fn_8025EF88(value, table + 0x54) == 0) {
        return 1;
    }

    if (fn_8025EF88(value, table + 0x60) == 0 ||
        fn_8025EF88(value, table + 0x6C) == 0) {
        return 2;
    }

    if (fn_8025EF88(value, table + 0x78) == 0 ||
        fn_8025EF88(value, table + 0x84) == 0) {
        return 3;
    }

    if (fn_8025EF88(value, table + 0x90) == 0 ||
        fn_8025EF88(value, table + 0x9C) == 0) {
        return 4;
    }

    if (fn_8025EF88(value, table + 0xA8) == 0 ||
        fn_8025EF88(value, table + 0xB4) == 0) {
        return 5;
    }

    return -1;
}

/* --- 0x80020F68: turn the party capability mask into a code --- */

/*
 * battle_party_mask_code: turn the party capability mask into a code.
 *
 * Game: maps battle_party_member_mask(0) values 17, 11, 19, 35, 9, 1, 33 and 2 to 1 through 8, else 0.
 * In: none.
 * Out: the code.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_party_mask_code(void)
{
    int result;

    switch (battle_party_member_mask(0)) {
    default:
        result = 0;
        break;
    case 17:
        result = 1;
        break;
    case 11:
        result = 2;
        break;
    case 19:
        result = 3;
        break;
    case 35:
        result = 4;
        break;
    case 9:
        result = 5;
        break;
    case 1:
        result = 6;
        break;
    case 33:
        result = 7;
        break;
    case 2:
        result = 8;
        break;
    }

    return result;
}

/* --- 0x80020FF0: build a six-bit mask of the party members present --- */

/*
 * battle_party_member_mask: build a six-bit mask of the party members present.
 *
 * Game: mode non-zero reads the four party bytes at game_progress +0x328 (member ids 0 to 5 give
 *   bits 1 to 0x20); mode 0 looks up the active objects.
 * In: mode.
 * Out: the mask.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
u32 battle_party_member_mask(int mode)
{
    u32 mask = 0;

    if (mode != 0) {
        s8 index;

        for (index = 0; index < 4; index++) {
            switch (((s8 *)&game_progress)[index + 0x328]) {
            case 0:
                mask |= 0x01;
                break;
            case 1:
                mask |= 0x02;
                break;
            case 2:
                mask |= 0x04;
                break;
            case 3:
                mask |= 0x08;
                break;
            case 4:
                mask |= 0x10;
                break;
            case 5:
                mask |= 0x20;
                break;
            default:
                break;
            }
        }

        return mask;
    }

    if (battle_character_find_by_class(0) >= 0) {
        mask |= 0x01;
    }
    if (battle_character_find_by_class(1) >= 0) {
        mask |= 0x02;
    }
    if (battle_character_find_by_class(3) >= 0) {
        mask |= 0x08;
    }
    if (battle_character_find_by_class(4) >= 0) {
        mask |= 0x10;
    }
    if (battle_character_find_by_class(5) >= 0) {
        mask |= 0x20;
    }

    return mask;
}

/* --- 0x8002111C: apply a mode change to a character by id --- */

static inline SkiesTask *battle_character_apply_mode_by_id_find_object(int key_wide)
{ s8 key = (s8)key_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 index;

    for (index = 0; index < 14; index++) {
        SkiesTask *entry = ((SkiesTask * *)&battle_character_tasks)[index];

        if (entry != 0 && ((BattleObject *)TASK_SLOT0(entry))->state->slot == key) {
            return ((SkiesTask * *)&battle_character_tasks)[index];
        }
    }

    return 0;
}

/*
 * battle_character_apply_mode_by_id: apply a mode change to a character by id.
 *
 * Game: clears bit 0 of its flags and switches events; modes 8, 0x18 and 0x1D go through mode 0x20
 *   first. The registry is the 14 battle character objects of battle_character_tasks, looked up by the
 *   signed id byte of their state, falling back to id 0.
 * In: id, mode, argument.
 * Out: as the decompiled source.
 * Side effects: writes the character.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_character_apply_mode_by_id(int key_wide, int value_wide, int mode_wide)
{ s8 key = (s8)key_wide; s16 value = (s16)value_wide; s16 mode = (s16)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *object;

    object = battle_character_apply_mode_by_id_find_object(key);
    object = object != 0 ? object : battle_character_apply_mode_by_id_find_object(0);
    ((BattleObject *)TASK_SLOT0(object))->state->flags_EC &= ~1u;

    switch (mode) {
    case 0x18:
    case 8:
    case 0x1D:
        object = battle_character_apply_mode_by_id_find_object(key);
        object = object != 0 ? object : battle_character_apply_mode_by_id_find_object(0);
        if (battle_object_switch_to_event(object, 0x20, value) == 0) {
            object = battle_character_apply_mode_by_id_find_object(key);
            object = object != 0 ? object : battle_character_apply_mode_by_id_find_object(0);
            return battle_object_switch_to_event(object, 0x0B, value);
        }

        return 1;
    default:
        break;
    }

    object = battle_character_apply_mode_by_id_find_object(key);
    object = object != 0 ? object : battle_character_apply_mode_by_id_find_object(0);
    return battle_object_switch_to_event(object, 0x0B, value);
}

/* --- 0x800214FC: switch a character to an event by id --- */

static inline SkiesTask *battle_character_switch_event_by_id_find_object(int value_wide)
{ s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 index;

    for (index = 0; index < 14; index++) {
        SkiesTask *object = battle_character_tasks[index];

        if (object != 0 && ((BattleObject *)TASK_SLOT0(object))->state->slot == value) {
            return battle_character_tasks[index];
        }
    }

    return 0;
}

static inline SkiesTask *battle_character_switch_event_by_id_find_object_or_default(int value_wide)
{ s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *object = battle_character_switch_event_by_id_find_object(value);

    return object != 0 ? object : battle_character_switch_event_by_id_find_object(0);
}

/*
 * battle_character_switch_event_by_id: switch a character to an event by id.
 *
 * Game: resolves the id and returns battle_object_switch_to_event for it. The registry is the 14
 *   battle character objects of battle_character_tasks, looked up by the signed id byte of their state,
 *   falling back to id 0.
 * In: id, event, argument.
 * Out: the callee's result.
 * Side effects: as the callee.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_character_switch_event_by_id(int value_wide, int event_wide, s32 argument)
{ s8 value = (s8)value_wide; s16 event = (s16)event_wide; /* skies: narrowed on entry, as on PowerPC */
    return battle_object_switch_to_event(battle_character_switch_event_by_id_find_object_or_default(value), event, argument);
}

/* --- 0x800215EC: find the character with a state id --- */

/*
 * battle_character_find_by_id: find the character with a state id.
 *
 * Game: scans the 14 slots of battle_character_tasks; no fallback.
 * In: the id.
 * Out: the object, or null.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
SkiesTask *battle_character_find_by_id(int index_wide) { s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 i;

    for (i = 0; i < 14; i++) {
        SkiesTask *object = battle_character_tasks[i];

        if (object != 0 && ((BattleObject *)TASK_SLOT0(object))->state->slot == index) {
            return battle_character_tasks[i];
        }
    }

    return 0;
}

/* --- 0x80021658: find the character with a state id, else the one with id 0 --- */

static inline SkiesTask *battle_character_find_by_id_or_first_find_object(int value_wide)
{ s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 index;

    for (index = 0; index < 14; index++) {
        SkiesTask *object = battle_character_tasks[index];

        if (object != 0 && ((BattleObject *)TASK_SLOT0(object))->state->slot == value) {
            return battle_character_tasks[index];
        }
    }

    return 0;
}

/*
 * battle_character_find_by_id_or_first: find the character with a state id, else the one with id 0.
 *
 * Game: two scans of battle_character_tasks.
 * In: the id.
 * Out: the object, or null.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
SkiesTask *battle_character_find_by_id_or_first(int index_wide)
{ s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *object = battle_character_find_by_id_or_first_find_object(index);

    object = object != 0 ? object : battle_character_find_by_id_or_first_find_object(0);
    return object;
}

/* --- 0x80021728: test whether any character has a state id --- */

/*
 * battle_character_id_exists: test whether any character has a state id.
 *
 * Game: scans battle_character_tasks.
 * In: the id.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_character_id_exists(int index_wide) { s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 i;

    for (i = 0; i < 14; i++) {
        SkiesTask *object = battle_character_tasks[i];

        if (object != 0 && ((BattleObject *)TASK_SLOT0(object))->state->slot == index) {
            return 1;
        }
    }

    return 0;
}

/* --- 0x80021784: consume an actor's pending flag and advance it --- */

/*
 * battle_actor_restore_pending_and_advance: consume an actor's pending flag and advance it.
 *
 * Game: when flag 0x8000 is set restores the two halfwords, then runs the follow-up helper.
 * In: the object.
 * Out: none.
 * Side effects: writes the state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_actor_restore_pending_and_advance(SkiesTask *object) {
    BattleActorRestorePendingAndAdvanceState *state = ((BattleActorRestorePendingAndAdvanceMiddle *)TASK_SLOT0(object))->state_4C;

    if (state->flags_EC & 0x8000) {
        state->flags_EC &= ~0x8000U;
        state->field_06 = state->field_14;
        state->field_08 = state->field_16;
    }

    battle_actor_run_action_step(object);
}

/* --- 0x800217D0: classify a subsystem selector into a result code --- */

/*
 * battle_selector_result_code: classify a subsystem selector into a result code.
 *
 * Game: maps selectors up to 0x16 through a sparse table; selector 17 also ORs 0x100000 into the
 *   pointed word and 19 returns 15.
 * In: selector, a word pointer.
 * Out: the code.
 * Side effects: may write the word.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 battle_selector_result_code(u32 type, u32 *flags)
{
    s32 result;

    result = -1;
    switch (type) {
    case 0:
    case 2:
        result = 2;
        break;
    case 1:
    case 3:
        result = 7;
        break;
    case 4:
        result = 6;
        break;
    case 5:
        result = 4;
        break;
    case 6:
        result = 8;
        break;
    case 7:
        result = 5;
        break;
    case 8:
        result = 12;
        break;
    case 9:
        result = 17;
        break;
    case 10:
        result = 20;
        break;
    case 11:
        result = 29;
        break;
    case 15:
        result = 19;
        break;
    case 12:
        result = 24;
        break;
    case 13:
        result = 25;
        break;
    case 17:
        *flags = *flags | 0x00100000;
        result = 4;
        break;
    case 14:
        result = 14;
        break;
    case 19:
        result = 15;
        break;
    case 22:
        break;
    }

    while (((signed short)result) < 0) {
    }

    return result;
}

/* --- 0x8002188C: classify a slot into one of three codes --- */

/*
 * battle_slot_capability_code: classify a slot into one of three codes.
 *
 * Game: 0x23 for index 12 or more, with status 0x400 or without 0x800; with 0x800 alone subtypes 1
 *   and 3 give 0x25 and others 0x24.
 * In: the slot.
 * Out: 0x23, 0x24 or 0x25.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_slot_capability_code(BattleState *object)
{
    int result;

    if (object->slot >= 12) {
        result = 0x23;
    } else if (((int (*)(int, u32))battle_slot_status_bits)(object->slot, 0x400) != 0) {
        result = 0x23;
    } else if (((int (*)(int, u32))battle_slot_status_bits)(object->slot, 0x800) != 0) {
        switch (object->value_24) {
        default:
            result = 0x24;
            break;
        case 1:
        case 3:
            result = 0x25;
            break;
        }
    } else {
        result = 0x23;
    }

    return result;
}

/* --- 0x80021934: attach a character's .std records to its model node --- */

/*
 * Departure from the decomp: the battle globals battle_state keep their retail layout
 * (src/game/include/battle_globals.h), so the read-ahead .std file at +0xFC is a guest address
 * (guest.h) that the decomp reads and clears as an 8-byte pointer. The 0x20-byte STD
 * record keeps its retail layout (decision 0010, BattleStdRecord in battle_resource.h):
 * its entry list at +0x0C is a guest address, and its +0x04 word, which battle_resource_attach_dispatch_pair
 * sets to the {node, lookup} pair, is one too. Retail passes the pair's stack address;
 * a guest address must name MEM1, so the pair is allocated (BattleStdCall) for the
 * call and freed at the end, as battle_character_load_records's and battle_character_load_records_from_registry's overrides do. The model
 * node is the host BattleResourceNode; the decomp's view puts the table (retail +0x30)
 * at its host +0x38. The read-ahead file is converted to host order when it is read
 * (battle_character_read_files_ahead, battle_command_call_chara_task); the registry path delivers converted files.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Resolves the model node (battle_model_reference_fill). When it needs its records (battle_resource_has_single_reference), takes
 * the read-ahead .std file (consuming it) or reads "<name>.std", copies its 0x10-byte
 * header into a new STD record and its 0x18-byte entries into a new list with a
 * terminating {0x26, 3} entry, frees the file, resets the record's state, attaches the
 * pair and dispatches the record (battle_resource_attach_dispatch_pair, battle_record_dispatch_unless_negative), sets it as the node's table
 * and loads the node's resource table (battle_resource_load_character_table, "<name>" + suffix). Otherwise
 * re-attaches and re-dispatches the node's table.
 */

void battle_character_attach_records(s8 *path, const char *suffix)
{
    BattleStdCall *call;
    BattleModelRef result;
    char short_name[0x20];
    char file_path[0x20];

    BattleCharacterAttachRecordsNode *node;

    node = battle_model_reference_fill(path, suffix, &result, 0, 3);
    if (node == 0) {
        return;
    }

    call = arena_allocate_tracked(sizeof(BattleStdCall));
    call->node_00 = (BattleResourceNode *)node;
    call->lookup_08 = &result;
    if (battle_resource_has_single_reference(node) != 0) {
        void *cached;
        BattleCharacterAttachRecordsEntry *entries;
        char *cursor;
        void *object;
        BattleStdRecord *record;

        fn_8025F120(short_name, suffix);
        battle_string_strip_extension(short_name);

        fn_8025CB24(file_path, battle_character_attach_records_format, short_name);
        cached = HOST(*(GuestPtr *)(((char *)&battle_state) + 0xFC));
        if (cached != 0) {
            object = cached;
            *(GuestPtr *)(((char *)&battle_state) + 0xFC) = 0;
        } else {
            object = battle_record_table_find_named_payload(file_path);
        }
        record = arena_allocate_tracked(0x20);
        memcpy(record, object, 0x10);
        cursor = (char *)object + 0x10;

        entries = arena_allocate_tracked((record->count_08 + 1) * 0x18);
        memcpy(entries, cursor, record->count_08 * 0x18);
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
        battle_record_dispatch_unless_negative(record);
        node->record_30 = record;
        fn_8025F0B0(short_name, battle_character_name_suffix);
        battle_resource_load_character_table(short_name, &node->record_30);
    } else {
        battle_resource_attach_dispatch_pair(call, node->record_30);
        battle_record_dispatch_unless_negative(node->record_30);
    }
    arena_free_list0_clone(call);
}

/* --- 0x80021AE0: load a character's .std record table from disc --- */

/*
 * Departure from the decomp: the header and the records are put into host byte order as they are read
 * (battle_files.h; plan section 5.3); the record header keeps its retail layout
 * (battle_resource.h, BattleStdRecord), so its records word is a guest address and the
 * {node, model reference} pair handed to the dispatch through its +0x04 word is a
 * BattleStdCall allocated in MEM1 for the call (retail passes a stack address, which has
 * no guest address); the resource node is the host node of battle_resource.h, whose
 * resource table (retail +0x30) is at host +0x38.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Finds or loads the model `suffix` (battle_model_reference_fill, mode 3); none returns. A node loaded
 * just now (one reference, battle_resource_has_single_reference) gets its record table: "/<path><name>.STD" (or
 * "<path><name>.STD" for an absolute path) is read into a 0x20-byte record header and
 * count + 1 records, the extra one a terminator {0x26, 3}; the header's dispatch state is
 * reset, the pair attached (battle_resource_attach_dispatch_pair) and the record dispatched (battle_record_dispatch_unless_negative); the
 * header becomes the node's table, and battle_std_table_load merges "<name>0.STD"'s resource
 * table into it. A node already loaded only re-dispatches its table.
 */

void battle_character_load_records(s8 *path, const char *suffix)
{
    BattleStdCall *call;
    BattleResourceNode *node;
    BattleCharacterLoadRecordsLookup result;
    char short_name[0x40];
    char file_path[0x80];

    node = battle_model_reference_fill(path, suffix, &result, 0, 3);
    if (node == 0) {
        return;
    }

    call = arena_allocate_tracked(sizeof(BattleStdCall));
    call->node_00 = node;
    call->lookup_08 = &result;
    if (battle_resource_has_single_reference(node) != 0) {
        void *object;
        BattleStdRecord *record;
        BattleCharacterAttachRecordsEntry *entries;

        fn_8025F120(short_name, suffix);
        battle_string_strip_extension(short_name);

        if (path[0] != '/') {
            fn_8025F120(file_path, battle_character_path_start);
            fn_8025F0B0(file_path, (const char *)path);
            fn_8025F0B0(file_path, short_name);
            fn_8025F0B0(file_path, battle_character_path_suffix);
        } else {
            fn_8025CB24(file_path, battle_character_records_format, path, short_name);
        }

        record = arena_allocate_tracked(0x20);
        object = file_open_forward(file_path);
        file_load_into_buffer_waiting(object, record, 0x10);
        skies_battle_std_header_to_host(record);

        entries = arena_allocate_tracked((record->count_08 + 1) * 0x18);
        file_load_into_buffer_waiting(object, entries, record->count_08 * 0x18);
        skies_battle_records_to_host(entries, record->count_08);
        entries[record->count_08].type_00 = 0x26;
        entries[record->count_08].subtype_02 = 3;
        stepped_loader_release_forward(object);

        record->records_0C = GUEST(entries);
        record->state_10 = -1;
        record->state_12 = -1;
        record->word_14 = 0;
        record->word_18 = 0;
        record->word_1C = 0;
        battle_resource_attach_dispatch_pair(call, record);
        battle_record_dispatch_unless_negative(record);
        node->table_38 = record;
        fn_8025F0B0(short_name, battle_character_name_suffix);
        battle_std_table_load(path, short_name, &node->table_38);
    } else {
        battle_resource_attach_dispatch_pair(call, node->table_38);
        battle_record_dispatch_unless_negative(node->table_38);
    }
    arena_free_list0_clone(call);
}

/* --- 0x80021CBC: per-frame draw of a battle model object --- */

/*
 * Departure from the decomp: the task's slot 0 is at host +0x28 (task.h), where the decomp reads
 * retail +0x24, and the object is the host battle object (battle_object.h): its
 * model, resource and handle words (+0x00, +0x08, +0x10) are guest addresses in the
 * retail model reference, and its animation state is the host pointer at +0x50,
 * where the decomp reads retail +0x4C. The handle is a host registry node
 * (BattleResourceNode, battle_resource.h) with its model file at +0x08. battle_model_record_read_chunk_value
 * returns the animation record as a 32-bit guest address.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * State 0 advances to 1. State 1 loads the resource's textures, builds the model
 * matrix from the object's position (+0x1C), rotation in degrees (+0x28) and scale
 * (+0x34), draws the model with the animation record the state selects from the
 * container (battle_model_record_read_chunk_value), or without one, and advances the animation frame,
 * wrapping at the record's frame count. State 2 frees the animation state and kills
 * the task.
 */

void battle_model_object_draw(void *object)
{
    u8 *object_bytes = (u8 *)object;
    u8 *command = (u8 *)((SkiesTask *)object)->slots[0];
    BattleModelObjectDrawState *state = (BattleModelObjectDrawState *)BATTLE_OBJECT_STATE(command);

    switch (object_bytes[0x19]) {
    case 0:
        object_bytes[0x19] = 1;
        break;
    case 1:
    {
        u8 *selected;
        GuestPtr selected_word;
        s32 angle_x;
        s32 angle_y;
        s32 angle_z;

        render_texture_select_list(HOST(((BattleObject *)command)->ref.textures));
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        render_matrix_translate(0, *(f32 *)(command + 0x1C),
                    *(f32 *)(command + 0x20), *(f32 *)(command + 0x24));
        angle_x = (s32)(182.04445f * (f32)*(s32 *)(command + 0x28));
        angle_y = (s32)(182.04445f * (f32)*(s32 *)(command + 0x2C));
        angle_z = (s32)(182.04445f * (f32)*(s32 *)(command + 0x30));
        render_matrix_rotate_zyx(0, angle_x, angle_y, angle_z);
        render_matrix_scale(0, *(f32 *)(command + 0x34),
                    *(f32 *)(command + 0x38), *(f32 *)(command + 0x3C));
        if (battle_model_record_read_chunk_value(
                ((BattleResourceNode *)HOST(((BattleObject *)command)->ref.resource_node))->model_08,
                &selected_word, state->record_index_00,
                *(s16 *)(command + 0x16)) != 0) {
            selected = (u8 *)HOST(selected_word);
            battle_model_dispatch_op2_scalar_alt(HOST(((BattleObject *)command)->ref.model), selected, state->frame_04,
                        *(u8 *)(command + 0x44));
        } else {
            battle_model_dispatch_op1(HOST(((BattleObject *)command)->ref.model), *(u8 *)(command + 0x44));
        }
        float_store_zero_return_one((f32 *)(command + 0x20), *(f32 *)(command + 0x1C),
                    *(f32 *)(command + 0x24));
        render_matrix_pop();
        if (state != 0) {
            state->frame_04 += 1.0f;
            if (state->frame_04 >= (f32)*(u32 *)(selected + 0x04)) {
                state->frame_04 = 0.0f;
            }
        }
        break;
    }
    case 2:
        arena_free_list0_clone(state);
        object_bytes[0x18] |= 0x40;
        break;
    default:
        break;
    }
}

/* --- 0x80021EB8: resolve an actor's mode and apply a new result when it changes --- */

/*
 * battle_actor_resolve_mode_change: resolve an actor's mode and apply a new result when it changes.
 *
 * Game: defaults to mode 2; on a change stores the mode and value, keeps the old mode at +0x1C,
 *   rolls the result +0xE4 into +0xE8 and writes the new one.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: writes the state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 battle_actor_resolve_mode_change(SkiesTask *object)
{
    BattleActorResolveModeChangeOwner *owner = ((BattleActorResolveModeChangeOwner *)TASK_SLOT0(object));
    BattleActorResolveModeChangeState *state = owner->state_4C;
    s16 mode = 2;
    s16 sentinel = -1;
    s16 result;

    if ((state->flags_EC & 0x40000000) != 0) {
        mode = state->field_18;
        switch (mode) {
        case 0x18:
        case 0x19:
        case 0x1D:
        case 0x1E:
            sentinel = state->field_1A;
            break;
        default:
            sentinel = -1;
            break;
        }
    }

    if (battle_actor_may_start_action(object, mode) == 0) {
        return 0;
    }

    result = battle_actor_find_record_with_callback(owner, mode, sentinel, 0);
    if (result >= 0) {
        if (state->field_06 != mode) {
            state->field_04 = 0;
            state->field_1C = state->field_06;
            state->field_06 = mode;
            state->field_08 = sentinel;
            state->field_12 = 0;
            state->field_E8 = state->field_E4;
            state->field_E4 = result;
            state->field_134 = 0;
            state->flags_EC &= ~0x00020000u;
            return 1;
        }
    }

    return 0;
}
