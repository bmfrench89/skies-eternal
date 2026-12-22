/*
 * route_tasks: route object children, wander tasks and delayed sounds.
 */

#include "guest.h"
#include "game_progress.h"
#include "vec3f.h"
#include "field_actor.h"
#include "live_camera.h"

typedef signed int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;
typedef double f64;
typedef signed short s16;
typedef signed char s8;
typedef unsigned short u16;

typedef struct RouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    FieldActor* route_24;
} RouteTask;

typedef struct RouteControllerRecord {
    u8 pad_00[0x28];
    s32 field_28;
    s32 field_2C;
} RouteControllerRecord;

typedef struct RouteController {
    u8 pad_00[0x10];
    unsigned int record_10 /* guest address: RouteControllerRecord * */;
} RouteController;

typedef struct FallingObjectBounceVelocityRouteObject {
    char pad_00[0x38];
    f32 field_38;
    f32 pad_3C;
    f32 field_40;
} FallingObjectBounceVelocityRouteObject;

typedef struct FallingObjectSetupSpec {
    u8 pad_00[0x24];
    s32 offset_24[3];
    u8 pad_30[0x0C];
    s32 heading_3C;
} FallingObjectSetupSpec;

typedef struct FallingObjectSetupNode {
    u8 pad_00[0x10];
    unsigned int spec_10 /* guest address: FallingObjectSetupSpec * */;
    u8 pad_14[0x30];
    f32 position_44[3];
} FallingObjectSetupNode;

typedef struct FallingObjectTaskVec3i {
    s32 x;
    s32 y;
    s32 z;
} FallingObjectTaskVec3i;

typedef struct FallingObjectTaskCollision {
    u8 pad_00[0x24];
    u16 flags_24;
} FallingObjectTaskCollision;

typedef struct FallingObjectTaskRoute {
    u8 pad_000[0x38];
    Vec3f position_038;
    FallingObjectTaskVec3i rotation_044;
    u8 pad_050[0x0C];
    Vec3f velocity_05C;
    FallingObjectTaskVec3i angular_velocity_068;
    u8 pad_074[0x8C];
    unsigned int field_100 /* guest address: void * */;
    Vec3f target_104;
    u8 pad_110[0x70];
    s32 timer_180;
    u8 pad_184[0x34];
    unsigned int collision_1B8 /* guest address: FallingObjectTaskCollision * */;
    unsigned int resource_1BC /* guest address: void * */;
    u8 pad_1C0[0x2C];
    s8 collision_state_1EC;
    u8 pad_1ED[0x63];
    f32 ground_offset_250;
    f32 vertical_speed_254;
    f32 vertical_acceleration_258;
} FallingObjectTaskRoute;

typedef struct FallingObjectTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    FallingObjectTaskRoute *route_24;
} FallingObjectTaskTask;

typedef struct RouteMotionRecord {
    unsigned char pad_00[0x24];
    u32 field_24;
} RouteMotionRecord;

typedef struct RouteRandomPointNearHomeRouteController {
    unsigned char pad_00[0x10];
    unsigned int record_10 /* guest address: RouteMotionRecord * */;
    unsigned char pad_14[0x30];
    f32 field_44;
    f32 field_48;
    f32 field_4C;
} RouteRandomPointNearHomeRouteController;

typedef struct RouteRandomPointNearHomeRouteObject {
    unsigned char pad_00[0x38];
    f32 field_38;
    f32 field_3C;
    f32 field_40;
    unsigned char pad_44[0x184];
    unsigned int controller_1C8 /* guest address: RouteRandomPointNearHomeRouteController * */;
} RouteRandomPointNearHomeRouteObject;

typedef struct RouteSpawnerSpawnFallingChildSpec {
    u8 pad_00[0x28];
    u32 depth_28;
    u32 speed_2C;
} RouteSpawnerSpawnFallingChildSpec;

typedef struct RouteSpawnerSpawnFallingChildController {
    u8 pad_00[0x10];
    unsigned int spec_10 /* guest address: RouteSpawnerSpawnFallingChildSpec * */;
    u8 pad_14[0x34];
    f32 y_48;
} RouteSpawnerSpawnFallingChildController;

typedef struct RouteSpawnerSpawnFallingChildRoute {
    u8 pad_00[0x3C];
    f32 y_3C;
    u8 pad_40[0x1C];
    f32 velocity_5C;
    f32 velocity_60;
    f32 velocity_64;
    u8 pad_68[0x0C];
    s16 state_74;
    u8 pad_76[0xF8];
    s16 flag_16E;
    u8 pad_170[0x58];
    unsigned int controller_1C8 /* guest address: RouteSpawnerSpawnFallingChildController * */;
    u8 pad_1CC[0x60];
    s16 slot_22C;
    u8 pad_22E[0x1E];
    f32 height_24C;
} RouteSpawnerSpawnFallingChildRoute;

typedef struct RouteSpawnerSpawnFallingChildRecord {
    u8 pad_00[0x178];
    u16 selector_178;
    u8 pad_17A[0x4E];
    unsigned int backref_1C8 /* guest address: void * */;
} RouteSpawnerSpawnFallingChildRecord;

typedef struct RouteSpawnerSpawnFallingChildTask {
    u8 pad_00[0x24];
    void *record_24;
} RouteSpawnerSpawnFallingChildTask;

typedef struct RouteFallingChildTaskRoute {
    u8 pad_00[0x38];
    f32 value_38;
    f32 value_3C;
    f32 value_40;
    u8 pad_44[0x18];
    f32 delta_5C;
    f32 delta_60;
    f32 delta_64;
    u8 pad_68[0x98];
    GuestPtr resource_100;
    u8 pad_104[0x128];
    u16 slot_22C;
    u8 pad_22E[0x1E];
    f32 limit_24C;
} RouteFallingChildTaskRoute;

typedef struct RouteFallingChildTaskOwnerRoute {
    u8 pad_00[0x25C];
    GuestPtr slots_25C;
} RouteFallingChildTaskOwnerRoute;

typedef struct RouteFallingChildTaskOwner {
    u8 pad_00[0x24];
    RouteFallingChildTaskOwnerRoute *route_24;
} RouteFallingChildTaskOwner;

typedef struct RouteFallingChildTaskTask {
    u8 pad_00[0x8];
    RouteFallingChildTaskOwner *owner_08;
    u8 pad_10[0x9];
    u8 state_19;
    u8 pad_1A[0xA];
    RouteFallingChildTaskRoute *route_24;
} RouteFallingChildTaskTask;

typedef struct RouteSpawnerTaskSpec {
    u8 pad_00[0x28];
    u32 depth_28;
    u32 speed_2C;
    s32 count_30;
} RouteSpawnerTaskSpec;

typedef struct RouteSpawnerTaskController {
    u8 pad_00[0x10];
    unsigned int spec_10 /* guest address: RouteSpawnerTaskSpec * */;
} RouteSpawnerTaskController;

typedef struct RouteSpawnerTaskChild {
    u8 pad_00[0x3C];
    f32 y_3C;
} RouteSpawnerTaskChild;

typedef struct RouteSpawnerTaskEntry {
    u8 pad_00[0x24];
    RouteSpawnerTaskChild *child_24;
} RouteSpawnerTaskEntry;

typedef struct RouteSpawnerTaskRoute {
    u8 pad_000[0x180];
    s32 timer_180;
    u8 pad_184[0x44];
    unsigned int controller_1C8 /* guest address: RouteSpawnerTaskController * */;
    u8 pad_1CC[0x60];
    u16 next_22C;
    u16 count_22E;
    u8 pad_230[0x2C];
    unsigned int entries_25C /* guest address: RouteSpawnerTaskEntry ** */;
} RouteSpawnerTaskRoute;

typedef struct RouteSpawnerTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    RouteSpawnerTaskRoute *route_24;
} RouteSpawnerTaskTask;

typedef struct PlayerScrubbedMotionTaskRouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    FieldActor *route_24;
} PlayerScrubbedMotionTaskRouteTask;

typedef struct PlayerScrubbedMotionTaskRouteControllerRecord {
    u8 pad_00[0x24];
    s32 value_24;
    s32 value_28;
    s32 value_2C;
    s32 value_30;
    s32 value_34;
    s32 value_38;
} PlayerScrubbedMotionTaskRouteControllerRecord;

typedef struct RouteList {
    u32 count_00;
    u8 pad_04[4];
    u32 value_08;
} RouteList;

typedef struct PlayerScrubbedMotionTaskRouteController {
    u8 pad_00[4];
    u32 id_04;
    u8 pad_08[8];
    unsigned int record_10 /* guest address: PlayerScrubbedMotionTaskRouteControllerRecord * */;
    u8 pad_14[8];
    unsigned int list_1C /* guest address: RouteList * */;
} PlayerScrubbedMotionTaskRouteController;

typedef struct RouteCounter {
    u8 pad_00[4];
    u32 count_04;
} RouteCounter;

typedef struct RouteEntityRecord {
    u8 pad_00[0x2A];
    u16 id_2A;
} RouteEntityRecord;

typedef struct VerticalLoopMoverTaskRouteControllerRecord {
    u8 pad_00[0x24];
    s32 value_24;
    s32 value_28;
    s32 value_2C;
    s32 value_30;
    u32 value_34;
} VerticalLoopMoverTaskRouteControllerRecord;

typedef struct VerticalLoopMoverTaskRouteObject {
    u8 pad_00[0x38];
    f32 position_38;
    f32 position_3C;
    f32 position_40;
    u8 pad_44[0x18];
    f32 delta_5C;
    f32 delta_60;
    f32 delta_64;
    u8 pad_68[0x0C];
    u16 field_74;
    u8 pad_76[0x8A];
    unsigned int resource_100 /* guest address: void * */;
    f32 target_104;
    f32 target_108;
    f32 target_10C;
    u8 pad_110[0x1C];
    f32 bound_12C;
    u8 pad_130[0x98];
    unsigned int controller_1C8 /* guest address: RouteController * */;
} VerticalLoopMoverTaskRouteObject;

typedef struct VerticalLoopMoverTaskRouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    VerticalLoopMoverTaskRouteObject *route_24;
} VerticalLoopMoverTaskRouteTask;

typedef struct RouteParameterGetRoute {
    u8 pad_00[0x74];
    u16 field_74;
    u8 pad_76[0x8A];
    unsigned int resource_100 /* guest address: void * */;
    u8 pad_104[0xC4];
    unsigned int controller_1C8 /* guest address: RouteController * */;
} RouteParameterGetRoute;

typedef struct RouteParameterGetTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x06];
    f32 duration_20;
    RouteParameterGetRoute *route_24;
} RouteParameterGetTask;

typedef struct ScriptedOffsetSpinnerTaskRoute ScriptedOffsetSpinnerTaskRoute;
typedef struct ScriptedOffsetSpinnerTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x06];
    f32 value_20;
    ScriptedOffsetSpinnerTaskRoute *route_24;
} ScriptedOffsetSpinnerTaskTask;

typedef struct ScriptedOffsetSpinnerTaskControllerRecord {
    u8 pad_00[0x24];
    s32 value_24;
    s32 value_28;
} ScriptedOffsetSpinnerTaskControllerRecord;

typedef struct ScriptedOffsetSpinnerTaskControllerValues {
    s32 direction;
    s32 amount;
} ScriptedOffsetSpinnerTaskControllerValues;

typedef struct ScriptedOffsetSpinnerTaskRoute {
    u8 pad_00[0x74];
    u16 field_74;
    u8 pad_76[0x3E];
    f32 field_B4;
    f32 field_B8;
    f32 field_BC;
    s32 values_C0[3];
    u8 pad_CC[0x20];
    s32 field_EC;
    u8 pad_F0[0x10];
    unsigned int resource_100 /* guest address: void * */;
    u8 pad_104[0x68];
    u16 field_16C;
    u8 pad_16E[0x22];
    f32 field_190;
    u8 pad_194[0x34];
    unsigned int controller_1C8 /* guest address: RouteController * */;
    u8 pad_1CC[0x44];
    s32 field_210;
    u8 pad_214[0x08];
    u8 state_21C;
    u8 pad_21D[0x0B];
} ScriptedOffsetSpinnerTaskRoute;

typedef struct ScriptedOffsetSpinnerPlainTaskRoute ScriptedOffsetSpinnerPlainTaskRoute;
typedef struct ScriptedOffsetSpinnerPlainTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x06];
    f32 value_20;
    ScriptedOffsetSpinnerPlainTaskRoute *route_24;
} ScriptedOffsetSpinnerPlainTaskTask;

typedef struct ScriptedOffsetSpinnerPlainTaskRoute {
    u8 pad_00[0x74];
    u16 field_74;
    u8 pad_76[0x3E];
    f32 field_B4;
    f32 field_B8;
    f32 field_BC;
    s32 values_C0[3];
    u8 pad_CC[0x34];
    unsigned int resource_100 /* guest address: void * */;
    u8 pad_104[0x68];
    u16 field_16C;
    u8 pad_16E[0x08];
    u16 field_176;
    u8 pad_178[0x50];
    unsigned int controller_1C8 /* guest address: RouteController * */;
    u8 pad_1CC[0x44];
    s32 field_210;
    u8 pad_214[0x08];
    u8 state_21C;
    u8 pad_21D[0x0B];
} ScriptedOffsetSpinnerPlainTaskRoute;

typedef struct ScriptedSpinnerTaskRouteObject ScriptedSpinnerTaskRouteObject;
typedef struct ScriptedSpinnerTaskRouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x6];
    f32 field_20;
    ScriptedSpinnerTaskRouteObject *route_24;
} ScriptedSpinnerTaskRouteTask;

typedef struct RouteRecord {
    u8 pad_00[0x24];
    s32 mode_24;
    s32 value_28;
} RouteRecord;

typedef struct RouteValues {
    s32 mode;
    s32 delta;
} RouteValues;

typedef struct ScriptedSpinnerTaskRouteObject {
    u8 pad_00[0x20];
    f32 field_20;
    u8 pad_24[0x14];
    f32 field_38;
    f32 field_3C;
    f32 field_40;
    s32 field_44[3];
    u8 pad_50[0x24];
    u16 field_74;
    u8 pad_76[0x8A];
    unsigned int resource_100 /* guest address: void * */;
    u8 pad_104[0xC4];
    unsigned int controller_1C8 /* guest address: RouteController * */;
    u8 pad_1CC[0x44];
    s32 field_210;
    u8 pad_214[8];
    u8 mode_21C;
} ScriptedSpinnerTaskRouteObject;

typedef struct RisingParticleMoveDrawRouteLink {
    u8 pad_00[0x1C];
    f32 value_1C;
} RisingParticleMoveDrawRouteLink;

typedef struct RisingParticleMoveDrawRouteSource {
    u8 pad_00[0x24];
    RisingParticleMoveDrawRouteLink *link_24;
} RisingParticleMoveDrawRouteSource;

typedef struct RisingParticleMoveDrawRouteObject {
    u8 pad_00[0x1C];
    f32 value_1C;
    u8 pad_20[0x18];
    f32 value_38;
    f32 value_3C;
    f32 value_40;
    u8 pad_44[0x0C];
    f32 value_50;
    f32 value_54;
    f32 value_58;
    f32 delta_5C;
    f32 delta_60;
    f32 delta_64;
    u8 pad_68[0xB4];
    f32 delta_11C;
    f32 delta_120;
    f32 delta_124;
    u8 pad_128[0xA0];
    unsigned int controller_1C8 /* guest address: void * */;
    u8 pad_1CC[0x51];
    u8 state_21D;
    u8 state_21E;
    u8 pad_21F[0x31];
    f32 delta_250;
} RisingParticleMoveDrawRouteObject;

typedef struct MotionRecord {
    unsigned char pad_00[0x28];
    u32 count_28;
    u32 index_2C;
} MotionRecord;

typedef struct RisingParticleAxisVelocityRouteObject {
    unsigned char pad_00[0x1C8];
    unsigned int controller_1C8 /* guest address: RouteController * */;
} RisingParticleAxisVelocityRouteObject;

typedef struct RisingParticleStartSpec {
    u8 pad_00[0x30];
    u32 scale_30;
    u32 rate_34;
    u32 fall_38;
} RisingParticleStartSpec;

typedef struct RisingParticleStartController {
    u8 pad_00[0x10];
    GuestPtr spec_10;
    u8 pad_14[0x0C];
    GuestPtr resource_20;
    u8 pad_24[0x38];
    f32 direction_5C;
    f32 direction_60;
    f32 direction_64;
} RisingParticleStartController;

typedef struct RisingParticleStartRoute {
    u8 pad_00[0x1C];
    f32 rate_1C;
    u8 pad_20[0x18];
    f32 x_38;
    f32 y_3C;
    f32 z_40;
    u8 pad_44[0x18];
    f32 delta_5C[3];
    u8 pad_68[0x0C];
    s16 state_74;
    u8 pad_76[0x8A];
    GuestPtr resource_100;
    u8 pad_104[0x18];
    f32 offset_11C;
    f32 offset_120;
    f32 offset_124;
    u8 pad_128[0x46];
    s16 flag_16E;
    u8 pad_170[0x58];
    GuestPtr controller_1C8;
    u8 pad_1CC[0x50];
    u8 index_21C;
    u8 count_21D;
    u8 phase_21E;
    u8 pad_21F[0x31];
    f32 fall_250;
} RisingParticleStartRoute;

typedef struct RisingParticleTaskRoute {
    u8 pad_00[0x1C];
    f32 value_1C;
    u8 pad_20[0x18];
    Vec3f position_38;
    u8 pad_44[0xBC];
    GuestPtr resource_100;
    u8 pad_104[0x108];
    s32 slot_20C;
} RisingParticleTaskRoute;

typedef struct RisingParticleTaskTask {
    u8 pad_00[0x08];
    RouteFallingChildTaskOwner *owner_08;
    u8 pad_10[0x09];
    u8 state_19;
    u8 pad_1A[0x06];
    f32 value_20;
    RisingParticleTaskRoute *route_24;
} RisingParticleTaskTask;

typedef struct RisingParticleSpawnerTaskRouteObject RisingParticleSpawnerTaskRouteObject;
typedef struct RisingParticleSpawnerTaskRouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    RisingParticleSpawnerTaskRouteObject *route_24;
} RisingParticleSpawnerTaskRouteTask;

typedef struct RisingParticleSpawnerTaskRouteRecord {
    u8 pad_00[0x24];
    s32 field_24;
    u8 pad_28[0x0C];
    u32 field_34;
    u32 field_38;
} RisingParticleSpawnerTaskRouteRecord;

typedef struct RisingParticleSpawnerTaskRouteObject {
    u8 pad_000[0x1C];
    f32 value_1C;
    u8 pad_020[0x158];
    u16 selector_178;
    u8 pad_17A[0x06];
    s32 timer_180;
    u8 pad_184[0x44];
    unsigned int controller_1C8 /* guest address: RouteController * */;
    u8 pad_1CC[0x40];
    s32 index_20C;
    s32 count_210;
    u8 pad_214[0x08];
    u8 active_21C;
    u8 pad_21D[0x3F];
    unsigned int tasks_25C /* guest address: RisingParticleSpawnerTaskRouteTask ** */;
} RisingParticleSpawnerTaskRouteObject;

typedef struct RouteActorAnimatedPauseStepRouteAnimState {
    char pad_00[0x8];
    s32 wrapped_08;
} RouteActorAnimatedPauseStepRouteAnimState;

typedef struct RouteActorAnimatedPauseStepRouteControllerRecord {
    char pad_00[0x50];
    s32 state_50;
} RouteActorAnimatedPauseStepRouteControllerRecord;

typedef struct RouteActorAnimatedPauseStepRouteController {
    char pad_00[0x10];
    unsigned int record_10 /* guest address: RouteActorAnimatedPauseStepRouteControllerRecord * */;
} RouteActorAnimatedPauseStepRouteController;

typedef struct Route5800Point {
    s16 x;
    s16 y;
} Route5800Point;

typedef struct Route5800Record Route5800Record;
typedef struct Route5800Task {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    Route5800Record *record_24;
} Route5800Task;

typedef struct Route5800Data {
    s32 frame_00;
    u8 pad_04[0x24];
    s32 kind_28;
    s32 duration_2C;
    s32 repeat_30;
    u32 advance_34;
    u8 pad_38[0x10];
    s32 point_x_48;
    s32 point_y_4C;
    s32 step_50;
    s32 table_54;
} Route5800Data;

typedef struct Route5800Container {
    u8 pad_00[0x10];
    GuestPtr data_10;
    u8 pad_14[0x0C];
    GuestPtr resource_20;
} Route5800Container;

typedef struct Route5800Resource {
    u8 pad_00[0x08];
    void *field_08;
} Route5800Resource;

typedef struct Route5800Animation {
    u8 pad_00[0x04];
    s32 value_04;
    s32 state_08;
} Route5800Animation;

typedef struct Route5800Record {
    u8 pad_000[0xEC];
    u32 handle_EC;
    u8 pad_0F0[0x10];
    GuestPtr resource_100;
    u8 pad_104[0x6A];
    s16 half_16E;
    u8 pad_170[0x10];
    s32 timer_180;
    u8 pad_184[0x08];
    f32 value_18C;
    f32 value_190;
    u8 pad_194[0x04];
    s32 value_198;
    u8 pad_19C[0x10];
    GuestPtr resource_1AC;
    GuestPtr animation_1B0;
    u8 pad_1B4[0x14];
    GuestPtr container_1C8;
} Route5800Record;

typedef struct Record Record;
typedef struct Task {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    Record *record_24;
} Task;

typedef struct Data {
    s32 frame_00;
    u8 pad_04[0x24];
    s32 kind_28;
    s32 duration_2C;
    s32 point_x_30;
    s32 point_y_34;
    s32 step_38;
    s32 table_3C;
} Data;

typedef struct Animation {
    u8 pad_00[0x04];
    s32 value_04;
    s32 state_08;
    s16 value_0C;
} Animation;

typedef struct Record {
    u8 pad_000[0xEC];
    u32 resource_EC;
    u8 pad_0F0[0x10];
    GuestPtr resource_100;
    u8 pad_104[0x6A];
    s16 kind_16E;
    u8 pad_170[0x10];
    s32 timer_180;
    u8 pad_184[0x08];
    f32 value_18C;
    f32 value_190;
    u8 pad_194[0x04];
    s32 value_198;
    u8 pad_19C[0x10];
    GuestPtr resource_1AC;
    GuestPtr animation_1B0;
    u8 pad_1B4[0x14];
    GuestPtr container_1C8;
    u8 pad_1CC[0x30];
    s16 value_1FC;
    u8 pad_1FE[0x52];
    f32 value_250;
} Record;

typedef struct RouteIdleWanderTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    Route5800Record *record_24;
} RouteIdleWanderTaskTask;

typedef struct DelayedSoundTaskInner {
    char pad000[0x180];
    int counter180;
    char pad184[0x88];
    unsigned int sound_priority_20C;
    int sound_index_210;
    int sound_sequence_214;
} DelayedSoundTaskInner;

typedef struct DelayedSoundTaskObject {
    char pad00[0x19];
    unsigned char state19;
    char pad1A[0x0A];
    DelayedSoundTaskInner *inner24;
} DelayedSoundTaskObject;

typedef struct RouteDescriptor {
    u32 field_00;
    u8 pad_04[0x1C];
    u32 field_20;
    u32 field_24;
    u32 field_28;
    u32 field_2C;
    u32 field_30;
    u32 field_34;
    u32 field_38;
    u32 field_3C;
    u32 field_40;
    u32 field_44;
    u32 field_48;
    u32 field_4C;
} RouteDescriptor;

typedef struct RouteIdleWanderTaskTwinRouteController {
    u8 pad_00[0x10];
    GuestPtr record_10;
    u8 pad_14[0x0C];
    GuestPtr field_20;
    u8 pad_24[0x44];
} RouteIdleWanderTaskTwinRouteController;

typedef struct RouteIdleWanderTaskTwinRouteObject {
    u8 pad_000[0xEC];
    GuestPtr handle_EC;
    u8 pad_0F0[0x10];
    GuestPtr resource_100;
    u8 pad_104[0x6A];
    u16 motion_state_16E;
    u8 pad_170[0x10];
    s32 counter_180;
    u8 pad_184[0x08];
    f32 value_18C;
    f32 value_190;
    u8 pad_194[0x04];
    s32 state_198;
    u8 pad_19C[0x10];
    GuestPtr allocation_1AC;
    GuestPtr animation_1B0;
    u8 pad_1B4[0x14];
    GuestPtr controller_1C8;
    u8 pad_1CC[0x40];
    u32 value_20C;
    u32 value_210;
    u32 value_214;
} RouteIdleWanderTaskTwinRouteObject;

typedef struct RouteIdleWanderTaskTwinRouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x06];
    f32 value_20;
    RouteIdleWanderTaskTwinRouteObject *route_24;
} RouteIdleWanderTaskTwinRouteTask;

typedef struct CallbackObject {
    u8 pad_00[0x24];
    RouteIdleWanderTaskTwinRouteObject *route_24;
} CallbackObject;

typedef struct RouteIdleWanderTaskShortTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    void *route_24;
} RouteIdleWanderTaskShortTask;

typedef struct RouteIdleWanderTaskShortRoute {
    u8 pad_000[0xEC];
    GuestPtr handle_EC;
    u8 pad_0F0[0x10];
    GuestPtr resource_100;
    u8 pad_104[0x6A];
    s16 mode_16E;
    u8 pad_170[0x10];
    s32 timer_180;
    u8 pad_184[8];
    f32 value_18C;
    f32 value_190;
    u8 pad_194[4];
    s32 state_198;
    u8 pad_19C[0x10];
    GuestPtr allocation_1AC;
    GuestPtr animation_1B0;
    u8 pad_1B4[0x14];
    GuestPtr record_1C8;
} RouteIdleWanderTaskShortRoute;

typedef struct RouteIdleWanderTaskShortRouteData {
    s32 value_00;
    u8 pad_04[0x28 - 0x04];
    s32 mode_28;
    s32 value_2C;
    s32 point_x_30;
    s32 point_y_34;
    s32 value_38;
    s32 value_3C;
} RouteIdleWanderTaskShortRouteData;

typedef struct RouteIdleWanderTaskShortRouteRecord {
    u8 pad_00[0x10];
    GuestPtr data_10;
    u8 pad_14[0x0C];
    GuestPtr value_20;
} RouteIdleWanderTaskShortRouteRecord;

typedef struct RouteData {
    s32 kind_00;
    u8 pad_04[0x0C];
    s32 value_10;
    u32 flags_14;
    u8 pad_18[0x10];
    s32 mode_28;
    s32 point_x_2C;
    s32 point_y_30;
    u32 step_34;
    u32 table_38;
} RouteData;

typedef struct Route {
    u8 pad_000[0x38];
    Vec3f position_38;
    u8 pad_044[0xA8];
    GuestPtr handle_EC;
    u8 pad_0F0[0x10];
    GuestPtr resource_100;
    u8 pad_104[0x6A];
    s16 motion_state_16E;
    u8 pad_170[0x20];
    f32 value_190;
    u8 pad_194[0x18];
    GuestPtr allocation_1AC;
    GuestPtr animation_1B0;
    u8 pad_1B4[0x14];
    GuestPtr record_1C8;
} Route;

typedef enum RouteTaskState {
    ROUTE_TASK_START = 0,
    ROUTE_TASK_ACTIVE = 1,
    ROUTE_TASK_CLEANUP = 2,
    ROUTE_TASK_FINISH = 3,
    ROUTE_TASK_FORCED_CLEANUP = 0xFF
} RouteTaskState;

typedef struct RouteFollowingTaskRouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[6];
    f32 value_20;
    Route *route_24;
} RouteFollowingTaskRouteTask;

typedef struct { u8 pad[2]; s16 frame; void *table; u8 pad2[8]; s16 step; } RouteObjectStartTextureAnimationAnimation;

typedef struct OnepicTaskRouteObject {
    u8 pad_00[0x74];
    u16 state_74;
    u8 pad_76[0x8A];
    unsigned int resource_100 /* guest address: void * */;
    u8 pad_104[0x6A];
    u16 motion_state_16E;
} OnepicTaskRouteObject;

typedef struct OnepicTaskRouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    OnepicTaskRouteObject* route_24;
} OnepicTaskRouteTask;

typedef struct RouteMotionSequenceStepRouteCounter {
    s32 pad_0;
    u32 count_4;
} RouteMotionSequenceStepRouteCounter;

typedef struct RouteMotionEntry {
    s32 timer_0;
    s32 target_4;
    s32 scale_8;
    s32 delay_C;
} RouteMotionEntry;

typedef struct RouteMotionTable {
    s32 pad_0;
    s32 pad_4;
    s32 count_8;
    RouteMotionEntry entries_C[];
} RouteMotionTable;

typedef struct MotionSequencePollSyncRouteObject {
    u8 pad_000[0xE8];
    unsigned int counter_E8 /* guest address: void * */;
    u8 pad_0EC[0x94];
    s32 timer_180;
    u8 pad_184[0x8];
    f32 phase_18C;
    f32 value_190;
    u8 pad_194[0x4];
    s32 mode_198;
    u8 pad_19C[0x70];
    s32 index_20C;
    s32 delay_210;
    u8 pad_214[0x28];
    s32 state_23C;
    u8 pad_240[0xC];
    f32 saved_24C;
    u8 pad_250[0xC];
    unsigned int table_25C /* guest address: RouteMotionTable * */;
} MotionSequencePollSyncRouteObject;

typedef struct MotionSequencePollSyncRouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    MotionSequencePollSyncRouteObject* route_24;
} MotionSequencePollSyncRouteTask;

typedef struct MotionSequenceStartRouteMotionTable {
    s32 first_0;
    s32 second_4;
    s32 count_8;
    RouteMotionEntry entries_C[];
} MotionSequenceStartRouteMotionTable;

typedef struct RouteConfig {
    s32 count_00;
    u8 pad_04[0x20];
    MotionSequenceStartRouteMotionTable table_24;
} RouteConfig;

typedef struct RouteIdList {
    s32 count_0;
    u32 ids_4[];
} RouteIdList;

typedef struct RouteGroup {
    u8 pad_00[0x4];
    u32 entry_04;
    u8 pad_08[0x8];
    unsigned int config_10 /* guest address: RouteConfig * */;
    u8 pad_14[0x8];
    unsigned int ids_1C /* guest address: RouteIdList * */;
} RouteGroup;

typedef struct MotionSequenceStartRouteCounter {
    u8 pad_0[4];
    u32 count_4;
} MotionSequenceStartRouteCounter;

typedef struct MotionSequenceStartRouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    FieldActor *route_24;
} MotionSequenceStartRouteTask;

typedef struct MotionSequenceTaskRouteGroup {
    u8 pad_00[0x4];
    u32 entry_04;
} MotionSequenceTaskRouteGroup;

typedef struct MotionSequenceTaskRouteObject {
    u8 pad_000[0xE4];
    unsigned int field_E4 /* guest address: void * */;
    u8 pad_0E8[0x92];
    u16 field_17A;
    u8 pad_17C[0x4C];
    unsigned int group_1C8 /* guest address: MotionSequenceTaskRouteGroup * */;
    u8 pad_1CC[0x30];
    s16 mode_1FC;
    s16 field_1FE;
    s16 field_200;
    u8 pad_202[0x3A];
    s32 index_23C;
} MotionSequenceTaskRouteObject;

typedef struct MotionSequenceTaskRouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    MotionSequenceTaskRouteObject* route_24;
} MotionSequenceTaskRouteTask;

_Static_assert(__builtin_offsetof(RouteFallingChildTaskRoute, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(RouteFallingChildTaskRoute, slot_22C) == 0x22C, "actor +0x22C keeps its retail offset");
_Static_assert(__builtin_offsetof(RouteFallingChildTaskRoute, limit_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(sizeof(RouteFallingChildTaskRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RouteFallingChildTaskOwnerRoute, slots_25C) == 0x25C, "actor child slots are retail +0x25C");
_Static_assert(sizeof(RouteFallingChildTaskOwnerRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RouteFallingChildTaskOwner, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(RouteFallingChildTaskTask, owner_08) == 0x08, "task parent is at host +0x08 (task.h)");
_Static_assert(__builtin_offsetof(RouteFallingChildTaskTask, state_19) == 0x19, "task state stays at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(RouteFallingChildTaskTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(sizeof(RouteCounter) == 8, "texture lists are {entries, count}");
_Static_assert(__builtin_offsetof(RisingParticleStartController, spec_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(RisingParticleStartController, resource_20) == 0x20, "record texture list is retail +0x20");
_Static_assert(__builtin_offsetof(RisingParticleStartController, direction_5C) == 0x5C, "record scale is retail +0x5C");
_Static_assert(__builtin_offsetof(RisingParticleStartRoute, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(RisingParticleStartRoute, offset_11C) == 0x11C, "actor +0x11C keeps its retail offset");
_Static_assert(__builtin_offsetof(RisingParticleStartRoute, flag_16E) == 0x16E, "actor +0x16E keeps its retail offset");
_Static_assert(__builtin_offsetof(RisingParticleStartRoute, controller_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(RisingParticleStartRoute, index_21C) == 0x21C, "actor +0x21C keeps its retail offset");
_Static_assert(__builtin_offsetof(RisingParticleStartRoute, fall_250) == 0x250, "actor +0x250 keeps its retail offset");
_Static_assert(sizeof(RisingParticleStartRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RisingParticleTaskRoute, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(RisingParticleTaskRoute, slot_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(sizeof(RisingParticleTaskRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RisingParticleTaskTask, owner_08) == 0x08, "task parent is at host +0x08 (task.h)");
_Static_assert(__builtin_offsetof(RisingParticleTaskTask, state_19) == 0x19, "task state stays at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(RisingParticleTaskTask, value_20) == 0x20, "task priority stays at +0x20 (task.h)");
_Static_assert(__builtin_offsetof(RisingParticleTaskTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(struct Route5800Task, state_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(struct Route5800Task, record_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(struct Route5800Container, resource_20) == 0x20, "record texture list is retail +0x20");
_Static_assert(__builtin_offsetof(struct Route5800Record, handle_EC) == 0x0EC, "actor route slot is retail +0xEC");
_Static_assert(__builtin_offsetof(struct Route5800Record, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(struct Route5800Record, timer_180) == 0x180, "actor +0x180 keeps its retail offset");
_Static_assert(__builtin_offsetof(struct Route5800Record, value_198) == 0x198, "actor +0x198 keeps its retail offset");
_Static_assert(__builtin_offsetof(struct Route5800Record, resource_1AC) == 0x1AC, "actor slot allocation is retail +0x1AC");
_Static_assert(__builtin_offsetof(struct Route5800Record, animation_1B0) == 0x1B0, "actor animation state is retail +0x1B0");
_Static_assert(__builtin_offsetof(struct Route5800Record, container_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(struct Route5800Record, half_16E) == 0x16E, "actor +0x16E keeps its retail offset");
_Static_assert(sizeof(struct Route5800Record) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(struct Task, state_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(struct Task, record_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(struct Record, resource_EC) == 0x0EC, "actor route slot is retail +0xEC");
_Static_assert(__builtin_offsetof(struct Record, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(struct Record, timer_180) == 0x180, "actor +0x180 keeps its retail offset");
_Static_assert(__builtin_offsetof(struct Record, value_198) == 0x198, "actor +0x198 keeps its retail offset");
_Static_assert(__builtin_offsetof(struct Record, resource_1AC) == 0x1AC, "actor slot allocation is retail +0x1AC");
_Static_assert(__builtin_offsetof(struct Record, animation_1B0) == 0x1B0, "actor animation state is retail +0x1B0");
_Static_assert(__builtin_offsetof(struct Record, container_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(struct Record, value_1FC) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(__builtin_offsetof(struct Record, value_250) == 0x250, "actor +0x250 keeps its retail offset");
_Static_assert(sizeof(struct Record) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(struct RouteIdleWanderTaskTask, state_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(struct RouteIdleWanderTaskTask, record_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(DelayedSoundTaskInner, counter180) == 0x180, "actor +0x180 keeps its retail offset");
_Static_assert(__builtin_offsetof(DelayedSoundTaskInner, sound_priority_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(DelayedSoundTaskInner, sound_sequence_214) == 0x214, "actor +0x214 keeps its retail offset");
_Static_assert(sizeof(DelayedSoundTaskInner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(DelayedSoundTaskObject, state19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(DelayedSoundTaskObject, inner24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(RouteIdleWanderTaskTwinRouteController, record_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(RouteIdleWanderTaskTwinRouteController, field_20) == 0x20, "record resource is retail +0x20");
_Static_assert(sizeof(RouteIdleWanderTaskTwinRouteController) == 0x68, "field records are 0x68 bytes");
_Static_assert(__builtin_offsetof(RouteIdleWanderTaskTwinRouteObject, handle_EC) == 0x0EC, "actor route handle is retail +0xEC");
_Static_assert(__builtin_offsetof(RouteIdleWanderTaskTwinRouteObject, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(RouteIdleWanderTaskTwinRouteObject, motion_state_16E) == 0x16E, "actor +0x16E keeps its retail offset");
_Static_assert(__builtin_offsetof(RouteIdleWanderTaskTwinRouteObject, counter_180) == 0x180, "actor +0x180 keeps its retail offset");
_Static_assert(__builtin_offsetof(RouteIdleWanderTaskTwinRouteObject, state_198) == 0x198, "actor +0x198 keeps its retail offset");
_Static_assert(__builtin_offsetof(RouteIdleWanderTaskTwinRouteObject, allocation_1AC) == 0x1AC, "actor slot allocation is retail +0x1AC");
_Static_assert(__builtin_offsetof(RouteIdleWanderTaskTwinRouteObject, animation_1B0) == 0x1B0, "actor animation state is retail +0x1B0");
_Static_assert(__builtin_offsetof(RouteIdleWanderTaskTwinRouteObject, controller_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(RouteIdleWanderTaskTwinRouteObject, value_214) == 0x214, "actor +0x214 keeps its retail offset");
_Static_assert(sizeof(RouteIdleWanderTaskTwinRouteObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RouteIdleWanderTaskTwinRouteTask, state_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(RouteIdleWanderTaskTwinRouteTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(CallbackObject, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(RouteIdleWanderTaskShortTask, state_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(RouteIdleWanderTaskShortTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(RouteIdleWanderTaskShortRoute, handle_EC) == 0x0EC, "actor route handle is retail +0xEC");
_Static_assert(__builtin_offsetof(RouteIdleWanderTaskShortRoute, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(RouteIdleWanderTaskShortRoute, mode_16E) == 0x16E, "actor +0x16E keeps its retail offset");
_Static_assert(__builtin_offsetof(RouteIdleWanderTaskShortRoute, timer_180) == 0x180, "actor +0x180 keeps its retail offset");
_Static_assert(__builtin_offsetof(RouteIdleWanderTaskShortRoute, state_198) == 0x198, "actor +0x198 keeps its retail offset");
_Static_assert(__builtin_offsetof(RouteIdleWanderTaskShortRoute, allocation_1AC) == 0x1AC, "actor slot allocation is retail +0x1AC");
_Static_assert(__builtin_offsetof(RouteIdleWanderTaskShortRoute, animation_1B0) == 0x1B0, "actor animation state is retail +0x1B0");
_Static_assert(__builtin_offsetof(RouteIdleWanderTaskShortRoute, record_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(RouteIdleWanderTaskShortRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RouteIdleWanderTaskShortRouteRecord, value_20) == 0x20, "record resource is retail +0x20");
_Static_assert(__builtin_offsetof(RouteData, table_38) == 0x38, "parameter word 12 is retail +0x38");
_Static_assert(__builtin_offsetof(Route5800Container, resource_20) == 0x20, "record resource is retail +0x20");
_Static_assert(__builtin_offsetof(Route, handle_EC) == 0x0EC, "actor route handle is retail +0xEC");
_Static_assert(__builtin_offsetof(Route, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(Route, motion_state_16E) == 0x16E, "actor +0x16E keeps its retail offset");
_Static_assert(__builtin_offsetof(Route, value_190) == 0x190, "actor +0x190 keeps its retail offset");
_Static_assert(__builtin_offsetof(Route, allocation_1AC) == 0x1AC, "actor slot allocation is retail +0x1AC");
_Static_assert(__builtin_offsetof(Route, animation_1B0) == 0x1B0, "actor animation state is retail +0x1B0");
_Static_assert(__builtin_offsetof(Route, record_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(Route) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RouteFollowingTaskRouteTask, state_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(RouteFollowingTaskRouteTask, value_20) == 0x20, "task priority is +0x20 (task.h)");
_Static_assert(__builtin_offsetof(RouteFollowingTaskRouteTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");

extern const char motion_sequence_message[];
extern LiveCamera live_camera;
extern FallingObjectTaskRoute *player_actor;
extern void *uv_manager;

extern s32 __abs(s32 value);
extern double __fabs(double value);
extern void route_task_release_models(MotionSequenceTaskRouteTask* task);
extern void object_textures_register(FieldActor *route);
extern void fade_wave_primary_start_bounded(s32 channel, s32 kind, f32 value, f32 limit);
extern s32 fade_layer_object_shown(FieldActor *route);
extern int unit_value_step_to_end(f32 *value, f32 delta);
extern void gate_record_decode(void *record, s8 *enabled, s8 *value, s8 *secondary_value);
extern void *gate_record_for_object(FieldActor *object);
extern int route_threshold_compare_own(FieldActor *object, int threshold);
extern void *stage_block_find_or_allocate(u32 entry_id, u32 size);
extern void route_task_release(RouteTask* task);
extern RouteSpawnerSpawnFallingChildTask *route_task_spawn_with_object(void *allocator, void *kind, int selector, void *backref);
extern void object_param_block_set_defaults(s32 value, FieldActor *route);
extern void ship_route_select_pointer(FieldActor* route, s32 id);
extern s32 script_actor_step(FieldActor* route);
extern void actor_script_state_free(FieldActor* route);
extern void actor_script_state_create(RouteTask* task);
extern s32 actor_poll_sync_record(FallingObjectTaskRoute *route);
extern void menu_free_optional_block(void *resource);
extern RouteSpawnerTaskEntry **menu_allocate_pointer_array(s32 count);
extern void menu_release_route_tasks(RouteSpawnerTaskEntry **entries, s32 count);
extern s32 point_is_behind_direction_xz(Vec3f *position, Vec3f *target, Vec3f *velocity);
extern f32 points_distance(Vec3f *left, Vec3f *right);
extern void actor_record_rotation_angles(FieldActor* route, void* value);
extern void actor_record_position(FieldActor* route, f32* value);
extern f32 route_table_value_fraction(FieldActor* route, s32 id);
extern f32 route_table_value_fraction_twin(FieldActor* route, s32 id);
extern u32 actor_record_motion_entry(Route5800Record *record, s32 index);
extern s32 controller_table_nonempty(FieldActor *route);
extern s32 route_controller_record20_active(RisingParticleStartRoute *route);
extern s32 route_record100_active(FieldActor* route);
extern s32 route_parameter_count_above(FieldActor* route, s32 threshold);
extern s32 route_parameter_count_at_least(FieldActor* route, s32 threshold);
extern s32 route_has_controller(FieldActor *route);
extern f32 fade_value_add_clamped(f32 value, f32 delta);
extern void task_flag_finished_set(DelayedSoundTaskObject *object);
extern CallbackObject *route_actor_task_spawn(RouteIdleWanderTaskTwinRouteTask *task, void (*callback)(void));
extern void debug_print_compiled_out(const char* text, ...);
extern void texture_slot_free_allocation(void *animation);
extern void *texture_slot_allocate_placeholder(void);
extern s32 texture_slot_release(void *heap, void *allocation);
extern void *texture_slot_acquire(void *, void *, void *, void *, void *);
extern void arena_free_list0(FallingObjectTaskCollision *collision);
extern s32 arena_stage_block_was_allocated(void);
extern void route_object_draw_animated_model(RisingParticleMoveDrawRouteObject *route, int frame_index, int motion);
extern void route_object_draw_with_textures(FieldActor* route);
extern void route_update_detailed_draw_and_animate(FieldActor* route);
extern void route_update_detailed_draw_and_advance(FieldActor* route);
extern void route_object_restart_frame_animation(Route5800Record *record, s16 index);
extern void route_object_set_animation_direction(FieldActor *, int);
extern void route_object_draw_plain_wrapped(FieldActor* route);
extern void actor_switch_motion(s32 target, FieldActor* route, f32 phase);
extern void texcoord_clear_tree_flags(void *field);
extern void texcoord_translate_tree(void* field, s32 first, s32 second, s32 mode);
extern void sound_effect_play(s32 group, s32 kind, s32 enabled);
extern void collision_list_update_world(void *resource);
extern s32 collision_lists_touch(void *left, void *right);
extern s32 ground_floor_position(Vec3f *position, FallingObjectTaskCollision *collision);
extern void *ground_probe_state_new(u32 mask0, u32 mask1, s32 kind);
extern void texture_cache_release_list(void* resource, s32 value);
extern void texture_cache_register_list(void* resource);
extern void storage_screen_send_script_payload(s32 group, s32 kind);
extern s32 game_rand(void);
extern double fn_8026216C(double value);
extern f32 angle_cosine_16bit(s32 angle);
extern f32 math_round_away_from_zero(f32 value);
extern f32 angle_sine_16bit(s32 angle);
extern f32 math_signed_reciprocal_sqrt(double value);
extern f32 math_signed_sqrt(double value);
extern void render_matrix_transform_point(s32 mode, Vec3f *input, Vec3f *output);
extern f32 vector_dot_product(Vec3f *first, Vec3f *second);
extern f32 vector_length(Vec3f *vector);
extern f32 vector_normalise(Vec3f *vector);
extern void render_set_depth_test(s32 a, s32 b, s32 enabled);
extern void material_set_draw_parameters(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f);

void motion_step_mover_task(RouteTask* task);
void falling_object_bounce_velocity(FallingObjectBounceVelocityRouteObject *route, Vec3f *input, Vec3f *output);
void falling_object_setup(FieldActor *route);
void falling_object_task(FallingObjectTaskTask *task);
void route_random_point_near_home(RouteRandomPointNearHomeRouteObject *route, Vec3f *output);
RouteSpawnerSpawnFallingChildTask *route_spawner_spawn_falling_child(RouteSpawnerSpawnFallingChildTask *task, s32 index, s32 count);
void route_falling_child_task(RouteFallingChildTaskTask *task);
void route_spawner_task(RouteSpawnerTaskTask *task);
f32 vector_fraction_along(Vec3f *vector, Vec3f *direction);
void player_scrubbed_motion_task(PlayerScrubbedMotionTaskRouteTask *task);
void vertical_loop_mover_task(VerticalLoopMoverTaskRouteTask *task);
void route_parameter_get(RouteParameterGetTask *task);
void scripted_offset_spinner_task(ScriptedOffsetSpinnerTaskTask *task);
void scripted_offset_spinner_plain_task(ScriptedOffsetSpinnerPlainTaskTask *task);
void scripted_spinner_task(ScriptedSpinnerTaskRouteTask *task);
void rising_particle_move_draw(RisingParticleMoveDrawRouteObject *route, RisingParticleMoveDrawRouteSource *source);
void rising_particle_axis_velocity(RisingParticleAxisVelocityRouteObject *route, Vec3f *output);
void rising_particle_start(RisingParticleStartRoute *route);
void rising_particle_task(RisingParticleTaskTask *task);
void gate_fade_state_step(FieldActor *object);
void rising_particle_spawner_task(RisingParticleSpawnerTaskRouteTask *task);
s32 route_actor_animated_pause_step(FieldActor* route);
void route_patrol_task(Route5800Task *task);
void route_wander_resumable_task(Task *task);
void route_idle_wander_task(RouteIdleWanderTaskTask *task);
void delayed_sound_task(DelayedSoundTaskObject *object);
void route_idle_wander_task_twin(RouteIdleWanderTaskTwinRouteTask *task);
void route_idle_wander_task_short(RouteIdleWanderTaskShortTask *task);
void route_following_task(RouteFollowingTaskRouteTask *task);
s32 route_object_start_texture_animation(FieldActor *route, Route5800Point *point, u32 frame, s32 step, void *table, void *other);
void onepic_task(OnepicTaskRouteTask* task);
s32 route_motion_sequence_step(FieldActor* route);
s32 motion_sequence_poll_sync(MotionSequencePollSyncRouteTask* task);
void motion_sequence_start(MotionSequenceStartRouteTask *task);
void motion_sequence_task(MotionSequenceTaskRouteTask* task);

/* --- 0x80101E64: task of an object that moves a step each time its motion ends --- */

/*
 * motion_step_mover_task: task of an object that moves a step each time its motion ends.
 *
 * Game: plays its motion; every time the motion completes adds the position and rotation steps in
 *   parameter words 11 to 16; after a count of frames (word 10) rests for another (word 11) and
 *   starts again from its placed pose. Without a count it is only drawn.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void motion_step_mover_task(RouteTask* task) {
    FieldActor* route;
    s32 state;
    s32 value;

    if (task == 0) {
        return;
    }
    route = task->route_24;
    if (route == 0) {
        return;
    }

    state = task->state_19;
    if (state == 5) {
        goto state_5;
    }
    if (state >= 5) {
        goto high_state;
    }

low_state:
    if (state == 2) {
        goto state_2;
    }
    if (state >= 2) {
        goto low_state_ge_2;
    }
    if (state == 0) {
        goto state_0;
    }
    if (state >= 0) {
        goto state_1;
    }
    goto done;

low_state_ge_2:
    if (state >= 4) {
        goto state_4;
    }
    goto state_3;

high_state:
    if (state == 0xFE) {
        goto done;
    }
    if (state >= 0xFE) {
        goto high_state_ge_fe;
    }
    if (state >= 7) {
        goto done;
    }
    goto state_6;

high_state_ge_fe:
    if (state >= 0x100) {
        goto done;
    }
    goto state_5;

state_0:
    if (route_record100_active(route) != 0) {
        texture_cache_register_list(((void *)skies_host_address(route->resource_100)));
    }
    actor_script_state_create(task);
    ship_route_select_pointer(route, 2);
    route->secondary_EC_s32 = ((s32 (*)(FieldActor *, s32))actor_record_motion_entry)(route, 1);
    value = 0;
    if (route_parameter_count_at_least(route, 0x11) != 0) {
        value = ((RouteControllerRecord *)skies_host_address(((RouteController *)skies_host_address(route->input))->record_10))->field_2C;
    }
    route->delay_210 = value;
    value = 0;
    if (route_parameter_count_at_least(route, 0x11) != 0) {
        value = ((RouteControllerRecord *)skies_host_address(((RouteController *)skies_host_address(route->input))->record_10))->field_28;
    }
    route->angle_20C = value;
    state = 1;
    if (route->angle_20C <= 0) {
        state = 6;
    }
    task->state_19 = state;
    if (task->state_19 == 6) {
        goto done;
    }
state_1:
    {
        actor_record_position(route, &route->position.x);
        actor_record_rotation_angles(route, &route->angle_x_s32);
        {
            f32 step = 0.0f;

            route->frame = step;
            if (route_parameter_count_at_least(route, 0x11) != 0) {
                step = route_table_value_fraction_twin(route, 8);
            }
            route->step_190 = step;
        }
        route->timer = route->angle_20C;
        task->state_19 = 2;
    }
state_2:
    if (script_actor_step(route) != 0) {
        goto done;
    }
    route_object_draw_with_textures(route);
    if (route->mode_198 != 1) {
        goto done;
    }
    route->mode_198 = 0;
    if (route != 0) {
        route->position.x += route_table_value_fraction(route, 0xB);
        route->position.y += route_table_value_fraction(route, 0xC);
        route->position.z += route_table_value_fraction(route, 0xD);
    }
    if (route != 0) {
        route->angle_x_s32 += (s32)(182.04445f * route_table_value_fraction(route, 0xE));
        route->angle += (s32)(182.04445f * route_table_value_fraction(route, 0xF));
        route->angle_z_s32 += (s32)(182.04445f * route_table_value_fraction(route, 0x10));
    }
    value = route->timer;
    if (value > 0) {
        value--;
    }
    route->timer = value;
    if (route->timer > 0) {
        goto done;
    }
    if (route->delay_210 <= 0) {
        task->state_19 = 1;
    } else {
        task->state_19 = 3;
    }
    goto done;
state_3:
    route->step_190 = 0.0f;
    route->timer = route->delay_210;
    task->state_19 = 4;
state_4:
    route_object_draw_with_textures(route);
    value = route->timer;
    if (value > 0) {
        value--;
    }
    route->timer = value;
    if (value <= 0) {
        task->state_19 = 1;
    }
    goto done;
state_5:
    actor_script_state_free(route);
    if (route_record100_active(route) != 0) {
        texture_cache_release_list(((void *)skies_host_address(route->resource_100)), 0);
    }
    route_task_release(task);
    goto done;
state_6:
    route_object_draw_plain_wrapped(route);
done:
    ;
}

/* --- 0x801021EC: horizontal velocity of a falling object toward a point --- */

/*
 * falling_object_bounce_velocity: horizontal velocity of a falling object toward a point.
 *
 * Game: the direction from the object to the point in x and z at the speed in parameter word 11.
 * In: the object, the point, output.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
#pragma STDC FP_CONTRACT ON /* skies: on */
void falling_object_bounce_velocity(FallingObjectBounceVelocityRouteObject *route, Vec3f *input, Vec3f *output) {
    f64 abs_scale;
    f32 dx;
    f32 dz;
    f32 length;
    f32 inverse_length;

    if (output == 0) {
        return;
    }

    output->x = 0.0f;
    output->y = 0.0f;
    output->z = 0.0f;

    if (route_parameter_count_at_least(route, 0xF) != 0 && input != 0) {
        dx = input->x - route->field_38;
        dz = input->z - route->field_40;
        length = (dx * dx) + (dz * dz);
        if (0.0f != length) {
            abs_scale = __fabs(route_table_value_fraction(route, 0xB));
            inverse_length = math_signed_reciprocal_sqrt((double)length);
            output->x = dx * ((f32)abs_scale * inverse_length);
            output->y = 0.0f;
            output->z = dz * ((f32)abs_scale * inverse_length);
        }
    }
}

/* --- 0x801022FC: set up a falling object --- */

static inline s32 falling_object_setup_heading(FieldActor *route)
{
    s32 angle = 0;

    route->angle_68 = angle;
    route->turn = angle;
    route->field_70 = angle;
    if (route_parameter_count_at_least(route, 0xF) != 0) {
        angle = (s32)(182.04445f * (f32)((FallingObjectSetupSpec *)skies_host_address(((FallingObjectSetupNode *)skies_host_address(route->input))->spec_10))->heading_3C);
    }
    return angle;
}

/*
 * falling_object_setup: set up a falling object.
 *
 * Game: puts it at its placed position with its spin, bounce speed and gravity from parameter
 *   words 12, 13 and 15 and its target offset from words 9 to 11.
 * In: the object.
 * Out: none.
 * Side effects: writes the object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void falling_object_setup(FieldActor *route)
{
    f32 value;

    if (route == 0) {
        return;
    }
    object_param_block_set_defaults(0, route);
    route->mode_74 = 5;
    if (route_has_controller(route) != 0) {
        route->position_xyz[0] = ((FallingObjectSetupNode *)skies_host_address(route->input))->position_44[0];
        route->position_xyz[1] = ((FallingObjectSetupNode *)skies_host_address(route->input))->position_44[1];
        route->position_xyz[2] = ((FallingObjectSetupNode *)skies_host_address(route->input))->position_44[2];
    }
    value = 0.0f;
    if (route != 0) {
        value = 12.5f;
    }
    route->fade_in_rate_250 = value;
    route->angle_68 = falling_object_setup_heading(route);
    value = 0.0f;
    if (route_parameter_count_at_least(route, 0xF) != 0) {
        value = route_table_value_fraction(route, 0xC);
    }
    route->progress_254 = value;
    value = 0.0f;
    if (route_parameter_count_at_least(route, 0xF) != 0) {
        value = route_table_value_fraction(route, 0xD);
    }
    route->scale_258 = value;
    route->enabled_1EC_u8 = 0;
    route->timer = 0;
    if (&route->target_xyz != 0) {
        route->target_xyz[0] = 0.0f;
        route->target_xyz[1] = 0.0f;
        route->target_xyz[2] = 0.0f;
        if (route_parameter_count_at_least(route, 0xF) != 0) {
            route->target_xyz[0] = (f32)((FallingObjectSetupSpec *)skies_host_address(((FallingObjectSetupNode *)skies_host_address(route->input))->spec_10))->offset_24[0];
            route->target_xyz[1] = (f32)((FallingObjectSetupSpec *)skies_host_address(((FallingObjectSetupNode *)skies_host_address(route->input))->spec_10))->offset_24[1];
            route->target_xyz[2] = (f32)((FallingObjectSetupSpec *)skies_host_address(((FallingObjectSetupNode *)skies_host_address(route->input))->spec_10))->offset_24[2];
        }
    }
    collision_list_update_world(((void *)skies_host_address(route->resource)));
}

/* --- 0x8010250C: task of an object that falls, bounces and falls away --- */

static inline void reset_route_velocity(FallingObjectTaskRoute *route)
{
    f32 zero;

    if (&route->velocity_05C != 0) {
        zero = 0.0f;
        route->velocity_05C.x = zero;
        route->velocity_05C.y = zero;
        route->velocity_05C.z = zero;
        if (route != 0) {
            route->velocity_05C.y = -2.0f;
        }
    }
}

static inline void tick_route_timer(FallingObjectTaskRoute *route)
{
    s32 timer;

    timer = route->timer_180;
    if (timer > 0) {
        timer--;
    }
    route->timer_180 = timer;
}

static inline void update_collision_state(FallingObjectTaskRoute *route)
{
    if (route != 0) {
        switch (actor_poll_sync_record(route)) {
        case 1:
            route->collision_state_1EC = 0;
            break;
        case 2:
            route->collision_state_1EC = 1;
            break;
        }
    }
}

static inline void integrate_route_motion(FallingObjectTaskRoute *route)
{
    route->position_038.x += route->velocity_05C.x;
    route->position_038.y += route->velocity_05C.y;
    route->position_038.z += route->velocity_05C.z;
    route->rotation_044.x += route->angular_velocity_068.x;
    route->rotation_044.y += route->angular_velocity_068.y;
    route->rotation_044.z += route->angular_velocity_068.z;
}

static inline s32 probe_ground(FallingObjectTaskRoute *route, Vec3f *ground)
{
    FallingObjectTaskCollision *collision;
    s32 valid;

    valid = 0;
    if (ground != 0) {
        ground->x = 0.0f;
        ground->y = 0.0f;
        ground->z = 0.0f;
        if (route != 0) {
            ground->x = route->position_038.x;
            ground->y = route->position_038.y;
            ground->z = route->position_038.z;
            collision = ((FallingObjectTaskCollision *)skies_host_address(route->collision_1B8));
            if (ground != 0 && collision != 0 &&
                ground_floor_position(ground, collision) == 1 &&
                (collision->flags_24 & 0x2800) != 0x2800) {
                valid = 1;
            }
            ground->y += route->ground_offset_250;
        }
    }
    return valid;
}

static inline s32 is_partner_linked(FallingObjectTaskRoute *route)
{
    return route != 0 && player_actor != 0 &&
           collision_lists_touch(((void *)skies_host_address(player_actor->resource_1BC)), ((void *)skies_host_address(route->resource_1BC))) != 0;
}

static inline void play_distance_effect(FallingObjectTaskRoute *route, f32 scale,
                                        f32 limit)
{
    f32 distance;

    if (route != 0) {
        distance = points_distance(&route->position_038,
                               &live_camera.position);
        if (distance > 1.0f) {
            scale /= math_signed_sqrt(distance);
        }
    }
    scale = (f32)__fabs(scale);
    fade_wave_primary_start_bounded(0, 2, scale > 5.0f ? 5.0f : scale, limit);
}

static inline void normalize_event_counters(void)
{
    s32 i;
    CharacterRecord *record;

    for (i = 0; i < 4; i++) {
        s32 index;

        index = game_progress.party[i];
        if (index >= 0) {
            record = &game_progress.characters[index];
            if (record != 0) {
                if (record->hp > 301) {
                    record->hp -= 300;
                } else if (record->hp > 1) {
                    record->hp = 1;
                }
            }
        }
    }
}

static inline void update_partner_event(FallingObjectTaskRoute *route)
{
    collision_list_update_world(((void *)skies_host_address(route->resource_1BC)));
    if (route->timer_180 <= 0) {
        if (is_partner_linked(route) && route != 0) {
            play_distance_effect(route, 100.0f, 0.9f);
            normalize_event_counters();
            sound_effect_play(2, 5, 1);
            storage_screen_send_script_payload(0, 15);
            route->timer_180 = 60;
        }
    }
}

static inline void land_route(FallingObjectTaskRoute *route, f32 ground_y)
{
    if (route != 0) {
        route->position_038.y = ground_y;
        route->velocity_05C.y = route->vertical_speed_254;
        if (route->timer_180 <= 0 ||
            live_camera.y_scale_3C <= 0.2f) {
            play_distance_effect(route, 3.0f, 0.9f);
        }
        sound_effect_play(1, 5, 0);
        storage_screen_send_script_payload(0, 1);
    }
}

static inline void advance_route(FallingObjectTaskRoute *route)
{
    tick_route_timer(route);
    update_collision_state(route);
    integrate_route_motion(route);
}

/*
 * falling_object_task: task of an object that falls, bounces and falls away.
 *
 * Game: waits for its sync record, drops to the floor, lands with a screen shake scaled by
 *   distance from the camera, a sound and a rumble, bounces toward its target, and past the
 *   target falls to the target's height and starts again. Touching the player shakes, sounds and
 *   rumbles once a second.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void falling_object_task(FallingObjectTaskTask *task)
{
    FallingObjectTaskRoute *route;

    if (task == 0 || (route = task->route_24) == 0) {
        return;
    }
    switch (task->state_19) {
    case 0:
        route->collision_1B8 = skies_guest_address(ground_probe_state_new(0xFFFF, 0xFFFF, 2));
        if (route->collision_1B8 == 0) {
            break;
        }
        if (route_record100_active(route) != 0) {
            texture_cache_register_list(((void *)skies_host_address(route->field_100)));
        }
        task->state_19 = 1;
        /* fall through */
    case 1:
        if (actor_poll_sync_record(route) == 1) {
            task->state_19 = 2;
        }
        break;
    case 2:
        falling_object_setup(route);
        reset_route_velocity(route);
        task->state_19 = 3;
        /* fall through */
    case 3:
    {
        Vec3f candidate;
        s32 valid;

        advance_route(route);

        valid = probe_ground(route, &candidate);

        if (valid == 0) {
            task->state_19 = 7;
        } else if (route->position_038.y <= candidate.y) {
            falling_object_bounce_velocity(route, &route->target_104, &route->velocity_05C);
            land_route(route, candidate.y);
            task->state_19 = 4;
        }

        update_partner_event(route);
        route_object_draw_plain_wrapped(route);
        break;
    }
    case 4:
    {
        Vec3f candidate;
        s32 valid;

        advance_route(route);
        route->velocity_05C.y -= route->vertical_acceleration_258;

        valid = probe_ground(route, &candidate);

        if (valid == 0 ||
            point_is_behind_direction_xz(&route->position_038, &route->target_104,
                         &route->velocity_05C) != 0) {
            task->state_19 = 5;
        } else if (route->position_038.y <= candidate.y) {
            land_route(route, candidate.y);
        }

        update_partner_event(route);
        route_object_draw_plain_wrapped(route);
        break;
    }
    case 5:
        if (route->timer_180 <= 0) {
            play_distance_effect(route, 3.0f, 0.95f);
        }
        task->state_19 = 6;
        /* fall through */
    case 6:
    {
        s32 next_state;
        f32 upward;
        f32 zero;

        advance_route(route);
        route->velocity_05C.y -= route->vertical_acceleration_258;

        if (point_is_behind_direction_xz(&route->position_038, &route->target_104,
                         &route->velocity_05C) != 0) {
            upward = -2.0f;
            zero = 0.0f;
            route->velocity_05C.x = zero;
            route->velocity_05C.y = zero;
            route->velocity_05C.z = zero;
            route->velocity_05C.y = upward;
            route->vertical_acceleration_258 = zero;
        }
        if (route->position_038.y <= route->target_104.y) {
            next_state = 2;
            if (route->collision_state_1EC != 0) {
                next_state = 1;
            }
            task->state_19 = next_state;
        }

        update_partner_event(route);
        route_object_draw_plain_wrapped(route);
        break;
    }
    case 8:
    case 0xFF:
        if (route_record100_active(route) != 0) {
            texture_cache_release_list(((void *)skies_host_address(route->field_100)), 0);
        }
        arena_free_list0(((FallingObjectTaskCollision *)skies_host_address(route->collision_1B8)));
        route->collision_1B8 = 0;
        route_task_release(task);
        break;
    case 7:
        route_object_draw_plain_wrapped(route);
        break;
    case 0xFE:
        break;
    }
}

/* --- 0x80103140: random point round an object's home --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * route_random_point_near_home: random point round an object's home.
 *
 * Game: the home position moved a random distance up to parameter word 9 in a random horizontal
 *   direction.
 * In: the object, output.
 * Out: none.
 * Side effects: writes the output; draws random numbers.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void route_random_point_near_home(RouteRandomPointNearHomeRouteObject *route, Vec3f *output) {
    f32 x;
    f32 y;
    f32 z;
    f32 displacement;
    s32 angle;

    if (output == 0) {
        return;
    }

    output->x = 0.0f;
    output->y = 0.0f;
    output->z = 0.0f;

    if (route == 0) {
        return;
    }

    if (route_has_controller(route) == 0) {
        x = route->field_38;
        y = route->field_3C;
        z = route->field_40;
    } else {
        x = ((RouteRandomPointNearHomeRouteController *)skies_host_address(route->controller_1C8))->field_44;
        y = ((RouteRandomPointNearHomeRouteController *)skies_host_address(route->controller_1C8))->field_48;
        z = ((RouteRandomPointNearHomeRouteController *)skies_host_address(route->controller_1C8))->field_4C;
    }

    if (route_parameter_count_at_least(route, 0xC) == 0) {
        return;
    }

    displacement = (f32)((RouteMotionRecord *)skies_host_address(((RouteRandomPointNearHomeRouteController *)skies_host_address(route->controller_1C8))->record_10))->field_24;
    displacement *= 3.0517578e-5f * (f32)game_rand();
    angle = (s32)(182.04445f *
                  (360.0f *
                   (3.0517578e-5f * (f32)game_rand())));
    output->x = displacement * angle_cosine_16bit(angle) + x;
    output->y = y;
    output->z = displacement * angle_sine_16bit(angle) + z;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801032C8: spawn one falling child of a spawner --- */

static inline f32 route_spawner_spawn_falling_child_depth(RouteSpawnerSpawnFallingChildRoute *route)
{
    f32 depth = 0.0f;

    if (route != 0 && route_parameter_count_at_least(route, 0xC) != 0) {
        depth = (f32)((RouteSpawnerSpawnFallingChildSpec *)skies_host_address(((RouteSpawnerSpawnFallingChildController *)skies_host_address(route->controller_1C8))->spec_10))->depth_28;
    }
    return depth;
}

static inline f32 route_spawner_spawn_falling_child_height(RouteSpawnerSpawnFallingChildRoute *route)
{
    f32 base;
    f32 height;

    height = 0.0f;
    if (route != 0) {
        if (route_has_controller(route) == 0) {
            height = route->y_3C;
        } else {
            base = ((RouteSpawnerSpawnFallingChildController *)skies_host_address(route->controller_1C8))->y_48;
            height = base - route_spawner_spawn_falling_child_depth(route);
        }
    }
    return height;
}

static inline void route_spawner_spawn_falling_child_reset(RouteSpawnerSpawnFallingChildRoute *route)
{
    f32 value;

    if (route == 0) {
        return;
    }
    route->flag_16E = 1;
    object_param_block_set_defaults(0, route);
    route->state_74 = 5;
    value = 0.0f;
    route->velocity_5C = value;
    route->velocity_60 = value;
    route->velocity_64 = value;
    if (route_parameter_count_at_least(route, 0xC) != 0) {
        value = -(f32)((RouteSpawnerSpawnFallingChildSpec *)skies_host_address(((RouteSpawnerSpawnFallingChildController *)skies_host_address(route->controller_1C8))->spec_10))->speed_2C / 100.0f;
    }
    route->velocity_60 = value;
    route_random_point_near_home(route, (u8 *)route + 0x38);
    route->height_24C = route_spawner_spawn_falling_child_height(route);
}

/*
 * route_spawner_spawn_falling_child: spawn one falling child of a spawner.
 *
 * Game: creates a route_falling_child_task with a slot number, at a random point near home,
 *   falling at the speed in parameter word 11 toward the home height less word 10.
 * In: the spawner's task, slot, slot count.
 * Out: the child task or 0.
 * Side effects: creates a task.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
RouteSpawnerSpawnFallingChildTask *route_spawner_spawn_falling_child(RouteSpawnerSpawnFallingChildTask *task, s32 index, s32 count)
{
    RouteSpawnerSpawnFallingChildRoute *route;
    RouteSpawnerSpawnFallingChildTask *child;

    child = 0;
    if (task != 0 && task->record_24 != 0 && route_has_controller(task->record_24) != 0 && index >= 0 &&
        count > 0) {
        child = route_task_spawn_with_object(task, route_falling_child_task, ((RouteSpawnerSpawnFallingChildRecord *)task->record_24)->selector_178,
                            ((void *)skies_host_address(((RouteSpawnerSpawnFallingChildRecord *)task->record_24)->backref_1C8)));
        if (child != 0) {
            if (child->record_24 == 0) {
                route_task_release(child);
            } else {
                if (index >= count) {
                    index %= count;
                }
                ((RouteSpawnerSpawnFallingChildRoute *)child->record_24)->slot_22C = index;
                route = child->record_24;
                if (route != 0) {
                    route_spawner_spawn_falling_child_reset(route);
                }
            }
        }
    }
    return child;
}

/* --- 0x801034BC: a falling child of a route object --- */

/*
 * Departure from the decomp: the
 * child's and the parent's actors (0x270-byte payloads) keep their retail layout, so
 * the child's texture list (+0x100) and the parent's child-slot table (+0x25C) are
 * guest addresses (guest.h), read through HOST(), and the slot index and floor
 * height stay at their retail offsets. The task header is the host one (task.h): the
 * decomp's `u8 pad_0C[0xD]` after the 8-byte parent pointer put the state byte at
 * +0x1D; it is at +0x19, and slot 0 is at host +0x28. The parent's slot table is
 * the host array of task pointers menu_allocate_pointer_array allocates (`sizeof(void *)` entries,
 * which route_spawner_task fills and menu_release_route_tasks drains), so the child clears its entry as
 * a pointer; the decomp's u32 view cleared half of it, at the wrong index.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0 registers the texture list; state 2 moves the child by its velocity and
 * draws it until it reaches its floor; state 4/0xFF releases the texture list, clears
 * its entry in the parent's slot table and destroys the task.
 */

void route_falling_child_task(RouteFallingChildTaskTask *task) {
    RouteFallingChildTaskRoute *route;
    RouteFallingChildTaskOwnerRoute *owner_route;
    void **slots;
    s32 state;

    if (task == 0) {
        return;
    }

    route = task->route_24;
    if (route == 0) {
        return;
    }

    state = task->state_19;
    if (state == 4) {
        goto state_4;
    }
    if (state < 4) {
        if (state == 1) {
            goto done;
        }
        if (state >= 1) {
            goto state_2_dispatch;
        }
        if (state >= 0) {
            goto state_0;
        }
        goto done;

state_2_dispatch:
        if (state >= 3) {
            goto done;
        }
        goto state_2;
    } else {
        if (state == 0xFF) {
            goto state_4;
        }
        if (state >= 0xFF) {
            return;
        }
        return;
    }

state_0:
    if (route_record100_active(route) != 0) {
        texture_cache_register_list(HOST(route->resource_100));
    }
    task->state_19 = 2;
    goto done;

state_2:
    if (route != 0) {
        route->value_38 += route->delta_5C;
        route->value_3C += route->delta_60;
        route->value_40 += route->delta_64;
        route_object_draw_plain_wrapped(route);
    }
    if (route->value_3C <= route->limit_24C) {
        task->state_19 = 4;
    }
    goto done;

state_4:
    if (route_record100_active(route) != 0) {
        texture_cache_release_list(HOST(route->resource_100), 0);
    }

    if (task->owner_08 != 0) {
        owner_route = task->owner_08->route_24;
        if (owner_route != 0) {
            slots = (void **)HOST(owner_route->slots_25C);
            if (slots != 0) {
                slots[route->slot_22C] = 0;
            }
        }
    }

    route_task_release(task);

done:
    ;
}

/* --- 0x8010361C: route spawner task --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

static inline s32 route_count(RouteSpawnerTaskRoute *route)
{
    s32 count = 0;

    if (route_parameter_count_at_least(route, 0xC) != 0) {
        count = ((RouteSpawnerTaskSpec *)skies_host_address(((RouteSpawnerTaskController *)skies_host_address(route->controller_1C8))->spec_10))->count_30;
    }
    return count;
}

static inline f32 route_speed(RouteSpawnerTaskRoute *route)
{
    f32 speed = 0.0f;

    if (route_parameter_count_at_least(route, 0xC) != 0) {
        speed = -(f32)((RouteSpawnerTaskSpec *)skies_host_address(((RouteSpawnerTaskController *)skies_host_address(route->controller_1C8))->spec_10))->speed_2C / 100.0f;
    }
    return speed;
}

static inline f32 route_depth(RouteSpawnerTaskRoute *route)
{
    f32 depth = 0.0f;

    if (route != 0 && route_parameter_count_at_least(route, 0xC) != 0) {
        depth = (f32)((RouteSpawnerTaskSpec *)skies_host_address(((RouteSpawnerTaskController *)skies_host_address(route->controller_1C8))->spec_10))->depth_28;
    }
    return depth;
}

static inline s32 spawn_interval(RouteSpawnerTaskRoute *route)
{
    s32 frames = 0;

    if (route_parameter_count_at_least(route, 0xC) != 0) {
        f32 speed = route_speed(route);
        f32 depth = route_depth(route);

        if (0.0f == speed || route->count_22E == 0) {
            frames = 0;
        } else {
            f32 ratio = depth / ((f32)route->count_22E * speed);

            if (ratio < 0.0f) {
                ratio = -ratio;
            }
            frames = (s32)math_round_away_from_zero(ratio);
        }
    }
    return frames;
}

/* Route spawner task. State 0 allocates the entry table for the model's count
   (menu_allocate_pointer_array) and falls into state 1; state 1 waits for route state 1 and
   spawns every entry at once, spacing them along y by speed * interval;
   state 2 respawns one missing entry per interval (or resets the table on
   route state 2). States 4 and 0xFF release the table and the task. The bare
   "case 5" shares the default body: retail's compare tree keeps that label. */
void route_spawner_task(RouteSpawnerTaskTask *task)
{
    RouteSpawnerTaskRoute *route;
    RouteSpawnerTaskEntry *entry;
    f32 speed;
    f32 step;
    s32 remaining;
    s32 timer;

    if (task == 0) {
        return;
    }
    route = task->route_24;
    if (route == 0) {
        return;
    }
    switch (task->state_19) {
    case 0:
        route->next_22C = 0;
        route->count_22E = route_count(route);
        route->entries_25C = skies_guest_address(menu_allocate_pointer_array(route->count_22E));
        if (route->entries_25C == 0) {
            task->state_19 = 3;
            break;
        }
        task->state_19 = 1;
    case 1:
        if (actor_poll_sync_record(route) != 1) {
            break;
        }
        speed = route_speed(route);
        step = speed * (f32)spawn_interval(route);
        route->next_22C = 0;
        remaining = route->count_22E;
        while (remaining > 0) {
            if (route->next_22C >= route->count_22E) {
                route->next_22C %= route->count_22E;
            }
            entry = route_spawner_spawn_falling_child(task, route->next_22C, route->count_22E);
            if (entry == 0) {
                break;
            }
            entry->child_24->y_3C += step * (f32)remaining--;
            ((RouteSpawnerTaskEntry **)skies_host_address(route->entries_25C))[route->next_22C++] = entry;
        }
        route->timer_180 = 0;
        task->state_19 = 2;
        break;
    case 2:
        if (actor_poll_sync_record(route) != 2) {
            timer = route->timer_180;
            if (timer > 0) {
                timer--;
            }
            route->timer_180 = timer;
            if (timer > 0) {
                break;
            }
            if (route->next_22C >= route->count_22E) {
                route->next_22C %= route->count_22E;
            }
            if (((RouteSpawnerTaskEntry **)skies_host_address(route->entries_25C))[route->next_22C] != 0) {
                break;
            }
            entry = route_spawner_spawn_falling_child(task, route->next_22C, route->count_22E);
            if (entry != 0) {
                ((RouteSpawnerTaskEntry **)skies_host_address(route->entries_25C))[route->next_22C++] = entry;
            }
            route->timer_180 = spawn_interval(route);
        } else {
            menu_release_route_tasks(((RouteSpawnerTaskEntry **)skies_host_address(route->entries_25C)), route->count_22E);
            route->next_22C = 0;
            task->state_19 = 1;
        }
        break;
    case 4:
    case 0xFF:
        menu_release_route_tasks(((RouteSpawnerTaskEntry **)skies_host_address(route->entries_25C)), route->count_22E);
        menu_free_optional_block(((RouteSpawnerTaskEntry **)skies_host_address(route->entries_25C)));
        route->entries_25C = 0;
        route->count_22E = 0;
        route->next_22C = 0;
        route_task_release(task);
        break;
    case 5:
    default:
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80103B38: how far along a second vector a first one reaches --- */

/*
 * vector_fraction_along: how far along a second vector a first one reaches.
 *
 * Game: the dot product of the first vector, divided by the second's length, with the second's
 *   direction; 0 for a zero second vector.
 * In: two vectors.
 * Out: the fraction.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
f32 vector_fraction_along(Vec3f *vector, Vec3f *direction) {
    f32 result = 0.0f;
    f32 length;
    Vec3f second;
    Vec3f first;

    if (vector != 0 && direction != 0) {
        first.x = vector->x;
        first.y = vector->y;
        first.z = vector->z;
        second.x = direction->x;
        second.y = direction->y;
        second.z = direction->z;
        length = vector_length(&second);

        if (0.0f != length) {
            vector_normalise(&second);
            first.x /= length;
            first.y /= length;
            first.z /= length;
            result = vector_dot_product(&first, &second);
        }
    }

    return result;
}

/* --- 0x80103C10: task of an object whose motion follows the player's position --- */

/*
 * player_scrubbed_motion_task: task of an object whose motion follows the player's position.
 *
 * Game: while the player stands on this object's floor, sets the motion frame from how far the
 *   player is along the line between two points in its parameters (words 9 to 14); the motion
 *   itself does not run.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void player_scrubbed_motion_task(PlayerScrubbedMotionTaskRouteTask *task)
{
    FieldActor *route;
    f32 *target;
    f32 *origin;
    f32 scale;
    f32 vector[3];
    f32 distance;
    s32 out_of_range;
    f32 speed;
    FieldActor *entity;

    if (task == 0 || task->route_24 == 0) {
        return;
    }
    route = task->route_24;
    if (task->state_19 != 0xFE && task->state_19 != 0xFF && task->state_19 != 0 && task->state_19 != 3 &&
        fade_layer_object_shown(route) == 0) {
        return;
    }

    switch (task->state_19) {
    case 0:
        if (route_record100_active(route) != 0) {
            texture_cache_register_list(((void *)skies_host_address(route->resource_100)));
        }
        if (route != 0) {
            object_param_block_set_defaults(0, route);
            if (controller_table_nonempty(route) != 0 && ((RouteList *)skies_host_address(((PlayerScrubbedMotionTaskRouteController *)skies_host_address(route->input))->list_1C))->count_00 >= 2) {
                route->secondary_EC = ((RouteList *)skies_host_address(((PlayerScrubbedMotionTaskRouteController *)skies_host_address(route->input))->list_1C))->value_08;
            }
            scale = 0.0f;
            route->step_190 = scale;
            route->blend_step = scale;
            if (route->current_E8 != 0) {
                scale = (f32)((RouteCounter *)skies_host_address(route->current_E8))->count_04 - 1.0f;
            }
            route->speed_24C = scale;

            target = &route->target.x;
            if (target != 0) {
                *target = 0.0f;
                route->target.y = 0.0f;
                route->target.z = 0.0f;
            }
            if (target != 0) {
                if (route_parameter_count_at_least(route, 0xE) != 0) {
                    *target = (f32)((PlayerScrubbedMotionTaskRouteControllerRecord *)skies_host_address(((PlayerScrubbedMotionTaskRouteController *)skies_host_address(route->input))->record_10))->value_24;
                    route->target.y = (f32)((PlayerScrubbedMotionTaskRouteControllerRecord *)skies_host_address(((PlayerScrubbedMotionTaskRouteController *)skies_host_address(route->input))->record_10))->value_28;
                    route->target.z = (f32)((PlayerScrubbedMotionTaskRouteControllerRecord *)skies_host_address(((PlayerScrubbedMotionTaskRouteController *)skies_host_address(route->input))->record_10))->value_2C;
                }
            }
            origin = &route->fallback_128.x;
            if (origin != 0) {
                *origin = 0.0f;
                route->fallback_128.y = 0.0f;
                route->fallback_128.z = 0.0f;
            }
            if (origin != 0) {
                if (route_parameter_count_at_least(route, 0xE) != 0) {
                    *origin = (f32)((PlayerScrubbedMotionTaskRouteControllerRecord *)skies_host_address(((PlayerScrubbedMotionTaskRouteController *)skies_host_address(route->input))->record_10))->value_30;
                    route->fallback_128.y = (f32)((PlayerScrubbedMotionTaskRouteControllerRecord *)skies_host_address(((PlayerScrubbedMotionTaskRouteController *)skies_host_address(route->input))->record_10))->value_34;
                    route->fallback_128.z = (f32)((PlayerScrubbedMotionTaskRouteControllerRecord *)skies_host_address(((PlayerScrubbedMotionTaskRouteController *)skies_host_address(route->input))->record_10))->value_38;
                }
            }
            route->velocity.x = *origin - *target;
            route->velocity.y = route->fallback_128.y - route->target.y;
            route->velocity.z = route->fallback_128.z - route->target.z;
            route->mode_74_u16 = 5;
        }
        task->state_19 = 1;
        break;

    case 1:
        entity = (*(FieldActor * *)&player_actor);
        if (entity == 0 || entity->collision == 0 || route_has_controller(route) == 0 ||
            ((PlayerScrubbedMotionTaskRouteController *)skies_host_address(route->input))->id_04 != ((RouteEntityRecord *)skies_host_address((*(FieldActor * *)&player_actor)->collision))->id_2A) {
            route->frame = 0.0f;
        } else {
            entity = (*(FieldActor * *)&player_actor);
            vector[0] = entity->position.x - route->target.x;
            vector[1] = entity->position.y - route->target.y;
            vector[2] = entity->position.z - route->target.z;
            distance = vector_fraction_along(vector, &route->velocity.x);
            out_of_range = 0;
            if (distance <= 0.0f || distance > 1.0f) {
                out_of_range = 1;
            }
            if (out_of_range) {
                speed = 0.0f;
            } else {
                speed = distance * route->speed_24C;
            }
            route->frame = speed;
        }
        route_object_draw_with_textures(route);
        break;

    case 0xFE:
        break;

    case 3:
    case 0xFF:
        if (route_record100_active(route) != 0) {
            texture_cache_release_list(((void *)skies_host_address(route->resource_100)), 0);
        }
        route_task_release(task);
        break;
    }
}

/* --- 0x80103FF8: task of an object that moves vertically and starts over --- */

/*
 * vertical_loop_mover_task: task of an object that moves vertically and starts over.
 *
 * Game: moves from its start by parameter word 13 a frame toward a height offset (word 12) and
 *   jumps back to the start on reaching it.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void vertical_loop_mover_task(VerticalLoopMoverTaskRouteTask *task) {
    VerticalLoopMoverTaskRouteTask *self;
    VerticalLoopMoverTaskRouteObject *route;

    self = task;
    route = self->route_24;
    switch (self->state_19) {
    case 0:
        if (route_record100_active(route) != 0) {
            texture_cache_register_list(((void *)skies_host_address(route->resource_100)));
        }
        object_param_block_set_defaults(0, route);
        route->field_74 = 5;
        route->delta_5C = 0.0f;
        route->delta_60 = 0.0f;
        route->delta_64 = 0.0f;
        if (route_parameter_count_at_least(route, 0xD) != 0) {
            f32 offset;
            s32 offset_raw;
            u32 distance_raw;
            f32 speed;

            route->target_104 = (f32)((VerticalLoopMoverTaskRouteControllerRecord *)skies_host_address(((RouteController *)skies_host_address(route->controller_1C8))->record_10))->value_24;
            route->target_108 = (f32)((VerticalLoopMoverTaskRouteControllerRecord *)skies_host_address(((RouteController *)skies_host_address(route->controller_1C8))->record_10))->value_28;
            route->target_10C = (f32)((VerticalLoopMoverTaskRouteControllerRecord *)skies_host_address(((RouteController *)skies_host_address(route->controller_1C8))->record_10))->value_2C;
            distance_raw = ((VerticalLoopMoverTaskRouteControllerRecord *)skies_host_address(((RouteController *)skies_host_address(route->controller_1C8))->record_10))->value_34;
            offset_raw = ((VerticalLoopMoverTaskRouteControllerRecord *)skies_host_address(((RouteController *)skies_host_address(route->controller_1C8))->record_10))->value_30;
            speed = (f32)distance_raw / 100.0f;
            offset = (f32)offset_raw;
            route->bound_12C = route->target_108 + offset;
            if (offset < 0.0f) {
                speed = -speed;
            }
            route->delta_60 = speed;
        } else {
            route->target_104 = route->position_38;
            route->target_108 = route->position_3C;
            route->target_10C = route->position_40;
            route->bound_12C = route->position_3C;
            route->delta_60 = 0.0f;
        }
        self->state_19 = 1;
        break;

    case 1:
        route->position_38 += route->delta_5C;
        route->position_3C += route->delta_60;
        route->position_40 += route->delta_64;
        if ((route->delta_60 < 0.0f && route->position_3C < route->bound_12C) ||
            (route->delta_60 > 0.0f && route->position_3C > route->bound_12C)) {
            route->position_38 = route->target_104;
            route->position_3C = route->target_108;
            route->position_40 = route->target_10C;
        }
        if (fade_layer_object_shown(route) != 0) {
            route_object_draw_plain_wrapped(route);
        }
        break;

    case 0xFE:
        break;

    case 2:
    case 0xFF:
        if (route_record100_active(route) != 0) {
            texture_cache_release_list(((void *)skies_host_address(route->resource_100)), 0);
        }
        route_task_release(self);
        break;
    }
}

/* --- 0x8010427C: returns route parameter `index` from the controller record, or 0 when the record is shorter --- */

/* Returns route parameter `index` from the controller record, or 0 when the record is shorter. */
static inline s32 route_parameter(RouteParameterGetRoute *route, s32 index)
{
    s32 *record = ((s32 *)skies_host_address(((RouteController *)skies_host_address(route->controller_1C8))->record_10));

    return record[0] > index ? record[index + 1] : 0;
}

void route_parameter_get(RouteParameterGetTask *task)
{
    RouteParameterGetRoute *route;

    if (task == 0 || task->route_24 == 0) {
        return;
    }
    route = task->route_24;
    if (task->state_19 != 0xFE && task->state_19 != 0xFF && task->state_19 != 0 &&
        task->state_19 != 3 && !fade_layer_object_shown(route)) {
        return;
    }

    switch (task->state_19) {
    case 0: {
        s32 duration;

        if (route_record100_active(route)) {
            texture_cache_register_list(((void *)skies_host_address(route->resource_100)));
        }
        object_param_block_set_defaults(0, route);
        route->field_74 = 5;
        duration = route_parameter(route, 3);
        if (duration > 0) {
            task->duration_20 = -10000.0f + (f32)duration;
        }
        task->state_19 = 1;
        break;
    }
    case 1:
        if (route_parameter(route, 4) & 4) {
            material_set_draw_parameters(6, 128, 0, 6, 128, 1);
            route_object_draw_with_textures(route);
            material_set_draw_parameters(4, 0, 0, 7, 0, 1);
        } else {
            route_object_draw_with_textures(route);
        }
        break;
    case 0xFE:
        break;
    case 3:
    case 0xFF:
        if (route_record100_active(route)) {
            texture_cache_release_list(((void *)skies_host_address(route->resource_100)), 0);
        }
        route_task_release(task);
        break;
    }
}

/* --- 0x80104450: task of a scripted object that spins its offset rotation --- */

/*
 * scripted_offset_spinner_task: task of a scripted object that spins its offset rotation.
 *
 * Game: runs its script and motion and each frame adds parameter word 10 (signed by word 9, which
 *   also picks the axis) to one of its offset angles (+0xC0).
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void scripted_offset_spinner_task(ScriptedOffsetSpinnerTaskTask *task) {
    ScriptedOffsetSpinnerTaskRoute *route;
    s32 state;
    ScriptedOffsetSpinnerTaskControllerRecord *record;
    ScriptedOffsetSpinnerTaskControllerValues values;
    s32 mapped;

    route = task->route_24;
    state = task->state_19;

    if (state == 3) {
        goto cleanup;
    }
    if (state < 3) {
        if (state == 1) {
            goto update;
        }
        if (state >= 1) {
            goto done;
        }
        if (state >= 0) {
            goto initialize;
        }
        goto done;
    } else {
        if (state == 0xFF) {
            goto cleanup;
        }
        if (state >= 0xFF) {
            return;
        }
        return;
    }

initialize:
    if (route_record100_active(route) != 0) {
        texture_cache_register_list(((void *)skies_host_address(route->resource_100)));
    }

    if (route != 0) {
        if (route != 0) {
            object_param_block_set_defaults(0, route);
            route->field_74 = 5;
            if (route_parameter_count_at_least(route, 0xB) != 0) {
                record = ((ScriptedOffsetSpinnerTaskControllerRecord *)skies_host_address(((RouteController *)skies_host_address(route->controller_1C8))->record_10));
                values.direction = record->value_24;
                values.amount = record->value_28;
            } else {
                values.direction = 0;
                values.amount = values.direction;
            }

            if (&route->state_21C != 0) {
                switch (values.direction) {
                case 0:
                case 1:
                    mapped = 0;
                    break;
                case 2:
                case 3:
                    mapped = 1;
                    break;
                case 4:
                case 5:
                    mapped = 2;
                    break;
                default:
                    mapped = 0;
                    break;
                }
                route->state_21C = mapped;
            }

            if (&route->field_210 != 0) {
                switch (values.direction) {
                case 3:
                case 1:
                case 5:
                    values.amount = -values.amount;
                    break;
                case 0:
                case 2:
                case 4:
                    break;
                default:
                    values.amount = 0;
                    break;
                }
                route->field_210 =
                    (s32)(182.04445f * (f32)values.amount);
            }
        }

        route->field_EC = ((s32 (*)(ScriptedOffsetSpinnerTaskRoute *, s32))actor_record_motion_entry)(route, 1);
        if (route_parameter_count_at_least(route, 0xB) != 0) {
            route->field_190 = route_table_value_fraction_twin(route, 0xA);
        }
        route->field_16C = 1;
        route->field_B4 = 0.0f;
        route->field_B8 = 0.0f;
        route->field_BC = 0.0f;
        route->values_C0[0] = 0;
        route->values_C0[1] = 0;
        route->values_C0[2] = 0;
    }

    actor_script_state_create(task);
    ship_route_select_pointer(route, 2);
    task->state_19 = 1;

update:
    if (script_actor_step(route) == 0) {
        route->values_C0[route->state_21C] += route->field_210;
        fade_layer_object_shown(route);
        route_object_draw_with_textures(route);
    }
    goto done;

cleanup:
    actor_script_state_free(route);
    if (route_record100_active(route) != 0) {
        texture_cache_release_list(((void *)skies_host_address(route->resource_100)), 0);
    }
    route_task_release(task);

done:
    ;
}

/* --- 0x801046D4: task of a scripted object that spins its offset rotation, drawn plain --- */

/*
 * scripted_offset_spinner_plain_task: task of a scripted object that spins its offset rotation, drawn plain.
 *
 * Game: as scripted_offset_spinner_task without the motion, drawn without textures state.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void scripted_offset_spinner_plain_task(ScriptedOffsetSpinnerPlainTaskTask *task) {
    ScriptedOffsetSpinnerPlainTaskRoute *route;
    s32 state;
    ScriptedOffsetSpinnerTaskControllerRecord *record;
    ScriptedOffsetSpinnerTaskControllerValues values;
    s32 mapped;

    route = task->route_24;
    state = task->state_19;

    if (state == 3) {
        goto cleanup;
    }
    if (state < 3) {
        if (state == 1) {
            goto update;
        }
        if (state >= 1) {
            goto done;
        }
        if (state >= 0) {
            goto initialize;
        }
        goto done;
    } else {
        if (state == 0xFF) {
            goto cleanup;
        }
        if (state >= 0xFF) {
            return;
        }
        return;
    }

initialize:
    if (route_record100_active(route) != 0) {
        texture_cache_register_list(((void *)skies_host_address(route->resource_100)));
    }

    if (route != 0) {
        object_param_block_set_defaults(0, route);
        route->field_74 = 5;
        if (route_parameter_count_at_least(route, 0xA) != 0) {
            record = ((ScriptedOffsetSpinnerTaskControllerRecord *)skies_host_address(((RouteController *)skies_host_address(route->controller_1C8))->record_10));
            values.direction = record->value_24;
            values.amount = record->value_28;
        } else {
            values.direction = 0;
            values.amount = values.direction;
        }

        if (&route->state_21C != 0) {
            switch (values.direction) {
            case 0:
            case 1:
                mapped = 0;
                break;
            case 2:
            case 3:
                mapped = 1;
                break;
            case 4:
            case 5:
                mapped = 2;
                break;
            default:
                mapped = 0;
                break;
            }
            route->state_21C = mapped;
        }

        if (&route->field_210 != 0) {
            switch (values.direction) {
            case 3:
            case 1:
            case 5:
                values.amount = -values.amount;
                break;
            case 0:
            case 2:
            case 4:
                break;
            default:
                values.amount = 0;
                break;
            }
            route->field_210 =
                (s32)(182.04445f * (f32)values.amount);
        }
    }

    route->field_16C = 1;
    route->field_B4 = 0.0f;
    route->field_B8 = 0.0f;
    route->field_BC = 0.0f;
    route->values_C0[0] = 0;
    route->values_C0[1] = 0;
    route->values_C0[2] = 0;
    actor_script_state_create(task);
    ship_route_select_pointer(route, 0);
    task->state_19 = 1;
    task->value_20 = -1000.0f;
    route->field_176 |= 0x4000;

update:
    if (script_actor_step(route) == 0) {
        route->values_C0[route->state_21C] += route->field_210;
        if (fade_layer_object_shown(route) != 0) {
            route_object_draw_plain_wrapped(route);
        }
    }
    goto done;

cleanup:
    actor_script_state_free(route);
    if (route_record100_active(route) != 0) {
        texture_cache_release_list(((void *)skies_host_address(route->resource_100)), 0);
    }
    route_task_release(task);

done:
    ;
}

/* --- 0x8010493C: task of a scripted object that spins --- */

/*
 * scripted_spinner_task: task of a scripted object that spins.
 *
 * Game: runs its script and each frame adds parameter word 10 (signed by word 9, which also picks
 *   the axis) to one of its angles (+0x44).
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void scripted_spinner_task(ScriptedSpinnerTaskRouteTask *task) {
    ScriptedSpinnerTaskRouteObject *route;
    s32 state;
    RouteValues values;
    s32 mapped;
    RouteRecord *record;

    route = task->route_24;
    state = task->state_19;

    if (state == 3) {
        goto cleanup;
    }
    if (state < 3) {
        if (state == 1) {
            goto update;
        }
        if (state >= 1) {
            goto done;
        }
        if (state >= 0) {
            goto initialize;
        }
        goto done;
    } else {
        if (state == 0xFF) {
            goto cleanup;
        }
        if (state >= 0xFF) {
            return;
        }
        return;
    }

initialize:
    if (route_record100_active(route) != 0) {
        texture_cache_register_list(((void *)skies_host_address(route->resource_100)));
    }
    if (route != 0) {
        object_param_block_set_defaults(0, route);
        route->field_74 = 5;
        if (route_parameter_count_at_least(route, 0xA) != 0) {
            record = ((RouteRecord *)skies_host_address(((RouteController *)skies_host_address(route->controller_1C8))->record_10));
            values.mode = record->mode_24;
            values.delta = record->value_28;
        } else {
            values.mode = 0;
            values.delta = values.mode;
        }
        if (&route->mode_21C != 0) {
            switch (values.mode) {
            case 0:
            case 1:
                mapped = 0;
                break;
            case 2:
            case 3:
                mapped = 1;
                break;
            case 4:
            case 5:
                mapped = 2;
                break;
            default:
                mapped = 0;
                break;
            }
            route->mode_21C = mapped;
        }
        if (&route->field_210 != 0) {
            switch (values.mode) {
            case 3:
            case 1:
            case 5:
                values.delta = -values.delta;
                break;
            case 0:
            case 2:
            case 4:
                break;
            default:
                values.delta = 0;
                break;
            }
            route->field_210 = (s32)(182.04445f * values.delta);
        }
    }
    actor_script_state_create(task);
    ship_route_select_pointer(route, 0);
    task->field_20 = -1000.0f;
    task->state_19 = 1;

update:
    if (script_actor_step(route) != 0) {
        goto done;
    }
    route->field_44[route->mode_21C] += route->field_210;
    if (fade_layer_object_shown(route) != 0) {
        route_object_draw_plain_wrapped(route);
    }
    goto done;

cleanup:
    actor_script_state_free(route);
    if (route_record100_active(route) != 0) {
        texture_cache_release_list(((void *)skies_host_address(route->resource_100)), 0);
    }
    route_task_release(task);

done:
    ;
}

/* --- 0x80104B70: move and draw a rising particle --- */

/*
 * rising_particle_move_draw: move and draw a rising particle.
 *
 * Game: adds the velocity and the size step, steps the fade, and draws its animated model with the
 *   spawner's fade added.
 * In: the particle, the spawner's task.
 * Out: none.
 * Side effects: draws; writes the particle.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void rising_particle_move_draw(RisingParticleMoveDrawRouteObject *route, RisingParticleMoveDrawRouteSource *source) {
    f32 saved;

    if (route != 0) {
        route->value_38 += route->delta_5C;
        route->value_3C += route->delta_60;
        route->value_40 += route->delta_64;
        route->value_50 += route->delta_11C;
        route->value_54 += route->delta_120;
        route->value_58 += route->delta_124;
        route->value_1C = fade_value_add_clamped(route->value_1C, route->delta_250);
        fade_layer_object_shown(route);

        if (source != 0 && source->link_24 != 0) {
            saved = route->value_1C;
            route->value_1C += source->link_24->value_1C;
            route_object_draw_animated_model(route, route->state_21E, route->state_21D);
            route->value_1C = saved;
        } else {
            route_object_draw_animated_model(route, route->state_21E, route->state_21D);
        }
    }
}

/* --- 0x80104C7C: velocity of a rising particle from its parameters --- */

/*
 * rising_particle_axis_velocity: velocity of a rising particle from its parameters.
 *
 * Game: parameter word 10 over a divisor along the axis and sign that word 11 names (x, -x, y, -y,
 *   z, -z).
 * In: the object, output.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void rising_particle_axis_velocity(RisingParticleAxisVelocityRouteObject *route, Vec3f *output) {
    MotionRecord *record;
    u32 state;
    f32 value;

    if (route_parameter_count_at_least(route, 0xE) == 0) {
        return;
    }
    if (output == 0) {
        return;
    }

    output->x = 0.0f;
    output->y = 0.0f;
    output->z = 0.0f;
    record = ((MotionRecord *)skies_host_address(((RouteController *)skies_host_address(route->controller_1C8))->record_10));
    value = (f32)record->count_28 / 100.0f;
    state = record->index_2C + 1;

    switch (state) {
    case 0:
        break;
    case 1:
        output->x = value;
        break;
    case 2:
        output->x = -value;
        break;
    case 3:
        output->y = value;
        break;
    case 4:
        output->y = -value;
        break;
    case 5:
        output->z = value;
        break;
    case 6:
        output->z = -value;
        break;
    }
}

/* --- 0x80104D64: start a rising route particle --- */

#define RISING_PARTICLE_START_CONTROLLER(route) ((RisingParticleStartController *)HOST((route)->controller_1C8))

#define RISING_PARTICLE_START_SPEC(route) ((RisingParticleStartSpec *)HOST(RISING_PARTICLE_START_CONTROLLER(route)->spec_10))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the actor
 * (a 0x270-byte payload) keeps its retail layout, so its texture list (+0x100) and
 * field record (+0x1C8) slots hold guest addresses (guest.h), read through HOST()
 * (the record's texture list is copied into +0x100 as the guest address it is), and
 * the offsets, bytes and float after them stay at their retail offsets. In the
 * record, the parameter list (+0x10) and texture list (+0x20) are guest addresses
 * (model_data.h), its scale stays at retail +0x5C, and texture lists keep their
 * retail {entries, count} shape.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Takes the particle's texture count, switches it to the record's texture list with a
 * phase by its index, registers it, sets its fade rate (parameter word 13), fall
 * speed (word 14), offset (word 12 times the record's scale) and push vector
 * (rising_particle_axis_velocity), and jitters its start position.
 */

static inline void rising_particle_start_start(RisingParticleStartRoute *route)
{
    f32 value;
    f32 clamped;
    f32 scale;

    if (route == 0) {
        return;
    }
    route->flag_16E = 3;
    object_param_block_set_defaults(0, route);
    value = 0.0f;
    if (route_parameter_count_at_least(route, 0xE) != 0) {
        value = -1.0f + (f32)RISING_PARTICLE_START_SPEC(route)->rate_34 / 100.0f;
        clamped = value > 0.0f ? 0.0f : value;
        value = clamped < -1.0f ? -1.0f : clamped;
    }
    route->rate_1C = value;
    value = -1.0f;
    if (route_parameter_count_at_least(route, 0xE) != 0) {
        value = -(f32)RISING_PARTICLE_START_SPEC(route)->fall_38 / 100.0f;
        value = value > -0.01f ? -0.01f : value;
    }
    route->fall_250 = value;
    if (&route->offset_11C != 0 && route_has_controller(route) != 0 && route_parameter_count_at_least(route, 0xE) != 0) {
        scale = (f32)RISING_PARTICLE_START_SPEC(route)->scale_30 / 100.0f;
        route->offset_11C = scale * RISING_PARTICLE_START_CONTROLLER(route)->direction_5C;
        route->offset_120 = scale * RISING_PARTICLE_START_CONTROLLER(route)->direction_60;
        route->offset_124 = scale * RISING_PARTICLE_START_CONTROLLER(route)->direction_64;
    }
    rising_particle_axis_velocity(route, route->delta_5C);
    route->state_74 = 5;
}

void rising_particle_start(RisingParticleStartRoute *route)
{
    u32 count;
    u32 span;

    if (route == 0) {
        return;
    }
    route->count_21D = 0;
    route->phase_21E = 0;
    if (route_record100_active(route) != 0) {
        route->count_21D = ((RouteCounter *)HOST(route->resource_100))->count_04;
    }
    if (route_controller_record20_active(route) != 0) {
        route->resource_100 = RISING_PARTICLE_START_CONTROLLER(route)->resource_20;
        count = route->count_21D;
        if (count != 0) {
            span = ((RouteCounter *)HOST(RISING_PARTICLE_START_CONTROLLER(route)->resource_20))->count_04 / count;
            route->phase_21E = count * (route->index_21C % span);
        }
    }
    if (route_record100_active(route) != 0) {
        texture_cache_register_list(HOST(route->resource_100));
    }
    rising_particle_start_start(route);
    route->y_3C += 0.3f * (3.0517578e-5f * (f32)game_rand()) - 0.15f;
    route->x_38 += 0.5f * (f32)(route->index_21C & 1) - 0.25f;
    route->z_40 += 0.5f * (f32)(route->index_21C & 1) - 0.25f;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80105058: a rising route particle task --- */

/*
 * Departure from the decomp: the
 * particle's and the spawner's actors (0x270-byte payloads) keep their retail layout,
 * so the particle's texture list (+0x100) and the spawner's child table (+0x25C) are
 * guest addresses (guest.h), read through HOST(), and the particle's slot index stays
 * at retail +0x20C. The task header is the host one (task.h): the decomp's `u8
 * pad_0C[0x0D]` after the 8-byte parent pointer put the state byte at +0x1D and the
 * priority at +0x24; they are at +0x19 and +0x20, and slot 0 is at host +0x28. The
 * spawner's child table is the host array of task pointers menu_allocate_pointer_array allocates
 * (`sizeof(void *)` entries, which rising_particle_spawner_task fills and menu_release_route_tasks drains), so the
 * particle clears its entry as a pointer; the decomp's u32 view cleared half of it, at
 * the wrong index.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0 starts the particle (rising_particle_start); state 2 moves and draws it
 * (rising_particle_move_draw), sets the priority from its depth and ends once it has faded; state
 * 4/0xFF releases the texture list, clears its entry in the spawner's table and
 * destroys the task.
 */

void rising_particle_task(RisingParticleTaskTask *task) {
    RisingParticleTaskRoute *route;
    RouteFallingChildTaskOwnerRoute *owner_route;
    void **slots;
    s32 state;
    f32 height_base;

    if (task == 0) {
        return;
    }

    route = task->route_24;
    if (route == 0) {
        return;
    }

    state = task->state_19;
    if (state == 4) {
        goto state_4;
    }
    if (state < 4) {
        if (state == 1) {
            goto done;
        }
        if (state >= 1) {
            goto state_2_dispatch;
        }
        if (state >= 0) {
            goto state_0;
        }
        goto done;

state_2_dispatch:
        if (state >= 3) {
            goto done;
        }
        goto state_2;
    } else {
        if (state == 0xFF) {
            goto state_4;
        }
        if (state >= 0xFF) {
            return;
        }
        return;
    }

state_0:
    rising_particle_start(route);
    task->state_19 = 2;
    goto done;

state_2:
    {
        Vec3f output;
        f32 height;

        rising_particle_move_draw(route, task->owner_08);
        render_matrix_transform_point(0, &route->position_38, &output);
        height = output.z;
        height_base = -1000.0f;
        task->value_20 = height_base + height;
        if (route->value_1C <= -1.0f) {
            route->value_1C = -1.0f;
            task->state_19 = 4;
        }
    }
    goto done;

state_4:
    if (route_record100_active(route) != 0) {
        texture_cache_release_list(HOST(route->resource_100), 0);
    }

    if (task->owner_08 != 0) {
        owner_route = task->owner_08->route_24;
        if (owner_route != 0) {
            slots = (void **)HOST(owner_route->slots_25C);
            if (slots != 0 && route->slot_20C >= 0) {
                slots[route->slot_20C] = 0;
            }
        }
    }

    route_task_release(task);

done:
    ;
}

/* --- 0x801051A0: fade an object in and out by its gate record --- */

/*
 * gate_fade_state_step: fade an object in and out by its gate record.
 *
 * Game: state +0x168: 0 waits for the gate record to enable it and its threshold to pass, 1 fades
 *   in, 2 waits for the opposite, 3 fades out.
 * In: the object.
 * Out: none.
 * Side effects: writes the object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void gate_fade_state_step(FieldActor *object) {
    void *record;

    if (object == 0) {
        return;
    }

    record = gate_record_for_object(object);
    gate_record_decode(record, &object->enabled_1EF, &object->gate_threshold, &object->secondary);

    switch (object->phase) {
    case 0:
        if (object->enabled_1EF != 0 && route_threshold_compare_own(object, object->gate_threshold) != 0) {
            object->phase = 1;
        }
        break;
    case 1:
        if (unit_value_step_to_end(&object->fade, -0.04f) != 0) {
            object->phase = 2;
        }
        break;
    case 2:
        if (object->enabled_1EF == 0 || route_threshold_compare_own(object, object->gate_threshold) == 0) {
            object->phase = 3;
        }
        break;
    case 3:
        if (unit_value_step_to_end(&object->fade, 0.04f) != 0) {
            object->phase = 0;
        }
        break;
    }
}

/* --- 0x801052A8: task that spawns rising particles on a timer --- */

static inline s32 route_delay(RisingParticleSpawnerTaskRouteObject *route) {
    s32 delay;

    delay = 1;
    if (route_parameter_count_at_least(route, 0xE) != 0) {
        delay = 1;
        if (((RisingParticleSpawnerTaskRouteRecord *)skies_host_address(((RouteController *)skies_host_address(route->controller_1C8))->record_10))->field_24 >= 1) {
            delay = ((RisingParticleSpawnerTaskRouteRecord *)skies_host_address(((RouteController *)skies_host_address(route->controller_1C8))->record_10))->field_24;
        }
    }
    return delay;
}

/*
 * rising_particle_spawner_task: task that spawns rising particles on a timer.
 *
 * Game: sizes a pool from its speeds so that particles fill the height, then every delay
 *   (parameter word 9) spawns a rising_particle_task into the next free slot; fades by its gate
 *   record.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void rising_particle_spawner_task(RisingParticleSpawnerTaskRouteTask *task) {
    RisingParticleSpawnerTaskRouteObject *route;
    s32 delay;
    f32 value;
    f32 maximum;
    f32 minimum;
    f32 clamped;
    RisingParticleSpawnerTaskRouteTask *child;
    s32 index;
    u8 previous_active;

    if (task == 0) {
        return;
    }
    route = task->route_24;
    if (route == 0) {
        return;
    }

    switch (task->state_19) {
    case 0:
        delay = 0;
        if (route_parameter_count_at_least(route, 0xE) != 0) {
            delay = route_delay(route);

            maximum = 0.0f;
            if (route_parameter_count_at_least(route, 0xE) != 0) {
                maximum = -1.0f + (f32)((RisingParticleSpawnerTaskRouteRecord *)skies_host_address(((RouteController *)skies_host_address(route->controller_1C8))->record_10))->field_34 / 100.0f;
                clamped = maximum > 0.0f ? 0.0f : maximum;
                maximum = clamped < -1.0f ? -1.0f : clamped;
            }

            minimum = -1.0f;
            if (route_parameter_count_at_least(route, 0xE) != 0) {
                minimum = -(f32)((RisingParticleSpawnerTaskRouteRecord *)skies_host_address(((RouteController *)skies_host_address(route->controller_1C8))->record_10))->field_38 / 100.0f;
                minimum = minimum > -0.01f ? -0.01f : minimum;
            }

            value = (-1.0f - maximum) / minimum;
            value = (f32)fn_8026216C(value);
            delay = (s32)(f32)fn_8026216C((2.0f + value) / (f32)delay);
        }
        route->count_210 = delay;
        route->tasks_25C = skies_guest_address((RisingParticleSpawnerTaskRouteTask **)menu_allocate_pointer_array(route->count_210));
        route->index_20C = 0;
        route->value_1C = 0.0f;
        if (route->count_210 <= 0) {
            task->state_19 = 2;
            return;
        }

        delay = route_delay(route);
        route->timer_180 = delay;
        task->state_19 = 1;
        /* fall through */
    case 1:
        gate_fade_state_step(route);
        index = route->timer_180;
        if (index > 0) {
            index--;
        }
        route->timer_180 = index;
        if (index > 0) {
            return;
        }

        if (route->index_20C >= route->count_210) {
            route->index_20C = 0;
        }
        if (route->tasks_25C != 0 &&
            ((RisingParticleSpawnerTaskRouteTask **)skies_host_address(route->tasks_25C))[route->index_20C] == 0 &&
            route->count_210 > 0) {
            child = route_task_spawn_with_object(task, (void *)rising_particle_task,
                                route->selector_178, ((RouteController *)skies_host_address(route->controller_1C8)));
            if (child != 0 && child->route_24 != 0) {
                ((RisingParticleSpawnerTaskRouteTask **)skies_host_address(route->tasks_25C))[route->index_20C] = child;
                previous_active = route->active_21C;
                route->active_21C = previous_active + 1;
                child->route_24->active_21C = previous_active;
                index = route->index_20C;
                route->index_20C = index + 1;
                child->route_24->index_20C = index;
            }
        }
        delay = route_delay(route);
        route->timer_180 = delay;
        return;

    case 3:
    case 0xFF:
        menu_release_route_tasks(((RisingParticleSpawnerTaskRouteTask **)skies_host_address(route->tasks_25C)), route->count_210);
        menu_free_optional_block(((RisingParticleSpawnerTaskRouteTask **)skies_host_address(route->tasks_25C)));
        route->tasks_25C = 0;
        route->index_20C = 0;
        route->count_210 = 0;
        route_task_release(task);
        break;
    case 4:
    default:
        break;
    }
}

/* --- 0x80105660: run a paused actor's animation and timer --- */

/*
 * route_actor_animated_pause_step: run a paused actor's animation and timer.
 *
 * Game: steps the script, draws with the texture animation advancing or held by parameter word 20,
 *   and counts the pause timer.
 * In: the actor.
 * Out: 1 when the pause is over.
 * Side effects: writes the object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 route_actor_animated_pause_step(FieldActor* route)
{
    s32 state;
    s32 condition;
    s32 timer;
    s32 result;

    result = 1;
    if (route != 0 && route->anim != 0) {
        result = 0;
        if (script_actor_step(route) == 0) {
            condition = 1;
            if (route != 0) {
                state = 0;
                if (route_parameter_count_at_least(route, 21) != 0) {
                    state = 0;
                    if (route_parameter_count_above(route, 19) != 0) {
                        state = ((RouteActorAnimatedPauseStepRouteControllerRecord *)skies_host_address(((RouteActorAnimatedPauseStepRouteController *)skies_host_address(route->input))->record_10))->state_50;
                    }
                }
                condition = state == 0;
                if (condition == 0) {
                    condition = ((RouteActorAnimatedPauseStepRouteAnimState *)skies_host_address(route->anim))->wrapped_08 != 0;
                }
            }
            if (condition != 0) {
                route_update_detailed_draw_and_advance(route);
            } else {
                route_update_detailed_draw_and_animate(route);
            }

            if (route->mode_198 != 0) {
                route->step_190 = 0.0f;
            }

            timer = route->timer;
            if (timer > 0) {
                timer--;
            }
            route->timer = timer;
            if (timer > 0) {
                if (route->mode_198 == 0 && route->current_E8 != 0) {
                    goto finish;
                }

                condition = 1;
                if (route != 0) {
                    state = 0;
                    if (route_parameter_count_at_least(route, 21) != 0) {
                        state = 0;
                        if (route_parameter_count_above(route, 19) != 0) {
                            state = ((RouteActorAnimatedPauseStepRouteControllerRecord *)skies_host_address(((RouteActorAnimatedPauseStepRouteController *)skies_host_address(route->input))->record_10))->state_50;
                        }
                    }
                    condition = state == 0;
                    if (condition == 0) {
                        condition = ((RouteActorAnimatedPauseStepRouteAnimState *)skies_host_address(route->anim))->wrapped_08 != 0;
                    }
                }
                if (condition == 0) {
                    goto finish;
                }
            }
            result = 1;
        }
    }

finish:
    return result;
}

/* --- 0x80105800: route patrol task, looping-motion form --- */

#define ROUTE_PATROL_TASK_CONTAINER(record) ((Route5800Container *)HOST((record)->container_1C8))

#define ROUTE_PATROL_TASK_DATA(record) ((Route5800Data *)HOST(ROUTE_PATROL_TASK_CONTAINER(record)->data_10))

#define ROUTE_PATROL_TASK_ANIMATION(record) ((Route5800Animation *)HOST((record)->animation_1B0))

/*
 * Departure from the decomp: the route (the task's 0x270-byte actor payload) keeps its retail layout, so its
 * route (+0xEC), texture list (+0x100), slot allocation (+0x1AC), animation state
 * (+0x1B0) and field record (+0x1C8) slots hold guest addresses (guest.h), as do the
 * record's parameter list (+0x10) and texture list (+0x20) (model_data.h); the
 * decomp's 8-byte pointers moved every field after +0xEC. The +0xEC route is
 * actor_record_motion_entry's u32 chunk entry, stored as it comes back (its definition returns u32).
 * The texture lists go to texture_cache_register_list/texture_cache_release_list and the previous one to route_object_start_texture_animation
 * as host pointers; the parameter table handed to route_object_start_texture_animation is a host pointer into
 * the record's parameter list. The animation state keeps the view the decomp declares.
 * The task's slot 0 is at host +0x28 (task.h), where the declaration puts it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0 picks the texture list, places the route at its start point (route_object_start_texture_animation;
 * state 6 on failure), creates the script state and installs move handler 3 or 4
 * (parameter 19), then sets the route, speed (parameter 8), motion mode and the initial
 * wait (parameter word 0x2C). State 2 restarts the motion (repeat count from word
 * 0x30); state 3 advances it (route_actor_animated_pause_step) into a new loop or the wait; state 4 counts
 * the wait down, looping the motion when parameter word 0x34 asks. States 5/0xFF
 * release the script state, animation state, slot and texture list and end the task;
 * state 6 runs route_object_draw_plain_wrapped.
 */

static inline u32 route_step(Route5800Record *record)
{
    u32 step = 0;
    if (route_parameter_count_at_least(record, 0x15) != 0) {
        step = 0;
        if (route_parameter_count_above(record, 0x13) != 0) step = ROUTE_PATROL_TASK_DATA(record)->step_50;
    }
    return step;
}
static inline s32 route_kind(Route5800Record *record)
{
    s32 kind = 0;
    if (route_parameter_count_at_least(record, 0x15) != 0) {
        kind = 0;
        switch (ROUTE_PATROL_TASK_DATA(record)->kind_28) {
        case 0:
            break;
        case 1:
            kind = 2;
            break;
        case 2:
            kind = 3;
            break;
        case 3:
            kind = 4;
            break;
        case 4:
            kind = 1;
            break;
        }
    }
    return kind;
}
static inline s32 route_duration(Route5800Record *record)
{
    s32 duration = 0;
    if (route_parameter_count_at_least(record, 0x15) != 0) duration = ROUTE_PATROL_TASK_DATA(record)->duration_2C;
    return duration;
}
static inline s32 route_repeat(Route5800Record *record)
{
    s32 duration = 0;
    if (route_parameter_count_at_least(record, 0x15) != 0) duration = ROUTE_PATROL_TASK_DATA(record)->repeat_30;
    return duration;
}
static inline f32 route_patrol_task_route_speed(Route5800Record *record)
{
    f32 speed = 0.0f;
    if (route_parameter_count_at_least(record, 0x15) != 0) speed = route_table_value_fraction_twin(record, 8);
    return speed;
}
static inline s32 route_advance(Route5800Record *record)
{
    s32 advance = 0;
    if (route_parameter_count_at_least(record, 0x15) != 0) {
        if (ROUTE_PATROL_TASK_DATA(record)->advance_34 != 0) advance = 1;
    }
    return advance;
}
static inline s32 wait_elapsed(Route5800Record *record)
{
    s32 result = 1;
    s32 timer;
    if (record != 0) {
        result = 0;
        if (script_actor_step(record) == 0) {
            if (route_advance(record)) route_update_detailed_draw_and_advance(record);
            timer = record->timer_180;
            if (timer > 0) timer--;
            record->timer_180 = timer;
            if (timer <= 0) result = 1;
        }
    }
    return result;
}

static inline void route_restart(Route5800Record *record)
{
    if (record != 0) {
        record->value_18C = 0.0f;
        record->value_198 = 0;
        route_object_restart_frame_animation(record, 0);
        record->value_190 = route_patrol_task_route_speed(record);
        record->timer_180 = route_repeat(record);
    }
}
static inline void *route_resource(Route5800Record *record)
{
    void *resource = 0;
    if (record != 0) {
        if (route_controller_record20_active(record) != 0) {
            resource = HOST(ROUTE_PATROL_TASK_CONTAINER(record)->resource_20);
        } else {
            resource = HOST(record->resource_100);
        }
    }
    return resource;
}
static inline void route_point(Route5800Record *record, Route5800Point *point)
{
    if (point != 0) {
        if (route_parameter_count_above(record, 0x11) != 0 && route_parameter_count_above(record, 0x12) != 0) {
            Route5800Data *data;

            data = ROUTE_PATROL_TASK_DATA(record);
            point->x = data->point_x_48;
            point->y = data->point_y_4C;
        } else {
            point->x = 0;
            point->y = 0;
        }
    }
}
void route_patrol_task(Route5800Task *task)
{
    Route5800Record *record;
    Route5800Point point;
    s32 parameter;
    s32 step;
    void *table;
    void *resource;
    s32 result;

    if (task == 0) {
        return;
    }
    record = task->record_24;
    if (record == 0) {
        return;
    }
    switch (task->state_19) {
    case 0:
        resource = HOST(record->resource_100);
        record->resource_100 = GUEST(route_resource(record));
        if (route_record100_active(record) != 0) {
            texture_cache_register_list(HOST(record->resource_100));
        }
        result = 0;
        if (record != 0) {
            route_point(record, &point);
            parameter = 0;
            if (route_parameter_count_at_least(record, 0x15) != 0) {
                parameter = 0;
                if (route_parameter_count_above(record, 0x14) != 0) {
                    parameter = ROUTE_PATROL_TASK_DATA(record)->frame_00 - 0x14;
                }
            }
            step = 0;
            if (route_parameter_count_at_least(record, 0x15) != 0) {
                step = 0;
                if (route_parameter_count_above(record, 0x13) != 0) {
                    step = ROUTE_PATROL_TASK_DATA(record)->step_50;
                }
            }
            table = 0;
            if (route_parameter_count_at_least(record, 0x15) != 0) {
                table = 0;
                if (route_parameter_count_above(record, 0x14) != 0) {
                    table = &ROUTE_PATROL_TASK_DATA(record)->table_54;
                }
            }
            result = route_object_start_texture_animation(record, &point, parameter, step, table,
                                 resource);
        }
        if (result == 0) task->state_19 = 6;
        actor_script_state_create(task);
        if (task->state_19 == 6) {
            break;
        }
        if (route_step(record) == 0) ship_route_select_pointer(record, 3);
        else ship_route_select_pointer(record, 4);
        record->handle_EC = actor_record_motion_entry(record, 1);
        record->value_190 = 0.0f;
        record->half_16E = (s16)route_kind(record);
        record->timer_180 = route_duration(record);
        if (record->timer_180 > 0) {
            if (wait_elapsed(record)) task->state_19 = 2;
            else task->state_19 = 4;
            break;
        }
        task->state_19 = 2;
        /* fall through */
    case 2:
        route_restart(record);
        task->state_19 = 3;
        /* fall through */
    case 3:
        if (route_actor_animated_pause_step(record) != 0) task->state_19 = record->timer_180 <= 0 ? 2 : 4;
        break;
    case 4:
        if (wait_elapsed(record)) task->state_19 = 2;
        break;
    case 5:
    case 0xFF:
        actor_script_state_free(record);
        if (record != 0) {
            if (record->animation_1B0 != 0) {
                ROUTE_PATROL_TASK_ANIMATION(record)->value_04 = 0;
                texture_slot_free_allocation(ROUTE_PATROL_TASK_ANIMATION(record));
                record->animation_1B0 = 0;
            }
            if (record->resource_1AC != 0) {
                texture_slot_release(((const char *)&uv_manager), HOST(record->resource_1AC));
                record->resource_1AC = 0;
            }
        }
        if (route_record100_active(record) != 0) {
            texture_cache_release_list(HOST(record->resource_100), 0);
        }
        route_task_release(task);
        break;
    case 6:
        route_object_draw_plain_wrapped(record);
        break;
    case 0xFE:
        break;
    }
}

/* --- 0x80105DD0: route wander task with a resumable motion --- */

#define ROUTE_WANDER_RESUMABLE_TASK_CONTAINER(record) ((Route5800Container *)HOST((record)->container_1C8))

#define ROUTE_WANDER_RESUMABLE_TASK_DATA(record) ((Data *)HOST(ROUTE_WANDER_RESUMABLE_TASK_CONTAINER(record)->data_10))

#define ROUTE_WANDER_RESUMABLE_TASK_ANIMATION(record) ((Animation *)HOST((record)->animation_1B0))

/*
 * Departure from the decomp: the route (the task's 0x270-byte actor payload) keeps its retail layout, so its
 * route (+0xEC), texture list (+0x100), slot allocation (+0x1AC), animation state
 * (+0x1B0) and field record (+0x1C8) slots hold guest addresses (guest.h), as do the
 * record's parameter list (+0x10) and texture list (+0x20) (model_data.h); the
 * decomp's 8-byte pointers moved every field after +0xEC. The +0xEC route is
 * actor_record_motion_entry's u32 chunk entry, stored as it comes back (its definition returns u32).
 * The texture lists go to texture_cache_register_list/texture_cache_release_list and the previous one to route_object_start_texture_animation
 * as host pointers; the parameter table handed to route_object_start_texture_animation is a host pointer into
 * the record's parameter list, kept in a pointer local instead of the decomp's s32.
 * The animation state keeps the view the decomp declares. The task's slot 0 is at host
 * +0x28 (task.h), where the declaration puts it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0 picks the texture list, places the route at its start point (route_object_start_texture_animation;
 * state 9 on failure), creates the script state, installs move handler 4 and sets the
 * route, speed (parameter 8) and motion mode. States 1/2 and 6/7 wait a non-negative
 * time from parameter word 0x2C (7 also loops the motion), then randomly move on
 * (state 3) or wait again. States 3..5 run the motion once, saving its frame
 * (+0x250, +0x1FC) while the script holds it and resuming from it. States 8/0xFF
 * release the script state, animation state, slot and texture list and end the task;
 * state 9 runs route_object_draw_plain_wrapped.
 */

void route_wander_resumable_task(Task *task)
{
    s32 duration;
    s32 kind;
    s32 frame;
    s32 state;
    s32 step;
    s32 result;
    f32 value;
    Data *data;
    Route5800Point point;
    s32 route_value;
    Record *record;
    void *original_resource;
    void *route_table;

    if (task == 0) {
        goto done;
    }
    record = task->record_24;
    if (record == 0) {
        goto done;
    }

    state = task->state_19;
    if (state == 6) goto state_6;
    if (state >= 6) goto state_ge_6;
    if (state == 2) goto state_2;
    if (state >= 2) goto state_ge_2;
    if (state == 0) goto state_0;
    if (state >= 0) goto state_1;
    goto done;

state_ge_2:
    if (state == 4) goto state_4;
    if (state >= 4) goto state_5;
    goto state_3;

state_ge_6:
    if (state == 0xFE) goto done;
    if (state < 0xFE) {
        if (state == 9) goto state_9;
        if (state >= 9) goto done;
        if (state >= 8) goto cleanup;
        goto state_7;
    }
    if (state >= 0x100) goto done;
    goto cleanup;

state_0:
    original_resource = HOST(record->resource_100);
    {
        void *active_resource = 0;

        if (record != 0) {
            if (route_controller_record20_active(record) != 0) {
                active_resource = HOST(ROUTE_WANDER_RESUMABLE_TASK_CONTAINER(record)->resource_20);
            } else {
                active_resource = HOST(record->resource_100);
            }
        }
        record->resource_100 = GUEST(active_resource);
    }
    if (route_record100_active(record) != 0) {
        texture_cache_register_list(HOST(record->resource_100));
    }

    result = 0;
    if (record != 0) {
        if (&point != 0) {
            if (route_parameter_count_above(record, 0x0B) != 0 &&
                route_parameter_count_above(record, 0x0C) != 0) {
                data = ROUTE_WANDER_RESUMABLE_TASK_DATA(record);
                point.x = data->point_x_30;
                point.y = data->point_y_34;
            } else {
                point.x = 0;
                point.y = 0;
            }
        }
        frame = 0;
        if (route_parameter_count_at_least(record, 0x0F) != 0) {
            frame = 0;
            if (route_parameter_count_above(record, 0x0E) != 0) {
                frame = ROUTE_WANDER_RESUMABLE_TASK_DATA(record)->frame_00 - 0x0E;
            }
        }
        step = 0;
        if (route_parameter_count_at_least(record, 0x0F) != 0) {
            step = 0;
            if (route_parameter_count_above(record, 0x0D) != 0) {
                step = ROUTE_WANDER_RESUMABLE_TASK_DATA(record)->step_38;
            }
        }
        route_table = 0;
        if (route_parameter_count_at_least(record, 0x0F) != 0) {
            route_table = 0;
            if (route_parameter_count_above(record, 0x0E) != 0) {
                route_table = &ROUTE_WANDER_RESUMABLE_TASK_DATA(record)->table_3C;
            }
        }
        result = route_object_start_texture_animation(record, &point, frame, step, route_table,
                             original_resource);
    }
    task->state_19 = result == 1 ? 1 : 9;
    actor_script_state_create(task);
    if (task->state_19 == 9) goto done;

    record->value_250 = 0.0f;
    record->value_1FC = 0;
    ship_route_select_pointer(record, 4);
    record->resource_EC = actor_record_motion_entry(record, 1);
    value = 0.0f;
    if (route_parameter_count_at_least(record, 0x0F) != 0) {
        value = route_table_value_fraction_twin(record, 8);
    }
    record->value_190 = value;

    {
        kind = 0;

        if (route_parameter_count_at_least(record, 0x0F) != 0) {
            data = ROUTE_WANDER_RESUMABLE_TASK_DATA(record);
            kind = 0;
            switch (data->kind_28) {
            case 0: break;
            case 1: kind = 2; break;
            case 2: kind = 3; break;
            case 3: kind = 4; break;
            case 4: kind = 1; break;
            default: break;
            }
        }
        record->kind_16E = kind;
    }
state_1:
    {
        route_value = 0;

        if (route_parameter_count_at_least(record, 0x0F) != 0) {
            route_value = 0;
            if (route_parameter_count_above(record, 0x0A) != 0) {
                duration = ROUTE_WANDER_RESUMABLE_TASK_DATA(record)->duration_2C;
                route_value = duration < 0 ? 0 : duration;
            }
        }
        record->timer_180 = route_value;
    }
    task->state_19 = 2;

state_2:
    {
    s32 countdown;
    f32 random_value;
    if (script_actor_step(record) != 0) goto done;
    countdown = record->timer_180;
    if (countdown > 0) countdown--;
    record->timer_180 = countdown;
    if (countdown > 0) goto done;
    random_value = 3.0517578e-5f * (f32)game_rand();
    if (random_value < 0.5f) {
        task->state_19 = 3;
        goto done;
    }
    task->state_19 = 1;
    goto done;
    }

state_3:
    if (record != 0) {
        if (record != 0) {
            record->value_18C = 0.0f;
            record->value_198 = 0;
            route_object_restart_frame_animation(record, 0);
        }
        value = 0.0f;
        if (route_parameter_count_at_least(record, 0x0F) != 0) {
            value = route_table_value_fraction_twin(record, 8);
        }
        record->value_190 = value;
    }
    task->state_19 = 4;

state_4:
    if (script_actor_step(record) != 0) goto done;
    if (record != 0) {
        record->value_250 = record->value_18C;
        if (record->animation_1B0 != 0) {
            record->value_1FC = ROUTE_WANDER_RESUMABLE_TASK_ANIMATION(record)->value_0C;
        }
    }
    route_update_detailed_draw_and_animate(record);
    if (ROUTE_WANDER_RESUMABLE_TASK_ANIMATION(record)->state_08 == 0 && record->value_198 == 1) {
        record->value_198 = 0;
    }
    if (ROUTE_WANDER_RESUMABLE_TASK_ANIMATION(record)->state_08 != 1) goto done;
    if (record != 0) {
        record->value_18C = record->value_250;
        route_object_restart_frame_animation(record, record->value_1FC);
    }
    task->state_19 = 5;
    goto done;

state_5:
    if (record != 0) {
        record->value_198 = 0;
        record->value_190 = 0.0f;
    }
    task->state_19 = 6;

state_6:
    {
        route_value = 0;

        if (route_parameter_count_at_least(record, 0x0F) != 0) {
            route_value = 0;
            if (route_parameter_count_above(record, 0x0A) != 0) {
                duration = ROUTE_WANDER_RESUMABLE_TASK_DATA(record)->duration_2C;
                route_value = duration < 0 ? 0 : duration;
            }
        }
        record->timer_180 = route_value;
    }
    task->state_19 = 7;

state_7:
    {
    s32 countdown;
    f32 random_value;
    if (script_actor_step(record) != 0) goto done;
    route_update_detailed_draw_and_advance(record);
    countdown = record->timer_180;
    if (countdown > 0) countdown--;
    record->timer_180 = countdown;
    if (countdown > 0) goto done;
    random_value = 3.0517578e-5f * (f32)game_rand();
    if (random_value < 0.5f) {
        task->state_19 = 3;
        goto done;
    }
    task->state_19 = 6;
    goto done;
    }

cleanup:
    actor_script_state_free(record);
    if (record != 0) {
        if (record->animation_1B0 != 0) {
            ROUTE_WANDER_RESUMABLE_TASK_ANIMATION(record)->value_04 = 0;
            texture_slot_free_allocation(ROUTE_WANDER_RESUMABLE_TASK_ANIMATION(record));
            record->animation_1B0 = 0;
        }
        if (record->resource_1AC != 0) {
            texture_slot_release(((const char *)&uv_manager), HOST(record->resource_1AC));
            record->resource_1AC = 0;
        }
    }
    if (route_record100_active(record) != 0) {
        texture_cache_release_list(HOST(record->resource_100), 0);
    }
    route_task_release(task);
    goto done;

state_9:
    route_object_draw_plain_wrapped(record);

done:
    ;
}

/* --- 0x80106428: route idle/wander task --- */

#define ROUTE_IDLE_WANDER_TASK_CONTAINER(record) ((Route5800Container *)HOST((record)->container_1C8))

#define ROUTE_IDLE_WANDER_TASK_DATA(record) ((Data *)HOST(ROUTE_IDLE_WANDER_TASK_CONTAINER(record)->data_10))

#define ROUTE_IDLE_WANDER_TASK_ANIMATION(record) ((Route5800Animation *)HOST((record)->animation_1B0))

/*
 * Departure from the decomp: the route (the
 * task's 0x270-byte actor payload) keeps its retail layout, so its route (+0xEC),
 * texture list (+0x100), slot allocation (+0x1AC), animation state (+0x1B0) and field
 * record (+0x1C8) slots hold guest addresses (guest.h), as do the record's parameter
 * list (+0x10) and texture list (+0x20) (model_data.h); the decomp's 8-byte pointers
 * moved every field after +0xEC. The +0xEC route is actor_record_motion_entry's u32 chunk entry,
 * stored as it comes back (its definition returns u32). The texture lists go to
 * texture_cache_register_list/texture_cache_release_list and the previous one to route_object_start_texture_animation as host pointers; the
 * parameter table handed to route_object_start_texture_animation is a host pointer into the record's parameter
 * list, kept in a pointer local instead of the decomp's s32. The animation state keeps
 * the view the decomp declares. The task's slot 0 is at host +0x28 (task.h), where the
 * declaration puts it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0 picks the texture list, places the route at its start point (route_object_start_texture_animation;
 * state 6 on failure), creates the script state, installs move handler 4 and sets the
 * route, speed (parameter 8) and motion mode. States 1/2 wait a non-negative time from
 * parameter word 0x2C, then randomly move on (state 3) or wait again; states 3/4 run
 * the motion once and go back to waiting. States 5/0xFF release the script state,
 * animation state, slot and texture list and end the task; state 6 runs route_object_draw_plain_wrapped.
 */

void route_idle_wander_task(RouteIdleWanderTaskTask *task) {
    Route5800Record *record;
    Route5800Point point;
    s32 parameter;
    s32 step;
    void *table;
    s32 random;
    s32 duration;
    void *resource;
    void *new_resource;
    s32 result;
    f32 saved;

    if (task == 0) {
        goto done;
    }
    record = task->record_24;
    if (record == 0) {
        goto done;
    }
    switch (task->state_19) {
    case 0:
        goto state_0;
    case 1:
        goto state_1;
    case 2:
        goto state_2;
    case 3:
        goto state_3;
    case 4:
        goto state_4;
    case 5:
        goto cleanup;
    case 6:
        goto state_6;
    case 0xFF:
        goto cleanup;
    case 0xFE:
    default:
        goto done;
    }

state_0:
    resource = HOST(record->resource_100);
    new_resource = 0;
    if (record != 0) {
        if (route_controller_record20_active(record) != 0) {
            new_resource = HOST(ROUTE_IDLE_WANDER_TASK_CONTAINER(record)->resource_20);
        } else {
            new_resource = HOST(record->resource_100);
        }
    }
    record->resource_100 = GUEST(new_resource);
    if (route_record100_active(record) != 0) {
        texture_cache_register_list(HOST(record->resource_100));
    }
    result = 0;
    if (record != 0) {
        if (&point != 0) {
            if (route_parameter_count_above(record, 0x0B) != 0 && route_parameter_count_above(record, 0x0C) != 0) {
                Data *point_data;

                point_data = ROUTE_IDLE_WANDER_TASK_DATA(record);
                point.x = point_data->point_x_30;
                point.y = point_data->point_y_34;
            } else {
                point.x = 0;
                point.y = 0;
            }
        }
        parameter = 0;
        if (route_parameter_count_at_least(record, 0x0F) != 0) {
            parameter = 0;
            if (route_parameter_count_above(record, 0x0E) != 0) {
                parameter = ROUTE_IDLE_WANDER_TASK_DATA(record)->frame_00 - 0x0E;
            }
        }
        step = 0;
        if (route_parameter_count_at_least(record, 0x0F) != 0) {
            step = 0;
            if (route_parameter_count_above(record, 0x0D) != 0) {
                step = ROUTE_IDLE_WANDER_TASK_DATA(record)->step_38;
            }
        }
        table = 0;
        if (route_parameter_count_at_least(record, 0x0F) != 0) {
            table = 0;
            if (route_parameter_count_above(record, 0x0E) != 0) {
                table = (u8 *)ROUTE_IDLE_WANDER_TASK_DATA(record) + 0x3C;
            }
        }
        result = route_object_start_texture_animation(record, &point, parameter, step, table,
                             resource);
    }
    task->state_19 = (result == 1) ? 1 : 6;
    actor_script_state_create(task);
    if (task->state_19 == 6) {
        goto done;
    }
    ship_route_select_pointer(record, 4);
    record->handle_EC = actor_record_motion_entry(record, 1);
    saved = 0.0f;
    if (route_parameter_count_at_least(record, 0x0F) != 0) {
        saved = route_table_value_fraction_twin(record, 0x08);
    }
    record->value_190 = saved;
    parameter = 0;
    if (route_parameter_count_at_least(record, 0x0F) != 0) {
        parameter = 0;
        switch (ROUTE_IDLE_WANDER_TASK_DATA(record)->kind_28) {
        case 0:
            break;
        case 1:
            parameter = 2;
            break;
        case 2:
            parameter = 3;
            break;
        case 3:
            parameter = 4;
            break;
        case 4:
            parameter = 1;
            break;
        }
    }
    record->half_16E = (s16)parameter;

state_1:
    random = 0;
    if (route_parameter_count_at_least(record, 0x0F) != 0) {
        random = 0;
        if (route_parameter_count_above(record, 0x0A) != 0) {
            duration = ROUTE_IDLE_WANDER_TASK_DATA(record)->duration_2C;
            random = duration < 0 ? 0 : duration;
        }
    }
    record->timer_180 = random;
    task->state_19 = 2;

state_2:
    if (script_actor_step(record) == 0) {
        random = record->timer_180;
        if (random > 0) {
            random -= 1;
        }
        record->timer_180 = random;
        if (random <= 0) {
            saved = 3.0517578e-5f * (f32)game_rand();
            if (saved < 0.5f) {
                task->state_19 = 3;
            } else {
                task->state_19 = 1;
            }
        }
    }
    goto done;

state_3:
    if (record != 0) {
        if (record != 0) {
            record->value_18C = 0.0f;
            record->value_198 = 0;
            route_object_restart_frame_animation(record, 0);
        }
        saved = 0.0f;
        if (route_parameter_count_at_least(record, 0x0F) != 0) {
            saved = route_table_value_fraction_twin(record, 0x08);
        }
        record->value_190 = saved;
    }
    task->state_19 = 4;

state_4:
    if (script_actor_step(record) == 0) {
        route_update_detailed_draw_and_animate(record);
        if (ROUTE_IDLE_WANDER_TASK_ANIMATION(record)->state_08 == 1) {
            task->state_19 = 1;
        }
    }
    goto done;

cleanup:
    actor_script_state_free(record);
    if (record != 0) {
        if (record->animation_1B0 != 0) {
            ROUTE_IDLE_WANDER_TASK_ANIMATION(record)->value_04 = 0;
            texture_slot_free_allocation(ROUTE_IDLE_WANDER_TASK_ANIMATION(record));
            record->animation_1B0 = 0;
        }
        if (record->resource_1AC != 0) {
            texture_slot_release(((const char *)&uv_manager), HOST(record->resource_1AC));
            record->resource_1AC = 0;
        }
    }
    if (route_record100_active(record) != 0) {
        texture_cache_release_list(HOST(record->resource_100), 0);
    }
    route_task_release(task);
    goto done;

state_6:
    route_object_draw_plain_wrapped(record);

done:
    ;
}

/* --- 0x8010690C: delayed sound task --- */

/*
 * Departure from the decomp: the route (the task's
 * 0x270-byte actor payload) keeps its retail layout; its +0x20C is the sound priority
 * route_idle_wander_task_twin stores there (a u32, passed to sound_effect_play as its s32 priority), not an
 * address, so it is a u32 instead of the decomp's `void *`, which moved +0x210/+0x214.
 * The task's slot 0 is at host +0x28 (task.h), where the declaration puts it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * In state 0, counts +0x180 down; once it is spent, plays the sound (sound_effect_play with
 * +0x20C, and the bytes of +0x210 and +0x214) and ends the task (task_flag_finished_set).
 */

void delayed_sound_task(DelayedSoundTaskObject *object) {
    DelayedSoundTaskInner *inner;
    int count;

    if (object == 0) return;
    inner = object->inner24;
    if (inner == 0) return;
    switch (object->state19) {
    case 0:
        count = inner->counter180;
        if (count > 0) {
            if (count > 0) count--;
            inner->counter180 = count;
        } else {
            ((void (*)(int, s8, s8))sound_effect_play)((int)inner->sound_priority_20C, (s8)inner->sound_index_210, (s8)inner->sound_sequence_214);
            task_flag_finished_set(object);
        }
        break;
    case 0xFE:
        break;
    }
}

/* --- 0x8010699C: route idle/wander task --- */

#define ROUTE_IDLE_WANDER_TASK_TWIN_CONTROLLER(route) ((RouteIdleWanderTaskTwinRouteController *)HOST((route)->controller_1C8))

#define ROUTE_IDLE_WANDER_TASK_TWIN_PARAMS(route) ((RouteDescriptor *)HOST(ROUTE_IDLE_WANDER_TASK_TWIN_CONTROLLER(route)->record_10))

/*
 * Departure from the decomp: the actor (the
 * task's 0x270-byte payload) keeps its retail layout, so its +0xEC route handle,
 * +0x100 texture list, +0x1AC slot allocation, +0x1B0 animation state and +0x1C8
 * field record slots are guest addresses (guest.h), as are the record's parameter
 * list (+0x10) and resource (+0x20). The +0xEC handle is actor_record_motion_entry's u32 chunk
 * entry, stored as it comes back. The +0x4C parameter table handed to route_object_start_texture_animation
 * is a host pointer into the record's parameter list (the decomp built it as an s32).
 * The task's slot 0 is at host +0x28, as the host header (task.h) has it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0 picks the texture list (the record's when route_controller_record20_active says so), installs the
 * first route point (route_object_start_texture_animation) and resets the script state; state 1 sets the move
 * mode, route handle, speed and motion mode and a non-negative wait from parameter
 * word 4; state 2 counts it down and randomly spawns a delayed_sound_task child (state 3,
 * which passes it parameter words 6..9) or waits again; state 4 advances the
 * motion until done; states 5/0xFF release the script state, animation state and
 * slot and end the task; state 6 runs route_object_draw_plain_wrapped.
 */

void route_idle_wander_task_twin(RouteIdleWanderTaskTwinRouteTask *task) {
    RouteIdleWanderTaskTwinRouteObject *route;
    Route5800Point point;
    void *table;
    s32 step;
    s32 parameter;
    s32 duration;
    void *resource;
    void *new_resource;
    s32 result;
    s32 mode;
    f32 saved;

    if (task == 0) {
        return;
    }
    route = task->route_24;
    if (route == 0) {
        return;
    }

    switch (task->state_19) {
    case 0:
        goto state_0;
    case 1:
        goto state_1;
    case 2:
        goto state_2;
    case 3:
        goto state_3;
    case 4:
        goto state_4;
    case 5:
    case 0xFF:
        goto state_5;
    case 6:
        goto state_6;
    case 0xFE:
    default:
        goto done;
    }

state_0:
    resource = HOST(route->resource_100);
    new_resource = 0;
    if (route != 0) {
        if (route_controller_record20_active(route) != 0) {
            new_resource = HOST(ROUTE_IDLE_WANDER_TASK_TWIN_CONTROLLER(route)->field_20);
        } else {
            new_resource = HOST(route->resource_100);
        }
    }
    route->resource_100 = GUEST(new_resource);
    if (route_record100_active(route) != 0) {
        texture_cache_register_list(HOST(route->resource_100));
    }

    result = 0;
    if (route != 0) {
        if (&point != 0) {
            if (route_parameter_count_above(route, 0x0F) != 0 &&
                route_parameter_count_above(route, 0x10) != 0) {
                RouteDescriptor *point_descriptor;

                point_descriptor = ROUTE_IDLE_WANDER_TASK_TWIN_PARAMS(route);
                point.x = point_descriptor->field_40;
                point.y = point_descriptor->field_44;
            } else {
                point.x = 0;
                point.y = 0;
            }
        }

        parameter = 0;
        if (route_parameter_count_at_least(route, 0x13) != 0) {
            parameter = 0;
            if (route_parameter_count_above(route, 0x12) != 0) {
                parameter = ROUTE_IDLE_WANDER_TASK_TWIN_PARAMS(route)->field_00 - 0x12;
            }
        }
        step = 0;
        if (route_parameter_count_at_least(route, 0x13) != 0) {
            step = 0;
            if (route_parameter_count_above(route, 0x11) != 0) {
                step = ROUTE_IDLE_WANDER_TASK_TWIN_PARAMS(route)->field_48;
            }
        }
        table = 0;
        if (route_parameter_count_at_least(route, 0x13) != 0) {
            table = 0;
            if (route_parameter_count_above(route, 0x12) != 0) {
                table = (u8 *)ROUTE_IDLE_WANDER_TASK_TWIN_PARAMS(route) + 0x4C;
            }
        }
        result = route_object_start_texture_animation(route, &point, parameter, step, table,
                             resource);
    }
    task->state_19 = result == 1 ? 1 : 6;
    actor_script_state_create(task);
    if (task->state_19 == 6) {
        goto done;
    }
    goto state_1_prepare;

state_1:
    goto state_1_common;

state_1_prepare:
    ship_route_select_pointer(route, 4);
    route->handle_EC = actor_record_motion_entry(route, 1);
    saved = 0.0f;
    if (route_parameter_count_at_least(route, 0x13) != 0) {
        saved = route_table_value_fraction_twin(route, 8);
    }
    route->value_190 = saved;
    mode = 0;
    if (route_parameter_count_at_least(route, 0x13) != 0) {
        mode = 0;
        switch (ROUTE_IDLE_WANDER_TASK_TWIN_PARAMS(route)->field_28) {
        case 0:
            break;
        case 1:
            mode = 2;
            break;
        case 2:
            mode = 3;
            break;
        case 3:
            mode = 4;
            break;
        case 4:
            mode = 1;
            break;
        }
    }
    route->motion_state_16E = (s16)mode;

state_1_common:
    if (route != 0) {
        if (route != 0) {
            route->value_18C = 0.0f;
            route->state_198 = 0;
            ((void (*)(RouteIdleWanderTaskTwinRouteObject *, s32))route_object_restart_frame_animation)(route, 0);
        }
        saved = 0.0f;
        if (route_parameter_count_at_least(route, 0x13) != 0) {
            saved = route_table_value_fraction_twin(route, 8);
        }
        route->value_190 = saved;
        parameter = 0;
        if (route_parameter_count_at_least(route, 0x13) != 0) {
            parameter = 0;
            if (route_parameter_count_above(route, 0x0A) != 0) {
                duration = ROUTE_IDLE_WANDER_TASK_TWIN_PARAMS(route)->field_2C;
                parameter = duration < 0 ? 0 : duration;
            }
        }
        route->counter_180 = parameter;
    }
    task->state_19 = 2;
    goto state_2;

state_2:
    {
        s32 counter;

        if (script_actor_step(route) != 0) {
            goto done;
        }
        counter = route->counter_180;
        if (counter > 0) {
            counter--;
        }
        route->counter_180 = counter;
        if (counter > 0) {
            goto done;
        }
        if (3.0517578e-5f * (f32)game_rand() < 0.5f) {
            task->state_19 = 3;
        } else {
            task->state_19 = 1;
        }
    }
    goto done;

state_3:
    {
        if (route_parameter_count_at_least(route, 0x13) != 0) {
            RouteDescriptor *descriptor;
            CallbackObject *callback;
            s32 state_frame;
            s32 state_step;
            s32 state_table;
            s32 state_other;

            descriptor = ROUTE_IDLE_WANDER_TASK_TWIN_PARAMS(route);
            state_frame = descriptor->field_30;
            state_step = descriptor->field_34;
            state_table = descriptor->field_38;
            state_other = descriptor->field_3C;
            callback = route_actor_task_spawn(task, delayed_sound_task);
            if (callback != 0) {
                callback->route_24->value_20C = state_frame;
                callback->route_24->value_210 = state_step;
                callback->route_24->value_214 = state_table;
                callback->route_24->counter_180 = state_other;
            }
        }
    }
    task->state_19 = 4;

state_4:
    if (script_actor_step(route) != 0) {
        goto done;
    }
    route_update_detailed_draw_and_animate(route);
    if (route->state_198 == 1) {
        task->state_19 = 1;
    }
    goto done;

state_5:
    actor_script_state_free(route);
    if (route != 0) {
        if (route->animation_1B0 != 0) {
            *(u32 *)((u8 *)HOST(route->animation_1B0) + 4) = 0;
            texture_slot_free_allocation(HOST(route->animation_1B0));
            route->animation_1B0 = 0;
        }
        if (route->allocation_1AC != 0) {
            texture_slot_release(((char *)&uv_manager), HOST(route->allocation_1AC));
            route->allocation_1AC = 0;
        }
    }
    if (route_record100_active(route) != 0) {
        texture_cache_release_list(HOST(route->resource_100), 0);
    }
    route_task_release(task);
    goto done;

state_6:
    route_object_draw_plain_wrapped(route);
    goto done;

done:
    ;
}

/* --- 0x80106EE0: route idle/wander task, short parameter form --- */

#define ROUTE_IDLE_WANDER_TASK_SHORT_RECORD(route) ((RouteIdleWanderTaskShortRouteRecord *)HOST((route)->record_1C8))

#define ROUTE_IDLE_WANDER_TASK_SHORT_DATA(route) ((RouteIdleWanderTaskShortRouteData *)HOST(ROUTE_IDLE_WANDER_TASK_SHORT_RECORD(route)->data_10))

/*
 * Departure from the decomp: the actor (the task's 0x270-byte payload) keeps its retail layout, so its
 * +0xEC route handle, +0x100 texture list, +0x1AC slot allocation, +0x1B0 animation
 * state and +0x1C8 field record slots are guest addresses (guest.h), as are the
 * record's parameter list (+0x10) and resource (+0x20). The +0xEC handle is
 * actor_record_motion_entry's u32 chunk entry, stored as it comes back. The +0x3C parameter table
 * handed to route_object_start_texture_animation is a host pointer into the record's parameter list (the
 * decomp built it as an s32). The task's slot 0 is at host +0x28 (task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0 picks the texture list, installs the first route point (route_object_start_texture_animation) and
 * resets the script state; state 1 sets the move mode, route handle, speed, motion
 * mode and a non-negative wait from parameter word 4; state 2 counts it down and
 * randomly moves on (state 3, which advances the motion until done) or waits again;
 * states 4/0xFF release the script state, animation state and slot and end the
 * task; state 5 runs route_object_draw_plain_wrapped.
 */

void route_idle_wander_task_short(RouteIdleWanderTaskShortTask *task) {
    RouteIdleWanderTaskShortRoute *route;
    Route5800Point point;
    s32 parameter;
    s32 step;
    void *table;
    s32 random;
    s32 duration;
    void *resource;
    void *new_resource;
    s32 result;
    f32 saved;

    if (task == 0) {
        return;
    }
    route = task->route_24;
    if (route == 0) {
        return;
    }

    switch (task->state_19) {
    case 0:
        goto state_0;
    case 1:
        goto state_1;
    case 2:
        goto state_2;
    case 3:
        goto state_3;
    case 4:
        goto state_4;
    case 5:
        goto state_other;
    case 0xFF:
        goto state_4;
    case 0xFE:
    default:
        goto done;
    }

state_0:
        resource = HOST(route->resource_100);
        new_resource = 0;
        if (route != 0) {
            if (route_controller_record20_active(route) != 0) {
                new_resource = HOST(ROUTE_IDLE_WANDER_TASK_SHORT_RECORD(route)->value_20);
            } else {
                new_resource = HOST(route->resource_100);
            }
        }
        route->resource_100 = GUEST(new_resource);
        if (route_record100_active(route) != 0) {
            texture_cache_register_list(HOST(route->resource_100));
        }

        result = 0;
        if (route != 0) {
            if (&point != 0) {
                if (route_parameter_count_above(route, 0xB) != 0 &&
                route_parameter_count_above(route, 0xC) != 0) {
                    RouteIdleWanderTaskShortRouteData *point_data;

                    point_data = ROUTE_IDLE_WANDER_TASK_SHORT_DATA(route);
                    point.x = point_data->point_x_30;
                    point.y = point_data->point_y_34;
                } else {
                    point.x = 0;
                    point.y = 0;
                }
            }
            parameter = 0;
            if (route_parameter_count_at_least(route, 0xF) != 0) {
                parameter = 0;
                if (route_parameter_count_above(route, 0xE) != 0) {
                    parameter = ROUTE_IDLE_WANDER_TASK_SHORT_DATA(route)->value_00 - 0xE;
                }
            }
            step = 0;
            if (route_parameter_count_at_least(route, 0xF) != 0) {
                step = 0;
                if (route_parameter_count_above(route, 0xD) != 0) {
                    step = ROUTE_IDLE_WANDER_TASK_SHORT_DATA(route)->value_38;
                }
            }
            table = 0;
            if (route_parameter_count_at_least(route, 0xF) != 0) {
                table = 0;
                if (route_parameter_count_above(route, 0xE) != 0) {
                    table = (u8 *)ROUTE_IDLE_WANDER_TASK_SHORT_DATA(route) + 0x3C;
                }
            }
            result = route_object_start_texture_animation(route, &point, parameter, step,
                                 table, resource);
        }
        task->state_19 = (result == 1) ? 1 : 5;
        actor_script_state_create(task);
        if (task->state_19 == 5) {
            goto done;
        }
        goto state_1_prepare;

state_1:
        goto state_1_common;

state_1_prepare:
        ship_route_select_pointer(route, 4);
        route->handle_EC = actor_record_motion_entry(route, 1);
        saved = 0.0f;
        if (route_parameter_count_at_least(route, 0xF) != 0) {
            saved = route_table_value_fraction_twin(route, 8);
        }
        route->value_190 = saved;
        parameter = 0;
        if (route_parameter_count_at_least(route, 0xF) != 0) {
            parameter = 0;
            switch (ROUTE_IDLE_WANDER_TASK_SHORT_DATA(route)->mode_28) {
            case 0:
                break;
            case 1:
                parameter = 2;
                break;
            case 2:
                parameter = 3;
                break;
            case 3:
                parameter = 4;
                break;
            case 4:
                parameter = 1;
                break;
            }
        }
        route->mode_16E = (s16)parameter;

state_1_common:
        if (route != 0) {
            if (route != 0) {
                route->value_18C = 0.0f;
                route->state_198 = 0;
                ((void (*)(RouteIdleWanderTaskShortRoute *, s32))route_object_restart_frame_animation)(route, 0);
            }
            saved = 0.0f;
            if (route_parameter_count_at_least(route, 0xF) != 0) {
                saved = route_table_value_fraction_twin(route, 8);
            }
            route->value_190 = saved;
            random = 0;
            if (route_parameter_count_at_least(route, 0xF) != 0) {
                random = 0;
                if (route_parameter_count_above(route, 0xA) != 0) {
                    duration = ROUTE_IDLE_WANDER_TASK_SHORT_DATA(route)->value_2C;
                    random = duration < 0 ? 0 : duration;
                }
            }
            route->timer_180 = random;
        }
        task->state_19 = 2;
state_2:
        if (script_actor_step(route) == 0) {
            random = route->timer_180;
            if (random > 0) {
                random -= 1;
            }
            route->timer_180 = random;
            if (random <= 0) {
                saved = 3.0517578e-5f * (f32)game_rand();
                if (saved < 0.5f) {
                    task->state_19 = 3;
                } else {
                    task->state_19 = 1;
                }
            }
        }
        goto done;
state_3:
        if (script_actor_step(route) == 0) {
            route_update_detailed_draw_and_animate(route);
            if (route->state_198 == 1) {
                task->state_19 = 1;
            }
        }
        goto done;
state_4:
        actor_script_state_free(route);
        if (route != 0) {
            if (route->animation_1B0 != 0) {
                *(u32 *)((u8 *)HOST(route->animation_1B0) + 4) = 0;
                texture_slot_free_allocation(HOST(route->animation_1B0));
                route->animation_1B0 = 0;
            }
            if (route->allocation_1AC != 0) {
                texture_slot_release(&uv_manager, HOST(route->allocation_1AC));
                route->allocation_1AC = 0;
            }
        }
        if (route_record100_active(route) != 0) {
            texture_cache_release_list(HOST(route->resource_100), 0);
        }
        route_task_release(task);
        goto done;
state_other:
    route_object_draw_plain_wrapped(route);
done:
    ;
}

/* --- 0x801073B4: route-following task --- */

#define ROUTE_FOLLOWING_TASK_RECORD(route) ((Route5800Container *)HOST((route)->record_1C8))

#define ROUTE_FOLLOWING_TASK_DATA(route) ((RouteData *)HOST(ROUTE_FOLLOWING_TASK_RECORD(route)->data_10))

/*
 * Departure from the decomp: the actor (the
 * task's 0x270-byte payload) keeps its retail layout, so its +0xEC route handle,
 * +0x100 texture list, +0x1AC slot allocation, +0x1B0 animation state and +0x1C8
 * field record slots are guest addresses (guest.h), as are the record's parameter
 * list (+0x10) and resource (+0x20). The +0xEC handle is actor_record_motion_entry's u32 chunk
 * entry, stored as it comes back. Parameter word 11 (+0x34, the step the decomp
 * declares `void *`) is a u32 passed to route_object_start_texture_animation's s32 step, so the table at
 * +0x38 keeps its retail offset. The task's state byte is a u8 at +0x19 (the decomp's
 * enum is one byte under MWCC, four on the host) and its slot 0 is at host +0x28
 * (task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0 picks the texture list, installs the first route point (route_object_start_texture_animation),
 * resets the script state and sets the move mode, route handle, speed and motion
 * mode; state 1 steps the script, sets the task's draw priority from the record's
 * height parameter (or the actor's projected depth) and advances the motion,
 * bracketed by render_set_depth_test unless parameter flag 8 is set; states 2/0xFF release the
 * script state, animation state and slot and end the task; state 3 runs route_object_draw_plain_wrapped.
 */

static inline void GetRoutePoint(Route *route, Route5800Point *point)
{
    RouteData *data;

    if (point != 0) {
        if (route_parameter_count_above(route, 0xA) != 0 &&
            route_parameter_count_above(route, 0xB) != 0) {
            data = ROUTE_FOLLOWING_TASK_DATA(route);
            point->x = (s16)data->point_x_2C;
            point->y = (s16)data->point_y_30;
        } else {
            point->x = 0;
            point->y = 0;
        }
    }
}

void route_following_task(RouteFollowingTaskRouteTask *task)
{
    Route *route;
    RouteData *data;
    Route5800Point point;
    s32 mode;
    void *resource;
    void *new_resource;
    s32 frame;
    s32 step;
    void *table;
    s32 result;
    f32 height_base;
    f32 value;

    if (task == 0) {
        return;
    }
    route = task->route_24;
    if (route == 0) {
        return;
    }

    switch (task->state_19) {
    case 0:
        resource = HOST(route->resource_100);
        new_resource = 0;
        if (route != 0) {
            if (route_controller_record20_active(route) != 0) {
                new_resource = HOST(ROUTE_FOLLOWING_TASK_RECORD(route)->resource_20);
            } else {
                new_resource = HOST(route->resource_100);
            }
        }
        route->resource_100 = GUEST(new_resource);
        if (route_record100_active(route) != 0) {
            texture_cache_register_list(HOST(route->resource_100));
        }

        result = 0;
        if (route != 0 && resource != 0) {
            GetRoutePoint(route, &point);

            frame = 0;
            if (route_parameter_count_at_least(route, 0xE) != 0) {
                frame = 0;
                if (route_parameter_count_above(route, 0xD) != 0) {
                    frame = ROUTE_FOLLOWING_TASK_DATA(route)->kind_00 - 0xD;
                }
            }
            step = 0;
            if (route_parameter_count_at_least(route, 0xE) != 0) {
                step = 0;
                if (route_parameter_count_above(route, 0xC) != 0) {
                    step = ROUTE_FOLLOWING_TASK_DATA(route)->step_34;
                }
            }
            table = 0;
            if (route_parameter_count_at_least(route, 0xE) != 0) {
                table = 0;
                if (route_parameter_count_above(route, 0xD) != 0) {
                    table = &ROUTE_FOLLOWING_TASK_DATA(route)->table_38;
                }
            }
            result = route_object_start_texture_animation(route, &point, frame, step, table, resource);
        }
        task->state_19 = result == 1 ? 1 : 3;
        actor_script_state_create(task);
        if (task->state_19 == 3) {
            return;
        }

        step = 0;
        if (route_parameter_count_at_least(route, 0xE) != 0) {
            step = 0;
            if (route_parameter_count_above(route, 0xC) != 0) {
                step = ROUTE_FOLLOWING_TASK_DATA(route)->step_34;
            }
        }
        if (step == 0) {
            ship_route_select_pointer(route, 3);
        } else {
            ship_route_select_pointer(route, 4);
        }
        route->handle_EC = actor_record_motion_entry(route, 1);
        value = 0.0f;
        if (route_parameter_count_at_least(route, 0xE) != 0) {
            value = route_table_value_fraction_twin(route, 8);
        }
        route->value_190 = value;
        mode = 0;
        if (route_parameter_count_at_least(route, 0xE) != 0) {
            mode = 0;
            switch (ROUTE_FOLLOWING_TASK_DATA(route)->mode_28) {
            case 0: break;
            case 1: mode = 2; break;
            case 2: mode = 3; break;
            case 3: mode = 4; break;
            case 4: mode = 1; break;
            }
        }
        route->motion_state_16E = (s16)mode;
        /* fall through */
    case 1:
        if (script_actor_step(route) == 0) {
            s32 parameter;

            fade_layer_object_shown(route);
            data = ROUTE_FOLLOWING_TASK_DATA(route);
            parameter = data->kind_00 > 3 ? data->value_10 : 0;
            if (parameter == 0) {
                Vec3f position;
                f32 height;

                render_matrix_transform_point(0, &route->position_38, &position);
                height = position.z;
                height_base = -100.0f;
                task->value_20 = height_base + height;
                if (task->value_20 > -32.0f) {
                    task->value_20 = -32.0f;
                }
            } else if (parameter >= 0x100) {
                height_base = -240.0f;
                task->value_20 = height_base - (f32)(parameter - 0x100);
            } else if (parameter > 0) {
                task->value_20 = -200.0f;
            }

            data = ROUTE_FOLLOWING_TASK_DATA(route);
            if (!((data->kind_00 > 4 ? data->flags_14 : 0) & 8)) {
                render_set_depth_test(1, 3, 0);
            }

            step = 0;
            if (route_parameter_count_at_least(route, 0xE) != 0) {
                step = 0;
                if (route_parameter_count_above(route, 0xC) != 0) {
                    step = ROUTE_FOLLOWING_TASK_DATA(route)->step_34;
                }
            }
            if (step == 0) {
                route_update_detailed_draw_and_advance(route);
            } else {
                route_update_detailed_draw_and_animate(route);
            }
            data = ROUTE_FOLLOWING_TASK_DATA(route);
            if (!((data->kind_00 > 4 ? data->flags_14 : 0) & 8)) {
                render_set_depth_test(1, 3, 1);
            }
        }
        return;
    case 2:
    case 0xFF:
        actor_script_state_free(route);
        if (route != 0) {
            if (route->animation_1B0 != 0) {
                *(u32 *)((u8 *)HOST(route->animation_1B0) + 4) = 0;
                texture_slot_free_allocation(HOST(route->animation_1B0));
                route->animation_1B0 = 0;
            }
            if (route->allocation_1AC != 0) {
                texture_slot_release(((u8 *)&uv_manager), HOST(route->allocation_1AC));
                route->allocation_1AC = 0;
            }
        }
        if (route_record100_active(route) != 0) {
            texture_cache_release_list(HOST(route->resource_100), 0);
        }
        route_task_release(task);
        return;
    case 3:
        route_object_draw_plain_wrapped(route);
        return;
    case 0xFE:
    default:
        return;
    }
}

/* --- 0x80107904: start an object's texture animation --- */

/*
 * route_object_start_texture_animation: start an object's texture animation.
 *
 * Game: acquires the texture slot and its placeholder if needed, installs the frame table with a
 *   frame count and step and starts it forwards; frees both on a failure.
 * In: the object, a point or 0, frame count, step, table, texture list.
 * Out: 1 when started.
 * Side effects: allocates.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 route_object_start_texture_animation(FieldActor *route, Route5800Point *point, u32 frame, s32 step, void *table, void *other) {
    if (route == 0 || table == 0 || other == 0 || frame == 0) goto invalid;
    if (route->resource_1AC == 0) {
        if (point != 0 && point->x == 0 && point->y == 0) point = 0;
        route->resource_1AC = skies_guest_address(texture_slot_acquire(((u8 *)&uv_manager), ((void *)skies_host_address(route->model_E4)), other, ((void *)skies_host_address(route->resource_100)), point));
        if (route->resource_1AC == 0) {
            if (route != 0) {
                if (route->anim != 0) { ((RouteObjectStartTextureAnimationAnimation *)skies_host_address(route->anim))->table = 0; texture_slot_free_allocation(((RouteObjectStartTextureAnimationAnimation *)skies_host_address(route->anim))); route->anim = 0; }
                if (route->resource_1AC != 0) { texture_slot_release(((u8 *)&uv_manager), ((void *)skies_host_address(route->resource_1AC))); route->resource_1AC = 0; }
            }
            return 0;
        }
    }
    if (route->anim == 0) {
        route->anim = skies_guest_address(texture_slot_allocate_placeholder());
        if (route->anim == 0) {
            if (route != 0) {
                if (route->anim != 0) { ((RouteObjectStartTextureAnimationAnimation *)skies_host_address(route->anim))->table = 0; texture_slot_free_allocation(((RouteObjectStartTextureAnimationAnimation *)skies_host_address(route->anim))); route->anim = 0; }
                if (route->resource_1AC != 0) { texture_slot_release(((u8 *)&uv_manager), ((void *)skies_host_address(route->resource_1AC))); route->resource_1AC = 0; }
            }
            return 0;
        }
    }
    if (((RouteObjectStartTextureAnimationAnimation *)skies_host_address(route->anim))->table != 0) goto invalid;
    ((RouteObjectStartTextureAnimationAnimation *)skies_host_address(route->anim))->table = table;
    if (((RouteObjectStartTextureAnimationAnimation *)skies_host_address(route->anim))->table == 0) {
        if (route != 0) {
            if (route->anim != 0) { ((RouteObjectStartTextureAnimationAnimation *)skies_host_address(route->anim))->table = 0; texture_slot_free_allocation(((RouteObjectStartTextureAnimationAnimation *)skies_host_address(route->anim))); route->anim = 0; }
            if (route->resource_1AC != 0) { texture_slot_release(((u8 *)&uv_manager), ((void *)skies_host_address(route->resource_1AC))); route->resource_1AC = 0; }
        }
        return 0;
    }
    ((RouteObjectStartTextureAnimationAnimation *)skies_host_address(route->anim))->frame = frame;
    ((RouteObjectStartTextureAnimationAnimation *)skies_host_address(route->anim))->step = step;
    route_object_set_animation_direction(route, 1);
    return 1;
invalid:
    return 0;
}

/* --- 0x80107B18: task of the "onepic" object --- */

/*
 * onepic_task: task of the "onepic" object.
 *
 * Game: a scripted object with motion state 3: runs its script and is drawn each frame.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void onepic_task(OnepicTaskRouteTask* task) {
    OnepicTaskRouteObject* route;
    s32 state;

    route = task->route_24;
    state = task->state_19;
    if (state == 3) {
        goto state_3;
    }
    if (state >= 3) {
        goto high_state;
    }
    if (state == 1) {
        goto state_1;
    }
    if (state >= 1) {
        goto done;
    }
    if (state >= 0) {
        goto state_0;
    }
    goto done;

high_state:
    if (state == 0xFF) {
        goto state_3;
    }
    if (state >= 0xFF) {
        goto done;
    }
    return;

state_0:
        if (route_record100_active(route) != 0) {
            texture_cache_register_list(((void *)skies_host_address(route->resource_100)));
        }
        route->motion_state_16E = 3;
        object_param_block_set_defaults(0, route);
        route->state_74 = 5;
        actor_script_state_create(task);
        ship_route_select_pointer(route, 2);
        task->state_19 = 1;
state_1:
        if (script_actor_step(route) == 0) {
            fade_layer_object_shown(route);
            route_object_draw_with_textures(route);
        }
    goto done;

state_3:
        actor_script_state_free(route);
        if (route_record100_active(route) != 0) {
            texture_cache_release_list(((void *)skies_host_address(route->resource_100)), 0);
        }
        route_task_release(task);

done:
    ;
}

/* --- 0x80107C24: step the route's motion sequence table (+0x25C) once per frame --- */

/*
 * Step the route's motion sequence table (+0x25C) once per frame; returns 0
 * when the table runs out. Caller: motion_sequence_task ("motloop" handler).
 */
s32 route_motion_sequence_step(FieldActor* route) {
    s32 result;
    s32 timer;
    RouteMotionTable* table;
    RouteMotionEntry* entry;

    result = 1;
    /* timer_180 holds the current entry; delay_210 counts repeats (medium). */
    timer = route->timer;
    if (timer <= 0) {
        /* Restore the playback rate (+0x190) saved when the hold started. */
        route->step_190 = route->speed_24C;
        /* +0x198: set when the current motion reached its end (medium). */
        if (route->mode_198 == 1) {
            if (route->delay_210 > 0) {
                route->frame = 0.0f;
                route->delay_210--;
                if (route->delay_210 == 0) {
                    table = ((RouteMotionTable *)skies_host_address(route->slots_25C));
                    route->angle_20C++;
                    entry = table->entries_C;
                    if (table->count_8 > route->angle_20C) {
                        entry += route->angle_20C;
                        /* Start the next motion; scale_8 is a rate percentage. */
                        actor_switch_motion(entry->target_4, route, (f32)entry->scale_8 / 100.0f);
                        route->speed_24C = route->step_190;
                        if (entry->timer_0 > 0) {
                            /* Hold still for timer_0 frames first. */
                            route->step_190 = 0.0f;
                        }
                        route->timer = entry->timer_0;
                        route->delay_210 = entry->delay_C;
                    } else {
                        /* Sequence exhausted: park on the last frame. */
                        result = 0;
                        route->frame = (f32)((RouteMotionSequenceStepRouteCounter *)skies_host_address(route->current_E8))->count_4 - 1.0f;
                        route->step_190 = 0.0f;
                        route->speed_24C = 0.0f;
                    }
                }
            } else {
                route->mode_198 = 0;
            }
        }
    } else {
        route->timer = timer - 1;
    }

    return result;
}

/* --- 0x80107D90: start a motion sequence when its sync record asks --- */

/*
 * motion_sequence_poll_sync: start a motion sequence when its sync record asks.
 *
 * Game: sync result 1 starts the sequence's first motion for state 3 (or resumes it), result 2 for
 *   state 4.
 * In: the task.
 * Out: the sync result.
 * Side effects: writes the task and object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 motion_sequence_poll_sync(MotionSequencePollSyncRouteTask* task) {
    s32 status;

    status = actor_poll_sync_record(task->route_24);
    switch (status) {
    case 1:
        {
            RouteMotionTable* table1;
            MotionSequencePollSyncRouteObject* route1 = task->route_24;

            if (task->state_19 != 1) {
                table1 = ((RouteMotionTable *)skies_host_address(route1->table_25C));
                route1->index_20C = 0;
                route1->timer_180 = table1->entries_C[0].timer_0;
                actor_switch_motion(table1->entries_C[0].target_4, route1,
                            (f32)table1->entries_C[0].scale_8 / 100.0f);
                route1->saved_24C = route1->value_190;
                route1->value_190 = 0.0f;
                route1->delay_210 = table1->entries_C[0].delay_C;
            }
            route1->value_190 = route1->saved_24C;
            route1->state_23C = 3;
        }
        task->state_19 = 3;
        return 1;
    case 2:
        {
            MotionSequencePollSyncRouteObject* route2 = task->route_24;
            RouteMotionTable* table2 = ((RouteMotionTable *)skies_host_address(route2->table_25C));

            route2->index_20C = 0;
            route2->timer_180 = table2->entries_C[0].timer_0;
            actor_switch_motion(table2->entries_C[0].target_4, route2,
                        (f32)table2->entries_C[0].scale_8 / 100.0f);
            route2->saved_24C = route2->value_190;
            route2->value_190 = 0.0f;
            route2->delay_210 = table2->entries_C[0].delay_C;
            route2->state_23C = 4;
        }
        task->state_19 = 4;
        return 1;
    default:
        return 0;
    }
}

/* --- 0x80107EF0: set up a motion sequence task --- */

static inline s32 count_ready(RouteIdList *ids, MotionSequenceStartRouteMotionTable *table)
{
    s32 count;
    s32 limit;
    s32 target;
    u32 *entries;

    count = table->count_8;
    target = table->entries_C[0].target_4;
    limit = ids->count_0;
    entries = ids->ids_4;
    do {
        if (limit <= target || entries[target] == 0) {
            break;
        }
    } while (--count > 0);
    return count;
}

/*
 * motion_sequence_start: set up a motion sequence task.
 *
 * Game: checks the sequence table in its parameters against its motion list, takes the texture
 *   scroll amounts, starts the first motion held still, and restores a finished state (3 or 4)
 *   from the stage's saved block.
 * In: the task.
 * Out: none.
 * Side effects: writes the task and object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void motion_sequence_start(MotionSequenceStartRouteTask *task)
{
    FieldActor *route;
    RouteGroup *group;
    RouteConfig *config;
    RouteIdList *ids;
    s32 count;
    MotionSequenceStartRouteMotionTable *table;
    RouteMotionEntry *entry;
    s32 *record;
    s32 first;

    task->state_19 = 5;
    route = task->route_24;
    object_textures_register(route);
    group = ((RouteGroup *)skies_host_address(route->input));
    if (group == 0) {
        return;
    }
    if (group->config_10 == 0) {
        return;
    }
    if (group->ids_1C == 0) {
        return;
    }
    config = ((RouteConfig *)skies_host_address(group->config_10));
    ids = ((RouteIdList *)skies_host_address(group->ids_1C));
    if (config->count_00 < 0xF) {
        return;
    }
    table = &config->table_24;
    count = table->count_8;
    if (config->count_00 != (count - 1) * 4 + 0xF) {
        return;
    }
    if (count <= 0) {
        return;
    }
    if (count_ready(ids, table) != 0) {
        return;
    }

    route->slots_25C = skies_guest_address(table);
    if (table->first_0 != 0 || table->second_4 != 0) {
        texcoord_clear_tree_flags(((void *)skies_host_address(route->model_E4)));
        first = table->first_0;
        if (first != 0 && table->second_4 == 0) {
            route->delay = 0;
        } else if (first == 0 && table->second_4 != 0) {
            route->delay = 1;
        } else {
            route->delay = 2;
        }
        route->timer_1FE = table->first_0;
        route->delay_200 = table->second_4;
    } else {
        route->delay = -1;
    }

    table = ((MotionSequenceStartRouteMotionTable *)skies_host_address(route->slots_25C));
    route->angle_20C = 0;
    route->timer = table->entries_C[0].timer_0;
    actor_switch_motion(table->entries_C[0].target_4, route,
                (f32)table->entries_C[0].scale_8 / 100.0f);
    route->speed_24C = route->step_190;
    route->step_190 = 0.0f;
    route->delay_210 = table->entries_C[0].delay_C;
    route->work_s32 = 0;
    task->state_19 = 1;

    route = task->route_24;
    record = stage_block_find_or_allocate((u16)((RouteGroup *)skies_host_address(route->input))->entry_04, 4);
    if (arena_stage_block_was_allocated() == 0) {
        if (*record == 4) {
            task->state_19 = 4;
        } else if (*record == 3) {
            table = ((MotionSequenceStartRouteMotionTable *)skies_host_address(route->slots_25C));
            entry = table->entries_C;
            route->angle_20C = table->count_8 - 1;
            entry = &entry[route->angle_20C];
            route->timer = 0;
            actor_switch_motion(entry->target_4, route, (f32)entry->scale_8 / 100.0f);
            route->frame = (f32)(((MotionSequenceStartRouteCounter *)skies_host_address(route->current_E8))->count_4 - 1);
            if (entry->delay_C > 0) {
                route->delay_210 = 0;
            } else {
                route->delay_210 = -1;
            }
            task->state_19 = 3;
        }
    }
    motion_sequence_poll_sync(task);
}

/* --- 0x801081BC: task of an object that plays a sequence of motions --- */

/*
 * motion_sequence_task: task of an object that plays a sequence of motions.
 *
 * Game: waits for its sync record, then plays the table's motions in turn
 *   (route_motion_sequence_step) while scrolling its texture; saves where it ended in the stage
 *   block.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void motion_sequence_task(MotionSequenceTaskRouteTask* task) {
    MotionSequenceTaskRouteObject* route;
    s32 state;

    state = task->state_19;
    route = task->route_24;
    switch (state) {
    case 0:
    case 0xFE:
        motion_sequence_start(task);
        break;
    case 1:
        fade_layer_object_shown(route);
        if (motion_sequence_poll_sync(task) != 0) {
            if (task->state_19 == 4) {
                break;
            }
        } else {
            if (route->mode_1FC >= 0) {
                texcoord_translate_tree(((void *)skies_host_address(route->field_E4)), route->field_1FE,
                            route->field_200, route->mode_1FC);
            }
            route_object_draw_with_textures(route);
            break;
        }
    case 2:
        if (route->mode_1FC >= 0) {
            texcoord_translate_tree(((void *)skies_host_address(route->field_E4)), route->field_1FE,
                        route->field_200, route->mode_1FC);
        }
        route_object_draw_with_textures(route);
        if (route_motion_sequence_step(route) == 0) {
            task->state_19 = 1;
        }
        break;
    case 3:
        fade_layer_object_shown(route);
        if (motion_sequence_poll_sync(task) != 0 && task->state_19 == 4) {
            break;
        }
        if (route->mode_1FC >= 0) {
            texcoord_translate_tree(((void *)skies_host_address(route->field_E4)), route->field_1FE,
                        route->field_200, route->mode_1FC);
        }
        route_object_draw_with_textures(route);
        if (route_motion_sequence_step(route) == 0) {
            task->state_19 = 1;
        }
        break;
    case 4:
        motion_sequence_poll_sync(task);
        break;
    case 5:
        debug_print_compiled_out(motion_sequence_message, route->field_17A);
        break;
    default:
        {
            void* record;

            record = stage_block_find_or_allocate((u16)((MotionSequenceTaskRouteGroup *)skies_host_address(route->group_1C8))->entry_04, 4);
            if (record != 0) {
                *(s32*)record = route->index_23C;
            }
            route_task_release_models(task);
        }
        break;
    }
}
