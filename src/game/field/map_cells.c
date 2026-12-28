/*
 * map_cells: map-cell objects, board tiles and route loading.
 */

#include "guest.h"
#include "request_queue.h"
#include "task.h"
#include "pad_record.h"
#include "vec3f.h"
#include "field_actor.h"
#include "route_init_object.h"
#include "rock_hooks.h"
#include "look_hooks.h"

typedef signed int s32;

typedef signed short s16;
typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;
typedef unsigned short u16;
typedef int s32;
typedef signed char s8;
typedef double f64;

typedef struct FieldObjectFlashSequenceTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    FieldActor *route_24;
} FieldObjectFlashSequenceTask;

typedef struct FieldObjectFlashSequenceGroup {
    u8 pad_00[0x14];
    GuestPtr list_14;
} FieldObjectFlashSequenceGroup;

typedef struct FieldObjectFlashSequenceEntry {
    u32 value_00;
} FieldObjectFlashSequenceEntry;

typedef struct FieldObjectFlashSequenceTable {
    f32 values[13];
} FieldObjectFlashSequenceTable;

typedef struct FieldObjectSpawnFlashesBlock {
    f32 value_38;
    f32 value_3C;
    u8 pad_40[0x10];
    f32 value_50;
    f32 value_54;
    f32 value_58;
} FieldObjectSpawnFlashesBlock;

typedef struct FieldObjectSpawnFlashesRoute {
    u8 pad_00[0x38];
    FieldObjectSpawnFlashesBlock block_38;
    u8 pad_5C[0xA4];
    GuestPtr resource_100;
    u8 pad_104[0x64];
    u16 index_168;
    u8 pad_16A[4];
    u16 state_16E;
    u8 pad_170[0x10];
    s32 count_180;
    u8 pad_184[0x44];
    GuestPtr group_1C8;
} FieldObjectSpawnFlashesRoute;

typedef struct FieldObjectSpawnFlashesObject {
    u8 pad_00[0x19];
    u8 status_19;
    u8 pad_1A[0xA];
    FieldObjectSpawnFlashesRoute *route_24;
} FieldObjectSpawnFlashesObject;

typedef struct FieldObjectSpawnFlashesGlobal {
    u8 pad_00[0x38];
    FieldObjectSpawnFlashesBlock block_38;
} FieldObjectSpawnFlashesGlobal;

typedef struct Grid {
    int x, y, z;
} Grid;

typedef struct Record {
    int count;
    int values[4];
    unsigned int flags;
} Record;

typedef struct Motion {
    u8 pad0[0x10];
    GuestPtr setup;
    u8 pad14[8];
    GuestPtr frames;
} Motion;

typedef struct Task {
    u8 pad0[0x19];
    u8 state;
    u8 pad1A[6];
    float timer;
    FieldActor *route;
} Task;

typedef struct SphereRidingObjectTaskRoute {
    u8 pad_000[8];
    u32 field_008;
    f32 field_00C;
    f32 field_010;
    u8 pad_014[0x18];
    u32 field_02C;
    u8 pad_030[8];
    f32 field_038;
    f32 field_03C;
    f32 field_040;
    u8 pad_044[0xC];
    f32 field_050;
    f32 field_054;
    f32 field_058;
    u8 pad_05C[0xA4];
    unsigned int resource_100 /* guest address: void * */;
    u8 pad_104[0x6A];
    u16 field_16E;
    u8 pad_170[6];
    u16 field_176;
} SphereRidingObjectTaskRoute;

typedef struct SphereRidingObjectTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    SphereRidingObjectTaskRoute *route_24;
} SphereRidingObjectTaskTask;

typedef struct ScrollingFloorFollowerTaskRoute {
    u8 pad_000[0x2C];
    u32 field_02C;
    u8 pad_030[8];
    f32 field_038;
    f32 field_03C;
    f32 field_040;
    u8 pad_044[4];
    u32 field_048;
    u8 pad_04C[0x98];
    unsigned int field_0E4 /* guest address: void * */;
    u8 pad_0E8[0x18];
    unsigned int resource_100 /* guest address: void * */;
    u8 pad_104[0x72];
    u16 field_176;
    u8 pad_178[0xD4];
    f32 field_24C;
    f32 field_250;
} ScrollingFloorFollowerTaskRoute;

typedef struct ScrollingFloorFollowerTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    ScrollingFloorFollowerTaskRoute *route_24;
} ScrollingFloorFollowerTaskTask;

typedef struct PlayerCentredObjectTaskRoute PlayerCentredObjectTaskRoute;
typedef struct PlayerCentredObjectTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    PlayerCentredObjectTaskRoute *route_24;
} PlayerCentredObjectTaskTask;

typedef struct PlayerCentredObjectTaskRoute {
    u8 pad_000[0x8];
    u32 field_008;
    u8 pad_00C[0x0C];
    u32 field_018;
    u8 pad_01C[0x10];
    u32 field_02C;
    u8 pad_030[0x8];
    f32 field_038;
    f32 field_03C;
    f32 field_040;
    u8 pad_044[0xBC];
    unsigned int resource_100 /* guest address: void * */;
    u8 pad_104[0x72];
    u16 field_176;
} PlayerCentredObjectTaskRoute;

typedef struct MapCellSceneryTaskRoute {
    u8 pad0[8];
    int flags8;
    float speed, weight;
    u8 pad14[0x18];
    int flags2C;
    u8 pad30[8];
    Vec3f position;
    u8 pad44[0xA0];
    GuestPtr renderObject;
    GuestPtr alternate;
    int frame;
    u8 padF0[0x10];
    GuestPtr resource;
    Vec3f saved;
    u8 pad110[0x5A];
    u8 column, row;
    u8 pad16C[0xA];
    unsigned short flags176;
    u8 pad178[0x50];
    GuestPtr motion;
    u8 pad1CC[0x20];
    u8 acquired;
    u8 pad1ED[0x73];
    GuestPtr status;
} MapCellSceneryTaskRoute;

typedef struct MapCellSceneryTaskTask {
    u8 pad0[0x19];
    u8 state;
    u8 pad1A[6];
    float timer;
    MapCellSceneryTaskRoute *route;
} MapCellSceneryTaskTask;

typedef struct MapCellRelativeObjectTaskRoute {
    u8 pad0[0x38];
    Vec3f position;
    u8 pad44[0xC0];
    Vec3f saved;
    u8 pad110[0x5A];
    u8 column, row;
    u8 pad16C[0xF4];
    unsigned int status /* guest address: int * */;
} MapCellRelativeObjectTaskRoute;

typedef struct MapCellRelativeObjectTaskTask {
    u8 pad0[0x19];
    u8 state;
    u8 pad1A[0xA];
    MapCellRelativeObjectTaskRoute *route;
} MapCellRelativeObjectTaskTask;

typedef struct MapCellFollowerDelayedRoute {
    u8 pad0[8];
    int flags8;
    float speed, weight;
    u8 pad14[0x18];
    int flags2C;
    u8 pad30[8];
    Vec3f position;
    u8 pad44[0xA4];
    GuestPtr alternate;
    int frame;
    u8 padF0[0x10];
    GuestPtr resource;
    Vec3f saved;
    u8 pad110[0x5A];
    u8 column, row;
    u8 pad16C[0xA];
    unsigned short flags176;
    u8 pad178[2];
    u16 type_17A;
    u8 pad17C[0x4C];
    GuestPtr motion;
    u8 pad1CC[0x20];
    u8 acquired;
    u8 pad1ED[0x73];
    GuestPtr status;
} MapCellFollowerDelayedRoute;

typedef struct MapCellFollowerDelayedTask {
    u8 pad0[0x19];
    u8 state;
    u8 pad1A[6];
    float timer;
    MapCellFollowerDelayedRoute *route;
} MapCellFollowerDelayedTask;

typedef struct WorldCellFilesRequestStep {
    s32 x_00;
    s32 y_04;
    s32 z_08;
} WorldCellFilesRequestStep;

typedef struct WorldCellFilesRequestRule {
    const char *key_00;
    s32 flag_04;
} WorldCellFilesRequestRule;

typedef struct MapCellLoaderTaskResource {
    s32 count_00;
} MapCellLoaderTaskResource;

typedef struct MapCellLoaderTaskPayload {
    u8 previous_00;
    u8 pad_01[3];
    s32 x_04;
    s32 y_08;
    s32 z_0C;
    GuestPtr resource_10;
    GuestPtr handle_14;
    GuestPtr tasks_18;
    s32 stopping_1C;
    s32 word_20;
} MapCellLoaderTaskPayload;

typedef struct MapCellLoaderTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    MapCellLoaderTaskPayload *payload_24;
} MapCellLoaderTaskTask;

typedef struct MapCellRunObjectsTask MapCellRunObjectsTask;
typedef void (*MapCellRunObjectsCallback)(MapCellRunObjectsTask* task);

typedef struct MapCellRunObjectsTask {
    SkiesTask header;
} MapCellRunObjectsTask;

typedef struct MapCellRunObjectsCount {
    u32 count_00;
} MapCellRunObjectsCount;

typedef struct MapCellRunObjectsState {
    u8 pad_00[0x10];
    GuestPtr count_10;
    u8 pad_14[0x04];
    GuestPtr tasks_18;
} MapCellRunObjectsState;

typedef struct MapCellSpawnBatchMode MapCellSpawnBatchMode;
typedef struct MapCellSpawnBatchManager {
    u8 pad_00[0x24];
    MapCellSpawnBatchMode *mode_24;
} MapCellSpawnBatchManager;

typedef struct MapCellSpawnBatchMode {
    u8 pad_00[0x4];
    s32 value_04;
    u8 pad_08[0x4];
    s32 value_0C;
    GuestPtr count_10;
    u8 pad_14[0x4];
    GuestPtr tasks_18;
    u8 pad_1C[0x4];
    s32 next_20;
} MapCellSpawnBatchMode;

typedef struct MapCellSpawnBatchTask {
    u8 pad_00[0x24];
    RouteInitObject *route_24;
} MapCellSpawnBatchTask;

typedef struct MapCellGridTaskPayload {
    u8 previous_00;
    u8 pad_01[3];
    s32 x_04;
    s32 y_08;
    s32 z_0C;
    u8 pad_10[0x14];
} MapCellGridTaskPayload;

typedef struct MapCellGridTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    MapCellGridTaskPayload *payload_24;
} MapCellGridTaskTask;

typedef struct MapCellGridTaskEntry {
    const char *name_00;
    s32 index_04;
} MapCellGridTaskEntry;

typedef struct MapCellGridTaskRuntime {
    u8 pad_00[0x88];
    u32 flags_88;
} MapCellGridTaskRuntime;

typedef struct MapCellOffsetClassifyPosition {
    f32 x_00;
    u8 pad_04[4];
    f32 z_08;
} MapCellOffsetClassifyPosition;

typedef struct MapCellOffsetClassifyState {
    s32 x_00;
    u8 pad_04[4];
    s32 z_08;
} MapCellOffsetClassifyState;

typedef struct RouteWarpMenuState {
    s32 previous_route_id_00;
    s32 route_id_04;
    s8 route_letter_08;
    u8 pad_09[0xB];
} RouteWarpMenuState;

typedef struct RouteManagerCreateState {
    char pad_00[0x24];
    unsigned char *slots;
} RouteManagerCreateState;

typedef struct RouteManagerTaskTask {
    char pad_00[0x18];
    u8 flags_18;
    u8 state_19;
} RouteManagerTaskTask;

_Static_assert(__builtin_offsetof(FieldObjectFlashSequenceTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(FieldObjectFlashSequenceGroup, list_14) == 0x14, "record model list is retail +0x14");
_Static_assert(__builtin_offsetof(FieldObjectSpawnFlashesRoute, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(FieldObjectSpawnFlashesRoute, count_180) == 0x180, "actor +0x180 keeps its retail offset");
_Static_assert(__builtin_offsetof(FieldObjectSpawnFlashesRoute, group_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(FieldObjectSpawnFlashesRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(FieldObjectSpawnFlashesObject, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(Task, timer) == 0x20, "task +0x20 keeps its retail offset (task.h)");
_Static_assert(__builtin_offsetof(Task, route) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(Motion, setup) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(Motion, frames) == 0x1C, "record chunk list is retail +0x1C");
_Static_assert(__builtin_offsetof(MapCellSceneryTaskRoute, renderObject) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(MapCellSceneryTaskRoute, alternate) == 0x0E8, "actor motion slot is retail +0xE8");
_Static_assert(__builtin_offsetof(MapCellSceneryTaskRoute, frame) == 0x0EC, "actor +0xEC keeps its retail offset");
_Static_assert(__builtin_offsetof(MapCellSceneryTaskRoute, resource) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(MapCellSceneryTaskRoute, flags176) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(MapCellSceneryTaskRoute, motion) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(MapCellSceneryTaskRoute, acquired) == 0x1EC, "actor +0x1EC keeps its retail offset");
_Static_assert(__builtin_offsetof(MapCellSceneryTaskRoute, status) == 0x260, "actor +0x260 slot is retail +0x260");
_Static_assert(sizeof(MapCellSceneryTaskRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(MapCellSceneryTaskTask, timer) == 0x20, "task +0x20 keeps its retail offset (task.h)");
_Static_assert(__builtin_offsetof(MapCellSceneryTaskTask, route) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(MapCellFollowerDelayedRoute, alternate) == 0x0E8, "actor motion slot is retail +0xE8");
_Static_assert(__builtin_offsetof(MapCellFollowerDelayedRoute, frame) == 0x0EC, "actor +0xEC keeps its retail offset");
_Static_assert(__builtin_offsetof(MapCellFollowerDelayedRoute, resource) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(MapCellFollowerDelayedRoute, flags176) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(MapCellFollowerDelayedRoute, motion) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(MapCellFollowerDelayedRoute, acquired) == 0x1EC, "actor +0x1EC keeps its retail offset");
_Static_assert(__builtin_offsetof(MapCellFollowerDelayedRoute, status) == 0x260, "actor +0x260 slot is retail +0x260");
_Static_assert(sizeof(MapCellFollowerDelayedRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(MapCellFollowerDelayedTask, timer) == 0x20, "task +0x20 keeps its retail offset (task.h)");
_Static_assert(__builtin_offsetof(MapCellFollowerDelayedTask, route) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(sizeof(MapCellLoaderTaskPayload) == 0x24, "the map-cell payload is map_cell_grid_task's 0x24 bytes");
_Static_assert(__builtin_offsetof(MapCellLoaderTaskTask, payload_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(MapCellRunObjectsState, tasks_18) == 0x18, "the map-cell payload keeps its retail offsets");
_Static_assert(sizeof(MapCellSpawnBatchMode) == 0x24, "the map-cell payload is 0x24 bytes");
_Static_assert(__builtin_offsetof(MapCellSpawnBatchManager, mode_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(MapCellSpawnBatchTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(RouteManagerTaskTask, flags_18) == 0x18, "task flags stay at +0x18 (task.h)");

extern const char world_cell_path_suffix[];
extern const char map_cell_grid_format[];
extern const char map_cell_grid_message[];
extern char world_map_warp_to_position_stage_name[];
extern WorldCellFilesRequestRule world_cell_variant_rules[];
extern FieldObjectFlashSequenceTable flash_sequence_fades[4];
extern void *world_cell_file_requests[][7];
extern char world_cell_file_names[6][7][0x10];
extern u8 world_cell_load_status[6][7];
extern void *map_cell_tasks[];
extern s32 lbl_8030A2DC[3];
extern u8 world_map_warp_position[];
extern u8 saved_pose_coords[];
extern u8 scene_lights[];
extern u8 script_byte_variables[];
extern MapCellGridTaskRuntime event_flag_bits;
extern s32 party_route[];
extern float fog_near;
extern float fog_far;
extern s32 world_base_files_pending;
extern void *world_base_file_data[2];
extern s32 world_cell_files_loaded;
extern s32 world_cell_preload_active;
extern s32 world_cell_object_count;
extern f32 world_cell_fade_range[2];
extern unsigned char *route_manager;
extern s32 player_ship_placed;
extern s32 world_map_warp_pending;
extern FieldActor *player_actor;
extern s32 player_footprint_points;
extern char *field_directory;
extern void (*field_route_handler)(void *object);
extern s32 saved_pose_valid[2];
extern float view_near;
extern void *task_layer4;
extern s32 field_after_battle;
extern const f32 lbl_8034915C;
extern const f32 lbl_80349160;
extern const char map_cell_loader_format[];

extern double __fabs(double value);
extern void warp_request_stage_unparsed(char *name);
extern s32 named_file_take_if_loaded(void *route);
extern void field_data_unload_base_name(void *route);
extern void named_file_request(const char *name);
extern void route_object_fade_set_floats(f32 x, f32 z);
extern void route_object_fade_set_colour(s32 value);
extern void route_object_fade_set_mode(s32 value);
extern void route_object_fade_set_active(s32 value);
extern void field_route_default_handler(void *object);
extern void route_task_release(FieldObjectFlashSequenceTask *task);
extern void route_script_spawn_into(MapCellSpawnBatchTask *task, u32 selector, void *table);
extern void field_data_drop_node(void *resource);
extern void field_data_drop_node_twin(void *resource);
extern void field_data_register_mode1(s32 first, void *second, void *third);
extern void *field_data_take_result(void *handle);
extern void *field_data_request(char *path, s32 priority);
extern void *actor_find_by_id(u32 id);
extern void route_motion_record_init(RouteInitObject *route);
extern FieldObjectSpawnFlashesObject *route_actor_task_spawn(void *allocator, void (*kind)(void));
extern void clip_planes_pop(void);
extern void clip_planes_push(void);
extern void clip_planes_set(f32 x, f32 y);
extern void *file_request_take_result(void *handle);
extern s32 file_request_is_complete(void *handle);
extern void *file_request_queue_read_with_callback(char *path, void (*callback)(void *, void *), s32 value);
extern void deferred_reset_alpha_threshold(void);
extern void deferred_set_alpha_threshold(int);
extern void scene_light_restore_set(void);
extern void scene_light_save_set(void);
extern void scene_light_set_ambient(f32 x, f32 y, f32 z);
extern void scene_light_set_first_ambient(float, float, float);
extern void *model_load_register_textures(void *value);
extern MapCellLoaderTaskResource *model_load_with_textures(char *name);
extern MapCellLoaderTaskResource *model_load_take_background(void *handle);
extern s32 model_load_background_status(void *handle);
extern s32 model_load_background_flag(void);
extern void model_load_cancel_background(void *handle);
extern void *model_load_start_background(MapCellLoaderTaskTask *task, char *name);
extern void debug_print_compiled_out(const char *format, ...);
extern void words_copy_block(void *destination, const void *source, s32 length);
extern void arena_free_list0_clone(void *resource);
/* skies: --map-objects (src/features/mapobjects/map_hook.c) */
extern void skies_map_objects_publish(void *file);
extern void skies_map_objects_release(void *file);
extern void *arena_allocate_counted_flagged_list0(s32 value, u32 size);
extern void *arena_allocate_tracked(u32 size);
extern void route_object_draw_with_textures(FieldActor *);
extern void route_object_draw_plain_wrapped(FieldActor *route);
extern void actor_draw_node_tree(FieldActor *);
extern void texcoord_translate_tree(void *, int, int, int);
extern int task_release(MapCellGridTaskTask *task);
extern MapCellGridTaskTask *task_create_after_parent(MapCellGridTaskTask *parent, void *callback);
extern RouteManagerCreateState *task_set_task(void *parent, void (*callback)(void *));
extern void task_queue_by_priority(MapCellRunObjectsTask* task);
extern void texture_cache_release_archive(void *resource, s32 flag);
/* skies: mods' islands (src/features/worldmap/island_tasks.h) */
extern void skies_islands_begin(void *grid);
extern void skies_islands_cell_loaded(void *file);
extern s32 skies_islands_ready(void);
extern void skies_islands_end(void);
extern void texture_cache_release_list(void *resource, s32 mode);
extern void texture_cache_register_list(void *resource);
extern int fn_8025CB24(char *destination, const char *format, ...);
extern int fn_8025EF48(const char *left, const char *right, u32 count);
extern void fn_8025F120(void *destination, const char *source);
extern f32 math_round_toward_zero(f32 value);
extern f32 math_signed_sqrt(double value);
extern f32 vector_squared_length(const Vec3f *vector);
extern void view_set_near_far(float, float);
extern void material_set_draw_parameters(int,int,int,int,int,int);
extern u32 strlen(const char *text);

void field_object_flash_sequence(void *object_task);
void field_object_spawn_flashes(FieldObjectSpawnFlashesObject *object);
void map_cell_follower_task(Task *task);
void sphere_riding_object_task(SphereRidingObjectTaskTask *task);
void map_cell_follower_delayed_a(void* object);
void map_cell_follower_delayed_b(void* object);
void scrolling_floor_follower_task_a(void* object);
void scrolling_floor_follower_task_b(void* object);
void scrolling_floor_follower_task(ScrollingFloorFollowerTaskTask *task);
void player_centred_object_task(PlayerCentredObjectTaskTask *task);
void route_task_release_forward(void *task);
void map_cell_scenery_task(MapCellSceneryTaskTask *task);
void map_cell_relative_object_task(MapCellRelativeObjectTaskTask *task);
void map_cell_follower_delayed(MapCellFollowerDelayedTask *task);
s32 board_tiles_pending(void);
s32 world_cell_files_ready(void);
void world_cell_files_request(void);
void board_tile_load_callback(void *unused, RequestResult *object);
void map_cell_loader_task(MapCellLoaderTaskTask *task);
s32 map_cell_run_objects(MapCellRunObjectsState* state, s32 expire_negative);
s32 map_cell_spawn_batch(MapCellSpawnBatchManager *manager, u32 selector);
void map_cell_clear_last_row(void);
void map_cell_grid_task(MapCellGridTaskTask *task);
s32 map_cell_offset_classify(MapCellOffsetClassifyPosition *position, MapCellOffsetClassifyState *state);
s32 stage_is_open_sky(void);
void world_map_warp_to_position(float x, float y, float z);
s32 named_route_load(s32 index);
void named_route_unload(s32 index);
s32 named_route_start_load(const char *name, int index_wide);
void route_manager_request_end(void);
void route_manager_create(void);
void route_manager_task(RouteManagerTaskTask *task);

/* --- 0x800C6890: a field object's flash sequence --- */

/*
 * Departure from the decomp: the task's
 * slot 0 is at host +0x28, as the host header (task.h) has it. The object (a 0x270-byte
 * actor payload) keeps its retail layout, so its field record slot (+0x1C8) holds a
 * guest address (guest.h); the record (model_data.h) keeps its +0x14 model list as a
 * guest address, and the list's words (count, then items) are guest addresses too.
 * Each item's first word (the model's guest address) is copied into the object's model
 * slot (+0xE4) as it is.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * For 24 frames, runs the object (route_object_draw_plain_wrapped) once per lit channel of flash_sequence_fades
 * with that channel's model (list item 4 * index + i + 1) and fade, then ends the task
 * (route_task_release).
 */

void field_object_flash_sequence(void *object_task)
{
    FieldObjectFlashSequenceTask *task = (FieldObjectFlashSequenceTask *)object_task;
    FieldActor *route;
    s32 i;

    route = task->route_24;
    switch (task->state_19) {
    case 0:
    {
        FieldObjectFlashSequenceTable *table = flash_sequence_fades;

        for (i = 0; i < 4; i++) {
            if (0.0f != table[i].values[route->timer / 2]) {
                route->model_E4 = ((FieldObjectFlashSequenceEntry *)HOST(((GuestPtr *)HOST(((FieldObjectFlashSequenceGroup *)HOST(route->input))
                                                                   ->list_14))[(route->phase * 4) + i + 1]))
                                     ->value_00;
                route->fade = (table[i].values[route->timer / 2] / 100.0f) - lbl_8034915C;
                route_object_draw_plain_wrapped(route);
            }
        }
        if (++route->timer >= 24) {
            task->state_19 = 0xFF;
        }
        break;
    }
    case 0xFE:
        break;
    case 0xFF:
        route_task_release(task);
        break;
    }
}

/* --- 0x800C69CC: spawn a field object's flash sequences --- */

/*
 * Departure from the decomp: the
 * task's slot 0 is at host +0x28, as the host header (task.h) has it. The object and the
 * spawned one (0x270-byte actor payloads) keep their retail layout, so their texture
 * list (+0x100) and field record (+0x1C8) slots hold guest addresses (guest.h): copied
 * from object to object as they are, read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0 registers the texture list (texture_cache_register_list). In state 1, while controller 0 has
 * flag 0x400, spawns an field_object_flash_sequence task (route_actor_task_spawn) at the player's position (raised,
 * unscaled) sharing the object's textures and record, with the next of three phases.
 * State 0xFF releases the list (texture_cache_release_list) and ends the task (route_task_release).
 */

void field_object_spawn_flashes(FieldObjectSpawnFlashesObject *object)
{
    FieldObjectSpawnFlashesObject *task;
    FieldObjectSpawnFlashesRoute *route;

    switch (object->status_19) {
    case 0:
        texture_cache_register_list(HOST(object->route_24->resource_100));
        object->status_19 = 1;
        break;
    case 1:
        if ((pad_record_table[0]->pressed & 0x400) != 0) {
            task = route_actor_task_spawn(object, field_object_flash_sequence);
            route = task->route_24;
            route->state_16E = 3;
            words_copy_block(&route->block_38, &(*(FieldObjectSpawnFlashesGlobal * *)&player_actor)->block_38, 0x24);
            {
                const f32 *second = &lbl_8034915C;
                const f32 *first = &lbl_80349160;

                route->block_38.value_3C = *first;
                route->block_38.value_54 = *second;
                route->block_38.value_58 = *second;
                route->block_38.value_50 = *second;
            }
            route->resource_100 = object->route_24->resource_100;
            route->group_1C8 = object->route_24->group_1C8;
            route->index_168 = object->route_24->count_180++;
            if (object->route_24->count_180 > 2) {
                object->route_24->count_180 = 0;
            }
        }
        break;
    case 0xFE:
        break;
    case 0xFF:
        texture_cache_release_list(HOST(object->route_24->resource_100), 0);
        route_task_release(object);
        break;
    }
}

/* --- 0x800C6B04: a map-cell object that follows the player across cells --- */

/*
 * Departure from the decomp: the task's slot 0 is at host +0x28, as the host header (task.h) has
 * it. The object (a 0x270-byte actor payload) keeps its retail layout, so its model
 * (+0xE4), motion (+0xE8), texture list (+0x100), field record (+0x1C8) and status
 * (+0x260, the map-cell payload's +0x1C word, map_cell_spawn_batch) slots hold guest addresses
 * (guest.h), read through HOST(); the record's +0x10/+0x1C lists are guest addresses too.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Each frame finds the player's cell (map_cell_offset_classify) with the field fog set. State 0,
 * unless the cell has stopped (status 1), registers the texture list, sets the object's
 * motion defaults and moves it into the cell's frame. State 1 keeps it at its saved
 * place relative to the player's cell and draws it (actor_draw_node_tree); a stopped cell ends
 * it, releasing the list (texture_cache_release_list) and the task (route_task_release).
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

void map_cell_follower_task(Task *task)
{
    FieldActor *route = task->route;
    Grid grid;
    float x, z;

    grid.x = route->column;
    grid.y = 0;
    grid.z = route->row;
    x = (2400.0f * -(float)grid.x + 8400.0f) - 1200.0f;
    z = (2400.0f * -(float)grid.z + 7200.0f) - 1200.0f;

    if (player_actor) {
        map_cell_offset_classify(&player_actor->position, &grid);
    } else {
        return;
    }

    clip_planes_push();
    fog_near = view_near;
    fog_far = -1200.0f;
    view_set_near_far(view_near, -1200.0f);
    switch (task->state) {
    case 0:
        if (*(int *)HOST(route->parent_payload_260) != 1) {
            if (route->resource_100) {
                route->enabled_1EC_u8 = 1;
                texture_cache_register_list(HOST(route->resource_100));
            } else
                route->enabled_1EC_u8 = 0;
            route->speed = -1100.0f;
            route->weight = -1200.0f;
            route->enabled = 1;
            route->render_value_2C_s32 = 1;
            route->position.x -= x;
            route->position.z -= z;
            route->target.x = route->position.x;
            route->target.y = route->position.y;
            route->target.z = route->position.z;
            route->phase_16E_u16 = 1;
            task->timer = -60000.0f;
            route->draw &= 0xFF;
            task->state = 1;
        } else {
            task->state = 0xFF;
            task->timer = 0.0f;
        }
        break;
    case 1:
        if (*(int *)HOST(route->parent_payload_260) != 1) {
            float dx = (8400.0f +
                        (-(2400.0f * (float)(int)((8400.0f - player_actor->position.x) /
                                                  2400.0f)) -
                         1200.0f));
            float dz = (7200.0f +
                        (-(2400.0f * (float)(int)((7200.0f - player_actor->position.z) /
                                                  2400.0f)) -
                         1200.0f));

            route->position.x = route->target.x + dx - 2400.0f * (float)grid.x;
            route->position.y = route->target.y;
            route->position.z = route->target.z + dz - 2400.0f * (float)grid.z;
            material_set_draw_parameters(6, 0x80, 0, 6, 0x80, 1);
            if (skies_rocks_on != 0 && route->model_E4 != 0) {
                /* port: --rocks draws solid stones in place of these cards */
                skies_rocks_note((const char *)HOST(route->model_E4) + 8, SKIES_ROCKS_CARDS);
            }
            actor_draw_node_tree(route);
            material_set_draw_parameters(4, 0, 0, 7, 0, 1);
            break;
        }
        task->state = 0xFF;
        task->timer = 0.0f;
        /* Finish immediately when the status changes during active tracking. */
    case 0xFF:
        if (route->resource_100 && (int)route->enabled_1EC_u8 == 1)
            texture_cache_release_list(HOST(route->resource_100), 0);
        route_task_release(task);
        break;
    case 0xFE:
        break;
    }
    clip_planes_pop();
}

/* --- 0x800C6E68: task of an object that rides a sphere under the player --- */

/*
 * sphere_riding_object_task: task of an object that rides a sphere under the player.
 *
 * Game: draws the object with flat ambient light, its height set to sqrt(lbl_803491A0 - d squared)
 *   for the horizontal distance d to the player.
 * In: the task record (state byte +0x19: 0 and 0xFE start, 0xFF end; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; draws; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void sphere_riding_object_task(SphereRidingObjectTaskTask *task)
{
    SphereRidingObjectTaskRoute *route;
    Vec3f delta;
    f32 distance;

    ((void (*)(SphereRidingObjectTaskTask *))clip_planes_push)(task);
    clip_planes_set(-1.1f, -5000.0f);

    route = task->route_24;
    switch (task->state_19) {
    case 0:
        if (route->resource_100 != 0) {
            texture_cache_register_list(((void *)skies_host_address(route->resource_100)));
        }
        route->field_176 = 4;
        route->field_176 = 0;
        route->field_176 = 0;
        route->field_02C = 0;
        route->field_00C = -2000.0f;
        route->field_010 = -2100.0f;
        route->field_008 = 1;
        route->field_16E = 1;
        route->field_050 = 5.0f;
        route->field_054 = 5.0f;
        route->field_058 = 5.0f;
        task->state_19 = 10;
        break;

    case 10:
        if ((*(FieldActor * *)&player_actor) == 0) {
            return;
        }

        delta.x = (*(FieldActor * *)&player_actor)->position.x - route->field_038;
        delta.y = 0.0f;
        delta.z = (*(FieldActor * *)&player_actor)->position.z - route->field_040;
        distance = vector_squared_length(&delta);
        if (distance <= 4000000.0f) {
            route->field_03C = math_signed_sqrt(4064256.0f - distance);
        }
        scene_light_save_set();
        scene_light_set_first_ambient(lbl_8034915C, lbl_8034915C, lbl_8034915C);
        route_object_draw_plain_wrapped(route);
        scene_light_restore_set();
        break;

    case 0xFE:
        break;

    case 0xFF:
        if (route->resource_100 != 0) {
            texture_cache_release_list(((void *)skies_host_address(route->resource_100)), 0);
        }
        route_task_release(task);
        break;
    }

    clip_planes_pop();
}

/* --- 0x800C6FD8: forward to map_cell_follower_delayed --- */

/*
 * map_cell_follower_delayed_a: forward to map_cell_follower_delayed.
 *
 * Game: a table entry for the same task.
 * In: the task record (state byte +0x19: 0 and 0xFE start, 0xFF end; its object at +0x24).
 * Out: none.
 * Side effects: as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void map_cell_follower_delayed_a(void* object) {
    map_cell_follower_delayed(object);
}

/* --- 0x800C6FF8: forward to map_cell_follower_delayed --- */

/*
 * map_cell_follower_delayed_b: forward to map_cell_follower_delayed.
 *
 * Game: a table entry for the same task.
 * In: the task record (state byte +0x19: 0 and 0xFE start, 0xFF end; its object at +0x24).
 * Out: none.
 * Side effects: as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void map_cell_follower_delayed_b(void* object) {
    map_cell_follower_delayed(object);
}

/* --- 0x800C7018: forward to scrolling_floor_follower_task --- */

/*
 * scrolling_floor_follower_task_a: forward to scrolling_floor_follower_task.
 *
 * Game: a table entry for the same task.
 * In: the task record (state byte +0x19: 0 and 0xFE start, 0xFF end; its object at +0x24).
 * Out: none.
 * Side effects: as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void scrolling_floor_follower_task_a(void* object) {
    scrolling_floor_follower_task(object);
}

/* --- 0x800C7038: forward to scrolling_floor_follower_task --- */

/*
 * scrolling_floor_follower_task_b: forward to scrolling_floor_follower_task.
 *
 * Game: a table entry for the same task.
 * In: the task record (state byte +0x19: 0 and 0xFE start, 0xFF end; its object at +0x24).
 * Out: none.
 * Side effects: as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void scrolling_floor_follower_task_b(void* object) {
    scrolling_floor_follower_task(object);
}

/* --- 0x800C7058: task of a layer that follows the player and scrolls under them --- */

/*
 * scrolling_floor_follower_task: task of a layer that follows the player and scrolls under them.
 *
 * Game: keeps the object at the player's x and z and scrolls its texture coordinates by the whole
 *   units the player moved, so the layer seems to stay put: a floor of cloud or sea without
 *   edges.
 * In: the task record (state byte +0x19: 0 and 0xFE start, 0xFF end; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; draws; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void scrolling_floor_follower_task(ScrollingFloorFollowerTaskTask *task)
{
    ScrollingFloorFollowerTaskRoute *route;
    f32 first;
    f32 second;
    int direction;

    ((void (*)(ScrollingFloorFollowerTaskTask *))clip_planes_push)(task);
    fog_near = view_near;
    fog_far = -1200.0f;
    view_set_near_far(view_near, -1200.0f);

    route = task->route_24;
    switch (task->state_19) {
    case 0:
        if (route->resource_100 != 0) {
            texture_cache_register_list(((void *)skies_host_address(route->resource_100)));
        }
        route->field_02C = 0;
        route->field_176 = 1;
        route->field_24C = 0.0f;
        route->field_250 = 0.0f;
        route->field_048 = 0;
        task->state_19 = 1;
        break;
    case 1:
        route->field_038 = (*(FieldActor * *)&player_actor)->position.x;
        route->field_040 = (*(FieldActor * *)&player_actor)->position.z;
        route->field_24C += (*(FieldActor * *)&player_actor)->position.x - (*(FieldActor * *)&player_actor)->target.x;
        route->field_250 -= (*(FieldActor * *)&player_actor)->position.z - (*(FieldActor * *)&player_actor)->target.z;

        first = math_round_toward_zero(route->field_24C);
        route->field_24C -= first;
        second = math_round_toward_zero(route->field_250);
        route->field_250 -= second;

        direction = -1;
        if (first != 0.0f && second != 0.0f) {
            direction = 2;
        } else if (first != 0.0f) {
            direction = 0;
        } else if (second != 0.0f) {
            direction = 1;
        }
        if (direction != -1) {
            texcoord_translate_tree(((void *)skies_host_address(route->field_0E4)), (int)first, (int)second, direction);
        }
        route_object_draw_plain_wrapped(route);
        break;
    case 0xFE:
        break;
    case 0xFF:
        if (route->resource_100 != 0) {
            texture_cache_release_list(((void *)skies_host_address(route->resource_100)), 0);
        }
        route_task_release(task);
        break;
    }

    clip_planes_pop();
}

/* --- 0x800C7230: task of an object kept on the player --- */

/*
 * player_centred_object_task: task of an object kept on the player.
 *
 * Game: keeps the object at the player's position and draws it with the scene's ambient colour
 *   (scene_lights +0x94).
 * In: the task record (state byte +0x19: 0 and 0xFE start, 0xFF end; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; draws; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void player_centred_object_task(PlayerCentredObjectTaskTask *task)
{
    PlayerCentredObjectTaskRoute *route;

    ((void (*)(PlayerCentredObjectTaskTask *))clip_planes_push)(task);
    fog_near = -1.0f;
    fog_far = -60000.0f;
    view_set_near_far(-1.0f, -60000.0f);
    clip_planes_set(-1.0f, -65535.0f);

    route = task->route_24;
    switch (task->state_19) {
    case 0:
        if (route->resource_100 != 0) {
            texture_cache_register_list(((void *)skies_host_address(route->resource_100)));
        }
        route->field_176 = 4;
        route->field_176 = 3;
        route->field_176 = 0;
        route->field_018 = 0x100;
        route->field_02C = 0;
        route->field_008 = 0;
        task->state_19 = 1;
        break;
    case 1:
        if ((*(FieldActor * *)&player_actor) != 0) {
            route->field_038 = (*(FieldActor * *)&player_actor)->position.x;
            route->field_03C = (*(FieldActor * *)&player_actor)->position.y;
            route->field_040 = (*(FieldActor * *)&player_actor)->position.z;
        }
        scene_light_save_set();
        scene_light_set_ambient(
            *(f32 *)(scene_lights + 0x94),
            *(f32 *)(scene_lights + 0x98),
            *(f32 *)(scene_lights + 0x9C));
        route_object_draw_plain_wrapped(route);
        scene_light_restore_set();
        break;
    case 0xFF:
        if (route->resource_100 != 0) {
            texture_cache_release_list(((void *)skies_host_address(route->resource_100)), 0);
        }
        route_task_release(task);
        break;
    case 0xFE:
        break;
    }

    clip_planes_pop();
}

/* --- 0x800C7378: forward to route_task_release --- */

/*
 * route_task_release_forward: forward to route_task_release.
 *
 * Game: a table entry that only releases its task.
 * In: the task record (state byte +0x19: 0 and 0xFE start, 0xFF end; its object at +0x24).
 * Out: none.
 * Side effects: releases the task.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void route_task_release_forward(void *task) {
    route_task_release(task);
}

/* --- 0x800C7398: a map-cell scenery object that follows the player across cells, scrolled and lit --- */

#define MOTION(route) ((Motion *)HOST((route)->motion))

#define SETUP(route) ((Record *)HOST(MOTION(route)->setup))

#define FRAMES(route) ((Record *)HOST(MOTION(route)->frames))

/*
 * Departure from the decomp: the task's slot 0 is at host +0x28, as the
 * host header (task.h) has it. The object (a 0x270-byte actor payload) keeps its retail
 * layout, so its model (+0xE4), motion (+0xE8), texture list (+0x100), field record
 * (+0x1C8) and status (+0x260, the map-cell payload's +0x1C word, map_cell_spawn_batch) slots
 * hold guest addresses (guest.h), read through HOST(). The record's +0x1C chunk list is
 * a guest address too; its entries are guest addresses, copied into the object's +0xEC
 * as they are.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Each frame finds the player's cell (map_cell_offset_classify) with the field fog set. State 0,
 * unless the cell has stopped (status 1), registers the texture list, sets the motion
 * defaults and moves the object into the cell's frame. State 1 keeps it at its saved
 * place relative to the player's cell, scrolls its model (texcoord_translate_tree) and draws it
 * unlit with chunk 0 (route_object_draw_plain_wrapped), or chunk 1 through its motion (route_object_draw_with_textures); a
 * stopped cell ends it, releasing the list and the task (route_task_release).
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

void map_cell_scenery_task(MapCellSceneryTaskTask *task)
{
    MapCellSceneryTaskRoute *route = task->route;
    Grid grid;
    float x, z;

    grid.x = route->column;
    grid.y = 0;
    grid.z = route->row;
    x = (2400.0f * -(float)grid.x + 8400.0f) - 1200.0f;
    z = (2400.0f * -(float)grid.z + 7200.0f) - 1200.0f;

    if (player_actor) {
        map_cell_offset_classify(&player_actor->position, &grid);
    } else {
        return;
    }

    clip_planes_push();
    fog_near = view_near;
    fog_far = -1200.0f;
    view_set_near_far(view_near, -1200.0f);
    switch (task->state) {
    case 0:
    case 0xFE:
        if (*(int *)HOST(route->status) != 1) {
            if (route->resource) {
                route->acquired = 1;
                texture_cache_register_list(HOST(route->resource));
            } else
                route->acquired = 0;
            route->speed = -1100.0f;
            route->weight = -1200.0f;
            route->flags8 = 0;
            route->flags8 = 1;
            route->flags2C = 0;
            route->flags2C = 1;
            route->flags176 = 0;
            route->position.x -= x;
            route->position.z -= z;
            route->saved.x = route->position.x;
            route->saved.y = route->position.y;
            route->saved.z = route->position.z;
            task->state = 1;
        } else {
            task->state = 0xFF;
        }
        break;
    case 1:
        route->flags176 |= 0x2000;
        if (*(int *)HOST(route->status) != 1) {
            float dx = (8400.0f +
                        (-(2400.0f * (float)(int)((8400.0f - player_actor->position.x) /
                                                  2400.0f)) -
                         1200.0f));
            float dz = (7200.0f +
                        (-(2400.0f * (float)(int)((7200.0f - player_actor->position.z) /
                                                  2400.0f)) -
                         1200.0f));

            route->position.x = route->saved.x + dx - 2400.0f * (float)grid.x;
            route->position.y = route->saved.y;
            route->position.z = route->saved.z + dz - 2400.0f * (float)grid.z;
            scene_light_save_set();
            scene_light_set_first_ambient(lbl_8034915C, lbl_8034915C, lbl_8034915C);
            texcoord_translate_tree(HOST(route->renderObject), 3, 0, 0);
            route->frame =
                FRAMES(route)->count > 0 ? FRAMES(route)->values[0] : 0;
            if (!route->alternate)
                route_object_draw_plain_wrapped(route);
            else {
                route->frame = FRAMES(route)->count > 1
                                   ? FRAMES(route)->values[1]
                                   : 0;
                route_object_draw_with_textures(route);
            }
            scene_light_restore_set();
            break;
        }
        task->state = 0xFF;
        /* Finish immediately when the status changes during active tracking. */
    case 0xFF:
        if (route->resource && (int)route->acquired == 1)
            texture_cache_release_list(HOST(route->resource), 0);
        route_task_release(task);
        break;
    }
    clip_planes_pop();
}

/* --- 0x800C7744: task of an object placed relative to a world map cell --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * map_cell_relative_object_task: task of an object placed relative to a world map cell.
 *
 * Game: keeps the object at its saved offset within its cell as the cells shift around the player;
 *   ends when its status byte becomes 1.
 * In: the task record (state byte +0x19: 0 and 0xFE start, 0xFF end; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; draws; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void map_cell_relative_object_task(MapCellRelativeObjectTaskTask *task)
{
    MapCellRelativeObjectTaskRoute *route = task->route;
    Grid grid;
    float x, z;

    grid.x = route->column;
    grid.y = 0;
    grid.z = route->row;
    x = (2400.0f * -(float)grid.x + 8400.0f) - 1200.0f;
    z = (2400.0f * -(float)grid.z + 7200.0f) - 1200.0f;

    if (player_actor) {
        map_cell_offset_classify(&player_actor->position, &grid);
    } else {
        return;
    }

    switch (task->state) {
    case 0:
    case 0xFE:
        if (*((int *)skies_host_address(route->status)) != 1) {
            route->position.x -= x;
            route->position.z -= z;
            route->saved.x = route->position.x;
            route->saved.y = route->position.y;
            route->saved.z = route->position.z;
            task->state = 1;
        } else {
            task->state = 0xFF;
        }
        break;
    case 1:
        if (*((int *)skies_host_address(route->status)) != 1) {
            float dx = (8400.0f + (-(2400.0f * (float)(int)(
                (8400.0f - player_actor->position.x) / 2400.0f)) - 1200.0f));
            float dz = (7200.0f + (-(2400.0f * (float)(int)(
                (7200.0f - player_actor->position.z) / 2400.0f)) - 1200.0f));

            route->position.x = route->saved.x + dx - 2400.0f * (float)grid.x;
            route->position.y = route->saved.y;
            route->position.z = route->saved.z + dz - 2400.0f * (float)grid.z;
            break;
        }
        task->state = 0xFF;
        /* Finish immediately when the status changes during active tracking. */
    case 0xFF:
        route_task_release(task);
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800C79C4: a map-cell object that follows the player across cells, delayed by its record --- */

/*
 * Departure from the decomp: the task's slot 0 is at host +0x28, as the host
 * header (task.h) has it. The object (a 0x270-byte actor payload) keeps its retail
 * layout, so its motion (+0xE8), texture list (+0x100), field record (+0x1C8) and status
 * (+0x260, the map-cell payload's +0x1C word, map_cell_spawn_batch) slots hold guest addresses
 * (guest.h), read through HOST(). The record's +0x10 parameter list and +0x1C chunk list
 * are guest addresses too; the chunk entries are guest addresses, copied into the
 * object's +0xEC as they are.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Each frame finds the player's cell (map_cell_offset_classify) with the field fog set. State 0,
 * unless the cell has stopped (status 1), registers the texture list, sets the motion
 * defaults, the start delay (parameter word 3, as a negative priority) and the draw
 * flags (parameter flag 0x10), and moves the object into the cell's frame. State 1
 * keeps it at its saved place relative to the player's cell and draws it with chunk 0
 * (route_object_draw_plain_wrapped), or chunk 1 through its motion (route_object_draw_with_textures); a stopped cell ends it,
 * releasing the list and the task (route_task_release). This is field_route_handler while
 * map_cell_spawn_batch spawns a cell's objects.
 *
 * Port (--real-clouds): Valua's black sky is twelve of these objects (valua_sky_sheet), nothing but a flat dark
 * sheet at +149 and another at -149, which join into one roof and floor over x -2710 to 2390, z 3660 to 7200.
 * They are drawn without writing depth while clouds are (skies_sky_sheet), so that the clouds go over them and
 * only their darkness is left, in the colour the clouds take from the sky.
 * Port (--weather): they are left out while the weather's own lasting storm stands there (skies_weather_valua):
 * near by they still showed as slabs with straight edges (hidden and shown again, Mac, 2026-12-26, 0371ed92).
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

extern int skies_weather_valua(void); /* src/features/worldmap/weather.cpp */
extern int skies_real_clouds_over_sheets(void); /* src/features/graphics/real_clouds.cpp */

/* Port: whether an object of the world map is one of Valua's dark sheets (map_cell_follower_delayed, above).
 * 1010, 1011, 1013 and 1014 are not. The far land (src/features/worldmap/far_land.c) asks too. */
int valua_sky_sheet(int type)
{
    return type == 1009 || type == 1012 || type == 1015 || type == 1016 || type == 1018 || type == 1019 ||
           (type >= 1021 && type <= 1026);
}

void map_cell_follower_delayed(MapCellFollowerDelayedTask *task)
{
    MapCellFollowerDelayedRoute *route = task->route;
    Grid grid;
    float x, z;

    grid.x = route->column;
    grid.y = 0;
    grid.z = route->row;
    x = (2400.0f * -(float)grid.x + 8400.0f) - 1200.0f;
    z = (2400.0f * -(float)grid.z + 7200.0f) - 1200.0f;

    if (player_actor) {
        map_cell_offset_classify(&player_actor->position, &grid);
    } else {
        return;
    }

    clip_planes_push();
    fog_near = view_near;
    fog_far = -1200.0f;
    view_set_near_far(view_near, -1200.0f);
    switch (task->state) {
    case 0:
    case 0xFE:
        if (*(int *)HOST(route->status) != 1) {
            int delay;
            if (route->resource) {
                route->acquired = 1;
                texture_cache_register_list(HOST(route->resource));
            } else
                route->acquired = 0;
            route->speed = -1100.0f;
            route->weight = -1200.0f;
            route->flags8 = 0;
            route->flags8 = 1;
            route->flags2C = 0;
            route->flags2C = 1;
            route->position.x -= x;
            route->position.z -= z;
            route->saved.x = route->position.x;
            route->saved.y = route->position.y;
            route->saved.z = route->position.z;
            delay =
                SETUP(route)->count > 3 ? SETUP(route)->values[3] : 0;
            if (delay > 0)
                task->timer = (float)-delay;
            if (SETUP(route)->flags & 0x10)
                route->flags176 &= ~0x1000;
            else
                route->flags176 |= 0x1000;
            route->flags176 |= 0x2000;
            task->state = 1;
        } else {
            task->state = 0xFF;
            task->timer = 0.0f;
        }
        break;
    case 1:
        if (*(int *)HOST(route->status) != 1) {
            float dx = (8400.0f +
                        (-(2400.0f * (float)(int)((8400.0f - player_actor->position.x) /
                                                  2400.0f)) -
                         1200.0f));
            float dz = (7200.0f +
                        (-(2400.0f * (float)(int)((7200.0f - player_actor->position.z) /
                                                  2400.0f)) -
                         1200.0f));

            route->position.x = route->saved.x + dx - 2400.0f * (float)grid.x;
            route->position.y = route->saved.y;
            route->position.z = route->saved.z + dz - 2400.0f * (float)grid.z;
            route->frame =
                FRAMES(route)->count > 0 ? FRAMES(route)->values[0] : 0;
            if (valua_sky_sheet(route->type_17A) && skies_weather_valua()) {
                break; /* skies: the weather makes this sky */
            }
            skies_sky_sheet = valua_sky_sheet(route->type_17A) && skies_real_clouds_over_sheets(); /* port */
            deferred_set_alpha_threshold(0xC0);
            if (!route->alternate)
                route_object_draw_plain_wrapped(route);
            else {
                route->frame = FRAMES(route)->count > 1
                                   ? FRAMES(route)->values[1]
                                   : 0;
                route_object_draw_with_textures(route);
            }
            deferred_reset_alpha_threshold();
            skies_sky_sheet = 0;
            break;
        }
        task->state = 0xFF;
        task->timer = 0.0f;
        /* Finish immediately when the status changes during active tracking. */
    case 0xFF:
        if (route->resource && (int)route->acquired == 1)
            texture_cache_release_list(HOST(route->resource), 0);
        route_task_release(task);
        break;
    }
    clip_planes_pop();
}

/* --- 0x800C7DD4: returns 1 while board tile resources are pending --- */

/* Returns 1 while board tile resources are pending: tile grid mode
 * (world_cell_preload_active == 1) or a positive pending base-model count. */
s32 board_tiles_pending(void) {
    if (world_cell_preload_active == 1 || world_base_files_pending > 0) {
        return 1;
    }
    return 0;
}

/* --- 0x800C7DFC: whether the world map's cell files have loaded --- */

/*
 * world_cell_files_ready: whether the world map's cell files have loaded.
 *
 * Game: checks the pending base files and, on the world map, the 6 by 7 cell files; when a set is
 *   complete collects its results.
 * In: none.
 * Out: 1 when everything asked for is loaded.
 * Side effects: takes the read results.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 world_cell_files_ready(void)
{
    s32 ready;
    s32 col;
    s32 row;
    s32 i;

    ready = 1;

    if (world_base_files_pending != 0) {
        for (i = 0; i < world_base_files_pending; i++) {
            if (file_request_is_complete(world_base_file_data[i]) == 0) {
                ready = 0;
            }
        }
        if (ready == 1) {
            for (i = 0; i < world_base_files_pending; i++) {
                world_base_file_data[i] = field_data_take_result(world_base_file_data[i]);
            }
            world_base_files_pending = 0;
        }
    }

    if (world_cell_preload_active == 1 && world_cell_files_loaded != 1) {
        for (row = 0; row < 6; row++) {
            for (col = 0; col < 7; col++) {
                if (world_cell_file_requests[row][col] != 0) {
                    /* Retail re-tests the handle: cmplwi r3,0; beq; beq (0x800C7EC4-0x800C7EC8). */
                    if (world_cell_file_requests[row][col] != 0 && file_request_is_complete(world_cell_file_requests[row][col]) == 0) {
                        ready = 0;
                    }
                }
            }
        }
        if (ready == 1) {
            for (row = 0; row < 6; row++) {
                for (col = 0; col < 7; col++) {
                    if (world_cell_file_requests[row][col] != 0) {
                        world_cell_file_requests[row][col] = file_request_take_result(world_cell_file_requests[row][col]);
                    }
                }
            }
            world_cell_files_loaded = 1;
        }
    }
    return ready;
}

/* --- 0x800C7F64: ask for the world map's base and cell files --- */

/* Grid step state passed to map_cell_offset_classify (same layout as map_cell_loader_task's). */

/* Name-variant rule: a two-character key compared at name + 4, and the
 * index of the byte in script_byte_variables that selects the variant letter. */

/* Rewrites the variant letter (name[6]) from the first rule whose key
 * matches the two characters at name + 4. */
static inline void select_variant(char *name)
{
    s32 rule;
    const char *key;
    WorldCellFilesRequestRule *entry;

    key = name + 4;
    for (rule = 0, entry = world_cell_variant_rules; entry->key_00; entry++, rule++) {
        if (fn_8025EF48(key, entry->key_00, 2) == 0) {
            name[6] = script_byte_variables[world_cell_variant_rules[rule].flag_04] + 'a';
            break;
        }
    }
}

/*
 * world_cell_files_request: ask for the world map's base and cell files.
 *
 * Game: on the world map (stage 99) requests the base file and, when arriving at a saved or
 *   scripted position, the files of the cells near it (map_cell_offset_classify is not 'N'), each
 *   named by row, column and a variant letter from the save.
 * In: none.
 * Out: none.
 * Side effects: queues reads.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void world_cell_files_request(void)
{
    char first_path[64];
    char tile_path[64];
    WorldCellFilesRequestStep step;
    s32 column;
    s32 row;
    void *origin;

    world_base_files_pending = 0;
    if (player_footprint_points == 1 && party_route[1] == 99) {
        fn_8025CB24(first_path, map_cell_loader_format, field_directory, world_cell_path_suffix);
        world_base_file_data[0] = field_data_request(first_path, 0x7FFF);
        world_base_files_pending++;
    }

    if (player_footprint_points == 1 && party_route[1] == 99 &&
        ((field_after_battle == 1 && saved_pose_valid[1] == 1) || world_map_warp_pending == 1)) {
        world_cell_preload_active = 1;
        world_cell_files_loaded = 0;
        if (field_after_battle == 1 && saved_pose_valid[1] == 1) {
            origin = saved_pose_coords + 12;
        } else {
            origin = world_map_warp_position;
        }
        for (row = 0; row < 6; row++) {
            for (column = 0; column < 7; column++) {
                char *name = world_cell_file_names[row][column];

                fn_8025CB24(name, map_cell_grid_format, 5 - row, column);
                select_variant(name);
                step.x_00 = column;
                step.y_04 = 0;
                step.z_08 = row;
                if (((s8 (*)(void *, WorldCellFilesRequestStep *))map_cell_offset_classify)(origin, &step) != 'N') {
                    fn_8025CB24(tile_path, map_cell_loader_format, field_directory, name);
                    world_cell_file_requests[row][column] = file_request_queue_read_with_callback(tile_path, board_tile_load_callback, 0);
                } else {
                    world_cell_file_requests[row][column] = 0;
                }
            }
        }
    } else {
        world_cell_preload_active = 0;
    }
}

/* --- 0x800C81BC: board tile load callback --- */

/*
 * Departure from the decomp: the request
 * result has the file request queue's host layout (request_queue.h), whose buffer
 * follows the pointer-sized path word instead of retail's +0x04.
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/request_queue.h).
 *
 * Registers the loaded tile model's textures and relocates it (model_load_register_textures) and
 * stores the result back into the request result.
 */

/* Board tile load callback (world_cell_files_request via file_request_queue_read_with_callback): replaces the
 * loaded resource with its relocated form from model_load_register_textures. */
void board_tile_load_callback(void *unused, RequestResult *object) {
    void **slot = &object->buffer_04;
    *slot = model_load_register_textures(*slot);
}

/* --- 0x800C81F0: map-cell loader task --- */

#define RESOURCE(payload) ((MapCellLoaderTaskResource *)HOST((payload)->resource_10))

/*
 * Departure from the decomp: the cell's
 * task array holds tasks with the host header (task.h), so it is allocated at the
 * host stride SKIES_CELL_TASK_SIZE instead of retail's 0x2C0. The map-cell loader's
 * payload (0x24 bytes, allocated by map_cell_grid_task with arena_allocate_counted_flagged_list0(1, 0x24) and read
 * at retail offsets by map_cell_spawn_batch and map_cell_run_objects) keeps its retail layout, so its
 * cell file (+0x10), load task (+0x14) and task array (+0x18) words hold guest
 * addresses (guest.h); host pointers would make it 0x30 bytes, past its allocation.
 * The loader's private tables are the shared retail objects (decision 0008),
 * declared extern; the matching-only accessors are dropped. The task's slot 0 is at
 * host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Marks the cell's status byte. While a player exists and loading is on: starts the
 * cell when the player is near (from the preloaded table or a background load,
 * model_load_start_background), allocates the cell's object tasks and spawns them in batches
 * (map_cell_spawn_batch), registers the file (field_data_register_mode1), runs the objects each frame
 * (map_cell_run_objects) and, once the player has left, stops them and releases the cell
 * (state 7). State 0xFF cancels a load, stops the objects, frees everything and sets
 * the kill flag.
 */

/* The map-cell loader's private tables (6 rows x 7 columns), held together
 * in one section base by retail (translation-unit-local objects): the loaded
 * resource per cell, the cell's file name and the per-cell status character. */

/*
 * map_cell_loader_task: the map-cell loader task.
 *
 * Game: streams the field map's cells: starts a cell's objects when the player comes near and
 *   releases them once the player has left.
 * In: task (payload: cell file +0x10, load task +0x14, task array +0x18, retail layout); the
 *   player; the loader's tables.
 * Out: nothing.
 * Side effects: allocates the cell's object tasks (host stride, retail 0x2C0 each), spawns them
 *   in batches (map_cell_spawn_batch), registers the file (field_data_register_mode1), runs the objects (map_cell_run_objects),
 *   and releases the cell (state 7); state 0xFF cancels a load, frees everything and sets the
 *   kill flag. With --map-objects (decision 0026), a cell file it loads goes to
 *   skies_map_objects_publish before its objects spawn, and skies_map_objects_release frees an
 *   edited list's block with the file.
 * Confirmed: read from code; docs/game/tasks-and-actors.md "Actors" (the cells' 0x2C0-byte
 *   actor tasks).
 */
void map_cell_loader_task(MapCellLoaderTaskTask *task)
{
    MapCellLoaderTaskPayload *payload;
    s8 result;
    u8 flag;
    WorldCellFilesRequestStep position;
    char name[0x4C];

    if ((*(u8 * *)&player_actor) == 0) {
        return;
    }
    payload = task->payload_24;
    if (player_ship_placed == 0) {
        world_cell_load_status[task->payload_24->z_0C][task->payload_24->x_04] = 1;
        return;
    }
    position.x_00 = task->payload_24->x_04;
    position.y_04 = task->payload_24->y_08;
    position.z_08 = task->payload_24->z_0C;
    result = ((s8 (*)(void *, WorldCellFilesRequestStep *))map_cell_offset_classify)((*(u8 * *)&player_actor) + 0x38, &position);

    switch (task->state_19) {
    case 0:
    case 0xFE:
        flag = '1';
        if (world_cell_preload_active == 1) {
            if (((MapCellLoaderTaskResource * (*)[7])&world_cell_file_requests)[payload->z_0C][payload->x_04] != 0) {
                payload->resource_10 = GUEST(((MapCellLoaderTaskResource * (*)[7])&world_cell_file_requests)[payload->z_0C][payload->x_04]);
                skies_islands_cell_loaded(RESOURCE(payload)); /* skies: mods' islands hang from its landings */
                payload->word_20 = 0;
                payload->tasks_18 = GUEST(arena_allocate_counted_flagged_list0(RESOURCE(payload)->count_00, SKIES_CELL_TASK_SIZE));
                payload->stopping_1C = 0;
                task->state_19 = 1;
            } else {
                payload->stopping_1C = 1;
                payload->previous_00 = task->state_19;
                task->state_19 = 2;
                break;
            }
        } else {
            if (result != 'N') {
                fn_8025CB24(name, map_cell_loader_format, field_directory,
                            world_cell_file_names[payload->z_0C][payload->x_04]);
                payload->resource_10 = GUEST(model_load_with_textures(name));
                skies_map_objects_publish(RESOURCE(payload)); /* skies: --map-objects, before the spawns */
                skies_islands_cell_loaded(RESOURCE(payload)); /* skies: mods' islands hang from its landings */
                payload->word_20 = 0;
                payload->tasks_18 = GUEST(arena_allocate_counted_flagged_list0(RESOURCE(payload)->count_00, SKIES_CELL_TASK_SIZE));
                payload->stopping_1C = 0;
                task->state_19 = 1;
            } else {
                payload->stopping_1C = 1;
                payload->previous_00 = task->state_19;
                task->state_19 = 2;
                break;
            }
        }
    case 1:
        flag = '1';
        if (map_cell_spawn_batch(task, 0x1000) == 1) {
            field_data_register_mode1(0x7FFF, RESOURCE(payload),
                        world_cell_file_names[payload->z_0C][payload->x_04]);
            payload->previous_00 = task->state_19;
            task->state_19 = 6;
        }
        break;
    case 2:
        flag = '0';
        if (result == 'N') {
            break;
        }
        payload->previous_00 = task->state_19;
        task->state_19 = 3;
    case 3:
        flag = '1';
        if (model_load_background_flag() != 0) {
            break;
        }
        fn_8025CB24(name, map_cell_loader_format, field_directory,
                    world_cell_file_names[payload->z_0C][payload->x_04]);
        payload->handle_14 = GUEST(model_load_start_background(task, name));
        payload->resource_10 = 0;
        payload->previous_00 = task->state_19;
        task->state_19 = 4;
    case 4:
        flag = '1';
        if (model_load_background_status(HOST(payload->handle_14)) == 1) {
            payload->resource_10 = GUEST(model_load_take_background(HOST(payload->handle_14)));
            skies_map_objects_publish(RESOURCE(payload)); /* skies: --map-objects, before the spawns */
            skies_islands_cell_loaded(RESOURCE(payload)); /* skies: mods' islands hang from its landings */
            payload->handle_14 = 0;
            payload->stopping_1C = 0;
            payload->word_20 = 0;
            payload->tasks_18 = GUEST(arena_allocate_counted_flagged_list0(RESOURCE(payload)->count_00, SKIES_CELL_TASK_SIZE));
            payload->previous_00 = task->state_19;
            task->state_19 = 5;
        }
        break;
    case 5:
        flag = '1';
        if (model_load_background_flag() != 0) {
            break;
        }
        if (map_cell_spawn_batch(task, 1) == 1) {
            field_data_register_mode1(0x7FFF, RESOURCE(payload),
                        world_cell_file_names[payload->z_0C][payload->x_04]);
            payload->previous_00 = task->state_19;
            task->state_19 = 6;
        }
        break;
    case 6:
        flag = '0';
        if (result == 'N') {
            payload->stopping_1C = 1;
            payload->previous_00 = task->state_19;
            task->state_19 = 7;
            while (map_cell_run_objects(payload, 0) != 0) {
            }
        } else {
            map_cell_run_objects(payload, 1);
        }
        break;
    case 7:
        flag = '1';
        if (payload->resource_10 != 0) {
            field_data_drop_node(RESOURCE(payload));
        }
        world_cell_object_count -= RESOURCE(payload)->count_00;
        arena_free_list0_clone(HOST(payload->tasks_18));
        payload->tasks_18 = 0;
        texture_cache_release_archive(RESOURCE(payload), 0);
        arena_free_list0_clone(RESOURCE(payload));
        skies_map_objects_release(RESOURCE(payload)); /* skies: --map-objects, the edited records' block */
        payload->resource_10 = 0;
        payload->previous_00 = task->state_19;
        task->state_19 = 2;
        break;
    case 0xFF:
        flag = '1';
        if (payload->handle_14 != 0) {
            model_load_cancel_background(HOST(payload->handle_14));
        }
        if (payload->resource_10 != 0) {
            field_data_drop_node_twin(RESOURCE(payload));
        }
        if (payload->tasks_18 != 0) {
            payload->stopping_1C = 1;
            map_cell_run_objects(payload, 0);
            arena_free_list0_clone(HOST(payload->tasks_18));
        }
        if (payload->resource_10 != 0) {
            texture_cache_release_archive(RESOURCE(payload), 0);
            arena_free_list0_clone(RESOURCE(payload));
            skies_map_objects_release(RESOURCE(payload)); /* skies: --map-objects, the edited records' block */
        }
        task->flags_18 |= 0x40;
        break;
    }
    world_cell_load_status[task->payload_24->z_0C][task->payload_24->x_04] = flag;
}

/* --- 0x800C86EC: run a map cell's object tasks --- */

/*
 * Departure from the decomp: the tasks
 * have the host header (task.h), so the array is stepped at the host stride
 * SKIES_CELL_TASK_SIZE (map_cell_loader_task allocates it so) and the flags and priority are
 * read at their retail +0x18/+0x20, where the decomp's `u8 pad_04[0x14]` after the
 * 8-byte callback put them at +0x1C/+0x24. The map-cell payload keeps its retail
 * layout (map_cell_loader_task), so its cell file (+0x10) and task array (+0x18) words are
 * guest addresses (guest.h), read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header).
 *
 * Calls each live task (callback set, kill flag clear), or with `expire_negative`
 * queues those with a negative priority (task_queue_by_priority); returns 1 when any task is
 * still alive.
 */

s32 map_cell_run_objects(MapCellRunObjectsState* state, s32 expire_negative) {
    MapCellRunObjectsTask* task;
    u32 index;
    s32 active;

    active = 0;
    index = 0;
    task = (MapCellRunObjectsTask*)HOST(state->tasks_18);
    while (index < ((MapCellRunObjectsCount*)HOST(state->count_10))->count_00) {
        if (task->header.callback != 0 && (task->header.flags & 0x40) == 0) {
            if (expire_negative != 0 && task->header.priority < 0.0f) {
                task_queue_by_priority(task);
            } else {
                ((MapCellRunObjectsCallback)task->header.callback)(task);
            }

            if ((task->header.flags & 0x40) == 0) {
                active = 1;
            }
        }

        task = (MapCellRunObjectsTask*)((u8*)task + SKIES_CELL_TASK_SIZE);
        index++;
    }

    return active;
}

/* --- 0x800C879C: spawn a batch of a map cell's objects --- */

#define COUNT(mode) ((MapCellRunObjectsCount *)HOST((mode)->count_10))

/*
 * Departure from the decomp: the cell's tasks have the host header (task.h), so the array is stepped at the
 * host stride SKIES_CELL_TASK_SIZE (map_cell_loader_task allocates it so) and each task's
 * 0x270-byte actor payload starts at SKIES_TASK_PAYLOAD (host +0x80), not +0x40. The
 * map-cell payload keeps its retail layout (map_cell_loader_task), so its cell file (+0x10)
 * and task array (+0x18) words are guest addresses (guest.h). The actor keeps its
 * retail layout: its +0x25C and +0x260 slots receive the guest addresses of the cell
 * file and of the payload's +0x1C word, where the decomp truncated the file pointer
 * to a u32 and stored an 8-byte pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Sets up to `selector` tasks from the payload's cursor (+0x20): binds the payload,
 * applies the route-motion defaults (route_motion_record_init), spawns the record's object
 * (route_script_spawn_into, with field_route_handler set to map_cell_follower_delayed while it runs and to field_route_default_handler
 * after), places it at the cell, and stores the cell and stop word in it. Returns 1
 * when the cell's records are exhausted, else 0.
 */

s32 map_cell_spawn_batch(MapCellSpawnBatchManager *manager, u32 selector) {
    u32 index;
    MapCellSpawnBatchMode *mode;
    MapCellSpawnBatchTask *task;
    void *table;
    s32 value_04;
    s32 value_0C;
    void (*callback_0)(void *object);
    void (*callback_1)(void *object);
    f32 first;

    callback_0 = map_cell_follower_delayed;
    callback_1 = field_route_default_handler;
    mode = manager->mode_24;
    index = mode->next_20;
    task = (MapCellSpawnBatchTask *)((u8 *)HOST(mode->tasks_18) + index * SKIES_CELL_TASK_SIZE);
    mode->next_20 = index + selector;
    while (index < COUNT(mode)->count_00 && index < mode->next_20) {
        task->route_24 = (RouteInitObject *)SKIES_TASK_PAYLOAD(task);
        route_motion_record_init(task->route_24);
        table = COUNT(mode);
        value_0C = mode->value_0C;
        value_04 = mode->value_04;
        field_route_handler = callback_0;
        route_script_spawn_into(task, index, table);
        first = (f32)value_04;
        field_route_handler = callback_1;
        task->route_24->value_104 = first;
        task->route_24->value_10C = (f32)value_0C;
        task->route_24->value_16A = (u8)mode->value_04;
        task->route_24->value_16B = (u8)mode->value_0C;
        task->route_24->value_25C = mode->count_10;
        task->route_24->value_260 = GUEST(&mode->pad_1C);
        world_cell_object_count++;
        index++;
        task = (MapCellSpawnBatchTask *)((u8 *)task + SKIES_CELL_TASK_SIZE);
    }

    if (index >= COUNT(mode)->count_00) {
        goto finish;
    }
    goto incomplete;

finish:
    return 1;
incomplete:
    return 0;
}

/* --- 0x800C88E4: clear the last row of the map-cell task table --- */

/*
 * Departure from the decomp: map_cell_tasks is a table of host task pointers (config/retail_data.json
 * lays it out at host size); the decomp declares it `s32[42]`, so the stores would
 * clear the wrong halves. It is declared as pointers here.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Clears entries 40 and 41.
 */

void map_cell_clear_last_row(void)
{
    map_cell_tasks[0] = 0;
    map_cell_tasks[1] = 0;
    map_cell_tasks[2] = 0;
    map_cell_tasks[3] = 0;
    map_cell_tasks[4] = 0;
    map_cell_tasks[5] = 0;
    map_cell_tasks[6] = 0;
    map_cell_tasks[7] = 0;
    map_cell_tasks[8] = 0;
    map_cell_tasks[9] = 0;
    map_cell_tasks[10] = 0;
    map_cell_tasks[11] = 0;
    map_cell_tasks[12] = 0;
    map_cell_tasks[13] = 0;
    map_cell_tasks[14] = 0;
    map_cell_tasks[15] = 0;
    map_cell_tasks[16] = 0;
    map_cell_tasks[17] = 0;
    map_cell_tasks[18] = 0;
    map_cell_tasks[19] = 0;
    map_cell_tasks[20] = 0;
    map_cell_tasks[21] = 0;
    map_cell_tasks[22] = 0;
    map_cell_tasks[23] = 0;
    map_cell_tasks[24] = 0;
    map_cell_tasks[25] = 0;
    map_cell_tasks[26] = 0;
    map_cell_tasks[27] = 0;
    map_cell_tasks[28] = 0;
    map_cell_tasks[29] = 0;
    map_cell_tasks[30] = 0;
    map_cell_tasks[31] = 0;
    map_cell_tasks[32] = 0;
    map_cell_tasks[33] = 0;
    map_cell_tasks[34] = 0;
    map_cell_tasks[35] = 0;
    map_cell_tasks[36] = 0;
    map_cell_tasks[37] = 0;
    map_cell_tasks[38] = 0;
    map_cell_tasks[39] = 0;
    map_cell_tasks[40] = 0;
    map_cell_tasks[41] = 0;
}

/* --- 0x800C8998: task that runs the 6 by 7 grid of world map cells --- */

/* The map-cell loader's private tables (6 rows x 7 columns), held together in
 * one section base by retail (translation-unit-local objects). This function
 * builds the file names, spawns the loader tasks and checks the status bytes. */

/* Matching-only emission-order aids: the retail unit lays the tables out in
 * this order because earlier functions of the unit touch them first; the
 * selector drops these helpers' text. */
MapCellLoaderTaskResource *(*map_cell_grid_task_resources(void))[7]
{
    return ((MapCellLoaderTaskResource * (*)[7])&world_cell_file_requests);
}

char (*map_cell_grid_task_names(void))[7][0x10]
{
    return world_cell_file_names;
}

char (*map_cell_grid_task_status(void))[7]
{
    return ((char (*)[7])&world_cell_load_status);
}

/*
 * map_cell_grid_task: task that runs the 6 by 7 grid of world map cells.
 *
 * Game: names every cell, spawns a map_cell_loader_task for each and sets the fade layer; once no
 *   cell reports loading sets option bit 0x10000.
 * In: the task record (state byte +0x19: 0 and 0xFE start, 0xFF end; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; draws; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void map_cell_grid_task(MapCellGridTaskTask *task)
{
    s32 column;
    s32 row;
    s32 k;
    s32 clear;
    MapCellGridTaskTask *child;

    switch (task->state_19) {
    case 0:
        skies_islands_begin(task); /* skies: mods' islands, whose tasks run after the cells' */
        for (row = 0; row < 6; row++) {
            for (column = 0; column < 7; column++) {
                fn_8025CB24(world_cell_file_names[row][column], map_cell_grid_format, 5 - row, column);
                for (k = 0; ((MapCellGridTaskEntry *)&world_cell_variant_rules)[k].name_00 != 0; k++) {
                    if (fn_8025EF48(world_cell_file_names[row][column] + 4, ((MapCellGridTaskEntry *)&world_cell_variant_rules)[k].name_00, 2) == 0) {
                        world_cell_file_names[row][column][6] = script_byte_variables[((MapCellGridTaskEntry *)&world_cell_variant_rules)[k].index_04] + 'a';
                        break;
                    }
                }
                child = task_create_after_parent(task, map_cell_loader_task);
                ((MapCellGridTaskTask * (*)[7])&map_cell_tasks)[row][column] = child;
                if (child == 0) {
                    debug_print_compiled_out(map_cell_grid_message);
                }
                child->payload_24 = arena_allocate_counted_flagged_list0(1, 0x24);
                child->payload_24->x_04 = column;
                child->payload_24->y_08 = 0;
                child->payload_24->z_0C = row;
            }
        }
        world_cell_object_count = 0;
        world_cell_fade_range[0] = 0.0f;
        world_cell_fade_range[1] = -2000.0f;
        route_object_fade_set_colour(-1);
        route_object_fade_set_floats(world_cell_fade_range[0], world_cell_fade_range[1]);
        route_object_fade_set_mode(1);
        route_object_fade_set_active(1);
        task->state_19 = 2;
        break;
    case 2:
        clear = 1;
        for (row = 0; row < 6; row++) {
            for (column = 0; column < 7; column++) {
                if (((char (*)[7])&world_cell_load_status)[row][column] == '1') {
                    clear = 0;
                }
            }
        }
        if (clear == 1 && skies_islands_ready()) { /* skies: and the mods' islands beside the ship */
            event_flag_bits.flags_88 |= 0x10000;
        }
        break;
    case 0xFE:
        break;
    case 0xFF:
        skies_islands_end(); /* skies: mods' islands */
        for (row = 0; row < 6; row++) {
            for (column = 0; column < 7; column++) {
                task_release(((MapCellGridTaskTask * (*)[7])&map_cell_tasks)[row][column]);
            }
        }
        route_task_release(task);
        break;
    }
}

/* --- 0x800C8C54: where a cell lies relative to a position --- */

/*
 * map_cell_offset_classify: where a cell lies relative to a position.
 *
 * Game: turns the cell into its wrapped offset from the position's cell (the grid wraps at 6
 *   columns and 5 rows either way) and answers 'C' for the same cell, 'A' for a neighbour and 'N'
 *   for the rest.
 * In: position, the cell (rewritten as the offset).
 * Out: 'C', 'A' or 'N'.
 * Side effects: writes the cell.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 map_cell_offset_classify(MapCellOffsetClassifyPosition *position, MapCellOffsetClassifyState *state)
{
    s32 x;
    s32 z;
    f32 absolute;

    x = state->x_00 - (s32)((8400.0f - position->x_00) / 2400.0f);
    z = (s32)((7200.0f - position->z_08) / 2400.0f);
    state->x_00 = x;

    if (state->x_00 <= -6) {
        state->x_00 = 1;
    } else if (state->x_00 >= 6) {
        state->x_00 = -1;
    }

    state->z_08 -= z;
    if (state->z_08 <= -5) {
        state->z_08 = 1;
    } else if (state->z_08 >= 5) {
        state->z_08 = -1;
    }

    if (state->x_00 == 0 && state->z_08 == 0) {
        return 0x43;
    }

    absolute = __fabs((f32)state->x_00);
    if (absolute <= lbl_8034915C) {
        absolute = __fabs((f32)state->z_08);
        if (absolute <= lbl_8034915C) {
            return 0x41;
        }
    }

    return 0x4E;
}

/* --- 0x800C8D90: whether the stage is one of the open sky maps --- */

/*
 * stage_is_open_sky: whether the stage is one of the open sky maps.
 *
 * Game: stage 99 (the world map), 122a, 125a, 125b, 125d, 127a and 127b; the sky dome, the fog
 *   changer and the sound panning ask.
 * In: none.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 stage_is_open_sky(void)
{
    if ((*(RouteWarpMenuState *)&party_route).route_id_04 == 0x63 ||
        ((*(RouteWarpMenuState *)&party_route).route_id_04 == 0x7A &&
         (*(RouteWarpMenuState *)&party_route).route_letter_08 == 'a') ||
        ((*(RouteWarpMenuState *)&party_route).route_id_04 == 0x7D &&
         (*(RouteWarpMenuState *)&party_route).route_letter_08 == 'a') ||
        ((*(RouteWarpMenuState *)&party_route).route_id_04 == 0x7D &&
         (*(RouteWarpMenuState *)&party_route).route_letter_08 == 'b') ||
        ((*(RouteWarpMenuState *)&party_route).route_id_04 == 0x7D &&
         (*(RouteWarpMenuState *)&party_route).route_letter_08 == 'd') ||
        ((*(RouteWarpMenuState *)&party_route).route_id_04 == 0x7F &&
         ((*(RouteWarpMenuState *)&party_route).route_letter_08 == 'a' ||
          (*(RouteWarpMenuState *)&party_route).route_letter_08 == 'b'))) {
        return 1;
    }

    return 0;
}

/* --- 0x800C8E44: warp to the world map at a position --- */

/*
 * world_map_warp_to_position: warp to the world map at a position.
 *
 * Game: requests the world map stage and stores the position, a zero rotation and world_map_warp_pending =
 *   1.
 * In: x, y, z.
 * Out: none.
 * Side effects: writes the warp state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void world_map_warp_to_position(float x, float y, float z)
{
    warp_request_stage_unparsed(world_map_warp_to_position_stage_name);
    (*(Vec3f *)&world_map_warp_position).x = x;
    lbl_8030A2DC[0] = 0;
    (*(Vec3f *)&world_map_warp_position).y = y;
    (*(Vec3f *)&world_map_warp_position).z = z;
    lbl_8030A2DC[1] = 0;
    lbl_8030A2DC[2] = 0;
    world_map_warp_pending = 1;
}

/* --- 0x800C8EC0: load a named route --- */

#define NAME_SLOTS(task) ((GuestPtr *)((SkiesTask *)(task))->slots[0])

/*
 * Departure from the decomp: the route-manager task route_manager keeps its
 * slot 0 at host +0x28, as the host header (task.h) has it. Its name table there is the
 * 0x80-byte table route_manager_create allocates and clears as 32 u32 words: it keeps that retail
 * layout, so each entry holds the guest address (guest.h) of a heap copy of a route
 * name, read through HOST() and stored with GUEST() (as `void **` it was 0x100 host
 * bytes in a 0x80-byte block). The actor_find_by_id(0x752F) actor keeps its retail layout: its +0x1CC owner
 * (the field file header) holds a guest address, as do the header's records (+0x04)
 * and the first record's texture list (+0x20, model_data.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * For a named entry, loads the route (named_file_take_if_loaded); on success registers the textures
 * of the 0x752F actor's first record (texture_cache_register_list) and returns the index, else -1. An
 * empty entry returns the index.
 */

s32 named_route_load(s32 index)
{
    GuestPtr *slots;
    void *route;
    void *owner;
    void *holder;
    void *resource;

    slots = NAME_SLOTS(route_manager);
    route = HOST(slots[index]);
    if (route != 0) {
        if (named_file_take_if_loaded(route) == 1) {
            owner = actor_find_by_id(0x752F);
            if (owner != 0) {
                holder = HOST(*(GuestPtr *)((unsigned char *)owner + 0x1CC));
                holder = HOST(*(GuestPtr *)((unsigned char *)holder + 4));
                resource = HOST(*(GuestPtr *)((unsigned char *)holder + 0x20));
                texture_cache_register_list(resource);
            }
            return index;
        }
        return -1;
    }

    return index;
}

/* --- 0x800C8F3C: unload a named route --- */

/*
 * Departure from the decomp: the route-manager task route_manager keeps its
 * slot 0 at host +0x28, as the host header (task.h) has it. Its name table there is the
 * 0x80-byte table route_manager_create allocates and clears as 32 u32 words: it keeps that retail
 * layout, so each entry holds the guest address (guest.h) of a heap copy of a route
 * name, read through HOST() and stored with GUEST() (as `void **` it was 0x100 host
 * bytes in a 0x80-byte block). The actor_find_by_id(0x752F) actor keeps its retail layout: its +0x1CC owner
 * (the field file header) holds a guest address, as do the header's records (+0x04)
 * and the first record's texture list (+0x20, model_data.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * For a named entry: releases the 0x752F actor's first record textures (texture_cache_release_list),
 * unloads the route (field_data_unload_base_name), frees the name and clears the entry.
 */

void named_route_unload(s32 index)
{
    void *owner;
    void *holder;
    void *resource;

    if (NAME_SLOTS(route_manager)[index] != 0) {
        owner = actor_find_by_id(0x752F);
        if (owner != 0) {
            holder = HOST(*(GuestPtr *)((unsigned char *)owner + 0x1CC));
            holder = HOST(*(GuestPtr *)((unsigned char *)holder + 4));
            resource = HOST(*(GuestPtr *)((unsigned char *)holder + 0x20));
            texture_cache_release_list(resource, 0);
        }

        field_data_unload_base_name(HOST(NAME_SLOTS(route_manager)[index]));
        arena_free_list0_clone(HOST(NAME_SLOTS(route_manager)[index]));
        NAME_SLOTS(route_manager)[index] = 0;
    }
}

/* --- 0x800C8FCC: start loading a named route --- */

/*
 * Departure from the decomp: the route-manager task route_manager keeps its
 * slot 0 at host +0x28, as the host header (task.h) has it. Its name table there is the
 * 0x80-byte table route_manager_create allocates and clears as 32 u32 words: it keeps that retail
 * layout, so each entry holds the guest address (guest.h) of a heap copy of a route
 * name, read through HOST() and stored with GUEST() (as `void **` it was 0x100 host
 * bytes in a 0x80-byte block).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header).
 *
 * For an empty entry: copies the name into a new block of strlen(name) bytes (retail
 * leaves no room for the terminator), requests the route (named_file_request) and returns the
 * index; else returns -1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 named_route_start_load(const char *name, int index_wide)
{
    s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (NAME_SLOTS(route_manager)[index] == 0) {
        NAME_SLOTS(route_manager)[index] =
            GUEST(arena_allocate_tracked(strlen(name)));
        fn_8025F120(
            HOST(NAME_SLOTS(route_manager)[index]),
            name);
        named_file_request(name);
        return index;
    }

    return -1;
}

/* --- 0x800C9060: tell the route manager task to end --- */

/* Moves the route-manager task (route_manager_create) to state 2, which releases
 * all slots in route_manager_task and then ends the task. */
/*
 * route_manager_request_end: tell the route manager task to end.
 *
 * Game: sets its state to 2, where it releases every slot.
 * In: none.
 * Out: none.
 * Side effects: writes the task state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void route_manager_request_end(void) {
    route_manager[0x19] = 2;
}

/* --- 0x800C9070: create the route manager task --- */

/* Creates the route-manager task (callback route_manager_task) and its 32-entry
 * pointer slot table at +0x24, cleared to zero. No null checks. */
/*
 * route_manager_create: create the route manager task.
 *
 * Game: creates the task and its cleared 0x80-byte slot table.
 * In: none.
 * Out: none.
 * Side effects: allocates.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void route_manager_create(void) {
    int offset;

    (*(RouteManagerCreateState * *)&route_manager) = task_set_task(task_layer4, route_manager_task);
    (*(RouteManagerCreateState * *)&route_manager)->slots = arena_allocate_tracked(0x80);

    for (offset = 0; offset < 0x80; offset += 0x20) {
        *(u32 *)((*(RouteManagerCreateState * *)&route_manager)->slots + offset) = 0;
        *(u32 *)((*(RouteManagerCreateState * *)&route_manager)->slots + offset + 4) = 0;
        *(u32 *)((*(RouteManagerCreateState * *)&route_manager)->slots + offset + 8) = 0;
        *(u32 *)((*(RouteManagerCreateState * *)&route_manager)->slots + offset + 0xC) = 0;
        *(u32 *)((*(RouteManagerCreateState * *)&route_manager)->slots + offset + 0x10) = 0;
        *(u32 *)((*(RouteManagerCreateState * *)&route_manager)->slots + offset + 0x14) = 0;
        *(u32 *)((*(RouteManagerCreateState * *)&route_manager)->slots + offset + 0x18) = 0;
        *(u32 *)((*(RouteManagerCreateState * *)&route_manager)->slots + offset + 0x1C) = 0;
    }
}

/* --- 0x800C9144: the route-manager task --- */

/*
 * Departure from the decomp: the route-manager task route_manager keeps its
 * slot 0 at host +0x28, as the host header (task.h) has it. Its name table there is the
 * 0x80-byte table route_manager_create allocates and clears as 32 u32 words: it keeps that retail
 * layout, so each entry holds the guest address (guest.h) of a heap copy of a route
 * name, read through HOST() and stored with GUEST() (as `void **` it was 0x100 host
 * bytes in a 0x80-byte block). The actor_find_by_id(0x752F) actor keeps its retail layout: its +0x1CC owner
 * (the field file header) holds a guest address, as do the header's records (+0x04)
 * and the first record's texture list (+0x20, model_data.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Idles in state 1 (on an uninitialised `result`, as retail); state 2 unloads every
 * named route (as named_route_unload, inlined) and moves to 0xFF, which kills the task.
 */

/* Same body as the accepted named_route_unload; retail inlines it here. */
static inline void route_manager_task_release(s32 index)
{
    void *owner;
    void *holder;
    void *resource;

    if (NAME_SLOTS(route_manager)[index] != 0) {
        owner = actor_find_by_id(0x752F);
        if (owner != 0) {
            holder = HOST(*(GuestPtr *)((unsigned char *)owner + 0x1CC));
            holder = HOST(*(GuestPtr *)((unsigned char *)holder + 4));
            resource = HOST(*(GuestPtr *)((unsigned char *)holder + 0x20));
            texture_cache_release_list(resource, 0);
        }

        field_data_unload_base_name(HOST(NAME_SLOTS(route_manager)[index]));
        arena_free_list0_clone(HOST(NAME_SLOTS(route_manager)[index]));
        NAME_SLOTS(route_manager)[index] = 0;
    }
}

static inline void route_manager_task_release_all(void)
{
    s32 i;

    for (i = 0; i < 0x20; i++) {
        if (NAME_SLOTS(route_manager)[i] != 0) {
            route_manager_task_release(i);
        }
    }
}

void route_manager_task(RouteManagerTaskTask *task)
{
    s32 result;

    switch (task->state_19) {
    case 0xFE:
    case 0:
        task->state_19 = 1;
    case 1:
        if (result == 0) {
            task->state_19 = 2;
        }
        break;
    case 2:
        route_manager_task_release_all();
        task->state_19 = 0xFF;
        break;
    case 0xFF:
        task->flags_18 |= 0x40;
        break;
    }
}
