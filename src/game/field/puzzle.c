/*
 * puzzle: the field puzzle: its controller task, its markers and a route object's message transition..
 */

#include "guest.h"
#include "pad_record.h"
#include "vec3f.h"
#include "field_actor.h"
#include "field_script_state.h"
#include "camera_view.h"
#include "field_puzzle_message_block.h"
#include "facing_hooks.h"

typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef float f32;
typedef double f64;

typedef struct Vec2 {
    f32 x;
    f32 y;
} Vec2;

typedef struct FieldPuzzleControllerTaskRect {
    s16 values[8];
    s16 visible_10;
    s16 pad_12;
} FieldPuzzleControllerTaskRect;

typedef struct FieldPuzzleControllerTaskSprite {
    f32 x;
    f32 y;
    u8 pad_08[4];
    f32 scale_x;
    f32 scale_y;
    s32 index;
    void *owner;
    FieldPuzzleControllerTaskRect *rect;
} FieldPuzzleControllerTaskSprite;

typedef struct FieldPuzzleControllerTaskRecord {
    u8 pad_00[0x24];
    u32 near_24;
    u32 far_28;
    u8 pad_2C[0x4];
    u32 height_30;
    u8 pad_34[0x4];
    s32 mode_38;
    s32 flag_3C;
} FieldPuzzleControllerTaskRecord;

typedef struct FieldPuzzleControllerTaskResource {
    GuestPtr header_00;
    u8 pad_04[0x4];
    u8 data_08[1];
} FieldPuzzleControllerTaskResource;

typedef struct FieldPuzzleControllerTaskConfig {
    u8 pad_00[0x10];
    GuestPtr record_10;
    GuestPtr resources_14;
    u8 pad_18[0x4];
    GuestPtr params_1C;
    GuestPtr owner_20;
} FieldPuzzleControllerTaskConfig;

typedef struct FieldPuzzleControllerTaskModel {
    u8 pad_00[0x4];
    u32 data_04;
} FieldPuzzleControllerTaskModel;

typedef struct FieldPuzzleControllerTaskLink {
    u8 pad_00[0x4];
    s32 value_04;
} FieldPuzzleControllerTaskLink;

typedef struct FieldPuzzleControllerTaskState {
    u8 pad_00[0x4];
    s32 field_04;
    u8 pad_08[0x30];
    f32 x_38;
    f32 y_3C;
    f32 z_40;
    s32 rot_44;
    s32 rot_48;
    s32 rot_4C;
    f32 scale_50;
    f32 scale_54;
    f32 scale_58;
    u8 pad_5C[0x18];
    s16 field_74;
    u8 pad_76[0x3E];
    f32 speed_B4;
    f32 speed_B8;
    f32 speed_BC;
    u8 pad_C0[0x24];
    GuestPtr data_E4;
    GuestPtr link_E8;
    s32 param_EC;
    u8 pad_F0[0x10];
    GuestPtr model_100;
    u8 pad_104[0x60];
    f32 height_164;
    s16 phase_168;
    u8 pad_16A[0x2];
    s16 flag_16C;
    u8 pad_16E[0x2];
    u16 level_170;
    s16 field_172;
    u8 pad_174[0x2];
    u16 group_176;
    u8 pad_178[0x18];
    f32 radius_190;
    u8 pad_194[0x34];
    GuestPtr config_1C8;
    u8 pad_1CC[0x20];
    s8 stage_1EC;
    s8 timer_1ED;
    u8 pad_1EE[0xE];
    s16 count_1FC;
    u8 pad_1FE[0x4];
    s16 field_202;
    u8 pad_204[0x4];
    s16 field_208;
    s16 field_20A;
    u8 pad_20C[0x4];
    s32 frame_210;
    u8 pad_214[0xA];
    u8 sound_a_21E;
    u8 sound_b_21F;
    u8 pad_220[0xC];
    s16 field_22C;
    s16 field_22E;
    s16 field_230;
    u16 id_232;
    u8 pad_234[0x8];
    s32 sound_a_23C;
    s32 sound_b_240;
    u8 pad_244[0x8];
    Vec3f home_24C;
} FieldPuzzleControllerTaskState;

typedef struct FieldPuzzleControllerTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    FieldPuzzleControllerTaskState *state_24;
} FieldPuzzleControllerTaskTask;

typedef struct FieldPuzzleControllerTaskSystem {
    u8 pad_00[0x48];
    u32 flags_48;
    u8 pad_4C[0x34];
    u32 flags_80;
    u8 pad_84[0xDC];
    u32 flags_160;
} FieldPuzzleControllerTaskSystem;

typedef struct FieldPuzzleControllerTaskStatics {
    Vec3f tint_00;
    Vec3f camera_previous_0C;
    Vec3f camera_current_18;
    Vec3f step_24;
    Vec3f facing_30;
} FieldPuzzleControllerTaskStatics;

typedef struct FieldPuzzlePartFaceAndPulseControl {
    u8 pad_00[0x10];
    unsigned int data_10 /* guest address: void * */;
} FieldPuzzlePartFaceAndPulseControl;

typedef struct FieldPuzzlePartFaceAndPulseData {
    u8 pad_00[0x24];
    unsigned int field_24;
    unsigned int field_28;
} FieldPuzzlePartFaceAndPulseData;

typedef struct FieldPuzzlePartFaceAndPulseChild {
    u8 pad_000[0x38];
    f32 field_038;
    f32 field_03c;
    f32 field_040;
    s32 field_044;
    s32 field_048;
    s32 field_04c;
    f32 scale[3];
    u8 pad_05c[0x10c];
    s16 field_168;
    u8 pad_16a[0x1a];
    s32 field_184;
    u8 pad_188[0x40];
    unsigned int control_1c8 /* guest address: FieldPuzzlePartFaceAndPulseControl * */;
    u8 pad_1cc[0x66];
    u16 index_232;
    u8 pad_234[0x18];
    Vec3f position_24c;
} FieldPuzzlePartFaceAndPulseChild;

typedef struct FieldPuzzlePartFaceAndPulseObject {
    u8 pad_00[0x08];
    void *resource_08;
    u8 pad_0c[0x8];
    u8 flags_18;
    u8 pad_19[0x0b];
    FieldPuzzlePartFaceAndPulseChild *child_24;
} FieldPuzzlePartFaceAndPulseObject;

typedef struct FieldPuzzleFallingParticleStepChild {
    u8 pad_000[0x1C];
    f32 life_01c;
    u8 pad_020[0x18];
    f32 x_038;
    f32 y_03c;
    f32 z_040;
    s32 rotation_044;
    s32 rotation_048;
    s32 rotation_04c;
    f32 scale_050[3];
    u8 pad_05c[0x5C];
    f32 fall_0b8;
    u8 pad_0bc[0xAC];
    s16 state_168;
    u8 pad_16a[0x06];
    u16 dropped_170;
    u16 phase_172;
    u8 pad_174[0xBE];
    u16 index_232;
} FieldPuzzleFallingParticleStepChild;

typedef struct FieldPuzzleFallingParticleStepObject {
    u8 pad_00[0x08];
    u8 *resource_08;
    u8 pad_0c[0x8];
    u8 flags_18;
    u8 pad_19[0x0B];
    FieldPuzzleFallingParticleStepChild *child_24;
} FieldPuzzleFallingParticleStepObject;

typedef struct AngleVec {
    s32 x;
    s32 y;
    s32 z;
} AngleVec;

typedef struct SpawnRecord {
    u8 pad_00[0x24];
    u32 radius_24;
} SpawnRecord;

typedef struct SpawnController {
    u8 pad_00[0x10];
    GuestPtr record_10;
} SpawnController;

typedef struct TimerRecord {
    u8 pad_00[4];
    u32 limit_04;
} TimerRecord;

typedef struct Actor {
    u8 pad_000[0x38];
    Vec3f position_38;
    AngleVec rotation_44;
    f32 scale_50[3];
    u8 pad_05C[0x8C];
    GuestPtr timer_E8;
    u8 pad_0EC[0x84];
    u16 pose_170;
    u8 pad_172[0x1A];
    f32 elapsed_18C;
    u8 pad_190[0x38];
    GuestPtr controller_1C8;
    u8 pad_1CC[0x20];
    s8 phase_1EC;
    u8 pad_1ED[0x15];
    s16 state_202;
    s16 stage_204;
    s16 ticks_206;
    u8 pad_208[0x2A];
    u16 slot_232;
    u8 pad_234[0x18];
    Vec3f target_24C;
    u8 pad_258[0x18];
} Actor;

typedef struct TaskOwner TaskOwner;
typedef struct ActorTask {
    u8 pad_00[8];
    struct TaskOwner *owner_08;
    u8 pad_10[0x8];
    u8 flags_18;
    u8 pad_19[0xB];
    Actor *actor_24;
} ActorTask;

typedef struct TaskOwner {
    u8 pad_00[0x18];
    u8 flags_18;
} TaskOwner;

typedef struct Cage {
    Vec3f centre;
    Vec3f extent;
    f32 pad_18[2];
} Cage;

typedef struct FieldPuzzleMarkerTaskDescriptor {
    u32 field_00;
    s32 field_04;
    u32 field_08;
} FieldPuzzleMarkerTaskDescriptor;

typedef struct FieldPuzzleMarkerTaskStatics {
    f32 tint_00[3];
    Vec3f camera_previous_0C;
    Vec3f camera_current_18;
    Vec3f step_24;
    Vec3f facing_30;
} FieldPuzzleMarkerTaskStatics;

typedef struct DrawFixedColourLinePacket {
    Vec3f *positions;
    u32 *colors; /* packed ARGB words */
    void *extra;
    u32 count;
} DrawFixedColourLinePacket;

typedef struct RouteRecord {
    u8 pad_00[0x24];
    u32 threshold_24;
    u8 pad_28[0x8];
} RouteRecord;

typedef struct RouteController {
    u8 pad_00[0x10];
    unsigned int record_10 /* guest address: RouteRecord * */;
} RouteController;

typedef struct RouteObject {
    u8 pad_00[0x38];
    f32 field_38;
    f32 field_3c;
    f32 field_40;
    s32 field_44;
    s32 field_48;
    s32 field_4c;
    u8 pad_50[0x68];
    f32 field_b8;
    u8 pad_bc[0xa8];
    f32 field_164;
    s16 field_168;
    u8 pad_16a[0x52];
    unsigned int publisher_1bc /* guest address: void * */;
    u8 pad_1c0[0x8];
    unsigned int controller_1c8 /* guest address: RouteController * */;
    u8 pad_1cc[0x20];
    s8 field_1ec;
    u8 pad_1ed[0x11];
    s16 field_1fe;
    s16 field_200;
    s16 field_202;
    s16 field_204;
    s16 field_206;
    s16 field_208;
    s16 field_20a;
    u8 pad_20c[0x40];
    Vec3f field_24c;
} RouteObject;

typedef struct RouteTask {
    u8 pad_00[0x24];
    RouteObject *route_24;
} RouteTask;

typedef struct RouteObjectMessageTransitionObject {
    u8 pad_0000[0x1EC];
    s8 state_01EC;
    u8 pad_01ED[0x1B];
    s16 field_0208;
} RouteObjectMessageTransitionObject;

typedef struct FieldPuzzlePointerTaskRouteRecord {
    u8 pad_00[0x24];
    u32 count_24;
    u8 pad_28[8];
    u32 value_30;
} FieldPuzzlePointerTaskRouteRecord;

typedef struct FieldPuzzlePointerTaskRouteState {
    u8 pad_000[0x50];
    Vec3f position_050;
    u8 pad_05c[0x108];
    f32 value_164;
    u8 pad_168[0xA];
    s16 state_172;
    u8 pad_174[0x10];
    s32 enabled_184;
    u8 pad_188[0x40];
    GuestPtr controller_1c8;
    u8 pad_1cc[0x66];
    u16 index_232;
    u8 pad_234[0x18];
    Vec3f target_24c;
} FieldPuzzlePointerTaskRouteState;

typedef struct FieldPuzzlePointerTaskCallbackTask {
    u8 pad_00[8];
    TaskOwner *source_08;
    u8 pad_10[0x8];
    u8 flags_18;
    u8 pad_19[0xB];
    FieldPuzzlePointerTaskRouteState *route_24;
} FieldPuzzlePointerTaskCallbackTask;

typedef struct FieldPuzzlePointerTaskStatics {
    f32 tint_00[3];
    Vec3f camera_previous_0C;
    Vec3f camera_current_18;
    Vec3f color_24;
    Vec3f color_30;
} FieldPuzzlePointerTaskStatics;

typedef struct Matrix34 {
    f32 value[3][4];
} Matrix34;

typedef struct FieldPuzzleCursorSteerRouteRecord {
    u8 pad_00[0x24];
    u32 distance_limit;
} FieldPuzzleCursorSteerRouteRecord;

typedef struct FieldPuzzleCursorSteerRouteController {
    u8 pad_00[0x10];
    unsigned int record /* guest address: FieldPuzzleCursorSteerRouteRecord * */;
} FieldPuzzleCursorSteerRouteController;

typedef struct RouteState {
    u8 pad_000[0x1C8];
    unsigned int controller /* guest address: FieldPuzzleCursorSteerRouteController * */;
    u8 pad_1CC[0x30];
    s16 phase;
    u8 pad_1FE[0x34];
    u16 route_index;
} RouteState;

typedef struct FieldPuzzleTargetPathStepObject {
    u8 pad_000[0x20];
    f32 x_020;
    f32 y_024;
    f32 z_028;
    u8 pad_02C[0x200];
    u16 frame_22C;
    u16 point_22E;
} FieldPuzzleTargetPathStepObject;

typedef struct FieldPuzzleLeadMotionMachineVec3u {
    u32 x;
    u32 y;
    u32 z;
} FieldPuzzleLeadMotionMachineVec3u;

typedef struct FieldPuzzleLeadMotionMachineRoute {
    u8 pad_000[0x38];
    Vec3f position;
    FieldPuzzleLeadMotionMachineVec3u rotation;
    u8 pad_050[0x0C];
    Vec3f velocity;
    FieldPuzzleLeadMotionMachineVec3u angular_velocity;
    u8 pad_074[0x90];
    Vec3f saved_position;
    FieldPuzzleLeadMotionMachineVec3u saved_rotation;
    u8 pad_11C[0x48];
    f32 motion_scale;
    s16 state;
    u8 pad_16A[6];
    u16 animation;
    u16 requested_animation;
    u8 pad_174[0x0C];
    s32 short_counter;
    u8 pad_184[8];
    f32 field_18C;
    f32 completion;
    u8 pad_194[4];
    s32 active;
    u8 pad_19C[0x52];
    s8 saved_animation;
    u8 pad_1EF[0x0D];
    s16 short_timer;
    s16 long_timer;
    s16 saved_state;
    s16 field_202;
    s16 interrupt_flag;
    u8 pad_206[6];
    u32 target_rotation;
    u8 pad_210[0x0C];
    u8 requested_animation_byte;
    u8 resume_state;
    u8 pad_21E[0x12];
    u16 bob_angle;
    u16 history_index;
} FieldPuzzleLeadMotionMachineRoute;

typedef struct FieldPuzzleProximitySoundsRecord {
    u8 pad_00[0x24];
    u32 near_24;
    u32 far_28;
} FieldPuzzleProximitySoundsRecord;

typedef struct FieldPuzzleProximitySoundsState {
    u8 pad_000[0x1C8];
    GuestPtr config_1C8;
    u8 pad_1CC[0x52];
    u8 sound_a_21E;
    u8 sound_b_21F;
    u8 pad_220[0x1C];
    u32 sound_a_23C;
    u32 sound_b_240;
} FieldPuzzleProximitySoundsState;

typedef struct FieldPuzzleLeadPlanWanderProfile {
    u8 pad_00[0x2C];
    u32 range_2C;
} FieldPuzzleLeadPlanWanderProfile;

typedef struct FieldPuzzleLeadPlanWanderInner {
    u8 pad_00[0x10];
    unsigned int profile_10 /* guest address: FieldPuzzleLeadPlanWanderProfile * */;
    u8 pad_14[0x30];
    Vec3f position_44;
} FieldPuzzleLeadPlanWanderInner;

typedef struct CountRecord {
    u8 pad_00[0x2C];
    u32 count_2C;
} CountRecord;

typedef struct FieldPuzzleLeadPlanApproachController {
    u8 pad_00[0x10];
    unsigned int record_10 /* guest address: CountRecord * */;
    u8 pad_14[0x30];
    Vec3f position_44;
} FieldPuzzleLeadPlanApproachController;

typedef struct FieldPuzzleLeadPlanApproachObject {
    u8 pad_0000[0x38];
    Vec3f position_38;
    u8 pad_0044[0x18];
    Vec3f position_5C;
    u8 pad_0068[0x9C];
    Vec3f position_104;
    u8 pad_0110[0x54];
    f32 field_164;
    s16 field_168;
    u8 pad_016A[6];
    u16 field_170;
    u8 pad_0172[0x56];
    unsigned int controller_1C8 /* guest address: FieldPuzzleLeadPlanApproachController * */;
    u8 pad_01CC[0x30];
    s16 field_1FC;
    u8 pad_01FE[0xE];
    s32 field_20C;
    u8 pad_0210[0xC];
    u8 field_21C;
    u8 state_21D;
} FieldPuzzleLeadPlanApproachObject;

typedef struct FieldPuzzleLeadPlanChaseObject {
    u8 pad_000[0x38];
    Vec3f position_38;
    u8 pad_044[0x18];
    Vec3f velocity_5C;
    u8 pad_068[0x9C];
    Vec3f target_104;
    u8 pad_110[0x58];
    s16 state_168;
    u8 pad_16A[0x6];
    u16 route_170;
    u8 pad_172[0x56];
    unsigned int inner_1C8 /* guest address: FieldPuzzleLeadPlanWanderInner * */;
    u8 pad_1CC[0x30];
    s16 timer_1FC;
    u8 pad_1FE[0xE];
    s32 yaw_20C;
    u8 pad_210[0xC];
    u8 route_21C;
    u8 mode_21D;
} FieldPuzzleLeadPlanChaseObject;

typedef struct ActorPickDirectionAdjacentEntity {
    u8 pad_000[0x1C8];
    unsigned int inner_1C8 /* guest address: void * */;
} ActorPickDirectionAdjacentEntity;

_Static_assert(sizeof(FieldPuzzleControllerTaskResource) == 0xC, "a model list item's header is retail");
_Static_assert(__builtin_offsetof(FieldPuzzleControllerTaskConfig, owner_20) == 0x20, "the field record keeps its retail offsets");
_Static_assert(sizeof(FieldPuzzleControllerTaskModel) == 8, "texture lists are 8 bytes");
_Static_assert(__builtin_offsetof(FieldPuzzleControllerTaskState, data_E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(FieldPuzzleControllerTaskState, link_E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(FieldPuzzleControllerTaskState, param_EC) == 0x0EC, "actor +0xEC keeps its retail offset");
_Static_assert(__builtin_offsetof(FieldPuzzleControllerTaskState, model_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(FieldPuzzleControllerTaskState, height_164) == 0x164, "actor +0x164 keeps its retail offset");
_Static_assert(__builtin_offsetof(FieldPuzzleControllerTaskState, config_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(FieldPuzzleControllerTaskState, stage_1EC) == 0x1EC, "actor +0x1EC keeps its retail offset");
_Static_assert(__builtin_offsetof(FieldPuzzleControllerTaskState, sound_a_23C) == 0x23C, "actor sound handles are retail +0x23C");
_Static_assert(__builtin_offsetof(FieldPuzzleControllerTaskState, home_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(sizeof(FieldPuzzleControllerTaskState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(FieldPuzzleControllerTaskTask, state_19) == 0x19, "task state is at retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(FieldPuzzleControllerTaskTask, state_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(sizeof(FieldPuzzleControllerTaskStatics) == 0x3C, "field_puzzle_statics is 0x3C bytes");
_Static_assert(__builtin_offsetof(SpawnController, record_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(Actor, timer_E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(Actor, pose_170) == 0x170, "actor +0x170 keeps its retail offset");
_Static_assert(__builtin_offsetof(Actor, elapsed_18C) == 0x18C, "actor frame is retail +0x18C");
_Static_assert(__builtin_offsetof(Actor, controller_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(Actor, phase_1EC) == 0x1EC, "actor +0x1EC keeps its retail offset");
_Static_assert(__builtin_offsetof(Actor, slot_232) == 0x232, "actor +0x232 keeps its retail offset");
_Static_assert(__builtin_offsetof(Actor, target_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(sizeof(Actor) == 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ActorTask, owner_08) == 0x08, "task parent is at host +0x08 (task.h)");
_Static_assert(__builtin_offsetof(ActorTask, flags_18) == 0x18, "task flags are at retail +0x18 (task.h)");
_Static_assert(__builtin_offsetof(ActorTask, actor_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(sizeof(FieldPuzzleMarkerTaskStatics) == 0x3C, "field_puzzle_statics is 0x3C bytes");
_Static_assert(__builtin_offsetof(FieldPuzzlePointerTaskRouteState, enabled_184) == 0x184, "actor +0x184 keeps its retail offset");
_Static_assert(__builtin_offsetof(FieldPuzzlePointerTaskRouteState, controller_1c8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(FieldPuzzlePointerTaskRouteState, index_232) == 0x232, "actor +0x232 keeps its retail offset");
_Static_assert(__builtin_offsetof(FieldPuzzlePointerTaskRouteState, target_24c) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(sizeof(FieldPuzzlePointerTaskRouteState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(FieldPuzzlePointerTaskCallbackTask, source_08) == 0x08, "task parent is at host +0x08 (task.h)");
_Static_assert(__builtin_offsetof(FieldPuzzlePointerTaskCallbackTask, flags_18) == 0x18, "task flags are at retail +0x18 (task.h)");
_Static_assert(__builtin_offsetof(FieldPuzzlePointerTaskCallbackTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(sizeof(FieldPuzzlePointerTaskStatics) == 0x3C, "field_puzzle_statics is 0x3C bytes");
_Static_assert(__builtin_offsetof(FieldPuzzleProximitySoundsState, config_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(FieldPuzzleProximitySoundsState, sound_a_21E) == 0x21E, "actor +0x21E keeps its retail offset");
_Static_assert(__builtin_offsetof(FieldPuzzleProximitySoundsState, sound_a_23C) == 0x23C, "actor sound handle is retail +0x23C");
_Static_assert(__builtin_offsetof(FieldPuzzleProximitySoundsState, sound_b_240) == 0x240, "actor sound handle is retail +0x240");
_Static_assert(sizeof(FieldPuzzleProximitySoundsState) <= 0x270, "the actor payload is 0x270 bytes");

extern FieldPuzzleControllerTaskRect puzzle_gauge_rect;
extern const char puzzle_transition_text[];
/* skies: language (decision 0048): Japanese text the executable map moved (language.h). */
extern const char *skies_language_string(const char *us);
extern f32 cube_path_point[3];
extern FieldPuzzleLeadMotionMachineVec3u lead_motion_rotation;
extern f32 puzzle_lead_approach_step[3];
extern FieldScriptState field_script_state;
extern FieldPuzzleControllerTaskSystem event_flag_bits;
extern Vec3f camera_view[2];
extern FieldPuzzleMarkerTaskDescriptor field_puzzle_descriptors[];
extern Vec3f field_puzzle_positions[];
extern Vec3f field_puzzle_slots[];
extern s32 player_script_held;
extern s32 encounter_gate;
extern FieldActor *player_actor;
extern s32 field_puzzle_mode;
extern s32 field_puzzle_steer_speed;
extern FieldPuzzleControllerTaskTask *field_puzzle_pointer;
extern s16 field_puzzle_a_presses;
extern FieldPuzzleMessageBlock *field_puzzle_message_block;
extern s32 lbl_8034778C;
extern s32 field_puzzle_search_held;
extern s32 field_puzzle_alert_state;
extern s32 field_puzzle_part_touching;
extern s32 field_puzzle_marker_grown;
extern s32 field_puzzle_miss_timer;

extern void sprite_draw_record(void *sprite, s32 frame, s32 mode, f32 depth);
extern void camera_free_look_publish(Vec2 *value, s32 arg);
extern void field_record_remove_by_kind(s32 value);
extern s32 field_message_post(u32 field0, u32 field4, u32 field8, u32 fieldC);
extern s32 directions_within_35_degrees(CameraView *vectors, RouteState *route);
extern void route_task_release(FieldPuzzleControllerTaskTask *task);
extern void player_action_gate_set(s32 value);
extern s32 player_variant_index(void);
extern void object_param_block_set_defaults(s32 value, FieldPuzzleControllerTaskState *state);
extern void script_actor_step(FieldPuzzleControllerTaskState *state);
extern void actor_script_state_free(FieldPuzzleControllerTaskState *state);
extern void actor_script_state_create(FieldPuzzleControllerTaskTask *task);
extern void menu_rotate_length_vector(FieldPuzzleLeadMotionMachineVec3u *target, Vec3f *velocity, f32 scale);
extern s32 points_within_xz_distance(Vec3f *left, Vec3f *right, f32 distance);
extern void record_rotation_between_points(Vec3f *from, Vec3f *to, AngleVec *output);
extern f32 points_distance(const Vec3f *left, const Vec3f *right);
extern void actor_record_rotation_angles(FieldActor *object, AngleVec *output);
extern void actor_record_motion_restart(Actor *actor, u32 pose);
extern f32 route_table_value_fraction_twin(FieldPuzzleControllerTaskState *state, s32 kind);
extern void actor_publish_collision_transform(RouteObject *route);
extern s32 controller_table_nonempty(FieldPuzzleLeadMotionMachineRoute *route);
extern s32 route_parameter_count_at_least(FieldPuzzleControllerTaskState *state, s32 kind);
extern FieldPuzzleControllerTaskTask *route_actor_task_spawn(FieldPuzzleControllerTaskTask *task, void (*callback)(FieldPuzzleControllerTaskTask *));
extern f32 screen_depth_map_range(f32 value);
extern void angle_pitch_and_yaw_of_vector(s32 rotation[3], const Vec3f *vector);
extern FieldPuzzleMessageBlock *arena_allocate_counted_list0(s32 heap, u32 size);
extern void actor_model_draw(FieldPuzzlePointerTaskRouteState *route, Vec3f *position, s32 descriptor);
extern void route_object_draw_with_textures(FieldPuzzlePartFaceAndPulseChild *child);
extern void inventory_add_item(s16 value);
extern void sound_handle_set_volume(void *handle, s32 volume);
extern void sound_request_stop_by_id(s32 handle);
extern void *sound_effect_play(s32 first, s32 enabled, s32 second);
extern void collision_list_update_world(void *publisher);
extern void *collision_list_find_touching(s32 size, void *publisher);
extern void texture_cache_release_list(FieldPuzzleControllerTaskModel *model, s32 arg);
extern void texture_cache_register_list(void *data);
extern u32 fn_8025A1A4(f32 value);
extern s32 game_rand(void);
extern f64 fn_802622D8(double value);
extern f64 fn_80262840(double value);
extern f32 geometry_points_distance(const Vec3f *first, const Vec3f *second);
extern s32 render_matrix_pop_several(s32 count);
extern void render_matrix_project_to_screen(Matrix34 *matrix, const Vec3f *input, Vec2 *output);
extern s32 render_matrix_push_copy(void *source);
extern void line_mesh_draw(DrawFixedColourLinePacket *packet, u32 vertex_count, u32 mode);

void field_puzzle_controller_task(FieldPuzzleControllerTaskTask *task);
void field_puzzle_part_face_and_pulse(FieldPuzzlePartFaceAndPulseObject *object);
void field_puzzle_falling_particle_step(FieldPuzzleFallingParticleStepObject *object);
void field_puzzle_marker_task(ActorTask *task);
void draw_fixed_colour_line(const Vec3f *first, const Vec3f *second);
void field_puzzle_part_bob_and_fade(RouteTask *task);
void route_object_message_transition(RouteObjectMessageTransitionObject *object);
void field_puzzle_pointer_task(FieldPuzzlePointerTaskCallbackTask *task);
s32 field_puzzle_cursor_steer(RouteState *route, f32 distance);
void field_puzzle_target_path_step(FieldPuzzleTargetPathStepObject *object, s32 steps);
void field_puzzle_lead_motion_machine(FieldPuzzleLeadMotionMachineRoute *route);
void field_puzzle_proximity_sounds(FieldPuzzleProximitySoundsState *state, s32 distance);
u16 field_puzzle_lead_plan_wander(FieldActor *object, s32 force);
u16 field_puzzle_lead_plan_wander_fixed(FieldActor *object, s32 force);
u16 field_puzzle_lead_plan_approach(FieldPuzzleLeadPlanApproachObject *object, s32 force);
u16 field_puzzle_lead_plan_chase(FieldPuzzleLeadPlanChaseObject *object, s32 force);
u8 actor_pick_direction_adjacent(ActorPickDirectionAdjacentEntity *entity, int index_wide);
u8 actor_pick_direction_near(ActorPickDirectionAdjacentEntity *entity, int index_wide, int tolerance_wide);

/* --- 0x801E8CA4: field puzzle controller task --- */

#define CONFIG(state) ((FieldPuzzleControllerTaskConfig *)HOST((state)->config_1C8))

#define FIELD_PUZZLE_CONTROLLER_TASK_RECORD(state) ((FieldPuzzleControllerTaskRecord *)HOST(CONFIG(state)->record_10))

#define PARAMS(state) ((s32 *)HOST(CONFIG(state)->params_1C))

#define RESOURCE(state, i) ((FieldPuzzleControllerTaskResource *)HOST(((GuestPtr *)HOST(CONFIG(state)->resources_14))[i]))

#define MODEL(state) ((FieldPuzzleControllerTaskModel *)HOST((state)->model_100))

#define FIELD_PUZZLE_CONTROLLER_TASK_STATICS (*(FieldPuzzleControllerTaskStatics *)(((u8 *)&field_puzzle_descriptors) - sizeof(FieldPuzzleControllerTaskStatics)))

#define s_field_puzzle_controller_task_tint FIELD_PUZZLE_CONTROLLER_TASK_STATICS.tint_00

#define s_field_puzzle_controller_task_camera_previous FIELD_PUZZLE_CONTROLLER_TASK_STATICS.camera_previous_0C

#define s_field_puzzle_controller_task_camera_current FIELD_PUZZLE_CONTROLLER_TASK_STATICS.camera_current_18

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the actor
 * (the task's 0x270-byte payload, and the children it spawns through route_actor_task_spawn)
 * keeps its retail layout, so its model (+0xE4), animation (+0xE8), texture list
 * (+0x100) and field record (+0x1C8) slots hold guest addresses (guest.h). So do the
 * record's parameter list (+0x10), model list (+0x14) and its items, +0x1C chunk list
 * and texture list (+0x20) (model_data.h); a model list item's first word (the
 * model a reference chunk names, model_file_resolve_chunk) is copied into a child's +0xE4 as it
 * is, and the texture list at item + 8 is stored as its guest address. The texture
 * lists keep their retail {entries, count} layout, so the count at +0x04 is a u32.
 * The chunk word copied into +0xEC stays the s32 the decomp copies. The unit's
 * statics are the retail .bss block field_puzzle_statics that field_puzzle_pointer_task also reads (tint)
 * instead of a private copy; the matching-only accessor is dropped.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * State 0 sets up the script state (actor_script_state_create) and the puzzle globals and goes to
 * state 8 when the record's flag is already set, else 1. State 1 spawns the pointer
 * (field_puzzle_pointer_task), the optional marker (field_puzzle_marker_task), four rings (field_puzzle_part_face_and_pulse) and 30
 * particles (field_puzzle_falling_particle_step), each with its model and texture list from the record's
 * model list. The run states follow the player's distance from home: the gauge, the
 * proximity sounds (field_puzzle_proximity_sounds) and the stage logic (route_object_message_transition), finishing at
 * stage 5 by setting the record's flag. States 7/0xFF reset and stop the sounds, then
 * with 8 release the script state and the task.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/*
 * The retail unit's .bss statics are shared objects (decision 0008): the 0x3C-byte
 * block field_puzzle_statics (tint, previous and current camera position, then the two
 * Vec3s field_puzzle_marker_task keeps at +0x24/+0x30), the 30 descriptors field_puzzle_descriptors, the 30
 * positions field_puzzle_positions and the 30 slots field_puzzle_slots, which field_puzzle_lead_motion_machine, field_puzzle_part_face_and_pulse
 * and field_puzzle_cursor_steer reach by name. Per-file statics would give each file a copy of its
 * own. field_puzzle_statics has no label of its own in the link: it ends where field_puzzle_descriptors
 * begins in the retail image.
 */

static inline void field_puzzle_controller_task_apply_level(FieldPuzzleControllerTaskState *state, int level_wide)
{
    u16 level = (u16)level_wide; /* skies: narrowed on entry, as on PowerPC */
    if (state != 0) {
        state->level_170 = level;
        ((void (*)(FieldPuzzleControllerTaskState *, int))actor_record_motion_restart)(state, state->level_170);
    }
}

static inline void field_puzzle_controller_task_stop_sounds(FieldPuzzleControllerTaskState *state)
{
    if (state->sound_a_21E != 0) {
        sound_request_stop_by_id(state->sound_a_23C);
        state->sound_a_21E = 0;
    }
    if (state->sound_b_21F != 0) {
        sound_request_stop_by_id(state->sound_b_240);
        state->sound_b_21F = 0;
    }
}

static inline void field_puzzle_controller_task_draw_gauge(FieldPuzzleControllerTaskState *state, int matched_wide, u32 limit)
{
    s16 matched = (s16)matched_wide; /* skies: narrowed on entry, as on PowerPC */
    FieldPuzzleControllerTaskSprite sprite;
    FieldPuzzleControllerTaskRect rect;
    f32 depth;
    s32 hidden;

    depth = 0.0f / (f32)limit;
    rect = puzzle_gauge_rect;
    if (field_puzzle_miss_timer == 0) {
        sprite.index = state->frame_210 += 0x16C;
    } else {
        sprite.index = state->frame_210;
    }
    sprite.owner = HOST(CONFIG(state)->owner_20);
    sprite.scale_y = sprite.scale_x = 0.5f;
    sprite.x = 320.0f;
    sprite.y = 240.0f;
    sprite.rect = &rect;
    hidden = !matched || field_puzzle_miss_timer != 0 ? 1 : 0;
    sprite.rect->visible_10 = !hidden;
    sprite_draw_record(&sprite, 0, 0x21, screen_depth_map_range(-1.0799999f + depth));
}

void field_puzzle_controller_task(FieldPuzzleControllerTaskTask *task)
{
    FieldPuzzleControllerTaskState *state;
    FieldPuzzleControllerTaskTask *child;
    FieldPuzzleControllerTaskState *route;
    s32 blocked;
    f32 distance;
    s16 matched;
    s32 *params;
    s32 i;

    blocked = player_variant_index();
    state = task->state_24;
    switch (task->state_19) {
    case 0:
        actor_script_state_create(task);
        field_puzzle_alert_state = 0;
        field_puzzle_miss_timer = 0;
        s_field_puzzle_controller_task_camera_previous.x = s_field_puzzle_controller_task_camera_previous.y = s_field_puzzle_controller_task_camera_previous.z = 0.0f;
        s_field_puzzle_controller_task_tint.x = s_field_puzzle_controller_task_tint.y = s_field_puzzle_controller_task_tint.z = 1.0f;
        field_puzzle_marker_grown = 0;
        state->timer_1ED = 0;
        state->stage_1EC = 0;
        state->field_208 = 0;
        field_puzzle_search_held = 0;
        lbl_8034778C = 0;
        player_action_gate_set(0);
        field_puzzle_mode = FIELD_PUZZLE_CONTROLLER_TASK_RECORD(state)->mode_38;
        field_puzzle_a_presses = 0;
        state->id_232 = FIELD_PUZZLE_CONTROLLER_TASK_RECORD(state)->flag_3C - 0xAF0;
        state->speed_B8 = 0.5f;
        state->phase_168 = 0;
        state->count_1FC = 0;
        field_puzzle_steer_speed = 300;
        {
            u32 flag = FIELD_PUZZLE_CONTROLLER_TASK_RECORD(state)->flag_3C;
            u32 set = ((u32 *)&event_flag_bits)[flag >> 5] & (1 << (flag & 0x1F));
            set = set != 0;
            if (set) {
                task->state_19 = 8;
            } else {
                task->state_19 = 1;
            }
        }
        break;
    case 1:
        if (state->model_100 != 0) {
            texture_cache_register_list(MODEL(state));
        }
        if (CONFIG(state)->owner_20 != 0) {
            texture_cache_register_list(HOST(CONFIG(state)->owner_20));
        }
        state->home_24C.x = state->x_38;
        state->home_24C.y = state->y_3C;
        state->home_24C.z = state->z_40;
        params = PARAMS(state);
        state->param_EC = params[0] > 1 ? params[2] : 0;
        object_param_block_set_defaults(0, state);
        state->field_74 = 0;
        state->field_04 = 0;
        task->state_19 = 5;
        state->phase_168 = 0;
        field_puzzle_pointer = route_actor_task_spawn(task, field_puzzle_pointer_task);
        field_puzzle_pointer->state_24->data_E4 = RESOURCE(state, 2)->header_00;
        field_puzzle_pointer->state_24->model_100 = GUEST(RESOURCE(state, 2)->data_08);
        field_puzzle_pointer->state_24->config_1C8 = state->config_1C8;
        route = field_puzzle_pointer->state_24;
        if (route != 0 && route->level_170 != 10) {
            field_puzzle_controller_task_apply_level(route, 10);
        }
        texture_cache_register_list(MODEL(field_puzzle_pointer->state_24));
        field_puzzle_pointer->state_24->x_38 = state->x_38;
        field_puzzle_pointer->state_24->y_3C = state->y_3C;
        field_puzzle_pointer->state_24->z_40 = state->z_40;
        field_puzzle_pointer->state_24->rot_44 = state->rot_44;
        field_puzzle_pointer->state_24->rot_48 = state->rot_48;
        field_puzzle_pointer->state_24->rot_4C = state->rot_4C;
        field_puzzle_pointer->state_24->flag_16C = 1;
        field_puzzle_pointer->state_24->phase_168 = 1;
        field_puzzle_pointer->state_24->stage_1EC = 0;
        field_puzzle_pointer->state_24->radius_190 = route_table_value_fraction_twin(state, 0xC);
        route = field_puzzle_pointer->state_24;
        if (route != 0) {
            f32 height = 0.0f;

            if (route_parameter_count_at_least(route, 0xF) != 0) {
                f32 raw;

                raw = (f32)FIELD_PUZZLE_CONTROLLER_TASK_RECORD(route)->height_30;
                height = raw *= 0.03f;
            }
            route->height_164 = height;
            route->field_172 = 0xB;
        }
        route = field_puzzle_pointer->state_24;
        route->home_24C.x = state->x_38;
        route->home_24C.y = state->y_3C;
        route->home_24C.z = state->z_40;
        field_puzzle_pointer->state_24->field_22C = 0;
        field_puzzle_pointer->state_24->field_22E = 0;
        field_puzzle_pointer->state_24->field_230 = 0;
        field_puzzle_pointer->state_24->id_232 = FIELD_PUZZLE_CONTROLLER_TASK_RECORD(state)->flag_3C - 0xAF0;
        field_puzzle_pointer->state_24->group_176 = state->group_176;
        if ((event_flag_bits.flags_48 & 0x10) != 0) {
            child = route_actor_task_spawn(task, field_puzzle_marker_task);
            child->state_24->data_E4 = RESOURCE(state, 3)->header_00;
            child->state_24->model_100 = GUEST(RESOURCE(state, 3)->data_08);
            child->state_24->config_1C8 = state->config_1C8;
            texture_cache_register_list(MODEL(child->state_24));
            route = child->state_24;
            if (route != 0 && route->level_170 != 0xE) {
                field_puzzle_controller_task_apply_level(route, 0xE);
            }
            child->state_24->speed_B4 = 0.0f;
            child->state_24->speed_B8 = 0.0f;
            child->state_24->speed_BC = 0.0f;
            child->state_24->flag_16C = 1;
            child->state_24->phase_168 = 2;
            child->state_24->radius_190 = 1.0f;
            child->state_24->group_176 = state->group_176;
            route = child->state_24;
            route->home_24C.x = state->x_38;
            route->home_24C.y = state->y_3C;
            route->home_24C.z = state->z_40;
            child->state_24->field_202 = 0;
            state->field_20A = ((FieldPuzzleControllerTaskLink *)HOST(child->state_24->link_E8))->value_04;
            child->state_24->id_232 = FIELD_PUZZLE_CONTROLLER_TASK_RECORD(state)->flag_3C - 0xAF0;
        }
        state->frame_210 = 0;
        for (i = 0; i < 4; i++) {
            f32 scale;

            child = route_actor_task_spawn(task, field_puzzle_part_face_and_pulse);
            child->state_24->data_E4 = RESOURCE(state, 4)->header_00;
            child->state_24->model_100 = GUEST(RESOURCE(state, 4)->data_08);
            child->state_24->config_1C8 = state->config_1C8;
            params = PARAMS(state);
            child->state_24->param_EC = params[0] > 3 ? params[4] : 0;
            texture_cache_register_list(MODEL(child->state_24));
            scale = 0.4f * (f32)i + 0.5f;
            child->state_24->scale_58 = scale;
            child->state_24->scale_54 = scale;
            child->state_24->scale_50 = scale;
            child->state_24->phase_168 = i * -5;
            child->state_24->group_176 = state->group_176;
            child->state_24->field_20A = 0;
            route = child->state_24;
            route->home_24C.x = state->x_38;
            route->home_24C.y = state->y_3C;
            route->home_24C.z = state->z_40;
            child->state_24->id_232 = FIELD_PUZZLE_CONTROLLER_TASK_RECORD(state)->flag_3C - 0xAF0;
        }
        for (i = 0; i < 0x1E; i++) {
            child = route_actor_task_spawn(task, field_puzzle_falling_particle_step);
            child->state_24->data_E4 = RESOURCE(state, 4)->header_00;
            child->state_24->model_100 = GUEST(RESOURCE(state, 4)->data_08);
            child->state_24->config_1C8 = state->config_1C8;
            params = PARAMS(state);
            child->state_24->param_EC = params[0] > 3 ? params[4] : 0;
            texture_cache_register_list(MODEL(child->state_24));
            child->state_24->phase_168 = 0;
            child->state_24->level_170 = 0;
            child->state_24->field_172 = 0;
            child->state_24->group_176 = state->group_176;
            route = child->state_24;
            route->home_24C.x = state->x_38;
            route->home_24C.y = state->y_3C;
            route->home_24C.z = state->z_40;
            child->state_24->id_232 = FIELD_PUZZLE_CONTROLLER_TASK_RECORD(state)->flag_3C - 0xAF0;
        }
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    default:
        script_actor_step(state);
        {
            Vec3f leader;
            Vec3f home;

            leader.x = (*(FieldPuzzleControllerTaskState * *)&player_actor)->x_38;
            leader.y = (*(FieldPuzzleControllerTaskState * *)&player_actor)->y_3C;
            leader.z = (*(FieldPuzzleControllerTaskState * *)&player_actor)->z_40;
            home.x = state->home_24C.x;
            home.y = state->home_24C.y;
            home.z = state->home_24C.z;
            distance = geometry_points_distance(&leader, &home);
        }
        if (field_puzzle_mode != 2) {
            s_field_puzzle_controller_task_camera_previous.x = s_field_puzzle_controller_task_camera_current.x;
            s_field_puzzle_controller_task_camera_previous.y = s_field_puzzle_controller_task_camera_current.y;
            s_field_puzzle_controller_task_camera_previous.z = s_field_puzzle_controller_task_camera_current.z;
            s_field_puzzle_controller_task_camera_current.x = camera_view[0].x;
            s_field_puzzle_controller_task_camera_current.y = camera_view[0].y;
            s_field_puzzle_controller_task_camera_current.z = camera_view[0].z;
            if (blocked == 0 && encounter_gate == 1 && s_field_puzzle_controller_task_camera_previous.x == s_field_puzzle_controller_task_camera_current.x &&
                s_field_puzzle_controller_task_camera_previous.y == s_field_puzzle_controller_task_camera_current.y && s_field_puzzle_controller_task_camera_previous.z == s_field_puzzle_controller_task_camera_current.z &&
                (event_flag_bits.flags_48 & 0x10) != 0) {
                field_puzzle_search_held = 1;
                if (state->count_1FC++ >= 0xF) {
                    field_puzzle_part_bob_and_fade(task);
                    if (distance < (f32)FIELD_PUZZLE_CONTROLLER_TASK_RECORD(state)->near_24 &&
                        state->stage_1EC == 0) {
                        matched = 0;
                        if (field_puzzle_alert_state == 8) {
                            matched = 1;
                        }
                        field_puzzle_controller_task_draw_gauge(state, matched, FIELD_PUZZLE_CONTROLLER_TASK_RECORD(state)->near_24);
                        if (state->phase_168 == 0) {
                            field_puzzle_alert_state = 0;
                        }
                    }
                    state->count_1FC = 0xF;
                }
            } else {
                field_puzzle_search_held = 0;
                field_puzzle_alert_state = 0;
                state->speed_B8 = 0.5f;
                state->phase_168 = 0;
                state->count_1FC = 0;
                field_puzzle_marker_grown = 0;
                field_puzzle_steer_speed = 300;
            }
        } else {
            field_puzzle_search_held = 1;
            if (field_puzzle_a_presses >= 1) {
                field_puzzle_part_bob_and_fade(task);
            }
            if (state->stage_1EC == 0) {
                matched = 0;
                if (field_puzzle_alert_state == 8) {
                    matched = 1;
                }
                if (field_puzzle_a_presses == 1) {
                    field_puzzle_controller_task_draw_gauge(state, matched, FIELD_PUZZLE_CONTROLLER_TASK_RECORD(state)->near_24);
                }
                if (state->phase_168 == 0) {
                    field_puzzle_alert_state = 0;
                }
            }
        }
        if (state->timer_1ED++ >= 0x2D) {
            if ((state->stage_1EC < 3 &&
                 ((event_flag_bits.flags_80 & 1) == 0 || state->id_232 == 0x11) &&
                 (event_flag_bits.flags_160 & 0x80000000) == 0 &&
                 (event_flag_bits.flags_48 & 0x10) != 0 && player_script_held == 0 &&
                 distance <= (f32)FIELD_PUZZLE_CONTROLLER_TASK_RECORD(state)->far_28 && blocked == 0) ||
                (field_puzzle_mode != 0 && distance <= (f32)FIELD_PUZZLE_CONTROLLER_TASK_RECORD(state)->far_28)) {
                field_puzzle_proximity_sounds(state, (s32)distance);
            } else {
                field_puzzle_controller_task_stop_sounds(state);
            }
            state->timer_1ED = 0x2D;
        }
        if (distance < (f32)FIELD_PUZZLE_CONTROLLER_TASK_RECORD(state)->near_24 || field_puzzle_mode == 2) {
            route_object_message_transition(state);
            player_action_gate_set(state->stage_1EC);
        }
        if (state->stage_1EC == 5) {
            u32 flag;

            task->state_19 = 0xFF;
            flag = FIELD_PUZZLE_CONTROLLER_TASK_RECORD(state)->flag_3C;
            ((u32 *)&event_flag_bits)[flag >> 5] |= 1 << (flag & 0x1F);
        }
        if (field_puzzle_mode == 2 && (pad_record_table[0]->pressed & 0x100) != 0 && field_puzzle_a_presses < 2) {
            field_puzzle_a_presses++;
        }
        break;
    case 7:
    case 0xFF:
        {
            Vec2 zero;

            field_puzzle_alert_state = 0;
            state->stage_1EC = 0;
            zero.x = zero.y = 0.0f;
            camera_free_look_publish(&zero, 0);
        }
        player_action_gate_set(0);
        field_puzzle_miss_timer = 0;
        s_field_puzzle_controller_task_tint.x = s_field_puzzle_controller_task_tint.y = s_field_puzzle_controller_task_tint.z = 1.0f;
        if (state->model_100 != 0 && MODEL(state)->data_04 != 0) {
            texture_cache_release_list(MODEL(state), 0);
        }
        field_puzzle_controller_task_stop_sounds(state);
    case 8:
        actor_script_state_free(state);
        route_task_release(task);
        break;
    case 0xFE:
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801E9AE0: turn a puzzle part to the reference and pulse it --- */

static inline f32 DistanceToReference(FieldPuzzlePartFaceAndPulseChild *first_child)
{
    Vec3f child_position;
    Vec3f global_position;
    FieldActor *global = (*(FieldActor * *)&player_actor);
    global_position.x = global->position.x;
    global_position.y = global->position.y;
    global_position.z = global->position.z;
    child_position.x = first_child->position_24c.x;
    child_position.y = first_child->position_24c.y;
    child_position.z = first_child->position_24c.z;
    return geometry_points_distance(&global_position, &child_position);
}

/*
 * field_puzzle_part_face_and_pulse: turn a puzzle part to the reference and pulse it.
 *
 * Game: places the part from the two position tables facing the reference position, grows and
 *   shrinks each scale axis between 0.5 and 2, and by mode either ends below a distance or
 *   activates the part within one.
 * In: the part's task.
 * Out: none.
 * Side effects: writes the part.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void field_puzzle_part_face_and_pulse(FieldPuzzlePartFaceAndPulseObject *object)
{
    FieldPuzzlePartFaceAndPulseChild *child;
    s32 rotation[3];
    f32 distance;
    int axis;

    if ((((u8 *)object->resource_08)[0x18] & 0x40) != 0) {
        object->flags_18 |= 0x40;
        return;
    }

    distance = DistanceToReference(object->child_24);

    child = object->child_24;
    angle_pitch_and_yaw_of_vector(rotation, (const Vec3f *)((u8 *)((f32 *)&camera_view) + 0xc));
    child->field_044 = rotation[0] - 0x4000;
    child->field_048 = rotation[1];
    child->field_04c = rotation[2];
    if (skies_facing_on) { /* photo mode */
        skies_facing_taken(SKIES_FACING_LYING);
    }
    child->field_03c =
        ((f32 *)&field_puzzle_slots)[child->index_232 * 3 + 1] + ((f32 *)&field_puzzle_positions)[child->index_232 * 3 + 1];
    child->field_038 =
        ((f32 *)&field_puzzle_slots)[child->index_232 * 3] + ((f32 *)&field_puzzle_positions)[child->index_232 * 3];
    child->field_040 =
        ((f32 *)&field_puzzle_slots)[child->index_232 * 3 + 2] + ((f32 *)&field_puzzle_positions)[child->index_232 * 3 + 2];

    if (child->field_168 == 0) {
        for (axis = 0; axis < 3; axis++) {
            child->scale[axis] += 0.05f;
            if (field_puzzle_alert_state)
                child->scale[axis] += 0.05f;
            if (child->scale[axis] >= 2.0f) {
                child->field_168 = 1;
                child->scale[axis] = 2.0f;
            }
        }
    } else {
        for (axis = 0; axis < 3; axis++) {
            child->scale[axis] -= 0.05f;
            if (field_puzzle_alert_state)
                child->scale[axis] -= 0.05f;
            if (child->scale[axis] <= 0.5f) {
                child->field_168 = 0;
                child->scale[axis] = 0.5f;
            }
        }
    }

    if (field_puzzle_marker_grown == 1) {
        child->field_184 = 1;
        if (distance < (f32)((FieldPuzzlePartFaceAndPulseData *)((void *)skies_host_address(((FieldPuzzlePartFaceAndPulseControl *)skies_host_address(child->control_1c8))->data_10)))->field_28) {
            object->flags_18 |= 0x40;
            return;
        }
        return;
    } else {

        child->field_184 = 0;
        if (field_puzzle_alert_state == 0) {
            route_object_draw_with_textures(child);
        } else {
            if (DistanceToReference(child) <
                    (f32)((FieldPuzzlePartFaceAndPulseData *)((void *)skies_host_address(((FieldPuzzlePartFaceAndPulseControl *)skies_host_address(child->control_1c8))->data_10)))->field_24 ||
                field_puzzle_mode != 0) {
                route_object_draw_with_textures(child);
            }
        }
    }
}

/* --- 0x801E9EA8: one frame of a puzzle part's falling particle --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * field_puzzle_falling_particle_step: one frame of a puzzle part's falling particle.
 *
 * Game: state 0 gives it a random size, place round the part, life and fall speed; state 1 lets it
 *   fall and fade; state 2 waits for the global hold to clear.
 * In: the particle's task.
 * Out: none.
 * Side effects: writes the particle; draws random numbers.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void field_puzzle_falling_particle_step(FieldPuzzleFallingParticleStepObject *object)
{
    FieldPuzzleFallingParticleStepChild *child;
    s32 rotation[3];
    f32 size;
    f32 radius;
    f32 angle;
    f32 height;
    s32 axis;

    if (object->resource_08[0x18] & 0x40) {
        object->flags_18 |= 0x40;
        return;
    }

    child = object->child_24;
    switch (child->state_168) {
    case 0:
        size = 0.5f * (3.0517578e-5f * (f32)game_rand()) + 0.01f;
        angle = 0.017453289f * (f32)(game_rand() % 360);
        radius = 1.8f * (3.0517578e-5f * (f32)game_rand());
        height = 5.0f * (3.0517578e-5f * (f32)game_rand()) + (-3.0f);
        child->scale_050[0] = size;
        child->scale_050[1] = size;
        child->scale_050[2] = size;
        child->x_038 = radius * fn_80262840(angle) + ((f32 *)&field_puzzle_slots)[child->index_232 * 3];
        child->z_040 = radius * fn_802622D8(angle) + ((f32 *)&field_puzzle_slots)[child->index_232 * 3 + 2];
        if (child->dropped_170 == 0) {
            child->y_03c = (height + ((f32 *)&field_puzzle_slots)[child->index_232 * 3 + 1]) - 30.0f * (3.0517578e-5f * (f32)game_rand());
            child->dropped_170 = 1;
        } else {
            child->y_03c = height + ((f32 *)&field_puzzle_slots)[child->index_232 * 3 + 1];
        }
        child->life_01c = 255.0f;
        child->fall_0b8 = 0.2f * (3.0517578e-5f * (f32)game_rand()) + 0.1f;
        child->phase_172 = game_rand() % 8;
        child->state_168++;
        break;
    case 1:
        child->y_03c -= child->fall_0b8;
        child->life_01c -= (f32)(game_rand() % 15 + 5);
        if (child->life_01c <= 0.0f) {
            child->life_01c = 0.0f;
            child->state_168 = 0;
            if (field_puzzle_marker_grown == 1) {
                child->state_168 = 2;
            }
        }
        angle_pitch_and_yaw_of_vector(rotation, (const Vec3f *)((u8 *)((f32 *)&camera_view) + 0xC));
        child->rotation_044 = rotation[0] - 0x4000;
        child->rotation_048 = rotation[1];
        child->rotation_04c = rotation[2];
        if (skies_facing_on) { /* photo mode */
            skies_facing_taken(SKIES_FACING_LYING);
        }
        route_object_draw_with_textures(child);
        if (child->phase_172 < 4) {
            for (axis = 0; axis < 3; axis++) {
                child->scale_050[axis] += 0.05f;
            }
        } else {
            for (axis = 0; axis < 3; axis++) {
                child->scale_050[axis] -= 0.05f;
            }
        }
        if (child->phase_172++ >= 8) {
            child->phase_172 = 0;
        }
        break;
    case 2:
        if (field_puzzle_marker_grown == 0) {
            child->state_168 = 0;
        }
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801EA2DC: field puzzle marker task --- */

#define FIELD_PUZZLE_MARKER_TASK_STATICS (*(FieldPuzzleMarkerTaskStatics *)((u8 *)field_puzzle_descriptors - sizeof(FieldPuzzleMarkerTaskStatics)))

#define s_field_puzzle_marker_task_step FIELD_PUZZLE_MARKER_TASK_STATICS.step_24

#define s_field_puzzle_marker_task_facing FIELD_PUZZLE_MARKER_TASK_STATICS.facing_30

#define s_slots field_puzzle_slots

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the task header is the host SkiesTask (task.h): after the parent pointer
 * (host +0x08) the decomp's `pad[0xC]` put the flags at host +0x1C; here they are at
 * their retail +0x18, and slot 0 stays at host +0x28.
 * The actor (the task's 0x270-byte payload) keeps its retail layout, so its motion
 * (+0xE8) and field record (+0x1C8) slots hold guest addresses (guest.h), as does the
 * record's parameter list (+0x10); all are read through HOST(). The unit's statics
 * are the retail .bss objects (field_puzzle_statics's step and facing vectors, the slots
 * field_puzzle_slots that field_puzzle_lead_motion_machine fills) instead of private copies; the matching-only
 * accessor is dropped. The decomp's trailing padding, which ran 0x14 bytes past the
 * payload, is cut to the payload's end.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Ends with its parent (flag 0x40). State 0 waits for the player within the record's
 * radius (word 8) with the gauge matched (or the scripted mode) and starts the cue;
 * state 1 places the marker in front of the camera and aims it at the actor's slot;
 * states 2..4 fly it there, grow and shrink it (setting field_puzzle_marker_grown when grown) and
 * fly it back.
 */

/*
 * The retail unit's .bss statics are shared objects (decision 0008): the 0x3C-byte
 * block field_puzzle_statics (tint, previous and current camera position, then the two
 * Vec3s field_puzzle_marker_task keeps at +0x24/+0x30), the 30 descriptors field_puzzle_descriptors, the 30
 * positions field_puzzle_positions and the 30 slots field_puzzle_slots, which field_puzzle_lead_motion_machine, field_puzzle_part_face_and_pulse
 * and field_puzzle_cursor_steer reach by name. Per-file statics would give each file a copy of its
 * own. field_puzzle_statics has no label of its own in the link: it ends where field_puzzle_descriptors
 * begins in the retail image.
 */

void field_puzzle_marker_task(ActorTask *task) {
    Actor *actor;
    AngleVec angles;
    Vec3f anchor;
    Vec3f target;
    f32 distance;
    s32 i;
    s16 ticks;

    if ((task->owner_08->flags_18 & 0x40) != 0) {
        task->flags_18 |= 0x40;
        return;
    }

    actor = task->actor_24;
    anchor.x = player_actor->position.x;
    anchor.y = player_actor->position.y;
    anchor.z = player_actor->position.z;
    target.x = actor->target_24C.x;
    target.y = actor->target_24C.y;
    target.z = actor->target_24C.z;
    distance = geometry_points_distance(&anchor, &target);
    angle_pitch_and_yaw_of_vector(&angles, &(*(Cage *)&camera_view).extent);

    switch (actor->state_202) {
    case 0:
        if (field_puzzle_mode == 2) {
            if (field_puzzle_a_presses == 2 && actor->phase_1EC == 0) {
                actor->state_202 = 1;
                ((s32 (*)(s32, s32, s32))sound_effect_play)(0, 1, 0x22);
                actor->phase_1EC = 1;
                field_puzzle_alert_state = 9;
            }
        } else if (encounter_gate == 1) {
            if (distance < (f32)((SpawnRecord *)HOST(((SpawnController *)HOST(actor->controller_1C8))->record_10))->radius_24 &&
                (pad_record_table[0]->pressed & 0x100) != 0 && field_puzzle_miss_timer == 0 &&
                actor->phase_1EC == 0) {
                if (field_puzzle_alert_state != 0) {
                    if (field_puzzle_alert_state == 8) {
                        actor->state_202 = 1;
                        ((s32 (*)(s32, s32, s32))sound_effect_play)(0, 1, 0x22);
                        actor->phase_1EC = 1;
                        field_puzzle_alert_state = 9;
                    }
                } else {
                    field_puzzle_miss_timer = 1;
                    ((s32 (*)(s32, s32, s32))sound_effect_play)(0, 1, 3);
                }
            }
        }
        if (field_puzzle_miss_timer > 0) {
            if (field_puzzle_miss_timer++ > 0x1E) {
                field_puzzle_miss_timer = 0;
            }
        }
        break;

    case 1:
        angle_pitch_and_yaw_of_vector(&angles, &(*(Cage *)&camera_view).extent);
        s_field_puzzle_marker_task_facing.x =
            3.75f * (*(Cage *)&camera_view).extent.x +
            (fn_80262840(0.00009587378f * (f32)angles.y) *
                 (-1.6f * fn_80262840(0.00009587378f * (f32)angles.x)) +
             (*(Cage *)&camera_view).centre.x);
        s_field_puzzle_marker_task_facing.y =
            3.75f * (*(Cage *)&camera_view).extent.y +
            (-1.6f * fn_802622D8(0.00009587378f * (f32)angles.x) +
             (*(Cage *)&camera_view).centre.y);
        s_field_puzzle_marker_task_facing.z =
            3.75f * (*(Cage *)&camera_view).extent.z +
            (fn_802622D8(0.00009587378f * (f32)angles.y) *
                 (-1.6f * fn_80262840(0.00009587378f * (f32)angles.x)) +
             (*(Cage *)&camera_view).centre.z);

        actor->position_38.x = s_field_puzzle_marker_task_facing.x;
        actor->position_38.y = s_field_puzzle_marker_task_facing.y;
        actor->position_38.z = s_field_puzzle_marker_task_facing.z;
        actor->rotation_44.x = -angles.x;
        actor->rotation_44.y = angles.y - 0x8000;
        actor->rotation_44.z = angles.z;

        s_field_puzzle_marker_task_step.x = (s_slots[actor->slot_232].x - (*(Cage *)&camera_view).centre.x) / 10.0f;
        s_field_puzzle_marker_task_step.y = (2.5f + s_slots[actor->slot_232].y - (*(Cage *)&camera_view).centre.y) / 10.0f;
        s_field_puzzle_marker_task_step.z = (s_slots[actor->slot_232].z - (*(Cage *)&camera_view).centre.z) / 10.0f;

        actor->ticks_206 = 0;
        actor->pose_170 = 0;
        actor->state_202 = 2;
        actor->stage_204 = 0;
        actor->scale_50[0] = 1.0f;
        actor->scale_50[1] = 1.0f;
        actor->scale_50[2] = 1.0f;
        /* fall through */

    case 2:
        actor->position_38.x = actor->position_38.x + s_field_puzzle_marker_task_step.x;
        actor->position_38.y = actor->position_38.y + s_field_puzzle_marker_task_step.y;
        actor->position_38.z = actor->position_38.z + s_field_puzzle_marker_task_step.z;
        draw_fixed_colour_line(&s_field_puzzle_marker_task_facing, &actor->position_38);
        ticks = actor->ticks_206;
        actor->ticks_206 = ticks + 1;
        if (ticks > 9) {
            actor->state_202 = 3;
            actor->ticks_206 = 0;
        }
        actor->elapsed_18C = 0.0f;
        route_object_draw_with_textures(actor);
        break;

    case 3:
        if (actor->stage_204 == 0 && actor != 0 && actor->pose_170 != 0xE &&
            actor != 0) {
            actor->pose_170 = 0xE;
            actor_record_motion_restart(actor, actor->pose_170);
        }
        if (actor->elapsed_18C >=
            (f32)((TimerRecord *)HOST(actor->timer_E8))->limit_04 - 1.0f) {
            ((s32 (*)(s32, s32, s32))sound_effect_play)(0, 1, 0x25);
            actor->elapsed_18C = 0.0f;
        }
        for (i = 0; i < 3; i++) {
            if (actor->stage_204 == 0) {
                actor->scale_50[i] += 0.5f;
                if (actor->scale_50[i] > 3.5f) {
                    actor->scale_50[i] = 3.5f;
                    actor->stage_204 = 1;
                    field_puzzle_marker_grown = 1;
                }
            } else {
                actor->scale_50[i] = actor->scale_50[i] - 0.5f;
                if (actor->scale_50[i] < 1.0f) {
                    actor->scale_50[i] = 1.0f;
                    actor->stage_204 = 2;
                    actor->state_202 = 4;
                }
            }
        }
        draw_fixed_colour_line(&s_field_puzzle_marker_task_facing, &actor->position_38);
        route_object_draw_with_textures(actor);
        break;

    case 4:
        actor->position_38.x =
            actor->position_38.x - 2.0 * s_field_puzzle_marker_task_step.x;
        actor->position_38.y =
            actor->position_38.y - 2.0 * s_field_puzzle_marker_task_step.y;
        actor->position_38.z =
            actor->position_38.z - 2.0 * s_field_puzzle_marker_task_step.z;
        draw_fixed_colour_line(&s_field_puzzle_marker_task_facing, &actor->position_38);
        ticks = actor->ticks_206;
        actor->ticks_206 = ticks + 1;
        if (ticks >= 4) {
            actor->state_202 = 0;
            actor->ticks_206 = 0;
            actor->phase_1EC = 2;
        }
        actor->elapsed_18C = 0.0f;
        route_object_draw_with_textures(actor);
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801EA974: fixed-colour line --- */

/*
 * Departure from the decomp: retail stores the colour's bytes FF, 80, FF, FF and line_mesh_draw reads them
 * as the u32 word 0xFF80FFFF (alpha first), so the packet holds that word; as bytes on
 * a little-endian host it read 0xFFFF80FF. The packet's count is one but line_mesh_draw
 * draws its two vertices with two colours, so retail's second vertex takes the
 * uninitialised word after the colour in its double-aligned stack slot; the port gives
 * it the same colour.
 * Port rule: preserve retail ABI and data assumptions (endianness); "Packed
 * color conversion and equality contracts"; "Retail bugs the port must handle" (see
 * the development notes).
 */

/*
 * draw_fixed_colour_line: draws a line between two points in the fixed colour 0xFF80FFFF.
 *
 * Game: a light-cyan line (what draws it in the game is not recorded).
 * In: two positions.
 * Out: nothing.
 * Side effects: draws a two-vertex packet through line_mesh_draw mode 0x40, both vertices in
 *   0xFF80FFFF (retail's second vertex read an uninitialised stack word; see header).
 * Confirmed: read from code; found by the caller sweep of the line emitter line_mesh_draw in the
 *   fourth round of the colour hunt; the development notes.
 */
void draw_fixed_colour_line(const Vec3f *first, const Vec3f *second) {
    Vec3f positions[2];
    DrawFixedColourLinePacket packet;
    u32 colors[2];
    double extra;

    packet.positions = positions;
    packet.colors = colors;
    packet.extra = &extra;
    packet.count = 1;

    positions[0].x = first->x;
    positions[0].y = first->y;
    positions[0].z = first->z;
    positions[1].x = second->x;
    positions[1].y = second->y;
    positions[1].z = second->z;

    colors[0] = 0xFF80FFFF;
    colors[1] = colors[0]; /* skies: retail's is uninitialised stack */
    line_mesh_draw(&packet, 2, 0x40);
}

/* --- 0x801EAA08: move a puzzle part with its two swings and fade --- */




#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * field_puzzle_part_bob_and_fade: move a puzzle part with its two swings and fade.
 *
 * Game: updates position and rotation, advances two oscillations and the vertical fade, and
 *   reports by distance from the reference; within the threshold, or in global mode 2, runs the
 *   final update.
 * In: the part's task.
 * Out: none.
 * Side effects: writes the part.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void field_puzzle_part_bob_and_fade(RouteTask *task) {
    s32 rotation[3];
    Vec3f direction;
    Vec3f position;
    RouteObject *route = task->route_24;
    f32 distance;

    direction.x = (*(RouteObject * *)&player_actor)->field_38;
    direction.y = (*(RouteObject * *)&player_actor)->field_3c;
    direction.z = (*(RouteObject * *)&player_actor)->field_40;
    position.x = route->field_24c.x;
    position.y = route->field_24c.y;
    position.z = route->field_24c.z;
    distance = geometry_points_distance(&direction, &position);
    angle_pitch_and_yaw_of_vector(rotation, &camera_view[1]);

    route->field_38 = camera_view[0].x;
    route->field_3c = camera_view[0].y - route->field_b8;
    route->field_40 = camera_view[0].z;
    route->field_44 =
        -(rotation[0] + (s32)(182.04444885253906f * (f32)route->field_168));
    route->field_48 = rotation[1] - 0x8000;

    if (field_puzzle_mode != 2) {
        if ((pad_record_table[0]->pressed & 0x100) != 0 &&
            field_puzzle_alert_state == 8 && route->field_202 != 1 &&
            route->field_1ec == 0 &&
            distance < (f32)((RouteRecord *)skies_host_address(((RouteController *)skies_host_address(route->controller_1c8))->record_10))->threshold_24) {
            route->field_202 = 1;
            route->field_206 = 0x48;
            route->field_1ec = 1;
            route->field_1fe = 0;
        }
    } else if (field_puzzle_a_presses == 2 && route->field_202 != 1 &&
               route->field_1ec == 0) {
        route->field_202 = 1;
        route->field_206 = 0x48;
        route->field_1ec = 1;
        route->field_1fe = 0;
    }

    if (route->field_202 == 1) {
        f32 offset;

        offset = (f32)(fn_80262840(3.14 *
                                   (double)route->field_206 /
                                   180.0) *
                       0.5);
        route->field_38 += -(camera_view[1].x * offset);
        route->field_3c += -(camera_view[1].y * offset);
        route->field_40 += -(camera_view[1].z * offset);
        route->field_206 += 0x12;
        if (route->field_206 >= 0xb4) {
            route->field_202 = 0;
            route->field_206 = 0x48;
            route->field_38 = camera_view[0].x;
            route->field_3c = camera_view[0].y;
            route->field_40 = camera_view[0].z;
            route->field_1ec = 1;
        }
    }

    if (route->field_1ec == 1) {
        if (route->field_1fe++ > route->field_20a + 0x10) {
            route->field_1fe = 0;
            route->field_1ec = 2;
        }
    }

    if (route->field_1ec == 2) {
        f32 offset;

        offset = (f32)(fn_80262840(3.14 *
                                   (double)route->field_206 /
                                   180.0) *
                       0.5);
        route->field_38 += -(camera_view[1].x * offset);
        route->field_3c += -(camera_view[1].y * offset);
        route->field_40 += -(camera_view[1].z * offset);
        route->field_206 += 0x12;
        if (route->field_206 >= 0xb4) {
            route->field_202 = 0;
            route->field_206 = 0x48;
            route->field_38 = camera_view[0].x;
            route->field_3c = camera_view[0].y;
            route->field_40 = camera_view[0].z;
            route->field_1ec = 3;
        }
        field_puzzle_alert_state = 9;
    }

    if (route->field_1ec > 2) {
        route->field_b8 += 0.2f;
        if (route->field_b8 >= 2.0f) {
            route->field_b8 = 2.0f;
        }
    } else if (route->field_b8 != 0.0f) {
        route->field_b8 -= 0.2f;
        if (route->field_b8 <= 0.0f) {
            route->field_b8 = 0.0f;
            route->field_168 = 1;
        }
    }

    if (distance < (f32)((RouteRecord *)skies_host_address(((RouteController *)skies_host_address(route->controller_1c8))->record_10))->threshold_24) {
        void *resource;

        actor_publish_collision_transform(route);
        collision_list_update_world(((void *)skies_host_address(route->publisher_1bc)));
        resource = collision_list_find_touching(0x2800, ((void *)skies_host_address(route->publisher_1bc)));
        if (resource != 0) {
            field_puzzle_part_touching = 1;
        } else {
            field_puzzle_part_touching = 0;
        }
    } else {
        field_puzzle_part_touching = 0;
    }

    if (distance < (f32)((RouteRecord *)skies_host_address(((RouteController *)skies_host_address(route->controller_1c8))->record_10))->threshold_24 ||
        field_puzzle_mode == 2) {
        if (route != 0) {
            route_object_draw_with_textures(route);
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801EAF00: route object's message transition --- */

/*
 * Departure from the decomp: the
 * field message queue field_message_queue keeps its retail 0x10-byte records of four u32
 * words, so the 0x0C-byte message block is posted as its guest address (guest.h)
 * instead of a host pointer truncated to u32, and the block keeps its retail layout
 * with its text at +0x08 as a guest address (the retail address of puzzle_transition_text), as
 * message_window_take_posted reads it; a host pointer there would overrun the 0x0C-byte allocation.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * State 3 (unless field_puzzle_mode is 2) starts the cue (sound_effect_play), allocates the
 * block, stores state 0 and the text, sets the script busy flag and posts it as a
 * kind-5 message, then moves to state 4. State 4 waits until the block reaches state
 * 2, removes the kind-5 records (field_record_remove_by_kind), runs inventory_add_item(360), clears the
 * busy flag and marks the object ready; with field_puzzle_mode at 2 it marks it ready at
 * once.
 */

void route_object_message_transition(RouteObjectMessageTransitionObject *object)
{
    switch (object->state_01EC) {
    case 3:
        if (field_puzzle_mode != 2) {
            sound_effect_play(4, 1, 11);
            field_puzzle_message_block = arena_allocate_counted_list0(1, 12);
            field_puzzle_message_block->field_00 = 0;
            field_puzzle_message_block->field_08 = GUEST(skies_language_string(puzzle_transition_text)); /* skies: language */
            field_script_state.paused = 1;
            field_message_post(5, 0, 0, GUEST(field_puzzle_message_block));
        }
        object->state_01EC = 4;
        break;
    case 4:
        if (field_puzzle_mode != 2) {
            if (field_puzzle_message_block->field_00 != 2) {
                break;
            }
            field_record_remove_by_kind(5);
            inventory_add_item(360);
            object->state_01EC = 5;
            field_script_state.paused = 0;
            object->field_0208 = 1;
        } else {
            object->state_01EC = 5;
            object->field_0208 = 1;
        }
        break;
    default:
        break;
    }
}

/* --- 0x801EB01C: field puzzle pointer task --- */

#define FIELD_PUZZLE_POINTER_TASK_RECORD(route) ((FieldPuzzlePointerTaskRouteRecord *)HOST(((SpawnController *)HOST((route)->controller_1c8))->record_10))

#define FIELD_PUZZLE_POINTER_TASK_STATICS (*(FieldPuzzlePointerTaskStatics *)((u8 *)field_puzzle_descriptors - sizeof(FieldPuzzlePointerTaskStatics)))

#define s_field_puzzle_pointer_task_tint FIELD_PUZZLE_POINTER_TASK_STATICS.tint_00

#define s_descriptors field_puzzle_descriptors

#define s_positions field_puzzle_positions

/*
 * Departure from the decomp: the task header is the host SkiesTask (task.h): after the parent pointer
 * (host +0x08) the decomp's `pad[0xC]` put the flags at host +0x1C; here they are at
 * their retail +0x18, and slot 0 stays at host +0x28.
 * The actor (the task's 0x270-byte payload) keeps its retail layout, so its field
 * record slot (+0x1C8) holds a guest address (guest.h), as does the record's
 * parameter list (+0x10); both are read through HOST(). The unit's statics are the
 * retail .bss objects (the tint in field_puzzle_statics, which field_puzzle_controller_task resets; the
 * descriptors field_puzzle_descriptors that field_puzzle_lead_motion_machine fills; the positions field_puzzle_positions)
 * instead of private copies; the matching-only accessor is dropped.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Ends with its parent (flag 0x40). Fades the tint once solved within the record's
 * near range (word 8), sets the actor's colour and visibility, follows the player
 * (field_puzzle_lead_motion_machine), draws it (actor_model_draw) at its slot, matches the gauge within range
 * (field_puzzle_cursor_steer) and sets its height and pose by range before field_puzzle_target_path_step.
 */

/*
 * The retail unit's .bss statics are shared objects (decision 0008): the 0x3C-byte
 * block field_puzzle_statics (tint, previous and current camera position, then the two
 * Vec3s field_puzzle_marker_task keeps at +0x24/+0x30), the 30 descriptors field_puzzle_descriptors, the 30
 * positions field_puzzle_positions and the 30 slots field_puzzle_slots, which field_puzzle_lead_motion_machine, field_puzzle_part_face_and_pulse
 * and field_puzzle_cursor_steer reach by name. Per-file statics would give each file a copy of its
 * own. field_puzzle_statics has no label of its own in the link: it ends where field_puzzle_descriptors
 * begins in the retail image.
 */

void field_puzzle_pointer_task(FieldPuzzlePointerTaskCallbackTask *task)
{
    FieldPuzzlePointerTaskRouteState *route;
    Vec3f global_position;
    Vec3f route_position;
    f32 distance;
    s32 reached;

    if ((task->source_08->flags_18 & 0x40) != 0) {
        task->flags_18 |= 0x40;
        return;
    }

    route = task->route_24;
    global_position.x = player_actor->position.x;
    global_position.y = player_actor->position.y;
    global_position.z = player_actor->position.z;
    route_position.x = route->target_24c.x;
    route_position.y = route->target_24c.y;
    route_position.z = route->target_24c.z;
    distance = geometry_points_distance(&global_position, &route_position);

    if (field_puzzle_marker_grown == 1) {
        if (distance < (f32)FIELD_PUZZLE_POINTER_TASK_RECORD(route)->count_24 ||
            field_puzzle_mode == 2) {
            s32 i;
            for (i = 0; i < 3; i++) {
                s_field_puzzle_pointer_task_tint[i] -= 0.1f;
                if (s_field_puzzle_pointer_task_tint[i] < 0.0f) {
                    s_field_puzzle_pointer_task_tint[i] = 0.0f;
                }
            }
        }
    }

    route->position_050.x = s_field_puzzle_pointer_task_tint[0];
    route->position_050.y = s_field_puzzle_pointer_task_tint[1];
    route->position_050.z = s_field_puzzle_pointer_task_tint[2];
    route->enabled_184 = encounter_gate == 0;
    if (field_puzzle_search_held == 0) {
        route->enabled_184 = 1;
    }
    if (field_puzzle_mode != 0) {
        route->enabled_184 = 0;
    }

    field_puzzle_lead_motion_machine(route);
    actor_model_draw(route, &s_positions[route->index_232], s_descriptors[route->index_232].field_04);

    if (distance < (f32)FIELD_PUZZLE_POINTER_TASK_RECORD(route)->count_24) {
        field_puzzle_alert_state = field_puzzle_cursor_steer(route, distance);
    }
    if (field_puzzle_miss_timer != 0) {
        field_puzzle_alert_state = 0;
    }

    reached = 0;
    if (distance > (f32)FIELD_PUZZLE_POINTER_TASK_RECORD(route)->count_24) {
        reached = 1;
        if (route != 0) {
            f32 value;

            value = 0.0f;
            if (route_parameter_count_at_least(route, 0xF) != 0) {
                f32 raw = (f32)FIELD_PUZZLE_POINTER_TASK_RECORD(route)->value_30;

                value = raw *= 0.03f;
            }
            route->value_164 = value;
            route->state_172 = 0xB;
        }
    } else {
        if (route != 0) {
            f32 value;

            value = 0.0f;
            if (route_parameter_count_at_least(route, 0xF) != 0) {
                f32 raw = (f32)FIELD_PUZZLE_POINTER_TASK_RECORD(route)->value_30;

                value = raw *= 0.06f;
            }
            route->value_164 = value;
            route->state_172 = 0xC;
        }
    }
    field_puzzle_target_path_step(route, reached);
}

/* --- 0x801EB330: steer the view toward the current puzzle point --- */

static inline f32 motion_step(void) {
    return 16384.0f *
           (5.0f * ((f32)field_puzzle_steer_speed / 10.0f) / 128.0f) /
           128.0f;
}

/*
 * field_puzzle_cursor_steer: steer the view toward the current puzzle point.
 *
 * Game: projects the point to the screen and, by the alert state (field_puzzle_alert_state), moves the view
 *   toward putting it at (320, 270); reports whether the point is in the central rectangle and
 *   within 35 degrees of the view.
 * In: the part.
 * Out: the state, or the test result.
 * Side effects: moves the camera; writes globals.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 field_puzzle_cursor_steer(RouteState *route, f32 distance) {
    Vec2 screen;
    Vec2 movement;
    s32 publish_value;
    CameraView *vectors;
    Vec2 *move;

    vectors = &(*(CameraView *)&camera_view);

    render_matrix_push_copy(0);
    render_matrix_project_to_screen(0, &field_puzzle_slots[route->route_index], &screen);
    render_matrix_pop_several(1);

    if (field_puzzle_mode == 2 && field_puzzle_a_presses == 1) {
        field_puzzle_alert_state = 8;
    }

    publish_value = field_puzzle_alert_state != 0 ? -1 : 0;
    if (field_puzzle_marker_grown == 1) {
        publish_value = 0;
    }

    movement.x = movement.y = 0.0f;
    /* Retail reloads screen.y after each step store: the steps go through a
     * pointer view (standing allowance). */
    move = &movement;

    switch (field_puzzle_alert_state) {
    case 0:
        route->phase = 0;
        break;
    case 9:
        publish_value = -1;
        break;
    case 7:
        route->phase++;
        if (route->phase < 2) {
            if (screen.x <= 320.0f && screen.y <= 270.0f) {
                field_puzzle_alert_state = 3;
            }
            if (screen.x <= 320.0f && screen.y > 270.0f) {
                field_puzzle_alert_state = 4;
            }
            if (screen.x > 320.0f && screen.y <= 270.0f) {
                field_puzzle_alert_state = 5;
            }
            if (screen.x > 320.0f && screen.y > 270.0f) {
                field_puzzle_alert_state = 6;
            }
            field_puzzle_steer_speed -= 100;
        } else {
            field_puzzle_alert_state = 8;
        }
        break;
    case 1:
        field_puzzle_steer_speed = 300;
        field_puzzle_alert_state = 2;
    case 2:
        if (screen.x <= 320.0f && screen.y <= 270.0f) {
            field_puzzle_alert_state = 3;
        }
        if (screen.x <= 320.0f && screen.y > 270.0f) {
            field_puzzle_alert_state = 4;
        }
        if (screen.x > 320.0f && screen.y <= 270.0f) {
            field_puzzle_alert_state = 5;
        }
        if (screen.x > 320.0f && screen.y > 270.0f) {
            field_puzzle_alert_state = 6;
        }
        break;
    case 3: {
        s32 horizontal_done;
        s32 vertical_done;

        vertical_done = 0;
        horizontal_done = 0;
        if (screen.x < 320.0f) {
            move->y = motion_step();
        } else {
            horizontal_done = 1;
        }
        if (screen.y < 270.0f) {
            move->x = motion_step();
        }
        if (!(screen.y < 270.0f)) {
            vertical_done = 1;
        }
        if (horizontal_done == 1 && vertical_done == 1) {
            field_puzzle_alert_state = 7;
        }
        break;
    }
    case 4: {
        s32 horizontal_done;
        s32 vertical_done;

        vertical_done = 0;
        horizontal_done = 0;
        if (screen.x < 320.0f) {
            move->y = motion_step();
        } else {
            horizontal_done = 1;
        }
        if (screen.y >= 270.0f) {
            move->x = -motion_step();
        }
        if (!(screen.y >= 270.0f)) {
            vertical_done = 1;
        }
        if (horizontal_done == 1 && vertical_done == 1) {
            field_puzzle_alert_state = 7;
        }
        break;
    }
    case 5: {
        s32 horizontal_done;
        s32 vertical_done;

        vertical_done = 0;
        horizontal_done = 0;
        if (screen.x >= 320.0f) {
            move->y = -motion_step();
        } else {
            horizontal_done = 1;
        }
        if (screen.y < 270.0f) {
            move->x = motion_step();
        }
        if (!(screen.y < 270.0f)) {
            vertical_done = 1;
        }
        if (horizontal_done == 1 && vertical_done == 1) {
            field_puzzle_alert_state = 7;
        }
        break;
    }
    case 6: {
        s32 horizontal_done;
        s32 vertical_done;

        vertical_done = 0;
        horizontal_done = 0;
        if (screen.x >= 320.0f) {
            move->y = -motion_step();
        } else {
            horizontal_done = 1;
        }
        if (screen.y >= 270.0f) {
            move->x = -motion_step();
        }
        if (!(screen.y >= 270.0f)) {
            vertical_done = 1;
        }
        if (horizontal_done == 1 && vertical_done == 1) {
            field_puzzle_alert_state = 7;
        }
        break;
    }
    case 8:
        break;
    }

    ((void (*)(Vec2 *, void *))camera_free_look_publish)(&movement, (void *)(__INTPTR_TYPE__)publish_value);
    if (field_puzzle_alert_state != 0) {
        return field_puzzle_alert_state;
    }
    if (field_puzzle_part_touching != 0) {
        return 0;
    }
    if (distance > (f32)((FieldPuzzleCursorSteerRouteRecord *)skies_host_address(((FieldPuzzleCursorSteerRouteController *)skies_host_address(route->controller))->record))->distance_limit) {
        return 0;
    }
    if (encounter_gate == 0 && field_puzzle_mode != 2) {
        return 0;
    }
    if (!(screen.x > 267.0f) || !(screen.x < 383.0f) ||
        !(screen.y > 218.0f) || !(screen.y < 322.0f)) {
        return 0;
    }
    return directions_within_35_degrees(vectors, route);
}

/* --- 0x801EBA94: step the shared target round its seven-point path --- */

/*
 * field_puzzle_target_path_step: step the shared target round its seven-point path.
 *
 * Game: copies the shared target to the object, then moves the target a step toward the next of
 *   seven cube-corner points; each leg takes 30 frames times one more than the given steps.
 * In: the object, steps.
 * Out: none.
 * Side effects: writes the object and cube_path_point.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void field_puzzle_target_path_step(FieldPuzzleTargetPathStepObject *object, s32 steps)
{
    f32 points[7][3] = {
        {1.0f, -1.0f, -1.0f}, {1.0f, 0.0f, -1.0f}, {1.0f, 1.0f, -1.0f},
        {-1.0f, 1.0f, -1.0f}, {-1.0f, -1.0f, 1.0f}, {-1.0f, -1.0f, 0.0f},
        {-1.0f, 0.0f, 0.0f},
    };
    s32 next[7] = {1, 2, 3, 4, 5, 6, 0};
    f32 delta[3];
    s32 i;

    object->x_020 = cube_path_point[0];
    object->y_024 = cube_path_point[1];
    object->z_028 = cube_path_point[2];

    for (i = 0; i < 3; i++) {
        delta[i] = (points[next[object->point_22E]][i] - points[object->point_22E][i]) /
                   (f32)(steps * 30 + 30);
        cube_path_point[i] += delta[i];
        if (points[next[object->point_22E]][i] >= 0.0) {
            if (cube_path_point[i] >= points[next[object->point_22E]][i]) {
                cube_path_point[i] = points[next[object->point_22E]][i];
            }
        } else {
            if (cube_path_point[i] <= points[next[object->point_22E]][i]) {
                cube_path_point[i] = points[next[object->point_22E]][i];
            }
        }
    }

    object->frame_22C++;
    if (object->frame_22C > steps * 30 + 29) {
        object->frame_22C = 0;
        object->point_22E++;
        if (object->point_22E > 6) {
            object->point_22E = 0;
        }
    }
}

/* --- 0x801EBC5C: motion states of the puzzle's lead object --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

static inline void set_animation(FieldPuzzleLeadMotionMachineRoute *route, int animation_wide)
{ u16 animation = (u16)animation_wide; /* skies: narrowed on entry, as on PowerPC */
    if (route != 0 && animation != route->animation) {
        if (route != 0) {
            route->animation = animation;
            ((void (*)(FieldPuzzleLeadMotionMachineRoute *, int))actor_record_motion_restart)(route, route->animation);
        }
    }
}

static inline void sync_animation(FieldPuzzleLeadMotionMachineRoute *route)
{
    u16 animation;

    animation = route->requested_animation;
    if (route != 0) {
        if (animation != route->animation && route != 0) {
            route->animation = animation;
            ((void (*)(FieldPuzzleLeadMotionMachineRoute *, int))actor_record_motion_restart)(route, route->animation);
        }
    }
}

static inline void service_route_inner(FieldPuzzleLeadMotionMachineRoute *route)
{
    if (route != 0) {
        route_object_draw_with_textures(route);
    }
}

static inline void service_route(FieldPuzzleLeadMotionMachineRoute *route)
{
    if (route != 0) {
        service_route_inner(route);
    }
}

static inline void decrement_timers(FieldPuzzleLeadMotionMachineRoute *route)
{
    s16 value;

    value = route->short_timer;
    if (value > 0) {
        value--;
    }
    route->short_timer = value;

    value = route->long_timer;
    if (value > 0) {
        value--;
    }
    route->long_timer = value;
}

static inline void decrement_short_timer(FieldPuzzleLeadMotionMachineRoute *route)
{
    s16 value;

    value = route->short_timer;
    if (value > 0) {
        value--;
    }
    route->short_timer = value;
}

static inline s32 integrate_position(FieldPuzzleLeadMotionMachineRoute *route)
{
    s32 result;

    result = 0;
    if (route != 0) {
        route->position.x += route->velocity.x;
        route->position.y += route->velocity.y;
        route->position.z += route->velocity.z;
        actor_publish_collision_transform(route);
        result = 1;
    }
    return result;
}

static inline void setup_target_velocity(FieldPuzzleLeadMotionMachineRoute *route)
{
    FieldPuzzleLeadMotionMachineVec3u *target;
    u32 target_rotation;

    target_rotation = route->target_rotation;
    if (route != 0) {
        target = &lead_motion_rotation;
        target->y = target_rotation;
        if (route != 0 && target != 0) {
            menu_rotate_length_vector(target, &route->velocity, route->motion_scale);
            route->velocity.y = 0.0f;
        }
    }
    sync_animation(route);
}

static inline void begin_turn(FieldPuzzleLeadMotionMachineRoute *route, u32 target_rotation)
{
    s32 turn;

    if (route != 0) {
        turn = 0;
        route->angular_velocity.x = turn;
        route->angular_velocity.y = turn;
        route->angular_velocity.z = turn;
        route->velocity.x = 0.0f;
        route->velocity.y = 0.0f;
        route->velocity.z = 0.0f;
        route->rotation.y = (s16)route->rotation.y;
        route->saved_rotation.x = route->rotation.x;
        route->saved_rotation.y = route->rotation.y;
        route->saved_rotation.z = route->rotation.z;
        route->saved_rotation.y = (s16)target_rotation;
        if (route != 0) {
            s32 difference = (s16)(route->saved_rotation.y - route->rotation.y);

            if (difference < 0) {
                turn = -0x888;
            } else if ((s16)difference > 0) {
                turn = 0x888;
            }
        }
        route->angular_velocity.y = turn;
    }
}

static inline void turn_toward(FieldPuzzleLeadMotionMachineRoute *route, u32 target_rotation)
{
    if (route != 0) {
        begin_turn(route, target_rotation);
        sync_animation(route);
    }
}

static inline void damp_turn(FieldPuzzleLeadMotionMachineRoute *route)
{
    s32 speed;
    s32 reduced;

    if (route != 0) {
        speed = route->angular_velocity.y;
        if (speed != 0) {
            reduced = (s32)(-(0.016666668f * (f32)speed - (f32)speed));
            if (reduced == 0) {
                reduced = speed;
            }
            route->angular_velocity.y = reduced;
        }
    }
}

static inline void stop_for_counter(FieldPuzzleLeadMotionMachineRoute *route, int next_state_wide)
{ s16 next_state = (s16)next_state_wide; /* skies: narrowed on entry, as on PowerPC */
    f32 zero;

    if (route != 0) {
        sync_animation(route);
        if (route != 0) {
            zero = 0.0f;
            route->velocity.x = zero;
            route->velocity.y = zero;
            route->velocity.z = zero;
            route->short_counter = 15;
        }
    }
    route->state = next_state;
}

static inline void service_counter_short(FieldPuzzleLeadMotionMachineRoute *route)
{
    s32 counter;

    decrement_short_timer(route);
    if (route != 0) {
        service_route(route);
        counter = route->short_counter;
        if (counter > 0) {
            counter--;
        }
        counter = (s16)counter;
        route->short_counter = counter;
        if (counter <= 0) {
            route->active = 0;
        }
    }
}

static inline void service_wait_both(FieldPuzzleLeadMotionMachineRoute *route,
                              s32 (*update)(FieldPuzzleLeadMotionMachineRoute *, s32),
                              int stop_state_wide)
{ s16 stop_state = (s16)stop_state_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 timer;

    timer = route->long_timer;
    if ((s16)timer > 0) {
        timer--;
    }
    route->long_timer = timer;
    decrement_short_timer(route);
    route_object_draw_with_textures(route);
    if (route->active != 0) {
        route->state = update(route, 1);
        if (route->state != stop_state) {
            route->short_timer = 90;
        }
        if (route->long_timer <= 0) {
            route->long_timer = 300;
        }
    }
}

static inline void service_wait_short(FieldPuzzleLeadMotionMachineRoute *route,
                               s32 (*update)(FieldPuzzleLeadMotionMachineRoute *, s32),
                               int stop_state_wide)
{ s16 stop_state = (s16)stop_state_wide; /* skies: narrowed on entry, as on PowerPC */
    decrement_short_timer(route);
    route_object_draw_with_textures(route);
    if (route->active != 0) {
        route->state = update(route, 1);
        if (route->state != stop_state) {
            route->short_timer = 90;
        }
    }
}

/*
 * field_puzzle_lead_motion_machine: motion states of the puzzle's lead object.
 *
 * Game: a 23-state machine: move toward a yaw, stop, turn, chase, approach, play a requested
 *   motion, and hold while an alert is up; the planners below choose the next state. Every frame
 *   bobs the height and records pose history for the followers.
 * In: the lead object.
 * Out: none.
 * Side effects: writes the object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void field_puzzle_lead_motion_machine(FieldPuzzleLeadMotionMachineRoute *route)
{
    s16 state;
    s32 ready;
    s32 timer;
    u32 raw_animation;
    u16 selected_animation;

    state = route->state;
    if ((state != 21 && field_puzzle_alert_state != 0) ||
        route->interrupt_flag == 1) {
        route->saved_state = state;
        route->state = 21;
        route->saved_animation = route->animation;
        set_animation(route, 13);
    }

    if (field_puzzle_mode != 2 || (field_puzzle_mode == 2 && field_puzzle_alert_state != 0)) {
        if (route != 0) {
            switch (route->state) {
        case 0:
        case 1:
            route->resume_state = 22;
            ready = 0;
            if (route != 0 && controller_table_nonempty(route) != 0 &&
                route_parameter_count_at_least(route, 15) != 0) {
                ready = 1;
            }
            if (ready == 0) {
                route->state = 22;
                break;
            }
            route->saved_position.x = route->position.x;
            route->saved_position.y = route->position.y;
            route->saved_position.z = route->position.z;
            route->short_timer = 90;
            route->long_timer = 300;
            route->target_rotation = route->rotation.y;
            route->state = 2;
            /* fall through */
        case 2:
            setup_target_velocity(route);
            route->state = 3;
            /* fall through */
        case 3:
            decrement_timers(route);
            route->state = field_puzzle_lead_plan_wander(route,
                                       integrate_position(route) == 0);
            if (route->short_timer <= 0) {
                route->short_timer = 90;
            }
            if (route->long_timer <= 0) {
                route->long_timer = 300;
            }
            route_object_draw_with_textures(route);
            break;

        case 4:
            stop_for_counter(route, 5);
            /* fall through */
        case 5:
            timer = route->long_timer;
            if ((s16)timer > 0) {
                timer--;
            }
            route->long_timer = timer;
            service_counter_short(route);
            route->state = 6;
            break;
        case 6:
            service_wait_both(route, field_puzzle_lead_plan_wander, 4);
            break;

        case 7:
                turn_toward(route, route->target_rotation);
                route->state = 8;
                /* fall through */
        case 8:
            ready = 1;
            if (route != 0) {
                s16 difference;
                s32 speed;

                if (route != 0) {
                    ready = 0;
                    route->rotation.y += route->angular_velocity.y;
                    speed = route->angular_velocity.y;
                    difference =
                        (s16)(route->saved_rotation.y - route->rotation.y);
                    if ((speed > 0 && difference <= 0) ||
                        (speed <= 0 && difference >= 0)) {
                        route->rotation.x = route->saved_rotation.x;
                        route->rotation.y = route->saved_rotation.y;
                        route->rotation.z = route->saved_rotation.z;
                        ready = 1;
                    }
                }
                actor_publish_collision_transform(route);
                damp_turn(route);
                service_route(route);
                if (ready != 0) {
                    route->completion = 1.0f;
                }
            }
            if (ready != 0) {
                route->state = route->resume_state;
            }
            break;

        case 9:
            setup_target_velocity(route);
            route->state = 10;
            /* fall through */
        case 10:
            decrement_short_timer(route);
            ready = integrate_position(route);
            route->state = field_puzzle_lead_plan_chase(route, ready == 0);
            if (ready != 0 && route->state != 10 && route->state != 13) {
                route->saved_position.x = route->position.x;
                route->saved_position.y = route->position.y;
                route->saved_position.z = route->position.z;
            }
            if (route->short_timer <= 0) {
                route->short_timer = 90;
            }
            route_object_draw_with_textures(route);
            break;

        case 11:
            stop_for_counter(route, 12);
            /* fall through */
        case 12:
            service_counter_short(route);
            route->state = 13;
            break;
        case 13:
            service_wait_short(route, field_puzzle_lead_plan_chase, 11);
            break;

        case 14:
            setup_target_velocity(route);
            route->state = 15;
            /* fall through */
        case 15:
            decrement_short_timer(route);
            ready = integrate_position(route);
            route->state = field_puzzle_lead_plan_approach(route, ready == 0);
            if (ready != 0 && route->state != 15 && route->state != 18) {
                route->saved_position.x = route->position.x;
                route->saved_position.y = route->position.y;
                route->saved_position.z = route->position.z;
            }
            if (route->short_timer <= 0) {
                route->short_timer = 90;
            }
            route_object_draw_with_textures(route);
            break;

        case 16:
            stop_for_counter(route, 17);
            /* fall through */
        case 17:
            service_counter_short(route);
            route->state = 18;
            break;
        case 18:
            service_wait_short(route, field_puzzle_lead_plan_approach, 16);
            break;

        case 19:
            raw_animation = route->requested_animation_byte;
            selected_animation = (u16)raw_animation;
            if (route != 0 && selected_animation != route->animation &&
                route != 0) {
                route->animation = raw_animation;
                ((void (*)(FieldPuzzleLeadMotionMachineRoute *, int))actor_record_motion_restart)(route, route->animation);
            }
            route->state = 20;
            /* fall through */
        case 20:
            route_object_draw_with_textures(route);
            if (route->active != 0) {
                route->state = field_puzzle_lead_plan_wander_fixed(route, 1);
            }
            break;

        case 21:
            route_object_draw_with_textures(route);
            if (field_puzzle_alert_state != 0) {
                return;
            }
            route->field_18C = 0.0f;
            route->state = route->saved_state;
            set_animation(route, route->saved_animation);
            return;

        case 22:
        default:
            break;
            }
        }
    } else {
        set_animation(route, 12);
        route_object_draw_with_textures(route);
    }

    route->position.y =
        (f32)(0.1 *
                  fn_80262840((f32)(3.14 *
                                     (double)route->bob_angle /
                                     180.0)) +
              route->position.y);
    route->bob_angle += 6;
    field_puzzle_slots[route->history_index].x = route->position.x;
    field_puzzle_slots[route->history_index].y = route->position.y;
    field_puzzle_slots[route->history_index].z = route->position.z;
    ((FieldPuzzleLeadMotionMachineVec3u *)&field_puzzle_descriptors)[route->history_index].x = route->rotation.x;
    ((FieldPuzzleLeadMotionMachineVec3u *)&field_puzzle_descriptors)[route->history_index].y = route->rotation.y;
    ((FieldPuzzleLeadMotionMachineVec3u *)&field_puzzle_descriptors)[route->history_index].z = route->rotation.z;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801EC854: field puzzle proximity sounds --- */

#define FIELD_PUZZLE_PROXIMITY_SOUNDS_RECORD(state) ((FieldPuzzleProximitySoundsRecord *)HOST(((SpawnController *)HOST((state)->config_1C8))->record_10))

#define HANDLE(value) ((void *)(__UINTPTR_TYPE__)(value))

/*
 * Departure from the decomp: the actor
 * (a 0x270-byte payload) keeps its retail layout, so its field record slot (+0x1C8)
 * holds a guest address (guest.h), as does the record's parameter list (+0x10); both
 * are read through HOST(). Its sound slots (+0x23C, +0x240) hold the handles
 * sound_effect_play returns (id + 0x100, not addresses), so they are u32: the decomp's
 * `void *` would make them 8 bytes and move +0x240. sound_request_stop_by_id takes the handle as
 * the u32 it defines; sound_handle_set_volume takes it zero-extended in its `void *`.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Inside the record's near range (word 8) stops sound A and starts sound B (cue
 * 0x24) at full volume; outside it stops B, starts A (cue 0x23) and sets its volume
 * by distance between the near and far (word 9) ranges, in steps of ten.
 */

void field_puzzle_proximity_sounds(FieldPuzzleProximitySoundsState *state, s32 distance)
{
    if ((f32)distance < (f32)FIELD_PUZZLE_PROXIMITY_SOUNDS_RECORD(state)->near_24) {
        if (state->sound_a_21E != 0) {
            sound_request_stop_by_id(state->sound_a_23C);
            state->sound_a_21E = 0;
        }
        if (state->sound_b_21F == 0) {
            state->sound_b_240 = (u32)(__UINTPTR_TYPE__)sound_effect_play(0, 1, 0x24);
            state->sound_b_21F = 1;
            sound_handle_set_volume(HANDLE(state->sound_b_240), 127);
        }
    } else {
        s16 volume;

        if (state->sound_b_21F != 0) {
            sound_request_stop_by_id(state->sound_b_240);
            state->sound_b_21F = 0;
        }
        if (state->sound_a_21E == 0) {
            state->sound_a_23C = (u32)(__UINTPTR_TYPE__)sound_effect_play(0, 1, 0x23);
            state->sound_a_21E = 1;
        }
        volume = (s32)((100.0f - ((f32)distance - (f32)FIELD_PUZZLE_PROXIMITY_SOUNDS_RECORD(state)->near_24) *
                                     (100.0f / ((f32)FIELD_PUZZLE_PROXIMITY_SOUNDS_RECORD(state)->far_28 - (f32)FIELD_PUZZLE_PROXIMITY_SOUNDS_RECORD(state)->near_24))) /
                       10.0f) *
                 10;
        sound_handle_set_volume(HANDLE(state->sound_a_23C), (s8)(s32)(1.27 * volume));
    }
}

/* --- 0x801ECA2C: choose the lead object's next state while wandering --- */

static inline void field_puzzle_lead_plan_wander_set_route(FieldActor *object, int index_wide) { u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (object == 0) {
        return;
    }
    object->animation = index;
    actor_record_motion_restart(object, object->animation);
}

static inline void field_puzzle_lead_plan_wander_change_route(FieldActor *object, int index_wide) { u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (object == 0) {
        return;
    }
    if (index != object->animation) {
        field_puzzle_lead_plan_wander_set_route(object, index);
    }
}

static inline void field_puzzle_lead_plan_wander_restart(FieldActor *object, int index_wide) { u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (object == 0) {
        return;
    }
    object->velocity.x = 0.0f;
    object->velocity.y = 0.0f;
    object->velocity.z = 0.0f;
    object->target.x = object->position.x;
    object->target.y = object->position.y;
    object->target.z = object->position.z;
    field_puzzle_lead_plan_wander_change_route(object, index);
}

static inline void field_puzzle_lead_plan_wander_look(FieldActor *object, FieldPuzzleLeadPlanWanderInner *inner,
                                    AngleVec *output) {
    if (object != 0 && inner != 0 && output != 0) {
        record_rotation_between_points(&object->position, &inner->position_44, output);
    }
}

static inline u8 field_puzzle_lead_plan_wander_octant(FieldActor *object, s32 target) {
    AngleVec rotation;
    s8 sector;
    s32 octant;
    u8 result;

    result = 0;
    if (object != 0) {
        actor_record_rotation_angles(object, &rotation);
        sector = ((target - rotation.y + 0x1000) / 0x2000) % 8;
        octant = sector;
        if (octant < 0) {
            octant += 8;
        }
        result = octant;
    }
    return result;
}

static inline u8 field_puzzle_lead_plan_wander_octant_toward(FieldActor *object, FieldPuzzleLeadPlanWanderInner *inner) {
    AngleVec look;
    u8 result;

    result = 0;
    if (object != 0) {
        field_puzzle_lead_plan_wander_look(object, inner, &look);
        result = field_puzzle_lead_plan_wander_octant(object, look.y);
    }
    return result;
}

static inline s32 field_puzzle_lead_plan_wander_yaw(FieldActor *object, int octant_wide) { u8 octant = (u8)octant_wide; /* skies: narrowed on entry, as on PowerPC */
    AngleVec rotation;
    s32 result;

    result = 0;
    if (object != 0) {
        actor_record_rotation_angles(object, &rotation);
        result = rotation.y + (octant << 13);
        result %= 0x10000;
    }
    return result;
}

static inline u16 field_puzzle_lead_plan_wander_turn(FieldActor *object, s32 result, int mode_wide) { u8 mode = (u8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    struct TurnState {
        u16 state;
        u8 octant;
    } turn;

    turn.state = 0x16;
    if (object != 0) {
        turn.octant = result;
        if (turn.octant == 8) {
            turn.state = mode + 2;
        } else if (object->angle_20C != field_puzzle_lead_plan_wander_yaw(object, turn.octant)) {
            object->angle_20C = field_puzzle_lead_plan_wander_yaw(object, turn.octant);
            object->play_21D = mode;
            turn.state = 7;
        } else {
            turn.state = mode;
        }
    }
    return turn.state;
}

static inline u8 field_puzzle_lead_plan_wander_pick(FieldActor *object) {
    u8 index;

    index = 0;
    if (3.0517578e-5f * (f32)game_rand() < 0.5f) {
        index = object->alpha_21C;
    }
    return index;
}

static inline s32 field_puzzle_lead_plan_wander_should_chase(FieldActor *object) {
    struct RouteLimitQuery {
        s32 ready;
        s32 chase;
    } query;

    query.chase = 1;
    if (object != 0) {
        query.chase = 0;
        query.ready = 0;
        if (route_parameter_count_at_least(object, 0xF) != 0) {
            if ((f32)((FieldPuzzleLeadPlanWanderProfile *)skies_host_address(((FieldPuzzleLeadPlanWanderInner *)skies_host_address(object->input))->profile_10))->range_2C != 0.0f) {
                query.ready = 1;
            }
        }
        if (query.ready != 0) {
            if (points_distance(&object->position, &((FieldPuzzleLeadPlanWanderInner *)skies_host_address(object->input))->position_44) >=
                (f32)((FieldPuzzleLeadPlanWanderProfile *)skies_host_address(((FieldPuzzleLeadPlanWanderInner *)skies_host_address(object->input))->profile_10))->range_2C) {
                query.chase = 1;
            }
        }
    }
    return query.chase;
}

static inline s32 field_puzzle_lead_plan_wander_chase_target(FieldActor *object) {
    s32 result;

    result = 8;
    if (object != 0 && object->input != 0) {
        result = actor_pick_direction_near(object, field_puzzle_lead_plan_wander_octant_toward(object, ((FieldPuzzleLeadPlanWanderInner *)skies_host_address(object->input))), 1);
    }
    return result;
}

static inline s32 field_puzzle_lead_plan_wander_wander_target(FieldActor *object) {
    /* No prototype is in scope for this call: the octant is promoted to int
       (zero-extended after the object argument), unlike the call in the caller. */
    /* skies: unprototyped actor_pick_direction_adjacent() dropped */
    s32 result;

    result = 8;
    if (object != 0 && object->input != 0) {
        result = actor_pick_direction_adjacent(object, field_puzzle_lead_plan_wander_octant_toward(object, ((FieldPuzzleLeadPlanWanderInner *)skies_host_address(object->input))));
    }
    return result;
}

/*
 * field_puzzle_lead_plan_wander: choose the lead object's next state while wandering.
 *
 * Game: restarts its motion on a timer by chance (6), chases the home when out of range (9),
 *   sometimes turns toward home (14), or picks a new open direction (2); a turn that changes the
 *   yaw returns 7.
 * In: the lead object, a force flag.
 * Out: the state (0x16 for null).
 * Side effects: writes the object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
u16 field_puzzle_lead_plan_wander(FieldActor *object, s32 force) {
    f32 distance;
    u8 index;
    s32 chase;
    u16 state;

    state = 0x16;
    if (object != 0) {
        distance = points_distance(&object->position, &object->target);
        if (object->delay <= 0) {
            index = field_puzzle_lead_plan_wander_pick(object);
            if (index != 0) {
                field_puzzle_lead_plan_wander_restart(object, index);
                return 6;
            }
        }
        if (distance >= (f32)((FieldPuzzleLeadPlanWanderProfile *)skies_host_address(((FieldPuzzleLeadPlanWanderInner *)skies_host_address(object->input))->profile_10))->range_2C) {
            chase = field_puzzle_lead_plan_wander_should_chase(object);
            if (chase != 0) {
                state = field_puzzle_lead_plan_wander_turn(object, field_puzzle_lead_plan_wander_chase_target(object), 9);
                return state;
            }
        }
        if (object->timer_1FE <= 0) {
            if (3.0517578e-5f * (f32)game_rand() < 0.5f) {
                object->timer_1FE = 300;
                state = field_puzzle_lead_plan_wander_turn(object, field_puzzle_lead_plan_wander_wander_target(object), 0xE);
                return state;
            }
        }
        if (force != 0 || distance >= 16.0f) {
            state = field_puzzle_lead_plan_wander_turn(object, actor_pick_direction_adjacent(object, field_puzzle_lead_plan_wander_octant(object, object->angle_20C)), 2);
        } else {
            state = object->phase;
        }
    }
    return state;
}

/* --- 0x801ED074: the wander planner with a fixed range --- */

static inline void field_puzzle_lead_plan_wander_fixed_set_route(FieldActor *object, int index_wide) { u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (object == 0) {
        return;
    }
    object->animation = index;
    actor_record_motion_restart(object, object->animation);
}

static inline void field_puzzle_lead_plan_wander_fixed_change_route(FieldActor *object, int index_wide) { u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (object == 0) {
        return;
    }
    if (index != object->animation) {
        field_puzzle_lead_plan_wander_fixed_set_route(object, index);
    }
}

static inline void field_puzzle_lead_plan_wander_fixed_restart(FieldActor *object, int index_wide) { u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (object == 0) {
        return;
    }
    object->velocity.x = 0.0f;
    object->velocity.y = 0.0f;
    object->velocity.z = 0.0f;
    object->target.x = object->position.x;
    object->target.y = object->position.y;
    object->target.z = object->position.z;
    field_puzzle_lead_plan_wander_fixed_change_route(object, index);
}

static inline void field_puzzle_lead_plan_wander_fixed_look(FieldActor *object, FieldPuzzleLeadPlanWanderInner *inner,
                                    AngleVec *output) {
    if (object != 0 && inner != 0 && output != 0) {
        record_rotation_between_points(&object->position, &inner->position_44, output);
    }
}

static inline u8 field_puzzle_lead_plan_wander_fixed_octant(FieldActor *object, s32 target) {
    AngleVec rotation;
    s8 sector;
    s32 octant;
    u8 result;

    result = 0;
    if (object != 0) {
        actor_record_rotation_angles(object, &rotation);
        sector = ((target - rotation.y + 0x1000) / 0x2000) % 8;
        octant = sector;
        if (octant < 0) {
            octant += 8;
        }
        result = octant;
    }
    return result;
}

static inline u8 field_puzzle_lead_plan_wander_fixed_octant_toward(FieldActor *object, FieldPuzzleLeadPlanWanderInner *inner) {
    AngleVec look;
    u8 result;

    result = 0;
    if (object != 0) {
        field_puzzle_lead_plan_wander_fixed_look(object, inner, &look);
        result = field_puzzle_lead_plan_wander_fixed_octant(object, look.y);
    }
    return result;
}

static inline s32 field_puzzle_lead_plan_wander_fixed_yaw(FieldActor *object, int octant_wide) { u8 octant = (u8)octant_wide; /* skies: narrowed on entry, as on PowerPC */
    AngleVec rotation;
    s32 result;

    result = 0;
    if (object != 0) {
        actor_record_rotation_angles(object, &rotation);
        result = rotation.y + (octant << 13);
        result %= 0x10000;
    }
    return result;
}

static inline u16 field_puzzle_lead_plan_wander_fixed_turn(FieldActor *object, s32 result, int mode_wide) { u8 mode = (u8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    struct TurnState {
        u16 state;
        u8 octant;
    } turn;

    turn.state = 0x16;
    if (object != 0) {
        turn.octant = result;
        if (turn.octant == 8) {
            turn.state = mode + 2;
        } else if (object->angle_20C != field_puzzle_lead_plan_wander_fixed_yaw(object, turn.octant)) {
            object->angle_20C = field_puzzle_lead_plan_wander_fixed_yaw(object, turn.octant);
            object->play_21D = mode;
            turn.state = 7;
        } else {
            turn.state = mode;
        }
    }
    return turn.state;
}

static inline u8 field_puzzle_lead_plan_wander_fixed_pick(FieldActor *object) {
    u8 index;

    index = 0;
    if (3.0517578e-5f * (f32)game_rand() < 0.5f) {
        index = object->alpha_21C;
    }
    return index;
}

static inline s32 field_puzzle_lead_plan_wander_fixed_should_chase(FieldActor *object) {
    struct RouteLimitQuery {
        s32 ready;
        s32 chase;
    } query;

    query.chase = 1;
    if (object != 0) {
        query.chase = 0;
        query.ready = 0;
        if (route_parameter_count_at_least(object, 0xF) != 0) {
            if ((f32)((FieldPuzzleLeadPlanWanderProfile *)skies_host_address(((FieldPuzzleLeadPlanWanderInner *)skies_host_address(object->input))->profile_10))->range_2C != 0.0f) {
                query.ready = 1;
            }
        }
        if (query.ready != 0) {
            if (points_distance(&object->position, &((FieldPuzzleLeadPlanWanderInner *)skies_host_address(object->input))->position_44) >=
                (f32)((FieldPuzzleLeadPlanWanderProfile *)skies_host_address(((FieldPuzzleLeadPlanWanderInner *)skies_host_address(object->input))->profile_10))->range_2C) {
                query.chase = 1;
            }
        }
    }
    return query.chase;
}

static inline s32 field_puzzle_lead_plan_wander_fixed_chase_target(FieldActor *object) {
    s32 result;

    result = 8;
    if (object != 0 && object->input != 0) {
        result = actor_pick_direction_near(object, field_puzzle_lead_plan_wander_fixed_octant_toward(object, ((FieldPuzzleLeadPlanWanderInner *)skies_host_address(object->input))), 1);
    }
    return result;
}

static inline s32 field_puzzle_lead_plan_wander_fixed_wander_target(FieldActor *object) {
    /* No prototype is in scope for this call: the octant is promoted to int
       (zero-extended after the object argument), unlike the call in the caller. */
    /* skies: unprototyped actor_pick_direction_adjacent() dropped */
    s32 result;

    result = 8;
    if (object != 0 && object->input != 0) {
        result = actor_pick_direction_adjacent(object, field_puzzle_lead_plan_wander_fixed_octant_toward(object, ((FieldPuzzleLeadPlanWanderInner *)skies_host_address(object->input))));
    }
    return result;
}

/*
 * field_puzzle_lead_plan_wander_fixed: the wander planner with a fixed range.
 *
 * Game: as field_puzzle_lead_plan_wander with a constant distance in place of the range from the parameters.
 * In: the lead object, a force flag.
 * Out: the state.
 * Side effects: writes the object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
u16 field_puzzle_lead_plan_wander_fixed(FieldActor *object, s32 force) {
    f32 distance;
    u8 index;
    s32 chase;
    u16 state;

    state = 0x16;
    if (object != 0) {
        distance = points_distance(&object->position, &object->target);
        if (object->delay <= 0) {
            index = field_puzzle_lead_plan_wander_fixed_pick(object);
            if (index != 0) {
                field_puzzle_lead_plan_wander_fixed_restart(object, index);
                return 6;
            }
        }
        if (distance >= 4.0f) {
            chase = field_puzzle_lead_plan_wander_fixed_should_chase(object);
            if (chase != 0) {
                state = field_puzzle_lead_plan_wander_fixed_turn(object, field_puzzle_lead_plan_wander_fixed_chase_target(object), 9);
                return state;
            }
        }
        if (object->timer_1FE <= 0) {
            if (3.0517578e-5f * (f32)game_rand() < 0.5f) {
                object->timer_1FE = 300;
                state = field_puzzle_lead_plan_wander_fixed_turn(object, field_puzzle_lead_plan_wander_fixed_wander_target(object), 0xE);
                return state;
            }
        }
        if (force != 0 || distance >= 4.0f) {
            state = field_puzzle_lead_plan_wander_fixed_turn(object, actor_pick_direction_adjacent(object, field_puzzle_lead_plan_wander_fixed_octant(object, object->angle_20C)), 2);
        } else {
            state = object->phase;
        }
    }
    return state;
}

/* --- 0x801ED69C: choose the lead object's next state while approaching home --- */

static inline void set_action(FieldPuzzleLeadPlanApproachObject *object, int action_wide)
{ u16 action = (u16)action_wide; /* skies: narrowed on entry, as on PowerPC */
    if (object) {
        object->field_170 = action;
        actor_record_motion_restart(object, object->field_170);
    }
}

static inline void change_action(FieldPuzzleLeadPlanApproachObject *object, int action_wide)
{ u16 action = (u16)action_wide; /* skies: narrowed on entry, as on PowerPC */
    if (object && action != object->field_170) {
        set_action(object, action);
    }
}

static inline void stop_for_action(FieldPuzzleLeadPlanApproachObject *object, int action_wide)
{ u8 action = (u8)action_wide; /* skies: narrowed on entry, as on PowerPC */
    if (object) {
        object->position_5C.x = 0.0f;
        object->position_5C.y = 0.0f;
        object->position_5C.z = 0.0f;
        object->position_104.x = object->position_38.x;
        object->position_104.y = object->position_38.y;
        object->position_104.z = object->position_38.z;
        change_action(object, action);
    }
}

static inline s32 beyond_route_limit(FieldPuzzleLeadPlanApproachObject *object)
{
    struct RouteLimitQuery {
        s32 ready;
        s32 chase;
    } query;

    query.chase = 1;
    if (object != 0) {
        query.chase = 0;
        query.ready = 0;
        if (route_parameter_count_at_least(object, 15) != 0) {
            if (0.0f != (f32)((CountRecord *)skies_host_address(((FieldPuzzleLeadPlanApproachController *)skies_host_address(object->controller_1C8))->record_10))->count_2C) {
                query.ready = 1;
            }
        }
        if (query.ready != 0) {
            if (points_distance(&object->position_38, &((FieldPuzzleLeadPlanApproachController *)skies_host_address(object->controller_1C8))->position_44) >=
                (f32)((CountRecord *)skies_host_address(((FieldPuzzleLeadPlanApproachController *)skies_host_address(object->controller_1C8))->record_10))->count_2C) {
                query.chase = 1;
            }
        }
    }
    return query.chase;
}

static inline u8 pick_action(FieldPuzzleLeadPlanApproachObject *object)
{
    u8 action;

    action = 0;
    if (3.0517578e-5f * (f32)game_rand() < 0.5f) {
        action = object->field_21C;
    }
    return action;
}

static inline void look_toward(FieldPuzzleLeadPlanApproachObject *object, FieldPuzzleLeadPlanApproachController *controller,
                               AngleVec *output)
{
    if (object != 0 && controller != 0 && output != 0) {
        record_rotation_between_points(&object->position_38, &controller->position_44, output);
    }
}

static inline u8 relative_sector(FieldPuzzleLeadPlanApproachObject *object, s32 heading)
{
    AngleVec current;
    s8 sector;
    s32 octant;
    u8 result;

    result = 0;
    if (object != 0) {
        actor_record_rotation_angles(object, &current);
        sector = ((heading - current.y + 0x1000) / 0x2000) % 8;
        octant = sector;
        if (octant < 0) {
            octant += 8;
        }
        result = octant;
    }
    return result;
}

static inline void face_controller(FieldPuzzleLeadPlanApproachObject *object, AngleVec *output)
{
    if (object != 0 && object->controller_1C8 != 0 && output != 0) {
        record_rotation_between_points(&object->position_38, &((FieldPuzzleLeadPlanApproachController *)skies_host_address(object->controller_1C8))->position_44, output);
    }
}

static inline u8 target_sector(FieldPuzzleLeadPlanApproachObject *object, FieldPuzzleLeadPlanApproachController *controller)
{
    AngleVec look;
    u8 result;

    result = 0;
    if (object != 0) {
        look_toward(object, controller, &look);
        result = relative_sector(object, look.y);
    }
    return result;
}

static inline s32 sector_heading(FieldPuzzleLeadPlanApproachObject *object, int sector_wide)
{ u8 sector = (u8)sector_wide; /* skies: narrowed on entry, as on PowerPC */
    AngleVec current;
    s32 result;

    result = 0;
    if (object != 0) {
        actor_record_rotation_angles(object, &current);
        result = current.y + (sector << 13);
        result %= 0x10000;
    }
    return result;
}

static inline u16 turn(FieldPuzzleLeadPlanApproachObject *object, s32 result, int mode_wide)
{ u8 mode = (u8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    struct TurnState {
        u16 state;
        u8 sector;
    } turn;

    turn.state = 0x16;
    if (object != 0) {
        turn.sector = result;
        if (turn.sector == 8) {
            turn.state = mode + 2;
        } else if (object->field_20C != sector_heading(object, turn.sector)) {
            object->field_20C = sector_heading(object, turn.sector);
            object->state_21D = mode;
            turn.state = 7;
        } else {
            turn.state = mode;
        }
    }
    return turn.state;
}

static inline s32 chase_target(FieldPuzzleLeadPlanApproachObject *object)
{
    s32 result;

    result = 8;
    if (object != 0 && object->controller_1C8 != 0) {
        result = actor_pick_direction_near(object, target_sector(object, ((FieldPuzzleLeadPlanApproachController *)skies_host_address(object->controller_1C8))), 1);
    }
    return result;
}

/*
 * field_puzzle_lead_plan_approach: choose the lead object's next state while approaching home.
 *
 * Game: snaps to home when close (7 with mode 0x13), restarts by chance (0x12), chases when out of
 *   range (9 or 11), or faces home (14).
 * In: the lead object, a force flag.
 * Out: the state.
 * Side effects: writes the object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
u16 field_puzzle_lead_plan_approach(FieldPuzzleLeadPlanApproachObject *object, s32 force)
{
    AngleVec direction;
    f32 distance;
    u8 action;
    u16 result = 0x16;
    if (!object) {
        goto done;
    }
    distance = points_distance(&object->position_38, &object->position_104);
    if (points_within_xz_distance(&object->position_38, &((FieldPuzzleLeadPlanApproachController *)skies_host_address(object->controller_1C8))->position_44,
                   object->field_164 * 0.5f)) {
        object->position_38.x = ((FieldPuzzleLeadPlanApproachController *)skies_host_address(object->controller_1C8))->position_44.x;
        object->position_38.y = ((FieldPuzzleLeadPlanApproachController *)skies_host_address(object->controller_1C8))->position_44.y;
        object->position_38.z = ((FieldPuzzleLeadPlanApproachController *)skies_host_address(object->controller_1C8))->position_44.z;
        actor_record_rotation_angles(object, &direction);
        object->field_20C = direction.y;
        object->state_21D = 0x13;
        result = 7;
        goto done;
    }
    if (object->field_1FC <= 0) {
        action = pick_action(object);
        if (action) {
            stop_for_action(object, action);
            result = 0x12;
            goto done;
        }
    }
    if (distance >= 4.0f && beyond_route_limit(object)) {
        result = turn(object, chase_target(object), 9);
        goto done;
    }
    if (force || distance >= 16.0f) {
        puzzle_lead_approach_step[2] = object->field_164;
        face_controller(object, &direction);
        object->field_20C = direction.y;
        object->state_21D = 14;
        result = 7;
        goto done;
    }
    result = object->field_168;
done:
    return result;
}

/* --- 0x801EDAC0: choose the lead object's next state while chasing --- */

static inline void field_puzzle_lead_plan_chase_set_route(FieldPuzzleLeadPlanChaseObject *object, int index_wide) { u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (object == 0) {
        return;
    }
    object->route_170 = index;
    actor_record_motion_restart(object, object->route_170);
}

static inline void field_puzzle_lead_plan_chase_change_route(FieldPuzzleLeadPlanChaseObject *object, int index_wide) { u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (object == 0) {
        return;
    }
    if (index != object->route_170) {
        field_puzzle_lead_plan_chase_set_route(object, index);
    }
}

static inline void field_puzzle_lead_plan_chase_restart(FieldPuzzleLeadPlanChaseObject *object, int index_wide) { u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (object == 0) {
        return;
    }
    object->velocity_5C.x = 0.0f;
    object->velocity_5C.y = 0.0f;
    object->velocity_5C.z = 0.0f;
    object->target_104.x = object->position_38.x;
    object->target_104.y = object->position_38.y;
    object->target_104.z = object->position_38.z;
    field_puzzle_lead_plan_chase_change_route(object, index);
}

static inline void field_puzzle_lead_plan_chase_look(FieldPuzzleLeadPlanChaseObject *object, FieldPuzzleLeadPlanWanderInner *inner,
                                    AngleVec *output) {
    if (object != 0 && inner != 0 && output != 0) {
        record_rotation_between_points(&object->position_38, &inner->position_44, output);
    }
}

static inline u8 field_puzzle_lead_plan_chase_octant(FieldPuzzleLeadPlanChaseObject *object, s32 target) {
    AngleVec rotation;
    s8 sector;
    s32 octant;
    u8 result;

    result = 0;
    if (object != 0) {
        actor_record_rotation_angles(object, &rotation);
        sector = ((target - rotation.y + 0x1000) / 0x2000) % 8;
        octant = sector;
        if (octant < 0) {
            octant += 8;
        }
        result = octant;
    }
    return result;
}

static inline u8 field_puzzle_lead_plan_chase_octant_toward(FieldPuzzleLeadPlanChaseObject *object, FieldPuzzleLeadPlanWanderInner *inner) {
    AngleVec look;
    u8 result;

    result = 0;
    if (object != 0) {
        field_puzzle_lead_plan_chase_look(object, inner, &look);
        result = field_puzzle_lead_plan_chase_octant(object, look.y);
    }
    return result;
}

static inline s32 field_puzzle_lead_plan_chase_yaw(FieldPuzzleLeadPlanChaseObject *object, int octant_wide) { u8 octant = (u8)octant_wide; /* skies: narrowed on entry, as on PowerPC */
    AngleVec rotation;
    s32 result;

    result = 0;
    if (object != 0) {
        actor_record_rotation_angles(object, &rotation);
        result = rotation.y + (octant << 13);
        result %= 0x10000;
    }
    return result;
}

static inline u16 field_puzzle_lead_plan_chase_turn(FieldPuzzleLeadPlanChaseObject *object, s32 result, int mode_wide) { u8 mode = (u8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    struct TurnState {
        u16 state;
        u8 octant;
    } turn;

    turn.state = 0x16;
    if (object != 0) {
        turn.octant = result;
        if (turn.octant == 8) {
            turn.state = mode + 2;
        } else if (object->yaw_20C != field_puzzle_lead_plan_chase_yaw(object, turn.octant)) {
            object->yaw_20C = field_puzzle_lead_plan_chase_yaw(object, turn.octant);
            object->mode_21D = mode;
            turn.state = 7;
        } else {
            turn.state = mode;
        }
    }
    return turn.state;
}

static inline u8 field_puzzle_lead_plan_chase_pick(FieldPuzzleLeadPlanChaseObject *object) {
    u8 index;

    index = 0;
    if (3.0517578e-5f * (f32)game_rand() < 0.5f) {
        index = object->route_21C;
    }
    return index;
}

static inline s32 field_puzzle_lead_plan_chase_should_chase(FieldPuzzleLeadPlanChaseObject *object) {
    struct RouteLimitQuery {
        s32 ready;
        s32 chase;
    } query;

    query.chase = 1;
    if (object != 0) {
        query.chase = 0;
        query.ready = 0;
        if (route_parameter_count_at_least(object, 0xF) != 0) {
            if ((f32)((FieldPuzzleLeadPlanWanderProfile *)skies_host_address(((FieldPuzzleLeadPlanWanderInner *)skies_host_address(object->inner_1C8))->profile_10))->range_2C != 0.0f) {
                query.ready = 1;
            }
        }
        if (query.ready != 0) {
            if (points_distance(&object->position_38, &((FieldPuzzleLeadPlanWanderInner *)skies_host_address(object->inner_1C8))->position_44) >=
                (f32)((FieldPuzzleLeadPlanWanderProfile *)skies_host_address(((FieldPuzzleLeadPlanWanderInner *)skies_host_address(object->inner_1C8))->profile_10))->range_2C) {
                query.chase = 1;
            }
        }
    }
    return query.chase;
}

static inline s32 field_puzzle_lead_plan_chase_chase_target(FieldPuzzleLeadPlanChaseObject *object) {
    s32 result;

    result = 8;
    if (object != 0 && object->inner_1C8 != 0) {
        result = actor_pick_direction_near(object, field_puzzle_lead_plan_chase_octant_toward(object, ((FieldPuzzleLeadPlanWanderInner *)skies_host_address(object->inner_1C8))), 1);
    }
    return result;
}

/*
 * field_puzzle_lead_plan_chase: choose the lead object's next state while chasing.
 *
 * Game: restarts by chance (0xD), else when forced or far picks a direction toward home when out
 *   of range or relative to its stored yaw.
 * In: the lead object, a force flag.
 * Out: the state.
 * Side effects: writes the object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
u16 field_puzzle_lead_plan_chase(FieldPuzzleLeadPlanChaseObject *object, s32 force) {
    f32 distance;
    u8 index;
    s32 chase;
    u16 state;

    state = 0x16;
    if (object != 0) {
        distance = points_distance(&object->position_38, &object->target_104);
        if (object->timer_1FC <= 0) {
            index = field_puzzle_lead_plan_chase_pick(object);
            if (index != 0) {
                field_puzzle_lead_plan_chase_restart(object, index);
                return 0xD;
            }
        }
        if (force != 0 || distance >= 4.0f) {
            chase = field_puzzle_lead_plan_chase_should_chase(object);
            if (chase != 0) {
                state = field_puzzle_lead_plan_chase_turn(object, field_puzzle_lead_plan_chase_chase_target(object), 9);
            } else {
                state = field_puzzle_lead_plan_chase_turn(object, actor_pick_direction_adjacent(object, field_puzzle_lead_plan_chase_octant(object, object->yaw_20C)), 2);
            }
        } else {
            state = object->state_168;
        }
    }
    return state;
}

/* --- 0x801EDF24: pick a random direction next to one of eight and face it --- */

/* The u16 index width is register-evidenced only (a judgment call,
 * as the field_puzzle_lead_plan_wander helpers). */
static inline void actor_pick_direction_adjacent_collect(u8 *slots, u8 *candidates, int index_wide, s32 *count)
{ unsigned short index = (unsigned short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 *slot = slots;
    s32 i;
    u32 collected;

    *count = 8;
    if (3.0517578e-5f * (f32)game_rand() < 0.9f) {
        if (slots != 0 && candidates != 0) {
            i = 0;
            collected = 0;
            for (; i < 8; i++, slot++) {
                double difference = __fabs((f32)(*slot - index));
                u32 step = fn_8025A1A4((f32)difference) & 7;
                if (step > 4) {
                    step = 8 - step;
                }
                if (step <= 1) {
                    u32 n = collected;
                    collected = n + 1;
                    candidates[n] = *slot;
                }
            }
        }
        *count = collected & 0xFF;
    }
}

static inline s32 actor_pick_direction_adjacent_face(ActorPickDirectionAdjacentEntity *entity, int octant_wide)
{ u8 octant = (u8)octant_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 ok = 0;
    AngleVec angles;

    if (entity != 0 && entity->inner_1C8 != 0) {
        actor_record_rotation_angles(entity, &angles);
        angles.y += octant << 13;
        ok = 1;
    }
    return ok;
}

/*
 * actor_pick_direction_adjacent: pick a random direction next to one of eight and face it.
 *
 * Game: half the time picks at random among the directions within one step of the given one and
 *   turns the actor to it.
 * In: the actor, direction 0 to 7.
 * Out: the direction, or 8 for none.
 * Side effects: turns the actor; draws random numbers.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
u8 actor_pick_direction_adjacent(ActorPickDirectionAdjacentEntity *entity, int index_wide)
{ u8 index = (u8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 slots[8];
    u8 candidates[8];
    u8 picked;
    s32 count;
    u32 pick;
    u8 result = 8;

    if (entity != 0 && entity->inner_1C8 != 0 && index < 8) {
        slots[0] = 0;
        slots[1] = 1;
        slots[2] = 2;
        slots[3] = 3;
        slots[4] = 4;
        slots[5] = 5;
        slots[6] = 6;
        slots[7] = 7;
        actor_pick_direction_adjacent_collect(slots, candidates, index, &count);
        picked = 8;
        if (candidates != 0) {
            pick = fn_8025A1A4((f32)((u8)count + 1) * (3.0517578e-5f * (f32)game_rand()));
            if (pick < (u8)count) {
                picked = candidates[pick];
            } else {
                picked = 8;
            }
        }
        result = picked;
        if (picked != 8 && !actor_pick_direction_adjacent_face(entity, picked)) {
            result = 8;
        }
    }
    return result;
}

/* --- 0x801EE140: pick a random direction near one of eight and face it --- */

/* The u16 index width is register-evidenced only (a judgment call,
 * as the field_puzzle_lead_plan_wander helpers). */
static inline void actor_pick_direction_near_collect(u8 *slots, u8 *candidates, int index_wide, int tolerance_wide, s32 *count)
{ unsigned short index = (unsigned short)index_wide; u8 tolerance = (u8)tolerance_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 *slot = slots;
    s32 i;
    u32 collected;

    if (slots != 0 && candidates != 0) {
        i = 0;
        collected = 0;
        for (; i < 8; i++, slot++) {
            double difference = __fabs((f32)(*slot - index));
            u32 step = fn_8025A1A4((f32)difference) & 7;
            if (step > 4) {
                step = 8 - step;
            }
            if (step <= tolerance) {
                u32 n = collected;
                collected = n + 1;
                candidates[n] = *slot;
            }
        }
    }
    *count = collected & 0xFF;
}

static inline u8 actor_pick_direction_near_choose(int index_wide, int tolerance_wide)
{ u8 index = (u8)index_wide; u8 tolerance = (u8)tolerance_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 candidates[8];
    u8 slots[8];
    u32 pick;
    u8 picked;
    s32 count;

    slots[0] = 0;
    slots[1] = 1;
    slots[2] = 2;
    slots[3] = 3;
    slots[4] = 4;
    slots[5] = 5;
    slots[6] = 6;
    slots[7] = 7;
    actor_pick_direction_near_collect(slots, candidates, index, tolerance, &count);
    picked = 8;
    if (candidates != 0) {
        pick = fn_8025A1A4((f32)((u8)count + 1) * (3.0517578e-5f * (f32)game_rand()));
        if (pick < (u8)count) {
            picked = candidates[pick];
        } else {
            picked = 8;
        }
    }
    return picked;
}

static inline s32 actor_pick_direction_near_face(ActorPickDirectionAdjacentEntity *entity, int octant_wide)
{ u8 octant = (u8)octant_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 ok = 0;
    AngleVec angles;

    if (entity != 0 && entity->inner_1C8 != 0) {
        actor_record_rotation_angles(entity, &angles);
        angles.y += octant << 13;
        ok = 1;
    }
    return ok;
}

/*
 * actor_pick_direction_near: pick a random direction near one of eight and face it.
 *
 * Game: picks at random among the directions within a tolerance of the given one and turns the
 *   actor to it.
 * In: the actor, direction 0 to 7, tolerance.
 * Out: the direction, or 8 for none.
 * Side effects: turns the actor; draws random numbers.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
u8 actor_pick_direction_near(ActorPickDirectionAdjacentEntity *entity, int index_wide, int tolerance_wide)
{ u8 index = (u8)index_wide; u8 tolerance = (u8)tolerance_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 picked;
    u8 result = 8;

    if (entity != 0 && entity->inner_1C8 != 0 && index < 8) {
        picked = actor_pick_direction_near_choose(index, tolerance);
        result = picked;
        if (picked != 8 && !actor_pick_direction_near_face(entity, picked)) {
            result = 8;
        }
    }
    return result;
}
