/*
 * ground_triggers: ground trigger actors and the field spray task..
 */

#include "guest.h"
#include "task.h"
#include "vec3f.h"
#include "field_actor.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed int s32;
typedef float f32;
typedef double f64;

typedef struct GroundTriggerSetupPayload {
    s32 field_00;
    u8 pad_04[0x20];
    s32 field_24;
    s32 field_28;
    s32 field_2C;
    s32 field_30;
    s32 field_34;
    s32 field_38;
    s32 field_3C;
    s32 field_40;
} GroundTriggerSetupPayload;

typedef struct GroundTriggerSetupResource {
    u8 pad_00[4];
    u32 field_04;
    u8 pad_08[8];
    GuestPtr payload_10;
} GroundTriggerSetupResource;

typedef struct GroundTriggerSetupState {
    u8 pad_00[0x19];
    u8 state_19;
} GroundTriggerSetupState;

typedef struct GroundTriggerSetupOwner {
    u8 pad_00[0x38];
    f32 field_38;
    u8 pad_3C[4];
    f32 field_40;
    u8 pad_44[4];
    s32 field_48;
    u8 pad_4C[0x10C];
    Vec3f vector_158;
    u8 pad_164[0x54];
    GuestPtr collision_1B8;
    u8 pad_1BC[0x0C];
    GuestPtr record_1C8;
    u8 pad_1CC[0x40];
    s32 field_20C;
    s32 field_210;
    u8 pad_214[0x38];
    f32 field_24C;
    f32 field_250;
    f32 field_254;
    f32 field_258;
} GroundTriggerSetupOwner;

typedef struct InnerState {
    u8 pad_000[0x38];
    float x_38;
    float y_3C;
    float z_40;
    u8 pad_044[0x114];
    Vec3f vector_158;
    u8 pad_164[0x16];
    u16 message_17A;
    u8 pad_17C[0x3C];
    GuestPtr resource_1B8;
    u8 pad_1BC[0x50];
    int value_20C;
    u8 pad_210[0x3C];
    float scale_24C;
    float angle_250;
    float min_x_254;
    float min_z_258;
} InnerState;

typedef struct Controller {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    InnerState *inner_24;
} Controller;

typedef struct {
    u8 pad_00[4];
    void *resource_04;
    void *object_08;
    Vec3f position_0C;
    s32 angle_18;
    s32 angle_1C;
    s32 angle_20;
    Vec3f size_24;
    Vec3f velocity_30;
    s32 spin_3C;
    s32 spin_40;
    s32 spin_44;
    f32 damping_48;
    f32 gravity_4C;
    s32 lifetime_50;
} EffectChild;

typedef struct Task {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    EffectChild *child_24;
} Task;

typedef struct {
    u8 pad_00[4];
    f32 chance_04;
    f32 size_08;
    f32 horizontal_scale_0C;
    f32 vertical_offset_10;
    f32 distance_scale_14;
    f32 speed_18;
    f32 gravity_1C;
    f32 spread_20;
    s32 spin_range_24;
    s32 lifetime_28;
    f32 minimum_distance_2C;
    f32 child_size_30;
    u8 pad_34[4];
    f32 height_offset_38;
    f32 height_range_3C;
    s32 type_40;
} EffectConfig;

typedef struct {
    u8 pad_00[0x10];
    GuestPtr effect_10;
} RouteConfig;

typedef struct {
    u8 pad_00[0x1C8];
    GuestPtr route_config_1C8;
    u8 pad_1CC[0x40];
    s32 sound_active_20C;
    s32 effect_active_210;
    u8 pad_214[0x28];
    s32 sound_handle_23C;
} Owner;

typedef struct {
    u8 pad_00[0xE4];
    GuestPtr object_E4;
    u8 pad_E8[0x18];
    GuestPtr resource_100;
} OwnerFields;

typedef struct {
    u8 pad_00[0x24];
    u16 flags_24;
} Collision;

typedef struct {
    u8 pad_00[0x38];
    Vec3f position_38;
    u8 pad_44[0xC0];
    f32 origin_x_104;
    u8 pad_108[4];
    f32 origin_z_10C;
    u8 pad_110[0xA8];
    GuestPtr collision_1B8;
} WorldObject;

typedef struct ModelDrawPosedLitArgs {
    void *field_00;
    void *field_04;
    f32 field_08;
    f32 field_0C;
    f32 field_10;
    s32 field_14;
    s32 field_18;
    s32 field_1C;
    f32 field_20;
    f32 field_24;
    f32 field_28;
} ModelDrawPosedLitArgs;

typedef struct FieldSprayChildChild {
    void *field_00;
    union {
        ModelDrawPosedLitArgs args_04;
        struct {
            u8 pad_args[0x34];
            f32 value_30;
            f32 value_34;
            f32 value_38;
            s32 value_3C;
            s32 value_40;
            s32 value_44;
            f32 scale_48;
            f32 step_4C;
            s32 counter_50;
        };
    };
} FieldSprayChildChild;

typedef struct FieldSprayChildTask {
    u8 pad_00[0x08];
    struct FieldSprayChildTask *parent_08;
    u8 pad_0C[0x8];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    FieldSprayChildChild *child_24;
} FieldSprayChildTask;

_Static_assert(__builtin_offsetof(GroundTriggerSetupResource, payload_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(GroundTriggerSetupState, state_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(GroundTriggerSetupOwner, vector_158) == 0x158, "actor +0x158 keeps its retail offset");
_Static_assert(__builtin_offsetof(GroundTriggerSetupOwner, collision_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(GroundTriggerSetupOwner, record_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(GroundTriggerSetupOwner, field_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(GroundTriggerSetupOwner, field_258) == 0x258, "actor +0x258 keeps its retail offset");
_Static_assert(sizeof(GroundTriggerSetupOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(InnerState, message_17A) == 0x17A, "actor +0x17A keeps its retail offset");
_Static_assert(__builtin_offsetof(InnerState, resource_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(InnerState, value_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(InnerState, min_z_258) == 0x258, "actor +0x258 keeps its retail offset");
_Static_assert(sizeof(InnerState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Controller, state_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(Controller, inner_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(Task, state_19) == __builtin_offsetof(SkiesTask, state), "task state is +0x19");
_Static_assert(__builtin_offsetof(Task, child_24) == __builtin_offsetof(SkiesTask, slots), "task slot 0 is host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(RouteConfig, effect_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(Owner, route_config_1C8) == 0x1C8, "actor field record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(Owner, sound_active_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(Owner, sound_handle_23C) == 0x23C, "actor +0x23C keeps its retail offset");
_Static_assert(sizeof(Owner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(OwnerFields, object_E4) == 0xE4, "actor model root slot is retail +0xE4");
_Static_assert(__builtin_offsetof(OwnerFields, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(sizeof(OwnerFields) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(WorldObject, origin_z_10C) == 0x10C, "actor +0x10C keeps its retail offset");
_Static_assert(__builtin_offsetof(WorldObject, collision_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(sizeof(WorldObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(FieldSprayChildChild, args_04) == 0x08, "field_spray_task's EffectChild: args at host +0x08");
_Static_assert(__builtin_offsetof(FieldSprayChildChild, args_04.field_28) == 0x38, "field_spray_task's EffectChild: size ends at host +0x3C");
_Static_assert(__builtin_offsetof(FieldSprayChildChild, value_30) == 0x3C, "field_spray_task's EffectChild: velocity at host +0x3C");
_Static_assert(__builtin_offsetof(FieldSprayChildChild, scale_48) == 0x54, "field_spray_task's EffectChild: damping at host +0x54");
_Static_assert(__builtin_offsetof(FieldSprayChildChild, counter_50) == 0x5C, "field_spray_task's EffectChild: lifetime at host +0x5C");
_Static_assert(sizeof(FieldSprayChildChild) == 0x60, "the host payload is 0x60 bytes (retail 0x5C; task_create_payload_after_parent allocates twice that)");
_Static_assert(__builtin_offsetof(FieldSprayChildTask, parent_08) == __builtin_offsetof(SkiesTask, parent), "task parent is host +0x08");
_Static_assert(__builtin_offsetof(FieldSprayChildTask, flags_18) == __builtin_offsetof(SkiesTask, flags), "task flags are +0x18");
_Static_assert(__builtin_offsetof(FieldSprayChildTask, child_24) == __builtin_offsetof(SkiesTask, slots), "task slot 0 is host +0x28 (task.h)");

extern const char ground_trigger_message[];
extern u32 event_flag_bits[];
extern int player_ship_placed;
extern FieldActor *player_actor;

extern void model_draw_posed_lit(ModelDrawPosedLitArgs *args);
extern void ship_push_add(void *object, float angle);
extern void route_task_release(Controller *self);
extern void *model_chunk_skip_known_header(void *object);
extern void debug_print_compiled_out(const char *format, ...);
extern void matrix_transform_point(Vec3f *destination, const Vec3f *source, s32 transform);
extern void arena_free_list0_clone(void *resource);
extern void sound_request_stop_by_id(s32 handle);
extern s32 sound_effect_play(s32 first, s32 second, s32 third);
extern int ground_floor_position(Vec3f *position, void *resource);
extern void *ground_probe_state_new(s32 first, s32 second, s32 third);
extern Task *task_create_payload_after_parent(Task *parent, void *callback, s32 size);
extern void texture_cache_release_list(void *resource, s32 mode);
extern void texture_cache_register_list(void *resource);
extern s32 game_rand(void);
extern float math_signed_sqrt(double value);
extern void *memcpy(void *destination, const void *source, u32 length);

void ground_trigger_setup(GroundTriggerSetupState *state, GroundTriggerSetupOwner *owner);
void ground_trigger_task(Controller *self);
void field_spray_task(Task *task);
void field_spray_child(FieldSprayChildTask *task);

/* --- 0x8019BED8: set up a ground trigger actor from its record --- */

/*
 * Departure from the decomp: the actor (the task's 0x270-byte payload) keeps its retail layout, so its
 * collision (+0x1B8, the ground_probe_state_new collision state, stored with GUEST()) and field
 * record (+0x1C8, read through HOST()) slots hold guest addresses (guest.h), as does
 * the record's parameter list (+0x10, model_data.h). The decomp's `void *` at +0x1B8
 * moved every later field by four bytes and its record reads took 8 bytes.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Sets the task to state 5, takes a collision state for the record's key and, for a
 * parameter list of kind 15 (mode 0) or 16 (mode 1) whose third range word exceeds
 * the fourth, keeps the flag index and mode (+0x20C/+0x210) and converts the motion
 * parameters into +0x24C..+0x258 (mode 0 also the rotation angle and the vector at
 * +0x158, then state 3; mode 1 the position x/z, then state 4).
 */

void ground_trigger_setup(GroundTriggerSetupState *state, GroundTriggerSetupOwner *owner) {
    GroundTriggerSetupResource *resource;
    GroundTriggerSetupPayload *payload;
    s32 type;
    s32 mode;

    state->state_19 = 5;
    resource = (GroundTriggerSetupResource *)HOST(owner->record_1C8);
    if (resource == 0) {
        return;
    }

    owner->collision_1B8 = GUEST(ground_probe_state_new(0xFFFF, (u16)resource->field_04, 2));
    if (owner->collision_1B8 == 0) {
        return;
    }

    payload = (GroundTriggerSetupPayload *)HOST(resource->payload_10);
    if (payload == 0) {
        return;
    }
    type = payload->field_00;
    if (type <= 10) {
        return;
    }

    owner->field_20C = payload->field_24;
    mode = payload->field_28;
    owner->field_210 = mode;
    if (mode == 0) {
        if ((u32)type != 15) {
            return;
        }
        if (payload->field_34 > payload->field_38) {
            owner->field_24C = 0.0001f * (f32)payload->field_2C;
            owner->field_250 = 0.0001f * (f32)payload->field_30;
            owner->field_254 = 0.01f * (f32)payload->field_34;
            owner->field_258 = 0.01f * (f32)payload->field_38;
            owner->field_48 = (s32)(182.04445f *
                                    (0.01f * (f32)payload->field_3C));
            owner->vector_158.y = 0.0f;
            owner->vector_158.x = 0.0f;
            owner->vector_158.z = -owner->field_24C;
            matrix_transform_point(&owner->vector_158, &owner->vector_158,
                        owner->field_48);
            state->state_19 = 3;
        }
        return;
    }

    if (mode != 1) {
        return;
    }
    if ((u32)type != 16) {
        return;
    }
    if (payload->field_34 > payload->field_38) {
        owner->field_24C = 0.0001f * (f32)payload->field_2C;
        owner->field_250 = 0.0001f * (f32)payload->field_30;
        owner->field_254 = 0.01f * (f32)payload->field_34;
        owner->field_258 = 0.01f * (f32)payload->field_38;
        owner->field_38 = 0.01f * (f32)payload->field_3C;
        owner->field_40 = 0.01f * (f32)payload->field_40;
        owner->vector_158.y = 0.0f;
        state->state_19 = 4;
    }
}

/* --- 0x8019C190: a ground trigger actor task --- */

/*
 * Departure from the decomp: the task's
 * slot 0 is at host +0x28 (task.h); the actor (its 0x270-byte payload) keeps its
 * retail layout, so its collision slot (+0x1B8, the ground_probe_state_new collision state) is a
 * guest address (guest.h), read through HOST(). The decomp's `void *` there moved
 * every later field by four bytes. The unused task word the decomp declared past
 * slot 0 (+0x1C8) is dropped.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * States 0, 1 and 0xFE wait for the player and player_ship_placed, then set up the actor
 * (ground_trigger_setup, as state 2). States 3 and 4 act while the flag at +0x20C is clear,
 * the player's height is within +0x258..+0x254 and the player stands on the
 * trigger's ground (ground_floor_position): state 3 applies the vector at +0x158 with the
 * angle at +0x250 (ship_push_add), state 4 first points it at the player, scaled by
 * +0x24C. State 5 reports the record key; the others free the collision state and
 * release the task (route_task_release).
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

void ground_trigger_task(Controller *self) {
    InnerState *inner;
    float x;
    float z;
    int result;

    inner = self->inner_24;

    switch (self->state_19) {
    case 0:
    case 1:
    case 0xFE:
        if (player_actor == 0 || player_ship_placed == 0) {
            self->state_19 = 1;
            return;
        }
        /* Fall through. */
    case 2:
        ground_trigger_setup(self, inner);
        return;

    case 3: {
        u32 active;

        if (inner->value_20C >= 0) {
            active = event_flag_bits[((u32)inner->value_20C) >> 5] &
                     (1 << (((u32)inner->value_20C) & 0x1F));
            active = (u32)(-active | active) >> 31;
            if (active != 0) {
                result = 0;
                goto state3_result;
            }
        }
        if (inner->min_x_254 < player_actor->position.y ||
            inner->min_z_258 > player_actor->position.y) {
            result = 0;
        } else {
            Vec3f position;
            position.x = player_actor->position.x;
            position.y = player_actor->position.y;
            position.z = player_actor->position.z;
            result = ground_floor_position(&position, HOST(inner->resource_1B8));
        }
state3_result:
        if (result == 0) {
            return;
        }

        ship_push_add((u8 *)inner + 0x158, inner->angle_250);
        return;
    }

    case 4: {
        u32 active;

        if (inner->value_20C >= 0) {
            active = event_flag_bits[((u32)inner->value_20C) >> 5] &
                     (1 << (((u32)inner->value_20C) & 0x1F));
            active = (u32)(-active | active) >> 31;
            if (active != 0) {
                result = 0;
                goto state4_result;
            }
        }
        if (inner->min_x_254 < player_actor->position.y ||
            inner->min_z_258 > player_actor->position.y) {
            result = 0;
        } else {
            Vec3f position;
            position.x = player_actor->position.x;
            position.y = player_actor->position.y;
            position.z = player_actor->position.z;
            result = ground_floor_position(&position, HOST(inner->resource_1B8));
        }
state4_result:
        if (result == 0) {
            return;
        }

        x = player_actor->position.z - inner->z_40;
        z = player_actor->position.x - inner->x_38;
        {
            float squared_distance = z * z + x * x;
            if (9.999999e-9f < squared_distance) {
                float distance = math_signed_sqrt(squared_distance);
                float scale = inner->scale_24C / distance;
                inner->vector_158.x = z * scale;
                inner->vector_158.z = x * scale;
                ship_push_add((u8 *)inner + 0x158, inner->angle_250);
            }
        }
        return;
    }

    case 5:
        debug_print_compiled_out(ground_trigger_message, inner->message_17A);
        return;

    default:
        if (inner->resource_1B8 != 0) {
            arena_free_list0_clone(HOST(inner->resource_1B8));
            inner->resource_1B8 = 0;
        }
        route_task_release(self);
        return;
    }
}

/* --- 0x8019C424: field spray task: player-relative effect children and the type-8 sound --- */

#define COLLISION(actor) ((Collision *)HOST((actor)->collision_1B8))

/*
 * Departure from the decomp: the task header is the host SkiesTask (task.h), so
 * the owner in slot 0 is read at host +0x28 (the decomp's raw read used retail +0x24)
 * and a child's inline payload is SKIES_TASK_PAYLOAD (host +0x80, retail +0x40). The
 * owner (a 0x270-byte actor) keeps its retail layout, so its model root (+0xE4),
 * texture list (+0x100) and field record (+0x1C8) slots hold guest addresses
 * (guest.h), read through HOST(), as do the record's parameter list (+0x10,
 * model_data.h) and the player actor's (player_actor) collision slot (+0x1B8). The
 * child's payload (field_spray_child's, 0x5C retail bytes) keeps the host view the decomp
 * declares and holds the host pointers; the collision node keeps the decomp's view.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Does nothing without the player. State 0 registers the owner's textures and falls
 * into state 1, which, when the player stands on collision of the configured type and
 * within its height range and has moved far enough, marks the effect active and at
 * random spawns a child (field_spray_child) with a randomised position, rotation, size,
 * velocity and spin from the config. State 0xFF releases the textures, stops the sound
 * and ends the task. For type 8 an active frame starts the sound (sound_effect_play(8, 5, 8))
 * once and an idle frame stops it.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

void field_spray_task(Task *task)
{
    EffectConfig *config;
    Owner *owner = *(Owner **)((u8 *)task + 0x28);
    config = (EffectConfig *)HOST(((RouteConfig *)HOST(owner->route_config_1C8))->effect_10);

    if ((*(WorldObject * *)&player_actor) != 0) {
        switch (task->state_19) {
        case 0:
            texture_cache_register_list(HOST(((OwnerFields *)owner)->resource_100));
            task->state_19++;
            /* fall through */
        case 1: {
            f32 delta_x = (*(WorldObject * *)&player_actor)->position_38.x - (*(WorldObject * *)&player_actor)->origin_x_104;
            f32 delta_z = (*(WorldObject * *)&player_actor)->position_38.z - (*(WorldObject * *)&player_actor)->origin_z_10C;
            f32 distance = math_signed_sqrt(delta_x * delta_x + delta_z * delta_z);
            u16 collision_flags = COLLISION((*(WorldObject * *)&player_actor))->flags_24;
            u8 collision_active = (u8)(collision_flags >> 8);
            u8 collision_type = (u8)((collision_flags >> 8) & 0x7F);

            if (collision_active != 0 && collision_type == config->type_40) {
                Vec3f position;
                memcpy(&position, &(*(WorldObject * *)&player_actor)->position_38, sizeof(position));
                ground_floor_position(&position, COLLISION((*(WorldObject * *)&player_actor)));
                if (!((*(WorldObject * *)&player_actor)->position_38.y < position.y) &&
                    !((*(WorldObject * *)&player_actor)->position_38.y > position.y + config->height_range_3C) &&
                    distance > config->minimum_distance_2C) {
                    owner->effect_active_210 = 1;
                    if (3.0517578125e-05f * (f32)game_rand() > config->chance_04) {
                        Task *child_task = task_create_payload_after_parent(task, field_spray_child, 0x5C);
                        if (child_task != 0) {
                            f32 speed = config->speed_18 *
                                        (3.0517578125e-05f * (f32)game_rand());
                            f32 turn = 3.0517578125e-05f * (f32)game_rand();
                            child_task->child_24 = (EffectChild *)SKIES_TASK_PAYLOAD(child_task);
                            child_task->child_24->resource_04 = HOST(((OwnerFields *)owner)->resource_100);
                            child_task->child_24->object_08 =
                                model_chunk_skip_known_header(HOST(((OwnerFields *)owner)->object_E4));
                            child_task->child_24->position_0C.y = (*(WorldObject * *)&player_actor)->position_38.y +
                                                   config->height_offset_38;
                            child_task->child_24->angle_18 = (s32)(65536.0f *
                                                   (3.0517578125e-05f * (f32)game_rand()));
                            child_task->child_24->angle_1C = (s32)(65536.0f *
                                                   (3.0517578125e-05f * (f32)game_rand()));
                            child_task->child_24->angle_20 = (s32)(65536.0f *
                                                   (3.0517578125e-05f * (f32)game_rand()));
                            child_task->child_24->size_24.x = config->child_size_30;
                            child_task->child_24->size_24.y = config->child_size_30;
                            child_task->child_24->size_24.z = config->child_size_30;
                            child_task->child_24->lifetime_50 = config->lifetime_28;
                            child_task->child_24->damping_48 = config->size_08;
                            child_task->child_24->gravity_4C = config->gravity_1C;
                            child_task->child_24->spin_3C = (s32)((f32)config->spin_range_24 *
                                                  (3.0517578125e-05f * (f32)game_rand()));
                            child_task->child_24->spin_40 = (s32)((f32)config->spin_range_24 *
                                                  (3.0517578125e-05f * (f32)game_rand()));
                            child_task->child_24->spin_44 = (s32)((f32)config->spin_range_24 *
                                                  (3.0517578125e-05f * (f32)game_rand()));
                            {
                            if (3.0517578125e-05f * (f32)game_rand() > 0.5f) {
                                f32 base_position;
                                s32 cross_direction;
                                base_position = delta_x * speed + (*(WorldObject * *)&player_actor)->position_38.x;
                                child_task->child_24->position_0C.x = config->spread_20 * (f32)(
                                    (delta_z > 0.0f) - (delta_z < 0.0f)) +
                                    base_position;
                                cross_direction = (delta_x > 0.0f) -
                                                  (delta_x < 0.0f);
                                base_position = delta_z * speed + (*(WorldObject * *)&player_actor)->position_38.z;
                                child_task->child_24->position_0C.z = -((config->spread_20 * (f32)cross_direction) -
                                    base_position);
                                child_task->child_24->velocity_30.x = turn *
                                    (delta_z * config->horizontal_scale_0C) + delta_x;
                                child_task->child_24->velocity_30.y = distance * config->distance_scale_14 *
                                    (3.0517578125e-05f * (f32)game_rand()) + config->vertical_offset_10;
                                child_task->child_24->velocity_30.z = -(turn *
                                    (delta_x * config->horizontal_scale_0C) - delta_z);
                            } else {
                                f32 base_position;
                                s32 cross_direction;
                                base_position = delta_x * speed + (*(WorldObject * *)&player_actor)->position_38.x;
                                child_task->child_24->position_0C.x = -(config->spread_20 * (f32)(
                                    (delta_z > 0.0f) - (delta_z < 0.0f)) -
                                    base_position);
                                cross_direction = (delta_x > 0.0f) -
                                                  (delta_x < 0.0f);
                                base_position = delta_z * speed + (*(WorldObject * *)&player_actor)->position_38.z;
                                child_task->child_24->position_0C.z = config->spread_20 * (f32)cross_direction +
                                    base_position;
                                child_task->child_24->velocity_30.x = -(turn *
                                    (delta_z * config->horizontal_scale_0C) - delta_x);
                                child_task->child_24->velocity_30.y = distance * config->distance_scale_14 *
                                    (3.0517578125e-05f * (f32)game_rand()) + config->vertical_offset_10;
                                child_task->child_24->velocity_30.z = turn *
                                    (delta_x * config->horizontal_scale_0C) + delta_z;
                            }
                            }
                        }
                    }
                }
            }
        }
            break;
        case 0xFF:
            if (((OwnerFields *)owner)->resource_100 != 0) {
                texture_cache_release_list(HOST(((OwnerFields *)owner)->resource_100), 0);
            }
            if (owner->sound_active_20C != 0) {
                owner->sound_active_20C = 0;
                sound_request_stop_by_id(owner->sound_handle_23C);
            }
            route_task_release(task);
            return;
        }

        if (config->type_40 == 8) {
            if (owner->effect_active_210 != 0) {
                owner->effect_active_210 = 0;
                if (owner->sound_active_20C == 0) {
                    owner->sound_active_20C = 1;
                    owner->sound_handle_23C = sound_effect_play(8, 5, 8);
                    return;
                }
            } else if (owner->sound_active_20C != 0) {
                owner->sound_active_20C = 0;
                sound_request_stop_by_id(owner->sound_handle_23C);
            }
        }
    }
}

#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x8019CB80: field spray child: move and draw one particle --- */

/*
 * Departure from the decomp: the child's payload is a host block that its creator field_spray_task fills
 * through its own view (EffectChild): two host pointers, then the draw record's
 * position, rotation and size, with the velocity right after them at host +0x3C, the
 * spin at +0x48, the damping and gravity at +0x54 and +0x58 and the lifetime at +0x5C.
 * The decomp's view embedded the draw record as model_draw_posed_lit's struct, whose host size
 * pads to 0x38, so it read the velocity from +0x40 and the lifetime from +0x60, 4
 * bytes past what the creator wrote. Here the fields after the draw record sit where
 * the creator puts them; the draw record keeps model_draw_posed_lit's view (host +0x08).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header).
 *
 * Ends with its parent (parent flag 0x40). State 0 adds the velocity and spin to the
 * position and rotation, pulls the vertical speed down by the gravity, damps the
 * horizontal speed, draws (model_draw_posed_lit) and counts the lifetime down, moving to state
 * 0xFF at 0; state 0xFF ends the task.
 */

/* The args record's host struct is 0x38 bytes (its 8-byte alignment pads the 0x34
 * bytes of fields), but the creator packs the velocity right after them, so the
 * fields that follow overlay that padding. */

void field_spray_child(FieldSprayChildTask *task) {
    FieldSprayChildChild *child;

    child = task->child_24;
    if ((task->parent_08->flags_18 & 0x40) != 0) {
        task->flags_18 |= 0x40;
        return;
    }

    switch (task->state_19) {
    case 0:
        child->args_04.field_08 += child->value_30;
        child->args_04.field_0C += child->value_34;
        child->args_04.field_10 += child->value_38;
        child->args_04.field_14 += child->value_3C;
        child->args_04.field_18 += child->value_40;
        child->args_04.field_1C += child->value_44;
        child->value_34 -= child->step_4C;
        child->value_30 *= child->scale_48;
        child->value_38 *= child->scale_48;
        model_draw_posed_lit(&child->args_04);
        child->counter_50--;
        if (child->counter_50 <= 0) {
            task->state_19 = 0xff;
        }
        break;
    case 0xff:
        task->flags_18 |= 0x40;
        break;
    }
}
