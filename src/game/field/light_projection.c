/*
 * light_projection: light and projection effect records, the switch-driven sliding object and the ambient sound task.
 */

#include "guest.h"
#include "vec3f.h"

typedef unsigned short u16;

typedef unsigned char u8;
typedef unsigned int u32;
typedef signed int s32;
typedef signed short s16;
typedef float f32;
typedef signed char s8;

typedef union EffectCmdVertexProjectionWord {
    u32 word;
    float value;
} EffectCmdVertexProjectionWord;

typedef struct EffectCmdVertexProjectionPair {
    EffectCmdVertexProjectionWord first;
    EffectCmdVertexProjectionWord second;
} EffectCmdVertexProjectionPair;

typedef struct EffectCmdVertexProjectionValue {
    u16 field_00;
    u8 pad_02[2];
    EffectCmdVertexProjectionPair field_04;
    EffectCmdVertexProjectionPair field_0C;
    EffectCmdVertexProjectionPair field_14;
    u32 field_1C;
    u32 field_20;
    EffectCmdVertexProjectionPair field_24;
    EffectCmdVertexProjectionPair field_2C;
    EffectCmdVertexProjectionPair field_34;
    EffectCmdVertexProjectionPair field_3C;
    u32 field_44;
} EffectCmdVertexProjectionValue;

typedef struct EffectCmdVertexProjectionRecord {
    EffectCmdVertexProjectionPair field_00;
    EffectCmdVertexProjectionPair field_08;
    EffectCmdVertexProjectionPair field_10;
    EffectCmdVertexProjectionPair field_18;
    EffectCmdVertexProjectionPair field_20;
    EffectCmdVertexProjectionPair field_28;
    EffectCmdVertexProjectionPair field_30;
    u32 field_38;
    u32 field_3C;
} EffectCmdVertexProjectionRecord;

typedef struct LightEffectRecordCreateValue {
    u16 field_00;
    u16 field_02;
    float field_04;
    float field_08;
    float field_0C;
    float field_10;
    float field_14;
    float field_18;
    float field_1C;
    float field_20;
    float field_24;
    float field_28;
    float field_2C;
    float field_30;
    float field_34;
    float field_38;
    float field_3C;
    float field_40;
} LightEffectRecordCreateValue;

typedef struct LightEffectTaskObject LightEffectTaskObject;
typedef struct LightEffectTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    LightEffectTaskObject *object_24;
} LightEffectTaskTask;

typedef struct LightEffectTaskValue {
    u16 kind_00;
    u8 pad_02[2];
    f32 field_04;
    u8 pad_08[0x1C];
    f32 field_24;
    f32 field_28;
} LightEffectTaskValue;

typedef struct LightEffectTaskEntry {
    u8 pad_00[4];
    f32 field_04;
    u32 field_08;
    f32 field_0C;
} LightEffectTaskEntry;

typedef struct LightEffectTaskObject {
    u8 pad_000[0xE4];
    GuestPtr field_E4;
    u8 pad_0E8[0xA0];
    u32 flags_188;
    u8 pad_18C[0x70];
    s16 mode_1FC;
    s16 index_1FE;
    s16 index_200;
    s16 init_index_202;
    s16 init_index_204;
    u8 pad_206[6];
    s32 duration_20C;
    s32 duration_210;
    u8 pad_214[0x38];
    f32 value_24C;
    f32 value_250;
    f32 value_254;
    f32 value_258;
    GuestPtr value_25C;
    GuestPtr entry_260;
    GuestPtr entry_264;
} LightEffectTaskObject;

typedef struct SlidingObjectTaskConfig {
    u32 kind_00;
    u8 pad_04[0x20];
    u32 argument_24;
    s32 x_28;
    s32 y_2C;
    s32 z_30;
    u32 duration_34;
} SlidingObjectTaskConfig;

typedef struct SlidingObjectTaskResource {
    u8 pad_00[0x10];
    GuestPtr config_10;
    u8 pad_14[0x30];
    Vec3f base_44;
} SlidingObjectTaskResource;

typedef struct SlidingObjectTaskAttach {
    u8 pad_00[0x14];
    s16 field_14;
    u8 pad_16[2];
    GuestPtr target_18;
} SlidingObjectTaskAttach;

typedef struct SlidingObjectTaskObject {
    u8 pad_000[0x38];
    Vec3f position_38;
    u32 rotation_44;
    u32 rotation_48;
    u32 rotation_4C;
    u8 pad_050[0x130];
    s32 timer_180;
    u8 pad_184[0x38];
    GuestPtr attach_1BC;
    u8 pad_1C0[8];
    GuestPtr resource_1C8;
} SlidingObjectTaskObject;

typedef struct SlidingObjectTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    SlidingObjectTaskObject *object_24;
} SlidingObjectTaskTask;

typedef struct SlidingObjectTaskRecord {
    u8 pad_00[8];
    u32 state_08;
} SlidingObjectTaskRecord;

typedef struct RouteCallbackTaskRoute RouteCallbackTaskRoute;
typedef struct RouteCallbackTaskTask { u8 pad_00[0x19]; u8 state_19; u8 pad_1A[0xA]; RouteCallbackTaskRoute *route_24; } RouteCallbackTaskTask;

typedef struct RouteCallbackTaskRoute { u8 pad_00[0x1BC]; GuestPtr callback_1BC; u8 pad_1C0[8]; GuestPtr group_1C8; } RouteCallbackTaskRoute;

typedef struct RouteCallbackTaskGroup { u8 pad_00[0x10]; GuestPtr data_10; } RouteCallbackTaskGroup;

typedef struct RouteCallbackTaskData { u32 field_00; u8 pad_04[0x24]; u32 field_28; u32 field_2C; } RouteCallbackTaskData;

typedef struct RouteCallbackTaskCallback { u32 callback_00; u8 pad_04[0x10]; s16 flags_14; } RouteCallbackTaskCallback;

typedef struct Vec3i { s32 x, y, z; } Vec3i;

typedef struct AmbientState {
    s8 level[9];
    u8 pad_09[3];
    u32 handle[9];
    u8 pad_30[0x18];
} AmbientState;

typedef struct AmbientResource {
    u8 pad_00[0x10];
    GuestPtr data;
} AmbientResource;

typedef struct AmbientPayload {
    u8 pad_000[0x1C8];
    GuestPtr resource;
    u8 pad_1CC[0x90];
    GuestPtr state;
} AmbientPayload;

typedef struct AmbientTask {
    u8 pad_00[0x19];
    u8 phase;
    u8 pad_1A[0xA];
    AmbientPayload *payload;
} AmbientTask;

typedef struct ActorAttributes {
    u8 pad_00[0x24];
    u16 flags;
} ActorAttributes;

typedef struct Actor {
    u8 pad_000[0x38];
    Vec3f position;
    u8 pad_044[0x174];
    GuestPtr attributes;
} Actor;

typedef struct World {
    u8 pad_00[6];
    s8 mode;
    u8 pad_07[0x24];
    s8 region;
} World;

_Static_assert(__builtin_offsetof(LightEffectTaskTask, state_19) == 0x19, "the task state stays at retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(LightEffectTaskTask, object_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(LightEffectTaskObject, field_E4) == 0xE4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(LightEffectTaskObject, flags_188) == 0x188, "actor +0x188 keeps its retail offset");
_Static_assert(__builtin_offsetof(LightEffectTaskObject, mode_1FC) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(__builtin_offsetof(LightEffectTaskObject, duration_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(LightEffectTaskObject, value_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(LightEffectTaskObject, value_25C) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(__builtin_offsetof(LightEffectTaskObject, entry_260) == 0x260, "actor per-kind slot is retail +0x260");
_Static_assert(__builtin_offsetof(LightEffectTaskObject, entry_264) == 0x264, "actor per-kind slot is retail +0x264");
_Static_assert(sizeof(LightEffectTaskObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SlidingObjectTaskResource, base_44) == 0x44, "record position is retail +0x44");
_Static_assert(__builtin_offsetof(SlidingObjectTaskAttach, target_18) == 0x18, "the volume list header keeps its retail offsets");
_Static_assert(__builtin_offsetof(SlidingObjectTaskObject, timer_180) == 0x180, "actor +0x180 keeps its retail offset");
_Static_assert(__builtin_offsetof(SlidingObjectTaskObject, attach_1BC) == 0x1BC, "actor attachment slot is retail +0x1BC");
_Static_assert(__builtin_offsetof(SlidingObjectTaskObject, resource_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(SlidingObjectTaskObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SlidingObjectTaskTask, state_19) == 0x19, "the task state stays at retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(SlidingObjectTaskTask, object_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(RouteCallbackTaskTask, state_19) == 0x19, "the task state stays at retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(RouteCallbackTaskTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(RouteCallbackTaskRoute, callback_1BC) == 0x1BC, "actor volume list slot is retail +0x1BC");
_Static_assert(__builtin_offsetof(RouteCallbackTaskRoute, group_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(RouteCallbackTaskRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RouteCallbackTaskCallback, flags_14) == 0x14, "the volume list header keeps its retail offsets");
_Static_assert(sizeof(AmbientState) == 0x48, "the sound state is a 0x48-byte block");
_Static_assert(__builtin_offsetof(AmbientPayload, resource) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(AmbientPayload, state) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(sizeof(AmbientPayload) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(AmbientTask, phase) == 0x19, "the task state stays at retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(AmbientTask, payload) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(Actor, attributes) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(sizeof(Actor) <= 0x270, "the actor payload is 0x270 bytes");

extern char light_effect_commands[];
extern s32 fish_point_popup_timers[6];
extern s32 fish_point_popup_counts[];
extern u32 fish_point_popup_textures[6];
extern u32 fish_point_popup_states[];
extern s32 sound_category_distances[9];
extern World script_byte_variables;
extern AmbientTask *world_ambience_task;
extern s32 worldmap_zone_found;
extern s32 worldmap_encounter_zone;
extern s32 worldmap_encounter_area;
extern s16 lbl_80346CDC;
extern void (*world_ambience_handler)(void);
extern u32 discovery_box_inside_flags;
extern u16 world_ambience_frame_count;
extern s32 sky_fish_drawn_count;
extern s32 player_ship_placed;
extern u16 floor_encounter_zone;
extern Actor *player_actor;
extern const s8 field_ambience_sequences[8];

extern void world_position_to_cell(const Vec3f *input, Vec3i *output);
extern int effect_value_track_step(LightEffectTaskObject *object);
extern int effect_value_track_step_twin(LightEffectTaskObject *object);
extern void ambient_levels_six_sources(void);
extern void ambient_levels_three_sources(void);
extern void fish_point_popups_draw(void);
extern void route_task_release_models(LightEffectTaskTask *task);
extern int object_textures_register(LightEffectTaskObject *object);
extern SlidingObjectTaskRecord *field_record_find_first(s32 kind, u32 argument);
extern int field_record_remove_by_kind_id(u32 kind, u32 id);
extern int field_message_post(u32 kind, u32 id, u32 value, u32 callback);
extern int fade_layer_object_shown(LightEffectTaskObject *object);
extern int object_commands_dispatch(LightEffectTaskTask *task, void *resource, int mode);
extern s32 route_object_shown(SlidingObjectTaskObject *object);
extern void route_task_release(RouteCallbackTaskTask *task);
extern int actor_poll_sync_record(LightEffectTaskObject *object);
extern void camera_angle_panel_set_step_kind(s32 value);
extern void *model_chunk_skip_known_header(void *value);
extern void debug_print_compiled_out(char *format, ...);
extern void vertex_set_free(LightEffectTaskValue *value);
extern EffectCmdVertexProjectionValue *vertex_set_build(void *value);
extern void vertex_set_advance_wave(LightEffectTaskValue *value);
extern void vertex_set_run_second_projection(EffectCmdVertexProjectionValue *value);
extern void vertex_set_run_projection(EffectCmdVertexProjectionValue *value);
extern void arena_free_list0_clone(void *resource);
extern void *arena_allocate_tracked(s32 size);
extern void route_object_draw_plain_wrapped(LightEffectTaskObject *object);
extern void texcoord_translate_tree(void *object, int first, int second, int mode);
extern void sound_handle_fade_volume(u32 object, s8 value, s16 mode);
extern void sound_request_stop_by_id(u32 handle);
extern u32 sound_effect_play(s32 priority, s8 index, s8 variant);
extern void collision_list_update_world(SlidingObjectTaskAttach *attach);
extern void fn_8024DA8C(void);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern void debug_text_set_colour(s32 value);
extern void debug_text_set_glyph_size(s32 value);
extern void render_matrix_transform_point(void *matrix, Vec3f *in, Vec3f *out);
extern void render_matrix_rotate_zyx(void *matrix, u32 x, u32 y, u32 z);
extern void render_matrix_set_identity(void *matrix);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void *memset(void *dst, s32 value, u32 size);

int effect_cmd_vertex_projection(void *unused, u8 *object, EffectCmdVertexProjectionRecord *record, s32 length);
int effect_cmd_vertex_second_projection(void *unused, u8 *object, EffectCmdVertexProjectionRecord *record, s32 length);
void light_effect_record_create(u8 *object);
void light_effect_task(LightEffectTaskTask *task);
void sliding_object_task(SlidingObjectTaskTask *task);
void route_callback_task(RouteCallbackTaskTask *task);
int route_callback_bit14(void *unused0, u8 *record);
void field_ambience_task(AmbientTask *task);
void ambience_handler_none(void);

/* --- 0x8009B6B8: effect command 3: set up the vertex projection --- */

/*
 * Departure from the decomp: the object (a 0x270-byte actor payload,
 * read by raw offsets) keeps its retail layout, so its model root (+0xE4) and per-kind
 * record (+0x25C) slots hold guest addresses (guest.h): the model is read through
 * HOST(), the record (a heap block from vertex_set_build, as light_effect_record_create makes it) is
 * stored with GUEST(). The decomp's 8-byte pointer store at +0x25C would overwrite the
 * key table slot +0x260. The command payload (16 words in the record's parameter list,
 * model_data.c) is words only, which the conversion leaves where the decomp reads them.
 * The handlers take object_commands_dispatch's four arguments (owner, object, payload, length).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Both reuse the record at +0x25C or build one from the object's normalized model
 * (model_chunk_skip_known_header, vertex_set_build); with a record they store it at +0x25C, set its mode
 * (1 for key 3, 0 for key 2), copy the payload's seven word pairs to +0x04..+0x40 and
 * its +0x38 word to +0x44, publish the record's +0x24/+0x28 floats at +0x254/+0x258,
 * take +0x20 from the payload's +0x3C, clear +0x1C, initialise the record
 * (vertex_set_run_projection or vertex_set_run_second_projection), set flag 2 at +0x188 and return 1; otherwise 0.
 */

/*
 * effect_cmd_vertex_projection: effect command 3: set up the vertex projection.
 *
 * Game: reuses or builds the object's vertex set (+0x25C), copies the command's payload into it
 *   with mode 1, publishes two of its floats at +0x254 and +0x258 and runs the projection.
 *   effect_cmd_vertex_second_projection, below it, is command 2: the same with mode 0 and the second projection.
 * In: unused, object, payload, length.
 * Out: 1 when applied, else 0.
 * Side effects: writes the object; may allocate.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int effect_cmd_vertex_projection(void *unused, u8 *object, EffectCmdVertexProjectionRecord *record, s32 length)
{
    int result = 0;
    EffectCmdVertexProjectionValue *value = (EffectCmdVertexProjectionValue *)HOST(*(GuestPtr *)(object + 0x25C));

    if (value == 0) {
        value = vertex_set_build(model_chunk_skip_known_header(HOST(*(GuestPtr *)(object + 0xE4))));
    }
    if (value != 0) {
        *(GuestPtr *)(object + 0x25C) = GUEST(value);
        value->field_00 = 1;
        value->field_04 = record->field_00;
        value->field_0C = record->field_08;
        value->field_14 = record->field_10;
        value->field_24 = record->field_18;
        *(float *)(object + 0x254) = value->field_24.first.value;
        *(float *)(object + 0x258) = value->field_24.second.value;
        value->field_2C = record->field_20;
        value->field_34 = record->field_28;
        value->field_3C = record->field_30;
        value->field_44 = record->field_38;
        *(float *)&value->field_20 = *(float *)&record->field_3C;
        *(float *)&value->field_1C = 0.0f;
        vertex_set_run_projection(value);
        *(u32 *)(object + 0x188) |= 2;
        result = 1;
    }

    return result;
}

/* --- 0x8009B7D4: effect command 2: set up the second vertex projection --- */

/*
 * effect_cmd_vertex_second_projection: effect command 2: set up the second vertex projection.
 *
 * Game: as effect_cmd_vertex_projection (command 3) but with mode 0 and
 *   vertex_set_run_second_projection: reuses the record at +0x25C or builds one from the object's
 *   model, copies the payload's word pairs into it and publishes its two floats at +0x254 and
 *   +0x258.
 * In: the owner (unused), the object, the payload record, its length (unused).
 * Out: 1 when the object has a record, else 0.
 * Side effects: may allocate the vertex set; writes the record; sets flag 2 at +0x188.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int effect_cmd_vertex_second_projection(void *unused, u8 *object, EffectCmdVertexProjectionRecord *record, s32 length)
{
    int result = 0;
    EffectCmdVertexProjectionValue *value = (EffectCmdVertexProjectionValue *)HOST(*(GuestPtr *)(object + 0x25C));

    if (value == 0) {
        value = vertex_set_build(model_chunk_skip_known_header(HOST(*(GuestPtr *)(object + 0xE4))));
    }
    if (value != 0) {
        *(GuestPtr *)(object + 0x25C) = GUEST(value);
        value->field_00 = 0;
        value->field_04 = record->field_00;
        value->field_0C = record->field_08;
        value->field_14 = record->field_10;
        value->field_24 = record->field_18;
        *(float *)(object + 0x254) = value->field_24.first.value;
        *(float *)(object + 0x258) = value->field_24.second.value;
        value->field_2C = record->field_20;
        value->field_34 = record->field_28;
        value->field_3C = record->field_30;
        value->field_44 = record->field_38;
        *(float *)&value->field_20 = *(float *)&record->field_3C;
        *(float *)&value->field_1C = 0.0f;
        vertex_set_run_second_projection(value);
        *(u32 *)(object + 0x188) |= 2;
        result = 1;
    }

    return result;
}

/* --- 0x8009B8F0: create an effect object's light/projection record --- */

/*
 * Departure from the decomp: the object (a 0x270-byte actor payload, read by raw offsets) keeps its
 * retail layout, so its model root (+0xE4) and per-kind work (+0x25C) slots hold guest
 * addresses (guest.h): the model is read through HOST(), the new record (a heap block
 * from vertex_set_build) is stored with GUEST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Builds the record from the object's normalized model (model_chunk_skip_known_header, vertex_set_build);
 * when there is one stores it at +0x25C, seeds it with the object's position and the
 * default transform constants, initialises it (vertex_set_run_second_projection) and sets flag 2 at +0x188.
 */

void light_effect_record_create(u8 *object)
{
    LightEffectRecordCreateValue *value = vertex_set_build(model_chunk_skip_known_header(HOST(*(GuestPtr *)(object + 0xE4))));

    if (value != 0) {
        *(GuestPtr *)(object + 0x25C) = GUEST(value);
        value->field_00 = 0;
        value->field_04 = *(float *)(object + 0x38);
        value->field_08 = *(float *)(object + 0x3C);
        value->field_0C = *(float *)(object + 0x40);
        value->field_18 = 0.0f;
        value->field_10 = 0.0f;
        value->field_1C = 0.0f;
        value->field_14 = 1.0f;
        value->field_24 = 36.0f;
        value->field_28 = 5.0f;
        value->field_34 = -65536.0f;
        value->field_30 = -65536.0f;
        value->field_2C = -65536.0f;
        value->field_40 = 65536.0f;
        value->field_3C = 65536.0f;
        value->field_38 = 65536.0f;
        value->field_20 = 0.5f;
        vertex_set_run_second_projection(value);
        *(u32 *)(object + 0x188) |= 2;
    }
}

/* --- 0x8009B9B0: light/projection effect task --- */

#define VALUE(object) ((LightEffectTaskValue *)HOST((object)->value_25C))

#define LOAD_ENTRY(object, entry_field, resource_field, index_field, duration_field, value_field, flag) \
    do { \
        entry = (LightEffectTaskEntry *)HOST((object)->entry_field); \
        if (entry != 0 && (object)->value_25C != 0) { \
            (object)->flags_188 |= (flag); \
            VALUE(object)->resource_field = entry->field_04; \
            (object)->entry_field = GUEST(entry); \
            (object)->index_field = 0; \
            (object)->duration_field = entry->field_08; \
            (object)->value_field = entry->field_0C; \
        } \
    } while (0)

#define UPDATE_VALUE(object) \
    if (((object)->flags_188 & 2) != 0) { \
        vertex_set_advance_wave(VALUE(object)); \
        if (((object)->flags_188 & 8) != 0) { \
            effect_value_track_step(object); \
        } \
        if (((object)->flags_188 & 4) != 0) { \
            effect_value_track_step_twin(object); \
        } \
    } \
    if (((object)->flags_188 & 1) != 0) { \
        texcoord_translate_tree(HOST((object)->field_E4), (object)->index_1FE, \
                    (object)->index_200, (object)->mode_1FC); \
    } \
    fn_8024DA8C(); \
    route_object_draw_plain_wrapped(object)

/*
 * Departure from the decomp: the object
 * (a 0x270-byte actor payload) keeps its retail layout, so its model root (+0xE4),
 * per-kind record (+0x25C) and key tables (+0x260, +0x264) hold guest addresses
 * (guest.h), read through HOST(); the record and tables keep the decomp's view. The
 * task has the host header (task.h): state at +0x19, slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Creates the record on the first pass (light_effect_record_create) unless object_commands_dispatch handles the
 * object, then follows the script state (actor_poll_sync_record): loads the first keys of both
 * tables when started (flags 8 and 4), snaps to the final values on a stop in flag
 * 0x10000 mode, and while visible (fade_layer_object_shown) updates the record, steps both key
 * tracks, animates the model by the +0x1FC mode and draws. Any other state frees the
 * record and the task (route_task_release_models).
 */

void light_effect_task(LightEffectTaskTask *task)
{
    LightEffectTaskObject *object = task->object_24;
    u32 result;
    u32 flags;
    u32 state_result;
    LightEffectTaskEntry *entry;

    switch (task->state_19) {
    case 0:
    case 0xFE:
        object_textures_register(object);
        if (object_commands_dispatch(task, light_effect_commands, 5) == 0 && object->value_25C == 0) {
            light_effect_record_create(object);
        }
        result = actor_poll_sync_record(object);
        if ((object->flags_188 & 0x10000) != 0) {
            if (result == 1) {
                LOAD_ENTRY(object, entry_260, field_24, init_index_202,
                           duration_20C, value_24C, 8);
                LOAD_ENTRY(object, entry_264, field_28, init_index_204,
                           duration_210, value_250, 4);
            }
            task->state_19 = 2;
        } else {
            if (object->entry_260 != 0 || object->entry_264 != 0) {
                if (result == 1) {
                    task->state_19 = 1;
                } else {
                    task->state_19 = 3;
                }
            } else if (result == 2) {
                task->state_19 = 3;
            } else {
                task->state_19 = 2;
            }
        }
        break;

    case 1:
        LOAD_ENTRY(object, entry_260, field_24, init_index_202, duration_20C, value_24C, 8);
        LOAD_ENTRY(object, entry_264, field_28, init_index_204, duration_210, value_250, 4);
        task->state_19 = 2;
        /* fall through */

    case 2:
        state_result = actor_poll_sync_record(object);
        flags = object->flags_188;
        if ((flags & 0x10000) != 0) {
            if (state_result == 1) {
                LOAD_ENTRY(object, entry_260, field_24, init_index_202,
                           duration_20C, value_24C, 8);
                LOAD_ENTRY(object, entry_264, field_28, init_index_204,
                           duration_210, value_250, 4);
            } else if (state_result == 2) {
                if ((flags & 8) != 0) {
                    VALUE(object)->field_24 = object->value_254;
                }
                flags = object->flags_188;
                if ((flags & 4) != 0) {
                    VALUE(object)->field_28 = object->value_258;
                }
                flags = object->flags_188;
                object->flags_188 = flags & ~0xC;
            }
        } else if (state_result == 2) {
            task->state_19 = 3;
            break;
        }
        if (fade_layer_object_shown(object) != 0) {
            UPDATE_VALUE(object);
        }
        break;

    case 3:
        if (actor_poll_sync_record(object) == 1) {
            LOAD_ENTRY(object, entry_260, field_24, init_index_202,
                       duration_20C, value_24C, 8);
            LOAD_ENTRY(object, entry_264, field_28, init_index_204,
                       duration_210, value_250, 4);
            task->state_19 = 2;
            if (fade_layer_object_shown(object) != 0) {
                UPDATE_VALUE(object);
            }
        }
        break;

    default:
        if (object->value_25C != 0) {
            vertex_set_free(VALUE(object));
            object->value_25C = 0;
        }
        route_task_release_models(task);
        break;
    }
}

/* --- 0x8009BED8: sliding field object driven by a switch record --- */

#define RESOURCE(object) ((SlidingObjectTaskResource *)HOST((object)->resource_1C8))

#define ATTACH(object) ((SlidingObjectTaskAttach *)HOST((object)->attach_1BC))

/*
 * Departure from the decomp: the object (a 0x270-byte actor payload) keeps its retail layout, so its
 * attachment (+0x1BC) and field record (+0x1C8) slots hold guest addresses (guest.h),
 * read through HOST(); so does the record's parameter list (+0x10, model_data.h). The
 * attachment is the collision volume list collision_list_build_attach attaches, whose header keeps its
 * retail layout, so its position pointer (+0x18) is a guest address too. The task has
 * the host header (task.h): state at +0x19, slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * With a parameter count of at least 0xD follows the switch record named by word 8
 * (field_record_find_first, else the default record): when it opens slides the object from its
 * record position by the parameter offset, rotated by the object's rotation, over the
 * parameter duration, and back when it closes; keeps the attachment's target at the
 * object's position. Any other state frees the task (route_task_release_models).
 */

static inline void place_object(SlidingObjectTaskObject *object, Vec3f *offset, Vec3f *rotated)
{
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    render_matrix_rotate_zyx(0, object->rotation_44, object->rotation_48, object->rotation_4C);
    render_matrix_transform_point(0, offset, rotated);
    render_matrix_pop();
    object->position_38.x = RESOURCE(object)->base_44.x + rotated->x;
    object->position_38.y = RESOURCE(object)->base_44.y + rotated->y;
    object->position_38.z = RESOURCE(object)->base_44.z + rotated->z;
}

static inline void sync_attach(SlidingObjectTaskObject *object)
{
    if (object->attach_1BC != 0) {
        ((Vec3f *)HOST(ATTACH(object)->target_18))->x = object->position_38.x;
        ((Vec3f *)HOST(ATTACH(object)->target_18))->y = object->position_38.y;
        ((Vec3f *)HOST(ATTACH(object)->target_18))->z = object->position_38.z;
        collision_list_update_world(ATTACH(object));
        ATTACH(object)->field_14 = 0;
    }
}

void sliding_object_task(SlidingObjectTaskTask *task)
{
    SlidingObjectTaskObject *object = task->object_24;
    SlidingObjectTaskConfig *config;
    SlidingObjectTaskRecord *record;
    Vec3f rotated;
    Vec3f offset;
    f32 total;
    f32 ratio;

    if (task->state_19 != 0 && task->state_19 != 5 && route_object_shown(object) == 0) {
        return;
    }
    config = (SlidingObjectTaskConfig *)HOST(RESOURCE(object)->config_10);
    if (config->kind_00 >= 0xD) {
        record = field_record_find_first(2, config->argument_24);
        if (record == 0) {
            record = field_record_find_first(2, 0xFFFFFFFF);
        }
    } else {
        record = 0;
        config = 0;
    }
    switch (task->state_19) {
    case 0:
    case 0xFE:
        object_textures_register(object);
        task->state_19 = 1;
        break;
    case 1:
        if (record != 0 && record->state_08 == 0) {
            task->state_19 = 3;
            object->timer_180 = config->duration_34;
        }
        route_object_draw_plain_wrapped(object);
        break;
    case 2:
        if (record != 0 && record->state_08 == 1) {
            task->state_19 = 4;
            object->timer_180 = config->duration_34;
        }
        route_object_draw_plain_wrapped(object);
        break;
    case 3:
        object->timer_180--;
        if (object->timer_180 > 0) {
            total = (f32)config->duration_34;
            ratio = (total - (f32)object->timer_180) / total;
            offset.x = (f32)config->x_28 * ratio;
            offset.y = (f32)config->y_2C * ratio;
            offset.z = (f32)config->z_30 * ratio;
        } else {
            offset.x = (f32)config->x_28;
            offset.y = (f32)config->y_2C;
            offset.z = (f32)config->z_30;
            task->state_19 = 2;
        }
        place_object(object, &offset, &rotated);
        sync_attach(object);
        route_object_draw_plain_wrapped(object);
        break;
    case 4:
        object->timer_180--;
        if (object->timer_180 > 0) {
            ratio = (f32)config->duration_34;
            ratio = (f32)object->timer_180 / ratio;
            offset.x = (f32)config->x_28 * ratio;
            offset.y = (f32)config->y_2C * ratio;
            offset.z = (f32)config->z_30 * ratio;
            place_object(object, &offset, &rotated);
        } else {
            object->position_38.x = RESOURCE(object)->base_44.x;
            object->position_38.y = RESOURCE(object)->base_44.y;
            object->position_38.z = RESOURCE(object)->base_44.z;
            task->state_19 = 1;
        }
        sync_attach(object);
        route_object_draw_plain_wrapped(object);
        break;
    default:
        route_task_release_models(task);
        break;
    }
}

/* --- 0x8009C3D0: route callback task --- */

#define DATA(route) ((RouteCallbackTaskData *)HOST(((RouteCallbackTaskGroup *)HOST((route)->group_1C8))->data_10))

#define CALLBACK(route) ((RouteCallbackTaskCallback *)HOST((route)->callback_1BC))

/*
 * Departure from the decomp: the route object (a
 * 0x270-byte actor payload) keeps its retail layout, so its collision volume list
 * (+0x1BC) and field record (+0x1C8) slots hold guest addresses (guest.h), read
 * through HOST(); so does the record's parameter list (+0x10, model_data.h). The
 * volume list header keeps its retail layout (collision_list_build_attach), so the callback word at
 * +0x00 gets route_callback_bit14's guest address (its retail address) where the decomp cast
 * the host pointer to u32. The task has the host header (task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Advances through states 0 to 3: installs route_callback_bit14 when the route data is ready
 * (at least 0xB parameters), queues/removes the kind-2 record around the callback flag
 * 0x4000 (field_message_post, field_record_remove_by_kind_id), clears the callback halfword, and returns unknown
 * states to route_task_release; state 0xFE is idle.
 */

void route_callback_task(RouteCallbackTaskTask *task)
{
    RouteCallbackTaskRoute *route = task->route_24;
    RouteCallbackTaskData *data;
    switch (task->state_19) {
    case 0:
        data = DATA(route);
        if (data->field_00 >= 0xB) {
            if (route->callback_1BC != 0) {
                CALLBACK(route)->callback_00 = GUEST((void *)route_callback_bit14);
                task->state_19 = 1;
                break;
            }
        }
        task->state_19 = 4;
        break;
    case 1:
        {
            RouteCallbackTaskCallback *callback = CALLBACK(route);
            if ((callback->flags_14 & 0x4000) != 0) {
                data = DATA(route);
                field_message_post(2, data->field_2C, 0, data->field_28);
                callback->flags_14 = 0;
                task->state_19 = 2;
            }
        }
        break;
    case 2:
        data = DATA(route);
        field_record_remove_by_kind_id(2, data->field_2C);
        task->state_19 = 3;
    case 3:
        {
            RouteCallbackTaskCallback *callback = CALLBACK(route);
            if ((callback->flags_14 & 0x4000) == 0) task->state_19 = 1;
            callback->flags_14 = 0;
        }
        break;
    case 0xFE:
        break;
    default:
        route_task_release(task);
        break;
    }
}

/* --- 0x8009C50C: route callback: bit 14 of the record's halfword +0x10 --- */

/* Route callback installed by route_callback_task: returns bit 14 of the record's
 * halfword +0x10. */
/*
 * route_callback_bit14: route callback: bit 14 of the record's halfword +0x10.
 *
 * Game: installed by route_callback_task.
 * In: unused, record.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int route_callback_bit14(void *unused0, u8 *record) {
    return (*(u16 *)(record + 0x10) >> 14) & 1;
}

/* --- 0x8009C518: field ambience task, world-map music layers --- */

#define NULL ((void *)0)

#define MIN(a, b) ((a) < (b) ? (a) : (b))

#define ATTRIBUTES(actor) ((ActorAttributes *)HOST((actor)->attributes))

/*
 * Departure from the decomp: the payload (a
 * 0x270-byte actor payload) keeps its retail layout, so its field record (+0x1C8) and
 * its sound state (+0x25C, a 0x48-byte heap block) slots hold guest addresses
 * (guest.h), and so does the player's collision slot (player_actor +0x1B8); the
 * record's parameter list (+0x10) is a guest address too (model_data.h). The parameter
 * list is in host word order (src/formats/model_data.c converts it as words), so the
 * ambient map byte that retail read at byte (index ^ 3) of its big-endian word is now
 * taken from the word's bits (index & 3) * 8. The four sound tables are extern (the
 * shared-state transform); the matching-only table accessor is dropped.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * On the first pass allocates the state, silences the nine channels, resets the tables
 * and picks the per-mode ambient handler; every pass then fades the two altitude
 * channels by the player's collision area and height, updates the seven positional
 * channels from the tables, and when the area index is 1..8 reads the ambient map byte
 * for the region, height band and player cell into worldmap_encounter_zone/worldmap_encounter_area, then
 * runs the handler. State 0xFF stops the channels, frees the state and the task.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline s32 ambient_channel(void)
{
    if (player_actor != NULL && (ATTRIBUTES(player_actor)->flags >> 8 & 0xFF)) {
        switch ((ATTRIBUTES(player_actor)->flags & 0x7F00) >> 8) {
        case 0:
        case 1:
        case 2:
        case 3:
            if (player_actor->position.y > -250.0f && player_actor->position.y < 180.0f) {
                return 1;
            }
            break;
        case 4:
        case 5:
        case 6:
        case 7:
            if (player_actor->position.y > -180.0f && player_actor->position.y < 180.0f) {
                return 2;
            }
            break;
        }
    }
    return 0;
}

static inline s32 ambient_abs(s32 value)
{
    if (value < 0) {
        return -value;
    }
    return value;
}

static inline void ambient_fade(AmbientState *state, s32 slot, s32 active, int sound_wide)
{
    s8 sound = (s8)sound_wide; /* skies: narrowed on entry, as on PowerPC */
    if (active) {
        if (state->level[slot] < 0) {
            state->level[slot] += 10;
        }
        if (state->handle[slot] == 0) {
            state->handle[slot] = sound_effect_play(8, 5, sound);
        } else {
            sound_handle_fade_volume(state->handle[slot], state->level[slot], 0);
        }
    } else if (state->handle[slot] != 0) {
        if (state->level[slot] > -50) {
            state->level[slot] -= 10;
        }
        sound_handle_fade_volume(state->handle[slot], state->level[slot], 0);
        if (state->level[slot] <= -50) {
            sound_request_stop_by_id(state->handle[slot]);
            state->handle[slot] = 0;
        }
    }
}

/*
 * field_ambience_task: the field ambience task: world-map music layers and ambient channels.
 *
 * Game: on the world map, six tracks (12 to 17) of the background music M0231 fade up and
 *   down by how close the ship is to points on the map; it also fades the altitude and
 *   positional ambient channels.
 * In: task (the ambience task's actor payload); the player actor player_actor (collision
 *   area and height); the music handle from music_field_song_handle (music_sequence_handle while the current
 *   track music_track is 2, the m02xx field songs).
 * Out: nothing.
 * Side effects: sndSeqSetMidiCtrl14(handle, track, 7, level) for tracks 12..17; writes the
 *   ambient map byte to worldmap_encounter_zone/worldmap_encounter_area; allocates and frees its 0x48-byte state.
 * Confirmed: read from code (music_field_song_handle's body settled the handle); the port plays the
 *   world-map song as stems whose gains follow these levels (PR #56, #57, #79, #81;
 *   docs/audio.md, "World-map layers"; the development notes, "Read what a handle is").
 */
void field_ambience_task(AmbientTask *task)
{
    AmbientPayload *payload = task->payload;
    AmbientState *state = (AmbientState *)HOST(payload->state);
    s32 i;
    s32 channel;
    s32 region;
    s32 height;
    s32 value;
    Vec3i cell;

    if (sky_fish_drawn_count >= 300) {
        debug_print_compiled_out("Fish Max Num Error");
    } else {
        sky_fish_drawn_count = 0;
    }

    switch (task->phase) {
    case 0:
        state = arena_allocate_tracked(0x48);
        payload->state = GUEST(state);
        world_ambience_task = task;
        world_ambience_frame_count = 0;
        for (i = 0; i < 9; i++) {
            state->level[i] = -50;
            state->handle[i] = 0;
        }
        for (i = 0; i < 9; i++) {
            sound_category_distances[i] = 1000;
        }
        memset(fish_point_popup_states, 0, 6 * sizeof(fish_point_popup_states[0]));
        memset(fish_point_popup_timers, 0, sizeof(fish_point_popup_timers));
        switch (script_byte_variables.mode) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 7:
        case 12:
            world_ambience_handler = ambient_levels_three_sources;
            break;
        case 6:
        case 8:
        case 9:
        case 10:
        case 11:
        case 13:
        case 14:
        case 15:
        case 16:
            world_ambience_handler = ambient_levels_six_sources;
            break;
        default:
            world_ambience_handler = ambience_handler_none;
            break;
        }
        lbl_80346CDC = 0;
        task->phase++;
        /* fall through */
    case 1:
        world_ambience_frame_count++;
        if (discovery_box_inside_flags & 1) {
            if (!(discovery_box_inside_flags & 2)) {
                camera_angle_panel_set_step_kind(9);
            }
            discovery_box_inside_flags |= 2;
            discovery_box_inside_flags &= ~1;
        } else {
            if (discovery_box_inside_flags & 2) {
                camera_angle_panel_set_step_kind(10);
            }
            discovery_box_inside_flags &= ~2;
        }

        channel = ambient_channel();
        ambient_fade(state, 0, channel == 1, 1);
        ambient_fade(state, 1, channel == 2, 2);

        fish_point_popups_draw();
        if (player_actor == NULL || player_ship_placed == 0) {
            break;
        }

        for (i = 2; i < 9; i++) {
            sound_category_distances[i - 2] = MIN(80, 80 - sound_category_distances[i - 2] / 2);
            if (sound_category_distances[i - 2] > -30) {
                if (state->handle[i] == 0) {
                    state->handle[i] = sound_effect_play(8, 5, field_ambience_sequences[i - 2]);
                }
                if (state->handle[i] != 0) {
                    sound_handle_fade_volume(state->handle[i], sound_category_distances[i - 2], 0);
                }
            } else if (state->handle[i] != 0) {
                sound_request_stop_by_id(state->handle[i]);
                state->handle[i] = 0;
            }
            sound_category_distances[i - 2] = 1000;
        }

        if (floor_encounter_zone < 1 || floor_encounter_zone > 8) {
            worldmap_zone_found = 0;
            worldmap_encounter_area = 0;
            worldmap_encounter_zone = 0;
        } else {
            worldmap_zone_found = 1;
            region = script_byte_variables.region;
            if (region < 0 || region > 2) {
                debug_print_compiled_out("No. Flag 43(scenario progress) Error");
                region = 0;
            }
            if (player_actor->position.y < -150.0f) {
                height = 0;
            } else if (player_actor->position.y <= 150.0f) {
                height = 1;
            } else {
                height = 2;
            }
            {
                u8 *data = (u8 *)HOST(((AmbientResource *)HOST(payload->resource))->data) + 4;
                s32 index;
                s32 offset;

                world_position_to_cell(&player_actor->position, &cell);
                index = region * 0x3F0 + height * 0x150 + cell.z * 0x38 + cell.x * 8 + floor_encounter_zone - 1;
                offset = index & ~3;
                value = (u8)(*(u32 *)(data + offset) >> ((index & 3) * 8));
            }
            worldmap_encounter_zone = value % 10;
            worldmap_encounter_area = ambient_abs(value / 10);
        }
        world_ambience_handler();
        debug_text_set_glyph_size(14);
        debug_text_set_colour(-1);
        break;
    case 255:
        if (payload->state != 0) {
            for (i = 0; i < 9; i++) {
                if (state->handle[i] != 0) {
                    sound_request_stop_by_id(state->handle[i]);
                    state->handle[i] = 0;
                }
            }
            arena_free_list0_clone(HOST(payload->state));
        }
        route_task_release(task);
        world_ambience_task = NULL;
        break;
    }
}

/* --- 0x8009CBB8: the ambient sound handler that does nothing --- */

/* Default (no-op) ambient-audio handler that field_ambience_task stores in
 * world_ambience_handler for field modes it does not list. */
/*
 * ambience_handler_none: the ambient sound handler that does nothing.
 *
 * Game: what field_ambience_task installs for field modes it does not list.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void ambience_handler_none(void) {
}
