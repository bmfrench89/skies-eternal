/*
 * field_camera: the field camera: its task, pad input, collision probes and the requests other code makes of it.
 */

#include "guest.h"
#include "render_state.h"
#include "ground_pool.h"
#include "main_mode.h"
#include "pad_record.h"
#include "vec3f.h"
#include "live_camera.h"
#include "collision_match_context.h"
#include "camera_marker_sphere_template.h"
#include "camera_capsule_template.h"
#include "encounter_transition_draw_context.h"
#include "field_camera_state.h"
#include "field_camera_gate.h"
#include "stream_file.h"

typedef signed short s16;
typedef signed int s32;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned char u8;
typedef float f32;
typedef double f64;
typedef signed char s8;

typedef struct Follower {
    Vec3f position;
    f32 radius_0C;
    f32 limit_10;
    Vec3f last_14;
} Follower;

typedef struct CollisionQuery {
    Vec3f position;
    f32 value;
    s16 status;
    u16 flags;
    u8 tail_14[4];
} CollisionQuery;

typedef struct CollisionObject {
    u8 pad_00[0x18];
    GuestPtr position_18;
} CollisionObject;

typedef struct CameraProbeMarchSegment {
    Vec3f start;
    Vec3f end;
} CameraProbeMarchSegment;

typedef struct CameraProbeMarchCollision {
    u32 words[9];
    u16 flags;
    u8 pad_26[2];
    u32 owner_28;
    s16 first_2C;
    s16 second_2E;
    s16 mode_30;
    u8 pad_32[2];
} CameraProbeMarchCollision;

typedef struct CameraProbeMarchContext {
    Vec3f origin_00;
    u8 pad_0C[0x14];
    u32 owner_20;
    Vec3f target_24;
} CameraProbeMarchContext;

typedef struct Ray {
    Vec3f point;
    Vec3f normal;
} Ray;

typedef struct CameraProbeSampleHeightsResult {
    f32 x;
    f32 y;
    f32 z;
    f32 lower;
    f32 upper;
    s16 lower_valid;
    s16 upper_valid;
    u16 lower_flags;
    u16 upper_flags;
    u8 pad_1C[8];
} CameraProbeSampleHeightsResult;

typedef struct Hit24 {
    Vec3f position;
    f32 lower;
    f32 upper;
    s16 lower_valid;
    s16 upper_valid;
    u16 lower_flags;
    u16 upper_flags;
    u8 pad_1C[8];
} Hit24;

typedef struct HitPair30 {
    Hit24 hit;
    Vec3f next_position;
} HitPair30;

typedef struct CollisionResource {
    u8 pad_00[0x18];
    GuestPtr position;
} CollisionResource;

typedef struct CameraProbeStepTowardObject {
    u8 pad_000[0xD0];
    f32 radius_D0;
    u8 pad_0D4[0x1C];
    Vec3f position_F0;
    u8 pad_0FC[8];
    s32 angle_104;
    u8 pad_108[0x20];
    GuestPtr resource_128;
    u8 pad_12C[0x9C];
    Hit24 hits_1C8[6];
} CameraProbeStepTowardObject;

typedef struct CollisionSample {
    Vec3f first;
    u8 pad_0C[0x18];
    Vec3f second;
    u8 pad_30[0x18];
} CollisionSample;

typedef struct CameraSteerAroundObjectsObject {
    u8 pad_00[0xF0];
    Vec3f position_f0;
    u8 pad_FC[0x2C];
    GuestPtr resource_128;
    u8 pad_12C[0x9C];
    CollisionSample samples_1C8[2];
} CameraSteerAroundObjectsObject;

typedef struct Segment {
    Vec3f first;
    Vec3f second;
} Segment;

typedef struct CollisionHit {
    Vec3f position;
    f32 field_0C;
    f32 field_10;
    s16 field_14;
    s16 valid_16;
    u16 flags_18;
    u16 flags_1A;
    u8 pad_1C[4];
    u32 collision_20;
} CollisionHit;

typedef struct CollisionPair {
    CollisionHit first;
    CollisionHit second;
} CollisionPair;

typedef struct CameraProbeResolvePairsCollisionObject {
    u8 pad_00[0xF0];
    Vec3f position_F0;
    u8 pad_FC[0xCC];
    CollisionPair pairs_1C8[3];
} CameraProbeResolvePairsCollisionObject;

typedef struct {
    u8 pad[0x18];
    GuestPtr position;
} Query;

typedef struct {
    u8 pad[0xF0];
    Vec3f position;
    u8 padfc[0x2C];
    GuestPtr query;
    u8 pad12c[0x9C];
    Vec3f probes[12];
} Camera;

typedef struct Collision {
    Vec3f position;
    float lower, upper;
    s16 lower_valid, upper_valid;
    u16 lower_flags, upper_flags;
    u8 rest[8];
} Collision;

typedef struct Owner {
    u8 pad[0xF0];
    Vec3f position;
    u8 gap[0xCC];
    Collision results[4];
} Owner;

typedef struct CameraFollowHeadingStepCamera {
    u8 pad_000[0x3C];
    s32 yaw_03C;
    u8 pad_040[0x0C];
    f32 anchor_x_04C;
    u8 pad_050[0x04];
    f32 anchor_z_054;
    u8 pad_058[0x0C];
    Vec3f focus_064;
    s32 pitch_070;
    s32 heading_074;
    u8 pad_078[0x5C];
    f32 limit_0D4;
    u8 pad_0D8[0x18];
    Vec3f view_0F0;
    u8 pad_0FC[0x10];
    s32 request_10C;
} CameraFollowHeadingStepCamera;

typedef struct CameraFollowTurnResolveObject {
    u8 pad_000[0x3C];
    s32 angle_3C;
    u8 pad_040[0x0C];
    Vec3f anchor_4C;
    u8 pad_058[0x0C];
    Vec3f origin_64;
    s32 pitch_70;
    s32 yaw_74;
    u8 pad_078[0x5C];
    f32 length_D4;
    u8 pad_0D8[0x18];
    Vec3f target_F0;
    u8 pad_0FC[0x10];
    s32 mode_10C;
} CameraFollowTurnResolveObject;

typedef struct CameraInputStepGroundQuery {
    Vec3f position;
    f32 value;
    s16 valid;
    u16 flags;
    u16 pool_selector_14;
    u16 resource_selector_16;
} CameraInputStepGroundQuery;

typedef struct CameraInputStepGroundObject {
    u8 pad_00[2];
    s16 flags_02;
    u8 pad_04[0x0C];
    f32 field_10;
    u8 pad_14[0x60];
    s32 transform_74;
    u8 pad_78[0x78];
    f32 position_x_f0;
    f32 position_y_f4;
    f32 position_z_f8;
    u8 pad_fc[4];
    s32 input_100;
    s32 output_104;
} CameraInputStepGroundObject;

typedef struct CameraProbeHeightValidObject {
    float field_00;
    float field_04;
    float field_08;
    float field_0C;
    float field_10;
    s16 field_14;
    s16 field_16;
    u16 field_18;
    u16 flags_1A;
} CameraProbeHeightValidObject;

typedef struct CameraFollowDispatchCameraTarget {
    u8 pad_00[0x14];
    s16 flags_14;
} CameraFollowDispatchCameraTarget;

typedef struct CameraFollowDispatchCamera {
    u8 pad_000[0x0C];
    Vec3f position_00C;
    u8 pad_018[0x1C];
    f32 height_034;
    u8 pad_038[0x04];
    s32 yaw_03C;
    u8 pad_040[0x24];
    Vec3f focus_064;
    u8 pad_070[0x3C];
    Vec3f eye_0AC;
    u8 pad_0B8[0x1C];
    f32 limit_0D4;
    u8 pad_0D8[0x18];
    Vec3f view_0F0;
    u8 pad_0FC[0x0C];
    GuestPtr target_108;
} CameraFollowDispatchCamera;

typedef struct CameraGazePointGazeObject {
    u8 pad_000[0x38];
    Vec3f position_038;
    s32 rotation_044[3];
    u8 pad_050[0x64];
    Vec3f offset_0B4;
    s32 offset_rotation_0C0[3];
    u8 pad_0CC[0xA0];
    s16 attached_16C;
    u8 pad_16E[0x0C];
    u16 id_17A;
    u8 pad_17C[0x5C];
    GuestPtr link_1D8;
} CameraGazePointGazeObject;

typedef struct CameraGazePointGazeLink {
    u8 pad_00[0x08];
    GuestPtr target_08;
} CameraGazePointGazeLink;

typedef struct CameraGazePointGazeResource {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 pad_19[0x0B];
    CameraGazePointGazeObject *object_24;
} CameraGazePointGazeResource;

typedef struct CameraGazePointCamera {
    u8 pad_00[0xE8];
    u32 gaze_id_E8;
    GuestPtr gaze_EC;
} CameraGazePointCamera;

typedef struct CameraActorPoseGazeObject {
    u8 pad_000[0x38];
    Vec3f position_038;
    s32 rotation_044[3];
    u8 pad_050[0x64];
    Vec3f offset_0B4;
    s32 offset_rotation_0C0[3];
    u8 pad_0CC[0xA0];
    s16 attached_16C;
    u8 pad_16E[0x6A];
    unsigned int link_1D8 /* guest address: struct CameraActorPoseGazeLink * */;
} CameraActorPoseGazeObject;

typedef struct CameraActorPoseGazeLink {
    u8 pad_00[0x08];
    unsigned int target_08 /* guest address: CameraActorPoseGazeObject * */;
} CameraActorPoseGazeLink;

typedef f32 Matrix4x4[4][4];

typedef struct CameraFreeLookStepCamera {
    u8 pad_00[0x40];
    s32 rotation_40[3];
    u8 pad_4C[0x24];
    s32 yaw_70;
    s32 pitch_74;
    u8 pad_78[0x1C];
    Vec3f position_94;
    Vec3f up_A0;
} CameraFreeLookStepCamera;

typedef struct CameraFreeLookStepRuntime {
    u8 pad_00[0x88];
    u32 flags_88;
} CameraFreeLookStepRuntime;

typedef struct CameraKind12SetupChild {
    u8 pad0[0x14];
    s16 flags;
} CameraKind12SetupChild;

typedef struct CameraKind12SetupFlags {
    u8 pad0[0x2];
    s16 flags;
} CameraKind12SetupFlags;

typedef struct CameraKind12SetupObject {
    u8 pad0[0x2];
    s16 flags;
    s16 state;
    s16 state2;
    u8 pad8[0x4];
    f32 base_x;
    f32 base_y;
    f32 base_z;
    u8 pad18[0xc];
    f32 position_x;
    f32 position_y;
    f32 position_z;
    f32 control_x;
    f32 control_y;
    f32 control_z;
    u8 pad3c[0x10];
    f32 output_x;
    f32 output_y;
    f32 output_z;
    u8 pad58[0x18];
    u32 zero0;
    u32 zero1;
    u32 zero2;
    u8 pad7c[0x18];
    f32 velocity_x;
    f32 velocity_y;
    f32 velocity_z;
    f32 scale_x;
    f32 scale_y;
    f32 scale_z;
    u8 padac[0x30];
    f32 tail;
    u32 length;
    s16 duration;
    u8 pade6[0x22];
    GuestPtr child;
} CameraKind12SetupObject;

typedef struct CameraLookModeEnterFlags {
    u8 pad_00[0x84];
    u32 flags_84;
} CameraLookModeEnterFlags;

typedef struct CameraLookModeEnterRoute {
    u8 pad_000[0x44];
    Vec3f rotation_44;
    u8 pad_050[0x188];
    unsigned int link_1D8 /* guest address: struct CameraLookModeEnterLink * */;
} CameraLookModeEnterRoute;

typedef struct CameraLookModeEnterLink {
    u8 pad_00[8];
    unsigned int target_08 /* guest address: CameraLookModeEnterRoute * */;
} CameraLookModeEnterLink;

typedef struct CameraFollowStepQuery {
    Vec3f position;
    f32 height;
    s16 valid;
    u16 flags;
    u16 pool_selector_14;
    u16 resource_selector_16;
} CameraFollowStepQuery;

typedef struct CameraFollowStepOwner {
    u8 pad_000[0x1B8];
    GuestPtr anchor_1B8;
} CameraFollowStepOwner;

typedef struct CameraFollowStepAnchor {
    u8 pad_00[0x24];
    u16 flags_24;
} CameraFollowStepAnchor;

typedef struct CameraFollowStepCamera {
    u8 pad_000[2];
    s16 flags_02;
    s16 field_04;
    s16 field_06;
    s16 mode_08;
    u8 pad_00A[2];
    Vec3f position_0C;
    Vec3f previous_18;
    Vec3f view_24;
    u8 pad_030[4];
    f32 height_34;
    u8 pad_038[4];
    s32 yaw_3C;
    u8 pad_040[0xC];
    Vec3f eye_4C;
    u8 pad_058[0xC];
    Vec3f focus_64;
    s32 rotation_70[3];
    f32 x_7C;
    f32 y_80;
    f32 z_84;
    u32 value_88;
    u32 value_8C;
    u32 value_90;
    u8 pad_094[0x18];
    Vec3f follow_AC;
    f32 follow_limit_B8;
    u8 pad_0BC[0x14];
    f32 limit_D0;
    f32 distance_D4;
    u8 pad_0D8[4];
    f32 speed_DC;
    u32 value_E0;
    s16 value_E4;
    u8 pad_0E6[0xA];
    Vec3f base_F0;
    f32 lift_FC;
    s32 angle_100;
    s32 angle_104;
    GuestPtr target_108;
    s32 handle_10C;
} CameraFollowStepCamera;

_Static_assert(__builtin_offsetof(CameraFollowStepCamera, limit_D0) == 0xD0, "the camera state keeps its retail offsets");
_Static_assert(__builtin_offsetof(CameraFollowStepCamera, angle_104) == 0x104, "the camera state keeps its retail offsets");

typedef struct MotionInput {
    u8 pad_00[2];
    s16 flags_02;
    u8 pad_04[0x56];
    u16 angle_5a;
    f32 limit_5c;
} MotionInput;

typedef struct MotionState {
    u8 pad_00[2];
    s16 flags_02;
    s16 mode_04;
    s16 subtype_06;
    s16 state_08;
    u8 pad_0A[2];
    Vec3f base_0C;
    Vec3f position_18;
    Vec3f offset_24;
    Vec3f velocity_30;
    u8 pad_3C[4];
    s32 rotation_40[3];
    Vec3f current_4C;
    Vec3f offset_58;
    Vec3f output_64;
    s32 rotation_70[3];
    u8 pad_7C[0x30];
    Vec3f position_ac;
    f32 field_b8;
    f32 field_bc;
    u8 pad_c4[0x0C];
    f32 distance_cc;
    f32 limit_d0;
    f32 distance_d4;
    u8 pad_d8[4];
    f32 scalar_dc;
    u32 step_e0;
    s16 timer_e4;
    u8 pad_e6[0x0A];
    Vec3f final_f0;
    f32 field_fc;
    s32 input_100;
    s32 output_104;
    GuestPtr collision_108;
    s32 resource_10c;
} MotionState;

typedef struct CameraKind0SetupParent {
    u8 pad0[0x108];
    GuestPtr child;
    u8 pad10c[0x20];
    s16 state;
} CameraKind0SetupParent;

typedef struct CameraApplyViewRequestInput {
    u8 kind;
    u8 flags;
    s16 options;
    Vec3f vec_04;
    Vec3f vec_10;
    Vec3f vec_1C;
    Vec3f vec_28;
    u32 field_34;
    u32 field_38;
    u32 field_3C;
    s32 rotation[3];
} CameraApplyViewRequestInput;

typedef struct CameraApplyViewRequestState {
    s16 kind;
    s16 flags;
    u8 pad04[0x4];
    s16 field_08;
    u8 pad0A[0x2];
    Vec3f vec_0C;
    u8 pad18[0x18];
    Vec3f vec_30;
    u32 field_3C;
    u32 field_40;
    u32 field_44;
    u32 field_48;
    Vec3f vec_4C;
    Vec3f vec_58;
    Vec3f vec_64;
    u32 field_70;
    u32 field_74;
    u32 field_78;
    Vec3f vec_7C;
    u32 field_88;
    u32 field_8C;
    u32 field_90;
    f32 field_94;
    f32 field_98;
    f32 field_9C;
    f32 field_A0;
    f32 field_A4;
    f32 field_A8;
    u8 padB0[0x80];
    s16 field_12C;
} CameraApplyViewRequestState;

typedef struct CameraStateInitResource {
    GuestPtr callback_00;
    u8 pad_04[0x0C];
    u16 mode_10;
    u16 kind_12;
    s16 flags_14;
    u8 pad_16[2];
    GuestPtr owner_18;
} CameraStateInitResource;

typedef struct CameraStateInitDefaults {
    u16 field_74;
    u16 field_76;
    f32 field_78;
    f32 field_7C;
    f32 field_80;
    u32 field_84;
    u32 field_88;
    u32 field_8C;
    f32 field_90;
    f32 field_94;
    f32 field_98;
    f32 field_9C;
    f32 field_A0;
    u32 field_A4;
    u32 field_A8;
    u32 field_AC;
    u32 field_B0;
} CameraStateInitDefaults;

typedef struct CameraStateInitState {
    s16 mode_00;
    s16 field_02;
    s16 field_04;
    s16 field_06;
    u8 pad_08[2];
    s16 field_0A;
    u8 pad_0C[0x58];
    u8 anchor_64[0x78];
    f32 field_DC;
    u32 field_E0;
    u16 field_E4;
    u8 pad_E6[6];
    u32 field_EC;
    u8 pad_F0[0x18];
    GuestPtr resource_108;
    u8 pad_10C[4];
    u32 field_110;
    u8 pad_114[8];
    u32 field_11C;
    u8 pad_120[8];
    GuestPtr marker_128;
    CameraStateInitDefaults defaults_12C;
    u8 flag_16C;
} CameraStateInitState;

typedef struct CameraStateInitObject {
    u8 pad_00[0x19];
    u8 state_19;
} CameraStateInitObject;

typedef struct CameraMotionStateInitMotionState {
    u8 pad_00[4];
    u16 field_04;
    u16 field_06;
    u8 pad_08[0xD4];
    f32 scalar_DC;
    u32 step_E0;
    u16 timer_E4;
} CameraMotionStateInitMotionState;

typedef struct CameraStateUpdateCamera {
    char pad_00[4];
    s16 state, next_state;
    char pad_08[0x1C];
    Vec3f target;
    char pad_30[0x10];
    int target_rotation[3];
    Vec3f target_position;
    char pad_58[0x24];
    Vec3f position;
    int rotation[3];
    char pad_94[0xC];
    Vec3f basis;
    char pad_AC[0x30];
    float speed;
    int turn_speed;
    s16 delay;
    char pad_E6[0x46];
    char input[0x28];
    int result;
} CameraStateUpdateCamera;

typedef struct FieldCameraTaskState {
    s16 kind;
    s16 flags;
    u8 pad04[0x4];
    s16 field_08;
    u8 pad0A[0x72];
    Vec3f vec_7C;
    u32 field_88;
    u32 field_8C;
    u32 field_90;
    u8 pad94[0x74];
    GuestPtr resource_108;
    u8 pad10C[0x1C];
    GuestPtr marker_128;
    s16 field_12C;
} FieldCameraTaskState;

typedef struct FieldCameraTaskObject {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    FieldCameraTaskState *state_24;
} FieldCameraTaskObject;

typedef struct CameraBasisRebuildState {
    s16 kind;
    s16 flags;
    u8 pad4[0x8];
    f32 vec0_x;
    f32 vec0_y;
    f32 vec0_z;
    u8 pad18[0x18];
    f32 field_30;
    f32 field_34;
    f32 field_38;
    u32 field_3c;
    u8 pad40[0x18];
    f32 field_58;
    f32 field_5c;
    f32 field_60;
    f32 field_64;
    f32 field_68;
    f32 field_6c;
    u32 field_70;
    u32 field_74;
    u32 field_78;
    u8 pad7c[0x18];
    u8 field_94[0xC];
    u8 field_a0[0xC];
    f32 vec1_x;
    f32 vec1_y;
    f32 vec1_z;
    u8 padb8[0x18];
    f32 field_d0;
    f32 field_d4;
    s32 field_d8;
    u8 paddc[0xA];
    s16 field_e6;
    u8 pade8[0x18];
    s32 field_100;
    s32 field_104;
    u8 pad108[0x64];
    u8 saved_kind;
    u8 saved_flags;
    s16 saved_e6;
    f32 saved_vec_x;
    f32 saved_vec_y;
    f32 saved_vec_z;
    f32 saved_30;
    f32 saved_34;
    f32 saved_38;
    u32 saved_3c;
    f32 saved_58;
    f32 saved_5c;
    f32 saved_60;
    f32 saved_64;
    f32 saved_68;
    f32 saved_6c;
    u32 saved_70;
    u32 saved_74;
    u32 saved_78;
    u8 saved_a0[0xC];
    f32 saved_d4;
    u16 saved_d8;
    u16 saved_100;
    f32 saved_d0;
} CameraBasisRebuildState;

typedef struct CameraBasisToRotationState {
    s16 kind;
    s16 flags;
    u8 pad4[0x8];
    f32 vec0_x;
    f32 vec0_y;
    f32 vec0_z;
    u8 pad18[0x18];
    f32 field_30;
    f32 field_34;
    f32 field_38;
    u32 field_3c;
    u8 pad40[0x18];
    f32 field_58;
    f32 field_5c;
    f32 field_60;
    f32 field_64;
    f32 field_68;
    f32 field_6c;
    u32 field_70;
    u32 field_74;
    u32 field_78;
    u8 pad7c[0x18];
    u8 field_94[0xC];
    u8 field_a0[0xC];
    f32 vec1_x;
    f32 vec1_y;
    f32 vec1_z;
    u8 padb8[0x18];
    f32 field_d0;
    f32 field_d4;
    s32 field_d8;
    u8 paddc[0xA];
    s16 field_e6;
    u8 pade8[0x18];
    s32 field_100;
    u8 pad104[0x68];
    u8 saved_kind;
    u8 saved_flags;
    s16 saved_e6;
    f32 saved_vec_x;
    f32 saved_vec_y;
    f32 saved_vec_z;
    f32 saved_30;
    f32 saved_34;
    f32 saved_38;
    u32 saved_3c;
    f32 saved_58;
    f32 saved_5c;
    f32 saved_60;
    f32 saved_64;
    f32 saved_68;
    f32 saved_6c;
    u32 saved_70;
    u32 saved_74;
    u32 saved_78;
    u8 saved_a0[0xC];
    f32 saved_d4;
    s16 saved_d8;
    s16 saved_100;
    f32 saved_d0;
} CameraBasisToRotationState;

typedef struct {
    unsigned char pad[0x12];
    u16 field_12;
} HalfwordRecord;

typedef struct FieldCameraTaskCreateNode {
    u8 pad0[0x24];
    void *field_24;
} FieldCameraTaskCreateNode;

typedef struct EncounterSoundLoaderRecord {
    u8 pad_00[0x40];
} EncounterSoundLoaderRecord;

typedef struct EncounterTransitionStepObject {
    u32 flags_00;
    GuestPtr model_04;
} EncounterTransitionStepObject;

typedef struct EncounterTransitionStepModel {
    GuestPtr vertices_00;
    GuestPtr polygons_04;
} EncounterTransitionStepModel;

_Static_assert(__builtin_offsetof(CollisionObject, position_18) == 0x18, "the volume list header keeps its retail offsets");
_Static_assert(__builtin_offsetof(CollisionResource, position) == 0x18, "the volume list header keeps its retail offsets");
_Static_assert(__builtin_offsetof(CameraProbeStepTowardObject, angle_104) == 0x104, "the camera state keeps its retail offsets");
_Static_assert(__builtin_offsetof(CameraProbeStepTowardObject, resource_128) == 0x128, "the marker is retail +0x128 (camera_state.h)");
_Static_assert(__builtin_offsetof(CameraProbeStepTowardObject, hits_1C8) == 0x1C8, "the probe results are retail +0x1C8 (camera_state.h)");
_Static_assert(sizeof(CameraProbeStepTowardObject) <= 0x330, "the camera state is 0x330 bytes");
_Static_assert(__builtin_offsetof(CameraSteerAroundObjectsObject, position_f0) == 0xF0, "the camera state keeps its retail offsets");
_Static_assert(__builtin_offsetof(CameraSteerAroundObjectsObject, resource_128) == 0x128, "the marker is retail +0x128 (camera_state.h)");
_Static_assert(__builtin_offsetof(CameraSteerAroundObjectsObject, samples_1C8) == 0x1C8, "the probe results are retail +0x1C8 (camera_state.h)");
_Static_assert(sizeof(CameraSteerAroundObjectsObject) <= 0x330, "the camera state is 0x330 bytes");
_Static_assert(sizeof(CollisionHit) == 0x24, "ground query results keep their retail 0x24 bytes");
_Static_assert(__builtin_offsetof(CameraProbeResolvePairsCollisionObject, pairs_1C8) == 0x1C8, "the probe results are retail +0x1C8 (camera_state.h)");
_Static_assert(sizeof(CameraProbeResolvePairsCollisionObject) <= 0x330, "the camera state is 0x330 bytes");
_Static_assert(__builtin_offsetof(Query, position) == 0x18, "the volume list header keeps its retail offsets");
_Static_assert(__builtin_offsetof(Camera, position) == 0xF0, "the camera state keeps its retail offsets");
_Static_assert(__builtin_offsetof(Camera, query) == 0x128, "the marker is retail +0x128 (camera_state.h)");
_Static_assert(__builtin_offsetof(Camera, probes) == 0x1C8, "the probe results are retail +0x1C8 (camera_state.h)");
_Static_assert(sizeof(Camera) <= 0x330, "the camera state is 0x330 bytes");
_Static_assert(sizeof(CameraInputStepGroundQuery) == 0x18, "ground query results are 0x18 bytes (ground_floor_in_pool)");
_Static_assert(__builtin_offsetof(CameraInputStepGroundObject, transform_74) == 0x74, "the yaw is retail +0x74");
_Static_assert(__builtin_offsetof(CameraInputStepGroundObject, position_x_f0) == 0xF0, "the camera state keeps its retail offsets");
_Static_assert(__builtin_offsetof(CameraInputStepGroundObject, output_104) == 0x104, "the camera state keeps its retail offsets");
_Static_assert(sizeof(CameraInputStepGroundObject) <= 0x330, "the camera state is 0x330 bytes");
_Static_assert(__builtin_offsetof(CameraFollowDispatchCamera, view_0F0) == 0xF0, "the camera state keeps its retail offsets");
_Static_assert(__builtin_offsetof(CameraFollowDispatchCamera, target_108) == 0x108, "the main resource is retail +0x108 (camera_state.h)");
_Static_assert(sizeof(CameraFollowDispatchCamera) <= 0x330, "the camera state is 0x330 bytes");
_Static_assert(__builtin_offsetof(CameraGazePointGazeObject, attached_16C) == 0x16C, "actor +0x16C keeps its retail offset");
_Static_assert(__builtin_offsetof(CameraGazePointGazeObject, id_17A) == 0x17A, "actor id is retail +0x17A");
_Static_assert(__builtin_offsetof(CameraGazePointGazeObject, link_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(sizeof(CameraGazePointGazeObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(CameraGazePointGazeLink, target_08) == 0x08, "script state target is retail +0x08");
_Static_assert(sizeof(CameraGazePointGazeLink) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(CameraGazePointGazeResource, flags_18) == 0x18, "the task flags stay at retail +0x18 (task.h)");
_Static_assert(__builtin_offsetof(CameraGazePointGazeResource, object_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(CameraGazePointCamera, gaze_id_E8) == 0xE8, "the gaze id is retail +0xE8 (camera_state.h)");
_Static_assert(__builtin_offsetof(CameraGazePointCamera, gaze_EC) == 0xEC, "the gaze task is retail +0xEC (camera_state.h)");
_Static_assert(sizeof(CameraGazePointCamera) <= 0x330, "the camera state is 0x330 bytes");
_Static_assert(__builtin_offsetof(SkiesGroundNode, rotation_24) == 0x24, "pool node rotation pointer is retail +0x24");
_Static_assert(__builtin_offsetof(SkiesGroundNode, rotation2_2C) == 0x2C, "pool node second rotation pointer is retail +0x2C");
_Static_assert(__builtin_offsetof(CameraKind12SetupObject, duration) == 0xE4, "the tail values keep their retail offsets");
_Static_assert(__builtin_offsetof(CameraKind12SetupObject, child) == 0x108, "the main resource is retail +0x108 (camera_state.h)");
_Static_assert(sizeof(CameraKind12SetupObject) <= 0x330, "the camera state is 0x330 bytes");
_Static_assert(sizeof(CameraFollowStepQuery) == 0x18, "ground query results are 0x18 bytes (ground_floor_in_pool)");
_Static_assert(__builtin_offsetof(CameraFollowStepOwner, anchor_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(sizeof(CameraFollowStepOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(CameraFollowStepCamera, lift_FC) == 0xFC, "the camera state keeps its retail offsets");
_Static_assert(__builtin_offsetof(CameraFollowStepCamera, target_108) == 0x108, "the main resource is retail +0x108 (camera_state.h)");
_Static_assert(__builtin_offsetof(CameraFollowStepCamera, handle_10C) == 0x10C, "the input step is retail +0x10C (camera_state.h)");
_Static_assert(sizeof(CameraFollowStepCamera) <= 0x330, "the camera state is 0x330 bytes");
_Static_assert(__builtin_offsetof(MotionState, collision_108) == 0x108, "the main resource is retail +0x108 (camera_state.h)");
_Static_assert(__builtin_offsetof(MotionState, resource_10c) == 0x10C, "the input step is retail +0x10C (camera_state.h)");
_Static_assert(sizeof(MotionState) <= 0x330, "the camera state is 0x330 bytes");
_Static_assert(__builtin_offsetof(CameraKind0SetupParent, child) == 0x108, "the main resource is retail +0x108 (camera_state.h)");
_Static_assert(__builtin_offsetof(CameraKind0SetupParent, state) == 0x12C, "the motion word is retail +0x12C (camera_state.h)");
_Static_assert(sizeof(CameraKind0SetupParent) <= 0x330, "the camera state is 0x330 bytes");
_Static_assert(__builtin_offsetof(CameraStateInitResource, mode_10) == 0x10, "the volume list header keeps its retail offsets");
_Static_assert(__builtin_offsetof(CameraStateInitResource, owner_18) == 0x18, "the volume list header keeps its retail offsets");
_Static_assert(__builtin_offsetof(CameraStateInitState, field_EC) == 0xEC, "the gaze task is retail +0xEC (camera_state.h)");
_Static_assert(__builtin_offsetof(CameraStateInitState, resource_108) == 0x108, "the main resource is retail +0x108 (camera_state.h)");
_Static_assert(__builtin_offsetof(CameraStateInitState, field_110) == 0x110, "the first path is retail +0x110 (camera_state.h)");
_Static_assert(__builtin_offsetof(CameraStateInitState, field_11C) == 0x11C, "the second path is retail +0x11C (camera_state.h)");
_Static_assert(__builtin_offsetof(CameraStateInitState, marker_128) == 0x128, "the marker is retail +0x128 (camera_state.h)");
_Static_assert(__builtin_offsetof(CameraStateInitState, defaults_12C) == 0x12C, "the defaults block is retail +0x12C");
_Static_assert(__builtin_offsetof(CameraStateInitState, flag_16C) == 0x16C, "the saved kind is retail +0x16C");
_Static_assert(sizeof(CameraStateInitState) <= 0x330, "the camera state is 0x330 bytes");
_Static_assert(__builtin_offsetof(FieldCameraTaskState, resource_108) == 0x108, "the main resource is retail +0x108 (camera_state.h)");
_Static_assert(__builtin_offsetof(FieldCameraTaskState, marker_128) == 0x128, "the marker is retail +0x128 (camera_state.h)");
_Static_assert(__builtin_offsetof(FieldCameraTaskState, field_12C) == 0x12C, "the motion word is retail +0x12C (camera_state.h)");
_Static_assert(sizeof(FieldCameraTaskState) <= 0x330, "the camera state is 0x330 bytes");
_Static_assert(__builtin_offsetof(FieldCameraTaskObject, flags_18) == 0x18, "the task flags stay at +0x18 (task.h)");
_Static_assert(__builtin_offsetof(FieldCameraTaskObject, state_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");

extern char camera_basis_rebuild_message[];
extern CameraMarkerSphereTemplate camera_marker_sphere_template;
extern void (*field_camera_kind_updates[])(FieldCameraTaskState *);
extern void (*camera_kind_setup_handlers[])(CameraApplyViewRequestState *, CameraApplyViewRequestInput *);
extern FieldCameraState camera_request;
extern char effect_template_object[];
extern FieldCameraGate field_camera_state;
extern StreamFile encounter_stv_file_info;
extern StreamFile encounter_samp_file_info;
extern EncounterSoundLoaderRecord encounter_stv_path;
extern EncounterSoundLoaderRecord encounter_samp_path;
extern char encounter_draw_context_record[];
extern char encounter_transition_camera[];
extern s8 field_stage_path[];
extern CollisionMatchContext collision_match_context;
extern u32 event_flag_bits[];
extern CameraStateInitDefaults camera_default_request;
extern LiveCamera live_camera;
extern u8 party_route[];
extern s16 camera_task_stopped;
extern void *free_look_delta_mode;
extern s16 field_camera_init_state;
extern s32 camera_both_triggers_latch;
extern f32 free_look_deltas[2];
extern u32 encounter_sound_load_phase;
extern s32 boss_bank_is_m0462;
extern u32 encounter_stv_size;
extern void *encounter_samp_size;
extern void *encounter_stv_block;
extern void *encounter_samp_block;
extern u32 encounter_sound_bank;
extern s32 lbl_80346C6C;
extern f32 lbl_80346C70;
extern s32 boss_music_m0462_layout;
extern s32 encounter_scheduler_state;
extern EncounterTransitionDrawContext *encounter_transition_draw_context;
extern int effect_transition_stage;
extern int encounter_transition_state;
extern s32 player_script_held;
extern u8 *player_actor;
extern s32 battle_bank_is_boss;
extern char default_texture_list;
extern s32 active_pad_index;
extern void *task_layer6;

extern f64 __fabs(f64 value);
extern void battle_stv_random_family_name(EncounterSoundLoaderRecord *record);
extern s32 effect_transition_driver(s32 selection);
extern void camera_kind11_update(void);
extern void camera_kind11_setup(void);
extern void camera_kind10_update(void);
extern void camera_kind10_setup(void);
extern void camera_kind9_update(void);
extern void camera_kind9_setup(void);
extern void camera_kind8_update(void);
extern void camera_kind8_setup(void);
extern void camera_kind7_update_paths(void);
extern void camera_kind7_setup(void);
extern void camera_kind6_update(void);
extern void camera_kind6_setup(void);
extern void camera_kind5_update(void);
extern void camera_kind5_setup(void);
extern void camera_kind4_update(void);
extern void camera_kind4_setup(void);
extern void camera_kind3_update(void);
extern void camera_kind3_setup(void);
extern void camera_kind2_update(void);
extern void camera_kind2_setup(void);
extern void worldmap_flying_camera(void);
extern void camera_kind13_setup(void);
extern void fade_layer_set_mode(int mode);
extern s32 sound_bank_mode_get(void);
extern u8 field_pick_battle_bank(void);
extern CameraGazePointGazeResource *field_record_spawned_object(u32 id);
extern f32 player_variant_camera_value(void);
extern s32 actor_has_script_target(CameraGazePointGazeObject *object);
extern void draw_context_pop(s32 destination);
extern void draw_context_push(void *source);
extern void draw_context_fill_defaults(s32 mode, void *record);
extern void triangle_edge_segment(CameraProbeMarchSegment *segment, s32 index, void *points);
extern s32 triangle_move_crossing_with_slide(Vec3f *point, Vec3f *target, CameraProbeMarchContext *context, CameraProbeMarchCollision *collision);
extern void debug_print_compiled_out(char *format, ...);
extern void matrix_transform_point(Vec3f *destination, const Vec3f *source, s32 transform);
extern void rotation_length_vector(Vec3f *destination, const s32 rotation[3], f32 scale);
extern void rotation_along_direction_with_roll(s32 rotation[3], const Vec3f *direction, const Vec3f *source);
extern void rotation_turn_fixed_pair(f32 *a, f32 *b, const s32 *rotation);
extern void rotation_turn_fixed_pair_reversed(Vec3f *out0, Vec3f *out1, Vec3f *rotation);
extern s32 angle_yaw_of_xz(f32 x, f32 z);
extern void angle_pitch_and_yaw_of_vector(void *rotation, Vec3f *delta);
extern void arena_free_list0_clone(void *resource);
extern void *arena_allocate_tracked(u32 size);
extern s32 party_is_healthy(void);
extern void sound_request_stop_by_id(s32 enabled);
extern void music_queue_request_list(s32 first, s32 count, ...);
extern void music_queue_request(s32 a, s32 b, s32 c);
extern void sound_track_load_and_wait(EncounterSoundLoaderRecord *record, void *buffer, u32 size);
extern void volume_push_out(Vec3f *output, const void *a, const void *b);
extern CameraStateInitResource *collision_list_new_capsule(CameraCapsuleTemplate *template);
extern CameraStateInitResource *collision_list_new_sphere(CameraMarkerSphereTemplate *pair);
extern void collision_list_update_world(CollisionObject *object);
extern void collision_sorted_node_remove(void *resource);
extern void collision_sorted_node_insert(CameraStateInitResource *resource);
extern CollisionObject *collision_list_find_touching_mask(u16 mask, CollisionObject *excluded);
extern s32 ground_heights_above_below(u32 selector, CameraProbeSampleHeightsResult *result, s32 count);
extern s32 ground_heights_below(s32 selector, CollisionQuery *query, s32 count);
extern s32 ground_floor_position(Vec3f *position, CameraProbeMarchCollision *collision);
extern u8 *collision_resource_find(u32 first, u16 second);
extern FieldCameraTaskCreateNode *task_create_after_parent(void *parent, void (*callback)(void));
extern void camera_reset_view_from_eye(void *object);
extern int camera_negated_turn_angle(const int *, const Vec3f *);
extern int camera_rotation_from_basis(int *, const Vec3f *, const Vec3f *, const Vec3f *);
extern int camera_submit_request(Vec3f *, void *, const void *);
extern s32 fn_8023A818(EncounterSoundLoaderRecord *record, StreamFile *file_info);
extern s32 fn_8023A8E0(StreamFile *file_info);
extern s32 fn_8023AB88(StreamFile *file_info, void *buffer, u32 length, s32 offset, void *callback, s32 priority);
extern s32 fn_8023CD10(StreamFile *file_info);
extern void fn_8025CB24(char *buffer, const char *format, ...);
extern f64 fn_802629B0(double y, f64 x);
extern void light_bank1_to_view_space(void);
extern void chunk_cpu_draw_tree_effect(void *object_tree);
extern void light_bank2_to_view_space(void);
extern void render_camera_set_defaults(void *camera);
extern f32 geometry_parallel_planes_distance(const Ray *first, const Ray *second, Vec3f *out);
extern f32 angle_cosine_16bit(s32 angle);
extern float math_round_away_from_zero(float value);
extern f32 angle_sine_16bit(s32 angle);
extern f32 math_signed_sqrt(double value);
extern f32 render_math_angle_function(s32 angle);
extern void render_matrix_transform_point(void *matrix, Vec3f *input, Vec3f *output);
extern void render_matrix_transform_direction(Matrix4x4 matrix, Vec3f *in, Vec3f *out);
extern void vector_cross_product(Vec3f *from, Vec3f *up, Vec3f *out);
extern void render_matrix_rotate_about_axis(Matrix4x4 matrix, Vec3f *axis, s32 angle);
extern void render_matrix_rotate_yxz(void *matrix, s32 x, s32 y, s32 z);
extern void render_matrix_scale(s32 matrix, f32 x, f32 y, f32 z);
extern void render_matrix_translate(void *matrix, f32 x, f32 y, f32 z);
extern void render_matrix_set_identity(void *matrix);
extern f32 vector_normalise(Vec3f *vector);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void render_texture_select_list(void *resource);

s32 camera_input_step(s32 mode);
void camera_player_hook_stub(void);
f32 camera_reference_distance_squared(void *source, f32 t);
void camera_rotation_from_points(void *rotation, Vec3f *point_a, Vec3f *point_b);
f32 camera_points_distance(f32 *point_a, f32 *point_b);
void camera_follower_ease_toward(Vec3f *target, Follower *follower);
s32 angle_ease_toward(s32 target, s32 current, float step);
s32 angle_step_toward_scaled(s32 value, s32 current, s32 minimum, s32 maximum);
s32 camera_node_can_stand(Vec3f *position, CollisionObject *object);
int vector_step_toward(Vec3f *current, Vec3f *target, f32 rate, f32 distance_limit);
s32 camera_probe_march(Vec3f *out, CameraProbeMarchSegment *segment, CameraProbeMarchContext *context);
s32 camera_probe_wall_crossing(Vec3f *out, const CameraProbeMarchSegment *segment, const Vec3f *reference, const CameraProbeMarchSegment *wall);
void camera_probe_sample_heights(s32 count, Vec3f *position, Vec3f *velocity, CameraProbeSampleHeightsResult *results);
f32 camera_probe_step_toward(s32 rotation[3], s32 yaw_delta, const Vec3f *target, CameraProbeStepTowardObject *object);
f32 camera_probe_resolve(s32 rotation[3], s32 yaw_delta, const Vec3f *target, CameraProbeStepTowardObject *object);
s32 camera_steer_around_objects(s32 unused, s32 transform, const Vec3f *point, CameraSteerAroundObjectsObject *object);
s32 camera_probe_resolve_pairs(s32 rotation, s32 angle, const Vec3f *point, CameraProbeResolvePairsCollisionObject *object);
int camera_find_clear_heading(int heading, int step, Vec3f *target, Camera *camera);
int camera_probe_path_sides(int selector, int angle, Vec3f *destination, Owner *owner);
void camera_follow_heading_step(CameraFollowHeadingStepCamera *camera);
void camera_follow_turn_resolve(CameraFollowTurnResolveObject *object);
void camera_input_step_ground(CameraInputStepGroundObject *object);
int camera_probe_height_valid(CameraProbeHeightValidObject *object);
void camera_follow_heading_resolve(CameraFollowHeadingStepCamera *camera);
void camera_follow_dispatch(CameraFollowDispatchCamera *camera);
void camera_gaze_point(Vec3f *out, CameraGazePointCamera *camera);
s32 player_ground_yaw(void);
void camera_basis_from_player(float *output_a, float *output_b);
void camera_actor_pose(CameraActorPoseGazeObject *source, Vec3f *position, s32 *rotation);
void camera_tracked_actor_pose(Vec3f *position, Vec3f *rotation);
void camera_reference_copy(Vec3f *vec, u32 *out);
void camera_free_look_step(CameraFreeLookStepCamera *camera);
void camera_free_look_publish(Vec3f *src, void *value);
void camera_kind12_setup(CameraKind12SetupObject *obj, CameraKind12SetupFlags *request);
int camera_look_mode_leave(void);
s32 camera_look_mode_enter(void);
void camera_follow_step(CameraFollowStepCamera *camera);
void camera_follow_setup(MotionState *state, MotionInput *input);
void camera_update_set_mode7(u8 *camera);
void camera_kind0_setup(CameraKind0SetupParent *camera_task);
void camera_apply_view_request(CameraApplyViewRequestState *state, CameraApplyViewRequestInput *input);
void camera_state_init(CameraStateInitObject *object, CameraStateInitState *state);
void camera_motion_state_init(CameraMotionStateInitMotionState* state, int first_wide, int second_wide);
void camera_state_update(CameraStateUpdateCamera *camera);
void field_camera_task(FieldCameraTaskObject *object);
void camera_request_set_opt1000_byte(int value_wide);
void camera_request_set_opt1000_value_scalars(int value_wide, f32 scalar0, f32 scalar1);
void camera_request_set_opt1000_value_scalar(int value_wide, f32 scalar);
void camera_request_set_opt2000_values_scalar(int value0_wide, int value1_wide, f32 scalar);
void camera_request_set_opt1000_values_scalar(int value0_wide, int value1_wide, f32 scalar);
void camera_request_set_scalar50(f32 scalar);
void camera_request_set_scalar4c(f32 scalar);
void camera_request_set_angle(int value_wide);
void camera_request_set_value58(int value_wide);
void camera_request_set_value62(int value_wide);
void camera_request_set_scalars54_5c(f32 scalar0, f32 scalar1);
void camera_request_set_limit(f32 scalar);
void camera_request_set_scalar54(f32 scalar);
void camera_request_set_words34(s32 value0, s32 value1, s32 value2);
void camera_request_set_vector28(f32 scalar0, f32 scalar1, f32 scalar2);
void camera_request_set_vector1c(f32 scalar0, f32 scalar1, f32 scalar2);
void camera_request_set_vector10(f32 scalar0, f32 scalar1, f32 scalar2);
void camera_request_set_eye(f32 scalar0, f32 scalar1, f32 scalar2);
void camera_view_request_start(int value_wide);
void camera_request_set_kind15(void);
void camera_request_clear(void);
void camera_request_flag2_set(int enabled_wide);
void camera_request_set_flag0(int enabled_wide);
void camera_set_enabled(int enabled);
void camera_basis_rebuild(CameraBasisRebuildState *state);
void camera_basis_to_rotation(CameraBasisToRotationState *state);
s32 camera_resource_callback(void *unused0, HalfwordRecord *record);
s32 angle_difference_wrapped(s32 angle_a, s32 angle_b);
s32 camera_kind_current(void);
void camera_task_request_shutdown(void);
s32 field_camera_task_create(void);
void camera_selector_set_idle(void);
void camera_request_reset_and_rearm(void);
s32 encounter_sound_loader(void);
void encounter_sound_load_start(void);
void encounter_transition_restart(void);
s32 encounter_transition_step(s32 selection);
s32 encounter_transition_step_cleared(s32 selection);
void encounter_transition_set_render_state(void);

/* --- 0x80090DBC: camera input step from the pad triggers and C-stick --- */

/*
 * Whole-function asm in the decomp, written from its C reference in
 * the decompiled source and the arithmetic of the asm. `pad_record_table` is the host
 * table of pad-record pointers its C readers declare (config/retail_data.json); the
 * 0x1C-byte records and the option word at `event_flag_bits + 0x84` keep their retail
 * layout. The result is retail's s32 in r3 (camera_kind11_update declares s32; camera_follow_step
 * declares void *, see the report).
 * porting rules: "Assembly-owned replacement boundaries" (camera_input_step) (see
 * the development notes).
 *
 * With pad 0: when its held word has both 0x40 and 0x20, sets the latch
 * `camera_both_triggers_latch` and the result 0x10000. While the latch is set, clears it once the
 * u16 triggers at +0x12 and +0x10 are both 0 and returns the result (0x10000 on the
 * frame that set it, else 0). Otherwise v = s16 +0x18 / -44, else u16 +0x12 / 150,
 * else u16 +0x10 / -150 (the first non-zero; else 0.0), and a non-zero v gives
 * (s32)(512 * v), truncated toward zero; with `mode != 0` and option bit 0x10000000
 * that is negated as (s32)((f32)result * -1.0). Retail reads the three inputs
 * through the GQR5 s16 / GQR3 u16 fast casts (psq_l), exact conversions.
 */

s32 camera_input_step(s32 mode)
{
    PadRecord *pad = pad_record_table[0];
    s32 result = 0;
    f32 value;

    if ((pad->held & 0x40) != 0 && (pad->held & 0x20) != 0) {
        result = 0x10000;
        camera_both_triggers_latch = 1;
    }

    if (camera_both_triggers_latch != 0) {
        if (pad->trigger_left == 0 && pad->trigger_right == 0) {
            camera_both_triggers_latch = 0;
        }
        return result;
    }

    value = 0.0f;
    if (pad->substick_x != 0) {
        value = (f32)pad->substick_x / -44.0f;
    } else if (pad->trigger_left != 0) {
        value = (f32)pad->trigger_left / 150.0f;
    } else if (pad->trigger_right != 0) {
        value = (f32)pad->trigger_right / -150.0f;
    }

    if (value != 0.0f) {
        result = (s32)(512.0f * value);
        if (mode != 0 && (event_flag_bits[0x84 / 4] & 0x10000000) != 0) {
            result = (s32)((f32)result * -1.0f);
        }
    }
    return result;
}

/* --- 0x80090EE8: an empty hook of the player task --- */

/* Empty in retail; obj_player_act_task calls it as camera_player_hook_stub(0). */
/*
 * camera_player_hook_stub: an empty hook of the player task.
 *
 * Game: empty in retail; obj_player_act_task calls it with 0.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void camera_player_hook_stub(void) {
}

/* --- 0x80090EEC: squared distance from the camera reference to a point ahead of an actor --- */

#pragma STDC FP_CONTRACT ON /* skies: on */
/* Squared distance from the reference position (live_camera + 0x10) to
   the object's position advanced by t along its second basis vector. */
/*
 * camera_reference_distance_squared: squared distance from the camera reference to a point ahead of an actor.
 *
 * Game: takes the actor's position and rotation (camera_actor_pose), moves t along its facing and
 *   measures to the reference position live_camera.
 * In: source (the actor), t.
 * Out: the squared distance.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
f32 camera_reference_distance_squared(void *source, f32 t) {
    Vec3f position;
    Vec3f rotation;
    Vec3f diff;
    Vec3f delta;
    f32 y;
    f32 x;
    f32 z;
    f32 y2;
    f32 x2;
    f32 z2;

    camera_actor_pose(source, &position, &rotation);
    rotation_turn_fixed_pair_reversed(&diff, &delta, &rotation);

    x = (*(LiveCamera *)&live_camera).position.x - ((delta.x * t) + position.x);
    y = (*(LiveCamera *)&live_camera).position.y - ((delta.y * t) + position.y);
    z = (*(LiveCamera *)&live_camera).position.z - ((delta.z * t) + position.z);
    /* Overwrites rotation_turn_fixed_pair_reversed's unused first output. */
    diff.x = x;
    diff.y = y;
    diff.z = z;
    x2 = x * x;
    y2 = y * y;
    z2 = z * z;
    return (x2 + y2) + z2;
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x80090F9C: converts the direction point_a - point_b into a three-word rotation in rotation --- */

/* Converts the direction point_a - point_b into a three-word rotation in rotation. */
void camera_rotation_from_points(void *rotation, Vec3f *point_a, Vec3f *point_b) {
    Vec3f delta;

    delta.x = point_a->x - point_b->x;
    delta.y = point_a->y - point_b->y;
    delta.z = point_a->z - point_b->z;
    angle_pitch_and_yaw_of_vector(rotation, &delta);
}

/* --- 0x80090FF0: distance between two points (same as battle_distance_3d) --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/* Distance between two points (same as battle_distance_3d). */
f32 camera_points_distance(f32 *point_a, f32 *point_b) {
    f32 x = point_a[0] - point_b[0];
    f32 y = point_a[1] - point_b[1];
    f32 z = point_a[2] - point_b[2];

    return math_signed_sqrt((x * x) + (y * y) + (z * z));
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80091040: ease a camera follower toward its target --- */

#pragma STDC FP_CONTRACT ON /* skies: on */

/*
 * camera_follower_ease_toward: ease a camera follower toward its target.
 *
 * Game: with no radius the follower closes a fixed fraction of the gap each frame; with a radius
 *   it stays put inside it and otherwise eases toward the point on the radius, faster the further
 *   out (up to the limit).
 * In: target, follower (position, radius at +0x0C, limit at +0x10).
 * Out: none.
 * Side effects: writes the follower's position and its last target (+0x14).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void camera_follower_ease_toward(Vec3f *target, Follower *follower)
{
    f32 radius = follower->radius_0C;
    f32 limit = follower->limit_10;

    if (0.0f >= radius) {
        f32 current;

        current = follower->position.x;
        follower->position.x = current + (target->x - current) / 10.0f;
        current = follower->position.y;
        follower->position.y = current + (target->y - current) / 10.0f;
        current = follower->position.z;
        follower->position.z = current + (target->z - current) / 10.0f;
    } else {
        f32 delta_x;
        f32 delta_y;
        f32 delta_z;
        f32 distance_squared;

        delta_x = target->x - follower->position.x;
        delta_y = target->y - follower->position.y;
        delta_z = target->z - follower->position.z;
        distance_squared = delta_y * delta_y;
        distance_squared = delta_x * delta_x + distance_squared;
        distance_squared = delta_z * delta_z + distance_squared;
        if (radius * radius < distance_squared) {
            f32 distance;
            f32 goal_x;
            f32 goal_y;
            f32 goal_z;
            f32 span;
            f32 remaining;
            f32 rate;

            distance = math_signed_sqrt(distance_squared);
            if (0.001f < distance) {
                f32 factor = (distance - radius) / distance;

                goal_x = delta_x * factor + follower->position.x;
                goal_y = delta_y * factor + follower->position.y;
                goal_z = delta_z * factor + follower->position.z;
            } else {
                goal_x = target->x;
                goal_y = target->y;
                goal_z = target->z;
            }
            span = limit - radius;
            remaining = distance - radius;
            if (span < remaining || 0.001f >= remaining) {
                rate = 1.0f;
            } else {
                rate = span / remaining;
            }
            follower->position.x += (goal_x - follower->position.x) / rate;
            follower->position.y += (goal_y - follower->position.y) / rate;
            follower->position.z += (goal_z - follower->position.z) / rate;
        }
    }

    follower->last_14.x = target->x;
    follower->last_14.y = target->y;
    follower->last_14.z = target->z;
}

#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x80091228: ease a 16-bit angle toward a target --- */

/*
 * angle_ease_toward: ease a 16-bit angle toward a target.
 *
 * Game: adds the wrapped difference divided by step, rounded away from zero.
 * In: target, current, step.
 * Out: the new angle (the target when equal).
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 angle_ease_toward(s32 target, s32 current, float step) {
    s32 difference;

    difference =
        (u16)(target + (0x8000 - (u16)current)) - 0x8000;
    if (difference == 0) {
        return target;
    }
    return current +
           (s32)math_round_away_from_zero((float)difference / step);
}

/* --- 0x800912A8: step a 16-bit angle toward a target, slowing near it --- */

/*
 * angle_step_toward_scaled: step a 16-bit angle toward a target, slowing near it.
 *
 * Game: moves by minimum when the wrapped difference is at least maximum, otherwise by minimum
 *   scaled by difference over maximum, and snaps when that rounds to 0.
 * In: value (the target), current, minimum, maximum.
 * Out: the new angle.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 angle_step_toward_scaled(s32 value, s32 current, s32 minimum, s32 maximum) {
    s32 difference;

    difference = (u16)(value + (0x8000 - (u16)current)) - 0x8000;
    if (difference == 0) {
        return value;
    }
    if (difference < 0) {
        difference = -difference;
        minimum = -minimum;
    }
    if (maximum <= difference) {
        return current + minimum;
    }
    difference = minimum * difference / maximum;
    if (difference != 0) {
        return current + difference;
    }
    return value;
}

/* --- 0x800912FC: whether a node can stand at a position --- */

#define CAMERA_NODE_CAN_STAND_POSITION(object) ((Vec3f *)HOST((object)->position_18))

/*
 * Departure from the decomp: the node is a collision volume list, which keeps its retail layout (collision_list_update_world,
 * collision_list_new_box), so its position word (+0x18) is a guest address (guest.h), read
 * through HOST(). The overlap test keeps collision_list_find_touching_mask's result as a truth value
 * instead of truncating the host pointer to 32 bits.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Samples the floor at four points around the position (two angles, both signs of a
 * radius offset), tracking the lowest allowed height; a query with status 0 or both
 * flags 0x1800 rejects the spot. Then moves the node to (x, lowest height, z),
 * prepares it (collision_list_update_world) and returns 0 when another object overlaps it
 * (collision_list_find_touching_mask, mask 0x1800); otherwise stores the height into the position and
 * returns 1.
 */

s32 camera_node_can_stand(Vec3f *position, CollisionObject *object) {
    CollisionQuery query;
    f32 angle_scale;
    f32 offset_x;
    f32 offset_z;
    f32 current_y;
    s32 angle;
    s32 remaining;

    angle_scale = 4.0f;
    current_y = position->y;
    remaining = 2;
    angle = 0;

    do {
        offset_x = angle_scale * angle_cosine_16bit(angle);
        offset_z = angle_scale * angle_sine_16bit(angle);
        query.position.x = position->x + offset_x;
        query.position.y = position->y;
        query.position.z = position->z + offset_z;

        ground_heights_below(0, &query, 1);
        if (query.status == 0 || (query.flags & 0x1800) == 0x1800)
            break;
        if ((query.flags & 0x400) != 0 && current_y > query.value)
            current_y = query.value;
        query.position.x = position->x - offset_x;
        query.position.z = position->z - offset_z;
        ground_heights_below(0, &query, 1);
        if (query.status == 0 || (query.flags & 0x1800) == 0x1800)
            break;
        if ((query.flags & 0x400) != 0 && current_y > query.value)
            current_y = query.value;
        angle += 0x4000;
    } while (--remaining > 0);

    if (remaining != 0) {
        return 0;
    }

    CAMERA_NODE_CAN_STAND_POSITION(object)->x = position->x;
    CAMERA_NODE_CAN_STAND_POSITION(object)->y = current_y;
    CAMERA_NODE_CAN_STAND_POSITION(object)->z = position->z;
    collision_list_update_world(object);
    {
        s32 blocked;
        blocked = collision_list_find_touching_mask(0x1800, object) != 0;
        blocked = (u32)(blocked | -blocked) >> 31;
        if (blocked) {
            return 0;
        }
    }
    position->y = current_y;
    return 1;
}

/* --- 0x800914D8: step a position toward a target --- */

/*
 * vector_step_toward: step a position toward a target.
 *
 * Game: moves along the direction at rate, slowed (to no less than lbl_80348B88) inside
 *   distance_limit, snapping each axis as it passes.
 * In: current, target, rate, distance_limit.
 * Out: 1 when all three axes have arrived.
 * Side effects: writes current.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
#pragma STDC FP_CONTRACT ON /* skies: on */
int vector_step_toward(Vec3f *current, Vec3f *target, f32 rate, f32 distance_limit)
{
    Vec3f delta;
    f32 distance;
    f32 difference;
    int reached;

    delta.x = target->x - current->x;
    delta.y = target->y - current->y;
    delta.z = target->z - current->z;

    if (delta.x != 0.0f ||
        delta.y != 0.0f ||
        delta.z != 0.0f) {
        distance = math_signed_sqrt(delta.x * delta.x +
                               delta.y * delta.y +
                               delta.z * delta.z);
        distance /= distance_limit;
        if (1.0f > distance) {
            rate *= distance;
            if (0.2f > rate) {
                rate = 0.2f;
            }
        }

        vector_normalise(&delta);

        reached = 0;
        current->x += delta.x * rate;
        difference = target->x - current->x;
        if (0.0f >= difference * delta.x) {
            current->x = target->x;
            reached = 1;
        }

        current->y += delta.y * rate;
        difference = target->y - current->y;
        if (0.0f >= difference * delta.y) {
            current->y = target->y;
            reached += 1;
        }

        current->z += delta.z * rate;
        difference = target->z - current->z;
        if (0.0f >= difference * delta.z) {
            current->z = target->z;
            reached += 1;
        }

        return reached == 3;
    }

    current->x = target->x;
    current->y = target->y;
    current->z = target->z;
    return 1;
}

#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x800916A8: march a camera probe toward its target --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * camera_probe_march: march a camera probe toward its target.
 *
 * Game: walks from the probe's origin toward its target in up to six steps over the collision
 *   triangles, stopping where the ground ends or a wall is crossed.
 * In: out, segment (receives the wall edge crossed), context (origin, target at +0x24, owner at
 *   +0x20).
 * Out: 1 with the crossing point in out when a wall was met, else 0.
 * Side effects: writes out and segment.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 camera_probe_march(Vec3f *out, CameraProbeMarchSegment *segment, CameraProbeMarchContext *context)
{
    Vec3f position;
    Vec3f point;
    CameraProbeMarchCollision collision;
    f32 step_x;
    f32 step_y;
    f32 step_z;
    f32 one;
    f32 zero;
    f32 length;
    f32 dot;
    f32 dx;
    f32 dz;
    s32 count;
    s32 index;
    s32 hit;

    count = 6;
    step_x = (context->target_24.x - context->origin_00.x) / 6.0f;
    step_y = (context->target_24.y - context->origin_00.y) / 6.0f;
    step_z = (context->target_24.z - context->origin_00.z) / 6.0f;
    length = step_x * step_x + step_z * step_z;
    if (1.0f < length) {
        length = math_signed_sqrt(length);
        step_x /= length;
        step_y /= length;
        step_z /= length;
    }
    collision.owner_28 = context->owner_20;
    collision.second_2E = -1;
    collision.first_2C = -1;
    collision.mode_30 = 1;
    position.x = context->origin_00.x;
    point.x = context->origin_00.x;
    position.y = context->origin_00.y;
    point.y = context->origin_00.y;
    position.z = context->origin_00.z;
    point.z = context->origin_00.z;
    position.y = position.y + 1.0f;
    hit = ground_floor_position(&position, &collision);
    if (hit != 0 && (collision.flags & 0x1800) == 0x1800) {
        hit = 0;
    }
    if (hit != 0) {
        zero = 0.0f;
        one = 1.0f;
        do {
            index = triangle_move_crossing_with_slide(&point, &context->target_24, context, &collision);
            if (index < 0) {
                point.x = point.x + step_x;
                position.x = point.x;
                point.y = point.y + step_y;
                position.y = point.y;
                point.z = point.z + step_z;
                position.z = point.z;
            } else {
                triangle_edge_segment(segment, index, &collision);
                position.x = point.x + step_x;
                position.y = point.y + step_y;
                position.z = point.z + step_z;
            }
            dx = position.x - context->target_24.x;
        dz = position.z - context->target_24.z;
        dot = dx * step_x + dz * step_z;
            if (zero <= dot) {
                break;
            }
            collision.owner_28 = context->owner_20;
            collision.second_2E = -1;
            collision.first_2C = -1;
            position.y = position.y + one;
            hit = ground_floor_position(&position, &collision);
            if (hit != 0 && (collision.flags & 0x1800) == 0x1800) {
                hit = 0;
            }
            if (hit == 0) {
                break;
            }
        } while (--count > 0);
        if (count != 0 && index >= 0) {
            out->x = point.x;
            out->y = point.y;
            out->z = point.z;
            return 1;
        }
        return 0;
    }
    return 0;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8009194C: where a sideways probe meets a wall edge --- */

/*
 * camera_probe_wall_crossing: where a sideways probe meets a wall edge.
 *
 * Game: builds a horizontal line through the segment's start, at right angles to the direction
 *   from the reference (or the segment's end), nudged 4 units toward the wall, and intersects it
 *   with the wall edge.
 * In: out, segment, reference (or null), wall.
 * Out: 1 with the point in out when it lies on the edge, else 0.
 * Side effects: writes out.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
#pragma STDC FP_CONTRACT ON /* skies: on */
s32 camera_probe_wall_crossing(Vec3f *out, const CameraProbeMarchSegment *segment, const Vec3f *reference,
                const CameraProbeMarchSegment *wall)
{
    s32 hit = 0;
    Ray probe;
    Ray edge;
    Vec3f point;
    f32 x_term;
    f32 z_term;

    if (reference != 0) {
        probe.normal.x = segment->start.x - reference->x;
        probe.normal.y = 0.0f;
        probe.normal.z = segment->start.z - reference->z;
    } else {
        probe.normal.x = segment->start.x - segment->end.x;
        probe.normal.y = 0.0f;
        probe.normal.z = segment->start.z - segment->end.z;
    }

    probe.point.x = segment->start.x;
    probe.point.y = segment->start.y;
    probe.point.z = segment->start.z;
    matrix_transform_point(&probe.normal, &probe.normal, 0x4000);

    point.x = wall->start.x - probe.point.x;
    point.y = 0.0f;
    point.z = wall->start.z - probe.point.z;
    if (0.0f > point.x * probe.normal.x + point.z * probe.normal.z) {
        probe.normal.x = -probe.normal.x;
        probe.normal.z = -probe.normal.z;
    }

    vector_normalise(&probe.normal);
    probe.point.x = 4.0f * probe.normal.x + probe.point.x;
    probe.point.z = 4.0f * probe.normal.z + probe.point.z;

    edge.normal.x = wall->start.x - wall->end.x;
    edge.normal.y = wall->start.y - wall->end.y;
    edge.normal.z = wall->start.z - wall->end.z;
    edge.point.x = wall->end.x;
    edge.point.y = wall->end.y;
    edge.point.z = wall->end.z;

    if (geometry_parallel_planes_distance(&edge, &probe, &point) == 0.0f) {
        x_term = (wall->start.x - point.x) * (edge.point.x - point.x);
        z_term = (wall->start.z - point.z) * (edge.point.z - point.z);
        if (0.0f >= x_term + z_term) {
            out->x = point.x;
            hit = 1;
            out->y = point.y;
            out->z = point.z;
        }
    }

    return hit;
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x80091B4C: sample the ground along a probe's path --- */

/*
 * camera_probe_sample_heights: sample the ground along a probe's path.
 *
 * Game: steps a position by its velocity count times, asks the ground heights at each stop and
 *   bends the vertical speed to stay above the floor (or under a ceiling flagged 0x400).
 * In: count, position, velocity, results (0x24 bytes each).
 * Out: none.
 * Side effects: writes position, velocity->y and the results.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
#pragma STDC FP_CONTRACT ON /* skies: on */
void camera_probe_sample_heights(s32 count, Vec3f *position,
                 Vec3f *velocity,
                 CameraProbeSampleHeightsResult *results) {
    Vec3f *current = position;
    Vec3f *step = velocity;
    s32 remaining;
    CameraProbeSampleHeightsResult *output;
    f32 time_step;
    f32 time;

    output = results;
    remaining = count;
    time = 1.0f;
    time_step = time;

    do {
        f32 y;

        output->x = current->x += step->x;
        y = output->y = current->y + step->y * time;
        output->z = current->z += step->z;

        ground_heights_above_below(0, output, 1);
        if (camera_probe_height_valid(output) != 0) {
            if (output->upper_valid != 0 &&
                (output->upper_flags & 0x400) != 0) {
                y = output->upper;
            } else {
                f32 lower = 9.0f + output->upper;

                if (y < lower) {
                    y = lower;
                    if (output->lower_valid != 0 &&
                        (output->lower_flags & 0x400) != 0 &&
                        lower > output->lower) {
                        y = output->lower;
                    }
                }
            }
            step->y = (y - current->y) / time;
        } else {
            output->upper_valid = 0;
        }

        time += time_step;
        output->y = y;
        output++;
    } while (--remaining > 0);
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x80091CBC: step the camera probe toward a target through the collision surfaces --- */

#define CAMERA_PROBE_STEP_TOWARD_POSITION(resource) ((Vec3f *)HOST((resource)->position))

#define CAMERA_PROBE_STEP_TOWARD_MARKER(object) ((CollisionResource *)HOST((object)->resource_128))

/*
 * Departure from the decomp: the camera's collision probe is a collision volume
 * list (collision_list_new_sphere), which keeps its retail layout (collision_list_update_world, collision_list_new_box), so its
 * position word (+0x18) is a guest address (guest.h), read through HOST(); the match
 * context collision_match_context keeps its retail layout (collision_lists_touch), so the matched volumes at
 * +0x10 and +0x1C are guest addresses, read through HOST(). The overlap test keeps
 * collision_list_find_touching_mask's result as a truth value instead of truncating the host pointer to 32
 * bits. The camera state field_camera_state keeps its retail layout (camera_state.h), so the
 * probe is its marker list at +0x128, a guest address read through HOST(); the decomp's
 * 8-byte pointer there moved the results at +0x1C8 to host +0x1CC.
 * The SDK's atan2 is declared with the double parameters the bridge defines
 * (decision 0013).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Builds the step direction from the rotation and yaw delta, walks the probe forward
 * through the ground hits (ground_heights_above_below, camera_probe_height_valid) until a surface blocks or the
 * probe overlaps a 0x1800 object (collision_list_find_touching_mask), pulls back along the overlap
 * separation (volume_push_out) in the valid case, and converges the angle toward the
 * target. Returns the resolved value.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* atan2-style pitch converted to angle units. */
static inline s32 pitch_units(f32 y, f32 x)
{
    f32 angle = (f32)fn_802629B0(y, x);

    return (s32)(10430.381f * angle);
}

/* angle_ease_toward's angle approach (same camera unit), inlined. */
static inline s32 approach_angle(s32 target, s32 current, f32 step)
{
    s32 difference;

    difference = (u16)(target + (0x8000 - (u16)current)) - 0x8000;
    if (difference == 0) {
        return target;
    }
    target = current + (s32)math_round_away_from_zero((f32)difference / step);
    return target;
}

static inline u32 collides(int mask_wide, CollisionResource *resource)
{
    u16 mask = (u16)mask_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 hit = collision_list_find_touching_mask(mask, resource) != 0;

    return (hit | -hit) >> 31;
}
static inline s32 resource_blocked(CollisionResource *resource)
{
    collision_list_update_world(resource);
    return collides(0x1800, resource);
}

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
f32 camera_probe_step_toward(s32 rotation[3], s32 yaw_delta, const Vec3f *target,
                 CameraProbeStepTowardObject *object)
{
    Hit24 probe[2];
    CameraProbeMarchSegment segment_a;
    CameraProbeMarchSegment segment_b;
    CameraProbeMarchSegment segment_c;
    Vec3f reference[2];
    Vec3f velocity;
    Vec3f current;
    Vec3f path_a;
    Vec3f path_b;
    Vec3f path_c;
    Vec3f result_a;
    Vec3f result_b;
    s32 sample;
    Hit24 *hit;
    CollisionResource *resource;
    f32 radius;
    f32 horizontal;
    f32 step_squared;
    f32 total_squared;
    f32 step_length;
    f32 selected_y;
    f32 vertical;
    f32 delta_x;
    f32 delta_z;
    s32 base_angle;
    s32 value; /* pitch in angle units, later the collision flag */
    s32 mask;

    delta_x = target->x - object->position_F0.x;
    delta_z = target->z - object->position_F0.z;
    vertical = target->y - object->position_F0.y;
    horizontal = math_signed_sqrt(delta_x * delta_x + delta_z * delta_z);
    value = pitch_units(-vertical, horizontal);
    base_angle = approach_angle(object->angle_104, value, 5.0f);

    radius = object->radius_D0 * angle_cosine_16bit(base_angle);
    rotation[1] += yaw_delta;
    if (radius > horizontal) {
        f32 limit = 2.0f + horizontal;
        if (radius > limit) {
            radius = limit;
            vertical = -limit * render_math_angle_function(base_angle);
        }

        current.x = 0.0f;
        current.y = vertical;
        current.z = radius;
        matrix_transform_point(&current, &current, rotation[1]);
        object->hits_1C8[0].position.x = object->position_F0.x + current.x;
        object->hits_1C8[0].position.y = object->position_F0.y + current.y;
        object->hits_1C8[0].position.z = object->position_F0.z + current.z;
        CAMERA_PROBE_STEP_TOWARD_POSITION(CAMERA_PROBE_STEP_TOWARD_MARKER(object))->x = object->hits_1C8[0].position.x;
        CAMERA_PROBE_STEP_TOWARD_POSITION(CAMERA_PROBE_STEP_TOWARD_MARKER(object))->y = object->hits_1C8[0].position.y;
        CAMERA_PROBE_STEP_TOWARD_POSITION(CAMERA_PROBE_STEP_TOWARD_MARKER(object))->z = object->hits_1C8[0].position.z;
        ground_heights_above_below(0, &object->hits_1C8[0], 1);
        if (camera_probe_height_valid(&object->hits_1C8[0]) == 0 ||
            resource_blocked(CAMERA_PROBE_STEP_TOWARD_MARKER(object))) {
            radius = horizontal;
        }
    } else {
        vertical = -object->radius_D0 * angle_sine_16bit(base_angle);
    }

    radius /= 6.0f;
    current.x = 0.0f;
    current.y = vertical / 6.0f;
    current.z = radius;
    matrix_transform_point(&current, &current, rotation[1]);

    velocity.x = object->position_F0.x;
    velocity.y = object->position_F0.y;
    velocity.z = object->position_F0.z;
    camera_probe_sample_heights(6, &velocity, &current, object->hits_1C8);

    resource = CAMERA_PROBE_STEP_TOWARD_MARKER(object);
    hit = &object->hits_1C8[0];
    sample = 1;
    do {
        CAMERA_PROBE_STEP_TOWARD_POSITION(resource)->x = hit[1].position.x;
        CAMERA_PROBE_STEP_TOWARD_POSITION(resource)->y = hit[1].position.y;
        CAMERA_PROBE_STEP_TOWARD_POSITION(resource)->z = hit[1].position.z;
        collision_list_update_world(resource);
        value = collides(0x1A00, resource);
        if (hit[1].upper_valid == 0 || value != 0) {
            break;
        }
        sample++;
        hit++;
    } while (sample < 6);

    CAMERA_PROBE_STEP_TOWARD_POSITION(resource)->x = hit->position.x;
    CAMERA_PROBE_STEP_TOWARD_POSITION(resource)->y = hit->position.y;
    CAMERA_PROBE_STEP_TOWARD_POSITION(resource)->z = hit->position.z;
    collision_list_update_world(resource);
    value = collides(0x1800, resource);
    step_length = radius * (f32)sample;

    if (value != 0) {
        if (hit->upper_valid != 0 && value != 0) {
            f32 distance_squared;
            volume_push_out(&path_a, HOST(collision_match_context.left_node_10),
                       HOST(collision_match_context.right_node_1C));
            delta_x = CAMERA_PROBE_STEP_TOWARD_POSITION(resource)->x + path_a.x - object->position_F0.x;
            delta_z = CAMERA_PROBE_STEP_TOWARD_POSITION(resource)->z + path_a.z - object->position_F0.z;
            distance_squared = delta_x * delta_x + delta_z * delta_z;
            if (distance_squared < step_length * step_length) {
                f32 actual = math_signed_sqrt(distance_squared);
                f32 scale = actual / 6.0f;
                step_length = actual;
                current.x = scale * current.x / radius;
                current.y = scale * current.y / radius;
                current.z = scale * current.z / radius;
                radius = scale;
                hit->position.x =
                    object->position_F0.x + 6.0f * current.x;
                hit->position.y =
                    object->position_F0.y + 6.0f * current.y;
                hit->position.z =
                    object->position_F0.z + 6.0f * current.z;
                ground_heights_above_below(0, hit, 1);
                hit->upper_valid = camera_probe_height_valid(hit);
                value = 0;
            }
        }
        if (value != 0 && sample > 1) {
        do {
            hit--;
            CAMERA_PROBE_STEP_TOWARD_POSITION(resource)->x = hit->position.x;
            CAMERA_PROBE_STEP_TOWARD_POSITION(resource)->y = hit->position.y;
            CAMERA_PROBE_STEP_TOWARD_POSITION(resource)->z = hit->position.z;
            collision_list_update_world(resource);
            value = collides(0x1800, resource);
            sample--;
        } while (sample > 1 && value != 0);
        step_length = radius * (f32)sample;
        }
    }

    current.x = 6.0f * current.x / radius;
    current.y = 6.0f * current.y / radius;
    current.z = 6.0f * current.z / radius;

    hit[1].position.x = hit->position.x + current.x;
    hit[1].position.y = hit->position.y + current.y;
    hit[1].position.z = hit->position.z + current.z;
    ground_heights_above_below(0, &hit[1], 1);
    if (camera_probe_height_valid(&hit[1]) == 0) {
        hit[1].upper_valid = 0;
    }

    matrix_transform_point(&current, &current, 0x4000);
    current.x *= 2.0f;
    current.z *= 2.0f;

    hit[2].position.x = hit->position.x + current.x;
    hit[2].position.y = hit->position.y;
    hit[2].position.z = hit->position.z + current.z;
    ground_heights_above_below(0, &hit[2], 1);
    if (camera_probe_height_valid(&hit[2]) == 0) {
        hit[2].upper_valid = 0;
    }

    hit[3].position.x = hit->position.x - current.x;
    hit[3].position.y = hit->position.y;
    hit[3].position.z = hit->position.z - current.z;
    ground_heights_above_below(0, &hit[3], 1);
    if (camera_probe_height_valid(&hit[3]) == 0) {
        hit[3].upper_valid = 0;
    }

    if (hit->upper_valid != 0) {
    mask = 0;
    if (hit[1].upper_valid == 0 &&
        camera_probe_march(&path_a, &segment_a, hit) != 0) {
        mask = 1;
    }

    probe[0] = *hit;
    if (hit[2].upper_valid == 0) {
        probe[1].position.x = hit[2].position.x;
        probe[1].position.y = hit[2].position.y;
        probe[1].position.z = hit[2].position.z;
        if (camera_probe_march(&path_b, &segment_b, probe) != 0) {
            mask |= 2;
        }
    }
    if (hit[3].upper_valid == 0) {
        probe[1].position.x = hit[3].position.x;
        probe[1].position.y = hit[3].position.y;
        probe[1].position.z = hit[3].position.z;
        if (camera_probe_march(&path_c, &segment_c, probe) != 0) {
            mask |= 4;
        }
    }

    reference[0].x = object->position_F0.x;
    reference[0].y = object->position_F0.y;
    reference[0].z = object->position_F0.z;
    reference[1].x = hit->position.x;
    selected_y = hit->position.y;
    reference[1].y = selected_y;
    reference[1].z = hit->position.z;

    switch (mask) {
    case 0:
        break;
    case 1:
        if (camera_probe_wall_crossing(&result_a, &segment_a.start, 0, reference) != 0) {
            f32 dx = result_a.x - reference[0].x;
            f32 dz = result_a.z - reference[0].z;
            selected_y = result_a.y;
            step_length = math_signed_sqrt(dx * dx + dz * dz);
        }
        break;
    case 2:
        if (camera_probe_wall_crossing(&result_a, &segment_b.start, 0, reference) != 0) {
            f32 dx = result_a.x - reference[0].x;
            f32 dz = result_a.z - reference[0].z;
            selected_y = result_a.y;
            step_length = math_signed_sqrt(dx * dx + dz * dz);
        }
        break;
    case 3:
        if (camera_probe_wall_crossing(&result_a, &path_a, &path_b, reference) != 0) {
            f32 dx = result_a.x - reference[0].x;
            f32 dz = result_a.z - reference[0].z;
            selected_y = result_a.y;
            step_length = math_signed_sqrt(dx * dx + dz * dz);
        }
        break;
    case 4:
        if (camera_probe_wall_crossing(&result_b, &segment_c.start, 0, reference) != 0) {
            f32 dx = result_b.x - reference[0].x;
            f32 dz = result_b.z - reference[0].z;
            selected_y = result_b.y;
            step_length = math_signed_sqrt(dx * dx + dz * dz);
        }
        break;
    case 5:
        if (camera_probe_wall_crossing(&result_b, &path_a, &path_c, reference) != 0) {
            f32 dx = result_b.x - reference[0].x;
            f32 dz = result_b.z - reference[0].z;
            selected_y = result_b.y;
            step_length = math_signed_sqrt(dx * dx + dz * dz);
        }
        break;
    case 6:
    {
        s32 first = camera_probe_wall_crossing(&result_a, &segment_b.start, 0, reference);
        s32 second = camera_probe_wall_crossing(&result_b, &segment_c.start, 0, reference);
        if (first != 0 && second != 0) {
            f32 adx;
            f32 bdx;
            f32 bdz;
            f32 adz;
            f32 first_distance;
            f32 second_distance;
            adx = result_a.x - reference[0].x;
            adz = result_a.z - reference[0].z;
            bdx = result_b.x - reference[0].x;
            bdz = result_b.z - reference[0].z;
            first_distance = adx * adx + adz * adz;
            second_distance = bdx * bdx + bdz * bdz;
            if (first_distance > second_distance) {
                first_distance = second_distance;
                selected_y = result_b.y;
            } else {
                selected_y = result_a.y;
            }
            step_length = math_signed_sqrt(first_distance);
        } else if (first != 0) {
            f32 dx = result_a.x - reference[0].x;
            f32 dz = result_a.z - reference[0].z;
            selected_y = result_a.y;
            step_length = math_signed_sqrt(dx * dx + dz * dz);
        } else if (second != 0) {
            f32 dx = result_b.x - reference[0].x;
            f32 dz = result_b.z - reference[0].z;
            selected_y = result_b.y;
            step_length = math_signed_sqrt(dx * dx + dz * dz);
        }
        break;
    }
    case 7:
    {
        s32 first = camera_probe_wall_crossing(&result_a, &path_a, &path_b, reference);
        s32 second = camera_probe_wall_crossing(&result_b, &path_a, &path_c, reference);
        if (first != 0 && second != 0) {
            f32 adx;
            f32 bdx;
            f32 bdz;
            f32 adz;
            f32 first_distance;
            f32 second_distance;
            adx = result_a.x - reference[0].x;
            adz = result_a.z - reference[0].z;
            bdx = result_b.x - reference[0].x;
            bdz = result_b.z - reference[0].z;
            first_distance = adx * adx + adz * adz;
            second_distance = bdx * bdx + bdz * bdz;
            if (first_distance > second_distance) {
                first_distance = second_distance;
                selected_y = result_b.y;
            } else {
                selected_y = result_a.y;
            }
            step_length = math_signed_sqrt(first_distance);
        } else if (first != 0) {
            f32 dx = result_a.x - reference[0].x;
            f32 dz = result_a.z - reference[0].z;
            selected_y = result_a.y;
            step_length = math_signed_sqrt(dx * dx + dz * dz);
        } else if (second != 0) {
            f32 dx = result_b.x - reference[0].x;
            f32 dz = result_b.z - reference[0].z;
            selected_y = result_b.y;
            step_length = math_signed_sqrt(dx * dx + dz * dz);
        }
        break;
    }
    }
    vertical = object->position_F0.y - selected_y;
    } else {
        vertical = object->position_F0.y - hit->position.y;
    }

    step_squared = step_length * step_length;
    total_squared = step_squared + vertical * vertical;
    if (total_squared < 144.0f) {
        f32 minimum = 0.5f *
                      math_signed_sqrt(144.0f - step_squared);
        if (minimum > -vertical) {
            vertical = -minimum;
            total_squared = minimum * minimum + step_squared;
        }
    }
    rotation[0] = pitch_units(vertical, step_length);
    return math_signed_sqrt(total_squared);
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x80092878: resolve the camera probe against the collision surfaces --- */

#define CAMERA_PROBE_RESOLVE_POSITION(resource) ((Vec3f *)HOST((resource)->position))

#define CAMERA_PROBE_RESOLVE_MARKER(object) ((CollisionResource *)HOST((object)->resource_128))

/*
 * Departure from the decomp: the camera's collision probe is a collision volume list
 * (collision_list_new_sphere), which keeps its retail layout (collision_list_update_world, collision_list_new_box), so its
 * position word (+0x18) is a guest address (guest.h), read through HOST(); the match
 * context collision_match_context keeps its retail layout (collision_lists_touch), so the matched volumes at
 * +0x10 and +0x1C are guest addresses, read through HOST(). collision_list_find_touching_mask returns the
 * overlapping list (a pointer; the decomp declared s32), and the overlap test keeps it
 * as a truth value instead of truncating the host pointer to 32 bits. The camera state
 * field_camera_state keeps its retail layout (camera_state.h), so the probe is its marker
 * list at +0x128, a guest address read through HOST(); the decomp's 8-byte pointer
 * there moved the results at +0x1C8 to host +0x1CC.
 * The SDK's atan2 is declared with the double parameters the bridge defines
 * (decision 0013).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Converts the pitch to angle units, builds the probe's forward and side vectors,
 * switches on the hit mask over the surface pair's cases (accepting a surface only
 * when 0.0f >= side . current on all four side tests), moves the probe and tests it
 * against 0x1800 objects (collision_list_find_touching_mask), pulling back along the overlap separation
 * (volume_push_out), resolves the output position with the angle approach and copies the
 * two 0x24-byte hit records.
 */

/* angle_ease_toward's angle approach (same camera unit), inlined. */

static inline u32 camera_probe_resolve_collides(CollisionResource *resource)
{
    u32 result = ((CollisionResource * (*)(s32, CollisionResource *))collision_list_find_touching_mask)(0x1800, resource) != 0;

    return (result | -result) >> 31;
}

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
f32 camera_probe_resolve(s32 rotation[3], s32 yaw_delta, const Vec3f *target,
                 CameraProbeStepTowardObject *object)
{
    Vec3f velocity;
    Vec3f current;
    Vec3f path_a;
    Hit24 *hit;
    CollisionResource *resource;
    f32 step_length;
    f32 horizontal;
    f32 radius;
    f32 radius_squared;
    f32 vertical;
    f32 total_squared;
    f32 angle;
    f32 delta_x;
    f32 delta_y;
    f32 delta_z;
    s32 base_angle;
    s32 value; /* pitch in angle units, later the collision flag */
    s32 sample;
    s32 mask;

    delta_x = target->x - object->position_F0.x;
    delta_z = target->z - object->position_F0.z;
    delta_y = target->y - object->position_F0.y;
    horizontal = math_signed_sqrt(delta_x * delta_x + delta_z * delta_z);
    angle = (f32)fn_802629B0(-delta_y, horizontal);
    value = (s32)(10430.381f * angle);
    base_angle = approach_angle(object->angle_104, value, 5.0f);

    radius = object->radius_D0 * angle_cosine_16bit(base_angle);
    {
        f32 limit = 2.0f + horizontal;
        if (radius > limit) {
            radius = limit;
            vertical = -limit * render_math_angle_function(base_angle);
        } else {
            vertical = -object->radius_D0 * angle_sine_16bit(base_angle);
        }
    }

    step_length = radius / 6.0f;
    current.x = 0.0f;
    current.y = vertical / 6.0f;
    current.z = step_length;
    rotation[1] += yaw_delta;
    matrix_transform_point(&current, &current, rotation[1]);

    velocity.x = object->position_F0.x;
    velocity.y = object->position_F0.y;
    velocity.z = object->position_F0.z;
    camera_probe_sample_heights(6, &velocity, &current, object->hits_1C8);

    resource = CAMERA_PROBE_RESOLVE_MARKER(object);
    hit = &object->hits_1C8[5];
    CAMERA_PROBE_RESOLVE_POSITION(resource)->x = hit->position.x;
    CAMERA_PROBE_RESOLVE_POSITION(resource)->y = hit->position.y;
    CAMERA_PROBE_RESOLVE_POSITION(resource)->z = hit->position.z;
    collision_list_update_world(resource);
    value = camera_probe_resolve_collides(resource);

    if (hit->upper_valid == 0 || value != 0) {
        if (hit->upper_valid != 0 && value != 0) {
            f32 distance_squared;
            volume_push_out(&path_a, HOST(collision_match_context.left_node_10),
                       HOST(collision_match_context.right_node_1C));
            horizontal =
                CAMERA_PROBE_RESOLVE_POSITION(resource)->x + path_a.x - object->position_F0.x;
            distance_squared =
                CAMERA_PROBE_RESOLVE_POSITION(resource)->z + path_a.z - object->position_F0.z;
            distance_squared = horizontal * horizontal +
                               distance_squared * distance_squared;
            if (distance_squared < radius * radius) {
                f32 actual = math_signed_sqrt(distance_squared);
                f32 scale = actual / 6.0f;
                current.x = scale * current.x / step_length;
                current.y = scale * current.y / step_length;
                current.z = scale * current.z / step_length;
                radius = actual;
                step_length = scale;
                hit->position.x =
                    object->position_F0.x + 6.0f * current.x;
                hit->position.y =
                    object->position_F0.y + 6.0f * current.y;
                hit->position.z =
                    object->position_F0.z + 6.0f * current.z;
                ground_heights_above_below(0, hit, 1);
                hit->upper_valid = camera_probe_height_valid(hit);
                CAMERA_PROBE_RESOLVE_POSITION(resource)->x = hit->position.x;
                CAMERA_PROBE_RESOLVE_POSITION(resource)->y = hit->position.y;
                CAMERA_PROBE_RESOLVE_POSITION(resource)->z = hit->position.z;
                collision_list_update_world(resource);
                value = camera_probe_resolve_collides(resource);
            }
        } else if (radius > horizontal) {
            current.y /= step_length;
            if (yaw_delta == 0) {
                hit->position.x = target->x;
                hit->position.y = velocity.y + 6.0f * current.y *
                                                      horizontal / radius;
                hit->position.z = target->z;
            } else {
                hit->position.x = target->x - object->position_F0.x;
                hit->position.y = velocity.y + 6.0f * current.y *
                                                      horizontal / radius;
                hit->position.z = target->z - object->position_F0.z;
                matrix_transform_point(&hit->position, &hit->position, -yaw_delta);
                hit->position.x += object->position_F0.x;
                hit->position.z += object->position_F0.z;
            }
            ground_heights_above_below(0, hit, 1);
            if (camera_probe_height_valid(hit) == 0) {
                hit->upper_valid = 0;
                radius = horizontal;
                step_length = horizontal / 6.0f;
            }
            CAMERA_PROBE_RESOLVE_POSITION(resource)->x = hit->position.x;
            CAMERA_PROBE_RESOLVE_POSITION(resource)->y = hit->position.y;
            CAMERA_PROBE_RESOLVE_POSITION(resource)->z = hit->position.z;
            collision_list_update_world(resource);
            value = camera_probe_resolve_collides(resource);
        }

        if (hit->upper_valid == 0 || value != 0) {
            sample = 5;
            do {
                hit--;
                CAMERA_PROBE_RESOLVE_POSITION(resource)->x = hit->position.x;
                CAMERA_PROBE_RESOLVE_POSITION(resource)->y = hit->position.y;
                CAMERA_PROBE_RESOLVE_POSITION(resource)->z = hit->position.z;
                collision_list_update_world(resource);
                value = camera_probe_resolve_collides(resource);
                sample--;
            } while (sample > 0 &&
                     (hit->upper_valid == 0 || value != 0));
            {
                f32 dx = hit->position.x - object->position_F0.x;
                f32 dz = hit->position.z - object->position_F0.z;
                radius = math_signed_sqrt(dx * dx + dz * dz);
            }
        }
    }

    current.x = 6.0f * current.x / step_length;
    current.y = 6.0f * current.y / step_length;
    current.z = 6.0f * current.z / step_length;

    hit[1].position.x = hit->position.x + current.x;
    hit[1].position.y = hit->position.y + current.y;
    hit[1].position.z = hit->position.z + current.z;
    ground_heights_above_below(0, &hit[1], 1);
    if (camera_probe_height_valid(&hit[1]) == 0) {
        hit[1].upper_valid = 0;
    }

    matrix_transform_point(&current, &current, 0x4000);
    current.x *= 2.0f;
    current.z *= 2.0f;

    hit[2].position.x = hit->position.x + current.x;
    hit[2].position.y = hit->position.y;
    hit[2].position.z = hit->position.z + current.z;
    ground_heights_above_below(0, &hit[2], 1);
    if (camera_probe_height_valid(&hit[2]) == 0) {
        hit[2].upper_valid = 0;
    }

    hit[3].position.x = hit->position.x - current.x;
    hit[3].position.y = hit->position.y;
    hit[3].position.z = hit->position.z - current.z;
    ground_heights_above_below(0, &hit[3], 1);
    if (camera_probe_height_valid(&hit[3]) == 0) {
        hit[3].upper_valid = 0;
    }

    if (hit->upper_valid != 0) {
        Vec3f path_b;
        Vec3f path_c;
        Vec3f result_a;
        Vec3f result_b;
        CameraProbeMarchSegment segment_a;
        CameraProbeMarchSegment segment_b;
        CameraProbeMarchSegment segment_c;
        Vec3f reference[2];
        Hit24 copied[2];
        f32 side_x;
        f32 side_z;
        mask = 0;
        if (hit[1].upper_valid == 0 &&
            camera_probe_march(&path_a, &segment_a, hit) != 0) {
            mask = 1;
        }

        copied[0] = *hit;
        if (hit[2].upper_valid == 0) {
            copied[1].position.x = hit[2].position.x;
            copied[1].position.y = hit[2].position.y;
            copied[1].position.z = hit[2].position.z;
            if (camera_probe_march(&path_b, &segment_b, copied) != 0) {
                mask |= 2;
            }
        }
        if (hit[3].upper_valid == 0) {
            copied[1].position.x = hit[3].position.x;
            copied[1].position.y = hit[3].position.y;
            copied[1].position.z = hit[3].position.z;
            if (camera_probe_march(&path_c, &segment_c, copied) != 0) {
                mask |= 4;
            }
        }

        vertical = hit->position.y;

        switch (mask) {
        case 0:
            break;
        case 1:
            reference[0].x = object->position_F0.x;
            reference[0].y = object->position_F0.y;
            reference[0].z = object->position_F0.z;
            reference[1].x = hit->position.x;
            reference[1].y = hit->position.y;
            reference[1].z = hit->position.z;
            if (camera_probe_wall_crossing(&result_a, &segment_a.start, 0, reference) != 0) {
                f32 dx = result_a.x - object->position_F0.x;
                f32 dz = result_a.z - object->position_F0.z;
                vertical = result_a.y;
                radius = math_signed_sqrt(dx * dx + dz * dz);
            }
            break;
        case 2:
            reference[0].x = hit[3].position.x;
            reference[0].y = hit[3].position.y;
            reference[0].z = hit[3].position.z;
            reference[1].x = hit[2].position.x;
            reference[1].y = hit[2].position.y;
            reference[1].z = hit[2].position.z;
            if (camera_probe_wall_crossing(&result_a, &segment_b.start, 0, reference) != 0) {
                side_x = reference[0].x - result_a.x;
                side_z = reference[0].z - result_a.z;
                current.x = hit->position.x - result_a.x;
                current.z = hit->position.z - result_a.z;
                if (0.0f >= side_x * current.x + side_z * current.z) {
                    rotation[1] = angle_yaw_of_xz(object->position_F0.x - result_a.x,
                                              object->position_F0.z - result_a.z);
                }
            }
            break;
        case 3:
            reference[0].x = hit[3].position.x;
            reference[0].y = hit[3].position.y;
            reference[0].z = hit[3].position.z;
            reference[1].x = hit[2].position.x;
            reference[1].y = hit[2].position.y;
            reference[1].z = hit[2].position.z;
            if (camera_probe_wall_crossing(&result_a, &path_a, &path_b, reference) != 0) {
                side_x = hit->position.x - result_a.x;
                side_z = hit->position.z - result_a.z;
                current.x = reference[0].x - result_a.x;
                current.z = reference[0].z - result_a.z;
                if (0.0f >= side_x * current.x + side_z * current.z) {
                    rotation[1] = angle_yaw_of_xz(object->position_F0.x - result_a.x,
                                              object->position_F0.z - result_a.z);
                }
            }
            reference[0].x = object->position_F0.x;
            reference[0].y = object->position_F0.y;
            reference[0].z = object->position_F0.z;
            reference[1].x = hit->position.x;
            reference[1].y = hit->position.y;
            reference[1].z = hit->position.z;
            if (camera_probe_wall_crossing(&result_a, &segment_a.start, 0, reference) != 0) {
                f32 dx = result_a.x - object->position_F0.x;
                f32 dz = result_a.z - object->position_F0.z;
                vertical = result_a.y;
                radius = math_signed_sqrt(dx * dx + dz * dz);
            }
            break;
        case 4:
            reference[0].x = hit[2].position.x;
            reference[0].y = hit[2].position.y;
            reference[0].z = hit[2].position.z;
            reference[1].x = hit[3].position.x;
            reference[1].y = hit[3].position.y;
            reference[1].z = hit[3].position.z;
            if (camera_probe_wall_crossing(&result_b, &segment_c.start, 0, reference) != 0) {
                side_x = reference[0].x - result_b.x;
                side_z = reference[0].z - result_b.z;
                current.x = hit->position.x - result_b.x;
                current.z = hit->position.z - result_b.z;
                if (0.0f >= side_x * current.x + side_z * current.z) {
                    rotation[1] = angle_yaw_of_xz(object->position_F0.x - result_b.x,
                                              object->position_F0.z - result_b.z);
                }
            }
            break;
        case 5:
            reference[0].x = hit[2].position.x;
            reference[0].y = hit[2].position.y;
            reference[0].z = hit[2].position.z;
            reference[1].x = hit[3].position.x;
            reference[1].y = hit[3].position.y;
            reference[1].z = hit[3].position.z;
            if (camera_probe_wall_crossing(&result_b, &path_a, &path_c, reference) != 0) {
                side_x = hit->position.x - result_b.x;
                side_z = hit->position.z - result_b.z;
                current.x = reference[0].x - result_b.x;
                current.z = reference[0].z - result_b.z;
                if (0.0f >= side_x * current.x + side_z * current.z) {
                    rotation[1] = angle_yaw_of_xz(object->position_F0.x - result_b.x,
                                              object->position_F0.z - result_b.z);
                }
            }
            reference[0].x = object->position_F0.x;
            reference[0].y = object->position_F0.y;
            reference[0].z = object->position_F0.z;
            reference[1].x = hit->position.x;
            reference[1].y = hit->position.y;
            reference[1].z = hit->position.z;
            if (camera_probe_wall_crossing(&result_a, &segment_a.start, 0, reference) != 0) {
                f32 dx = result_a.x - object->position_F0.x;
                f32 dz = result_a.z - object->position_F0.z;
                vertical = result_a.y;
                radius = math_signed_sqrt(dx * dx + dz * dz);
            }
            break;
        case 6:
            path_b.x = (path_b.x + path_c.x) / 2.0f;
            path_b.z = (path_b.z + path_c.z) / 2.0f;
            rotation[1] = angle_yaw_of_xz(object->position_F0.x - path_b.x,
                                      object->position_F0.z - path_b.z);
            vertical = hit->position.y;
            break;
        case 7:
        {
            s32 first;
            s32 second;
            reference[0].x = object->position_F0.x;
            reference[0].y = object->position_F0.y;
            reference[0].z = object->position_F0.z;
            reference[1].x = hit->position.x;
            reference[1].y = hit->position.y;
            reference[1].z = hit->position.z;
            first = camera_probe_wall_crossing(&result_a, &path_a, &path_b, reference);
            second = camera_probe_wall_crossing(&result_b, &path_a, &path_c, reference);
            if (first != 0 && second != 0) {
                f32 adx;
                f32 bdx;
                f32 bdz;
                f32 adz;
                f32 first_distance;
                f32 second_distance;
                adx = result_a.x - object->position_F0.x;
                adz = result_a.z - object->position_F0.z;
                bdx = result_b.x - object->position_F0.x;
                bdz = result_b.z - object->position_F0.z;
                first_distance = adx * adx + adz * adz;
                second_distance = bdx * bdx + bdz * bdz;
                if (first_distance > second_distance) {
                    first_distance = second_distance;
                    vertical = result_b.y;
                } else {
                    vertical = result_a.y;
                }
                radius = math_signed_sqrt(first_distance);
            } else if (first != 0) {
                f32 dx = result_a.x - object->position_F0.x;
                f32 dz = result_a.z - object->position_F0.z;
                vertical = result_a.y;
                radius = math_signed_sqrt(dx * dx + dz * dz);
            } else if (second != 0) {
                f32 dx = result_b.x - object->position_F0.x;
                f32 dz = result_b.z - object->position_F0.z;
                vertical = result_b.y;
                radius = math_signed_sqrt(dx * dx + dz * dz);
            }
            break;
        }
        }
        vertical = object->position_F0.y - vertical;
    } else {
        vertical = object->position_F0.y - hit->position.y;
    }

    radius_squared = radius * radius;
    total_squared = radius_squared + vertical * vertical;
    if (total_squared < 144.0f) {
        f32 minimum = 0.5f *
                      math_signed_sqrt(144.0f - radius_squared);
        if (minimum > -vertical) {
            vertical = -minimum;
            total_squared = minimum * minimum + radius_squared;
        }
    }
    angle = (f32)fn_802629B0(vertical, radius);
    rotation[0] = (s32)(10430.381f * angle);
    return math_signed_sqrt(total_squared);
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x80093668: steer the camera around colliding objects beside its path --- */

#define CAMERA_STEER_AROUND_OBJECTS_POSITION(resource) ((Vec3f *)HOST((resource)->position_18))

#define COLLISION_CONTEXT ((CollisionMatchContext *)((u8 *)&collision_match_context))

/*
 * Departure from the decomp: the camera's collision probe is a collision volume list
 * (collision_list_new_sphere), which keeps its retail layout (collision_list_update_world, collision_list_new_box), so its
 * position word (+0x18) is a guest address (guest.h), read through HOST(); the match
 * context collision_match_context keeps its retail layout (collision_lists_touch), so the matched volumes at
 * +0x10 and +0x1C are guest addresses, read through HOST(). The overlap test keeps
 * collision_list_find_touching_mask's result as a truth value instead of truncating the host pointer to 32
 * bits. The camera state field_camera_state keeps its retail layout (camera_state.h), so the
 * probe is its marker list at +0x128, a guest address read through HOST(); the decomp's
 * 8-byte pointer there moved the results at +0x1C8 to host +0x1CC.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Computes the horizontal direction from the object to the point (optionally rotated
 * by the angle), builds a side vector and steps; for two sample pairs either side of
 * the path it moves the collision probe there and tests it (collision_list_update_world,
 * collision_list_find_touching_mask). On a hit it measures the wrapped angle between the object-to-probe
 * direction and that direction corrected by the separation (volume_push_out), keeping the
 * largest. Returns the angle plus that deviation.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
static inline s32 abs_angle(s32 angle)
{
    if (angle < 0) {
        angle = -angle;
    }
    return angle;
}

static inline int camera_steer_around_objects_collides(CollisionObject *resource)
{
    u32 hit = collision_list_find_touching_mask(0x1800, resource) != 0;

    return (hit | -hit) >> 31;
}

s32 camera_steer_around_objects(s32 unused, s32 transform, const Vec3f *point, CameraSteerAroundObjectsObject *object)
{
    s32 index;
    Vec3f delta;
    Vec3f side;
    Vec3f adjustment;
    f32 target_x;
    f32 target_y;
    f32 target_z;
    s32 best_angle;
    s32 best_distance;
    CollisionSample *sample;
    CollisionObject *resource;

    target_x = point->x;
    delta.x = target_x - object->position_f0.x;
    target_y = point->y;
    delta.y = target_y - object->position_f0.y;
    target_z = point->z;
    delta.z = target_z - object->position_f0.z;
    if (transform != 0) {
        matrix_transform_point(&delta, &delta, transform);
        target_x = delta.x + object->position_f0.x;
        target_y = delta.y + object->position_f0.y;
        target_z = delta.z + object->position_f0.z;
    }

    delta.y = 0.0f;
    vector_normalise(&delta);
    delta.x *= 4.0f;
    delta.z *= 4.0f;
    matrix_transform_point(&side, &delta, 0x4000);
    delta.x *= 2.0f;
    delta.z *= 2.0f;

    sample = object->samples_1C8;
    resource = (CollisionObject *)HOST(object->resource_128);
    index = 2;
    best_distance = 0;
    best_angle = 0;
    CAMERA_STEER_AROUND_OBJECTS_POSITION(resource)->y = target_y;
    do {
        sample->first.x = target_x + side.x;
        sample->first.z = target_z + side.z;
        sample->second.x = target_x - side.x;
        sample->second.z = target_z - side.z;
        CAMERA_STEER_AROUND_OBJECTS_POSITION(resource)->x = sample->first.x;
        CAMERA_STEER_AROUND_OBJECTS_POSITION(resource)->z = sample->first.z;
        collision_list_update_world(resource);
        if (camera_steer_around_objects_collides(resource)) {
            s32 angle0;
            s32 angle1;
            s32 distance;
            f32 offset_z;
            f32 offset_x;

            offset_x = object->position_f0.x - CAMERA_STEER_AROUND_OBJECTS_POSITION(resource)->x;
            offset_z = object->position_f0.z - CAMERA_STEER_AROUND_OBJECTS_POSITION(resource)->z;
            angle0 = angle_yaw_of_xz(offset_x, offset_z);
            volume_push_out(&adjustment, HOST(COLLISION_CONTEXT->left_node_10), HOST(COLLISION_CONTEXT->right_node_1C));
            offset_x -= adjustment.x;
            offset_z -= adjustment.z;
            angle1 = angle_yaw_of_xz(offset_x, offset_z);
            angle1 = (s32)(u16)(angle1 + (0x8000 - (u16)angle0)) - 0x8000;
            distance = abs_angle(angle1);
            if (best_distance < distance) {
                best_angle = angle1;
                best_distance = distance;
            }
        }

        CAMERA_STEER_AROUND_OBJECTS_POSITION(resource)->x = sample->second.x;
        CAMERA_STEER_AROUND_OBJECTS_POSITION(resource)->z = sample->second.z;
        collision_list_update_world(resource);
        if (camera_steer_around_objects_collides(resource)) {
            s32 angle0;
            s32 angle1;
            s32 distance;
            f32 offset_z;
            f32 offset_x;

            offset_x = object->position_f0.x - CAMERA_STEER_AROUND_OBJECTS_POSITION(resource)->x;
            offset_z = object->position_f0.z - CAMERA_STEER_AROUND_OBJECTS_POSITION(resource)->z;
            angle0 = angle_yaw_of_xz(offset_x, offset_z);
            volume_push_out(&adjustment, HOST(COLLISION_CONTEXT->left_node_10), HOST(COLLISION_CONTEXT->right_node_1C));
            offset_x -= adjustment.x;
            offset_z -= adjustment.z;
            angle1 = angle_yaw_of_xz(offset_x, offset_z);
            angle1 = (s32)(u16)(angle1 + (0x8000 - (u16)angle0)) - 0x8000;
            distance = abs_angle(angle1);
            if (best_distance < distance) {
                best_angle = angle1;
                best_distance = distance;
            }
        }

        target_x += delta.x;
        target_z += delta.z;
        sample++;
    } while (--index > 0);

    transform += best_angle;
    return transform;
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x800939A4: resolve a camera movement probe against collision pairs --- */

/*
 * Departure from the decomp: the camera state field_camera_state keeps its retail layout
 * (camera_state.h), and so do the 0x24-byte ground query results ground_heights_above_below and
 * ground_pool_scan_heights fill in it (+0x1C8) and in the local probe. Their word +0x20 holds the
 * upper hit's pool and resource indices (two u16), not an address: the decomp's
 * 8-byte pointer there made the host stride 0x28 and moved every later result.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Builds forward and side vectors from the camera's focus toward the point (turned by
 * the angle), probes the collision pairs (ground_heights_above_below, camera_probe_height_valid) along the forward
 * and fallback segments (camera_probe_march, camera_probe_wall_crossing) and, when the pair flags allow it,
 * turns toward the resolved output (angle_yaw_of_xz); finishes through camera_steer_around_objects.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
static inline f32 dot_xz(f32 a, f32 b, f32 c, f32 d)
{
    return a * b + c * d;
}

s32 camera_probe_resolve_pairs(s32 rotation, s32 angle, const Vec3f *point, CameraProbeResolvePairsCollisionObject *object)
{
    Vec3f forward;
    Vec3f side;
    Vec3f fallback_output;
    Vec3f output;
    Segment second_segment;
    Segment first_segment;
    Segment reference_segment;
    CollisionPair probe;
    s32 resolve_count;
    s32 count;
    s32 flags;
    CollisionPair *pair;
    f32 center_x;
    f32 center_y;
    f32 center_z;
    s32 bit;
    s32 pair_flags;

    center_x = object->position_F0.x;
    center_y = object->position_F0.y;
    center_z = object->position_F0.z;
    forward.x = point->x - center_x;
    forward.y = point->y - center_y;
    forward.z = point->z - center_z;
    if (angle != 0) {
        matrix_transform_point(&forward, &forward, angle);
    }

    side.x = forward.x;
    side.y = 0.0f;
    side.z = forward.z;
    forward.x *= 0.25f;
    forward.y *= 0.25f;
    forward.z *= 0.25f;
    vector_normalise(&side);
    matrix_transform_point(&side, &side, 0x4000);

    side.x *= 8.0f;
    side.z *= 8.0f;
    center_x += forward.x;
    center_y += forward.y;
    center_z += forward.z;
    forward.x *= 2.0f;
    forward.y *= 2.0f;
    forward.z *= 2.0f;

    count = 2;
    pair = object->pairs_1C8;
    flags = 0;
    bit = 0x10;
    do {
        center_x += forward.x;
        center_y += forward.y;
        center_z += forward.z;
        pair->first.position.x = center_x + side.x;
        pair->first.position.y = center_y;
        pair->first.position.z = center_z + side.z;
        pair->second.position.x = center_x - side.x;
        pair->second.position.y = center_y;
        pair->second.position.z = center_z - side.z;
        ground_heights_above_below(0, &pair->first, 2);
        if (camera_probe_height_valid(&pair->first) == 0) {
            flags |= bit;
            pair->first.valid_16 = 0;
        }
        if (camera_probe_height_valid(&pair->second) == 0) {
            pair->second.valid_16 = 0;
            flags |= bit >> 1;
        }
        bit >>= 2;
        pair++;
    } while (--count > 0);

    vector_normalise(&forward);
    forward.x *= 4.0f;
    forward.y *= 4.0f;
    forward.z *= 4.0f;
    pair->first.position.x = center_x + forward.x;
    pair->first.position.y = center_y;
    pair->first.position.z = center_z + forward.z;
    ground_heights_above_below(0, &pair->first, 1);
    if (camera_probe_height_valid(&pair->first) == 0) {
        flags |= bit;
        pair->first.valid_16 = 0;
        probe.first.position.x = point->x;
        probe.first.position.y = point->y;
        probe.first.position.z = point->z;
        ground_heights_above_below(0, &probe.first, 1);
        if (camera_probe_height_valid(&probe.first) == 0) {
            flags ^= bit;
            probe.first.valid_16 = 0;
        } else {
            probe.second.position.x = pair->first.position.x;
            probe.second.position.y = pair->first.position.y;
            probe.second.position.z = pair->first.position.z;
            if (camera_probe_march(&fallback_output, &second_segment, &probe) == 0) {
                flags ^= bit;
            }
        }
    }

    if ((flags & 1) == 0) {
        f32 pair_center_x;
        f32 pair_center_z;

        flags >>= 1;
        resolve_count = 2;
        pair_flags = flags & 3;
        do {
            pair--;
            if (pair_flags == 1 || pair_flags == 2) {
                pair_center_x = pair->first.position.x - side.x;
                pair_center_z = pair->first.position.z - side.z;
                if (pair_flags == 1) {
                    probe.first = pair->first;
                    probe.second.position.x = pair->second.position.x;
                    probe.second.position.y = pair->second.position.y;
                    probe.second.position.z = pair->second.position.z;
                } else {
                    probe.first = pair->second;
                    probe.second.position.x = pair->first.position.x;
                    probe.second.position.y = pair->first.position.y;
                    probe.second.position.z = pair->first.position.z;
                }
                if (camera_probe_march(&output, &first_segment, &probe) != 0) {
                    reference_segment.first.x = probe.first.position.x;
                    reference_segment.first.y = probe.first.position.y;
                    reference_segment.first.z = probe.first.position.z;
                    reference_segment.second.x = probe.second.position.x;
                    reference_segment.second.y = probe.second.position.y;
                    reference_segment.second.z = probe.second.position.z;
                    if (camera_probe_wall_crossing(&output, &first_segment.first, 0, &reference_segment.first) != 0) {
                        f32 output_x;
                        f32 to_output_x;

                        to_output_x = (output_x = output.x) - pair_center_x;
                        if (0.0f >= dot_xz(pair_center_x - probe.first.position.x, to_output_x,
                                                   pair_center_z - probe.first.position.z,
                                                   output.z - pair_center_z)) {
                            angle = angle_yaw_of_xz(object->position_F0.x - output_x,
                                                object->position_F0.z - output.z);
                            angle = (s32)(u16)(angle + (0x8000 - (u16)rotation)) - 0x8000;
                            break;
                        }
                    }
                }
            }
            flags >>= 2;
            pair_flags = flags & 3;
        } while (--resolve_count > 0);
    } else {
        f32 pair_center_x;
        f32 pair_center_z;

        flags >>= 1;
        resolve_count = 2;
        pair_flags = flags & 3;
        do {
            pair--;
            if (pair_flags == 1 || pair_flags == 2) {
                pair_center_x = pair->first.position.x - side.x;
                pair_center_z = pair->first.position.z - side.z;
                if (pair_flags == 1) {
                    probe.first = pair->first;
                    probe.second.position.x = pair->second.position.x;
                    probe.second.position.y = pair->second.position.y;
                    probe.second.position.z = pair->second.position.z;
                } else {
                    probe.first = pair->second;
                    probe.second.position.x = pair->first.position.x;
                    probe.second.position.y = pair->first.position.y;
                    probe.second.position.z = pair->first.position.z;
                }
                if (camera_probe_march(&output, &first_segment, &probe) != 0) {
                    reference_segment.first.x = probe.first.position.x;
                    reference_segment.first.y = probe.first.position.y;
                    reference_segment.first.z = probe.first.position.z;
                    reference_segment.second.x = probe.second.position.x;
                    reference_segment.second.y = probe.second.position.y;
                    reference_segment.second.z = probe.second.position.z;
                    if (camera_probe_wall_crossing(&output, &fallback_output, &output, &reference_segment.first) != 0) {
                        f32 output_x;
                        f32 to_output_x;

                        to_output_x = (output_x = output.x) - pair_center_x;
                        if (0.0f >= dot_xz(pair_center_x - probe.first.position.x, to_output_x,
                                                   pair_center_z - probe.first.position.z,
                                                   output.z - pair_center_z)) {
                            angle = angle_yaw_of_xz(object->position_F0.x - output_x,
                                                object->position_F0.z - output.z);
                            angle = (s32)(u16)(angle + (0x8000 - (u16)rotation)) - 0x8000;
                            break;
                        }
                    }
                }
            } else {
                reference_segment.first.x = object->position_F0.x;
                reference_segment.first.y = object->position_F0.y;
                reference_segment.first.z = object->position_F0.z;
                reference_segment.second.x = point->x;
                reference_segment.second.y = point->y;
                reference_segment.second.z = point->z;
                if (camera_probe_wall_crossing(&output, &second_segment.first, 0, &reference_segment.first) != 0) {
                    reference_segment.first.x = pair->first.position.x;
                    reference_segment.first.y = pair->first.position.y;
                    reference_segment.first.z = pair->first.position.z;
                    reference_segment.second.x = pair->second.position.x;
                    reference_segment.second.y = pair->second.position.y;
                    reference_segment.second.z = pair->second.position.z;
                    if (camera_probe_wall_crossing(&output, &second_segment.first, 0, &reference_segment.first) != 0) {
                        angle = angle_yaw_of_xz(object->position_F0.x - output.x,
                                            object->position_F0.z - output.z);
                        angle = (s32)(u16)(angle + (0x8000 - (u16)rotation)) - 0x8000;
                        break;
                    }
                }
            }
            flags >>= 2;
            pair_flags = flags & 3;
        } while (--resolve_count > 0);
    }

    return camera_steer_around_objects(rotation, angle, point, object);
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x80094144: find a clear camera heading toward a target --- */

#define CAMERA_FIND_CLEAR_HEADING_POSITION(query) ((Vec3f *)HOST((query)->position))

/*
 * Departure from the decomp: the camera's collision query is a collision volume list (collision_list_new_sphere), which
 * keeps its retail layout (collision_list_update_world, collision_list_new_box), so its position word (+0x18) is a
 * guest address (guest.h), read through HOST(). The overlap test keeps collision_list_find_touching_mask's
 * result as a truth value instead of truncating the host pointer to 32 bits. The camera
 * state field_camera_state keeps its retail layout (camera_state.h), so the probe is its
 * marker list at +0x128, a guest address read through HOST(); the decomp's 8-byte
 * pointer there moved the results at +0x1C8 to host +0x1CC.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Rotates the camera-to-target delta by the step when non-zero, quarters it for two
 * forward samples and builds a perpendicular side offset; for each sample it stores
 * the left and right probe positions and tests the query there (collision_list_update_world, then
 * collision_list_find_touching_mask with mask 0x1800), setting two bits per sample. The first sample with
 * exactly one side blocked returns the wrapped angle from that probe back to the
 * camera relative to the heading; otherwise the step is returned.
 */

/* Non-zero test of the query hit, written as an explicit truth value: retail keeps the `hit | -hit` operand
   order of a source-level expression (CodeWarrior's own `!= 0` / `?:` lowering emits `-hit | hit`). */
static inline int camera_find_clear_heading_collides(Query *query)
{
    u32 hit = collision_list_find_touching_mask(0x1800, query) != 0;

    return (hit | -hit) >> 31;
}

int camera_find_clear_heading(int heading, int step, Vec3f *target, Camera *camera)
{
    Vec3f delta;
    Vec3f side;
    int count;
    int mask;
    int bit;
    Vec3f *probe;
    Query *query;
    float x;
    float y;
    float z;
    int pair;

    delta.x = target->x - camera->position.x;
    delta.y = target->y - camera->position.y;
    delta.z = target->z - camera->position.z;
    if (step != 0)
        matrix_transform_point(&delta, &delta, step);
    side.x = delta.x;
    side.y = 0.0f;
    side.z = delta.z;
    delta.x *= 0.25f;
    delta.y *= 0.25f;
    delta.z *= 0.25f;
    vector_normalise(&side);
    matrix_transform_point(&side, &side, 0x4000);
    side.x *= 4.0f;
    side.z *= 4.0f;
    probe = camera->probes;
    count = 2;
    mask = 0;
    bit = 1;
    x = camera->position.x + delta.x;
    y = camera->position.y + delta.y;
    z = camera->position.z + delta.z;
    query = (Query *)HOST(camera->query);
    do {
        x += delta.x;
        y += delta.y;
        z += delta.z;
        probe[0].x = x + side.x;
        probe[0].y = y;
        probe[0].z = z + side.z;
        probe[3].x = x - side.x;
        probe[3].y = y;
        probe[3].z = z - side.z;
        CAMERA_FIND_CLEAR_HEADING_POSITION(query)->x = probe[0].x;
        CAMERA_FIND_CLEAR_HEADING_POSITION(query)->y = probe[0].y;
        CAMERA_FIND_CLEAR_HEADING_POSITION(query)->z = probe[0].z;
        collision_list_update_world(query);
        if (camera_find_clear_heading_collides(query))
            mask |= bit;
        CAMERA_FIND_CLEAR_HEADING_POSITION(query)->x = probe[3].x;
        CAMERA_FIND_CLEAR_HEADING_POSITION(query)->z = probe[3].z;
        collision_list_update_world(query);
        if (camera_find_clear_heading_collides(query))
            mask |= bit << 1;
        count--;
        bit <<= 2;
        probe += 6;
    } while (count > 0);
    probe = camera->probes;
    pair = mask & 3;
    count = 2;
    do {
        if (pair == 1 || pair == 2) {
            float dx;
            float dz;
            if (pair == 2) {
                dx = camera->position.x - probe[0].x;
                dz = camera->position.z - probe[0].z;
            } else {
                dx = camera->position.x - probe[3].x;
                dz = camera->position.z - probe[3].z;
            }
            step = angle_yaw_of_xz(dx, dz);
            step = (int)(u16)(step + (0x8000 - (u16)heading)) - 0x8000;
            break;
        }
        mask >>= 2;
        probe += 6;
        count--;
        pair = mask & 3;
    } while (count > 0);
    return step;
}

/* --- 0x80094410: probe both sides of the path at two points ahead --- */

#pragma STDC FP_CONTRACT ON /* skies: on */
static inline float camera_probe_path_sides_dot_xz(float a, float b, float c, float d)
{
    return a * b + c * d;
}

/*
 * camera_probe_path_sides: probe both sides of the camera's path and pick a turn.
 *
 * Game: the follow camera looks two points ahead on either side of the line to its focus;
 *   when one side is blocked it steers the heading away from the wall it hit, then lets
 *   camera_find_clear_heading choose the step.
 * In: selector, the current heading; angle, a heading offset (0 for none); destination, the
 *   focus; owner, the camera.
 * Out: camera_find_clear_heading's result, the turn step the follow camera applies.
 * Side effects: the probes write the owner's collision results.
 * Confirmed: read from code. Retail tail-calls camera_find_clear_heading and both follow
 *   camera steps read the result; the copy was declared void until tools/port/voidresult.py
 *   flagged it (the development notes, "Host runtime and aurora"; 2026-11-16).
 */
int camera_probe_path_sides(int selector, int angle, Vec3f *destination, Owner *owner)
{
    Collision query[2];
    Vec3f contact[2];
    Vec3f segment[2];
    Vec3f delta;
    Vec3f direction;
    Vec3f hit;
    Vec3f current;
    int flags;
    int count;
    int bit;
    Collision *result;
    int side;

    current.x = owner->position.x;
    current.y = owner->position.y;
    current.z = owner->position.z;
    delta.x = destination->x - current.x;
    delta.y = destination->y - current.y;
    delta.z = destination->z - current.z;
    if (angle)
        matrix_transform_point(&delta, &delta, angle);
    direction.x = delta.x;
    direction.y = 0.0f;
    direction.z = delta.z;
    delta.x *= 0.25f;
    delta.y *= 0.25f;
    delta.z *= 0.25f;
    vector_normalise(&direction);
    matrix_transform_point(&direction, &direction, 0x4000);
    direction.x *= 8.0f;
    direction.z *= 8.0f;
    current.x += delta.x;
    current.y += delta.y;
    current.z += delta.z;

    /* Probe both sides of the path at two points ahead. */
    result = owner->results;
    count = 2;
    flags = 0;
    bit = 1;
    do {
        current.x += delta.x;
        current.y += delta.y;
        current.z += delta.z;
        result[0].position.x = current.x + direction.x;
        result[0].position.y = current.y;
        result[0].position.z = current.z + direction.z;
        result[1].position.x = current.x - direction.x;
        result[1].position.y = current.y;
        result[1].position.z = current.z - direction.z;
        ground_heights_above_below(0, result, 2);
        if (camera_probe_height_valid(result) == 0) {
            flags |= bit;
            result[0].upper_valid = 0;
        }
        if (camera_probe_height_valid(result + 1) == 0) {
            result[1].upper_valid = 0;
            flags |= bit << 1;
        }
        bit <<= 2;
        result += 2;
    } while (--count > 0);

    /* One-sided block: steer away from the wall that was hit. */
    result = owner->results;
    count = 2;
    current.x = owner->position.x + delta.x;
    current.z = owner->position.z + delta.z;
    side = flags & 3;
    do {
        current.x += delta.x;
        current.z += delta.z;
        if (side == 1 || side == 2) {
            if (side == 1) {
                query[0] = result[1];
                query[1].position.x = result[0].position.x;
                query[1].position.y = result[0].position.y;
                query[1].position.z = result[0].position.z;
            } else {
                query[0] = result[0];
                query[1].position.x = result[1].position.x;
                query[1].position.y = result[1].position.y;
                query[1].position.z = result[1].position.z;
            }
            if (camera_probe_march(&hit, contact, query) != 0) {
                segment[0].x = query[0].position.x;
                segment[0].y = query[0].position.y;
                segment[0].z = query[0].position.z;
                segment[1].x = query[1].position.x;
                segment[1].y = query[1].position.y;
                segment[1].z = query[1].position.z;
                if (camera_probe_wall_crossing(&hit, contact, 0, segment) != 0) {
                    float hit_x;
                    float to_hit_x;

                    to_hit_x = (hit_x = hit.x) - current.x;
                    if (0.0f >= camera_probe_path_sides_dot_xz(current.x - query[0].position.x, to_hit_x,
                                       current.z - query[0].position.z, hit.z - current.z)) {
                        angle = angle_yaw_of_xz(owner->position.x - hit_x, owner->position.z - hit.z);
                        angle = (int)(u16)(angle + (0x8000 - (u16)selector)) - 0x8000;
                        break;
                    }
                }
            }
        }
        flags >>= 2;
        result += 2;
        --count;
        side = flags & 3;
    } while (count > 0);

    /* Retail tail-calls camera_find_clear_heading, and the follow camera reads its r3 as the
     * turn step (voidresult.py; 2026-11-16). */
    return camera_find_clear_heading(selector, angle, destination, owner);
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x80094800: step the follow camera's heading --- */

static inline s32 camera_follow_heading_step_angle_delta(s32 base, s32 angle)
{
    return (s32)(u16)(base + (0x8000 - (u16)angle)) - 0x8000;
}

/* skies: the step itself, with what --mouse-camera changes of it while he stands. `steer`: with no turn
 * asked for, let the side probes choose one, as retail does; a camera the mouse placed stays there.
 * `settle`: take the new pitch and a longer distance without a turn, after a tilt. */
static inline void camera_follow_heading_step_with(CameraFollowHeadingStepCamera *camera, int steer, int settle)
{
    s32 rotation[3];
    Vec3f direction;
    s32 step;
    s32 delta;
    s32 request;
    f32 limit;

    direction.x = camera->view_0F0.x - camera->focus_064.x;
    direction.y = camera->view_0F0.y - camera->focus_064.y;
    direction.z = camera->view_0F0.z - camera->focus_064.z;
    angle_pitch_and_yaw_of_vector(rotation, &direction);
    step = 0;
    if (camera->request_10C != 0) {
        delta = camera_follow_heading_step_angle_delta(camera->heading_074, angle_yaw_of_xz(camera->view_0F0.x - camera->anchor_x_04C, camera->view_0F0.z - camera->anchor_z_054));
        if (delta < 0) {
            delta = (s32)(0U - (u32)delta);
        }
        if (delta < 0x1000) {
            request = camera->request_10C;
            if (request == 0x10000) {
                delta = camera_follow_heading_step_angle_delta(camera->yaw_03C, rotation[1]);
                step = delta;
                if (delta > 0x200) {
                    step = 0x200;
                } else if (delta < -0x200) {
                    step = -0x200;
                }
            } else {
                step = request;
            }
        } else {
            step = 0;
        }
        camera->request_10C = 0;
    }
    if (step == 0 && steer) {
        step = ((s32 (*)(s32, s32, Vec3f *, CameraFollowHeadingStepCamera *))camera_probe_path_sides)(rotation[1], 0, &camera->focus_064, camera);
    }
    limit = camera_probe_step_toward(rotation, step, &camera->focus_064, camera);
    if (step == 0 && !settle) {
        if (limit < camera->limit_0D4) {
            camera->limit_0D4 = limit;
        }
    } else {
        camera->limit_0D4 = limit;
    }
    camera->heading_074 = (u16)camera->heading_074;
    rotation[1] = (u16)rotation[1];
    if (settle || camera->heading_074 != rotation[1]) {
        camera->pitch_070 = rotation[0];
        camera->heading_074 = rotation[1];
    }
}

/*
 * camera_follow_heading_step: step the follow camera's heading.
 *
 * Game: works out the pitch and yaw from focus to view point, applies a pending turn request
 *   (+0x10C) when the heading is within 0x1000 of the anchor direction, lets the side probes
 *   choose a turn otherwise, and resolves the distance limit (+0xD4) against the walls.
 * In: camera.
 * Out: none.
 * Side effects: writes the pitch (+0x70), heading (+0x74), limit and request.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void camera_follow_heading_step(CameraFollowHeadingStepCamera *camera)
{
    camera_follow_heading_step_with(camera, 1, 0);
}

/* --- 0x800949BC: turn the follow camera and resolve it against walls --- */

static inline s32 angle_difference(s32 angle_a, s32 angle_b) {
    return (s32)(u16)(angle_a + (0x8000 - (u16)angle_b)) - 0x8000;
}

/*
 * camera_follow_turn_resolve: turn the follow camera and resolve it against walls.
 *
 * Game: as camera_follow_heading_step, with the paired probes (camera_probe_resolve_pairs) and the full resolve
 *   giving the length (+0xD4).
 * In: object (the camera).
 * Out: none.
 * Side effects: writes the pitch, yaw, length and request.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void camera_follow_turn_resolve(CameraFollowTurnResolveObject *object) {
    s32 rotation[3];
    Vec3f delta;
    s32 turn;
    s32 difference;

    delta.x = object->target_F0.x - object->origin_64.x;
    delta.y = object->target_F0.y - object->origin_64.y;
    delta.z = object->target_F0.z - object->origin_64.z;
    angle_pitch_and_yaw_of_vector(rotation, &delta);
    turn = 0;
    if (object->mode_10C != 0) {
        difference = angle_difference(object->yaw_74, angle_yaw_of_xz(object->target_F0.x - object->anchor_4C.x, object->target_F0.z - object->anchor_4C.z));
        if (difference < 0) {
            difference = (s32)(0U - (u32)difference);
        }
        if (difference < 0x1000) {
            if (object->mode_10C == 0x10000) {
                difference = angle_difference(object->angle_3C, rotation[1]);
                turn = difference;
                if (difference > 0x200) {
                    turn = 0x200;
                } else if (difference < -0x200) {
                    turn = -0x200;
                }
            } else {
                turn = object->mode_10C;
            }
        } else {
            turn = 0;
        }
        object->mode_10C = 0;
    }
    turn = camera_probe_resolve_pairs(rotation[1], turn, &object->origin_64, object);
    object->length_D4 = camera_probe_resolve(rotation, turn, &object->origin_64, object);
    object->pitch_70 = rotation[0];
    object->yaw_74 = rotation[1];
}

/* --- 0x80094B20: camera input step against the ground --- */

/*
 * Departure from the decomp: the
 * camera state field_camera_state keeps its retail layout (camera_state.h). Its word +0x74
 * is the yaw, which retail passes by value as matrix_transform_point's rotation angle (as
 * camera_kind7_update_paths and camera_probe_step_toward declare it), not a pointer: the decomp's 8-byte
 * `void *` there moved the position, input and output words to host +0xF8..+0x10C,
 * onto the main resource and the input step.
 * The ground query (ground_heights_below) is a 0x18-byte result that ground_floor_in_pool fills up to
 * +0x16 (selectors at +0x12, +0x14, +0x16); the decomp's local stopped at 0x14 bytes,
 * so the host stored selectors past it.
 * The SDK's atan2 is declared with the double parameters the bridge defines
 * (decision 0013).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Without camera flag 2 it copies the input step +0x100 to the output +0x104.
 * Otherwise it turns the offset (0, 0, -16) by the yaw, adds the position +0xF0,
 * queries the ground there (ground_heights_below) and, for a valid hit without both flags
 * 0x1800, adds 5/3 of the pitch toward the hit height to the input step.
 */

void camera_input_step_ground(CameraInputStepGroundObject *object) {
    CameraInputStepGroundQuery query;

    if ((object->flags_02 & 2) == 0) {
        object->output_104 = object->input_100;
        return;
    }

    query.position.x = 0.0f;
    query.position.y = 0.0f;
    query.position.z = -16.0f;
    matrix_transform_point(&query.position, &query.position, object->transform_74);
    query.position.x += object->position_x_f0;
    query.position.y += object->position_y_f4;
    query.position.z += object->position_z_f8;

    if (ground_heights_below(0, &query, 1) != 0 &&
        query.valid != 0 &&
        (query.flags & 0x1800) != 0x1800) {
        f32 angle;

        angle = (f32)fn_802629B0(query.value - object->field_10, 6.0);
        object->output_104 = object->input_100 +
                             (s32)(10430.381f * angle) / 3;
    }
}

/* --- 0x80094C34: whether a ground sample leaves room for the camera --- */

/*
 * camera_probe_height_valid: whether a ground sample leaves room for the camera.
 *
 * Game: reads one height sample: true with only a floor not flagged 0x1800, or with floor and
 *   ceiling when either is flagged 0x400 or the gaps exceed lbl_80348B98.
 * In: object (the sample).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int camera_probe_height_valid(CameraProbeHeightValidObject *object) {
    int result = 0;
    float delta;
    float field_04;

    if (object->field_16 != 0 && object->field_14 == 0) {
        if ((object->flags_1A & 0x1800) != 0x1800) {
            result = 1;
        }
        goto done;
    }

    if (object->field_16 != 0 && object->field_14 != 0) {
        if ((object->flags_1A & 0x0400) != 0) {
            result = 1;
            goto done;
        }
        if ((object->flags_1A & 0x1800) == 0x1800) {
            goto done;
        }

        delta = object->field_0C;
        field_04 = object->field_04;
        delta -= field_04;
        if (5.0f < delta) {
            result = 1;
            goto done;
        }
        if ((object->field_18 & 0x0400) != 0) {
            result = 1;
            goto done;
        }

        delta = field_04;
        delta -= object->field_10;
        if (5.0f < delta) {
            result = 1;
            goto done;
        }
    }

done:
    return result;
}

/* --- 0x80094CEC: step the follow camera's heading with the full resolve --- */

static inline s32 camera_follow_heading_resolve_angle_delta(s32 base, s32 angle)
{
    return (s32)(u16)(base + (0x8000 - (u16)angle)) - 0x8000;
}

/*
 * camera_follow_heading_resolve: step the follow camera's heading with the full resolve.
 *
 * Game: the twin of camera_follow_turn_resolve that uses the side probes (camera_probe_path_sides) to choose the
 *   turn.
 * In: camera.
 * Out: none.
 * Side effects: writes the pitch, heading, limit and request.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void camera_follow_heading_resolve(CameraFollowHeadingStepCamera *camera)
{
    s32 rotation[3];
    Vec3f direction;
    s32 step;
    s32 delta;
    s32 value;
    s32 request;

    direction.x = camera->view_0F0.x - camera->focus_064.x;
    direction.y = camera->view_0F0.y - camera->focus_064.y;
    direction.z = camera->view_0F0.z - camera->focus_064.z;
    angle_pitch_and_yaw_of_vector(rotation, &direction);
    step = 0;
    if (camera->request_10C != 0) {
        delta = camera_follow_heading_resolve_angle_delta(camera->heading_074, angle_yaw_of_xz(camera->view_0F0.x - camera->anchor_x_04C, camera->view_0F0.z - camera->anchor_z_054));
        if (delta < 0) {
            delta = (s32)(0U - (u32)delta);
        }
        if (delta < 0x1000) {
            request = camera->request_10C;
            if (request == 0x10000) {
                delta = camera_follow_heading_resolve_angle_delta(camera->yaw_03C, rotation[1]);
                step = delta;
                if (delta > 0x200) {
                    step = 0x200;
                } else if (delta < -0x200) {
                    step = -0x200;
                }
            } else {
                step = request;
            }
        } else {
            step = 0;
        }
        camera->request_10C = 0;
    }
    value = ((s32 (*)(s32, s32, Vec3f *, CameraFollowHeadingStepCamera *))camera_probe_path_sides)(rotation[1], step, &camera->focus_064, camera);
    camera->limit_0D4 = camera_probe_resolve(rotation, value, &camera->focus_064, camera);
    camera->pitch_070 = rotation[0];
    camera->heading_074 = rotation[1];
}

/* --- 0x80094E50: camera follow step dispatch --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the camera
 * state field_camera_state keeps its retail layout (camera_state.h), so the main collision
 * volume list at +0x108 is a guest address (guest.h), read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Measures the distance from the raised camera position to the focus, refreshes the
 * eye (camera_follower_ease_toward), derives the view direction and its rotation (angle_pitch_and_yaw_of_vector), and
 * runs the turn update (camera_follow_turn_resolve) when the camera lags the focus by more than a
 * quarter turn within its limit, otherwise the heading step (camera_follow_heading_resolve); finally
 * clears flag 0x4000 of the main resource.
 */

static inline s32 camera_follow_dispatch_angle_delta(s32 base, s32 angle)
{
    return (s32)(u16)(base + (0x8000 - (u16)angle)) - 0x8000;
}

void camera_follow_dispatch(CameraFollowDispatchCamera *camera)
{
    s32 rotation[3];
    Vec3f direction;
    f32 distance;
    s32 delta;
    s32 magnitude;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 position_z;
    f32 ex;
    f32 ey;
    f32 ez;

    dy = camera->position_00C.y + camera->height_034 - camera->focus_064.y;
    dx = camera->position_00C.x;
    dx -= camera->focus_064.x;
    position_z = camera->position_00C.z;
    dz = position_z - camera->focus_064.z;
    distance = math_signed_sqrt(dx * dx + dy * dy + dz * dz);
    camera_follower_ease_toward(&camera->position_00C, &camera->eye_0AC);
    ex = camera->eye_0AC.x;
    ey = camera->eye_0AC.y + camera->height_034;
    ez = camera->eye_0AC.z;
    camera->view_0F0.x = ex;
    camera->view_0F0.y = ey;
    camera->view_0F0.z = ez;
    direction.x = ex - camera->focus_064.x;
    direction.y = ey - camera->focus_064.y;
    direction.z = ez - camera->focus_064.z;
    angle_pitch_and_yaw_of_vector(rotation, &direction);
    delta = camera_follow_dispatch_angle_delta(camera->yaw_03C, rotation[1]);
    rotation[0] = delta;
    if (camera->limit_0D4 > distance) {
        magnitude = delta;
        if (delta < 0) {
            magnitude = -delta;
        }
        if (magnitude > 0x4000) {
            camera_follow_turn_resolve(camera);
            goto done;
        }
    }
    camera_follow_heading_resolve(camera);
done:
    ((CameraFollowDispatchCameraTarget *)HOST(camera->target_108))->flags_14 &= ~0x4000;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80094F90: camera gaze point --- */

#define LINK(object) ((CameraGazePointGazeLink *)HOST((object)->link_1D8))

#define GAZE(camera) ((CameraGazePointGazeResource *)HOST((camera)->gaze_EC))

/*
 * Departure from the decomp: the gazed object (a
 * 0x270-byte actor payload) and its script state (actor +0x1D8, 0x320 bytes) keep
 * their retail layout, so the state slot (+0x1D8) and the state's target (+0x08) hold
 * guest addresses (guest.h), read through HOST(). The gaze task from field_record_spawned_object has
 * the host header (task.h): flags at +0x18, slot 0 at host +0x28. The camera state
 * field_camera_state keeps its retail layout (camera_state.h), so it keeps the gaze task at
 * +0xEC as a guest address (a MEM1 block), stored with GUEST() and read through
 * HOST(); the setup handlers clear it as a 32-bit word.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Drops a gaze task that is being killed (flag 0x40) and re-resolves the gaze id when
 * the task's object no longer carries it. The point is the object's position (or,
 * while a script runs, its target's), or for an attached object its offset transformed
 * by its position and rotation.
 */

void camera_gaze_point(Vec3f *out, CameraGazePointCamera *camera)
{
    Vec3f origin = { 0.0f, 0.0f, 0.0f };
    f32 matrix[4][4];
    CameraGazePointGazeResource *gaze;
    CameraGazePointGazeObject *object;
    CameraGazePointGazeLink *link;

    gaze = GAZE(camera);
    if (gaze != 0) {
        if ((gaze->flags_18 & 0x40) != 0) {
            debug_print_compiled_out("Cam Gaze %d Delete", camera->gaze_id_E8);
            camera->gaze_EC = 0;
            return;
        }
        if (gaze->object_24->id_17A != camera->gaze_id_E8) {
            camera->gaze_EC = GUEST(field_record_spawned_object(camera->gaze_id_E8));
        }
    } else {
        camera->gaze_EC = GUEST(field_record_spawned_object(camera->gaze_id_E8));
    }
    if (camera->gaze_EC != 0) {
        object = GAZE(camera)->object_24;
        if (actor_has_script_target(object) != 0 && object->link_1D8 != 0 && LINK(object)->target_08 != 0) {
            object = (CameraGazePointGazeObject *)HOST(LINK(object)->target_08);
        }
        if (object->attached_16C != 0) {
            render_matrix_set_identity(matrix);
            render_matrix_translate(matrix, object->position_038.x, object->position_038.y, object->position_038.z);
            render_matrix_rotate_yxz(matrix, object->rotation_044[0], object->rotation_044[1], object->rotation_044[2]);
            render_matrix_translate(matrix, object->offset_0B4.x, object->offset_0B4.y, object->offset_0B4.z);
            render_matrix_rotate_yxz(matrix, object->offset_rotation_0C0[0], object->offset_rotation_0C0[1], object->offset_rotation_0C0[2]);
            render_matrix_transform_point(matrix, &origin, out);
        } else {
            out->x = object->position_038.x;
            out->y = object->position_038.y;
            out->z = object->position_038.z;
        }
    }
}

/* --- 0x80095110: the yaw of the ground the player stands on --- */

/*
 * Departure from the decomp: the player actor (player_actor, a 0x270-byte payload) keeps its retail
 * layout, so its collision slot (+0x1B8, the ground_probe_state_new collision state) is a guest
 * address (guest.h), read through HOST(); the ground pool node collision_resource_find returns
 * keeps its retail 0x90-byte layout (ground_pool.h), so its rotation pointers (+0x24,
 * +0x2C) are guest addresses too. The decomp read all three as host pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Returns -1 without a player, a collision state or a node for the state's pool and
 * resource keys (+0x28/+0x2A). Otherwise returns the node's rotation y (0 without a
 * rotation) plus its second rotation's y (when it has one), masked to 16 bits.
 */

s32 player_ground_yaw(void) {
    s32 result;
    u8 *state;
    u8 *link;
    u8 *entry;
    u8 *base_entry;
    u8 *offset;
    s32 base;

    result = -1;
    state = player_actor;
    if (state != 0) {
        link = (u8 *)HOST(*(GuestPtr *)(state + 0x1B8));
        if (link != 0) {
            entry = collision_resource_find(*(u16 *)(link + 0x28),
                                *(u16 *)(link + 0x2A));
            if (entry != 0) {
                base_entry = (u8 *)HOST(*(GuestPtr *)(entry + 0x24));
                if (base_entry != 0) {
                    base = *(s32 *)(base_entry + 4);
                } else {
                    base = 0;
                }

                offset = (u8 *)HOST(*(GuestPtr *)(entry + 0x2C));
                result = base;
                if (offset != 0) {
                    result += *(s32 *)(offset + 4);
                }
                result &= 0xFFFF;
            }
        }
    }
    return result;
}

/* --- 0x8009519C: camera basis from the player --- */

/*
 * Departure from the decomp: the player
 * actor (player_actor, a 0x270-byte payload) and its script state keep their retail
 * layout, so the actor's script state slot (+0x1D8) and the state's +0x08 actor slot
 * are guest addresses (guest.h), read through HOST(); the decomp read eight bytes at
 * each.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Takes the player, or, while it rides another actor (actor_has_script_target, the script state's
 * +0x08), that actor, and derives the two basis vectors from its rotation at +0x44
 * (rotation_turn_fixed_pair_reversed).
 */

void camera_basis_from_player(float *output_a, float *output_b) {
    u8 *state;

    if ((state = player_actor) != 0) {
        if (actor_has_script_target(state) != 0 &&
            *(GuestPtr *)(state + 0x1D8) != 0 &&
            *(GuestPtr *)((u8 *)HOST(*(GuestPtr *)(state + 0x1D8)) + 8) != 0) {
            state = (u8 *)HOST(*(GuestPtr *)((u8 *)HOST(*(GuestPtr *)(state + 0x1D8)) + 8));
        }
        rotation_turn_fixed_pair_reversed(output_a, output_b, (float *)(state + 0x44));
    }
}

/* --- 0x80095220: an actor's position and rotation for the camera --- */

/*
 * camera_actor_pose: an actor's position and rotation for the camera.
 *
 * Game: follows the actor's script link to its target when it has one; for an attached actor
 *   composes its position, rotation and offset into a world position.
 * In: source (the actor), position (or null), rotation (or null).
 * Out: none.
 * Side effects: writes the outputs.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void camera_actor_pose(CameraActorPoseGazeObject *source, Vec3f *position, s32 *rotation)
{
    Vec3f origin = { 0.0f, 0.0f, 0.0f };
    f32 matrix[4][4];
    CameraActorPoseGazeObject *object = source;

    if (actor_has_script_target(object) != 0 && object->link_1D8 != 0 && ((struct CameraActorPoseGazeLink *)skies_host_address(object->link_1D8))->target_08 != 0) {
        object = ((CameraActorPoseGazeObject *)skies_host_address(((struct CameraActorPoseGazeLink *)skies_host_address(object->link_1D8))->target_08));
    }
    if (position != 0) {
        if (object->attached_16C != 0) {
            render_matrix_set_identity(matrix);
            render_matrix_translate(matrix, object->position_038.x, object->position_038.y, object->position_038.z);
            render_matrix_rotate_yxz(matrix, object->rotation_044[0], object->rotation_044[1], object->rotation_044[2]);
            render_matrix_translate(matrix, object->offset_0B4.x, object->offset_0B4.y, object->offset_0B4.z);
            render_matrix_rotate_yxz(matrix, object->offset_rotation_0C0[0], object->offset_rotation_0C0[1], object->offset_rotation_0C0[2]);
            render_matrix_transform_point(matrix, &origin, position);
        } else {
            position->x = object->position_038.x;
            position->y = object->position_038.y;
            position->z = object->position_038.z;
        }
    }
    if (rotation != 0) {
        rotation[0] = object->rotation_044[0];
        rotation[1] = object->rotation_044[1];
        rotation[2] = object->rotation_044[2];
    }
}

/* --- 0x80095360: the tracked actor's position and rotation --- */

/*
 * camera_tracked_actor_pose: the tracked actor's position and rotation.
 *
 * Game: camera_actor_pose for the actor the camera follows (player_actor), when there is one.
 * In: position, rotation.
 * Out: none.
 * Side effects: writes the outputs.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void camera_tracked_actor_pose(Vec3f *position, Vec3f *rotation) {
    void *state = (*(void * *)&player_actor);

    if (state != 0) {
        camera_actor_pose(state, position, rotation);
    }
}

/* --- 0x8009539C: copies the reference position and its three angle words (16-bit masked) out of live_camera --- */

/* Copies the reference position and its three angle words (16-bit masked)
   out of live_camera. */
void camera_reference_copy(Vec3f *vec, u32 *out) {
    vec->x = (*(LiveCamera *)&live_camera).position.x;
    vec->y = (*(LiveCamera *)&live_camera).position.y;
    vec->z = (*(LiveCamera *)&live_camera).position.z;
    out[0] = (*(LiveCamera *)&live_camera).rotation_x & 0xFFFF;
    out[1] = (*(LiveCamera *)&live_camera).rotation_y & 0xFFFF;
    out[2] = (*(LiveCamera *)&live_camera).rotation_z & 0xFFFF;
}

/* --- 0x800953E4: step the free-look camera --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * camera_free_look_step: step the free-look camera.
 *
 * Game: turns the look direction by the pending deltas (free_look_deltas) or, with a pad selected
 *   (free_look_delta_mode), by the stick (inverted by option bit 8 of event_flag_bits +0x88), clamped to
 *   0x3000 up and down, and rebuilds the rotation.
 * In: camera.
 * Out: none.
 * Side effects: writes the camera's two angles (+0x70, +0x74) and rotation (+0x40).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void camera_free_look_step(CameraFreeLookStepCamera *camera)
{
    Matrix4x4 matrix;
    Vec3f axis;
    f32 stick_x;
    f32 stick_y;
    s32 wrapped;

    if ((*(s32 *)&free_look_delta_mode) == -1) {
        camera->yaw_70 = (s32)((f32)camera->yaw_70 + free_look_deltas[0]);
        camera->pitch_74 = (s32)((f32)camera->pitch_74 + free_look_deltas[1]);
    } else {
        PadRecord *pad = pad_record_table[active_pad_index];

        stick_x = 5.0f * (f32)pad->stick_x / 128.0f;
        stick_y = 5.0f * (f32)pad->stick_y / 128.0f;
        if ((*(CameraFreeLookStepRuntime *)&event_flag_bits).flags_88 & 8) {
            stick_y = -stick_y;
        }
        if (0.001f <= (f32)__fabs(stick_x) || 0.001f <= (f32)__fabs(stick_y)) {
            camera->yaw_70 = (s32)((f32)camera->yaw_70 - 16384.0f * stick_y / 128.0f);
            camera->pitch_74 = (s32)((f32)camera->pitch_74 - 16384.0f * stick_x / 128.0f);
            wrapped = ((camera->yaw_70 + 0x8000) & 0xFFFF) - 0x8000;
            if (wrapped < -0x3000) {
                camera->yaw_70 = 0xD000;
            } else if (wrapped > 0x3000) {
                camera->yaw_70 = 0x3000;
            }
        }
    }
    vector_cross_product(&camera->position_94, &camera->up_A0, &axis);
    ((void (*)(Matrix4x4))render_matrix_set_identity)(matrix);
    render_matrix_rotate_about_axis(matrix, &camera->up_A0, camera->pitch_74);
    render_matrix_rotate_about_axis(matrix, &axis, camera->yaw_70);
    render_matrix_transform_direction(matrix, &camera->position_94, &axis);
    angle_pitch_and_yaw_of_vector(camera->rotation_40, &axis);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80095630: publishes a 2D look delta and its enable value (0 or -1) for the free-look step camera_free_look_step --- */

/* Publishes a 2D look delta and its enable value (0 or -1) for the
   free-look step camera_free_look_step. */
void camera_free_look_publish(Vec3f *src, void *value) {
    float *dst = &(*(float *)&free_look_deltas);
    dst[0] = src->x;
    dst[1] = src->y;
    free_look_delta_mode = value;
}

/* --- 0x8009564C: setup handler for camera kind 12 --- */

/*
 * Departure from the decomp: the
 * camera state field_camera_state keeps its retail layout (camera_state.h), so the main
 * resource at +0x108 is a guest address (guest.h), read through HOST(); the decomp's
 * 8-byte read also took the input step word +0x10C.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Sets flag 0x8000 of the main resource when there is one, sets the default controls
 * at +0x30..+0x38 unless the request keeps them (flag 4), places the position and
 * output along the scale and velocity vectors, clears +0x70..+0x78, sets state 2 (1
 * with camera flag 1) and the tail values at +0xDC..+0xE4.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
void camera_kind12_setup(CameraKind12SetupObject *obj, CameraKind12SetupFlags *request) {
    CameraKind12SetupChild *child = (CameraKind12SetupChild *)HOST(obj->child);
    s16 state;

    if (child != 0) {
        s16 flags = child->flags;
        child->flags = flags | (s16)0x8000;
    }

    if ((request->flags & 4) == 0) {
        f32 control_x;
        f32 control_y;
        control_x = 0.0f;
        control_y = 17.0f;
        obj->control_x = control_x;
        obj->control_y = control_y;
        obj->control_z = 4.0f;
    }

    state = 2;
    obj->position_x = obj->base_x + obj->scale_x * obj->control_y;
    obj->position_y = obj->base_y + obj->scale_y * obj->control_y;
    obj->position_z = obj->base_z + obj->scale_z * obj->control_y;
    obj->output_x = obj->position_x + obj->velocity_x * obj->control_z;
    obj->output_y = obj->position_y + obj->velocity_y * obj->control_z;
    obj->output_z = obj->position_z + obj->velocity_z * obj->control_z;

    obj->zero2 = 0;
    obj->zero1 = 0;
    obj->zero0 = 0;

    if ((obj->flags & 1) != 0) {
        state = 1;
    }
    obj->state = state;
    obj->state2 = 1;
    obj->tail = 0.5f;
    obj->length = 0x100;
    obj->duration = 0x78;
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x8009574C: ask the camera to leave kind 12 --- */

/*
 * camera_look_mode_leave: ask the camera to leave kind 12.
 *
 * Game: when the selector is 2 and the camera state is kind 12, requests kind 15 with no options.
 * In: none.
 * Out: 1 when requested.
 * Side effects: writes camera_request.
 * Confirmed: read from the code and the decompiled source; not traced in a run; that
 *   kind 12 is the first-person look is inferred from its callers (the player task) and not seen
 *   in a run
 */
int camera_look_mode_leave(void) {
    int result = 0;

    if (field_camera_init_state == 2) {
        if (field_camera_state.kind == 12) {
            (*(FieldCameraState *)&camera_request).mode = 15;
            (*(FieldCameraState *)&camera_request).flags_02 = 0;
            result = 1;
        }
    }
    return result;
}

/* --- 0x8009578C: ask the camera for kind 12 --- */

/*
 * camera_look_mode_enter: ask the camera for kind 12.
 *
 * Game: when the selector is 2, the camera is kind 1 or 9 and enabled, no script holds the player
 *   and nothing else blocks it, requests kind 12 facing the way the player faces at the height
 *   player_variant_camera_value gives.
 * In: none.
 * Out: 1 when requested.
 * Side effects: writes camera_request.
 * Confirmed: read from the code and the decompiled source; not traced in a run; that
 *   kind 12 is the first-person look is inferred from its callers (the player task) and not seen
 *   in a run
 */
s32 camera_look_mode_enter(void) {
    CameraLookModeEnterRoute *route;
    s32 result = 0;
    f32 height;
    Vec3f forward;
    Vec3f up;
    s32 rotation[3];

    if (field_camera_init_state == 2) {
        if ((*(FieldCameraGate *)&field_camera_state).kind == 1 || (*(FieldCameraGate *)&field_camera_state).kind == 9) {
            if (((*(CameraLookModeEnterFlags *)&event_flag_bits).flags_84 & 0x80000000) == 0 && ((*(FieldCameraGate *)&field_camera_state).flags_02 & 8) == 0 &&
                encounter_scheduler_state == 0 && actor_has_script_target((*(CameraLookModeEnterRoute * *)&player_actor)) == 0 && player_script_held == 0) {
                (*(FieldCameraState *)&camera_request).mode = 0xC;
                (*(FieldCameraState *)&camera_request).flags_02 = 0;
                (*(FieldCameraState *)&camera_request).flag_01 = 0;
                if ((*(CameraLookModeEnterRoute * *)&player_actor) != 0) {
                    route = (*(CameraLookModeEnterRoute * *)&player_actor);
                    if (actor_has_script_target(route) != 0 && route->link_1D8 != 0 && ((struct CameraLookModeEnterLink *)skies_host_address(route->link_1D8))->target_08 != 0) {
                        route = ((CameraLookModeEnterRoute *)skies_host_address(((struct CameraLookModeEnterLink *)skies_host_address(route->link_1D8))->target_08));
                    }
                    rotation_turn_fixed_pair_reversed(&forward, &up, &route->rotation_44);
                }
                rotation_along_direction_with_roll(rotation, &forward, &up);
                (*(FieldCameraState *)&camera_request).flags_02 |= 0x4000;
                (*(FieldCameraState *)&camera_request).rotation[0] = rotation[0];
                (*(FieldCameraState *)&camera_request).rotation[1] = rotation[1];
                (*(FieldCameraState *)&camera_request).rotation[2] = rotation[2];
                height = player_variant_camera_value();
                (*(FieldCameraState *)&camera_request).flags_02 |= 4;
                (*(FieldCameraState *)&camera_request).speed = 0.0f;
                (*(FieldCameraState *)&camera_request).height = height;
                (*(FieldCameraState *)&camera_request).scale = 4.0f;
                (*(FieldCameraState *)&camera_request).flag_01 &= ~1;
                result = 1;
            }
        }
    }
    return result;
}

/* --- 0x80095910: follow camera step --- */

#define ANCHOR(owner) ((struct CameraFollowStepAnchor *)HOST((owner)->anchor_1B8))

#define TARGET(camera) ((CameraFollowDispatchCameraTarget *)HOST((camera)->target_108))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the player object
 * player_actor (a 0x270-byte actor payload) keeps its retail layout, so its collision
 * slot (+0x1B8) holds a guest address (guest.h), read through HOST(); the collision
 * node keeps the decomp's view. The camera state field_camera_state keeps its retail layout
 * (camera_state.h), so the main collision volume list at +0x108 is a guest address,
 * read through HOST(), and +0x10C holds camera_input_step's s32 input step (the decomp's
 * `void *` result put an 8-byte word at host +0x110).
 * The ground query (ground_heights_below) is a 0x18-byte result that ground_floor_in_pool fills up to
 * +0x16 (selectors at +0x12, +0x14, +0x16); the decomp's local stopped at 0x14 bytes,
 * so the host stored selectors past it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * While the player's collision has both flags 0x1800 set the camera only marks itself
 * (flag 0x20); when that clears it restores the default follow settings. Then it
 * tracks the player (camera_actor_pose), re-bases the follow point when the player stops,
 * places the focus and eye around it (raised to stay 12 units clear), clamps the eye
 * to the ground height, and eases the view lift.
 *
 * With --camera-control (an addition, off by default) the probes reach for the
 * player's tilt and zoom of the wanted angle (+0x104) and distance (+0xD0), which are
 * put back once they have run, and for a while after the player moves the camera a
 * standing player's step takes the full resolve (camera_follow_heading_resolve) in place of
 * the heading step (src/features/camera/camera_control.c). With --mouse-camera (off by
 * default too) the mouse's turn joins the stick's before the probes run, and the eye is taken
 * along after them (src/features/camera/mouse_camera.c).
 */

/* Follows the tracked object and returns the squared distance the camera target moved. */
static inline f32 camera_follow_step_track(CameraFollowStepCamera *camera, s32 *rotation)
{
    f32 dy;
    f32 dx;
    f32 dz;

    if ((*(CameraFollowStepOwner * *)&player_actor) != 0) {
        camera_actor_pose((*(CameraFollowStepOwner * *)&player_actor), &camera->position_0C, rotation);
    }
    camera->yaw_3C = rotation[1] + 0x8000;
    dy = camera->previous_18.y - camera->position_0C.y;
    dx = camera->previous_18.x;
    dx -= camera->position_0C.x;
    dz = camera->previous_18.z - camera->position_0C.z;
    return dx * dx + dy * dy + dz * dz;
}

/* Keeps a point at least 12 units from the tracked object horizontally by raising it. */
static inline void camera_follow_step_lift(CameraFollowStepCamera *camera, Vec3f *point)
{
    f32 dy;
    f32 dx;
    f32 dz;
    f32 planar;
    f32 lift;
    f32 rise;

    dz = point->z - camera->position_0C.z;
    dx = point->x - camera->position_0C.x;
    dy = point->y - camera->base_F0.y;
    planar = dx * dx + dz * dz;
    if (dy * dy + planar < 144.0f) {
        rise = 0.5f * math_signed_sqrt(144.0f - planar);
        lift = camera->base_F0.y + rise;
        if (point->y < lift) {
            point->y = lift;
        }
    }
}

/* skies: --camera-control (src/features/camera/camera_control.c), off by default. */
extern int skies_camera_control(void);
extern int skies_camera_control_apply(f32 *distance, s32 *angle, int input_allowed);
/* skies: --mouse-camera (src/features/camera/mouse_camera.c), off by default: nothing without a turn. */
extern int skies_mouse_camera(void);
extern int skies_mouse_camera_placed(int walks);
extern s32 skies_mouse_camera_begin(const void *base, void *focus, void *eye, int wanted, int input_allowed, s32 request);
extern f32 skies_mouse_camera_height(const void *base, const void *focus);
extern f32 skies_mouse_camera_over(const void *focus, const void *eye);
extern void skies_mouse_camera_end(const void *base, const void *focus, void *eye);

void camera_follow_step(CameraFollowStepCamera *camera)
{
    s32 rotation[3];
    Vec3f offset;
    CameraFollowStepQuery query;
    s32 reset;
    f32 dx;
    f32 dz;
    f32 saved_limit;
    f32 limit;
    f32 area_distance;
    s32 area_angle;
    s32 controlled;
    s32 settling;

    if ((*(CameraFollowStepOwner * *)&player_actor)->anchor_1B8 != 0) {
        if ((ANCHOR((*(CameraFollowStepOwner * *)&player_actor))->flags_24 & 0x1800) == 0x1800) {
            camera->flags_02 |= 0x20;
            return;
        }
        if (camera->flags_02 & 0x20) {
            camera->x_7C = (*(LiveCamera *)&live_camera).position.x;
            camera->y_80 = (*(LiveCamera *)&live_camera).position.y;
            camera->z_84 = (*(LiveCamera *)&live_camera).position.z;
            camera->value_88 = (u16)(*(LiveCamera *)&live_camera).rotation_x;
            camera->value_8C = (u16)(*(LiveCamera *)&live_camera).rotation_y;
            camera->value_90 = (u16)(*(LiveCamera *)&live_camera).rotation_z;
            camera->field_04 = 4;
            camera->field_06 = 6;
            camera->speed_DC = 0.5f;
            camera->value_E0 = 0x100;
            camera->value_E4 = 0x78;
            camera->flags_02 &= ~0x20;
        }
    }
    controlled = 0;
    if ((camera->flags_02 & 0x10) == 0 && actor_has_script_target((*(CameraFollowStepOwner * *)&player_actor)) == 0) {
        camera->handle_10C = camera_input_step(1);
        controlled = 1;
    }
    /* skies: --camera-control: the player's tilt and zoom on the area's angle and distance
     * for this step's probes, put back after them (src/features/camera/camera_control.c). */
    area_distance = camera->limit_D0;
    area_angle = camera->angle_104;
    camera->handle_10C = skies_mouse_camera_begin(&camera->base_F0, &camera->focus_64, &camera->eye_4C, camera->angle_104,
                                                  controlled, camera->handle_10C);
    settling = skies_camera_control() &&
               skies_camera_control_apply(&camera->limit_D0, &camera->angle_104, controlled);
    reset = 0;
    switch (camera->mode_08) {
    case 0:
        if (0.010000001f > camera_follow_step_track(camera, rotation)) {
        } else {
            reset = 1;
            camera_follow_dispatch(camera);
            break;
        }
        /* fallthrough */
    case 1:
        camera->mode_08 = 2;
        /* fallthrough */
    case 2:
        if (0.010000001f > camera_follow_step_track(camera, rotation)) {
            saved_limit = camera->follow_limit_B8;
            camera->follow_limit_B8 = 0.0f;
            camera_follower_ease_toward(&camera->position_0C, &camera->follow_AC);
            camera->follow_limit_B8 = saved_limit;
            camera->base_F0.x = camera->follow_AC.x;
            camera->base_F0.y = camera->follow_AC.y + camera->height_34;
            camera->base_F0.z = camera->follow_AC.z;
            if (skies_mouse_camera()) {
                /* skies: --mouse-camera: retail's step, whose turn the side probes don't fight. */
                camera_follow_heading_step_with((CameraFollowHeadingStepCamera *)camera, !skies_mouse_camera_placed(0),
                                                settling);
            } else if (settling) {
                /* skies: --camera-control: standing still, the heading step keeps the old
                 * pitch and lets the distance only shrink; the full resolve takes the new. */
                camera_follow_heading_resolve((CameraFollowHeadingStepCamera *)camera);
            } else {
                camera_follow_heading_step(camera);
            }
            TARGET(camera)->flags_14 &= ~0x4000;
            break;
        }
        /* fallthrough */
    case 3:
        camera->mode_08 = 0;
        reset = 1;
        camera_follow_dispatch(camera);
        break;
    }
    camera->limit_D0 = area_distance; /* skies: --camera-control, as above */
    camera->angle_104 = area_angle;
    rotation_length_vector(&offset, camera->rotation_70, -camera->distance_D4);
    camera->focus_64.x = camera->base_F0.x + offset.x;
    camera->focus_64.y = camera->base_F0.y + offset.y;
    camera->focus_64.z = camera->base_F0.z + offset.z;
    camera_follow_step_lift(camera, &camera->focus_64);
    skies_mouse_camera_end(&camera->base_F0, &camera->focus_64, &camera->eye_4C);
    camera->eye_4C.x = camera->eye_4C.x + (camera->focus_64.x - camera->eye_4C.x) / 5.0f;
    camera->eye_4C.y = camera->eye_4C.y + (skies_mouse_camera_height(&camera->base_F0, &camera->focus_64) - camera->eye_4C.y) / 5.0f;
    camera->eye_4C.z = camera->eye_4C.z + (camera->focus_64.z - camera->eye_4C.z) / 5.0f;
    camera_follow_step_lift(camera, &camera->eye_4C);
    camera->eye_4C.y = skies_mouse_camera_over(&camera->focus_64, &camera->eye_4C);
    query.position.x = camera->eye_4C.x;
    query.position.y = camera->eye_4C.y;
    query.position.z = camera->eye_4C.z;
    ground_heights_below(0, &query, 1);
    if (query.valid != 0 && (query.flags & 0x400)) {
        camera->eye_4C.y = query.height;
    }
    collision_list_update_world(TARGET(camera));
    camera_input_step_ground(camera);
    dz = camera->eye_4C.z - camera->base_F0.z;
    dx = camera->eye_4C.x - camera->base_F0.x;
    if (dx * dx + dz * dz < 144.0f) {
        limit = 0.5f * -angle_sine_16bit(camera->rotation_70[0]);
    } else {
        limit = 0.0f;
    }
    camera->lift_FC += (12.0f * limit - camera->lift_FC) / 10.0f;
    camera->view_24.x = camera->base_F0.x;
    camera->view_24.y = camera->base_F0.y + camera->lift_FC;
    camera->view_24.z = camera->base_F0.z;
    if (reset) {
        skies_mouse_camera_placed(1); /* skies: he walks: the side probes may steer again */
        camera->previous_18.x = camera->position_0C.x;
        camera->previous_18.y = camera->position_0C.y;
        camera->previous_18.z = camera->position_0C.z;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80095DFC: set up the follow camera mode --- */

#define COLLISION(state) ((CameraFollowDispatchCameraTarget *)HOST((state)->collision_108))

/*
 * Departure from the decomp: the camera
 * state field_camera_state keeps its retail layout (camera_state.h), so the main collision
 * volume list at +0x108 is a guest address (guest.h), read through HOST(); the
 * decomp's 8-byte pointer moved the input step word to host +0x110.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Clears flag 0x8000 of the main resource, samples the player's position
 * (camera_actor_pose), sets 4.0/10.0 at +0xB8/+0xBC and clears the input step and camera
 * flag 0x20. With camera flag 4 it only places the focus; otherwise it resets the
 * velocity, pitch and distance limit (request flags 4, 0x400, 0x800) and the eye from
 * the defaults, then aims from the request's point (0x10/8), along its rotation
 * (0x20) or from the eye, clamped to the limit, and publishes the view in mode 4 (6
 * with camera flag 1).
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
void camera_follow_setup(MotionState *state, MotionInput *input)
{
    Vec3f direction;
    s32 angles[3];
    Vec3f branch_delta;
    Vec3f normal_delta;
    f32 focus_y;
    f32 focus_z;
    f32 focus_x;

    if (state->collision_108 != 0) {
        s16 flags;
        flags = COLLISION(state)->flags_14;
        COLLISION(state)->flags_14 = flags & ~0x8000;
    }

    if ((*(void * *)&player_actor) != 0) {
        camera_actor_pose((*(void * *)&player_actor), &state->position_ac, 0);
    }

    state->field_b8 = 4.0f;
    state->field_bc = 10.0f;
    state->resource_10c = 0;
    state->flags_02 &= (s16)~0x20;

    if ((state->flags_02 & 4) != 0) {
        focus_y = state->position_ac.y + state->velocity_30.y;
        focus_x = state->position_ac.x;
        focus_z = state->position_ac.z;
        goto finish;
    }

    if ((input->flags_02 & 4) == 0) {
        state->velocity_30.z = 0.0f;
        state->velocity_30.x = 0.0f;
        state->velocity_30.y = 14.0f;
    }

    state->rotation_70[2] = 0;
    state->field_fc = 0.0f;
    state->output_104 = state->input_100 = (input->flags_02 & 0x400)
        ? input->angle_5a : 0xF800;
    state->rotation_70[0] = state->input_100;

    state->limit_d0 = (input->flags_02 & 0x800)
        ? input->limit_5c : 50.0f;

    state->current_4C.x = (*(LiveCamera *)&live_camera).position.x;
    state->current_4C.y = (*(LiveCamera *)&live_camera).position.y;
    state->current_4C.z = (*(LiveCamera *)&live_camera).position.z;
    state->rotation_40[0] = (*(LiveCamera *)&live_camera).rotation_x & 0xffff;
    state->rotation_40[1] = (*(LiveCamera *)&live_camera).rotation_y & 0xffff;
    state->rotation_40[2] = (*(LiveCamera *)&live_camera).rotation_z & 0xffff;

    focus_y = state->position_ac.y + state->velocity_30.y;
    focus_x = state->position_ac.x;
    focus_z = state->position_ac.z;

    if ((input->flags_02 & 0x10) != 0) {
        state->output_64.x = focus_x + state->offset_58.x;
        state->output_64.y = state->position_ac.y + state->offset_58.y;
        state->output_64.z = state->position_ac.z + state->offset_58.z;
        input->flags_02 &= (s16)~0x10;
        input->flags_02 |= 8;
    }

    if ((input->flags_02 & 8) != 0) {
        branch_delta.x = focus_x - state->output_64.x;
        branch_delta.y = focus_y - state->output_64.y;
        branch_delta.z = focus_z - state->output_64.z;
        angle_pitch_and_yaw_of_vector(angles, &branch_delta);
        {
            f32 dy;
            f32 dz;
            f32 dx;
            dx = focus_x - state->output_64.x;
            dy = focus_y - state->output_64.y;
            dz = focus_z - state->output_64.z;
            state->distance_d4 = math_signed_sqrt(dx * dx + dy * dy + dz * dz);
        }
        if (state->limit_d0 < state->distance_d4) {
            state->distance_d4 = state->limit_d0;
            rotation_length_vector(&direction, angles,
                        -state->limit_d0);
            state->output_64.x = focus_x + direction.x;
            state->output_64.y = focus_y + direction.y;
            state->output_64.z = focus_z + direction.z;
        }
        state->rotation_70[0] = angles[0];
        state->rotation_70[1] = angles[1];
    } else if ((input->flags_02 & 0x20) != 0) {
        rotation_length_vector(&direction, state->rotation_70,
                    -state->limit_d0);
        state->output_64.x = focus_x + direction.x;
        state->output_64.y = focus_y + direction.y;
        state->output_64.z = focus_z + direction.z;
        state->distance_d4 = state->limit_d0;
    } else {
        normal_delta.x = focus_x - state->current_4C.x;
        normal_delta.y = focus_y - state->current_4C.y;
        normal_delta.z = focus_z - state->current_4C.z;
        angle_pitch_and_yaw_of_vector(state->rotation_70, &normal_delta);
        {
            f32 dy;
            f32 dz;
            f32 dx;
            dx = focus_x - state->current_4C.x;
            dy = focus_y - state->current_4C.y;
            dz = focus_z - state->current_4C.z;
            state->distance_d4 = math_signed_sqrt(dx * dx + dy * dy + dz * dz);
        }
        if (state->limit_d0 < state->distance_d4) {
            state->distance_d4 = state->limit_d0;
        }
        rotation_length_vector(&direction, state->rotation_70,
                    -state->distance_d4);
        state->output_64.x = focus_x + direction.x;
        state->output_64.y = focus_y + direction.y;
        state->output_64.z = focus_z + direction.z;
    }

finish:
    state->final_f0.x = focus_x;
    state->final_f0.y = focus_y;
    state->final_f0.z = focus_z;
    state->distance_cc = state->distance_d4;
    state->current_4C.x = state->output_64.x;
    state->current_4C.y = state->output_64.y;
    state->current_4C.z = state->output_64.z;
    state->rotation_40[0] = state->rotation_70[0];
    state->rotation_40[1] = state->rotation_70[1];
    state->rotation_40[2] = state->rotation_70[2];
    state->mode_04 = (state->flags_02 & 1) ? 6 : 4;
    state->subtype_06 = 6;
    state->scalar_dc = 0.5f;
    state->step_e0 = 0x100;
    state->timer_e4 = 0x78;
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x80096230: camera update entry: set motion mode 7 --- */

/* Update-table entry (field_camera_kind_updates[0/14/15]): sets motion mode word 7. */
/*
 * camera_update_set_mode7: camera update entry: set motion mode 7.
 *
 * Game: entries 0, 14 and 15 of the per-kind update table field_camera_kind_updates.
 * In: camera (the camera state).
 * Out: none.
 * Side effects: writes the word at +0x12C.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void camera_update_set_mode7(u8 *camera) {
    *(u16 *)(camera + 0x12c) = 7;
}

/* --- 0x8009623C: setup handler for camera kinds 0 and 14 --- */

/*
 * Departure from the decomp: the camera state field_camera_state keeps its retail layout (camera_state.h), so the main
 * resource at +0x108 is a guest address (guest.h), read through HOST(); the decomp's
 * 8-byte pointer moved the motion word to host +0x130.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Sets flag 0x8000 of the main resource when there is one and the motion word +0x12C
 * to 7.
 */

/* Setup-table entry (camera_kind_setup_handlers[0/14]): flags the target resource
   (0x8000) and sets motion mode word 7. */
void camera_kind0_setup(CameraKind0SetupParent *camera_task) {
    CameraKind12SetupChild *child = (CameraKind12SetupChild *)HOST(camera_task->child);

    if (child != 0) {
        s16 flags = child->flags;
        child->flags = flags | 0x8000;
    }
    camera_task->state = 7;
}

/* --- 0x80096260: applies a pending view request (camera_request) to the camera state --- */

extern void skies_load_where_saved_camera_request(u8 *request);

/*
 * camera_apply_view_request: apply a pending view request to the camera.
 *
 * Game: the field camera task's step for a new request (camera_request): resets the camera
 *   state from the live_camera defaults, copies the optional fields the option bits select,
 *   and runs the kind's setup handler. Scene scripts ask for one with the camera commands
 *   (camera_view_request_start); a field's camera at a spot comes from the script entries
 *   trigger lines along the way run, not from the spot.
 * In: the camera state; the request.
 * Out: none.
 * Side effects: writes the camera state. With --load-where-saved (decision 0033), the first
 *   request after a load's placement is swapped for the one the camera took before the save,
 *   and each request is remembered for the next save (src/features/saves/load_where_saved.c).
 * Confirmed: traced in a run (the balcony of Alfonso's ship, route 101b: the walk takes kind 3
 *   from M06100 on the ladder; the load takes the scene's kind 1 aimed at the save room), 2026-11-20
 */
void camera_apply_view_request(CameraApplyViewRequestState *state, CameraApplyViewRequestInput *input) {
    Vec3f rotation;
    s16 zero = 0;
    skies_load_where_saved_camera_request((u8 *)input); /* skies: --load-where-saved (decision 0033) */

    state->field_08 = zero;
    state->vec_4C.x = live_camera.position.x;
    state->vec_4C.y = live_camera.position.y;
    state->vec_4C.z = live_camera.position.z;
    state->field_40 = live_camera.rotation_x & 0xFFFF;
    state->field_44 = live_camera.rotation_y & 0xFFFF;
    state->field_48 = live_camera.rotation_z & 0xFFFF;
    state->vec_7C.x = live_camera.position.x;
    state->vec_7C.y = live_camera.position.y;
    state->vec_7C.z = live_camera.position.z;
    state->field_88 = live_camera.rotation_x & 0xFFFF;
    state->field_8C = live_camera.rotation_y & 0xFFFF;
    state->field_90 = live_camera.rotation_z & 0xFFFF;

    /* Kinds 15 and above fall back to kind 0. */
    if ((s8)input->kind >= 0xF) {
        state->kind = zero;
        camera_basis_rebuild(state);
        state->flags |= input->flags & 1;
    } else {
        camera_basis_to_rotation(state);
        state->kind = (s8)input->kind;
        state->vec_64.x = live_camera.position.x;
        state->vec_64.y = live_camera.position.y;
        state->vec_64.z = live_camera.position.z;
        state->field_70 = live_camera.rotation_x & 0xFFFF;
        state->field_74 = live_camera.rotation_y & 0xFFFF;
        state->field_78 = live_camera.rotation_z & 0xFFFF;

        if (player_actor != 0) {
            camera_actor_pose(player_actor, &state->vec_0C, &rotation);
        }
        /* rotation is unset when the anchor is null; field_camera_task prevents that. */
        state->field_3C = *(u32 *)&rotation.y;
        state->vec_30.z = 0.0f;
        state->vec_30.y = 0.0f;
        state->vec_30.x = 0.0f;
        state->flags &= ~3;
        state->flags |= input->flags & 3;

        if ((input->options & 2) != 0) {
            state->vec_0C.x = input->vec_04.x;
            state->vec_0C.y = input->vec_04.y;
            state->vec_0C.z = input->vec_04.z;
        }
        if ((input->options & 4) != 0) {
            state->vec_30.x = input->vec_10.x;
            state->vec_30.y = input->vec_10.y;
            state->vec_30.z = input->vec_10.z;
        }
        if ((input->options & 8) != 0) {
            state->vec_64.x = input->vec_1C.x;
            state->vec_64.y = input->vec_1C.y;
            state->vec_64.z = input->vec_1C.z;
        }
        if ((input->options & 0x10) != 0) {
            state->vec_58.x = input->vec_28.x;
            state->vec_58.y = input->vec_28.y;
            state->vec_58.z = input->vec_28.z;
        } else {
            state->vec_58.x = state->vec_4C.x - state->vec_0C.x;
            state->vec_58.y = state->vec_4C.y - state->vec_0C.y;
            state->vec_58.z = state->vec_4C.z - state->vec_0C.z;
        }
        if ((input->options & 0x20) != 0) {
            state->field_70 = input->field_34;
            state->field_74 = input->field_38;
            state->field_78 = input->field_3C;
        }
        if ((input->options & 0x4000) != 0) {
            rotation_turn_fixed_pair(&state->field_94, &state->field_A0, input->rotation);
        } else {
            f32 fallback_one;
            f32 fallback_zero;

            /* Scene id 0x1C, variant 'a': flipped up vector. */
            if (*(s32 *)party_route == 0x1C &&
                (s8)party_route[8] == 0x61) {
                state->field_A4 = -1.0f;
            } else {
                state->field_A4 = 1.0f;
            }
            fallback_one = 1.0f;
            fallback_zero = 0.0f;
            state->field_A8 = fallback_zero;
            state->field_A0 = fallback_zero;
            state->field_98 = fallback_zero;
            state->field_94 = fallback_zero;
            state->field_9C = fallback_one;
        }
    }

    state->field_12C = zero;
    /* Per-kind setup handler. */
    camera_kind_setup_handlers[state->kind](state, input);
}

/* --- 0x80096570: initialise the camera state --- */

static CameraCapsuleTemplate camera_capsule_template = { { 0.0f, -20.0f, 0.0f }, 0.0f, 5.0f, 0.0f, 5.0f };

#define RESOURCE(state) ((CameraStateInitResource *)HOST((state)->resource_108))

#define CAMERA_STATE_INIT_MARKER(state) ((CameraStateInitResource *)HOST((state)->marker_128))

/*
 * Departure from the decomp (camera_marker_sphere_template and camera_request are extern): the
 * camera's marker and main resources are collision volume lists (collision_list_new_sphere,
 * collision_list_new_capsule), which keep their retail layout (collision_list_update_world, collision_list_new_box), so the
 * main resource's callback (+0x00) is the retail function address of camera_resource_callback
 * and its position word (+0x18) the guest address of the state's anchor (guest.h),
 * stored with GUEST(); the decomp's 8-byte callback moved the mode, kind and flags
 * to host +0x14..+0x18. The camera state field_camera_state keeps its retail layout
 * (camera_state.h), so the two resources are stored at +0x108 and +0x128 as guest
 * addresses, which field_camera_task_create clears and field_camera_task releases there; the decomp's
 * 8-byte pointers moved every field after +0x108 (the marker, the defaults block,
 * +0x16C).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Creates the marker resource from the unit's sphere template (collision_list_new_sphere, mask
 * 0x2800, id 2) and the main resource from its capsule template (collision_list_new_capsule, same
 * mask and id, positioned at the state's anchor +0x64, callback camera_resource_callback),
 * registers and places it (collision_sorted_node_insert, collision_list_update_world) and clears +0xEC. With the
 * selector field_camera_init_state at 1 it disables the resource (flag 0x8000; mode 7 also
 * clears +0x11C, +0x110 and +0x04) and moves the task to state 2; otherwise it
 * disables the resource, loads the default motion, resets the state, requests mode
 * 0xE when field_stage_path is empty and moves to state 1. Clears +0x16C and sets the
 * selector to 2.
 */

/* The camera module's private data: the two widget templates, its two
 * per-mode camera handler tables (used by the module's other functions) and
 * the camera request record, translation-unit-local in retail (one section
 * base). */

void camera_state_init(CameraStateInitObject *object, CameraStateInitState *state)
{
    s16 mode;

    state->marker_128 = GUEST(collision_list_new_sphere(&camera_marker_sphere_template));
    CAMERA_STATE_INIT_MARKER(state)->mode_10 = 0x2800;
    CAMERA_STATE_INIT_MARKER(state)->kind_12 = 2;
    state->resource_108 = GUEST(collision_list_new_capsule(&camera_capsule_template));
    RESOURCE(state)->mode_10 = 0x2800;
    RESOURCE(state)->kind_12 = 2;
    RESOURCE(state)->owner_18 = GUEST(state->anchor_64);
    RESOURCE(state)->callback_00 = GUEST((void *)camera_resource_callback);
    collision_sorted_node_insert(RESOURCE(state));
    collision_list_update_world(RESOURCE(state));
    state->field_EC = 0;

    if (field_camera_init_state == 1) {
        mode = state->mode_00;
        switch (mode) {
        case 0:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
            if (state->resource_108 != 0) {
                RESOURCE(state)->flags_14 |= 0x8000;
            }
            break;
        case 7:
            state->field_11C = 0;
            state->field_110 = 0;
            state->field_04 = 0;
            if (state->resource_108 != 0) {
                RESOURCE(state)->flags_14 |= 0x8000;
            }
            break;
        }
        object->state_19 = 2;
    } else {
        RESOURCE(state)->flags_14 = 0x8000;
        state->defaults_12C = camera_default_request;
        state->defaults_12C.field_74 = 3;
        state->defaults_12C.field_76 = 2;
        state->defaults_12C.field_98 = 0.0f;
        state->defaults_12C.field_90 = 0.0f;
        state->defaults_12C.field_94 = 0.0f;
        state->defaults_12C.field_80 = 0.0f;
        state->defaults_12C.field_8C = 0;
        state->defaults_12C.field_88 = 0;
        state->defaults_12C.field_84 = 0;
        state->defaults_12C.field_78 = 0.0f;
        state->defaults_12C.field_7C = 0.0f;
        state->field_04 = 0;
        state->field_06 = 0;
        state->field_DC = 0.5f;
        state->field_E0 = 0x100;
        state->field_E4 = 0x78;
        state->field_02 = 0;
        state->mode_00 = 0;
        state->field_0A = 0;
        if (field_stage_path[0] == 0) {
            (*(FieldCameraState *)&camera_request).mode = 0xE;
            (*(FieldCameraState *)&camera_request).flags_02_u16 = 0;
            (*(FieldCameraState *)&camera_request).flag_01 = 0;
        }
        object->state_19 = 1;
    }
    state->flag_16C = 0;
    field_camera_init_state = 2;
}

/* --- 0x800967F0: initialise a camera kind's motion header --- */

/*
 * camera_motion_state_init: initialise a camera kind's motion header.
 *
 * Game: stores the two halfwords at +4 and +6 and the defaults of the scalar (+0xDC), step (+0xE0
 *   = 0x100) and timer (+0xE4 = 0x78).
 * In: state, first, second.
 * Out: none.
 * Side effects: writes the state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void camera_motion_state_init(CameraMotionStateInitMotionState* state, int first_wide, int second_wide) { u16 first = (u16)first_wide; u16 second = (u16)second_wide; /* skies: narrowed on entry, as on PowerPC */
    state->field_04 = first;
    state->field_06 = second;
    state->scalar_DC = 0.5f;
    state->step_E0 = 0x100;
    state->timer_E4 = 0x78;
}

/* --- 0x80096814: camera state update --- */

/* Effective flags: GC/1.3 defaults + -opt nopropagation (required). */

/* Same algorithm as angle_step_toward_scaled with a fixed 0x1000 range: step a 16-bit angle toward target. */
static inline int camera_state_update_approach_angle(int current, int step, int target) {
    int offset = 0x8000 - (u16)current;
    u16 wrapped = target + offset;
    int delta = wrapped - 0x8000;

    if (delta == 0) {
        return target;
    }
    if (delta < 0) {
        delta = -delta;
        step = -step;
    }
    if (delta >= 0x1000) {
        return current + step;
    }
    step = step * delta / 0x1000;
    if (step != 0) {
        return current + step;
    }
    return target;
}
static inline void ramp(CameraStateUpdateCamera *camera) {
    if ((4.0f > camera->speed || camera->delay == 0) &&
        12.0f > camera->speed) {
        camera->speed += 0.5f;
    }
    if (camera->turn_speed < 0x600) camera->turn_speed += 0x100;
    if (camera->delay > 0) camera->delay--;
}
static inline void follow_position(CameraStateUpdateCamera *camera) {
    if (vector_step_toward(&camera->position, &camera->target_position,
                    camera->speed, 8.0f) != 0) {
        camera->state = camera->next_state;
    }
    camera->result = camera_rotation_from_basis(camera->rotation, &camera->target,
                                &camera->position, &camera->basis);
    camera_submit_request(&camera->position, camera->rotation, camera->input);
    ramp(camera);
}
static inline void follow_rotation(CameraStateUpdateCamera *camera) {
    int rotation[3];
    int reached = vector_step_toward(&camera->position, &camera->target_position, camera->speed, 8.0f);
    camera->result = camera_rotation_from_basis(rotation, &camera->target, &camera->position, &camera->basis);
    camera->rotation[0] = camera_state_update_approach_angle(camera->rotation[0], camera->turn_speed, rotation[0]);
    camera->rotation[1] = camera_state_update_approach_angle(camera->rotation[1], camera->turn_speed, rotation[1]);
    if (reached != 0 && rotation[0] == camera->rotation[0] && rotation[1] == camera->rotation[1]) {
        camera->state = camera->next_state;
    }
    camera_submit_request(&camera->position, camera->rotation, camera->input);
    ramp(camera);
}
void camera_state_update(CameraStateUpdateCamera *camera) {
    switch (camera->state) {
    case 1:
        camera->result = camera_negated_turn_angle(camera->target_rotation, &camera->basis);
        camera_submit_request(&camera->target_position, camera->target_rotation, camera->input);
        camera->position.x = camera->target_position.x;
        camera->position.y = camera->target_position.y;
        camera->position.z = camera->target_position.z;
        break;
    case 2:
        camera->rotation[0] = camera_state_update_approach_angle(camera->rotation[0], camera->turn_speed, camera->target_rotation[0]);
        camera->rotation[1] = camera_state_update_approach_angle(camera->rotation[1], camera->turn_speed, camera->target_rotation[1]);
        if (vector_step_toward(&camera->position, &camera->target_position, camera->speed, 8.0f) != 0 &&
            camera->rotation[0] == camera->target_rotation[0] && camera->rotation[1] == camera->target_rotation[1]) {
            camera->state = camera->next_state;
        }
        camera->result = camera_negated_turn_angle(camera->rotation, &camera->basis);
        camera_submit_request(&camera->position, camera->rotation, camera->input);
        ramp(camera);
        break;
    case 3:
        follow_position(camera);
        break;
    case 4:
        follow_rotation(camera);
        break;
    case 5:
        camera->result = camera_negated_turn_angle(camera->rotation, &camera->basis);
        camera_submit_request(&camera->position, camera->rotation, camera->input);
        break;
    case 6:
        camera->position.x = camera->target_position.x;
        camera->position.y = camera->target_position.y;
        camera->position.z = camera->target_position.z;
        camera->result = camera_rotation_from_basis(camera->rotation, &camera->target, &camera->position, &camera->basis);
        camera_submit_request(&camera->position, camera->rotation, camera->input);
        break;
    case 7:
        follow_position(camera);
        break;
    }
}

/* --- 0x80096DA4: the field camera task --- */

/*
 * Departure from the decomp: the camera state
 * field_camera_state keeps its retail layout (camera_state.h), so the main resource
 * (+0x108) and the marker (+0x128) are guest addresses (guest.h), released through
 * HOST(); the decomp's 8-byte pointers moved the marker and the motion word +0x12C to
 * host +0x130 and +0x138, where field_camera_task_create does not clear them. The task reaches the
 * state through its slot 0 (task.h), a host pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * With the shutdown flag camera_task_stopped set the task enters state 0xFF. Otherwise, in
 * states 0xFE/0, it waits for a pending request (or selector 1) and the player, then
 * initialises the state (camera_state_init); a pending request is applied (camera_apply_view_request) and
 * consumed. State 1 loads the default motion until a kind is set; state 2 runs the
 * kind's handler (field_camera_kind_updates) and camera_state_update. Any other state releases both
 * resources, resets the request and selector, drops the state and kills the task.
 */

void field_camera_task(FieldCameraTaskObject *object) {
    FieldCameraTaskState *state = object->state_24;
    s16 mode;

    if (camera_task_stopped != 0) {
        object->state_19 = 0xFF;
    } else {
        if (object->state_19 == 0xFE || object->state_19 == 0) {
            if (((*(FieldCameraState *)&camera_request).mode_s8 < 0 && field_camera_init_state != 1) || player_actor == 0) {
                return;
            }
            camera_state_init(object, state);
            state->field_12C = 0;
        }
        if ((*(FieldCameraState *)&camera_request).mode_s8 >= 0) {
            camera_apply_view_request(state, &(*(FieldCameraState *)&camera_request));
            (*(FieldCameraState *)&camera_request).mode_s8 = -1;
            (*(FieldCameraState *)&camera_request).flags_02 = 0;
            (*(FieldCameraState *)&camera_request).flag_01 = 0;
        }
    }

    switch (object->state_19) {
    case 1:
        if (state->kind != 0) {
            state->field_08 = 0;
            object->state_19 = 2;
        } else {
            state->vec_7C.x = live_camera.position.x;
            state->vec_7C.y = live_camera.position.y;
            state->vec_7C.z = live_camera.position.z;
            state->field_88 = live_camera.rotation_x & 0xFFFF;
            state->field_8C = live_camera.rotation_y & 0xFFFF;
            state->field_90 = live_camera.rotation_z & 0xFFFF;
            state->field_12C = 7;
            camera_submit_request(&state->vec_7C, &state->field_88, &state->field_12C);
            break;
        }
        /* fallthrough */
    case 2:
        mode = state->kind;
        if (mode != 0 && mode < 0xF) {
            field_camera_kind_updates[mode](state);
            camera_state_update(state);
            state->field_12C = 3;
        } else {
            state->vec_7C.x = live_camera.position.x;
            state->vec_7C.y = live_camera.position.y;
            state->vec_7C.z = live_camera.position.z;
            state->field_88 = live_camera.rotation_x & 0xFFFF;
            state->field_8C = live_camera.rotation_y & 0xFFFF;
            state->field_90 = live_camera.rotation_z & 0xFFFF;
            camera_submit_request(&state->vec_7C, &state->field_88, &state->field_12C);
            object->state_19 = 1;
        }
        break;
    default:
        if (state->resource_108 != 0) {
            collision_sorted_node_remove(HOST(state->resource_108));
            state->resource_108 = 0;
        }
        if (state->marker_128 != 0) {
            arena_free_list0_clone(HOST(state->marker_128));
            state->marker_128 = 0;
        }
        field_camera_init_state = 0;
        (*(FieldCameraState *)&camera_request).mode_s8 = -1;
        (*(FieldCameraState *)&camera_request).flags_02 = 0;
        (*(FieldCameraState *)&camera_request).flag_01 = 0;
        camera_task_stopped = 1;
        object->state_24 = 0;
        object->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x8009701C: camera request: set a signed byte --- */

/*
 * camera_request_set_opt1000_byte: camera request: set a signed byte.
 *
 * Game: one of the setters the script commands use to fill the camera request record camera_request
 *   before the camera takes it (camera_apply_view_request); stores a signed byte and sets option
 *   bit 0x1000 of the request's flags.
 * In: the value(s).
 * Out: none.
 * Side effects: writes the request record.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what the
 *   field does to the camera is not worked out
 */
void camera_request_set_opt1000_byte(int value_wide) { s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    FieldCameraState *state = &(*(FieldCameraState *)&camera_request);
    s32 flags = state->flags_02 | 0x1000;

    state->value_60 = value;
    state->flags_02 = flags;
}

/* --- 0x8009703C: camera request: set a 16-bit value and two scalars (each at least lbl_80348B80) --- */

/*
 * camera_request_set_opt1000_value_scalars: camera request: set a 16-bit value and two scalars (each at least lbl_80348B80).
 *
 * Game: one of the setters the script commands use to fill the camera request record camera_request
 *   before the camera takes it (camera_apply_view_request); stores a 16-bit value and two scalars
 *   (each at least lbl_80348B80) and sets option bit 0x1000 of the request's flags.
 * In: the value(s).
 * Out: none.
 * Side effects: writes the request record.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what the
 *   field does to the camera is not worked out
 */
void camera_request_set_opt1000_value_scalars(int value_wide, f32 scalar0, f32 scalar1) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    FieldCameraState* state = &(*(FieldCameraState *)&camera_request);
    f32 threshold0 = 0.0f;
    s16 flags = state->flags_02;
    int clamp0 = threshold0 >= scalar0;

    state->value_60 = value;
    state->flags_02 = flags | 0x1000;
    if (clamp0) {
        scalar0 = 1.0f;
    }
    (*(FieldCameraState *)&camera_request).scalar_54 = scalar0;
    if (1.0f > scalar1) {
        scalar1 = 1.0f;
    }
    (*(FieldCameraState *)&camera_request).scalar_5C = scalar1;
}

/* --- 0x80097094: camera request: set the value at +0x60 and the scalar at +0x64 --- */

/* Request setter on camera_request (see camera_view_request_start): value at +0x60, scalar at +0x64, option bit 0x1000. */
/*
 * camera_request_set_opt1000_value_scalar: camera request: set the value at +0x60 and the scalar at +0x64.
 *
 * Game: one of the setters the script commands use to fill the camera request record camera_request
 *   before the camera takes it (camera_apply_view_request); stores the value at +0x60 and the
 *   scalar at +0x64 and sets option bit 0x1000 of the request's flags.
 * In: the value(s).
 * Out: none.
 * Side effects: writes the request record.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what the
 *   field does to the camera is not worked out
 */
void camera_request_set_opt1000_value_scalar(int value_wide, f32 scalar) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 flags = (*(FieldCameraState *)&camera_request).flags_02;

    (*(FieldCameraState *)&camera_request).value_60 = value;
    (*(FieldCameraState *)&camera_request).flags_02 = (u16)flags | 0x1000;
    (*(FieldCameraState *)&camera_request).scalar_64 = scalar;
}

/* --- 0x800970B4: camera request: set the values at +0x68 and +0x6A and the scalar at +0x6C --- */

/* Request setter on camera_request (see camera_view_request_start): values at +0x68/+0x6A, scalar at +0x6C, option bit 0x2000. */
/*
 * camera_request_set_opt2000_values_scalar: camera request: set the values at +0x68 and +0x6A and the scalar at +0x6C.
 *
 * Game: one of the setters the script commands use to fill the camera request record camera_request
 *   before the camera takes it (camera_apply_view_request); stores the values at +0x68 and +0x6A
 *   and the scalar at +0x6C and sets option bit 0x2000 of the request's flags.
 * In: the value(s).
 * Out: none.
 * Side effects: writes the request record.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what the
 *   field does to the camera is not worked out
 */
void camera_request_set_opt2000_values_scalar(int value0_wide, int value1_wide, f32 scalar) { s16 value0 = (s16)value0_wide; s16 value1 = (s16)value1_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 flags = (*(FieldCameraState *)&camera_request).flags_02;

    (*(FieldCameraState *)&camera_request).value0_68 = value0;
    (*(FieldCameraState *)&camera_request).flags_02 = (u16)flags | 0x2000;
    (*(FieldCameraState *)&camera_request).value1_6A = value1;
    (*(FieldCameraState *)&camera_request).scalar_6C = scalar;
}

/* --- 0x800970D8: camera request: set the values at +0x60 and +0x62 and the scalar at +0x64 --- */

/* Request setter on camera_request (see camera_view_request_start): values at +0x60/+0x62, scalar at +0x64, option bit 0x1000. */
/*
 * camera_request_set_opt1000_values_scalar: camera request: set the values at +0x60 and +0x62 and the scalar at +0x64.
 *
 * Game: one of the setters the script commands use to fill the camera request record camera_request
 *   before the camera takes it (camera_apply_view_request); stores the values at +0x60 and +0x62
 *   and the scalar at +0x64 and sets option bit 0x1000 of the request's flags.
 * In: the value(s).
 * Out: none.
 * Side effects: writes the request record.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what the
 *   field does to the camera is not worked out
 */
void camera_request_set_opt1000_values_scalar(int value0_wide, int value1_wide, f32 scalar) { s16 value0 = (s16)value0_wide; s16 value1 = (s16)value1_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 flags = (*(FieldCameraState *)&camera_request).flags_02;

    (*(FieldCameraState *)&camera_request).value_60 = value0;
    (*(FieldCameraState *)&camera_request).flags_02 = (u16)flags | 0x1000;
    (*(FieldCameraState *)&camera_request).value1_62 = value1;
    (*(FieldCameraState *)&camera_request).scalar_64 = scalar;
}

/* --- 0x800970FC: camera request: set the scalar at +0x50 --- */

/* Request setter on camera_request (see camera_view_request_start): scalar at +0x50, option bit 0x80. */
/*
 * camera_request_set_scalar50: camera request: set the scalar at +0x50.
 *
 * Game: one of the setters the script commands use to fill the camera request record camera_request
 *   before the camera takes it (camera_apply_view_request); stores the scalar at +0x50 and sets
 *   option bit 0x80 of the request's flags.
 * In: the value(s).
 * Out: none.
 * Side effects: writes the request record.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what the
 *   field does to the camera is not worked out
 */
void camera_request_set_scalar50(f32 scalar) {
    s16 flags = (*(FieldCameraState *)&camera_request).flags_02;

    (*(FieldCameraState *)&camera_request).scalar_50 = scalar;
    (*(FieldCameraState *)&camera_request).flags_02 = (u16)flags | 0x80;
}

/* --- 0x80097118: camera request: set the scalar at +0x4C --- */

/* Request setter on camera_request (see camera_view_request_start): scalar at +0x4C, option bit 0x40. */
/*
 * camera_request_set_scalar4c: camera request: set the scalar at +0x4C.
 *
 * Game: one of the setters the script commands use to fill the camera request record camera_request
 *   before the camera takes it (camera_apply_view_request); stores the scalar at +0x4C and sets
 *   option bit 0x40 of the request's flags.
 * In: the value(s).
 * Out: none.
 * Side effects: writes the request record.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what the
 *   field does to the camera is not worked out
 */
void camera_request_set_scalar4c(f32 scalar) {
    s16 flags = (*(FieldCameraState *)&camera_request).flags_02;

    (*(FieldCameraState *)&camera_request).scalar = scalar;
    (*(FieldCameraState *)&camera_request).flags_02 = (u16)flags | 0x40;
}

/* --- 0x80097134: camera request: set the angle at +0x5A --- */

/* Request setter on camera_request (see camera_view_request_start): angle at +0x5A, option bit 0x400. */
/*
 * camera_request_set_angle: camera request: set the angle at +0x5A.
 *
 * Game: one of the setters the script commands use to fill the camera request record camera_request
 *   before the camera takes it (camera_apply_view_request); stores the angle at +0x5A and sets
 *   option bit 0x400 of the request's flags.
 * In: the value(s).
 * Out: none.
 * Side effects: writes the request record.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what the
 *   field does to the camera is not worked out
 */
void camera_request_set_angle(int value_wide) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 flags = (*(FieldCameraState *)&camera_request).flags_02;

    (*(FieldCameraState *)&camera_request).angle = value;
    (*(FieldCameraState *)&camera_request).flags_02 = (u16)flags | 0x400;
}

/* --- 0x80097150: camera request: set the value at +0x58 --- */

/* Request setter on camera_request (see camera_view_request_start): value at +0x58, option bit 0x200. */
/*
 * camera_request_set_value58: camera request: set the value at +0x58.
 *
 * Game: one of the setters the script commands use to fill the camera request record camera_request
 *   before the camera takes it (camera_apply_view_request); stores the value at +0x58 and sets
 *   option bit 0x200 of the request's flags.
 * In: the value(s).
 * Out: none.
 * Side effects: writes the request record.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what the
 *   field does to the camera is not worked out
 */
void camera_request_set_value58(int value_wide) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 flags = (*(FieldCameraState *)&camera_request).flags_02;

    (*(FieldCameraState *)&camera_request).value_58 = value;
    (*(FieldCameraState *)&camera_request).flags_02 = (u16)flags | 0x200;
}

/* --- 0x8009716C: camera request: set the value at +0x62 --- */

/* Request setter on camera_request (see camera_view_request_start): value at +0x62, option bit 0x1000. */
/*
 * camera_request_set_value62: camera request: set the value at +0x62.
 *
 * Game: one of the setters the script commands use to fill the camera request record camera_request
 *   before the camera takes it (camera_apply_view_request); stores the value at +0x62 and sets
 *   option bit 0x1000 of the request's flags.
 * In: the value(s).
 * Out: none.
 * Side effects: writes the request record.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what the
 *   field does to the camera is not worked out
 */
void camera_request_set_value62(int value_wide) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 flags = (*(FieldCameraState *)&camera_request).flags_02;

    (*(FieldCameraState *)&camera_request).value1_62 = value;
    (*(FieldCameraState *)&camera_request).flags_02 = (u16)flags | 0x1000;
}

/* --- 0x80097188: camera request: set the scalars at +0x54 and +0x5C --- */

/* Request setter on camera_request (see camera_view_request_start): scalars at +0x54 and +0x5C, option bit 0x800. */
/*
 * camera_request_set_scalars54_5c: camera request: set the scalars at +0x54 and +0x5C.
 *
 * Game: one of the setters the script commands use to fill the camera request record camera_request
 *   before the camera takes it (camera_apply_view_request); stores the scalars at +0x54 and +0x5C
 *   and sets option bit 0x800 of the request's flags.
 * In: the value(s).
 * Out: none.
 * Side effects: writes the request record.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what the
 *   field does to the camera is not worked out
 */
void camera_request_set_scalars54_5c(f32 scalar0, f32 scalar1) {
    s16 flags = (*(FieldCameraState *)&camera_request).flags_02;

    (*(FieldCameraState *)&camera_request).scalar_54 = scalar0;
    (*(FieldCameraState *)&camera_request).flags_02 = (u16)flags | 0x800;
    (*(FieldCameraState *)&camera_request).scalar_5C = scalar1;
}

/* --- 0x800971A8: camera request: set the limit at +0x5C --- */

/* Request setter on camera_request (see camera_view_request_start): limit at +0x5C, option bit 0x800. */
/*
 * camera_request_set_limit: camera request: set the limit at +0x5C.
 *
 * Game: one of the setters the script commands use to fill the camera request record camera_request
 *   before the camera takes it (camera_apply_view_request); stores the limit at +0x5C and sets
 *   option bit 0x800 of the request's flags.
 * In: the value(s).
 * Out: none.
 * Side effects: writes the request record.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what the
 *   field does to the camera is not worked out
 */
void camera_request_set_limit(f32 scalar) {
    s16 flags = (*(FieldCameraState *)&camera_request).flags_02;

    (*(FieldCameraState *)&camera_request).scalar_5C = scalar;
    (*(FieldCameraState *)&camera_request).flags_02 = (u16)flags | 0x800;
}

/* --- 0x800971C4: camera request: set the scalar at +0x54 --- */

/* Request setter on camera_request (see camera_view_request_start): scalar at +0x54, option bit 0x100. */
/*
 * camera_request_set_scalar54: camera request: set the scalar at +0x54.
 *
 * Game: one of the setters the script commands use to fill the camera request record camera_request
 *   before the camera takes it (camera_apply_view_request); stores the scalar at +0x54 and sets
 *   option bit 0x100 of the request's flags.
 * In: the value(s).
 * Out: none.
 * Side effects: writes the request record.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what the
 *   field does to the camera is not worked out
 */
void camera_request_set_scalar54(f32 scalar) {
    s16 flags = (*(FieldCameraState *)&camera_request).flags_02;

    (*(FieldCameraState *)&camera_request).scalar_54 = scalar;
    (*(FieldCameraState *)&camera_request).flags_02 = (u16)flags | 0x100;
}

/* --- 0x800971E0: camera request: set the three words at +0x34 --- */

/* Request setter on camera_request (see camera_view_request_start): three words at +0x34..+0x3C, option bit 0x20. */
/*
 * camera_request_set_words34: camera request: set the three words at +0x34.
 *
 * Game: one of the setters the script commands use to fill the camera request record camera_request
 *   before the camera takes it (camera_apply_view_request); stores the three words at +0x34 and
 *   sets option bit 0x20 of the request's flags.
 * In: the value(s).
 * Out: none.
 * Side effects: writes the request record.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what the
 *   field does to the camera is not worked out
 */
void camera_request_set_words34(s32 value0, s32 value1, s32 value2) {
    s16 flags = (*(FieldCameraState *)&camera_request).flags_02;

    (*(FieldCameraState *)&camera_request).value0_34 = value0;
    (*(FieldCameraState *)&camera_request).flags_02 = (u16)flags | 0x20;
    (*(FieldCameraState *)&camera_request).value1_38 = value1;
    (*(FieldCameraState *)&camera_request).value2_3C = value2;
}

/* --- 0x80097204: camera request: set the vector at +0x28 --- */

/* Request setter on camera_request (see camera_view_request_start): vector at +0x28, option bit 0x10. */
/*
 * camera_request_set_vector28: camera request: set the vector at +0x28.
 *
 * Game: one of the setters the script commands use to fill the camera request record camera_request
 *   before the camera takes it (camera_apply_view_request); stores the vector at +0x28 and sets
 *   option bit 0x10 of the request's flags.
 * In: the value(s).
 * Out: none.
 * Side effects: writes the request record.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what the
 *   field does to the camera is not worked out
 */
void camera_request_set_vector28(f32 scalar0, f32 scalar1, f32 scalar2) {
    s16 flags = (*(FieldCameraState *)&camera_request).flags_02;

    (*(FieldCameraState *)&camera_request).scalar0_28 = scalar0;
    (*(FieldCameraState *)&camera_request).flags_02 = (u16)flags | 0x10;
    (*(FieldCameraState *)&camera_request).scalar1_2C = scalar1;
    (*(FieldCameraState *)&camera_request).scalar2_30 = scalar2;
}

/* --- 0x80097228: camera request: set the vector at +0x1C --- */

/* Request setter on camera_request (see camera_view_request_start): vector at +0x1C, option bit 0x8. */
/*
 * camera_request_set_vector1c: camera request: set the vector at +0x1C.
 *
 * Game: one of the setters the script commands use to fill the camera request record camera_request
 *   before the camera takes it (camera_apply_view_request); stores the vector at +0x1C and sets
 *   option bit 0x8 of the request's flags.
 * In: the value(s).
 * Out: none.
 * Side effects: writes the request record.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what the
 *   field does to the camera is not worked out
 */
void camera_request_set_vector1c(f32 scalar0, f32 scalar1, f32 scalar2) {
    s16 flags = (*(FieldCameraState *)&camera_request).flags_02;

    (*(FieldCameraState *)&camera_request).scalar0_1C = scalar0;
    (*(FieldCameraState *)&camera_request).flags_02 = (u16)flags | 0x8;
    (*(FieldCameraState *)&camera_request).scalar1_20 = scalar1;
    (*(FieldCameraState *)&camera_request).scalar2_24 = scalar2;
}

/* --- 0x8009724C: camera request: set the vector at +0x10 --- */

/* Request setter on camera_request (see camera_view_request_start): vector at +0x10, option bit 0x4. */
/*
 * camera_request_set_vector10: camera request: set the vector at +0x10.
 *
 * Game: one of the setters the script commands use to fill the camera request record camera_request
 *   before the camera takes it (camera_apply_view_request); stores the vector at +0x10 and sets
 *   option bit 0x4 of the request's flags.
 * In: the value(s).
 * Out: none.
 * Side effects: writes the request record.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what the
 *   field does to the camera is not worked out
 */
void camera_request_set_vector10(f32 scalar0, f32 scalar1, f32 scalar2) {
    s16 flags = (*(FieldCameraState *)&camera_request).flags_02;

    (*(FieldCameraState *)&camera_request).speed = scalar0;
    (*(FieldCameraState *)&camera_request).flags_02 = (u16)flags | 0x4;
    (*(FieldCameraState *)&camera_request).height = scalar1;
    (*(FieldCameraState *)&camera_request).scale = scalar2;
}

/* --- 0x80097270: camera request: set the eye vector at +0x04 --- */

/* Request setter on camera_request (see camera_view_request_start): eye vector at +0x04, option bit 0x2. */
/*
 * camera_request_set_eye: camera request: set the eye vector at +0x04.
 *
 * Game: one of the setters the script commands use to fill the camera request record camera_request
 *   before the camera takes it (camera_apply_view_request); stores the eye vector at +0x04 and
 *   sets option bit 0x2 of the request's flags.
 * In: the value(s).
 * Out: none.
 * Side effects: writes the request record.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what the
 *   field does to the camera is not worked out
 */
void camera_request_set_eye(f32 scalar0, f32 scalar1, f32 scalar2) {
    s16 flags = (*(FieldCameraState *)&camera_request).flags_02;

    (*(FieldCameraState *)&camera_request).scalar0_04 = scalar0;
    (*(FieldCameraState *)&camera_request).flags_02 = (u16)flags | 0x2;
    (*(FieldCameraState *)&camera_request).scalar1_08 = scalar1;
    (*(FieldCameraState *)&camera_request).scalar2_0C = scalar2;
}

/* --- 0x80097294: starts a new view request of the given kind --- */

/* Starts a new view request of the given kind: stores the kind and clears
   the option halfword and flag byte of camera_request. */
void camera_view_request_start(int value_wide) { u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    FieldCameraState* state = &camera_request;

    state->mode_s8 = value;
    state->flags_02 = 0;
    state->flag_01 = 0;
}

/* --- 0x800972AC: camera request: ask for kind 15 with no options --- */

/*
 * camera_request_set_kind15: camera request: ask for kind 15 with no options.
 *
 * Game: ends a scripted camera effect: sets the request's kind to 15 and clears its option flags.
 * In: none.
 * Out: none.
 * Side effects: writes camera_request.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void camera_request_set_kind15(void) {
    FieldCameraState* state = &camera_request;
    u8 value = 0xF;
    s16 flags = 0;

    state->mode_s8 = value;
    state->flags_02 = flags;
}

/* --- 0x800972C4: clear the camera request --- */

/*
 * camera_request_clear: clear the camera request.
 *
 * Game: when the field mode is set up: kind -1, no options, flag byte 0.
 * In: none.
 * Out: none.
 * Side effects: writes camera_request.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void camera_request_clear(void) {
    FieldCameraState* state = &camera_request;
    s16 flags = 0;

    state->mode_s8 = -1;
    state->flags_02 = flags;
    state->flag_01 = 0;
}

/* --- 0x800972E0: clears request flag 2 when enabled, sets it otherwise --- */

/* Clears request flag 2 when enabled, sets it otherwise. */
void camera_request_flag2_set(int enabled_wide) { s8 enabled = (s8)enabled_wide; /* skies: narrowed on entry, as on PowerPC */
    if (enabled == 0) {
        (*(FieldCameraState *)&camera_request).flag_01_s8 |= 2;
    } else {
        (*(FieldCameraState *)&camera_request).flag_01_s8 &= ~2;
    }
}

/* --- 0x80097318: camera request: set or clear flag bit 0 --- */

/* Sets (enabled != 0) or clears bit 0 of the camera request flags byte
 * (camera_request +1), which camera_apply_view_request copies into the camera state flags. */
/*
 * camera_request_set_flag0: camera request: set or clear flag bit 0.
 *
 * Game: bit 0 of the request's flag byte (+1), which camera_apply_view_request copies into the
 *   camera state.
 * In: enabled.
 * Out: none.
 * Side effects: writes camera_request +1.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void camera_request_set_flag0(int enabled_wide) { s8 enabled = (s8)enabled_wide; /* skies: narrowed on entry, as on PowerPC */
    if (enabled != 0) {
        (*(FieldCameraState *)&camera_request).flag_01 |= 1;
    } else {
        (*(FieldCameraState *)&camera_request).flag_01 &= (u8)~1;
    }
}

/* --- 0x80097350: enable or disable the field camera --- */

/* Camera state (field_camera_state) flag 0x8 is a "disabled" bit: set when
 * `enabled` is zero, cleared otherwise. */
/*
 * camera_set_enabled: enable or disable the field camera.
 *
 * Game: flag 0x8 of the camera state's flags (field_camera_state +2) is a "disabled" bit: cleared for a
 *   nonzero argument, set for 0. The ship's docking and take-off use it.
 * In: enabled.
 * Out: none.
 * Side effects: writes the flags.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void camera_set_enabled(int enabled) {
    if (enabled == 0) {
        (*(FieldCameraGate *)&field_camera_state).flags_02 |= 8;
    } else {
        (*(FieldCameraGate *)&field_camera_state).flags_02 &= ~8;
    }
}

/* --- 0x80097388: rebuild the basis vectors +0x94/+0xA0 from the saved rotation words --- */

/* Rebuild the basis vectors +0x94/+0xA0 from the saved rotation words. */

/* Restores the camera mode snapshot taken by camera_basis_to_rotation (+0x16C..+0x1C8).
 * camera_apply_view_request calls it for requested kinds >= 15 ("return to previous mode").
 * Kinds 0 and 7 are not restorable and become kind 0. */
void camera_basis_rebuild(CameraBasisRebuildState *state) {
    s16 kind;
    u16 copy_100;

    if ((s8)state->saved_kind >= 0xF) {
        /* "ERROR(retC): NO RETURN CAMERA MODE"; empty diagnostic, execution continues. */
        debug_print_compiled_out(camera_basis_rebuild_message);
    }

    state->kind = (s8)state->saved_kind;
    kind = state->kind;

    if (kind != 0 && kind != 7) {
        state->flags = state->saved_flags;
        state->field_e6 = state->saved_e6;
        state->vec0_x = state->saved_vec_x;
        state->vec0_y = state->saved_vec_y;
        state->vec0_z = state->saved_vec_z;
        state->field_30 = state->saved_30;
        state->field_34 = state->saved_34;
        state->field_38 = state->saved_38;
        state->field_3c = state->saved_3c;
        state->field_58 = state->saved_58;
        state->field_5c = state->saved_5c;
        state->field_60 = state->saved_60;
        state->field_64 = state->saved_64;
        state->field_68 = state->saved_68;
        state->field_6c = state->saved_6c;
        state->field_70 = state->saved_70;
        state->field_74 = state->saved_74;
        state->field_78 = state->saved_78;
        rotation_turn_fixed_pair(state->field_94, state->field_a0, state->saved_a0);
        state->field_d4 = state->saved_d4;
        state->field_d8 = state->saved_d8;
        copy_100 = state->saved_100;
        state->field_100 = copy_100;
        state->field_104 = copy_100;
        state->field_d0 = state->saved_d0;
    } else {
        state->kind = 0;
    }

    /* Flag 4: cleared by camera_basis_to_rotation, set again here. */
    state->flags |= 4;
}

/* --- 0x800974CC: convert the basis vectors +0x94/+0xA0 into three rotation words --- */

/* Convert the basis vectors +0x94/+0xA0 into three rotation words. */

/* Snapshots the current camera mode into +0x16C..+0x1C8 before camera_apply_view_request
 * switches to a new kind; camera_basis_rebuild restores it. */
void camera_basis_to_rotation(CameraBasisToRotationState *state) {
    s16 kind = state->kind;

    if (kind != 0) {
        state->saved_kind = kind;
        state->saved_flags = state->flags & 0xA;
        state->saved_e6 = state->field_e6;
        /* Kind 6 saves the alternate vector at +0xAC instead of +0x0C. */
        if (state->kind == 6) {
            state->saved_vec_x = state->vec1_x;
            state->saved_vec_y = state->vec1_y;
            state->saved_vec_z = state->vec1_z;
        } else {
            state->saved_vec_x = state->vec0_x;
            state->saved_vec_y = state->vec0_y;
            state->saved_vec_z = state->vec0_z;
        }
        state->saved_30 = state->field_30;
        state->saved_34 = state->field_34;
        state->saved_38 = state->field_38;
        state->saved_3c = state->field_3c;
        state->saved_58 = state->field_58;
        state->saved_5c = state->field_5c;
        state->saved_60 = state->field_60;
        state->saved_64 = state->field_64;
        state->saved_68 = state->field_68;
        state->saved_6c = state->field_6c;
        state->saved_70 = state->field_70;
        state->saved_74 = state->field_74;
        state->saved_78 = state->field_78;
        rotation_along_direction_with_roll(state->saved_a0, state->field_94, state->field_a0);
        state->saved_d4 = state->field_d4;
        /* The 32-bit +0xD8 and +0x100 are saved as halfwords. */
        state->saved_d8 = state->field_d8;
        state->saved_100 = state->field_100;
        state->saved_d0 = state->field_d0;
    } else {
        state->saved_kind = 0;
    }
    state->flags &= ~4;
}

/* --- 0x80097608: callback of the camera's main resource (camera_state_init) --- */

/* Callback of the camera's main resource (camera_state_init): true when the
 * record's halfword +0x12 equals 1. The first argument is unused. */
s32 camera_resource_callback(void *unused0, HalfwordRecord *record) {
    return record->field_12 == 1;
}

/* --- 0x8009761C: signed difference of two 16-bit angles --- */

/*
 * angle_difference_wrapped: signed difference of two 16-bit angles.
 *
 * Game: the shortest way from the second angle to the first, in -0x8000..0x7FFF.
 * In: angle_a, angle_b (angles).
 * Out: the difference.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 angle_difference_wrapped(s32 angle_a, s32 angle_b) {
    s32 value = 0x8000 - (u16)angle_b;
    value = angle_a + value;
    value = (u16)value;
    return value - 0x8000;
}

/* --- 0x8009763C: returns the camera kind (field_camera_state +0) while the camera selector field_camera_init_state is 2, otherwise -1 --- */

/* Returns the camera kind (field_camera_state +0) while the camera selector
 * field_camera_init_state is 2, otherwise -1. */
s32 camera_kind_current(void) {
    s16 state = field_camera_init_state;
    s32 result = -1;

    if (state == 2) {
        FieldCameraGate *record = &field_camera_state;
        result = record->kind;
    }
    return (s8)result;
}

/* --- 0x80097660: requests camera task shutdown --- */

/* Requests camera task shutdown: field_camera_task then forces its state to 0xFF. */
void camera_task_request_shutdown(void) {
    camera_task_stopped = 1;
}

/* --- 0x8009766C: create the field camera task --- */

/*
 * field_camera_task_create: create the field camera task.
 *
 * Game: when the camera start flag (camera_task_stopped) is set: creates the task running
 *   field_camera_task on the camera state field_camera_state and clears the flag.
 * In: none.
 * Out: 1 when the task was created.
 * Side effects: creates the task; clears camera_both_triggers_latch and two words of the camera state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 field_camera_task_create(void) {
    FieldCameraTaskCreateNode *node;
    s32 result;

    if (camera_task_stopped == 0) {
        return 0;
    }

    result = 0;
    camera_both_triggers_latch = result;
    node = task_create_after_parent(task_layer6, field_camera_task);
    if (node != 0) {
        node->field_24 = &(*(FieldCameraGate *)&field_camera_state);
        result = 1;
        (*(FieldCameraGate *)&field_camera_state).field_108 = 0;
        (*(FieldCameraGate *)&field_camera_state).field_128 = 0;
        camera_task_stopped = 0;
    }

    return result;
}

/* --- 0x800976EC: set the camera selector to 1 --- */

/* Sets the camera selector to 1, which lets the idle camera task initialise
 * without a pending request (see field_camera_task). */
/*
 * camera_selector_set_idle: set the camera selector to 1.
 *
 * Game: lets the idle camera task initialise without a pending request (see field_camera_task).
 * In: none.
 * Out: none.
 * Side effects: field_camera_init_state = 1.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void camera_selector_set_idle(void) {
    field_camera_init_state = 1;
}

/* --- 0x800976F8: reset the camera request and re-arm the camera task --- */

/*
 * camera_request_reset_and_rearm: reset the camera request and re-arm the camera task.
 *
 * Game: at the ending and at shutdown: clears the request, the selector, and sets the start flag
 *   so the camera task is created again.
 * In: none.
 * Out: none.
 * Side effects: writes camera_request, field_camera_init_state and camera_task_stopped.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void camera_request_reset_and_rearm(void) {
    s8 value = -1;
    s16 one = 1;
    s16 zero = 0;
    FieldCameraState *state = &(*(FieldCameraState *)&camera_request);

    state->mode_s8 = value;
    field_camera_init_state = zero;
    camera_task_stopped = one;
    state->flags_02 = zero;
    state->flag_01 = zero;
}

/* --- 0x80097720: battle sound loader and music start --- */

/* The intro loader's private state: two DVD file infos and two resource
 * records, translation-unit-local in retail (one section base). */

/* Matching-only emission-order aid: the objects are laid out in address
 * order although this function touches the second file first; the selector
 * drops this helper's text. */
void *encounter_sound_loader_state(s32 which)
{
    switch (which) {
    case 0:
        return &encounter_stv_file_info;
    case 1:
        return &encounter_samp_file_info;
    case 2:
        return &encounter_stv_path;
    default:
        return &encounter_samp_path;
    }
}

static inline void advance(void)
{
    encounter_sound_load_phase++;
    if (encounter_sound_load_phase > 6) {
        encounter_sound_load_phase = 6;
    }
}

s32 encounter_sound_loader(void)
{
    s32 done = 0;

    switch (encounter_sound_load_phase) {
    case 0:
        encounter_sound_load_start();
        advance();
        break;
    case 1:
        if (fn_8023CD10(&encounter_samp_file_info) == 0) {
            fn_8023A8E0(&encounter_samp_file_info);
            sound_track_load_and_wait(&encounter_samp_path, encounter_samp_block, (u32)(__UINTPTR_TYPE__)encounter_samp_size);
            advance();
        }
        break;
    case 2:
        fn_8023A818(&encounter_stv_path, &encounter_stv_file_info);
        encounter_stv_size = (encounter_stv_file_info.length + 0x1F) & ~0x1F;
        encounter_stv_block = arena_allocate_tracked(encounter_stv_size);
        fn_8023AB88(&encounter_stv_file_info, encounter_stv_block, encounter_stv_size, 0, 0, 2);
        advance();
        break;
    case 3:
        if (fn_8023CD10(&encounter_stv_file_info) == 0) {
            fn_8023A8E0(&encounter_stv_file_info);
            advance();
            sound_track_load_and_wait(&encounter_stv_path, encounter_stv_block, encounter_stv_size);
            boss_music_m0462_layout = 0;
            if (sound_bank_mode_get() == 2 && battle_bank_is_boss == 1) {
                s32 kind = party_is_healthy();

                if (boss_bank_is_m0462 == 1) {
                    music_queue_request_list(0, 9, 4, 0xC, 4, 0, 4, 1, 4, 2, 4, 3, 4, 4, 4, 5, 4, 6, 4, 7);
                    boss_music_m0462_layout = 1;
                } else if (kind == 1) {
                    music_queue_request_list(0, 5, 4, 9, 4, 0, 4, 1, 4, 2, 4, 3);
                } else if (kind == 0) {
                    music_queue_request_list(0, 3, 4, 8, 4, 4, 4, 5);
                }
            } else {
                sound_request_stop_by_id(1);
                music_queue_request(0, 4, 0);
            }
        }
        break;
    case 4:
        advance();
        break;
    case 5:
        advance();
        break;
    case 6:
        done = 1;
        break;
    }
    return done;
}

/* --- 0x80097A1C: start loading the battle sound bank --- */

/* The intro loader's private state (owned by the encounter_sound_loader unit);
 * addressing it from one section base needs the objects to be
 * translation-unit-local here as in retail. */

/* Matching-only emission-order aid: the objects are laid out in address
 * order although this function touches the path buffer first; the selector
 * drops this helper's text. */
void *encounter_sound_load_start_state(s32 which)
{
    switch (which) {
    case 0:
        return &encounter_stv_file_info;
    case 1:
        return &encounter_samp_file_info;
    case 2:
        return &encounter_stv_path;
    default:
        return ((char *)&encounter_samp_path);
    }
}

static inline void encounter_sound_load_start_body(void)
{
    u32 kind;

    kind = (s8)field_pick_battle_bank();
    encounter_sound_bank = kind;
    if (kind == 0x3C || kind == 0x3E) {
        battle_bank_is_boss = 1;
        if (kind == 0x3E) {
            boss_bank_is_m0462 = 1;
        } else {
            boss_bank_is_m0462 = 0;
        }
    } else {
        battle_bank_is_boss = 0;
    }
    fn_8025CB24(((char *)&encounter_samp_path), "/sound/m04%02d.samp", kind);
    fn_8023A818(((char *)&encounter_samp_path), &encounter_samp_file_info);
    battle_stv_random_family_name(&encounter_stv_path);
    encounter_stv_block = 0;
    encounter_samp_block = 0;
    (*(u32 *)&encounter_samp_size) = (encounter_samp_file_info.length + 0x1F) & ~0x1F;
    encounter_samp_block = arena_allocate_tracked((*(u32 *)&encounter_samp_size));
    fn_8023AB88(&encounter_samp_file_info, encounter_samp_block, (*(u32 *)&encounter_samp_size), 0, 0, 2);
}

/*
 * encounter_sound_load_start: start loading the battle sound bank.
 *
 * Game: phase 0 of encounter_sound_loader: takes the bank number from field_pick_battle_bank,
 *   notes banks 0x3C and 0x3E (battle_bank_is_boss, boss_bank_is_m0462), builds "/sound/m04NN.samp", opens it
 *   and starts reading it into a tracked block rounded up to 32 bytes.
 * In: none.
 * Out: none.
 * Side effects: opens the file, allocates the block and starts the read.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void encounter_sound_load_start(void)
{
    encounter_sound_load_start_body();
}

/* --- 0x80097AFC: restarts the encounter_transition_step state machine (state encounter_transition_state) and clears effect_transition_stage --- */

/* Restarts the encounter_transition_step state machine (state encounter_transition_state) and clears
 * effect_transition_stage. */
void encounter_transition_restart(void) {
    encounter_transition_state = 0;
    effect_transition_stage = 0;
}

/* --- 0x80097B0C: step the battle transition after a field encounter (template draw left out) --- */

#define ENCOUNTER_TRANSITION_STEP_POLYGON_UNITS (0x256C / 2)

/*
 * Departure from the decomp: the first step also puts the template's polygon
 * list in host order, once. The template `effect_template_object` (NJS_OBJECT), its chunk model
 * `effect_template_model` and vertex list `effect_template_vertices` are retail .data at retail layout,
 * swapped by the retail data loader (config/data_layouts.json); their pointer words
 * are retail addresses, which are guest addresses (guest.h). The polygon list
 * `effect_template_polygons` is 16-bit units whose places depend on the strips it holds, and the
 * texture coordinate units of strips 0x41/0x42 stay big-endian for GX, so no layout
 * describes it: it is converted here, in place, the way src/formats/model_data.c
 * converts a model file's polygon lists, before the walkers (chunk_cpu_walk_tree_without_motion,
 * chunk_cpu_draw_model_effect) draw it here and effect_command_stream_run/effect_strips_split copy and split it. Nothing
 * reaches the template before this function's first step (effect_transition_driver and
 * effect_command_stream_run run only from its stage 2). The argument is the s32 selection
 * field_mode_machine passes through encounter_transition_step_cleared and effect_transition_driver takes, not a pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * State `encounter_transition_state`: 0 loads the camera block encounter_transition_camera and the render state
 * `encounter_transition_draw_context` (flag 0x100), resets the counters and falls through to 1, which
 * draws the template once (identity matrix, translated by (lbl_80348BDC,
 * lbl_80348BDC, lbl_80348BE0 * viewport scale), scaled by (lbl_80348BE4, 1, 1),
 * textures default_texture_list) and moves to 2. State 2 returns 1 when the route mode is
 * 0xC/0xD or encounter_sound_loader reports ready, and effect_transition_driver(selection) has finished.
 */

/* The template's NJS_OBJECT and NJS_CNK_MODEL, as far as the conversion reads them. */

/* effect_template_polygons's extent in symbols.txt (0x256C bytes), in units: the walk stays in it. */

static int encounter_transition_step_converted;

static u16 encounter_transition_step_unit(u16 *unit)
{
    *unit = (u16)(*unit >> 8 | *unit << 8);
    return *unit;
}

/* Strips 0x40..0x42: each strip's count and each vertex's index; the texture
 * coordinates of 0x41/0x42 and the extra units (header bits 14-15) stay as they are. */
static void encounter_transition_step_strips(u32 op, u32 header, u16 *cursor, u16 *end)
{
    u32 strip_count = header & 0x3FFF;
    u32 units = 1 + ((header >> 14) & 3) + (op == 0x40 ? 0 : 2);
    u32 strip;
    s32 count;
    s32 vertex;

    for (strip = 0; strip < strip_count && cursor < end; strip++) {
        count = (s16)encounter_transition_step_unit(cursor++);
        if (count < 0) {
            count = -count;
        }
        for (vertex = 0; vertex < count && cursor < end; vertex++) {
            encounter_transition_step_unit(cursor);
            cursor += units;
        }
    }
}

/* The polygon list walk of src/formats/model_data.c (polygon_list) and
 * chunk_cpu_walk_strips_effect: ops below 8 are one unit; 8..0xF two, then the next unit, when it has
 * 0x18 set, and 7 more are skipped; 0x10..0x3F a count and that many units; 0x40 and
 * up a length, then `length` units starting with the strip header; 0xFF ends it. */
static void encounter_transition_step_polygons_to_host(u16 *cursor, u16 *end)
{
    while (cursor < end) {
        u32 word = encounter_transition_step_unit(cursor++);
        u32 op;

        if (word == 0xFF) {
            return;
        }
        op = word & 0xFF;
        if (op < 8) {
            continue;
        }
        if (op < 0x10) {
            if (cursor + 2 > end) {
                return;
            }
            encounter_transition_step_unit(cursor++);
            if (((cursor[0] >> 8 | cursor[0] << 8) & 0x18) != 0) {
                encounter_transition_step_unit(cursor);
                cursor += 8;
            }
            continue;
        }
        if (op < 0x40) {
            s32 count = (s16)encounter_transition_step_unit(cursor++);

            while (count-- > 0 && cursor < end) {
                encounter_transition_step_unit(cursor++);
            }
            continue;
        }
        if (cursor + 2 > end) {
            return;
        }
        {
            u32 length = encounter_transition_step_unit(&cursor[0]);
            u32 header = encounter_transition_step_unit(&cursor[1]);
            u16 *next = cursor + length + 1;

            if (op <= 0x42) {
                encounter_transition_step_strips(op, header, cursor + 2, next < end ? next : end);
            }
            cursor = next;
        }
    }
}

static void encounter_transition_step_template_to_host(void)
{
    EncounterTransitionStepObject *object = (EncounterTransitionStepObject *)effect_template_object;
    EncounterTransitionStepModel *model;
    u16 *polygons;

    if (encounter_transition_step_converted) {
        return;
    }
    encounter_transition_step_converted = 1;
    model = (EncounterTransitionStepModel *)HOST(object->model_04);
    if (model == 0 || model->polygons_04 == 0) {
        return;
    }
    polygons = (u16 *)HOST(model->polygons_04);
    encounter_transition_step_polygons_to_host(polygons, polygons + ENCOUNTER_TRANSITION_STEP_POLYGON_UNITS);
}

/*
 * encounter_transition_step: steps the battle transition that follows a field encounter.
 *
 * Game: field_mode_machine calls it (through encounter_transition_step_cleared) each frame once an encounter has
 *   captured the frame (skies_capture_frame_kept, src/engine/graphics/fn_80226D14.c); state 1 draws
 *   the template grid (effect_template_object, 640 x 480 at depth lbl_80348BE0, textured with the
 *   capture default_texture_list, its texture coordinates spanning the capture's 640 x 480 of the
 *   1024 x 512 texture) once, in that frame, and state 2 waits for the battle to load.
 * In: selection, the s32 field_mode_machine passes (forced_battle_transition).
 * Out: 1 when the route mode is 0xC/0xD or encounter_sound_loader is ready and effect_transition_driver(selection)
 *   has finished; 0 otherwise.
 * Side effects: state 0 puts the template's polygon list in host order once, loads the
 *   camera block and sets the render record's flag 0x100; state 1 sets up the camera and
 *   matrix, selects the capture's texture list and moves to state 2.
 *   The port does not draw the template in state 1. On the console the grid, aligned with
 *   the screen and behind everything already drawn, puts the frame just captured back
 *   where it was, so the frame looks as drawn. On the port, the capture sampled in the
 *   frame that made it gives stale texels: the grid filled the sky and other open
 *   background with flat white, black and green blocks for one frame before the shatter
 *   (session 35, frame 29,589, the boss on the world map). Without the draw the frame shows
 *   as drawn, and the shatter (screen_transition_grid_draw) draws the same capture correctly from the next
 *   frame. Why the same-frame sample is stale is not settled.
 * Confirmed: session 35 replayed to frame 29,589 with every frame captured: the frame
 *   matches 29,588's scene and 29,590's shatter is unchanged; the template's texture
 *   coordinates (0 to 160 by 5, 230 to 240, at 8 fractional bits) and vertices (-320..320,
 *   -240..240) were dumped and are as described.
 */
s32 encounter_transition_step(s32 selection) {
    switch (encounter_transition_state) {
    case 0:
    {
        f32 reset_float;

        encounter_transition_step_template_to_host();
        render_camera_set_defaults(encounter_transition_camera);
        draw_context_fill_defaults(1, encounter_transition_draw_context);
        reset_float = 1.0f;
        encounter_transition_draw_context->flags_08 |= 0x100;
        lbl_80346C70 = reset_float;
        lbl_80346C6C = 0;
        encounter_transition_state = 1;
        (*(s32 *)&encounter_sound_load_phase) = 0;
    }
    case 1:
        draw_context_push(encounter_transition_draw_context);
        camera_reset_view_from_eye(encounter_transition_camera);
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        ((void (*)(s32))render_matrix_set_identity)(0);
        ((void (*)(s32, f32, f32, f32))render_matrix_translate)(0, 0.0f, 0.0f,
                    -1.0f * projection_state.distance);
        render_matrix_scale(0, 0.9090909f, 1.0f, 1.0f);
        render_texture_select_list(&default_texture_list);
        /* The port leaves out this one draw of the captured frame back over itself:
         * see the comment above the function. */
        render_matrix_pop();
        draw_context_pop(0);
        encounter_transition_state = 2;
        break;
    case 2: {
        s32 ready;
        s32 result;
        s32 mode_ok;
        s32 route_mode;
        s32 check;

        result = 0;
        ready = 0;
        mode_ok = 0;
        route_mode = main_mode_states[MAIN_MODE_FIELD];
        if (route_mode == 0xC || route_mode == 0xD) {
            mode_ok = 1;
        }
        if (mode_ok != 0) {
            ready = 1;
        } else {
            ready = encounter_sound_loader();
        }
        check = effect_transition_driver(selection);
        if (ready != 0 && check != 0) {
            result = 1;
        }
        return result;
    }
    }

    return 0;
}

/* --- 0x80097CA4: clear a display byte, then step the effect transition encounter_transition_step --- */

/*
 * Departure from the decomp: returns encounter_transition_step's result, which retail leaves
 * in r3 although the decomp declares the function void; field_mode_machine tests it == 1.
 * The argument is the s32 selection field_mode_machine passes (`forced_battle_transition`) and
 * effect_transition_driver takes, not a pointer.
 * porting rules: "Recovered 2026-09-27 (batch 11)" (encounter_transition_step_cleared); "ABI and data
 * assumptions to preserve now".
 *
 * Clears fade_layer_request[1] (fade_layer_set_mode(0)) and steps encounter_transition_step.
 */

s32 encounter_transition_step_cleared(s32 selection) {
    fade_layer_set_mode(0);
    return encounter_transition_step(selection);
}

/* --- 0x80097CDC: points encounter_transition_step's 0x28-byte render-state record pointer at encounter_draw_context_record --- */

/* Points encounter_transition_step's 0x28-byte render-state record pointer at encounter_draw_context_record. */
void encounter_transition_set_render_state(void) {
    (*(void * *)&encounter_transition_draw_context) = encounter_draw_context_record;
}
