/*
 * sound_emitters: positional sound emitters and sound effects bound to a task..
 */

#include "sound_emitter.h"
#include "guest.h"
#include "task.h"
#include "look_hooks.h"
#include "vec3f.h"
#include "field_actor.h"

typedef signed char s8;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef float f32;
typedef double f64;
typedef signed short s16;
typedef unsigned long long u64;

typedef struct State {
    u8 pad00[0x18];
    u32 packed;
    float x, y, z, radius;
} State;

typedef struct PositionalSfxTaskRunManager {
    struct {
        SkiesTask *task;
        u32 state;
    } entries[3];
} PositionalSfxTaskRunManager;

typedef struct BoundSfxSlotsServiceData {
    u32 handle_00;
    char pad_04[0x08];
    u8 kind_0C;
    u8 variant_0D;
    char pad_0E[0x01];
    u8 mode_0F;
} BoundSfxSlotsServiceData;

typedef struct BoundSfxSlotsServiceObject {
    char pad_00[0x18];
    u8 flags_18;
    u8 timer_19;
    char pad_1A[0x0A];
    BoundSfxSlotsServiceData *data_24;
} BoundSfxSlotsServiceObject;

typedef struct BoundSfxSlotsServiceSlot {
    BoundSfxSlotsServiceObject *object_00;
    s32 state_04;
} BoundSfxSlotsServiceSlot;

typedef struct SfxTaskGiveSlotEntry {
    SkiesTask *task;
    s32 state;
} SfxTaskGiveSlotEntry;

typedef struct PannedSfxTaskRunManagerEntry {
    SkiesTask *task;
    u32 state;
} PannedSfxTaskRunManagerEntry;

typedef struct PannedSfxTaskRunManager {
    PannedSfxTaskRunManagerEntry entries[3];
} PannedSfxTaskRunManager;

typedef struct PositionalSfxListResetManager {
    struct {
        void *task;
        u32 state;
    } entries[3];
} PositionalSfxListResetManager;

typedef struct FldSfilterTaskVertex {
    f32 x;
    f32 y;
    f32 z;
    f32 u;
    f32 v;
    u32 color;
} FldSfilterTaskVertex;

typedef struct FldSfilterTaskBuffer {
    FldSfilterTaskVertex vertices[0x1E2];
    u32 state_2D30;
    u32 frames_2D34;
    u32 alpha_2D38;
    u32 alpha_2D3C;
    u32 target_2D40;
    u32 target_2D44;
    s32 hidden_2D48;
    s32 locked_2D4C;
} FldSfilterTaskBuffer;

typedef struct FldSfilterTaskParams {
    f32 max_00;
    f32 min_04;
    s32 wave_scale_08;
    f32 amplitude_0C;
    f32 taper_10;
    s32 phase_step_14;
    f32 width_18;
    u32 alpha_1C;
    u32 frames_20;
    u32 blend_24;
    f32 drift_28;
    f32 drift_2C;
    s32 type_30;
    s32 vertical_34;
    f32 sway_38;
    f32 upper_3C;
    f32 range_40[4];
    f32 lower_50;
} FldSfilterTaskParams;

typedef struct FldSfilterTaskConfig {
    u32 field_00;
    FldSfilterTaskParams params;
} FldSfilterTaskConfig;

typedef struct FldSfilterTaskEntry {
    u8 pad_00[0x0C];
    GuestPtr textures_0C;
} FldSfilterTaskEntry;

typedef struct FldSfilterTaskModel {
    u8 pad_00[0x08];
    GuestPtr entry_08;
} FldSfilterTaskModel;

typedef struct FldSfilterTaskResource {
    GuestPtr model_00;
} FldSfilterTaskResource;

typedef struct FldSfilterTaskController {
    u8 pad_00[0x10];
    GuestPtr config_10;
    u8 pad_14[0x0C];
    GuestPtr resource_20;
} FldSfilterTaskController;

typedef struct FldSfilterTaskRoute {
    u8 pad_00[0x1C8];
    GuestPtr controller_1C8;
    u8 pad_1CC[0x20];
    s8 loaded_1EC;
    u8 pad_1ED[0x1F];
    s32 phase_20C;
    s32 angle_210;
    u8 pad_214[0x28];
    u32 texture_23C;
    u8 pad_240[0x0C];
    f32 scroll_u_24C;
    f32 scroll_v_250;
    u8 pad_254[0x08];
    GuestPtr buffer_25C;
} FldSfilterTaskRoute;

typedef struct FldSfilterTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x06];
    f32 depth_20;
    FldSfilterTaskRoute *route_24;
} FldSfilterTaskTask;

typedef struct FldSfilterTaskZone {
    u8 pad_00[0x24];
    u16 area_24;
    u8 pad_26[0x0E];
} FldSfilterTaskZone;

typedef struct FldSfilterTaskCamera {
    u8 pad_00[0x38];
    Vec3f position_38;
    u8 pad_44[0x04];
    s32 angle_48;
    u8 pad_4C[0x16C];
    GuestPtr zone_1B8;
} FldSfilterTaskCamera;

typedef struct FldSfilterTaskContext {
    u32 a;
    u32 b;
    u32 flags;
    u8 unknown[0x10];
    u32 mode;
    u32 operation;
    u32 other;
} FldSfilterTaskContext;

typedef struct PanelValueFadeByTimeRange {
    u8 pad_00[0x40];
    f32 field_40;
    f32 field_44;
    f32 field_48;
    f32 field_4c;
} PanelValueFadeByTimeRange;

typedef struct InterpolationStepTwoAxisInterpolation {
    f32 currentX;
    f32 currentY;
    f32 targetX;
    f32 targetY;
    f32 stepX;
    f32 stepY;
    s32 remainingSteps;
} InterpolationStepTwoAxisInterpolation;

_Static_assert(__builtin_offsetof(FldSfilterTaskEntry, textures_0C) == 0x0C, "cache record slot word is retail +0x0C (texture_cache_register_list)");
_Static_assert(sizeof(FldSfilterTaskModel) == 0x0C, "texture name records are 12 bytes (texture_cache_register_list)");
_Static_assert(__builtin_offsetof(FldSfilterTaskController, config_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(FldSfilterTaskController, resource_20) == 0x20, "record texture list is retail +0x20");
_Static_assert(__builtin_offsetof(FldSfilterTaskRoute, controller_1C8) == 0x1C8, "actor field record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(FldSfilterTaskRoute, loaded_1EC) == 0x1EC, "actor +0x1EC keeps its retail offset");
_Static_assert(__builtin_offsetof(FldSfilterTaskRoute, texture_23C) == 0x23C, "actor +0x23C keeps its retail offset");
_Static_assert(__builtin_offsetof(FldSfilterTaskRoute, scroll_v_250) == 0x250, "actor +0x250 keeps its retail offset");
_Static_assert(__builtin_offsetof(FldSfilterTaskRoute, buffer_25C) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(sizeof(FldSfilterTaskRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(FldSfilterTaskTask, depth_20) == __builtin_offsetof(SkiesTask, priority), "task priority is +0x20");
_Static_assert(__builtin_offsetof(FldSfilterTaskTask, route_24) == __builtin_offsetof(SkiesTask, slots), "task slot 0 is host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(FldSfilterTaskCamera, zone_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(sizeof(FldSfilterTaskCamera) <= 0x270, "the actor payload is 0x270 bytes");

extern PositionalSfxTaskRunManager sfx_slot_table;
extern u32 field_script_state[];
extern f32 camera_view[];
extern u32 upper_mist_colour;
extern s32 worldmap_camera_view;
extern u64 sound_emitter_previous_pans;
extern u64 sound_emitter_pans;
extern s32 sfx_sequence_serial;
extern SkiesTask *sound_emitter_list;
extern FieldActor *player_actor;
extern f32 fade_level;
extern SkiesTask *task_layer1;

extern f64 __fabs(f64 value);
extern void actor_node_pose_sample_at(void *object, s32 mode, f32 *first, s32 first_mode, f32 *second, s32 *second_mode, s32 final_mode);
extern s32 stage_is_open_sky(void);
extern void route_task_release(FldSfilterTaskTask *task);
extern void actor_script_state_free(FldSfilterTaskRoute *route);
extern void actor_script_state_create(FldSfilterTaskTask *task);
extern void *actor_script_target(void *object);
extern void *actor_find_by_id(u32 id);
extern s32 actor_poll_sync_record(FldSfilterTaskRoute *route);
extern void draw_context_pop(s32 value);
extern void draw_context_push(FldSfilterTaskContext *context);
extern void draw_context_init_default(FldSfilterTaskContext *context);
extern f32 screen_depth_map_range(f32 depth);
extern void arena_free_list0(void *resource);
extern void *arena_allocate_counted_list0(s32 heap, u32 size);
extern SkiesSoundEmitter *arena_allocate_counted_flagged_list0(s32 count, s32 size);
extern SkiesSoundEmitter *arena_allocate_tracked(u32 size);
extern int sound_handle_is_playing(u32);
extern void sound_handle_set_volume(void *object, s32 value);
extern void sound_request_stop_by_id(u32);
extern void *sound_effect_play(s32 first, int second, int third);
extern s32 ship_stats_table_update_stub(void *object);
extern s32 ground_floor_position(Vec3f *position, FldSfilterTaskZone *zone);
extern int task_release(SkiesTask *entry);
extern SkiesTask *task_create_after_parent(void *parent, void (*callback)(void));
extern void texture_cache_release_list(void *resource, s32 mode);
extern void texture_cache_register_list(void *resource);
extern u32 fn_8025A1A4(f32 value);
extern s32 game_rand(void);
extern f64 fn_802629B0(double y, double x);
extern double fn_802629F0(double, double);
extern void primitive_textured_strip_2d(void *vertices, u32 count, u32 mode);
extern f32 angle_cosine_16bit(s32 angle);
extern f32 angle_sine_16bit(s32 angle);
extern float math_signed_sqrt(double);
extern f32 vector_length(f32 *vector);
extern void render_set_mirrored_wrap(s32 value);
extern void render_set_clamped_wrap(s32 value);
extern void render_set_depth_test(s32 a, s32 b, s32 enabled);
extern void render_texture_bind_by_key(u32 texture);
extern void literal_order_sink(float,float);
extern void *memcpy(void *destination, const void *source, u32 size);

void positional_emitter_start(void *owner, void *context, int kind_wide, void *context2, f32 first, f32 second, f32 third, f32 fourth);
void positional_emitter_task(SkiesTask *task);
s32 positional_sound_volume_pan(SkiesSoundEmitter *state);
s8 positional_sfx_distance_level(State *state);
void positional_sfx_task_run(SkiesTask *task);
void positional_sfx_start(s32 value_08, int value_0c_wide, int value_0d_wide, int value_18_wide, int packed_high_wide, int packed_middle_wide, f32 value_1c, f32 value_20, f32 value_24, f32 value_28);
void bound_sfx_task_run(SkiesTask *task);
void bound_sfx_start(s32 value_08, int value_0c_wide, int value_0d_wide, int value_18_wide, void *field_2c, f32 value_1c, f32 value_20, f32 value_24, f32 value_28);
s32 bound_sfx_slots_service(void);
s32 sfx_task_give_slot(SkiesTask *task, s32 state);
void sfx_task_stop_sequence(s32 owner);
s32 sfx_listener_volume_pan(SkiesSoundEmitter *state);
void panned_sfx_task_run(SkiesTask *task);
void panned_sfx_start(s32 value_08, int value_0c_wide, int value_0d_wide, int value_18_wide, int packed_high_wide, int packed_middle_wide, f32 value_1c, f32 value_20, f32 value_24, f32 value_28);
void sfx_tasks_stop_all(void);
void positional_sfx_list_reset(void);
void plain_sfx_task_run(SkiesTask *task);
void plain_sfx_start(s32 value_08, int value_0c_wide, int value_0d_wide, s32 value_18, f32 value_1c, f32 value_20, f32 value_24);
void fld_sfilter_task(FldSfilterTaskTask *task);
s32 panel_value_fade_by_time(s32 value, u32 target, PanelValueFadeByTimeRange *range);
s32 interpolation_step_two_axis(InterpolationStepTwoAxisInterpolation *interpolation);
void interpolation_target_set_six(InterpolationStepTwoAxisInterpolation *state, f32 targetX, f32 targetY);

/* --- 0x801677D0: start a positional sound emitter task --- */

/*
 * Departure from the decomp: the task header is the host SkiesTask (task.h): the decomp's retail header
 * (next +0x04, size +0x10, index +0x14) put flags at host +0x28 and slot 0 at
 * +0x38; here slot 0 is at host +0x28.
 * The emitter state (task slot 0) is the family's payload SkiesSoundEmitter
 * (sound_emitter.h): u32 words at their retail offsets up to +0x2C (+0x00 the sound
 * stream id, +0x18 a packed id/position word), then the owner task and the list links
 * as host pointers and this creator's fade tail, 0x60 host bytes, allocated at that
 * size instead of 0x4C. The decomp declares +0x00 and +0x18 `void *`; callers pass a
 * stream id and a packed position through those pointer parameters (ship_effect_slot_start_deferred,
 * ship_numbered_effect_spawn), so they are stored as u32.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header); Decision 0010.
 *
 * Creates an positional_emitter_task task under task_layer1 with the stream, position word,
 * kind, owner task and four floats, links it at the head of sound_emitter_list, seeds its
 * volume from positional_sound_volume_pan and applies it to the stream (sound_handle_set_volume).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void positional_emitter_start(void *owner, void *context, int kind_wide, void *context2,
                 f32 first, f32 second, f32 third, f32 fourth)
{
    s8 kind = (s8)kind_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *task;

    task = task_create_after_parent((*(void * *)&task_layer1), positional_emitter_task);
    task->slots[0] = arena_allocate_tracked(sizeof(SkiesSoundEmitter));
    SOUND_EMITTER(task)->handle_00 = (u32)(__UINTPTR_TYPE__)owner;
    SOUND_EMITTER(task)->value_08 = 0;
    SOUND_EMITTER(task)->kind_0c = 0;
    SOUND_EMITTER(task)->variant_0d = 0;
    SOUND_EMITTER(task)->packed_18 = (u32)(__UINTPTR_TYPE__)context;
    SOUND_EMITTER(task)->pan_0e = kind;
    SOUND_EMITTER(task)->mode_10 = 0;
    SOUND_EMITTER(task)->x_1c = first;
    SOUND_EMITTER(task)->y_20 = second;
    SOUND_EMITTER(task)->z_24 = third;
    SOUND_EMITTER(task)->radius_28 = fourth;
    SOUND_EMITTER(task)->target_3c = 0.0f;
    SOUND_EMITTER(task)->current_40 = 0.0f;
    SOUND_EMITTER(task)->rate_44 = 0.0f;
    SOUND_EMITTER(task)->owner_2c = context2;
    SOUND_EMITTER(task)->previous_30 = 0;
    SOUND_EMITTER(task)->next_34 = sound_emitter_list;
    if (sound_emitter_list != 0) {
        SOUND_EMITTER(sound_emitter_list)->previous_30 = task;
    }
    sound_emitter_list = task;
    SOUND_EMITTER(task)->fade_48 = 0.0f;
    SOUND_EMITTER(task)->count_38 = 0;
    SOUND_EMITTER(task)->target_3c = (f32)positional_sound_volume_pan(SOUND_EMITTER(task));
    SOUND_EMITTER(task)->current_40 = SOUND_EMITTER(task)->target_3c;
    SOUND_EMITTER(task)->rate_44 = 0.0f;
    sound_handle_set_volume((void *)(__UINTPTR_TYPE__)SOUND_EMITTER(task)->handle_00,
                (int)(SOUND_EMITTER(task)->current_40 - 128.0));
}

/* --- 0x801679A4: positional sound emitter task --- */

/*
 * Departure from the decomp: the task
 * header is the host SkiesTask (task.h): the decomp's retail header put flags/state
 * at host +0x28/+0x29 and slot 0 at +0x38; here they are at +0x18/+0x19 and +0x28.
 * The emitter state (task slot 0) is the family's payload SkiesSoundEmitter
 * (sound_emitter.h): u32 words at their retail offsets up to +0x2C, then the owner task
 * and the list links as host pointers and positional_emitter_start's fade tail. The stream id at
 * +0x00 is a u32 (sound_handle_is_playing and sound_request_stop_by_id take a u32 id; sound_handle_set_volume takes it
 * zero-extended in a `void *`).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header); Decision 0010.
 *
 * Closes when its own stop bit or the owner task's kill bit is set. States 0/0xFE
 * take a fresh nonzero serial and enter state 10, which ends with the stream, counts
 * the fade down and every fourth pass eases the volume toward positional_sound_volume_pan's target
 * (sound_handle_set_volume). State 0xFF stops a live stream, unlinks the task from
 * sound_emitter_list and kills it.
 */

/* Matching-only literal order: signed-conversion bias, 12.0f, 1.0f.
 * The configured function selector discards these two uncalled bodies and
 * retains their shared constants with the callback's remaining literals.
 * These are compilation aids, not audio behavior. */
static float order_conversion_bias(int value) { return (float)value; }
static void order_floats(void) { literal_order_sink(12.0f,1.0f); }
void positional_emitter_task(SkiesTask *task)
{
    SkiesSoundEmitter *state=SOUND_EMITTER(task);
    float factor,target;
    if((task->flags&0x20)||(state->owner_2c->flags&0x40)) task->state=0xFF;
    switch(task->state) {
    case 0: case 0xFE:
        if(++(*(unsigned int *)&sfx_sequence_serial)==0) (*(unsigned int *)&sfx_sequence_serial)=1;
        state->sequence_04=(*(unsigned int *)&sfx_sequence_serial);
        task->state=10;
    case 10:
        if(sound_handle_is_playing(state->handle_00)==0) {
            task->state=0xFF;
            break;
        }
        factor=1.0f;
        if(SOUND_EMITTER(task)->fade_48!=0.0f) {
            SOUND_EMITTER(task)->fade_48-=factor;
            if(SOUND_EMITTER(task)->fade_48==0.0f) task->state=0xFF;
            factor=SOUND_EMITTER(task)->fade_48/12.0f;
        }
        if((SOUND_EMITTER(task)->count_38&3)==0) {
            target=(float)positional_sound_volume_pan(state);
            if(target!=state->target_3c) {
                state->target_3c=target;
                state->rate_44=(state->target_3c-state->current_40)/12.0f;
            }
            if(state->rate_44!=0.0f) {
                state->current_40+=state->rate_44;
                if(state->current_40<=0.5+state->target_3c && state->current_40>=state->target_3c-0.5) {
                    state->current_40=state->target_3c;
                    state->rate_44=0.0f;
                }
            }
            if(state->rate_44!=0.0f || 1.0!=factor)
                sound_handle_set_volume((void *)(__UINTPTR_TYPE__)state->handle_00,(int)((float)(state->current_40*factor)-127.0));
        }
        SOUND_EMITTER(task)->count_38++;
        break;
    case 0xFF:
        if(sound_handle_is_playing(state->handle_00)==1) sound_request_stop_by_id(state->handle_00);
        if(SOUND_EMITTER(task)->previous_30==0) sound_emitter_list=SOUND_EMITTER(task)->next_34;
        else SOUND_EMITTER(SOUND_EMITTER(task)->previous_30)->next_34=SOUND_EMITTER(task)->next_34;
        if(SOUND_EMITTER(task)->next_34!=0) SOUND_EMITTER(SOUND_EMITTER(task)->next_34)->previous_30=SOUND_EMITTER(task)->previous_30;
        task->flags|=0x40;
        break;
    }
}

/* --- 0x80167C34: positional sound volume and pan --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the
 * owner task's header is the host SkiesTask (task.h): the decomp's retail header put
 * slot 0 at host +0x38; here it is at +0x28. The emitter state is the family's payload
 * SkiesSoundEmitter (sound_emitter.h), which this unit already declared with the same
 * host layout. The SDK's atan2 is declared with the double parameters the bridge
 * defines (decision 0013).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header); Decision 0010.
 *
 * Takes the source object from the owner task's payload (or actor_find_by_id of the
 * packed id), transforms the stored point through its view and returns the volume
 * from the listener distance (clamped to 0x14..0xFF, 0 out of range, -0x7F without
 * an object), updating the two-byte pan table for indices 0 and 1.
 */

s32 positional_sound_volume_pan(SkiesSoundEmitter *state)
{
    SkiesTask *task;
    void *object;
    void *view;
    f32 output[3];
    f32 input[3];
    f32 delta[3];
    f32 distance;
    f32 first_angle;
    f32 second_angle;
    s32 stored_angle;
    s32 result;
    s32 angle_a;
    s32 angle_b;
    s32 biased;
    u32 packed;
    task = state->owner_2c;
    packed = state->packed_18;
    biased = packed + 0x7F;
    if (task != 0) {
        object = task->slots[0];
    } else {
        object = actor_find_by_id(packed >> 16);
    }
    if (object == 0 && stage_is_open_sky() != 0) {
        return -0x7F;
    }
    view = actor_script_target(object);
    input[0] = state->x_1c;
    input[1] = state->y_20;
    input[2] = state->z_24;
    actor_node_pose_sample_at(view, 3, output, 0, input, 0, 1);
    delta[0] = camera_view[0] - output[0];
    delta[1] = camera_view[1] - output[1];
    delta[2] = camera_view[2] - output[2];
    distance = vector_length(delta);
    if (state->pan_0e >= 0) {
        first_angle = (f32)fn_802629B0(output[0] - camera_view[0],
                                       output[2] - camera_view[2]);
        second_angle = (f32)fn_802629B0(camera_view[3], camera_view[5]);
        angle_a = (s32)(10430.381f * first_angle);
        angle_b = (s32)(10430.381f * second_angle);
        result = angle_b - angle_a;
        stored_angle = (s32)(127.0f *
                             (0.5f *
                              (1.0f - angle_sine_16bit(result))));
        if (state->pan_0e < 2) {
            ((u8 *)&sound_emitter_previous_pans)[state->pan_0e] = ((u8 *)&sound_emitter_pans)[state->pan_0e];
            ((u8 *)&sound_emitter_pans)[state->pan_0e] = (u8)((stored_angle ^ 0x7F) + 0x80);
            if (((u8 *)&sound_emitter_previous_pans)[state->pan_0e] != ((u8 *)&sound_emitter_pans)[state->pan_0e]) {
                ship_stats_table_update_stub(((u8 *)&sound_emitter_pans));
            }
        }
    }
    if (distance >= 0.0f && state->radius_28 >= 0.0f) {
        f32 radius = 2.0f * state->radius_28;
        s32 value;
        value = (s32)((f32)biased * (radius - distance) / radius);
        value = (s32)((f32)value * (1.0f - fade_level));
        value = value > 0x14 ? value : 0x14;
        return value >= 0xFF ? 0xFF : value;
    }
    return 0;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80167EF0: volume level of a positional sound by distance to the player --- */

/*
 * positional_sfx_distance_level: volume level of a positional sound by distance to the player.
 *
 * Game: from the squared distance between the player and the sound's object; -0x7F when there is
 *   no object.
 * In: the sound state.
 * Out: the level (signed byte).
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
s8 positional_sfx_distance_level(State *state) {
    void *object;
    void *view;
    float output[3];
    float input[3];
    float horizontal, vertical, distance, total;
    s8 result;
    if (player_actor != 0) {
        object = actor_find_by_id(state->packed >> 16);
        if (object == 0 && stage_is_open_sky() != 0)
            return -0x7F;
        view = actor_script_target(object);
        input[0] = state->x;
        input[1] = state->y;
        input[2] = state->z;
        actor_node_pose_sample_at(view, 3, output, 0, input, 0, 1);
        horizontal = (float)fn_802629F0(player_actor->position.y - output[1], 2.0);
        vertical = (float)fn_802629F0(player_actor->position.x - output[0], 2.0);
        distance = (float)fn_802629F0(player_actor->position.z - output[2], 2.0);
        total = vertical + horizontal;
        total = distance + total;
    } else {
        total = -1.0f;
    }
    result = (s8)(state->packed & 0xFF);
    if (total >= 0.0f && state->radius >= 0.0f) {
        if (total > (float)fn_802629F0(state->radius, 2.0)) {
            result = -0x7F;
        } else {
            float radius = state->radius;
            result = (s8)(int)(1.0f + (float)(result + 0x7E) *
                ((radius - math_signed_sqrt(total)) / radius) - 127.0f);
        }
    }
    return result;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801680B4: run one positional sound-effect task --- */

/*
 * Departure from the decomp: the
 * task header is the host SkiesTask (task.h), where the decomp's retail header (next
 * +0x04, size +0x10, index +0x14 as words) put the flags and state at host +0x28/+0x29
 * and slot 0 at +0x38. The payload is SkiesSoundEmitter (sound_emitter.h). The slot
 * table sfx_slot_table keeps the host layout this unit declares (three {task pointer,
 * u32 state} entries).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009; Decision 0010.
 *
 * The first task of the list clears the slot table. States 0/0xFE give the task a
 * sequence number (published in field_script_state when it has a table index) and enter 5,
 * which asks the slot manager for a slot (sfx_task_give_slot) whenever the volume at the
 * listener (positional_sfx_distance_level) changes while audible; state 10 follows a playing sound and
 * frees it when it ends or falls silent. State 0xFF stops the sound, leaves the slot
 * table and the sound_emitter_list list and sets the kill flag. The last task of the list
 * runs the slot manager (bound_sfx_slots_service).
 */

static inline f64 fabs(f64 value)
{
    return __fabs(value);
}

void positional_sfx_task_run(SkiesTask *task)
{
    SkiesSoundEmitter *payload;
    SkiesTask *previous;
    SkiesTask *next;
    s8 result;
    s32 end;
    s32 index;
    u8 table_index;

    end = 0;
    if ((task->flags & 0x20) != 0) {
        task->state = 0xff;
    }

    payload = SOUND_EMITTER(task);
    if (payload->previous_30 == 0) {
        sfx_slot_table.entries[0].task = 0;
        sfx_slot_table.entries[0].state = 0;
        sfx_slot_table.entries[1].task = 0;
        sfx_slot_table.entries[1].state = 0;
        sfx_slot_table.entries[2].task = 0;
        sfx_slot_table.entries[2].state = 0;
    }
    if (payload->next_34 == 0) {
        end = 1;
    }

    switch (task->state) {
    case 0:
    case 0xfe:
        sfx_sequence_serial += 1;
        if (sfx_sequence_serial == 0) {
            sfx_sequence_serial = 1;
        }
        payload->sequence_04 = sfx_sequence_serial;
        table_index = (payload->packed_18 >> 8) & 0xff;
        if (table_index != 0) {
            field_script_state[0x586 + table_index] = payload->sequence_04;
        }
        task->state = 5;
        /* fall through */
    case 5:
        result = positional_sfx_distance_level(payload);
        if ((s8)result > -0x7f) {
            if (payload->handle_00 == 0 ||
                (s8)result != payload->volume_0f) {
                payload->volume_0f = result;
                sfx_task_give_slot(task, 1);
            }
        }
        break;

    case 10:
        if (sound_handle_is_playing(payload->handle_00) == 0) {
            payload->handle_00 = 0;
            task->state = 5;
            break;
        }
        result = positional_sfx_distance_level(payload);
        if (result == -0x7f) {
            sound_request_stop_by_id(payload->handle_00);
            payload->handle_00 = 0;
            task->state = 5;
            break;
        }
        if (fabs((f64)((s32)result - (s32)payload->volume_0f)) >=
            2.0) {
            payload->volume_0f = result;
            sfx_task_give_slot(task, 2);
        } else {
            sfx_task_give_slot(task, 3);
        }
        break;

    case 0xff:
        if (payload->handle_00 >= 2 && sound_handle_is_playing(payload->handle_00) == 1) {
            sound_request_stop_by_id(payload->handle_00);
            payload->handle_00 = 0;
        }
        for (index = 0; index < 3; index++) {
            if (sfx_slot_table.entries[index].task == task) {
                sfx_slot_table.entries[index].task = 0;
                sfx_slot_table.entries[index].state = 0;
                break;
            }
        }
        payload = SOUND_EMITTER(task);
        previous = payload->previous_30;
        if (previous == 0) {
            sound_emitter_list = payload->next_34;
        } else {
            SOUND_EMITTER(previous)->next_34 = payload->next_34;
        }
        payload = SOUND_EMITTER(task);
        next = payload->next_34;
        if (next != 0) {
            SOUND_EMITTER(next)->previous_30 = payload->previous_30;
        }
        task->flags |= 0x40;
        break;

    default:
        break;
    }

    if (end != 0) {
        bound_sfx_slots_service();
    }
}

/* --- 0x80168398: start a positional sound effect at an object's point --- */

/*
 * Departure from the decomp: the task header is the host SkiesTask (task.h), where the decomp's
 * retail header (next +0x04, size +0x10, index +0x14 as words) put slot 0 at host +0x38
 * and the flags at +0x28. The payload is SkiesSoundEmitter (sound_emitter.h), allocated
 * at its host size instead of 0x4C.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009; Decision 0010.
 *
 * Creates an positional_sfx_task_run task under task_layer1 with the effect's index and variant,
 * its packed base volume, table index and object id, its point and radius, silent, and
 * links it at the head of sound_emitter_list.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void positional_sfx_start(s32 value_08, int value_0c_wide, int value_0d_wide, int value_18_wide,
                 int packed_high_wide, int packed_middle_wide, f32 value_1c,
                 f32 value_20, f32 value_24, f32 value_28)
{ u8 value_0c = (u8)value_0c_wide; u8 value_0d = (u8)value_0d_wide; u8 value_18 = (u8)value_18_wide; u16 packed_high = (u16)packed_high_wide; u8 packed_middle = (u8)packed_middle_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *task = task_create_after_parent(task_layer1, positional_sfx_task_run);

    task->slots[0] = arena_allocate_counted_flagged_list0(1, sizeof(SkiesSoundEmitter));
    SOUND_EMITTER(task)->handle_00 = 0;
    SOUND_EMITTER(task)->value_08 = value_08;
    SOUND_EMITTER(task)->kind_0c = value_0c;
    SOUND_EMITTER(task)->variant_0d = value_0d;
    SOUND_EMITTER(task)->pan_0e = -1;
    SOUND_EMITTER(task)->mode_10 = 0;
    SOUND_EMITTER(task)->packed_18 = value_18;
    SOUND_EMITTER(task)->packed_18 |= packed_middle << 8;
    SOUND_EMITTER(task)->packed_18 |= packed_high << 16;
    SOUND_EMITTER(task)->x_1c = value_1c;
    SOUND_EMITTER(task)->y_20 = value_20;
    SOUND_EMITTER(task)->z_24 = value_24;
    SOUND_EMITTER(task)->radius_28 = value_28;
    SOUND_EMITTER(task)->volume_0f = -0x7f;
    SOUND_EMITTER(task)->owner_2c = 0;
    SOUND_EMITTER(task)->previous_30 = 0;
    SOUND_EMITTER(task)->next_34 = sound_emitter_list;
    if (sound_emitter_list != 0) {
        SOUND_EMITTER(sound_emitter_list)->previous_30 = task;
    }
    sound_emitter_list = task;
}

/* --- 0x801684E8: run one sound-effect task bound to a task --- */

/*
 * Departure from the decomp: the task header is the host SkiesTask (task.h), where the decomp's retail header
 * (next +0x04, size +0x10, index +0x14 as words) put the flags and state at host
 * +0x28/+0x29 and slot 0 at +0x38, and read the owner task's kill flag at +0x28. The
 * payload is SkiesSoundEmitter (sound_emitter.h): its +0x00 is the u32 sound handle, as
 * its creator bound_sfx_start and the slot manager bound_sfx_slots_service declare it, not a `void *`
 * that moved every later field on the host. The slot table sfx_slot_table has host
 * layout (positional_sfx_task_run declares three {task pointer, u32 state} entries, 0x30 host
 * bytes), so the first task of the list clears its entries through that layout instead
 * of as six u32 words at retail offsets, which on the host cleared the first two task
 * pointers' halves and left the third. sound_effect_play's widened prototype is kept.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009; Decision 0010.
 *
 * Gives the task a sequence number, starts its sound (sound_effect_play) when the
 * effect's volume at the listener (sfx_listener_volume_pan) changes, updates it while it plays and
 * stops it when it goes out of range; it ends with its owner, or once silent when it
 * is a one-shot (+0x10). State 0xFF unlinks the task from sound_emitter_list's list. The
 * last task of the list runs the slot manager (bound_sfx_slots_service).
 */

/* positional_sfx_task_run's layout: retail 0x18 bytes, host 0x30. */

void bound_sfx_task_run(SkiesTask *task)
{
    SkiesSoundEmitter *payload;
    s32 value;
    s32 end;

    end = 0;
    payload = SOUND_EMITTER(task);
    if ((task->flags & 0x20) != 0 ||
        (payload->owner_2c->flags & 0x40) != 0) {
        task->state = 0xff;
    }

    if (payload->previous_30 == 0) {
        sfx_slot_table.entries[0].task = 0;
        sfx_slot_table.entries[0].state = 0;
        sfx_slot_table.entries[1].task = 0;
        sfx_slot_table.entries[1].state = 0;
        sfx_slot_table.entries[2].task = 0;
        sfx_slot_table.entries[2].state = 0;
    }
    if (payload->next_34 == 0) {
        end = 1;
    }

    switch (task->state) {
    case 0xfe:
    case 0:
        sfx_sequence_serial++;
        if (sfx_sequence_serial == 0) {
            sfx_sequence_serial = 1;
        }
        payload->sequence_04 = sfx_sequence_serial;
        task->state = 5;
        /* fall through */
    case 5:
        value = sfx_listener_volume_pan(payload);
        if ((s8)value > -0x7f && (s8)value != payload->volume_0f) {
            payload->handle_00 = (u32)(__UINTPTR_TYPE__)sound_effect_play(0xf, payload->kind_0c, payload->variant_0d);
            sound_handle_set_volume((void *)(__UINTPTR_TYPE__)payload->handle_00, value);
            payload->volume_0f = value;
            payload->delay_12 = (s32)(2.0f *
                (3.0517578e-5f * game_rand())) + 1;
            task->state = 10;
        } else if (payload->mode_10 != 0) {
            task->state = 0xff;
        }
        break;
    case 10:
        if (sound_handle_is_playing(payload->handle_00) == 0) {
            task->state = 0xff;
            break;
        }
        value = sfx_listener_volume_pan(payload);
        if (__fabs((f64)((s8)value - payload->volume_0f)) >= 2.0) {
            sound_handle_set_volume((void *)(__UINTPTR_TYPE__)payload->handle_00, value);
            payload->volume_0f = value;
        }
        if (payload->pan_0e != -1) {
            ship_stats_table_update_stub(&sound_emitter_pans);
        }
        if ((s8)value == -0x7f) {
            sound_request_stop_by_id(payload->handle_00);
            payload->handle_00 = 0;
            task->state = 5;
        }
        break;
    case 0xff:
        if (payload->handle_00 >= 2) {
            if (sound_handle_is_playing(payload->handle_00) == 1) {
                sound_request_stop_by_id(payload->handle_00);
            }
        }
        if (SOUND_EMITTER(task)->previous_30 == 0) {
            sound_emitter_list = SOUND_EMITTER(task)->next_34;
        } else {
            SOUND_EMITTER(SOUND_EMITTER(task)->previous_30)->next_34 =
                SOUND_EMITTER(task)->next_34;
        }
        if (SOUND_EMITTER(task)->next_34 != 0) {
            SOUND_EMITTER(SOUND_EMITTER(task)->next_34)->previous_30 =
                SOUND_EMITTER(task)->previous_30;
        }
        task->flags |= 0x40;
        break;
    default:
        break;
    }

    if (end != 0) {
        bound_sfx_slots_service();
    }
}

/* --- 0x801687E0: start a sound effect bound to a task --- */

/*
 * Departure from the decomp: the
 * task header is the host SkiesTask (task.h), where the decomp's retail header (next
 * +0x04, size +0x10, index +0x14 as words) put slot 0 at host +0x38 and the flags at
 * +0x28. The payload is SkiesSoundEmitter (sound_emitter.h), allocated at its host size
 * instead of 0x4C; the owner task at +0x2C is a host pointer, as bound_sfx_task_run and
 * sfx_listener_volume_pan read it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009; Decision 0010.
 *
 * Creates an bound_sfx_task_run task under task_layer1 with the effect's index and variant,
 * its base volume, the owner task whose slot 0 is the source and the point and radius
 * in that source's space, silent and ending once silent (+0x10 = 1), and links it at
 * the head of sound_emitter_list.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void bound_sfx_start(s32 value_08, int value_0c_wide, int value_0d_wide, int value_18_wide,
                 void *field_2c, f32 value_1c, f32 value_20,
                 f32 value_24, f32 value_28)
{ u8 value_0c = (u8)value_0c_wide; u8 value_0d = (u8)value_0d_wide; s8 value_18 = (s8)value_18_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *task = task_create_after_parent(task_layer1, bound_sfx_task_run);

    task->slots[0] = arena_allocate_counted_flagged_list0(1, sizeof(SkiesSoundEmitter));
    SOUND_EMITTER(task)->handle_00 = 0;
    SOUND_EMITTER(task)->value_08 = value_08;
    SOUND_EMITTER(task)->kind_0c = value_0c;
    SOUND_EMITTER(task)->variant_0d = value_0d;
    SOUND_EMITTER(task)->packed_18 = value_18;
    SOUND_EMITTER(task)->pan_0e = -1;
    SOUND_EMITTER(task)->mode_10 = 1;
    SOUND_EMITTER(task)->x_1c = value_1c;
    SOUND_EMITTER(task)->y_20 = value_20;
    SOUND_EMITTER(task)->z_24 = value_24;
    SOUND_EMITTER(task)->radius_28 = value_28;
    SOUND_EMITTER(task)->volume_0f = -0x7f;
    SOUND_EMITTER(task)->owner_2c = field_2c;
    SOUND_EMITTER(task)->previous_30 = 0;
    SOUND_EMITTER(task)->next_34 = sound_emitter_list;
    if (sound_emitter_list != 0) {
        SOUND_EMITTER(sound_emitter_list)->previous_30 = task;
    }
    sound_emitter_list = task;
}

/* --- 0x80168908: keep the three bound sound slots playing --- */

/* Retail keeps r3 out of every scratch web from entry through the loop header
 * (`lis r4` base temp, `lwz r4, 0(r31)` slot object; unique in the DOL): the
 * definition returns int yet has no return statement, so CodeWarrior treats
 * the undefined return register as live. Callers ignore the value. */
/*
 * bound_sfx_slots_service: keep the three bound sound slots playing.
 *
 * Game: clears a slot whose object has finished; restarts a stopped sound, applies its volume and
 *   keeps applying it.
 * In: none.
 * Out: none.
 * Side effects: plays sounds; writes sfx_slot_table.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 bound_sfx_slots_service(void)
{
    s32 i;
    BoundSfxSlotsServiceObject *object;
    BoundSfxSlotsServiceData *data;

    for (i = 0; i < 3; i++) {
        object = ((BoundSfxSlotsServiceSlot *)&sfx_slot_table)[i].object_00;
        if (object == 0) {
            continue;
        }
        if (object->flags_18 & 0x40) {
            ((BoundSfxSlotsServiceSlot *)&sfx_slot_table)[i].object_00 = 0;
            ((BoundSfxSlotsServiceSlot *)&sfx_slot_table)[i].state_04 = 0;
            continue;
        }
        data = object->data_24;
        switch (((BoundSfxSlotsServiceSlot *)&sfx_slot_table)[i].state_04) {
        case 1:
            if (sound_handle_is_playing(data->handle_00) == 0 || data->handle_00 <= 2) {
                data->handle_00 = ((u32 (*)(s32, s32, s32))sound_effect_play)(-1, data->kind_0C, data->variant_0D);
                ((BoundSfxSlotsServiceSlot *)&sfx_slot_table)[i].object_00->timer_19 = 10;
            }
            ((void (*)(u32, s32))sound_handle_set_volume)(data->handle_00, data->mode_0F);
            ((BoundSfxSlotsServiceSlot *)&sfx_slot_table)[i].state_04 = 2;
            break;
        case 2:
            ((void (*)(u32, s32))sound_handle_set_volume)(data->handle_00, data->mode_0F);
            break;
        case 3:
        default:
            break;
        }
    }
}

/* --- 0x80168A04: give a sound-effect task a playback slot --- */

/*
 * Departure from the decomp: the task header is the host SkiesTask (task.h), where the decomp's retail header (next
 * +0x04, size +0x10, index +0x14 as words) put the state at host +0x29 and slot 0 at
 * +0x38. The payload is SkiesSoundEmitter (sound_emitter.h). The slot table
 * sfx_slot_table keeps the host layout this unit declares (three {task pointer, s32
 * state} entries).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009; Decision 0010.
 *
 * Takes a free slot of the three, or else the first held by a quieter task (stopping
 * that task's sound when it was playing and sending it back to state 5), and returns 1;
 * with no slot, stops the task's own sound unless it is only asking to start (state 1),
 * sends it back to state 5 and returns 0.
 */

s32 sfx_task_give_slot(SkiesTask *task, s32 state)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        if (((SfxTaskGiveSlotEntry *)&sfx_slot_table)[i].task == 0) {
            ((SfxTaskGiveSlotEntry *)&sfx_slot_table)[i].task = task;
            ((SfxTaskGiveSlotEntry *)&sfx_slot_table)[i].state = state;
            return 1;
        }
    }
    for (i = 0; i < 3; i++) {
        if (SOUND_EMITTER(((SfxTaskGiveSlotEntry *)&sfx_slot_table)[i].task)->volume_0f < SOUND_EMITTER(task)->volume_0f) {
            if (((SfxTaskGiveSlotEntry *)&sfx_slot_table)[i].state == 2 || ((SfxTaskGiveSlotEntry *)&sfx_slot_table)[i].state == 3) {
                if (sound_handle_is_playing(SOUND_EMITTER(((SfxTaskGiveSlotEntry *)&sfx_slot_table)[i].task)->handle_00) != 0) {
                    sound_request_stop_by_id(SOUND_EMITTER(((SfxTaskGiveSlotEntry *)&sfx_slot_table)[i].task)->handle_00);
                }
                ((SfxTaskGiveSlotEntry *)&sfx_slot_table)[i].task->state = 5;
                SOUND_EMITTER(((SfxTaskGiveSlotEntry *)&sfx_slot_table)[i].task)->handle_00 = 0;
            }
            ((SfxTaskGiveSlotEntry *)&sfx_slot_table)[i].task = task;
            ((SfxTaskGiveSlotEntry *)&sfx_slot_table)[i].state = state;
            return 1;
        }
    }
    if (SOUND_EMITTER(task)->handle_00 > 2 && state != 1) {
        if (sound_handle_is_playing(SOUND_EMITTER(task)->handle_00) != 0) {
            sound_request_stop_by_id(SOUND_EMITTER(task)->handle_00);
        }
    }
    task->state = 5;
    return 0;
}

/* --- 0x80168B7C: stop the sound-effect task with a sequence number --- */

/*
 * Departure from the decomp: the list sound_emitter_list holds tasks, read through the host SkiesTask (task.h)
 * and their SkiesSoundEmitter payloads (sound_emitter.h). The decomp's views (nine u32
 * words then the payload pointer, and a payload of u32 words with a `void *` at +0x04)
 * compared the script's value with the 8 host bytes at payload +0x08 instead of the
 * sequence number at +0x04, so no task ever matched. The value is the s32 its one
 * caller (script_cmd_remove_linked_entry, script command 0xCB) passes, compared with the u32 sequence.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009; Decision 0010.
 *
 * Walks the list from its head and releases (task_release) the first task whose
 * sequence number equals the value; 0 does nothing.
 */

void sfx_task_stop_sequence(s32 owner) {
    SkiesSoundEmitter *link;
    SkiesTask *entry;

    if (owner == 0) {
        return;
    }

    entry = sound_emitter_list;
    while (entry != 0) {
        SkiesTask *next;

        link = SOUND_EMITTER(entry);
        next = link->next_34;
        if (link->sequence_04 == (u32)owner) {
            task_release(entry);
            break;
        }
        entry = next;
    }
}

/* --- 0x80168BD4: volume and pan of a sound effect at the listener --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the payload is SkiesSoundEmitter (sound_emitter.h), and the owner task's
 * header is the host SkiesTask (task.h), whose slot 0 (the source object) is at host
 * +0x28; the decomp's retail header put it at +0x38.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009; Decision 0010.
 *
 * Takes the source object from the owner task's slot 0 (or actor_find_by_id of the packed
 * id), transforms the stored point through its view and returns the volume from the
 * listener distance (-0x7F out of range or without an object), storing the pan for
 * pan slots 0 and 1 in sound_emitter_pans.
 */

s32 sfx_listener_volume_pan(SkiesSoundEmitter *state)
{
    SkiesTask *task;
    void *object;
    void *view;
    f32 output[3];
    f32 input[3];
    f32 horizontal;
    f32 vertical;
    f32 distance;
    f32 total;
    f32 first_angle;
    f32 second_angle;
    s32 stored_angle;
    s32 result;
    s32 angle_a;
    s32 angle_b;

    task = state->owner_2c;
    if (task != 0) {
        object = task->slots[0];
    } else {
        object = actor_find_by_id(state->packed_18 >> 16);
    }

    if (object == 0 && stage_is_open_sky() != 0) {
        return -0x7F;
    }

    view = actor_script_target(object);
    input[0] = state->x_1c;
    input[1] = state->y_20;
    input[2] = state->z_24;
    actor_node_pose_sample_at(view, 3, output, 0, input, 0, 1);

    horizontal = (f32)fn_802629F0(camera_view[1] - output[1], 2.0);
    vertical = (f32)fn_802629F0(camera_view[0] - output[0], 2.0);
    distance = (f32)fn_802629F0(camera_view[2] - output[2], 2.0);
    total = vertical + horizontal;
    total = distance + total;

    if (state->pan_0e >= 0) {
        first_angle = (f32)fn_802629B0(output[0] - camera_view[0],
                                       output[2] - camera_view[2]);
        second_angle = (f32)fn_802629B0(camera_view[3], camera_view[5]);
        angle_a = (s32)(10430.381f * first_angle);
        angle_b = (s32)(10430.381f * second_angle);
        result = angle_b - angle_a;
        stored_angle = (s32)(127.0f *
                             (0.5f *
                              (1.0f - angle_sine_16bit(result))));
        if (state->pan_0e < 2) {
            ((u8 *)&sound_emitter_pans)[state->pan_0e] = (u8)stored_angle;
        }
    }

    result = (s8)(state->packed_18 & 0xFF);
    if (total >= 0.0f && state->radius_28 >= 0.0f) {
        if (total > (f32)fn_802629F0(state->radius_28, 2.0)) {
            result = -0x7F;
        } else {
            f32 radius = state->radius_28;
            result = (s32)(s8)(1.0f +
                               (f32)(result + 0x7E) *
                                   ((radius - math_signed_sqrt(total)) / radius) -
                               127.0f);
        }
    }

    return result;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80168E54: run one panned positional sound-effect task --- */

/*
 * Departure from the decomp: the task header is the host SkiesTask (task.h), where the decomp's retail
 * header (next +0x04, size +0x10, index +0x14 as words) put the flags and state at host
 * +0x28/+0x29 and slot 0 at +0x38. The payload is SkiesSoundEmitter (sound_emitter.h);
 * the decomp declared its owner word +0x2C `u32`, which put the list links at host
 * +0x30/+0x38 instead of +0x38/+0x40. The slot table sfx_slot_table keeps the host layout
 * this unit declares (three {task pointer, u32 state} entries).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009; Decision 0010.
 *
 * The first task of the list clears the slot table. States 0/0xFE give the task a
 * sequence number (published in field_script_state when it has a table index) and enter 5,
 * which asks the slot manager for a slot (sfx_task_give_slot) when the volume and pan at the
 * listener (sfx_listener_volume_pan) change while audible; state 10 follows a playing sound and
 * frees it when it ends or falls silent. State 0xFF stops the sound, leaves the slot
 * table and the sound_emitter_list list and sets the kill flag. The last task of the list
 * runs the slot manager (bound_sfx_slots_service) and clears the slot table.
 */

void panned_sfx_task_run(SkiesTask *task)
{
    SkiesSoundEmitter *payload;
    SkiesTask *previous;
    SkiesTask *next;
    s8 result;
    s32 index;
    u8 table_index;
    s32 last;

    last = 0;
    if ((task->flags & 0x20) != 0) {
        task->state = 0xff;
    }

    payload = SOUND_EMITTER(task);
    if (payload->previous_30 == 0) {
        (*(PannedSfxTaskRunManager *)&sfx_slot_table).entries[0].task = 0;
        (*(PannedSfxTaskRunManager *)&sfx_slot_table).entries[0].state = 0;
        (*(PannedSfxTaskRunManager *)&sfx_slot_table).entries[1].task = 0;
        (*(PannedSfxTaskRunManager *)&sfx_slot_table).entries[1].state = 0;
        (*(PannedSfxTaskRunManager *)&sfx_slot_table).entries[2].task = 0;
        (*(PannedSfxTaskRunManager *)&sfx_slot_table).entries[2].state = 0;
    }
    if (payload->next_34 == 0) {
        last = 1;
    }

    switch (task->state) {
    case 0:
    case 0xfe:
        sfx_sequence_serial += 1;
        if (sfx_sequence_serial == 0) {
            sfx_sequence_serial = 1;
        }
        payload->sequence_04 = sfx_sequence_serial;
        table_index = payload->packed_18 >> 8;
        if (table_index != 0) {
            field_script_state[0x586 + table_index] = payload->sequence_04;
        }
        task->state = 5;

    case 5:
        result = ((s8 (*)(SkiesSoundEmitter *))sfx_listener_volume_pan)(payload);
        if (result > -0x7f && result != payload->volume_0f) {
            payload->volume_0f = result;
            sfx_task_give_slot(task, 1);
        }
        break;

    case 10:
        if (sound_handle_is_playing(payload->handle_00) == 0) {
            payload->handle_00 = 0;
            task->state = 5;
            break;
        }
        result = ((s8 (*)(SkiesSoundEmitter *))sfx_listener_volume_pan)(payload);
        if (result == -0x7f) {
            sound_request_stop_by_id(payload->handle_00);
            payload->handle_00 = 0;
            task->state = 5;
            break;
        }
        if (fabs((f64)((s32)result - (s32)payload->volume_0f)) >= 2.0) {
            payload->volume_0f = result;
            sfx_task_give_slot(task, 2);
        } else {
            sfx_task_give_slot(task, 3);
        }
        break;

    case 0xff:
        if (payload->handle_00 >= 2 && sound_handle_is_playing(payload->handle_00) == 1) {
            sound_request_stop_by_id(payload->handle_00);
        }
        for (index = 0; index < 3; index++) {
            if ((*(PannedSfxTaskRunManager *)&sfx_slot_table).entries[index].task == task) {
                (*(PannedSfxTaskRunManager *)&sfx_slot_table).entries[index].task = 0;
                (*(PannedSfxTaskRunManager *)&sfx_slot_table).entries[index].state = 0;
                break;
            }
        }

        payload = SOUND_EMITTER(task);
        previous = payload->previous_30;
        if (previous == 0) {
            sound_emitter_list = payload->next_34;
        } else {
            SOUND_EMITTER(previous)->next_34 = payload->next_34;
        }

        payload = SOUND_EMITTER(task);
        next = payload->next_34;
        if (next != 0) {
            SOUND_EMITTER(next)->previous_30 = payload->previous_30;
        }
        task->flags |= 0x40;
        break;
    }

    if (last != 0) {
        bound_sfx_slots_service();
        (*(PannedSfxTaskRunManager *)&sfx_slot_table).entries[0].task = 0;
        (*(PannedSfxTaskRunManager *)&sfx_slot_table).entries[0].state = 0;
        (*(PannedSfxTaskRunManager *)&sfx_slot_table).entries[1].task = 0;
        (*(PannedSfxTaskRunManager *)&sfx_slot_table).entries[1].state = 0;
        (*(PannedSfxTaskRunManager *)&sfx_slot_table).entries[2].task = 0;
        (*(PannedSfxTaskRunManager *)&sfx_slot_table).entries[2].state = 0;
    }
}

/* --- 0x80169144: start a positional sound effect with pan --- */

/*
 * Departure from the decomp: the task header is the host SkiesTask (task.h), where the decomp's retail header
 * (next +0x04, size +0x10, index +0x14 as words) put slot 0 at host +0x38 and the flags
 * at +0x28. The payload is SkiesSoundEmitter (sound_emitter.h), allocated at its host
 * size instead of 0x4C.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009; Decision 0010.
 *
 * Creates an panned_sfx_task_run task under task_layer1 with the effect's index and variant,
 * its packed base volume, table index and object id, its point and radius, silent, and
 * links it at the head of sound_emitter_list.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void panned_sfx_start(s32 value_08, int value_0c_wide, int value_0d_wide, int value_18_wide,
                 int packed_high_wide, int packed_middle_wide, f32 value_1c,
                 f32 value_20, f32 value_24, f32 value_28)
{ u8 value_0c = (u8)value_0c_wide; u8 value_0d = (u8)value_0d_wide; s8 value_18 = (s8)value_18_wide; u16 packed_high = (u16)packed_high_wide; u8 packed_middle = (u8)packed_middle_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *task = task_create_after_parent(task_layer1, panned_sfx_task_run);

    task->slots[0] = arena_allocate_counted_flagged_list0(1, sizeof(SkiesSoundEmitter));
    SOUND_EMITTER(task)->handle_00 = 0;
    SOUND_EMITTER(task)->value_08 = value_08;
    SOUND_EMITTER(task)->kind_0c = value_0c;
    SOUND_EMITTER(task)->variant_0d = value_0d;
    SOUND_EMITTER(task)->packed_18 = value_18;
    SOUND_EMITTER(task)->packed_18 |= packed_middle << 8;
    SOUND_EMITTER(task)->packed_18 |= packed_high << 16;
    SOUND_EMITTER(task)->pan_0e = -1;
    SOUND_EMITTER(task)->mode_10 = 0;
    SOUND_EMITTER(task)->x_1c = value_1c;
    SOUND_EMITTER(task)->y_20 = value_20;
    SOUND_EMITTER(task)->z_24 = value_24;
    SOUND_EMITTER(task)->radius_28 = value_28;
    SOUND_EMITTER(task)->volume_0f = -0x7f;
    SOUND_EMITTER(task)->owner_2c = 0;
    SOUND_EMITTER(task)->previous_30 = 0;
    SOUND_EMITTER(task)->next_34 = sound_emitter_list;
    if (sound_emitter_list != 0) {
        SOUND_EMITTER(sound_emitter_list)->previous_30 = task;
    }
    sound_emitter_list = task;
}

/* --- 0x80169294: stop every sound-effect task --- */

/*
 * Departure from the decomp: the list
 * sound_emitter_list holds tasks, read through the host SkiesTask (task.h) and their
 * SkiesSoundEmitter payloads (sound_emitter.h). The decomp's views (nine u32 words then
 * the payload pointer, and a payload of u32 words with a `void *` at +0x04) reached the
 * link at host +0x40 only because their padding happened to line up.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009; Decision 0010.
 *
 * Releases (task_release) every task of the list, reading each one's successor first,
 * and fills the two 8-byte pan masks sound_emitter_pans and sound_emitter_previous_pans with 0x40.
 */

void *memset(void *destination, int value, u32 length);

void sfx_tasks_stop_all(void) {
    SkiesTask *entry;

    entry = sound_emitter_list;
    while (entry != 0) {
        SkiesTask *next = SOUND_EMITTER(entry)->next_34;
        task_release(entry);
        entry = next;
    }

    memset(&sound_emitter_pans, 0x40, sizeof(sound_emitter_pans));
    memset(&sound_emitter_previous_pans, 0x40, sizeof(sound_emitter_previous_pans));
}

/* --- 0x801692F8: reset the positional sound-effect list --- */

/*
 * Departure from the decomp: the slot table sfx_slot_table has host layout (positional_sfx_task_run declares three
 * {task pointer, u32 state} entries, 0x30 host bytes), so its entries are cleared
 * through that layout instead of as six u32 words at retail offsets.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Empties the task list sound_emitter_list, its sequence counter and the slot table, and
 * fills the two 8-byte masks sound_emitter_pans and sound_emitter_previous_pans with 0x40.
 */

/* positional_sfx_task_run's layout: retail 0x18 bytes, host 0x30. */

void *memset(void *destination, int value, u32 length);

void positional_sfx_list_reset(void) {
    (*(void * *)&sound_emitter_list) = 0;
    sfx_sequence_serial = 0;
    (*(PositionalSfxListResetManager *)&sfx_slot_table).entries[0].task = 0;
    (*(PositionalSfxListResetManager *)&sfx_slot_table).entries[0].state = 0;
    (*(PositionalSfxListResetManager *)&sfx_slot_table).entries[1].task = 0;
    (*(PositionalSfxListResetManager *)&sfx_slot_table).entries[1].state = 0;
    (*(PositionalSfxListResetManager *)&sfx_slot_table).entries[2].task = 0;
    (*(PositionalSfxListResetManager *)&sfx_slot_table).entries[2].state = 0;
    memset(&sound_emitter_pans, 0x40, sizeof(sound_emitter_pans));
    memset(&sound_emitter_previous_pans, 0x40, sizeof(sound_emitter_previous_pans));
}

/* --- 0x80169360: run one plain sound-effect task --- */

/*
 * Departure from the decomp: the task
 * header is the host SkiesTask (task.h), where the decomp's retail header (next +0x04,
 * size +0x10, index +0x14 as words) put the flags and state at host +0x28/+0x29 and
 * slot 0 at +0x38. The payload is SkiesSoundEmitter (sound_emitter.h). The slot table
 * sfx_slot_table has host layout (positional_sfx_task_run declares three {task pointer, u32 state}
 * entries, 0x30 host bytes), so its entries are cleared through that layout instead of
 * as six u32 words at retail offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009; Decision 0010.
 *
 * Starts the task's sound (sound_effect_play) and waits for it to end; state 0xFF stops
 * it and unlinks the task from sound_emitter_list's list. The first task of the list
 * clears the slot table; the last runs the slot manager (bound_sfx_slots_service) and clears it.
 */

/* positional_sfx_task_run's layout: retail 0x18 bytes, host 0x30. */

void plain_sfx_task_run(SkiesTask *task) {
    s32 clear_manager = 0;
    SkiesSoundEmitter *payload;

    if ((task->flags & 0x20) != 0) {
        task->state = 0xFF;
    }

    payload = SOUND_EMITTER(task);
    if (payload->previous_30 == 0) {
        sfx_slot_table.entries[0].task = 0;
        sfx_slot_table.entries[0].state = 0;
        sfx_slot_table.entries[1].task = 0;
        sfx_slot_table.entries[1].state = 0;
        sfx_slot_table.entries[2].task = 0;
        sfx_slot_table.entries[2].state = 0;
    }
    if (payload->next_34 == 0) {
        clear_manager = 1;
    }

    switch (task->state) {
    case 0:
    case 0xFE:
        payload->handle_00 = ((s32 (*)(s32, s32, s32))sound_effect_play)(-1, payload->kind_0c, payload->variant_0d);
        payload->sequence_04 = 0;
        task->state = 10;
        break;
    case 10:
        if (sound_handle_is_playing(payload->handle_00) == 0) {
            task->state = 0xFF;
        }
        break;
    case 0xFF:
        if (sound_handle_is_playing(payload->handle_00) == 1) {
            sound_request_stop_by_id(payload->handle_00);
        }
        if (SOUND_EMITTER(task)->previous_30 == 0) {
            sound_emitter_list = SOUND_EMITTER(task)->next_34;
        } else {
            SOUND_EMITTER(SOUND_EMITTER(task)->previous_30)->next_34 = SOUND_EMITTER(task)->next_34;
        }
        if (SOUND_EMITTER(task)->next_34 != 0) {
            SOUND_EMITTER(SOUND_EMITTER(task)->next_34)->previous_30 = SOUND_EMITTER(task)->previous_30;
        }
        task->flags |= 0x40;
        break;
    }

    if (clear_manager != 0) {
        bound_sfx_slots_service();
        sfx_slot_table.entries[0].task = 0;
        sfx_slot_table.entries[0].state = 0;
        sfx_slot_table.entries[1].task = 0;
        sfx_slot_table.entries[1].state = 0;
        sfx_slot_table.entries[2].task = 0;
        sfx_slot_table.entries[2].state = 0;
    }
}

/* --- 0x801694FC: start a plain sound effect --- */

/*
 * Departure from the decomp: the task header
 * is the host SkiesTask (task.h), where the decomp's retail header (next +0x04, size
 * +0x10, index +0x14 as words) put slot 0 at host +0x38 and the flags at +0x28. The
 * payload is SkiesSoundEmitter (sound_emitter.h), allocated at its host size instead of
 * 0x4C.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009; Decision 0010.
 *
 * Creates an plain_sfx_task_run task under task_layer1 with the effect's index and variant,
 * its +0x18 word and a point, and links it at the head of sound_emitter_list.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void plain_sfx_start(s32 value_08, int value_0c_wide, int value_0d_wide, s32 value_18,
                 f32 value_1c, f32 value_20, f32 value_24)
{ s8 value_0c = (s8)value_0c_wide; s8 value_0d = (s8)value_0d_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *task = task_create_after_parent(task_layer1, plain_sfx_task_run);

    task->slots[0] = arena_allocate_counted_flagged_list0(1, sizeof(SkiesSoundEmitter));
    SOUND_EMITTER(task)->handle_00 = 0;
    SOUND_EMITTER(task)->value_08 = value_08;
    SOUND_EMITTER(task)->kind_0c = value_0c;
    SOUND_EMITTER(task)->variant_0d = value_0d;
    SOUND_EMITTER(task)->packed_18 = value_18;
    SOUND_EMITTER(task)->pan_0e = -1;
    SOUND_EMITTER(task)->mode_10 = 0;
    SOUND_EMITTER(task)->x_1c = value_1c;
    SOUND_EMITTER(task)->y_20 = value_20;
    SOUND_EMITTER(task)->z_24 = value_24;
    SOUND_EMITTER(task)->owner_2c = 0;
    SOUND_EMITTER(task)->previous_30 = 0;
    SOUND_EMITTER(task)->next_34 = sound_emitter_list;
    if (sound_emitter_list != 0) {
        SOUND_EMITTER(sound_emitter_list)->previous_30 = task;
    }
    sound_emitter_list = task;
}

/* --- 0x80169608: fldSfilter: a mist strip along the screen's edge (the lower one fixed white, its alpha from its list) --- */

#define CONTROLLER(route) ((FldSfilterTaskController *)HOST((route)->controller_1C8))

#define CONFIG(route) ((FldSfilterTaskConfig *)HOST(CONTROLLER(route)->config_10))

#define BUFFER(route) ((FldSfilterTaskBuffer *)HOST((route)->buffer_25C))

#define ZONE(actor) ((FldSfilterTaskZone *)HOST((actor)->zone_1B8))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the task header is the host SkiesTask (task.h), whose slot 0 at host +0x28 is
 * where the decomp's declaration puts the payload. The payload (a 0x270-byte actor)
 * keeps its retail layout, so its field record (+0x1C8) and per-kind vertex buffer
 * (+0x25C) slots hold guest addresses (guest.h), read through HOST() and stored with
 * GUEST(); so do the record's parameter list (+0x10) and texture list (+0x20,
 * model_data.h), the texture list's entry word, the entry's cache record word (+0x08)
 * and the record's slot word (+0x0C), whose first word is the texture key (texture_cache_register_list,
 * render_texture_bind_by_key), and the player actor's (player_actor) collision slot (+0x1B8). The
 * decomp's 8-byte pointers moved every actor member after +0x1C8 by 4 host bytes. The
 * buffer (arena_allocate_counted_list0, 0x2D50 bytes, scalars only) and the collision node keep the
 * views the decomp declares.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0 marks the actor loaded, creates the script state (actor_script_state_create), registers the
 * record's textures and keeps the first texture's key, allocates the 0x1E2-vertex strip
 * and lays it out across the screen (horizontal or vertical), then moves to state 2.
 * State 1 fades the strip's alpha towards its target (per kind: 100/101 per-vertex
 * colours, 102 a whole-strip fade, else one or two halves); state 2 (also after 1)
 * picks targets from the collision areas ahead of and behind the player (kinds 0..3)
 * or the configured alpha, scrolls and waves the texture coordinates with the camera
 * turn, and draws the strip (primitive_textured_strip_2d). State 0xFF frees the buffer and textures and
 * the script state and ends the task. Afterwards each kind shows or hides the strip by
 * height range, collision area or script (actor_poll_sync_record) and locks it on script request.
 */

static inline s32 fld_sfilter_task_InHeightRange(FldSfilterTaskRoute *route)
{
    FldSfilterTaskConfig *config = CONFIG(route);

    if ((*(FldSfilterTaskCamera * *)&player_actor) == 0) {
        return 0;
    }
    if ((*(FldSfilterTaskCamera * *)&player_actor)->position_38.y > config->params.lower_50 &&
        (*(FldSfilterTaskCamera * *)&player_actor)->position_38.y < config->params.upper_3C) {
        return 1;
    }
    return 0;
}

static inline s32 fld_sfilter_task_InArea(FldSfilterTaskRoute *route, s32 area)
{
    FldSfilterTaskConfig *config = CONFIG(route);
    u16 flags;
    s32 id;

    if ((*(FldSfilterTaskCamera * *)&player_actor) == 0) {
        return 0;
    }
    if ((*(FldSfilterTaskCamera * *)&player_actor)->position_38.y < config->params.min_04 ||
        (*(FldSfilterTaskCamera * *)&player_actor)->position_38.y > config->params.max_00) {
        return 0;
    }
    flags = ZONE((*(FldSfilterTaskCamera * *)&player_actor))->area_24;
    id = (flags & 0x7F00) >> 8;
    if ((flags >> 8 & 0xFF) == 0) {
        return 0;
    }
    if (id == area) {
        return 1;
    }
    return 0;
}

/* The lower strip's colour (look_hooks.h): retail's white unless --day-night sets it. */
unsigned int skies_lower_mist_colour = 0xFFFFFF;

/* How bright both strips are, in 256ths (look_hooks.h): retail's 256 unless --weather sets it. */
unsigned int skies_mist_shade = 256;

/* Set while a screen-space quad of the scene draws (look_hooks.h). */
unsigned int skies_scene_overlay;

/* Port (--weather, --real-clouds). Draws a strip with its colours darkened by skies_mist_shade and `share` 256ths of its
 * alpha; the buffer keeps its own. */
static void draw_shaded_strip(const FldSfilterTaskBuffer *buffer, u32 share)
{
    static FldSfilterTaskVertex shaded[0x1E2];
    s32 i;

    memcpy(shaded, buffer->vertices, sizeof(shaded));
    for (i = 0; i < 0x1E2; i++) {
        const u32 color = shaded[i].color;

        shaded[i].color = ((color >> 24) * share >> 8) << 24 | (((color >> 16 & 0xFF) * skies_mist_shade >> 8) << 16) |
                          (((color >> 8 & 0xFF) * skies_mist_shade >> 8) << 8) |
                          ((color & 0xFF) * skies_mist_shade >> 8);
    }
    primitive_textured_strip_2d((void *)shaded, 0x1E2, 1);
}

/*
 * fld_sfilter_task: the "fldSfilter" route object, a mist strip along the screen's edge.
 *
 * Game: a 640-wide gradient strip of 0x1E2 vertices drawn in screen space along one edge,
 *   scrolled as the camera turns. On the world map two of them are the mist at the cloud
 *   layers: kind 100 near the +150 layer and kind 101 near the -150 layer (the others key
 *   on collision areas and were not seen).
 * In: the route task (actor in slot 0); its option list through actor +0x1C8, record +0x10
 *   (parameters from word 1: the target alpha, a u32, at +0x1C; the kind at +0x30; the
 *   height band at +0x40 to +0x4C); the player's height (player_actor +0x3C);
 *   upper_mist_colour; skies_lower_mist_colour.
 * Out: nothing.
 * Side effects: state 0 allocates the vertex buffer (actor +0x25C). In state 1, kinds 100
 *   and 101 set every vertex's alpha a third of the way toward the list's alpha, scaled by
 *   the player's height within the band (panel_value_fade_by_time), and its colour: kind 100 takes
 *   upper_mist_colour, the +150 cloud layer's blended colour (fld_cloud2_layer), and kind 101 is
 *   white in retail. The list's alpha is read every frame, so writing it fades the strip.
 *   Departure from retail (--day-night, the development notes, "Step 2
 *   results"): kind 101 takes skies_lower_mist_colour, white unless the feature sets it; and
 *   (--weather, docs/weather.md) every kind draws darkened by skies_mist_shade in a storm,
 *   as a kind 0 strip, the white of a cloud bank the ship is in, keeps its colours
 *   between fades. With the real clouds' walls (--real-clouds, docs/real-clouds.md) kinds 0 to 3, the
 *   painted cloud over the whole picture inside a wall's collision areas, keep their state but aren't drawn, or
 *   where the clouds have no banks (a handheld) are drawn at skies_wall_mist's share of their alpha.
 * Confirmed: in Dolphin (2026-11-15) retiring the kind-101 task removed the white band at
 *   the -150 limit at night ("Step 0 results"); in the port (2026-11-15) scaling the list's
 *   alpha with --day-night thinned the band at dusk and night ("Step 1 results"), and
 *   setting skies_lower_mist_colour coloured it ("Step 2 results"). The strip draws with
 *   skies_scene_overlay set (look_hooks.h; it changes nothing drawn): a trace of the port
 *   (2026-12-13, the Delphinus hovering at -141 by Yafutoma) put its 2D load first in the
 *   frame, which ran --valkyria's sketch pass before it (docs/valkyria.md, "When it runs").
 */
void fld_sfilter_task(FldSfilterTaskTask *task)
{
    FldSfilterTaskRoute *route = task->route_24;
    FldSfilterTaskParams *params;
    FldSfilterTaskBuffer *buffer;
    FldSfilterTaskZone zone;
    FldSfilterTaskContext context;
    Vec3f position;
    s32 i;
    FldSfilterTaskVertex *vertex;
    s32 delta;
    u32 color;
    u32 alpha;
    u32 current;
    u32 area;
    f32 v;

    buffer = BUFFER(route);
    params = &CONFIG(route)->params;
    if ((*(FldSfilterTaskCamera * *)&player_actor) == 0) {
        return;
    }

    switch (task->state_19) {
    case 0:
        route->loaded_1EC = 1;
        actor_script_state_create(task);
        texture_cache_register_list(HOST(CONTROLLER(route)->resource_20));
        route->texture_23C = ((u32 *)HOST(((FldSfilterTaskEntry *)HOST(((FldSfilterTaskModel *)HOST(
            ((FldSfilterTaskResource *)HOST(CONTROLLER(route)->resource_20))->model_00))->entry_08))->textures_0C))[0];
        route->buffer_25C = GUEST(arena_allocate_counted_list0(1, sizeof(FldSfilterTaskBuffer)));
        buffer = BUFFER(route);
        if (params->vertical_34 != 0) {
            for (i = 0, vertex = buffer->vertices; i < 0x1E2; i += 2, vertex += 2) {
                vertex[0].x = (f32)(i * 2);
                vertex[0].y = 0.0f;
                vertex[0].z = screen_depth_map_range(-0.00083333254f * (f32)params->type_30 + -2.34f);
                vertex[0].u = 0.0f;
                v = (1.0f / 241.0f) * (f32)i;
                vertex[0].v = v * params->width_18;
                vertex[0].color = 0;
                vertex[1].x = (f32)(i * 2);
                vertex[1].y = 480.0f;
                vertex[1].z = screen_depth_map_range(-0.00083333254f * (f32)params->type_30 + -2.34f);
                vertex[1].u = params->width_18;
                vertex[1].v = v * params->width_18;
                vertex[1].color = 0;
            }
        } else {
            for (i = 0, vertex = buffer->vertices; i < 0x1E2; i += 2, vertex += 2) {
                vertex[0].x = 0.0f;
                vertex[0].y = (f32)(i * 2);
                vertex[0].z = screen_depth_map_range(-0.00083333254f * (f32)params->type_30 + -2.34f);
                vertex[0].u = 0.0f;
                v = (1.0f / 241.0f) * (f32)i;
                vertex[0].v = v * params->width_18;
                vertex[0].color = 0;
                vertex[1].x = 640.0f;
                vertex[1].y = (f32)(i * 2);
                vertex[1].z = screen_depth_map_range(-0.00083333254f * (f32)params->type_30 + -2.34f);
                vertex[1].u = params->width_18;
                vertex[1].v = v * params->width_18;
                vertex[1].color = 0;
            }
        }
        route->angle_210 = (*(FldSfilterTaskCamera * *)&player_actor)->angle_48;
        buffer->hidden_2D48 = 1;
        task->depth_20 = -0.00083333254f * (f32)params->type_30 + -18.34f;
        task->state_19 = 2;
        buffer->state_2D30 = 2;
        break;

    case 1:
        switch (params->type_30) {
        case 100:
        case 101:
            color = skies_lower_mist_colour; /* skies: retail 0xFFFFFF (look_hooks.h) */
            if (params->type_30 == 100) {
                color = upper_mist_colour;
            }
            for (i = 0, vertex = buffer->vertices; i < 0x1E2; i++, vertex++) {
                alpha = ((u32 (*)(s32, u32, FldSfilterTaskParams *))panel_value_fade_by_time)(i / 4, params->alpha_1C, params);
                current = vertex->color >> 24;
                vertex->color =
                    color | (fn_8025A1A4((f32)current + ((f32)alpha - (f32)current) / 3.0f) << 24);
            }
            break;
        case 102:
            /* Read through route->buffer_25C: retail reuses the entry load (r5) here. */
            if (BUFFER(route)->frames_2D34 < 1) {
                BUFFER(route)->frames_2D34 = 1;
            }
            if (buffer->hidden_2D48 != 0) {
                buffer->alpha_2D38 = fn_8025A1A4((f32)buffer->alpha_2D38 +
                                                 -(f32)buffer->alpha_2D38 / (f32)buffer->frames_2D34);
            } else {
                buffer->alpha_2D38 = fn_8025A1A4((f32)buffer->alpha_2D38 +
                                                 ((f32)params->alpha_1C - (f32)buffer->alpha_2D38) /
                                                     (f32)buffer->frames_2D34);
            }
            buffer->frames_2D34--;
            if (buffer->frames_2D34 == 0) {
                buffer->state_2D30 = ++task->state_19;
            }
            for (i = 0; i < 0x1E2; i++) {
                buffer->vertices[i].color = (buffer->alpha_2D38 << 24) | 0xFFFFFF;
            }
            break;
        default:
            if (params->vertical_34 != 0) {
                if (buffer->frames_2D34 < 1) {
                    buffer->frames_2D34 = 1;
                }
                if (buffer->hidden_2D48 != 0) {
                    buffer->alpha_2D38 = fn_8025A1A4((f32)buffer->alpha_2D38 +
                                                     -(f32)buffer->alpha_2D38 / (f32)buffer->frames_2D34);
                } else {
                    buffer->alpha_2D38 = fn_8025A1A4((f32)buffer->alpha_2D38 +
                                                     ((f32)params->alpha_1C - (f32)buffer->alpha_2D38) /
                                                         (f32)buffer->frames_2D34);
                }
                buffer->frames_2D34--;
                if (buffer->frames_2D34 == 0) {
                    buffer->state_2D30 = ++task->state_19;
                }
                for (i = 0; i < 0x1E2; i++) {
                    buffer->vertices[i].color = (buffer->alpha_2D38 << 24) | 0xFFFFFF;
                }
            } else {
                if (buffer->frames_2D34 < 1) {
                    buffer->frames_2D34 = 1;
                }
                if (buffer->hidden_2D48 != 0) {
                    buffer->alpha_2D38 = fn_8025A1A4((f32)buffer->alpha_2D38 +
                                                     -(f32)buffer->alpha_2D38 / (f32)buffer->frames_2D34);
                    buffer->alpha_2D3C = fn_8025A1A4((f32)buffer->alpha_2D3C +
                                                     -(f32)buffer->alpha_2D3C / (f32)buffer->frames_2D34);
                } else {
                    buffer->alpha_2D38 = fn_8025A1A4((f32)buffer->alpha_2D38 +
                                                     ((f32)buffer->target_2D40 - (f32)buffer->alpha_2D38) /
                                                         (f32)buffer->frames_2D34);
                    buffer->alpha_2D3C = fn_8025A1A4((f32)buffer->alpha_2D3C +
                                                     ((f32)buffer->target_2D44 - (f32)buffer->alpha_2D3C) /
                                                         (f32)buffer->frames_2D34);
                }
                buffer->frames_2D34--;
                if (buffer->frames_2D34 == 0) {
                    buffer->state_2D30 = ++task->state_19;
                }
                for (i = 0; i < 0x1E2; i++) {
                    if (i & 1) {
                        buffer->vertices[i].color = (buffer->alpha_2D3C << 24) | 0xFFFFFF;
                    } else {
                        buffer->vertices[i].color = (buffer->alpha_2D38 << 24) | 0xFFFFFF;
                    }
                }
            }
            break;
        }
        /* fall through */

    case 2:
        delta = (*(FldSfilterTaskCamera * *)&player_actor)->angle_48 - route->angle_210;
        if (delta > 0) {
            while (delta >= 0x8000) {
                delta -= 0x10000;
            }
        } else {
            while (delta < -0x8000) {
                delta += 0x10000;
            }
        }
        if (buffer->locked_2D4C == 0 &&
            ((params->type_30 != 100 && params->type_30 != 101) ||
             (worldmap_camera_view != 0 && worldmap_camera_view != 4)) &&
            (task->state_19 != 2 || buffer->hidden_2D48 == 0)) {
            switch (params->type_30) {
            case 0:
            case 1:
            case 2:
            case 3:
                if (params->vertical_34 == 0) {
                    memcpy(&zone, ZONE((*(FldSfilterTaskCamera * *)&player_actor)), sizeof(zone));
                    memcpy(&position, &(*(FldSfilterTaskCamera * *)&player_actor)->position_38, sizeof(position));
                    position.x += 80.0f * angle_cosine_16bit((*(FldSfilterTaskCamera * *)&player_actor)->angle_48);
                    position.z -= 80.0f * angle_sine_16bit((*(FldSfilterTaskCamera * *)&player_actor)->angle_48);
                    ground_floor_position(&position, &zone);
                    area = ((u32)zone.area_24 & 0x7F00) >> 8;
                    if ((zone.area_24 >> 8 & 0xFF) != 0 && area < 4) {
                        if (buffer->target_2D40 == 0) {
                            buffer->frames_2D34 = 10;
                            task->state_19 = 1;
                            buffer->state_2D30 = 1;
                        }
                        buffer->target_2D40 = params->alpha_1C;
                    } else {
                        if (buffer->target_2D40 != 0) {
                            buffer->frames_2D34 = 10;
                            task->state_19 = 1;
                            buffer->state_2D30 = 1;
                        }
                        buffer->target_2D40 = 0;
                    }
                    memcpy(&zone, ZONE((*(FldSfilterTaskCamera * *)&player_actor)), sizeof(zone));
                    memcpy(&position, &(*(FldSfilterTaskCamera * *)&player_actor)->position_38, sizeof(position));
                    position.x -= 80.0f * angle_cosine_16bit((*(FldSfilterTaskCamera * *)&player_actor)->angle_48);
                    position.z += 80.0f * angle_sine_16bit((*(FldSfilterTaskCamera * *)&player_actor)->angle_48);
                    ground_floor_position(&position, &zone);
                    area = ((u32)zone.area_24 & 0x7F00) >> 8;
                    if ((zone.area_24 >> 8 & 0xFF) != 0 && area < 4) {
                        if (buffer->target_2D44 == 0) {
                            buffer->frames_2D34 = 10;
                            task->state_19 = 1;
                            buffer->state_2D30 = 1;
                        }
                        buffer->target_2D44 = params->alpha_1C;
                    } else {
                        if (buffer->target_2D44 != 0) {
                            buffer->frames_2D34 = 10;
                            task->state_19 = 1;
                            buffer->state_2D30 = 1;
                        }
                        buffer->target_2D44 = 0;
                    }
                }
                break;
            case 100:
            case 101:
            case 102:
                break;
            default:
                if (buffer->target_2D40 == 0) {
                    buffer->frames_2D34 = 10;
                    task->state_19 = 1;
                    buffer->state_2D30 = 1;
                }
                buffer->target_2D40 = params->alpha_1C;
                if (buffer->target_2D44 == 0) {
                    buffer->frames_2D34 = 10;
                    task->state_19 = 1;
                    buffer->state_2D30 = 1;
                }
                buffer->target_2D44 = params->alpha_1C;
                break;
            }

            render_set_clamped_wrap(0);
            render_set_mirrored_wrap(0);
            for (i = 0; i < 0x1E2; i += 2) {
                buffer->vertices[i].u = (1.0f - (482.0f - (f32)i) * params->taper_10 / 482.0f) *
                                  (params->amplitude_0C *
                                   angle_sine_16bit(route->phase_20C +
                                               params->wave_scale_08 * (s32)((65536.0f / 360.0f) * (f32)i))) +
                              route->scroll_u_24C;
                buffer->vertices[i + 1].u = params->width_18 + buffer->vertices[i].u;
                buffer->vertices[i + 1].v = buffer->vertices[i].v =
                    (1.0f / 241.0f) * (f32)i * params->width_18 + route->scroll_v_250;
            }
            route->phase_20C += params->phase_step_14;
            if (params->vertical_34 != 0) {
                route->scroll_u_24C += params->drift_28;
                route->scroll_v_250 += params->drift_2C - (f32)delta * params->sway_38;
            } else {
                route->scroll_u_24C += params->drift_28 - (f32)delta * params->sway_38;
                route->scroll_v_250 += params->drift_2C;
            }
            route->scroll_u_24C -= (f32)(s32)route->scroll_u_24C;
            route->scroll_v_250 -= (f32)(s32)route->scroll_v_250;

            draw_context_init_default(&context);
            if (params->blend_24 != 0) {
                context.mode = 8;
                context.operation = 10;
            }
            draw_context_push(&context);
            render_set_depth_test(0, 3, 0);
            render_texture_bind_by_key(route->texture_23C);
            skies_scene_overlay = 1; /* port: the strip is the scene's (look_hooks.h) */
            if (skies_cloud_walls_on == 1 && params->type_30 >= 0 && params->type_30 <= 3) {
                /* skies: the bank of real cloud the ship is in shows instead (look_hooks.h) */
            } else if (skies_cloud_walls_on == 2 && params->type_30 >= 0 && params->type_30 <= 3) {
                draw_shaded_strip(buffer, skies_wall_mist); /* skies: thinner (look_hooks.h) */
            } else if (skies_mist_shade < 256) {
                draw_shaded_strip(buffer, 256); /* skies: --weather (look_hooks.h) */
            } else {
                primitive_textured_strip_2d(buffer, 0x1E2, 1);
            }
            skies_scene_overlay = 0;
            render_set_depth_test(1, 3, 1);
            draw_context_pop(0);
            route->angle_210 = (*(FldSfilterTaskCamera * *)&player_actor)->angle_48;
        }
        break;

    case 0xFF:
        if (route->loaded_1EC != 0) {
            /* Retail passes the entry load of route->buffer_25C (mr r3, r5). */
            arena_free_list0(HOST(route->buffer_25C));
            if (CONTROLLER(route)->resource_20 != 0) {
                texture_cache_release_list(HOST(CONTROLLER(route)->resource_20), 0);
            }
            actor_script_state_free(route);
        }
        route_task_release(task);
        return;
    }

    switch (params->type_30) {
    case 100:
        if (fld_sfilter_task_InHeightRange(route)) {
            buffer->hidden_2D48 = 0;
            task->state_19 = 1;
            buffer->state_2D30 = 1;
        } else {
            task->state_19 = 2;
            buffer->state_2D30 = 2;
            buffer->hidden_2D48 = 1;
        }
        switch (actor_poll_sync_record(route)) {
        case 1:
            buffer->locked_2D4C = 0;
            break;
        case 2:
            buffer->locked_2D4C = 1;
            break;
        }
        break;
    case 101:
        if (fld_sfilter_task_InHeightRange(route)) {
            buffer->hidden_2D48 = 0;
            task->state_19 = 1;
            buffer->state_2D30 = 1;
        } else {
            task->state_19 = 2;
            buffer->state_2D30 = 2;
            buffer->hidden_2D48 = 1;
        }
        switch (actor_poll_sync_record(route)) {
        case 1:
            buffer->locked_2D4C = 0;
            break;
        case 2:
            buffer->locked_2D4C = 1;
            break;
        }
        break;
    case 102:
        switch (actor_poll_sync_record(route)) {
        case 1:
            buffer->hidden_2D48 = 0;
            buffer->frames_2D34 = params->frames_20;
            task->state_19 = 1;
            buffer->state_2D30 = 1;
            break;
        case 2:
            buffer->hidden_2D48 = 1;
            buffer->frames_2D34 = params->frames_20;
            task->state_19 = 1;
            buffer->state_2D30 = 1;
            break;
        }
        break;
    default:
        if (fld_sfilter_task_InArea(route, params->type_30)) {
            if (buffer->hidden_2D48 != 0) {
                buffer->hidden_2D48 = 0;
                buffer->frames_2D34 = params->frames_20;
                task->state_19 = 1;
                buffer->state_2D30 = 1;
            }
        } else if (buffer->hidden_2D48 == 0) {
            buffer->hidden_2D48 = 1;
            buffer->frames_2D34 = params->frames_20;
            task->state_19 = 1;
            buffer->state_2D30 = 1;
        }
        switch (actor_poll_sync_record(route)) {
        case 1:
            buffer->locked_2D4C = 0;
            break;
        case 2:
            buffer->locked_2D4C = 1;
            break;
        }
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8016A914: scale a value by where the time is in a window --- */

/*
 * panel_value_fade_by_time: scale a value by where the time is in a window.
 *
 * Game: 0 outside the outer range, ramps up and down across the two fade ranges, unchanged in
 *   between.
 * In: target value.
 * Out: the scaled value.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 panel_value_fade_by_time(s32 value, u32 target, PanelValueFadeByTimeRange *range) {
    f32 current;

    if ((*(FieldActor * *)&player_actor) == 0) {
        return 0;
    }

    current = 60.0f +
              ((*(FieldActor * *)&player_actor)->position.y - (f32)value);
    if (current < range->field_4c) {
        return 0;
    }
    if (current > range->field_40) {
        return 0;
    }
    if (current < range->field_48) {
        return ((s32 (*)(f32))fn_8025A1A4)(
            (current - range->field_4c) /
            (range->field_48 - range->field_4c) *
            (f32)target);
    }
    if (current > range->field_44) {
        return ((s32 (*)(f32))fn_8025A1A4)(
            (current - range->field_40) /
            (range->field_44 - range->field_40) *
            (f32)target);
    }
    return target;
}

/* --- 0x8016AA0C: advance a two-axis interpolation --- */

/*
 * interpolation_step_two_axis: advance a two-axis interpolation.
 *
 * Game: adds the two steps while steps remain; then copies the targets and reports 1.
 * In: the record.
 * Out: 1 when settled.
 * Side effects: writes it.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 interpolation_step_two_axis(InterpolationStepTwoAxisInterpolation *interpolation) {
    if (interpolation->remainingSteps <= 0) {
        interpolation->currentX = interpolation->targetX;
        interpolation->currentY = interpolation->targetY;
        return 1;
    }

    interpolation->currentX += interpolation->stepX;
    interpolation->currentY += interpolation->stepY;
    interpolation->remainingSteps--;
    return 0;
}

/* --- 0x8016AA64: set a new interpolation target reached in six equal steps --- */

/* Set a new interpolation target reached in six equal steps. */
void interpolation_target_set_six(InterpolationStepTwoAxisInterpolation *state, f32 targetX, f32 targetY)
{
    f32 dx;
    f32 dy;

    state->targetX = targetX;
    state->targetY = targetY;
    dx = targetX - state->currentX;
    dy = targetY - state->currentY;
    dx /= 6.0f;
    dy /= 6.0f;
    state->stepX = dx;
    state->stepY = dy;
    state->remainingSteps = 6;
}
