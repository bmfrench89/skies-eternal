/*
 * script_handlers: the modifi, motscpt and doorwall handlers and attached models.
 */

#include "guest.h"
#include "vec3f.h"
#include "field_actor.h"
#include "effect_quad.h"

typedef signed int s32;

typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;
typedef float f32;
typedef int s32;

typedef struct Modifi2HandlerTaskRouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    FieldActor* record_24;
} Modifi2HandlerTaskRouteTask;

typedef struct Modifi2HandlerTaskRouteTime {
    u8 pad_00[0x04];
    u32 frames_04;
} Modifi2HandlerTaskRouteTime;

typedef struct ModifiHandlerTaskRouteRecord ModifiHandlerTaskRouteRecord;
typedef struct ModifiHandlerTaskRouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    ModifiHandlerTaskRouteRecord* record_24;
} ModifiHandlerTaskRouteTask;

typedef struct ModifiHandlerTaskRouteRecord {
    u8 pad_000[0x170];
    u16 half_170;
    u16 half_172;
    u8 pad_174[0x018];
    f32 value_18C;
    f32 value_190;
} ModifiHandlerTaskRouteRecord;

typedef struct FldMoon2TaskRouteObject FldMoon2TaskRouteObject;
typedef struct FldMoon2TaskRouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x06];
    f32 value_20;
    FldMoon2TaskRouteObject* route_24;
} FldMoon2TaskRouteTask;

typedef struct FldMoon2TaskRouteObject {
    u8 pad_000[0x1C8];
    unsigned int group_1C8 /* guest address: FldMoon2TaskRouteGroup * */;
} FldMoon2TaskRouteObject;

typedef struct FldMoon2TaskRouteGroup {
    u8 pad_00[0x10];
    unsigned int option_10 /* guest address: FldMoon2TaskMoonOption * */;
    u8 pad_14[0x0C];
    unsigned int model_20 /* guest address: void * */;
} FldMoon2TaskRouteGroup;

typedef struct FldMoon2TaskMoonOption {
    u32 option_00;
    f32 x_04;
    f32 z_08;
    f32 angle_0C;
    f32 distance_10;
    f32 scale_14;
    f32 alpha_18;
    u32 mode_1C;
} FldMoon2TaskMoonOption;

typedef struct FldMoon2TaskRenderContext {
    u8 pad_00[0x08];
    u32 flags_08;
    u8 pad_0C[0x10];
    u32 kind_1C;
    u32 mode_20;
    u8 pad_24[0x04];
} FldMoon2TaskRenderContext;

typedef struct AttachedModelCopyRouteStateRecord AttachedModelCopyRouteStateRecord;
typedef struct AttachedModelCopyRouteStateObj {
    char pad_00[0x24];
    struct AttachedModelCopyRouteStateRecord *record_24;
} AttachedModelCopyRouteStateObj;

typedef struct AttachedModelCopyRouteStateRecord {
    char pad_00[0x38];
    float src_38;
    float src_3c;
    float src_40;
    u32 src_44;
    u32 src_48;
    u32 src_4c;
    char pad_50[0x98];
    u32 word_e8;
    char pad_ec[0xa0];
    float value_18c;
    float value_190;
    char pad_194[0x78];
    u32 word_20c;
    u32 word_210;
    u32 word_214;
    char pad_218[0x34];
    float value_24c;
    float value_250;
    float value_254;
} AttachedModelCopyRouteStateRecord;

typedef struct MotscptCallback13Record MotscptCallback13Record;
typedef struct MotscptCallback13Obj {
    char pad_00[0x24];
    struct MotscptCallback13Record *record_24;
} MotscptCallback13Obj;

typedef struct MotscptCallback13Record {
    char pad_00[0xe8];
    u32 word_e8;
    char pad_ec[0xa0];
    float value_18c;
    float value_190;
} MotscptCallback13Record;

typedef union Rotation { Vec3f vector; struct { int x, y, z; } angles;
} Rotation;

typedef struct Attachment { u8 pad[0x178]; int mode, id, index;
} Attachment;

typedef struct Pair { u8 pad[0x18]; GuestPtr position; GuestPtr field1C; GuestPtr rotation;
} Pair;

typedef struct Owner {
    u8 pad[0x38]; Vec3f position; Rotation rotation;
    Vec3f scale;
    u8 pad5C[0x58]; Vec3f offset;
    Rotation offset_rotation;
    u8 padCC[0x1C];
    GuestPtr animation;
    u8 padEC[0xA0];
    float frame;
    u8 pad190[0x2C];
    GuestPtr pair;
    u8 pad1C0[0x18];
    GuestPtr attachment;
    u8 pad1DC[0x30];
    Rotation world_rotation;
    u8 pad218[0x34];
    Vec3f world_position;
} Owner;

typedef struct AttachedModelRouteTaskModelInner {
    u8 pad_00[0x08];
    GuestPtr value_08;
} AttachedModelRouteTaskModelInner;

typedef struct AttachedModelRouteTaskModel {
    GuestPtr inner_00;
    unsigned int value_04;
} AttachedModelRouteTaskModel;

typedef struct AttachedModelRouteTaskPair {
    u8 pad_00[0x24];
    GuestPtr position_24;
    GuestPtr rotation_28;
} AttachedModelRouteTaskPair;

typedef struct AttachedModelRouteTaskRecord {
    u8 pad_00[0x38];
    Vec3f position_38;
    Vec3f rotation_44;
    u8 pad_50[0x64];
    Vec3f vector_b4;
    Vec3f vector_c0;
    u8 pad_cc[0x34];
    GuestPtr model_100;
    u8 pad_104[0x6C];
    u16 half_170;
    u16 half_172;
    u8 pad_174[0x18];
    float value_18C;
    float value_190;
    u8 pad_194[0x28];
    GuestPtr pair_1BC;
    u8 pad_1C0[0x4C];
    Vec3f vector_20C;
    u8 pad_218[0x34];
    Vec3f vector_24C;
} AttachedModelRouteTaskRecord;

typedef struct AttachedModelRouteTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    AttachedModelRouteTaskRecord *record_24;
} AttachedModelRouteTaskTask;

typedef struct RouteRecord RouteRecord;
typedef struct RouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x06];
    f32 value_20;
    RouteRecord* record_24;
} RouteTask;

typedef struct RouteResource {
    GuestPtr node_00;
    u32 object_04;
} RouteResource;

typedef struct RouteNode {
    u8 pad_00[0x08];
    GuestPtr object_08;
} RouteNode;

typedef struct RouteRecord {
    u8 pad_000[0x100];
    GuestPtr resource_100;
    u8 pad_104[0x06C];
    u16 half_170;
    u16 half_172;
    u8 pad_174[0x02];
    u16 half_176;
    u8 pad_178[0x02];
    u16 half_17A;
    u8 pad_17C[0x10];
    f32 value_18C;
    f32 value_190;
} RouteRecord;

typedef struct RouteOption {
    s32 kind_00;
    u8 pad_04[0x10];
    u32 flags_14;
} RouteOption;

typedef struct RouteObject {
    u8 pad_00[0x1C8];
    GuestPtr option_1C8;
} RouteObject;

typedef struct RouteWarpMenuState {
    s32 field_00;
    u8 pad_04[0x04];
    u8 route_letter_08;
    u8 pad_09[0x07];
} RouteWarpMenuState;

_Static_assert(__builtin_offsetof(Pair, rotation) == 0x20, "the volume list header keeps its retail offsets");
_Static_assert(__builtin_offsetof(Attachment, index) == 0x180, "script state +0x180 keeps its retail offset");
_Static_assert(sizeof(Attachment) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(Owner, offset_rotation) == 0x0C0, "actor +0xC0 keeps its retail offset");
_Static_assert(__builtin_offsetof(Owner, animation) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(Owner, frame) == 0x18C, "actor +0x18C keeps its retail offset");
_Static_assert(__builtin_offsetof(Owner, pair) == 0x1BC, "actor model descriptor is retail +0x1BC");
_Static_assert(__builtin_offsetof(Owner, attachment) == 0x1D8, "actor script state is retail +0x1D8");
_Static_assert(__builtin_offsetof(Owner, world_rotation) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(Owner, world_position) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(sizeof(Owner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(AttachedModelRouteTaskModelInner) == 0xC, "texture entries are 12 bytes");
_Static_assert(sizeof(AttachedModelRouteTaskModel) == 8, "texture lists are 8 bytes");
_Static_assert(__builtin_offsetof(AttachedModelRouteTaskPair, rotation_28) == 0x28, "the volume list header keeps its retail offsets");
_Static_assert(__builtin_offsetof(AttachedModelRouteTaskRecord, vector_c0) == 0x0C0, "actor +0xC0 keeps its retail offset");
_Static_assert(__builtin_offsetof(AttachedModelRouteTaskRecord, model_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(AttachedModelRouteTaskRecord, half_170) == 0x170, "actor +0x170 keeps its retail offset");
_Static_assert(__builtin_offsetof(AttachedModelRouteTaskRecord, value_190) == 0x190, "actor +0x190 keeps its retail offset");
_Static_assert(__builtin_offsetof(AttachedModelRouteTaskRecord, pair_1BC) == 0x1BC, "actor model descriptor is retail +0x1BC");
_Static_assert(__builtin_offsetof(AttachedModelRouteTaskRecord, vector_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(AttachedModelRouteTaskRecord, vector_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(sizeof(AttachedModelRouteTaskRecord) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(AttachedModelRouteTaskTask, state_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(AttachedModelRouteTaskTask, record_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(RouteTask, value_20) == 0x20, "task priority is +0x20 (task.h)");
_Static_assert(__builtin_offsetof(RouteTask, record_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(sizeof(RouteResource) == 8, "texture lists are 8 bytes");
_Static_assert(sizeof(RouteNode) == 0xC, "texture entries are 12 bytes");
_Static_assert(__builtin_offsetof(RouteRecord, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(RouteRecord, half_17A) == 0x17A, "actor +0x17A keeps its retail offset");
_Static_assert(__builtin_offsetof(RouteRecord, value_190) == 0x190, "actor +0x190 keeps its retail offset");
_Static_assert(sizeof(RouteRecord) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RouteObject, option_1C8) == 0x1C8, "actor record slot is retail +0x1C8");

extern char fld_moon2_message[];
extern EffectQuad field_moon_render_state;
extern RouteWarpMenuState party_route;
extern f32 fog_near;
extern f32 fog_far;
extern s32 player_ship_placed;
extern FieldActor* player_actor;
extern f32 view_near;

extern void effect_quad_draw(s32 mode, EffectQuad* render);
extern void effect_quad_init(EffectQuad* render);
extern void actor_node_pose_sample(Owner *, int, Vec3f *, Rotation *);
extern void matrix_rotation_angles_yxz(int, Rotation *);
extern s32 fade_layer_object_shown(FieldActor* record);
extern void route_task_release(Modifi2HandlerTaskRouteTask* task);
extern s32 modifi_callback13(Modifi2HandlerTaskRouteTask* task, FieldActor* src);
extern void ship_route_select_pointer(FieldActor* record, s32 id);
extern s32 script_actor_step(FieldActor* record);
extern void script_handler_install(FieldActor* record, s32 id, void* callback);
extern void actor_script_state_free(FieldActor* record);
extern void actor_script_state_create(Modifi2HandlerTaskRouteTask* task);
extern Owner *actor_script_target(Owner *root);
extern Owner *actor_find_by_id(unsigned int id);
extern void actor_apply_animation_offset(FieldActor* record);
extern void clip_planes_pop(void);
extern void clip_planes_push(void);
extern void draw_context_pop(s32 destination);
extern void draw_context_push(FldMoon2TaskRenderContext* context);
extern void draw_context_init_default(FldMoon2TaskRenderContext* context);
extern void debug_print_compiled_out(char* format, ...);
extern void route_object_draw_animated_model(AttachedModelRouteTaskRecord *record, s32 value, void *resource);
extern unsigned short motion_sample_first_node(void *, Vec3f *, Rotation *, Vec3f *, float);
extern void collision_list_update_world(Pair *);
extern void texture_cache_release_list(void* model, s32 value);
extern void texture_cache_register_list(void* model);
extern u32 fn_8025A1A4(f32 value);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern f32 angle_cosine_16bit(s32 angle);
extern f32 angle_sine_16bit(s32 angle);
extern f32 math_signed_sqrt(double value);
extern void render_matrix_transform_point(int, Vec3f *, Vec3f *);
extern void render_matrix_rotate_yxz(int, int, int, int);
extern void render_matrix_set_identity(int);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void render_matrix_current_rotate_euler(Rotation *, int);
extern void render_matrix_current_translate(Vec3f *);
extern void render_set_depth_test(s32 enabled, s32 mode, s32 update);
extern void view_set_near_far(f32 near, f32 far);

void modifi2_handler_task(Modifi2HandlerTaskRouteTask* task);
void modifi_handler_task(ModifiHandlerTaskRouteTask* task);
void fld_moon2_task(FldMoon2TaskRouteTask* task);
s32 attached_model_copy_route_state(AttachedModelCopyRouteStateObj *obj, AttachedModelCopyRouteStateRecord *src);
s32 motscpt_callback13(MotscptCallback13Obj *obj, MotscptCallback13Record *src);
void attached_model_place(Owner *owner);
void attached_model_route_task(AttachedModelRouteTaskTask *task);
void motscpt_route_task(RouteTask* task);
void doorwall_handler_task(void* object);

/* --- 0x8010A55C: "modifi2" handler --- */

/*
 * "modifi2" handler (lbl_802E2888): script-driven route object that advances its
 * motion frame each tick and sets +0x198 when the motion wraps.
 */
void modifi2_handler_task(Modifi2HandlerTaskRouteTask* task) {
    FieldActor* record;
    FieldActor* initRecord;
    s32 state;
    f32 zero;

    state = task->state_19;
    record = task->record_24;

    switch (state) {
    case 0:
    case 0xFE:
        actor_script_state_create(task);
        /* Callback 13 copies motion state from a source record. */
        script_handler_install(record, 0x0D, modifi_callback13);
        ship_route_select_pointer(record, 5);
        initRecord = task->record_24;
        zero = 0.0f;
        initRecord->requested_animation_172 = 0;
        initRecord->animation = 0;
        initRecord->step_190 = zero;
        initRecord->frame = zero;
        task->state_19 = 1;
        /* fall through */
    case 1:
        if (script_actor_step(record) != 0) {
            break;
        }
        if (fade_layer_object_shown(record) == 1) {
            actor_apply_animation_offset(record);
        }
        if (record->current_E8 != 0) {
            zero = 0.0f;
            record->frame += record->step_190;
            /* Negative rate: wrap forward by the frame count. */
            if (zero > record->step_190) {
                if (!(zero > record->frame)) {
                    break;
                }
                record->mode_198_u32 = 1;
                do {
                    record->frame = (f32)((Modifi2HandlerTaskRouteTime *)skies_host_address(record->current_E8))->frames_04 + record->frame;
                } while (record->frame < zero);
            } else {
                /* Positive rate: end reached past the last frame (frames - 1.0). */
                if (!(record->frame > (f32)((Modifi2HandlerTaskRouteTime *)skies_host_address(record->current_E8))->frames_04 - 1.0f)) {
                    break;
                }
                record->mode_198_u32 = 1;
                if (record->frame >= (f32)((Modifi2HandlerTaskRouteTime *)skies_host_address(record->current_E8))->frames_04) {
                    record->frame = zero;
                }
            }
        } else {
            record->mode_198_u32 = 1;
        }
        break;
    case 2:
    case 0xFF:
        /* Route state teardown, then task teardown. */
        actor_script_state_free(record);
        route_task_release(task);
        break;
    }
}

/* --- 0x8010A740: "modifi" handler --- */

/*
 * "modifi" handler (lbl_802E2888): the "modifi2" setup and step without the
 * motion frame advance.
 */
void modifi_handler_task(ModifiHandlerTaskRouteTask* task) {
    ModifiHandlerTaskRouteRecord* record;
    ModifiHandlerTaskRouteRecord* initRecord;
    s32 state;
    f32 zero;

    state = task->state_19;
    record = task->record_24;

    switch (state) {
    case 0:
    case 0xFE:
        actor_script_state_create(task);
        /* Callback 13 copies motion state from a source record. */
        script_handler_install(record, 0x0D, modifi_callback13);
        ship_route_select_pointer(record, 5);
        initRecord = task->record_24;
        zero = 0.0f;
        initRecord->half_172 = 0;
        initRecord->half_170 = 0;
        initRecord->value_190 = zero;
        initRecord->value_18C = zero;
        task->state_19 = 1;
        /* fall through */
    case 1:
        if (script_actor_step(record) != 0) {
            break;
        }
        if (fade_layer_object_shown(record) == 1) {
            actor_apply_animation_offset(record);
        }
        break;
    case 2:
    case 0xFF:
        actor_script_state_free(record);
        route_task_release(task);
        break;
    }
}

/* --- 0x8010A834: fldMoon2: the moon that rises as the player approaches --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * "fldMoon2" handler (lbl_802E2888): draw the shared quad field_moon_render_state as a moon
 * that rises and fades in as the player nears the option point.
 *
 * Game: one of the world map's moons. Its billboard climbs from the horizon as the ship nears the
 *   point below it, over the map's 16800 by 14400 wrap.
 * In: the route task and its options (point, size, distance, how far off it is drawn, alpha, mode);
 *   the player's actor.
 * Out: nothing.
 * Side effects: state 0 registers the texture and initialises the quad; state 1 places, colours and
 *   draws it under its own near and far planes.
 * Departure from the decomp: the quad is the host record effect_quad_draw reads (effect_quad.h).
 *   The decomp's view on the host put the position and scales 4 bytes before those: the height was
 *   drawn as x and z as the height, z stayed 0, and only the width was scaled, so the moon was a
 *   line a pixel tall in another part of the sky.
 * Confirmed: in runs with the ship at 4300, 600 (2026-12-23): the line where this mistake puts it,
 *   then a moon as wide and as high as Dolphin's to a pixel at 960 wide (its lower edge, all the
 *   game's camera shows from there).
 */
void fld_moon2_task(FldMoon2TaskRouteTask* task) {
    FldMoon2TaskRouteObject* route;
    EffectQuad* render;
    FldMoon2TaskMoonOption* option;
    FldMoon2TaskRenderContext context;
    f32 scaledDistance;
    f32 dx;
    f32 dz;
    f32 distance;
    s32 angle;
    u32 alpha;
    u32 color;

    route = task->route_24;
    render = &field_moon_render_state;
    option = ((FldMoon2TaskMoonOption *)skies_host_address(((FldMoon2TaskRouteGroup *)skies_host_address(route->group_1C8))->option_10));

    if (player_actor == 0) {
        return;
    }
    if (task->state_19 != 0xFF && player_ship_placed == 0) {
        return;
    }

    switch (task->state_19) {
    case 0:
        /* Needs 7 option values: logs "fldMoon2 Option Num Error". */
        if (option->option_00 < 7) {
            debug_print_compiled_out(fld_moon2_message);
        }
        texture_cache_register_list(((void *)skies_host_address(((FldMoon2TaskRouteGroup *)skies_host_address(route->group_1C8))->model_20)));
        effect_quad_init(render);
        /* -20000.0f */
        task->value_20 = -20000.0f;
        task->state_19++;
        break;

    case 1:
        render->scale_7C.y = option->angle_0C;
        render->scale_7C.x = option->angle_0C;
        render->texture_00 = ((void *)skies_host_address(((FldMoon2TaskRouteGroup *)skies_host_address(route->group_1C8))->model_20));

        dx = option->x_04 - player_actor->position.x;
        dz = option->z_08 - player_actor->position.z;
        /* Wrap across the world: x by 16800 beyond +-8400, z by 14400 beyond +-7200. */
        if (dx > 8400.0f) {
            dx -= 16800.0f;
        } else if (dx < -8400.0f) {
            dx += 16800.0f;
        }
        if (dz > 7200.0f) {
            dz -= 14400.0f;
        } else if (dz < -7200.0f) {
            dz += 14400.0f;
        }

        distance = math_signed_sqrt(dx * dx + dz * dz);
        /* 1.04 * distance; nothing is drawn beyond option->distance_10. */
        scaledDistance = 1.04f * distance;
        if (scaledDistance > option->distance_10) {
            break;
        }

        /* 0..16384 (a quarter turn); height = 2000 * sin, spread = cos. */
        angle = (s32)(16384.0f * (option->distance_10 - distance) /
                      option->distance_10);
        render->translate_64.y = 2000.0f * angle_sine_16bit(angle);
        render->translate_64.x = player_actor->position.x +
                       (option->scale_14 / option->distance_10) *
                           (dx * angle_cosine_16bit(angle));
        render->translate_64.z = player_actor->position.z +
                       (option->scale_14 / option->distance_10) *
                           (dz * angle_cosine_16bit(angle));

        /* 255 * alpha * closeness, clamped to 0xFF. */
        alpha = fn_8025A1A4(255.0f * option->alpha_18 *
                            (option->distance_10 - scaledDistance) /
                            option->distance_10);
        if (alpha > 0xFF) {
            alpha = 0xFF;
        }
        color = ((u32)alpha << 24) | 0x00FFFFFF;
        render->colors_58[0] = color;
        render->colors_58[1] = color;
        render->colors_58[2] = color;
        render->colors_58[3] = color;

        /* Push the projection pair and set (-1.1, -2200). */
        clip_planes_push();
        view_set_near_far(-1.1f, -2200.0f);
        draw_context_init_default(&context);
        if (option->mode_1C != 0) {
            context.kind_1C = 8;
            context.mode_20 = 10;
        }
        draw_context_push(&context);
        render_set_depth_test(1, 3, 0);
        effect_quad_draw(0, render);
        render_set_depth_test(1, 3, 1);
        /* Pop the render record and the projection. */
        draw_context_pop(0);
        clip_planes_pop();
        break;

    case 0xFF:
        if (((FldMoon2TaskRouteGroup *)skies_host_address(route->group_1C8))->model_20 != 0) {
            texture_cache_release_list(((void *)skies_host_address(((FldMoon2TaskRouteGroup *)skies_host_address(route->group_1C8))->model_20)), 0);
        }
        route_task_release(task);
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8010AB60: copy the route state into an attached model's record --- */

/*
 * attached_model_copy_route_state: copy the route state into an attached model's record.
 *
 * Game: copies two floats, a word, a vector and three words from the source record to the record
 *   of the attached model task.
 * In: obj (the task; record at +0x24), src.
 * Out: 0.
 * Side effects: writes the record.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 attached_model_copy_route_state(AttachedModelCopyRouteStateObj *obj, AttachedModelCopyRouteStateRecord *src) {
    obj->record_24->value_18c = src->value_18c;
    obj->record_24->value_190 = src->value_190;
    obj->record_24->word_e8 = src->word_e8;
    obj->record_24->value_24c = src->src_38;
    obj->record_24->value_250 = src->src_3c;
    obj->record_24->value_254 = src->src_40;
    obj->record_24->word_20c = src->src_44;
    obj->record_24->word_210 = src->src_48;
    obj->record_24->word_214 = src->src_4c;
    return 0;
}

/* --- 0x8010ABD4: route callback 13 installed by motscpt_route_task ("motscpt") --- */

/*
 * Route callback 13 installed by motscpt_route_task ("motscpt"): copy the motion frame,
 * rate and motion pointer from src (same body as modifi_callback13).
 */
s32 motscpt_callback13(MotscptCallback13Obj *obj, MotscptCallback13Record *src) {
    obj->record_24->value_18c = src->value_18c;
    obj->record_24->value_190 = src->value_190;
    obj->record_24->word_e8 = src->word_e8;
    return 0;
}

/* --- 0x8010AC00: place an actor's attached model --- */

#define ATTACHED_MODEL_PLACE_PAIR(owner) ((Pair *)HOST((owner)->pair))

/*
 * Departure from the decomp: the actor
 * (a 0x270-byte payload, the attachment parent too) keeps its retail layout, so its
 * +0xE8 animation, +0x1BC model descriptor and +0x1D8 script state slots are guest
 * addresses (guest.h) and +0x18C..+0x24C keep their retail offsets; the script state
 * keeps its retail layout (mode, id and index at +0x178..+0x180). The model
 * descriptor is a collision volume list (collision_list_from_tree), which keeps its retail layout
 * (collision_list_update_world, collision_list_new_box), so its position and rotation words (+0x18/+0x20) are
 * guest addresses, read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Computes the attached model's position and rotation, either from the parent actor's
 * attachment point (script mode 3: actor_find_by_id/actor_script_target, actor_node_pose_sample) or from the
 * actor's own animation sample scaled by the actor's scale, in the actor's world
 * frame; writes them to the descriptor and updates it (collision_list_update_world), keeping the
 * actor's own position and rotation.
 */

static inline void copy_vector(Vec3f *to, const Vec3f *from)
{
    float y, x, z;

    x = from->x;
    y = from->y;
    z = from->z;
    to->z = z;
    to->y = y;
    to->x = x;
}

void attached_model_place(Owner *owner)
{
    Vec3f position, scale, saved_position;
    Rotation rotation;
    Vec3f saved_rotation;
    /* The snapshots are accessed through pointers, which keeps them on the stack. */
    Vec3f *saved_position_view = &saved_position;
    Vec3f *saved_rotation_view = &saved_rotation;
    Vec3f origin = {0.0f, 0.0f, 0.0f};
    Vec3f attachment_position;
    Rotation attachment_rotation;
    Attachment *attachment = (Attachment *)HOST(owner->attachment);
    Owner *parent;
    unsigned short flags;

    copy_vector(saved_position_view, &owner->position);
    copy_vector(saved_rotation_view, &owner->rotation.vector);
    if (attachment->mode == 3) {
        parent = actor_script_target(actor_find_by_id((unsigned short)attachment->id));
        actor_node_pose_sample(parent, attachment->index, &attachment_position, &attachment_rotation);
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        render_matrix_set_identity(0);
        render_matrix_current_translate(&parent->position);
        render_matrix_current_rotate_euler(&parent->rotation, 0);
        render_matrix_current_translate(&parent->offset);
        render_matrix_current_rotate_euler(&parent->offset_rotation, 0);
        render_matrix_current_translate(&attachment_position);
        render_matrix_transform_point(0, &origin, &position);
        render_matrix_set_identity(0);
        render_matrix_rotate_yxz(0, parent->rotation.angles.x, parent->rotation.angles.y,
                    parent->rotation.angles.z);
        render_matrix_current_rotate_euler(&parent->offset_rotation, 0);
        render_matrix_current_rotate_euler(&attachment_rotation, 0);
        matrix_rotation_angles_yxz(0, &rotation);
        render_matrix_pop();
    } else {
        /* A null animation leaves position unsampled; retail still scales it
           */
        flags = 0;
        if (owner->animation) {
            flags = motion_sample_first_node(HOST(owner->animation), &position, &rotation, &scale, owner->frame);
        }
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        render_matrix_set_identity(0);
        position.x *= owner->scale.x;
        position.y *= owner->scale.y;
        position.z *= owner->scale.z;
        render_matrix_current_translate(&owner->world_position);
        render_matrix_current_rotate_euler(&owner->world_rotation, 0);
        if (flags & 1) {
            render_matrix_current_translate(&position);
        }
        if (flags & 2) {
            render_matrix_current_rotate_euler(&rotation, 0);
        }
        render_matrix_transform_point(0, &origin, &position);
        matrix_rotation_angles_yxz(0, &rotation);
        render_matrix_pop();
    }
    copy_vector((Vec3f *)HOST(ATTACHED_MODEL_PLACE_PAIR(owner)->position), &position);
    copy_vector((Vec3f *)HOST(ATTACHED_MODEL_PLACE_PAIR(owner)->rotation), &rotation.vector);
    collision_list_update_world(ATTACHED_MODEL_PLACE_PAIR(owner));
    copy_vector(&owner->position, saved_position_view);
    copy_vector(&owner->rotation.vector, saved_rotation_view);
}

/* --- 0x8010AE90: route task for an attached model --- */

#define ATTACHED_MODEL_ROUTE_TASK_PAIR(record) ((AttachedModelRouteTaskPair *)HOST((record)->pair_1BC))

/*
 * Departure from the decomp: the
 * actor (the task's 0x270-byte payload) keeps its retail layout, so its +0x100
 * texture list and +0x1BC model descriptor slots are guest addresses (guest.h) and the
 * scalars after +0x100 keep their retail offsets. The texture list keeps its retail
 * {entries, count} words and 12-byte entries (as texture_cache_register_list reads them): the
 * entries and the first entry's resource word are guest addresses, and the count is
 * what route_object_draw_animated_model receives in its pointer-typed argument (as route_object_draw_animated reads it).
 * The model descriptor is a collision volume list, which keeps its retail layout
 * (collision_list_update_world reads it), so the +0x24/+0x28 words that point it at the actor's
 * vectors are guest addresses, stored with GUEST() as field_route_default_handler stores them; host
 * pointers there overwrote +0x28..+0x2F and crashed collision_list_update_world in Upper Valua
 * (the development notes). The task's slot 0 is at host +0x28 (task.h);
 * attached_model_copy_route_state, installed as script callback 13, is a retail function.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0/0xFE resets the script state, installs callback 13, registers the texture
 * list, clears the motion, points the descriptor at the actor's +0xB4/+0xC0 vectors
 * and saves the position and rotation in +0x24C/+0x20C; state 1 steps the script,
 * draws the actor when visible and places the attached model (attached_model_place); states
 * 2/0xFF release the script state and texture list and end the task.
 *
 * In the game: this drives a scripted actor that carries an attached model through a
 * scene. In Upper Valua it runs while Galcian sends for the Imperial Rail Car. Each
 * frame attached_model_place writes the model's place into the descriptor, and collision_list_update_world
 * builds the descriptor's matrix from the +0x18..+0x28 vectors, including the actor's
 * +0xB4/+0xC0 offset vectors set here. Confirmed by an lldb watchpoint on the
 * descriptor's +0x28 word, which this state 0 wrote, and by replaying Endymion's
 * session past the scene: it matches Dolphin at frames 3,000 to 8,400.
 */

void attached_model_route_task(AttachedModelRouteTaskTask *task) {
    AttachedModelRouteTaskRecord *initRecord;
    AttachedModelRouteTaskRecord *record;
    AttachedModelRouteTaskModel *model;
    float zero;
    float x;
    float y;
    float z;
    u8 state;

    state = task->state_19;
        record = task->record_24;

    switch (state) {
    case 0:
    case 0xFE:
        actor_script_state_create(task);
        script_handler_install(record, 0x0D, attached_model_copy_route_state);
        initRecord = task->record_24;
        initRecord->half_172 = 0;
        initRecord->half_170 = 0;
        texture_cache_register_list(HOST(initRecord->model_100));
        zero = 0.0f;
        initRecord->value_190 = zero;
        initRecord->value_18C = zero;
        if (record->pair_1BC != 0) {
            ATTACHED_MODEL_ROUTE_TASK_PAIR(record)->position_24 = GUEST(&record->vector_b4);
            ATTACHED_MODEL_ROUTE_TASK_PAIR(record)->rotation_28 = GUEST(&record->vector_c0);
        }
        x = record->position_38.x;
        y = record->position_38.y;
        z = record->position_38.z;
        record->vector_24C.z = z;
        record->vector_24C.y = y;
        record->vector_24C.x = x;
        x = record->rotation_44.x;
        y = record->rotation_44.y;
        z = record->rotation_44.z;
        record->vector_20C.z = z;
        record->vector_20C.y = y;
        record->vector_20C.x = x;
        task->state_19 = 1;
        /* fall through */
    case 1:
        if (script_actor_step(record) != 0) {
            break;
        }
        if (fade_layer_object_shown(record) == 1) {
            model = (AttachedModelRouteTaskModel *)HOST(record->model_100);
            if (model != 0) {
                route_object_draw_animated_model(record, 0, (void *)(__UINTPTR_TYPE__)model->value_04);
            } else {
                route_object_draw_animated_model(record, 0, 0);
            }
        }
        if (record->pair_1BC != 0) {
            attached_model_place(record);
        }
        break;
    case 2:
    case 0xFF:
        actor_script_state_free(record);
        model = (AttachedModelRouteTaskModel *)HOST(record->model_100);
        if (model != 0 && ((AttachedModelRouteTaskModelInner *)HOST(model->inner_00))->value_08 != 0) {
            texture_cache_release_list(model, 0);
        }
        route_task_release(task);
        break;
    }
}

/* --- 0x8010B038: scripted route task drawn with a fog override --- */

#define PARAMS(record) ((RouteOption *)HOST(*(GuestPtr *)((u8 *)HOST(((RouteObject *)(record))->option_1C8) + 0x10)))

/*
 * Departure from the decomp: the actor (the task's 0x270-byte payload) keeps its retail layout, so
 * its +0x100 texture list and +0x1C8 field record slots are guest addresses
 * (guest.h); the record's parameter list (+0x10, model_data.h) is one too. The
 * texture list keeps its retail {entries, count} words and 12-byte entries (as
 * texture_cache_register_list reads them): the entries and the first entry's resource word are guest
 * addresses, and the count is what route_object_draw_animated_model receives in its pointer-typed
 * argument (as route_object_draw_animated reads it). The task's slot 0 is at host +0x28 (task.h);
 * motscpt_callback13, installed as script callback 13, is a retail function.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Around the whole step (clip_planes_push/clip_planes_pop) sets the fog range when parameter
 * flag 4 is set. State 0/0xFE resets the script state, installs callback 13,
 * registers the texture list, clears the motion and takes a draw priority from
 * parameter word 4; state 1 steps the script and draws the actor when visible;
 * states 2/0xFF release the script state and texture list and end the task.
 */

/* The record's parameter list (+0x10). */

void motscpt_route_task(RouteTask* task) {
    RouteRecord* record;
    RouteRecord* initRecord;
    RouteOption* option;
    RouteResource* resource;
    s32 flags;
    f32 zero;

    record = task->record_24;
    clip_planes_push();

    option = PARAMS(record);
    if (option->kind_00 > 4) {
        flags = option->flags_14;
    } else {
        flags = 0;
    }
    if ((flags & 4) != 0) {
        fog_near = view_near;
        fog_far = -25000.0f;
        view_set_near_far(view_near, -25000.0f);
    }

    switch (task->state_19) {
    case 0:
    case 0xFE:
        actor_script_state_create(task);
        script_handler_install(record, 0x0D, motscpt_callback13);
        initRecord = task->record_24;
        initRecord->half_172 = 0;
        initRecord->half_170 = 0;
        texture_cache_register_list(HOST(initRecord->resource_100));
        zero = 0.0f;
        initRecord->value_190 = zero;
        initRecord->value_18C = zero;
        task->state_19 = 1;
        option = PARAMS(record);
        if (option->kind_00 > 3) {
            flags = *(s32*)((u8*)option + 0x10);
        } else {
            flags = 0;
        }
        if (flags > 0) {
            task->value_20 = (f32)(-(s32)flags);
        }
        /* fall through */
    case 1:
        if (script_actor_step(record) != 0) {
            break;
        }
        if (party_route.field_00 == 0x223) {
            if (record->half_17A != 0xAFC8) {
                if (record->half_17A == 0xAFC8) {
                    record->half_176 = 0x18000;
                }
            }
        }
        if (fade_layer_object_shown(record) == 1) {
            resource = (RouteResource *)HOST(record->resource_100);
            if (resource != 0) {
                route_object_draw_animated_model(record, 0, (void *)(__UINTPTR_TYPE__)resource->object_04);
            } else {
                route_object_draw_animated_model(record, 0, 0);
            }
        }
        break;
    case 2:
    case 0xFF:
        actor_script_state_free(record);
        resource = (RouteResource *)HOST(record->resource_100);
        if (resource != 0 && ((RouteNode *)HOST(resource->node_00))->object_08 != 0) {
            texture_cache_release_list(resource, 0);
        }
        route_task_release(task);
        break;
    }

    clip_planes_pop();
}

/* --- 0x8010B238: "doorwall" handler --- */

/* "doorwall" handler (lbl_802E2888): runs the "motscpt" state machine motscpt_route_task. */
void doorwall_handler_task(void* object) {
    motscpt_route_task(object);
}
