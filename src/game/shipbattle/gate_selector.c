/*
 * gate_selector: the gate object's probe pose and the selector object's models..
 */

#include "guest.h"
#include "display_control.h"
#include "ship_route.h"
#include "task.h"
#include "vec3f.h"
#include "field_actor.h"

typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef float f32;
typedef double f64;

typedef struct ShipSelectorEventProbeAndToggleTable {
    s32 count_00;
    u32 entries_04[1];
} ShipSelectorEventProbeAndToggleTable;

typedef struct ShipSelectorEventProbeAndToggleContainer {
    u8 pad_00[0x1C];
    unsigned int table_1C /* guest address: ShipSelectorEventProbeAndToggleTable * */;
} ShipSelectorEventProbeAndToggleContainer;

typedef struct ShipSelectorEventProbeAndToggleEvent {
    u8 pad_00[4];
    s8 kind_04;
    s8 enabled_05;
    s8 shown_06;
    s8 mode_07;
    u8 pad_08[0x0F];
    s8 flag_17;
    u8 pad_18[2];
    s16 pending_1A;
    u8 pad_1C[0x18];
    s16 done_34;
    u8 pad_36[0x1E];
    Vec3f target_54;
} ShipSelectorEventProbeAndToggleEvent;

typedef struct ShipSelectorEventProbeAndToggleGlobal {
    u8 pad_00[0xC0];
    s8 flag_C0;
} ShipSelectorEventProbeAndToggleGlobal;

typedef struct ShipSelectorEventProbeAndToggleBasis {
    Vec3f position;
    s32 angles[3];
    u8 pad_18[0x0C];
} ShipSelectorEventProbeAndToggleBasis;

typedef struct ShipSelectorEventProbeAndToggleProbe {
    Vec3f saved;
    ShipSelectorEventProbeAndToggleBasis basis;
} ShipSelectorEventProbeAndToggleProbe;

typedef struct EventState {
    char pad_00[0x04];
    u8 type_04;
    char pad_05[0x2F];
    s16 field_34;
} EventState;

typedef struct ShipGateDrawProbePoseOutput {
    f32 x;
    f32 y;
    f32 z;
    s32 rotation[3];
    u8 pad_18[0x0C];
} ShipGateDrawProbePoseOutput;

typedef struct ShipGateDrawProbePoseLink {
    u8 pad_00[0x08];
    GuestPtr entries_08;
} ShipGateDrawProbePoseLink;

typedef struct ShipGateDrawProbePoseOwner {
    u8 pad_00[0x14];
    GuestPtr link_14;
} ShipGateDrawProbePoseOwner;

typedef struct ShipSelectorEventBobStepState {
    u8 pad_00[0x50];
    f32 field_50;
    u8 pad_54[0x04];
    f32 field_58;
    u8 pad_5C[0x5C];
    f32 field_B8;
    u8 pad_BC[0xD0];
    f32 field_18C;
} ShipSelectorEventBobStepState;

typedef struct ShipSelectorEventBobStepEvent {
    u8 pad_00[0x05];
    s8 state_05;
    u8 pad_06[0x2A];
    s16 count_30;
} ShipSelectorEventBobStepEvent;

typedef struct ShipSelectorDrawActorObject {
    s32 state_00;
    u8 pad_04[0x03];
    s8 flag_07;
    u8 pad_08[0x1C];
    u32 flags_24;
    u8 pad_28[0x10C];
    s32 rank_134;
    u8 pad_138[0x04];
    void *buffer_13C;
} ShipSelectorDrawActorObject;

typedef s32 Angles[3];

typedef struct Sample {
    Vec3f position;
    Angles rotation;
} Sample;

typedef union TransformObject {
    u32 alignment;
    u8 bytes[0x270];
} TransformObject;

typedef struct Primary {
    u8 before_transform[0x40];
    u8 transform[0x94];
    Sample first;
    u8 gap[0xc];
    Sample second;
    u8 before_delta[0xa74 - 0x110];
    Vec3f delta;
} Primary;

typedef struct Params {
    s32 count;
    s32 values[15];
} Params;

typedef struct AnimationTable {
    s32 count;
    GuestPtr entries[1];
} AnimationTable;

typedef struct Resources {
    u8 unknown00[0x10];
    GuestPtr params;
    u8 unknown14[8];
    GuestPtr animations;
} Resources;

typedef struct Entry {
    s8 mode;
    u8 unknown01;
    s8 state;
    u8 unknown03[15];
    s16 frame;
} Entry;

typedef struct Object {
    s32 active;
    s8 kind, state, previous, countdown;
    u8 unknown08[4];
    s16 frame, input;
    s8 buttons; /* s8 as in accepted ship_selector_advance_to_wanted_row (mode_10) */
    s8 entry, locked;
    u8 unknown13[4];
    s8 selected, count;
    u8 unknown19;
    s16 changing;
    u8 unknown1c[8];
    u32 flags;
    u8 unknown28[0x44];
    u8 selection_table[0x48];
    Entry entries[6];
    u8 unknown12c[8];
    s32 mask_or_rank;
} Object;

typedef struct LeaderRoute {
    u8 unknown000[0x23c];
    GuestPtr object;
} LeaderRoute;

typedef struct Leader {
    u8 unknown00[0x24];
    LeaderRoute *route;
} Leader;

typedef struct Context {
    u8 unknown000[0x38];
    Vec3f position;
    s32 rotation[3];
    u8 unknown050[0x98];
    GuestPtr animation;
    u8 unknown0ec[4];
    GuestPtr previous_animation;
    u8 unknown0f4[0x86];
    u16 id;
    u8 unknown17c[0x10];
    f32 frame;
    u8 unknown190[8];
    s32 transition, transition_frame;
    f32 previous_frame, blend;
    u8 unknown1a8[0x20];
    GuestPtr resources;
    u8 unknown1cc[0x1c];
    GuestPtr leader;
    u8 unknown1ec[0x84];
} Context;

typedef struct Bundle {
    Object *event;
    Primary *primary, *secondary;
    void *sound;
} Bundle;

typedef struct LocalSample {
    Sample sample;
    u8 unused[12];
} LocalSample;

typedef struct SelectionState {
    u8 unknown00[0xc0];
    s8 selected;
} SelectionState;

typedef struct ShipMapCursorStateStepBasis {
    f32 values[9];
} ShipMapCursorStateStepBasis;

typedef struct ShipMapCursorStateStepLink {
    u8 pad_00[4];
    u32 count_04;
} ShipMapCursorStateStepLink;

typedef struct ShipMapCursorStateStepObject {
    u8 pad_00[0x38];
    f32 position_38[3];
    u8 pad_44[0xA4];
    unsigned int link_E8 /* guest address: ShipMapCursorStateStepLink * */;
    u8 pad_EC[0xA0];
    f32 limit_18C;
    f32 scale_190;
} ShipMapCursorStateStepObject;

typedef struct ShipMapCursorStateStepRecord {
    u8 pad_00[4];
    s8 kind_04;
    s8 active_05;
    u8 pad_06[0x11];
    s8 moved_17;
    u8 pad_18[0xC];
    u32 flags_24;
    u8 pad_28[0xA];
    s16 mode_32;
    u8 pad_34[4];
    f32 position_38[3];
    u8 pad_44[0xE8];
    f32 rate_12C;
    f32 offset_130;
    u8 pad_134[4];
    s32 pending_138;
} ShipMapCursorStateStepRecord;

typedef struct ShipMapCursorStateStepState {
    u8 pad_00[0xC0];
    u8 moved_C0;
} ShipMapCursorStateStepState;

typedef struct ShipRecordSyncPositionObject {
    u8 pad_00[0x38];
    f32 position_38[3];
} ShipRecordSyncPositionObject;

typedef struct ShipRecordSyncPositionRecord {
    u8 pad_00[5];
    s8 active_05;
    u8 pad_06[4];
    s16 mode_0A;
    u8 pad_0C[0x0B];
    s8 moved_17;
    u8 pad_18[8];
    s16 index_20;
    u8 pad_22[0x16];
    f32 position_38[3];
    u8 pad_44[0xDC];
    f32 angle_120;
} ShipRecordSyncPositionRecord;

typedef struct ShipRecordSyncPositionState {
    u8 pad_00[0xC0];
    s8 moved_C0;
} ShipRecordSyncPositionState;

typedef struct ShipSelectorAdvanceToWantedRowTarget {
    char pad_00[0x04];
    u32 value_04;
} ShipSelectorAdvanceToWantedRowTarget;

typedef struct ShipSelectorAdvanceToWantedRowOwner {
    char pad_00[0xE8];
    unsigned int target_E8 /* guest address: ShipSelectorAdvanceToWantedRowTarget * */;
    char pad_EC[0xA0];
    f32 limit_18C;
    f32 scale_190;
} ShipSelectorAdvanceToWantedRowOwner;

typedef struct ShipSelectorAdvanceToWantedRowTable {
    s8 rows_00[0xC0];
    f32 rate_C0;
    f32 offset_C4;
} ShipSelectorAdvanceToWantedRowTable;

typedef struct ShipSelectorAdvanceToWantedRowState {
    char pad_00[0x05];
    s8 current_05;
    s8 wanted_06;
    s8 kind_07;
    char pad_08[0x06];
    s16 flags_0E;
    u8 mode_10;
    char pad_11[0x01];
    s8 lock_12;
    char pad_13[0x04];
    s8 row_17;
    char pad_18[0x02];
    s16 field_1A;
    char pad_1C[0x50];
    ShipSelectorAdvanceToWantedRowTable table_6C;
} ShipSelectorAdvanceToWantedRowState;

typedef struct ShipSelectorAdvanceToWantedRowShipSelectorAdvanceToWantedRowState {
    char pad_00[0x05];
    s8 current_05;
    s8 wanted_06;
    char pad_07[0x07];
    s16 flags_0E;
    signed char mode_10;
    char pad_11[0x01];
    s8 lock_12;
    char pad_13[0x04];
    s8 row_17;
    char pad_18[0x02];
    s16 field_1A;
    char pad_1C[0x50];
    ShipSelectorAdvanceToWantedRowTable table_6C;
} ShipSelectorAdvanceToWantedRowShipSelectorAdvanceToWantedRowState;

typedef struct ShipSelectorResourcesFreeRecord {
    void *first;
    void *second;
    u8 *nested;
    void *optional;
} ShipSelectorResourcesFreeRecord;

typedef struct ShipSelectorCreateWorkSlotParams {
    s32 count_00;
    s32 values_04[15];
} ShipSelectorCreateWorkSlotParams;

typedef struct ShipSelectorCreateWorkSlotSource {
    u8 pad_00[0x10];
    GuestPtr params_10;
} ShipSelectorCreateWorkSlotSource;

typedef struct ShipSelectorCreateWorkSlotSpec {
    u8 pad_00[4];
    s8 kind_04;
} ShipSelectorCreateWorkSlotSpec;

typedef struct ShipSelectorCreateWorkSlotLeaderRoute {
    u8 pad_000[0x23C];
    GuestPtr spec_23C;
} ShipSelectorCreateWorkSlotLeaderRoute;

typedef struct ShipSelectorCreateWorkSlotLeader {
    u8 pad_00[0x24];
    ShipSelectorCreateWorkSlotLeaderRoute *route_24;
} ShipSelectorCreateWorkSlotLeader;

typedef struct ShipSelectorCreateWorkSlotObject {
    s32 value_00;
    s8 kind_04;
    s8 active_05;
    u8 pad_06[0x14];
    u16 enabled_1A;
    u8 pad_1C[4];
    s16 mode_20;
    u8 pad_22[2];
    u32 flags_24;
    u32 saved_28;
} ShipSelectorCreateWorkSlotObject;

typedef struct ShipSelectorCreateWorkSlotMotion {
    s32 value_00;
    f32 value_04;
    f32 value_08;
    f32 value_0C;
    f32 value_10;
} ShipSelectorCreateWorkSlotMotion;

typedef struct ShipSelectorCreateWorkSlotSlot {
    ShipSelectorCreateWorkSlotObject *object_00;
    void *transform_04;
    ShipSelectorCreateWorkSlotMotion *motion_08;
    void *effect_0C;
} ShipSelectorCreateWorkSlotSlot;

typedef struct ShipSelectorCreateWorkSlotTable {
    u8 pad_000[0x2D4];
    s8 mode_2D4;
} ShipSelectorCreateWorkSlotTable;

typedef struct ShipSelectorDispatchUpdatesState {
    u8 pad_00[0x10];
    s16 mode_10;
    u8 pad_12[2];
    s16 active_14;
    u8 pad_16[0x0A];
    s16 enabled_20;
} ShipSelectorDispatchUpdatesState;

typedef struct ShipSelectorDispatchUpdatesOutput {
    u8 pad_00[0x12];
    s8 active_12;
    s8 code_13;
    s8 active_14;
    s8 code_15;
    u8 pad_16[1];
    s8 index_17;
    u8 pad_18[0x0C];
    u32 flags_24;
    u8 pad_28[0xF0];
    s8 table_118[1];
} ShipSelectorDispatchUpdatesOutput;

typedef struct Animation {
    u32 unknown_00;
    u32 count_04;
} Animation;

typedef struct Container {
    u8 unknown_00[0x1C];
    GuestPtr table_1C;
} Container;

typedef struct ShipSelectorStepMotionSequenceObject {
    u8 unknown_000[0xE8];
    GuestPtr animation_E8;
    u8 unknown_0EC[4];
    u32 previous_F0;
    u8 unknown_0F4[0x98];
    f32 frame_18C;
    f32 speed_190;
    u8 unknown_194[4];
    s32 field_198;
    s32 field_19C;
    f32 previous_frame_1A0;
    f32 start_frame_1A4;
    u8 unknown_1A8[0x20];
    GuestPtr container_1C8;
} ShipSelectorStepMotionSequenceObject;

typedef struct Config {
    u8 base_records[0xAC];
    s8 sequence[0x14];
} Config;

typedef struct Output {
    u8 unknown_00[5];
    s8 current_05;
    s8 previous_06;
    s8 mode_07;
    u8 unknown_08[0xA];
    s8 state_12;
    s8 index_13;
    u8 unknown_14[3];
    s8 base_17;
    u8 unknown_18[2];
    s16 changing_1A;
    u8 unknown_1C[0x50];
    Config config_6C;
    f32 blend_scale_12C;
    f32 margin_130;
} Output;

typedef float Matrix4x4[4][4];

typedef struct ShipSelectorRouteCallbackInner {
    void *object_00;
    u8 *field_04;
} ShipSelectorRouteCallbackInner;

typedef struct ShipSelectorRouteCallbackState {
    u8 pad_000[0x23C];
    GuestPtr inner_23C;
} ShipSelectorRouteCallbackState;

typedef struct ShipLaneTableSampleOutput {
    float x;
    float y;
    float z;
    int angle_x;
    int angle_y;
    int angle_z;
} ShipLaneTableSampleOutput;

typedef struct ShipSelectorSpringBankYawPitchSample {
    Vec3f position;
    s32 angle_x;
    s32 angle_y;
    s32 angle_z;
    u8 pad_18[0x0C];
} ShipSelectorSpringBankYawPitchSample;

typedef struct Spring {
    s32 enabled;
    f32 current;
    f32 velocity;
    f32 unused;
    f32 target;
    f32 scale;
    f32 damping;
} Spring;

typedef struct Controller {
    s32 initialized;
    f32 sample;
    f32 scale;
    f32 damping;
    f32 response;
    Spring z_spring;
    Spring x_spring;
    Spring y_spring;
    ShipSelectorSpringBankYawPitchSample moving_sample;
    ShipSelectorSpringBankYawPitchSample previous_sample;
    ShipSelectorSpringBankYawPitchSample positive_sample;
    ShipSelectorSpringBankYawPitchSample center_sample;
    ShipSelectorSpringBankYawPitchSample negative_sample;
} Controller;

typedef struct State {
    u8 pad_00[0x38];
    u8 transform_38[0x0C];
    s32 angle_x;
    s32 angle_y;
    s32 angle_z;
} State;

typedef struct ShipPositionsWithin10ThenSampleBasis {
    float field_00;
    float field_04;
    float field_08;
    s32 field_0C[3];
    u8 field_18[0x0C];
} ShipPositionsWithin10ThenSampleBasis;

typedef struct ShipObjectCopyTransformStateState {
    u32 value_00;
    u32 value_04;
    u32 value_08;
    u32 value_0C;
    u32 value_10;
    u32 value_14;
    u32 value_18;
    u32 value_1C;
    u32 value_20;
    u32 flags_24;
    u32 value_28;
    u32 value_2C;
    u32 value_30;
    u32 value_34;
    f32 x_38;
    f32 y_3C;
    f32 z_40;
    u32 value_44;
    u32 value_48;
    u32 value_4C;
} ShipObjectCopyTransformStateState;

typedef struct ShipMenuCursorHoldStepEntry {
    s8 kind_00;
    s8 up_01;
    s8 down_02;
    s8 pad_03;
    s8 limit_04;
    char pad_05[0x0F];
} ShipMenuCursorHoldStepEntry;

typedef struct ShipMenuCursorHoldStepState {
    char pad_00[0x05];
    s8 current_05;
    char pad_06[0x06];
    s16 count_0C;
    s16 flags_0E;
    u8 mode_10;
    s8 page_11;
    char pad_12[0x05];
    s8 row_17;
    char pad_18[0x54];
    s8 table_6C[0x48];
    ShipMenuCursorHoldStepEntry entries_B4[1];
} ShipMenuCursorHoldStepState;

typedef struct Basis { SkiesDisplayVec position; int angles[3]; u8 unknown[12]; } Basis;

typedef struct ShipSelectorBlendAnglesToSampleObject { u8 unknown[0x44]; int angles[3]; } ShipSelectorBlendAnglesToSampleObject;

typedef struct ShipSelectorBlendAnglesToSampleState {
    u8 unknown_00[5]; s8 current; u8 unknown_06[6];
    s16 timer, flags; u8 enabled; s8 phase; u8 unknown_12[5]; s8 selection;
    u8 unknown_18[0x54]; u8 records[1];
} ShipSelectorBlendAnglesToSampleState;

typedef struct ShipAnimationTransitionHandoffObject {
    u8 unknown_00[0xE8];
    unsigned int animation_E8 /* guest address: Animation * */;
    u8 unknown_EC[0xA0];
    f32 frame_18C;
    f32 speed_190;
} ShipAnimationTransitionHandoffObject;

typedef struct ShipAnimationTransitionHandoffConfig {
    u8 base_records[0x58];
    u8 transition_records[0x68];
    f32 blend_scale_C0;
} ShipAnimationTransitionHandoffConfig;

typedef struct ShipAnimationTransitionHandoffOutput {
    u8 unknown_00[5];
    s8 current_05;
    s8 previous_06;
    u8 unknown_07[0xD];
    s8 state_14;
    s8 transition_15;
    u8 unknown_16;
    s8 base_17;
    u8 unknown_18[2];
    s16 changing_1A;
    u8 unknown_1C[0x50];
    ShipAnimationTransitionHandoffConfig config_6C;
} ShipAnimationTransitionHandoffOutput;

typedef struct Record {
    u8 unknown_00;
    s8 next_01;
    s8 target_02;
    u8 unknown_03;
    s8 value_04;
    s8 alternate_05;
    s16 delay_06;
    s16 hold_08;
    u8 unknown_0A[2];
    u32 sound_0C;
    u8 unknown_10[4];
} Record;

typedef struct ShipAnimationTransitionStepConfig {
    u8 base_records[0x48];
    Record records[6];
    f32 blend_scale_C0;
} ShipAnimationTransitionStepConfig;

typedef struct ShipAnimationTransitionStepOutput {
    u8 unknown_00[5];
    s8 current_05;
    s8 previous_06;
    u8 unknown_07;
    s16 field_08;
    u8 unknown_0A[2];
    u16 field_0C;
    s16 field_0E;
    s8 state_10;
    s8 index_11;
    u8 unknown_12[5];
    s8 base_17;
    u8 unknown_18[2];
    s16 changing_1A;
    s16 timer_1C;
    s16 timer_1E;
    u8 unknown_20[0xC];
    s32 sound_2C;
    u8 unknown_30[0x3C];
    ShipAnimationTransitionStepConfig config_6C;
} ShipAnimationTransitionStepOutput;

typedef struct ShipSelectorRaiseHitCuesChild {
    u8 pad_00[0x24];
    s32 field_24;
} ShipSelectorRaiseHitCuesChild;

typedef struct ShipSelectorRaiseHitCuesState {
    u8 pad_00[0x08];
    GuestPtr child_08;
    u8 pad_0C[0x30];
    s16 count_3C;
    s16 count_3E;
    u8 pad_40[0x2A4];
    s32 first_2E4;
    u8 pad_2E8[0x08];
    s32 second_2F0;
} ShipSelectorRaiseHitCuesState;

typedef struct ShipSelectorRaiseHitCuesOutput {
    u8 pad_00[0x10];
    s8 code_10;
    u8 value_11;
    u8 pad_12[0x04];
    u8 active_16;
} ShipSelectorRaiseHitCuesOutput;

typedef struct ShipSelectorFollowerTaskObject {
    u8 pad_000[0x04];
    u8 kind_04;
    u8 pad_005[0x12F];
    s32 rank_134;
    u8 pad_138[0x04];
    void *buffer_13C;
} ShipSelectorFollowerTaskObject;

typedef struct ShipSelectorFollowerTaskSlot {
    ShipSelectorFollowerTaskObject *object_00;
    u8 *transform_04;
} ShipSelectorFollowerTaskSlot;

typedef struct ShipSelectorFollowerTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    FieldActor *route_24;
} ShipSelectorFollowerTaskTask;

_Static_assert(__builtin_offsetof(ShipGateDrawProbePoseLink, entries_08) == 0x08, "model list item 1 is retail +0x08");
_Static_assert(__builtin_offsetof(ShipGateDrawProbePoseOwner, link_14) == 0x14, "record model list is retail +0x14");
_Static_assert(__builtin_offsetof(ShipSelectorDrawActorObject, flags_24) == 0x24, "the event's flags are at +0x24");
_Static_assert(__builtin_offsetof(ShipSelectorDrawActorObject, buffer_13C) == 0x140,
               "the event's buffer is where ship_selector_follower_task's view stores it");
_Static_assert(__builtin_offsetof(Resources, params) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(Resources, animations) == 0x1C, "record chunk list is retail +0x1C");
_Static_assert(__builtin_offsetof(LeaderRoute, object) == 0x23C, "leader actor work slot is retail +0x23C");
_Static_assert(__builtin_offsetof(Leader, route) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(Context, animation) == 0xE8, "actor motion slot is retail +0xE8");
_Static_assert(__builtin_offsetof(Context, previous_animation) == 0xF0, "actor previous motion slot is retail +0xF0");
_Static_assert(__builtin_offsetof(Context, id) == 0x17A, "actor id is retail +0x17A");
_Static_assert(__builtin_offsetof(Context, frame) == 0x18C, "actor frame is retail +0x18C");
_Static_assert(__builtin_offsetof(Context, blend) == 0x1A4, "actor +0x1A4 keeps its retail offset");
_Static_assert(__builtin_offsetof(Context, resources) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(Context, leader) == 0x1E8, "actor leader slot is retail +0x1E8");
_Static_assert(sizeof(Context) == 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipSelectorCreateWorkSlotSource, params_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(ShipSelectorCreateWorkSlotLeaderRoute, spec_23C) == 0x23C, "leader actor work slot is retail +0x23C");
_Static_assert(__builtin_offsetof(ShipSelectorCreateWorkSlotLeader, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(Container, table_1C) == 0x1C, "record chunk list is retail +0x1C");
_Static_assert(__builtin_offsetof(ShipSelectorStepMotionSequenceObject, animation_E8) == 0xE8, "actor motion slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ShipSelectorStepMotionSequenceObject, previous_F0) == 0xF0, "actor previous motion slot is retail +0xF0");
_Static_assert(__builtin_offsetof(ShipSelectorStepMotionSequenceObject, frame_18C) == 0x18C, "actor frame is retail +0x18C");
_Static_assert(__builtin_offsetof(ShipSelectorStepMotionSequenceObject, start_frame_1A4) == 0x1A4, "actor +0x1A4 keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipSelectorStepMotionSequenceObject, container_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(ShipSelectorStepMotionSequenceObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipSelectorRouteCallbackInner, field_04) == sizeof(void *), "work slot transform is its second host pointer (ship_selector_create_work_slot)");
_Static_assert(__builtin_offsetof(ShipSelectorRouteCallbackState, inner_23C) == 0x23C, "actor work slot is retail +0x23C");
_Static_assert(__builtin_offsetof(ShipSelectorRaiseHitCuesState, child_08) == 0x08, "aux block is retail +0x08");
_Static_assert(__builtin_offsetof(ShipSelectorRaiseHitCuesState, count_3C) == 0x3C, "hit counters are retail +0x3C");
_Static_assert(__builtin_offsetof(ShipSelectorRaiseHitCuesState, first_2E4) == 0x2E4, "row flag is retail +0x2E4");
_Static_assert(__builtin_offsetof(ShipSelectorRaiseHitCuesState, second_2F0) == 0x2F0, "row flag is retail +0x2F0");
_Static_assert(__builtin_offsetof(ShipSelectorFollowerTaskTask, state_19) == 0x19, "task state at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(ShipSelectorFollowerTaskTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");

extern const char ship_no_leader_message[];
extern ShipSelectorCreateWorkSlotTable party_derived_stats;
extern ShipSelectorEventProbeAndToggleGlobal script_byte_variables;
extern ShipRouteRecord *ship_route_entry;
extern void *party_ship_id;
extern s32 ship_route_entry_index;
extern s32 route_fog_draw_unlit;

extern u32 route_chain_list_word(FieldActor *state, s32 index);
extern void route_task_release(ShipSelectorFollowerTaskTask *task);
extern Leader *field_record_spawned_object(u32);
extern void follower_sample_offset(ShipGateDrawProbePoseOutput *, FieldActor *, void *, f32);
extern void ship_selector_update_work_record(ShipSelectorRouteCallbackState *state);
extern u8 ship_animation_config_init(void *object);
extern u8 ship_selector_init_first(void *object);
extern u8 ship_selector_descriptor_init_type20_a(void *object);
extern u8 ship_selector_descriptor_init_type20_b(void *object);
extern u8 ship_selector_descriptor_init_mode2_a(void *object);
extern u8 ship_selector_descriptor_init_mode3_a(void *object);
extern u8 ship_selector_descriptor_init_type3(void *object);
extern u8 ship_selector_descriptor_init_mode_b(void *object);
extern u8 ship_selector_descriptor_init_mode2_b(void *object);
extern u8 ship_selector_config_init_five_rows(void *object);
extern u8 ship_selector_config_init_two_rows(void *object);
extern u8 ship_selector_descriptor_init_mode4_a(void *object);
extern u8 ship_selector_descriptor_init_type2(void *object);
extern u8 ship_selector_descriptor_init_mode4_b(void *object);
extern u8 ship_selector_descriptor_init_mode3_b(void *object);
extern u8 ship_selector_init_last(void *object);
extern void ship_crew_entry_find(void *);
extern void ship_record_update_from_input(ShipSelectorDispatchUpdatesState *state);
extern void ship_record_build_transform(void *destination, Matrix4x4 matrix);
extern void ship_record_reset(void *arg);
extern void ship_gun_display_init(SkiesDisplayControl *effect);
extern void ship_gun_display_post_sound(void *, f32, f32, f32);
extern void ship_display_worker_preset(SkiesDisplayControl *effect, GuestPtr model, u32 kind, u32 size);
extern void ship_owner_bind_matrices(s32, void *, void *);
extern void ship_context_build_matrix(void *destination, FieldActor *route, void *position_offset, void *rotation_offset, void *callback);
extern void ship_context_apply_position_rotation(void *, void *);
extern void ship_actor_sample_animation_into(void *, void *);
extern void ship_actor_draw_static(FieldActor *context, void *nested);
extern void ship_actor_draw_animated(FieldActor *context, void *nested);
extern void ship_lane_sample_with_facing(void *transform, s32 index, double value);
extern void ship_lane_table_sample(ShipSelectorEventProbeAndToggleBasis *out, s32 mode, f32 value);
extern s32 script_actor_step(FieldActor *route);
extern void actor_script_state_free(FieldActor *route);
extern void actor_script_state_create(ShipSelectorFollowerTaskTask *task);
extern void scene_light_direction_angles(Vec3f *, Angles *);
extern void debug_print_compiled_out(const char *, ...);
extern void words_copy_block(void *, const void *, s32);
extern void arena_free_list0_clone(void *pointer);
extern void *arena_allocate_tracked(u32 size);
extern void route_object_draw_blended(FieldActor *context, ShipSelectorDrawActorObject *object);
extern void route_object_draw_with_textures(FieldActor *context, ShipSelectorDrawActorObject *object);
extern void route_object_draw_deferred_fog(void *);
extern void script_request_queue(int identifier);
extern void script_request_queue_tag1(int value);
extern void texture_cache_release_list(void *resource, s32 mode);
extern void texture_cache_register_list(void *resource);
extern f64 fn_802629B0(double y, f64 x);
extern f32 angle_sine_16bit(s32 angle);
extern f32 vector_length(const Vec3f *vector);
extern void render_matrix_set_identity(void *);
extern void *memset(void *destination, int value, unsigned int size);

void ship_selector_event_probe_and_toggle(FieldActor *__restrict state, ShipSelectorEventProbeAndToggleEvent *event);
void ship_selector_event_apply_mode(void *context, EventState *event);
void ship_gate_draw_probe_pose(FieldActor *actor, void *event, s32 mode);
void ship_selector_event_bob_step(ShipSelectorEventBobStepState *state, ShipSelectorEventBobStepEvent *event, s32 mode);
void ship_selector_draw_actor(FieldActor *context, ShipSelectorDrawActorObject **object_ref);
void ship_selector_update(Context *context, Bundle *bundle);
void ship_map_cursor_state_step(ShipMapCursorStateStepObject *object, ShipMapCursorStateStepRecord *record);
void ship_record_publish_wrapped_coordinates(void *state, void *record);
void ship_record_sync_position(ShipRecordSyncPositionObject *object, ShipRecordSyncPositionRecord *record);
void ship_selector_pick_row_by_range(ShipSelectorAdvanceToWantedRowOwner *owner, ShipSelectorAdvanceToWantedRowState *state);
void ship_selector_advance_to_wanted_row(ShipSelectorAdvanceToWantedRowOwner *owner, ShipSelectorAdvanceToWantedRowShipSelectorAdvanceToWantedRowState *state);
void ship_selector_resources_free(ShipSelectorResourcesFreeRecord *record);
ShipSelectorCreateWorkSlotSlot *ship_selector_create_work_slot(FieldActor *route);
void ship_selector_dispatch_updates(void *object, ShipSelectorDispatchUpdatesState *state, ShipSelectorDispatchUpdatesOutput *output);
void ship_selector_step_motion_sequence(ShipSelectorStepMotionSequenceObject *object, Output *output);
void ship_selector_pose_models(void *object, void *context);
void matrix_transform_copy_to_object(void *transform, void *destination);
void ship_selector_route_callback(ShipSelectorRouteCallbackState *state);
void ship_path_sample_forward(ShipLaneTableSampleOutput *out, int index, float value);
void ship_selector_spring_bank_yaw_pitch(State *state, Controller *controller);
void ship_selector_resource_record_init(void *context, void *object);
void ship_route_record_set_byte_07(unsigned char *record, int value_wide);
s32 ship_positions_within_10_then_sample(void *unused, float first_angle, float second_angle);
void ship_object_copy_transform_state(const ShipObjectCopyTransformStateState *source, ShipObjectCopyTransformStateState *destination);
void ship_menu_cursor_hold_step(void *unused, ShipMenuCursorHoldStepState *state);
void ship_selector_blend_angles_to_sample(ShipSelectorBlendAnglesToSampleObject *object, ShipSelectorBlendAnglesToSampleState *state);
void ship_animation_transition_handoff(ShipAnimationTransitionHandoffObject *object, ShipAnimationTransitionHandoffOutput *output);
void ship_animation_transition_step(ShipAnimationTransitionHandoffObject *object, ShipAnimationTransitionStepOutput *output);
void ship_selector_raise_hit_cues(ShipSelectorRaiseHitCuesState *state, ShipSelectorRaiseHitCuesOutput *output);
void ship_selector_follower_task(ShipSelectorFollowerTaskTask *task);
void ship_route_slot_route_callback(void *object);

/* --- 0x80124634: selector event handler: probe the position and toggle enable --- */

/* The state record never overlaps the stack probe: the __restrict contract lets the compiler
 * read the position before the probe stores and hoist the restore loads (retail shape). */
/*
 * ship_selector_event_probe_and_toggle: selector event handler: probe the position and toggle enable.
 *
 * Game: kind 0x18 samples the animation table at the saved position and the other kinds toggle, as
 *   the decompiled source.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: writes the state.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_selector_event_probe_and_toggle(FieldActor *__restrict state, ShipSelectorEventProbeAndToggleEvent *event) {
    ShipSelectorEventProbeAndToggleProbe probe;
    f32 x;
    f32 y;
    f32 z;
    s32 value;
    u32 result;
    s8 index;
    ShipSelectorEventProbeAndToggleContainer *container;
    ShipSelectorEventProbeAndToggleTable *table;

    switch (event->kind_04) {
    case 0x18:
        x = state->position.x;
        y = state->position.y;
        z = state->position.z;
        probe.saved.z = z;
        probe.saved.y = y;
        probe.saved.x = x;
        ship_lane_table_sample(&probe.basis, 1, 0.0f);
        if (probe.basis.position.x != event->target_54.x || probe.basis.position.y != event->target_54.y || probe.basis.position.z != event->target_54.z) {
            if (event->done_34 == 0) {
                script_request_queue(0x74CC);
            }
            value = 0;
        } else {
            value = 2;
        }
        ship_gate_draw_probe_pose(state, event, value);
        state->position.z = probe.saved.z;
        state->position.y = probe.saved.y;
        state->position.x = probe.saved.x;
        break;
    case 0x1D:
        if (script_byte_variables.flag_C0 == 1) {
            if (event->enabled_05 == 0) {
                event->enabled_05 = 1;
                event->shown_06 = -1;
                event->flag_17 = 1;
                event->pending_1A = 0;
            }
        } else if (event->enabled_05 == 1) {
            event->enabled_05 = 0;
            event->shown_06 = -1;
            event->flag_17 = 0;
            event->pending_1A = 0;
        }
        if (event->pending_1A == 0 && event->enabled_05 != event->shown_06) {
            event->pending_1A = 1;
            if (event->enabled_05 == -1) {
                event->enabled_05 = 0;
            }
            event->shown_06 = event->enabled_05;
            index = event->enabled_05;
            container = ((ShipSelectorEventProbeAndToggleContainer *)skies_host_address(state->input));
            if (event->mode_07 != 0) {
                result = route_chain_list_word(state, index);
                state->mode_198 = 0;
                state->previous = state->current_E8;
                state->current_E8 = result;
                state->done_19C = 0;
                state->previous_frame = state->frame;
                state->frame = 0.0f;
                state->blend = 0.0f;
            } else {
                state->frame = 0.0f;
                table = ((ShipSelectorEventProbeAndToggleTable *)skies_host_address(container->table_1C));
                state->current_E8 = (table->count_00 > index) ? table->entries_04[index] : 0;
            }
            ship_object_copy_transform_state(state, event);
        }
        break;
    }
    event->done_34 = 1;
}

/* --- 0x80124870: selector event handler: apply a fixed mode --- */

/*
 * ship_selector_event_apply_mode: selector event handler: apply a fixed mode.
 *
 * Game: for its event type applies the mode and conditionally sends a follow-up value.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: writes the state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_selector_event_apply_mode(void *context, EventState *event) {
    switch (event->type_04) {
    case 0x18:
        ship_gate_draw_probe_pose(context, event, 1);
        if (event->field_34 == 1) {
            script_request_queue_tag1(0x74CC);
        }
        break;
    }
}

/* --- 0x801248C4: draw the gate object's probe pose --- */

/*
 * Departure from the decomp: the
 * actor (a 0x270-byte payload) keeps its retail layout: its model (+0xE4), motion
 * (+0xE8) and field record (+0x1C8) slots are guest addresses, and so is the record's
 * +0x14 model list with its items (model_data.h, as field_record_model_textures's override reads
 * them). The probe model is item 1's mesh word, a guest address copied into +0xE4 as
 * it is; the motion goes to follower_sample_offset as a host pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * With a second model in the record's list, draws the actor once with that model at
 * its animated offset (follower_sample_offset), tinted, with the event's mode applied
 * (ship_selector_event_bob_step), at frame 1 and a fixed scale with route_fog_draw_unlit raised (route_object_draw_deferred_fog),
 * then restores the position, offsets, angles, frame, scale and model.
 */

void ship_gate_draw_probe_pose(FieldActor *actor, void *event, s32 mode)
{
    ShipGateDrawProbePoseOutput output;
    u8 saved[0x24];
    Vec3f position;
    Vec3f offset;
    Vec3f *position_view = &position;
    Vec3f *offset_view = &offset;
    s32 angleX;
    s32 angleY;
    s32 angleZ;
    GuestPtr model;
    Vec3f *pos;
    s16 frame;
    s16 step;
    s32 flag;
    f32 save_z;
    f32 save_x;
    f32 save_y;
    f32 o_z;
    f32 o_x;
    f32 o_y;
    f32 r_z;
    f32 r_x;
    f32 r_y;
    f32 scale;
    f32 y;
    f32 z;
    f32 x;
    f32 dz;
    f32 pos_z;
    f32 pos_x;
    f32 dx;
    f32 pos_y;
    f32 dy;

    model = actor->model_E4;
    if (((ShipGateDrawProbePoseLink *)HOST(((ShipGateDrawProbePoseOwner *)HOST(actor->input))->link_14))->entries_08 == 0) {
        return;
    }
    actor->model_E4 = ((GuestPtr *)HOST(((ShipGateDrawProbePoseLink *)HOST(((ShipGateDrawProbePoseOwner *)HOST(actor->input))->link_14))->entries_08))[0];
    pos = &actor->position;
    save_x = pos->x;
    save_y = pos->y;
    save_z = pos->z;
    position.z = save_z;
    position.y = save_y;
    position.x = save_x;
    words_copy_block(saved, pos, 0x24);
    o_x = actor->offset.x;
    o_y = actor->offset.y;
    o_z = actor->offset.z;
    offset.z = o_z;
    offset.y = o_y;
    offset.x = o_x;
    angleX = actor->velocity_C0;
    angleY = actor->heading_C4;
    angleZ = actor->angle_C8;
    follower_sample_offset(&output, actor, HOST(actor->current_E8), actor->frame);
    pos_z = actor->position.z;
    dz = output.z;
    pos_y = actor->position.y;
    dy = output.y;
    pos_x = actor->position.x;
    dx = output.x;
    z = pos_z + dz;
    y = pos_y + dy;
    x = pos_x + dx;
    actor->position.z = z;
    actor->position.y = y;
    actor->position.x = x;
    actor->offset.y += 5.0f;
    actor->scale.x = 1.0f;
    actor->scale.y = 0.1f;
    actor->scale.z = 1.0f;
    ship_selector_event_bob_step(actor, event, mode);
    frame = actor->enabled_16C;
    step = actor->phase_16E;
    actor->enabled_16C = 1;
    actor->phase_16E = 0;
    scale = actor->fade;
    actor->fade = 170.0f;
    flag = route_fog_draw_unlit;
    route_fog_draw_unlit = 1;
    route_object_draw_deferred_fog(actor);
    actor->fade = scale;
    route_fog_draw_unlit = flag;
    actor->enabled_16C = frame;
    actor->phase_16E = step;
    r_z = offset_view->z;
    r_y = offset_view->y;
    r_x = offset_view->x;
    actor->offset.z = r_z;
    actor->offset.y = r_y;
    actor->offset.x = r_x;
    actor->velocity_C0 = angleX;
    actor->heading_C4 = angleY;
    actor->angle_C8 = angleZ;
    words_copy_block(&actor->position, saved, 0x24);
    actor->position.z = position_view->z;
    actor->position.y = position_view->y;
    actor->position.x = position_view->x;
    actor->model_E4 = model;
}

/* --- 0x80124A7C: advance the selector's bob animation --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * ship_selector_event_bob_step: advance the selector's bob animation.
 *
 * Game: counts the event animation, applies the triangular offset to the two horizontal fields in
 *   the base state and the counter to the vertical field for states 4 and 1.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_selector_event_bob_step(ShipSelectorEventBobStepState *state, ShipSelectorEventBobStepEvent *event, s32 mode) {
    s16 period;
    f32 value;

    if (mode != 0) {
        event->count_30++;
        if (0.0f == state->field_18C) {
            event->count_30 = 0;
        }

        if (event->state_05 == 0) {
            value = 0.0f;
            if (mode == 1) {
                period = 0x28;
                if (event->count_30 >= 0x50) {
                    event->count_30 = 0;
                }
            } else {
                period = 0x3C;
                if (event->count_30 >= 0x78) {
                    event->count_30 = 0;
                }
            }

            if (event->count_30 / period == 0) {
                value -= 0.002f * event->count_30;
            } else {
                value = -(0.002f * period);
                value += 0.002f * (event->count_30 - period);
            }

            state->field_50 += value;
            state->field_58 += value;
        }

        if (event->state_05 == 4) {
            state->field_B8 -= 0.15f * event->count_30;
        }

        if (event->state_05 == 1) {
            state->field_B8 -= 6.0f;
            state->field_B8 -= 0.15f * event->count_30;
        }

        if (event->state_05 == 5) {
            state->field_B8 -= 6.0f;
            state->field_B8 += 0.15f * event->count_30;
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80124C68: draw a selector object's actor --- */

/*
 * Departure from the decomp: the actor
 * (a 0x270-byte payload) keeps its retail layout, so its animation slot (+0xE8) holds
 * a guest address (guest.h). The decomp tested it as an 8-byte pointer, the guest
 * address with the secondary motion slot (+0xEC) after it, so an actor with only the
 * secondary slot set was drawn as animated (ship_actor_draw_animated). The event keeps the view its
 * writer ship_selector_follower_task declares (host pointers), so its buffer is read where that view
 * stores it, after the s32 at +0x134 and four pad bytes (host +0x140); the decomp read
 * the pointer at the raw retail +0x13C.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * With the event's flag 0x2000 (+0x24) and a nonzero state (+0x00), draws the actor
 * with the event's buffer (ship_actor_draw_animated with an animation, else ship_actor_draw_static); without
 * the flag and with a nonzero state, draws the actor (route_object_draw_blended with the event's
 * +0x07 byte set, else route_object_draw_with_textures).
 */

/* The event as ship_selector_follower_task (its writer) and ship_selector_create_work_slot declare it. */

/*
 * ship_selector_draw_actor: draws a selector object's actor.
 *
 * Game: not established beyond the code: an actor drawn under an event's buffer (ship_selector_follower_task
 *   writes the event).
 * In: context, object_ref (the actor); the event's flag 0x2000 (+0x24), state (+0x00) and buffer.
 * Out: nothing.
 * Side effects: draws the actor with the event's buffer (ship_actor_draw_animated with an animation, else
 *   ship_actor_draw_static), or plainly (route_object_draw_blended or route_object_draw_with_textures).
 * Confirmed: read from code; it read the animation slot as an 8-byte pointer, found once
 *   layoutcheck took operators from the AST and fixed in PR #43 (the development notes
 *   "The macro blind spot").
 */
void ship_selector_draw_actor(FieldActor *context, ShipSelectorDrawActorObject **object_ref) {
    ShipSelectorDrawActorObject *object = *object_ref;

    if ((object->flags_24 & 0x2000) != 0) {
        void *nested = object->buffer_13C;

        if (object->state_00 != 0) {
            if (context->current_E8 != 0) {
                ship_actor_draw_animated(context, nested);
            } else {
                ship_actor_draw_static(context, nested);
            }
        }
    } else if (object->state_00 != 0) {
        if (object->flag_07 != 0) {
            route_object_draw_blended(context, object);
        } else {
            route_object_draw_with_textures(context, object);
        }
    }
}

/* --- 0x80124CE4: update a selector object (menu ship --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout: its motion
 * (+0xE8), previous motion (+0xF0), field record (+0x1C8) and leader (+0x1E8, a task:
 * its guest address) slots are guest addresses, and so are the record's parameter list
 * (+0x10) and +0x1C chunk list (model_data.h), whose words are copied into +0xE8 as
 * they are. route_chain_list_word returns the list's retail word as a u32 (its override); the
 * decomp declared it `void *`, whose upper half the host leaves undefined. The
 * leader's actor holds its work object at +0x23C as a guest address; the work object,
 * the event and the bundle keep the views the decomp declares.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * See decompiled source: updates the event's input and
 * selection (and the shared script_byte_variables selection), plays the step sound, poses the
 * primary and secondary models, turns toward the target for kinds 28/36, applies the
 * flag-driven moves, switches the motion on a state change (blended through
 * route_chain_list_word while counting down, else straight from the chunk list) and either poses
 * the model or, for a follower (flag 0x2000), follows its leader's selection and rank
 * mask.
 */

/* Opaque ranges preserve observed member offsets, not inferred semantics. */
/* Matching-only sample extent: retail reserves 0x24 bytes at each sample
 * slot although ship_lane_table_sample only writes the first 0x18 bytes. */
/* Retail passes the flags word in r5; ship_record_publish_wrapped_coordinates never reads it. */
static inline void turn_toward(Context *context, s32 *angles, s32 *difference) {
    s16 i;
    for (i = 0; i < 3; i++) {
        difference[i] = (u32)angles[i] - (u32)context->rotation[i];
        if (difference[i] >= 32768)
            difference[i] = (u32)difference[i] - 65536u;
        if (difference[i] <= -32768)
            difference[i] = (u32)difference[i] + 65536u;
        context->rotation[i] = (u32)context->rotation[i] + (u32)difference[i];
    }
}
void ship_selector_update(Context *context, Bundle *bundle) {
    Object *object = bundle->event;
    Object *linked;
    Primary *primary, *target, *secondary;
    TransformObject transform;
    /* Matching-only Route-sized storage, using the proven ship_selector_create_work_slot mechanism.
     * The only accessed member is leader at 0x1e8. */
    Context scratch;
    Context *work;
    /* Matching-only declaration layout maps samples to retail +74/+98 and
     * +2c/+50, with delta +08, angles +14 and differences +20. */
    LocalSample b, a, d, c;
    Angles difference, angles;
    Vec3f delta;
    work = &scratch;
    ship_map_cursor_state_step(context, object);
    if (object->flags & 0x40)
        ship_selector_advance_to_wanted_row(context, object);
    else {
        ship_selector_pick_row_by_range(context, object);
        ship_record_sync_position(context, object);
        if (object->countdown != 0)
            object->countdown--;
    }
    if ((object->flags & 8) && !(((object->buttons & 0x7f) != 0) | (object->input != 0)) &&
        object->locked == 0) {
        ship_lane_table_sample(&a.sample, 1, 0.0f);
        ship_lane_table_sample(&b.sample, 1, 5.0f);
        if (object->selected <= 1) {
            if (a.sample.position.y - b.sample.position.y >= 1.0f)
                object->selected = 1;
            else
                object->selected = 0;
        }
        (*(SelectionState *)&script_byte_variables).selected = object->selected;
    }
    if (object->flags & 0x4000) {
        s32 selected = (s8)(*(SelectionState *)&script_byte_variables).selected;
        if (selected != object->selected &&
            !((selected < 0) | (selected >= object->count))) {
            object->selected = selected;
            object->state = (s8)object->selection_table[selected * 14];
            object->changing = 0;
        }
    }
    if (object->flags & 0x10) {
        void *sound = bundle->sound;
        Entry *entries = object->entries;
        Entry *entry = &entries[object->entry];
        if (object->state == entry->state && object->frame == (s8)entry->frame)
            ship_gun_display_post_sound(sound, context->position.x, context->position.y,
                        context->position.z);
    }
    {
        Primary *model = bundle->primary;
        if (object->flags & 0x10000)
            ship_selector_pose_models(context, model);
        else {
            render_matrix_set_identity(model);
            ship_context_apply_position_rotation(model, context);
        }
    }

    if (object->flags & 0x20) {
        secondary = bundle->secondary;
        if (object->flags & 0x400) {
            context->rotation[0] = 0;
            context->rotation[1] = 0;
            context->rotation[2] = 0;
        } else
            ship_selector_spring_bank_yaw_pitch(context, secondary);
        primary = bundle->primary;
        ship_lane_table_sample(&secondary->first, 1, 0.0f);
        ship_lane_table_sample(&secondary->second, 1, -1.0f);
        primary->delta.x =
            secondary->first.position.x - secondary->second.position.x;
        primary->delta.y =
            secondary->first.position.y - secondary->second.position.y;
        primary->delta.z =
            secondary->first.position.z - secondary->second.position.z;
    }
    if (object->flags & 0x1000)
        context->rotation[1] = (u32)context->rotation[1] + 0x8000u;
    switch (object->kind) {
    case 28:
    case 36:
        ship_crew_entry_find(party_ship_id);
        ship_lane_table_sample(&c.sample, 0, 0.0f);
        ship_lane_table_sample(&d.sample, 1, 0.0f);
        delta.x = c.sample.position.x - d.sample.position.x;
        delta.y = c.sample.position.y - d.sample.position.y;
        delta.z = c.sample.position.z - d.sample.position.z;
        scene_light_direction_angles(&delta, &angles);
        turn_toward(context, angles, difference);
        break;
    }
    if (object->flags & 0x380)
        ((void (*)(void *, void *, u32))ship_record_publish_wrapped_coordinates)(context, object, object->flags);

    if (!(object->flags & 0x8000)) {
        if (object->countdown != 0)
            object->countdown--;
        if (object->changing == 0 && object->state != object->previous) {
            if ((object->kind == 26) | (object->kind == 27))
                object->countdown = 1;
            else
                object->countdown = 5;
        }
    }
    if (object->flags & 1) {
        switch (object->entries[object->entry].mode) {
        case 0:
            ship_menu_cursor_hold_step(context, object);
            break;
        case 1:
            ship_selector_blend_angles_to_sample(context, object);
            break;
        }
    }
    if (object->changing == 0 && object->state != object->previous) {
        s8 state;
        Resources *resources;
        object->changing = 1;
        if (object->state == -1)
            object->state = 0;
        object->previous = object->state;
        state = object->state;
        resources = HOST(context->resources);
        if (object->countdown != 0) {
            u32 animation = route_chain_list_word(context, state);
            context->transition = 0;
            context->previous_animation = context->animation;
            context->animation = animation;
            context->transition_frame = 0;
            context->previous_frame = context->frame;
            context->frame = 0.0f;
            context->blend = 0.0f;
        } else {
            AnimationTable *table;
            context->frame = 0.0f;
            table = HOST(resources->animations);
            context->animation = (table->count > state) ? table->entries[state] : 0;
        }
        ship_object_copy_transform_state(context, object);
    }
    if (!(object->flags & 0x2000)) {
        target = bundle->primary;
        if (object->flags & 0x10000)
            ship_selector_pose_models(context, target);
        else {
            render_matrix_set_identity(target->transform);

            ship_context_apply_position_rotation(target->transform, context);
            if (context->animation != 0) {
                ship_actor_sample_animation_into(context, &transform);
                ship_context_apply_position_rotation(target->transform, &transform);
            }
            ship_owner_bind_matrices(1, target, target->transform);
        }
        if ((object->flags & 0x1800) && (s32)(u8)object->selected == 2)
            object->mask_or_rank = 0;
    } else {
        Params *table = HOST(((Resources *)HOST(context->resources))->params);
        s32 identifier;
        if (table->count > 14)
            identifier = table->values[14];
        else
            identifier = 0;
        work->leader = GUEST(field_record_spawned_object(identifier));
        if (work->leader == 0)
            debug_print_compiled_out(ship_no_leader_message, context->id);
        linked = *(Object **)HOST(((Leader *)HOST(work->leader))->route->object);
        if (object->state != object->previous)
            object->changing = 0;
        {
            s8 selected = linked->selected;
            if (selected < object->count && object->selected != selected)
                object->selected = selected;
        }
        {
            s32 index = object->mask_or_rank;
            s32 mask = linked->mask_or_rank;
            u32 bit = 1;
            if (mask != 0) {
                bit <<= index;
                if (bit & mask)
                    object->active = 0;
            }
        }
    }
}

/* --- 0x801253E8: step a map cursor record's state --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

static inline s32 ship_map_cursor_state_step_sync(ShipMapCursorStateStepObject *object, ShipMapCursorStateStepRecord *record)
{
    s16 i;
    s32 changed;
    f32 delta;

    changed = 0;
    for (i = 0; i < 3; i++) {
        delta = object->position_38[i] - record->position_38[i];
        if ((delta <= -1.0f) | (delta >= 1.0f)) {
            changed = 1;
            record->position_38[i] = object->position_38[i];
        }
    }
    return changed;
}

/*
 * ship_map_cursor_state_step: step a map cursor record's state.
 *
 * Game: by kind drives the record's moved phase from the object position and mirrors it into
 *   script_byte_variables +0xC0.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_map_cursor_state_step(ShipMapCursorStateStepObject *object, ShipMapCursorStateStepRecord *record)
{
    ShipMapCursorStateStepBasis current;
    ShipMapCursorStateStepBasis next;
    s8 previous;
    s32 mode;
    s32 ready;

    switch (record->kind_04) {
    case 0x24:
        if (record->moved_17 == 2) {
            if (object->link_E8 == 0) {
                ready = 0;
            } else if (object->limit_18C > (f32)((ShipMapCursorStateStepLink *)skies_host_address(object->link_E8))->count_04 - record->rate_12C * object->scale_190 - record->offset_130) {
                ready = 1;
            } else {
                ready = 0;
            }
            if (ready == 1 && record->active_05 == 2) {
                record->moved_17 = 0;
                (*(ShipMapCursorStateStepState *)&script_byte_variables).moved_C0 = record->moved_17;
            }
        } else {
            ship_lane_table_sample(&current, 1, 0.0f);
            ship_lane_table_sample(&next, 1, 1.0f);
            if (next.values[1] - current.values[1] >= 0.1f) {
                record->pending_138 = 1;
            } else if (record->pending_138 == 1) {
                record->pending_138 = 0;
                record->moved_17 = 2;
                (*(ShipMapCursorStateStepState *)&script_byte_variables).moved_C0 = record->moved_17;
            }
        }
        break;
    case 0x1B:
        previous = (*(ShipMapCursorStateStepState *)&script_byte_variables).moved_C0;
        if (record->mode_32 != 0) {
            if (ship_map_cursor_state_step_sync(object, record) == 1) {
                record->moved_17 = 1;
            }
            (*(ShipMapCursorStateStepState *)&script_byte_variables).moved_C0 = record->moved_17;
        }
        if (previous == 2) {
            ship_object_copy_transform_state(object, record);
            record->moved_17 = 0;
            record->mode_32 = 1;
            (*(ShipMapCursorStateStepState *)&script_byte_variables).moved_C0 = record->moved_17;
        }
        break;
    case 0x19:
        previous = (*(ShipMapCursorStateStepState *)&script_byte_variables).moved_C0;
        if (record->mode_32 != 0) {
            if (ship_map_cursor_state_step_sync(object, record) == 1) {
                record->moved_17 = 3;
                (*(ShipMapCursorStateStepState *)&script_byte_variables).moved_C0 = record->moved_17;
            }
        } else if (previous == 2) {
            ship_object_copy_transform_state(object, record);
            record->moved_17 = 2;
            record->flags_24 |= 0x40;
            record->mode_32 = 1;
            (*(ShipMapCursorStateStepState *)&script_byte_variables).moved_C0 = record->moved_17;
        }
        break;
    case 0x1A:
        mode = (*(ShipMapCursorStateStepState *)&script_byte_variables).moved_C0;
        if (mode == 2) {
            record->moved_17 = 2;
            record->flags_24 &= ~0x8U;
        }
        break;
    case 0x1D:
        mode = (*(ShipMapCursorStateStepState *)&script_byte_variables).moved_C0;
        if (mode == 1) {
            record->moved_17 = 1;
        } else {
            record->moved_17 = 0;
        }
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80125750: normalise up to three wrapped coordinates and publish them --- */

/*
 * ship_record_publish_wrapped_coordinates: normalise up to three wrapped coordinates and publish them.
 *
 * Game: by the record flags normalises each coordinate and stores it in the state.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_record_publish_wrapped_coordinates(void *state, void *record) {
    u8 *state_bytes = (u8 *)state;
    u8 *record_bytes = (u8 *)record;

    if ((*(u32 *)(record_bytes + 0x24) & 0x80) != 0) {
        if (*(s32 *)(record_bytes + 0x44) >= 0x8000) {
            *(s32 *)(record_bytes + 0x44) -= 0x10000;
        }
        if (*(s32 *)(record_bytes + 0x44) <= -0x8000) {
            *(s32 *)(record_bytes + 0x44) += 0x10000;
        }
        *(s32 *)(state_bytes + 0x44) = *(s32 *)(record_bytes + 0x44);
    }

    if ((*(u32 *)(record_bytes + 0x24) & 0x100) != 0) {
        if (*(s32 *)(record_bytes + 0x48) >= 0x8000) {
            *(s32 *)(record_bytes + 0x48) -= 0x10000;
        }
        if (*(s32 *)(record_bytes + 0x48) <= -0x8000) {
            *(s32 *)(record_bytes + 0x48) += 0x10000;
        }
        *(s32 *)(state_bytes + 0x48) = *(s32 *)(record_bytes + 0x48);
    }

    if ((*(u32 *)(record_bytes + 0x24) & 0x200) == 0) {
        return;
    }
    if (*(s32 *)(record_bytes + 0x4C) >= 0x8000) {
        *(s32 *)(record_bytes + 0x4C) -= 0x10000;
    }
    if (*(s32 *)(record_bytes + 0x4C) <= -0x8000) {
        *(s32 *)(record_bytes + 0x4C) += 0x10000;
    }
    *(s32 *)(state_bytes + 0x4C) = *(s32 *)(record_bytes + 0x4C);
}

/* --- 0x80125820: sync a record's position copies and settle --- */

static inline s32 ship_record_sync_position_differs(const ShipMapCursorStateStepBasis *current, const ShipMapCursorStateStepBasis *next)
{
    s16 i;
    f32 delta;

    for (i = 0; i < 3; i++) {
        delta = current->values[i] - next->values[i];
        if ((delta <= -0.01f) | (delta >= 0.01f)) {
            return 1;
        }
    }
    return 0;
}

static inline s32 ship_record_sync_position_sync(ShipRecordSyncPositionObject *object, ShipRecordSyncPositionRecord *record)
{
    s16 i;
    s32 changed;
    f32 delta;

    changed = 0;
    for (i = 0; i < 3; i++) {
        delta = object->position_38[i] - record->position_38[i];
        if ((delta <= -0.01f) | (delta >= 0.01f)) {
            changed = 1;
            record->position_38[i] = object->position_38[i];
        }
    }
    return changed;
}

/*
 * ship_record_sync_position: sync a record's position copies and settle.
 *
 * Game: in mode 0 copies each lane of the object position that moved by more than 0.01 and settles
 *   the moved flag.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_record_sync_position(ShipRecordSyncPositionObject *object, ShipRecordSyncPositionRecord *record)
{
    ShipMapCursorStateStepBasis next;
    ShipMapCursorStateStepBasis current;

    if (record->mode_0A != 0) {
        return;
    }
    if (record->moved_17 == 0 && record->active_05 == 0) {
        if (ship_record_sync_position_sync(object, record) != 0) {
            record->moved_17 = 1;
            (*(ShipRecordSyncPositionState *)&script_byte_variables).moved_C0 = record->moved_17;
        }
    }
    if (record->moved_17 == 1 && record->active_05 == 1) {
        f32 angle = 1.0f + record->angle_120;

        ship_lane_table_sample(&current, 1, record->angle_120);
        ship_lane_table_sample(&next, 1, angle);
        if (ship_record_sync_position_differs(&current, &next) == 0 &&
            ship_route_entry_index == record->index_20 - 1) {
            ship_object_copy_transform_state(object, record);
            record->moved_17 = 0;
            (*(ShipRecordSyncPositionState *)&script_byte_variables).moved_C0 = record->moved_17;
        }
    }
}

/* --- 0x80125A08: pick the next effect row by range --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * ship_selector_pick_row_by_range: pick the next effect row by range.
 *
 * Game: uses the 0xE-byte row of state +0x6C and switches rows when the target is within range.
 * In: owner, state.
 * Out: none.
 * Side effects: writes the state.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_selector_pick_row_by_range(ShipSelectorAdvanceToWantedRowOwner *owner, ShipSelectorAdvanceToWantedRowState *state)
{
    s16 i;
    s8 *row;
    s8 *entry;
    s32 offset;
    s8 current;
    s32 row_index;
    s32 ok;
    ShipSelectorAdvanceToWantedRowTable *table;

    table = &state->table_6C;
    row_index = state->row_17;
    offset = row_index * 0xE;
    current = state->current_05;
    row = table->rows_00 + offset;
    if (current == row[0]) {
        return;
    }
    if (owner->target_E8 == 0) {
        ok = 0;
    } else if (owner->limit_18C > (f32)((ShipSelectorAdvanceToWantedRowTarget *)skies_host_address(owner->target_E8))->value_04 - table->rate_C0 * owner->scale_190 - table->offset_C4) {
        ok = 1;
    } else {
        ok = 0;
    }
    if (ok == 1) {
        state->field_1A = 0;
        for (entry = row, i = 0; i < 12; entry++, i++) {
            if (entry[2] == 0xFF) {
                return;
            }
            if (state->wanted_06 == entry[2]) {
                state->current_05 = table->rows_00[offset + i + 3];
                state->kind_07 = 2;
                return;
            }
        }
    } else if (row_index == 1 && current == table->rows_00[0x10]) {
        state->field_1A = 0;
        state->wanted_06 = -2;
        state->current_05 = table->rows_00[0x11];
        state->kind_07 = 5;
        script_request_queue_tag1(0x74CC);
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80125B60: advance the row selection toward the wanted entry --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * ship_selector_advance_to_wanted_row: advance the row selection toward the wanted entry.
 *
 * Game: returns early while locked or already there; otherwise steps as the decompiled source.
 * In: owner, state.
 * Out: none.
 * Side effects: writes the state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_selector_advance_to_wanted_row(ShipSelectorAdvanceToWantedRowOwner *owner, ShipSelectorAdvanceToWantedRowShipSelectorAdvanceToWantedRowState *state)
{
    ShipSelectorAdvanceToWantedRowTable *table;
    s16 i;
    s8 *row;
    s32 offset;
    s32 ok;
    s32 current;

    table = &state->table_6C;
    if (((state->mode_10 & 0x7F) != 0) | (state->flags_0E != 0)) {
        return;
    }
    if (state->lock_12 != 0) {
        return;
    }
    offset = state->row_17 * 0xE;
    current = state->current_05;
    row = table->rows_00 + offset;
    if (current == row[0]) {
        return;
    }
    if (owner->target_E8 == 0) {
        ok = 0;
    } else if (owner->limit_18C > (f32)((ShipSelectorAdvanceToWantedRowTarget *)skies_host_address(owner->target_E8))->value_04 - table->rate_C0 * owner->scale_190 - table->offset_C4) {
        ok = 1;
    } else {
        ok = 0;
    }
    if (ok != 1) {
        return;
    }
    state->field_1A = 0;
    for (i = 0; i < 12; row++, i++) {
        if (row[2] == 0xFF) {
            return;
        }
        if (state->wanted_06 == row[2]) {
            state->current_05 = table->rows_00[offset + i + 3];
            return;
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80125C90: free a four-pointer resource owner --- */

/*
 * ship_selector_resources_free: free a four-pointer resource owner.
 *
 * Game: releases the four resources and the optional nested allocation.
 * In: the owner.
 * Out: none.
 * Side effects: frees.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_selector_resources_free(ShipSelectorResourcesFreeRecord *record) {
    if (record != 0) {
        u8 *nested;

        arena_free_list0_clone(record->first);
        arena_free_list0_clone(record->second);
        if (record->optional != 0) {
            arena_free_list0_clone(record->optional);
        }

        nested = record->nested;
        if (nested != 0) {
            memset(nested + 0x14, 0, 0x1C);
            memset(nested + 0x4C, 0, 0x1C);
            memset(nested + 0x30, 0, 0x1C);
            arena_free_list0_clone(nested);
        }

        memset(record, 0, sizeof(*record));
        arena_free_list0_clone(record);
    }
}

/* --- 0x80125D40: create a selector object's work slot --- */

/*
 * Departure from the decomp: the
 * actor (a 0x270-byte payload) keeps its retail layout: its texture list (+0x100),
 * field record (+0x1C8), model (+0x1E4), leader (+0x1E8, a task: its guest address),
 * work (+0x23C) and anchor (+0x240) slots are guest addresses, and so is the record's
 * parameter list (+0x10, model_data.h). The leader's actor holds its work slot at
 * +0x23C as a guest address. The work slot and the objects it holds keep the views the
 * decomp declares (host pointers); see the report on their layout. The sound effect is
 * a display control at retail layout (display_control.h), allocated at its sizeof
 * (retail's 0x70); ship_display_worker_preset hands its second argument to ship_effect_slot_bind, which stores
 * it as the control's counter block and in the bound actor's +0x1E4 slot, both guest
 * addresses, so the model slot's guest address is passed as it is instead of the host
 * pointer HOST() made of it, which the s32 parameter cut to its low half.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Allocates the 0x10-byte work slot. The event kind comes from parameter word 14: a
 * value with a high byte names a leader task (field_record_spawned_object) whose event kind 0x20/0x1C
 * maps to 0x33/0x32; otherwise its low byte. Allocates and initialises the 0x144-byte
 * event (ship_object_copy_transform_state, ship_selector_resource_record_init), the 0xA80-byte transform, for flag 0x20 the
 * 0x11C-byte motion with per-kind spring constants, and for flag 0x10 the 0x70-byte
 * sound effect on the actor's +0x1E4 model (ship_gun_display_init, ship_display_worker_preset). Returns the
 * slot.
 */

ShipSelectorCreateWorkSlotSlot *ship_selector_create_work_slot(FieldActor *route)
{
    ShipSelectorCreateWorkSlotSlot *slot;
    s32 key;
    ShipSelectorCreateWorkSlotParams *params;
    s32 count;
    ShipSelectorCreateWorkSlotObject *object;
    ShipSelectorCreateWorkSlotMotion *motion;
    /* Matching-only storage: retail keeps a 0x270-byte Route-sized local whose
     * leader_1E8 slot holds the looked-up leader (stack +0x1F0; the same layout
     * sits at +0x2A4 in ship_selector_update).  Reaching it through a pointer keeps the
     * slot in memory as retail does; no other field is read or written. */
    FieldActor scratch;
    FieldActor *work;
    SkiesDisplayControl *effect;
    void *transform;
    s8 kind;
    f32 a;
    f32 b;
    f32 c;
    f32 d;

    work = &scratch;
    slot = arena_allocate_tracked(0x10);
    memset(slot, 0, 0x10);

    params = HOST(((ShipSelectorCreateWorkSlotSource *)HOST(route->input))->params_10);
    count = params->count_00;
    key = count > 14 ? params->values_04[14] : 0;
    if (key & 0xFF00) {
        work->leader_1E8 = GUEST(((ShipSelectorCreateWorkSlotLeader * (*)(u32))field_record_spawned_object)(count > 14 ? params->values_04[14] : 0));
        if (work->leader_1E8 == 0) {
            debug_print_compiled_out("Leader Ship Is Nothing %d", route->id_17A);
        }
        switch ((*(ShipSelectorCreateWorkSlotSpec **)HOST(((ShipSelectorCreateWorkSlotLeader *)HOST(work->leader_1E8))->route_24->spec_23C))->kind_04) {
        case 0x20:
            kind = 0x33;
            break;
        case 0x1C:
            kind = 0x32;
            break;
        }
    } else {
        kind = key & 0xFF;
    }

    object = arena_allocate_tracked(0x144);
    memset(object, 0, 0x144);
    object->value_00 = 1;
    object->kind_04 = kind;
    object->enabled_1A = 1;
    object->mode_20 = party_derived_stats.mode_2D4;
    slot->object_00 = object;
    object = slot->object_00;
    object->active_05 = 0;
    ship_object_copy_transform_state(route, object);
    ship_selector_resource_record_init(route, object);
    object->saved_28 = object->flags_24;

    transform = arena_allocate_tracked(0xA80);
    memset(transform, 0, 0xA80);
    slot->transform_04 = transform;

    if (slot->object_00->flags_24 & 0x20) {
        switch (kind) {
        case 0x1D:
        case 0x20:
        case 0x33:
            a = 25.0f;
            b = 2.0f;
            c = 0.96f;
            d = 50.0f;
            break;
        case 0x1A:
            a = 32.0f;
            b = 6.0f;
            c = 0.96f;
            d = 40.0f;
            break;
        default:
            a = 32.0f;
            b = 12.0f;
            c = 0.96f;
            d = 30.0f;
            break;
        }
        motion = arena_allocate_tracked(0x11C);
        memset(motion, 0, 0x11C);
        motion->value_00 = 0;
        motion->value_10 = a;
        motion->value_08 = b;
        motion->value_0C = c;
        motion->value_04 = d;
        slot->motion_08 = motion;
    } else {
        slot->motion_08 = 0;
    }

    if (slot->object_00->flags_24 & 0x10) {
        effect = arena_allocate_tracked(sizeof(SkiesDisplayControl));
        memset(effect, 0, sizeof(SkiesDisplayControl));
        ship_gun_display_init(effect);
        ship_display_worker_preset(effect, route->model_1E4, 0xB5A4, 0x2904);
        slot->effect_0C = effect;
    } else {
        slot->effect_0C = 0;
    }
    return slot;
}

/* --- 0x80126014: run the object's optional updates by its control flags --- */

/*
 * ship_selector_dispatch_updates: run the object's optional updates by its control flags.
 *
 * Game: refreshes the state through ship_record_update_from_input and calls the path of each set
 *   flag.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the object.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_selector_dispatch_updates(void *object,
                 ShipSelectorDispatchUpdatesState *state,
                 ShipSelectorDispatchUpdatesOutput *output) {
    ship_record_update_from_input(state);

    if (output->flags_24 & 1) {
        ship_selector_raise_hit_cues(state, output);
        ship_animation_transition_step(object, output);
    }

    if (output->flags_24 & 4) {
        if (state->active_14 != 0 && state->mode_10 == 2) {
            output->active_14 = 1;
            output->code_15 = 0;
        }
        ship_animation_transition_handoff(object, output);
    }

    if (output->flags_24 & 2) {
        if (state->enabled_20 != 0) {
            if (output->table_118[output->index_17] == -1) {
                output->code_13 = 0;
            } else {
                output->code_13 = output->index_17;
            }
            output->active_12 = 1;
        }
        ship_selector_step_motion_sequence(object, output);
    }
}

/* --- 0x80126118: step a selector object's motion sequence --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the object is an actor (a 0x270-byte payload), which keeps its retail layout: its
 * motion (+0xE8) and field record (+0x1C8) slots are guest addresses, and so is the
 * record's +0x1C chunk list (model_data.h), whose words (and route_chain_list_word's u32 result)
 * are copied into +0xE8 as they are; the decomp's `(u32)` and `(Animation *)` casts
 * between them would truncate on the host. The motion's frame count is read through
 * HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Starts the next motion of the event's sequence (blending through route_chain_list_word in mode
 * 7, else straight from the chunk list) once the current one is half done, and when
 * the motion is near its end notifies the event (ship_object_copy_transform_state) and returns it to its
 * base record's motion.
 */

void ship_selector_step_motion_sequence(ShipSelectorStepMotionSequenceObject *object, Output *output) {
    Config *config = &output->config_6C;
    s8 index;
    s8 entry;
    Container *container;
    ShipSelectorEventProbeAndToggleTable *table;
    u32 result;
    s32 ready;

    if (output->state_12 == 0) {
        return;
    }
    if (output->state_12 == 1) {
        output->state_12 = 2;
        ship_object_copy_transform_state(object, output);
        if (output->current_05 != config->sequence[output->index_13]) {
            output->changing_1A = 0;
            entry = config->sequence[output->index_13];
            if (entry == -1) {
                output->current_05 = config->sequence[0];
            } else {
                output->current_05 = entry;
            }
        } else {
            if (object->frame_18C < (f32)((s16)((Animation *)HOST(object->animation_E8))->count_04 >> 1)) {
                return;
            }
            output->changing_1A = 1;
            output->previous_06 = output->current_05;
            index = output->current_05;
            container = HOST(object->container_1C8);
            if (output->mode_07 != 0) {
                result = route_chain_list_word(object, index);
                object->field_198 = 0;
                object->previous_F0 = object->animation_E8;
                object->animation_E8 = result;
                object->field_19C = 0;
                object->previous_frame_1A0 = object->frame_18C;
                object->frame_18C = 0.0f;
                object->start_frame_1A4 = 0.0f;
            } else {
                object->frame_18C = 0.0f;
                table = HOST(container->table_1C);
                object->animation_E8 = (table->count_00 > index) ? table->entries_04[index] : 0;
            }
        }
    }
    if (object->animation_E8 == 0) {
        ready = 0;
    } else if (object->frame_18C > (f32)((Animation *)HOST(object->animation_E8))->count_04 - output->blend_scale_12C * object->speed_190 - output->margin_130) {
        ready = 1;
    } else {
        ready = 0;
    }
    if (ready == 1) {
        ship_object_copy_transform_state(object, output);
        output->state_12 = 0;
        output->changing_1A = 0;
        if (output->current_05 == output->previous_06) {
            output->previous_06 = -1;
        }
        output->current_05 = config->base_records[output->base_17 * 0xE];
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80126354: pose a selector object's two models --- */

/*
 * Departure from the decomp: the
 * actor (a 0x270-byte payload) keeps its retail layout, so its +0xE8 motion slot is a
 * 4-byte guest address (guest.h); the decomp tested eight bytes there, the slot and
 * the one after it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Builds both of the context's matrices (+0x40, then +0) from the actor's transform
 * and, when it has a motion, from its sampled pose (ship_actor_sample_animation_into), then hands them to
 * ship_owner_bind_matrices.
 */

void ship_selector_pose_models(void *object, void *context) {
    u8 first[0x270];
    u8 second[0x270];
    u8 *context_bytes = context;
    u8 *object_bytes = object;

    render_matrix_set_identity(context_bytes + 0x40);
    ship_context_apply_position_rotation(context_bytes + 0x40, object);
    if (*(GuestPtr *)(object_bytes + 0xE8) != 0) {
        ship_actor_sample_animation_into(object, first);
        ship_context_apply_position_rotation(context_bytes + 0x40, first);
    }

    render_matrix_set_identity(context_bytes);
    ship_context_apply_position_rotation(context_bytes, object);
    if (*(GuestPtr *)(object_bytes + 0xE8) != 0) {
        ship_actor_sample_animation_into(object, second);
        ship_context_apply_position_rotation(context_bytes, second);
    }

    ship_owner_bind_matrices(1, context, context_bytes + 0x40);
}

/* --- 0x80126408: build a matrix, apply a transform and copy it to an object --- */

/*
 * matrix_transform_copy_to_object: build a matrix, apply a transform and copy it to an object.
 *
 * Game: as titled.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the destination.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void matrix_transform_copy_to_object(void *transform, void *destination) {
    Matrix4x4 matrix;

    ((void (*)(Matrix4x4))render_matrix_set_identity)(matrix);
    ((void (*)(Matrix4x4, void *))ship_context_apply_position_rotation)(matrix, transform);
    ship_record_build_transform(destination, matrix);
}

/* --- 0x8012645C: selector object route callback --- */

/*
 * Departure from the decomp: the
 * argument is the actor (its 0x270-byte payload; ship_owner_update_frame calls the route owner's
 * callback with the primary ship_route_slot_task registered through ship_route_owner_register), which keeps
 * its retail layout. Its work slot at +0x23C holds a guest address (ship_route_slot_task stores
 * ship_selector_create_work_slot's slot with skies_guest_address). The decomp declares a pointer there,
 * which on a 64-bit host reads 8 bytes from +0x240. The work slot itself is the host
 * object ship_selector_create_work_slot builds, so its transform is the second host pointer.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes); Decision 0009 (actor layout).
 *
 * When the actor has a work slot, re-initialises the route sub-state at +0x80 of its
 * transform (ship_record_reset) and updates the slot's record (ship_selector_update_work_record).
 */

void ship_selector_route_callback(ShipSelectorRouteCallbackState *state) {
    if (state->inner_23C != 0) {
        ship_record_reset(((ShipSelectorRouteCallbackInner *)HOST(state->inner_23C))->field_04 + 0x80);
        ship_selector_update_work_record(state);
    }
}

/* --- 0x801264A4: forward to the path sampler --- */

/*
 * ship_path_sample_forward: forward to the path sampler.
 *
 * Game: calls ship_lane_table_sample(output, index, value), which writes three coordinates and three angles.
 * In: output, index, value.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_path_sample_forward(ShipLaneTableSampleOutput *out, int index, float value) {
    ship_lane_table_sample(out, index, value);
}

/* --- 0x801264C4: derive bank, yaw and pitch from path samples with springs --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

static inline s32 normalize_angle(s32 angle)
{
    angle &= 0xFFFF;
    if (angle >= 0x8000) {
        angle = -(0x10000 - angle);
    }
    return angle;
}

static inline void normalize_angle_in_place(s32 *angle)
{
    *angle &= 0xFFFF;
    if (*angle >= 0x8000) {
        *angle = -(0x10000 - *angle);
    }
}

static inline s32 update_spring(Spring *spring)
{
    f32 result;

    if (spring->enabled == 0) {
        result = spring->current;
    } else {
        s32 difference = (s32)(spring->target - spring->current);

        spring->velocity +=
            (f32)(0.005444444444444445 * angle_sine_16bit(difference));
        spring->velocity *= spring->damping;
        spring->current += (f32)(65536.0 *
            (spring->velocity /
             (3.14159265 * (2.0f * spring->scale))));
        result = spring->current;
    }

    return normalize_angle((s32)result);
}

static inline void spring_set(Spring *spring, f32 current, f32 target, f32 scale, f32 damping)
{
    spring->current = current;
    spring->velocity = 0.0f;
    spring->unused = 0.0f;
    spring->target = target;
    spring->scale = scale;
    spring->damping = damping;
    spring->enabled = 1;
}

/*
 * ship_selector_spring_bank_yaw_pitch: derive bank, yaw and pitch from path samples with springs.
 *
 * Game: samples the path ahead and eases the three angles toward it.
 * In: state, controller.
 * Out: none.
 * Side effects: writes the state.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_selector_spring_bank_yaw_pitch(State *state, Controller *controller)
{
    Vec3f difference;
    f32 length;
    f32 arc_angle;
    f32 blend;
    f32 center_value;
    f32 moving_value;
    f32 angle_delta;
    f32 scaled_angle;
    f32 response_scale;
    s32 angle;
    s32 target_angle;
    s32 center_angle;
    s32 moving_angle;
    s32 raw_center_angle;
    s32 raw_moving_angle;

    if (controller->initialized == 0) {
        controller->initialized = 1;
        ship_lane_sample_with_facing(state->transform_38, 1, 0.0f);

        memset(&controller->z_spring, 0, sizeof(controller->z_spring));
        spring_set(&controller->z_spring, state->angle_z, state->angle_z, controller->scale, controller->damping);
        memset(&controller->y_spring, 0, sizeof(controller->y_spring));
        spring_set(&controller->y_spring, state->angle_y, state->angle_y, controller->scale, controller->damping);
        memset(&controller->x_spring, 0, sizeof(controller->x_spring));
        spring_set(&controller->x_spring, state->angle_x, state->angle_x, controller->scale, controller->damping);
    }

    ship_lane_table_sample(&controller->center_sample, 1, 0.0f);
    ship_lane_table_sample(&controller->positive_sample, 1, 1.0f);
    ship_lane_table_sample(&controller->negative_sample, 1, -1.0f);
    ship_lane_table_sample(&controller->moving_sample, 1, controller->sample);
    ship_lane_table_sample(&controller->previous_sample, 1,
                 (f32)(controller->sample - 1.0));

    normalize_angle_in_place(&state->angle_x);
    normalize_angle_in_place(&state->angle_y);
    normalize_angle_in_place(&state->angle_z);

    difference.x = controller->center_sample.position.x -
                   controller->negative_sample.position.x;
    difference.y = controller->center_sample.position.y -
                   controller->negative_sample.position.y;
    difference.z = controller->center_sample.position.z -
                   controller->negative_sample.position.z;
    length = vector_length(&difference);

    normalize_angle_in_place(&state->angle_x);
    normalize_angle_in_place(&state->angle_y);
    normalize_angle_in_place(&state->angle_z);

    angle = normalize_angle(state->angle_y);
    normalize_angle_in_place(&controller->negative_sample.angle_y);
    angle = normalize_angle(angle - controller->negative_sample.angle_y);
    arc_angle =
        (f32)fn_802629B0(30.0f *
                         (length * angle_sine_16bit(angle * 30)),
                         5.0);
    scaled_angle = 10430.381f * arc_angle;
    response_scale = controller->response / 90.0f;
    target_angle = (s32)scaled_angle;
    controller->z_spring.target =
        response_scale * target_angle;

    state->angle_z -= update_spring(&controller->z_spring);

    controller->y_spring.target =
        (f32)normalize_angle(controller->moving_sample.angle_y);
    state->angle_y = update_spring(&controller->y_spring);

    raw_moving_angle = controller->moving_sample.angle_x;
    raw_center_angle = controller->center_sample.angle_x;
    moving_angle = raw_moving_angle & 0xFFFF;
    if (moving_angle >= 0x8000) {
        moving_angle = -(0x10000 - moving_angle);
    }
    center_angle = raw_center_angle & 0xFFFF;
    if (center_angle >= 0x8000) {
        center_angle = -(0x10000 - center_angle);
    }
    moving_value = (f32)moving_angle;
    center_value = (f32)center_angle;
    angle_delta = moving_value - center_value;
    blend = 0.5f;
    controller->x_spring.target =
        angle_delta * blend + (f32)center_angle;
    state->angle_x = update_spring(&controller->x_spring);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80126BF0: initialise a selector's resource record by type --- */

/*
 * ship_selector_resource_record_init: initialise a selector's resource record by type.
 *
 * Game: fills the record with 0xFF, calls the type's constructor and stores its flags and mode;
 *   types 0x18 and 0x1B get a scalar adjustment and unknown types fall back to 0.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_selector_resource_record_init(void *context, void *object)
{
    u8 *context_bytes = context;
    u8 *object_bytes = object;

    memset(object_bytes + 0x6C, 0xFF, 0xC8);

    switch ((signed char)object_bytes[4]) {
    case 0x18:
        object_bytes[0x18] = ship_selector_descriptor_init_type2(object_bytes + 0x6C);
        *(float *)(context_bytes + 0x190) *= 1.5f;
        *(int *)(object_bytes + 0x24) = 0x8000;
        break;
    case 0x19:
        ((u8 *)object)[0x18] = ship_selector_descriptor_init_mode4_a((u8 *)object + 0x6C);
        *(int *)((u8 *)object + 0x24) = 0x8000;
        break;
    case 0x23:
        ((u8 *)object)[0x18] = ship_selector_init_last((u8 *)object + 0x6C);
        *(int *)((u8 *)object + 0x24) = 0x6A;
        break;
    case 0x1A:
        ((u8 *)object)[0x18] = ship_selector_descriptor_init_mode3_b((u8 *)object + 0x6C);
        *(int *)((u8 *)object + 0x24) = 0x68;
        ((u8 *)object)[0x17] = 1;
        break;
    case 0x1B:
        ((u8 *)object)[0x18] = ship_selector_config_init_two_rows((u8 *)object + 0x6C);
        *(float *)((u8 *)context + 0x190) *= 1.5f;
        *(int *)((u8 *)object + 0x24) = 0x60;
        break;
    case 0x24:
        ((u8 *)object)[0x18] = ship_selector_config_init_five_rows((u8 *)object + 0x6C);
        *(int *)((u8 *)object + 0x24) = 0x6E2;
        break;
    case 0x25:
        ((u8 *)object)[0x18] = ship_selector_descriptor_init_mode4_b((u8 *)object + 0x6C);
        *(int *)((u8 *)object + 0x24) = 0x62;
        break;
    case 0x26:
        ((u8 *)object)[0x18] = ship_selector_init_first((u8 *)object + 0x6C);
        *(int *)((u8 *)object + 0x24) = 0x20;
        break;
    case 0x28:
    case 0x29:
        ((u8 *)object)[0x18] = ship_selector_descriptor_init_mode2_b((u8 *)object + 0x6C);
        *(int *)((u8 *)object + 0x24) = 0x62;
        break;
    case 0x1D:
        ((u8 *)object)[0x18] = ship_selector_descriptor_init_mode_b((u8 *)object + 0x6C);
        *(int *)((u8 *)object + 0x24) = 0x10062;
        break;
    case 0x1E:
    case 0x1F:
        ((u8 *)object)[0x18] = ship_selector_descriptor_init_type3((u8 *)object + 0x6C);
        *(int *)((u8 *)object + 0x24) = 0x62;
        break;
    case 0x20:
        ((u8 *)object)[0x18] = ship_selector_descriptor_init_type20_b((u8 *)object + 0x6C);
        *(int *)((u8 *)object + 0x24) = 0x1062;
        break;
    case 0x33:
        ((u8 *)object)[0x18] = ship_selector_descriptor_init_type20_a((u8 *)object + 0x6C);
        *(int *)((u8 *)object + 0x24) = 0x3060;
        break;
    case 0x1C:
        ((u8 *)object)[0x18] = ship_selector_descriptor_init_mode3_a((u8 *)object + 0x6C);
        *(int *)((u8 *)object + 0x24) = 0x14840;
        break;
    case 0x32:
        ((u8 *)object)[0x18] = ship_selector_descriptor_init_mode2_a((u8 *)object + 0x6C);
        *(int *)((u8 *)object + 0x24) = 0x2040;
        break;
    default:
        ((u8 *)object)[4] = 0;
        ((u8 *)object)[0x18] = ship_animation_config_init((u8 *)object + 0x6C);
        *(int *)((u8 *)object + 0x24) = 0x40;
        break;
    }
}

/* --- 0x80126E1C: set byte +7 of a route record --- */

/* Sets byte +0x07 of a route record (ship_selector_update_work_record passes 0). */
/*
 * ship_route_record_set_byte_07: set byte +7 of a route record.
 *
 * Game: as titled.
 * In: record, value.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_route_record_set_byte_07(unsigned char *record, int value_wide) { unsigned char value = (unsigned char)value_wide; /* skies: narrowed on entry, as on PowerPC */
    record[7] = value;
}

/* --- 0x80126E24: test two positions within 10 units, then sample --- */

/*
 * ship_positions_within_10_then_sample: test two positions within 10 units, then sample.
 *
 * Game: compares the three deltas against ±10 and, as the decompiled source, samples the path.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_positions_within_10_then_sample(void *unused, float first_angle, float second_angle) {
    ShipPositionsWithin10ThenSampleBasis first;
    ShipPositionsWithin10ThenSampleBasis second;

    ship_lane_table_sample(&first, 1, first_angle);
    ship_lane_table_sample(&second, 1, second_angle);

    {
        s32 *second_coords = second.field_0C;
        s32 *first_coords = first.field_0C;
        s16 i;

        for (i = 0; i < 3; i++) {
            s32 delta = *first_coords - *second_coords;

            if (((float)delta <= -10.0f) |
                ((float)delta >= 10.0f)) {
                return 1;
            }
            second_coords++;
            first_coords++;
        }
    }

    return 0;
}

/* --- 0x80126F0C: copy transform state from a source object --- */

/*
 * ship_object_copy_transform_state: copy transform state from a source object.
 *
 * Game: flag 0x400 suppresses the copy; otherwise copies the position and the fields the
 *   destination flags allow.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the destination.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_object_copy_transform_state(const ShipObjectCopyTransformStateState *source,
                 ShipObjectCopyTransformStateState *destination) {
    if (destination->flags_24 & 0x400) {
        return;
    }

    destination->x_38 = source->x_38;
    destination->y_3C = source->y_3C;
    destination->z_40 = source->z_40;

    if (!(destination->flags_24 & 0x80)) {
        destination->value_44 = source->value_44;
    }
    if (!(destination->flags_24 & 0x100)) {
        destination->value_48 = source->value_48;
    }
    if (destination->flags_24 & 0x200) {
        return;
    }
    destination->value_4C = source->value_4C;
}

/* --- 0x80126F70: step a menu's held-key repeat --- */

/*
 * ship_menu_cursor_hold_step: step a menu's held-key repeat.
 *
 * Game: compares the current key with the active row's selected key and the page's up and down
 *   keys.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: writes the menu.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_menu_cursor_hold_step(void *unused, ShipMenuCursorHoldStepState *state)
{
    s32 current;
    s8 *table;
    s32 up;
    s32 down;
    short selected;
    ShipMenuCursorHoldStepEntry *entry;
    s32 limit;
    current = state->current_05;
    table = state->table_6C;
    entry = (ShipMenuCursorHoldStepEntry *)(table + state->page_11 * 0x14 + 0x48);
    selected = table[state->row_17 * 0xE];
    up = entry->up_01;
    down = entry->down_02;
    limit = entry->limit_04;

    if (current == selected && (state->flags_0E & 1)) {
        return;
    }
    if (current == selected && (state->flags_0E & 4)) {
        state->count_0C--;
        if (state->count_0C > 0) {
            return;
        }
        state->count_0C = 0;
        state->flags_0E = 0;
        return;
    }
    if ((state->mode_10 & 0x7F) == 0) {
        return;
    }
    if (current == up) {
        if (state->count_0C >= (u8)limit) {
            return;
        }
        state->count_0C++;
        return;
    }
    if (current != down) {
        return;
    }
    if (state->count_0C <= 0) {
        return;
    }
    state->count_0C--;
}

/* --- 0x8012705C: blend an object's angles toward a sampled direction --- */

static inline void sample_angles(int *angles, float first_frame, float second_frame) {
    Basis first, second;
    SkiesDisplayVec delta;
    ((void * (*)(int))ship_crew_entry_find)((*(int *)&party_ship_id));
    ship_lane_table_sample(&first, 0, first_frame);
    ship_lane_table_sample(&second, 1, second_frame);
    delta.x = first.position.x - second.position.x;
    delta.y = first.position.y - second.position.y;
    delta.z = first.position.z - second.position.z;
    scene_light_direction_angles(&delta, angles);
}
/*
 * ship_selector_blend_angles_to_sample: blend an object's angles toward a sampled direction.
 *
 * Game: steers the three binary angles at object +0x44 in sequence.
 * In: object, state.
 * Out: none.
 * Side effects: writes the object.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_selector_blend_angles_to_sample(ShipSelectorBlendAnglesToSampleObject *object, ShipSelectorBlendAnglesToSampleState *state) {
    int angles[3];
    int delta[3];
    int current;
    u8 *records;
    int primary;
    int begin;
    s8 *phase;
    int end;
    int duration;
    s16 i;
    current = state->current;
    records = state->records;
    phase = (s8 *)records + 0x48 + state->phase * 20;
    primary = (s8)records[state->selection * 14];
    begin = phase[1];
    end = phase[2];
    duration = phase[4];
    if (current == primary && (state->flags & 1)) {
        sample_angles(angles, 0.0f, 0.0f);
        for (i=0;i<3;i++) {
            delta[i] = angles[i] - object->angles[i];
            if (delta[i] >= 0x8000) delta[i] -= 0x10000;
            if (delta[i] <= -0x8000) delta[i] += 0x10000;
            object->angles[i] += delta[i];
        }
    } else if (current == primary && (state->flags & 4)) {
        state->timer--;
        if (state->timer <= 0) { state->timer=0; state->flags=0; }
        sample_angles(angles, (float)state->timer, (float)state->timer);
        for (i=0;i<3;i++) {
            delta[i] = angles[i] - object->angles[i];
            if (delta[i] >= 0x8000) delta[i] -= 0x10000;
            if (delta[i] <= -0x8000) delta[i] += 0x10000;
            delta[i] /= (u8)duration;
            delta[i] *= state->timer;
            object->angles[i] += delta[i];
        }
    } else if (state->enabled & 0x7F) {
        if (current == begin) {
            s16 length;
            length = (u8)duration;
            if (state->timer < (u8)duration) state->timer++;
            sample_angles(angles, (float)(length - state->timer), (float)(length - state->timer));
            for (i=0;i<3;i++) {
                delta[i] = angles[i] - object->angles[i];
                if (delta[i] >= 0x8000) delta[i] -= 0x10000;
                if (delta[i] <= -0x8000) delta[i] += 0x10000;
                delta[i] /= length;
                delta[i] *= state->timer;
                object->angles[i] += delta[i];
            }
        } else if (current == end) {
            if (state->timer > 0) state->timer--;
            sample_angles(angles, 0.0f, 0.0f);
            for (i=0;i<3;i++) {
                delta[i] = angles[i] - object->angles[i];
                if (delta[i] >= 0x8000) delta[i] -= 0x10000;
                if (delta[i] <= -0x8000) delta[i] += 0x10000;
                object->angles[i] += delta[i];
            }
        }
    }
}

/* --- 0x801275E0: start a pending animation transition and hand over at its end --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/* Byte regions delimit known record-table offsets, not record counts. */
/* Runs an output record's animation transition: state 1 starts it (copy
   transform, pick the transition record), then once the frame reaches
   length - blend_scale * speed it copies again and selects the base record. */
/*
 * ship_animation_transition_handoff: start a pending animation transition and hand over at its end.
 *
 * Game: copies the permitted transform fields, selects the transition record and, near the
 *   animation's end, copies again and switches.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the object.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_animation_transition_handoff(ShipAnimationTransitionHandoffObject *object, ShipAnimationTransitionHandoffOutput *output) {
    ShipAnimationTransitionHandoffConfig *config = &output->config_6C;
    if (output->state_14 == 0)
        return;
    if (output->state_14 == 1) { /* start; falls through to the frame test */
        output->state_14 = 2;
        output->changing_1A = 1;
        ship_object_copy_transform_state(object, output);
        output->current_05 = config->transition_records[output->transition_15 * 0x14];
    }
    if (object->frame_18C < (f32)((Animation *)skies_host_address(object->animation_E8))->count_04 -
                                config->blend_scale_C0 * object->speed_190)
        return;
    ship_object_copy_transform_state(object, output);
    output->state_14 = 0;
    output->changing_1A = 0;
    /* A previous selection equal to the finished one is invalidated. */
    if (output->current_05 == output->previous_06)
        output->previous_06 = -1;
    output->current_05 = config->base_records[output->base_17 * 0xE];
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801276E8: step an animation transition with its timed sounds --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * ship_animation_transition_step: step an animation transition with its timed sounds.
 *
 * Game: two timers stop a pending sound and start the next, as the decompiled source.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the state; sound.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_animation_transition_step(ShipAnimationTransitionHandoffObject *object, ShipAnimationTransitionStepOutput *output) {
    s8 next;
    s8 target;
    Record *record;
    s16 delay;
    s32 value;
    s32 alternate;
    ShipAnimationTransitionStepConfig *config;
    s16 hold;

    config = &output->config_6C;
    record = &config->records[output->index_11];

    if (output->timer_1C != 0) {
        output->timer_1C--;
        if (output->timer_1C == 0 && output->sound_2C != 0) {
            ((void (*)(s32))script_request_queue)(output->sound_2C);
            output->sound_2C = 0;
        }
    }
    if (output->timer_1E != 0) {
        output->timer_1E--;
        if (output->timer_1E <= 0) {
            output->timer_1E = 0;
            output->sound_2C = record->sound_0C;
            script_request_queue_tag1(output->sound_2C);
        }
    }
    if ((output->state_10 & 0x7F) != 0) {
        value = record->value_04;
        alternate = record->alternate_05;
        next = record->next_01;
        target = record->target_02;
        delay = record->delay_06;
        hold = record->hold_08;
        if ((output->state_10 & 0x80) != 0) {
            output->state_10 &= 0x7F;
            output->changing_1A = 0;
            if (output->current_05 == output->previous_06) {
                output->previous_06 = -1;
            }
            ship_object_copy_transform_state(object, output);
            if ((output->state_10 & 0x7F) == 1) {
                output->field_0E = 0;
                output->field_0C = 0;
                output->current_05 = next;
                output->timer_1E = hold;
                output->timer_1C = delay;
            } else {
                output->field_0E = 2;
                output->field_0C = (u8)alternate;
                output->current_05 = target;
            }
        } else if (!(object->frame_18C < (f32)((Animation *)skies_host_address(object->animation_E8))->count_04 - config->blend_scale_C0 * object->speed_190)) {
            ship_object_copy_transform_state(object, output);
            output->state_10 = 0;
            output->field_08 = 0;
            output->changing_1A = 0;
            if (output->current_05 == target) {
                output->field_0C = (u8)value;
                output->field_0E = 4;
            } else {
                output->field_0E = 1;
            }
            output->current_05 = config->base_records[output->base_17 * 0xE];
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801278F0: raise a selector's hit cues from its ship-battle record --- */

/*
 * Departure from the decomp: the record (the 0xA00-byte block at +0x80 of the 0xA80-byte
 * transform ship_selector_create_work_slot allocates) is initialised by ship_record_init at retail layout, so
 * its aux block (+0x08) is a guest address. The decomp read it as an 8-byte pointer,
 * which moved the two hit counters from +0x3C/+0x3E to host +0x40/+0x42 (into aim
 * row 0) and the row-history flags from +0x2E4/+0x2F0 to +0x2E8/+0x2F4; they keep
 * their retail offsets here.
 * Port rule: preserve retail ABI and data assumptions; decision 0008; decision 0010 (battle records).
 *
 * For each of the newest frame's first two row flags (+0x2E4, +0x2F0) that is set,
 * counts it (+0x3C, +0x3E) and, unless ship_route_entry's +0x4C word is set, puts the
 * cue code (-127, -126) in the output and marks it active when the aux block's +0x24
 * word is set.
 */

void ship_selector_raise_hit_cues(ShipSelectorRaiseHitCuesState *state, ShipSelectorRaiseHitCuesOutput *output) {
    if (state->first_2E4 != 0) {
        state->count_3C++;
        if (ship_route_entry->mode_4C == 0) {
            s32 value = ((ShipSelectorRaiseHitCuesChild *)HOST(state->child_08))->field_24;

            output->code_10 = -127;
            output->value_11 = 0;
            if (value != 0) {
                output->active_16 = 1;
            }
        }
    }

    if (state->second_2F0 != 0) {
        state->count_3E++;
        if (ship_route_entry->mode_4C == 0) {
            s32 value = ((ShipSelectorRaiseHitCuesChild *)HOST(state->child_08))->field_24;

            output->code_10 = -126;
            output->value_11 = 0;
            if (value != 0) {
                output->active_16 = 1;
            }
        }
    }
}

/* --- 0x80127994: follower selector object task callback --- */

/*
 * Departure from the decomp: the task's actor (its 0x270-byte payload, task slot 0 at host +0x28 as task.h has
 * it) keeps its retail layout: its texture list (+0x100), field record (+0x1C8),
 * leader (+0x1E8, a task: its guest address), work (+0x23C) and anchor (+0x240, a copy
 * of the leader's +0x23C) slots are guest addresses, and so is the record's parameter
 * list (+0x10, model_data.h). The work slot, its event and transform keep the views
 * the decomp declares (host pointers); see the report on their layout.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0/0xFE loads the texture list and creates the script state. State 1 creates
 * the work slot (ship_selector_create_work_slot), gives the event a 0x40-byte buffer and its rank
 * (parameter word 13), finds the leader task (word 14) and anchors to the leader's
 * work slot, then falls into state 2, which when the script is idle follows the anchor
 * (ship_selector_draw_actor, ship_context_build_matrix), updates the event (ship_selector_update) and poses the transform
 * (matrix_transform_copy_to_object). State 0xFF frees the buffer and the work slot (ship_selector_resources_free), the
 * script state and the texture list, and releases the task.
 */

void ship_selector_follower_task(ShipSelectorFollowerTaskTask *task) {
    FieldActor *route = task->route_24;
    ShipSelectorFollowerTaskSlot *slot;
    ShipSelectorFollowerTaskObject *object;
    ShipSelectorCreateWorkSlotParams *params;
    SkiesTask *leader;
    void *buffer;
    u8 *anchor_transform;
    u8 *destination;
    ShipSelectorFollowerTaskObject *created;
    s32 rank;
    u32 key;

    switch (task->state_19) {
    case 0:
    case 0xFE:
        texture_cache_register_list(HOST(route->resource_100));
        actor_script_state_create(task);
        task->state_19 = 1;
        break;
    case 1:
        slot = ship_selector_create_work_slot(route);
        route->work = GUEST(slot);
        created = slot->object_00;
        buffer = arena_allocate_tracked(0x40);
        memset(buffer, 0, 0x40);
        created->buffer_13C = buffer;
        params = HOST(((ShipSelectorCreateWorkSlotSource *)HOST(route->input))->params_10);
        if (params->count_00 > 13) {
            rank = params->values_04[13];
        } else {
            rank = 0;
        }
        created->rank_134 = rank;
        params = HOST(((ShipSelectorCreateWorkSlotSource *)HOST(route->input))->params_10);
        if (params->count_00 > 14) {
            key = params->values_04[14];
        } else {
            key = 0;
        }
        leader = field_record_spawned_object(key);
        route->leader_1E8 = GUEST(leader);
        if (leader == 0) {
            debug_print_compiled_out("Leader Ship Is Nothing %d", route->id_17A);
        }
        route->anchor = ((struct FieldActor *)TASK_SLOT0((SkiesTask *)HOST(route->leader_1E8)))->work;
        task->state_19 = 2;
        /* fall through */
    case 2:
        if (script_actor_step(task->route_24) == 0) {
            slot = HOST(route->work);
            object = slot->object_00;
            destination = slot->transform_04 + 0x80;
            buffer = object->buffer_13C;
            anchor_transform = ((ShipSelectorFollowerTaskSlot *)HOST(route->anchor))->transform_04;
            ship_selector_draw_actor(route, slot);
            ship_context_build_matrix(anchor_transform + 0x40, route, 0, 0, buffer);
            ship_selector_update(route, slot);
            ((void (*)(FieldActor *, void *, u8))matrix_transform_copy_to_object)(route, destination, object->kind_04);
        }
        break;
    case 0xFF:
        slot = HOST(route->work);
        object = slot->object_00;
        if (object != 0 && object->buffer_13C != 0) {
            arena_free_list0_clone(object->buffer_13C);
            object->buffer_13C = 0;
        }
        ship_selector_resources_free(slot);
        route->work = 0;
        actor_script_state_free(task->route_24);
        if (route->resource_100 != 0) {
            texture_cache_release_list(HOST(route->resource_100), 0);
        }
        route_task_release(task);
        break;
    }
}

/* --- 0x80127B8C: route slot task's route callback --- */

/*
 * Departure from the decomp: the same copy as ship_route_callback and
 * ship_route_callback_copy_transform. The actor (the 0x270-byte payload) keeps its retail layout, so its
 * script state slot (+0x1D8) holds a guest address (guest.h), and the script state
 * keeps its retail layout too, so the actor at its +0x08 is one
 * (config/object_layouts.json, "script state"). The decomp read both as 8-byte
 * pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (actor layout).
 *
 * Copies the 0x24-byte transform at +0x38 from the script state's actor into this one.
 */

/*
 * ship_route_slot_route_callback: the route slot task's route callback.
 *
 * Game: keeps an actor of the route slot task (ship_route_slot_task) on its scripted route by
 *   copying the route actor's transform into it each time the route calls back. It runs
 *   in the cutscenes after the Temple of Pyrynn, as the scene moves to the ship battle
 *   with Recumen (where in the scene is inferred).
 * In: object, the task's actor; its script state (+0x1D8) holds the route actor at
 *   +0x08, both guest addresses.
 * Out: nothing.
 * Side effects: copies the 0x24-byte transform at +0x38 from the script state's actor.
 * Confirmed: Endymion's pad20 (2026-10-18) crashed here reading the state's +0x08 through
 *   the guest address at +0x1D8 taken as a host pointer (KERN_INVALID_ADDRESS at
 *   0x91cf70e8, from ship_route_slot_task); the development notes.
 */
void ship_route_slot_route_callback(void *object) {
    unsigned char *bytes = object;
    unsigned char *owner = HOST(*(GuestPtr *)(bytes + 0x1D8));
    unsigned char *source = HOST(*(GuestPtr *)(owner + 8));
    words_copy_block(bytes + 0x38, source + 0x38, 0x24);
}
