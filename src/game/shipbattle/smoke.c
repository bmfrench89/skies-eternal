/*
 * smoke: the eff_smoke3 particle emitter..
 */

#include "guest.h"
#include "task.h"
#include "vec3f.h"
#include "live_camera.h"
#include "facing_hooks.h"
#include "field_actor.h"

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;
typedef double f64;

typedef struct ShipSmokeEmitterSlot {
    Vec3f position_00;
    s32 angle_0C;
    s32 timer_10;
    f32 scale_14;
} ShipSmokeEmitterSlot;

typedef struct ShipSmokeEmitterTask ShipSmokeEmitterTask;
typedef struct ShipSmokeEmitterSlotList {
    struct ShipSmokeEmitterTask **entries_00;
    u32 used_04;
} ShipSmokeEmitterSlotList;

typedef struct ShipSmokeEmitterParticle {
    u32 flags_00;
    u8 pad_04[0x20];
    f32 rate_24;
    u8 pad_28[0x38];
    u8 record_60[0x60];
    u8 matrix_C0[0x40];
} ShipSmokeEmitterParticle;

typedef struct ShipSmokeEmitterResourceInner {
    u8 pad_00[0x8];
    GuestPtr field_08;
} ShipSmokeEmitterResourceInner;

typedef struct ShipSmokeEmitterResource {
    GuestPtr inner_00;
} ShipSmokeEmitterResource;

typedef struct ShipSmokeEmitterSettings {
    u8 pad_00[0x20];
    u8 record_20[0x20];
    s32 value_40;
    u32 mode_44;
    u8 pad_48[0x1C];
    f32 spin_64;
    u8 pad_68[0x14];
    s32 fixed_7C;
    u8 pad_80[0x30];
    s32 timer_max_B0;
    s32 timer_min_B4;
} ShipSmokeEmitterSettings;

typedef struct ShipSmokeEmitterParameters {
    u32 frame_00;
    ShipSmokeEmitterSettings settings_04;
} ShipSmokeEmitterParameters;

typedef struct ShipSmokeEmitterContainer {
    u32 pad_00;
    s32 id_04;
    u8 pad_08[0x8];
    GuestPtr parameters_10;
    u8 pad_14[0x24];
    GuestPtr child_38;
} ShipSmokeEmitterContainer;

typedef struct ShipSmokeEmitterRecordTask {
    u8 pad_000[0x178];
    s32 field_178;
    u8 pad_17C[0x24];
    s32 ready_1A0;
    u8 pad_1A4[0xBC];
    GuestPtr callback_260;
    u8 pad_264[0xB8];
    GuestPtr callback_31C;
} ShipSmokeEmitterRecordTask;

typedef struct ShipSmokeEmitterTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A;
    u8 field_1B;
    u8 pad_1C[0x8];
    FieldActor *owner_24;
} ShipSmokeEmitterTask;

typedef struct ShipSmokeEmitterGlobal {
    u32 pad_00;
    s32 state_04;
    u8 pad_08[0xC];
} ShipSmokeEmitterGlobal;

typedef struct Config {
    u8 pad_000[0x50];
    u32 color_50;
    u32 color_54;
    u32 color_58;
    u32 color_5C;
    u32 mode_60;
    u32 type_64;
    u8 pad_068[0x04];
    f32 scale_6C;
    u8 pad_070[0x0C];
    u32 count_7C;
    u8 pad_080[0x04];
    f32 owner_scale_84;
    f32 value_88;
    f32 value_8C;
    f32 value_90;
    f32 value_94;
    f32 angle_98;
    f32 angle_9C;
    s32 angle_A0;
    u8 pad_A4[0x04];
    u32 short_A8;
    u32 short_AC;
    u32 short_B0;
    u8 pad_B4[0x04];
    u32 range_B8;
    u32 short_BC;
    u8 pad_C0[0x04];
    f32 rate_C4;
    u8 pad_C8[0x08];
    f32 angle_D0;
    u32 flag_D4;
    u32 limit_D8;
    u8 path_DC[1];
} Config;

typedef struct ConfigHolder {
    u8 pad_00[0x10];
    GuestPtr config_10;
} ConfigHolder;

typedef struct Owner {
    u8 pad_000[0x20];
    f32 color_20;
    f32 color_24;
    f32 color_28;
    u32 field_2C;
    u8 pad_030[0x20];
    f32 angle_50;
    f32 angle_54;
    u8 pad_058[0x8C];
    GuestPtr field_E4;
    u8 pad_E8[0x18];
    GuestPtr resource_100;
    u8 pad_104[0x72];
    s16 mode_176;
    u8 pad_178[0x50];
    GuestPtr holder_1C8;
    u8 pad_1CC[0x36];
    s16 short_202;
    u8 pad_204[0x28];
    u16 node_count_22C;
    u8 pad_22E[0x08];
    s16 chosen_236;
    u8 pad_238[0x20];
    f32 owner_scale_258;
    GuestPtr nodes_25C;
    u8 pad_260[0x04];
    GuestPtr table_264;
} Owner;

typedef struct RuntimeData {
    u32 flags_00;
    f32 value_04;
    f32 value_08;
    s32 angle_0C;
    s32 angle_10;
    s16 short_14;
    s16 short_16;
    s16 short_18;
    s16 type_1A;
    f32 step_1C;
    f32 step_20;
    f32 rate_24;
    s32 resource_28;
    GuestPtr path_2C;
    f32 sin_30;
    f32 cos_34;
    s32 angle_38;
    f32 alpha_3C;
    u8 pad_40[0x0A];
    s16 field_4A;
    s32 mode_4C;
    s32 has_color_50;
    u8 pad_54;
    u8 color_55;
    u8 color_56;
    u8 color_57;
    s16 field_58;
    s16 field_5A;
    GuestPtr owner_resource_5C;
    u8 payload_60[0x24];
    u32 owner_field_84;
    u8 pad_88[0x24];
    f32 value_AC;
    f32 value_B0;
    s32 angle_B4;
    s16 cursor_B8;
    s16 cursor_limit_BA;
    s32 cursor_state_BC;
    u8 pad_C0[0x40];
    f32 random_100;
} RuntimeData;

typedef enum ShipParticleEmitterSetupRecordBool {
    SHIP_PARTICLE_EMITTER_SETUP_RECORD_BOOL_FALSE,
    SHIP_PARTICLE_EMITTER_SETUP_RECORD_BOOL_TRUE
} ShipParticleEmitterSetupRecordBool;

typedef struct ShipSmokeParticleTaskAngles {
    s32 x;
    s32 y;
    s32 z;
} ShipSmokeParticleTaskAngles;

typedef struct ShipSmokeParticleTaskBlend {
    f32 fade;
    u32 rest[3];
} ShipSmokeParticleTaskBlend;

typedef struct ShipSmokeParticleTaskSlotList {
    void **slots;
    u32 count;
} ShipSmokeParticleTaskSlotList;

typedef struct ShipSmokeParticleTaskData {
    u8 pad_00[0x44];
    s32 refresh;
    u8 pad_48[0x1C];
    u32 mode;
    u8 pad_68[0x08];
    u32 scale_local;
    f32 local_x;
    f32 local_z;
    u8 pad_7c[0x28];
    s32 delay;
    u8 pad_a8[0x18];
    f32 variation;
    u8 pad_c4[0x04];
    u32 random_angle;
    f32 angle;
} ShipSmokeParticleTaskData;

typedef struct ShipSmokeParticleTaskController {
    u8 pad_00[0x10];
    GuestPtr data;
} ShipSmokeParticleTaskController;

typedef struct ShipSmokeParticleTaskRelation {
    u8 pad_000[0x1A0];
    s32 mode;
} ShipSmokeParticleTaskRelation;

typedef struct ShipSmokeParticleTaskPayload {
    Vec3f position;
    u8 pad_0c[0x04];
    s32 rotation;
    u8 pad_14[0x04];
    ShipSmokeParticleTaskAngles orientation;
    f32 speed;
    f32 acceleration;
    s32 angular_speed;
    s16 tick;
    s16 frame_delay;
    s32 frame;
    f32 matrix[16];
    f32 radius;
    f32 radius_delta;
} ShipSmokeParticleTaskPayload;

typedef struct ShipSmokeParticleTaskParentPayload {
    u32 flags;
    u8 pad_04[0x08];
    s32 angular_accel;
    u8 pad_10[0x04];
    s16 fade_in;
    s16 duration;
    s16 fade_out;
    s16 mode;
    f32 fade_in_step;
    f32 fade_out_step;
    f32 radius_factor;
    s32 frame_count;
    GuestPtr frames;
    f32 vertical_factor;
    f32 radial_factor;
    u8 pad_38[0x88];
    f32 matrix[16];
} ShipSmokeParticleTaskParentPayload;

typedef struct ShipSmokeParticleTaskObject {
    u8 pad_000[0x18];
    u32 flags;
    ShipSmokeParticleTaskBlend blend;
    u8 pad_02c[0x0C];
    Vec3f position;
    ShipSmokeParticleTaskAngles orientation;
    Vec3f scale;
    Vec3f scale_delta;
    u8 pad_068[0x80];
    GuestPtr resource_e8;
    GuestPtr resource_ec;
    u8 pad_0f0[0x10];
    u32 word_100;
    u8 pad_104[0x72];
    u16 half_176;
    u8 pad_178[0x0C];
    s32 position_mode;
    u8 pad_188[0x04];
    f32 resource_progress;
    f32 resource_rate;
    u8 pad_194[0x08];
    s32 resource_state;
    u8 pad_1a0[0x28];
    GuestPtr controller;
    u8 pad_1cc[0x0C];
    GuestPtr relation;
    u8 pad_1dc[0x20];
    s16 delay;
    s16 completed;
    u8 pad_200[0x0C];
    Vec3f vector_20c;
    u8 pad_218[0x20];
    u16 slot;
    u8 pad_23a[0x12];
    Vec3f offset;
    u8 pad_258[0x04];
    GuestPtr pending;
    GuestPtr payload;
    GuestPtr list;
} ShipSmokeParticleTaskObject;

typedef struct ShipSmokeParticleTaskTask ShipSmokeParticleTaskTask;
typedef struct ShipSmokeParticleTaskTask {
    u32 word_00;
    u8 pad_04[0x04];
    ShipSmokeParticleTaskTask *parent;
    u8 pad_10[0x08];
    u8 flags;
    u8 state;
    u8 pad_1a;
    u8 byte_1b;
    u8 pad_1c[0x08];
    ShipSmokeParticleTaskObject *object;
} ShipSmokeParticleTaskTask;

typedef struct ShipSmokeDrawParticleWords {
    u32 x;
    u32 y;
    u32 z;
} ShipSmokeDrawParticleWords;

typedef struct ShipSmokeDrawParticleConfig {
    u8 pad_00[0x10];
    u32 word_10;
    u8 pad_14[4];
    Vec3f vector_18;
    u8 pad_24[0x0C];
    s16 half_30;
    u8 pad_32[2];
    s32 table_34;
} ShipSmokeDrawParticleConfig;

typedef struct ShipSmokeDrawParticleInput {
    f32 x_00;
    f32 y_04;
    u16 index_08;
    u8 pad_0A[0x0A];
    u8 alpha_14;
} ShipSmokeDrawParticleInput;

typedef struct ShipSmokeDrawParticleState {
    u32 flags_00;
    u8 pad_04[0x0C];
    u32 word_10;
    u8 pad_14[6];
    s16 mode_1A;
    u8 pad_1C[0x0C];
    s32 count_28;
    GuestPtr table_2C;
    u8 pad_30[8];
    s32 scale_38;
    f32 fade_3C;
    ShipSmokeDrawParticleInput input_40;
} ShipSmokeDrawParticleState;

typedef struct ShipSmokeDrawParticleResource {
    u8 pad_00[4];
    u32 handle_04;
} ShipSmokeDrawParticleResource;

typedef struct ShipSmokeDrawParticleObject {
    u8 pad_000[0x1C];
    f32 level_1C;
    u8 pad_020[0x18];
    Vec3f origin_38;
    Vec3f position_44;
    f32 f_50;
    f32 f_54;
    u8 pad_058[0xA8];
    GuestPtr resource_100;
    u8 pad_104[0x108];
    Vec3f offset_20C;
    u8 pad_218[0x34];
    Vec3f target_24C;
    u8 pad_258[8];
    GuestPtr config_260;
} ShipSmokeDrawParticleObject;

typedef struct ShipSmokeDrawParticleOther {
    u8 pad_000[0x260];
    GuestPtr state_260;
} ShipSmokeDrawParticleOther;

typedef struct ShipSmokeBillboardEntry {
    u8 pad_000[4];
    u32 count_004;
} ShipSmokeBillboardEntry;

typedef struct ShipSmokeBillboardInput {
    f32 x_000;
    f32 y_004;
    s16 index_008;
    u8 pad_00a[2];
    s32 color_scale_00c;
    s32 color_type_010;
    u8 color_014[4];
    u8 pad_018[4];
    GuestPtr entry_01c;
} ShipSmokeBillboardInput;

typedef union ShipSmokeBillboardColor {
    u8 bytes[4];
    u32 word;
} ShipSmokeBillboardColor;

typedef struct ShipSmokeBillboardVertex {
    f32 x;
    f32 y;
    f32 z;
    f32 s;
    f32 t;
    u32 color;
} ShipSmokeBillboardVertex;

_Static_assert(__builtin_offsetof(ShipSmokeEmitterContainer, parameters_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(ShipSmokeEmitterContainer, child_38) == 0x38, "record task slot is retail +0x38");
_Static_assert(__builtin_offsetof(ShipSmokeEmitterRecordTask, ready_1A0) == 0x1A0, "script state +0x1A0 keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipSmokeEmitterRecordTask, callback_260) == 0x260, "script state update callback is retail +0x260");
_Static_assert(__builtin_offsetof(ShipSmokeEmitterRecordTask, callback_31C) == 0x31C, "script state slot-47 hook is retail +0x31C");
_Static_assert(sizeof(ShipSmokeEmitterRecordTask) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(ShipSmokeEmitterTask, flags_18) == __builtin_offsetof(SkiesTask, flags), "task flags at +0x18 (task.h)");
_Static_assert(__builtin_offsetof(ShipSmokeEmitterTask, state_19) == __builtin_offsetof(SkiesTask, state), "task state at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(ShipSmokeEmitterTask, owner_24) == __builtin_offsetof(SkiesTask, slots), "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ConfigHolder, config_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(Owner, field_2C) == 0x02C, "actor +0x2C keeps its retail offset");
_Static_assert(__builtin_offsetof(Owner, field_E4) == 0x0E4, "actor model root slot is retail +0xE4");
_Static_assert(__builtin_offsetof(Owner, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(Owner, mode_176) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(Owner, holder_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(Owner, short_202) == 0x202, "actor +0x202 keeps its retail offset");
_Static_assert(__builtin_offsetof(Owner, node_count_22C) == 0x22C, "actor +0x22C keeps its retail offset");
_Static_assert(__builtin_offsetof(Owner, owner_scale_258) == 0x258, "actor +0x258 keeps its retail offset");
_Static_assert(__builtin_offsetof(Owner, nodes_25C) == 0x25C, "actor slot array is retail +0x25C");
_Static_assert(__builtin_offsetof(Owner, table_264) == 0x264, "actor child list is retail +0x264");
_Static_assert(sizeof(Owner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RuntimeData, rate_24) == 0x24, "particle record +0x24 keeps its retail offset");
_Static_assert(__builtin_offsetof(RuntimeData, path_2C) == 0x2C, "particle record frame table is retail +0x2C");
_Static_assert(__builtin_offsetof(RuntimeData, owner_resource_5C) == 0x5C, "particle record texture list is retail +0x5C");
_Static_assert(__builtin_offsetof(RuntimeData, payload_60) == 0x60, "particle record +0x60 keeps its retail offset");
_Static_assert(__builtin_offsetof(RuntimeData, random_100) == 0x100, "particle record +0x100 keeps its retail offset");
_Static_assert(sizeof(RuntimeData) <= 0x108, "particle records are 0x108-byte blocks (ship_smoke_emitter)");
_Static_assert(__builtin_offsetof(ShipSmokeParticleTaskController, data) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(ShipSmokeParticleTaskRelation, mode) == 0x1A0, "script state +0x1A0 keeps its retail offset");
_Static_assert(sizeof(ShipSmokeParticleTaskRelation) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(sizeof(ShipSmokeParticleTaskPayload) == 0x80, "particle records are 0x80-byte blocks (ship_smoke_emitter)");
_Static_assert(__builtin_offsetof(ShipSmokeParticleTaskParentPayload, frames) == 0x2C, "particle record frame table is retail +0x2C");
_Static_assert(__builtin_offsetof(ShipSmokeParticleTaskParentPayload, matrix) == 0xC0, "particle record matrix is retail +0xC0");
_Static_assert(sizeof(ShipSmokeParticleTaskParentPayload) <= 0x108, "particle records are 0x108-byte blocks (ship_smoke_emitter)");
_Static_assert(__builtin_offsetof(ShipSmokeParticleTaskObject, position) == 0x038, "actor position is retail +0x38");
_Static_assert(__builtin_offsetof(ShipSmokeParticleTaskObject, resource_e8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ShipSmokeParticleTaskObject, resource_ec) == 0x0EC, "actor route slot is retail +0xEC");
_Static_assert(__builtin_offsetof(ShipSmokeParticleTaskObject, word_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(ShipSmokeParticleTaskObject, position_mode) == 0x184, "actor +0x184 keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipSmokeParticleTaskObject, controller) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ShipSmokeParticleTaskObject, relation) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(ShipSmokeParticleTaskObject, delay) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipSmokeParticleTaskObject, slot) == 0x238, "actor +0x238 keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipSmokeParticleTaskObject, pending) == 0x25C, "actor slot array is retail +0x25C");
_Static_assert(__builtin_offsetof(ShipSmokeParticleTaskObject, payload) == 0x260, "actor particle record is retail +0x260");
_Static_assert(__builtin_offsetof(ShipSmokeParticleTaskObject, list) == 0x264, "actor child list is retail +0x264");
_Static_assert(sizeof(ShipSmokeParticleTaskObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipSmokeParticleTaskTask, parent) == 0x08, "task parent is +0x08 (task.h)");
_Static_assert(__builtin_offsetof(ShipSmokeParticleTaskTask, flags) == 0x18, "task flags are +0x18 (task.h)");
_Static_assert(__builtin_offsetof(ShipSmokeParticleTaskTask, byte_1b) == 0x1B, "task depth byte is +0x1B (task.h)");
_Static_assert(__builtin_offsetof(ShipSmokeParticleTaskTask, object) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(sizeof(ShipSmokeDrawParticleConfig) <= 0x80, "particle records are 0x80-byte blocks (ship_smoke_emitter)");
_Static_assert(__builtin_offsetof(ShipSmokeDrawParticleState, table_2C) == 0x2C, "particle record frame table is retail +0x2C");
_Static_assert(__builtin_offsetof(ShipSmokeDrawParticleState, scale_38) == 0x38, "particle record +0x38 keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipSmokeDrawParticleState, input_40) == 0x40, "particle record +0x40 keeps its retail offset");
_Static_assert(sizeof(ShipSmokeDrawParticleState) <= 0x108, "particle records are 0x108-byte blocks (ship_smoke_emitter)");
_Static_assert(__builtin_offsetof(ShipSmokeDrawParticleObject, origin_38) == 0x038, "actor position is retail +0x38");
_Static_assert(__builtin_offsetof(ShipSmokeDrawParticleObject, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(ShipSmokeDrawParticleObject, offset_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipSmokeDrawParticleObject, target_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipSmokeDrawParticleObject, config_260) == 0x260, "actor particle record is retail +0x260");
_Static_assert(sizeof(ShipSmokeDrawParticleObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipSmokeDrawParticleOther, state_260) == 0x260, "actor particle record is retail +0x260");
_Static_assert(__builtin_offsetof(ShipSmokeBillboardInput, entry_01c) == 0x1C, "the texture list word is retail +0x1C");

extern Vec3f ship_smoke_pivot;
extern LiveCamera live_camera;
extern ShipSmokeEmitterGlobal party_route;

extern double __fabs(double value);
extern void effect_chunk_select(FieldActor *owner, s32 index);
extern void effect_motion_start(FieldActor *owner, s32 index, f32 value);
extern void effect_object_draw_offset(ShipSmokeDrawParticleObject *object, u32 index, u32 resource);
extern void effect_attach_record_apply(FieldActor *owner, void *record);
extern f32 model_extent_scaled(s32, void *, f32 *);
extern f32 byte_offset_from_255_scaled(u8);
extern ShipSmokeEmitterTask *slot_list_find_finished(ShipSmokeEmitterSlotList *list, s32 count);
extern void slot_list_release_children(ShipSmokeEmitterSlotList *list, s32 count);
extern void slot_list_free(ShipSmokeEmitterSlotList *list, s32 count);
extern void slot_list_clear_slot(ShipSmokeParticleTaskSlotList *list, int slot);
extern void *slot_list_allocate(s32);
extern void effect_blend_mode_apply(void *, u32, u8 *);
extern void effect_emitter_pose_resolve(FieldActor *owner, void *matrix);
extern s16 pair_table_second_word(void *, s32, s32);
extern u32 pair_table_first_word(void *table, s32 index, s32 count);
extern void point_on_horizontal_circle(Vec3f *out, const Vec3f *base, f32 scale, s32 angle);
extern void matrix_rotation_angles_yxz(s32 mode, void *vector);
extern void effect_rotation_from_points(Vec3f *from, Vec3f *to, void *out, s8 mode, u32 mask);
extern s32 effect_param_pairs_count(Owner *, s32);
extern void *object_texture_list(FieldActor *owner);
extern void particle_emitter_callback13(void *record);
extern void effect_callback0_empty(void);
extern void effect_attach_apply_if_fixed(FieldActor *owner);
extern s32 effect_input_missing(Owner *);
extern void rotate_point_xz_about(Vec3f *point, Vec3f *center, s32 angle);
extern void point_push_from_centre(Vec3f *out, const Vec3f *base, s32 mode, f32 scale);
extern void ship_particle_state_copy_jittered(ShipSmokeEmitterParticle *source, void *destination);
extern void emitter_free_two_lists(FieldActor *owner);
extern void ring_emitter_entries_init(FieldActor *owner);
extern void route_task_release(ShipSmokeEmitterTask *task);
extern s32 script_actor_step(FieldActor *owner);
extern void actor_script_state_free(FieldActor *owner);
extern void actor_script_state_create(ShipSmokeEmitterTask *task);
extern s32 actor_poll_sync_record(FieldActor *owner);
extern void *model_chunk_skip_known_header(void *);
extern void draw_context_pop(int value);
extern s32 draw_context_push(const void *record);
extern void draw_context_init_default(void *);
extern void debug_print_compiled_out(const char *format, ...);
extern void arena_free_list0(void *);
extern void *arena_allocate_counted_list0(s32 value, u32 size);
extern ShipSmokeEmitterTask *task_create_payload_after_parent(ShipSmokeEmitterTask *parent, void *callback, s32 size);
extern void texture_cache_release_list(ShipSmokeEmitterResource *resource, s32 force);
extern s32 texture_cache_register_list(ShipSmokeEmitterResource *resource);
extern u32 game_rand(void);
extern f64 fn_8026216C(double);
extern f64 fn_802629F0(f64, f64);
extern void light_bank1_to_view_space(void);
extern void primitive_textured_strip_3d(void *matrix, s32 count, s32 matrix_id);
extern void light_bank2_to_view_space(void);
extern f32 angle_cosine_16bit(s32);
extern f32 angle_sine_16bit(s32);
extern f32 math_signed_sqrt(double);
extern void render_matrix_transform_point(const void *matrix, const void *source, void *destination);
extern void render_matrix_set_identity(void *matrix);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void render_matrix_current_rotate_euler(void *vector, s32 mode);
extern void render_matrix_current_translate(void *vector);
extern s32 render_texture_bind_current_list(s32 index);
extern s32 render_texture_select_list(void *resource);
extern void *memcpy(void *destination, const void *source, u32 length);

void ship_smoke_emitter(ShipSmokeEmitterTask *task);
void ship_particle_emitter_setup_record(Owner *owner, RuntimeData *data);
void ship_smoke_particle_task(ShipSmokeParticleTaskTask *task);
void ship_smoke_draw_particle(ShipSmokeDrawParticleObject *self, ShipSmokeDrawParticleOther *other);
void ship_smoke_billboard(ShipSmokeBillboardInput *input);

/* --- 0x8014996C: eff_smoke3 emitter --- */

static const Vec3f zero_origin = { 0.0f, 0.0f, 0.0f };

static const Vec3f pool_zero_3924 = { 0.0f, 0.0f, 0.0f };

static const Vec3f pool_zero_3918 = { 0.0f, 0.0f, 0.0f };

/*
 * Departure from the decomp: the task header is the host SkiesTask (task.h): slot 0 at host +0x28 and the
 * children's embedded payload at SKIES_TASK_PAYLOAD (host +0x80) instead of retail
 * +0x40. The emitter and its children are actors (0x270-byte payloads) at retail
 * layout: the texture list (+0x100), field record (+0x1C8), script state (+0x1D8) and
 * per-kind slots (+0x25C slots, +0x260 particle record, +0x264 child list) are guest
 * addresses, and so are the record's parameter list (+0x10) and task (+0x38, the first
 * child's guest address) and the texture list's entries and their +0x08 binding (as
 * lens_fx_record_refresh's override reads them). The script state's update (+0x260) and slot-47
 * hook (+0x31C) receive the retail addresses of effect_callback0_empty and particle_emitter_callback13. +0xE4
 * travels between actors as a 32-bit word. The child list, slots and particle records
 * keep the views the decomp declares.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * See decompiled source: state 0 waits (state 4) for at least
 * 0x37 parameters, creates the script state with its callbacks, sets the emitter up
 * (effect_attach_apply_if_fixed, effect_motion_start, effect_chunk_select), loads its texture list and particle record
 * and starts in state 1 (idle, drawing live children) or 2 (emitting). State 2
 * respawns or reuses (slot_list_find_finished) a child particle task (task_create_payload_after_parent with
 * ship_smoke_particle_task) for every slot whose timer ran out, copying the particle record and
 * placing it, and draws. State 3/0xFF tears the emitter down and releases the task.
 */

/* The child list (+0x264) and the particle record (+0x260) behind their guest slots. */
static inline ShipSmokeEmitterSlotList *owner_list(FieldActor *owner)
{
    return (ShipSmokeEmitterSlotList *)HOST(owner->external_task_264);
}

/* Translation-unit .rodata pool (retail base lbl_802B3918, addressed as
 * r22 + offset): zero vectors at 0x802B3918 and 0x802B3924 (the latter read
 * by ship_smoke_particle_task as ship_smoke_pivot) are matching-only layout declarations that
 * place this function's own zero origin at +0x18 (0x802B3930). */

/* Matching-only emission-order aid: ship_actor_create_script_state's format string (retail
 * lbl_802B393C) sits between this unit's zero vectors and its own strings in
 * the shared .rodata pool lbl_802B3918; this accessor is dropped by the
 * function selector. */
static const char *ship_smoke_emitter_pool(void)
{
    return "ERROR:sb_geff_scptTskInit twice call!! #%d (%s)";
}

static inline s32 busy_window(void)
{
    s32 busy = 0;
    ShipSmokeEmitterGlobal *global = &party_route;
    if (global->state_04 >= 500 && global->state_04 < 600) {
        busy = 1;
    }
    busy = busy != 0;
    return busy;
}

static inline void insert_child(FieldActor *owner, ShipSmokeEmitterTask *child)
{
    ShipSmokeEmitterTask **entry;
    s32 j;

    entry = owner_list(owner)->entries_00;
    for (j = 0; j < owner->selector_236; entry++, j++) {
        if (*entry == 0) {
            child->owner_24->slot = (u16)j;
            *entry = child;
            owner_list(owner)->used_04++;
            break;
        }
    }
    if (j == owner->selector_236) {
        child->state_19 = 0xFF;
    }
}

static inline ShipSmokeEmitterTask *spawn_child(ShipSmokeEmitterTask *task, FieldActor *owner)
{
    GuestPtr container;
    u16 kind;
    ShipSmokeEmitterTask *child;

    container = owner->input;
    kind = owner->selector_178;
    child = task_create_payload_after_parent(task, (void *)ship_smoke_particle_task, 0x270);
    if (child == 0) {
        debug_print_compiled_out("Effect: Particle task make failed.");
    }
    child->flags_18 |= 1;
    child->owner_24 = (FieldActor *)SKIES_TASK_PAYLOAD(child);
    if (child != 0) {
        FieldActor *inner = child->owner_24;
        inner->input = container;
        if (((ShipSmokeEmitterContainer *)HOST(container))->child_38 == 0) {
            ((ShipSmokeEmitterContainer *)HOST(container))->child_38 = GUEST(child);
        }
        inner->node_1D8 = 0;
        inner->draw_268_s32 = 0;
        inner->external_task_264 = 0;
        inner->parent_payload_260 = 0;
        inner->slots_25C = 0;
        inner->mask_s32 = -1;
        inner->flags_18_s32 = 0;
        inner->field_30 = 8;
        inner->field_34 = 6;
        inner->selector_178 = kind;
        inner->id_17A_s16 = (s16)((ShipSmokeEmitterContainer *)HOST(container))->id_04;
        inner->resource_s32 = 0;
        child->owner_24->model_E4_s32 = task->owner_24->model_E4_s32;
        child->owner_24->render_value_2C_s32 = task->owner_24->render_value_2C_s32;
    }
    return child;
}

/*
 * ship_smoke_emitter: the eff_smoke3 particle emitter task.
 *
 * Game: a smoke effect that keeps emitting particles (the eff_smoke3 effect); one of the four
 *   functions that make a 0x270-byte actor task.
 * In: task (slot 0 is the emitter actor; its record's parameter list needs at least 0x37 words).
 * Out: nothing.
 * Side effects: creates the script state with its callbacks, loads the texture list and particle
 *   record, and in state 2 respawns or reuses a child particle task (task_create_payload_after_parent with
 *   ship_smoke_particle_task) for every slot whose timer ran out; state 3/0xFF tears the emitter down.
 * Confirmed: read from code; docs/game/tasks-and-actors.md "Actors" and
 *   the development notes (PR #59).
 */
void ship_smoke_emitter(ShipSmokeEmitterTask *task)
{
    FieldActor *owner = task->owner_24;
    ShipSmokeEmitterSlot *slots;
    ShipSmokeEmitterRecordTask *record_task;
    ShipSmokeEmitterParticle *particle;
    ShipSmokeEmitterSlot *slot;
    ShipSmokeEmitterSettings *settings = &((ShipSmokeEmitterParameters *)HOST(((ShipSmokeEmitterContainer *)HOST(owner->input))->parameters_10))->settings_04;
    ShipSmokeEmitterParticle *source;
    ShipSmokeEmitterParticle *fresh;
    ShipSmokeEmitterTask *found;
    void *data;
    s32 ready;
    s32 range;
    s32 i;
    s32 fixed;
    s32 j;
    f32 spin;
    f32 angle;

    if ((task->flags_18 & 0x20) || (task->flags_18 & 0x40)) {
        task->state_19 = 0xFF;
    }
    switch (task->state_19) {
    case 0:
        task->field_1B = 0xFA;
        owner->marker_26C = 1;
        if (((ShipSmokeEmitterParameters *)HOST(((ShipSmokeEmitterContainer *)HOST(owner->input))->parameters_10))->frame_00 < 0x37) {
            task->state_19 = 4;
            break;
        }
        actor_script_state_create(task);
        record_task = HOST(owner->node_1D8);
        if (record_task != 0) {
            record_task->ready_1A0 = 0;
            record_task->callback_260 = GUEST((void *)effect_callback0_empty);
            record_task->callback_31C = GUEST((void *)particle_emitter_callback13);
        }
        effect_attach_apply_if_fixed(owner);
        effect_motion_start(owner, 0, 1.0f);
        effect_chunk_select(owner, 1);
        owner->resource_100 = GUEST(object_texture_list(owner));
        if (owner->resource_100 != 0 && texture_cache_register_list(HOST(owner->resource_100)) == -1) {
            debug_print_compiled_out("eff_smoke3: Texture Load failed.");
        }
        data = arena_allocate_counted_list0(1, 0x108);
        ship_particle_emitter_setup_record(owner, data);
        owner->parent_payload_260 = GUEST(data);
        if (settings->mode_44 != 0) {
            task->owner_24->pending = 1;
            task->state_19 = 2;
        } else {
            task->owner_24->active = 1;
            task->state_19 = 1;
        }
        /* fall through */
    case 1:
        if (owner->external_task_264 != 0) {
            if (owner_list(owner)->used_04 != 0) {
                particle = HOST(owner->parent_payload_260);
                task->state_19 = 2;
                ready = script_actor_step(owner);
                effect_emitter_pose_resolve(owner, particle->matrix_C0);
                task->state_19 = 1;
                if (particle->flags_00 & 2) {
                    owner->timer_1FE_u16 = 0;
                    render_texture_select_list(HOST(owner->resource_100));
                    draw_context_push(particle->record_60);
                }
            } else if (!busy_window()) {
                ready = script_actor_step(owner);
            }
        } else if (!busy_window()) {
            ready = script_actor_step(owner);
        }
        if (!busy_window() && ready != 0 && settings->mode_44 != 0 && actor_poll_sync_record(owner) == 1) {
            task->owner_24->pending = 1;
            task->state_19 = 2;
        }
        break;

    case 2:
        source = HOST(owner->parent_payload_260);
        record_task = HOST(owner->node_1D8);
        if (owner->pending != 0) {
            j = (s32)(f32)__fabs((f32)settings->value_40);
            if (j == 1) {
                effect_attach_record_apply(owner, settings->record_20);
            } else if (j == 0) {
                record_task->field_178 = 0;
            }
            if (owner->external_task_264 != 0 && owner_list(owner)->used_04 != 0) {
                slot_list_release_children(owner_list(owner), owner->selector_236);
            }
            owner->enabled_1EC_u8 = 0;
            ring_emitter_entries_init(owner);
            owner->pending = 0;
            slots = HOST(owner->slots_25C);
        } else {
            slots = HOST(owner->slots_25C);
        }
        script_actor_step(owner);
        effect_emitter_pose_resolve(owner, source->matrix_C0);
        owner->velocity.x = owner->scale.x * (source->rate_24 - 1.0f);
        owner->velocity.y = owner->scale.y * (source->rate_24 - 1.0f);
        owner->velocity.z = owner->scale.z * (source->rate_24 - 1.0f);
        if (owner->delay > 0) {
            owner->delay--;
        } else if (owner->delay == 0) {
            task->state_19 = 1;
            if (source->flags_00 & 2) {
                owner->timer_1FE_u16 = 0;
                render_texture_select_list(HOST(owner->resource_100));
                draw_context_push(source->record_60);
            }
            break;
        }
        slot = slots;
        i = 0;
        fixed = settings->fixed_7C;
        range = settings->timer_max_B0 - settings->timer_min_B4;
        if (range < 0) {
            range = 0;
        }
        spin = settings->spin_64;
        for (; i < owner->slot_count_22C; i++, slot++) {
            if (slot->timer_10 == 0) {
                found = 0;
                if (owner_list(owner)->used_04 >= (u32)(owner->selector_236 - 1)) {
                    found = slot_list_find_finished(owner_list(owner), owner->selector_236);
                }
                if (found != 0) {
                    found->state_19 = 6;
                } else {
                    found = spawn_child(task, owner);
                    insert_child(owner, found);
                }
                found->owner_24->parent_payload_260 = GUEST(arena_allocate_counted_list0(1, 0x80));
                ship_particle_state_copy_jittered(source, HOST(found->owner_24->parent_payload_260));
                {
                    fresh = HOST(found->owner_24->parent_payload_260);
                    if (spin != 0.0f) {
                        if (fixed != 0) {
                            angle = slots->scale_14 * (3.0517578e-5f * (f32)(s32)game_rand());
                            point_on_horizontal_circle(&slot->position_00, &zero_origin, spin, (s32)angle);
                            ((s32 *)fresh)[4] = (s32)(182.04445f * (-angle - 90.0f));
                        } else {
                            ((s32 *)fresh)[4] = -0x4000 - slot->angle_0C;
                        }
                        point_push_from_centre(&found->owner_24->position, &zero_origin, 1, owner->scale_258 * (3.0517578e-5f * (f32)(s32)game_rand()));
                    } else if (fixed == 0) {
                        ((s32 *)fresh)[4] = -0x4000 - slot->angle_0C;
                    }
                }
                found->owner_24->position = slot->position_00;
                slot->timer_10 = (s16)settings->timer_min_B4 + (s32)((f32)range * (3.0517578e-5f * (f32)(s32)game_rand()));
                if (slot->timer_10 == 0) {
                    slot->timer_10 = 1;
                }
            } else {
                slot->timer_10--;
            }
        }
        if (source->flags_00 & 2) {
            owner->timer_1FE_u16 = 0;
            render_texture_select_list(HOST(owner->resource_100));
            draw_context_push(source->record_60);
        }
        break;

    case 3:
    case 0xFF:
        actor_script_state_free(owner);
        slot_list_free(owner_list(owner), owner->selector_236);
        if (owner->resource_100 != 0 &&
            ((ShipSmokeEmitterResourceInner *)HOST(((ShipSmokeEmitterResource *)HOST(owner->resource_100))->inner_00))->field_08 != 0) {
            texture_cache_release_list(HOST(owner->resource_100), 0);
        }
        emitter_free_two_lists(owner);
        owner->external_task_264 = 0;
        owner->parent_payload_260 = 0;
        owner->slots_25C = 0;
        route_task_release(task);
        break;

    case 4:
        if (((ShipSmokeEmitterParameters *)HOST(((ShipSmokeEmitterContainer *)HOST(owner->input))->parameters_10))->frame_00 >= 0x37) {
            task->state_19 = 0;
        }
        break;
    case 0xFE: /* extra label: retail splits the tree at 4 with a `cmpwi 0xff; beq; bge; b` leaf */
    default:
        break;
    }
}

/* --- 0x8014A1FC: set up a particle emitter's particle record from its parameters --- */

#define CONFIG(owner) ((Config *)HOST(((ConfigHolder *)HOST((owner)->holder_1C8))->config_10))

/*
 * Departure from the decomp: the emitter (a 0x270-byte actor payload) keeps its
 * retail layout, so its model root (+0xE4), texture list (+0x100), field record
 * (+0x1C8), slot array (+0x25C) and child list (+0x264) slots hold guest addresses
 * (guest.h), as does the record's parameter list (+0x10, model_data.h). The particle
 * record (`data`, the 0x108-byte arena_allocate_counted_list0 block ship_smoke_emitter stores at the emitter's
 * +0x260) keeps its retail layout too: ship_smoke_emitter, ship_particle_state_copy_jittered, ship_smoke_particle_task and
 * ship_smoke_draw_particle read it at retail offsets (rate +0x24, frame table +0x2C, record +0x60,
 * child template +0x88, matrix +0xC0), and the decomp's two pointers would move
 * everything after +0x2C (and overrun the block). So its frame table (+0x2C, a pointer
 * into the parameter list) is a guest address, and +0x5C holds the emitter's texture
 * list word as it is. The slot array and the child list keep the views their users
 * declare.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Frees the old slot array; sets the particle record's colour (effect_blend_mode_apply), the
 * emitter's tint, draw mode and node scale; allocates 0x18 bytes per slot (returns
 * when none); then copies the motion, fade, spin and angle parameters into the record,
 * counts the frame table (effect_param_pairs_count, pair_table_second_word), takes the alpha, the owner word
 * +0x2C and the texture list, picks the random seed (from the emitter's angles when
 * effect_input_missing says so, else model_extent_scaled on its model), and sizes the child list
 * (slot_list_allocate) from the slot count, the burst and the rate.
 */

/* Rebuild an owner's runtime state from its configuration. */

static inline s32 is_nonzero(f32 value) {
    return value != 0.0f;
}

static inline ShipParticleEmitterSetupRecordBool logical_not(s32 value) {
    return !value;
}

void ship_particle_emitter_setup_record(Owner *owner, RuntimeData *data) {
    Config *config = CONFIG(owner);
    u8 alpha;
    f32 node_scale;
    s32 angle;
    f32 range;
    f32 divisor;
    f32 upper;
    f32 selected;
    s16 base_value;
    u8 first_color;
    s32 second_color;
    u8 third_color;
    s32 config_angle;

    if (owner->nodes_25C != 0) {
        arena_free_list0(HOST(owner->nodes_25C));
        owner->nodes_25C = 0;
    }

    draw_context_init_default(data->payload_60);
    effect_blend_mode_apply(data->payload_60, config->color_50, &alpha);
    first_color = config->color_54;
    data->color_55 = first_color;
    second_color = (u8)config->color_58;
    data->color_56 = second_color;
    third_color = config->color_5C;
    data->color_57 = third_color;
    if (data->color_55 == 0 && data->color_56 == 0 &&
        data->color_57 == 0) {
        data->has_color_50 = 0;
    } else {
        data->has_color_50 = 1;
    }

    owner->color_20 = byte_offset_from_255_scaled((u8)first_color);
    owner->color_24 = byte_offset_from_255_scaled((u8)second_color);
    owner->color_28 = byte_offset_from_255_scaled((u8)third_color);
    if (-1.0f == owner->color_20 &&
        -1.0f == owner->color_24 &&
        -1.0f == owner->color_28) {
        owner->color_28 = 0.0f;
        owner->color_24 = 0.0f;
        owner->color_20 = 0.0f;
    }

    if (config->mode_60 != 0) {
        owner->mode_176 = 0;
    } else {
        owner->mode_176 = 3;
    }
    data->type_1A = config->type_64;
    if (logical_not(is_nonzero(config->scale_6C)) != SHIP_PARTICLE_EMITTER_SETUP_RECORD_BOOL_FALSE) {
        node_scale = 360.0f;
    } else {
        node_scale = config->scale_6C;
    }
    owner->node_count_22C = config->count_7C;
    if (owner->node_count_22C != 0) {
        owner->nodes_25C =
            GUEST(arena_allocate_counted_list0(1, owner->node_count_22C * 0x18));
    } else {
        owner->nodes_25C = 0;
    }
    if (owner->nodes_25C == 0) {
        return;
    }

    ((f32 *)HOST(owner->nodes_25C))[5] = node_scale;
    owner->owner_scale_258 = config->owner_scale_84;
    data->value_AC = config->value_88;
    data->value_04 = config->value_8C;
    data->value_B0 = config->value_90;
    data->value_08 = config->value_94;
    data->angle_B4 = (s32)(182.04445f * config->angle_98);
    data->angle_0C = (s32)(182.04445f * config->angle_9C);
    config_angle = config->angle_A0;
    data->angle_10 = (s32)(182.04445f * -(f32)config_angle);
    data->short_14 = config->short_A8;
    data->short_16 = config->short_AC;
    data->short_18 = config->short_B0;
    data->step_1C = data->short_14 == 0
                        ? 1.0f
                        : 1.0f / (f32)data->short_14;
    data->step_20 = data->short_18 == 0
                        ? 1.0f
                        : 1.0f / (f32)data->short_18;
    data->rate_24 = config->rate_C4;
    if (data->rate_24 == 0.0f) {
        data->rate_24 = 1.0f;
    }
    data->angle_38 = (s32)(182.04445f * config->angle_D0);
    if (config->flag_D4 != 0) {
        data->flags_00 |= 1;
    }

    angle = (s32)(182.04445f * (f32)config_angle);
    data->sin_30 = angle_cosine_16bit(angle);
    data->cos_34 = angle_sine_16bit(angle);
    data->path_2C = GUEST(config->path_DC);
    data->resource_28 = effect_param_pairs_count(owner, 0x36);
    data->cursor_state_BC = 0;
    data->cursor_B8 = 0;
    data->cursor_limit_BA =
        pair_table_second_word(HOST(data->path_2C), data->cursor_state_BC,
                    data->resource_28);
    if (data->resource_28 >= 1) {
        data->flags_00 |= 4;
    }

    data->field_5A = 0;
    data->field_58 = 0;
    data->owner_resource_5C = owner->resource_100;
    data->field_4A = 0;
    config = CONFIG(owner);
    data->alpha_3C = 0.003921569f * (f32)alpha;
    data->owner_field_84 = owner->field_2C;
    if (config->color_50 == 3) {
        data->mode_4C = 1;
    } else {
        data->mode_4C = 0;
    }
    if (effect_input_missing(owner) != 0) {
        data->flags_00 |= 2;
    }

    if ((data->flags_00 & 2) != 0) {
        f32 first = (f32)fn_802629F0(owner->angle_54, 2.0);
        f32 second = (f32)fn_802629F0(owner->angle_50, 2.0);
        data->random_100 = math_signed_sqrt(second + first);
    } else {
        data->random_100 =
            model_extent_scaled(7, model_chunk_skip_known_header(HOST(owner->field_E4)), &owner->angle_50);
    }

    base_value = config->short_BC;
    owner->short_202 = base_value;
    divisor = (f32)config->range_B8;
    if ((s32)divisor <= 0) {
        divisor = 1.0f;
    }
    range = 1.0f / divisor;
    if (config->limit_D8 != 0) {
        f32 bounded_upper;
        if ((u32)data->short_16 > config->limit_D8) {
            bounded_upper = (f32)config->limit_D8;
        } else {
            bounded_upper = (f32)data->short_16;
        }
        upper = bounded_upper;
    } else {
        upper = (f32)data->short_16;
    }
    selected = (f32)(owner->node_count_22C + 1);
    angle =
        (s32)(1.0f +
              (f32)fn_8026216C(
                  selected *
                  (2.0f + ((f32)base_value + upper)) * range));
    if (angle < owner->node_count_22C) {
        angle = owner->node_count_22C;
    }
    owner->table_264 = GUEST(slot_list_allocate(angle));
    owner->chosen_236 = angle;
}

/* --- 0x8014A7EC: eff_smoke3 particle task callback --- */

#define LIST(object) ((ShipSmokeParticleTaskSlotList *)HOST((object)->list))

/*
 * Departure from the decomp: the
 * task header is the host SkiesTask (task.h): the decomp's 0xC-byte pad after the
 * parent pointer put the flags/state bytes at host +0x1C, so the pad is 8 bytes and
 * they stay at +0x18; slot 0 is at host +0x28. The particle and its emitter are actors
 * (0x270-byte payloads) at retail layout, so their animation (+0xE8), route (+0xEC),
 * field record (+0x1C8), script state (+0x1D8) and per-kind slots (+0x25C, +0x260
 * particle record, +0x264 child list) hold guest addresses (guest.h), as does the
 * record's parameter list (+0x10, model_data.h); +0xE8/+0xEC are copied from the
 * emitter as they are. The emitter's particle record (ship_particle_emitter_setup_record's 0x108-byte block)
 * keeps its retail layout, so its frame table (+0x2C) is a guest address; the
 * particle's own 0x80-byte record has no pointers. The child list keeps the host view
 * ship_smoke_emitter declares. pair_table_second_word is declared returning u32: it returns the frame
 * table entry's delay word, which the decomp cast from `void *`.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Ends the particle when its own kill flag is set, or (state 3 to 5, else 0xFF) when
 * the emitter is being killed. State 0 copies the emitter's texture list and draw
 * mode; state 6 copies its matrix, offsets, scale and blend, randomises the size and
 * angle, sets the fade-in and the initial delay and inherits the emitter's motion.
 * State 1 refreshes from the emitter (parameter +0x44 < 0), fades in and out over the
 * duration, follows the emitter's matrix and draws (ship_smoke_draw_particle, once the delay is
 * over) while the emitter's script state is in mode 0, moves the particle radially and
 * vertically around its pivot with spin, grows it, steps the frame table and counts
 * ticks; it ends at zero scale (state 4) or at the duration (state 2, or 4 when the
 * emitter is no longer idle). States 4/2/0xFF free the particle record and release the
 * slot; state 5 ends the task. The emitter counts the particles that ran and resets
 * the draw state when all did.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

/* Retail callers also pass the frame count in r5; pair_table_second_word ignores it. It returns
 * the entry's delay word (a value, not an address), so it is declared u32. */

void ship_smoke_particle_task(ShipSmokeParticleTaskTask *task)
{
    ShipSmokeParticleTaskData *d;
    ShipSmokeParticleTaskTask *parent_task;
    ShipSmokeParticleTaskObject *o;
    ShipSmokeParticleTaskObject *p;
    ShipSmokeParticleTaskPayload *a;
    ShipSmokeParticleTaskParentPayload *b;

    o = task->object;
    d = (ShipSmokeParticleTaskData *)HOST(((ShipSmokeParticleTaskController *)HOST(o->controller))->data);
    a = (ShipSmokeParticleTaskPayload *)HOST(o->payload);
    parent_task = task->parent;
    b = 0;
    if (task->flags & 0x20) {
        task->state = 255;
    } else if (parent_task->flags & 0x40) {
        if (task->state == 3) {
            task->state = 5;
        } else {
            task->state = 255;
        }
    } else {
        p = parent_task->object;
        b = (ShipSmokeParticleTaskParentPayload *)HOST(p->payload);
    }

    switch (task->state) {
    case 0:
        task->byte_1b = 251;
        o->word_100 = p->word_100;
        o->half_176 = p->half_176;
        task->state = 6;
    case 6:
        memcpy(a->matrix, b->matrix, 64);
        a->position = o->position;
        o->offset = p->offset;
        o->vector_20c = p->vector_20c;
        if (b->mode == 3) {
            a->orientation = p->orientation;
        }
        o->scale = p->scale;
        o->blend = p->blend;
        a->radius_delta = (b->radius_factor - 1.0f) * a->radius;
        {
            f32 variation = d->variation;

            if (variation >= 0.001f) {
                f32 fraction = (f32)(s32)game_rand() * (1.0f / 32768.0f);
                f32 factor = (variation - 1.0f) * fraction + 1.0f;

                o->scale.x *= factor;
                o->scale.y *= factor;
                o->scale.z *= factor;
                a->radius *= factor;
            }
        }
        if (b->fade_in > 0) {
            o->blend.fade = -1.0f;
        } else {
            o->blend.fade = 0.0f;
        }
        o->delay = d->delay;
        if (d->random_angle) {
            o->orientation.z = (s32)(65536.0f * ((f32)(s32)game_rand() * (1.0f / 32768.0f)));
        } else {
            o->orientation.z = (s32)(182.04444885253906f * d->angle);
        }
        if (p->resource_e8) {
            o->resource_e8 = p->resource_e8;
            o->resource_progress = 0;
            o->resource_rate = p->resource_rate;
            o->resource_state = 1;
        }
        if (p->resource_ec) {
            o->resource_ec = p->resource_ec;
        }
        task->state = 1;
    case 1:
        if (d->refresh <= -1) {
            memcpy(a->matrix, b->matrix, 64);
            o->offset = p->offset;
            o->vector_20c = p->vector_20c;
            if (b->mode == 3) {
                a->orientation = p->orientation;
            }
        }
        if (a->tick < b->fade_in) {
            o->blend.fade = b->fade_in_step * (f32)a->tick + -1.0f;
        } else if (a->tick == b->fade_in) {
            o->blend.fade = 0;
        } else if (a->tick > b->duration - b->fade_out) {
            o->blend.fade = b->fade_out_step * (f32)(b->duration - a->tick) + -1.0f;
        } else if (a->tick == b->duration) {
            o->blend.fade = -1.0f;
        }
        if ((p->relation ? ((ShipSmokeParticleTaskRelation *)HOST(p->relation))->mode : 1) == 0) {
            if (o->position_mode == 0) {
                Vec3f local = a->position;

                if (d->scale_local) {
                    local.x *= d->local_x;
                    local.z *= d->local_z;
                }
                render_matrix_transform_point(a->matrix, &local, &o->position);
                o->position.x += o->offset.x;
                o->position.y += o->offset.y;
                o->position.z += o->offset.z;
            }
            if (o->delay == 0) {
                ship_smoke_draw_particle(o, p);
            }
        }
        {
            Vec3f pivot = ship_smoke_pivot;
            int result = 0;
            f32 step;
            s32 angle;

            a->position.y = a->speed * b->vertical_factor + a->position.y;
            step = a->speed * b->radial_factor;
            if (__fabs(step) >= (double)0.001f) {
                if (d->mode == 0 || d->mode == 4) {
                    result = ((int (*)(Vec3f *, Vec3f *, s32, f32))point_push_from_centre)(&a->position, &pivot, 0, step);
                } else {
                    pivot.y = a->position.y;
                    result = ((int (*)(Vec3f *, Vec3f *, s32, f32))point_push_from_centre)(&a->position, &pivot, 1, step);
                }
            }
            a->speed += a->acceleration;
            angle = a->angular_speed;
            if ((angle != 0 || b->angular_accel != 0) && result) {
                rotate_point_xz_about(&a->position, &pivot, angle);
                a->rotation -= a->angular_speed;
                a->angular_speed += b->angular_accel;
            }
        }
        o->scale.x += p->scale_delta.x;
        o->scale.y += p->scale_delta.y;
        o->scale.z += p->scale_delta.z;
        a->radius += a->radius_delta;
        if (o->scale.x < 0) {
            o->scale.x = 0;
        }
        if (o->scale.y < 0) {
            o->scale.y = 0;
        }
        if (o->scale.z < 0) {
            o->scale.z = 0;
        }
        if (!o->scale.x && !o->scale.y && !o->scale.z) {
            task->state = 4;
            break;
        }
        if ((b->flags & 4) && o->delay == 0) {
            if (a->frame_delay == 0 && a->frame < b->frame_count) {
                ++a->frame;
                if (a->frame == b->frame_count && (b->flags & 1)) {
                    a->frame = 0;
                }
                if (a->frame < b->frame_count) {
                    a->frame_delay =
                        (s16)(u32)((u32 (*)(void *, int, s32))pair_table_second_word)(HOST(b->frames), a->frame, b->frame_count) - 1;
                }
            } else if (a->frame != b->frame_count) {
                --a->frame_delay;
            }
            if (a->frame == b->frame_count && a->frame > 0) {
                a->frame = b->frame_count - 1;
            }
        }
        if (a->tick == b->duration) {
            if (parent_task->state != 1) {
                task->state = 4;
                break;
            }
            task->state = 2;
            break;
        }
        if (o->delay == 0) {
            ++a->tick;
        } else {
            --o->delay;
        }
        break;
    case 4:
        if (a) {
            arena_free_list0(a);
        }
        o->list = 0;
        o->payload = 0;
        o->pending = 0;
        task->state = 3;
        break;
    case 2:
        slot_list_clear_slot(LIST(p), o->slot);
    case 255:
        if (a) {
            arena_free_list0(a);
        }
        o->list = 0;
        o->payload = 0;
        o->pending = 0;
        task->state = 5;
    case 5:
        route_task_release(task);
        break;
    case 254:
        break;
    default:
        if (parent_task->state == 1) {
            slot_list_clear_slot(LIST(p), o->slot);
            task->state = 5;
        }
        break;
    }
    if (b && task->state != 5) {
        ++p->completed;
    }
    if (b && p->completed == LIST(p)->count && (b->flags & 2)) {
        draw_context_pop(0);
    }
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x8014B09C: place and draw one eff_smoke3 particle --- */

/*
 * Departure from the decomp: the particle and its emitter are actors (0x270-byte payloads) at retail layout, so
 * the particle's texture list (+0x100) and particle record (+0x260) slots and the
 * emitter's particle record slot (+0x260) hold guest addresses (guest.h), read
 * through HOST(); the decomp's 8-byte pointer at +0x100 moved +0x20C..+0x260. The
 * emitter's particle record (ship_particle_emitter_setup_record's 0x108-byte block) keeps its retail layout,
 * so its frame table (+0x2C) is a guest address and its fields after it stay put. The
 * particle's 0x80-byte record has no pointers: its +0x34, which the decomp declares
 * `void *` and only hands to pair_table_first_word as the entry index, is the particle's s32
 * frame (ship_smoke_particle_task), so it is an s32 here and in the pair_table_first_word prototype. The
 * texture list's +0x04 is its u32 count.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Shifts the particle's rotation word +0x4C by the emitter's scale times the tick,
 * then places it by the emitter's mode (0 default angles, 1/2 through the offset and
 * axis transforms, 3 the record's own angles, 4 facing the target) and either draws it
 * as a billboard (flag 2: size, frame from the frame table, alpha from the blend and
 * fade, ship_smoke_billboard) when it has textures, or as a model (effect_object_draw_offset with the frame's
 * texture and the list count). Restores the rotation word.
 */

void ship_smoke_draw_particle(ShipSmokeDrawParticleObject *self, ShipSmokeDrawParticleOther *other)
{
    s32 origin;
    ShipSmokeDrawParticleState *state;
    ShipSmokeDrawParticleConfig *config;
    s32 offset;
    ShipSmokeDrawParticleWords vector;
    ShipSmokeDrawParticleWords second;
    ShipSmokeDrawParticleWords third;
    ShipSmokeDrawParticleWords fourth;
    u32 resource;
    ShipSmokeDrawParticleInput *input;

    state = (ShipSmokeDrawParticleState *)HOST(other->state_260);
    config = (ShipSmokeDrawParticleConfig *)HOST(self->config_260);
    origin = *(s32 *)&self->position_44.z;
    offset = origin + state->scale_38 * config->half_30;
    if (state->flags_00 & 2) {
        if (self->resource_100 == 0) {
            goto done;
        }
        input = &state->input_40;
        input->x_00 = self->f_50;
        input->y_04 = self->f_54;
        input->index_08 = pair_table_first_word(HOST(state->table_2C), config->table_34, state->count_28);
        input->alpha_14 = (s32)(255.0f * (1.0f + self->level_1C));
        input->alpha_14 = (s32)((f32)input->alpha_14 * state->fade_3C);
        switch (state->mode_1A) {
        case 0:
        default:
            *(u32 *)&self->position_44.x = live_camera.rotation_x;
            *(u32 *)&self->position_44.y = live_camera.rotation_y;
            if (skies_facing_on) { /* photo mode */
                skies_facing_taken(SKIES_FACING_CAMERA);
            }
            *(s32 *)&self->position_44.z = offset;
            break;
        case 1:
            render_matrix_push();
            light_bank1_to_view_space();
            light_bank2_to_view_space();
            vector.z = 0;
            vector.y = config->word_10;
            vector.x = state->word_10;
            render_matrix_set_identity(0);
            render_matrix_current_rotate_euler(&self->offset_20C, 0);
            render_matrix_current_rotate_euler(&vector, 0);
            matrix_rotation_angles_yxz(0, &self->position_44);
            *(s32 *)&self->position_44.z += offset;
            render_matrix_pop();
            break;
        case 2:
            render_matrix_push();
            light_bank1_to_view_space();
            light_bank2_to_view_space();
            second.z = 0;
            second.x = 0;
            second.y = config->word_10;
            render_matrix_set_identity(0);
            render_matrix_current_rotate_euler(&self->offset_20C, 0);
            render_matrix_current_rotate_euler(&second, 0);
            matrix_rotation_angles_yxz(0, &self->position_44);
            *(s32 *)&self->position_44.z += offset;
            render_matrix_pop();
            break;
        case 3:
            self->position_44 = config->vector_18;
            *(s32 *)&self->position_44.z += offset;
            break;
        case 4:
            render_matrix_push();
            light_bank1_to_view_space();
            light_bank2_to_view_space();
            render_matrix_set_identity(0);
            render_matrix_current_translate(&self->target_24C);
            render_matrix_current_rotate_euler(&self->offset_20C, 0);
            effect_rotation_from_points(&self->origin_38, &self->target_24C, &self->position_44, 0, 2);
            *(u32 *)&self->position_44.x = state->word_10;
            *(s32 *)&self->position_44.z = offset;
            render_matrix_pop();
            break;
        }
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        render_matrix_current_translate(&self->origin_38);
        render_matrix_current_rotate_euler(&self->position_44, 1);
        ship_smoke_billboard(input);
        render_matrix_pop();
        goto done;
    }
    switch (state->mode_1A) {
    case 0:
    default:
        *(u32 *)&self->position_44.x = live_camera.rotation_x;
        *(u32 *)&self->position_44.y = live_camera.rotation_y;
        if (skies_facing_on) { /* photo mode */
            skies_facing_taken(SKIES_FACING_CAMERA);
        }
        *(s32 *)&self->position_44.z = offset;
        break;
    case 1:
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        third.z = 0;
        third.y = config->word_10;
        third.x = state->word_10;
        render_matrix_set_identity(0);
        render_matrix_current_rotate_euler(&self->offset_20C, 0);
        render_matrix_current_rotate_euler(&third, 0);
        matrix_rotation_angles_yxz(0, &self->position_44);
        *(s32 *)&self->position_44.z += offset;
        render_matrix_pop();
        break;
    case 2:
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        fourth.z = 0;
        fourth.x = 0;
        fourth.y = config->word_10;
        render_matrix_set_identity(0);
        render_matrix_current_rotate_euler(&self->offset_20C, 0);
        render_matrix_current_rotate_euler(&fourth, 0);
        matrix_rotation_angles_yxz(0, &self->position_44);
        *(s32 *)&self->position_44.z += offset;
        render_matrix_pop();
        break;
    case 3:
        *(u32 *)&self->position_44.x = *(u32 *)&config->vector_18.x;
        *(u32 *)&self->position_44.y = *(u32 *)&config->vector_18.y;
        *(s32 *)&self->position_44.z = *(s32 *)&config->vector_18.z + offset;
        break;
    case 4:
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        render_matrix_set_identity(0);
        render_matrix_current_translate(&self->target_24C);
        render_matrix_current_rotate_euler(&self->offset_20C, 0);
        effect_rotation_from_points(&self->origin_38, &self->target_24C, &self->position_44, 0, 2);
        *(u32 *)&self->position_44.x = state->word_10;
        *(s32 *)&self->position_44.z = offset;
        render_matrix_pop();
        break;
    }
    if (self->resource_100 != 0) {
        resource = ((ShipSmokeDrawParticleResource *)HOST(self->resource_100))->handle_04;
    } else {
        resource = 0;
    }
    if (state->table_2C != 0) {
        effect_object_draw_offset(self, pair_table_first_word(HOST(state->table_2C), config->table_34, state->count_28), resource);
    } else {
        effect_object_draw_offset(self, 0, resource);
    }
done:
    *(s32 *)&self->position_44.z = origin;
}

/* --- 0x8014B510: eff_smoke3 billboard --- */

/*
 * Departure from the decomp: the draw input is the eff_smoke3 particle record's +0x40 block
 * (ship_smoke_draw_particle), at retail layout, so its texture list word (+0x1C) holds a guest
 * address, read with HOST(); the decomp's pointer sat at host +0x20. The quad colour
 * is built byte by byte in retail order (alpha, red, green, blue) and drawn as one
 * word, the packed ARGB value of those bytes (as in effect_quad_draw_input).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009.
 */

/*
 * ship_smoke_billboard: draws a screen-space effect billboard from its draw input.
 *
 * Game: the eff_smoke3 smoke particles (ship_smoke_draw_particle's records).
 * In: the draw input, the particle record's +0x40 block (colour bytes alpha, red, green,
 *   blue; texture list word +0x1C, a guest address).
 * Out: nothing.
 * Side effects: binds the texture and draws a quad in the colour's packed ARGB word.
 * Confirmed: read from code; made an override in PR #23, the first round of the colour hunt
 *   (the development notes).
 */
void ship_smoke_billboard(ShipSmokeBillboardInput *input) {
    f32 x;
    f32 y;
    u8 first_color;
    ShipSmokeBillboardColor color;
    ShipSmokeBillboardVertex matrix[4];

    x = 0.5f * input->x_000;
    y = 0.5f * input->y_004;
    first_color = input->color_014[0];
    color.bytes[0] = first_color;
    if (input->color_type_010 != 0) {
        color.bytes[1] = input->color_014[1];
        color.bytes[2] = input->color_014[2];
        color.bytes[3] = input->color_014[3];
    } else {
        color.bytes[3] = 0xff;
        color.bytes[2] = 0xff;
        color.bytes[1] = 0xff;
    }

    if (input->color_scale_00c != 0) {
        f32 scale = 0.003921569f * (f32)first_color;
        color.bytes[1] = (u8)((f32)color.bytes[1] * scale);
        color.bytes[2] = (u8)((f32)color.bytes[2] * scale);
        color.bytes[3] = (u8)((f32)color.bytes[3] * scale);
    }
    /* skies: the word the vertices take is the packed ARGB value of the bytes. */
    color.word = (u32)color.bytes[0] << 24 | (u32)color.bytes[1] << 16 | (u32)color.bytes[2] << 8 | color.bytes[3];

    if (input->entry_01c != 0) {
        ShipSmokeBillboardEntry *entry = (ShipSmokeBillboardEntry *)HOST(input->entry_01c);
        s16 index = input->index_008;
        if (entry->count_004 <= index) {
            index = entry->count_004 - 1;
        }
        render_texture_bind_current_list(index);

        {
            f32 tex_coord = 1.0f;
            f32 base_coord = 0.0f;
            matrix[3].x = x;
            matrix[2].x = x;
            x *= -1.0f;
            matrix[2].y = y;
            matrix[0].y = y;
            y *= -1.0f;
            matrix[2].t = base_coord;
            matrix[0].t = base_coord;
            matrix[1].s = base_coord;
            matrix[0].s = base_coord;
            matrix[3].t = tex_coord;
            matrix[1].t = tex_coord;
            matrix[3].s = tex_coord;
            matrix[2].s = tex_coord;
            matrix[1].z = base_coord;
            matrix[3].z = base_coord;
            matrix[2].z = base_coord;
            matrix[0].z = base_coord;
            matrix[1].x = x;
            matrix[0].x = x;
            matrix[1].y = y;
            matrix[3].y = y;
            matrix[3].color = color.word;
            matrix[2].color = color.word;
            matrix[1].color = color.word;
            matrix[0].color = color.word;
        }
        primitive_textured_strip_3d(matrix, 4, 1);
    }
}
