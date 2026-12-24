/*
 * field_scripts: the untei and hasigo1 handlers and their kin, scripted route tasks with their own collision.
 */

#include "guest.h"
#include "ground_pool.h"
#include "pad_record.h"
#include "vec3f.h"
#include "field_actor.h"
#include "live_camera.h"
#include "climb_end_volume.h"
#include "field_scripts_flags.h"

typedef signed int s32;

typedef unsigned char u8;
typedef float f32;
typedef unsigned int u32;
typedef signed short s16;
typedef unsigned short u16;
typedef signed char s8;

typedef struct FadingModelTaskTask {
    char pad_00[0x19];
    u8 state_19;
    char pad_1A[0x06];
    f32 timer_20;
    FieldActor *object_24;
} FadingModelTaskTask;

typedef struct ScriptedStandInTaskObject {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    FieldActor *child_24;
} ScriptedStandInTaskObject;

typedef struct StickSectorRelativeToActorObj {
    unsigned char pad_00[0x48];
    s32 angle_48;
} StickSectorRelativeToActorObj;

typedef f32 PointSectorFromFacingOriginMatrix[4][4];

typedef struct FieldShipGroundFeetQuery {
    u32 word_00;
    u32 word_04;
    u32 word_08;
    u32 word_0C;
    u32 word_10;
    u32 word_14;
    u32 word_18;
    u32 word_1C;
    u32 word_20;
    u16 flags_24;
    u16 half_26;
    u32 word_28;
    u32 word_2C;
    u32 word_30;
} FieldShipGroundFeetQuery;

typedef struct FieldShipGroundFeetSelf {
    u8 pad_000[0x38];
    Vec3f position_38;
    u8 pad_044[4];
    s32 angle_48;
    u8 pad_04C[0x8C];
    Vec3f direction_D8;
    u8 pad_0E4[0xD4];
    GuestPtr query_1B8;
} FieldShipGroundFeetSelf;

typedef struct FieldShipGroundFeetTable {
    u8 pad_00[0x60];
    Vec3f points_60[3];
} FieldShipGroundFeetTable;

typedef struct PlayerCarriedMoveByStickObject {
    u8 pad_000[0x38];
    f32 field_038;
    f32 field_03C;
    f32 field_040;
    s32 rotation_044[3];
    u8 pad_050[0x7C];
    Vec3f direction_0CC;
    Vec3f source_0D8;
    u8 pad_0E4[0x20];
    f32 saved_104;
    f32 saved_108;
    f32 saved_10C;
} PlayerCarriedMoveByStickObject;

typedef struct PlayerCarriedWalkStepResource {
    u8 pad_000[4];
    u32 field_004;
} PlayerCarriedWalkStepResource;

typedef struct PlayerCarriedWalkStepGate {
    s32 first;
    s32 second;
    s32 third;
} PlayerCarriedWalkStepGate;

typedef struct PlayerCarriedWalkStepObject {
    u8 pad_000[0x38];
    f32 field_038;
    f32 field_03C;
    f32 field_040;
    u8 pad_044[0x84];
    s32 field_0C8;
    u8 pad_0CC[0x1C];
    unsigned int resource_0E8 /* guest address: PlayerCarriedWalkStepResource * */;
    u8 pad_0EC[0x18];
    u8 field_104[0x24];
    u8 pad_128[0x3C];
    f32 field_164;
    u8 pad_168[4];
    s16 field_16C;
    u8 pad_16E[2];
    s16 field_170;
    s16 field_172;
    u8 pad_174[0x18];
    f32 field_18C;
    f32 field_190;
    u8 pad_194[0x0C];
    f32 field_1A0;
    u8 pad_1A4[4];
    f32 field_1A8;
} PlayerCarriedWalkStepObject;

typedef struct PlayerCarriedRunStepObject {
    u8 pad_000[0x38];
    f32 field_038;
    f32 field_03C;
    f32 field_040;
    u8 pad_044[0xA4];
    unsigned int resource_0E8 /* guest address: PlayerCarriedWalkStepResource * */;
    u8 pad_0EC[0x18];
    u8 field_104[0x24];
    u8 pad_128[0x3C];
    f32 field_164;
    u8 pad_168[4];
    s16 field_16C;
    u8 pad_16E[2];
    s16 field_170;
    s16 field_172;
    u8 pad_174[0x18];
    f32 field_18C;
    f32 field_190;
    u8 pad_194[0x0C];
    f32 field_1A0;
    u8 pad_1A4[4];
    f32 field_1A8;
} PlayerCarriedRunStepObject;

typedef struct PlayerCarriedFastStepLimit {
    u8 pad_00[0x04];
    u32 value_04;
} PlayerCarriedFastStepLimit;

typedef struct PlayerCarriedFastStepState {
    u8 pad_000[0x38];
    f32 field_038;
    f32 field_03C;
    f32 field_040;
    u8 pad_044[0xA4];
    unsigned int limit_E8 /* guest address: PlayerCarriedFastStepLimit * */;
    u8 pad_0EC[0x18];
    f32 field_104;
    f32 field_108;
    f32 field_10C;
    u8 pad_110[0x54];
    f32 field_164;
    u8 pad_168[0x08];
    u16 state_170;
    u16 state_172;
    u8 pad_174[0x18];
    f32 field_18C;
    f32 field_190;
    u8 pad_194[0x0C];
    f32 field_1A0;
    u8 pad_1A4[0x04];
    f32 field_1A8;
} PlayerCarriedFastStepState;

typedef struct PlayerCarriedStandStepState {
    u8 pad_000[0x44];
    s32 rotation_044[3];
    u8 pad_050[0x70];
    s32 rotation_source_0C0[3];
    Vec3f direction_0CC;
    Vec3f source_0D8;
    u8 pad_0E4[0x8C];
    u16 field_170;
    u16 state_172;
    u8 pad_174[0x18];
    f32 field_18C;
} PlayerCarriedStandStepState;

typedef struct ScriptedCollisionObjectTaskOwner {
    u8 pad_000[0x19];
    u8 state_019;
    u8 pad_01A[0xA];
    FieldActor *child_024;
} ScriptedCollisionObjectTaskOwner;

typedef struct ScriptedCollisionObjectTaskResource {
    u8 pad_000[0x04];
    s32 field_004;
    u8 pad_008[0x0C];
    s16 flags_014;
} ScriptedCollisionObjectTaskResource;

typedef struct CarriedObjectRouteTaskObject CarriedObjectRouteTaskObject;
typedef struct CarriedObjectRouteTaskOwner {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    CarriedObjectRouteTaskObject *child_24;
} CarriedObjectRouteTaskOwner;

typedef struct CarriedObjectRouteTaskList {
    s32 count_00;
    u8 pad_04[0x20];
    s32 value_24;
    s32 value_28;
    s32 value_2C;
    u8 pad_30[4];
    s32 value_34;
} CarriedObjectRouteTaskList;

typedef struct CarriedObjectRouteTaskGroup {
    u8 pad_00[0x10];
    GuestPtr list_10;
    u8 pad_14[0x30];
    f32 x_44;
    f32 y_48;
    f32 z_4C;
} CarriedObjectRouteTaskGroup;

typedef struct CarriedObjectRouteTaskObject {
    u8 pad_000[0x38];
    f32 x_038;
    f32 y_03C;
    f32 z_040;
    s32 rotation_044[3];
    u8 pad_050[0xB0];
    GuestPtr resource_100;
    f32 saved_x_104;
    f32 saved_y_108;
    f32 saved_z_10C;
    u8 pad_110[0x6A];
    u16 selector_17A;
    u8 pad_17C[0x40];
    GuestPtr resource_1BC;
    u8 pad_1C0[0x8];
    GuestPtr group_1C8;
} CarriedObjectRouteTaskObject;

typedef struct CarriedObjectRouteTaskShip {
    u8 pad_00[0x24];
    CarriedObjectRouteTaskObject *route_24;
} CarriedObjectRouteTaskShip;

typedef struct CarriedObjectRouteTaskResource {
    u8 pad_00[0x1C];
    GuestPtr position_1C;
    u8 pad_20[4];
    GuestPtr rotation_24;
} CarriedObjectRouteTaskResource;

typedef struct ScriptedRouteCollisionTaskResource {
    u8 pad_00[0x20];
    GuestPtr target_20;
} ScriptedRouteCollisionTaskResource;

typedef struct ScriptedRouteCollisionTaskChild {
    u8 pad_000[0x38];
    f32 field_038;
    f32 field_03C;
    f32 field_040;
    u8 pad_044[4];
    s32 field_048;
    s32 field_04C;
    u8 pad_050[0xB0];
    GuestPtr resource_100;
    f32 field_104;
    f32 field_108;
    f32 field_10C;
    u8 pad_110[0xA8];
    GuestPtr handle_1B8;
    GuestPtr resource_1BC;
    u8 pad_1C0[0x4C];
    s32 field_20C;
    s32 field_210;
    s32 field_214;
} ScriptedRouteCollisionTaskChild;

typedef struct ScriptedRouteCollisionTaskObject {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    ScriptedRouteCollisionTaskChild *child_24;
} ScriptedRouteCollisionTaskObject;

typedef struct Actor Actor;
typedef struct Link {
    u8 pad_00[0x24];
    Actor *actor;
} Link;

typedef struct ParamList {
    s32 count;
    s32 values[0x27];
} ParamList;

typedef struct ParamGroup {
    u8 pad_00[0x10];
    GuestPtr primary;
    u8 pad_14[8];
    GuestPtr parameters;
} ParamGroup;

typedef struct Query {
    u32 pad_00;
    u32 busy;
    u32 identifier;
    u8 pad_0C[6];
    u16 type;
    u8 pad_14[4];
    GuestPtr position;
    u32 pad_1C;
    GuestPtr rotation;
} Query;

typedef struct QueryHolder {
    u8 pad_00[0x14];
    Query *query;
} QueryHolder;

typedef struct Collision {
    u8 pad_00[0x28];
    u16 first;
    u16 second;
} Collision;

typedef struct MoveRequest {
    Vec3f position;
    u8 pad_0C[12];
    f32 speed;
    s32 animation;
    s32 resource;
    f32 rate;
    s32 selector;
    u32 continuation;
} MoveRequest;

typedef struct Actor {
    u8 pad_000[0x38];
    Vec3f position;
    s32 rotation_x;
    s32 heading;
    s32 rotation_z;
    u8 pad_050[0xB4];
    Vec3f query_position;
    u8 pad_110[0x60];
    u16 action;
    u16 state;
    u8 pad_174[0x1C];
    f32 speed;
    u8 pad_194[4];
    s32 changed;
    s32 mode;
    u8 pad_1A0[8];
    f32 blend;
    u8 pad_1AC[0xC];
    GuestPtr collision;
    GuestPtr spatial;
    u8 pad_1C0[4];
    GuestPtr query_holder;
    GuestPtr params;
    u8 pad_1CC[0x20];
    s8 effect_active;
    u8 pad_1ED[0x4F];
    u32 effect;
    u8 pad_240[0xC];
    f32 angle_step;
    f32 move_step;
    f32 fall_step;
    f32 follow_step;
    GuestPtr lower;
    GuestPtr upper;
} Actor;

typedef struct CollisionState {
    u8 pad_00[0x28];
    u16 field_28;
    u16 field_2A;
} CollisionState;

typedef struct TargetObject {
    u8 pad_00[0x38];
    Vec3f position_38;
    u8 pad_44[0x174];
    unsigned int collision_1B8 /* guest address: CollisionState * */;
} TargetObject;

typedef struct Vec3s32 {
    s32 x;
    s32 y;
    s32 z;
} Vec3s32;

typedef struct Matrix4x4 {
    f32 m[4][4];
} Matrix4x4;

typedef struct ShipStopFindAheadResource {
    u8 pad_00[0x08];
    u32 field_08;
    u8 pad_0C[0x04];
    u16 field_10;
    u16 field_12;
    u8 pad_14[0x04];
    GuestPtr position_18;
    u8 pad_1C[0x04];
    GuestPtr rotation_20;
} ShipStopFindAheadResource;

typedef struct ShipStopFindAheadLink {
    u8 pad_00[0x04];
    u32 field_04;
} ShipStopFindAheadLink;

typedef struct ShipStopFindAheadState {
    u8 pad_000[0x38];
    f32 field_038;
    f32 field_03C;
    f32 field_040;
    u32 field_044;
    u32 field_048;
    u32 field_04C;
    u8 pad_050[0x178];
    GuestPtr link_1C8;
} ShipStopFindAheadState;

typedef struct ShipStopFindAheadInput {
    u8 pad_00[0x18];
    GuestPtr position_18;
    u8 pad_1C[0x04];
    GuestPtr rotation_20;
} ShipStopFindAheadInput;

typedef struct ActorGate {
    s32 blocked;
    s32 mode_or_override;
    s32 mode;
} ActorGate;

typedef struct PlayerGroundStandStepState {
    u8 pad_000[0xC8];
    s32 field_C8;
    u8 pad_CC[0x164 - 0xCC];
    f32 field_164;
    u8 pad_168[4];
    u16 state_16C;
    u16 state_16E;
    u16 state_170;
    u16 state_172;
    u8 pad_174[0x18C - 0x174];
    f32 field_18C;
    f32 field_190;
    u8 pad_194[0x1E0 - 0x194];
    f32 field_1E0;
} PlayerGroundStandStepState;

typedef struct PlayerShipDockMotionCount {
    u8 pad_00[0x10];
    GuestPtr value_10;
} PlayerShipDockMotionCount;

typedef struct PlayerShipDockMotionValue {
    s32 type_00;
    u8 pad_004[0x20];
    s32 count_24;
} PlayerShipDockMotionValue;

typedef struct PlayerShipDockMotionBridge {
    u8 pad_000[0x1C8];
    GuestPtr count_1C8;
} PlayerShipDockMotionBridge;

typedef struct PlayerShipDockMotionLink {
    u8 pad_00[4];
    GuestPtr bridge_04;
} PlayerShipDockMotionLink;

typedef struct PlayerShipDockMotionContainer {
    u8 pad_00[0x10];
    PlayerShipDockMotionLink *link_10;
} PlayerShipDockMotionContainer;

typedef struct PlayerShipDockMotionState {
    u8 pad_000[0x38];
    Vec3f position_38;
    s32 rotation_44;
    s32 rotation_48;
    s32 rotation_4C;
    u8 pad_050[0x98];
    GuestPtr animation_E8;
    u8 pad_EC[0x18];
    Vec3f position_104;
    s32 field_110;
    s32 field_114;
    s32 field_118;
    u8 pad_11C[0x54];
    u16 state_170;
    u16 state_172;
    u8 pad_174[0x18];
    f32 frame_18C;
    f32 field_190;
    u8 pad_194[4];
    s32 field_198;
    s32 field_19C;
    u8 pad_1A0[0x18];
    GuestPtr resource_1B8;
    u8 pad_1BC[8];
    GuestPtr container_1C4;
} PlayerShipDockMotionState;

typedef struct PlayerShipDockMotionOutput {
    Vec3f position;
    s32 rotation[3];
    u8 pad_18[0x0C];
} PlayerShipDockMotionOutput;

typedef struct PlayerBarsHangStepState {
    u8 pad_000[0x170];
    u16 state_170;
    u16 state_172;
    u8 pad_174[0x1C];
    f32 field_190;
} PlayerBarsHangStepState;

typedef struct PlayerBarsForwardStepState {
    u8 pad_000[0x38];
    Vec3f position_38;
    s32 rotation_44;
    s32 rotation_48;
    s32 rotation_4C;
    u8 pad_050[0x98];
    unsigned int animation_E8 /* guest address: void * */;
    u8 pad_EC[0x18];
    Vec3f position_104;
    s32 field_110;
    s32 field_114;
    s32 field_118;
    u8 pad_11C[0x54];
    u16 state_170;
    u16 state_172;
    u8 pad_174[0x18];
    f32 frame_18C;
    f32 field_190;
    u8 pad_194[4];
    s32 field_198;
    s32 field_19C;
} PlayerBarsForwardStepState;

typedef struct PlayerShipTurnInPlaceAsset {
    s32 type_00;
    u8 pad_004[0xAC - 0x04];
    GuestPtr resource_AC;
} PlayerShipTurnInPlaceAsset;

typedef struct PlayerShipTurnInPlaceContainer {
    u8 pad_00[0x1C];
    GuestPtr asset_1C;
} PlayerShipTurnInPlaceContainer;

typedef struct PlayerShipTurnInPlaceState {
    u8 pad_000[0x38];
    Vec3f position_38;
    s32 rotation_44;
    s32 rotation_48;
    s32 rotation_4C;
    u8 pad_050[0x98];
    GuestPtr animation_E8;
    u8 pad_EC[0x18];
    Vec3f position_104;
    s32 field_110;
    s32 field_114;
    s32 field_118;
    u8 pad_11C[0x54];
    u16 state_170;
    u16 state_172;
    u8 pad_174[0x18];
    f32 frame_18C;
    f32 field_190;
    u8 pad_194[4];
    s32 field_198;
    s32 field_19C;
    u8 pad_1A0[0x28];
    GuestPtr container_1C8;
} PlayerShipTurnInPlaceState;

typedef struct PlayerClimbMotionStepRecord {
    Vec3f position;
    f32 field_0C;
    f32 field_10;
    u32 field_14;
    f32 field_18;
    s32 field_1C;
    s32 field_20;
    f32 field_24;
    u32 field_28;
    s32 field_2C;
} PlayerClimbMotionStepRecord;

typedef struct PlayerClimbMotionStepResource {
    u8 pad_00[0x2A];
    u16 identifier;
} PlayerClimbMotionStepResource;

typedef struct PlayerClimbMotionStepState {
    u8 pad_000[0x38];
    Vec3f position_38;
    s32 rotation_44;
    s32 rotation_48;
    s32 rotation_4C;
    u8 pad_050[0x98];
    unsigned int animation_E8 /* guest address: void * */;
    u8 pad_EC[0x18];
    Vec3f position_104;
    s32 field_110;
    s32 field_114;
    s32 field_118;
    u8 pad_11C[0x54];
    u16 state_170;
    u16 state_172;
    u8 pad_174[0x18];
    f32 frame_18C;
    f32 field_190;
    u8 pad_194[4];
    s32 field_198;
    s32 field_19C;
    u8 pad_1A0[0x18];
    unsigned int resource_1B8 /* guest address: PlayerClimbMotionStepResource * */;
} PlayerClimbMotionStepState;

typedef struct PlayerClimbMotionStepValue {
    u8 pad_00[4];
    u32 value_04;
} PlayerClimbMotionStepValue;

typedef struct PlayerClimbMotionStepDescriptor {
    u8 pad_00[0x18];
    unsigned int position_18 /* guest address: PointSectorFromFacingOriginVec3f * */;
    u8 pad_1C[4];
    unsigned int field_20 /* guest address: PlayerClimbMotionStepValue * */;
} PlayerClimbMotionStepDescriptor;

typedef struct ShipMotionGroundTestState {
    u8 pad_000[0x38];
    Vec3f position_038;
    s32 rotation_044;
    s32 rotation_048;
    s32 rotation_04C;
    u8 pad_050[0x64];
    f32 field_0B4;
    f32 field_0B8;
    f32 field_0BC;
    s32 rotation_0C0;
    s32 rotation_0C4;
    s32 rotation_0C8;
    u8 pad_0CC[0xA0];
    s16 field_16C;
    u8 pad_16E[0x4A];
    GuestPtr field_1B8;
} ShipMotionGroundTestState;

typedef struct ShipMotionGroundTestAnimation {
    u8 pad_00[4];
    u32 frame_count_04;
} ShipMotionGroundTestAnimation;

typedef struct ShipMotionGroundTestInner {
    s32 type_00;
    u8 pad_04[0x20];
    s32 value_24;
} ShipMotionGroundTestInner;

typedef struct ShipMotionGroundTestMiddle {
    u8 pad_00[0x10];
    GuestPtr field_10;
} ShipMotionGroundTestMiddle;

typedef struct ShipMotionGroundTestContainer {
    u8 pad_000[0x1C8];
    GuestPtr field_1C8;
} ShipMotionGroundTestContainer;

typedef struct ShipMotionGroundTestRoot {
    u8 pad_00[4];
    GuestPtr field_04;
} ShipMotionGroundTestRoot;

typedef struct PlayerShipTurnOntoDockClock {
    s32 frame_00;
    u8 pad_04[0x20];
    s32 value_24;
} PlayerShipTurnOntoDockClock;

typedef struct PlayerShipTurnOntoDockClockHolder {
    u8 pad_00[0x10];
    GuestPtr clock_10;
} PlayerShipTurnOntoDockClockHolder;

typedef struct PlayerShipTurnOntoDockOwner {
    u8 pad_000[0x1C8];
    GuestPtr holder_1C8;
} PlayerShipTurnOntoDockOwner;

typedef struct PlayerShipTurnOntoDockHeading {
    u8 pad_00[4];
    s32 angle_04;
} PlayerShipTurnOntoDockHeading;

typedef struct PlayerShipTurnOntoDockList {
    s32 count_00;
    void *animations_04[1];
} PlayerShipTurnOntoDockList;

typedef struct PlayerShipTurnOntoDockContext {
    u8 pad_00[0x1C];
    GuestPtr list_1C;
} PlayerShipTurnOntoDockContext;

typedef struct PlayerShipTurnOntoDockState {
    u8 pad_000[0x38];
    Vec3f position_38;
    s32 rotation_44;
    s32 rotation_48;
    s32 rotation_4C;
    u8 pad_050[0x64];
    Vec3f offset_B4;
    s32 turn_C0;
    s32 turn_C4;
    s32 turn_C8;
    u8 pad_0CC[0x1C];
    GuestPtr animation_E8;
    u8 pad_EC[0x18];
    Vec3f position_104;
    s32 field_110;
    s32 field_114;
    s32 field_118;
    u8 pad_11C[0x50];
    s16 flag_16C;
    u8 pad_16E[2];
    u16 state_170;
    u16 state_172;
    u8 pad_174[0x18];
    f32 frame_18C;
    f32 field_190;
    u8 pad_194[4];
    s32 field_198;
    s32 field_19C;
    u8 pad_1A0[0x18];
    GuestPtr resource_1B8;
    u8 pad_1BC[0xC];
    GuestPtr context_1C8;
    u8 pad_1CC[0x20];
    u8 flag_1EC;
    u8 pad_1ED[0x1F];
    s32 direction_20C;
    u8 pad_210[0x2C];
    u32 handle_23C;
} PlayerShipTurnOntoDockState;

typedef struct RouteDescriptor {
    u8 pad_00[0x2C];
} RouteDescriptor;

typedef struct RouteState {
    u8 pad_000[0x38];
    f32 position_x_038;
    f32 position_y_03C;
    f32 position_z_040;
    s32 rotation_x_044;
    s32 rotation_y_048;
    s32 rotation_z_04C;
    u8 pad_050[0xB4];
    Vec3f position_104;
    s32 field_110;
    s32 field_114;
    s32 field_118;
    u8 pad_11C[0x54];
    u16 state_170;
    u16 state_172;
    u8 pad_174[0x1C];
    f32 field_190;
    u8 pad_194[4];
    s32 field_198;
    s32 field_19C;
    u8 pad_1A0[0x1C];
    unsigned int descriptor_1BC /* guest address: RouteDescriptor * */;
    u8 pad_1C0[0x2C];
    s8 sound_active_1EC;
    u8 pad_1ED[0x4F];
    s32 sound_handle_23C;
} RouteState;

typedef struct PlayerRopeHoldStepRouteState {
    u8 pad_000[0x38];
    f32 position_x_038;
    f32 position_y_03C;
    f32 position_z_040;
    s32 rotation_x_044;
    s32 rotation_y_048;
    s32 rotation_z_04C;
    u8 pad_050[0xC0];
    s32 field_110;
    s32 field_114;
    s32 field_118;
    u8 pad_11C[0x54];
    u16 state_170;
    u16 state_172;
    u8 pad_174[0x1C];
    f32 field_190;
    u8 pad_194[4];
    s32 field_198;
    s32 field_19C;
    u8 pad_1A0[0x1C];
    unsigned int descriptor_1BC /* guest address: RouteDescriptor * */;
    u8 pad_1C0[0x2C];
    s8 sound_active_1EC;
    u8 pad_1ED[0x4F];
    s32 sound_handle_23C;
} PlayerRopeHoldStepRouteState;

typedef struct PlayerClimbMountStepRouteState {
    u8 pad_000[0x38];
    f32 position_x_038;
    f32 position_y_03C;
    f32 position_z_040;
    s32 rotation_x_044;
    s32 rotation_y_048;
    s32 rotation_z_04C;
    u8 pad_050[0x64];
    Vec3f velocity_0B4;
    s32 rotation_0C0;
    s32 rotation_0C4;
    s32 rotation_0C8;
    u8 pad_0CC[0x1C];
    unsigned int animation_E8 /* guest address: void * */;
    u8 pad_EC[0x18];
    Vec3f saved_position_104;
    u8 pad_110[0x5C];
    u16 state_16C;
    u16 state_16E;
    u16 state_170;
    u16 state_172;
    u8 pad_174[0x18];
    f32 frame_step_18C;
    f32 timer_190;
    u8 pad_194[4];
    s32 active_198;
    s32 complete_19C;
    u8 pad_1A0[0x18];
    unsigned int route_1B8 /* guest address: void * */;
    u8 pad_1BC[0x30];
    u8 field_1EC;
} PlayerClimbMountStepRouteState;

typedef struct EffectRecord {
    f32 x;
    f32 z;
    f32 target_x;
    u8 pad_00C[0x0C];
    f32 scale;
    s32 kind;
    s32 mask;
    f32 height;
    u32 id;
    s32 mode;
} EffectRecord;

typedef struct PlayerClimbMountStepRouteDescriptor {
    u8 pad_00[0x12];
    u16 kind;
    u8 pad_14[4];
    unsigned int position /* guest address: PointSectorFromFacingOriginVec3f * */;
} PlayerClimbMountStepRouteDescriptor;

typedef struct RouteList {
    s32 count_00;
    u8 pad_04[0x28];
    GuestPtr animations_2C[1];
} RouteList;

typedef struct OwnerLink {
    u8 pad_00[4];
    GuestPtr owner_04;
} OwnerLink;

typedef struct OwnerHolder {
    u8 pad_00[0x10];
    OwnerLink *link_10;
} OwnerHolder;

typedef struct SpawnRecord {
    Vec3f position;
    u8 pad_0C[0x0C];
    f32 field_18;
    u32 field_1C;
    u32 field_20;
    f32 field_24;
    u32 field_28;
    u32 field_2C;
} SpawnRecord;

typedef struct PlayerShipDockAtStopRouteDescriptor {
    u8 pad_00[0x12];
    u16 type_12;
    u8 pad_14[4];
    GuestPtr position_18;
    u8 pad_1C[4];
    GuestPtr source_20;
} PlayerShipDockAtStopRouteDescriptor;

typedef struct RouteChild {
    u8 pad_00[0x2A];
    u16 identifier_2A;
} RouteChild;

_Static_assert(sizeof(FieldShipGroundFeetQuery) == 0x34, "the collision state is 0x34 bytes");
_Static_assert(__builtin_offsetof(FieldShipGroundFeetSelf, direction_D8) == 0xD8, "actor +0xD8 keeps its retail offset");
_Static_assert(__builtin_offsetof(FieldShipGroundFeetSelf, query_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(sizeof(FieldShipGroundFeetSelf) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(CarriedObjectRouteTaskOwner, state_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(CarriedObjectRouteTaskOwner, child_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(CarriedObjectRouteTaskGroup, x_44) == 0x44, "record position is retail +0x44");
_Static_assert(__builtin_offsetof(CarriedObjectRouteTaskObject, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(CarriedObjectRouteTaskObject, selector_17A) == 0x17A, "actor +0x17A keeps its retail offset");
_Static_assert(__builtin_offsetof(CarriedObjectRouteTaskObject, resource_1BC) == 0x1BC, "actor model descriptor is retail +0x1BC");
_Static_assert(__builtin_offsetof(CarriedObjectRouteTaskObject, group_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(CarriedObjectRouteTaskObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(CarriedObjectRouteTaskShip, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(CarriedObjectRouteTaskResource, position_1C) == __builtin_offsetof(SkiesGroundNode, position_1C), "pool node position pointer is retail +0x1C");
_Static_assert(__builtin_offsetof(CarriedObjectRouteTaskResource, rotation_24) == __builtin_offsetof(SkiesGroundNode, rotation_24), "pool node rotation pointer is retail +0x24");
_Static_assert(__builtin_offsetof(ScriptedRouteCollisionTaskResource, target_20) == 0x20, "the volume list header keeps its retail offsets");
_Static_assert(__builtin_offsetof(ScriptedRouteCollisionTaskChild, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(ScriptedRouteCollisionTaskChild, handle_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(ScriptedRouteCollisionTaskChild, resource_1BC) == 0x1BC, "actor model descriptor is retail +0x1BC");
_Static_assert(__builtin_offsetof(ScriptedRouteCollisionTaskChild, field_214) == 0x214, "actor +0x214 keeps its retail offset");
_Static_assert(sizeof(ScriptedRouteCollisionTaskChild) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScriptedRouteCollisionTaskObject, state_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(ScriptedRouteCollisionTaskObject, child_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(Link, actor) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ParamGroup, parameters) == 0x1C, "record chunk list is retail +0x1C");
_Static_assert(__builtin_offsetof(Query, position) == 0x18, "the volume list's position word is retail +0x18");
_Static_assert(__builtin_offsetof(Query, rotation) == 0x20, "the volume list's rotation word is retail +0x20");
_Static_assert(__builtin_offsetof(Actor, query_position) == 0x104, "actor +0x104 keeps its retail offset");
_Static_assert(__builtin_offsetof(Actor, action) == 0x170, "actor +0x170 keeps its retail offset");
_Static_assert(__builtin_offsetof(Actor, collision) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(Actor, spatial) == 0x1BC, "actor model descriptor is retail +0x1BC");
_Static_assert(__builtin_offsetof(Actor, query_holder) == 0x1C4, "actor query holder is retail +0x1C4");
_Static_assert(__builtin_offsetof(Actor, params) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(Actor, effect_active) == 0x1EC, "actor +0x1EC keeps its retail offset");
_Static_assert(__builtin_offsetof(Actor, effect) == 0x23C, "actor sound handle is retail +0x23C");
_Static_assert(__builtin_offsetof(Actor, lower) == 0x25C, "actor lower ship task is retail +0x25C");
_Static_assert(__builtin_offsetof(Actor, upper) == 0x260, "actor upper ship task is retail +0x260");
_Static_assert(sizeof(Actor) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipStopFindAheadResource, rotation_20) == 0x20, "the volume list header keeps its retail offsets");
_Static_assert(__builtin_offsetof(ShipStopFindAheadState, field_04C) == 0x04C, "actor +0x4C keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipStopFindAheadState, link_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(ShipStopFindAheadState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipStopFindAheadInput, rotation_20) == 0x20, "the volume list header keeps its retail offsets");
_Static_assert(__builtin_offsetof(PlayerShipDockMotionBridge, count_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(PlayerShipDockMotionLink, bridge_04) == 0x04, "the volume list's owner is retail +0x04");
_Static_assert(__builtin_offsetof(PlayerShipDockMotionState, animation_E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(PlayerShipDockMotionState, position_104) == 0x104, "actor +0x104 keeps its retail offset");
_Static_assert(__builtin_offsetof(PlayerShipDockMotionState, state_170) == 0x170, "actor +0x170 keeps its retail offset");
_Static_assert(__builtin_offsetof(PlayerShipDockMotionState, field_19C) == 0x19C, "actor +0x19C keeps its retail offset");
_Static_assert(__builtin_offsetof(PlayerShipDockMotionState, resource_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(PlayerShipDockMotionState, container_1C4) == 0x1C4, "actor query holder is retail +0x1C4");
_Static_assert(sizeof(PlayerShipDockMotionState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(PlayerShipTurnInPlaceAsset, resource_AC) == 0xAC, "chunk list entry 42 is retail +0xAC");
_Static_assert(__builtin_offsetof(PlayerShipTurnInPlaceContainer, asset_1C) == 0x1C, "record chunk list is retail +0x1C");
_Static_assert(__builtin_offsetof(PlayerShipTurnInPlaceState, animation_E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(PlayerShipTurnInPlaceState, position_104) == 0x104, "actor +0x104 keeps its retail offset");
_Static_assert(__builtin_offsetof(PlayerShipTurnInPlaceState, state_170) == 0x170, "actor +0x170 keeps its retail offset");
_Static_assert(__builtin_offsetof(PlayerShipTurnInPlaceState, field_19C) == 0x19C, "actor +0x19C keeps its retail offset");
_Static_assert(__builtin_offsetof(PlayerShipTurnInPlaceState, container_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(PlayerShipTurnInPlaceState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipMotionGroundTestState, rotation_0C8) == 0x0C8, "actor +0xC8 keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipMotionGroundTestState, field_16C) == 0x16C, "actor +0x16C keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipMotionGroundTestState, field_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(sizeof(ShipMotionGroundTestState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipMotionGroundTestContainer, field_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ShipMotionGroundTestRoot, field_04) == 0x04, "the volume list's owner is retail +0x04");
_Static_assert(sizeof(ShipMotionGroundTestRoot) <= 0x34, "the volume list header keeps its retail 0x34 bytes");
_Static_assert(__builtin_offsetof(PlayerShipTurnOntoDockOwner, holder_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(PlayerShipTurnOntoDockContext, list_1C) == 0x1C, "record chunk list is retail +0x1C");
_Static_assert(__builtin_offsetof(PlayerShipTurnOntoDockState, animation_E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(PlayerShipTurnOntoDockState, flag_16C) == 0x16C, "actor +0x16C keeps its retail offset");
_Static_assert(__builtin_offsetof(PlayerShipTurnOntoDockState, field_19C) == 0x19C, "actor +0x19C keeps its retail offset");
_Static_assert(__builtin_offsetof(PlayerShipTurnOntoDockState, resource_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(PlayerShipTurnOntoDockState, context_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(PlayerShipTurnOntoDockState, flag_1EC) == 0x1EC, "actor +0x1EC keeps its retail offset");
_Static_assert(__builtin_offsetof(PlayerShipTurnOntoDockState, direction_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(PlayerShipTurnOntoDockState, handle_23C) == 0x23C, "actor sound handle is retail +0x23C");
_Static_assert(sizeof(PlayerShipTurnOntoDockState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RouteList, animations_2C) == 0x2C, "chunk list entry 10 is retail +0x2C");
_Static_assert(__builtin_offsetof(OwnerLink, owner_04) == 0x04, "the volume list's owner is retail +0x04");
_Static_assert(__builtin_offsetof(PlayerShipDockAtStopRouteDescriptor, source_20) == 0x20, "the volume list header keeps its retail offsets");

extern char field_scripts_constants[];
extern const char carried_object_route_message[];
extern u8 ship_hull_points[];
extern Vec3f facing_sector_origin;
extern Vec3f facing_sector_probe;
extern s32 ship_feet_blocked[3];
extern s32 ship_feet_ground_hits[3];
extern EffectRecord climb_mount_path_follow;
extern u8 player_floor_probe_offsets[];
extern FieldScriptsFlags event_flag_bits;
extern LiveCamera live_camera;
extern s32 ladder_wait_ignore_stick;
extern f32 facing_sector_turn_degrees;
extern s8 move_sound_last_variant;
extern s8 move_sound_last_effect;
extern f32 rope_descent_distance;
extern f32 rope_move_distance;
extern u32 player_change_saved_model;
extern u32 player_change_request;
extern s32 player_climbing_flag;
extern Query *selected_stop_volume;
extern ShipMotionGroundTestRoot *climb_end_volume;
extern PlayerClimbMotionStepDescriptor *player_climb_volume;
extern f32 player_turn_rate;
extern f32 ladder_motion_rate;
extern const f32 player_run_speed;
extern f32 player_walk_speed;
extern f32 player_stick_speed_scale;
extern f32 player_walk_motion_rate;
extern s32 player_still_frames;
extern s32 encounter_gate;
extern s32 player_input_diverted;
extern FieldActor *player_actor;
extern s32 idle_dimmer_frames;
extern s32 fade_overlay_shown;
extern s32 stick_input_locked;

extern double __fabs(double);
extern void camera_set_enabled(s32 enabled);
extern s32 angle_difference_wrapped(s32 angle, s32 offset);
extern void fade_wave_primary_start_bounded(s32 channel, s32 kind, f32 value, f32 limit);
extern void route_task_release(ScriptedStandInTaskObject *object);
extern CarriedObjectRouteTaskShip *field_record_spawned_object(u32 key);
extern s32 actor_surface_move(u8 *object, s32 angle_offset, f32 scale);
extern s32 player_variant_index(void);
extern void player_change_execute(s32 value);
extern void player_pose_carry_and_snapshot(PlayerCarriedWalkStepObject *object);
extern f32 player_stick_move_pitched(FieldActor *object, Vec3f *previous);
extern s32 ground_floor_position_unless_barred(Vec3f *position, Collision *collision);
extern s32 floor_probe_sample_points(s32 mode, void *position, void *data, void *owner);
extern void field_player_volume_push(FieldActor *object);
extern void field_object_release_model(FadingModelTaskTask *task);
extern void player_motion_offsets_clear(PlayerShipTurnOntoDockState *state);
extern void collision_list_follow_actor(RouteState *state, RouteDescriptor *descriptor);
extern void player_object_draw(PlayerShipDockMotionState *state);
extern void player_object_draw_with_follower(PlayerCarriedWalkStepObject *object);
extern void follower_place_beside_ship(PlayerShipDockMotionState *state);
extern void follower_sample_offset(PlayerShipDockMotionOutput *output, PlayerShipDockMotionState *state, void *animation, f32 frame);
extern s32 script_actor_step(FieldActor *child);
extern void actor_script_state_free(FieldActor *child);
extern void actor_script_state_create(ScriptedStandInTaskObject *object);
extern f32 controller_stick_magnitude(s32 index, s32 threshold);
extern f32 controller_stick_degrees(s32 index, s32 threshold);
extern void debug_print_compiled_out(const char *format, ...);
extern void rotation_scaled_fixed_vector(Vec3f *destination, const s32 *transform, s32 angle, f32 scale);
extern void rotation_against_direction_with_roll(s32 rotation[3], const Vec3f *direction, const Vec3f *source);
extern void rotation_turn_fixed_pair_reversed(Vec3f *destination_a, Vec3f *destination_b, Vec3f *rotation);
extern s32 angle_yaw_of_xz(f32 x, f32 z);
extern void angle_pitch_and_yaw_of_vector(s32 *transform, const Vec3f *delta);
extern s32 words_blocks_equal(const void *left, const void *right, u32 count);
extern void words_copy_block(void *destination, const void *source, s32 size);
extern void arena_free_list0(ShipStopFindAheadResource *resource);
extern void arena_free_list0_clone(void *handle);
extern void route_object_draw_with_textures(FieldActor *object);
extern void route_object_draw_plain_wrapped(ScriptedRouteCollisionTaskChild *child);
extern void actor_note_selected_change(s32 event, PlayerCarriedWalkStepObject *object);
extern s32 script_object_queue_path_follow(u32 identifier, s32 count, const MoveRequest *request, ...);
extern s32 script_task_queue_tag0d(u32 identifier);
extern s32 script_object_queue_tag0a(u32 identifier, const Vec3f *rotation, u32 frames, u32 mode, u32 resource, s32 duration);
extern void sound_request_stop_by_id(u32 handle);
extern s32 sound_effect_play(s32 first, s32 second, s32 third);
extern ShipStopFindAheadResource *collision_list_new_box(const void *input);
extern void collision_list_update_world(void *resource);
extern void collision_list_unlink(ShipStopFindAheadResource *resource);
extern ShipStopFindAheadResource *collision_list_notify_next(ShipStopFindAheadResource *source, ShipStopFindAheadResource *after);
extern ShipStopFindAheadResource *collision_list_touch_notify(ShipStopFindAheadResource *source);
extern s32 ground_probe_segment(Vec3f *hit, Vec3f *start, Vec3f *end, void *query);
extern s32 ground_floor_named_mesh(Vec3f *position, void *resource, s32 limit, u16 value);
extern void *ground_probe_state_new(u32 first, u32 second, s32 count);
extern void *collision_resource_find(u16 first, u16 second);
extern void texture_cache_release_list(void *resource, s32 mode);
extern void texture_cache_register_list(void *resource);
extern s32 camera_yaw_between_points(const Vec3f *first, const Vec3f *second);
extern double fn_80262990(double value);
extern double fn_802629B0(double y, double x);
extern f32 geometry_points_distance(const void *first, const void *second);
extern void geometry_three_point_normal(Vec3f *a, Vec3f *b, Vec3f *c, Vec3f *normal);
extern f32 math_signed_sqrt(double value);
extern void render_matrix_transform_point(void *matrix, const Vec3f *input, Vec3f *output);
extern f32 vector_dot_product(Vec3f *first, Vec3f *second);
extern void render_matrix_rotate_zyx(void *matrix, s32 x, s32 y, s32 z);
extern void render_matrix_translate(Matrix4x4 *matrix, f32 x, f32 y, f32 z);
extern void render_matrix_set_identity(void *matrix);
extern f32 vector_normalise(Vec3f *vector);

void fading_model_task(FadingModelTaskTask *task);
void scripted_stand_in_task(ScriptedStandInTaskObject *object);
void untei_handler_task(void* object);
void rope2_handler_task(void* object);
void rope1_handler_task(void* object);
void hasigo3_handler_task(void* object);
void hasigo2_handler_task(void* object);
void hasigo1_handler_task(void* object);
void pla_default_act_handler(void);
s32 stick_sector_relative_to_actor(StickSectorRelativeToActorObj *actor, s32 camera_angle);
s32 point_sector_from_facing_origin(Vec3f *origin, s32 *angles, Vec3f *point);
void field_ship_ground_feet(FieldShipGroundFeetSelf *self);
f32 player_carried_move_by_stick(PlayerCarriedMoveByStickObject *object);
void player_carried_walk_step(PlayerCarriedWalkStepObject *object);
void player_carried_run_step(PlayerCarriedRunStepObject *object);
void player_carried_fast_step(PlayerCarriedFastStepState *state);
void player_carried_stand_step(PlayerCarriedStandStepState *state);
void scripted_collision_object_task(ScriptedCollisionObjectTaskOwner *owner);
void carried_object_route_task(CarriedObjectRouteTaskOwner *owner);
void scripted_route_collision_task(ScriptedRouteCollisionTaskObject *object);
void ship_route_follower(Actor *self);
s32 actor_floor_ahead_test(s32 angle, TargetObject *object);
ShipStopFindAheadResource *ship_stop_find_ahead(ShipStopFindAheadState *state, ShipStopFindAheadInput *input, s32 angle, s32 mode);
void player_ground_move_step(FieldActor *object);
void player_ground_move_ramped_step(FieldActor *object);
void field_player_move_tick(FieldActor *object);
void player_ground_stand_step(PlayerGroundStandStepState *state);
void player_ship_dock_motion(PlayerShipDockMotionState *state);
void player_bars_hang_step(PlayerBarsHangStepState *state);
void player_bars_forward_step(PlayerBarsForwardStepState *state);
void player_bars_back_step(PlayerBarsForwardStepState *state);
void player_ship_turn_in_place(PlayerShipTurnInPlaceState *state);
/* skies: --quick-ladders (src/features/quickmove/quick_move.c, docs/quick-move.md); with it
 * off they change nothing */
extern void skies_quick_ladder_skip(void *actor, f32 frame_before);
extern f32 skies_quick_rope_limit(f32 limit, f32 sub_step);
extern f32 skies_quick_rope_rate(f32 rate);
void player_climb_motion_step(PlayerClimbMotionStepState *state);
s32 ship_motion_ground_test(ShipMotionGroundTestState *state, ShipMotionGroundTestAnimation *animation);
void player_ship_turn_onto_dock(PlayerShipTurnOntoDockState *state);
void player_rope_climb_step(RouteState *state);
void player_rope_hold_step(PlayerRopeHoldStepRouteState *state);
void player_rope_descend_step(PlayerRopeHoldStepRouteState *state);
void player_climb_mount_step(PlayerClimbMountStepRouteState *state);
void player_ladder_wait_step(void *state);
void player_ship_take_off(void *state);
void player_ladder_climb(void *state);
void player_ladder_hold(void *state);
void player_ship_dock_at_stop(void *state);

/* --- 0x8010DEE8: task of a model that fades in, plays and fades out --- */

/*
 * fading_model_task: task of a model that fades in, plays and fades out.
 *
 * Game: fades in at the rate in +0x24C, runs its motion until it ends or its progress enters a
 *   window, then fades out at the rate in +0x258 and releases its model.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void fading_model_task(FadingModelTaskTask *task)
{
    FieldActor *object = task->object_24;
    f32 progress;
    f32 limit;

    switch (task->state_19) {
    case 0:
    case 0xFE:
        object->fade = -1.0f;
        task->state_19 = 1;
        task->timer_20 = -200.0f;
    case 1:
        if (-1.0f != object->speed_24C) {
            route_object_draw_with_textures(object);
            object->fade += 1.0f / object->fade_in_rate_250;
            if (object->fade >= 0.0f) {
                object->fade = 0.0f;
                task->state_19 = 2;
            }
            break;
        }
        object->fade = 0.0f;
        task->state_19 = 2;
    case 2:
        route_object_draw_with_textures(object);
        if (object->mode_198 == 1) {
            task->state_19 = 0xFF;
        }
        progress = object->progress_254;
        limit = object->frame;
        if (progress <= limit && progress + object->step_190 > limit) {
            task->state_19 = 3;
        }
        break;
    case 3:
        route_object_draw_with_textures(object);
        object->fade -= 1.0f / object->scale_258;
        if (object->fade <= -1.0f || object->mode_198 == 1) {
            task->state_19 = 0xFF;
        }
        break;
    case 0xFF:
        field_object_release_model(task);
        break;
    }
}

/* --- 0x8010E074: task of a scripted stand-in for the player --- */

/*
 * scripted_stand_in_task: task of a scripted stand-in for the player.
 *
 * Game: releases its model, runs its script, and at the end posts the request that restores the
 *   player (0x7FFFFFFF) before releasing itself.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void scripted_stand_in_task(ScriptedStandInTaskObject *object)
{
    FieldActor *child = object->child_24;

    switch (object->state_19) {
    case 0:
    case 0xFE:
        if (child->resource_100 != 0) {
            texture_cache_register_list(((void *)skies_host_address(child->resource_100)));
        }
        object->state_19 = 1;
        child->position.x = 100000.0f;
        child->position.y = 100000.0f;
        child->position.z = 100000.0f;
        collision_list_update_world(((void *)skies_host_address(child->resource)));
        actor_script_state_create(object);
        break;
    case 1:
        script_actor_step(child);
        break;
    case 0xFF:
        if (player_change_saved_model != 0) {
            player_change_request = 0x7FFFFFFF;
            player_change_execute(0x7FFFFFFF);
        }
        actor_script_state_free(object->child_24);
        if (child->resource_100 != 0) {
            texture_cache_release_list(((void *)skies_host_address(child->resource_100)), 0);
        }
        route_task_release(object);
        break;
    }
}

/* --- 0x8010E164: "untei" handler --- */

/* "untei" handler (lbl_802E2888): teardown only, when the state byte (+0x19) is 0xFF. */
void untei_handler_task(void* object) {
    if (((unsigned char*)object)[0x19] == 0xFF) {
        field_object_release_model(object);
    }
}

/* --- 0x8010E190: "rope2" handler --- */

/* "rope2" handler (lbl_802E2888): teardown only, when the state byte (+0x19) is 0xFF. */
void rope2_handler_task(void* object) {
    if (((unsigned char*)object)[0x19] == 0xFF) {
        field_object_release_model(object);
    }
}

/* --- 0x8010E1BC: "rope1" handler --- */

/* "rope1" handler (lbl_802E2888): teardown only, when the state byte (+0x19) is 0xFF. */
void rope1_handler_task(void* object) {
    if (((unsigned char*)object)[0x19] == 0xFF) {
        field_object_release_model(object);
    }
}

/* --- 0x8010E1E8: "hasigo3" handler --- */

/* "hasigo3" handler (lbl_802E2888): teardown only, when the state byte (+0x19) is 0xFF. */
void hasigo3_handler_task(void* object) {
    if (((unsigned char*)object)[0x19] == 0xFF) {
        field_object_release_model(object);
    }
}

/* --- 0x8010E214: "hasigo2" handler --- */

/* "hasigo2" handler (lbl_802E2888): teardown only, when the state byte (+0x19) is 0xFF. */
void hasigo2_handler_task(void* object) {
    if (((unsigned char*)object)[0x19] == 0xFF) {
        field_object_release_model(object);
    }
}

/* --- 0x8010E240: "hasigo1" handler --- */

/* "hasigo1" handler (lbl_802E2888): teardown only, when the state byte (+0x19) is 0xFF. */
void hasigo1_handler_task(void* object) {
    if (((unsigned char*)object)[0x19] == 0xFF) {
        field_object_release_model(object);
    }
}

/* --- 0x8010E26C: empty "plaDefaultAct" handler, the first entry of lbl_802E2888 --- */

/* Empty "plaDefaultAct" handler, the first entry of lbl_802E2888. */
void pla_default_act_handler(void) {
}

/* --- 0x8010E270: which way the stick points relative to an actor --- */

/*
 * Classify controller 0's stick direction relative to the actor heading and the
 * camera angle into four 90-degree sectors (0..3); -1 inside the dead zone.
 */
/*
 * stick_sector_relative_to_actor: which way the stick points relative to an actor.
 *
 * Game: turns the stick of controller 0 into an angle, subtracts the actor's heading and the
 *   camera angle and returns the 90 degree sector (0 to 3); -1 inside the dead zone.
 * In: the actor, camera angle.
 * Out: the sector or -1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 stick_sector_relative_to_actor(StickSectorRelativeToActorObj *actor, s32 camera_angle) {
    s32 angle;
    s32 heading;

    /* atan2 in radians * 65536/2pi = 16-bit angle; +0x14/+0x16 are the stick x/y. */
    angle = (s32)(10430.381f * (f32)fn_802629B0(-pad_record_table[0]->stick_y, pad_record_table[0]->stick_x));
    heading = (u16)((actor->angle_48 - camera_angle - 0x4000) - angle);

    /* Stick magnitude must exceed 10.0. */
    if (math_signed_sqrt(((f32)pad_record_table[0]->stick_x * (f32)pad_record_table[0]->stick_x) +
                   ((f32)-pad_record_table[0]->stick_y * (f32)-pad_record_table[0]->stick_y)) > 10.0f) {
        if (heading < 0x2000 || heading >= 0xE000) {
            return 0;
        }
        if (heading >= 0x2000 && heading < 0x6000) {
            return 1;
        }
        if (heading >= 0x6000 && heading < 0xA000) {
            return 2;
        }
        if (heading >= 0xA000 && heading < 0xE000) {
            return 3;
        }
    }

    return -1;
}

/* --- 0x8010E41C: which side of a facing origin a point is on --- */

/*
 * point_sector_from_facing_origin: which side of a facing origin a point is on.
 *
 * Game: moves the origin a fixed offset along its facing, takes the heading from there to the
 *   point relative to the facing and classifies it front, side or back; player_climb_begin wants
 *   2 for a ladder.
 * In: origin, angles, the point.
 * Out: the sector.
 * Side effects: writes facing_sector_origin and facing_sector_probe.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 point_sector_from_facing_origin(Vec3f *origin, s32 *angles, Vec3f *point)
{
    PointSectorFromFacingOriginMatrix matrix;
    Vec3f output;
    Vec3f input;
    s32 result;
    s32 turn;
    /* Two scratch values shared by the three axes; the y axis uses them in the
       opposite roles (retail register assignment). */
    f32 a;
    f32 b;

    ((void (*)(PointSectorFromFacingOriginMatrix))render_matrix_set_identity)(matrix);
    ((void (*)(PointSectorFromFacingOriginMatrix, s32, s32, s32))render_matrix_rotate_zyx)(matrix, angles[0], angles[1], angles[2]);
    input.x = 0.0f;
    input.y = 0.0f;
    input.z = 4.0f;
    ((void (*)(PointSectorFromFacingOriginMatrix, Vec3f *, Vec3f *))render_matrix_transform_point)(matrix, &input, &output);
    a = point->x;
    b = output.x + origin->x;
    facing_sector_origin.x = origin->x;
    facing_sector_probe.x = b;
    input.x = a - b;
    b = point->y;
    a = output.y;
    a = a + origin->y;
    facing_sector_origin.y = origin->y;
    facing_sector_probe.y = a;
    input.y = b - a;
    a = point->z;
    b = output.z + origin->z;
    facing_sector_origin.z = origin->z;
    facing_sector_probe.z = b;
    input.z = a - b;
    result = angle_yaw_of_xz(input.x, input.z);
    turn = (result - angles[1] + 0x8000) & 0xFFFF;
    facing_sector_turn_degrees = 0.005493164f * (f32)turn;
    if (turn < 0x2AAA || turn >= 0xD555) {
        result = 0;
    } else if (turn >= 0x2AAA && turn < 0x4000) {
        result = 1;
    } else if (turn >= 0x471C && turn < 0xB8E3) {
        result = 2;
    } else if (turn >= 0xB8E3 && turn < 0xD555) {
        result = 3;
    }
    return result;
}

/* --- 0x8010E5BC: ground a ship on three probe feet --- */

#define foot_left (*(Vec3f *)(ship_hull_points + 0x60))

#define foot_right (*(Vec3f *)(ship_hull_points + 0x6C))

#define foot_rear (*(Vec3f *)(ship_hull_points + 0x78))

/*
 * Departure from the decomp: the
 * decomp includes a header generated from the retail image to define the unit's
 * .data statics (the hull box and the three feet, retail ship_hull_points, 0x84 bytes),
 * which a build without a disc cannot compile; the override uses them where the
 * retail image keeps them, ship_hull_points + 0x60/0x6C/0x78 for the feet (the box at
 * +0x00 is ship_stop_find_ahead's probe input). The ship actor (a 0x270-byte payload) keeps its
 * retail layout, so its collision slot (+0x1B8, the ground_probe_state_new collision state) is a
 * guest address (guest.h), read through HOST(); the decomp read it as an 8-byte host
 * pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Rotates the three feet (left, right, rear, 4 units out) by the ship's heading
 * +-0x1800/0x8000 (angle_pitch_and_yaw_of_vector, rotation_scaled_fixed_vector) and casts each down through a copy of
 * the collision state, recording hit and blocked flags in ship_feet_ground_hits/ship_feet_blocked
 * (a hit with flags 0x4800 counts as blocked). When all three hit, the up direction
 * becomes the hit triangle's normal and the position is re-grounded along a 16-unit
 * segment (ground_probe_segment). Each foot is left holding its hit point, or the ship's
 * position plus the foot when it missed.
 */

/* The unit's .data statics in the retail image: the hull box (8 vectors) at +0x00,
 * then the left, right and rear feet. */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
static inline void probe(FieldShipGroundFeetSelf *self, FieldShipGroundFeetQuery *query, Vec3f *offset, Vec3f *start, Vec3f *end, Vec3f *hit, s32 *result, s32 *blocked)
{
    start->x = self->position_38.x + offset->x + 8.0f * self->direction_D8.x;
    start->y = self->position_38.y + offset->y + 8.0f * self->direction_D8.y;
    start->z = self->position_38.z + offset->z + 8.0f * self->direction_D8.z;
    end->x = start->x - 16.0f * self->direction_D8.x;
    end->y = start->y - 16.0f * self->direction_D8.y;
    end->z = start->z - 16.0f * self->direction_D8.z;
    *blocked = 0;
    *result = ground_probe_segment(hit, start, end, query);
    if (*result != 0 && (query->flags_24 & 0x4800) == 0x4800) {
        *blocked = 1;
        *result = 0;
    }
}

void field_ship_ground_feet(FieldShipGroundFeetSelf *self)
{
    Vec3f hits[3];
    FieldShipGroundFeetQuery query;
    Vec3f start;
    Vec3f end;
    s32 transform[3];

    query = *(FieldShipGroundFeetQuery *)HOST(self->query_1B8);
    angle_pitch_and_yaw_of_vector(transform, &self->direction_D8);
    rotation_scaled_fixed_vector(&foot_left, transform, self->angle_48 + 0x1800, 4.0f);
    rotation_scaled_fixed_vector(&foot_right, transform, self->angle_48 - 0x1800, 4.0f);
    rotation_scaled_fixed_vector(&foot_rear, transform, self->angle_48 + 0x8000, 4.0f);
    probe(self, &query, &foot_left, &start, &end, &hits[0], &ship_feet_ground_hits[0], &ship_feet_blocked[0]);
    query = *(FieldShipGroundFeetQuery *)HOST(self->query_1B8);
    probe(self, &query, &foot_right, &start, &end, &hits[1], &ship_feet_ground_hits[1], &ship_feet_blocked[1]);
    query = *(FieldShipGroundFeetQuery *)HOST(self->query_1B8);
    probe(self, &query, &foot_rear, &start, &end, &hits[2], &ship_feet_ground_hits[2], &ship_feet_blocked[2]);
    if (ship_feet_ground_hits[0] != 0 && ship_feet_ground_hits[1] != 0 && ship_feet_ground_hits[2] != 0) {
        geometry_three_point_normal(&hits[0], &hits[1], &hits[2], &self->direction_D8);
        vector_normalise(&self->direction_D8);
        start.x = self->position_38.x + 8.0f * self->direction_D8.x;
        start.y = self->position_38.y + 8.0f * self->direction_D8.y;
        start.z = self->position_38.z + 8.0f * self->direction_D8.z;
        end.x = start.x - 16.0f * self->direction_D8.x;
        end.y = start.y - 16.0f * self->direction_D8.y;
        end.z = start.z - 16.0f * self->direction_D8.z;
        ground_probe_segment(&self->position_38, &start, &end, HOST(self->query_1B8));
    }
    if (ship_feet_ground_hits[0] == 0) {
        hits[0].x = self->position_38.x + foot_left.x;
        hits[0].y = self->position_38.y + foot_left.y;
        hits[0].z = self->position_38.z + foot_left.z;
    }
    if (ship_feet_ground_hits[1] == 0) {
        hits[1].x = self->position_38.x + foot_right.x;
        hits[1].y = self->position_38.y + foot_right.y;
        hits[1].z = self->position_38.z + foot_right.z;
    }
    if (ship_feet_ground_hits[2] == 0) {
        hits[2].x = self->position_38.x + foot_rear.x;
        hits[2].y = self->position_38.y + foot_rear.y;
        hits[2].z = self->position_38.z + foot_rear.z;
    }
    foot_left.x = hits[0].x;
    foot_left.y = hits[0].y;
    foot_left.z = hits[0].z;
    foot_right.x = hits[1].x;
    foot_right.y = hits[1].y;
    foot_right.z = hits[1].z;
    foot_rear.x = hits[2].x;
    foot_rear.y = hits[2].y;
    foot_rear.z = hits[2].z;
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x8010EB88: move the carried player by the stick --- */

/*
 * player_carried_move_by_stick: move the carried player by the stick.
 *
 * Game: takes the stick's size and heading, moves along the surface (actor_surface_move), undoes
 *   the move when it fails, and rebuilds the rotation from the surface vectors at +0xCC and
 *   +0xD8.
 * In: the player object.
 * Out: none.
 * Side effects: writes the pose.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
#pragma STDC FP_CONTRACT ON /* skies: on */
f32 player_carried_move_by_stick(PlayerCarriedMoveByStickObject *object)
{
    f32 scale;
    f32 magnitude_float;
    f32 direction_float;
    f32 direction_scale;
    s32 angle;
    s32 magnitude;

    object->saved_104 = object->field_038;
    object->saved_108 = object->field_03C;
    object->saved_10C = object->field_040;

    magnitude_float = controller_stick_magnitude(0, 10);
    magnitude_float *= 0.0078125f;
    scale = magnitude_float * player_stick_speed_scale;

    if (0.0f != scale) {
        direction_float = 182.04445f * controller_stick_degrees(0, 10);
        angle = angle_difference_wrapped(0, (s32)direction_float);
        direction_scale = 0.8f;
        magnitude = angle;
        if (magnitude < 0) {
            magnitude = -magnitude;
        }
        scale *= direction_scale *
                 ((f32)(0x8000 - magnitude) / 32768.0f) +
                 0.2f;
        if (actor_surface_move((u8 *)object, angle / 32, scale) == 0) {
            object->field_038 = object->saved_104;
            object->field_03C = object->saved_108;
            object->field_040 = object->saved_10C;
        }
        object->saved_104 = object->field_038;
        object->saved_108 = object->field_03C;
        object->saved_10C = object->field_040;
        rotation_against_direction_with_roll(object->rotation_044, &object->direction_0CC,
                    &object->source_0D8);
    }
    return scale;
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x8010ECD8: action state: walking while carried --- */

/*
 * player_carried_walk_step: action state: walking while carried.
 *
 * Game: the 0x16 to 0x19 states mirror the ground states for a player standing on something that
 *   moves. Moves by the stick; still for a while returns to standing (0x16), past the lower speed
 *   threshold goes to 0x18.
 * In: the player object.
 * Out: none.
 * Side effects: writes the player; may start a motion and a sound.
 * Confirmed: read from the code and the decompiled source; not traced in a run; which
 *   action state runs it is inferred from the states it sets, since the handler table
 *   (player_action_handlers) is retail data
 */
void player_carried_walk_step(PlayerCarriedWalkStepObject *object)
{
    PlayerCarriedWalkStepGate gate;
    f32 wrapped_position;

    player_pose_carry_and_snapshot(object);
    object->field_190 = object->field_164 / 1.1f;
    object->field_1A8 = 0.33333334f;
    player_object_draw_with_follower(object);

    gate.first = 1;
    gate.second = gate.first;
    gate.third = gate.first;
    if (player_input_diverted != 1 &&
        (event_flag_bits.flags_84 & 0x80000000) == 0) {
        gate.third = 0;
    }
    if (gate.third == 0) {
        if (encounter_gate != -1) {
            gate.second = 0;
        }
    }
    if (gate.second == 0) {
        if (fade_overlay_shown != 1) {
            gate.first = 0;
        }
    }
    if (gate.first == 0) {
        object->field_164 = player_carried_move_by_stick(object);
    }

    gate.first = 1;
    gate.second = gate.first;
    gate.third = gate.first;
    if (player_input_diverted != 1 &&
        (event_flag_bits.flags_84 & 0x80000000) == 0) {
        gate.third = 0;
    }
    if (gate.third == 0) {
        if (encounter_gate != -1) {
            gate.second = 0;
        }
    }
    if (gate.second == 0) {
        if (fade_overlay_shown != 1) {
            gate.first = 0;
        }
    }
    if (gate.first != 0) {
        return;
    }

    if (words_blocks_equal(&object->field_038, &object->field_104, 0x24) == 1) {
        if (0.0f == object->field_164) {
            player_still_frames++;
            if (player_still_frames < 5) {
                return;
            }
            object->field_170 = 0x16;
            object->field_172 = 0x10;
            object->field_16C = 0;
            object->field_0C8 = 0;
            actor_note_selected_change(1, object);
            player_still_frames = 0;
            return;
        }
    }

    if (object->field_164 <= player_run_speed) {
        object->field_170 = 0x18;
        object->field_172 = 0;
        object->field_16C = 0;
        object->field_0C8 = 0;
        actor_note_selected_change(10, object);
        wrapped_position = object->field_1A0 + object->field_190;
        object->field_18C = wrapped_position;
        if (wrapped_position >= (f32)((PlayerCarriedWalkStepResource *)skies_host_address(object->resource_0E8))->field_004) {
            object->field_18C -= (f32)((PlayerCarriedWalkStepResource *)skies_host_address(object->resource_0E8))->field_004;
        }
    }
}

/* --- 0x8010EF00: action state: running while carried --- */

/*
 * player_carried_run_step: action state: running while carried.
 *
 * Game: as player_carried_walk_step with both thresholds: still returns to 0x16, slower to 0x17, faster to
 *   0x19.
 * In: the player object.
 * Out: none.
 * Side effects: writes the player; may start a motion and a sound.
 * Confirmed: read from the code and the decompiled source; not traced in a run; which
 *   action state runs it is inferred from the states it sets, since the handler table
 *   (player_action_handlers) is retail data
 */
void player_carried_run_step(PlayerCarriedRunStepObject *object)
{
    PlayerCarriedWalkStepGate gate;
    f32 wrapped_position;

    player_pose_carry_and_snapshot(object);
    object->field_190 = object->field_164 / 0.7f;
    object->field_1A8 = 0.33333334f;
    player_object_draw_with_follower(object);

    gate.first = 1;
    gate.second = gate.first;
    gate.third = gate.first;
    if (player_input_diverted != 1 &&
        (event_flag_bits.flags_84 & 0x80000000) == 0) {
        gate.third = 0;
    }
    if (gate.third == 0) {
        if (encounter_gate != -1) {
            gate.second = 0;
        }
    }
    if (gate.second == 0) {
        if (fade_overlay_shown != 1) {
            gate.first = 0;
        }
    }
    if (gate.first == 0) {
        object->field_164 = player_carried_move_by_stick(object);
    }

    gate.first = 1;
    gate.second = gate.first;
    gate.third = gate.first;
    if (player_input_diverted != 1 &&
        (event_flag_bits.flags_84 & 0x80000000) == 0) {
        gate.third = 0;
    }
    if (gate.third == 0) {
        if (encounter_gate != -1) {
            gate.second = 0;
        }
    }
    if (gate.second == 0) {
        if (fade_overlay_shown != 1) {
            gate.first = 0;
        }
    }
    if (gate.first != 0) {
        return;
    }

    if (words_blocks_equal(&object->field_038, &object->field_104, 0x24) == 1) {
        if (0.0f == object->field_164) {
            player_still_frames++;
            if (player_still_frames < 5) {
                return;
            }
            object->field_170 = 0x16;
            object->field_172 = 0x10;
            actor_note_selected_change(1, object);
            player_still_frames = 0;
            return;
        }
    }

    if (object->field_164 <= player_walk_speed) {
        object->field_170 = 0x17;
        object->field_172 = 0;
        actor_note_selected_change(2, object);
        wrapped_position = object->field_1A0 + object->field_190;
        object->field_18C = wrapped_position;
        if (wrapped_position >= (f32)((PlayerCarriedWalkStepResource *)skies_host_address(object->resource_0E8))->field_004) {
            object->field_18C -= (f32)((PlayerCarriedWalkStepResource *)skies_host_address(object->resource_0E8))->field_004;
        }
    } else if (object->field_164 > player_run_speed) {
        object->field_170 = 0x19;
        object->field_172 = 0;
        actor_note_selected_change(3, object);
        wrapped_position = object->field_1A0 + object->field_190;
        object->field_18C = wrapped_position;
        if (wrapped_position >= (f32)((PlayerCarriedWalkStepResource *)skies_host_address(object->resource_0E8))->field_004) {
            object->field_18C -= (f32)((PlayerCarriedWalkStepResource *)skies_host_address(object->resource_0E8))->field_004;
        }
    }
}

/* --- 0x8010F198: action state: fastest gait while carried --- */

/*
 * player_carried_fast_step: action state: fastest gait while carried.
 *
 * Game: as player_carried_walk_step: still returns to 0x16, and across its threshold back to 0x18.
 * In: the player object.
 * Out: none.
 * Side effects: writes the player; may start a motion and a sound.
 * Confirmed: read from the code and the decompiled source; not traced in a run; which
 *   action state runs it is inferred from the states it sets, since the handler table
 *   (player_action_handlers) is retail data
 */
void player_carried_fast_step(PlayerCarriedFastStepState *state) {
    PlayerCarriedWalkStepGate gate;
    f32 wrapped_position;

    player_pose_carry_and_snapshot(state);
    state->field_190 = state->field_164 / 0.4f;
    state->field_1A8 = 0.33333334f;
    player_object_draw_with_follower(state);

    gate.first = 1;
    gate.second = gate.first;
    gate.third = gate.first;
    if (player_input_diverted != 1 &&
        ((*(FieldScriptsFlags *)&event_flag_bits).flags_84 & 0x80000000U) == 0) {
        gate.third = 0;
    }
    if (gate.third == 0 && encounter_gate != -1) {
        gate.second = 0;
    }
    if (gate.second == 0 && fade_overlay_shown != 1) {
        gate.first = 0;
    }

    if (gate.first == 0) {
        state->field_164 = player_carried_move_by_stick(state);
    }

    gate.first = 1;
    gate.second = gate.first;
    gate.third = gate.first;
    if (player_input_diverted != 1 &&
        ((*(FieldScriptsFlags *)&event_flag_bits).flags_84 & 0x80000000U) == 0) {
        gate.third = 0;
    }
    if (gate.third == 0 && encounter_gate != -1) {
        gate.second = 0;
    }
    if (gate.second == 0 && fade_overlay_shown != 1) {
        gate.first = 0;
    }

    if (gate.first == 0) {
        if (words_blocks_equal(&state->field_038, &state->field_104, 0x24) == 1 &&
            0.0f == state->field_164) {
            if (++player_still_frames >= 5) {
                state->state_170 = 0x16;
                state->state_172 = 0x10;
                actor_note_selected_change(1, state);
                player_still_frames = 0;
            }
            return;
        }
        if (state->field_164 > player_walk_speed) {
            state->state_170 = 0x18;
            state->state_172 = 0;
            actor_note_selected_change(0x0A, state);
            wrapped_position = state->field_1A0 + state->field_190;
            state->field_18C = wrapped_position;
            if (wrapped_position >= (f32)((PlayerCarriedFastStepLimit *)skies_host_address(state->limit_E8))->value_04) {
                state->field_18C -= (f32)((PlayerCarriedFastStepLimit *)skies_host_address(state->limit_E8))->value_04;
            }
        }
    }
}

/* --- 0x8010F3A8: action state: standing while carried --- */

/*
 * player_carried_stand_step: action state: standing while carried.
 *
 * Game: on entry copies the rotation to the offset rotation and derives the surface vectors; then
 *   moves by the stick and, when the stick passes the threshold with no gate up, goes to 0x17
 *   with motion 2.
 * In: the player object.
 * Out: none.
 * Side effects: writes the player; may start a motion and a sound.
 * Confirmed: read from the code and the decompiled source; not traced in a run; which
 *   action state runs it is inferred from the states it sets, since the handler table
 *   (player_action_handlers) is retail data
 */
void player_carried_stand_step(PlayerCarriedStandStepState *state)
{
    PlayerCarriedWalkStepGate gate;

    switch (state->state_172) {
    case 0:
        state->rotation_source_0C0[0] = state->rotation_044[0];
        state->rotation_source_0C0[1] = state->rotation_044[1];
        state->rotation_source_0C0[2] = state->rotation_044[2];
        rotation_turn_fixed_pair_reversed(&state->direction_0CC, &state->source_0D8,
                    (Vec3f *)state->rotation_source_0C0);
        field_ship_ground_feet(state);
        state->state_172 = 0x10;
    case 0x10:
        actor_surface_move((u8 *)state, 0, 0.0f);
        rotation_against_direction_with_roll(state->rotation_044, &state->direction_0CC,
                    &state->source_0D8);
        player_object_draw_with_follower(state);

        gate.first = 1;
        gate.second = gate.first;
        gate.third = gate.first;
        if (player_input_diverted != 1) {
            if ((*(u32 *)(((u8 *)&event_flag_bits) + 0x84) & 0x80000000U) == 0) {
                gate.third = 0;
            }
        }
        if (gate.third == 0 && encounter_gate != -1) {
            gate.second = 0;
        }
        if (gate.second == 0 && fade_overlay_shown != 1) {
            gate.first = 0;
        }
        if (gate.first == 0 && controller_stick_magnitude(0, 0) >= 10.0f) {
            state->field_170 = 0x17;
            state->state_172 = 0;
            actor_note_selected_change(2, state);
            state->field_18C = 16.0f;
        }
        break;
    }
}

/* --- 0x8010F4F4: task of a scripted object with a collision list --- */

/*
 * scripted_collision_object_task: task of a scripted object with a collision list.
 *
 * Game: runs its script; when the script is ready re-seats its collision list with the height
 *   zeroed for the update, and at the end releases the list and itself.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void scripted_collision_object_task(ScriptedCollisionObjectTaskOwner *owner)
{
    FieldActor *child = owner->child_024;

    switch (owner->state_019) {
    case 0:
    case 0xFE:
        collision_list_update_world(((void *)skies_host_address(child->resource)));
        actor_script_state_create(owner);
        owner->state_019 = 1;
        break;
    case 1:
        if (script_actor_step(child) == 0 && child->resource != 0) {
            f32 child_value = child->position.y;
            f32 global_value = player_actor->position.y;

            player_actor->position.y = 0.0f;
            child->position.y = 0.0f;
            ((ScriptedCollisionObjectTaskResource *)((void *)skies_host_address(child->resource)))->field_004 = 0;
            if (30.0f > geometry_points_distance(&child->position.x,
                                           &player_actor->position.x)) {
                ((ScriptedCollisionObjectTaskResource *)((void *)skies_host_address(child->resource)))->flags_014 &= ~0x8000;
            }
            child->position.y = child_value;
            player_actor->position.y = global_value;
            collision_list_update_world(((void *)skies_host_address(child->resource)));
        }
        break;
    case 0xFF:
        actor_script_state_free(child);
        field_object_release_model(owner);
        if (child->resource_100 != 0) {
            texture_cache_release_list(((void *)skies_host_address(child->resource_100)), 0);
        }
        route_task_release(owner);
        break;
    }
}

/* --- 0x8010F648: route task for an object carried by a ship --- */

#define GROUP(object) ((CarriedObjectRouteTaskGroup *)HOST((object)->group_1C8))

#define LIST(object) ((CarriedObjectRouteTaskList *)HOST(GROUP(object)->list_10))

/*
 * Departure from the decomp: the actors (this task's 0x270-byte payload and the ship's, found through
 * field_record_spawned_object) keep their retail layout, so their +0x100 texture list, +0x1BC model
 * descriptor and +0x1C8 field record slots are guest addresses (guest.h) and the
 * scalars after +0x100 keep their retail offsets; the record's parameter list (+0x10,
 * model_data.h) is a guest address too. The tasks' slot 0 is at host +0x28 (task.h).
 * The collision_resource_find pool node keeps its retail 0x90-byte layout (ground_pool.h), so
 * the pointers to the actor's position and rotation it is bound to (+0x1C, +0x24)
 * are guest addresses, stored with GUEST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Finds the ship named by parameter word 9 (reporting a missing one). State 0/0xFE
 * registers the texture list, attaches a pool node to the actor's position and
 * rotation, and, unless the ship's flag word 13 is -1, places both from the ship's
 * parameters (words 9..11, when the flag is set) or from their records' positions,
 * then resets the script state; state 1 steps the script and updates the model
 * descriptor; state 0xFF releases the script state, the texture list and the task's
 * extras (field_object_release_model).
 */

void carried_object_route_task(CarriedObjectRouteTaskOwner *owner)
{
    CarriedObjectRouteTaskObject *route;
    CarriedObjectRouteTaskObject *child;
    CarriedObjectRouteTaskShip *ship;
    CarriedObjectRouteTaskList *list;
    CarriedObjectRouteTaskResource *resource;
    s32 id;
    s32 enabled;
    f32 value;

    child = owner->child_24;

    list = LIST(child);
    if (list->count_00 > 8) {
        id = list->value_24;
    } else {
        id = 0;
    }
    ship = field_record_spawned_object(id);
    if (ship == 0) {
        debug_print_compiled_out(carried_object_route_message);
    }
    route = ship->route_24;

    switch (owner->state_19) {
    case 0:
    case 0xFE:
        if (child->resource_100 != 0) {
            texture_cache_register_list(HOST(child->resource_100));
        }
        resource = collision_resource_find(0xFFFF, child->selector_17A);
        resource->position_1C = GUEST(&child->x_038);
        resource->rotation_24 = GUEST(&child->rotation_044);
        if (LIST(route)->count_00 > 12) {
            id = LIST(route)->value_34;
        } else {
            id = 0;
        }
        if (id != -1) {
            enabled = ((u32 *)&event_flag_bits)[(u32)id >> 5] &
                      (1U << ((u32)id & 0x1F));
            enabled = (u32)(-enabled | enabled) >> 31;
            if (enabled) {
                if (LIST(route)->count_00 > 8) {
                    id = LIST(route)->value_24;
                } else {
                    id = 0;
                }
                value = (f32)id;
                route->x_038 = value;
                route->saved_x_104 = value;
                if (LIST(route)->count_00 > 9) {
                    id = LIST(route)->value_28;
                } else {
                    id = 0;
                }
                value = (f32)id;
                route->y_03C = value;
                route->saved_y_108 = value;
                if (LIST(route)->count_00 > 10) {
                    id = LIST(route)->value_2C;
                } else {
                    id = 0;
                }
                value = (f32)id;
                route->z_040 = value;
                route->saved_z_10C = value;
                value = route->x_038;
                child->x_038 = value;
                child->saved_x_104 = value;
                value = 12.0f + route->y_03C;
                child->y_03C = value;
                child->saved_y_108 = value;
                value = route->z_040;
                child->z_040 = value;
                child->saved_z_10C = value;
            } else {
                value = GROUP(child)->x_44;
                child->x_038 = value;
                child->saved_x_104 = value;
                value = GROUP(child)->y_48;
                child->y_03C = value;
                child->saved_y_108 = value;
                value = GROUP(child)->z_4C;
                child->z_040 = value;
                child->saved_z_10C = value;
                value = GROUP(route)->x_44;
                route->x_038 = value;
                route->saved_x_104 = value;
                value = GROUP(route)->y_48;
                route->y_03C = value;
                route->saved_y_108 = value;
                value = GROUP(route)->z_4C;
                route->z_040 = value;
                route->saved_z_10C = value;
            }
        }
        actor_script_state_create(owner);
        owner->state_19 = 1;
        break;
    case 1:
        if (script_actor_step(owner->child_24) == 0) {
            collision_list_update_world(HOST(child->resource_1BC));
        }
        break;
    case 0xFF:
        actor_script_state_free(owner->child_24);
        if (child->resource_100 != 0) {
            texture_cache_release_list(HOST(child->resource_100), 0);
        }
        field_object_release_model(owner);
        break;
    }
}

/* --- 0x8010F924: scripted route task with its own collision --- */

#define DESCRIPTOR(child) ((ScriptedRouteCollisionTaskResource *)HOST((child)->resource_1BC))

/*
 * Departure from the decomp: the actor (the task's 0x270-byte payload) keeps its retail layout, so its +0x100
 * texture list, +0x1B8 collision and +0x1BC model descriptor slots are guest
 * addresses (guest.h) and the scalars after +0x100 keep their retail offsets. The task's
 * slot 0 is at host +0x28 (task.h). The descriptor is a collision volume list
 * (collision_list_from_tree), which keeps its retail layout (collision_list_update_world, collision_list_new_box), so its
 * +0x20 rotation word holds the guest address of the actor's +0x20C vector, stored
 * with GUEST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0/0xFE registers the texture list, takes a collision node (ground_probe_state_new), saves
 * the position, points the descriptor's target at the actor's +0x20C rotation (yaw
 * zeroed) and resets the script state; state 1 steps the script, updates the
 * descriptor, refreshes the rotation and runs route_object_draw_plain_wrapped; state 0xFF, once the script
 * lets it, releases the texture list, the collision node and the task's extras.
 */

void scripted_route_collision_task(ScriptedRouteCollisionTaskObject *object)
{
    ScriptedRouteCollisionTaskChild *child = object->child_24;

    switch (object->state_19) {
    case 0:
    case 0xFE:
        if (child->resource_100 != 0) {
            texture_cache_register_list(HOST(child->resource_100));
        }
        child->handle_1B8 = GUEST(ground_probe_state_new(0xFFFF, 0xFFFF, 1));
        child->field_104 = child->field_038;
        child->field_108 = child->field_03C;
        child->field_10C = child->field_040;
        child->field_20C = 0;
        child->field_210 = child->field_048;
        child->field_214 = child->field_04C;
        DESCRIPTOR(child)->target_20 = GUEST(&child->field_20C);
        actor_script_state_create(object);
        object->state_19 = 1;
        break;
    case 1:
        if (script_actor_step(object->child_24) == 0) {
            collision_list_update_world(DESCRIPTOR(child));
            child->field_20C = 0;
            child->field_210 = child->field_048;
            child->field_214 = child->field_04C;
            route_object_draw_plain_wrapped(child);
        }
        break;
    case 0xFF:
        if (script_actor_step(object->child_24) == 0) {
            if (child->resource_100 != 0) {
                texture_cache_release_list(HOST(child->resource_100), 0);
            }
            arena_free_list0_clone(HOST(child->handle_1B8));
            field_object_release_model(object);
        }
        break;
    }
}

/* --- 0x8010FA70: ship/route follower --- */

#define PARAMS(actor) ((ParamGroup *)HOST((actor)->params))

#define PRIMARY(actor) ((ParamList *)HOST(PARAMS(actor)->primary))

#define LINKED(slot) (((Link *)HOST(slot))->actor)

#define COLLISION(actor) ((Collision *)HOST((actor)->collision))

#define HOLDER(actor) ((QueryHolder *)HOST((actor)->query_holder))

/*
 * Departure from the decomp: the
 * actor (and the actors of the two linked ship tasks) keeps its retail layout, so its
 * +0x1B8 collision, +0x1BC spatial model, +0x1C4 query holder, +0x1C8 field record
 * and +0x25C/+0x260 lower/upper ship TASK slots are guest addresses (guest.h): the
 * tasks found by field_record_spawned_object are stored as GUEST(task) (tasks are MEM1 blocks) and
 * their slot 0 is at host +0x28 (task.h). The record keeps its retail layout
 * (model_data.h): parameter list +0x10 and chunk list +0x1C are guest addresses, so
 * the timing table (chunk entry 0x26), which the decomp turned into a pointer through
 * an s32, is HOST() of that entry. +0x23C is the u32 sound handle. The query holder
 * keeps the decomp's view. The query is a collision volume list (collision_list_from_tree), which
 * keeps its retail layout (collision_list_touch_notify): its position (+0x18) and rotation (+0x20)
 * words are guest addresses, read through HOST(); the decomp's pointers read eight
 * bytes at host +0x18 and +0x20.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Ship/route follower state machine (states 0,1,3,4,5): partial retail layouts
 * derived from this function and accepted neighbours; opaque arrays are unmodelled
 * object bytes, not stack shaping.
 */

/* Count-prefixed parameter list (see carried_object_route_task). */

static inline s32 param(ParamList *list, s32 index)
{
    return list->count > index ? list->values[index] : 0;
}

static inline void move_to_query(Query *query, u32 selector)
{
    MoveRequest request;
    f32 z = ((Vec3f *)HOST(query->position))->z;
    f32 y = ((Vec3f *)HOST(query->position))->y;
    f32 x = ((Vec3f *)HOST(query->position))->x;

    request.position.x = x;
    request.position.y = y;
    request.position.z = z;
    request.speed = 0.7f;
    request.animation = 2;
    request.resource = 0x7FFFFFFF;
    request.rate = 1.0f;
    request.selector = selector;
    request.continuation = 1;
    script_object_queue_path_follow(0xFFFF, 1, &request);
}

static inline void turn_to(s32 heading)
{
    Vec3f rotation;

    rotation.x = 0.0f;
    rotation.y = (f32)(s32)(u16)heading * 0.0054931640625f;
    rotation.z = 0.0f;
    script_object_queue_tag0a(0xFFFF, &rotation, 5, 2, 0x7FFFFFFF, 200);
}

static inline void stop_effect(void)
{
    Actor *active = (*(Actor * *)&player_actor);

    if (active->effect_active == 1) {
        sound_request_stop_by_id(active->effect);
        active->effect_active = 0;
    }
}

static inline void clear_flag(s32 bit)
{
    ((u32 *)&event_flag_bits)[(u32)bit >> 5] &= ~(1 << (bit & 0x1F));
}

static inline void set_flag(s32 bit)
{
    ((u32 *)&event_flag_bits)[(u32)bit >> 5] |= 1 << (bit & 0x1F);
}

static inline s32 test_flag(s32 bit)
{
    return ((u32 *)&event_flag_bits)[(u32)bit >> 5] & (1 << (bit & 0x1F));
}

/* Clear a position flag, then set it again when the ship is within 2 units
 * of the recorded point (or when the flag is still set after the query). */
static inline void update_position_flag(Actor *ship, s32 flag_index, s32 point_index,
                                        Vec3f *point)
{
    s32 flag = param(PRIMARY(ship), flag_index);

    if (flag != -1) {
        clear_flag(flag);
        point->x = (f32)param(PRIMARY(ship), point_index);
        point->y = (f32)param(PRIMARY(ship), point_index + 1);
        point->z = (f32)param(PRIMARY(ship), point_index + 2);
        if (geometry_points_distance(point, &ship->position) <= 2.0f || test_flag(flag)) {
            set_flag(flag);
        }
    }
}

/* Same body as falling_object_task's distance-attenuated rumble helper. */
static inline void play_distance_effect(Actor *source, f32 scale, f32 limit)
{
    f32 distance;

    if (source != 0) {
        distance = geometry_points_distance(&source->position, &(*(LiveCamera *)&live_camera).position);
        if (distance > 1.0f) {
            scale /= math_signed_sqrt(distance);
        }
    }
    scale = (f32)__fabs(scale);
    fade_wave_primary_start_bounded(0, 2, scale > 3.0f ? 3.0f : scale, limit);
}

/*
 * ship_route_follower: ship and route follower state machine.
 *
 * Game: a ship actor that follows a route with linked lower and upper ship tasks (inferred; the
 *   scene is not recorded).
 * In: self (the actor: collision +0x1B8, spatial model +0x1BC, query holder +0x1C4, field
 *   record +0x1C8, ship task slots +0x25C/+0x260, sound handle +0x23C).
 * Out: nothing.
 * Side effects: runs states 0, 1, 3, 4 and 5, moving the actor along the route and setting its
 *   sound.
 * Confirmed: read from code; it read the collision volume list's guest words as host pointers,
 *   found by the layoutcheck heap sweep and fixed in PR #41.
 */
void ship_route_follower(Actor *self)
{
    char *messages = field_scripts_constants;

    self->speed = 1.0f;
    self->blend = 0.2f;
    player_object_draw_with_follower(self);

    switch (self->state) {
    case 0:
        self->effect_active = 0;
        camera_set_enabled(0);
        move_to_query(selected_stop_volume, selected_stop_volume->identifier);
        if ((f32)__fabs((f32)((u16)((s32 *)HOST(selected_stop_volume->rotation))[1] - (u16)self->heading)) >
            24576.0f) {
            turn_to(((s32 *)HOST(selected_stop_volume->rotation))[1] + 0x8000);
        } else {
            turn_to(((s32 *)HOST(selected_stop_volume->rotation))[1]);
        }
        script_task_queue_tag0d(0xFFFF);
        if ((self->upper = GUEST(((Link * (*)(u32))field_record_spawned_object)(selected_stop_volume->identifier))) == 0) {
            debug_print_compiled_out(messages + 0x30);
        }
        if ((self->lower = GUEST(((Link * (*)(u32))field_record_spawned_object)(
                 param(PRIMARY(LINKED(self->upper)), 8)))) == 0) {
            debug_print_compiled_out(messages + 0xC);
        }
        actor_note_selected_change(0x25, self);
        self->state = 1;
        break;

    case 1: {
        s32 direction = stick_sector_relative_to_actor(self, (*(LiveCamera *)&live_camera).rotation_y_s32);

        if (direction == 0) {
            if ((HOLDER(self)->query =
                     ship_stop_find_ahead(self, HOST(self->spatial), self->heading, 0)) != 0) {
                selected_stop_volume = HOLDER(self)->query;
                if (selected_stop_volume->type == 0x28) {
                    self->action = 0x15;
                    self->state = 0;
                } else if (selected_stop_volume->type == 0x14 && selected_stop_volume->busy == 0) {
                    move_to_query(selected_stop_volume, selected_stop_volume->identifier);
                    script_task_queue_tag0d(0xFFFF);
                    self->state = 5;
                }
            } else if (actor_floor_ahead_test(self->heading, LINKED(self->lower)) == 1) {
                actor_note_selected_change(0x26, self);
                self->state = 3;
            }
        } else if (direction == 1 || direction == 3) {
            if ((HOLDER(self)->query =
                     ship_stop_find_ahead(self, HOST(self->spatial),
                                 self->heading + (direction == 1 ? -0x4000 : 0x4000),
                                 0)) != 0) {
                selected_stop_volume = HOLDER(self)->query;
                if (selected_stop_volume->type == 0x28) {
                    self->action = 0x15;
                    self->state = 0;
                } else if (selected_stop_volume->type == 0x14 && selected_stop_volume->busy == 0) {
                    move_to_query(selected_stop_volume, selected_stop_volume->identifier);
                    script_task_queue_tag0d(0xFFFF);
                    self->state = 5;
                }
            }
        } else if (direction == 2) {
            turn_to(self->heading + 0x8000);
            script_task_queue_tag0d(0xFFFF);
        }
        break;
    }

    case 3: {
        u32 *timing = (u32 *)HOST((u32)param((ParamList *)HOST(PARAMS(self)->parameters), 0x26));
        s32 extra = self->mode != 1 ? 5 : 0;
        Actor *active;
        s32 replace_sound;
        s8 playing;

        self->angle_step = 114.59158325195312f / (f32)(timing[1] + extra);
        self->move_step = 24.0f / (f32)(timing[1] + extra);
        self->fall_step = 1.5f;
        self->follow_step = 1.5f;
        if ((f32)__fabs((f32)((u16)self->heading - (u16)LINKED(self->upper)->heading)) >
            16384.0f) {
            self->angle_step = -self->angle_step;
        }
        if (actor_floor_ahead_test(self->heading, LINKED(self->lower)) != 1) {
            self->state = 1;
            actor_note_selected_change(0x25, self);
            return;
        }

        active = (*(Actor * *)&player_actor);
        replace_sound = 1;
        if (move_sound_last_effect == 5 && move_sound_last_variant == 2) {
            replace_sound = 0;
        }
        playing = active->effect_active;
        if (playing != 1 || replace_sound != 0) {
            if (playing == 1 && replace_sound != 0 && playing == 1) {
                sound_request_stop_by_id(active->effect);
                active->effect_active = 0;
            }
            active->effect = ((u32 (*)(s32, s8, s8))sound_effect_play)(0xF, 5, 2);
            move_sound_last_effect = 5;
            move_sound_last_variant = 2;
            active->effect_active = 1;
        }
        self->state = 4;
    }
        /* fall through */
    case 4: {
        f32 matrix[4][4];
        Vec3f input;
        Vec3f output;
        Vec3f point;
        Actor *lower;
        Actor *upper;
        f32 floor;
        f32 next_y;

        render_matrix_set_identity(matrix);
        render_matrix_rotate_zyx(matrix, 0, self->heading, 0);
        input.x = 0.0f;
        input.y = 0.0f;
        input.z = self->move_step;
        render_matrix_transform_point(matrix, &input, &output);

        lower = LINKED(self->lower);
        lower->rotation_x -= (s32)(182.04444885253906f * self->angle_step);
        lower->query_position.x += output.x;
        lower->query_position.y = lower->position.y + output.y;
        lower->query_position.z += output.z;
        input.x = lower->query_position.x;
        input.y = lower->query_position.y;
        input.z = lower->query_position.z;
        COLLISION(lower)->first = 0xFFFF;
        COLLISION(lower)->second = 0xFFFF;
        if (ground_floor_position_unless_barred(&lower->query_position, COLLISION(lower)) != 1) {
            debug_print_compiled_out(messages + 0x54);
        }

        lower->position.x = lower->query_position.x;
        floor = 12.0f + lower->query_position.y;
        next_y = lower->position.y - self->fall_step;
        if (next_y > floor) {
            lower->position.y = next_y;
            self->fall_step += 1.5f;
        } else {
            if (self->fall_step != 1.5f) {
                self->fall_step = 1.5f;
                ((u32 (*)(s32, s8, s8))sound_effect_play)(0xF, 5, 4);
                play_distance_effect(self, 50.0f, 0.9f);
            }
            lower->position.y = 12.0f + lower->query_position.y;
        }
        lower->position.z = lower->query_position.z;
        collision_list_update_world(HOST(lower->spatial));

        upper = LINKED(self->upper);
        upper->position.x = lower->position.x;
        upper->position.y = lower->position.y + 12.0f;
        upper->position.z = lower->position.z;
        collision_list_update_world(HOST(upper->spatial));

        self->position.x = lower->position.x;
        if (self->position.y - self->follow_step > lower->position.y + 12.0f) {
            self->position.y -= 1.5f + self->follow_step;
            self->follow_step += 1.5f;
        } else {
            self->position.y = lower->position.y + 12.0f;
        }
        self->position.z = lower->position.z;

        if (self->changed != 1) {
            return;
        }
        if (self->position.y != lower->position.y + 12.0f) {
            self->position.y = lower->position.y + 12.0f;
        }

        if (stick_sector_relative_to_actor(self, (*(LiveCamera *)&live_camera).rotation_y_s32) != 0) {
            self->state = 1;
            actor_note_selected_change(0x25, self);
            stop_effect();
        } else {
            if ((HOLDER(self)->query =
                     ship_stop_find_ahead(self, HOST(self->spatial), self->heading, 0)) != 0) {
                selected_stop_volume = HOLDER(self)->query;
                if (selected_stop_volume->type == 0x28) {
                    self->action = 0x15;
                    self->state = 0;
                    ((u32 (*)(s32, s8, s8))sound_effect_play)(0xF, 5, 3);
                } else if (selected_stop_volume->type == 0x14) {
                    if (selected_stop_volume->busy == 0) {
                        move_to_query(selected_stop_volume, COLLISION(self)->second);
                        script_task_queue_tag0d(0xFFFF);
                        self->state = 5;
                    } else {
                        self->state = 1;
                        actor_note_selected_change(0x25, self);
                    }
                    ((u32 (*)(s32, s8, s8))sound_effect_play)(0xF, 5, 3);
                } else {
                    self->state = 1;
                    actor_note_selected_change(0x25, self);
                }
                stop_effect();
            } else {
                actor_note_selected_change(0x26, self);
                self->state = 3;
            }
        }

        update_position_flag(lower, 0xB, 8, &point);
        update_position_flag(lower, 0x10, 0xD, &point);
        update_position_flag(lower, 0x14, 0x11, &point);
        break;
    }

    case 5:
        camera_set_enabled(1);
        actor_note_selected_change(1, self);
        self->rotation_x = 0;
        self->rotation_z = 0;
        self->action = 1;
        self->state = 0;
        break;
    }
}

/* --- 0x801109AC: whether there is floor 24 units ahead of an actor --- */

/*
 * actor_floor_ahead_test: whether there is floor 24 units ahead of an actor.
 *
 * Game: probes the floor at a point 24 ahead at the given yaw and 24 up; fails when the floor
 *   found is more than 1 above the actor.
 * In: yaw, the actor.
 * Out: 1 or 0.
 * Side effects: writes the floor record's ids.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 actor_floor_ahead_test(s32 angle, TargetObject *object) {
    Vec3f position;
    Vec3f output;
    PointSectorFromFacingOriginMatrix matrix;
    s32 result;

    ((void (*)(PointSectorFromFacingOriginMatrix))render_matrix_set_identity)(matrix);
    ((void (*)(PointSectorFromFacingOriginMatrix, s32, s32, s32))render_matrix_rotate_zyx)(matrix, 0, angle, 0);

    position.x = 0.0f;
    position.y = 0.0f;
    position.z = 24.0f;
    ((void (*)(PointSectorFromFacingOriginMatrix, Vec3f *, Vec3f *))render_matrix_transform_point)(matrix, &position, &output);

    position.x = object->position_38.x + output.x;
    position.y = object->position_38.y + output.y + 24.0f;
    position.z = object->position_38.z + output.z;

    result = 1;
    ((CollisionState *)skies_host_address(object->collision_1B8))->field_28 = 0xFFFF;
    ((CollisionState *)skies_host_address(object->collision_1B8))->field_2A = 0xFFFF;
    ground_floor_position_unless_barred(&position, ((CollisionState *)skies_host_address(object->collision_1B8)));

    if (1.0f + object->position_38.y < position.y) {
        result = 0;
    }
    return result;
}

/* --- 0x80110AA0: find a ship stop ahead of an actor --- */

/*
 * Departure from the decomp: the
 * actor (a 0x270-byte payload) keeps its retail layout, so its +0x1C8 field record
 * slot is a guest address (guest.h); the record keeps its retail layout (key at +0x04,
 * model_data.h). The actor's model descriptor passed in and the collision_list_new_box probe
 * are collision volume lists, which keep their retail layout (collision_list_update_world,
 * collision_list_new_box), so their position and rotation words (+0x18, +0x20) are guest
 * addresses, read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Builds a probe object (collision_list_new_box) keyed by the actor's record, places it ahead of
 * the descriptor along `angle`, and returns the first overlapping node of type 0x28,
 * 0x14 or 0x1D; in mode 1 a node more than 45 degrees off the actor's facing is
 * rejected (unless the current stop is type 0x1D). The probe is released.
 */

ShipStopFindAheadResource *ship_stop_find_ahead(ShipStopFindAheadState *state,
                                ShipStopFindAheadInput *input,
                                s32 angle,
                                s32 mode) {
    Vec3f output;
    Vec3f position;
    Matrix4x4 matrix;
    ShipStopFindAheadResource *resource;
    ShipStopFindAheadResource *selected;
    ShipStopFindAheadResource *node;
    ShipStopFindAheadState *owner = state;
    ShipStopFindAheadInput *transform = input;
    s32 rotation = angle;
    s32 kind = mode;

    position = *(const Vec3f *)((u8 *)&field_scripts_constants);
    resource = collision_list_new_box(ship_hull_points);
    resource->field_10 = 0x8000;
    resource->field_12 = 0x2F;
    resource->field_08 = ((ShipStopFindAheadLink *)HOST(owner->link_1C8))->field_04;

    render_matrix_set_identity(&matrix);
    render_matrix_translate(&matrix, ((Vec3f *)HOST(transform->position_18))->x,
                ((Vec3f *)HOST(transform->position_18))->y, ((Vec3f *)HOST(transform->position_18))->z);
    render_matrix_rotate_zyx(&matrix, ((Vec3s32 *)HOST(transform->rotation_20))->x, rotation,
                ((Vec3s32 *)HOST(transform->rotation_20))->z);
    render_matrix_translate(&matrix, 0.0f, 0.0f, 24.0f);
    render_matrix_transform_point(&matrix, &position, &output);

    ((Vec3f *)HOST(resource->position_18))->x = output.x;
    ((Vec3f *)HOST(resource->position_18))->y = output.y;
    ((Vec3f *)HOST(resource->position_18))->z = output.z;
    ((Vec3s32 *)HOST(resource->rotation_20))->x = ((Vec3s32 *)HOST(transform->rotation_20))->x;
    ((Vec3s32 *)HOST(resource->rotation_20))->y = ((Vec3s32 *)HOST(transform->rotation_20))->y;
    ((Vec3s32 *)HOST(resource->rotation_20))->z = ((Vec3s32 *)HOST(transform->rotation_20))->z;
    collision_list_update_world(resource);

    selected = 0;
    node = collision_list_touch_notify(resource);
    if (node != 0) {
        do {
            if (node->field_12 == 0x28 || node->field_12 == 0x14 ||
                node->field_12 == 0x1D) {
                selected = node;
                break;
            }
            node = collision_list_notify_next(resource, node);
        } while (node != 0);
    }

    if (selected != 0 && kind == 1 && (*(ShipStopFindAheadResource * *)&selected_stop_volume)->field_12 != 0x1D) {
        render_matrix_set_identity(&matrix);
        render_matrix_rotate_zyx(&matrix, owner->field_044, owner->field_048,
                    owner->field_04C);
        position.z = 1.0f;
        render_matrix_transform_point(&matrix, &position, &output);
        position.x = ((Vec3f *)HOST(selected->position_18))->x - owner->field_038;
        position.y = ((Vec3f *)HOST(selected->position_18))->y - owner->field_03C;
        position.z = ((Vec3f *)HOST(selected->position_18))->z - owner->field_040;
        vector_normalise(&position);
        if ((s32)(u16)(10430.381f *
                       (f32)fn_80262990(vector_dot_product(&output, &position))) >
            0x2000) {
            selected = 0;
        }
    }

    collision_list_unlink(resource);
    arena_free_list0(resource);
    return selected;
}

/* --- 0x80110D00: action state: moving on the ground --- */

/*
 * player_ground_move_step: action state: moving on the ground.
 *
 * Game: scales the motion by the stick, turns by the stick's x, moves and draws; five still frames
 *   in a row return to standing (state 1, motion 1), a low rate goes to state 3 with motion 10.
 * In: the player object.
 * Out: none.
 * Side effects: writes the player; may start a motion and a sound.
 * Confirmed: read from the code and the decompiled source; not traced in a run; which
 *   action state runs it is inferred from the states it sets, since the handler table
 *   (player_action_handlers) is retail data
 */
void player_ground_move_step(FieldActor *object)
{
    ActorGate gate;
    f32 wrapped_position, input, rate;
    Vec3f previous;

    previous.x = object->target.x;
    previous.y = object->target.y;
    previous.z = object->target.z;

    player_pose_carry_and_snapshot(object);
    rate = object->height_164 / 1.1f;
    object->step_190 = rate * player_walk_motion_rate;
    object->blend_step = 0.33333334f / player_walk_motion_rate;
    input = player_turn_rate * ((f32)pad_record_table[0]->stick_x * 0.0078125f);
    if (0.0f != input) {
        object->enabled_16C = 1;
        object->angle_C8 = 182.04445f * input;
        object->tilt_degrees = input;
    }
    player_object_draw_with_follower(object);

    gate.blocked = 1;
    gate.mode_or_override = gate.blocked;
    gate.mode = gate.blocked;
    if (player_input_diverted != 1 &&
        (event_flag_bits.flags_84 & 0x80000000) == 0) {
        gate.mode = 0;
    }
    if (gate.mode == 0) {
        if (encounter_gate != -1) {
            gate.mode_or_override = 0;
        }
    }
    if (gate.mode_or_override == 0) {
        if (fade_overlay_shown != 1) {
            gate.blocked = 0;
        }
    }
    if (gate.blocked == 0) {
        object->height_164 = player_stick_move_pitched(object, &previous);
    }

    field_player_volume_push(object);

    gate.blocked = 1;
    gate.mode_or_override = gate.blocked;
    gate.mode = gate.blocked;
    if (player_input_diverted != 1 &&
        (event_flag_bits.flags_84 & 0x80000000) == 0) {
        gate.mode = 0;
    }
    if (gate.mode == 0) {
        if (encounter_gate != -1) {
            gate.mode_or_override = 0;
        }
    }
    if (gate.mode_or_override == 0) {
        if (fade_overlay_shown != 1) {
            gate.blocked = 0;
        }
    }
    if (gate.blocked != 0) {
        return;
    }

    if (words_blocks_equal(&object->position.x, &object->target, 0x24) == 1) {
        if (0.0f == object->height_164) {
            player_still_frames++;
            if (player_still_frames < 5) {
                return;
            }
            object->animation_s16 = 1;
            object->requested_animation_172_s16 = 0;
            object->enabled_16C = 0;
            actor_note_selected_change(1, object);
            player_still_frames = 0;
            return;
        }
    }

    if (object->height_164 <= player_run_speed) {
        object->animation_s16 = 3;
        object->requested_animation_172_s16 = 0;
        object->enabled_16C = 0;
        actor_note_selected_change(10, object);
        wrapped_position = object->previous_frame + object->step_190;
        object->frame = wrapped_position;
        if (wrapped_position >= (f32)((PlayerCarriedWalkStepResource *)skies_host_address(object->current_E8))->field_004) {
            object->frame -= (f32)((PlayerCarriedWalkStepResource *)skies_host_address(object->current_E8))->field_004;
        }
    }
}

/* --- 0x80110FBC: action state: moving on the ground with a turn that eases out --- */

/*
 * player_ground_move_ramped_step: action state: moving on the ground with a turn that eases out.
 *
 * Game: as player_ground_move_step, with the turn input replaced by the value at +0x1E0 eased toward zero.
 * In: the player object.
 * Out: none.
 * Side effects: writes the player; may start a motion and a sound.
 * Confirmed: read from the code and the decompiled source; not traced in a run; which
 *   action state runs it is inferred from the states it sets, since the handler table
 *   (player_action_handlers) is retail data
 */
void player_ground_move_ramped_step(FieldActor *object)
{
    ActorGate gate;
    f32 wrapped_position, input, rate;
    Vec3f previous;

    previous.x = object->target.x;
    previous.y = object->target.y;
    previous.z = object->target.z;

    player_pose_carry_and_snapshot(object);
    rate = object->height_164 / 0.7f;
    object->step_190 = rate * player_walk_motion_rate;
    object->blend_step = (1.0f / 3.0f) / player_walk_motion_rate;
    input = object->tilt_degrees;
    if (0.0f != input && object->angle_C8 != 0) {
        if (input < 0.0f) {
            input = input + 2.0;
            object->tilt_degrees = input;
            if (input > 0.0f) {
                object->tilt_degrees = 0.0f;
            }
        } else {
            input = input - 2.0;
            object->tilt_degrees = input;
            if (input < 0.0f) {
                object->tilt_degrees = 0.0f;
            }
        }
        object->angle_C8 = (65536.0f / 360.0f) * object->tilt_degrees;
        object->enabled_16C = 1;
    } else {
        object->enabled_16C = 0;
    }
    player_object_draw_with_follower(object);

    gate.blocked = 1;
    gate.mode_or_override = gate.blocked;
    gate.mode = gate.blocked;
    if (player_input_diverted != 1 &&
        (event_flag_bits.flags_84 & 0x80000000) == 0) {
        gate.mode = 0;
    }
    if (gate.mode == 0) {
        if (encounter_gate != -1) {
            gate.mode_or_override = 0;
        }
    }
    if (gate.mode_or_override == 0) {
        if (fade_overlay_shown != 1) {
            gate.blocked = 0;
        }
    }
    if (gate.blocked == 0) {
        object->height_164 = player_stick_move_pitched(object, &previous);
    }

    field_player_volume_push(object);

    gate.blocked = 1;
    gate.mode_or_override = gate.blocked;
    gate.mode = gate.blocked;
    if (player_input_diverted != 1 &&
        (event_flag_bits.flags_84 & 0x80000000) == 0) {
        gate.mode = 0;
    }
    if (gate.mode == 0) {
        if (encounter_gate != -1) {
            gate.mode_or_override = 0;
        }
    }
    if (gate.mode_or_override == 0) {
        if (fade_overlay_shown != 1) {
            gate.blocked = 0;
        }
    }
    if (gate.blocked != 0) {
        return;
    }

    if (words_blocks_equal(&object->position.x, &object->target, 0x24) == 1) {
        if (0.0f == object->height_164) {
            player_still_frames++;
            if (player_still_frames < 5) {
                return;
            }
            object->animation_s16 = 1;
            object->requested_animation_172_s16 = 0;
            actor_note_selected_change(1, object);
            player_still_frames = 0;
            return;
        }
    }

    if (object->height_164 <= player_walk_speed) {
        object->animation_s16 = 2;
        object->requested_animation_172_s16 = 0;
        actor_note_selected_change(2, object);
        wrapped_position = object->previous_frame + object->step_190;
        object->frame = wrapped_position;
        if (wrapped_position >= (f32)((PlayerCarriedWalkStepResource *)skies_host_address(object->current_E8))->field_004) {
            object->frame -= (f32)((PlayerCarriedWalkStepResource *)skies_host_address(object->current_E8))->field_004;
        }
    } else if (object->height_164 > player_run_speed) {
        object->animation_s16 = 4;
        object->requested_animation_172_s16 = 0;
        actor_note_selected_change(3, object);
        wrapped_position = object->previous_frame + object->step_190;
        object->frame = wrapped_position;
        if (wrapped_position >= (f32)((PlayerCarriedWalkStepResource *)skies_host_address(object->current_E8))->field_004) {
            object->frame -= (f32)((PlayerCarriedWalkStepResource *)skies_host_address(object->current_E8))->field_004;
        }
    }
}

/* --- 0x80111318: field player movement tick --- */

void field_player_move_tick(FieldActor *object)
{
    ActorGate gate;
    f32 wrapped_position, input, rate;
    Vec3f previous;

    previous.x = object->target.x;
    previous.y = object->target.y;
    previous.z = object->target.z;

    player_pose_carry_and_snapshot(object);
    rate = object->height_164 / 0.4f;
    object->step_190 = rate * player_walk_motion_rate;
    object->blend_step = 0.33333334f / player_walk_motion_rate;
    if (0.0f != object->tilt_degrees && object->angle_C8 != 0) {
        if (object->tilt_degrees < 0.0f) {
            f32 value = object->tilt_degrees + 2.0;
            object->tilt_degrees = value;
            if (value > 0.0f) object->tilt_degrees = 0.0f;
        } else {
            f32 value = object->tilt_degrees - 2.0;
            object->tilt_degrees = value;
            if (value < 0.0f) object->tilt_degrees = 0.0f;
        }
        object->angle_C8 = 182.04445f * object->tilt_degrees;
        object->enabled_16C = 1;
    } else {
        object->enabled_16C = 0;
    }
    player_object_draw_with_follower(object);

    gate.blocked = 1;
    gate.mode_or_override = gate.blocked;
    gate.mode = gate.blocked;
    if (player_input_diverted != 1 &&
        (event_flag_bits.flags_84 & 0x80000000) == 0) {
        gate.mode = 0;
    }
    if (gate.mode == 0) {
        if (encounter_gate != -1) {
            gate.mode_or_override = 0;
        }
    }
    if (gate.mode_or_override == 0) {
        if (fade_overlay_shown != 1) {
            gate.blocked = 0;
        }
    }
    if (gate.blocked == 0) {
        object->height_164 = player_stick_move_pitched(object, &previous);
    }

    field_player_volume_push(object);

    gate.blocked = 1;
    gate.mode_or_override = gate.blocked;
    gate.mode = gate.blocked;
    if (player_input_diverted != 1 &&
        (event_flag_bits.flags_84 & 0x80000000) == 0) {
        gate.mode = 0;
    }
    if (gate.mode == 0) {
        if (encounter_gate != -1) {
            gate.mode_or_override = 0;
        }
    }
    if (gate.mode_or_override == 0) {
        if (fade_overlay_shown != 1) {
            gate.blocked = 0;
        }
    }
    if (gate.blocked != 0) {
        return;
    }

    if (words_blocks_equal(&object->position.x, &object->target, 0x24) == 1) {
        if (0.0f == object->height_164) {
            player_still_frames++;
            if (player_still_frames < 5) {
                return;
            }
            object->animation_s16 = 1;
            object->requested_animation_172_s16 = 0;
            actor_note_selected_change(1, object);
            player_still_frames = 0;
            return;
        }
    }

    if (object->height_164 > player_walk_speed) {
        object->animation_s16 = 3;
        object->requested_animation_172_s16 = 0;
        actor_note_selected_change(10, object);
        wrapped_position = object->previous_frame + object->step_190;
        object->frame = wrapped_position;
        if (wrapped_position >= (f32)((PlayerCarriedWalkStepResource *)skies_host_address(object->current_E8))->field_004) {
            object->frame -= (f32)((PlayerCarriedWalkStepResource *)skies_host_address(object->current_E8))->field_004;
        }
    }
}

/* --- 0x801115EC: action state: standing on the ground --- */

/*
 * player_ground_stand_step: action state: standing on the ground.
 *
 * Game: plays motion 1 or 0x0B, eases the leftover turn (+0x1E0) to zero, and goes to state 2 when
 *   the stick moves and nothing inhibits it.
 * In: the player object.
 * Out: none.
 * Side effects: writes the player; may start a motion and a sound.
 * Confirmed: read from the code and the decompiled source; not traced in a run; which
 *   action state runs it is inferred from the states it sets, since the handler table
 *   (player_action_handlers) is retail data
 */
void player_ground_stand_step(PlayerGroundStandStepState *state) {
    f32 value;
    PlayerCarriedWalkStepGate gate;

    player_pose_carry_and_snapshot(state);
    state->field_164 = 0.0f;
    state->field_190 = 1.0f;
    if (idle_dimmer_frames >= 0x384) {
        if (player_variant_index() == 0) {
            actor_note_selected_change(0xB, state);
            state->field_190 = 0.8f;
        } else {
            actor_note_selected_change(1, state);
        }
    } else {
        actor_note_selected_change(1, state);
    }

    if (0.0f != state->field_1E0 && state->field_C8 != 0) {
        if (state->field_1E0 < 0.0f) {
            value = (f32)((double)state->field_1E0 + 2.0);
            state->field_1E0 = value;
            if (value > 0.0f) {
                state->field_1E0 = 0.0f;
            }
        } else {
            value = (f32)((double)state->field_1E0 - 2.0);
            state->field_1E0 = value;
            if (value < 0.0f) {
                state->field_1E0 = 0.0f;
            }
        }
        value = state->field_1E0;
        state->field_C8 = (s32)(182.04445f * value);
        state->state_16C = 1;
    } else {
        state->state_16C = 0;
    }

    player_object_draw_with_follower(state);
    field_player_volume_push(state);

    gate.first = 1;
    gate.second = gate.first;
    gate.third = gate.first;
    if (player_input_diverted != 1) {
        if ((*(u32 *)(((u8 *)&event_flag_bits) + 0x84) & 0x80000000) == 0) {
            gate.third = 0;
        }
    }
    if (gate.third == 0 && encounter_gate != -1) {
        gate.second = 0;
    }
    if (gate.second == 0 && fade_overlay_shown != 1) {
        gate.first = 0;
    }
    if (gate.first == 0) {
        if (controller_stick_magnitude(0, 0xA) != 0.0f && stick_input_locked == 0) {
            state->state_170 = 2;
            state->state_172 = 0;
            actor_note_selected_change(2, state);
            state->field_18C = 16.0f;
        }
    }
}

/* --- 0x801117C4: player ship docking motion --- */

#define PLAYER_SHIP_DOCK_MOTION_DOCK_PARAMS(state) \
    ((PlayerShipDockMotionValue *)HOST(((PlayerShipDockMotionCount *)HOST( \
        ((PlayerShipDockMotionBridge *)HOST(((PlayerShipDockMotionContainer *)HOST((state)->container_1C4))->link_10->bridge_04))->count_1C8))->value_10))

/*
 * Departure from the decomp: the actors
 * (this one, and the one its query link names) keep their retail layout, so the
 * +0xE8 animation, +0x1B8 collision, +0x1C4 query holder and +0x1C8 field record
 * slots are guest addresses (guest.h) and the scalars after +0xE8 keep their retail
 * offsets; the record's parameter list (+0x10, model_data.h) is a guest address too.
 * The query holder's +0x10 link keeps the decomp's view. The link is a collision
 * volume list (collision_list_from_tree), which keeps its retail layout (collision_list_touch_notify): its +0x04
 * owner actor is a guest address, read through HOST(); the decomp's pointer read eight
 * bytes at host +0x08 (the list's id and flags).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Samples the motion's offset from the saved base pose (moving the ship meanwhile
 * from the base), then adds it to the base. State 0: when the motion ends, rebases
 * and plays motion 0x29 (state 0x10); state 0x10: when that ends, rebases, plays the
 * idle motion and, once the ground under the ship matches the dock's parameter word
 * 9 (ground_floor_named_mesh), returns to state 1/0.
 */

/* The parameter list of the record of the actor the query holder's link names. */

/*
 * player_ship_dock_motion: player ship docking motion.
 *
 * Game: the player's ship settling into a dock.
 * In: state (the actor: animation +0xE8, collision +0x1B8, query holder +0x1C4, record +0x1C8).
 * Out: nothing.
 * Side effects: applies the motion's offset from the base pose; plays motion 0x29 (state 0x10),
 *   then the idle motion, and once the ground under the ship matches the dock's parameter word 9
 *   (ground_floor_named_mesh) returns to state 1/0.
 * Confirmed: crashed at address 0x10 as Vyse steps off at the dock (it read the volume list's id
 *   as its owner); fixed in PR #41 (the development notes "The dock crash").
 */
void player_ship_dock_motion(PlayerShipDockMotionState *state) {
    PlayerShipDockMotionOutput output;
    u8 saved[0x24];

    state->field_190 = 1.0f;
    words_copy_block(saved, &state->position_38, 0x24);
    words_copy_block(&state->position_38, &state->position_104, 0x24);
    follower_place_beside_ship(state);
    follower_sample_offset(&output, state, HOST(state->animation_E8), state->frame_18C);
    player_object_draw(state);
    player_climbing_flag = 1;
    words_copy_block(&state->position_38, saved, 0x24);

    state->position_38.x = state->position_104.x + output.position.x;
    state->position_38.y = state->position_104.y + output.position.y;
    state->position_38.z = state->position_104.z + output.position.z;
    state->rotation_44 = state->field_110 + output.rotation[0];
    state->rotation_48 = state->field_114 + output.rotation[1];
    state->rotation_4C = state->field_118 + output.rotation[2];

    switch (state->state_172) {
    case 0:
        if (state->field_198 == 1) {
            state->position_104.x = state->position_38.x;
            state->position_104.y = state->position_38.y;
            state->position_104.z = state->position_38.z;
            state->field_110 = state->rotation_44;
            state->field_114 = state->rotation_48;
            state->field_118 = state->rotation_4C;
            actor_note_selected_change(0x29, state);
            state->field_19C = 1;
            state->state_172 = 0x10;
        }
        break;

    case 0x10:
        if (state->field_198 == 1) {
            state->position_104.x = state->position_38.x;
            state->position_104.y = state->position_38.y;
            state->position_104.z = state->position_38.z;
            state->field_110 = state->rotation_44;
            state->field_114 = state->rotation_48;
            state->field_118 = state->rotation_4C;
            actor_note_selected_change(1, state);
            state->field_19C = 1;
            if (ground_floor_named_mesh(
                    &state->position_38,
                    HOST(state->resource_1B8),
                    0xFFFF,
                    (u16)((PLAYER_SHIP_DOCK_MOTION_DOCK_PARAMS(state)->type_00 > 8)
                              ? PLAYER_SHIP_DOCK_MOTION_DOCK_PARAMS(state)->count_24
                              : 0)) == 1) {
                state->state_170 = 1;
                state->state_172 = 0;
            }
        }
        break;
    }
}

/* --- 0x801119D4: action state: hanging from monkey bars --- */

/*
 * player_bars_hang_step: action state: hanging from monkey bars.
 *
 * Game: holds still; the stick forward goes to state 17 with motion 43, back to state 18 with
 *   motion 42.
 * In: the player object.
 * Out: none.
 * Side effects: writes the player; may start a motion and a sound.
 * Confirmed: read from the code and the decompiled source; not traced in a run; which
 *   action state runs it is inferred from the states it sets, since the handler table
 *   (player_action_handlers) is retail data
 */
void player_bars_hang_step(PlayerBarsHangStepState *state) {
    s32 result;
    s32 current;

    state->field_190 = 1.0f;
    player_object_draw_with_follower(state);
    current = state->state_172;
    switch (current) {
    case 0:
        result = stick_sector_relative_to_actor(state, live_camera.rotation_y_s32);
        if (result == 0) {
            actor_note_selected_change(43, state);
            state->state_170 = 17;
            state->state_172 = 0;
        } else if (result == 2) {
            actor_note_selected_change(42, state);
            state->state_170 = 18;
            state->state_172 = 0;
        }
        break;
    }
}

/* --- 0x80111A78: action state: moving forward along monkey bars --- */

/*
 * player_bars_forward_step: action state: moving forward along monkey bars.
 *
 * Game: follows the motion's movement; when it ends repeats on stick forward (motion 43), keeps
 *   the state on back, else hangs (state 0x13).
 * In: the player object.
 * Out: none.
 * Side effects: writes the player; may start a motion and a sound.
 * Confirmed: read from the code and the decompiled source; not traced in a run; which
 *   action state runs it is inferred from the states it sets, since the handler table
 *   (player_action_handlers) is retail data
 */
void player_bars_forward_step(PlayerBarsForwardStepState *state) {
    PlayerShipDockMotionOutput output;
    u8 saved[0x24];
    s32 result;
    s32 current;

    state->field_190 = 1.0f;
    words_copy_block(saved, &state->position_38, 0x24);
    words_copy_block(&state->position_38, &state->position_104, 0x24);
    follower_place_beside_ship(state);
    follower_sample_offset(&output, state, ((void *)skies_host_address(state->animation_E8)), state->frame_18C);
    player_object_draw(state);
    player_climbing_flag = 1;
    words_copy_block(&state->position_38, saved, 0x24);

    state->position_38.x = state->position_104.x + output.position.x;
    state->position_38.y = state->position_104.y + output.position.y;
    state->position_38.z = state->position_104.z + output.position.z;
    state->rotation_44 = state->field_110 + output.rotation[0];
    state->rotation_48 = state->field_114 + output.rotation[1];
    state->rotation_4C = state->field_118 + output.rotation[2];

    current = state->state_172;
    switch (current) {
    case 0:
        if (state->field_198 == 1) {
            state->position_104.x = state->position_38.x;
            state->position_104.y = state->position_38.y;
            state->position_104.z = state->position_38.z;
            state->field_110 = state->rotation_44;
            state->field_114 = state->rotation_48;
            state->field_118 = state->rotation_4C;
            result = stick_sector_relative_to_actor(state, live_camera.rotation_y_s32);
            if (result == 0) {
                actor_note_selected_change(0x2B, state);
                state->field_19C = 1;
                state->state_170 = 0x11;
                state->state_172 = 0;
            } else if (result == 2) {
                actor_note_selected_change(0x2C, state);
                state->field_19C = 1;
            } else {
                actor_note_selected_change(0x2A, state);
                state->field_19C = 1;
                state->state_170 = 0x13;
                state->state_172 = 0;
            }
        }
        break;
    }
}

/* --- 0x80111C38: action state: moving back along monkey bars --- */

/*
 * player_bars_back_step: action state: moving back along monkey bars.
 *
 * Game: follows the motion's movement; when it ends goes to state 0x12 on stick back (motion 44),
 *   else hangs (state 0x13).
 * In: the player object.
 * Out: none.
 * Side effects: writes the player; may start a motion and a sound.
 * Confirmed: read from the code and the decompiled source; not traced in a run; which
 *   action state runs it is inferred from the states it sets, since the handler table
 *   (player_action_handlers) is retail data
 */
void player_bars_back_step(PlayerBarsForwardStepState *state) {
    PlayerShipDockMotionOutput output;
    u8 saved[0x24];
    s32 result;
    s32 current;

    state->field_190 = 1.0f;
    words_copy_block(saved, &state->position_38, 0x24);
    words_copy_block(&state->position_38, &state->position_104, 0x24);
    follower_place_beside_ship(state);
    follower_sample_offset(&output, state, ((void *)skies_host_address(state->animation_E8)), state->frame_18C);
    player_object_draw(state);
    player_climbing_flag = 1;
    words_copy_block(&state->position_38, saved, 0x24);

    state->position_38.x = state->position_104.x + output.position.x;
    state->position_38.y = state->position_104.y + output.position.y;
    state->position_38.z = state->position_104.z + output.position.z;
    state->rotation_44 = state->field_110 + output.rotation[0];
    state->rotation_48 = state->field_114 + output.rotation[1];
    state->rotation_4C = state->field_118 + output.rotation[2];

    current = state->state_172;
    switch (current) {
    case 0:
        if (state->field_198 == 1) {
            state->position_104.x = state->position_38.x;
            state->position_104.y = state->position_38.y;
            state->position_104.z = state->position_38.z;
            state->field_110 = state->rotation_44;
            state->field_114 = state->rotation_48;
            state->field_118 = state->rotation_4C;
            result = stick_sector_relative_to_actor(state, live_camera.rotation_y_s32);
            if (result == 0) {
                actor_note_selected_change(0x2B, state);
            } else if (result == 2) {
                actor_note_selected_change(0x2C, state);
                state->state_170 = 0x12;
                state->state_172 = 0;
            } else {
                actor_note_selected_change(0x2A, state);
                state->field_19C = 1;
                state->state_170 = 0x13;
                state->state_172 = 0;
            }
        }
        break;
    }
}

/* --- 0x80111DE8: player ship turn-in-place motion, chunk 42 variant --- */

#define ASSET(state) \
    ((PlayerShipTurnInPlaceAsset *)HOST(((PlayerShipTurnInPlaceContainer *)HOST((state)->container_1C8))->asset_1C))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its +0xE8
 * animation and +0x1C8 field record slots are guest addresses (guest.h) and the
 * scalars after +0xE8 keep their retail offsets. The record keeps its retail layout
 * (model_data.h): its +0x1C chunk list holds guest addresses, so chunk 42 compares
 * with the animation slot as a word.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Samples the motion's offset from the saved base pose (moving the ship meanwhile
 * from the base), then adds it to the base. In state 0, when the motion ends or is
 * the record's chunk 42, rebases and, by the turn direction (stick_sector_relative_to_actor), plays
 * motion 0x2B (state 0x11), 0x2C (state 0x12) or 0x2A.
 */

void player_ship_turn_in_place(PlayerShipTurnInPlaceState *state) {
    PlayerShipDockMotionOutput output;
    u8 saved[0x24];
    s32 result;
    s32 current;

    state->field_190 = 1.0f;
    words_copy_block(saved, &state->position_38, 0x24);
    words_copy_block(&state->position_38, &state->position_104, 0x24);
    follower_place_beside_ship(state);
    follower_sample_offset(&output, state, HOST(state->animation_E8), state->frame_18C);
    player_object_draw(state);
    player_climbing_flag = 1;
    words_copy_block(&state->position_38, saved, 0x24);

    state->position_38.x = state->position_104.x + output.position.x;
    state->position_38.y = state->position_104.y + output.position.y;
    state->position_38.z = state->position_104.z + output.position.z;
    state->rotation_44 = state->field_110 + output.rotation[0];
    state->rotation_48 = state->field_114 + output.rotation[1];
    state->rotation_4C = state->field_118 + output.rotation[2];

    current = state->state_172;
    switch (current) {
    case 0:
        if (state->field_198 != 1) {
            if (state->animation_E8 !=
                ((ASSET(state)->type_00 > 42)
                     ? ASSET(state)->resource_AC
                     : 0)) {
                break;
            }
        }

        state->position_104.x = state->position_38.x;
        state->position_104.y = state->position_38.y;
        state->position_104.z = state->position_38.z;
        state->field_110 = state->rotation_44;
        state->field_114 = state->rotation_48;
        state->field_118 = state->rotation_4C;
        result = stick_sector_relative_to_actor(state, live_camera.rotation_y_s32);
        if (result == 0) {
            actor_note_selected_change(0x2B, state);
            state->state_170 = 0x11;
            state->state_172 = 0;
        } else if (result == 2) {
            actor_note_selected_change(0x2C, state);
            state->state_170 = 0x12;
            state->state_172 = 0;
        } else {
            actor_note_selected_change(0x2A, state);
            state->field_19C = 1;
        }
        break;
    }
}

/* --- 0x80111FC4: action state: a climbing motion that moves the player --- */

/*
 * player_climb_motion_step: action state: a climbing motion that moves the player.
 *
 * Game: plays a motion to its end with the pose held, then applies the motion's travel and turn to
 *   the pose and returns to sub-state 0.
 * In: the player object.
 * Out: none.
 * Side effects: writes the player; may start a motion and a sound.
 * Confirmed: read from the code and the decompiled source; not traced in a run; which
 *   action state runs it is inferred from the states it sets, since the handler table
 *   (player_action_handlers) is retail data
 */
void player_climb_motion_step(PlayerClimbMotionStepState *state) {
    Vec3f position;
    PlayerShipDockMotionOutput output;
    PlayerClimbMotionStepRecord record;
    u8 saved[0x24];
    f32 scale;

    state->field_190 = 1.0f;
    if (state->state_172 == 0 || state->state_172 == 1) {
        player_object_draw_with_follower(state);
    } else {
        words_copy_block(saved, &state->position_38, 0x24);
        words_copy_block(&state->position_38, &state->position_104, 0x24);
        follower_place_beside_ship(state);
        follower_sample_offset(&output, state, ((void *)skies_host_address(state->animation_E8)), state->frame_18C);
        player_object_draw(state);
        player_climbing_flag = 1;
        words_copy_block(&state->position_38, saved, 0x24);
    }

    switch (state->state_172) {
    case 0:
        camera_set_enabled(0);
        record.position.x = ((Vec3f *)skies_host_address(player_climb_volume->position_18))->x;
        record.position.y = state->position_38.y;
        record.position.z = ((Vec3f *)skies_host_address(player_climb_volume->position_18))->z;
        record.field_18 = 0.7f;
        record.field_1C = 2;
        record.field_20 = 0x7FFFFFFF;
        record.field_24 = 1.0f;
        record.field_28 = ((PlayerClimbMotionStepResource *)skies_host_address(state->resource_1B8))->identifier;
        record.field_2C = 1;
        ((void (*)(u16, s32, const PlayerClimbMotionStepRecord *, ...))script_object_queue_path_follow)(0xFFFF, 1, &record);

        scale = 0.005493164f;
        position.x = 0.0f;
        position.y = scale * (f32)(s32)(((PlayerClimbMotionStepValue *)skies_host_address(player_climb_volume->field_20))->value_04 & 0xFFFF);
        position.z = 0.0f;
        ((s32 (*)(u16, const Vec3f *, u32, u32, u32, s32))script_object_queue_tag0a)(0xFFFF, &position, 0xA, 2, 0x7FFFFFFF, 0xC8);
        ((s32 (*)(u16))script_task_queue_tag0d)(0xFFFF);
        state->state_172 = 1;
        break;

    case 1:
        state->position_104.x = state->position_38.x;
        state->position_104.y = state->position_38.y;
        state->position_104.z = state->position_38.z;
        state->field_110 = state->rotation_44;
        state->field_114 = state->rotation_48;
        state->field_118 = state->rotation_4C;
        actor_note_selected_change(0x28, state);
        state->state_172 = 5;
        break;

    case 5:
        if (state->field_19C == 1) {
            state->state_172 = 0x10;
        }
        break;

    case 0x10:
        state->position_38.x = state->position_104.x + output.position.x;
        state->position_38.y = state->position_104.y + output.position.y;
        state->position_38.z = state->position_104.z + output.position.z;
        state->rotation_44 = state->field_110 + output.rotation[0];
        state->rotation_48 = state->field_114 + output.rotation[1];
        state->rotation_4C = state->field_118 + output.rotation[2];
        state->state_170 = 0x10;
        state->state_172 = 0;
        break;
    }
}

/* --- 0x8011226C: ship motion ground test --- */

#define SHIP_MOTION_GROUND_TEST_DOCK_PARAMS() \
    ((ShipMotionGroundTestInner *)HOST(((ShipMotionGroundTestMiddle *)HOST(((ShipMotionGroundTestContainer *)HOST(climb_end_volume->field_04))->field_1C8))->field_10))

/*
 * Departure from the decomp: the actors (this one, and the dock actor the current stop climb_end_volume
 * names at its +0x04) keep their retail layout, so the +0x1B8 collision and +0x1C8
 * field record slots are guest addresses (guest.h); the record's parameter list
 * (+0x10, model_data.h) is a guest address too. The stop is a collision volume list
 * (collision_list_from_tree), which keeps its retail layout (collision_list_touch_notify): its owner (+0x04) is a
 * guest address, read through HOST(); the decomp's pointer read eight bytes at host
 * +0x08.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * From the actor's pose (moved to its attachment frame when +0x16C is 1), plays the
 * whole motion through to its last frame, then queries the ground at the end pose
 * (ground_floor_named_mesh with the dock's parameter word 9, floor_probe_sample_points) and returns 1 when it
 * finds none; the actor's pose is restored.
 */

/* The parameter list of the record of the dock actor the current stop names. */

/*
 * ship_motion_ground_test: tests whether a ship motion ends on solid ground.
 *
 * Game: lets the player's ship turn onto a dock only where the docking motion would end on ground
 *   (player_ship_turn_onto_dock asks it).
 * In: state (the actor), animation (the motion to test); the current stop climb_end_volume.
 * Out: 1 when the end pose finds no ground, else 0.
 * Side effects: none lasting; plays the motion to its last frame and restores the pose.
 * Confirmed: read from code; it read the volume list's guest words as host pointers, found by the
 *   layoutcheck heap sweep and fixed in PR #41.
 */
s32 ship_motion_ground_test(ShipMotionGroundTestState *state, ShipMotionGroundTestAnimation *animation) {
    PlayerShipDockMotionOutput position_snapshot;
    PlayerShipDockMotionOutput saved_position;
    PlayerShipDockMotionOutput output;
    f32 matrix[4][4];
    f32 zero[3];
    f32 frame;

    words_copy_block(&position_snapshot, &state->position_038, 0x24);
    if (state->field_16C == 1) {
        render_matrix_set_identity(matrix);
        render_matrix_translate(matrix, state->position_038.x,
                    state->position_038.y, state->position_038.z);
        render_matrix_rotate_zyx(matrix, state->rotation_044,
                    state->rotation_048, state->rotation_04C);
        render_matrix_translate(matrix, state->field_0B4,
                    state->field_0B8, state->field_0BC);
        render_matrix_rotate_zyx(matrix, state->rotation_0C0,
                    state->rotation_0C4, state->rotation_0C8);
        zero[0] = 0.0f;
        zero[1] = 0.0f;
        zero[2] = 0.0f;
        render_matrix_transform_point(matrix, zero, &state->position_038);
    }

    words_copy_block(&saved_position, &state->position_038, 0x24);
    frame = 0.0f;
    while (frame < (f32)animation->frame_count_04) {
        follower_sample_offset(&output, state, animation, frame);
        state->position_038.x = saved_position.position.x + output.position.x;
        state->position_038.y = saved_position.position.y + output.position.y;
        state->position_038.z = saved_position.position.z + output.position.z;
        state->rotation_044 = saved_position.rotation[0] + output.rotation[0];
        state->rotation_048 = saved_position.rotation[1] + output.rotation[1];
        state->rotation_04C = saved_position.rotation[2] + output.rotation[2];
        frame += 1.0f;
    }

    ground_floor_named_mesh(&state->position_038, HOST(state->field_1B8),
                0xFFFF,
                (u16)((SHIP_MOTION_GROUND_TEST_DOCK_PARAMS()->type_00 > 8)
                          ? SHIP_MOTION_GROUND_TEST_DOCK_PARAMS()->value_24
                          : 0));
    {
        s32 value;

        value = floor_probe_sample_points(3, &state->position_038,
                            player_floor_probe_offsets, HOST(state->field_1B8)) == 0;
        words_copy_block(&state->position_038, &position_snapshot, 0x24);
        return value;
    }
}

/* --- 0x80112498: player ship turn onto a dock --- */

/*
 * Departure from the decomp: the actors
 * (this one, and the dock actor the current stop climb_end_volume names at its +0x04) keep
 * their retail layout, so the +0xE8 animation, +0x1B8 collision and +0x1C8 field
 * record slots are guest addresses (guest.h), +0x23C is the u32 sound handle
 * (sound_effect_play's id, passed to sound_request_stop_by_id as such) and the scalars keep their retail
 * offsets. The records keep their retail layout (model_data.h): parameter list +0x10
 * and chunk list +0x1C are guest addresses, so the chunk entry the decomp turned into
 * a pointer through an s32 is HOST() of that entry. The stop is a collision volume
 * list (collision_list_from_tree), which keeps its retail layout (collision_list_touch_notify): its owner (+0x04)
 * and rotation (+0x20) words are guest addresses, read through HOST(), and its type
 * (+0x12) keeps its retail offset; the decomp's pointers moved all three.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Samples the motion's offset from the base pose and applies it. State 0 stops the
 * engine sound and picks the turn direction towards the dock's heading; state 2 turns
 * in steps until the dock's motion (chunk `index`) would end on solid ground
 * (ship_motion_ground_test); state 5 plays it, leaving the attachment frame if attached; state
 * 0x10 waits for it, then plays the idle motion; state 0x20 waits until the ground
 * under the ship matches the dock's parameter word 9, then docks (player_motion_offsets_clear).
 */

/*
 * player_ship_turn_onto_dock: player ship turn onto a dock.
 *
 * Game: the player's ship turning to dock.
 * In: state (the actor); the current stop climb_end_volume (its owner, rotation and type).
 * Out: nothing.
 * Side effects: stops the engine sound, turns towards the dock's heading until the dock's motion
 *   would end on solid ground (ship_motion_ground_test), plays it, then the idle motion, and docks
 *   (player_motion_offsets_clear) once the ground matches the dock's parameter word 9.
 * Confirmed: read from code; it read the volume list's guest words as host pointers, found by the
 *   layoutcheck heap sweep and fixed in PR #41.
 */
void player_ship_turn_onto_dock(PlayerShipTurnOntoDockState *state) {
    PlayerShipDockMotionOutput output;
    u8 saved[0x24];
    u8 matrix[0x40];
    Vec3f origin;

    state->field_190 = 1.0f;
    words_copy_block(saved, &state->position_38, 0x24);
    words_copy_block(&state->position_38, &state->position_104, 0x24);
    follower_place_beside_ship(state);
    follower_sample_offset(&output, state, HOST(state->animation_E8), state->frame_18C);
    player_object_draw(state);
    player_climbing_flag = 1;
    words_copy_block(&state->position_38, saved, 0x24);

    state->position_38.x = state->position_104.x + output.position.x;
    state->position_38.y = state->position_104.y + output.position.y;
    state->position_38.z = state->position_104.z + output.position.z;
    state->rotation_44 = state->field_110 + output.rotation[0];
    state->rotation_48 = state->field_114 + output.rotation[1];
    state->rotation_4C = state->field_118 + output.rotation[2];

    switch (state->state_172) {
    case 0:
        if ((s32)state->flag_1EC == 1) {
            sound_request_stop_by_id(state->handle_23C);
            state->flag_1EC = 0;
        }
        if (((s32 (*)(int, u16))angle_difference_wrapped)((u16)(((PlayerShipTurnOntoDockHeading *)HOST((*(ClimbEndVolume * *)&climb_end_volume)->heading_20))->angle_04 + 0x4000), state->rotation_48) < 0) {
            state->direction_20C = 1;
        } else {
            state->direction_20C = -1;
        }
        state->state_172 = 2;
    case 2: {
        s32 offset;
        s32 index;
        s32 target;

        index = (*(ClimbEndVolume * *)&climb_end_volume)->index;
        target = state->rotation_48 + state->direction_20C * 0x5B0;
        offset = index * 4;

        while (state->rotation_48 != target) {
            s32 *list = (s32 *)HOST(((PlayerShipTurnOntoDockContext *)HOST(state->context_1C8))->list_1C);
            void *animation;

            if (list[0] > index) {
                list = (s32 *)((u8 *)list + offset);
                animation = HOST((u32)list[1]);
            } else {
                animation = 0;
            }
            if (ship_motion_ground_test(state, animation) == 1) {
                state->state_172 = 5;
                break;
            }
            state->rotation_48 += state->direction_20C * 0xB6;
        }
        state->field_114 = state->rotation_48;
        break;
    }
    case 5:
        actor_note_selected_change((*(ClimbEndVolume * *)&climb_end_volume)->index, state);
        state->field_19C = 1;
        if (state->flag_16C == 1) {
            state->position_38.y -= 1.0f;
            render_matrix_set_identity(matrix);
            render_matrix_translate(matrix, state->position_38.x, state->position_38.y, state->position_38.z);
            render_matrix_rotate_zyx(matrix, state->rotation_44, state->rotation_48, state->rotation_4C);
            render_matrix_translate(matrix, state->offset_B4.x, state->offset_B4.y, state->offset_B4.z);
            render_matrix_rotate_zyx(matrix, state->turn_C0, state->turn_C4, state->turn_C8);
            origin.x = 0.0f;
            origin.y = 0.0f;
            origin.z = 0.0f;
            render_matrix_transform_point(matrix, &origin, &state->position_38);
            state->flag_16C = 0;
        }
        state->position_104.x = state->position_38.x;
        state->position_104.y = state->position_38.y;
        state->position_104.z = state->position_38.z;
        state->field_110 = state->rotation_44;
        state->field_114 = state->rotation_48;
        state->field_118 = state->rotation_4C;
        state->state_172 = 0x10;
        break;
    case 0x10:
        if (state->field_198 != 1) {
            break;
        }
        actor_note_selected_change(1, state);
        state->field_19C = 1;
        state->position_104.x = state->position_38.x;
        state->position_104.y = state->position_38.y;
        state->position_104.z = state->position_38.z;
        state->field_110 = state->rotation_44;
        state->field_114 = state->rotation_48;
        state->field_118 = state->rotation_4C;
        state->rotation_44 = 0;
        state->rotation_4C = 0;
        state->state_172 = 0x20;
    case 0x20: {
        s32 value;

        PlayerShipTurnOntoDockClock *clock = (PlayerShipTurnOntoDockClock *)HOST(
            ((PlayerShipTurnOntoDockClockHolder *)HOST(((PlayerShipTurnOntoDockOwner *)HOST((*(ClimbEndVolume * *)&climb_end_volume)->owner))->holder_1C8))->clock_10);

        if (clock->frame_00 > 8) {
            value = clock->value_24;
        } else {
            value = 0;
        }
        if (ground_floor_named_mesh(&state->position_38, HOST(state->resource_1B8), 0xFFFF, value) == 1) {
            player_motion_offsets_clear(state);
            state->state_170 = 1;
            state->state_172 = 0;
        }
        camera_set_enabled(1);
        break;
    }
    }
}

/* --- 0x80112868: action state: climbing a rope --- */

/*
 * player_rope_climb_step: action state: climbing a rope.
 *
 * Game: by the stick climbs up or down with motions 0x1F and 0x20 and a looping sound, idles with
 *   motion 0x1E, turns round the rope by 0x2D8 a frame on stick x, and keeps the previous pose in
 *   step.
 * In: the player object.
 * Out: none.
 * Side effects: writes the player; may start a motion and a sound.
 *   With --quick-ladders, takes twice retail's 0.1 steps a frame, testing the rope's end after
 *   each, and plays the climbing motion twice as fast (skies_quick_rope_limit, _rate).
 * Confirmed: read from the code and the decompiled source; not traced in a run. Action
 *   states 11 to 13 are the rope's: the handler table player_action_handlers, read from the disc's
 *   main.dol (docs/game/moving-around.md).
 */
void player_rope_climb_step(RouteState *state) {
    s16 input;
    s32 replace_sound;
    s8 active;
    f32 elapsed;

    state->field_190 = skies_quick_rope_rate(1.0f); /* skies: --quick-ladders */
    player_object_draw_with_follower(state);

    input = pad_record_table[0]->stick_y;
    if (input < -10) {
        replace_sound = 1;
        if (move_sound_last_effect == 5 && move_sound_last_variant == 0x1C) {
            replace_sound = 0;
        }
        active = state->sound_active_1EC;
        if (active != 1 || replace_sound != 0) {
            if (active == 1 && replace_sound != 0 && active == 1) {
                sound_request_stop_by_id(state->sound_handle_23C);
                state->sound_active_1EC = 0;
            }
            state->sound_handle_23C = sound_effect_play(0x0F, 5, 0x1C);
            move_sound_last_effect = 5;
            move_sound_last_variant = 0x1C;
            state->sound_active_1EC = 1;
        }
        actor_note_selected_change(0x1F, state);
        if (state->field_19C == 1) {
            input = pad_record_table[0]->stick_x;
            if (input > 0x20) {
                state->rotation_y_048 += 0x2D8;
                state->field_114 = state->rotation_y_048;
            } else if (input < -0x20) {
                state->rotation_y_048 -= 0x2D8;
                state->field_114 = state->rotation_y_048;
            }
            elapsed = 0.0f;
            while (elapsed <= skies_quick_rope_limit(0.3f, 0.1f)) { /* skies: --quick-ladders */
                state->position_y_03C += 0.1f;
                collision_list_follow_actor(state, ((RouteDescriptor *)skies_host_address(state->descriptor_1BC)));
                if (state->state_170 == 0x0E) {
                    break;
                }
                elapsed += 0.1f;
            }
        }
    } else if (input > 10) {
        replace_sound = 1;
        if (move_sound_last_effect == 5 && move_sound_last_variant == 0x1D) {
            replace_sound = 0;
        }
        active = state->sound_active_1EC;
        if (active != 1 || replace_sound != 0) {
            if (active == 1 && replace_sound != 0 && active == 1) {
                sound_request_stop_by_id(state->sound_handle_23C);
                state->sound_active_1EC = 0;
            }
            state->sound_handle_23C = sound_effect_play(0x0F, 5, 0x1D);
            move_sound_last_effect = 5;
            move_sound_last_variant = 0x1D;
            state->sound_active_1EC = 1;
        }
        actor_note_selected_change(0x20, state);
        if (state->field_19C == 1) {
            input = pad_record_table[0]->stick_x;
            if (input > 0x20) {
                state->rotation_y_048 += 0x2D8;
                state->field_114 = state->rotation_y_048;
            } else if (input < -0x20) {
                state->rotation_y_048 -= 0x2D8;
                state->field_114 = state->rotation_y_048;
            }
            elapsed = 0.0f;
            while (elapsed <= skies_quick_rope_limit(1.0f, 0.1f)) { /* skies: --quick-ladders */
                state->position_y_03C -= 0.1f;
                collision_list_follow_actor(state, ((RouteDescriptor *)skies_host_address(state->descriptor_1BC)));
                if (state->state_170 == 0x0E) {
                    break;
                }
                elapsed += 0.1f;
            }
        }
    } else {
        if (state->sound_active_1EC == 1) {
            sound_request_stop_by_id(state->sound_handle_23C);
            state->sound_active_1EC = 0;
        }
        actor_note_selected_change(0x1E, state);
    }

    state->position_104.x = state->position_x_038;
    state->position_104.y = state->position_y_03C;
    state->position_104.z = state->position_z_040;
    state->field_110 = state->rotation_x_044;
    state->field_114 = state->rotation_y_048;
    state->field_118 = state->rotation_z_04C;
}

/* --- 0x80112BB4: action state: holding a rope --- */

/*
 * player_rope_hold_step: action state: holding a rope.
 *
 * Game: turns round the rope by the stick, keeps the direction sound, and starts the up, down or
 *   idle motion by the stick.
 * In: the player object.
 * Out: none.
 * Side effects: writes the player; may start a motion and a sound.
 *   With --quick-ladders, takes twice retail's 0.1 steps a frame, testing the rope's end after
 *   each, and plays the climbing motion twice as fast (skies_quick_rope_limit, _rate).
 * Confirmed: read from the code and the decompiled source; not traced in a run. Action
 *   states 11 to 13 are the rope's: the handler table player_action_handlers, read from the disc's
 *   main.dol (docs/game/moving-around.md).
 */
void player_rope_hold_step(PlayerRopeHoldStepRouteState *state) {
    s16 input;
    s32 replace_sound;
    s8 active;
    f32 elapsed;

    state->field_190 = skies_quick_rope_rate(1.0f); /* skies: --quick-ladders */
    player_object_draw_with_follower(state);

    switch (state->state_172) {
    case 0:
        rope_descent_distance = 0.0f;
        state->state_172 = 0x10;
        /* fall through */
    case 0x10:
        input = pad_record_table[0]->stick_x;
        if (input > 0x20) {
            state->rotation_y_048 += 0x2D8;
            state->field_114 = state->rotation_y_048;
        } else if (input < -0x20) {
            state->rotation_y_048 -= 0x2D8;
            state->field_114 = state->rotation_y_048;
        }

        input = pad_record_table[0]->stick_y;
        if (input > 10) {
            replace_sound = 1;
            if (move_sound_last_effect == 5 && move_sound_last_variant == 0x1D) {
                replace_sound = 0;
            }
            active = state->sound_active_1EC;
            if (active != 1 || replace_sound != 0) {
                if (active == 1 && replace_sound != 0 && active == 1) {
                    sound_request_stop_by_id(state->sound_handle_23C);
                    state->sound_active_1EC = 0;
                }
                state->sound_handle_23C = sound_effect_play(0x0F, 5, 0x1D);
                move_sound_last_effect = 5;
                move_sound_last_variant = 0x1D;
                state->sound_active_1EC = 1;
            }

            actor_note_selected_change(0x20, state);
            if (state->field_19C != 1) {
                break;
            }

            elapsed = 0.0f;
            while (elapsed <= skies_quick_rope_limit(1.0f, 0.1f)) { /* skies: --quick-ladders */
                state->position_y_03C -= 0.1f;
                collision_list_follow_actor(state, ((RouteDescriptor *)skies_host_address(state->descriptor_1BC)));
                if (state->state_170 == 0x0E) {
                    break;
                }
                elapsed += 0.1f;
            }
            rope_descent_distance -= elapsed;
            if (rope_descent_distance < -3.0f) {
                state->state_170 = 0x0D;
                state->state_172 = 0;
            }
        } else if (input < -0x40) {
            if (state->sound_active_1EC == 1) {
                sound_request_stop_by_id(state->sound_handle_23C);
                state->sound_active_1EC = 0;
            }
            state->state_170 = 0x0D;
            state->state_172 = 0;
        } else {
            if (state->sound_active_1EC == 1) {
                sound_request_stop_by_id(state->sound_handle_23C);
                state->sound_active_1EC = 0;
            }
            actor_note_selected_change(0x1E, state);
        }
        break;
    }
}

/* --- 0x80112E1C: action state: moving the other way on a rope --- */

/*
 * player_rope_descend_step: action state: moving the other way on a rope.
 *
 * Game: the pair of player_rope_hold_step for the opposite direction (motions 0x1C and 0x1F), counting the
 *   time moved in rope_move_distance and leaving or idling at its thresholds.
 * In: the player object.
 * Out: none.
 * Side effects: writes the player; may start a motion and a sound.
 *   With --quick-ladders, takes twice retail's 0.1 steps a frame, testing the rope's end after
 *   each, and plays the climbing motion twice as fast (skies_quick_rope_limit, _rate).
 * Confirmed: read from the code and the decompiled source; not traced in a run. Action
 *   states 11 to 13 are the rope's: the handler table player_action_handlers, read from the disc's
 *   main.dol (docs/game/moving-around.md).
 */
void player_rope_descend_step(PlayerRopeHoldStepRouteState *state) {
    s16 input;
    s32 replace_sound;
    s8 active;
    f32 elapsed;

    state->field_190 = skies_quick_rope_rate(1.0f); /* skies: --quick-ladders */
    player_object_draw_with_follower(state);

    switch (state->state_172) {
    case 0:
        rope_move_distance = 0.0f;
        state->state_172 = 0x10;
        /* fall through */
    case 0x10:
        input = pad_record_table[0]->stick_x;
        if (input > 0x20) {
            state->rotation_y_048 += 0x2D8;
            state->field_114 = state->rotation_y_048;
        } else if (input < -0x20) {
            state->rotation_y_048 -= 0x2D8;
            state->field_114 = state->rotation_y_048;
        }

        input = pad_record_table[0]->stick_y;
        if (input < -10) {
            replace_sound = 1;
            if (move_sound_last_effect == 5 && move_sound_last_variant == 0x1C) {
                replace_sound = 0;
            }
            active = state->sound_active_1EC;
            if (active != 1 || replace_sound != 0) {
                if (active == 1 && replace_sound != 0 && active == 1) {
                    sound_request_stop_by_id(state->sound_handle_23C);
                    state->sound_active_1EC = 0;
                }
                state->sound_handle_23C = sound_effect_play(0x0F, 5, 0x1C);
                move_sound_last_effect = 5;
                move_sound_last_variant = 0x1C;
                state->sound_active_1EC = 1;
            }

            actor_note_selected_change(0x1F, state);
            if (state->field_19C != 1) {
                break;
            }

            elapsed = 0.0f;
            while (elapsed <= skies_quick_rope_limit(0.3f, 0.1f)) { /* skies: --quick-ladders */
                state->position_y_03C += 0.1f;
                collision_list_follow_actor(state, ((RouteDescriptor *)skies_host_address(state->descriptor_1BC)));
                if (state->state_170 == 0x0E) {
                    break;
                }
                elapsed += 0.1f;
            }
            rope_move_distance += elapsed;
            if (rope_move_distance > 1.2f) {
                state->state_170 = 0x0D;
                state->state_172 = 0;
            }
        } else if (input > 0x40) {
            if (state->sound_active_1EC == 1) {
                sound_request_stop_by_id(state->sound_handle_23C);
                state->sound_active_1EC = 0;
            }
            state->state_170 = 0x0D;
            state->state_172 = 0;
        } else {
            if (state->sound_active_1EC == 1) {
                sound_request_stop_by_id(state->sound_handle_23C);
                state->sound_active_1EC = 0;
            }
            actor_note_selected_change(0x1E, state);
        }
        break;
    }
}

/* --- 0x80113084: action state: getting on or off a climb --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * player_climb_mount_step: action state: getting on or off a climb.
 *
 * Game: on entry compares the distances to the two ends of what is climbed, fills the spawn record
 *   and may spawn an effect at the angle; plays the motion with the pose held, applies its
 *   travel, and goes to the state for the kind climbed.
 * In: the player object.
 * Out: none.
 * Side effects: writes the player; may start a motion and a sound.
 *   With --quick-ladders, the getting-on motion (sub-state 0x10) plays every other frame
 *   (skies_quick_ladder_skip).
 * Confirmed: read from the code and the decompiled source; not traced in a run. Action
 *   state 10, getting on a rope: the handler table player_action_handlers, read from the disc's main.dol
 *   (docs/game/moving-around.md).
 */
void player_climb_mount_step(PlayerClimbMountStepRouteState *state) {
    f32 frame_before;
    u8 output[0x24];
    u8 effect_position[0x24];
    Vec3f delta;
    Vec3f destination;
    Vec3f spawn_position;
    u8 local[0x24];
    f32 distance;
    f32 limit;
    f32 scale;
    PlayerClimbMountStepRouteDescriptor *descriptor;

    state->timer_190 = 1.0f;
    if (state->state_172 == 0 || state->state_172 == 1) {
        player_object_draw_with_follower(state);
    } else {
        words_copy_block(local, &state->position_x_038, 0x24);
        words_copy_block(&state->position_x_038, &state->saved_position_104, 0x24);
        follower_place_beside_ship(state);
        follower_sample_offset(output, state, ((void *)skies_host_address(state->animation_E8)), state->frame_step_18C);
        frame_before = state->frame_step_18C;
        player_object_draw(state);
        if (state->state_172 == 0x10) {
            /* skies: --quick-ladders, the getting-on or -off motion (src/features/quickmove) */
            skies_quick_ladder_skip(state, frame_before);
        }
        player_climbing_flag = 1;
        words_copy_block(&state->position_x_038, local, 0x24);
    }

    switch (state->state_172) {
    case 0:
        state->field_1EC = 0;
        camera_set_enabled(0);
        delta.x = state->position_x_038 - ((Vec3f *)skies_host_address((*(PlayerClimbMountStepRouteDescriptor * *)&player_climb_volume)->position))->x;
        delta.y = 0.0f;
        delta.z = state->position_z_040 - ((Vec3f *)skies_host_address((*(PlayerClimbMountStepRouteDescriptor * *)&player_climb_volume)->position))->z;
        vector_normalise(&delta);
        destination.x = ((Vec3f *)skies_host_address((*(PlayerClimbMountStepRouteDescriptor * *)&player_climb_volume)->position))->x;
        destination.y = state->position_y_03C;
        destination.z = ((Vec3f *)skies_host_address((*(PlayerClimbMountStepRouteDescriptor * *)&player_climb_volume)->position))->z;
        distance = geometry_points_distance(&state->position_x_038, &destination);
        descriptor = (*(PlayerClimbMountStepRouteDescriptor * *)&player_climb_volume);
        scale = (descriptor->kind == 0x22) ? 4.0f : 12.0f;
        ((Vec3f *)effect_position)->x =
            ((Vec3f *)skies_host_address(descriptor->position))->x + delta.x * scale;
        ((Vec3f *)effect_position)->y = state->position_y_03C;
        ((Vec3f *)effect_position)->z =
            ((Vec3f *)skies_host_address(descriptor->position))->z + delta.z * scale;
        limit = geometry_points_distance(effect_position, &destination);
        climb_mount_path_follow.x = ((Vec3f *)effect_position)->x;
        climb_mount_path_follow.z = state->position_y_03C;
        climb_mount_path_follow.target_x = ((Vec3f *)effect_position)->z;
        climb_mount_path_follow.scale = 0.7f;
        climb_mount_path_follow.kind = 2;
        climb_mount_path_follow.mask = 0x7FFFFFFF;
        climb_mount_path_follow.height = 1.0f;
        climb_mount_path_follow.id = *(u16 *)((u8 *)((void *)skies_host_address(state->route_1B8)) + 0x2A);
        climb_mount_path_follow.mode = 1;
        script_object_queue_path_follow(0xFFFF, 1, &climb_mount_path_follow);
        if (limit >= distance) {
            spawn_position.x = 0.0f;
            spawn_position.y =
                90.0f - 0.005493164f *
                (f32)camera_yaw_between_points(((Vec3f *)skies_host_address((*(PlayerClimbMountStepRouteDescriptor * *)&player_climb_volume)->position)),
                                 (Vec3f *)effect_position);
            spawn_position.z = 0.0f;
            script_object_queue_tag0a(0xFFFF, &spawn_position, 5, 2, 0x7FFFFFFF, 200);
        }
        script_task_queue_tag0d(0xFFFF);
        state->state_172 = 1;
        break;
    case 1:
        state->saved_position_104.x = state->position_x_038;
        state->saved_position_104.y = state->position_y_03C;
        state->saved_position_104.z = state->position_z_040;
        ((s32 *)&state->saved_position_104)[3] = state->rotation_x_044;
        ((s32 *)&state->saved_position_104)[4] = state->rotation_y_048;
        ((s32 *)&state->saved_position_104)[5] = state->rotation_z_04C;
        if ((*(PlayerClimbMountStepRouteDescriptor * *)&player_climb_volume)->kind == 0x22) {
            actor_note_selected_change(36, state);
        } else {
            actor_note_selected_change(33, state);
        }
        state->state_172 = 5;
        break;
    case 5:
        if (state->complete_19C == 1) {
            state->state_172 = 0x10;
        }
        break;
    case 0x10:
        state->position_x_038 = state->saved_position_104.x + *(f32 *)(output + 0x0);
        state->position_y_03C = state->saved_position_104.y + *(f32 *)(output + 0x4);
        state->position_z_040 = state->saved_position_104.z + *(f32 *)(output + 0x8);
        state->rotation_x_044 = ((s32 *)&state->saved_position_104)[3] + *(s32 *)(output + 0xC);
        state->rotation_y_048 = ((s32 *)&state->saved_position_104)[4] + *(s32 *)(output + 0x10);
        state->rotation_z_04C = ((s32 *)&state->saved_position_104)[5] + *(s32 *)(output + 0x14);
        if (state->active_198 == 1) {
            actor_note_selected_change(30, state);
            state->frame_step_18C = state->timer_190;
            state->complete_19C = 1;
            if ((*(PlayerClimbMountStepRouteDescriptor * *)&player_climb_volume)->kind == 0x22) {
                state->state_170 = 11;
            } else {
                state->state_170 = 12;
            }
            state->state_172 = 0;
            state->saved_position_104.x = state->position_x_038;
            state->saved_position_104.y = state->position_y_03C;
            state->saved_position_104.z = state->position_z_040;
            ((s32 *)&state->saved_position_104)[3] = state->rotation_x_044;
            ((s32 *)&state->saved_position_104)[4] = state->rotation_y_048;
            ((s32 *)&state->saved_position_104)[5] = state->rotation_z_04C;
            delta.x = ((Vec3f *)skies_host_address((*(PlayerClimbMountStepRouteDescriptor * *)&player_climb_volume)->position))->x - state->position_x_038;
            delta.y = 0.0f;
            delta.z = ((Vec3f *)skies_host_address((*(PlayerClimbMountStepRouteDescriptor * *)&player_climb_volume)->position))->z - state->position_z_040;
            state->velocity_0B4.z = -vector_normalise(&delta);
            state->velocity_0B4.x = 0.0f;
            state->velocity_0B4.y = 0.0f;
            state->rotation_0C0 = 0;
            state->rotation_0C4 = 0;
            state->rotation_0C8 = 0;
            state->state_16C = 1;
            state->position_x_038 = ((Vec3f *)skies_host_address((*(PlayerClimbMountStepRouteDescriptor * *)&player_climb_volume)->position))->x;
            state->position_z_040 = ((Vec3f *)skies_host_address((*(PlayerClimbMountStepRouteDescriptor * *)&player_climb_volume)->position))->z;
            state->saved_position_104.x = state->position_x_038;
            state->saved_position_104.y = state->position_y_03C;
            state->saved_position_104.z = state->position_z_040;
            ((s32 *)&state->saved_position_104)[3] = state->rotation_x_044;
            ((s32 *)&state->saved_position_104)[4] = state->rotation_y_048;
            ((s32 *)&state->saved_position_104)[5] = state->rotation_z_04C;
        }
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8011356C: action state: waiting on a ladder --- */

/*
 * player_ladder_wait_step: action state: waiting on a ladder.
 *
 * Game: holds still; stick up starts motion 0x1C, down 0x1B, each with a sound, and goes to state
 *   7.
 * In: the player object.
 * Out: none.
 * Side effects: writes the player; may start a motion and a sound.
 * Confirmed: read from the code and the decompiled source; not traced in a run; which
 *   action state runs it is inferred from the states it sets, since the handler table
 *   (player_action_handlers) is retail data
 */
void player_ladder_wait_step(void *state) {
    s16 value;
    u8 *bytes;

    bytes = (u8 *)state;
    *(f32 *)(bytes + 0x190) = 1.0f;
    player_object_draw_with_follower(state);
    if (ladder_wait_ignore_stick == 0) {
        value = pad_record_table[0]->stick_y;
        if (value > 0) {
            actor_note_selected_change(0x1c, state);
            sound_effect_play(0xf, 5, 0x1b);
            *(u16 *)(bytes + 0x170) = 7;
            *(u16 *)(bytes + 0x172) = 0;
        } else if (value < 0) {
            actor_note_selected_change(0x1b, state);
            sound_effect_play(0xf, 5, 0x1b);
            *(u16 *)(bytes + 0x170) = 7;
            *(u16 *)(bytes + 0x172) = 0;
        }
    }
    ladder_wait_ignore_stick = 0;
}

/* --- 0x80113630: player ship take-off --- */

#define SLOT(bytes, offset) (*(GuestPtr *)((bytes) + (offset)))

#define DOCK_CLOCK(bytes) \
    ((PlayerShipTurnOntoDockClock *)HOST(((PlayerShipTurnOntoDockClockHolder *)HOST( \
        ((PlayerShipTurnOntoDockOwner *)HOST(((OwnerHolder *)HOST(SLOT(bytes, 0x1C4)))->link_10->owner_04))->holder_1C8))->clock_10))

/*
 * Departure from the decomp: the
 * actors (this one, read through raw offsets, and the dock actor its query holder's
 * link names) keep their retail layout, so the +0xE8/+0xF0 animation, +0x1B8
 * collision, +0x1C4 query holder and +0x1C8 field record slots are guest addresses
 * (guest.h): the raw pointer reads become HOST() of the 4-byte slot and the +0xF0 copy
 * of +0xE8 copies the word. The records keep their retail layout (model_data.h):
 * parameter list +0x10 and chunk list +0x1C are guest addresses, so chunk
 * `10 + index` is stored into +0xE8 as it is. The query holder's +0x10 link keeps the
 * decomp's view. The link is a collision volume list (collision_list_from_tree), which keeps its
 * retail layout (collision_list_touch_notify): its +0x04 owner actor is a guest address, read through
 * HOST(); the decomp's pointer read eight bytes at host +0x08 (the list's id and flags).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Samples the motion's offset from the base pose. State 0: when the motion ends,
 * rebases and switches to the dock's take-off motion (chunk 10 + the stop's index),
 * keeping the previous one at +0xF0; state 1 waits; state 0x10 applies the offset and,
 * when it ends, plays the idle motion; state 0x20 waits until the ground under the
 * ship matches the dock's parameter word 9, then returns to state 1/0.
 */

/* A guest-address slot of the actor at retail offset `offset`. */
/* The parameter list ("clock") of the record of the dock actor the query holder's link names. */

/*
 * player_ship_take_off: getting off a ladder (the name is from before the handler table was read).
 *
 * Game: action state 6 of the player (player_action_handlers, read from the disc's main.dol): Vyse getting
 *   off a ladder. Sub-state 0 lets the rung in hand finish, then switches to the getting-off
 *   motion of the ladder's end (chunk 10 + the stop's index); 0x10 plays it, then the idle motion;
 *   0x20 waits for the ground (docs/game/moving-around.md).
 * In: state (the actor, read through raw offsets; query holder +0x1C4 links the ladder).
 * Out: nothing.
 * Side effects: switches to the getting-off motion (the previous kept at +0xF0), then the idle
 *   motion, and returns to state 1/0 once the ground matches the ladder's parameter word 9. With
 *   --quick-ladders, sub-states 0 and 0x10 play every other frame of their motion
 *   (skies_quick_ladder_skip).
 * Confirmed: crashed at address 0x10 as Vyse steps off a ladder (it read the list's id as its
 *   owner at host +0x08); fixed in PR #41 (the development notes "The dock crash").
 *   State 6 from --trace-action on the opening route: on Alfonso's ship (frame 25199) and the
 *   Little Jack (33839) it follows the last rung and leaves Vyse at the ladder's end, at the same
 *   pose with --quick-ladders (docs/quick-move.md).
 */
void player_ship_take_off(void *state) {
    u8 *bytes;
    f32 frame_before;
    u8 output[0x24];
    u8 saved[0x24];

    bytes = (u8 *)state;
    *(f32 *)(bytes + 0x190) = 1.0f;

    words_copy_block(saved, bytes + 0x38, 0x24);
    words_copy_block(bytes + 0x38, bytes + 0x104, 0x24);
    follower_place_beside_ship(state);
    follower_sample_offset(output, state, HOST(SLOT(bytes, 0xE8)), *(f32 *)(bytes + 0x18C));
    frame_before = *(f32 *)(bytes + 0x18C);
    player_object_draw(state);
    if (*(u16 *)(bytes + 0x172) == 0 || *(u16 *)(bytes + 0x172) == 0x10) {
        /* skies: --quick-ladders, the last rung and the getting-off motion (src/features/quickmove) */
        skies_quick_ladder_skip(state, frame_before);
    }
    player_climbing_flag = 1;
    words_copy_block(bytes + 0x38, saved, 0x24);

    switch (*(u16 *)(bytes + 0x172)) {
    case 0:
        if (*(s32 *)(bytes + 0x198) == 1) {
            RouteList *list;

            *(f32 *)(bytes + 0x38) = *(f32 *)(bytes + 0x104) + *(f32 *)(output + 0x00);
            *(f32 *)(bytes + 0x3C) = *(f32 *)(bytes + 0x108) + *(f32 *)(output + 0x04);
            *(f32 *)(bytes + 0x40) = *(f32 *)(bytes + 0x10C) + *(f32 *)(output + 0x08);
            *(s32 *)(bytes + 0x44) = *(s32 *)(bytes + 0x110) + *(s32 *)(output + 0x0C);
            *(s32 *)(bytes + 0x48) = *(s32 *)(bytes + 0x114) + *(s32 *)(output + 0x10);
            *(s32 *)(bytes + 0x4C) = *(s32 *)(bytes + 0x118) + *(s32 *)(output + 0x14);
            *(f32 *)(bytes + 0x104) = *(f32 *)(bytes + 0x38);
            *(f32 *)(bytes + 0x108) = *(f32 *)(bytes + 0x3C);
            *(f32 *)(bytes + 0x10C) = *(f32 *)(bytes + 0x40);
            *(s32 *)(bytes + 0x110) = *(s32 *)(bytes + 0x44);
            *(s32 *)(bytes + 0x114) = *(s32 *)(bytes + 0x48);
            *(s32 *)(bytes + 0x118) = *(s32 *)(bytes + 0x4C);
            *(f32 *)(bytes + 0x1A0) = *(f32 *)(bytes + 0x18C);
            *(f32 *)(bytes + 0x18C) = 0.0f;
            *(f32 *)(bytes + 0x1A4) = 0.0f;
            *(s32 *)(bytes + 0x198) = 0;
            *(s32 *)(bytes + 0x19C) = 1;
            SLOT(bytes, 0xF0) = SLOT(bytes, 0xE8);
            list = (RouteList *)HOST(((PlayerShipTurnOntoDockContext *)HOST(SLOT(bytes, 0x1C8)))->list_1C);
            SLOT(bytes, 0xE8) = list->count_00 > (*(ClimbEndVolume * *)&climb_end_volume)->index + 10
                                           ? list->animations_2C[(s32)(*(ClimbEndVolume * *)&climb_end_volume)->index]
                                           : 0;
            *(u16 *)(bytes + 0x172) = 0x10;
        }
        break;

    case 1:
        if (*(s32 *)(bytes + 0x19C) == 1) {
            *(u16 *)(bytes + 0x172) = 0x10;
        }
        break;

    case 0x10:
        *(f32 *)(bytes + 0x38) = *(f32 *)(bytes + 0x104) + *(f32 *)(output + 0x00);
        *(f32 *)(bytes + 0x3C) = *(f32 *)(bytes + 0x108) + *(f32 *)(output + 0x04);
        *(f32 *)(bytes + 0x40) = *(f32 *)(bytes + 0x10C) + *(f32 *)(output + 0x08);
        *(s32 *)(bytes + 0x44) = *(s32 *)(bytes + 0x110) + *(s32 *)(output + 0x0C);
        *(s32 *)(bytes + 0x48) = *(s32 *)(bytes + 0x114) + *(s32 *)(output + 0x10);
        *(s32 *)(bytes + 0x4C) = *(s32 *)(bytes + 0x118) + *(s32 *)(output + 0x14);
        if (*(s32 *)(bytes + 0x198) != 1) {
            break;
        }
        actor_note_selected_change(1, state);
        *(s32 *)(bytes + 0x19C) = 1;
        *(f32 *)(bytes + 0x104) = *(f32 *)(bytes + 0x38);
        *(f32 *)(bytes + 0x108) = *(f32 *)(bytes + 0x3C);
        *(f32 *)(bytes + 0x10C) = *(f32 *)(bytes + 0x40);
        *(s32 *)(bytes + 0x110) = *(s32 *)(bytes + 0x44);
        *(s32 *)(bytes + 0x114) = *(s32 *)(bytes + 0x48);
        *(s32 *)(bytes + 0x118) = *(s32 *)(bytes + 0x4C);
        *(s32 *)(bytes + 0x44) = 0;
        *(s32 *)(bytes + 0x4C) = 0;
        *(u16 *)(bytes + 0x172) = 0x20;
        /* Falls through into the placement state. */

    case 0x20: {
        s32 value;

        if (DOCK_CLOCK(bytes)->frame_00 > 8) {
            value = DOCK_CLOCK(bytes)->value_24;
        } else {
            value = 0;
        }
        if (ground_floor_named_mesh(bytes + 0x38, HOST(SLOT(bytes, 0x1B8)), 0xFFFF, value) == 1) {
            *(u16 *)(bytes + 0x170) = 1;
            *(u16 *)(bytes + 0x172) = 0;
        }
        camera_set_enabled(1);
        break;
    }
    }
}

/* --- 0x80113934: climbing a ladder --- */

/*
 * Departure from the decomp: the actor (a
 * 0x270-byte payload) keeps its retail layout, so its +0xE8 animation slot is a guest
 * address (guest.h), read through HOST(); the decomp's `void *` read eight bytes
 * there, the guest address and the slot after it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Samples the motion's offset from the saved base pose and adds it to the base. When
 * the motion ends, rebases and, by the stick (pad_record_table[0] +0x16), climbs on with
 * event 0x1B or 0x1C and sound 0x1B, or stops with event 0x1D (motion state 8).
 */

/*
 * player_ladder_climb: player climbing a ladder (the next rung).
 *
 * Game: Vyse climbing a ladder, rung by rung.
 * In: state (the actor; animation +0xE8); the stick pad_record_table[0] +0x16.
 * Out: nothing.
 * Side effects: applies the motion's offset; when it ends, climbs on (event 0x1B or 0x1C, sound
 *   0x1B) or stops (event 0x1D, motion state 8).
 *   With --quick-ladders, plays every other frame of the rung's motion, never past its last
 *   sampled frame (skies_quick_ladder_skip), so each rung moves as far as retail's.
 * Confirmed: the twin of player_ladder_hold's ladder crash (Alfonso's ship, ~frame 24895), fixed with it
 *   in PR #41. Action state 7 (player_action_handlers from the disc);
 *   --trace-action on the opening route: Alfonso's ship's rungs end 8 units apart, 23 frames
 *   each (12 with --quick-ladders, at the same heights), as do the Little Jack's.
 */
void player_ladder_climb(void *state) {
    u8 *bytes;
    f32 frame_before;
    u8 output[0x24];
    u8 local[0x24];
    s16 value;

    bytes = (u8 *)state;
    *(f32 *)(bytes + 0x190) = ladder_motion_rate;
    words_copy_block(local, bytes + 0x38, 0x24);
    words_copy_block(bytes + 0x38, bytes + 0x104, 0x24);
    follower_place_beside_ship(state);
    follower_sample_offset(output, state, HOST(*(GuestPtr *)(bytes + 0xE8)), *(f32 *)(bytes + 0x18C));
    frame_before = *(f32 *)(bytes + 0x18C);
    player_object_draw(state);
    skies_quick_ladder_skip(state, frame_before); /* skies: --quick-ladders (src/features/quickmove) */
    player_climbing_flag = 1;
    words_copy_block(bytes + 0x38, local, 0x24);

    *(f32 *)(output + 0x0) = 0.0f;
    *(f32 *)(output + 0x8) = 0.0f;
    *(f32 *)(bytes + 0x38) = *(f32 *)(bytes + 0x104) + *(f32 *)(output + 0x0);
    *(f32 *)(bytes + 0x3C) = *(f32 *)(bytes + 0x108) + *(f32 *)(output + 0x4);
    *(f32 *)(bytes + 0x40) = *(f32 *)(bytes + 0x10C) + *(f32 *)(output + 0x8);
    *(s32 *)(bytes + 0x44) = *(s32 *)(bytes + 0x110) + *(s32 *)(output + 0xC);
    *(s32 *)(bytes + 0x48) = *(s32 *)(bytes + 0x114) + *(s32 *)(output + 0x10);
    *(s32 *)(bytes + 0x4C) = *(s32 *)(bytes + 0x118) + *(s32 *)(output + 0x14);

    if (*(s32 *)(bytes + 0x198) == 1) {
        *(f32 *)(bytes + 0x104) = *(f32 *)(bytes + 0x38);
        *(f32 *)(bytes + 0x108) = *(f32 *)(bytes + 0x3C);
        *(f32 *)(bytes + 0x10C) = *(f32 *)(bytes + 0x40);
        *(s32 *)(bytes + 0x110) = *(s32 *)(bytes + 0x44);
        *(s32 *)(bytes + 0x114) = *(s32 *)(bytes + 0x48);
        *(s32 *)(bytes + 0x118) = *(s32 *)(bytes + 0x4C);
        value = pad_record_table[0]->stick_y;
        if (value <= -10) {
            actor_note_selected_change(0x1B, state);
            sound_effect_play(0xF, 5, 0x1B);
            *(f32 *)(bytes + 0x18C) = ladder_motion_rate;
        } else if (value >= 10) {
            actor_note_selected_change(0x1C, state);
            sound_effect_play(0xF, 5, 0x1B);
            *(f32 *)(bytes + 0x18C) = ladder_motion_rate;
        } else {
            actor_note_selected_change(0x1D, state);
            *(u16 *)(bytes + 0x170) = 8;
            *(u16 *)(bytes + 0x172) = 0;
        }
    }
}

/* --- 0x80113AF0: on a ladder --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its +0xE8 animation slot
 * is a guest address (guest.h), read through HOST(); the decomp's `void *` read eight
 * bytes there, the guest address and the slot after it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Samples the motion's offset from the saved base pose and adds it to the base. State
 * 0 picks state 1 or 2 by the current stop's kind (player_climb_volume +0x12, 0x0E or not).
 * States 1 and 2 read the stick (pad_record_table[0] +0x16): one way raises event 0x1B
 * (state 1) or 0x1C (state 2) with sound 0x1B and waits in state 0x10; the other way,
 * past 0x40, leaves the ladder (motion state 8). State 0x10 waits for the motion to
 * end, rebases, and by the stick climbs on (motion state 7) or stops (event 0x1D).
 */

/*
 * player_ladder_hold: player on a ladder, waiting for the stick.
 *
 * Game: Vyse on a ladder (first seen mounting the ladder on Alfonso's ship).
 * In: state (the actor; animation +0xE8); the current stop's kind player_climb_volume +0x12; the stick
 *   pad_record_table[0] +0x16.
 * Out: nothing.
 * Side effects: picks state 1 or 2 by the stop's kind; one stick direction raises event 0x1B/0x1C
 *   with sound 0x1B, the other (past 0x40) leaves the ladder (motion state 8).
 *   With --quick-ladders, state 0x10 plays every other frame of its motion (skies_quick_ladder_skip).
 * Confirmed: crashed at ~24895 of opening-antonio.txt reading +0xE8 as an 8-byte pointer; fixed
 *   in PR #41, ASan run clean to 28400. Action state 9, right
 *   after getting on (player_action_handlers from the disc; --trace-action, frame 24896 of the opening).
 */
void player_ladder_hold(void *state) {
    u8 *bytes;
    f32 frame_before;
    u8 output[0x24];
    u8 local[0x24];
    s16 value;
    s32 state_value;

    bytes = (u8 *)state;
    *(f32 *)(bytes + 0x190) = ladder_motion_rate;
    words_copy_block(local, bytes + 0x38, 0x24);
    words_copy_block(bytes + 0x38, bytes + 0x104, 0x24);
    follower_place_beside_ship(state);
    follower_sample_offset(output, state, HOST(*(GuestPtr *)(bytes + 0xE8)), *(f32 *)(bytes + 0x18C));
    frame_before = *(f32 *)(bytes + 0x18C);
    player_object_draw(state);
    if (*(u16 *)(bytes + 0x172) == 0x10) {
        /* skies: --quick-ladders, only while a rung's motion plays (src/features/quickmove) */
        skies_quick_ladder_skip(state, frame_before);
    }
    player_climbing_flag = 1;
    words_copy_block(bytes + 0x38, local, 0x24);

    *(f32 *)(output + 0x0) = 0.0f;
    *(f32 *)(output + 0x8) = 0.0f;
    *(f32 *)(bytes + 0x38) = *(f32 *)(bytes + 0x104) + *(f32 *)(output + 0x0);
    *(f32 *)(bytes + 0x3C) = *(f32 *)(bytes + 0x108) + *(f32 *)(output + 0x4);
    *(f32 *)(bytes + 0x40) = *(f32 *)(bytes + 0x10C) + *(f32 *)(output + 0x8);
    *(s32 *)(bytes + 0x44) = *(s32 *)(bytes + 0x110) + *(s32 *)(output + 0xC);
    *(s32 *)(bytes + 0x48) = *(s32 *)(bytes + 0x114) + *(s32 *)(output + 0x10);
    *(s32 *)(bytes + 0x4C) = *(s32 *)(bytes + 0x118) + *(s32 *)(output + 0x14);

    state_value = *(u16 *)(bytes + 0x172);
    if (state_value == 2) {
        goto state_2;
    }
    if (state_value >= 2) {
        goto state_high;
    }
    if (state_value == 0) {
        goto state_0;
    }
    if (state_value >= 0) {
        goto state_1;
    }
    goto done;

state_high:
    if (state_value == 0x10) {
        goto state_10;
    }
    goto done;

state_0:
        if (*(u16 *)((u8 *)(*(void * *)&player_climb_volume) + 0x12) == 0x0E) {
            *(u16 *)(bytes + 0x172) = 1;
        } else {
            *(u16 *)(bytes + 0x172) = 2;
        }
    goto done;

state_1:
    value = pad_record_table[0]->stick_y;
    if (value < 0) {
        actor_note_selected_change(0x1B, state);
        sound_effect_play(0xF, 5, 0x1B);
        *(u16 *)(bytes + 0x172) = 0x10;
        goto done;
    }
    if (value <= 0x40) {
        goto done;
    }
    ladder_wait_ignore_stick = 1;
    *(s32 *)(((u8 *)&event_flag_bits) + 0x88) &= ~1;
    *(s32 *)(bytes + 0x198) = 1;
    *(s32 *)(bytes + 0x19C) = 0;
    *(s32 *)(bytes + 0x19C) = 1;
    *(u16 *)(bytes + 0x170) = 8;
    *(u16 *)(bytes + 0x172) = 0;
    goto done;

state_2:
    value = pad_record_table[0]->stick_y;
    if (value > 0) {
        actor_note_selected_change(0x1C, state);
        sound_effect_play(0xF, 5, 0x1B);
        *(u16 *)(bytes + 0x172) = 0x10;
    goto done;

}
    if (value >= -0x40) {
        goto done;
    }
    ladder_wait_ignore_stick = 1;
    *(s32 *)(((u8 *)&event_flag_bits) + 0x88) &= ~1;
    *(s32 *)(bytes + 0x198) = 1;
    *(s32 *)(bytes + 0x19C) = 0;
    *(s32 *)(bytes + 0x19C) = 1;
    *(u16 *)(bytes + 0x170) = 8;
    *(u16 *)(bytes + 0x172) = 0;
    goto done;

state_10:
    if (*(s32 *)(bytes + 0x198) != 1) {
        goto done;
    }
        *(f32 *)(bytes + 0x104) = *(f32 *)(bytes + 0x38);
        *(f32 *)(bytes + 0x108) = *(f32 *)(bytes + 0x3C);
        *(f32 *)(bytes + 0x10C) = *(f32 *)(bytes + 0x40);
        *(s32 *)(bytes + 0x110) = *(s32 *)(bytes + 0x44);
        *(s32 *)(bytes + 0x114) = *(s32 *)(bytes + 0x48);
        *(s32 *)(bytes + 0x118) = *(s32 *)(bytes + 0x4C);
        value = pad_record_table[0]->stick_y;
        if (value == 0) {
            actor_note_selected_change(0x1D, state);
            *(u16 *)(bytes + 0x170) = 8;
            *(u16 *)(bytes + 0x172) = 0;
        } else if (value > 0) {
            sound_effect_play(0xF, 5, 0x1B);
            actor_note_selected_change(0x1C, state);
            *(f32 *)(bytes + 0x18C) = ladder_motion_rate;
            *(u16 *)(bytes + 0x170) = 7;
            *(u16 *)(bytes + 0x172) = 0;
        } else {
            sound_effect_play(0xF, 5, 0x1B);
            actor_note_selected_change(0x1B, state);
            *(f32 *)(bytes + 0x18C) = ladder_motion_rate;
            *(u16 *)(bytes + 0x170) = 7;
            *(u16 *)(bytes + 0x172) = 0;
        }
done:
    ;
}

/* --- 0x80113E28: player ship docking at a stop --- */

/*
 * Departure from the decomp: the
 * current stop (player_climb_volume) is a collision volume list (collision_list_from_tree), which keeps
 * its retail layout (collision_list_update_world, collision_list_new_box), so its position and rotation words
 * (+0x18, +0x20) are guest addresses (guest.h), read through HOST(). The actor (a
 * 0x270-byte payload) keeps its retail layout, so its +0xE8 animation and +0x1B8
 * collision slots are guest addresses too, read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Clears +0x190 and samples the ship's motion from the base pose (follower_sample_offset)
 * unless it is in state 0 or 1 (which run player_object_draw_with_follower). State 0 moves the ship onto
 * the stop's position through the script mover (script_object_queue_path_follow, carrying the
 * collision's id), turns it to the stop's yaw (script_object_queue_tag0a) and moves to state 1;
 * state 1 plays the stop's motion (kind + 7), rebases and moves to 5; state 5 waits
 * for it (0x10); state 0x10 applies the sampled offset and, when the motion ends,
 * plays motion 0x1D and returns to state 0 with motion state 9.
 */

/*
 * player_ship_dock_at_stop: getting on a ladder (the name is from before the handler table was read).
 *
 * Game: action state 5 of the player (player_action_handlers, read from the disc's main.dol): Vyse getting
 *   on a ladder. The script mover walks him to the ladder's foot or top and turns him to it
 *   (states 0 and 1), then the getting-on motion plays (0x10) and the ladder's first rung
 *   follows (action state 9) (docs/game/moving-around.md).
 * In: state (the player actor); the current ladder volume player_climb_volume.
 * Out: nothing.
 * Side effects: queues the script mover's walk and turn; plays the stop's motion and then motion
 *   0x1D; sets motion state 9. With --quick-ladders, state 0x10 plays every other frame of the
 *   getting-on motion (skies_quick_ladder_skip).
 * Confirmed: --trace-action on the opening route: state 5 at frames 24855 (Alfonso's ship) and
 *   33635 (the Little Jack), then state 9; with --quick-ladders the getting-on motion takes 12
 *   frames instead of 23 and ends at the same pose.
 */
void player_ship_dock_at_stop(void *state) {
    u8 *bytes;
    f32 frame_before;
    u8 output[0x24];
    SpawnRecord record;
    u8 saved[0x24];
    Vec3f effect;
    f32 scale;
    u16 mode;

    bytes = (u8 *)state;
    *(f32 *)(bytes + 0x190) = 1.0f;
    ladder_wait_ignore_stick = 0;

    mode = *(u16 *)(bytes + 0x172);
    if (mode == 0 || mode == 1) {
        player_object_draw_with_follower(state);
    } else {
        words_copy_block(saved, bytes + 0x38, 0x24);
        words_copy_block(bytes + 0x38, bytes + 0x104, 0x24);
        follower_place_beside_ship(state);
        follower_sample_offset(output, state, HOST(*(GuestPtr *)(bytes + 0xE8)),
                    *(f32 *)(bytes + 0x18C));
        frame_before = *(f32 *)(bytes + 0x18C);
        player_object_draw(state);
        if (mode == 0x10) {
            /* skies: --quick-ladders, the getting-on motion (src/features/quickmove) */
            skies_quick_ladder_skip(state, frame_before);
        }
        player_climbing_flag = 1;
        words_copy_block(bytes + 0x38, saved, 0x24);
    }

    mode = *(u16 *)(bytes + 0x172);
    switch (mode) {
    case 0:
        camera_set_enabled(0);
        record.position.x = ((Vec3f *)HOST((*(PlayerShipDockAtStopRouteDescriptor * *)&player_climb_volume)->position_18))->x;
        record.position.y = *(f32 *)(bytes + 0x3C);
        record.position.z = ((Vec3f *)HOST((*(PlayerShipDockAtStopRouteDescriptor * *)&player_climb_volume)->position_18))->z;
        record.field_18 = 0.7f;
        record.field_1C = 2;
        record.field_20 = 0x7FFFFFFF;
        record.field_24 = 1.0f;
        record.field_28 = ((RouteChild *)HOST(*(GuestPtr *)(bytes + 0x1B8)))->identifier_2A;
        record.field_2C = 1;
        script_object_queue_path_follow(0xFFFF, 1, &record);

        scale = 0.005493164f;
        effect.x = 0.0f;
        {
            u32 raw_value;
            raw_value = *(u32 *)((u8 *)HOST((*(PlayerShipDockAtStopRouteDescriptor * *)&player_climb_volume)->source_20) + 4);
            effect.y = scale * (f32)(s32)(raw_value & 0xFFFF);
        }
        effect.z = 0.0f;
        script_object_queue_tag0a(0xFFFF, &effect, 0, 2, 0x7FFFFFFF, 0xC8);
        script_task_queue_tag0d(0xFFFF);
        *(u16 *)(bytes + 0x172) = 1;
        break;

    case 1:
        actor_note_selected_change((*(PlayerShipDockAtStopRouteDescriptor * *)&player_climb_volume)->type_12 + 7, state);
        *(f32 *)(bytes + 0x104) = *(f32 *)(bytes + 0x38);
        *(f32 *)(bytes + 0x108) = *(f32 *)(bytes + 0x3C);
        *(f32 *)(bytes + 0x10C) = *(f32 *)(bytes + 0x40);
        *(s32 *)(bytes + 0x110) = *(s32 *)(bytes + 0x44);
        *(s32 *)(bytes + 0x114) = *(s32 *)(bytes + 0x48);
        *(s32 *)(bytes + 0x118) = *(s32 *)(bytes + 0x4C);
        *(u16 *)(bytes + 0x172) = 5;
        break;

    case 5:
        if (*(s32 *)(bytes + 0x19C) == 1) {
            *(u16 *)(bytes + 0x172) = 0x10;
        }
        break;

    case 0x10:
        *(f32 *)(bytes + 0x38) = *(f32 *)(bytes + 0x104) + *(f32 *)(output + 0x00);
        *(f32 *)(bytes + 0x3C) = *(f32 *)(bytes + 0x108) + *(f32 *)(output + 0x04);
        *(f32 *)(bytes + 0x40) = *(f32 *)(bytes + 0x10C) + *(f32 *)(output + 0x08);
        *(s32 *)(bytes + 0x44) = *(s32 *)(bytes + 0x110) + *(s32 *)(output + 0x0C);
        *(s32 *)(bytes + 0x48) = *(s32 *)(bytes + 0x114) + *(s32 *)(output + 0x10);
        *(s32 *)(bytes + 0x4C) = *(s32 *)(bytes + 0x118) + *(s32 *)(output + 0x14);
        if (*(s32 *)(bytes + 0x198) == 1) {
            actor_note_selected_change(0x1D, state);
            *(f32 *)(bytes + 0x18C) = *(f32 *)(bytes + 0x190);
            *(s32 *)(bytes + 0x19C) = 1;
            *(u16 *)(bytes + 0x170) = 9;
            *(u16 *)(bytes + 0x172) = 0;
            *(f32 *)(bytes + 0x104) = *(f32 *)(bytes + 0x38);
            *(f32 *)(bytes + 0x108) = *(f32 *)(bytes + 0x3C);
            *(f32 *)(bytes + 0x10C) = *(f32 *)(bytes + 0x40);
            *(s32 *)(bytes + 0x110) = *(s32 *)(bytes + 0x44);
            *(s32 *)(bytes + 0x114) = *(s32 *)(bytes + 0x48);
            *(s32 *)(bytes + 0x118) = *(s32 *)(bytes + 0x4C);
        }
        break;
    }
}
