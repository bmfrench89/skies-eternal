/*
 * fish: fish schools and shoals.
 */

#include "guest.h"
#include "task.h"
#include "vec3f.h"
#include "field_actor.h"

typedef signed char s8;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;
typedef double f64;
typedef signed short s16;
typedef unsigned short u16;

typedef struct Vec3i {
    s32 x;
    s32 y;
    s32 z;
} Vec3i;

typedef struct Task Task;
typedef struct ChildPayload {
    Task *owner_00;
    void *render_object_04;
    void *resource_08;
    void *model_0C;
    void *animation_10;
    Vec3f *position_14;
    Vec3f offset_18;
    Vec3f motion_24;
    f32 motion_bound_30;
    s32 *rotation_source_34;
    s32 rotation_38[3];
    Vec3f scale_44;
    f32 progress_50;
    f32 progress_step_54;
    f32 proximity_58;
    f32 random_amplitude_5C;
    u32 completion_handle_60;
    s32 field_64;
    s32 countdown_68;
    s32 trigger_frame_6C;
    s32 field_70;
    s32 motion_mode_74;
    s32 record_id_78;
    s32 outcome_7C;
    s32 *time_offset_80;
    s32 *signal_84;
} ChildPayload;

typedef struct Task Task;
typedef struct Task {
    void *callback_00;
    Task *parent_08;
    void *link_10;
    u8 flags_18;
    u8 state_19;
    u8 mode_1A;
    u8 child_count_1B;
    u32 field_1C;
    f32 field_20;
    u32 unused_24;
    ChildPayload *payload_24;
    void *slots_30[5];
    Task *next_58;
    s32 size_60;
    s32 index_64;
    u8 reserved_68[0x18];
} Task;

typedef struct PointerList {
    s32 count_00;
    GuestPtr item_04;
    GuestPtr item_08;
    GuestPtr item_0C;
    GuestPtr item_10;
} PointerList;

typedef struct FishOptions {
    u32 option_count_00;
    s32 child_count_04;
    s32 proximity_08;
    s32 normal_motion_mode_0C;
    s32 normal_field_64_10;
    s32 motion_bound_14;
    s32 random_y_extent_18;
    s32 random_xz_extent_1C;
    s32 special_field_70_20;
    s32 special_enabled_24;
    s32 special_trigger_frame_28;
    s32 acceleration_randomizer_2C;
    s32 normal_record_id_30;
    s32 special_record_id_34;
} FishOptions;

typedef struct CompletionFinal {
    u32 handle_00;
} CompletionFinal;

typedef struct CompletionHolder {
    u8 pad_00[0x0C];
    GuestPtr final_0C;
} CompletionHolder;

typedef struct CompletionBranches {
    u8 pad_00[0x08];
    GuestPtr normal_08;
    u8 pad_0C[0x08];
    GuestPtr special_14;
} CompletionBranches;

typedef struct CompletionResources {
    GuestPtr branches_00;
} CompletionResources;

typedef struct Controller {
    u8 pad_00[0x10];
    GuestPtr options_10;
    GuestPtr resource_list_14;
    u8 pad_18[0x04];
    GuestPtr animation_list_1C;
    GuestPtr completion_20;
} Controller;

typedef struct Gate {
    s32 value_00;
} Gate;

typedef struct ParentPayload {
    u8 pad_000[0x38];
    Vec3f position_038;
    s32 rotation_044[3];
    u8 pad_050[0x94];
    GuestPtr render_source_0E4;
    u8 pad_0E8[0x04];
    GuestPtr selected_animation_0EC;
    u8 pad_0F0[0x10];
    GuestPtr resource_100;
    Vec3f saved_position_104;
    u8 pad_110[0x5A];
    u8 map_x_16A;
    u8 map_z_16B;
    u8 pad_16C[0x5C];
    GuestPtr controller_1C8;
    u8 pad_1CC[0x20];
    s8 resources_active_1EC;
    u8 pad_1ED[0x1F];
    s32 time_offset_20C;
    s32 child_signal_210;
    u8 pad_214[0x38];
    f32 velocity_x_24C;
    f32 velocity_z_250;
    f32 acceleration_x_254;
    f32 acceleration_z_258;
    u8 pad_25C[0x04];
    GuestPtr gate_260;
} ParentPayload;

typedef struct SystemState {
    u8 pad_00[0x88];
    u32 flags_88;
} SystemState;

typedef struct ParentPayload9E40 {
    u8 pad_000[0x08];
    s32 field_008;
    f32 field_00C;
    f32 field_010;
    u8 pad_014[0x18];
    s32 field_02C;
    u8 pad_030[0x08];
    Vec3f position_038;
    s32 rotation_044[3];
    u8 pad_050[0x94];
    GuestPtr render_source_0E4;
    u8 pad_0E8[0x04];
    GuestPtr selected_animation_0EC;
    u8 pad_0F0[0x10];
    GuestPtr resource_100;
    Vec3f saved_position_104;
    u8 pad_110[0x5A];
    u8 map_x_16A;
    u8 map_z_16B;
    u8 pad_16C[0x5C];
    GuestPtr controller_1C8;
    u8 pad_1CC[0x20];
    s8 resources_active_1EC;
    u8 pad_1ED[0x1F];
    s32 time_offset_20C;
    u8 pad_210[0x50];
    GuestPtr gate_260;
} ParentPayload9E40;

typedef union SkyFishSingleTaskVec3 {
    struct {
        f32 x;
        f32 y;
        f32 z;
    } value;
    f32 component[3];
} SkyFishSingleTaskVec3;

typedef struct RenderContext {
    u32 words_00[3];
    f32 time_0c;
    u32 words_10[6];
} RenderContext;

typedef struct RouteObject {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 pad_19[0x1F];
    SkyFishSingleTaskVec3 position_38;
} RouteObject;

typedef struct Model {
    u8 pad_00[4];
    u32 frame_count_04;
} Model;

typedef struct Payload {
    RouteObject *owner_00;
    void *render_object_04;
    void *resource_08;
    Model *model_0c;
    void *animation_10;
    SkyFishSingleTaskVec3 *position_14;
    SkyFishSingleTaskVec3 offset_18;
    SkyFishSingleTaskVec3 motion_24;
    f32 motion_bound_30;
    s32 *rotation_source_34;
    s32 rotation_38[3];
    SkyFishSingleTaskVec3 scale_44;
    f32 progress_50;
    f32 progress_step_54;
    f32 proximity_58;
    f32 random_amplitude_5c;
    u32 completion_handle_60;
    s32 field_64;
    s32 countdown_68;
    s32 trigger_frame_6c;
    s32 pad_70;
    s32 motion_mode_74;
    s32 record_id_78;
    s32 outcome_7c;
    s32 *time_offset_80;
    s32 *signal_84;
} Payload;

typedef struct SkyFishSingleTaskTask SkyFishSingleTaskTask;
typedef struct SkyFishSingleTaskTask {
    void *callback_00;
    SkyFishSingleTaskTask *parent_08;
    void *link_10;
    u8 flags_18;
    u8 state_19;
    u8 mode_1A;
    u8 child_count_1B;
    u32 field_1C;
    f32 field_20;
    u32 unused_24;
    Payload *payload_24;
    void *slots_30[5];
    SkyFishSingleTaskTask *next_58;
    s32 size_60;
    s32 index_64;
    u8 reserved_68[0x18];
} SkyFishSingleTaskTask;

typedef struct SkyFishSingleTaskGlobalState {
    u8 pad_00[0x38];
    SkyFishSingleTaskVec3 position_38;
} SkyFishSingleTaskGlobalState;

typedef struct NumberPopupDrawContext {
    u32 header_00[7];
    u32 mode_1C;
    u32 operation_20;
    u32 other_24;
} NumberPopupDrawContext;

_Static_assert(sizeof(Task) == SKIES_TASK_HEADER, "the host task header is 0x80 bytes (task.h)");
_Static_assert(__builtin_offsetof(Task, parent_08) == __builtin_offsetof(SkiesTask, parent), "task parent (task.h)");
_Static_assert(__builtin_offsetof(Task, flags_18) == __builtin_offsetof(SkiesTask, flags), "task flags (task.h)");
_Static_assert(__builtin_offsetof(Task, field_20) == __builtin_offsetof(SkiesTask, priority), "task priority (task.h)");
_Static_assert(__builtin_offsetof(Task, slots_30) == __builtin_offsetof(SkiesTask, slots) + 8, "task slots (task.h)");
_Static_assert(__builtin_offsetof(Task, next_58) == __builtin_offsetof(SkiesTask, next), "task next (task.h)");
_Static_assert(__builtin_offsetof(Task, payload_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(sizeof(ChildPayload) <= 2 * 0x88, "the fish payload's host view fits the creator's room (task.h)");
_Static_assert(__builtin_offsetof(CompletionBranches, special_14) == 0x14, "texture entry 1's resource is +0x14");
_Static_assert(__builtin_offsetof(Controller, completion_20) == 0x20, "record texture list is retail +0x20");
_Static_assert(__builtin_offsetof(ParentPayload, render_source_0E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(ParentPayload, selected_animation_0EC) == 0x0EC, "actor resource slot is retail +0xEC");
_Static_assert(__builtin_offsetof(ParentPayload, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(ParentPayload, controller_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ParentPayload, time_offset_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(ParentPayload, gate_260) == 0x260, "actor +0x260 slot is retail +0x260");
_Static_assert(sizeof(ParentPayload) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ParentPayload9E40, field_02C) == 0x02C, "actor +0x2C keeps its retail offset");
_Static_assert(__builtin_offsetof(ParentPayload9E40, render_source_0E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(ParentPayload9E40, selected_animation_0EC) == 0x0EC, "actor resource slot is retail +0xEC");
_Static_assert(__builtin_offsetof(ParentPayload9E40, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(ParentPayload9E40, controller_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ParentPayload9E40, time_offset_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(ParentPayload9E40, gate_260) == 0x260, "actor +0x260 slot is retail +0x260");
_Static_assert(sizeof(ParentPayload9E40) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(SkyFishSingleTaskTask) == SKIES_TASK_HEADER, "the host task header is 0x80 bytes (task.h)");
_Static_assert(__builtin_offsetof(SkyFishSingleTaskTask, parent_08) == __builtin_offsetof(SkiesTask, parent), "task parent (task.h)");
_Static_assert(__builtin_offsetof(SkyFishSingleTaskTask, flags_18) == __builtin_offsetof(SkiesTask, flags), "task flags (task.h)");
_Static_assert(__builtin_offsetof(SkyFishSingleTaskTask, field_20) == __builtin_offsetof(SkiesTask, priority), "task priority (task.h)");
_Static_assert(__builtin_offsetof(SkyFishSingleTaskTask, slots_30) == __builtin_offsetof(SkiesTask, slots) + 8, "task slots (task.h)");
_Static_assert(__builtin_offsetof(SkyFishSingleTaskTask, next_58) == __builtin_offsetof(SkiesTask, next), "task next (task.h)");
_Static_assert(__builtin_offsetof(SkyFishSingleTaskTask, payload_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(RouteObject, flags_18) == __builtin_offsetof(SkiesTask, flags), "task flags (task.h)");
_Static_assert(sizeof(Payload) <= 2 * 0x88, "the fish payload's host view fits the creator's room (task.h)");

extern const f32 map_glyph_texture_u[];
extern const f32 map_glyph_texture_v[];
extern const char sky_fish_school_message1[];
extern const char sky_fish_school_message2[];
extern RenderContext field_draw_context_template;
extern u8 field_script_state[];
extern SystemState event_flag_bits;
extern f32 fog_near;
extern f32 fog_far;
extern Task *world_ambience_task;
extern u32 sky_fish_drawn_count;
extern s32 sky_fish_catch_busy;
extern s32 player_ship_placed;
extern FieldActor *player_actor;
extern f32 view_near;

extern f64 __fabs(f64 value);
extern void vector_set_length(SkyFishSingleTaskVec3 *direction, f32 scale);
extern s32 decimal_digit_count(s32 value);
extern s32 decimal_digit_at(s32 value, s32 digits);
extern void textured_rect_draw_2d(void *resource, u32 color, f32 x, f32 y, f32 depth, f32 width, f32 height, f32 u, f32 v, f32 du, f32 dv);
extern void grid_cell_centre(const Vec3f *input, Vec3f *output);
extern void world_cell_centre_position(const Vec3i *input, Vec3f *output);
extern void grid_cell_steps(const Vec3f *input, Vec3i *output);
extern void fish_point_popup_register(u32 handle);
extern void *field_record_model_textures(void **output, void *controller, s32 index);
extern void route_task_release(Task *task);
extern u32 item_sell_price(s32 value);
extern void *model_chunk_skip_known_header(void *resource);
extern void clip_planes_pop(void);
extern void clip_planes_push(void);
extern void draw_context_pop(s32 index);
extern s32 draw_context_push(const RenderContext *context);
extern void draw_context_init_default(RenderContext *context);
extern void debug_print_compiled_out(const char *format, ...);
extern void arena_free_list0(void *allocation);
extern void *arena_allocate_list0(s32 size);
extern void inventory_add_item(s16 value);
extern s32 inventory_owned_count(s32 value);
extern void sound_effect_play(s32 first, s32 second, s32 third);
extern Task *task_create_payload_after_parent(Task *parent, void *callback, s32 payload_size);
extern void texture_cache_release_list(void *resource, s32 mode);
extern void texture_cache_register_list(void *resource);
extern s32 game_rand(void);
extern f64 fn_802629B0(double y, double x);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern void render_matrix_rotate_zyx(s32 index, s32 x, s32 y, s32 z);
extern void render_matrix_scale(s32 index, f32 x, f32 y, f32 z);
extern void render_matrix_translate(s32 index, f32 x, f32 y, f32 z);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void motion_draw_tree_set2(void *object, void *model, f32 progress);
extern void motion_draw_tree_with_shape(void *object, void *model, void *animation, f32 progress);
extern void render_texture_select_list(void *resource);
extern void view_set_near_far(f32 first, f32 second);
extern void block_copy_words(void *destination, const void *source, s32 word_count);
extern void *memcpy(void *destination, const void *source, u32 size);

void sky_fish_school_task(Task *task);
void sky_fish_shoal_task(Task *task);
void sky_fish_single_task(SkyFishSingleTaskTask *task);
void number_popup_draw(void *resource, u32 alpha, s32 value, u32 shadow_alpha, f32 y, f32 scale, f32 step);

/* --- 0x800C926C: sky fish school --- */

#define CONTROLLER(payload) ((Controller *)HOST((payload)->controller_1C8))

#define ANIMATIONS(payload) ((PointerList *)HOST(CONTROLLER(payload)->animation_list_1C))

#define COMPLETION_HANDLE(payload, branch)                                                       \
    ((CompletionFinal *)HOST(((CompletionHolder *)HOST(((CompletionBranches *)HOST(              \
          ((CompletionResources *)HOST(CONTROLLER(payload)->completion_20))->branches_00))       \
                                                        ->branch))                               \
                                 ->final_0C))                                                    \
        ->handle_00

#define MINIMUM(first, second) \
    ((first) < (second) ? (first) : (second))

#define ABSOLUTE_VALUE(value) ((value) < 0.0f ? -(value) : (value))

#define ABSOLUTE_VALUE_FROM(value, zero) \
    ((value) < (zero) ? -(value) : (value))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the task header is the host SkiesTask (task.h), so
 * the decomp's full retail header is redeclared at the host offsets and the children's
 * payloads start at SKIES_TASK_PAYLOAD (host +0x80), not +0x40. The school (a 0x270-byte
 * actor payload) keeps its retail layout, so its model (+0xE4), animation (+0xEC),
 * texture list (+0x100), field record (+0x1C8) and gate (+0x260, the map-cell payload's
 * +0x1C word) slots hold guest addresses (guest.h), read through HOST(); its +0xEC
 * takes a chunk-list entry's guest address as it is. The record (model_data.h) keeps
 * its parameter list (+0x10), chunk list (+0x1C, {count, items}) and texture list (+0x20)
 * as guest addresses, and the texture list's entries, their resources and the cache
 * records (texture_cache_register_list) too; the cache record's first word, the fish-point texture key
 * fish_point_popup_register takes, is a u32. The fish payload (0x88 retail, sky_fish_single_task) keeps the
 * host view the decomp declares, with that key as a u32; it holds host pointers.
 * The SDK's atan2 is declared with the double parameters the bridge defines
 * (decision 0013).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Each frame finds the player's cell; a closed gate ends the school. State 0 registers
 * the textures, moves the school into the cell's frame and picks chunk 1 as its
 * animation (warns when the parameter list is short). State 1 spawns the fish under
 * world_ambience_task (task_create_payload_after_parent, sky_fish_single_task, 0x88): an optional special fish with model 1
 * and the special key, then the normal fish at random, separated offsets, sharing the
 * school's model, textures and animation. State 2 keeps the school at its place
 * relative to the player's cell, counts its visibility timer (+0x20C) and wanders by
 * random accelerations within the bound, turning to its heading. State 0xFF releases
 * the textures and ends the task (route_task_release).
 */

/* The record (model_data.h) and its lists, through the actor's +0x1C8 guest address. */
/* The texture list's entry `branch` (+0x08 / +0x14), its cache record (+0x0C) and key. */

static inline f32 absolute_float(f32 value)
{
    if (value < 0.0f) {
        value = -value;
    }
    return value;
}

static inline void update_heading(ParentPayload *payload)
{
    s32 angle;
    s32 stopped = 0;

    if (payload->acceleration_x_254 == 0.0f &&
        payload->acceleration_z_258 == 0.0f) {
        stopped = 1;
    }
    if (stopped != 0) {
        angle = 0;
    } else {
        angle = (s32)(10430.378f *
                      (f32)fn_802629B0(payload->acceleration_z_258,
                                      payload->acceleration_x_254));
    }
    payload->rotation_044[1] = 0x4000 - angle;
}

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
/*
 * sky_fish_school_task: a school of sky fish on the world map; spawns its fish.
 *
 * Game: the schools of sky fish that swim near some islands; the first one south of Pirate
 *   Isle comes into view about 300 units from the near-Pirate Isle save.
 * In: task (the school's actor payload and map-cell gate); the player's grid cell.
 * Out: nothing.
 * Side effects: registers the school's textures, spawns its fish (sky_fish_single_task tasks, 0x88
 *   bytes) under world_ambience_task, and gives each fish the model's fourth animation when the
 *   model has four or more, else the selected one (+0xEC): that decides whether a fish draws
 *   through a vertex stream (motion_draw_tree_with_shape) or plainly.
 * Confirmed: seen in the port and Dolphin; the streamed fish of the school south of Pirate
 *   Isle crashed the port until PR #88 (PR #88, #89; docs/game/world-map.md, "Sky fish").
 */
void sky_fish_school_task(Task *task)
{
    FishOptions *options;
    Vec3f *temporary_slot;
    ParentPayload *payload = (ParentPayload *)task->payload_24;
    Vec3i coords;
    Vec3f map_point;

    options = (FishOptions *)HOST(CONTROLLER(payload)->options_10);

    coords.x = payload->map_x_16A;
    coords.y = 0;
    coords.z = payload->map_z_16B;
    world_cell_centre_position(&coords, &map_point);

    if (player_actor != 0) {
        grid_cell_steps(&player_actor->position, &coords);
    } else {
        return;
    }

    if (((Gate *)HOST(payload->gate_260))->value_00 != 0) {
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
        payload->resources_active_1EC = 1;
        if (payload->resource_100 != 0) {
            texture_cache_register_list(HOST(payload->resource_100));
            if (CONTROLLER(payload)->completion_20 != 0) {
                texture_cache_register_list(HOST(CONTROLLER(payload)->completion_20));
            }
        }
        payload->position_038.x -= map_point.x;
        payload->position_038.z -= map_point.z;
        payload->saved_position_104.x = payload->position_038.x;
        payload->saved_position_104.y = payload->position_038.y;
        payload->saved_position_104.z = payload->position_038.z;
        payload->selected_animation_0EC =
            ANIMATIONS(payload)->count_00 > 1
                ? ANIMATIONS(payload)->item_08
                : 0;
        sky_fish_catch_busy = 0;
        if (((FishOptions *)HOST(CONTROLLER(payload)->options_10))->option_count_00 < 13) {
            debug_print_compiled_out(sky_fish_school_message1);
        }
        payload->time_offset_20C = -30;
        task->state_19 = 1;
        break;
    }

    case 1: {
        s32 child_index;
        Vec3f *temporary;
        s32 attempt;
        s32 first_normal_child;

        if (world_ambience_task == 0) {
            break;
        }

        temporary = (Vec3f *)arena_allocate_list0(options->child_count_04 * 12);

        if (options->special_enabled_24 > 0) {
            Task *child_task;

            first_normal_child = 1;
            child_task = task_create_payload_after_parent(
                world_ambience_task, (void *)sky_fish_single_task, 0x88);
            if (child_task != 0) {
                f32 offset;

                child_task->payload_24 = (ChildPayload *)SKIES_TASK_PAYLOAD(child_task);
                child_task->payload_24->owner_00 = task;
                child_task->payload_24->position_14 = &payload->position_038;
                child_task->payload_24->rotation_source_34 = payload->rotation_044;
                child_task->payload_24->progress_step_54 = 1.0f;
                offset = 0.5f * (f32)options->random_xz_extent_1C;
                child_task->payload_24->offset_18.x = offset;
                temporary[0].x = offset;
                offset = 0.5f * (f32)options->random_y_extent_18;
                child_task->payload_24->offset_18.y = offset;
                temporary[0].y = offset;
                offset = 0.5f * (f32)options->random_xz_extent_1C;
                child_task->payload_24->offset_18.z = offset;
                temporary[0].z = offset;
                child_task->payload_24->scale_44.x = 1.0f;
                child_task->payload_24->scale_44.y = 1.0f;
                child_task->payload_24->scale_44.z = 1.0f;
                child_task->payload_24->render_object_04 = model_chunk_skip_known_header(
                    field_record_model_textures(
                        &child_task->payload_24->resource_08,
                        CONTROLLER(payload),
                        1));
                if (child_task->payload_24->render_object_04 == 0) {
                    debug_print_compiled_out(sky_fish_school_message2);
                }
                child_task->payload_24->resource_08 = HOST(payload->resource_100);
                child_task->payload_24->model_0C =
                    ANIMATIONS(payload)->count_00 > 2
                        ? HOST(ANIMATIONS(payload)->item_0C)
                        : 0;
                child_task->payload_24->animation_10 =
                    ANIMATIONS(payload)->count_00 > 3
                        ? HOST(ANIMATIONS(payload)->item_10)
                        : 0;
                child_task->payload_24->motion_bound_30 =
                    (f32)options->motion_bound_14;
                child_task->payload_24->completion_handle_60 =
                    COMPLETION_HANDLE(payload, special_14);
                child_task->payload_24->proximity_58 =
                    (f32)options->proximity_08;
                child_task->payload_24->field_64 = options->special_enabled_24;
                child_task->payload_24->field_70 = options->special_field_70_20;
                child_task->payload_24->time_offset_80 = &payload->time_offset_20C;
                child_task->payload_24->motion_mode_74 = 1;
                child_task->payload_24->signal_84 = &payload->child_signal_210;
                child_task->payload_24->trigger_frame_6C =
                    options->special_trigger_frame_28;
                child_task->payload_24->record_id_78 =
                    options->special_record_id_34;
            }
        } else {
            first_normal_child = 0;
        }

        temporary_slot = &temporary[first_normal_child];
        for (child_index = first_normal_child;
             child_index < options->child_count_04;
             ++temporary_slot, ++child_index) {
            Task *child_task = task_create_payload_after_parent(
                world_ambience_task, (void *)sky_fish_single_task, 0x88);

            if (child_task != 0) {
                f32 minimum_separation;
                f32 zero;

                child_task->payload_24 = (ChildPayload *)SKIES_TASK_PAYLOAD(child_task);
                child_task->payload_24->owner_00 = task;
                child_task->payload_24->position_14 = &payload->position_038;
                child_task->payload_24->rotation_source_34 = payload->rotation_044;
                child_task->payload_24->progress_step_54 = 1.0f;
                zero = 0.0f;
                minimum_separation = 2.0f;

                for (attempt = 0; attempt < 3; ++attempt) {
                    f32 offset;
                    s32 previous;
                    s32 valid;
                    Vec3f *same;

                    offset =
                        3.0517578e-5f * (f32)game_rand() *
                        (f32)options->random_xz_extent_1C;
                    child_task->payload_24->offset_18.x = offset;
                    temporary_slot->x = offset;
                    offset =
                        3.0517578e-5f * (f32)game_rand() *
                        (f32)options->random_y_extent_18;
                    child_task->payload_24->offset_18.y = offset;
                    temporary_slot->y = offset;
                    offset =
                        3.0517578e-5f * (f32)game_rand() *
                        (f32)options->random_xz_extent_1C;
                    valid = 1;
                    child_task->payload_24->offset_18.z = offset;
                    temporary_slot->z = offset;

                    same = temporary_slot;
                    for (previous = 0; previous < child_index; ++previous) {
                        f32 x_distance =
                            ABSOLUTE_VALUE_FROM(
                                same->x - child_task->payload_24->offset_18.x,
                                zero);
                        f32 y_distance =
                            ABSOLUTE_VALUE_FROM(
                                same->y - child_task->payload_24->offset_18.y,
                                zero);
                        f32 z_distance =
                            ABSOLUTE_VALUE_FROM(
                                same->z - child_task->payload_24->offset_18.z,
                                zero);
                        f32 nearest = MINIMUM(
                            MINIMUM(x_distance, y_distance), z_distance);

                        if (nearest < minimum_separation) {
                            valid = 0;
                            break;
                        }
                    }
                    if (valid != 0) {
                        break;
                    }
                }

                child_task->payload_24->scale_44.x = 1.0f;
                child_task->payload_24->scale_44.y = 1.0f;
                child_task->payload_24->scale_44.z = 1.0f;
                child_task->payload_24->render_object_04 =
                    model_chunk_skip_known_header(HOST(payload->render_source_0E4));
                child_task->payload_24->resource_08 = HOST(payload->resource_100);
                child_task->payload_24->model_0C =
                    ANIMATIONS(payload)->count_00 > 0
                        ? HOST(ANIMATIONS(payload)->item_04)
                        : 0;
                child_task->payload_24->animation_10 =
                    HOST(payload->selected_animation_0EC);
                child_task->payload_24->motion_bound_30 =
                    (f32)options->motion_bound_14;
                child_task->payload_24->completion_handle_60 =
                    COMPLETION_HANDLE(payload, normal_08);
                child_task->payload_24->proximity_58 =
                    (f32)options->proximity_08;
                child_task->payload_24->field_64 = options->normal_field_64_10;
                child_task->payload_24->field_70 = options->normal_motion_mode_0C;
                child_task->payload_24->time_offset_80 = &payload->time_offset_20C;
                child_task->payload_24->motion_mode_74 = 1;
                if (first_normal_child != 0) {
                    child_task->payload_24->signal_84 = &payload->child_signal_210;
                    child_task->payload_24->trigger_frame_6C =
                        options->special_trigger_frame_28;
                }
                child_task->payload_24->record_id_78 = options->normal_record_id_30;
            }
        }

        arena_free_list0(temporary);
        task->state_19++;
    }

    case 2: {
        grid_cell_centre(&player_actor->position, &map_point);
        payload->position_038.x =
            payload->saved_position_104.x + map_point.x -
            2400.0f * (f32)coords.x;
        payload->position_038.y = payload->saved_position_104.y;
        payload->position_038.z =
            payload->saved_position_104.z + map_point.z -
            2400.0f * (f32)coords.z;

        {
            f32 distance_x;
            f32 distance_z;
            f32 wrapped;

            distance_x = absolute_float(
                player_actor->position.x - payload->position_038.x);
            distance_z = absolute_float(
                player_actor->position.z - payload->position_038.z);
            wrapped = 16800.0f - distance_x;
            distance_x = distance_x < wrapped ? distance_x : wrapped;
            wrapped = 14400.0f - distance_z;
            distance_z = distance_z < wrapped ? distance_z : wrapped;

            if (distance_x > 400.0f || distance_z > 400.0f) {
                if (payload->time_offset_20C > -30) {
                    payload->time_offset_20C--;
                }
            } else if (payload->time_offset_20C < 0) {
                payload->time_offset_20C++;
            }
        }

        if ((event_flag_bits.flags_88 & 0x8000) != 0) {
            payload->position_038.x += payload->velocity_x_24C;
            payload->position_038.z += payload->velocity_z_250;
            break;
        }

        {
            f32 magnitude;

            if (payload->acceleration_x_254 < 0.0f) {
                magnitude = -payload->acceleration_x_254;
            } else {
                magnitude = payload->acceleration_x_254;
            }
            if (magnitude < 0.1 ||
                ABSOLUTE_VALUE(payload->velocity_x_24C +
                               payload->acceleration_x_254) >
                    (f32)options->motion_bound_14) {
                payload->acceleration_x_254 =
                    0.01f *
                    (f32)options->acceleration_randomizer_2C *
                    (3.0517578e-5f * (f32)game_rand() -
                     0.5f);
            } else {
                payload->velocity_x_24C += payload->acceleration_x_254;
                update_heading(payload);
            }
        }

        {
            f32 magnitude;

            if (payload->acceleration_z_258 < 0.0f) {
                magnitude = -payload->acceleration_z_258;
            } else {
                magnitude = payload->acceleration_z_258;
            }
            if (magnitude < 0.1 ||
                ABSOLUTE_VALUE(payload->velocity_z_250 +
                               payload->acceleration_z_258) >
                    (f32)options->motion_bound_14) {
                payload->acceleration_z_258 =
                    0.01f *
                    (f32)options->acceleration_randomizer_2C *
                    (3.0517578e-5f * (f32)game_rand() -
                     0.5f);
            } else {
                payload->velocity_z_250 += payload->acceleration_z_258;
                update_heading(payload);
            }
        }

        payload->position_038.x += payload->velocity_x_24C;
        payload->position_038.z += payload->velocity_z_250;
        break;
    }

    case 0xFF:
        if (payload->resources_active_1EC != 0 && payload->resource_100 != 0) {
            texture_cache_release_list(HOST(payload->resource_100), 0);
            if (CONTROLLER(payload)->completion_20 != 0) {
                texture_cache_release_list(HOST(CONTROLLER(payload)->completion_20), 0);
            }
        }
        route_task_release(task);
        break;
    }

    clip_planes_pop();
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */
#pragma STDC FP_CONTRACT OFF

/* --- 0x800C9E40: wandering sky fish shoal --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the task header is the host SkiesTask (task.h),
 * so the decomp's full retail header is redeclared at the host offsets and the
 * children's payloads start at SKIES_TASK_PAYLOAD (host +0x80), not +0x40. The shoal (a
 * 0x270-byte actor payload) keeps its retail layout, so its model (+0xE4), animation
 * (+0xEC), texture list (+0x100), field record (+0x1C8) and gate (+0x260, the map-cell
 * payload's +0x1C word) slots hold guest addresses (guest.h), read through HOST(); its
 * +0xEC takes a chunk-list entry's guest address as it is. The record (model_data.h)
 * keeps its parameter list (+0x10), chunk list (+0x1C) and texture list (+0x20) as guest
 * addresses, and the texture list's entries, their resources and the cache records
 * (texture_cache_register_list) too; the cache record's first word, the fish-point texture key
 * fish_point_popup_register takes, is a u32. The fish payload (0x88 retail, sky_fish_single_task) keeps the
 * host view the decomp declares, with that key as a u32; it holds host pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Each frame finds the player's cell; a closed gate ends the shoal. State 0 registers
 * the textures, sets the motion defaults, moves the shoal into the cell's frame and
 * picks chunk 1 as its animation (warns when the parameter list is short). State 1
 * spawns the fish under world_ambience_task (task_create_payload_after_parent, sky_fish_single_task, 0x88) at random
 * offsets, wandering on their own (motion mode 0). State 2 keeps the shoal at its
 * place relative to the player's cell and counts its visibility timer (+0x20C). State
 * 0xFF releases the textures and ends the task (route_task_release).
 */

/* The record (model_data.h) and its lists, through the actor's +0x1C8 guest address. */
/* The texture list's entry `branch` (+0x08 / +0x14), its cache record (+0x0C) and key. */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
/*
 * sky_fish_shoal_task: a wandering shoal of sky fish on the world map; spawns its fish.
 *
 * Game: the other kind of sky fish school: its fish wander on their own.
 * In: task (the shoal's actor payload and map-cell gate); the player's grid cell.
 * Out: nothing.
 * Side effects: registers the textures and spawns its fish (sky_fish_single_task, 0x88 bytes) under
 *   world_ambience_task, each with the shoal's selected animation (+0xEC), which decides whether it
 *   draws through a vertex stream.
 * Confirmed: read from code; which schools are this kind is not recorded (PR #88, #89;
 *   docs/game/world-map.md, "Sky fish").
 */
void sky_fish_shoal_task(Task *task)
{
    FishOptions *options;
    ParentPayload9E40 *payload = (ParentPayload9E40 *)task->payload_24;
    Vec3i coords;
    Vec3f map_point;

    options = (FishOptions *)HOST(CONTROLLER(payload)->options_10);
    coords.x = payload->map_x_16A;
    coords.y = 0;
    coords.z = payload->map_z_16B;
    world_cell_centre_position(&coords, &map_point);

    if (player_actor != 0) {
        grid_cell_steps(&player_actor->position, &coords);
    } else {
        return;
    }

    if (((Gate *)HOST(payload->gate_260))->value_00 != 0) {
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
        payload->resources_active_1EC = 1;
        if (payload->resource_100 != 0) {
            texture_cache_register_list(HOST(payload->resource_100));
            if (CONTROLLER(payload)->completion_20 != 0) {
                texture_cache_register_list(HOST(CONTROLLER(payload)->completion_20));
            }
        }
        payload->field_00C = -1100.0f;
        payload->field_010 = -1200.0f;
        payload->field_008 = 1;
        payload->field_02C = 1;
        payload->position_038.x -= map_point.x;
        payload->position_038.z -= map_point.z;
        payload->saved_position_104.x = payload->position_038.x;
        payload->saved_position_104.y = payload->position_038.y;
        payload->saved_position_104.z = payload->position_038.z;
        payload->selected_animation_0EC =
            ANIMATIONS(payload)->count_00 > 1
                ? ANIMATIONS(payload)->item_08
                : 0;
        sky_fish_catch_busy = 0;
        if (((FishOptions *)HOST(CONTROLLER(payload)->options_10))->option_count_00 < 13) {
            debug_print_compiled_out(sky_fish_school_message1);
        }
        payload->time_offset_20C = -30;
        task->state_19 = 1;
        break;

    case 1: {
        s32 child_index;

        if (world_ambience_task == 0) {
            break;
        }

        for (child_index = 0; child_index < options->child_count_04;
             ++child_index) {
            Task *child_task = task_create_payload_after_parent(
                world_ambience_task, (void *)sky_fish_single_task, 0x88);

            if (child_task != 0) {
                f32 offset;

                child_task->payload_24 = (ChildPayload *)SKIES_TASK_PAYLOAD(child_task);
                child_task->payload_24->owner_00 = task;
                child_task->payload_24->position_14 = &payload->position_038;
                child_task->payload_24->progress_step_54 = 1.0f;

                offset = 3.0517578e-5f * (f32)game_rand() *
                         (f32)options->random_xz_extent_1C;
                child_task->payload_24->offset_18.x = offset;
                offset = 3.0517578e-5f * (f32)game_rand() *
                         (f32)options->random_y_extent_18;
                child_task->payload_24->offset_18.y = offset;

                child_task->payload_24->scale_44.x = 1.0f;
                child_task->payload_24->scale_44.y = 1.0f;
                child_task->payload_24->scale_44.z = 1.0f;
                child_task->payload_24->render_object_04 =
                    model_chunk_skip_known_header(HOST(payload->render_source_0E4));
                child_task->payload_24->resource_08 = HOST(payload->resource_100);
                child_task->payload_24->model_0C =
                    ANIMATIONS(payload)->count_00 > 0
                        ? HOST(ANIMATIONS(payload)->item_04)
                        : 0;
                child_task->payload_24->animation_10 =
                    HOST(payload->selected_animation_0EC);
                child_task->payload_24->motion_bound_30 =
                    (f32)options->motion_bound_14;
                child_task->payload_24->completion_handle_60 =
                    COMPLETION_HANDLE(payload, normal_08);
                child_task->payload_24->proximity_58 =
                    (f32)options->proximity_08;
                child_task->payload_24->field_64 = options->normal_field_64_10;
                child_task->payload_24->field_70 = options->normal_motion_mode_0C;
                child_task->payload_24->time_offset_80 = &payload->time_offset_20C;
                child_task->payload_24->motion_mode_74 = 0;
                child_task->payload_24->random_amplitude_5C =
                    0.01f * (f32)options->acceleration_randomizer_2C;
                child_task->payload_24->record_id_78 = options->normal_record_id_30;
            }
        }
        task->state_19++;
    }

    case 2: {
        f32 distance_x;
        f32 distance_z;
        f32 wrapped;

        grid_cell_centre(&player_actor->position, &map_point);
        payload->position_038.x =
            payload->saved_position_104.x + map_point.x -
            2400.0f * (f32)coords.x;
        payload->position_038.y = payload->saved_position_104.y;
        payload->position_038.z =
            payload->saved_position_104.z + map_point.z -
            2400.0f * (f32)coords.z;

        distance_x = absolute_float(
            player_actor->position.x - payload->position_038.x);
        distance_z = absolute_float(
            player_actor->position.z - payload->position_038.z);
        wrapped = 16800.0f - distance_x;
        distance_x = distance_x < wrapped ? distance_x : wrapped;
        wrapped = 14400.0f - distance_z;
        distance_z = distance_z < wrapped ? distance_z : wrapped;

        if (distance_x > 400.0f || distance_z > 400.0f) {
            if (payload->time_offset_20C > -30) {
                payload->time_offset_20C--;
            }
        } else if (payload->time_offset_20C < 0) {
            payload->time_offset_20C++;
        }
        break;
    }

    case 0xFF:
        if (payload->resources_active_1EC != 0 && payload->resource_100 != 0) {
            texture_cache_release_list(HOST(payload->resource_100), 0);
            if (CONTROLLER(payload)->completion_20 != 0) {
                texture_cache_release_list(HOST(CONTROLLER(payload)->completion_20), 0);
            }
        }
        route_task_release(task);
        break;
    }

    clip_planes_pop();
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */
#pragma STDC FP_CONTRACT OFF

/* --- 0x800CA3C0: one sky fish, caught by flying close --- */

/*
 * Departure from the decomp: the task
 * header is the host SkiesTask (task.h), so the decomp's full retail header is
 * redeclared at the host offsets; the payload pointer (slot 0) is at host +0x28 and the
 * owner's flags (an sky_fish_school_task / sky_fish_shoal_task task) stay at +0x18. The fish payload
 * (0x88 bytes retail) keeps the host view the decomp declares (Decision 0009 open
 * question Q2: the creators leave twice the retail size), with host pointers; its
 * fish-point texture key (+0x60), which the decomp declares `void *`, is a u32, as
 * fish_point_popup_register takes it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Dies with its parent or owner; waits while the school is out of sight (timer -30).
 * State 0 wanders (mode 0) or copies the school's heading (mode 1), draws the fish
 * with the school's fog (draw_context_push) and model, animates it, and moves to 1 when the
 * player comes within reach, or to 3 when the school signals a scatter. State 1
 * catches it once (sound, catch count and score in field_script_state +0x17A0/+0x17A4, the
 * record id's item, the texture key), then state 2 counts down, signals the school at
 * the trigger frame and dies. State 3 swims away and fades out.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

static inline f32 sky_fish_single_task_absolute_float(f32 value) {
    if (value < 0.0f) {
        return -value;
    }
    return value;
}

/*
 * sky_fish_single_task: one sky fish: swims, is caught when the ship flies close, then dies.
 *
 * Game: flying close to a sky fish catches it: a sound, the catch count and score go up and
 *   the fish's item is given.
 * In: task (the fish payload; its school, an sky_fish_school_task or sky_fish_shoal_task task); the player's
 *   position.
 * Out: nothing.
 * Side effects: on a catch, updates field_script_state +0x17A0 (count) and +0x17A4 (score) and
 *   grants the record id's item; draws the fish each frame; signals the school to scatter.
 * Confirmed: Endymion caught fish by hand in the port without a crash; the crashing draw
 *   was the streamed one (PR #88, #89; docs/game/world-map.md, "Sky fish").
 */
void sky_fish_single_task(SkyFishSingleTaskTask *task) {
    Payload *payload = task->payload_24;

    if ((task->parent_08->flags_18 & 0x40) != 0 || (payload->owner_00->flags_18 & 0x40) != 0) {
        task->flags_18 |= 0x40;
        return;
    }
    if (*payload->time_offset_80 == -30) {
        return;
    }
    if ((*(SkyFishSingleTaskGlobalState * *)&player_actor) == 0) {
        return;
    }
    if (task->state_19 != 0xFF && player_ship_placed == 0) {
        return;
    }

    switch (task->state_19) {
    case 0: {
        RenderContext context;

        switch (payload->motion_mode_74) {
        case 0: {
            s32 component;

            if ((event_flag_bits.flags_88 & 0x8000) == 0) {
                for (component = 0; component < 3; component += 2) {
                    f32 value = payload->motion_24.component[component];
                    f64 magnitude = value < 0.0f ? -value : value;

                    if (magnitude < 0.1 ||
                        sky_fish_single_task_absolute_float(payload->offset_18.component[component] + value) >
                            payload->motion_bound_30) {
                        payload->motion_24.component[component] =
                            payload->random_amplitude_5c *
                            (3.0517578e-5f * (f32)(s32)((u32 (*)(void))game_rand)() - 0.5f);
                    } else {
                        s32 angle;
                        s32 stopped;

                        payload->offset_18.component[component] += value;
                        stopped = 0;
                        if (payload->motion_24.value.x == 0.0f &&
                            payload->motion_24.value.z == 0.0f) {
                            stopped = 1;
                        }
                        if (stopped != 0) {
                            angle = 0;
                        } else {
                            angle = (s32)(10430.378f *
                                          (f32)fn_802629B0(payload->motion_24.value.z,
                                                           payload->motion_24.value.x));
                        }
                        payload->rotation_38[1] = 0x4000 - angle;
                    }
                }
            }
            break;
        }
        case 1:
            memcpy(payload->rotation_38, payload->rotation_source_34, 12);
            break;
        }

        if (*payload->time_offset_80 == 0) {
            draw_context_init_default(&context);
        } else {
            block_copy_words(&context, &field_draw_context_template, 10);
            context.time_0c = 0.033333335f * (f32)*payload->time_offset_80;
        }
        draw_context_push(&context);

        render_texture_select_list(payload->resource_08);
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        render_matrix_translate(0, payload->position_14->value.x + payload->offset_18.value.x,
                    payload->position_14->value.y + payload->offset_18.value.y,
                    payload->position_14->value.z + payload->offset_18.value.z);
        render_matrix_rotate_zyx(0, payload->rotation_38[0], payload->rotation_38[1],
                    payload->rotation_38[2]);
        render_matrix_scale(0, payload->scale_44.value.x, payload->scale_44.value.y,
                    payload->scale_44.value.z);
        if (payload->animation_10 != 0) {
            motion_draw_tree_with_shape(payload->render_object_04, payload->model_0c, payload->animation_10,
                        payload->progress_50);
        } else {
            motion_draw_tree_set2(payload->render_object_04, payload->model_0c, payload->progress_50);
        }
        sky_fish_drawn_count++;
        render_matrix_pop();
        draw_context_pop(0);

        payload->progress_50 += payload->progress_step_54;
        if (payload->progress_50 > (f32)payload->model_0c->frame_count_04 - 1.0f) {
            payload->progress_50 = 0.0f;
        }

        if (sky_fish_single_task_absolute_float(payload->position_14->value.x + payload->offset_18.value.x -
                           (*(SkyFishSingleTaskGlobalState * *)&player_actor)->position_38.value.x) < payload->proximity_58 &&
            sky_fish_single_task_absolute_float(payload->position_14->value.y + payload->offset_18.value.y -
                           (*(SkyFishSingleTaskGlobalState * *)&player_actor)->position_38.value.y) < payload->proximity_58 &&
            sky_fish_single_task_absolute_float(payload->position_14->value.z + payload->offset_18.value.z -
                           (*(SkyFishSingleTaskGlobalState * *)&player_actor)->position_38.value.z) < payload->proximity_58) {
            payload->countdown_68 = 30;
            task->state_19 = 1;
        }

        if (payload->signal_84 != 0 && *payload->signal_84 != 0) {
            s32 angle;
            s32 stopped;

            payload->motion_24.value.x = payload->position_14->value.x +
                                         payload->offset_18.value.x -
                                         (*(SkyFishSingleTaskGlobalState * *)&player_actor)->position_38.value.x;
            payload->motion_24.value.y = payload->position_14->value.y +
                                         payload->offset_18.value.y -
                                         (*(SkyFishSingleTaskGlobalState * *)&player_actor)->position_38.value.y;
            payload->motion_24.value.z = payload->position_14->value.z +
                                         payload->offset_18.value.z -
                                         (*(SkyFishSingleTaskGlobalState * *)&player_actor)->position_38.value.z;
            vector_set_length(&payload->motion_24, 3.0f);
            stopped =
                payload->motion_24.value.x == 0.0f && payload->motion_24.value.z == 0.0f;
            if (stopped != 0) {
                angle = 0;
            } else {
                angle = (s32)(10430.378f * (f32)fn_802629B0(payload->motion_24.value.z,
                                                              payload->motion_24.value.x));
            }
            payload->rotation_38[1] = 0x4000 - angle;
            payload->progress_step_54 = 5.0f;
            payload->countdown_68 = 30;
            task->state_19 = 3;
        }
        break;
    }

    case 1: {
        u32 value;
        u32 add;
        s8 result;

        if (sky_fish_catch_busy != 0) {
            break;
        }
        sky_fish_catch_busy = 1;
        sound_effect_play(8, 5, 7);

        memcpy(&value, field_script_state + 0x17A0, 4);
        if (value < 99999999U) {
            value++;
        }
        memcpy(field_script_state + 0x17A0, &value, 4);

        memcpy(&value, field_script_state + 0x17A4, 4);
        add = item_sell_price((u16)payload->record_id_78);
        if (value + add < 99999999U) {
            value += add;
        } else {
            value = 99999999U;
        }
        memcpy(field_script_state + 0x17A4, &value, 4);

        result = (s8)inventory_owned_count((s16)payload->record_id_78);
        if (result < 99) {
            inventory_add_item((s16)payload->record_id_78);
            payload->outcome_7c = 1;
            fish_point_popup_register(payload->completion_handle_60);
        } else {
            payload->outcome_7c = 0;
        }
        task->state_19++;
        break;
    }

    case 2:
        payload->countdown_68--;
        if (30 - payload->countdown_68 == payload->trigger_frame_6c &&
            payload->signal_84 != 0) {
            *payload->signal_84 = 1;
        }
        if (payload->countdown_68 <= 0) {
            task->flags_18 |= 0x40;
        }
        if (payload->countdown_68 == 25) {
            sky_fish_catch_busy = 0;
        }
        break;

    case 3: {
        RenderContext context;

        payload->offset_18.value.x += payload->motion_24.value.x;
        payload->offset_18.value.z += payload->motion_24.value.z;
        block_copy_words(&context, &field_draw_context_template, 10);
        context.time_0c = -(f32)(30 - payload->countdown_68) / 30.0f;
        draw_context_push(&context);

        render_texture_select_list(payload->resource_08);
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        render_matrix_translate(0, payload->position_14->value.x + payload->offset_18.value.x,
                    payload->position_14->value.y + payload->offset_18.value.y,
                    payload->position_14->value.z + payload->offset_18.value.z);
        render_matrix_rotate_zyx(0, payload->rotation_38[0], payload->rotation_38[1],
                    payload->rotation_38[2]);
        render_matrix_scale(0, payload->scale_44.value.x, payload->scale_44.value.y,
                    payload->scale_44.value.z);
        if (payload->animation_10 != 0) {
            motion_draw_tree_with_shape(payload->render_object_04, payload->model_0c, payload->animation_10,
                        payload->progress_50);
        } else {
            motion_draw_tree_set2(payload->render_object_04, payload->model_0c, payload->progress_50);
        }
        render_matrix_pop();
        draw_context_pop(0);

        payload->progress_50 += payload->progress_step_54;
        if (payload->progress_50 > (f32)payload->model_0c->frame_count_04 - 1.0f) {
            payload->progress_50 = 0.0f;
        }
        payload->countdown_68--;
        if (payload->countdown_68 <= 0) {
            task->flags_18 |= 0x40;
        }
        break;
    }
    }
}

/* --- 0x800CAC04: draw a number popup with a shadow --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

static inline void draw_glyph(void *resource, u32 color, f32 x, f32 y, f32 depth, s32 glyph, f32 size)
{
    switch (glyph) {
    case 11:
        textured_rect_draw_2d(resource, color, x, y, depth, 48.0f * size, 24.0f * size,
                    0.25f, 0.625f, 0.75f, 0.3671875f);
        break;
    default:
        textured_rect_draw_2d(resource, color, x, y, depth, 12.0f * size, 16.0f * size,
                    map_glyph_texture_u[glyph], map_glyph_texture_v[glyph], 0.1875f, 0.25f);
        break;
    }
}

/*
 * number_popup_draw: draw a number popup with a shadow.
 *
 * Game: draws two header glyphs and the digits of a value from a glyph sheet, then the same again
 *   as a shadow when asked.
 * In: texture, alpha, value, shadow alpha, y, scale and more.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void number_popup_draw(void *resource, u32 alpha, s32 value, u32 shadow_alpha, f32 y, f32 scale, f32 step)
{
    NumberPopupDrawContext context;
    f32 x;
    f32 start_x;
    u32 color;
    s32 digits;
    s32 remaining;
    s32 count;

    digits = decimal_digit_count(value);
    x = 320.0f - 43.0f * scale;
    draw_context_init_default(&context);
    draw_context_push(&context);
    color = (alpha << 24) | 0x00FFFFFF;
    y -= 40.0f * scale;
    draw_glyph(resource, color, x, y, 0.42918456f, 11, scale);
    x += 49.0f * scale;
    y += 8.0f * scale;
    draw_glyph(resource, color, x, y, 0.42918456f, 10, scale);
    x += 13.0f * scale;
    start_x = x;
    y -= 8.0f * (step - 1.5f);
    for (count = digits; count > 0; count--) {
        draw_glyph(resource, color, x, y, 0.42918456f, decimal_digit_at(value, count), step);
        x += 12.0f * step;
    }
    draw_context_pop(0);
    if (shadow_alpha != 0) {
        x = start_x;
        draw_context_init_default(&context);
        context.mode_1C = 8;
        context.operation_20 = 10;
        draw_context_push(&context);
        color = (shadow_alpha << 24) | 0x00FFFFFF;
        for (remaining = digits; remaining > 0; remaining--) {
            draw_glyph(resource, color, x, y, 0.43918455f, decimal_digit_at(value, remaining), step);
            x += 12.0f * step;
        }
        draw_context_pop(0);
    }
}
#pragma STDC FP_CONTRACT OFF
