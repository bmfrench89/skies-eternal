/*
 * wake_ripples: wake sprites behind the player, swinging effect sprites and ripples..
 */

#include "guest.h"
#include "task.h"
#include "effect_quad.h"
#include "vec3f.h"
#include "field_actor.h"

typedef signed int s32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef float f32;
typedef double f64;
typedef signed short s16;

#define EFFECT_SIZE 0x54

typedef struct PlayerWakeSpritesSpec {
    f32 chance_00;
    f32 distance_04;
    f32 band_08;
    s32 kind_0C;
    s32 turn_10;
    s32 life_14;
    f32 speed_18;
    f32 spread_1C;
    f32 stretch_20;
    f32 scale_x_24;
    f32 scale_y_28;
    f32 fade_2C;
} PlayerWakeSpritesSpec;

typedef struct PlayerWakeSpritesParameters {
    u32 option_count_00;
    PlayerWakeSpritesSpec spec_04;
} PlayerWakeSpritesParameters;

typedef struct PlayerWakeSpritesController {
    u8 pad_00[0x10];
    GuestPtr parameters_10;
} PlayerWakeSpritesController;

typedef struct PlayerWakeSpritesRoute {
    u8 pad_00[0xE4];
    GuestPtr model_E4;
    u8 pad_E8[0x18];
    GuestPtr resource_100;
    u8 pad_104[0xC4];
    GuestPtr controller_1C8;
    u8 pad_1CC[0x40];
    s32 sound_20C;
    u8 pad_210[0x2C];
    u32 handle_23C;
} PlayerWakeSpritesRoute;

typedef struct PlayerWakeSpritesCollision {
    u8 pad_00[0x24];
    u16 flags_24;
} PlayerWakeSpritesCollision;

typedef struct PlayerWakeSpritesEffect {
    void *resource_00;
    void *model_04;
    f32 x_08;
    f32 y_0C;
    f32 z_10;
    u8 pad_14[4];
    s32 angle_18;
    u8 pad_1C[0x10];
    f32 velocity_x_2C;
    u8 pad_30[4];
    f32 velocity_z_34;
    f32 stretch_38;
    f32 fade_3C;
    s32 turn_40;
    u8 pad_44[4];
    s32 life_48;
    s32 *sound_4C;
    s32 side_50;
} PlayerWakeSpritesEffect;

typedef struct PlayerWakeSpritesTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[6];
    f32 depth_20;
    void *record_24;
} PlayerWakeSpritesTask;

typedef struct SwingingSpriteStepContext {
    u32 words_00[2];
    u32 flags_08;
    f32 value_0C;
    u32 words_10[6];
} SwingingSpriteStepContext;

typedef struct SwingingSpriteStepChild {
    void *resource_00;
    void *model_04;
    f32 field_08;
    u8 pad_0C[0x04];
    f32 field_10;
    u8 pad_14[0x04];
    s32 field_18;
    u8 pad_1C[0x04];
    f32 field_20;
    f32 field_24;
    f32 field_28;
    f32 field_2C;
    u8 pad_30[0x04];
    f32 field_34;
    f32 field_38;
    f32 field_3C;
    s32 field_40;
    s32 field_44;
    s32 field_48;
    s32 *field_4C;
    s32 field_50;
} SwingingSpriteStepChild;

typedef struct SwingingSpriteStepTask {
    u8 pad_00[0x08];
    struct SwingingSpriteStepTask *parent_08;
    u8 pad_10[0x08];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    SwingingSpriteStepChild *child_24;
} SwingingSpriteStepTask;

typedef struct FieldRippleTaskSpec {
    u32 option_count_00;
    f32 chance_04;
    f32 distance_08;
} FieldRippleTaskSpec;

typedef struct FieldRippleTaskController {
    u8 pad_00[0x10];
    GuestPtr spec_10;
    u8 pad_14[0x0C];
    GuestPtr resource_20;
} FieldRippleTaskController;

typedef struct FieldRippleTaskRoute {
    u8 pad_00[0x1C8];
    GuestPtr controller_1C8;
    u8 pad_1CC[0x40];
    s32 sound_20C;
    s32 spawned_210;
    u8 pad_214[0x28];
    s32 handle_23C;
} FieldRippleTaskRoute;

typedef struct FieldRippleTaskEffect {
    EffectQuad quad_00;
    s32 life_88;
} FieldRippleTaskEffect;

typedef struct FieldRippleTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    void *record_24;
} FieldRippleTaskTask;

typedef struct FieldRippleChildChild {
    EffectQuad quad_00;
    s32 counter_88;
} FieldRippleChildChild;

typedef struct FieldRippleChildTask FieldRippleChildTask;
typedef struct FieldRippleChildTask {
    u8 pad_00[0x08];
    FieldRippleChildTask *parent_08;
    u8 pad_0C[0x8];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    FieldRippleChildChild *child_24;
} FieldRippleChildTask;

typedef struct ShipWakeTrailTaskHeader {
    Vec3f *points_00;
    u32 *colors_04;
    void *extra_08;
    s32 count_0C;
} ShipWakeTrailTaskHeader;

typedef struct ShipWakeTrailTaskTrail {
    Vec3f points_000[0x30];
    u32 colors_240[0x30];
    u8 extra_300[0xC0];
    ShipWakeTrailTaskHeader header_3C0;
    f32 x_3D0[0x19];
    f32 x2_434[0x19];
    f32 z_498[0x19];
    f32 z2_4FC[0x19];
    f32 speed_560[0x19];
    f32 speed2_5C4[0x19];
    s32 index_628;
} ShipWakeTrailTaskTrail;

typedef struct ShipWakeTrailTaskInner {
    u8 pad_00[0x20];
    unsigned int model_20 /* guest address: void * */;
} ShipWakeTrailTaskInner;

typedef struct ShipWakeTrailTaskRoute {
    u8 pad_000[0x1C8];
    unsigned int inner_1C8 /* guest address: ShipWakeTrailTaskInner * */;
    u8 pad_1CC[0x90];
    unsigned int trail_25C /* guest address: ShipWakeTrailTaskTrail * */;
} ShipWakeTrailTaskRoute;

typedef struct ShipWakeTrailTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    ShipWakeTrailTaskRoute *route_24;
} ShipWakeTrailTaskTask;

typedef struct ShipWakeTrailBuildObject {
    float *vertices;
    u32 *codes;
    s16 *indices;
    u32 unknown_0c;
} ShipWakeTrailBuildObject;

typedef struct EventFlagMotionTaskModel {
    u32 kind_00;
    u8 pad_04[0x20];
    s32 id_24;
} EventFlagMotionTaskModel;

typedef struct EventFlagMotionTaskController {
    u8 pad_00[0x10];
    GuestPtr model_10;
} EventFlagMotionTaskController;

typedef struct EventFlagMotionTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    FieldActor *object_24;
} EventFlagMotionTaskTask;

_Static_assert(__builtin_offsetof(PlayerWakeSpritesController, parameters_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(PlayerWakeSpritesRoute, model_E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(PlayerWakeSpritesRoute, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(PlayerWakeSpritesRoute, controller_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(PlayerWakeSpritesRoute, sound_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(PlayerWakeSpritesRoute, handle_23C) == 0x23C, "actor +0x23C keeps its retail offset");
_Static_assert(sizeof(PlayerWakeSpritesRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(PlayerWakeSpritesTask, depth_20) == 0x20, "task priority is at host +0x20 (task.h)");
_Static_assert(__builtin_offsetof(PlayerWakeSpritesTask, record_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(sizeof(PlayerWakeSpritesEffect) <= 2 * EFFECT_SIZE, "task_create_payload_after_parent gives a payload twice its retail size");
_Static_assert(__builtin_offsetof(SwingingSpriteStepChild, field_08) == 0x10, "the sprite record is model_draw_posed_plain's host view");
_Static_assert(__builtin_offsetof(SwingingSpriteStepChild, field_4C) == 0x58, "the sprite record is player_wake_sprites's host view");
_Static_assert(__builtin_offsetof(SwingingSpriteStepTask, flags_18) == 0x18, "task flags are at host +0x18 (task.h)");
_Static_assert(__builtin_offsetof(SwingingSpriteStepTask, child_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(FieldRippleTaskController, spec_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(FieldRippleTaskController, resource_20) == 0x20, "record texture list is retail +0x20");
_Static_assert(__builtin_offsetof(FieldRippleTaskRoute, controller_1C8) == 0x1C8, "actor field record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(FieldRippleTaskRoute, sound_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(FieldRippleTaskRoute, handle_23C) == 0x23C, "actor +0x23C keeps its retail offset");
_Static_assert(sizeof(FieldRippleTaskRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(FieldRippleTaskEffect, life_88) == 0x98, "the lifetime follows the host quad (field_ripple_child)");
_Static_assert(sizeof(FieldRippleTaskEffect) <= 2 * 0x8C, "fits task_create_payload_after_parent's room for a 0x8C-byte payload");
_Static_assert(__builtin_offsetof(FieldRippleTaskTask, state_19) == __builtin_offsetof(SkiesTask, state), "task state is +0x19");
_Static_assert(__builtin_offsetof(FieldRippleTaskTask, record_24) == __builtin_offsetof(SkiesTask, slots), "task slot 0 is host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(FieldRippleChildChild, counter_88) == 0x98, "the lifetime follows the host quad (retail +0x88)");
_Static_assert(__builtin_offsetof(FieldRippleChildTask, parent_08) == __builtin_offsetof(SkiesTask, parent), "task parent is host +0x08");
_Static_assert(__builtin_offsetof(FieldRippleChildTask, flags_18) == __builtin_offsetof(SkiesTask, flags), "task flags are +0x18");
_Static_assert(__builtin_offsetof(FieldRippleChildTask, child_24) == __builtin_offsetof(SkiesTask, slots), "task slot 0 is host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(EventFlagMotionTaskController, model_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(EventFlagMotionTaskTask, object_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");

extern const char player_wake_sprites_message[];
extern const char field_ripple_message[];
extern SwingingSpriteStepContext field_draw_context_template;
extern const float wake_segment_max_widths[24];
extern u32 event_flag_bits[];
extern int heap_current_index;
extern const f32 ship_wake_trail_lead;
extern const f32 wake_trail_speed_scale;
extern f32 ship_wake_speed;
extern FieldActor *player_actor;

extern void heap_free(int heap, void *memory);
extern void *heap_allocate_zeroed(int heap, u32 size);
extern void model_draw_posed_plain(SwingingSpriteStepChild *child);
extern void effect_quad_draw(int mode, FieldRippleChildChild *child);
extern void effect_quad_init(EffectQuad *quad);
extern void route_task_release_models(EventFlagMotionTaskTask *task);
extern void object_textures_register(FieldActor *object);
extern s32 fade_layer_object_shown(FieldActor *object);
extern void route_task_release(PlayerWakeSpritesTask *task);
extern s32 script_actor_step(FieldActor *object);
extern void actor_script_state_free(FieldActor *object);
extern void actor_script_state_create(EventFlagMotionTaskTask *task);
extern void *model_chunk_skip_known_header(void *model);
extern void draw_context_pop(void *destination);
extern void draw_context_push(SwingingSpriteStepContext *context);
extern void debug_print_compiled_out(const char *format, ...);
extern void arena_free_list0(void *resource);
extern void *arena_allocate_list0(u32 size);
extern void route_object_draw_with_textures(FieldActor *object);
extern void route_object_draw_plain_wrapped(FieldActor *object);
extern void actor_switch_motion(s32 index, FieldActor *object, f32 value);
extern void sound_request_stop_by_id(s32 handle);
extern s32 sound_effect_play(s32 first, s32 second, s32 third);
extern s32 ground_floor_position(Vec3f *position, PlayerWakeSpritesCollision *collision);
extern PlayerWakeSpritesTask *task_create_payload_after_parent(PlayerWakeSpritesTask *parent, void *callback, s32 payload_size);
extern void texture_cache_release_list(void *resource, s32 mode);
extern void texture_cache_register_list(void *resource);
extern s32 game_rand(void);
extern void primitive_end_textured_strip_3d(void);
extern void primitive_draw_textured_strip_3d(void *vertex, int mode);
extern void primitive_begin_textured_strip_3d(int mode);
extern f32 angle_cosine_16bit(s32 angle);
extern f32 angle_sine_16bit(s32 angle);
extern f32 math_signed_sqrt(double value);
extern void render_set_mirrored_wrap(s32 value);
extern void render_set_clamped_wrap(s32 value);
extern void render_texture_bind_current_list(s32 value);
extern void render_texture_select_list(void *model);
extern void block_copy_words(void *destination, const void *source, s32 word_count);
extern void *memcpy(void *destination, const void *source, u32 size);

void player_wake_sprites(PlayerWakeSpritesTask *task);
void swinging_sprite_step(SwingingSpriteStepTask *task);
void field_ripple_task(FieldRippleTaskTask *task);
void field_ripple_child(FieldRippleChildTask *task);
void ship_wake_trail_task(ShipWakeTrailTaskTask *task);
void ship_wake_trail_build(ShipWakeTrailBuildObject *object, float *first, float *second, float *limit);
void event_flag_motion_task(EventFlagMotionTaskTask *task);

/* --- 0x8019CCB8: wake sprites behind the player --- */

#define PARAMETERS(route) \
    ((PlayerWakeSpritesParameters *)HOST(((PlayerWakeSpritesController *)HOST((route)->controller_1C8))->parameters_10))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the
 * object (the task's 0x270-byte actor payload, slot 0 at host +0x28 as task.h has it)
 * and the player (player_actor) keep their retail layout, so the object's model
 * (+0xE4), texture list (+0x100) and field record (+0x1C8) slots, the record's
 * parameter list (+0x10) and the player's collision slot (+0x1B8) hold guest addresses
 * (guest.h), read through HOST(); the decomp's pointers read eight bytes and moved the
 * sound words (+0x20C/+0x23C). Each sprite's record went at task +0x40, retail's
 * payload, which on the host is inside the 0x80-byte header (its next link and size):
 * it goes in the child's payload (SKIES_TASK_PAYLOAD), with the host view
 * swinging_sprite_step and model_draw_posed_plain read.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0 registers the texture list. While the player walks a surface of the
 * parameters' kind (its collision node's +0x24 flags), at the surface height and far
 * enough from its base pose (+0x104), spawns at random a pair of swinging sprites
 * (swinging_sprite_step), one to each side of its heading. Starts the sound while a sprite
 * reports itself (+0x20C) and stops it otherwise; state 0xFF releases the list and the
 * sound and ends the task.
 */

/* A sprite record's retail size (task_create_payload_after_parent's payload size). */

/*
 * player_wake_sprites: spawns wake sprites behind the player.
 *
 * Game: the swinging sprites left behind the player on a surface of the given kind (inferred:
 *   wake or splashes when walking through it), with their sound.
 * In: task (slot 0 is the object); the player player_actor (collision +0x1B8, base pose +0x104).
 * Out: nothing.
 * Side effects: registers the texture list; spawns pairs of sprites (swinging_sprite_step) to each side of
 *   the player's heading, their records in the child's payload; starts and stops the sound;
 *   state 0xFF releases the list and the sound.
 * Confirmed: read from code; it wrote the sprites' records inside the 0x80-byte host task header,
 *   found by the layoutcheck heap sweep and fixed in PR #41.
 */
void player_wake_sprites(PlayerWakeSpritesTask *task)
{
    PlayerWakeSpritesSpec *spec;
    PlayerWakeSpritesRoute *route = task->record_24;
    PlayerWakeSpritesTask *child;
    PlayerWakeSpritesEffect *effect;
    Vec3f position;
    f32 distance;
    f32 dx;
    f32 dy;
    f32 base_x;
    f32 base_y;
    f32 scale_x;
    f32 scale_y;
    u32 flags;
    s32 kind;

    spec = &PARAMETERS(route)->spec_04;
    if (player_actor == 0) {
        return;
    }
    switch (task->state_19) {
    case 0:
        if (route->resource_100 != 0) {
            texture_cache_register_list(HOST(route->resource_100));
        }
        if (PARAMETERS(route)->option_count_00 < 12) {
            debug_print_compiled_out(player_wake_sprites_message);
        }
        task->state_19++;
        /* fall through */
    case 1:
        dx = player_actor->position.x - player_actor->target.x;
        dy = player_actor->position.z - player_actor->target.z;
        distance = math_signed_sqrt(dx * dx + dy * dy);
        flags = ((PlayerWakeSpritesCollision *)HOST(player_actor->collision))->flags_24;
        kind = (flags & 0x7F00) >> 8;
        if (((flags & 0xFF00) >> 8) != 0 && kind == spec->kind_0C) {
            base_x = spec->scale_x_24;
            scale_x = (1.0f - base_x) * (3.0517578e-5f * (f32)game_rand()) + base_x;
            base_y = spec->scale_y_28;
            scale_y = (1.0f - base_y) * (3.0517578e-5f * (f32)game_rand()) + base_y;
            memcpy(&position, &player_actor->position, sizeof(position));
            ground_floor_position(&position, (PlayerWakeSpritesCollision *)HOST(player_actor->collision));
            if (!(player_actor->position.y < position.y) &&
                !(player_actor->position.y > position.y + spec->band_08) &&
                distance > spec->distance_04 &&
                3.0517578e-5f * (f32)game_rand() < spec->chance_00) {
                child = task_create_payload_after_parent(task, swinging_sprite_step, EFFECT_SIZE);
                if (child != 0) {
                    effect = (PlayerWakeSpritesEffect *)SKIES_TASK_PAYLOAD(child);
                    child->record_24 = effect;
                    effect->angle_18 = player_actor->angle;
                    effect->velocity_x_2C = spec->speed_18 * -angle_cosine_16bit(player_actor->angle);
                    effect->velocity_z_34 = spec->speed_18 * angle_sine_16bit(player_actor->angle);
                    effect->turn_40 = spec->turn_10;
                    effect->x_08 = scale_x * (effect->velocity_x_2C * spec->spread_1C) + player_actor->position.x;
                    effect->y_0C = position.y;
                    effect->z_10 = scale_x * (effect->velocity_z_34 * spec->spread_1C) + player_actor->position.z;
                    effect->resource_00 = HOST(route->resource_100);
                    effect->model_04 = model_chunk_skip_known_header(HOST(route->model_E4));
                    effect->life_48 = spec->life_14;
                    effect->stretch_38 = scale_y * (distance * spec->stretch_20);
                    effect->sound_4C = &route->sound_20C;
                    effect->side_50 = 1;
                    effect->fade_3C = spec->fade_2C;
                    child->depth_20 = -64.0f;
                }
                child = task_create_payload_after_parent(task, swinging_sprite_step, EFFECT_SIZE);
                if (child != 0) {
                    effect = (PlayerWakeSpritesEffect *)SKIES_TASK_PAYLOAD(child);
                    child->record_24 = effect;
                    effect->angle_18 = player_actor->angle;
                    effect->velocity_x_2C = spec->speed_18 * angle_cosine_16bit(player_actor->angle);
                    effect->velocity_z_34 = spec->speed_18 * -angle_sine_16bit(player_actor->angle);
                    effect->turn_40 = -spec->turn_10;
                    effect->x_08 = scale_x * (effect->velocity_x_2C * spec->spread_1C) + player_actor->position.x;
                    effect->y_0C = position.y;
                    effect->z_10 = scale_x * (effect->velocity_z_34 * spec->spread_1C) + player_actor->position.z;
                    effect->resource_00 = HOST(route->resource_100);
                    effect->model_04 = model_chunk_skip_known_header(HOST(route->model_E4));
                    effect->life_48 = spec->life_14;
                    effect->stretch_38 = scale_y * (distance * spec->stretch_20);
                    effect->sound_4C = &route->sound_20C;
                    effect->side_50 = 0;
                    effect->fade_3C = spec->fade_2C;
                    child->depth_20 = -64.0f;
                }
            }
        }
        break;
    case 0xFF:
        if (route->resource_100 != 0) {
            texture_cache_release_list(HOST(route->resource_100), 0);
        }
        if (route->handle_23C != 0) {
            sound_request_stop_by_id(route->handle_23C);
            route->handle_23C = 0;
        }
        route_task_release(task);
        return;
    }

    if (route->sound_20C != 0) {
        if (route->handle_23C == 0) {
            route->handle_23C = sound_effect_play(8, 5, 0x10);
        }
        route->sound_20C = 0;
    } else {
        if (route->handle_23C != 0) {
            sound_request_stop_by_id(route->handle_23C);
            route->handle_23C = 0;
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8019D168: step one swinging effect sprite --- */

/*
 * Departure from the decomp: the
 * task's flags and state are read at host +0x18/+0x19 (SkiesTask, task.h), where the
 * decomp's `u8 pad_0C[0x0C]` after the 8-byte parent pointer put them at +0x1C/+0x1D.
 * The sprite record (slot 0) is the host view its creator player_wake_sprites writes and
 * model_draw_posed_plain draws: its texture list and model are host pointers, so the fields after
 * them sit 8 bytes later than the decomp's `u8 pad_00[0x08]` put them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009.
 *
 * Dies with its parent. States 0/1 swing the sprite on a sine of its remaining life,
 * move it, draw it with a fading render context (draw_context_push, model_draw_posed_plain) and count
 * its life down to 0xFF, which sets the kill flag.
 */

void swinging_sprite_step(SwingingSpriteStepTask *task) {
    SwingingSpriteStepChild *child;
    SwingingSpriteStepContext context;

    child = task->child_24;
    if ((task->parent_08->flags_18 & 0x40) != 0) {
        task->flags_18 |= 0x40;
        return;
    }

    switch (task->state_19) {
    case 0:
        child->field_44 = child->field_48;
        task->state_19++;
        /* fall through */
    case 1:
        child->field_20 = child->field_28 = child->field_38 * child->field_3C;
        if (child->field_50 == 0) {
            child->field_20 = -child->field_20;
        }
        child->field_24 = child->field_38 *
                          angle_sine_16bit((child->field_48 << 14) / child->field_44);
        child->field_08 += child->field_2C;
        child->field_10 += child->field_34;
        child->field_18 += child->field_40;
        block_copy_words(&context, &field_draw_context_template, 10);
        context.value_0C = -(f32)(child->field_44 - child->field_48) /
                           (f32)child->field_44;
        context.flags_08 |= 0x100;
        draw_context_push(&context);
        model_draw_posed_plain(child);
        draw_context_pop(0);
        *child->field_4C = 1;
        child->field_48--;
        if (child->field_48 <= 0) {
            task->state_19 = 0xFF;
        }
        break;

    case 0xFF:
        task->flags_18 |= 0x40;
    }
}

/* --- 0x8019D330: field ripple task --- */

#define CONTROLLER(route) ((FieldRippleTaskController *)HOST((route)->controller_1C8))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the task header is the
 * host SkiesTask (task.h), whose slot 0 at host +0x28 is where the decomp's
 * declaration puts the route; a child's inline effect record is SKIES_TASK_PAYLOAD
 * (host +0x80, retail +0x40), where the decomp's `effect_40` member sat at host +0x48.
 * The route (a 0x270-byte actor) keeps its retail layout, so its field record slot
 * (+0x1C8) holds a guest address (guest.h), read through HOST(), as do the record's
 * parameter list (+0x10) and texture list (+0x20, model_data.h) and the player actor's
 * (player_actor) collision slot (+0x1B8). The decomp's 8-byte record pointer moved the
 * sound members after it by 4 host bytes. The child's effect record is
 * effect_quad_init's quad at its host layout (effect_quad.h, the view effect_quad_draw draws
 * from: translation at host +0x74, rotation words at +0x80, scale at +0x8C) with the
 * ripple's lifetime after it at host +0x98, as field_ripple_child reads them; it holds the
 * texture list as a host pointer. The decomp's view wrote the translation at host
 * +0x68, the rotation word at +0x78, the scale at +0x80 and the lifetime at +0x8C,
 * where neither effect_quad_draw nor field_ripple_child read them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Returns without the player. State 0 registers the record's textures, reports an
 * option count below 4 and falls into state 1, which, when the player has moved
 * farther than the spec distance and a random draw beats the spec chance, spawns a
 * 0x8C-byte ripple child (field_ripple_child) at the player's position. State 0xFF releases
 * the textures, stops the sound and ends the task. A spawning frame starts the sound
 * (sound_effect_play(8, 5, 0x10)) once; an idle frame stops it.
 */

void field_ripple_task(FieldRippleTaskTask *task)
{
    FieldRippleTaskRoute *route;
    FieldRippleTaskEffect *effect;
    FieldRippleTaskSpec *spec;
    FieldRippleTaskController *controller;
    FieldRippleTaskTask *child;
    Vec3f position;
    f32 distance;
    f32 dx;
    f32 dy;

    route = task->record_24;
    controller = CONTROLLER(route);
    spec = (FieldRippleTaskSpec *)HOST(controller->spec_10);
    if ((*(FieldActor * *)&player_actor) == 0) {
        return;
    }
    switch (task->state_19) {
    case 0:
        if (controller->resource_20 != 0) {
            texture_cache_register_list(HOST(controller->resource_20));
        }
        if (((FieldRippleTaskSpec *)HOST(CONTROLLER(route)->spec_10))->option_count_00 < 4) {
            debug_print_compiled_out(field_ripple_message);
        }
        task->state_19++;
        /* fall through */
    case 1:
        dx = (*(FieldActor * *)&player_actor)->position.x - (*(FieldActor * *)&player_actor)->target.x;
        dy = (*(FieldActor * *)&player_actor)->position.z - (*(FieldActor * *)&player_actor)->target.z;
        distance = math_signed_sqrt(dx * dx + dy * dy);
        memcpy(&position, &(*(FieldActor * *)&player_actor)->position, sizeof(position));
        ground_floor_position(&position, HOST((*(FieldActor * *)&player_actor)->collision));
        if (distance > spec->distance_08) {
            if (3.0517578e-5f * (f32)game_rand() > spec->chance_04) {
                child = task_create_payload_after_parent(task, field_ripple_child, 0x8C);
                if (child != 0) {
                    route->spawned_210 = 1;
                    effect = (FieldRippleTaskEffect *)SKIES_TASK_PAYLOAD(child);
                    child->record_24 = effect;
                    effect_quad_init(&effect->quad_00);
                    memcpy(&effect->quad_00.translate_64, &(*(FieldActor * *)&player_actor)->position, sizeof(position));
                    effect->quad_00.rotation_74 = 0x4000;
                    effect->quad_00.scale_7C.z = 0.0f;
                    effect->quad_00.scale_7C.y = 0.0f;
                    effect->quad_00.scale_7C.x = 0.0f;
                    effect->quad_00.texture_00 = HOST(CONTROLLER(route)->resource_20);
                    effect->life_88 = 0x3C;
                }
            }
        }
        break;
    case 0xFF:
        if (controller->resource_20 != 0) {
            texture_cache_release_list(HOST(controller->resource_20), 0);
        }
        if (route->sound_20C != 0) {
            route->sound_20C = 0;
            sound_request_stop_by_id(route->handle_23C);
        }
        route_task_release(task);
        return;
    }

    if (route->spawned_210 != 0) {
        route->spawned_210 = 0;
        if (route->sound_20C == 0) {
            route->sound_20C = 1;
            route->handle_23C = sound_effect_play(8, 5, 0x10);
        }
    } else {
        if (route->sound_20C != 0) {
            route->sound_20C = 0;
            sound_request_stop_by_id(route->handle_23C);
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8019D598: field ripple child: grow and draw one ripple --- */

/*
 * Departure from the decomp: the child's payload is the effect quad effect_quad_init initialises and
 * effect_quad_draw draws, a host record (effect_quad.h) whose 8-byte pointers put its
 * scale at host +0x8C, followed by the ripple's lifetime at host +0x98. The decomp's
 * view read the scale and the lifetime at their retail offsets (+0x7C, +0x88), which
 * on the host are the rotation words and the scale's z. Here the child is the host
 * quad with the lifetime after it, as its creator field_ripple_task fills it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header).
 *
 * Ends with its parent (parent flag 0x40). State 0 grows the quad's scale by
 * lbl_8034B600 on each axis, draws it (effect_quad_draw mode 1) and counts the lifetime
 * down, moving to state 0xFF at 0; state 0xFF ends the task.
 */

void field_ripple_child(FieldRippleChildTask *task) {
    FieldRippleChildChild *child;

    child = task->child_24;
    if ((task->parent_08->flags_18 & 0x40) != 0) {
        task->flags_18 |= 0x40;
        return;
    }

    switch (task->state_19) {
    case 0:
        child->quad_00.scale_7C.x += 0.05;
        child->quad_00.scale_7C.y += 0.05;
        child->quad_00.scale_7C.z += 0.05;
        effect_quad_draw(1, child);
        child->counter_88--;
        if (child->counter_88 <= 0) {
            task->state_19 = 0xFF;
        }
        break;

    case 0xFF:
        task->flags_18 |= 0x40;
    }
}

/* --- 0x8019D678: task of the ribbon trailing the player's ship --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * ship_wake_trail_task: task of the ribbon trailing the player's ship.
 *
 * Game: keeps a ring of 25 samples of the ship's speed and a point behind it along its heading and
 *   hands them to ship_wake_trail_build each frame.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void ship_wake_trail_task(ShipWakeTrailTaskTask *task) {
    ShipWakeTrailTaskRoute *route;
    ShipWakeTrailTaskTrail *trail;
    f32 dx;
    f32 dz;
    f32 speed;
    f32 x;
    f32 z;
    f32 sine;
    f32 cosine;
    s32 stopped;
    s32 i;

    route = task->route_24;
    if ((*(FieldActor * *)&player_actor) == 0) {
        return;
    }
    switch (task->state_19) {
    case 0:
        texture_cache_register_list(((void *)skies_host_address(((ShipWakeTrailTaskInner *)skies_host_address(route->inner_1C8))->model_20)));
        trail = arena_allocate_list0(sizeof(ShipWakeTrailTaskTrail));
        route->trail_25C = skies_guest_address(trail);
        trail->header_3C0.points_00 = trail->points_000;
        trail->header_3C0.colors_04 = trail->colors_240;
        trail->header_3C0.extra_08 = trail->extra_300;
        trail->header_3C0.count_0C = 0x30;
        for (i = 0; i < 0x30; i++) {
            trail->header_3C0.points_00[i].y = (f32)(13.0 - 0.1 * (f64)i);
            trail->header_3C0.colors_04[i] = 0xFFFFFFFF;
        }
        trail->index_628 = 0x18;
        task->state_19++;
        /* fall through */
    case 1:
        sine = ship_wake_trail_lead * angle_sine_16bit((*(FieldActor * *)&player_actor)->angle);
        cosine = ship_wake_trail_lead * angle_cosine_16bit((*(FieldActor * *)&player_actor)->angle);
        dx = (*(FieldActor * *)&player_actor)->position.x - (*(FieldActor * *)&player_actor)->target.x;
        dz = (*(FieldActor * *)&player_actor)->position.z - (*(FieldActor * *)&player_actor)->target.z;
        if (ship_wake_speed > 1.0f) {
            stopped = 0;
        } else {
            stopped = 1;
        }
        ship_wake_speed = math_signed_sqrt(dx * dx + dz * dz);
        trail = ((ShipWakeTrailTaskTrail *)skies_host_address(route->trail_25C));
        if (ship_wake_speed > 1.0f) {
            if (trail->index_628 > 0) {
                trail->index_628--;
            } else {
                trail->index_628 = 0x18;
            }
            if (stopped != 0) {
                speed = 0.0f;
                trail->speed_560[trail->index_628] = speed;
                trail->speed2_5C4[trail->index_628] = speed;
            } else {
                speed = (ship_wake_speed - 1.0f) * wake_trail_speed_scale;
                trail->speed_560[trail->index_628] = speed;
                trail->speed2_5C4[trail->index_628] = speed;
            }
            x = (*(FieldActor * *)&player_actor)->position.x + sine;
            trail->x_3D0[trail->index_628] = x;
            trail->x2_434[trail->index_628] = x;
            z = (*(FieldActor * *)&player_actor)->position.z + cosine;
            trail->z_498[trail->index_628] = z;
            trail->z2_4FC[trail->index_628] = z;
        } else if (stopped == 0) {
            if (trail->index_628 > 0) {
                trail->index_628--;
            } else {
                trail->index_628 = 0x18;
            }
            speed = 0.0f;
            trail->speed_560[trail->index_628] = speed;
            trail->speed2_5C4[trail->index_628] = speed;
            x = (*(FieldActor * *)&player_actor)->position.x + sine;
            trail->x_3D0[trail->index_628] = x;
            trail->x2_434[trail->index_628] = x;
            z = (*(FieldActor * *)&player_actor)->position.z + cosine;
            trail->z_498[trail->index_628] = z;
            trail->z2_4FC[trail->index_628] = z;
        }
        render_set_clamped_wrap(0);
        render_set_mirrored_wrap(0);
        render_texture_select_list(((void *)skies_host_address(((ShipWakeTrailTaskInner *)skies_host_address(route->inner_1C8))->model_20)));
        render_texture_bind_current_list(0);
        ship_wake_trail_build(&trail->header_3C0, &trail->x_3D0[trail->index_628], &trail->z_498[trail->index_628],
                    &trail->speed_560[trail->index_628]);
        break;
    case 0xFF:
        if (((ShipWakeTrailTaskInner *)skies_host_address(route->inner_1C8))->model_20 != 0) {
            texture_cache_release_list(((void *)skies_host_address(((ShipWakeTrailTaskInner *)skies_host_address(route->inner_1C8))->model_20)), 0);
        }
        arena_free_list0(((ShipWakeTrailTaskTrail *)skies_host_address(route->trail_25C)));
        route_task_release(task);
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8019DBA8: build and draw the 24-segment wake ribbon --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * ship_wake_trail_build: build and draw the 24-segment wake ribbon.
 *
 * Game: sets each segment's height (falling from 13), gives it a half-width across the direction
 *   to the next point, scrolls the texture coordinates back a segment, and submits it.
 * In: the vertex header, x and z samples, width limits.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void ship_wake_trail_build(ShipWakeTrailBuildObject *object, float *first, float *second,
                 float *limit) {
    ShipWakeTrailBuildObject *obj = object;
    float value;
    int i;
    void *memory;

    value = 13.0f;
    for (i = 0; i < 24; i++) {
        obj->vertices[i * 6 + 4] = value;
        obj->vertices[i * 6 + 1] = value;
        if (limit[i] > 0.0f) value -= 0.1f;
    }

    for (i = 0; i < 24; i++) {
        float dx = first[i] - first[i + 1];
        float dz = second[i] - second[i + 1];
        float scale = wake_segment_max_widths[i] < limit[i] ? wake_segment_max_widths[i] : limit[i];
        float length;

        length = scale / math_signed_sqrt(dx * dx + dz * dz);
        dx *= length;
        dz *= length;
        obj->vertices[i * 6 + 0] = dz + first[i];
        obj->vertices[i * 6 + 2] = second[i] - dx;
        obj->vertices[i * 6 + 3] = first[i] - dz;
        obj->vertices[i * 6 + 5] = dx + second[i];
    }

    if (ship_wake_speed > 1.0f) {
        for (i = 23; i > 0; i--) {
            object->indices[i * 4 + 0] = 0;
            object->indices[i * 4 + 1] = object->indices[i * 4 - 3];
            object->indices[i * 4 + 2] = 0x100;
            object->indices[i * 4 + 3] = object->indices[i * 4 - 1];
        }
        object->indices[0] = 0;
        object->indices[1] =
            (s16)(10.0f * ship_wake_speed + object->indices[5]);
        object->indices[2] = 0x100;
        object->indices[3] = object->indices[1];
    }

    memory = heap_allocate_zeroed(heap_current_index, 0x480);
    if (memory != 0) {
        struct Output {
            float x;
            float y;
            float z;
            float s;
            float t;
            u32 code;
        };
        ShipWakeTrailBuildObject *source;
        struct Output *out;

        out = (struct Output *)memory;
        source = object;

        for (i = 0; i < 48; i++) {
            out->x = source->vertices[i * 3 + 0];
            out->y = source->vertices[i * 3 + 1];
            out->z = source->vertices[i * 3 + 2];
            out->s = 0.003921569f * source->indices[i * 2 + 0];
            out->t = 0.003921569f * source->indices[i * 2 + 1];
            out->code = source->codes[i];
            out++;
            source++;
        }
        out = (struct Output *)memory;
        primitive_begin_textured_strip_3d(1);
        for (i = 0; i < 46; i++) {
            primitive_draw_textured_strip_3d(out, 3);
            out++;
        }
        primitive_end_textured_strip_3d();
        heap_free(heap_current_index, memory);
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8019DF70: event-flag motion object task (cabin chest actors) --- */

/*
 * Departure from the decomp: the object (the task's 0x270-byte actor payload, slot 0 at host +0x28 as
 * task.h has it) keeps its retail layout, so its motion (+0xE8) and field record
 * (+0x1C8) slots and the record's parameter list (+0x10) hold guest addresses
 * (guest.h), read through HOST(), and the frame (+0x18C) and speed (+0x190) keep their
 * retail offsets; the decomp's pointers moved them 4 bytes.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Toggles between states 1 and 3 with the event flag 0x800 + the parameter list's id
 * (event_flag_bits), restarting the motion (actor_switch_motion) each way; state 5 (no motion)
 * spins the object; other states release it.
 */

/* True when the object's model (kind 9 or later, id below 0x180) has its
   event flag 0x800 + id set. */
static inline s32 model_flag_set(FieldActor *object)
{
    s32 set = 0;
    EventFlagMotionTaskController *controller = (EventFlagMotionTaskController *)HOST(object->input);
    EventFlagMotionTaskModel *model = controller != 0 ? (EventFlagMotionTaskModel *)HOST(controller->model_10) : 0;

    if (controller != 0 && model != 0 && model->kind_00 >= 9 &&
        model->id_24 < 0x180) {
        u32 bit = model->id_24 + 0x800;
        u32 hit = event_flag_bits[bit >> 5] & (1 << (bit & 31));

        hit = hit != 0;
        if (hit) {
            set = 1;
        }
    }
    return set;
}

/* State 0: picks state 3 (flag set, actor_switch_motion(-1.0)) or 1 (actor_switch_motion(1.0)),
   or 5 when the object has no +0xE8 handle after object_textures_register. */
static inline void start_approach(EventFlagMotionTaskTask *task, FieldActor *object)
{
    u8 next = 1;

    if (model_flag_set(object)) {
        actor_switch_motion(0, object, -1.0f);
        next = 3;
    } else {
        actor_switch_motion(0, object, 1.0f);
    }
    object->step_190 = 0.0f;
    object_textures_register(object);
    if (object->current_E8 == 0) {
        next = 5;
    }
    task->state_19 = next;
    actor_script_state_create(task);
}

/*
 * event_flag_motion_task: per-frame task of a field object that follows an event flag (plays its motion
 *   one way when the flag sets, back when it clears).
 *
 * Game: drives field objects whose motion follows an event flag, such as the cabin chest's
 *   four actors (ids 0x100E..0x1011), whose motion frame and speed it sets; that the flag is
 *   the chest's opened flag is inferred, not traced.
 * In: task (state +0x19, object +0x24: a retail-layout 0x270-byte actor payload). The flag is
 *   bit 0x800 + id of event_flag_bits, where id is the field record's (+0x1C8) model (+0x10) id at
 *   +0x24, used when its kind (+0x00) is at least 9 and the id below 0x180.
 * Out: nothing.
 * Side effects: start state: motion forward (actor_switch_motion(1.0)) and state 1, or backward
 *   (-1.0) and state 3 when the flag is already set; speed +0x190 = 0; state 5 when there is no
 *   motion (+0xE8). States 1 and 3 swap on a flag change unless script_actor_step reports busy
 *   (1 -> 3: actor_switch_motion(-1.0), +0x190 = 0; 3 -> 1: frame +0x18C and +0x190 = 0), then
 *   route_object_draw_with_textures. State 5 advances +0x4C by 0x100 a frame (spins the object); any other state
 *   releases it (actor_script_state_free, route_task_release_models).
 * Confirmed: dumping every actor in the port and Dolphin found the chest actors at motion frame
 *   18 and speed 1.0 in the port, 0 and 0 in Dolphin; a Dolphin write memcheck on +0x190 named
 *   this function's start state, which the decomp's 8-byte pointers made store at +0x194 (PR
 *   #46; the development notes "Find a field object's difference by dumping every actor in
 *   both").
 */
void event_flag_motion_task(EventFlagMotionTaskTask *task)
{
    FieldActor *object = task->object_24;

    fade_layer_object_shown(object);
    switch (task->state_19) {
    case 0:
    case 0xFE:
        start_approach(task, object);
        break;
    case 1:
        if (script_actor_step(object) != 0) {
            break;
        }
        if (model_flag_set(object)) {
            actor_switch_motion(0, object, -1.0f);
            object->step_190 = 0.0f;
            task->state_19 = 3;
        }
        route_object_draw_with_textures(object);
        break;
    case 3:
        if (script_actor_step(object) != 0) {
            break;
        }
        if (!model_flag_set(object)) {
            object->frame = 0.0f;
            object->step_190 = 0.0f;
            task->state_19 = 1;
        }
        route_object_draw_with_textures(object);
        break;
    case 5:
        route_object_draw_plain_wrapped(object);
        object->angle_z_s32 += 0x100;
        break;
    case 4:
    default:
        actor_script_state_free(object);
        route_task_release_models(task);
        break;
    }
}
