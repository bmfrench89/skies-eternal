/*
 * route_actor_moves: route actors: probing a direction, choosing the next move, idling.
 */

#include "guest.h"
#include "vec3f.h"
#include "field_actor.h"

typedef signed short s16;

typedef signed int s32;
typedef float f32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef double f64;

typedef struct RouteActorBeginHeightMoveObject {
    char pad_00[0x44];
    s32 x_44;
    s32 y_48;
    s32 z_4C;
    char pad_50[0x0C];
    f32 scale_5C;
    f32 scale_60;
    f32 scale_64;
    s32 step_68;
    s32 step_6C;
    s32 step_70;
    char pad_74[0x9C];
    s32 target_x_110;
    s32 target_y_114;
    s32 target_z_118;
    char pad_11C[0x74];
    f32 speed_190;
} RouteActorBeginHeightMoveObject;

typedef struct CollisionState {
    u32 words[9];
    u16 flags;
    u8 tail[0xE];
} CollisionState;

typedef struct RouteResource {
    u8 pad_00[0x18];
    GuestPtr position_18;
    u8 pad_1C[4];
    GuestPtr rotation_20;
} RouteResource;

typedef struct RouteOwner {
    u8 pad_000[0x38];
    Vec3f position_38;
    u8 pad_044[0x174];
    GuestPtr collision_1B8;
    GuestPtr resource_1BC;
} RouteOwner;

typedef struct CollisionGuard {
    CollisionState *collision;
    s32 ok;
} CollisionGuard;

typedef struct Angles {
    int x, y, z;
} Angles;

typedef struct Parameters {
    u8 pad_00[0x28];
    int kind;
    u32 scale;
} Parameters;

typedef struct Controller {
    u8 pad_00[0x10];
    unsigned int parameters /* guest address: Parameters * */;
    u8 pad_14[0x30];
    Vec3f position;
} Controller;

typedef struct Offsets {
    Vec3f first[4];
    Vec3f second[4];
} Offsets;

typedef struct WanderingActorMachineAnimList {
    s32 count;
    GuestPtr entries[1];
} WanderingActorMachineAnimList;

typedef struct WanderingActorMachineState {
    u8 pad_00[0x28];
    s32 mode_28;
    u8 pad_2C[0x0C];
    u32 busy_38;
} WanderingActorMachineState;

typedef struct WanderingActorMachineController {
    u8 pad_00[0x10];
    GuestPtr state_10;
    u8 pad_14[0x08];
    GuestPtr anims_1C;
    u8 pad_20[0x24];
    Vec3f point_44;
} WanderingActorMachineController;

typedef struct WanderingActorMachineObject {
    u8 pad_000[0x38];
    Vec3f position_38;
    s32 rotation_44[3];
    u8 pad_050[0x0C];
    Vec3f velocity_5C;
    u8 pad_068[0x04];
    s32 turn_6C;
    u8 pad_070[0x78];
    u32 anim_value_E8;
    u8 pad_0EC[0x04];
    u32 previous_value_F0;
    u8 pad_0F4[0x10];
    Vec3f waypoint_104;
    s32 target_rotation_110[3];
    u8 pad_11C[0x48];
    f32 speed_164;
    s16 state_168;
    u8 pad_16A[0x06];
    u16 anim_170;
    u16 next_anim_172;
    u8 pad_174[0x0C];
    s32 timer_180;
    u8 pad_184[0x08];
    f32 blend_18C;
    f32 value_190;
    u8 pad_194[0x04];
    s32 active_198;
    s32 value_19C;
    f32 saved_blend_1A0;
    f32 blend_rate_1A4;
    u8 pad_1A8[0x10];
    GuestPtr collision_1B8;
    u8 pad_1BC[0x0C];
    GuestPtr controller_1C8;
    u8 pad_1CC[0x32];
    s16 timer_1FE;
    s16 timer_200;
    u8 pad_202[0x16];
    u32 target_218;
    u8 idle_anim_21C;
    u8 return_state_21D;
    u8 pad_21E[0x36];
    f32 value_254;
} WanderingActorMachineObject;

typedef struct RouteActorProbeAllowsAngles {
    s32 x;
    s32 y;
    s32 z;
} RouteActorProbeAllowsAngles;

typedef struct RouteActorProbeAllowsParameters {
    u8 pad_00[0x2C];
    u32 scale_2C;
} RouteActorProbeAllowsParameters;

typedef struct RouteActorProbeAllowsController {
    u8 pad_00[0x10];
    unsigned int parameters_10 /* guest address: RouteActorProbeAllowsParameters * */;
    u8 pad_14[0x30];
    Vec3f position_44;
} RouteActorProbeAllowsController;

typedef struct RouteActorProbeAllowsOwner {
    u8 pad_000[0x38];
    Vec3f position_38;
    u8 pad_044[0x120];
    f32 speed_164;
    u8 pad_168[0x60];
    unsigned int controller_1C8 /* guest address: RouteActorProbeAllowsController * */;
} RouteActorProbeAllowsOwner;

typedef struct RouteState { u8 gap_00[0x2C]; u32 distance; u8 gap_30[8]; u32 service; } RouteState;

typedef struct RouteTable { u32 count; u32 entries[1]; } RouteTable;

typedef struct ShuttleActorMachineController {
    u8 gap_00[0x10]; unsigned int state /* guest address: RouteState * */;
    u8 gap_14[8]; unsigned int table /* guest address: RouteTable * */;
    u8 gap_20[0x24]; Vec3f position;
} ShuttleActorMachineController;

typedef struct ShuttleActorMachineOwner {
    u8 gap_00[0x38]; Vec3f position; RouteActorProbeAllowsAngles rotation;
    u8 gap_50[0xC]; Vec3f velocity;
    u8 gap_68[4]; s32 angular_step;
    u8 gap_70[0x78]; u32 selected_value;
    u8 gap_EC[4]; u32 previous_value;
    u8 gap_F4[0x10]; Vec3f target; RouteActorProbeAllowsAngles target_rotation;
    u8 gap_11C[0x48]; f32 speed; s16 state;
    u8 gap_16A[6]; u16 selected; u16 requested;
    u8 gap_174[0xC]; s32 wait;
    u8 gap_184[8]; f32 progress; f32 rate;
    u8 gap_194[4]; s32 ready; s32 phase; f32 previous_progress; f32 elapsed;
    u8 gap_1A8[0x10]; unsigned int collision /* guest address: void * */; unsigned int resource /* guest address: void * */;
    u8 gap_1C0[8]; unsigned int controller /* guest address: ShuttleActorMachineController * */;
    u8 gap_1CC[0x32]; s16 timer;
    u8 gap_200[0x1C]; u8 idle_id; u8 mode;
    u8 gap_21E[0x36]; f32 turn_rate;
} ShuttleActorMachineOwner;

typedef struct RouteActorPickOpenDirectionEntity {
    u8 pad_000[0x164];
    f32 field_164;
    u8 pad_168[0x1C8 - 0x168];
    unsigned int inner_1C8 /* guest address: void * */;
} RouteActorPickOpenDirectionEntity;

typedef struct RoamingActorChooseMoveRouteTable {
    u32 count_00;
    GuestPtr routes_04[1];
} RoamingActorChooseMoveRouteTable;

typedef struct RoamingActorChooseMoveSettings {
    u8 pad_00[0x2C];
    u32 radius_2C;
} RoamingActorChooseMoveSettings;

typedef struct RoamingActorChooseMoveController {
    u8 pad_00[0x10];
    GuestPtr settings_10;
    u8 pad_14[8];
    GuestPtr table_1C;
    u8 pad_20[0x24];
    Vec3f target_44;
} RoamingActorChooseMoveController;

typedef struct RoamingActorChooseMoveOwner {
    u8 pad_000[0x38];
    Vec3f position_38;
    u8 pad_044[0x18];
    f32 velocity_x_5C;
    f32 velocity_y_60;
    f32 velocity_z_64;
    u8 pad_068[0x9C];
    Vec3f previous_104;
    u8 pad_110[0x54];
    f32 radius_164;
    s16 state_168;
    u8 pad_16A[6];
    u16 route_170;
    u8 pad_172[0x56];
    GuestPtr controller_1C8;
    u8 pad_1CC[0x32];
    s16 wait_1FE;
    u8 pad_200[0x18];
    s32 heading_218;
    u8 pad_21C;
    u8 turn_21D;
} RoamingActorChooseMoveOwner;

typedef struct RouteActorChooseMoveOwner {
    u8 pad_000[0x38];
    Vec3f position_38;
    u8 pad_044[0x18];
    f32 velocity_x_5C;
    f32 velocity_y_60;
    f32 velocity_z_64;
    u8 pad_068[0x9C];
    Vec3f previous_104;
    u8 pad_110[0x58];
    s16 state_168;
    u8 pad_16A[6];
    u16 route_170;
    u8 pad_172[0x56];
    GuestPtr controller_1C8;
    u8 pad_1CC[0x32];
    s16 wait_1FE;
    u8 pad_200[0x18];
    s32 heading_218;
    u8 pad_21C;
    u8 turn_21D;
} RouteActorChooseMoveOwner;

typedef struct RouteActorChooseMoveRetreatOwner {
    u8 pad_000[0x38];
    Vec3f position_38;
    u8 pad_044[0x18];
    f32 velocity_x_5C;
    f32 velocity_y_60;
    f32 velocity_z_64;
    u8 pad_068[0x9C];
    Vec3f previous_104;
    u8 pad_110[0x54];
    f32 radius_164;
    s16 state_168;
    u8 pad_16A[6];
    u16 route_170;
    u8 pad_172[0x56];
    GuestPtr controller_1C8;
    u8 pad_1CC[0x32];
    s16 wait_1FE;
    s16 timer_200;
    u8 pad_202[0x16];
    s32 heading_218;
    u8 pad_21C;
    u8 turn_21D;
} RouteActorChooseMoveRetreatOwner;

typedef struct RoamingActorMachineState {
    u8 pad_00[0x38];
    u32 busy_38;
} RoamingActorMachineState;

typedef struct RoamingActorMachineController {
    u8 pad_00[0x10];
    GuestPtr state_10;
    u8 pad_14[0x08];
    GuestPtr anims_1C;
} RoamingActorMachineController;

typedef struct RoamingActorMachineObject {
    u8 pad_000[0x38];
    Vec3f position_38;
    s32 rotation_44[3];
    u8 pad_050[0x0C];
    Vec3f velocity_5C;
    u8 pad_068[0x04];
    s32 turn_6C;
    u8 pad_070[0x94];
    Vec3f saved_104;
    s32 target_rotation_110[3];
    u8 pad_11C[0x48];
    f32 speed_164;
    s16 state_168;
    u8 pad_16A[0x06];
    u16 anim_170;
    u16 next_anim_172;
    u8 pad_174[0x0C];
    s32 timer_180;
    u8 pad_184[0x0C];
    f32 value_190;
    u8 pad_194[0x04];
    s32 active_198;
    u8 pad_19C[0x1C];
    GuestPtr collision_1B8;
    u8 pad_1BC[0x0C];
    GuestPtr controller_1C8;
    u8 pad_1CC[0x32];
    s16 timer_1FE;
    s16 timer_200;
    u8 pad_202[0x16];
    u32 target_218;
    u8 idle_anim_21C;
    u8 return_state_21D;
    u8 pad_21E[0x36];
    f32 value_254;
} RoamingActorMachineObject;

typedef struct NpcWalkerChooseNextVector {
    f32 x_00;
    f32 y_04;
    f32 z_08;
} NpcWalkerChooseNextVector;

typedef struct NpcWalkerChooseNextRecord {
    u8 pad_00[0x2C];
    u32 range_2C;
    u8 pad_30[8];
    u32 word_38;
} NpcWalkerChooseNextRecord;

typedef struct NpcWalkerChooseNextController {
    u8 pad_00[0x10];
    unsigned int record_10 /* guest address: NpcWalkerChooseNextRecord * */;
    u8 pad_14[8];
    unsigned int list_1C /* guest address: u32 * */;
    u8 pad_20[0x24];
    NpcWalkerChooseNextVector position_44;
} NpcWalkerChooseNextController;

typedef struct NpcWalkerChooseNextRoute {
    u8 pad_000[0x38];
    NpcWalkerChooseNextVector position_38;
    u8 pad_044[4];
    u32 word_48;
    u8 pad_04C[0x10];
    f32 f_5C;
    f32 f_60;
    f32 f_64;
    u8 pad_068[0x80];
    u32 current_E8;
    u8 pad_0EC[4];
    u32 target_F0;
    u8 pad_0F4[0x74];
    s16 state_168;
    u8 pad_16A[6];
    u16 kind_170;
    u8 pad_172[0x0E];
    s32 timer_180;
    u8 pad_184[8];
    f32 f_18C;
    f32 f_190;
    u8 pad_194[4];
    s32 word_198;
    s32 word_19C;
    f32 f_1A0;
    f32 f_1A4;
    u8 pad_1A8[0x20];
    unsigned int controller_1C8 /* guest address: NpcWalkerChooseNextController * */;
    u8 pad_1CC[0x4C];
    u32 word_218;
    u8 kind_21C;
    u8 pad_21D[0x37];
    f32 f_254;
} NpcWalkerChooseNextRoute;

typedef struct StandingActorIdleLoopRecord {
    u8 pad_00[0x38];
    u32 word_38;
} StandingActorIdleLoopRecord;

typedef struct StandingActorIdleLoopList {
    s32 count_00;
    GuestPtr items_04[1];
} StandingActorIdleLoopList;

typedef struct StandingActorIdleLoopController {
    u8 pad_00[0x10];
    GuestPtr record_10;
    u8 pad_14[8];
    GuestPtr list_1C;
} StandingActorIdleLoopController;

typedef struct StandingActorIdleLoopRoute {
    u8 pad_000[0xE8];
    u32 current_E8;
    u8 pad_0EC[4];
    u32 target_F0;
    u8 pad_0F4[0x74];
    s16 state_168;
    u8 pad_16A[6];
    u16 kind_170;
    u8 pad_172[0x0E];
    s32 timer_180;
    u8 pad_184[8];
    f32 f_18C;
    f32 f_190;
    u8 pad_194[4];
    s32 word_198;
    s32 word_19C;
    f32 f_1A0;
    f32 f_1A4;
    f32 f_1A8;
    u8 pad_1AC[0x1C];
    GuestPtr controller_1C8;
    u8 pad_1CC[0x50];
    u8 kind_21C;
} StandingActorIdleLoopRoute;

typedef struct NpcWalkerStateFromModeRouteEntry {
    u8 pad_00[0x18];
    s16 value_18;
} NpcWalkerStateFromModeRouteEntry;

typedef struct NpcWalkerStateFromModeRouteState {
    u8 pad_00[0x28];
    u32 state_28;
    u8 pad_2C[0x04];
    u32 frames_30;
} NpcWalkerStateFromModeRouteState;

typedef struct NpcWalkerStateFromModeRouteController {
    u8 pad_00[0x10];
    unsigned int state_10 /* guest address: NpcWalkerStateFromModeRouteState * */;
} NpcWalkerStateFromModeRouteController;

typedef struct NpcWalkerStateFromModeRouteObject {
    u8 pad_000[0x164];
    f32 value_164;
    s16 half_168;
    u8 pad_16A[0x08];
    u16 half_172;
    u8 pad_174[0x1C];
    f32 value_190;
    u8 pad_194[0x34];
    unsigned int controller_1C8 /* guest address: NpcWalkerStateFromModeRouteController * */;
    u8 pad_1CC[0x0C];
    unsigned int entry_1D8 /* guest address: NpcWalkerStateFromModeRouteEntry * */;
    u8 pad_1DC[0x40];
    u8 byte_21C;
    u8 pad_21D[0x37];
    f32 value_254;
} NpcWalkerStateFromModeRouteObject;

typedef struct NpcWalkerScriptHandlerState {
    char pad_00[0x19];
    u8 value_19;
    char pad_1A[0x0A];
    void *inner_24;
} NpcWalkerScriptHandlerState;

typedef struct RoutePickNextStateRouteObject {
    u8 pad_000[0x164];
    f32 value_164;
    u16 half_168;
    u8 pad_16A[0x06];
    u16 half_170;
    u16 half_172;
    u8 pad_174[0x54];
    unsigned int controller_1C8 /* guest address: NpcWalkerStateFromModeRouteController * */;
} RoutePickNextStateRouteObject;

typedef struct RouteRecord RouteRecord;
typedef struct RouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    RouteRecord *record_24;
} RouteTask;

typedef struct RouteList {
    u32 count_00;
    GuestPtr entries_04[1];
} RouteList;

typedef struct RouteController {
    u8 pad_00[0x1C];
    GuestPtr list_1C;
} RouteController;

typedef struct RouteMirror {
    u8 pad_00[0x18];
    GuestPtr pos_18;
    u8 pad_1C[0x04];
    GuestPtr rot_20;
} RouteMirror;

typedef struct RouteRecord {
    u8 pad_000[0x1C];
    f32 field_01C;
    u8 pad_020[0x18];
    Vec3f pos_038;
    u32 rot_044[3];
    u8 pad_050[0x120];
    u16 index_170;
    u8 pad_172[0x4A];
    GuestPtr mirror_1BC;
    u8 pad_1C0[0x08];
    GuestPtr controller_1C8;
} RouteRecord;

typedef struct NpcWalkerTaskSettings {
    s32 count_00;
    s32 kind_04;
    u8 pad_08[8];
    s32 value_10;
} NpcWalkerTaskSettings;

typedef struct NpcWalkerTaskContainer {
    u8 pad_00[0x10];
    unsigned int settings_10 /* guest address: NpcWalkerTaskSettings * */;
} NpcWalkerTaskContainer;

typedef struct NpcWalkerTaskResource {
    u8 pad_00[4];
    unsigned int handle_04 /* guest address: void * */;
} NpcWalkerTaskResource;

typedef struct NpcWalkerTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    FieldActor *route_24;
} NpcWalkerTaskTask;

typedef struct PathData {
    s32 word_00;
    u8 pad_04[0x0C];
    s32 type_10;
    u8 pad_14[0x14];
    u32 scale_28;
    u8 pad_2C[0x0C];
    u32 base_38;
    s32 points_3C[1];
} PathData;

typedef struct FieldShipRouteSavedTaskRouteTable {
    s32 word_00;
    u8 pad_04[0x0C];
    u32 path_10;
    u8 pad_14[0x10];
    s32 mode_24;
    u32 scale_28;
    u8 pad_2C[0x0C];
    u32 base_38;
    s32 points_3C[1];
} FieldShipRouteSavedTaskRouteTable;

typedef struct Auxiliary {
    s32 count_00;
    u8 pad_04[4];
    s32 value_08;
} Auxiliary;

typedef struct OwnerLink3 {
    s32 value_00;
} OwnerLink3;

typedef struct OwnerLink2 {
    u8 pad_00[0x0C];
    GuestPtr link_0C;
} OwnerLink2;

typedef struct OwnerLink1 {
    u8 pad_00[8];
    GuestPtr link_08;
} OwnerLink1;

typedef struct OwnerRoot {
    GuestPtr link_00;
} OwnerRoot;

typedef struct FieldShipRouteSavedTaskOwner {
    u8 pad_00[4];
    u32 resource_04;
    u8 pad_08[8];
    GuestPtr table_10;
    u8 pad_14[8];
    GuestPtr auxiliary_1C;
    GuestPtr root_20;
} FieldShipRouteSavedTaskOwner;

typedef struct RouteGuard {
    s32 word_00;
} RouteGuard;

typedef struct State {
    u8 pad_000[8];
    s32 enabled_008;
    f32 scalars_00C[2];
    u8 pad_014[0x18];
    s32 field_02C;
    u8 pad_030[8];
    Vec3f position_038;
    s32 angles_044[3];
    u8 pad_050[0x9C];
    s32 field_0EC;
    u8 pad_0F0[0x10];
    GuestPtr resource_100;
    u8 pad_104[0x76];
    u16 id_17A;
    u8 pad_17C[0x40];
    GuestPtr handle_1BC;
    u8 pad_1C0[8];
    GuestPtr owner_1C8;
    u8 pad_1CC[0x20];
    u8 saved_blob_1EC[0x14];
    s16 counter_200;
    s16 counter_202;
    u8 pad_204[0x0C];
    s32 waypoint_210;
    s32 direction_214;
    s32 table_index_218;
    u8 saved_state_21C;
    u8 pad_21D[0x0F];
    s32 saved_angles_22C[3];
    u8 pad_238[4];
    Vec3f saved_position_23C;
    u8 pad_248[4];
    Vec3f velocity_24C;
    f32 field_258;
    GuestPtr snapshot_25C;
    GuestPtr route_guard_260;
} State;

typedef struct Task {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    State *payload_24;
} Task;

_Static_assert(__builtin_offsetof(RouteResource, rotation_20) == 0x20, "the volume list header keeps its retail offsets");
_Static_assert(__builtin_offsetof(RouteOwner, collision_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(RouteOwner, resource_1BC) == 0x1BC, "actor descriptor slot is retail +0x1BC");
_Static_assert(sizeof(RouteOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(WanderingActorMachineController, state_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(WanderingActorMachineController, anims_1C) == 0x1C, "record chunk list is retail +0x1C");
_Static_assert(__builtin_offsetof(WanderingActorMachineController, point_44) == 0x44, "record position is retail +0x44");
_Static_assert(__builtin_offsetof(WanderingActorMachineObject, anim_value_E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(WanderingActorMachineObject, previous_value_F0) == 0x0F0, "actor previous animation is retail +0xF0");
_Static_assert(__builtin_offsetof(WanderingActorMachineObject, collision_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(WanderingActorMachineObject, controller_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(WanderingActorMachineObject, timer_1FE) == 0x1FE, "actor +0x1FE keeps its retail offset");
_Static_assert(__builtin_offsetof(WanderingActorMachineObject, idle_anim_21C) == 0x21C, "actor +0x21C keeps its retail offset");
_Static_assert(__builtin_offsetof(WanderingActorMachineObject, value_254) == 0x254, "actor +0x254 keeps its retail offset");
_Static_assert(sizeof(WanderingActorMachineObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RoamingActorChooseMoveController, settings_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(RoamingActorChooseMoveController, table_1C) == 0x1C, "record chunk list is retail +0x1C");
_Static_assert(__builtin_offsetof(RoamingActorChooseMoveController, target_44) == 0x44, "record position is retail +0x44");
_Static_assert(__builtin_offsetof(RoamingActorChooseMoveOwner, radius_164) == 0x164, "actor +0x164 keeps its retail offset");
_Static_assert(__builtin_offsetof(RoamingActorChooseMoveOwner, controller_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(RoamingActorChooseMoveOwner, wait_1FE) == 0x1FE, "actor +0x1FE keeps its retail offset");
_Static_assert(__builtin_offsetof(RoamingActorChooseMoveOwner, heading_218) == 0x218, "actor +0x218 keeps its retail offset");
_Static_assert(__builtin_offsetof(RoamingActorChooseMoveOwner, turn_21D) == 0x21D, "actor +0x21D keeps its retail offset");
_Static_assert(sizeof(RoamingActorChooseMoveOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RouteActorChooseMoveOwner, controller_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(RouteActorChooseMoveOwner, wait_1FE) == 0x1FE, "actor +0x1FE keeps its retail offset");
_Static_assert(__builtin_offsetof(RouteActorChooseMoveOwner, heading_218) == 0x218, "actor +0x218 keeps its retail offset");
_Static_assert(__builtin_offsetof(RouteActorChooseMoveOwner, turn_21D) == 0x21D, "actor +0x21D keeps its retail offset");
_Static_assert(sizeof(RouteActorChooseMoveOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RouteActorChooseMoveRetreatOwner, radius_164) == 0x164, "actor +0x164 keeps its retail offset");
_Static_assert(__builtin_offsetof(RouteActorChooseMoveRetreatOwner, controller_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(RouteActorChooseMoveRetreatOwner, wait_1FE) == 0x1FE, "actor +0x1FE keeps its retail offset");
_Static_assert(__builtin_offsetof(RouteActorChooseMoveRetreatOwner, heading_218) == 0x218, "actor +0x218 keeps its retail offset");
_Static_assert(__builtin_offsetof(RouteActorChooseMoveRetreatOwner, turn_21D) == 0x21D, "actor +0x21D keeps its retail offset");
_Static_assert(sizeof(RouteActorChooseMoveRetreatOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RoamingActorMachineController, state_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(RoamingActorMachineController, anims_1C) == 0x1C, "record chunk list is retail +0x1C");
_Static_assert(__builtin_offsetof(RoamingActorMachineObject, speed_164) == 0x164, "actor +0x164 keeps its retail offset");
_Static_assert(__builtin_offsetof(RoamingActorMachineObject, collision_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(RoamingActorMachineObject, controller_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(RoamingActorMachineObject, timer_1FE) == 0x1FE, "actor +0x1FE keeps its retail offset");
_Static_assert(__builtin_offsetof(RoamingActorMachineObject, target_218) == 0x218, "actor +0x218 keeps its retail offset");
_Static_assert(__builtin_offsetof(RoamingActorMachineObject, idle_anim_21C) == 0x21C, "actor +0x21C keeps its retail offset");
_Static_assert(__builtin_offsetof(RoamingActorMachineObject, value_254) == 0x254, "actor +0x254 keeps its retail offset");
_Static_assert(sizeof(RoamingActorMachineObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(StandingActorIdleLoopController, record_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(StandingActorIdleLoopController, list_1C) == 0x1C, "record chunk list is retail +0x1C");
_Static_assert(__builtin_offsetof(StandingActorIdleLoopRoute, current_E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(StandingActorIdleLoopRoute, target_F0) == 0x0F0, "actor previous animation is retail +0xF0");
_Static_assert(__builtin_offsetof(StandingActorIdleLoopRoute, controller_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(StandingActorIdleLoopRoute, kind_21C) == 0x21C, "actor +0x21C keeps its retail offset");
_Static_assert(sizeof(StandingActorIdleLoopRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RouteMirror, rot_20) == 0x20, "the volume list header keeps its retail offsets");
_Static_assert(__builtin_offsetof(RouteTask, state_19) == 0x19, "task state stays at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(RouteTask, record_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(RouteController, list_1C) == 0x1C, "record chunk list is retail +0x1C");
_Static_assert(__builtin_offsetof(RouteRecord, index_170) == 0x170, "actor +0x170 keeps its retail offset");
_Static_assert(__builtin_offsetof(RouteRecord, mirror_1BC) == 0x1BC, "actor descriptor slot is retail +0x1BC");
_Static_assert(__builtin_offsetof(RouteRecord, controller_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(RouteRecord) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(FieldShipRouteSavedTaskRouteTable, path_10) == 0x10, "parameter word 3 is at +0x10");
_Static_assert(__builtin_offsetof(FieldShipRouteSavedTaskRouteTable, mode_24) == 0x24, "parameter word 8 is at +0x24");
_Static_assert(__builtin_offsetof(FieldShipRouteSavedTaskRouteTable, points_3C) == 0x3C, "parameter points start at +0x3C");
_Static_assert(sizeof(OwnerLink2) == 0x10, "texture cache view ends at retail +0x10");
_Static_assert(sizeof(OwnerLink1) == 0xC, "texture name records are 12 bytes");
_Static_assert(__builtin_offsetof(FieldShipRouteSavedTaskOwner, table_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(FieldShipRouteSavedTaskOwner, auxiliary_1C) == 0x1C, "record chunk list is retail +0x1C");
_Static_assert(__builtin_offsetof(FieldShipRouteSavedTaskOwner, root_20) == 0x20, "record texture list is retail +0x20");
_Static_assert(__builtin_offsetof(State, field_0EC) == 0x0EC, "actor +0xEC keeps its retail offset");
_Static_assert(__builtin_offsetof(State, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(State, id_17A) == 0x17A, "actor id stays at retail +0x17A");
_Static_assert(__builtin_offsetof(State, handle_1BC) == 0x1BC, "actor descriptor slot is retail +0x1BC");
_Static_assert(__builtin_offsetof(State, owner_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(State, saved_blob_1EC) == 0x1EC, "actor saved block is retail +0x1EC");
_Static_assert(__builtin_offsetof(State, saved_position_23C) == 0x23C, "actor +0x23C keeps its retail offset");
_Static_assert(__builtin_offsetof(State, velocity_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(State, snapshot_25C) == 0x25C, "actor snapshot slot is retail +0x25C");
_Static_assert(__builtin_offsetof(State, route_guard_260) == 0x260, "actor guard slot is retail +0x260");
_Static_assert(sizeof(State) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Task, flags_18) == 0x18, "task flags stay at +0x18 (task.h)");
_Static_assert(__builtin_offsetof(Task, payload_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");

extern const Offsets route_actor_corner_offsets;
extern const Vec3f route_actor_corner_default;
extern Vec3f route_actor_probe_offset;
extern const Vec3f route_actor_probe_search;
extern const char field_ship_route_saved_message1[];
extern const char field_ship_route_saved_message2[];
extern Vec3f roaming_actor_probe_step;
extern u32 roaming_actor_walk_angles[3];
extern Vec3f route_actor_move_probe_step;
extern Vec3f route_actor_offset_vector;
extern u32 event_flag_bits[];
extern f32 fog_near;
extern f32 fog_far;
extern void *pursuer_ship_marker_texture;
extern void (*field_ship_steer)(State *state);
extern u32 route_ship_contact_active;
extern s32 pursuer_ship_marker_angle;
extern s32 player_ship_placed;
extern s32 player_input_diverted;
extern State *player_actor;
extern s32 object_draw_cull_off;
extern s32 npc_route_input_blocked;
extern f32 view_near;
extern s32 stick_input_locked;
extern f32 lbl_80349A48;

extern void manship_record_store_or_release(u16 id, void *snapshot);
extern s32 manship_record_was_new(void);
extern void *manship_record_load(State *state, s32 size);
extern s32 fade_layer_object_shown(RouteRecord *record);
extern s32 route_counter_advance_in_group(State *state);
extern void field_ship_aim_at_waypoint(State *state);
extern void pursuer_steer_toward_ship(State *state);
extern void field_ship_steer_waypoints(State *state);
extern void sound_category_nearest_distance(s32 type, f32 distance);
extern void route_task_release(NpcWalkerTaskTask *task);
extern void object_param_block_set_defaults(s32 type, FieldActor *route);
extern void follower_place_beside_ship(WanderingActorMachineObject *object);
extern s32 script_actor_step(RouteRecord *record);
extern void script_handler_install(FieldActor *route, s32 slot, void (*callback)(void));
extern void actor_script_state_free(FieldActor *route);
extern void actor_script_state_create(NpcWalkerTaskTask *task);
extern s32 actor_poll_sync_record(State *state);
extern void menu_rotate_length_vector(u32 *angles, Vec3f *velocity, f32 speed);
extern s32 point_is_behind_direction_xz(Vec3f *position, Vec3f *target, Vec3f *velocity);
extern s32 points_within_xz_distance(Vec3f *position, Vec3f *target, f32 range);
extern void record_rotation_between_points(Vec3f *position, Vec3f *target, s32 *rotation);
extern void record_rotate_point_by_angles(Vec3f *scale, Vec3f *out, s32 x, s32 y, s32 z);
extern f32 points_distance_xz(Vec3f *,Vec3f *);
extern f32 points_distance(Vec3f *from, Vec3f *to);
extern void matrix_transform_point_checked(void *matrix, Vec3f *input, Vec3f *output);
extern void actor_record_rotation_angles(FieldActor *, Angles *);
extern void route_object_draw_by_state(WanderingActorMachineObject *object);
extern void route_object_clear_draw_state(WanderingActorMachineObject *object);
extern void actor_record_motion_restart(WanderingActorMachineObject *object, u32 index);
extern f32 route_table_value_fraction_twin(StandingActorIdleLoopRoute *route, s32 id);
extern u32 actor_record_motion_entry(WanderingActorMachineObject *object, u32 index);
extern void actor_publish_collision_transform(WanderingActorMachineObject *object);
extern s32 controller_table_nonempty(WanderingActorMachineObject *object);
extern int route_parameter_count_at_least(FieldActor *, u32);
extern void clip_planes_pop(void);
extern void clip_planes_push(void);
extern void debug_print_compiled_out(const char *format, ...);
extern void arena_free_list0(void *handle);
/* Port (--weather, src/features/worldmap/weather.cpp): whether a ship the game holds still for being over 1,200 units
 * off is near enough to be seen with the weather's longer sight, so that it is drawn where it waits. */
extern int skies_weather_far_ship(const f32 *position);
extern void route_object_draw_with_textures(WanderingActorMachineObject *object);
extern void route_object_draw_plain_wrapped(WanderingActorMachineObject *object);
extern void *script_entry_select_number(u32 value);
extern s32 script_entry_test_number(u32 value);
extern void sound_effect_play(s32 first, s32 second, s32 third);
extern void collision_list_update_world(RouteResource *resource);
extern void collision_list_unlink(void *resource);
extern RouteResource *collision_list_find_touching(u32 flags, RouteResource *resource);
extern s32 ground_floor_position(Vec3f *position, CollisionState *collision);
extern void *ground_probe_state_new(s32 first, s32 second, s32 kind);
extern void texture_cache_release_list(NpcWalkerTaskResource *resource, s32 mode);
extern void *texture_cache_register_list(void *handle);
extern int fn_8025A1A4(float value);
extern int game_rand(void);
extern f64 fn_802629B0(double first, double second);
extern f32 angle_cosine_16bit(s32 angle);
extern f32 angle_sine_16bit(s32 angle);
extern f32 math_signed_sqrt(double value);
extern void render_matrix_transform_direction(void *, Vec3f *, Vec3f *);
extern void render_matrix_rotate_zyx(void *matrix, u32 x, u32 y, u32 z);
extern void render_matrix_rotate_y(void *matrix, s32 angle);
extern void render_matrix_scale(void *, float, float, float);
extern f32 vector_length(Vec3f *vector);
extern void render_matrix_set_identity(void *matrix);
extern f32 vector_normalise(Vec3f *vector);
extern void view_set_near_far(f32 first, f32 second);
extern void *memcpy(void *destination, const void *source, u32 size);

void route_actor_begin_height_move(RouteActorBeginHeightMoveObject *object, int target_wide, s32 speed, f32 *previous);
s32 route_actor_probe_move(RouteOwner *owner, Vec3f *position, Vec3f *direction);
void route_actor_corner_point(FieldActor *owner, int index_wide, Vec3f *output);
void wandering_actor_machine(WanderingActorMachineObject *arg);
s32 route_actor_probe_allows(RouteActorProbeAllowsOwner *owner, int direction_wide);
void shuttle_actor_machine(ShuttleActorMachineOwner *arg);
u8 route_actor_pick_open_direction(RouteActorPickOpenDirectionEntity *entity, int index_wide, int tolerance_wide);
u8 route_actor_pick_open_direction_adjacent(RouteActorPickOpenDirectionEntity *entity, int index_wide);
u16 roaming_actor_choose_move(RoamingActorChooseMoveOwner *owner, s32 force);
u16 route_actor_choose_move(RouteActorChooseMoveOwner *owner, s32 force);
u16 route_actor_choose_move_retreat(RouteActorChooseMoveRetreatOwner *owner, s32 force);
void roaming_actor_machine(RoamingActorMachineObject *arg);
void npc_walker_choose_next(NpcWalkerChooseNextRoute *route);
void standing_actor_idle_loop(StandingActorIdleLoopRoute *route);
s32 npc_walker_state_from_mode(NpcWalkerStateFromModeRouteObject *route);
int npc_walker_script_handler(NpcWalkerScriptHandlerState *state);
s32 route_pick_next_state(RoutePickNextStateRouteObject *route);
void field_npc_route_driver(RouteTask *task);
void npc_walker_task(NpcWalkerTaskTask *task);
void field_ship_route_saved_task(Task *task);

/* --- 0x800F1DB4: start an actor moving to a height --- */

/*
 * route_actor_begin_height_move: start an actor moving to a height.
 *
 * Game: clears its steps and scales, keeps its place as the target with the new height, sets the
 *   vertical step to plus or minus the speed, and halves the motion speed (the old one is
 *   returned through the pointer).
 * In: the actor, target height (16-bit), speed, where to save the motion speed or 0.
 * Out: none.
 * Side effects: writes the object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void route_actor_begin_height_move(RouteActorBeginHeightMoveObject *object, int target_wide, s32 speed, f32 *previous)
{ s16 target = (s16)target_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 step;
    s16 delta;

    if (object == 0) {
        return;
    }
    object->step_70 = object->step_6C = object->step_68 = step = 0;
    object->scale_5C = 0.0f;
    object->scale_60 = 0.0f;
    object->scale_64 = 0.0f;
    object->y_48 = (s16)object->y_48;
    object->target_x_110 = object->x_44;
    object->target_y_114 = object->y_48;
    object->target_z_118 = object->z_4C;
    object->target_y_114 = target;
    if (object != 0) {
        delta = object->target_y_114 - object->y_48;
        if (delta < 0) {
            step = -speed;
        } else if (delta > 0) {
            step = speed;
        }
    }
    object->step_6C = step;
    if (previous != 0) {
        *previous = object->speed_190;
    }
    object->speed_190 *= 0.5f;
}

/* --- 0x800F1E5C: probe whether a route actor can turn and move along a direction --- */

#define COLLISION(owner) ((CollisionState *)HOST((owner)->collision_1B8))

#define RESOURCE(owner) ((RouteResource *)HOST((owner)->resource_1BC))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout,
 * so its collision (+0x1B8) and model descriptor (+0x1BC) slots hold guest addresses
 * (guest.h), read through HOST(); the decomp read them as adjacent 8-byte pointers.
 * The collision state keeps the view the decomp declares (its layout is not decided
 * by Decision 0009). The descriptor is a collision volume list (collision_list_from_tree), which
 * keeps its retail layout (collision_list_update_world, collision_list_new_box), so its position and rotation
 * words (+0x18, +0x20) are guest addresses, read through HOST().
 * collision_list_find_touching returns the touching list (a pointer; the decomp declared u32), so it
 * is tested as a pointer rather than truncated to 32 bits.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Saves the collision state and the descriptor's position and rotation, moves the
 * descriptor to the rotated offset and refreshes it (collision_list_update_world); unless that pose
 * collides (collision_list_find_touching), probes five points fanned around the direction with
 * ground_floor_position and returns 1 when all are free. Restores everything before returning.
 */

s32 route_actor_probe_move(RouteOwner *owner, Vec3f *position, Vec3f *direction) {
    u8 matrix[0x4C];
    CollisionState saved_collision;
    Vec3f candidate;
    Vec3f transformed;
    Vec3f offset;
    Vec3f search = route_actor_probe_search;
    f32 saved_x;
    f32 saved_y;
    f32 saved_z;
    u32 saved_rx;
    u32 saved_ry;
    u32 saved_rz;
    s32 count;
    s32 result = 0;

    if (owner != 0 && owner->resource_1BC != 0 &&
        owner->collision_1B8 != 0 && position != 0 && direction != 0) {
    {
    CollisionState *snapshot_collision = COLLISION(owner);
    saved_collision = *snapshot_collision;
    }
    saved_x = ((Vec3f *)HOST(RESOURCE(owner)->position_18))->x;
    saved_y = ((Vec3f *)HOST(RESOURCE(owner)->position_18))->y;
    saved_z = ((Vec3f *)HOST(RESOURCE(owner)->position_18))->z;
    saved_rx = ((u32 *)HOST(RESOURCE(owner)->rotation_20))[0];
    saved_ry = ((u32 *)HOST(RESOURCE(owner)->rotation_20))[1];
    saved_rz = ((u32 *)HOST(RESOURCE(owner)->rotation_20))[2];

    render_matrix_set_identity(matrix);
    render_matrix_rotate_zyx(matrix, *(u32 *)&position->x, *(u32 *)&position->y,
                 *(u32 *)&position->z);
    matrix_transform_point_checked(matrix, direction, &offset);

    candidate.x = owner->position_38.x + offset.x;
    candidate.y = owner->position_38.y + offset.y;
    candidate.z = owner->position_38.z + offset.z;

    ((Vec3f *)HOST(RESOURCE(owner)->position_18))->x = candidate.x;
    ((Vec3f *)HOST(RESOURCE(owner)->position_18))->y = candidate.y;
    ((Vec3f *)HOST(RESOURCE(owner)->position_18))->z = candidate.z;
    ((u32 *)HOST(RESOURCE(owner)->rotation_20))[0] = *(u32 *)&position->x;
    ((u32 *)HOST(RESOURCE(owner)->rotation_20))[1] = *(u32 *)&position->y;
    ((u32 *)HOST(RESOURCE(owner)->rotation_20))[2] = *(u32 *)&position->z;
    collision_list_update_world(RESOURCE(owner));

    if (collision_list_find_touching(0x2800, RESOURCE(owner)) == 0) {
        CollisionGuard initial;

        initial.ok = 0;
        initial.collision = COLLISION(owner);

        if (&candidate != 0 && initial.collision != 0) {
            if (ground_floor_position(&candidate, initial.collision) == 1) {
                if ((initial.collision->flags & 0x2800) != 0x2800) {
                    initial.ok = 1;
                }
            }
        }

        if (initial.ok != 0) {
        f32 magnitude = vector_length(direction);

        if (0.0f != magnitude) {
            search.x = 3.0f * direction->x / magnitude;
            search.y = 3.0f * direction->y / magnitude;
            search.z = 3.0f * direction->z / magnitude;
        }

        render_matrix_rotate_y(matrix, -0x2000);
        count = 0;
        do {
            matrix_transform_point_checked(matrix, &search, &offset);
            transformed.x = candidate.x + offset.x;
            transformed.y = candidate.y + offset.y;
            transformed.z = candidate.z + offset.z;

            {
                CollisionGuard probe;

                probe.ok = 0;
                probe.collision = COLLISION(owner);

                if (&transformed != 0 && probe.collision != 0) {
                    if (ground_floor_position(&transformed, probe.collision) == 1) {
                        if ((probe.collision->flags & 0x2800) != 0x2800) {
                            probe.ok = 1;
                        }
                    }
                }

                if (probe.ok == 0) {
                break;
                }
            }

            count++;
            render_matrix_rotate_y(matrix, 0xCCC);
        } while (count < 5);

        if (count == 5) {
            result = 1;
        }
        }
    }

    *COLLISION(owner) = saved_collision;
    ((Vec3f *)HOST(RESOURCE(owner)->position_18))->x = saved_x;
    ((Vec3f *)HOST(RESOURCE(owner)->position_18))->y = saved_y;
    ((Vec3f *)HOST(RESOURCE(owner)->position_18))->z = saved_z;
    ((u32 *)HOST(RESOURCE(owner)->rotation_20))[0] = saved_rx;
    ((u32 *)HOST(RESOURCE(owner)->rotation_20))[1] = saved_ry;
    ((u32 *)HOST(RESOURCE(owner)->rotation_20))[2] = saved_rz;
    collision_list_update_world(RESOURCE(owner));
    }

    return result;
}

/* --- 0x800F2270: one of four points round an actor's home --- */

/*
 * route_actor_corner_point: one of four points round an actor's home.
 *
 * Game: turns one of four offsets (two sets, by the parameter kind 5 to 8) by the actor's
 *   rotation, scales it by parameter word 11 and adds it to the home position; without that
 *   parameter gives the actor's own position.
 * In: the actor, index (8-bit), output.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void route_actor_corner_point(FieldActor *owner, int index_wide, Vec3f *output)
{ u8 index = (u8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    /* Retail reserves 0x40 bytes here. The matrix operations use three rows;
     * retain the fourth row as matching-only stack storage. */
    float matrix[4][4];
    Vec3f offset;
    Angles angles;
    float scale;
    if (owner == 0) {
        return;
    }
    scale = 4.0f * (float)((Parameters *)skies_host_address(((Controller *)skies_host_address(owner->input))->parameters))->scale;
    if (!route_parameter_count_at_least(owner, 14)) {
        output->x = owner->position.x;
        output->y = owner->position.y;
        output->z = owner->position.z;
        return;
    }
    index %= 4;
    switch (((Parameters *)skies_host_address(((Controller *)skies_host_address(owner->input))->parameters))->kind) {
    case 5:
    case 6:
        offset = route_actor_corner_offsets.second[index];
        break;
    case 7:
    case 8:
        offset = route_actor_corner_offsets.first[index];
        break;
    default:
        offset = route_actor_corner_default;
        break;
    }
    render_matrix_set_identity(matrix);
    actor_record_rotation_angles(owner, &angles);
    render_matrix_rotate_zyx(matrix, angles.x, angles.y, angles.z);
    render_matrix_scale(matrix, scale, scale, scale);
    render_matrix_transform_direction(matrix, &offset, &offset);
    output->x = ((Controller *)skies_host_address(owner->input))->position.x + offset.x;
    output->y = ((Controller *)skies_host_address(owner->input))->position.y + offset.y;
    output->z = ((Controller *)skies_host_address(owner->input))->position.z + offset.z;
}

/* --- 0x800F2464: a wandering route actor's state machine --- */

#define WANDERING_ACTOR_MACHINE_CONTROLLER(object) ((WanderingActorMachineController *)HOST((object)->controller_1C8))

#define WANDERING_ACTOR_MACHINE_STATE(controller) ((WanderingActorMachineState *)HOST((controller)->state_10))

#define WANDERING_ACTOR_MACHINE_ANIMS(controller) ((WanderingActorMachineAnimList *)HOST((controller)->anims_1C))

#define TICK(field) \
    do { \
        s16 value = (field); \
        if (value > 0) { \
            value--; \
        } \
        (field) = value; \
    } while (0)

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its collision
 * (+0x1B8) and field record (+0x1C8) slots hold guest addresses (guest.h), read
 * through HOST(), and the timers and bytes after them stay at their retail offsets;
 * the animation words at +0xE8/+0xF0 stay the u32s the decomp declares (guest
 * addresses of chunk entries, compared and copied only). The record's parameter list
 * (+0x10) and chunk list (+0x1C, {count, guest-address entries}) are guest addresses
 * too (model_data.h), and its position stays at retail +0x44.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Idles, turns and walks the actor around its record's point by the +0x168 state:
 * random idle animations from chunk entries 40..44 (45 at the point), turns probed
 * with route_actor_probe_move by the record's mode (parameter word 10), walking with ground
 * collision (ground_floor_position) and returning to the point when it strays.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline s32 is_ready(WanderingActorMachineObject *object)
{
    s32 ready = 0;

    if (object != 0 && controller_table_nonempty(object) != 0 && route_parameter_count_at_least(object, 14) != 0) {
        ready = 1;
    }
    return ready;
}

static inline void play_idle(WanderingActorMachineObject *object)
{
    if (object != 0) {
        follower_place_beside_ship(object);
        route_object_draw_by_state(object);
    }
}

static inline void play_move(WanderingActorMachineObject *object)
{
    if (object != 0) {
        follower_place_beside_ship(object);
        route_object_draw_with_textures(object);
    }
}

static inline void animate(WanderingActorMachineObject *object)
{
    if (object != 0) {
        if (route_parameter_count_at_least(object, 14) != 0 && WANDERING_ACTOR_MACHINE_STATE(WANDERING_ACTOR_MACHINE_CONTROLLER(object))->busy_38 == 0) {
            play_move(object);
        } else {
            play_idle(object);
        }
    }
}

static inline void set_anim(WanderingActorMachineObject *object, int anim)
{
    if (object != 0 && anim != object->anim_170 && object != 0) {
        object->anim_170 = anim;
        actor_record_motion_restart(object, object->anim_170);
    }
}

static inline void set_idle_anim(WanderingActorMachineObject *object, int anim_wide)
{
    u8 anim = (u8)anim_wide; /* skies: narrowed on entry, as on PowerPC */
    if (object != 0 && anim != object->anim_170 && object != 0) {
        object->anim_170 = anim;
        actor_record_motion_restart(object, object->anim_170);
    }
}

static inline u8 idle_anim(WanderingActorMachineObject *object)
{
    u8 anim = 1;

    if (object != 0) {
        anim = object->idle_anim_21C;
    }
    return anim;
}

static inline void collide(Vec3f *position, void *collision)
{
    if (position != 0 && collision != 0) {
        ground_floor_position(position, collision);
    }
}

static inline void advance_rotation(WanderingActorMachineObject *object, s32 *done)
{
    if (object != 0) {
        s16 remaining;

        *done = 0;
        object->rotation_44[1] += object->turn_6C;
        remaining = object->target_rotation_110[1] - object->rotation_44[1];
        if ((object->turn_6C > 0 && remaining <= 0) || (object->turn_6C <= 0 && remaining >= 0)) {
            *done = 1;
            object->rotation_44[0] = object->target_rotation_110[0];
            object->rotation_44[1] = object->target_rotation_110[1];
            object->rotation_44[2] = object->target_rotation_110[2];
        }
    }
    actor_publish_collision_transform(object);
}

static inline void slow_turn(WanderingActorMachineObject *object)
{
    if (object != 0 && object->turn_6C != 0) {
        s32 turn = object->turn_6C;
        s32 slowed = (s32)((f32)turn - 0.016666668f * (f32)turn);

        if (slowed == 0) {
            slowed = turn;
        }
        object->turn_6C = slowed;
    }
}

static inline void start_anim(WanderingActorMachineObject *object, int anim_wide)
{
    u16 anim = (u16)anim_wide; /* skies: narrowed on entry, as on PowerPC */
    if (object != 0) {
        object->anim_170 = anim;
        actor_record_motion_restart(object, object->anim_170);
    }
}

static inline void stop_with_anim(WanderingActorMachineObject *object, int anim_wide)
{
    u8 anim = (u8)anim_wide; /* skies: narrowed on entry, as on PowerPC */
    if (object != 0) {
        f32 zero = 0.0f;

        object->velocity_5C.x = zero;
        object->velocity_5C.y = zero;
        object->velocity_5C.z = zero;
        set_anim(object, anim);
    }
}

static inline void follow_rotation(WanderingActorMachineObject *object)
{
    if (object != 0 && object->rotation_44 != 0) {
        menu_rotate_length_vector((u32 *)object->rotation_44, &object->velocity_5C, object->speed_164);
        object->velocity_5C.y = 0.0f;
    }
}

static inline s32 move_toward(WanderingActorMachineObject *object, f32 speed, s32 *rotation)
{
    s32 moved = 0;

    if (object != 0) {
        ((f32 *)&route_actor_move_probe_step)[2] = speed;
        if (route_actor_probe_move(object, rotation, ((f32 *)&route_actor_move_probe_step)) != 0) {
            moved = 1;
        }
    }
    return moved;
}

static inline void try_turn(WanderingActorMachineObject *object, s32 direction, int steps_wide, s32 *turned)
{
    u8 steps = (u8)steps_wide; /* skies: narrowed on entry, as on PowerPC */
    *turned = 0;
    if (object != 0 && object->controller_1C8 != 0) {
        s32 rotation[3];
        s32 quarter;

        actor_record_rotation_angles(object, rotation);
        quarter = (s32)(182.04445f * (360.0f * (f32)direction * 0.25f));
        rotation[1] += quarter * steps;
        if (move_toward(object, object->speed_164, rotation)) {
            *turned = 1;
        }
    }
}

static inline void turn_step(WanderingActorMachineObject *object, int steps_wide, s32 *turned)
{
    u8 steps = (u8)steps_wide; /* skies: narrowed on entry, as on PowerPC */
    if (object != 0 && route_parameter_count_at_least(object, 14) != 0) {
        s32 direction;

        switch (WANDERING_ACTOR_MACHINE_STATE(WANDERING_ACTOR_MACHINE_CONTROLLER(object))->mode_28) {
        case 5:
        case 6:
            direction = -1;
            break;
        case 7:
        case 8:
            direction = 1;
            break;
        default:
            direction = 1;
            break;
        }
        try_turn(object, direction, steps, turned);
    }
}

static inline void reset_anim(WanderingActorMachineObject *object, int anim_wide)
{
    u8 anim = (u8)anim_wide; /* skies: narrowed on entry, as on PowerPC */
    if (object != 0) {
        if (anim != object->anim_170) {
            f32 zero;

            object->anim_170 = anim;
            zero = 0.0f;
            object->blend_18C = zero;
            object->blend_rate_1A4 = zero;
            object->active_198 = 0;
            object->value_19C = 0;
            object->anim_value_E8 = actor_record_motion_entry(object, anim);
        }
        if (object != 0) {
            if (object->previous_value_F0 == object->anim_value_E8) {
                object->blend_18C = object->saved_blend_1A0;
            } else if (route_parameter_count_at_least(object, 14) == 0 || WANDERING_ACTOR_MACHINE_STATE(WANDERING_ACTOR_MACHINE_CONTROLLER(object))->busy_38 != 0) {
                route_object_clear_draw_state(object);
            }
        }
    }
}

static inline void face_waypoint(WanderingActorMachineObject *object, int waypoint_wide)
{
    u8 waypoint = (u8)waypoint_wide; /* skies: narrowed on entry, as on PowerPC */
    if (object != 0) {
        s32 rotation[3];

        ((void (*)(WanderingActorMachineObject *, u8, Vec3f *))route_actor_corner_point)(object, waypoint, &object->waypoint_104);
        record_rotation_between_points(&object->position_38, &object->waypoint_104, rotation);
        route_actor_begin_height_move(object, rotation[1], 0x888, &object->value_254);
    }
}

static inline u8 next_waypoint(WanderingActorMachineObject *object, int waypoint_wide)
{
    char waypoint = (char)waypoint_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 next = 4;

    if (object != 0) {
        Vec3f target;
        u8 candidate = waypoint + 1;

        candidate %= 4;
        ((void (*)(WanderingActorMachineObject *, u8, Vec3f *))route_actor_corner_point)(object, candidate, &target);
        if (points_within_xz_distance(&object->position_38, &target, object->speed_164 * 0.5f) == 0) {
            next = candidate;
        } else {
            next = waypoint;
        }
    }
    return next;
}

static inline void turn_update(WanderingActorMachineObject *object, s32 *done, f32 previous)
{
    if (object != 0) {
        advance_rotation(object, done);
        slow_turn(object);
        animate(object);
        if (*done) {
            object->value_190 = previous;
        }
    }
}

void wandering_actor_machine(WanderingActorMachineObject *arg)
{
    WanderingActorMachineObject *object = arg;
    f32 previous;
    s32 moved;
    WanderingActorMachineController *controller;

    if (object == 0) {
        return;
    }

    switch (object->state_168) {
    case 0:
        if (!is_ready(object)) {
            object->state_168 = 10;
            break;
        }
        start_anim(object, object->next_anim_172 & 0xFF);
        object->return_state_21D = 0;
        ((void (*)(WanderingActorMachineObject *, u8, Vec3f *))route_actor_corner_point)(object, object->return_state_21D, &object->waypoint_104);
        object->timer_1FE = 90;
        object->state_168 = 1;
    case 1: {
        s32 turned = 0;

        turn_step(object, object->return_state_21D, &turned);
        if (!turned) {
            animate(object);
            object->state_168 = 3;
            break;
        }
        follow_rotation(object);
        set_anim(object, object->next_anim_172 & 0xFF);
        object->state_168 = 2;
    }
    case 2: {
        u8 anim;

        TICK(object->timer_1FE);
        if (object->timer_1FE <= 0) {
            anim = 0;
            if (3.0517578e-5f * (f32)game_rand() < 0.5f) {
                anim = 0;
                if (controller_table_nonempty(object) != 0) {
                    u8 picks[8];
                    u32 count = 0;

                    if (controller_table_nonempty(object) != 0) {
                        s32 limit = WANDERING_ACTOR_MACHINE_ANIMS(WANDERING_ACTOR_MACHINE_CONTROLLER(object))->count - 40;
                        s32 available = limit > 5 ? 5 : limit;
                        if (available > 0) {
                            u8 *list;
                            s32 last;
                            u8 index;

                            last = available + 39;
                            list = picks;
                            for (index = 40, count = 0; index <= last; index++) {
                                controller = WANDERING_ACTOR_MACHINE_CONTROLLER(object);
                                if (WANDERING_ACTOR_MACHINE_ANIMS(controller)->entries[index] != 0) {
                                    list[count++] = index;
                                }
                            }
                        }
                    }
                    if (count != 0) {
                        anim = picks[fn_8025A1A4((f32)count * (3.0517578e-5f * (f32)game_rand()))];
                    }
                }
            }
            if (anim != 0) {
                stop_with_anim(object, anim);
                object->state_168 = 6;
                goto walked;
            }
        }
        moved = 0;
        if (object != 0) {
            f32 y;
            f32 z;
            f32 x;
            x = object->position_38.x;
            y = object->position_38.y;
            z = object->position_38.z;

            object->position_38.x = x + object->velocity_5C.x;
            object->position_38.y += object->velocity_5C.y;
            object->position_38.z += object->velocity_5C.z;
            actor_publish_collision_transform(object);
            moved = route_actor_probe_move(object, object->rotation_44, &route_actor_probe_offset);
            if (moved == 0) {
                object->position_38.x = x;
                object->position_38.y = y;
                object->position_38.z = z;
                actor_publish_collision_transform(object);
            }
        }
        if (moved == 0) {
            object->state_168 = 3;
        } else if (point_is_behind_direction_xz(&object->position_38, &object->waypoint_104, &object->velocity_5C) != 0) {
            u8 next = next_waypoint(object, object->return_state_21D);

            if (next == 4) {
                object->state_168 = 10;
            } else {
                object->return_state_21D = next;
                object->state_168 = 8;
            }
        }
    walked:
        collide(&object->position_38, HOST(object->collision_1B8));
        if (object->timer_1FE <= 0) {
            object->timer_1FE = 90;
        }
        animate(object);
        break;
    }
    case 3:
        set_idle_anim(object, idle_anim(object));
        {
            f32 zero = 0.0f;

            object->velocity_5C.x = zero;
            object->velocity_5C.y = zero;
            object->velocity_5C.z = zero;
        }
        object->timer_180 = 90;
        object->state_168 = 4;
    case 4: {
        s32 timer;

        animate(object);
        TICK(object->timer_1FE);
        timer = object->timer_180;
        if (timer > 0) {
            timer--;
        }
        object->timer_180 = timer;
        if (timer <= 0) {
            object->active_198 = 0;
            object->state_168 = 5;
        }
        break;
    }
    case 5:
        animate(object);
        TICK(object->timer_1FE);
        if (object->active_198 != 0) {
            if (object->timer_1FE <= 0) {
                u8 anim;

                anim = 0;
                if (3.0517578e-5f * (f32)game_rand() < 0.5f) {
                    anim = 0;
                    if (controller_table_nonempty(object) != 0) {
                        u8 picks[8];
                        u32 count = 0;

                        if (controller_table_nonempty(object) != 0) {
                            s32 limit = WANDERING_ACTOR_MACHINE_ANIMS(WANDERING_ACTOR_MACHINE_CONTROLLER(object))->count - 40;
                            s32 available = limit > 5 ? 5 : limit;
                            if (available > 0) {
                                u8 *list;
                                s32 last;
                                u8 index;

                                last = available + 39;
                                list = picks;
                                for (index = 40, count = 0; index <= last; index++) {
                                    controller = WANDERING_ACTOR_MACHINE_CONTROLLER(object);
                                    if (WANDERING_ACTOR_MACHINE_ANIMS(controller)->entries[index] != 0) {
                                        list[count++] = index;
                                    }
                                }
                            }
                        }
                        if (count != 0) {
                            anim = picks[fn_8025A1A4((f32)count * (3.0517578e-5f * (f32)game_rand()))];
                        }
                    }
                }
                if (anim != 0) {
                    stop_with_anim(object, anim);
                    object->state_168 = 6;
                    break;
                }
            }
            object->timer_1FE = 90;
            object->state_168 = 1;
        }
        break;
    case 6:
        animate(object);
        TICK(object->timer_1FE);
        if (object->active_198 != 0) {
            if (object->timer_1FE <= 0) {
                u8 anim;

                anim = 0;
                if (3.0517578e-5f * (f32)game_rand() < 0.5f) {
                    anim = 0;
                    if (controller_table_nonempty(object) != 0) {
                        u8 picks[8];
                        u32 count = 0;

                        if (controller_table_nonempty(object) != 0) {
                            s32 limit = WANDERING_ACTOR_MACHINE_ANIMS(WANDERING_ACTOR_MACHINE_CONTROLLER(object))->count - 40;
                            s32 available = limit > 5 ? 5 : limit;
                            if (available > 0) {
                                u8 *list;
                                s32 last;
                                u8 index;

                                last = available + 39;
                                list = picks;
                                for (index = 40, count = 0; index <= last; index++) {
                                    controller = WANDERING_ACTOR_MACHINE_CONTROLLER(object);
                                    if (WANDERING_ACTOR_MACHINE_ANIMS(controller)->entries[index] != 0) {
                                        list[count++] = index;
                                    }
                                }
                            }
                        }
                        if (count != 0) {
                            anim = picks[fn_8025A1A4((f32)count * (3.0517578e-5f * (f32)game_rand()))];
                        }
                    }
                }
                if (anim != 0) {
                    stop_with_anim(object, anim);
                    break;
                }
            }
            object->timer_1FE = 90;
            object->state_168 = 1;
        }
        break;
    case 7:
        if (!is_ready(object)) {
            object->state_168 = 10;
            break;
        }
        reset_anim(object, idle_anim(object));
        object->timer_1FE = 90;
        object->state_168 = 8;
    case 8:
        face_waypoint(object, object->return_state_21D);
        object->state_168 = 9;
    case 9: {
        s32 done = 1;

        previous = object->value_254;
        if (object != 0) {
            turn_update(object, &done, previous);
        }
        if (done) {
            if (points_within_xz_distance(&object->position_38, &WANDERING_ACTOR_MACHINE_CONTROLLER(object)->point_44,
                            object->speed_164 * 0.5f) == 0) {
                object->state_168 = 1;
            } else {
                u8 anim;

                object->position_38.x = WANDERING_ACTOR_MACHINE_CONTROLLER(object)->point_44.x;
                object->position_38.y = WANDERING_ACTOR_MACHINE_CONTROLLER(object)->point_44.y;
                object->position_38.z = WANDERING_ACTOR_MACHINE_CONTROLLER(object)->point_44.z;
                anim = 0;
                if (3.0517578e-5f * (f32)game_rand() < 0.5f) {
                    anim = 0;
                    if (controller_table_nonempty(object) != 0) {
                        u8 picks[8];
                        u32 count = 0;

                        if (controller_table_nonempty(object) != 0) {
                            s32 limit = WANDERING_ACTOR_MACHINE_ANIMS(WANDERING_ACTOR_MACHINE_CONTROLLER(object))->count - 45;
                            s32 available = limit > 5 ? 5 : limit;
                            if (available > 0) {
                                u8 *list;
                                s32 last;
                                u8 index;

                                last = available + 44;
                                list = picks;
                                for (index = 45, count = 0; index <= last; index++) {
                                    controller = WANDERING_ACTOR_MACHINE_CONTROLLER(object);
                                    if (WANDERING_ACTOR_MACHINE_ANIMS(controller)->entries[index] != 0) {
                                        list[count++] = index;
                                    }
                                }
                            }
                        }
                        if (count != 0) {
                            anim = picks[fn_8025A1A4((f32)count * (3.0517578e-5f * (f32)game_rand()))];
                        }
                    }
                }
                if (anim == 0) {
                    object->state_168 = 1;
                } else {
                    set_anim(object, anim);
                    object->state_168 = 6;
                }
            }
        }
        break;
    }
    case 10:
    default:
        if (object != 0) {
            controller_table_nonempty(object);
            route_parameter_count_at_least(object, 14);
            if (object != 0) {
                follower_place_beside_ship(object);
                route_object_draw_plain_wrapped(object);
            }
        }
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800F34B0: nonzero when the collision probe lets the owner move along the angles --- */

/* Nonzero when the collision probe lets the owner move along the angles. */
static inline s32 route_actor_probe_allows_move_toward(const RouteActorProbeAllowsOwner *owner, f32 speed, RouteActorProbeAllowsAngles *angles)
{
    s32 moved = 0;

    if (owner != 0) {
        route_actor_move_probe_step.z = speed;
        if (route_actor_probe_move(owner, angles, &route_actor_move_probe_step) != 0) {
            moved = 1;
        }
    }
    return moved;
}

/* Sets *moved when the owner can step in the given quarter-turn direction. */
static inline void try_move(const RouteActorProbeAllowsOwner *owner, int direction_wide, s32 *moved)
{ u8 direction = (u8)direction_wide; /* skies: narrowed on entry, as on PowerPC */
    *moved = 0;
    if (owner != 0 && owner->controller_1C8 != 0) {
        RouteActorProbeAllowsAngles angles;

        actor_record_rotation_angles(owner, &angles);
        angles.y += direction << 15;
        if (route_actor_probe_allows_move_toward(owner, owner->speed_164, &angles)) {
            *moved = 1;
        }
    }
}

/* Point at the given distance from the controller along the angles. */
static inline void offset_point(Vec3f *out, RouteActorProbeAllowsController *controller, RouteActorProbeAllowsAngles *angles, f32 distance)
{
    Vec3f offset;

    if (angles != 0) {
        route_actor_offset_vector.z = distance;
        record_rotate_point_by_angles(&route_actor_offset_vector, &offset, angles->x, angles->y, angles->z);
        out->x = controller->position_44.x + offset.x;
        out->y = 0.0f;
        out->z = controller->position_44.z + offset.z;
    }
}

/* Picks the fallback direction: the opposite of a straight move (0 -> 1,
 * otherwise 0) when the owner is not yet within half a step of that
 * direction's goal point, else the original direction; 2 without an owner. */
static inline s32 pick_next(RouteActorProbeAllowsOwner *owner, int direction_wide, Vec3f *target_out)
{ u8 direction = (u8)direction_wide; /* skies: narrowed on entry, as on PowerPC */
    RouteActorProbeAllowsController *controller;
    s32 result = 2;

    if (owner != 0) {
        u8 next = direction == 0;

        /* Goal point (retail keeps this repeated owner test as a second branch). */
        if (owner != 0) {
            if (route_parameter_count_at_least(owner, 0xE) == 0) {
                target_out->x = owner->position_38.x;
                target_out->y = owner->position_38.y;
                target_out->z = owner->position_38.z;
            } else if (next == 1) {
                target_out->x = ((RouteActorProbeAllowsController *)skies_host_address(owner->controller_1C8))->position_44.x;
                target_out->y = ((RouteActorProbeAllowsController *)skies_host_address(owner->controller_1C8))->position_44.y;
                target_out->z = ((RouteActorProbeAllowsController *)skies_host_address(owner->controller_1C8))->position_44.z;
            } else {
                RouteActorProbeAllowsAngles angles;

                actor_record_rotation_angles(owner, &angles);
                controller = ((RouteActorProbeAllowsController *)skies_host_address(owner->controller_1C8));
                offset_point(target_out, controller, &angles, (f32)((RouteActorProbeAllowsParameters *)skies_host_address(controller->parameters_10))->scale_2C * 4.0f);
            }
        }
        if (points_within_xz_distance(&owner->position_38, target_out, owner->speed_164 / 2.0f) == 0) {
            result = next;
        } else {
            result = direction;
        }
    }
    return result;
}

s32 route_actor_probe_allows(RouteActorProbeAllowsOwner *owner, int direction_wide)
{ u8 direction = (u8)direction_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 result = 2;

    if (owner != 0 && owner->controller_1C8 != 0) {
        s32 moved;

        try_move(owner, direction, &moved);
        if (moved) {
            result = direction;
        } else if ((f32)(s32)game_rand() * 3.0517578e-05f < 0.5f) {
            Vec3f target;
            s32 next = pick_next(owner, direction, &target);

            try_move(owner, next, &moved);
            if (moved) {
                result = next;
            }
        }
    }
    return result;
}

/* --- 0x800F374C: shuttle AI: an actor walking back and forth between two points --- */

/* shuttle_actor_machine: written from the decomp's audited source of 2026-10-02, which had the exact retail size
 * and differed from retail in 3 instruction rows, all register choices. The decomp has since matched the
 * function byte for byte under GC/1.3 (skiesrebuilt-direct 30468a8, src/matching). The match
 * changed which registers the compiler picks and nothing the function does, so this copy needed no change
 * (compared 2026-11-21).
 */
/* shuttle_actor_machine: accepted s32 route_actor_probe_allows
 * prototype; case 6 keeps the s32 result and applies it through turn_to(). 3 differ, exact size.
 * Flags: GC/1.3 -fp_contract on -use_lmw_stmw on -opt nopropagation. */

static inline void set_selection(ShuttleActorMachineOwner *o,int id_wide) { u8 id = (u8)id_wide; /* skies: narrowed on entry, as on PowerPC */
    if(o != 0 && id != o->selected) {
        if(o != 0) { o->selected=id; actor_record_motion_restart(o,o->selected); }
    }
}
static inline void apply_selection(ShuttleActorMachineOwner *o,int id_wide) { u16 id = (u16)id_wide; /* skies: narrowed on entry, as on PowerPC */
    if(o != 0) { o->selected=id; actor_record_motion_restart(o,o->selected); }
}
static inline s32 path_clear(ShuttleActorMachineOwner *o,RouteActorProbeAllowsAngles *angles,f32 speed) {
    s32 clear=0;
    if(o!=0) { route_actor_move_probe_step.z=speed; if(route_actor_probe_move(o,angles,&route_actor_move_probe_step)) clear=1; }
    return clear;
}
static inline void update_collision(Vec3f *position,void *collision) {
    if(position!=0 && collision!=0) ground_floor_position(position,collision);
}
static inline void clear_velocity(ShuttleActorMachineOwner *o) {
    if(o != 0) { o->velocity.x=0.0f; o->velocity.y=0.0f; o->velocity.z=0.0f; }
}
static inline void stop_and_select(ShuttleActorMachineOwner *o,int id_wide) { u8 id = (u8)id_wide; /* skies: narrowed on entry, as on PowerPC */
    if(o != 0) {
        o->velocity.x=0.0f; o->velocity.y=0.0f; o->velocity.z=0.0f;
        set_selection(o,id);
    }
}
static inline void service(ShuttleActorMachineOwner *o) {
    if(o != 0) {
        if(route_parameter_count_at_least(o,14) && ((RouteState *)skies_host_address(((ShuttleActorMachineController *)skies_host_address(o->controller))->state))->service==0) {
            if(o != 0) { follower_place_beside_ship(o); route_object_draw_with_textures(o); }
        } else if(o != 0) { follower_place_beside_ship(o); route_object_draw_by_state(o); }
    }
}
static inline void tick(ShuttleActorMachineOwner *o) {
    s16 t=o->timer;
    if(t>0) --t;
    o->timer=t;
}
static inline void shuttle_actor_machine_offset_point(Vec3f *out,ShuttleActorMachineOwner *o,RouteActorProbeAllowsAngles *angles) {
    ShuttleActorMachineController *c=((ShuttleActorMachineController *)skies_host_address(o->controller));
    f32 distance=4.0f*(f32)((RouteState *)skies_host_address(c->state))->distance;
    Vec3f offset;
    if(angles != 0) {
        route_actor_offset_vector.z=distance;
        record_rotate_point_by_angles(&route_actor_offset_vector,&offset,angles->x,angles->y,angles->z);
        out->x=c->position.x+offset.x; out->y=0.0f; out->z=c->position.z+offset.z;
    }
}
static inline void make_target(ShuttleActorMachineOwner *o,int mode_wide,Vec3f *out) { char mode = (char)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    if(o != 0) {
        if(!route_parameter_count_at_least(o,14)) {
            out->x=o->position.x; out->y=o->position.y; out->z=o->position.z;
        } else if(mode==1) {
            out->x=((ShuttleActorMachineController *)skies_host_address(o->controller))->position.x; out->y=((ShuttleActorMachineController *)skies_host_address(o->controller))->position.y; out->z=((ShuttleActorMachineController *)skies_host_address(o->controller))->position.z;
        } else {
            RouteActorProbeAllowsAngles angles;
            actor_record_rotation_angles(o,&angles);
            shuttle_actor_machine_offset_point(out,o,&angles);
        }
    }
}
static inline void reset_target(ShuttleActorMachineOwner *o) {
    char mode=o->mode;
    if(o!=0) make_target(o,mode,&o->target);
}
static inline s32 heading_clear(ShuttleActorMachineOwner *o,int mode_wide) { u8 mode = (u8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    RouteActorProbeAllowsAngles angles;
    actor_record_rotation_angles(o,&angles); angles.y+=(u32)mode<<15;
    return path_clear(o,&angles,o->speed);
}
static inline s32 route_ready(ShuttleActorMachineOwner *o) {
    s32 ready=0; u8 mode=o->mode;
    if(o!=0 && o->controller!=0) {
        if(heading_clear(o,mode)) ready=1;
    }
    return ready;
}
static inline u8 next_side(ShuttleActorMachineOwner *o,int mode_wide) { char mode = (char)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 chosen=2;
    if(o!=0) {
        Vec3f target;
        u8 next=!mode;
        make_target(o,next,&target);
        if(points_within_xz_distance(&o->position,&target,o->speed*0.5f)==0) chosen=next;
        else chosen=mode;
    }
    return chosen;
}
static inline void face_controller(const ShuttleActorMachineOwner *o,RouteActorProbeAllowsAngles *angles) {
    if(o!=0 && o->controller!=0 && angles!=0) record_rotation_between_points(&o->position,&((ShuttleActorMachineController *)skies_host_address(o->controller))->position,angles);
}
static inline void face_side(ShuttleActorMachineOwner *o,int mode_wide) { char mode = (char)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    if(o!=0 && o->controller!=0) {
        RouteActorProbeAllowsAngles angles;
        if(mode==1) {
            face_controller(o,&angles);
        } else {
            Vec3f target; make_target(o,mode,&target); record_rotation_between_points(&o->position,&target,&angles);
        }
        route_actor_begin_height_move(o,angles.y,0x888,&o->turn_rate);
    }
}
static inline u8 random_selection(ShuttleActorMachineOwner *o,s32 first) {
    u8 id; u8 *list; s32 last; u32 count; u8 result;
    u8 choices[5];
    result=0;
    if(3.0517578e-5f*(f32)game_rand()<0.5f) {
        result=0;
        if(controller_table_nonempty(o)) {
            count=0;
            if(controller_table_nonempty(o)) {
                s32 limit=(s32)(((RouteTable *)skies_host_address(((ShuttleActorMachineController *)skies_host_address(o->controller))->table))->count-first);
                s32 available=limit>5 ? 5 : limit;
                if(available>0) {
                    last=available+first-1; list=choices;
                    for(id=first,count=0;id<=last;id++) {
                        if(((RouteTable *)skies_host_address(((ShuttleActorMachineController *)skies_host_address(o->controller))->table))->entries[id]!=0) list[count++]=id;
                    }
                }
            }
            if(count!=0) result=choices[fn_8025A1A4((f32)count*(3.0517578e-5f*(f32)game_rand()))];
        }
    }
    return result;
}
static inline void turn_to(ShuttleActorMachineOwner *o,int chosen_wide,int lost_wide) { u8 chosen = (u8)chosen_wide; s16 lost = (s16)lost_wide; /* skies: narrowed on entry, as on PowerPC */
    if(chosen==2) o->state=lost;
    else if(o->mode==chosen) { o->timer=90; o->state=1; }
    else { set_selection(o,(u8)o->requested); o->mode=chosen; o->state=8; }
}
/* shuttle_actor_machine: shuttle AI, an actor that walks back and forth between two points
 *
 * Game: the route actor behaviour for task states 5 and 6 (field_npc_route_driver dispatches on the
 *   task's state: 3/4 roaming_actor_machine, 5/6 this, 7/8 the four-waypoint patrol wandering_actor_machine).
 *   The actor paces between its controller's position (side 1) and a point `distance * 4`
 *   ahead of the controller along the actor's facing (side 0). Each leg: probe the heading,
 *   walk until it arrives or is blocked, stop and hold its idle selection for 90 ticks, turn
 *   to face the other side, walk back. Now and then (one time in two when the walk timer
 *   runs out, or on arriving back at side 0) it stops for a random selection from the
 *   controller's table, entries 40..44 on the way and 45..49 on arrival. Which actors in
 *   the game are given this behaviour has not been identified.
 * In: arg, the actor (ShuttleActorMachineOwner). Reads its state (+0x168), side (`mode`, +0x21D), timer,
 *   speed, turn rate, `ready` flag and requested selection, and through `controller`
 *   (+0x1C8) the controller position, the walk distance and the selection table.
 * Out: none.
 * Side effects: advances `state` through its 11 states; writes position, rotation,
 *   velocity, target and target rotation, `angular_step`, `rate`, the timer and the
 *   side; changes the selection (actor_record_motion_restart, which also resets the motion progress);
 *   undoes a move that route_actor_probe_move reports as blocked; updates the collision object
 *   (ground_floor_position); writes the scratch vectors route_actor_move_probe_step.z and route_actor_offset_vector.z; draws
 *   random numbers (game_rand), so it moves the shared random stream. State 10 and any
 *   unknown state release the actor (follower_place_beside_ship, route_object_draw_plain_wrapped).
 * Confirmed: read from code only, not yet watched in a port run or in Dolphin. The decomp
 *   matched this function byte for byte on 2026-11-14 (skiesrebuilt-direct PR #2, commit
 *   30468a86); this copy is the earlier source, which differed from
 *   retail in three register choices and performs the same operations in the same order.
 *   The exact source replaces it when the decomp pin moves.
 */
void shuttle_actor_machine(ShuttleActorMachineOwner *arg) {
    ShuttleActorMachineOwner *o=arg;
    f32 rate;
    if(o==0) return;
    switch(o->state) {
    case 0: {
        s32 valid=o!=0 && controller_table_nonempty(o) && route_parameter_count_at_least(o,14);
        if(!valid) { o->state=10; break; }
        apply_selection(o,o->requested&0xFF);
        o->timer=90; o->mode=0;
        reset_target(o);
        o->state=1;
    }
    case 1: {
        if(!route_ready(o)) { service(o); o->state=3; break; }
        if(o!=0 && &o->rotation!=0) {
            menu_rotate_length_vector(&o->rotation,&o->velocity,o->speed); o->velocity.y=0.0f;
        }
        set_selection(o,(u8)o->requested); o->state=2;
    }
    case 2: {
        u8 id;
        tick(o);
        if(o->timer<=0 && (id=random_selection(o,40))!=0) { stop_and_select(o,id); o->state=6; }
        else {
            s32 clear=0;
            if(o!=0) {
                f32 y=o->position.y,z=o->position.z,x=o->position.x;
                o->position.x+=o->velocity.x; o->position.y+=o->velocity.y; o->position.z+=o->velocity.z;
                actor_publish_collision_transform(o); clear=route_actor_probe_move(o,&o->rotation,&route_actor_probe_offset);
                if(!clear) { o->position.x=x; o->position.y=y; o->position.z=z; actor_publish_collision_transform(o); }
            }
            if(!clear) o->state=3;
            else if(point_is_behind_direction_xz(&o->position,&o->target,&o->velocity)) {
                if(o->mode==0) o->mode=1;
                else {
                    o->mode=0;
                    if(points_within_xz_distance(&o->position,&((ShuttleActorMachineController *)skies_host_address(o->controller))->position,o->speed*0.5f)) {
                        o->position.x=((ShuttleActorMachineController *)skies_host_address(o->controller))->position.x; o->position.y=((ShuttleActorMachineController *)skies_host_address(o->controller))->position.y; o->position.z=((ShuttleActorMachineController *)skies_host_address(o->controller))->position.z;
                    }
                }
                o->state=8;
            }
        }
        update_collision(&o->position,((void *)skies_host_address(o->collision)));
        if(o->timer<=0) o->timer=90;
        service(o); break;
    }
    case 3: {
        u8 id=1; if(o!=0) id=o->idle_id;
        set_selection(o,id); o->velocity.x=0.0f; o->velocity.y=0.0f; o->velocity.z=0.0f; o->wait=90; o->state=4;
    }
    case 4: {
        s32 wait;
        service(o); tick(o); wait=o->wait; if(wait>0) --wait; o->wait=wait;
        if(wait<=0) { o->ready=0; o->state=5; }
        break;
    }
    case 5: {
        u8 id, chosen;
        service(o); tick(o); if(!o->ready) break;
        if(o->timer<=0 && (id=random_selection(o,40))!=0) { stop_and_select(o,id); o->state=6; break; }
        chosen=next_side(o,o->mode);
        if(chosen==2) { o->state=10; break; }
        if(o->mode==chosen) { o->timer=90; o->state=1; break; }
        set_selection(o,(u8)o->requested); o->mode=chosen; o->state=8; break;
    }
    case 6: {
        u8 id;
        service(o); tick(o); if(!o->ready) break;
        if(o->timer<=0 && (id=random_selection(o,40))!=0) { stop_and_select(o,id); break; }
        {
            s32 next=route_actor_probe_allows(o,o->mode);
            turn_to(o,next,3);
        }
        break;
    }
    case 7: {
        s32 valid=o!=0 && controller_table_nonempty(o) && route_parameter_count_at_least(o,14);
        u8 id;
        if(!valid) { o->state=10; break; }
        id=1;
        if(o!=0) id=o->idle_id;
        if(o!=0) {
            if(id!=o->selected) {
                o->selected=id; o->progress=0.0f; o->elapsed=0.0f;
                o->ready=0; o->phase=0; o->selected_value=actor_record_motion_entry(o,id);
            }
            if(o!=0) {
                if(o->previous_value==o->selected_value) o->progress=o->previous_progress;
                else if(!route_parameter_count_at_least(o,14) || ((RouteState *)skies_host_address(((ShuttleActorMachineController *)skies_host_address(o->controller))->state))->service!=0) route_object_clear_draw_state(o);
            }
        }
        o->timer=90; o->state=8;
    }
    case 8:
        face_side(o,o->mode);
        o->state=9;
    case 9: {
        s32 done=1;
        rate=o->turn_rate;
        if(o!=0) {
            if(o!=0) {
                s16 difference; s32 step;
                done=0; o->rotation.y+=o->angular_step;
                step=o->angular_step; difference=o->target_rotation.y-o->rotation.y;
                if((step>0 && difference<=0)||(step<=0 && difference>=0)) {
                    o->rotation.x=o->target_rotation.x; done=1;
                    o->rotation.y=o->target_rotation.y; o->rotation.z=o->target_rotation.z;
                }
            }
            actor_publish_collision_transform(o);
            if(o!=0 && o->angular_step!=0) {
                s32 step=o->angular_step;
                s32 next=(s32)-(0.016666668f*(f32)step-(f32)step);
                if(next==0) next=step; o->angular_step=next;
            }
            service(o); if(done) o->rate=rate;
        }
        if(done) {
            u8 id;
            reset_target(o);
            points_distance_xz(&o->position,&o->target);
            if(o->mode==0 && points_within_xz_distance(&o->position,&((ShuttleActorMachineController *)skies_host_address(o->controller))->position,o->speed*0.5f)) {
                id=random_selection(o,45);
                if(id==0) o->state=1;
                else { set_selection(o,id); o->state=6; }
            } else o->state=1;
        }
        break;
    }
    case 10:
    default:
        if(o!=0) {
            controller_table_nonempty(o); route_parameter_count_at_least(o,14);
            if(o!=0) { follower_place_beside_ship(o); route_object_draw_plain_wrapped(o); }
        }
        break;
    }
}

/* --- 0x800F4BE8: pick a random open direction near one of eight --- */

static inline s32 route_actor_pick_open_direction_probe(RouteActorPickOpenDirectionEntity *entity, RouteActorProbeAllowsAngles *angles, f32 value)
{
    s32 ok = 0;

    if (entity != 0) {
        route_actor_move_probe_step.z = value;
        if (route_actor_probe_move(entity, angles, &route_actor_move_probe_step)) {
            ok = 1;
        }
    }
    return ok;
}

/* The u16 index width is register-evidenced only (a judgment call,
 * as the field_puzzle_lead_plan_wander helpers). */
static inline void route_actor_pick_open_direction_collect(u8 *slots, u8 *candidates, int index_wide, int tolerance_wide, s32 *count)
{ unsigned short index = (unsigned short)index_wide; u8 tolerance = (u8)tolerance_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 *slot = slots;
    s32 i;
    u32 collected;

    if (slots != 0 && candidates != 0) {
        i = 0;
        collected = 0;
        for (; i < 8; i++, slot++) {
            double difference = __fabs((f32)(*slot - index));
            u32 step = fn_8025A1A4((f32)difference) & 7;
            if (step > 4) {
                step = 8 - step;
            }
            if (step <= tolerance) {
                u32 n = collected;
                collected = n + 1;
                candidates[n] = *slot;
            }
        }
    }
    *count = collected & 0xFF;
}

static inline u8 route_actor_pick_open_direction_choose(int index_wide, int tolerance_wide)
{ u8 index = (u8)index_wide; u8 tolerance = (u8)tolerance_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 candidates[8];
    u8 slots[8];
    u32 pick;
    u8 picked;
    s32 count;

    slots[0] = 0;
    slots[1] = 1;
    slots[2] = 2;
    slots[3] = 3;
    slots[4] = 4;
    slots[5] = 5;
    slots[6] = 6;
    slots[7] = 7;
    route_actor_pick_open_direction_collect(slots, candidates, index, tolerance, &count);
    picked = 8;
    if (candidates != 0) {
        pick = fn_8025A1A4((f32)((u8)count + 1) * (3.0517578e-5f * (f32)game_rand()));
        if (pick < (u8)count) {
            picked = candidates[pick];
        } else {
            picked = 8;
        }
    }
    return picked;
}

static inline s32 route_actor_pick_open_direction_face(RouteActorPickOpenDirectionEntity *entity, int octant_wide)
{ u8 octant = (u8)octant_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 ok = 0;
    RouteActorProbeAllowsAngles angles;

    if (entity != 0 && entity->inner_1C8 != 0) {
        actor_record_rotation_angles(entity, &angles);
        angles.y += octant << 13;
        if (route_actor_pick_open_direction_probe(entity, &angles, entity->field_164)) {
            ok = 1;
        }
    }
    return ok;
}

/*
 * route_actor_pick_open_direction: pick a random open direction near one of eight.
 *
 * Game: chooses at random among the eight directions within a tolerance of the given one (or
 *   none), and accepts it only when a move that way from the actor's facing is not blocked.
 * In: the actor, direction 0 to 7, tolerance (8-bit).
 * Out: the direction, or 8 for none.
 * Side effects: draws random numbers.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
u8 route_actor_pick_open_direction(RouteActorPickOpenDirectionEntity *entity, int index_wide, int tolerance_wide)
{ u8 index = (u8)index_wide; u8 tolerance = (u8)tolerance_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 picked;
    u8 result = 8;

    if (entity != 0 && entity->inner_1C8 != 0 && index < 8) {
        picked = route_actor_pick_open_direction_choose(index, tolerance);
        result = picked;
        if (picked != 8 && !route_actor_pick_open_direction_face(entity, picked)) {
            result = 8;
        }
    }
    return result;
}

/* --- 0x800F4E08: pick a random open direction next to one of eight --- */

static inline s32 route_actor_pick_open_direction_adjacent_probe(RouteActorPickOpenDirectionEntity *entity, RouteActorProbeAllowsAngles *angles, f32 value)
{
    s32 ok = 0;

    if (entity != 0) {
        route_actor_move_probe_step.z = value;
        if (route_actor_probe_move(entity, angles, &route_actor_move_probe_step)) {
            ok = 1;
        }
    }
    return ok;
}

/* The u16 index width is register-evidenced only (a judgment call,
 * as the field_puzzle_lead_plan_wander helpers). */
static inline void route_actor_pick_open_direction_adjacent_collect(u8 *slots, u8 *candidates, int index_wide, s32 *count)
{ unsigned short index = (unsigned short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 *slot = slots;
    s32 i;
    u32 collected;

    *count = 8;
    if (3.0517578e-5f * (f32)game_rand() < 0.9f) {
        if (slots != 0 && candidates != 0) {
            i = 0;
            collected = 0;
            for (; i < 8; i++, slot++) {
                double difference = __fabs((f32)(*slot - index));
                u32 step = fn_8025A1A4((f32)difference) & 7;
                if (step > 4) {
                    step = 8 - step;
                }
                if (step <= 1) {
                    u32 n = collected;
                    collected = n + 1;
                    candidates[n] = *slot;
                }
            }
        }
        *count = collected & 0xFF;
    }
}

/*
 * route_actor_pick_open_direction_adjacent: pick a random open direction next to one of eight.
 *
 * Game: as route_actor_pick_open_direction with a tolerance of one step, tried only half the time.
 * In: the actor, direction 0 to 7.
 * Out: the direction, or 8 for none.
 * Side effects: draws random numbers.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
u8 route_actor_pick_open_direction_adjacent(RouteActorPickOpenDirectionEntity *entity, int index_wide)
{ u8 index = (u8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 slots[8];
    u8 candidates[8];
    u8 picked;
    s32 count;
    u32 pick;
    s32 ok;
    u8 result = 8;
    RouteActorProbeAllowsAngles angles;

    if (entity != 0 && entity->inner_1C8 != 0 && index < 8) {
        slots[0] = 0;
        slots[1] = 1;
        slots[2] = 2;
        slots[3] = 3;
        slots[4] = 4;
        slots[5] = 5;
        slots[6] = 6;
        slots[7] = 7;
        route_actor_pick_open_direction_adjacent_collect(slots, candidates, index, &count);
        picked = 8;
        if (candidates != 0) {
            pick = fn_8025A1A4((f32)((u8)count + 1) * (3.0517578e-5f * (f32)game_rand()));
            if (pick < (u8)count) {
                picked = candidates[pick];
            } else {
                picked = 8;
            }
        }
        result = picked;
        if (picked != 8) {
            ok = 0;
            if (entity != 0 && entity->inner_1C8 != 0) {
                actor_record_rotation_angles(entity, &angles);
                angles.y += picked << 13;
                if (route_actor_pick_open_direction_adjacent_probe(entity, &angles, entity->field_164)) {
                    ok = 1;
                }
            }
            if (!ok) {
                result = 8;
            }
        }
    }
    return result;
}

/* --- 0x800F5064: choose a roaming route actor's next move --- */

#define ROAMING_ACTOR_CHOOSE_MOVE_CONTROLLER(owner) ((RoamingActorChooseMoveController *)HOST((owner)->controller_1C8))

#define ROAMING_ACTOR_CHOOSE_MOVE_SETTINGS(controller) ((RoamingActorChooseMoveSettings *)HOST((controller)->settings_10))

#define ROAMING_ACTOR_CHOOSE_MOVE_TABLE(controller) ((RoamingActorChooseMoveRouteTable *)HOST((controller)->table_1C))

/*
 * Departure from the decomp: the
 * actor (a 0x270-byte payload) keeps its retail layout, so its field record slot
 * (+0x1C8) is a guest address (guest.h), read through HOST(), and the timers, heading
 * and bytes after it stay at their retail offsets. The record's parameter list
 * (+0x10) and chunk list (+0x1C, {count, guest-address entries}) are guest addresses
 * too (model_data.h), and its position stays at retail +0x44. The unprototyped
 * block-scope route_actor_pick_open_direction_adjacent declaration is dropped, as the build transform does.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Returns the actor's next movement state: back at its record's point it turns to
 * its heading (7); after the wait, half the time, a random chunk-entry animation
 * (entries 40..44, state 0x12); once moved four units and beyond four parameter-11
 * units of the point, a turn towards a free octant near it (route_actor_pick_open_direction); after
 * sixteen units (or when forced) a step towards the point when route_actor_probe_move finds it
 * free, else a turn to a free octant near it (route_actor_pick_open_direction_adjacent); otherwise its state.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline void roaming_actor_choose_move_collect_routes(RoamingActorChooseMoveOwner *owner, u8 *routes, u32 *count)
{
    s32 limit;
    s32 available;
    u8 index;
    s32 last;
    RoamingActorChooseMoveController *controller;
    u8 *cursor;
    u32 found;

    found = 0;
    if (controller_table_nonempty(owner) != 0) {
        available = ROAMING_ACTOR_CHOOSE_MOVE_TABLE(ROAMING_ACTOR_CHOOSE_MOVE_CONTROLLER(owner))->count_00 - 0x28;
        limit = available > 5 ? 5 : available;
        if (limit > 0) {
            last = limit + 0x27;
            cursor = routes;
            for (index = 0x28, found = 0; index <= last; index++) {
                controller = ROAMING_ACTOR_CHOOSE_MOVE_CONTROLLER(owner);
                if (ROAMING_ACTOR_CHOOSE_MOVE_TABLE(controller)->routes_04[index] != 0) {
                    cursor[found++] = index;
                }
            }
        }
    }
    *count = found;
}

static inline u8 roaming_actor_choose_move_random_route(RoamingActorChooseMoveOwner *owner)
{
    u8 routes[8];
    u32 count;
    u8 route;

    route = 0;
    if (controller_table_nonempty(owner) != 0) {
        roaming_actor_choose_move_collect_routes(owner, routes, &count);
        if (count != 0) {
            route = routes[fn_8025A1A4((f32)count * (1.0f / 32768.0f * game_rand()))];
        }
    }
    return route;
}

static inline void roaming_actor_choose_move_store_route(RoamingActorChooseMoveOwner *owner, int route_wide)
{
    u16 route = (u16)route_wide; /* skies: narrowed on entry, as on PowerPC */
    if (owner != 0) {
        owner->route_170 = route;
        ((void (*)(RoamingActorChooseMoveOwner *, int))actor_record_motion_restart)(owner, owner->route_170);
    }
}

static inline void roaming_actor_choose_move_set_route(RoamingActorChooseMoveOwner *owner, s32 route)
{
    if (owner != 0 && route != owner->route_170) {
        roaming_actor_choose_move_store_route(owner, route);
    }
}

static inline void roaming_actor_choose_move_restart(RoamingActorChooseMoveOwner *owner, int route_wide)
{
    u16 route = (u16)route_wide; /* skies: narrowed on entry, as on PowerPC */
    if (owner != 0) {
        owner->velocity_x_5C = 0.0f;
        owner->velocity_y_60 = 0.0f;
        owner->velocity_z_64 = 0.0f;
        owner->previous_104.x = owner->position_38.x;
        owner->previous_104.y = owner->position_38.y;
        owner->previous_104.z = owner->position_38.z;
        roaming_actor_choose_move_set_route(owner, route);
    }
}

static inline s32 roaming_actor_choose_move_outside(RoamingActorChooseMoveOwner *owner)
{
    struct RouteLimitQuery {
        s32 ready;
        s32 chase;
    } query;

    query.chase = 1;
    if (owner != 0) {
        query.chase = 0;
        query.ready = 0;
        if (route_parameter_count_at_least(owner, 14) != 0) {
            if (0.0f != 4.0f * (f32)ROAMING_ACTOR_CHOOSE_MOVE_SETTINGS(ROAMING_ACTOR_CHOOSE_MOVE_CONTROLLER(owner))->radius_2C) {
                query.ready = 1;
            }
        }
        if (query.ready != 0) {
            if (points_distance(&owner->position_38, &ROAMING_ACTOR_CHOOSE_MOVE_CONTROLLER(owner)->target_44) >=
                4.0f * (f32)ROAMING_ACTOR_CHOOSE_MOVE_SETTINGS(ROAMING_ACTOR_CHOOSE_MOVE_CONTROLLER(owner))->radius_2C) {
                query.chase = 1;
            }
        }
    }
    return query.chase;
}

static inline u8 roaming_actor_choose_move_sector(RoamingActorChooseMoveOwner *owner, s32 angle)
{
    RouteActorProbeAllowsAngles angles;
    s32 sector;
    u8 result;

    result = 0;
    if (owner != 0) {
        actor_record_rotation_angles(owner, &angles);
        sector = (s8)(((angle - angles.y + 0x1000) / 0x2000) % 8);
        if (sector < 0) {
            sector += 8;
        }
        result = sector;
    }
    return result;
}

static inline void roaming_actor_choose_move_direction(RoamingActorChooseMoveOwner *owner, RoamingActorChooseMoveController *controller,
                                         RouteActorProbeAllowsAngles *angles)
{
    if (owner != 0 && controller != 0 && angles != 0) {
        record_rotation_between_points(&owner->position_38, &controller->target_44, angles);
    }
}

static inline u8 roaming_actor_choose_move_target_sector(RoamingActorChooseMoveOwner *owner, RoamingActorChooseMoveController *controller)
{
    RouteActorProbeAllowsAngles angles;
    s32 angle;
    u8 result;

    result = 0;
    if (owner != 0) {
        roaming_actor_choose_move_direction(owner, controller, &angles);
        angle = angles.y;
        result = roaming_actor_choose_move_sector(owner, angle);
    }
    return result;
}

static inline s32 roaming_actor_choose_move_sector_angle(RoamingActorChooseMoveOwner *owner, int sector_wide)
{
    u8 sector = (u8)sector_wide; /* skies: narrowed on entry, as on PowerPC */
    RouteActorProbeAllowsAngles angles;
    s32 result;

    result = 0;
    if (owner != 0) {
        actor_record_rotation_angles(owner, &angles);
        result = angles.y + (sector << 13);
        result %= 0x10000;
    }
    return result;
}

static inline u16 roaming_actor_choose_move_turn(RoamingActorChooseMoveOwner *owner, s32 choice, int mode_wide)
{
    u8 mode = (u8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    struct TurnState {
        u16 state;
        u8 sector;
    } turn;

    turn.state = 0x15;
    if (owner != 0) {
        turn.sector = choice;
        if (turn.sector == 8) {
            turn.state = mode + 2;
        } else if (owner->heading_218 != roaming_actor_choose_move_sector_angle(owner, turn.sector)) {
            owner->heading_218 = roaming_actor_choose_move_sector_angle(owner, turn.sector);
            owner->turn_21D = mode;
            turn.state = 7;
        } else {
            turn.state = mode;
        }
    }
    return turn.state;
}

static inline void roaming_actor_choose_move_look(RoamingActorChooseMoveOwner *owner, RouteActorProbeAllowsAngles *angles)
{
    if (owner != 0 && owner->controller_1C8 != 0 && angles != 0) {
        record_rotation_between_points(&owner->position_38, &ROAMING_ACTOR_CHOOSE_MOVE_CONTROLLER(owner)->target_44, angles);
    }
}

static inline s32 roaming_actor_choose_move_chase_target(RoamingActorChooseMoveOwner *owner)
{
    s32 result;

    result = 8;
    if (owner != 0 && owner->controller_1C8 != 0) {
        result = route_actor_pick_open_direction(owner, roaming_actor_choose_move_target_sector(owner, ROAMING_ACTOR_CHOOSE_MOVE_CONTROLLER(owner)), 1);
    }
    return result;
}

static inline s32 roaming_actor_choose_move_retreat_target(RoamingActorChooseMoveOwner *owner)
{
    /* skies: unprototyped route_actor_pick_open_direction_adjacent() dropped */
    s32 result;

    result = 8;
    if (owner != 0 && owner->controller_1C8 != 0) {
        result = ((u8 (*)(RoamingActorChooseMoveOwner *, u8))route_actor_pick_open_direction_adjacent)(owner, roaming_actor_choose_move_target_sector(owner, ROAMING_ACTOR_CHOOSE_MOVE_CONTROLLER(owner)));
    }
    return result;
}

static inline u8 roaming_actor_choose_move_wander(RoamingActorChooseMoveOwner *owner)
{
    u8 route;

    route = 0;
    if (1.0f / 32768.0f * game_rand() < 0.5f) {
        route = roaming_actor_choose_move_random_route(owner);
    }
    return route;
}

u16 roaming_actor_choose_move(RoamingActorChooseMoveOwner *owner, s32 force)
{
    f32 distance;
    RouteActorProbeAllowsAngles angles;
    u8 route;
    s32 chase;
    u16 result;

    result = 0x15;
    if (owner != 0) {
        distance = points_distance(&owner->position_38, &owner->previous_104);
        if (points_within_xz_distance(&owner->position_38, &ROAMING_ACTOR_CHOOSE_MOVE_CONTROLLER(owner)->target_44, owner->radius_164 / 2.0f) != 0) {
            owner->position_38.x = ROAMING_ACTOR_CHOOSE_MOVE_CONTROLLER(owner)->target_44.x;
            owner->position_38.y = ROAMING_ACTOR_CHOOSE_MOVE_CONTROLLER(owner)->target_44.y;
            owner->position_38.z = ROAMING_ACTOR_CHOOSE_MOVE_CONTROLLER(owner)->target_44.z;
            actor_record_rotation_angles(owner, &angles);
            owner->heading_218 = angles.y;
            owner->turn_21D = 0x13;
            return 7;
        }
        if (owner->wait_1FE <= 0) {
            route = roaming_actor_choose_move_wander(owner);
            if (route != 0) {
                roaming_actor_choose_move_restart(owner, route);
                return 0x12;
            }
        }
        if (distance >= 4.0f) {
            chase = roaming_actor_choose_move_outside(owner);
            if (chase != 0) {
                result = roaming_actor_choose_move_turn(owner, roaming_actor_choose_move_chase_target(owner), 9);
                return result;
            }
        }
        if (force != 0 || distance >= 16.0f) {
            roaming_actor_probe_step.z = owner->radius_164;
            roaming_actor_choose_move_look(owner, &angles);
            if (route_actor_probe_move(owner, &angles, &roaming_actor_probe_step) != 0) {
                owner->heading_218 = angles.y;
                owner->turn_21D = 0xE;
                result = 7;
            } else {
                result = roaming_actor_choose_move_turn(owner, roaming_actor_choose_move_retreat_target(owner), 0xE);
                return result;
            }
        } else {
            result = owner->state_168;
        }
    }
    return result;
}

/* --- 0x800F5704: choose a route actor's next move --- */

#define ROUTE_ACTOR_CHOOSE_MOVE_CONTROLLER(owner) ((RoamingActorChooseMoveController *)HOST((owner)->controller_1C8))

#define ROUTE_ACTOR_CHOOSE_MOVE_SETTINGS(controller) ((RoamingActorChooseMoveSettings *)HOST((controller)->settings_10))

#define ROUTE_ACTOR_CHOOSE_MOVE_TABLE(controller) ((RoamingActorChooseMoveRouteTable *)HOST((controller)->table_1C))

/*
 * Departure from the decomp: the
 * actor (a 0x270-byte payload) keeps its retail layout, so its field record slot
 * (+0x1C8) is a guest address (guest.h), read through HOST(), and the timers, heading
 * and bytes after it stay at their retail offsets. The record's parameter list
 * (+0x10) and chunk list (+0x1C, {count, guest-address entries}) are guest addresses
 * too (model_data.h), and its position stays at retail +0x44.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Returns the actor's next movement state: after the wait, half the time, a random
 * chunk-entry animation (entries 40..44, state 0xD); after four units (or when
 * forced) a turn towards a free octant near the record's point when beyond four
 * parameter-11 units of it (route_actor_pick_open_direction), else to a free octant near its heading
 * (route_actor_pick_open_direction_adjacent); otherwise its state.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline void route_actor_choose_move_collect_routes(RouteActorChooseMoveOwner *owner, u8 *routes, u32 *count)
{
    s32 limit;
    s32 available;
    u8 index;
    s32 last;
    RoamingActorChooseMoveController *controller;
    u8 *cursor;
    u32 found;

    found = 0;
    if (controller_table_nonempty(owner) != 0) {
        available = ROUTE_ACTOR_CHOOSE_MOVE_TABLE(ROUTE_ACTOR_CHOOSE_MOVE_CONTROLLER(owner))->count_00 - 0x28;
        limit = available > 5 ? 5 : available;
        if (limit > 0) {
            last = limit + 0x27;
            cursor = routes;
            for (index = 0x28, found = 0; index <= last; index++) {
                controller = ROUTE_ACTOR_CHOOSE_MOVE_CONTROLLER(owner);
                if (ROUTE_ACTOR_CHOOSE_MOVE_TABLE(controller)->routes_04[index] != 0) {
                    cursor[found++] = index;
                }
            }
        }
    }
    *count = found;
}

static inline u8 route_actor_choose_move_random_route(RouteActorChooseMoveOwner *owner)
{
    u8 routes[8];
    u32 count;
    u8 route;

    route = 0;
    if (controller_table_nonempty(owner) != 0) {
        route_actor_choose_move_collect_routes(owner, routes, &count);
        if (count != 0) {
            route = routes[fn_8025A1A4((f32)count * (1.0f / 32768.0f * game_rand()))];
        }
    }
    return route;
}

static inline void route_actor_choose_move_store_route(RouteActorChooseMoveOwner *owner, int route_wide)
{
    u16 route = (u16)route_wide; /* skies: narrowed on entry, as on PowerPC */
    if (owner != 0) {
        owner->route_170 = route;
        ((void (*)(RouteActorChooseMoveOwner *, int))actor_record_motion_restart)(owner, owner->route_170);
    }
}

static inline void route_actor_choose_move_set_route(RouteActorChooseMoveOwner *owner, s32 route)
{
    if (owner != 0 && route != owner->route_170) {
        route_actor_choose_move_store_route(owner, route);
    }
}

static inline void route_actor_choose_move_restart(RouteActorChooseMoveOwner *owner, int route_wide)
{
    u16 route = (u16)route_wide; /* skies: narrowed on entry, as on PowerPC */
    if (owner != 0) {
        owner->velocity_x_5C = 0.0f;
        owner->velocity_y_60 = 0.0f;
        owner->velocity_z_64 = 0.0f;
        owner->previous_104.x = owner->position_38.x;
        owner->previous_104.y = owner->position_38.y;
        owner->previous_104.z = owner->position_38.z;
        route_actor_choose_move_set_route(owner, route);
    }
}

static inline s32 route_actor_choose_move_outside(RouteActorChooseMoveOwner *owner)
{
    struct RouteLimitQuery {
        s32 ready;
        s32 chase;
    } query;

    query.chase = 1;
    if (owner != 0) {
        query.chase = 0;
        query.ready = 0;
        if (route_parameter_count_at_least(owner, 14) != 0) {
            if (0.0f != 4.0f * (f32)ROUTE_ACTOR_CHOOSE_MOVE_SETTINGS(ROUTE_ACTOR_CHOOSE_MOVE_CONTROLLER(owner))->radius_2C) {
                query.ready = 1;
            }
        }
        if (query.ready != 0) {
            if (points_distance(&owner->position_38, &ROUTE_ACTOR_CHOOSE_MOVE_CONTROLLER(owner)->target_44) >=
                4.0f * (f32)ROUTE_ACTOR_CHOOSE_MOVE_SETTINGS(ROUTE_ACTOR_CHOOSE_MOVE_CONTROLLER(owner))->radius_2C) {
                query.chase = 1;
            }
        }
    }
    return query.chase;
}

static inline u8 route_actor_choose_move_sector(RouteActorChooseMoveOwner *owner, s32 angle)
{
    RouteActorProbeAllowsAngles angles;
    s32 sector;
    u8 result;

    result = 0;
    if (owner != 0) {
        actor_record_rotation_angles(owner, &angles);
        sector = (s8)(((angle - angles.y + 0x1000) / 0x2000) % 8);
        if (sector < 0) {
            sector += 8;
        }
        result = sector;
    }
    return result;
}

static inline void route_actor_choose_move_direction(RouteActorChooseMoveOwner *owner, RoamingActorChooseMoveController *controller,
                                         RouteActorProbeAllowsAngles *angles)
{
    if (owner != 0 && controller != 0 && angles != 0) {
        record_rotation_between_points(&owner->position_38, &controller->target_44, angles);
    }
}

static inline u8 route_actor_choose_move_target_sector(RouteActorChooseMoveOwner *owner, RoamingActorChooseMoveController *controller)
{
    RouteActorProbeAllowsAngles angles;
    s32 angle;
    u8 result;

    result = 0;
    if (owner != 0) {
        route_actor_choose_move_direction(owner, controller, &angles);
        angle = angles.y;
        result = route_actor_choose_move_sector(owner, angle);
    }
    return result;
}

static inline s32 route_actor_choose_move_sector_angle(RouteActorChooseMoveOwner *owner, int sector_wide)
{
    u8 sector = (u8)sector_wide; /* skies: narrowed on entry, as on PowerPC */
    RouteActorProbeAllowsAngles angles;
    s32 result;

    result = 0;
    if (owner != 0) {
        actor_record_rotation_angles(owner, &angles);
        result = angles.y + (sector << 13);
        result %= 0x10000;
    }
    return result;
}

static inline u16 route_actor_choose_move_turn(RouteActorChooseMoveOwner *owner, s32 choice, int mode_wide)
{
    u8 mode = (u8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    struct TurnState {
        u16 state;
        u8 sector;
    } turn;

    turn.state = 0x15;
    if (owner != 0) {
        turn.sector = choice;
        if (turn.sector == 8) {
            turn.state = mode + 2;
        } else if (owner->heading_218 != route_actor_choose_move_sector_angle(owner, turn.sector)) {
            owner->heading_218 = route_actor_choose_move_sector_angle(owner, turn.sector);
            owner->turn_21D = mode;
            turn.state = 7;
        } else {
            turn.state = mode;
        }
    }
    return turn.state;
}

static inline s32 route_actor_choose_move_chase_target(RouteActorChooseMoveOwner *owner)
{
    s32 result;

    result = 8;
    if (owner != 0 && owner->controller_1C8 != 0) {
        result = route_actor_pick_open_direction(owner, route_actor_choose_move_target_sector(owner, ROUTE_ACTOR_CHOOSE_MOVE_CONTROLLER(owner)), 1);
    }
    return result;
}

static inline u8 route_actor_choose_move_wander(RouteActorChooseMoveOwner *owner)
{
    u8 route;

    route = 0;
    if (1.0f / 32768.0f * game_rand() < 0.5f) {
        route = route_actor_choose_move_random_route(owner);
    }
    return route;
}

u16 route_actor_choose_move(RouteActorChooseMoveOwner *owner, s32 force)
{
    f32 distance;
    u8 route;
    s32 chase;
    u16 result;

    result = 0x15;
    if (owner != 0) {
        distance = points_distance(&owner->position_38, &owner->previous_104);
        if (owner->wait_1FE <= 0) {
            route = route_actor_choose_move_wander(owner);
            if (route != 0) {
                route_actor_choose_move_restart(owner, route);
                return 0xD;
            }
        }
        if (force != 0 || distance >= 4.0f) {
            chase = route_actor_choose_move_outside(owner);
            if (chase != 0) {
                result = route_actor_choose_move_turn(owner, route_actor_choose_move_chase_target(owner), 9);
            } else {
                result = route_actor_choose_move_turn(owner, ((u8 (*)(RouteActorChooseMoveOwner *, u8))route_actor_pick_open_direction_adjacent)(owner, route_actor_choose_move_sector(owner, owner->heading_218)), 2);
            }
        } else {
            result = owner->state_168;
        }
    }
    return result;
}

/* --- 0x800F5C6C: choose a route actor's next move, with the retreat roll --- */

#define ROUTE_ACTOR_CHOOSE_MOVE_RETREAT_CONTROLLER(owner) ((RoamingActorChooseMoveController *)HOST((owner)->controller_1C8))

#define ROUTE_ACTOR_CHOOSE_MOVE_RETREAT_SETTINGS(controller) ((RoamingActorChooseMoveSettings *)HOST((controller)->settings_10))

#define ROUTE_ACTOR_CHOOSE_MOVE_RETREAT_TABLE(controller) ((RoamingActorChooseMoveRouteTable *)HOST((controller)->table_1C))

/*
 * Departure from the decomp: the
 * actor (a 0x270-byte payload) keeps its retail layout, so its field record slot
 * (+0x1C8) is a guest address (guest.h), read through HOST(), and the timers, heading
 * and bytes after it stay at their retail offsets. The record's parameter list
 * (+0x10) and chunk list (+0x1C, {count, guest-address entries}) are guest addresses
 * too (model_data.h), and its position stays at retail +0x44. The unprototyped
 * block-scope route_actor_pick_open_direction_adjacent declaration is dropped, as the build transform does.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Returns the actor's next movement state: after the wait, half the time, a random
 * chunk-entry animation (entries 40..44, state 6); after four units, beyond four
 * parameter-11 units of the record's point, a turn towards a free octant near it
 * (route_actor_pick_open_direction); when +0x200 runs out, half the time and with an animation among
 * entries 45..49, a turn to a free octant near the point (route_actor_pick_open_direction_adjacent, +0x200 = 300);
 * after sixteen units (or when forced) a turn to a free octant near its heading;
 * otherwise its state.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline void route_actor_choose_move_retreat_collect_routes(RouteActorChooseMoveRetreatOwner *owner, u8 *routes, u32 *count)
{
    s32 limit;
    s32 available;
    u8 index;
    s32 last;
    RoamingActorChooseMoveController *controller;
    u8 *cursor;
    u32 found;

    found = 0;
    if (controller_table_nonempty(owner) != 0) {
        available = ROUTE_ACTOR_CHOOSE_MOVE_RETREAT_TABLE(ROUTE_ACTOR_CHOOSE_MOVE_RETREAT_CONTROLLER(owner))->count_00 - 0x28;
        limit = available > 5 ? 5 : available;
        if (limit > 0) {
            last = limit + 0x27;
            cursor = routes;
            for (index = 0x28, found = 0; index <= last; index++) {
                controller = ROUTE_ACTOR_CHOOSE_MOVE_RETREAT_CONTROLLER(owner);
                if (ROUTE_ACTOR_CHOOSE_MOVE_RETREAT_TABLE(controller)->routes_04[index] != 0) {
                    cursor[found++] = index;
                }
            }
        }
    }
    *count = found;
}

static inline u8 route_actor_choose_move_retreat_random_route(RouteActorChooseMoveRetreatOwner *owner)
{
    u8 routes[8];
    u32 count;
    u8 route;

    route = 0;
    if (controller_table_nonempty(owner) != 0) {
        route_actor_choose_move_retreat_collect_routes(owner, routes, &count);
        if (count != 0) {
            route = routes[fn_8025A1A4((f32)count * (1.0f / 32768.0f * game_rand()))];
        }
    }
    return route;
}

static inline void route_actor_choose_move_retreat_store_route(RouteActorChooseMoveRetreatOwner *owner, int route_wide)
{
    u16 route = (u16)route_wide; /* skies: narrowed on entry, as on PowerPC */
    if (owner != 0) {
        owner->route_170 = route;
        ((void (*)(RouteActorChooseMoveRetreatOwner *, int))actor_record_motion_restart)(owner, owner->route_170);
    }
}

static inline void route_actor_choose_move_retreat_set_route(RouteActorChooseMoveRetreatOwner *owner, s32 route)
{
    if (owner != 0 && route != owner->route_170) {
        route_actor_choose_move_retreat_store_route(owner, route);
    }
}

static inline void route_actor_choose_move_retreat_restart(RouteActorChooseMoveRetreatOwner *owner, int route_wide)
{
    u16 route = (u16)route_wide; /* skies: narrowed on entry, as on PowerPC */
    if (owner != 0) {
        owner->velocity_x_5C = 0.0f;
        owner->velocity_y_60 = 0.0f;
        owner->velocity_z_64 = 0.0f;
        owner->previous_104.x = owner->position_38.x;
        owner->previous_104.y = owner->position_38.y;
        owner->previous_104.z = owner->position_38.z;
        route_actor_choose_move_retreat_set_route(owner, route);
    }
}

static inline s32 route_actor_choose_move_retreat_outside(RouteActorChooseMoveRetreatOwner *owner)
{
    struct RouteLimitQuery {
        s32 ready;
        s32 chase;
    } query;

    query.chase = 1;
    if (owner != 0) {
        query.chase = 0;
        query.ready = 0;
        if (route_parameter_count_at_least(owner, 14) != 0) {
            if (0.0f != 4.0f * (f32)ROUTE_ACTOR_CHOOSE_MOVE_RETREAT_SETTINGS(ROUTE_ACTOR_CHOOSE_MOVE_RETREAT_CONTROLLER(owner))->radius_2C) {
                query.ready = 1;
            }
        }
        if (query.ready != 0) {
            if (points_distance(&owner->position_38, &ROUTE_ACTOR_CHOOSE_MOVE_RETREAT_CONTROLLER(owner)->target_44) >=
                4.0f * (f32)ROUTE_ACTOR_CHOOSE_MOVE_RETREAT_SETTINGS(ROUTE_ACTOR_CHOOSE_MOVE_RETREAT_CONTROLLER(owner))->radius_2C) {
                query.chase = 1;
            }
        }
    }
    return query.chase;
}

static inline u8 route_actor_choose_move_retreat_sector(RouteActorChooseMoveRetreatOwner *owner, s32 angle)
{
    RouteActorProbeAllowsAngles angles;
    s32 sector;
    u8 result;

    result = 0;
    if (owner != 0) {
        actor_record_rotation_angles(owner, &angles);
        sector = (s8)(((angle - angles.y + 0x1000) / 0x2000) % 8);
        if (sector < 0) {
            sector += 8;
        }
        result = sector;
    }
    return result;
}

static inline void route_actor_choose_move_retreat_direction(RouteActorChooseMoveRetreatOwner *owner, RoamingActorChooseMoveController *controller,
                                         RouteActorProbeAllowsAngles *angles)
{
    if (owner != 0 && controller != 0 && angles != 0) {
        record_rotation_between_points(&owner->position_38, &controller->target_44, angles);
    }
}

static inline u8 route_actor_choose_move_retreat_target_sector(RouteActorChooseMoveRetreatOwner *owner, RoamingActorChooseMoveController *controller)
{
    RouteActorProbeAllowsAngles angles;
    s32 angle;
    u8 result;

    result = 0;
    if (owner != 0) {
        route_actor_choose_move_retreat_direction(owner, controller, &angles);
        angle = angles.y;
        result = route_actor_choose_move_retreat_sector(owner, angle);
    }
    return result;
}

static inline s32 route_actor_choose_move_retreat_sector_angle(RouteActorChooseMoveRetreatOwner *owner, int sector_wide)
{
    u8 sector = (u8)sector_wide; /* skies: narrowed on entry, as on PowerPC */
    RouteActorProbeAllowsAngles angles;
    s32 result;

    result = 0;
    if (owner != 0) {
        actor_record_rotation_angles(owner, &angles);
        result = angles.y + (sector << 13);
        result %= 0x10000;
    }
    return result;
}

static inline u16 route_actor_choose_move_retreat_turn(RouteActorChooseMoveRetreatOwner *owner, s32 choice, int mode_wide)
{
    u8 mode = (u8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    struct TurnState {
        u16 state;
        u8 sector;
    } turn;

    turn.state = 0x15;
    if (owner != 0) {
        turn.sector = choice;
        if (turn.sector == 8) {
            turn.state = mode + 2;
        } else if (owner->heading_218 != route_actor_choose_move_retreat_sector_angle(owner, turn.sector)) {
            owner->heading_218 = route_actor_choose_move_retreat_sector_angle(owner, turn.sector);
            owner->turn_21D = mode;
            turn.state = 7;
        } else {
            turn.state = mode;
        }
    }
    return turn.state;
}

static inline s32 route_actor_choose_move_retreat_chase_target(RouteActorChooseMoveRetreatOwner *owner)
{
    s32 result;

    result = 8;
    if (owner != 0 && owner->controller_1C8 != 0) {
        result = route_actor_pick_open_direction(owner, route_actor_choose_move_retreat_target_sector(owner, ROUTE_ACTOR_CHOOSE_MOVE_RETREAT_CONTROLLER(owner)), 1);
    }
    return result;
}

static inline s32 route_actor_choose_move_retreat_retreat_target(RouteActorChooseMoveRetreatOwner *owner)
{
    /* skies: unprototyped route_actor_pick_open_direction_adjacent() dropped */
    s32 result;

    result = 8;
    if (owner != 0 && owner->controller_1C8 != 0) {
        result = ((u8 (*)(RouteActorChooseMoveRetreatOwner *, u8))route_actor_pick_open_direction_adjacent)(owner, route_actor_choose_move_retreat_target_sector(owner, ROUTE_ACTOR_CHOOSE_MOVE_RETREAT_CONTROLLER(owner)));
    }
    return result;
}

static inline s32 route_actor_choose_move_retreat_has_extra_route(RouteActorChooseMoveRetreatOwner *owner)
{
    s32 found;
    s32 limit;
    s32 available;
    u8 index;
    s32 last;

    found = 0;
    if (controller_table_nonempty(owner) != 0) {
        available = ROUTE_ACTOR_CHOOSE_MOVE_RETREAT_TABLE(ROUTE_ACTOR_CHOOSE_MOVE_RETREAT_CONTROLLER(owner))->count_00 - 0x2D;
        limit = available > 5 ? 5 : available;
        if (limit > 0) {
            last = limit + 0x2C;
            for (index = 0x2D, found = 0; index <= last; index++) {
                if (ROUTE_ACTOR_CHOOSE_MOVE_RETREAT_TABLE(ROUTE_ACTOR_CHOOSE_MOVE_RETREAT_CONTROLLER(owner))->routes_04[index] != 0) {
                    found = 1;
                    break;
                }
            }
        }
    }
    return found;
}

static inline s32 route_actor_choose_move_retreat_retreat_roll(RouteActorChooseMoveRetreatOwner *owner)
{
    return 1.0f / 32768.0f * game_rand() < 0.5f && route_actor_choose_move_retreat_has_extra_route(owner) != 0;
}

static inline u8 route_actor_choose_move_retreat_wander(RouteActorChooseMoveRetreatOwner *owner)
{
    u8 route;

    route = 0;
    if (1.0f / 32768.0f * game_rand() < 0.5f) {
        route = route_actor_choose_move_retreat_random_route(owner);
    }
    return route;
}

u16 route_actor_choose_move_retreat(RouteActorChooseMoveRetreatOwner *owner, s32 force)
{
    f32 distance;
    u8 route;
    s32 chase;
    s32 extra;
    u16 result;

    result = 0x15;
    if (owner != 0) {
        distance = points_distance(&owner->position_38, &owner->previous_104);
        if (owner->wait_1FE <= 0) {
            route = route_actor_choose_move_retreat_wander(owner);
            if (route != 0) {
                route_actor_choose_move_retreat_restart(owner, route);
                return 6;
            }
        }
        if (distance >= 4.0f) {
            chase = route_actor_choose_move_retreat_outside(owner);
            if (chase != 0) {
                result = route_actor_choose_move_retreat_turn(owner, route_actor_choose_move_retreat_chase_target(owner), 9);
                return result;
            }
        }
        if (owner->timer_200 <= 0) {
            extra = route_actor_choose_move_retreat_retreat_roll(owner);
            if (extra != 0) {
                owner->timer_200 = 300;
                result = route_actor_choose_move_retreat_turn(owner, route_actor_choose_move_retreat_retreat_target(owner), 0xE);
                return result;
            }
        }
        if (force != 0 || distance >= 16.0f) {
            result = route_actor_choose_move_retreat_turn(owner, ((u8 (*)(RouteActorChooseMoveRetreatOwner *, u8))route_actor_pick_open_direction_adjacent)(owner, route_actor_choose_move_retreat_sector(owner, owner->heading_218)), 2);
            return result;
        }
        result = owner->state_168;
    }
    return result;
}

/* --- 0x800F642C: a roaming route actor's state machine --- */

#define ROAMING_ACTOR_MACHINE_CONTROLLER(object) ((RoamingActorMachineController *)HOST((object)->controller_1C8))

#define ROAMING_ACTOR_MACHINE_STATE(controller) ((RoamingActorMachineState *)HOST((controller)->state_10))

#define ROAMING_ACTOR_MACHINE_ANIMS(controller) ((WanderingActorMachineAnimList *)HOST((controller)->anims_1C))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its collision
 * (+0x1B8) and field record (+0x1C8) slots hold guest addresses (guest.h), read
 * through HOST(), and the timers, bytes and floats after them stay at their retail
 * offsets. The record's parameter list (+0x10) and chunk list (+0x1C, {count,
 * guest-address entries}) are guest addresses too (model_data.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Runs the actor by the +0x168 state: idles and plays random chunk-entry animations
 * (entries 45..49), turns to the heading its movement choice (roaming_actor_choose_move,
 * route_actor_choose_move or route_actor_choose_move_retreat) picks, and walks with ground collision (ground_floor_position).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline s32 roaming_actor_machine_is_ready(RoamingActorMachineObject *object)
{
    s32 ready = 0;

    if (object != 0 && controller_table_nonempty(object) != 0 && route_parameter_count_at_least(object, 14) != 0) {
        ready = 1;
    }
    return ready;
}

static inline void roaming_actor_machine_play_idle(RoamingActorMachineObject *object)
{
    if (object != 0) {
        follower_place_beside_ship(object);
        route_object_draw_by_state(object);
    }
}

static inline void roaming_actor_machine_play_move(RoamingActorMachineObject *object)
{
    if (object != 0) {
        follower_place_beside_ship(object);
        route_object_draw_with_textures(object);
    }
}

static inline void roaming_actor_machine_animate(RoamingActorMachineObject *object)
{
    if (object != 0) {
        if (route_parameter_count_at_least(object, 14) != 0 && ROAMING_ACTOR_MACHINE_STATE(ROAMING_ACTOR_MACHINE_CONTROLLER(object))->busy_38 == 0) {
            roaming_actor_machine_play_move(object);
        } else {
            roaming_actor_machine_play_idle(object);
        }
    }
}

static inline void roaming_actor_machine_set_anim(RoamingActorMachineObject *object, int anim_wide)
{
    u8 anim = (u8)anim_wide; /* skies: narrowed on entry, as on PowerPC */
    if (object != 0 && anim != object->anim_170 && object != 0) {
        object->anim_170 = anim;
        actor_record_motion_restart(object, object->anim_170);
    }
}

static inline void set_velocity(RoamingActorMachineObject *object, u32 *direction)
{
    if (object != 0 && direction != 0) {
        menu_rotate_length_vector(direction, &object->velocity_5C, object->speed_164);
        object->velocity_5C.y = 0.0f;
    }
}

static inline void aim(RoamingActorMachineObject *object, u32 target)
{
    if (object != 0) {
        roaming_actor_walk_angles[1] = target;
        set_velocity(object, roaming_actor_walk_angles);
    }
}

static inline u8 roaming_actor_machine_idle_anim(RoamingActorMachineObject *object)
{
    u8 anim = 1;

    if (object != 0) {
        anim = object->idle_anim_21C;
    }
    return anim;
}

static inline void halt(RoamingActorMachineObject *object)
{
    if (object != 0) {
        roaming_actor_machine_set_anim(object, roaming_actor_machine_idle_anim(object));
        if (object != 0) {
            f32 zero = 0.0f;

            object->velocity_5C.x = zero;
            object->velocity_5C.y = zero;
            object->velocity_5C.z = zero;
            object->timer_180 = 90;
        }
    }
}

static inline void roaming_actor_machine_turn_to(RoamingActorMachineObject *object, u32 target)
{
    if (object != 0) {
        route_actor_begin_height_move(object, target, 0x888, &object->value_254);
        roaming_actor_machine_set_anim(object, object->next_anim_172 & 0xFF);
    }
}

static inline void save_position(RoamingActorMachineObject *object)
{
    object->saved_104.x = object->position_38.x;
    object->saved_104.y = object->position_38.y;
    object->saved_104.z = object->position_38.z;
}

static inline void count_down(RoamingActorMachineObject *object)
{
    if (object != 0) {
        s32 timer;

        roaming_actor_machine_animate(object);
        timer = object->timer_180;
        if (timer > 0) {
            timer--;
        }
        object->timer_180 = timer;
        if (timer <= 0) {
            object->active_198 = 0;
        }
    }
}

static inline void roaming_actor_machine_advance_rotation(RoamingActorMachineObject *object, s32 *done)
{
    if (object != 0) {
        s16 remaining;

        *done = 0;
        object->rotation_44[1] += object->turn_6C;
        remaining = object->target_rotation_110[1] - object->rotation_44[1];
        if ((object->turn_6C > 0 && remaining <= 0) || (object->turn_6C <= 0 && remaining >= 0)) {
            *done = 1;
            object->rotation_44[0] = object->target_rotation_110[0];
            object->rotation_44[1] = object->target_rotation_110[1];
            object->rotation_44[2] = object->target_rotation_110[2];
        }
    }
    actor_publish_collision_transform(object);
}

static inline void roaming_actor_machine_slow_turn(RoamingActorMachineObject *object)
{
    if (object != 0 && object->turn_6C != 0) {
        s32 turn = object->turn_6C;
        s32 slowed = (s32)((f32)turn - 0.016666668f * (f32)turn);

        if (slowed == 0) {
            slowed = turn;
        }
        object->turn_6C = slowed;
    }
}

void roaming_actor_machine(RoamingActorMachineObject *arg)
{
    RoamingActorMachineObject *object = arg;
    f32 previous;
    s32 moved;

    if (object == 0) {
        return;
    }

    switch (object->state_168) {
    case 0:
    case 1:
        object->return_state_21D = 21;
        if (!roaming_actor_machine_is_ready(object)) {
            object->state_168 = 21;
            break;
        }
        save_position(object);
        object->timer_1FE = 90;
        object->timer_200 = 300;
        object->target_218 = object->rotation_44[1];
        object->state_168 = 2;
    case 2:
        aim(object, object->target_218);
        roaming_actor_machine_set_anim(object, object->next_anim_172 & 0xFF);
        object->state_168 = 3;
    case 3:
        TICK(object->timer_1FE);
        TICK(object->timer_200);
        moved = 0;
        if (object != 0) {
            f32 y;
            f32 z;
            f32 x;
            x = object->position_38.x;
            y = object->position_38.y;
            z = object->position_38.z;

            object->position_38.x = x + object->velocity_5C.x;
            object->position_38.y += object->velocity_5C.y;
            object->position_38.z += object->velocity_5C.z;
            actor_publish_collision_transform(object);
            moved = route_actor_probe_move(object, object->rotation_44, &route_actor_probe_offset);
            if (moved == 0) {
                object->position_38.x = x;
                object->position_38.y = y;
                object->position_38.z = z;
                actor_publish_collision_transform(object);
            }
        }

        object->state_168 = ((s16 (*)(RoamingActorMachineObject *, s32))route_actor_choose_move_retreat)(object, moved == 0);
        if (moved != 0 && object->state_168 != 3 && object->state_168 != 6) {
            save_position(object);
        }
        collide(&object->position_38, HOST(object->collision_1B8));
        if (object->timer_1FE <= 0) {
            object->timer_1FE = 90;
        }
        if (object->timer_200 <= 0) {
            object->timer_200 = 300;
        }
        roaming_actor_machine_animate(object);
        break;
    case 4:
        halt(object);
        object->state_168 = 5;
    case 5:
        TICK(object->timer_200);
        TICK(object->timer_1FE);
        count_down(object);
        object->state_168 = 6;
        break;
    case 6:
        TICK(object->timer_200);
        TICK(object->timer_1FE);
        roaming_actor_machine_animate(object);
        if (object->active_198 != 0) {
            object->state_168 = ((s16 (*)(RoamingActorMachineObject *, s32))route_actor_choose_move_retreat)(object, 1);
            if (object->state_168 != 4) {
                object->timer_1FE = 90;
            }
            if (object->timer_200 <= 0) {
                object->timer_200 = 300;
            }
        }
        break;
    case 7:
        roaming_actor_machine_turn_to(object, object->target_218);
        object->state_168 = 8;
    case 8: {
        s32 done = 1;

        previous = object->value_254;

        if (object != 0) {
            roaming_actor_machine_advance_rotation(object, &done);
            roaming_actor_machine_slow_turn(object);
            roaming_actor_machine_animate(object);
            if (done) {
                object->value_190 = previous;
            }
        }
        if (done) {
            object->state_168 = object->return_state_21D;
        }
        break;
    }
    case 9:
        aim(object, object->target_218);
        roaming_actor_machine_set_anim(object, object->next_anim_172 & 0xFF);
        object->state_168 = 10;
    case 10:
        TICK(object->timer_1FE);
        moved = 0;
        if (object != 0) {
            f32 x;
            f32 y;
            f32 z;
            x = object->position_38.x;
            y = object->position_38.y;
            z = object->position_38.z;

            object->position_38.x = x + object->velocity_5C.x;
            object->position_38.y += object->velocity_5C.y;
            object->position_38.z += object->velocity_5C.z;
            actor_publish_collision_transform(object);
            moved = route_actor_probe_move(object, object->rotation_44, &route_actor_probe_offset);
            if (moved == 0) {
                object->position_38.x = x;
                object->position_38.y = y;
                object->position_38.z = z;
                actor_publish_collision_transform(object);
            }
        }

        object->state_168 = ((s16 (*)(RoamingActorMachineObject *, s32))route_actor_choose_move)(object, moved == 0);
        if (moved != 0 && object->state_168 != 10 && object->state_168 != 13) {
            save_position(object);
        }
        collide(&object->position_38, HOST(object->collision_1B8));
        if (object->timer_1FE <= 0) {
            object->timer_1FE = 90;
        }
        roaming_actor_machine_animate(object);
        break;
    case 11:
        halt(object);
        object->state_168 = 12;
    case 12:
        TICK(object->timer_1FE);
        count_down(object);
        object->state_168 = 13;
        break;
    case 13:
        TICK(object->timer_1FE);
        roaming_actor_machine_animate(object);
        if (object->active_198 != 0) {
            object->state_168 = ((s16 (*)(RoamingActorMachineObject *, s32))route_actor_choose_move)(object, 1);
            if (object->state_168 != 11) {
                object->timer_1FE = 90;
            }
        }
        break;
    case 14:
        aim(object, object->target_218);
        roaming_actor_machine_set_anim(object, object->next_anim_172 & 0xFF);
        object->state_168 = 15;
    case 15:
        TICK(object->timer_1FE);
        moved = 0;
        if (object != 0) {
            f32 x;
            f32 y;
            f32 z;
            x = object->position_38.x;
            y = object->position_38.y;
            z = object->position_38.z;

            object->position_38.x = x + object->velocity_5C.x;
            object->position_38.y += object->velocity_5C.y;
            object->position_38.z += object->velocity_5C.z;
            actor_publish_collision_transform(object);
            moved = route_actor_probe_move(object, object->rotation_44, &route_actor_probe_offset);
            if (moved == 0) {
                object->position_38.x = x;
                object->position_38.y = y;
                object->position_38.z = z;
                actor_publish_collision_transform(object);
            }
        }

        object->state_168 = ((s16 (*)(RoamingActorMachineObject *, s32))roaming_actor_choose_move)(object, moved == 0);
        if (moved != 0 && object->state_168 != 15 && object->state_168 != 18) {
            save_position(object);
        }
        collide(&object->position_38, HOST(object->collision_1B8));
        if (object->timer_1FE <= 0) {
            object->timer_1FE = 90;
        }
        roaming_actor_machine_animate(object);
        break;
    case 16:
        halt(object);
        object->state_168 = 17;
    case 17:
        TICK(object->timer_1FE);
        count_down(object);
        object->state_168 = 18;
        break;
    case 18:
        TICK(object->timer_1FE);
        roaming_actor_machine_animate(object);
        if (object->active_198 != 0) {
            object->state_168 = ((s16 (*)(RoamingActorMachineObject *, s32))roaming_actor_choose_move)(object, 1);
            if (object->state_168 != 16) {
                object->timer_1FE = 90;
            }
        }
        break;
    case 19: {
        u16 anim = 0;

        if (controller_table_nonempty(object) != 0) {
            u8 picks[8];
            u32 count = 0;

            if (controller_table_nonempty(object) != 0) {
                s32 limit = ROAMING_ACTOR_MACHINE_ANIMS(ROAMING_ACTOR_MACHINE_CONTROLLER(object))->count - 45;
                s32 available = limit > 5 ? 5 : limit;
                if (available > 0) {
                    u8 *list;
                    RoamingActorMachineController *controller;
                    s32 last;
                    u8 index;

                    last = available + 44;
                    list = picks;
                    for (index = 45, count = 0; index <= last; index++) {
                        controller = ROAMING_ACTOR_MACHINE_CONTROLLER(object);
                        if (ROAMING_ACTOR_MACHINE_ANIMS(controller)->entries[index] != 0) {
                            list[count++] = index;
                        }
                    }
                }
            }
            if (count != 0) {
                anim = picks[fn_8025A1A4((f32)count * (3.0517578e-5f * (f32)game_rand()))];
            }
        }
        roaming_actor_machine_set_anim(object, anim);
        object->state_168 = 20;
    }
    case 20:
        roaming_actor_machine_animate(object);
        if (object->active_198 != 0) {
            object->state_168 = ((s16 (*)(RoamingActorMachineObject *, s32))route_actor_choose_move_retreat)(object, 1);
        }
        break;
    case 21:
    default:
        if (object != 0) {
            controller_table_nonempty(object);
            route_parameter_count_at_least(object, 14);
            if (object != 0) {
                follower_place_beside_ship(object);
                route_object_draw_plain_wrapped(object);
            }
        }
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800F7438: choose what a walking NPC does next --- */

static inline u8 npc_walker_choose_next_current_kind(NpcWalkerChooseNextRoute *route)
{
    u8 kind;
    kind = 1;

    if (route != 0) {
        kind = route->kind_21C;
    }
    return kind;
}

static inline void npc_walker_choose_next_restore(NpcWalkerChooseNextRoute *route)
{
    if (route != 0) {
        if (route->target_F0 == route->current_E8) {
            route->f_18C = route->f_1A0;
        } else if (route_parameter_count_at_least(route, 0xE) == 0 || ((NpcWalkerChooseNextRecord *)skies_host_address(((NpcWalkerChooseNextController *)skies_host_address(route->controller_1C8))->record_10))->word_38 != 0) {
            route_object_clear_draw_state(route);
        }
    }
}

static inline void npc_walker_choose_next_resume(NpcWalkerChooseNextRoute *route)
{
    u8 kind;

    kind = npc_walker_choose_next_current_kind(route);
    if (route != 0) {
        if (kind != route->kind_170) {
            route->kind_170 = kind;
            route->f_18C = 0.0f;
            route->f_1A4 = 0.0f;
            route->word_198 = 0;
            route->word_19C = 0;
            route->current_E8 = actor_record_motion_entry(route, kind);
        }
        npc_walker_choose_next_restore(route);
    }
}

static inline void npc_walker_choose_next_stop(NpcWalkerChooseNextRoute *route)
{
    if (route != 0) {
        route->f_5C = 0.0f;
        route->f_60 = 0.0f;
        route->f_64 = 0.0f;
        route->timer_180 = 0x5A;
    }
}

static inline void npc_walker_choose_next_reset(NpcWalkerChooseNextRoute *route)
{
    if (route != 0) {
        npc_walker_choose_next_resume(route);
        npc_walker_choose_next_stop(route);
    }
}

static inline s32 npc_walker_choose_next_in_range(NpcWalkerChooseNextRoute *route)
{
    struct RouteLimitQuery {
        s32 ready;
        s32 chase;
    } query;

    query.chase = 1;
    if (route != 0) {
        query.chase = 0;
        query.ready = 0;
        if (route_parameter_count_at_least(route, 0xE) != 0) {
            if (0.0f != 4.0f * (f32)((NpcWalkerChooseNextRecord *)skies_host_address(((NpcWalkerChooseNextController *)skies_host_address(route->controller_1C8))->record_10))->range_2C) {
                query.ready = 1;
            }
        }
        if (query.ready != 0) {
            if (points_distance(&route->position_38, &((NpcWalkerChooseNextController *)skies_host_address(route->controller_1C8))->position_44) >=
                4.0f * (f32)((NpcWalkerChooseNextRecord *)skies_host_address(((NpcWalkerChooseNextController *)skies_host_address(route->controller_1C8))->record_10))->range_2C) {
                query.chase = 1;
            }
        }
    }
    return query.chase;
}

static inline s32 npc_walker_choose_next_random_pick(NpcWalkerChooseNextRoute *route)
{
    s32 hit;
    s32 any;
    s32 limit;
    s32 available;
    u8 i;
    s32 bound;

    hit = 3.0517578e-5f * (f32)game_rand() < 0.5f;
    if (hit) {
        any = 0;
        if (controller_table_nonempty(route) != 0) {
            available = (s32)((u32 *)skies_host_address(((NpcWalkerChooseNextController *)skies_host_address(route->controller_1C8))->list_1C))[0] - 0x2D;
            limit = available > 5 ? 5 : available;
            if (limit > 0) {
                bound = limit + 0x2C;
                i = 0x2D;
                any = 0;
                while (i <= bound) {
                    if (((u32 *)skies_host_address(((NpcWalkerChooseNextController *)skies_host_address(route->controller_1C8))->list_1C))[i + 1] != 0) {
                        any = 1;
                        break;
                    }
                    i++;
                }
            }
        }
        hit = any != 0;
    }
    return hit;
}

/*
 * npc_walker_choose_next: choose what a walking NPC does next.
 *
 * Game: stops it for 90 frames with its standing motion, then: beyond its range from home
 *   (parameter word 11) state 0xC, by chance when it has one of five optional motions state 0x11,
 *   else state 5. States 0 and 0x15 become 0x15.
 * In: the NPC.
 * Out: none.
 * Side effects: writes the object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void npc_walker_choose_next(NpcWalkerChooseNextRoute *route)
{
    if (route == 0) {
        return;
    }
    switch (route->state_168) {
    case 0:
        break;
    case 0x15:
        route->state_168 = 0x15;
        break;
    case 8:
        route->f_190 = route->f_254;
    default:
        route->word_218 = route->word_48;
        if (npc_walker_choose_next_in_range(route)) {
            npc_walker_choose_next_reset(route);
            route->state_168 = 0xC;
        } else if (npc_walker_choose_next_random_pick(route)) {
            npc_walker_choose_next_reset(route);
            route->state_168 = 0x11;
        } else {
            npc_walker_choose_next_reset(route);
            route->state_168 = 5;
        }
        break;
    }
}

/* --- 0x800F78C0: a standing route actor's idle loop --- */

#define STANDING_ACTOR_IDLE_LOOP_CONTROLLER(route) ((StandingActorIdleLoopController *)HOST((route)->controller_1C8))

#define RECORD(controller) ((StandingActorIdleLoopRecord *)HOST((controller)->record_10))

#define STANDING_ACTOR_IDLE_LOOP_LIST(controller) ((StandingActorIdleLoopList *)HOST((controller)->list_1C))

/*
 * Departure from the decomp: the
 * actor (a 0x270-byte payload) keeps its retail layout, so its field record slot
 * (+0x1C8) is a guest address (guest.h), read through HOST(), and the byte after it
 * stays at retail +0x21C; the animation words at +0xE8/+0xF0 stay the u32s the decomp
 * declares. The record's parameter list (+0x10) and chunk list (+0x1C, {count,
 * guest-address entries}) are guest addresses too (model_data.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * States 0/1 set up (or resume) the idle animation and a 90-frame timer; state 3 plays
 * it and, each time the timer runs out, picks a random animation among chunk entries
 * 40..44 (state 4) which plays once before the actor returns to its idle (states
 * 5/6, then 0).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline u8 current_kind(StandingActorIdleLoopRoute *route)
{
    u8 kind = 1;

    if (route != 0) {
        kind = route->kind_21C;
    }
    return kind;
}

static inline s32 standing_actor_idle_loop_is_ready(StandingActorIdleLoopRoute *route)
{
    s32 ready = 0;

    if (route != 0 && controller_table_nonempty(route) != 0 && route_parameter_count_at_least(route, 0xE) != 0) {
        ready = 1;
    }
    return ready;
}

static inline void refresh(StandingActorIdleLoopRoute *route)
{
    if (route != 0) {
        if (route_parameter_count_at_least(route, 0xE) != 0 && RECORD(STANDING_ACTOR_IDLE_LOOP_CONTROLLER(route))->word_38 == 0) {
            if (route != 0) {
                follower_place_beside_ship(route);
                route_object_draw_with_textures(route);
            }
        } else {
            if (route != 0) {
                follower_place_beside_ship(route);
                route_object_draw_by_state(route);
            }
        }
    }
}

static inline void restore(StandingActorIdleLoopRoute *route)
{
    if (route != 0) {
        if (route->target_F0 == route->current_E8) {
            route->f_18C = route->f_1A0;
        } else if (route_parameter_count_at_least(route, 0xE) == 0 || RECORD(STANDING_ACTOR_IDLE_LOOP_CONTROLLER(route))->word_38 != 0) {
            route_object_clear_draw_state(route);
        }
    }
}

static inline void set_kind(StandingActorIdleLoopRoute *route, int kind_wide)
{
    u8 kind = (u8)kind_wide; /* skies: narrowed on entry, as on PowerPC */
    if (route != 0) {
        route->kind_170 = kind;
        actor_record_motion_restart(route, route->kind_170);
    }
}

static inline void resume(StandingActorIdleLoopRoute *route)
{
    u8 kind;

    kind = current_kind(route);
    if (route != 0) {
        if (kind != route->kind_170) {
            route->kind_170 = kind;
            route->f_18C = 0.0f;
            route->f_1A4 = 0.0f;
            route->word_198 = 0;
            route->word_19C = 0;
            route->current_E8 = actor_record_motion_entry(route, kind);
        }
        restore(route);
    }
}

void standing_actor_idle_loop(StandingActorIdleLoopRoute *route)
{
    u8 chosen;

    if (route == 0) {
        return;
    }
    switch (route->state_168) {
    case 0:
    case 1:
        switch (route->state_168) {
        case 0:
        default:
            if (standing_actor_idle_loop_is_ready(route)) {
                set_kind(route, current_kind(route));
                route->f_190 = route_table_value_fraction_twin(route, 0xC);
                route->f_1A8 = 0.33333334f;
            }
            break;
        case 1:
            resume(route);
            break;
        }
        route->timer_180 = 0x5A;
        route->state_168 = 3;
    case 3:
        refresh(route);
        if (route->timer_180 > 0) {
            route->timer_180--;
        }
        if (route->timer_180 <= 0) {
            route->timer_180 = 0x5A;
            chosen = 0;
            if (controller_table_nonempty(route) != 0) {
                u8 candidates[8];
                u32 count = 0;

                if (controller_table_nonempty(route) != 0) {
                    s32 limit = STANDING_ACTOR_IDLE_LOOP_LIST(STANDING_ACTOR_IDLE_LOOP_CONTROLLER(route))->count_00 - 0x28;
                    s32 available = limit > 5 ? 5 : limit;
                    if (available > 0) {
                        u8 *list;
                        StandingActorIdleLoopController *controller;
                        s32 last;
                        u8 index;

                        last = available + 0x27;
                        list = candidates;
                        for (index = 0x28, count = 0; index <= last; index++) {
                            controller = STANDING_ACTOR_IDLE_LOOP_CONTROLLER(route);
                            if (STANDING_ACTOR_IDLE_LOOP_LIST(controller)->items_04[index] != 0) {
                                list[count++] = index;
                            }
                        }
                    }
                }
                if (count != 0) {
                    chosen = candidates[fn_8025A1A4((f32)count * (3.0517578e-5f * (f32)game_rand()))];
                }
            }
            if (chosen != 0) {
                route->kind_170 = chosen;
                route->word_198 = 0;
                route->state_168 = 4;
            }
        }
        break;
    case 4:
        refresh(route);
        if (route->word_198 != 0) {
            actor_record_motion_restart(route, route->kind_170);
            route->state_168 = 6;
        }
        break;
    case 5:
        route->f_18C = 0.0f;
        restore(route);
        route->state_168 = 6;
    case 6:
        refresh(route);
        if (route->word_198 != 0) {
            route->state_168 = 0;
        }
        break;
    }
}

/* --- 0x800F7D6C: map a walking NPC's mode to a task state --- */

/*
 * npc_walker_state_from_mode: map a walking NPC's mode to a task state.
 *
 * Game: by the mode in parameter word 10 (0 to 8) sets the NPC's walk state, its step length (word
 *   12 over a divisor) and a 20 or 30 frame count.
 * In: the NPC.
 * Out: the task state (2 to 8), or 10 when it has no parameters.
 * Side effects: writes the object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 npc_walker_state_from_mode(NpcWalkerStateFromModeRouteObject *route) {
    s32 ready;
    s32 result;

    result = 10;
    ready = 0;

    if (route != 0) {
        if (controller_table_nonempty(route) != 0) {
            if (route_parameter_count_at_least(route, 14) != 0) {
                ready = 1;
            }
        }
    }

    if (ready != 0) {
        s32 value;

        if (route->entry_1D8 != 0) {
            value = ((NpcWalkerStateFromModeRouteEntry *)skies_host_address(route->entry_1D8))->value_18;
        } else {
            value = -1;
        }
        if (value >= 0) {
            if (route != 0) {
                route->byte_21C = value;
            }
        }

        switch (((NpcWalkerStateFromModeRouteState *)skies_host_address(((NpcWalkerStateFromModeRouteController *)skies_host_address(route->controller_1C8))->state_10))->state_28) {
        case 0:
            if (route != 0) {
                if (route->half_168 != 6) {
                    route->half_168 = 1;
                } else {
                    route->half_168 = 5;
                }
            }
            result = 2;
            break;
        case 1:
            npc_walker_choose_next(route);
            if (route != 0) {
                f32 value = 0.0f;

                if (route_parameter_count_at_least(route, 14) != 0) {
                    value = 0.01f * (f32)((NpcWalkerStateFromModeRouteState *)skies_host_address(((NpcWalkerStateFromModeRouteController *)skies_host_address(route->controller_1C8))->state_10))->frames_30;
                }
                route->value_164 = value;
                route->half_172 = 20;
            }
            result = 3;
            break;
        case 2:
            npc_walker_choose_next(route);
            if (route != 0) {
                f32 value = 0.0f;

                if (route_parameter_count_at_least(route, 14) != 0) {
                    value = 0.01f * (f32)((NpcWalkerStateFromModeRouteState *)skies_host_address(((NpcWalkerStateFromModeRouteController *)skies_host_address(route->controller_1C8))->state_10))->frames_30;
                }
                route->value_164 = value;
                route->half_172 = 30;
            }
            result = 4;
            break;
        case 3:
            if (route != 0) {
                if (route->half_168 == 9) {
                    route->value_190 = route->value_254;
                }
                route->half_168 = 7;
            }
            if (route != 0) {
                f32 value = 0.0f;

                if (route_parameter_count_at_least(route, 14) != 0) {
                    value = 0.01f * (f32)((NpcWalkerStateFromModeRouteState *)skies_host_address(((NpcWalkerStateFromModeRouteController *)skies_host_address(route->controller_1C8))->state_10))->frames_30;
                }
                route->value_164 = value;
                route->half_172 = 20;
            }
            result = 5;
            break;
        case 4:
            if (route != 0) {
                if (route->half_168 == 9) {
                    route->value_190 = route->value_254;
                }
                route->half_168 = 7;
            }
            if (route != 0) {
                f32 value = 0.0f;

                if (route_parameter_count_at_least(route, 14) != 0) {
                    value = 0.01f * (f32)((NpcWalkerStateFromModeRouteState *)skies_host_address(((NpcWalkerStateFromModeRouteController *)skies_host_address(route->controller_1C8))->state_10))->frames_30;
                }
                route->value_164 = value;
                route->half_172 = 30;
            }
            result = 6;
            break;
        case 5:
        case 7:
            if (route != 0) {
                if (route->half_168 == 9) {
                    route->value_190 = route->value_254;
                }
                route->half_168 = 7;
            }
            if (route != 0) {
                f32 value = 0.0f;

                if (route_parameter_count_at_least(route, 14) != 0) {
                    value = 0.01f * (f32)((NpcWalkerStateFromModeRouteState *)skies_host_address(((NpcWalkerStateFromModeRouteController *)skies_host_address(route->controller_1C8))->state_10))->frames_30;
                }
                route->value_164 = value;
                route->half_172 = 20;
            }
            result = 7;
            break;
        case 6:
        case 8:
            if (route != 0) {
                if (route->half_168 == 9) {
                    route->value_190 = route->value_254;
                }
                route->half_168 = 7;
            }
            if (route != 0) {
                f32 value = 0.0f;

                if (route_parameter_count_at_least(route, 14) != 0) {
                    value = 0.01f * (f32)((NpcWalkerStateFromModeRouteState *)skies_host_address(((NpcWalkerStateFromModeRouteController *)skies_host_address(route->controller_1C8))->state_10))->frames_30;
                }
                route->value_164 = value;
                route->half_172 = 30;
            }
            result = 8;
            break;
        default:
            if (route != 0) {
                route->half_168 = 0;
            }
            result = 2;
            break;
        }
    }

    return result;
}

/* --- 0x800F816C: script callback 0xD of a walking NPC --- */

/*
 * npc_walker_script_handler: script callback 0xD of a walking NPC.
 *
 * Game: sets the task state from npc_walker_state_from_mode.
 * In: the task.
 * Out: 1.
 * Side effects: writes the task state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int npc_walker_script_handler(NpcWalkerScriptHandlerState *state) {
    int value = 10;

    if (state != 0) {
        if (state->inner_24 != 0) {
            value = npc_walker_state_from_mode(state->inner_24);
        }
        state->value_19 = value;
    }
    return 1;
}

/* --- 0x800F81B8: picks the route's next state from its controller record mode (+0x28) --- */

/* Picks the route's next state from its controller record mode (+0x28):
   0/default -> 2, 1..4 -> 3..6, 5/7 -> 7, 6/8 -> 8. Sets the rate +0x164
   and timer +0x172. Returns 10 without a valid record (npc_walker_task). */
s32 route_pick_next_state(RoutePickNextStateRouteObject *route) {
    s32 result = 10;

    if (route != 0) {
        /* The record's first word must be at least 14. */
        if (route_parameter_count_at_least(route, 14) != 0) {
            switch (((NpcWalkerStateFromModeRouteState *)skies_host_address(((NpcWalkerStateFromModeRouteController *)skies_host_address(route->controller_1C8))->state_10))->state_28) {
            case 0:
                if (route != 0) {
                    route->half_168 = 0;
                }
                result = 2;
                break;
            case 1:
                if (route != 0) {
                    route->half_168 = 0;
                }
                if (route != 0) {
                    f32 value = 0.0f;

                    if (route_parameter_count_at_least(route, 14) != 0) {
                        value = 0.01f * (f32)((NpcWalkerStateFromModeRouteState *)skies_host_address(((NpcWalkerStateFromModeRouteController *)skies_host_address(route->controller_1C8))->state_10))->frames_30;
                    }
                    route->value_164 = value;
                    route->half_172 = 20;
                }
                result = 3;
                break;
            case 2:
                if (route != 0) {
                    route->half_168 = 0;
                }
                if (route != 0) {
                    f32 value = 0.0f;

                    if (route_parameter_count_at_least(route, 14) != 0) {
                        value = 0.01f * (f32)((NpcWalkerStateFromModeRouteState *)skies_host_address(((NpcWalkerStateFromModeRouteController *)skies_host_address(route->controller_1C8))->state_10))->frames_30;
                    }
                    route->value_164 = value;
                    route->half_172 = 30;
                }
                result = 4;
                break;
            case 3:
                if (route != 0) {
                    route->half_168 = 0;
                }
                if (route != 0) {
                    f32 value = 0.0f;

                    if (route_parameter_count_at_least(route, 14) != 0) {
                        value = 0.01f * (f32)((NpcWalkerStateFromModeRouteState *)skies_host_address(((NpcWalkerStateFromModeRouteController *)skies_host_address(route->controller_1C8))->state_10))->frames_30;
                    }
                    route->value_164 = value;
                    route->half_172 = 20;
                }
                result = 5;
                break;
            case 4:
                if (route != 0) {
                    route->half_168 = 0;
                }
                if (route != 0) {
                    f32 value = 0.0f;

                    if (route_parameter_count_at_least(route, 14) != 0) {
                        value = 0.01f * (f32)((NpcWalkerStateFromModeRouteState *)skies_host_address(((NpcWalkerStateFromModeRouteController *)skies_host_address(route->controller_1C8))->state_10))->frames_30;
                    }
                    route->value_164 = value;
                    route->half_172 = 30;
                }
                result = 6;
                break;
            case 5:
            case 7:
                if (route != 0) {
                    route->half_168 = 0;
                }
                if (route != 0) {
                    f32 value = 0.0f;

                    if (route_parameter_count_at_least(route, 14) != 0) {
                        value = 0.01f * (f32)((NpcWalkerStateFromModeRouteState *)skies_host_address(((NpcWalkerStateFromModeRouteController *)skies_host_address(route->controller_1C8))->state_10))->frames_30;
                    }
                    route->value_164 = value;
                    route->half_172 = 20;
                }
                result = 7;
                break;
            case 6:
            case 8:
                if (route != 0) {
                    route->half_168 = 0;
                }
                if (route != 0) {
                    f32 value = 0.0f;

                    if (route_parameter_count_at_least(route, 14) != 0) {
                        value = 0.01f * (f32)((NpcWalkerStateFromModeRouteState *)skies_host_address(((NpcWalkerStateFromModeRouteController *)skies_host_address(route->controller_1C8))->state_10))->frames_30;
                    }
                    route->value_164 = value;
                    route->half_172 = 30;
                }
                result = 8;
                break;
            default:
                if (route != 0) {
                    route->half_168 = 0;
                }
                result = 2;
                break;
            }
        }
    }

    return result;
}

/* --- 0x800F850C: per-frame driver of a field NPC route task --- */

#define FIELD_NPC_ROUTE_DRIVER_LIST(record) ((RouteList *)HOST(((RouteController *)HOST((record)->controller_1C8))->list_1C))

#define MIRROR(record) ((RouteMirror *)HOST((record)->mirror_1BC))

/*
 * Departure from the decomp: the actor (the task's 0x270-byte payload) keeps its retail layout, so its
 * model descriptor (+0x1BC) and field record (+0x1C8) slots hold guest addresses
 * (guest.h), read through HOST(); the record's chunk list (+0x1C) is a guest address
 * too (model_data.h). The descriptor is a collision volume list (collision_list_from_tree), which
 * keeps its retail layout (collision_list_update_world, collision_list_new_box), so its position and rotation
 * words (+0x18, +0x20) are guest addresses, read through HOST(). The task's state and slot 0 (host +0x28) are
 * where the host header (task.h) has them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Unless the script step (script_actor_step) holds the actor, it is hidden or its records
 * are inactive, runs the movement routine of the task's state (standing_actor_idle_loop,
 * roaming_actor_machine, shuttle_actor_machine, wandering_actor_machine) or plays/draws its animation (states 9, 10),
 * then copies the actor's position and rotation into the descriptor and refreshes it
 * (collision_list_update_world).
 */

void field_npc_route_driver(RouteTask *task) {
    RouteRecord *record = task->record_24;

    if (script_actor_step(record) != 0 || record->field_01C <= -1.0f || fade_layer_object_shown(record) == 0) {
        return;
    }

    switch (task->state_19) {
    case 2:
        standing_actor_idle_loop(record);
        break;
    case 3:
        roaming_actor_machine(record);
        break;
    case 4:
        roaming_actor_machine(record);
        break;
    case 5:
        shuttle_actor_machine(record);
        break;
    case 6:
        shuttle_actor_machine(record);
        break;
    case 7:
        wandering_actor_machine(record);
        break;
    case 8:
        wandering_actor_machine(record);
        break;
    case 9: {
        s32 enabled = 0;
        s32 advance = 0; /* never set in retail: the entry scan below is unreachable */

        if (stick_input_locked == 0) {
            if (npc_route_input_blocked == 0) {
                enabled = 1;
            }
        }

        if ((enabled ? 0 : advance) != 0) {
            RouteList *list;
            u16 index;
            u32 last;

            /* Step to the next non-empty entry of the count-prefixed list, wrapping to 1. */
            list = FIELD_NPC_ROUTE_DRIVER_LIST(record);
            index = record->index_170;
            last = list->count_00 - 1;
            if (index < last) {
                record->index_170 = index + 1;
            }
            goto check_entry;

            do {
                record->index_170++;

            check_entry:
                list = FIELD_NPC_ROUTE_DRIVER_LIST(record);
                index = record->index_170;
                last = list->count_00 - 1;
                if (index >= last) {
                    break;
                }
            } while (((u32 *)list)[(u16)index + 1] == 0);

            if (index >= last) {
                record->index_170 = 1;
            }

            ((void (*)(RouteRecord *, int))actor_record_motion_restart)(record, record->index_170);
        }

        if (record != 0) {
            follower_place_beside_ship(record);
            route_object_draw_with_textures(record);
        }
        break;
    }
    case 10:
        if (record != 0) {
            controller_table_nonempty(record);
            route_parameter_count_at_least(record, 0xE);

            if (record != 0) {
                follower_place_beside_ship(record);
                route_object_draw_plain_wrapped(record);
            }
        }
        break;
    case 0xFE:
    case 0xFF:
        break;
    }

    if (record->mirror_1BC != 0) {
        ((Vec3f *)HOST(MIRROR(record)->pos_18))->x = record->pos_038.x;
        ((Vec3f *)HOST(MIRROR(record)->pos_18))->y = record->pos_038.y;
        ((Vec3f *)HOST(MIRROR(record)->pos_18))->z = record->pos_038.z;
        *(u32 *)&((Vec3f *)HOST(MIRROR(record)->rot_20))->x = record->rot_044[0];
        *(u32 *)&((Vec3f *)HOST(MIRROR(record)->rot_20))->y = record->rot_044[1];
        *(u32 *)&((Vec3f *)HOST(MIRROR(record)->rot_20))->z = record->rot_044[2];
        collision_list_update_world(MIRROR(record));
    }
}

/* --- 0x800F87A0: task of an NPC that walks about its home --- */

static inline void set_level(FieldActor *route, int level_wide) { u8 level = (u8)level_wide; /* skies: narrowed on entry, as on PowerPC */
    if (route != 0) {
        route->alpha_21C = level;
    }
}

static inline u8 get_level(FieldActor *route) {
    u8 level = 1;
    if (route != 0) {
        level = route->alpha_21C;
    }
    return level;
}

static inline void apply_level(FieldActor *route, int level_wide) { u8 level = (u8)level_wide; /* skies: narrowed on entry, as on PowerPC */
    if (route != 0) {
        route->animation = level;
        actor_record_motion_restart(route, route->animation);
    }
}

/*
 * npc_walker_task: task of an NPC that walks about its home.
 *
 * Game: creates its floor record and textures, picks its first state, installs npc_walker_script_handler as
 *   script callback 0xD and then runs the shared NPC driver each frame; without parameters it
 *   only stands and is drawn.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void npc_walker_task(NpcWalkerTaskTask *task) {
    FieldActor *route;
    s32 saved = object_draw_cull_off;
    s32 kind;
    void *handle;
    s32 ready;
    NpcWalkerTaskSettings *settings;
    s32 value;
    NpcWalkerTaskResource *resource;

    object_draw_cull_off = 1;
    route = task->route_24;
    switch (task->state_19) {
    case 0:
        kind = 0;
        if (route_parameter_count_at_least(route, 0xE) != 0) {
            kind = ((NpcWalkerTaskSettings *)skies_host_address(((NpcWalkerTaskContainer *)skies_host_address(route->input))->settings_10))->kind_04;
        }
        handle = ground_probe_state_new(0xFFFF, kind & 0xFFFF, 2);
        route->collision = skies_guest_address(handle);
        if (handle == 0) {
            return;
        }
        if (route->resource_100 != 0 && ((NpcWalkerTaskResource *)skies_host_address(route->resource_100))->handle_04 != 0) {
            texture_cache_register_list(((NpcWalkerTaskResource *)skies_host_address(route->resource_100)));
        }
        task->state_19 = 1;
    case 1:
        object_param_block_set_defaults(0, route);
        route->mode_74 = 5;
        route->mode = 0;
        set_level(route, 10);
        apply_level(route, get_level(route));
        route->step_190 = route_table_value_fraction_twin(route, 0xC);
        route->blend_step = 0.33333334f;
        route->requested_animation_172_s16 = 0;
        ready = route != 0 && controller_table_nonempty(route) != 0 && route_parameter_count_at_least(route, 0xE) != 0;
        if (ready == 0) {
            task->state_19 = 10;
        } else {
            task->state_19 = route_pick_next_state(route);
            actor_script_state_create(task);
            script_handler_install(route, 0xD, npc_walker_script_handler);
            field_npc_route_driver(task);
        }
        settings = ((NpcWalkerTaskSettings *)skies_host_address(((NpcWalkerTaskContainer *)skies_host_address(route->input))->settings_10));
        if (settings->count_00 > 3) {
            value = settings->value_10;
        } else {
            value = 0;
        }
        if (value >= 0) {
            route->draw |= 0x1000;
        }
        break;
    default:
        field_npc_route_driver(task);
        break;
    case 0xA:
        if (route != 0) {
            controller_table_nonempty(route);
            route_parameter_count_at_least(route, 0xE);
            if (route != 0) {
                follower_place_beside_ship(route);
                route_object_draw_plain_wrapped(route);
            }
        }
        break;
    case 0xB:
    case 0xFF:
        actor_script_state_free(route);
        resource = ((NpcWalkerTaskResource *)skies_host_address(route->resource_100));
        if (resource != 0 && resource->handle_04 != 0) {
            texture_cache_release_list(resource, 0);
        }
        arena_free_list0(((void *)skies_host_address(route->collision)));
        route->collision = 0;
        route_task_release(task);
        break;
    case 0xFE:
        break;
    }
    object_draw_cull_off = saved;
}

/* --- 0x800F8A50: the field ship route task that leaves its saved state behind --- */

#define OWNER(state) ((FieldShipRouteSavedTaskOwner *)HOST((state)->owner_1C8))

#define FIELD_SHIP_ROUTE_SAVED_TASK_TABLE(state) ((FieldShipRouteSavedTaskRouteTable *)HOST(OWNER(state)->table_10))

#define HANDLE(state) HOST((state)->handle_1BC)

#define SNAPSHOT(state) HOST((state)->snapshot_25C)

#define MAX_VALUE(first, second) ((first) > (second) ? (first) : (second))

#define ABS_VALUE(value) ((value) < 0.0f ? -(value) : (value))

#define FIELD_SHIP_ROUTE_SAVED_TASK_UPDATE_PROXIMITY(state, blocked)                                      \
    do {                                                                      \
        s32 category = (s32)FIELD_SHIP_ROUTE_SAVED_TASK_TABLE(state)->path_10;                            \
        State *target = player_actor;                                         \
        if (target == 0) {                                                    \
            (blocked) = 1;                                                    \
        } else {                                                              \
            Vec3f delta;                                                       \
            f32 other;                                                        \
            delta.x = (state)->position_038.x - target->position_038.x;       \
            if (delta.x < 0.0f) delta.x = -delta.x;                          \
            delta.y = (state)->position_038.y - target->position_038.y;       \
            if (delta.y < 0.0f) delta.y = -delta.y;                          \
            delta.z = (state)->position_038.z - target->position_038.z;       \
            if (delta.z < 0.0f) delta.z = -delta.z;                          \
            other = 16800.0f - delta.x;                                  \
            delta.x = delta.x < other ? delta.x : other;                     \
            other = 14400.0f - delta.z;                                  \
            delta.z = delta.z < other ? delta.z : other;                     \
            if (delta.x > 1200.0f || delta.z > 1200.0f) {           \
                (blocked) = 1;                                                \
            } else {                                                          \
                sound_category_nearest_distance(category,                                         \
                    MAX_VALUE(delta.x, MAX_VALUE(delta.y, delta.z)));         \
                (blocked) = 0;                                                \
            }                                                                 \
        }                                                                     \
    } while (0)

/*
 * Departure from the decomp: the actor (the task's 0x270-byte payload) keeps its retail
 * layout, so its texture list (+0x100), descriptor (+0x1BC), field record (+0x1C8),
 * snapshot (+0x25C) and guard (+0x260) slots hold guest addresses (guest.h), read
 * through HOST(), and the id, saved block (+0x1EC..+0x25B, copied as retail's 0x70
 * bytes) and vectors stay at their retail offsets. In the record, the parameter list
 * (+0x10), chunk list (+0x1C) and texture list (+0x20) are guest addresses
 * (model_data.h) and +0x04 is the u32 key script_entry_test_number/script_entry_select_number take (declared
 * here as their definitions are, where the decomp passed an 8-byte pointer); parameter
 * word 3 (+0x10 of the list) is a u32 category, not the pointer the decomp declares,
 * which moved the later words. The texture list's entries, name records and cache
 * records hold guest addresses as the texture overrides read them (render_texture_bind_current_list).
 * The task's flags, state and slot 0 (host +0x28) are where the host header (task.h)
 * has them; field_ship_steer is a host function pointer (config/retail_data.json).
 * pursuer_ship_marker_texture is laid out as the void * camera_angle_panel_display declares: the texture key
 * published there is widened into the whole pointer (sign kept, so camera_angle_panel_display's -1
 * test and the key render_texture_bind_by_key takes read back), where the decomp stored 4 bytes as
 * an s32.
 * The SDK's atan2 is declared with the double parameters the bridge defines
 * (decision 0013).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Kills itself when the guard is set and stops when the route's event flag is set.
 * Near the player it switches the movement hook to pursuer_steer_toward_ship, starts the record's
 * script once in range, plays the proximity sound and publishes the bearing and the
 * texture's value; elsewhere it uses field_ship_steer_waypoints. State 0 registers the textures,
 * creates the script state and restores the saved block (manship_record_load) or starts on the
 * path by its mode; states 1..3 accelerate, cruise and brake along the path points;
 * 4 idles; 5 waits for the player to leave; 0xFF saves the block (manship_record_store_or_release),
 * releases the textures and destroys the task.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
static inline void route_check_leave(Task *task, State *state, State *target, u32 *words)
{
    u32 end = words[0];
    Vec3f delta;
    f32 other;

    delta.x = (f32)(s32)words[end - 2];
    delta.z = (f32)(s32)words[end];
    delta.x = target->position_038.x - delta.x;
    if (delta.x < 0.0f) {
        delta.x = -delta.x;
    }
    delta.z = target->position_038.z - delta.z;
    if (delta.z < 0.0f) {
        delta.z = -delta.z;
    }
    other = 16800.0f - delta.x;
    delta.x = delta.x < other ? delta.x : other;
    other = 14400.0f - delta.z;
    delta.z = delta.z < other ? delta.z : other;
    if (delta.x > 1500.0f || delta.z > 1500.0f) {
        state->field_258 = 0.0f;
        route_ship_contact_active = 0;
        task->state_19 = state->saved_state_21C;
    }
}

static inline u32 *route_words(State *state)
{
    return (u32 *)FIELD_SHIP_ROUTE_SAVED_TASK_TABLE(state);
}

void field_ship_route_saved_task(Task *task)
{
    State *state = task->payload_24;
    f32 distance;
    f32 target_delta_x;
    f32 target_delta_z;

    {
        u32 *words = route_words(state);
        u32 end_index = words[0];
        u32 route_word = words[end_index - 5];
        u32 route_used = event_flag_bits[route_word >> 5] &
            (1U << (route_word & 31));

        route_used = !!route_used;
        if (route_used != 0) {
            if (state->handle_1BC != 0) {
                collision_list_unlink(HANDLE(state));
            }
            task->state_19 = 6;
        }
    }
    if (((RouteGuard *)HOST(state->route_guard_260))->word_00 != 0) {
        task->state_19 = 0xFF;
    } else {
        State *target;

        if ((target = player_actor) == 0) {
            return;
        }
        if (task->state_19 != 0xFF && player_ship_placed == 0) {
            return;
        }
        if (task->state_19 > 1 && task->state_19 < 5 &&
            (event_flag_bits[34] & 0x8000) == 0) {
            u32 *words = route_words(state);
            u32 end_index = words[0];
            Vec3f route_delta;
            f32 route_height;
            f32 other;

            route_delta.x = (f32)(s32)words[end_index - 2];
            route_height = (f32)(s32)words[end_index - 1];
            route_delta.z = (f32)(s32)words[end_index];
            route_delta.x = target->position_038.x - route_delta.x;
            if (route_delta.x < 0.0f) {
                route_delta.x = -route_delta.x;
            }
            route_delta.z = target->position_038.z - route_delta.z;
            if (route_delta.z < 0.0f) {
                route_delta.z = -route_delta.z;
            }
            other = 16800.0f - route_delta.x;
            route_delta.x = route_delta.x < other ? route_delta.x : other;
            other = 14400.0f - route_delta.z;
            route_delta.z = route_delta.z < other ? route_delta.z : other;
            route_delta.y = target->position_038.y - route_height;
            if (route_delta.y < 0.0f) {
                route_delta.y = -route_delta.y;
            }
            route_delta.x = MAX_VALUE(route_delta.x,
                MAX_VALUE(route_delta.y, route_delta.z));

            if (route_delta.x < (f32)words[end_index - 4]) {
                field_ship_steer = pursuer_steer_toward_ship;

                target_delta_x = target->position_038.x -
                    state->position_038.x;
                if (target_delta_x < -8400.0f) {
                    target_delta_x += 16800.0f;
                } else if (target_delta_x > 8400.0f) {
                    target_delta_x -= 16800.0f;
                }
                target_delta_z = target->position_038.z -
                    state->position_038.z;
                if (target_delta_z < -7200.0f) {
                    target_delta_z += 14400.0f;
                } else if (target_delta_z > 7200.0f) {
                    target_delta_z -= 14400.0f;
                }
                distance = ABS_VALUE(target->position_038.y - state->position_038.y);

                distance = MAX_VALUE(ABS_VALUE(target_delta_x),
                    MAX_VALUE(ABS_VALUE(distance),
                        ABS_VALUE(target_delta_z)));

                {
                    u32 *current_words = route_words(state);
                    if (distance < (f32)current_words[current_words[0] - 3] &&
                        player_input_diverted == 0) {
                        player_input_diverted = 1;
                        if (script_entry_test_number(OWNER(state)->resource_04) != 0) {
                            state->field_258 = 1.0f;
                            route_ship_contact_active = 1;
                            script_entry_select_number(OWNER(state)->resource_04);
                        } else {
                            debug_print_compiled_out(field_ship_route_saved_message1);
                        }
                    }
                }

                if (state->counter_200 == 0) {
                    sound_effect_play(8, 5, 14);
                }
                state->counter_200++;
                if ((f32)(state->counter_200 * 7) > distance) {
                    state->counter_200 = 0;
                }

                state->counter_202++;
                switch (state->counter_202) {
                case 1:
                case 2: {
                    s32 angle;
                    s32 stationary = 0;
                    if (0.0f == target_delta_z && 0.0f == target_delta_x) {
                        stationary = 1;
                    }
                    if (stationary != 0) {
                        angle = 0;
                    } else {
                        angle = (s32)(10430.378f *
                            (f32)fn_802629B0(target_delta_x, target_delta_z));
                    }
                    angle = player_actor->angles_044[1] - angle + 0x4000;
                    if (task->state_19 != 0) {
                        pursuer_ship_marker_texture = (void *)(__INTPTR_TYPE__)((OwnerLink3 *)HOST(
                            ((OwnerLink2 *)HOST(((OwnerLink1 *)HOST(((OwnerRoot *)HOST(
                                OWNER(state)->root_20))->link_00))->link_08))->link_0C))->value_00;
                        pursuer_ship_marker_angle = angle;
                    }
                    break;
                }
                case 4:
                    state->counter_202 = 0;
                    break;
                default:
                    break;
                }
            } else {
                field_ship_steer = field_ship_steer_waypoints;
            }
        } else {
            field_ship_steer = field_ship_steer_waypoints;
        }
    }

    clip_planes_push();
    fog_near = view_near;
    fog_far = -1200.0f;
    view_set_near_far(view_near, -1200.0f);

    switch (task->state_19) {
    case 0: {
        FieldShipRouteSavedTaskRouteTable *table;
        u32 *cursor;
        u32 *words;
        u32 cursor_value;
        u32 table_word;
        u32 upper_bound;

        state->saved_blob_1EC[0] = 1;
        if (state->resource_100 != 0) {
            texture_cache_register_list(HOST(state->resource_100));
        }
        if (OWNER(state)->root_20 != 0) {
            texture_cache_register_list(HOST(OWNER(state)->root_20));
        }
        state->scalars_00C[0] = -1100.0f;
        state->scalars_00C[1] = -1200.0f;
        state->enabled_008 = 1;
        state->field_02C = 1;
        actor_script_state_create(task);

        state->field_0EC =
            ((Auxiliary *)HOST(OWNER(state)->auxiliary_1C))->count_00 > 1
                ? ((Auxiliary *)HOST(OWNER(state)->auxiliary_1C))->value_08
                : 0;

        state->snapshot_25C = GUEST(manship_record_load(state, 0x70));
        if (manship_record_was_new() != 0) {
            table = FIELD_SHIP_ROUTE_SAVED_TASK_TABLE(state);
            switch (table->mode_24) {
            case 0:
                task->state_19 = 4;
                state->saved_state_21C = 4;
                if (state->handle_1BC != 0) {
                    collision_list_update_world(HANDLE(state));
                }
                route_object_draw_with_textures(state);
                clip_planes_pop();
                goto done;
            case 1:
            case 2:
                state->position_038.x = (f32)table->points_3C[0];
                state->position_038.y = (f32)table->points_3C[1];
                state->position_038.z = (f32)table->points_3C[2];
                state->waypoint_210 = 1;
                state->table_index_218 =
                    FIELD_SHIP_ROUTE_SAVED_TASK_TABLE(state)->base_38 * 3 + 14;
                words = (u32 *)FIELD_SHIP_ROUTE_SAVED_TASK_TABLE(state);
                cursor = words + state->table_index_218;
                table_word = words[0];
                cursor++;
                cursor_value = cursor[0];
                upper_bound = state->table_index_218 + cursor_value + 7;
                if (table_word != upper_bound) {
                    debug_print_compiled_out(field_ship_route_saved_message2);
                }
                state->velocity_24C.x = (f32)(0.01 *
                    (f64)angle_cosine_16bit(state->angles_044[1] - 0x4000));
                state->velocity_24C.z = (f32)(0.01 *
                    (f64)-angle_sine_16bit(state->angles_044[1] - 0x4000));
                field_ship_aim_at_waypoint(state);
                task->state_19 = 1;
                state->saved_state_21C = 1;
                break;
            default:
                break;
            }
        } else {
            memcpy(state->saved_blob_1EC, SNAPSHOT(state), 0x70);
            memcpy(&state->position_038, &state->saved_position_23C, 0x0C);
            memcpy(state->angles_044, state->saved_angles_22C, 0x0C);
            if (route_ship_contact_active != 0) {
                task->state_19 = 5;
            } else {
                task->state_19 = state->saved_state_21C;
            }
            goto common;
        }
        /* fall through */
    }

    case 1: {
        FieldShipRouteSavedTaskRouteTable *table;
        Vec3f direction;
        f32 distance;
        f32 speed;
        f32 threshold;
        s32 blocked;
        s32 point_index;
        s32 *points;

        FIELD_SHIP_ROUTE_SAVED_TASK_UPDATE_PROXIMITY(state, blocked);
        if (blocked != 0) {
            if (script_actor_step(state) == 0 && skies_weather_far_ship(&state->position_038.x)) {
                route_object_draw_with_textures(state); /* skies */
            }
            goto common;
        }
        if (script_actor_step(state) != 0) {
            goto common;
        }

        point_index = state->waypoint_210 * 3;
        table = FIELD_SHIP_ROUTE_SAVED_TASK_TABLE(state);
        points = table->points_3C;
        threshold = 0.01f * (f32)table->scale_28;
        speed = 0.0f;
        distance = math_signed_sqrt(
            (state->position_038.x - (f32)points[point_index]) *
            (state->position_038.x - (f32)points[point_index]) +
            (state->position_038.y - (f32)points[point_index + 1]) *
            (state->position_038.y - (f32)points[point_index + 1]) +
            (state->position_038.z - (f32)points[point_index + 2]) *
            (state->position_038.z - (f32)points[point_index + 2]));
        memcpy(&direction, &state->velocity_24C, 0x0C);
        if (direction.x != 0.0f || direction.y != 0.0f ||
            direction.z != 0.0f) {
            f32 acceleration;

            speed = vector_normalise(&direction);
            if (speed >= threshold) {
                task->state_19 = 2;
                state->saved_state_21C = 2;
            } else {
                acceleration = 0.01f;
                state->velocity_24C.x += acceleration * direction.x;
                state->velocity_24C.y += acceleration * direction.y;
                state->velocity_24C.z += acceleration * direction.z;
            }
            field_ship_steer(state);
        } else {
            state->velocity_24C.x = (f32)(0.01 *
                (f64)angle_cosine_16bit(state->angles_044[1] - 0x4000));
            state->velocity_24C.z = (f32)(0.01 *
                (f64)-angle_sine_16bit(state->angles_044[1] - 0x4000));
            field_ship_aim_at_waypoint(state);
        }
        if (speed >= distance) {
            if (route_counter_advance_in_group(state) != 0) {
                task->state_19 = 3;
                state->saved_state_21C = 3;
            } else {
                task->state_19 = 2;
                state->saved_state_21C = 2;
            }
        }
        if (state->handle_1BC != 0) {
            collision_list_update_world(HANDLE(state));
        }
        route_object_draw_with_textures(state);
        goto common;
    }

    case 2: {
        FieldShipRouteSavedTaskRouteTable *table;
        Vec3f direction;
        f32 distance;
        f32 speed;
        s32 blocked;
        s32 point_index;
        s32 *points;

        FIELD_SHIP_ROUTE_SAVED_TASK_UPDATE_PROXIMITY(state, blocked);
        if (blocked != 0) {
            if (script_actor_step(state) == 0 && skies_weather_far_ship(&state->position_038.x)) {
                route_object_draw_with_textures(state); /* skies */
            }
            goto common;
        }
        if (script_actor_step(state) != 0) {
            goto common;
        }
        point_index = state->waypoint_210 * 3;
        table = FIELD_SHIP_ROUTE_SAVED_TASK_TABLE(state);
        points = table->points_3C;
        distance = math_signed_sqrt(
            (state->position_038.x - (f32)points[point_index]) *
            (state->position_038.x - (f32)points[point_index]) +
            (state->position_038.y - (f32)points[point_index + 1]) *
            (state->position_038.y - (f32)points[point_index + 1]) +
            (state->position_038.z - (f32)points[point_index + 2]) *
            (state->position_038.z - (f32)points[point_index + 2]));
        memcpy(&direction, &state->velocity_24C, 0x0C);
        speed = vector_normalise(&direction);
        field_ship_steer(state);
        if (speed >= distance && route_counter_advance_in_group(state) != 0) {
            task->state_19 = 3;
            state->saved_state_21C = 3;
        }
        if (state->handle_1BC != 0) {
            collision_list_update_world(HANDLE(state));
        }
        route_object_draw_with_textures(state);
        goto common;
    }

    case 3: {
        FieldShipRouteSavedTaskRouteTable *table;
        Vec3f direction;
        f32 distance;
        f32 speed;
        f32 threshold;
        s32 blocked;
        s32 point_index;
        s32 *points;

        FIELD_SHIP_ROUTE_SAVED_TASK_UPDATE_PROXIMITY(state, blocked);
        if (blocked != 0) {
            if (script_actor_step(state) == 0 && skies_weather_far_ship(&state->position_038.x)) {
                route_object_draw_with_textures(state); /* skies */
            }
            goto common;
        }
        if (script_actor_step(state) != 0) {
            goto common;
        }
        point_index = state->waypoint_210 * 3;
        table = FIELD_SHIP_ROUTE_SAVED_TASK_TABLE(state);
        points = table->points_3C;
        distance = math_signed_sqrt(
            (state->position_038.x - (f32)points[point_index]) *
            (state->position_038.x - (f32)points[point_index]) +
            (state->position_038.y - (f32)points[point_index + 1]) *
            (state->position_038.y - (f32)points[point_index + 1]) +
            (state->position_038.z - (f32)points[point_index + 2]) *
            (state->position_038.z - (f32)points[point_index + 2]));
        memcpy(&direction, &state->velocity_24C, 0x0C);
        if (distance > 0.1f) {
            speed = vector_normalise(&direction);
            threshold = 30.0f * speed;
            if (threshold > distance) {
                f32 scale = distance / threshold;
                state->velocity_24C.x *= scale;
                state->velocity_24C.y *= scale;
                state->velocity_24C.z *= scale;
            }
        } else {
            route_counter_advance_in_group(state);
            task->state_19 = 1;
            state->saved_state_21C = 1;
        }
        field_ship_steer(state);
        if (state->handle_1BC != 0) {
            collision_list_update_world(HANDLE(state));
        }
        route_object_draw_with_textures(state);
        goto common;
    }

    case 4: {
        s32 blocked;

        FIELD_SHIP_ROUTE_SAVED_TASK_UPDATE_PROXIMITY(state, blocked);
        if (blocked != 0) {
            if (script_actor_step(state) == 0 && skies_weather_far_ship(&state->position_038.x)) {
                route_object_draw_with_textures(state); /* skies */
            }
            goto common;
        }
        if (script_actor_step(state) != 0) {
            goto common;
        }
        if (state->handle_1BC != 0) {
            collision_list_update_world(HANDLE(state));
        }
        route_object_draw_with_textures(state);
        goto common;
    }

    case 5:
        script_actor_step(state);
        route_check_leave(task, state, player_actor, route_words(state));
        goto common;

    case 6:
        break;

    case 0xFF:
        if ((s8)state->saved_blob_1EC[0] != 0) {
            memcpy(state->saved_angles_22C, state->angles_044, 0x0C);
            memcpy(&state->saved_position_23C, &state->position_038, 0x0C);
            memcpy(SNAPSHOT(state), state->saved_blob_1EC, 0x70);
            manship_record_store_or_release(state->id_17A, SNAPSHOT(state));
            actor_script_state_free(state);
            if (state->resource_100 != 0) {
                texture_cache_release_list(HOST(state->resource_100), 0);
            }
            if (OWNER(state)->root_20 != 0) {
                texture_cache_release_list(HOST(OWNER(state)->root_20), 0);
            }
        }
        route_task_release(task);
        break;
    }

common:
    if (task->state_19 != 0xFF && actor_poll_sync_record(state) == 2) {
        task->state_19 = 6;
    }
    clip_planes_pop();

done:
    return;
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */
