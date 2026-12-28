/*
 * path_followers: bobbing path followers, stage route scripts and animated-texture actors.
 */

#include "guest.h"
#include "ground_pool.h"
#include "look_hooks.h"
#include "vec3f.h"
#include "rock_hooks.h"
#include "field_actor.h"

typedef signed int s32;

typedef unsigned char u8;
typedef float f32;
typedef signed short s16;
typedef unsigned int u32;
typedef unsigned short u16;

typedef struct RouteObject {
    u8 pad_00[0x1C];
    f32 distance_1C;
    u8 pad_20[0x94];
    f32 x_B4;
    f32 y_B8;
    f32 z_BC;
    u8 pad_C0[0xC4];
    s32 state_184;
} RouteObject;

typedef struct RoutePath {
    u8 pad_00[0x4];
    s32 count_04;
} RoutePath;

typedef struct PathFollowerPlaceFacingAheadRouteObject {
    u8 pad_000[0x44];
    s32 rotation_44[3];
    u8 pad_050[0x64];
    Vec3f position_B4;
    u8 pad_C0[0x28];
    unsigned int path_E8 /* guest address: RoutePath * */;
    u8 pad_EC[0xA0];
    f32 phase_18C;
    u8 pad_190[0x80];
    s32 field_210;
    u8 pad_214[0x3C];
    f32 phase_offset_250;
    f32 phase_step_254;
    f32 phase_period_258;
    u8 pad_25C[0x8];
} PathFollowerPlaceFacingAheadRouteObject;

typedef struct PathFollowerPlaceFromLeadRouteObject {
    u8 pad_000[0x48];
    s32 field_48;
    u8 pad_04C[0x68];
    Vec3f position_B4;
    Vec3f orientation_C0;
    u8 pad_CC[0x1C];
    unsigned int path_E8 /* guest address: RoutePath * */;
    u8 pad_EC[0xA0];
    f32 phase_18C;
    u8 pad_190[0x80];
    s32 field_210;
    u8 pad_214[0x3C];
    f32 phase_offset_250;
    f32 phase_step_254;
    f32 phase_period_258;
    u8 pad_25C[0x8];
} PathFollowerPlaceFromLeadRouteObject;

typedef struct RouteGlobal {
    u8 pad_00[0x24];
    PathFollowerPlaceFromLeadRouteObject *object_24;
} RouteGlobal;

typedef struct RouteEntry {
    s32 kind;
    u8 pad_04[0x20];
    s32 value_24;
    s32 value_28;
    s32 value_2C;
    s32 value_30;
} RouteEntry;

typedef struct RouteTable {
    s32 pad_00;
    s32 count_04;
} RouteTable;

typedef struct RouteGroup {
    u8 pad_00[0x04];
    u32 entry_04;
    u8 pad_08[0x08];
    unsigned int entry_10 /* guest address: RouteEntry * */;
    u8 pad_14[0x10];
} RouteGroup;

typedef struct PathFollowerSetupRouteObject {
    u8 pad_000[0xB4];
    f32 x_B4;
    f32 y_B8;
    f32 z_BC;
    u8 pad_0C0[0x28];
    unsigned int path_E8 /* guest address: RouteTable * */;
    u8 pad_0EC[0x70];
    f32 field_15C;
    u8 pad_160[0x0C];
    s16 field_16C;
    u8 pad_16E[0x12];
    s32 field_180;
    u8 pad_184[0x44];
    unsigned int group_1C8 /* guest address: RouteGroup * */;
    u8 pad_1CC[0x40];
    s32 field_20C;
    s32 field_210;
    u8 pad_214[0x38];
    f32 phase_24C;
    f32 phase_250;
    f32 phase_254;
    f32 phase_258;
    u8 pad_25C[0xA4];
} PathFollowerSetupRouteObject;

typedef struct RouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    FieldActor *route_24;
} RouteTask;

typedef struct RouteResource {
    u8 pad_00[0x06];
    u16 flags_06;
    u8 pad_08[0x14];
    unsigned int link_1C /* guest address: void * */;
    u8 pad_20[0x04];
    unsigned int link_24 /* guest address: void * */;
    unsigned int link_28 /* guest address: void * */;
    unsigned int link_2C /* guest address: void * */;
} RouteResource;

typedef struct PathFollowerTaskRouteGroup {
    u8 pad_00[0x04];
    u32 entry_04;
    u8 pad_08[0x08];
    unsigned int entry_10 /* guest address: void * */;
} PathFollowerTaskRouteGroup;

typedef struct RouteMenuState {
    u8 pad_00[0x04];
    s32 route_id_04;
    signed char route_letter_08;
} RouteMenuState;

typedef struct PathFollowerTaskRouteGlobal {
    u8 pad_00[0x24];
    RouteTask *task_24;
} PathFollowerTaskRouteGlobal;

typedef struct RuntimeState {
    u8 pad_00[0xE8];
    u32 flags_E8;
} RuntimeState;

typedef struct PathFollowerBobbingTaskRouteObject {
    u8 pad_000[0xB4];
    f32 position_B4[3];
    u8 pad_C0[0x28];
    unsigned int path_E8 /* guest address: void * */;
    u8 pad_EC[0x70];
    f32 field_15C;
    u8 pad_160[0x20];
    s32 field_180;
    u8 pad_184[0x30];
    unsigned int resource_1B4 /* guest address: RouteResource * */;
    u8 pad_1B8[0x10];
    unsigned int group_1C8 /* guest address: PathFollowerTaskRouteGroup * */;
    u8 pad_1CC[0x40];
    s32 field_20C;
    s32 field_210;
    s32 field_214;
    u8 pad_218[0x34];
    f32 phase_offset_24C;
    f32 phase_step_250;
    f32 phase_254;
    f32 phase_period_258;
} PathFollowerBobbingTaskRouteObject;

typedef struct BobbingFollowerLeadTaskRouteResource {
    u8 pad_00[0x06];
    u16 flags_06;
    u8 pad_08[0x14];
    GuestPtr link_1C;
    u8 pad_20[0x04];
    GuestPtr link_24;
    GuestPtr link_28;
    GuestPtr link_2C;
} BobbingFollowerLeadTaskRouteResource;

typedef struct BobbingFollowerLeadTaskRouteGroup {
    u8 pad_00[0x04];
    u32 entry_04;
    u8 pad_08[0x08];
    GuestPtr entry_10;
} BobbingFollowerLeadTaskRouteGroup;

typedef struct BobbingFollowerLeadTaskRouteObject {
    u8 pad_000[0xB4];
    f32 position_B4[3];
    u8 pad_C0[0x28];
    GuestPtr path_E8;
    u8 pad_EC[0x70];
    f32 field_15C;
    u8 pad_160[0x20];
    s32 field_180;
    u8 pad_184[0x30];
    GuestPtr resource_1B4;
    u8 pad_1B8[0x10];
    GuestPtr group_1C8;
    u8 pad_1CC[0x40];
    s32 field_20C;
    s32 field_210;
    s32 field_214;
    u8 pad_218[0x34];
    f32 phase_offset_24C;
    f32 phase_step_250;
    f32 phase_254;
    f32 phase_period_258;
} BobbingFollowerLeadTaskRouteObject;

typedef struct RouteClock {
    s32 frame_00;
    u8 pad_04[0x20];
    s32 value_24;
    u8 pad_28[0x0C];
    s32 value_34;
} RouteClock;

typedef struct PathFollowerFacingTaskRouteGroup {
    u8 pad_00[0x10];
    unsigned int clock_10 /* guest address: RouteClock * */;
} PathFollowerFacingTaskRouteGroup;

typedef struct PathFollowerFacingTaskRoutePath {
    u8 pad_00[4];
    s32 count_04;
} PathFollowerFacingTaskRoutePath;

typedef struct PathFollowerFacingTaskRouteObject {
    u8 pad_000[0xE8];
    unsigned int path_E8 /* guest address: PathFollowerFacingTaskRoutePath * */;
    u8 pad_EC[0xDC];
    unsigned int group_1C8 /* guest address: PathFollowerFacingTaskRouteGroup * */;
    u8 pad_1CC[0x44];
    s32 field_210;
    u8 pad_214[0x38];
    f32 phase_offset_24C;
    f32 phase_step_250;
    f32 phase_254;
    f32 phase_period_258;
} PathFollowerFacingTaskRouteObject;

typedef struct SurfaceTrailSpawnerTaskTexCoord {
    u16 s;
    u16 t;
} SurfaceTrailSpawnerTaskTexCoord;

typedef struct SurfaceTrailSpawnerTaskSurface {
    u8 pad_00[0x24];
    u16 flags_24;
} SurfaceTrailSpawnerTaskSurface;

typedef struct SurfaceTrailSpawnerTaskParams {
    u8 pad_00[4];
    f32 chance_04;
    f32 spread_08;
    f32 height_spread_0C;
    f32 distance_10;
    f32 min_speed_14;
    f32 scale_x_18;
    f32 scale_y_1C;
    f32 speed_20;
    u8 pad_24[4];
    s32 fade_in_28;
    s32 fade_out_2C;
    s32 end_30;
    s32 alpha_34;
    s32 turn_38;
    s32 lift_3C;
    s32 max_count_40;
    s32 surface_kind_44;
    f32 max_y_48;
    f32 min_y_4C;
} SurfaceTrailSpawnerTaskParams;

typedef struct SurfaceTrailSpawnerTaskGroup {
    u8 pad_00[0x10];
    unsigned int params_10 /* guest address: SurfaceTrailSpawnerTaskParams * */;
} SurfaceTrailSpawnerTaskGroup;

typedef struct SurfaceTrailSpawnerTaskOwner {
    u8 pad_00[0x100];
    unsigned int resource_100 /* guest address: void * */;
    u8 pad_104[0xC4];
    unsigned int group_1C8 /* guest address: SurfaceTrailSpawnerTaskGroup * */;
    u8 pad_1CC[0x40];
    s32 live_count_20C;
} SurfaceTrailSpawnerTaskOwner;

typedef struct SurfaceTrailSpawnerTaskPayload {
    u8 pad_00[4];
    void *resource_04;
    Vec3f positions_08[4];
    u32 colors_38[4];
    SurfaceTrailSpawnerTaskTexCoord coords_48[4];
    Vec3f *positions_58;
    u32 *colors_5C;
    SurfaceTrailSpawnerTaskTexCoord *coords_60;
    s32 count_64;
    f32 x_68;
    f32 y_6C;
    f32 z_70;
    s32 field_74;
    s32 field_78;
    s32 field_7C;
    f32 scale_x_80;
    f32 scale_y_84;
    f32 scale_z_88;
    f32 velocity_x_8C;
    f32 velocity_y_90;
    f32 velocity_z_94;
    s32 frame_98;
    s32 fade_in_9C;
    s32 fade_out_A0;
    s32 end_A4;
    s32 alpha_A8;
    s32 *counter_AC;
} SurfaceTrailSpawnerTaskPayload;

typedef struct SurfaceTrailSpawnerTaskChild {
    u8 pad_00[0x20];
    f32 value_20;
    SurfaceTrailSpawnerTaskPayload *payload_24;
    u8 pad_28[0x50];
    SurfaceTrailSpawnerTaskPayload payload_40;
} SurfaceTrailSpawnerTaskChild;

typedef struct SurfaceTrailSpawnerTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    SurfaceTrailSpawnerTaskOwner *owner_24;
} SurfaceTrailSpawnerTaskTask;

typedef struct FootprintQuadTaskPayload {
    u8 pad_00[0x4];
    void *resource_04;
    u8 render_08[0x50];
    void *positions_58;
    u32 *color_5C;
    void *coords_60;
    s32 count_64;
    f32 x_68;
    f32 y_6C;
    f32 z_70;
    u8 pad_74[0x18];
    f32 velocity_x_8C;
    f32 velocity_y_90;
    f32 velocity_z_94;
    s32 frame_98;
    s32 fade_in_9C;
    s32 fade_out_A0;
    s32 end_A4;
    s32 alpha_A8;
    u32 *counter_AC;
} FootprintQuadTaskPayload;

typedef struct FootprintQuadTaskTask {
    u8 pad_00[0x08];
    void *owner_08;
    u8 pad_10[0x08];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x06];
    f32 value_20;
    FootprintQuadTaskPayload *payload_24;
} FootprintQuadTaskTask;

typedef struct {
    s16 value_00;
    s16 value_02;
} ObjectCommandRecordNextRecord;

typedef struct ObjectCommandsDispatchEntry {
    s16 key_00;
    s16 variant_02;
    s32 (*handler_04)(void *owner, void *object, s16 *payload, s32 variant);
} ObjectCommandsDispatchEntry;

typedef struct ObjectCommandsDispatchRecord {
    u32 count_00;
    char pad_04[0x20];
    s16 commands_24[1];
} ObjectCommandsDispatchRecord;

typedef struct ObjectCommandsDispatchItem {
    char pad_00[0x10];
    unsigned int record_10 /* guest address: ObjectCommandsDispatchRecord * */;
} ObjectCommandsDispatchItem;

typedef struct ObjectCommandsDispatchObject {
    char pad_00[0x1C8];
    unsigned int item_1C8 /* guest address: ObjectCommandsDispatchItem * */;
} ObjectCommandsDispatchObject;

typedef struct ObjectCommandsDispatchOwner {
    char pad_00[0x24];
    ObjectCommandsDispatchObject *object_24;
} ObjectCommandsDispatchOwner;

typedef struct FldFogchTaskInput {
    u8 pad_00[0x10];
    unsigned int records_10 /* guest address: f32 * */;
} FldFogchTaskInput;

typedef struct FldFogchTaskState {
    u8 pad_000[0x1C8];
    unsigned int input_1C8 /* guest address: FldFogchTaskInput * */;
} FldFogchTaskState;

typedef struct FldFogchTaskObject {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    FldFogchTaskState *state_24;
} FldFogchTaskObject;

typedef struct AnimatedTextureActorSetupResource {
    void *parser_00;
    void *key_04;
    void *resource_08;
    void *field_0C;
    void *model_10;
    void *ready_14;
    u16 count_18;
    s16 frame_1A;
    s16 width_1C;
    s16 height_1E;
} AnimatedTextureActorSetupResource;

typedef struct AnimatedTextureActorSetupRecord {
    s16 count_00;
    s16 value_02;
    s32 entries_04[1];
} AnimatedTextureActorSetupRecord;

typedef struct AnimatedTextureActorSetupFrames {
    s16 mode_02;
    s16 count_00;
    s16 frames_06;
    s16 value_04;
} AnimatedTextureActorSetupFrames;

typedef struct AnimatedTextureActorSetupInner {
    u32 count_00;
    u8 pad_04[0x20];
    u32 field_24;
    u32 field_28;
    u32 field_2C;
    AnimatedTextureActorSetupRecord records_30[1];
} AnimatedTextureActorSetupInner;

typedef struct AnimatedTextureActorSetupObject {
    u8 pad_00[0x10];
    GuestPtr inner_10;
    u8 pad_14[0x0C];
    GuestPtr field_20;
} AnimatedTextureActorSetupObject;

typedef struct AnimatedTextureActorSetupState {
    u8 pad_000[0xE4];
    GuestPtr field_E4;
    u8 pad_0E8[0x18];
    GuestPtr field_100;
    u8 pad_104[0xA8];
    GuestPtr resource_1AC;
    GuestPtr model_1B0;
    u8 pad_1B4[0x14];
    GuestPtr object_1C8;
    u8 pad_1CC[0x30];
    s16 parser_mode_1FC;
    s16 table_index_1FE;
    s16 table_frame_200;
    s16 value_202;
    u8 pad_204[0x58];
    GuestPtr table_25C;
    GuestPtr animation_260;
} AnimatedTextureActorSetupState;

typedef struct AnimatedTextureActorTaskTable AnimatedTextureActorTaskTable;
typedef struct AnimatedTextureActorTaskEntry AnimatedTextureActorTaskEntry;
typedef union AnimatedTextureActorTaskCursor {
    AnimatedTextureActorTaskTable* table;
    AnimatedTextureActorTaskEntry* entry;
} AnimatedTextureActorTaskCursor;

typedef struct AnimatedTextureActorTaskOwner AnimatedTextureActorTaskOwner;
typedef struct AnimatedTextureActorTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    AnimatedTextureActorTaskOwner* owner_24;
} AnimatedTextureActorTaskTask;

typedef struct AnimatedTextureActorTaskResource {
    void* parser_00;
    void* key_04;
    void* resource_08;
    void* field_0C;
    void* model_10;
    void* grid_14;
    u16 count_18;
    s16 field_1A;
    s16 width_1C;
    s16 height_1E;
} AnimatedTextureActorTaskResource;

typedef struct AnimatedTextureActorTaskEntry {
    s16 frame_02;
    s16 value_00;
} AnimatedTextureActorTaskEntry;

typedef struct AnimatedTextureActorTaskTable {
    s16 mode_02;
    s16 count_00;
    AnimatedTextureActorTaskEntry entries_04[1];
} AnimatedTextureActorTaskTable;

typedef struct AnimatedTextureActorTaskOwner {
    u8 pad_000[0x1AC];
    GuestPtr resource_1AC;
    GuestPtr model_1B0;
    u8 pad_1B4[0x48];
    s16 parser_mode_1FC;
    s16 table_index_1FE;
    s16 table_frame_200;
    s16 value_202;
    u8 pad_204[0x58];
    GuestPtr table_25C;
    GuestPtr animation_260;
} AnimatedTextureActorTaskOwner;

_Static_assert(__builtin_offsetof(BobbingFollowerLeadTaskRouteResource, flags_06) == __builtin_offsetof(SkiesGroundNode, flags_06), "pool node flags are retail +0x06");
_Static_assert(__builtin_offsetof(BobbingFollowerLeadTaskRouteResource, link_1C) == __builtin_offsetof(SkiesGroundNode, position_1C), "pool node position pointer is retail +0x1C");
_Static_assert(__builtin_offsetof(BobbingFollowerLeadTaskRouteResource, link_24) == __builtin_offsetof(SkiesGroundNode, rotation_24), "pool node rotation pointer is retail +0x24");
_Static_assert(__builtin_offsetof(BobbingFollowerLeadTaskRouteResource, link_28) == __builtin_offsetof(SkiesGroundNode, position2_28), "pool node second position pointer is retail +0x28");
_Static_assert(__builtin_offsetof(BobbingFollowerLeadTaskRouteResource, link_2C) == __builtin_offsetof(SkiesGroundNode, rotation2_2C), "pool node second rotation pointer is retail +0x2C");
_Static_assert(__builtin_offsetof(RouteTask, state_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(RouteTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(BobbingFollowerLeadTaskRouteGroup, entry_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(BobbingFollowerLeadTaskRouteObject, path_E8) == 0x0E8, "actor path slot is retail +0xE8");
_Static_assert(__builtin_offsetof(BobbingFollowerLeadTaskRouteObject, resource_1B4) == 0x1B4, "actor attached resource slot is retail +0x1B4");
_Static_assert(__builtin_offsetof(BobbingFollowerLeadTaskRouteObject, group_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(BobbingFollowerLeadTaskRouteObject, phase_period_258) == 0x258, "actor +0x258 keeps its retail offset");
_Static_assert(sizeof(BobbingFollowerLeadTaskRouteObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(FootprintQuadTaskPayload, resource_04) == 0x08, "the quad starts at host +0x08");
_Static_assert(__builtin_offsetof(FootprintQuadTaskPayload, color_5C) == 0x68, "quad colours at host +0x68");
_Static_assert(__builtin_offsetof(FootprintQuadTaskPayload, x_68) == 0x7C, "quad position at host +0x7C");
_Static_assert(__builtin_offsetof(FootprintQuadTaskPayload, velocity_x_8C) == 0xA0, "velocity at host +0xA0 (surface_trail_spawner_task)");
_Static_assert(__builtin_offsetof(FootprintQuadTaskPayload, counter_AC) == 0xC0, "counter at host +0xC0 (surface_trail_spawner_task)");
_Static_assert(__builtin_offsetof(FootprintQuadTaskTask, owner_08) == 0x08, "task parent is +0x08 (task.h)");
_Static_assert(__builtin_offsetof(FootprintQuadTaskTask, flags_18) == 0x18, "task flags are +0x18 (task.h)");
_Static_assert(__builtin_offsetof(FootprintQuadTaskTask, state_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(FootprintQuadTaskTask, value_20) == 0x20, "task priority is +0x20 (task.h)");
_Static_assert(__builtin_offsetof(FootprintQuadTaskTask, payload_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(sizeof(AnimatedTextureActorSetupResource) == 0x38, "the slot handle is 0x38 host bytes (texture_slot_init_buffers)");
_Static_assert(__builtin_offsetof(AnimatedTextureActorSetupResource, width_1C) == 0x34, "dimensions where texture_slot_init_buffers reads them");
_Static_assert(__builtin_offsetof(AnimatedTextureActorSetupFrames, count_00) == 0x02 &&
                   __builtin_offsetof(AnimatedTextureActorSetupFrames, value_04) == 0x06,
               "retail halfwords sit at offset ^ 2 in host order");
_Static_assert(__builtin_offsetof(AnimatedTextureActorSetupObject, inner_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(AnimatedTextureActorSetupObject, field_20) == 0x20, "record texture list is retail +0x20");
_Static_assert(__builtin_offsetof(AnimatedTextureActorSetupState, field_E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(AnimatedTextureActorSetupState, field_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(AnimatedTextureActorSetupState, resource_1AC) == 0x1AC, "actor resource slot is retail +0x1AC");
_Static_assert(__builtin_offsetof(AnimatedTextureActorSetupState, model_1B0) == 0x1B0, "actor animation state slot is retail +0x1B0");
_Static_assert(__builtin_offsetof(AnimatedTextureActorSetupState, object_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(AnimatedTextureActorSetupState, parser_mode_1FC) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(__builtin_offsetof(AnimatedTextureActorSetupState, table_25C) == 0x25C, "actor frame table slot is retail +0x25C");
_Static_assert(__builtin_offsetof(AnimatedTextureActorSetupState, animation_260) == 0x260, "actor animation data slot is retail +0x260");
_Static_assert(sizeof(AnimatedTextureActorSetupState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(AnimatedTextureActorTaskResource, model_10) == 0x20, "model word where texture_slot_init_buffers stores it");
_Static_assert(__builtin_offsetof(AnimatedTextureActorTaskResource, field_1A) == 0x32, "frame where texture_slot_init_buffers stores it");
_Static_assert(__builtin_offsetof(AnimatedTextureActorTaskTable, count_00) == 0x02 &&
                   __builtin_offsetof(AnimatedTextureActorTaskEntry, value_00) == 0x02,
               "retail halfwords sit at offset ^ 2 in host order");
_Static_assert(__builtin_offsetof(AnimatedTextureActorTaskTask, state_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(AnimatedTextureActorTaskTask, owner_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(AnimatedTextureActorTaskOwner, resource_1AC) == 0x1AC, "actor resource slot is retail +0x1AC");
_Static_assert(__builtin_offsetof(AnimatedTextureActorTaskOwner, model_1B0) == 0x1B0, "actor animation state slot is retail +0x1B0");
_Static_assert(__builtin_offsetof(AnimatedTextureActorTaskOwner, parser_mode_1FC) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(__builtin_offsetof(AnimatedTextureActorTaskOwner, table_25C) == 0x25C, "actor frame table slot is retail +0x25C");
_Static_assert(__builtin_offsetof(AnimatedTextureActorTaskOwner, animation_260) == 0x260, "actor animation data slot is retail +0x260");
_Static_assert(sizeof(AnimatedTextureActorTaskOwner) <= 0x270, "the actor payload is 0x270 bytes");

extern RuntimeState event_flag_bits;
extern RouteMenuState party_route;
extern f32 fog_near;
extern f32 fog_far;
extern s32 player_ship_placed;
extern FieldActor *player_actor;
extern RouteTask *field_route_task;
extern f32 view_near;

extern f32 world_wrapped_distance_falloff(s32, s32, f32, f32);
extern void effect_quad_draw(s32 mode, void *render);
extern void route_task_release_models(RouteTask *task);
extern int field_object_register_textures(AnimatedTextureActorSetupState *state);
extern int object_textures_register(PathFollowerSetupRouteObject *route);
extern s32 stage_is_open_sky(void);
extern s32 fade_layer_object_shown(AnimatedTextureActorTaskOwner* owner);
extern void *stage_block_find_or_allocate(int entry_id, u32 size);
extern void route_object_fade_set_floats(f32, f32);
extern void route_object_fade_set_colour(u32);
extern void route_task_release(RouteTask *task);
extern void angle_pitch_and_yaw_of_vector(s32 rotation[3], const Vec3f *vector);
extern void keyframe_animation_advance(void* model);
extern void keyframe_animation_start(void *animation, void *data, u32 length, s32 mode);
extern void texture_slot_free_allocation(void* model);
extern void *texture_slot_allocate_placeholder(AnimatedTextureActorSetupResource *resource);
extern void texture_slot_free_buffers(AnimatedTextureActorSetupResource *resource);
extern void texture_slot_init_buffers(AnimatedTextureActorSetupResource *resource, void *field_E4, void *field_100, void *field_20);
extern int words_blocks_equal(const void *left, const void *right, s32 count);
extern void arena_free_list0_clone(AnimatedTextureActorSetupResource *resource);
extern int arena_stage_block_was_allocated(void);
extern void *arena_allocate_tracked(s32 size);
extern void route_object_draw_scroll_slot(AnimatedTextureActorTaskOwner* owner);
extern void route_object_draw_plain_wrapped(FieldActor *route);
extern void actor_switch_motion(s32 index, PathFollowerSetupRouteObject *route, f32 value);
extern void motion_drive_targets_from_path(RoutePath *path, Vec3f *current, f32 frame, Vec3f *next);
extern void texcoord_clear_tree_flags(void *resource);
extern void texcoord_scroll_v_tree(void* parser, s16 value);
extern void texcoord_scroll_u_tree(void* parser, s16 value);
extern void pool_resource_set_matrices(RouteResource *resource);
extern void pool_resource_moved(RouteResource *resource);
extern RouteResource *collision_resource_find(u16 first, int second);
extern SurfaceTrailSpawnerTaskChild *task_create_payload_after_parent(SurfaceTrailSpawnerTaskTask *parent, void (*callback)(void *), s32 size);
extern void texture_cache_release_list(void *resource, s32 mode);
extern s32 texture_cache_register_list(void *resource);
extern void fn_8024DA8C(void);
extern s32 fn_8025A1A4(f32);
extern u32 game_rand(void);
extern double fn_802629B0(double y, double x);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern f32 angle_cosine_16bit(s32 angle);
extern f32 angle_sine_16bit(s32 angle);
extern f32 math_signed_sqrt(double value);
extern void render_matrix_transform_point(s32 matrix, Vec3f *input, Vec3f *output);
extern void render_matrix_rotate_y(s32 matrix, s32 angle);
extern void render_matrix_set_identity(s32 matrix);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void render_set_depth_test(s32 enabled, s32 mode, s32 update);
extern void view_set_near_far(f32 x, f32 z);

s32 path_follower_fade_by_player_distance(RouteObject *object);
void path_follower_place_facing_ahead(PathFollowerPlaceFacingAheadRouteObject *object);
void path_follower_place_from_lead(PathFollowerPlaceFromLeadRouteObject *object);
void path_follower_setup(PathFollowerSetupRouteObject *route);
void path_follower_task(RouteTask *task);
void path_follower_bobbing_task(RouteTask *task);
void bobbing_follower_lead_task(RouteTask *task);
void path_follower_facing_task(RouteTask *task);
void stage0209_route_script(void* object);
void stage0107_route_script(void* object);
void surface_trail_spawner_task(SurfaceTrailSpawnerTaskTask *task);
void footprint_quad_task(FootprintQuadTaskTask *task);
void *object_command_record_next(ObjectCommandRecordNextRecord *record, int value_wide);
void *command_record_find_key(ObjectCommandRecordNextRecord *record, int value_wide);
s32 object_commands_dispatch(ObjectCommandsDispatchOwner *owner, ObjectCommandsDispatchEntry *table, s32 count);
void fld_fogch_task(FldFogchTaskObject *object);
void animated_texture_actor_setup(AnimatedTextureActorSetupState *state);
void animated_texture_actor_task(AnimatedTextureActorTaskTask* task);

/* --- 0x800D3598: fade a path follower by its distance from the player --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
#pragma STDC FP_CONTRACT ON /* skies: on */

/*
 * path_follower_fade_by_player_distance: fade a path follower by its distance from the player.
 *
 * Game: while the follower's state (+0x184) is 0 sets its fade (+0x1C) from the distance to the
 *   player (player_actor): opaque when near, falling with distance, and past the far limit marks
 *   state 1.
 * In: the follower.
 * Out: the state.
 * Side effects: writes the fade and state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 path_follower_fade_by_player_distance(RouteObject *object)
{
    s32 state;
    f32 x;
    f32 y;
    f32 z;
    f32 distance;

    state = object->state_184;
    if (state == 0 && player_actor != 0) {
        x = object->x_B4 - player_actor->position.x;
        y = object->y_B8 - player_actor->position.y;
        z = object->z_BC - player_actor->position.z;
        distance = (x * x) + (y * y) + (z * z);

        if (12250000.0f < distance) {
            object->distance_1C = -1.0f;
            state = 1;
        } else if (9000000.0f >= distance) {
            object->distance_1C = 0.0f;
        } else {
            object->distance_1C =
                -(math_signed_sqrt(distance) - 3000.0f) /
                500.0f;
        }
    }

    return state;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800D3668: place a path follower on its path, facing along it --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * path_follower_place_facing_ahead: place a path follower on its path, facing along it.
 *
 * Game: wraps the phase to the path's length, samples the path for the position (each whole lap
 *   turns it 45 degrees about Y), samples a second point the look-ahead offset further on and
 *   turns the follower to face it in the horizontal plane.
 * In: the follower.
 * Out: none.
 * Side effects: writes the position (+0xB4), rotation (+0x44) and phase.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void path_follower_place_facing_ahead(PathFollowerPlaceFacingAheadRouteObject *object)
{
    Vec3f current;
    Vec3f output;
    f32 frame;
    f32 period;
    s32 whole;
    RoutePath *path;

    frame = object->phase_step_254;
    whole = (s32)(frame / object->phase_period_258);
    if (whole != 0) {
        frame -= object->phase_period_258 * (f32)whole;
    }
    object->phase_18C = frame;

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    motion_drive_targets_from_path(((RoutePath *)skies_host_address(object->path_E8)), &current, object->phase_18C, 0);
    render_matrix_set_identity(0);
    render_matrix_rotate_y(0, -(whole << 13));
    render_matrix_transform_point(0, &current, &object->position_B4);

    frame = object->phase_step_254 + object->phase_offset_250;
    if (0.0f > object->phase_offset_250 && 0.0f > frame) {
        frame += (f32)object->field_210;
    }
    period = object->phase_period_258;
    path = ((RoutePath *)skies_host_address(object->path_E8));
    whole = (s32)(frame / period);
    if (whole != 0) {
        frame -= period * (f32)whole;
    }
    motion_drive_targets_from_path(path, &current, frame, 0);
    render_matrix_set_identity(0);
    render_matrix_rotate_y(0, -(whole << 13));
    render_matrix_transform_point(0, &current, &output);
    render_matrix_pop();

    output.x -= object->position_B4.x;
    output.y = 0.0f;
    output.z -= object->position_B4.z;
    angle_pitch_and_yaw_of_vector(object->rotation_44, &output);

    object->rotation_44[1] = (-object->rotation_44[1]) & 0xFFFF;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800D3824: place a path follower relative to the lead object --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * path_follower_place_from_lead: place a path follower relative to the lead object.
 *
 * Game: as path_follower_place_facing_ahead but keeps the pitch too (orientation +0xC0) and stores the position
 *   relative to the lead object (field_route_task), whose +0x48 word it copies.
 * In: the follower.
 * Out: none.
 * Side effects: writes the position, orientation and phase.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void path_follower_place_from_lead(PathFollowerPlaceFromLeadRouteObject *object)
{
    PathFollowerPlaceFromLeadRouteObject *reference;
    Vec3f current;
    Vec3f output;
    f32 frame;
    f32 period;
    s32 whole;
    RoutePath *path;

    reference = (*(RouteGlobal * *)&field_route_task)->object_24;
    frame = object->phase_step_254;
    whole = (s32)(frame / object->phase_period_258);
    if (whole != 0) {
        frame -= object->phase_period_258 * (f32)whole;
    }
    object->phase_18C = frame;

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    motion_drive_targets_from_path(((RoutePath *)skies_host_address(object->path_E8)), &current, object->phase_18C, 0);
    render_matrix_set_identity(0);
    render_matrix_rotate_y(0, -(whole << 13));
    render_matrix_transform_point(0, &current, &object->position_B4);

    frame = object->phase_step_254 + object->phase_offset_250;
    if (0.0f > object->phase_offset_250 && 0.0f > frame) {
        frame += (f32)object->field_210;
    }
    period = object->phase_period_258;
    path = ((RoutePath *)skies_host_address(object->path_E8));
    whole = (s32)(frame / period);
    if (whole != 0) {
        frame -= period * (f32)whole;
    }
    motion_drive_targets_from_path(path, &current, frame, 0);
    render_matrix_set_identity(0);
    render_matrix_rotate_y(0, -(whole << 13));
    render_matrix_transform_point(0, &current, &output);
    render_matrix_pop();

    output.x -= object->position_B4.x;
    output.y -= object->position_B4.y;
    output.z -= object->position_B4.z;
    angle_pitch_and_yaw_of_vector(&object->orientation_C0, &output);

    object->field_48 = reference->field_48;
    object->position_B4.x -= reference->position_B4.x;
    object->position_B4.y -= reference->position_B4.y;
    object->position_B4.z -= reference->position_B4.z;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800D3A20: set up a path follower from its parameters --- */

/*
 * path_follower_setup: set up a path follower from its parameters.
 *
 * Game: registers its textures and reads speed (word 9), look-ahead (word 10), start phase (word
 *   11) and start delay (word 12), each over a divisor; takes the path's length; then restores
 *   phase, delay and vertical speed from the stage's saved block when there is one.
 * In: the follower.
 * Out: none.
 * Side effects: writes the follower; may allocate the saved block.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void path_follower_setup(PathFollowerSetupRouteObject *route) {
    RouteEntry *entry;
    RouteTable *table;
    s32 value;
    void *record;
    f32 phase;

    object_textures_register(route);
    route->z_BC = 0.0f;
    route->y_B8 = 0.0f;
    route->x_B4 = 0.0f;
    route->field_15C = 0;
    route->field_16C = 1;

    entry = ((RouteEntry *)skies_host_address(((RouteGroup *)skies_host_address(route->group_1C8))->entry_10));
    value = entry->kind > 8 ? entry->value_24 : 0;
    phase = (f32)value / 100.0f;
    route->phase_24C = phase;
    actor_switch_motion(0, route, 0.0f);

    value = entry->kind > 9 ? entry->value_28 : 0;
    if (0.0f > phase) {
        value = -value;
    }
    route->phase_250 = (f32)value / 100.0f;

    value = entry->kind > 10 ? entry->value_2C : 0;
    route->phase_254 = (f32)value / 100.0f;

    value = entry->kind > 11 ? entry->value_30 : 0;
    route->field_20C = value;
    route->field_180 = value;

    table = (RouteTable *)((RouteTable *)skies_host_address(route->path_E8));
    if (table != 0) {
        value = table->count_04 - 1;
        route->phase_258 = (f32)value;
        route->field_210 = value << 3;
    }

    record = ((void * (*)(u32, u32))stage_block_find_or_allocate)((u16)((RouteGroup *)skies_host_address(route->group_1C8))->entry_04, 12);
    if (arena_stage_block_was_allocated() == 0) {
        route->phase_254 = *(f32 *)record;
        route->field_180 = *(s32 *)((u8 *)record + 4);
        route->field_15C = *(f32 *)((u8 *)record + 8);
    }
}

/* --- 0x800D3C00: task of an object that rides a path behind the lead --- */

/*
 * path_follower_task: task of an object that rides a path behind the lead.
 *
 * Game: only in stages 107d and 209a does it move: waits for the lead (state 4), links its
 *   collision resource to its pose, then each frame after its start delay advances along the path
 *   (while the field runs), flags the resource moved and fades by distance from the player.
 *   Elsewhere it is only drawn. At the end saves phase, delay and vertical speed in the stage
 *   block.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void path_follower_task(RouteTask *task)
{
    FieldActor *route;

    route = task->route_24;
    fade_layer_object_shown(route);

    switch (task->state_19) {
    case 0:
    case 0xFE:
        path_follower_setup(route);
        if (route->current_E8 != 0) {
            s32 special = 0;

            if (party_route.route_id_04 == 0x6B) {
                if (party_route.route_letter_08 == 'd') {
                    special = 1;
                }
            } else if (party_route.route_id_04 == 0xD1 &&
                       party_route.route_letter_08 == 'a') {
                special = 1;
            }
            if (special != 0) {
                task->state_19 = 1;
                break;
            }
        }
        task->state_19 = 3;
        break;

    case 1:
        if (field_route_task->state_19 != 4) {
            break;
        }
        path_follower_place_from_lead(route);
        if (route->input != 0) {
            RouteResource *resource;

            resource = collision_resource_find(0xFFFF, (u16)((PathFollowerTaskRouteGroup *)skies_host_address(route->input))->entry_04);
            route->attached_1B4 = skies_guest_address(resource);
            if (resource != 0) {
                resource->link_1C = skies_guest_address((u8 *)route + 0x38);
                resource->link_24 = skies_guest_address((u8 *)route + 0x44);
                resource->link_28 = skies_guest_address((u8 *)route + 0xB4);
                resource->link_2C = skies_guest_address((u8 *)route + 0xC0);
                pool_resource_set_matrices(resource);
            }
        }
        task->state_19 = 2;
        break;

    case 2:
        if (route->attached_1B4 != 0) {
            pool_resource_moved(((RouteResource *)skies_host_address(route->attached_1B4)));
        }
        if (route->timer <= 0) {
            path_follower_place_from_lead(route);
            if ((event_flag_bits.flags_E8 & 1) != 0) {
                f32 zero = 0.0f;

                route->progress_254 =
                    route->progress_254 + route->speed_24C;
                if (zero <= route->speed_24C) {
                    if (route->progress_254 > (f32)route->delay_210) {
                        route->progress_254 -= (f32)route->delay_210;
                    }
                } else if (route->progress_254 < zero) {
                    route->progress_254 += (f32)route->delay_210;
                }
            }
            {
                RouteResource *resource = ((RouteResource *)skies_host_address(route->attached_1B4));

                if (resource != 0) {
                if (words_blocks_equal(((void *)skies_host_address(resource->link_24)), (u8 *)resource + 0x48,
                                0x0C) == 0) {
                    resource->flags_06 |= 1;
                }
                if (words_blocks_equal(((void *)skies_host_address(resource->link_28)), (u8 *)resource + 0x54,
                                0x0C) == 0 ||
                    words_blocks_equal(((void *)skies_host_address(resource->link_2C)), (u8 *)resource + 0x60,
                                0x0C) == 0) {
                    resource->flags_06 |= 2;
                }
            }
            }
        } else {
            route->timer--;
        }
        path_follower_fade_by_player_distance(route);
        route_object_draw_plain_wrapped(route);
        break;

    case 3:
        route_object_draw_plain_wrapped(route);
        break;

    default:
        {
            void *record = stage_block_find_or_allocate(
                (u16)((PathFollowerTaskRouteGroup *)skies_host_address(route->input))->entry_04, 0x0C);

            *(f32 *)record = route->progress_254;
            *(s32 *)((u8 *)record + 4) = route->timer;
            *(f32 *)((u8 *)record + 8) = route->direction_y;
            route_task_release_models(task);
        }
        break;
    }
}

/* --- 0x800D3F00: task of a path rider that also bobs --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * path_follower_bobbing_task: task of a path rider that also bobs.
 *
 * Game: as path_follower_task without the delay and the fade: every so often gives the rider a vertical
 *   kick (5 frames, then 30 frames) that decays, added to its height.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void path_follower_bobbing_task(RouteTask *task)
{
    PathFollowerBobbingTaskRouteObject *route;

    route = task->route_24;
    fade_layer_object_shown(route);

    switch (task->state_19) {
    case 0:
    case 0xFE:
        path_follower_setup(route);
        if (route->path_E8 != 0) {
            s32 special = 0;

            if (party_route.route_id_04 == 0x6B) {
                if (party_route.route_letter_08 == 'd') {
                    special = 1;
                }
            } else if (party_route.route_id_04 == 0xD1 &&
                       party_route.route_letter_08 == 'a') {
                special = 1;
            }
            if (special != 0) {
                task->state_19 = 1;
                break;
            }
        }
        task->state_19 = 3;
        break;

    case 1:
        if (field_route_task->state_19 != 4) {
            break;
        }
        path_follower_place_from_lead(route);
        if (route->group_1C8 != 0) {
            RouteResource *resource;

            resource = collision_resource_find(0xFFFF, (u16)((PathFollowerTaskRouteGroup *)skies_host_address(route->group_1C8))->entry_04);
            route->resource_1B4 = skies_guest_address(resource);
            if (resource != 0) {
                resource->link_1C = skies_guest_address((u8 *)route + 0x38);
                resource->link_24 = skies_guest_address((u8 *)route + 0x44);
                resource->link_28 = skies_guest_address((u8 *)route + 0xB4);
                resource->link_2C = skies_guest_address((u8 *)route + 0xC0);
                pool_resource_set_matrices(resource);
            }
        }
        task->state_19 = 2;
        break;

    case 2:
        if (route->resource_1B4 != 0) {
            pool_resource_moved(((RouteResource *)skies_host_address(route->resource_1B4)));
        }
        path_follower_place_from_lead(route);
        if ((event_flag_bits.flags_E8 & 1) != 0) {
            f32 zero = 0.0f;

            route->phase_254 =
                route->phase_254 + route->phase_offset_24C;
            if (zero <= route->phase_offset_24C) {
                if (route->phase_254 > (f32)route->field_210) {
                    route->phase_254 -= (f32)route->field_210;
                }
            } else if (route->phase_254 < zero) {
                route->phase_254 += (f32)route->field_210;
            }
        }
        if ((event_flag_bits.flags_E8 & 1) == 0) {
            route->position_B4[1] =
                route->position_B4[1] + route->field_15C;
        } else {
            if (route->field_180 <= 0) {
                if (route->field_214 == 0) {
                    route->field_214++;
                    route->field_15C = 0.25f;
                    route->field_180 = 5;
                } else {
                    route->field_214 = 0;
                    route->field_15C = 0.2f;
                    route->field_180 = 30;
                }
            } else {
                route->field_180--;
            }
            route->position_B4[1] =
                route->position_B4[1] + route->field_15C;
            {
                f32 velocity = route->field_15C;
                f32 zero = 0.0f;

                if (0.2f < velocity) {
                    route->field_15C = -0.25f;
                } else if (-0.2f > velocity) {
                    route->field_15C = zero;
                } else if (zero < velocity) {
                    route->field_15C = -0.2f;
                } else if (zero > velocity) {
                    route->field_15C = zero;
                }
            }
        }

        {
            RouteResource *resource = ((RouteResource *)skies_host_address(route->resource_1B4));

            if (resource != 0) {
                if (words_blocks_equal(((void *)skies_host_address(resource->link_24)), (u8 *)resource + 0x48,
                                0x0C) == 0) {
                    resource->flags_06 |= 1;
                }
                if (words_blocks_equal(((void *)skies_host_address(resource->link_28)), (u8 *)resource + 0x54,
                                0x0C) == 0 ||
                    words_blocks_equal(((void *)skies_host_address(resource->link_2C)), (u8 *)resource + 0x60,
                                0x0C) == 0) {
                    resource->flags_06 |= 2;
                }
            }
        }
        route_object_draw_plain_wrapped(route);
        break;

    case 3:
        route_object_draw_plain_wrapped(route);
        break;

    default:
        {
            void *record = stage_block_find_or_allocate(
                (u16)((PathFollowerTaskRouteGroup *)skies_host_address(route->group_1C8))->entry_04, 0x0C);

            *(f32 *)record = route->phase_254;
            *(s32 *)((u8 *)record + 4) = route->field_180;
            *(f32 *)((u8 *)record + 8) = route->field_15C;
            route_task_release_models(task);
        }
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800D42B8: the lead bobbing path follower task --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the task's slot 0 is at host +0x28 (task.h); the actor (its 0x270-byte payload)
 * keeps its retail layout, so its path (+0xE8), attached resource (+0x1B4) and
 * record (+0x1C8) slots hold guest addresses (guest.h). The reference actor
 * receives the record slot as it is. The attached resource (an collision_resource_find pool
 * node) keeps its retail 0x90-byte layout (ground_pool.h), so the transform pointers
 * it binds to the actor (+0x1C, +0x24, +0x28, +0x2C) are guest addresses too.
 *
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008 and Decision 0009 (task header and actor
 * layout).
 *
 * As path_follower_bobbing_task, but a special follower also hands its record and phase to the
 * reference task's actor and sets that task to state 3.
 */

void bobbing_follower_lead_task(RouteTask *task)
{
    BobbingFollowerLeadTaskRouteObject *route;

    route = task->route_24;
    fade_layer_object_shown(route);

    switch (task->state_19) {
    case 0:
    case 0xFE:
        path_follower_setup(route);
        if (route->path_E8 != 0) {
            s32 special = 0;

            if (party_route.route_id_04 == 0x6B) {
                if (party_route.route_letter_08 == 'd') {
                    special = 1;
                }
            } else if (party_route.route_id_04 == 0xD1 &&
                       party_route.route_letter_08 == 'a') {
                special = 1;
            }
            if (special != 0) {
                RouteTask *global_task = field_route_task;
                BobbingFollowerLeadTaskRouteObject *global_route = global_task->route_24;

                global_route->group_1C8 = route->group_1C8;
                global_route->phase_254 = route->phase_254;
                global_task->state_19 = 3;
                task->state_19 = 1;
                break;
            }
        }
        task->state_19 = 3;
        break;

    case 1:
        if (field_route_task->state_19 != 4) {
            break;
        }
        path_follower_place_from_lead(route);
        if (route->group_1C8 != 0) {
            BobbingFollowerLeadTaskRouteResource *resource;

            resource = ((BobbingFollowerLeadTaskRouteResource * (*)(u16, u16))collision_resource_find)(0xFFFF, (u16)((BobbingFollowerLeadTaskRouteGroup *)HOST(route->group_1C8))->entry_04);
            route->resource_1B4 = GUEST(resource);
            if (resource != 0) {
                resource->link_1C = GUEST((u8 *)route + 0x38);
                resource->link_24 = GUEST((u8 *)route + 0x44);
                resource->link_28 = GUEST((u8 *)route + 0xB4);
                resource->link_2C = GUEST((u8 *)route + 0xC0);
                pool_resource_set_matrices(resource);
            }
        }
        task->state_19 = 2;
        break;

    case 2:
        if (route->resource_1B4 != 0) {
            pool_resource_moved((BobbingFollowerLeadTaskRouteResource *)HOST(route->resource_1B4));
        }
        path_follower_place_from_lead(route);
        if ((event_flag_bits.flags_E8 & 1) != 0) {
            f32 zero = 0.0f;

            route->phase_254 =
                route->phase_254 + route->phase_offset_24C;
            if (zero <= route->phase_offset_24C) {
                if (route->phase_254 > (f32)route->field_210) {
                    route->phase_254 -= (f32)route->field_210;
                }
            } else if (route->phase_254 < zero) {
                route->phase_254 += (f32)route->field_210;
            }
        }
        if ((event_flag_bits.flags_E8 & 1) == 0) {
            route->position_B4[1] =
                route->position_B4[1] + route->field_15C;
        } else {
            if (route->field_180 <= 0) {
                if (route->field_214 == 0) {
                    route->field_214++;
                    route->field_15C = 0.25f;
                    route->field_180 = 5;
                } else {
                    route->field_214 = 0;
                    route->field_15C = 0.2f;
                    route->field_180 = 30;
                }
            } else {
                route->field_180--;
            }
            route->position_B4[1] =
                route->position_B4[1] + route->field_15C;
            {
                f32 velocity = route->field_15C;
                f32 zero = 0.0f;

                if (0.2f < velocity) {
                    route->field_15C = -0.25f;
                } else if (-0.2f > velocity) {
                    route->field_15C = zero;
                } else if (zero < velocity) {
                    route->field_15C = -0.2f;
                } else if (zero > velocity) {
                    route->field_15C = zero;
                }
            }
        }

        {
            BobbingFollowerLeadTaskRouteResource *resource = (BobbingFollowerLeadTaskRouteResource *)HOST(route->resource_1B4);

            if (resource != 0) {
                if (words_blocks_equal(HOST(resource->link_24), (u8 *)resource + 0x48,
                                0x0C) == 0) {
                    resource->flags_06 |= 1;
                }
                if (words_blocks_equal(HOST(resource->link_28), (u8 *)resource + 0x54,
                                0x0C) == 0 ||
                    words_blocks_equal(HOST(resource->link_2C), (u8 *)resource + 0x60,
                                0x0C) == 0) {
                    resource->flags_06 |= 2;
                }
            }
        }
        route_object_draw_plain_wrapped(route);
        break;

    case 3:
        route_object_draw_plain_wrapped(route);
        break;

    default:
        {
            void *record = stage_block_find_or_allocate(
                (u16)((BobbingFollowerLeadTaskRouteGroup *)HOST(route->group_1C8))->entry_04, 0x0C);

            *(f32 *)record = route->phase_254;
            *(s32 *)((u8 *)record + 4) = route->field_180;
            *(f32 *)((u8 *)record + 8) = route->field_15C;
            route_task_release_models(task);
        }
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800D4690: task of an object that rides a path facing ahead --- */

/*
 * path_follower_facing_task: task of an object that rides a path facing ahead.
 *
 * Game: outside stages 107d and 209a waits; there, once the player has a floor record, reads speed
 *   and look-ahead, and each frame places itself with path_follower_place_facing_ahead and advances the phase while
 *   the field runs.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void path_follower_facing_task(RouteTask *task)
{
    PathFollowerFacingTaskRouteObject *route = task->route_24;

    switch (task->state_19) {
    case 0:
    case 0xFE: {
        s32 special = 0;

        if (party_route.route_id_04 == 0x6B) {
            if (party_route.route_letter_08 == 'd') {
                special = 1;
            }
        } else if (party_route.route_id_04 == 0xD1 &&
                   party_route.route_letter_08 == 'a') {
            special = 1;
        }
        if (special != 0) {
            task->state_19 = 2;
        } else {
            task->state_19 = 1;
        }
        break;
    }

    case 3:
        if ((*(FieldActor * *)&player_actor) != 0 && (*(FieldActor * *)&player_actor)->collision != 0) {
            RouteClock *clock = ((RouteClock *)skies_host_address(((PathFollowerFacingTaskRouteGroup *)skies_host_address(route->group_1C8))->clock_10));
            s32 value;
            f32 offset;

            value = clock->frame_00 > 8 ? clock->value_24 : 0;
            offset = (f32)value / 100.0f;
            route->phase_offset_24C = offset;
            actor_switch_motion(0, route, 0.0f);
            value = clock->frame_00 > 0xC ? clock->value_34 : 0;
            if (0.0f > offset) {
                value = -value;
            }
            route->phase_step_250 = (f32)value / 100.0f;
            if (route->path_E8 != 0) {
                s32 count = ((PathFollowerFacingTaskRoutePath *)skies_host_address(route->path_E8))->count_04 - 1;

                route->phase_period_258 = (f32)count;
                route->field_210 = count << 3;
            }
            path_follower_place_facing_ahead(route);
            task->state_19 = 4;
        }
        break;

    case 4:
        path_follower_place_facing_ahead(route);
        if ((event_flag_bits.flags_E8 & 1) != 0) {
            f32 zero = 0.0f;

            route->phase_254 = route->phase_254 + route->phase_offset_24C;
            if (zero <= route->phase_offset_24C) {
                if (route->phase_254 > (f32)route->field_210) {
                    route->phase_254 -= (f32)route->field_210;
                }
            } else if (route->phase_254 < zero) {
                route->phase_254 += (f32)route->field_210;
            }
        }
        break;

    case 1:
    case 2:
        break;

    default:
        route_task_release(task);
        break;
    }
}

/* --- 0x800D4944: route script "stage0209" --- */

/* Route script "stage0209" (lbl_802E2888): runs the phase driver. */
void stage0209_route_script(void* object) {
    path_follower_facing_task(object);
}

/* --- 0x800D4964: route script "stage0107" --- */

/* Route script "stage0107" (lbl_802E2888): runs the phase driver. */
void stage0107_route_script(void* object) {
    path_follower_facing_task(object);
}

/* --- 0x800D4984: task that leaves quads behind the player on a surface --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * surface_trail_spawner_task: task that leaves quads behind the player on a surface.
 *
 * Game: while the player moves, and fewer than the limit live, by chance each frame spawns a
 *   footprint_quad_task child behind the player: only on the surface kind the parameters name and
 *   between two heights, or (kind 200) off the numbered surfaces and above a speed. The child
 *   gets its size, fades, drift and a pointer to the shared live count.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void surface_trail_spawner_task(SurfaceTrailSpawnerTaskTask *task)
{
    SurfaceTrailSpawnerTaskPayload *payload;
    SurfaceTrailSpawnerTaskChild *child;
    SurfaceTrailSpawnerTaskParams *params;
    SurfaceTrailSpawnerTaskOwner *owner;
    s32 angle;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    f32 jitter_x;
    f32 jitter_z;
    f32 speed;
    f32 vx;
    f32 vz;
    u32 flags;
    u32 kind;

    owner = task->owner_24;
    params = ((SurfaceTrailSpawnerTaskParams *)skies_host_address(((SurfaceTrailSpawnerTaskGroup *)skies_host_address(owner->group_1C8))->params_10));
    if ((*(FieldActor * *)&player_actor) == 0) {
        return;
    }
    switch (task->state_19) {
    case 0:
        texture_cache_register_list(((void *)skies_host_address(owner->resource_100)));
        task->state_19++;
    case 1:
        dx = (*(FieldActor * *)&player_actor)->position.x - (*(FieldActor * *)&player_actor)->target.x;
        dy = (*(FieldActor * *)&player_actor)->position.y - (*(FieldActor * *)&player_actor)->target.y;
        dz = (*(FieldActor * *)&player_actor)->position.z - (*(FieldActor * *)&player_actor)->target.z;
        if (player_ship_placed == 0) {
            return;
        }
        if (owner->live_count_20C >= params->max_count_40) {
            return;
        }
        if (params->surface_kind_44 != 200) {
            flags = ((SurfaceTrailSpawnerTaskSurface *)skies_host_address((*(FieldActor * *)&player_actor)->collision))->flags_24;
            kind = (flags >> 8) & 0x7F;
            if ((u8)(flags >> 8) == 0) {
                return;
            }
            if ((s32)kind != params->surface_kind_44) {
                return;
            }
            if ((*(FieldActor * *)&player_actor)->position.y < params->min_y_4C || (*(FieldActor * *)&player_actor)->position.y > params->max_y_48) {
                return;
            }
            if (0.0f == dx && 0.0f == dz) {
                dx = angle_sine_16bit((*(FieldActor * *)&player_actor)->angle);
                dz = angle_cosine_16bit((*(FieldActor * *)&player_actor)->angle);
            }
        } else {
            flags = ((SurfaceTrailSpawnerTaskSurface *)skies_host_address((*(FieldActor * *)&player_actor)->collision))->flags_24;
            kind = (flags >> 8) & 0x7F;
            if ((u8)(flags >> 8) != 0 && kind <= 7) {
                return;
            }
            if (math_signed_sqrt(dx * dx + dz * dz) <= params->min_speed_14) {
                return;
            }
        }
        if (!(1.0f / 32768.0f * (s32)game_rand() > params->chance_04)) {
            return;
        }
        child = task_create_payload_after_parent(task, footprint_quad_task, 0xB0);
        if (child == 0) {
            return;
        }
        angle = (s32)((u32)(*(FieldActor * *)&player_actor)->angle - (u32)(*(FieldActor * *)&player_actor)->prev_angle);
        distance = params->distance_10 * (1.0f / 32768.0f * (s32)game_rand());
        game_rand();
        jitter_x = 1.0f / 32768.0f * (s32)game_rand() - 0.5;
        jitter_z = 1.0f / 32768.0f * (s32)game_rand() - 0.5;
        payload = child->payload_24 = &child->payload_40;
        payload->resource_04 = ((void *)skies_host_address(owner->resource_100));
        payload->y_6C = params->height_spread_0C * (1.0f / 32768.0f * (s32)game_rand() - 0.5f) + (*(FieldActor * *)&player_actor)->position.y +
                        dy * params->lift_3C;
        if (payload->y_6C > 130.0f) {
            payload->y_6C = 130.0f;
        }
        child->value_20 = -64.0f;
        payload->field_74 = 0;
        payload->field_78 = 0;
        payload->field_7C = 0;
        payload->scale_x_80 = params->scale_x_18;
        payload->scale_y_84 = params->scale_y_1C;
        payload->scale_z_88 = 1.0f;
        payload->alpha_A8 = params->alpha_34;
        payload->fade_in_9C = params->fade_in_28;
        payload->fade_out_A0 = params->fade_out_2C;
        payload->end_A4 = params->end_30;
        payload->positions_58 = payload->positions_08;
        payload->colors_5C = payload->colors_38;
        payload->coords_60 = payload->coords_48;
        payload->count_64 = 4;
        payload->positions_58[0].x = -1.0f;
        payload->positions_58[0].y = -1.0f;
        payload->positions_58[1].x = 1.0f;
        payload->positions_58[1].y = -1.0f;
        payload->positions_58[2].x = 1.0f;
        payload->positions_58[2].y = 1.0f;
        payload->positions_58[3].x = -1.0f;
        payload->positions_58[3].y = 1.0f;
        payload->coords_60[0].s = 0;
        payload->coords_60[0].t = 0;
        payload->coords_60[1].s = 0x100;
        payload->coords_60[1].t = 0;
        payload->coords_60[2].s = 0x100;
        payload->coords_60[2].t = 0x100;
        payload->coords_60[3].s = 0;
        payload->coords_60[3].t = 0x100;
        payload->positions_58[0].z = 0.0f;
        payload->colors_5C[0] = 0xFFFFFF;
        payload->positions_58[1].z = 0.0f;
        payload->colors_5C[1] = 0xFFFFFF;
        payload->positions_58[2].z = 0.0f;
        payload->colors_5C[2] = 0xFFFFFF;
        payload->positions_58[3].z = 0.0f;
        payload->colors_5C[3] = 0xFFFFFF;
        angle = (s32)((u32)angle * (u32)params->turn_38);
        angle = (s32)((u32)angle + (u32)(s32)(10430.381f * (f32)fn_802629B0(dz, dx)));
        speed = math_signed_sqrt(dx * dx + dz * dz);
        vx = speed * angle_cosine_16bit(angle);
        vz = speed * angle_sine_16bit(angle);
        payload->x_68 = jitter_x * params->spread_08 + (vx * distance + (*(FieldActor * *)&player_actor)->position.x);
        payload->z_70 = jitter_z * params->spread_08 + (vz * distance + (*(FieldActor * *)&player_actor)->position.z);
        payload->velocity_x_8C = (-vx * params->speed_20) / speed;
        payload->velocity_y_90 = 0.0f;
        payload->velocity_z_94 = (-vz * params->speed_20) / speed;
        owner->live_count_20C = (s32)((u32)owner->live_count_20C + 1);
        payload->counter_AC = &owner->live_count_20C;
        break;
    case 0xFF:
        if (owner->resource_100 != 0) {
            texture_cache_release_list(((void *)skies_host_address(owner->resource_100)), 0);
        }
        route_task_release(task);
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800D4F00: a footprint quad task --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the task header
 * is the host SkiesTask (task.h), so the parent pointer is at +0x08 with the flags,
 * state and priority at their retail +0x18/+0x19/+0x20 and slot 0 at host +0x28
 * (the decomp's view put them 4 bytes later). The 0xB0-byte payload takes
 * surface_trail_spawner_task's host view (0xC8 bytes, inside the creator's 2 x 0xB0 room): its
 * effect_quad_draw quad is at host +0x08, so the colours, position, velocity, fade
 * fields and counter move with it, and the quad is passed from +0x08 instead of
 * retail's +0x04. The player actor (player_actor, a host pointer) is read at retail
 * scalar offsets.
 *
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008 and Decision 0009 (task header).
 *
 * Ends with its parent. Moves by its velocity, takes its draw priority from its
 * depth, drifts with the player's motion, draws the quad with fog off, fades it in
 * and out over its life and, at the end, decrements the spawner's live count.
 *
 * Port: the quads are also the puffs of the world map's cloud banks, always white; in a
 * storm (--weather, docs/weather.md) they are darkened by skies_mist_shade (look_hooks.h),
 * which is 256, and changes nothing, without one.
 * Confirmed: puffs swelled white in a darkened bank and the picture's brightness jumped by up
 *   to 44 of 255; with the quads hidden, by 2 (Mac, 2026-12-25, 577355da). Darkened, by 9.6,
 *   and by 8.0 with the weather off (ce2dcb06).
 */

/* Host view, shared with surface_trail_spawner_task; the quad effect_quad_draw draws starts at +0x08. */

/*
 * flying_rock_draw (port; --rocks): draw a rock that flies past the ship as a solid stone.
 *
 * Game: inside a rock field (its surface kinds 4 and 5) surface_trail_spawner_task's quads are pictures of rocks; kind
 *   200's are another picture and stay as they are.
 * In: the quad's task, whose parent is the spawner.
 * Out: 1 when a stone was drawn, else 0.
 * Side effects: draws the stone, as large as the picture and shrunk where the picture is faded.
 * Confirmed: the kinds and their texture list and the stones in their place, from runs on the Mac (2026-12-25)
 */
static s32 flying_rock_draw(const FootprintQuadTaskTask *task) {
    const SurfaceTrailSpawnerTaskPayload *quad = (const SurfaceTrailSpawnerTaskPayload *)task->payload_24;
    const SurfaceTrailSpawnerTaskOwner *owner = ((const SurfaceTrailSpawnerTaskTask *)task->owner_08)->owner_24;
    const SurfaceTrailSpawnerTaskParams *params;
    f32 share;

    if (owner == 0) {
        return 0;
    }
    params = (const SurfaceTrailSpawnerTaskParams *)skies_host_address(((SurfaceTrailSpawnerTaskGroup *)skies_host_address(owner->group_1C8))->params_10);
    if ((params->surface_kind_44 != 4 && params->surface_kind_44 != 5) || quad->alpha_A8 <= 0) {
        return 0;
    }
    share = (f32)(quad->colors_5C[0] >> 24) / (f32)quad->alpha_A8;
    return skies_rocks_flying(quad, quad->resource_04, &quad->x_68, quad->scale_x_80 * share, quad->frame_98);
}

/*
 * mist_puff_alpha (port; --real-clouds): how opaque a puff of mist is, by how far it stands before the camera.
 *
 * Game: a puff (surface_trail_spawner_task's kind 200 in open sky, 0 in a cloud bank) flies at the camera, fills the
 *   picture and is gone in one step as it passes: a pale flash of a few pictures. Real clouds have the mist themselves.
 *   Its picture is a small one, and among them it shows its blocks as it grows: one of open sky is gone before that.
 * In: the quad's task, its alpha of 0 to 255, and its depth in view space (negative before the camera).
 * Out: the alpha to draw it with. Without real clouds, and for the rock fields' kinds 4 and 5, the one it was given.
 * Side effects: none.
 * Confirmed: with the puffs left out all nine flashes of a flight through a cloud wall were gone, and with them drawn
 *   they came at the same pictures with real clouds on or off (Mac, 2026-12-26, c42366c0)
 */
extern int skies_real_clouds_enabled(void); /* src/features/graphics/real_clouds.cpp */
static s32 mist_puff_alpha(const FootprintQuadTaskTask *task, s32 alpha, f32 depth) {
    const SurfaceTrailSpawnerTaskOwner *owner = ((const SurfaceTrailSpawnerTaskTask *)task->owner_08)->owner_24;
    const SurfaceTrailSpawnerTaskParams *params;
    f32 share;

    if (owner == 0 || !skies_real_clouds_enabled()) {
        return alpha;
    }
    params = (const SurfaceTrailSpawnerTaskParams *)skies_host_address(((SurfaceTrailSpawnerTaskGroup *)skies_host_address(owner->group_1C8))->params_10);
    if (params->surface_kind_44 == 4 || params->surface_kind_44 == 5) {
        return alpha;
    }
    if (params->surface_kind_44 != 200 && skies_cloud_walls_on != 0) {
        return 0; /* the bank it belongs to is a real cloud */
    }
    share = (-depth - 20.0f) / 70.0f; /* gone 20 units off, which the fastest crosses in two ticks */
    if (params->surface_kind_44 == 200 && share > 0.0f) {
        const f32 size = ((const SurfaceTrailSpawnerTaskPayload *)task->payload_24)->scale_x_80 / -depth; /* 0.12 is 300 pixels across at 1080 lines, 0.28 is 700 */
        const f32 fine = (0.28f - size) / 0.16f;
        if (fine < share) {
            share = fine;
        }
    }
    if (share <= 0.0f) {
        return 0;
    }
    return share >= 1.0f ? alpha : (s32)((f32)alpha * share);
}

void footprint_quad_task(FootprintQuadTaskTask *task) {
    FootprintQuadTaskPayload *payload;
    f32 output[3];
    s32 alpha;
    u32 color;

    payload = task->payload_24;
    if ((*(u8 *)((char *)task->owner_08 + 0x18) & 0x40) != 0) {
        task->flags_18 |= 0x40;
        return;
    }
    if ((*(FieldActor * *)&player_actor) == 0) {
        return;
    }

    switch (task->state_19) {
    case 0:
        payload->x_68 += payload->velocity_x_8C;
        payload->y_6C += payload->velocity_y_90;
        payload->z_70 += payload->velocity_z_94;
        render_matrix_transform_point(0, &payload->x_68, output);
        task->value_20 = output[2] * 0.00390625f + (-16.0f);
        if (task->value_20 > -16.0f) {
            task->value_20 = -16.0f;
        }

        if ((*(FieldActor * *)&player_actor)->position.x - (*(FieldActor * *)&player_actor)->target.x > 8400.0f) {
            payload->x_68 += 16800.0f;
        } else if ((*(FieldActor * *)&player_actor)->position.x - (*(FieldActor * *)&player_actor)->target.x < -8400.0f) {
            payload->x_68 -= 16800.0f;
        }
        if ((*(FieldActor * *)&player_actor)->position.z - (*(FieldActor * *)&player_actor)->target.z > 7200.0f) {
            payload->z_70 += 14400.0f;
        } else if ((*(FieldActor * *)&player_actor)->position.z - (*(FieldActor * *)&player_actor)->target.z < -7200.0f) {
            payload->z_70 -= 14400.0f;
        }

        fog_near = view_near;
        fog_far = -1200.0f;
        view_set_near_far(fog_near, fog_far);
        render_set_depth_test(1, 3, 0);
        if (skies_rocks_on == 0 || flying_rock_draw(task) == 0) { /* port: --rocks */
            effect_quad_draw(0, (void *)&payload->resource_04);
        }
        render_set_depth_test(1, 3, 1);

        if (payload->frame_98 < payload->fade_in_9C) {
            alpha = payload->alpha_A8 * payload->frame_98 /
                    payload->fade_in_9C;
        } else if (payload->frame_98 > payload->fade_out_A0) {
            alpha = payload->alpha_A8;
            alpha += (-payload->alpha_A8 *
                      (payload->frame_98 - payload->fade_out_A0)) /
                     (payload->end_A4 - payload->fade_out_A0);
        } else {
            alpha = payload->alpha_A8;
        }
        alpha = mist_puff_alpha(task, alpha, output[2]); /* skies: --real-clouds */
        /* skies: in a storm (--weather) a dark grey, a little blue as the haze behind it is */
        color = ((u32)alpha << 24) | (0xFF * skies_mist_shade >> 8) << 16 |
                (0xFF * (skies_mist_shade + (256 - skies_mist_shade) / 16) >> 8) << 8 |
                (0xFF * (skies_mist_shade + (256 - skies_mist_shade) / 8) >> 8);
        payload->color_5C[0] = color;
        payload->color_5C[1] = color;
        payload->color_5C[2] = color;
        payload->color_5C[3] = color;
        payload->frame_98++;
        if (payload->frame_98 >= payload->end_A4) {
            task->state_19 = 0xFF;
            task->value_20 = 0.0f;
        }
        break;
    case 0xFF:
        (*payload->counter_AC)--;
        task->flags_18 |= 0x40;
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800D5184: step to the next record of an object's command stream --- */

/* Returns the next {s16 length, s16 key} command record, or null when the
 * record is null, its key is 0 or `value` (remaining halfword pairs) is
 * not above length + 1. */
/*
 * object_command_record_next: step to the next record of an object's command stream.
 *
 * Game: records are {s16 length, s16 key} followed by length words.
 * In: a record, the pairs remaining (16-bit).
 * Out: the next record, or 0 at the end (null record, key 0, or nothing remaining).
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void *object_command_record_next(ObjectCommandRecordNextRecord *record, int value_wide) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    void *result = 0;

    if (record != 0 && record->value_02 != 0) {
        s16 current = record->value_00;
        int next = current + 1;

        if (value > next) {
            result = (char *)record + (next << 2);
        }
    }
    return result;
}

/* --- 0x800D51C0: finds the command record with key `value` in a {length, key} stream --- */

/* Finds the command record with key `value` in a {length, key} stream;
 * stops at a zero key and returns null when not found. No length bound. */
void *command_record_find_key(ObjectCommandRecordNextRecord *record, int value_wide) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 target;

    if (record == 0) {
        goto null_record;
    }
    target = value;
    while (record->value_02 != 0) {
        if (target == record->value_02) {
            break;
        }
        record = (ObjectCommandRecordNextRecord *)((char *)record + ((record->value_00 + 1) << 2));
    }
    if ((s16)value == record->value_02) {
        return record;
    }
    return 0;

null_record:
    return 0;
}

/* --- 0x800D5210: run an object's command stream through a handler table --- */

static inline s16 *object_commands_dispatch_next(s16 *cursor, s32 remaining)
{
    s16 *next = 0;

    if (cursor != 0 && cursor[1] != 0 && (s16)remaining > cursor[0] + 1) {
        next = cursor + (cursor[0] + 1) * 2;
    }
    return next;
}

/*
 * object_commands_dispatch: run an object's command stream through a handler table.
 *
 * Game: walks the commands after the eight fixed parameter words of the object's record; for each
 *   finds the table entry with the same key (and variant, when the entry names one) and calls its
 *   handler with the owner, object, the command's words and its length; stops when a handler
 *   returns 0 or no entry matches.
 * In: owner (object at +0x24), table of {key, variant, handler}, count.
 * Out: the last handler's result (1 for an entry without a handler), or 0.
 * Side effects: whatever the handlers do.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 object_commands_dispatch(ObjectCommandsDispatchOwner *owner, ObjectCommandsDispatchEntry *table, s32 count)
{
    ObjectCommandsDispatchObject *object = owner->object_24;
    s32 result = 0;
    s16 *cursor;
    s32 remaining;
    s16 variant;
    s32 i;
    ObjectCommandsDispatchEntry *entry;
    s16 key;

    if (object == 0 || count <= 0) {
        return 0;
    }
    if (object->item_1C8 != 0) {
        ObjectCommandsDispatchRecord *record = ((ObjectCommandsDispatchRecord *)skies_host_address(((ObjectCommandsDispatchItem *)skies_host_address(object->item_1C8))->record_10));

        if (record->count_00 > 8) {
            remaining = record->count_00 - 8;
            cursor = record->commands_24;
            do {
                key = cursor[1];
                if (key == 0) {
                    break;
                }
                variant = cursor[0];
                result = 0;
                i = count;
                entry = table;
                do {
                    if (key == entry->key_00) {
                        if (entry->variant_02 < 0 || variant == entry->variant_02) {
                            if (entry->handler_04 != 0) {
                                result = entry->handler_04(owner, object, cursor + 2, variant);
                            } else {
                                result = 1;
                            }
                        }
                        break;
                    }
                    i--;
                    entry++;
                } while (i > 0);
                cursor = object_commands_dispatch_next(cursor, remaining);
                remaining -= variant + 1;
                if (remaining <= 0) {
                    break;
                }
            } while (result != 0);
        }
    }
    return result;
}

/* --- 0x800D5348: fldFogch: fog colour and range blended by region (retires on the world map) --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void fld_fogch_task(FldFogchTaskObject *object) {
    FieldActor *global;
    FldFogchTaskState *state;
    f32 *record;
    f32 sumWeight;
    f32 sumFirst;
    f32 sumSecond;
    f32 sumRed;
    f32 sumGreen;
    f32 sumBlue;
    f32 x;
    f32 y;
    s32 red;
    s32 green;
    s32 blue;
    s32 i;
    u32 color;

    state = object->state_24;
    record = ((f32 *)skies_host_address(((FldFogchTaskInput *)skies_host_address(state->input_1C8))->records_10)) + 1;
    if (stage_is_open_sky() != 0) {
        object->state_19 = 0xFF;
    }
    if ((global = (*(FieldActor * *)&player_actor)) == 0) {
        return;
    }
    if (object->state_19 != 0xFF && player_ship_placed == 0) {
        return;
    }
    switch (object->state_19) {
    case 1:
        break;
    case 0:
    {
        sumBlue = sumGreen = sumRed = sumSecond = sumFirst = sumWeight = 0.0f;
        x = global->position.x;
        y = global->position.z;
        if (global->position.y > -150.0f) {
            for (i = 0; i < 7; i++) {
                f32 weight = world_wrapped_distance_falloff((s32)record[0], (s32)record[1], x, y);
                sumFirst = weight * record[2] + sumFirst;
                sumWeight += weight;
                sumSecond = weight * record[3] + sumSecond;
                sumRed = weight * record[4] + sumRed;
                sumGreen = weight * record[5] + sumGreen;
                sumBlue = weight * record[6] + sumBlue;
                record += 7;
            }
            sumFirst /= sumWeight;
            sumSecond /= sumWeight;
            red = fn_8025A1A4(sumRed / sumWeight);
            green = fn_8025A1A4(sumGreen / sumWeight);
            blue = fn_8025A1A4(sumBlue / sumWeight);
        } else {
            sumFirst = record[51];
            sumSecond = record[52];
            red = fn_8025A1A4(record[53]);
            green = fn_8025A1A4(record[54]);
            blue = fn_8025A1A4(record[55]);
        }
        color = ((u32)red << 16) | 0xFF000000 | ((u32)green << 8) | (u32)blue;
        route_object_fade_set_colour(color);
        route_object_fade_set_floats(sumFirst, sumSecond);
        break;
    }
    case 0xFF:
        route_task_release(object);
        break;
    default:
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800D5584: animated-texture actor setup --- */

#define ANIMATED_TEXTURE_ACTOR_SETUP_RESOURCE(state) ((AnimatedTextureActorSetupResource *)HOST((state)->resource_1AC))

#define INNER(state) ((AnimatedTextureActorSetupInner *)HOST(((AnimatedTextureActorSetupObject *)HOST((state)->object_1C8))->inner_10))

/*
 * Departure from the decomp: the actor (the task's 0x270-byte payload) keeps its retail layout,
 * so its model (+0xE4), texture list (+0x100), texture resource (+0x1AC), animation
 * state (+0x1B0), record (+0x1C8), frame table (+0x25C) and animation data (+0x260)
 * slots hold guest addresses (guest.h), as do the record's parameter list (+0x10)
 * and texture list (+0x20, model_data.h). The texture resource is a resource-slot
 * handle that texture_slot_init_buffers fills and texture_slot_free_buffers releases: the 0x20-byte handle view
 * of the 0x24-byte slot (texture_slot_acquire), whose host layout (six host pointers, then the
 * u16 count and the s16 frame and dimensions at host +0x30..+0x37) those units share.
 * It is allocated at that host size, 0x38 bytes, instead of retail's 0x20, which
 * texture_slot_init_buffers's stores overran, and this unit's view puts the dimensions, model
 * (+0x10) and grid (+0x14) words where they read them. The command-3 frame table
 * ({s16 count; s16 mode; {s16 value; s16 frames}[count]}) lies in the parameter
 * list, which model_data.c puts in host order by words, so each retail halfword is
 * read at offset ^ 2: the decomp's halfword reads took the mode as the count, so the
 * length check rejected the table and the texture never animated.
 *
 * Port rule: preserve retail ABI and data assumptions (Endianness and
 * serialized data; see the development notes); Decision 0008 and Decision 0009 (actor
 * layout).
 *
 * For an actor with a model (field_object_register_textures) or a bare resource (object_textures_register), builds
 * a texture resource of the size in parameter words 9 and 10 (mode word 11) and its
 * animation state, dropping both when either is missing. Then binds the record's
 * command-2 animation data to the animation state and takes the command-3 frame
 * table, when their lengths check out.
 */

/* skies: the command-3 frame table's header and first entry, in host order by words
 * (model_data.c): the retail halfwords count (+0x00), mode (+0x02), value (+0x04)
 * and frames (+0x06) sit at offset ^ 2. The decomp read them as table[0], [2] and
 * [3], which on the host are the mode, the frames and the value. */

/*
 * animated_texture_actor_setup: sets up an animated-texture actor from its field record.
 *
 * Game: the field's animated textures (surfaces whose texture cycles through frames).
 * In: the actor (0x270-byte payload): model +0xE4, texture list +0x100, record +0x1C8 with its
 *   parameter list (size in words 9 and 10, mode word 11; the command-2 keyframes and the
 *   command-3 frame table {s16 count; s16 mode; {s16 value; s16 frames}[count]}).
 * Out: nothing.
 * Side effects: allocates the texture resource (0x38 host bytes, filled by texture_slot_init_buffers) and
 *   the animation state at +0x1AC/+0x1B0, dropping both when either is missing; starts the
 *   command-2 keyframes (keyframe_animation_start); stores the frame table at +0x25C and the animation data
 *   at +0x260.
 * Confirmed: the animated textures never moved until the frame table's halfwords were read at
 *   offset ^ 2 (the mode had been read as the count), found in the byte-order sweep;
 *   the development notes, bug 1. Still open (docs/coverage.md): the command-key
 *   lookups in headers the loader converted by words may miss for keys 2 and 3.
 */
void animated_texture_actor_setup(AnimatedTextureActorSetupState *state) {
    AnimatedTextureActorSetupObject *object;
    AnimatedTextureActorSetupInner *inner;
    s32 has_resource;

    object = (AnimatedTextureActorSetupObject *)HOST(state->object_1C8);
    inner = (AnimatedTextureActorSetupInner *)HOST(object->inner_10);
    has_resource = 0;
    if (field_object_register_textures(state) != 0) {
        has_resource = 1;
    } else if (object_textures_register(state) != 0) {
        has_resource = 1;
        object = 0;
    }

    if (has_resource != 0) {
        texcoord_clear_tree_flags(HOST(state->field_E4));
        state->resource_1AC = GUEST(arena_allocate_tracked(sizeof(AnimatedTextureActorSetupResource)));
        if (state->resource_1AC != 0) {
            ANIMATED_TEXTURE_ACTOR_SETUP_RESOURCE(state)->parser_00 = 0;
            if (inner->count_00 > 0xA) {
                state->parser_mode_1FC = (s16)inner->field_2C;
                state->value_202 = 1;
                ANIMATED_TEXTURE_ACTOR_SETUP_RESOURCE(state)->width_1C = (s16)inner->field_24;
                ANIMATED_TEXTURE_ACTOR_SETUP_RESOURCE(state)->height_1E = (s16)inner->field_28;
                if (ANIMATED_TEXTURE_ACTOR_SETUP_RESOURCE(state)->width_1C > 0 &&
                    ANIMATED_TEXTURE_ACTOR_SETUP_RESOURCE(state)->height_1E > 0) {
                    if (object != 0) {
                        texture_slot_init_buffers(ANIMATED_TEXTURE_ACTOR_SETUP_RESOURCE(state), HOST(state->field_E4),
                                    HOST(state->field_100), HOST(object->field_20));
                    } else {
                        texture_slot_init_buffers(ANIMATED_TEXTURE_ACTOR_SETUP_RESOURCE(state), HOST(state->field_E4),
                                    HOST(state->field_100), HOST(state->field_100));
                    }
                }
            }
            state->model_1B0 = 0;
            if (ANIMATED_TEXTURE_ACTOR_SETUP_RESOURCE(state)->parser_00 != 0 &&
                ANIMATED_TEXTURE_ACTOR_SETUP_RESOURCE(state)->ready_14 != 0) {
                state->model_1B0 = GUEST(texture_slot_allocate_placeholder(ANIMATED_TEXTURE_ACTOR_SETUP_RESOURCE(state)));
            }
            if (state->model_1B0 == 0) {
                texture_slot_free_buffers(ANIMATED_TEXTURE_ACTOR_SETUP_RESOURCE(state));
                arena_free_list0_clone(ANIMATED_TEXTURE_ACTOR_SETUP_RESOURCE(state));
                state->resource_1AC = 0;
            }
        }
    }

    {
        AnimatedTextureActorSetupRecord *record;
        s32 *payload;
        if (INNER(state)->count_00 > 0xB) {
            record = (AnimatedTextureActorSetupRecord *)((void * (*)(AnimatedTextureActorSetupRecord *, s16))command_record_find_key)(
                &INNER(state)->records_30[0], 2);
        } else {
            record = 0;
        }
        if (record != 0) {
            payload = record->entries_04;
            if (record->count_00 == (((payload[0] - 1) << 2) + 8) / 4) {
                if (state->model_1B0 != 0) {
                    state->animation_260 = GUEST(payload);
                    keyframe_animation_start(HOST(state->model_1B0), &payload[1], payload[0], 1);
                }
            }
        }
    }

    {
        AnimatedTextureActorSetupRecord *record;
        AnimatedTextureActorSetupFrames *table;
        if (INNER(state)->count_00 > 0xB) {
            record = (AnimatedTextureActorSetupRecord *)((void * (*)(AnimatedTextureActorSetupRecord *, s16))command_record_find_key)(
                &INNER(state)->records_30[0], 3);
        } else {
            record = 0;
        }
        if (record != 0) {
            table = (AnimatedTextureActorSetupFrames *)record->entries_04;
            if (record->count_00 == (((table->count_00 - 1) << 2) + 8) / 4) {
                state->table_25C = GUEST(table);
                state->table_index_1FE = 0;
                state->value_202 = table->value_04;
                state->table_frame_200 = table->frames_06;
            }
        }
    }
}

/* --- 0x800D57E8: animated-texture actor task --- */

#define ANIMATED_TEXTURE_ACTOR_TASK_RESOURCE(owner) ((AnimatedTextureActorTaskResource*)HOST((owner)->resource_1AC))

#define TABLE(owner) ((AnimatedTextureActorTaskTable*)HOST((owner)->table_25C))

/*
 * Departure from the decomp: the
 * task's slot 0 is at host +0x28 (task.h); the actor (its 0x270-byte payload) keeps
 * its retail layout, so its texture resource (+0x1AC), animation state (+0x1B0),
 * frame table (+0x25C) and animation data (+0x260) slots hold guest addresses
 * (guest.h). The texture resource is a resource-slot handle in the host layout
 * texture_slot_init_buffers fills (see animated_texture_actor_setup): its model word is at host +0x20 and its frame
 * at +0x32, where the decomp's view read +0x18 and +0x22. The frame table is the
 * record's command-3 payload, in host order by words (model_data.c), so its count,
 * mode and each entry's value and frames are declared at offset ^ 2.
 *
 * Port rule: preserve retail ABI and data assumptions (Endianness and
 * serialized data; see the development notes); Decision 0008 and Decision 0009 (task
 * header and actor layout).
 *
 * Initialises the actor (animated_texture_actor_setup) and idles without a texture resource. While
 * the actor is active (fade_layer_object_shown) draws it, advances the texture parser by the
 * current frame value, the animation state when it has data, and steps through the
 * frame table (looping or holding the last entry). On exit releases the resource,
 * its model and the animation state, and the task.
 */

/* skies: the frame table lies in the parameter list, in host order by words
 * (model_data.c), so each retail halfword sits at offset ^ 2. */

/*
 * animated_texture_actor_task: the animated-texture actor task.
 *
 * Game: runs a field animated texture each frame: draws it and steps its frames.
 * In: the task; the actor in slot 0 (texture resource +0x1AC, animation state +0x1B0, frame
 *   table +0x25C, animation data +0x260).
 * Out: nothing.
 * Side effects: initialises the actor (animated_texture_actor_setup); while it is active draws it, advances
 *   the texture parser by the current frame value and the animation state, and steps the frame
 *   table (looping or holding the last entry); on exit releases the resource, its model, the
 *   animation state and the task.
 * Confirmed: the animated textures never moved until the frame table's count, mode and
 *   entries were read at offset ^ 2 (byte-order sweep; the development notes,
 *   bug 1).
 */
void animated_texture_actor_task(AnimatedTextureActorTaskTask* task) {
    AnimatedTextureActorTaskOwner* owner = task->owner_24;
    s32 state = task->state_19;
    AnimatedTextureActorTaskCursor cursor;

    if (state == 2) {
        goto done;
    }
    if (state < 2) {
        if (state == 0) {
            goto initialize;
        }
        if (state >= 0) {
            goto active;
        }
        goto cleanup;
    }
    switch (state) {
    case 0xFE:
        goto initialize;
    default:
        goto cleanup;
    }

initialize:
    animated_texture_actor_setup(owner);
    if (owner->resource_1AC != 0) {
        task->state_19 = 1;
    } else {
        task->state_19 = 2;
    }
    goto done;

active:
    if (fade_layer_object_shown(owner) == 0) {
        goto done;
    }
    route_object_draw_scroll_slot(owner);
    if (owner->resource_1AC != 0 && owner->value_202 != 0) {
        ANIMATED_TEXTURE_ACTOR_TASK_RESOURCE(owner)->field_1A = -1;
        if (owner->parser_mode_1FC == 0) {
            texcoord_scroll_u_tree(ANIMATED_TEXTURE_ACTOR_TASK_RESOURCE(owner)->parser_00,
                        owner->value_202);
        } else {
            texcoord_scroll_v_tree(ANIMATED_TEXTURE_ACTOR_TASK_RESOURCE(owner)->parser_00,
                        owner->value_202);
        }
    }
    if (owner->animation_260 != 0) {
        keyframe_animation_advance(HOST(owner->model_1B0));
    }
    cursor.table = TABLE(owner);
    if (cursor.table != 0) {
        if (owner->table_frame_200 <= 1) {
            cursor.entry++;
            owner->table_index_1FE++;
            if (TABLE(owner)->count_00 >
                owner->table_index_1FE) {
                goto table_selected;
            } else {
                if (TABLE(owner)->mode_02 == 0) {
                    owner->table_index_1FE = 0;
                } else {
                    owner->table_index_1FE =
                        TABLE(owner)->count_00 - 1;
                }
            }
table_selected:
            cursor.entry += owner->table_index_1FE;
            owner->value_202 = cursor.entry->value_00;
            owner->table_frame_200 = cursor.entry->frame_02;
        } else {
            owner->table_frame_200--;
        }
    }
    fn_8024DA8C();

done:
    return;

cleanup:
    if (owner->resource_1AC != 0) {
        texture_cache_release_list(ANIMATED_TEXTURE_ACTOR_TASK_RESOURCE(owner)->model_10, 0);
        texture_slot_free_buffers(ANIMATED_TEXTURE_ACTOR_TASK_RESOURCE(owner));
        arena_free_list0_clone(ANIMATED_TEXTURE_ACTOR_TASK_RESOURCE(owner));
        owner->resource_1AC = 0;
    }
    if (owner->model_1B0 != 0) {
        texture_slot_free_allocation(HOST(owner->model_1B0));
        owner->model_1B0 = 0;
    }
    route_task_release(task);
}
