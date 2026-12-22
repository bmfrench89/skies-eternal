/*
 * script_animation: script commands that animate a target and move it while it animates..
 */

#include "guest.h"
#include "vec3f.h"
#include "field_actor.h"

typedef signed int s32;
typedef unsigned int u32;
typedef unsigned short u16;
typedef float f32;
typedef unsigned char u8;
typedef signed short s16;
typedef double f64;

typedef struct PoseLinkStartIntVec {
    s32 x;
    s32 y;
    s32 z;
} PoseLinkStartIntVec;

typedef struct PoseLinkStartChild {
    char pad_000[0x178];
    s32 state_178;
    u32 value_17C;
    s32 value_180;
    Vec3f float_vec_184;
    PoseLinkStartIntVec int_vec_190;
} PoseLinkStartChild;

typedef struct PoseLinkActiveChild {
    char pad_000[0x178];
    s32 state_178;
} PoseLinkActiveChild;

typedef struct PoseLinkActiveRoot {
    char pad_000[0x1D8];
    unsigned int child_1D8 /* guest address: PoseLinkActiveChild * */;
} PoseLinkActiveRoot;

typedef struct VectorZero3 {
    f32 x;
    f32 y;
    f32 z;
    f32 zero;
} VectorZero3;

typedef struct GroundSnapPointSurfaceIdResult {
    f32 x;
    f32 y;
    f32 z;
    f32 value_0C;
    f32 value_10;
    s16 status_14;
    s16 status_16;
    u8 pad_18[6];
    u16 selector_1E;
    u8 pad_20[2];
    u16 selector_22;
} GroundSnapPointSurfaceIdResult;

typedef struct ActorSwitchAnimationItem {
    u32 value_00;
    u32 count_04;
} ActorSwitchAnimationItem;

typedef struct ActorSwitchAnimationState {
    u8 pad_000[0xE8];
    GuestPtr current_E8;
    u8 pad_EC[4];
    GuestPtr previous_F0;
    u8 pad_F4[0x98];
    f32 phase_18C;
    f32 value_190;
    u8 pad_194[4];
    int mode_198;
    int flag_19C;
    f32 previous_phase_1A0;
    f32 offset_1A4;
    f32 ratio_1A8;
} ActorSwitchAnimationState;

typedef struct ActorRouteAnimationRateRoute {
    u32 pad_00;
    u32 value_04;
} ActorRouteAnimationRateRoute;

typedef struct ActorScriptResetFinishResource {
    u8 pad_00[0x24];
    void *callback_arg_24;
} ActorScriptResetFinishResource;

typedef struct ActorScriptResetFinishOuter {
    u8 pad_00[0x04];
    unsigned int resource_04 /* guest address: ActorScriptResetFinishResource * */;
    u8 pad_08[0x170];
    s32 state_178;
} ActorScriptResetFinishOuter;

typedef struct ActorScriptResetFinishInner {
    u8 pad_00[0xB4];
    f32 value_b4;
    f32 value_b8;
    f32 value_bc;
    unsigned int value_c0 /* guest address: void * */;
    unsigned int value_c4 /* guest address: void * */;
    unsigned int value_c8 /* guest address: void * */;
    u8 pad_cc[0xA0];
    u16 flag_16c;
    u8 pad_16e[0x6A];
    unsigned int outer_1d8 /* guest address: ActorScriptResetFinishOuter * */;
} ActorScriptResetFinishInner;

typedef struct ActorStartPathMoveEntry {
    Vec3f position_00;
    u8 pad_0C[0x0C];
    f32 duration_18;
    s32 selector_1C;
    s32 resource_20;
    f32 divisor_24;
    u8 pad_28[8];
} ActorStartPathMoveEntry;

typedef struct ActorStartPathMoveCandidate {
    u8 pad_00[0x20];
    ActorStartPathMoveEntry *entries_20;
} ActorStartPathMoveCandidate;

typedef struct ActorStartPathMoveContext {
    u8 pad_00[8];
    GuestPtr owner_08;
    u8 pad_0C[0x0E];
    s16 index_1A;
    u8 pad_1C[4];
    u32 target_20;
} ActorStartPathMoveContext;

typedef struct ActorStartPathMoveObject {
    u8 pad_00[0x1D8];
    GuestPtr context_1D8;
} ActorStartPathMoveObject;

typedef struct ActorStartPathMoveGlobal {
    u8 pad_00[4];
    s32 value_04;
    signed char value_08;
} ActorStartPathMoveGlobal;

typedef struct KeyedPathSampleEasedPair {
    Vec3f *first;
    Vec3f *second;
} KeyedPathSampleEasedPair;

typedef struct KeyedPathSampleEasedState {
    u32 count;
    u32 index;
    s32 *times;
    Vec3f **first;
    KeyedPathSampleEasedPair *second;
} KeyedPathSampleEasedState;

typedef struct ScriptPathSnapGroundRecord {
    f32 value_00;
    f32 value_04;
    f32 value_08;
    u8 pad_0C[0x1C];
    s32 selector_28;
    u8 pad_2C[4];
} ScriptPathSnapGroundRecord;

typedef struct ScriptPathSnapGroundResource {
    u8 pad_00[0x24];
    s16 field_24;
    s16 field_26;
    u16 field_28;
    u16 field_2A;
    s16 field_2C;
    s16 field_2E;
    u16 field_30;
} ScriptPathSnapGroundResource;

typedef struct ScriptPathSnapGroundState {
    u8 pad_00[0x38];
    f32 value_38;
    f32 value_3C;
    f32 value_40;
    u8 pad_44[0x174];
    GuestPtr resource_1B8;
} ScriptPathSnapGroundState;

typedef struct ScriptPathSnapGroundQuery {
    f32 value_00;
    f32 value_04;
    f32 value_08;
    f32 result_0C;
    s16 valid_10;
    u16 selector_12;
    u16 pool_selector_14;
    u16 resource_selector_16;
} ScriptPathSnapGroundQuery;

typedef struct SplinePathBuildRecord {
    f32 x;
    f32 y;
    f32 z;
    u32 pad_0C[3];
    f32 value_18;
    u32 pad_1C[5];
} SplinePathBuildRecord;

typedef struct SplinePathBuildState {
    u32 count;
    u32 pad_04;
    s32 *values;
    Vec3f **points;
    Vec3f **outputs;
} SplinePathBuildState;

typedef struct ScriptCmdSetModelPoseInner {
    u8 pad_00[0x38];
    float positionX;
    float positionY;
    float positionZ;
    int rotationX;
    int rotationY;
    int rotationZ;
    u8 pad_50[0xB4];
    float matrixPosition[3];
} ScriptCmdSetModelPoseInner;

typedef struct ScriptCmdSetModelPoseState {
    u8 pad_00[8];
    unsigned int inner /* guest address: ScriptCmdSetModelPoseInner * */;
} ScriptCmdSetModelPoseState;

typedef struct ScriptCmdSetModelPoseSelf {
    u8 pad_00[0x1D8];
    unsigned int state /* guest address: ScriptCmdSetModelPoseState * */;
} ScriptCmdSetModelPoseSelf;

typedef struct ScriptCmdSetModelPoseArg {
    u8 pad_00[0x1C];
    float positionX;
    float positionY;
    float positionZ;
    float rotationX;
    float rotationY;
    float rotationZ;
} ScriptCmdSetModelPoseArg;

typedef struct ScriptCmdMoveTimedPathSample {
    Vec3f position_00;
    Vec3f rotation_0C;
    f32 duration_18;
    u8 pad_1C[4];
    s32 mode_20;
    u8 pad_24[0xC];
} ScriptCmdMoveTimedPathSample;

typedef struct ScriptCmdMoveTimedPathTrack {
    u8 pad_00[0x1C];
    s32 sample_count_1C;
    ScriptCmdMoveTimedPathSample *samples_20;
    void *resource_24;
} ScriptCmdMoveTimedPathTrack;

typedef struct ScriptCmdMoveTimedPathOwner {
    u8 pad_000[0x38];
    Vec3f position_038;
    s32 rotation_044[3];
    u8 pad_050[0xB4];
    Vec3f prior_position_104;
    s32 prior_rotation_110[3];
    u8 pad_11C[0x4C];
    s16 state_168;
    u8 pad_16A[0x4E];
    GuestPtr height_context_1B8;
    u8 pad_1BC[0x50];
    s32 saved_rotation_20C[3];
    u8 pad_218[0x34];
    Vec3f saved_position_24C;
} ScriptCmdMoveTimedPathOwner;

typedef struct ScriptCmdMoveTimedPathChild {
    u8 pad_000[8];
    GuestPtr owner_008;
    u8 pad_00C[0x0E];
    s16 frame_01A;
    u16 sample_01C;
    u8 pad_01E[0x15A];
    s32 mode_178;
} ScriptCmdMoveTimedPathChild;

typedef struct ScriptCmdMoveTimedPathRoot {
    u8 pad_000[0x1D8];
    GuestPtr child_1D8;
} ScriptCmdMoveTimedPathRoot;

typedef struct ScriptCmdMoveTimedPathHeightQuery {
    Vec3f position;
    f32 height;
    s16 valid;
    u8 pad_12[6];
} ScriptCmdMoveTimedPathHeightQuery;

typedef struct ScriptCmdAnimateEasedOwner {
    u8 pad_000[0xE8];
    GuestPtr transition_current_E8;
    GuestPtr resource_current_EC;
    GuestPtr transition_previous_F0;
    GuestPtr resource_previous_F4;
    u8 pad_0F8[0x168 - 0xF8];
    s16 state_168;
    u8 pad_16A[6];
    u16 current_id_170;
    u16 previous_id_172;
    u8 pad_174[0x18C - 0x174];
    f32 value_18C;
    f32 value_190;
    u8 pad_194[4];
    u32 changed_198;
    u32 flag_19C;
    f32 value_1A0;
    f32 value_1A4;
    f32 value_1A8;
    u8 pad_1AC[0x258 - 0x1AC];
    f32 value_258;
} ScriptCmdAnimateEasedOwner;

typedef struct ScriptCmdAnimateEasedChild {
    u8 pad_00[8];
    GuestPtr owner_08;
    u8 pad_0C[0x84];
    GuestPtr route_90;
} ScriptCmdAnimateEasedChild;

typedef struct ScriptCmdAnimateEasedEvent {
    u8 pad_00[0x1C];
    u32 id_1C;
    u32 resource_20;
    f32 value_24;
    f32 duration_28;
    u32 flags_2C;
} ScriptCmdAnimateEasedEvent;

typedef struct ScriptCmdMoveKeyedPathSample {
    Vec3f position_00;
    Vec3f rotation_0C;
    f32 duration_18;
    u8 pad_1C[0x14];
} ScriptCmdMoveKeyedPathSample;

typedef struct ScriptCmdMoveKeyedPathTrack {
    u8 pad_00[0x1C];
    s32 sample_count_1C;
    ScriptCmdMoveKeyedPathSample *samples_20;
    void *resource_24;
} ScriptCmdMoveKeyedPathTrack;

typedef struct ScriptCmdAnimateResource {
    u32 unknown_00;
    u32 value_04;
} ScriptCmdAnimateResource;

typedef struct ScriptCmdAnimateState {
    u8 pad_000[0xE8];
    GuestPtr current_E8;
    GuestPtr current_EC;
    GuestPtr previous_F0;
    GuestPtr previous_F4;
    u8 pad_0F8[0x168 - 0x0F8];
    s16 state_168;
    u8 pad_16A[6];
    u16 index_170;
    u16 previous_index_172;
    u8 pad_174[0x18C - 0x174];
    f32 phase_18C;
    f32 speed_190;
    u8 pad_194[4];
    u32 changed_198;
    s32 active_19C;
    f32 previous_phase_1A0;
    u8 pad_1A4[4];
    f32 limit_1A8;
} ScriptCmdAnimateState;

typedef struct ScriptCmdAnimateContainer {
    u8 pad_00[8];
    GuestPtr state_08;
    u8 pad_0C[0x84];
    GuestPtr resource_90;
} ScriptCmdAnimateContainer;

typedef struct ScriptCmdAnimateRoot {
    u8 pad_000[0x1D8];
    GuestPtr container_1D8;
} ScriptCmdAnimateRoot;

typedef struct ScriptCmdAnimateEvent {
    u8 pad_00[0x1C];
    u32 index_1C;
    u32 resource_20;
    f32 duration_24;
    f32 value_28;
    u32 mode_2C;
} ScriptCmdAnimateEvent;

typedef struct ScriptCmdPoseLinkEndOwner {
    u8 pad_00[0xB4];
    f32 value_b4;
    f32 value_b8;
    f32 value_bc;
    u32 value_c0;
    u32 value_c4;
    u32 value_c8;
    u8 pad_cc[0xA0];
    u16 flag_16c;
} ScriptCmdPoseLinkEndOwner;

typedef struct ScriptCmdPoseLinkEndChild {
    u8 pad_00[8];
    GuestPtr owner_08;
    u8 pad_0c[0x16C];
    s32 state_178;
    u32 value_17c;
} ScriptCmdPoseLinkEndChild;

typedef struct ScriptCmdPoseLinkEndRoot {
    u8 pad_00[0x1D8];
    GuestPtr child_1d8;
} ScriptCmdPoseLinkEndRoot;

typedef struct ScriptCmdPoseLinkEndEvent {
    u8 pad_00[0x18];
    u16 value_18;
} ScriptCmdPoseLinkEndEvent;

typedef struct ScriptCmdPoseLinkStartOwner {
    u8 pad_00[0x16C];
    u16 flag_16C;
} ScriptCmdPoseLinkStartOwner;

typedef struct ScriptCmdPoseLinkStartChild {
    u8 pad_00[8];
    GuestPtr owner_08;
    u8 pad_0C[0x16C];
    s32 state_178;
    u32 value_17C;
    s32 value_180;
    f32 scalar_184;
    f32 scalar_188;
    f32 scalar_18C;
    int angle_190;
    int angle_194;
    int angle_198;
} ScriptCmdPoseLinkStartChild;

typedef struct ScriptCmdPoseLinkStartRoot {
    u8 pad_00[0x1D8];
    GuestPtr child_1D8;
} ScriptCmdPoseLinkStartRoot;

typedef struct ScriptCmdPoseLinkStartEvent {
    u8 pad_00[0x18];
    u16 id_18;
    u16 pad_1A;
    u32 value_1C;
    f32 scalar_20;
    f32 scalar_24;
    f32 scalar_28;
    f32 angle_2C;
    f32 angle_30;
    f32 angle_34;
} ScriptCmdPoseLinkStartEvent;

typedef struct Route {
    u32 unknown_00;
    u32 count_04;
} Route;

typedef struct Destination {
    Vec3f position_00;
    u8 pad_0C[0x0C];
    f32 field_18;
    s32 route_1C;
    s32 secondary_20;
    f32 duration_24;
    s32 collision_28;
    u32 gate_2C;
} Destination;

typedef struct Config {
    Vec3f position_00;
    u8 pad_0C[0x10];
    s32 route_1C;
    s32 secondary_20;
    f32 duration_24;
    s32 collision_28;
    u32 gate_2C;
    u8 pad_30[4];
    f32 height_34;
    u8 pad_38[0x10];
    f32 field_48;
    s32 next_route_4C;
    s32 next_secondary_50;
    f32 next_duration_54;
    u32 frame_count_58;
    u32 gate_5C;
    Vec3f destination_60;
    u8 pad_6C[0x10];
    s32 final_route_7C;
    s32 final_secondary_80;
    f32 final_duration_84;
    s32 destination_collision_88;
} Config;

typedef struct Owner {
    u8 pad_000[0x38];
    Vec3f position_038;
    s32 rotation_044[3];
    u8 pad_050[0x98];
    GuestPtr current_E8;
    GuestPtr current_EC;
    GuestPtr previous_F0;
    GuestPtr previous_F4;
    u8 pad_0F8[0x0C];
    Vec3f prior_position_104;
    s32 prior_rotation_110[3];
    u8 pad_11C[0x4C];
    s16 state_168;
    u8 pad_16A[6];
    u16 index_170;
    u8 pad_172[0x1A];
    f32 phase_18C;
    f32 speed_190;
    u8 pad_194[4];
    s32 changed_198;
    s32 active_19C;
    f32 previous_phase_1A0;
    u8 pad_1A4[0x14];
    GuestPtr height_context_1B8;
    GuestPtr field_1BC;
    u8 pad_1C0[0x8C];
    Vec3f saved_position_24C;
} Owner;

typedef struct Child {
    u8 pad_000[8];
    GuestPtr owner_008;
    u8 pad_00C[0x0E];
    s16 frame_01A;
    u16 sample_01C;
    u8 pad_01E[0x15A];
    s32 mode_178;
    u8 pad_17C[0x14];
    u32 fallback_190;
} Child;

typedef struct Event {
    u8 pad_00[0x20];
    f32 elapsed_20;
    f32 duration_24;
    f32 step_28;
    f32 vertical_step_2C;
    f32 height_delta_30;
    Destination *destination_34;
    Config *config_38;
} Event;

typedef struct ScriptCmdMovePathAnimatingSample {
    Vec3f position_00;
    Vec3f rotation_0C;
    f32 mode_18;
    u32 selector_1C;
    u32 resource_20;
    f32 divisor_24;
    u32 event_28;
    u32 hold_2C;
} ScriptCmdMovePathAnimatingSample;

typedef struct ScriptCmdMovePathAnimatingPath {
    u8 pad_00[0xC];
    Vec3f **points_0C;
} ScriptCmdMovePathAnimatingPath;

typedef struct ScriptCmdMovePathAnimatingTrack {
    u8 pad_00[0x1C];
    s32 sample_count_1C;
    ScriptCmdMovePathAnimatingSample *samples_20;
    ScriptCmdMovePathAnimatingPath *path_24;
} ScriptCmdMovePathAnimatingTrack;

typedef struct ScriptCmdMovePathAnimatingAnimation {
    u8 pad_00[4];
    u32 frame_count_04;
} ScriptCmdMovePathAnimatingAnimation;

typedef struct ScriptCmdMovePathAnimatingOwner {
    u8 pad_000[0x38];
    Vec3f position_038;
    s32 rotation_044[3];
    u8 pad_050[0x98];
    GuestPtr animation_0E8;
    GuestPtr resource_0EC;
    GuestPtr previous_animation_0F0;
    GuestPtr previous_resource_0F4;
    u8 pad_0F8[0xC];
    Vec3f prior_position_104;
    s32 prior_rotation_110[3];
    u8 pad_11C[0x4C];
    s16 state_168;
    u8 pad_16A[0x22];
    f32 frame_18C;
    f32 speed_190;
    u8 pad_194[4];
    u32 changed_198;
    u32 stopped_19C;
    f32 previous_frame_1A0;
    u8 pad_1A4[0x14];
    GuestPtr height_context_1B8;
    GuestPtr effect_1BC;
    u8 pad_1C0[0x8C];
    Vec3f saved_position_24C;
} ScriptCmdMovePathAnimatingOwner;

typedef struct ScriptCmdMovePathAnimatingChild {
    u8 pad_000[8];
    GuestPtr owner_008;
    u8 pad_00C[0x0E];
    s16 frame_01A;
    u16 sample_01C;
    u8 pad_01E[0x72];
    GuestPtr loop_090;
    u8 pad_094[0xE4];
    s32 mode_178;
} ScriptCmdMovePathAnimatingChild;

typedef struct ScriptCmdMoveCurveAnimatingRoute {
    u32 pad_00;
    u32 count_04;
} ScriptCmdMoveCurveAnimatingRoute;

typedef struct ScriptCmdMoveCurveAnimatingEntry {
    Vec3f position_00;
    u8 pad_0C[0x0C];
    f32 duration_18;
    u32 selector_1C;
    u32 resource_20;
    f32 divisor_24;
    u32 collision_28;
    u32 gate_2C;
} ScriptCmdMoveCurveAnimatingEntry;

typedef struct ScriptCmdMoveCurveAnimatingCurve {
    u8 pad_00C[0x0C];
    Vec3f **positions_0C;
} ScriptCmdMoveCurveAnimatingCurve;

typedef struct ScriptCmdMoveCurveAnimatingCandidate {
    u8 pad_00[0x1C];
    s32 count_1C;
    ScriptCmdMoveCurveAnimatingEntry *entries_20;
    ScriptCmdMoveCurveAnimatingCurve *curve_24;
} ScriptCmdMoveCurveAnimatingCandidate;

typedef struct ScriptCmdMoveCurveAnimatingGroundQuery {
    Vec3f position_00;
    f32 value_0C;
    s16 valid_10;
    u8 pad_12[6];
} ScriptCmdMoveCurveAnimatingGroundQuery;

typedef struct ScriptCmdMoveCurveAnimatingState {
    u8 pad_000[0x38];
    Vec3f position_038;
    s32 rotation_044[3];
    u8 pad_050[0x98];
    GuestPtr route_0E8;
    GuestPtr resource_0EC;
    GuestPtr previous_0F0;
    GuestPtr previous_resource_0F4;
    u8 pad_0F8[0x0C];
    Vec3f target_104;
    s32 output_rotation_110[3];
    u8 pad_11C[0x4C];
    s16 mode_168;
    u8 pad_16A[0x22];
    f32 route_position_18C;
    f32 route_step_190;
    u8 pad_194[4];
    u32 changed_198;
    u32 reset_19C;
    f32 previous_position_1A0;
    f32 value_1A4;
    f32 value_1A8;
    u8 pad_1AC[0x0C];
    GuestPtr collision_1B8;
    GuestPtr child_1BC;
    u8 pad_1C0[0x8C];
    Vec3f saved_24C;
} ScriptCmdMoveCurveAnimatingState;

typedef struct ScriptCmdMoveCurveAnimatingOwner {
    u8 pad_000[8];
    GuestPtr state_008;
    u8 pad_00C[0x0E];
    s16 time_01A;
    u16 entry_01C;
    u8 pad_01E[0x72];
    GuestPtr fallback_090;
    u8 pad_094[0xE4];
    s32 state_178;
} ScriptCmdMoveCurveAnimatingOwner;

typedef struct ScriptCmdMoveCurveAnimatingSelf {
    u8 pad_000[0x1D8];
    GuestPtr owner_1D8;
} ScriptCmdMoveCurveAnimatingSelf;

typedef struct ScriptCmdMoveTowardAnimatingState {
    u8 pad_000[0x38];
    Vec3f position_038;
    u32 value_044;
    u32 value_048;
    u32 value_04C;
    u8 pad_050[0x98];
    GuestPtr current_E8;
    GuestPtr resource_EC;
    GuestPtr previous_F0;
    GuestPtr previous_resource_F4;
    u8 pad_0F8[0x0C];
    Vec3f output_104;
    u32 output_110[3];
    u8 pad_11C[0x4C];
    s16 phase_168;
    u8 pad_16A[0x22];
    f32 value_18C;
    f32 value_190;
    u8 pad_194[4];
    u32 changed_198;
    u32 flag_19C;
    f32 value_1A0;
    u8 pad_1A4[0x68];
    u32 saved_20C;
    u32 saved_210;
    u32 saved_214;
} ScriptCmdMoveTowardAnimatingState;

typedef struct ScriptCmdMoveTowardAnimatingContext {
    u8 pad_000[8];
    GuestPtr state_008;
    u8 pad_00C[0x14];
    f32 value_020;
    u8 pad_024[0x154];
    s32 status_178;
} ScriptCmdMoveTowardAnimatingContext;

typedef struct ScriptCmdMoveTowardAnimatingObject {
    u8 pad_000[0x1D8];
    GuestPtr context_1D8;
} ScriptCmdMoveTowardAnimatingObject;

typedef struct ScriptCmdMoveTowardAnimatingEvent {
    u8 pad_000[0x1C];
    Vec3f position_01C;
    s32 mode_028;
    u32 selector_02C;
    s32 resource_030;
    f32 divisor_034;
} ScriptCmdMoveTowardAnimatingEvent;

typedef struct State {
    u8 pad_000[0x38];
    Vec3f position_38;
    PoseLinkStartIntVec rotation_44;
    u8 pad_050[0x98];
    GuestPtr animation_E8;
    GuestPtr current_EC;
    GuestPtr saved_F0;
    GuestPtr saved_F4;
    u8 pad_0F8[0x0C];
    Vec3f target_104;
    PoseLinkStartIntVec output_110;
    u8 pad_11C[0x4C];
    s16 mode_168;
    u8 pad_16A[0x22];
    f32 frame_18C;
    f32 duration_190;
    u8 pad_194[4];
    u32 changed_198;
    u32 active_19C;
    f32 saved_frame_1A0;
    u8 pad_1A4[0x68];
    PoseLinkStartIntVec saved_output_20C;
} State;

typedef struct ScriptCmdTurnAnimatingOwner {
    u8 pad_00[8];
    GuestPtr state_08;
    u8 pad_0C[0x14];
    f32 value_20;
    u8 pad_24[0x154];
    u32 status_178;
} ScriptCmdTurnAnimatingOwner;

typedef struct ScriptCmdTurnAnimatingEvent {
    u8 pad_00[0x1C];
    Vec3f rotation_1C;
    u32 value_28;
    u32 route_2C;
    s32 resource_30;
    f32 speed_34;
} ScriptCmdTurnAnimatingEvent;

typedef struct ScriptCmdAnimateVolumesTarget {
    unsigned char pad_00[0x18];
    GuestPtr position_18;
    unsigned char pad_1C[4];
    GuestPtr rotation_20;
} ScriptCmdAnimateVolumesTarget;

typedef struct ScriptCmdAnimateVolumesOwner {
    unsigned char pad_00[0x38];
    Vec3f position_38;
    PoseLinkStartIntVec rotation_44;
    Vec3f scale_50;
    unsigned char pad_5C[0x8C];
    GuestPtr resource_e8;
    GuestPtr value_ec;
    GuestPtr value_f0;
    GuestPtr value_f4;
    unsigned char pad_f8[0x70];
    s16 state_168;
    s16 pad_16a;
    u16 value_16c;
    u16 value_16e;
    u16 value_170;
    u16 pad_172;
    unsigned char pad_174[0x18];
    f32 value_18c;
    f32 value_190;
    u32 value_194;
    u32 value_198;
    u32 value_19c;
    f32 value_1a0;
    unsigned char pad_1A4[0x18];
    GuestPtr target_1bc;
    unsigned char pad_1C0[0x4C];
    PoseLinkStartIntVec rotation_20c;
    unsigned char pad_218[0x34];
    Vec3f position_24c;
} ScriptCmdAnimateVolumesOwner;

typedef struct ScriptCmdAnimateVolumesChild {
    unsigned char pad_00[8];
    GuestPtr owner_08;
} ScriptCmdAnimateVolumesChild;

typedef struct ScriptCmdAnimateVolumesEvent {
    unsigned char pad_00[0x1C];
    u32 value_1C;
    u32 value_20;
    f32 value_24;
} ScriptCmdAnimateVolumesEvent;

typedef struct ScriptCmdAnimateToEndOwner {
    unsigned char pad_00[0xE8];
    GuestPtr resource_e8;
    GuestPtr value_ec;
    GuestPtr value_f0;
    GuestPtr value_f4;
    unsigned char pad_f8[0x70];
    s16 state_168;
    s16 pad_16a;
    u16 value_16c;
    u16 value_16e;
    u16 value_170;
    u16 pad_172;
    unsigned char pad_174[0x18];
    f32 value_18c;
    f32 value_190;
    u32 value_194;
    u32 value_198;
    u32 value_19c;
    f32 value_1a0;
} ScriptCmdAnimateToEndOwner;

typedef struct ScriptCmdSwitchAnimationState {
    u8 pad_000[0xE8];
    GuestPtr current_E8;
    GuestPtr current_EC;
    GuestPtr previous_F0;
    GuestPtr previous_F4;
    u8 pad_0F8[0x172 - 0xF8];
    u16 field_172;
    u8 pad_174[0x18C - 0x174];
    f32 field_18C;
    f32 field_190;
    u8 pad_194[4];
    u32 changed_198;
    u32 flag_19C;
    f32 field_1A0;
    f32 field_1A4;
    f32 field_1A8;
} ScriptCmdSwitchAnimationState;

typedef struct ScriptCmdSwitchAnimationContainer {
    u8 pad_00[8];
    GuestPtr state_08;
    u8 pad_0C[0x90 - 0x0C];
    GuestPtr field_90;
} ScriptCmdSwitchAnimationContainer;

typedef struct ScriptCmdSwitchAnimationDescriptor {
    u8 pad_00[0x1C];
    u32 field_1C;
    s32 field_20;
    f32 field_24;
} ScriptCmdSwitchAnimationDescriptor;

typedef struct ActorPathFollowStepEntry {
    Vec3f position;
    u8 pad_0C[0x0C];
    f32 duration_18;
    u8 pad_1C[0x0C];
    u32 resource_28;
    u8 pad_2C[4];
} ActorPathFollowStepEntry;

typedef struct ActorPathFollowStepCandidate {
    u8 pad_00[0x1C];
    s32 index_1C;
    ActorPathFollowStepEntry *entries_20;
} ActorPathFollowStepCandidate;

typedef struct ActorPathFollowStepState {
    u8 pad_00[0x38];
    Vec3f position_38;
    u32 value_44;
    u32 value_48;
    u32 value_4C;
    u8 pad_50[0xB4];
    Vec3f target_104;
    u32 output_110;
    u32 output_114;
    u32 output_118;
    u8 pad_11C[0x4C];
    s16 mode_168;
    u8 pad_16A[0x26];
    f32 value_190;
    u8 pad_194[0xB8];
    Vec3f saved_24C;
} ActorPathFollowStepState;

typedef struct ActorPathFollowStepOwner {
    u8 pad_00[8];
    unsigned int state_08 /* guest address: ActorPathFollowStepState * */;
    u8 pad_0C[0x0E];
    s16 index_1A;
    u8 pad_1C[0x74];
    unsigned int field_90 /* guest address: void * */;
    u8 pad_94[0xE4];
    u32 state_178;
    u8 pad_17C[0x5C];
} ActorPathFollowStepOwner;

typedef struct ActorPathFollowStepSelf {
    u8 pad_00[0x1D8];
    unsigned int owner_1D8 /* guest address: ActorPathFollowStepOwner * */;
} ActorPathFollowStepSelf;

typedef struct ScriptCmdMoveKeyedTrackSample {
    Vec3f position_00;
    u8 pad_0C[0x10];
    u32 route_1C;
    s32 resource_20;
    f32 speed_24;
    u32 terrain_28;
    u32 flags_2C;
} ScriptCmdMoveKeyedTrackSample;

typedef struct ScriptCmdMoveKeyedTrackTrack {
    u8 pad_00[0x14];
    s32 mode_14;
    u8 pad_18[4];
    s32 sample_count_1C;
    ScriptCmdMoveKeyedTrackSample *samples_20;
    void *resource_24;
} ScriptCmdMoveKeyedTrackTrack;

typedef struct ScriptCmdMoveKeyedTrackAnimation {
    u32 pad_00;
    u32 frame_count_04;
} ScriptCmdMoveKeyedTrackAnimation;

typedef struct ScriptCmdMoveKeyedTrackOwner {
    u8 pad_000[0x38];
    Vec3f position_038;
    PoseLinkStartIntVec rotation_044;
    u8 pad_050[0x98];
    GuestPtr animation_E8;
    GuestPtr resource_EC;
    GuestPtr saved_animation_F0;
    GuestPtr saved_resource_F4;
    u8 pad_0F8[0x0C];
    Vec3f prior_position_104;
    PoseLinkStartIntVec prior_rotation_110;
    u8 pad_11C[0x4C];
    s16 state_168;
    u8 pad_16A[0x22];
    f32 animation_frame_18C;
    f32 animation_step_190;
    u8 pad_194[4];
    u32 animation_changed_198;
    u32 animation_active_19C;
    f32 saved_animation_frame_1A0;
    u8 pad_1A4[0x14];
    GuestPtr height_context_1B8;
    GuestPtr owned_context_1BC;
    u8 pad_1C0[0x8C];
    Vec3f saved_position_24C;
} ScriptCmdMoveKeyedTrackOwner;

typedef struct ScriptCmdMoveKeyedTrackChild {
    u8 pad_000[8];
    GuestPtr owner_008;
    u8 pad_00C[0x0E];
    s16 frame_01A;
    u16 sample_01C;
    u8 pad_01E[0x72];
    GuestPtr fallback_animation_090;
    u8 pad_094[0xE4];
    s32 mode_178;
} ScriptCmdMoveKeyedTrackChild;

typedef struct SplinePathFreeObject {
    u32 count;
    u32 field_04;
    void *field_08;
    void **field_0C;
    void **field_10;
} SplinePathFreeObject;

_Static_assert(__builtin_offsetof(ActorSwitchAnimationState, current_E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ActorSwitchAnimationState, previous_F0) == 0x0F0, "actor previous animation slot is retail +0xF0");
_Static_assert(__builtin_offsetof(ActorSwitchAnimationState, ratio_1A8) == 0x1A8, "actor +0x1A8 keeps its retail offset");
_Static_assert(sizeof(ActorSwitchAnimationState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ActorStartPathMoveContext, owner_08) == 0x08, "script state target is retail +0x08");
_Static_assert(__builtin_offsetof(ActorStartPathMoveContext, index_1A) == 0x1A, "script state +0x1A keeps its retail offset");
_Static_assert(__builtin_offsetof(ActorStartPathMoveContext, target_20) == 0x20, "script state +0x20 keeps its retail offset");
_Static_assert(sizeof(ActorStartPathMoveContext) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(ActorStartPathMoveObject, context_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(ScriptPathSnapGroundState, value_38) == 0x38, "actor position is retail +0x38");
_Static_assert(__builtin_offsetof(ScriptPathSnapGroundState, resource_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(sizeof(ScriptPathSnapGroundState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(ScriptPathSnapGroundQuery) == 0x18, "ground query results are 0x18 bytes (ground_floor_in_pool)");
_Static_assert(__builtin_offsetof(ScriptCmdMoveTimedPathOwner, state_168) == 0x168, "actor +0x168 keeps its retail offset");
_Static_assert(__builtin_offsetof(ScriptCmdMoveTimedPathOwner, height_context_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(ScriptCmdMoveTimedPathOwner, saved_rotation_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(ScriptCmdMoveTimedPathOwner, saved_position_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(sizeof(ScriptCmdMoveTimedPathOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdMoveTimedPathChild, owner_008) == 0x08, "script state target is retail +0x08");
_Static_assert(__builtin_offsetof(ScriptCmdMoveTimedPathChild, mode_178) == 0x178, "script state +0x178 keeps its retail offset");
_Static_assert(sizeof(ScriptCmdMoveTimedPathChild) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdMoveTimedPathRoot, child_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateEasedOwner, transition_current_E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateEasedOwner, resource_previous_F4) == 0x0F4, "actor previous resource slot is retail +0xF4");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateEasedOwner, state_168) == 0x168, "actor +0x168 keeps its retail offset");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateEasedOwner, value_258) == 0x258, "actor +0x258 keeps its retail offset");
_Static_assert(sizeof(ScriptCmdAnimateEasedOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateEasedChild, owner_08) == 0x08, "script state target is retail +0x08");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateEasedChild, route_90) == 0x90, "script state +0x90 keeps its retail offset");
_Static_assert(sizeof(ScriptCmdAnimateEasedChild) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateState, current_E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateState, previous_F4) == 0x0F4, "actor previous resource slot is retail +0xF4");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateState, state_168) == 0x168, "actor +0x168 keeps its retail offset");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateState, limit_1A8) == 0x1A8, "actor +0x1A8 keeps its retail offset");
_Static_assert(sizeof(ScriptCmdAnimateState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateContainer, state_08) == 0x08, "script state target is retail +0x08");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateContainer, resource_90) == 0x90, "script state +0x90 keeps its retail offset");
_Static_assert(sizeof(ScriptCmdAnimateContainer) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateRoot, container_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(ScriptCmdPoseLinkEndOwner, value_c0) == 0x0C0, "actor +0xC0 keeps its retail offset");
_Static_assert(__builtin_offsetof(ScriptCmdPoseLinkEndOwner, flag_16c) == 0x16C, "actor +0x16C keeps its retail offset");
_Static_assert(sizeof(ScriptCmdPoseLinkEndOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdPoseLinkEndChild, owner_08) == 0x08, "script state target is retail +0x08");
_Static_assert(__builtin_offsetof(ScriptCmdPoseLinkEndChild, value_17c) == 0x17C, "script state +0x17C keeps its retail offset");
_Static_assert(sizeof(ScriptCmdPoseLinkEndChild) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdPoseLinkEndRoot, child_1d8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(sizeof(ScriptCmdPoseLinkStartOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdPoseLinkStartChild, owner_08) == 0x08, "script state target is retail +0x08");
_Static_assert(__builtin_offsetof(ScriptCmdPoseLinkStartChild, angle_198) == 0x198, "script state +0x198 keeps its retail offset");
_Static_assert(sizeof(ScriptCmdPoseLinkStartChild) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdPoseLinkStartRoot, child_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(sizeof(Destination) == 0x30, "curve entries are 0x30 bytes");
_Static_assert(__builtin_offsetof(Config, height_34) == 0x34, "the jump's height is retail +0x34");
_Static_assert(__builtin_offsetof(Config, destination_60) == 0x60, "the jump's destination is retail +0x60");
_Static_assert(__builtin_offsetof(Config, destination_collision_88) == 0x88, "the jump's last word is retail +0x88");
_Static_assert(__builtin_offsetof(Owner, current_E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(Owner, previous_F4) == 0x0F4, "actor previous resource slot is retail +0xF4");
_Static_assert(__builtin_offsetof(Owner, state_168) == 0x168, "actor +0x168 keeps its retail offset");
_Static_assert(__builtin_offsetof(Owner, height_context_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(Owner, field_1BC) == 0x1BC, "actor volume list slot is retail +0x1BC");
_Static_assert(__builtin_offsetof(Owner, saved_position_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(sizeof(Owner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Child, owner_008) == 0x08, "script state target is retail +0x08");
_Static_assert(__builtin_offsetof(Child, fallback_190) == 0x190, "script state +0x190 keeps its retail offset");
_Static_assert(sizeof(Child) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdMovePathAnimatingOwner, animation_0E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ScriptCmdMovePathAnimatingOwner, previous_resource_0F4) == 0x0F4, "actor previous resource slot is retail +0xF4");
_Static_assert(__builtin_offsetof(ScriptCmdMovePathAnimatingOwner, state_168) == 0x168, "actor +0x168 keeps its retail offset");
_Static_assert(__builtin_offsetof(ScriptCmdMovePathAnimatingOwner, height_context_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(ScriptCmdMovePathAnimatingOwner, effect_1BC) == 0x1BC, "actor volume list slot is retail +0x1BC");
_Static_assert(__builtin_offsetof(ScriptCmdMovePathAnimatingOwner, saved_position_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(sizeof(ScriptCmdMovePathAnimatingOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdMovePathAnimatingChild, owner_008) == 0x08, "script state target is retail +0x08");
_Static_assert(__builtin_offsetof(ScriptCmdMovePathAnimatingChild, loop_090) == 0x90, "script state +0x90 keeps its retail offset");
_Static_assert(__builtin_offsetof(ScriptCmdMovePathAnimatingChild, mode_178) == 0x178, "script state +0x178 keeps its retail offset");
_Static_assert(sizeof(ScriptCmdMovePathAnimatingChild) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(sizeof(ScriptCmdMoveCurveAnimatingEntry) == 0x30, "curve entries are 0x30 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdMoveCurveAnimatingState, route_0E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ScriptCmdMoveCurveAnimatingState, previous_resource_0F4) == 0x0F4, "actor previous resource slot is retail +0xF4");
_Static_assert(__builtin_offsetof(ScriptCmdMoveCurveAnimatingState, mode_168) == 0x168, "actor +0x168 keeps its retail offset");
_Static_assert(__builtin_offsetof(ScriptCmdMoveCurveAnimatingState, collision_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(ScriptCmdMoveCurveAnimatingState, child_1BC) == 0x1BC, "actor volume list slot is retail +0x1BC");
_Static_assert(__builtin_offsetof(ScriptCmdMoveCurveAnimatingState, saved_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(sizeof(ScriptCmdMoveCurveAnimatingState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdMoveCurveAnimatingOwner, state_008) == 0x08, "script state target is retail +0x08");
_Static_assert(__builtin_offsetof(ScriptCmdMoveCurveAnimatingOwner, fallback_090) == 0x90, "script state +0x90 keeps its retail offset");
_Static_assert(__builtin_offsetof(ScriptCmdMoveCurveAnimatingOwner, state_178) == 0x178, "script state +0x178 keeps its retail offset");
_Static_assert(sizeof(ScriptCmdMoveCurveAnimatingOwner) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdMoveCurveAnimatingSelf, owner_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(ScriptCmdMoveTowardAnimatingState, current_E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ScriptCmdMoveTowardAnimatingState, previous_resource_F4) == 0x0F4, "actor previous resource slot is retail +0xF4");
_Static_assert(__builtin_offsetof(ScriptCmdMoveTowardAnimatingState, output_104) == 0x104, "actor +0x104 keeps its retail offset");
_Static_assert(__builtin_offsetof(ScriptCmdMoveTowardAnimatingState, saved_214) == 0x214, "actor +0x214 keeps its retail offset");
_Static_assert(sizeof(ScriptCmdMoveTowardAnimatingState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdMoveTowardAnimatingContext, state_008) == 0x08, "script state target is retail +0x08");
_Static_assert(__builtin_offsetof(ScriptCmdMoveTowardAnimatingContext, status_178) == 0x178, "script state +0x178 keeps its retail offset");
_Static_assert(sizeof(ScriptCmdMoveTowardAnimatingContext) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdMoveTowardAnimatingObject, context_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(State, animation_E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(State, saved_F4) == 0x0F4, "actor previous resource slot is retail +0xF4");
_Static_assert(__builtin_offsetof(State, target_104) == 0x104, "actor +0x104 keeps its retail offset");
_Static_assert(__builtin_offsetof(State, saved_output_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(sizeof(State) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdTurnAnimatingOwner, state_08) == 0x08, "script state target is retail +0x08");
_Static_assert(__builtin_offsetof(ScriptCmdTurnAnimatingOwner, status_178) == 0x178, "script state +0x178 keeps its retail offset");
_Static_assert(sizeof(ScriptCmdTurnAnimatingOwner) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateVolumesTarget, position_18) == 0x18, "the volume list header keeps its retail layout");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateVolumesTarget, rotation_20) == 0x20, "the volume list header keeps its retail layout");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateVolumesOwner, resource_e8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateVolumesOwner, value_f4) == 0x0F4, "actor previous resource slot is retail +0xF4");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateVolumesOwner, state_168) == 0x168, "actor +0x168 keeps its retail offset");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateVolumesOwner, target_1bc) == 0x1BC, "actor volume list slot is retail +0x1BC");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateVolumesOwner, rotation_20c) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateVolumesOwner, position_24c) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(sizeof(ScriptCmdAnimateVolumesOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateVolumesChild, owner_08) == 0x08, "script state target is retail +0x08");
_Static_assert(sizeof(ScriptCmdAnimateVolumesChild) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateToEndOwner, resource_e8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateToEndOwner, value_f4) == 0x0F4, "actor previous resource slot is retail +0xF4");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateToEndOwner, state_168) == 0x168, "actor +0x168 keeps its retail offset");
_Static_assert(__builtin_offsetof(ScriptCmdAnimateToEndOwner, value_1a0) == 0x1A0, "actor +0x1A0 keeps its retail offset");
_Static_assert(sizeof(ScriptCmdAnimateToEndOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdSwitchAnimationState, current_E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ScriptCmdSwitchAnimationState, previous_F4) == 0x0F4, "actor previous resource slot is retail +0xF4");
_Static_assert(__builtin_offsetof(ScriptCmdSwitchAnimationState, field_172) == 0x172, "actor +0x172 keeps its retail offset");
_Static_assert(__builtin_offsetof(ScriptCmdSwitchAnimationState, field_1A8) == 0x1A8, "actor +0x1A8 keeps its retail offset");
_Static_assert(sizeof(ScriptCmdSwitchAnimationState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdSwitchAnimationContainer, state_08) == 0x08, "script state target is retail +0x08");
_Static_assert(__builtin_offsetof(ScriptCmdSwitchAnimationContainer, field_90) == 0x90, "script state +0x90 keeps its retail offset");
_Static_assert(sizeof(ScriptCmdSwitchAnimationContainer) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdMoveKeyedTrackOwner, animation_E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ScriptCmdMoveKeyedTrackOwner, saved_resource_F4) == 0x0F4, "actor previous resource slot is retail +0xF4");
_Static_assert(__builtin_offsetof(ScriptCmdMoveKeyedTrackOwner, state_168) == 0x168, "actor +0x168 keeps its retail offset");
_Static_assert(__builtin_offsetof(ScriptCmdMoveKeyedTrackOwner, height_context_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(ScriptCmdMoveKeyedTrackOwner, owned_context_1BC) == 0x1BC, "actor volume list slot is retail +0x1BC");
_Static_assert(__builtin_offsetof(ScriptCmdMoveKeyedTrackOwner, saved_position_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(sizeof(ScriptCmdMoveKeyedTrackOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdMoveKeyedTrackChild, owner_008) == 0x08, "script state target is retail +0x08");
_Static_assert(__builtin_offsetof(ScriptCmdMoveKeyedTrackChild, fallback_animation_090) == 0x90, "script state +0x90 keeps its retail offset");
_Static_assert(__builtin_offsetof(ScriptCmdMoveKeyedTrackChild, mode_178) == 0x178, "script state +0x178 keeps its retail offset");
_Static_assert(sizeof(ScriptCmdMoveKeyedTrackChild) <= 0x320, "the script state is 0x320 bytes");

extern const Vec3f script_picture_render_base;
extern const PoseLinkStartIntVec keyed_path_rotation_step;
extern const PoseLinkStartIntVec timed_path_rotation_step;
extern Vec3f rotation_angles_axis_a;
extern Vec3f rotation_angles_axis_b;
extern ActorStartPathMoveGlobal party_route;

extern double __fabs(double value);
extern u32 route_chain_list_word(FieldActor *owner, s32 index);
extern void world_position_in_cell(float *position, float *matrixPosition);
extern void attached_actor_pose(FieldActor *root);
extern void matrix_rotation_angles_yxz(void *matrix, PoseLinkStartIntVec *rotation);
extern void *field_index_spawned_object(u32 id);
extern s32 actor_path_move_goal_and_motion(ActorPathFollowStepSelf *self, ActorPathFollowStepCandidate *candidate);
extern s32 script_cmd_turn_to_goal(ActorPathFollowStepSelf *self, ActorPathFollowStepCandidate *candidate);
extern s32 actor_path_has_points_left(FieldActor *state, ActorStartPathMoveCandidate *candidate);
extern void actor_path_aim_at_entry(ActorPathFollowStepSelf *self, ActorPathFollowStepCandidate *candidate);
extern void points_to_rotation_checked(Vec3f *first, Vec3f *second, Vec3f *output);
extern s32 rotation_max_difference_steps(u32 *first, Vec3f *second);
extern s32 actor_step_angles_publish(ScriptCmdMoveTowardAnimatingState *state, f32 value);
extern void angle_step_minimum(FieldActor *state, void *value, s32 mode, void *target);
extern void actor_sync_collision_list(ScriptCmdSetModelPoseInner *inner);
extern void actor_angle_deltas_discard(ScriptCmdMoveTimedPathRoot *root);
extern void actor_snap_to_named_floor(ScriptCmdMovePathAnimatingOwner *owner, u32 event);
extern void arena_free_list0(void *resource);
extern void *arena_allocate_counted_list0(s32 heap, u32 size);
extern u32 motion_sample_first_node(void *, Vec3f *, PoseLinkStartIntVec *, Vec3f *, f32);
extern f32 easing_ratio(f32 value, f32 duration, s32 mode);
extern void bezier_cubic_evaluate(f32 first, f32 second, Vec3f *a, Vec3f *b, Vec3f *c, Vec3f *d, Vec3f *out);
extern void bezier_handles_from_points(s32 count, Vec3f **points, Vec3f **outputs);
extern void points_to_rotation(Vec3f *start, Vec3f *end, PoseLinkStartIntVec *rotation);
extern void vector_rotate_by_angles(Vec3f *in, Vec3f *out, s32 x, s32 y, s32 z);
extern void collision_list_update_world(void *resource);
extern s32 ground_heights_above_below(u32 selector, GroundSnapPointSurfaceIdResult *result, s32 count);
extern int ground_heights_below(u32 selector, ScriptPathSnapGroundQuery *query, s32 count);
extern s32 ground_floor_position(Vec3f *position, void *context);
extern int ground_floor_named_mesh(f32 *context, ScriptPathSnapGroundResource *resource, s32 limit, u16 selector);
extern void ground_probe_state_init(s32 first, u16 second, ScriptPathSnapGroundResource *resource);
extern s32 fn_8025A1A4(f32 value);
extern f64 fn_802623AC(f64 value);
extern double fn_802629B0(double y, double x);
extern f64 fn_802629F0(f64 base, f64 exponent);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern f32 math_signed_sqrt(double value);
extern void render_matrix_transform_point(void *matrix, Vec3f *input, Vec3f *output);
extern void render_matrix_transform_direction(void *matrix, Vec3f *in, Vec3f *out);
extern void render_matrix_copy_current_out(void *matrix);
extern void render_matrix_rotate_zyx(void *matrix, s32 x, s32 y, s32 z);
extern void render_matrix_copy(void *out, void *matrix);
extern void render_matrix_translate(void *matrix, f32 x, f32 y, f32 z);
extern void render_matrix_set_identity(void *matrix);
extern void render_matrix_clear_translation(void *matrix);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);

void pose_link_start(FieldActor *root, u32 value_17C, s32 value_180, Vec3f *float_vec, PoseLinkStartIntVec *int_vec);
u32 pose_link_active(PoseLinkActiveRoot* root);
void matrix_to_rotation_angles(void *matrix_in, PoseLinkStartIntVec *out);
s32 ground_snap_point_surface_id(Vec3f *query);
void route_object_refresh_chain_word(s32 index, FieldActor *owner);
int actor_switch_animation(ActorSwitchAnimationItem *item, ActorSwitchAnimationState *state, f32 value, f32 duration);
s32 actor_route_animation_rate(s32 index, FieldActor *state, f32 value, f32 divisor);
s32 actor_route_animation(s32 index, FieldActor *state, f32 value);
s32 actor_route_animation_if_new(s32 index, FieldActor *state, f32 value);
void actor_copy_motion_state(void *destination, const void *source);
void actor_script_reset_finish(ActorScriptResetFinishInner *inner);
void actor_start_path_move(ActorStartPathMoveObject *object, ActorStartPathMoveCandidate *candidate);
s32 keyed_path_sample_eased(KeyedPathSampleEasedState *state, Vec3f *out, f32 time, s32 mode);
void script_path_snap_ground(s32 count, ScriptPathSnapGroundRecord *records, ScriptPathSnapGroundState *state);
SplinePathBuildState *spline_path_build(s32 count, SplinePathBuildRecord *records, Vec3f *initial);
int script_cmd_set_model_pose(ScriptCmdSetModelPoseSelf *self, ScriptCmdSetModelPoseArg *arg);
s32 script_cmd_move_timed_path(ScriptCmdMoveTimedPathRoot *root, ScriptCmdMoveTimedPathTrack *track);
s32 script_cmd_animate_eased(ScriptCmdMoveTimedPathRoot *root, ScriptCmdAnimateEasedEvent *event);
s32 script_cmd_move_keyed_path(ScriptCmdMoveTimedPathRoot *root, ScriptCmdMoveKeyedPathTrack *track);
s32 script_cmd_animate(ScriptCmdAnimateRoot *root, ScriptCmdAnimateEvent *event);
s32 script_cmd_pose_link_end(ScriptCmdPoseLinkEndRoot *root, ScriptCmdPoseLinkEndEvent *event);
s32 script_cmd_pose_link_start(ScriptCmdPoseLinkStartRoot *root, ScriptCmdPoseLinkStartEvent *event);
s32 script_cmd_jump_arc(ScriptCmdMoveTimedPathRoot *root, Event *event);
s32 script_cmd_move_path_animating(ScriptCmdMoveTimedPathRoot *root, ScriptCmdMovePathAnimatingTrack *track);
s32 script_cmd_move_path_sampled(ScriptCmdMoveTimedPathRoot *root, ScriptCmdMovePathAnimatingTrack *track);
s32 script_cmd_move_curve_animating(ScriptCmdMoveCurveAnimatingSelf *self, ScriptCmdMoveCurveAnimatingCandidate *candidate);
s32 script_cmd_move_toward_animating(ScriptCmdMoveTowardAnimatingObject *object_arg, ScriptCmdMoveTowardAnimatingEvent *event_arg);
s32 script_cmd_turn_animating(ScriptCmdMoveCurveAnimatingSelf *root_arg, ScriptCmdTurnAnimatingEvent *event_arg);
s32 script_cmd_animate_volumes(ScriptCmdPoseLinkStartRoot *root, ScriptCmdAnimateVolumesEvent *event);
s32 script_cmd_animate_to_end(ScriptCmdPoseLinkStartRoot *root, ScriptCmdAnimateVolumesEvent *event);
s32 script_cmd_switch_animation(ScriptCmdAnimateRoot *object, ScriptCmdSwitchAnimationDescriptor *descriptor);
s32 actor_path_follow_step(ActorPathFollowStepSelf *self_arg, ActorPathFollowStepCandidate *candidate_arg);
s32 script_cmd_move_keyed_track(ScriptCmdMoveTimedPathRoot *root, ScriptCmdMoveKeyedTrackTrack *track);
void spline_path_free(SplinePathFreeObject *object);
s32 keyed_path_sample(KeyedPathSampleEasedState *state, s32 time, Vec3f *out);
SplinePathBuildState *spline_path_build_twin(s32 count, SplinePathBuildRecord *records, Vec3f *initial);

/* --- 0x8015F6C0: starts the actor's pose link --- */

/*
 * Starts the actor's pose link: state 1, linked resource id +0x17C, mode
 * +0x180, offset position +0x184 and integer rotation +0x190 (null vectors
 * give zeros), then runs one pose update through attached_actor_pose.
 */
void pose_link_start(FieldActor *root, u32 value_17C, s32 value_180,
                 Vec3f *float_vec,
                 PoseLinkStartIntVec *int_vec) {
    PoseLinkStartChild *child = ((PoseLinkStartChild *)skies_host_address(root->node_1D8));

    if (child != 0) {
        child->state_178 = 1;
        root->enabled_16C_u16 = 1;
        child->value_17C = value_17C;
        child->value_180 = value_180;

        if (float_vec != 0) {
            child->float_vec_184.x = float_vec->x;
            child->float_vec_184.y = float_vec->y;
            child->float_vec_184.z = float_vec->z;
        } else {
            f32 zero = 0.0f;
            child->float_vec_184.z = zero;
            child->float_vec_184.y = zero;
            child->float_vec_184.x = zero;
        }

        if (int_vec != 0) {
            child->int_vec_190.x = int_vec->x;
            child->int_vec_190.y = int_vec->y;
            child->int_vec_190.z = int_vec->z;
        } else {
            child->int_vec_190.z = 0;
            child->int_vec_190.y = 0;
            child->int_vec_190.x = 0;
        }

        attached_actor_pose(root);
    }
}

/* --- 0x8015F768: returns 1 when the actor's pose link record exists and is active (state 1 or 3), otherwise 0 --- */

/*
 * Returns 1 when the actor's pose link record exists and is active
 * (state 1 or 3), otherwise 0.
 */
u32 pose_link_active(PoseLinkActiveRoot* root) {
    PoseLinkActiveChild* child = ((PoseLinkActiveChild *)skies_host_address(root->child_1D8));
    s32 value;
    u32 result;

    if (child == 0) {
        return 0;
    }

    value = child->state_178;
    result = 0;
    if (value == 1 || value == 3) {
        result = 1;
    }

    return (-result | result) >> 31;
}

/* --- 0x8015F7A8: three rotation angles from a matrix --- */

/*
 * matrix_to_rotation_angles: three rotation angles from a matrix.
 *
 * Game: takes the given matrix (or the current one), drops its translation, transforms two axes
 *   and peels off z, y and x angles in turn with atan2, negating each at the end.
 * In: matrix or 0, output angles.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
#pragma STDC FP_CONTRACT ON /* skies: on */
void matrix_to_rotation_angles(void *matrix_in, PoseLinkStartIntVec *out)
{
    Vec3f axis_a = rotation_angles_axis_a;
    Vec3f axis_b = rotation_angles_axis_b;
    Vec3f tmp;
    Vec3f vec_a;
    Vec3f vec_b;
    u8 matrix[0x44];
    f32 x;
    f32 y;
    f32 z;
    f32 length;

    if (matrix_in != 0) {
        render_matrix_copy(matrix, matrix_in);
    } else {
        render_matrix_copy_current_out(matrix);
    }

    render_matrix_clear_translation(matrix);
    render_matrix_transform_direction(matrix, &axis_a, &vec_a);
    render_matrix_transform_direction(matrix, &axis_b, &vec_b);

    y = vec_a.y;
    x = vec_a.x;
    z = vec_a.z;
    length = math_signed_sqrt((x * x) + (y * y));

    if (0.0f == x && 0.0f == y) {
        out->z = 0;
    } else {
        out->z = -(s32)(10430.381f * (f32)fn_802629B0(y, x));
    }

    vector_rotate_by_angles(&vec_a, &tmp, 0, 0, out->z);
    vec_a.x = tmp.x;
    vec_a.y = tmp.y;
    vec_a.z = tmp.z;
    vector_rotate_by_angles(&vec_b, &tmp, 0, 0, out->z);
    {
        VectorZero3 copy;
        copy.x = tmp.x;
        copy.y = tmp.y;
        copy.z = tmp.z;
        copy.zero = 0.0f;
        vec_b.x = copy.x;
        vec_b.y = copy.y;
        vec_b.z = copy.z;

        if (copy.zero == z && copy.zero == length) {
            out->y = 0;
        } else {
            out->y = (s32)(10430.381f * (f32)fn_802629B0(z, length));
        }
    }

    vector_rotate_by_angles(&vec_a, &tmp, 0, out->y, 0);
    vec_a.x = tmp.x;
    vec_a.y = tmp.y;
    vec_a.z = tmp.z;
    vector_rotate_by_angles(&vec_b, &tmp, 0, out->y, 0);
    {
        VectorZero3 copy;
        copy.x = tmp.x;
        copy.y = tmp.y;
        copy.z = tmp.z;
        copy.zero = 0.0f;
        vec_b.x = copy.x;
        vec_b.y = copy.y;
        vec_b.z = copy.z;

        if (copy.zero == vec_b.y && copy.zero == vec_b.z) {
            out->x = 0;
        } else {
            out->x = (s32)(10430.381f *
                    (f32)fn_802629B0(vec_b.y, vec_b.z));
        }
    }

    vector_rotate_by_angles(&vec_a, &tmp, out->x, 0, 0);
    vec_a.x = tmp.x;
    vec_a.y = tmp.y;
    vec_a.z = tmp.z;
    vector_rotate_by_angles(&vec_b, &tmp, out->x, 0, 0);
    vec_b.x = tmp.x;
    vec_b.y = tmp.y;
    vec_b.z = tmp.z;

    out->x *= -1;
    out->y *= -1;
    out->z *= -1;
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x8015FAD4: snap a point to the ground and name the surface --- */

/*
 * ground_snap_point_surface_id: snap a point to the ground and name the surface.
 *
 * Game: queries the ground above and below the point (raised by lbl_8034AA88); when a surface is
 *   found sets the point's y to its height.
 * In: the point.
 * Out: the surface id, or -1.
 * Side effects: writes the point's y.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 ground_snap_point_surface_id(Vec3f *query) {
    GroundSnapPointSurfaceIdResult result;
    u32 selector = -1;
    f32 value;

    result.x = query->x;
    result.y = query->y;
    result.z = query->z;
    result.y = result.y + 1.0f;

    if (ground_heights_above_below(0xFFFF, &result, 1) == 1) {
        if (result.status_16 != 0) {
            selector = result.selector_22;
            value = result.value_10;
        } else if (result.status_14 != 0) {
            selector = result.selector_1E;
            value = result.value_0C;
        }
    }

    if (selector != -1) {
        query->y = value;
    }
    return selector;
}

/* --- 0x8015FB98: refresh a route object's word from its chain lists --- */

/*
 * route_object_refresh_chain_word: refresh a route object's word from its chain lists.
 *
 * Game: reads the first nonzero word at the index along the chain (route_chain_list_word); when it differs
 *   from +0xEC, keeps the old one in +0xF4 and stores the new.
 * In: index, the object.
 * Out: none.
 * Side effects: writes the object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void route_object_refresh_chain_word(s32 index, FieldActor *owner) {
    u32 current = route_chain_list_word(owner, index);

    if (current != owner->secondary_EC) {
        owner->previous_secondary_F4 = owner->secondary_EC;
        owner->secondary_EC = current;
    }
}

/* --- 0x8015FBE4: switch an actor to an animation --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte
 * payload) keeps its retail layout, so its current and previous animation slots (+0xE8,
 * +0xF0) hold guest addresses (guest.h); the
 * animation the caller passes (a record chunk entry in MEM1) is stored as its guest
 * address and read back through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

int actor_switch_animation(ActorSwitchAnimationItem *item, ActorSwitchAnimationState *state, f32 value,
                f32 duration) {
    if (item == 0) {
        GuestPtr previous = state->current_E8;
        GuestPtr current = 0;

        state->previous_F0 = previous;
        state->current_E8 = current;
        state->value_190 = 0.0f;
        state->flag_19C = 1;
        state->mode_198 = 1;
        return 0;
    } else {
        ActorSwitchAnimationItem *current = item;
        f32 previous_value = state->value_190;

        state->mode_198 = 0;
        state->value_190 = value;
        state->previous_F0 = state->current_E8;
        state->current_E8 = GUEST(current);
        state->previous_phase_1A0 = state->phase_18C;
        state->phase_18C = 0.0f;
        state->offset_1A4 = 0.0f;
        if (0.0f != previous_value &&
            0.0f != state->previous_phase_1A0) {
            state->flag_19C = 0;
        } else if (state->previous_F0 != 0) {
            state->flag_19C = 0;
        } else {
            state->flag_19C = 1;
        }
        if (0.0f > value) {
            u32 count = ((ActorSwitchAnimationItem *)HOST(state->current_E8))->count_04;

            state->phase_18C = (f32)count - 1.0f;
        }
        if (0.0f != duration) {
            state->ratio_1A8 = 1.0f / duration;
        } else {
            state->ratio_1A8 = 0.2f;
            state->flag_19C = 1;
        }
    }
    return 1;
}

/* --- 0x8015FCF8: switch an actor to the route animation `index` with a rate --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte
 * payload) keeps its retail layout, so its current and previous animation slots (+0xE8,
 * +0xF0) hold guest addresses (guest.h); route_chain_list_word
 * returns the record chunk entry's guest address as a u32 (as its definition does), which
 * is stored and compared as it is and read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

s32 actor_route_animation_rate(s32 index, FieldActor *state, f32 value, f32 divisor) {
    GuestPtr current = route_chain_list_word(state, index);

    if (current == 0) {
        state->previous = state->current_E8;
        state->current_E8 = 0;
        state->step_190 = 0.0f;
        state->done_19C_u32 = 1;
        state->mode_198_u32 = 1;
        return 0;
    }

    {
        f32 previous_value = state->step_190;

        state->mode_198_u32 = 0;
        state->step_190 = value;
        state->previous = state->current_E8;
        state->current_E8 = current;
        state->previous_frame = state->frame;
        state->frame = 0.0f;
        state->blend = 0.0f;

        if (0.0f != previous_value &&
            0.0f != state->previous_frame) {
            state->done_19C_u32 = 0;
        } else if (state->previous != 0) {
            state->done_19C_u32 = 0;
        } else {
            state->done_19C_u32 = 1;
        }

        if (0.0f > value) {
            state->frame = (f32)((ActorRouteAnimationRateRoute *)HOST(state->current_E8))->value_04 - 1.0f;
        }

        if (0.0f != divisor) {
            state->blend_step = 1.0f / divisor;
        } else {
            state->blend_step = 0.2f;
            state->done_19C_u32 = 1;
        }
    }

    return 1;
}

/* --- 0x8015FE60: switch an actor to the route animation `index` --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte
 * payload) keeps its retail layout, so its current and previous animation slots (+0xE8,
 * +0xF0) hold guest addresses (guest.h); route_chain_list_word
 * returns the record chunk entry's guest address as a u32 (as its definition does), which
 * is stored and compared as it is and read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

s32 actor_route_animation(s32 index, FieldActor *state, f32 value) {
    GuestPtr current = route_chain_list_word(state, index);

    if (current == 0) {
        state->previous = state->current_E8;
        state->current_E8 = 0;
        state->step_190 = 0.0f;
        state->done_19C_u32 = 1;
        state->mode_198_u32 = 1;
        return 0;
    }

    {
        f32 previous_value = state->step_190;

        state->mode_198_u32 = 0;
        state->step_190 = value;
        state->previous = state->current_E8;
        state->current_E8 = current;
        state->previous_frame = state->frame;
        state->frame = 0.0f;
        state->blend = 0.0f;
        state->blend_step = 0.2f;

        if (0.0f != previous_value &&
            0.0f != state->previous_frame) {
            state->done_19C_u32 = 0;
        } else if (state->previous != 0 &&
                   current != state->previous) {
            state->done_19C_u32 = 0;
        } else {
            state->done_19C_u32 = 1;
        }

        if (0.0f > value) {
            state->frame = (f32)((ActorRouteAnimationRateRoute *)HOST(state->current_E8))->value_04 - 1.0f;
        }
    }

    return 1;
}

/* --- 0x8015FF98: switch an actor to the route animation `index` unless already playing --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte
 * payload) keeps its retail layout, so its current and previous animation slots (+0xE8,
 * +0xF0) hold guest addresses (guest.h); route_chain_list_word
 * returns the record chunk entry's guest address as a u32 (as its definition does), which
 * is stored and compared as it is and read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

s32 actor_route_animation_if_new(s32 index, FieldActor *state, f32 value) {
    GuestPtr current = route_chain_list_word(state, index);

    if (current == 0) {
        state->previous = state->current_E8;
        state->current_E8 = 0;
        state->step_190 = 0.0f;
        state->done_19C_u32 = 1;
        state->mode_198_u32 = 1;
        return 0;
    }

    {
        f32 previous_value = state->step_190;

        state->mode_198_u32 = 0;
        state->step_190 = value;
        if (current == state->current_E8) {
            return 1;
        }

        state->previous = state->current_E8;
        state->current_E8 = current;
        state->previous_frame = state->frame;
        state->frame = 0.0f;
        state->blend = 0.0f;
        state->blend_step = 0.2f;

        if (0.0f != previous_value &&
            0.0f != state->previous_frame) {
            state->done_19C_u32 = 0;
        } else if (state->previous != 0 &&
                   current != state->previous) {
            state->done_19C_u32 = 0;
        } else {
            state->done_19C_u32 = 1;
        }

        if (0.0f > value) {
            state->frame = (f32)((ActorRouteAnimationRateRoute *)HOST(state->current_E8))->value_04 - 1.0f;
        }
    }

    return 1;
}

/* --- 0x801600E0: copy the motion fields between actor records --- */

#define F32_AT(object, offset) (*(f32 *)((u8 *)(object) + (offset)))

#define U32_AT(object, offset) (*(u32 *)((u8 *)(object) + (offset)))

#define S16_AT(object, offset) (*(s16 *)((u8 *)(object) + (offset)))

/*
 * actor_copy_motion_state: copy the motion fields between actor records.
 *
 * Game: copies position (+0x38), rotation (+0x44), +0x50, +0x104, +0x110, +0x11C, +0xB4, +0xC0
 *   triples and the halfword +0x16C: how the script state copy is written back to the actor.
 * In: destination, source.
 * Out: none.
 * Side effects: writes the destination.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void actor_copy_motion_state(void *destination, const void *source)
{
    F32_AT(destination, 0x38) = F32_AT(source, 0x38);
    F32_AT(destination, 0x3C) = F32_AT(source, 0x3C);
    F32_AT(destination, 0x40) = F32_AT(source, 0x40);
    U32_AT(destination, 0x44) = U32_AT(source, 0x44);
    U32_AT(destination, 0x48) = U32_AT(source, 0x48);
    U32_AT(destination, 0x4C) = U32_AT(source, 0x4C);
    F32_AT(destination, 0x50) = F32_AT(source, 0x50);
    F32_AT(destination, 0x54) = F32_AT(source, 0x54);
    F32_AT(destination, 0x58) = F32_AT(source, 0x58);
    F32_AT(destination, 0x104) = F32_AT(source, 0x104);
    F32_AT(destination, 0x108) = F32_AT(source, 0x108);
    F32_AT(destination, 0x10C) = F32_AT(source, 0x10C);
    U32_AT(destination, 0x110) = U32_AT(source, 0x110);
    U32_AT(destination, 0x114) = U32_AT(source, 0x114);
    U32_AT(destination, 0x118) = U32_AT(source, 0x118);
    F32_AT(destination, 0x11C) = F32_AT(source, 0x11C);
    F32_AT(destination, 0x120) = F32_AT(source, 0x120);
    F32_AT(destination, 0x124) = F32_AT(source, 0x124);
    F32_AT(destination, 0xB4) = F32_AT(source, 0xB4);
    F32_AT(destination, 0xB8) = F32_AT(source, 0xB8);
    F32_AT(destination, 0xBC) = F32_AT(source, 0xBC);
    U32_AT(destination, 0xC0) = U32_AT(source, 0xC0);
    U32_AT(destination, 0xC4) = U32_AT(source, 0xC4);
    U32_AT(destination, 0xC8) = U32_AT(source, 0xC8);
    S16_AT(destination, 0x16C) = S16_AT(source, 0x16C);
}

/* --- 0x801601AC: finish an actor's pending script reset --- */

/*
 * actor_script_reset_finish: finish an actor's pending script reset.
 *
 * Game: when the link's state word (+0x178) is 3, re-poses the attached actor and clears the state
 *   word, +0x16C and the +0xB4 and +0xC0 triples.
 * In: the actor, or 0.
 * Out: none.
 * Side effects: writes the actor and its link.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void actor_script_reset_finish(ActorScriptResetFinishInner *inner) {
    ActorScriptResetFinishOuter *outer;
    ActorScriptResetFinishResource *resource;
    void *callback_arg;

    if (inner != 0) {
        outer = ((ActorScriptResetFinishOuter *)skies_host_address(inner->outer_1d8));
        resource = ((ActorScriptResetFinishResource *)skies_host_address(outer->resource_04));
        callback_arg = resource->callback_arg_24;
        if (outer->state_178 == 3) {
            outer->state_178 = 2;
            attached_actor_pose(callback_arg);
            outer->state_178 = 0;
            inner->flag_16c = 0;
            {
                f32 zero = 0.0f;
                inner->value_b4 = zero;
                inner->value_b8 = zero;
                inner->value_bc = zero;
            }
            inner->value_c0 = 0;
            inner->value_c4 = 0;
            inner->value_c8 = 0;
        }
    }
}

/* --- 0x8016022C: start an actor's move to a script path entry --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its script state (actor +0x1D8, 0x320
 * bytes) keep their retail layout, so the state slot and the state's target (+0x08)
 * are guest addresses read through HOST(), and the target's current and previous
 * resource slots (+0xEC, +0xF4) hold guest addresses: route_chain_list_word returns the record
 * chunk entry's guest address as a u32 (as its definition does), stored as it is.
 * The state's +0x20 is only addressed (a vector), so it is a u32 word.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

void actor_start_path_move(ActorStartPathMoveObject *object, ActorStartPathMoveCandidate *candidate) {
    ActorStartPathMoveContext *context = (ActorStartPathMoveContext *)HOST(object->context_1D8);
    FieldActor *state = (FieldActor *)HOST(context->owner_08);
    ActorStartPathMoveEntry *entry = candidate->entries_20 + context->index_1A;
    f32 divisor;
    f32 scale;
    s32 value;

    if (object == 0) {
        return;
    }

    if (3.4028235e38f == entry->divisor_24) {
        divisor = 1.0f;
    } else {
        divisor = entry->divisor_24;
    }
    if (0.0f != divisor) {
        divisor = 1.0f / divisor;
    }

    if (entry->selector_1C == 0x7FFFFFFF) {
        actor_route_animation_if_new(0xFF, state, divisor);
    } else {
        actor_route_animation_if_new(entry->selector_1C, state, divisor);
    }

    if (entry->resource_20 == 0x7FFFFFFF) {
        state->previous_secondary_F4 = state->secondary_EC;
        state->secondary_EC = 0;
    } else {
        u32 resource = route_chain_list_word(state, entry->resource_20);
        if (resource != state->secondary_EC) {
            state->previous_secondary_F4 = state->secondary_EC;
            state->secondary_EC = resource;
        }
    }

    if (actor_path_has_points_left(state, candidate) == 0) {
        angle_step_minimum(state, &state->angle_x, 1, &context->target_20);
        return;
    }

    {
        Vec3f position;

        position.x = entry->position_00.x;
        position.y = entry->position_00.y;
        position.z = entry->position_00.z;
        if (1.1754944e-38f == position.y) {
            position.y = state->position.y;
        }
        points_to_rotation_checked(&state->position,
                    &position,
                    (Vec3f *)&state->goal_110_u32);
    }

    if (party_route.value_04 != 0x1C || party_route.value_08 != 0x62) {
        state->goal_110_u32 = state->angle_x;
        state->goal_118_u32 = state->angle_z;
        state->field_70_u32 = 0;
        state->angle_68_u32 = 0;
    }

    scale = math_signed_sqrt(entry->duration_18);
    value = rotation_max_difference_steps(&state->angle_x,
                        (Vec3f *)&state->goal_110_u32);
    value = (s32)((f32)value / scale);
    angle_step_minimum(state,
                &state->goal_110_u32,
                value,
                &context->target_20);
}

/* --- 0x80160424: sample a keyed path with easing --- */

/*
 * keyed_path_sample_eased: sample a keyed path with easing.
 *
 * Game: finds the segment the time falls in, eases the time within it (easing_ratio) and evaluates
 *   the segment's curve (bezier_cubic_evaluate).
 * In: path, output point, time, easing mode.
 * Out: the segment index, or -1.
 * Side effects: writes the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 keyed_path_sample_eased(KeyedPathSampleEasedState *state,
                Vec3f *out,
                f32 time,
                s32 mode) {
    u32 index;
    u32 end;

    if (time < 0.0f) {
        return -1;
    }
    if (state == 0) {
        return -1;
    }

    end = state->count - 1;
    index = 0;
    for (; index < end; index++) {
        if (time <= (f32)state->times[index]) {
            break;
        }
        time -= (f32)state->times[index];
    }

    if (index >= end) {
        return -1;
    }

    time = easing_ratio(time, (f32)state->times[index], mode);
    bezier_cubic_evaluate(time,
                (f32)state->times[index],
                state->first[index],
                state->second[index].first,
                state->second[index].second,
                state->first[index + 1],
                out);
    return index;
}

/* --- 0x8016058C: snap a script path's points to the ground --- */

#define COLLISION(owner) ((ScriptPathSnapGroundResource *)HOST((owner)->resource_1B8))

/*
 * Departure from the decomp: the target (a 0x270-byte actor payload, the script handlers' target) keeps
 * its retail layout, so its collision slot (+0x1B8, a ground_probe_state_new pool node) holds a
 * guest address (guest.h), read through HOST().
 * The ground query (ground_heights_below) is a 0x18-byte result that ground_floor_in_pool fills up to
 * +0x16 (selectors at +0x12, +0x14, +0x16); the decomp's local stopped at 0x14 bytes,
 * so the host stored selectors past it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

void script_path_snap_ground(s32 count, ScriptPathSnapGroundRecord *records,
                 ScriptPathSnapGroundState *state) {
    ScriptPathSnapGroundRecord *record;
    ScriptPathSnapGroundState *owner;
    s32 index;
    u16 resource_value;
    s32 has_resource;
    s32 resource_selector;
    u16 saved_field;
    f32 fallback_value;
    f32 context[3];
    ScriptPathSnapGroundQuery query;

    has_resource = 0;
    index = 0;
    record = records;
    owner = state;
    for (; index < count; record++, index++) {
        if (record->selector_28 == 0x7FFFFFFF) {
            if (index == 0) {
                if (owner->resource_1B8 != 0) {
                    record->selector_28 = COLLISION(owner)->field_2E;
                } else {
                    record->selector_28 = 0;
                }
            } else {
                record->selector_28 = (record - 1)->selector_28;
            }
        }

        if (1.1754944e-38f != record->value_04) {
            continue;
        }

        switch (record->selector_28) {
        case -1:
            goto selector_fallback;
        default:
            goto active_selector;
        }

selector_fallback:
        if (index == 0) {
            fallback_value = owner->value_3C;
        } else {
            fallback_value = (record - 1)->value_04;
        }
        record->value_04 = fallback_value;
        continue;

active_selector:
        if (owner->resource_1B8 != 0) {
            resource_value = COLLISION(owner)->field_2A;
            has_resource = 1;
            resource_selector = COLLISION(owner)->field_28;
        } else {
            resource_selector = 0xFFFF;
        }

        context[0] = record->value_00;
        context[1] = owner->value_3C;
        context[2] = record->value_08;

        if (owner->resource_1B8 != 0) {
            saved_field = COLLISION(owner)->field_30;
            ground_probe_state_init(0xFFFF, (u16)record->selector_28,
                         COLLISION(owner));
            if (ground_floor_named_mesh(context, COLLISION(owner), 0xFFFF,
                            (u16)record->selector_28) == 0) {
                context[1] = owner->value_3C;
            }
            COLLISION(owner)->field_30 = saved_field;
        } else {
            query.value_00 = record->value_00;
            query.value_04 = owner->value_3C;
            query.value_08 = record->value_08;
            if (ground_heights_below(0xFFFF, &query, 1) != 0) {
                if (query.valid_10 != 0) {
                    context[1] = query.result_0C;
                } else {
                    context[1] = owner->value_3C;
                }
            }
        }

        record->value_04 = context[1];
        context[0] = owner->value_38;
        context[2] = owner->value_40;
        if ((resource_selector != 0xFFFF || has_resource != 0) &&
            owner->resource_1B8 != 0) {
            ground_floor_named_mesh(context, COLLISION(owner), 0xFFFF,
                        resource_value);
        } else {
            owner->value_3C = context[1];
        }
    }
}

/* --- 0x801607A0: build a spline path from a node list --- */

/*
 * Departure from the decomp: the path
 * state and its point and output tables are host objects that every reader declares
 * with host pointers (count, values, points, outputs), so they are allocated at their
 * host sizes; retail's 0x1C-byte state and 4- and 8-byte-per-entry tables held half the
 * host pointers, and the writes ran past the blocks.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Allocates the state for count + 1 points: the initial point, then each node's
 * position with its +0x18 value as an s32, two control-point outputs per segment, and
 * fits the spline (bezier_handles_from_points). Returns 0 for no nodes or a failed state allocation.
 */

SplinePathBuildState *spline_path_build(s32 count,
                             SplinePathBuildRecord *records,
                             Vec3f *initial)
{
    SplinePathBuildState *state;
    u32 i;

    if (count <= 0) {
        return 0;
    }

    state = arena_allocate_counted_list0(1, sizeof(SplinePathBuildState));
    if (state == 0) {
        return 0;
    }

    state->count = count + 1;
    state->points = arena_allocate_counted_list0(1, state->count * sizeof(Vec3f *));
    state->outputs = arena_allocate_counted_list0(1, state->count * 2 * sizeof(Vec3f *));
    state->values = arena_allocate_counted_list0(1, state->count * 4);

    state->points[0] = arena_allocate_counted_list0(1, 12);
    state->points[0]->x = initial->x;
    state->points[0]->y = initial->y;
    state->points[0]->z = initial->z;

    for (i = 0; i < state->count - 1; i++) {
        state->points[i + 1] = arena_allocate_counted_list0(1, 12);
        state->outputs[2 * i] = arena_allocate_counted_list0(1, 12);
        state->outputs[2 * i + 1] = arena_allocate_counted_list0(1, 12);
        state->values[i] = (s32)records[i].value_18;
        state->points[i + 1]->x = records[i].x;
        state->points[i + 1]->z = records[i].z;
        state->points[i + 1]->y = records[i].y;
    }

    bezier_handles_from_points(state->count, state->points, state->outputs);
    return state;
}

/* --- 0x80160954: actor script command: set the attached model's position and rotation --- */

/*
 * script_cmd_set_model_pose: actor script command: set the attached model's position and rotation.
 *
 * Game: for each argument that is not FLT_MAX sets the model's position or (scaled by
 *   lbl_8034AAA8) rotation, then syncs its collision list and rebuilds its matrix position.
 * In: actor (its script link at +0x1D8), message (the command record of the actor message table
 *   actor_message_table).
 * Out: 1 while the command is still running, 0 when it has finished.
 * Side effects: writes the model. Always answers 0.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int script_cmd_set_model_pose(ScriptCmdSetModelPoseSelf *self, ScriptCmdSetModelPoseArg *arg)
{
    ScriptCmdSetModelPoseState *state = ((ScriptCmdSetModelPoseState *)skies_host_address(self->state));
    ScriptCmdSetModelPoseInner *inner = ((ScriptCmdSetModelPoseInner *)skies_host_address(state->inner));

    if (3.4028235e38f != arg->positionX) {
        inner->positionX = arg->positionX;
    }
    if (3.4028235e38f != arg->positionY) {
        inner->positionY = arg->positionY;
    }
    if (3.4028235e38f != arg->positionZ) {
        inner->positionZ = arg->positionZ;
    }
    if (3.4028235e38f != arg->rotationX) {
        inner->rotationX = 182.04445f * arg->rotationX;
    }
    if (3.4028235e38f != arg->rotationY) {
        inner->rotationY = 182.04445f * arg->rotationY;
    }
    if (3.4028235e38f != arg->rotationZ) {
        inner->rotationZ = 182.04445f * arg->rotationZ;
    }

    actor_sync_collision_list(inner);
    world_position_in_cell(&inner->positionX, inner->matrixPosition);
    return 0;
}

/* --- 0x80160A4C: script command: move the target along a timed path --- */

/*
 * Departure from the decomp: the actor
 * (a 0x270-byte payload) and its script state (actor +0x1D8, 0x320 bytes) keep their
 * retail layout, so the state slot, the state's target (+0x08, another actor) and the
 * target's collision slot (+0x1B8, a ground_probe_state_new pool node) hold guest addresses
 * (guest.h), read through HOST(). The command's object (a heap block the script
 * handler fills) keeps the host view the decomp declares.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

s32 script_cmd_move_timed_path(ScriptCmdMoveTimedPathRoot *root, ScriptCmdMoveTimedPathTrack *track)
{
    ScriptCmdMoveTimedPathOwner *owner = (ScriptCmdMoveTimedPathOwner *)HOST(((ScriptCmdMoveTimedPathChild *)HOST(root->child_1D8))->owner_008);
    ScriptCmdMoveTimedPathChild *child = (ScriptCmdMoveTimedPathChild *)HOST(root->child_1D8);
    ScriptCmdMoveTimedPathHeightQuery fallback_query;
    ScriptCmdMoveTimedPathHeightQuery sample_query;
    PoseLinkStartIntVec rotation_step;
    f32 previous_height;
    s32 sample_index;
    s32 duration;
    s32 status;
    s32 active;

    if (child == 0) {
        active = 0;
    } else {
        status = child->mode_178;
        active = status == 1 || status == 3;
        active = (u32)(-active | active) >> 31;
    }
    if (active != 0) {
        return 0;
    }

    switch (owner->state_168) {
    case 0:
        child->sample_01C = 0;
        child->frame_01A = 0;
        owner->saved_position_24C.x = owner->position_038.x;
        owner->saved_position_24C.y = owner->position_038.y;
        owner->saved_position_24C.z = owner->position_038.z;
        owner->saved_rotation_20C[0] = owner->rotation_044[0];
        owner->saved_rotation_20C[1] = owner->rotation_044[1];
        owner->saved_rotation_20C[2] = owner->rotation_044[2];
        owner->saved_rotation_20C[0] &= 0xFFFF;
        owner->saved_rotation_20C[1] &= 0xFFFF;
        owner->saved_rotation_20C[2] &= 0xFFFF;
        actor_sync_collision_list(owner);
        owner->state_168 = 1;
        /* fall through */

    case 1:
        previous_height = owner->position_038.y;
        owner->prior_position_104.x = owner->position_038.x;
        owner->prior_position_104.y = owner->position_038.y;
        owner->prior_position_104.z = owner->position_038.z;
        owner->prior_rotation_110[0] = owner->rotation_044[0];
        owner->prior_rotation_110[1] = owner->rotation_044[1];
        owner->prior_rotation_110[2] = owner->rotation_044[2];

        sample_index = keyed_path_sample_eased(
            track->resource_24, &owner->position_038,
            (f32)child->frame_01A,
            track->samples_20[child->sample_01C].mode_20);
        if (sample_index == -1) {
            owner->position_038.x =
                track->samples_20[track->sample_count_1C - 1].position_00.x;
            if (track->samples_20[track->sample_count_1C - 1].position_00.y !=
                1.1754944e-38f) {
                owner->position_038.y =
                    track->samples_20[track->sample_count_1C - 1].position_00.y;
            }
            owner->position_038.z =
                track->samples_20[track->sample_count_1C - 1].position_00.z;
            if (track->samples_20[track->sample_count_1C - 1].rotation_0C.x !=
                3.4028235e38f) {
                owner->rotation_044[0] = (s32)(
                    182.04445f *
                    track->samples_20[track->sample_count_1C - 1].rotation_0C.x);
            }
            if (track->samples_20[track->sample_count_1C - 1].rotation_0C.y !=
                3.4028235e38f) {
                owner->rotation_044[1] = (s32)(
                    182.04445f *
                    track->samples_20[track->sample_count_1C - 1].rotation_0C.y);
            }
            if (track->samples_20[track->sample_count_1C - 1].rotation_0C.z !=
                3.4028235e38f) {
                owner->rotation_044[2] = (s32)(
                    182.04445f *
                    track->samples_20[track->sample_count_1C - 1].rotation_0C.z);
            }

            if (track->samples_20[track->sample_count_1C - 1].position_00.y ==
                1.1754944e-38f) {
                s32 id = ground_snap_point_surface_id(&owner->position_038);
                if (owner->height_context_1B8 != 0) {
                    if (ground_floor_named_mesh(&owner->position_038,
                                    HOST(owner->height_context_1B8), 0xFFFF,
                                    (u16)id) == 0) {
                        owner->position_038.y = previous_height;
                    }
                } else {
                    fallback_query.position.x = owner->position_038.x;
                    fallback_query.position.y = owner->position_038.y;
                    fallback_query.position.z = owner->position_038.z;
                    if (ground_heights_below(0xFFFF, &fallback_query.position, 1) != 0) {
                        if (fallback_query.valid != 0) {
                            owner->position_038.y = fallback_query.height;
                        } else {
                            owner->position_038.y = previous_height;
                        }
                    }
                }
            }
            actor_sync_collision_list(owner);
            actor_copy_motion_state(root, owner);
            return 0;
        }

        if (sample_index != child->sample_01C) {
            child->sample_01C = sample_index;
        }
        if (track->samples_20[sample_index].position_00.y == 1.1754944e-38f) {
            s32 id = ground_snap_point_surface_id(&owner->position_038);
            if (owner->height_context_1B8 != 0) {
                if (ground_floor_named_mesh(&owner->position_038,
                                HOST(owner->height_context_1B8), 0xFFFF,
                                (u16)id) == 0) {
                    owner->position_038.y = previous_height;
                }
            } else {
                sample_query.position.x = owner->position_038.x;
                sample_query.position.y = owner->position_038.y;
                sample_query.position.z = owner->position_038.z;
                if (ground_heights_below(0xFFFF, &sample_query.position, 1) != 0) {
                    if (sample_query.valid != 0) {
                        owner->position_038.y = sample_query.height;
                    } else {
                        owner->position_038.y = previous_height;
                    }
                }
            }
        }

        rotation_step = timed_path_rotation_step;
        duration = (s32)track->samples_20[sample_index].duration_18;
        if (duration == 0) {
            duration = 1;
        }

        if (sample_index == 0) {
            if (3.402823466e+38F != track->samples_20[sample_index].rotation_0C.x) {
                s32 difference =
                    (s32)(182.04445f *
                          track->samples_20[sample_index].rotation_0C.x) -
                    owner->saved_rotation_20C[0];
                if (difference > 0x8000) {
                    difference -= 0x10000;
                } else if (-difference > 0x8000) {
                    difference += 0x10000;
                }
                rotation_step.x = difference / duration;
            }
            if (3.402823466e+38F != track->samples_20[sample_index].rotation_0C.y) {
                s32 difference =
                    (s32)(182.04445f *
                          track->samples_20[sample_index].rotation_0C.y) -
                    owner->saved_rotation_20C[1];
                if (difference > 0x8000) {
                    difference -= 0x10000;
                } else if (-difference > 0x8000) {
                    difference += 0x10000;
                }
                rotation_step.y = difference / duration;
            }
            if (3.402823466e+38F != track->samples_20[sample_index].rotation_0C.z) {
                s32 difference =
                    (s32)(182.04445f *
                          track->samples_20[sample_index].rotation_0C.z) -
                    owner->saved_rotation_20C[2];
                if (difference > 0x8000) {
                    difference -= 0x10000;
                } else if (-difference > 0x8000) {
                    difference += 0x10000;
                }
                rotation_step.z = difference / duration;
            }
            owner->rotation_044[0] += rotation_step.x;
            owner->rotation_044[1] += rotation_step.y;
            owner->rotation_044[2] += rotation_step.z;
        } else {
            {
              f32 target_rotation = track->samples_20[sample_index].rotation_0C.x;
              if (3.402823466e+38F != target_rotation) {
                s32 difference =
                    (s32)(182.04445f * target_rotation) -
                    (s32)(182.04445f *
                          track->samples_20[sample_index - 1].rotation_0C.x);
                if (difference > 0x8000) {
                    difference -= 0x10000;
                } else if (-difference > 0x8000) {
                    difference += 0x10000;
                }
                rotation_step.x = difference / duration;
              }
            }
            {
              f32 target_rotation = track->samples_20[sample_index].rotation_0C.y;
              if (3.402823466e+38F != target_rotation) {
                s32 difference =
                    (s32)(182.04445f * target_rotation) -
                    (s32)(182.04445f *
                          track->samples_20[sample_index - 1].rotation_0C.y);
                if (difference > 0x8000) {
                    difference -= 0x10000;
                } else if (-difference > 0x8000) {
                    difference += 0x10000;
                }
                rotation_step.y = difference / duration;
              }
            }
            {
              f32 target_rotation = track->samples_20[sample_index].rotation_0C.z;
              if (3.402823466e+38F != target_rotation) {
                s32 difference =
                    (s32)(182.04445f * target_rotation) -
                    (s32)(182.04445f *
                          track->samples_20[sample_index - 1].rotation_0C.z);
                if (difference > 0x8000) {
                    difference -= 0x10000;
                } else if (-difference > 0x8000) {
                    difference += 0x10000;
                }
                rotation_step.z = difference / duration;
              }
            }
            owner->rotation_044[0] += rotation_step.x;
            owner->rotation_044[1] += rotation_step.y;
            owner->rotation_044[2] += rotation_step.z;
        }
        actor_sync_collision_list(owner);
        child->frame_01A++;
        owner->saved_position_24C.x = owner->position_038.x;
        owner->saved_position_24C.y = owner->position_038.y;
        owner->saved_position_24C.z = owner->position_038.z;
        break;

    default:
        break;
    }

    actor_copy_motion_state(root, owner);
    return 1;
}

/* --- 0x801611BC: script command: play a target animation with an eased blend --- */

#define SCRIPT_CMD_ANIMATE_EASED_ROUTE(word) ((ActorRouteAnimationRateRoute *)HOST(word))

/*
 * Departure from the decomp: the actor (a 0x270-byte
 * payload) and its script state (actor +0x1D8, 0x320 bytes) keep their retail layout,
 * so the state slot, the state's target (+0x08, another actor) and its saved animation
 * (+0x90, a copy of the target's +0xE8) and the target's animation and resource slots
 * (+0xE8/+0xEC, previous +0xF0/+0xF4) hold guest addresses (guest.h). route_chain_list_word
 * returns the record chunk entry's guest address as a u32 (as its definition does),
 * which is stored and compared as it is; animations are read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

s32 script_cmd_animate_eased(ScriptCmdMoveTimedPathRoot *root, ScriptCmdAnimateEasedEvent *event) {
    ScriptCmdAnimateEasedChild *child = (ScriptCmdAnimateEasedChild *)HOST(root->child_1D8);
    ScriptCmdAnimateEasedOwner *owner = (ScriptCmdAnimateEasedOwner *)HOST(child->owner_08);

    switch (owner->state_168) {
    case 0: {
        f32 value;
        u32 id;

        id = event->id_1C;
        owner->current_id_170 = id;
        value = event->value_24;
        if (3.4028235e38f == value) {
            value = 1.0f;
        }
        if (0.0f == value) {
            return 0;
        }
        value = 1.0f / value;
        if (id == 0xFFFFFFFF) {
            owner->transition_previous_F0 = owner->transition_current_E8;
            owner->value_1A0 = owner->value_18C;
            owner->transition_current_E8 = 0;
            owner->value_18C = 0.0f;
            owner->value_190 = 0.0f;
            owner->flag_19C = 1;
            owner->changed_198 = 1;
            return 0;
        }
        if (actor_route_animation_rate(owner->current_id_170, owner,
                        value, event->duration_28) == 0) {
            return 0;
        }
        owner->value_1A8 = 0.0f;
        if (event->resource_20 == 0x7FFFFFFF) {
            owner->resource_previous_F4 = owner->resource_current_EC;
            owner->resource_current_EC = 0;
        } else {
            GuestPtr route = route_chain_list_word(owner, event->resource_20);
            if (route != owner->resource_current_EC) {
                owner->resource_previous_F4 = owner->resource_current_EC;
                owner->resource_current_EC = route;
            }
        }
        if ((event->flags_2C & 0xFFFF) == 1) {
            child->route_90 = owner->transition_current_E8;
            owner->previous_id_172 = owner->current_id_170;
            return 0;
        }
        owner->value_258 = 0.0f;
        owner->state_168 = 1;
        /* fall through */
    }
    case 1:
        owner->value_1A4 = easing_ratio(owner->value_258,
                                       event->duration_28,
                                       event->flags_2C >> 16);
        owner->value_258 += 1.0f;
        if (owner->value_1A4 >= 1.0f) {
            owner->flag_19C = 1;
            owner->value_1A4 = 0.0f;
            owner->state_168 = 2;
        } else {
            break;
        }
        /* fall through */
    case 2: {
        if (event->id_1C == 0x7FFFFFFF) {
            owner->value_18C = 0.0f;
        } else if (event->id_1C == 0x7FFFFFFE) {
            owner->value_18C = (f32)SCRIPT_CMD_ANIMATE_EASED_ROUTE(owner->transition_current_E8)->value_04 - 1.0f;
        }
        if (0.0f < owner->value_190) {
            {
                f32 limit = (f32)SCRIPT_CMD_ANIMATE_EASED_ROUTE(owner->transition_current_E8)->value_04 -
                            1.001f;
                if (owner->value_18C >= limit) {
                    owner->value_190 = 0.0f;
                    owner->value_18C =
                        (f32)SCRIPT_CMD_ANIMATE_EASED_ROUTE(owner->transition_current_E8)->value_04 -
                        1.0f;
                    return 0;
                }
            }
            {
                f32 limit = (f32)SCRIPT_CMD_ANIMATE_EASED_ROUTE(owner->transition_current_E8)->value_04 -
                            1.0f;
                if (owner->value_18C + owner->value_190 > limit) {
                    event->id_1C = 0x7FFFFFFE;
                }
            }
        } else {
            if (owner->value_18C < (f32)__fabs((f64)owner->value_190)) {
                if (0.0f != owner->value_18C) {
                    event->id_1C = 0x7FFFFFFF;
                } else {
                    owner->value_190 = 0.0f;
                    owner->value_18C = 0.0f;
                    return 0;
                }
            } else if (owner->value_18C + owner->value_190 <
                       0.0f) {
                event->id_1C = 0x7FFFFFFF;
            }
        }
        break;
    }
    default:
        break;
    }
    return 1;
}

/* --- 0x801614E0: script command: move the target along a keyed path --- */

/*
 * Departure from the decomp: the actor
 * (a 0x270-byte payload) and its script state (actor +0x1D8, 0x320 bytes) keep their
 * retail layout, so the state slot, the state's target (+0x08, another actor) and the
 * target's collision slot (+0x1B8, a ground_probe_state_new pool node) hold guest addresses
 * (guest.h), read through HOST(). The command's object (a heap block the script
 * handler fills) keeps the host view the decomp declares.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

s32 script_cmd_move_keyed_path(ScriptCmdMoveTimedPathRoot *root, ScriptCmdMoveKeyedPathTrack *track)
{
    ScriptCmdMoveTimedPathOwner *owner = (ScriptCmdMoveTimedPathOwner *)HOST(((ScriptCmdMoveTimedPathChild *)HOST(root->child_1D8))->owner_008);
    ScriptCmdMoveTimedPathChild *child = (ScriptCmdMoveTimedPathChild *)HOST(root->child_1D8);
    ScriptCmdMoveTimedPathHeightQuery fallback_query;
    ScriptCmdMoveTimedPathHeightQuery sample_query;
    PoseLinkStartIntVec rotation_step;
    f32 previous_height;
    s32 sample_index;
    s32 duration;
    s32 status;
    s32 active;

    if (child == 0) {
        active = 0;
    } else {
        status = child->mode_178;
        active = status == 1 || status == 3;
        active = (u32)(-active | active) >> 31;
    }
    if (active != 0) {
        return 0;
    }

    switch (owner->state_168) {
    case 0:
        child->sample_01C = 0;
        child->frame_01A = 0;
        owner->saved_position_24C.x = owner->position_038.x;
        owner->saved_position_24C.y = owner->position_038.y;
        owner->saved_position_24C.z = owner->position_038.z;
        owner->saved_rotation_20C[0] = owner->rotation_044[0];
        owner->saved_rotation_20C[1] = owner->rotation_044[1];
        owner->saved_rotation_20C[2] = owner->rotation_044[2];
        owner->saved_rotation_20C[0] &= 0xFFFF;
        owner->saved_rotation_20C[1] &= 0xFFFF;
        owner->saved_rotation_20C[2] &= 0xFFFF;
        actor_sync_collision_list(owner);
        owner->state_168 = 1;
        /* fall through */

    case 1:
        previous_height = owner->position_038.y;
        owner->prior_position_104.x = owner->position_038.x;
        owner->prior_position_104.y = owner->position_038.y;
        owner->prior_position_104.z = owner->position_038.z;
        owner->prior_rotation_110[0] = owner->rotation_044[0];
        owner->prior_rotation_110[1] = owner->rotation_044[1];
        owner->prior_rotation_110[2] = owner->rotation_044[2];

        sample_index = ((s32 (*)(void *, int, Vec3f *))keyed_path_sample)(track->resource_24, child->frame_01A,
                                   &owner->position_038);
        if (sample_index == -1) {
            owner->position_038.x =
                track->samples_20[track->sample_count_1C - 1].position_00.x;
            if (track->samples_20[track->sample_count_1C - 1].position_00.y !=
                1.1754944e-38f) {
                owner->position_038.y =
                    track->samples_20[track->sample_count_1C - 1].position_00.y;
            }
            owner->position_038.z =
                track->samples_20[track->sample_count_1C - 1].position_00.z;
            if (track->samples_20[track->sample_count_1C - 1].rotation_0C.x !=
                3.4028235e38f) {
                owner->rotation_044[0] = (s32)(
                    182.04445f *
                    track->samples_20[track->sample_count_1C - 1].rotation_0C.x);
            }
            if (track->samples_20[track->sample_count_1C - 1].rotation_0C.y !=
                3.4028235e38f) {
                owner->rotation_044[1] = (s32)(
                    182.04445f *
                    track->samples_20[track->sample_count_1C - 1].rotation_0C.y);
            }
            if (track->samples_20[track->sample_count_1C - 1].rotation_0C.z !=
                3.4028235e38f) {
                owner->rotation_044[2] = (s32)(
                    182.04445f *
                    track->samples_20[track->sample_count_1C - 1].rotation_0C.z);
            }

            if (track->samples_20[track->sample_count_1C - 1].position_00.y ==
                1.1754944e-38f) {
                s32 id = ground_snap_point_surface_id(&owner->position_038);
                if (owner->height_context_1B8 != 0) {
                    if (ground_floor_named_mesh(&owner->position_038,
                                    HOST(owner->height_context_1B8), 0xFFFF,
                                    (u16)id) == 0) {
                        owner->position_038.y = previous_height;
                    }
                } else {
                    fallback_query.position.x = owner->position_038.x;
                    fallback_query.position.y = owner->position_038.y;
                    fallback_query.position.z = owner->position_038.z;
                    if (ground_heights_below(0xFFFF, &fallback_query.position, 1) != 0) {
                        if (fallback_query.valid != 0) {
                            owner->position_038.y = fallback_query.height;
                        } else {
                            owner->position_038.y = previous_height;
                        }
                    }
                }
            }
            actor_sync_collision_list(owner);
            actor_copy_motion_state(root, owner);
            return 0;
        }

        if (sample_index != child->sample_01C) {
            child->sample_01C = sample_index;
        }
        if (track->samples_20[sample_index].position_00.y == 1.1754944e-38f) {
            s32 id = ground_snap_point_surface_id(&owner->position_038);
            if (owner->height_context_1B8 != 0) {
                if (ground_floor_named_mesh(&owner->position_038,
                                HOST(owner->height_context_1B8), 0xFFFF,
                                (u16)id) == 0) {
                    owner->position_038.y = previous_height;
                }
            } else {
                sample_query.position.x = owner->position_038.x;
                sample_query.position.y = owner->position_038.y;
                sample_query.position.z = owner->position_038.z;
                if (ground_heights_below(0xFFFF, &sample_query.position, 1) != 0) {
                    if (sample_query.valid != 0) {
                        owner->position_038.y = sample_query.height;
                    } else {
                        owner->position_038.y = previous_height;
                    }
                }
            }
        }

        rotation_step = keyed_path_rotation_step;
        duration = (s32)track->samples_20[sample_index].duration_18;
        if (duration == 0) {
            duration = 1;
        }

        if (sample_index == 0) {
            if (3.402823466e+38F !=
                track->samples_20[sample_index].rotation_0C.x) {
                s32 difference =
                    (s32)(182.04445f *
                          track->samples_20[sample_index].rotation_0C.x) -
                    owner->saved_rotation_20C[0];
                if (difference > 0x8000) {
                    difference -= 0x10000;
                } else if (-difference > 0x8000) {
                    difference += 0x10000;
                }
                rotation_step.x = difference / duration;
            }
            if (3.402823466e+38F !=
                track->samples_20[sample_index].rotation_0C.y) {
                s32 difference =
                    (s32)(182.04445f *
                          track->samples_20[sample_index].rotation_0C.y) -
                    owner->saved_rotation_20C[1];
                if (difference > 0x8000) {
                    difference -= 0x10000;
                } else if (-difference > 0x8000) {
                    difference += 0x10000;
                }
                rotation_step.y = difference / duration;
            }
            if (3.402823466e+38F !=
                track->samples_20[sample_index].rotation_0C.z) {
                s32 difference =
                    (s32)(182.04445f *
                          track->samples_20[sample_index].rotation_0C.z) -
                    owner->saved_rotation_20C[2];
                if (difference > 0x8000) {
                    difference -= 0x10000;
                } else if (-difference > 0x8000) {
                    difference += 0x10000;
                }
                rotation_step.z = difference / duration;
            }
            owner->rotation_044[0] += rotation_step.x;
            owner->rotation_044[1] += rotation_step.y;
            owner->rotation_044[2] += rotation_step.z;
        } else {
            {
                f32 target_rotation =
                    track->samples_20[sample_index].rotation_0C.x;
                if (3.402823466e+38F != target_rotation) {
                    s32 difference =
                        (s32)(182.04445f * target_rotation) -
                        (s32)(182.04445f *
                              track->samples_20[sample_index - 1].rotation_0C.x);
                    if (difference > 0x8000) {
                        difference -= 0x10000;
                    } else if (-difference > 0x8000) {
                        difference += 0x10000;
                    }
                    rotation_step.x = difference / duration;
                }
            }
            {
                f32 target_rotation =
                    track->samples_20[sample_index].rotation_0C.y;
                if (3.402823466e+38F != target_rotation) {
                    s32 difference =
                        (s32)(182.04445f * target_rotation) -
                        (s32)(182.04445f *
                              track->samples_20[sample_index - 1].rotation_0C.y);
                    if (difference > 0x8000) {
                        difference -= 0x10000;
                    } else if (-difference > 0x8000) {
                        difference += 0x10000;
                    }
                    rotation_step.y = difference / duration;
                }
            }
            {
                f32 target_rotation =
                    track->samples_20[sample_index].rotation_0C.z;
                if (3.402823466e+38F != target_rotation) {
                    s32 difference =
                        (s32)(182.04445f * target_rotation) -
                        (s32)(182.04445f *
                              track->samples_20[sample_index - 1].rotation_0C.z);
                    if (difference > 0x8000) {
                        difference -= 0x10000;
                    } else if (-difference > 0x8000) {
                        difference += 0x10000;
                    }
                    rotation_step.z = difference / duration;
                }
            }
            owner->rotation_044[0] += rotation_step.x;
            owner->rotation_044[1] += rotation_step.y;
            owner->rotation_044[2] += rotation_step.z;
        }
        actor_sync_collision_list(owner);
        child->frame_01A++;
        owner->saved_position_24C.x = owner->position_038.x;
        owner->saved_position_24C.y = owner->position_038.y;
        owner->saved_position_24C.z = owner->position_038.z;
        break;

    default:
        break;
    }

    actor_copy_motion_state(root, owner);
    return 1;
}

/* --- 0x80161C20: script command: play a target animation --- */

#define SCRIPT_CMD_ANIMATE_RESOURCE(word) ((ScriptCmdAnimateResource *)HOST(word))

/*
 * Departure from the decomp: the actor (a 0x270-byte
 * payload) and its script state (actor +0x1D8, 0x320 bytes) keep their retail layout,
 * so the state slot, the state's target (+0x08, another actor) and its saved animation
 * (+0x90, a copy of the target's +0xE8) and the target's animation and resource slots
 * (+0xE8/+0xEC, previous +0xF0/+0xF4) hold guest addresses (guest.h). route_chain_list_word
 * returns the record chunk entry's guest address as a u32 (as its definition does),
 * which is stored and compared as it is; animations are read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

s32 script_cmd_animate(ScriptCmdAnimateRoot *root, ScriptCmdAnimateEvent *event) {
    ScriptCmdAnimateContainer *container = (ScriptCmdAnimateContainer *)HOST(root->container_1D8);
    ScriptCmdAnimateState *state = (ScriptCmdAnimateState *)HOST(container->state_08);

    switch (state->state_168) {
    case 0: {
        u32 index;
        f32 duration;
        index = event->index_1C;
        state->index_170 = index;
        duration = event->duration_24;
        if (3.4028235e38f == duration) {
            duration = 1.0f;
        }
        if (0.0f == duration) {
            return 0;
        }
        duration = 1.0f / duration;
        if (index == 0xFFFFFFFF) {
            state->previous_F0 = state->current_E8;
            state->previous_phase_1A0 = state->phase_18C;
            state->current_E8 = 0;
            state->phase_18C = 0.0f;
            state->speed_190 = 0.0f;
            state->active_19C = 1;
            state->changed_198 = 1;
            return 0;
        }
        if (actor_route_animation_rate(state->index_170, state, duration, event->value_28) == 0) {
            return 0;
        }
        if (event->resource_20 == 0x7FFFFFFF) {
            state->previous_F4 = state->current_EC;
            state->current_EC = 0;
        } else {
            GuestPtr resource = route_chain_list_word(state, event->resource_20);
            if (resource != state->current_EC) {
                state->previous_F4 = state->current_EC;
                state->current_EC = resource;
            }
        }
        if (event->mode_2C == 1) {
            container->resource_90 = state->current_E8;
            state->previous_index_172 = state->index_170;
            return 0;
        }
        state->state_168 = 1;
        /* fall through */
    }
    case 1:
        if (state->active_19C != 1 && 0.0f != state->limit_1A8) {
            break;
        }
        state->state_168 = 2;
        /* fall through */
    case 2: {
        s32 index = event->index_1C;
        if (index == 0x7FFFFFFF) {
            state->phase_18C = 0.0f;
        } else if (index == 0x7FFFFFFE) {
            state->phase_18C = (f32)SCRIPT_CMD_ANIMATE_RESOURCE(state->current_E8)->value_04 - 1.0f;
        }

        if (0.0f < state->speed_190) {
            if (state->phase_18C >=
                (f32)SCRIPT_CMD_ANIMATE_RESOURCE(state->current_E8)->value_04 - 1.001f) {
                state->speed_190 = 0.0f;
                state->phase_18C = (f32)SCRIPT_CMD_ANIMATE_RESOURCE(state->current_E8)->value_04 - 1.0f;
                return 0;
            }
            if (state->phase_18C + state->speed_190 >
                (f32)SCRIPT_CMD_ANIMATE_RESOURCE(state->current_E8)->value_04 - 1.0f) {
                event->index_1C = 0x7FFFFFFE;
            }
        } else {
            if (state->phase_18C < (f32)__fabs((f64)state->speed_190)) {
                if (0.0f != state->phase_18C) {
                    event->index_1C = 0x7FFFFFFF;
                } else {
                    state->speed_190 = 0.0f;
                    state->phase_18C = 0.0f;
                    return 0;
                }
            } else if (state->phase_18C + state->speed_190 < 0.0f) {
                event->index_1C = 0x7FFFFFFF;
            }
        }
        break;
    }
    default:
        break;
    }

    return 1;
}

/* --- 0x80161F04: script command: end a matching pose link --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its script state (actor +0x1D8, 0x320
 * bytes) keep their retail layout, so the state slot and the state's target (+0x08,
 * another actor) are guest addresses read through HOST(), and the target's rotation
 * words +0xC0..+0xC8, which the decomp declares `void *` but only clears, are u32.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

s32 script_cmd_pose_link_end(ScriptCmdPoseLinkEndRoot *root, ScriptCmdPoseLinkEndEvent *event) {
    ScriptCmdPoseLinkEndChild *child = (ScriptCmdPoseLinkEndChild *)HOST(root->child_1d8);
    ScriptCmdPoseLinkEndOwner *owner = (ScriptCmdPoseLinkEndOwner *)HOST(child->owner_08);
    u32 valid;

    if (child == 0) {
        valid = 0;
    } else {
        s32 state = child->state_178;
        valid = 0;
        if (state == 1 || state == 3) {
            valid = 1;
        }
        valid = (-valid | valid) >> 31;
    }
    if ((s32)valid == 0) {
        return 0;
    }

    if (child->value_17c == event->value_18) {
        if (child->state_178 != 3) {
            return 0;
        }
        child->state_178 = 2;
        attached_actor_pose(root);
        child->state_178 = 0;
        owner->flag_16c = 0;
        {
            f32 zero = 0.0f;
            owner->value_b4 = zero;
            owner->value_b8 = zero;
            owner->value_bc = zero;
        }
        owner->value_c0 = 0;
        owner->value_c4 = 0;
        owner->value_c8 = 0;
    }
    return 0;
}

/* --- 0x80161FDC: script command: start a pose link --- */

/*
 * Departure from the decomp: the
 * actor (a 0x270-byte payload) and its script state (actor +0x1D8, 0x320 bytes) keep
 * their retail layout, so the state slot and the state's target (+0x08, another actor)
 * are guest addresses, read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

static inline f32 script_cmd_pose_link_start_Convert(f32 value) {
    s32 intermediate = (s32)value;
    return (f32)intermediate;
}

s32 script_cmd_pose_link_start(ScriptCmdPoseLinkStartRoot *root, ScriptCmdPoseLinkStartEvent *event) {
    ScriptCmdPoseLinkStartRoot *root_reg = root;
    ScriptCmdPoseLinkStartEvent *event_reg = event;
    ScriptCmdPoseLinkStartChild *child = (ScriptCmdPoseLinkStartChild *)HOST(root_reg->child_1D8);
    ScriptCmdPoseLinkStartOwner *owner = (ScriptCmdPoseLinkStartOwner *)HOST(child->owner_08);

    if (event_reg->id_18 != 0xFFFF && field_index_spawned_object(event_reg->id_18) == 0) {
        return 0;
    }

    child->state_178 = 1;
    child->value_17C = 0;
    child->value_17C |= event_reg->id_18;
    child->value_180 = event_reg->value_1C;

    child->scalar_184 = 3.4028235e38f == event_reg->scalar_20
                            ? 0.0f
                            : event_reg->scalar_20;
    child->scalar_188 = 3.4028235e38f == event_reg->scalar_24
                            ? 0.0f
                            : event_reg->scalar_24;
    child->scalar_18C = 3.4028235e38f == event_reg->scalar_28
                            ? 0.0f
                            : event_reg->scalar_28;

    {
        f32 angle;
        if (3.4028235e38f == event_reg->angle_2C) {
            angle = 0.0f;
        } else {
            angle = script_cmd_pose_link_start_Convert(182.04445f * event_reg->angle_2C);
        }
        child->angle_190 = (s32)angle;
    }
    {
        f32 angle;
        if (3.4028235e38f == event_reg->angle_30) {
            angle = 0.0f;
        } else {
            angle = script_cmd_pose_link_start_Convert(182.04445f * event_reg->angle_30);
        }
        child->angle_194 = (s32)angle;
    }
    {
        f32 angle;
        if (3.4028235e38f == event_reg->angle_34) {
            angle = 0.0f;
        } else {
            angle = script_cmd_pose_link_start_Convert(182.04445f * event_reg->angle_34);
        }
        child->angle_198 = (s32)angle;
    }

    owner->flag_16C = 1;
    attached_actor_pose(root_reg);
    return 0;
}

/* --- 0x801621D4: script command: jump along an arc --- */

#define SCRIPT_CMD_JUMP_ARC_ROUTE(word) ((Route *)HOST(word))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its script state (actor
 * +0x1D8, 0x320 bytes) keep their retail layout, so the state slot, the state's target
 * (+0x08, another actor) and the target's animation and resource slots (+0xE8/+0xEC,
 * previous +0xF0/+0xF4), collision slot (+0x1B8, a ground_probe_state_new pool node) and volume
 * list slot (+0x1BC, collision_list_from_tree) hold guest addresses (guest.h), read through HOST().
 * route_chain_list_word returns the record chunk entry's guest address as a u32 (as its
 * definition does), which is stored and compared as it is. The state's +0x190 is a
 * word. The command's object (a heap block the script handler fills) keeps the host
 * view the decomp declares.
 * The destination is a curve entry, which keeps its retail 0x30-byte stride; its
 * gate word (+0x2C) is 4 bytes. The config is the 0x90-byte payload script_cmd_jump_to_actor fills
 * from the script at retail offsets, all 4-byte words: its gate words at +0x2C and
 * +0x5C are flags (1), not pointers. The decomp's `void *` there moved the height,
 * the destination and every later field on the host, so the jump read a height of 0
 * and a destination of (0, 0, FLT_MAX), its arc's pow() of a negative base gave NaN,
 * and Vyse's rope slide in the opening (actor 3000) drew at a NaN position.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

static inline s32 child_busy(Child *child)
{
    return (child->mode_178 == 1 || child->mode_178 == 3) != 0;
}

/*
 * script_cmd_jump_arc: script command handler: jumps an actor along an arc to a destination.
 *
 * Game: scripted jumps and slides, such as Vyse's rope slide in the opening (actor 3000).
 * In: root, the actor running the script (script state +0x1D8, target +0x08); event, the
 *   command's object, holding the 0x90-byte payload script_cmd_jump_to_actor fills (gate words +0x2C and
 *   +0x5C, height, destination).
 * Out: 0 while the child is busy or at the end (state 7), else 1.
 * Side effects: moves the target along the arc (`|elapsed - duration|^2.4`), faces it to the
 *   destination, starts its motion segments.
 * Confirmed: the rope slide drew at a NaN position while the payload's flag words were read
 *   as pointers (the development notes, "A script command's parser and its handler must
 *   agree on the payload's widths").
 */
s32 script_cmd_jump_arc(ScriptCmdMoveTimedPathRoot *root, Event *event)
{
    Child *child;
    Owner *owner;
    s32 active;

    child = (Child *)HOST(root->child_1D8);
    owner = (Owner *)HOST(child->owner_008);

    active = child == 0 ? 0 : child_busy(child);
    if (active != 0) {
        return 0;
    }

    owner->prior_position_104.x = owner->position_038.x;
    owner->prior_position_104.y = owner->position_038.y;
    owner->prior_position_104.z = owner->position_038.z;
    owner->prior_rotation_110[0] = owner->rotation_044[0];
    owner->prior_rotation_110[1] = owner->rotation_044[1];
    owner->prior_rotation_110[2] = owner->rotation_044[2];

    switch (owner->state_168) {
    case 0: {
        s32 use_owner_height;
        PoseLinkStartIntVec angles;
        Vec3f target;
        f32 height_gap;
        f32 positive_time;
        f32 negative_base;
        f32 negative_time;
        f32 frame_count;

        actor_angle_deltas_discard(root);

        if (3.4028235e38f == event->config_38->position_00.x) {
            event->config_38->position_00.x = owner->position_038.x;
        } else {
            owner->position_038.x = event->config_38->position_00.x;
        }
        if (3.4028235e38f == event->config_38->position_00.z) {
            event->config_38->position_00.z = owner->position_038.z;
        } else {
            owner->position_038.z = event->config_38->position_00.z;
        }
        if (3.4028235e38f == event->config_38->position_00.y) {
            event->config_38->position_00.y = owner->position_038.y;
        } else {
            owner->position_038.y = event->config_38->position_00.y;
        }
        if (1.1754944e-38f == event->config_38->position_00.y &&
            (event->config_38->collision_28 == 0xFFFFFFFF ||
             event->config_38->collision_28 == 0x7FFFFFFF)) {
            owner->position_038.y = event->config_38->position_00.y;
        }

        switch (event->config_38->collision_28) {
        case -1:
            break;
        case 0x7FFFFFFF:
            event->config_38->collision_28 =
                ground_snap_point_surface_id(&owner->position_038);
            if (owner->height_context_1B8 != 0) {
                ground_floor_named_mesh(
                    &owner->position_038, HOST(owner->height_context_1B8),
                    0xFFFF, (u16)event->config_38->collision_28);
            }
            break;
        default:
            if (owner->height_context_1B8 != 0) {
                ground_floor_named_mesh(
                    &owner->position_038, HOST(owner->height_context_1B8),
                    0xFFFF, (u16)event->config_38->collision_28);
            }
            break;
        }

        event->destination_34->position_00.x =
            event->config_38->destination_60.x;
        event->destination_34->position_00.y =
            event->config_38->destination_60.y;
        event->destination_34->position_00.z =
            event->config_38->destination_60.z;
        event->destination_34->field_18 = event->config_38->field_48;
        event->destination_34->route_1C = event->config_38->next_route_4C;
        event->destination_34->secondary_20 =
            event->config_38->next_secondary_50;
        event->destination_34->duration_24 =
            event->config_38->next_duration_54;
        event->destination_34->collision_28 =
            event->config_38->destination_collision_88;
        event->destination_34->gate_2C = event->config_38->gate_5C;

        target.x = event->destination_34->position_00.x;
        use_owner_height =
            3.4028235e38f == event->destination_34->position_00.y ||
            1.1754944e-38f == event->destination_34->position_00.y;
        target.y = use_owner_height != 0
                       ? owner->position_038.y
                       : event->destination_34->position_00.y;
        target.z = event->destination_34->position_00.z;

        switch (event->destination_34->collision_28) {
        case -1:
            break;
        case 0x7FFFFFFF:
            event->destination_34->collision_28 = ground_snap_point_surface_id(&target);
            if (owner->height_context_1B8 != 0) {
                ground_floor_named_mesh(
                    &target, HOST(owner->height_context_1B8), 0xFFFF,
                    (u16)event->destination_34->collision_28);
            }
            break;
        default:
            if (owner->height_context_1B8 != 0) {
                ground_floor_named_mesh(
                    &target, HOST(owner->height_context_1B8), 0xFFFF,
                    (u16)event->destination_34->collision_28);
            }
            break;
        }

        event->destination_34->position_00.y = target.y;
        points_to_rotation(&owner->position_038, &target, &angles);
        owner->rotation_044[1] = angles.y;
        if (owner->height_context_1B8 != 0) {
            ground_floor_named_mesh(&owner->position_038,
                        HOST(owner->height_context_1B8), 0xFFFF,
                        (u16)event->config_38->collision_28);
        }
        actor_sync_collision_list(owner);

        child->sample_01C = 0;
        child->frame_01A = 0;
        frame_count = (f32)event->config_38->frame_count_58;

        if (event->config_38->height_34 <
                event->destination_34->position_00.y ||
            event->config_38->height_34 < owner->position_038.y) {
            event->config_38->height_34 =
                event->destination_34->position_00.y > owner->position_038.y
                    ? event->destination_34->position_00.y
                    : event->config_38->height_34;
        }
        if (event->destination_34->position_00.y > owner->position_038.y) {
            height_gap = event->config_38->height_34 -
                         event->destination_34->position_00.y;
        } else {
            height_gap =
                event->config_38->height_34 - owner->position_038.y;
        }

        event->height_delta_30 =
            event->destination_34->position_00.y - owner->position_038.y;
        positive_time =
            (f32)fn_802629F0(
                (2.0f *
                 (height_gap +
                  (f32)__fabs((f64)event->height_delta_30))) /
                    0.49f,
                0.4166666567325592);
        negative_base =
            (2.0f * height_gap) / 0.49f;
        negative_time =
            (f32)fn_802629F0(negative_base, 0.4166666567325592);
        event->duration_24 = negative_time + positive_time;

        if (event->config_38->frame_count_58 == 0x7FFFFFFF) {
            fn_802629F0(owner->position_038.x -
                            event->destination_34->position_00.x,
                        2.0);
            fn_802629F0(owner->position_038.z -
                            event->destination_34->position_00.z,
                        2.0);
            frame_count = 1.6f * event->duration_24;
            event->config_38->frame_count_58 =
                fn_8025A1A4((f32)fn_802623AC((f64)frame_count));
        }
        event->step_28 = event->duration_24 / frame_count;

        event->duration_24 =
            0.0f > event->height_delta_30
                ? (f32)fn_802629F0(negative_base, 0.4166666567325592)
                : (f32)fn_802629F0(
                      (2.0f *
                       (height_gap +
                        (f32)__fabs((f64)event->height_delta_30))) /
                          0.49f,
                      0.4166666567325592);
        event->height_delta_30 =
            event->destination_34->position_00.y > owner->position_038.y
                ? event->destination_34->position_00.y
                : owner->position_038.y;
        event->elapsed_20 = 0.0f;
        event->vertical_step_2C = 0.0f;
        owner->saved_position_24C.x = owner->position_038.x;
        owner->saved_position_24C.y = owner->position_038.y;
        owner->saved_position_24C.z = owner->position_038.z;
        if (owner->field_1BC != 0) {
            collision_list_update_world(HOST(owner->field_1BC));
        }
        owner->state_168 = 1;
        /* fall through */
    }
    case 1: {
        s32 index = event->config_38->route_1C;
        f32 speed;
        owner->index_170 = index;
        if (3.4028235e38f == event->config_38->duration_24) {
            speed = 1.0f;
        } else {
            speed = event->config_38->duration_24;
        }
        if (0.0f == speed) {
            owner->state_168 = 3;
            break;
        }
        speed = 1.0f / speed;

        if (index == 0xFFFFFFFF) {
            owner->previous_F0 = owner->current_E8;
            owner->previous_phase_1A0 = owner->phase_18C;
            owner->current_E8 = 0;
            owner->phase_18C = 0.0f;
            owner->speed_190 = 0.0f;
            owner->active_19C = 1;
            owner->changed_198 = 1;
        } else if (index == 0x7FFFFFFF) {
            actor_route_animation_if_new(0xFF, owner, speed);
        } else {
            actor_route_animation_if_new(index, owner, speed);
        }

        index = event->config_38->secondary_20;
        if (index == 0x7FFFFFFF) {
            owner->previous_F4 = owner->current_EC;
            owner->current_EC = 0;
        } else {
            GuestPtr route = route_chain_list_word(owner, index);
            if (route != owner->current_EC) {
                owner->previous_F4 = owner->current_EC;
                owner->current_EC = route;
            }
        }
        if (owner->current_E8 == 0) {
            owner->state_168 = 3;
        } else {
            owner->state_168 = 2;
        }
        /* fall through */
    }
    case 2: {
        s32 index = event->config_38->route_1C;
        if (index == 0x7FFFFFFF) {
            owner->phase_18C = 0.0f;
        } else if (index == 0x7FFFFFFE) {
            owner->phase_18C =
                (f32)SCRIPT_CMD_JUMP_ARC_ROUTE(owner->current_E8)->count_04 - 1.0f;
        }
        if (0.0f < owner->speed_190) {
            if (owner->phase_18C >=
                (f32)SCRIPT_CMD_JUMP_ARC_ROUTE(owner->current_E8)->count_04 - 1.001f) {
                owner->speed_190 = 0.0f;
                owner->state_168 = 3;
                break;
            }
            if (owner->phase_18C + owner->speed_190 >
                (f32)SCRIPT_CMD_JUMP_ARC_ROUTE(owner->current_E8)->count_04 - 1.0f) {
                event->config_38->route_1C = 0x7FFFFFFE;
            }
        } else {
            if (owner->phase_18C <
                (f32)__fabs((f64)owner->speed_190)) {
                if (0.0f != owner->phase_18C) {
                    event->config_38->route_1C = 0x7FFFFFFF;
                } else {
                    owner->speed_190 = 0.0f;
                    owner->state_168 = 3;
                    break;
                }
            } else if (owner->phase_18C + owner->speed_190 <
                       0.0f) {
                event->config_38->route_1C = 0x7FFFFFFF;
            }
        }
        break;
    }
    case 3: {
        s32 index = event->config_38->next_route_4C;
        f32 speed;
        owner->index_170 = index;
        if (3.4028235e38f == event->config_38->next_duration_54) {
            speed = 1.0f;
        } else {
            speed = event->config_38->next_duration_54;
        }
        if (0.0f != speed) {
            speed = 1.0f / speed;
        }
        if (index == 0xFFFFFFFF) {
            owner->previous_F0 = owner->current_E8;
            owner->previous_phase_1A0 = owner->phase_18C;
            owner->current_E8 = 0;
            owner->phase_18C = 0.0f;
            owner->speed_190 = 0.0f;
            owner->active_19C = 1;
            owner->changed_198 = 1;
        } else if (index == 0x7FFFFFFF) {
            actor_route_animation_if_new(0xFF, owner, speed);
        } else {
            actor_route_animation_if_new(index, owner, speed);
        }
        index = event->config_38->next_secondary_50;
        if (index == 0x7FFFFFFF) {
            owner->previous_F4 = owner->current_EC;
            owner->current_EC = 0;
        } else {
            GuestPtr route = route_chain_list_word(owner, index);
            if (route != owner->current_EC) {
                owner->previous_F4 = owner->current_EC;
                owner->current_EC = route;
            }
        }
        owner->state_168 = 4;
        /* fall through */
    }
    case 4:
        if ((u32)(s32)child->frame_01A > event->config_38->frame_count_58) {
            owner->position_038.x = event->destination_34->position_00.x;
            owner->position_038.y = event->destination_34->position_00.y;
            owner->position_038.z = event->destination_34->position_00.z;
            if (event->destination_34->collision_28 != 0xFFFFFFFF &&
                owner->height_context_1B8 != 0) {
                ground_floor_named_mesh(&owner->position_038,
                            HOST(owner->height_context_1B8), 0xFFFF,
                            (u16)event->destination_34->collision_28);
            }
            actor_sync_collision_list(owner);
            owner->state_168 = 5;
            break;
        }

        if (child->frame_01A != 0) {
            f32 eased;
            f64 distance;
            event->elapsed_20 += event->step_28;
            distance = __fabs(event->elapsed_20 - event->duration_24);
            eased = (f32)fn_802629F0((f32)distance, 2.4000000953674316);
            event->vertical_step_2C =
                0.5f * (0.49f * eased);
            owner->position_038.x +=
                (event->destination_34->position_00.x -
                 event->config_38->position_00.x) /
                (f32)event->config_38->frame_count_58;
            owner->position_038.z +=
                (event->destination_34->position_00.z -
                 event->config_38->position_00.z) /
                (f32)event->config_38->frame_count_58;
            owner->position_038.y =
                event->config_38->height_34 - event->vertical_step_2C;
        }
        actor_sync_collision_list(owner);
        child->frame_01A++;
        owner->saved_position_24C.x = owner->position_038.x;
        owner->saved_position_24C.y = owner->position_038.y;
        owner->saved_position_24C.z = owner->position_038.z;
        break;

    case 5: {
        s32 index = event->config_38->final_route_7C;
        f32 speed;
        owner->index_170 = index;
        if (3.4028235e38f == event->config_38->final_duration_84) {
            speed = 1.0f;
        } else {
            speed = event->config_38->final_duration_84;
        }
        if (0.0f == speed) {
            owner->speed_190 = 0.0f;
            owner->state_168 = 7;
            break;
        }
        speed = 1.0f / speed;
        if (index == 0xFFFFFFFF) {
            owner->previous_F0 = owner->current_E8;
            owner->previous_phase_1A0 = owner->phase_18C;
            owner->current_E8 = 0;
            owner->phase_18C = 0.0f;
            owner->speed_190 = 0.0f;
            owner->active_19C = 1;
            owner->changed_198 = 1;
        } else if (index == 0x7FFFFFFF) {
            actor_route_animation_if_new(0xFF, owner, speed);
        } else {
            actor_route_animation_if_new(index, owner, speed);
        }
        index = event->config_38->final_secondary_80;
        if (index == 0x7FFFFFFF) {
            owner->previous_F4 = owner->current_EC;
            owner->current_EC = 0;
        } else {
            GuestPtr route = route_chain_list_word(owner, index);
            if (route != owner->current_EC) {
                owner->previous_F4 = owner->current_EC;
                owner->current_EC = route;
            }
        }
        if (owner->current_E8 == 0) {
            owner->state_168 = 7;
        } else {
            event->config_38->route_1C = 0;
            owner->state_168 = 6;
        }
        /* fall through */
    }
    case 6:
        if (event->config_38->route_1C == 0x7FFFFFFF) {
            owner->phase_18C = 0.0f;
        } else if (event->config_38->route_1C == 0x7FFFFFFE) {
            owner->phase_18C =
                (f32)SCRIPT_CMD_JUMP_ARC_ROUTE(owner->current_E8)->count_04 - 1.0f;
        }
        if (0.0f < owner->speed_190) {
            if (owner->phase_18C >=
                (f32)SCRIPT_CMD_JUMP_ARC_ROUTE(owner->current_E8)->count_04 - 1.001f) {
                owner->speed_190 = 0.0f;
                owner->state_168 = 7;
                break;
            }
            if (owner->phase_18C + owner->speed_190 >
                (f32)SCRIPT_CMD_JUMP_ARC_ROUTE(owner->current_E8)->count_04 - 1.0f) {
                event->config_38->route_1C = 0x7FFFFFFE;
            }
        } else {
            if (owner->phase_18C <
                (f32)__fabs((f64)owner->speed_190)) {
                if (0.0f != owner->phase_18C) {
                    event->config_38->route_1C = 0x7FFFFFFF;
                } else {
                    owner->speed_190 = 0.0f;
                    owner->state_168 = 7;
                }
            } else if (owner->phase_18C + owner->speed_190 <
                       0.0f) {
                event->config_38->route_1C = 0x7FFFFFFF;
            }
        }
        break;

    case 7:
        actor_copy_motion_state(root, owner);
        return 0;
    default:
        break;
    }

    actor_copy_motion_state(root, owner);
    return 1;
}

/* --- 0x80162F24: script command: move the target along a path while animating --- */

#define SCRIPT_CMD_MOVE_PATH_ANIMATING_ANIMATION(word) ((ScriptCmdMovePathAnimatingAnimation *)HOST(word))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its script state (actor
 * +0x1D8, 0x320 bytes) keep their retail layout, so the state slot, the state's target
 * (+0x08, another actor) and loop animation (+0x90, stored into the target's +0xE8),
 * and the target's animation and resource slots (+0xE8/+0xEC, previous +0xF0/+0xF4),
 * collision slot (+0x1B8, a ground_probe_state_new pool node) and volume list slot (+0x1BC,
 * collision_list_from_tree) hold guest addresses (guest.h), read through HOST(). route_chain_list_word
 * returns the record chunk entry's guest address as a u32 (as its definition does),
 * which is stored and compared as it is. The command's object and its path (heap
 * blocks the script handler fills) keep the host views the decomp declares.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

static inline s32 script_cmd_move_path_animating_child_busy(ScriptCmdMovePathAnimatingChild *child)
{
    return (child->mode_178 == 1 || child->mode_178 == 3) != 0;
}

s32 script_cmd_move_path_animating(ScriptCmdMoveTimedPathRoot *root, ScriptCmdMovePathAnimatingTrack *track)
{
    ScriptCmdMovePathAnimatingOwner *owner;
    s32 index;
    ScriptCmdMovePathAnimatingChild *child;
    s32 offset;
    f32 divisor;
    f32 raw_divisor;
    u32 selector;
    u32 event;
    ScriptCmdMoveTimedPathHeightQuery query;
    ScriptCmdMoveTimedPathHeightQuery target_query;
    PoseLinkStartIntVec rotation;
    PoseLinkStartIntVec facing;
    Vec3f target;
    f32 previous_height;
    s32 active;

    owner = (ScriptCmdMovePathAnimatingOwner *)HOST(((ScriptCmdMovePathAnimatingChild *)HOST(root->child_1D8))->owner_008);
    child = (ScriptCmdMovePathAnimatingChild *)HOST(root->child_1D8);
    active = child == 0 ? 0 : script_cmd_move_path_animating_child_busy(child);
    if (active != 0) {
        return 0;
    }

    switch (owner->state_168) {
    case 0:
        child->sample_01C = 0;
        child->frame_01A = 0;
        offset = (s32)track->samples_20[0].mode_18;
        raw_divisor = track->samples_20[0].divisor_24;
        if (3.4028235e38f == raw_divisor) {
            raw_divisor = 1.0f;
        }
        divisor = raw_divisor;
        if (0.0f != raw_divisor) {
            divisor = 1.0f / raw_divisor;
        }
        selector = track->samples_20[0].selector_1C;
        if (selector == 0xFFFFFFFF) {
            owner->previous_animation_0F0 = owner->animation_0E8;
            owner->previous_frame_1A0 = owner->frame_18C;
            owner->animation_0E8 = 0;
            owner->frame_18C = 0.0f;
            owner->speed_190 = 0.0f;
            owner->stopped_19C = 1;
            owner->changed_198 = 1;
        } else if (selector == 0x7FFFFFFF) {
            actor_route_animation_if_new(0xFF, owner, divisor);
        } else {
            actor_route_animation_if_new(selector, owner, divisor);
        }
        if (track->samples_20[0].resource_20 == 0x7FFFFFFF) {
            owner->previous_resource_0F4 = owner->resource_0EC;
            owner->resource_0EC = 0;
        } else {
            GuestPtr resource = route_chain_list_word(owner, track->samples_20[0].resource_20);
            if (resource != owner->resource_0EC) {
                owner->previous_resource_0F4 = owner->resource_0EC;
                owner->resource_0EC = resource;
            }
        }
        if (offset == 0 || offset == 1) {
            owner->position_038.x = track->samples_20[0].position_00.x;
            owner->position_038.z = track->samples_20[0].position_00.z;
        }
        event = track->samples_20[0].event_28;
        if (event != 0x7FFFFFFF && event != 0xFFFFFFFF) {
            actor_snap_to_named_floor(owner, event);
        }
        owner->saved_position_24C.x = owner->position_038.x;
        owner->saved_position_24C.y = owner->position_038.y;
        owner->saved_position_24C.z = owner->position_038.z;
        if (owner->effect_1BC != 0) {
            collision_list_update_world(HOST(owner->effect_1BC));
        }
        owner->state_168 = 1;
    case 1:
        previous_height = owner->position_038.y;
        owner->prior_position_104.x = owner->position_038.x;
        owner->prior_position_104.y = owner->position_038.y;
        owner->prior_position_104.z = owner->position_038.z;
        owner->prior_rotation_110[0] = owner->rotation_044[0];
        owner->prior_rotation_110[1] = owner->rotation_044[1];
        owner->prior_rotation_110[2] = owner->rotation_044[2];
        index = ((s32 (*)(ScriptCmdMovePathAnimatingPath *, int, Vec3f *))keyed_path_sample)(track->path_24, child->frame_01A, &owner->position_038);
        if (index == -1) {
            owner->position_038.x = track->samples_20[track->sample_count_1C - 1].position_00.x;
            if (1.1754944e-38f != track->samples_20[track->sample_count_1C - 1].position_00.y) {
                owner->position_038.y = track->samples_20[track->sample_count_1C - 1].position_00.y;
            }
            owner->position_038.z = track->samples_20[track->sample_count_1C - 1].position_00.z;
            points_to_rotation(&owner->saved_position_24C, &owner->position_038, (PoseLinkStartIntVec *)owner->rotation_044);
            actor_sync_collision_list(owner);
            event = track->samples_20[track->sample_count_1C - 1].event_28;
            if (event != 0x7FFFFFFF && event != 0xFFFFFFFF) {
                actor_snap_to_named_floor(owner, event);
            }
            if (child->loop_090 == 0) {
                owner->speed_190 = 0.0f;
            } else {
                actor_switch_animation(SCRIPT_CMD_MOVE_PATH_ANIMATING_ANIMATION(child->loop_090), owner, owner->speed_190, 5.0f);
            }
            actor_copy_motion_state(root, owner);
            return 0;
        }
        if (index != child->sample_01C) {
            if (3.4028235e38f == track->samples_20[index].divisor_24) {
                divisor = 1.0f;
            } else {
                divisor = track->samples_20[index].divisor_24;
            }
            if (0.0f != divisor) {
                divisor = 1.0f / divisor;
            }
            selector = track->samples_20[index].selector_1C;
            if (selector == 0xFFFFFFFF) {
                owner->previous_animation_0F0 = owner->animation_0E8;
                owner->previous_frame_1A0 = owner->frame_18C;
                owner->animation_0E8 = 0;
                owner->frame_18C = 0.0f;
                owner->speed_190 = 0.0f;
                owner->stopped_19C = 1;
                owner->changed_198 = 1;
            } else if (selector == 0x7FFFFFFF) {
                actor_route_animation_if_new(0xFF, owner, divisor);
            } else {
                actor_route_animation_if_new(selector, owner, divisor);
            }
            if (track->samples_20[index].resource_20 == 0x7FFFFFFF) {
                owner->previous_resource_0F4 = owner->resource_0EC;
                owner->resource_0EC = 0;
            } else {
                GuestPtr resource = route_chain_list_word(owner, track->samples_20[index].resource_20);
                if (resource != owner->resource_0EC) {
                    owner->previous_resource_0F4 = owner->resource_0EC;
                    owner->resource_0EC = resource;
                }
            }
            event = track->samples_20[index].event_28;
            if (event != 0x7FFFFFFF && event != 0xFFFFFFFF) {
                actor_snap_to_named_floor(owner, event);
            }
            child->sample_01C = index;
        }
        if (1.1754944e-38f == track->samples_20[index].position_00.y && track->samples_20[index].event_28 != 0xFFFFFFFF) {
            if (owner->height_context_1B8 != 0) {
                if (ground_floor_position(&owner->position_038, HOST(owner->height_context_1B8)) == 0) {
                    owner->position_038.y = previous_height;
                }
            } else {
                query.position.x = owner->position_038.x;
                query.position.y = owner->position_038.y;
                query.position.z = owner->position_038.z;
                if (ground_heights_below(0xFFFF, &query, 1) != 0) {
                    if (query.valid != 0) {
                        owner->position_038.y = query.height;
                    } else {
                        owner->position_038.y = previous_height;
                    }
                }
            }
        }
        if (child->frame_01A != 0) {
            points_to_rotation(&owner->saved_position_24C, &owner->position_038, &rotation);
            owner->rotation_044[0] = rotation.x;
            owner->rotation_044[1] = rotation.y;
            owner->rotation_044[2] = rotation.z;
        } else {
            target.x = track->path_24->points_0C[index + 1]->x;
            target.y = track->path_24->points_0C[index + 1]->y;
            target.z = track->path_24->points_0C[index + 1]->z;
            if (1.1754944e-38f == track->path_24->points_0C[index]->y) {
                if (owner->height_context_1B8 != 0) {
                    if (ground_floor_position(&owner->position_038, HOST(owner->height_context_1B8)) == 0) {
                        target.y = previous_height;
                    }
                } else {
                    target_query.position.x = owner->position_038.x;
                    target_query.position.y = owner->position_038.y;
                    target_query.position.z = owner->position_038.z;
                    if (ground_heights_below(0xFFFF, &target_query, 1) != 0) {
                        if (target_query.valid != 0) {
                            target.y = target_query.height;
                        } else {
                            target.y = previous_height;
                        }
                    }
                }
            }
            points_to_rotation(&owner->position_038, &target, &facing);
            owner->rotation_044[1] = facing.y;
        }
        actor_sync_collision_list(owner);
        child->frame_01A++;
        owner->saved_position_24C.x = owner->position_038.x;
        owner->saved_position_24C.y = owner->position_038.y;
        owner->saved_position_24C.z = owner->position_038.z;
        if (track->samples_20[index].hold_2C == 0) {
            if (0.0f < owner->speed_190) {
                if (owner->frame_18C >= (f32)SCRIPT_CMD_MOVE_PATH_ANIMATING_ANIMATION(owner->animation_0E8)->frame_count_04 - 1.001f) {
                    if (child->loop_090 == 0) {
                        owner->speed_190 = 0.0f;
                    } else {
                        owner->animation_0E8 = child->loop_090;
                    }
                } else if (owner->frame_18C + owner->speed_190 >
                           (f32)SCRIPT_CMD_MOVE_PATH_ANIMATING_ANIMATION(owner->animation_0E8)->frame_count_04 - 1.0f) {
                    track->samples_20[index].selector_1C = 0x7FFFFFFE;
                }
            } else if (owner->frame_18C < (f32)__fabs(owner->speed_190)) {
                if (0.0f != owner->frame_18C) {
                    track->samples_20[index].selector_1C = 0x7FFFFFFF;
                } else if (child->loop_090 == 0) {
                    owner->speed_190 = 0.0f;
                } else {
                    owner->animation_0E8 = child->loop_090;
                }
            } else if (owner->frame_18C + owner->speed_190 < 0.0f) {
                track->samples_20[index].selector_1C = 0x7FFFFFFF;
            }
        }
        break;
    }
    actor_copy_motion_state(root, owner);
    return 1;
}

/* --- 0x80163680: script command: move the target along a path, animation by sample --- */

#define SCRIPT_CMD_MOVE_PATH_SAMPLED_ANIMATION(word) ((ScriptCmdMovePathAnimatingAnimation *)HOST(word))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its script state (actor
 * +0x1D8, 0x320 bytes) keep their retail layout, so the state slot, the state's target
 * (+0x08, another actor) and loop animation (+0x90, stored into the target's +0xE8),
 * and the target's animation and resource slots (+0xE8/+0xEC, previous +0xF0/+0xF4),
 * collision slot (+0x1B8, a ground_probe_state_new pool node) and volume list slot (+0x1BC,
 * collision_list_from_tree) hold guest addresses (guest.h), read through HOST(). route_chain_list_word
 * returns the record chunk entry's guest address as a u32 (as its definition does),
 * which is stored and compared as it is. The command's object and its path (heap
 * blocks the script handler fills) keep the host views the decomp declares.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

static inline void script_cmd_move_path_sampled_start_segment(ScriptCmdMovePathAnimatingOwner *owner, ScriptCmdMovePathAnimatingTrack *track, s32 index)
{
    f32 divisor;
    u32 selector;

    if (3.4028235e38f == track->samples_20[index].divisor_24) {
        divisor = 1.0f;
    } else {
        divisor = track->samples_20[index].divisor_24;
    }
    if (0.0f != divisor) {
        divisor = 1.0f / divisor;
    }
    selector = track->samples_20[index].selector_1C;
    if (selector == 0xFFFFFFFF) {
        owner->previous_animation_0F0 = owner->animation_0E8;
        owner->previous_frame_1A0 = owner->frame_18C;
        owner->animation_0E8 = 0;
        owner->frame_18C = 0.0f;
        owner->speed_190 = 0.0f;
        owner->stopped_19C = 1;
        owner->changed_198 = 1;
    } else if (selector == 0x7FFFFFFF) {
        actor_route_animation_if_new(0xFF, owner, divisor);
    } else {
        actor_route_animation_if_new(selector, owner, divisor);
    }
    if (track->samples_20[index].resource_20 == 0x7FFFFFFF) {
        owner->previous_resource_0F4 = owner->resource_0EC;
        owner->resource_0EC = 0;
    } else {
        GuestPtr resource = route_chain_list_word(owner, track->samples_20[index].resource_20);
        if (resource != owner->resource_0EC) {
            owner->previous_resource_0F4 = owner->resource_0EC;
            owner->resource_0EC = resource;
        }
    }
}

static inline s32 script_cmd_move_path_sampled_child_busy(ScriptCmdMovePathAnimatingChild *child)
{
    return (child->mode_178 == 1 || child->mode_178 == 3) != 0;
}

s32 script_cmd_move_path_sampled(ScriptCmdMoveTimedPathRoot *root, ScriptCmdMovePathAnimatingTrack *track)
{
    ScriptCmdMovePathAnimatingOwner *owner;
    s32 index;
    ScriptCmdMovePathAnimatingChild *child;
    u32 event;
    ScriptCmdMoveTimedPathHeightQuery query;
    ScriptCmdMoveTimedPathHeightQuery target_query;
    PoseLinkStartIntVec rotation;
    PoseLinkStartIntVec facing;
    Vec3f target;
    f32 previous_height;
    s32 active;

    owner = (ScriptCmdMovePathAnimatingOwner *)HOST(((ScriptCmdMovePathAnimatingChild *)HOST(root->child_1D8))->owner_008);
    child = (ScriptCmdMovePathAnimatingChild *)HOST(root->child_1D8);
    active = child == 0 ? 0 : script_cmd_move_path_sampled_child_busy(child);
    if (active != 0) {
        return 0;
    }

    switch (owner->state_168) {
    case 0:
        child->sample_01C = 0;
        child->frame_01A = 0;
        script_cmd_move_path_sampled_start_segment(owner, track, 0);
        event = track->samples_20[0].event_28;
        if (event != 0x7FFFFFFF && event != 0xFFFFFFFF) {
            actor_snap_to_named_floor(owner, event);
        }
        owner->saved_position_24C.x = owner->position_038.x;
        owner->saved_position_24C.y = owner->position_038.y;
        owner->saved_position_24C.z = owner->position_038.z;
        if (owner->effect_1BC != 0) {
            collision_list_update_world(HOST(owner->effect_1BC));
        }
        owner->state_168 = 1;
    case 1:
        previous_height = owner->position_038.y;
        owner->prior_position_104.x = owner->position_038.x;
        owner->prior_position_104.y = owner->position_038.y;
        owner->prior_position_104.z = owner->position_038.z;
        owner->prior_rotation_110[0] = owner->rotation_044[0];
        owner->prior_rotation_110[1] = owner->rotation_044[1];
        owner->prior_rotation_110[2] = owner->rotation_044[2];
        index = ((s32 (*)(ScriptCmdMovePathAnimatingPath *, int, Vec3f *))keyed_path_sample)(track->path_24, child->frame_01A, &owner->position_038);
        if (index == -1) {
            owner->position_038.x = track->samples_20[track->sample_count_1C - 1].position_00.x;
            if (1.1754944e-38f != track->samples_20[track->sample_count_1C - 1].position_00.y) {
                owner->position_038.y = track->samples_20[track->sample_count_1C - 1].position_00.y;
            }
            owner->position_038.z = track->samples_20[track->sample_count_1C - 1].position_00.z;
            actor_sync_collision_list(owner);
            event = track->samples_20[track->sample_count_1C - 1].event_28;
            if (event != 0x7FFFFFFF && event != 0xFFFFFFFF) {
                actor_snap_to_named_floor(owner, event);
            }
            if (child->loop_090 == 0) {
                owner->speed_190 = 0.0f;
            } else {
                actor_switch_animation(SCRIPT_CMD_MOVE_PATH_SAMPLED_ANIMATION(child->loop_090), owner, owner->speed_190, 5.0f);
            }
            actor_copy_motion_state(root, owner);
            return 0;
        }
        if (index != child->sample_01C) {
            script_cmd_move_path_sampled_start_segment(owner, track, index);
            event = track->samples_20[index].event_28;
            if (event != 0x7FFFFFFF && event != 0xFFFFFFFF) {
                actor_snap_to_named_floor(owner, event);
            }
            child->sample_01C = index;
        }
        if (1.1754944e-38f == track->samples_20[index].position_00.y && track->samples_20[index].event_28 != 0xFFFFFFFF) {
            if (owner->height_context_1B8 != 0) {
                if (ground_floor_position(&owner->position_038, HOST(owner->height_context_1B8)) == 0) {
                    owner->position_038.y = previous_height;
                }
            } else {
                query.position.x = owner->position_038.x;
                query.position.y = owner->position_038.y;
                query.position.z = owner->position_038.z;
                if (ground_heights_below(0xFFFF, &query, 1) != 0) {
                    if (query.valid != 0) {
                        owner->position_038.y = query.height;
                    } else {
                        owner->position_038.y = previous_height;
                    }
                }
            }
        }
        if (child->frame_01A != 0) {
            points_to_rotation(&owner->saved_position_24C, &owner->position_038, &rotation);
            owner->rotation_044[0] = rotation.x;
            owner->rotation_044[1] = rotation.y;
            owner->rotation_044[2] = rotation.z;
        } else {
            target.x = track->samples_20[index].position_00.x;
            target.y = track->samples_20[index].position_00.y;
            target.z = track->samples_20[index].position_00.z;
            if (1.1754944e-38f == target.y && track->samples_20[index].event_28 != 0xFFFFFFFF) {
                if (owner->height_context_1B8 != 0) {
                    if (ground_floor_position(&owner->position_038, HOST(owner->height_context_1B8)) == 0) {
                        target.y = previous_height;
                    }
                } else {
                    target_query.position.x = owner->position_038.x;
                    target_query.position.y = owner->position_038.y;
                    target_query.position.z = owner->position_038.z;
                    if (ground_heights_below(0xFFFF, &target_query, 1) != 0) {
                        if (target_query.valid != 0) {
                            target.y = target_query.height;
                        } else {
                            target.y = previous_height;
                        }
                    }
                }
            }
            points_to_rotation(&owner->position_038, &target, &facing);
            owner->rotation_044[1] = facing.y;
        }
        actor_sync_collision_list(owner);
        child->frame_01A++;
        owner->saved_position_24C.x = owner->position_038.x;
        owner->saved_position_24C.y = owner->position_038.y;
        owner->saved_position_24C.z = owner->position_038.z;
        if (track->samples_20[index].hold_2C == 0) {
            if (0.0f < owner->speed_190) {
                if (owner->frame_18C >= (f32)SCRIPT_CMD_MOVE_PATH_SAMPLED_ANIMATION(owner->animation_0E8)->frame_count_04 - 1.001f) {
                    if (child->loop_090 == 0) {
                        owner->speed_190 = 0.0f;
                    } else {
                        owner->animation_0E8 = child->loop_090;
                    }
                } else if (owner->frame_18C + owner->speed_190 >
                           (f32)SCRIPT_CMD_MOVE_PATH_SAMPLED_ANIMATION(owner->animation_0E8)->frame_count_04 - 1.0f) {
                    track->samples_20[index].selector_1C = 0x7FFFFFFE;
                }
            } else if (owner->frame_18C < (f32)__fabs(owner->speed_190)) {
                if (0.0f != owner->frame_18C) {
                    track->samples_20[index].selector_1C = 0x7FFFFFFF;
                } else if (child->loop_090 == 0) {
                    owner->speed_190 = 0.0f;
                } else {
                    owner->animation_0E8 = child->loop_090;
                }
            } else if (owner->frame_18C + owner->speed_190 < 0.0f) {
                track->samples_20[index].selector_1C = 0x7FFFFFFF;
            }
        }
        break;
    }
    actor_copy_motion_state(root, owner);
    return 1;
}

/* --- 0x80163D8C: script command: move the target along a curve while animating --- */

#define SCRIPT_CMD_MOVE_CURVE_ANIMATING_ROUTE(word) ((ScriptCmdMoveCurveAnimatingRoute *)HOST(word))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its script state (actor
 * +0x1D8, 0x320 bytes) keep their retail layout, so the state slot, the state's target
 * (+0x08, another actor) and fallback animation (+0x90, stored into the target's
 * +0xE8), and the target's animation and resource slots (+0xE8/+0xEC, previous
 * +0xF0/+0xF4), collision slot (+0x1B8, a ground_probe_state_new pool node) and volume list slot
 * (+0x1BC, collision_list_from_tree) hold guest addresses (guest.h), read through HOST().
 * route_chain_list_word returns the record chunk entry's guest address as a u32 (as its
 * definition does), which is stored and compared as it is. The command's object and
 * its curve (heap blocks the script handler fills) keep the host views the decomp
 * declares, except that the curve entries keep their retail 0x30-byte stride, which
 * the handlers allocate and fill: the gate word at +0x2C, which the decomp declared a
 * pointer, is a 4-byte word only tested against zero.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

/* The script handlers allocate and fill the entries at the retail 0x30 stride
 * (script_cmd_load_route_path); the gate word is only tested against zero. */

static inline s32 script_cmd_move_curve_animating_SetInitialRoute(ScriptCmdMoveCurveAnimatingState *state, ScriptCmdMoveCurveAnimatingCandidate *candidate)
{
    ScriptCmdMoveCurveAnimatingEntry *entry;
    s32 initial_kind;
    f32 initial_value;
    f32 raw_divisor;
    f32 divisor;

    entry = candidate->entries_20;
    initial_value = entry->duration_18;
    raw_divisor = entry->divisor_24;
    initial_kind = (s32)initial_value;
    if (3.4028235e38f == raw_divisor) {
        raw_divisor = 1.0f;
    }
    divisor = raw_divisor;
    if (0.0f != raw_divisor) {
        divisor = 1.0f / raw_divisor;
    }

    if (entry->selector_1C == -1) {
        state->previous_0F0 = state->route_0E8;
        state->previous_position_1A0 = state->route_position_18C;
        state->route_0E8 = 0;
        state->route_position_18C = 0.0f;
        state->route_step_190 = 0.0f;
        state->reset_19C = 1;
        state->changed_198 = 1;
    } else if (entry->selector_1C == 0x7FFFFFFF) {
        actor_route_animation_if_new(0xFF, state, divisor);
    } else {
        actor_route_animation_if_new(entry->selector_1C, state, divisor);
    }

    entry = candidate->entries_20;
    if (entry->resource_20 == 0x7FFFFFFF) {
        state->previous_0F0 = state->route_0E8;
        state->route_0E8 = 0;
    } else {
        GuestPtr route = route_chain_list_word(state, entry->resource_20);
        if (route != state->route_0E8) {
            state->previous_0F0 = state->route_0E8;
            state->route_0E8 = route;
        }
    }

    return initial_kind;
}

static inline void script_cmd_move_curve_animating_SetIndexedRoute(ScriptCmdMoveCurveAnimatingState *state, ScriptCmdMoveCurveAnimatingCandidate *candidate,
                                              s32 index)
{
    ScriptCmdMoveCurveAnimatingEntry *entry;
    f32 divisor;

    if (3.4028235e38f == candidate->entries_20[index].divisor_24) {
        divisor = 1.0f;
    } else {
        divisor = candidate->entries_20[index].divisor_24;
    }
    if (0.0f != divisor) {
        divisor = 1.0f / divisor;
    }

    entry = &candidate->entries_20[index];
    if (entry->selector_1C == -1) {
        state->previous_0F0 = state->route_0E8;
        state->previous_position_1A0 = state->route_position_18C;
        state->route_0E8 = 0;
        state->route_position_18C = 0.0f;
        state->route_step_190 = 0.0f;
        state->reset_19C = 1;
        state->changed_198 = 1;
    } else if (entry->selector_1C == 0x7FFFFFFF) {
        actor_route_animation_if_new(0xFF, state, divisor);
    } else {
        actor_route_animation_if_new(entry->selector_1C, state, divisor);
    }

    entry = &candidate->entries_20[index];
    if (entry->resource_20 == 0x7FFFFFFF) {
        state->previous_resource_0F4 = state->resource_0EC;
        state->resource_0EC = 0;
    } else {
        GuestPtr route = route_chain_list_word(state, entry->resource_20);
        if (route != state->resource_0EC) {
            state->previous_resource_0F4 = state->resource_0EC;
            state->resource_0EC = route;
        }
    }

    entry = &candidate->entries_20[index];
    if (entry->collision_28 != 0x7FFFFFFF && entry->collision_28 != -1) {
        actor_snap_to_named_floor(state, entry->collision_28);
    }
}

static inline void script_cmd_move_curve_animating_Ground(ScriptCmdMoveCurveAnimatingState *state, f32 fallback, ScriptCmdMoveCurveAnimatingGroundQuery *query)
{
    if (state->collision_1B8 != 0) {
        if (ground_floor_position(&state->position_038, HOST(state->collision_1B8)) == 0) {
            state->position_038.y = fallback;
        }
    } else {
        query->position_00.x = state->position_038.x;
        query->position_00.y = state->position_038.y;
        query->position_00.z = state->position_038.z;
        if (ground_heights_below(0xFFFF, query, 1) != 0) {
            if (query->valid_10 != 0) {
                state->position_038.y = query->value_0C;
            } else {
                state->position_038.y = fallback;
            }
        }
    }
}

static inline s32 script_cmd_move_curve_animating_owner_busy(ScriptCmdMoveCurveAnimatingOwner *owner)
{
    return (owner->state_178 == 1 || owner->state_178 == 3) != 0;
}

s32 script_cmd_move_curve_animating(ScriptCmdMoveCurveAnimatingSelf *self, ScriptCmdMoveCurveAnimatingCandidate *candidate)
{
    ScriptCmdMoveCurveAnimatingOwner *owner;
    ScriptCmdMoveCurveAnimatingEntry *entry;
    s32 active;
    s32 initial_kind;
    s32 index;
    ScriptCmdMoveCurveAnimatingState *state;
    f32 initial_value;
    f32 raw_divisor;
    f32 divisor;
    f32 previous_y;
    ScriptCmdMoveCurveAnimatingGroundQuery movement_query;
    ScriptCmdMoveCurveAnimatingGroundQuery entry_query;
    s32 movement_rotation[3];
    s32 entry_rotation[3];
    Vec3f entry_position;

    state = (ScriptCmdMoveCurveAnimatingState *)HOST(((ScriptCmdMoveCurveAnimatingOwner *)HOST(self->owner_1D8))->state_008);
    owner = (ScriptCmdMoveCurveAnimatingOwner *)HOST(self->owner_1D8);
    active = owner == 0 ? 0 : script_cmd_move_curve_animating_owner_busy(owner);
    if (active != 0) {
        return 0;
    }

    switch (state->mode_168) {
    case 0:
        owner->entry_01C = 0;
        owner->time_01A = 0;
        entry = candidate->entries_20;
        initial_value = entry->duration_18;
        raw_divisor = entry->divisor_24;
        initial_kind = (s32)initial_value;
        if (3.4028235e38f == raw_divisor) {
            raw_divisor = 1.0f;
        }
        divisor = raw_divisor;
        if (0.0f != raw_divisor) {
            divisor = 1.0f / raw_divisor;
        }

        if (entry->selector_1C == -1) {
            state->previous_0F0 = state->route_0E8;
            state->previous_position_1A0 = state->route_position_18C;
            state->route_0E8 = 0;
            state->route_position_18C = 0.0f;
            state->route_step_190 = 0.0f;
            state->reset_19C = 1;
            state->changed_198 = 1;
        } else if (entry->selector_1C == 0x7FFFFFFF) {
            actor_route_animation_if_new(0xFF, state, divisor);
        } else {
            actor_route_animation_if_new(entry->selector_1C, state, divisor);
        }

        entry = candidate->entries_20;
        if (entry->resource_20 == 0x7FFFFFFF) {
            state->previous_resource_0F4 = state->resource_0EC;
            state->resource_0EC = 0;
        } else {
            GuestPtr route = route_chain_list_word(state, entry->resource_20);
            if (route != state->resource_0EC) {
                state->previous_resource_0F4 = state->resource_0EC;
                state->resource_0EC = route;
            }
        }
        if (initial_kind == 0 || initial_kind == 1) {
            state->position_038.x = candidate->entries_20->position_00.x;
            state->position_038.z = candidate->entries_20->position_00.z;
        }
        entry = candidate->entries_20;
        if (entry->collision_28 != 0x7FFFFFFF && entry->collision_28 != -1) {
            actor_snap_to_named_floor(state, entry->collision_28);
        }
        state->saved_24C.x = state->position_038.x;
        state->saved_24C.y = state->position_038.y;
        state->saved_24C.z = state->position_038.z;
        if (state->child_1BC != 0) {
            collision_list_update_world(HOST(state->child_1BC));
        }
        state->mode_168 = 1;
    case 1:
        previous_y = state->position_038.y;
        state->target_104.x = state->position_038.x;
        state->target_104.y = state->position_038.y;
        state->target_104.z = state->position_038.z;
        state->output_rotation_110[0] = state->rotation_044[0];
        state->output_rotation_110[1] = state->rotation_044[1];
        state->output_rotation_110[2] = state->rotation_044[2];

        index = keyed_path_sample(candidate->curve_24, owner->time_01A, &state->position_038);
        if (index == -1) {
            state->position_038.x = candidate->entries_20[candidate->count_1C - 1].position_00.x;
            if (candidate->entries_20[candidate->count_1C - 1].position_00.y != 1.1754943508222875e-38f) {
                state->position_038.y = candidate->entries_20[candidate->count_1C - 1].position_00.y;
            }
            state->position_038.z = candidate->entries_20[candidate->count_1C - 1].position_00.z;
            actor_sync_collision_list(state);
            if (candidate->entries_20[candidate->count_1C - 1].collision_28 != 0x7FFFFFFF &&
                candidate->entries_20[candidate->count_1C - 1].collision_28 != 0xFFFFFFFFU) {
                actor_snap_to_named_floor(state, candidate->entries_20[candidate->count_1C - 1].collision_28);
            }
            if (owner->fallback_090 == 0) {
                state->route_step_190 = 0.0f;
            } else {
                actor_switch_animation(HOST(owner->fallback_090), state, state->route_step_190, 5.0f);
            }
            actor_copy_motion_state(self, state);
            return 0;
        }

        if (index != owner->entry_01C) {
            if (3.4028235e38f == candidate->entries_20[index].divisor_24) {
                divisor = 1.0f;
            } else {
                divisor = candidate->entries_20[index].divisor_24;
            }
            if (0.0f != divisor) {
                divisor = 1.0f / divisor;
            }

            entry = &candidate->entries_20[index];
            if (entry->selector_1C == -1) {
                state->previous_0F0 = state->route_0E8;
                state->previous_position_1A0 = state->route_position_18C;
                state->route_0E8 = 0;
                state->route_position_18C = 0.0f;
                state->route_step_190 = 0.0f;
                state->reset_19C = 1;
                state->changed_198 = 1;
            } else if (entry->selector_1C == 0x7FFFFFFF) {
                actor_route_animation_if_new(0xFF, state, divisor);
            } else {
                actor_route_animation_if_new(entry->selector_1C, state, divisor);
            }

            entry = &candidate->entries_20[index];
            if (entry->resource_20 == 0x7FFFFFFF) {
                state->previous_resource_0F4 = state->resource_0EC;
                state->resource_0EC = 0;
            } else {
                GuestPtr route = route_chain_list_word(state, entry->resource_20);
                if (route != state->resource_0EC) {
                    state->previous_resource_0F4 = state->resource_0EC;
                    state->resource_0EC = route;
                }
            }

            entry = &candidate->entries_20[index];
            if (entry->collision_28 != 0x7FFFFFFF && entry->collision_28 != -1) {
                actor_snap_to_named_floor(state, entry->collision_28);
            }
            owner->entry_01C = index;
        }

        entry = &candidate->entries_20[index];

        if (entry->position_00.y == 1.1754943508222875e-38f && entry->collision_28 != -1) {
            script_cmd_move_curve_animating_Ground(state, previous_y, &movement_query);
        }

        if (owner->time_01A != 0) {
            points_to_rotation(&state->saved_24C, &state->position_038, movement_rotation);
            state->rotation_044[1] = movement_rotation[1];
        } else {
            entry_position.x = candidate->curve_24->positions_0C[index + 1]->x;
            entry_position.y = candidate->curve_24->positions_0C[index + 1]->y;
            entry_position.z = candidate->curve_24->positions_0C[index + 1]->z;
            if (1.1754943508222875e-38f == candidate->curve_24->positions_0C[index]->y) {
                if (state->collision_1B8 != 0) {
                    if (ground_floor_position(&state->position_038, HOST(state->collision_1B8)) == 0) {
                        entry_position.y = previous_y;
                    }
                } else {
                    entry_query.position_00.x = state->position_038.x;
                    entry_query.position_00.y = state->position_038.y;
                    entry_query.position_00.z = state->position_038.z;
                    if (ground_heights_below(0xFFFF, &entry_query, 1) != 0) {
                        if (entry_query.valid_10 != 0) {
                            entry_position.y = entry_query.value_0C;
                        } else {
                            entry_position.y = previous_y;
                        }
                    }
                }
            }
            points_to_rotation(&state->position_038, &entry_position, entry_rotation);
            state->rotation_044[1] = entry_rotation[1];
        }

        actor_sync_collision_list(state);
        owner->time_01A++;
        state->saved_24C.x = state->position_038.x;
        state->saved_24C.y = state->position_038.y;
        state->saved_24C.z = state->position_038.z;

        entry = &candidate->entries_20[index];
        if (entry->gate_2C == 0) {
            if (0.0f < state->route_step_190) {
                if (state->route_position_18C >= (f32)SCRIPT_CMD_MOVE_CURVE_ANIMATING_ROUTE(state->route_0E8)->count_04 - 1.001f) {
                    if (owner->fallback_090 == 0) {
                        state->route_step_190 = 0.0f;
                    } else {
                        state->route_0E8 = owner->fallback_090;
                    }
                } else if (state->route_position_18C + state->route_step_190 >
                           (f32)SCRIPT_CMD_MOVE_CURVE_ANIMATING_ROUTE(state->route_0E8)->count_04 - 1.0f) {
                    entry->selector_1C = 0x7FFFFFFE;
                }
            } else if (state->route_position_18C < (f32)__fabs(state->route_step_190)) {
                if (state->route_position_18C != 0.0f) {
                    entry->selector_1C = 0x7FFFFFFF;
                } else if (owner->fallback_090 == 0) {
                    state->route_step_190 = 0.0f;
                } else {
                    state->route_0E8 = owner->fallback_090;
                }
            } else if (state->route_position_18C + state->route_step_190 < 0.0f) {
                entry->selector_1C = 0x7FFFFFFF;
            }
        }
        break;
    default:
        break;
    }

    actor_copy_motion_state(self, state);
    return 1;
}

/* --- 0x801644C8: script command: move the target toward a point while playing an animation --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte
 * payload) and its script state (actor +0x1D8, 0x320 bytes) keep their retail layout,
 * so the state slot, the state's target (+0x08, another actor) and the target's
 * animation and resource slots (+0xE8/+0xEC, previous +0xF0/+0xF4) hold guest addresses
 * (guest.h). route_chain_list_word returns the record chunk entry's guest address as a u32 (as
 * its definition does), which is stored and compared as it is.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

s32 script_cmd_move_toward_animating(ScriptCmdMoveTowardAnimatingObject *object_arg,
                ScriptCmdMoveTowardAnimatingEvent *event_arg) {
    ScriptCmdMoveTowardAnimatingObject *object = object_arg;
    ScriptCmdMoveTowardAnimatingEvent *event = event_arg;
    ScriptCmdMoveTowardAnimatingContext *context = (ScriptCmdMoveTowardAnimatingContext *)HOST(object->context_1D8);
    ScriptCmdMoveTowardAnimatingState *state = (ScriptCmdMoveTowardAnimatingState *)HOST(context->state_008);
    s16 phase;
    s32 status;
    s32 active;
    u32 saved_x;
    u32 saved_y;
    u32 saved_z;
    s32 accepted;

    if (context == 0) {
        active = 0;
    } else {
        status = context->status_178;
        active = status == 1 || status == 3;
        active = ((u32)-active | (u32)active) >> 31;
    }
    if (active != 0) {
        return 0;
    }

    phase = state->phase_168;
    switch (phase) {
    case 0: {
        Vec3f position;
        f32 divisor;
        u32 selector;

        position.x = event->position_01C.x;
        position.y = event->position_01C.y;
        position.z = event->position_01C.z;
        if (1.1754944e-38f == position.y) {
            position.y = state->position_038.y;
        }
        points_to_rotation_checked(&state->position_038,
                    &position,
                    (Vec3f *)state->output_110);
        angle_step_minimum(state,
                    state->output_110,
                    event->mode_028,
                    (void *)&context->value_020);

        {
            s32 special_divisor;

            state->saved_20C = state->output_110[0];
            state->saved_210 = state->output_110[1];
            state->saved_214 = state->output_110[2];
            divisor = event->divisor_034;
            special_divisor = 3.4028235e38f == divisor ||
                              0.0f == divisor;
            if (special_divisor != 0) {
                divisor = 1.0f;
            }
        }
        if (0.0f != divisor) {
            divisor = 1.0f / divisor;
        }

        selector = event->selector_02C;
        if (selector == 0xFFFFFFFF) {
            state->previous_F0 = state->current_E8;
            state->value_1A0 = state->value_18C;
            state->current_E8 = 0;
            state->value_18C = 0.0f;
            state->value_190 = 0.0f;
            state->flag_19C = 1;
            state->changed_198 = 1;
        } else if (selector == 0x7FFFFFFF) {
            actor_route_animation_if_new(0xFF, state, divisor);
        } else {
            actor_route_animation_if_new(selector, state, divisor);
        }

        if (event->resource_030 == 0x7FFFFFFF) {
            state->previous_resource_F4 = state->resource_EC;
            state->resource_EC = 0;
        } else {
            GuestPtr resource = route_chain_list_word(state, event->resource_030);
            if (resource != state->resource_EC) {
                state->previous_resource_F4 = state->resource_EC;
                state->resource_EC = resource;
            }
        }
        state->phase_168 = 2;
        /* fall through */
    }
    case 1:
    case 2:
    state->output_104.x = state->position_038.x;
    state->output_104.y = state->position_038.y;
    state->output_104.z = state->position_038.z;

    {
        saved_x = state->value_044;
        saved_y = state->value_048;
        saved_z = state->value_04C;
        state->output_110[0] = state->saved_20C;
        state->output_110[1] = state->saved_210;
        state->output_110[2] = state->saved_214;
        accepted = actor_step_angles_publish(state, context->value_020);
        if (accepted != 0) {
            state->output_110[0] = saved_x;
            state->output_110[1] = saved_y;
            state->output_110[2] = saved_z;
            actor_copy_motion_state(object, state);
            return 0;
        }
        break;
    }
    default:
        break;
    }

    state->output_110[0] = saved_x;
    state->output_110[1] = saved_y;
    state->output_110[2] = saved_z;
    actor_copy_motion_state(object, state);
    return 1;
}

/* --- 0x80164748: script command: turn the target while playing an animation --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte
 * payload) and its script state (actor +0x1D8, 0x320 bytes) keep their retail layout,
 * so the state slot, the state's target (+0x08, another actor) and the target's
 * animation and resource slots (+0xE8/+0xEC, previous +0xF0/+0xF4) hold guest addresses
 * (guest.h). route_chain_list_word returns the record chunk entry's guest address as a u32 (as
 * its definition does), which is stored and compared as it is.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

s32 script_cmd_turn_animating(ScriptCmdMoveCurveAnimatingSelf *root_arg, ScriptCmdTurnAnimatingEvent *event_arg)
{
    ScriptCmdMoveCurveAnimatingSelf *root = root_arg;
    ScriptCmdTurnAnimatingEvent *event = event_arg;
    ScriptCmdTurnAnimatingOwner *owner = (ScriptCmdTurnAnimatingOwner *)HOST(root->owner_1D8);
    State *state = (State *)HOST(owner->state_08);
    s32 status;
    s32 active;
    s32 saved_x;
    s32 saved_y;
    s32 saved_z;

    if (owner == 0) {
        active = 0;
    } else {
        status = owner->status_178;
        active = status == 1 || status == 3;
        active = (u32)(-active | active) >> 31;
    }
    if (active != 0) {
        return 0;
    }

    switch (state->mode_168) {
    case 0: {
        f32 scale = 182.04445f;
        f32 speed;
        u32 route;

        state->output_110.x = (s32)(scale * event->rotation_1C.x);
        state->output_110.y = (s32)(scale * event->rotation_1C.y);
        state->output_110.z = (s32)(scale * event->rotation_1C.z);
        angle_step_minimum(state, &state->output_110, event->value_28,
                    (u8 *)owner + 0x20);
        state->saved_output_20C.x = state->output_110.x;
        state->saved_output_20C.y = state->output_110.y;
        state->saved_output_20C.z = state->output_110.z;

        speed = event->speed_34;
        if (3.4028235e38f == speed) {
            speed = 1.0f;
        }
        if (0.0f != speed) {
            speed = 1.0f / speed;
        }

        route = event->route_2C;
        if (route == 0xFFFFFFFF) {
            state->saved_F0 = state->animation_E8;
            state->saved_frame_1A0 = state->frame_18C;
            state->animation_E8 = 0;
            state->frame_18C = 0.0f;
            state->duration_190 = 0.0f;
            state->active_19C = 1;
            state->changed_198 = 1;
        } else if (route == 0x7FFFFFFF) {
            actor_route_animation_if_new(0xFF, state, speed);
        } else {
            actor_route_animation_if_new(route, state, speed);
        }

        if (event->resource_30 == 0x7FFFFFFF) {
            state->saved_F4 = state->current_EC;
            state->current_EC = 0;
        } else {
            GuestPtr resource = route_chain_list_word(state, event->resource_30);
            if (resource != state->current_EC) {
                state->saved_F4 = state->current_EC;
                state->current_EC = resource;
            }
        }
        state->mode_168 = 2;
        /* fall through */
    }
    case 1:
    case 2:
        state->target_104.x = state->position_38.x;
        state->target_104.y = state->position_38.y;
        state->target_104.z = state->position_38.z;
        saved_x = state->rotation_44.x;
        saved_y = state->rotation_44.y;
        saved_z = state->rotation_44.z;
        state->output_110.x = state->saved_output_20C.x;
        state->output_110.y = state->saved_output_20C.y;
        state->output_110.z = state->saved_output_20C.z;
        if (actor_step_angles_publish(state, owner->value_20) != 0) {
            state->output_110.x = saved_x;
            state->output_110.y = saved_y;
            state->output_110.z = saved_z;
            actor_copy_motion_state(root, state);
            return 0;
        }
        break;
    default:
        break;
    }

    state->output_110.x = saved_x;
    state->output_110.y = saved_y;
    state->output_110.z = saved_z;
    actor_copy_motion_state(root, state);
    return 1;
}

/* --- 0x801649BC: script command: play a target animation that moves its collision volumes --- */

#define SCRIPT_CMD_ANIMATE_VOLUMES_RESOURCE(word) ((ScriptCmdAnimateResource *)HOST(word))

#define TARGET(owner) ((ScriptCmdAnimateVolumesTarget *)HOST((owner)->target_1bc))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its script
 * state (actor +0x1D8, 0x320 bytes) keep their retail layout, so the state slot, the
 * state's target (+0x08, another actor), the target's animation and resource slots
 * (+0xE8/+0xEC, previous +0xF0/+0xF4) and its volume list slot (+0x1BC) hold guest
 * addresses (guest.h). route_chain_list_word returns the record chunk entry's guest address as a
 * u32 (as its definition does), which is stored and compared as it is. The volume list
 * (collision_list_from_tree) keeps its retail 0x34-byte header (collision_list_update_world's override), so its
 * position (+0x18) and rotation (+0x20) pointers are guest addresses, read through
 * HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline void script_cmd_animate_volumes_render(ScriptCmdAnimateVolumesOwner *owner, int flags_wide, Vec3f *position,
                                      PoseLinkStartIntVec *rotation)
{
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    Vec3f base;
    f32 saved_z;
    f32 saved_y;
    f32 saved_x;
    s32 saved_rz;
    s32 saved_ry;
    s32 saved_rx;

    saved_x = owner->position_38.x;
    saved_y = owner->position_38.y;
    saved_z = owner->position_38.z;
    saved_rx = owner->rotation_44.x;
    saved_ry = owner->rotation_44.y;
    saved_rz = owner->rotation_44.z;
    base = script_picture_render_base;
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    position->x = position->x * owner->scale_50.x;
    position->y = position->y * owner->scale_50.y;
    position->z = position->z * owner->scale_50.z;
    render_matrix_translate(0, owner->position_24c.x, owner->position_24c.y, owner->position_24c.z);
    render_matrix_rotate_zyx(0, owner->rotation_20c.x, owner->rotation_20c.y, owner->rotation_20c.z);
    if (flags & 1) {
        render_matrix_translate(0, position->x, position->y, position->z);
    }
    if (flags & 2) {
        render_matrix_rotate_zyx(0, rotation->x, rotation->y, rotation->z);
    }
    render_matrix_transform_point(0, &base, position);
    matrix_rotation_angles_yxz(0, rotation);
    ((Vec3f *)HOST(TARGET(owner)->position_18))->x = position->x;
    ((Vec3f *)HOST(TARGET(owner)->position_18))->y = position->y;
    ((Vec3f *)HOST(TARGET(owner)->position_18))->z = position->z;
    ((PoseLinkStartIntVec *)HOST(TARGET(owner)->rotation_20))->x = rotation->x;
    ((PoseLinkStartIntVec *)HOST(TARGET(owner)->rotation_20))->y = rotation->y;
    ((PoseLinkStartIntVec *)HOST(TARGET(owner)->rotation_20))->z = rotation->z;
    render_matrix_pop();
    collision_list_update_world(TARGET(owner));
    owner->position_38.x = saved_x;
    owner->position_38.y = saved_y;
    owner->position_38.z = saved_z;
    owner->rotation_44.x = saved_rx;
    owner->rotation_44.y = saved_ry;
    owner->rotation_44.z = saved_rz;
}

s32 script_cmd_animate_volumes(ScriptCmdPoseLinkStartRoot *root, ScriptCmdAnimateVolumesEvent *event) {
    ScriptCmdAnimateVolumesOwner *owner = (ScriptCmdAnimateVolumesOwner *)HOST(((ScriptCmdAnimateVolumesChild *)HOST(root->child_1D8))->owner_08);

    switch (owner->state_168) {
    case 0: {
        u32 id = event->value_1C;
        f32 scale;

        owner->value_170 = id;
        owner->position_24c.x = owner->position_38.x;
        owner->position_24c.y = owner->position_38.y;
        owner->position_24c.z = owner->position_38.z;
        owner->rotation_20c.x = owner->rotation_44.x;
        owner->rotation_20c.y = owner->rotation_44.y;
        owner->rotation_20c.z = owner->rotation_44.z;
        scale = event->value_24;
        if (3.4028235e38f == scale) {
            scale = 1.0f;
        }
        if (0.0f == scale) {
            return 0;
        }
        scale = 1.0f / scale;

        if (id == 0xFFFFFFFF) {
            owner->value_f0 = owner->resource_e8;
            owner->value_1a0 = owner->value_18c;
            owner->resource_e8 = 0;
            owner->value_18c = 0.0f;
            owner->value_190 = 0.0f;
            owner->value_19c = 1;
            owner->value_198 = 1;
            return 0;
        }
        if (((s32 (*)(int, ScriptCmdAnimateVolumesOwner *, f32))actor_route_animation)(owner->value_170, owner, scale) == 0) {
            return 0;
        }

        if (event->value_20 == 0x7FFFFFFF) {
            owner->value_f4 = owner->value_ec;
            owner->value_ec = 0;
        } else {
            GuestPtr value = route_chain_list_word(owner, event->value_20);
            if (value != owner->value_ec) {
                owner->value_f4 = owner->value_ec;
                owner->value_ec = value;
            }
        }
        owner->state_168 = 1;
        /* fall through */
    }
    case 1: {
        s32 id = event->value_1C;
        Vec3f position;
        Vec3f extra;
        PoseLinkStartIntVec rotation;
        u32 result;

        if (id == 0x7FFFFFFF) {
            owner->value_18c = 0.0f;
        } else if (id == 0x7FFFFFFE) {
            owner->value_18c = (f32)SCRIPT_CMD_ANIMATE_VOLUMES_RESOURCE(owner->resource_e8)->value_04 - 1.0f;
        }

        result = motion_sample_first_node(HOST(owner->resource_e8), &position, &rotation, &extra, owner->value_18c);
        if (owner->target_1bc != 0) {
            script_cmd_animate_volumes_render(owner, result, &position, &rotation);
        }

        if (0.0f < owner->value_190) {
            if (owner->value_18c >=
                (f32)SCRIPT_CMD_ANIMATE_VOLUMES_RESOURCE(owner->resource_e8)->value_04 - 1.001f) {
                owner->value_190 = 0.0f;
                owner->value_18c =
                    (f32)SCRIPT_CMD_ANIMATE_VOLUMES_RESOURCE(owner->resource_e8)->value_04 - 1.0f;
                return 0;
            }
            if (owner->value_18c + owner->value_190 >
                (f32)SCRIPT_CMD_ANIMATE_VOLUMES_RESOURCE(owner->resource_e8)->value_04 - 1.0f) {
                event->value_1C = 0x7FFFFFFE;
            }
        } else {
            if (owner->value_18c < (f32)__fabs((double)owner->value_190)) {
                if (0.0f != owner->value_18c) {
                    event->value_1C = 0x7FFFFFFF;
                } else {
                    owner->value_190 = 0.0f;
                    owner->value_18c = 0.0f;
                    return 0;
                }
            } else if (owner->value_18c + owner->value_190 < 0.0f) {
                event->value_1C = 0x7FFFFFFF;
            }
        }
        break;
    }
    default:
        break;
    }

    return 1;
}

/* --- 0x80164E40: script command: play a target animation to its end --- */

#define SCRIPT_CMD_ANIMATE_TO_END_RESOURCE(word) ((ScriptCmdAnimateResource *)HOST(word))

/*
 * Departure from the decomp: the actor (a 0x270-byte
 * payload) and its script state (actor +0x1D8, 0x320 bytes) keep their retail layout,
 * so the state slot, the state's target (+0x08, another actor) and the target's
 * animation and resource slots
 * (+0xE8/+0xEC, previous +0xF0/+0xF4) hold guest addresses (guest.h). route_chain_list_word
 * returns the record chunk entry's guest address as a u32 (as its definition does),
 * which is stored and compared as it is; animations are read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

s32 script_cmd_animate_to_end(ScriptCmdPoseLinkStartRoot *root, ScriptCmdAnimateVolumesEvent *event) {
    ScriptCmdAnimateToEndOwner *owner = (ScriptCmdAnimateToEndOwner *)HOST(((ScriptCmdAnimateVolumesChild *)HOST(root->child_1D8))->owner_08);

    switch (owner->state_168) {
    case 0: {
        u32 id = event->value_1C;
        f32 scale;

        owner->value_170 = id;
        scale = event->value_24;
        if (3.4028235e38f == scale) {
            scale = 1.0f;
        }
        if (0.0f == scale) {
            return 0;
        }
        scale = 1.0f / scale;

        if (id == 0xFFFFFFFF) {
            owner->value_f0 = owner->resource_e8;
            owner->value_1a0 = owner->value_18c;
            owner->resource_e8 = 0;
            owner->value_18c = 0.0f;
            owner->value_190 = 0.0f;
            owner->value_19c = 1;
            owner->value_198 = 1;
            return 0;
        }
        if (((s32 (*)(int, ScriptCmdAnimateToEndOwner *, f32))actor_route_animation)(owner->value_170, owner, scale) == 0) {
            return 0;
        }

        if (event->value_20 == 0x7FFFFFFF) {
            owner->value_f4 = owner->value_ec;
            owner->value_ec = 0;
        } else {
            GuestPtr value = route_chain_list_word(owner, event->value_20);
            if (value != owner->value_ec) {
                owner->value_f4 = owner->value_ec;
                owner->value_ec = value;
            }
        }
        owner->state_168 = 1;
        /* fall through */
    }
    case 1: {
        s32 id = event->value_1C;
        if (id == 0x7FFFFFFF) {
            owner->value_18c = 0.0f;
        } else if (id == 0x7FFFFFFE) {
            owner->value_18c = (f32)SCRIPT_CMD_ANIMATE_TO_END_RESOURCE(owner->resource_e8)->value_04 - 1.0f;
        }

        if (0.0f < owner->value_190) {
            if (owner->value_18c >=
                (f32)SCRIPT_CMD_ANIMATE_TO_END_RESOURCE(owner->resource_e8)->value_04 - 1.001f) {
                owner->value_190 = 0.0f;
                owner->value_18c =
                    (f32)SCRIPT_CMD_ANIMATE_TO_END_RESOURCE(owner->resource_e8)->value_04 - 1.0f;
                return 0;
            }
            if (owner->value_18c + owner->value_190 >
                (f32)SCRIPT_CMD_ANIMATE_TO_END_RESOURCE(owner->resource_e8)->value_04 - 1.0f) {
                event->value_1C = 0x7FFFFFFE;
            }
        } else {
            if (owner->value_18c < (f32)__fabs((double)owner->value_190)) {
                if (0.0f != owner->value_18c) {
                    event->value_1C = 0x7FFFFFFF;
                } else {
                    owner->value_190 = 0.0f;
                    owner->value_18c = 0.0f;
                    return 0;
                }
            } else if (owner->value_18c + owner->value_190 < 0.0f) {
                event->value_1C = 0x7FFFFFFF;
            }
        }
        break;
    }
    default:
        break;
    }

    return 1;
}

/* --- 0x801650C4: script command: switch the target animation --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte
 * payload) and its script state (actor +0x1D8, 0x320 bytes) keep their retail layout,
 * so the state slot, the state's target (+0x08, another actor) and its saved animation
 * (+0x90, a copy of the target's +0xE8) and the target's animation and resource slots
 * (+0xE8/+0xEC, previous +0xF0/+0xF4) hold guest addresses (guest.h). route_chain_list_word
 * returns the record chunk entry's guest address as a u32 (as its definition does),
 * which is stored and compared as it is; animations are read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

s32 script_cmd_switch_animation(ScriptCmdAnimateRoot *object, ScriptCmdSwitchAnimationDescriptor *descriptor) {
    ScriptCmdSwitchAnimationState *state;
    ScriptCmdSwitchAnimationContainer *container;
    f32 value;
    s32 index;

    container = (ScriptCmdSwitchAnimationContainer *)HOST(object->container_1D8);
    state = (ScriptCmdSwitchAnimationState *)HOST(container->state_08);
    value = descriptor->field_24;
    if (3.4028235e38f == value) {
        value = 1.0f;
    }
    if (0.0f == value) {
        return 0;
    }

    value = 1.0f / value;
    state->field_172 = (u16)(descriptor->field_1C == (s32)0x7FFFFFFF ? 0 : descriptor->field_1C);
    if (descriptor->field_1C == 0xFFFFFFFFU) {
        state->previous_F0 = state->current_E8;
        state->field_1A0 = state->field_18C;
        state->current_E8 = 0;
        state->field_18C = 0.0f;
        state->field_190 = 0.0f;
        state->flag_19C = 1;
        state->changed_198 = 1;
        state->field_172 = 0;
        return 0;
    } else if (actor_route_animation(state->field_172, state, value) == 0) {
        state->field_190 = 0.0f;
        return 0;
    }

    index = descriptor->field_20;
    if (index == (s32)0x7FFFFFFF) {
        state->previous_F4 = state->current_EC;
        state->current_EC = 0;
    } else {
        GuestPtr current = route_chain_list_word(state, index);
        if (current != state->current_EC) {
            state->previous_F4 = state->current_EC;
            state->current_EC = current;
        }
    }
    container->field_90 = state->current_E8;
    return 0;
}

/* --- 0x80165210: one step of following a path, turning first --- */

/*
 * actor_path_follow_step: one step of following a path, turning first.
 *
 * Game: a state machine per path entry: start the move, turn to the goal, aim at the entry
 *   (actor_path_aim_at_entry), then move; at the end of an entry snaps to its position and floor
 *   and switches animation. Writes the state copy back to the actor each call.
 *   script_object_queue_path_follow calls it.
 * In: actor, path.
 * Out: 1 while the command is still running, 0 when it has finished.
 * Side effects: moves the actor.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 actor_path_follow_step(ActorPathFollowStepSelf *self_arg,
                ActorPathFollowStepCandidate *candidate_arg) {
    ActorPathFollowStepCandidate *candidate = candidate_arg;
    ActorPathFollowStepSelf *self = self_arg;
    ActorPathFollowStepOwner *owner = ((ActorPathFollowStepOwner *)skies_host_address(self->owner_1D8));
    ActorPathFollowStepState *state = ((ActorPathFollowStepState *)skies_host_address(owner->state_08));
    s32 status;
    s32 active;
    s32 result;

    if (owner == 0) {
        active = 0;
    } else {
        status = owner->state_178;
        active = status == 1 || status == 3;
        active = (u32)(-active | active) >> 31;
    }
    if (active != 0) {
        return 0;
    }

    switch (state->mode_168) {
    case 0:
        owner->index_1A = 0;
    case 1:
        actor_start_path_move(self, candidate);
        state->mode_168 = 2;
    case 2:
        if (script_cmd_turn_to_goal(self, candidate) != 0) {
            state->mode_168 = 3;
        } else {
            goto fallback;
        }
        break;
    case 3:
        actor_path_aim_at_entry(self, candidate);
        state->saved_24C.x = state->target_104.x;
        state->saved_24C.y = state->target_104.y;
        state->saved_24C.z = state->target_104.z;
        state->mode_168 = 4;
    case 4:
        state->output_110 = state->value_44;
        state->output_114 = state->value_48;
        state->output_118 = state->value_4C;
        state->target_104.x = state->saved_24C.x;
        state->target_104.y = state->saved_24C.y;
        state->target_104.z = state->saved_24C.z;
        result = actor_path_move_goal_and_motion(self, candidate);
        switch (result) {
        case 2:
            goto finish;
        case 0:
            goto fallback;
        case 1:
            owner->index_1A++;
            state->mode_168 = 1;
            goto fallback;
        case 3:
            break;
        default:
            goto finish;
        }

        state->position_38.x =
            candidate->entries_20[candidate->index_1C - 1].position.x;
        if (candidate->entries_20[candidate->index_1C - 1].position.y !=
            1.1754944e-38f) {
            state->position_38.y =
                candidate->entries_20[candidate->index_1C - 1].position.y;
        }
        state->position_38.z =
            candidate->entries_20[candidate->index_1C - 1].position.z;

        if (candidate->entries_20[candidate->index_1C - 1].resource_28 !=
                0x7FFFFFFF &&
            candidate->entries_20[candidate->index_1C - 1].resource_28 !=
                0xFFFFFFFFU) {
            actor_snap_to_named_floor(
                state,
                candidate->entries_20[candidate->index_1C - 1].resource_28);
        }

        if (owner->field_90 == 0) {
            state->value_190 = 0.0f;
        } else {
            actor_switch_animation(((void *)skies_host_address(owner->field_90)), state,
                        state->value_190, 5.0f);
        }

finish:
        state->target_104.x = state->position_38.x;
        state->target_104.y = state->position_38.y;
        state->target_104.z = state->position_38.z;
        actor_copy_motion_state(self, state);
        return 0;
    default:
        goto fallback;
    }

fallback:
    state->target_104.x = state->position_38.x;
    state->target_104.y = state->position_38.y;
    state->target_104.z = state->position_38.z;
    actor_copy_motion_state(self, state);
    return 1;
}

/* --- 0x801654BC: script command: move the target along a keyed track while animating --- */

#define SCRIPT_CMD_MOVE_KEYED_TRACK_ANIMATION(word) ((ScriptCmdMoveKeyedTrackAnimation *)HOST(word))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its script state
 * (actor +0x1D8, 0x320 bytes) keep their retail layout, so the state slot, the state's
 * target (+0x08, another actor) and fallback animation (+0x90, stored into the target's
 * +0xE8), and the target's animation and resource slots (+0xE8/+0xEC, previous
 * +0xF0/+0xF4), collision slot (+0x1B8, a ground_probe_state_new pool node) and volume list slot
 * (+0x1BC, collision_list_from_tree) hold guest addresses (guest.h), read through HOST().
 * route_chain_list_word returns the record chunk entry's guest address as a u32 (as its
 * definition does), which is stored and compared as it is. The command's object and
 * its path (heap blocks the script handler fills) keep the host views the decomp
 * declares.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

static inline s32 script_cmd_move_keyed_track_child_busy(ScriptCmdMoveKeyedTrackChild *child)
{
    return (child->mode_178 == 1 || child->mode_178 == 3) != 0;
}

s32 script_cmd_move_keyed_track(ScriptCmdMoveTimedPathRoot *root, ScriptCmdMoveKeyedTrackTrack *track)
{
    ScriptCmdMoveKeyedTrackOwner *owner;
    ScriptCmdMoveKeyedTrackChild *child;
    ScriptCmdMoveTimedPathHeightQuery current_query;
    ScriptCmdMoveTimedPathHeightQuery target_query;
    PoseLinkStartIntVec movement_angles;
    PoseLinkStartIntVec target_angles;
    Vec3f target_position;
    f32 previous_height;
    s32 sample_index;
    s32 active;

    owner = (ScriptCmdMoveKeyedTrackOwner *)HOST(((ScriptCmdMoveKeyedTrackChild *)HOST(root->child_1D8))->owner_008);
    child = (ScriptCmdMoveKeyedTrackChild *)HOST(root->child_1D8);
    active = child == 0 ? 0 : script_cmd_move_keyed_track_child_busy(child);
    if (active != 0) {
        return 0;
    }

    switch (owner->state_168) {
    case 0: {
        f32 speed;

        child->sample_01C = 0;
        child->frame_01A = 0;
        speed = track->samples_20[0].speed_24;
        if (3.4028235e38f == speed) {
            speed = 1.0f;
        }
        if (0.0f != speed) {
            speed = 1.0f / speed;
        }

        if (track->samples_20[0].route_1C == 0xFFFFFFFFU) {
            owner->saved_animation_F0 = owner->animation_E8;
            owner->saved_animation_frame_1A0 = owner->animation_frame_18C;
            owner->animation_E8 = 0;
            owner->animation_frame_18C = 0.0f;
            owner->animation_step_190 = 0.0f;
            owner->animation_active_19C = 1;
            owner->animation_changed_198 = 1;
        } else if (track->samples_20[0].route_1C == 0x7FFFFFFFU) {
            actor_route_animation_if_new(0xFF, owner, speed);
        } else {
            actor_route_animation_if_new(track->samples_20[0].route_1C, owner, speed);
        }

        if (track->samples_20[0].resource_20 == 0x7FFFFFFF) {
            owner->saved_resource_F4 = owner->resource_EC;
            owner->resource_EC = 0;
        } else {
            GuestPtr resource =
                route_chain_list_word(owner, track->samples_20[0].resource_20);
            if (resource != owner->resource_EC) {
                owner->saved_resource_F4 = owner->resource_EC;
                owner->resource_EC = resource;
            }
        }

        if (track->samples_20[0].terrain_28 != 0x7FFFFFFF &&
            track->samples_20[0].terrain_28 != 0xFFFFFFFFU) {
            actor_snap_to_named_floor(owner, track->samples_20[0].terrain_28);
        }

        owner->saved_position_24C.x = owner->position_038.x;
        owner->saved_position_24C.y = owner->position_038.y;
        owner->saved_position_24C.z = owner->position_038.z;
        if (owner->owned_context_1BC != 0) {
            collision_list_update_world(HOST(owner->owned_context_1BC));
        }
        owner->state_168 = 1;
        /* fall through */
    }
    case 1:
        owner->state_168 = 2;
        /* fall through */
    case 2:
        previous_height = owner->position_038.y;
        owner->prior_position_104.x = owner->position_038.x;
        owner->prior_position_104.y = owner->position_038.y;
        owner->prior_position_104.z = owner->position_038.z;
        owner->prior_rotation_110.x = owner->rotation_044.x;
        owner->prior_rotation_110.y = owner->rotation_044.y;
        owner->prior_rotation_110.z = owner->rotation_044.z;

        sample_index = keyed_path_sample(track->resource_24, child->frame_01A,
                                   &owner->position_038);
        if (sample_index == -1) {
            owner->position_038.x =
                track->samples_20[track->sample_count_1C - 1].position_00.x;
            if (track->samples_20[track->sample_count_1C - 1].position_00.y !=
                1.1754944e-38f) {
                owner->position_038.y =
                    track->samples_20[track->sample_count_1C - 1].position_00.y;
            }
            owner->position_038.z =
                track->samples_20[track->sample_count_1C - 1].position_00.z;
            actor_sync_collision_list(owner);

            if (track->samples_20[track->sample_count_1C - 1].terrain_28 !=
                    0x7FFFFFFF &&
                track->samples_20[track->sample_count_1C - 1].terrain_28 !=
                    0xFFFFFFFFU) {
                actor_snap_to_named_floor(
                    owner,
                    track->samples_20[track->sample_count_1C - 1].terrain_28);
            }

            if (track->mode_14 == 0) {
                if (child->fallback_animation_090 == 0) {
                    owner->animation_step_190 = 0.0f;
                } else {
                    actor_switch_animation(HOST(child->fallback_animation_090), owner,
                                owner->animation_step_190, 5.0f);
                }
            }

            actor_copy_motion_state(root, owner);
            return 0;
        }

        if (sample_index != child->sample_01C) {
            f32 speed = track->samples_20[sample_index].speed_24;

            if (3.4028235e38f == speed) {
                speed = 1.0f;
            }
            if (0.0f != speed) {
                speed = 1.0f / speed;
            }

            if (track->samples_20[sample_index].route_1C == 0xFFFFFFFFU) {
                owner->saved_animation_F0 = owner->animation_E8;
                owner->saved_animation_frame_1A0 = owner->animation_frame_18C;
                owner->animation_E8 = 0;
                owner->animation_frame_18C = 0.0f;
                owner->animation_step_190 = 0.0f;
                owner->animation_active_19C = 1;
                owner->animation_changed_198 = 1;
            } else if (track->samples_20[sample_index].route_1C ==
                       0x7FFFFFFFU) {
                actor_route_animation_if_new(0xFF, owner, speed);
            } else {
                actor_route_animation_if_new(track->samples_20[sample_index].route_1C, owner,
                            speed);
            }

            if (track->samples_20[sample_index].resource_20 == 0x7FFFFFFF) {
                owner->saved_resource_F4 = owner->resource_EC;
                owner->resource_EC = 0;
            } else {
                GuestPtr resource = route_chain_list_word(
                    owner, track->samples_20[sample_index].resource_20);
                if (resource != owner->resource_EC) {
                    owner->saved_resource_F4 = owner->resource_EC;
                    owner->resource_EC = resource;
                }
            }

            if (track->samples_20[sample_index].terrain_28 != 0x7FFFFFFF &&
                track->samples_20[sample_index].terrain_28 != 0xFFFFFFFFU) {
                actor_snap_to_named_floor(owner,
                            track->samples_20[sample_index].terrain_28);
            }
            child->sample_01C = sample_index;
        }

        if ((u32)sample_index < ((u32)track->sample_count_1C - 1U)) {
            if ((track->samples_20 + sample_index)[1].terrain_28 !=
                    0x7FFFFFFF &&
                (track->samples_20 + sample_index)[1].terrain_28 !=
                    0xFFFFFFFFU &&
                track->samples_20[sample_index].position_00.y ==
                    1.1754944e-38f) {
                actor_snap_to_named_floor(owner,
                            track->samples_20[sample_index].terrain_28);
            }
        }

        {
            if (track->samples_20[sample_index].position_00.y ==
                    1.1754944e-38f &&
                track->samples_20[sample_index].terrain_28 != 0xFFFFFFFFU) {
                if (owner->height_context_1B8 != 0) {
                    if (ground_floor_position(&owner->position_038,
                                    HOST(owner->height_context_1B8)) == 0) {
                        owner->position_038.y = previous_height;
                    }
                } else {
                    current_query.position.x = owner->position_038.x;
                    current_query.position.y = owner->position_038.y;
                    current_query.position.z = owner->position_038.z;
                    if (ground_heights_below(0xFFFF, &current_query, 1) != 0) {
                        if (current_query.valid != 0) {
                            owner->position_038.y = current_query.height;
                        } else {
                            owner->position_038.y = previous_height;
                        }
                    }
                }
            }

            if (child->frame_01A != 0) {
                points_to_rotation(&owner->saved_position_24C,
                            &owner->position_038, &movement_angles);
                owner->rotation_044.y = movement_angles.y;
            } else {
                target_position.x =
                    track->samples_20[sample_index].position_00.x;
                target_position.y =
                    track->samples_20[sample_index].position_00.y;
                target_position.z =
                    track->samples_20[sample_index].position_00.z;
                if (1.1754944e-38f == target_position.y &&
                    track->samples_20[sample_index].terrain_28 !=
                        0xFFFFFFFFU) {
                    if (owner->height_context_1B8 != 0) {
                        if (ground_floor_position(&owner->position_038,
                                        HOST(owner->height_context_1B8)) == 0) {
                            target_position.y = previous_height;
                        }
                    } else {
                        target_query.position.x = owner->position_038.x;
                        target_query.position.y = owner->position_038.y;
                        target_query.position.z = owner->position_038.z;
                        if (ground_heights_below(0xFFFF, &target_query, 1) != 0) {
                            if (target_query.valid != 0) {
                                target_position.y = target_query.height;
                            } else {
                                target_position.y = previous_height;
                            }
                        }
                    }
                }
                points_to_rotation(&owner->position_038, &target_position,
                            &target_angles);
                owner->rotation_044.y = target_angles.y;
            }

            actor_sync_collision_list(owner);
            child->frame_01A++;
            owner->saved_position_24C.x = owner->position_038.x;
            owner->saved_position_24C.y = owner->position_038.y;
            owner->saved_position_24C.z = owner->position_038.z;

            if (track->samples_20[sample_index].route_1C == 0x7FFFFFFFU) {
                owner->animation_frame_18C = 0.0f;
            } else if (track->samples_20[sample_index].route_1C ==
                       0x7FFFFFFEU) {
                owner->animation_frame_18C =
                    (f32)SCRIPT_CMD_MOVE_KEYED_TRACK_ANIMATION(owner->animation_E8)->frame_count_04 - 1.0f;
            }

            if (track->samples_20[sample_index].flags_2C == 0) {
                if (0.0f < owner->animation_step_190) {
                    if (owner->animation_frame_18C >=
                        (f32)SCRIPT_CMD_MOVE_KEYED_TRACK_ANIMATION(owner->animation_E8)->frame_count_04 - 1.001f) {
                        if (child->fallback_animation_090 == 0) {
                            owner->animation_step_190 = 0.0f;
                        } else {
                            owner->animation_E8 = child->fallback_animation_090;
                        }
                    } else if (owner->animation_frame_18C +
                                   owner->animation_step_190 >
                               (f32)SCRIPT_CMD_MOVE_KEYED_TRACK_ANIMATION(owner->animation_E8)->frame_count_04 -
                                   1.0f) {
                        track->samples_20[sample_index].route_1C =
                            0x7FFFFFFEU;
                    }
                } else {
                    if (owner->animation_frame_18C <
                        (f32)__fabs(owner->animation_step_190)) {
                        if (owner->animation_frame_18C != 0.0f) {
                            track->samples_20[sample_index].route_1C =
                                0x7FFFFFFFU;
                        } else if (child->fallback_animation_090 == 0) {
                            owner->animation_step_190 = 0.0f;
                        } else {
                            owner->animation_E8 = child->fallback_animation_090;
                        }
                    } else if (owner->animation_frame_18C +
                                   owner->animation_step_190 <
                               0.0f) {
                        track->samples_20[sample_index].route_1C =
                            0x7FFFFFFFU;
                    }
                }
            }
        }
        break;

    default:
        break;
    }

    actor_copy_motion_state(root, owner);
    return 1;
}

/* --- 0x80165C84: free a spline path --- */

/*
 * Departure from the decomp: the path state is the
 * host object spline_path_build and spline_path_build_twin build, {u32 count; u32 +0x04; values;
 * points; outputs}; the decomp declared +0x04 a pointer, which on the host put the
 * three tables 8 bytes past where the builders store them.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Frees every point and both outputs of each segment, then the point, output and
 * value tables and the state itself.
 */

void spline_path_free(SplinePathFreeObject *object)
{
    u32 index;

    if (object != 0) {
        if (object->count != 0) {
            if (object->field_0C[0] != 0) {
                arena_free_list0(object->field_0C[0]);
                object->field_0C[0] = 0;
            }

            for (index = 0; index < object->count - 1; index++) {
                if (object->field_0C[index + 1] != 0) {
                    arena_free_list0(object->field_0C[index + 1]);
                    object->field_0C[index + 1] = 0;
                }
                if (object->field_10[index * 2] != 0) {
                    arena_free_list0(object->field_10[index * 2]);
                    object->field_10[index * 2] = 0;
                }
                if (object->field_10[index * 2 + 1] != 0) {
                    arena_free_list0(object->field_10[index * 2 + 1]);
                    object->field_10[index * 2 + 1] = 0;
                }
            }

            if (object->field_0C != 0) {
                arena_free_list0(object->field_0C);
                object->field_0C = 0;
            }
            if (object->field_10 != 0) {
                arena_free_list0(object->field_10);
                object->field_10 = 0;
            }
            if (object->field_08 != 0) {
                arena_free_list0(object->field_08);
                object->field_08 = 0;
            }
        }

        if (object != 0) {
            arena_free_list0(object);
        }
    }
}

/* --- 0x80165DE8: sample a keyed path --- */

/*
 * keyed_path_sample: sample a keyed path.
 *
 * Game: finds the segment the frame falls in and evaluates the segment's curve
 *   (bezier_cubic_evaluate).
 * In: path, frame, output point.
 * Out: the segment index, or -1.
 * Side effects: writes the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 keyed_path_sample(KeyedPathSampleEasedState *state, s32 time,
                Vec3f *out) {
    u32 index;
    u32 end;

    if (time < 0) {
        return -1;
    }
    if (state == 0) {
        return -1;
    }

    end = state->count - 1;
    index = 0;
    for (; index < end; index++) {
        if (time <= state->times[index]) {
            break;
        }
        time -= state->times[index];
    }

    if (index >= end) {
        return -1;
    }

    bezier_cubic_evaluate((f32)time,
                (f32)state->times[index],
                state->first[index],
                state->second[index].first,
                state->second[index].second,
                state->first[index + 1],
                out);
    return index;
}

/* --- 0x80165EE4: build a spline path from a node list --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the path
 * state and its point and output tables are host objects that every reader declares
 * with host pointers (count, values, points, outputs), so they are allocated at their
 * host sizes; retail's 0x1C-byte state and 4- and 8-byte-per-entry tables held half the
 * host pointers, and the writes ran past the blocks.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Allocates the state for count + 1 points: the initial point, then each node's
 * position, two control-point outputs per segment, and fits the spline
 * (bezier_handles_from_points). Returns 0 for no nodes or a failed state allocation.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
SplinePathBuildState *spline_path_build_twin(s32 count,
                             SplinePathBuildRecord *records,
                             Vec3f *initial)
{
    SplinePathBuildState *state;
    u32 i;

    if (count <= 0) {
        return 0;
    }

    state = arena_allocate_counted_list0(1, sizeof(SplinePathBuildState));
    if (state == 0) {
        return 0;
    }

    state->count = count + 1;
    state->points = arena_allocate_counted_list0(1, state->count * sizeof(Vec3f *));
    state->outputs = arena_allocate_counted_list0(1, state->count * 2 * sizeof(Vec3f *));
    state->values = arena_allocate_counted_list0(1, state->count * 4);

    state->points[0] = arena_allocate_counted_list0(1, 12);
    state->points[0]->x = initial->x;
    state->points[0]->y = initial->y;
    state->points[0]->z = initial->z;

    for (i = 0; i < state->count - 1; i++) {
        state->points[i + 1] = arena_allocate_counted_list0(1, 12);
        state->outputs[2 * i] = arena_allocate_counted_list0(1, 12);
        state->outputs[2 * i + 1] = arena_allocate_counted_list0(1, 12);

        state->points[i + 1]->x = records[i].x;
        state->points[i + 1]->y = records[i].y;
        state->points[i + 1]->z = records[i].z;
    }

    for (i = 0; i < state->count - 1; i++) {
        Vec3f *first = state->points[i + 1];
        Vec3f *second = state->points[i];
        f32 speed = records[i].value_18;
        f32 dx = first->x - second->x;
        f32 dy = first->y - second->y;
        f32 dz = first->z - second->z;
        f32 distance;

        if (3.4028235e38f == speed) {
            speed = 0.35f;
        }
        distance = math_signed_sqrt((dx * dx) + (dy * dy) + (dz * dz));
        state->values[i] = (s32)(distance / speed);
    }

    bezier_handles_from_points(state->count, state->points, state->outputs);
    return state;
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */
#pragma STDC FP_CONTRACT OFF

__declspec(section ".rodata") const PoseLinkStartIntVec keyed_path_rotation_step = {0, 0, 0};
