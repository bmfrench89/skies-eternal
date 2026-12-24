/*
 * ship_actors: ship actor tasks (turrets among them) and their working blocks..
 */

#include "display_control.h"
#include "ship_work.h"
#include "route_owner.h"
#include "guest.h"
#include "task.h"
#include "vec3f.h"
#include "ship_actor_messages.h"
#include "ship_camera_selection.h"
#include "field_actor.h"
#include "spring_value.h"

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed short s16;
typedef signed int s32;
typedef float f32;
typedef double f64;
typedef unsigned int skies_size_t;
struct Work;

typedef struct ShipTwoCannonAttackTaskStream {
    s32 count;
    u32 values[22];
} ShipTwoCannonAttackTaskStream;

typedef struct ShipTwoCannonAttackTaskStreamOwner {
    u8 pad_000[0x10];
    GuestPtr stream;
} ShipTwoCannonAttackTaskStreamOwner;

typedef struct ShipTwoCannonAttackTaskEvent {
    u8 pad_00[0x70];
    s32 fire_70;
    u8 pad_74[0x8];
    s32 launch_7c;
    u8 pad_80[0x4];
    s32 stop_84;
    u8 pad_88[0x1C];
    s32 count_a4;
    u8 pad_a8[0x18];
    s32 release_c0;
    u8 pad_c4[0xC];
} ShipTwoCannonAttackTaskEvent;

typedef struct ShipTwoCannonAttackTaskScript {
    u8 pad_00[0x10];
    GuestPtr active_10;
    u8 pad_14[0x54];
    u8 data_68[1];
} ShipTwoCannonAttackTaskScript;

typedef struct ShipTwoCannonAttackTaskLeader {
    u8 pad_000[0x8];
    s32 side_008;
    u8 pad_00c[0x1C8 + SHIP_WORK_SHIFT];
    u8 callback_1d4[0x40];
    u8 script_214[0x8];
    GuestPtr script_21c;
    u8 pad_220[0x180];
    s16 fired_3a0;
    s16 launched_3a2;
    s16 joined_3a4;
    u8 pad_3a6[0xA2];
    s16 counted_448;
    s16 released_44a;
    u8 pad_44c[0xA4];
    ShipTwoCannonAttackTaskEvent events_4f0[1];
} ShipTwoCannonAttackTaskLeader;

typedef struct ShipTwoCannonAttackTaskTail {
    u8 pad_000[0xC04 + SHIP_WORK_SHIFT];
    s32 randomize_c04;
    u8 target_c08[1];
} ShipTwoCannonAttackTaskTail;

typedef struct ShipTwoCannonAttackTaskSelfController {
    FieldActor *inner;
    s32 timer;
    s32 index;
    u8 pad_00c[4];
    s32 target;
    f32 fallback;
    s32 wrap_phase;
} ShipTwoCannonAttackTaskSelfController;

typedef struct ShipTwoCannonAttackTaskEntityData {
    u8 pad_000[0x1ef];
    s8 hit_1ef;
} ShipTwoCannonAttackTaskEntityData;

typedef SkiesDisplayControl ShipTwoCannonAttackTaskCannon;

typedef struct ShipTwoCannonAttackTaskWork {
    s32 active;
    ShipTwoCannonAttackTaskLeader *leader;
    s32 slot;
    ShipTwoCannonAttackTaskSelfController controller;
    ShipTwoCannonAttackTaskCannon first_28;
    ShipTwoCannonAttackTaskCannon second_98;
    void *projectile_108;
    s32 armed_10c;
} ShipTwoCannonAttackTaskWork;

typedef struct ShipTwoCannonAttackTaskData {
    u8 pad_000[0x17a];
    u16 id;
    u8 pad_17c[0x68];
    s32 group_1e4;
    u8 pad_1e8[0x54];
    GuestPtr leader_23c;
} ShipTwoCannonAttackTaskData;

typedef struct ShipTwoCannonAttackTaskResource {
    u8 pad_000[0x24];
    ShipTwoCannonAttackTaskData *data;
} ShipTwoCannonAttackTaskResource;

typedef struct ShipTwoCannonAttackTaskContext {
    u8 pad_000[0xe8];
    GuestPtr field_e8;
    u8 pad_0ec[0x14];
    GuestPtr resource_100;
    u8 pad_104[0x76];
    u16 id_17a;
    u8 pad_17c[0x4c];
    GuestPtr stream_owner_1c8;
    u8 pad_1cc[0x1c];
    GuestPtr resource_1e8;
    u8 pad_1ec[0x50];
    GuestPtr work_23c;
} ShipTwoCannonAttackTaskContext;

typedef struct ShipTwoCannonAttackTaskSelf {
    u8 pad_000[0x19];
    u8 state;
    u8 pad_01a[0xa];
    ShipTwoCannonAttackTaskContext *context;
} ShipTwoCannonAttackTaskSelf;

typedef struct Stream {
    s32 count;
    s32 values[30];
} Stream;

typedef struct StreamOwner {
    u8 unknown_000[0x10];
    GuestPtr stream;
    u8 unknown_014[0x40];
    f32 angle;
} StreamOwner;

typedef struct ResourceData {
    u8 unknown_000[0x17a];
    u16 id;
    u8 unknown_17c[0x68];
    GuestPtr payload;
    u8 unknown_1e8[7];
    s8 finished;
    u8 unknown_1f0[0x4c];
    GuestPtr object;
} ResourceData;

typedef struct Resource {
    u8 unknown_000[0x24];
    ResourceData *data;
} Resource;

typedef struct Animation {
    u32 unknown_000;
    u32 duration;
} Animation;

typedef struct Context {
    u8 unknown_000[0xe8];
    GuestPtr animation;
    u8 unknown_0ec[0x14];
    GuestPtr resource;
    u8 unknown_104[0x76];
    u16 id;
    u8 unknown_17c[0x10];
    f32 position, phase;
    u8 unknown_194[0x34];
    GuestPtr stream_owner;
    u8 unknown_1cc[0x1c];
    GuestPtr leader;
    u8 unknown_1ec[0x50];
    GuestPtr work;
} Context;

typedef struct Self {
    u8 unknown_000[0x19];
    u8 state;
    u8 unknown_01a[0x0a];
    Context *context;
} Self;

typedef struct MotionControl {
    Context *context;
    s32 timer, index, unknown_00c, target;
    f32 fallback;
    s32 wrap;
} MotionControl;

typedef struct GunControl {
    s16 alternation, attempts, shots, displays, starts;
    u8 unknown_00a[0x9e];
} GunControl;

typedef struct ChannelEvent {
    s32 unknown_000, aim, trigger, unknown_00c, track, display, reset_step, reset;
    u8 unknown_020[0x14];
} ChannelEvent;

typedef struct Event {
    ChannelEvent channels[4];
} Event;

typedef struct Model {
    u8 unknown_000[0x30];
    s16 firing;
    u16 unknown_032;
    s32 rotation;
    GunControl guns[2];
    u8 unknown_188[0x154];
    Event events[8];
    u8 unknown_95c[0x78];
    s32 angle_first, unknown_9d8, angle_second;
    u8 unknown_9e0[0x10];
    s32 reset;
    f32 vector[3];
} Model;

typedef struct LeaderChannel {
    s32 selector;
    s32 target;
    u8 unknown_008[0x14];
} LeaderChannel;

typedef struct LeaderData {
    u8 unknown_000[0x10];
    GuestPtr active;
    LeaderChannel channels[2];
} LeaderData;

typedef struct Work {
    s32 active, side, alternate;
    Model *model;
    s32 event_index;
    MotionControl motion;
    s32 channel;
    s32 angle_034, angle_038, angle_03c, angle_040, upper, lower;
    s32 first_id, first_delay, second_id, second_delay;
    s32 reference, expanded_upper, expanded_lower;
    s8 aiming;
    u8 unknown_069[3];
    s32 first_timer, second_timer;
    void *interpolation;
    s32 rotation[3];
    s8 eligible, phase, pending, firing, resetting, captured;
    u8 unknown_08a[2];
    s32 targets[2];
    s8 skip;
    u8 unknown_095[3];
    ShipTwoCannonAttackTaskCannon first, second;
    void *first_handle, *second_handle;
    u32 unknown_180;
} Work;

typedef struct ShipActorFollowLeaderTaskStream {
    s32 kind;
    u8 pad_004[0x38];
    u32 value_03c;
} ShipActorFollowLeaderTaskStream;

typedef struct ShipActorFollowLeaderTaskResourceData {
    u8 pad_000[0x17a];
    u16 id;
    u8 pad_17c[0xc0];
    GuestPtr object_23c;
} ShipActorFollowLeaderTaskResourceData;

typedef struct ShipActorFollowLeaderTaskResource {
    u8 pad_000[0x24];
    ShipActorFollowLeaderTaskResourceData *data;
} ShipActorFollowLeaderTaskResource;

typedef struct ShipActorFollowLeaderTaskWork {
    s32 active;
    void *object_004;
} ShipActorFollowLeaderTaskWork;

typedef struct ShipActorFollowLeaderTaskContext {
    u8 pad_000[0x100];
    GuestPtr resource_100;
    u8 pad_104[0x76];
    u16 id_17a;
    u8 pad_17c[0x4c];
    GuestPtr stream_owner_1c8;
    u8 pad_1cc[0x1c];
    GuestPtr resource_1e8;
    u8 pad_1ec[0x50];
    GuestPtr work_23c;
} ShipActorFollowLeaderTaskContext;

typedef struct ShipActorFollowLeaderTaskSelf {
    u8 pad_000[0x19];
    u8 state_19;
    u8 pad_01a[0xa];
    ShipActorFollowLeaderTaskContext *context_24;
} ShipActorFollowLeaderTaskSelf;

typedef struct ShipActorFollowLeaderAnimatedTaskStream {
    s32 kind;
    u8 pad_004[0x38];
    u32 value_03c;
    u32 value_040;
    u32 value_044;
    u32 value_048;
} ShipActorFollowLeaderAnimatedTaskStream;

typedef struct ShipActorFollowLeaderAnimatedTaskInner {
    u8 pad_000[0xe8];
    GuestPtr field_e8;
    u8 pad_0ec[0x9c];
    f32 field_188;
    f32 field_18c;
    f32 field_190;
    u8 pad_194[0x34];
    GuestPtr stream_owner_1c8;
} ShipActorFollowLeaderAnimatedTaskInner;

typedef struct ShipActorFollowLeaderAnimatedTaskSelfController {
    ShipActorFollowLeaderAnimatedTaskInner *inner;
    s32 timer;
    s32 index;
    u8 pad_00c[4];
    s32 target;
    f32 fallback;
    s32 wrap_phase;
} ShipActorFollowLeaderAnimatedTaskSelfController;

typedef struct ShipActorFollowLeaderAnimatedTaskObject {
    u8 pad_000[0x2c + SHIP_WORK_SHIFT];
    f32 field_02c;
    u8 pad_030[0x68];
    s32 field_098[0x1b];
    s32 field_104[0x22];
    u8 pad_18c[4];
    f32 field_190;
    u8 pad_194[0x40];
    u8 field_1d4[1];
} ShipActorFollowLeaderAnimatedTaskObject;

typedef struct ShipActorFollowLeaderAnimatedTaskWork {
    s32 active;
    ShipActorFollowLeaderAnimatedTaskObject *object;
    ShipActorFollowLeaderAnimatedTaskSelfController controller;
} ShipActorFollowLeaderAnimatedTaskWork;

typedef struct ShipActorFollowLeaderAnimatedTaskContext {
    u8 pad_000[0xe8];
    GuestPtr field_e8;
    u8 pad_0ec[0x14];
    GuestPtr resource_100;
    u8 pad_104[0x76];
    u16 id_17a;
    u8 pad_17c[0x10];
    f32 field_18c;
    f32 field_190;
    u8 pad_194[0x34];
    GuestPtr stream_owner_1c8;
    u8 pad_1cc[0x1c];
    GuestPtr resource_1e8;
    u8 pad_1ec[0x50];
    GuestPtr work_23c;
} ShipActorFollowLeaderAnimatedTaskContext;

typedef struct ShipActorFollowLeaderAnimatedTaskSelf {
    u8 pad_000[0x19];
    u8 state;
    u8 pad_01a[0xa];
    ShipActorFollowLeaderAnimatedTaskContext *context;
} ShipActorFollowLeaderAnimatedTaskSelf;

typedef struct ShipActorFollowLeaderSwingTaskStream {
    s32 kind;
    u8 pad_004[0x38];
    u32 value_03c;
    u32 params_040[5];
} ShipActorFollowLeaderSwingTaskStream;

typedef struct ShipActorFollowLeaderSwingTaskStreamOwner {
    u8 pad_000[0x10];
    GuestPtr stream;
    u8 pad_014[0x3c];
    f32 field_050;
    f32 field_054;
} ShipActorFollowLeaderSwingTaskStreamOwner;

typedef struct ShipActorFollowLeaderSwingTaskWork {
    s32 active;
    void *object_004;
    u8 name_008[0x0c];
    s32 value_014;
    s32 value_018;
    s32 value_01c;
    s32 value_020;
    s32 value_024;
    s32 value_028;
    s32 value_02c;
    s32 value_030;
} ShipActorFollowLeaderSwingTaskWork;

typedef struct ShipActorFollowLeaderSwingTaskContext {
    u8 pad_000[0xe4];
    GuestPtr object_e4;
    u8 pad_0e8[0x18];
    GuestPtr resource_100;
    u8 pad_104[0x76];
    u16 id_17a;
    u8 pad_17c[0x4c];
    GuestPtr stream_owner_1c8;
    u8 pad_1cc[0x1c];
    GuestPtr resource_1e8;
    u8 pad_1ec[0x50];
    GuestPtr work_23c;
} ShipActorFollowLeaderSwingTaskContext;

typedef struct ShipActorFollowLeaderSwingTaskSelf {
    u8 pad_000[0x19];
    u8 state_19;
    u8 pad_01a[0xa];
    ShipActorFollowLeaderSwingTaskContext *context_24;
} ShipActorFollowLeaderSwingTaskSelf;

typedef struct ShipActorFollowLeaderSwingTaskObject {
    u8 pad_000[0x6c + SHIP_WORK_SHIFT];
    f32 field_06c;
    s32 field_070;
    s32 field_074;
} ShipActorFollowLeaderSwingTaskObject;

typedef struct ShipActorFollowSlotAnimatedTaskWork {
    s32 active;
    ShipActorFollowLeaderAnimatedTaskObject *object;
    s32 index;
    f32 scale;
    ShipActorFollowLeaderAnimatedTaskSelfController controller;
} ShipActorFollowSlotAnimatedTaskWork;

typedef struct ShipActorFollowSlotRotatedTaskObject {
    u8 pad_000[0x1d4 + SHIP_WORK_SHIFT];
    u8 field_1d4[1];
} ShipActorFollowSlotRotatedTaskObject;

typedef struct ShipActorFollowSlotRotatedTaskWork {
    s32 active;
    ShipActorFollowSlotRotatedTaskObject *object;
    s32 index;
    f32 scale;
    s32 rotation[3];
    s32 pad_01c;
} ShipActorFollowSlotRotatedTaskWork;

typedef struct ShipActorFollowSlotRotatedTaskSelf {
    u8 pad_000[0x19];
    u8 state;
    u8 pad_01a[0xa];
    ShipActorFollowLeaderTaskContext *context;
} ShipActorFollowSlotRotatedTaskSelf;

typedef struct Transform {
    Vec3f position;
    s32 rotation[3];
    Vec3f scale;
} Transform;

typedef struct Params {
    s32 count;
    u32 values[23];
} Params;

typedef struct ParamsOwner {
    u8 pad_000[0x10];
    GuestPtr params;
} ParamsOwner;

typedef struct Resource1E4 {
    u8 pad_000[0x84];
    GuestPtr ready;
} Resource1E4;

typedef struct Actor {
    u8 pad_000[0x38];
    Transform transform;
    u8 pad_05c[0x8c];
    GuestPtr animation;
    u8 pad_0ec[0x14];
    GuestPtr resource_100;
    u8 pad_104[0x76];
    u16 id;
    u8 pad_17c[0x4c];
    GuestPtr params_owner;
    u8 pad_1cc[0x18];
    GuestPtr resource_1e4;
    u8 pad_1e8[0x54];
    GuestPtr work;
    u8 pad_240[0x30];
} Actor;

typedef struct Controller {
    Actor *inner;
    s32 timer;
    s32 index;
    u8 pad_0c[4];
    s32 target;
    f32 fallback;
    s32 wrap_phase;
} Controller;

typedef struct Ship {
    u8 pad_00[0x10];
    s16 kind;
    u8 pad_12[2];
    s16 kind_changed;
    u8 pad_16[0xa];
    s16 hit;
    u8 pad_22[0xa];
    s16 turning;
    u8 pad_2e[6];
    s32 turn_angle;
    u8 pad_38[0x9b8];
} Ship;

typedef struct ShipShpTaskWork {
    char name[4];
    s32 active;
    s32 route;
    Actor *owner;
    Controller controller;
    f32 distance;
    f32 speed;
    f32 horizontal;
    f32 height;
    f32 target_distance;
    f32 target_speed;
    f32 radius;
    Vec3f previous;
    u8 pad_054[0xc];
    s32 rotation[3];
    f32 travelled;
    s32 relative[3];
    s32 started;
    f32 bank;
    f32 interp_speed;
    f32 interp_damping;
    Transform target_ahead;
    Transform target_behind;
    Transform point_d4;
    Transform point_f8;
    Transform point_11c;
    SpringValue roll;
    SpringValue pitch;
    SpringValue yaw;
    f32 matrix_194[4][4];
    f32 matrix_1d4[4][4];
    Ship ship;
    s32 counter;
    Vec3f delta;
} ShipShpTaskWork;

typedef struct ShipShpTaskSelf {
    u8 pad_000[0x19];
    u8 state;
    u8 pad_01a[0xa];
    Actor *context;
} ShipShpTaskSelf;

typedef struct ShipObjectStepRoutePlaybackCount {
    s32 pad_0;
    s32 count;
} ShipObjectStepRoutePlaybackCount;

typedef struct ShipObjectStepRoutePlaybackInner {
    char pad_000[0xE8];
    GuestPtr count;
    char pad_0EC[0xA0];
    f32 phase;
    f32 value;
    s32 pad_194;
    s32 state;
} ShipObjectStepRoutePlaybackInner;

typedef struct ShipObjectStepRoutePlaybackStruct {
    ShipObjectStepRoutePlaybackInner *inner;
    s32 timer;
    s32 index;
    char pad_0C[0x4];
    s32 target;
    f32 fallback;
    s32 wrap_phase;
} ShipObjectStepRoutePlaybackStruct;

typedef struct ShipObjectStartRoutePlaybackList {
    u32 count;
    GuestPtr items[];
} ShipObjectStartRoutePlaybackList;

typedef struct ShipObjectStartRoutePlaybackListOwner {
    char pad_00[0x1C];
    GuestPtr list;
} ShipObjectStartRoutePlaybackListOwner;

typedef struct ShipObjectStartRoutePlaybackInner {
    char pad_000[0xE8];
    GuestPtr count;
    GuestPtr next_item;
    char pad_0F0[0xA0];
    f32 phase;
    char pad_194[0x34];
    GuestPtr list_owner;
} ShipObjectStartRoutePlaybackInner;

typedef struct ShipObjectStartRoutePlaybackSelf {
    ShipObjectStartRoutePlaybackInner *inner;
    s32 timer;
    s32 index;
    char pad_0C[0x4];
    s32 target;
    f32 fallback;
    s32 wrap_phase;
} ShipObjectStartRoutePlaybackSelf;

typedef struct ShipRecordUpdateFromInputRow {
    s32 mode_00;
    s32 slot_04;
    u8 pad_08[8];
    s32 byte_10;
    u8 pad_14[8];
} ShipRecordUpdateFromInputRow;

typedef struct ShipRecordUpdateFromInputInput {
    s32 kind_00;
    s32 index_04;
    s32 value_08;
    u8 pad_0C[8];
    ShipRecordUpdateFromInputRow rows_14[4];
} ShipRecordUpdateFromInputInput;

typedef struct ShipRecordUpdateFromInputEntry {
    s16 mode_00;
    u8 pad_02[2];
    s32 field_04;
    s32 field_08;
    u8 pad_0C[4];
    s32 field_10;
    s32 field_14;
    s32 field_18;
    s32 field_1C;
    s32 field_20;
    s32 field_24;
    u8 pad_28[8];
    s8 byte_30;
    u8 pad_31[3];
} ShipRecordUpdateFromInputEntry;

typedef struct ShipRecordUpdateFromInputFrame {
    ShipRecordUpdateFromInputEntry entries[4];
} ShipRecordUpdateFromInputFrame;

typedef struct ShipRecordUpdateFromInputSlot {
    u8 pad_00[0x3A];
    s16 state_3A;
    u8 pad_3C[6];
    s16 mode_42;
    s32 flags_44;
    s16 count_48;
    s16 timer_4A;
    u8 pad_4C[0x5C];
} ShipRecordUpdateFromInputSlot;

typedef struct ShipRecordUpdateFromInputMark {
    u8 flag_00;
    u8 value_01;
} ShipRecordUpdateFromInputMark;

typedef struct ShipRecordUpdateFromInputShip {
    GuestPtr owner_00;
    u8 pad_04[4];
    GuestPtr input_08;
    u8 pad_0C[2];
    s16 side_0E;
    s16 kind_10;
    s16 index_12;
    s16 kind_changed_14;
    s16 index_changed_16;
    u8 pad_18[4];
    s32 handle_1C;
    u8 pad_20[4];
    s16 flag_24;
    u8 pad_26[2];
    s32 handle_28;
    s16 field_2C;
    s16 timer_2E;
    s16 flag_30;
    u8 pad_32[0x2AA];
    ShipRecordUpdateFromInputFrame frames_2DC[8];
    u8 pad_95C[0x4C];
    s32 timer_9A8;
    s32 handle_9AC;
    s32 timer_9B0;
    s32 handle_9B4;
    s32 timer_9B8;
    s32 value_9BC;
    ShipRecordUpdateFromInputMark marks_9C0[10];
    s32 yaw_9D4;
    s32 yaw_9D8;
} ShipRecordUpdateFromInputShip;

typedef struct {
    char pad_00[0x18];
    s32 value_18;
    s32 value_1C;
    s16 value_20;
    char pad_22[0x2];
    s16 value_24;
    char pad_26[0x6];
    s16 value_2C;
    s16 value_2E;
} ShipRecordResetFrameFieldsUnk;

typedef struct ShipRecordClassifySlotsSelf {
    s8 slots[0xE];
    char pad_0E[0x2];
    s16 side;
    char pad_12[0x2];
    s32 angle;
    s32 value18;
    s32 out0;
    s32 out1;
    s16 direction;
    s16 result;
    s8 pending;
    s8 flag;
    char pad_2A[0x2];
    s32 selected;
} ShipRecordClassifySlotsSelf;

struct ShipRecordMarkPendingStruct {
    u8 unk0[0x28];
    s8 flag;
    u8 pending;
};

typedef struct ShipBlockClearAndTagSelf {
    char pad_0[0x10];
    u16 value;
    char pad_12[0x1E];
} ShipBlockClearAndTagSelf;

typedef struct ShipCellsFindChangeBoundariesSelf {
    char pad_00[0x14];
    s8 samples[0x81];
    char pad_95[1];
    u16 mode;
    u16 first;
    u16 second;
    u16 third;
    u16 fourth;
} ShipCellsFindChangeBoundariesSelf;

typedef struct ShipCellsMarkAngularSpanBar {
    char pad_00[0x14];
    u8 cells_14[0x80];
    char pad_94[0x0C];
    s32 minimum_A0;
    s32 maximum_A4;
} ShipCellsMarkAngularSpanBar;

typedef struct ShipRecordBuildTransformVector {
    u8 pad_00[0x44];
    float x;
    float y;
    float z;
} ShipRecordBuildTransformVector;

typedef struct ShipRecordBuildTransformResource {
    u8 pad_000[0x1C8];
    GuestPtr vector;
} ShipRecordBuildTransformResource;

typedef struct ShipRecordBuildTransformObject {
    u8 pad_000[0xE];
    s16 slot_index;
    u8 pad_010[0x94C];
    u8 transform_state[1];
} ShipRecordBuildTransformObject;

typedef struct ShipRecordResetLeaf {
    char pad_00[0x28];
    s32 value_28;
    char pad_2C[0x18];
    s32 value_44;
    char pad_48[0x18];
    s32 value_60;
    char pad_64[0x18];
    s32 value_7C;
} ShipRecordResetLeaf;

typedef struct ShipRecordResetOwner ShipRecordResetOwner;
typedef struct ShipRecordResetContainer {
    char pad_00[0x24];
    struct ShipRecordResetOwner *owner_24;
} ShipRecordResetContainer;

typedef struct ShipRecordResetOwner {
    char pad_00[0x1E4];
    GuestPtr leaf_1E4;
} ShipRecordResetOwner;

typedef struct ShipRecordResetResource {
    char pad_00[0x10];
    GuestPtr container_10;
} ShipRecordResetResource;

typedef struct ShipRecordResetSelf {
    char pad_00[0x08];
    GuestPtr resource_08;
    char pad_0C[0x0C];
    s32 value_18;
    s32 value_1C;
    s16 value_20;
    s16 value_22;
    char pad_24[0x02];
    s16 value_26;
    s32 value_28;
    char pad_2C[0x0C];
    s16 value_38;
    s16 value_3A;
    s16 value_3C;
    s16 value_3E;
    char pad_40[0x04];
    s32 value_44;
    char pad_48[0x98];
    s16 value_E0;
    s16 value_E2;
    s16 value_E4;
    s16 value_E6;
    char pad_E8[0xA0];
    s16 value_188;
    s16 value_18A;
    s16 value_18C;
    s16 value_18E;
    char pad_190[0x04];
    s32 value_194;
    char pad_198[0x98];
    s16 value_230;
    s16 value_232;
    s16 value_234;
    s16 value_236;
    char pad_238[0x04];
    s32 value_23C;
    char pad_240[0x98];
    s32 value_2D8;
    char value_2DC[0x680];
    char pad_95C[0x4C];
    s32 value_9A8;
    s32 value_9AC;
    s32 value_9B0;
    s32 value_9B4;
    s32 value_9B8;
    s32 value_9BC;
    char pad_9C0[0x30];
    s32 value_9F0;
} ShipRecordResetSelf;

typedef struct ShipSideStatusBitsSelf {
    char pad_00[0x0E];
    s16 index;
} ShipSideStatusBitsSelf;

typedef struct ShipGunLatchNoIndexEventRecord {
    char pad_0[4];
    s32 index;
    char pad_8[4];
    s32 kind;
} ShipGunLatchNoIndexEventRecord;

typedef struct ShipGunLatchNoIndexEventSelf {
    char pad_0[0x2D8];
    s32 active;
} ShipGunLatchNoIndexEventSelf;

typedef struct ShipRecordInitSub {
    char pad[0x24];
} ShipRecordInitSub;

typedef struct ShipRecordInitData {
    char pad_00[0x1E4];
    GuestPtr field_1e4;
} ShipRecordInitData;

typedef struct ShipRecordInitSelf {
    GuestPtr resource;
    GuestPtr data;
    GuestPtr field_08;
    u16 field_0c;
    u16 field_0e;
    char pad_10[0x94C];
    ShipRecordInitSub sub[2];
    u32 field_9a4;
} ShipRecordInitSelf;

typedef struct ShipCameraBlocksAllocatePoolEntry {
    u8 pad_000[0x1C8];
    u8 body_1C8[0x4C];
} ShipCameraBlocksAllocatePoolEntry;

typedef struct ShipCameraBlocksAllocateState {
    u8 pad_00[0x10];
    ShipCameraBlocksAllocatePoolEntry *pool_10;
    void *slots_14[0x80];
    u8 pad_214[0x4C];
} ShipCameraBlocksAllocateState;

typedef struct ShipCameraBlocksAllocateTable {
    ShipCameraBlocksAllocatePoolEntry *pool_00;
    u8 pad_04[0x1A10];
} ShipCameraBlocksAllocateTable;

typedef struct ShipCameraPushPoseHistoryInts {
    s32 a;
    s32 b;
    s32 c;
} ShipCameraPushPoseHistoryInts;

typedef struct ShipCameraPushPoseHistoryInput {
    Vec3f position;
    ShipCameraPushPoseHistoryInts values;
} ShipCameraPushPoseHistoryInput;

typedef struct ShipCameraPushPoseHistoryHistory {
    Vec3f position_00;
    ShipCameraPushPoseHistoryInts values_0C;
    f32 timer_18;
    Vec3f direction_1C;
    Vec3f previous_direction_28;
    Vec3f previous_position_34;
    ShipCameraPushPoseHistoryInts previous_values_40;
} ShipCameraPushPoseHistoryHistory;

typedef struct ShipCameraPushPoseHistoryCamera {
    s32 current_00;
    s32 previous_04;
    s32 field_08;
    s32 cooldown_0C;
    u8 *entries_10;
    void *slots_14[0x80];
    Vec3f out_position_214;
    ShipCameraPushPoseHistoryInts out_values_220;
    f32 out_22C;
} ShipCameraPushPoseHistoryCamera;

typedef struct ShipBlendThreeAnglesAngles {
    s32 x;
    s32 y;
    s32 z;
} ShipBlendThreeAnglesAngles;

typedef struct ShipBlendThreeAnglesFrame {
    f32 x_00;
    f32 y_04;
    f32 z_08;
    ShipBlendThreeAnglesAngles angles_0C;
    f32 field_18;
    f32 pad_1C[3];
    f32 field_28;
    f32 field_2C;
    f32 field_30;
    f32 field_34;
    f32 field_38;
    f32 field_3C;
    ShipBlendThreeAnglesAngles angles_40;
} ShipBlendThreeAnglesFrame;

typedef struct ShipBlendThreeAnglesAnim {
    s32 from_00;
    s32 to_04;
    s32 total_08;
    s32 elapsed_0C;
    s32 pad_10;
    ShipBlendThreeAnglesFrame *frames_14[0x80];
    ShipBlendThreeAnglesFrame current_214;
} ShipBlendThreeAnglesAnim;

typedef struct ShipCameraInitCurrentEntryEntry {
    u8 pad_00[4];
    s32 field_04;
    s32 field_08;
    s32 field_0C;
    s32 field_10;
    s32 field_14;
    void *field_18;
} ShipCameraInitCurrentEntryEntry;

typedef struct ShipCameraInitCurrentEntryState {
    s32 field_00;
    u8 pad_04[0x0C];
    s32 field_10;
    s32 field_14;
    s32 field_18;
    s32 field_1C;
    ShipCameraInitCurrentEntryEntry entries[1];
} ShipCameraInitCurrentEntryState;

typedef struct ShipCameraInitCurrentEntryObject {
    u8 pad_00[0x1A08];
    s32 field_1A08;
    s32 field_1A0C;
} ShipCameraInitCurrentEntryObject;

typedef struct ShipRouteAdvanceProgressEntry {
    s32 field_00;
    s32 field_04;
    s32 field_08;
    s32 field_0C;
    s32 field_10;
    s32 field_14;
    void *field_18;
} ShipRouteAdvanceProgressEntry;

typedef struct ShipRouteAdvanceProgressState {
    s32 field_00;
    s32 field_04;
    s32 field_08;
    s32 field_0C;
    u8 pad_10[0x0C];
    s32 field_1C;
    ShipRouteAdvanceProgressEntry entries[2];
    s32 field_58;
    s32 field_5C;
    s32 field_60;
    s32 field_64;
    u32 field_68;
} ShipRouteAdvanceProgressState;

typedef struct ShipRouteResetProgressState {
    s32 field_00;
    s32 field_04;
    u32 field_08;
    u32 field_0C;
    u8 pad_10[0x0C];
    u32 field_1C;
    u32 field_20;
    u32 field_24;
    u32 field_28;
    u32 field_2C;
    u8 pad_30[8];
    void *field_38;
    u32 field_3C;
    u32 field_40;
    u32 field_44;
    u32 field_48;
    u8 pad_4C[8];
    void *field_54;
    u8 pad_58[0x0C];
    u32 field_64;
    u32 field_68;
} ShipRouteResetProgressState;

typedef struct ShipCameraArmFollowUpShotEntry {
    s32 field_00;
    s32 field_04;
    s32 field_08;
    s32 field_0C;
    s32 field_10;
    s32 field_14;
    signed char *field_18;
} ShipCameraArmFollowUpShotEntry;

typedef struct ShipCameraArmFollowUpShotState {
    s32 field_00;
    s32 field_04;
    s32 field_08;
    s32 field_0C;
    char pad_10[0x0C];
    s32 field_1C;
    ShipCameraArmFollowUpShotEntry entries[2];
    s32 field_58;
    s32 field_5C;
    s32 field_60;
    s32 field_64;
    s32 field_68;
} ShipCameraArmFollowUpShotState;

typedef struct ShipCameraTableEntryConfigureRecord {
    s16 field_00;
    s16 field_02;
    s16 field_04;
    s16 field_06;
    s16 field_08;
    s16 field_0A;
    s16 field_0C;
    s16 field_0E;
    s16 field_10;
    s16 field_12;
    s16 field_14;
    s16 field_16;
    s16 field_18;
    s16 field_1A;
    s16 field_1C;
    s16 field_1E;
    s16 field_20;
    s16 field_22;
    s16 field_24;
    s16 field_26;
    s16 field_28;
    s16 field_2A;
    s16 field_2C;
    s16 field_2E;
    s16 field_30;
} ShipCameraTableEntryConfigureRecord;

typedef struct ShipCameraTableEntryConfigureInput {
    s32 index_0;
    s32 index_1;
    s32 index_2;
    s32 index_3;
    s32 value_0;
    s32 value_1;
    s32 value_2;
    s32 value_3;
    s32 value_4;
    s32 value_5;
    s32 value_6;
    s32 value_7;
    s32 value_8;
    s32 value_9;
    s32 value_10;
    s32 value_11;
    s32 value_12;
    s32 value_13;
    s32 value_14;
    s32 value_15;
    s32 value_16;
    s32 value_17;
    s32 value_18;
    s32 value_19;
    s32 value_20;
} ShipCameraTableEntryConfigureInput;

typedef struct ShipLevelLookupTableBuildEntry {
    s16 index_00;
    s16 offset_02;
    s16 span_04;
} ShipLevelLookupTableBuildEntry;

typedef struct ShipAutoCameraCommandValueInput {
    char pad_00[0x24];
    s16 index_24;
    s16 index_26;
} ShipAutoCameraCommandValueInput;

typedef struct ShipAutoCameraCommandValueRecord {
    char pad_000[0xC];
    s32 active_0C;
    char pad_010[0x214 - 0x10];
} ShipAutoCameraCommandValueRecord;

typedef struct ShipCameraStateRegisterInput {
    s32 field_00;
    s32 field_04;
    s32 field_08;
    s32 field_0C;
    s32 field_10;
    s32 field_14;
    s32 field_18;
    s32 field_1C;
    s32 field_20;
    s32 field_24;
} ShipCameraStateRegisterInput;

typedef struct ShipCameraSlotDispatchCheckedInput {
    s32 index00;
} ShipCameraSlotDispatchCheckedInput;

typedef struct ShipCameraSlotSetupResource {
    u8 pad_00[0x1C8];
    GuestPtr field_1C8;
} ShipCameraSlotSetupResource;

typedef struct ShipCameraSlotSetupInput {
    s32 field_00;
    s32 mode_04;
    s32 field_08;
    s32 index_0C;
    s32 field_10;
    float value_14;
    float value_18;
    float value_1C;
    float value_20;
    float value_24;
    float value_28;
    float value_2C;
    float value_30;
    float value_34;
    float value_38;
    float value_3C;
    float value_40;
} ShipCameraSlotSetupInput;

typedef struct ShipCameraTrackStepObject {
    char pad_00[0x34];
    f32 values_34[12];
    f32 steps_64[12];
} ShipCameraTrackStepObject;

typedef struct ShipCameraClampParameterBanksParams {
    s32 phase_00;
    u8 pad_04[0x30];
    f32 values_34[2][12];
    f32 limits_94[2][2][12];
} ShipCameraClampParameterBanksParams;

typedef struct CameraTrack {
    s32 mode;
    u8 pad_004[0x30];
    f32 offset_z;
    f32 offset_x;
    f32 offset_y;
    f32 target_rate;
    f32 position_rate;
    f32 angle_rate;
    f32 angle_x;
    f32 angle_y;
    f32 distance;
    f32 eye_rate;
    f32 eye_height;
    f32 value_60;
    u8 pad_064[0xF0];
    GuestPtr rotation;
    GuestPtr position;
    GuestPtr offset_b;
    GuestPtr offset_a;
    GuestPtr target;
    s32 initialized;
    ShipBlendThreeAnglesAngles last_rotation;
    ShipBlendThreeAnglesAngles last_aim;
    u8 pad_184[0xC];
    Vec3f last_eye;
    Vec3f last_position;
    Vec3f eye;
    ShipBlendThreeAnglesAngles eye_rotation;
    f32 value_1C0;
    Vec3f current_position;
    Vec3f previous_position;
    Vec3f previous_eye;
    ShipBlendThreeAnglesAngles previous_eye_rotation;
} CameraTrack;

typedef struct ShipInputLimitsInitState {
    int field_00;
    unsigned char pad_04[0x30];
    float field_34;
    float field_38;
    float field_3C;
    float field_40;
    float field_44;
    float field_48;
    float field_4C;
    float field_50;
    float field_54;
    float field_58;
    float field_5C;
    float field_60;
    float field_64;
    float field_68;
    float field_6C;
    float field_70;
    float field_74;
    float field_78;
    float field_7C;
    float field_80;
    float field_84;
    float field_88;
    float field_8C;
    float field_90;
    float field_94;
    float field_98;
    float field_9C;
    float field_A0;
    float field_A4;
    float field_A8;
    float field_AC;
    float field_B0;
    float field_B4;
    float field_B8;
    float field_BC;
    float field_C0;
    float field_C4;
    float field_C8;
    float field_CC;
    float field_D0;
    float field_D4;
    float field_D8;
    float field_DC;
    float field_E0;
    float field_E4;
    float field_E8;
    float field_EC;
    float field_F0;
    float field_F4;
    float field_F8;
    float field_FC;
    float field_100;
    float field_104;
    float field_108;
    float field_10C;
    float field_110;
    float field_114;
    float field_118;
    float field_11C;
    float field_120;
    float field_124;
    float field_128;
    float field_12C;
    float field_130;
    float field_134;
    float field_138;
    float field_13C;
    float field_140;
    float field_144;
    float field_148;
    float field_14C;
    float field_150;
} ShipInputLimitsInitState;

typedef struct EffectRow {
    s16 offset_00;
    s16 scale_02;
    s16 kind_04;
    s16 first_06;
    s16 second_08;
} EffectRow;

typedef struct EffectSlot {
    char pad_00[0x04];
    s32 mode_04;
    void *owner_08;
    s32 kind_0C;
    s32 position_10;
    s32 depth_14;
    s32 pending_18;
    s32 ready_1C;
    s32 active_20;
    s32 handle_24;
} EffectSlot;

typedef struct ShipGunDisplayPostSoundInner {
    u8 pad_000[0x38];
    f32 position_x;
    f32 position_y;
    f32 position_z;
    u8 pad_044[0x1A8];
    u8 enabled_1EC;
    u8 index_1ED;
    u8 enabled_1EE;
    u8 clear_1EF;
    u8 value_1F0;
    u8 value_1F1;
    u8 pad_1F2[0x3A];
    s16 value_22C;
    s16 value_22E;
} ShipGunDisplayPostSoundInner;

typedef struct Matrix34 {
    float m[4][4];
} Matrix34;

typedef struct Rotation3 {
    int x;
    int y;
    int z;
} Rotation3;

typedef struct ShipCannonDisplayPoseModel {
    char pad0[0x38];
    SkiesRouteVec3 position;
    Rotation3 rotation;
} ShipCannonDisplayPoseModel;

typedef struct ShipCannonDisplayFireMatrix34 {
    f32 m[4][4];
} ShipCannonDisplayFireMatrix34;

typedef struct ShipCannonDisplayFireModel {
    u8 pad_000[0x38];
    Vec3f position;
    ShipBlendThreeAnglesAngles rotation;
    u8 pad_050[0x19C];
    u8 enabled_1EC;
    u8 index_1ED;
    u8 enabled_1EE;
    u8 clear_1EF;
    u8 value_1F0;
    u8 value_1F1;
    u8 pad_1F2[0x3A];
    s16 value_22C;
    s16 value_22E;
    s16 enabled_230;
} ShipCannonDisplayFireModel;

typedef struct ShipEffectSlotBindAnimation {
    u8 pad_000[0x44];
    f32 x_044;
    f32 y_048;
    f32 z_04C;
} ShipEffectSlotBindAnimation;

typedef struct ShipEffectSlotBindModel {
    u8 pad_000[0x1C8];
    GuestPtr animation_1C8;
    u8 pad_1CC[0x18];
    s32 value_1E4;
    u8 pad_1E8[0x0A];
    s8 enabled_1F2;
} ShipEffectSlotBindModel;

typedef struct ShipEffectSlotBindObject {
    u8 pad_000[0x24];
    ShipEffectSlotBindModel *model_024;
} ShipEffectSlotBindObject;

typedef struct ShipImpactSpellSpawnEffectEntry {
    int field0;
} ShipImpactSpellSpawnEffectEntry;

typedef struct ShipImpactSpellPcmNumberEntry {
    char pad0[5];
    signed char field5;
} ShipImpactSpellPcmNumberEntry;

typedef struct ShipTimedAttachmentUpdateModel {
    char pad0[0x38];
    float posX;
    float posY;
    float posZ;
    int rotX;
    int rotY;
    int rotZ;
} ShipTimedAttachmentUpdateModel;

typedef struct ShipTimedAttachmentUpdateState {
    char pad0[0x4];
    void *handle;
    int timer;
    SkiesTask *entry;
} ShipTimedAttachmentUpdateState;

typedef struct ShipAttachmentAttachResourceState {
    char pad0[0x4];
    void *handle;
    int timer;
    void *entry;
} ShipAttachmentAttachResourceState;

typedef struct ShipSmodeReadBytesEntry {
    int field0;
    signed char field4;
    signed char field5;
    signed char field6;
    signed char pad7[3];
    signed char fieldA;
} ShipSmodeReadBytesEntry;

typedef struct ShipSmodeEnabledEffectNumberEntry {
    int field0;
    signed char field4;
} ShipSmodeEnabledEffectNumberEntry;

/* ship_file_loader: the ship-battle model loader's state (config/data_layouts.json). */
typedef struct ShipFileLoader {
    int id;                             /* +0x00 the ship model being loaded (0 for none) */
    int loading;                        /* +0x04 set while the read is pending */
    int loaded;                         /* +0x08 set once the read is taken; the path is released when it is */
    char path[0x40];                    /* +0x0C the model file's path */
    void *request;                      /* retail +0x4C (host +0x50): the read field_data_request returned */
} ShipFileLoader;



typedef struct ShipNumberedEffectSpawnEntry {
    u8 pad_00[5];
    s8 slot_05;
    s8 mode_06;
    s8 first_07;
    s8 second_08;
    s8 tracked_09;
    s8 kind_0A;
    s8 context_0B;
    s16 fourth_0C;
    s8 flag_0E;
    s8 value_0F;
    s8 timer_10;
} ShipNumberedEffectSpawnEntry;

typedef struct ShipFollowSideTransformStream {
    s32 count;
    char pad_004[0x38];
    u32 field_03c;
    u32 field_040;
    u32 field_044;
    u32 field_048;
    u32 field_04c;
    u32 field_050;
} ShipFollowSideTransformStream;

typedef struct ShipFollowSideTransformStreamOwner {
    char pad_000[0x10];
    GuestPtr stream;
} ShipFollowSideTransformStreamOwner;

typedef struct ShipFollowSideTransformResourceData {
    char pad_000[0x17a];
    u16 id;
} ShipFollowSideTransformResourceData;

typedef struct ShipFollowSideTransformWork {
    s32 active;
    u32 field_004;
    u32 field_008;
    f32 field_00c;
    f32 field_010;
    u32 table_index;
    ShipFollowSideTransformResourceData *data;
    void *field_01c;
    void *field_020;
    s32 field_024;
} ShipFollowSideTransformWork;

typedef struct ShipFollowSideTransformContext {
    char pad_000[0x17a];
    u16 id;
    char pad_17c[0x4c];
    GuestPtr stream_owner;
    char pad_1cc[0x1c];
    GuestPtr resource;
    char pad_1ec[0x50];
    GuestPtr work;
} ShipFollowSideTransformContext;

typedef struct ShipFollowSideTransformSelf {
    char pad_000[0x19];
    u8 state;
    char pad_01a[0xa];
    ShipFollowSideTransformContext *context;
} ShipFollowSideTransformSelf;

_Static_assert(__builtin_offsetof(ShipTwoCannonAttackTaskStreamOwner, stream) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(ShipTwoCannonAttackTaskScript, data_68) == 0x68, "the script's data is retail +0x68");
_Static_assert(__builtin_offsetof(ShipTwoCannonAttackTaskLeader, script_21c) == 0x21C + SHIP_WORK_SHIFT, "the ship work's fields after the controller sit 0xC later (ship_work.h)");
_Static_assert(__builtin_offsetof(ShipTwoCannonAttackTaskLeader, fired_3a0) == 0x3A0 + SHIP_WORK_SHIFT, "the ship block keeps its retail words");
_Static_assert(__builtin_offsetof(ShipTwoCannonAttackTaskLeader, events_4f0) == 0x4F0 + SHIP_WORK_SHIFT, "the ship block keeps its retail words");
_Static_assert(__builtin_offsetof(ShipTwoCannonAttackTaskTail, target_c08) == 0xC08 + SHIP_WORK_SHIFT, "the ship work's fields after the controller sit 0xC later (ship_work.h)");
_Static_assert(__builtin_offsetof(ShipTwoCannonAttackTaskEntityData, hit_1ef) == 0x1EF, "actor +0x1EF keeps its retail offset");
_Static_assert(sizeof(ShipTwoCannonAttackTaskWork) == 0x128, "the work view is 0x128 host bytes");
_Static_assert(__builtin_offsetof(ShipTwoCannonAttackTaskData, id) == 0x17A, "actor id is retail +0x17A");
_Static_assert(__builtin_offsetof(ShipTwoCannonAttackTaskData, group_1e4) == 0x1E4, "actor +0x1E4 keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipTwoCannonAttackTaskData, leader_23c) == 0x23C, "actor work slot is retail +0x23C");
_Static_assert(sizeof(ShipTwoCannonAttackTaskData) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipTwoCannonAttackTaskResource, data) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ShipTwoCannonAttackTaskContext, field_e8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ShipTwoCannonAttackTaskContext, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(ShipTwoCannonAttackTaskContext, id_17a) == 0x17A, "actor id is retail +0x17A");
_Static_assert(__builtin_offsetof(ShipTwoCannonAttackTaskContext, stream_owner_1c8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ShipTwoCannonAttackTaskContext, resource_1e8) == 0x1E8, "actor leader slot is retail +0x1E8");
_Static_assert(__builtin_offsetof(ShipTwoCannonAttackTaskContext, work_23c) == 0x23C, "actor work slot is retail +0x23C");
_Static_assert(sizeof(ShipTwoCannonAttackTaskContext) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipTwoCannonAttackTaskSelf, state) == 0x19, "task state is retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(ShipTwoCannonAttackTaskSelf, context) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(StreamOwner, stream) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(StreamOwner, angle) == 0x54, "record angle is retail +0x54");
_Static_assert(__builtin_offsetof(ResourceData, id) == 0x17A, "actor id is retail +0x17A");
_Static_assert(__builtin_offsetof(ResourceData, payload) == 0x1E4, "actor aux slot is retail +0x1E4");
_Static_assert(__builtin_offsetof(ResourceData, finished) == 0x1EF, "actor +0x1EF keeps its retail offset");
_Static_assert(__builtin_offsetof(ResourceData, object) == 0x23C, "actor work slot is retail +0x23C");
_Static_assert(sizeof(ResourceData) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Resource, data) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(Context, animation) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(Context, resource) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(Context, id) == 0x17A, "actor id is retail +0x17A");
_Static_assert(__builtin_offsetof(Context, position) == 0x18C, "actor +0x18C keeps its retail offset");
_Static_assert(__builtin_offsetof(Context, phase) == 0x190, "actor +0x190 keeps its retail offset");
_Static_assert(__builtin_offsetof(Context, stream_owner) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(Context, leader) == 0x1E8, "actor leader slot is retail +0x1E8");
_Static_assert(__builtin_offsetof(Context, work) == 0x23C, "actor work slot is retail +0x23C");
_Static_assert(sizeof(Context) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Self, state) == 0x19, "task state is retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(Self, context) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(Model, guns) == 0x38, "gun rows are retail +0x38");
_Static_assert(__builtin_offsetof(Model, events) == 0x2DC, "event rows are retail +0x2DC");
_Static_assert(__builtin_offsetof(Model, reset) == 0x9F0, "+0x9F0 keeps its retail offset");
_Static_assert(sizeof(Model) == 0xa00, "the ship-battle record is 0xA00 bytes");
_Static_assert(sizeof(LeaderChannel) == 0x1C, "aux block slots are 0x1C retail bytes");
_Static_assert(__builtin_offsetof(LeaderData, active) == 0x10, "aux block partner word is retail +0x10");
_Static_assert(__builtin_offsetof(LeaderData, channels) == 0x14, "aux block slots are retail +0x14");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderTaskResourceData, object_23c) == 0x23C, "actor work slot is retail +0x23C");
_Static_assert(sizeof(ShipActorFollowLeaderTaskResourceData) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderTaskResource, data) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderTaskContext, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderTaskContext, id_17a) == 0x17A, "actor id is retail +0x17A");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderTaskContext, stream_owner_1c8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderTaskContext, resource_1e8) == 0x1E8, "actor leader slot is retail +0x1E8");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderTaskContext, work_23c) == 0x23C, "actor work slot is retail +0x23C");
_Static_assert(sizeof(ShipActorFollowLeaderTaskContext) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderTaskSelf, state_19) == 0x19, "task state is retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderTaskSelf, context_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderTaskResourceData, id) == 0x17A, "actor id is retail +0x17A");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderAnimatedTaskInner, field_e8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderAnimatedTaskInner, field_190) == 0x190, "actor +0x190 keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderAnimatedTaskInner, stream_owner_1c8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(ShipActorFollowLeaderAnimatedTaskInner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderAnimatedTaskObject, field_1d4) == 0x1D4 + SHIP_WORK_SHIFT, "the ship work's fields after the controller sit 0xC later (ship_work.h)");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderAnimatedTaskContext, field_e8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderAnimatedTaskContext, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderAnimatedTaskContext, id_17a) == 0x17A, "actor id is retail +0x17A");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderAnimatedTaskContext, stream_owner_1c8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderAnimatedTaskContext, resource_1e8) == 0x1E8, "actor leader slot is retail +0x1E8");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderAnimatedTaskContext, work_23c) == 0x23C, "actor work slot is retail +0x23C");
_Static_assert(sizeof(ShipActorFollowLeaderAnimatedTaskContext) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderAnimatedTaskSelf, state) == 0x19, "task state is retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderAnimatedTaskSelf, context) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderSwingTaskStreamOwner, stream) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderSwingTaskStreamOwner, field_050) == 0x50, "record rotation is retail +0x50");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderSwingTaskContext, object_e4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderSwingTaskContext, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderSwingTaskContext, id_17a) == 0x17A, "actor id is retail +0x17A");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderSwingTaskContext, stream_owner_1c8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderSwingTaskContext, resource_1e8) == 0x1E8, "actor leader slot is retail +0x1E8");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderSwingTaskContext, work_23c) == 0x23C, "actor work slot is retail +0x23C");
_Static_assert(sizeof(ShipActorFollowLeaderSwingTaskContext) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderSwingTaskSelf, state_19) == 0x19, "task state is retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderSwingTaskSelf, context_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ShipActorFollowLeaderSwingTaskObject, field_06c) == 0x6C + SHIP_WORK_SHIFT, "the ship work's fields after the controller sit 0xC later (ship_work.h)");
_Static_assert(__builtin_offsetof(ShipActorFollowSlotRotatedTaskSelf, state) == 0x19, "task state is retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(ShipActorFollowSlotRotatedTaskSelf, context) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ShipShpTaskWork, distance) == 0x2C + SHIP_WORK_SHIFT, "fields after the controller sit 0xC later (ship_work.h)");
_Static_assert(__builtin_offsetof(ShipShpTaskWork, matrix_1d4) == 0x1D4 + SHIP_WORK_SHIFT, "fields after the controller sit 0xC later (ship_work.h)");
_Static_assert(__builtin_offsetof(ShipShpTaskWork, ship) == 0x214 + SHIP_WORK_SHIFT, "fields after the controller sit 0xC later (ship_work.h)");
_Static_assert(sizeof(ShipShpTaskWork) == 0xC14 + SHIP_WORK_SHIFT, "the host block is 0xC20 bytes (ship_work.h)");
_Static_assert(sizeof(Resource1E4) == 0x88, "the aux block is 0x88 bytes");
_Static_assert(__builtin_offsetof(ShipObjectStepRoutePlaybackInner, count) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ShipObjectStepRoutePlaybackInner, phase) == 0x18C, "actor +0x18C keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipObjectStepRoutePlaybackInner, state) == 0x198, "actor +0x198 keeps its retail offset");
_Static_assert(sizeof(ShipObjectStepRoutePlaybackInner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipObjectStartRoutePlaybackListOwner, list) == 0x1C, "record chunk list is retail +0x1C");
_Static_assert(__builtin_offsetof(ShipObjectStartRoutePlaybackInner, count) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ShipObjectStartRoutePlaybackInner, next_item) == 0x0EC, "actor resource slot is retail +0xEC");
_Static_assert(__builtin_offsetof(ShipObjectStartRoutePlaybackInner, phase) == 0x190, "actor +0x190 keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipObjectStartRoutePlaybackInner, list_owner) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(ShipObjectStartRoutePlaybackInner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipRecordUpdateFromInputInput, rows_14) == 0x14, "input rows are retail +0x14");
_Static_assert(sizeof(ShipRecordUpdateFromInputRow) == 0x1C, "input rows are 0x1C bytes");
_Static_assert(__builtin_offsetof(ShipRecordUpdateFromInputSlot, flags_44) == 0x44, "row flags are retail +0x44 (ship_record_reset)");
_Static_assert(sizeof(ShipRecordUpdateFromInputSlot) == 0xA8, "rows are 0xA8 bytes (ship_record_reset, ship_record_set_value_48)");
_Static_assert(__builtin_offsetof(ShipRecordUpdateFromInputShip, input_08) == 0x08, "aux block is retail +0x08");
_Static_assert(__builtin_offsetof(ShipRecordUpdateFromInputShip, side_0E) == 0x0E, "side is retail +0x0E");
_Static_assert(__builtin_offsetof(ShipRecordUpdateFromInputShip, handle_1C) == 0x1C, "+0x1C keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipRecordUpdateFromInputShip, frames_2DC) == 0x2DC, "row history is retail +0x2DC");
_Static_assert(__builtin_offsetof(ShipRecordUpdateFromInputShip, pad_95C) == 0x95C, "sub-state is retail +0x95C");
_Static_assert(__builtin_offsetof(ShipRecordUpdateFromInputShip, marks_9C0) == 0x9C0, "marks are retail +0x9C0");
_Static_assert(__builtin_offsetof(ShipRecordUpdateFromInputShip, yaw_9D4) == 0x9D4, "+0x9D4 keeps its retail offset");
_Static_assert(sizeof(ShipRecordUpdateFromInputShip) <= 0xA00, "the record is 0xA00 bytes");
_Static_assert(__builtin_offsetof(ShipRecordBuildTransformVector, x) == 0x44, "record position is retail +0x44");
_Static_assert(__builtin_offsetof(ShipRecordBuildTransformResource, vector) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(ShipRecordBuildTransformResource) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipRecordResetLeaf, value_7C) == 0x7C, "aux row counters are retail +0x28 + 0x1C k");
_Static_assert(__builtin_offsetof(ShipRecordResetContainer, owner_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ShipRecordResetOwner, leaf_1E4) == 0x1E4, "actor aux slot is retail +0x1E4");
_Static_assert(sizeof(ShipRecordResetOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipRecordResetResource, container_10) == 0x10, "aux block partner word is retail +0x10");
_Static_assert(__builtin_offsetof(ShipRecordResetSelf, resource_08) == 0x08, "aux block is retail +0x08");
_Static_assert(__builtin_offsetof(ShipRecordResetSelf, value_18) == 0x18, "+0x18 keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipRecordResetSelf, value_44) == 0x44, "row flags are retail +0x44");
_Static_assert(__builtin_offsetof(ShipRecordResetSelf, value_2DC) == 0x2DC, "row history is retail +0x2DC");
_Static_assert(__builtin_offsetof(ShipRecordResetSelf, value_9A8) == 0x9A8, "+0x9A8 keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipRecordResetSelf, value_9F0) == 0x9F0, "+0x9F0 keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipRecordInitData, field_1e4) == 0x1E4, "actor aux slot is retail +0x1E4");
_Static_assert(sizeof(ShipRecordInitData) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipRecordInitSelf, field_08) == 0x08, "aux block is retail +0x08");
_Static_assert(__builtin_offsetof(ShipRecordInitSelf, field_0e) == 0x0E, "owner index is retail +0x0E (ship_record_build_transform, ship_side_status_bits)");
_Static_assert(__builtin_offsetof(ShipRecordInitSelf, sub) == 0x95C, "sub-states are retail +0x95C");
_Static_assert(__builtin_offsetof(ShipRecordInitSelf, field_9a4) == 0x9A4, "+0x9A4 keeps its retail offset");
_Static_assert(sizeof(ShipRecordInitSelf) <= 0xA00, "the record is 0xA00 bytes");
_Static_assert(sizeof(ShipCameraBlocksAllocateState) == 0x468, "the camera manager is 0x468 host bytes (ship_blend_three_angles)");
_Static_assert(__builtin_offsetof(ShipCameraPushPoseHistoryCamera, out_position_214) == 0x418, "pose output where ship_blend_three_angles writes it");
_Static_assert(sizeof(ShipCameraInitCurrentEntryEntry) == 0x20, "entries 0x20 host bytes apart, as ship_route_advance_progress indexes them");
_Static_assert(__builtin_offsetof(ShipCameraInitCurrentEntryState, entries) == 0x20, "entries at +0x20, as ship_route_advance_progress has them");
_Static_assert(__builtin_offsetof(ShipCameraSlotSetupResource, field_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(ShipCameraSlotSetupResource) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(CameraTrack, rotation) == 0x154, "reference words are retail +0x154 (ship_camera_track_store_references)");
_Static_assert(__builtin_offsetof(CameraTrack, target) == 0x164, "target is retail +0x164 (ship_camera_track_store_references)");
_Static_assert(__builtin_offsetof(CameraTrack, initialized) == 0x168, "initialized is retail +0x168 (ship_camera_state_clear_word_168)");
_Static_assert(__builtin_offsetof(CameraTrack, eye) == 0x1A8, "eye is retail +0x1A8 (ship_camera_blocks_allocate's frame slot, entry +0x1C8)");
_Static_assert(sizeof(CameraTrack) == 0x1F4, "the track fills its 0x214-byte pool entry from +0x20");
_Static_assert(__builtin_offsetof(ShipGunDisplayPostSoundInner, enabled_1EC) == 0x1EC, "actor +0x1EC keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipGunDisplayPostSoundInner, value_22C) == 0x22C, "actor +0x22C keeps its retail offset");
_Static_assert(sizeof(ShipGunDisplayPostSoundInner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipCannonDisplayPoseModel, rotation) == 0x44, "actor rotation keeps its retail +0x44");
_Static_assert(__builtin_offsetof(ShipCannonDisplayFireModel, enabled_1EC) == 0x1EC, "actor +0x1EC keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipCannonDisplayFireModel, enabled_230) == 0x230, "actor +0x230 keeps its retail offset");
_Static_assert(sizeof(ShipCannonDisplayFireModel) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipEffectSlotBindAnimation, x_044) == 0x44, "record position is retail +0x44");
_Static_assert(__builtin_offsetof(ShipEffectSlotBindModel, animation_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ShipEffectSlotBindModel, value_1E4) == 0x1E4, "actor +0x1E4 keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipEffectSlotBindModel, enabled_1F2) == 0x1F2, "actor +0x1F2 keeps its retail offset");
_Static_assert(sizeof(ShipEffectSlotBindModel) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipEffectSlotBindObject, model_024) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ShipSmodeReadBytesEntry, field5) == 0x05, "byte +5 keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipSmodeReadBytesEntry, fieldA) == 0x0A, "byte +0x0A keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipSmodeEnabledEffectNumberEntry, field4) == 0x04, "enable byte is retail +4");
_Static_assert(__builtin_offsetof(ShipFollowSideTransformStreamOwner, stream) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(ShipFollowSideTransformContext, id) == 0x17A, "actor id is retail +0x17A");
_Static_assert(__builtin_offsetof(ShipFollowSideTransformContext, stream_owner) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ShipFollowSideTransformContext, resource) == 0x1E8, "actor leader slot is retail +0x1E8");
_Static_assert(__builtin_offsetof(ShipFollowSideTransformContext, work) == 0x23C, "actor work slot is retail +0x23C");
_Static_assert(sizeof(ShipFollowSideTransformContext) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipFollowSideTransformSelf, state) == 0x19, "task state is retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(ShipFollowSideTransformSelf, context) == 0x28, "task slot 0 is at host +0x28 (task.h)");

extern ShipActorMessages ship_actor_messages;
extern char ship_missing_resource_message[];
extern char ship_leader_mismatch_message[];
extern char ship_no_main_cannon_message[];
extern char ship_no_sub_cannon_message[];
extern char ship_camera_command_error[];
extern char ship_camera_value_error[];
extern char ship_camera_state_error[];
extern char ship_camera_slot_error[];
extern char ship_camera_setup_error[];
extern SkiesRouteVec3 ship_attachment_offset;
extern SkiesRouteVec3 ship_attachment_zero;
extern Vec3f ship_cannon_fire_point;
extern Vec3f ship_cannon_fire_zero;
extern SkiesRouteVec3 ship_cannon_pose_point;
extern SkiesRouteVec3 ship_cannon_pose_zero;
extern char ship_impact_spell_se_error[];
extern char ship_impact_spell_effect_error[];
extern char ship_smode_error[];
extern char ship_model_path_prefix[];
extern char ship_hit_cell_kind_error[];
extern char ship_follow_side_error[];
extern char ship_follow_side_leader_error[];
extern u8 ship_swing_name_pairs[];
extern s16 ship_level_boundaries[];
extern EffectRow ship_actor_effect_rows[];
extern ShipNumberedEffectSpawnEntry *ship_numbered_effects[];
extern void** ship_smode_records[];
extern ShipImpactSpellSpawnEffectEntry *ship_smode_effects[];
extern ShipImpactSpellSpawnEffectEntry *ship_impact_spell_effects[];
extern ShipFileLoader ship_file_loader;
extern s8 ship_effect_flags_previous[];
extern s8 ship_effect_flags_current[];
extern ShipCameraPushPoseHistoryHistory ship_camera_pose_history;
extern Vec3f camera_view;
extern s32 player_ship_spawned;
extern void *ship_camera_pose_entry;
extern void *ship_camera_step_codes;
extern void *ship_camera_block;
extern void *ship_camera_manager;
extern void *ship_camera_selection;
extern void *ship_camera_table_entries;
extern void *ship_auto_camera_table;
extern void *ship_camera_slots;
extern unsigned char *ship_hit_cells;
extern s32 ship_round_phase;
extern s32 ship_round_start_clock;
extern u8 *ship_channel_flags;
extern s8 *ship_lane_table;
extern s32 ship_view_side;
extern s32 ship_rule_turn;
extern s32 ship_round_counter;
extern float ship_battle_clock;
extern Actor *player_actor;
extern const char ship_leader_object_name[];

extern void camera_task_request_shutdown(void);
extern s32 sync_sequence_destroy(u16 handle);
extern void *effect_manager_copy(int resource, int handle);
extern void route_task_release(ShipTwoCannonAttackTaskSelf *self);
extern void field_data_release_path(char *path);
extern void *field_data_take_result(void *resource);
extern void *field_data_request(char *name, s32 limit);
extern void *field_index_spawned_object(u32 id);
extern s32 ship_resource_name_prefix_class(ResourceData *);
extern s32 ship_pick_slot_facing_farthest(s32 side, s32 target);
extern void ship_records_clear_pending_flags(void);
extern void ship_owner_mark_output_pending(s32 index, s32 slot);
extern void ship_combination_queue_add(s16 first, s16 second);
extern void ship_record20_clear(void *self);
extern void *ship_pcm_stream_take_and_start(s32 stream_number);
extern int ship_pcm_stream_prepare(int stream_number);
extern void ship_pcm_stream_release_current(void);
extern void ship_multi_se_stop(void);
extern void *ship_multi_se_start(s32 effect, s32 sequence);
extern void ship_sound_bank_select(int group, int number);
extern void ship_effect_slot_stop_sound(s32 handle);
extern s32 ship_sound_event_post(s32 group, s32 kind, s32 limit, s32 flags);
extern void ship_owner_bind_matrices(int index, void *matrix_a, void *matrix_b);
extern void ship_aim_relative_angles(s32 target, s32 index, s32 *yaw_out, s32 *pitch_out, f32 value);
extern float ship_direction_negated_submit(void *first, void *second, float first_angle, float second_angle);
extern void ship_route_owner_register(s32 index, void *primary, void *secondary, void *callback);
extern int ship_id_range_reserve_30(void);
extern int ship_entry_index_by_id(int identifier);
extern void ship_context_build_matrix(void *destination, ShipTwoCannonAttackTaskContext *context, s32 *position_offset, s32 *rotation_offset, void *callback);
extern void ship_context_apply_position_rotation(void *matrix, Actor *transform);
extern void ship_actor_sample_animation_into(void *object, void *transform);
extern void ship_actor_draw_static(ShipTwoCannonAttackTaskContext *context, void *nested);
extern void ship_actor_draw_animated(ShipTwoCannonAttackTaskContext *context, void *nested);
extern void ship_diagnostic_record(char *, int, int);
extern void ship_diagnostic_format(char *message, int value);
extern void ship_resource_hook_loaded_empty(s32 resource);
extern void ship_resource_hook_missing_empty(s32 resource);
extern void ship_lane_sample_with_facing(Transform *transform, int index, double frame);
extern void ship_lane_table_sample(Transform *out, s32 index, f32 frame);
extern void direction_to_masked_rotation(s32 rotation[3], const Vec3f *vector);
extern void ship_emitter_arm(SkiesEmitterState *state, SkiesDisplayVec *position, s32 *words);
extern void ship_state_header_clear(void *state);
extern void ship_display_control_run_emitter(SkiesEmitterState *state);
extern void ship_display_control_configure_emitter(SkiesEmitterState *state, void *output, s32 mode, s32 value_3c, s32 value_40, s32 records, void *owner);
extern void ship_emitter_free(void *handle);
extern void *ship_emitter_allocate(void);
extern s32 script_actor_step(ShipTwoCannonAttackTaskContext *context);
extern void script_handler_install(Actor *owner, s32 route, void (*callback)(void *));
extern void actor_script_state_free(ShipTwoCannonAttackTaskContext *context);
extern s32 actor_script_state_create(ShipShpTaskSelf *self);
extern void positional_emitter_start(s32 handle, s32 position, s8 kind, void *owner, f32 a, f32 b, f32 c, f32 depth);
extern void debug_print_compiled_out(char *format, ...);
extern void words_copy_block(void *destination, const void *source, unsigned int length);
extern void arena_free_list0_clone(void *resource);
extern void *arena_allocate_counted_flagged_list0(u32 count, u32 size);
extern void *arena_allocate_tracked(s32 size);
extern void actor_switch_motion(s32 target, ShipActorFollowLeaderTaskContext *context, f32 phase);
extern void texcoord_clear_tree_flags(void *object);
extern void texcoord_translate_tree(void *object, s32 first, s32 second, s32 mode);
extern void script_request_queue(void *handle);
extern s32 script_request_queue_tag1(u32 identifier);
extern s32 texture_cache_release_list(void *, s32);
extern s32 texture_cache_register_list(void *table);
extern void spring_value_disable(void *interp);
extern void spring_value_disable_copy(void *interp);
extern void spring_value_set_numbers(float *interp, float value, float velocity, float unused, float target, float duration, float damping);
extern void spring_value_set_target(float *interp, float target);
extern void spring_value_enable(int *interp);
extern f32 spring_value_step(SpringValue *interp);
extern void interp_set_free(void *);
extern void *interp_set_create(s32);
extern f32 interp_track_value(void *, int);
extern s32 interp_set_step(void *);
extern void interp_track_setup(void *, int, u32, f32, u32, u32, f32, f32, f32, f32);
extern void interp_set_start(void *, s32, f32);
extern int game_rand(void);
extern int fn_8025EF88(const char *left, const char *right);
extern char *fn_8025F120(char *dst, const char *src);
extern double fn_802629B0(double y, double x);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern f32 angle_sine_16bit(s32 value);
extern void render_matrix_transform_point(const void *matrix, const void *input, void *output);
extern void render_matrix_rotate_yxz(s32 matrix, s32 x, s32 y, s32 z);
extern f32 vector_length(const Vec3f *vector);
extern void render_matrix_copy(void *destination, void *source);
extern void render_matrix_translate(float matrix[4][4], float x, float y, float z);
extern void render_matrix_set_identity(void *matrix);
extern void render_matrix_clear_translation(float *matrix);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void *memcpy(void *destination, const void *source, u32 size);
extern void *memset(void *dest, int value, unsigned int size);

void ship_two_cannon_attack_task(ShipTwoCannonAttackTaskSelf *self);
void ship_gun_turret_task(Self *self);
void ship_actor_follow_leader_task(ShipActorFollowLeaderTaskSelf *self);
void ship_actor_follow_leader_animated_task(ShipActorFollowLeaderAnimatedTaskSelf *self);
void ship_actor_follow_leader_swing_task(ShipActorFollowLeaderSwingTaskSelf *self);
void ship_actor_follow_slot_animated_task(ShipActorFollowLeaderAnimatedTaskSelf *self);
void ship_actor_follow_slot_rotated_task(ShipActorFollowSlotRotatedTaskSelf *self);
void ship_route_callback(void *object);
void ship_shp_task(ShipShpTaskSelf *self);
void ship_route_reset_callback(void *object);
void ship_object_step_route_playback(ShipObjectStepRoutePlaybackStruct *playback, f32 value);
void ship_object_start_route_playback(ShipObjectStartRoutePlaybackSelf *self, s32 target, s32 value, s32 wrap_phase, s32 timer);
void ship_record_update_from_input(void *arg);
void ship_record_reset_frame_fields(ShipRecordResetFrameFieldsUnk *secondary);
void ship_record_classify_slots(ShipRecordClassifySlotsSelf *self);
void ship_record_mark_pending(struct ShipRecordMarkPendingStruct *self);
void ship_block_clear_and_tag(ShipBlockClearAndTagSelf *self, int value);
void ship_cells_find_change_boundaries(ShipCellsFindChangeBoundariesSelf *self);
void ship_cells_mark_angular_span(ShipCellsMarkAngularSpanBar *bar, int angle_wide, s32 upper_base, s32 lower_base, s32 low, s32 high, s32 upper_offset, s32 lower_offset);
void ship_record_release_on_mode_change(void* object);
void ship_record_build_transform(ShipRecordBuildTransformObject *object, float matrix[4][4]);
void ship_record_reset(ShipRecordResetSelf *self);
s32 ship_side_status_bits(ShipSideStatusBitsSelf *self, s32 mode);
int ship_gun_latch_no_index_event(ShipGunLatchNoIndexEventSelf *self, ShipGunLatchNoIndexEventRecord *record);
void ship_record_set_value_48(char *records, int index, int value_wide);
void ship_record_init(ShipRecordInitSelf *self, u32 id, int value);
void ship_camera_blocks_free(void);
void ship_camera_blocks_allocate(void);
void ship_camera_push_pose_history(ShipCameraPushPoseHistoryInput *input, f32 *out, const Vec3f *direction);
void ship_route_reset_frame_state(void);
void ship_blend_three_angles(ShipBlendThreeAnglesAnim *anim);
void ship_camera_init_current_entry(ShipCameraInitCurrentEntryState *state, void *table, ShipCameraInitCurrentEntryObject *object);
s32 ship_route_advance_progress(ShipRouteAdvanceProgressState *state);
void ship_route_reset_progress(ShipRouteResetProgressState *state);
void ship_camera_arm_follow_up_shot(ShipCameraArmFollowUpShotState *state, s32 index, s32 first, s32 second);
void ship_camera_table_entry_configure(ShipCameraTableEntryConfigureRecord *base, ShipCameraTableEntryConfigureInput *input);
void ship_level_lookup_table_build(void);
s32 ship_auto_camera_command_value(s32 *state, s32 command, ShipAutoCameraCommandValueInput *input);
void ship_camera_state_register(s32 *state, ShipCameraStateRegisterInput *input);
void ship_camera_slot_dispatch_checked(unsigned char *slots, ShipCameraSlotDispatchCheckedInput *input);
void ship_camera_slot_setup(u8 *slot, ShipCameraSlotSetupInput *input);
void ship_camera_track_step(ShipCameraTrackStepObject *object, s32 apply);
void ship_camera_state_clear_word_168(u8 *camera_state);
void ship_camera_track_store_references(u8 *track, void *position, void *rotation, void *second_offset, void *first_offset, void *target);
void ship_camera_clamp_parameter_banks(ShipCameraClampParameterBanksParams *params, int update_second);
void ship_camera_save_working_block(void* object);
void ship_camera_restore_working_block(void* object);
void ship_camera_track_update(CameraTrack *track);
void ship_input_limits_init(ShipInputLimitsInitState *state);
void ship_effect_slot_start_deferred(EffectSlot *slot);
s32 ship_effect_slot_enable(EffectSlot *slot, s32 enable, s32 kind, s32 position, s32 depth);
void ship_route_owner_effect_slot(SkiesRouteEffect *state, s32 index, u32 value, void *resource);
void ship_gun_display_init(SkiesDisplayControl *self);
void ship_gun_display_post_sound(SkiesDisplayControl *self, f32 x, f32 y, f32 z);
void ship_display_worker_preset(s32 object, s32 first, s32 second);
void ship_display_control_release_emitter(SkiesDisplayControl *owner);
void ship_cannon_display_pose(SkiesDisplayControl *self, void *matrix);
void ship_cannon_display_fire(SkiesDisplayControl *self, void *matrix, s32 value, s32 enabled);
void ship_cannon_display_reset(SkiesDisplayControl *owner);
void ship_effect_slot_bind(SkiesDisplayControl *self, s32 value, s32 value_2, s32 value_3, s32 mode, s32 resource_object, s32 resource_b, s32 resource_a, s32 resource_c, s32 resource_d, s32 resource_e, s32 unused);
void ship_cannon_display_set_enabled(int *control, int enabled);
void ship_cannon_display_init(SkiesDisplayControl *self);
void ship_impact_spell_spawn_effect(int index, void *owner, int side);
int ship_impact_spell_pcm_number(int index);
int ship_impact_spell_effect_number(int index);
void ship_timed_attachment_update(ShipTimedAttachmentUpdateState *self, void *matrix);
int ship_attachment_attach_resource(ShipAttachmentAttachResourceState *self, u32 id);
void ship_attachment_release(ShipAttachmentAttachResourceState *self);
void ship_attachment_init(void *self);
void ship_smode_effect_spawn(int index, void* second, void* third);
void ship_smode_read_bytes(int index, int *out5, int *out6, int *outA);
int ship_smode_enabled_effect_number(int index);
int ship_smode_effect_number(int index, int tableIndex);
void ship_model_loader_release_path(void);
void ship_model_loader_clear_state(void);
void ship_model_loader_start(s32 id);
void ship_model_loader_release_path_twin(void);
void ship_model_loader_finish_when_ready(void);
void *ship_numbered_effect_spawn(s32 number, void *context, int quiet_wide);
void ship_effects_stop_all_forward(unsigned int handle);
void ship_roll_frame_effect_flags(void);
void ship_subsystem_hook_shutdown_empty(void);
void ship_subsystem_hook_refresh_empty(void);
void ship_subsystem_hook_empty(void);
void ship_subsystem_hook_init_empty(void);
void ship_hit_cells_free(void);
void ship_hit_cells_allocate(void);
void ship_script_set_hit_cell_kinds(void *unused, float *values);
s32 ship_resource_slots_refresh(void);
int ship_hit_cells_get_selector(int side);
void ship_hit_cells_set_selector(int side, int selector);
void ship_follow_side_transform(ShipFollowSideTransformSelf *self);
void ship_route_owner_register_motion(s32 index, s32 mode, s32 slot, void *context, f32 value_a, f32 value_b);

/* --- 0x8014B6F8: two-cannon attack task --- */

#define SHIP_TWO_CANNON_ATTACK_TASK_ENTITY(cannon) ((SkiesTask *)HOST((cannon)->object_28))

#define SHIP_TWO_CANNON_ATTACK_TASK_STREAM(context) ((ShipTwoCannonAttackTaskStream *)HOST(((ShipTwoCannonAttackTaskStreamOwner *)HOST((context)->stream_owner_1c8))->stream))

#define SHIP_TWO_CANNON_ATTACK_TASK_LEADER(context) ((ShipTwoCannonAttackTaskResource *)HOST((context)->resource_1e8))

#define SHIP_TWO_CANNON_ATTACK_TASK_STREAM_VALUE(context, index)                                        \
    (SHIP_TWO_CANNON_ATTACK_TASK_STREAM(context)->count > (index)                                       \
         ? SHIP_TWO_CANNON_ATTACK_TASK_STREAM(context)->values[index]                                   \
         : 0)

/*
 * Departure from the decomp: the actor (the task's 0x270-byte payload) keeps its
 * retail layout, so its animation (+0xE8), texture list (+0x100), field record
 * (+0x1C8), leader (+0x1E8: the leader's task, as its guest address) and work (+0x23C)
 * slots hold guest addresses (guest.h); so do the record's parameter list (+0x10,
 * model_data.h) and the leader actor's own work slot (+0x23C). The task's slot 0 is at
 * host +0x28 (task.h), for this task, the leader's and the cannons' entity tasks. The
 * work object (arena_allocate_counted_flagged_list0) and its cannons are not decided by the actor layout and keep
 * the host views the decomp declares, so the work holds the leader's work as a host
 * pointer. The leader's work is the ship task's (ship_shp_task), whose fields from retail
 * +0x2C on sit 0xC later on the host (ship_work.h); its ship block at +0x214 is the
 * retail-layout 0xA00 record ship_record_init fills, so the aux block at its +0x08 is a guest
 * address (the first ship battle crashed reading it and the next word as one 8-byte
 * pointer, 0x91B4256091B424F0), and the aux block keeps its retail words: the partner at
 * +0x10 is a guest address and its data starts at +0x68; the route controller inside it keeps ship_object_start_route_playback's
 * host view (a host pointer to this actor). The two cannons are display controls at
 * retail layout (display_control.h, 0x70 bytes each), the layout ship_cannon_display_init,
 * ship_effect_slot_bind, ship_cannon_display_reset, ship_cannon_display_fire, ship_cannon_display_pose and ship_display_control_release_emitter share, so their
 * bound entity task (+0x28) and effect tasks (+0x44, +0x5C) are guest addresses, and
 * +0x30/+0x38 are the effect numbers ship_numbered_effect_spawn takes (declared here with its
 * definition's parameters). The work view is 0x128 host bytes, so it is allocated and
 * cleared at sizeof instead of retail's 0x110, which the host stores to the second
 * cannon and the projectile overran.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 */

/* Script parameter block: `count` words follow the header; a missing word
 * reads as zero. */

/* As defined (src/game/shipbattle/fn_801528AC.c): the third word is a value it never reads, and
 * ship_cannon_display_pose takes two arguments; the decomp passed the target pointer and a third
 * argument, which PowerPC ignored. */

/*
 * ship_two_cannon_attack_task: a ship's scripted two-cannon attack task, following its leader ship.
 *
 * Game: fires a ship's pair of cannons in a ship battle on its leader's script: loads the
 *   effect resource, starts the leader's script and route controller, builds the front
 *   and rear cannon effects, and each frame updates any projectile and both cannon
 *   displays, advancing when the script's fire event triggers.
 * In: self, the task; its actor's field record supplies the script parameters (stream
 *   words 14..20: resource, cannon set-ups, three sound ids). The leader (+0x1E8) must be a
 *   "shp" task (ship_shp_task).
 * Out: nothing.
 * Side effects: allocates the work block (host sizeof, retail 0x110), starts effect tasks
 *   (ship_cannon_display_init, ship_effect_slot_bind, ship_numbered_effect_spawn), may draw from the battle RNG for the leader's
 *   timing.
 * Confirmed: the Blackbeard replay faulted here on 0x91B4256091B424F0, two guest addresses
 *   read as one pointer from the leader's ship block (PR #91;
 *   the development notes "Into the battle"); behaviour from
 *   the decompiled source.
 */
void ship_two_cannon_attack_task(ShipTwoCannonAttackTaskSelf *self) {
    ShipTwoCannonAttackTaskContext *context;
    ShipTwoCannonAttackTaskResource *resource;
    ShipTwoCannonAttackTaskWork *work;
    FieldActor *inner;
    ShipTwoCannonAttackTaskCannon *front;
    ShipTwoCannonAttackTaskCannon *rear;
    u8 callback[0x40];
    s32 sound_a;
    s32 sound_b;
    s32 sound_c;
    ShipTwoCannonAttackTaskEvent *event;

    context = self->context;
    switch (self->state) {
    case 0:
    case 0xfe:
        texture_cache_register_list(HOST(context->resource_100));
        actor_script_state_create(self);
        self->state = 1;
        break;

    case 1:
        resource = field_index_spawned_object(SHIP_TWO_CANNON_ATTACK_TASK_STREAM_VALUE(context, 14));
        context->resource_1e8 = GUEST(resource);
        if (resource == 0) {
            debug_print_compiled_out(ship_missing_resource_message, context->id_17a);
        }

        self->state = 2;
        work = arena_allocate_counted_flagged_list0(1, sizeof(ShipTwoCannonAttackTaskWork));
        context->work_23c = GUEST(work);
        front = &work->first_28;
        rear = &work->second_98;
        memset(work, 0, sizeof(ShipTwoCannonAttackTaskWork));
        work->leader = HOST(SHIP_TWO_CANNON_ATTACK_TASK_LEADER(context)->data->leader_23c);
        if (work->leader == 0 ||
            (work->leader != 0 && fn_8025EF88((char *)work->leader, ship_leader_object_name) != 0)) {
            debug_print_compiled_out(ship_leader_mismatch_message, context->id_17a, SHIP_TWO_CANNON_ATTACK_TASK_LEADER(context)->data->id);
        }
        ship_record_set_value_48(work->leader->script_214, 2, 0x46);
        work->active = 1;
        memset(&work->controller, 0, sizeof(work->controller));
        work->controller.inner = (FieldActor *)context;
        work->controller.target = -1;
        work->controller.index = -1;
        work->controller.index = 0;
        ship_object_start_route_playback(&work->controller, 0, 1, 0, 10);

        sound_a = SHIP_TWO_CANNON_ATTACK_TASK_STREAM_VALUE(context, 18);
        sound_b = SHIP_TWO_CANNON_ATTACK_TASK_STREAM_VALUE(context, 19);
        sound_c = SHIP_TWO_CANNON_ATTACK_TASK_STREAM_VALUE(context, 20);
        if (sound_a == 0) {
            sound_a = 0x87F0;
        }
        if (sound_b == 0) {
            sound_b = 0x75F8;
        }
        if (sound_c == 0) {
            sound_c = 0x7724;
        }
        ship_cannon_display_init(front);
        ship_effect_slot_bind(front, context->id_17a, work->leader->side_008 ^ 1,
                    SHIP_TWO_CANNON_ATTACK_TASK_LEADER(context)->data->group_1e4, 2,
                    SHIP_TWO_CANNON_ATTACK_TASK_STREAM_VALUE(context, 15), SHIP_TWO_CANNON_ATTACK_TASK_STREAM_VALUE(context, 16), 0, 0, 0, 0, 0);
        ship_cannon_display_init(rear);
        ship_effect_slot_bind(rear, context->id_17a, work->leader->side_008 ^ 1,
                    SHIP_TWO_CANNON_ATTACK_TASK_LEADER(context)->data->group_1e4, 3, SHIP_TWO_CANNON_ATTACK_TASK_STREAM_VALUE(context, 17), 0,
                    sound_a, sound_b, sound_c, 0, 0);
        work->leader->joined_3a4++;
        /* fall through */
    case 2:
        work = (ShipTwoCannonAttackTaskWork *)HOST(context->work_23c);
        front = &work->first_28;
        rear = &work->second_98;
        if (((ShipTwoCannonAttackTaskTail *)work->leader)->randomize_c04 != 0) {
            work->slot = (context->id_17a & 3) * 2 +
                         (s32)(2.0 * (0.99 * (3.0517578e-5f * (f32)game_rand())));
            if (work->projectile_108 != 0) {
                ((void (*)(void *))ship_effects_stop_all_forward)(work->projectile_108);
                work->projectile_108 = 0;
            }
            ship_cannon_display_reset(front);
            ship_cannon_display_reset(rear);
        }
        ship_context_build_matrix(work->leader->callback_1d4, context, 0, 0, callback);
        if (work->active != 0) {
            event = &work->leader->events_4f0[work->slot];
            if (((ShipTwoCannonAttackTaskScript *)HOST(work->leader->script_21c))->active_10 != 0) {
                if (event->fire_70 != 0) {
                    work->armed_10c = 1;
                    ship_object_start_route_playback(&work->controller, 0x14, 1, 0, 10);
                    work->leader->fired_3a0++;
                }
                if (event->stop_84 != 0) {
                    ship_object_start_route_playback(&work->controller, 0x1e, 1, 0, 10);
                    work->armed_10c = 0;
                }
                if (event->launch_7c != 0) {
                    work->armed_10c = 0;
                    ship_numbered_effect_spawn(front->resource_b_38, HOST(front->entry_b_44),
                                (s16)work->leader->side_008);
                    ship_cannon_display_fire(front, callback,
                                (s32)(__INTPTR_TYPE__)((ShipTwoCannonAttackTaskTail *)work->leader)->target_c08, 0);
                    work->leader->launched_3a2++;
                }
                if (event->count_a4 != 0) {
                    work->leader->counted_448++;
                }
                if (event->release_c0 != 0) {
                    ship_cannon_display_fire(rear, callback,
                                (s32)(__INTPTR_TYPE__)((ShipTwoCannonAttackTaskTail *)work->leader)->target_c08,
                                ship_gun_latch_no_index_event(work->leader->script_214, ((ShipTwoCannonAttackTaskScript *)HOST(work->leader->script_21c))->data_68));
                    work->projectile_108 = ship_numbered_effect_spawn(rear->resource_a_30,
                                                       HOST(rear->entry_a_5c),
                                                       (s16)work->leader->side_008);
                    work->leader->released_44a++;
                }
            }
        }
        ship_cannon_display_pose(front, callback);
        ship_cannon_display_pose(rear, callback);
        if (work->projectile_108 != 0 && rear->object_28 != 0 &&
            ((ShipTwoCannonAttackTaskEntityData *)TASK_SLOT0(SHIP_TWO_CANNON_ATTACK_TASK_ENTITY(rear)))->hit_1ef != 0) {
            ((ShipTwoCannonAttackTaskEntityData *)TASK_SLOT0(SHIP_TWO_CANNON_ATTACK_TASK_ENTITY(rear)))->hit_1ef = 0;
            ((void (*)(void *))ship_effects_stop_all_forward)(work->projectile_108);
            work->projectile_108 = 0;
        }
        if (script_actor_step(self->context) != 0) {
            break;
        }
        if (context->field_e8 != 0) {
            s32 wrap = work->controller.wrap_phase;
            if (wrap != 0) {
                if (work->controller.index == work->controller.target) {
                    inner = work->controller.inner;
                    inner->step_190 = 1.0f;
                } else {
                    inner = work->controller.inner;
                    inner->step_190 = work->controller.fallback;
                }
            }
            if (work->controller.wrap_phase == 0) {
                inner = work->controller.inner;
                if (inner->frame >= (f32)*(u32 *)((u8 *)HOST(inner->current_E8) + 4) - 1.0f) {
                    inner->step_190 = 0.0f;
                    work->controller.timer = 0;
                }
            }
            ship_actor_draw_animated(context, callback);
        } else {
            ship_actor_draw_static(context, callback);
        }
        break;

    case 0xff:
        work = (ShipTwoCannonAttackTaskWork *)HOST(context->work_23c);
        ship_display_control_release_emitter(&work->first_28);
        ship_display_control_release_emitter(&work->second_98);
        arena_free_list0_clone(work);
        actor_script_state_free(self->context);
        if (context->resource_100 != 0) {
            texture_cache_release_list(HOST(context->resource_100), 0);
        }
        route_task_release(self);
        break;
    }
}

/* --- 0x8014BD90: ship gun turret task --- */

#define SHIP_GUN_TURRET_TASK_STREAM(context) ((Stream *)HOST(((StreamOwner *)HOST((context)->stream_owner))->stream))

#define OWNER_ANGLE(context) (((StreamOwner *)HOST((context)->stream_owner))->angle)

#define SHIP_GUN_TURRET_TASK_LEADER(context) ((Resource *)HOST((context)->leader))

#define SHIP_GUN_TURRET_TASK_ENTITY(control) ((Resource *)HOST((control)->object_28))

#define SHIP_GUN_TURRET_TASK_STREAM_VALUE(context, index) \
    (SHIP_GUN_TURRET_TASK_STREAM(context)->count > (index) ? SHIP_GUN_TURRET_TASK_STREAM(context)->values[index] : 0)

/*
 * Departure from the decomp: the decomp checks
 * `sizeof(Work) == 0x184`, which holds only with 4-byte pointers, so the unit was a
 * trap. Every view it declares with pointers was checked against the host layout of
 * the data it reads:
 * - The turret's actor (the task's 0x270-byte payload) keeps its retail layout
 *   (Decision 0009), so its animation (+0xE8), texture list (+0x100), field record
 *   (+0x1C8), leader (+0x1E8: the leader's task) and work (+0x23C) slots hold guest
 *   addresses (guest.h), as ship_two_cannon_attack_task has them; the decomp's 8-byte pointers moved
 *   every field after +0xE8. The field record keeps its retail layout too
 *   (model_data.h), so its parameter list (+0x10) is a guest address and the owner
 *   angle stays at +0x54. The animation's frame count is its +0x04 word.
 * - The leader's actor keeps its retail layout: its aux block (+0x1E4) and its +0x23C
 *   word are guest addresses, its id (+0x17A) and finished byte (+0x1EF) stay put.
 *   The aux block keeps its retail words (ship_battle_setup_sides, ship_command_packet_decode, ship_record_reset): the
 *   partner word at +0x10 is a guest address and the two channels are 0x1C-byte slots
 *   from +0x14 with no pointers ({enabled, index, ...}, read by ship_gun_latch_no_index_event at
 *   +0x04/+0x0C); the decomp's `void *active` and `void *selector` moved them to a
 *   0x20 stride. The aux block goes to ship_effect_slot_bind as the guest address it already
 *   is, as ship_two_cannon_attack_task passes it.
 * - The route owners route_owners have one host layout (route_owner.h): the 0xA00
 *   battle record the decomp read at +0x10 is owner->secondary and the transform at
 *   +0x18 is owner->matrix_b. The record has no pointers and keeps its retail layout.
 * - The two display controls are the shared retail-layout 0x70-byte blocks
 *   (display_control.h): the bound task (+0x28) and effect tasks (+0x44, +0x5C) are
 *   guest addresses and +0x30/+0x38 are the effect numbers ship_numbered_effect_spawn takes.
 * - The work block is this task's own: nothing else reads it, and its motion control
 *   keeps ship_object_start_route_playback's host view (a host pointer to the actor first). It holds host
 *   pointers, so it is allocated and cleared at its host sizeof (0x1A8) instead of 0x184.
 * - Task slot 0 is at host +0x28 (task.h) for this task, the leader's and the bound
 *   entity's, where the decomp's pointer after a 0x24 pad already lands.
 * Callees are declared with their definitions' parameters: ship_numbered_effect_spawn takes an int
 * it narrows (Decision 0013); ship_cannon_display_pose takes two arguments, so the third the decomp
 * passed (which PowerPC ignored) is dropped; ship_cannon_display_fire's third word is a value it
 * never reads, passed as ship_two_cannon_attack_task passes it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header and actor layout), Decision 0010 (private
 * payloads) and Decision 0013.
 *
 * Behaviour otherwise as the decompiled source describes it.
 */

/* Script parameter block: entries follow the header word; a missing
 * entry reads as zero. */

/* The field record (model_data.h), retail layout. */

/* The leader's actor payload, retail layout. */

/* The turret's actor payload, retail layout. */

/* ship_object_start_route_playback's host view. */

/* The 0xA00-byte ship-battle record (ship_record_init), retail layout. */

/* A slot of the leader's aux block (ship_command_packet_decode's Slot), retail layout. */

/* The leader's aux block (its actor's +0x1E4), retail layout. */

/* The work block: this task's own, at host layout (allocated at sizeof). */

/*
 * ship_gun_turret_task: the ship gun turret task.
 *
 * Game: a ship's gun turret in a ship battle: sets its aim limits and two display
 *   controllers from its script parameters, then runs the aim, fire and display phases
 *   (random event draws, eligibility window, firing and display delays).
 * In: self, the turret task; script stream words 14..29 (leader, channel, six angle
 *   limits, ids and delays, display controllers). Reads the leader ship's aux block
 *   (+0x1E4: partner at +0x10, two 0x1C-byte channels from +0x14) and the route owners
 *   route_owners.
 * Out: nothing.
 * Side effects: allocates the work block (host sizeof 0x1A8, retail 0x184), starts effect
 *   tasks (ship_numbered_effect_spawn), draws from the battle RNG, formats diagnostics through
 *   ship_diagnostic_record.
 * Confirmed: read from code and the decompiled source; ported from a trap unit (its
 *   0x184-byte size check) in PR #88; its aux-block reads are the evidence for the block's
 *   retail words used to fix ship_cannon_effect_route_setup and ship_cannon_effect_anchor_setup (the development notes,
 *   the development notes).
 */
void ship_gun_turret_task(Self *self)
{
    Work *work;
    Context *context;
    char *messages;

    context = self->context;
    messages = ((char *)&ship_actor_messages);

    switch (self->state) {
    case 0:
    case 0xfe:
        texture_cache_register_list(HOST(context->resource));
        actor_script_state_create(self);
        self->state = 1;
        break;
    case 1: {
        Work *work;
        Resource *resource;
        ShipTwoCannonAttackTaskCannon *second, *first;
        GuestPtr leader;
        s32 id;
        s32 negative;
        s32 a;
        s32 c;
        s32 b;

        resource = field_index_spawned_object(SHIP_GUN_TURRET_TASK_STREAM_VALUE(context, 14));
        context->leader = GUEST(resource);
        if (!resource) debug_print_compiled_out(messages + 0x24, context->id);
        leader = SHIP_GUN_TURRET_TASK_LEADER(context)->data->payload;
        self->state = 2;
        work = arena_allocate_counted_flagged_list0(1, sizeof(Work));
        context->work = GUEST(work);
        first = &work->first;
        second = &work->second;
        memset(work, 0, sizeof(Work));
        work->alternate = ship_resource_name_prefix_class(SHIP_GUN_TURRET_TASK_LEADER(context)->data);
        if (!work->alternate) {
            if (!SHIP_GUN_TURRET_TASK_LEADER(context)->data->object ||
                (SHIP_GUN_TURRET_TASK_LEADER(context)->data->object && fn_8025EF88(HOST(SHIP_GUN_TURRET_TASK_LEADER(context)->data->object), ship_leader_object_name)))
                debug_print_compiled_out(messages + 0x40, context->id, SHIP_GUN_TURRET_TASK_LEADER(context)->data->id);
            if (SHIP_GUN_TURRET_TASK_LEADER(context)->data->id == 0) work->side = 0;
            else work->side = 1;
        } else work->side = 1;
        work->model = (Model *)route_owners[work->side]->secondary;
        work->interpolation = interp_set_create(3);
        interp_track_setup(work->interpolation, 0, 2, 0.0f, 0, 0,
                    0.0f, 0.0f, 0.0f, 0.0f);
        work->active = 1;
        work->channel = SHIP_GUN_TURRET_TASK_STREAM_VALUE(context, 15);
        if (work->channel < 0 || work->channel > 1) {
            ship_diagnostic_record(messages + 0x60, context->id, work->channel);
            work->channel = 0;
        }
        work->angle_034 = (s32)((65536.0f / 360.0f) * (f32)(u32)SHIP_GUN_TURRET_TASK_STREAM_VALUE(context, 16));
        work->angle_038 = -(s32)((65536.0f / 360.0f) * (f32)(u32)SHIP_GUN_TURRET_TASK_STREAM_VALUE(context, 17));
        work->angle_03c = (s32)((65536.0f / 360.0f) * (f32)(u32)SHIP_GUN_TURRET_TASK_STREAM_VALUE(context, 18));
        work->angle_040 = (s32)((65536.0f / 360.0f) * (f32)(u32)SHIP_GUN_TURRET_TASK_STREAM_VALUE(context, 19));
        work->upper = (s32)((65536.0f / 360.0f) * (f32)(u32)SHIP_GUN_TURRET_TASK_STREAM_VALUE(context, 20));
        work->lower = -(s32)((65536.0f / 360.0f) * (f32)(u32)SHIP_GUN_TURRET_TASK_STREAM_VALUE(context, 21));
        work->first_id = SHIP_GUN_TURRET_TASK_STREAM_VALUE(context, 22);
        work->first_delay = SHIP_GUN_TURRET_TASK_STREAM_VALUE(context, 23);
        work->second_id = SHIP_GUN_TURRET_TASK_STREAM_VALUE(context, 24);
        work->second_delay = SHIP_GUN_TURRET_TASK_STREAM_VALUE(context, 25);
        {
            s32 angle = (s32)((65536.0f / 360.0f) * OWNER_ANGLE(context));
            s32 margin;
            angle &= 0xffff;
            if (angle >= 0x8000) angle = -(0x10000 - angle);
            work->reference = angle;
            work->expanded_upper = work->reference + work->upper + work->angle_034;
            work->expanded_lower = work->reference + work->lower + work->angle_038;
            margin = (work->expanded_upper - work->expanded_lower) / 8;
            work->expanded_upper = work->expanded_upper + margin + 0x71c;
            work->expanded_lower = work->expanded_lower - margin - 0x71c;
        }
        if (work->first_delay > 10) {
            ship_diagnostic_record(messages + 0x7c, context->id, work->first_delay);
            work->first_delay = 10;
        }
        if (work->second_delay > 10) {
            ship_diagnostic_record(messages + 0x9c, context->id, work->second_delay);
            work->second_delay = 10;
        }
        if (work->lower || work->upper) {
            work->aiming = 1;
            ship_record_set_value_48(work->model, work->channel, 0x78);
        }
        {
            a = SHIP_GUN_TURRET_TASK_STREAM_VALUE(context, 27);
            b = SHIP_GUN_TURRET_TASK_STREAM_VALUE(context, 28);
            c = SHIP_GUN_TURRET_TASK_STREAM_VALUE(context, 29);
            if (SHIP_GUN_TURRET_TASK_STREAM(context)->count > 22) {
                id = SHIP_GUN_TURRET_TASK_STREAM(context)->values[22];
            } else {
                id = 0;
            }
            negative = 0;
            if (id < -1) {
                id = -id;
                negative = 1;
                work->first_id = id;
                a = 0;
                b = 0;
                c = 0;
            }
            ship_cannon_display_init(first);
            ship_effect_slot_bind(first, context->id, work->side ^ 1, (s32)leader, work->channel,
                        id, SHIP_GUN_TURRET_TASK_STREAM_VALUE(context, 26), a, b, c, 0, negative);
        }
        {
            a = SHIP_GUN_TURRET_TASK_STREAM_VALUE(context, 27);
            b = SHIP_GUN_TURRET_TASK_STREAM_VALUE(context, 28);
            c = SHIP_GUN_TURRET_TASK_STREAM_VALUE(context, 29);
            id = SHIP_GUN_TURRET_TASK_STREAM_VALUE(context, 24);
            negative = 0;
            if (id < -1) {
                id = -id;
                negative = 1;
                work->second_id = id;
                a = 0;
                b = 0;
                c = 0;
            }
            if (id > 0) {
                ship_cannon_display_init(second);
                ship_effect_slot_bind(second, context->id, work->side ^ 1, (s32)leader, work->channel,
                            id, SHIP_GUN_TURRET_TASK_STREAM_VALUE(context, 26), a, b, c, 0, negative);
            }
        }
        memset(&work->motion, 0, sizeof(MotionControl));
        work->motion.context = context;
        work->motion.target = -1;
        work->motion.index = -1;
        work->motion.index = 0;
        ship_object_start_route_playback(&work->motion, 0, 1, 0, 10);
        {
            s32 angle = (s32)((65536.0f / 360.0f) * OWNER_ANGLE(context));
            angle &= 0xffff;
            if (angle >= 0x8000) angle = -(0x10000 - angle);
            ship_cells_mark_angular_span(&work->model->guns[work->channel], angle,
                        work->angle_034 * 90 / 100, work->angle_038 * 90 / 100,
                        -work->angle_03c * 90 / 100, work->angle_040 * 90 / 100,
                        work->upper * 90 / 100, work->lower * 90 / 100);
        }
        work->model->guns[work->channel].starts++;
        /* The initialised task updates in the same frame. */
    }
    case 2:
        {
            s32 fire_first = 0;
            ShipTwoCannonAttackTaskCannon *second;
            ShipTwoCannonAttackTaskCannon *first;
            Work *work;
            LeaderData *leader;
            s32 fire_second = 0;
            Event *base;
            Event *current;
            f32 matrix[4][4];
            s32 deltas[2];
            s32 observed[2];
            work = (Work *)HOST(context->work);
            first = &work->first;
            second = &work->second;
            leader = (LeaderData *)HOST(SHIP_GUN_TURRET_TASK_LEADER(context)->data->payload);
            if (work->model->reset) {
                work->eligible = 0;
                work->skip = 0;
                work->event_index = (context->id & 3) * 2 +
                    (s32)(2.0 * (0.99 *
                           (f64)((1.0f / 32768.0f) * (f32)game_rand())));
                if (work->first_handle) {
                    ((void (*)(void *))ship_effects_stop_all_forward)(work->first_handle);
                    work->first_handle = 0;
                }
                if (work->second_handle) {
                    ((void (*)(void *))ship_effects_stop_all_forward)(work->second_handle);
                    work->second_handle = 0;
                }
                work->pending = 0;
                work->phase = 0;
                work->captured = 0;
                work->eligible = 0;
                ship_cannon_display_reset(first);
                ship_cannon_display_reset(second);
                work->targets[0] = 0;
                work->targets[1] = 0;
            }
            base = &work->model->events[0];
            current = &work->model->events[work->event_index];
            if (!work->active) work->skip = 1;
            if (!work->skip) {
                if (leader->active &&
                    (base->channels[work->channel].aim || base->channels[work->channel].track)) {
                    s32 i;
                    observed[0] = work->model->angle_first;
                    observed[1] = work->model->angle_second;
                    if (observed[0] >= work->expanded_lower && observed[0] <= work->expanded_upper)
                        work->eligible = 1;
                    for (i = 0; i < 2; i++) {
                        if (i != 0 || !work->captured) {
                            work->captured = 1;
                            deltas[i] = observed[i] - work->reference;
                            if (deltas[i] < 0) {
                                if (deltas[i] < -0x8000) deltas[i] += 0x10000;
                            } else if (deltas[i] > 0x8000) deltas[i] -= 0x10000;
                            work->targets[i] = deltas[i] < work->upper ? deltas[i] : work->upper;
                            work->targets[i] = work->targets[i] > work->lower ? work->targets[i] : work->lower;
                        }
                    }
                }
                if (current->channels[work->channel].reset) {
                    interp_track_setup(work->interpolation, 0, 2, (f32)work->rotation[1], 0, 0,
                                0.0f, 0.0f, 0.0f, 0.0f);
                    interp_set_start(work->interpolation, 0x3c, 1.0f);
                    work->resetting = 1;
                }
                switch (work->phase) {
                default:
                    break;
                case 0:
                    if (base->channels[work->channel].trigger) {
                        work->firing = 0;
                        work->resetting = 0;
                        if (work->eligible) work->model->guns[work->channel].attempts++;
                        else work->skip = 1;
                        work->phase = 1;
                    }
                    break;
                case 1:
                    if (work->model->guns[work->channel].attempts >= 8) {
                        work->skip = work->model->guns[work->channel].alternation & 1;
                        work->model->guns[work->channel].alternation++;
                    }
                    work->phase = 2;
                    break;
                case 2:
                    break;
                }
                if (current->channels[work->channel].trigger) work->pending = 1;
                if (work->pending && work->phase == 2) {
                    s32 enabled = 0;
                    work->pending = 0;
                    if (!work->skip) {
                        if (leader->channels[work->channel].target != -1) enabled = 1;
                        ship_cannon_display_set_enabled((int *)second, enabled);
                        ship_cannon_display_set_enabled((int *)first, enabled);
                        if (work->eligible) {
                            if (work->aiming) {
                                interp_track_setup(work->interpolation, 0, 2, (f32)work->rotation[1], 0, 0,
                                            0.0f, 0.0f, (f32)work->targets[0], 0.0f);
                                interp_set_start(work->interpolation, 0x34, 1.0f);
                                work->firing = 1;
                                work->model->guns[work->channel].shots++;
                            } else {
                                work->firing = 1;
                                work->model->guns[work->channel].shots++;
                            }
                        }
                    }
                }
                if (current->channels[work->channel].display && work->firing) {
                    work->model->guns[work->channel].displays++;
                    if (work->first_id >= 0) work->first_timer = work->first_delay + 1;
                    if (work->second_id >= 0) work->second_timer = work->second_delay + 1;
                }
                if (work->first_timer > 0) {
                    work->first_timer--;
                    if (work->first_timer == 0) {
                        ship_object_start_route_playback(&work->motion, 10, 1, 0, 10);
                        if (work->first_timer == 0 && work->second_timer == 0) work->firing = 0;
                        fire_first = 1;
                        work->model->firing = 1;
                        if (work->aiming) {
                            work->model->rotation = work->rotation[1];
                        } else {
                            work->model->rotation = (s32)((65536.0f / 360.0f) * OWNER_ANGLE(context));
                            work->model->rotation &= 0xffff;
                            if (work->model->rotation >= 0x8000)
                                work->model->rotation = -(0x10000 - work->model->rotation);
                        }
                    }
                }
                if (work->second_timer > 0) {
                    work->second_timer--;
                    if (work->second_timer == 0) {
                        if (work->first_timer == 0 && work->second_timer == 0) work->firing = 0;
                        fire_second = 1;
                        work->model->firing = 1;
                        if (work->aiming) {
                            work->model->rotation = work->rotation[1];
                        } else {
                            work->model->rotation = (s32)((65536.0f / 360.0f) * OWNER_ANGLE(context));
                            work->model->rotation &= 0xffff;
                            if (work->model->rotation >= 0x8000)
                                work->model->rotation = -(0x10000 - work->model->rotation);
                        }
                    }
                }
                if (work->aiming && work->eligible) {
                    if (work->firing && current->channels[work->channel].aim) {
                        interp_set_step(work->interpolation);
                        work->rotation[1] = (s32)interp_track_value(work->interpolation, 0);
                        work->rotation[1] &= 0xffff;
                        if (work->rotation[1] >= 0x8000) work->rotation[1] = -(0x10000 - work->rotation[1]);
                    }
                    if (current->channels[work->channel].track) {
                        s32 delta = work->targets[1] - work->rotation[1];
                        s32 step;
                        if (delta >= 0) {
                            step = 200;
                            if (delta < 200) step = delta;
                        } else {
                            step = -200;
                            if (delta > -200) step = delta;
                        }
                        work->rotation[1] += step;
                        {
                            s32 angle = work->upper;
                            if (work->rotation[1] < angle) angle = work->rotation[1];
                            work->rotation[1] = angle;
                            angle = work->lower;
                            if (work->rotation[1] > angle) angle = work->rotation[1];
                            work->rotation[1] = angle;
                        }
                    }
                    if (work->resetting && current->channels[work->channel].reset_step) {
                        interp_set_step(work->interpolation);
                        work->rotation[1] = (s32)interp_track_value(work->interpolation, 0);
                        work->rotation[1] &= 0xffff;
                        if (work->rotation[1] >= 0x8000) work->rotation[1] = -(0x10000 - work->rotation[1]);
                    }
                }
            }
            ship_context_build_matrix(route_owners[work->side]->matrix_b, context, 0, work->rotation, matrix);
            if (fire_first) {
                ship_cannon_display_fire(first, matrix, (s32)(__INTPTR_TYPE__)work->model->vector,
                            ship_gun_latch_no_index_event(work->model, &leader->channels[work->channel]));
                if (work->channel == 0) {
                    ship_numbered_effect_spawn(first->resource_b_38, HOST(first->entry_b_44), (s16)work->side);
                    work->first_handle = ship_numbered_effect_spawn(first->resource_a_30, HOST(first->entry_a_5c), (s16)work->side);
                } else ship_numbered_effect_spawn(first->resource_b_38, HOST(first->entry_b_44), (s16)work->side);
            }
            if (fire_second) {
                ship_cannon_display_fire(second, matrix, (s32)(__INTPTR_TYPE__)work->model->vector,
                            ship_gun_latch_no_index_event(work->model, &leader->channels[work->channel]));
                if (work->channel == 0) {
                    ship_numbered_effect_spawn(second->resource_b_38, HOST(second->entry_b_44), (s16)work->side);
                    work->second_handle = ship_numbered_effect_spawn(second->resource_a_30, HOST(second->entry_a_5c), (s16)work->side);
                } else ship_numbered_effect_spawn(second->resource_b_38, HOST(second->entry_b_44), (s16)work->side);
            }
            /* retail also passed work->firing, which ship_cannon_display_pose never reads */
            ship_cannon_display_pose(first, matrix);
            if (work->first_id >= 0 && work->first_handle && first->object_28 && SHIP_GUN_TURRET_TASK_ENTITY(first)->data->finished) {
                SHIP_GUN_TURRET_TASK_ENTITY(first)->data->finished = 0;
                ((void (*)(void *))ship_effects_stop_all_forward)(work->first_handle);
                work->first_handle = 0;
            }
            if (work->second_id >= 0) {
                /* retail also passed work->firing | work->second_timer */
                ship_cannon_display_pose(second, matrix);
                if (work->second_handle && second->object_28 && SHIP_GUN_TURRET_TASK_ENTITY(second)->data->finished) {
                    SHIP_GUN_TURRET_TASK_ENTITY(second)->data->finished = 0;
                    ((void (*)(void *))ship_effects_stop_all_forward)(work->second_handle);
                    work->second_handle = 0;
                }
            }
            if (!script_actor_step(self->context)) {
                if (context->animation) {
                    if (work->motion.wrap) {
                        if (work->motion.index == work->motion.target) work->motion.context->phase = 1.0f;
                        else work->motion.context->phase = work->motion.fallback;
                    }
                    if (!work->motion.wrap &&
                        work->motion.context->position >=
                            (f32)((Animation *)HOST(work->motion.context->animation))->duration - 1.0f) {
                        work->motion.context->phase = 0.0f;
                        work->motion.timer = 0;
                    }
                    ship_actor_draw_animated(context, matrix);
                } else ship_actor_draw_static(context, matrix);
            }
        }
        break;
    case 0xff: {
        work = (Work *)HOST(context->work);
        interp_set_free(work->interpolation);
        ship_display_control_release_emitter(&work->second);
        ship_display_control_release_emitter(&work->first);
        arena_free_list0_clone(work);
        actor_script_state_free(self->context);
        if (context->resource) texture_cache_release_list(HOST(context->resource), 0);
        route_task_release(self);
        break;
    }
    }
}

/* --- 0x8014D1F4: ship actor task that follows its leader's work matrix --- */

#define SHIP_ACTOR_FOLLOW_LEADER_TASK_STREAM(context) ((ShipActorFollowLeaderTaskStream *)HOST(((ShipTwoCannonAttackTaskStreamOwner *)HOST((context)->stream_owner_1c8))->stream))

#define SHIP_ACTOR_FOLLOW_LEADER_TASK_LEADER(context) ((ShipActorFollowLeaderTaskResource *)HOST((context)->resource_1e8))

/*
 * ship_actor_follow_leader_task: a ship part that rides on its ship.
 *
 * Game: one fixed part of a ship in a ship battle (the Draco's bow cannon and other hull
 *   pieces; four of the Delphinus's parts in session 37): each frame it takes its leader
 *   ship's matrix and draws its model there, unless its event script holds it
 *   (script_actor_step).
 * In: self (the task; its actor at +0x24, retail layout); the actor's field record
 *   (+0x1C8: kind >= 15 names the leader by +0x3C and starts motion 0); the leader's work
 *   (ship_shp_task's), its matrix at retail +0x1D4.
 * Out: none.
 * Side effects: state 0 registers the textures and creates the script state; state 1
 *   finds the leader and allocates the 12-byte work; state 2 builds the matrix and draws;
 *   state 0xFF frees all of it.
 * Confirmed: session 37's Vigoro battle (route 530, 2026-11-17): Dolphin draws its parts
 *   at the Draco's matrix; the port read the leader's matrix 12 bytes early and drew them
 *   far off, so the Draco's bow cannon was missing (docs/game/ship-battles.md, "Parts
 *   drawn at the wrong matrix").
 *
 * Departure from the decomp: the actor (the task's 0x270-byte payload) keeps its retail layout, so its
 * texture list (+0x100), field record (+0x1C8), leader (+0x1E8: the leader's task, as
 * its guest address) and work (+0x23C) slots hold guest addresses (guest.h); so do the
 * record's parameter list (+0x10, model_data.h) and the leader actor's own work slot
 * (+0x23C). The task's slot 0 is at host +0x28 (task.h), for this task and the leader's.
 * The work object (arena_allocate_counted_flagged_list0) is not decided by the actor layout and keeps the host
 * view the decomp declares, so it holds the leader's work as a host pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 */

void ship_actor_follow_leader_task(ShipActorFollowLeaderTaskSelf *self) {
    ShipActorFollowLeaderTaskContext *context;
    ShipActorFollowLeaderTaskStream *stream;
    ShipActorFollowLeaderTaskResource *resource;
    ShipActorFollowLeaderTaskWork *work;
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
        stream = SHIP_ACTOR_FOLLOW_LEADER_TASK_STREAM(context);
        resource = field_index_spawned_object(stream->kind > 14 ? stream->value_03c : 0);
        context->resource_1e8 = GUEST(resource);
        if (resource == 0) {
            debug_print_compiled_out(ship_missing_resource_message, context->id_17a);
        }

        self->state_19 = 2;
        work = arena_allocate_counted_flagged_list0(1, 12);
        context->work_23c = GUEST(work);
        memset(work, 0, 12);
        work->object_004 = HOST(SHIP_ACTOR_FOLLOW_LEADER_TASK_LEADER(context)->data->object_23c);

        if (SHIP_ACTOR_FOLLOW_LEADER_TASK_STREAM(context)->kind >= 15) {
            work->active = 1;
            actor_switch_motion(0, context, 1.0f);
        }
        /* fall through */
    case 2:
        work = (ShipActorFollowLeaderTaskWork *)HOST(context->work_23c);
        /* skies: the leader's matrix is retail +0x1D4 of the ship task's work, which sits
         * SHIP_WORK_SHIFT later on the host (ship_work.h); read at +0x1D4 it came 12 bytes
         * early and the part was drawn far off (the Draco's bow cannon, route 530) */
        ship_context_build_matrix((u8 *)work->object_004 + 0x1d4 + SHIP_WORK_SHIFT,
                    context, 0, 0, callback);
        if (script_actor_step(self->context_24) != 0) {
            return;
        }
        ship_actor_draw_static(context, callback);
        return;

    case 0xff:
        arena_free_list0_clone(HOST(context->work_23c));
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

/* --- 0x8014D398: ship actor task that follows its leader's work matrix and plays its route animation --- */

#define SHIP_ACTOR_FOLLOW_LEADER_ANIMATED_TASK_STREAM(context) ((ShipActorFollowLeaderAnimatedTaskStream *)HOST(((ShipTwoCannonAttackTaskStreamOwner *)HOST((context)->stream_owner_1c8))->stream))

#define SHIP_ACTOR_FOLLOW_LEADER_ANIMATED_TASK_LEADER(context) ((ShipActorFollowLeaderTaskResource *)HOST((context)->resource_1e8))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the actor (the task's 0x270-byte payload) keeps its retail layout, so its
 * texture list (+0x100), field record (+0x1C8), leader (+0x1E8: the leader's task, as
 * its guest address) and work (+0x23C) slots hold guest addresses (guest.h); so do the
 * record's parameter list (+0x10, model_data.h) and the leader actor's own work slot
 * (+0x23C). The task's slot 0 is at host +0x28 (task.h), for this task and the leader's.
 * The work object (arena_allocate_counted_flagged_list0) is not decided by the actor layout and keeps the host
 * view the decomp declares, so it holds the leader's work as a host pointer. The
 * route controller inside it keeps ship_object_start_route_playback's host view (a host pointer to this
 * actor), and the actor's animation slot (+0xE8) is read through HOST().
 * The leader's work is the ship task's (ship_shp_task), whose fields from retail +0x2C on
 * sit 0xC later on the host (ship_work.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 */

void ship_actor_follow_leader_animated_task(ShipActorFollowLeaderAnimatedTaskSelf *self) {
    ShipActorFollowLeaderAnimatedTaskContext *context;
    ShipActorFollowLeaderAnimatedTaskStream *stream;
    ShipActorFollowLeaderTaskResource *resource;
    ShipActorFollowLeaderAnimatedTaskWork *work;
    ShipActorFollowLeaderAnimatedTaskInner *inner;
    u8 callback[0x40];

    context = self->context;
    switch (self->state) {
    case 0:
    case 0xfe:
        texture_cache_register_list(HOST(context->resource_100));
        actor_script_state_create(self);
        self->state = 1;
        break;

    case 1:
        stream = SHIP_ACTOR_FOLLOW_LEADER_ANIMATED_TASK_STREAM(context);
        resource = field_index_spawned_object(stream->kind > 14 ? stream->value_03c : 0);
        context->resource_1e8 = GUEST(resource);
        if (resource == 0) {
            debug_print_compiled_out(ship_missing_resource_message, context->id_17a);
        }

        self->state = 2;
        work = arena_allocate_counted_flagged_list0(1, 0x24);
        context->work_23c = GUEST(work);
        memset(work, 0, 0x24);
        work->object = HOST(SHIP_ACTOR_FOLLOW_LEADER_ANIMATED_TASK_LEADER(context)->data->object_23c);
        if (work->object == 0 ||
            (work->object != 0 &&
             fn_8025EF88((char *)work->object, ship_leader_object_name) != 0)) {
            debug_print_compiled_out(ship_leader_mismatch_message, context->id_17a,
                        SHIP_ACTOR_FOLLOW_LEADER_ANIMATED_TASK_LEADER(context)->data->id);
        }
        stream = SHIP_ACTOR_FOLLOW_LEADER_ANIMATED_TASK_STREAM(context);
        if (stream->kind >= 15) {
            work->active = 1;
            memset(&work->controller, 0, 0x1c);
            work->controller.inner = (ShipActorFollowLeaderAnimatedTaskInner *)context;
            work->controller.target = -1;
            work->controller.index = -1;
            work->controller.index = 0;
            ship_object_start_route_playback(&work->controller, 0, 1, 1, 10);
        }
        /* fall through */
    case 2:
        work = (ShipActorFollowLeaderAnimatedTaskWork *)HOST(context->work_23c);
        ship_context_build_matrix(work->object->field_1d4, context, 0, 0, callback);
        if (script_actor_step(self->context) != 0) {
            break;
        }
        if (context->field_e8 != 0) {
            s32 wrap = work->controller.wrap_phase;
            if (wrap != 0) {
                if (work->controller.index == work->controller.target) {
                    inner = work->controller.inner;
                    inner->field_190 = 1.0f;
                } else {
                    inner = work->controller.inner;
                    inner->field_190 = work->controller.fallback;
                }
            }
            if (work->controller.wrap_phase == 0) {
                inner = work->controller.inner;
                if (inner->field_18c >=
                    (f32)*(u32 *)((u8 *)HOST(inner->field_e8) + 4) -
                        1.0f) {
                    inner->field_190 = 0.0f;
                    work->controller.timer = 0;
                }
            }
            ship_actor_draw_animated(context, callback);
        } else {
            ship_actor_draw_static(context, callback);
        }
        break;

    case 0xff:
        arena_free_list0_clone(HOST(context->work_23c));
        actor_script_state_free(self->context);
        if (context->resource_100 != 0) {
            texture_cache_release_list(HOST(context->resource_100), 0);
        }
        route_task_release(self);
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8014D658: ship actor task that follows its leader's work matrix and swings its model with the leader's turn --- */

#define OWNER(context) ((ShipActorFollowLeaderSwingTaskStreamOwner *)HOST((context)->stream_owner_1c8))

#define SHIP_ACTOR_FOLLOW_LEADER_SWING_TASK_STREAM(context) ((ShipActorFollowLeaderSwingTaskStream *)HOST(OWNER(context)->stream))

#define SHIP_ACTOR_FOLLOW_LEADER_SWING_TASK_LEADER(context) ((ShipActorFollowLeaderTaskResource *)HOST((context)->resource_1e8))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * ship_actor_follow_leader_swing_task: a ship part that rides on its ship and scrolls its
 * texture with the ship's motion.
 *
 * Game: a ship part whose texture coordinates move with the ship's turn and sway (kind >= 20
 *   in its field record), drawn each frame at the leader ship's matrix unless its event
 *   script holds it.
 * In: self (the task); the actor's field record (+0x1C8: the leader at +0x3C, five
 *   texture-pair indices from +0x40, rates at +0x50 and +0x54); the leader's work, its
 *   matrix at retail +0x1D4 and its turn values at +0x6C to +0x74.
 * Out: none.
 * Side effects: as ship_actor_follow_leader_task, with a 0x3C-byte work and
 *   texcoord_translate_tree on the model each frame while active.
 * Confirmed: session 37's Vigoro battle (route 530, 2026-11-17): Dolphin draws its four
 *   parts 0x2331 to 0x2336 at the Draco's (1332, -600, 3008); the port read the leader's
 *   matrix 12 bytes early and drew them at the origin.
 *
 * Departure from the decomp: the actor (the task's 0x270-byte payload) keeps its retail layout, so its
 * texture list (+0x100), field record (+0x1C8), leader (+0x1E8: the leader's task, as
 * its guest address) and work (+0x23C) slots hold guest addresses (guest.h); so do the
 * record's parameter list (+0x10, model_data.h) and the leader actor's own work slot
 * (+0x23C). The task's slot 0 is at host +0x28 (task.h), for this task and the leader's.
 * The work object (arena_allocate_counted_flagged_list0) is not decided by the actor layout and keeps the host
 * view the decomp declares, so it holds the leader's work as a host pointer. The
 * actor's model slot (+0xE4) is read through HOST() for texcoord_clear_tree_flags/texcoord_translate_tree.
 * The leader's work is the ship task's (ship_shp_task), whose fields from retail +0x2C on
 * sit 0xC later on the host (ship_work.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 */

void ship_actor_follow_leader_swing_task(ShipActorFollowLeaderSwingTaskSelf *self) {
    ShipActorFollowLeaderSwingTaskContext *context;
    ShipActorFollowLeaderTaskResource *resource;
    ShipActorFollowLeaderSwingTaskWork *work;
    u8 callback[0x40];
    s32 i;
    s32 count;
    u8 *name;
    s32 delta_y;
    s32 delta_z;
    s32 delta_x;

    context = self->context_24;
    switch (self->state_19) {
    case 0:
    case 0xfe:
        texture_cache_register_list(HOST(context->resource_100));
        actor_script_state_create(self);
        self->state_19 = 1;
        return;

    case 1:
        resource = field_index_spawned_object(SHIP_ACTOR_FOLLOW_LEADER_SWING_TASK_STREAM(context)->kind > 14
                                   ? SHIP_ACTOR_FOLLOW_LEADER_SWING_TASK_STREAM(context)->value_03c
                                   : 0);
        context->resource_1e8 = GUEST(resource);
        if (resource == 0) {
            debug_print_compiled_out(ship_missing_resource_message, context->id_17a);
        }

        self->state_19 = 2;
        work = arena_allocate_counted_flagged_list0(1, 0x3c);
        context->work_23c = GUEST(work);
        memset(work, 0, 0x3c);
        work->object_004 = HOST(SHIP_ACTOR_FOLLOW_LEADER_SWING_TASK_LEADER(context)->data->object_23c);
        if (work->object_004 == 0 ||
            (work->object_004 != 0 && fn_8025EF88(work->object_004, ship_leader_object_name) != 0)) {
            debug_print_compiled_out(ship_leader_mismatch_message, context->id_17a, SHIP_ACTOR_FOLLOW_LEADER_SWING_TASK_LEADER(context)->data->id);
        }

        if (SHIP_ACTOR_FOLLOW_LEADER_SWING_TASK_STREAM(context)->kind >= 20) {
            work->active = 1;
            name = work->name_008;
            i = 0;

            count = 5;
            while (count-- != 0) {
                u32 value = SHIP_ACTOR_FOLLOW_LEADER_SWING_TASK_STREAM(context)->kind > i + 15
                                ? *(u32 *)((u8 *)SHIP_ACTOR_FOLLOW_LEADER_SWING_TASK_STREAM(context)->params_040 + i * 4)
                                : 0;
                const u8 *pair = &ship_swing_name_pairs[value * 2];

                i++;
                *name++ = *pair++;
                *name++ = *pair;
            }

            work->value_024 = ((ShipActorFollowLeaderSwingTaskObject *)work->object_004)->field_070;
            work->value_028 = ((ShipActorFollowLeaderSwingTaskObject *)work->object_004)->field_074;
            work->value_014 = 0;
            work->value_018 = 0;
            work->value_01c = 0;
            work->value_020 = 0;
            texcoord_clear_tree_flags(HOST(context->object_e4));
            work->value_02c = (s32)(182.04445f * OWNER(context)->field_050);
            work->value_030 = (s32)(182.04445f * OWNER(context)->field_054);
        }
        /* fall through */
    case 2:
        work = (ShipActorFollowLeaderSwingTaskWork *)HOST(context->work_23c);
        if (work->active != 0) {
            work->value_014 = (s32)(((ShipActorFollowLeaderSwingTaskObject *)work->object_004)->field_06c *
                (256.0f * angle_sine_16bit(work->value_030)) + work->value_014);
            delta_y = (work->value_014 >> 9) - (work->value_01c >> 9);
            delta_z = (((ShipActorFollowLeaderSwingTaskObject *)work->object_004)->field_070 >> 4) -
                       (work->value_024 >> 4);
            delta_x = (((ShipActorFollowLeaderSwingTaskObject *)work->object_004)->field_074 >> 4) -
                       (work->value_028 >> 4);
            if (delta_y != 0) {
                work->value_01c += delta_y * 512;
            }
            if (delta_x != 0) {
                work->value_028 += delta_x * 16;
            }
            if (delta_z != 0) {
                work->value_024 += delta_z * 16;
            }
            delta_z += delta_y;
            texcoord_translate_tree(HOST(context->object_e4), (s16)delta_z, (s16)-delta_x, 2);
        }
        /* skies: the leader's matrix is retail +0x1D4 of the ship task's work, which sits
         * SHIP_WORK_SHIFT later on the host (ship_work.h); read at +0x1D4 it came 12 bytes
         * early and the part was drawn far off (the Draco's bow cannon, route 530) */
        ship_context_build_matrix((u8 *)work->object_004 + 0x1d4 + SHIP_WORK_SHIFT,
                    context, 0, 0, callback);
        if (script_actor_step(self->context_24) != 0) {
            return;
        }
        ship_actor_draw_static(context, callback);
        return;

    case 0xff:
        arena_free_list0_clone(HOST(context->work_23c));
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
#pragma STDC FP_CONTRACT OFF

/* --- 0x8014D9FC: ship actor task that follows a slot of its leader's work and plays its route animation --- */

#define SHIP_ACTOR_FOLLOW_SLOT_ANIMATED_TASK_STREAM(context) ((ShipActorFollowLeaderAnimatedTaskStream *)HOST(((ShipTwoCannonAttackTaskStreamOwner *)HOST((context)->stream_owner_1c8))->stream))

#define SHIP_ACTOR_FOLLOW_SLOT_ANIMATED_TASK_LEADER(context) ((ShipActorFollowLeaderTaskResource *)HOST((context)->resource_1e8))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the actor (the task's 0x270-byte payload) keeps its retail layout, so its
 * texture list (+0x100), field record (+0x1C8), leader (+0x1E8: the leader's task, as
 * its guest address) and work (+0x23C) slots hold guest addresses (guest.h); so do the
 * record's parameter list (+0x10, model_data.h) and the leader actor's own work slot
 * (+0x23C). The task's slot 0 is at host +0x28 (task.h), for this task and the leader's.
 * The work object (arena_allocate_counted_flagged_list0) is not decided by the actor layout and keeps the host
 * view the decomp declares, so it holds the leader's work as a host pointer. The
 * route controller inside it keeps ship_object_start_route_playback's host view (a host pointer to this
 * actor), and the actor's animation slot (+0xE8) is read through HOST().
 * The leader's work is the ship task's (ship_shp_task), whose fields from retail +0x2C on
 * sit 0xC later on the host (ship_work.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 */

void ship_actor_follow_slot_animated_task(ShipActorFollowLeaderAnimatedTaskSelf *self) {
    ShipActorFollowLeaderAnimatedTaskContext *context;
    ShipActorFollowLeaderAnimatedTaskStream *stream;
    ShipActorFollowLeaderTaskResource *resource;
    ShipActorFollowSlotAnimatedTaskWork *work;
    ShipActorFollowLeaderAnimatedTaskObject *object;
    ShipActorMessages *messages;
    u32 stream_value;
    ShipActorFollowLeaderAnimatedTaskInner *inner;
    s32 rotation[3];
    u8 callback[0x40];

    context = self->context;
    messages = &ship_actor_messages;
    switch (self->state) {
    case 0:
    case 0xfe:
        texture_cache_register_list(HOST(context->resource_100));
        actor_script_state_create(self);
        self->state = 1;
        break;

    case 1:
        stream = SHIP_ACTOR_FOLLOW_SLOT_ANIMATED_TASK_STREAM(context);
        resource = field_index_spawned_object(stream->kind > 14 ? stream->value_03c : 0);
        context->resource_1e8 = GUEST(resource);
        if (resource == 0) {
            debug_print_compiled_out((char *)messages + 0x24, context->id_17a);
        }

        self->state = 2;
        work = arena_allocate_counted_flagged_list0(1, 0x2c);
        context->work_23c = GUEST(work);
        memset(work, 0, 0x2c);
        work->object = HOST(SHIP_ACTOR_FOLLOW_SLOT_ANIMATED_TASK_LEADER(context)->data->object_23c);
        if (work->object == 0 ||
            (work->object != 0 &&
             fn_8025EF88((char *)work->object, ship_leader_object_name) != 0)) {
            debug_print_compiled_out((char *)messages + 0x40, context->id_17a,
                        SHIP_ACTOR_FOLLOW_SLOT_ANIMATED_TASK_LEADER(context)->data->id);
        }
        context->field_e8 = 0;
        stream = SHIP_ACTOR_FOLLOW_SLOT_ANIMATED_TASK_STREAM(context);
        if (stream->kind >= 18) {
            work->active = 1;
            stream = SHIP_ACTOR_FOLLOW_SLOT_ANIMATED_TASK_STREAM(context);
            work->index = stream->kind > 15 ? stream->value_040 : 0;
            stream = SHIP_ACTOR_FOLLOW_SLOT_ANIMATED_TASK_STREAM(context);
            stream_value = stream->kind > 17 ? stream->value_048 : 0;
            work->scale = (f32)stream_value / 10.0f;
            stream = SHIP_ACTOR_FOLLOW_SLOT_ANIMATED_TASK_STREAM(context);
            stream_value = stream->kind > 16 ? stream->value_044 : 0;
            if (stream_value != 0) {
                work->scale = -work->scale;
            }
            memset(&work->controller, 0, 0x1c);
            work->controller.inner = (ShipActorFollowLeaderAnimatedTaskInner *)context;
            work->controller.target = -1;
            work->controller.index = -1;
            work->controller.index = 0;
            ship_object_start_route_playback(&work->controller, 0, 1, 1, 10);
        }
        /* fall through */
    case 2:
        rotation[0] = messages->x_18;
        rotation[1] = messages->y_1C;
        rotation[2] = messages->z_20;
        work = (ShipActorFollowSlotAnimatedTaskWork *)HOST(context->work_23c);
        if (work->active != 0) {
            rotation[work->index] =
                (s32)(work->scale *
                      (f32)(work->object->field_098[work->index] -
                            work->object->field_104[work->index]));
        }
        ship_context_build_matrix(work->object->field_1d4, context, 0, rotation, callback);
        if (script_actor_step(self->context) != 0) {
            break;
        }
        if (context->field_e8 != 0) {
            f64 delta;
            f32 value;
            s32 wrap;

            object = work->object;
            wrap = work->controller.wrap_phase;
            delta = object->field_02c;
            delta -= 2.0;
            value = delta * 0.25 + 1.0;
            if (wrap != 0) {
                if (work->controller.index == work->controller.target) {
                    inner = work->controller.inner;
                    inner->field_190 = value;
                } else {
                    inner = work->controller.inner;
                    inner->field_190 = work->controller.fallback;
                }
            }
            if (work->controller.wrap_phase == 0) {
                inner = work->controller.inner;
                if (inner->field_18c >=
                    (f32)*(u32 *)((u8 *)HOST(inner->field_e8) + 4) -
                        1.0f) {
                    inner->field_190 = 0.0f;
                    work->controller.timer = 0;
                }
            }
            ship_actor_draw_animated(context, callback);
        } else {
            ship_actor_draw_static(context, callback);
        }
        break;

    case 0xff:
        arena_free_list0_clone(HOST(context->work_23c));
        actor_script_state_free(self->context);
        if (context->resource_100 != 0) {
            texture_cache_release_list(HOST(context->resource_100), 0);
        }
        route_task_release(self);
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8014DDF4: ship actor task that follows a slot of its leader's work with a rotation --- */

#define SHIP_ACTOR_FOLLOW_SLOT_ROTATED_TASK_STREAM(context) ((ShipActorFollowLeaderAnimatedTaskStream *)HOST(((ShipTwoCannonAttackTaskStreamOwner *)HOST((context)->stream_owner_1c8))->stream))

#define SHIP_ACTOR_FOLLOW_SLOT_ROTATED_TASK_LEADER(context) ((ShipActorFollowLeaderTaskResource *)HOST((context)->resource_1e8))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the actor (the task's 0x270-byte payload) keeps its retail layout, so its
 * texture list (+0x100), field record (+0x1C8), leader (+0x1E8: the leader's task, as
 * its guest address) and work (+0x23C) slots hold guest addresses (guest.h); so do the
 * record's parameter list (+0x10, model_data.h) and the leader actor's own work slot
 * (+0x23C). The task's slot 0 is at host +0x28 (task.h), for this task and the leader's.
 * The work object (arena_allocate_counted_flagged_list0) is not decided by the actor layout and keeps the host
 * view the decomp declares, so it holds the leader's work as a host pointer; that view
 * is 0x28 host bytes (its rotation reaches host +0x24), so the work is allocated and
 * cleared at sizeof instead of retail's 0x1C, which the host stores overran.
 * The leader's work is the ship task's (ship_shp_task), whose fields from retail +0x2C on
 * sit 0xC later on the host (ship_work.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 */

void ship_actor_follow_slot_rotated_task(ShipActorFollowSlotRotatedTaskSelf *self) {
    ShipActorFollowLeaderTaskContext *context;
    ShipActorFollowLeaderAnimatedTaskStream *stream;
    ShipActorFollowLeaderTaskResource *resource;
    ShipActorFollowSlotRotatedTaskWork *work;
    u32 stream_value;
    u8 callback[0x40];

    context = self->context;
    switch (self->state) {
    case 0:
    case 0xfe:
        texture_cache_register_list(HOST(context->resource_100));
        actor_script_state_create(self);
        self->state = 1;
        break;
    case 1:
        stream = SHIP_ACTOR_FOLLOW_SLOT_ROTATED_TASK_STREAM(context);
        resource = field_index_spawned_object(stream->kind > 14 ? stream->value_03c : 0);
        context->resource_1e8 = GUEST(resource);
        if (resource == 0) {
            debug_print_compiled_out(ship_missing_resource_message, context->id_17a);
        }
        self->state = 2;
        work = arena_allocate_counted_flagged_list0(1, sizeof(ShipActorFollowSlotRotatedTaskWork));
        context->work_23c = GUEST(work);
        memset(work, 0, sizeof(ShipActorFollowSlotRotatedTaskWork));
        work->object = HOST(SHIP_ACTOR_FOLLOW_SLOT_ROTATED_TASK_LEADER(context)->data->object_23c);
        if (work->object == 0 ||
            (work->object != 0 &&
             fn_8025EF88((char *)work->object, ship_leader_object_name) != 0)) {
            debug_print_compiled_out(ship_leader_mismatch_message, context->id_17a,
                        SHIP_ACTOR_FOLLOW_SLOT_ROTATED_TASK_LEADER(context)->data->id);
        }
        stream = SHIP_ACTOR_FOLLOW_SLOT_ROTATED_TASK_STREAM(context);
        if (stream->kind >= 18) {
            work->active = 1;
            stream = SHIP_ACTOR_FOLLOW_SLOT_ROTATED_TASK_STREAM(context);
            work->index = stream->kind > 15 ? stream->value_040 : 0;
            stream = SHIP_ACTOR_FOLLOW_SLOT_ROTATED_TASK_STREAM(context);
            stream_value = stream->kind > 17 ? stream->value_048 : 0;
            work->scale = 65536.0f * (((f32)stream_value / 30.0f) / 360.0f);
            stream = SHIP_ACTOR_FOLLOW_SLOT_ROTATED_TASK_STREAM(context);
            stream_value = stream->kind > 16 ? stream->value_044 : 0;
            if (stream_value != 0) {
                work->scale = -work->scale;
            }
        }
        /* fall through */
    case 2:
        work = (ShipActorFollowSlotRotatedTaskWork *)HOST(context->work_23c);
        if (work->active != 0) {
            if (work->scale >= 0.0f) {
                work->rotation[2] += 0x3000;
            } else {
                work->rotation[2] -= 0x3000;
            }
        }
        ship_context_build_matrix(work->object->field_1d4, context, 0, work->rotation, callback);
        if (script_actor_step(self->context) == 0) {
            ship_actor_draw_static(context, callback);
        }
        break;
    case 0xff:
        arena_free_list0_clone(HOST(context->work_23c));
        actor_script_state_free(self->context);
        if (context->resource_100 != 0) {
            texture_cache_release_list(HOST(context->resource_100), 0);
        }
        route_task_release(self);
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8014E0B0: ship route callback --- */

/*
 * Departure from the decomp: the actor (the 0x270-byte payload) keeps its
 * retail layout, so its script state slot (+0x1D8) holds a guest address (guest.h),
 * and the script state keeps its retail layout too, so the actor at its +0x08 is one
 * (config/object_layouts.json, "script state"). The decomp read both as 8-byte
 * pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (actor layout).
 *
 * Copies the 0x24-byte transform at +0x38 from the script state's actor into this one.
 */

/*
 * ship_route_callback: the ship task's route callback.
 *
 * Game: keeps a ship on its scripted route in a ship battle by copying the route actor's
 *   transform into the ship each time the route calls back (inferred from the copy).
 * In: object, the ship task's actor; its script state (+0x1D8) holds the route actor at
 *   +0x08, both guest addresses.
 * Out: nothing.
 * Side effects: copies the 0x24-byte transform at +0x38 from the script state's actor.
 * Confirmed: read from code; fixed with the first ship battle's replay (PR #91;
 *   the development notes "Into the battle").
 */
void ship_route_callback(void *object) {
    unsigned char *bytes = object;
    unsigned char *owner = HOST(*(GuestPtr *)(bytes + 0x1D8));
    unsigned char *source = HOST(*(GuestPtr *)(owner + 8));
    words_copy_block(bytes + 0x38, source + 0x38, 0x24);
}

/* --- 0x8014E0E4: ship task (shp) --- */

#define PARAM(params, n) ((params)->count > (n) ? (params)->values[n] : 0)

#define WRAP_ANGLE(angle)                       \
    (angle) = (u16)(angle);                     \
    if ((angle) >= 0x8000) {                    \
        (angle) = -(0x10000 - (angle));         \
    }

/*
 * Departure from the decomp (its audited nonmatching source, port/nonmatching): the port source as the transforms leave
 * it, with two fixes. The work block keeps the host view the decomp declares (the
 * owner and the route controller hold host pointers), which is 0xC20 host bytes, so it
 * is allocated and cleared at sizeof instead of retail's 0xC14, which the host's last
 * twelve bytes (the delta) overran; the readers of the block take the same layout
 * (ship_work.h). The aux block (actor +0x1E4, 0x88 bytes) keeps its retail words, so
 * its +0x84 ready word is read as the 4-byte word it is, where the decomp's `void *`
 * read four bytes past the block.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 */

/* Script parameter block: count, then optional parameter words. */

/* Optional script parameter n: present when the count exceeds n. */

/* Folds a 16-bit binary angle into the signed range -0x8000..0x7FFF. */

static inline s32 wrap_angle(s32 angle) {
    angle &= 0xFFFF;
    if (angle >= 0x8000) {
        angle = -(0x10000 - angle);
    }
    return angle;
}

/*
 * ship_shp_task: the ship task ("shp"): a ship that follows its route in a ship battle.
 *
 * Game: each ship of a ship battle (Little Jack is the id 0 actor, the Blackbeard 9000):
 *   follows its route, banking and pitching toward the next point, and reads its place
 *   from the lane table each frame (ship_lane_table_sample through ship_lane_sample_with_facing).
 * In: self, the ship task (actor payload, work block at actor +0x23C, aux block +0x1E4).
 * Out: nothing.
 * Side effects: allocates the work block at host sizeof (0xC20, retail 0xC14; ship_work.h),
 *   installs the route callbacks ship_route_callback and ship_route_reset_callback, moves the actor.
 * Confirmed: Blackbeard replays (PR #91, PR #93): an lldb breakpoint here on the id 0 actor
 *   set the watchpoints that found Little Jack's lane bug (the development notes
 *   "Little Jack at twice its place", docs/game/ship-battles.md).
 */
void ship_shp_task(ShipShpTaskSelf *self) {
    Actor *actor;
    ShipShpTaskWork *work;
    Params *params;
    s32 route;
    s32 next;
    s32 timer;
    f32 distance;
    f32 travelled;
    s32 yaw;
    s32 difference;
    s32 from;
    s32 to;
    f32 heading;
    Vec3f vector;
    Vec3f offset;
    Actor transform;

    actor = self->context;
    switch (self->state) {
    case 0:
    case 0xfe:
        route = ship_entry_index_by_id(actor->id);
        texture_cache_register_list(((void *)HOST(actor->resource_100)));
        actor->resource_1e4 = GUEST(arena_allocate_counted_flagged_list0(1, 0x88));
        actor_script_state_create(self);
        script_handler_install(actor, 1, ship_route_callback);
        if (player_ship_spawned == 0 && actor->id == 0) {
            player_actor = actor;
            self->state = 1;
            player_ship_spawned = 1;
        } else {
            actor->transform.position.x -= 100.0f;
            self->state = 2;
        }
        work = arena_allocate_counted_flagged_list0(1, sizeof(ShipShpTaskWork));
        memset(work, 0, sizeof(ShipShpTaskWork));
        actor->work = GUEST(work);
        render_matrix_set_identity(work->matrix_1d4);
        work->owner = actor;
        ship_route_owner_register(route, actor, &work->ship, ship_route_reset_callback);
        ship_owner_bind_matrices(route, work->matrix_194, work->matrix_1d4);
        fn_8025F120(work->name, ship_leader_object_name);
        work->route = route;
        if (((Params *)HOST(((ParamsOwner *)HOST(actor->params_owner))->params))->count >= 23) {
            work->active = 1;
            params = ((Params *)HOST(((ParamsOwner *)HOST(actor->params_owner))->params));
            work->bank = PARAM(params, 19);
            params = ((Params *)HOST(((ParamsOwner *)HOST(actor->params_owner))->params));
            if (PARAM(params, 18) != 0) {
                work->bank = -work->bank;
            }
            params = ((Params *)HOST(((ParamsOwner *)HOST(actor->params_owner))->params));
            work->interp_speed = PARAM(params, 20);
            params = ((Params *)HOST(((ParamsOwner *)HOST(actor->params_owner))->params));
            work->interp_damping = PARAM(params, 21) / 100.0f;
            params = ((Params *)HOST(((ParamsOwner *)HOST(actor->params_owner))->params));
            work->radius = PARAM(params, 22);
        } else {
            work->radius = 15.0f;
        }
        memset(&work->controller, 0, 0x1c);
        work->controller.inner = actor;
        work->controller.target = -1;
        work->controller.index = -1;
        work->controller.index = 0;
        ship_object_start_route_playback(&work->controller, 0, 1, 1, 10);
        break;

    case 1:
        self->state = 2;
        /* fall through */
    case 2:
        work = ((struct ShipShpTaskWork *)HOST(actor->work));
        if (script_actor_step(self->context) == 1) {
            render_matrix_set_identity(work->matrix_1d4);
            ship_context_apply_position_rotation(work->matrix_1d4, actor);
        } else {
            if (((Resource1E4 *)HOST(actor->resource_1e4))->ready == 0) {
                break;
            }
            if (work->started == 0 && work->active != 0) {
                ship_lane_sample_with_facing(&actor->transform, work->route, 0.0f);
                spring_value_disable_copy(&work->roll);
                spring_value_set_numbers((float *)&work->roll,
                            (f32)actor->transform.rotation[2], 0.0f,
                            0.0f, (f32)actor->transform.rotation[2],
                            work->interp_speed, work->interp_damping);
                spring_value_enable((int *)&work->roll);
                spring_value_disable_copy(&work->yaw);
                spring_value_set_numbers((float *)&work->yaw,
                            (f32)actor->transform.rotation[1], 0.0f,
                            0.0f, (f32)actor->transform.rotation[1],
                            2.5f, 0.93f);
                spring_value_enable((int *)&work->yaw);
                spring_value_disable_copy(&work->pitch);
                spring_value_set_numbers((float *)&work->pitch,
                            (f32)actor->transform.rotation[0], 0.0f,
                            0.0f, (f32)actor->transform.rotation[0],
                            work->interp_speed, work->interp_damping);
                spring_value_enable((int *)&work->pitch);
            }
            if (actor->animation != 0) {
                f64 delta = work->distance;
                delta -= 2.0;
                ship_object_step_route_playback(&work->controller, delta * 0.25 + 1.0);
                ship_actor_draw_animated(actor, work->matrix_194);
            } else {
                ship_actor_draw_static(actor, work->matrix_194);
            }
            next = -1;
            timer = 0;
            ship_record_build_transform(&work->ship, work->matrix_194);
            ship_record_update_from_input(&work->ship);
            if (work->ship.kind_changed != 0) {
                switch (work->ship.kind) {
                case 0:
                    next = -1;
                    actor->animation = 0;
                    timer = 5;
                    break;
                case 1:
                    next = 0;
                    timer = 5;
                    break;
                case 9:
                case 10:
                    break;
                }
            }
            if (work->ship.turning != 0) {
                s32 angle = work->ship.turn_angle;

                if (angle >= -0x2aaa && angle <= 0x2aaa) {
                    next = 10;
                }
                if (angle > 0x2aaa) {
                    next = 12;
                }
                if (angle < -0x2aaa) {
                    next = 14;
                }
                timer = 15;
            }
            if (work->ship.hit != 0) {
                next = 20;
                timer = 20;
            }
            if (next != -1) {
                ship_object_start_route_playback(&work->controller, next, 1, 0, timer);
            }
            ship_lane_table_sample(&actor->transform, work->route, 0.0f);
            ship_lane_table_sample(&work->point_d4, work->route, 1.0f);
            ship_lane_table_sample(&work->point_f8, work->route, 0.0f);
            ship_lane_table_sample(&work->point_11c, work->route, -1.0f);
            ship_lane_table_sample(&work->target_ahead, work->route, work->radius);
            ship_lane_table_sample(&work->target_behind, work->route, work->radius - 1.0);
            WRAP_ANGLE(actor->transform.rotation[0]);
            WRAP_ANGLE(actor->transform.rotation[1]);
            WRAP_ANGLE(actor->transform.rotation[2]);

            work->delta.x = work->point_f8.position.x - work->point_11c.position.x;
            work->delta.y = work->point_f8.position.y - work->point_11c.position.y;
            work->delta.z = work->point_f8.position.z - work->point_11c.position.z;
            distance = vector_length(&work->delta);
            work->speed = 29.0f * work->speed / 30.0f +
                          (distance - work->distance) / 30.0f;
            work->distance = distance;

            vector.x = work->point_f8.position.x - work->point_11c.position.x;
            vector.y = 0.0f;
            vector.z = work->point_f8.position.z - work->point_11c.position.z;
            work->horizontal = vector_length(&vector);
            work->height = work->point_f8.position.y - work->point_11c.position.y;

            vector.x = work->target_ahead.position.x - work->target_behind.position.x;
            vector.y = work->target_ahead.position.y - work->target_behind.position.y;
            vector.z = work->target_ahead.position.z - work->target_behind.position.z;
            travelled = vector_length(&vector);
            if (work->started != 0) {
                work->target_speed = 29.0f * work->target_speed / 30.0f +
                                     (travelled - work->target_distance) / 30.0f;
            } else {
                work->target_speed = 0.0f;
            }
            work->target_distance = travelled;

            if (work->active != 0) {
                yaw = wrap_angle(actor->transform.rotation[1]);
                WRAP_ANGLE(work->point_11c.rotation[1]);
                difference = wrap_angle(yaw - work->point_11c.rotation[1]);
                heading = fn_802629B0(30.0f * (distance * angle_sine_16bit(difference * 30)), 5.0);
                spring_value_set_target((float *)&work->roll, work->bank / 90.0f * (f32)(s32)(10430.381f * heading));
                actor->transform.rotation[2] += wrap_angle((s32)spring_value_step(&work->roll));
                spring_value_set_target((float *)&work->yaw, (f32)wrap_angle(work->target_ahead.rotation[1]));
                actor->transform.rotation[1] = wrap_angle((s32)spring_value_step(&work->yaw));
                to = work->point_f8.rotation[0];
                from = work->target_ahead.rotation[0];
                WRAP_ANGLE(from);
                WRAP_ANGLE(to);
                spring_value_set_target((float *)&work->pitch, ((f32)from - (f32)to) / 2.0f + (f32)to);
                actor->transform.rotation[0] = wrap_angle((s32)spring_value_step(&work->pitch));
            }
            render_matrix_set_identity(work->matrix_1d4);
            ship_context_apply_position_rotation(work->matrix_1d4, actor);
            if (actor->animation != 0) {
                ship_actor_sample_animation_into(actor, &transform);
                ship_context_apply_position_rotation(work->matrix_1d4, &transform);
            }
            render_matrix_set_identity(work->matrix_194);
            ship_context_apply_position_rotation(work->matrix_194, actor);
        }
        offset.x = actor->transform.position.x - work->previous.x;
        offset.y = 0.0f;
        offset.z = actor->transform.position.z - work->previous.z;
        work->travelled = vector_length(&offset);
        offset.x = work->previous.x - camera_view.x;
        offset.y = work->previous.y - camera_view.y;
        offset.z = work->previous.z - camera_view.z;
        direction_to_masked_rotation(work->rotation, &offset);
        work->previous.x = actor->transform.position.x;
        work->previous.y = actor->transform.position.y;
        work->previous.z = actor->transform.position.z;
        work->rotation[2] -= actor->transform.rotation[2];
        work->rotation[2] = wrap_angle(work->rotation[2]);
        work->relative[2] = work->rotation[2];
        work->rotation[0] -= actor->transform.rotation[0];
        work->rotation[0] = wrap_angle(work->rotation[0]);
        work->relative[1] = work->rotation[0];
        work->rotation[1] -= actor->transform.rotation[1];
        work->rotation[1] = wrap_angle(work->rotation[1]);
        work->relative[0] = work->rotation[1];
        work->started = 1;
        if (work->counter != 0) {
            work->counter--;
        }
        break;

    case 0xff:
        work = ((struct ShipShpTaskWork *)HOST(actor->work));
        spring_value_disable(&work->roll);
        spring_value_disable(&work->yaw);
        spring_value_disable(&work->pitch);
        arena_free_list0_clone(work);
        actor->work = 0;
        arena_free_list0_clone(((Resource1E4 *)HOST(actor->resource_1e4)));
        if (actor->id == 0) {
            camera_task_request_shutdown();
            player_ship_spawned = 0;
        }
        actor_script_state_free(self->context);
        if (actor->resource_100 != 0) {
            texture_cache_release_list(((void *)HOST(actor->resource_100)), 0);
        }
        route_task_release(self);
        break;
    }
}

/* --- 0x8014ED2C: ship route reset callback --- */

/*
 * Departure from the decomp: the actor (the 0x270-byte payload)
 * keeps its retail layout, so its work slot (+0x23C) holds a guest address (guest.h),
 * where the decomp read it as an 8-byte pointer. The work block is the ship task's,
 * whose fields from retail +0x2C on sit 0xC later on the host (ship_work.h): the
 * cleared word (retail +0x7C, the started flag) and the ship block (+0x214).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (actor layout).
 *
 * Clears the work block's started flag and resets its ship block (ship_record_reset).
 */

/*
 * ship_route_reset_callback: the ship task's route reset callback.
 *
 * Game: restarts a ship's route state in a ship battle (registered by ship_shp_task through
 *   ship_route_owner_register).
 * In: object, the ship's actor; its work slot (+0x23C) holds a guest address.
 * Out: nothing.
 * Side effects: clears the work block's started flag (retail +0x7C) and resets its ship
 *   block (+0x214, ship_record_reset).
 * Confirmed: read from code; fixed with the first ship battle's replay (PR #91;
 *   the development notes "Into the battle").
 */
void ship_route_reset_callback(void *object) {
    unsigned char *state = HOST(*(GuestPtr *)((unsigned char *)object + 0x23C));
    *(unsigned int *)(state + 0x7C + SHIP_WORK_SHIFT) = 0;
    ship_record_reset(state + 0x214 + SHIP_WORK_SHIFT);
}

/* --- 0x8014ED5C: step a battle object's route playback --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its animation slot
 * (+0xE8) holds a guest address (guest.h), read through HOST(), as ship_object_start_route_playback and
 * actor_switch_motion read it. The decomp's 8-byte pointer there moved the phase, rate and
 * state words from +0x18C/+0x190/+0x198 to +0x190/+0x194/+0x19C on the host. The
 * battle object keeps the host view ship_object_start_route_playback declares.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Takes the given rate while the playback is at its target entry, or the fallback
 * otherwise. At the end of the current entry clears the timer, wraps the phase to the
 * animation's key span (or stops, rate 0, without wrapping) and restarts at the
 * playback's index (ship_object_start_route_playback) when it has one.
 */

void ship_object_step_route_playback(ShipObjectStepRoutePlaybackStruct *playback, f32 value) {
    if (playback->index == playback->target) {
        playback->inner->value = value;
    } else {
        playback->inner->value = playback->fallback;
    }

    /* end of the current entry reached */
    if (playback->inner->state == 1) {
        playback->timer = 0;
        if (playback->wrap_phase != 0) {
            ShipObjectStepRoutePlaybackInner *inner = playback->inner;
            s32 phase = (s32)(100.0f * inner->phase);
            s32 span = (((ShipObjectStepRoutePlaybackCount *)HOST(inner->count))->count - 1) * 100;
            /* span is 0 when the entry has one key */
            phase = phase % span;
            inner->phase = (f32)phase / 100.0f;
        } else {
            playback->inner->value = 0.0f;
        }

        if (playback->index >= 0) {
            ship_object_start_route_playback(playback, playback->index, 1, 1, 10);
        }
    }
}

/* --- 0x8014EE4C: start a battle object's route playback and cache the next route entry --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail
 * layout, so its animation (+0xE8), next entry (+0xEC) and field record (+0x1C8) slots
 * hold guest addresses (guest.h); the record (model_data.h) keeps its +0x1C chunk list
 * retail-shaped ({count, guest addresses}), so the next entry is copied as its guest
 * address. The battle object keeps the host view the decomp declares.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

/*
 * Starts route playback at a target entry unless a higher-priority
 * (timer) playback is still running; caches the following list item.
 */
void ship_object_start_route_playback(ShipObjectStartRoutePlaybackSelf *self, s32 target, s32 value, s32 wrap_phase, s32 timer) {
    ShipObjectStartRoutePlaybackInner *inner;
    ShipObjectStartRoutePlaybackList *list;
    GuestPtr *items;
    GuestPtr item;
    u32 next;
    f32 phase;
    f32 zero;

    zero = 0.0f;
    phase = self->inner->phase;
    /* phase here is the rate at +0x190: still playing */
    if (phase != zero && timer < self->timer) {
        return;
    }

    self->target = target;
    self->wrap_phase = wrap_phase;
    self->timer = timer;
    self->fallback = (f32)value;

    actor_switch_motion(target, self->inner, 1.0f);

    if (self->inner->count == 0) {
        self->target = -1;
    }

    inner = self->inner;
    list = (ShipObjectStartRoutePlaybackList *)HOST(((ShipObjectStartRoutePlaybackListOwner *)HOST(inner->list_owner))->list);
    inner->next_item = 0;

    next = target + 1;
    if (next < list->count) {
        list = (ShipObjectStartRoutePlaybackList *)((char *)list + 4);
        items = (GuestPtr *)list;
        item = items[next];
        if (item != 0) {
            self->inner->next_item = item;
        }
    }
}

/* --- 0x8014EF34: update a ship-battle record from its input for a frame --- */

/*
 * Departure from the decomp: the record is the 0xA00-byte block ship_record_init initialises at retail
 * layout, so its task (+0x00) and aux block (+0x08) are guest addresses. The decomp
 * read the aux block as an 8-byte pointer at +0x08 (with ship_record_init's old host view,
 * the actor instead of the aux block), and put the side at +0x0E behind a u32 task
 * word, which ship_impact_spell_spawn_effect, ship_numbered_effect_spawn and ship_smode_effect_spawn pass on to positional_emitter_start as the
 * owner task: it is passed as the host pointer here, with the callees declared as
 * their definitions are. The 0xA8-byte row view's +0x44 word is the s32 flag set
 * ship_record_reset stores (ship_side_status_bits), not a pointer: as `void *` it made host rows 0xB0
 * bytes. The input (the aux block) is scalar words; its rows are 0x1C bytes from
 * +0x14. ship_smode_enabled_effect_number and ship_smode_effect_number return the effect number as an int (their
 * overrides), and ship_aim_relative_angles writes the two s32 yaw words at +0x9D4/+0x9D8.
 * Port rule: preserve retail ABI and data assumptions; decision 0008; decision 0010 (battle records).
 *
 * Shifts the eight-frame row history, latches the input's kind and index and their
 * changes, starts the smode and impact-spell effects and voices on a change, derives
 * each of the four rows' fire/hold/aim flags from its mode (counting the hold timer
 * of cannon rows 0 and 1), runs the record's sound and effect timers, spawns the
 * pending effects, re-aims on a fire and flushes the marks (ship_record_classify_slots).
 */

/* Per-row view of the ship's 0xA00-byte battle record (rows 0/1 are the
 * main/sub cannons): the four 0xA8-byte row records are addressed from the
 * record base, so the fields keep their record offsets. */

void ship_record_update_from_input(void *arg)
{
    ShipRecordUpdateFromInputInput *input;
    s32 any_changed;
    ShipRecordUpdateFromInputShip *ship;
    s32 k;
    ShipRecordUpdateFromInputSlot *slot;
    ShipRecordUpdateFromInputInput *cursor;
    ShipRecordUpdateFromInputEntry *previous;
    s32 i;
    ShipRecordUpdateFromInputEntry *entry;
    s32 result_a;
    s32 result_b;
    s32 chosen;
    s32 changed;
    s16 previous_kind;
    s16 previous_index;
    s32 handle;
    s32 values[4];
    s32 second;
    s32 third;
    s32 mark;

    ship = arg;
    result_a = 0;
    result_b = 0;
    chosen = 0;
    any_changed = 0;
    entry = ship->frames_2DC[0].entries;
    input = HOST(ship->input_08);
    for (k = 7; k >= 1; k--) {
        memcpy(&ship->frames_2DC[k], &ship->frames_2DC[k - 1], sizeof(ShipRecordUpdateFromInputFrame));
    }

    previous_kind = ship->kind_10;
    previous_index = ship->index_12;
    ship->kind_10 = input->kind_00;
    ship->index_12 = input->index_04;
    if (ship->flag_30 != 0 && ship->timer_2E == 0) {
        ship->field_2C = 1;
        ship->timer_2E = 12;
    }
    ship->flag_30 = 0;
    ship->kind_changed_14 = 0;
    ship->index_changed_16 = 0;
    if (ship->kind_10 != previous_kind) {
        ship->kind_changed_14 = 1;
    }
    if (ship->index_12 != previous_index) {
        ship->index_changed_16 = 1;
    }

    if (ship->kind_changed_14 != 0 && (input->kind_00 == 4 || input->kind_00 == 5 || input->kind_00 == 6) &&
        input->index_04 >= 7 && input->index_04 <= 0x1A) {
        ship->marks_9C0[0].flag_00 = 1;
        handle = ship_smode_enabled_effect_number(input->index_04);
        if (handle != 0) {
            ship->handle_9AC = handle;
            ship->timer_9A8 = 1;
        }
        ship_smode_read_bytes(input->index_04, values, &second, &third);
        if (second >= 0) {
            ship->value_9BC = second + 3000000;
            ship->timer_9B8 = 9;
        }
        if (values[0] >= 0) {
            ship->handle_9B4 = values[0];
            ship->timer_9B0 = 9;
        }
    }
    if ((ship->kind_changed_14 != 0 || ship->index_changed_16 != 0) && input->kind_00 == 1 &&
        (input->index_04 == 3 || input->index_04 == 2)) {
        ship->marks_9C0[0].flag_00 = 1;
    }
    if (ship->kind_changed_14 != 0) {
        result_a = ship_smode_effect_number(input->kind_00, input->value_08);
    }

    memset(entry, 0, sizeof(ShipRecordUpdateFromInputFrame));
    slot = (ShipRecordUpdateFromInputSlot *)ship;
    /* The row cursor walks the input in whole-row steps and reads the row
     * through the header's first row slot. */
    cursor = input;
    previous = entry;
    for (i = 0; i < 4; i++) {
        entry->mode_00 = cursor->rows_14[0].mode_00;
        changed = 0;
        if (entry->mode_00 != previous[4].mode_00) {
            changed = 1;
        }
        switch (entry->mode_00) {
        case 1:
            entry->field_04 = 1;
            if (i == 0 || i == 1) {
                switch (slot->mode_42) {
                case 1:
                    if (slot->state_3A == 0 && slot->flags_44 == 0) {
                        if (i == 0) {
                            ship_diagnostic_format(ship_no_main_cannon_message, ship->side_0E);
                        }
                        if (i == 1) {
                            ship_diagnostic_format(ship_no_sub_cannon_message, ship->side_0E);
                        }
                    }
                    slot->mode_42 = 2;
                    break;
                case 2:
                    slot->mode_42 = 0;
                    break;
                }
            }
            if (changed) {
                any_changed = 1;
                entry->field_08 = 1;
                slot->mode_42 = 1;
                if (cursor->rows_14[0].slot_04 != -1) {
                    ship->handle_9AC = ship_impact_spell_effect_number(cursor->rows_14[0].slot_04);
                    ship->timer_9A8 = 1;
                    ship->handle_9B4 = ship_impact_spell_pcm_number(cursor->rows_14[0].slot_04);
                    ship->timer_9B0 = 9;
                    mark = 1;
                } else {
                    mark = i + 2;
                }
                ship->marks_9C0[mark].flag_00 = 1;
                ship->marks_9C0[mark].value_01 = cursor->rows_14[0].byte_10;
            }
            break;
        case 2:
            if (previous[4].field_18 == 0) {
                entry->field_10 = 1;
                if (changed) {
                    entry->field_14 = 1;
                }
                if (slot->count_48 != 0) {
                    if (slot->timer_4A != 0) {
                        slot->timer_4A--;
                        if (slot->timer_4A == 0) {
                            entry->field_18 = 1;
                            entry->field_1C = 1;
                        }
                    }
                    if (entry->field_14 != 0) {
                        slot->timer_4A = slot->count_48;
                    }
                }
            } else {
                entry->field_18 = 1;
            }
            break;
        case 3:
            entry->field_20 = 1;
            if (changed) {
                entry->field_24 = 1;
            }
            break;
        case 4:
        case 5:
        case 6:
        case 7:
            entry->byte_30 = entry->mode_00 - 3;
            if (entry->field_20 == 0) {
                entry->field_04 = 1;
                if (changed) {
                    entry->field_08 = 1;
                    any_changed = 1;
                    slot->mode_42 = 1;
                }
            }
            break;
        case 8:
        case 9:
        case 10:
        case 11:
            entry->byte_30 = entry->mode_00 - 7;
            entry->field_10 = 1;
            if (changed) {
                entry->field_14 = 1;
            }
            break;
        }
        slot++;
        cursor = (ShipRecordUpdateFromInputInput *)((u8 *)cursor + sizeof(ShipRecordUpdateFromInputRow));
        previous++;
        entry++;
    }

    if (ship->timer_9B0 != 0) {
        ship->timer_9B0--;
        if (ship->timer_9B0 == 0) {
            ship_pcm_stream_prepare(ship->handle_9B4);
            ship->handle_9B4 = -1;
        }
    }
    if (ship->timer_9B8 != 0) {
        ship->timer_9B8--;
        if (ship->timer_9B8 == 0) {
            ship_sound_bank_select(3, ship->value_9BC);
            ship->value_9BC = 0;
        }
    }
    if (ship->timer_9A8 != 0) {
        ship->timer_9A8--;
        if (ship->timer_9A8 == 0) {
            ship_model_loader_start(ship->handle_9AC);
            ship->handle_9AC = 0;
        }
    }
    if (ship->flag_24 != 0 && ship->handle_28 != -1) {
        result_b = ship_impact_spell_effect_number(ship->handle_28);
        ship_impact_spell_spawn_effect(ship->handle_28, HOST(ship->owner_00), ship->side_0E);
    }
    if (ship->handle_1C != 0) {
        ship_numbered_effect_spawn(ship->handle_1C, HOST(ship->owner_00), ship->side_0E);
    }
    if (result_b != 0) {
        chosen = result_b;
    }
    if (result_a != 0) {
        chosen = result_a;
    }
    if (chosen != 0) {
        ship_attachment_attach_resource(&ship->pad_95C, chosen);
    }
    if (ship->kind_changed_14 != 0) {
        ship_smode_effect_spawn(input->kind_00, HOST(ship->owner_00), (void *)(__INTPTR_TYPE__)ship->side_0E);
    }
    if (any_changed) {
        ship_aim_relative_angles(ship->side_0E, ship->side_0E ^ 1, &ship->yaw_9D4, &ship->yaw_9D8, 68.0f);
    }
    ship_record_classify_slots(ship->marks_9C0);
}

/* --- 0x8014F4E8: reset a record's per-frame fields and count down +0x2E --- */

/* Clears per-frame fields and counts down the +0x2E halfword. */
/*
 * ship_record_reset_frame_fields: reset a record's per-frame fields and count down +0x2E.
 *
 * Game: clears the halfwords +0x20, +0x24, +0x2C and the words +0x18, +0x1C, and decrements the
 *   s16 at +0x2E when non-zero.
 * In: the record.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_record_reset_frame_fields(ShipRecordResetFrameFieldsUnk *secondary) {
    secondary->value_20 = 0;
    secondary->value_18 = 0;
    secondary->value_1C = 0;
    secondary->value_24 = 0;
    secondary->value_2C = 0;

    if (secondary->value_2E != 0) {
        secondary->value_2E--;
    }
}

/* --- 0x8014F518: classify the active controller slots and publish the selected one --- */

/*
 * ship_record_classify_slots: classify the active controller slots and publish the selected one.
 *
 * Game: runs the side's angle helper, scans seven slot bytes, assigns the four-way angle bucket
 *   and runs the follow-up helpers.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_record_classify_slots(ShipRecordClassifySlotsSelf *self) {
    s32 i;
    s32 first;
    s32 count;
    s8 *slot;
    s32 angle;

    first = -1;
    count = 0;
    ship_aim_relative_angles(self->side, self->side ^ 1, &self->out0, &self->out1, 12.0f);

    if (self->flag == 0) {
        return;
    }
    if (self->pending != 0) {
        return;
    }

    self->pending = 1;
    slot = self->slots;
    for (i = 0; i < 7; i++) {
        if (*slot != 0) {
            if (first < 0) {
                first = i;
            }
            count++;
        }
        slot += 2;
    }

    if (count == 0) {
        self->selected = 6;
        return;
    }

    angle = self->angle;
    if (angle >= 0x1555) {
        if (angle <= 0x6AAA) {
            self->direction = 0;
        } else {
            self->direction = 3;
        }
    } else {
        if (angle <= -0x1555) {
            if (angle <= -0x6AAA) {
                self->direction = 3;
            } else {
                self->direction = 1;
            }
        } else {
            self->direction = 2;
        }
    }

    ship_records_clear_pending_flags();
    self->result = ship_pick_slot_facing_farthest(self->side ^ 1, self->value18);
    ship_owner_mark_output_pending(self->side ^ 1, self->result);
    ship_hit_cells_set_selector(self->side ^ 1, self->result);

    if (count == 1) {
        self->selected = first;
    } else {
        self->selected = 7;
    }
}

/* --- 0x8014F714: mark a record pending unless its +0x28 flag is set --- */

/* Marks the block pending (+0x29) unless its +0x28 flag is set. */
/*
 * ship_record_mark_pending: mark a record pending unless its +0x28 flag is set.
 *
 * Game: sets byte +0x29 to 1 when the byte +0x28 is 0.
 * In: the record.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_record_mark_pending(struct ShipRecordMarkPendingStruct *self) {
    if (self->flag != 0) {
        return;
    }

    self->pending = 1;
}

/* --- 0x8014F72C: zero a 0x30-byte block and tag it with an index --- */

/* Zeroes a 0x30-byte block and stores its index at +0x10. */
/*
 * ship_block_clear_and_tag: zero a 0x30-byte block and tag it with an index.
 *
 * Game: clears the block and stores the value as a u16 at +0x10.
 * In: block, value.
 * Out: none.
 * Side effects: writes the block.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_block_clear_and_tag(ShipBlockClearAndTagSelf *self, int value) {
    ((void * (*)(void *, int, skies_size_t))memset)(self, 0, 0x30);
    self->value = value;
}

/* --- 0x8014F770: find the change boundaries in a 129-sample strip --- */

/*
 * Scans 129 byte samples for value changes and records up to four
 * boundaries (two non-zero runs) and a mode (1 = one run, 2 = two).
 */
/*
 * ship_cells_find_change_boundaries: find the change boundaries in a 129-sample strip.
 *
 * Game: walks the samples at +0x14 and records where the value changes in the mode and the four
 *   boundary halfwords (+0x96 to +0x9E).
 * In: the record.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_cells_find_change_boundaries(ShipCellsFindChangeBoundariesSelf *self) {
    int i;
    int transitions;
    s8 current;
    s8 previous;
    s8 *sample;

    self->mode = 0;
    self->first = 0;
    self->second = 0;
    self->third = 0;
    self->fourth = 0;

    transitions = 0;
    /* so sample 0 always counts as a change unless it is -1 */
    previous = -1;
    sample = self->samples;

    for (i = 0; i < 0x81; i++) {
        current = *sample;

        if (previous != current) {
            switch (transitions) {
                case 0:
                    if (current != 0) {
                        self->first = i;
                        transitions++;
                    }
                    break;
                case 1:
                    self->second = i;
                    self->mode = 1;
                    transitions++;
                    break;
                case 2:
                    self->third = i;
                    transitions++;
                    break;
                case 3:
                    self->fourth = i;
                    self->mode = 2;
                    transitions++;
                    break;
            }
        }

        previous = current;
        sample++;
    }
}

/* --- 0x8014F834: marks the cells covered by an angular span and widens the tracked range --- */

/* Marks the cells covered by an angular span and widens the tracked range. */
void ship_cells_mark_angular_span(ShipCellsMarkAngularSpanBar *bar, int angle_wide, s32 upper_base, s32 lower_base,
                 s32 low, s32 high, s32 upper_offset, s32 lower_offset)
{ u16 angle = (u16)angle_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 delta = angle;
    s32 left;
    s32 right;
    s32 i;
    s32 floor;
    s32 ceiling;
    s32 upper;
    s32 lower;
    s32 maximum;

    if (delta >= 0x8000) {
        delta = -(0x10000 - delta);
    }
    upper = (delta + upper_base + upper_offset + 0x7F) / 512;
    lower = (delta + lower_base + lower_offset - 0x7F) / 512;
    left = upper < 0x3F ? upper : 0x3F;
    right = -0x3F;
    if (lower > -0x3F) {
        right = lower;
    }
    left += 0x40;
    right += 0x40;
    for (i = right; i <= left; i++) {
        bar->cells_14[i] = 1;
    }

    floor = -0x3FFF;
    if (low > -0x3FFF) {
        floor = low;
    }
    ceiling = high < 0x3FFF ? high : 0x3FFF;
    maximum = bar->maximum_A4;
    if (maximum > ceiling) {
        ceiling = maximum;
    }
    bar->maximum_A4 = ceiling;
    if (bar->minimum_A0 < floor) {
        floor = bar->minimum_A0;
    }
    bar->minimum_A0 = floor;
}

/* --- 0x8014F970: releases what a ship-battle record still holds on a mode change --- */

/* Releases what a ship-battle record still holds on a mode change: the timed
 * attachment in sub-state +0x95C, the current PCM stream and the multi-SE handle. */
void ship_record_release_on_mode_change(void* object) {
    ship_attachment_release((unsigned char*)object + 0x95C);
    ship_pcm_stream_release_current();
    ship_multi_se_stop();
}

/* --- 0x8014F99C: build a ship-battle record's transform from its owner's field record --- */

/*
 * Departure from the decomp: the owner (a 0x270-byte actor payload) keeps its
 * retail layout, so its field record slot (+0x1C8) holds a guest address (guest.h),
 * read through HOST(); the record (model_data.h) keeps its retail position at +0x44.
 * The route owners route_owners have one host layout (route_owner.h): the decomp's
 * view read the route owner's actor after a 0xAC-byte pad, which the host aligned to
 * +0xB0. It is the mode 0 record's context (retail +0xAC), which the host keeps at
 * owner->mode0.context (host +0xC8); the override reads that instead.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout); Decision 0010 (private payloads).
 */

void ship_record_build_transform(ShipRecordBuildTransformObject *object, float matrix[4][4])
{
    ShipRecordBuildTransformResource *resource =
        (ShipRecordBuildTransformResource *)route_owners[object->slot_index]->mode0.context;

    if (resource != 0) {
        ShipRecordBuildTransformVector *vector = (ShipRecordBuildTransformVector *)HOST(resource->vector);

        render_matrix_translate(matrix, vector->x, vector->y, vector->z);
    }

    ship_timed_attachment_update(object->transform_state, matrix);
}

/* --- 0x8014FA10: reset a ship-battle record --- */

/*
 * Departure from the decomp: the record is
 * the 0xA00-byte block ship_record_init initialises at retail layout, so its aux block
 * (+0x08) is a guest address; the decomp read an 8-byte pointer there (with
 * ship_record_init's old host view, the actor rather than the aux block). The aux block (a
 * ship actor's +0x1E4 allocation) keeps its retail words, so its partner task (+0x10,
 * stored by ship_battle_setup_sides) is a guest address, and so is the partner actor's own aux
 * slot (+0x1E4: the actor is a 0x270-byte payload at retail layout); the decomp read
 * both as 8-byte pointers, the second at host +0x1E8. The partner task's slot 0 is at
 * host +0x28 (task.h), where the decomp's pointer after a 0x24 pad already lands.
 * Port rule: preserve retail ABI and data assumptions; decision 0008; decision 0009 (task header and actor layout); decision 0010 (battle records).
 *
 * Clears the record's per-frame words, the four aim rows (angle words reset to
 * ship_round_counter) and the eight-frame row history, stores each cannon row's fire flags
 * (ship_side_status_bits) at +0x44 of rows 0 and 1, resets the sound/effect timers and handles,
 * clears the four row counters of the partner's aux block and raises +0x9F0.
 */

void ship_record_reset(ShipRecordResetSelf *self) {
    ShipRecordResetSelf *record;
    s32 i;

    self->value_20 = 0;
    record = self;
    self->value_18 = 0;
    self->value_1C = 0;
    self->value_22 = 0;
    self->value_3E = 0;
    self->value_3C = 0;
    self->value_3A = 0;
    self->value_38 = ship_round_counter;
    self->value_E6 = 0;
    self->value_E4 = 0;
    self->value_E2 = 0;
    self->value_E0 = ship_round_counter;
    self->value_18E = 0;
    self->value_18C = 0;
    self->value_18A = 0;
    self->value_188 = ship_round_counter;
    self->value_236 = 0;
    self->value_234 = 0;
    self->value_232 = 0;
    self->value_230 = ship_round_counter;
    self->value_194 = 0;
    self->value_23C = 0;

    for (i = 0; i < 2; i++) {
        record->value_44 = ship_side_status_bits(self, i);
        record = (ShipRecordResetSelf *)((char *)record + 0xA8);
    }

    memset((char *)self + 0x2DC, 0, 0x680);
    self->value_9A8 = 0;
    self->value_9AC = 0;
    self->value_9B0 = 0;
    self->value_9B4 = -1;
    self->value_9B8 = 0;
    self->value_9BC = 0;
    self->value_2D8 = 0;
    self->value_26 = 0;
    self->value_28 = -1;

    if (self != 0 && self->resource_08 != 0 &&
        ((ShipRecordResetResource *)HOST(self->resource_08))->container_10 != 0) {
        ShipRecordResetLeaf *leaf = HOST(((ShipRecordResetContainer *)HOST(
            ((ShipRecordResetResource *)HOST(self->resource_08))->container_10))->owner_24->leaf_1E4);

        leaf->value_28 = 0;
        leaf->value_44 = 0;
        leaf->value_60 = 0;
        leaf->value_7C = 0;
    }

    self->value_9F0 = 1;
}

/* --- 0x8014FB58: combine a side's two status sources into two bits --- */

/*
 * ship_side_status_bits: combine a side's two status sources into two bits.
 *
 * Game: picks the side by the shared selector (toggled for a non-zero object index) and merges the
 *   packed flags and presence bytes for the mode.
 * In: as the decompiled source.
 * Out: the two bits.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_side_status_bits(ShipSideStatusBitsSelf *self, s32 mode) {
    s16 index;
    s32 result = 0;
    const u8 *first;
    s8 *second;
    s32 side;

    index = self->index;
    first = ship_channel_flags + (ship_rule_turn << 4) + (index << 3)
        + (ship_round_phase << 1);
    second = ship_lane_table + index * 0x211A4
        + ship_round_phase * 0x8468 + 0x8454;
    side = ship_view_side;
    if (index != 0) {
        side ^= 1;
    }

    if (side == 0) {
        if (mode == 0 && (first[0] & 2) != 0) result |= 1;
        if (mode == 1 && (first[0] & 1) != 0) result |= 2;
    } else {
        if (mode == 0 && (first[1] & 2) != 0) result |= 1;
        if (mode == 1 && (first[1] & 1) != 0) result |= 2;
    }
    if (side == 0) {
        if (mode == 0 && second[0] != 0) result |= 1;
        if (mode == 1 && second[1] != 0) result |= 2;
    } else {
        if (mode == 0 && second[2] != 0) result |= 1;
        if (mode == 1 && second[3] != 0) result |= 2;
    }
    return result;
}

/* --- 0x8014FC9C: latch once on a kind-6 event without an index --- */

/* One-shot latch: for a kind-6 record with index -1, sets self->active (+0x2D8)
 * and returns 1 the first time; otherwise returns 0. */
/*
 * ship_gun_latch_no_index_event: latch once on a kind-6 event without an index.
 *
 * Game: when the record kind is 6, its index -1 and the latch (+0x2D8) clear, sets the latch.
 * In: self, record.
 * Out: 1 when it latched.
 * Side effects: writes the latch.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
int ship_gun_latch_no_index_event(ShipGunLatchNoIndexEventSelf *self, ShipGunLatchNoIndexEventRecord *record) {
    if (record->kind == 6 && record->index == -1 && self->active == 0) {
        self->active = 1;
        return 1;
    }

    return 0;
}

/* --- 0x8014FCD8: store a value at a record's +0x48 and clear +0x4A --- */

/*
 * ship_record_set_value_48: store a value at a record's +0x48 and clear +0x4A.
 *
 * Game: as titled.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_record_set_value_48(char *records, int index, int value_wide) { u16 value = (u16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    records += index * 0xA8;
    *(u16 *)(records + 0x48) = value;
    *(u16 *)(records + 0x4A) = 0;
}

/* --- 0x8014FCF0: initialise a ship-battle record --- */

/*
 * Departure from the decomp: the
 * actor (a 0x270-byte payload, slot 0 of the task field_index_spawned_object returns) keeps its retail
 * layout, so its aux allocation slot (+0x1E4) holds a guest address (guest.h). The
 * battle record keeps its retail layout too: ship_record_build_transform and ship_side_status_bits read the
 * owner index at +0x0E, ship_record_reset_frame_fields clears the s32 at +0x18, ship_record_update_from_input, ship_record_reset
 * and ship_selector_raise_hit_cues read the aux block at +0x08 and ship_record_set_value_48 writes 0xA8-byte rows,
 * all at retail offsets, while the decomp's three 8-byte pointers put the class and
 * owner index at host +0x18/+0x1A (under ship_record_reset_frame_fields's clear) and the +0x9A4 word at
 * +0x9B0. The task (+0x00), the actor (+0x04) and the aux block (+0x08, the actor's
 * slot copied as it is) are guest addresses here. The task's slot 0 is at host +0x28,
 * as the host header (task.h) has it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 */

/* Initialises a 0xA00-byte ship-battle record for resource id `id`: resolved
 * resource/data, name-prefix class (+0x0C), owner index (+0x0E) and the two
 * 0x24-byte attachment sub-states at +0x95C/+0x980. */
void ship_record_init(ShipRecordInitSelf *self, u32 id, int value) {
    SkiesTask *resource;
    ShipRecordInitData *data;
    int i;

    resource = field_index_spawned_object(id);
    data = ((ShipRecordInitData *)TASK_SLOT0(resource));
    memset(self, 0, 0xA00);
    self->resource = GUEST(resource);
    self->data = GUEST(data);
    self->field_08 = data->field_1e4;
    /* name-prefix class (0 or 1) */
    self->field_0c = ((u16 (*)(ShipRecordInitData *))ship_resource_name_prefix_class)(data);
    /* owner index; ship_record_build_transform uses it to index route_owners */
    self->field_0e = value;

    /* `resource` is reused as a byte cursor over the two sub-states */
    resource = (SkiesTask *)self;
    for (i = 0; i < 2; i++) {
        ship_attachment_init((ShipRecordInitSub *)((char *)resource + 0x95C));
        resource = (SkiesTask *)((char *)resource + 0x24);
    }

    self->field_9a4 = 0;
}

/* --- 0x8014FD9C: frees the seven blocks allocated by ship_camera_blocks_allocate/ship_level_lookup_table_build (segment end) --- */

/* Frees the seven blocks allocated by ship_camera_blocks_allocate/ship_level_lookup_table_build (segment end).
 * The globals are not cleared afterwards. */
void ship_camera_blocks_free(void) {
    void *last;

    arena_free_list0_clone(ship_camera_block);
    arena_free_list0_clone(ship_camera_manager);
    arena_free_list0_clone(ship_camera_selection);

    /* retail loads ship_camera_table_entries before the ship_camera_step_codes call */
    last = ship_camera_table_entries;
    arena_free_list0_clone(ship_camera_step_codes);
    arena_free_list0_clone(last);
    arena_free_list0_clone(ship_auto_camera_table);
    arena_free_list0_clone(ship_camera_slots);
}

/* --- 0x8014FDFC: camera blocks allocation --- */

/*
 * Departure from the decomp: the camera
 * manager ship_camera_manager is a host record private to this unit, ship_blend_three_angles and
 * ship_camera_push_pose_history: a pool pointer at +0x10, the 128 host pointers to the basic-camera
 * bodies from +0x18 and the retail 0x4C-byte pose tail at host +0x418, 0x468 bytes. It
 * is allocated and cleared at sizeof instead of retail's 0x260, which the slot stores
 * and ship_blend_three_angles's pose writes overran. The auto-camera table ship_auto_camera_table holds the
 * pool as a host pointer at +0x00, so it is cleared at its host size (0x1A18) as well;
 * ship_camera_state_register indexes its records at their retail word offsets from +0x04.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0010 (private payloads).
 *
 * Allocates and zero-fills the camera-system blocks: the 0x80-entry basic-camera pool
 * (0x214-byte entries, ship_camera_slots), the auto-camera table (ship_auto_camera_table), a
 * 0x19000-byte buffer (ship_camera_table_entries, after ship_level_lookup_table_build), the 0x6C-byte block
 * ship_camera_selection, the camera manager ship_camera_manager (slot 0 is ship_camera_pose_history, slot i the
 * body at +0x1C8 of pool entry i) and the 0x1616-byte block ship_camera_block.
 */

static inline void ship_camera_blocks_allocate_body(void)
{
    ShipCameraBlocksAllocatePoolEntry *pool;
    ShipCameraBlocksAllocateTable *table;
    void *buffer;
    ShipCameraBlocksAllocateState *state;
    s32 i;

    pool = arena_allocate_tracked(0x10A00);
    memset(pool, 0, 0x10A00);
    (*(ShipCameraBlocksAllocatePoolEntry * *)&ship_camera_slots) = pool;
    table = arena_allocate_tracked(sizeof(ShipCameraBlocksAllocateTable));
    memset(table, 0, sizeof(ShipCameraBlocksAllocateTable));
    table->pool_00 = pool;
    (*(ShipCameraBlocksAllocateTable * *)&ship_auto_camera_table) = table;
    buffer = arena_allocate_tracked(0x19000);
    memset(buffer, 0, 0x19000);
    ship_level_lookup_table_build();
    ship_camera_table_entries = buffer;
    buffer = arena_allocate_tracked(0x6C);
    memset(buffer, 0, 0x6C);
    ship_camera_selection = buffer;
    pool = (*(ShipCameraBlocksAllocatePoolEntry * *)&ship_camera_slots);
    state = arena_allocate_tracked(sizeof(ShipCameraBlocksAllocateState));
    memset(state, 0, sizeof(ShipCameraBlocksAllocateState));
    state->pool_10 = pool;
    for (i = 1; i < 0x80; i++) {
        state->slots_14[i] = pool[i].body_1C8;
    }
    state->slots_14[0] = ((u8 *)&ship_camera_pose_history);
    (*(ShipCameraBlocksAllocateState * *)&ship_camera_manager) = state;
    buffer = arena_allocate_tracked(0x1616);
    memset(buffer, 0, 0x1616);
    ship_camera_block = buffer;
}

/*
 * ship_camera_blocks_allocate: allocates the ship battle's camera-system blocks.
 *
 * Game: sets up the cameras of a ship battle (called from ship_route_owners_init in the scene reset
 *   ship_battle_scene_reset): the 0x80 basic cameras and the auto-camera table.
 * In: none.
 * Out: nothing.
 * Side effects: allocates and zeroes the basic-camera pool ship_camera_slots (0x80 x 0x214),
 *   the auto-camera table ship_auto_camera_table (pool pointer at +0x00), ship_camera_table_entries (0x19000),
 *   ship_camera_selection (0x6C), the camera manager ship_camera_manager (slot 0 ship_camera_pose_history, slot i
 *   the body at +0x1C8 of pool entry i) and ship_camera_block (0x1616).
 * Confirmed: read from code and the decompiled source; its host pointer at +0x00 of
 *   ship_auto_camera_table is what ship_auto_camera_command_value misread in the first turn of the Blackbeard battle
 *   (PR #91; the development notes "The first turn").
 */
void ship_camera_blocks_allocate(void)
{
    ship_camera_blocks_allocate_body();
}

/* --- 0x80150014: camera pose history push and camera entry selection --- */

/*
 * Departure from the decomp: the camera manager ship_camera_manager is the host record ship_camera_blocks_allocate
 * allocates and ship_blend_three_angles fills (see ship_camera_blocks_allocate): its 128 body slots are host
 * pointers from +0x18, so the pose output ship_blend_three_angles writes at retail +0x214 is at
 * host +0x418, where the decomp's `pad_14[0x200]` put it at +0x218.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0010 (private payloads).
 *
 * Shifts the pose history in ship_camera_pose_history, selects the current and previous camera
 * entries from the basic and auto camera tables, runs the camera animation
 * (ship_blend_three_angles) and copies its pose to the caller's input and output.
 */

static inline void select_entry(void) {
    ShipCameraPushPoseHistoryCamera *manager;
    u8 *entry;
    s32 selected;

    ship_camera_init_current_entry((*(ShipCameraSelection * *)&ship_camera_selection), ship_camera_table_entries, ship_auto_camera_table);
    selected = (*(ShipCameraSelection * *)&ship_camera_selection)->selected;
    manager = (*(ShipCameraPushPoseHistoryCamera * *)&ship_camera_manager);
    manager->previous_04 = manager->current_00;
    manager->current_00 = selected;
    if (manager->previous_04 != manager->current_00) {
        if (manager->current_00 != 0) {
            entry = manager->entries_10 + manager->current_00 * 0x214;
            ship_camera_save_working_block(entry + 0x20);
            ship_camera_state_clear_word_168(entry + 0x20);
        }
        manager->cooldown_0C = 0;
        manager->field_08 = 0;
    } else {
        manager->cooldown_0C = 0;
        manager->field_08 = 0;
        manager->previous_04 = 0;
    }
}

void ship_camera_push_pose_history(ShipCameraPushPoseHistoryInput *input, f32 *out, const Vec3f *direction) {
    ShipCameraPushPoseHistoryCamera *manager;

    ship_camera_pose_history.previous_direction_28.x = ship_camera_pose_history.direction_1C.x;
    ship_camera_pose_history.previous_direction_28.y = ship_camera_pose_history.direction_1C.y;
    ship_camera_pose_history.previous_direction_28.z = ship_camera_pose_history.direction_1C.z;
    ship_camera_pose_history.direction_1C.x = direction->x;
    ship_camera_pose_history.direction_1C.y = direction->y;
    ship_camera_pose_history.direction_1C.z = direction->z;
    ship_camera_pose_history.previous_position_34.x = ship_camera_pose_history.position_00.x;
    ship_camera_pose_history.previous_position_34.y = ship_camera_pose_history.position_00.y;
    ship_camera_pose_history.previous_position_34.z = ship_camera_pose_history.position_00.z;
    ship_camera_pose_history.position_00.x = input->position.x;
    ship_camera_pose_history.position_00.y = input->position.y;
    ship_camera_pose_history.position_00.z = input->position.z;
    ship_camera_pose_history.previous_values_40.a = ship_camera_pose_history.values_0C.a;
    ship_camera_pose_history.previous_values_40.b = ship_camera_pose_history.values_0C.b;
    ship_camera_pose_history.previous_values_40.c = ship_camera_pose_history.values_0C.c;
    ship_camera_pose_history.values_0C.a = input->values.a;
    ship_camera_pose_history.values_0C.b = input->values.b;
    ship_camera_pose_history.values_0C.c = input->values.c;
    ship_camera_pose_history.timer_18 = 60.0f;

    if (ship_route_advance_progress((*(ShipCameraSelection * *)&ship_camera_selection)) != 0) {
        select_entry();
    }

    manager = (*(ShipCameraPushPoseHistoryCamera * *)&ship_camera_manager);
    if (manager->cooldown_0C != 0) {
        manager->cooldown_0C--;
    }
    if (manager->current_00 != 0) {
        ship_camera_track_step(manager->entries_10 + manager->current_00 * 0x214 + 0x20, 1);
    }
    if (manager->previous_04 != 0) {
        ship_camera_track_step(manager->entries_10 + manager->previous_04 * 0x214 + 0x20, 1);
    }
    ship_camera_pose_entry = (*(ShipCameraPushPoseHistoryCamera * *)&ship_camera_manager)->entries_10 + (*(ShipCameraPushPoseHistoryCamera * *)&ship_camera_manager)->current_00 * 0x214 + 0x20;
    ship_blend_three_angles((*(ShipCameraPushPoseHistoryCamera * *)&ship_camera_manager));
    input->position.x = (*(ShipCameraPushPoseHistoryCamera * *)&ship_camera_manager)->out_position_214.x;
    input->position.y = (*(ShipCameraPushPoseHistoryCamera * *)&ship_camera_manager)->out_position_214.y;
    input->position.z = (*(ShipCameraPushPoseHistoryCamera * *)&ship_camera_manager)->out_position_214.z;
    input->values.a = (*(ShipCameraPushPoseHistoryCamera * *)&ship_camera_manager)->out_values_220.a;
    input->values.b = (*(ShipCameraPushPoseHistoryCamera * *)&ship_camera_manager)->out_values_220.b;
    input->values.c = (*(ShipCameraPushPoseHistoryCamera * *)&ship_camera_manager)->out_values_220.c;
    *out = (*(ShipCameraPushPoseHistoryCamera * *)&ship_camera_manager)->out_22C;
}

/* --- 0x80150258: reset the route's per-frame state --- */

/*
 * Departure from the decomp: the route
 * owners route_owners have one host layout (route_owner.h). The decomp's view read the
 * secondary work block at +0x10, which the host keeps at owner->secondary (host +0x20);
 * the override reads that instead.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010 (private payloads).
 *
 * Clears the 0x1616-byte block ship_camera_block, resets ship_camera_selection (ship_route_reset_progress) and runs
 * ship_block_clear_and_tag on each owner's work block + 0x9C0 with the owner's index.
 */

void ship_route_reset_frame_state(void)
{
    memset(ship_camera_block, 0, 0x1616);
    ship_route_reset_progress(ship_camera_selection);
    ship_block_clear_and_tag(route_owners[0]->secondary + 0x9C0, 0);
    ship_block_clear_and_tag(route_owners[1]->secondary + 0x9C0, 1);
}

/* --- 0x801502B8: blends three 16-bit angles --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/* Blends three 16-bit angles: out = wrap(base) + wrap(from - origin) * weight, where wrap
   maps an angle into [-0x8000, 0x7FFF]. */
static inline void ship_blend_three_angles_blend(ShipBlendThreeAnglesAngles *out, ShipBlendThreeAnglesAngles *base, ShipBlendThreeAnglesAngles *from, ShipBlendThreeAnglesAngles *origin, f32 weight)
{
    s32 base_a;
    s32 base_b;
    s32 base_c;
    s32 diff_a;
    s32 diff_c;
    s32 diff_b;
    s32 delta_a;
    s32 delta_b;
    s32 delta_c;
    base_a = (u16)base->x;
    if (base_a >= 0x8000) {
        base_a = -(0x10000 - base_a);
    }
    base_b = (u16)base->y;
    if (base_b >= 0x8000) {
        base_b = -(0x10000 - base_b);
    }
    base_c = (u16)base->z;
    if (base_c >= 0x8000) {
        base_c = -(0x10000 - base_c);
    }
    diff_b = from->y - origin->y;
    diff_a = from->x - origin->x;
    diff_c = from->z - origin->z;
    delta_a = (u16)diff_a;
    if (delta_a >= 0x8000) {
        delta_a = -(0x10000 - delta_a);
    }
    delta_b = (u16)diff_b;
    if (delta_b >= 0x8000) {
        delta_b = -(0x10000 - delta_b);
    }
    delta_c = (u16)diff_c;
    if (delta_c >= 0x8000) {
        delta_c = -(0x10000 - delta_c);
    }
    out->x = base_a + (s32)((f32)delta_a * weight);
    out->y = base_b + (s32)((f32)delta_b * weight);
    out->z = base_c + (s32)((f32)delta_c * weight);
}

void ship_blend_three_angles(ShipBlendThreeAnglesAnim *anim)
{
    ShipBlendThreeAnglesFrame *current;
    ShipBlendThreeAnglesFrame *from;
    ShipBlendThreeAnglesFrame *to;
    f32 t;
    f32 eased;
    f32 weight;

    current = &anim->current_214;
    from = anim->frames_14[anim->from_00];
    to = anim->frames_14[anim->to_04];
    if (anim->elapsed_0C == 0) {
        memcpy(current, from, 0x4C);
    } else {
        t = (f32)anim->elapsed_0C / (f32)anim->total_08;
        if (t < 0.5) {
            eased = 2.0f * t;
            eased = eased * eased;
            eased = eased / 2.0f;
        } else {
            eased = (f32)(2.0 * (1.0 - t));
            eased = eased * eased;
            eased = (f32)((1.0 - eased) / 2.0 + 0.5);
        }
        weight = (f32)(1.0 - eased);
        current->x_00 = weight * (from->x_00 - to->x_00) + to->x_00;
        current->y_04 = weight * (from->y_04 - to->y_04) + to->y_04;
        current->z_08 = weight * (from->z_08 - to->z_08) + to->z_08;
        current->field_34 = weight * (from->field_34 - to->field_34) + to->field_34;
        current->field_38 = weight * (from->field_38 - to->field_38) + to->field_38;
        current->field_3C = weight * (from->field_3C - to->field_3C) + to->field_3C;
        current->field_28 = weight * (from->field_28 - to->field_28) + to->field_28;
        current->field_2C = weight * (from->field_2C - to->field_2C) + to->field_2C;
        current->field_30 = weight * (from->field_30 - to->field_30) + to->field_30;
        current->field_18 = weight * (from->field_18 - to->field_18) + to->field_18;
        ship_blend_three_angles_blend(&current->angles_0C, &to->angles_0C, &from->angles_0C, &to->angles_0C, weight);
        /* Retail bug: the second set measures its delta from the first set's target angles. */
        ship_blend_three_angles_blend(&current->angles_40, &to->angles_40, &from->angles_40, &to->angles_0C, weight);
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8015073C: initialise the camera selection's current entry --- */

/*
 * Departure from the decomp: the camera selection block ship_camera_selection (0x6C retail bytes, ship_camera_blocks_allocate)
 * has one host view in ship_route_advance_progress, ship_route_reset_progress and ship_camera_arm_follow_up_shot: two 0x1C-byte
 * entries from +0x20 whose only pointer is the input at entry +0x18, so on the host
 * the entries are 0x20 bytes apart and the block is 0x78 bytes (within the 0x80 the
 * arena gives the 0x6C request). The decomp declared the entry's +0x0C..+0x14 words,
 * the state's +0x18 word and the auto-camera table's +0x1A08/+0x1A0C words as
 * pointers; they are the s32 values ship_auto_camera_command_value returns and keeps (its command's
 * selected value, mode and index), so they are s32 here and the view matches the
 * other units' host layout.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0010 (private payloads).
 *
 * Looks up the current entry's command in the selection table (by scenario, map,
 * area, the entry's +0x04 and the state's +0x00; -1 keeps the previous one), records
 * it, runs the auto camera (ship_auto_camera_command_value) with the entry's input and stores the
 * selected value and the table's mode and index in the entry and the state.
 */

void ship_camera_init_current_entry(ShipCameraInitCurrentEntryState *state, void *table,
                 ShipCameraInitCurrentEntryObject *object)
{
    ShipCameraInitCurrentEntryEntry *entry = &state->entries[state->field_1C];
    s32 value;
    s32 result;

    value = *(s16 *)((u8 *)table
        + ship_rule_turn * 0xC80
        + ship_round_phase * 0x320
        + ship_view_side * 0x190
        + entry->field_04 * 0x32
        + state->field_00 * 2);
    if (value == -1) {
        value = state->field_10;
    }

    entry->field_08 = value;
    state->field_14 = value;
    state->field_10 = value;
    result = ship_auto_camera_command_value(object, value, entry->field_18);
    entry->field_0C = result;
    entry->field_10 = object->field_1A08;
    entry->field_14 = object->field_1A0C;
    state->field_18 = result;
}

/* --- 0x80150800: advance the route's progress state --- */

/*
 * Departure from the decomp: the
 * route owners route_owners have one host layout (route_owner.h). The decomp's view read
 * the secondary work block at +0x10, which the host keeps at owner->secondary (host
 * +0x20); the override reads that instead.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010 (private payloads).
 *
 * Reads the step code for the current frame from ship_camera_step_codes; on a change to 10 or 20
 * resets both owners' work blocks (ship_record_release_on_mode_change) and the pending state, then resolves
 * the active entry from the codes and timers and returns 1 when the state changes.
 */

s32 ship_route_advance_progress(ShipRouteAdvanceProgressState *state)
{
    s32 result = 0;
    s32 next;
    void *object;
    void *entry;
    s32 first;
    s32 second;

    state->field_04 = state->field_0C;
    state->field_0C = (*(s16 * *)&ship_camera_step_codes)[((s32)ship_battle_clock - ship_round_start_clock) * 3];
    next = state->field_0C;

    if (next != state->field_04 && (next == 10 || next == 20)) {
        ship_record_release_on_mode_change(route_owners[0]->secondary);
        ship_record_release_on_mode_change(route_owners[1]->secondary);
        ship_model_loader_release_path_twin();
        state->field_64 = 0;
        state->field_68 = 0;
        state->field_08 = 0;
    }

    if (next == 0) {
        state->field_1C = ship_view_side;
    }
    if (next == 11) {
        state->field_1C = ship_view_side ^ 1;
    }

    if (state->field_68 != 0) {
        if (state->field_58 != 0) {
            state->field_58--;
            if (state->field_58 == 0) {
                state->field_64 = state->field_60;
                state->field_5C = 19;
            }
        }
        if (state->field_5C != 0) {
            state->field_5C--;
            if (state->field_5C == 0) {
                state->field_64 = 0;
                state->field_68 = 0;
            }
        }
    }

    if (state->field_64 != 0) {
        next = state->field_64;
        state->field_08 = next;
    } else if (state->field_08 != 0) {
        if (state->field_04 == state->field_0C) {
            next = state->field_08;
        } else {
            state->field_08 = 0;
        }
    }

    if (state->field_00 != next) {
        object = 0;
        entry = 0;
        if (next == 2) {
            object = state->entries[state->field_1C].field_18;
        }
        if (next == 12) {
            object = state->entries[state->field_1C].field_18;
        }
        if (next == 4) {
            first = 21;
            second = 22;
            entry = state->entries[state->field_1C].field_18;
        }
        if (next == 14) {
            first = 23;
            second = 24;
            entry = state->entries[state->field_1C].field_18;
        }

        if (entry != 0) {
            ship_camera_arm_follow_up_shot(state, state->field_1C, first, second);
        }

        if (object != 0) {
            if (*(s8 *)((u8 *)object + 0x28) == 0) {
                ship_record_mark_pending(object);
                next = state->field_00;
            } else {
                state->entries[state->field_1C].field_04 =
                    *(s32 *)((u8 *)object + 0x2C);
            }
        }

        if (next == 0) {
            state->entries[0].field_04 = 6;
            state->entries[1].field_04 = 6;
        }

        if (next != state->field_00) {
            state->field_00 = next;
            result = 1;
        }
    }

    return result;
}

/* --- 0x80150A80: reset the route progress state --- */

/*
 * Departure from the decomp: the route
 * owners route_owners have one host layout (route_owner.h). The decomp's view read the
 * secondary work block at +0x10, which the host keeps at owner->secondary (host +0x20);
 * the override reads that instead.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010 (private payloads).
 *
 * Clears 0x6C bytes of the state, points its two entries at each owner's work block +
 * 0x9C0 and sets the entries' and state's starting words.
 */

void ship_route_reset_progress(ShipRouteResetProgressState *state)
{
    memset(state, 0, 0x6C);

    state->field_38 = route_owners[0]->secondary + 0x9C0;
    state->field_20 = 0;
    state->field_54 = route_owners[1]->secondary + 0x9C0;
    state->field_3C = 1;
    state->field_1C = 0;
    state->field_00 = -1;
    state->field_24 = 6;
    state->field_28 = 0;
    state->field_2C = 0;
    state->field_40 = 6;
    state->field_44 = 0;
    state->field_48 = 0;
    state->field_04 = -1;
    state->field_08 = 0;
    state->field_0C = 0;
    state->field_64 = 0;
    state->field_68 = 0;
}

/* --- 0x80150B24: arm the camera's delayed follow-up shot --- */

/*
 * ship_camera_arm_follow_up_shot: arms the ship battle camera's delayed follow-up shot.
 *
 * Game: in a ship battle, when the camera's step code turns to 4 or 14 (ship_route_advance_progress), a
 *   follow-up shot is cut to a moment later: the delay grows with a distance ship_direction_negated_submit
 *   measures between sides 0 and 1 (presumably the two ships), 10 to 44 frames. ship_route_advance_progress counts it down, holds the follow-up code
 *   for 19 frames, then clears it; ship_camera_push_pose_history picks the camera entry for each code.
 * In: state, the camera selection state (ship_camera_selection; two entries from +0x20, one per
 *   side, each with its input at +0x18); index, the entry (0 or 1); first and second, the
 *   codes to use when the entry's input flag for its mode is set or clear (21/22 for
 *   step 4, 23/24 for step 14).
 * Out: nothing.
 * Side effects: clears +0x58 and +0x5C; returns early for modes 0, 4 and 6. Otherwise sets
 *   the delay +0x58 from ship_direction_negated_submit's distance (clamped to 10..44), forces the input flag
 *   for mode 7, the follow-up code +0x60, and +0x68 to the entry's address, which
 *   ship_route_advance_progress only tests for zero ("a follow-up is armed").
 * Confirmed: read from code, then traced on the Mac (2026-11-15): in the replay suite's s35
 *   (Endymion's session 35) it runs 11 times, all in the two ship battles; calls in mode 2
 *   arm a follow-up (delays 44, 44, 16, 14, 12; codes 21, 23, 24), the word naming entry 0
 *   or 1 as 0x9178xxxx, and the rest (mode 6) return early; all four replay sessions play the
 *   same as before the change (tools/regress/regress.py compare). Retail stores the entry's
 *   address in the 32-bit word at +0x68 with a cast; on the host that kept the low half
 *   of a host pointer (porting rules, "Pointer width and alignment"), which is zero only
 *   when the entry sits exactly on a 4 GB boundary, so the follow-up was all but always
 *   used. The port stores the entry's guest address, as other 32-bit slots do
 *   (guest.h), so the word reads as it did on the console. (Offsets above are retail's;
 *   the host view puts +0x58..+0x68 at +0x60..+0x70.)
 */
void ship_camera_arm_follow_up_shot(ShipCameraArmFollowUpShotState *state, s32 index, s32 first, s32 second)
{
    ShipCameraArmFollowUpShotEntry *entry;
    float limit;
    float distance;
    s32 ticks;

    state->field_58 = 0;
    state->field_5C = 0;
    entry = &state->entries[index];

    switch (entry->field_04) {
    case 0:
    case 4:
    case 6:
        return;
    }

    distance = ship_direction_negated_submit((void *)0, (void *)1, 0.0f,
                           10.0f);

    switch (entry->field_04) {
    case 1:
    case 2:
    case 3:
    case 7:
        limit = 10.0f;
        break;
    case 5:
        limit = 5.0f;
    }

    ticks = (s32)(4.0f * distance / limit / 5.0f);
    state->field_58 = ticks;
    state->field_58 = state->field_58 > 10 ? state->field_58 : 10;
    state->field_58 = state->field_58 < 44 ? state->field_58 : 44;

    if (entry->field_04 == 7) {
        entry->field_18[entry->field_04 * 2 + 1] = 1;
    }

    if (entry->field_18[entry->field_04 * 2 + 1] != 0) {
        state->field_60 = first;
    } else {
        state->field_60 = second;
    }
    state->field_68 = (s32)GUEST(entry);
}

/* --- 0x80150CB0: fill one entry of the four-dimensional camera table --- */

/*
 * ship_camera_table_entry_configure: fill one entry of the four-dimensional camera table.
 *
 * Game: selects the entry and stores the signed-short configuration fields from the integer input
 *   record.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the table.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_camera_table_entry_configure(ShipCameraTableEntryConfigureRecord *base, ShipCameraTableEntryConfigureInput *input)
{
    ShipCameraTableEntryConfigureRecord *record = (ShipCameraTableEntryConfigureRecord *)((char *)base
        + input->index_0 * 0xC80
        + input->index_1 * 0x320
        + input->index_2 * 0x190
        + input->index_3 * 0x32);

    record->field_00 = input->value_0;
    record->field_02 = input->value_1;
    record->field_04 = input->value_1;
    record->field_06 = input->value_2;
    record->field_08 = input->value_3;
    record->field_2A = input->value_4;
    record->field_2C = input->value_5;
    record->field_0A = input->value_6;
    record->field_0C = input->value_7;
    record->field_0E = input->value_8;
    record->field_10 = input->value_9;
    record->field_12 = input->value_10;
    record->field_14 = input->value_10;
    record->field_16 = input->value_11;
    record->field_18 = input->value_11;
    record->field_1A = input->value_12;
    record->field_1C = input->value_13;
    record->field_2E = input->value_14;
    record->field_30 = input->value_15;
    record->field_1E = input->value_16;
    record->field_20 = input->value_17;
    record->field_22 = input->value_18;
    record->field_24 = input->value_19;
    record->field_26 = input->value_20;
    record->field_28 = input->value_20;
}

/* --- 0x80150DAC: build the 510-entry level lookup table --- */

/*
 * ship_level_lookup_table_build: build the 510-entry level lookup table.
 *
 * Game: allocates 0xBF4 bytes into ship_camera_step_codes and fills each six-byte entry with the segment
 *   index, the position in the segment and its span, from the boundary list ship_level_boundaries.
 * In: none.
 * Out: none.
 * Side effects: allocates; writes ship_camera_step_codes.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_level_lookup_table_build(void)
{
    s16 index = 0;
    s32 low;
    s32 high;
    s16 *ranges;
    s32 i;

    (*(ShipLevelLookupTableBuildEntry * *)&ship_camera_step_codes) = arena_allocate_tracked(0xBF4);
    ranges = ship_level_boundaries;
    low = ranges[0];
    high = ranges[1];
    for (i = 0; i < 0x1FE; i++) {
        if (i >= high) {
            ranges++;
            low = ranges[0];
            high = ranges[1];
            index++;
        }
        (*(ShipLevelLookupTableBuildEntry * *)&ship_camera_step_codes)[i].offset_02 = (s16)i - low;
        (*(ShipLevelLookupTableBuildEntry * *)&ship_camera_step_codes)[i].span_04 = (s16)high - low;
        (*(ShipLevelLookupTableBuildEntry * *)&ship_camera_step_codes)[i].index_00 = index;
    }
}

/* --- 0x80150EF8: auto-camera command value --- */

/*
 * Departure from the decomp: the
 * auto-camera table ship_auto_camera_table holds the basic-camera pool at +0x00 as a host
 * pointer (src/game/shipbattle/fn_8014FDFC.c), and the decomp read it as the s32 word it is on
 * the console, which on the host truncated and sign-extended it. The first ship
 * battle's first turn, the first command whose value names a pool entry, crashed on
 * it. The pool is read as the pointer it is; the records still start at word 1, past
 * the pointer, since command 0 has none.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Otherwise the transformed decomp source.
 */

/*
 * ship_auto_camera_command_value: picks the basic camera for an auto-camera command in a ship battle.
 *
 * Game: chooses which camera of the ship battle's basic-camera pool a scripted camera
 *   command uses: the first value, one from the input, or a random one of the entry's
 *   values.
 * In: state, the auto-camera table ship_auto_camera_table (word 0 the pool as a host pointer;
 *   words 1..0x680 128 thirteen-word entries, see ship_camera_state_register: word 4 the selection
 *   mode, words 5..12 the values); command; input (s16 at +0x24/+0x26 for modes 2/4).
 * Out: the selected value (a pool index), or 0 for command 0, a command >= 0x80, or a
 *   value whose 0x214-byte pool record has a zero word at +0x0C.
 * Side effects: writes the cached command (0x1A04), selection mode (0x1A08), index
 *   (0x1A0C) and value (0x1A10); draws from the battle RNG in mode 3; reports errors
 *   through ship_diagnostic_format.
 * Confirmed: the Blackbeard replay's first turn faulted at 0xffffffffd47bfd54 when it read
 *   the pool pointer as an s32 (PR #91; the development notes "The first
 *   turn"); behaviour from the decompiled source.
 */
s32 ship_auto_camera_command_value(s32 *state, s32 command, ShipAutoCameraCommandValueInput *input)
{
    s32 index = 0;
    s32 *entry;
    s32 value;

    state[0x682] = 0;
    state[0x683] = 0;

    if (command == 0) {
        return 0;
    }
    if (command >= 0x80) {
        ship_diagnostic_format(ship_camera_command_error, command);
        return 0;
    }

    state[0x681] = command;
    entry = state + command * 13 + 1;
    if (entry[0] == 0) {
        return 0;
    }

    value = entry[5];
    switch (entry[4]) {
    case 1:
        index = 0;
        break;
    case 2:
        index = input->index_24;
        break;
    case 4:
        index = input->index_26;
        break;
    case 3: {
        s32 repeats = 0;
        s32 i;

        for (i = 0; i < 8; ++i) {
            if (value == entry[i + 5]) {
                ++repeats;
            }
            value = entry[i + 5];
        }
        if (repeats != 0) {
            index = (s32)((f32)repeats * ((1.0f / 32768.0f) * (f32)game_rand()));
        } else {
            index = 0;
        }
        break;
    }
    }

    value = entry[index + 5];
    state[0x682] = entry[4];
    state[0x683] = index;
    if (value != 0 &&
        (*(ShipAutoCameraCommandValueRecord **)state)[value].active_0C == 0) {
        ship_diagnostic_format(ship_camera_value_error, value);
        return 0;
    }
    state[0x684] = value;
    return value;
}

/* --- 0x80151128: register an indexed state record and count its fields --- */

/*
 * ship_camera_state_register: register an indexed state record and count its fields.
 *
 * Game: reads the index, stores the record and counts its populated payload fields, reporting
 *   errors.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: writes the state array.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_camera_state_register(s32 *state, ShipCameraStateRegisterInput *input)
{
    s32 *entry;

    if (input->field_00 >= 0x80) {
        ship_diagnostic_format(ship_camera_state_error, input->field_00);
        return;
    }
    if (input->field_00 <= 0) {
        return;
    }

    entry = state + input->field_00 * 13 + 1;
    entry[1] = input->field_00;
    entry[0] = 1;
    entry[4] = input->field_04;
    entry[5] = input->field_08;
    entry[6] = input->field_0C;
    entry[7] = input->field_10;
    entry[8] = input->field_14;
    entry[9] = input->field_18;
    entry[10] = input->field_1C;
    entry[11] = input->field_20;
    entry[12] = input->field_24;

    if (entry[5] != 0) {
        entry[2]++;
    }
    if (entry[6] != 0) {
        entry[2]++;
    }
    if (entry[7] != 0) {
        entry[2]++;
    }
    if (entry[8] != 0) {
        entry[2]++;
    }
    if (entry[9] != 0) {
        entry[2]++;
    }
    if (entry[10] != 0) {
        entry[2]++;
    }
    if (entry[11] != 0) {
        entry[2]++;
    }
    if (entry[12] != 0) {
        entry[2]++;
    }
}

/* --- 0x8015128C: dispatch to a slot handler after checking the index --- */

/*
 * ship_camera_slot_dispatch_checked: dispatch to a slot handler after checking the index.
 *
 * Game: reports an index out of range; positive in-range inputs go to the slot handler.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: as the handler.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_camera_slot_dispatch_checked(unsigned char *slots, ShipCameraSlotDispatchCheckedInput *input) {
    s32 index = input->index00;

    if (index >= 0x80) {
        ship_diagnostic_format(ship_camera_slot_error, index);
    } else if (index > 0) {
        ship_camera_slot_setup(slots + index * 0x214, input);
    }
}

/* --- 0x801512DC: set up a ship-battle camera slot from a command --- */

/*
 * Departure from the decomp: the actors (0x270-byte payloads) keep their retail layout, so their field
 * record slot (+0x1C8) holds a guest address (guest.h), read through HOST() before the
 * record's retail +0x44 position is taken. The object field_index_spawned_object returns is a task:
 * its slot 0 (the actor) is at host +0x28, as the host header (task.h) has it. The key
 * handed to field_index_spawned_object is the slot's 32-bit index word at +0x08, the u32 its
 * definition takes, instead of an 8-byte read through a pointer type. The route owners
 * route_owners have one host layout (route_owner.h): the decomp's view put the primary
 * (retail +0x04) at host +0x08 and the mode 0 record's actor (retail +0xAC) at +0xB8;
 * the override reads owner->primary (host +0x08) and owner->mode0.context (host +0xC8).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout); Decision 0010
 * (private payloads).
 */

void ship_camera_slot_setup(u8 *slot, ShipCameraSlotSetupInput *input) {
    u8 *state = slot + 0x20;
    u8 *limit;
    SkiesRouteOwner *root;
    SkiesRouteOwner *other;
    ShipCameraSlotSetupResource *resource;
    u8 *first_data;
    u8 *second_data;
    u8 *object;
    u8 *context;
    s32 index;

    switch (input->mode_04) {
    case 1:
        goto mode_one;
    case 0:
        goto mode_zero;
    default:
        goto common;
    }

mode_zero:
    {
        limit = 0;
        memset(slot, 0, 0x214);
        ship_input_limits_init(state);
        *(u32 *)(slot + 0x0C) = 1;
        *(s32 *)(slot + 0x00) = input->field_00;
        *(s32 *)(slot + 0x04) = input->field_08;
        *(s32 *)(slot + 0x08) = input->index_0C;
        index = *(s32 *)(slot + 0x04);
        root = route_owners[index];
        resource = (ShipCameraSlotSetupResource *)root->mode0.context;
        if (resource != 0) {
            limit = (u8 *)HOST(resource->field_1C8) + 0x44;
        }
        first_data = root->primary;
        other = route_owners[index ^ 1];
        second_data = other->primary;
        object = field_index_spawned_object(*(u32 *)(slot + 0x08));
        if (object == 0) {
            ship_diagnostic_format(ship_camera_setup_error,
                        *(u16 *)(*(u8 **)(object + 0x28) + 0x178));
        }
        context = ((SkiesTask *)object)->slots[0];
        ship_camera_track_store_references(state, first_data + 0x38, first_data + 0x44,
                    limit, (u8 *)HOST(*(GuestPtr *)(context + 0x1C8)) + 0x44,
                    second_data + 0x38);
        *(s32 *)(state + 0x00) = input->field_10;
        *(float *)(state + 0x34) = input->value_14;
        *(float *)(state + 0x38) = input->value_18;
        *(float *)(state + 0x3C) = input->value_1C;
        *(float *)(state + 0x40) = input->value_20;
        *(float *)(state + 0x44) = input->value_24;
        *(float *)(state + 0x48) = input->value_28;
        *(float *)(state + 0x4C) = input->value_2C;
        *(float *)(state + 0x50) = input->value_30;
        *(float *)(state + 0x54) = input->value_34;
        *(float *)(state + 0x58) = input->value_38;
        *(float *)(state + 0x5C) = input->value_3C;
        *(float *)(state + 0x60) = input->value_40;
        goto common;
    }

mode_one:
    {
        *(float *)(state + 0x64) = input->value_14;
        *(float *)(state + 0x68) = input->value_18;
        *(float *)(state + 0x6C) = input->value_1C;
        *(float *)(state + 0x70) = input->value_20;
        *(float *)(state + 0x74) = input->value_24;
        *(float *)(state + 0x78) = input->value_28;
        *(float *)(state + 0x7C) = input->value_2C;
        *(float *)(state + 0x80) = input->value_30;
        *(float *)(state + 0x84) = input->value_34;
        *(float *)(state + 0x88) = input->value_38;
        *(float *)(state + 0x8C) = input->value_3C;
        *(float *)(state + 0x90) = input->value_40;
    }

common:
    ship_camera_clamp_parameter_banks(state, 1);
    ship_camera_restore_working_block(state);
}

/* --- 0x801514C4: apply one step to a twelve-value track and refresh it --- */

/*
 * ship_camera_track_step: apply one step to a twelve-value track and refresh it.
 *
 * Game: calls ship_camera_track_update; with the flag set adds each step to its value, entries 8
 *   and 11 being multiplied.
 * In: the object.
 * Out: none.
 * Side effects: writes the object.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_camera_track_step(ShipCameraTrackStepObject *object, s32 apply)
{
    ship_camera_track_update(object);
    if (apply != 0) {
        object->values_34[0] += object->steps_64[0];
        object->values_34[1] += object->steps_64[1];
        object->values_34[2] += object->steps_64[2];
        object->values_34[3] += object->steps_64[3];
        object->values_34[4] += object->steps_64[4];
        object->values_34[5] += object->steps_64[5];
        object->values_34[6] += object->steps_64[6];
        object->values_34[7] += object->steps_64[7];
        object->values_34[8] = object->values_34[8] * ((1.0 + object->steps_64[8]) - 1.0);
        object->values_34[9] += object->steps_64[9];
        object->values_34[10] += object->steps_64[10];
        object->values_34[11] = object->values_34[11] * ((1.0 + object->steps_64[11]) - 1.0);
        ship_camera_clamp_parameter_banks(object, 0);
    }
}

/* --- 0x801515EC: clear word +0x168 of a camera state --- */

/* Clears word +0x168 of a camera state (ship_camera_push_pose_history, on entry change). */
/*
 * ship_camera_state_clear_word_168: clear word +0x168 of a camera state.
 *
 * Game: as titled; called when the selected entry changes.
 * In: the state.
 * Out: none.
 * Side effects: writes the state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_camera_state_clear_word_168(u8 *camera_state) {
    *(u32 *)(camera_state + 0x168) = 0;
}

/* --- 0x801515F8: store a camera track's five reference words --- */

/*
 * Departure from the decomp: the track keeps its retail layout (ship_camera_track_update reads the words at
 * +0x154..+0x164), but its only caller, ship_camera_slot_setup, passes host pointers (an actor's
 * +0x38/+0x44, two field records' +0x44 position) where the decomp took `s32`, so the
 * words held the pointers' low halves. The override takes them as pointers, as
 * porting rules asks, and stores their guest addresses (NULL stays 0).
 * Port rule: preserve retail ABI and data assumptions; "Recovered 2026-09-27 (batch 11)" (ship_camera_track_store_references); decision 0008.
 *
 * Stores the five words; the a1/a2 and a3/a4 pairs land in swapped address order
 * (+0x158/+0x154, +0x160/+0x15C), then a5 at +0x164.
 */

void ship_camera_track_store_references(u8 *track, void *position, void *rotation, void *second_offset, void *first_offset, void *target) {
    *(GuestPtr *)(track + 0x154) = GUEST(rotation);
    *(GuestPtr *)(track + 0x158) = GUEST(position);
    *(GuestPtr *)(track + 0x160) = GUEST(second_offset);
    *(GuestPtr *)(track + 0x15c) = GUEST(first_offset);
    *(GuestPtr *)(track + 0x164) = GUEST(target);
}

/* --- 0x80151610: clamp the camera parameter banks --- */

static inline void clamp_parameters(f32 *value, f32 *lower, f32 *upper)
{
    int i;

    for (i = 0; i < 12;) {
        *value = *value > *lower ? *value : *lower;
        *value = *value < *upper ? *value : *upper;
        i++;
        value++;
        lower++;
        upper++;
    }
}

/* Clamps the first parameter bank (and, when requested, the second) into its lower/upper limits and keeps
 * the phase word in 0..1. */
static inline void clamp_parameter_banks(ShipCameraClampParameterBanksParams *params, int update_second)
{
    {
        f32 *value = params->values_34[0];
        f32 *lower = params->limits_94[0][0];
        f32 *upper = params->limits_94[0][1];

        clamp_parameters(value, lower, upper);
    }
    if (!update_second) {
        return;
    }
    {
        f32 *value = params->values_34[1];
        f32 *lower = params->limits_94[1][0];
        f32 *upper = params->limits_94[1][1];

        clamp_parameters(value, lower, upper);
    }
    if (params->phase_00 >= 2) {
        params->phase_00 = 0;
    }
    if (params->phase_00 < 0) {
        params->phase_00 = 1;
    }
}

/*
 * ship_camera_clamp_parameter_banks: clamp the camera parameter banks.
 *
 * Game: clamps two banks of 12 floats (+0x34, +0x64) into their lower and upper blocks and keeps
 *   the phase word in range.
 * In: the block.
 * Out: none.
 * Side effects: writes the block.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_camera_clamp_parameter_banks(ShipCameraClampParameterBanksParams *params, int update_second)
{
    clamp_parameter_banks(params, update_second);
}

/* --- 0x801517EC: saves the twelve-float working block (+0x04) into parameter bank 0 (+0x34) --- */

/* Saves the twelve-float working block (+0x04) into parameter bank 0 (+0x34). */
void ship_camera_save_working_block(void* object) {
    unsigned char* bytes = object;
    memcpy(bytes + 0x34, bytes + 4, 0x30);
}

/* --- 0x8015181C: restores the twelve-float working block (+0x04) from parameter bank 0 (+0x34) --- */

/* Restores the twelve-float working block (+0x04) from parameter bank 0 (+0x34). */
void ship_camera_restore_working_block(void* object) {
    unsigned char* bytes = object;
    memcpy(bytes + 4, bytes + 0x34, 0x30);
}

/* --- 0x8015184C: update a camera track for a frame --- */

#define ROTATION(track) ((ShipBlendThreeAnglesAngles *)HOST((track)->rotation))

#define POSITION(track) ((Vec3f *)HOST((track)->position))

#define OFFSET_A(track) ((Vec3f *)HOST((track)->offset_a))

#define OFFSET_B(track) ((Vec3f *)HOST((track)->offset_b))

#define TARGET(track) ((Vec3f *)HOST((track)->target))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the
 * track is the retail-layout state at +0x20 of a 0x214-byte basic-camera pool entry
 * (ship_camera_blocks_allocate allocates the pool at 0x80 * 0x214 bytes and points the camera
 * manager's frame slots at entry +0x1C8, the track's eye at +0x1A8; ship_camera_slot_setup writes
 * its parameters at retail offsets). The decomp declared its five reference words
 * (+0x154..+0x164: rotation, position, two offsets, target) as 8-byte pointers,
 * which moved `initialized` and every later field 0x18 bytes, past the 0x214 entry
 * into the next one, and off the frame slot. They are 32-bit words that ship_camera_track_store_references
 * stores as guest addresses (its override), read through HOST() here.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Builds the track's look-at point from the position and rotated offsets, blends it
 * toward the target and with the last frame, tracks the rotation and aim deltas,
 * swings the orbit angles by mode (0: rotation, 1: aim), places the eye at the orbit
 * distance (blended by the eye rate) and records the new and previous position, eye
 * and eye rotation.
 */

static inline s32 WrapAngle(s32 angle) {
    angle &= 0xFFFF;
    if (angle >= 0x8000) {
        angle = -(0x10000 - angle);
    }
    return angle;
}

/* Camera tracking update. rotateX/rotateY and aimX/aimY are assigned only
 * when track->initialized is nonzero, but modes 0 and 1 read them without
 * that guard: recovered retail undefined behaviour, kept
 * without a default initialiser. track->target is dereferenced for the aim
 * vector without the null test used for the blend above. */
void ship_camera_track_update(CameraTrack *track) {
    Vec3f transformed;
    Vec3f offset;
    ShipBlendThreeAnglesAngles eyeRotation;
    ShipBlendThreeAnglesAngles aim;
    Vec3f toTarget;
    f32 x;
    f32 y;
    f32 z;
    f32 rotateX;
    f32 rotateY;
    f32 aimX;
    f32 aimY;
    f32 positionRate;
    f32 angleRate;
    f32 eyeRate;
    f32 targetRate;
    f32 eyeX;
    f32 eyeY;
    f32 eyeZ;
    s32 angleZ;
    s32 angleY;
    s32 angleX;
    s32 aimAngleZ;
    s32 aimAngleY;
    s32 aimAngleX;
    s32 deltaY;
    s32 deltaX;

    positionRate = track->position_rate / 100.0f;
    angleRate = track->angle_rate / 100.0f;
    eyeRate = track->eye_rate / 100.0f;
    targetRate = track->target_rate / 100.0f;
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();

    x = POSITION(track)->x;
    y = POSITION(track)->y;
    z = POSITION(track)->z;
    offset.x = track->offset_x;
    offset.y = track->offset_y;
    offset.z = track->offset_z;
    if (track->offset_a != 0) {
        offset.x += OFFSET_A(track)->x;
        offset.y += OFFSET_A(track)->y;
        offset.z += OFFSET_A(track)->z;
    }
    if (track->offset_b != 0) {
        offset.x += OFFSET_B(track)->x;
        offset.y += OFFSET_B(track)->y;
        offset.z += OFFSET_B(track)->z;
    }
    ((void (*)(s32))render_matrix_set_identity)(0);
    render_matrix_rotate_yxz(0, ROTATION(track)->x, ROTATION(track)->y, ROTATION(track)->z);
    ((void (*)(s32, Vec3f *, Vec3f *))render_matrix_transform_point)(0, &offset, &transformed);
    x += transformed.x;
    y += transformed.y;
    z += transformed.z;

    if (track->target != 0 && targetRate != 0.0f) {
        x = targetRate * (TARGET(track)->x - x) + x;
        y = targetRate * (TARGET(track)->y - y) + y;
        z = targetRate * (TARGET(track)->z - z) + z;
    }

    if (track->initialized != 0 && positionRate != 0.0) {
        if (positionRate == 1.0) {
            x = track->last_position.x;
            y = track->last_position.y;
            z = track->last_position.z;
        } else {
            x = (1.0 - positionRate) * (x - track->last_position.x) + track->last_position.x;
            y = (1.0 - positionRate) * (y - track->last_position.y) + track->last_position.y;
            z = (1.0 - positionRate) * (z - track->last_position.z) + track->last_position.z;
        }
    }
    track->last_position.x = x;
    track->last_position.y = y;
    track->last_position.z = z;

    angleX = ROTATION(track)->x & 0xFFFF;
    if (angleX >= 0x8000) {
        angleX = -(0x10000 - angleX);
    }
    angleY = ROTATION(track)->y & 0xFFFF;
    if (angleY >= 0x8000) {
        angleY = -(0x10000 - angleY);
    }
    angleZ = ROTATION(track)->z & 0xFFFF;
    if (angleZ >= 0x8000) {
        angleZ = -(0x10000 - angleZ);
    }
    if (track->initialized != 0) {
        deltaX = angleX - track->last_rotation.x;
        deltaY = angleY - track->last_rotation.y;
        deltaX = WrapAngle(deltaX);
        deltaY = WrapAngle(deltaY);
        rotateX = deltaX;
        rotateY = deltaY;
    }
    track->last_rotation.x = angleX;
    track->last_rotation.y = angleY;
    track->last_rotation.z = angleZ;

    toTarget.x = TARGET(track)->x;
    toTarget.y = TARGET(track)->y;
    toTarget.z = TARGET(track)->z;
    toTarget.x -= POSITION(track)->x;
    toTarget.y -= POSITION(track)->y;
    toTarget.z -= POSITION(track)->z;
    direction_to_masked_rotation(&aim, &toTarget);
    aimAngleX = aim.x & 0xFFFF;
    if (aimAngleX >= 0x8000) {
        aimAngleX = -(0x10000 - aimAngleX);
    }
    aimAngleY = aim.y & 0xFFFF;
    if (aimAngleY >= 0x8000) {
        aimAngleY = -(0x10000 - aimAngleY);
    }
    aimAngleZ = aim.z & 0xFFFF;
    if (aimAngleZ >= 0x8000) {
        aimAngleZ = -(0x10000 - aimAngleZ);
    }
    if (track->initialized != 0) {
        deltaX = aimAngleX - track->last_aim.x;
        deltaY = aimAngleY - track->last_aim.y;
        aimX = WrapAngle(deltaX);
        aimY = WrapAngle(deltaY);
    }
    track->last_aim.x = aimAngleX;
    track->last_aim.y = aimAngleY;
    track->last_aim.z = aimAngleZ;

    if (eyeRate) {
        angleRate = angleRate * (1.0 - eyeRate / 100.0f);
    }

    {
        ShipBlendThreeAnglesAngles rotation = { 0, 0, 0 };
        Vec3f forward;
        Vec3f eyeOut;
        Vec3f look;

        switch (track->mode) {
        case 0:
            rotation.x = angleX;
            rotation.y = angleY;
            rotation.z = angleZ;
            track->angle_x -= 360.0f * (f32)((1.0 - angleRate) * rotateX) / 65536.0f;
            track->angle_y -= 360.0f * (f32)((1.0 - angleRate) * rotateY) / 65536.0f;
            rotation.x = angleX + (s32)(65536.0f * track->angle_x / 360.0f);
            rotation.y = angleY + (s32)(65536.0f * track->angle_y / 360.0f);
            break;
        case 1:
            rotation.x = aimAngleX;
            rotation.y = aimAngleY;
            rotation.z = aimAngleZ;
            track->angle_x -= 360.0f * (f32)((1.0 - angleRate) * aimX) / 65536.0f;
            track->angle_y -= 360.0f * (f32)((1.0 - angleRate) * aimY) / 65536.0f;
            rotation.x = aimAngleX + (s32)(65536.0f * track->angle_x / 360.0f);
            rotation.y = aimAngleY + (s32)(65536.0f * track->angle_y / 360.0f);
            break;
        }

        ((void (*)(s32))render_matrix_set_identity)(0);
        ((void (*)(s32, f32, f32, f32))render_matrix_translate)(0, x, y, z);
        render_matrix_rotate_yxz(0, rotation.x, rotation.y, 0);
        if (eyeRate < 1.0) {
            forward.x = 0.0f;
            forward.y = 0.0f;
            forward.z = track->distance;
            ((void (*)(s32, Vec3f *, Vec3f *))render_matrix_transform_point)(0, &forward, &eyeOut);
            if (track->initialized != 0 && eyeRate != 0.0) {
                eyeX = (1.0 - eyeRate) * (eyeOut.x - track->last_eye.x) + track->last_eye.x;
                eyeY = (1.0 - eyeRate) * (eyeOut.y - track->last_eye.y) + track->last_eye.y;
                eyeZ = (1.0 - eyeRate) * (eyeOut.z - track->last_eye.z) + track->last_eye.z;
            } else {
                eyeX = eyeOut.x;
                eyeY = eyeOut.y;
                eyeZ = eyeOut.z;
            }
            track->last_eye.x = eyeX;
            track->last_eye.y = eyeY;
            track->last_eye.z = eyeZ;
        } else {
            eyeX = track->last_eye.x;
            eyeY = track->last_eye.y;
            eyeZ = track->last_eye.z;
        }
        eyeY += track->eye_height;
        look.x = x - eyeX;
        look.y = y - eyeY;
        look.z = z - eyeZ;
        direction_to_masked_rotation(&eyeRotation, &look);

        track->previous_position.x = track->current_position.x;
        track->previous_position.y = track->current_position.y;
        track->previous_position.z = track->current_position.z;
        track->current_position.x = x;
        track->current_position.y = y;
        track->current_position.z = z;
        track->previous_eye.x = track->eye.x;
        track->previous_eye.y = track->eye.y;
        track->previous_eye.z = track->eye.z;
        track->eye.x = eyeX;
        track->eye.y = eyeY;
        track->eye.z = eyeZ;
        track->previous_eye_rotation.x = track->eye_rotation.x;
        track->previous_eye_rotation.y = track->eye_rotation.y;
        track->previous_eye_rotation.z = track->eye_rotation.z;
        track->eye_rotation.x = eyeRotation.x;
        track->eye_rotation.y = eyeRotation.y;
        track->eye_rotation.z = eyeRotation.z;
        track->value_1C0 = track->value_60;
        track->initialized = 1;
        render_matrix_pop();
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8015205C: clear the input state and set its limit table --- */

/*
 * ship_input_limits_init: clear the input state and set its limit table.
 *
 * Game: clears 0x1F4 bytes and writes the movement and angle limits.
 * In: the state.
 * Out: none.
 * Side effects: writes the state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_input_limits_init(ShipInputLimitsInitState *state) {
    memset(state, 0, 0x1F4);
    state->field_00 = 0;
    state->field_34 = 0.0f;
    state->field_38 = 0.0f;
    state->field_3C = 0.0f;
    state->field_40 = 0.0f;
    state->field_44 = 0.0f;
    state->field_48 = 0.0f;
    state->field_4C = -30.0f;
    state->field_50 = 0.0f;
    state->field_54 = 100.0f;
    state->field_58 = 0.0f;
    state->field_5C = 0.0f;
    state->field_60 = 60.0f;
    state->field_64 = 0.0f;
    state->field_68 = 0.0f;
    state->field_6C = 0.0f;
    state->field_70 = 0.0f;
    state->field_74 = 0.0f;
    state->field_78 = 0.0f;
    state->field_7C = 0.0f;
    state->field_80 = 0.0f;
    state->field_84 = 1.0f;
    state->field_88 = 0.0f;
    state->field_8C = 0.0f;
    state->field_90 = 1.0f;
    state->field_94 = -1000.0f;
    state->field_C4 = 1000.0f;
    state->field_98 = -1000.0f;
    state->field_C8 = 1000.0f;
    state->field_9C = -1000.0f;
    state->field_CC = 1000.0f;
    state->field_A0 = -1000.0f;
    state->field_D0 = 1000.0f;
    state->field_A4 = 0.0f;
    state->field_D4 = 100.0f;
    state->field_A8 = 0.0f;
    state->field_D8 = 100.0f;
    state->field_AC = -85.0f;
    state->field_DC = 85.0f;
    state->field_B0 = -3600.0f;
    state->field_E0 = 3600.0f;
    state->field_B4 = 20.0f;
    state->field_E4 = 8000.0f;
    state->field_B8 = 0.0f;
    state->field_E8 = 100.0f;
    state->field_BC = -1000.0f;
    state->field_EC = 1000.0f;
    state->field_C0 = 2.0f;
    state->field_F0 = 100.0f;
    state->field_F4 = -10.0f;
    state->field_124 = 10.0f;
    state->field_F8 = -10.0f;
    state->field_128 = 10.0f;
    state->field_FC = -10.0f;
    state->field_12C = 10.0f;
    state->field_100 = -10.0f;
    state->field_130 = 10.0f;
    state->field_104 = -50.0f;
    state->field_134 = 50.0f;
    state->field_108 = -50.0f;
    state->field_138 = 50.0f;
    state->field_10C = -2.0f;
    state->field_13C = 2.0f;
    state->field_110 = -4.0f;
    state->field_140 = 4.0f;
    state->field_114 = 0.91f;
    state->field_144 = 1.1f;
    state->field_118 = -50.0f;
    state->field_148 = 50.0f;
    state->field_11C = -4.0f;
    state->field_14C = 4.0f;
    state->field_120 = 0.91f;
    state->field_150 = 1.1f;
}

/* --- 0x80152284: start a mode-1 effect slot's deferred effect --- */

static inline s32 start_effect(s32 kind, s32 position, s32 depth, void *owner, s32 limit)
{
    s32 handle;

    handle = ship_sound_event_post(7, kind, limit, 0);
    positional_emitter_start(handle, (ship_actor_effect_rows[kind].offset_00 + 0x1C) + position, ship_actor_effect_rows[kind].kind_04, owner, 0.0f,
                0.0f, 0.0f, (f32)depth * (f32)ship_actor_effect_rows[kind].scale_02 / 1000.0f);
    ship_combination_queue_add(ship_actor_effect_rows[kind].first_06, ship_actor_effect_rows[kind].second_08);
    return handle;
}

/*
 * ship_effect_slot_start_deferred: start a mode-1 effect slot's deferred effect.
 *
 * Game: when pending and ready stops the slot's effect and starts the stored one.
 * In: the slot.
 * Out: none.
 * Side effects: starts an effect.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_effect_slot_start_deferred(EffectSlot *slot)
{
    if (slot->mode_04 != 1) {
        return;
    }
    if (slot->pending_18 == 0) {
        return;
    }
    if (slot->ready_1C == 0) {
        return;
    }
    ship_effect_slot_stop_sound(slot->handle_24);
    slot->handle_24 = start_effect(slot->kind_0C, slot->position_10, slot->depth_14, slot->owner_08, 0xF);
    slot->active_20 = 1;
    slot->pending_18 = 0;
}

/* --- 0x801523A4: enable or disable an effect slot --- */

/*
 * ship_effect_slot_enable: enable or disable an effect slot.
 *
 * Game: mode 0 starts or stops the effect at once; mode 1 stores the request for ship_effect_slot_start_deferred.
 * In: slot, enable, kind, position, depth.
 * Out: the handle.
 * Side effects: may start an effect.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s32 ship_effect_slot_enable(EffectSlot *slot, s32 enable, s32 kind, s32 position, s32 depth)
{
    s32 handle;

    handle = 0;
    if (slot->mode_04 == 0) {
        if (enable) {
            if (slot->active_20 == 0) {
                handle = start_effect(kind, position, depth, slot->owner_08, 0);
                slot->active_20 = 1;
                slot->handle_24 = handle;
            }
        } else {
            slot->active_20 = 0;
            ship_effect_slot_stop_sound(slot->handle_24);
        }
    }
    if (slot->mode_04 == 1) {
        if (enable) {
            if (slot->active_20 == 0) {
                slot->kind_0C = kind;
                slot->position_10 = position;
                slot->depth_14 = depth;
                slot->ready_1C = 1;
                slot->active_20 = 0;
            }
        } else {
            slot->kind_0C = 0;
            slot->position_10 = 0;
            slot->depth_14 = 0;
            slot->ready_1C = 0;
            slot->active_20 = 0;
            ship_effect_slot_stop_sound(slot->handle_24);
        }
        slot->pending_18 = 0;
    }
    return handle;
}

/* --- 0x80152538: route owner effect slot --- */

/*
 * Departure from the decomp: the
 * slot is the route owner's effect (route_owner.h, retail +0x604, 0x28 bytes). The
 * decomp's view declared three pointers then seven words, which the host compiles to
 * 0x38 bytes, so its memset ran 0x10 bytes past the end of the retail-sized owner, and
 * the slot's mode and owner landed at +0x08/+0x10 where ship_effect_slot_start_deferred and ship_effect_slot_enable read
 * +0x04/+0x08. The override clears sizeof(SkiesRouteEffect) and stores the index, mode
 * and owner task in the shared slot. Its only caller, ship_route_owner_register, passes an index, the
 * u32 from ship_resource_name_prefix_class and the owner's resource task, so the parameters take those
 * types instead of three pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010 (private payloads).
 *
 * Clears the slot and stores the index, the mode and the owner task.
 */

/*
 * ship_route_owner_effect_slot: sets up a route owner's effect slot.
 *
 * Game: part of the paired route owners of ship_route_owners_init (inferred to be the ship battles' owners
 *   from the ship offsets they keep, src/game/include/route_owner.h).
 * In: state (the owner's 0x28-byte effect slot, retail +0x604), index, value (the u32 from
 *   ship_resource_name_prefix_class), resource (the owner's resource task); its only caller is ship_route_owner_register.
 * Out: nothing.
 * Side effects: clears the slot and stores the index, mode and owner task.
 * Confirmed: read from code; with the decomp's view it cleared 0x38 bytes and ran past the owner;
 *   fixed with the route owner header (PR #40 follow-ups, the development notes).
 */
void ship_route_owner_effect_slot(SkiesRouteEffect *state, s32 index, u32 value, void *resource) {
    memset(state, 0, sizeof(SkiesRouteEffect));
    state->index = index;
    state->mode = value;
    state->owner = resource;
}

/* --- 0x8015259C: initialise a gun display control --- */

/*
 * Departure from the decomp: the
 * control is the 0x70-byte block ship_selector_create_work_slot allocates, which every unit reads at its
 * retail offsets (display_control.h). The decomp declared the five words `void *`
 * behind retail padding, so the host put them at +0x38/+0x48/+0x60/+0x70/+0x88, past
 * the 0x70 bytes it clears and the caller allocated. The four id ranges are ints
 * (ship_id_range_reserve_30 returns `int`) and the emitter state is stored as its guest address.
 * Port rule: preserve retail ABI and data assumptions; "Recovered 2026-09-27 (batch 11)" (ship_cannon_display_init); decision 0008.
 *
 * Clears the control, reserves four 30-id ranges (+0x3C, +0x34, +0x50, +0x58, in
 * that order) and attaches a fresh 0x54-byte emitter state at +0x6C.
 */

void ship_gun_display_init(SkiesDisplayControl *self) {
    memset(self, 0, 0x70);
    self->handle_b_3c = ship_id_range_reserve_30();
    self->handle_a_34 = ship_id_range_reserve_30();
    self->handle_c_50 = ship_id_range_reserve_30();
    self->handle_d_58 = ship_id_range_reserve_30();
    self->state_6c = GUEST(ship_emitter_allocate());
}

/* --- 0x801525F8: post a gun display control's sound to its bound actor --- */

#define INNER(self) ((ShipGunDisplayPostSoundInner *)((SkiesTask *)HOST((self)->object_28))->slots[0])

/*
 * Departure from the decomp: the control keeps its retail layout (display_control.h). The decomp
 * declared the bound task (+0x28) and the counter block (+0x68) as 8-byte pointers, so
 * the host read +0x48/+0x50 at +0x4C/+0x54 and the counters at +0x70, past the 0x70
 * block, where ship_cannon_display_fire read +0x50/+0x58; the two words are guest addresses here.
 * The bound object is a task: its actor (slot 0) is at host +0x28 (task.h), and the
 * actor (a 0x270-byte payload) keeps its retail layout.
 * Port rule: preserve retail ABI and data assumptions; decision 0008; decision 0009 (task header and actor layout).
 *
 * When the control is active, stores the position, the row index, the enable bytes,
 * the +0x48 and +0x00 values and the +0x34/+0x50 ids in the bound actor's sound
 * fields (+0x38.., +0x1EC.., +0x22C/+0x22E), then bumps the row's counter in the
 * counter block (row stride 0x1C, word +0x2C).
 */

void ship_gun_display_post_sound(SkiesDisplayControl *self, f32 x, f32 y, f32 z)
{
    u8 *counter;
    s32 offset;
    s32 count;

    if (self->active_2c == 0) {
        return;
    }

    INNER(self)->position_x = x;
    INNER(self)->position_y = y;
    INNER(self)->position_z = z;
    INNER(self)->enabled_1EC = 1;
    INNER(self)->index_1ED = self->mode_08;
    INNER(self)->enabled_1EE = 1;
    INNER(self)->clear_1EF = 0;
    INNER(self)->value_1F0 = self->resource_c_48;
    INNER(self)->value_1F1 = self->value_00;
    INNER(self)->value_22C = self->handle_a_34;
    INNER(self)->value_22E = self->handle_c_50;

    offset = self->mode_08 * 0x1C;
    counter = (u8 *)HOST(self->counters_68) + offset;
    count = *(s32 *)(counter + 0x2C);
    *(s32 *)(counter + 0x2C) = count + 1;
}

/* --- 0x801526C4: run the display worker with one fixed preset --- */

/*
 * ship_display_worker_preset: run the display worker with one fixed preset.
 *
 * Game: forwards two caller values to the 12-argument worker.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: as the worker.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_display_worker_preset(s32 object, s32 first, s32 second)
{
    ((void (*)(s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32))ship_effect_slot_bind)(object, 0, 1, first, 0, second,
                0, 0x891C, 0x76C0, 0, 0, 0);
}

/* --- 0x8015271C: release a display control's emitter state --- */

/*
 * Departure from the decomp: the control keeps its retail layout (display_control.h). The decomp read
 * its `void *handle_6C` behind a 0x6C-byte pad, which the host aligned to +0x70, past
 * the 0x70 block, where ship_gun_display_init kept nothing and ship_cannon_display_fire kept its counters;
 * the state is the guest address at retail +0x6C here.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Frees the emitter state (ship_emitter_free) if there is one and clears the slot.
 */

void ship_display_control_release_emitter(SkiesDisplayControl *owner) {
    if (owner->state_6c != 0) {
        ship_emitter_free(HOST(owner->state_6c));
        owner->state_6c = 0;
    }
}

/* --- 0x8015275C: pose a cannon display control's effect and run its emitter --- */

#define SHIP_CANNON_DISPLAY_POSE_MODEL(self) ((ShipCannonDisplayPoseModel *)((SkiesTask *)HOST((self)->entry_b_44))->slots[0])

/*
 * Departure from the decomp: the control keeps its retail layout (display_control.h). The
 * decomp declared the effect task (+0x44) and the emitter state (+0x6C) as 8-byte
 * pointers behind retail padding, so the host read them at +0x48 and +0x78, the second
 * past the 0x70 block; both are guest addresses here. The effect is a task: its actor
 * (slot 0) is at host +0x28 (task.h), and the actor (a 0x270-byte payload) keeps its
 * retail layout.
 * Port rule: preserve retail ABI and data assumptions; decision 0008; decision 0009 (task header and actor layout).
 *
 * Transforms the control's source position by `matrix` into +0x18; with an effect,
 * moves its actor there and turns it along the matrix's negated forward axis
 * (direction_to_masked_rotation). Runs the emitter (ship_display_control_run_emitter) while it is active.
 */

void ship_cannon_display_pose(SkiesDisplayControl *self, void *matrix) {
    SkiesRouteVec3 in = ship_cannon_pose_point;
    SkiesRouteVec3 out = ship_cannon_pose_zero;
    Rotation3 rotation;
    Matrix34 localMatrix;

    render_matrix_transform_point(matrix, &self->source_0c, &self->input_18);
    if (self->entry_b_44 != 0) {
        SHIP_CANNON_DISPLAY_POSE_MODEL(self)->position.x = self->input_18.x;
        SHIP_CANNON_DISPLAY_POSE_MODEL(self)->position.y = self->input_18.y;
        SHIP_CANNON_DISPLAY_POSE_MODEL(self)->position.z = self->input_18.z;

        render_matrix_copy(&localMatrix, matrix);
        render_matrix_clear_translation(&localMatrix.m[0][0]);
        render_matrix_transform_point(&localMatrix, &in, &out);

        out.x = -out.x;
        out.y = -out.y;
        out.z = -out.z;
        direction_to_masked_rotation(&rotation.x, &out);
        SHIP_CANNON_DISPLAY_POSE_MODEL(self)->rotation.x = rotation.x;
        SHIP_CANNON_DISPLAY_POSE_MODEL(self)->rotation.y = rotation.y;
        SHIP_CANNON_DISPLAY_POSE_MODEL(self)->rotation.z = rotation.z;
    }

    if (((SkiesEmitterState *)HOST(self->state_6c))->active_00 != 0) {
        ship_display_control_run_emitter((SkiesEmitterState *)HOST(self->state_6c));
    }
}

/* --- 0x801528AC: fire a cannon display control: pose and arm its bound actor and emitter --- */

#define SHIP_CANNON_DISPLAY_FIRE_MODEL(self) ((ShipCannonDisplayFireModel *)((SkiesTask *)HOST((self)->object_28))->slots[0])

/*
 * Departure from the decomp: the control keeps its retail layout
 * (display_control.h). The decomp declared the bound task (+0x28), the effect task
 * (+0x44), the counter block (+0x68) and the emitter state (+0x6C) as 8-byte pointers
 * behind retail padding, so the host read the effect at +0x48, +0x48/+0x50/+0x58 at
 * +0x50/+0x58/+0x60 and the counters and state at +0x70/+0x78, past the 0x70 block;
 * they are guest addresses at their retail offsets here. The bound object is a task:
 * its actor (slot 0) is at host +0x28 (task.h), and the actor (a 0x270-byte payload)
 * keeps its retail layout. ship_emitter_arm is declared with its definition's three
 * parameters; the decomp passed `value` as a fourth that the callee never reads.
 * Port rule: preserve retail ABI and data assumptions; decision 0008; decision 0009 (task header and actor layout).
 *
 * With an effect, raises the +0x3C sound (script_request_queue_tag1) and sets the timer to 0xB4.
 * Transforms the source position by `matrix`; when active, moves and turns the bound
 * actor, stores its sound fields (the +0x58 id when `enabled`, else +0x50), arms the
 * emitter with the pose (ship_emitter_arm) and bumps the row's counter.
 */

void ship_cannon_display_fire(SkiesDisplayControl *self, void *matrix, s32 value, s32 enabled) {
    Vec3f in = ship_cannon_fire_point;
    Vec3f out = ship_cannon_fire_zero;
    ShipBlendThreeAnglesAngles rotation;
    ShipCannonDisplayFireMatrix34 localMatrix;

    if (self->entry_b_44 != 0) {
        script_request_queue_tag1(self->handle_b_3c);
        self->timer_40 = 0xB4;
    }

    render_matrix_transform_point(matrix, &self->source_0c, &self->input_18);
    if (self->active_2c != 0) {
        SHIP_CANNON_DISPLAY_FIRE_MODEL(self)->position.x = self->input_18.x;
        SHIP_CANNON_DISPLAY_FIRE_MODEL(self)->position.y = self->input_18.y;
        SHIP_CANNON_DISPLAY_FIRE_MODEL(self)->position.z = self->input_18.z;

        render_matrix_copy(&localMatrix, matrix);
        render_matrix_clear_translation(&localMatrix.m[0][0]);
        render_matrix_transform_point(&localMatrix, &in, &out);

        out.x = -out.x;
        out.y = -out.y;
        out.z = -out.z;
        direction_to_masked_rotation(&rotation.x, &out);
        SHIP_CANNON_DISPLAY_FIRE_MODEL(self)->rotation.x = rotation.x;
        SHIP_CANNON_DISPLAY_FIRE_MODEL(self)->rotation.y = rotation.y;
        SHIP_CANNON_DISPLAY_FIRE_MODEL(self)->rotation.z = rotation.z;
        SHIP_CANNON_DISPLAY_FIRE_MODEL(self)->enabled_1EC = 1;
        SHIP_CANNON_DISPLAY_FIRE_MODEL(self)->index_1ED = self->mode_08;
        SHIP_CANNON_DISPLAY_FIRE_MODEL(self)->enabled_1EE = 0;
        SHIP_CANNON_DISPLAY_FIRE_MODEL(self)->clear_1EF = 0;
        SHIP_CANNON_DISPLAY_FIRE_MODEL(self)->value_1F0 = self->resource_c_48;
        SHIP_CANNON_DISPLAY_FIRE_MODEL(self)->value_1F1 = self->value_00;
        SHIP_CANNON_DISPLAY_FIRE_MODEL(self)->value_22C = self->handle_a_34;
        if (enabled != 0) {
            SHIP_CANNON_DISPLAY_FIRE_MODEL(self)->value_22E = self->handle_d_58;
            SHIP_CANNON_DISPLAY_FIRE_MODEL(self)->enabled_230 = 1;
        } else {
            SHIP_CANNON_DISPLAY_FIRE_MODEL(self)->value_22E = self->handle_c_50;
            SHIP_CANNON_DISPLAY_FIRE_MODEL(self)->enabled_230 = 0;
        }

        ship_emitter_arm((SkiesEmitterState *)HOST(self->state_6c), &self->input_18, &rotation.x);
        {
            u8 *counter;
            s32 offset;
            s32 count;

            offset = self->mode_08 * 0x1C;
            counter = (u8 *)HOST(self->counters_68) + offset;
            count = *(s32 *)(counter + 0x2C);
            *(s32 *)(counter + 0x2C) = count + 1;
        }
    }
}

/* --- 0x80152AFC: reset a cannon display control's emitter and its bound actor's sound flags --- */

/*
 * Departure from the decomp: the control keeps its retail layout
 * (display_control.h), so the emitter state (+0x6C) and the bound task (+0x28) are
 * guest addresses; the decomp read them as 8-byte pointers at those raw offsets,
 * where the host views of ship_effect_slot_bind and ship_cannon_display_init kept other words. The bound
 * object is a task: its actor (slot 0) is at host +0x28 (task.h), not the raw +0x24
 * the decomp read (unused_24 and half of slot 0); the actor keeps its retail layout.
 * Port rule: preserve retail ABI and data assumptions; decision 0008; decision 0009 (task header and actor layout).
 *
 * Clears the emitter state (ship_state_header_clear) if there is one; with a bound task, clears
 * its actor's bytes +0x1EC and +0x1EF.
 */

void ship_cannon_display_reset(SkiesDisplayControl *owner)
{
    void *resource = HOST(owner->state_6c);

    if (resource != 0) {
        ship_state_header_clear(resource);
    }

    if (owner->object_28 != 0) {
        ((u8 *)((SkiesTask *)HOST(owner->object_28))->slots[0])[0x1EC] = 0;
        ((u8 *)((SkiesTask *)HOST(owner->object_28))->slots[0])[0x1EF] = 0;
    }
}

/* --- 0x80152B58: bind a ship-battle effect slot to its resources and ship --- */

#define OBJECT(self) ((ShipEffectSlotBindObject *)HOST((self)->object_28))

#define RECORD(self) ((ShipEffectSlotBindAnimation *)HOST(OBJECT(self)->model_024->animation_1C8))

/*
 * Departure from the decomp: the ship (a 0x270-byte actor payload, slot 0 of the task
 * field_index_spawned_object returns) keeps its retail layout, so its field record slot (+0x1C8)
 * holds a guest address (guest.h), read through HOST() before the record's retail
 * +0x44 position is taken. The task's slot 0 is at host +0x28, as the host header
 * (task.h) has it. The effect slot is a display control at retail layout
 * (display_control.h): the decomp's 8-byte pointers moved every word from +0x28 on
 * (the emitter state to host +0x88 of a 0x70 block that ship_cannon_display_reset reads at +0x6C),
 * so the bound task, the effect tasks, the counter block and the emitter state are
 * guest addresses at their retail offsets here. The counter block (`value_3`) is
 * already the guest address of an aux block (a ship actor's +0x1E4 slot), so it is
 * stored as it comes. ship_display_control_configure_emitter takes the output and the bound task as pointers
 * (its override). The route owners route_owners have one host layout
 * (route_owner.h): the decomp's view read the secondary work block at +0x10, which the
 * host keeps at owner->secondary (host +0x20); the override reads that instead.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout); Decision 0010
 * (private payloads).
 */

void ship_effect_slot_bind(SkiesDisplayControl *self, s32 value, s32 value_2,
                  s32 value_3, s32 mode, s32 resource_object,
                  s32 resource_b, s32 resource_a, s32 resource_c,
                  s32 resource_d, s32 resource_e, s32 unused)
{
    self->value_00 = value_2;
    self->counters_68 = (GuestPtr)value_3;
    self->value_04 = value;
    self->mode_08 = mode;
    self->resource_c_48 = resource_e;

    if (resource_b != 0) {
        if (field_index_spawned_object(resource_b) == 0) {
            ship_resource_hook_missing_empty(resource_b);
            self->entry_b_44 = 0;
            resource_b = 0x2774;
        }
        if (self->resource_b_38 != resource_b) {
            if (self->resource_b_38 != 0) {
                sync_sequence_destroy(self->handle_b_3c);
            }
            self->resource_b_38 = resource_b;
            self->entry_b_44 = GUEST(effect_manager_copy(resource_b, self->handle_b_3c));
        }
    }

    self->entry_a_5c = 0;
    if (resource_a != 0) {
        if (field_index_spawned_object(resource_a) == 0) {
            ship_resource_hook_missing_empty(resource_a);
            self->entry_a_5c = 0;
        } else if (self->resource_a_30 != resource_a) {
            if (self->resource_a_30 != 0) {
                sync_sequence_destroy(self->handle_a_34);
            }
            self->resource_a_30 = resource_a;
            self->entry_a_5c = GUEST(effect_manager_copy(resource_a, self->handle_a_34));
        }
    }

    self->entry_c_60 = 0;
    if (resource_c != 0) {
        if (field_index_spawned_object(resource_c) == 0) {
            ship_resource_hook_missing_empty(resource_c);
            self->entry_c_60 = 0;
        } else if (self->resource_d_4c != resource_c) {
            if (self->resource_d_4c != 0) {
                sync_sequence_destroy(self->handle_c_50);
            }
            self->resource_d_4c = resource_c;
            self->entry_c_60 = GUEST(effect_manager_copy(resource_c, self->handle_c_50));
        }
    }

    self->entry_d_64 = 0;
    if (resource_d != 0) {
        if (field_index_spawned_object(resource_d) == 0) {
            ship_resource_hook_missing_empty(resource_d);
            self->entry_d_64 = 0;
        } else if (self->resource_e_54 != resource_d) {
            if (self->resource_e_54 != 0) {
                sync_sequence_destroy(self->handle_d_58);
            }
            self->resource_e_54 = resource_d;
            self->entry_d_64 = GUEST(effect_manager_copy(resource_d, self->handle_d_58));
        }
    }

    if (resource_object != 0) {
        void *resource_handle = field_index_spawned_object(resource_object);

        if (resource_handle == 0) {
            ship_resource_hook_missing_empty(resource_object);
            self->object_28 = 0;
            self->source_0c.x = 0.0f;
            self->source_0c.y = 0.0f;
            self->source_0c.z = 0.05f;
        } else {
            self->resource_24 = resource_object;
            self->object_28 = GUEST(resource_handle);
            OBJECT(self)->model_024->value_1E4 = value_3;
            if (OBJECT(self)->model_024->enabled_1F2 != 0) {
                ship_resource_hook_loaded_empty(resource_object);
            }
            OBJECT(self)->model_024->enabled_1F2 = 1;
        }
    }

    if (mode < 2) {
        if (self->entry_a_5c != 0 && self->entry_c_60 != 0 &&
            self->object_28 != 0) {
            self->active_2c = 1;
        }
    } else if (mode == 3) {
        if (self->entry_c_60 != 0 && self->object_28 != 0) {
            self->active_2c = 1;
        }
    }

    if (self->state_6c != 0 && self->active_2c != 0) {
        ship_display_control_configure_emitter((SkiesEmitterState *)HOST(self->state_6c),
                    (u8 *)route_owners[value_2]->secondary + 0x18,
                    mode, resource_c, resource_d, value_3,
                    OBJECT(self));
    }

    if (self->object_28 != 0) {
        self->source_0c.x = RECORD(self)->x_044;
        self->source_0c.y = RECORD(self)->y_048;
        self->source_0c.z = (f32)(0.05 +
                             RECORD(self)->z_04C);
    } else {
        self->source_0c.x = 0.0f;
        self->source_0c.y = 0.0f;
        self->source_0c.z = 0.05f;
    }
}

/* --- 0x80152EE8: set word +0x48 of a cannon display control --- */

/* Sets word +0x48 of a cannon display control (ship_gun_turret_task passes `enabled`). */
/*
 * ship_cannon_display_set_enabled: set word +0x48 of a cannon display control.
 *
 * Game: ship_gun_turret_task calls it on both controls with the enabled value.
 * In: control, value.
 * Out: none.
 * Side effects: writes the control.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_cannon_display_set_enabled(int *control, int enabled) {
    control[0x12] = enabled;
}

/* --- 0x80152EF0: initialise a cannon display control --- */

/*
 * Departure from the decomp: the
 * control is one of the 0x70-byte blocks ship_two_cannon_attack_task and ship_gun_turret_task embed in their
 * work objects, which every unit reads at its retail offsets (display_control.h). The
 * decomp declared the five words `void *` behind retail padding, so the host put them
 * at +0x38/+0x48/+0x60/+0x70/+0x88, past the 0x70 bytes it clears, into the next
 * control. The four id ranges are ints (ship_id_range_reserve_30 returns `int`) and the emitter
 * state is stored as its guest address.
 * Port rule: preserve retail ABI and data assumptions; "Recovered 2026-09-27 (batch 11)" (ship_cannon_display_init); decision 0008.
 *
 * Clears the control, reserves four 30-id ranges (+0x3C, +0x34, +0x50, +0x58, in
 * that order) and attaches a fresh 0x54-byte emitter state at +0x6C.
 */

void ship_cannon_display_init(SkiesDisplayControl *self) {
    memset(self, 0, 0x70);
    self->handle_b_3c = ship_id_range_reserve_30();
    self->handle_a_34 = ship_id_range_reserve_30();
    self->handle_c_50 = ship_id_range_reserve_30();
    self->handle_d_58 = ship_id_range_reserve_30();
    self->state_6c = GUEST(ship_emitter_allocate());
}

/* --- 0x80152F4C: spawn the effect of an impact-spell entry --- */

/*
 * Departure from the decomp: `ship_impact_spell_effects` is a host pointer table into the image (config/retail_data.json), and
 * its 0x14-byte records stay retail .data, whose word 0 is an effect number
 *. The decomp read it as an 8-byte `void *` (upper half the
 * next word) and passed it to ship_numbered_effect_spawn, which takes `s32 number`; the override
 * reads the int, and takes and passes the context and quiet flag as ship_numbered_effect_spawn's
 * definition does.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Spawns entry `index`'s effect (ship_numbered_effect_spawn); -1 is no effect, and an index above
 * 0x18 is reported and falls back to entry 0.
 */

void ship_impact_spell_spawn_effect(int index, void *owner, int side) {
    if (index != -1) {
        if (index > 0x18) {
            /* "impact-spell SE selection error %d" */
            ship_diagnostic_format(ship_impact_spell_se_error, index);
            index = 0;
        }
        ship_numbered_effect_spawn(ship_impact_spell_effects[index]->field0, owner, side);
    }
}

/* --- 0x80152FC4: get an impact spell's PCM file number --- */

/* Returns signed byte +5 of impact-spell entry `index` (the PCM file number
 * later passed to ship_pcm_stream_prepare). Over-range indices use entry 0. */
/*
 * ship_impact_spell_pcm_number: get an impact spell's PCM file number.
 *
 * Game: returns the signed byte +5 of ship_impact_spell_effects[index]; an index above 0x18 is reported and
 *   falls back to entry 0.
 * In: index.
 * Out: the number.
 * Side effects: none.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
int ship_impact_spell_pcm_number(int index) {
    if (index > 0x18) {
        /* "impact-spell EFC selection error %d" */
        ship_diagnostic_format(ship_impact_spell_effect_error, index);
        index = 0;
    }
    return ((ShipImpactSpellPcmNumberEntry * *)&ship_impact_spell_effects)[index]->field5;
}

/* --- 0x80153014: get an impact spell's effect number --- */

/* Returns the effect number (word +0) of impact-spell entry `index`.
 * Over-range indices are reported and use entry 0. */
/*
 * ship_impact_spell_effect_number: get an impact spell's effect number.
 *
 * Game: returns word 0 of ship_impact_spell_effects[index], with the same range report and fallback.
 * In: index.
 * Out: the number.
 * Side effects: none.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
int ship_impact_spell_effect_number(int index) {
    if (index > 0x18) {
        ship_diagnostic_format(ship_impact_spell_effect_error, index);
        index = 0;
    }
    return ship_impact_spell_effects[index]->field0;
}

/* --- 0x80153060: per-frame update of a timed attachment --- */

/* Per-frame update of a timed attachment: counts the timer down, places the
 * attached model at matrix * (0, 0, 0.1) facing back along the matrix's +Z axis,
 * and ends the attachment (script_request_queue) when the timer expires. */
void ship_timed_attachment_update(ShipTimedAttachmentUpdateState *self, void *matrix) {
    /* ship_attachment_offset = (0, 0, 0.1f); ship_attachment_zero = zeros */
    SkiesRouteVec3 in = ship_attachment_offset;
    SkiesRouteVec3 out = ship_attachment_zero;
    Rotation3 rotation;
    Matrix34 localMatrix;
    SkiesTask *entry = self->entry;

    if (entry != 0 && ((ShipTimedAttachmentUpdateModel *)TASK_SLOT0(entry)) != 0 && self->timer != 0) {
        self->timer--;
        if (self->timer == 0) {
            self->entry = 0;
            script_request_queue(self->handle);
        } else {
            render_matrix_transform_point(matrix, &in, &out);
            ((ShipTimedAttachmentUpdateModel *)TASK_SLOT0(self->entry))->posX = out.x;
            ((ShipTimedAttachmentUpdateModel *)TASK_SLOT0(self->entry))->posY = out.y;
            ((ShipTimedAttachmentUpdateModel *)TASK_SLOT0(self->entry))->posZ = out.z;

            render_matrix_copy(&localMatrix, matrix);
            /* copy of the matrix with its translation cleared: rotation only */
            render_matrix_clear_translation(&localMatrix);
            render_matrix_transform_point(&localMatrix, &in, &out);

            out.x = -out.x;
            out.y = -out.y;
            out.z = -out.z;
            direction_to_masked_rotation(&rotation, &out);
            ((ShipTimedAttachmentUpdateModel *)TASK_SLOT0(self->entry))->rotX = rotation.x;
            ((ShipTimedAttachmentUpdateModel *)TASK_SLOT0(self->entry))->rotY = rotation.y;
            ((ShipTimedAttachmentUpdateModel *)TASK_SLOT0(self->entry))->rotZ = rotation.z;
        }
    }
}

/* --- 0x801531DC: attaches the resource for `id` to an attachment sub-state for 120 frames, releasing any previous one --- */

/* Attaches the resource for `id` to an attachment sub-state for 120 frames,
 * releasing any previous one. Returns 0 only when the id does not resolve. */
int ship_attachment_attach_resource(ShipAttachmentAttachResourceState *self, u32 id) {
    void *entry;

    if (id != 0) {
        if (self->entry != 0) {
            script_request_queue(self->handle);
            self->entry = 0;
        }

        entry = field_index_spawned_object(id);
        if (entry != 0) {
            self->entry = entry;
            self->handle = (void *)(__INTPTR_TYPE__)id;
            ((void (*)(void *))script_request_queue_tag1)(self->handle);
            /* 120 frames */
            self->timer = 0x78;
        } else {
            /* empty stub in retail (stripped diagnostic) */
            ship_resource_hook_missing_empty(id);
            return 0;
        }
    }

    return 1;
}

/* --- 0x80153270: end an attachment sub-state's current resource --- */

/*
 * ship_attachment_release: end an attachment sub-state's current resource.
 *
 * Game: if the sub-state holds an entry, queues the script request for its handle
 *   (script_request_queue) and clears the entry. The counterpart of
 *   ship_attachment_attach_resource.
 * In: the sub-state.
 * Out: none.
 * Side effects: queues a request; clears the entry.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void ship_attachment_release(ShipAttachmentAttachResourceState *self) {
    if (self->entry != 0) {
        script_request_queue(self->handle);
        self->entry = 0;
    }
}

/* --- 0x801532B4: construct a 0x24-byte attachment sub-state --- */

/*
 * ship_attachment_init: construct a 0x24-byte attachment sub-state.
 *
 * Game: zeroes the sub-state and clears its 0x20-byte record at +0x10 (ship_record20_clear).
 * In: the sub-state.
 * Out: none.
 * Side effects: writes the sub-state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void ship_attachment_init(void *self) {
    memset(self, 0, 0x24);
    ship_record20_clear((char *)self + 0x10);
}

/* --- 0x801532F0: smode effect spawn --- */

/* Spawns the effect of "smode" entry `index` via ship_numbered_effect_spawn (no range check). */
void ship_smode_effect_spawn(int index, void* second, void* third) {
    ((void (*)(void *, void *, void *))ship_numbered_effect_spawn)(*ship_smode_records[index], second, third);
}

/* --- 0x80153324: read three bytes of an "smode" entry --- */

/*
 * Departure from the decomp: `ship_smode_records` is a host pointer table into the image (config/retail_data.json), and
 * its 0x14-byte records stay retail .data, whose word 0 is an effect number
 *. The decomp declared word 0 `void *`, so the host read the
 * bytes +5, +6 and +0x0A at +9, +0xA and +0xE; the override declares it an int.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Stores the signed bytes +5, +6 and +0x0A of entry `index` in the three outputs. An
 * index above 0x1A is reported ("smode over") but still used.
 */

void ship_smode_read_bytes(int index, int *out5, int *out6, int *outA) {
    if (index > 0x1a) {
        /* "smode over %d"; no clamp or return follows */
        ship_diagnostic_format(ship_smode_error, index);
    }

    *out5 = ((ShipSmodeReadBytesEntry * *)&ship_smode_records)[index]->field5;
    *out6 = ((ShipSmodeReadBytesEntry * *)&ship_smode_records)[index]->field6;
    *outA = ((ShipSmodeReadBytesEntry * *)&ship_smode_records)[index]->fieldA;
}

/* --- 0x801533C4: effect number of an enabled "smode" entry --- */

/*
 * Departure from the decomp: `ship_smode_records` is a host pointer table into the image (config/retail_data.json),
 * and its 0x14-byte records stay retail .data, whose word 0 is an effect number
 *. The decomp declared word 0 `void *`, so the host read the
 * enable byte (+4) at +8 and the number as 8 bytes; the override reads the int and
 * returns it as one, as its caller ship_record_update_from_input declares.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Returns entry `index`'s effect number when its byte +4 is set, else 0. An index
 * above 0x1A is reported ("smode over") and returns 0.
 */

int ship_smode_enabled_effect_number(int index) {
    int result = 0;
    ShipSmodeEnabledEffectNumberEntry *entry;

    if (index > 0x1a) {
        ship_diagnostic_format(ship_smode_error, index);
        return 0;
    }

    entry = ((ShipSmodeEnabledEffectNumberEntry * *)&ship_smode_records)[index];
    if (entry->field4 != 0) {
        result = entry->field0;
    }

    return result;
}

/* --- 0x80153428: effect number of an "smode" entry, with a sub-table for smode 4 --- */

/*
 * Departure from the decomp: `ship_smode_records` and `ship_smode_effects` are host pointer tables
 * into the image (config/retail_data.json), and their 0x14-byte records stay retail
 * .data, whose word 0 is an effect number. The decomp read it
 * as an 8-byte `void *`, whose upper half is the next word; the override reads the int
 * and returns it as one, as its caller ship_record_update_from_input declares.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Returns word 0 of entry `index`, or of sub-table entry `tableIndex` for smode 4. An
 * index above 0x1A is reported ("smode over") and returns 0.
 */

int ship_smode_effect_number(int index, int tableIndex) {
    if (index > 0x1a) {
        ship_diagnostic_format(ship_smode_error, index);
        return 0;
    }

    if (index == 4) {
        return ship_smode_effects[tableIndex]->field0;
    }

    return ((ShipImpactSpellSpawnEffectEntry * *)&ship_smode_records)[index]->field0;
}

/* --- 0x80153498: release the model loader's current path --- */

/* Releases the model loader's current path lookup when cleanup is pending,
 * then clears the cleanup flag and the current id (clone of ship_model_loader_release_path_twin). */
/*
 * ship_model_loader_release_path: release the model loader's current path.
 *
 * Game: when the cleanup flag of ship_file_loader is set releases the stored path's lookup, then
 *   resets the state; called at segment end.
 * In: none.
 * Out: none.
 * Side effects: writes ship_file_loader.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_model_loader_release_path(void) {
    if (ship_file_loader.loaded != 0) {
        field_data_release_path(ship_file_loader.path);
    }

    ship_file_loader.loaded = 0;
    ship_file_loader.id = 0;
}

/* --- 0x801534E8: clears the 0x50-byte model-loader state --- */

/*
 * ship_model_loader_clear_state: clear the model loader's state.
 *
 * Game: clears all of ship_file_loader, retail's 0x50 bytes: the id, flags, path and request.
 * In: none.
 * Out: none.
 * Side effects: writes ship_file_loader. It clears sizeof (host 0x58): the request pointer
 *   is host +0x50, which clearing 0x50 bytes left as it was.
 * Confirmed: read from code
 */
void ship_model_loader_clear_state(void) {
    ((void * (*)(void *, int, skies_size_t))memset)(((unsigned char *)&ship_file_loader), 0, sizeof(ShipFileLoader));
}

/* --- 0x80153518: start loading the model of a numeric id --- */

/*
 * ship_model_loader_start: start loading the model of a numeric id.
 *
 * Game: when nothing is pending releases the current lookup and starts the new one through
 *   ship_file_loader.
 * In: the id.
 * Out: as the decompiled source.
 * Side effects: writes ship_file_loader.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_model_loader_start(s32 id)
{
    char *name = ship_file_loader.path;

    if (field_index_spawned_object(id) != 0) {
        return;
    }
    if (ship_file_loader.loaded != 0) {
        field_data_release_path(name);
    }
    ship_file_loader.loaded = 0;
    ship_file_loader.id = 0;
    fn_8025F120(name, ship_model_path_prefix);
    name[0x0A] = '0' + id / 10000;
    name[0x0B] = '0' + (id % 10000) / 1000;
    name[0x0C] = '0' + (id % 1000) / 100;
    name[0x0D] = '0' + (id % 100) / 10;
    name[0x0E] = '0' + id % 10;
    name[0x0F] = '.';
    name[0x10] = 'm';
    name[0x11] = 'l';
    name[0x12] = 'd';
    name[0x13] = 0;
    ship_file_loader.request = field_data_request(name, 0x7FFF);
    ship_file_loader.loading = 1;
    ship_file_loader.loaded = 0;
    ship_file_loader.id = id;
}

/* --- 0x801536E0: release the model loader's current path (second copy) --- */

/*
 * ship_model_loader_release_path_twin: release the model loader's current path (second copy).
 *
 * Game: the same body as ship_model_loader_release_path.
 * In: none.
 * Out: none.
 * Side effects: writes ship_file_loader.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_model_loader_release_path_twin(void) {
    if (ship_file_loader.loaded != 0) {
        field_data_release_path(ship_file_loader.path);
    }

    ship_file_loader.loaded = 0;
    ship_file_loader.id = 0;
}

/* --- 0x80153730: finish the pending model load once the resource is ready --- */

/*
 * ship_model_loader_finish_when_ready: finish the pending model load once the resource is ready.
 *
 * Game: when the active field is set and the resource reports ready completes the transition.
 * In: none.
 * Out: none.
 * Side effects: writes ship_file_loader.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_model_loader_finish_when_ready(void)
{
    if (ship_file_loader.loading != 0 &&
        field_data_take_result(ship_file_loader.request) != 0) {
        ship_file_loader.loading = 0;
        ship_file_loader.loaded = 1;
    }
}

/* --- 0x80153790: numbered effect spawn --- */

/*
 * Departure from the decomp: retail reads the
 * table entry's tracked flag (+0x09) before its null check (porting rules:
 * "ship_numbered_effect_spawn reads `entry->tracked_09` before its null check on `entry`"). The
 * console's low memory makes that read harmless; on the host it faults, so a number
 * whose entry is null returns 0 first, as the later check does.
 *
 * Otherwise the transformed decomp source.
 */

static inline s32 mark_activity(s32 index)
{
    s32 current;
    s32 previous;

    current = ship_effect_flags_current[index];
    previous = ship_effect_flags_previous[index];
    ship_effect_flags_current[index] = 1;
    return current != 0 || previous != 0;
}

/*
 * ship_numbered_effect_spawn: spawns a ship-battle effect by its number.
 *
 * Game: starts one of the ship battle's numbered effects (numbers from 10000 in steps of
 *   100; which effects they are is not traced) attached to a context, with its sound unless
 *   quiet.
 * In: number, the effect number (index (number - 10000) / 100 into ship_numbered_effects, the
 *   pointer table to the 0x14-byte effect records at 0x802E6054); context; quiet_wide
 *   (narrowed to s16).
 * Out: the spawned effect, or 0 for number 0, a null entry, or a tracked effect already
 *   active.
 * Side effects: marks tracked entries active (ship_effect_flags_current), spawns through ship_sound_event_post,
 *   ship_multi_se_start or ship_pcm_stream_take_and_start, places it (positional_emitter_start), plays the sound (ship_combination_queue_add).
 * Confirmed: a longer Blackbeard battle under --invincible faulted here at 0x9 on the
 *   number 0x5C2B0000 (11100 in the disc's byte order); the records are now curated and a
 *   null entry returns 0 before retail's early read (PR #93; the development notes
 *   "An effect number read in the disc's byte order").
 */
void *ship_numbered_effect_spawn(s32 number, void *context, int quiet_wide)
{ s16 quiet = (s16)quiet_wide; /* skies: narrowed on entry, as on PowerPC */
    void *result = 0;
    ShipNumberedEffectSpawnEntry *entry;
    s32 index;

    index = (number - 10000) / 100;
    if (number == 0) {
        return 0;
    }

    entry = ship_numbered_effects[index];
    if (entry == 0) { /* host: retail reads entry->tracked_09 first */
        return 0;
    }
    if (entry->tracked_09 != 0) {
        if (mark_activity(index)) {
            return 0;
        }
    }

    if (entry == 0) {
        return 0;
    }

    if (entry->kind_0A != -1) {
        result = ((void * (*)(s32, s32, s32, s32))ship_sound_event_post)(7, entry->kind_0A, entry->first_07, entry->second_08);
    } else {
        if (entry->mode_06 >= 0) {
            result = ship_multi_se_start(3, 0);
        }
        if (entry->slot_05 >= 0) {
            result = ship_pcm_stream_take_and_start(entry->slot_05);
        }
    }

    if (result != 0) {
        ((void (*)(void *, void *, int, void *, f32, f32, f32, f32))positional_emitter_start)(result, (void *)(__INTPTR_TYPE__)(entry->context_0B + 0x80), entry->flag_0E, context,
                    0.0f, 0.0f, 0.0f, (f32)entry->fourth_0C);
        if (entry->value_0F > 0 && quiet == 0) {
            ((void (*)(s32, s32))ship_combination_queue_add)(entry->value_0F, entry->timer_10);
        }
    }

    return result;
}

/* --- 0x80153958: forward to the no-argument effect stop --- */

/*
 * ship_effects_stop_all_forward: forward to the no-argument effect stop.
 *
 * Game: calls ship_effect_slot_stop_sound().
 * In: none.
 * Out: none.
 * Side effects: as the callee.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_effects_stop_all_forward(unsigned int handle) {
    ship_effect_slot_stop_sound(handle);
}

/* --- 0x80153978: rolls the once-per-frame effect flags --- */

/* Rolls the once-per-frame effect flags: current (ship_effect_flags_current) becomes
 * previous (ship_effect_flags_previous), then current is cleared (100 words each). */
void ship_roll_frame_effect_flags(void) {
    ((void * (*)(void *, const void *, skies_size_t))memcpy)(((unsigned char *)&ship_effect_flags_previous), ((unsigned char *)&ship_effect_flags_current), 0x190);
    ((void * (*)(void *, int, skies_size_t))memset)(((unsigned char *)&ship_effect_flags_current), 0, 0x190);
}

/* --- 0x801539C0: empty subsystem hook (shutdown) --- */

/* Empty subsystem hook (segment-end shutdown sequence). */
/*
 * ship_subsystem_hook_shutdown_empty: empty subsystem hook (shutdown).
 *
 * Game: does nothing.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_subsystem_hook_shutdown_empty(void) {
}

/* --- 0x801539C4: empty subsystem hook (per-frame refresh) --- */

/* Empty subsystem hook (per-frame refresh sequence). */
/*
 * ship_subsystem_hook_refresh_empty: empty subsystem hook (per-frame refresh).
 *
 * Game: does nothing.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_subsystem_hook_refresh_empty(void) {
}

/* --- 0x801539C8: empty subsystem hook --- */

/* Empty subsystem hook (called by ship_owner_update_frame). */
/*
 * ship_subsystem_hook_empty: empty subsystem hook.
 *
 * Game: does nothing.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_subsystem_hook_empty(void) {
}

/* --- 0x801539CC: empty subsystem hook (initialisation) --- */

/* Empty subsystem hook (initialisation sequence). */
/*
 * ship_subsystem_hook_init_empty: empty subsystem hook (initialisation).
 *
 * Game: does nothing.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_subsystem_hook_init_empty(void) {
}

/* --- 0x801539D0: frees the hit-collision cell buffer and clears its pointer --- */

/* Frees the hit-collision cell buffer and clears its pointer. */
void ship_hit_cells_free(void) {
    if (ship_hit_cells != 0) {
        arena_free_list0_clone(ship_hit_cells);
        ship_hit_cells = 0;
    }
}

/* --- 0x80153A04: allocates and zeroes the 0x406-byte hit-collision cell buffer --- */

void* memset(void* ptr, s32 value, unsigned int size);

/* Allocates and zeroes the 0x406-byte hit-collision cell buffer:
 * [0] presence, [1..3] cached cell, [4..5] per-side selectors,
 * then four kind bytes per cell of a 32x4x2 grid. */
void ship_hit_cells_allocate(void) {
    u8* state = arena_allocate_tracked(0x406);

    memset(state, 0, 0x406);
    ship_hit_cells = state;
}

/* --- 0x80153A44: script command 2: set a hit-collision cell's four kinds --- */

/* Script command 2 (ship_script_float_handlers): stores the four kinds of hit-collision
 * cell (a, b, c) and invalidates the cached cell so ship_resource_slots_refresh refreshes. */
/*
 * ship_script_set_hit_cell_kinds: script command 2: set a hit-collision cell's four kinds.
 *
 * Game: handler 2 of ship_script_float_handlers; stores the decoded values in the cell.
 * In: unused, values.
 * Out: none.
 * Side effects: writes the hit cells.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_script_set_hit_cell_kinds(void *unused, float *values) {
    int index0 = (int)values[0];
    int index1 = (int)values[1];
    int index2 = (int)values[2];
    int value0 = (int)values[3];
    int value1 = (int)values[4];
    int value2 = (int)values[5];
    int value3 = (int)values[6];
    /* "hit-collision count over": reported, but the value is still stored */
    if (value0 >= 0x20) {
        ship_diagnostic_format(ship_hit_cell_kind_error, value0);
    }
    if (value1 >= 0x20) {
        ship_diagnostic_format(ship_hit_cell_kind_error, value1);
    }
    if (value2 >= 0x20) {
        ship_diagnostic_format(ship_hit_cell_kind_error, value2);
    }
    if (value3 >= 0x20) {
        ship_diagnostic_format(ship_hit_cell_kind_error, value3);
    }

    /* presence; -1 coordinates force the ship_resource_slots_refresh refresh */
    (*(signed char * *)&ship_hit_cells)[0] = 1;
    (*(signed char * *)&ship_hit_cells)[1] = -1;
    (*(signed char * *)&ship_hit_cells)[2] = -1;
    (*(signed char * *)&ship_hit_cells)[3] = -1;

    (*(signed char * *)&ship_hit_cells)[(index1 << 3) + (index2 << 2) + (index0 << 5) + 6] = value0;
    (*(signed char * *)&ship_hit_cells)[(index1 << 3) + (index2 << 2) + (index0 << 5) + 7] = value1;
    (*(signed char * *)&ship_hit_cells)[(index1 << 3) + (index2 << 2) + (index0 << 5) + 8] = value2;
    (*(signed char * *)&ship_hit_cells)[(index1 << 3) + (index2 << 2) + (index0 << 5) + 9] = value3;
}

/* --- 0x80153BBC: refresh the four active resource slots on a cell change --- */

/*
 * Departure from the decomp: the route owners route_owners have one host layout (route_owner.h). The
 * decomp's view copied six 32-bit words from the input records (+0x234) to the output
 * records (+0x174); a host record holds an 8-byte context pointer and is 0x20 bytes, so
 * the override copies whole SkiesRouteRecords between owner->input and owner->output,
 * as retail's struct copy of the 0x18-byte record did.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010 (private payloads).
 *
 * Returns 0 when the cell record ship_hit_cells is absent or its cached coordinates match
 * ship_rule_turn/ship_round_counter/ship_view_side; otherwise copies the four input records the
 * cell names into the second owner's output records 0..3, caches the coordinates and
 * returns 1.
 */

s32 ship_resource_slots_refresh(void)
{
    s32 a;
    s32 b;
    s32 c;
    s32 k;

    if ((*(s8 * *)&ship_hit_cells)[0] == 0) {
        return 0;
    }
    a = ship_rule_turn;
    b = ship_round_counter;
    c = ship_view_side;
    if ((*(s8 * *)&ship_hit_cells)[1] == a && (*(s8 * *)&ship_hit_cells)[2] == b && (*(s8 * *)&ship_hit_cells)[3] == c) {
        return 0;
    }
    if ((*(s8 * *)&ship_hit_cells)[0] != 0) {
        for (k = 0; k < 4; k++) {
            route_owners[1]->output[k] = route_owners[1]->input[*((*(s8 * *)&ship_hit_cells) + a * 32 + b * 8 + c * 4 + 6 + k)];
        }
    }
    (*(s8 * *)&ship_hit_cells)[1] = ship_rule_turn;
    (*(s8 * *)&ship_hit_cells)[2] = ship_round_counter;
    (*(s8 * *)&ship_hit_cells)[3] = ship_view_side;
    return 1;
}

/* --- 0x80153DA8: returns side `side`'s selector byte from the hit-collision buffer --- */

/* Returns side `side`'s selector byte from the hit-collision buffer. */
int ship_hit_cells_get_selector(int side) {
    return ship_hit_cells[side + 4];
}

/* --- 0x80153DB8: writes side `side`'s selector byte in the hit-collision buffer --- */

/* Writes side `side`'s selector byte in the hit-collision buffer. */
void ship_hit_cells_set_selector(int side, int selector) {
    ship_hit_cells[side + 4] = selector;
}

/* --- 0x80153DC8: ship follows its side's transform --- */

#define SHIP_FOLLOW_SIDE_TRANSFORM_STREAM(context) ((ShipFollowSideTransformStream *)HOST(((ShipFollowSideTransformStreamOwner *)HOST((context)->stream_owner))->stream))

#define SHIP_FOLLOW_SIDE_TRANSFORM_LEADER(context) ((SkiesTask *)HOST((context)->resource))

/*
 * Departure from the decomp: the actor (the task's 0x270-byte payload) keeps its retail
 * layout, so its field record (+0x1C8), leader (+0x1E8: the leader's task, as its
 * guest address) and work (+0x23C) slots hold guest addresses (guest.h); so does the
 * record's parameter list (+0x10, model_data.h). The task's slot 0 is at host +0x28
 * (task.h), for this task and the leader's. The work object (arena_allocate_counted_flagged_list0) is not
 * decided by the actor layout and keeps the host view the decomp declares, allocated
 * and cleared at its host size (0x38: its two pointers move its last words) instead of
 * 0x28. The route owner table route_owners is a host array of host pointers
 * (config/retail_data.json), so it is indexed with the host pointer stride instead of
 * retail's 4-byte stride. The owners have one host layout (route_owner.h): the
 * decomp's table entry view put the primary (retail +0x04) at host +0x08 and the two
 * matrix pointers (retail +0x14/+0x18) at +0x20/+0x28; the override reads
 * owner->primary (host +0x08) and owner->matrix_a/matrix_b (host +0x28/+0x30), where
 * ship_owner_bind_matrices stores them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout); Decision 0010
 * (private payloads).
 */

/*
 * ship_follow_side_transform: ship actor task that follows a battle side's transform.
 *
 * Game: a ship in a ship battle following its side's position (inferred from the route owners'
 *   ship offsets and matrices it reads).
 * In: self (the actor: field record +0x1C8, leader +0x1E8, work +0x23C); the route owners
 *   route_owners (primary, matrix_a, matrix_b).
 * Out: nothing.
 * Side effects: allocates its work record at host size (0x38) and moves the actor by the owner's
 *   matrices (ship_route_owner_register_motion, ship_context_build_matrix).
 * Confirmed: read from code; its work record is allocated at full size since the route owner fix
 *   (the development notes).
 */
void ship_follow_side_transform(ShipFollowSideTransformSelf *self) {
    ShipFollowSideTransformContext *context = self->context;
    ShipFollowSideTransformStream *stream;
    ShipFollowSideTransformWork *work;
    SkiesTask *resource;
    SkiesRouteOwner **table;
    void *selected;
    u32 table_index;
    u32 value;
    char scratch[0x40];

    switch (self->state) {
    case 0:
    case 0xfe:
        self->state = 1;
        break;

    case 1:
        stream = SHIP_FOLLOW_SIDE_TRANSFORM_STREAM(context);
        resource = field_index_spawned_object(stream->count > 14 ? stream->field_03c : 0);
        context->resource = GUEST(resource);
        if (resource == 0) {
            debug_print_compiled_out(ship_follow_side_error, context->id);
        }

        self->state = 2;
        work = arena_allocate_counted_flagged_list0(1, sizeof(ShipFollowSideTransformWork));
        context->work = GUEST(work);
        memset(work, 0, sizeof(ShipFollowSideTransformWork));

        table_index = ((u32 (*)(int))ship_entry_index_by_id)(((ShipFollowSideTransformResourceData *)TASK_SLOT0(SHIP_FOLLOW_SIDE_TRANSFORM_LEADER(context)))->id);
        table = route_owners;
        if (table[table_index]->primary == 0) {
            debug_print_compiled_out(ship_follow_side_leader_error, context->id, ((ShipFollowSideTransformResourceData *)TASK_SLOT0(SHIP_FOLLOW_SIDE_TRANSFORM_LEADER(context)))->id);
        }

        work->table_index = table_index;
        work->data = ((ShipFollowSideTransformResourceData *)TASK_SLOT0(SHIP_FOLLOW_SIDE_TRANSFORM_LEADER(context)));
        work->field_020 = table[table_index]->matrix_b;
        work->field_01c = table[table_index]->matrix_a;

        if (SHIP_FOLLOW_SIDE_TRANSFORM_STREAM(context)->count >= 19) {
            work->active = 1;
            stream = SHIP_FOLLOW_SIDE_TRANSFORM_STREAM(context);
            work->field_004 = stream->count > 15 ? stream->field_040 : 0;
            stream = SHIP_FOLLOW_SIDE_TRANSFORM_STREAM(context);
            work->field_008 = stream->count > 16 ? stream->field_044 : 0;
            stream = SHIP_FOLLOW_SIDE_TRANSFORM_STREAM(context);
            value = stream->count > 17 ? stream->field_048 : 0;
            work->field_00c = (f32)value;
            stream = SHIP_FOLLOW_SIDE_TRANSFORM_STREAM(context);
            value = stream->count > 18 ? stream->field_04c : 0;
            work->field_010 = (f32)value;
            work->field_00c = work->field_00c > 1.0f ? work->field_00c : 1.0f;
            work->field_010 = work->field_010 > 1.0f ? work->field_010 : 1.0f;
            if (SHIP_FOLLOW_SIDE_TRANSFORM_STREAM(context)->count >= 20) {
                stream = SHIP_FOLLOW_SIDE_TRANSFORM_STREAM(context);
                work->field_024 = stream->count > 19 ? stream->field_050 : 0;
            } else {
                work->field_024 = 0;
            }

            ship_route_owner_register_motion(table_index, work->field_004, work->field_008, context,
                        work->field_00c, work->field_010);
        }
        /* fall through */
    case 2:
        work = (ShipFollowSideTransformWork *)HOST(context->work);
        selected = work->field_024 != 0 ? work->field_020 : work->field_01c;
        if (work->active != 0) {
            ((void (*)(void *, ShipFollowSideTransformContext *, u32, u32, void *))ship_context_build_matrix)(selected, context, 0, 0, scratch);
        }
        break;

    case 0xff:
        arena_free_list0_clone(HOST(context->work));
        route_task_release(self);
        break;
    }
}

/* --- 0x801540D0: register a motion record on a route owner --- */

/*
 * Departure from the decomp: the route owners route_owners have one host layout (route_owner.h). The decomp's view
 * already declared the record banks, but after a 0x9C-byte pad, so on the host they
 * started at +0xA0 and its 0x20-byte records put output at +0x1C0 and input at +0x2C0,
 * where no other user looked, and ran the mode 3 bank to +0x7C0, past the retail-sized
 * 0x62C block. The override uses the shared SkiesRouteRecord banks (mode0 at host
 * +0xB8, output +0x1D8, input +0x2D8, mode 3 +0x6D8).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010 (private payloads).
 *
 * Picks the record by mode (0: the single record, 1 and 3: one of eight, 2: one of 32
 * input records), stores the mode, slot, context and both values, and for an input
 * record below 8 copies it to the matching output record.
 */

void ship_route_owner_register_motion(s32 index, s32 mode, s32 slot, void *context, f32 value_a, f32 value_b) {
    SkiesRouteRecord *record;

    if (mode != 2) {
        slot &= 7;
    }

    switch (mode) {
    case 0:
        record = &route_owners[index]->mode0;
        break;
    case 1:
        record = &route_owners[index]->mode1[slot];
        break;
    case 2:
        slot &= 31;
        record = &route_owners[index]->input[slot];
        break;
    case 3:
        record = &route_owners[index]->mode3[slot];
    }

    record->mode = mode;
    record->slot = slot;
    record->value_b = value_b;
    record->value_a = value_a;
    record->context = context;

    if (mode == 2 && slot < 8) {
        route_owners[index]->output[slot] = route_owners[index]->input[slot];
    }
}
