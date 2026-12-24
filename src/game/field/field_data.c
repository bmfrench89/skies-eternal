/*
 * field_data: the object handler table and the field data file registry.
 */

#include "guest.h"
#include "field_lookup.h"
#include "uv_slots.h"
#include "request_queue.h"
#include "vec3f.h"
#include "field_actor.h"

typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
typedef unsigned short u16;
typedef float f32;
typedef unsigned char u8;
typedef unsigned int u32;
struct ObjectTexturesRegisterOuter;
struct RouteTask;

typedef struct OneMotionActorSetupData {
    s32 count_00;
    char pad_04[0x20];
    s32 id_24;
    s32 value_28;
} OneMotionActorSetupData;

typedef struct OneMotionActorSetupChild {
    char pad_00[0x10];
    unsigned int data_10 /* guest address: OneMotionActorSetupData * */;
} OneMotionActorSetupChild;

typedef struct RouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    FieldActor* route_24;
} RouteTask;

typedef struct RoutePath {
    u32 pad_00;
    u32 count_04;
} RoutePath;

typedef struct RouteList {
    s32 count_00;
    u8 pad_04[0x20];
    s32 value_24;
} RouteList;

typedef struct RouteListOwner {
    u8 pad_00[0x10];
    unsigned int list_10 /* guest address: RouteList * */;
} RouteListOwner;

typedef struct PathLoopingObjectTaskRouteObject {
    u8 pad_00[0x4];
    s32 field_04;
    u8 pad_08[0xAC];
    Vec3f vec_B4;
    Vec3f vec_C0;
    u8 pad_CC[0x1C];
    unsigned int path_E8 /* guest address: RoutePath * */;
    u8 pad_EC[0x80];
    u16 field_16C;
    u8 pad_16E[0x1E];
    f32 phase_18C;
    f32 value_190;
    u8 pad_194[0x34];
    unsigned int list_owner_1C8 /* guest address: RouteListOwner * */;
} PathLoopingObjectTaskRouteObject;

typedef struct PathLoopingObjectTaskRouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    PathLoopingObjectTaskRouteObject* route_24;
} PathLoopingObjectTaskRouteTask;

typedef struct TexturedRouteObjectTaskRouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x6];
    f32 value_20;
    FieldActor* route_24;
} TexturedRouteObjectTaskRouteTask;

typedef struct RouteRecord {
    s32 count_00;
    s32 first_04;
    s32 second_08;
    u8 pad_0C[0x4];
    s32 fourth_10;
} RouteRecord;

typedef struct RouteOwner {
    u8 pad_00[0x10];
    unsigned int list_10 /* guest address: TexturedRouteObjectTaskRouteList * */;
    u8 pad_14[0x8];
    unsigned int record_1C /* guest address: RouteRecord * */;
} RouteOwner;

typedef struct TexturedRouteObjectTaskRouteList {
    s32 count_00;
    u8 pad_04[0xC];
    s32 signed_value_10;
    u8 pad_14[0x10];
    u32 value_24;
} TexturedRouteObjectTaskRouteList;

typedef struct ScriptedScrollingObjectTaskRouteList {
    s32 count_00;
    u8 pad_04[0xC];
    s32 signed_value_10;
    u32 flags_14;
    u8 pad_18[0xC];
    s32 first_24;
    s32 second_28;
    u32 value_2C;
} ScriptedScrollingObjectTaskRouteList;

typedef struct RouteInput {
    s32 code_00;
    u8 pad_04[0x4];
    u8 key_08;
} RouteInput;

typedef struct ScriptedScrollingObjectTaskRouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x6];
    f32 value_20;
    FieldActor* route_24;
} ScriptedScrollingObjectTaskRouteTask;

typedef struct SaloutHandlerTaskRouteObject {
    u8 pad_00[0x17A];
    u16 id_17A;
    u8 pad_17C[0x40];
    unsigned int list_1BC /* guest address: void * */;
} SaloutHandlerTaskRouteObject;

typedef struct RouteNode {
    u8 pad_00[0x8];
    u32 id_08;
} RouteNode;

typedef struct SaloutHandlerTaskRouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    SaloutHandlerTaskRouteObject* route_24;
} SaloutHandlerTaskRouteTask;

typedef struct SalexitHandlerTaskRouteTask {
    u8 pad_00[0x19];
    u8 state_19;
} SalexitHandlerTaskRouteTask;

typedef struct MapExitRouteTaskData {
    s32 count_00;
    u8 pad_04[0x20];
    s32 id_24;
    s32 value_28;
} MapExitRouteTaskData;

typedef struct MapExitRouteTaskEntry {
    u8 pad_00[4];
    u32 id_04;
    u8 pad_08[8];
    GuestPtr data_10;
    u8 pad_14[0x30];
    Vec3f position_44;
    u8 pad_50[4];
    f32 angle_54;
    u8 pad_58[0x10];
} MapExitRouteTaskEntry;

typedef struct MapExitRouteTaskTable {
    s32 count;
    GuestPtr entries;
} MapExitRouteTaskTable;

typedef struct MapExitRouteTaskRoute {
    u8 pad_00[0x1BC];
    GuestPtr list_1BC;
    u8 pad_1C0[8];
    GuestPtr entry_1C8;
    GuestPtr table_1CC;
    u8 pad_1D0[0x8C];
    GuestPtr exit_25C;
} MapExitRouteTaskRoute;

typedef struct MapExitRouteTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[6];
    f32 timer_20;
    MapExitRouteTaskRoute *route_24;
} MapExitRouteTaskTask;

typedef struct MapExitRouteTaskTarget {
    u8 pad_00[0x2A];
    s16 id_2A;
    s16 value_2C;
    s16 value_2E;
} MapExitRouteTaskTarget;

typedef struct MapExitRouteTaskGlobal {
    u8 pad_00[0x38];
    Vec3f position_38;
    u8 pad_44[4];
    u32 angle_48;
    u8 pad_4C[0x16C];
    GuestPtr target_1B8;
    GuestPtr list_1BC;
} MapExitRouteTaskGlobal;

typedef struct {
    char pad0[0x4];
    u32 key4;
    char pad8[0x60];
} RouteFileDropNodeRecord;

typedef struct { u32 count0; GuestPtr records4; } RouteFileDropNodeBlock;

typedef struct LookupBlock LookupBlock;

typedef struct LookupResult {
    void *block_00;
    void *record_04;
    void *value_08;
} LookupResult;

typedef struct LookupCursor {
    u32 key;
    LookupNode *node;
} LookupCursor;

typedef struct LookupRecord {
    char pad_00[0x04];
    u32 key_04;
    char pad_08[0x30];
    GuestPtr value_38;
    char pad_3C[0x2C];
} LookupRecord;

typedef struct FieldDataFindRecordLookupBlock {
    u32 count_00;
    GuestPtr records_04;
} FieldDataFindRecordLookupBlock;

typedef struct FieldDataFindRecordLookupResult {
    FieldDataFindRecordLookupBlock *block_00;
    LookupRecord *record_04;
    void *value_08;
} FieldDataFindRecordLookupResult;

typedef struct FieldDataDropNodeLookupRecord {
    char pad_00[4];
    u32 key_04;
    char pad_08[0x60];
} FieldDataDropNodeLookupRecord;

typedef struct LookupEntry {
    u8 pad_00[0x04];
    u32 selector_04;
    u8 pad_08[0x30];
    GuestPtr resource_38;
    u8 pad_3c[0x2c];
} LookupEntry;

typedef struct FieldDataRegistryDrainLookupBlock {
    u32 count_00;
    GuestPtr entries_04;
} FieldDataRegistryDrainLookupBlock;

typedef struct FieldDataReleasePathLookupNode {
    void *field_00;
    void *block_04;
    void *pending_08;
    char key_0C[0x24];
    struct FieldDataReleasePathLookupNode *next_30;
} FieldDataReleasePathLookupNode;

typedef struct FieldDataTeardownLookupEntry {
    u8 pad_00[0x04];
    u32 selector_04;
    u8 pad_08[0x30];
    GuestPtr resource_38;
    u8 pad_3C[0x2C];
} FieldDataTeardownLookupEntry;

typedef struct LookupResource {
    u8 pad_00[0x18];
    u8 active_18;
    u8 pad_19[0x0B];
    void *owner_24;
} LookupResource;

typedef struct LookupOwner {
    u8 pad_00[0x1BC];
    void *resource_1BC;
} LookupOwner;

typedef struct FieldIndexAllocateLookupRecord {
    char pad_00[0x04];
    u32 key_04;
    char pad_08[0x60];
} FieldIndexAllocateLookupRecord;

typedef struct FieldIndexSpawnedObjectLookupRecord {
    char pad_00[0x38];
    GuestPtr value_38;
} FieldIndexSpawnedObjectLookupRecord;

typedef struct FieldIndexStoreLookupRecord {
    char pad_00[0x04];
    s32 key_04;
} FieldIndexStoreLookupRecord;

typedef struct FieldDataSpawnObjectsRef {
    u32 first_00;
    u32 second_04;
} FieldDataSpawnObjectsRef;

typedef struct FieldDataSpawnObjectsSource {
    u32 first_00;
    s32 owner_04;
} FieldDataSpawnObjectsSource;

typedef struct FieldDataSpawnObjectsEntry {
    u32 handle_00;
    u32 id_04;
    u8 pad_08[8];
    GuestPtr source_10;
    u8 pad_14[4];
    GuestPtr target_18;
    u8 pad_1C[8];
    char name_24[0x14];
    GuestPtr field_38;
    u8 pad_3C[0x2C];
} FieldDataSpawnObjectsEntry;

typedef struct FieldDataSpawnObjectsTable {
    s32 count_00;
    GuestPtr entries_04;
} FieldDataSpawnObjectsTable;

typedef struct FieldDataSpawnObjectsItem {
    void *parent_00;
    FieldDataSpawnObjectsEntry *entry_04;
    void *object_08;
} FieldDataSpawnObjectsItem;

typedef struct ModifiCallback13Obj {
    char pad_00[0x24];
    struct FieldActor *record_24;
} ModifiCallback13Obj;

_Static_assert(__builtin_offsetof(MapExitRouteTaskEntry, data_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(sizeof(MapExitRouteTaskEntry) == 0x68, "field records are 0x68 bytes");
_Static_assert(sizeof(MapExitRouteTaskTable) == 8, "the field file header is {count, records}");
_Static_assert(__builtin_offsetof(MapExitRouteTaskRoute, list_1BC) == 0x1BC, "actor model descriptor is retail +0x1BC");
_Static_assert(__builtin_offsetof(MapExitRouteTaskRoute, entry_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(MapExitRouteTaskRoute, table_1CC) == 0x1CC, "actor file header slot is retail +0x1CC");
_Static_assert(__builtin_offsetof(MapExitRouteTaskRoute, exit_25C) == 0x25C, "actor +0x25C slot is retail");
_Static_assert(sizeof(MapExitRouteTaskRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(MapExitRouteTaskTask, timer_20) == 0x20, "task priority is +0x20 (task.h)");
_Static_assert(__builtin_offsetof(MapExitRouteTaskTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(MapExitRouteTaskGlobal, angle_48) == 0x48, "actor +0x48 keeps its retail offset");
_Static_assert(__builtin_offsetof(MapExitRouteTaskGlobal, target_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(MapExitRouteTaskGlobal, list_1BC) == 0x1BC, "actor model descriptor is retail +0x1BC");
_Static_assert(sizeof(MapExitRouteTaskGlobal) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(RouteFileDropNodeRecord) == 0x68, "field records are 0x68 bytes");
_Static_assert(sizeof(LookupRecord) == 0x68, "field records are 0x68 bytes");
_Static_assert(sizeof(FieldDataDropNodeLookupRecord) == 0x68, "field records are 0x68 bytes");
_Static_assert(sizeof(LookupEntry) == 0x68, "field records are 0x68 bytes");
_Static_assert(sizeof(FieldDataTeardownLookupEntry) == 0x68, "field records are 0x68 bytes");
_Static_assert(sizeof(FieldIndexAllocateLookupRecord) == 0x68, "field records are 0x68 bytes");
_Static_assert(sizeof(FieldDataSpawnObjectsEntry) == 0x68, "field records are 0x68 bytes");

extern char one_motion_actor_setup_message1[];
extern char one_motion_actor_setup_message2[];
extern char map_exit_route_message[];
extern const char lookup_block_path_format[];
extern u32 event_flag_bits[];
extern RouteInput party_route;
extern FieldActor* player_actor;
extern u16 field_file_request_id;
extern u32 field_data_registry_count;
extern char *field_directory;
extern int field_fog_enabled;
extern void *task_layer5;
extern void *window_task_layer;
extern void *task_layer3;

extern void route_task_release_models(RouteTask* task);
extern int object_textures_register(struct ObjectTexturesRegisterOuter *outer);
extern void player_ship_route_place(Vec3f *position, u32 *angle);
extern s32 fade_layer_object_shown(FieldActor* route);
extern void light_area_mark_file(void *value);
extern int light_area_release_file(void *block);
extern void warp_entry_ids_set(s32 first, s32 second);
extern void route_object_shown(FieldActor* route);
extern void route_task_release(TexturedRouteObjectTaskRouteTask* task);
extern void *route_script_spawn_new(void *allocator, s32 selector, FieldDataSpawnObjectsTable *table);
extern void route_following_task(struct RouteTask *task);
extern void ship_shared_table_release_finished(void);
extern s32 script_actor_step(FieldActor* route);
extern void actor_script_state_free(FieldActor* route);
extern void actor_script_state_create(ScriptedScrollingObjectTaskRouteTask* task);
extern s32 actor_poll_sync_record(FieldActor *object);
extern void *file_request_take_result(void *owner);
extern void file_request_cancel_owner(void *request);
extern void *file_request_queue_read_with_callback(const char *path, void (*callback)(void *context, void *result), void *context);
extern void file_path_join_or_split(char *path, char *parent, char *basename);
extern int file_exists_on_disc(char *);
extern void *model_load_register_textures(void *block);
extern void *model_load_with_textures(char *);
extern void debug_print_compiled_out(char *format, ...);
extern void matrix_transform_point(Vec3f *destination, const Vec3f *source, s32 angle);
extern int string_compare_no_case(char *lhs, char *rhs);
extern void arena_free_list0(void *resource);
extern void *arena_allocate_counted_flagged_list0(int heap, u32 size);
extern void *arena_allocate_tracked(unsigned int size);
extern void route_object_draw_with_textures(FieldActor* route);
extern void route_object_draw_deferred_fog(PathLoopingObjectTaskRouteObject* route);
extern void actor_switch_motion(s32 kind, FieldActor *object, f32 rate);
extern void motion_drive_targets_from_path(RoutePath* path, Vec3f* current, f32 frame, Vec3f* next);
extern void texcoord_clear_tree_flags(void* field);
extern void texcoord_translate_tree(void *object, int first, int second, s32 mode);
extern void script_entry_select_number(int id);
extern void collision_list_unlink(void *resource);
extern s32 collision_lists_touch(void *left, void *right);
extern RouteNode* collision_list_notify_next(void* list, RouteNode* node);
extern RouteNode* collision_list_touch_notify(void* list);
extern void ground_links_wire(int value, void *block);
/* skies: --map-objects (src/features/mapobjects/map_hook.c) */
extern void skies_map_objects_publish(void *file);
extern void skies_map_objects_release(void *file);
extern short collision_pool_release(unsigned short selector);
extern int task_release(void *resource);
extern void *task_is_linked(void *resource);
extern void texture_cache_release_archive(void *block, int value);
extern void texture_cache_release_list(void* field, s32 force);
extern void texture_cache_register_list(void* field);
extern int fn_8025CB24(char *, const char *, ...);
extern s32 fn_8025EF48(const char *left, const char *right, u32 count);
extern int fn_8025EF88(const char *first, const char *second);
extern char *fn_8025F120(char *, const char *);
extern void material_set_draw_parameters(s32, s32, s32, s32, s32, s32);
extern void *memset(void *dest, int value, u32 count);

s8 one_motion_actor_setup(FieldActor *object);
void one_motion_actor_task(RouteTask* task);
void path_looping_object_task(PathLoopingObjectTaskRouteTask* task);
void textured_route_object_task(TexturedRouteObjectTaskRouteTask* task);
void scripted_scrolling_object_task(ScriptedScrollingObjectTaskRouteTask* task);
void hikaritubu_handler_empty(void);
void housi_handler_empty(void);
void route_following_task_forward(struct RouteTask *task);
void salout_handler_task(SaloutHandlerTaskRouteTask* task);
void salexit_handler_task(SalexitHandlerTaskRouteTask* task);
void map_exit_route_task(MapExitRouteTaskTask *task);
void player_present_flag_task(void *object);
void route_file_drop_node(int id, RouteFileDropNodeBlock *target);
void *field_record_find_from_file(u32 key, u32 *value);
void *field_record_find_from_file_twin(u32 key, u32 *value);
int light_area_file_register(int id, void *value);
LookupNode *field_data_find_node(char *path);
int field_data_find_record(u32 key, FieldDataFindRecordLookupBlock *block, FieldDataFindRecordLookupResult *result);
void *field_record_spawned_object(u32 key);
void field_data_drop_node(FieldDataFindRecordLookupBlock *target);
void field_data_drop_node_twin(FieldDataFindRecordLookupBlock *target);
LookupNode *field_data_register(int mode, int id, void *value, const char *name);
void field_data_register_mode1(void* first, void* second, void* third);
void field_data_register_mode0(void* first, void* second, void* third);
void field_data_registry_drain(void);
void field_data_table_reset(void);
void field_data_release_path(char *path);
void field_data_teardown(FieldDataRegistryDrainLookupBlock *block);
void *field_data_take_result(void *owner);
void field_data_publish_read(void *context, RequestResult *request);
void *field_data_request(char *path, int value);
void *field_data_publish_memory(void *block, char *path, int value);
void *field_data_load_sync(char *path, int value);
void field_index_free(void);
void field_index_allocate(void);
void *field_index_spawned_object(u32 key);
void *field_index_get(u32 key);
void field_index_store(FieldIndexStoreLookupRecord *record);
int warp_menu_entry_count(void);
void field_data_spawn_objects(FieldDataSpawnObjectsTable *table);
s32 modifi_callback13(ModifiCallback13Obj *obj, FieldActor *src);

/* --- 0x80108388: set up an actor that plays one motion and sets a flag --- */

/*
 * one_motion_actor_setup: set up an actor that plays one motion and sets a flag.
 *
 * Game: registers the textures and reads the parameters: 9 is a game flag (-1 or 0x600 to 0x77F),
 *   10 the motion rate in percent (default 100). Starts in the state its sync record gives.
 * In: the object.
 * Out: the task state: 1 to 3, or 4 when the parameters are bad.
 * Side effects: writes the object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s8 one_motion_actor_setup(FieldActor *object)
{
    OneMotionActorSetupData *data;
    s32 count;
    s8 result = 4;
    OneMotionActorSetupChild *child;
    s32 id;
    s32 value;
    s8 mode;

    object_textures_register((struct ObjectTexturesRegisterOuter *)object);
    child = ((OneMotionActorSetupChild *)skies_host_address(object->input));
    if (child != 0) {
        data = ((OneMotionActorSetupData *)skies_host_address(child->data_10));
        if (data != 0) {
            count = data->count_00;
            if (count > 8) {
                id = data->id_24;
                if (id == -1 || (id >= 0x600 && id <= 0x77F)) {
                    object->angle_20C = id;
                    result = 1;
                } else {
                    debug_print_compiled_out(one_motion_actor_setup_message1, id);
                }
                value = count > 9 ? data->value_28 : 100;
                object->speed_24C = (f32)value / 100.0f;
            }
        }
    }
    if (result != 4) {
        switch (actor_poll_sync_record(object)) {
        case 1:
            actor_switch_motion(0, object, object->speed_24C);
            mode = 2;
            break;
        case 2:
            actor_switch_motion(0, object, -object->speed_24C);
            object->step_190 = 0.0f;
            mode = 3;
            break;
        default:
            mode = -1;
            break;
        }
        value = mode;
        if (value > 0) {
            result = value;
        } else {
            object->frame = 0.0f;
            object->step_190 = 0.0f;
        }
    } else {
        debug_print_compiled_out(one_motion_actor_setup_message2, object->id_17A);
    }
    return result;
}

/* --- 0x8010850C: task of an actor that plays one motion and sets a flag --- */

/*
 * one_motion_actor_task: task of an actor that plays one motion and sets a flag.
 *
 * Game: draws the actor; when its sync record asks, plays motion 0 forward (state 2) or backward
 *   (3); when the forward motion ends sets the game flag from its parameters and plays it
 *   backward.
 * In: the task record (state byte +0x19: 0 and 0xFE start, 0xFF end; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; draws; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void one_motion_actor_task(RouteTask* task) {
    FieldActor* route;
    s32 result;

    route = task->route_24;
    fade_layer_object_shown(route);

    if (task->state_19 >= 1 && task->state_19 <= 3) {
        result = actor_poll_sync_record(route);
        switch (result) {
        case 1:
            actor_switch_motion(0, route, route->speed_24C);
            result = 2;
            break;
        case 2:
            actor_switch_motion(0, route, -route->speed_24C);
            route->step_190 = 0.0f;
            result = 3;
            break;
        default:
            result = -1;
            break;
        }
        if ((s8)result > 0) {
            task->state_19 = (u8)result;
        }
    }

    switch (task->state_19) {
    case 0:
    case 0xFE:
        task->state_19 = (u8)one_motion_actor_setup(route);
        break;
    case 1:
        route_object_draw_with_textures(route);
        break;
    case 2:
        route_object_draw_with_textures(route);
        if (route->mode_198 == 1) {
            if (route->angle_20C >= 1536) {
                event_flag_bits[(u32)route->angle_20C >> 5] |= 1u << (route->angle_20C & 0x1f);
            }
            actor_switch_motion(0, route, -route->speed_24C);
            route->step_190 = 0.0f;
            task->state_19 = 3;
        }
        break;
    case 3:
        route_object_draw_with_textures(route);
        break;
    default:
        route_task_release_models(task);
        break;
    }
}

/* --- 0x80108698: task of an object looping along a path --- */

/*
 * path_looping_object_task: task of an object looping along a path.
 *
 * Game: draws the object and moves it along its path (+0xE8), wrapping at the end, at the rate of
 *   parameter 9 in percent (default 100).
 * In: the task record (state byte +0x19: 0 and 0xFE start, 0xFF end; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; draws; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void path_looping_object_task(PathLoopingObjectTaskRouteTask* task) {
    PathLoopingObjectTaskRouteObject* route;
    RouteList* list;
    s32 value;

    route = task->route_24;
    fade_layer_object_shown(route);

    switch (task->state_19) {
    case 0:
    case 0xFE:
        if (route->path_E8 != 0) {
            route->field_16C = 1;
            route->vec_B4.z = 0.0f;
            route->vec_B4.y = 0.0f;
            route->vec_B4.x = 0.0f;
            route->phase_18C = 0.0f;
            motion_drive_targets_from_path(((RoutePath *)skies_host_address(route->path_E8)), &route->vec_B4, 0.0f, &route->vec_C0);

            list = ((RouteList *)skies_host_address(((RouteListOwner *)skies_host_address(route->list_owner_1C8))->list_10));
            if (list->count_00 > 8) {
                value = list->value_24;
            } else {
                value = 0;
            }
            if (value <= 0) {
                value = 100;
            }
            route->value_190 = 0.01f * (f32)value;
            task->state_19 = 2;
        } else {
            task->state_19 = 1;
        }
        route->field_04 = 0;
        break;

    case 1:
        route_object_draw_deferred_fog(route);
        break;

    case 2:
        route_object_draw_deferred_fog(route);
        route->phase_18C = route->phase_18C + route->value_190;
        if (route->phase_18C > ((((RoutePath *)skies_host_address(route->path_E8))->count_04 - 1) * 1.0f)) {
            route->phase_18C = 0.0f;
        }
        motion_drive_targets_from_path(((RoutePath *)skies_host_address(route->path_E8)), &route->vec_B4, route->phase_18C, &route->vec_C0);
        break;

    default:
        route_task_release_models(task);
        break;
    }
}

/* --- 0x80108828: task of a plain textured object --- */

/*
 * textured_route_object_task: task of a plain textured object.
 *
 * Game: reads two model words and two parameters at the start and then only draws the object.
 * In: the task record (state byte +0x19: 0 and 0xFE start, 0xFF end; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; draws; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void textured_route_object_task(TexturedRouteObjectTaskRouteTask* task) {
    FieldActor* route;
    RouteRecord* record;
    TexturedRouteObjectTaskRouteList* list;
    u32 value;
    s32 field_value;
    s32 signed_value;

    route = task->route_24;
    route_object_shown(route);

    switch (task->state_19) {
    case 0:
    case 0xFE:
        if (route->resource_100 != 0) {
            texture_cache_register_list(((void *)skies_host_address(route->resource_100)));
        }

        record = ((RouteRecord *)skies_host_address(((RouteOwner *)skies_host_address(route->input))->record_1C));
        if (record->count_00 > 0) {
            field_value = record->first_04;
        } else {
            field_value = 0;
        }
        route->current_E8_s32 = field_value;
        record = ((RouteRecord *)skies_host_address(((RouteOwner *)skies_host_address(route->input))->record_1C));
        if (record->count_00 > 1) {
            field_value = record->second_08;
        } else {
            field_value = 0;
        }
        route->secondary_EC_s32 = field_value;

        list = ((TexturedRouteObjectTaskRouteList *)skies_host_address(((RouteOwner *)skies_host_address(route->input))->list_10));
        if (list->count_00 > 8) {
            value = list->value_24;
        } else {
            value = 0;
        }
        route->step_190 = (f32)value / 100.0f;

        list = ((TexturedRouteObjectTaskRouteList *)skies_host_address(((RouteOwner *)skies_host_address(route->input))->list_10));
        if (list->count_00 > 3) {
            signed_value = list->signed_value_10;
        } else {
            signed_value = 0;
        }
        if (signed_value > 0) {
            task->value_20 = -10000.0f + (f32)signed_value;
        }
        task->state_19 = 10;
        break;

    case 10:
        route_object_draw_with_textures(route);
        break;

    case 0xFF:
        if (route->resource_100 != 0) {
            texture_cache_release_list(((void *)skies_host_address(route->resource_100)), 0);
        }
        route_task_release(task);
        break;
    }
}

/* --- 0x801089B8: task of a scripted object with scrolling textures --- */

/*
 * scripted_scrolling_object_task: task of a scripted object with scrolling textures.
 *
 * Game: gives the object a script state, steps its script each frame, scrolls its texture
 *   coordinates by parameters 9 and 10 and draws it, with a different material when parameter 5
 *   has bit 4. On stage 116c with a low word +0x1C it only steps the script.
 * In: the task record (state byte +0x19: 0 and 0xFE start, 0xFF end; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; draws; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void scripted_scrolling_object_task(ScriptedScrollingObjectTaskRouteTask* task) {
    FieldActor* route;
    RouteRecord* record;
    ScriptedScrollingObjectTaskRouteList* list;
    u32 value;
    s32 field_value;
    s32 signed_value;
    s32 kind;
    s16 first;
    s16 second;
    u32 flags;
    s32 count;

    route = task->route_24;
    route_object_shown(route);
    switch (task->state_19) {
    case 0:
    case 0xFE:
        if (route->resource_100 != 0) {
            texture_cache_register_list(((void *)skies_host_address(route->resource_100)));
        }
        texcoord_clear_tree_flags(((void *)skies_host_address(route->model_E4)));
        actor_script_state_create(task);
        record = ((RouteRecord *)skies_host_address(((RouteOwner *)skies_host_address(route->input))->record_1C));
        if (record->count_00 > 0) {
            field_value = record->first_04;
        } else {
            field_value = 0;
        }
        route->current_E8_s32 = field_value;
        record = ((RouteRecord *)skies_host_address(((RouteOwner *)skies_host_address(route->input))->record_1C));
        if (record->count_00 > 1) {
            field_value = record->second_08;
        } else {
            field_value = 0;
        }
        route->secondary_EC_s32 = field_value;
        list = ((ScriptedScrollingObjectTaskRouteList *)skies_host_address(((RouteOwner *)skies_host_address(route->input))->list_10));
        if (list->count_00 > 10) {
            value = list->value_2C;
        } else {
            value = 0;
        }
        route->step_190 = (f32)value / 100.0f;
        list = ((ScriptedScrollingObjectTaskRouteList *)skies_host_address(((RouteOwner *)skies_host_address(route->input))->list_10));
        if (list->count_00 > 3) {
            signed_value = list->signed_value_10;
        } else {
            signed_value = 0;
        }
        if (signed_value > 0) {
            task->value_20 = -10000.0f + (f32)signed_value;
        }
        task->state_19 = 10;
        break;
    case 10:
        if (party_route.code_00 == 0x74 && (s32)party_route.key_08 == 0x63 &&
            route->fade <= -1.0f) {
            script_actor_step(task->route_24);
            break;
        }
        count = ((ScriptedScrollingObjectTaskRouteList *)skies_host_address(((RouteOwner *)skies_host_address(route->input))->list_10))->count_00;
        first = count > 8 ? ((ScriptedScrollingObjectTaskRouteList *)skies_host_address(((RouteOwner *)skies_host_address(route->input))->list_10))->first_24 : 0;
        second = count > 9 ? ((ScriptedScrollingObjectTaskRouteList *)skies_host_address(((RouteOwner *)skies_host_address(route->input))->list_10))->second_28 : 0;
        kind = -1;
        if (first != 0 && second != 0) {
            kind = 2;
        } else if (first != 0) {
            kind = 0;
        } else if (second != 0) {
            kind = 1;
        }
        if (kind != -1) {
            texcoord_translate_tree(((void *)skies_host_address(route->model_E4)), first, second, kind);
        }
        if (script_actor_step(task->route_24) == 0) {
            list = ((ScriptedScrollingObjectTaskRouteList *)skies_host_address(((RouteOwner *)skies_host_address(route->input))->list_10));
            if (list->count_00 > 4) {
                flags = list->flags_14;
            } else {
                flags = 0;
            }
            if (flags & 4) {
                material_set_draw_parameters(6, 0x80, 0, 6, 0x80, 1);
                route_object_draw_with_textures(route);
                material_set_draw_parameters(4, 0, 0, 7, 0, 1);
            } else {
                route_object_draw_with_textures(route);
            }
        }
        break;
    case 0xFF:
        if (route->resource_100 != 0) {
            texture_cache_release_list(((void *)skies_host_address(route->resource_100)), 0);
        }
        actor_script_state_free(task->route_24);
        route_task_release(task);
        break;
    }
}

/* --- 0x80108C9C: empty handler for the "hikaritubu" entry of the object handler table lbl_802E2888 --- */

/* Empty handler for the "hikaritubu" entry of the object handler table lbl_802E2888. */
void hikaritubu_handler_empty(void) {
}

/* --- 0x80108CA0: empty handler for the "housi" entry of the object handler table lbl_802E2888 --- */

/* Empty handler for the "housi" entry of the object handler table lbl_802E2888. */
void housi_handler_empty(void) {
}

/* --- 0x80108CA4: forward to route_following_task --- */

/*
 * route_following_task_forward: forward to route_following_task.
 *
 * Game: a second table entry for the same task.
 * In: the task record (state byte +0x19: 0 and 0xFE start, 0xFF end; its object at +0x24).
 * Out: none.
 * Side effects: as route_following_task.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void route_following_task_forward(struct RouteTask *task) {
    route_following_task(task);
}

/* --- 0x80108CC4: "salout" handler --- */

/*
 * "salout" handler (lbl_802E2888): while the player (player_actor) is a peer of
 * this route's node, stay in state 0xA; when it leaves, select the route id
 * through script_entry_select_number and return to state 0.
 */
void salout_handler_task(SaloutHandlerTaskRouteTask* task) {
    RouteNode* node;
    s32 found;

    switch (task->state_19) {
    case 0:
    case 0xFE:
        if (player_actor == 0) {
            break;
        }

        node = collision_list_touch_notify(((void *)skies_host_address(task->route_24->list_1BC)));
        if (node == 0) {
            break;
        }

        do {
            if (player_actor->id_17A == node->id_08) {
                task->state_19 = 0xA;
            }
            node = collision_list_notify_next(((void *)skies_host_address(task->route_24->list_1BC)), node);
        } while (node != 0);
        break;

    /* Player was in contact: check whether it still is. */
    case 0xA:
        if (player_actor == 0) {
            break;
        }

        found = 0;
        node = collision_list_touch_notify(((void *)skies_host_address(task->route_24->list_1BC)));
        if (node != 0) {
            do {
                if (player_actor->id_17A == node->id_08) {
                    found = 1;
                }
                node = collision_list_notify_next(((void *)skies_host_address(task->route_24->list_1BC)), node);
            } while (node != 0);
        }

        if (found == 0) {
            /* Player left: trigger this route's id. */
            script_entry_select_number(task->route_24->id_17A);
            task->state_19 = 0;
        }
        break;

    case 0xFF:
        /* Route-task teardown. */
        route_task_release(task);
        break;
    }
}

/* --- 0x80108DF8: "salexit" handler --- */

/* "salexit" handler (lbl_802E2888): only tears the task down (states 0xFE/0xFF). */
void salexit_handler_task(SalexitHandlerTaskRouteTask* task) {
    s32 state;

    state = task->state_19;
    switch (state) {
    case 0xFE:
    case 0xFF:
        route_task_release(task);
        break;
    }
}

/* --- 0x80108E30: map-exit route task --- */

#define PLAYER_TARGET() ((MapExitRouteTaskTarget *)HOST((*(MapExitRouteTaskGlobal * *)&player_actor)->target_1B8))

/*
 * Departure from the decomp: the actor (the task's
 * 0x270-byte payload, and the player's actor behind player_actor) keeps its retail
 * layout, so its +0x1B8 collision, +0x1BC model descriptor, +0x1C8 field record,
 * +0x1CC field file header and +0x25C exit-record slots are guest addresses
 * (guest.h); the exit record is a record of the file header's array, stored as its
 * guest address. The records keep their retail 0x68-byte layout (model_data.h,
 * parameter list +0x10) and the file header its {count, records} words. The task's
 * slot 0 is at host +0x28 (task.h). The collision node's own fields (+0x2A..+0x2E)
 * keep the decomp's view.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0/0xFE looks up the exit record whose key is parameter word 9 (reporting a
 * missing one); state 1, once the player's model touches this actor's
 * (collision_lists_touch), starts the map change (warp_entry_ids_set with the exit's words 9/10),
 * points the player's collision at the new map and moves the player to the exit,
 * keeping its offset and heading relative to the entry (player_ship_route_place); state 0xFF
 * ends the task.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline MapExitRouteTaskEntry *find_entry(MapExitRouteTaskTable *table, int key_wide)
{
    u16 key = (u16)key_wide; /* skies: narrowed on entry, as on PowerPC */
    MapExitRouteTaskEntry *entry;
    s32 i;

    entry = (MapExitRouteTaskEntry *)HOST(table->entries);
    for (i = table->count; i != 0; i--, entry++) {
        if ((u16)entry->id_04 == key) {
            return entry;
        }
    }
    return 0;
}

void map_exit_route_task(MapExitRouteTaskTask *task)
{
    MapExitRouteTaskRoute *route;
    MapExitRouteTaskEntry *entry;
    MapExitRouteTaskEntry *exit;
    MapExitRouteTaskData *data;
    Vec3f offset;
    u32 angle;
    s32 base_angle;
    s32 exit_angle;
    s32 first;
    s32 second;
    u16 key;

    switch (task->state_19) {
    case 0:
    case 0xFE:
        route = task->route_24;
        data = (MapExitRouteTaskData *)HOST(((MapExitRouteTaskEntry *)HOST(route->entry_1C8))->data_10);
        key = data->count_00 > 8 ? data->id_24 : 0;
        entry = find_entry((MapExitRouteTaskTable *)HOST(route->table_1CC), key);
        route->exit_25C = GUEST(entry);
        if (entry == 0) {
            debug_print_compiled_out(map_exit_route_message, key);
        }
        task->state_19 = 1;
        task->timer_20 = -10000.0f;
        break;

    case 1:
        if ((*(MapExitRouteTaskGlobal * *)&player_actor) == 0) {
            break;
        }
        if ((*(MapExitRouteTaskGlobal * *)&player_actor)->list_1BC == 0) {
            break;
        }
        route = task->route_24;
        if (collision_lists_touch(HOST(route->list_1BC), HOST((*(MapExitRouteTaskGlobal * *)&player_actor)->list_1BC)) == 0) {
            break;
        }
        entry = (MapExitRouteTaskEntry *)HOST(route->entry_1C8);
        offset.x = (*(MapExitRouteTaskGlobal * *)&player_actor)->position_38.x - entry->position_44.x;
        offset.y = (*(MapExitRouteTaskGlobal * *)&player_actor)->position_38.y - entry->position_44.y;
        offset.z = (*(MapExitRouteTaskGlobal * *)&player_actor)->position_38.z - entry->position_44.z;
        base_angle = (u16)(182.04445f * entry->angle_54);
        angle = (u16)(*(MapExitRouteTaskGlobal * *)&player_actor)->angle_48 - base_angle;
        exit = (MapExitRouteTaskEntry *)HOST(task->route_24->exit_25C);
        data = (MapExitRouteTaskData *)HOST(exit->data_10);
        first = data->count_00 > 8 ? data->id_24 : 0;
        second = data->count_00 > 9 ? data->value_28 : 0;
        warp_entry_ids_set(first, second);
        if ((*(MapExitRouteTaskGlobal * *)&player_actor)->target_1B8 != 0) {
            PLAYER_TARGET()->id_2A = first;
            PLAYER_TARGET()->value_2E = -1;
            PLAYER_TARGET()->value_2C = -1;
        }
        exit_angle = (u16)(s32)(182.04445f * exit->angle_54);
        matrix_transform_point(&offset, &offset, exit_angle - base_angle);
        offset.x = exit->position_44.x + offset.x;
        offset.y = exit->position_44.y + offset.y;
        offset.z = exit->position_44.z + offset.z;
        angle = exit_angle + angle;
        player_ship_route_place(&offset, &angle);
        break;

    case 0xFF:
        route_task_release(task);
        break;
    }
}

/* --- 0x801090A8: task that raises a flag once the player exists --- */

/*
 * player_present_flag_task: task that raises a flag once the player exists.
 *
 * Game: sets field_fog_enabled to 1 when the player object exists, then idles.
 * In: the task record (state byte +0x19: 0 and 0xFE start, 0xFF end; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; draws; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void player_present_flag_task(void *object)
{
    u8 *bytes = (u8 *)object;

    switch (bytes[0x19]) {
    case 0:
    case 0xFE:
        if ((*(void * *)&player_actor) != 0) {
            field_fog_enabled = 1;
            bytes[0x19] = 1;
        }
        break;
    case 0xFF:
        route_task_release(object);
        break;
    case 1:
        break;
    }
}

/* --- 0x80109118: drop a route file's registry node --- */

/*
 * Departure from the decomp: the node has the registry's host layout
 * (field_lookup.h); the file keeps its retail layout, so its records word is a guest
 * address (guest.h, model_data.h), and the index's slots hold the records' guest
 * addresses.
 * Both callers (route_loader_machine and route_loader_task, dropping a route file) free the file
 * right after, so the texture-scroll slots whose tables point into it are freed and
 * detached here first (uv_slots.h), as field_data_teardown does for field files: retail resets
 * them later into the freed file, whose memory the port may have handed out again.
 * Port rule: preserve retail ABI and data assumptions and "Retail bugs the port
 * must handle" (see the development notes and src/game/include/field_lookup.h); Decision 0008;
 * the development notes.
 *
 * Unlinks and frees the first node holding `target` or with id `id` (without
 * counting it down in field_data_registry_count). Then, when the index exists, clears it and
 * stores every record of every registered file at its key (keys below 0x10000;
 * retail's do-while assumes at least one record), and lets ship_shared_table_release_finished drop the
 * index users whose records went away.
 */

/*
 * route_file_drop_node: drops a route file's registry node and rebuilds the record index.
 *
 * Game: runs when a scene's route task lets go of the route file it loaded (the
 *   scripted movement data an area's events use), from route_loader_machine when the task
 *   reloads and route_loader_task when it finishes; both free the file next.
 * In: id (-1 from both callers), target (the file).
 * Out: nothing.
 * Side effects: frees and detaches the texture-scroll slots pointing into target, unlinks
 *   and frees its node, clears and rebuilds the index field_record_index, and lets ship_shared_table_release_finished
 *   drop users of records that went away.
 * Confirmed: Endymion's pad22 (2026-10-19) crashed in a field teardown at frame
 *   79533: a route file freed at frame 74049 (its memory held the strips the slot read)
 *   kept a texture-scroll slot,
 *   and at 79533 texture_slot_manager_destroy reset it through texcoord_table_apply into reused memory, a walk
 *   of garbage strips (block count 9999, step 0x80000001) that wrote over the header of
 *   the route file then registered there and over heap cells. Found with lldb
 *   watchpoints on the registered file's header. With the
 *   slots detached here the replay runs on into the next area.
 */

void route_file_drop_node(int id, RouteFileDropNodeBlock *target) {
    LookupNode **link;
    LookupNode *node;
    RouteFileDropNodeBlock *block;
    u32 count;
    RouteFileDropNodeRecord *record;
    u32 key;

    if (target != 0) {
        detach_uv_slots(target); /* skies: the callers free target next (above) */
    }
    link = &field_data_registry;
    node = field_data_registry;
    while (node != 0) {
        if (node->block_04 == target || node->id_00 == id) {
            *link = node->next_30;
            arena_free_list0_clone(node);
            break;
        }
        link = &node->next_30;
        node = node->next_30;
    }
    if (field_record_index != 0) {
        if (field_record_index != 0) {
            memset(field_record_index, 0, 0x40000);
        }
        node = field_data_registry;
        while (node != 0) {
            block = node->block_04;
            if (field_record_index != 0 && block != 0) {
                record = HOST(block->records4);
                count = block->count0;
                do {
                    key = record->key4;
                    if (key < 0x10000U) {
                        field_record_index[key] = GUEST(record);
                    }
                    count--;
                    record++;
                } while (count != 0);
            }
            node = node->next_30;
        }
        ship_shared_table_release_finished();
    }
}

/* --- 0x801091F8: find a field record by key, trying a given file first --- */

/*
 * Departure from the decomp: the registry node has its host layout (field_lookup.h), and the
 * caller's file word is a 32-bit slot, so it holds the file's guest address
 * (guest.h) instead of a truncated pointer: it is converted when read and when the
 * found file is stored back. field_data_find_record takes and returns host pointers.
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/field_lookup.h); Decision 0008.
 *
 * With a file in `*value`, searches it for the record whose key is `(u16)key` and
 * returns it. Otherwise searches every registered file in list order; on a hit
 * stores the file into `*value` (when given) and returns the record, else 0.
 */

void *field_record_find_from_file(u32 key, u32 *value)
{
    LookupResult lookup;
    LookupCursor cursor;
    int found;
    if (value != 0 && *value != 0 && field_data_find_record((u16)key, (LookupBlock *)HOST(*value), &lookup) == 1)
        return lookup.record_04;
    cursor.node = field_data_registry;
    cursor.key = (u16)key;
    while (cursor.node != 0) {
        if (field_data_find_record(cursor.key, cursor.node->block_04, &lookup) == 1) {
            found = 1;
            goto lookup_done;
        }
        cursor.node = cursor.node->next_30;
    }
    found = 0;
lookup_done:
    if (found == 1) {
        if (value != 0) *value = GUEST(lookup.block_00);
        return lookup.record_04;
    }
    return 0;
}

/* --- 0x801092C0: find a field record by key, trying a given file first --- */

/*
 * Departure from the decomp: the registry node has its host layout (field_lookup.h), and the
 * caller's file word is a 32-bit slot, so it holds the file's guest address
 * (guest.h) instead of a truncated pointer: it is converted when read and when the
 * found file is stored back. field_data_find_record takes and returns host pointers.
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/field_lookup.h); Decision 0008.
 *
 * With a file in `*value`, searches it for the record whose key is `(u16)key` and
 * returns it. Otherwise searches every registered file in list order; on a hit
 * stores the file into `*value` (when given) and returns the record, else 0.
 */

void *field_record_find_from_file_twin(u32 key, u32 *value)
{
    LookupResult lookup;
    LookupCursor cursor;
    int found;
    if (value != 0 && *value != 0 && field_data_find_record((u16)key, (LookupBlock *)HOST(*value), &lookup) == 1)
        return lookup.record_04;
    cursor.node = field_data_registry;
    cursor.key = (u16)key;
    while (cursor.node != 0) {
        if (field_data_find_record(cursor.key, cursor.node->block_04, &lookup) == 1) {
            found = 1;
            goto lookup_done;
        }
        cursor.node = cursor.node->next_30;
    }
    found = 0;
lookup_done:
    if (found == 1) {
        if (value != 0) *value = GUEST(lookup.block_00);
        return lookup.record_04;
    }
    return 0;
}

/* --- 0x80109388: register a light area file --- */

/*
 * light_area_file_register: register a light area file.
 *
 * Game: marks the file (light_area_mark_file) and registers it under the id in mode 0.
 * In: id, file.
 * Out: 1 when registered, else 0.
 * Side effects: registers.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int light_area_file_register(int id, void *value)
{
    int result;

    if (id == -1 || value == 0) {
        return 0;
    }
    light_area_mark_file(value);
    result = 1;
    if (field_data_register(0, id, value, 0) == 0) {
        result = 0;
    }
    return result;
}

/* --- 0x80109404: find a field data file's registry node by path --- */

/*
 * Departure from the decomp: the node has the registry's host layout (field_lookup.h), whose name
 * follows two pointers instead of retail's +0x0C.
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/field_lookup.h).
 *
 * Reduces the path to its basename (file_path_join_or_split) and returns the first node whose
 * name compares equal (string_compare_no_case), or 0.
 */

LookupNode *field_data_find_node(char *path) {
    char key[0x20];
    LookupNode *node;

    file_path_join_or_split(path, 0, key);
    node = field_data_registry;
    while (node != 0) {
        if (string_compare_no_case(key, node->key_0C) == 0) {
            return node;
        }
        node = node->next_30;
    }
    return 0;
}

/* --- 0x80109468: find a record by key in one field data file --- */

/*
 * Departure from the decomp: the file keeps its retail layout, so its records word and each record's
 * object slot (+0x38) are guest addresses (guest.h, model_data.h); the result keeps
 * host pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * For a null file returns 0. Otherwise walks the 0x68-byte records (retail's
 * do-while assumes at least one) for the first whose key (+0x04) equals `key`; on a
 * hit fills the result with the file, the record and its object and returns 1, else
 * clears the result and returns 0.
 */

int field_data_find_record(u32 key, FieldDataFindRecordLookupBlock *block, FieldDataFindRecordLookupResult *result) {
    LookupRecord *record;
    u32 count;

    if (block == 0) {
        return 0;
    }

    record = HOST(block->records_04);
    count = block->count_00;
    do {
        if (record->key_04 == key) {
            result->block_00 = block;
            result->record_04 = record;
            result->value_08 = HOST(record->value_38);
            return 1;
        }
        count--;
        record++;
    } while (count != 0);

    result->block_00 = 0;
    result->record_04 = 0;
    result->value_08 = 0;
    return 0;
}

/* --- 0x801094C8: the object spawned for a field record key --- */

/*
 * Departure from the decomp: the registry node has its host layout (field_lookup.h), whose link follows
 * the name at the host offset. field_data_find_record returns the record's object as a host
 * pointer.
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/field_lookup.h).
 *
 * Searches every registered file in list order for the record with this key and
 * returns its object slot (+0x38), or 0.
 */

void *field_record_spawned_object(u32 key)
{
    LookupNode *node;
    void *value;
    LookupResult result;

    value = 0;
    node = field_data_registry;
    while (node != 0) {
        if (field_data_find_record(key, node->block_04, &result) == 1) {
            value = result.value_08;
            break;
        }
        node = node->next_30;
    }
    return value;
}

/* --- 0x8010953C: drop a field data file's registry node and rebuild the record index --- */

/*
 * Departure from the decomp: the node has the registry's host layout
 * (field_lookup.h); the file keeps its retail layout, so its records word is a guest
 * address (guest.h, model_data.h), and the index's slots hold the records' guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/field_lookup.h); Decision 0008.
 *
 * Unlinks and frees the node holding `target` and counts it down in field_data_registry_count.
 * Then, when the index exists, clears it and stores every record of every
 * registered file at its key (keys below 0x10000; retail's do-while assumes at least
 * one record), and lets ship_shared_table_release_finished drop the index users whose records went away.
 */

void field_data_drop_node(FieldDataFindRecordLookupBlock *target)
{
    LookupNode *node;
    LookupNode **link;
    FieldDataFindRecordLookupBlock *block;
    u32 count;
    FieldDataDropNodeLookupRecord *record;
    u32 key;

    link = &field_data_registry;
    node = field_data_registry;
    while (node != 0) {
        if (node->block_04 == target) {
            *link = node->next_30;
            arena_free_list0_clone(node);
            field_data_registry_count--;
            break;
        }
        link = &node->next_30;
        node = node->next_30;
    }

    if (field_record_index != 0) {
        if (field_record_index != 0) {
            memset(field_record_index, 0, 0x40000);
        }
        node = field_data_registry;
        while (node != 0) {
            block = node->block_04;
            if (field_record_index != 0 && block != 0) {
                record = HOST(block->records_04);
                count = block->count_00;
                do {
                    key = record->key_04;
                    if (key < 0x10000U) {
                        field_record_index[key] = GUEST(record);
                    }
                    count--;
                    record++;
                } while (count != 0);
            }
            node = node->next_30;
        }
        ship_shared_table_release_finished();
    }
}

/* --- 0x8010961C: drop a field data file's registry node and rebuild the record index --- */

/*
 * Departure from the decomp: the node has the registry's host layout
 * (field_lookup.h); the file keeps its retail layout, so its records word is a guest
 * address (guest.h, model_data.h), and the index's slots hold the records' guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/field_lookup.h); Decision 0008.
 *
 * Unlinks and frees the node holding `target` and counts it down in field_data_registry_count.
 * Then, when the index exists, clears it and stores every record of every
 * registered file at its key (keys below 0x10000; retail's do-while assumes at least
 * one record), and lets ship_shared_table_release_finished drop the index users whose records went away.
 */

void field_data_drop_node_twin(FieldDataFindRecordLookupBlock *target)
{
    LookupNode *node;
    LookupNode **link;
    FieldDataFindRecordLookupBlock *block;
    u32 count;
    FieldDataDropNodeLookupRecord *record;
    u32 key;

    link = &field_data_registry;
    node = field_data_registry;
    while (node != 0) {
        if (node->block_04 == target) {
            *link = node->next_30;
            arena_free_list0_clone(node);
            field_data_registry_count--;
            break;
        }
        link = &node->next_30;
        node = node->next_30;
    }

    if (field_record_index != 0) {
        if (field_record_index != 0) {
            memset(field_record_index, 0, 0x40000);
        }
        node = field_data_registry;
        while (node != 0) {
            block = node->block_04;
            if (field_record_index != 0 && block != 0) {
                record = HOST(block->records_04);
                count = block->count_00;
                do {
                    key = record->key_04;
                    if (key < 0x10000U) {
                        field_record_index[key] = GUEST(record);
                    }
                    count--;
                    record++;
                } while (count != 0);
            }
            node = node->next_30;
        }
        ship_shared_table_release_finished();
    }
}

/* --- 0x801096FC: register a field data file in the lookup registry --- */

/*
 * Departure from the decomp: the node gets the registry's one host layout (field_lookup.h) and is
 * allocated at host size; retail allocates 0x34 bytes and this unit declares the
 * request word +0x08 as an int, while other units keep a pointer there.
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/field_lookup.h).
 *
 * Returns 0 when a node already has this id (other than 0x7FFF), this non-null file,
 * or this name; otherwise allocates a node, stores the name's basename (or an empty
 * name), the id, the file, a clear request word and the mode, pushes it on the list
 * head field_data_registry, counts it in field_data_registry_count and returns it.
 */

LookupNode *field_data_register(int mode, int id, void *value, const char *name) {
    LookupNode *node;

    node = field_data_registry;
    while (node != 0) {
        if ((node->id_00 == id && id != 0x7FFF) ||
            (node->block_04 == value && node->block_04 != 0)) {
            return 0;
        }
        if (name != 0) {
            if (fn_8025EF88(node->key_0C, name) == 0) {
                return 0;
            }
        }
        node = node->next_30;
    }

    node = arena_allocate_tracked(sizeof(LookupNode));
    if (name != 0) {
        ((void (*)(const char *, int, char *))file_path_join_or_split)(name, 0, node->key_0C);
    } else {
        node->key_0C[0] = 0;
    }
    node->id_00 = id;
    node->block_04 = value;
    node->pending_08 = 0;
    node->mode_2C = mode;
    node->next_30 = field_data_registry;
    field_data_registry = node;
    field_data_registry_count++;
    return node;
}

/* --- 0x801097F8: register a mode-1 lookup node (field_data_register) --- */

/*
 * Register a mode-1 lookup node (field_data_register). Retail leaves the new node in r3;
 * this void wrapper drops it.
 */
void field_data_register_mode1(void* first, void* second, void* third) {
    ((void (*)(int, void *, void *, void *))field_data_register)(1, first, second, third);
}

/* --- 0x80109830: register a mode-0 lookup node (field_data_register) --- */

/* Register a mode-0 lookup node (field_data_register); the node result is dropped. */
void field_data_register_mode0(void* first, void* second, void* third) {
    ((void (*)(int, void *, void *, void *))field_data_register)(0, first, second, third);
}

/* --- 0x80109868: drain the field data registry at shutdown --- */

/*
 * Departure from the decomp: the node has the registry's host layout (field_lookup.h); the files
 * keep their retail layout, so their records word is a guest address (guest.h,
 * model_data.h), and the index's slots hold the records' guest addresses. Retail
 * reads the new head without a null check after removing the last node (low memory
 * on the console), and writes the owner search result unchecked: the head is
 * re-checked and a missing owner skipped.
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/field_lookup.h); "Retail bugs the port must handle" (field_data_registry_drain);
 * Decision 0008.
 *
 * While the list is not empty: an unnamed or mode-1 head with a file has that
 * file's node unlinked and freed (counted down), and the index, when it exists,
 * cleared and rebuilt from every remaining file (ship_shared_table_release_finished then drops stale
 * users). An unnamed head with a non-zero mode is skipped (retail spins on one
 * without a file). A head with a file has its pending request's result cleared from
 * the node holding that result, then the file is torn down (field_data_teardown, which
 * unlinks it); a head without one has its request cancelled (file_request_cancel_owner) and is
 * popped and freed. Finally the count is cleared and the index zeroed.
 */

static inline LookupNode *find_node(void *block)
{
    LookupNode *node;

    node = field_data_registry;
    while (node != 0) {
        if (node->block_04 == block) {
            return node;
        }
        node = node->next_30;
    }
    return 0;
}

void field_data_registry_drain(void)
{
    LookupNode **link;
    LookupNode *cursor;
    u32 count;
    LookupEntry *entry;
    u32 selector;

    while (field_data_registry != 0) {
        LookupNode *node;

        node = field_data_registry;
        /* Unnamed or mode-1 head: unlink and free it, then rebuild the index. */
        if (node->key_0C[0] == 0 || node->mode_2C == 1) {
            FieldDataRegistryDrainLookupBlock *block;

            block = node->block_04;
            if (block != 0) {
                link = &field_data_registry;
                cursor = field_data_registry;
                while (cursor != 0) {
                    if (cursor->block_04 == block) {
                        *link = cursor->next_30;
                        arena_free_list0_clone(cursor);
                        field_data_registry_count--;
                        break;
                    }
                    link = &cursor->next_30;
                    cursor = cursor->next_30;
                }

                if (field_record_index != 0) {
                    /* 65536 record slots; the doubled null test is retail-visible. */
                    if (field_record_index != 0) memset(field_record_index, 0, 0x40000);
                    cursor = field_data_registry;
                    while (cursor != 0) {
                        FieldDataRegistryDrainLookupBlock *block = cursor->block_04;
                        if (field_record_index != 0 && block != 0) {
                            entry = HOST(block->entries_04);
                            count = block->count_00;
                            do {
                                selector = entry->selector_04;
                                if (selector < 0x10000U) {
                                    field_record_index[selector] = GUEST(entry);
                                }
                                count--;
                                entry++;
                            } while (count != 0);
                        }
                        cursor = cursor->next_30;
                    }
                    ship_shared_table_release_finished();
                }
            }
        }

        /* Retail reads the new head without a null check; it is null once the last node is gone. */
        if (field_data_registry == 0) {
            break;
        }
        if (field_data_registry->key_0C[0] == 0 &&
            field_data_registry->mode_2C != 0) {
            continue;
        }

        if (field_data_registry->block_04 != 0) {
            if (field_data_registry->pending_08 != 0) {
                LookupNode *owner_node;
                void *owner;

                /* A finished loader returns its block; clear the pending link of that block's node. */
                owner = file_request_take_result(field_data_registry->pending_08);
                if (owner != 0) {
                    owner_node = find_node(owner);
                    if (owner_node != 0) {
                        owner_node->pending_08 = 0;
                    }
                }
                field_data_registry->pending_08 = 0;
            }
            /* Tears down the block and unlinks its node. */
            field_data_teardown(field_data_registry->block_04);
        } else {
            if (field_data_registry->pending_08 != 0) {
                /* Block-less node: cancel its request, then pop and free it. */
                file_request_cancel_owner(field_data_registry->pending_08);
                field_data_registry->pending_08 = 0;
            }
            cursor = field_data_registry;
            field_data_registry = cursor->next_30;
            arena_free_list0_clone(cursor);
        }
    }

    field_data_registry_count = 0;
    if (field_record_index != 0) {
        memset(field_record_index, 0, 0x40000);
    }
}

/* --- 0x80109A4C: reset the field file table --- */

/*
 * field_data_table_reset: reset the field file table.
 *
 * Game: clears the two list words, restarts the request ids at 1000 and zeroes the 0x40000-byte
 *   table.
 * In: none.
 * Out: none.
 * Side effects: writes the table.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void field_data_table_reset(void) {
    (*(void * *)&field_data_registry) = 0;
    field_data_registry_count = 0;
    field_file_request_id = 1000;

    if ((*(void * *)&field_record_index) != 0) {
        memset((*(void * *)&field_record_index), 0, 0x40000);
    }
}

/* --- 0x80109A94: release a field data file by path --- */

static inline FieldDataReleasePathLookupNode *field_data_release_path_find_node(char *key) {
    FieldDataReleasePathLookupNode *node;

    node = (*(FieldDataReleasePathLookupNode * *)&field_data_registry);
    while (node != 0) {
        if (string_compare_no_case(key, node->key_0C) == 0) {
            return node;
        }
        node = node->next_30;
    }
    return 0;
}

static inline void remove_node(char *path) {
    FieldDataReleasePathLookupNode *node;
    FieldDataReleasePathLookupNode **link;

    link = &(*(FieldDataReleasePathLookupNode * *)&field_data_registry);
    node = (*(FieldDataReleasePathLookupNode * *)&field_data_registry);
    while (node != 0) {
        if (fn_8025EF88(node->key_0C, path) == 0) {
            *link = node->next_30;
            arena_free_list0_clone(node);
            field_data_registry_count--;
            break;
        }
        link = &node->next_30;
        node = node->next_30;
    }
}

void field_data_release_path(char *path) {
    char key[0x20];
    FieldDataReleasePathLookupNode *node;

    file_path_join_or_split(path, 0, key);
    node = field_data_release_path_find_node(key);
    if (node != 0) {
        if (node->block_04 != 0) {
            field_data_teardown(node->block_04);
            return;
        }

        if (node->pending_08 != 0) {
            file_request_cancel_owner(node->pending_08);
            node->pending_08 = 0;
        }

        remove_node(path);
    }
}

/* --- 0x80109B8C: tear down a field data file --- */

/*
 * Departure from the decomp: the node has the registry's host layout (field_lookup.h), its id an int; the file
 * keeps its retail layout, so its records word and each record's object slot
 * (+0x38) are guest addresses (guest.h, model_data.h), and the index's slots hold
 * the records' guest addresses. The object (a task) and its owner keep the views
 * the decomp declares.
 * Before the file is freed, the texture-scroll slots whose coordinate tables point
 * into it are freed and detached (detach_uv_slots: retail resets them later, into the
 * freed file).
 * Port rule: preserve retail ABI and data assumptions and "Retail bugs the port
 * must handle" (see the development notes and src/game/include/field_lookup.h); Decision 0008.
 *
 * For a non-null file: releases the light state's hold on it (light_area_release_file); frees
 * ground pool `id` unless the node's id is -1 or 0x7FFF (collision_pool_release); for every
 * record whose object is a live task (task_is_linked) with flag bit 0 that
 * task_release does not report, frees the task owner's +0x1BC resource
 * (collision_list_unlink, arena_free_list0); releases the file's textures (texture_cache_release_archive), frees the
 * file, unlinks and frees its node (counted down), and clears and rebuilds the
 * index from the remaining files (ship_shared_table_release_finished then drops stale users).
 */

static inline LookupNode *field_data_teardown_find_node(FieldDataRegistryDrainLookupBlock *block) {
    LookupNode *node;

    node = field_data_registry;
    while (node != 0) {
        if (node->block_04 == block) {
            return node;
        }
        node = node->next_30;
    }
    return 0;
}

static inline void release_entries(FieldDataRegistryDrainLookupBlock *block) {
    LookupOwner *owner;
    FieldDataTeardownLookupEntry *entry;
    LookupResource *resource;
    u32 count;

    count = block->count_00;
    entry = HOST(block->entries_04);
    while (count--) {
        resource = HOST(entry->resource_38);
        if (resource != 0 && task_is_linked(resource) != 0 &&
            (resource->active_18 & 1) != 0 &&
            task_release(resource) == 0) {
            owner = (LookupOwner *)resource->owner_24;
            if (owner->resource_1BC != 0) {
                collision_list_unlink(owner->resource_1BC);
                arena_free_list0(owner->resource_1BC);
                owner->resource_1BC = 0;
            }
        }
        entry++;
    }
}

static inline void field_data_teardown_remove_node(FieldDataRegistryDrainLookupBlock *block) {
    LookupNode **link;
    LookupNode *node;

    link = &field_data_registry;
    node = field_data_registry;
    while (node != 0) {
        if (node->block_04 == block) {
            *link = node->next_30;
            arena_free_list0_clone(node);
            field_data_registry_count--;
            break;
        }
        link = &node->next_30;
        node = node->next_30;
    }
}

/*
 * field_data_teardown: tears down a published field data file.
 *
 * Game: unloads a field model file, for example when an event script unloads a028ea07.mld
 *   (script_cmd_release_file -> field_data_unload_base_name -> field_data_release_path -> here) at frame 30937.
 * In: block (the registry node: its id and the file).
 * Out: nothing.
 * Side effects: releases the light state's hold (light_area_release_file), frees the ground pool for the id
 *   (unless -1 or 0x7FFF), frees the +0x1BC resource of each record's live task, frees and
 *   detaches the texture-scroll slots whose tables point into the file, releases its textures,
 *   frees the file and its node and rebuilds the index; with --map-objects, frees the block
 *   of an edited object list (skies_map_objects_release; decision 0026).
 * Confirmed: retail freed the file before the scroll slots' last user, so the field teardown
 *   wrote into freed memory; found under ASan with a free log and lldb, fixed in PR #46
 *   (the development notes).
 */
void field_data_teardown(FieldDataRegistryDrainLookupBlock *block) {
    LookupNode *node;
    LookupNode *cursor;
    FieldDataRegistryDrainLookupBlock *cursor_block;
    u32 count;
    FieldDataTeardownLookupEntry *entry;
    int selector;

    if (block == 0) {
        return;
    }

    light_area_release_file(block);
    node = field_data_teardown_find_node(block);
    if (node != 0) {
        selector = node->id_00;
    } else {
        selector = -1;
    }
    if (selector != -1 && selector != 0x7FFF) {
        collision_pool_release((unsigned short)selector);
    }

    release_entries(block);
    texture_cache_release_archive(block, 0);
    detach_uv_slots(block);
    arena_free_list0_clone(block);
    skies_map_objects_release(block); /* skies: --map-objects, the edited records' block */
    field_data_teardown_remove_node(block);

    if (field_record_index != 0) {
        if (field_record_index != 0) {
            memset(field_record_index, 0, 0x40000);
        }
        cursor = field_data_registry;
        while (cursor != 0) {
            cursor_block = cursor->block_04;
            if (field_record_index != 0 && cursor_block != 0) {
                entry = HOST(cursor_block->entries_04);
                count = cursor_block->count_00;
                do {
                    selector = entry->selector_04;
                    if (selector < 0x10000U) {
                        field_record_index[selector] = GUEST(entry);
                    }
                    entry++;
                    count--;
                } while (count != 0);
            }
            cursor = cursor->next_30;
        }
        ship_shared_table_release_finished();
    }
}

/* --- 0x80109D74: take a field data file's request result --- */

/*
 * Departure from the decomp: the registry node has its host layout (field_lookup.h): the request word this
 * unit clears as an int at +0x08 is the pending pointer, and the link follows the
 * name at the host offset.
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/field_lookup.h).
 *
 * Takes the request owner's result (file_request_take_result, which frees a finished owner);
 * when it is a file, clears the request word of the node that holds that file
 * (retail assumes there is one) and returns the file, otherwise 0.
 */

void *field_data_take_result(void *owner) {
    void *block;

    block = file_request_take_result(owner);
    if (block != 0) {
        find_node(block)->pending_08 = 0;
    }
    return block;
}

/* --- 0x80109DCC: publish a field data file when its read completes --- */

/*
 * Departure from the decomp: the request result has the file request queue's host layout
 * (request_queue.h) and the context is the id as a pointer-sized word; the registry
 * node has its host layout (field_lookup.h), whose name follows two pointers
 * instead of retail's +0x0C.
 * Port rule: preserve retail ABI and data assumptions (see the development notes,
 * src/game/include/request_queue.h and src/game/include/field_lookup.h).
 *
 * Registers the model file's textures and relocates it (model_load_register_textures, which puts the
 * file into host order first: model_data.h) and stores the result back into the
 * request result. Then publishes it: unless the id is 0x7FFF it wires the file's
 * ground links into ground pool `id` (ground_links_wire), spawns the objects its records
 * define (field_data_spawn_objects), marks their generation (light_area_mark_file), and stores the file in
 * the registry node named by the path's basename. Retail assumes the node exists.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 *
 * The port's addition (decision 0026, docs/map-objects.md): with --map-objects, a file
 * whose object list a map file edits is first pointed at the edited records
 * (skies_map_objects_publish). Without the option nothing changes.
 */

static inline LookupNode *field_data_publish_read_find_node(char *key) {
    LookupNode *node = field_data_registry;

    while (node != 0) {
        if (string_compare_no_case(key, node->key_0C) == 0) {
            return node;
        }
        node = node->next_30;
    }
    return 0;
}

static inline void publish_block(void *block, char *path, int value_wide) {
    u16 value = (u16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    char key[0x20];

    skies_map_objects_publish(block); /* skies: --map-objects, before anything walks the records */
    if (value != 0x7FFF) {
        ground_links_wire(value, block);
    }
    field_data_spawn_objects(block);
    light_area_mark_file(block);
    file_path_join_or_split(path, 0, key);
    field_data_publish_read_find_node(key)->block_04 = block;
}

void field_data_publish_read(void *context, RequestResult *request) {
    u16 value = (u16)(__UINTPTR_TYPE__)context;

    request->buffer_04 = model_load_register_textures(request->buffer_04);
    publish_block(request->buffer_04, (char *)request->handle_00, value);
}

/* --- 0x80109E7C: request a field data file and register it --- */

/*
 * Departure from the decomp: the node has the registry's host layout (field_lookup.h), so the request
 * owner goes into its pending word, which retail's padding puts at +0x08 and the
 * host layout at the second pointer.
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/field_lookup.h).
 *
 * Narrows the id to 16 bits, registers a mode-0 node for the path with no file
 * (field_data_register; retail assumes it is new), queues the read with the publish
 * callback field_data_publish_read and the id as its context (file_request_queue_read_with_callback), and stores and
 * returns the request owner's handle.
 */

void *field_data_request(char *path, int value) {
    LookupNode *request;

    request = field_data_register(0, (u16)value, 0, path);
    request->pending_08 = file_request_queue_read_with_callback(path, field_data_publish_read, (void *)(__UINTPTR_TYPE__)(u16)value);
    return request->pending_08;
}

/* --- 0x80109EEC: publish a field data file already in memory --- */

/*
 * Departure from the decomp: the registry node has its host layout (field_lookup.h), whose name
 * follows two pointers instead of retail's +0x0C.
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/field_lookup.h).
 *
 * Unless the id's low 16 bits are 0x7FFF it wires the file's ground links into
 * ground pool `value` (ground_links_wire); then spawns the objects its records define
 * (field_data_spawn_objects), marks their generation (light_area_mark_file), stores the file in the
 * registry node named by the path's basename (retail assumes it exists) and returns
 * the file.
 *
 * The port's addition (decision 0026, docs/map-objects.md): with --map-objects, a file
 * whose object list a map file edits is first pointed at the edited records
 * (skies_map_objects_publish). Without the option nothing changes.
 */

static inline LookupNode *field_data_publish_memory_find_node(char *key) {
    LookupNode *node;

    node = field_data_registry;
    while (node != 0) {
        if (string_compare_no_case(key, node->key_0C) == 0) {
            return node;
        }
        node = node->next_30;
    }
    return 0;
}

void *field_data_publish_memory(void *block, char *path, int value) {
    char key[0x20];

    skies_map_objects_publish(block); /* skies: --map-objects, before anything walks the records */
    if ((u16)value != 0x7FFF) {
        ground_links_wire(value, block);
    }
    field_data_spawn_objects(block);
    light_area_mark_file(block);
    file_path_join_or_split(path, 0, key);
    field_data_publish_memory_find_node(key)->block_04 = block;
    return block;
}

/* --- 0x80109F90: load and publish a field data file synchronously --- */

/*
 * Departure from the decomp: the registry node has its host layout (field_lookup.h), whose
 * name follows two pointers instead of retail's +0x0C.
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/field_lookup.h).
 *
 * Registers a mode-0 node for the path (field_data_register), resolves the path (prefixing
 * the field directory field_directory through lookup_block_path_format when file_exists_on_disc finds no
 * directory in it), loads the model file whole (model_load_with_textures, which registers its
 * textures and relocates it) and publishes it as field_data_publish_memory does, returning it.
 *
 * The port's addition (decision 0026, docs/map-objects.md): with --map-objects, a file
 * whose object list a map file edits is first pointed at the edited records
 * (skies_map_objects_publish). Without the option nothing changes.
 */

static inline LookupNode *field_data_load_sync_find_node(char *key) {
    LookupNode *node;

    node = field_data_registry;
    while (node != 0) {
        if (string_compare_no_case(key, node->key_0C) == 0) {
            return node;
        }
        node = node->next_30;
    }
    return 0;
}

static inline void *load_lookup_block(char *path, int value)
{
    char resolved_path[0x40];
    char key[0x20];
    void *block;

    field_data_register(0, (u16)value, 0, path);
    if (file_exists_on_disc(path) == 0) {
        fn_8025CB24(resolved_path, lookup_block_path_format, field_directory);
    } else {
        fn_8025F120(resolved_path, path);
    }
    block = model_load_with_textures(resolved_path);

    skies_map_objects_publish(block); /* skies: --map-objects, before anything walks the records */
    if ((u16)value != 0x7FFF) {
        ground_links_wire(value, block);
    }
    field_data_spawn_objects(block);
    light_area_mark_file(block);
    file_path_join_or_split(path, 0, key);
    field_data_load_sync_find_node(key)->block_04 = block;
    return block;
}

void *field_data_load_sync(char *path, int value)
{
    return load_lookup_block(path, value);
}

/* --- 0x8010A094: free the lookup index table field_record_index and clear the pointer --- */

/* Free the lookup index table field_record_index and clear the pointer. */
void field_index_free(void) {
    arena_free_list0_clone((*(void* *)&field_record_index));
    (*(void* *)&field_record_index) = 0;
}

/* --- 0x8010A0C0: allocate and fill the field record index --- */

/*
 * Departure from the decomp: the index keeps retail's 0x10000 four-byte slots, each holding a record's
 * guest address (guest.h; field_lookup.h); the registry node has its host layout;
 * the files keep their retail layout, so their records word is a guest address
 * (model_data.h).
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/field_lookup.h); Decision 0008.
 *
 * Allocates the 0x40000-byte index (arena_allocate_counted_flagged_list0(1, ...)) into field_record_index; when
 * that succeeds, clears it, stores every record of every registered file at its key
 * (keys below 0x10000; retail's do-while assumes at least one record), and lets
 * ship_shared_table_release_finished drop the index users whose records went away.
 */

void field_index_allocate(void) {
    GuestPtr *table;
    LookupNode *node;
    FieldDataFindRecordLookupBlock *block;
    u32 count;
    FieldIndexAllocateLookupRecord *record;
    u32 key;

    table = arena_allocate_counted_flagged_list0(1, 0x40000);
    field_record_index = table;
    if (table != 0) {
        if (table != 0) {
            memset(table, 0, 0x40000);
        }

        node = field_data_registry;
        while (node != 0) {
            block = node->block_04;
            if (field_record_index != 0 && block != 0) {
                record = HOST(block->records_04);
                count = block->count_00;
                /* do-while: a block with count 0 would underflow. */
                do {
                    key = record->key_04;
                    if (key < 0x10000U) {
                        field_record_index[key] = GUEST(record);
                    }
                    count--;
                    record++;
                } while (count != 0);
            }
            node = node->next_30;
        }

        ship_shared_table_release_finished();
    }
}

/* --- 0x8010A164: the object spawned for a field record key --- */

/*
 * Departure from the decomp: the index slots and the record's object slot (+0x38) are guest addresses
 * (guest.h; field_lookup.h), converted when read; the registry node has its host
 * layout. field_data_find_record's result is three host pointers, so the object follows two
 * pointers rather than retail's 8 bytes of padding.
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/field_lookup.h); Decision 0008.
 *
 * Fast path: with the index and a key below 0x10000, the indexed record's object, if
 * any, is returned. Otherwise searches every registered file in list order
 * (field_data_find_record) and returns the found record's object, or 0.
 */

void *field_index_spawned_object(u32 key) {
    void *value;
    GuestPtr *table;
    FieldIndexSpawnedObjectLookupRecord *record;
    LookupNode *node;
    LookupResult result;

    value = 0;
    table = field_record_index;
    if (table != 0 && key < 0x10000U) {
        record = HOST(table[key]);
        if (record != 0) {
            value = HOST(record->value_38);
        }
        if (value != 0) {
            return value;
        }
    }

    node = field_data_registry;
    value = 0;
    while (node != 0) {
        if (field_data_find_record(key, node->block_04, &result) == 1) {
            value = result.value_08;
            break;
        }
        node = node->next_30;
    }

    return value;
}

/* --- 0x8010A214: a field record by key from the index --- */

/*
 * Departure from the decomp: the index slots hold the records' guest addresses (guest.h; field_lookup.h),
 * converted to the record's host address when read.
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/field_lookup.h); Decision 0008.
 *
 * Returns the record in slot `key`, or 0 when there is no index or the key is 0x10000
 * or more.
 */

void *field_index_get(u32 key) {
    GuestPtr *table;

    table = field_record_index;
    if (table != 0 && key < 0x10000U) {
        return HOST(table[key]);
    }

    return 0;
}

/* --- 0x8010A240: store a field record in the index --- */

/*
 * Departure from the decomp: the
 * index slots hold the records' guest addresses (guest.h; field_lookup.h).
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/field_lookup.h); Decision 0008.
 *
 * With the index present and the record's key (+0x04, signed) in 0..0xFFFF, stores
 * the record at its key; otherwise does nothing.
 */

/* Store a record in the lookup index at its key (0 <= key < 0x10000). */
void field_index_store(FieldIndexStoreLookupRecord *record) {
    GuestPtr *table;
    s32 key;

    table = field_record_index;
    if (table == 0) {
        return;
    }

    key = record->key_04;
    if (key < 0) {
        return;
    }
    if (key >= 0x10000) {
        return;
    }

    table[key] = GUEST(record);
}

/* --- 0x8010A270: number of entries of the warp menu --- */

/* Return the constant 0x9E (158); route_warp_menu uses it as the route_names entry count. */
/*
 * warp_menu_entry_count: number of entries of the warp menu.
 *
 * Game: 158; the debug warp menu scans route_names with it.
 * In: none.
 * Out: 158.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int warp_menu_entry_count(void) {
    return 0x9e;
}

/* --- 0x8010A278: spawn the objects a published field data file defines --- */

/*
 * Departure from the decomp: the file keeps its retail layout (model_data.h), so its records
 * word and each record's parameter list (+0x10), chunk list (+0x18) and object slot
 * (+0x38) are guest addresses (guest.h). The three spawn parents task_layer5/90/94
 * are pointers (the decomp declares them u32), and so are the spawned tasks this
 * unit keeps in its scratch list, which is allocated at host size (retail: 12 bytes
 * per record, two of them task words).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Pass 1, per record: clears its object slot, narrows its key to 16 bits, indexes it
 * (field_index_store). A record whose chunk list and parameter list are non-empty and
 * whose first chunk is set is queued, and spawned at once under task_layer3 when
 * its first parameter (the owner key) is -1 or its own key. Other records spawn at
 * once: "sb_ship"/"sb_enemy" under window_task_layer, other "sb_" names under
 * task_layer3, keys 0xC3B4..0xC737 (the player range) under task_layer5, the rest
 * under window_task_layer. Pass 2 repeats until every queued record has spawned: one
 * whose owner has spawned spawns under the owner's task (with the record's id word
 * as the selector, as retail passes it); one whose owner is not queued spawns under
 * task_layer3. The scratch list is freed.
 */

static inline FieldDataSpawnObjectsItem *field_data_spawn_objects_find(FieldDataSpawnObjectsItem *item, s32 count, u32 key)
{
    while (count-- > 0) {
        if (key == (u16)item->entry_04->id_04) {
            return item;
        }
        item++;
    }
    return 0;
}

void field_data_spawn_objects(FieldDataSpawnObjectsTable *table)
{
    FieldDataSpawnObjectsItem *list;
    FieldDataSpawnObjectsItem *item;
    FieldDataSpawnObjectsEntry *entry;
    s32 count;
    s32 i;
    s32 resolved;
    s32 matched;
    s32 n;
    FieldDataSpawnObjectsItem *match;
    FieldDataSpawnObjectsRef *target;
    FieldDataSpawnObjectsSource *source;
    s32 handled;

    count = table->count_00;
    list = arena_allocate_tracked(count * sizeof(FieldDataSpawnObjectsItem));
    if (list == 0) {
        return;
    }
    entry = HOST(table->entries_04);
    item = list;
    matched = 0;
    resolved = 0;
    for (i = 0; i < count; entry++, i++) {
        entry->field_38 = 0;
        entry->id_04 = (u16)entry->id_04;
        field_index_store(entry);
        target = HOST(entry->target_18);
        handled = 0;
        source = HOST(entry->source_10);
        if (target->first_00 != 0 && source->first_00 != 0 && target->second_04 != 0) {
            item->parent_00 = 0;
            item->entry_04 = entry;
            if (source->owner_04 == -1 || source->owner_04 == entry->id_04) {
                item->object_08 = route_script_spawn_new(task_layer3, i, table);
                resolved++;
            } else {
                item->object_08 = 0;
            }
            handled = 1;
            item++;
            matched++;
        }
        if (handled == 0) {
            if (fn_8025EF48(entry->name_24, "sb_", 3) == 0) {
                if (fn_8025EF48(entry->name_24, "sb_ship", 7) == 0 || fn_8025EF48(entry->name_24, "sb_enemy", 8) == 0) {
                    route_script_spawn_new(window_task_layer, i, table);
                } else if (fn_8025EF48(entry->name_24, "sb_geff", 7) == 0) {
                    route_script_spawn_new(task_layer3, i, table);
                } else {
                    route_script_spawn_new(task_layer3, i, table);
                }
            } else if (entry->id_04 >= 0xC3B4 && entry->id_04 <= 0xC737) {
                route_script_spawn_new(task_layer5, i, table);
            } else {
                route_script_spawn_new(window_task_layer, i, table);
            }
        }
    }
    if (matched != resolved) {
        do {
        for (item = list, n = matched; n > 0; item++, n--) {
            entry = item->entry_04;
            source = HOST(entry->source_10);
            if (item->object_08 == 0) {
                match = field_data_spawn_objects_find(list, matched, (u16)source->owner_04);
                if (match != 0) {
                    if (match->object_08 != 0) {
                        item->parent_00 = match->object_08;
                        item->object_08 = route_script_spawn_new(match->object_08, entry->handle_00, table);
                        resolved++;
                    }
                } else {
                    item->object_08 = route_script_spawn_new(task_layer3, entry->handle_00, table);
                    resolved++;
                }
            }
        }
        } while (resolved != matched);
    }
    arena_free_list0_clone(list);
}

/* --- 0x8010A530: route callback 13 installed by the "modifi"/"modifi2" handlers --- */

/*
 * Route callback 13 installed by the "modifi"/"modifi2" handlers: copy the motion
 * frame (+0x18C), rate (+0x190) and motion pointer (+0xE8) from src.
 */
s32 modifi_callback13(ModifiCallback13Obj *obj, FieldActor *src) {
    obj->record_24->frame = src->frame;
    obj->record_24->step_190 = src->step_190;
    obj->record_24->current_E8 = src->current_E8;
    return 0;
}
