/*
 * player_change: player changes, model descriptors, route commands and followers.
 */

#include "guest.h"
#include "task.h"
#include "msl_sqrtf.h"
#include "pad_record.h"
#include "vec3f.h"
#include "field_actor.h"
#include "live_camera.h"
#include "live_hooks.h"
#include "scene_lights.h"
#include "field_persistent_state.h"
#include "placement_command_block.h"
#include "coloured_vertex.h"
#include "route_state.h"

typedef signed int s32;

typedef unsigned int u32;
typedef unsigned short u16;
typedef float f32;
typedef signed short s16;
typedef unsigned char u8;
typedef double f64;
typedef signed char s8;
typedef int s32;

typedef struct PlayerChangeExecutePointers {
    unsigned char pad_00[0x18];
    GuestPtr field_18;
    GuestPtr field_1C;
    GuestPtr field_20;
} PlayerChangeExecutePointers;

typedef struct PlayerChangeExecuteInput {
    unsigned char pad_00[0x10];
    u32 field_10;
    unsigned char pad_14[0x8];
    u32 field_1C;
} PlayerChangeExecuteInput;

typedef struct PlayerChangeExecuteRoute {
    unsigned char pad_000[0x38];
    unsigned char field_038[0x0C];
    unsigned char field_044[0x0C];
    unsigned char field_050[0x78];
    u32 field_0C8;
    unsigned char pad_0CC[0x18];
    u32 field_0E4;
    u32 field_0E8;
    unsigned char pad_0EC[0x4];
    u32 field_0F0;
    unsigned char pad_0F4[0x0C];
    u32 field_100;
    unsigned char pad_104[0x68];
    u16 field_16C;
    u16 pad_16E;
    u16 field_170;
    u16 field_172;
    unsigned char pad_174[0x6];
    u16 field_17A;
    unsigned char pad_17C[0x10];
    f32 field_18C;
    unsigned char pad_190[0x0C];
    u32 field_19C;
    f32 field_1A0;
    f32 field_1A4;
    unsigned char pad_1A8[0x14];
    GuestPtr field_1BC;
    unsigned char pad_1C0[0x8];
    GuestPtr input_1C8;
} PlayerChangeExecuteRoute;

typedef struct PlayerChangeExecuteShip {
    unsigned char pad_00[0x24];
    PlayerChangeExecuteRoute *route_24;
} PlayerChangeExecuteShip;

typedef struct PlayerChangeExecuteEntry {
    unsigned char pad_00[0x94];
    f32 field_94;
    f32 field_98;
    f32 field_9C;
    f32 field_A0;
} PlayerChangeExecuteEntry;

typedef struct PlayerPoseCarryAndSnapshotObj {
    char pad_00[0x38];
    char field_38[0x24];
    char pad_5c[0xA8];
    char field_104[0x24];
    char pad_128[0x90];
    unsigned int field_1b8 /* guest address: void * */;
} PlayerPoseCarryAndSnapshotObj;

typedef struct PlayerStickMovePitchedFlags {
    u8 pad_00[0x84];
    u32 flags_84;
} PlayerStickMovePitchedFlags;

typedef struct GroundFloorPositionUnlessBarredCollision {
    unsigned char pad00[0x24];
    u16 flags24;
} GroundFloorPositionUnlessBarredCollision;

typedef struct PoseFindFreeSpotAlongAxisPose {
    Vec3f position_00;
    u8 pad_0C[4];
    s32 angle_10;
    u8 pad_14[0x10];
} PoseFindFreeSpotAlongAxisPose;

typedef f32 PoseFindFreeSpotAlongAxisMatrix[4][4];

typedef struct Position {
    Vec3f position;
    u8 pad_0C[4];
    s32 angle_10;
} Position;

typedef struct CollisionState {
    u8 pad_00[0x24];
    u16 flags_24;
    u8 pad_26[0x0E];
} CollisionState;

typedef struct PlayerFloorTestDispatchObject {
    u8 pad_00[0x38];
    u8 field_38[0x24];
    u8 pad_5c[0xA8];
    u8 field_104[0x24];
    u8 pad_128[0x90];
    unsigned int field_1b8 /* guest address: void * */;
} PlayerFloorTestDispatchObject;

typedef struct CollisionResource CollisionResource;

typedef struct CollisionOwner CollisionOwner;

typedef struct RouteMatchContext {
    u8 pad_00[0x0C];
    int active_type_0C;
    GuestPtr left_node_10;
    unsigned int left_resource_14;
    int helper_type_18;
    GuestPtr right_node_1C;
    unsigned int right_resource_20;
} RouteMatchContext;

typedef struct RouteDefaults {
    u16 field_74;
    u16 field_76;
    f32 field_78;
    f32 field_7C;
    f32 field_80;
    u32 field_84;
    u32 field_88;
    u32 field_8C;
    u32 field_90;
    f32 field_94;
    f32 field_98;
    f32 field_9C;
    f32 field_A0;
    u32 field_A4;
    u32 field_A8;
    u32 field_AC;
    u32 field_B0;
} RouteDefaults;

typedef struct RouteObject {
    u8 pad_00[0x74];
    RouteDefaults defaults;
} RouteObject;

typedef struct Owner Owner;

typedef struct Inner Inner;

typedef struct RouteDescriptor {
    u8 pad_00[0x12];
    u16 type_12;
    u8 pad_14[0x4];
    unsigned int field_18 /* guest address: void * */;
    u8 pad_1C[0x4];
    unsigned int field_20 /* guest address: void * */;
} RouteDescriptor;

typedef struct RouteLink {
    u8 pad_00[0x10];
    void *field_10;
} RouteLink;

typedef struct PlayerClimbBeginRouteState {
    u8 pad_00[0x38];
    u8 field_38[0xC];
    u8 pad_44[0xB4 - 0x44];
    f32 field_B4;
    f32 field_B8;
    f32 field_BC;
    s32 field_C0;
    s32 field_C4;
    s32 field_C8;
    u8 pad_CC[0x164 - 0xCC];
    f32 field_164;
    u8 pad_168[0x16C - 0x168];
    s16 field_16C;
    u8 pad_16E[0x170 - 0x16E];
    u16 field_170;
    u16 field_172;
    u8 pad_174[0x1C4 - 0x174];
    unsigned int field_1C4 /* guest address: RouteLink * */;
} PlayerClimbBeginRouteState;

typedef struct RouteRuntime {
    u8 pad_00[0x88];
    u32 flags_88;
} RouteRuntime;

typedef struct RouteResource {
    u8 pad_00[0x12];
    u16 type_12;
} RouteResource;

typedef struct PlayerClimbEndAtVolumeRouteDescriptor {
    u8 pad_00[0x10];
    RouteResource *resource_10;
} PlayerClimbEndAtVolumeRouteDescriptor;

typedef struct PlayerClimbEndAtVolumeRouteState {
    u8 pad_000[0xB4];
    f32 value_B4;
    f32 value_B8;
    f32 value_BC;
    s32 value_C0;
    s32 value_C4;
    s32 value_C8;
    u8 pad_0CC[0xA0];
    s16 value_16C;
    u16 pad_16E;
    u16 value_170;
    u16 value_172;
    u8 pad_174[0x50];
    unsigned int descriptor_1C4 /* guest address: PlayerClimbEndAtVolumeRouteDescriptor * */;
} PlayerClimbEndAtVolumeRouteState;

typedef struct PlayerMotionOffsetsClearState {
    unsigned char pad00[0xB4];
    f32 valueB4;
    f32 valueB8;
    f32 valueBC;
    s32 valueC0;
    s32 valueC4;
    s32 valueC8;
    unsigned char padCC[0xA0];
    s16 value16C;
} PlayerMotionOffsetsClearState;

typedef struct Resource {
    char pad_00[8];
    u32 id;
    char pad_0C[6];
    u16 type;
    char pad_14[4];
    GuestPtr position;
} Resource;

typedef struct Selection {
    Resource *current_primary, *previous_primary;
    Resource *current_secondary, *previous_secondary;
} Selection;

typedef struct Route {
    char pad_00[0x38];
    float position[3];
    char pad_44[0x180];
    GuestPtr selection;
    GuestPtr excluded;
} Route;

typedef struct RouteKey {
    u32 unknown, id;
} RouteKey;

typedef struct Descriptor {
    char pad_00[0x18];
    GuestPtr field_18;
    char pad_1C[4];
    GuestPtr field_20;
    GuestPtr field_24;
    GuestPtr field_28;
} Descriptor;

typedef struct PlayerScanTouchVolumesDescriptor {
    u8 pad_00[0x18];
    unsigned int field_18 /* guest address: f32 * */;
    u8 pad_1C[4];
    unsigned int field_20 /* guest address: u32 * */;
    unsigned int field_24 /* guest address: void * */;
    unsigned int field_28 /* guest address: void * */;
} PlayerScanTouchVolumesDescriptor;

typedef struct PlayerScanTouchVolumesRouteObject {
    u8 pad_000[0x38];
    f32 position_038[3];
    u32 rotation_044[3];
    u8 pad_050[0x1BC - 0x50];
    unsigned int descriptor_1BC /* guest address: PlayerScanTouchVolumesDescriptor * */;
    unsigned int descriptor_1C0 /* guest address: PlayerScanTouchVolumesDescriptor * */;
} PlayerScanTouchVolumesRouteObject;

typedef struct PlayerApplyRouteCommandRouteRecord {
    u8 pad_00[0x24];
    u16 field_24;
    u16 field_26;
    u16 field_28;
    u16 field_2a;
    u16 field_2c;
    u16 field_2e;
    u16 field_30;
} PlayerApplyRouteCommandRouteRecord;

typedef struct PlayerApplyRouteCommandRouteCommand {
    s32 kind_00;
    s32 limit_04;
    f32 values_08[6];
} PlayerApplyRouteCommandRouteCommand;

typedef struct RouteCommandResetState {
    s32 value_00;
    s32 limit_04;
    f32 values_08[6];
} RouteCommandResetState;

typedef struct PlayerFootstepSoundsObjectInner {
    char pad_00[0x24];
    u16 flags_24;
} PlayerFootstepSoundsObjectInner;

typedef struct PlayerFootstepSoundsObject {
    char pad_000[0x170];
    u16 state_170;
    char pad_172[0x18c - 0x172];
    f32 field_18c;
    f32 field_190;
    char pad_194[0x19c - 0x194];
    s32 field_19c;
    char pad_1a0[0x1b8 - 0x1a0];
    unsigned int field_1b8 /* guest address: PlayerFootstepSoundsObjectInner * */;
} PlayerFootstepSoundsObject;

typedef struct FieldShipSpawnWakeObjectTable {
    char pad_00[0x14];
    GuestPtr entries_14;
    char pad_18[0x1C - 0x18];
    GuestPtr entries_1C;
} FieldShipSpawnWakeObjectTable;

typedef struct FieldShipSpawnWakeDataTable {
    char pad_00[0x20];
    s32 count_20;
} FieldShipSpawnWakeDataTable;

typedef struct FieldShipSpawnWakeObject {
    char pad_000[0x38];
    f32 x_038;
    f32 y_03c;
    f32 z_040;
    u32 rot_044;
    u32 rot_048;
    u32 rot_04c;
    char pad_050[0x170 - 0x50];
    u16 state_170;
    char pad_172[0x18C - 0x172];
    f32 field_18c;
    f32 field_190;
    char pad_194[0x19C - 0x194];
    s32 field_19c;
    char pad_1A0[0x1B8 - 0x1A0];
    GuestPtr field_1b8;
    char pad_1BC[0x1C8 - 0x1BC];
    GuestPtr field_1c8;
} FieldShipSpawnWakeObject;

typedef struct FieldShipSpawnWakeRouteObject {
    char pad_000[0x38];
    f32 x_038;
    f32 y_03c;
    f32 z_040;
    u32 rot_044;
    u32 rot_048;
    u32 rot_04c;
    char pad_050[0xB4 - 0x50];
    f32 field_0b4;
    f32 field_0b8;
    f32 field_0bc;
    char pad_0C0[0xE4 - 0xC0];
    GuestPtr field_0e4;
    GuestPtr field_0e8;
    char pad_0EC[0x100 - 0xEC];
    GuestPtr field_100;
    char pad_104[0x16C - 0x104];
    u16 field_16c;
    char pad_16E[0x190 - 0x16E];
    f32 field_190;
    char pad_194[0x24C - 0x194];
    f32 field_24c;
    f32 field_250;
    f32 field_254;
    f32 field_258;
} FieldShipSpawnWakeRouteObject;

typedef struct FieldShipSpawnWakeRouteTask {
    char pad_00[0x24];
    FieldShipSpawnWakeRouteObject *route_24;
} FieldShipSpawnWakeRouteTask;

typedef struct FollowerPlaceBesideShipPlacement {
    Vec3f position;
    s32 rotation[3];
    f32 speed_50;
    f32 step_54;
    f32 reach_58;
} FollowerPlaceBesideShipPlacement;

typedef struct FollowerPlaceBesideShipList {
    s32 count_00;
    u8 pad_04[0x8];
    u32 value_0C;
} FollowerPlaceBesideShipList;

typedef struct FollowerPlaceBesideShipTables {
    s32 count_00;
    GuestPtr entries_04[3];
} FollowerPlaceBesideShipTables;

typedef struct FollowerPlaceBesideShipConfig {
    u8 pad_00[0x10];
    GuestPtr list_10;
    GuestPtr tables_14;
} FollowerPlaceBesideShipConfig;

typedef struct FollowerPlaceBesideShipMover {
    u8 pad_00[0x178];
    s32 mode_178;
} FollowerPlaceBesideShipMover;

typedef struct FollowerPlaceBesideShipActor {
    u8 pad_00[0x38];
    FollowerPlaceBesideShipPlacement placement;
    u8 pad_5C[0x58];
    Vec3f velocity_B4;
    s32 spin_C0[3];
    u8 pad_CC[0x18];
    u32 motion_E4;
    GuestPtr motion_E8;
    u8 pad_EC[0x80];
    s16 flag_16C;
    s16 flag_16E;
    u8 pad_170[0xA];
    u16 id_17A;
    u8 pad_17C[0x10];
    f32 height_18C;
    u8 pad_190[0x38];
    GuestPtr config_1C8;
    u8 pad_1CC[0xC];
    GuestPtr mover_1D8;
} FollowerPlaceBesideShipActor;

typedef struct StageClassFromTableRoutePair {
    s32 route_id;
    s8 route_letter;
    s8 pad_05[3];
} StageClassFromTableRoutePair;

typedef struct FollowerSampleOffsetAnimation {
    GuestPtr tracks_00;
    u32 frame_count_04;
    u16 channel_mask_08;
    u16 flags_0A;
} FollowerSampleOffsetAnimation;

typedef struct FollowerSampleOffsetTrackSet {
    GuestPtr position_00;
    GuestPtr rotation_04;
} FollowerSampleOffsetTrackSet;

typedef struct FollowerSampleOffsetOutput {
    Vec3f position;
    s32 rotation[3];
} FollowerSampleOffsetOutput;

typedef struct PlayerRouteObjectSetupObject {
    u32 field_00;
    u32 field_04;
    unsigned char data_08[0x30];
    f32 field_38;
    f32 field_3c;
    f32 field_40;
    u32 field_44;
    u32 field_48;
    u32 field_4c;
    unsigned char data_50[0x120];
    u16 state_170;
    u16 state_172;
    unsigned char data_174[0x34];
    f32 field_1a8;
    unsigned char data_1ac[0xC];
    unsigned int field_1b8 /* guest address: void * */;
    unsigned char data_1bc[0x8];
    unsigned int field_1c4 /* guest address: void * */;
} PlayerRouteObjectSetupObject;

typedef struct PlayerRouteObjectSetupEntry {
    unsigned char data_00[0x94];
    f32 field_94;
    f32 field_98;
    f32 field_9c;
    f32 field_a0;
} PlayerRouteObjectSetupEntry;

typedef struct PlayerLookModeFadeObject {
    unsigned char pad_00[0x1C];
    f32 field_1C;
} PlayerLookModeFadeObject;

typedef struct PlayerLookModeFadeEntry {
    unsigned char pad_00[0x2C];
    f32 field_2C;
    unsigned char pad_30[0x74];
} PlayerLookModeFadeEntry;

typedef struct PlayerActUpdateGate {
    s32 first;
    s32 second;
    s32 third;
} PlayerActUpdateGate;

typedef struct PlayerActUpdateLink {
    u8 pad_00[0x18];
    unsigned int field_18 /* guest address: void * */;
    unsigned int field_1c /* guest address: void * */;
    unsigned int field_20 /* guest address: void * */;
    unsigned int field_24 /* guest address: void * */;
    unsigned int field_28 /* guest address: void * */;
} PlayerActUpdateLink;

typedef struct PlayerActUpdateRoute {
    u8 pad_00[0x38];
    f32 field_38;
    f32 field_3c;
    f32 field_40;
    u32 field_44;
    u32 field_48;
    u32 field_4c;
    u8 pad_50[0xB4 - 0x50];
    unsigned int field_b4 /* guest address: void * */;
    u8 pad_b8[0xC0 - 0xB8];
    unsigned int field_c0 /* guest address: void * */;
    u8 pad_c4[0x104 - 0xC4];
    f32 field_104;
    u8 pad_108[0x170 - 0x108];
    u16 state_170;
    u8 pad_172[0x1BC - 0x172];
    unsigned int field_1bc /* guest address: PlayerActUpdateLink * */;
    unsigned int field_1c0 /* guest address: PlayerActUpdateLink * */;
} PlayerActUpdateRoute;

typedef struct PlayerActUpdateTask {
    u8 pad_00[0x24];
    PlayerActUpdateRoute *route_24;
} PlayerActUpdateTask;

typedef struct PlayerChangeTakeMotionRoute PlayerChangeTakeMotionRoute;
typedef struct PlayerChangeTakeMotionTask {
    unsigned char pad_00[0x24];
    struct PlayerChangeTakeMotionRoute *route_24;
} PlayerChangeTakeMotionTask;

typedef struct PlayerChangeTakeMotionRoute {
    unsigned char pad_000[0x44];
    u32 field_044;
    unsigned char pad_048[0xE8 - 0x48];
    u32 field_0E8;
    unsigned char pad_0EC[0xF0 - 0xEC];
    u32 field_0F0;
    unsigned char pad_0F4[0x170 - 0xF4];
    u16 state_170;
    u16 field_172;
    unsigned char pad_174[0x18C - 0x174];
    f32 field_18C;
    unsigned char pad_190[0x19C - 0x190];
    s32 field_19C;
    f32 field_1A0;
} PlayerChangeTakeMotionRoute;

typedef struct ObjPlayerActTaskList {
    s32 count_00;
    GuestPtr entries_04[1];
} ObjPlayerActTaskList;

typedef struct ObjPlayerActTaskGroup {
    u8 pad_00[0x14];
    GuestPtr list_14;
} ObjPlayerActTaskGroup;

typedef struct ObjPlayerActTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    FieldActor *route_24;
} ObjPlayerActTaskTask;

typedef struct Params {
    u32 id; float x,z,radius,top,bottom,chance; u32 max,flash,step;
} Params;

typedef struct Group { u8 unknown[0x10]; unsigned int params /* guest address: Params * */; } Group;

typedef struct FldRainTaskRoute {
    u8 unknown00[0x38]; float x,y,z; u8 unknown44[0x184]; unsigned int group /* guest address: Group * */;
    u8 unknown1CC[0x40]; int phase,flashing,alpha;
} FldRainTaskRoute;

typedef struct Task { u8 unknown00[0x19]; u8 state; u8 unknown1A[6]; float value; FldRainTaskRoute *route; } Task;

typedef struct Context { u32 words[10]; } Context;

_Static_assert(__builtin_offsetof(PlayerChangeExecutePointers, field_20) == 0x20, "the volume list header keeps its retail offsets");
_Static_assert(__builtin_offsetof(PlayerChangeExecuteRoute, field_0E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(PlayerChangeExecuteRoute, field_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(PlayerChangeExecuteRoute, field_17A) == 0x17A, "actor +0x17A keeps its retail offset");
_Static_assert(__builtin_offsetof(PlayerChangeExecuteRoute, field_1A4) == 0x1A4, "actor +0x1A4 keeps its retail offset");
_Static_assert(__builtin_offsetof(PlayerChangeExecuteRoute, field_1BC) == 0x1BC, "actor model descriptor is retail +0x1BC");
_Static_assert(__builtin_offsetof(PlayerChangeExecuteRoute, input_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(PlayerChangeExecuteRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(PlayerChangeExecuteShip, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(RouteMatchContext, right_node_1C) == 0x1C, "collision_match_context keeps its retail layout (collision_lists_touch)");
_Static_assert(sizeof(RouteMatchContext) == 0x24, "collision_match_context is 0x24 retail bytes");
_Static_assert(__builtin_offsetof(Resource, position) == 0x18, "the volume list header keeps its retail offsets");
_Static_assert(__builtin_offsetof(Route, selection) == 0x1C4, "actor selection slot is retail +0x1C4");
_Static_assert(__builtin_offsetof(Route, excluded) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(Route) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Descriptor, field_28) == 0x28, "the volume list header keeps its retail offsets");
_Static_assert(__builtin_offsetof(FieldShipSpawnWakeObjectTable, entries_1C) == 0x1C, "record chunk list is retail +0x1C");
_Static_assert(__builtin_offsetof(FieldShipSpawnWakeObject, field_1b8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(FieldShipSpawnWakeObject, field_1c8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(FieldShipSpawnWakeObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(FieldShipSpawnWakeRouteObject, field_0e4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(FieldShipSpawnWakeRouteObject, field_0e8) == 0x0E8, "actor motion slot is retail +0xE8");
_Static_assert(__builtin_offsetof(FieldShipSpawnWakeRouteObject, field_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(FieldShipSpawnWakeRouteObject, field_258) == 0x258, "actor +0x258 keeps its retail offset");
_Static_assert(sizeof(FieldShipSpawnWakeRouteObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(FieldShipSpawnWakeRouteTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(FollowerPlaceBesideShipActor, motion_E4) == 0x0E4, "actor model word is retail +0xE4");
_Static_assert(__builtin_offsetof(FollowerPlaceBesideShipActor, id_17A) == 0x17A, "actor id is retail +0x17A");
_Static_assert(__builtin_offsetof(FollowerPlaceBesideShipActor, height_18C) == 0x18C, "actor +0x18C keeps its retail offset");
_Static_assert(__builtin_offsetof(FollowerPlaceBesideShipActor, config_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(FollowerPlaceBesideShipActor, mover_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(sizeof(FollowerPlaceBesideShipActor) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(FollowerPlaceBesideShipMover) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(FollowerPlaceBesideShipConfig, tables_14) == 0x14, "record model list is retail +0x14");
_Static_assert(__builtin_offsetof(ObjPlayerActTaskGroup, list_14) == 0x14, "record model list is retail +0x14");
_Static_assert(__builtin_offsetof(ObjPlayerActTaskTask, route_24) == 0x28, "task slot 0 is host +0x28 (task.h)");

extern const char player_change_execute_message1[];
extern const char player_change_execute_message2[];
extern char player_model_path[];
extern char fld_rain_message[];
extern int ship_special_volume_types[8];
extern void (*player_action_handlers[])(PlayerActUpdateRoute *);
extern StageClassFromTableRoutePair follower_stages[];
extern f32 player_step_effects[];
extern PlayerChangeExecuteEntry player_variant_records[];
extern f32 stick_history[];
extern ColouredVertex rain_screen_quad[];
extern u8 floor_probe_accepted_samples[];
extern u8 player_floor_probe_offsets[];
extern PlacementCommandBlock placement_command_block;
extern FieldPersistentState field_persistent_state;
extern RouteMatchContext collision_match_context;
extern SceneLights scene_lights;
extern PlayerStickMovePitchedFlags event_flag_bits;
extern RouteDefaults camera_default_request;
extern LiveCamera live_camera;
extern RouteState party_route;
extern StageClassFromTableRoutePair follower_excluded_route;
extern u8 footstep_sound_ids[8];
extern s32 field_puzzle_look_gate;
extern u32 player_touching_volume;
extern u32 player_change_id;
extern u32 player_change_saved_textures;
extern u32 player_change_saved_volumes;
extern u32 player_change_saved_parameters;
extern u32 player_change_saved_chunks;
extern s32 player_change_skip_motion;
extern s32 stick_history_cursor;
extern Resource *player_special_volume;
extern s32 follower_stage_class;
extern s32 player_control_locked;
extern u32 player_change_saved_model;
extern u32 player_change_request;
extern int player_climbing_flag;
extern int player_script_held;
extern u16 floor_encounter_zone;
extern f32 encounter_move_amount;
extern RouteResource *selected_stop_volume;
extern RouteResource *climb_end_volume;
extern RouteDescriptor *player_climb_volume;
extern f32 player_turn_rate;
extern f32 ladder_motion_rate;
extern f32 player_stick_speed_copy;
extern f32 player_run_speed;
extern f32 player_walk_speed;
extern f32 player_stick_speed_scale;
extern f32 player_walk_motion_rate;
extern s32 player_still_frames;
extern s32 encounter_gate;
extern s32 player_input_diverted;
extern s32 player_is_ship;
extern Resource *player_examined_volume;
extern PlayerChangeExecuteRoute *player_actor;
extern void *player_task;
extern s32 player_footprint_points;
extern u16 player_resume_route_id;
extern s32 player_resume_heading;
extern f32 player_resume_z;
extern f32 player_resume_y;
extern f32 player_resume_x;
extern s32 fade_overlay_shown;
extern s32 screen_fading;
extern s32 object_draw_cull_off;
extern s32 route_fog_draw_unlit;
extern s32 field_after_battle;
extern const f32 lbl_80349E30;

extern double __fabs(double value);
extern void motion_sampler_rotation_channel(s32 *output, s32 flag);
extern void motion_sampler_position_channel(Vec3f *output, s32 flag);
extern void motion_sampler_select(FollowerSampleOffsetAnimation *animation, f32 frame);
extern void camera_player_hook_stub(s32 value);
extern f32 camera_reference_distance_squared(PlayerLookModeFadeObject *, f32);
extern void camera_look_mode_leave(void);
extern s32 camera_look_mode_enter(void);
extern s8 camera_kind_current(void);
extern void camera_task_request_shutdown(void);
extern void field_camera_task_create(void);
extern void route_task_release(ObjPlayerActTaskTask *task);
extern PlayerChangeExecuteShip *field_record_spawned_object(u32 id);
extern void *field_data_request(char *path, int value);
extern void fading_model_task(void);
extern s32 point_sector_from_facing_origin(void *origin, void *angles, void *point);
extern void player_variant_footprint(s32 index);
extern s32 player_variant_index(void);
/* skies: --quick-diving (src/features/quickmove/quick_move.c, docs/quick-move.md): scales
 * the movement globals for the diving suit; with it off it changes nothing */
extern void skies_quick_diving_variant(s32 index);
extern s32 script_actor_step(FieldActor *route);
extern void script_handler_install(PlayerChangeExecuteRoute *state, s32 route, void (*callback)(void));
extern void actor_script_state_free(PlayerChangeExecuteRoute *state);
extern void actor_script_state_create(void *task);
extern void task_flag_finished_set(Owner *);
extern FieldShipSpawnWakeRouteTask *route_actor_task_spawn(void *allocator, void *kind);
extern int draw_context_pop(Context *);
extern int draw_context_push(Context *);
extern void draw_context_init_default(Context *);
extern void idle_dimmer_reset_counter(void);
extern float screen_depth_map_range(float);
extern void debug_print_compiled_out(const char *fmt, ...);
extern s32 words_blocks_equal(Vec3f *a, Vec3f *b, s32 size);
extern void words_copy_block(void* dst, void* src, int size);
extern void arena_free_list0(void *);
extern void arena_free_list0_clone(void *resource);
extern void *arena_allocate_tracked(s32 size);
extern void route_object_draw_blended(FieldActor *);
extern void route_object_draw_with_textures(FieldActor *);
extern void route_object_draw_deferred_fog(FollowerPlaceBesideShipActor *actor);
extern void actor_note_selected_change(s32 selector, PlayerChangeExecuteRoute *state);
extern void script_entry_select_number(u32);
extern int script_entry_test_number(u32);
extern void sound_effect_play(s32, s32, s32);
extern void volume_push_out(Vec3f *result, void *field_10, void *field_1c);
extern void collision_list_update_world(CollisionResource *resource);
extern void collision_list_unlink(void *);
extern CollisionResource *collision_list_notify_next(CollisionResource *source, CollisionResource *after);
extern CollisionResource *collision_list_touch_notify(CollisionResource *source);
extern void resource_carry_point_resolved(void* dst, void* src, void* value);
extern int ground_floor_position(void *position, GroundFloorPositionUnlessBarredCollision *collision);
extern void *ground_probe_state_new(s32 first, s32 second, s32 third);
extern void ground_probe_state_init(s32 first, int second, PlayerApplyRouteCommandRouteRecord *record);
extern void texture_cache_release_list(void *model, s32 mode);
extern void texture_cache_register_list(void *model);
extern s32 camera_yaw_between_points(Vec3f *first, Vec3f *second);
extern s32 camera_pitch_between_points(void *view, Vec3f *point);
extern int game_rand(void);
extern double fn_802629B0(double arg0, double arg1);
extern float geometry_points_distance(float *, float *);
extern void primitive_coloured_strip_2d(ColouredVertex *, int, int);
extern void render_matrix_transform_point(void *matrix, Vec3f *input, Vec3f *output);
extern void render_matrix_transform_direction(PoseFindFreeSpotAlongAxisMatrix matrix, const Vec3f *input, Vec3f *output);
extern void render_matrix_rotate_zyx(void *matrix, s32 x, u32 y, s32 z);
extern void render_matrix_rotate_y(PoseFindFreeSpotAlongAxisMatrix matrix, s32 angle);
extern void render_matrix_scale(PoseFindFreeSpotAlongAxisMatrix matrix, f32 x, f32 y, f32 z);
extern f32 vector_length(Vec3f *vector);
extern void render_matrix_set_identity(void *matrix);
extern f32 vector_normalise(Vec3f *vector);

void player_change_execute(s32 member);
void player_change_post(int value);
void player_pose_carry_and_snapshot(PlayerPoseCarryAndSnapshotObj* arg);
f32 player_stick_move_pitched(FieldActor *actor, Vec3f *previous);
void stick_vector_smooth(const Vec3f *in, Vec3f *out);
int ground_floor_position_unless_barred(void *position, GroundFloorPositionUnlessBarredCollision *collision);
s32 pose_find_free_spot_along_axis(s32 axis, PoseFindFreeSpotAlongAxisPose *pose, void *owner, f32 limit, f32 step);
s32 floor_probe_sample_points(s32 mode, Position *position, Vec3f *offsets, CollisionState *collision);
s32 player_floor_test_dispatch(PlayerFloorTestDispatchObject *arg);
s32 pose_find_free_spot_on_arc(Vec3f *center, PoseFindFreeSpotAlongAxisPose *pose, f32 start_angle, f32 end_angle, f32 step, void *owner);
void field_ship_push_out_volumes(CollisionOwner *owner);
void object_param_block_set_defaults(s32 type, RouteObject *route);
void field_player_volume_push(CollisionOwner *owner);
s32 player_action_class(void);
void field_object_release_model(Owner *owner);
s32 player_climb_begin(PlayerClimbBeginRouteState *state, RouteDescriptor *descriptor);
s32 player_climb_end_at_volume(PlayerClimbEndAtVolumeRouteState *state, RouteResource *resource);
void player_motion_offsets_clear(PlayerMotionOffsetsClearState *state);
int field_ship_nearest_target(int mode, Route *route, void *list);
void collision_list_follow_actor(void *source, Descriptor *descriptor);
s32 player_scan_touch_volumes(PlayerScanTouchVolumesRouteObject *source);
void player_apply_route_command(FieldActor *object);
void route_command_reset(void);
void route_command_publish_kind1(s32 value, float a, float b, float c, float d);
void route_command_publish_kind2(s32 value, float a, float b, float c, float d, float e, float f);
void player_footstep_sounds(PlayerFootstepSoundsObject *player);
s32 field_ship_spawn_wake(FieldShipSpawnWakeObject *ship);
void player_object_draw(FieldActor *actor);
void player_object_draw_with_follower(FieldActor *actor);
void follower_place_beside_ship(FollowerPlaceBesideShipActor *actor);
void stage_class_from_table(void);
void follower_sample_offset(FollowerSampleOffsetOutput *output, FieldActor *transform, FollowerSampleOffsetAnimation *animation, f32 frame);
void player_route_object_setup(PlayerRouteObjectSetupObject *player);
void player_look_mode_fade(PlayerLookModeFadeObject *player);
void player_act_update(PlayerActUpdateTask *task);
void player_change_take_motion(PlayerChangeTakeMotionTask *task, PlayerChangeTakeMotionRoute *source);
void obj_player_act_task(ObjPlayerActTaskTask *task);
void *player_model_request(void);
void fld_rain_task(Task *task);
f32 points_distance_or_zero(Vec3f *a, Vec3f *b);
void point_difference(Vec3f *out, const Vec3f *left, const Vec3f *right);
f32 bspline_basis(f32 t, s32 index, s32 last, s32 order, s32 first);

/* --- 0x8011622C: execute a pending player change --- */

#define DESCRIPTOR(route) ((PlayerChangeExecutePointers *)HOST((route)->field_1BC))

#define INPUT(route) ((PlayerChangeExecuteInput *)HOST((route)->input_1C8))

/*
 * Departure from the decomp: the
 * actors (the player's, player_actor, and the ship's found through field_record_spawned_object) keep
 * their retail layout, so their +0x1BC model descriptor and +0x1C8 field record slots
 * are guest addresses (guest.h), like the +0xE4/+0xE8/+0xF0/+0x100 words the decomp
 * already copies as u32. The descriptor saved in the 32-bit global player_change_saved_volumes is
 * therefore its guest address, as on the console. The ship task's slot 0 is at host
 * +0x28 (task.h). The descriptor is a collision volume list (collision_list_from_tree), which
 * keeps its retail layout (collision_list_update_world, collision_list_new_box), so its +0x18/+0x1C/+0x20
 * position, scale and rotation words get the guest addresses of the actor's own
 * vectors, stored with GUEST(). player_change_take_motion, installed as script callback 13, is
 * a retail function.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Executes a pending player-change request (player_change_request, "plchg"): swaps the player
 * object onto another object's route data, or restores the saved original for
 * 0x7FFFFFFF or the player's own id.
 */

/*
 * player_change_execute: execute a pending player change.
 *
 * Game: changes how Vyse looks (player_change_request, "plchg"): swaps the player object onto another
 *   object's route data, or restores the saved original for 0x7FFFFFFF or the player's own id;
 *   then sets the movement globals (speed scale player_walk_motion_rate, walk and run thresholds, motion
 *   rate) from the variant's entry of player_variant_records. The diving suit in Mt. Kazai's flooded
 *   halls is variant 50500 (index 4), whose entry halves them (docs/game/moving-around.md).
 * In: member, the requested object id; the variant player_change_id.
 * Out: nothing.
 * Side effects: rewrites the player object, its route data and the movement globals. With
 *   --quick-diving, doubles the diving suit's movement globals after they are set
 *   (skies_quick_diving_variant).
 * Confirmed: session 36's replay: the variant watch shows 50500 at each flooded hall (frames 1945,
 *   4324, 8329, ...), and with --quick-diving the autopilot crossed 8380 to the hall's end in
 *   1,289 walking frames against 2,514, on the same path (docs/quick-move.md).
 */
void player_change_execute(s32 member) {
    PlayerChangeExecuteRoute *state;
    PlayerChangeExecuteRoute *route;
    PlayerChangeExecuteShip *ship;
    u16 id;
    f32 zero;
    f32 old;

    if (player_change_request == 0) {
        return;
    }

    actor_script_state_free(player_actor);

    if (member == 0x7FFFFFFF) {
        goto restore;
    }

    id = (u16)member;
    if (id == player_actor->field_17A) {
        goto restore;
    }

    /* "Player Change Error 2 Times !!"; player_change_saved_model is the saved +0xE4 word. */
    if (player_change_saved_model != 0) {
        debug_print_compiled_out(player_change_execute_message1);
    }

    ship = field_record_spawned_object(id);
    if (ship == 0) {
        /* "Can't Search Player Sub Task(plchg)"; retail still dereferences ship. */
        debug_print_compiled_out(player_change_execute_message2);
    }

    state = player_actor;
    route = ship->route_24;
    /* Save the player's fields for the later restore. */
    player_change_saved_model = state->field_0E4;
    player_change_saved_chunks = INPUT(state)->field_1C;
    player_change_saved_parameters = INPUT(state)->field_10;
    /* Pointer saved in a 32-bit global: the slot's guest address. */
    player_change_saved_volumes = state->field_1BC;
    player_change_saved_textures = state->field_100;
    player_change_id = id;
    state->field_0E4 = route->field_0E4;
    INPUT(player_actor)->field_1C = INPUT(route)->field_1C;
    INPUT(player_actor)->field_10 = INPUT(route)->field_10;
    player_actor->field_100 = route->field_100;
    player_actor->field_1BC = route->field_1BC;
    DESCRIPTOR(player_actor)->field_18 = GUEST(player_actor->field_038);
    DESCRIPTOR(player_actor)->field_1C = GUEST(player_actor->field_050);
    DESCRIPTOR(player_actor)->field_20 = GUEST(player_actor->field_044);
    player_actor->field_170 = 1;
    player_actor->field_172 = 0;
    player_actor->field_16C = 0;
    player_actor->field_0C8 = 0;
    actor_note_selected_change(1, player_actor);

    state = player_actor;
    zero = 0.0f;
    state->field_0F0 = state->field_0E8;
    old = player_actor->field_18C;
    player_actor->field_1A0 = old;
    player_actor->field_18C = zero;
    player_actor->field_1A4 = zero;
    player_actor->field_19C = 1;
    player_still_frames = 0;
    goto common_tail;

restore:
    if (player_change_saved_model != 0) {
        ship = field_record_spawned_object(player_change_id);
        if (ship != 0) {
            route = ship->route_24;
            route->field_1BC = player_actor->field_1BC;
            DESCRIPTOR(route)->field_18 = GUEST(route->field_038);
            DESCRIPTOR(route)->field_1C = GUEST(route->field_050);
            DESCRIPTOR(route)->field_20 = GUEST(route->field_044);
        }

        player_actor->field_0E4 = player_change_saved_model;
        INPUT(player_actor)->field_1C = player_change_saved_chunks;
        INPUT(player_actor)->field_10 = player_change_saved_parameters;
        player_actor->field_1BC = player_change_saved_volumes;
        player_actor->field_100 = player_change_saved_textures;
        player_actor->field_170 = 1;
        player_actor->field_172 = 0;
        player_actor->field_16C = 0;
        player_actor->field_0C8 = 0;
        actor_note_selected_change(1, player_actor);

        state = player_actor;
        zero = 0.0f;
        state->field_0F0 = state->field_0E8;
        old = player_actor->field_18C;
        player_actor->field_1A0 = old;
        player_actor->field_18C = zero;
        player_actor->field_1A4 = zero;
        player_actor->field_19C = 1;
        player_still_frames = 0;
        player_change_saved_model = 0;
        player_change_id = 0;
    }

common_tail:
    player_change_skip_motion = 1;
    player_change_request = 0;
    player_variant_footprint(player_variant_index());
    player_walk_motion_rate = player_variant_records[player_variant_index()].field_A0;
    player_stick_speed_scale = player_variant_records[player_variant_index()].field_94;
    player_stick_speed_copy = player_variant_records[player_variant_index()].field_94;
    player_run_speed = player_variant_records[player_variant_index()].field_98;
    player_walk_speed = player_variant_records[player_variant_index()].field_9C;
    skies_quick_diving_variant(player_variant_index()); /* skies: --quick-diving (src/features/quickmove) */
    actor_script_state_create(player_task);
    script_handler_install(player_actor, 0xD, player_change_take_motion);
}

/* --- 0x801165BC: post a player-change request (id, or 0x7FFFFFFF to restore) for player_change_execute --- */

/* Post a player-change request (id, or 0x7FFFFFFF to restore) for player_change_execute. */
void player_change_post(int value) {
    (*(int *)&player_change_request) = value;
}

/* --- 0x801165C4: move the player with what it stands on and remember the pose --- */

/*
 * Update the 0x24-byte state block at +0x38 in place through resource_carry_point_resolved (handle
 * at +0x1B8), then snapshot it to +0x104.
 */
/*
 * player_pose_carry_and_snapshot: move the player with what it stands on and remember the pose.
 *
 * Game: carries the pose (+0x38) with the floor record (+0x1B8) and copies it to the previous pose
 *   (+0x104).
 * In: the player object.
 * Out: none.
 * Side effects: writes both poses.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void player_pose_carry_and_snapshot(PlayerPoseCarryAndSnapshotObj* arg) {
    resource_carry_point_resolved(arg->field_38, arg->field_38, ((void *)skies_host_address(arg->field_1b8)));
    words_copy_block(arg->field_104, arg->field_38, 0x24);
}

/* --- 0x8011660C: move the player by the stick, pitched toward a target height --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * player_stick_move_pitched: move the player by the stick, pitched toward a target height.
 *
 * Game: smooths the stick (stick_vector_smooth), scales it by the field speed, tilts the movement up or
 *   down by the height difference to the target point over the distance to it, turns it by the
 *   camera yaw, adds it to the position and velocity and faces the player along the movement.
 *   Does nothing in mode 1.
 * In: the player, a target point.
 * Out: the stick movement's length.
 * Side effects: writes the position, velocity and facing.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
f32 player_stick_move_pitched(FieldActor *actor, Vec3f *previous) {
    u8 matrix[0x40];
    Vec3f transformed;
    Vec3f delta;
    PadRecord *controller;
    f32 distance;
    f32 angle;
    f32 result;
    f32 y_delta;
    s32 controller_x;
    s32 rotation;

    if (actor->mode_188 == 1) {
        return 0.0f;
    }

    if (skies_live_step != 0) {
        skies_live_walker_stick(actor); /* port: live_hooks.h */
    }
    controller = pad_record_table[0];
    delta.z = (f32)controller->stick_y * 0.0078125f;
    controller_x = controller->stick_x;
    if ((event_flag_bits.flags_84 & 0x10000000) != 0) {
        controller_x = -controller_x;
    }
    delta.x = (f32)controller_x * 0.0078125f;
    delta.y = 0.0f;

    stick_vector_smooth(&delta, &transformed);
    transformed.x *= player_stick_speed_scale;
    transformed.y *= player_stick_speed_scale;
    transformed.z *= player_stick_speed_scale;
    result = vector_length(&transformed);

    y_delta = previous->y - actor->position.y;
    if (y_delta < 0.0f) {
        angle = y_delta * 2.0f;
    } else {
        angle = y_delta * 1.2f;
    }

    delta.x = previous->x - actor->position.x;
    delta.y = 0.0f;
    delta.z = previous->z - actor->position.z;
    distance = vector_length(&delta);
    angle = (f32)fn_802629B0(angle, distance);

    render_matrix_set_identity(matrix);
    rotation = (s32)(10430.381f * angle);
    render_matrix_rotate_zyx(matrix, -rotation, live_camera.rotation_y, 0);
    render_matrix_transform_point(matrix, &transformed, &delta);

    actor->position.x += delta.x;
    actor->position.y += delta.y;
    actor->position.z += delta.z;
    actor->velocity.x = delta.x;
    actor->velocity.y = delta.y;
    actor->velocity.z = delta.z;

    if (words_blocks_equal(&actor->position, &actor->target, 0x24) != 1) {
        actor->position.x = -actor->position.x;
        actor->target.x = -actor->target.x;
        actor->angle = camera_yaw_between_points(&actor->target, &actor->position) + 0x4000;
        actor->position.x = -actor->position.x;
        actor->target.x = -actor->target.x;
    }

    return result;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80116898: average a stick vector over five frames --- */

/*
 * stick_vector_smooth: average a stick vector over five frames.
 *
 * Game: returns the mean of the input and the last four inputs in x and z (stick_history, cursor
 *   stick_history_cursor) and stores the input.
 * In: input, output.
 * Out: none.
 * Side effects: writes the history and the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void stick_vector_smooth(const Vec3f *in, Vec3f *out) {
    f32 *x_samples;
    f32 *z_samples;
    s32 index;

    out->x = in->x;
    x_samples = stick_history;
    out->y = 0.0f;
    z_samples = x_samples + 1;
    out->z = in->z;

    out->x += x_samples[0];
    out->z += z_samples[0];
    out->x += x_samples[2];
    out->z += z_samples[2];
    out->x += x_samples[4];
    out->z += z_samples[4];
    out->x += x_samples[6];
    out->z += z_samples[6];

    out->x /= 5.0f;
    out->z /= 5.0f;

    index = stick_history_cursor;
    x_samples[index * 2] = in->x;
    z_samples[index * 2] = in->z;
    index++;
    stick_history_cursor = index;
    if (index >= 4) {
        stick_history_cursor = 0;
    }
}

/* --- 0x8011698C: find the floor, refusing floors flagged 0x4800 --- */

/*
 * ground_floor_position_unless_barred: find the floor, refusing floors flagged 0x4800.
 *
 * Game: as ground_floor_position, but a floor whose flags have both 0x4000 and 0x800 counts as
 *   none.
 * In: position, floor record.
 * Out: 1 when an allowed floor was found.
 * Side effects: as ground_floor_position.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int ground_floor_position_unless_barred(void *position, GroundFloorPositionUnlessBarredCollision *collision) {
    int result = ground_floor_position(position, collision);

    if (result == 1 && (collision->flags24 & 0x4800) == 0x4800) {
        result = 0;
    }
    return result;
}

/* --- 0x801169D4: look for a free spot beside or behind a pose --- */

/*
 * pose_find_free_spot_along_axis: look for a free spot beside or behind a pose.
 *
 * Game: steps out from the pose along its right (0), left (1) or back (other) in the pose's
 *   facing, from the step up to the limit, and takes the first spot where the floor probe finds
 *   nothing in the way.
 * In: axis, pose, owner, limit, step.
 * Out: 1 when a spot was found.
 * Side effects: moves the pose there.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 pose_find_free_spot_along_axis(s32 axis, PoseFindFreeSpotAlongAxisPose *pose, void *owner, f32 limit, f32 step)
{
    PoseFindFreeSpotAlongAxisMatrix matrix;
    PoseFindFreeSpotAlongAxisPose probe;
    Vec3f offset;
    Vec3f moved;
    f32 y;
    f32 x;
    f32 z;
    f32 t;

    x = 0.0f;
    z = x;
    if (axis == 0) {
        x = 1.7f;
    } else if (axis == 1) {
        x = -1.7f;
    } else {
        z = -0.85f;
    }
    words_copy_block(&probe, pose, 0x24);
    y = 0.0f;
    for (t = step; t <= limit; t += step) {
        ((void (*)(PoseFindFreeSpotAlongAxisMatrix))render_matrix_set_identity)(matrix);
        render_matrix_rotate_y(matrix, pose->angle_10);
        offset.x = x * t;
        offset.y = y * t;
        offset.z = z * t;
        ((void (*)(PoseFindFreeSpotAlongAxisMatrix, Vec3f *, Vec3f *))render_matrix_transform_point)(matrix, &offset, &moved);
        probe.position_00.x = pose->position_00.x + moved.x;
        probe.position_00.y = pose->position_00.y + moved.y;
        probe.position_00.z = pose->position_00.z + moved.z;
        if (floor_probe_sample_points(3, &probe, player_floor_probe_offsets, owner) == 0) {
            pose->position_00.x = probe.position_00.x;
            pose->position_00.y = probe.position_00.y;
            pose->position_00.z = probe.position_00.z;
            return 1;
        }
    }
    return 0;
}

/* --- 0x80116B84: floor probe at sample points --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

static inline u8 collision_flags(CollisionState *collision)
{
    return collision->flags_24;
}

s32 floor_probe_sample_points(s32 mode, Position *position, Vec3f *offsets,
                CollisionState *collision)
{
    u8 flags;
    f32 matrix[4][4];
    Vec3f samples[3];
    CollisionState initial_collision;
    CollisionState accepted_collision;
    Vec3f vector;
    Vec3f direction;
    f32 distance;
    f32 scale;
    f32 step;
    s32 result;
    s32 index;
    s32 probe;

    result = 0;
    words_copy_block(&initial_collision, collision, 0x34);
    samples[mode - 1].x = position->position.x;
    samples[mode - 1].y = position->position.y;
    samples[mode - 1].z = position->position.z;
    probe = ground_floor_position(&samples[mode - 1], collision);
    if (probe == 1 && (collision->flags_24 & 0x4800) == 0x4800) {
        probe = 0;
    }
    if (probe != 1) {
        result |= 4;
    } else {
        if (player_footprint_points == 0 &&
            (f32)__fabs((f64)(samples[mode - 1].y - position->position.y)) >
                3.0f) {
            result |= 4;
        } else {
            words_copy_block(&accepted_collision, collision, 0x34);
        }
    }

    flags = collision_flags(collision);
    for (index = 0; index < mode - 1; index++) {
        vector.x = offsets->x;
        vector.y = offsets->y;
        vector.z = offsets->z;
        offsets++;
        render_matrix_set_identity(matrix);
        ((void (*)(void *, s32))render_matrix_rotate_y)(matrix, position->angle_10);
        render_matrix_transform_point(matrix, &vector, &samples[index]);
        samples[index].x = position->position.x + samples[index].x;
        samples[index].y = position->position.y + samples[index].y;
        samples[index].z = position->position.z + samples[index].z;

        probe = ground_floor_position(&samples[index], collision);
        if (probe == 1 && (collision->flags_24 & 0x4800) == 0x4800) {
            probe = 0;
        }
        if (probe != 1) {
            result |= 1 << index;
        } else {
            direction.x = samples[index].x - position->position.x;
            direction.y = 0.0f;
            direction.z = samples[index].z - position->position.z;
            distance = vector_normalise(&direction);
            samples[index].x = samples[mode - 1].x;
            samples[index].y = samples[mode - 1].y;
            samples[index].z = samples[mode - 1].z;
            scale = 1.7f;
            step = scale;

            while (1) {
                if (scale > distance) {
                    scale = distance;
                }
                vector.x = position->position.x + direction.x * scale;
                vector.y = 0.0f;
                vector.z = position->position.z + direction.z * scale;
                probe = ground_floor_position(&vector, collision);
                if (probe == 1 &&
                    (collision->flags_24 & 0x4800) == 0x4800) {
                    probe = 0;
                }
                if (probe != 1) {
                    result |= 1 << index;
                    break;
                }
                if (player_footprint_points == 0 &&
                    (f32)__fabs((f64)(vector.y - samples[index].y)) >
                        3.0f) {
                    result |= 1 << index;
                    break;
                }
                samples[index].x = vector.x;
                samples[index].y = vector.y;
                samples[index].z = vector.z;
                if (scale >= distance) {
                    break;
                }
                scale += step;
            }
        }
    }

    if (result == 0) {
        floor_encounter_zone = flags & 0x0F;
        position->position.x = samples[mode - 1].x;
        position->position.y = samples[mode - 1].y;
        position->position.z = samples[mode - 1].z;
        words_copy_block(floor_probe_accepted_samples, samples, 0x24);
        words_copy_block(collision, &accepted_collision, 0x34);
    } else {
        words_copy_block(collision, &initial_collision, 0x34);
    }
    return result;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80116F2C: player floor test dispatcher --- */

s32 player_floor_test_dispatch(PlayerFloorTestDispatchObject *arg) {
    u8 snapshot[0x24];
    s32 mode;

    words_copy_block(snapshot, arg->field_38, 0x24);
    mode = floor_probe_sample_points(3, arg->field_38, player_floor_probe_offsets, ((void *)skies_host_address(arg->field_1b8)));

    if (mode == 0) {
        return 1;
    }

    if (mode >= 3) {
        if (pose_find_free_spot_along_axis(2, arg->field_38, ((void *)skies_host_address(arg->field_1b8)), player_stick_speed_scale,
                        0.1f) == 1) {
            return 1;
        }
    } else if (mode == 1) {
        if (pose_find_free_spot_on_arc(arg->field_104, arg->field_38, -10.0f,
                        -170.0f, -10.0f, ((void *)skies_host_address(arg->field_1b8))) == 1) {
            return 1;
        }
        if (pose_find_free_spot_along_axis(1, arg->field_38, ((void *)skies_host_address(arg->field_1b8)), 2.0f,
                        0.1f) == 1) {
            return 1;
        }
    } else if (mode == 2) {
        if (pose_find_free_spot_on_arc(arg->field_104, arg->field_38, 10.0f,
                        170.0f, 10.0f, ((void *)skies_host_address(arg->field_1b8))) == 1) {
            return 1;
        }
        if (pose_find_free_spot_along_axis(0, arg->field_38, ((void *)skies_host_address(arg->field_1b8)), 2.0f,
                        0.1f) == 1) {
            return 1;
        }
    }

    words_copy_block(arg->field_38, arg->field_104, 0x24);
    return 0;
}

/* --- 0x80117088: look for a free spot round a centre --- */

/*
 * pose_find_free_spot_on_arc: look for a free spot round a centre.
 *
 * Game: sweeps round the centre at 0.8 of the pose's distance, between two angles from the pose's
 *   facing in steps of degrees, and takes the first spot where the floor probe finds nothing in
 *   the way.
 * In: centre, pose, start, end and step angles, owner.
 * Out: 1 when a spot was found.
 * Side effects: moves the pose there.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 pose_find_free_spot_on_arc(Vec3f *center, PoseFindFreeSpotAlongAxisPose *pose,
                f32 start_angle, f32 end_angle, f32 step, void *owner)
{
    PoseFindFreeSpotAlongAxisMatrix matrix;
    PoseFindFreeSpotAlongAxisPose probe;
    Vec3f offset;
    f32 current;
    f32 distance;
    f32 angle;

    current = start_angle;
    offset.x = pose->position_00.x - center->x;
    offset.y = pose->position_00.y - center->y;
    offset.z = pose->position_00.z - center->z;
    distance = vector_length(&offset);
    offset.z = 0.8f * distance;
    offset.x = 0.0f;
    offset.y = 0.0f;
    words_copy_block(&probe, pose, 0x24);
    angle = (360.0f / 65536.0f) * (f32)pose->angle_10;
    current += angle;
    end_angle += angle;
    while ((f32)__fabs(end_angle - current) >= (f32)__fabs(step)) {
        ((void (*)(PoseFindFreeSpotAlongAxisMatrix))render_matrix_set_identity)(matrix);
        render_matrix_rotate_y(matrix, (s32)((65536.0f / 360.0f) * current));
        ((void (*)(PoseFindFreeSpotAlongAxisMatrix, Vec3f *, Vec3f *))render_matrix_transform_point)(matrix, &offset, &probe.position_00);
        probe.position_00.x += center->x;
        probe.position_00.y += center->y;
        probe.position_00.z += center->z;
        if (floor_probe_sample_points(3, &probe, player_floor_probe_offsets, owner) == 0) {
            pose->position_00.x = probe.position_00.x;
            pose->position_00.y = probe.position_00.y;
            pose->position_00.z = probe.position_00.z;
            return 1;
        }
        current += step;
    }
    return 0;
}

/* --- 0x80117290: push the ship out of solid volumes --- */

#define OWNER_POSITION(owner) ((Vec3f *)((u8 *)(owner) + 0x38))

#define OWNER_RESOURCE(owner) ((CollisionResource *)HOST(*(GuestPtr *)((u8 *)(owner) + 0x1BC)))

#define RESOURCE_FLAGS(resource) (*(u16 *)((u8 *)(resource) + 0x10))

#define RESOURCE_POSITION(resource) ((Vec3f *)HOST(*(GuestPtr *)((u8 *)(resource) + 0x18)))

#define GLOBAL_FIELD_10 HOST(collision_match_context.left_node_10)

#define GLOBAL_FIELD_1C HOST(collision_match_context.right_node_1C)

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its +0x1BC model
 * descriptor slot is a guest address (guest.h), read through HOST(); the
 * descriptor is a collision volume list (collision_list_from_tree), which keeps its retail layout
 * (collision_list_update_world, collision_list_new_box), so its +0x18 position word is a guest address, read
 * through HOST(). The match context collision_match_context keeps its retail 0x24-byte layout
 * (config/data_layouts.json, collision_lists_touch): its two matched-volume words at +0x10 and
 * +0x1C are guest addresses, read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Moves the actor's model descriptor to the actor's position and, for every 0x4800
 * object it overlaps, pushes it out by volume_push_out's separation of the matched pair,
 * then copies the resolved position back to the actor.
 */

/*
 * field_ship_push_out_volumes: pushes an actor's volume out of solid volumes (the world-map ship's push).
 *
 * Game: keeps Little Jack out of solid object volumes on the world map; the field player's
 *   equivalent is field_player_volume_push.
 * In: owner, the actor (+0x1BC volume list, position +0x38); the match context collision_match_context.
 * Out: nothing.
 * Side effects: moves the volume list to the actor, pushes it out of every overlapping
 *   volume with flags 0x4800 (volume_push_out), copies the result back to the actor's position.
 * Confirmed: read from code; named in the ship's route update (PR #88;
 *   docs/game/world-map.md, "What stops the ship").
 */
void field_ship_push_out_volumes(CollisionOwner *owner)
{
    CollisionResource *node;
    CollisionResource *resource;
    Vec3f delta;

    if (OWNER_RESOURCE(owner) != 0) {
        RESOURCE_POSITION(OWNER_RESOURCE(owner))->x = OWNER_POSITION(owner)->x;
        RESOURCE_POSITION(OWNER_RESOURCE(owner))->y = OWNER_POSITION(owner)->y;
        RESOURCE_POSITION(OWNER_RESOURCE(owner))->z = OWNER_POSITION(owner)->z;
        collision_list_update_world(OWNER_RESOURCE(owner));

        resource = OWNER_RESOURCE(owner);
        if (resource != 0) {
            node = collision_list_touch_notify(resource);
            if (node != 0) {
                do {
                    if ((RESOURCE_FLAGS(node) & 0x4800) == 0x4800) {
                        volume_push_out(&delta, GLOBAL_FIELD_10, GLOBAL_FIELD_1C);
                        RESOURCE_POSITION(resource)->x += delta.x;
                        RESOURCE_POSITION(resource)->y += delta.y;
                        RESOURCE_POSITION(resource)->z += delta.z;
                        collision_list_update_world(resource);
                    }
                } while ((node = collision_list_notify_next(resource, node)) != 0);
            }
        }

        OWNER_POSITION(owner)->x = RESOURCE_POSITION(OWNER_RESOURCE(owner))->x;
        OWNER_POSITION(owner)->y = RESOURCE_POSITION(OWNER_RESOURCE(owner))->y;
        OWNER_POSITION(owner)->z = RESOURCE_POSITION(OWNER_RESOURCE(owner))->z;
    }
}

/* --- 0x801173DC: fill an actor's parameter block from the template --- */

/*
 * object_param_block_set_defaults: fill an actor's parameter block from the template.
 *
 * Game: copies the 0x40-byte template (camera_default_request) to the object and overrides a kind, distances
 *   and angles for type 0, 1 or 2.
 * In: type, the object.
 * Out: none.
 * Side effects: writes the object's block.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void object_param_block_set_defaults(s32 type, RouteObject *route) {
    route->defaults = camera_default_request;
    route->defaults.field_74 = 4;

    if (type == 0) {
        route->defaults.field_76 = 4;
        route->defaults.field_78 = 1.9666667f;
        route->defaults.field_78 = 35.333332f;
        route->defaults.field_80 = 600.0f;
        route->defaults.field_84 = 0xE71C;
        route->defaults.field_94 = 4.0f;
        route->defaults.field_A0 = 5.5f;
        route->defaults.field_A4 = 0x8000;
        route->defaults.field_A8 = 0x8000;
    } else if (type == 1) {
        route->defaults.field_76 = 7;
        route->defaults.field_78 = 1.9666667f;
        route->defaults.field_78 = 0.8f;
        route->defaults.field_80 = 20.0f;
        route->defaults.field_84 = (u32)-0x71C;
        route->defaults.field_94 = 5.0f;
        route->defaults.field_A0 = 60.0f;
    } else if (type == 2) {
        route->defaults.field_76 = 8;
        route->defaults.field_78 = 0.1f;
        route->defaults.field_80 = 15.0f;
        route->defaults.field_84 = 0;
        route->defaults.field_94 = 5.0f;
        route->defaults.field_A0 = 60.0f;
    }
}

/* --- 0x8011753C: field player volume push and triggers --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its +0x1BC model
 * descriptor slot is a guest address (guest.h), read through HOST(); the
 * descriptor is a collision volume list (collision_list_from_tree), which keeps its retail layout
 * (collision_list_update_world, collision_list_new_box), so its +0x18 position word is a guest address, read
 * through HOST(). The match context collision_match_context keeps its retail 0x24-byte layout
 * (config/data_layouts.json, collision_lists_touch): its two matched-volume words at +0x10 and
 * +0x1C are guest addresses, read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Runs player_floor_test_dispatch, then moves the actor's model descriptor to the actor's position
 * and, for every 0x4800 object it overlaps, pushes it out by volume_push_out's
 * separation of the matched pair, then copies the resolved position back to the
 * actor.
 */

/*
 * field_player_volume_push: the field player's floor test and push out of solid object volumes.
 *
 * Game: in towns and dungeons, people, railings, crates and doors stop Vyse; overlapping a
 *   volume runs its callback, which is how stepping on a trigger starts a scene. Pirate Isle
 *   has 51 volumes, 15 of them solid.
 * In: owner, the player actor (+0x1BC volume list, position +0x38).
 * Out: nothing.
 * Side effects: runs the floor test (player_floor_test_dispatch), moves the volume list to the actor,
 *   pushes it out of each 0x4800 volume it overlaps, copies the result back.
 * Confirmed: measured by the port's pathfinding on Pirate Isle (PR #87;
 *   docs/game/field-collision.md, "Object volumes").
 */
void field_player_volume_push(CollisionOwner *owner)
{
    CollisionResource *node;
    CollisionResource *resource;
    Vec3f delta;
    int pushed = 0; /* port: for the live step */

    player_floor_test_dispatch(owner);
    if (OWNER_RESOURCE(owner) != 0) {
        RESOURCE_POSITION(OWNER_RESOURCE(owner))->x = OWNER_POSITION(owner)->x;
        RESOURCE_POSITION(OWNER_RESOURCE(owner))->y = OWNER_POSITION(owner)->y;
        RESOURCE_POSITION(OWNER_RESOURCE(owner))->z = OWNER_POSITION(owner)->z;
        collision_list_update_world(OWNER_RESOURCE(owner));

        resource = OWNER_RESOURCE(owner);
        if (resource != 0) {
            node = collision_list_touch_notify(resource);
            if (node != 0) {
                do {
                    if ((RESOURCE_FLAGS(node) & 0x4800) == 0x4800) {
                        pushed = 1;
                        volume_push_out(&delta, GLOBAL_FIELD_10, GLOBAL_FIELD_1C);
                        RESOURCE_POSITION(resource)->x += delta.x;
                        RESOURCE_POSITION(resource)->y += delta.y;
                        RESOURCE_POSITION(resource)->z += delta.z;
                        collision_list_update_world(resource);
                    }
                } while ((node = collision_list_notify_next(resource, node)) != 0);
            }
        }

        OWNER_POSITION(owner)->x = RESOURCE_POSITION(OWNER_RESOURCE(owner))->x;
        OWNER_POSITION(owner)->y = RESOURCE_POSITION(OWNER_RESOURCE(owner))->y;
        OWNER_POSITION(owner)->z = RESOURCE_POSITION(OWNER_RESOURCE(owner))->z;
    }
    if (skies_live_step != 0) {
        skies_live_walker_stepped((FieldActor *)owner, !pushed); /* port: live_hooks.h */
    }
}

/* --- 0x8011768C: class of what the player is doing --- */

/*
 * player_action_class: class of what the player is doing.
 *
 * Game: from the player's action state (+0x170): 0 on the ground (1 to 4, 0x16 to 0x19), 1 on a
 *   ladder (5 to 9), 2 on a rope (10 to 14), 3 on monkey bars (15 to 20), 4 for state 0x15; 0
 *   during an event or in stages from 500, -1 without a player.
 * In: none.
 * Out: the class.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 player_action_class(void)
{
    FieldActor *state;
    u16 value;
    s32 result;

    if (player_footprint_points == 1 || party_route.route_id >= 500) {
        return 0;
    }
    result = -1;
    state = (*(FieldActor * *)&player_actor);

    if (state != 0) {
        value = state->animation;
        if ((value >= 1 && value <= 4) ||
            (value >= 0x16 && value <= 0x19)) {
            result = 0;
        } else if (value >= 5 && value <= 9) {
            result = 1;
        } else if (value >= 0xA && value <= 0xE) {
            result = 2;
        } else if (value >= 0xF && value <= 0x14) {
            result = 3;
        } else if (value == 0x15) {
            result = 4;
        }
    }
    return result;
}

/* --- 0x80117748: release a field object's model descriptor --- */

/*
 * Departure from the decomp: the task's slot 0 is at host +0x28, as the host header (task.h) has it, and the
 * object (a 0x270-byte actor payload) keeps its retail layout, so its descriptor slot
 * (+0x1BC) holds a guest address (guest.h), read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * When the object has a descriptor: releases it (collision_list_unlink), frees it (arena_free_list0)
 * and clears the slot. Then runs the common object teardown (task_flag_finished_set).
 */

static inline Inner *OwnerInner(Owner *owner)
{
    return (Inner *)((SkiesTask *)owner)->slots[0];
}

static inline void *InnerHandle(Inner *inner)
{
    return HOST(*(GuestPtr *)((u8 *)inner + 0x1BC));
}

static inline void SetInnerHandle(Inner *inner, void *handle)
{
    *(GuestPtr *)((u8 *)inner + 0x1BC) = GUEST(handle);
}

void field_object_release_model(Owner *owner)
{
    void *handle = InnerHandle(OwnerInner(owner));

    if (handle != 0) {
        collision_list_unlink(handle);
        arena_free_list0(InnerHandle(OwnerInner(owner)));
        SetInnerHandle(OwnerInner(owner), 0);
    }

    task_flag_finished_set(owner);
}

/* --- 0x801177A4: start climbing what the player touched --- */

/*
 * player_climb_begin: start climbing what the player touched.
 *
 * Game: by the collision volume's type: 0x30 monkey bars (state 0xF), 0x22 and 0x23 ropes (state
 *   10), 0x0E to 0x10 ladders (state 5, when the ladder test passes); only for player variants 0
 *   and 1 and when not already on that kind. Clears the motion offsets and records the volume.
 * In: the player object. The volume.
 * Out: 1 when the climb started.
 * Side effects: writes the player's state and player_climb_volume.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 player_climb_begin(PlayerClimbBeginRouteState *state, RouteDescriptor *descriptor) {
    s32 mode;

    switch (descriptor->type_12) {
    case 0x30:
        if (player_action_class() == 3) {
            goto fail;
        }

        state->field_164 = 0.0f;
        state->field_170 = 0xF;
        state->field_172 = 0;
        state->field_B4 = state->field_B8 = state->field_BC =
            state->field_C0 = state->field_C4 = state->field_C8 =
                state->field_16C = 0;
        ((RouteLink *)skies_host_address(state->field_1C4))->field_10 = descriptor;
        player_climb_volume = descriptor;
        return 1;

    case 0x22:
    case 0x23:
        mode = player_variant_index();
        if (mode == 0 || mode == 1) {
            goto mode_ok_22;
        }
        goto fail;
    mode_ok_22:
        if (player_action_class() == 2) {
            goto fail;
        }

        state->field_164 = 0.0f;
        state->field_170 = 0xA;
        state->field_172 = 0;
        state->field_B4 = state->field_B8 = state->field_BC =
            state->field_C0 = state->field_C4 = state->field_C8 =
                state->field_16C = 0;
        ((RouteLink *)skies_host_address(state->field_1C4))->field_10 = descriptor;
        player_climb_volume = descriptor;
        return 1;

    case 0x0E:
    case 0x0F:
    case 0x10:
        mode = player_variant_index();
        if (mode == 0 || mode == 1) {
            goto mode_ok_0E;
        }
        goto fail;
    mode_ok_0E:
        if (player_action_class() == 1) {
            goto fail;
        }
        if (point_sector_from_facing_origin(((void *)skies_host_address(descriptor->field_18)), ((void *)skies_host_address(descriptor->field_20)),
                        state->field_38) != 2) {
            goto fail;
        }

        (*(RouteRuntime *)&event_flag_bits).flags_88 |= 1;
        state->field_164 = 0.0f;
        state->field_170 = 5;
        state->field_172 = 0;
        state->field_B4 = state->field_B8 = state->field_BC =
            state->field_C0 = state->field_C4 = state->field_C8 =
                state->field_16C = 0;
        ((RouteLink *)skies_host_address(state->field_1C4))->field_10 = descriptor;
        player_climb_volume = descriptor;
        return 1;

    default:
        goto fail;
    }

fail:
    return 0;
}

/* --- 0x801179B8: act on an end volume while climbing --- */

/*
 * player_climb_end_at_volume: act on an end volume while climbing.
 *
 * Game: type 0x28 on the ground starts state 0x15; an end of the kind being climbed moves to its
 *   leaving state (bars 0x14, rope 0x0E, ladder 6) unless already entering or leaving.
 * In: the player object. The volume.
 * Out: 1 when the state changed.
 * Side effects: writes the player's state and climb_end_volume or selected_stop_volume.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 player_climb_end_at_volume(PlayerClimbEndAtVolumeRouteState *state, RouteResource *resource)
{
    u16 current;

    switch (resource->type_12) {
    case 0x28:
        if (player_action_class() != 0) {
            break;
        }

        selected_stop_volume = resource;
        state->value_B4 = state->value_B8 = state->value_BC =
            state->value_C0 = state->value_C4 = state->value_C8 =
                state->value_16C = 0;
        state->value_170 = 0x15;
        state->value_172 = 0;
        return 1;

    case 0x30:
        current = state->value_170;
        if (player_action_class() != 3) {
            break;
        }
        if (current == 0x0F) {
            break;
        }
        if (current == 0x10) {
            break;
        }
        if (current == 0x14) {
            break;
        }

        state->value_170 = 0x14;
        state->value_172 = 0;
        ((PlayerClimbEndAtVolumeRouteDescriptor *)skies_host_address(state->descriptor_1C4))->resource_10 = resource;
        climb_end_volume = resource;
        return 1;

    case 0x22:
    case 0x23:
        current = state->value_170;
        if (player_action_class() != 2) {
            break;
        }
        if (current == 0x0A) {
            break;
        }
        if (current == 0x0B) {
            break;
        }
        if (current == 0x0C) {
            break;
        }
        if (current == 0x0E) {
            break;
        }

        state->value_170 = 0x0E;
        state->value_172 = 0;
        ((PlayerClimbEndAtVolumeRouteDescriptor *)skies_host_address(state->descriptor_1C4))->resource_10 = resource;
        climb_end_volume = resource;
        return 1;

    case 0x0E:
    case 0x0F:
    case 0x10:
        current = state->value_170;
        if (player_action_class() != 1) {
            break;
        }
        if (current == 0x05) {
            break;
        }
        if (current == 0x09) {
            break;
        }
        if (current == 0x06) {
            break;
        }

        *(u32 *)(((u8 *)&event_flag_bits) + 0x88) &= ~1U;
        state->value_170 = 0x06;
        state->value_16C = 0;
        ((PlayerClimbEndAtVolumeRouteDescriptor *)skies_host_address(state->descriptor_1C4))->resource_10 = resource;
        climb_end_volume = resource;
        return 1;
    }

    return 0;
}

/* --- 0x80117B9C: clear the player's motion offsets --- */

/*
 * player_motion_offsets_clear: clear the player's motion offsets.
 *
 * Game: zeroes the offset position and rotation (+0xB4 to +0xC8) and +0x16C.
 * In: the player object.
 * Out: none.
 * Side effects: writes them.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void player_motion_offsets_clear(PlayerMotionOffsetsClearState *state) {
    state->valueB4 = state->valueB8 = state->valueBC =
        state->valueC0 = state->valueC4 = state->valueC8 =
            state->value16C = 0;
}

/* --- 0x80117BE4: pick the nearest eligible collision target for the ship --- */

/*
 * Departure from the decomp: the ship (a 0x270-byte actor payload) keeps its retail
 * layout, so its selection holder (+0x1C4) and field record (+0x1C8) slots hold
 * guest addresses (guest.h), read through HOST(); the decomp's 8-byte pointers put
 * them at host +0x1C8/+0x1D0. The record's key is its retail +0x04 word
 * (model_data.h). The candidates are collision volume lists (collision_list_from_tree), which
 * keep their retail layout (collision_list_update_world, collision_list_touch_notify): the position word at +0x18 is
 * a guest address, read through HOST(). The selection holder (player_route_object_setup,
 * arena_allocate_tracked(0x18)) keeps the view the decomp declares; its layout is not decided
 * yet.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Walks the collision list (collision_list_touch_notify, collision_list_notify_next) for the nearest node of a
 * special type or, by mode, a primary (6000..6999) or secondary (3000..4999) id the
 * flag table enables, other than the ship's own record key. Activates its flag,
 * applies it to the ship (player_climb_end_at_volume / player_climb_begin) and records it in the
 * selection; returns 1 when the list had nodes (0 when the apply step refused).
 */

static inline int special_type(Resource *resource) {
    int found = 0;
    int *type = ship_special_volume_types;
    int i;
    for (i = 0; i < 8; i++, type++) {
        if (resource->type == *type) {
            player_special_volume = resource;
            found = 1;
            break;
        }
    }
    return found;
}
static inline int primary_eligible(Resource *resource) {
    if (special_type(resource) == 1 ||
        (resource->id >= 6000 && resource->id <= 6999 &&
         script_entry_test_number(resource->id) == 1)) {
        return 1;
    }
    return 0;
}
static inline int secondary_eligible(Resource *resource) {
    if (special_type(resource) == 1 ||
        (resource->id >= 3000 && resource->id <= 4999 &&
         script_entry_test_number(resource->id) == 1)) {
        return 1;
    }
    return 0;
}
int field_ship_nearest_target(int mode, Route *route, void *list) {
    Resource *resource;
    Resource *best = 0;
    float best_distance;
    resource = collision_list_touch_notify(list);
    if (resource != 0) {
        do {
            int eligible;
            if (mode == 0) {
                eligible = primary_eligible(resource);
            } else {
                eligible = secondary_eligible(resource);
            }
            if (eligible != 0 && resource->id != ((RouteKey *)HOST(route->excluded))->id) {
                float distance = geometry_points_distance(route->position, (float *)HOST(resource->position));
                if (best == 0 || best_distance > distance) {
                    best = resource;
                    best_distance = distance;
                }
            }
            resource = collision_list_notify_next(list, resource);
        } while (resource != 0);
        if (best != 0) {
            if (script_entry_test_number(best->id) == 1) {
                script_entry_select_number(best->id);
                player_script_held = 1;
                if (mode == 1) {
                    player_examined_volume = best;
                }
            }
            if (mode == 0) {
                if (primary_eligible(best) == 1 && player_climb_end_at_volume(route, best) != 1) {
                    return 0;
                }
            } else {
                if (secondary_eligible(best) == 1 && player_climb_begin(route, best) != 1) {
                    return 0;
                }
            }
            if (mode == 0) {
                ((Selection *)HOST(route->selection))->previous_primary = best;
            } else {
                ((Selection *)HOST(route->selection))->previous_secondary = best;
            }
        }
        if (mode == 0) {
            ((Selection *)HOST(route->selection))->current_primary = best;
        } else {
            ((Selection *)HOST(route->selection))->current_secondary = best;
        }
        return 1;
    }
    if (mode == 0) {
        ((Selection *)HOST(route->selection))->current_primary = 0;
    } else {
        ((Selection *)HOST(route->selection))->current_secondary = 0;
    }
    return 0;
}

/* --- 0x8011816C: point a collision volume list at an actor's transform and collide it --- */

/*
 * Departure from the decomp: the descriptor is a collision volume list
 * (collision_list_from_tree), which keeps its retail layout (collision_list_update_world, collision_list_new_box), so its
 * position, rotation, second position and second rotation words (+0x18, +0x20,
 * +0x24, +0x28) are guest addresses (guest.h) of the actor's own vectors (a
 * 0x270-byte payload at retail layout), stored with GUEST(); the decomp's 8-byte
 * pointers moved them to host +0x18..+0x40.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Points the list's position and rotation at the actor's +0x38 and +0x44 and, unless
 * player_climbing_flag is zero, its second position and rotation at +0xB4 and +0xC0 (else
 * clears them), applies the transform (collision_list_update_world) and collides it (field_ship_nearest_target,
 * mode 0).
 */

void collision_list_follow_actor(void *source, Descriptor *descriptor) {
    char *bytes;

    bytes = (char *)source;
    if (player_climbing_flag == 0) {
        descriptor->field_18 = GUEST(bytes + 0x38);
        descriptor->field_20 = GUEST(bytes + 0x44);
        descriptor->field_24 = 0;
        descriptor->field_28 = 0;
    } else {
        descriptor->field_18 = GUEST(bytes + 0x38);
        descriptor->field_20 = GUEST(bytes + 0x44);
        descriptor->field_24 = GUEST(bytes + 0xB4);
        descriptor->field_28 = GUEST(bytes + 0xC0);
    }
    collision_list_update_world(descriptor);
    field_ship_nearest_target(0, source, descriptor);
}

/* --- 0x80118204: test the player against the volumes it can touch --- */

/*
 * player_scan_touch_volumes: test the player against the volumes it can touch.
 *
 * Game: unless an event, camera kind 12 or a hold forbids it, moves the player's first collision
 *   list to the pose and finds its nearest target; with the action button down on the ground does
 *   the same for the second list.
 * In: the player object.
 * Out: the two results combined.
 * Side effects: as field_ship_nearest_target.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 player_scan_touch_volumes(PlayerScanTouchVolumesRouteObject *source)
{
    PlayerScanTouchVolumesDescriptor *first_descriptor;
    PlayerScanTouchVolumesDescriptor *second_descriptor;
    s32 result;

    if ((event_flag_bits.flags_84 & 0x80000000U) != 0) {
        goto done;
    }
    if (camera_kind_current() == 0x0C) {
        goto done;
    }
    if (screen_fading == 1) {
        goto done;
    }

    first_descriptor = ((PlayerScanTouchVolumesDescriptor *)skies_host_address(source->descriptor_1BC));
    if (player_climbing_flag == 0) {
        first_descriptor->field_18 = skies_guest_address(source->position_038);
        first_descriptor->field_20 = skies_guest_address(source->rotation_044);
        first_descriptor->field_24 = 0;
        first_descriptor->field_28 = 0;
    } else {
        first_descriptor->field_18 = skies_guest_address(source->position_038);
        first_descriptor->field_20 = skies_guest_address(source->rotation_044);
        first_descriptor->field_24 = skies_guest_address(source->position_038 + 0x1F);
        first_descriptor->field_28 = skies_guest_address(source->position_038 + 0x22);
    }
    collision_list_update_world(first_descriptor);
    result = field_ship_nearest_target(0, source, first_descriptor);

    if ((pad_record_table[0]->pressed & 0x100) == 0) {
        goto done;
    }
    if (player_action_class() != 0) {
        goto done;
    }

    second_descriptor = ((PlayerScanTouchVolumesDescriptor *)skies_host_address(source->descriptor_1C0));
    ((f32 *)skies_host_address(second_descriptor->field_18))[0] = source->position_038[0];
    ((f32 *)skies_host_address(second_descriptor->field_18))[1] = source->position_038[1];
    ((f32 *)skies_host_address(second_descriptor->field_18))[2] = source->position_038[2];
    ((u32 *)skies_host_address(second_descriptor->field_20))[0] = source->rotation_044[0];
    ((u32 *)skies_host_address(second_descriptor->field_20))[1] = source->rotation_044[1];
    ((u32 *)skies_host_address(second_descriptor->field_20))[2] = source->rotation_044[2];
    collision_list_update_world(second_descriptor);
    result |= field_ship_nearest_target(1, source, second_descriptor);

done:
    return result;
}

/* --- 0x80118368: apply a published position command to the player --- */

extern void skies_unplaced_load_placed(void);
extern int skies_load_where_saved_take(const f32 values[6], s32 ground, f32 position[3], s32 rotation[3], u16 *saved_ground);

/*
 * player_apply_route_command: apply a published position command to the player.
 *
 * Game: how a scene script places the player (route_command_kind1/_kind2 publish the block;
 *   a load's start script places him at its save point this way): takes each coordinate and
 *   angle that the command block (placement_command_block) holds into the pose and previous pose, for
 *   kind 2 also returns the action state to 0x16, re-seats the ground probe record on the
 *   ground (mesh selector) the block names at +0x04, and clears the command. The ground picks
 *   the light area and so the objects drawn: a pose moved without it keeps the old room's.
 * In: the player object.
 * Out: none.
 * Side effects: writes the player and the command block. With --load-where-saved (decision
 *   0033), the first placement of a loaded scene takes the saved pose and ground instead
 *   (src/features/saves/load_where_saved.c); the angles are written to the player directly
 *   and the block's left unset.
 * Confirmed: traced in a run (Alfonso's ship, route 101b: the load branch publishes ground 5
 *   at (23.5, 64, 146.5); the balcony's ground is 7), 2026-11-20
 */
void player_apply_route_command(FieldActor *object) {
    f32 value;
    s32 converted;
    u16 saved;
    u16 limit;

    if ((*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).kind_00 == 0) {
        return;
    }

    skies_unplaced_load_placed(); /* skies: a scene with no way to load (docs/saves.md) */

    /* skies: --load-where-saved (src/features/saves/load_where_saved.c, decision 0033): the
     * loaded scene's placement becomes the saved pose and ground. */
    {
        f32 saved_position[3];
        s32 saved_rotation[3];
        u16 saved_ground;

        if (skies_load_where_saved_take((*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).values_08,
                                        (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).limit_04, saved_position,
                                        saved_rotation, &saved_ground)) {
            (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).values_08[0] = saved_position[0];
            (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).values_08[1] = saved_position[1];
            (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).values_08[2] = saved_position[2];
            (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).values_08[3] = 3.4028235e38f;
            (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).values_08[4] = 3.4028235e38f;
            (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).values_08[5] = 3.4028235e38f;
            (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).limit_04 = saved_ground;
            object->goal_110 = object->angle_x_s32 = saved_rotation[0];
            object->prev_angle = object->angle = saved_rotation[1];
            object->goal_118 = object->angle_z_s32 = saved_rotation[2];
        }
    }

    if (3.4028235e38f != (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).values_08[0]) {
        value = (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).values_08[0];
        object->target.x = value;
        object->position.x = value;
        (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).values_08[0] = 3.4028235e38f;
    }

    if (3.4028235e38f != (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).values_08[1]) {
        value = (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).values_08[1];
        object->target.y = value;
        object->position.y = value;
        (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).values_08[1] = 3.4028235e38f;
    }

    if (3.4028235e38f != (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).values_08[2]) {
        value = (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).values_08[2];
        object->target.z = value;
        object->position.z = value;
        (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).values_08[2] = 3.4028235e38f;
    }

    if (3.4028235e38f != (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).values_08[3]) {
        converted = (s32)(182.04445f * (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).values_08[3]);
        object->goal_110 = converted;
        object->angle_x_s32 = converted;
        (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).values_08[3] = 3.4028235e38f;
    }

    if (3.4028235e38f != (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).values_08[4]) {
        converted = (s32)(182.04445f * (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).values_08[4]);
        object->prev_angle = converted;
        object->angle = converted;
        (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).values_08[4] = 3.4028235e38f;
    }

    if (3.4028235e38f != (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).values_08[5]) {
        converted = (s32)(182.04445f * (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).values_08[5]);
        object->goal_118 = converted;
        object->angle_z_s32 = converted;
        (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).values_08[5] = 3.4028235e38f;
    }

    if ((*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).kind_00 != 1) {
        object->animation = 0x16;
        object->requested_animation_172 = 0;
    }

    if ((*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).limit_04 != 0x7FFFFFFF) {
        limit = (u16)(*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).limit_04;
        saved = ((PlayerApplyRouteCommandRouteRecord *)skies_host_address(object->collision))->field_30;
        ground_probe_state_init(0xFFFF, limit,
                     ((PlayerApplyRouteCommandRouteRecord *)skies_host_address(object->collision)));
        ((PlayerApplyRouteCommandRouteRecord *)skies_host_address(object->collision))->field_30 = saved;
        (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).limit_04 = 0x7FFFFFFF;
    }

    if (object->resource != 0) {
        collision_list_update_world(((void *)skies_host_address(object->resource)));
    }

    (*(PlayerApplyRouteCommandRouteCommand *)&placement_command_block).kind_00 = 0;
}

/* --- 0x80118540: empty the position command block --- */

/*
 * route_command_reset: empty the position command block.
 *
 * Game: sets the kind to 0, the floor id to none and the six values to the "unset" float.
 * In: none.
 * Out: none.
 * Side effects: writes placement_command_block.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void route_command_reset(void) {
    (*(RouteCommandResetState *)&placement_command_block).value_00 = 0;
    (*(RouteCommandResetState *)&placement_command_block).limit_04 = 0x7FFFFFFF;
    (*(RouteCommandResetState *)&placement_command_block).values_08[0] = 3.4028235e38f;
    (*(RouteCommandResetState *)&placement_command_block).values_08[1] = 3.4028235e38f;
    (*(RouteCommandResetState *)&placement_command_block).values_08[2] = 3.4028235e38f;
    (*(RouteCommandResetState *)&placement_command_block).values_08[3] = 3.4028235e38f;
    (*(RouteCommandResetState *)&placement_command_block).values_08[4] = 3.4028235e38f;
    (*(RouteCommandResetState *)&placement_command_block).values_08[5] = 3.4028235e38f;
}

/* --- 0x80118578: publish a kind-1 route command in placement_command_block --- */

/*
 * Publish a kind-1 route command in placement_command_block: value and four floats; float
 * slots +0x14 and +0x1C get the unset default lbl_80349E90 (FLT_MAX).
 */
void route_command_publish_kind1(s32 value, float a, float b, float c, float d) {
    placement_command_block.kind = 1;
    placement_command_block.value_04 = value;
    placement_command_block.value_08 = a;
    placement_command_block.value_0C = b;
    placement_command_block.value_10 = c;
    placement_command_block.value_14 = 3.4028235e38f;
    placement_command_block.value_18 = d;
    placement_command_block.value_1C = 3.4028235e38f;
}

/* --- 0x801185A8: publish a kind-2 route command in placement_command_block --- */

/* Publish a kind-2 route command in placement_command_block: value and six floats. */
void route_command_publish_kind2(s32 value, float a, float b, float c, float d, float e, float f) {
    placement_command_block.kind = 2;
    placement_command_block.value_04 = value;
    placement_command_block.value_08 = a;
    placement_command_block.value_0C = b;
    placement_command_block.value_10 = c;
    placement_command_block.value_14 = d;
    placement_command_block.value_18 = e;
    placement_command_block.value_1C = f;
}

/* --- 0x801185D4: play the player's footsteps --- */

/*
 * Play a step sound when the motion frame (+0x18C) crosses one of two key frames
 * during the listed motion states.
 */
/*
 * player_footstep_sounds: play the player's footsteps.
 *
 * Game: when the walking or running motion passes one of its two key frames plays the step sound
 *   for the floor's surface (bits 4 to 7 of its flags; seven sounds).
 * In: the player object.
 * Out: none.
 * Side effects: plays a sound.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void player_footstep_sounds(PlayerFootstepSoundsObject *player) {
    PlayerFootstepSoundsObject *obj;
    u16 state;
    f32 *thresholds;
    s32 i;

    obj = player;
    state = obj->state_170;
    if ((state == 2) || (state == 0x17)) {
        /* Key frames {19, 3} in retail. */
        thresholds = player_step_effects;
    } else if (((u16)(state - 3) <= 1) || (state == 0x18) || (state == 0x19)) {
        /* Also {19, 3} in retail. */
        thresholds = &player_step_effects[0x1B];
    } else {
        return;
    }

    for (i = 0; i < 2; i++) {
        f32 threshold = thresholds[i];
        f32 current = obj->field_18c;

        /* Crossed this frame: frame advanced by the rate (+0x190) past the key frame. */
        if ((threshold <= current) && ((obj->field_190 + threshold) > current) && (obj->field_19c == 1)) {
            u16 index = (((PlayerFootstepSoundsObjectInner *)skies_host_address(obj->field_1b8))->flags_24 >> 4) & 0xF;

            if (index >= 7) {
                index = 6;
            }
            /* Sound ids 0x1E,0x24,0x1F,0x20,0x21,0x22,0x23. */
            sound_effect_play(0xF, 5, footstep_sound_ids[index]);
        }
    }
}

/* --- 0x801186D8: spawn the ship's wake effects on key frames --- */

#define RECORD(obj) ((FieldShipSpawnWakeObjectTable *)HOST((obj)->field_1c8))

#define LIST(word) ((GuestPtr *)HOST(word))

/*
 * Departure from the decomp: the objects (0x270-byte actor payloads) keep their retail layout, so the
 * ship's collision (+0x1B8) and field record (+0x1C8) slots and the spawned
 * objects' model (+0xE4), motion (+0xE8) and texture list (+0x100) slots hold guest
 * addresses (guest.h). The record keeps its retail layout (model_data.h): its +0x14
 * model list and +0x1C chunk list are guest addresses of {count, entries} lists whose
 * entries are guest addresses too. The model and motion words are copied as they
 * are; the texture list is the model entry's +0x08. The collision node keeps the view
 * the decomp declares. Task slot 0 is at host +0x28, as the host header (task.h) has
 * it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * For a ship whose collision mode (+0x24 bits 4..7) is 1 and outside the menu
 * (player_variant_index), in the step states, each of the two key frames the motion frame
 * crosses spawns the table's effect tasks under player_task (route_actor_task_spawn running
 * fading_model_task) with the record's model and motion, the ship's position and rotation,
 * the table's offset and colour. Returns the collision mode.
 */

s32 field_ship_spawn_wake(FieldShipSpawnWakeObject *ship) {
    FieldShipSpawnWakeObject *obj;
    u16 index;
    u16 state;
    f32 *table;
    f32 *field_b4;
    f32 *field_b8;
    f32 *field_bc;
    f32 *threshold_ptr;
    f32 *row_ptr;
    FieldShipSpawnWakeDataTable *base;
    s32 outer;
    s32 inner;

    obj = ship;
    index = (((PlayerFootstepSoundsObjectInner *)HOST(obj->field_1b8))->flags_24 >> 4) & 0xF;
    if (index != 1) {
        return index;
    }

    if (player_variant_index() != 0) {
        return index;
    }

    state = obj->state_170;
    if (state == 2) {
        base = (FieldShipSpawnWakeDataTable *)player_step_effects;
    } else if ((state == 4) || (state == 3)) {
        base = (FieldShipSpawnWakeDataTable *)&player_step_effects[0x1B];
    } else {
        return index;
    }

    threshold_ptr = (f32 *)base;
    row_ptr = (f32 *)base;
    for (outer = 0; outer < 2; threshold_ptr++, row_ptr += 3, outer++) {
        f32 threshold = *threshold_ptr;
        f32 current = obj->field_18c;

        if ((threshold <= current) && ((obj->field_190 + threshold) > current) && (obj->field_19c == 1)) {
            f32 active;

            active = 1.0f;
            table = (f32 *)base;
            field_b4 = row_ptr + 2;
            field_b8 = row_ptr + 3;
            field_bc = row_ptr + 4;
            inner = 0;
            while (inner < base->count_20) {
                FieldShipSpawnWakeRouteTask *task;
                FieldShipSpawnWakeRouteObject *route;
                f32 float_value;

                task = route_actor_task_spawn(player_task, fading_model_task);
                task->route_24->field_0e4 = *(GuestPtr *)HOST(LIST(RECORD(obj)->entries_14)[((s32 *)table)[9] + 1]);
                task->route_24->field_100 = GUEST((char *)HOST(LIST(RECORD(obj)->entries_14)[((s32 *)table)[9] + 1]) + 8);
                route = task->route_24;
                route->field_0e8 = LIST(RECORD(obj)->entries_1C)[((s32 *)table)[12] + 1];
                if (inner == 1) {
                    route = task->route_24;
                    route->field_190 = 2.0f;
                }
                route = task->route_24;
                route->field_190 = active;
                float_value = obj->x_038;
                route = task->route_24;
                route->x_038 = float_value;
                float_value = obj->y_03c;
                route = task->route_24;
                route->y_03c = float_value;
                float_value = obj->z_040;
                route = task->route_24;
                route->z_040 = float_value;
                task->route_24->rot_044 = obj->rot_044;
                task->route_24->rot_048 = obj->rot_048;
                task->route_24->rot_04c = obj->rot_04c;
                float_value = *field_b4;
                route = task->route_24;
                route->field_0b4 = float_value;
                float_value = *field_b8;
                route = task->route_24;
                route->field_0b8 = float_value;
                float_value = *field_bc;
                route = task->route_24;
                route->field_0bc = float_value;
                route = task->route_24;
                route->field_16c = 1;
                float_value = table[15];
                route = task->route_24;
                route->field_24c = float_value;
                float_value = table[18];
                route = task->route_24;
                route->field_250 = float_value;
                float_value = table[21];
                route = task->route_24;
                route->field_254 = float_value;
                float_value = table[24];
                table++;
                route = task->route_24;
                route->field_258 = float_value;
                inner++;
            }
        }
    }

    return index;
}

/* --- 0x80118948: draw the player object --- */

/*
 * player_object_draw: draw the player object.
 *
 * Game: draws it blended or with textures by +0x19C with object_draw_cull_off forced on; in look mode the
 *   motion is held still for the draw.
 * In: the player object.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void player_object_draw(FieldActor *actor) {
    s32 saved;
    f32 field_190;
    f32 field_1a8;

    saved = object_draw_cull_off;
    object_draw_cull_off = 1;
    field_190 = actor->step_190;
    field_1a8 = actor->blend_step;
    if (player_input_diverted != 0) {
        actor->step_190 = 0.0f;
        actor->blend_step = 0.0f;
    }
    if (actor->done_19C == 0) {
        route_object_draw_blended(actor);
    } else {
        route_object_draw_with_textures(actor);
    }
    actor->step_190 = field_190;
    actor->blend_step = field_1a8;
    object_draw_cull_off = saved;
}

/* --- 0x801189F0: place the follower, then draw the player object --- */

/*
 * player_object_draw_with_follower: place the follower, then draw the player object.
 *
 * Game: calls follower_place_beside_ship, draws as player_object_draw and clears player_climbing_flag.
 * In: the player object.
 * Out: none.
 * Side effects: draws; moves the follower.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void player_object_draw_with_follower(FieldActor *actor) {
    s32 saved;
    f32 field_1a8;
    f32 field_190;

    if (skies_live_step != 0) {
        skies_live_walker_drawn(actor); /* port: where the tick draws him (live_hooks.h) */
        skies_live_walker_shadow(1);
    }
    follower_place_beside_ship(actor);
    if (skies_live_step != 0) {
        skies_live_walker_shadow(0);
    }
    saved = object_draw_cull_off;
    object_draw_cull_off = 1;
    field_190 = actor->step_190;
    field_1a8 = actor->blend_step;
    if (player_input_diverted != 0) {
        actor->step_190 = 0.0f;
        actor->blend_step = 0.0f;
    }
    if (actor->done_19C == 0) {
        route_object_draw_blended(actor);
    } else {
        route_object_draw_with_textures(actor);
    }
    actor->step_190 = field_190;
    actor->blend_step = field_1a8;
    object_draw_cull_off = saved;
    player_climbing_flag = 0;
}

/* --- 0x80118AA4: place a follower beside the player's ship --- */

#define CONFIG(actor) ((FollowerPlaceBesideShipConfig *)HOST((actor)->config_1C8))

/*
 * Departure from the decomp: the actors (0x270-byte payloads) keep their retail layout, so their field
 * record (+0x1C8) and script state (+0x1D8) slots hold guest addresses (guest.h),
 * read through HOST(). The record keeps its retail layout (model_data.h): its
 * parameter list (+0x10) and model list (+0x14) are guest addresses, and the model
 * list's entries are guest addresses of model references whose first word (the
 * model) is copied into the follower's +0xE4 word as it is. player_actor stays a
 * host pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * For a player ship with an id in 0xC3B4..0xC47C, outside battle and events: takes
 * the speed from the follower record's parameter word 3 (default 8), gives the
 * follower the ship's model for that speed level, moves it by its velocity while its
 * script state is moving, adds the follow offset (follower_sample_offset), faces the camera,
 * adjusts the height for a few maps, draws it (route_object_draw_deferred_fog), then restores its
 * placement, velocity, flags and model. Retail copies the 0x24-byte placement into
 * a 12-byte local `placed` and back, overrunning it into dead slots; `placed` here
 * holds the whole placement (porting rules: "a port must use a 0x24-byte buffer").
 *
 * Despite its name this is the actor's shadow: the "follower" is a plain volume, one of two models
 * by size, laid from the actor's place along the light (scene_lights.view gives its turn and
 * slope, +0xB4 the way back along its length) and recorded with the field's other shadows
 * (deferred_record_model), which are drawn over the ground together after the tasks.
 * Game: draws the player's shadow, and other actors', with a height of its own on a few maps.
 * In: the actor (+0x38 placement, +0x1C8 record with the shadow's size, +0x17A id).
 * Out: none.
 * Side effects: records a display list; the actor's fields it borrows are put back.
 * Confirmed: Lower City, 2026-12-22 (the live step's walk): the list it records is the last of
 *   the tick's in 128 of 128, 4.4 to 5.1 units from him, always the same way however he turns.
 */

static inline s32 follower_place_beside_ship_moving(FollowerPlaceBesideShipMover *mover)
{
    s32 moving = 0;

    if (mover->mode_178 == 1 || mover->mode_178 == 3) {
        moving = 1;
    }
    moving = moving != 0;
    return moving;
}

void follower_place_beside_ship(FollowerPlaceBesideShipActor *actor)
{
    FollowerPlaceBesideShipActor *leader;
    FollowerPlaceBesideShipList *list;
    FollowerPlaceBesideShipPlacement offset;
    FollowerPlaceBesideShipPlacement saved;
    s32 spin_x;
    s32 spin_y;
    s32 spin_z;
    u32 motion;
    s16 flag_16C;
    s16 flag_16E;
    s32 level;
    s32 skip;
    f32 velocity_y;
    f32 velocity_z;
    f32 velocity_x;
    f32 speed;

    if (follower_stage_class == 2 || (leader = (*(FollowerPlaceBesideShipActor * *)&player_actor)) == 0 || player_footprint_points == 1 ||
        ((*(RouteRuntime *)&event_flag_bits).flags_88 & 0x2000) != 0) {
        return;
    }
    if (leader->id_17A < 0xC3B4 || leader->id_17A > 0xC47C) {
        return;
    }
    list = (FollowerPlaceBesideShipList *)HOST(CONFIG(actor)->list_10);
    speed = (f32)(list->count_00 > 2 ? list->value_0C : 0);
    if (0.0f == speed) {
        speed = 8.0f;
    }
    if (speed < 20.0f) {
        level = 1;
        speed /= 10.0f;
    } else {
        level = 2;
        speed /= 40.0f;
    }
    motion = actor->motion_E4;
    if ((actor->motion_E4 = *(u32 *)HOST(((FollowerPlaceBesideShipTables *)HOST(CONFIG(leader)->tables_14))->entries_04[level])) == 0) {
        return;
    }
    words_copy_block(&saved, &actor->placement, sizeof(FollowerPlaceBesideShipPlacement));
    velocity_x = actor->velocity_B4.x;
    velocity_y = actor->velocity_B4.y;
    velocity_z = actor->velocity_B4.z;
    spin_x = actor->spin_C0[0];
    spin_y = actor->spin_C0[1];
    spin_z = actor->spin_C0[2];
    if (actor->mover_1D8 != 0 && follower_place_beside_ship_moving((FollowerPlaceBesideShipMover *)HOST(actor->mover_1D8))) {
        actor->placement.position.x += velocity_x;
        actor->placement.position.y += actor->velocity_B4.y;
        actor->placement.position.z += actor->velocity_B4.z;
        actor->placement.rotation[0] += actor->spin_C0[0];
        actor->placement.rotation[1] += actor->spin_C0[1];
        actor->placement.rotation[2] += actor->spin_C0[2];
    } else if (actor->flag_16C == 1) {
        f32 matrix[4][4];
        Vec3f moved;

        render_matrix_set_identity(matrix);
        render_matrix_rotate_zyx(matrix, actor->spin_C0[0], actor->spin_C0[1], actor->spin_C0[2]);
        render_matrix_rotate_zyx(matrix, actor->placement.rotation[0], actor->placement.rotation[1],
                    actor->placement.rotation[2]);
        render_matrix_transform_point(matrix, &actor->velocity_B4, &moved);
        actor->placement.position.x += moved.x;
        actor->placement.position.y += moved.y;
        actor->placement.position.z += moved.z;
    }
    follower_sample_offset(&offset, actor, HOST(actor->motion_E8), actor->height_18C);
    actor->placement.position.x += offset.position.x;
    actor->placement.position.y += offset.position.y;
    actor->placement.position.z += offset.position.z;
    {
        Vec3f origin;

        origin.x = origin.y = origin.z = 0.0f;
        actor->placement.rotation[1] = -camera_yaw_between_points(scene_lights.view, &origin) - 0x4000;
        origin.y = __fabs(0.005493164f * (f32)camera_pitch_between_points(scene_lights.view, &origin));
        if (origin.y > 90.0f) {
            origin.y = 180.0f - origin.y;
        }
    }
    actor->placement.speed_50 = speed;
    actor->placement.reach_58 = 2.0f * speed;
    actor->placement.step_54 = 2.0f;
    actor->velocity_B4.x = actor->velocity_B4.y = actor->spin_C0[0] = actor->spin_C0[1] =
        actor->spin_C0[2] = 0;
    if (level == 1) {
        actor->velocity_B4.z = -1.0f * (6.0f * speed);
    } else {
        actor->velocity_B4.z = -1.0f * (24.0f * speed);
    }
    flag_16C = actor->flag_16C;
    flag_16E = actor->flag_16E;
    actor->flag_16C = 1;
    actor->flag_16E = 0;
    if (follower_stage_class == 1) {
        route_fog_draw_unlit = 1;
    }
    {
        FollowerPlaceBesideShipPlacement placed;

        skip = 0;
        words_copy_block(&placed, &actor->placement, sizeof(FollowerPlaceBesideShipPlacement));
        if ((*(RouteState *)&party_route).map_00 == 8 && (*(RouteState *)&party_route).area_08 == 'a') {
            if (actor->id_17A == 0xC3B4 && player_change_id == 0xC47C) {
                actor->placement.position.y += 4.0f;
            } else if (actor->id_17A == 0xBC0 || actor->id_17A == 0xBC2) {
                actor->placement.position.y += 4.0f;
            } else if (actor->id_17A == 0xBC6) {
                actor->placement.position.y += 3.0f;
            } else {
                actor->placement.position.y += 1.0f;
            }
        } else if ((*(RouteState *)&party_route).map_00 == 0x22) {
            if ((*(RouteState *)&party_route).area_08 == 'a') {
                if (actor->id_17A == 0xBD0) {
                    actor->placement.position.y -= 1.5f;
                } else if (actor->id_17A == 0xBD4) {
                    actor->placement.position.y -= 3.1f;
                } else {
                    actor->placement.position.y -= 1.5f;
                }
            } else if ((*(RouteState *)&party_route).area_08 == 'b') {
                if (actor->id_17A == 0xBC2 || actor->id_17A == 0xBD6) {
                    actor->placement.position.y += 1.5f;
                } else if (actor->id_17A == 0xBC3) {
                    actor->placement.position.y += 1.5f;
                } else if (actor->id_17A == 0xBC4) {
                    actor->placement.position.y += 0.5f;
                } else {
                    actor->placement.position.y -= 1.5f;
                }
            } else if ((*(RouteState *)&party_route).area_08 == 'c') {
                if (actor->id_17A == 0xBD2) {
                    actor->placement.position.y -= 3000.0f;
                } else if (actor->id_17A == 0xBC7) {
                    actor->placement.position.y -= 2.4f;
                } else {
                    actor->placement.position.y -= 1.5f;
                }
            } else if ((*(RouteState *)&party_route).area_08 == 'g') {
                if (actor->id_17A == 0xBD4) {
                    actor->placement.position.y -= 3.1f;
                } else {
                    actor->placement.position.y -= 1.5f;
                }
            } else if ((*(RouteState *)&party_route).area_08 == 'h') {
                if (actor->id_17A == 0xBD0) {
                    actor->placement.position.y -= 1.4f;
                } else {
                    actor->placement.position.y -= 1.5f;
                }
            } else if ((*(RouteState *)&party_route).area_08 == 'i') {
                if (actor->id_17A == 0xBC7) {
                    actor->placement.position.y -= 2.4f;
                } else {
                    actor->placement.position.y -= 1.5f;
                }
            } else if ((*(RouteState *)&party_route).area_08 == 'f') {
                if (actor->id_17A == 0xBD4) {
                    actor->placement.position.y -= 3.1f;
                } else if (actor->id_17A == 0xBD2) {
                    actor->placement.position.y -= 3000.0f;
                } else if (actor->id_17A == 0xBD0) {
                    actor->placement.position.y -= 1.4f;
                } else if (actor->id_17A == 0xBC7) {
                    actor->placement.position.y -= 2.4f;
                } else {
                    actor->placement.position.y -= 1.5f;
                }
            } else {
                actor->placement.position.y -= 1.5f;
            }
        } else if ((*(RouteState *)&party_route).map_00 == 0x23) {
            if ((*(RouteState *)&party_route).area_08 == 'd') {
                if (actor->id_17A == 0xBD0) {
                    actor->placement.position.y -= 1.4f;
                } else if (actor->id_17A == 0xBD4) {
                    actor->placement.position.y -= 3.1f;
                } else {
                    actor->placement.position.y -= 1.5f;
                }
            } else if ((*(RouteState *)&party_route).area_08 == 'g') {
                if (actor->id_17A == 0xBD0) {
                    actor->placement.position.y -= 1.4f;
                } else {
                    actor->placement.position.y -= 1.5f;
                }
            } else if ((*(RouteState *)&party_route).area_08 == 'f') {
                if (actor->id_17A == 0xBD2) {
                    actor->placement.position.y -= 3000.0f;
                } else if (actor->id_17A == 0xBC7) {
                    actor->placement.position.y -= 2.4f;
                } else {
                    actor->placement.position.y -= 1.5f;
                }
            } else if ((*(RouteState *)&party_route).area_08 == 'i') {
                if (actor->id_17A == 0xBD2) {
                    actor->placement.position.y -= 3000.0f;
                } else if (actor->id_17A == 0xBC7) {
                    actor->placement.position.y -= 2.4f;
                } else {
                    actor->placement.position.y -= 1.5f;
                }
            } else {
                actor->placement.position.y -= 1.5f;
            }
        } else if ((*(RouteState *)&party_route).map_00 == 0xF7 && (*(RouteState *)&party_route).area_08 == 'a') {
            if (actor->id_17A == 0x7858 || actor->id_17A == 0x986E) {
                actor->placement.position.y += 3.0f;
            } else {
                actor->placement.position.y -= 0.5f;
            }
        } else if ((*(RouteState *)&party_route).map_00 == 0xFA && (*(RouteState *)&party_route).area_08 == 'a') {
            if (actor->id_17A == 0x7533) {
                actor->placement.position.y -= 1.5f;
            }
        } else if ((*(RouteState *)&party_route).map_00 == 0x70 && (*(RouteState *)&party_route).area_08 == 'b') {
            if (actor->id_17A == 0xBB8) {
                actor->placement.position.y -= 3000.0f;
            } else {
                actor->placement.position.y -= 2.7f;
            }
        } else if ((*(RouteState *)&party_route).map_00 == 0x70 && (*(RouteState *)&party_route).area_08 == 'c') {
            if (actor->id_17A == 0x7562) {
                actor->placement.position.y -= 3000.0f;
            } else {
                actor->placement.position.y -= 0.5f;
            }
        } else if ((*(RouteState *)&party_route).map_00 == 0x11) {
            if (actor->id_17A == 0xBC2) {
                actor->placement.position.y -= 1.7f;
            } else if (actor->id_17A == 0xBC5) {
                actor->placement.position.y += 1.5f;
            } else if (actor->id_17A == 0xBB8) {
                actor->placement.position.y -= 2.4f;
            } else if (actor->id_17A == 0xBBC) {
                actor->placement.position.y -= 3.1f;
            } else if (actor->id_17A == 0xBB9) {
                actor->placement.position.y -= 1.0f;
            } else if (actor->id_17A == 0xBC6) {
                skip = 1;
            } else {
                actor->placement.position.y -= 2.3f;
            }
        } else if ((*(RouteState *)&party_route).map_00 == 0xD && (*(RouteState *)&party_route).area_08 == 'c') {
            if (actor->id_17A == 0xBBD) {
                skip = 1;
            }
        } else {
            actor->placement.position.y -= 0.5f;
        }
        if (skip == 0) {
            route_object_draw_deferred_fog(actor);
        }
        words_copy_block(&actor->placement, &placed, sizeof(FollowerPlaceBesideShipPlacement));
    }
    actor->flag_16C = flag_16C;
    actor->flag_16E = flag_16E;
    actor->velocity_B4.x = velocity_x;
    actor->velocity_B4.y = velocity_y;
    actor->velocity_B4.z = velocity_z;
    actor->spin_C0[0] = spin_x;
    actor->spin_C0[1] = spin_y;
    actor->spin_C0[2] = spin_z;
    words_copy_block(&actor->placement, &saved, sizeof(FollowerPlaceBesideShipPlacement));
    actor->motion_E4 = motion;
}

/* --- 0x801195E4: classify the stage against a table of 24 --- */

/*
 * stage_class_from_table: classify the stage against a table of 24.
 *
 * Game: sets follower_stage_class to 2 when the stage and letter equal the reference pair (follower_excluded_route),
 *   1 when they are in the table (follower_stages), else 0.
 * In: none.
 * Out: none.
 * Side effects: writes follower_stage_class.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void stage_class_from_table(void) {
    RouteState *state;
    StageClassFromTableRoutePair *reference;
    s32 route_id;
    s8 route_letter;
    s32 signed_route_letter;
    s32 i;

    state = &(*(RouteState *)&party_route);
    reference = &follower_excluded_route;
    route_id = state->route_id;
    route_letter = state->area_08;
    signed_route_letter = route_letter;
    if ((route_id == reference->route_id) &&
        (signed_route_letter == reference->route_letter)) {
        follower_stage_class = 2;
        return;
    }

    for (i = 0; i < 24; i++) {
        if ((route_id == follower_stages[i].route_id) &&
            (route_letter == follower_stages[i].route_letter)) {
            follower_stage_class = 1;
            return;
        }
    }

    follower_stage_class = 0;
}

/* --- 0x80119744: sample a follower's offset from its motion --- */

/*
 * Departure from the decomp: the motion keeps its retail layout in its NMDM chunk (model_data.c), so
 * its node data word and that node's two key array words are guest addresses (the
 * POF0 relocation resolved them); the decomp's `void *` moved the frame count.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Without a motion the offset is lbl_80349E18 and no rotation. Otherwise samples the
 * motion's first node at `frame` (motion_sampler_select): its position (motion_sampler_position_channel, spline)
 * rotated by the transform's angles and scaled by its scale, and its rotation
 * (motion_sampler_rotation_channel); a missing channel gives lbl_80349E18 or zero angles.
 */

void follower_sample_offset(FollowerSampleOffsetOutput *output,
                 FieldActor *transform,
                 FollowerSampleOffsetAnimation *animation,
                 f32 frame) {
    FollowerSampleOffsetTrackSet *tracks;

    if (animation == 0) {
        output->position.x = 0.0f;
        output->position.y = 0.0f;
        output->position.z = 0.0f;
        output->rotation[0] = 0;
        output->rotation[1] = 0;
        output->rotation[2] = 0;
        return;
    }

    motion_sampler_select(animation, frame);
    tracks = (FollowerSampleOffsetTrackSet *)HOST(animation->tracks_00);
    if (tracks->position_00 != 0) {
        Vec3f position;
        PoseFindFreeSpotAlongAxisMatrix matrix;

        motion_sampler_position_channel(&position, 1);
        ((void (*)(PoseFindFreeSpotAlongAxisMatrix))render_matrix_set_identity)(matrix);
        ((void (*)(PoseFindFreeSpotAlongAxisMatrix, s32, s32, s32))render_matrix_rotate_zyx)(matrix, transform->angle_x_s32,
                    transform->angle, transform->angle_z_s32);
        render_matrix_scale(matrix, transform->scale.x,
                    transform->scale.y, transform->scale.z);
        render_matrix_transform_direction(matrix, &position, &output->position);
    } else {
        output->position.x = 0.0f;
        output->position.y = 0.0f;
        output->position.z = 0.0f;
    }

    if (tracks->rotation_04 != 0) {
        motion_sampler_rotation_channel(output->rotation, 1);
    } else {
        output->rotation[0] = 0;
        output->rotation[1] = 0;
        output->rotation[2] = 0;
    }
}

/* --- 0x80119850: player route object set-up (start position) --- */

/*
 * player_route_object_setup: player route object set-up (start position).
 *
 * Game: sets up the player in a scene: his start position and heading, footprint and collision
 *   state, and the movement globals from his variant's entry of player_variant_records (the diving suit's
 *   halves them).
 * In: player, the player's route object; the start position player_resume_x/84/80 and heading
 *   player_resume_heading (unused when x is the sentinel lbl_80349E90); player_resume_route_id (handed to
 *   ground_probe_state_init with the new collision state); the variant player_change_id.
 * Out: nothing.
 * Side effects: writes the position and heading, calls player_variant_footprint, allocates the collision
 *   state (ground_probe_state_new), resets shared movement globals. With --quick-diving, doubles the diving
 *   suit's (skies_quick_diving_variant).
 * Confirmed: setting player_resume_x to put the player at his saved pose was overridden by the
 *   scene script (PR #48; the development notes, "Wrong turns"). The variant table
 *   read from the disc (docs/game/moving-around.md).
 */
void player_route_object_setup(PlayerRouteObjectSetupObject *player) {
    player->field_1c4 = skies_guest_address(arena_allocate_tracked(0x18));

    player_walk_motion_rate = ((PlayerRouteObjectSetupEntry *)&player_variant_records)[player_variant_index()].field_a0;
    player_stick_speed_scale = ((PlayerRouteObjectSetupEntry *)&player_variant_records)[player_variant_index()].field_94;
    player_stick_speed_copy = ((PlayerRouteObjectSetupEntry *)&player_variant_records)[player_variant_index()].field_94;
    player_run_speed = ((PlayerRouteObjectSetupEntry *)&player_variant_records)[player_variant_index()].field_98;
    player_walk_speed = ((PlayerRouteObjectSetupEntry *)&player_variant_records)[player_variant_index()].field_9c;
    skies_quick_diving_variant(player_variant_index()); /* skies: --quick-diving (src/features/quickmove) */
    player_turn_rate = 4.0f;
    ladder_motion_rate = 1.0f;
    player->state_170 = 1;
    player->state_172 = 0;
    player_input_diverted = 0;
    actor_note_selected_change(1, player);
    player->field_1a8 = 0.2f;
    object_param_block_set_defaults(1, player);

    player->field_04 = 0;
    player_still_frames = 0;
    player->field_4c = 0;
    player->field_44 = 0;

    if (3.4028235e38f != player_resume_x) {
        player->field_38 = player_resume_x;
        player->field_3c = player_resume_y;
        player->field_40 = player_resume_z;
        player->field_48 = (s32)(0.005493164f * player_resume_heading);
    }

    player_variant_footprint(player_variant_index());
    player->field_1b8 = skies_guest_address(ground_probe_state_new(0xFFFF, 0xFFFF, 0));

    if (((u32)player_resume_route_id + 0x80010000) != 0xFFFF &&
        (3.4028235e38f != player_resume_x)) {
        ground_probe_state_init(0xFFFF, player_resume_route_id, ((void *)skies_host_address(player->field_1b8)));
    }

    (*(s32 *)&player_change_request) = 0;
    player_is_ship = 0;
    encounter_move_amount = 0.0f;
    encounter_gate = 0;
}

/* --- 0x80119A28: hide the player while the look camera is close --- */

/*
 * player_look_mode_fade: hide the player while the look camera is close.
 *
 * Game: in look mode makes the player transparent when the camera is within a distance; when
 *   leaving counts ten frames (or until the camera is far) and then shows it and clears the look
 *   mode.
 * In: the player object.
 * Out: none.
 * Side effects: writes the fade (+0x1C) and the look mode words.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void player_look_mode_fade(PlayerLookModeFadeObject *player) {
    f32 value;
    s32 state;

    if (encounter_gate != 0) {
        value = camera_reference_distance_squared(player, ((PlayerLookModeFadeEntry *)&player_variant_records)[player_variant_index()].field_2C);
        state = encounter_gate;
        if (state == 1) {
            if (value < 36.0f) {
                player->field_1C = -1.0f;
            } else {
                player->field_1C = 0.0f;
            }
        } else if (state >= 2) {
            if (value >= 36.0f) {
                goto clear_state;
            }
            state++;
            encounter_gate = state;
            if (state < 10) {
                goto set_state;
            }
        clear_state:
            player->field_1C = 0.0f;
            player_input_diverted = 0;
            encounter_gate = 0;
            return;
        set_state:
            player->field_1C = -1.0f;
        }
    }
}

/* --- 0x80119AF4: one frame of the player on foot --- */

/*
 * player_act_update: one frame of the player on foot.
 *
 * Game: applies a position command, runs the handler of the action state (table player_action_handlers), on
 *   the ground spawns the wake and footsteps, measures the distance walked, tests the touch
 *   volumes (player_scan_touch_volumes's logic) and toggles the look mode on its button.
 * In: the player's task.
 * Out: none.
 * Side effects: writes the player; many globals.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void player_act_update(PlayerActUpdateTask *task) {
    PlayerActUpdateGate gate;
    u32 result;
    s8 code;
    PlayerActUpdateRoute *route;

    if (player_is_ship == 1) {
        return;
    }

    route = task->route_24;
    player_apply_route_command(route);
    if (player_action_class() != 0) {
        player_input_diverted = 0;
    }
    floor_encounter_zone = 0;
    player_action_handlers[route->state_170](route);

    if (player_action_class() == 0) {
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
        if (gate.first != 1 && encounter_gate == 0) {
            field_ship_spawn_wake(route);
            player_footstep_sounds(route);
        }
    }

    if (floor_encounter_zone < 1 || floor_encounter_zone > 8) {
        encounter_move_amount = 0.0f;
    } else {
        encounter_move_amount += geometry_points_distance(&route->field_38, &route->field_104);
    }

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
    if (gate.first == 0) {
        if ((*(u32 *)(((u8 *)&event_flag_bits) + 0x84) & 0x80000000U) == 0) {
            code = (s8)((s32 (*)(void))camera_kind_current)();
            if (code != 0x0C && screen_fading != 1) {
                PlayerActUpdateLink *link;

                link = ((PlayerActUpdateLink *)skies_host_address(route->field_1bc));
                if (player_climbing_flag == 0) {
                    link->field_18 = skies_guest_address((u8 *)route + 0x38);
                    link->field_20 = skies_guest_address((u8 *)route + 0x44);
                    link->field_24 = 0;
                    link->field_28 = 0;
                } else {
                    link->field_18 = skies_guest_address((u8 *)route + 0x38);
                    link->field_20 = skies_guest_address((u8 *)route + 0x44);
                    link->field_24 = skies_guest_address((u8 *)route + 0xB4);
                    link->field_28 = skies_guest_address((u8 *)route + 0xC0);
                }
                collision_list_update_world(link);
                result = field_ship_nearest_target(0, route, link);
                if ((pad_record_table[0]->pressed & 0x00000100U) != 0) {
                    if (player_action_class() == 0) {
                        PlayerActUpdateLink *other;

                        other = ((PlayerActUpdateLink *)skies_host_address(route->field_1c0));
                        ((f32 *)((void *)skies_host_address(other->field_18)))[0] = route->field_38;
                        ((f32 *)((void *)skies_host_address(other->field_18)))[1] = route->field_3c;
                        ((f32 *)((void *)skies_host_address(other->field_18)))[2] = route->field_40;
                        ((u32 *)((void *)skies_host_address(other->field_20)))[0] = route->field_44;
                        ((u32 *)((void *)skies_host_address(other->field_20)))[1] = route->field_48;
                        ((u32 *)((void *)skies_host_address(other->field_20)))[2] = route->field_4c;
                        collision_list_update_world(other);
                        result |= field_ship_nearest_target(1, route, other);
                    }
                }
            }
        }
        player_touching_volume = result;
    }

    if (encounter_gate != -1) {
        if ((pad_record_table[0]->pressed & 0x00000800U) != 0) {
            if (field_puzzle_look_gate == 0) {
                if (player_action_class() == 0) {
                    if (encounter_gate == 0) {
                        if (camera_look_mode_enter() == 1) {
                            encounter_gate = 1;
                            player_input_diverted = 1;
                        }
                    } else {
                        camera_look_mode_leave();
                        encounter_gate = 2;
                    }
                }
            }
        }
        player_look_mode_fade(route);
    }
}

/* --- 0x80119E50: give the player the new model's motion --- */

/*
 * player_change_take_motion: give the player the new model's motion.
 *
 * Game: after a change of player clears the stick history and takes the source's motion data and
 *   frame: on the ground restarts the standing state, on a ladder notes the change, otherwise
 *   just swaps the motion.
 * In: task, the source object.
 * Out: none.
 * Side effects: writes the player.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void player_change_take_motion(PlayerChangeTakeMotionTask *task, PlayerChangeTakeMotionRoute *source) {
    u16 state;

    stick_history[0] = 0.0f;
    stick_history[1] = 0.0f;
    stick_history[2] = 0.0f;
    stick_history[3] = 0.0f;
    stick_history[4] = 0.0f;
    stick_history[5] = 0.0f;
    stick_history[6] = 0.0f;
    stick_history[7] = 0.0f;

    state = task->route_24->state_170;
    if ((state < 0x16) || (state > 0x19)) {
        task->route_24->field_044 = 0;
    }

    if (player_change_skip_motion == 1) {
        player_change_skip_motion = 0;
        return;
    }

    state = task->route_24->state_170;
    if (((state >= 1) && (state <= 4)) ||
        ((state >= 0x16) && (state <= 0x19))) {
        task->route_24->field_0E8 = source->field_0E8;
        task->route_24->field_18C = source->field_18C;
        state = task->route_24->state_170;
        if ((state >= 1) && (state <= 4)) {
            task->route_24->state_170 = 1;
        } else {
            task->route_24->state_170 = 0x16;
        }
        task->route_24->field_172 = 0;
        actor_note_selected_change(1, task->route_24);
        return;
    }

    if ((state >= 7) && (state <= 8)) {
        task->route_24->field_0E8 = source->field_0E8;
        task->route_24->field_18C = source->field_18C;
        actor_note_selected_change(0x1D, task->route_24);
        return;
    }

    if (player_action_class() == 4) {
        task->route_24->field_0F0 = source->field_0E8;
        task->route_24->field_1A0 = source->field_18C;
        task->route_24->field_19C = 0;
    } else {
        task->route_24->field_0E8 = source->field_0E8;
        task->route_24->field_18C = source->field_18C;
        task->route_24->field_19C = 0;
    }
}

/* --- 0x80119FF4: the "objPlayerAct" route task: set up, update and tear down the player route object --- */

/*
 * Departure from the decomp: the object (the task's 0x270-byte
 * actor payload) keeps its retail layout (decision 0009), so its texture list
 * (+0x100), collision (+0x1B8), descriptor (+0x1BC), render object (+0x1C0),
 * selection holder (+0x1C4) and field record (+0x1C8) slots hold guest addresses
 * (guest.h). The record keeps its retail layout in the field data file, so its +0x14
 * model list and the list's items are guest addresses too. The task's slot 0 is at
 * host +0x28, where the decomp's view already puts it (task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 */

void obj_player_act_task(ObjPlayerActTaskTask *task) {
    ObjPlayerActTaskList *list;
    void *entry;
    void *model;
    s32 id;
    s32 i;

    (*(ObjPlayerActTaskTask * *)&player_task) = task;
    (*(FieldActor * *)&player_actor) = task->route_24;

    switch (task->state_19) {
    case 0:
    case 0xFE:
        field_camera_task_create();
        texture_cache_register_list(HOST(task->route_24->resource_100));
        for (i = 1; i < 8; i++) {
            list = (ObjPlayerActTaskList *)HOST(((ObjPlayerActTaskGroup *)HOST(task->route_24->input))->list_14);
            entry = HOST(list->entries_04[i]);
            if (entry != 0) {
                model = (u8 *)entry + 8;
                if (model != 0) {
                    texture_cache_register_list(model);
                }
            }
        }
        player_route_object_setup(task->route_24);
        actor_script_state_create(task);
        script_handler_install(task->route_24, 0x0D, player_change_take_motion);
        task->state_19 = 2;
        break;
    case 1:
    case 2:
        id = (*(RouteState *)&party_route).map_00;
        if (id == 0x83 && (*(RouteState *)&party_route).area_08 == 0x65) {
            if (field_after_battle != 0) {
                break;
            }
        }
        if (id == 0) {
            camera_player_hook_stub(0);
        }
        player_script_held = 1;
        player_control_locked = 1;

        if (script_actor_step(task->route_24) != 0) {
            idle_dimmer_reset_counter();
            camera_look_mode_leave();
            encounter_gate = -1;
            break;
        }

        if (encounter_gate != -1) {
            player_script_held = 0;
            player_control_locked = 0;
        }

        player_change_execute(player_change_request);
        player_act_update(task);

        field_persistent_state.player_x = task->route_24->position.x;
        field_persistent_state.player_y = task->route_24->position.y;
        field_persistent_state.player_z = task->route_24->position.z;
        field_persistent_state.player_angle_x = task->route_24->angle_x;
        field_persistent_state.player_angle_y = task->route_24->angle_u32;
        field_persistent_state.player_angle_z = task->route_24->angle_z;

        if (encounter_gate == -1) {
            encounter_gate = 0;
        }
        break;
    case 0xFF:
        if (player_change_saved_model != 0) {
            player_change_request = 0x7FFFFFFF;
            player_change_execute(0x7FFFFFFF);
        }
        actor_script_state_free(task->route_24);
        texture_cache_release_list(HOST(task->route_24->resource_100), 0);
        for (i = 1; i < 9; i++) {
            list = (ObjPlayerActTaskList *)HOST(((ObjPlayerActTaskGroup *)HOST(task->route_24->input))->list_14);
            entry = HOST(list->entries_04[i]);
            model = (u8 *)entry + 8;
            if (model != 0) {
                texture_cache_release_list(model, 0);
            }
        }
        collision_list_unlink(HOST(task->route_24->resource_1C0));
        arena_free_list0(HOST(task->route_24->resource_1C0));
        task->route_24->resource_1C0 = 0;
        arena_free_list0(HOST(task->route_24->collision));
        arena_free_list0_clone(HOST(task->route_24->container_1C4));
        if (task->route_24->resource_100 != 0) {
            texture_cache_release_list(HOST(task->route_24->resource_100), 0);
        }
        camera_task_request_shutdown();
        route_task_release(task);
        (*(FieldActor * *)&player_actor) = 0;
        break;
    }
}

/* --- 0x8011A2A8: request the player model --- */

/*
 * Departure from the decomp: the decomp
 * defines it `void`, but its caller stage_handler_find stores the request owner's handle
 * that retail leaves in r3 (player_model_file_request); the host returns it.
 * Port rule: preserve retail ABI and data assumptions;
 * "Retail bugs the port must handle" (player_model_request).
 *
 * Requests "/player.mld" (player_model_path) through field_data_request with id 0x7FFF (no
 * ground pool) and returns the request owner's handle.
 */

void *player_model_request(void) {
    return field_data_request(player_model_path, 0x7FFF);
}

/* --- 0x8011A2D4: fldRain: a rain zone's dark screen quad and lightning --- */

#define MINIMUM(a,b) ((a)<(b)?(a):(b))

#define MAGNITUDE(a) ((a)<0.0f?-(a):(a))

static inline void draw(ColouredVertex *vertices, Context *context, FldRainTaskRoute *route, u32 color) {
    vertices[0].color=vertices[1].color=vertices[2].color=vertices[3].color=color;
    draw_context_init_default(context);
    draw_context_push(context);
    if (route->flashing) { context->words[7]=8; context->words[8]=10; }
    primitive_coloured_strip_2d(vertices,4,1);
    draw_context_pop(0);
}
/*
 * fld_rain_task: the "fldRain" route object (lbl_802E2888), a rain zone's dark screen quad
 * and lightning.
 *
 * Game: while the ship is inside its zone, a dark full-screen quad fades in, and lightning
 *   flashes it white at random with thunder. On a099a one zone is at (-800, 5600).
 * In: the route task (actor in slot 0); its option list through actor +0x1C8, record
 *   +0x10, ten words: the count, then the centre x and z, the half-width, the top and the
 *   bottom (floats), the chance of a flash per frame, the quad's maximum alpha, a flash's
 *   alpha and the step (u32); the player's position (player_actor +0x38 to +0x40); the
 *   world's wrap (lbl_80349EE0, lbl_80349EE8).
 * Out: nothing.
 * Side effects: the zone is a square: the wrapped distance on each axis below the
 *   half-width, and the height between the bottom and the top. State 1 waits outside it;
 *   state 2 fades the quad in (colour 0x202020) by the step to the maximum, then state 4;
 *   state 3 fades it out; state 4 draws it and flashes when rand() / 32768 is below the
 *   chance (game_rand, so it takes the game's random numbers), playing the thunder
 *   (sound_effect_play) and setting the quad white at the flash's alpha, which fades by the
 *   step, after which the dark quad fades back in from 0. The actor keeps the phase at
 *   +0x20C, the flash flag at +0x210 and the quad's alpha at +0x214. The colours are
 *   constants, not list values.
 * Confirmed: in the port (2026-11-15) at a099a's zone with the ship placed by a debug
 *   cheat: the screen darkens on entry and flashes on the same frames with or without
 *   --day-night, which reads the zone and the quad's alpha to ease its night look there
 *   (the development notes, "Step 1 results").
 */
void fld_rain_task(Task *task) {
    Params *params;
    FldRainTaskRoute *route=task->route;
    ColouredVertex *vertices=rain_screen_quad;
    Context context;
    float dx,dz,x,z;
    /* Allocation clears phase; this callback keeps it in 0..2. */
    u32 color;
    params=((Params *)skies_host_address(((Group *)skies_host_address(route->group))->params));
    if (!(*(FldRainTaskRoute * *)&player_actor)) return;
    dx=params->x-(*(FldRainTaskRoute * *)&player_actor)->x;
    dz=params->z-(*(FldRainTaskRoute * *)&player_actor)->z;
    /* World wrap 16800 x 14400; only positive deltas wrap. */
    x=MAGNITUDE(MINIMUM(dx,16800.0f-dx));
    z=MAGNITUDE(MINIMUM(dz,14400.0f-dz));
    switch ((int)task->state) {
    case 0:
        /* "fldRain Option Num Error": needs 10 option values. */
        if (params->id<10) debug_print_compiled_out(fld_rain_message);
        vertices[0].position.x=0.0f;
        vertices[0].position.y=0.0f;
        vertices[1].position.x=0.0f;
        vertices[1].position.y=480.0f;
        vertices[2].position.x=640.0f;
        vertices[2].position.y=0.0f;
        vertices[3].position.x=640.0f;
        vertices[3].position.y=480.0f;
        /* 640x480 screen quad at depth screen_depth_map_range(-2.0). */
        vertices[0].position.z=vertices[1].position.z=vertices[2].position.z=vertices[3].position.z=screen_depth_map_range(-2.0f);
        vertices[0].color=vertices[1].color=vertices[2].color=vertices[3].color=0xFFFFFFFF;
        task->value=-15.0f;
        task->state++;
        break;
    case 1:
        if (x<params->radius && z<params->radius && (*(FldRainTaskRoute * *)&player_actor)->y<params->top && (*(FldRainTaskRoute * *)&player_actor)->y>params->bottom) task->state=2;
        break;
    /* Fade in (dark 0x202020) to max, then state 4. */
    case 2:
        if (x>params->radius || z>params->radius || (*(FldRainTaskRoute * *)&player_actor)->y>params->top || (*(FldRainTaskRoute * *)&player_actor)->y<params->bottom) task->state=3;
        if (route->flashing) {
            route->alpha-=params->step;
            if (route->alpha<0) {route->alpha=0;route->flashing=0;}
            color=((u32)route->alpha<<24)|0xFFFFFF;
        } else {
            if (route->alpha+params->step<params->max) route->alpha+=params->step;
            else {route->alpha=params->max;task->state=4;}
            color=((u32)route->alpha<<24)|0x202020;
        }
        draw(vertices,&context,route,color);
        break;
    /* Fade out to 0, then back to state 1. */
    case 3:
        if (x<params->radius && z<params->radius && (*(FldRainTaskRoute * *)&player_actor)->y<params->top && (*(FldRainTaskRoute * *)&player_actor)->y>params->bottom) task->state=2;
        if (route->flashing) {
            route->alpha-=params->step;
            if (route->alpha<0) {route->alpha=0;route->flashing=0;task->state=1;}
            color=((u32)route->alpha<<24)|0xFFFFFF;
        } else {
            if (route->alpha-(int)params->step>0) route->alpha-=params->step;
            else {route->alpha=0;task->state=1;}
            color=((u32)route->alpha<<24)|0x202020;
        }
        draw(vertices,&context,route,color);
        break;
    /* Active: random lightning flash with thunder sound. */
    case 4:
        if (x>params->radius || z>params->radius || (*(FldRainTaskRoute * *)&player_actor)->y>params->top || (*(FldRainTaskRoute * *)&player_actor)->y<params->bottom) task->state=3;
        switch (route->phase) {
        case 0:
            if ((u32)route->alpha<params->max) route->alpha+=params->step;
            /* rand() / 32768 < chance. */
            if (3.0517578e-5f*(float)game_rand()<params->chance) {sound_effect_play(8,5,12);route->phase=1;}
            color=((u32)route->alpha<<24)|0x202020;
            break;
        case 1:
            route->flashing=1;
            route->alpha=params->flash;
            route->phase=2;
            color=0;
            break;
        case 2:
            route->alpha-=params->step;
            if (route->alpha<0) {route->alpha=0;route->flashing=0;route->phase=0;}
            color=((u32)route->alpha<<24)|0xFFFFFF;
            break;
        }
        draw(vertices,&context,route,color);
        break;
    case 255: route_task_release(task); break;
    }
}

/* --- 0x8011A8B0: distance between two points, zero when tiny --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * points_distance_or_zero: distance between two points, zero when tiny.
 *
 * Game: 0 when the squared distance is under 0.025.
 * In: two points.
 * Out: the distance.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
f32 points_distance_or_zero(Vec3f *a, Vec3f *b)
{
    f32 dx;
    f32 dy;
    f32 dz;
    f32 squared;

    dx = a->x - b->x;
    dy = a->y - b->y;
    dz = a->z - b->z;
    squared = dx * dx + dy * dy + dz * dz;

    if (squared < 0.025f) {
        return 0.0f;
    }
    return sqrtf(squared);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8011A960: subtract two points --- */

/*
 * point_difference: subtract two points.
 *
 * Game: out = left - right.
 * In: output, left, right.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void point_difference(Vec3f *out, const Vec3f *left, const Vec3f *right) {
    float x_left;
    float y_left;
    float z_left;
    float x_right;
    float y_right;
    float z_right;

    z_left = left->z;
    z_right = right->z;
    y_left = left->y;
    y_right = right->y;
    x_left = left->x;
    x_right = right->x;

    out->z = z_left - z_right;
    out->y = y_left - y_right;
    out->x = x_left - x_right;
}

/* --- 0x8011A994: B-spline basis function --- */

static inline f32 bspline_basis_knot(s32 index, s32 last, s32 first) {
    f32 value;

    if (index < first) {
        value = 0.0f;
    } else if (index <= last) {
        value = (f32)(index - first + 1);
    } else {
        value = (f32)(last - first + 2);
    }
    return value;
}

/*
 * bspline_basis: B-spline basis function.
 *
 * Game: the Cox-de Boor recursion on a clamped uniform knot vector.
 * In: t, index, last, order, first.
 * Out: the weight.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
f32 bspline_basis(f32 t, s32 index, s32 last, s32 order, s32 first) {
    f32 term1;
    f32 term2;
    f32 left;
    f32 right;
    f32 scale;
    f32 weight;
    f32 product;
    s32 next;

    if (order == 1) {
        if (bspline_basis_knot(index, last, first) <= t && t < bspline_basis_knot(index + 1, last, first)) {
            return 1.0f;
        }
        if (t == (f32)(last - first + 2)) {
            if (bspline_basis_knot(index, last, first) <= t &&
                t <= bspline_basis_knot(index + 1, last, first)) {
                return 1.0f;
            }
        }
        return 0.0f;
    }

    next = index + order;
    scale = bspline_basis_knot(next - 1, last, first) - bspline_basis_knot(index, last, first);
    if (scale == 0.0f) {
        term1 = 0.0f;
    } else {
        weight = 1.0f / scale;
        left = bspline_basis_knot(index, last, first);
        product = (t - left) * bspline_basis(t, index, last, order - 1, first);
        term1 = product * weight;
    }
    scale = bspline_basis_knot(next, last, first) - bspline_basis_knot(index + 1, last, first);
    if (scale == 0.0f) {
        term2 = 0.0f;
    } else {
        weight = 1.0f / scale;
        right = bspline_basis_knot(next, last, first);
        product = (right - t) * bspline_basis(t, index + 1, last, order - 1, first);
        term2 = product * weight;
    }
    return term1 + term2;
}
