/*
 * storm: shimmering-mesh actors, the fldStorm1 script and screen rectangles.
 */

#include "guest.h"
#include "scene_hooks.h"
#include "look_hooks.h"
#include "rock_hooks.h"
#include "vec3f.h"
#include "field_actor.h"

typedef signed int s32;

typedef unsigned char u8;
typedef float f32;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef double f64;
typedef signed short s16;

typedef struct WorldCellMarkerTaskGate {
    s32 value_00;
} WorldCellMarkerTaskGate;

typedef struct WorldCellMarkerTaskRoute WorldCellMarkerTaskRoute;
typedef struct WorldCellMarkerTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x06];
    f32 field_20;
    WorldCellMarkerTaskRoute *route_24;
} WorldCellMarkerTaskTask;

typedef struct WorldCellMarkerTaskRoute {
    u8 pad_00[0x0C];
    f32 field_0C;
    f32 field_10;
    u8 pad_14[0x24];
    f32 x_38;
    f32 y_3C;
    f32 z_40;
    u8 pad_44[0xC0];
    f32 x_104;
    f32 y_108;
    f32 z_10C;
    u8 pad_110[0x5A];
    u8 byte_16A;
    u8 byte_16B;
    u8 pad_16C[0xF4];
    unsigned int gate_260 /* guest address: WorldCellMarkerTaskGate * */;
} WorldCellMarkerTaskRoute;

typedef struct WorldCellMarkerTaskVec3i {
    s32 x;
    s32 y;
    s32 z;
} WorldCellMarkerTaskVec3i;

typedef struct WorldCellDomeTaskRoute WorldCellDomeTaskRoute;
typedef struct WorldCellDomeTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    WorldCellDomeTaskRoute *route_24;
} WorldCellDomeTaskTask;

typedef struct WorldCellDomeTaskRoute {
    u8 pad_00[0x0C];
    f32 field_0C;
    f32 field_10;
    u8 pad_14[0x24];
    f32 x_38;
    f32 y_3C;
    f32 z_40;
    u8 pad_44[0xC0];
    f32 x_104;
    f32 y_108;
    f32 z_10C;
    u8 pad_110[0x5A];
    u8 byte_16A;
    u8 byte_16B;
    u8 pad_16C[0xF4];
    unsigned int field_260 /* guest address: WorldCellMarkerTaskGate * */;
} WorldCellDomeTaskRoute;

typedef struct WorldCellDomeTaskGlobal {
    u8 pad_00[0x38];
    f32 x_38;
    f32 y_3C;
    f32 z_40;
} WorldCellDomeTaskGlobal;

typedef struct WorldDomeRippleSpawnGlobals {
    u8 pad_00[0xC8];
    u32 flags_C8;
    u8 pad_CC[0x70];
    u32 flags_13C;
} WorldDomeRippleSpawnGlobals;

typedef struct WorldDomeRippleSpawnPayload {
    void *owner_00;
    s32 first_04;
    s32 countdown_08;
    s32 list_0C[0x25];
    s32 count_A0;
} WorldDomeRippleSpawnPayload;

typedef struct WorldDomeRippleSpawnTask {
    u8 pad_00[0x24];
    WorldDomeRippleSpawnPayload *payload_24;
    u8 pad_28[0x50];
    WorldDomeRippleSpawnPayload payload_40;
} WorldDomeRippleSpawnTask;

typedef struct WorldDomeRippleTaskOwner {
    char pad_00[0x18];
    u8 flags_18;
    char pad_19[0x0B];
    void *object_24;
} WorldDomeRippleTaskOwner;

typedef struct WorldDomeRippleTaskPayload {
    WorldDomeRippleTaskOwner *owner_00;
    s32 first_04;
    s32 countdown_08;
    s32 list_0C[0x25];
    s32 count_A0;
} WorldDomeRippleTaskPayload;

typedef struct WorldDomeRippleTaskTask {
    char pad_00[0x08];
    WorldDomeRippleTaskOwner *parent_08;
    char pad_0C[0x8];
    u8 flags_18;
    u8 state_19;
    char pad_1A[0x0A];
    WorldDomeRippleTaskPayload *payload_24;
} WorldDomeRippleTaskTask;

typedef struct WrappedDistanceFadeTaskState {
    u8 pad_00[0x1C];
    f32 value_1C;
    u8 pad_20[0x18];
    f32 x_38;
    f32 y_3C;
    f32 z_40;
    u8 pad_44[0x1C8 - 0x44];
    unsigned int link_1C8 /* guest address: WrappedDistanceFadeTaskLink * */;
} WrappedDistanceFadeTaskState;

typedef struct WrappedDistanceFadeTaskLink {
    u8 pad_00[0x10];
    unsigned int params_10 /* guest address: WrappedDistanceFadeTaskParams * */;
} WrappedDistanceFadeTaskLink;

typedef struct WrappedDistanceFadeTaskParams {
    u8 pad_00[0x08];
    f32 lower_08;
    f32 upper_0C;
    s32 value_10;
} WrappedDistanceFadeTaskParams;

typedef struct WrappedDistanceFadeTaskObject {
    u8 pad_00[0x19];
    u8 mode_19;
    u8 pad_1A[0x0A];
    WrappedDistanceFadeTaskState *state_24;
} WrappedDistanceFadeTaskObject;

typedef struct Route Route;
typedef struct Task {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    Route *route_24;
} Task;

typedef struct EffectData {
    u8 pad_00[0x24];
    f32 threshold_24;
    f32 scale_28;
} EffectData;

typedef struct EffectGroup {
    u8 pad_00[0x10];
    GuestPtr data_10;
} EffectGroup;

typedef struct Gate {
    s32 value;
} Gate;

typedef struct Route {
    u8 pad_00[0x08];
    s32 field_08;
    f32 field_0C;
    f32 field_10;
    u8 pad_14[0x10];
    u32 handle_24;
    s32 field_28;
    s32 field_2C;
    u8 pad_30[0x08];
    f32 x_38;
    f32 y_3C;
    f32 z_40;
    u8 pad_44[0xA0];
    GuestPtr handle_E4;
    u8 pad_E8[0x18];
    GuestPtr field_100;
    f32 base_x_104;
    f32 base_y_108;
    f32 base_z_10C;
    u8 pad_110[0x5A];
    u8 coord_x_16A;
    u8 coord_z_16B;
    u8 pad_16C[0x5C];
    GuestPtr group_1C8;
    u8 pad_1CC[0x20];
    s8 active_1EC;
    u8 pad_1ED[0x1F];
    s32 field_20C;
    u8 pad_210[0x14];
    u32 field_224;
    u32 handle_228;
    u8 pad_22C[0x30];
    GuestPtr points_25C;
    GuestPtr gate_260;
    GuestPtr noise_264;
    GuestPtr copy_268;
} Route;

typedef struct ModelTreeCountNodesNode {
    unsigned int field_00 /* guest address: void * */;
    unsigned int field_04 /* guest address: void * */;
    char pad_08[0x24];
    unsigned int child_2c /* guest address: ModelTreeCountNodesNode * */;
    unsigned int sibling_30 /* guest address: ModelTreeCountNodesNode * */;
} ModelTreeCountNodesNode;

typedef struct NodeTreeWritePositionsNode {
    u8 pad_00[0x08];
    f32 x_08;
    f32 y_0C;
    f32 z_10;
    u8 pad_14[0x18];
    unsigned int child_2C /* guest address: NodeTreeWritePositionsNode * */;
    unsigned int sibling_30 /* guest address: NodeTreeWritePositionsNode * */;
} NodeTreeWritePositionsNode;

typedef struct ModelTreeSetPositionsNode {
    unsigned char pad_00[0x08];
    Vec3f position;
    unsigned char pad_14[0x18];
    unsigned int left /* guest address: ModelTreeSetPositionsNode * */;
    unsigned int right /* guest address: ModelTreeSetPositionsNode * */;
} ModelTreeSetPositionsNode;

typedef struct ModelTreeSetPositionsCursor {
    Vec3f *values;
} ModelTreeSetPositionsCursor;

typedef struct FldAsterWallTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x06];
    f32 field_20;
    void *route_24;
} FldAsterWallTaskTask;

typedef struct FldAsterWallTaskRoute {
    f32 field_00;
    f32 field_04;
    s32 field_08;
    f32 field_0C;
    f32 field_10;
    u8 pad_14[0x08];
    f32 field_1C;
    u8 pad_20[0x08];
    u16 field_28;
    u8 pad_2A[0x02];
    s32 field_2C;
    u8 pad_30[0x08];
    f32 x_38;
    f32 y_3C;
    f32 z_40;
    u8 pad_44[0xA0];
    GuestPtr handle_E4;
    GuestPtr field_E8;
    s32 field_EC;
    u8 pad_F0[0x10];
    GuestPtr resource_100;
    f32 x_104;
    f32 y_108;
    f32 z_10C;
    u8 pad_110[0x5A];
    u8 byte_16A;
    u8 byte_16B;
    u8 pad_16C[0x0A];
    u16 flags_176;
    u8 pad_178[0x50];
    GuestPtr field_1C8;
    u8 pad_1CC[0x20];
    s8 state_1EC;
    u8 pad_1ED[0x73];
    GuestPtr field_260;
} FldAsterWallTaskRoute;

typedef struct FldAsterWallTaskResource {
    u8 pad_00[0x24];
    u16 flags;
} FldAsterWallTaskResource;

typedef struct FldAsterWallTaskMotion {
    u8 pad_00[0x1C];
    GuestPtr inner;
} FldAsterWallTaskMotion;

typedef struct FldAsterWallTaskInner {
    s32 state;
    s32 value_04;
    s32 value_08;
} FldAsterWallTaskInner;

typedef struct FldStorm1WallTaskMotion {
    u8 pad_00[0x10];
    GuestPtr init_object;
    u8 pad_14[0x08];
    GuestPtr inner;
} FldStorm1WallTaskMotion;

typedef struct FldStorm1WallTaskRoute {
    u8 pad_00[0x08];
    s32 field_08;
    f32 field_0C;
    f32 field_10;
    u8 pad_14[0x18];
    s32 field_2C;
    u8 pad_30[0x08];
    f32 x_38;
    f32 y_3C;
    f32 z_40;
    u8 pad_44[0xA0];
    GuestPtr field_E4;
    GuestPtr field_E8;
    s32 field_EC;
    u8 pad_F0[0x10];
    GuestPtr resource_100;
    f32 x_104;
    f32 y_108;
    f32 z_10C;
    u8 pad_110[0x5A];
    u8 byte_16A;
    u8 byte_16B;
    u8 pad_16C[0x0A];
    u16 flags_176;
    u8 pad_178[0x50];
    GuestPtr motion_1C8;
    u8 pad_1CC[0x20];
    s8 state_1EC;
    u8 pad_1ED[0x73];
    GuestPtr gate_260;
} FldStorm1WallTaskRoute;

typedef struct FldHakken2BoxTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    struct FieldActor *route_24;
} FldHakken2BoxTaskTask;

typedef struct MotionParams {
    u8 pad_00[0x24];
    f32 finish_value_24;
    f32 effect_28;
    f32 effect_2C;
    u32 width_30;
    u32 height_34;
    u32 bit_index_38;
} MotionParams;

typedef struct Motion {
    u8 pad_00[4];
    s32 value_04;
    u8 pad_08[8];
    unsigned int params_10 /* guest address: MotionParams * */;
} Motion;

typedef struct RenderObject {
    u8 pad_00[8];
    s32 value_08;
    u8 pad_0C[4];
    u16 kind_10;
    u16 id_12;
    s16 flags_14;
    u8 pad_16[2];
    unsigned int position_18 /* guest address: WorldCellMarkerTaskVec3f * */;
    u8 pad_1C[4];
    unsigned int rotation_20 /* guest address: WorldCellMarkerTaskVec3i * */;
} RenderObject;

typedef struct FlagObject {
    u8 pad_00[0x14];
    s16 flags_14;
} FlagObject;

typedef struct FloatTemplate {
    f32 values[24];
} FloatTemplate;

typedef struct DiscoveryBoxGridTaskMotion {
    u8 pad_00[4];
    s32 value_04;
    u8 pad_08[8];
    GuestPtr params_10;
} DiscoveryBoxGridTaskMotion;

typedef struct DiscoveryBoxGridTaskRenderObject {
    u8 pad_00[8];
    s32 value_08;
    u8 pad_0C[4];
    u16 kind_10;
    u16 id_12;
    s16 flags_14;
    u8 pad_16[2];
    GuestPtr position_18;
    u8 pad_1C[4];
    GuestPtr rotation_20;
} DiscoveryBoxGridTaskRenderObject;

typedef struct DiscoveryBoxGridTaskRoute {
    u8 pad_000[8];
    s32 state_08;
    f32 speed_0C;
    f32 value_10;
    u8 pad_014[0x24];
    f32 x_38;
    f32 y_3C;
    f32 z_40;
    s32 rx_44;
    s32 ry_48;
    s32 rz_4C;
    u8 pad_050[0x94];
    GuestPtr effect_E4;
    u8 pad_E8[0x18];
    GuestPtr resource_100;
    u8 pad_104[0x72];
    u16 flags_176;
    u8 pad_178[0x18];
    f32 finish_190;
    u8 pad_194[0x28];
    GuestPtr secondary_1BC;
    GuestPtr render_1C0;
    u8 pad_1C4[4];
    GuestPtr motion_1C8;
} DiscoveryBoxGridTaskRoute;

typedef struct ObjectTakeEntryPositionData {
    u8 padding_000[0x104];
    u8 destination_104[0x0C];
    u8 padding_110[0xC8];
    unsigned int source_1D8 /* guest address: u8 * */;
} ObjectTakeEntryPositionData;

typedef struct ObjectTakeEntryPositionObject {
    u8 padding_00[0x24];
    ObjectTakeEntryPositionData *data_24;
} ObjectTakeEntryPositionObject;

typedef struct ScreenRectangleDrawTexturedList {
    u32 entries_00;
    u32 count_04;
} ScreenRectangleDrawTexturedList;

typedef struct ScreenRectangleDrawTexturedVertex {
    f32 x;
    f32 y;
    f32 z;
    f32 u;
    f32 v;
    u32 color;
} ScreenRectangleDrawTexturedVertex;

typedef struct ScreenPictureActorTaskItem {
    char pad_00[0x20];
    GuestPtr handle_20;
} ScreenPictureActorTaskItem;

typedef struct ScreenPictureActorTaskObject {
    char pad_00[0x1C];
    f32 timer_1C;
    char pad_20[0x18];
    f32 x_38;
    f32 y_3C;
    f32 z_40;
    char pad_44[0xBC];
    GuestPtr handle_100;
    char pad_104[0xC4];
    GuestPtr item_1C8;
} ScreenPictureActorTaskObject;

typedef struct ScreenPictureActorTaskTask {
    char pad_00[0x19];
    u8 state_19;
    char pad_1A[0x0A];
    ScreenPictureActorTaskObject *object_24;
} ScreenPictureActorTaskTask;

_Static_assert(__builtin_offsetof(EffectGroup, data_10) == 0x010, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(Task, state_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(Task, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(Route, field_2C) == 0x02C, "actor +0x2C keeps its retail offset");
_Static_assert(__builtin_offsetof(Route, handle_E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(Route, field_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(Route, coord_x_16A) == 0x16A, "actor +0x16A keeps its retail offset");
_Static_assert(__builtin_offsetof(Route, group_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(Route, field_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(Route, points_25C) == 0x25C, "actor allocation slot is retail +0x25C");
_Static_assert(__builtin_offsetof(Route, gate_260) == 0x260, "actor gate slot is retail +0x260");
_Static_assert(__builtin_offsetof(Route, noise_264) == 0x264, "actor allocation slot is retail +0x264");
_Static_assert(__builtin_offsetof(Route, copy_268) == 0x268, "actor allocation slot is retail +0x268");
_Static_assert(sizeof(Route) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(FldAsterWallTaskTask, state_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(FldAsterWallTaskTask, field_20) == 0x20, "task priority is +0x20 (task.h)");
_Static_assert(__builtin_offsetof(FldAsterWallTaskTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(FldAsterWallTaskRoute, field_2C) == 0x02C, "actor +0x2C keeps its retail offset");
_Static_assert(__builtin_offsetof(FldAsterWallTaskRoute, field_E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(FldAsterWallTaskRoute, field_EC) == 0x0EC, "actor +0xEC keeps its retail offset");
_Static_assert(__builtin_offsetof(FldAsterWallTaskRoute, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(FldAsterWallTaskRoute, flags_176) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(FldAsterWallTaskRoute, field_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(FldAsterWallTaskRoute, state_1EC) == 0x1EC, "actor +0x1EC keeps its retail offset");
_Static_assert(__builtin_offsetof(FldAsterWallTaskRoute, field_260) == 0x260, "actor gate slot is retail +0x260");
_Static_assert(sizeof(FldAsterWallTaskRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(FldAsterWallTaskMotion, inner) == 0x01C, "record +0x1C list is retail +0x1C");
_Static_assert(__builtin_offsetof(FldStorm1WallTaskMotion, init_object) == 0x010, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(FldStorm1WallTaskMotion, inner) == 0x01C, "record +0x1C list is retail +0x1C");
_Static_assert(__builtin_offsetof(FldStorm1WallTaskRoute, field_2C) == 0x02C, "actor +0x2C keeps its retail offset");
_Static_assert(__builtin_offsetof(FldStorm1WallTaskRoute, field_E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(FldStorm1WallTaskRoute, field_E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(FldStorm1WallTaskRoute, field_EC) == 0x0EC, "actor +0xEC keeps its retail offset");
_Static_assert(__builtin_offsetof(FldStorm1WallTaskRoute, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(FldStorm1WallTaskRoute, flags_176) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(FldStorm1WallTaskRoute, motion_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(FldStorm1WallTaskRoute, state_1EC) == 0x1EC, "actor +0x1EC keeps its retail offset");
_Static_assert(__builtin_offsetof(FldStorm1WallTaskRoute, gate_260) == 0x260, "actor gate slot is retail +0x260");
_Static_assert(sizeof(FldStorm1WallTaskRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(DiscoveryBoxGridTaskMotion, params_10) == 0x010, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(FldHakken2BoxTaskTask, state_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(FldHakken2BoxTaskTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(DiscoveryBoxGridTaskRoute, effect_E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(DiscoveryBoxGridTaskRoute, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(DiscoveryBoxGridTaskRoute, flags_176) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(DiscoveryBoxGridTaskRoute, finish_190) == 0x190, "actor +0x190 keeps its retail offset");
_Static_assert(__builtin_offsetof(DiscoveryBoxGridTaskRoute, secondary_1BC) == 0x1BC, "actor descriptor slot is retail +0x1BC");
_Static_assert(__builtin_offsetof(DiscoveryBoxGridTaskRoute, render_1C0) == 0x1C0, "actor render object slot is retail +0x1C0");
_Static_assert(__builtin_offsetof(DiscoveryBoxGridTaskRoute, motion_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(DiscoveryBoxGridTaskRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(DiscoveryBoxGridTaskRenderObject, position_18) == 0x18, "the volume list header keeps its retail offsets (collision_list_new_box)");
_Static_assert(__builtin_offsetof(DiscoveryBoxGridTaskRenderObject, rotation_20) == 0x20, "the volume list header keeps its retail offsets (collision_list_new_box)");
_Static_assert(__builtin_offsetof(ScreenPictureActorTaskItem, handle_20) == 0x020, "record texture list is retail +0x20");
_Static_assert(__builtin_offsetof(ScreenPictureActorTaskObject, handle_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(ScreenPictureActorTaskObject, item_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(ScreenPictureActorTaskObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScreenPictureActorTaskTask, state_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(ScreenPictureActorTaskTask, object_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");

extern const FloatTemplate discovery_box_corners;
extern const FloatTemplate fld_hakken2_box_corners;
extern u8 field_script_state[];
extern u32 event_flag_bits[];
extern f32 fog_near;
extern f32 fog_far;
extern void *world_ambience_task;
extern s32 discovery_box_inside_flags;
extern u16 world_ambience_frame_count;
extern s32 dome_ripple_cooldown;
extern s32 player_ship_placed;
extern u16 ship_slide_surface_flags;
extern s32 player_input_diverted;
extern FieldActor *player_actor;
extern f32 view_near;

extern void texcoord_scroll_tree(void *, s32, s32);
extern void grid_cell_centre(const Vec3f *input, Vec3f *output);
extern void world_cell_centre_position(const WorldCellMarkerTaskVec3i *input, Vec3f *output);
extern s32 grid_cell_steps(const Vec3f *, WorldCellMarkerTaskVec3i *);
extern void radial_mesh_task(WorldCellDomeTaskTask *task);
extern void radial_mesh_set_output_value(WorldCellDomeTaskRoute *route, void *value);
extern void radial_mesh_node_start_change(void *object, s32 id, s32 amount, s32 value_word, f32 value);
extern s32 route_marker_proximity_label(WorldCellMarkerTaskRoute *route);
extern void route_task_release(WorldCellMarkerTaskTask *task);
extern void route_following_task(WrappedDistanceFadeTaskObject *object);
extern s32 script_actor_step(FieldActor *route);
extern void script_handler_install(FieldActor *route, s32 kind, void *callback);
extern void actor_script_state_free(FieldActor *route);
extern void actor_script_state_create(FldHakken2BoxTaskTask *task);
extern s32 actor_poll_sync_record(FieldActor *route);
extern void *model_chunk_skip_known_header(void *);
extern void clip_planes_pop(void);
extern void clip_planes_push(void);
extern s32 draw_context_pop(void *state);
extern s32 draw_context_push(const void *state);
extern void draw_context_init_default(void *state);
extern int render_flags_read_word(void);
extern void render_flags_set_word(int);
extern void deferred_reset_alpha_threshold(void);
extern void deferred_set_alpha_threshold(s32);
extern void scene_light_restore_set(void);
extern void scene_light_save_set(void);
extern void scene_light_set_first_ambient(f32, f32, f32);
extern f32 screen_depth_map_range(f32 depth);
extern void arena_free_list0(void *);
extern void *arena_allocate_list0(s32);
extern void route_object_draw_with_textures(void *);
extern void route_object_draw_plain_wrapped(FldAsterWallTaskRoute *);
extern void texcoord_translate_tree(void *, s32, s32, s32);
extern void sound_effect_play(s32 first, s32 second, s32 third);
extern RenderObject *collision_list_new_box(f32 *values, f32 value);
extern void collision_list_update_world(RenderObject *object);
extern void collision_sorted_node_remove(RenderObject *object);
extern void collision_sorted_node_insert(RenderObject *object);
extern WorldDomeRippleSpawnTask *task_create_payload_after_parent(void *parent, void *callback, s32 payload_size);
extern void texture_cache_release_list(void *, s32);
extern void texture_cache_register_list(void *);
extern s32 game_rand(void);
extern double fn_802629B0(double y, double x);
extern void primitive_textured_strip_2d(const ScreenRectangleDrawTexturedVertex *vertices, s32 count, s32 enabled);
extern f32 angle_cosine_16bit(s32 angle);
extern f32 math_signed_sqrt(double value);
extern s32 render_texture_bind_current_list(s32 index);
extern s32 render_texture_select_list(void *resource);
extern void view_set_near_far(f32 first, f32 second);
extern void material_set_draw_parameters(s32, s32, s32, s32, s32, s32);
extern void *memcpy(void *, const void *, unsigned int);

void world_cell_marker_task(WorldCellMarkerTaskTask *task);
void world_cell_dome_task(WorldCellDomeTaskTask *task);
void world_dome_ripple_spawn(void *owner);
void world_dome_ripple_task(WorldDomeRippleTaskTask *task);
void storm_hex_cell_number(s32 cell, s32 *neighbors);
void wrapped_distance_fade_task(WrappedDistanceFadeTaskObject *object);
void shimmer_mesh_actor_task(Task *task);
void model_tree_count_nodes(ModelTreeCountNodesNode *node, unsigned int *count);
void node_tree_write_positions(NodeTreeWritePositionsNode *node, f32 **output);
void model_tree_set_positions(ModelTreeSetPositionsNode *node, ModelTreeSetPositionsCursor *cursor);
void fld_aster_wall_task(FldAsterWallTaskTask *task);
void fld_storm1_wall_task(FldAsterWallTaskTask *task);
void fld_hakken2_box_task(FldHakken2BoxTaskTask *task);
void discovery_box_grid_task(FldHakken2BoxTaskTask *task);
int object_take_entry_position(ObjectTakeEntryPositionObject *object);
void screen_rectangle_draw_textured(s32 x0, s32 y0, s32 x1, s32 y1, void *texture, s32 frame, f32 opacity, f32 depth);
void screen_picture_actor_task(ScreenPictureActorTaskTask *task);

/* --- 0x800D9BA0: task of a marker fixed in a world map cell --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * world_cell_marker_task: task of a marker fixed in a world map cell.
 *
 * Game: keeps the object at its offset inside its cell (bytes +0x16A, +0x16B), placed relative to
 *   the cell the player is in so it shows across the map's wrap, and runs the proximity label;
 *   ends when its gate word is set.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void world_cell_marker_task(WorldCellMarkerTaskTask *task) {
    WorldCellMarkerTaskRoute *route = task->route_24;
    WorldCellMarkerTaskVec3i coords;
    Vec3f point;

    coords.x = route->byte_16A;
    coords.y = 0;
    coords.z = route->byte_16B;
    world_cell_centre_position(&coords, &point);

    if (player_actor != 0) {
        grid_cell_steps(&player_actor->position, &coords);
    } else {
        return;
    }

    if (((WorldCellMarkerTaskGate *)skies_host_address(route->gate_260))->value_00 != 0) {
        task->state_19 = 0xFF;
    } else if (player_actor == 0) {
        return;
    }

    switch (task->state_19) {
    case 0:
        route->x_104 = route->x_38 - point.x;
        route->y_108 = route->y_3C;
        route->z_10C = route->z_40 - point.z;
        task->field_20 = -1.3f;
        task->state_19++;
        break;
    case 1:
        grid_cell_centre(&player_actor->position, &point);
        route->x_38 = route->x_104 + point.x -
                      2400.0f * (f32)coords.x;
        route->y_3C = route->y_108;
        route->z_40 = route->z_10C + point.z -
                      2400.0f * (f32)coords.z;
        if (route_marker_proximity_label(route) != 0) {
            task->state_19++;
        }
        break;
    case 2:
        grid_cell_centre(&player_actor->position, &point);
        route->x_38 = route->x_104 + point.x -
                      2400.0f * (f32)coords.x;
        route->y_3C = route->y_108;
        route->z_40 = route->z_10C + point.z -
                      2400.0f * (f32)coords.z;
        route_marker_proximity_label(route);
        if (*(s32 *)(field_script_state + 0x1874) != 1) {
            player_input_diverted = 0;
            task->state_19--;
        }
        break;
    case 0xFF:
        route_task_release(task);
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800D9E00: task of the hexagon dome in a world map cell --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * world_cell_dome_task: task of the hexagon dome in a world map cell.
 *
 * Game: a radial mesh kept in its world cell like world_cell_marker_task, drawn with its own clip planes;
 *   while the ship touches it (surface kind 13) starts a ripple every 15 frames.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void world_cell_dome_task(WorldCellDomeTaskTask *task) {
    WorldCellDomeTaskRoute *route = task->route_24;
    WorldCellMarkerTaskVec3i coords;
    Vec3f point;

    coords.x = route->byte_16A;
    coords.y = 0;
    coords.z = route->byte_16B;
    world_cell_centre_position(&coords, &point);

    if ((*(WorldCellDomeTaskGlobal * *)&player_actor) != 0) {
        grid_cell_steps((const Vec3f *)&(*(WorldCellDomeTaskGlobal * *)&player_actor)->x_38,
                    &coords);
    } else {
        return;
    }

    if (((WorldCellMarkerTaskGate *)skies_host_address(route->field_260))->value_00 != 0) {
        task->state_19 = 0xFF;
    } else if ((*(WorldCellDomeTaskGlobal * *)&player_actor) == 0) {
        return;
    }

    clip_planes_push();
    fog_near = view_near;
    fog_far = -1200.0f;
    view_set_near_far(view_near, -1200.0f);

    if (dome_ripple_cooldown != 0) {
        --dome_ripple_cooldown;
    } else if ((ship_slide_surface_flags & 0x7F00) == 0x0D00 &&
               task->state_19 != 0xFF) {
        world_dome_ripple_spawn(task);
        dome_ripple_cooldown = 15;
    }

    switch (task->state_19) {
    case 0:
        route->x_38 -= point.x;
        route->z_40 -= point.z;
        route->x_104 = route->x_38;
        route->y_108 = route->y_3C;
        route->z_10C = route->z_40;
        route->field_0C = -800.0f;
        route->field_10 = -1200.0f;
        radial_mesh_task(task);
        radial_mesh_set_output_value(route, (void *)0xFF40D060);
        break;
    default:
        grid_cell_centre((const Vec3f *)&(*(WorldCellDomeTaskGlobal * *)&player_actor)->x_38,
                    &point);
        route->x_38 = route->x_104 + point.x -
                      2400.0f * coords.x;
        route->y_3C = route->y_108;
        route->z_40 = route->z_10C + point.z -
                      2400.0f * coords.z;
        radial_mesh_task(task);
        break;
    case 0xFF:
        radial_mesh_task(task);
        break;
    }

    clip_planes_pop();
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800DA010: start a ripple on the dome where the ship touches --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

static inline s32 world_dome_ripple_spawn_ring_first(s32 ring)
{
    s32 i;
    s32 sum;

    if (ring == 0) {
        return 0;
    }
    sum = 1;
    for (i = 1; i < ring; i++) {
        sum += i * 6;
    }
    return sum;
}

static inline s32 world_dome_ripple_spawn_ring_last(s32 ring)
{
    s32 i;
    s32 sum;

    if (ring == 0) {
        return 0;
    }
    sum = 0;
    for (i = 1; i <= ring; i++) {
        sum += i * 6;
    }
    return sum;
}

/*
 * world_dome_ripple_spawn: start a ripple on the dome where the ship touches.
 *
 * Game: plays a sound, works out the ring and the cell on it from the ship's position relative to
 *   the dome's centre (1800, 600), and creates world_dome_ripple_task for that cell.
 * In: the dome's task.
 * Out: none.
 * Side effects: creates a task; sets a field flag.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void world_dome_ripple_spawn(void *owner)
{
    WorldDomeRippleSpawnTask *task;
    f32 dx;
    f32 scale;
    f32 dy;
    f32 height;
    f32 distance;
    s32 cell;
    s32 angle;
    s32 ring;
    s32 step;
    s32 span;
    s32 steps;
    s32 zero;

    if (world_ambience_task == 0) {
        return;
    }
    (*(WorldDomeRippleSpawnGlobals *)&event_flag_bits).flags_C8 |= 8;
    if ((*(WorldDomeRippleSpawnGlobals *)&event_flag_bits).flags_13C & 0x200) {
        return;
    }
    sound_effect_play(8, 5, 0xB);

    dy = (*(FieldActor * *)&player_actor)->position_xyz[2] - 600.0f;
    dx = (*(FieldActor * *)&player_actor)->position_xyz[0] - 1800.0f;
    height = 40.0f + (*(FieldActor * *)&player_actor)->position_xyz[1];

    zero = 0;
    if (dy == 0.0f && dx == 0.0f) {
        zero = 1;
    }
    if (zero) {
        angle = 0;
    } else {
        angle = (s32)(10430.378f * (f32)fn_802629B0(dx, dy));
    }

    distance = math_signed_sqrt(dx * dx + dy * dy);
    if (distance < 430.0f) {
        for (ring = 0, step = 0; ring < 12; ring++) {
            if (distance < 37.5f) {
                break;
            }
            distance -= 70.0f * angle_cosine_16bit(step);
            step += 0x555;
        }
    } else if (height < 270.0f) {
        ring = 12;
        do {
            if (height < 37.5f) {
                break;
            }
            scale = 54.0f;
            scale *= angle_cosine_16bit((11 - ring) * 0x555);
            height -= scale;
        } while (--ring > 0);
    } else {
        ring = 7;
    }

    span = 1;
    if (ring * 6 >= 1) {
        span = ring * 6;
    }
    if (angle > 0) {
        steps = (s32)((f32)angle / 65536.0f * (f32)span);
    } else {
        steps = (s32)((f32)(angle + 0x10000) / 65536.0f * (f32)span);
    }

    cell = world_dome_ripple_spawn_ring_first(ring);
    while (steps > 0) {
        cell = (cell == world_dome_ripple_spawn_ring_last(ring)) ? world_dome_ripple_spawn_ring_first(ring) : cell + 1;
        steps--;
    }

    task = task_create_payload_after_parent(world_ambience_task, world_dome_ripple_task, 0xA8);
    if (task != 0) {
        task->payload_24 = &task->payload_40;
        task->payload_24->owner_00 = owner;
        task->payload_24->first_04 = cell;
        task->payload_24->countdown_08 = 3;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800DA564: task of a ripple spreading over the dome --- */

static inline s32 world_dome_ripple_task_contains(WorldDomeRippleTaskPayload *payload, s32 value)
{
    s32 n = payload->count_A0;

    do {
        n--;
        if (n < 0) {
            return 0;
        }
    } while (value != payload->list_0C[n]);
    return 1;
}

/*
 * world_dome_ripple_task: task of a ripple spreading over the dome.
 *
 * Game: changes the first cell, then for three steps every neighbour of the cells reached so far,
 *   each with a weaker change.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void world_dome_ripple_task(WorldDomeRippleTaskTask *task)
{
    WorldDomeRippleTaskOwner *parent = task->parent_08;
    WorldDomeRippleTaskPayload *payload = task->payload_24;
    WorldDomeRippleTaskOwner *owner;
    s32 k;
    s32 j;
    s32 count;
    s32 results[6];

    if ((parent->flags_18 & 0x40) || ((owner = payload->owner_00)->flags_18 & 0x40)) {
        task->flags_18 |= 0x40;
        return;
    }

    switch (task->state_19) {
    case 0:
        radial_mesh_node_start_change(owner->object_24, payload->first_04, 2, 0xD, 1.0f);
        payload->list_0C[payload->count_A0++] = payload->first_04;
        task->state_19++;
        break;
    case 1:
        count = payload->count_A0;
        for (k = 0; k < count; k++) {
            storm_hex_cell_number(payload->list_0C[k], results);
            for (j = 0; j < 6; j++) {
                if (!world_dome_ripple_task_contains(payload, results[j])) {
                    radial_mesh_node_start_change(payload->owner_00->object_24, results[j], 2, 0xD, 0.25f * (f32)payload->countdown_08);
                    payload->list_0C[payload->count_A0++] = results[j];
                }
            }
        }
        task->state_19++;
        break;
    case 2:
        payload->countdown_08--;
        if (payload->countdown_08 != 0) {
            task->state_19 = 1;
        } else {
            task->flags_18 |= 0x40;
        }
        break;
    }
}

/* --- 0x800DA744: hexagonal cell numbering --- */

/*
 * Hexagonal cell numbering: cell 0 is the centre and ring r (r >= 1) holds cells
 * ring_first(r) .. ring_last(r), 6r cells numbered around the ring.
 */
static inline s32 storm_hex_cell_number_ring_first(s32 ring)
{
    s32 i;
    s32 sum;

    if (ring == 0) {
        return 0;
    }
    sum = 1;
    for (i = 1; i < ring; i++) {
        sum += i * 6;
    }
    return sum;
}

static inline s32 storm_hex_cell_number_ring_last(s32 ring)
{
    s32 i;
    s32 sum;

    if (ring == 0) {
        return 0;
    }
    sum = 0;
    for (i = 1; i <= ring; i++) {
        sum += i * 6;
    }
    return sum;
}

static inline s32 storm_hex_cell_number_ring_next(s32 cell, s32 ring)
{
    return (cell == storm_hex_cell_number_ring_last(ring)) ? storm_hex_cell_number_ring_first(ring) : cell + 1;
}

static inline s32 storm_hex_cell_number_ring_prev(s32 cell, s32 ring)
{
    return (cell == storm_hex_cell_number_ring_first(ring)) ? storm_hex_cell_number_ring_last(ring) : cell - 1;
}

/*
 * Writes the six neighbours of hex cell `cell` to neighbors[0..5]. Cell 0 yields 1..6. Otherwise the cell's ring
 * and its index along the ring select the inner-ring and outer-ring cells at the same angular position. A cell
 * on a corner of its ring (index * 6 divisible by the ring size) has one inner neighbour, its two ring neighbours
 * and three outer neighbours; an edge cell has two inner, two ring and two outer neighbours.
 */
void storm_hex_cell_number(s32 cell, s32 *neighbors)
{
    s32 ring;
    s32 rest;
    s32 step;
    s32 index;
    s32 count;

    if (cell == 0) {
        neighbors[0] = 1;
        neighbors[1] = 2;
        neighbors[2] = 3;
        neighbors[3] = 4;
        neighbors[4] = 5;
        neighbors[5] = 6;
        return;
    }

    ring = 0;
    rest = cell;
    step = 6;
    while (rest > 0) {
        rest -= step;
        ring++;
        step += 6;
    }
    index = cell - storm_hex_cell_number_ring_first(ring);
    count = ring * 6;
    if ((index * 6) % count != 0) {
        neighbors[0] = (index * ((ring - 1) * 6)) / count + storm_hex_cell_number_ring_first(ring - 1);
        neighbors[1] = storm_hex_cell_number_ring_next(neighbors[0], ring - 1);
        neighbors[2] = storm_hex_cell_number_ring_next(cell, ring);
        neighbors[3] = storm_hex_cell_number_ring_prev(cell, ring);
        neighbors[4] = (index * ((ring + 1) * 6)) / count + storm_hex_cell_number_ring_first(ring + 1);
        neighbors[5] = storm_hex_cell_number_ring_next(neighbors[4], ring + 1);
    } else {
        neighbors[0] = (index * ((ring - 1) * 6)) / count + storm_hex_cell_number_ring_first(ring - 1);
        neighbors[1] = storm_hex_cell_number_ring_next(cell, ring);
        neighbors[2] = storm_hex_cell_number_ring_prev(cell, ring);
        neighbors[3] = (index * ((ring + 1) * 6)) / count + storm_hex_cell_number_ring_first(ring + 1);
        neighbors[4] = storm_hex_cell_number_ring_next(neighbors[3], ring + 1);
        neighbors[5] = storm_hex_cell_number_ring_prev(neighbors[3], ring + 1);
    }
}

/* --- 0x800DB9E4: task of a path follower that fades with wrapped distance --- */

/* Matching-only pool ownership: retain the preceding shared retail constant
 * so the compiler's eight-byte-aligned .sdata2 places zero at 0x803495E4.
 * This value belongs to the retail pool and is not used by this function. */

static inline f32 absolute_float(f32 value) {
    if (value < 0.0f) {
        value = -value;
    }
    return value;
}

static inline f32 wrapped_max_distance(WrappedDistanceFadeTaskState *state, WorldCellDomeTaskGlobal *reference) {
    Vec3f point;
    f32 distance_max;
    point.x = absolute_float(reference->x_38 - state->x_38);
    point.z = absolute_float(reference->z_40 - state->z_40);
    point.x = point.x < (16800.0f - point.x)
                  ? point.x : (16800.0f - point.x);
    point.z = point.z < (14400.0f - point.z)
                  ? point.z : (14400.0f - point.z);
    point.y = absolute_float(reference->y_3C - state->y_3C);
    distance_max = point.x > (point.y > point.z ? point.y : point.z)
                       ? point.x
                       : (point.y > point.z ? point.y : point.z);

    return distance_max;
}

/*
 * wrapped_distance_fade_task: task of a path follower that fades with wrapped distance.
 *
 * Game: takes the larger of the wrapped x and z distances and the height difference to the player,
 *   sets the fade (+0x1C) between the two limits in its parameters and a parameter from the
 *   distance, then runs route_following_task.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
#pragma STDC FP_CONTRACT ON /* skies: on */
void wrapped_distance_fade_task(WrappedDistanceFadeTaskObject *object) {
    WrappedDistanceFadeTaskState *state = object->state_24;
    WrappedDistanceFadeTaskParams *params = ((WrappedDistanceFadeTaskParams *)skies_host_address(((WrappedDistanceFadeTaskLink *)skies_host_address(state->link_1C8))->params_10));
    f32 distance_max;
    f32 result;

    if ((*(WorldCellDomeTaskGlobal * *)&player_actor) == 0) {
        return;
    }
    if (object->mode_19 != 0xFF && player_ship_placed == 0) {
        return;
    }

    distance_max = wrapped_max_distance(state, (*(WorldCellDomeTaskGlobal * *)&player_actor));

    result = distance_max < params->lower_08
                 ? -1.0f
                 : distance_max >= params->upper_0C
                       ? 0.001f
                       : (distance_max - params->upper_0C) /
                             (params->upper_0C - params->lower_08);
    state->value_1C = result;
    ((WrappedDistanceFadeTaskParams *)skies_host_address(((WrappedDistanceFadeTaskLink *)skies_host_address(state->link_1C8))->params_10))->value_10 =
        (s32)(distance_max * 0.00390625f) + 0x100;
    route_following_task(object);
}

/* --- 0x800DBB4C: a shimmering-mesh actor task that follows the player across map cells --- */

#define GROUP(route) ((EffectGroup *)HOST((route)->group_1C8))

/*
 * Departure from the decomp (memcpy takes a u32 size): the task's slot 0 is at host +0x28 (task.h); the actor (its
 * 0x270-byte payload) keeps its retail layout, so its model (+0xE4), texture list
 * (+0x100), record (+0x1C8), gate (+0x260) and the three vertex buffers (+0x25C
 * points, +0x264 noise, +0x268 working copy) hold guest addresses (guest.h), as
 * does the record's parameter list (+0x10, model_data.h). +0x24, +0x224 and +0x228,
 * which the decomp declares `void *` and never uses, are u32 (+0x24 is a scalar
 * word of the actor).
 *
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008 and Decision 0009 (task header and actor
 * layout).
 *
 * Ends when its gate is set. Loads the texture list, sets the actor's colour, and
 * copies the model's vertices (model_tree_count_nodes counts them into +0x20C, node_tree_write_positions
 * copies) into the point buffer and a working copy, with a random noise buffer.
 * Each frame follows the player's cell, jitters the working copy by the noise
 * (re-rolling noise by parameter words 9 and 10 when a vertex strays too far),
 * writes it back to the model (model_tree_set_positions) and draws. On exit frees the buffers
 * and the texture list.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
static inline f32 abs_value(f32 x)
{
    if (x < 0.0f)
        x = -x;
    return x;
}

void shimmer_mesh_actor_task(Task *task)
{
    Route *route = task->route_24;
    WorldCellMarkerTaskVec3i coords;
    Vec3f point;
    s32 i;
    f32 *cursor;
    f32 *copy_cursor;

    coords.x = route->coord_x_16A;
    coords.y = 0;
    coords.z = route->coord_z_16B;
    world_cell_centre_position(&coords, &point);
    if (player_actor != 0) {
        grid_cell_steps(&player_actor->position, &coords);
    } else {
        return;
    }

    if (((Gate *)HOST(route->gate_260))->value != 0) {
        task->state_19 = 0xFF;
    } else if (player_actor == 0) {
        return;
    }

    clip_planes_push();
    fog_near = view_near;
    fog_far = -1200.0f;
    view_set_near_far(view_near, -1200.0f);

    switch (task->state_19) {
    case 0: {
        route->active_1EC = 1;
        if (route->field_100 != 0) {
            texture_cache_register_list(HOST(route->field_100));
        }
        route->field_0C = -1100.0f;
        route->field_10 = -1200.0f;
        route->field_08 = 1;
        route->field_2C = 1;
        route->x_38 -= point.x;
        route->z_40 -= point.z;
        route->base_x_104 = route->x_38;
        route->base_y_108 = route->y_3C;
        route->base_z_10C = route->z_40;

        model_tree_count_nodes(model_chunk_skip_known_header(HOST(route->handle_E4)), &route->field_20C);
        route->points_25C = GUEST(arena_allocate_list0(route->field_20C * 12));
        route->noise_264 = GUEST(arena_allocate_list0(route->field_20C * 12));
        route->copy_268 = GUEST(arena_allocate_list0(route->field_20C * 12));
        cursor = (f32 *)HOST(route->points_25C);
        node_tree_write_positions(model_chunk_skip_known_header(HOST(route->handle_E4)), &cursor);

        {
            f32 multiplier = 0.000030517578f;
            f64 offset = 0.5;

            for (i = 0; i < route->field_20C * 3; i++) {
                f32 value = (f32)game_rand();
                value = multiplier * value;
                ((f32 *)HOST(route->noise_264))[i] = value - offset;
            }
        }

        memcpy(HOST(route->copy_268), HOST(route->points_25C), (unsigned int)route->field_20C * 12);
        task->state_19 = 1;
        break;
    }

    case 1: {
        {
            f32 *noise;
            s32 i;
            f32 *points;
            EffectData *effect;
            f64 threshold;
            f32 zero;

            points = (f32 *)HOST(route->points_25C);
            noise = (f32 *)HOST(route->noise_264);
            copy_cursor = (f32 *)HOST(route->copy_268);
            effect = (EffectData *)HOST(GROUP(route)->data_10);
            grid_cell_centre(&player_actor->position, &point);
            route->x_38 = route->base_x_104 + point.x - 2400.0f * (f32)coords.x;
            route->y_3C = route->base_y_108;
            route->z_40 = route->base_z_10C + point.z - 2400.0f * (f32)coords.z;
            zero = 0.0f;
            threshold = 0.1;

            for (i = 0; i < route->field_20C * 3; i++) {
                f32 delta = noise[i];
                f32 distance = delta < zero ? -delta : delta;

                if (distance < threshold ||
                    abs_value(copy_cursor[i] + noise[i] - points[i]) > effect->threshold_24) {
                    noise[i] = effect->scale_28 * (0.000030517578f * (f32)game_rand() - 0.5f);
                } else {
                    copy_cursor[i] += delta;
                }
            }
        }

        if (skies_scene_live != 0) {
            /* port: an earlier draw of the model may wait in the 2.0 scene (decision 0054) */
            skies_scene_edit_positions(model_chunk_skip_known_header(HOST(route->handle_E4)));
        }
        model_tree_set_positions(model_chunk_skip_known_header(HOST(route->handle_E4)), &copy_cursor);
        if (skies_rocks_on != 0) {
            /* port: --rocks draws finer boulders in place of these */
            skies_rocks_note(model_chunk_skip_known_header(HOST(route->handle_E4)), SKIES_ROCKS_BOULDERS);
        }
        route_object_draw_with_textures(route);
        break;
    }

    case 0xFF: {
        if (route->active_1EC != 0) {
            arena_free_list0(HOST(route->points_25C));
            arena_free_list0(HOST(route->noise_264));
            arena_free_list0(HOST(route->copy_268));
            if (route->field_100 != 0) {
                texture_cache_release_list(HOST(route->field_100), 0);
            }
        }
        route_task_release(task);
        break;
    }

    default:
        break;
    }

    clip_planes_pop();
}

/* --- 0x800DBF5C: count the nodes of a model tree --- */

/*
 * model_tree_count_nodes: count the nodes of a model tree.
 *
 * Game: visits the child and sibling links.
 * In: node, the counter.
 * Out: none.
 * Side effects: adds to the counter.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void model_tree_count_nodes(ModelTreeCountNodesNode *node, unsigned int *count)
{
    ++*count;

    if (node->child_2c != 0) {
        model_tree_count_nodes(((ModelTreeCountNodesNode *)skies_host_address(node->child_2c)), count);
    }
    if (node->sibling_30 != 0) {
        model_tree_count_nodes(((ModelTreeCountNodesNode *)skies_host_address(node->sibling_30)), count);
    }
}

/* --- 0x800DC220: writes the position of every node in the child/sibling tree, pre-order, as consecutive float triples --- */

/* Writes the position of every node in the child/sibling tree, pre-order,
 * as consecutive float triples. *output ends on the last triple written.
 * Two recursion levels are spelled out; no capacity check. */
void node_tree_write_positions(NodeTreeWritePositionsNode *node, f32 **output) {
    NodeTreeWritePositionsNode *child;
    NodeTreeWritePositionsNode *grandchild;
    NodeTreeWritePositionsNode *grandchild2;
    NodeTreeWritePositionsNode *grandchild3;
    NodeTreeWritePositionsNode *grandchild4;

    (*output)[0] = node->x_08;
    (*output)[1] = node->y_0C;
    (*output)[2] = node->z_10;

    if (node->child_2C != 0) {
        *output += 3;
        child = ((NodeTreeWritePositionsNode *)skies_host_address(node->child_2C));
        (*output)[0] = child->x_08;
        (*output)[1] = child->y_0C;
        (*output)[2] = child->z_10;

        if (child->child_2C != 0) {
            *output += 3;
            grandchild = ((NodeTreeWritePositionsNode *)skies_host_address(child->child_2C));
            (*output)[0] = grandchild->x_08;
            (*output)[1] = grandchild->y_0C;
            (*output)[2] = grandchild->z_10;
            if (grandchild->child_2C != 0) {
                *output += 3;
                node_tree_write_positions(((NodeTreeWritePositionsNode *)skies_host_address(grandchild->child_2C)), output);
            }
            if (grandchild->sibling_30 != 0) {
                *output += 3;
                node_tree_write_positions(((NodeTreeWritePositionsNode *)skies_host_address(grandchild->sibling_30)), output);
            }
        }
        if (child->sibling_30 != 0) {
            *output = *output + 3;
            grandchild2 = ((NodeTreeWritePositionsNode *)skies_host_address(child->sibling_30));
            (*output)[0] = grandchild2->x_08;
            (*output)[1] = grandchild2->y_0C;
            (*output)[2] = grandchild2->z_10;
            if (grandchild2->child_2C != 0) {
                *output += 3;
                node_tree_write_positions(((NodeTreeWritePositionsNode *)skies_host_address(grandchild2->child_2C)), output);
            }
            if (grandchild2->sibling_30 != 0) {
                *output += 3;
                node_tree_write_positions(((NodeTreeWritePositionsNode *)skies_host_address(grandchild2->sibling_30)), output);
            }
        }
    }

    if (node->sibling_30 != 0) {
        *output = *output + 3;
        child = ((NodeTreeWritePositionsNode *)skies_host_address(node->sibling_30));
        (*output)[0] = child->x_08;
        (*output)[1] = child->y_0C;
        (*output)[2] = child->z_10;

        if (child->child_2C != 0) {
            *output = *output + 3;
            grandchild3 = ((NodeTreeWritePositionsNode *)skies_host_address(child->child_2C));
            (*output)[0] = grandchild3->x_08;
            (*output)[1] = grandchild3->y_0C;
            (*output)[2] = grandchild3->z_10;
            if (grandchild3->child_2C != 0) {
                *output += 3;
                node_tree_write_positions(((NodeTreeWritePositionsNode *)skies_host_address(grandchild3->child_2C)), output);
            }
            if (grandchild3->sibling_30 != 0) {
                *output += 3;
                node_tree_write_positions(((NodeTreeWritePositionsNode *)skies_host_address(grandchild3->sibling_30)), output);
            }
        }
        if (child->sibling_30 != 0) {
            *output = *output + 3;
            grandchild4 = ((NodeTreeWritePositionsNode *)skies_host_address(child->sibling_30));
            (*output)[0] = grandchild4->x_08;
            (*output)[1] = grandchild4->y_0C;
            (*output)[2] = grandchild4->z_10;
            if (grandchild4->child_2C != 0) {
                *output += 3;
                node_tree_write_positions(((NodeTreeWritePositionsNode *)skies_host_address(grandchild4->child_2C)), output);
            }
            if (grandchild4->sibling_30 != 0) {
                *output += 3;
                node_tree_write_positions(((NodeTreeWritePositionsNode *)skies_host_address(grandchild4->sibling_30)), output);
            }
        }
    }
}

/* --- 0x800DC524: copy a list of positions into a model tree --- */

/*
 * model_tree_set_positions: copy a list of positions into a model tree.
 *
 * Game: in traversal order, node first, then the +0x2C branch, then the +0x30 branch.
 * In: node, a cursor on the list.
 * Out: none.
 * Side effects: writes the nodes; advances the cursor.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void model_tree_set_positions(ModelTreeSetPositionsNode *node, ModelTreeSetPositionsCursor *cursor) {
    ModelTreeSetPositionsNode *left;
    ModelTreeSetPositionsNode *right;
    ModelTreeSetPositionsNode *left_child;
    ModelTreeSetPositionsNode *right_child;
    ModelTreeSetPositionsNode *left_child2;
    ModelTreeSetPositionsNode *right_child2;

    node->position.x = cursor->values->x;
    node->position.y = cursor->values->y;
    node->position.z = cursor->values->z;

    if (node->left != 0) {
        cursor->values++;
        left = ((ModelTreeSetPositionsNode *)skies_host_address(node->left));
        left->position.x = cursor->values->x;
        left->position.y = cursor->values->y;
        left->position.z = cursor->values->z;

        if (left->left != 0) {
            cursor->values++;
            left_child = ((ModelTreeSetPositionsNode *)skies_host_address(left->left));
            left_child->position.x = cursor->values->x;
            left_child->position.y = cursor->values->y;
            left_child->position.z = cursor->values->z;
            if (left_child->left != 0) {
                cursor->values++;
                model_tree_set_positions(((ModelTreeSetPositionsNode *)skies_host_address(left_child->left)), cursor);
            }
            if (left_child->right != 0) {
                cursor->values++;
                model_tree_set_positions(((ModelTreeSetPositionsNode *)skies_host_address(left_child->right)), cursor);
            }
        }
        if (left->right != 0) {
            cursor->values++;
            right_child = ((ModelTreeSetPositionsNode *)skies_host_address(left->right));
            right_child->position.x = cursor->values->x;
            right_child->position.y = cursor->values->y;
            right_child->position.z = cursor->values->z;
            if (right_child->left != 0) {
                cursor->values++;
                model_tree_set_positions(((ModelTreeSetPositionsNode *)skies_host_address(right_child->left)), cursor);
            }
            if (right_child->right != 0) {
                cursor->values++;
                model_tree_set_positions(((ModelTreeSetPositionsNode *)skies_host_address(right_child->right)), cursor);
            }
        }
    }

    if (node->right != 0) {
        cursor->values++;
        right = ((ModelTreeSetPositionsNode *)skies_host_address(node->right));
        right->position.x = cursor->values->x;
        right->position.y = cursor->values->y;
        right->position.z = cursor->values->z;

        if (right->left != 0) {
            cursor->values++;
            left_child2 = ((ModelTreeSetPositionsNode *)skies_host_address(right->left));
            left_child2->position.x = cursor->values->x;
            left_child2->position.y = cursor->values->y;
            left_child2->position.z = cursor->values->z;
            if (left_child2->left != 0) {
                cursor->values++;
                model_tree_set_positions(((ModelTreeSetPositionsNode *)skies_host_address(left_child2->left)), cursor);
            }
            if (left_child2->right != 0) {
                cursor->values++;
                model_tree_set_positions(((ModelTreeSetPositionsNode *)skies_host_address(left_child2->right)), cursor);
            }
        }
        if (right->right != 0) {
            cursor->values++;
            right_child2 = ((ModelTreeSetPositionsNode *)skies_host_address(right->right));
            right_child2->position.x = cursor->values->x;
            right_child2->position.y = cursor->values->y;
            right_child2->position.z = cursor->values->z;
            if (right_child2->left != 0) {
                cursor->values++;
                model_tree_set_positions(((ModelTreeSetPositionsNode *)skies_host_address(right_child2->left)), cursor);
            }
            if (right_child2->right != 0) {
                cursor->values++;
                model_tree_set_positions(((ModelTreeSetPositionsNode *)skies_host_address(right_child2->right)), cursor);
            }
        }
    }
}

/* --- 0x800DC828: fldAsterWall route object --- */

/* Retail: 1.0 a channel (look_hooks.h). */
unsigned int skies_aster_wall_ambient = 0xFFFFFF;

#define FLD_ASTER_WALL_TASK_INNER(route) ((FldAsterWallTaskInner *)HOST(((FldAsterWallTaskMotion *)HOST((route)->field_1C8))->inner))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the task's slot 0 is at host +0x28 (task.h); the actor (its 0x270-byte payload)
 * and the player actor keep their retail layout, so the animation (+0xE8, only
 * tested), texture list (+0x100), collision (+0x1B8), record (+0x1C8) and gate
 * (+0x260) slots hold guest addresses (guest.h), as does the record's +0x1C list
 * (model_data.h), whose entries are copied into +0xEC as the u32s they are. The
 * player's collision node keeps the host view the decomp declares.
 *
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008 and Decision 0009 (task header and actor
 * layout).
 *
 * Keeps the object at its offset inside the player's grid cell, fades it out near
 * special areas (ground kinds 5/7 within a height band) and back in elsewhere, and
 * draws it with its +0x1C list's first (or, with an animation, second) entry and
 * the fog and blend settings of the wall. Ends when its gate is set.
 */

/* Route script "fldAsterWall" (lbl_802E2888): keeps the object at its
 * offset inside the player's 2400-unit grid cell, fades field_1C toward
 * -1 near special areas (types 5/7, |y| < 180) and draws it with far
 * plane -1200. */

/*
 * fld_aster_wall_task: the "fldAsterWall" route object: follows the grid, fades near some ground.
 *
 * Game: six fldAsterWall objects sit in the first world-map scene: the rock fields' small
 *   pebbles. They are not the cloud walls: setting all six to their end state in Dolphin
 *   leaves the walls on screen.
 * In: task (the object's actor payload; record +0x1C8, gate +0x260); the player's grid cell
 *   and ground.
 * Out: nothing.
 * Side effects: keeps the object at its offset in the player's 2400-unit grid cell, fades
 *   it near ground kinds 5/7 within a height band, draws it; ends when its gate is set.
 *   The draw saves the light set (scene_light_save_set), sets the first renderer's ambient to 1.0
 *   a channel (lbl_80349604; the bank's ambient byte 0x80) where the scene has its tint,
 *   draws through the first bank's lit walker (chunk_cpu_walk_strips_lit_bank1) and restores the set
 *   (scene_light_restore_set). So the pebbles take the light's direction and colour but never the
 *   tint. skies_aster_wall_ambient scales that ambient (look_hooks.h): retail's 1.0
 *   unless --day-night sets it (the development notes, "Step 3 results").
 * Confirmed: Dolphin task-state tests (PR #68; docs/game/world-map.md, "The cloud walls are
 *   storms on a grid"); patching it in Dolphin needs a state reload (PR #67;
 *   the development notes, "Dolphin's JIT keeps running a function you patched over").
 *   The ambient: a trace of the port at the rock field (1745, 40, 1746) on 2026-11-15,
 *   where skipping chunk_cpu_walk_strips_lit_bank1 removed the pebbles and every strip it drew under the
 *   0x808080 ambient was one of theirs.
 */
void fld_aster_wall_task(FldAsterWallTaskTask *task) {
    FldAsterWallTaskRoute *route = (FldAsterWallTaskRoute *)task->route_24;
    WorldCellMarkerTaskVec3i coords;
    Vec3f point;
    u16 flags;
    s32 value;
    u32 special_type;
    f32 fade = 0.0f; /* port: the fade to put back, where --rocks lent another */

    coords.x = route->byte_16A;
    coords.y = 0;
    coords.z = route->byte_16B;
    world_cell_centre_position(&coords, &point);
    if ((*(FieldActor * *)&player_actor) != 0) {
        grid_cell_steps(&(*(FieldActor * *)&player_actor)->position, &coords);
    } else {
        return;
    }
    if (((Gate *)HOST(route->field_260))->value != 0) {
        task->state_19 = 0xFF;
    } else {
        FieldActor *global = (*(FieldActor * *)&player_actor);
        FldAsterWallTaskResource *resource = (FldAsterWallTaskResource *)HOST(global->collision);
        flags = resource->flags;
        /* area type from the player record +0x1B8 flags */
        special_type = ((u32)flags & 0x7F00) >> 8;
        /* dead: the player was checked above */
        if (global == 0) {
            return;
        }
        if ((((u32)flags >> 8) & 0xFF) != 0 &&
            (special_type == 5 || special_type == 7) &&
            global->position.y > -180.0f &&
            global->position.y < 180.0f) {
            if (route->field_1C > -1.0f) {
                route->field_1C -= 0.1f;
            }
        } else if (route->field_1C < 0.0f) {
            route->field_1C += 0.1f;
        }
    }

    clip_planes_push();
    fog_near = view_near;
    fog_far = -1200.0f;
    view_set_near_far(view_near, -1200.0f);

    switch (task->state_19) {
    case 0:
        route->state_1EC = 1;
        if (route->resource_100 != 0) {
            texture_cache_register_list(HOST(route->resource_100));
        }
        route->field_0C = -1100.0f;
        route->field_10 = -1200.0f;
        route->field_08 = 1;
        route->field_2C = 1;
        route->flags_176 = 0;
        route->x_38 -= point.x;
        route->z_40 -= point.z;
        route->x_104 = route->x_38;
        route->y_108 = route->y_3C;
        route->z_10C = route->z_40;
        task->field_20 = -20000.0f;
        route->flags_176 |= 0x2000;
        task->state_19 = 1;
        break;
    case 1:
        grid_cell_centre(&(*(FieldActor * *)&player_actor)->position, &point);
        /* offset + player cell centre - 2400 * wrapped cell steps */
        route->x_38 = route->x_104 + point.x - 2400.0f * (f32)coords.x;
        route->y_3C = route->y_108;
        route->z_40 = route->z_10C + point.z - 2400.0f * (f32)coords.z;
        scene_light_save_set();
        if (skies_aster_wall_ambient == 0xFFFFFFu) {
            scene_light_set_first_ambient(1.0f, 1.0f, 1.0f);
        } else {
            /* skies: retail's 1.0 scaled for --day-night (look_hooks.h) */
            scene_light_set_first_ambient(1.0f * (f32)((skies_aster_wall_ambient >> 16) & 0xFF) / 255.0f,
                        1.0f * (f32)((skies_aster_wall_ambient >> 8) & 0xFF) / 255.0f,
                        1.0f * (f32)(skies_aster_wall_ambient & 0xFF) / 255.0f);
        }
        material_set_draw_parameters(6, 128, 0, 6, 128, 1);
        if (FLD_ASTER_WALL_TASK_INNER(route)->state > 0) {
            value = FLD_ASTER_WALL_TASK_INNER(route)->value_04;
        } else {
            value = 0;
        }
        route->field_EC = value;
        if (skies_rocks_on != 0 && route->handle_E4 != 0) {
            /* port: --rocks strews real pebbles where these sheets have painted ones */
            skies_rocks_ship(&(*(FieldActor * *)&player_actor)->position.x);
            skies_rocks_note(model_chunk_skip_known_header(HOST(route->handle_E4)), SKIES_ROCKS_PEBBLES);
            if (route->field_1C <= -1.0f && skies_rocks_stay(model_chunk_skip_known_header(HOST(route->handle_E4))) != 0) {
                /* the faded picture is not drawn at all (route_object_draw_three_ways), and its stones went with it, in plain view */
                fade = route->field_1C;
                route->field_1C = -0.99f;
            }
        }
        if (route->field_E8 == 0) {
            route_object_draw_plain_wrapped(route);
        } else {
            if (FLD_ASTER_WALL_TASK_INNER(route)->state > 1) {
                value = FLD_ASTER_WALL_TASK_INNER(route)->value_08;
            } else {
                value = 0;
            }
            route->field_EC = value;
            route_object_draw_with_textures(route);
        }
        if (fade != 0.0f) {
            route->field_1C = fade;
        }
        material_set_draw_parameters(4, 0, 0, 7, 0, 1);
        scene_light_restore_set();
        break;
    case 0xFF:
        if (route->state_1EC != 0 && route->resource_100 != 0) {
            texture_cache_release_list(HOST(route->resource_100), 0);
        }
        route_task_release(task);
        break;
    }
done:
    clip_planes_pop();
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800DCB78: fldStorm1 cloud wall --- */

#define FLD_STORM1_WALL_TASK_MOTION(route) ((FldStorm1WallTaskMotion *)HOST((route)->motion_1C8))

#define FLD_STORM1_WALL_TASK_INNER(route) ((FldAsterWallTaskInner *)HOST(FLD_STORM1_WALL_TASK_MOTION(route)->inner))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the
 * task's slot 0 is at host +0x28 (task.h); the actor (its 0x270-byte payload) keeps
 * its retail layout, so its model (+0xE4), animation (+0xE8, only tested), texture
 * list (+0x100), record (+0x1C8) and gate (+0x260) slots hold guest addresses
 * (guest.h), as do the record's parameter list (+0x10) and +0x1C list
 * (model_data.h), whose entries are copied into +0xEC as the u32s they are.
 *
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008 and Decision 0009 (task header and actor
 * layout).
 *
 * The grid-following sibling of fld_aster_wall_task without the fade: sets up the storm's
 * model animation speed and marks the record's parameter list used, re-anchors once
 * when the priority is -300, and every frame draws the storm (with extra blend bits
 * when it has no animation) and re-anchors it in the player's cell. Ends when its
 * gate is set.
 */

/*
 * fld_storm1_wall_task: the "fldStorm1" route object: one of the world map's cloud walls.
 *
 * Game: the pale translucent walls that edge the open sky on the world map are 20 of these.
 *   Each keeps a fixed offset (multiples of 600 and 1200) inside the 2400-unit grid cell
 *   holding the ship, so the ring of walls travels with the ship.
 * In: task (the storm's actor payload: model +0xE4, record +0x1C8, gate +0x260, priority
 *   field_20); the player's grid cell (grid_cell_centre, grid_cell_steps).
 * Out: nothing.
 * Side effects: sets the model's animation speed, marks the parameter list used, sets the
 *   far plane fog_far (-1200 per the docs), re-anchors once when field_20 is -300 and
 *   every frame after drawing; without an animation draws with render bits 0x405000 (0x400000
 *   is the two-pass back/front draw that fades the wall); ends when its gate is set.
 * Confirmed: killing the 20 fldStorm1 tasks in Dolphin removes the walls; in the port they
 *   draw since PR #68 (docs/game/world-map.md, "The cloud walls are storms on a grid";
 *   the development notes, "A host stand-in that reads an SDK object").
 */
void fld_storm1_wall_task(FldAsterWallTaskTask *task) {
    FldStorm1WallTaskRoute *route = (FldStorm1WallTaskRoute *)task->route_24;
    WorldCellMarkerTaskVec3i coords;
    Vec3f point;
    s32 value;
    int drawn = 0;

    coords.x = route->byte_16A;
    coords.y = 0;
    coords.z = route->byte_16B;
    world_cell_centre_position(&coords, &point);
    if (player_actor != 0) {
        grid_cell_steps(&player_actor->position, &coords);
    } else {
        return;
    }

    if (*(s32 *)HOST(route->gate_260) != 0) {
        task->state_19 = 0xFF;
    } else if (player_actor == 0) {
        return;
    }

    clip_planes_push();
    fog_near = view_near;
    fog_far = -1200.0f;
    view_set_near_far(view_near, -1200.0f);

    switch (task->state_19) {
    case 0:
        route->state_1EC = 1;
        if (route->resource_100 != 0) {
            route->state_1EC = 1;
            texture_cache_register_list(HOST(route->resource_100));
        }
        route->field_0C = -1100.0f;
        route->field_10 = -1200.0f;
        route->field_08 = 1;
        route->field_2C = 1;
        route->flags_176 = 0;
        route->x_38 -= point.x;
        route->z_40 -= point.z;
        route->x_104 = route->x_38;
        route->y_108 = route->y_3C;
        route->z_10C = route->z_40;
        texcoord_translate_tree(HOST(route->field_E4), (s16)(world_ambience_frame_count * 3), 0, 0);
        route->flags_176 = 0x2001;
        *(s32 *)((u8 *)HOST(FLD_STORM1_WALL_TASK_MOTION(route)->init_object) + 0x14) |= 1;
        route->field_2C = 0;
        task->field_20 = -300.0f;
        task->state_19 = 1;
        break;
    case 1:
        /* one-shot re-anchor (-300 -> -255) */
        if (-300.0f == task->field_20) {
            grid_cell_centre(&player_actor->position, &point);
            route->x_38 = route->x_104 + point.x -
                          2400.0f * (f32)coords.x;
            route->y_3C = route->y_108;
            route->z_40 = route->z_10C + point.z - 2400.0f * (f32)coords.z;
            task->field_20 = -255.0f;
        }
        scene_light_save_set();
        scene_light_set_first_ambient(1.0f, 1.0f, 1.0f);
        texcoord_translate_tree(HOST(route->field_E4), 3, 0, 0);
        if (FLD_STORM1_WALL_TASK_INNER(route)->state > 0) {
            value = FLD_STORM1_WALL_TASK_INNER(route)->value_04;
        } else {
            value = 0;
        }
        route->field_EC = value;
        if (route->field_E4 != 0 && skies_cloud_walls_on != 0) {
            /* port: --real-clouds grows a bank of cloud there instead (cloud_walls.cpp) */
            grid_cell_centre(&player_actor->position, &point);
            drawn = skies_cloud_wall(model_chunk_skip_known_header(HOST(route->field_E4)), &route->x_38, &point.x);
        }
        if (drawn == 0 && route->field_E8 == 0) {
            {
                int handle = render_flags_read_word();
                /* temporarily set bits 0x00405000 */
                render_flags_set_word(handle | 0x00405000);
                route_object_draw_plain_wrapped(route);
                render_flags_set_word(handle);
            }
        } else if (drawn == 0) {
            if (FLD_STORM1_WALL_TASK_INNER(route)->state > 1) {
                value = FLD_STORM1_WALL_TASK_INNER(route)->value_08;
            } else {
                value = 0;
            }
            route->field_EC = value;
            route_object_draw_with_textures(route);
        }
        grid_cell_centre(&player_actor->position, &point);
        route->x_38 = route->x_104 + point.x -
                      2400.0f * (f32)coords.x;
        route->y_3C = route->y_108;
        route->z_40 = route->z_10C + point.z - 2400.0f * (f32)coords.z;
        scene_light_restore_set();
        break;
    case 0xFF:
        if (route->state_1EC != 0 && route->resource_100 != 0) {
            texture_cache_release_list(HOST(route->resource_100), 0);
        }
        route_task_release(task);
        break;
    }
    clip_planes_pop();
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800DCF18: fldHakken2 discovery box --- */

/* FldHakken2BoxTaskRoute script "fldHakken2" (lbl_802E2888): places a discovery box object
 * sized by params width/height, skips to state 2 when the discovery flag
 * 0xB54 + index is already set, and flags discovery_box_inside_flags bit 0 while the
 * player ship is inside the box. */
void fld_hakken2_box_task(FldHakken2BoxTaskTask *task)
{
    MotionParams *params;
    FieldActor *global;
    FieldActor *route;
    FloatTemplate shape;
    s32 is_set;
    u32 bit_index;

    route = task->route_24;
    params = ((MotionParams *)skies_host_address(((Motion *)skies_host_address(route->input))->params_10));
    global = (*(FieldActor * *)&player_actor);
    if (global == 0) {
        return;
    }
    if (task->state_19 != 0xFF && player_ship_placed == 0) {
        return;
    }

    switch (task->state_19) {
    case 0:
        /* 8 vertices of a +-1 cube: x/z scaled by width, y by height */
        shape = fld_hakken2_box_corners;
        shape.values[0] *= params->width_30;
        shape.values[1] *= params->height_34;
        shape.values[2] *= params->width_30;
        shape.values[3] *= params->width_30;
        shape.values[4] *= params->height_34;
        shape.values[5] *= params->width_30;
        shape.values[6] *= params->width_30;
        shape.values[7] *= params->height_34;
        shape.values[8] *= params->width_30;
        shape.values[9] *= params->width_30;
        shape.values[10] *= params->height_34;
        shape.values[11] *= params->width_30;
        shape.values[12] *= params->width_30;
        shape.values[13] *= params->height_34;
        shape.values[14] *= params->width_30;
        shape.values[15] *= params->width_30;
        shape.values[16] *= params->height_34;
        shape.values[17] *= params->width_30;
        shape.values[18] *= params->width_30;
        shape.values[19] *= params->height_34;
        shape.values[20] *= params->width_30;
        shape.values[21] *= params->width_30;
        shape.values[22] *= params->height_34;
        shape.values[23] *= params->width_30;

        if (route->resource_100 != 0) {
            texture_cache_register_list(((void *)skies_host_address(route->resource_100)));
        }
        route->speed = -1100.0f;
        route->weight = -1200.0f;
        route->enabled = 1;
        *(s32 *)((u8 *)route + 0x2C) = 1;
        route->resource_1C0 = skies_guest_address(collision_list_new_box(shape.values, -1100.0f));
        ((RenderObject *)skies_host_address(route->resource_1C0))->kind_10 = 0xC0;
        ((RenderObject *)skies_host_address(route->resource_1C0))->id_12 = 0x2E;
        ((RenderObject *)skies_host_address(route->resource_1C0))->value_08 = ((Motion *)skies_host_address(route->input))->value_04;
        ((Vec3f *)skies_host_address(((RenderObject *)skies_host_address(route->resource_1C0))->position_18))->x = route->position.x;
        ((Vec3f *)skies_host_address(((RenderObject *)skies_host_address(route->resource_1C0))->position_18))->y = route->position.y;
        ((Vec3f *)skies_host_address(((RenderObject *)skies_host_address(route->resource_1C0))->position_18))->z = route->position.z;
        ((WorldCellMarkerTaskVec3i *)skies_host_address(((RenderObject *)skies_host_address(route->resource_1C0))->rotation_20))->x = route->angle_x_s32;
        ((WorldCellMarkerTaskVec3i *)skies_host_address(((RenderObject *)skies_host_address(route->resource_1C0))->rotation_20))->y = route->angle;
        ((WorldCellMarkerTaskVec3i *)skies_host_address(((RenderObject *)skies_host_address(route->resource_1C0))->rotation_20))->z = route->angle_z_s32;
        collision_list_update_world(((RenderObject *)skies_host_address(route->resource_1C0)));
        actor_script_state_create(task);
        script_handler_install(route, 0xD, object_take_entry_position);
        route->draw |= 0x1000;

        /* discovery event flags start at 0xB54 (as script_cmd_hakken) */
        bit_index = params->bit_index_38 + 0xB54;
        is_set = event_flag_bits[bit_index >> 5] &
                 (1U << (bit_index & 0x1F));
        is_set = (u32)(-is_set | is_set) >> 31;
        if (is_set) {
            goto bit_set;
        }
        collision_sorted_node_insert(((RenderObject *)skies_host_address(route->resource_1C0)));
        if (route->resource != 0) {
            ((FlagObject *)skies_host_address(route->resource))->flags_14 |= 0x8000;
        }
        route->step_190 = 0.0f;
        task->state_19 = 1;
        return;

bit_set:
        task->state_19 = 2;
        return;

    case 1:
        if (route->position.x + params->width_30 > global->position.x &&
            route->position.x - params->width_30 < global->position.x &&
            route->position.z + params->width_30 > global->position.z &&
            route->position.z - params->width_30 < global->position.z) {
            if (route->position.y + params->height_34 > global->position.y &&
                route->position.y - params->height_34 < global->position.y) {
                /* player inside the box */
                discovery_box_inside_flags |= 1;
            }
        }
        script_actor_step(route);
        if (actor_poll_sync_record(route) == 1) {
            ((RenderObject *)skies_host_address(route->resource_1C0))->flags_14 |= 0x8000;
            if (route->resource != 0) {
                ((FlagObject *)skies_host_address(route->resource))->flags_14 &= ~0x8000;
            }
            route->step_190 = params->finish_value_24;
            task->state_19 = 2;
            return;
        }
        break;

    case 2:
        actor_poll_sync_record(route);
        texcoord_scroll_tree(((void *)skies_host_address(route->model_E4)), params->effect_28, params->effect_2C);
        if (script_actor_step(route) == 0) {
            route_object_draw_with_textures(route);
            return;
        }
        break;

    case 0xFF:
        collision_sorted_node_remove(((RenderObject *)skies_host_address(route->resource_1C0)));
        if (route->resource_100 != 0) {
            texture_cache_release_list(((void *)skies_host_address(route->resource_100)), 0);
        }
        actor_script_state_free(route);
        route_task_release(task);
        break;
    }
}

/* --- 0x800DD5B4: the grid-following discovery box route script task --- */

#define DISCOVERY_BOX_GRID_TASK_MOTION(route) ((DiscoveryBoxGridTaskMotion *)HOST((route)->motion_1C8))

#define RENDER(route) ((DiscoveryBoxGridTaskRenderObject *)HOST((route)->render_1C0))

#define SECONDARY(route) ((FlagObject *)HOST((route)->secondary_1BC))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the task's slot 0 is at host +0x28 (task.h); the actor (its
 * 0x270-byte payload) keeps its retail layout, so its model (+0xE4), texture list
 * (+0x100), descriptor (+0x1BC), render object (+0x1C0), record (+0x1C8) and gate
 * (+0x260, read raw) slots hold guest addresses (guest.h), as does the record's
 * parameter list (+0x10, model_data.h). The render object is a collision volume
 * list (collision_list_new_box), which keeps its retail layout, so its position and rotation
 * words (+0x18, +0x20) are guest addresses, read through HOST(); the descriptor is
 * used only for its flags.
 *
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008 and Decision 0009 (task header and actor
 * layout).
 *
 * As fld_hakken2_box_task, but the box follows the player's map cell, fades the actor
 * (+0x1C) while the player is inside, takes a fixed priority when parameter word 4
 * is not negative, draws with fog, and ends when its gate is set.
 */

void discovery_box_grid_task(FldHakken2BoxTaskTask *task)
{
    MotionParams *params;
    WorldCellMarkerTaskVec3i coords;
    Vec3f point;
    DiscoveryBoxGridTaskRoute *route;
    FloatTemplate shape;
    s32 is_set;
    u32 bit_index;

    route = task->route_24;
    params = (MotionParams *)HOST(DISCOVERY_BOX_GRID_TASK_MOTION(route)->params_10);
    coords.x = *((u8 *)route + 0x16A);
    coords.y = 0;
    coords.z = *((u8 *)route + 0x16B);
    world_cell_centre_position(&coords, &point);
    if ((*(FieldActor * *)&player_actor) != 0) {
        grid_cell_steps(&(*(FieldActor * *)&player_actor)->position, &coords);
    } else {
        return;
    }
    if (*(s32 *)HOST(*(GuestPtr *)((u8 *)route + 0x260)) != 0) {
        task->state_19 = 0xFF;
    } else {
        if ((*(FieldActor * *)&player_actor) == 0) return;
        if (task->state_19 != 0xFF && player_ship_placed == 0) return;
    }
    clip_planes_push();
    fog_near = view_near;
    fog_far = -1200.0f;
    view_set_near_far(view_near, -1200.0f);

    switch (task->state_19) {
    case 0:
        *((s8 *)route + 0x1EC) = 1;
        shape = discovery_box_corners;
        shape.values[0] *= params->width_30;
        shape.values[1] *= params->height_34;
        shape.values[2] *= params->width_30;
        shape.values[3] *= params->width_30;
        shape.values[4] *= params->height_34;
        shape.values[5] *= params->width_30;
        shape.values[6] *= params->width_30;
        shape.values[7] *= params->height_34;
        shape.values[8] *= params->width_30;
        shape.values[9] *= params->width_30;
        shape.values[10] *= params->height_34;
        shape.values[11] *= params->width_30;
        shape.values[12] *= params->width_30;
        shape.values[13] *= params->height_34;
        shape.values[14] *= params->width_30;
        shape.values[15] *= params->width_30;
        shape.values[16] *= params->height_34;
        shape.values[17] *= params->width_30;
        shape.values[18] *= params->width_30;
        shape.values[19] *= params->height_34;
        shape.values[20] *= params->width_30;
        shape.values[21] *= params->width_30;
        shape.values[22] *= params->height_34;
        shape.values[23] *= params->width_30;

        route->render_1C0 = GUEST(((DiscoveryBoxGridTaskRenderObject * (*)(f32 *))collision_list_new_box)(shape.values));
        RENDER(route)->kind_10 = 0xC0;
        RENDER(route)->id_12 = 0x2E;
        RENDER(route)->value_08 = DISCOVERY_BOX_GRID_TASK_MOTION(route)->value_04;
        ((Vec3f *)HOST(RENDER(route)->position_18))->x = route->x_38;
        ((Vec3f *)HOST(RENDER(route)->position_18))->y = route->y_3C;
        ((Vec3f *)HOST(RENDER(route)->position_18))->z = route->z_40;
        ((WorldCellMarkerTaskVec3i *)HOST(RENDER(route)->rotation_20))->x = route->rx_44;
        ((WorldCellMarkerTaskVec3i *)HOST(RENDER(route)->rotation_20))->y = route->ry_48;
        ((WorldCellMarkerTaskVec3i *)HOST(RENDER(route)->rotation_20))->z = route->rz_4C;
        collision_list_update_world(RENDER(route));
        if (route->resource_100 != 0) {
            texture_cache_register_list(HOST(route->resource_100));
        }
        route->speed_0C = -1100.0f;
        route->value_10 = -1200.0f;
        route->state_08 = 1;
        *(s32 *)((u8 *)route + 0x2C) = 1;
        route->x_38 -= point.x;
        route->z_40 -= point.z;
        *(f32 *)((u8 *)route + 0x104) = route->x_38;
        *(f32 *)((u8 *)route + 0x108) = route->y_3C;
        *(f32 *)((u8 *)route + 0x10C) = route->z_40;
        actor_script_state_create(task);
        script_handler_install(route, 0xD, object_take_entry_position);
        route->flags_176 |= 0x1000;

        {
            s32 *values = (s32 *)HOST(DISCOVERY_BOX_GRID_TASK_MOTION(route)->params_10);
            s32 value;
            if (values[0] > 3) value = values[4];
            else value = 0;
            if (value >= 0) *(f32 *)((u8 *)task + 0x20) = -60000.0f;
        }
        bit_index = params->bit_index_38 + 0xB54;
        is_set = event_flag_bits[bit_index >> 5] &
                 (1U << (bit_index & 0x1F));
        is_set = (u32)(-is_set | is_set) >> 31;
        if (is_set) {
            goto bit_set;
        }
        collision_sorted_node_insert(RENDER(route));
        if (route->secondary_1BC != 0) {
            SECONDARY(route)->flags_14 |= 0x8000;
        }
        route->finish_190 = 0.0f;
        task->state_19 = 1;
        goto finished;

bit_set:
        task->state_19 = 2;
        goto finished;

    case 1:
        grid_cell_centre(&(*(FieldActor * *)&player_actor)->position, &point);
        route->x_38 = *(f32 *)((u8 *)route + 0x104) + point.x - 2400.0f * (f32)coords.x;
        route->y_3C = *(f32 *)((u8 *)route + 0x108);
        route->z_40 = *(f32 *)((u8 *)route + 0x10C) + point.z - 2400.0f * (f32)coords.z;
        if (route->x_38 + params->width_30 > (*(FieldActor * *)&player_actor)->position.x &&
            route->x_38 - params->width_30 < (*(FieldActor * *)&player_actor)->position.x &&
            route->z_40 + params->width_30 > (*(FieldActor * *)&player_actor)->position.z &&
            route->z_40 - params->width_30 < (*(FieldActor * *)&player_actor)->position.z) {
            if (route->y_3C + params->height_34 > (*(FieldActor * *)&player_actor)->position.y &&
                route->y_3C - params->height_34 < (*(FieldActor * *)&player_actor)->position.y) {
                discovery_box_inside_flags |= 1;
            }
        }
        *(f32 *)((u8 *)route + 0x1C) = -1.0f;
        script_actor_step(route);
        *(f32 *)((u8 *)route + 0x1C) = 0.0f;
        if (actor_poll_sync_record(route) == 1) {
            RENDER(route)->flags_14 |= 0x8000;
            if (route->secondary_1BC != 0) {
                SECONDARY(route)->flags_14 &= ~0x8000;
            }
            route->finish_190 = params->finish_value_24;
            task->state_19 = 2;
            goto finished;
        }
        break;

    case 2:
        grid_cell_centre(&(*(FieldActor * *)&player_actor)->position, &point);
        route->x_38 = *(f32 *)((u8 *)route + 0x104) + point.x - 2400.0f * (f32)coords.x;
        route->y_3C = *(f32 *)((u8 *)route + 0x108);
        route->z_40 = *(f32 *)((u8 *)route + 0x10C) + point.z - 2400.0f * (f32)coords.z;
        actor_poll_sync_record(route);
        texcoord_scroll_tree(HOST(route->effect_E4), params->effect_28, params->effect_2C);
        deferred_set_alpha_threshold(0xC0);
        if (script_actor_step(route) == 0) {
            route_object_draw_with_textures(route);
        }
        deferred_reset_alpha_threshold();
        break;

    case 0xFF:
        if (*((s8 *)route + 0x1EC) != 0) {
        collision_sorted_node_remove(RENDER(route));
        if (route->resource_100 != 0) {
            texture_cache_release_list(HOST(route->resource_100), 0);
        }
        actor_script_state_free(route);
        }
        route_task_release(task);
        break;
    }
finished:
    clip_planes_pop();
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800DDE60: copy an object's placed position to its start --- */

/*
 * object_take_entry_position: copy an object's placed position to its start.
 *
 * Game: copies the 12 bytes at +0x30 of its entry to +0x104.
 * In: the task.
 * Out: 1.
 * Side effects: writes the object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int object_take_entry_position(ObjectTakeEntryPositionObject *object) {
    ObjectTakeEntryPositionData *data = object->data_24;

    memcpy(data->destination_104, ((u8 *)skies_host_address(data->source_1D8)) + 0x30, 0x0C);
    return 1;
}

/* --- 0x800DDE98: draw a textured screen rectangle --- */

/*
 * Whole-function asm in the decomp, written from its C reference and the
 * arithmetic of the asm. `texture` is a texture list at its retail layout (entries
 * word, u32 count at +0x04), as render_texture_select_list and render_texture_bind_current_list read it; the render-state
 * record is the 0x28-byte block of ten words the render-state helpers take.
 * porting rules: "Assembly-owned replacement boundaries" (screen_rectangle_draw_textured) (see
 * the development notes).
 *
 * Returns for a null `texture`. Initialises a render-state record (draw_context_init_default),
 * binds the list (render_texture_select_list), clamps the frame to count - 1 when (u32)(s16)frame
 * >= count, selects it (render_texture_bind_current_list), and builds four {x, y, z, u, v, colour}
 * vertices (x0, y0, 0, 0) (x0, y1, 0, 1) (x1, y0, 1, 0) (x1, y1, 1, 1) at
 * z = screen_depth_map_range(depth) with colour (u8sat(opacity * 255) << 24) | 0xFFFFFF. When
 * the render-state push (draw_context_push) succeeds it draws them blended (primitive_textured_strip_2d)
 * and pops the state (draw_context_pop(0)). The callers pass full coordinate words; retail
 * keeps their low halfwords and reads them through the GQR5 s16 fast cast (psq_l), an
 * exact conversion, and stores the alpha through the GQR2 u8 fast cast (psq_st),
 * which truncates toward zero and saturates to 0..255, as below.
 */

static u32 u8sat(f32 value)
{
    if (!(value > 0.0f)) {
        return 0;
    }
    if (value >= 255.0f) {
        return 255;
    }
    return (u32)value;
}

void screen_rectangle_draw_textured(s32 x0, s32 y0, s32 x1, s32 y1, void *texture, s32 frame, f32 opacity, f32 depth)
{
    ScreenRectangleDrawTexturedList *list = texture;
    ScreenRectangleDrawTexturedVertex vertices[4];
    u32 state[10];
    f32 left = (f32)(s16)x0;
    f32 top = (f32)(s16)y0;
    f32 right = (f32)(s16)x1;
    f32 bottom = (f32)(s16)y1;
    u32 color;
    f32 z;
    s32 i;

    if (list == 0) {
        return;
    }

    draw_context_init_default(state);
    render_texture_select_list(list);
    frame = (s16)frame;
    if ((u32)frame >= list->count_04) {
        frame = (s16)(list->count_04 - 1);
    }
    render_texture_bind_current_list((s16)frame);

    z = screen_depth_map_range(depth);
    color = (u8sat(opacity * 255.0f) << 24) | 0x00FFFFFFu;

    vertices[0].x = left;
    vertices[0].y = top;
    vertices[0].u = 0.0f;
    vertices[0].v = 0.0f;
    vertices[1].x = left;
    vertices[1].y = bottom;
    vertices[1].u = 0.0f;
    vertices[1].v = 1.0f;
    vertices[2].x = right;
    vertices[2].y = top;
    vertices[2].u = 1.0f;
    vertices[2].v = 0.0f;
    vertices[3].x = right;
    vertices[3].y = bottom;
    vertices[3].u = 1.0f;
    vertices[3].v = 1.0f;
    for (i = 0; i < 4; i++) {
        vertices[i].z = z;
        vertices[i].color = color;
    }

    if (draw_context_push(state) != 0) {
        primitive_textured_strip_2d(vertices, 4, 1);
        draw_context_pop(0);
    }
}

/* --- 0x800DE00C: a scripted screen-picture actor task --- */

/*
 * Departure from the decomp: the task's slot 0 is at host +0x28 (task.h); the actor (its 0x270-byte payload)
 * keeps its retail layout, so its texture list (+0x100) and record (+0x1C8) slots
 * hold guest addresses (guest.h); the texture list is copied from the record's
 * +0x20 as it is.
 *
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008 and Decision 0009 (task header and actor
 * layout).
 *
 * Places the picture, takes the record's texture list and allocates the script
 * state; then waits on the script, slides the picture in while drawing it
 * (screen_rectangle_draw_textured), and fades it out (+0x1C) back to waiting. On exit releases the
 * script state, the texture list and the task.
 */

void screen_picture_actor_task(ScreenPictureActorTaskTask *task)
{
    ScreenPictureActorTaskObject *object = task->object_24;
    f32 step;

    switch (task->state_19) {
    case 0:
        object->x_38 = 640.0f;
        object->y_3C = 72.0f;
        object->z_40 = -1.09f;
        object->handle_100 = ((ScreenPictureActorTaskItem *)HOST(object->item_1C8))->handle_20;
        actor_script_state_create(task);
        task->state_19 = 3;
    case 3:
        switch (actor_poll_sync_record(object)) {
        case 1:
            task->state_19 = 1;
            break;
        }
        script_actor_step(object);
        break;
    case 1: {
        f32 x;
        f32 y;

        script_actor_step(object);
        x = object->x_38;
        y = object->y_3C;
        step = 0.2f * (320.0f - x);
        screen_rectangle_draw_textured((s32)x, (s32)y, (s32)(256.0f + x), (s32)(256.0f + y), HOST(object->handle_100), 0, object->timer_1C, object->z_40);
        object->x_38 += step;
        switch (actor_poll_sync_record(object)) {
        case 2:
            task->state_19 = 4;
            break;
        }
        break;
    }
    case 4: {
        f32 y;
        f32 x;

        y = object->y_3C;
        x = object->x_38;
        screen_rectangle_draw_textured((s32)x, (s32)y, (s32)(256.0f + x), (s32)(256.0f + y), HOST(object->handle_100), 0, object->timer_1C, object->z_40);
        object->timer_1C -= 0.06666667f;
        if (object->timer_1C < -1.0f) {
            task->state_19 = 3;
        }
        break;
    }
    case 2:
    case 0xFF:
        actor_script_state_free(object);
        texture_cache_release_list(HOST(object->handle_100), 0);
        route_task_release(task);
        break;
    case 5:
        break;
    }
}

__declspec(section ".sdata2") const f32 lbl_803495E0 = 600.0f;
