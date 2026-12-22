/*
 * shot_effects: the "sb_tama00" shot effect's placement, and pad vibration patterns..
 */

#include "guest.h"
/* msl_sqrtf.h's inline sqrtf takes the state it is included under: fused, as in the
 * files of its users here, ship_rope_trail_step and ship_rope_trail_init (decision 0013). */
#pragma STDC FP_CONTRACT ON
#include "msl_sqrtf.h"
#pragma STDC FP_CONTRACT OFF
#include "task.h"
#include "route_owner.h"
#include "vec3f.h"
#include "field_actor.h"
#include "source_entry.h"

typedef signed char s8;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef double f64;
typedef signed short s16;

typedef struct Transform {
    Vec3f position;
    s32 rotation[3];
} Transform;

typedef struct TransformSample {
    Vec3f position;
    s32 rotation[3];
    /* A sample record is 0x24 bytes (accepted ship_record_sync_position/ship_map_cursor_state_step declare it f32 values[9]); ship_lane_table_sample fills the first 0x18. */
    char unused_layout_tail[0xC];
} TransformSample;

typedef struct Bounds {
    f32 value[21];
} Bounds;

typedef struct EffectState {
    u32 flags;
    char pad_004[4];
    s32 sample_index;
    s32 side;
    s32 mode;
    char pad_014[0x10];
    Transform output;
    char pad_03C[4];
    Bounds *bounds;             /* retail +0x58 */
    f32 current_x;
    f32 current_y;
    f32 current_z;
    f32 *range;                 /* retail +0x54 */
    void *node_60;              /* ship_cannon_effect_route_setup's node, ship_shot_transition_task's source */
    void *path_68;              /* ship_cannon_effect_route_setup's path record, ship_shot_transition_task's counter */
    s32 *identifier;            /* ship_cannon_effect_route_setup's target: parameter list +0x3C */
} EffectState;

typedef struct ReferenceState {
    char pad_000[0x48];
    s32 current;
} ReferenceState;

typedef struct ShipCannonEffectRouteSetupState {
    u32 flags_00;
    u8 pad_04[4];
    s32 duration_08;
    u8 pad_0C[8];
    u16 id_14;
    u16 id_16;
    Vec3f vector_18;
    Vec3f aux_24;
    u8 pad_30[0x2C];
    void *node_5C;
    void *path_60;
    void *target_64;
    void *resource_68;
    void *resource_6C;
} ShipCannonEffectRouteSetupState;

typedef struct ShipCannonEffectRouteSetupPathRecord {
    u8 pad_00[0x10];
    s32 duration_10;
    u8 pad_14[8];
} ShipCannonEffectRouteSetupPathRecord;

typedef struct ShipCannonEffectRouteSetupRoute {
    u8 pad_00[0x10];
    GuestPtr root_10;
    ShipCannonEffectRouteSetupPathRecord records[1];
} ShipCannonEffectRouteSetupRoute;

typedef struct ShipCannonEffectRouteSetupNodeLink {
    u8 pad_00[0x10];
    GuestPtr object_10;
} ShipCannonEffectRouteSetupNodeLink;

typedef struct ShipCannonEffectRouteSetupNode {
    u8 pad_00[0x38];
    Vec3f position_38;
    u8 pad_44[0x136];
    u16 identifier_17A;
    u8 pad_17C[0x4C];
    GuestPtr link_1C8;
} ShipCannonEffectRouteSetupNode;

typedef struct ShipCannonEffectRouteSetupOwner {
    u8 pad_00[0x38];
    Vec3f position_38;
    u8 pad_44[0x1A0];
    GuestPtr route_1E4;
    u8 pad_1E8[5];
    s8 mode_1ED;
    s8 variant_1EE;
    u8 pad_1EF[1];
    s8 randomize_1F0;
    u8 pad_1F1[0x3B];
    u16 id_22C;
    u16 id_22E;
} ShipCannonEffectRouteSetupOwner;

typedef struct ShipShotTransitionTaskTransform {
    u8 pad_00[0x38];
    Vec3f position_38;
    s32 rotation_44[3];
} ShipShotTransitionTaskTransform;

typedef struct ShipShotTransitionTaskCounter {
    u8 pad_00[0x14];
    s32 count_14;
    s32 count_18;
} ShipShotTransitionTaskCounter;

typedef struct ShipShotTransitionTaskActor {
    u8 pad_00[0x1EF];
    u8 active_1EF;
} ShipShotTransitionTaskActor;

typedef struct ShipShotTransitionTaskState {
    u32 flags_00;
    s32 counter_04;
    s32 duration_08;
    u8 pad_0C[8];
    u16 identifier_14;
    u16 identifier_16;
    Vec3f start_18;
    Vec3f end_24;
    u8 pad_30[0x18];
    Vec3f current_48;
    u8 pad_54[8];
    ShipShotTransitionTaskTransform *source_5C;
    ShipShotTransitionTaskCounter *counter_60;
    u8 pad_64[4];
    ShipShotTransitionTaskTransform *output_68;
    ShipShotTransitionTaskTransform *target_6C;
    ShipShotTransitionTaskActor *actor_70;
} ShipShotTransitionTaskState;

typedef struct ShipShotTransitionTaskReadyState {
    u8 pad_00[0x19];
    u8 state_19;
} ShipShotTransitionTaskReadyState;

typedef struct ShipShotTransitionTaskReadyChild {
    u8 pad_00[4];
    unsigned int state /* guest address: ShipShotTransitionTaskReadyState * */;
} ShipShotTransitionTaskReadyChild;

typedef struct ShipShotTransitionTaskMatrix {
    f32 values[4][4];
} ShipShotTransitionTaskMatrix;

typedef struct ShipShotTama01RouteTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A;
    u8 timer_1B;
    u8 pad_1C[0x08];
    FieldActor *owner_24;
} ShipShotTama01RouteTaskTask;

typedef struct ShipShotTama01RouteTaskState {
    s32 flags_00;
    u8 pad_04[0x08];
    s32 value_0C;
    u8 pad_10[0x20];
    void *body_30;
    void *resource_30;
    u8 pad_40[0x30];
    void *pointers_70[5];
    FieldActor *owner_7C;
} ShipShotTama01RouteTaskState;

typedef struct ShipShotTama01PlaceEffectState {
    u32 flags;
    char unknown_004[4];
    s32 sample_index;
    s32 side;
    s32 mode;
    char unknown_014[0xC];
    f32 current_x;
    f32 current_y;
    f32 current_z;
    char unknown_02C[4];
    void *body_30;              /* retail +0x2C */
    void *resource_38;          /* retail +0x30 */
    Transform output;           /* retail +0x38 */
    f32 *range;                 /* retail +0x5C */
    Bounds *bounds;             /* retail +0x60 */
    char unknown_068[4];
    unsigned short id_6C;       /* retail +0x64 */
    unsigned short id_6E;       /* retail +0x66 */
    void *target_70;            /* retail +0x68 */
    void *model_78;             /* retail +0x6C */
    void *model_80;             /* retail +0x70 */
    void *anchor_88;            /* retail +0x74 */
    s32 *identifier;            /* retail +0x78: the target's parameter list +0x3C */
    void *owner_98;             /* retail +0x7C */
} ShipShotTama01PlaceEffectState;

typedef f32 ShipObjectScreenExtentMatrix[4][4];

typedef struct ShipObjectScreenExtentInput {
    char pad_00[0x38];
    Vec3f bounds_38;
} ShipObjectScreenExtentInput;

typedef struct ShipObjectScreenExtentOutput {
    char pad_00[0x14];
    f32 x_14;
    f32 y_18;
    f32 z_1C;
} ShipObjectScreenExtentOutput;

typedef struct ShipCannonEffectAnchorSetupModel {
    u8 pad_00[0x38];
    u8 body_38[0x0C];
    s32 rotation_44[3];
} ShipCannonEffectAnchorSetupModel;

typedef struct ShipCannonEffectAnchorSetupTarget {
    u8 pad_00[0x38];
    Vec3f position_38;
    u8 pad_44[0x136];
    u16 kind_17A;
    u8 pad_17C[0x4C];
    GuestPtr link_1C8;
} ShipCannonEffectAnchorSetupTarget;

typedef struct ShipCannonEffectAnchorSetupTargetLink {
    u8 pad_00[0x10];
    GuestPtr frame_10;
} ShipCannonEffectAnchorSetupTargetLink;

typedef struct ShipCannonEffectAnchorSetupAnchor {
    u8 pad_00[0x10];
    s32 flag_10;
} ShipCannonEffectAnchorSetupAnchor;

typedef struct ShipCannonEffectAnchorSetupContext {
    u8 pad_00[0x10];
    GuestPtr slot_10;
    u8 pad_14[0x54];
    ShipCannonEffectAnchorSetupAnchor anchor_68;
} ShipCannonEffectAnchorSetupContext;

typedef struct ShipCannonEffectAnchorSetupOwner {
    u8 pad_00[0x1E4];
    GuestPtr context_1E4;
    u8 pad_1E8[0x44];
    u16 id_22C;
    u16 id_22E;
} ShipCannonEffectAnchorSetupOwner;

typedef struct ShipCannonEffectAnchorSetupObject {
    u32 flags_00;
    u8 pad_04[4];
    s32 level_08;
    u8 pad_0C[8];
    Vec3f position_14;
    u8 pad_20[0x0C];
    void *body_2C;
    u8 pad_30[8];
    Vec3f angles_38;
    u8 pad_44[0x20];
    u16 id_64;
    u16 id_66;
    ShipCannonEffectAnchorSetupTarget *target_68;
    ShipCannonEffectAnchorSetupModel *model_6C;
    ShipCannonEffectAnchorSetupModel *model_70;
    ShipCannonEffectAnchorSetupAnchor *anchor_74;
    void *frame_78;
} ShipCannonEffectAnchorSetupObject;

typedef struct ShipShotTama01StepOwner ShipShotTama01StepOwner;
typedef struct ShipShotTama01StepState {
    u32 flags_00;
    s32 counter_04;
    s32 duration_08;
    u8 pad_0C[8];
    Vec3f start_14;
    Vec3f current_20;
    u8 pad_2C[4];
    void *body_2C;
    void *resource_30;
    Vec3f end_38;
    s32 rotation_44[3];
    void *range_5C;
    void *bounds_60;
    u8 pad_68[4];
    u16 identifier_64;
    u16 identifier_66;
    ShipShotTransitionTaskTransform *transform_68;
    ShipShotTransitionTaskTransform *output_6C;
    ShipShotTransitionTaskTransform *target_70;
    ShipShotTransitionTaskCounter *counter_74;
    void *frame_78;
    ShipShotTama01StepOwner *owner_7C;
} ShipShotTama01StepState;

typedef struct ShipShotTama01StepOwner {
    u8 pad_000[0x1EF];
    u8 active_1EF;
    u8 pad_1F0[0x6C];
    GuestPtr state_25C;
} ShipShotTama01StepOwner;

typedef struct ShipShotTama01StepReadyChild {
    u8 pad_00[4];
    GuestPtr state;
} ShipShotTama01StepReadyChild;

typedef struct ShipShotTama01StepContext {
    u8 pad_000[0x1D8];
    GuestPtr child_1D8;
} ShipShotTama01StepContext;

typedef struct ShipPadVibrationPatternStepEntry {
    u8 unk0;
    u8 unk1;
    u16 duration;
} ShipPadVibrationPatternStepEntry;

typedef struct ShipPadVibrationPatternStepState {
    s32 handle;
    u32 counter;
    u16 entry_index;
    u16 entry_count;
    u32 loop_count;
    u32 loop_limit;
    u8 unk14; /* rumble packet +0x14..+0x18 sent to rumble_apply_packet */
    u8 unk15;
    u8 active0; /* packet +2: rumble level (clamped to 7) */
    u8 active1;
    u8 unk18;
    u8 pad19[3];
    ShipPadVibrationPatternStepEntry entries[31]; /* zero duration = end sentinel */
} ShipPadVibrationPatternStepState;

typedef struct ShipPadVibrationPatternStepObj {
    u8 pad0[0x18];
    u8 flags18;
    u8 pad19[0xB];
    ShipPadVibrationPatternStepState *state;
} ShipPadVibrationPatternStepObj;

typedef struct ShipHandleSequenceTaskCreateState {
    s32 handle;
    u32 counter;
    u16 entry_index;
    u16 entry_count;
    s32 loop_count;
    s32 loop_limit;
    u8 unk14;
    u8 unk15;
    u8 active0;
    u8 active1;
    u8 unk18;
    u8 pad19[3];
    ShipPadVibrationPatternStepEntry entries[31];
} ShipHandleSequenceTaskCreateState;

typedef struct ShipHandleSequenceTaskCreateObject {
    u8 pad0[0x18];
    u8 flags18;
    u8 pad19[0xB];
    ShipHandleSequenceTaskCreateState *state;
} ShipHandleSequenceTaskCreateObject;

typedef struct ShipPadVibrationPatternStartInit {
    void *handle;
    SourceEntry *entries;
    ShipHandleSequenceTaskCreateState *state;
} ShipPadVibrationPatternStartInit;

typedef struct ShipPadVibrationPatternStartObj {
    u8 pad0[0x24];
    ShipPadVibrationPatternStartInit *init;
    ShipHandleSequenceTaskCreateState *state;
} ShipPadVibrationPatternStartObj;

typedef struct ShipPadVibrationScriptTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A;
    u8 timer_1B;
    u8 pad_1C[0x24 - 0x1C];
    FieldActor *owner_24;
} ShipPadVibrationScriptTaskTask;

typedef struct AnimationState { u8 pad0[10]; unsigned short count; } AnimationState;

typedef struct ShipPadVibrationScriptTaskData {
    void *handle;
    void *entries;
    AnimationState *state;
    ShipPadVibrationScriptTaskTask *task;
} ShipPadVibrationScriptTaskData;

typedef struct Script { u8 pad0[0x24]; u32 handle; u8 entries[1]; } Script;

typedef struct ScriptOwner { u8 pad0[0x10]; GuestPtr script; } ScriptOwner;

typedef struct ShipPadVibrationScriptTaskSub {
    u8 pad_000[0x1A0];
    s32 field_1A0;
} ShipPadVibrationScriptTaskSub;

typedef struct ShipPadVibrationTaskStepEntry {
    u8 first;
    u8 second;
    u16 duration;
} ShipPadVibrationTaskStepEntry;

typedef struct ShipPadVibrationTaskStepState {
    s32 handle;
    u32 counter;
    u16 entry_index;
    u16 entry_count;
    u32 loop_count;
    u32 loop_limit;
    u8 value14;
    u8 value15;
    u8 active_first;
    u8 active_second;
    u8 value18;
    u8 pad19[3];
    ShipPadVibrationTaskStepEntry entries[31];
} ShipPadVibrationTaskStepState;

typedef struct ShipPadVibrationTaskStepOwner {
    u8 pad0[0x19];
    u8 state;
} ShipPadVibrationTaskStepOwner;

typedef struct ShipPadVibrationTaskStepInit {
    void *handle;
    void *entries;
    ShipPadVibrationTaskStepState *state;
    ShipPadVibrationTaskStepOwner *owner;
} ShipPadVibrationTaskStepInit;

typedef struct ShipPadVibrationTaskStepObject {
    u8 pad0[0x18];
    u8 flags;
    u8 pad19[0xB];
    ShipPadVibrationTaskStepInit *init;
    ShipPadVibrationTaskStepState *state;
} ShipPadVibrationTaskStepObject;

typedef struct ShipRopeTrailResetTrail {
    Vec3f points_000[50];
    Vec3f copies_258[50];
    Vec3f colors_4B0[50];
    Vec3f start_708;
    u8 pad_714[0x0C];
    Vec3f end_720;
    u8 pad_72C[0x10];
    GuestPtr start_object_73C;
    GuestPtr end_object_740;
} ShipRopeTrailResetTrail;

typedef struct ShipRopeTrailResetSpec {
    u8 pad_00[0x28];
    s32 start_mode_28;
    f32 start_offset_2C[4];
    s32 end_mode_3C;
    f32 end_offset_40[4];
} ShipRopeTrailResetSpec;

typedef struct ShipRopeTrailResetSubsystem {
    u8 pad_00[0x10];
    GuestPtr spec_10;
} ShipRopeTrailResetSubsystem;

typedef struct ShipRopeTrailResetData {
    u8 pad_000[0x1C8];
    GuestPtr subsystem_1C8;
    u8 pad_1CC[0x90];
    GuestPtr trail_25C;
} ShipRopeTrailResetData;

typedef struct ShipDrawRibbonVertex {
    f32 x;
    f32 y;
    f32 z;
    f32 u;
    f32 v;
    u32 color;
} ShipDrawRibbonVertex;

typedef struct ShipRopeTrailStepTrail {
    Vec3f points_000[50];
    Vec3f copies_258[50];
    Vec3f velocities_4B0[50];
    Vec3f start_708;
    u8 pad_714[0x0C];
    Vec3f end_720;
    u8 pad_72C[0x0C];
    f32 spacing_738;
    GuestPtr start_object_73C;
    GuestPtr end_object_740;
} ShipRopeTrailStepTrail;

typedef struct ShipRopeTrailStepSpec {
    u8 pad_00[0x24];
    u32 start_key_24;
    s32 start_mode_28;
    f32 start_offset_2C[3];
    u32 end_key_38;
    s32 end_mode_3C;
    f32 end_offset_40[3];
    f32 color_4C;
    f32 color_50;
    f32 color_54;
    f32 color_58;
    u8 pad_5C[0x0C];
} ShipRopeTrailStepSpec;

typedef struct ShipRopeTrailStepRoot {
    u8 pad_00[0x24];
    void *root_24;
} ShipRopeTrailStepRoot;

typedef struct ShipRopeTrailStepData {
    u8 pad_000[0x54];
    f32 spacing_54;
    u8 pad_058[0xA8];
    GuestPtr resource_100;
    u8 pad_104[0xC4];
    GuestPtr subsystem_1C8;
    u8 pad_1CC[0x90];
    GuestPtr trail_25C;
} ShipRopeTrailStepData;

typedef struct ShipRopeTrailInitTrail {
    Vec3f points_000[50];
    Vec3f copies_258[50];
    Vec3f colors_4B0[50];
    Vec3f start_708;
    u8 pad_714[0x0C];
    Vec3f end_720;
    Vec3f origin_72C;
    f32 length_738;
    GuestPtr object_73C;
    GuestPtr object_740;
} ShipRopeTrailInitTrail;

typedef struct ShipRopeTrailInitController {
    u8 pad_00[0x20];
    u32 value_20;
} ShipRopeTrailInitController;

typedef struct ShipRopeTrailInitOwner {
    u8 pad_000[0x54];
    f32 length_54;
    u8 pad_058[0xA8];
    u32 value_100;
    u8 pad_104[0xC4];
    GuestPtr controller_1C8;
    u8 pad_1CC[0x40];
    s32 id_20C;
    s32 id_210;
    u8 pad_214[0x48];
    GuestPtr trail_25C;
} ShipRopeTrailInitOwner;

typedef struct ShipRouteResourceTaskInner {
    u32 kind_00;
    u8 pad_04[0x20];
    u32 value_24;
    u8 pad_28[0x10];
    u32 value_38;
    u8 pad_3c[0x10];
    f32 value_4c;
    f32 value_50;
    f32 value_54;
    f32 value_58;
} ShipRouteResourceTaskInner;

typedef struct ShipRouteResourceTaskSubsystem {
    u8 pad_00[0x10];
    unsigned int inner_10 /* guest address: ShipRouteResourceTaskInner * */;
} ShipRouteResourceTaskSubsystem;

typedef struct ShipRouteResourceTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    FieldActor *data_24;
} ShipRouteResourceTaskTask;

typedef SkiesTask ShipFieldToBattleTransitionTask;

typedef struct ShipEscortTaskStream {
    s32 kind;
    u8 pad_004[0x38];
    u32 value_03c;
} ShipEscortTaskStream;

typedef struct ShipEscortTaskStreamOwner {
    u8 pad_000[0x10];
    GuestPtr stream;
} ShipEscortTaskStreamOwner;

typedef struct ShipEscortTaskResourceData {
    u8 pad_000[0x17a];
    u16 id;
    u8 pad_17c[0xc0];
    GuestPtr object_23c;
} ShipEscortTaskResourceData;

typedef struct ShipEscortTaskResource {
    u8 pad_000[0x24];
    ShipEscortTaskResourceData *data;
} ShipEscortTaskResource;

typedef struct ShipEscortTaskWork {
    s32 active;
    void *object_004;
} ShipEscortTaskWork;

typedef struct ShipEscortTaskSelf {
    u8 pad_000[0x19];
    u8 state_19;
    u8 pad_01a[0xa];
    FieldActor *context_24;
} ShipEscortTaskSelf;

typedef struct Task {
    u8 pad00[0x19];
    u8 phase;
    u8 pad1A[10];
    FieldActor *context;
} Task;

typedef struct Outer {
    u8 pad_00[0x23C];
    GuestPtr inner_23C;
} Outer;

typedef struct ShipEffectIdentifierClassifyState {
    char pad_0[0xC0];
    s8 flag; /* shared selection mirrored by ship_selector_update_work_record */
} ShipEffectIdentifierClassifyState;

typedef struct ShipSpecValueMatchFlagObject {
    u8 pad_000[0x18C];
    f32 value_18C;
} ShipSpecValueMatchFlagObject;

typedef struct ShipSpecValueMatchFlagSpec {
    u8 pad_00[4];
    s8 kind_04;
    s8 sub_05;
} ShipSpecValueMatchFlagSpec;

_Static_assert(__builtin_offsetof(EffectState, sample_index) == 0x08, "duration at +0x08 (ship_cannon_effect_route_setup duration_08)");
_Static_assert(__builtin_offsetof(EffectState, side) == 0x0C, "side at +0x0C (sb_tama00_route_task value_0C)");
_Static_assert(__builtin_offsetof(EffectState, output) == 0x24, "output at +0x24 (ship_cannon_effect_route_setup aux_24, ship_shot_transition_task end_24)");
_Static_assert(__builtin_offsetof(EffectState, bounds) == 0x40, "bounds in the free host words +0x3C..+0x47");
_Static_assert(__builtin_offsetof(EffectState, current_x) == 0x48, "current at +0x48 (ship_shot_transition_task current_48)");
_Static_assert(__builtin_offsetof(EffectState, range) == 0x58, "range in the free host words +0x54..+0x5F");
_Static_assert(__builtin_offsetof(EffectState, node_60) == 0x60, "node at host +0x60 (ship_cannon_effect_route_setup node_5C, ship_shot_transition_task source_5C)");
_Static_assert(__builtin_offsetof(EffectState, identifier) == 0x70, "target at host +0x70 (ship_cannon_effect_route_setup target_64)");
_Static_assert(sizeof(EffectState) <= 0x90, "the effect state is 0x90 host bytes (sb_tama00_route_task)");
_Static_assert(sizeof(ShipCannonEffectRouteSetupPathRecord) == 0x1C, "aux block records are 0x1C retail bytes");
_Static_assert(__builtin_offsetof(ShipCannonEffectRouteSetupRoute, records) == 0x14, "aux block records are retail +0x14");
_Static_assert(__builtin_offsetof(ShipCannonEffectRouteSetupNodeLink, object_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(ShipCannonEffectRouteSetupNode, identifier_17A) == 0x17A, "actor id is retail +0x17A");
_Static_assert(__builtin_offsetof(ShipCannonEffectRouteSetupNode, link_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(ShipCannonEffectRouteSetupNode) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipCannonEffectRouteSetupOwner, route_1E4) == 0x1E4, "actor +0x1E4 slot is retail +0x1E4");
_Static_assert(__builtin_offsetof(ShipCannonEffectRouteSetupOwner, mode_1ED) == 0x1ED, "actor +0x1ED keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipCannonEffectRouteSetupOwner, randomize_1F0) == 0x1F0, "actor +0x1F0 keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipCannonEffectRouteSetupOwner, id_22E) == 0x22E, "actor +0x22E keeps its retail offset");
_Static_assert(sizeof(ShipCannonEffectRouteSetupOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipShotTama01RouteTaskTask, state_19) == 0x19, "task state at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(ShipShotTama01RouteTaskTask, owner_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ShipShotTama01RouteTaskState, body_30) == 0x30, "body at host +0x30 (ship_cannon_effect_anchor_setup body_2C)");
_Static_assert(__builtin_offsetof(ShipShotTama01RouteTaskState, resource_30) == 0x38, "resource at host +0x38, after the body");
_Static_assert(__builtin_offsetof(ShipShotTama01RouteTaskState, pointers_70) == 0x70, "target..frame at host +0x70..+0x97 (ship_cannon_effect_anchor_setup)");
_Static_assert(__builtin_offsetof(ShipShotTama01RouteTaskState, owner_7C) == 0x98, "owner at host +0x98 (ship_shot_tama01_step owner_7C)");
_Static_assert(sizeof(ShipShotTama01RouteTaskState) == 0xA0, "the effect state is 0xA0 host bytes");
_Static_assert(__builtin_offsetof(ShipShotTama01PlaceEffectState, current_x) == 0x20, "current at +0x20 (ship_shot_tama01_step current_20)");
_Static_assert(__builtin_offsetof(ShipShotTama01PlaceEffectState, body_30) == 0x30, "body at host +0x30 (ship_cannon_effect_anchor_setup body_2C)");
_Static_assert(__builtin_offsetof(ShipShotTama01PlaceEffectState, output) == 0x40, "output at host +0x40 (ship_cannon_effect_anchor_setup angles_38)");
_Static_assert(__builtin_offsetof(ShipShotTama01PlaceEffectState, range) == 0x58, "range in the host words after the output");
_Static_assert(__builtin_offsetof(ShipShotTama01PlaceEffectState, bounds) == 0x60, "bounds in the host words after the output");
_Static_assert(__builtin_offsetof(ShipShotTama01PlaceEffectState, id_6C) == 0x6C, "ids at host +0x6C (ship_cannon_effect_anchor_setup id_64)");
_Static_assert(__builtin_offsetof(ShipShotTama01PlaceEffectState, target_70) == 0x70, "target at host +0x70 (ship_cannon_effect_anchor_setup target_68)");
_Static_assert(__builtin_offsetof(ShipShotTama01PlaceEffectState, identifier) == 0x90, "frame at host +0x90 (ship_cannon_effect_anchor_setup frame_78)");
_Static_assert(sizeof(ShipShotTama01PlaceEffectState) == 0xA0, "the effect state is 0xA0 host bytes (ship_shot_tama01_route_task)");
_Static_assert(__builtin_offsetof(ShipCannonEffectAnchorSetupTarget, kind_17A) == 0x17A, "actor id is retail +0x17A");
_Static_assert(__builtin_offsetof(ShipCannonEffectAnchorSetupTarget, link_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(ShipCannonEffectAnchorSetupTarget) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipCannonEffectAnchorSetupTargetLink, frame_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(ShipCannonEffectAnchorSetupContext, anchor_68) == 0x68, "aux block +0x68 keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipCannonEffectAnchorSetupOwner, context_1E4) == 0x1E4, "actor +0x1E4 slot is retail +0x1E4");
_Static_assert(__builtin_offsetof(ShipCannonEffectAnchorSetupOwner, id_22C) == 0x22C, "actor +0x22C keeps its retail offset");
_Static_assert(sizeof(ShipCannonEffectAnchorSetupOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipCannonEffectAnchorSetupObject, position_14) == 0x14, "effect position at +0x14");
_Static_assert(__builtin_offsetof(ShipCannonEffectAnchorSetupObject, body_2C) == 0x30, "effect body at host +0x30");
_Static_assert(__builtin_offsetof(ShipCannonEffectAnchorSetupObject, angles_38) == 0x40, "effect angles at host +0x40");
_Static_assert(__builtin_offsetof(ShipCannonEffectAnchorSetupObject, id_64) == 0x6C, "effect ids at host +0x6C");
_Static_assert(__builtin_offsetof(ShipCannonEffectAnchorSetupObject, target_68) == 0x70, "effect target at host +0x70");
_Static_assert(__builtin_offsetof(ShipCannonEffectAnchorSetupObject, anchor_74) == 0x88, "effect anchor at host +0x88");
_Static_assert(__builtin_offsetof(ShipCannonEffectAnchorSetupObject, frame_78) == 0x90, "effect frame at host +0x90");
_Static_assert(__builtin_offsetof(ShipShotTama01StepState, start_14) == 0x14, "start at +0x14 (ship_cannon_effect_anchor_setup position_14)");
_Static_assert(__builtin_offsetof(ShipShotTama01StepState, current_20) == 0x20, "current at +0x20 (ship_shot_tama01_place)");
_Static_assert(__builtin_offsetof(ShipShotTama01StepState, end_38) == 0x40, "end at host +0x40 (ship_cannon_effect_anchor_setup angles_38)");
_Static_assert(__builtin_offsetof(ShipShotTama01StepState, identifier_64) == 0x6C, "ids at host +0x6C (ship_cannon_effect_anchor_setup id_64)");
_Static_assert(__builtin_offsetof(ShipShotTama01StepState, transform_68) == 0x70, "target at host +0x70 (ship_cannon_effect_anchor_setup target_68)");
_Static_assert(__builtin_offsetof(ShipShotTama01StepState, counter_74) == 0x88, "anchor at host +0x88 (ship_cannon_effect_anchor_setup anchor_74)");
_Static_assert(__builtin_offsetof(ShipShotTama01StepState, owner_7C) == 0x98, "owner at host +0x98 (ship_shot_tama01_route_task owner_7C)");
_Static_assert(sizeof(ShipShotTama01StepState) == 0xA0, "the effect state is 0xA0 host bytes (ship_shot_tama01_route_task)");
_Static_assert(__builtin_offsetof(ShipShotTama01StepOwner, active_1EF) == 0x1EF, "actor +0x1EF keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipShotTama01StepOwner, state_25C) == 0x25C, "actor effect state slot is retail +0x25C");
_Static_assert(__builtin_offsetof(ShipPadVibrationPatternStepState, counter) == 0x04, "pattern counter at +0x04");
_Static_assert(__builtin_offsetof(ShipPadVibrationPatternStepState, entry_count) == 0x0A, "entry count at +0x0A, as ship_pad_vibration_script_task polls it");
_Static_assert(__builtin_offsetof(ShipPadVibrationPatternStepState, unk14) == 0x14, "rumble packet at +0x14");
_Static_assert(__builtin_offsetof(ShipPadVibrationPatternStepState, entries) == 0x1C, "entries from +0x1C");
_Static_assert(sizeof(ShipPadVibrationPatternStepState) == 0x98, "the pattern state is 0x98 bytes");
_Static_assert(__builtin_offsetof(ShipPadVibrationPatternStepObj, state) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ShipHandleSequenceTaskCreateState, counter) == 0x04, "pattern counter at +0x04");
_Static_assert(__builtin_offsetof(ShipHandleSequenceTaskCreateState, entry_count) == 0x0A, "entry count at +0x0A, as ship_pad_vibration_script_task polls it");
_Static_assert(__builtin_offsetof(ShipHandleSequenceTaskCreateState, unk14) == 0x14, "rumble packet at +0x14");
_Static_assert(__builtin_offsetof(ShipHandleSequenceTaskCreateState, entries) == 0x1C, "entries from +0x1C");
_Static_assert(sizeof(ShipHandleSequenceTaskCreateState) == 0x98, "the pattern state is 0x98 bytes");
_Static_assert(__builtin_offsetof(ShipPadVibrationPatternStartInit, state) == 0x10, "pattern state at host +0x10 of ship_pad_vibration_script_task's data");
_Static_assert(__builtin_offsetof(ShipPadVibrationPatternStartObj, init) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(AnimationState, count) == 0x0A, "pattern entry count at +0x0A (ship_handle_sequence_task_create)");
_Static_assert(__builtin_offsetof(ShipPadVibrationScriptTaskData, state) == 0x10, "pattern state at host +0x10 (ship_pad_vibration_pattern_start)");
_Static_assert(__builtin_offsetof(ShipPadVibrationScriptTaskData, task) == 0x18, "owner task at host +0x18 (ship_pad_vibration_task_step)");
_Static_assert(sizeof(ShipPadVibrationScriptTaskData) == 0x20, "the vibration data is 0x20 host bytes");
_Static_assert(__builtin_offsetof(Script, entries) == 0x28, "parameter list entries start at retail +0x28");
_Static_assert(__builtin_offsetof(ScriptOwner, script) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(ShipPadVibrationScriptTaskTask, flags_18) == 0x18, "task flags at +0x18 (task.h)");
_Static_assert(__builtin_offsetof(ShipPadVibrationScriptTaskTask, state_19) == 0x19, "task state at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(ShipPadVibrationScriptTaskTask, owner_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ShipPadVibrationTaskStepState, counter) == 0x04, "pattern counter at +0x04");
_Static_assert(__builtin_offsetof(ShipPadVibrationTaskStepState, entry_count) == 0x0A, "entry count at +0x0A, as ship_pad_vibration_script_task polls it");
_Static_assert(__builtin_offsetof(ShipPadVibrationTaskStepState, value14) == 0x14, "rumble packet at +0x14");
_Static_assert(__builtin_offsetof(ShipPadVibrationTaskStepState, entries) == 0x1C, "entries from +0x1C");
_Static_assert(sizeof(ShipPadVibrationTaskStepState) == 0x98, "the pattern state is 0x98 bytes");
_Static_assert(__builtin_offsetof(ShipPadVibrationTaskStepInit, owner) == 0x18, "owner task at host +0x18 of ship_pad_vibration_script_task's data");
_Static_assert(__builtin_offsetof(ShipPadVibrationTaskStepObject, init) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ShipRopeTrailResetTrail, start_object_73C) == 0x73C, "trail start object is retail +0x73C");
_Static_assert(sizeof(ShipRopeTrailResetTrail) == 0x744, "the trail is 0x744 bytes (ship_route_resource_task)");
_Static_assert(__builtin_offsetof(ShipRopeTrailResetData, subsystem_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ShipRopeTrailResetData, trail_25C) == 0x25C, "actor trail slot is retail +0x25C");
_Static_assert(__builtin_offsetof(ShipRopeTrailStepTrail, start_object_73C) == 0x73C, "trail start object is retail +0x73C");
_Static_assert(sizeof(ShipRopeTrailStepTrail) == 0x744, "the trail is 0x744 bytes (ship_route_resource_task)");
_Static_assert(__builtin_offsetof(ShipRopeTrailStepRoot, root_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ShipRopeTrailStepData, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(ShipRopeTrailStepData, subsystem_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ShipRopeTrailStepData, trail_25C) == 0x25C, "actor trail slot is retail +0x25C");
_Static_assert(__builtin_offsetof(ShipRopeTrailInitTrail, object_73C) == 0x73C, "trail start object is retail +0x73C");
_Static_assert(sizeof(ShipRopeTrailInitTrail) == 0x744, "the trail is 0x744 bytes (ship_route_resource_task)");
_Static_assert(__builtin_offsetof(ShipRopeTrailInitOwner, value_100) == 0x100, "actor +0x100 keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipRopeTrailInitOwner, controller_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ShipRopeTrailInitOwner, id_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipRopeTrailInitOwner, trail_25C) == 0x25C, "actor trail slot is retail +0x25C");
_Static_assert(__builtin_offsetof(ShipEscortTaskStreamOwner, stream) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(ShipEscortTaskResourceData, object_23c) == 0x23C, "leader actor work slot is retail +0x23C");
_Static_assert(sizeof(ShipEscortTaskResourceData) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipEscortTaskResource, data) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ShipEscortTaskSelf, state_19) == 0x19, "task state at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(ShipEscortTaskSelf, context_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(Outer, inner_23C) == 0x23C, "actor work slot is retail +0x23C");

extern const char ship_vibration_diagnostic[];
extern const char ship_vibration_source_name[];
extern Vec3f ship_ribbon_direction;
extern ShipEffectIdentifierClassifyState script_byte_variables;
extern u8 party_route[];
extern f32 projection_state[];
extern void* ship_transition_task;
extern s32 ship_route_finished;
extern s32 save_at_world_map;
extern s32 save_requested;
extern s32 card_menu_result;
extern s32 screen_fading;
extern s32 active_pad_index;
extern void *task_layer6;
extern void *task_layer0;

extern double __fabs(double value);
extern void *actor_node_pose_sample_at(void *object, s32 mode, f32 *first, s32 first_mode, f32 *second, s32 *second_mode, u32 final_mode);
extern void ship_battle_transition_hook_stub(void);
extern s32 rumble_active_controller(void);
extern void route_task_release(ShipRouteResourceTaskTask *task);
extern ShipRopeTrailStepRoot *field_record_spawned_object(u32 key);
extern f32 points_distance_or_zero(const Vec3f *left, const Vec3f *right);
extern void point_difference(Vec3f *out, const Vec3f *left, const Vec3f *right);
extern void diagnostic_print_disabled(s32 color, ...);
extern s32 fade_wipe_build_params(FieldActor *owner, ShipPadVibrationScriptTaskData *data);
extern void fade_wipe_draw_step(SkiesTask *node);
extern void vec3_lerp_points(Vec3f *out, f32 t, Vec3f *start, Vec3f *end);
extern void ship_path_sample_forward(TransformSample *out, s32 index, f32 sample);
extern void ship_owner_apply_transform_and_action(void *, Task *);
extern void ship_record_update_from_input(void *);
extern void ship_record_build_transform(void *, void *);
extern void ship_record_reset(void* object);
extern s32 ship_hit_cells_get_selector(s32 side);
extern void ship_side_gather_bounds(s32 side, Bounds *bounds);
extern void ship_owner_bind_matrices(int, void *, void *);
extern void ship_route_owner_register(int, FieldActor *, void *, void (*)(void));
extern s32 ship_entry_index_by_id(int id);
extern void ship_context_build_matrix(void *destination, FieldActor *context, void *position_offset, void *rotation_offset, void *callback);
extern void ship_context_apply_position_rotation(void *, FieldActor *);
extern void ship_actor_sample_animation_into(FieldActor *, FieldActor *);
extern void ship_actor_draw_static(FieldActor *context, void *nested);
extern void ship_actor_draw_animated(FieldActor *, void *);
extern void ship_lane_sample_with_facing(void *state, s32 index, double duration);
extern void ship_lane_table_sample(TransformSample *out, s32 index, f32 sample);
extern s32 script_actor_step(FieldActor *owner);
extern void script_handler_install(FieldActor *owner, s32 id, void *callback);
extern void actor_script_state_free(FieldActor *owner);
extern s32 actor_script_state_create(ShipShotTama01RouteTaskTask *task);
extern FieldActor *actor_script_target(FieldActor *owner);
extern void *actor_find_by_id(u32 id);
extern s32 actor_poll_sync_record(FieldActor *data);
extern void card_menu_open_to_save(void *target, s32 value);
extern void fade_start_from_black(f32 value);
extern void fade_start_to_black(f32 value);
extern s32 rumble_stop_and_clear(void *channel);
extern s32 rumble_apply_packet(void *channel, s8 *input);
extern s32 rumble_channel_available(s32 handle);
extern void scene_light_direction_angles(Vec3f *direction, s32 rotation[3]);
extern void debug_print_compiled_out(char *format, ...);
extern void angle_pitch_and_yaw_of_vector(s32 rotation[3], const Vec3f *vector);
extern void words_copy_block(void *destination, const void *source, unsigned int length);
extern void arena_free_list0(void *resource);
extern void arena_free_list0_clone(void *resource);
extern void *arena_allocate_counted_list0(s32 heap, u32 size);
extern void *arena_allocate_counted_flagged_list0(u32 count, u32 size);
extern void* arena_allocate_tracked(int size);
extern void actor_switch_motion(s32 target, FieldActor *context, f32 phase);
extern void script_request_queue(int identifier);
extern void script_request_queue_tag1(int id);
extern void sound_sequences_apply_levels(void);
extern void sound_sequences_scale_master(s32 value);
extern void task_release(void* ptr);
extern ShipHandleSequenceTaskCreateObject *task_create_payload_after_parent(void *allocator, void *callback, s32 size);
extern void* task_create_after_parent(void* parent, void (*callback)(void));
extern void task_set_index_limit(s32 value);
extern void texture_cache_release_list(void *resource, s32 mode);
extern void texture_cache_register_list(void *resource);
extern void camera_capture_target(void);
extern u32 game_rand(void);
extern int fn_8025EF48(const char *, const char *, u32);
extern double fn_802622D8(double value);
extern double fn_80262840(double value);
extern void primitive_textured_strip_3d(ShipDrawRibbonVertex *vertices, s32 count, s32 mode);
extern void render_matrix_transform_direction(ShipObjectScreenExtentMatrix matrix, const Vec3f *source, Vec3f *destination);
extern void render_matrix_copy_current_out(ShipObjectScreenExtentMatrix matrix);
extern void render_matrix_get_translation(f32 matrix[12], Vec3f *output);
extern void vector_cross_product(Vec3f *first, Vec3f *second, Vec3f *out);
extern void render_matrix_rotate_yxz(f32 matrix[12], s32 x, s32 y, s32 z);
extern float vector_length(SkiesRouteVec3 *);
extern void render_matrix_translate(f32 matrix[12], f32 x, f32 y, f32 z);
extern void render_matrix_set_identity(f32 matrix[12]);
extern f32 vector_normalise(Vec3f *vector);
extern void render_texture_bind_current_list(s32 index);
extern s32 render_texture_select_list(void *resource);
extern void *memset(void *dst, s32 value, u32 size);

void ship_shot_tama00_place(EffectState *state, ReferenceState *reference);
int ship_shot_tama00_callback_true(void);
void ship_cannon_effect_route_setup(ShipCannonEffectRouteSetupState *state, ShipCannonEffectRouteSetupOwner *owner);
s32 ship_shot_transition_task(FieldActor *owner);
void ship_shot_tama01_route_task(ShipShotTama01RouteTaskTask *task);
int ship_shot_tama01_callback_true(void);
void ship_shot_tama01_place(ShipShotTama01PlaceEffectState *state, ReferenceState *reference);
void ship_object_screen_extent(ShipObjectScreenExtentOutput *output, ShipObjectScreenExtentInput *input);
void ship_cannon_effect_anchor_setup(ShipCannonEffectAnchorSetupObject *object, ShipCannonEffectAnchorSetupOwner *owner);
s32 ship_shot_tama01_step(ShipShotTama01StepOwner *owner);
int ship_pad_vibration_callback_13_true(void);
int ship_pad_vibration_callback_0_true(void);
void ship_pad_vibration_pattern_step(ShipPadVibrationPatternStepObj *obj);
ShipHandleSequenceTaskCreateObject *ship_handle_sequence_task_create(s32 handle, SourceEntry *source);
ShipPadVibrationPatternStartObj *ship_pad_vibration_pattern_start(void *unused, ShipPadVibrationPatternStartInit *init);
void ship_pad_vibration_script_task(ShipPadVibrationScriptTaskTask *task);
void ship_pad_vibration_task_step(ShipPadVibrationTaskStepObject *object);
void ship_rope_trail_reset(ShipRopeTrailResetData *data);
void ship_draw_ribbon(Vec3f *points, s32 count, f32 u0, f32 v0, f32 u1, f32 v1);
void ship_rope_trail_step(ShipRopeTrailStepData *data);
void ship_rope_trail_init(ShipRopeTrailInitOwner *owner);
void ship_route_resource_task(ShipRouteResourceTaskTask *task);
void ship_field_to_battle_transition_task(ShipFieldToBattleTransitionTask *task);
void ship_route_transition_request_fixed(void);
void ship_route_transition_request_stored(void);
void ship_route_transition_release(void);
void ship_route_transition_task_create(void);
void ship_escort_task(ShipEscortTaskSelf *self);
void ship_actor_task_work_block(Task *task);
void ship_route_callback_copy_transform(void *object);
void ship_escort_reinit_route(Outer* object);
int ship_effect_identifier_classify(int value);
void ship_spec_value_match_flag(f32 value, ShipSpecValueMatchFlagObject *object, ShipSpecValueMatchFlagSpec *spec);

/* --- 0x80120C64: "sb_tama00" effect placement --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the effect
 * state is the host record at actor +0x25C that sb_tama00_route_task allocates (0x90 bytes) and
 * ship_cannon_effect_route_setup and ship_shot_transition_task share: five host pointers from host +0x60 (node, path,
 * target, two resources) and the owner at host +0x88. The decomp's view puts `range`
 * and `bounds` after the floats at +0x48, which on a 64-bit host moves `bounds` to
 * host +0x60, so `state->bounds = &bounds` overwrote the node pointer that ship_shot_transition_task
 * reads later. In retail both sit in padding (+0x54, +0x58), and only this unit reads
 * them, so on the host they take free words of the host record instead (+0x58 and
 * +0x40); the target (`identifier`) stays at host +0x70.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes); Decision 0010 (private payloads).
 *
 * Reads the side's bounds (ship_side_gather_bounds) and picks the face from the side's selector
 * (ship_hit_cells_get_selector), or face 2 for a classed target (ship_effect_identifier_classify). With flag 0x100 it
 * places the effect at a random point on that face relative to the output transform
 * (class 1 along the route sample's direction) and stores it in the output position;
 * otherwise it only jitters the output height by the face's range.
 */

/* The "sb_tama00" effect state in the host layout sb_tama00_route_task, ship_cannon_effect_route_setup and
 * ship_shot_transition_task share (0x90 bytes, allocated at sb_tama00_route_task's sizeof). Retail keeps
 * range at +0x54 and bounds at +0x58; on the host bounds moves into the free words at
 * +0x3C..+0x47 so that neither reaches the node pointer at host +0x60. */

void ship_shot_tama00_place(EffectState *state, ReferenceState *reference)
{
    s32 rotation[3];
    Vec3f direction;
    f32 matrix[16];
    TransformSample reference_sample;
    TransformSample sample1;
    TransformSample sample0;
    Bounds bounds;
    Transform *output;
    Bounds *bounds_ptr;
    f32 *range;
    s32 identifier;
    s32 effect_class;
    s32 current;
    s32 reference_current;
    s32 delta;
    s8 selector;
    f32 px;
    f32 py;
    f32 pz;
    f32 x;
    f32 random_value;

    output = &state->output;
    reference_current = reference->current;
    current = output->rotation[1];
    delta = (s32)((u32)current - (u32)reference_current);
    bounds_ptr = &bounds;

    if (delta >= 0x8000) {
        do {
            delta = (s32)((u32)delta - 0x10000U);
        } while (delta >= 0x8000);
    } else if (delta < -0x8000) {
        do {
            delta = (s32)((u32)delta + 0x10000U);
        } while (delta < -0x8000);
    }

    identifier = *state->identifier;
    ship_side_gather_bounds(state->side, bounds_ptr);
    selector = ship_hit_cells_get_selector(state->side) & 3;
    effect_class = ship_effect_identifier_classify(identifier);
    if (effect_class != 0) {
        selector = 2;
    }
    state->bounds = bounds_ptr;

    if ((state->flags & 0x100) != 0) {
        render_matrix_set_identity(matrix);
        render_matrix_translate(matrix, output->position.x, output->position.y, output->position.z);
        render_matrix_rotate_yxz(matrix, output->rotation[0], output->rotation[1],
                     output->rotation[2]);

        if (selector == 0) {
            f32 extent0;
            f32 extent1;

            state->range = &bounds_ptr->value[13];
            range = state->range;
            state->current_x = state->bounds->value[2];

            extent0 = range[1];
            x = -extent0 + (extent0 + range[0]) * (3.0517578e-5f * (f32)(s32)game_rand());
            state->current_y = x;
            extent1 = range[3];
            x = -extent1 + (extent1 + range[2]) * (3.0517578e-5f * (f32)(s32)game_rand());
            state->current_z = x;
            state->mode = 1;
            if (state->current_y > 0.0f) {
                game_rand();
            } else {
                game_rand();
            }
            if (state->current_z > 0.0f) {
                game_rand();
            } else {
                game_rand();
            }
        }

        if (selector == 1) {
            f32 extent0;
            f32 extent1;

            state->range = &bounds_ptr->value[17];
            range = state->range;
            state->current_x = -state->bounds->value[3];

            extent0 = range[1];
            x = -extent0 + (extent0 + range[0]) * (3.0517578e-5f * (f32)(s32)game_rand());
            state->current_y = x;
            extent1 = range[2];
            x = -extent1 + (extent1 + range[3]) * (3.0517578e-5f * (f32)(s32)game_rand());
            state->current_z = x;
            state->mode = 2;
            if (state->current_y > 0.0f) {
                game_rand();
            } else {
                game_rand();
            }
            if (state->current_z > 0.0f) {
                game_rand();
            } else {
                game_rand();
            }
        }

        if (selector == 2) {
            f32 extent0;
            f32 extent1;

            state->range = &bounds_ptr->value[5];
            range = state->range;

            extent0 = range[2];
            x = -extent0 + (extent0 + range[3]) * (3.0517578e-5f * (f32)(s32)game_rand());
            state->current_x = x;
            extent1 = range[1];
            x = -extent1 + (extent1 + range[0]) * (3.0517578e-5f * (f32)(s32)game_rand());
            state->current_y = x;
            state->current_z = state->bounds->value[0];
            state->mode = 3;
            if (state->current_y > 0.0f) {
                game_rand();
            } else {
                game_rand();
            }
            if (state->current_z > 0.0f) {
                game_rand();
            } else {
                game_rand();
            }
        }

        if (selector == 3) {
            f32 extent0;
            f32 extent1;

            state->range = &bounds_ptr->value[9];
            range = state->range;

            extent0 = range[3];
            x = -extent0 + (extent0 + range[2]) * (3.0517578e-5f * (f32)(s32)game_rand());
            state->current_x = x;
            extent1 = range[1];
            x = -extent1 + (extent1 + range[0]) * (3.0517578e-5f * (f32)(s32)game_rand());
            state->current_y = x;
            state->current_z = -state->bounds->value[1];
            state->mode = 4;
            if (state->current_y > 0.0f) {
                game_rand();
            } else {
                game_rand();
            }
            if (state->current_z > 0.0f) {
                game_rand();
            } else {
                game_rand();
            }
        }

        if ((state->mode == 3) | (state->mode == 4)) {
            f32 adjustment = state->bounds->value[2] - state->bounds->value[3];
            state->current_x += adjustment * 0.5f;
        }
        if ((state->mode == 1) | (state->mode == 2)) {
            f32 adjustment = state->bounds->value[0] - state->bounds->value[1];
            state->current_z += adjustment * 0.5f;
        }
        state->current_y += state->bounds->value[4];

        if (effect_class == 1) {
            s32 sample_index = state->sample_index;
            ship_lane_table_sample(&reference_sample, 1, (f32)sample_index);
            ship_path_sample_forward(&sample0, 0, (f32)sample_index);
            ship_path_sample_forward(&sample1, 1, (f32)sample_index);

            direction.x = sample0.position.x - sample1.position.x;
            direction.y = sample0.position.y - sample1.position.y;
            direction.z = sample0.position.z - sample1.position.z;
            scene_light_direction_angles(&direction, rotation);

            render_matrix_translate(matrix, reference_sample.position.x,
                         reference_sample.position.y, reference_sample.position.z);
            render_matrix_rotate_yxz(matrix, rotation[0], rotation[1], rotation[2]);
            render_matrix_translate(matrix, state->current_x, state->current_y,
                         state->current_z);
        }

        if (effect_class == 2) {
            px = state->current_x;
            py = state->current_y;
            if ((s8)ship_hit_cells_get_selector(state->side) == 3) {
                pz = -state->bounds->value[1];
            } else {
                pz = state->current_z;
            }
            render_matrix_translate(matrix, px, py, pz);
        }

        if (effect_class == 0) {
            render_matrix_translate(matrix, state->current_x, state->current_y,
                         state->current_z);
        }

        render_matrix_get_translation(matrix, &output->position);
    } else {
        random_value = 3.0517578e-5f * (f32)(s32)game_rand();
        random_value = 5.0f * random_value - 2.5f;

        if (selector == 0) {
            state->range = &bounds_ptr->value[13];
            state->mode = 1;
        }
        if (selector == 1) {
            state->range = &bounds_ptr->value[17];
            state->mode = 2;
        }
        if (selector == 2) {
            state->range = &bounds_ptr->value[5];
            state->mode = 3;
        }
        if (selector == 3) {
            state->range = &bounds_ptr->value[9];
            state->mode = 4;
        }

        range = state->range;
        if (random_value >= 0.0f) {
            random_value += 1.5f * range[0];
        } else {
            random_value -= 1.5f * range[1];
        }
        output->position.y += random_value;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801213E8: "sb_tama00" route callbacks 0 and 13: return 1 --- */

/* "sb_tama00" (sb_tama00_route_task) route callbacks 0 and 13 stub. Always returns 1. */
/*
 * ship_shot_tama00_callback_true: "sb_tama00" route callbacks 0 and 13: return 1.
 *
 * Game: as titled.
 * In: none.
 * Out: 1.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_shot_tama00_callback_true(void) {
    return 1;
}

/* --- 0x801213F0: cannon effect route setup --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the owner is an
 * actor (a 0x270-byte payload), which keeps its retail layout: its +0x1E4 slot (the
 * route) is a guest address (the decomp's pointer at +0x1E4 moved to host +0x1E8 and
 * shifted +0x1ED..+0x22E). The route node is an actor too: its field record (+0x1C8)
 * and the record's parameter list (+0x10, model_data.h) are guest addresses; the
 * target is +0x3C into that list. The route is the owner's aux block, which keeps its
 * retail words (ship_gun_turret_task): its partner task at +0x10 is a guest address and its
 * records start at +0x14, where the decomp's host pointer put them at +0x18 and read
 * the partner with the first record's word as one pointer (the first ship battle's
 * cannon fire crashed on it). The effect state keeps the view the decomp declares.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * See decompiled source: resolves the two resources
 * (actor_find_by_id), sets the mode flags, picks the route record and node, derives the
 * duration (randomised unless the record fixes it), aims the low resource along the
 * route (ship_lane_sample_with_facing, angle_pitch_and_yaw_of_vector), binds it (ship_shot_tama00_place) and stores the start
 * position.
 */

/* The owner's aux block (0x88 bytes), retail layout (ship_gun_turret_task): the partner task at
 * +0x10 is a guest address and the 0x1C-byte records follow at +0x14. */

/*
 * ship_cannon_effect_route_setup: sets up a cannon effect that flies along a ship's route.
 *
 * Game: in a ship battle, starts one of the cannon-fire effects: resolves its two models,
 *   picks the route record and node from the firing ship's aux block, sets the flight's
 *   duration (random unless the record fixes it) and aims it along the route.
 * In: state, the effect state; owner, the firing ship's actor (aux block at +0x1E4:
 *   partner task at +0x10, 0x1C-byte records from +0x14; the node's field record).
 * Out: nothing.
 * Side effects: writes the effect state (mode flags, duration, start position), binds the
 *   low model (ship_shot_tama00_place), may draw from the battle RNG.
 * Confirmed: the Blackbeard replay's first cannon fire faulted at 0x1C8 (a null node) when
 *   it read the partner and the first record's word as one pointer (PR #91;
 *   the development notes "The first turn"); behaviour from
 *   the decompiled source.
 */
void ship_cannon_effect_route_setup(ShipCannonEffectRouteSetupState *state, ShipCannonEffectRouteSetupOwner *owner) {
    ShipCannonEffectRouteSetupNode *node;
    ShipCannonEffectRouteSetupRoute *route;
    u16 id_low;
    s32 duration;
    s32 mode;
    s32 record_duration;
    Vec3f delta;
    u16 id_high;
    void *resource_low;
    void *resource_high;
    Vec3f *position;
    Vec3f *angles;
    f32 x;
    f32 y;
    f32 z;

    route = HOST(owner->route_1E4);
    if (route == 0) {
        return;
    }

    id_high = owner->id_22E;
    state->id_16 = id_high;
    resource_high = actor_find_by_id(id_high);
    state->resource_6C = resource_high;
    if (resource_high == 0) {
        return;
    }

    id_low = owner->id_22C;
    state->id_14 = id_low;
    resource_low = actor_find_by_id(id_low);
    state->resource_68 = resource_low;
    if (resource_low == 0) {
        return;
    }

    mode = owner->mode_1ED;
    if (mode != 0) {
        state->flags_00 |= 0x10200U;
    } else if (owner->variant_1EE != 0) {
        state->flags_00 |= 0x10000U;
    } else {
        script_request_queue_tag1(id_low);
    }

    if (owner->randomize_1F0 != 0) {
        state->flags_00 |= 0x20000U;
    }

    position = &owner->position_38;
    state->path_60 = &route->records[mode];
    node = ((void *)TASK_SLOT0((SkiesTask *)HOST(route->root_10)));
    state->node_5C = node;
    state->target_64 = (u8 *)HOST(((ShipCannonEffectRouteSetupNodeLink *)HOST(node->link_1C8))->object_10) + 0x3C;

    duration = (s32)(0.1f * points_distance_or_zero(&node->position_38,
                                                position) +
                     1.0f);
    if (duration > 0x32) {
        duration = 0x32;
    }
    record_duration = route->records[mode].duration_10;
    angles = &state->aux_24;
    state->duration_08 = duration;

    if (record_duration == 0) {
        if ((((s32 (*)(void))game_rand)() & 1) != 0) {
            duration = (s32)((f32)duration +
                (20.0f * (3.0517578e-5f * (f32)((s32 (*)(void))game_rand)()) + 10.0f));
        } else {
            duration = (s32)((f32)duration -
                (20.0f * (3.0517578e-5f * (f32)((s32 (*)(void))game_rand)()) + 10.0f));
        }
    } else {
        state->flags_00 |= 0x100;
    }

    ship_lane_sample_with_facing(angles, ship_entry_index_by_id(node->identifier_17A),
                (f32)duration);
    point_difference(&delta, angles, position);
    angle_pitch_and_yaw_of_vector((s32 *)((u8 *)state->resource_68 + 0x44), &delta);
    ship_shot_tama00_place(state, state->resource_68);
    x = position->x;
    y = position->y;
    z = position->z;
    state->vector_18.z = z;
    state->vector_18.y = y;
    state->vector_18.x = x;
    state->flags_00 |= 1;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80121680: advance a guarded transform transition --- */

/*
 * ship_shot_transition_task: advance a guarded transform transition.
 *
 * Game: waits for readiness, counts, and builds the source-to-target matrix at the handoff state.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the task.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_shot_transition_task(FieldActor *owner) {
    FieldActor *context;
    ShipShotTransitionTaskState *state;
    ShipShotTransitionTaskTransform *end;
    ShipShotTransitionTaskCounter *counter;

    context = actor_script_target(owner);
    if (((ShipShotTransitionTaskReadyState *)skies_host_address(((ShipShotTransitionTaskReadyChild *)skies_host_address(context->node_1D8))->state))->state_19 != 2) {
        return 0;
    }

    state = ((ShipShotTransitionTaskState *)skies_host_address(owner->slots_25C));
    if (state == 0) {
        return 0;
    }

    if ((state->flags_00 & 1) == 0) {
        ship_cannon_effect_route_setup(state, context);
        return 0;
    }

    end = (ShipShotTransitionTaskTransform *)&state->end_24;
    counter = state->counter_60;
    state->counter_04++;
    if ((state->flags_00 & 2) != 0) {
        if (state->counter_04 >= 0x3C) {
            state->flags_00 |= 0x80000000;
        }

        {
            ShipShotTransitionTaskMatrix matrix;
            end = state->source_5C;
            {
                ShipShotTransitionTaskTransform *target = state->target_6C;

                render_matrix_set_identity(&matrix);
                render_matrix_translate(&matrix, end->position_38.x,
                            end->position_38.y, end->position_38.z);
                render_matrix_rotate_yxz(&matrix, end->rotation_44[0],
                            end->rotation_44[1], end->rotation_44[2]);
                render_matrix_translate(&matrix, state->current_48.x,
                            state->current_48.y, state->current_48.z);
                render_matrix_get_translation(&matrix, &target->position_38.x);
            }
        }
    } else {
      if ((state->flags_00 & 0x100) != 0) {
        if (state->counter_04 >= state->duration_08) {
            state->counter_04 = 0;
            counter->count_14++;
            counter->count_18--;
            state->actor_70->active_1EF = 1;
            if ((state->flags_00 & 0x20000) == 0) {
                state->flags_00 |= 2;
                script_request_queue(state->identifier_14);
                script_request_queue_tag1(state->identifier_16);
                {
                    ShipShotTransitionTaskMatrix matrix;
                    ShipShotTransitionTaskTransform *source;
                    ShipShotTransitionTaskTransform *target;

                    source = state->source_5C;
                    target = state->target_6C;

                    render_matrix_set_identity(&matrix);
                    render_matrix_translate(&matrix, source->position_38.x,
                                source->position_38.y, source->position_38.z);
                    render_matrix_rotate_yxz(&matrix, source->rotation_44[0],
                                source->rotation_44[1], source->rotation_44[2]);
                    render_matrix_translate(&matrix, state->current_48.x,
                                state->current_48.y, state->current_48.z);
                    render_matrix_get_translation(&matrix, &target->position_38.x);
                }
            } else {
                state->flags_00 |= 0x80000000;
                script_request_queue(state->identifier_14);
            }
        }
    } else if (state->counter_04 >= state->duration_08 + 0x1E) {
        state->counter_04 = 0;
        state->flags_00 |= 0x80000000;
        script_request_queue(state->identifier_14);
        state->actor_70->active_1EF = 1;
    }

    if ((state->flags_00 & 0x10000) == 0) {
        f32 t;

        t = (f32)state->counter_04 / (f32)state->duration_08;
        vec3_lerp_points(&state->output_68->position_38, t,
                    &state->start_18, (Vec3f *)end);
    }
    }

    return 1;
}

/* --- 0x80121918: "sb_tama01" route task callback --- */

/*
 * Departure from the decomp: the
 * task's actor (its 0x270-byte payload, task slot 0 at host +0x28 as task.h has it)
 * keeps its retail layout, and its effect state slot (+0x25C) is a guest address. The
 * effect state (retail 0x84 bytes) is private to this unit, ship_cannon_effect_anchor_setup, ship_shot_tama01_place
 * and ship_shot_tama01_step, which now agree on ship_cannon_effect_anchor_setup's host layout (0xA0 bytes). The
 * decomp's view put its resource (retail +0x30) on host +0x30, where ship_cannon_effect_anchor_setup
 * keeps the model body pointer, so the done and kill paths freed the model's body; and
 * its owner at host +0x80, inside ship_cannon_effect_anchor_setup's anchor and past where ship_shot_tama01_step
 * reads it. So the state is allocated and cleared at sizeof, the resource is at host
 * +0x38 and the owner at host +0x98.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes); Decision 0009 (task header and actor layout) and Decision
 * 0010 (private payloads).
 *
 * State 0 marks the actor busy, allocates and clears the effect state, stores the
 * +0x1F1 value at +0x0C, creates the script state (actor_script_state_create) and installs
 * ship_shot_tama01_callback_true for slot 0 and slot 13. State 1 runs the script, clears the effect state
 * on a +0x1FB request and on a +0x1EC trigger starts the effect (state 2). State 2
 * binds the owner once, runs the script and the effect (ship_shot_tama01_step) and, when the
 * effect finishes, frees its resource and returns to state 1. State 0xFF (or an
 * inherited kill) frees the resource and the effect state and sets the kill flag.
 */

/* The effect state in the host layout ship_cannon_effect_anchor_setup declares (0xA0 bytes): its body
 * pointer (retail +0x2C) at host +0x30, so this unit's resource (retail +0x30) is at
 * host +0x38, and the owner (retail +0x7C) after the frame pointer at host +0x90. */

void ship_shot_tama01_route_task(ShipShotTama01RouteTaskTask *task) {
    FieldActor *owner = task->owner_24;
    ShipShotTama01RouteTaskState *state = HOST(owner->slots_25C);
    s32 mode;

    if ((task->flags_18 & 0x20) != 0) {
        task->state_19 = 0xFF;
    }

    mode = task->state_19;
    switch (mode) {
    case 0:
        task->timer_1B = 0xFA;
        owner->marker_26C = 1;
        state = arena_allocate_counted_list0(1, sizeof(ShipShotTama01RouteTaskState));
        memset(state, 0, sizeof(ShipShotTama01RouteTaskState));
        state->value_0C = owner->secondary;
        owner->slots_25C = GUEST(state);
        owner->pending = 0;
        actor_script_state_create(task);
        script_handler_install(owner, 0, ship_shot_tama01_callback_true);
        script_handler_install(owner, 0x0D, ship_shot_tama01_callback_true);
        task->state_19 = 1;
        break;
    case 1:
        script_actor_step(owner);
        if (owner->active == 1) {
            memset(state, 0, sizeof(ShipShotTama01RouteTaskState));
            owner->active = 0;
        }
        if (owner->enabled_1EC != 0) {
            owner->pending = 1;
            task->state_19 = 2;
            state->value_0C = owner->secondary;
        }
        break;
    case 2:
        if (owner->pending == 1) {
            state->owner_7C = owner;
            owner->pending = 0;
        }
        script_actor_step(owner);
        ship_shot_tama01_step(owner);
        if ((state->flags_00 & (s32)0x80000000) != 0) {
            if (state->resource_30 != 0) {
                arena_free_list0(state->resource_30);
                state->resource_30 = 0;
            }
            owner->enabled_1EC = 0;
            owner->active = 1;
            task->state_19 = 1;
        }
        break;
    case 0xFE:
        break;
    case 0xFF:
        if (state != 0) {
            if (state->resource_30 != 0) {
                arena_free_list0(state->resource_30);
                state->resource_30 = 0;
            }
            if (owner->slots_25C != 0) {
                arena_free_list0(HOST(owner->slots_25C));
                owner->slots_25C = 0;
            }
        }
        task->flags_18 |= 0x40;
        break;
    default:
        break;
    }
}

/* --- 0x80121B1C: "sb_tama01" route callbacks 0 and 13: return 1 --- */

/* "sb_tama01" (ship_shot_tama01_route_task) route callbacks 0 and 13 stub. Always returns 1. */
/*
 * ship_shot_tama01_callback_true: "sb_tama01" route callbacks 0 and 13: return 1.
 *
 * Game: as titled.
 * In: none.
 * Out: 1.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_shot_tama01_callback_true(void) {
    return 1;
}

/* --- 0x80121B24: "sb_tama01" effect placement --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the effect
 * state is the host record at actor +0x25C that ship_shot_tama01_route_task allocates and
 * ship_cannon_effect_anchor_setup and ship_shot_tama01_step fill and step. The decomp's view places `range`,
 * `bounds` and `identifier` after retail padding, which on a 64-bit host lands
 * `bounds` (a stack address) on host +0x68, `identifier` at +0x88 (past the 0x84
 * bytes allocated) and the output at +0x38, where ship_cannon_effect_anchor_setup writes the angles at
 * host +0x40. This view follows ship_cannon_effect_anchor_setup's host layout: the output at host +0x40,
 * range and bounds (retail +0x5C/+0x60, read only here) in the free words at host
 * +0x58/+0x60, and the target's frame at host +0x90.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes); Decision 0010 (private payloads).
 *
 * Reads the side's bounds (ship_side_gather_bounds) and picks the face from the side's selector
 * (ship_hit_cells_get_selector), or face 2 for a classed target (ship_effect_identifier_classify). With flag 1 it places
 * the effect at a random point on that face relative to the output transform (class 1
 * along the route sample's direction) and stores it in the output position; otherwise
 * it only jitters the output height by the face's range.
 */

/* The "sb_tama01" effect state in the host layout ship_cannon_effect_anchor_setup declares (ship_shot_tama01_route_task
 * allocates it at 0xA0 host bytes): the scalars keep their retail offsets up to +0x2C,
 * then each host pointer takes 8 bytes. Retail keeps range at +0x5C and bounds at
 * +0x60; on the host they take the free words after the output rotation. */

void ship_shot_tama01_place(ShipShotTama01PlaceEffectState *state, ReferenceState *reference)
{
    s32 rotation[3];
    Vec3f direction;
    f32 matrix[16];
    TransformSample reference_sample;
    TransformSample sample1;
    TransformSample sample0;
    Bounds bounds;
    Transform *output;
    Bounds *bounds_ptr;
    f32 *range;
    s32 identifier;
    s32 effect_class;
    s32 current;
    s32 reference_current;
    s32 delta;
    s8 selector;
    f32 target_x;
    f32 target_y;
    f32 x;
    f32 random_value;

    output = &state->output;
    reference_current = reference->current;
    current = output->rotation[1];
    delta = (s32)((u32)current - (u32)reference_current);
    bounds_ptr = &bounds;

    if (delta >= 0x8000) {
        do {
            delta = (s32)((u32)delta - 0x10000U);
        } while (delta >= 0x8000);
    } else if (delta < -0x8000) {
        do {
            delta = (s32)((u32)delta + 0x10000U);
        } while (delta < -0x8000);
    }

    identifier = *state->identifier;
    ship_side_gather_bounds(state->side, bounds_ptr);
    selector = ship_hit_cells_get_selector(state->side) & 3;
    effect_class = ship_effect_identifier_classify(identifier);
    if (effect_class != 0) {
        selector = 2;
    }
    state->bounds = bounds_ptr;

    if ((state->flags & 1) != 0) {
        render_matrix_set_identity(matrix);
        render_matrix_translate(matrix, output->position.x, output->position.y, output->position.z);
        render_matrix_rotate_yxz(matrix, output->rotation[0], output->rotation[1],
                     output->rotation[2]);

        if (selector == 0) {
            f32 extent0;
            f32 extent1;

            state->range = &bounds_ptr->value[13];
            range = state->range;
            state->current_x = state->bounds->value[2];

            extent0 = range[1];
            x = -extent0 + (extent0 + range[0]) * (3.0517578e-5f * (f32)(s32)game_rand());
            state->current_y = x;
            extent1 = range[3];
            x = -extent1 + (extent1 + range[2]) * (3.0517578e-5f * (f32)(s32)game_rand());
            state->current_z = x;
            state->mode = 1;
            if (state->current_y > 0.0f) {
                game_rand();
            } else {
                game_rand();
            }
            if (state->current_z > 0.0f) {
                game_rand();
            } else {
                game_rand();
            }
        }

        if (selector == 1) {
            f32 extent0;
            f32 extent1;

            state->range = &bounds_ptr->value[17];
            range = state->range;
            state->current_x = -state->bounds->value[3];

            extent0 = range[1];
            x = -extent0 + (extent0 + range[0]) * (3.0517578e-5f * (f32)(s32)game_rand());
            state->current_y = x;
            extent1 = range[2];
            x = -extent1 + (extent1 + range[3]) * (3.0517578e-5f * (f32)(s32)game_rand());
            state->current_z = x;
            state->mode = 2;
            if (state->current_y > 0.0f) {
                game_rand();
            } else {
                game_rand();
            }
            if (state->current_z > 0.0f) {
                game_rand();
            } else {
                game_rand();
            }
        }

        if (selector == 2) {
            f32 extent0;
            f32 extent1;

            state->range = &bounds_ptr->value[5];
            range = state->range;

            extent0 = range[2];
            x = -extent0 + (extent0 + range[3]) * (3.0517578e-5f * (f32)(s32)game_rand());
            state->current_x = x;
            extent1 = range[1];
            x = -extent1 + (extent1 + range[0]) * (3.0517578e-5f * (f32)(s32)game_rand());
            state->current_y = x;
            state->current_z = state->bounds->value[0];
            state->mode = 3;
            if (state->current_y > 0.0f) {
                game_rand();
            } else {
                game_rand();
            }
            if (state->current_z > 0.0f) {
                game_rand();
            } else {
                game_rand();
            }
        }

        if (selector == 3) {
            f32 extent0;
            f32 extent1;

            state->range = &bounds_ptr->value[9];
            range = state->range;

            extent0 = range[3];
            x = -extent0 + (extent0 + range[2]) * (3.0517578e-5f * (f32)(s32)game_rand());
            state->current_x = x;
            extent1 = range[1];
            x = -extent1 + (extent1 + range[0]) * (3.0517578e-5f * (f32)(s32)game_rand());
            state->current_y = x;
            state->current_z = -state->bounds->value[1];
            state->mode = 4;
            if (state->current_y > 0.0f) {
                game_rand();
            } else {
                game_rand();
            }
            if (state->current_z > 0.0f) {
                game_rand();
            } else {
                game_rand();
            }
        }

        if ((state->mode == 3) | (state->mode == 4)) {
            f32 adjustment = state->bounds->value[2] - state->bounds->value[3];
            state->current_x += adjustment * 0.5f;
        }
        if ((state->mode == 1) | (state->mode == 2)) {
            f32 adjustment = state->bounds->value[0] - state->bounds->value[1];
            state->current_z += adjustment * 0.5f;
        }
        state->current_y += state->bounds->value[4];

        if (effect_class == 1) {
            s32 sample_index = state->sample_index;
            ship_lane_table_sample(&reference_sample, 1, (f32)sample_index);
            ship_path_sample_forward(&sample0, 0, (f32)sample_index);
            ship_path_sample_forward(&sample1, 1, (f32)sample_index);

            direction.x = sample0.position.x - sample1.position.x;
            direction.y = sample0.position.y - sample1.position.y;
            direction.z = sample0.position.z - sample1.position.z;
            scene_light_direction_angles(&direction, rotation);

            render_matrix_translate(matrix, reference_sample.position.x,
                         reference_sample.position.y, reference_sample.position.z);
            render_matrix_rotate_yxz(matrix, rotation[0], rotation[1], rotation[2]);
            render_matrix_translate(matrix, state->current_x, state->current_y,
                         state->current_z);
        }

        if (effect_class == 2) {
            f32 z;

            target_x = state->current_x;
            target_y = state->current_y;
            if ((s8)ship_hit_cells_get_selector(state->side) == 3) {
                z = -state->bounds->value[1];
            } else {
                z = state->current_z;
            }
            render_matrix_translate(matrix, target_x, target_y, z);
        }

        if (effect_class == 0) {
            render_matrix_translate(matrix, state->current_x, state->current_y,
                         state->current_z);
        }

        render_matrix_get_translation(matrix, &output->position);
    } else {
        random_value = (f32)(s32)game_rand() * 3.0517578e-5f;
        random_value = 10.0f * random_value - 5.0f;

        if (selector == 0) {
            state->range = &bounds_ptr->value[13];
            state->mode = 1;
        }
        if (selector == 1) {
            state->range = &bounds_ptr->value[17];
            state->mode = 2;
        }
        if (selector == 2) {
            state->range = &bounds_ptr->value[5];
            state->mode = 3;
        }
        if (selector == 3) {
            state->range = &bounds_ptr->value[9];
            state->mode = 4;
        }

        range = state->range;
        if (random_value >= 0.0f) {
            random_value += 1.5f * range[0];
        } else {
            random_value -= 1.5f * range[1];
        }
        output->position.y += random_value;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801222A8: project an object's bounds to a screen extent --- */

/*
 * ship_object_screen_extent: project an object's bounds to a screen extent.
 *
 * Game: projects through the current view and writes the extent.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_object_screen_extent(ShipObjectScreenExtentOutput *output, ShipObjectScreenExtentInput *input)
{
    ShipObjectScreenExtentMatrix matrix;
    Vec3f projected;
    Vec3f translation;
    Vec3f *bounds = &input->bounds_38;
    f32 scale = projection_state[3];
    f32 ratio;
    f32 spread;
    f64 amount;

    render_matrix_copy_current_out(matrix);
    render_matrix_transform_direction(matrix, bounds, &projected);
    ((void (*)(ShipObjectScreenExtentMatrix, Vec3f *))render_matrix_get_translation)(matrix, &translation);
    projected.x += translation.x;
    projected.y += translation.y;
    projected.z += translation.z;
    ratio = 1.0f / projected.z;
    spread = 1.0f / (projection_state[6] * (ratio * projection_state[8]));
    output->x_14 = bounds->x;
    output->z_1C = bounds->z;
    amount = __fabs(-scale * spread);
    output->y_18 = bounds->y + amount;
}

/* --- 0x8012239C: cannon effect anchor setup --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the
 * owner is an actor (a 0x270-byte payload), which keeps its retail layout: its +0x1E4
 * slot (the route context) is a guest address (the decomp's pointer at +0x1E4 moved to
 * host +0x1E8). The route target is an actor too: its field record (+0x1C8) and the
 * record's parameter list (+0x10, model_data.h) are guest addresses; the frame is
 * +0x3C into that list. The route context is the owner's aux block, which keeps its
 * retail words (ship_gun_turret_task): its partner task at +0x10 is a guest address and the
 * anchor stays at +0x68, where the decomp's host pointer moved it to +0x6C. The effect
 * state keeps the view the decomp declares.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Resolves the two models (actor_find_by_id) from +0x22E and +0x22C, returning on null,
 * binds the body, the anchor (flag 1 when it is set) and the route target, places the
 * effect (ship_object_screen_extent), derives the level from the distance (at most 50), aims the low
 * model along the route (ship_lane_sample_with_facing, angle_pitch_and_yaw_of_vector), binds it (ship_shot_tama01_place) and sets
 * flag 0x40000000.
 */

/* The owner's aux block (0x88 bytes), retail layout (ship_gun_turret_task): the partner task at
 * +0x10 is a guest address. */

/* The "sb_tama01" effect state's host layout (ship_shot_tama01_route_task allocates 0xA0 bytes;
 * ship_shot_tama01_place and ship_shot_tama01_step follow it): ship_shot_tama01_route_task's resource at host +0x38 and
 * the owner at host +0x98 come after these. */

/*
 * ship_cannon_effect_anchor_setup: sets up a ship-battle effect bound to the ship's route anchor
 *   (ship_shot_tama01_step's kind).
 *
 * Game: in a ship battle, starts a cannon effect: resolves its two models, binds the body,
 *   the route anchor and target, places it, and sets its level from the distance (at most
 *   50).
 * In: object, the effect; owner, the firing ship's actor (aux block at +0x1E4: partner
 *   task +0x10, anchor +0x68; the target's field record).
 * Out: nothing.
 * Side effects: places the effect (ship_object_screen_extent), binds the low model (ship_shot_tama01_place), sets
 *   flag 0x40000000.
 * Confirmed: fixed with ship_cannon_effect_route_setup when the Blackbeard replay's first cannon fire crashed
 *   (it read the anchor at +0x6C) (PR #91; the development notes "The first
 *   turn").
 */
void ship_cannon_effect_anchor_setup(ShipCannonEffectAnchorSetupObject *object, ShipCannonEffectAnchorSetupOwner *owner)
{
    u16 id;
    ShipCannonEffectAnchorSetupTarget *target;
    s32 level;
    Vec3f *position;
    Vec3f *angles;
    ShipCannonEffectAnchorSetupContext *context;
    ShipCannonEffectAnchorSetupModel *model;
    Vec3f delta;
    ShipCannonEffectAnchorSetupAnchor *anchor;

    context = HOST(owner->context_1E4);
    if (context == 0) {
        return;
    }
    id = owner->id_22E;
    object->id_66 = id;
    model = actor_find_by_id(id);
    object->model_70 = model;
    if (model == 0) {
        return;
    }
    id = owner->id_22C;
    object->id_64 = id;
    model = actor_find_by_id(id);
    object->model_6C = model;
    if (model == 0) {
        return;
    }
    object->body_2C = object->model_70->body_38;
    script_request_queue_tag1(id);
    anchor = &context->anchor_68;
    object->anchor_74 = anchor;
    if (anchor->flag_10 != 0) {
        object->flags_00 |= 1;
    }
    target = ((ShipCannonEffectAnchorSetupTarget *)TASK_SLOT0((SkiesTask *)HOST(context->slot_10)));
    object->target_68 = target;
    object->frame_78 = (u8 *)HOST(((ShipCannonEffectAnchorSetupTargetLink *)HOST(target->link_1C8))->frame_10) + 0x3C;
    ship_object_screen_extent(object, owner);
    position = &object->position_14;
    level = (s32)(0.2f * points_distance_or_zero(&target->position_38, position) + 1.0f);
    if (level > 50) {
        level = 50;
    }
    object->level_08 = level;
    angles = &object->angles_38;
    ship_lane_sample_with_facing(angles, ((s32 (*)(s32))ship_entry_index_by_id)(target->kind_17A), (f32)level);
    point_difference(&delta, angles, position);
    angle_pitch_and_yaw_of_vector(object->model_6C->rotation_44, &delta);
    ship_shot_tama01_place(object, object->model_6C);
    object->flags_00 |= 0x40000000u;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80122508: "sb_tama01" effect step --- */

/*
 * Departure from the decomp: the owner is an
 * actor (a 0x270-byte payload) in its retail layout, whose effect state slot (+0x25C)
 * and script state slot (+0x1D8, and that state's +0x04 child) are guest addresses.
 * The effect state is the host record ship_shot_tama01_route_task allocates; the decomp's view puts
 * the end/rotation at host +0x38 and the six pointers at host +0x68..+0x97, where
 * ship_cannon_effect_anchor_setup writes the angles at host +0x40, the target at host +0x70 and the frame
 * at host +0x90, so every pointer read took the neighbouring field, and the owner
 * (host +0x90) was read past the allocation. This view follows ship_cannon_effect_anchor_setup's host
 * layout, with the owner at host +0x98 where ship_shot_tama01_route_task stores it.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes); Decision 0009 (actor layout) and Decision 0010 (private
 * payloads).
 *
 * Once the script state is 2: sets the effect up (ship_cannon_effect_anchor_setup) until flag 0x40000000
 * is set; then counts frames. Before flag 0x100 it moves the output along the path
 * (vec3_lerp_points) and, for an anchored effect, at the duration bumps the counters, wakes
 * the owner (+0x1EF), sets flag 0x100, plays the second sound and places the target
 * on the transform; an unanchored one ends 150 frames after the duration. With flag
 * 0x100 it keeps the target on the transform and ends after 20 frames.
 */

/* The effect state in the host layout ship_cannon_effect_anchor_setup declares (ship_shot_tama01_route_task allocates
 * 0xA0 bytes): the body and resource pointers (retail +0x2C, +0x30) at host +0x30 and
 * +0x38, the end/angles at host +0x40, range and bounds (ship_shot_tama01_place) at host +0x58
 * and +0x60, then the ids and six host pointers from host +0x6C. */

s32 ship_shot_tama01_step(ShipShotTama01StepOwner *owner) {
    ShipShotTama01StepContext *context;
    ShipShotTama01StepState *state;

    context = actor_script_target(owner);
    if (((ShipShotTransitionTaskReadyState *)HOST(((ShipShotTama01StepReadyChild *)HOST(context->child_1D8))->state))->state_19 != 2) {
        return 0;
    }

    state = HOST(owner->state_25C);
    if (state == 0) {
        return 0;
    }

    if ((state->flags_00 & 0x40000000) == 0) {
        ship_cannon_effect_anchor_setup(state, context);
        return 0;
    }

    state->counter_04++;
    if ((state->flags_00 & 0x100) != 0) {
        if (state->counter_04 >= 0x14) {
            ((s32 (*)(u32))script_request_queue)(state->identifier_64);
            state->flags_00 |= 0x80000000;
        }

        {
            ShipShotTransitionTaskMatrix matrix;
            ShipShotTransitionTaskTransform *transform = state->transform_68;
            ShipShotTransitionTaskTransform *target = state->target_70;

            render_matrix_set_identity(&matrix);
            render_matrix_translate(&matrix, transform->position_38.x,
                        transform->position_38.y, transform->position_38.z);
            render_matrix_rotate_yxz(&matrix, transform->rotation_44[0],
                        transform->rotation_44[1], transform->rotation_44[2]);
            render_matrix_translate(&matrix, state->current_20.x,
                        state->current_20.y, state->current_20.z);
            render_matrix_get_translation(&matrix, &target->position_38.x);
        }
    } else {
        f32 t;
        ShipShotTransitionTaskCounter *counter = state->counter_74;

        t = (f32)state->counter_04 / (f32)state->duration_08;
        vec3_lerp_points(&state->output_6C->position_38, t,
                    &state->start_14, &state->end_38);

        if ((state->flags_00 & 1) != 0) {
            if (state->counter_04 >= state->duration_08) {
                state->counter_04 = 0;
                counter->count_14++;
                counter->count_18--;
                state->owner_7C->active_1EF = 1;
                state->flags_00 |= 0x100;
                script_request_queue_tag1(state->identifier_66);

                {
                    ShipShotTransitionTaskMatrix matrix;
                    ShipShotTransitionTaskTransform *transform = state->transform_68;
                    ShipShotTransitionTaskTransform *target = state->target_70;

                    render_matrix_set_identity(&matrix);
                    render_matrix_translate(&matrix, transform->position_38.x,
                                transform->position_38.y, transform->position_38.z);
                    render_matrix_rotate_yxz(&matrix, transform->rotation_44[0],
                                transform->rotation_44[1], transform->rotation_44[2]);
                    render_matrix_translate(&matrix, state->current_20.x,
                                state->current_20.y, state->current_20.z);
                    render_matrix_get_translation(&matrix, &target->position_38.x);
                }
            }
        } else if (state->counter_04 >= state->duration_08 + 0x96) {
            state->flags_00 |= 0x80000000;
            ((s32 (*)(u32))script_request_queue)(state->identifier_64);
            state->owner_7C->active_1EF = 1;
        }
    }

    return 1;
}

/* --- 0x80122768: "PadVibration" route callback 13: return 1 --- */

/* "PadVibration" (ship_pad_vibration_script_task) route callback 13 stub. Always returns 1. */
/*
 * ship_pad_vibration_callback_13_true: "PadVibration" route callback 13: return 1.
 *
 * Game: as titled.
 * In: none.
 * Out: 1.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_pad_vibration_callback_13_true(void) {
    return 1;
}

/* --- 0x80122770: "PadVibration" route callback 0: return 1 --- */

/* "PadVibration" (ship_pad_vibration_script_task) route callback 0 stub. Always returns 1. */
/*
 * ship_pad_vibration_callback_0_true: "PadVibration" route callback 0: return 1.
 *
 * Game: as titled.
 * In: none.
 * Out: 1.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_pad_vibration_callback_0_true(void) {
    return 1;
}

/* --- 0x80122778: step a pad-vibration pattern task --- */

/*
 * Departure from the decomp: the 0x98-byte pattern state keeps
 * the retail layout ship_handle_sequence_task_create already declares (channel word, counter +0x04, entry
 * index +0x08, entry count +0x0A, loops +0x0C/+0x10, packet +0x14, 31 entries from
 * +0x1C): it is allocated at 0x98 bytes (ship_handle_sequence_task_create, ship_pad_vibration_script_task) and ship_pad_vibration_script_task
 * polls the entry count at +0x0A. The decomp declares the channel as `void *`, which on
 * a 64-bit host moves every later field by 4 bytes and the entries 8 bytes past the
 * block. The channel is a pad number (rumble_channel_available compares it with 0), so it is a
 * 32-bit word, converted to the callees' pointer parameter.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Per frame of a pattern task created by ship_handle_sequence_task_create: re-sends the rumble packet,
 * advances to the next entry on its duration boundary, loops up to the loop limit,
 * then stops the motor, frees the state and kills the task.
 */

void ship_pad_vibration_pattern_step(ShipPadVibrationPatternStepObj *obj) {
    ShipPadVibrationPatternStepState *state = obj->state;
    u32 counter;
    u32 duration;

    state->counter++;
    duration = state->entries[state->entry_index].duration + 1;
    counter = state->counter;

    if (counter % duration != 0) {
        rumble_apply_packet((void *)(__INTPTR_TYPE__)state->handle, (s8 *)&state->unk14);
    } else {
        state->entry_index++;
        if (state->entries[state->entry_index].duration == 0) {
            state->loop_count++;
            if (state->loop_count >= state->loop_limit) {
                rumble_stop_and_clear((void *)(__INTPTR_TYPE__)state->handle); /* stop the motor */
                if (obj->state != 0) {
                    arena_free_list0(obj->state);
                    obj->state = 0;
                }
                obj->flags18 |= 0x40;
                return;
            }
            state->entry_index = 0;
        }
        rumble_apply_packet((void *)(__INTPTR_TYPE__)state->handle, (s8 *)&state->unk14);
        /* The packet above still carries the previous entry's bytes;
           the new entry takes effect on the next call. */
        state->counter = 0;
        state->active0 = state->entries[state->entry_index].unk0;
        state->active1 = state->entries[state->entry_index].unk1;
    }
}

/* --- 0x801228A0: create the task that plays a sequence of handle entries --- */

/*
 * ship_handle_sequence_task_create: create the task that plays a sequence of handle entries.
 *
 * Game: allocates the callback object and its animation state.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: allocates.
 * Confirmed: read from the decompiled source; not traced in a run
 */
ShipHandleSequenceTaskCreateObject *ship_handle_sequence_task_create(s32 handle, SourceEntry *source) {
    ShipHandleSequenceTaskCreateObject *object;
    void *raw_state;
    s32 i;
    ShipHandleSequenceTaskCreateState *state;
    ShipPadVibrationPatternStepEntry *destination;

    if (rumble_channel_available(handle) == 0) {
        return 0;
    }

    object = task_create_payload_after_parent(task_layer6, ship_pad_vibration_pattern_step, 0x28);
    if (object == 0) {
        return 0;
    }

    raw_state = arena_allocate_counted_list0(1, 0x98);
    object->state = raw_state;
    if (raw_state == 0) {
        object->flags18 |= 0x40;
        return 0;
    }

    state = object->state;
    state->handle = handle;
    state->entry_index = 0;
    state->loop_count = 0;
    state->counter = 0;
    for (i = 0, destination = state->entries; i < 31; i++) {
        destination->unk0 = source->unk_00;
        destination->unk1 = source->unk1_04;
        destination->duration = source->duration_08;
        if (destination->duration == 0) {
            state->loop_limit = (s8)destination->unk1;
            state->entry_count = i + 1;
            break;
        }
        destination++;
        source++;
    }

    if (i >= 31) {
        destination[-1].duration = 0;
        state->entry_count = 31;
        state->loop_limit = (s8)destination[-1].unk1;
    }

    state->unk14 = 1;
    state->unk15 = 0;
    state->unk18 = 0;
    state->active0 = state->entries[0].unk0;
    state->active1 = state->entries[0].unk1;

    return object;
}

/* --- 0x80122A00: start a pad-vibration pattern --- */

/*
 * Departure from the decomp: the 0x98-byte pattern state keeps
 * the retail layout ship_handle_sequence_task_create declares (channel word, counter +0x04, entry index
 * +0x08, entry count +0x0A, loops +0x0C/+0x10, packet +0x14, 31 entries from +0x1C):
 * ship_pad_vibration_script_task allocates it at 0x98 bytes and polls the entry count at +0x0A to see
 * the pattern finish. The decomp declares the channel as `void *`, which on a 64-bit
 * host moves every later field by 4 bytes (the count to +0x0E, the entries 8 bytes
 * past the block), so ship_pad_vibration_script_task read the counter's high half and saw the pattern
 * finished at once. The channel is a pad number (rumble_channel_available compares it with 0), so
 * it is a 32-bit word.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * For the PadVibration handler (ship_pad_vibration_script_task): when the channel has rumble
 * (rumble_channel_available), creates a task stepped by ship_pad_vibration_task_step holding the caller's data and
 * its state, and copies up to 31 script entries into the 0x98-byte state, the
 * sentinel's second byte giving the loop limit. Returns 0 if the channel has no rumble
 * or the task cannot be created.
 */

ShipPadVibrationPatternStartObj *ship_pad_vibration_pattern_start(void *unused, ShipPadVibrationPatternStartInit *init) {
    ShipPadVibrationPatternStartObj *obj;
    s32 i;
    SourceEntry *src;
    ShipHandleSequenceTaskCreateState *state;
    ShipPadVibrationPatternStepEntry *dst;

    if (rumble_channel_available((s32)(__INTPTR_TYPE__)init->handle) == 0) { /* rumble not available */
        return 0;
    }

    obj = task_create_payload_after_parent(task_layer6, ship_pad_vibration_task_step, 8);
    if (obj == 0) {
        return 0;
    }

    obj->init = init;
    i = 0;
    obj->state = init->state;
    state = init->state;
    src = init->entries;
    dst = state->entries;

    state->handle = (s32)(__INTPTR_TYPE__)init->handle;
    state->entry_index = 0;
    state->loop_count = 0;
    state->counter = 0;

    for (; i < 31; i++) {
        dst->unk0 = src->unk_00;
        dst->unk1 = src->unk1_04;
        dst->duration = src->duration_08;
        src++;
        if (dst->duration == 0) {
            state->entry_count = i + 1;
            state->loop_limit = (s8)dst->unk1;
            break;
        }
        dst++;
    }

    if (i >= 31) { /* no sentinel: truncate into the last slot */
        dst[-1].duration = 0;
        state->entry_count = 31;
        state->loop_limit = (s8)dst[-1].unk1;
    }

    /* Initial packet: first entry's level and second byte. */
    state->unk14 = 1;
    state->unk15 = 0;
    state->unk18 = 0;
    state->active0 = state->entries[0].unk0;
    state->active1 = state->entries[0].unk1;

    return obj;
}

/* --- 0x80122B34: PadVibration script task state machine --- */

/*
 * Departure from the decomp: the task's actor (its 0x270-byte payload, task slot 0 at host +0x28 as task.h has
 * it) keeps its retail layout: its field record (+0x1C8), script state (+0x1D8) and
 * vibration data (+0x25C) slots are guest addresses, and so is the record's parameter
 * list (+0x10, model_data.h), whose word at +0x24 is the pad channel (a u32 data word;
 * the decomp's pointer would read +0x28). active_pad_index is a 4-byte .sbss int
 * (symbols.txt), read as an int instead of an 8-byte pointer. The vibration data keeps
 * the view the decomp declares (four host pointers, which ship_pad_vibration_pattern_start and ship_pad_vibration_task_step
 * share), so it is allocated and cleared at its host size (0x20) instead of retail's
 * 0x10, which the task pointer at host +0x18 overran. The 0x98-byte pattern state keeps
 * its retail layout (ship_handle_sequence_task_create), with the entry count at +0x0A.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header and actor layout) and Decision 0010
 * (private payloads).
 *
 * See decompiled source: state 0 allocates the vibration data
 * and its 0x98-byte pattern state, creates the script state and installs ship_pad_vibration_callback_0_true
 * (slot 0) and ship_pad_vibration_callback_13_true (slot 13); state 1 runs the script; state 2 starts the
 * pattern from the record's parameter list (channel, fallback active_pad_index for
 * channels from 100) through ship_pad_vibration_pattern_start and returns to state 1 when the script and
 * the pattern are done; state 0xFF frees the pattern, the data and the script state
 * and sets the kill flag.
 */

void ship_pad_vibration_script_task(ShipPadVibrationScriptTaskTask *task) {
    FieldActor *owner;
    ShipPadVibrationScriptTaskData *data;
    SkiesTask *node;
    s32 state;

    owner = task->owner_24;
    data = HOST(owner->slots_25C);

    if ((task->flags_18 & 0x20) != 0) {
        task->state_19 = 0xFF;
    }

    state = task->state_19;
    if (state == 4) {
        return;
    }
    if (state < 4) {
        if (state == 1) {
            goto state_1;
        }
        if (state >= 1) {
            goto state_2_dispatch;
        }
        if (state >= 0) {
            goto state_0;
        }
        goto done;

state_2_dispatch:
        if (state >= 3) {
            goto done;
        }
        goto state_2;
    } else {
        if (state == 0xFF) {
            goto state_ff;
        }
        if (state >= 0xFF) {
            return;
        }
        return;
    }

state_0:
        task->timer_1B = 0xFA;
        owner->marker_26C = 1;
        data = arena_allocate_counted_list0(1, sizeof(ShipPadVibrationScriptTaskData));
        memset(data, 0, sizeof(ShipPadVibrationScriptTaskData));
        if ((data->state = (AnimationState *)arena_allocate_counted_list0(1, 0x98)) == 0) {
            if (data != 0) arena_free_list0(data);
            goto done;
        }
        owner->slots_25C = GUEST(data);
        data->task = task;
        owner->pending = 0;
        actor_script_state_create(task);
        script_handler_install(owner, 0, ship_pad_vibration_callback_0_true);
        script_handler_install(owner, 0x0D, ship_pad_vibration_callback_13_true);
        ((ShipPadVibrationScriptTaskSub *)HOST(owner->node_1D8))->field_1A0 = 0;
        task->state_19 = 1;
        goto done;
state_1:
        script_actor_step(owner);
        if (owner->active == 1) {
            owner->active = 0;
        }
        goto done;
state_2:
        if (owner->pending == 1) {
            u8 *cursor = (u8 *)HOST(((ScriptOwner *)HOST(owner->input))->script);
            data->handle = (void *)(__UINTPTR_TYPE__)((Script *)cursor)->handle;
            cursor = ((Script *)cursor)->entries;
            data->entries = cursor;
            if ((s32)(__INTPTR_TYPE__)data->handle >= 100) data->handle = (void *)(__INTPTR_TYPE__)active_pad_index;
            ship_pad_vibration_pattern_start(task, data);
            owner->pending = 0;
        }
        if (script_actor_step(owner) == 0 && data->state->count == 0) {
            task->state_19 = 1;
            owner->active = 1;
        }
        goto done;
state_ff:
        if (data->state != 0) {
            arena_free_list0(data->state);
            data->state = 0;
        }
        if (owner->slots_25C != 0) {
            arena_free_list0(HOST(owner->slots_25C));
            owner->slots_25C = 0;
        }
        actor_script_state_free(owner);
        task->flags_18 |= 0x40;

done:
    ;
}

/* --- 0x80122D5C: step a PadVibration pattern task --- */

/*
 * Departure from the decomp: the 0x98-byte pattern state keeps
 * the retail layout ship_handle_sequence_task_create declares (channel word, counter +0x04, entry index
 * +0x08, entry count +0x0A, loops +0x0C/+0x10, packet +0x14, 31 entries from +0x1C):
 * ship_pad_vibration_script_task allocates it at 0x98 bytes and polls the entry count at +0x0A to see
 * the pattern finish. The decomp declares the channel as `void *`, which on a 64-bit
 * host moves every later field by 4 bytes (the count to +0x0E, the entries 8 bytes
 * past the block), so ship_pad_vibration_script_task read the counter's high half and saw the pattern
 * finished at once. The channel is a pad number (rumble_channel_available compares it with 0), so
 * it is a 32-bit word.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Per frame of a task ship_pad_vibration_pattern_start created: without a state or data it reports the
 * error and ends; when the task is killed or the owner task leaves state 2 it clears
 * the entry count and ends. Otherwise it re-sends the rumble packet, advances to the
 * next entry on its duration boundary and loops up to the loop limit (0: forever),
 * clearing the entry count when the pattern ends.
 */

void ship_pad_vibration_task_step(ShipPadVibrationTaskStepObject *object)
{
    ShipPadVibrationTaskStepState *state = object->state;
    ShipPadVibrationTaskStepInit *init = object->init;
    u32 index;
    u32 current_index;
    u32 counter;
    u32 loop_limit;
    u32 duration;

    if (state == 0 || init == 0) {
        diagnostic_print_disabled((s32)0xffc0c0c0, ship_vibration_diagnostic, ship_vibration_source_name, 0x9f);
        state->entry_count = 0;
        object->flags |= 0x40;
        return;
    }

    if ((object->flags & 0x20) != 0 || init->owner->state != 2) {
        state->entry_count = 0;
        object->flags |= 0x40;
        return;
    }

    rumble_apply_packet(init->handle, (s8 *)&state->value14);
    counter = state->counter + 1;
    state->counter = counter;
    current_index = state->entry_index;
    duration = state->entries[current_index].duration;
    if (counter % duration != 0) {
        return;
    }

    index = current_index + 1;
    state->entry_index = (u16)index;
    if (state->entries[index & 0xffff].duration == 0) {
        loop_limit = state->loop_limit;
        if (loop_limit != 0 && ++state->loop_count >= loop_limit) {
            state->entry_count = 0;
            object->flags |= 0x40;
            return;
        }
        state->entry_index = 0;
    }

    state->counter = 0;
    state->active_first = state->entries[state->entry_index].first;
    state->active_second = state->entries[state->entry_index].second;
}

/* --- 0x80122ED8: reset a rope trail between its ends --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the trail at actor +0x25C is the
 * 0x744-byte block ship_route_resource_task allocates (retail size), which ship_rope_trail_init,
 * ship_rope_trail_step and ship_rope_trail_reset share. The decomp declares its two end objects
 * (+0x73C, +0x740) as `void *`, which on a 64-bit host land at +0x740 and +0x748 and
 * run past the block. They hold actors (actor_script_target's result), so each is a guest
 * address and the trail keeps its retail 0x744 bytes.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes); Decision 0009 (actor layout).
 *
 * Places the start and end on their objects (actor_node_pose_sample_at) with the record's modes and
 * offsets, then lays the 50 points and their copies evenly on the line between them
 * and clears the colours.
 */

void ship_rope_trail_reset(ShipRopeTrailResetData *data)
{
    ShipRopeTrailResetSpec *spec;
    ShipRopeTrailResetTrail *trail;
    Vec3f *start;
    Vec3f *end;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 t;
    Vec3f *color;
    Vec3f *copy;
    Vec3f *point;
    s32 i;

    trail = HOST(data->trail_25C);
    spec = HOST(((ShipRopeTrailResetSubsystem *)HOST(data->subsystem_1C8))->spec_10);
    start = &trail->start_708;
    end = &trail->end_720;
    actor_node_pose_sample_at(HOST(trail->start_object_73C), spec->start_mode_28, &start->x, 0,
                spec->start_offset_2C, 0, 1);
    actor_node_pose_sample_at(HOST(trail->end_object_740), spec->end_mode_3C, &end->x, 0,
                spec->end_offset_40, 0, 1);
    dx = end->x - start->x;
    dy = end->y - start->y;
    dz = end->z - start->z;
    color = trail->colors_4B0;
    copy = trail->copies_258;
    point = trail->points_000;
    for (i = 0; i < 50; i++) {
        t = (f32)i / 50.0f;
        color->z = 0.0f;
        color->y = 0.0f;
        color->x = 0.0f;
        point->x = copy->x = start->x + dx * t;
        point->y = copy->y = start->y + dy * t;
        point->z = copy->z = start->z + dz * t;
        point++;
        copy++;
        color++;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80123074: draw a textured ribbon along a polyline --- */

/*
 * ship_draw_ribbon: draw a textured ribbon along a polyline.
 *
 * Game: for each pair of points builds a quad offset sideways by the cross product of the view
 *   axis and the segment.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: draws.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_draw_ribbon(Vec3f *points, s32 count, f32 u0, f32 v0, f32 u1, f32 v1)
{
    ShipDrawRibbonVertex vertices[4];
    Vec3f axis;
    Vec3f start;
    Vec3f end;
    Vec3f delta;
    f32 dx;
    f32 dy;
    f32 sz;
    f32 ez;
    f32 sx;
    f32 sy;
    f32 ex;
    f32 ey;
    f32 dz;
    Vec3f side;
    Vec3f *a;
    Vec3f *b;

    vertices[0].color = vertices[1].color = vertices[2].color = vertices[3].color = 0xFFFFFFFF;
    vertices[0].u = u0;
    vertices[0].v = v0;
    vertices[1].u = u0;
    vertices[1].v = v1;
    vertices[2].u = u1;
    vertices[2].v = v0;
    vertices[3].u = u1;
    vertices[3].v = v1;
    ((void (*)(s32, Vec3f *, Vec3f *))render_matrix_transform_direction)(0, &ship_ribbon_direction, &axis);
    count--;
    do {
        sx = points[0].x;
        ex = points[1].x;
        sy = points[0].y;
        ey = points[1].y;
        sz = points[0].z;
        ez = points[1].z;
        dx = ex - sx;
        dy = ey - sy;
        dz = ez - sz;
        start.z = sz;
        start.y = sy;
        start.x = sx;
        end.z = ez;
        end.y = ey;
        end.x = ex;
        delta.z = dz;
        delta.y = dy;
        delta.x = dx;
        points++;
        a = &start;
        b = &end;
        vector_cross_product(&axis, &delta, &side);
        vector_normalise(&side);
        vertices[0].x = a->x - side.x;
        vertices[0].y = a->y + side.y;
        vertices[0].z = a->z + side.z;
        vertices[2].x = a->x + side.x;
        vertices[2].y = a->y - side.y;
        vertices[2].z = a->z - side.z;
        vertices[1].x = b->x - side.x;
        vertices[1].y = b->y + side.y;
        vertices[1].z = b->z + side.z;
        vertices[3].x = b->x + side.x;
        vertices[3].y = b->y - side.y;
        vertices[3].z = b->z - side.z;
        primitive_textured_strip_3d(vertices, 4, 1);
        count--;
    } while (count > 0);
}

/* --- 0x801231F8: step a rope trail --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the trail at actor +0x25C is the
 * 0x744-byte block ship_route_resource_task allocates (retail size), which ship_rope_trail_init,
 * ship_rope_trail_step and ship_rope_trail_reset share. The decomp declares its two end objects
 * (+0x73C, +0x740) as `void *`, which on a 64-bit host land at +0x740 and +0x748 and
 * run past the block. They hold actors (actor_script_target's result), so each is a guest
 * address and the trail keeps its retail 0x744 bytes.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes); Decision 0009 (task header and actor layout).
 *
 * Takes the spacing from the actor's +0x54, resolves the start and end objects from
 * the record's keys (field_record_spawned_object, actor_script_target) and places the ends on them
 * (actor_node_pose_sample_at). Then a Verlet step: gravity and velocity on the 50 points, ten
 * passes pinning the ends and relaxing each segment toward the spacing, new
 * velocities (0.96 damping) and copies; binds the actor's texture list when it has one
 * and draws the trail (ship_draw_ribbon) in the record's colour.
 */

static inline void copy_point(Vec3f *destination, const Vec3f *source)
{
    f32 z;
    f32 y;
    f32 x;

    x = source->x;
    y = source->y;
    z = source->z;

    destination->z = z;
    destination->y = y;
    destination->x = x;
}

static inline void add_point(Vec3f *destination, const Vec3f *a,
                             const Vec3f *b)
{
    f32 bz;
    f32 by;
    f32 bx;
    f32 az;
    f32 ay;
    f32 ax;

    ax = a->x;
    ay = a->y;
    az = a->z;
    bx = b->x;
    by = b->y;
    bz = b->z;

    destination->z = az + bz;
    destination->y = ay + by;
    destination->x = ax + bx;
}

static inline void subtract_point(Vec3f *out, const Vec3f *a,
                                  const Vec3f *b)
{
    f32 bz;
    f32 by;
    f32 bx;
    f32 az;
    f32 ay;
    f32 ax;

    ax = a->x;
    ay = a->y;
    az = a->z;
    bx = b->x;
    by = b->y;
    bz = b->z;

    out->z = az - bz;
    out->y = ay - by;
    out->x = ax - bx;
}

static inline f32 vec_length(const Vec3f *v)
{
    double squared = __fabs(v->x * v->x + v->y * v->y + v->z * v->z);

    return sqrtf((f32)squared);
}

void ship_rope_trail_step(ShipRopeTrailStepData *data)
{
    ShipRopeTrailStepSpec *spec;
    ShipRopeTrailStepTrail *trail;
    Vec3f *copies;
    Vec3f *velocities;
    Vec3f *start;
    Vec3f *end;
    Vec3f *point;
    Vec3f *velocity;
    Vec3f *copy;
    Vec3f delta;
    Vec3f *delta_view = &delta;
    f32 x;
    f32 y;
    f32 z;
    f32 spacing;
    f32 length;
    f32 factor;
    s32 i;
    s32 k;

    trail = HOST(data->trail_25C);
    spec = HOST(((ShipRopeTrailResetSubsystem *)HOST(data->subsystem_1C8))->spec_10);
    spacing = data->spacing_54;
    copies = trail->copies_258;
    velocities = trail->velocities_4B0;
    start = &trail->start_708;
    trail->spacing_738 = spacing;
    end = &trail->end_720;
    trail->start_object_73C = GUEST(((void * (*)(void *))actor_script_target)(field_record_spawned_object(spec->start_key_24)->root_24));
    trail->end_object_740 = GUEST(((void * (*)(void *))actor_script_target)(field_record_spawned_object(spec->end_key_38)->root_24));
    actor_node_pose_sample_at(HOST(trail->start_object_73C), spec->start_mode_28, &start->x, 0, spec->start_offset_2C, 0, 1);
    actor_node_pose_sample_at(HOST(trail->end_object_740), spec->end_mode_3C, &end->x, 0, spec->end_offset_40, 0, 1);
    for (i = 0; i < 50; i++) {
        trail->points_000[i].y += -0.0049f;
    }
    point = trail->points_000;
    velocity = velocities;
    for (i = 0; i < 50; i++) {
        add_point(point, point, velocity);
        point++;
        velocity++;
    }
    for (k = 0; k < 10; k++) {
        copy_point(&copies[0], start);
        copy_point(&trail->points_000[0], start);
        copy_point(&copies[49], end);
        copy_point(&trail->points_000[49], end);
        for (i = 0; i < 49; i++) {
            Vec3f *next;

            point = &trail->points_000[i];
            next = &trail->points_000[i + 1];
            subtract_point(delta_view, next, point);
            length = vec_length(delta_view);
            factor = 0.2f * (spacing - length);
            factor /= length;
            x = delta_view->x * factor;
            y = delta_view->y * factor;
            z = delta_view->z * factor;
            point->x -= x;
            point->y -= y;
            point->z -= z;
            point[1].x += x;
            point[1].y += y;
            point[1].z += z;
        }
    }
    for (i = 0; i < 50; i++) {
        velocities[i].x = 0.96f * (trail->points_000[i].x - copies[i].x);
        velocities[i].y = 0.96f * (trail->points_000[i].y - copies[i].y);
        velocities[i].z = 0.96f * (trail->points_000[i].z - copies[i].z);
    }
    for (i = 0; i < 50; i++) {
        copy = &copies[i];
        point = &trail->points_000[i];
        copy_point(copy, point);
    }
    if (data->resource_100 != 0) {
        render_texture_select_list(HOST(data->resource_100));
        render_texture_bind_current_list(0);
    }
    ship_draw_ribbon(trail, 50, spec->color_4C, spec->color_50, spec->color_54, spec->color_58);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801237EC: initialise a rope trail --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the trail at actor +0x25C is the
 * 0x744-byte block ship_route_resource_task allocates (retail size), which ship_rope_trail_init,
 * ship_rope_trail_step and ship_rope_trail_reset share. The decomp declares its two end objects
 * (+0x73C, +0x740) as `void *`, which on a 64-bit host land at +0x740 and +0x748 and
 * run past the block. They hold actors (actor_script_target's result), so each is a guest
 * address and the trail keeps its retail 0x744 bytes.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes); Decision 0009 (actor layout).
 *
 * Clears the two end objects and the actor's end ids (+0x20C, +0x210), sets the
 * origin (5, 15, 10) as the start, lays the 50 points on a circle of radius 5 below
 * it with copies and zero colours, stores the end point and the point spacing (also
 * in the actor's +0x54) and copies the record's +0x20 word into the actor's +0x100.
 */

void ship_rope_trail_init(ShipRopeTrailInitOwner *owner)
{
    Vec3f *point;
    Vec3f *copy;
    Vec3f *color;
    ShipRopeTrailInitTrail *trail = HOST(owner->trail_25C);
    f32 angle = 0.0f;
    s32 i;
    Vec3f delta;
    Vec3f *delta_view = &delta;

    trail->object_740 = 0;
    trail->object_73C = 0;
    owner->id_20C = -1;
    owner->id_210 = -1;
    trail->origin_72C.x = 5.0f;
    trail->origin_72C.y = 15.0f;
    trail->origin_72C.z = 10.0f;
    copy_point(&trail->start_708, &trail->origin_72C);

    point = trail->points_000;
    copy = trail->copies_258;
    color = trail->colors_4B0;
    for (i = 0; i < 50; i++) {
        angle += 0.3926875f;
        point->x = 5.0 * fn_802622D8(angle);
        point->y = -10.0f;
        point->z = 5.0 * fn_80262840(angle);
        add_point(point, point, &trail->start_708);
        copy_point(copy, point);
        color->x = 0.0f;
        color->y = 0.0f;
        color->z = 0.0f;
        point++;
        copy++;
        color++;
    }

    copy_point(&trail->end_720, &trail->points_000[49]);
    subtract_point(delta_view, &trail->points_000[1], &trail->points_000[0]);
    trail->length_738 = vec_length(delta_view);
    owner->length_54 = trail->length_738;
    owner->value_100 = ((ShipRopeTrailInitController *)HOST(owner->controller_1C8))->value_20;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80123A44: task: load, play and release a route resource --- */

/*
 * ship_route_resource_task: task: load, play and release a route resource.
 *
 * Game: a state machine through initialisation, loading, playback, reset, cleanup and retry with a
 *   0x744-byte payload.
 * In: the task.
 * Out: none.
 * Side effects: allocates and frees.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_route_resource_task(ShipRouteResourceTaskTask *task)
{
    FieldActor *data = task->data_24;
    ShipRouteResourceTaskInner *inner;

    switch (task->state_19) {
    case 0:
    case 0xFE:
        data->slots_25C = (u32)skies_guest_address(arena_allocate_counted_list0(1, 0x744));
        ship_rope_trail_init(data);
        ship_route_finished = 0;
        data->marker_26C = 1;
        actor_script_state_create(task);
        inner = ((ShipRouteResourceTaskInner *)skies_host_address(((ShipRouteResourceTaskSubsystem *)skies_host_address(data->input))->inner_10));
        if (inner->kind_00 < 0x16) {
            task->state_19 = 4;
            break;
        }
        data->angle_20C_u32 = inner->value_24;
        data->delay_210_u32 = ((ShipRouteResourceTaskInner *)skies_host_address(((ShipRouteResourceTaskSubsystem *)skies_host_address(data->input))->inner_10))->value_38;
        task->state_19 = 1;
    case 1:
        task->state_19 = 2;
        break;
    case 2:
        if (ship_route_finished == 1) {
            task->state_19 = 0x96;
            ship_rope_trail_reset(data);
            ship_route_finished = 0;
        }
        switch (actor_poll_sync_record(data)) {
        case 1:
            ship_rope_trail_reset(data);
            break;
        case 2:
            task->state_19 = 1;
            break;
        }
        ship_rope_trail_step(data);
        break;
    case 3:
    case 0xFF:
        actor_script_state_free(data);
        if (data->slots_25C != 0) {
            arena_free_list0((void *)skies_host_address(data->slots_25C));
            data->slots_25C = 0;
        }
        route_task_release(task);
        break;
    case 4: {
        ShipRouteResourceTaskSubsystem *subsystem = ((ShipRouteResourceTaskSubsystem *)skies_host_address(data->input));
        ShipRouteResourceTaskInner *inner4 = ((ShipRouteResourceTaskInner *)skies_host_address(subsystem->inner_10));

        if (inner4->kind_00 < 0x16) {
            break;
        }
        task->state_19 = 1;
        data->angle_20C_u32 = ((ShipRouteResourceTaskInner *)skies_host_address(((ShipRouteResourceTaskSubsystem *)skies_host_address(data->input))->inner_10))->value_24;
        data->delay_210_u32 = ((ShipRouteResourceTaskInner *)skies_host_address(((ShipRouteResourceTaskSubsystem *)skies_host_address(data->input))->inner_10))->value_38;
        inner4->value_4c = 0.06f;
        inner4->value_50 = 0.0f;
        inner4->value_54 = 0.75f;
        inner4->value_58 = 1.0f;
        break;
    }
    case 0x96:
        ship_route_finished = 0;
        ship_rope_trail_reset(data);
        ship_rope_trail_step(data);
        if (actor_poll_sync_record(data) == 2) {
            task->state_19 = 1;
        }
        break;
    case 0x97:
        if (ship_route_finished == 0) {
            task->state_19 = 2;
        }
        ship_route_finished = 0;
        ship_rope_trail_reset(data);
        ship_rope_trail_step(data);
        if (actor_poll_sync_record(data) == 2) {
            task->state_19 = 1;
        }
        break;
    default:
        break;
    }
}

/* --- 0x80123CBC: the field-to-battle transition task --- */

/*
 * Departure from the decomp: the
 * task header is the host SkiesTask (task.h), where the root layer index (retail
 * +0x14) is index_64; the flag and state bytes keep their retail +0x18/+0x19.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * The sequenced route transition task (registered by ship_route_transition_task_create). Past state 1 it
 * closes the pending operation (rumble_active_controller, rumble_stop_and_clear). State 1 waits for the
 * request save_requested and starts the fade (fade_start_to_black); 2 waits for screen_fading;
 * 3 starts the transition (card_menu_open_to_save with 0x3C or the byte script_byte_variables[0x2C]) and,
 * outside route 99, limits the scheduler to the task's index (task_set_index_limit); 4 waits
 * for card_menu_result and fades back (fade_start_from_black); 5 lifts the limit, clears the
 * request and returns to 1. State 0xFF sets the kill flag.
 */

void ship_field_to_battle_transition_task(ShipFieldToBattleTransitionTask *task)
{
    s32 handle;
    s32 result;
    u16 value;

    if (task->state > 1) {
        result = rumble_active_controller();
        if (result != -1) {
            handle = result;
            do {
                result = ((s32 (*)(s32))rumble_stop_and_clear)(handle);
            } while (result != 0 && result != -2);
        }
    }
    switch (task->state) {
    case 0:
    case 0xFE:
        task->state = 1;
    case 1:
        if (save_requested == 1) {
            fade_start_to_black(3.0f);
            task->state = 2;
        }
        break;
    case 2:
        if (screen_fading != 1) {
            task->state = 3;
        }
        break;
    case 3:
        camera_capture_target();
        sound_sequences_scale_master(-0x1F);
        ship_battle_transition_hook_stub();
        if (save_at_world_map == 1) {
            value = 0x3C;
        } else {
            value = (s16)((s8 *)&script_byte_variables)[0x2C];
        }
        card_menu_open_to_save(task_layer0, value);
        if (*(s32 *)(party_route + 4) != 99) {
            task_set_index_limit(task->index);
        }
        task->state = 4;
        break;
    case 4:
        if (card_menu_result == 1) {
            fade_start_from_black(3.0f);
            task->state = 5;
        }
        camera_capture_target();
        break;
    case 5:
        sound_sequences_apply_levels();
        if (*(s32 *)(party_route + 4) != 99) {
            task_set_index_limit(0x7FFFFFFF);
        }
        save_requested = 0;
        task->state = 1;
        break;
    case 0xFF:
        task->flags |= 0x40;
        break;
    }
}

/* --- 0x80123E8C: request the route transition with the fixed value --- */

/* Requests the route transition task (ship_field_to_battle_transition_task). Flag save_at_world_map = 1
   makes its state 3 pass the fixed value 0x3C. */
/*
 * ship_route_transition_request_fixed: request the route transition with the fixed value.
 *
 * Game: sets save_requested and save_at_world_map to 1.
 * In: none.
 * Out: none.
 * Side effects: writes two globals.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_route_transition_request_fixed(void) {
    save_requested = 1; /* transition requested */
    save_at_world_map = 1;
}

/* --- 0x80123E9C: request the route transition with the stored value --- */

/* Requests the route transition task (ship_field_to_battle_transition_task). With save_at_world_map = 0
   it uses the signed byte script_byte_variables[0x2C]. */
/*
 * ship_route_transition_request_stored: request the route transition with the stored value.
 *
 * Game: sets save_requested to 1 and save_at_world_map to 0.
 * In: none.
 * Out: none.
 * Side effects: writes two globals.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_route_transition_request_stored(void) {
    save_requested = 1; /* transition requested */
    save_at_world_map = 0;
}

/* --- 0x80123EB0: releases the route transition task created by ship_route_transition_task_create (task_release) and clears its global --- */

/* Releases the route transition task created by ship_route_transition_task_create (task_release)
   and clears its global. */
void ship_route_transition_release(void) {
    void* ptr = ship_transition_task;

    if (ptr != 0) {
        task_release(ptr);
    }

    ship_transition_task = 0;
}

/* --- 0x80123EE4: create the route transition task --- */

/* Creates the route transition task (callback ship_field_to_battle_transition_task) under
   task_layer0, clears both request flags and attaches a 0x20-byte block. */
/*
 * ship_route_transition_task_create: create the route transition task.
 *
 * Game: clears the request flags and creates the ship_field_to_battle_transition_task task into ship_transition_task.
 * In: none.
 * Out: none.
 * Side effects: creates a task.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_route_transition_task_create(void) {
    save_requested = 0;
    save_at_world_map = 0;
    ship_transition_task = task_create_after_parent(task_layer0, ship_field_to_battle_transition_task);
    TASK_SLOT0((SkiesTask*)ship_transition_task) = arena_allocate_tracked(0x20);
}

/* --- 0x80123F30: escort ship task callback (follows its leader --- */

/*
 * Departure from the decomp: the task's actor (its 0x270-byte payload, task slot 0 at host +0x28 as
 * task.h has it) keeps its retail layout: its texture list (+0x100), field record
 * (+0x1C8), leader (+0x1E8, a task: its guest address) and work (+0x23C) slots are
 * guest addresses, and so is the record's parameter list (+0x10, model_data.h). The
 * leader's actor is read the same way: its record (+0x1C8) for the name check and its
 * work slot (+0x23C; the decomp's pointer there moved to host +0x240). The 8-byte work
 * object keeps the view the decomp declares; see the report on its layout. memset
 * takes the 32-bit size (the build's transform for this unit).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0/0xFE loads the texture list (texture_cache_register_list) and creates the script state.
 * State 1 finds the leader task from parameter word 14 (when the list has more than 14
 * words), reports a missing or non-"sb_enemy" leader, allocates the work object and
 * binds the leader's work to it, then falls into state 2, which follows the leader's
 * work +0xB0 (ship_context_build_matrix), runs the script and, when it is idle, moves the ship
 * (ship_actor_draw_animated with a motion at +0xE8, else ship_actor_draw_static). State 0xFF frees the work
 * and the script state, releases the texture list and the task.
 */

void ship_escort_task(ShipEscortTaskSelf *self)
{
    FieldActor *context;
    ShipEscortTaskStream *stream;
    ShipEscortTaskResource *resource;
    ShipEscortTaskWork *work;
    u8 callback[0x40];

    context = self->context_24;
    switch (self->state_19) {
    case 0:
    case 0xfe:
        texture_cache_register_list(HOST(context->resource_100));
        actor_script_state_create(self);
        self->state_19 = 1;
        return;

    case 1:
        stream = HOST(((ShipEscortTaskStreamOwner *)HOST(context->input))->stream);
        resource = field_record_spawned_object(stream->kind > 14 ? stream->value_03c : 0);
        context->leader_1E8 = GUEST(resource);
        if (resource == 0) {
            debug_print_compiled_out("Leader Ship Is Nothing %d", context->id_17A);
        }

        self->state_19 = 2;
        if (fn_8025EF48((char *)HOST(*(GuestPtr *)((u8 *)((ShipEscortTaskResource *)HOST(context->leader_1E8))->data + 0x1C8)) + 0x24, "sb_enemy", 8) != 0) {
            debug_print_compiled_out("Leader Ship Is Miss Match %s", (char *)HOST(*(GuestPtr *)((u8 *)((ShipEscortTaskResource *)HOST(context->leader_1E8))->data + 0x1C8)) + 0x24);
        }
        work = arena_allocate_counted_flagged_list0(1, 8);
        memset(work, 0, 8);
        context->work = GUEST(work);
        work->object_004 = HOST(((ShipEscortTaskResource *)HOST(context->leader_1E8))->data->object_23c);

        /* fall through */
    case 2:
        work = HOST(context->work);
        ship_context_build_matrix((u8 *)work->object_004 + 0xb0,
                    context, 0, 0, callback);
        if (script_actor_step(self->context_24) != 0) {
            return;
        }
        if (*(u32 *)((u8 *)context + 0xE8) != 0) {
            ship_actor_draw_animated(context, callback);
        } else {
            ship_actor_draw_static(context, callback);
        }
        return;

    case 0xff:
        arena_free_list0_clone(HOST(context->work));
        actor_script_state_free(self->context_24);
        if (context->resource_100 != 0) {
            texture_cache_release_list(HOST(context->resource_100), 0);
        }
        route_task_release(self);
        return;

    default:
        return;
    }
}

/* --- 0x80124108: actor task with a 0xAF0-byte work block --- */

/*
 * ship_actor_task_work_block: actor task with a 0xAF0-byte work block.
 *
 * Game: as the decompiled source.
 * In: the task.
 * Out: none.
 * Side effects: writes the work block.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_actor_task_work_block(Task *task)
{
    FieldActor *state = task->context;
    u8 *work;
    FieldActor transform;
    SkiesRouteVec3 difference;
    switch (task->phase) {
    case 0:
    case 254:
        texture_cache_register_list(((void *)skies_host_address(state->resource_100)));
        state->model_1E4 = skies_guest_address(arena_allocate_counted_flagged_list0(1, 0x88));
        work = arena_allocate_counted_flagged_list0(1, 0xAF0);
        memset(work, 0, 0xAF0);
        state->work = skies_guest_address(work);
        ship_route_owner_register(1, state, work + 0xF0, ship_escort_reinit_route);
        ship_owner_bind_matrices(1, work + 0x70, work + 0xB0);
        actor_script_state_create(task);
        script_handler_install(state, 1, ship_route_callback_copy_transform);
        task->phase = 1;
        break;
    case 1:
        work = ((u8 *)skies_host_address(state->work));
        if (script_actor_step(task->context) == 1) {
            render_matrix_set_identity(work + 0xB0);
            ship_owner_apply_transform_and_action(work + 0xB0, task);
            break;
        }
        if (!*(u32 *)(((u8 *)skies_host_address(state->model_1E4)) + 0x84))
            break;
        if (state->current_E8)
            ship_actor_draw_animated(state, work + 0x70);
        else
            ship_actor_draw_static(state, work + 0x70);
        ship_record_build_transform(work + 0xF0, work + 0xB0);
        ship_record_update_from_input(work + 0xF0);
        ship_lane_table_sample((u8 *)state + 0x38, 1, 0.0f);
        ship_lane_table_sample(work, 1, 1.0f);
        ship_lane_table_sample(work + 0x24, 1, 0.0f);
        ship_lane_table_sample(work + 0x48, 1, -1.0f);
        difference.x = *(float *)(work + 0x24) - *(float *)(work + 0x48);
        difference.y = *(float *)(work + 0x28) - *(float *)(work + 0x4C);
        difference.z = *(float *)(work + 0x2C) - *(float *)(work + 0x50);
        *(float *)(work + 0x6C) = vector_length(&difference);
        render_matrix_set_identity(work + 0xB0);
        ship_context_apply_position_rotation(work + 0xB0, state);
        if (state->current_E8) {
            ship_actor_sample_animation_into(state, &transform);
            ship_context_apply_position_rotation(work + 0xB0, &transform);
        }
        render_matrix_set_identity(work + 0x70);
        ship_context_apply_position_rotation(work + 0x70, state);
        ship_owner_bind_matrices(1, work + 0x70, work + 0xB0);
        break;
    case 255:
        arena_free_list0_clone(((u8 *)skies_host_address(state->work)));
        state->work = 0;
        arena_free_list0_clone(((u8 *)skies_host_address(state->model_1E4)));
        actor_script_state_free(task->context);
        if (state->resource_100)
            texture_cache_release_list(((void *)skies_host_address(state->resource_100)), 0);
        route_task_release(task);
        break;
    }
}

/* --- 0x80124390: route callback 1: copy the owner object's 0x24-byte transform --- */

/*
 * Departure from the decomp: the same copy as ship_route_callback and
 * ship_route_slot_route_callback. The actor (the 0x270-byte payload) keeps its retail layout, so its
 * script state slot (+0x1D8) holds a guest address (guest.h), and the script state
 * keeps its retail layout too, so the actor at its +0x08 is one
 * (config/object_layouts.json, "script state"). The decomp read both as 8-byte
 * pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (actor layout).
 *
 * Copies the 0x24-byte transform at +0x38 from the script state's actor into this one.
 */

/*
 * ship_route_callback_copy_transform: the actor task ship_actor_task_work_block's route callback.
 *
 * Game: keeps an actor of ship_actor_task_work_block on its scripted route by copying the route actor's
 *   transform into it each time the route calls back (inferred from the copy).
 * In: object, the task's actor; its script state (+0x1D8) holds the route actor at
 *   +0x08, both guest addresses.
 * Out: nothing.
 * Side effects: copies the 0x24-byte transform at +0x38 from the script state's actor.
 * Confirmed: read from code. Not yet seen called; it is the twin of ship_route_slot_route_callback, which
 *   crashed in Endymion's pad20 (2026-10-18) on the same read, and of ship_route_callback.
 */
/*
 * ship_route_callback_copy_transform: route callback 1: copy the owner object's 0x24-byte transform.
 *
 * Game: copies +0x38 of the object at caller +0x1D8 +8 into caller +0x38.
 * In: the caller.
 * Out: as the decompiled source.
 * Side effects: writes the caller.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_route_callback_copy_transform(void *object) {
    unsigned char *bytes = object;
    unsigned char *owner = HOST(*(GuestPtr *)(bytes + 0x1D8));
    unsigned char *source = HOST(*(GuestPtr *)(owner + 8));
    words_copy_block(bytes + 0x38, source + 0x38, 0x24);
}

/* --- 0x801243C4: re-initialise an escort's route sub-state --- */

/*
 * Departure from the decomp: the callback's argument is the actor (its 0x270-byte payload; ship_owner_update_frame calls the
 * route owner's callback with the primary ship_actor_task_work_block registered through ship_route_owner_register),
 * which keeps its retail layout. Its work slot at +0x23C holds a guest address
 * (ship_actor_task_work_block stores the 0xAF0-byte work block with skies_guest_address). The decomp
 * declares a `u8 *` there, which on a 64-bit host reads 8 bytes from +0x240.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes); Decision 0009 (actor layout).
 *
 * Re-initialises the route sub-state at +0xF0 of the actor's work block (ship_record_reset).
 */

void ship_escort_reinit_route(Outer* object) {
    ship_record_reset((u8 *)HOST(object->inner_23C) + 0xF0);
}

/* --- 0x801243EC: classifies an effect identifier --- */

/* Classifies an effect identifier: 0x1C -> 1; 0x1D -> 2 while the shared
   selection byte script_byte_variables[0xC0] is 0; otherwise 0. */
int ship_effect_identifier_classify(int value) {
    if (value == 0x1C) {
        return 1;
    }

    if (value == 0x1D && script_byte_variables.flag == 0) {
        return 2;
    }

    return 0;
}

/* --- 0x80124428: flag a spec whose kind and sub match the object's value --- */

/*
 * Departure from the decomp: the route owners
 * route_owners have one host layout (route_owner.h). The decomp's view put the flag at
 * +0x61C, the effect slot's retail +0x18 pending word, which the host keeps at
 * owner->effect.pending (host +0x7E8 + 0x1C, where ship_effect_slot_start_deferred reads it); the override
 * writes that instead.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010 (private payloads).
 *
 * For spec kinds 0x18, 0x19, 0x23 and 0x1A (by sub-kind), compares the object's +0x18C
 * value with that kind's constants and, on a match, sets the second owner's effect
 * pending word to 1.
 */

/*
 * ship_spec_value_match_flag: flag a spec whose kind and sub match the object's value.
 *
 * Game: on a match sets the matched byte (+0x61C) of the second slot record of route_owners.
 * In: spec, object.
 * Out: none.
 * Side effects: writes the slot record.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_spec_value_match_flag(f32 value, ShipSpecValueMatchFlagObject *object, ShipSpecValueMatchFlagSpec *spec)
{
    s16 i;
    SkiesRouteOwner *slot;

    switch (spec->kind_04) {
    case 0x18:
        if (spec->sub_05 == 1) {
            for (i = 0; i < 4; i++) {
                f32 levels[4] = {15.0f, 51.0f, 70.5f, 112.5f};

                if (object->value_18C == levels[i]) {
                    route_owners[1]->effect.pending = 1;
                    return;
                }
            }
        }
        break;
    case 0x19:
        if ((spec->sub_05 == 1) | (spec->sub_05 == 3)) {
            for (i = 0; i < 2; i++) {
                f32 levels[2];
                f32 low[2] = {30.0f, 90.0f};
                f32 high[2] = {2.0f, 64.0f};

                if (spec->sub_05 == 1) {
                    levels[0] = low[0];
                    levels[1] = low[1];
                } else {
                    levels[0] = high[0];
                    levels[1] = high[1];
                }
                if (object->value_18C == levels[i]) {
                    route_owners[1]->effect.pending = 1;
                    return;
                }
            }
        }
        break;
    case 0x23:
        if (spec->sub_05 != 1) {
            slot = route_owners[1];
            if (15.0f == object->value_18C) {
                slot->effect.pending = 1;
            }
        }
        break;
    case 0x1A:
        if (spec->sub_05 != 0) {
            if (spec->sub_05 == 1) {
                value = 20.0f;
            }
            if (spec->sub_05 == 3) {
                value = 32.0f;
            }
            slot = route_owners[1];
            if (object->value_18C == value) {
                slot->effect.pending = 1;
            }
        }
        break;
    }
}
