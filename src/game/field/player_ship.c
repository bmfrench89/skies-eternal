/*
 * player_ship: the player's ship: its actor and task, the bridge script, grounding.
 */

#include "guest.h"
#include "live_hooks.h"
#include "task.h"
#include "pad_record.h"
#include "game_progress.h"
#include "vec3f.h"
#include "field_actor.h"
#include "field_persistent_state.h"

typedef unsigned char u8;

typedef signed char s8;
typedef float f32;
typedef signed int s32;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed short s16;
typedef double f64;

typedef struct FieldShipBridgeScriptStartEntry {
    f32 value_00;
    int field_04;
    unsigned int flags_08;
    int field_0C;
    GuestPtr objects_10[4];
} FieldShipBridgeScriptStartEntry;

typedef struct Entry {
    unsigned char pad[0x10];
    GuestPtr value;
    unsigned char tail[0xC];
} Entry;

typedef struct ShipBarrierHeightOffsetCandidate {
    unsigned char pad_00[0x24];
    u16 flags_24;
} ShipBarrierHeightOffsetCandidate;

typedef struct ShipBarrierHeightOffsetEntry {
    f32 value_00;
    u32 flags_04;
    unsigned char pad_08[0x18];
} ShipBarrierHeightOffsetEntry;

typedef struct HitXZ {
    f32 x;
    f32 z;
} HitXZ;

typedef struct CollisionCore {
    Vec3f first;
    Vec3f second;
} CollisionCore;

typedef struct CollisionState {
    CollisionCore segment;
    Vec3f third_point;
    u16 candidate_flags_24;
    u16 pad_26;
    u32 pool_selector_28;
    s16 pool_index_2c;
    s16 resource_index_2e;
    u16 flags_30;
    u16 pad_32;
} CollisionState;

typedef struct MotionState {
    u8 pad_00[0x5c];
    f32 velocity_x_5c;
    u8 pad_60[4];
    f32 velocity_z_64;
} MotionState;

typedef struct Line3 {
    Vec3f start;
    Vec3f delta;
} Line3;

typedef struct ShipSteerBarrierDispatchOutput {
    f32 x;
    f32 unused_04;
    f32 z;
} ShipSteerBarrierDispatchOutput;

typedef struct ShipSteerBarrierDispatchInput {
    f32 unused_00;
    f32 value;
} ShipSteerBarrierDispatchInput;

typedef struct ShipSteerBarrierDispatchState {
    unsigned char pad_00[0x5C];
    f32 value_5C;
    unsigned char pad_60[0x4];
    f32 value_64;
} ShipSteerBarrierDispatchState;

typedef struct ShipSteerBarrierDispatchFlags {
    unsigned char pad_00[0x24];
    u16 flags;
} ShipSteerBarrierDispatchFlags;

typedef struct FieldShipClimbRateEasedValue {
    unsigned char pad_00[4];
    f32 value_04;
} FieldShipClimbRateEasedValue;

typedef struct FieldShipClimbRateEasedEntry {
    u32 unused_00;
    u32 flags_04;
} FieldShipClimbRateEasedEntry;

typedef struct ShipVerticalSpeedStepState {
    char pad0[0x44];
    u32 field_44;
    char pad48[0x18];
    f32 field_60;
} ShipVerticalSpeedStepState;

typedef struct ShipVerticalSpeedStepInput {
    char pad0[0x8];
    f32 field_08;
    char pad0C[0x4];
    f32 field_10;
} ShipVerticalSpeedStepInput;

typedef struct ShipReverseSpeedStepState {
    char pad_000[0x44];
    u32 field_044;
    char pad_048[0x24];
    u32 field_06C;
    char pad_070[0xF4];
    f32 field_164;
} ShipReverseSpeedStepState;

typedef struct ShipReverseSpeedStepInput {
    char pad_000[0x8];
    f32 field_008;
    f32 field_00C;
    f32 field_010;
} ShipReverseSpeedStepInput;

typedef struct ShipForwardSpeedStepState {
    unsigned char pad_000[0x44];
    s32 angle_044;
    s32 timer_048;
    unsigned char pad_04C[0x20];
    s32 angle_06C;
    unsigned char pad_070[0xF4];
    f32 value_164;
} ShipForwardSpeedStepState;

typedef struct ShipForwardSpeedStepPacket {
    unsigned char pad_000[0x08];
    f32 limit_008;
    f32 delta_00C;
    f32 angle_010;
    f32 value_014;
} ShipForwardSpeedStepPacket;

typedef struct FieldShipSteeringStepSteering {
    s16 mode_00;
    u8 pad_02[0x0A];
    f32 turn_0C;
    f32 climb_10;
    f32 value_14;
} FieldShipSteeringStepSteering;

typedef struct FieldShipSteeringStepShip {
    u8 pad_000[0x38];
    Vec3f position_38;
    s32 angle_44;
    s32 heading_48;
    u8 pad_04C[0x20];
    s32 bank_6C;
    u8 pad_070[0x148];
    GuestPtr collision_1B8;
    u8 pad_1BC[0xA0];
    GuestPtr steering_25C;
} FieldShipSteeringStepShip;

typedef struct PlayerGroundAgainstCollisionResource {
    u8 pad_000[0x24];
    u16 flags;
    u8 pad_026[0x0A];
    u16 status;
} PlayerGroundAgainstCollisionResource;

typedef struct PlayerGroundAgainstCollisionState {
    u8 pad_000[0x38];
    f32 field_038;
    f32 field_03C;
    f32 field_040;
    u8 pad_044[0x120];
    f32 field_164;
    u8 pad_168[0x50];
    GuestPtr resource_1B8;
    u8 pad_1BC[0xA0];
    GuestPtr vector_25C;
} PlayerGroundAgainstCollisionState;

typedef struct FieldShipWindSoundEntry {
    f32 value_00;
    s32 field_04;
    s16 sound_08;
    s16 variant_0A;
    s32 field_0C;
    GuestPtr objects_10;
    u32 objects_14[3];
} FieldShipWindSoundEntry;

typedef struct FieldShipWindSoundOwner {
    u8 pad_00[0x18];
    s16 period_18;
} FieldShipWindSoundOwner;

typedef struct FieldShipWindSoundSound {
    s16 active_00;
    u8 pad_02[2];
    f32 volume_04;
    u8 pad_08[0x28 - 0x08];
    FieldShipWindSoundOwner *owner_20;
    s16 *counter_24;
    s32 timer_28;
    u8 pad_3C[0x04];
} FieldShipWindSoundSound;

typedef struct FieldShipWindSoundState {
    u8 pad_000[0x38];
    Vec3f position_38;
    u8 pad_044[0x5C - 0x44];
    Vec3f motion_5C;
    u8 pad_068[0x104 - 0x68];
    Vec3f previous_104;
    u8 pad_110[0x164 - 0x110];
    f32 speed_164;
    u8 pad_168[0x248 - 0x168];
    u32 handle_248;
} FieldShipWindSoundState;

typedef struct FieldShipWindSoundRoute {
    u8 pad_00[6];
    s8 index_06;
} FieldShipWindSoundRoute;

typedef struct ActorEntryTableDrawElementResource {
    char pad_00[0x4];
    u32 count;
} ActorEntryTableDrawElementResource;

typedef struct ActorEntryTableDrawElement {
    s16 active;
    s16 type;
    f32 value_04;
    void *value_08;
    void *value_0C;
    u32 resource_10;
    u32 value_14;
    f32 value_18;
    f32 value_1C;
    void *value_20;
    void *value_24;
    char pad_28[0x4];
} ActorEntryTableDrawElement;

typedef struct ActorEntryTableDrawData {
    s16 mode;
    s16 count;
    char pad_04[0x14];
    ActorEntryTableDrawElement elements[1];
} ActorEntryTableDrawData;

typedef struct ActorEntryTableUpdateElement {
    s16 field_00;
    s16 field_02;
    char pad_04[0x4];
    void *field_08;
    u8 *field_0C;
    char pad_10[0x8];
    f32 field_18;
    f32 field_1C;
    void *field_20;
    void *field_24;
    char pad_28[0x4];
} ActorEntryTableUpdateElement;

typedef struct ActorEntryTableUpdateData {
    s16 field_00;
    s16 field_02;
    char pad_04[0x4];
    f32 field_08;
    f32 field_0C;
    f32 field_10;
    f32 field_14;
    ActorEntryTableUpdateElement elements[1];
} ActorEntryTableUpdateData;

typedef struct ActorEntryTableUpdateObj {
    char pad_000[0x4C];
    s32 field_04C;
    char pad_050[0x10C];
    f32 field_15C;
    char pad_160[0x4];
    f32 field_164;
    char pad_168[0xF4];
    GuestPtr field_25C;
} ActorEntryTableUpdateObj;

typedef struct RouteCallbackCopyHeadingActor {
    unsigned char pad_000[0xC0];
    int angle_0C0;
} RouteCallbackCopyHeadingActor;

typedef struct FieldShipMotionInitData {
    u16 field_00;
    char pad_02[0x6];
    f32 field_08;
    f32 field_0C;
    f32 field_10;
    f32 field_14;
} FieldShipMotionInitData;

typedef struct FieldShipMotionInitObj {
    char pad_000[0x38];
    f32 field_038;
    f32 field_03C;
    f32 field_040;
    char pad_044[0x4];
    u32 field_048;
    char pad_04C[0x14];
    f32 field_060;
    char pad_064[0x8];
    u32 field_06C;
    char pad_070[0x48];
    f32 field_0B8;
    char pad_0BC[0x4];
    u32 field_0C0;
    char pad_0C4[0x40];
    f32 field_104;
    f32 field_108;
    f32 field_10C;
    char pad_110[0x54];
    f32 field_164;
    char pad_168[0x4];
    u16 field_16C;
    char pad_16E[0xEE];
    unsigned int field_25C /* guest address: FieldShipMotionInitData * */;
} FieldShipMotionInitObj;

typedef struct ActorEntryTableReleaseEntry {
    char pad_00[0x8];
    void *model_08;
    char pad_0C[0x14];
    void *heap_20;
    void *resource_24;
    char pad_28[0x4];
} ActorEntryTableReleaseEntry;

typedef struct ActorEntryTableReleaseObj {
    char pad_000[0x1AC];
    u32 field_1AC;
    u32 field_1B0;
    char pad_1B4[0x64];
    s32 count_218;
    char pad_21C[0x40];
    unsigned int entries_25C /* guest address: void * */;
} ActorEntryTableReleaseObj;

typedef struct ActorEntryTableBuildOwner {
    u8 pad_000[0x1C8];
    unsigned int backref_1C8 /* guest address: ActorEntryTableBuildBackref * */;
    u8 pad_1CC[0x4C];
    s32 count_218;
    u8 pad_21C[0x40];
    unsigned int entries_25C /* guest address: void * */;
} ActorEntryTableBuildOwner;

typedef struct ActorEntryTableBuildBackref {
    u8 pad_00[0x10];
    unsigned int types_10 /* guest address: ActorEntryTableBuildTypeList * */;
    unsigned int list_14 /* guest address: void * */;
    u8 pad_18[0x4];
    unsigned int values_1C /* guest address: ActorEntryTableBuildValueList * */;
} ActorEntryTableBuildBackref;

typedef struct ActorEntryTableBuildTypeList {
    s32 count_00;
    u8 pad_04[0x20];
    s32 types_24[1];
} ActorEntryTableBuildTypeList;

typedef struct ActorEntryTableBuildValueList {
    s32 count_00;
    s32 values_04[1];
} ActorEntryTableBuildValueList;

typedef struct ActorEntryTableBuildEntry {
    s16 state_00;
    s16 type_02;
    float field_04;
    void *handle_08;
    void *resource_0C;
    s32 value_10;
    s32 value_14;
    float field_18;
    float field_1C;
    void *field_20;
    void *field_24;
    u8 pad_28[0x4];
} ActorEntryTableBuildEntry;

typedef struct ActorEntryTableBuildHeader {
    s16 field_00;
    s16 count_02;
    s32 mode_04;
    float field_08;
    float field_0C;
    float field_10;
    float field_14;
    ActorEntryTableBuildEntry entries_18[1];
} ActorEntryTableBuildHeader;

typedef struct ActorEntryTableBuildPoint {
    s16 x;
    s16 y;
} ActorEntryTableBuildPoint;

typedef struct FieldShipRouteUpdateTask {
    u8 pad_00[0x24];
    FieldActor *route_24;
} FieldShipRouteUpdateTask;

typedef struct FieldShipRouteUpdateMenuState {
    s32 field_00;
    s32 field_04;
    u8 pad_08[0xC];
} FieldShipRouteUpdateMenuState;

typedef struct PlayerShipScriptedStepRoute {
    u8 pad_000[0x38];
    f32 field_038;
    f32 field_03C;
    f32 field_040;
    s32 field_044;
    s32 field_048;
    s32 field_04C;
    u8 pad_050[0x10];
    f32 field_060;
    u8 pad_064[0x08];
    u32 field_06C;
    u8 pad_070[0x94];
    f32 field_104;
    f32 field_108;
    f32 field_10C;
    u8 pad_110[0x54];
    f32 field_164;
} PlayerShipScriptedStepRoute;

typedef struct PlayerShipScriptedStepTask {
    u8 pad_00[0x24];
    PlayerShipScriptedStepRoute *route_24;
} PlayerShipScriptedStepTask;

typedef struct FieldShipActorSetupRender {
    u8 pad_00[0x8];
    u32 field_08;
    u8 pad_0C[4];
    u16 field_10;
    u16 field_12;
    u8 pad_14[4];
    GuestPtr position_18;
    u8 pad_1C[4];
    GuestPtr angles_20;
} FieldShipActorSetupRender;

typedef struct FieldShipActorSetupModel {
    u8 pad_00[4];
    u32 field_04;
} FieldShipActorSetupModel;

typedef struct FieldShipActorSetupRoute {
    u8 pad_000[0xC];
    f32 field_00C;
    f32 field_010;
    u8 pad_014[0x18];
    s32 field_02C;
    u8 pad_030[8];
    f32 x_038;
    f32 y_03C;
    f32 z_040;
    u32 field_044;
    u32 field_048;
    u32 field_04C;
    u8 pad_050[0xC];
    f32 field_05C;
    f32 field_060;
    f32 field_064;
    s32 field_068;
    s32 field_06C;
    s32 field_070;
    u8 pad_074[0x40];
    f32 field_0B4;
    f32 field_0B8;
    f32 field_0BC;
    s32 field_0C0;
    s32 field_0C4;
    s32 field_0C8;
    u8 pad_0CC[0x38];
    f32 field_104;
    f32 field_108;
    f32 field_10C;
    u8 pad_110[0x54];
    f32 field_164;
    u16 field_168;
    u8 pad_16A[0x4E];
    GuestPtr field_1B8;
    u8 pad_1BC[4];
    GuestPtr render_1C0;
    GuestPtr field_1C4;
    GuestPtr model_1C8;
    u8 pad_1CC[0x7C];
    u32 field_248;
    u8 pad_24C[0x10];
    GuestPtr player_model_25C;
} FieldShipActorSetupRoute;

typedef struct FieldShipActorSetupTask {
    u8 pad_00[0x24];
    FieldShipActorSetupRoute *route_24;
} FieldShipActorSetupTask;

typedef struct FieldShipActorSetupShip {
    f32 value_00;
    s32 field_04;
    u32 flags_08;
    s32 field_0C;
    GuestPtr names_10[4];
} FieldShipActorSetupShip;

typedef struct FieldShipActorSetupSight {
    u8 pad_00[0x8];
    s32 field_08;
} FieldShipActorSetupSight;

typedef struct PlayerShipTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[6];
    f32 field_20;
    FieldActor *route_24;
} PlayerShipTaskTask;

typedef struct PlayerShipTaskFlags {
    u8 pad_00[0x88];
    u32 flags_88;
} PlayerShipTaskFlags;

_Static_assert(sizeof(FieldShipBridgeScriptStartEntry) == 0x20, "a ship record is 0x20 bytes (config/data_layouts.json)");
_Static_assert(sizeof(Entry) == 0x20, "a ship record is 0x20 bytes (config/data_layouts.json)");
_Static_assert(__builtin_offsetof(FieldShipSteeringStepShip, position_38) == 0x38, "position at retail +0x38");
_Static_assert(__builtin_offsetof(FieldShipSteeringStepShip, bank_6C) == 0x6C, "angle at retail +0x6C");
_Static_assert(__builtin_offsetof(FieldShipSteeringStepShip, collision_1B8) == 0x1B8, "collision slot at retail +0x1B8");
_Static_assert(__builtin_offsetof(FieldShipSteeringStepShip, steering_25C) == 0x25C, "steering slot at retail +0x25C");
_Static_assert(sizeof(FieldShipSteeringStepShip) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(PlayerGroundAgainstCollisionState, field_164) == 0x164, "actor +0x164 keeps its retail offset");
_Static_assert(__builtin_offsetof(PlayerGroundAgainstCollisionState, resource_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(PlayerGroundAgainstCollisionState, vector_25C) == 0x25C, "actor +0x25C slot is retail +0x25C");
_Static_assert(sizeof(PlayerGroundAgainstCollisionState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(FieldShipWindSoundEntry) == 0x20, "a ship record is 0x20 bytes (config/data_layouts.json)");
_Static_assert(__builtin_offsetof(FieldShipWindSoundSound, owner_20) == 0x28, "the entry's resource is host +0x28 (actor_entry_table_build)");
_Static_assert(__builtin_offsetof(FieldShipWindSoundSound, timer_28) == 0x38, "the entry's timer is host +0x38 (actor_entry_table_build)");
_Static_assert(sizeof(FieldShipWindSoundSound) == 0x40, "entries keep actor_entry_table_build's host view");
_Static_assert(__builtin_offsetof(FieldShipWindSoundState, speed_164) == 0x164, "actor +0x164 keeps its retail offset");
_Static_assert(__builtin_offsetof(FieldShipWindSoundState, handle_248) == 0x248, "actor +0x248 keeps its retail offset");
_Static_assert(sizeof(FieldShipWindSoundState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(ActorEntryTableDrawElement) == 0x40, "entries keep actor_entry_table_build's host view");
_Static_assert(sizeof(ActorEntryTableUpdateElement) == 0x40, "entries keep actor_entry_table_build's host view");
_Static_assert(__builtin_offsetof(ActorEntryTableUpdateObj, field_164) == 0x164, "actor +0x164 keeps its retail offset");
_Static_assert(__builtin_offsetof(ActorEntryTableUpdateObj, field_25C) == 0x25C, "actor entry table slot is retail +0x25C");
_Static_assert(sizeof(ActorEntryTableUpdateObj) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(RouteCallbackCopyHeadingActor) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(FieldShipActorSetupRender, field_08) == 0x08, "render object +0x08 is a u32 (collision_list_new_box)");
_Static_assert(__builtin_offsetof(FieldShipActorSetupRender, angles_20) == 0x20, "the volume list header keeps its retail offsets (collision_list_new_box)");
_Static_assert(__builtin_offsetof(FieldShipActorSetupModel, field_04) == 0x04, "record key is retail +0x04");
_Static_assert(__builtin_offsetof(FieldShipActorSetupRoute, field_168) == 0x168, "actor +0x168 keeps its retail offset");
_Static_assert(__builtin_offsetof(FieldShipActorSetupRoute, field_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(FieldShipActorSetupRoute, render_1C0) == 0x1C0, "actor render slot is retail +0x1C0");
_Static_assert(__builtin_offsetof(FieldShipActorSetupRoute, field_1C4) == 0x1C4, "actor selection slot is retail +0x1C4");
_Static_assert(__builtin_offsetof(FieldShipActorSetupRoute, model_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(FieldShipActorSetupRoute, field_248) == 0x248, "actor sound handle is retail +0x248");
_Static_assert(__builtin_offsetof(FieldShipActorSetupRoute, player_model_25C) == 0x25C, "actor entry table slot is retail +0x25C");
_Static_assert(sizeof(FieldShipActorSetupRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(FieldShipActorSetupTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(sizeof(FieldShipActorSetupShip) == 0x20, "a ship record is 0x20 bytes (config/data_layouts.json)");
_Static_assert(__builtin_offsetof(PlayerShipTaskTask, state_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(PlayerShipTaskTask, field_20) == 0x20, "task priority is +0x20 (task.h)");
_Static_assert(__builtin_offsetof(PlayerShipTaskTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");

extern char lbl_802B14D8[];
extern char lbl_802B14E4[];
extern char lbl_802B14F0[];
extern char lbl_802B14FC[];
extern char lbl_802B1508[];
extern char lbl_802B1514[];
extern char lbl_802B1520[];
extern const Vec3f field_ship_steering_base;
extern char actor_entry_table_build_message[];
extern char field_ship_actor_setup_message1[];
extern char field_ship_actor_setup_message2[];
extern f32 ship_push_velocity[3];
extern f32 ship_collision_offset[3];
extern FieldShipBridgeScriptStartEntry bridge_ship_records[];
extern Vec3f ship_barrier_normal;
extern f32 world_map_warp_position[3];
extern u8 player_floor_probe_offsets[];
extern u32 floor_mesh_id_pair[];
extern FieldPersistentState field_persistent_state;
extern u8 field_script_state[];
extern s8 script_byte_variables[];
extern u32 event_flag_bits[];
extern u8 party_route[];
extern f32 ship_ground_height;
extern int ship_push_fed;
extern f32 ship_barrier_distance;
extern s32 worldmap_camera_view;
extern s32 player_ship_placed;
extern s32 world_map_warp_pending;
extern s32 player_control_locked;
extern s32 player_script_held;
extern s16 ship_slide_surface_flags;
extern u16 floor_encounter_zone;
extern f32 encounter_move_amount;
extern s32 player_input_diverted;
extern s32 player_is_ship;
extern FieldActor *player_actor;
extern PlayerShipTaskTask *player_task;
extern char uv_manager;
extern u32 route_fog_draw_unlit;
extern s32 active_pad_index;

extern double __fabs(double value);
extern u32 angle_ease_toward(s32 target, u32 current, f32 step);
extern s32 angle_difference_wrapped(s32 value, s32 offset);
extern void camera_task_request_shutdown(void);
extern void field_camera_task_create(void);
extern void *field_record_model_textures(void **out, ActorEntryTableBuildBackref *backref, s32 index);
extern s32 field_mode11_not_two(void);
extern s32 encounter_scene_task_start(s32 value);
/* skies: --save-anywhere's L + R + Z (src/features/saves/save_anywhere.c, decision 0017). */
extern int skies_save_anywhere_combo(void);
extern int skies_save_anywhere_take_request(void); /* the second screen's Save button (fork) */
extern void selection_screen_dispatch(int value);
extern void warp_request_stage(void *route_name);
extern void route_task_release(PlayerShipTaskTask *task);
extern s32 field_ship_may_hold(FieldActor *route);
extern s32 collision_push_floor_open(s32, Vec3f *, f32, CollisionState *);
extern s32 collision_push_scan(Vec3f *, Vec3f *, Vec3f *, CollisionState *);
extern s32 collision_push_scan_swapped(Vec3f *, Vec3f *, Vec3f *, CollisionState *);
extern void field_ship_push_axes(Vec3f *position, FieldActor *route);
extern void field_ship_settle_position(FieldActor *route, Vec3f *current, Vec3f *target);
extern void field_ship_push_out_volumes(FieldActor *route);
extern s32 player_scan_touch_volumes(FieldActor *route);
extern void player_apply_route_command(FieldActor *route);
extern s32 script_actor_step(FieldActor *route);
extern void script_handler_install(FieldShipActorSetupRoute *route, s32 kind, void *callback);
extern void actor_script_state_free(FieldActor *route);
extern void actor_script_state_create(FieldShipActorSetupTask *task);
extern void sailing_panels_close_all(void);
extern void sailing_panels_create_for_ship(s8 value);
extern void altitude_panel_snap_spring(f32 first, f32 second);
extern void altitude_panel_set_target(f32 value);
extern void altitude_panel_set_step_kind(s32 value);
extern void altitude_panel_set_done(s32 value);
extern void camera_angle_panel_set_second_channel(u32 first, u32 second);
extern void camera_angle_panel_set_first_channel(s32 first, s32 second);
extern void camera_angle_panel_set_second_target(u32 value);
extern void camera_angle_panel_set_first_target(u32 value);
extern void camera_angle_panel_set_step_kind(s32 value);
extern void camera_angle_panel_set_done(s32 value);
extern void world_map_reveal_cells_under_ship(Vec3f *position);
extern f32 controller_stick_magnitude(s32 index, s32 dead_zone);
extern s32 controller_stick_angle(s32 index, s32 dead_zone);
extern void debug_print_compiled_out(char *format, ...);
extern void matrix_transform_point(Vec3f *, Vec3f *, s32);
extern void rotation_length_vector(Vec3f *output, const s32 rotation[3], f32 angle);
extern s32 angle_yaw_of_xz(f32 x, f32 z);
extern void texture_slot_free_allocation(void *resource);
extern void *texture_slot_allocate_placeholder(void);
extern void texture_slot_release(void *heap, void *resource);
extern void *texture_slot_acquire(void *manager, void *key, void *resource, void *other, ActorEntryTableBuildPoint *point);
extern void words_copy_block(void *destination, const void *source, s32 size);
extern void arena_free_list0_clone(void *resource);
extern void *arena_allocate_tracked(s32 size);
extern void route_object_draw_with_textures(FieldActor *object);
extern void route_object_draw_scroll_slot(FieldActor *object);
extern void route_object_draw_plain_wrapped(FieldActor *object);
extern void route_object_draw_deferred_fog(FieldActor *object);
extern void hierarchy_level_set_rotation_y(u8 *hierarchy, s32 level, s32 angle);
extern void hierarchy_level_set_rotation_x(u8 *hierarchy, s32 level, s32 angle);
extern void hierarchy_level_mask_flags(void *hierarchy, s32 level, s32 and_mask, s32 or_mask);
extern void script_set_variable15(int value);
extern u32 sound_handle_is_playing(u32 handle);
extern void sound_request_stop_by_id(u32 handle);
extern void *sound_effect_play(s32 priority, s8 index, s8 variant);
extern int ship_stats_active_selectors(void *output);
extern int ship_stats_maximum_hp(void *loadout, void *selectors);
extern FieldShipActorSetupRender *collision_list_new_box(const void *vertices);
extern void collision_list_update_world(FieldShipActorSetupRender *render);
extern s32 collision_lists_touch(void *left, void *candidate);
extern s32 ground_floor_position(Vec3f *, CollisionState *);
extern void *ground_floor_named_mesh( Vec3f *vector, PlayerGroundAgainstCollisionResource *resource, s32 limit, u16 value );
extern void *ground_probe_state_new(u32 first, u32 second, s32 kind);
extern void texture_cache_release_list(void *model, s32 value);
extern void texture_cache_register_list(void *model);
extern int game_rand(void);
extern f32 geometry_point_line_distance(Vec3f *, Line3 *, Vec3f *);
extern f32 angle_cosine_16bit(s32);
extern f32 angle_sine_16bit(s32);
extern f32 math_signed_sqrt(double);
extern f32 vector_normalise(Vec3f *);

void field_ship_bridge_script_start(void);
int field_ship_has_bridge_script(void);
f32 ship_barrier_height_offset(Vec3f *position, ShipBarrierHeightOffsetCandidate *candidate);
s32 ship_steer_off_barrier(Vec3f *position, MotionState *motion, CollisionState *source_state);
s32 ship_steer_off_barrier_near(Vec3f *position, MotionState *motion, CollisionState *source_state);
void ship_steer_barrier_dispatch(ShipSteerBarrierDispatchOutput *output, ShipSteerBarrierDispatchInput *input, ShipSteerBarrierDispatchState *state, ShipSteerBarrierDispatchFlags *flags);
void field_ship_climb_rate_eased(FieldShipClimbRateEasedValue *value, FieldShipClimbRateEasedValue *amount);
void push_vector_add_capped(Vec3f *out, const Vec3f *add, f32 magnitude);
void ship_push_add(void* object, float magnitude);
void player_ship_route_place(Vec3f *vector, u32 *value);
s32 player_collision_list_touches(void *collision_list);
f32 ship_vertical_speed_step(Vec3f *out, ShipVerticalSpeedStepState *state, f32 step_scale, ShipVerticalSpeedStepInput *input);
f32 ship_reverse_speed_step(Vec3f *output, ShipReverseSpeedStepState *state, f32 step_scale, ShipReverseSpeedStepInput *input);
f32 ship_forward_speed_step(Vec3f *output, ShipForwardSpeedStepState *state, ShipForwardSpeedStepPacket *packet, f32 rate);
void field_ship_steering_step(void *object);
void *player_ground_against_collision(PlayerGroundAgainstCollisionState *state);
void field_ship_wind_sound(FieldShipWindSoundState *state, FieldShipWindSoundSound *sound);
void actor_entry_table_draw(FieldActor *object);
void actor_entry_table_update(ActorEntryTableUpdateObj *obj);
void *route_callback_copy_heading(SkiesTask *task, RouteCallbackCopyHeadingActor *source);
int field_ship_motion_init(FieldShipMotionInitObj *obj);
void field_ship_motion_step_sway(FieldShipMotionInitObj *obj);
void actor_entry_table_release(ActorEntryTableReleaseObj *obj);
void actor_entry_table_build(ActorEntryTableBuildOwner *owner);
void field_ship_route_update(FieldShipRouteUpdateTask *task);
void player_ship_scripted_step(PlayerShipScriptedStepTask *task);
s32 field_ship_actor_setup(FieldShipActorSetupTask *task);
void player_ship_task(PlayerShipTaskTask *task);

/* --- 0x800CE2B4: start the ship's bridge script (To Bridge) --- */

/*
 * Override for src/matching/fn_800CE2B4.c (start the ship's bridge script for the
 * current slot), from the shared-state transform's output: the ship records
 * bridge_ship_records keep their retail 0x20-byte layout (config/data_layouts.json), so the
 * four route names (+0x10) are guest addresses (guest.h), read through HOST(); the
 * decomp's `void *[4]` made the records 0x30 host bytes.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * With a second route name, picks the script: 3 on routes 0x7A a, 0x7D a/b/d and 0x7F
 * a/b; 2 when the crew's ratio is at most lbl_803492F8; else 0 or 1 at random when
 * ship_stats_active_selectors reports 10 or more, 0 otherwise. Copies the ship's position and heading
 * into the field state (+0x1774..+0x1780), starts the script (warp_request_stage) and the
 * fade (script_set_variable15, selection_screen_dispatch).
 */

/*
 * field_ship_bridge_script_start: starts the ship's bridge script (the world map's To Bridge choice).
 *
 * Game: choosing To Bridge in the world map's Z menu (worldmap_ship_menu_task, choice 1) runs the
 *   bridge scene of the current ship.
 * In: none; the ship record bridge_ship_records[script_byte_variables[6]] (route names at +0x10), the route
 *   id, the crew ratio and ship_stats_active_selectors.
 * Out: nothing.
 * Side effects: copies the ship's position and heading into the field state
 *   (+0x1774..+0x1780), starts script 0..3 (warp_request_stage) and the fade (script_set_variable15,
 *   selection_screen_dispatch).
 * Confirmed: read from code; became an override when bridge_ship_records went to retail layout
 *   (PR #46; the development notes). Not recorded as seen in a run.
 */
void field_ship_bridge_script_start(void)
{
    /* skies: 0x16, not retail's 0x14: ship_stats_active_selectors always fills 22 bytes, and retail
     * wrote the last two into its frame's padding (porting rules has it for field_menu_ship_max_hp). */
    u8 local[0x16];
    FieldShipBridgeScriptStartEntry *entry = &bridge_ship_records[(s8)((u8 *)&script_byte_variables)[6]];
    int kind = 0;
    int result;
    int count;
    int route;
    int total;
    f32 ratio;
    f32 denominator;

    if (entry->objects_10[1] != 0) {
        route = *(int *)(party_route + 4);
        if ((route == 0x7A && (int)party_route[8] == 0x61) ||
            (route == 0x7D && ((s8)party_route[8] == 0x61 ||
                               (s8)party_route[8] == 0x62 ||
                               (s8)party_route[8] == 0x64)) ||
            (route == 0x7F && ((s8)party_route[8] == 0x61 ||
                               (s8)party_route[8] == 0x62))) {
            kind = 3;
        } else {
            result = ship_stats_active_selectors(local);
            count = ship_stats_maximum_hp(((u8 *)&game_progress) + 0x1568, local);
            total = *(int *)(((u8 *)&game_progress) + 0x157C);
            if (count > 0) {
                ratio = (f32)total / (f32)count;
            } else {
                ratio = 1.0f;
            }
            if (0.3f >= ratio) {
                kind = 2;
            } else if (result >= 10) {
                if (game_rand() & 1) {
                    kind = 0;
                } else {
                    kind = 1;
                }
            } else {
                kind = 0;
            }
        }
    }

    *(f32 *)(field_script_state + 0x1774) = player_actor->position.x;
    *(f32 *)(field_script_state + 0x1778) = player_actor->position.y;
    *(f32 *)(field_script_state + 0x177C) = player_actor->position.z;
    *(f32 *)(field_script_state + 0x1780) = 0.005493164f * (f32)(int)(player_actor->angle_u32 & 0xFFFF);
    warp_request_stage(HOST(entry->objects_10[kind]));
    script_set_variable15(30000);
    selection_screen_dispatch(3);
}

/* --- 0x800CE4B4: does the ship have a bridge script --- */

/*
 * Departure from the decomp: the ship records bridge_ship_records keep their retail 0x20-byte layout
 * (config/data_layouts.json), so the first route name (+0x10) is a guest address
 * (guest.h); the decomp's `void *` there made the records 0x28 host bytes.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Returns 1 when the record of slot script_byte_variables[6] has a first route name; ship_menu_reset_for_mode
 * reports "NoBridge" on 0. The slot is not bounds-checked.
 */

/*
 * field_ship_has_bridge_script: tells whether the current ship has a bridge script.
 *
 * Game: whether the world map's To Bridge choice has a bridge to go to.
 * In: none; the ship record bridge_ship_records[script_byte_variables[6]] (first route name at +0x10).
 * Out: 1 when the record has a first route name, else 0 (ship_menu_reset_for_mode then reports
 *   "NoBridge").
 * Side effects: none.
 * Confirmed: read from code; its `void *` view of this record is what gave bridge_ship_records a
 *   40-byte host layout and hid Little Jack (PR #46; the development notes).
 */
int field_ship_has_bridge_script(void) {
    signed char index = ((unsigned char *)&script_byte_variables)[6];
    int value = (int)((Entry *)&bridge_ship_records)[index].value;
    int negative = -value;
    return ((unsigned int)(value | negative)) >> 31;
}

/* --- 0x800CE4E8: height answer of a barrier for the ship --- */

/*
 * ship_barrier_height_offset: height answer of a barrier for the ship.
 *
 * Game: from the barrier's kind and flags and the current ship class's entry (bridge_ship_records) picks
 *   the vertical result for the position; 0 for a barrier without flag 0x8000.
 * In: position, the barrier record.
 * Out: the value.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
f32 ship_barrier_height_offset(Vec3f *position,
                ShipBarrierHeightOffsetCandidate *candidate)
{
    ShipBarrierHeightOffsetEntry *entry;
    u16 flags;
    s32 type;
    f32 result;

    result = 0.0f;
    flags = candidate->flags_24;
    entry = &((ShipBarrierHeightOffsetEntry *)&bridge_ship_records)[script_byte_variables[6]];
    if ((flags & 0x8000) == 0) {
        return result;
    }

    type = (flags >> 8) & 0x7F;
    switch (type) {
    case 0:
    case 1:
    case 30:
        goto type_01;
    case 2:
    case 3:
        goto type_23;
    case 4:
    case 5:
        goto type_45;
    case 6:
    case 7:
        goto type_67;
    default:
        goto type_zero;
    }

type_01:
    if ((entry->flags_04 & 1) == 0) {
        return 2.0f * entry->value_00;
    }
    if (150.0f >= position->y) {
        return 0.5f * entry->value_00;
    }
    return result;
type_23:
    if ((entry->flags_04 & 2) == 0) {
        return 2.0f * entry->value_00;
    }
    if (150.0f >= position->y) {
        return 2.0f * entry->value_00;
    }
    return result;
type_45:
    if ((entry->flags_04 & 4) == 0) {
        return 2.0f * entry->value_00;
    }
    if (!(150.0f >= position->y)) {
        return result;
    }
    if (!(-150.0f <= position->y)) {
        return result;
    }
    return 0.5f * entry->value_00;
type_67:
    if ((entry->flags_04 & 8) == 0) {
        return 2.0f * entry->value_00;
    }
    if (!(150.0f >= position->y)) {
        return result;
    }
    if (!(-150.0f <= position->y)) {
        return result;
    }
    return 0.5f * entry->value_00;
type_zero:
    return result;
}

/* --- 0x800CE67C: push the ship away from a barrier ahead --- */

/*
 * ship_steer_off_barrier: push the ship away from a barrier ahead.
 *
 * Game: queries the collision ahead of the ship and turns the push velocity (+0x5C, +0x64) away
 *   from the nearest boundary.
 * In: position, the ship, the floor record.
 * Out: nonzero when it pushed.
 * Side effects: writes the push velocity.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
s32 ship_steer_off_barrier(Vec3f *position, MotionState *motion, CollisionState *source_state) {
    CollisionState state;
    Vec3f hits[3];
    CollisionCore current_core;
    CollisionCore previous_core;
    Vec3f initial_hits[2];
    CollisionCore initial_core;
    Line3 line;
    Line3 best_line;
    Vec3f upper;
    Vec3f lower;
    Vec3f closest;
    s32 initial_active[2];
    s32 previous_active;
    s32 current_active;
    s32 old_active;
    Vec3f *hit_result;
    s32 found = 0;
    s32 angle;
    s32 count;
    f32 best_distance;
    f32 normal_x;
    f32 normal_z;
    f32 offset_x;
    f32 offset_z;
    state.segment.first = source_state->segment.first;
    state.segment.second = source_state->segment.second;
    state.pool_selector_28 = source_state->pool_selector_28;
    state.pool_index_2c = source_state->pool_index_2c;
    state.resource_index_2e = source_state->resource_index_2e;
    state.flags_30 = source_state->flags_30;
    lower.x = upper.x = position->x;
    lower.y = upper.y = position->y;
    lower.z = position->z - 1.0f;
    upper.z = 30.0f + position->z;
    if ((initial_active[0] = collision_push_scan(&initial_hits[0], &lower, &upper, &state)) != 0) {
        initial_core = state.segment;
        hits[1].x = initial_hits[0].x;
        hits[1].z = initial_hits[0].z;
    }
    previous_active = initial_active[0];
    upper.x = angle_sine_16bit(0x2000);
    lower.x = position->x - upper.x;
    upper.x = position->x + 30.0f * upper.x;
    upper.z = angle_cosine_16bit(0x2000);
    lower.z = position->z - upper.z;
    upper.z = position->z + 30.0f * upper.z;
    if ((initial_active[1] = collision_push_scan(&initial_hits[1], &lower, &upper, &state)) != 0) {
        current_core = state.segment;
        hits[2].x = initial_hits[1].x;
        hits[2].z = initial_hits[1].z;
    }
    current_active = initial_active[1];
    hit_result = &hits[2];
    angle = 0x2000;
    count = 8;
    do {
        old_active = previous_active;
        if (previous_active != 0) {
            hits[0].x = hits[1].x;
            hits[0].z = hits[1].z;
        }
        previous_active = current_active;
        if (current_active != 0) {
            hits[1].x = hit_result->x;
            hits[1].z = hit_result->z;
            previous_core = current_core;
        }
        if (count >= 2) {
            angle += 0x2000;
            upper.x = angle_sine_16bit(angle);
            lower.x = position->x - upper.x;
            upper.x = position->x + 30.0f * upper.x;
            upper.z = angle_cosine_16bit(angle);
            lower.z = position->z - upper.z;
            upper.z = position->z + 30.0f * upper.z;
            current_active = collision_push_scan(hit_result, &lower, &upper, &state);
            if (current_active != 0) {
                current_core = state.segment;
            }
        } else {
            s32 initial_index = 2 - count;
            current_active = initial_active[initial_index];
            if (current_active != 0) {
                hit_result->x = initial_hits[initial_index].x;
                hit_result->z = initial_hits[initial_index].z;
                current_core.first = initial_core.first;
                current_core.second = initial_core.second;
            }
        }
        if (previous_active != 0) {
            f32 distance;
            if (current_active != 0) {
                line.start.x = hits[1].x;
                line.start.z = hits[1].z;
                line.start.y = position->y;
                line.delta.x = hit_result->x - hits[1].x;
                line.delta.y = 0.0f;
                line.delta.z = hit_result->z - hits[1].z;
                distance = line.delta.x * line.delta.x + line.delta.z * line.delta.z;
                if (0.010000001f > distance) {
                    line.start.x = previous_core.first.x;
                    line.start.z = previous_core.first.z;
                    line.start.y = position->y;
                    line.delta.x = previous_core.second.x - previous_core.first.x;
                    line.delta.y = 0.0f;
                    line.delta.z = previous_core.second.z - previous_core.first.z;
                }
                distance = geometry_point_line_distance(position, &line, &closest);
                if (found == 0) {
                    found = 1;
                    best_distance = distance;
                    best_line = line;
                    normal_x = closest.x;
                    normal_z = closest.z;
                } else if (best_distance > distance) {
                    best_distance = distance;
                    best_line = line;
                    normal_x = closest.x;
                    normal_z = closest.z;
                }
            } else if (old_active == 0) {
                line.start.x = previous_core.first.x;
                line.start.z = previous_core.first.z;
                line.start.y = position->y;
                line.delta.x = previous_core.second.x - previous_core.first.x;
                line.delta.y = 0.0f;
                line.delta.z = previous_core.second.z - previous_core.first.z;
                distance = geometry_point_line_distance(position, &line, &closest);
                if (found == 0) {
                    found = 1;
                    best_distance = distance;
                    best_line = line;
                    normal_x = closest.x;
                    normal_z = closest.z;
                } else if (best_distance > distance) {
                    best_distance = distance;
                    best_line = line;
                    normal_x = closest.x;
                    normal_z = closest.z;
                }
            }
        }
        count--;
    } while (count > 0);
    if (found != 0) {
        if (0.0f < best_distance) {
            normal_x = (normal_x - position->x) / best_distance;
            normal_z = (normal_z - position->z) / best_distance;
        } else {
            vector_normalise(&best_line.delta);
            matrix_transform_point(&lower, &best_line.delta, 0x4000);
            normal_x = lower.x;
            normal_z = lower.z;
        }
        {
            f32 base_x = position->x;
            f32 base_z;
            offset_x = 20.0f * normal_x;
            offset_z = 20.0f * normal_z;
            lower.x = base_x + offset_x;
            base_z = position->z;
            lower.z = base_z + offset_z;
        }
        initial_active[0] = ground_floor_position(&lower, &state);
        if (collision_push_floor_open(initial_active[0], &lower, position->y, &state) == 0) {
            lower.x = position->x - offset_x;
            lower.y = position->y;
            lower.z = position->z - offset_z;
            initial_active[0] = ground_floor_position(&lower, &state);
            if (collision_push_floor_open(initial_active[0], &lower, position->y, &state) != 0) {
                normal_x = -normal_x;
                normal_z = -normal_z;
            } else {
                normal_x = 0.0f;
                normal_z = normal_x;
            }
        }
        motion->velocity_x_5c += 0.2f * normal_x;
        motion->velocity_z_64 += 0.2f * normal_z;
        {
            f32 maximum = ship_barrier_height_offset(position, source_state);
            if (0.0f < maximum) {
                f32 magnitude = math_signed_sqrt(motion->velocity_x_5c * motion->velocity_x_5c +
                                            motion->velocity_z_64 * motion->velocity_z_64);
                if (maximum < magnitude) {
                    motion->velocity_x_5c = motion->velocity_x_5c * maximum / magnitude;
                    motion->velocity_z_64 = motion->velocity_z_64 * maximum / magnitude;
                }
            }
        }
        ship_barrier_normal.x = normal_x;
        ship_barrier_distance = best_distance;
        ship_barrier_normal.z = normal_z;
    }
    return found;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800CEDDC: push the ship away from a barrier within 20 units --- */

/*
 * ship_steer_off_barrier_near: push the ship away from a barrier within 20 units.
 *
 * Game: the variant of ship_steer_off_barrier that queries with the arguments swapped and ignores boundaries
 *   further than 20.
 * In: position, the ship, the floor record.
 * Out: nonzero when it pushed.
 * Side effects: writes the push velocity.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
s32 ship_steer_off_barrier_near(Vec3f *position, MotionState *motion, CollisionState *source_state) {
    CollisionState state;
    Vec3f hits[3];
    CollisionCore current_core;
    CollisionCore previous_core;
    Vec3f initial_hits[2];
    CollisionCore initial_core;
    Line3 line;
    Line3 best_line;
    Vec3f upper;
    Vec3f lower;
    Vec3f closest;
    s32 initial_active[2];
    s32 previous_active;
    s32 current_active;
    s32 old_active;
    Vec3f *hit_result;
    s32 found = 0;
    s32 angle;
    s32 count;
    f32 best_distance;
    f32 normal_x;
    f32 normal_z;
    f32 offset_x;
    f32 offset_z;
    state.segment.first = source_state->segment.first;
    state.segment.second = source_state->segment.second;
    state.pool_selector_28 = source_state->pool_selector_28;
    state.pool_index_2c = source_state->pool_index_2c;
    state.resource_index_2e = source_state->resource_index_2e;
    state.flags_30 = source_state->flags_30;
    lower.x = upper.x = position->x;
    lower.y = upper.y = position->y;
    lower.z = position->z - 1.0f;
    upper.z = 30.0f + position->z;
    if ((initial_active[0] = collision_push_scan_swapped(&initial_hits[0], &lower, &upper, &state)) != 0) {
        initial_core = state.segment;
        hits[1].x = initial_hits[0].x;
        hits[1].z = initial_hits[0].z;
    }
    previous_active = initial_active[0];
    upper.x = angle_sine_16bit(0x2000);
    lower.x = position->x - upper.x;
    upper.x = position->x + 30.0f * upper.x;
    upper.z = angle_cosine_16bit(0x2000);
    lower.z = position->z - upper.z;
    upper.z = position->z + 30.0f * upper.z;
    if ((initial_active[1] = collision_push_scan_swapped(&initial_hits[1], &lower, &upper, &state)) != 0) {
        current_core = state.segment;
        hits[2].x = initial_hits[1].x;
        hits[2].z = initial_hits[1].z;
    }
    current_active = initial_active[1];
    hit_result = &hits[2];
    angle = 0x2000;
    count = 8;
    do {
        old_active = previous_active;
        if (previous_active != 0) {
            hits[0].x = hits[1].x;
            hits[0].z = hits[1].z;
        }
        previous_active = current_active;
        if (current_active != 0) {
            hits[1].x = hit_result->x;
            hits[1].z = hit_result->z;
            previous_core = current_core;
        }
        if (count >= 2) {
            angle += 0x2000;
            upper.x = angle_sine_16bit(angle);
            lower.x = position->x - upper.x;
            upper.x = position->x + 30.0f * upper.x;
            upper.z = angle_cosine_16bit(angle);
            lower.z = position->z - upper.z;
            upper.z = position->z + 30.0f * upper.z;
            current_active = collision_push_scan_swapped(hit_result, &lower, &upper, &state);
            if (current_active != 0) {
                current_core = state.segment;
            }
        } else {
            s32 initial_index = 2 - count;
            current_active = initial_active[initial_index];
            if (current_active != 0) {
                hit_result->x = initial_hits[initial_index].x;
                hit_result->z = initial_hits[initial_index].z;
                current_core.first = initial_core.first;
                current_core.second = initial_core.second;
            }
        }
        if (previous_active != 0) {
            f32 distance;
            if (current_active != 0) {
                line.start.x = hits[1].x;
                line.start.z = hits[1].z;
                line.start.y = position->y;
                line.delta.x = hit_result->x - hits[1].x;
                line.delta.y = 0.0f;
                line.delta.z = hit_result->z - hits[1].z;
                distance = line.delta.x * line.delta.x + line.delta.z * line.delta.z;
                if (0.010000001f > distance) {
                    line.start.x = previous_core.first.x;
                    line.start.z = previous_core.first.z;
                    line.start.y = position->y;
                    line.delta.x = previous_core.second.x - previous_core.first.x;
                    line.delta.y = 0.0f;
                    line.delta.z = previous_core.second.z - previous_core.first.z;
                }
                distance = geometry_point_line_distance(position, &line, &closest);
                if (20.0f > distance) {
                    if (found == 0) {
                        found = 1;
                        best_distance = distance;
                        best_line = line;
                        normal_x = closest.x;
                        normal_z = closest.z;
                    } else if (best_distance > distance) {
                        best_distance = distance;
                        best_line = line;
                        normal_x = closest.x;
                        normal_z = closest.z;
                    }
                }
            } else if (old_active == 0) {
                line.start.x = previous_core.first.x;
                line.start.z = previous_core.first.z;
                line.start.y = position->y;
                line.delta.x = previous_core.second.x - previous_core.first.x;
                line.delta.y = 0.0f;
                line.delta.z = previous_core.second.z - previous_core.first.z;
                distance = geometry_point_line_distance(position, &line, &closest);
                if (20.0f > distance) {
                    if (found == 0) {
                        found = 1;
                        best_distance = distance;
                        best_line = line;
                        normal_x = closest.x;
                        normal_z = closest.z;
                    } else if (best_distance > distance) {
                        best_distance = distance;
                        best_line = line;
                        normal_x = closest.x;
                        normal_z = closest.z;
                    }
                }
            }
        }
        count--;
    } while (count > 0);
    if (found != 0) {
        if (0.0f < best_distance) {
            normal_x = (position->x - normal_x) / best_distance;
            normal_z = (position->z - normal_z) / best_distance;
        } else {
            vector_normalise(&best_line.delta);
            matrix_transform_point(&lower, &best_line.delta, 0x4000);
            normal_x = lower.x;
            normal_z = lower.z;
        }
        {
            f32 base_x = position->x;
            offset_x = 20.0f * normal_x;
            offset_z = 20.0f * normal_z;
            lower.x = base_x + offset_x;
            lower.z = position->z + offset_z;
        }
        initial_active[0] = ground_floor_position(&lower, &state);
        if (collision_push_floor_open(initial_active[0], &lower, position->y, &state) == 0) {
            lower.x = position->x - offset_x;
            lower.y = position->y;
            lower.z = position->z - offset_z;
            initial_active[0] = ground_floor_position(&lower, &state);
            if (collision_push_floor_open(initial_active[0], &lower, position->y, &state) != 0) {
                normal_x = -normal_x;
                normal_z = -normal_z;
            } else {
                normal_x = 0.0f;
                normal_z = normal_x;
            }
        }
        motion->velocity_x_5c += 0.2f * normal_x;
        motion->velocity_z_64 += 0.2f * normal_z;
        {
            f32 maximum = ship_barrier_height_offset(position, source_state);
            if (0.0f < maximum) {
                f32 magnitude = math_signed_sqrt(motion->velocity_x_5c * motion->velocity_x_5c +
                                            motion->velocity_z_64 * motion->velocity_z_64);
                if (maximum < magnitude) {
                    motion->velocity_x_5c = motion->velocity_x_5c * maximum / magnitude;
                    motion->velocity_z_64 = motion->velocity_z_64 * maximum / magnitude;
                }
            }
        }
        ship_barrier_normal.x = normal_x;
        ship_barrier_distance = best_distance;
        ship_barrier_normal.z = normal_z;
    }
    return found;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800CF554: apply barrier steering for the surface under the ship --- */

/*
 * ship_steer_barrier_dispatch: apply barrier steering for the surface under the ship.
 *
 * Game: by the surface kind (flags bits 8 to 14, with 0x8000) picks the near or the plain
 *   steering, for kinds 4 to 7 only above a height; with no push the push velocity decays; adds
 *   it to the movement.
 * In: movement, position, the ship, the floor record.
 * Out: none.
 * Side effects: writes the movement and push velocity; sets ship_barrier_distance on a push.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void ship_steer_barrier_dispatch(ShipSteerBarrierDispatchOutput *output, ShipSteerBarrierDispatchInput *input,
                 ShipSteerBarrierDispatchState *state, ShipSteerBarrierDispatchFlags *flags) {
    s32 result = 0;

    if (150.0f >= input->value) {
        s32 mode;
        u16 value = flags->flags;

        if (value & 0x8000) {
            switch ((value >> 8) & 0x7F) {
            case 0:
            case 2:
                mode = 1;
                break;
            case 1:
            case 3:
            case 30:
                mode = 2;
                break;
            case 4:
            case 6:
                if (-150.0f <= input->value) {
                    mode = 1;
                } else {
                    mode = 0;
                }
                break;
            case 5:
            case 7:
                if (-150.0f <= input->value) {
                    mode = 2;
                } else {
                    mode = 0;
                }
                break;
            default:
                mode = 0;
                break;
            }

            if (mode == 1) {
                result = ship_steer_off_barrier_near(input, state, flags);
            } else if (mode == 2) {
                result = ship_steer_off_barrier(input, state, flags);
            }
        }
    }

    if (result == 0) {
        state->value_5C *= 0.9f;
        state->value_64 *= 0.9f;
    } else {
        ship_barrier_distance = -1.0f;
    }

    output->x += state->value_5C;
    output->z += state->value_64;
}

/* --- 0x800CF6A8: ship climb rate eased near the altitude limits --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void field_ship_climb_rate_eased(FieldShipClimbRateEasedValue *value, FieldShipClimbRateEasedValue *amount) {
    if (0.0f < value->value_04) {
        if (380.0f < amount->value_04) {
            f32 factor = amount->value_04 - 380.0f;
            factor = 20.0f - factor;
            value->value_04 = value->value_04 * (factor / 20.0f);
            return;
        }

        if ((((FieldShipClimbRateEasedEntry *)&bridge_ship_records)[(s8)script_byte_variables[6] * 4].flags_04 & 0x10) != 0) {
            return;
        }
        if (130.0f < amount->value_04) {
            f32 factor = amount->value_04 - 130.0f;
            factor = 20.0f - factor;
            value->value_04 = value->value_04 * (factor / 20.0f);
        }
        return;
    } else if (0.0f > value->value_04) {
        if (-230.0f > amount->value_04) {
            f32 factor = -230.0f - amount->value_04;
            factor = 20.0f - factor;
            value->value_04 = value->value_04 * (factor / 20.0f);
            return;
        }

        if ((((FieldShipClimbRateEasedEntry *)&bridge_ship_records)[(s8)script_byte_variables[6] * 4].flags_04 & 0x20) != 0) {
            return;
        }
        if (-130.0f > amount->value_04) {
            f32 factor = -130.0f - amount->value_04;
            factor = 20.0f - factor;
            value->value_04 = value->value_04 * (factor / 20.0f);
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800CF7BC: add to a push vector, capped in length --- */

#pragma STDC FP_CONTRACT ON /* skies: on */

/*
 * push_vector_add_capped: add to a push vector, capped in length.
 *
 * Game: always accepts a sum shorter than the vector; otherwise accepts it up to the given length
 *   and scales a longer one down to it.
 * In: the vector, the addition, the cap.
 * Out: none.
 * Side effects: writes the vector.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void push_vector_add_capped(Vec3f *out, const Vec3f *add, f32 magnitude) {
    f32 x = out->x + add->x;
    f32 y = out->y + add->y;
    f32 z = out->z + add->z;
    f32 out_squared = out->x * out->x + out->y * out->y + out->z * out->z;
    f32 sum_squared = x * x + y * y + z * z;

    if (out_squared > sum_squared) {
        out->x = x;
        out->y = y;
        out->z = z;
    } else if (9.999999e-9f < magnitude * magnitude) {
        if (sum_squared < magnitude * magnitude) {
            out->x = x;
            out->y = y;
            out->z = z;
        } else {
            f32 scale = magnitude / math_signed_sqrt(sum_squared);
            out->x = x * scale;
            out->y = y * scale;
            out->z = z * scale;
        }
    }
}

#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x800CF8C4: add to the ship's push --- */

/*
 * ship_push_add: add to the ship's push.
 *
 * Game: adds a vector to the ship's push (ship_push_velocity) with push_vector_add_capped and marks it fed this
 *   frame (ship_push_fed).
 * In: the addition, the cap.
 * Out: none.
 * Side effects: writes both.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void ship_push_add(void* object, float magnitude) {
    ship_push_fed = 1;
    push_vector_add_capped(((unsigned char *)&ship_push_velocity), object, magnitude);
}

/* --- 0x800CF8F8: places the player ship route --- */

/* Places the player ship route (player_actor): optional position into
 * +0x38..+0x40 and optional Y angle into +0x48. Used by map_exit_route_task. */
void player_ship_route_place(Vec3f *vector, u32 *value) {
    FieldActor *state = (*(FieldActor * *)&player_actor);

    if (state == 0) {
        return;
    }

    if (vector != 0) {
        state->position.x = vector->x;
        (*(FieldActor * *)&player_actor)->position.y = vector->y;
        (*(FieldActor * *)&player_actor)->position.z = vector->z;
    }

    if (value != 0) {
        (*(FieldActor * *)&player_actor)->angle_u32 = *value;
    }
}

/* --- 0x800CF944: returns collision_lists_touch(list, player +0x1BC) --- */

/* Returns collision_lists_touch(list, player +0x1BC): non-zero when the object's
 * list matches the player's. 0 without a player or player list. */
s32 player_collision_list_touches(void *collision_list) {
    FieldActor *state = (*(FieldActor * *)&player_actor);
    s32 result = 0;

    if (state != 0) {
        void *callback_state = ((void *)skies_host_address(state->resource));

        if (callback_state != 0) {
            result = collision_lists_touch(collision_list, callback_state);
        }
    }

    return result;
}

/* --- 0x800CF988: rise and dive speed of the ship --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * ship_vertical_speed_step: rise and dive speed of the ship.
 *
 * Game: levels the pitch, accelerates the vertical speed (+0x60) by the input up to a limit, or
 *   lets it decay to zero when the input is neutral.
 * In: output vector, the ship, a scale, the input record.
 * Out: the speed.
 * Side effects: writes the ship and the output (y only).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
f32 ship_vertical_speed_step(Vec3f *out, ShipVerticalSpeedStepState *state,
                 f32 step_scale, ShipVerticalSpeedStepInput *input) {
    f32 value;

    state->field_44 = angle_ease_toward(0, state->field_44, 4.0f);

    if (0.0f != input->field_10) {
        f32 limit;

        value = state->field_60 + 0.1f * input->field_10;
        limit = input->field_08 * 0.5f;
        if (value > limit) {
            value = limit;
        } else if (value < -limit) {
            value = -limit;
        }
    } else {
        f32 current = state->field_60;

        if (0.0f != current) {
            f32 zero;
            f32 step;

            if (0.0f >= step_scale) {
                step = 0.078125f;
            } else {
                step = step_scale * 0.0078125f;
                step = 0.5f * step;
            }

            zero = 0.0f;
            if (zero < current) {
                value = current - step;
                if (zero > value) {
                    value = zero;
                }
            } else {
                value = current + step;
                if (zero < value) {
                    value = zero;
                }
            }
        } else {
            value = 0.0f;
        }
    }

    state->field_60 = value;
    {
        f32 zero = 0.0f;

        out->y = value;
        out->z = zero;
        out->x = zero;
    }

    return value;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800CFAB8: backward speed of the ship --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * ship_reverse_speed_step: backward speed of the ship.
 *
 * Game: levels pitch and bank; a negative input accelerates backwards to a limit, otherwise the
 *   backward speed (+0x164, negative) decays to zero; the output is the speed along the ship's
 *   facing.
 * In: output vector, the ship, the input, the input record.
 * Out: the speed.
 * Side effects: writes the ship and the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
f32 ship_reverse_speed_step(Vec3f *output, ShipReverseSpeedStepState *state,
                 f32 step_scale, ShipReverseSpeedStepInput *input) {
    f32 value;
    f32 scale;

    state->field_044 = angle_ease_toward(0, state->field_044, 4.0f);
    state->field_06C = angle_ease_toward(0, state->field_06C, 4.0f);
    input->field_00C = 0.0f;

    if (0.0f > step_scale) {
        value = state->field_164 +
                0.1f * (step_scale * 0.0078125f);
        scale = 0.5f * -input->field_008;
        if (value < scale) {
            value = scale;
        }
        rotation_length_vector(output, (const s32 *)&state->field_044, -value);
    } else {
        if (0.0f < step_scale) {
            scale = step_scale * 0.0078125f;
        } else {
            scale = (f32)__fabs((double)input->field_010) + 0.15625f;
        }
        value = state->field_164 + 0.5f * scale;

        if (0.0f <= value) {
            output->z = 0.0f;
            value = 0.0f;
            output->y = 0.0f;
            output->x = 0.0f;
        } else {
            rotation_length_vector(output, (const s32 *)&state->field_044, -value);
        }
    }

    state->field_164 = value;
    return value;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800CFBF4: forward speed, turn and bank of the ship --- */

#pragma STDC FP_CONTRACT ON /* skies: on */

/*
 * ship_forward_speed_step: forward speed, turn and bank of the ship.
 *
 * Game: a positive input accelerates to the limit, turns the ship by the turn input, banks into
 *   the turn and pitches by the climb input; otherwise the speed decays and the angles level. The
 *   output is the speed along the ship's facing.
 * In: output vector, the ship, the input record, the input.
 * Out: the speed.
 * Side effects: writes the ship, the record and the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
f32 ship_forward_speed_step(Vec3f *output,
                ShipForwardSpeedStepState *state,
                ShipForwardSpeedStepPacket *packet,
                f32 rate) {
    f32 value;
    f32 adjustment;

    if (0.0f < rate) {
        value = state->value_164 +
                0.1f * (rate * 0.0078125f);
        if (packet->limit_008 < value) {
            value = packet->limit_008;
        }

        state->timer_048 -= (s32)packet->delta_00C;
        state->angle_06C = angle_ease_toward(
            (s32)(4.0f * -packet->delta_00C),
            state->angle_06C, 4.0f);
        state->angle_044 = angle_ease_toward(
            (s32)(-3712.0f * packet->angle_010),
            state->angle_044, 4.0f);

        if (0.0f != packet->delta_00C) {
            f32 scale = -state->value_164 / packet->limit_008;
            packet->value_014 = scale *
                (f32)angle_difference_wrapped(0, state->angle_06C);
        }

        rotation_length_vector(output, &state->angle_044, -value);
    } else {
        if (0.0f > rate) {
            adjustment = rate * 0.0078125f;
        } else {
            f32 absolute_angle = (f32)__fabs(packet->angle_010);
            adjustment = -absolute_angle - 0.15625f;
        }
        value = state->value_164 + 0.5f * adjustment;

        state->angle_044 = angle_ease_toward(
            0, state->angle_044, 4.0f);
        state->angle_06C = angle_ease_toward(
            0, state->angle_06C, 4.0f);
        packet->delta_00C = 0.0f;

        if (0.0f >= value) {
            output->z = 0.0f;
            value = 0.0f;
            output->y = 0.0f;
            output->x = 0.0f;
        } else {
            rotation_length_vector(output, &state->angle_044, -value);
        }
    }

    state->value_164 = value;
    return value;
}

#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x800CFDF0: ship steering input and movement --- */

/*
 * Whole-function asm in the decomp, written from its C reference
 * and the arithmetic of the asm, whose transition table the note condenses. The ship
 * is an actor payload (0x270 bytes) at its retail layout, so its steering block
 * (+0x25C) and collision (+0x1B8) slots hold guest addresses, read through HOST();
 * the steering block keeps the scalar view the mode helpers declare.
 * `pad_record_table` is the host table of pad-record pointers (config/retail_data.json);
 * the records keep their retail layout. controller_stick_angle's result is the full int its
 * override returns (-1, -2 or the angle).
 * porting rules: "Assembly-owned replacement boundaries" (field_ship_steering_step); "ABI and data
 * assumptions to preserve now"; Decision 0008 and Decision
 * 0009 (actor layout).
 *
 * m = controller_stick_magnitude(5, 0) and a = controller_stick_angle(5, 0); the turn (+0x0C) and +0x14 are
 * cleared. With m > 20: a above 0xC000 or below 0x4000 (pushed up; also -1 and -2) is
 * class 1, turning with turn = angle_difference_wrapped(0, a) / 50; a in 0x7001..0x8FFF (down) is
 * class 3; anything else turns with the same step. The climb rate (+0x10) is the pad
 * 0 C-stick y / 44 (direction 1 up, 2 down), else trigger R (+0x10, direction 1) or L
 * (+0x12, direction 2, negated) / 150 when exactly one is held. The desired mode is
 * 1 or 3 for those classes, 5 or 2 for turning with or without a climb, 4 for a climb
 * alone, else 0; an idle current mode (u16 +0x00) takes it. The current mode then
 * runs: 1, the forward helper ship_forward_speed_step (m when still desired, else -m, or 0 when
 * nothing is desired, clearing the mode when it returns 0); 3, the back helper
 * ship_reverse_speed_step the same way (-m when still desired, else +m or 0); 2, adopts the
 * desired mode and runs it once; 4 and 5, the climb helper ship_vertical_speed_step combined with
 * turning as the desired mode asks, moving to 0, 2, 4 or 5; any other mode eases +0x44
 * and +0x6C back to 0 (angle_ease_toward with step 4). Turning is +0x48 -= (s32)turn and
 * +0x6C = angle_ease_toward((s32)(4 * -turn), +0x6C, 4). The helpers' velocity v (from
 * field_ship_steering_base) gets ship_collision_offset + ship_push_velocity added; in scene 99 (party_route
 * word +4) ship_steer_barrier_dispatch and field_ship_climb_rate_eased adjust it; when z^2 + (x^2 + y^2) exceeds 16
 * it is rescaled to length 4, and the position (+0x38..+0x40) advances by it. Retail
 * reads the triggers through the GQR3 u16 and the C-stick through the GQR5 s16 fast
 * casts (psq_l), exact conversions.
 */

/* Eases a ship angle word toward `target` by angle_ease_toward with step 4. */
static s32 field_ship_steering_step_ease(s32 target, s32 current)
{
    return angle_ease_toward(target, current, 4.0f);
}

/* Turns the ship by the steering block's turn step. */
static void field_ship_steering_step_turn(FieldShipSteeringStepShip *ship, FieldShipSteeringStepSteering *steering)
{
    ship->heading_48 = ship->heading_48 - (s32)steering->turn_0C;
    ship->bank_6C = field_ship_steering_step_ease((s32)(4.0f * -steering->turn_0C), ship->bank_6C);
}

/*
 * field_ship_steering_step: steers the ship on the world map from the stick, C-stick and triggers.
 *
 * Game: flying Little Jack: the stick turns it and moves it forward or back, the C-stick or
 *   R and L climb and dive.
 * In: object, the ship actor (steering block +0x25C, collision +0x1B8); pad 0's stick,
 *   C-stick and triggers; the scene (99 is the world map).
 * Out: nothing.
 * Side effects: writes the steering block's mode, turn and climb rate, the heading (+0x48),
 *   bank (+0x6C) and position (+0x38..+0x40); on the world map ship_steer_barrier_dispatch and field_ship_climb_rate_eased
 *   adjust the velocity.
 * Confirmed: drives every world-map flight in the port's routes and the autopilot's sail
 *   and skyto (PR #88; docs/game/world-map.md, "What stops the ship"; docs/autopilot.md).
 */
void field_ship_steering_step(void *object)
{
    FieldShipSteeringStepShip *ship = object;
    Vec3f v = field_ship_steering_base;
    FieldShipSteeringStepSteering *s = (FieldShipSteeringStepSteering *)HOST(ship->steering_25C);
    PadRecord *pad;
    f32 magnitude;
    f32 trigger = 0.0f;
    f32 length;
    f32 scale;
    s32 angle;
    s32 kind = 0;
    s32 turning = 0;
    s32 direction = 0;
    s32 climbing;
    s16 desired;

    magnitude = controller_stick_magnitude(5, 0);
    angle = controller_stick_angle(5, 0);
    s->value_14 = 0.0f;
    s->turn_0C = 0.0f;

    if ((0xC000 < angle || angle < 0x4000) && 20.0f < magnitude) {
        kind = 1;
        turning = 1;
        s->turn_0C = (f32)angle_difference_wrapped(0, angle) / 50.0f;
    } else if (angle > 0x7000 && 0x9000 > angle && 20.0f < magnitude) {
        kind = 2;
    } else if (!(angle > 0x7000 && 0x9000 > angle) && 20.0f < magnitude) {
        turning = 1;
        s->turn_0C = (f32)angle_difference_wrapped(0, angle) / 50.0f;
    }

    s->climb_10 = 0.0f;
    pad = pad_record_table[0];
    if (pad->substick_y != 0) {
        direction = pad->substick_y > 0 ? 1 : 2;
        s->climb_10 = (f32)pad->substick_y / 44.0f;
    } else if (pad->trigger_left != 0 || pad->trigger_right != 0) {
        if (pad->trigger_right != 0) {
            direction = 1;
            trigger = (f32)pad->trigger_right;
        }
        if (pad->trigger_left != 0) {
            direction |= 2;
            trigger = (f32)pad->trigger_left * -1.0f;
        }
        if (direction == 1 || direction == 2) {
            s->climb_10 = trigger / 150.0f;
        }
    }

    climbing = direction == 1 || direction == 2;
    if (kind == 1) {
        desired = 1;
    } else if (kind == 2) {
        desired = 3;
    } else if (turning != 0) {
        desired = climbing ? 5 : 2;
    } else {
        desired = climbing ? 4 : 0;
    }

    if (s->mode_00 == 0) {
        s->mode_00 = desired;
    }

    switch (s->mode_00) {
    case 1:
        if (desired == 1) {
            ship_forward_speed_step(&v, ship, s, magnitude);
        } else if (ship_forward_speed_step(&v, ship, s, desired != 0 ? -magnitude : 0.0f) ==
                   0.0f) {
            s->mode_00 = 0;
        }
        break;

    case 2:
        s->mode_00 = desired;
        switch (desired) {
        case 1:
            ship_forward_speed_step(&v, ship, s, magnitude);
            break;
        case 2:
            field_ship_steering_step_turn(ship, s);
            break;
        case 3:
            ((f32 (*)(Vec3f *, void *, f32, void *))ship_reverse_speed_step)(&v, ship, -magnitude, s);
            break;
        case 4:
            ((f32 (*)(Vec3f *, void *, f32, void *))ship_vertical_speed_step)(&v, ship, magnitude, s);
            ship->bank_6C = field_ship_steering_step_ease(0, ship->bank_6C);
            break;
        case 5:
            field_ship_steering_step_turn(ship, s);
            ((f32 (*)(Vec3f *, void *, f32, void *))ship_vertical_speed_step)(&v, ship, magnitude, s);
            break;
        default:
            ship->angle_44 = field_ship_steering_step_ease(0, ship->angle_44);
            ship->bank_6C = field_ship_steering_step_ease(0, ship->bank_6C);
            break;
        }
        break;

    case 3:
        if (desired == 3) {
            ((f32 (*)(Vec3f *, void *, f32, void *))ship_reverse_speed_step)(&v, ship, -magnitude, s);
        } else {
            if (desired == 0) {
                magnitude = 0.0f;
            }
            if (((f32 (*)(Vec3f *, void *, f32, void *))ship_reverse_speed_step)(&v, ship, magnitude, s) == 0.0f) {
                s->mode_00 = 0;
            }
        }
        break;

    case 4:
        if (desired == 4) {
            ship->bank_6C = field_ship_steering_step_ease(0, ship->bank_6C);
            ((f32 (*)(Vec3f *, void *, f32, void *))ship_vertical_speed_step)(&v, ship, 0.0f, s);
        } else if (desired == 1 || desired == 3) {
            s->climb_10 = 0.0f;
            ship->bank_6C = field_ship_steering_step_ease(0, ship->bank_6C);
            if (((f32 (*)(Vec3f *, void *, f32, void *))ship_vertical_speed_step)(&v, ship, magnitude, s) == 0.0f) {
                s->mode_00 = 0;
            }
        } else if (desired == 2) {
            field_ship_steering_step_turn(ship, s);
            if (((f32 (*)(Vec3f *, void *, f32, void *))ship_vertical_speed_step)(&v, ship, 0.0f, s) == 0.0f) {
                s->mode_00 = 2;
            }
        } else if (desired == 5) {
            field_ship_steering_step_turn(ship, s);
            ((f32 (*)(Vec3f *, void *, f32, void *))ship_vertical_speed_step)(&v, ship, magnitude, s);
            s->mode_00 = 5;
        } else {
            ship->bank_6C = field_ship_steering_step_ease(0, ship->bank_6C);
            if (((f32 (*)(Vec3f *, void *, f32, void *))ship_vertical_speed_step)(&v, ship, 0.0f, s) == 0.0f) {
                s->mode_00 = 0;
            }
        }
        break;

    case 5:
        if (desired == 5) {
            field_ship_steering_step_turn(ship, s);
            ((f32 (*)(Vec3f *, void *, f32, void *))ship_vertical_speed_step)(&v, ship, magnitude, s);
        } else if (desired == 1 || desired == 3) {
            s->climb_10 = 0.0f;
            ship->bank_6C = field_ship_steering_step_ease(0, ship->bank_6C);
            field_ship_steering_step_turn(ship, s);
            if (((f32 (*)(Vec3f *, void *, f32, void *))ship_vertical_speed_step)(&v, ship, magnitude, s) == 0.0f) {
                s->mode_00 = 0;
            }
        } else if (desired == 2) {
            field_ship_steering_step_turn(ship, s);
            if (((f32 (*)(Vec3f *, void *, f32, void *))ship_vertical_speed_step)(&v, ship, 0.0f, s) == 0.0f) {
                s->mode_00 = 2;
            }
        } else if (desired == 4) {
            ship->bank_6C = field_ship_steering_step_ease(0, ship->bank_6C);
            ((f32 (*)(Vec3f *, void *, f32, void *))ship_vertical_speed_step)(&v, ship, 0.0f, s);
            s->mode_00 = 4;
        } else {
            ship->bank_6C = field_ship_steering_step_ease(0, ship->bank_6C);
            if (((f32 (*)(Vec3f *, void *, f32, void *))ship_vertical_speed_step)(&v, ship, 0.0f, s) == 0.0f) {
                s->mode_00 = 0;
            }
        }
        break;

    default:
        ship->angle_44 = field_ship_steering_step_ease(0, ship->angle_44);
        ship->bank_6C = field_ship_steering_step_ease(0, ship->bank_6C);
        break;
    }

    v.x = v.x + (ship_collision_offset[0] + ship_push_velocity[0]);
    v.y = v.y + (ship_collision_offset[1] + ship_push_velocity[1]);
    v.z = v.z + (ship_collision_offset[2] + ship_push_velocity[2]);

    if (((u32 *)&party_route)[1] == 0x63) {
        ship_steer_barrier_dispatch(&v, &ship->position_38, ship, HOST(ship->collision_1B8));
        field_ship_climb_rate_eased(&v, &ship->position_38);
    }

    length = v.z * v.z + (v.x * v.x + v.y * v.y);
    if (length > 16.0f) {
        scale = 4.0f / math_signed_sqrt(length);
        v.x = v.x * scale;
        v.y = v.y * scale;
        v.z = v.z * scale;
    }

    ship->position_38.x = ship->position_38.x + v.x;
    ship->position_38.y = ship->position_38.y + v.y;
    ship->position_38.z = ship->position_38.z + v.z;
}

/* --- 0x800D07F8: ground the player against its collision --- */

#define COLLISION(state) ((PlayerGroundAgainstCollisionResource *)HOST((state)->resource_1B8))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its collision (+0x1B8)
 * and motion vector (+0x25C) slots hold guest addresses (guest.h), read through HOST().
 * The collision node keeps the decomp's view.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * With a collision volume: probes the ground below the actor (ground_floor_named_mesh, the volume
 * marked busy meanwhile); on a hit keeps the ground height (ship_ground_height) and surface
 * kind (floor_encounter_zone). On a 0x83 surface within the height band starts the wind push
 * (push_vector_add_capped). Then, on a surface kind 1..9, accumulates the actor's speed relative
 * to its motion's scale into encounter_move_amount, else clears it. Returns the probe result.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

void *player_ground_against_collision(PlayerGroundAgainstCollisionState *state) {
    Vec3f vector;
    void *result = 0;

    if (state->resource_1B8 != 0) {
        COLLISION(state)->status = 1;
        vector.x = state->field_038;
        vector.y = 1.0f + state->field_03C;
        vector.z = state->field_040;
        result = ground_floor_named_mesh(
            &vector,
            COLLISION(state),
            0xFFFF,
            (u16)floor_mesh_id_pair[0]
        );
        COLLISION(state)->status = 4;

        if (result != 0) {
            PlayerGroundAgainstCollisionResource *resource = COLLISION(state);
            u16 flags = resource->flags & 0xF;

            ship_ground_height = vector.y;
            floor_encounter_zone = flags;
        }

        if ((COLLISION(state)->flags & 0xFF00) == 0x8300 &&
            150.0f < state->field_03C &&
            170.0f >= state->field_03C) {
            vector.x = 0.0f;
            vector.y = 0.5f;
            vector.z = 0.0f;
            ship_push_fed = 1;
            push_vector_add_capped(ship_push_velocity, (const f32 *)&vector, 4.0f);
        }
    }

    if (floor_encounter_zone < 1 || floor_encounter_zone > 9) {
        encounter_move_amount = 0.0f;
    } else {
        double absolute_double;
        f32 absolute;

        absolute_double = __fabs(state->field_164);
        absolute = (f32)absolute_double;

        if (0.0f < absolute) {
            absolute /= ((Vec3f *)HOST(state->vector_25C))->z;
            encounter_move_amount += 1.7f * absolute;
        }
    }

    return result;
}

/* --- 0x800D0970: the ship's wind sound --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: starts from the shared-state transform's output (ship_push_velocity, ship_collision_offset and
 * bridge_ship_records are the retail data's). The ship actor (a 0x270-byte payload) keeps its
 * retail layout: its +0x248, which the decomp declares `void *`, is the sound handle
 * sound_effect_play returns (id + 0x100), a u32 passed back to sound_handle_is_playing/sound_request_stop_by_id. The
 * sound element is an entry of the actor's +0x25C table, in the host view actor_entry_table_build
 * declares (0x40-byte entries: its resource at +0x28, animation state at +0x30, timer
 * at +0x38). bridge_ship_records keeps its retail 0x20-byte layout (config/data_layouts.json:
 * the route names are guest addresses); only the sound and variant at +0x08/+0x0A are
 * read here.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Returns at once unless the element has its resource and animation state; advances the
 * animation frame, wrapping at the resource's period. While the ship moves fast enough,
 * fades the volume up when its travel against the relative wind is audible and down
 * otherwise (always down when a wind push is active or the ship is slow). An audible
 * element with a ship sound (bridge_ship_records[script_byte_variables[6]]) starts the voice, or every
 * 0x1E ticks polls it and forgets an ended one; a silent element stops it.
 */

/* Retail wind test uses separately rounded products and sums. */
#pragma STDC FP_CONTRACT OFF /* retail: #pragma fp_contract off (decision 0013) */
static inline f32 wind_length_squared(const f32 *wind)
{
    return wind[0] * wind[0] + wind[1] * wind[1] + wind[2] * wind[2];
}
#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

static inline f32 length3(f32 x, f32 y, f32 z) { return math_signed_sqrt(x * x + y * y + z * z); }

/*
 * field_ship_wind_sound: the ship's wind sound: its volume and voice.
 *
 * Game: the wind sound of the flying ship, louder when it flies fast against the wind.
 * In: state, the ship actor (+0x248 sound handle); sound, an entry of its +0x25C table; the
 *   ship record bridge_ship_records[script_byte_variables[6]] (sound s16 +0x08, variant +0x0A).
 * Out: nothing.
 * Side effects: advances the element's animation frame, fades its volume, starts, polls or
 *   stops the voice (sound_effect_play, sound_handle_is_playing, sound_request_stop_by_id) and stores the handle at +0x248.
 * Confirmed: read from code; Dolphin's records hold sound/variant -1/-1, 5/5 or 5/10 (PR
 *   #46; the development notes, "Evidence"). Not recorded as heard in a run.
 */
void field_ship_wind_sound(FieldShipWindSoundState *state, FieldShipWindSoundSound *sound)
{
    f32 target;
    f32 speed;
    f32 dx, dz;
    f32 vx, vz;
    f32 drift;
    s32 difference;
    s16 active;
    FieldShipWindSoundOwner *owner;
    s16 *counter;

    if ((owner = sound->owner_20) == 0 || (counter = sound->counter_24) == 0) {
        return;
    }
    (*counter)++;
    if (owner->period_18 <= *counter) {
        *counter = 0;
    }
    if (0.1f < state->speed_164) {
        f32 *wind = ship_collision_offset;
        f32 wind_squared = wind_length_squared(wind);
        if (0.0f < wind_squared) {
            target = (-1.0f);
        } else {
            dx = state->position_38.x - state->previous_104.x;
            dz = state->position_38.z - state->previous_104.z;
            vx = state->motion_5C.x + ship_push_velocity[0];
            vz = state->motion_5C.z + ship_push_velocity[2];
            speed = length3(dx, state->position_38.y - state->previous_104.y, dz);
            if (0.0f != vx || 0.0f != vz) {
                s32 heading = angle_yaw_of_xz(dx, dz);
                s32 other = angle_yaw_of_xz(vx, vz);
                difference = angle_difference_wrapped(heading, other);
                if (difference < 0) {
                    difference = (s32)(0U - (u32)difference);
                }
                drift = math_signed_sqrt(vx * vx + vz * vz);
                if (difference > 0x7000) {
                    speed += drift;
                } else {
                    speed -= drift;
                }
            }
            if (speed >= 3.99f) {
                target = 0.0f;
            } else {
                target = (-1.0f);
            }
        }
        if (0.0f != target) {
            sound->volume_04 -= 0.06666667f;
            if ((-1.0f) > sound->volume_04) {
                sound->volume_04 = (-1.0f);
            }
        } else {
            sound->volume_04 = 0.033333335f + sound->volume_04;
            if (0.0f < sound->volume_04) {
                sound->volume_04 = 0.0f;
            }
        }
    } else {
        sound->volume_04 -= 0.06666667f;
        if ((-1.0f) > sound->volume_04) {
            sound->volume_04 = (-1.0f);
        }
    }
    if ((-1.0f) < sound->volume_04) {
        active = 1;
    } else {
        active = 0;
    }
    sound->active_00 = active;
    if (sound->active_00 != 0) {
        FieldShipWindSoundEntry *entry = &((FieldShipWindSoundEntry *)&bridge_ship_records)[(s8)((u8 *)&script_byte_variables)[6]];
        if (entry->sound_08 < 0) {
            return;
        }
        sound->timer_28--;
        if (state->handle_248 == 0) {
            state->handle_248 = (u32)(__UINTPTR_TYPE__)sound_effect_play(1, entry->sound_08, entry->variant_0A);
            sound->timer_28 = 0x1E;
        } else if (sound->timer_28 <= 0) {
            sound->timer_28 = 0x1E;
            if (sound_handle_is_playing(state->handle_248) == 0) {
                state->handle_248 = 0;
            }
        }
    } else if (state->handle_248 != 0) {
        sound_request_stop_by_id(state->handle_248);
        state->handle_248 = 0;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800D0CC8: draw an actor's entry table --- */

/*
 * Departure from the decomp: the actor (a
 * 0x270-byte payload) keeps its retail layout, so its model (+0xE4), motion (+0xE8),
 * resource (+0xEC), texture list (+0x100), resource (+0x1AC), animation state (+0x1B0)
 * and entry table (+0x25C) slots hold guest addresses (guest.h). The entry table at the actor's +0x25C (a
 * arena_allocate_tracked block, actor_entry_table_build) keeps the host view actor_entry_table_build and actor_entry_table_release
 * declare: a 0x18-byte header, then 0x40-byte entries {s16 state, s16 type, f32,
 * texture list *, model *, u32 value_10, u32 value_14, f32, f32, resource *, animation
 * state *, s32}, where the decomp's retail-stride (0x2C) view put its fields at retail
 * offsets. The entries' host pointers go into the actor's slots with GUEST(); their
 * value words (record +0x1C list items, actor_entry_table_build) are guest addresses already and are
 * copied as they are, and +0x10's frame count is read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * For each active entry: type 0 plays its motion on the actor (route_object_draw_with_textures) and keeps
 * the frame, wrapped at the motion's length; types 1, 2 and 5 draw its model
 * (route_object_draw_plain_wrapped); type 3 draws its animated texture at its alpha (route_object_draw_scroll_slot); type 4
 * draws its model unlit and unrotated (route_object_draw_deferred_fog with route_fog_draw_unlit set).
 */

void actor_entry_table_draw(FieldActor *object) {
    ActorEntryTableDrawData *data;
    ActorEntryTableDrawElement *element;
    s32 count;

    data = (ActorEntryTableDrawData *)HOST(object->slots_25C);
    count = data->count;
    element = data->elements;

    do {
        if (element->active != 0) {
            switch (element->type) {
        case 0:
            object->resource_100 = GUEST(element->value_08);
            object->model_E4 = GUEST(element->value_0C);
            object->current_E8 = element->resource_10;
            object->secondary_EC = element->value_14;
            object->frame = element->value_18;
            object->step_190 = element->value_1C;
            route_object_draw_with_textures(object);
            element->value_18 = object->frame;

            if (element->resource_10 != 0) {
                u32 frames = ((ActorEntryTableDrawElementResource *)HOST(element->resource_10))->count - 1;
                f32 step = (f32)frames;

                if (element->value_18 > step) {
                    element->value_18 -= step;
                }
            }
            break;

        case 1:
        case 2:
        case 5:
            object->resource_100 = GUEST(element->value_08);
            object->model_E4 = GUEST(element->value_0C);
            route_object_draw_plain_wrapped(object);
            break;

        case 3: {
            f32 saved = object->fade;

            object->fade = element->value_04;
            object->resource_1AC = GUEST(element->value_20);
            object->anim = GUEST(element->value_24);
            object->draw |= 0x4000;
            route_object_draw_scroll_slot(object);
            {
                u32 flags = object->draw;
                flags &= ~0x4000;
                object->draw = (unsigned short)flags;
            }
            object->fade = saved;
            break;
        }

        case 4: {
            u32 saved_04C;
            u32 saved_044;

            saved_044 = object->angle_x;
            saved_04C = object->angle_z;

            object->angle_z = 0;
            object->angle_x = 0;
            {
                u32 saved_global = route_fog_draw_unlit;

            route_fog_draw_unlit = 1;
            object->resource_100 = 0;
            object->model_E4 = GUEST(element->value_0C);
            route_object_draw_deferred_fog(object);
            route_fog_draw_unlit = saved_global;
            }
            object->angle_x = saved_044;
            object->angle_z = saved_04C;
            break;
        }

            default:
                break;
            }
        }

        element++;
    } while (--count > 0);
}

/* --- 0x800D0E78: update an actor's entry table --- */

#define TABLE(obj) ((ActorEntryTableUpdateData *)HOST((obj)->field_25C))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the actor
 * (a 0x270-byte payload) keeps its retail layout, so its entry table slot (+0x25C)
 * holds a guest address (guest.h), read through HOST(). The entry table at the actor's +0x25C (a
 * arena_allocate_tracked block, actor_entry_table_build) keeps the host view actor_entry_table_build and actor_entry_table_release
 * declare: a 0x18-byte header, then 0x40-byte entries {s16 state, s16 type, f32,
 * texture list *, model *, u32 value_10, u32 value_14, f32, f32, resource *, animation
 * state *, s32}, where the decomp's retail-stride (0x2C) view put its fields at retail
 * offsets. The model
 * (entry +0x10 on the host) goes to hierarchy_level_set_rotation_y/hierarchy_level_set_rotation_x as a host pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Eases the actor's bank (+0x4C) toward the table's target, then per entry: type 0
 * sets its speed fraction; types 1 and 2 ease their value toward the table's +0x0C /
 * +0x10 (when the table is in mode 1) and scroll or tint the model with it; type 3
 * runs the wind sound (field_ship_wind_sound).
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

void actor_entry_table_update(ActorEntryTableUpdateObj *obj) {
    ActorEntryTableUpdateData *data;
    ActorEntryTableUpdateElement *element;
    s32 count;
    s32 current;

    data = TABLE(obj);
    current = obj->field_04C;
    obj->field_04C = angle_ease_toward((s32)data->field_14, current, 4.0f);
    element = data->elements;
    count = data->field_02;

    do {
        switch (element->field_02) {
        case 0: {
            ActorEntryTableUpdateData *case_data = TABLE(obj);

            if (0.0f < obj->field_164) {
                element->field_1C = obj->field_164 / case_data->field_08 + 0.2f;
            } else {
                element->field_1C = 0.2f;
            }
            break;
        }
        case 1: {
            f32 value;
            f32 current;
            f32 difference;

            if (TABLE(obj)->field_00 == 1) {
                value = TABLE(obj)->field_0C / 819.0f;
            } else {
                value = 0.0f;
            }
            current = element->field_18;
            difference = value - current;
            element->field_18 = difference * 0.25f + current;
            hierarchy_level_set_rotation_y(element->field_0C, 1,
                        (s32)(8192.0f * element->field_18));
            break;
        }
        case 2: {
            f32 value;
            f32 current;
            f32 difference;

            if (TABLE(obj)->field_00 == 1) {
                value = TABLE(obj)->field_10;
            } else {
                value = 0.0f;
            }
            current = element->field_18;
            difference = value - current;
            element->field_18 = difference * 0.25f + current;
            hierarchy_level_set_rotation_x(element->field_0C, 1,
                        (s32)(5461.0f * element->field_18));
            break;
        }
        case 3:
            field_ship_wind_sound(obj, element);
            break;
        case 5:
            break;
        default:
            break;
        }
        element++;
    } while (--count > 0);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800D1018: route callback 0xD: copy the target's heading word --- */

/*
 * Departure from the decomp: actor_morph_step calls it with the script state's task (+0x04), which has the host task
 * header (task.h), so the task's actor is slot 0 at host +0x28, where the decomp read
 * eight bytes at raw +0x24 (a crash as the Little Jack sails out). The actor (a
 * 0x270-byte payload) keeps its retail layout, so its +0xC0 word stays in place.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header and actor layout).
 *
 * Copies the word at the target actor's +0xC0 into the task's actor's +0xC0 and
 * returns the task.
 */

/*
 * route_callback_copy_heading: route callback kind 0xD: copies an actor's +0xC0 word to the task's actor.
 *
 * Game: runs from a route (field_ship_actor_setup) as the Little Jack sails out to the world map; the
 *   +0xC0 word is named angle_0C0 (inferred: a heading copied from the target).
 * In: task (the script state's task, from actor_morph_step; slot 0 at host +0x28 is its actor),
 *   source (the target actor).
 * Out: the task.
 * Side effects: the task's actor's +0xC0 word.
 * Confirmed: crashed at ~34500 reading the actor at raw +0x24; fixed in PR #46
 *   (the development notes).
 */
void *route_callback_copy_heading(SkiesTask *task, RouteCallbackCopyHeadingActor *source) {
    RouteCallbackCopyHeadingActor *target = (RouteCallbackCopyHeadingActor *)task->slots[0];

    target->angle_0C0 = source->angle_0C0;
    return task;
}

/* --- 0x800D1028: ship actor message 0: motion init and sway --- */

int field_ship_motion_init(FieldShipMotionInitObj *obj) {
    u32 saved_048;
    u32 angle;
    FieldShipMotionInitData *data;
    f32 zero;
    f32 value;

    data = ((FieldShipMotionInitData *)skies_host_address(obj->field_25C));
    zero = 0.0f;
    data->field_00 = 0;
    value = 4.0f;
    data->field_14 = zero;
    data->field_10 = zero;
    data->field_0C = zero;
    obj->field_06C = angle_ease_toward(0, obj->field_06C, value);

    zero = 0.0f;
    obj->field_104 = obj->field_038;
    obj->field_108 = obj->field_03C;
    obj->field_10C = obj->field_040;
    obj->field_164 = zero;
    obj->field_060 = zero;

    saved_048 = obj->field_048;
    obj->field_048 = saved_048 + obj->field_06C;
    obj->field_16C = 1;
    actor_entry_table_update(obj);

    {
        f32 factor;
        f32 base;
        f32 abs_value;
        f32 denom;

        angle = obj->field_0C0;
        base = 1.0f;
        obj->field_0C0 = 0;
        abs_value = __fabs(obj->field_164);
        denom = data->field_08;
        abs_value /= denom;
        factor = base - abs_value;
        factor *= 0.3f;
        obj->field_0B8 = factor * angle_sine_16bit((s32)angle);
    }

    if (0.0f < obj->field_164) {
        if ((angle & 0x7FFFF) != 0) {
            angle = (angle + 0x100) & 0xFFFF;
        }
    } else {
        angle = (angle + 0x100) & 0xFFFF;
    }

    actor_entry_table_draw(obj);
    obj->field_16C = 0;
    obj->field_0C0 = angle;
    obj->field_048 = saved_048;
    return 1;
}

/* --- 0x800D1174: ship motion step and sway --- */

void field_ship_motion_step_sway(FieldShipMotionInitObj *obj) {
    u32 saved_048;
    u32 angle;
    FieldShipMotionInitData *data;
    f32 zero;
    f32 value;

    data = ((FieldShipMotionInitData *)skies_host_address(obj->field_25C));
    saved_048 = obj->field_048;
    obj->field_048 = saved_048 + obj->field_06C;
    obj->field_16C = 1;
    actor_entry_table_update(obj);

    {
        f32 factor;
        f32 base;
        f32 abs_value;
        f32 denom;

        angle = obj->field_0C0;
        base = 1.0f;
        obj->field_0C0 = 0;
        abs_value = __fabs(obj->field_164);
        denom = data->field_08;
        abs_value /= denom;
        factor = base - abs_value;
        factor *= 0.3f;
        obj->field_0B8 = factor * angle_sine_16bit((s32)angle);
    }

    if (0.0f < obj->field_164) {
        if ((angle & 0x7FFFF) != 0) {
            angle = (angle + 0x100) & 0xFFFF;
        }
    } else {
        angle = (angle + 0x100) & 0xFFFF;
    }

    if (skies_live_step != 0) {
        skies_live_ship_drawn((const FieldActor *)obj); /* port: where the tick draws it (live_hooks.h) */
    }
    actor_entry_table_draw(obj);
    obj->field_16C = 0;
    obj->field_0C0 = angle;
    obj->field_048 = saved_048;
}

/* --- 0x800D1268: free an actor's entry table --- */

/*
 * actor_entry_table_release: free an actor's entry table.
 *
 * Game: releases each entry's texture slot, allocation and texture list, frees the block (+0x25C)
 *   and clears +0x1AC and +0x1B0.
 * In: the owner.
 * Out: none.
 * Side effects: frees.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void actor_entry_table_release(ActorEntryTableReleaseObj *obj) {
    s32 count;

    if ((count = obj->count_218) > 0) {
        void *base = ((void *)skies_host_address(obj->entries_25C));

        if (base != 0) {
            ActorEntryTableReleaseEntry *entry = (ActorEntryTableReleaseEntry *)((u8 *)base + 0x18);

            do {
                if (entry->heap_20 != 0) {
                    texture_slot_release(&uv_manager, entry->heap_20);
                }
                if (entry->resource_24 != 0) {
                    texture_slot_free_allocation(entry->resource_24);
                }
                if (entry->model_08 != 0) {
                    texture_cache_release_list(entry->model_08, 0);
                }
                count--;
                entry++;
            } while (count > 0);

            arena_free_list0_clone(base);
            obj->entries_25C = 0;
        }
    }

    obj->field_1AC = 0;
    obj->field_1B0 = 0;
}

/* --- 0x800D1324: build an actor's entry table --- */

/*
 * actor_entry_table_build: build an actor's entry table.
 *
 * Game: allocates the list of the owner's parts (sails, flags and the like), gives each its type
 *   and value from the owner's tables and initialises it by mode; mode 3 uses the sway divisor.
 * In: the owner.
 * Out: none.
 * Side effects: allocates; writes the owner.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void actor_entry_table_build(ActorEntryTableBuildOwner *owner) {
    s32 count;
    s32 i;
    s32 type_count;
    s32 value_count;
    s32 value_index;
    ActorEntryTableBuildBackref *backref;
    ActorEntryTableBuildHeader *header;
    ActorEntryTableBuildEntry *entry;
    ActorEntryTableBuildTypeList *types;
    ActorEntryTableBuildValueList *values;
    s32 *type_cursor;
    s32 *value_cursor;

    owner->entries_25C = 0;
    backref = ((ActorEntryTableBuildBackref *)skies_host_address(owner->backref_1C8));
    count = *(s32 *)((void *)skies_host_address(backref->list_14));

    if (count > 0) {
        header = arena_allocate_tracked(((count - 1) * sizeof(ActorEntryTableBuildEntry)) + sizeof(ActorEntryTableBuildHeader));
        if (header != 0) {
            header->field_00 = 0;
            header->count_02 = count;
            header->mode_04 = script_byte_variables[6];
            header->field_08 = *(float *)(((u8 *)&bridge_ship_records) + (header->mode_04 << 5));
            header->field_14 = 0.0f;
            header->field_10 = 0.0f;
            header->field_0C = 0.0f;

            types = ((ActorEntryTableBuildTypeList *)skies_host_address(backref->types_10));
            values = ((ActorEntryTableBuildValueList *)skies_host_address(backref->values_1C));
            type_count = types->count_00;
            type_cursor = types->types_24;
            value_count = values->count_00;
            value_cursor = values->values_04;
            value_index = 0;
            owner->entries_25C = skies_guest_address(header);

            entry = header->entries_18;
            for (i = 0; i < count; i++) {
                entry->resource_0C = field_record_model_textures(&entry->handle_08, backref, i);
                if (entry->handle_08 != 0) {
                    texture_cache_register_list(entry->handle_08);
                }

                if (entry->resource_0C != 0) {
                    s32 type;

                    if (type_count > i + 8) {
                        type = *type_cursor;
                    } else {
                        type = 6;
                    }

                    switch (type) {
                    case 0:
                        if (value_count > value_index) {
                            entry->value_10 = *value_cursor;
                            value_cursor++;
                            value_index++;
                        } else {
                            entry->value_10 = 0;
                        }

                        if (value_count > value_index) {
                            entry->value_14 = *value_cursor;
                            value_cursor++;
                            value_index++;
                        } else {
                            entry->value_14 = 0;
                        }

                        entry->state_00 = 1;
                        entry->type_02 = 0;
                        entry->field_18 = 0.0f;
                        entry->field_1C = 0.0f;
                        entry->field_20 = 0;
                        entry->field_24 = 0;
                        break;
                    case 1:
                        entry->state_00 = 1;
                        entry->type_02 = 1;
                        hierarchy_level_mask_flags(entry->resource_0C, 1, -3, 0);
                        entry->field_18 = 0.0f;
                        entry->field_20 = 0;
                        entry->field_24 = 0;
                        break;
                    case 2:
                        entry->state_00 = 1;
                        entry->type_02 = 2;
                        hierarchy_level_mask_flags(entry->resource_0C, 1, -3, 0);
                        entry->field_18 = 0.0f;
                        entry->field_20 = 0;
                        entry->field_24 = 0;
                        break;
                    case 3: {
                        ActorEntryTableBuildPoint point;

                        entry->state_00 = 0;
                        entry->field_04 = -1.0f;
                        entry->type_02 = 3;
                        point.x = 0x20;
                        point.y = 0x20;
                        entry->field_20 = texture_slot_acquire(&uv_manager, entry->resource_0C, entry->handle_08, entry->handle_08, &point);
                        entry->field_24 = texture_slot_allocate_placeholder();
                        break;
                    }
                    case 4:
                        entry->state_00 = 1;
                        entry->type_02 = 4;
                        break;
                    case 5:
                        entry->state_00 = (event_flag_bits[0x38] >> 22) & 1;
                        entry->type_02 = 5;
                        entry->field_20 = 0;
                        entry->field_24 = 0;
                        break;
                    default:
                        entry->state_00 = 0;
                        entry->type_02 = type;
                        break;
                    }
                    type_cursor++;
                } else {
                    debug_print_compiled_out(actor_entry_table_build_message, i);
                    break;
                }

                entry++;
            }
        } else {
            count = 0;
        }

        owner->count_218 = count;
    } else {
        owner->count_218 = 0;
    }
}

/* --- 0x800D1630: ship route update per frame --- */

void field_ship_route_update(FieldShipRouteUpdateTask *task) {
    s32 mode;
    Vec3f target;
    Vec3f initial;
    s32 previous;
    FieldActor *route = task->route_24;

    altitude_panel_set_target(route->position.y);
    camera_angle_panel_set_first_target(*(u32 *)((u8 *)route + 0x6C));
    camera_angle_panel_set_second_target(route->angle);

    player_script_held = 1;
    player_control_locked = 1;

    if (script_actor_step(route) == 0) {
        previous = route->angle;
        player_apply_route_command(route);
        if (previous != route->angle) {
            camera_angle_panel_set_second_channel(route->angle, route->angle);
        }
        field_ship_motion_step_sway(route);

        target.x = route->position.x;
        target.y = route->position.y;
        target.z = route->position.z;

        if (player_input_diverted != 1) {
            PadRecord *controller = pad_record_table[active_pad_index];
            u32 flags = controller->pressed;
            s32 save_wanted = skies_save_anywhere_take_request();

            /* Retail leaves mode unassigned when flag 0x800 is set and
               field_mode11_not_two reports zero. */
            if ((flags & 0x00000800) != 0) {
                if (field_mode11_not_two() != 0) {
                    mode = encounter_scene_task_start(1);
                }
            } else if ((flags & 0x00001000) != 0 || save_wanted) {
                /* skies: Z also counts as START; with --save-anywhere's L + R + Z, or the second screen's
                 * Save button, the panel goes straight to Save */
                mode = encounter_scene_task_start(save_wanted || skies_save_anywhere_combo() ? 2 : 0);
            } else {
                mode = 0;
            }

            if (mode == 0) {
                player_script_held = 0;
                player_control_locked = 0;
            }

            world_map_reveal_cells_under_ship(&route->position);
            field_ship_steering_step(route);
            initial.x = route->position.x;
            initial.y = route->position.y;
            initial.z = route->position.z;
            field_ship_push_axes(&route->position, route);
            field_ship_settle_position(route, &route->position, &target);
            field_ship_push_out_volumes(route);

            if (field_ship_may_hold(route) != 0) {
                ship_collision_offset[0] *= 0.5f;
                ship_collision_offset[1] *= 0.5f;
                ship_collision_offset[2] *= 0.5f;

                if (initial.x == route->position.x &&
                    initial.y == route->position.y &&
                    initial.z == route->position.z) {
                    /* Keep the collision-adjusted position unchanged. */
                } else {
                    ship_collision_offset[0] += route->position.x - initial.x;
                    ship_collision_offset[1] += route->position.y - initial.y;
                    ship_collision_offset[2] += route->position.z - initial.z;
                }
            } else {
                route->position.x = target.x;
                route->position.y = target.y;
                route->position.z = target.z;
            }

            if (skies_live_step != 0 && mode == 0) {
                /* port: the player steered it, to where the next tick draws it (live_hooks.h) */
                skies_live_ship_stepped(route, initial.x == route->position.x && initial.y == route->position.y &&
                                                   initial.z == route->position.z);
            }
            player_ground_against_collision(route);
            if (mode == 0) {
                player_scan_touch_volumes(route);
            }
        } else {
            route->velocity.y = 0.0f;
            route->height_164 = 0.0f;
        }

        if ((*(FieldShipRouteUpdateMenuState *)&party_route).field_04 == 0x63) {
            f32 difference;
            f32 x;
            f32 z;

            x = route->position.x;
            difference = x - (-8400.0f);
            if (difference < 0.0f) {
                route->position.x = 8400.0f + difference;
                target.x = 8400.0f + target.x - (-8400.0f);
            } else {
                difference = x - 8400.0f;
                if (difference > 0.0f) {
                    route->position.x = -8400.0f + difference;
                    target.x = -8400.0f + target.x - 8400.0f;
                }
            }

            z = route->position.z;
            difference = z - (-7200.0f);
            if (difference < 0.0f) {
                route->position.z = 7200.0f + difference;
                target.z = 7200.0f + target.z - (-7200.0f);
            } else {
                difference = z - 7200.0f;
                if (difference > 0.0f) {
                    route->position.z = -7200.0f + difference;
                    target.z = -7200.0f + target.z - 7200.0f;
                }
            }
        }

        field_persistent_state.ship_x = route->position.x;
        field_persistent_state.ship_y = route->position.y;
        field_persistent_state.ship_z = route->position.z;
        field_persistent_state.ship_angle_x = route->angle_x_s32;
        field_persistent_state.ship_angle_y = route->angle;
        field_persistent_state.ship_angle_z = route->angle_z_s32;
        route->target.x = target.x;
        route->target.y = target.y;
        route->target.z = target.z;
    } else {
        route->target.x = route->position.x;
        route->target.y = route->position.y;
        route->target.z = route->position.z;
        route->velocity.y = 0.0f;
        route->height_164 = 0.0f;
    }

    if (ship_push_fed == 0) {
        ship_push_velocity[0] *= 0.9f;
        ship_push_velocity[1] *= 0.9f;
        ship_push_velocity[2] *= 0.9f;
    }
    ship_push_fed = 0;
}

/* --- 0x800D1A34: one frame of the ship under a script --- */

/*
 * player_ship_scripted_step: one frame of the ship under a script.
 *
 * Game: feeds the altitude and camera angle panels, steps the script actor, and when it has
 *   finished applies a position command and the sway and publishes the pose (field_persistent_state); the
 *   ship's push decays unless fed this frame.
 * In: the ship's task.
 * Out: none.
 * Side effects: writes the ship and globals.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void player_ship_scripted_step(PlayerShipScriptedStepTask *task) {
    s32 previous;
    PlayerShipScriptedStepRoute *route = task->route_24;

    altitude_panel_set_target(route->field_03C);
    camera_angle_panel_set_first_target(route->field_06C);
    camera_angle_panel_set_second_target(route->field_048);

    player_script_held = 1;
    player_control_locked = 1;

    if (script_actor_step(route) == 0) {
        previous = route->field_048;
        player_apply_route_command(route);
        if (previous != route->field_048) {
            camera_angle_panel_set_second_channel(route->field_048, route->field_048);
        }
        field_ship_motion_step_sway(route);

        field_persistent_state.ship_x = route->field_038;
        field_persistent_state.ship_y = route->field_03C;
        field_persistent_state.ship_z = route->field_040;
        field_persistent_state.ship_angle_x = route->field_044;
        field_persistent_state.ship_angle_y = route->field_048;
        field_persistent_state.ship_angle_z = route->field_04C;
    }

    route->field_104 = route->field_038;
    route->field_108 = route->field_03C;
    route->field_10C = route->field_040;
    route->field_060 = 0.0f;
    route->field_164 = 0.0f;

    if (ship_push_fed == 0) {
        ship_push_velocity[0] *= 0.9f;
        ship_push_velocity[1] *= 0.9f;
        ship_push_velocity[2] *= 0.9f;
    }
    ship_push_fed = 0;
}

/* --- 0x800D1B5C: ship actor set-up --- */

static f32 field_ship_collision_box[8][3] = {
    { 16.0f, 16.0f, 0.0f },
    { 16.0f, 16.0f, 32.0f },
    { -16.0f, 16.0f, 32.0f },
    { -16.0f, 16.0f, 0.0f },
    { 16.0f, -16.0f, 0.0f },
    { 16.0f, -16.0f, 32.0f },
    { -16.0f, -16.0f, 32.0f },
    { -16.0f, -16.0f, 0.0f },
};

static f32 ship_initial_floor_samples[9] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };

#define RENDER(route) ((FieldShipActorSetupRender *)HOST((route)->render_1C0))

/*
 * Override for src/matching/fn_800D1B5C.c (initialise the player ship's actor), from
 * the shared-state transform's output (ship_push_velocity, ship_collision_offset and bridge_ship_records
 * extern): the task's slot 0 is at host +0x28 (task.h); the actor (its 0x270-byte
 * payload) keeps its retail layout, so its collision (+0x1B8), render object (+0x1C0),
 * selection (+0x1C4), field record (+0x1C8) and entry table (+0x25C) slots hold guest
 * addresses (guest.h), and +0x248, a sound handle the decomp declares `void *`, is a
 * u32. The record's +0x04 is its u32 key, so the render object's +0x08 that receives
 * it is a u32 too (as collision_list_new_box declares it). The render object is a collision
 * volume list (collision_list_new_box), which keeps its retail layout, so its position and
 * rotation words (+0x18, +0x20) are guest addresses, read through HOST().
 * The ship records bridge_ship_records keep their retail 0x20-byte layout
 * (config/data_layouts.json), so their route names (+0x10) are guest addresses too.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Resets the ship's position (unless player_ship_placed is 1) and takes the saved one when
 * world_map_warp_pending is set; picks the ship entry bridge_ship_records[script_byte_variables[6]] (failing on
 * an index of 17 or more), attaches a collision node and a render object at the
 * ship's position, builds the entry table (actor_entry_table_build), clears the motion state,
 * allocates the selection holder and the script state and installs the callbacks for
 * messages 0 and 0xD.
 */

/*
 * field_ship_actor_setup: sets up the player ship's actor on the world map.
 *
 * Game: Little Jack (or the current ship) appearing on the world map, at the saved place or
 *   where the scene puts it.
 * In: task (slot 0, the ship actor); player_ship_placed, world_map_warp_pending (take the saved position);
 *   the ship class script_byte_variables[6] (fails on 17 or more).
 * Out: 1, or 0 when the class index is out of range.
 * Side effects: attaches a collision node and a render object at the ship, builds the entry
 *   table (actor_entry_table_build), allocates the selection holder and script state, and installs
 *   field_ship_motion_init for message 0 and route_callback_copy_heading for message 0xD.
 * Confirmed: the ship draws and sways as in Dolphin, frame for frame from 34520 to 35200,
 *   once bridge_ship_records was read at retail layout (PR #46; the development notes).
 */
s32 field_ship_actor_setup(FieldShipActorSetupTask *task) {
    FieldShipActorSetupRoute *route = task->route_24;
    FieldShipActorSetupShip *ship;
    s32 index;

    player_input_diverted = 0;
    if (player_ship_placed != 1) {
        route->z_040 = 3.4028235e38f;
        route->y_03C = 3.4028235e38f;
        route->x_038 = 3.4028235e38f;
    }
    route->field_104 = route->x_038;
    route->field_108 = route->y_03C;
    route->field_10C = route->z_040;

    index = script_byte_variables[6];
    if ((u32)index >= 17) {
        debug_print_compiled_out(field_ship_actor_setup_message1, index);
        return 0;
    }
    ship = &((FieldShipActorSetupShip *)&bridge_ship_records)[index];

    if (world_map_warp_pending != 0) {
        route->x_038 = world_map_warp_position[0];
        route->y_03C = world_map_warp_position[1];
        route->z_040 = world_map_warp_position[2];
        world_map_warp_pending = 0;
    }
    route->field_04C = 0;
    route->field_044 = 0;
    route->field_048 = (*(FieldPersistentState *)&field_persistent_state).ship_angle_y;
    field_camera_task_create();
    sailing_panels_create_for_ship((ship->field_04 >> 4) & 1);
    route->field_1B8 = GUEST(ground_probe_state_new(0xFFFF, 0xFFFF, 4));
    words_copy_block(player_floor_probe_offsets, ship_initial_floor_samples, 0x24);
    route->render_1C0 = GUEST(collision_list_new_box(field_ship_collision_box));
    RENDER(route)->field_10 = 0x8000;
    RENDER(route)->field_12 = 0x2F;
    RENDER(route)->field_08 = ((FieldShipActorSetupModel *)HOST(route->model_1C8))->field_04;
    ((f32 *)HOST(RENDER(route)->position_18))[0] = route->x_038;
    ((f32 *)HOST(RENDER(route)->position_18))[1] = route->y_03C;
    ((f32 *)HOST(RENDER(route)->position_18))[2] = route->z_040;
    ((u32 *)HOST(RENDER(route)->angles_20))[0] = route->field_044;
    ((u32 *)HOST(RENDER(route)->angles_20))[1] = route->field_048;
    ((u32 *)HOST(RENDER(route)->angles_20))[2] = route->field_04C;
    collision_list_update_world(RENDER(route));
    player_apply_route_command(route);

    player_is_ship = 1;
    ship_slide_surface_flags = 0;
    (*(s16 *)&floor_encounter_zone) = 0;
    route->field_0BC = 0.0f;
    route->field_0B8 = 0.0f;
    route->field_0B4 = 0.0f;
    route->field_0C8 = 0;
    route->field_0C4 = 0;
    route->field_0C0 = 0;
    route->field_164 = 0.0f;
    route->field_064 = 0.0f;
    route->field_060 = 0.0f;
    route->field_05C = 0.0f;
    route->field_070 = 0;
    route->field_06C = 0;
    route->field_068 = 0;
    ((f32 *)&ship_barrier_normal)[2] = 0.0f;
    ((f32 *)&ship_barrier_normal)[1] = 0.0f;
    ((f32 *)&ship_barrier_normal)[0] = 0.0f;
    ship_barrier_distance = -1.0f;
    actor_entry_table_build(route);
    if (route->player_model_25C == 0) {
        debug_print_compiled_out(field_ship_actor_setup_message2);
    }
    route->field_248 = 0;
    worldmap_camera_view = 0;
    route->field_168 = 0;
    (*(FieldShipActorSetupSight *)&floor_mesh_id_pair).field_08 = -1;
    route->field_1C4 = GUEST(arena_allocate_tracked(0x18));
    route->field_02C = 1;
    route->field_00C = -1000.0f;
    route->field_010 = -1200.0f;
    actor_script_state_create(task);
    script_handler_install(route, 0, field_ship_motion_init);
    script_handler_install(route, 0xD, route_callback_copy_heading);
    return 1;
}

/* --- 0x800D1E58: the player ship's task callback --- */

/*
 * Departure from the decomp: the
 * task's slot 0 is at host +0x28 (task.h); the actor (its 0x270-byte payload) keeps its
 * retail layout, so its selection slot (+0x1C4) holds a guest address (guest.h), and
 * +0x248, the sound handle the decomp declares `void *` (sound_request_stop_by_id takes a u32 id), is
 * a u32.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Publishes the task and actor as player_task/player_actor, then runs the ship's
 * state machine: initialise (field_ship_actor_setup), wait for the script to place the ship and
 * set up the camera, steer (player_ship_scripted_step) until flag 0x10000, then field_ship_route_update; on
 * 0xFF stops the sound, frees the script state, the selection holder and the entry
 * table and releases the task.
 */

extern void *skies_events_ship; /* src/devtools/events.c */

void player_ship_task(PlayerShipTaskTask *task) {
    FieldActor *route = task->route_24;

    player_task = task;
    (*(FieldActor * *)&player_actor) = route;
    skies_events_ship = route; /* skies: --trace-events (the player is the ship) */

    switch (task->state_19) {
    case 0:
    case 0xFE:
        field_ship_actor_setup(task);
        player_script_held = 1;
        player_control_locked = 1;
        task->state_19 = 1;
        task->field_20 = -15000.0f;
        break;
    case 1:
        player_script_held = 1;
        player_control_locked = 1;
        if (script_actor_step(route) == 0) {
            player_apply_route_command(route);
        }
        if (3.4028235e38f == route->position.x ||
            3.4028235e38f == route->position.y ||
            3.4028235e38f == route->position.z) {
            break;
        }
        player_ship_placed = 1;
        route->target.x = route->position.x;
        route->target.y = route->position.y;
        route->target.z = route->position.z;
        if (((*(PlayerShipTaskFlags *)&event_flag_bits).flags_88 & 0x20000) == 0) {
            altitude_panel_set_done(0);
            altitude_panel_set_step_kind(0);
            camera_angle_panel_set_done(0);
            camera_angle_panel_set_step_kind(2);
        }
        altitude_panel_snap_spring(route->position.y, route->position.y);
        camera_angle_panel_set_first_channel(0, 0);
        camera_angle_panel_set_second_channel(route->angle_u32, route->angle_u32);
        task->state_19 = 2;
        break;
    case 2:
        if (((*(PlayerShipTaskFlags *)&event_flag_bits).flags_88 & 0x10000) != 0) {
            task->state_19 = 3;
        }
        player_ship_scripted_step(task);
        route->draw |= 0x1000;
        break;
    case 3:
        field_ship_route_update(task);
        break;
    case 0xFF:
        route = task->route_24;
        if (route->sound_request != 0) {
            sound_request_stop_by_id(route->sound_request);
            route->sound_request = 0;
        }
        actor_script_state_free(task->route_24);
        sailing_panels_close_all();
        camera_task_request_shutdown();
        arena_free_list0_clone(HOST(route->container_1C4));
        actor_entry_table_release(route);
        route_task_release(task);
        skies_events_ship = 0; /* skies: --trace-events */
        break;
    }
}
