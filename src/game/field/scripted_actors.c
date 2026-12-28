/*
 * scripted_actors: scripted actors that follow the player across map cells, and platform actors.
 */

#include "guest.h"
#include "ground_pool.h"
#include "vec3f.h"
#include "field_actor.h"
#include "njobject.h"

typedef signed int s32;

typedef unsigned int u32;
typedef signed char s8;
typedef unsigned char u8;
typedef float f32;
typedef double f64;
typedef unsigned short u16;

typedef struct ProximityEventObjectTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x06];
    f32 field_20;
    FieldActor *route_24;
} ProximityEventObjectTaskTask;

typedef struct ProximityEventObjectTaskVec3i {
    s32 x;
    s32 y;
    s32 z;
} ProximityEventObjectTaskVec3i;

typedef struct ProximityEventObjectTaskGate {
    s32 value_00;
} ProximityEventObjectTaskGate;

typedef struct ProximityEventObjectTaskControllerData {
    u32 id_00;
    u8 pad_04[0x20];
    s32 value_24;
    f32 x_28;
    f32 y_2C;
    s32 dx_30;
    s32 dy_34;
    s32 dz_38;
    s32 flag_3C;
    f32 min_distance_40;
    f32 max_distance_44;
} ProximityEventObjectTaskControllerData;

typedef struct ProximityEventObjectTaskController {
    u8 pad_00[0x10];
    unsigned int data_10 /* guest address: ProximityEventObjectTaskControllerData * */;
    u8 pad_14[0x08];
    unsigned int data_1C /* guest address: ProximityEventObjectTaskList * */;
} ProximityEventObjectTaskController;

typedef struct ProximityEventObjectTaskList {
    s32 count_00;
    u8 pad_04[0x04];
    s32 value_08;
} ProximityEventObjectTaskList;

typedef struct FadedScriptedActorTaskRoute FadedScriptedActorTaskRoute;
typedef struct FadedScriptedActorTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x06];
    f32 field_20;
    FadedScriptedActorTaskRoute *route_24;
} FadedScriptedActorTaskTask;

typedef struct FadedScriptedActorTaskController {
    u8 pad_00[0x10];
    GuestPtr data_10;
    u8 pad_14[0x08];
    GuestPtr data_1C;
} FadedScriptedActorTaskController;

typedef struct FadedScriptedActorTaskRoute {
    u8 pad_00[0x08];
    s32 field_08;
    f32 field_0C;
    f32 field_10;
    u8 pad_14[0x08];
    f32 field_1C;
    u8 pad_20[0x18];
    f32 x_38;
    f32 y_3C;
    f32 z_40;
    s32 route44;
    s32 route48;
    s32 route4C;
    u8 pad_50[0x94];
    GuestPtr object_E4;
    u8 pad_E8[0x04];
    s32 field_EC;
    u8 pad_F0[0x10];
    GuestPtr object_100;
    f32 backup_x_104;
    f32 backup_y_108;
    f32 backup_z_10C;
    u8 pad_110[0x5A];
    u8 byte_16A;
    u8 byte_16B;
    u8 pad_16C[0x50];
    GuestPtr resource_1BC;
    u8 pad_1C0[0x08];
    GuestPtr controller_1C8;
    u8 pad_1CC[0x20];
    s8 value_1EC;
    u8 pad_1ED[0x1F];
    s32 value_20C;
    u8 pad_210[0x50];
    GuestPtr gate_260;
} FadedScriptedActorTaskRoute;

typedef struct FadedSortedScriptedActorTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x06];
    f32 field_20;
    void *route_24;
} FadedSortedScriptedActorTaskTask;

typedef struct FadedSortedScriptedActorTaskResource {
    u32 state_00;
    u8 pad_04[0x10];
    s32 flags_14;
    u8 pad_18[0x0C];
    s32 field_24;
    f32 field_28;
    f32 field_2C;
    s32 field_30;
    s32 field_34;
    s32 field_38;
    s32 field_3C;
    f32 field_40;
    f32 field_44;
} FadedSortedScriptedActorTaskResource;

typedef struct FadedSortedScriptedActorTaskConfig {
    s32 state_00;
    s32 value_04;
    s32 value_08;
} FadedSortedScriptedActorTaskConfig;

typedef struct FadedSortedScriptedActorTaskMotion {
    u8 pad_00[0x10];
    GuestPtr resource_10;
    u8 pad_14[0x08];
    GuestPtr resource_1C;
} FadedSortedScriptedActorTaskMotion;

typedef struct FadedSortedScriptedActorTaskRoute {
    u8 pad_00[0x08];
    s32 field_08;
    f32 field_0C;
    f32 field_10;
    u8 pad_14[0x08];
    f32 field_1C;
    u8 pad_20[0x18];
    f32 x_38;
    f32 y_3C;
    f32 z_40;
    s32 field_44;
    s32 field_48;
    s32 field_4C;
    u8 pad_50[0x94];
    GuestPtr field_E4;
    u8 pad_E8[0x04];
    s32 field_EC;
    u8 pad_F0[0x10];
    GuestPtr resource_100;
    f32 x_104;
    f32 y_108;
    f32 z_10C;
    u8 pad_110[0x5A];
    u8 byte_16A;
    u8 byte_16B;
    u8 pad_16C[0x0E];
    u16 type_17A;
    u8 pad_17C[0x40];
    GuestPtr resource_1BC;
    u8 pad_1C0[0x08];
    GuestPtr motion_1C8;
    u8 pad_1CC[0x20];
    s8 state_1EC;
    u8 pad_1ED[0x1F];
    s32 field_20C;
    u8 pad_210[0x50];
    GuestPtr gate_260;
} FadedSortedScriptedActorTaskRoute;

typedef struct CuedScriptedActorTaskEntry {
    u32 count;
    s32 id;
    s32 value_08;
    s32 value_0C;
    s32 value_10;
    u32 flags_14;
    u8 pad_18[0x0C];
    u32 resource;
    f32 speed;
    union {
        f32 turn;
        s32 flags;
    } turn_or_flags;
    s32 value_30;
    s32 value_34;
    s32 value_38;
    s32 event;
    u8 pad_40[0x10];
    s32 value_50;
} CuedScriptedActorTaskEntry;

typedef struct CuedScriptedActorTaskSub {
    s32 count;
    u8 pad_04[0x04];
    s32 value;
} CuedScriptedActorTaskSub;

typedef struct CuedScriptedActorTaskController {
    u8 pad_00[0x10];
    GuestPtr entry;
    u8 pad_14[0x08];
    GuestPtr sub;
} CuedScriptedActorTaskController;

typedef struct CuedScriptedActorTaskGate {
    s32 value;
} CuedScriptedActorTaskGate;

typedef struct CuedScriptedActorTaskRoute {
    u8 pad_00[0x0C];
    f32 field_0C;
    f32 field_10;
    u8 pad_14[0x18];
    s32 field_2C;
    u8 pad_30[0x08];
    f32 x;
    f32 y;
    f32 z;
    u8 pad_44[0xA0];
    GuestPtr resource_E4;
    u8 pad_E8[0x04];
    s32 state_0EC;
    u8 pad_0F0[0x10];
    GuestPtr resource_100;
    f32 base_x;
    f32 base_y;
    f32 base_z;
    u8 pad_110[0x5A];
    u8 grid_x;
    u8 grid_z;
    u8 pad_16C[0x0A];
    u16 flags_176;
    u8 pad_178[0x02];
    u16 type_17A;
    u8 pad_17C[0x40];
    GuestPtr resource_1BC;
    u8 pad_1C0[0x08];
    GuestPtr controller_1C8;
    u8 pad_1CC[0x20];
    s8 active_1EC;
    u8 pad_1ED[0x0F];
    u8 pad_1FC[0x10];
    s32 state_20C;
    u8 pad_210[0x50];
    GuestPtr gate_260;
} CuedScriptedActorTaskRoute;

typedef struct CuedScriptedActorTaskTask {
    u8 pad_00[0x19];
    u8 state;
    u8 pad_1A[0x06];
    f32 value;
    CuedScriptedActorTaskRoute *route;
} CuedScriptedActorTaskTask;

typedef struct PlatformActorTaskRoute PlatformActorTaskRoute;
typedef struct PlatformActorTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    PlatformActorTaskRoute *route_24;
} PlatformActorTaskTask;

typedef struct PlatformActorTaskResource {
    u8 pad_00[0x06];
    u16 flags_06;
    u8 pad_08[0x14];
    GuestPtr route_1C;
    u8 pad_20[0x04];
    GuestPtr route_24;
    u8 pad_28[0x08];
    f32 x_30;
    f32 x_34;
    f32 x_38;
} PlatformActorTaskResource;

typedef struct PlatformActorTaskList {
    s32 count_00;
    s32 id_04;
} PlatformActorTaskList;

typedef struct PlatformActorTaskController {
    u8 pad_00[0x04];
    s32 id_04;
    u8 pad_08[0x08];
    GuestPtr list_10;
} PlatformActorTaskController;

typedef struct PlatformActorTaskRoute {
    u8 pad_00[0x38];
    f32 x_38;
    f32 x_3C;
    f32 x_40;
    u8 pad_44[0xA0];
    GuestPtr resource_1E4;
    u8 pad_E8[0xCC];
    GuestPtr resource_1B4;
    u8 pad_1B8[0x10];
    GuestPtr controller_1C8;
    u8 pad_1CC[0x90];
    GuestPtr resource_25C;
} PlatformActorTaskRoute;

_Static_assert(__builtin_offsetof(FadedScriptedActorTaskTask, state_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(FadedScriptedActorTaskTask, field_20) == 0x20, "task priority is +0x20 (task.h)");
_Static_assert(__builtin_offsetof(FadedScriptedActorTaskTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(FadedScriptedActorTaskController, data_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(FadedScriptedActorTaskController, data_1C) == 0x1C, "record +0x1C list is retail +0x1C");
_Static_assert(__builtin_offsetof(FadedScriptedActorTaskRoute, object_E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(FadedScriptedActorTaskRoute, field_EC) == 0x0EC, "actor +0xEC keeps its retail offset");
_Static_assert(__builtin_offsetof(FadedScriptedActorTaskRoute, object_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(FadedScriptedActorTaskRoute, resource_1BC) == 0x1BC, "actor descriptor slot is retail +0x1BC");
_Static_assert(__builtin_offsetof(FadedScriptedActorTaskRoute, controller_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(FadedScriptedActorTaskRoute, gate_260) == 0x260, "actor gate slot is retail +0x260");
_Static_assert(sizeof(FadedScriptedActorTaskRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(FadedSortedScriptedActorTaskTask, state_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(FadedSortedScriptedActorTaskTask, field_20) == 0x20, "task priority is +0x20 (task.h)");
_Static_assert(__builtin_offsetof(FadedSortedScriptedActorTaskTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(FadedSortedScriptedActorTaskMotion, resource_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(FadedSortedScriptedActorTaskMotion, resource_1C) == 0x1C, "record +0x1C list is retail +0x1C");
_Static_assert(__builtin_offsetof(FadedSortedScriptedActorTaskRoute, field_E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(FadedSortedScriptedActorTaskRoute, field_EC) == 0x0EC, "actor +0xEC keeps its retail offset");
_Static_assert(__builtin_offsetof(FadedSortedScriptedActorTaskRoute, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(FadedSortedScriptedActorTaskRoute, resource_1BC) == 0x1BC, "actor descriptor slot is retail +0x1BC");
_Static_assert(__builtin_offsetof(FadedSortedScriptedActorTaskRoute, motion_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(FadedSortedScriptedActorTaskRoute, gate_260) == 0x260, "actor gate slot is retail +0x260");
_Static_assert(sizeof(FadedSortedScriptedActorTaskRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(CuedScriptedActorTaskEntry, resource) == 0x24, "parameter word 8 is retail +0x24");
_Static_assert(__builtin_offsetof(CuedScriptedActorTaskEntry, event) == 0x3C, "parameter word 15 is retail +0x3C");
_Static_assert(__builtin_offsetof(CuedScriptedActorTaskEntry, value_50) == 0x50, "parameter word 20 is retail +0x50");
_Static_assert(__builtin_offsetof(CuedScriptedActorTaskController, entry) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(CuedScriptedActorTaskController, sub) == 0x1C, "record +0x1C list is retail +0x1C");
_Static_assert(__builtin_offsetof(CuedScriptedActorTaskRoute, resource_E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(CuedScriptedActorTaskRoute, state_0EC) == 0x0EC, "actor +0xEC keeps its retail offset");
_Static_assert(__builtin_offsetof(CuedScriptedActorTaskRoute, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(CuedScriptedActorTaskRoute, resource_1BC) == 0x1BC, "actor descriptor slot is retail +0x1BC");
_Static_assert(__builtin_offsetof(CuedScriptedActorTaskRoute, controller_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(CuedScriptedActorTaskRoute, gate_260) == 0x260, "actor gate slot is retail +0x260");
_Static_assert(sizeof(CuedScriptedActorTaskRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(CuedScriptedActorTaskRoute, flags_176) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(CuedScriptedActorTaskRoute, state_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(CuedScriptedActorTaskTask, state) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(CuedScriptedActorTaskTask, value) == 0x20, "task priority is +0x20 (task.h)");
_Static_assert(__builtin_offsetof(CuedScriptedActorTaskTask, route) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(PlatformActorTaskResource, flags_06) == __builtin_offsetof(SkiesGroundNode, flags_06), "pool node flags are retail +0x06");
_Static_assert(__builtin_offsetof(PlatformActorTaskResource, route_1C) == __builtin_offsetof(SkiesGroundNode, position_1C), "pool node position pointer is retail +0x1C");
_Static_assert(__builtin_offsetof(PlatformActorTaskResource, route_24) == __builtin_offsetof(SkiesGroundNode, rotation_24), "pool node rotation pointer is retail +0x24");
_Static_assert(__builtin_offsetof(PlatformActorTaskResource, x_30) == __builtin_offsetof(SkiesGroundNode, position_30), "pool node position cache is retail +0x30");
_Static_assert(sizeof(PlatformActorTaskResource) <= sizeof(SkiesGroundNode), "pool nodes are 0x90 bytes");
_Static_assert(__builtin_offsetof(PlatformActorTaskController, list_10) == 0x010, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(PlatformActorTaskTask, state_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(PlatformActorTaskTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(PlatformActorTaskRoute, resource_1E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(PlatformActorTaskRoute, resource_1B4) == 0x1B4, "actor attached resource slot is retail +0x1B4");
_Static_assert(__builtin_offsetof(PlatformActorTaskRoute, controller_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(PlatformActorTaskRoute, resource_25C) == 0x25C, "actor allocation slot is retail +0x25C");
_Static_assert(sizeof(PlatformActorTaskRoute) <= 0x270, "the actor payload is 0x270 bytes");

extern char faded_sorted_scripted_actor_message[];
extern const char faded_scripted_actor_message[];
extern const char cued_scripted_actor_message[];
extern unsigned int event_flag_bits[];
extern unsigned char live_camera[];
extern f32 fog_near;
extern f32 fog_far;
extern s32 player_ship_placed;
extern s32 player_input_diverted;
extern FieldActor *player_actor;
extern f32 view_near;

extern void texcoord_scroll_tree(void *object, s32 x, s32 z);
extern void grid_cell_centre(const Vec3f *input, Vec3f *output);
extern void world_cell_centre_position(const ProximityEventObjectTaskVec3i *input, Vec3f *output);
extern void grid_cell_steps(const Vec3f *input, ProximityEventObjectTaskVec3i *output);
extern void route_task_release_models(PlatformActorTaskTask *task);
extern void object_textures_register(PlatformActorTaskRoute *route);
extern s32 fade_layer_object_shown(PlatformActorTaskRoute *route);
extern void sound_category_nearest_distance(s32 category, f32 distance);
extern void route_task_release(ProximityEventObjectTaskTask *task);
extern s32 script_actor_step(FieldActor *route);
extern void actor_script_state_free(FieldActor *route);
extern void actor_script_state_create(ProximityEventObjectTaskTask *task);
extern void actor_poll_sync_record(FieldActor *route);
extern void clip_planes_pop(void);
extern void clip_planes_push(void);
extern void debug_print_compiled_out(const char *message, ...);
extern void route_object_draw_with_textures(FieldActor *route);
extern void collision_list_unlink(void *resource);
extern void collision_sorted_node_insert(void *resource);
extern void pool_resource_set_matrices(PlatformActorTaskResource *resource);
extern void pool_resource_moved(PlatformActorTaskResource *resource);
extern void resource_carry_point_two(void *first, void *second, PlatformActorTaskResource *transform);
extern PlatformActorTaskResource *collision_resource_find(u16 first, u16 second);
extern void texture_cache_release_list(void *object, s32 value);
extern void texture_cache_register_list(void *object);
extern void render_matrix_transform_point(s32, const Vec3f *, Vec3f *);
extern void view_set_near_far(f32, f32);
extern int skies_cel_shade_outlines(void);
extern void skies_cel_shade_leave_model(int which, const void *model);
extern int skies_real_clouds_enabled(void); /* src/features/graphics/real_clouds.cpp */
extern int skies_weather_twister(int type); /* src/features/worldmap/weather.cpp: a tornado the weather draws itself */

void proximity_event_object_task(ProximityEventObjectTaskTask *task);
void faded_scripted_actor_task(FadedScriptedActorTaskTask *task);
void faded_sorted_scripted_actor_task(FadedSortedScriptedActorTaskTask *task);
void cued_scripted_actor_task(CuedScriptedActorTaskTask *task);
void platform_actor_task(PlatformActorTaskTask *task);

/* --- 0x800D8584: task of a scripted object that acts when the player is near --- */

static inline f32 absolute_float(f32 value) {
    if (value < 0.0f) {
        value = -value;
    }
    return value;
}

/*
 * proximity_event_object_task: task of a scripted object that acts when the player is near.
 *
 * Game: drawn with its own clip planes; runs its script and, once its event bit allows, starts its
 *   motion when the player comes within its distance.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
#pragma STDC FP_CONTRACT ON /* skies: on */
void proximity_event_object_task(ProximityEventObjectTaskTask *task) {
    ProximityEventObjectTaskControllerData *data;
    FieldActor *route;
    Vec3f point;

    route = task->route_24;
    data = ((ProximityEventObjectTaskControllerData *)skies_host_address(((ProximityEventObjectTaskController *)skies_host_address(route->input))->data_10));
    if (player_actor == 0) return;
    if (task->state_19 != 0xFF && player_ship_placed == 0) return;

    clip_planes_push();
    fog_near = view_near;
    fog_far = -1200.0f;
    view_set_near_far(view_near, -1200.0f);

    switch (task->state_19) {
    case 0:
        if (((ProximityEventObjectTaskControllerData *)skies_host_address(((ProximityEventObjectTaskController *)skies_host_address(route->input))->data_10))->id_00 != 0x11) {
            debug_print_compiled_out(faded_sorted_scripted_actor_message);
        }
        if (route->resource_100 != 0) {
            texture_cache_register_list(((void *)skies_host_address(route->resource_100)));
        }
        route->speed = -1100.0f;
        route->weight = -1200.0f;
        route->enabled = data->value_24;
        actor_script_state_create(task);
        {
            ProximityEventObjectTaskList *list = ((ProximityEventObjectTaskList *)skies_host_address(((ProximityEventObjectTaskController *)skies_host_address(route->input))->data_1C));
            route->secondary_EC_s32 = list->count_00 > 1 ? list->value_08 : 0;
        }
        task->state_19 = 1;
        break;
    case 1:
        if (data->flag_3C != -1) {
            u32 event = (u32)data->flag_3C;
            u32 event_active =
                event_flag_bits[event >> 5] & (1U << (event & 0x1FU));

            event_active = event_active != 0;
            if (event_active == 0) {
                if (route->resource != 0) {
                    collision_list_unlink(((void *)skies_host_address(route->resource)));
                }
                route->angle_20C = 1;
                task->state_19 = 2;
                break;
            }
        }
        {
            point.x = absolute_float(player_actor->position.x - route->position.x);
            point.z = absolute_float(player_actor->position.z - route->position.z);
            point.x = point.x < (16800.0f - point.x)
                          ? point.x : (16800.0f - point.x);
            point.z = point.z < (14400.0f - point.z)
                          ? point.z : (14400.0f - point.z);
            point.y = absolute_float(player_actor->position.y - route->position.y);
            point.x =
                point.x > (point.y > point.z ? point.y : point.z)
                    ? point.x
                    : (point.y > point.z ? point.y : point.z);
            if (point.x < data->min_distance_40) {
                break;
            }
            if (point.x > data->max_distance_44) {
                route->fade = 0.0f;
            } else {
                route->fade = (point.x - data->max_distance_44) /
                    (data->max_distance_44 - data->min_distance_40);
            }
        }
        actor_poll_sync_record(route);
        texcoord_scroll_tree(((void *)skies_host_address(route->model_E4)),
                    (s32)data->x_28, (s32)data->y_2C);
        route->angle_x_s32 += data->dx_30;
        route->angle += data->dy_34;
        route->angle_z_s32 += data->dz_38;
        if (script_actor_step(route) == 0) {
            route_object_draw_with_textures(route);
        }
        break;
    case 2:
        if (data->flag_3C != -1) {
            u32 event = (u32)data->flag_3C;
            u32 event_active =
                event_flag_bits[event >> 5] & (1U << (event & 0x1FU));

            event_active = event_active != 0;
            if (event_active == 0) {
                break;
            }
        }
        if (route->resource != 0) {
            collision_sorted_node_insert(((void *)skies_host_address(route->resource)));
        }
        route->angle_20C = 0;
        task->state_19 = 1;
        break;
    case 0xFF:
        if (route->angle_20C != 0 && route->resource != 0) {
            collision_sorted_node_insert(((void *)skies_host_address(route->resource)));
        }
        if (route->resource_100 != 0) {
            texture_cache_release_list(((void *)skies_host_address(route->resource_100)), 0);
        }
        actor_script_state_free(route);
        route_task_release(task);
        break;
    }
    clip_planes_pop();
}

/* --- 0x800D8924: a distance-faded scripted actor task that follows the player across map cells --- */

#define FADED_SCRIPTED_ACTOR_TASK_CONTROLLER(route) ((FadedScriptedActorTaskController *)HOST((route)->controller_1C8))

/*
 * Departure from the decomp: the task's slot 0 is at host +0x28
 * (task.h); the actor (its 0x270-byte payload) keeps its retail layout, so its
 * model (+0xE4), texture list (+0x100), descriptor (+0x1BC), record (+0x1C8) and
 * gate (+0x260) slots hold guest addresses (guest.h), as do the record's parameter
 * list (+0x10) and +0x1C list (model_data.h). The list's entry 2 is copied into
 * +0xEC as the u32 it is.
 *
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008 and Decision 0009 (task header and actor
 * layout).
 *
 * Ends when its gate is set. As proximity_event_object_task, but the actor is placed relative to
 * its map cell and follows the player's cell; it is fully shown near the player and
 * fades out between parameter words 16 and 17.
 */

/* Matches retail. */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
void faded_scripted_actor_task(FadedScriptedActorTaskTask *task) {
    ProximityEventObjectTaskControllerData *data;
    FadedScriptedActorTaskRoute *route;
    ProximityEventObjectTaskVec3i coords;
    Vec3f point;
    f32 grid_scale;

    route = task->route_24;
    data = (ProximityEventObjectTaskControllerData *)HOST(FADED_SCRIPTED_ACTOR_TASK_CONTROLLER(route)->data_10);
    coords.x = route->byte_16A;
    coords.y = 0;
    coords.z = route->byte_16B;
    world_cell_centre_position(&coords, &point);

    if (player_actor != 0) {
        grid_cell_steps(&player_actor->position, &coords);
    } else {
        return;
    }

    if (((ProximityEventObjectTaskGate *)HOST(route->gate_260))->value_00 != 0) {
        task->state_19 = 0xFF;
    } else {
        if (player_actor == 0) {
            return;
        }
        if (task->state_19 != 0xFF && player_ship_placed == 0) {
            return;
        }
    }

    clip_planes_push();
    fog_near = view_near;
    fog_far = -2200.0f;
    view_set_near_far(view_near, -2200.0f);

    switch (task->state_19) {
    case 0:
        route->value_1EC = 1;
        if (((ProximityEventObjectTaskControllerData *)HOST(FADED_SCRIPTED_ACTOR_TASK_CONTROLLER(route)->data_10))->id_00 != 0x11) {
            debug_print_compiled_out(faded_scripted_actor_message);
        }
        if (route->object_100 != 0) {
            texture_cache_register_list(HOST(route->object_100));
        }
        route->field_0C = -1100.0f;
        route->field_10 = -1200.0f;
        route->field_08 = data->value_24;
        route->x_38 -= point.x;
        route->z_40 -= point.z;
        route->backup_x_104 = route->x_38;
        route->backup_y_108 = route->y_3C;
        route->backup_z_10C = route->z_40;
        actor_script_state_create(task);
        {
            ProximityEventObjectTaskList *list = (ProximityEventObjectTaskList *)HOST(FADED_SCRIPTED_ACTOR_TASK_CONTROLLER(route)->data_1C);
            route->field_EC = list->count_00 > 1 ? list->value_08 : 0;
        }
        task->field_20 = (task->state_19 = 1, -15000.0f);
        break;
    case 1:
        if (data->flag_3C != -1) {
            u32 event = (u32)data->flag_3C;
            u32 event_active =
                event_flag_bits[event >> 5] & (1U << (event & 0x1FU));

            event_active = (u32)(-event_active | event_active) >> 31;
            if (event_active == 0) {
                if (route->resource_1BC != 0) {
                    collision_list_unlink(HOST(route->resource_1BC));
                }
                route->value_20C = 1;
                task->state_19 = 2;
                break;
            }
        }
        grid_cell_centre(&player_actor->position, &point);
        grid_scale = 2400.0f;
        route->x_38 = route->backup_x_104 + point.x -
                      grid_scale * (f32)coords.x;
        route->y_3C = route->backup_y_108;
        route->z_40 = route->backup_z_10C + point.z -
                      grid_scale * (f32)coords.z;
        {
            f32 distance_max;

            point.x = absolute_float(player_actor->position.x - route->x_38);
            point.z = absolute_float(player_actor->position.z - route->z_40);
            point.x = point.x < (16800.0f - point.x)
                          ? point.x : (16800.0f - point.x);
            point.z = point.z < (14400.0f - point.z)
                          ? point.z : (14400.0f - point.z);
            point.y = absolute_float(player_actor->position.y - route->y_3C);
            distance_max =
                point.x > (point.y > point.z ? point.y : point.z)
                    ? point.x
                    : (point.y > point.z ? point.y : point.z);
            if (distance_max < data->min_distance_40) {
                route->field_1C = 0.001f;
            } else {
                if (distance_max > data->max_distance_44) {
                    break;
                }
                route->field_1C =
                    (data->min_distance_40 - distance_max) /
                    (data->max_distance_44 - data->min_distance_40);
            }
        }
        actor_poll_sync_record(route);
        texcoord_scroll_tree(HOST(route->object_E4),
                    (s32)data->x_28, (s32)data->y_2C);
        route->route44 += data->dx_30;
        route->route48 += data->dy_34;
        route->route4C += data->dz_38;
        if (script_actor_step(route) == 0) {
            route_object_draw_with_textures(route);
        }
        break;
    case 2:
        if (data->flag_3C != -1) {
            u32 event = (u32)data->flag_3C;
            u32 event_active =
                event_flag_bits[event >> 5] & (1U << (event & 0x1FU));

            event_active = (u32)(-event_active | event_active) >> 31;
            if (event_active == 0) {
                break;
            }
        }
        if (route->resource_1BC != 0) {
            collision_sorted_node_insert(HOST(route->resource_1BC));
        }
        route->value_20C = 0;
        task->state_19 = 1;
        break;
    case 0xFF:
        if (route->value_20C != 0 && route->resource_1BC != 0) {
            collision_sorted_node_insert(HOST(route->resource_1BC));
        }
        if (route->value_1EC != 0) {
            if (route->object_100 != 0) {
                texture_cache_release_list(HOST(route->object_100), 0);
            }
            actor_script_state_free(route);
        }
        route_task_release(task);
        break;
    }
    clip_planes_pop();
}

/* --- 0x800D8E1C: a depth-sorted distance-faded scripted actor task that follows the player across map cells --- */

#define MOTION(route) ((FadedSortedScriptedActorTaskMotion *)HOST((route)->motion_1C8))

/*
 * Departure from the decomp: the task's slot 0 is at
 * host +0x28 (task.h); the actor (its 0x270-byte payload) keeps its retail layout,
 * so its model (+0xE4), texture list (+0x100), descriptor (+0x1BC), record (+0x1C8)
 * and gate (+0x260) slots hold guest addresses (guest.h), as do the record's
 * parameter list (+0x10) and +0x1C list (model_data.h). The list's entry 2 is
 * copied into +0xEC as the u32 it is.
 *
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008 and Decision 0009 (task header and actor
 * layout).
 *
 * Ends when its gate is set. As faded_scripted_actor_task (marking the record's parameter list
 * used), but faded in by distance like proximity_event_object_task and drawn at a priority from its
 * depth.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

void faded_sorted_scripted_actor_task(FadedSortedScriptedActorTaskTask *task) {
    FadedSortedScriptedActorTaskResource *resource;
    FadedSortedScriptedActorTaskRoute *route;
    ProximityEventObjectTaskVec3i coords;
    Vec3f point;
    Vec3f result;
    s32 value;
    u32 event_active;

    route = (FadedSortedScriptedActorTaskRoute *)task->route_24;
    resource = (FadedSortedScriptedActorTaskResource *)HOST(MOTION(route)->resource_10);

    coords.x = route->byte_16A;
    coords.y = 0;
    coords.z = route->byte_16B;
    world_cell_centre_position(&coords, &point);
    if (player_actor != 0) {
        grid_cell_steps(&player_actor->position, &coords);
    } else {
        return;
    }

    if (((ProximityEventObjectTaskGate *)HOST(route->gate_260))->value_00 != 0) {
        task->state_19 = 0xFF;
    } else {
        if (player_actor == 0) {
            return;
        }
        if (task->state_19 != 0xFF && player_ship_placed == 0) {
            return;
        }
    }

    clip_planes_push();
    fog_near = view_near;
    fog_far = -1200.0f;
    view_set_near_far(view_near, -1200.0f);

    switch (task->state_19) {
    case 0:
        route->state_1EC = 1;
        if (((FadedSortedScriptedActorTaskResource *)HOST(MOTION(route)->resource_10))->state_00 != 0x11) {
            debug_print_compiled_out(faded_sorted_scripted_actor_message);
        }
        if (route->resource_100 != 0) {
            texture_cache_register_list(HOST(route->resource_100));
        }
        route->field_0C = -1100.0f;
        route->field_10 = -1200.0f;
        route->field_08 = resource->field_24;
        route->x_38 -= point.x;
        route->z_40 -= point.z;
        route->x_104 = route->x_38;
        route->y_108 = route->y_3C;
        route->z_10C = route->z_40;
        actor_script_state_create(task);
        value = ((FadedSortedScriptedActorTaskConfig *)HOST(MOTION(route)->resource_1C))->state_00;
        if (value > 1) {
            value = ((FadedSortedScriptedActorTaskConfig *)HOST(MOTION(route)->resource_1C))->value_08;
        } else {
            value = 0;
        }
        route->field_EC = value;
        ((FadedSortedScriptedActorTaskResource *)HOST(MOTION(route)->resource_10))->flags_14 |= 1;
        task->field_20 = -1000.0f;
        task->state_19 = 1;
        break;
    case 1:
        if (resource->field_3C != -1) {
            event_active =
                event_flag_bits[(u32)resource->field_3C >> 5] &
                (1U << ((u32)resource->field_3C & 0x1F));
            event_active = (u32)(-event_active | event_active) >> 31;
            if (event_active == 0) {
                if (route->resource_1BC != 0) {
                    collision_list_unlink(HOST(route->resource_1BC));
                }
                route->field_20C = 1;
                task->state_19 = 2;
                break;
            }
        }
        grid_cell_centre(&player_actor->position, &point);
        route->x_38 = route->x_104 + point.x -
                     2400.0f * (f32)coords.x;
        route->y_3C = route->y_108;
        route->z_40 = route->z_10C + point.z -
                     2400.0f * (f32)coords.z;
        actor_poll_sync_record(route);
        {
            f32 distance_max;

            point.x = absolute_float(player_actor->position.x - route->x_38);
            point.z = absolute_float(player_actor->position.z - route->z_40);
            point.x = point.x < (16800.0f - point.x)
                          ? point.x : (16800.0f - point.x);
            point.z = point.z < (14400.0f - point.z)
                          ? point.z : (14400.0f - point.z);
            point.y = absolute_float(player_actor->position.y - route->y_3C);
            distance_max =
                point.x > (point.y > point.z ? point.y : point.z)
                    ? point.x
                    : (point.y > point.z ? point.y : point.z);
            if (distance_max < resource->field_40) {
                break;
            }
            if (distance_max > resource->field_44) {
                route->field_1C = 0.0f;
            } else {
                route->field_1C =
                    (distance_max - resource->field_44) /
                    (resource->field_44 - resource->field_40);
            }
        }
        texcoord_scroll_tree(HOST(route->field_E4),
                    (s32)resource->field_28, (s32)resource->field_2C);
        route->field_44 += resource->field_30;
        route->field_48 += resource->field_34;
        route->field_4C += resource->field_38;
        if (script_actor_step(route) == 0 && !skies_weather_twister(route->type_17A)) { /* skies */
            route_object_draw_with_textures(route);
        }
        render_matrix_transform_point(0, (const Vec3f *)&route->x_38, &result);
        task->field_20 = result.z * 0.00390625f + (-1000.0f);
        break;
    case 2:
        if (resource->field_3C != -1) {
            event_active =
                event_flag_bits[(u32)resource->field_3C >> 5] &
                (1U << ((u32)resource->field_3C & 0x1F));
            event_active = (u32)(-event_active | event_active) >> 31;
            if (event_active == 0) {
                break;
            }
        }
        if (route->resource_1BC != 0) {
            collision_sorted_node_insert(HOST(route->resource_1BC));
        }
        route->field_20C = 0;
        task->state_19 = 1;
        break;
    case 0xFF:
        if (route->field_20C != 0 && route->resource_1BC != 0) {
            collision_sorted_node_insert(HOST(route->resource_1BC));
        }
        if (route->state_1EC != 0) {
            if (route->resource_100 != 0) {
                texture_cache_release_list(HOST(route->resource_100), 0);
            }
            actor_script_state_free(route);
        }
        route_task_release(task);
        break;
    }
    clip_planes_pop();
}

/* --- 0x800D934C: a scripted actor task that follows the player across map cells, with an optional distance cue --- */

#define CUED_SCRIPTED_ACTOR_TASK_CONTROLLER(route) ((CuedScriptedActorTaskController *)HOST((route)->controller_1C8))

/*
 * Departure from the decomp: the task's slot 0 is at
 * host +0x28 (task.h); the actor (its 0x270-byte payload) keeps its retail layout,
 * so its model (+0xE4), texture list (+0x100), descriptor (+0x1BC), record (+0x1C8)
 * and gate (+0x260) slots hold guest addresses (guest.h), as do the record's
 * parameter list (+0x10) and +0x1C list (model_data.h). Parameter word 8, which the
 * decomp's view declares `void *` (so every later word sat 4 bytes off on the
 * host), is the u32 it is, stored as the u32 actor word +0x08 (the decomp wrote 8
 * bytes there). The list's entry 2 is copied into +0xEC as the u32 it is.
 *
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008 and Decision 0009 (task header and actor
 * layout).
 *
 * Ends when its gate is set. Initialises like faded_scripted_actor_task and sets the draw
 * priority from parameter flags 4 (by live_camera) or word 4; then follows the
 * player's cell, spins, plays the distance cue of word 4 (sound_category_nearest_distance), runs its
 * script or draws it (skipping two special kinds outside their areas) and updates
 * its depth priority.
 *
 * Objects 5000 and 5001 (type_17A) are the swirl in the world map's low clouds: two flat
 * discs, 1,615 and 296 units in radius, at a height of -250, turning by 20 and 60 angle units a
 * tick (cell 2,2 of all seven world maps, field/fiel32a to g, and no other
 * place on the disc). Port: --cel-shade's ink leaves both alone. With --real-clouds the rim
 * of the large one stands against the open clouds and was inked, a thin black line across
 * the foot of the picture (Mac, 2026-12-23). And --real-clouds leaves both out: over the sea of cloud the large
 * one was a flat bluish sheet with a sharp corner (Mac, 2026-12-26: gone with 5000 hidden, back with it).
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
void cued_scripted_actor_task(CuedScriptedActorTaskTask *task) {
    CuedScriptedActorTaskEntry *entry;
    CuedScriptedActorTaskRoute *route = task->route;
    CuedScriptedActorTaskController *controller = (CuedScriptedActorTaskController *)HOST(route->controller_1C8);
    ProximityEventObjectTaskVec3i coords;
    Vec3f point;
    Vec3f output;
    Vec3f *position;
    f32 distance;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 grid_scale;
    u16 type;
    s32 count;
    s32 mode_value;
    u32 flags;

    entry = (CuedScriptedActorTaskEntry *)HOST(controller->entry);
    coords.x = route->grid_x;
    coords.y = 0;
    coords.z = route->grid_z;
    world_cell_centre_position(&coords, &point);

    if (player_actor != 0) {
        grid_cell_steps(&player_actor->position, &coords);
    } else {
        return;
    }

    if (((CuedScriptedActorTaskGate *)HOST(route->gate_260))->value != 0) {
        task->state = 0xFF;
    } else if (player_actor == 0) {
        return;
    }

    clip_planes_push();
    fog_near = view_near;
    fog_far = -1200.0f;
    view_set_near_far(view_near, -1200.0f);

    switch (task->state) {
    case 0:
        route->active_1EC = 1;
        if (((CuedScriptedActorTaskEntry *)HOST(CUED_SCRIPTED_ACTOR_TASK_CONTROLLER(route)->entry))->count < 15) {
            debug_print_compiled_out(cued_scripted_actor_message);
        }
        if (route->resource_100 != 0) {
            texture_cache_register_list(HOST(route->resource_100));
        }
        route->field_0C = -1100.0f;
        route->field_10 = -1200.0f;
        *(u32 *)((u8 *)route + 0x08) = entry->resource;
        route->x -= point.x;
        route->z -= point.z;
        route->base_x = route->x;
        route->base_y = route->y;
        route->base_z = route->z;
        actor_script_state_create(task);
        route->state_0EC = ((CuedScriptedActorTaskSub *)HOST(CUED_SCRIPTED_ACTOR_TASK_CONTROLLER(route)->sub))->count > 1
                               ? ((CuedScriptedActorTaskSub *)HOST(CUED_SCRIPTED_ACTOR_TASK_CONTROLLER(route)->sub))->value : 0;
        count = ((CuedScriptedActorTaskEntry *)HOST(CUED_SCRIPTED_ACTOR_TASK_CONTROLLER(route)->entry))->count;
        mode_value = count > 3 ? ((CuedScriptedActorTaskEntry *)HOST(CUED_SCRIPTED_ACTOR_TASK_CONTROLLER(route)->entry))->value_10 : 0;
        flags = count > 4 ? ((CuedScriptedActorTaskEntry *)HOST(CUED_SCRIPTED_ACTOR_TASK_CONTROLLER(route)->entry))->flags_14 : 0;
        if ((flags & 4) != 0) {
            task->value = *(f32 *)(live_camera + 0x14) > 160.0f
                              ? -250.0f : -260.0f;
        } else if (mode_value > 0) {
            task->value = (f32)-mode_value;
        } else if (mode_value == 0) {
            task->value = -1010.0f;
        }
        route->flags_176 |= 0x2000;
        controller = (CuedScriptedActorTaskController *)HOST(route->controller_1C8);
        entry = (CuedScriptedActorTaskEntry *)HOST(controller->entry);
        count = entry->count;
        flags = count > 4 ? entry->flags_14 : 0;
        route->field_2C = ((flags >> 5) & 1) ^ 1;
        task->state = 1;
        break;
    case 1:
        if (entry->event != -1) {
            u32 event = (u32)entry->event;
            u32 event_active = event_flag_bits[event >> 5] &
                               (1U << (event & 0x1FU));
            event_active = (u32)(-event_active | event_active) >> 31;
            if (event_active == 0) {
                if (route->resource_1BC != 0) {
                    collision_list_unlink(HOST(route->resource_1BC));
                }
                route->state_20C = 1;
                task->state = 2;
                break;
            }
        }
        grid_cell_centre(&player_actor->position, &point);
        grid_scale = 2400.0f;
        route->x = route->base_x + point.x -
                   grid_scale * (f32)coords.x;
        route->y = route->base_y;
        route->z = route->base_z + point.z -
                   grid_scale * (f32)coords.z;
        actor_poll_sync_record(route);
        texcoord_scroll_tree(HOST(route->resource_E4),
                    (s32)entry->speed, (s32)entry->turn_or_flags.turn);
        *(s32 *)((u8 *)route + 0x44) += entry->value_30;
        *(s32 *)((u8 *)route + 0x48) += entry->value_34;
        *(s32 *)((u8 *)route + 0x4C) += entry->value_38;
        controller = (CuedScriptedActorTaskController *)HOST(route->controller_1C8);
        entry = (CuedScriptedActorTaskEntry *)HOST(controller->entry);
        if (entry->value_10 > 2) {
            position = &player_actor->position;
            dx = absolute_float(route->x - position->x);
            dy = absolute_float(route->y - position->y);
            dz = absolute_float(route->z - position->z);
            dx = dx < (16800.0f - dx) ? dx : (16800.0f - dx);
            dz = dz < (14400.0f - dz) ? dz : (14400.0f - dz);
            distance = dx > (dy > dz ? dy : dz)
                           ? dx : (dy > dz ? dy : dz);
            sound_category_nearest_distance(entry->value_10, distance);
        }
        if (script_actor_step(route) == 0) {
            type = route->type_17A & 0xFFFEU;
            if (type == 0x3A6) {
                if (player_actor->position.x > -3400.0f ||
                    player_actor->position.z < -2200.0f) {
                    break;
                }
            } else if (type == 0x3A4) {
                if (player_actor->position.x < -3580.0f ||
                    player_actor->position.z < -3400.0f) {
                    break;
                }
            }
            if ((route->type_17A == 5000 || route->type_17A == 5001) && route->resource_E4 != 0 &&
                skies_cel_shade_outlines()) {
                /* A model block: its tree starts after an 8-byte head. */
                const NjObject *swirl = (const NjObject *)((const u8 *)HOST(route->resource_E4) + 8);

                skies_cel_shade_leave_model(route->type_17A - 5000, HOST(swirl->model)); /* skies: no outline */
            }
            if (((route->type_17A != 5000 && route->type_17A != 5001) || !skies_real_clouds_enabled()) &&
                !skies_weather_twister(route->type_17A)) { /* skies */
                route_object_draw_with_textures(route);
            }
        }
        controller = (CuedScriptedActorTaskController *)HOST(route->controller_1C8);
        entry = (CuedScriptedActorTaskEntry *)HOST(controller->entry);
        count = entry->count;
        flags = count > 4 ? entry->flags_14 : 0;
        if ((flags & 4) != 0) {
            task->value = *(f32 *)(live_camera + 0x14) > 160.0f
                              ? -250.0f : -260.0f;
        } else {
            mode_value = count > 3 ? entry->value_10 : 0;
            if (mode_value != 0) {
                break;
            }
            render_matrix_transform_point(0, (const Vec3f *)&route->x, &output);
            task->value = output.z * 0.00390625f + (-1010.0f);
        }
        break;
    case 2:
        if (entry->event != -1) {
            u32 event = (u32)entry->event;
            u32 event_active = event_flag_bits[event >> 5] &
                               (1U << (event & 0x1FU));
            event_active = (u32)(-event_active | event_active) >> 31;
            if (event_active == 0) {
                break;
            }
        }
        if (route->resource_1BC != 0) {
            collision_sorted_node_insert(HOST(route->resource_1BC));
        }
        route->state_20C = 0;
        task->state = 1;
        break;
    case 0xFF:
        if (route->state_20C != 0 && route->resource_1BC != 0) {
            collision_sorted_node_insert(HOST(route->resource_1BC));
        }
        if (route->active_1EC != 0) {
            if (route->resource_100 != 0) {
                texture_cache_release_list(HOST(route->resource_100), 0);
            }
            actor_script_state_free(route);
        }
        route_task_release(task);
        break;
    }
    clip_planes_pop();
}

/* --- 0x800D99B4: platform actor with attached resource --- */

/*
 * Departure from the decomp: the task's slot 0 is at host +0x28 (task.h); the actor (its
 * 0x270-byte payload) keeps its retail layout, so its model (+0xE4, only tested),
 * attached resource (+0x1B4), record (+0x1C8) and secondary resource (+0x25C) slots
 * hold guest addresses (guest.h), as does the record's parameter list (+0x10,
 * model_data.h). The resources (collision_resource_find pool nodes) keep their retail
 * 0x90-byte layout (ground_pool.h), so the position and rotation pointers bound to
 * the actor (+0x1C, +0x24) are guest addresses, stored with GUEST() and compared
 * guest to guest when they are unbound.
 *
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008 and Decision 0009 (task header and actor
 * layout).
 *
 * Attaches the resource of the record's key bound to the actor's position and
 * rotation, and the secondary resource named by parameter word 1. While running
 * follows the secondary resource (flagging the attached one when the actor moved)
 * and draws the actor while it is active. On exit unbinds the attached resource
 * from the actor (back to its own vectors) and releases the task.
 */

/*
 * platform_actor_task: a platform actor task that carries an attached resource.
 *
 * Game: a platform in the field that carries what stands on it (inferred from the code; the
 *   scene is not recorded).
 * In: task (slot 0 is the actor: model +0xE4, attached resource +0x1B4, record +0x1C8,
 *   secondary resource +0x25C).
 * Out: nothing.
 * Side effects: binds the record's resource (a ground-pool node) to the actor's position and
 *   rotation, follows the secondary resource, flags the attached one when the actor moves, draws
 *   the actor while active; on exit unbinds the resource and releases the task.
 * Confirmed: it stored host pointers into ground-pool nodes that pool_resource_set_matrices reads as guest
 *   words, fixed in commit fe36d57 (the development notes "Decide per object whether it is
 *   retail-layout or host-layout").
 */
void platform_actor_task(PlatformActorTaskTask *task) {
    PlatformActorTaskRoute *route = task->route_24;
    PlatformActorTaskController *controller;
    PlatformActorTaskResource *resource;
    PlatformActorTaskResource *other;
    u8 next_state;

    switch (task->state_19) {
    case 0:
    case 0xFE:
        object_textures_register(route);
        controller = (PlatformActorTaskController *)HOST(route->controller_1C8);
        if (controller == 0) {
            next_state = 1;
        } else {
            resource = collision_resource_find(0xFFFF, controller->id_04);
            route->resource_1B4 = GUEST(resource);
            if (resource != 0) {
                resource->route_1C = GUEST(&route->x_38);
                resource->route_24 = GUEST(&route->pad_44);
                pool_resource_set_matrices(resource);
            }
            if (((PlatformActorTaskList *)HOST(controller->list_10))->count_00 > 0) {
                if (((PlatformActorTaskList *)HOST(controller->list_10))->id_04 >= 0) {
                    other = collision_resource_find(0xFFFF, ((PlatformActorTaskList *)HOST(controller->list_10))->id_04);
                    route->resource_25C = GUEST(other);
                } else {
                    route->resource_25C = 0;
                }
            }
            next_state = 1;
        }
        task->state_19 = next_state;
        break;
    case 1:
        {
            PlatformActorTaskResource *primary = (PlatformActorTaskResource *)HOST(route->resource_1B4);
            PlatformActorTaskResource *secondary;

            if (primary != 0) {
                pool_resource_moved(primary);
                secondary = (PlatformActorTaskResource *)HOST(route->resource_25C);
                if (secondary != 0) {
                    resource_carry_point_two(&route->x_38, &route->x_38, secondary);
                    if (route->x_38 != primary->x_30 ||
                        route->x_3C != primary->x_34 ||
                        route->x_40 != primary->x_38) {
                        primary->flags_06 |= 1;
                    }
                }
            }
        }
        if (route->resource_1E4 != 0 && fade_layer_object_shown(route) != 0) {
            route_object_draw_with_textures(route);
        }
        break;
    default:
        controller = (PlatformActorTaskController *)HOST(route->controller_1C8);
        if (controller != 0) {
            resource = collision_resource_find(0xFFFF, controller->id_04);
            if (resource != 0) {
                if (resource->route_1C == GUEST(&route->x_38)) {
                    resource->route_1C = GUEST((u8 *)resource + 0x30);
                }
                if (resource->route_24 == GUEST(&route->pad_44)) {
                    resource->route_24 = GUEST((u8 *)resource + 0x48);
                }
            }
        }
        route_task_release_models(task);
    }
}
