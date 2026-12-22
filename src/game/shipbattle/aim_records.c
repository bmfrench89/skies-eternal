/*
 * aim_records: aim angles between effect samples, and record tables..
 */

#include "route_owner.h"
#include "guest.h"
#include "ship_route.h"
#include "display_control.h"
#include "task.h"
#include "crew_entry.h"
#include "vec3f.h"
#include "field_actor.h"

typedef signed int s32;
typedef unsigned char u8;
typedef float f32;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef double f64;
typedef unsigned int skies_size_t;
typedef signed short s16;

typedef struct ShipAimRelativeAnglesPose {
    f32 x;
    f32 y;
    f32 z;
    s32 angle_x;
    s32 angle_y;
    s32 angle_z;
    u8 pad_18[0x0C];
} ShipAimRelativeAnglesPose;

typedef f32 ShipAimRelativeAnglesMatrix[4][4];

typedef struct ShipDirectionNegatedSubmitBasis {
    float field_00;
    float field_04;
    float field_08;
    u8 pad_0C[0x18];
} ShipDirectionNegatedSubmitBasis;

typedef struct ShipContextBuildMatrixData {
    u8 pad_000[0x44];
    f32 field_044;
    f32 field_048;
    f32 field_04c;
    f32 field_050;
    f32 field_054;
    f32 field_058;
} ShipContextBuildMatrixData;

typedef struct ShipContextBuildMatrixContext {
    u8 pad_000[0x38];
    f32 position[3];
    s32 rotation[3];
    u8 pad_050[0x178];
    unsigned int data_1c8 /* guest address: ShipContextBuildMatrixData * */;
} ShipContextBuildMatrixContext;

typedef struct ShipContextApplyPositionRotationTransform {
    u8 pad_00[0x38];
    float position_38[3];
    int rotation_44[3];
} ShipContextApplyPositionRotationTransform;

typedef struct Vec3i {
    s32 x;
    s32 y;
    s32 z;
} Vec3i;

typedef struct ShipActorSampleAnimationIntoDefaults {
    Vec3f extra;
    Vec3f position;
    Vec3i rotation;
} ShipActorSampleAnimationIntoDefaults;

typedef struct ShipActorDrawAnimatedFloatState {
    u8 pad_00[4];
    u32 count_04;
} ShipActorDrawAnimatedFloatState;

typedef struct ShipActorDrawAnimatedContext {
    u8 pad_000[0x1C];
    f32 threshold_01C;
    u8 pad_020[0xE4 - 0x20];
    u32 resource_0E4;
    GuestPtr float_state_0E8;
    GuestPtr value_0EC;
    u8 pad_0F0[0x100 - 0xF0];
    GuestPtr value_100;
    u8 pad_104[0x176 - 0x104];
    u16 id_176;
    u8 pad_178[0x184 - 0x178];
    s32 mode_184;
    u8 pad_188[0x18C - 0x188];
    f32 frame_18C;
    f32 step_190;
    u8 pad_194[4];
    s32 wrapped_198;
} ShipActorDrawAnimatedContext;

typedef struct ShipBoardMarkRangeLanesRange {
    u8 pad_00[0x54];
    s8 cells_54[0x4C];
    s32 lo_A0;
    s32 hi_A4;
} ShipBoardMarkRangeLanesRange;

typedef struct ShipBoardMarkRangeLanesBoard {
    u8 pad_00[0x38];
    ShipBoardMarkRangeLanesRange first_38;
    ShipBoardMarkRangeLanesRange second_E0;
} ShipBoardMarkRangeLanesBoard;

typedef struct ShipBoardMarkRangeLanesEntry {
    u8 pad_00[0x618C];
    s32 x_618C;
    s32 y_6190;
    u8 pad_6194[0x6CCC - 0x6194];
    s32 x2_6CCC;
    s32 y2_6CD0;
    u8 pad_6CD4[0x8454 - 0x6CD4];
    u8 flags_8454[4];
    u8 pad_8458[0x8468 - 0x8458];
} ShipBoardMarkRangeLanesEntry;

typedef struct ShipBoardMarkRangeLanesZone {
    ShipBoardMarkRangeLanesEntry entries_00[4];
    u8 pad_211A0[4];
} ShipBoardMarkRangeLanesZone;

typedef struct VecAngles {
    float position[3];
    int angle[3];
} VecAngles;

typedef struct ShipLaneSampleWithFacingBasis {
    float position[3];
    u8 tail_0C[0x18];
} ShipLaneSampleWithFacingBasis;

typedef struct Vec3 {
    float value[3];
} Vec3;

typedef struct ShipLaneTableSampleOutput {
    f32 x;
    f32 y;
    f32 z;
    s32 angle_x;
    s32 angle_y;
    s32 angle_z;
} ShipLaneTableSampleOutput;

typedef struct ShipLaneSamplesForRouteSample {
    f32 x;
    f32 y;
    f32 z;
    s32 angle_x;
    s32 angle_y;
    s32 angle_z;
    Vec3f extra_18;
} ShipLaneSamplesForRouteSample;

typedef struct ShipLaneSamplesForRouteLane {
    ShipLaneTableSampleOutput entries_0000[1411];
    u8 pad_8448[0x10];
    s32 count_8458;
    s32 before_845C;
    s32 after_8460;
    s32 total_8464;
} ShipLaneSamplesForRouteLane;

typedef struct ShipLaneSamplesForRouteTrack {
    ShipLaneSamplesForRouteLane lanes_00000[4];
    s32 pad_211A0;
} ShipLaneSamplesForRouteTrack;

typedef struct ShipLaneSamplesForRouteTable {
    ShipLaneSamplesForRouteTrack tracks_00000[2];
    s32 ready_42348;
} ShipLaneSamplesForRouteTable;

typedef struct ShipLaneSamplesForRouteParams {
    s32 count_00;
    s32 values_04[15];
} ShipLaneSamplesForRouteParams;

typedef struct ShipLaneSamplesForRouteSource {
    u8 pad_00[0x10];
    unsigned int params_10 /* guest address: ShipLaneSamplesForRouteParams * */;
} ShipLaneSamplesForRouteSource;

typedef struct Matrix34 {
    f32 m[4][4];
} Matrix34;

typedef struct ShipRouteAnimationSampleAnim {
    char pad_00[4];
    u32 frame_count;
    u16 flags;
} ShipRouteAnimationSampleAnim;

typedef struct ShipRouteAnimationSampleTransform {
    char pad_00[0x44];
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    f32 rot_x;
    f32 rot_y;
    f32 rot_z;
} ShipRouteAnimationSampleTransform;

typedef struct ShipRouteAnimationSampleState {
    char pad_000[0xE8];
    GuestPtr anim;
    char pad_0EC[0xDC];
    GuestPtr transform;
} ShipRouteAnimationSampleState;

typedef struct ShipEmitterArmState {
    s32 active;
    char pad_4[0x10];
    Vec3f position;
    s32 words[3];
} ShipEmitterArmState;

typedef struct ShipStateHeaderClearState {
    s32 field_00;
    s16 field_04;
    s16 field_06;
} ShipStateHeaderClearState;

typedef struct ShipDisplayControlRunEmitterOutput {
    int field_00;
    int field_04;
    s16 flags_08;
    s16 field_0a;
    s16 field_0c;
    s16 field_0e;
    int field_10;
} ShipDisplayControlRunEmitterOutput;

typedef struct ShipDisplayControlRunEmitterRecord {
    int field_00;
    int field_04;
    char pad_08[4];
    int field_0c;
    int field_10;
} ShipDisplayControlRunEmitterRecord;

typedef struct ShipDisplayControlRunEmitterNested {
    char pad_000[0x1ef];
    s8 field_1ef;
    char pad_1f0[0x40];
    u16 field_230;
} ShipDisplayControlRunEmitterNested;

typedef struct ShipDisplaySlotSetTargetState {
    u32 flags;
    char pad_04[0xe];
    s16 field_12;
    int field_14;
    char pad_18[0x10];
    int field_28;
    int field_2c;
    char pad_30[0x4];
    int field_34;
    char pad_38[0x1b6];
    s16 field_1ee;
} ShipDisplaySlotSetTargetState;

typedef struct ShipDisplaySlotFlashOrRemoveBitsState {
    u32 flags;
    char pad_04[0x38];
    u16 field_3c;
    u16 field_3e;
    u16 field_40;
    char pad_42[0x2a];
    u16 field_6c;
} ShipDisplaySlotFlashOrRemoveBitsState;

typedef struct ShipDisplaySlotAddStatusState {
    u32 flags;
    char pad_04[0x38];
    u16 field_3c;
    u16 field_3e;
} ShipDisplaySlotAddStatusState;

typedef struct ShipDisplaySlotStartFadeState {
    u32 flags;
    int field_04;
    char pad_08[0x3c];
    s16 field_44;
    s16 field_46;
    s16 field_48;
    char pad_4a[0x24];
    s16 field_6e;
} ShipDisplaySlotStartFadeState;

typedef struct ShipDisplaySlotSetModeState {
    u32 flags;
    char pad_04[0x0e];
    s16 field_12;
} ShipDisplaySlotSetModeState;

typedef struct ShipDisplaySlotHideState {
    u32 flags;
    int field_04;
    char pad_08[0x34];
    s16 field_3c;
    s16 field_3e;
} ShipDisplaySlotHideState;

typedef struct ShipDisplaySlotShowState {
    char pad_00[0x4];
    int field_04;
    char pad_08[0x66];
    s16 field_6e;
} ShipDisplaySlotShowState;

_Static_assert(__builtin_offsetof(ShipActorDrawAnimatedContext, resource_0E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(ShipActorDrawAnimatedContext, float_state_0E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ShipActorDrawAnimatedContext, value_0EC) == 0x0EC, "actor secondary slot is retail +0xEC");
_Static_assert(__builtin_offsetof(ShipActorDrawAnimatedContext, value_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(ShipActorDrawAnimatedContext, wrapped_198) == 0x198, "actor +0x198 keeps its retail offset");
_Static_assert(sizeof(ShipActorDrawAnimatedContext) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipRouteAnimationSampleTransform, pos_x) == 0x44, "record position is retail +0x44");
_Static_assert(__builtin_offsetof(ShipRouteAnimationSampleState, anim) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ShipRouteAnimationSampleState, transform) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(ShipRouteAnimationSampleState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipDisplayControlRunEmitterNested, field_1ef) == 0x1EF, "actor +0x1EF keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipDisplayControlRunEmitterNested, field_230) == 0x230, "actor +0x230 keeps its retail offset");
_Static_assert(sizeof(ShipDisplayControlRunEmitterNested) <= 0x270, "the actor payload is 0x270 bytes");

extern ShipActorSampleAnimationIntoDefaults ship_animation_sample_defaults;
extern char ship_id_range_full_message[];
extern char ship_entry_not_found_message[];
extern ShipRoute ship_live_route_table[];
extern char ship_diagnostic_buffer[];
extern ShipDisplaySlotSetTargetState *ship_display_slots[];
extern CrewEntry ship_crew_entries[];
extern ShipRoute ship_route_table[];
extern u32 angle_undefined_flags[];
extern s32 ship_round_phase;
extern s32 ship_round_start_clock;
extern s8 *ship_channel_flags;
extern char *ship_lane_table;
extern char *ship_first_diagnostic;
extern int ship_route_sources_applied;
extern void *ship_route_pending_values[];
extern int ship_next_id_range;
extern int ship_crew_entry_count;
extern ShipRoute *ship_selected_route;
extern int ship_rule_turn;
extern f32 ship_battle_clock;

extern double __fabs(double value);
extern void *field_index_spawned_object(u32 key);
extern u32 ship_resource_name_prefix_class(void *data);
extern void ship_record_init(void *self, u32 id, s32 value);
extern void ship_camera_push_pose_history(void* destination, void* source, void* context);
extern void ship_route_owner_effect_slot(SkiesRouteEffect *state, s32 index, u32 value, void *resource);
extern void draw_context_pop(int destination);
extern int debug_print_compiled_out(const char *format, ...);
extern void arena_free_list0_clone(void* handle);
extern void *arena_allocate_counted_flagged_list0(int heap, int size);
extern void model_draw_with_staged_command(int identifier, u32 resource);
extern void route_object_push_draw_context(void *context);
extern void model_draw_with_motions(int kind, u32 resource, f32 amount, void *value0, void *value1);
extern void actor_switch_motion(s32 target, FieldActor *route, f32 phase);
extern u32 motion_sample_first_node(void *animation, Vec3f *position, Vec3i *rotation, Vec3f *extra, f32 frame);
extern int fn_8025CB24(char *destination, const char *format, ...);
extern double fn_802629B0(double y, double x);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern f32 math_signed_sqrt(double value);
extern void render_matrix_transform_point(f32 (*matrix)[4], Vec3f *in, Vec3f *out);
extern void render_matrix_copy_current_out(void *destination);
extern void render_matrix_get_translation(void *source, f32 *output);
extern void render_matrix_multiply(int destination, void *source);
extern void render_matrix_rotate_yxz(void *matrix, s32 x, s32 y, s32 z);
extern float vector_length(SkiesDisplayVec *vector);
extern void render_matrix_copy(void *destination, void *source);
extern void render_matrix_translate(void *matrix, f32 x, f32 y, f32 z);
extern void render_matrix_set_identity(f32 (*matrix)[4]);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void render_setup_empty_stub(void *context_data);
extern void render_texture_select_list(void *resource);
extern void *memcpy(void *dest, const void *src, skies_size_t count);
extern void *memset(void *dest, int value, skies_size_t count);

void ship_aim_relative_angles(s32 target, s32 index, s32 *yaw_out, s32 *pitch_out, f32 value);
float ship_direction_negated_submit(void *first, void *second, float first_angle, float second_angle);
void ship_route_owner_register(s32 index, void *primary, void *secondary, void *callback);
int ship_id_range_reserve_30(void);
int ship_entry_index_by_id(int identifier);
void ship_context_build_matrix(void *matrix, ShipContextBuildMatrixContext *context, f32 *position_offset, s32 *rotation_offset, void *out_matrix);
void ship_context_apply_position_rotation(void *context, ShipContextApplyPositionRotationTransform *transform);
void ship_actor_sample_animation_into(void *object, void *transform);
void ship_actor_draw_static(FieldActor *context, void *nested);
void ship_actor_draw_animated(ShipActorDrawAnimatedContext *context, void *nested);
void ship_entry_register_value(int id, void *value);
void ship_combine_channel_flags(int channel);
void ship_board_mark_range_lanes(s32 index);
void ship_camera_forward_pose_history(void* destination, void* source, void* context);
void ship_diagnostic_record(char *format, int first, int second);
void ship_diagnostic_format(char *message, int value);
void ship_resource_hook_loaded_empty(void);
void ship_resource_hook_missing_empty(void);
void ship_lane_sample_with_facing(VecAngles *transform, int index, double progress);
void ship_lane_table_sample(ShipLaneTableSampleOutput *out, s32 index, f32 value);
void ship_motion_channel_retarget(u8 *base, s32 channel, s32 reference, s32 slot);
void ship_lane_samples_for_route(ShipLaneSamplesForRouteTable *table, s32 track, s32 lane_index, FieldActor *route, s32 unused, s32 count);
void ship_grid_store_four_bytes(int row_index, int column_index, int first_wide, int second_wide, int third_wide, int fourth_wide);
void ship_table_record_copy_to_live(int table_index, int record_index);
s32 ship_route_animation_sample(ShipLaneTableSampleOutput *out, ShipRouteAnimationSampleState *state, f64 frame);
void direction_to_masked_rotation(s32 rotation[3], const Vec3f *vector);
void ship_emitter_arm(ShipEmitterArmState *state, Vec3f *position, s32 *words);
void ship_state_header_clear(ShipStateHeaderClearState *state);
void ship_display_control_run_emitter(SkiesEmitterState *state);
void ship_display_control_configure_emitter( SkiesEmitterState *state, void *output, int index, int value_3c, int value_40, int records, void *owner );
void ship_emitter_free(void* handle);
void *ship_emitter_allocate(void);
void ship_display_slot_set_target(int slot, int value);
void ship_display_slot_flash_or_remove_bits(int slot, int mask_wide, int mode);
void ship_display_slot_add_status(int slot, int value_wide);
void ship_display_slot_start_fade(int slot, int mode_wide, int value_a_wide, int value_b_wide);
void ship_display_slot_set_mode(int slot, int value);
void ship_display_slot_hide(int slot);
void ship_display_slot_show(int slot);

/* --- 0x80156768: relative aim angles between two effect samples --- */

/*
 * Departure from the decomp: the route owners route_owners have one host layout (route_owner.h). The
 * decomp's view read the mean ship offset at +0x5F4 (its retail offset), where
 * ship_party_average_position's host view wrote +0x614; the host keeps it at owner->offset (host
 * +0x7D8), which the override reads instead.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010 (private payloads).
 *
 * Offsets owner `index`'s sample by its mean offset rotated into the sample's frame,
 * computes the rotation along the delta between it and target's sample (direction_to_masked_rotation)
 * and writes the rotation's yaw relative to each sample, wrapped to s16, to the two
 * outputs. Retail leaves direction_to_masked_rotation's r3 as a result no caller reads; this
 * returned that register until tools/port/voidresult.py flagged it (2026-11-16).
 */

void ship_aim_relative_angles(s32 target, s32 index, s32 *yaw_out, s32 *pitch_out, f32 value)
{
    ShipAimRelativeAnglesMatrix matrix;
    ShipAimRelativeAnglesPose source;
    ShipAimRelativeAnglesPose destination;
    Vec3f delta;
    s32 rotation[3];
    Vec3f offset;
    SkiesRouteOwner *object;
    s32 difference;

    object = route_owners[index];
    ship_lane_table_sample(&source, index, value);
    ((void (*)(ShipAimRelativeAnglesMatrix))render_matrix_set_identity)(matrix);
    ((void (*)(ShipAimRelativeAnglesMatrix, s32, s32, s32))render_matrix_rotate_yxz)(matrix, source.angle_x, source.angle_y, source.angle_z);
    ((void (*)(ShipAimRelativeAnglesMatrix, Vec3f *, Vec3f *))render_matrix_transform_point)(matrix, (Vec3f *)&object->offset, &offset);
    source.x += offset.x;
    source.y += offset.y;
    source.z += offset.z;
    ship_lane_table_sample(&destination, target, value);
    delta.x = source.x - destination.x;
    delta.y = 0.0f;
    delta.z = source.z - destination.z;
    delta.x = -delta.x;
    delta.y = -delta.y;
    delta.z = -delta.z;
    direction_to_masked_rotation(rotation, &delta);
    if (yaw_out != 0) {
        difference = (rotation[1] - destination.angle_y) & 0xFFFF;
        if (difference >= 0x8000) {
            difference = -(0x10000 - difference);
        }
        *yaw_out = difference;
    }
    if (pitch_out != 0) {
        difference = (rotation[1] - source.angle_y) & 0xFFFF;
        if (difference >= 0x8000) {
            difference = -(0x10000 - difference);
        }
        *pitch_out = difference;
    }
}

/* --- 0x801568F8: derive a negated direction from two bases and submit it --- */

/*
 * ship_direction_negated_submit: the level distance between two ship lane points.
 *
 * Game: samples the lane table at two (lane, angle) pairs, takes the horizontal difference
 *   (y is a constant) and returns its length; the ship battle reads it as a distance
 *   (ship_actors.c, the effect placement at lbl_8034A810/lbl_8034A814).
 * In: first and second lane, first and second angle.
 * Out: the length of the difference (vector_length).
 * Side effects: none.
 * Confirmed: retail's last act is the call to vector_length, whose f1 is left as the result,
 *   and the caller stores it as a distance. The copy was declared void (with vector_length
 *   declared void) and returned it only while the host compiler left s0 alone; it returns it
 *   outright since the function trace build (the development notes, "Host runtime and
 *   aurora"; 2026-11-16). Read from code; not traced in a run.
 */
float ship_direction_negated_submit(void *first, void *second, float first_angle,
                 float second_angle)
{
    ShipDirectionNegatedSubmitBasis first_basis;
    ShipDirectionNegatedSubmitBasis second_basis;
    SkiesDisplayVec vector;

    ((void (*)(ShipDirectionNegatedSubmitBasis *, void *, float))ship_lane_table_sample)(&first_basis, second, first_angle);
    ((void (*)(ShipDirectionNegatedSubmitBasis *, void *, float))ship_lane_table_sample)(&second_basis, first, second_angle);

    vector.x = first_basis.field_00 - second_basis.field_00;
    vector.y = 0.0f;
    vector.z = first_basis.field_08 - second_basis.field_08;
    vector.x = -vector.x;
    vector.y = -vector.y;
    vector.z = -vector.z;
    return vector_length(&vector);
}

/* --- 0x80156994: register a route owner --- */

/*
 * Departure from the decomp: the route owners
 * route_owners have one host layout (route_owner.h). The decomp's view
 * `{resource; primary; callback; u32 value; secondary}` compiles, by alignment, to the
 * shared layout's first five fields; the override stores them through it, with the
 * callback converted to the function pointer ship_owner_update_frame calls. It passes the effect
 * slot as &owner->effect (host +0x7E8) instead of the raw retail offset `+ 0x604`, and
 * declares ship_route_owner_effect_slot with its override's parameter types.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010 (private payloads).
 *
 * Resolves the primary's id (+0x17A) to its task (field_index_spawned_object), stores the task, the
 * primary, the callback, the primary's value (ship_resource_name_prefix_class) and the secondary in owner
 * `index`, binds the secondary to the id (ship_record_init) and sets up the owner's effect
 * slot (ship_route_owner_effect_slot).
 */

void ship_route_owner_register(s32 index, void *primary, void *secondary, void *callback)
{
    void *resource = field_index_spawned_object(*(u16 *)((u8 *)primary + 0x17A));

    route_owners[index]->resource = resource;
    route_owners[index]->primary = primary;
    route_owners[index]->callback = (SkiesRouteCallback)callback;
    route_owners[index]->value = ship_resource_name_prefix_class(primary);
    route_owners[index]->secondary = secondary;

    ship_record_init(secondary, *(u16 *)((u8 *)primary + 0x17A), index);
    ship_route_owner_effect_slot(&route_owners[index]->effect, index,
                ship_resource_name_prefix_class(primary), resource);
}

/* --- 0x80156A3C: reserve the next thirty ids --- */

/*
 * ship_id_range_reserve_30: reserve the next thirty ids.
 *
 * Game: takes 30 from the shared rising counter and warns when it gets high.
 * In: none.
 * Out: the first id.
 * Side effects: writes the counter.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_id_range_reserve_30(void) {
    if (ship_next_id_range >= 0xFDE8) {
        debug_print_compiled_out(ship_id_range_full_message);
    }

    ship_next_id_range += 0x1E;
    return ship_next_id_range - 0x1E;
}

/* --- 0x80156A8C: find the active table entry carrying an id --- */

/*
 * ship_entry_index_by_id: find the active table entry carrying an id.
 *
 * Game: compares the u16 id in each entry's object payload.
 * In: the id.
 * Out: the index, else as the decompiled source.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_entry_index_by_id(int identifier)
{
    int index;

    for (index = 0; index < ship_crew_entry_count; index++) {
        if (identifier == ship_crew_entries[index].task_00->actor_24->id_17A) {
            return index;
        }
    }

    debug_print_compiled_out(ship_entry_not_found_message, identifier);
    return -1;
}

/* --- 0x80156B04: build an object's matrix from its context --- */

/* Loads `matrix` as the current matrix, applies the context's position and
   rotation (plus the optional offsets), and copies the resulting current
   matrix into `out_matrix` when it is non-null. */
/*
 * ship_context_build_matrix: build an object's matrix from its context.
 *
 * Game: copies the current matrix, loads the position and rotation from the context's +0x1C8 data,
 *   applies the optional offsets and writes the position back.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the destination.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_context_build_matrix(void *matrix, ShipContextBuildMatrixContext *context,
                 f32 *position_offset, s32 *rotation_offset,
                 void *out_matrix)
{
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_copy(0, matrix);

    context->position[0] = ((ShipContextBuildMatrixData *)skies_host_address(context->data_1c8))->field_044;
    context->position[1] = ((ShipContextBuildMatrixData *)skies_host_address(context->data_1c8))->field_048;
    context->position[2] = ((ShipContextBuildMatrixData *)skies_host_address(context->data_1c8))->field_04c;
    context->rotation[0] = (s32)(182.04445f * ((ShipContextBuildMatrixData *)skies_host_address(context->data_1c8))->field_050);
    context->rotation[1] = (s32)(182.04445f * ((ShipContextBuildMatrixData *)skies_host_address(context->data_1c8))->field_054);
    context->rotation[2] = (s32)(182.04445f * ((ShipContextBuildMatrixData *)skies_host_address(context->data_1c8))->field_058);

    if (position_offset != 0) {
        context->position[0] += position_offset[0];
        context->position[1] += position_offset[1];
        context->position[2] += position_offset[2];
    }

    render_matrix_translate(0, context->position[0], context->position[1],
                context->position[2]);
    render_matrix_rotate_yxz(0, context->rotation[0], context->rotation[1],
                context->rotation[2]);

    if (rotation_offset != 0) {
        render_matrix_rotate_yxz(0, rotation_offset[0], rotation_offset[1],
                    rotation_offset[2]);
    }

    render_matrix_get_translation(0, context->position);
    if (out_matrix != 0) {
        render_matrix_copy_current_out(out_matrix);
    }
    render_matrix_pop();
}

/* --- 0x80156C6C: apply a transform's position and rotation to a matrix context --- */

/*
 * ship_context_apply_position_rotation: apply a transform's position and rotation to a matrix context.
 *
 * Game: translates by the position at +0x38 and rotates by the integer angles.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the context.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_context_apply_position_rotation(void *context, ShipContextApplyPositionRotationTransform *transform) {
    render_matrix_translate(
        context,
        transform->position_38[0],
        transform->position_38[1],
        transform->position_38[2]
    );
    render_matrix_rotate_yxz(
        context,
        transform->rotation_44[0],
        transform->rotation_44[1],
        transform->rotation_44[2]
    );
}

/* --- 0x80156CC4: sample an actor's animation into another actor's position and rotation --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail
 * layout, so its animation slot (+0xE8) holds a guest address (guest.h), read as a u32
 * and passed through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

void ship_actor_sample_animation_into(void *object, void *transform)
{
    Vec3f extra = ship_animation_sample_defaults.extra;
    Vec3f position = ship_animation_sample_defaults.position;
    Vec3i rotation = ship_animation_sample_defaults.rotation;

    motion_sample_first_node(HOST(*(GuestPtr *)((u8 *)object + 0xE8)),
                &position, &rotation, &extra,
                *(f32 *)((u8 *)object + 0x18C));

    *(f32 *)((u8 *)transform + 0x38) = position.x;
    *(f32 *)((u8 *)transform + 0x3C) = position.y;
    *(f32 *)((u8 *)transform + 0x40) = position.z;
    *(s32 *)((u8 *)transform + 0x44) = rotation.x;
    *(s32 *)((u8 *)transform + 0x48) = rotation.y;
    *(s32 *)((u8 *)transform + 0x4C) = rotation.z;
}

/* --- 0x80156DA0: draw an actor without animation --- */

/*
 * Departure from the decomp: the
 * actor (a 0x270-byte payload) keeps its retail layout, so its model (+0xE4) and
 * texture list (+0x100) slots hold guest addresses (guest.h). The model goes to
 * model_draw_with_staged_command as the u32 handle its definition takes, as ship_actor_draw_animated's override passes
 * it; the texture list, which keeps its retail {entries, count} layout (texture_cache_register_list),
 * goes to render_texture_select_list through HOST(). The decomp read both slots as 8-byte pointers,
 * the model with the animation slot after it, so an actor without a model but with an
 * animation was drawn.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * With a model and the actor's +0x1C above lbl_8034A900, and mode (+0x184) 0: binds
 * the texture list, resets the draw state, loads the actor's +0x38 matrix and the
 * nested one (render_matrix_multiply), and draws the model by its id (+0x176).
 */

/*
 * ship_actor_draw_static: draws an actor without animation.
 *
 * Game: draws a static actor (ship_selector_draw_actor uses it for an actor with no animation).
 * In: context (the actor: model +0xE4, texture list +0x100, mode +0x184, id +0x176, matrix
 *   +0x38), nested (a second matrix).
 * Out: nothing.
 * Side effects: binds the texture list, resets the draw state, loads the matrices and draws the
 *   model (model_draw_with_staged_command) when it has a model, is in range (+0x1C) and mode 0.
 * Confirmed: read from code; it read the model slot as an 8-byte pointer, so an actor with only an
 *   animation was drawn; found once layoutcheck took operators from the AST, fixed in PR #43
 *   (the development notes "The macro blind spot").
 */
void ship_actor_draw_static(FieldActor *context, void *nested)
{
    if (context->model_E4 != 0) {
        if (context->fade <= -1.0f) {
            return;
        }

        switch (context->mode_184) {
        case 0: {
            void *value = HOST(context->resource_100);

            if (value != 0) {
                render_texture_select_list(value);
            }
            render_matrix_push();
            light_bank1_to_view_space();
            light_bank2_to_view_space();
            render_setup_empty_stub((u8 *)context + 0x38);
            route_object_push_draw_context(context);
            render_matrix_multiply(0, nested);
            model_draw_with_staged_command(context->draw, context->model_E4);
            draw_context_pop(0);
            render_matrix_pop();
            break;
        }
        default:
            break;
        }
    }
}

/* --- 0x80156E54: draw an actor with its animation --- */

#define FLOAT_STATE(context) ((ShipActorDrawAnimatedFloatState *)HOST((context)->float_state_0E8))

/*
 * Departure from the decomp: the
 * actor (a 0x270-byte payload) keeps its retail layout, so its model (+0xE4),
 * animation (+0xE8), secondary motion (+0xEC) and texture list (+0x100) slots hold
 * guest addresses (guest.h). The model goes to model_draw_with_motions/model_draw_with_staged_command as the u32
 * handle their definitions take (as route_object_draw_animated's override passes it); the animations
 * go through HOST(). The texture list keeps its retail {entries, count} layout
 * (texture_cache_register_list), so the stack copy handed to render_texture_select_list is its two retail words.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

void ship_actor_draw_animated(ShipActorDrawAnimatedContext *context, void *nested)
{
    u32 local[2];
    void *value;
    u32 second;

    value = HOST(context->value_100);
    if (value != 0) {
        second = *(u32 *)((u8 *)value + 4);
    } else {
        second = 0;
    }

    if (context->resource_0E4 != 0) {
        if (context->mode_184 != 0 ||
            -1.0f >= context->threshold_01C) {
            if (context->float_state_0E8 != 0) {
                context->frame_18C += context->step_190;
                if (0.0f > context->step_190) {
                    if (0.0f > context->frame_18C) {
                        context->wrapped_198 = 1;
                        context->frame_18C =
                            (f32)FLOAT_STATE(context)->count_04 - 1.0f;
                        return;
                    }
                } else if (context->frame_18C >
                           (f32)FLOAT_STATE(context)->count_04 - 1.0f) {
                    context->wrapped_198 = 1;
                    context->frame_18C = 0.0f;
                }
            } else {
                context->wrapped_198 = 1;
            }
            return;
        }
        if (value != 0) {
            local[1] = second;
            local[0] = *(u32 *)HOST(context->value_100);
            render_texture_select_list(local);
        }
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        render_setup_empty_stub((u8 *)context + 0x38);
        route_object_push_draw_context(context);
        render_matrix_multiply(0, nested);
        if (context->float_state_0E8 != 0) {
            model_draw_with_motions(context->id_176, context->resource_0E4,
                        context->frame_18C, HOST(context->float_state_0E8),
                        HOST(context->value_0EC));
            context->frame_18C += context->step_190;
            if (0.0f > context->step_190) {
                if (0.0f > context->frame_18C) {
                    context->wrapped_198 = 1;
                    context->frame_18C =
                        (f32)FLOAT_STATE(context)->count_04 - 1.0f;
                }
            } else if (context->frame_18C >
                       (f32)FLOAT_STATE(context)->count_04 - 1.0f) {
                context->wrapped_198 = 1;
                context->frame_18C = 0.0f;
            }
        } else {
            model_draw_with_staged_command(context->id_176, context->resource_0E4);
            context->wrapped_198 = 1;
        }
        draw_context_pop(0);
        render_matrix_pop();
    }
}

/* --- 0x801570BC: register a value in the two-slot table of an entry --- */

static inline int FindEntryIndex(int id)
{
    int index;

    for (index = 0; index < ship_crew_entry_count; index++) {
        if (id == ship_crew_entries[index].task_00->actor_24->id_17A) {
            return index;
        }
    }

    debug_print_compiled_out(ship_entry_not_found_message, id);
    return -1;
}

/*
 * ship_entry_register_value: register a value in the two-slot table of an entry.
 *
 * Game: finds the entry of the payload id and stores the value in a free slot, reporting a
 *   failure.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the table.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_entry_register_value(int id, void *value)
{
    int index = FindEntryIndex(id);

    ship_route_pending_values[index] = value;
    ship_route_sources_applied = 0;
}

/* --- 0x80157150: combine per-channel signed flags with optional frame flags --- */

/* Combine per-channel signed flags with optional frame flags. */
void ship_combine_channel_flags(int channel) {
    int count, i;
    ShipRouteRecord *out;
    if (ship_selected_route == 0)
        return;
    count = ship_selected_route->count;
    out = ship_selected_route->records;
    for (i = 0; i < count; i++, out++) {
        s8 *source = (s8 *)(ship_lane_table + channel * 0x211a4 + i * 0x8468);
        int value;
        if (channel == 0) {
            value = 0;
            if (ship_channel_flags)
                value = ship_channel_flags[ship_rule_turn * 16 + i * 2 + channel * 8];
            value |= source[0x8455] | (source[0x8454] << 1);
            out->value_34 = (float)value;
            if (ship_channel_flags)
                value =
                    ship_channel_flags[ship_rule_turn * 16 + i * 2 + 1 + channel * 8];
            value |= source[0x8457] | (source[0x8456] << 1);
            out->value_38 = (float)value;
        } else {
            value = 0;
            if (ship_channel_flags)
                value = ship_channel_flags[ship_rule_turn * 16 + i * 2 + channel * 8];
            value |= source[0x8455] | (source[0x8454] << 1);
            out->value_3C = (float)value;
            if (ship_channel_flags)
                value =
                    ship_channel_flags[ship_rule_turn * 16 + i * 2 + 1 + channel * 8];
            value |= source[0x8457] | (source[0x8456] << 1);
            out->value_40 = (float)value;
        }
    }
}

/* --- 0x80157360: mark board cells covered by the two range lanes --- */

/*
 * Departure from the decomp: the route owners route_owners have one host layout (route_owner.h). The
 * decomp's view read the board (the secondary work block) at +0x10, which the host
 * keeps at owner->secondary (host +0x20); the override reads that instead.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010 (private payloads).
 *
 * For each motion entry of channel `index`, clears its four flags and sets each one
 * whose sample column is an empty cell of, or whose row lies outside, the matching lane
 * of the owner's board.
 */

void ship_board_mark_range_lanes(s32 index)
{
    ShipBoardMarkRangeLanesBoard *board;
    ShipBoardMarkRangeLanesRange *first;
    ShipBoardMarkRangeLanesRange *second;
    ShipBoardMarkRangeLanesEntry *entry;
    s32 col2;
    s32 col;
    s32 row;
    s32 row2;
    s32 k;
    s32 count;
    u8 *flags;

    board = (ShipBoardMarkRangeLanesBoard *)route_owners[index]->secondary;
    first = &board->first_38;
    second = &board->second_E0;
    if (ship_selected_route == 0) {
        return;
    }
    count = ship_selected_route->count;
    for (k = 0; k < count; k++) {
        entry = &(*(ShipBoardMarkRangeLanesZone * *)&ship_lane_table)[index].entries_00[k];
        flags = entry->flags_8454;
        flags[0] = 0;
        flags[1] = 0;
        flags[2] = 0;
        flags[3] = 0;
        col = (s32)((unsigned int)entry->y_6190 << 7) / 0x10000;
        col2 = (s32)((unsigned int)entry->y2_6CD0 << 7) / 0x10000;
        if (first->cells_54[col] == 0) {
            entry->flags_8454[0] |= 1;
        }
        if (second->cells_54[col] == 0) {
            entry->flags_8454[1] |= 1;
        }
        if (first->cells_54[col2] == 0) {
            entry->flags_8454[2] |= 1;
        }
        if (second->cells_54[col2] == 0) {
            entry->flags_8454[3] |= 1;
        }
        row = entry->x_618C;
        row2 = entry->x2_6CCC;
        if (row < first->lo_A0 || row > first->hi_A4) {
            entry->flags_8454[0] |= 1;
        }
        if (row < second->lo_A0 || row > second->hi_A4) {
            entry->flags_8454[1] = 1;
        }
        if (row2 < first->lo_A0 || row2 > first->hi_A4) {
            entry->flags_8454[2] = 1;
        }
        if (row2 < second->lo_A0 || row2 > second->hi_A4) {
            entry->flags_8454[3] = 1;
        }
    }
}

/* --- 0x80157510: forwards (input pose, output, direction) to the pose-history driver ship_camera_push_pose_history --- */

/*
 * Forwards (input pose, output, direction) to the pose-history driver ship_camera_push_pose_history.
 */
void ship_camera_forward_pose_history(void* destination, void* source, void* context) {
    ship_camera_push_pose_history(destination, source, context);
}

/* --- 0x80157530: record the first ship-battle diagnostic (two values) --- */

/*
 * Departure from the decomp: the decomp took the format as an `int` and declared the formatter
 * fn_8025CB24 as `(char *format, ...)`. Its callers (ship_gun_turret_task, ship_multi_se_start) pass a
 * `char *` format, which an int cuts to 32 bits on the host, and the formatter is
 * sprintf, `(char *destination, const char *format, ...)` (src/sdk): with the
 * format among the variadic arguments, Apple's arm64 ABI passes it on the stack while
 * sprintf reads it from a register. PowerPC passes both in registers alike. The
 * override takes the callers' prototype and calls sprintf as its sibling ship_diagnostic_format
 * does.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * The first time (while ship_first_diagnostic is null), points ship_first_diagnostic at the 0x100-byte
 * buffer ship_diagnostic_buffer and formats `format` with the two values into it; later calls
 * do nothing until ship_route_owners_init clears ship_first_diagnostic.
 */

/*
 * ship_diagnostic_record: records the first ship-battle diagnostic message.
 *
 * Game: none visible: a retail debug message kept in a buffer during ship battles.
 * In: a printf format and two int values (callers ship_gun_turret_task, ship_multi_se_start).
 * Out: nothing.
 * Side effects: the first time (ship_first_diagnostic null) points ship_first_diagnostic at the 0x100-byte
 *   buffer ship_diagnostic_buffer and formats into it; later calls do nothing until ship_route_owners_init clears
 *   ship_first_diagnostic.
 * Confirmed: read from code; the variadic-argument mismatch on Apple arm64 is in the header
 *   and the development notes.
 */
void ship_diagnostic_record(char *format, int first, int second) {
    if (ship_first_diagnostic == 0) {
        ship_first_diagnostic = ship_diagnostic_buffer;
        fn_8025CB24(ship_diagnostic_buffer, format, first, second);
    }
}

/* --- 0x8015757C: formats the first ship-battle diagnostic message into ship_diagnostic_buffer --- */

/*
 * Formats the first ship-battle diagnostic message into ship_diagnostic_buffer;
 * later calls are ignored until ship_route_owners_init clears ship_first_diagnostic.
 */
void ship_diagnostic_format(char *message, int value) {
    if (ship_first_diagnostic == 0) {
        ship_first_diagnostic = ship_diagnostic_buffer;
        fn_8025CB24(ship_diagnostic_buffer, message, value);
    }
}

/* --- 0x801575C0: empty resource hook (already loaded) --- */

/*
 * Empty hook; ship_effect_slot_bind calls it with an already-enabled resource id.
 */
/*
 * ship_resource_hook_loaded_empty: empty resource hook (already loaded).
 *
 * Game: does nothing.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_resource_hook_loaded_empty(void) {
}

/* --- 0x801575C4: empty resource hook (not loaded) --- */

/*
 * Empty hook; callers pass a resource id that field_index_spawned_object could not find.
 */
/*
 * ship_resource_hook_missing_empty: empty resource hook (not loaded).
 *
 * Game: does nothing, so no request is made.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_resource_hook_missing_empty(void) {
}

/* --- 0x801575C8: lane sample with facing --- */

void ship_lane_sample_with_facing(VecAngles *transform, int index, double progress) {
    ShipLaneSampleWithFacingBasis next;
    int angles[3];
    Vec3 delta;

    ship_lane_table_sample(transform, index, (float)progress);
    ship_lane_table_sample(&next, index, (float)(1.0 + progress));

    delta.value[0] = transform->position[0] - next.position[0];
    delta.value[1] = transform->position[1] - next.position[1];
    delta.value[2] = transform->position[2] - next.position[2];

    direction_to_masked_rotation(angles, &delta);

    transform->angle[0] = angles[0];
    transform->angle[1] = angles[1];
    transform->angle[2] = angles[2];
}

/* --- 0x80157684: lane table sample --- */

void ship_lane_table_sample(ShipLaneTableSampleOutput *out, s32 index, f32 value) {
    f32 sample = value + (120.0f + (ship_battle_clock - (f32)ship_round_start_clock));
    s32 sample_index;
    ShipLaneTableSampleOutput *entry;

    if ((*(void * *)&ship_lane_table) != 0 && *(s32 *)((char *)(*(void * *)&ship_lane_table) + 0x42348) != 0) {
        sample_index = (s32)sample;
        entry = (ShipLaneTableSampleOutput *)((char *)(*(void * *)&ship_lane_table) +
                                    index * 0x211A4 +
                                    ship_round_phase * 0x8468 +
                                    sample_index * 0x18);
        out->x = entry->x;
        out->y = entry->y;
        out->z = entry->z;
        out->angle_x = (s32)(f32)entry->angle_x;
        out->angle_y = (s32)(f32)entry->angle_y;
        out->angle_z = (s32)(f32)entry->angle_z;
    } else {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
        out->angle_x = 0;
        out->angle_y = 0;
        out->angle_z = 0;
    }
}

/* --- 0x801577CC: motion channel rotation retarget --- */

/*
 * Departure from the decomp: the route
 * owners route_owners have one host layout (route_owner.h). The decomp's view read the
 * mean ship offset at +0x5F4 (its retail offset), where ship_party_average_position's host view wrote
 * +0x614; the host keeps it at owner->offset (host +0x7D8), which the override reads
 * instead.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010 (private payloads).
 *
 * For each of the 0x3AD frames, rotates the reference owner's mean offset into the
 * reference channel's frame, adds it to that sample, and stores the rotation along the
 * delta between it and the channel's sample, relative to the channel's own angles and
 * wrapped to s16.
 */

void ship_motion_channel_retarget(u8 *base, s32 channel, s32 reference, s32 slot) {
    SkiesRouteOwner *root;
    s32 i;
    ShipLaneTableSampleOutput *entry;
    ShipLaneTableSampleOutput *ref;
    s32 *rotation;
    s32 value;
    Vec3f delta;
    Vec3f out;
    f32 matrix[4][4];

    root = route_owners[reference];
    entry = (ShipLaneTableSampleOutput *)(base + channel * 0x211A4 + slot * 0x8468);
    ref = (ShipLaneTableSampleOutput *)(base + reference * 0x211A4 + slot * 0x8468);
    rotation = (s32 *)(base + channel * 0x211A4 + slot * 0x8468 + 0x5838);

    for (i = 0; i < 0x3AD; i++) {
        render_matrix_set_identity(matrix);
        render_matrix_rotate_yxz(matrix, ref->angle_x, ref->angle_y, ref->angle_z);
        render_matrix_transform_point(matrix, (Vec3f *)&root->offset, &out);
        delta.x = (ref->x + out.x) - entry->x;
        delta.y = (ref->y + out.y) - entry->y;
        delta.z = (ref->z + out.z) - entry->z;
        delta.x = -delta.x;
        delta.y = -delta.y;
        delta.z = -delta.z;
        direction_to_masked_rotation(rotation, &delta);
        rotation[0] -= entry->angle_x;
        rotation[1] -= entry->angle_y;
        value = rotation[0] & 0xFFFF;
        if (value >= 0x8000) {
            value = -(0x10000 - value);
        }
        rotation[0] = value;
        value = rotation[1] & 0xFFFF;
        if (value >= 0x8000) {
            value = -(0x10000 - value);
        }
        rotation[1] = value;
        entry++;
        ref++;
        rotation += 3;
    }
}

/* --- 0x80157948: lane samples for a route --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void ship_lane_samples_for_route(ShipLaneSamplesForRouteTable *table, s32 track, s32 lane_index, FieldActor *route, s32 unused, s32 count)
{
    s32 rotation[3];
    ShipLaneTableSampleOutput *out;
    ShipLaneSamplesForRouteSample sample;
    ShipLaneSamplesForRouteLane *lane;
    ShipLaneTableSampleOutput *previous;
    ShipLaneTableSampleOutput *current;
    ShipLaneTableSampleOutput *last;
    ShipLaneSamplesForRouteParams *params;
    u32 flags;
    s8 kind;
    s32 i;
    s32 k;
    s32 param_count;
    s8 narrow_count;
    ShipLaneTableSampleOutput *base;
    Vec3f direction;
    f32 x;
    f32 y;
    f32 z;
    s32 start_ax;
    s32 start_ay;
    s32 start_az;
    s32 end_ax;
    s32 end_ay;
    s32 end_az;

    actor_switch_motion(lane_index, route, 1.0f);
    lane = &table->tracks_00000[track].lanes_00000[lane_index];
    previous = &lane->entries_0000[120];
    flags = ship_route_animation_sample(&sample, route, 0.0f);
    current = &lane->entries_0000[121];
    previous->x = sample.x;
    previous->y = sample.y;
    previous->z = sample.z;

    params = ((ShipLaneSamplesForRouteParams *)skies_host_address(((ShipLaneSamplesForRouteSource *)skies_host_address(route->input))->params_10));
    param_count = params->count_00;
    narrow_count = param_count;
    if (narrow_count < 8) {
        kind = 0;
    } else {
        kind = (s8)(param_count > 7 ? params->values_04[7] : 0);
    }

    for (i = 1; i < count; i++, current++, previous++) {
        ship_route_animation_sample(&sample, route, (f32)i);
        current->x = sample.x;
        current->y = sample.y;
        current->z = sample.z;
        switch (kind) {
        case 0:
            if (flags & 1) {
                direction.x = -(current->x - previous->x);
                direction.y = -(current->y - previous->y);
                direction.z = -(current->z - previous->z);
                direction_to_masked_rotation(rotation, &direction);
                previous->angle_x = rotation[0];
                previous->angle_y = rotation[1];
                previous->angle_z = rotation[2];
                break;
            }
            /* fall through */
        case 1:
            current->angle_x = sample.angle_x;
            current->angle_y = sample.angle_y;
            current->angle_z = sample.angle_z;
            break;
        }
    }

    out = &lane->entries_0000[119];
    previous = &lane->entries_0000[count + 118];
    last = &lane->entries_0000[count + 119];
    last->angle_x = previous->angle_x;
    last->angle_y = previous->angle_y;
    last->angle_z = previous->angle_z;
    lane->count_8458 = count;
    base = &lane->entries_0000[120];
    x = base->x;
    y = base->y;
    z = base->z;
    start_ax = base->angle_x;
    start_ay = base->angle_y;
    start_az = base->angle_z;
    direction.x = x - base[1].x;
    direction.y = y - base[1].y;
    direction.z = z - base[1].z;
    for (k = 1; k != 121; k++) {
        out->x = direction.x * (f32)k + x;
        out->y = direction.y * (f32)k + y;
        out->z = direction.z * (f32)k + z;
        out->angle_x = start_ax;
        out->angle_y = start_ay;
        out->angle_z = start_az;
        out--;
    }
    base = &lane->entries_0000[count];
    lane->before_845C = 120;
    out = &lane->entries_0000[count + 120];
    x = base[119].x;
    y = base[119].y;
    z = base[119].z;
    end_ax = base[119].angle_x;
    end_ay = base[119].angle_y;
    end_az = base[119].angle_z;
    direction.x = x - base[118].x;
    direction.y = y - base[118].y;
    direction.z = z - base[118].z;
    for (k = 0; k != 120; k++) {
        out->x = direction.x * (f32)k + x;
        out->y = direction.y * (f32)k + y;
        out->z = direction.z * (f32)k + z;
        out->angle_x = end_ax;
        out->angle_y = end_ay;
        out->angle_z = end_az;
        out++;
    }
    lane->after_8460 = 120;
    lane->total_8464 = lane->count_8458 + lane->before_845C + lane->after_8460;
    table->ready_42348 = 1;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80157E04: stores four bytes for (table, record) in the 0x200-byte grid ship_channel_flags --- */

/*
 * Stores four bytes for (table, record) in the 0x200-byte grid ship_channel_flags:
 * each table owns a 16-byte row, each record a byte pair in both 8-byte halves.
 */
void ship_grid_store_four_bytes(int row_index, int column_index, int first_wide, int second_wide, int third_wide, int fourth_wide) { u8 first = (u8)first_wide; u8 second = (u8)second_wide; u8 third = (u8)third_wide; u8 fourth = (u8)fourth_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 *base = (*(u8 * *)&ship_channel_flags);
    int row;
    int column;

    if (base == 0) {
        return;
    }

    row = row_index << 4;
    column = column_index << 1;

    base[row + column] = first;
    (*(u8 * *)&ship_channel_flags)[row + column + 1] = second;
    (*(u8 * *)&ship_channel_flags)[row + column + 8] = third;
    (*(u8 * *)&ship_channel_flags)[row + column + 9] = fourth;
}

/* --- 0x80157E54: copy one 0x58-byte record into the live table --- */

/*
 * Copies record `record_index` (0x58 bytes) of table `table_index` from
 * ship_route_table into the live table ship_live_route_table.
 */
/*
 * ship_table_record_copy_to_live: copy one 0x58-byte record into the live table.
 *
 * Game: copies record of ship_route_table[table] into ship_live_route_table[table].
 * In: table, record.
 * Out: none.
 * Side effects: writes the live table.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_table_record_copy_to_live(int table_index, int record_index) {
    int offset = record_index * 0x58;

    memcpy((u8 *)ship_live_route_table[table_index].records + offset,
           (u8 *)ship_route_table[table_index].records + offset,
           0x58);
}

/* --- 0x80157EA8: route animation sample --- */

#define ANIM(state) ((ShipRouteAnimationSampleAnim *)HOST((state)->anim))

#define TRANSFORM(state) ((ShipRouteAnimationSampleTransform *)HOST((state)->transform))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its
 * animation (+0xE8) and field record (+0x1C8) slots hold guest addresses (guest.h),
 * read through HOST(); the record (model_data.h) keeps its retail position and rotation
 * at +0x44..+0x58.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

/*
 * ship_route_animation_sample: samples an actor's animation at a frame in its field record's frame.
 *
 * Game: gives a ship-battle route its sample for one frame (position and three angles),
 *   clamped to the animation, then moved by the field record's position and rotation;
 *   ship_lane_samples_for_route uses it to fill a ship's lane.
 * In: out, the sample; state, the actor (animation +0xE8, field record +0x1C8, guest
 *   addresses); frame.
 * Out: the animation's flags & 7, or 0 with a zero sample when there is no animation.
 * Side effects: none beyond *out.
 * Confirmed: a temporary log here in the Blackbeard replay showed the route samples were
 *   right (150, 25, then z stepping by 2.3), which moved the search for Little Jack's lane
 *   bug to ship_lane_samples_for_route (PR #93; the development notes).
 */
s32 ship_route_animation_sample(ShipLaneTableSampleOutput *out, ShipRouteAnimationSampleState *state, f64 frame) {
    Matrix34 matrix;
    Vec3f transformed;
    s32 flags = 0;

    if (state->anim != 0) {
        if (frame >= (f32)ANIM(state)->frame_count) {
            frame = (f32)((f64)ANIM(state)->frame_count - 1.0);
        } else if (frame < 0.0f) {
            frame = 0.0f;
        }
        ((void (*)(ShipRouteAnimationSampleAnim *, ShipLaneTableSampleOutput *, s32 *, void *, f32))motion_sample_first_node)(ANIM(state), out, &out->angle_x, out + 1, frame);
        flags = ANIM(state)->flags & 7;
    } else {
        f32 zero = 0.0f;
        out->x = zero;
        out->y = zero;
        out->z = zero;
        out->angle_x = 0;
        out->angle_y = 0;
        out->angle_z = 0;
    }

    render_matrix_set_identity(&matrix);
    render_matrix_rotate_yxz(&matrix,
                 (s32)(182.04445f * TRANSFORM(state)->rot_x),
                 (s32)(182.04445f * TRANSFORM(state)->rot_y),
                 (s32)(182.04445f * TRANSFORM(state)->rot_z));
    render_matrix_transform_point(&matrix, out, &transformed);
    {
        s32 angle;

        out->x = transformed.x + TRANSFORM(state)->pos_x;
        out->y = transformed.y + TRANSFORM(state)->pos_y;
        out->z = transformed.z + TRANSFORM(state)->pos_z;
        angle = out->angle_x;
        out->angle_x = angle + (s32)(182.04445f * TRANSFORM(state)->rot_x);
        angle = out->angle_y;
        out->angle_y = angle + (s32)(182.04445f * TRANSFORM(state)->rot_y);
        angle = out->angle_z;
        out->angle_z = angle + (s32)(182.04445f * TRANSFORM(state)->rot_z);
    }
    return flags;
}

/* --- 0x801580A4: convert a direction to two masked rotation words --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * direction_to_masked_rotation: convert a direction to two masked rotation words.
 *
 * Game: the first from the Y component and horizontal length, the second from the X and Z
 *   arctangent with a half-turn offset; clears the third.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void direction_to_masked_rotation(s32 rotation[3], const Vec3f *vector) {
    f32 z;
    f32 clamped_z;
    f32 horizontal;
    f32 angle;
    f32 scaled;
    s32 result;

    z = vector->z;
    clamped_z = ((f32)__fabs(z) < 0.0001) ? 0.0f : z;

    horizontal = math_signed_sqrt((vector->x * vector->x) +
                             (clamped_z * clamped_z));
    if (0.0f != vector->y || 0.0f != horizontal) {
        angle = (f32)fn_802629B0(vector->y, horizontal);
        scaled = 10430.381f * angle;
        result = (s32)scaled;
        result &= 0xFFFF;
        rotation[0] = result;
        angle_undefined_flags[0] = 0;
    } else {
        rotation[0] = 0;
        angle_undefined_flags[0] = 1;
    }

horizontal_angle:
    if (0.0f != vector->x || 0.0f != clamped_z) {
        angle = (f32)fn_802629B0(vector->x, clamped_z);
        scaled = 10430.381f * angle;
        result = (s32)scaled + 0x8000;
        result &= 0xFFFF;
        rotation[1] = result;
        angle_undefined_flags[1] = 0;
    } else {
        rotation[1] = 0;
        angle_undefined_flags[1] = 1;
    }

clear_third:
    rotation[2] = 0;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80158200: arms an emitter state --- */

/*
 * Arms an emitter state: active flag, position and integer rotation.
 */
void ship_emitter_arm(ShipEmitterArmState *state, Vec3f *position, s32 *words) {
    state->active = 1;
    state->position.x = position->x;
    state->position.y = position->y;
    state->position.z = position->z;
    state->words[0] = words[0];
    state->words[1] = words[1];
    state->words[2] = words[2];
}

/* --- 0x8015823C: clear a small state object's header --- */

/*
 * ship_state_header_clear: clear a small state object's header.
 *
 * Game: zeroes +0, +6 and +4.
 * In: the object.
 * Out: none.
 * Side effects: writes the object.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_state_header_clear(ShipStateHeaderClearState *state) {
    state->field_00 = 0;
    state->field_06 = 0;
    state->field_04 = 0;
}

/* --- 0x80158250: run a display control's emitter for a frame --- */

#define NESTED(state) ((ShipDisplayControlRunEmitterNested *)((SkiesTask *)HOST((state)->owner_44))->slots[0])

/*
 * Departure from the decomp: the state is the 0x54-byte block ship_emitter_allocate allocates, at retail layout
 * (display_control.h). The decomp declared its record block, output and owner as
 * 8-byte pointers, so the host read them at +0x10/+0x18/+0x50 (a 0x58-byte view of a
 * 0x54-byte block), where ship_display_control_configure_emitter stores 32-bit words at +0x0C/+0x10/+0x44; the
 * three are guest addresses at their retail offsets here. The owner is a task: its
 * actor (slot 0) is at host +0x28 (task.h), and the actor (a 0x270-byte payload)
 * keeps its retail layout. The output is the ship-battle record's +0x18 word block and
 * the records are an aux block's 0x1C-byte rows from +0x14, both scalar words.
 * Port rule: preserve retail ABI and data assumptions; decision 0008; decision 0009 (task header and actor layout).
 *
 * Clears the fired flag; while armed, when the current record is enabled, the
 * owner's actor has its +0x1EF hit byte set and the state has not latched, latches
 * and fires: a record with no sound (-1) raises the output's level (+0x00, at most 6)
 * and picks its +0x04 value from the state by the actor's +0x230 flag; otherwise it
 * requests the record's sound in the output (+0x0C/+0x10) once.
 */

void ship_display_control_run_emitter(SkiesEmitterState *state) {
    ShipDisplayControlRunEmitterOutput *output = HOST(state->output_10);
    ShipDisplayControlRunEmitterRecord *record;

    state->fired_04 = 0;
    if (state->active_00 == 0) {
        return;
    }

    record = (ShipDisplayControlRunEmitterRecord *)((char *)HOST(state->records_0c) + state->index_08 * 0x1c + 0x14);
    if (record->field_10 == 0) {
        return;
    }
    if (NESTED(state)->field_1ef == 0) {
        return;
    }
    if (state->latched_06 != 0) {
        return;
    }

    state->latched_06 = 1;
    state->fired_04 = 1;

    if (record->field_04 == -1) {
        output->flags_08 |= 1;
        if (record->field_0c >= 0 && record->field_0c <= 6) {
            int value = record->field_0c;

            if (output->field_00 > value) {
                value = output->field_00;
            }
            output->field_00 = value;
            if (NESTED(state)->field_230 != 0) {
                output->field_04 = state->value_40;
            } else {
                output->field_04 = state->value_3c;
            }
        }
        output->field_0a = 1;
        return;
    }

    output->flags_08 |= 1;
    if (output->field_0e == 0) {
        output->field_0c = 1;
        output->field_10 = record->field_04;
    }
    output->field_0e = 1;
}

/* --- 0x80158358: configure a display control's emitter state --- */

/*
 * Departure from the decomp: the state keeps its retail layout (display_control.h), which ship_display_control_run_emitter
 * reads. The decomp took every argument as an int, so the output (the ship-battle
 * record's +0x18 word block) and the bound task that its only caller, ship_effect_slot_bind,
 * passes as host pointers were cut to their low halves; the override takes them as
 * pointers and stores their guest addresses. The record block arrives as the guest
 * address it already is (an aux block from a ship actor's +0x1E4 slot).
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Stores the output (+0x10), the record index (+0x08), the record block (+0x0C), the
 * two values (+0x3C/+0x40) and the owner task (+0x44).
 */

void ship_display_control_configure_emitter(
    SkiesEmitterState *state,
    void *output,
    int index,
    int value_3c,
    int value_40,
    int records,
    void *owner
) {
    state->output_10 = GUEST(output);
    state->index_08 = index;
    state->records_0c = (GuestPtr)records;
    state->value_3c = value_3c;
    state->value_40 = value_40;
    state->owner_44 = GUEST(owner);
}

/* --- 0x80158374: frees an emitter state allocated by ship_emitter_allocate --- */

/*
 * Frees an emitter state allocated by ship_emitter_allocate.
 */
#pragma optimize_for_size on
void ship_emitter_free(void* handle) {
    arena_free_list0_clone(handle);
}
#pragma optimize_for_size reset

/* --- 0x80158394: allocates and zeroes a 0x54-byte emitter state from heap 1 --- */

/*
 * Allocates and zeroes a 0x54-byte emitter state from heap 1.
 */
void *ship_emitter_allocate(void) {
    void *state = arena_allocate_counted_flagged_list0(1, 0x54);

    memset(state, 0, 0x54);
    return state;
}

/* --- 0x801583D8: sets a display slot's target value from a signed delta --- */

/*
 * Sets a display slot's target value from a signed delta: direction,
 * clamped target (+0x34), step size, and a redraw flag for modes 3/4/6/8/10.
 */
void ship_display_slot_set_target(int slot, int value) {
    s16 index = slot;
    float abs_value;

    if (ship_display_slots[index] == 0) {
        return;
    }

    if (value == 0) {
        ship_display_slots[index]->field_1ee = 0;
    } else if (value < 0) {
        /* +0x1EE direction: 0 none, 1 decreasing, 2 increasing. */
        ship_display_slots[index]->field_1ee = 1;
    } else if (value > 0) {
        ship_display_slots[index]->field_1ee = 2;
    }

    /* Target = current (+0x28) + delta, clamped to [0, max +0x2C]. */
    ship_display_slots[index]->field_34 = value + ship_display_slots[index]->field_28;

    if (ship_display_slots[index]->field_34 >= ship_display_slots[index]->field_2c) {
        ship_display_slots[index]->field_34 = ship_display_slots[index]->field_2c;
    } else if (ship_display_slots[index]->field_34 <= 0) {
        ship_display_slots[index]->field_34 = 0;
    }

    abs_value = __fabs((float)value);
    ship_display_slots[index]->field_14 = (int)abs_value;

    switch (ship_display_slots[index]->field_12) {
    case 3:
    case 4:
    case 6:
    case 8:
    case 10:
        ship_display_slots[index]->flags |= 0x00800000;
        break;
    }
}

/* --- 0x801584DC: flash or remove status bits on a display slot --- */

/*
 * Mode 1 marks the shown status bits in `mask` (+0x40, +0x6C, flag
 * 0x08000000); any other mode removes `mask` from the shown bits (+0x3C).
 */
/*
 * ship_display_slot_flash_or_remove_bits: flash or remove status bits on a display slot.
 *
 * Game: on ship_display_slots[slot]: mode 1 moves the shown bits of the mask into the flashing set;
 *   other modes as the decompiled source.
 * In: slot, mask (16-bit), mode.
 * Out: none.
 * Side effects: writes the slot.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_display_slot_flash_or_remove_bits(int slot, int mask_wide, int mode) { u16 mask = (u16)mask_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 index = slot;
    ShipDisplaySlotFlashOrRemoveBitsState *state = ((ShipDisplaySlotFlashOrRemoveBitsState * *)&ship_display_slots)[index];

    if (state == 0) {
        return;
    }

    if (mode == 1) {
        mask &= state->field_3c;
        if (mask == 0) {
            return;
        }

        state->field_40 |= mask;
        ((ShipDisplaySlotFlashOrRemoveBitsState * *)&ship_display_slots)[index]->field_6c = 0xff;
        ((ShipDisplaySlotFlashOrRemoveBitsState * *)&ship_display_slots)[index]->flags |= 0x08000000;
    } else {
        state->field_3c &= ~mask;
    }
}

/* --- 0x8015854C: adds status bits to a display slot --- */

/*
 * Adds status bits to a display slot: +0x3E = latest bits, +0x3C |= bits.
 */
void ship_display_slot_add_status(int slot, int value_wide) { u16 value = (u16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    ShipDisplaySlotAddStatusState *state = ((ShipDisplaySlotAddStatusState * *)&ship_display_slots)[(s16)slot];

    if (state == 0) {
        return;
    }

    state->flags |= 0x20000000;
    ((ShipDisplaySlotAddStatusState * *)&ship_display_slots)[(s16)slot]->field_3e = value;
    ((ShipDisplaySlotAddStatusState * *)&ship_display_slots)[(s16)slot]->field_3c |= value;
}

/* --- 0x80158590: starts a display slot fade --- */

/*
 * Starts a display slot fade: mode 1 fades in, mode 2 fades out, mode 3
 * also locks slots 4..7 (flag 0x40000000) before fading out.
 * value_a is the fade duration (+0x46), value_b the delay (+0x48).
 */
void ship_display_slot_start_fade(int slot, int mode_wide, int value_a_wide, int value_b_wide) { s8 mode = (s8)mode_wide; s16 value_a = (s16)value_a_wide; s16 value_b = (s16)value_b_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 index = slot;
    ShipDisplaySlotStartFadeState *state = ((ShipDisplaySlotStartFadeState * *)&ship_display_slots)[index];
    u32 flags;

    if (state == 0) {
        return;
    }

    flags = state->flags;
    if (flags & 0x40000000) {
        return;
    }

    switch (mode) {
    case 1:
        if (state->field_04 != 0) {
            return;
        }
        state->field_04 = 1;
        state->field_44 = 1;
        state->field_6e = 0;
        state->field_46 = value_a;
        state->field_48 = value_b;
        return;
    /* Case 3 locks, then falls through into the fade-out of case 2. */
    case 3:
        if (state->field_04 == 1 && index >= 4) {
            state->flags = flags | 0x40000000;
        }
    case 2:
        if (state->field_04 != 1) {
            return;
        }

        state->field_44 = 2;
        state->field_6e = 0xff;
        state->field_46 = value_a;
        state->field_48 = value_b;
        return;
    }
}

/* --- 0x80158650: sets a display slot's mode (+0x12) --- */

/*
 * Sets a display slot's mode (+0x12); mode 9 also sets flag 0x02000000.
 */
void ship_display_slot_set_mode(int slot, int value) {
    ShipDisplaySlotSetModeState* state = ((ShipDisplaySlotSetModeState* *)&ship_display_slots)[(s16)slot];

    if (state == 0) {
        return;
    }

    state->field_12 = value;

    if ((s16)value == 9) {
        ((ShipDisplaySlotSetModeState* *)&ship_display_slots)[(s16)slot]->flags |= 0x02000000;
    }
}

/* --- 0x80158690: hides an unlocked display slot and clears its status masks --- */

/*
 * Hides an unlocked display slot and clears its status masks.
 */
void ship_display_slot_hide(int slot) {
    ShipDisplaySlotHideState *state = ((ShipDisplaySlotHideState * *)&ship_display_slots)[(s16)slot];

    if (state == 0) {
        return;
    }

    if (state->flags & 0x40000000) {
        return;
    }

    state->field_04 = 0;
    ((ShipDisplaySlotHideState * *)&ship_display_slots)[(s16)slot]->field_3e = 0;
    ((ShipDisplaySlotHideState * *)&ship_display_slots)[(s16)slot]->field_3c = 0;
}

/* --- 0x801586D4: shows a display slot at full opacity (visible +0x04, alpha +0x6E) --- */

/*
 * Shows a display slot at full opacity (visible +0x04, alpha +0x6E).
 */
void ship_display_slot_show(int slot) {
    ShipDisplaySlotShowState* state = ((ShipDisplaySlotShowState* *)&ship_display_slots)[(s16)slot];

    if (state != 0) {
        state->field_04 = 1;
        ((ShipDisplaySlotShowState* *)&ship_display_slots)[(s16)slot]->field_6e = 0xff;
    }
}
