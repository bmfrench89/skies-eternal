/*
 * route_object_tasks: seven route object tasks not yet worked out.
 */

#include "vec3f.h"
#include "field_actor.h"
#include "route_backref.h"
typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;
typedef signed char s8;
typedef unsigned short u16;

typedef struct LobbedFragmentTaskState LobbedFragmentTaskState;
typedef struct LobbedFragmentTaskTask {
    u8 pad_00[0x08];
    LobbedFragmentTaskState *state_08;
    u8 pad_0C[0x9];
    u8 status_19;
    u8 pad_1A[0x0A];
    FieldActor *route_24;
} LobbedFragmentTaskTask;

typedef struct LobbedFragmentTaskState {
    u8 pad_00[0x18];
    u8 flags_18;
} LobbedFragmentTaskState;

typedef struct LobbedFragmentTaskResource {
    u8 pad_00[0x18];
    s16 frame_count_18;
} LobbedFragmentTaskResource;

typedef struct LobbedFragmentTaskAnimation {
    s16 frame;
} LobbedFragmentTaskAnimation;

typedef struct LobbedProjectileFlameTaskRoute LobbedProjectileFlameTaskRoute;
typedef struct LobbedProjectileFlameTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    LobbedProjectileFlameTaskRoute *route_24;
} LobbedProjectileFlameTaskTask;

typedef struct LobbedProjectileFlameTaskRoute {
    u8 pad_000[0x1C];
    float field_01C;
    u8 pad_020[0x18];
    float position_038[3];
    u32 field_044;
    u32 field_048;
    u32 field_04C;
    u8 pad_050[0x94];
    unsigned int field_E4 /* guest address: void * */;
    u8 pad_E8[0x18];
    unsigned int field_100 /* guest address: void * */;
    u8 pad_104[0x6A];
    s16 field_16E;
    u8 pad_170[0x10];
    s32 field_180;
    s32 field_184;
    u8 pad_188[0x24];
    unsigned int field_1AC /* guest address: void * */;
    unsigned int field_1B0 /* guest address: void * */;
    u8 pad_1B4[0x4E];
    s16 mode_202;
} LobbedProjectileFlameTaskRoute;

typedef struct LobbedProjectileFlameTaskSource {
    u8 pad_000[0x38];
    float position_038[3];
    u32 field_044;
    u32 field_048;
    u32 field_04C;
    u8 pad_050[0x134];
    s32 field_184;
} LobbedProjectileFlameTaskSource;

typedef struct LobbedProjectileFlameTaskState {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 pad_19[0x0B];
    LobbedProjectileFlameTaskSource *source_24;
} LobbedProjectileFlameTaskState;

typedef struct LobbedProjectileTrailTaskRoute LobbedProjectileTrailTaskRoute;
typedef struct LobbedProjectileTrailTaskState {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 pad_19[0x0B];
    LobbedProjectileTrailTaskRoute *route_24;
} LobbedProjectileTrailTaskState;

typedef struct LobbedProjectileTrailTaskRoute LobbedProjectileTrailTaskRoute;
typedef struct LobbedProjectileTrailTaskObject {
    u8 pad_00[0x08];
    LobbedProjectileTrailTaskState *state_08;
    u8 pad_0C[0x9];
    u8 status_19;
    u8 pad_1A[0x0A];
    LobbedProjectileTrailTaskRoute *route_24;
} LobbedProjectileTrailTaskObject;

typedef struct LobbedProjectileTrailTaskRoute {
    u8 pad_00[0x38];
    float field_38;
    float field_3C;
    float field_40;
    u32 field_44;
    u32 field_48;
    u8 pad_4C[0x98];
    unsigned int field_E4 /* guest address: void * */;
    u8 pad_E8[0x86];
    s16 field_16E;
    u8 pad_170[0x14];
    s32 field_184;
} LobbedProjectileTrailTaskRoute;

typedef struct LobbedProjectileTaskRoute LobbedProjectileTaskRoute;
typedef struct LobbedProjectileTaskState {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 pad_19[0x0B];
    LobbedProjectileTaskRoute *route_24;
} LobbedProjectileTaskState;

typedef struct LobbedProjectileTaskRoute LobbedProjectileTaskRoute;
typedef struct LobbedProjectileTaskTask {
    u8 pad_00[0x08];
    LobbedProjectileTaskState *state_08;
    u8 pad_0C[0x9];
    u8 status_19;
    u8 pad_1A[0x0A];
    LobbedProjectileTaskRoute *route_24;
} LobbedProjectileTaskTask;

typedef struct LobbedProjectileTaskSpec {
    u8 pad_00[0x2C];
    s32 speed_2C;
    s32 x_30;
    s32 y_34;
    s32 z_38;
} LobbedProjectileTaskSpec;

typedef struct LobbedProjectileTaskRoute {
    u8 pad_000[0x38];
    f32 x_038;
    f32 y_03C;
    f32 z_040;
    s32 rotation_044[3];
    u8 pad_050[0x0C];
    f32 step_x_05C;
    f32 step_y_060;
    f32 step_z_064;
    u8 pad_068[0x64];
    f32 dest_x_0CC;
    f32 dest_y_0D0;
    f32 dest_z_0D4;
    u8 pad_0D8[0x2C];
    f32 target_x_104;
    f32 target_y_108;
    f32 target_z_10C;
    u8 pad_110[0x4C];
    f32 gravity_15C;
    u8 pad_160[0x0E];
    s16 field_16E;
    u8 pad_170[0x08];
    u16 id_178;
    u8 pad_17A[0x06];
    s32 ier_180;
    s32 done_184;
    u8 pad_188[0x40];
    unsigned int resource_1C8 /* guest address: LobbedProjectileTaskResource * */;
    u8 pad_1CC[0x30];
    s16 count_1FC;
    s16 field_1FE;
    s16 index_200;
    s16 index_202;
    s16 field_204;
    s16 phase_206;
    u8 pad_208[4];
    s32 seed_20C;
} LobbedProjectileTaskRoute;

typedef struct LobbedBurstPartTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    FieldActor *route_24;
} LobbedBurstPartTaskTask;

typedef struct LobbedBurstPartTaskState {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 pad_19[0x0B];
    FieldActor *route_24;
} LobbedBurstPartTaskState;

typedef struct LobbedBurstPartTaskRecord {
    u8 pad_00[0x24];
    s32 field_24;
} LobbedBurstPartTaskRecord;

typedef struct LobbedBurstPartTaskController {
    u8 pad_00[0x10];
    unsigned int record_10 /* guest address: LobbedBurstPartTaskRecord * */;
} LobbedBurstPartTaskController;

typedef struct RouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    FieldActor *route_24;
} RouteTask;

typedef struct RouteControllerRecord {
    u32 ready_00;
    u8 pad_04[0x24];
    s32 value_28;
} RouteControllerRecord;

typedef struct RouteController {
    u8 pad_00[0x10];
    unsigned int record_10 /* guest address: RouteControllerRecord * */;
    unsigned int record_14 /* guest address: RouteControllerRecord * */;
    u8 pad_18[0x04];
    unsigned int record_1C /* guest address: RouteControllerRecord * */;
} RouteController;

extern u8 uv_manager[];

extern void route_task_release_models(LobbedFragmentTaskTask *task);
extern int object_textures_register(FieldActor *route);
extern void field_object_select_model(FieldActor *route, int index);
extern s32 fade_layer_object_shown(FieldActor *route);
extern void route_task_release(RouteTask *task);
extern LobbedProjectileTaskTask *route_task_spawn_with_object(LobbedProjectileTaskTask *task, void (*callback)(LobbedProjectileTaskTask *), int id, RouteBackref *resource);
extern void bound_sfx_start(s32 value_08, int value_0c, int value_0d, int value_18, void *field_2c, f32 value_1c, f32 value_20, f32 value_24, f32 value_28);
extern u32 actor_record_motion_entry(FieldActor *route, u32 index);
extern void rotation_scaled_fixed_vector(Vec3f *destination, const s32 rotation[2], s32 z, f32 scale);
extern void angle_pitch_and_yaw_of_vector(s32 rotation[3], const Vec3f *vector);
extern void *texture_slot_allocate_placeholder(void);
extern void *texture_slot_acquire(void *manager, void *key, void *resource, void *other, void *point);
extern void route_object_draw_with_textures(FieldActor *route);
extern void route_update_simple_draw_and_animate(FieldActor *route);
extern int route_object_draw_plain_wrapped(FieldActor *route);
extern void texcoord_clear_tree_flags(void *object);
extern void texcoord_translate_tree(void *object, int first, int second, int mode);
extern s32 game_rand(void);
extern f32 math_signed_sqrt(double value);

void lobbed_fragment_setup(FieldActor *route);
void lobbed_fragment_task(LobbedFragmentTaskTask *task);
void lobbed_projectile_flame_task(LobbedProjectileFlameTaskTask *task);
void lobbed_projectile_trail_task(LobbedProjectileTrailTaskObject *object);
void lobbed_projectile_task(LobbedProjectileTaskTask *task);
void lobbed_burst_part_task(LobbedBurstPartTaskTask *task);
void lobber_task(RouteTask *task);

/* --- 0x800CD270: set up a fragment thrown off a lobbed projectile --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * lobbed_fragment_setup: set up a fragment thrown off a lobbed projectile.
 *
 * Game: gives it a random life, a velocity spread about the projectile's, a random size that
 *   shrinks and a spin; a rising fragment uses the animated model 8, a falling one model 9 to 11.
 * In: the fragment.
 * Out: none.
 * Side effects: writes it; draws random numbers.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void lobbed_fragment_setup(FieldActor *route) {
    s32 rotation[3];
    s16 point[2];
    f32 random;
    f32 duration;

    duration = 0.1f +
               0.3f * (3.0517578e-5f * (f32)game_rand());
    route->speed_24C = duration;
    angle_pitch_and_yaw_of_vector(rotation, (const Vec3f *)((u8 *)route + 0xCC));
    rotation_scaled_fixed_vector((Vec3f *)((u8 *)route + 0x5C), rotation, route->angle_20C,
                duration);

    route->position_xyz[0] +=
        route->velocity.x * (4.0f / duration);
    route->position_xyz[1] +=
        route->velocity.y * (4.0f / duration);
    route->position_xyz[2] +=
        route->velocity.z * (4.0f / duration);

    random = (f32)game_rand();
    route->scale.x = 3.0517578e-5f * random;
    random = (f32)game_rand();
    route->scale.y = 3.0517578e-5f * random;
    random = (f32)game_rand();
    route->scale.z = 3.0517578e-5f * random;
    route->speed_11C.x = (1.0f - route->scale.x) / 30.0f;
    route->speed_11C.y = (1.0f - route->scale.y) / 30.0f;
    route->speed_11C.z = (1.0f - route->scale.z) / 30.0f;

    route->angle_z_s32 =
        (s32)(((f32)game_rand() * 3.0517578e-5f) * 65536.0f);

    if (0.0f < route->velocity.y) {
        field_object_select_model(route, 8);
        if (object_textures_register(route) != 0) {
            point[1] = 0x20;
            point[0] = 0x20;
            route->resource_1AC = skies_guest_address(texture_slot_acquire(
                uv_manager, ((void *)skies_host_address(route->model_E4)), ((void *)skies_host_address(route->resource_100)),
                ((void *)skies_host_address(route->resource_100)), point));
            route->anim = skies_guest_address(texture_slot_allocate_placeholder());
        }
        route->timer = 10;
        route->phase_16E = 1;
        route->direction_y = 0.0f;
        route->field_70 = 0;
        random = route->scale.x;
        route->scale.z = random;
        route->scale.y = random;
    } else {
        field_object_select_model(route, route->sound_b % 3 + 9);
        object_textures_register(route);
        route->direction_y = -0.2f;
        route->field_70 =
            (s32)(((f32)game_rand() * 3.0517578e-5f) * 8192.0f);
        if (0x8000 < route->angle_z_s32) {
            route->field_70 = -route->field_70;
        }
    }

    route->phase_16E = 5;
    route->timer = 30;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800CD56C: task of a fragment thrown off a lobbed projectile --- */

/*
 * lobbed_fragment_task: task of a fragment thrown off a lobbed projectile.
 *
 * Game: moves under gravity for its life while fading and shrinking, animating its texture when it
 *   has one.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void lobbed_fragment_task(LobbedFragmentTaskTask *task) {
    LobbedFragmentTaskState *state = task->state_08;
    FieldActor *route = task->route_24;

    if ((state->flags_18 & 0x40) != 0) {
        task->status_19 = 0xFF;
    }

    switch (task->status_19) {
    case 0:
    case 0xFE:
        lobbed_fragment_setup(route);
        task->status_19 = 1;
        break;
    case 1:
        if (route->anim != 0) {
            route_update_simple_draw_and_animate(route);
            ((LobbedFragmentTaskAnimation *)skies_host_address(route->anim))->frame++;
            if (((LobbedFragmentTaskAnimation *)skies_host_address(route->anim))->frame >=
                ((LobbedFragmentTaskResource *)((void *)skies_host_address(route->resource_1AC)))->frame_count_18) {
                ((LobbedFragmentTaskAnimation *)skies_host_address(route->anim))->frame = 0;
            }
        } else {
            route_object_draw_plain_wrapped(route);
        }

        if (route->timer > 0) {
            route->position_xyz[0] += route->velocity.x;
            route->position_xyz[1] += route->velocity.y;
            route->position_xyz[2] += route->velocity.z;
            route->velocity.y += route->direction_y;
            route->fade +=
                (-1.0f - route->fade) /
                (f32)route->timer;
            route->scale.x += route->speed_11C.x;
            route->scale.y += route->speed_11C.y;
            route->scale.z += route->speed_11C.z;
            route->angle_z += route->field_70_u32;
            route->timer--;
        } else {
            task->status_19 = 3;
        }
        break;
    default:
        route_task_release_models(task);
        break;
    }
}

/* --- 0x800CD72C: task of an animated sprite riding a lobbed projectile --- */

/*
 * lobbed_projectile_flame_task: task of an animated sprite riding a lobbed projectile.
 *
 * Game: takes model 4 to 6 with an animated texture started at a random frame and copies the
 *   projectile's pose every frame.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void lobbed_projectile_flame_task(LobbedProjectileFlameTaskTask *task) {
    LobbedProjectileFlameTaskState *state;
    LobbedProjectileFlameTaskRoute *route;
    LobbedProjectileFlameTaskSource *source;

    state = *(LobbedProjectileFlameTaskState **)((u8 *)task + 0x08);
    route = task->route_24;
    if ((state->flags_18 & 0x40) == 0) {
        source = state->source_24;
        if (source->field_184 != 0) {
            task->state_19 = 0xFF;
        }
    } else {
        source = 0;
        task->state_19 = 0xFF;
    }

    switch (task->state_19) {
    case 0:
    case 0xFE:
        field_object_select_model(route, route->mode_202 + 4);
        if (object_textures_register(route) != 0) {
            s16 point[2];

            point[1] = 0x20;
            point[0] = 0x20;
            route->field_1AC = skies_guest_address(texture_slot_acquire(uv_manager, ((void *)skies_host_address(route->field_E4)),
                                           ((void *)skies_host_address(route->field_100)),
                                           ((void *)skies_host_address(route->field_100)), point));
            route->field_1B0 = skies_guest_address(texture_slot_allocate_placeholder());

            if (route->field_1AC != 0 && route->field_1B0 != 0) {
                ((LobbedFragmentTaskAnimation *)((void *)skies_host_address(route->field_1B0)))->frame =
                    (s16)(((float)game_rand() * 3.0517578e-5f) *
                          (float)(((LobbedFragmentTaskResource *)((void *)skies_host_address(route->field_1AC)))
                                      ->frame_count_18 - 1));
            }
        }
        route->field_16E = 0;
        task->state_19 = 1;
        break;

    case 1:
        route->position_038[0] = source->position_038[0];
        route->position_038[1] = source->position_038[1];
        route->position_038[2] = source->position_038[2];
        route->field_044 = source->field_044;
        route->field_048 = source->field_048;
        route->field_04C = source->field_04C;
        route_update_simple_draw_and_animate(route);

        if (route->field_1AC != 0 && route->field_1B0 != 0) {
            ((LobbedFragmentTaskAnimation *)((void *)skies_host_address(route->field_1B0)))->frame++;
            if (((LobbedFragmentTaskAnimation *)((void *)skies_host_address(route->field_1B0)))->frame >=
                ((LobbedFragmentTaskResource *)((void *)skies_host_address(route->field_1AC)))->frame_count_18) {
                ((LobbedFragmentTaskAnimation *)((void *)skies_host_address(route->field_1B0)))->frame = 0;
            }
        }
        break;

    default:
        route_task_release_models(task);
        break;
    }
}

/* --- 0x800CD924: task of the scrolling trail model on a lobbed projectile --- */

/*
 * lobbed_projectile_trail_task: task of the scrolling trail model on a lobbed projectile.
 *
 * Game: takes model 7, copies the projectile's pose and scrolls its texture every frame.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void lobbed_projectile_trail_task(LobbedProjectileTrailTaskObject *object) {
    LobbedProjectileTrailTaskState *state = object->state_08;
    LobbedProjectileTrailTaskRoute *route = object->route_24;
    LobbedProjectileTrailTaskRoute *source;

    if ((state->flags_18 & 0x40) == 0) {
        source = state->route_24;
        if (source->field_184 != 0) {
            object->status_19 = 0xFF;
        }
    } else {
        source = 0;
        object->status_19 = 0xFF;
    }

    switch (object->status_19) {
    case 0:
    case 0xFE:
        field_object_select_model(route, 7);
        object_textures_register(route);
        route->field_16E = 0;
        texcoord_clear_tree_flags(((void *)skies_host_address(route->field_E4)));
        object->status_19 = 1;
        break;
    case 1:
        route->field_38 = source->field_38;
        route->field_3C = source->field_3C;
        route->field_40 = source->field_40;
        route->field_44 = source->field_44;
        route->field_48 = source->field_48;
        route_object_draw_plain_wrapped(route);
        texcoord_translate_tree(((void *)skies_host_address(route->field_E4)), 0, -8, 1);
        break;
    default:
        route_task_release_models(object);
        break;
    }
}

/* --- 0x800CDA38: task of a projectile lobbed to a target --- */

/*
 * lobbed_projectile_task: task of a projectile lobbed to a target.
 *
 * Game: works out a ballistic arc to the target in its parameters, spawns its trail and three
 *   flames, flies turning along its velocity and every other frame throws off one to three
 *   fragments; on reaching the target height spawns three bursts with a sound and waits for them.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void lobbed_projectile_task(LobbedProjectileTaskTask *task)
{
    s32 i;
    LobbedProjectileTaskRoute *route;
    LobbedProjectileTaskRoute *source;
    LobbedProjectileTaskTask *child;
    LobbedProjectileTaskSpec *spec;
    s32 saved;
    f32 scale;

    route = task->route_24;
    if ((task->state_08->flags_18 & 0x40) == 0) {
        source = task->state_08->route_24;
    } else {
        source = 0;
        task->status_19 = 0xFF;
    }

    switch (task->status_19) {
    case 0:
    case 0xFE:
        field_object_select_model(route, 3);
        object_textures_register(route);
        spec = ((LobbedProjectileTaskSpec *)skies_host_address(((RouteBackref *)skies_host_address(route->resource_1C8))->spec));
        route->target_x_104 = 0.01f * (f32)spec->x_30;
        route->target_y_108 = 0.01f * (f32)spec->y_34;
        route->target_z_10C = 0.01f * (f32)spec->z_38;
        scale = 0.01f * (f32)spec->speed_2C;
        route->step_y_060 = math_signed_sqrt(0.4f * scale);
        scale = 10.0f * route->step_y_060;
        route->step_x_05C = (route->target_x_104 - route->x_038) / scale;
        route->step_z_064 = (route->target_z_10C - route->z_040) / scale;
        route->gravity_15C = -0.2f;
        route->field_16E = 0;
        route_task_spawn_with_object(task, lobbed_projectile_trail_task, route->id_178, ((RouteBackref *)skies_host_address(route->resource_1C8)));
        for (i = 0; i < 3; i++) {
            child = route_task_spawn_with_object(task, lobbed_projectile_flame_task, route->id_178, ((RouteBackref *)skies_host_address(route->resource_1C8)));
            if (child != 0 && child->route_24 != 0) {
                child->route_24->index_202 = i;
            }
        }
        task->status_19 = 1;
        route->ier_180 = 2;
        break;
    case 1:
        if (source->done_184 == 0) {
            saved = route->rotation_044[2];
            angle_pitch_and_yaw_of_vector(route->rotation_044, &route->step_x_05C);
            route->rotation_044[2] = saved + 0x1000;
            route_object_draw_plain_wrapped(route);
            if (route->y_03C < route->target_y_108) {
                task->status_19 = 2;
                for (i = 0; i < 3; i++) {
                    child = route_task_spawn_with_object(task, lobbed_burst_part_task, route->id_178, ((RouteBackref *)skies_host_address(route->resource_1C8)));
                    if (child != 0 && child->route_24 != 0) {
                        child->route_24->x_038 = route->x_038;
                        child->route_24->y_03C = route->y_03C;
                        child->route_24->z_040 = route->z_040;
                        child->route_24->index_200 = i;
                        route->count_1FC++;
                        if (i == 0) {
                            bound_sfx_start(1, 5, 8, 0, child, 0.0f, 0.0f, 0.0f, 500.0f);
                        }
                    }
                }
            } else {
                route->ier_180--;
                if (route->ier_180 == 0) {
                    i = (s32)(2.0f * (3.0517578e-5f * (f32)game_rand()));
                    i++;
                    do {
                        child = route_task_spawn_with_object(task, lobbed_fragment_task, route->id_178, ((RouteBackref *)skies_host_address(route->resource_1C8)));
                        if (child != 0 && child->route_24 != 0) {
                            child->route_24->phase_206 = route->phase_206;
                            child->route_24->seed_20C = (s32)(65536.0f * (3.0517578e-5f * (f32)game_rand()));
                            child->route_24->x_038 = route->x_038;
                            child->route_24->y_03C = route->y_03C;
                            child->route_24->z_040 = route->z_040;
                            child->route_24->dest_x_0CC = route->step_x_05C;
                            child->route_24->dest_y_0D0 = route->step_y_060;
                            child->route_24->dest_z_0D4 = route->step_z_064;
                            route->phase_206 = (route->phase_206 + 1) % 3;
                        }
                    } while (--i > 0);
                    route->ier_180 = 2;
                }
            }
        } else {
            task->status_19 = 4;
        }
        route->x_038 += route->step_x_05C;
        route->y_03C += route->step_y_060;
        route->z_040 += route->step_z_064;
        route->step_y_060 += route->gravity_15C;
        break;
    case 2:
        if (route->field_204 <= 0 && route->count_1FC <= 0) {
            task->status_19 = 4;
            route->done_184 = 1;
        }
        break;
    default:
        if (source != 0) {
            source->field_1FE--;
        }
        route_task_release_models(task);
        break;
    }
}

/* --- 0x800CDEF4: task of one part of a launch or landing burst --- */

/*
 * lobbed_burst_part_task: task of one part of a launch or landing burst.
 *
 * Game: plays model and motion 0 to 2 once at the given place and tells its parent when done.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void lobbed_burst_part_task(LobbedBurstPartTaskTask *task) {
    LobbedBurstPartTaskState *state = *(LobbedBurstPartTaskState **)((u8 *)task + 0x08);
    FieldActor *route = task->route_24;
    FieldActor *source;

    if ((state->flags_18 & 0x40) == 0) {
        source = state->route_24;
    } else {
        source = 0;
        task->state_19 = 0xFF;
    }

    switch (task->state_19) {
    case 0:
    case 0xFE:
        {
            s32 index = route->delay_200 % 3;
            field_object_select_model(route, index);
            route->current_E8 = actor_record_motion_entry(route, index);
            route->secondary_EC = actor_record_motion_entry(route, index + 3);
            route->step_190 =
                0.01f * (f32)((LobbedBurstPartTaskRecord *)skies_host_address(((LobbedBurstPartTaskController *)skies_host_address(route->input))->record_10))->field_24;
            object_textures_register(route);
            task->state_19 = 1;
        }
        break;
    case 1:
        if (source->mode_184 == 0) {
            route_object_draw_with_textures(route);
            if (route->mode_198 != 0) {
                task->state_19 = 3;
            }
        } else {
            task->state_19 = 3;
        }
        break;
    default:
        if (source != 0) {
            source->delay--;
        }
        route_task_release_models(task);
        break;
    }
}

/* --- 0x800CE064: task of an object that lobs projectiles --- */

/*
 * lobber_task: task of an object that lobs projectiles.
 *
 * Game: on a timer from its parameters, while shown and when the last shot has finished, spawns
 *   three burst parts with a sound and one lobbed projectile.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void lobber_task(RouteTask *task) {
    FieldActor *route = task->route_24;
    u8 state = task->state_19;

    switch (state) {
    case 0:
    case 0xFE:
        {
            s32 ready = 0;
            RouteController *controller = ((RouteController *)skies_host_address(route->input));

            if (controller != 0 && ((RouteControllerRecord *)skies_host_address(controller->record_10))->ready_00 >= 0x0E &&
                ((RouteControllerRecord *)skies_host_address(controller->record_14))->ready_00 >= 0x0C &&
                ((RouteControllerRecord *)skies_host_address(controller->record_1C))->ready_00 >= 6) {
                ready = 1;
            }
            task->state_19 = ready == 0 ? 3 : 1;
        }
        break;
    case 1:
        route->timer = ((RouteControllerRecord *)skies_host_address(((RouteController *)skies_host_address(route->input))->record_10))->value_28;
        task->state_19 = 2;
        /* fall through */
    case 2:
        if (fade_layer_object_shown(route) != 0) {
            s32 value = route->timer;

            if (value > 0) {
                value--;
            }
            route->timer = value;
            if (value <= 0) {
                if (route->delay == 0 && route->timer_1FE == 0 &&
                    route->sound_b == 0) {
                    s32 i;

                    task->state_19 = 1;
                    for (i = 0; i < 3; i++) {
                        RouteTask *child = route_task_spawn_with_object(
                            task, (void *)lobbed_burst_part_task, route->selector_178,
                            (void *)((RouteController *)skies_host_address(route->input)));

                        if (child != 0 && child->route_24 != 0) {
                            child->route_24->position.x = route->position.x;
                            child->route_24->position.y = route->position.y;
                            child->route_24->position.z = route->position.z;
                            child->route_24->delay_200 = (s16)i;
                            route->delay++;
                            if (i == 0) {
                                bound_sfx_start(1, 5, 7, 0, child, 0.0f,
                                            0.0f, 0.0f, 500.0f);
                            }
                        }
                    }

                    {
                        RouteTask *child = route_task_spawn_with_object(
                            task, (void *)lobbed_projectile_task, route->selector_178,
                            (void *)((RouteController *)skies_host_address(route->input)));
                        if (child != 0 && child->route_24 != 0) {
                            route->timer_1FE++;
                        }
                    }
                } else {
                    route->timer = 1;
                }
            }
        }
        break;
    case 4:
    case 0xFF:
        route_task_release(task);
        break;
    default:
        break;
    }
}
