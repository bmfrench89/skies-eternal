/*
 * effect_mesh: quad effects, the radial mesh and the trail effect.
 */

#include "guest.h"
#include "screen_transition.h"
#include "task.h"
#include "msl_sqrtf.h"
#include "main_mode.h"
#include "facing_hooks.h"
#include "widescreen_pin.h" /* skies_widescreen_margin */
#include "vec3f.h"
#include "camera_projection.h"
#include "field_actor.h"
#include "coloured_vertex.h"
#include "scene_hooks.h"

typedef signed int s32;
typedef unsigned char u8;
typedef float f32;
typedef unsigned int u32;
typedef unsigned short u16;
typedef signed char s8;
typedef signed short s16;
typedef double f64;

typedef struct RadialMeshSpreadTaskOwner {
    char pad_00[0x18];
    u8 flags_18;
    char pad_19[0x0B];
    void *object_24;
} RadialMeshSpreadTaskOwner;

typedef struct RadialMeshSpreadTaskPayload {
    RadialMeshSpreadTaskOwner *owner_00;
    s32 first_04;
    s32 countdown_08;
    s32 list_0C[0x25];
    s32 count_A0;
    s32 pad_A4;
    s32 arg_A8;
    s32 arg_AC;
} RadialMeshSpreadTaskPayload;

typedef struct RadialMeshSpreadTaskTask {
    char pad_00[0x08];
    RadialMeshSpreadTaskOwner *parent_08;
    char pad_0C[0x8];
    u8 flags_18;
    u8 state_19;
    char pad_1A[0x0A];
    RadialMeshSpreadTaskPayload *payload_24;
} RadialMeshSpreadTaskTask;

typedef struct ScreenTransitionGridDrawEntry {
    f32 x;
    f32 y;
    f32 depth;
    u32 field_0c;
    u32 field_10;
    u32 field_14;
} ScreenTransitionGridDrawEntry;

typedef struct ScreenTransitionGridDrawState {
    u32 flags;
    ScreenTransitionGridDrawEntry *entries;
    u16 count;
    u16 field_0a;
    u16 field_0c;
    u16 limit;
    u32 sequence;
    f32 scale;
    f32 default_depth;
} ScreenTransitionGridDrawState;

typedef struct {
    float x, y, z, u, v;
    u32 color;
} Vertex;

typedef struct {
    int mode;
    Vertex *entries;
    u16 count, a, b, limit;
    u32 sequence;
    float scale, depth;
} Transition;

typedef struct ScreenTransitionStartGridVertex {
    f32 x;
    f32 y;
    f32 z;
    f32 u;
    f32 v;
    u32 color;
} ScreenTransitionStartGridVertex;

typedef struct ScreenTransitionStartGridTransition {
    s32 mode;
    ScreenTransitionStartGridVertex *entries;
    u16 count;
    u16 a;
    u16 b;
    u16 limit;
    u32 sequence;
    f32 scale;
    f32 depth;
} ScreenTransitionStartGridTransition;

typedef struct ScreenTransitionStartGridStrip {
    ScreenTransitionStartGridVertex *vertices;
    s16 count;
    s16 mode;
    f32 x;
    f32 y;
    f32 phase_10;
    f32 phase_14;
    f32 rate_18;
} ScreenTransitionStartGridStrip;

typedef struct ScreenTransitionStartGridTask {
    u8 pad_00[0x24];
    s32 *payload_24;
    s32 storage_28[2];
} ScreenTransitionStartGridTask;

typedef struct ScreenTransitionWaveDrawWave {
    ScreenTransitionStartGridVertex *vertices_00;
    s16 count_04;
    s16 state_06;
    f32 scale_08;
    f32 height_0C;
    f32 phase_10;
    f32 phase2_14;
    f32 speed_18;
} ScreenTransitionWaveDrawWave;

typedef struct ScreenTransitionWaveDrawScreen {
    u32 pad_00;
    u8 record_04[0x20];
    s32 mode_24;
    u8 pad_28[0x70];
} ScreenTransitionWaveDrawScreen;

typedef struct ScreenTransitionReleaseTransition {
    s32 mode;
    void *entries;
    u16 count;
    u16 a;
    u16 b;
    u16 limit;
    u32 sequence;
    f32 scale;
    f32 depth;
} ScreenTransitionReleaseTransition;

typedef struct ScreenTransitionReleaseCapture {
    void *buffer;
    u16 count;
    u8 pad_06[0x16];
} ScreenTransitionReleaseCapture;

typedef struct ScreenTransitionReleaseRender {
    u32 flags;
    u8 state_04[0x28];
    u32 error_2C;
    u8 pad_30[4];
    void *resource_34;
    u32 id_38;
    u8 pad_3C[0x5C];
} ScreenTransitionReleaseRender;

typedef struct ScreenTransitionResetCapture {
    void *vertices;
    u16 count;
    u8 pad_06[0x16];
} ScreenTransitionResetCapture;

typedef struct ScreenTransitionResetRender {
    u32 flags;
    u8 state_04[0x28];
    u32 field_2C;
    u8 pad_30[4];
    void *buffer;
    u32 id;
    u8 pad_3C[0x5C];
} ScreenTransitionResetRender;

typedef struct ScreenTransitionTaskPayload {
    u8 pad_00[4];
    s32 mode_04;
} ScreenTransitionTaskPayload;

typedef struct ScreenTransitionTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    ScreenTransitionTaskPayload *payload_24;
} ScreenTransitionTaskTask;

typedef struct ScreenTransitionTaskTransition {
    s32 mode;
    void *entries;
    u8 pad_08[0x14];
} ScreenTransitionTaskTransition;

typedef union QuadEffectStepColor {
    u32 word;
    u8 bytes[4];
} QuadEffectStepColor;

typedef struct QuadEffectStepVertex {
    f32 position[3];
    f32 s;
    f32 t;
    QuadEffectStepColor color;
} QuadEffectStepVertex;

typedef struct QuadEffectStepColorVertex {
    f32 position[3];
    QuadEffectStepColor color;
} QuadEffectStepColorVertex;

typedef struct QuadEffectStepKeyVertex {
    f32 position[3];
    u32 color[4];
} QuadEffectStepKeyVertex;

typedef struct QuadEffectStepConfig {
    u8 pad_00[0x44];
    s32 refresh_44;
    u8 pad_48[0x04];
    s32 textured_4c;
    s32 triangles_50;
    s32 loop_54;
    s32 use_color_58;
    s32 use_alpha_5c;
    u32 brightness_mode_60;
    u32 brightness_64;
    u32 fade_in_68;
    u32 duration_6c;
    u32 fade_out_70;
    u32 delay_74;
    u32 blend_frames_78;
    s32 scroll_u_7c;
    s32 scroll_v_80;
    s32 scroll_u_end_84;
    s32 scroll_v_end_88;
    QuadEffectStepKeyVertex start[4];
    QuadEffectStepKeyVertex end[4];
    u8 pad_16c[0x20];
    u32 frames_18c[2];
} QuadEffectStepConfig;

typedef struct QuadEffectStepHolder {
    u8 pad_00[0x10];
    GuestPtr config_10;
} QuadEffectStepHolder;

typedef struct QuadEffectStepRelation {
    u8 pad_000[0x1A0];
    s32 mode_1a0;
} QuadEffectStepRelation;

typedef struct QuadEffectStepData {
    u8 pad_00[0x24];
    u32 value_24;
} QuadEffectStepData;

typedef struct QuadEffectStepObject {
    u8 pad_000[0x1C];
    f32 fade_1c;
    u8 pad_020[0x0C];
    u32 value_2c;
    u8 pad_030[0xD0];
    GuestPtr texture_100;
    u8 pad_104[0xC4];
    GuestPtr holder_1c8;
    u8 pad_1cc[0x0C];
    GuestPtr relation_1d8;
    u8 pad_1dc[0x1E];
    s8 restart_1fa;
    s8 done_1fb;
    s16 frame_1fc;
    u8 pad_1fe[0x02];
    s16 delay_200;
    s16 blend_202;
    u8 pad_204[0x04];
    s16 scroll_u_208;
    s16 scroll_v_20a;
    s32 rotation_20c[3];
    s32 anim_frame_218;
    u8 pad_21c[0x18];
    u16 anim_delay_234;
    u8 pad_236[0x16];
    f32 position_24c[4];
    GuestPtr data_25c;
} QuadEffectStepObject;

typedef struct QuadEffectStepTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1a[0x0A];
    QuadEffectStepObject *owner_24;
} QuadEffectStepTask;

typedef struct MotionLightEffectSetupTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a;
    u8 timer_1b;
    u8 pad_1c[0x24 - 0x1c];
    FieldActor *owner_24;
} MotionLightEffectSetupTask;

typedef struct MotionLightEffectSetupSub {
    u8 pad_000[0x1a0];
    u32 field_1a0;
    u8 pad_1a4[0x260 - 0x1a4];
    unsigned int callback_260 /* guest address: void (*)(void) */;
    u8 pad_264[0x31c - 0x264];
    unsigned int callback_31c /* guest address: void (*)(void) */;
} MotionLightEffectSetupSub;

typedef struct MotionLightEffectSetupGroupData {
    u8 pad_00[0x48];
    u32 field_48;
} MotionLightEffectSetupGroupData;

typedef struct MotionLightEffectSetupGroup {
    u8 pad_00[0x10];
    unsigned int data_10 /* guest address: MotionLightEffectSetupGroupData * */;
} MotionLightEffectSetupGroup;

typedef struct QuadEffectClockTaskOwner QuadEffectClockTaskOwner;
typedef struct QuadEffectClockTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a;
    u8 timer_1b;
    u8 pad_1c[0x24 - 0x1c];
    QuadEffectClockTaskOwner *owner_24;
} QuadEffectClockTaskTask;

typedef struct QuadEffectClockTaskClock {
    u32 frame_00;
} QuadEffectClockTaskClock;

typedef struct QuadEffectClockTaskClockHolder {
    u8 pad_00[0x10];
    GuestPtr clock_10;
} QuadEffectClockTaskClockHolder;

typedef struct QuadEffectClockTaskData100Inner {
    u8 pad_00[8];
    u32 field_08;
} QuadEffectClockTaskData100Inner;

typedef struct QuadEffectClockTaskData100 {
    GuestPtr inner_00;
} QuadEffectClockTaskData100;

typedef struct QuadEffectClockTaskOwner {
    u8 pad_000[0x100];
    GuestPtr data_100;
    u8 pad_104[0xc4];
    GuestPtr clock_holder_1c8;
    u8 pad_1cc[0x2e];
    s8 byte_1fa;
    s8 byte_1fb;
    u8 pad_1fc[0x60];
    GuestPtr data_25c;
} QuadEffectClockTaskOwner;

typedef struct RadialRingTintTaskOwner RadialRingTintTaskOwner;
typedef struct RadialRingTintTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A;
    u8 timer_1B;
    u8 pad_1C[0x24 - 0x1C];
    RadialRingTintTaskOwner *owner_24;
} RadialRingTintTaskTask;

typedef struct RadialRingTintTaskClock {
    u32 frame_00;
    s32 identifier_04;
    u32 source_08;
    u32 red_0C;
    u32 green_10;
    u32 blue_14;
    u32 field_18;
    s32 field_1C;
} RadialRingTintTaskClock;

typedef struct RadialRingTintTaskSub {
    u8 pad_000[0x1A0];
    u32 field_1A0;
} RadialRingTintTaskSub;

typedef struct RadialRingTintTaskOwner {
    u8 pad_000[0x1C8];
    GuestPtr clock_holder_1C8;
    u8 pad_1CC[0x1D8 - 0x1CC];
    GuestPtr sub_1D8;
    u8 pad_1DC[0x1FB - 0x1DC];
    u8 flag_1FB;
    u8 pad_1FC[0x26C - 0x1FC];
    u8 byte_26C;
} RadialRingTintTaskOwner;

typedef struct RadialRingTintTaskTarget {
    u32 flags_00;
    u8 pad_04[0x74];
    u32 color_78;
} RadialRingTintTaskTarget;

typedef struct RadialRingTintTaskData {
    void *record_00;
    s32 source_04;
    s32 mode_08;
    u8 pad_0C[0x9C];
    u32 field_A8;
    s32 field_AC;
} RadialRingTintTaskData;

typedef struct RadialRingTintTaskNode {
    u8 pad_00[0x24];
    RadialRingTintTaskData *data_24;
} RadialRingTintTaskNode;

typedef struct RadialRingTintTaskTiming {
    u8 pad_00[4];
    s32 phase_04;
    u8 pad_08[8];
} RadialRingTintTaskTiming;

typedef struct TimelineStepDispatchStep {
    s32 index_00;
    s32 frame_04;
    u32 weight_08;
    s32 mode_0C;
    s32 value_10;
} TimelineStepDispatchStep;

typedef struct TimelineStepDispatchSpec {
    u32 count_00;
    u32 id_04;
    u32 length_08;
    u32 loop_0C;
    u8 pad_10[0x14];
    TimelineStepDispatchStep steps_24[1];
} TimelineStepDispatchSpec;

typedef struct TimelineStepDispatchNode {
    u8 pad_00[0x10];
    GuestPtr spec_10;
} TimelineStepDispatchNode;

typedef struct TimelineStepDispatchRoute {
    u8 pad_000[0x1C8];
    GuestPtr node_1C8;
    u8 pad_1CC[0x2E];
    s8 pending_1FA;
    u8 pad_1FB[0x33];
    u16 frame_22E;
    u16 length_230;
    u8 pad_232[0x36];
    GuestPtr owner_268;
} TimelineStepDispatchRoute;

typedef struct TimelineStepDispatchTask {
    u8 pad_00[0x19];
    u8 state_19;
} TimelineStepDispatchTask;

typedef struct TimelineEffectTaskOwner TimelineEffectTaskOwner;
typedef struct TimelineEffectTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A;
    u8 timer_1B;
    u8 pad_1C[0x24 - 0x1C];
    TimelineEffectTaskOwner *owner_24;
} TimelineEffectTaskTask;

typedef struct TimelineEffectTaskClockHolder {
    u8 pad_00[0x10];
    unsigned int clock_10 /* guest address: QuadEffectClockTaskClock * */;
} TimelineEffectTaskClockHolder;

typedef struct TimelineEffectTaskOwner {
    u8 pad_000[0x1C8];
    unsigned int clock_holder_1C8 /* guest address: TimelineEffectTaskClockHolder * */;
    u8 pad_1CC[0x1D8 - 0x1CC];
    unsigned int sub_1D8 /* guest address: RadialRingTintTaskSub * */;
    u8 pad_1DC[0x26C - 0x1DC];
    u8 byte_26C;
} TimelineEffectTaskOwner;

typedef struct RadialMeshState0Record RadialMeshState0Record;

typedef struct RadialMeshState0Owner RadialMeshState0Owner;
typedef struct RadialMeshState0Task {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a;
    u8 timer_1b;
    u8 pad_1c[0x24 - 0x1c];
    RadialMeshState0Owner *owner_24;
} RadialMeshState0Task;

typedef struct RadialMeshState0Sub {
    u8 pad_000[0x1a0];
    u32 field_1a0;
} RadialMeshState0Sub;

typedef struct RadialMeshState0Owner {
    u32 field_000;
    u8 pad_004[0x08 - 0x04];
    u32 field_008;
    u8 pad_00c[0x18 - 0x0c];
    u32 flags_018;
    u8 pad_01c[0x1c8 - 0x1c];
    GuestPtr clock_holder_1c8;
    u8 pad_1cc[0x1d8 - 0x1cc];
    GuestPtr sub_1d8;
    u8 pad_1dc[0x1fa - 0x1dc];
    u8 byte_1fa;
    u8 pad_1fb[0x25c - 0x1fb];
    GuestPtr data_25c;
    u8 pad_260[0x268 - 0x260];
    GuestPtr record_268;
    u8 byte_26c;
} RadialMeshState0Owner;

typedef struct RadialMeshTaskOwner RadialMeshTaskOwner;
typedef struct RadialMeshTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a[6];
    float value_20;
    RadialMeshTaskOwner *owner_24;
} RadialMeshTaskTask;

typedef struct RadialMeshTaskContainer {
    u8 pad_00[0x10];
    GuestPtr settings_10;
} RadialMeshTaskContainer;

typedef struct RadialMeshTaskRecord {
    u8 pad_000[0x1a0];
    u32 callback_1a0;
    u8 pad_1a4[0xbc];
    u32 callback_260;
    u8 pad_264[0xb8];
    u32 callback_31c;
} RadialMeshTaskRecord;

typedef struct RadialMeshTaskNode RadialMeshTaskNode;
typedef struct RadialMeshTaskNode {
    u8 pad_00[0x88];
    RadialMeshTaskNode *next_7c;
} RadialMeshTaskNode;

typedef struct RadialMeshTaskResource {
    u8 pad_000[0x108];
    RadialMeshTaskNode *head_108;
    RadialMeshTaskNode *field_10c;
} RadialMeshTaskResource;

typedef struct RadialMeshTaskOwner {
    u8 pad_000[0x8];
    u32 field_008;
    u8 pad_00c[0xc];
    u32 flags_018;
    u8 pad_01c[0x1ac];
    GuestPtr container_1c8;
    u8 pad_1cc[0xc];
    GuestPtr record_1d8;
    u8 pad_1dc[0x8c];
    GuestPtr resource_268;
    u8 field_26c;
} RadialMeshTaskOwner;

typedef struct RadialMeshSetOutputValueChild {
    u32 flags_00;
    char pad_04[0x74];
    u32 value_78;
} RadialMeshSetOutputValueChild;

typedef struct RadialMeshSetOutputValueRoot {
    char pad_000[0x268];
    GuestPtr child_268;
} RadialMeshSetOutputValueRoot;

typedef struct RadialMeshNodeStartChangeNode {
    u8 pad_00[0x48];
    f32 level_48;      /* the node's current level */
    f32 weight_4C;
    f32 step_50;       /* how far the level still has to go */
    u16 mode_54;
    u16 value_56;
    u8 pad_58[0x88 - 0x58];
    struct RadialMeshNodeStartChangeNode *next_88;
} RadialMeshNodeStartChangeNode;

typedef struct RadialMeshNodeStartChangeOutput {
    u8 pad_000[0x108];
    RadialMeshNodeStartChangeNode *head_108;
} RadialMeshNodeStartChangeOutput;

typedef struct RadialMeshNodeStartChangeActor {
    u8 pad_000[0x268];
    GuestPtr output_268;
} RadialMeshNodeStartChangeActor;

typedef struct RadialRingBlendColourState {
    u32 flags;
    u8 pad_04[0x74];
    u32 color_78; /* skies: the packed blend colour, 0xAARRGGBB */
} RadialRingBlendColourState;

typedef struct { s32 x,y,z; } Angles;

typedef struct { ColouredVertex vertices[6]; } Packet;

typedef struct { u32 words[10]; } RenderState;

typedef struct Node Node;
typedef struct Node {
    u32 flags;
    f32 matrix[16];
    f32 value, fade, amplitude, fadeStep;
    s16 timer, nextTimer;
    s32 available;
    u8 unknown5C[4];
    f32 velocity;
    u8 unknown64[4];
    s32 rotateX, rotateY, rotateZ;
    Node *child74, *child, *next;
} Node;

typedef struct Output {
    u32 flags;
    Vec3f translation;
    Angles rotation;
    u8 unknown1C[12];
    f32 grow, shrink, scale30, offset, gravity, scaleTarget;
    s32 rotation40;
    f32 scale44, field48, alpha;
    s32 range[3];
    s16 frame, end, current, finished;
    u8 unknown64[6];
    u8 fadeTicks, delay;
    s16 depth;
    u8 gravityCap;
    s8 mode;
    u8 delay70, delay71;
    s8 rotationMode, motionMode;
    s16 spawn74, spawn76;
    u32 blendColor;
    s32 baseTime;
    Packet packet;
    RenderState context;
    Node *head;
} Output;

typedef struct { u8 unknown[0x1A0]; s32 enabled; } Task;

typedef struct {
    u8 unknown00[8]; s32 depthFade; f32 nearDepth, farDepth;
    u8 unknown14[0x3C]; Vec3f scale;
    u8 unknown5C[0x128]; s32 drawBlock;
    u8 unknown188[0x50]; GuestPtr task;
} Record;

typedef struct { s32 previousRoute, route; u8 letter; u8 unknown09[3]; GuestPtr field0C, field10; } RouteState;

typedef struct RadialMeshLightRingsNode RadialMeshLightRingsNode;
typedef struct RadialMeshLightRingsNode {
    u32 flags_00;
    u8 pad_04[0x44 - 0x04];
    f32 value_44;
    u8 pad_48[0x54 - 0x48];
    s16 field_54;
    u8 pad_56[0x58 - 0x56];
    s32 available_58;
    u8 pad_5C[0x60 - 0x5C];
    f32 scale_60;
    u8 pad_64[0x68 - 0x64];
    s32 field_68;
    s32 field_6C;
    s32 field_70;
    RadialMeshLightRingsNode *parent_74;
    RadialMeshLightRingsNode *child_78;
    RadialMeshLightRingsNode *next_7C;
} RadialMeshLightRingsNode;

typedef struct RadialMeshLightRingsOutput {
    u32 flags_00;
    u8 pad_04[0x30 - 0x04];
    f32 scale_30;
    f32 offset_34;
    u8 pad_38[0x50 - 0x38];
    s32 range_50;
    s32 range_54;
    s32 range_58;
    u8 pad_5C[0x5E - 0x5C];
    s16 end_frame_5E;
    s16 current_frame_60;
    s16 field_62;
    u8 pad_64[0x66 - 0x64];
    s16 max_depth_66;
    u8 pad_68[0x6F - 0x68];
    s8 state_6F;
    u8 pad_70;
    u8 delay_reset_71;
    u8 pad_72[0x76 - 0x72];
    s16 spawn_count_76;
    u8 pad_78[0x7C - 0x78];
    s32 field_7C;
    u8 pad_80[0x108 - 0x80];
    RadialMeshLightRingsNode *head_108;
    RadialMeshLightRingsNode *first_ring_10C;
    RadialMeshLightRingsNode *node_110;
} RadialMeshLightRingsOutput;

typedef struct RadialMeshLightRingsRecord {
    u8 pad_000[0x1FC];
    s16 depth_1FC;
    u8 pad_1FE[0x22E - 0x1FE];
    u16 remaining_22E;
    u16 delay_230;
} RadialMeshLightRingsRecord;

typedef struct RadialMeshPulseStepRecord {
    u8 pad_000[0x1FC];
    s16 countdown_1FC;
    u8 pad_1FE[2];
    s16 first_200;
    s16 second_202;
    u8 pad_204[0x22E - 0x204];
    u16 remaining_22E;
    u16 delay_230;
} RadialMeshPulseStepRecord;

typedef struct RadialMeshPulseStepOutput {
    u8 pad_000[0x48];
    f32 speed_48;
    f32 value_4C;
    u8 pad_050[0x5C - 0x50];
    s16 frame_5C;
    u8 pad_05E[0x68 - 0x5E];
    u16 frame_limit_68;
    u8 pad_06A[2];
    s16 finish_6C;
    u8 pad_06E;
    s8 state_6F;
    u8 pad_070[0x108 - 0x70];
    void *source_108;
    u8 pad_10C[4];
    void *current_110;
} RadialMeshPulseStepOutput;

typedef struct RadialMeshPutOutRingsNode RadialMeshPutOutRingsNode;
typedef struct RadialMeshPutOutRingsNode {
    u32 flags_00;
    u8 pad_04[0x44 - 0x04];
    f32 value_44;
    u8 pad_48[0x58 - 0x48];
    s32 available_58;
    u8 pad_5C[0x60 - 0x5C];
    f32 scale_60;
    u8 pad_64[0x68 - 0x64];
    s32 field_68;
    s32 field_6C;
    s32 field_70;
    u8 pad_74[0x78 - 0x74];
    RadialMeshPutOutRingsNode *child_74;             /* retail +0x74: the link to the next ring in */
    u8 pad_80[0x88 - 0x80];
    RadialMeshPutOutRingsNode *next_7C;
} RadialMeshPutOutRingsNode;

typedef struct RadialMeshPutOutRingsOutput {
    u32 flags_00;
    u8 pad_04[0x44 - 0x04];
    f32 scale_44;
    f32 field_48;
    u8 pad_4C[0x5C - 0x4C];
    s16 frame_5C;
    s16 end_frame_5E;
    s16 current_frame_60;
    s16 field_62;
    u8 pad_64[0x6B - 0x64];
    u8 delay_6B;
    s16 depth_6C;
    u8 pad_6E;
    s8 state_6F;
    u8 delay_reset_70;
    u8 field_71;
    u8 pad_72[0x74 - 0x72];
    s16 spawn_count_74;
    u8 pad_76[0x108 - 0x76];
    RadialMeshPutOutRingsNode *head_108;
    RadialMeshPutOutRingsNode *first_ring_10C;
    RadialMeshPutOutRingsNode *node_110;
} RadialMeshPutOutRingsOutput;

typedef struct RadialMeshResetNodesNode RadialMeshResetNodesNode;
typedef struct RadialMeshResetNodesNode {
    u32 flags_00;
    u8 pad_04[0x40];
    f32 scale_44;
    f32 low_48;
    f32 high_4C;
    u8 pad_50[4];
    s16 frame_54;
    u8 pad_56[2];
    s32 slot_58;
    f32 value_5C;
    f32 value_60;
    f32 value_64;
    s32 field_68;
    s32 field_6C;
    s32 field_70;
    RadialMeshResetNodesNode *parent_74;
    RadialMeshResetNodesNode *child_78;
    RadialMeshResetNodesNode *next_7C;
} RadialMeshResetNodesNode;

typedef struct RadialMeshResetNodesOutput {
    u32 flags_00;
    Vec3f position_04;
    Vec3f rotation_10;
    u8 pad_1C[0x30];
    f32 delay_4C;
    u8 pad_50[0x0C];
    s16 frame_5C;
    s16 end_frame_5E;
    u8 pad_60[2];
    s16 field_62;
    u8 pad_64[2];
    s16 count_66;
    u8 pad_68[4];
    s16 depth_6C;
    u8 pad_6E;
    s8 state_6F;
    u8 pad_70[0x1C];
    u8 delay_8C;
    u8 pad_8D[0x7B];
    RadialMeshResetNodesNode *nodes_108;
    RadialMeshResetNodesNode *current_10C;
    RadialMeshResetNodesNode *node_110;
} RadialMeshResetNodesOutput;

typedef struct RadialMeshResetNodesRecord {
    u8 pad_000[8];
    s32 mode_08;
    f32 x_0C;
    f32 y_10;
    u8 pad_14[0x1E8];
    s16 depth_1FC;
    u8 pad_1FE[0x0E];
    Vec3f rotation_20C;
    u8 pad_218[0x16];
    u16 remaining_22E;
    u16 delay_230;
    u8 pad_232[0x1A];
    Vec3f position_24C;
} RadialMeshResetNodesRecord;

typedef struct MatrixWords {
    u32 word[16];
} MatrixWords;

typedef struct Vec4f {
    f32 x;
    f32 y;
    f32 z;
    u32 color;
} Vec4f;

typedef union Color4 {
    struct {
        u8 first;
        u8 second;
        u8 third;
        u8 fourth;
    } channel;
    u32 packed;
} Color4;

typedef struct ColorPair {
    Color4 first;
    Color4 second;
} ColorPair;

typedef struct RadialRingMeshBuildNode RadialRingMeshBuildNode;
typedef struct RadialRingMeshBuildNode {
    u32 flags_00;
    MatrixWords transform_04;
    f32 value_44;
    u8 pad_48[0x6C - 0x48];
    s32 pending_rotation_6C;
    s32 field_70;
    RadialRingMeshBuildNode *parent_74;
    RadialRingMeshBuildNode *child_78;
    RadialRingMeshBuildNode *next_7C;
} RadialRingMeshBuildNode;

typedef struct Config {
    u8 pad_00[0x48];
    f32 height_48;
    s32 segment_count_4C;
    s32 requested_levels_50;
    s32 color_54;
    s32 color_58;
    s32 color_5C;
    s32 color_60;
    s32 color_64;
    s32 color_68;
    s32 color_6C;
    s32 color_70;
    s32 field_74;
    u32 field_78;
    s32 depth_7C;
    u32 flag_80;
    s32 field_84;
    f32 position_x_88;
    f32 position_y_8C;
    f32 position_z_90;
    s32 field_94;
    s32 value_98;
    s32 value_9C;
    s32 value_A0;
    s32 field_A4;
    s32 limit_A8;
    s32 field_AC;
    s32 divisor_B0;
    s32 field_B4;
    s32 divisor_B8;
    s32 field_BC;
    s32 count_C0;
    s32 flag_C4;
    s32 flag_C8;
    u32 flag_CC;
    f32 scale_D0;
    u32 angle_D4;
    f32 scale_D8;
} Config;

typedef struct PreviousOutput {
    u32 flags_00;
    u8 pad_04[0x78 - 0x04];
    s32 field_78;
} PreviousOutput;

typedef struct Owner {
    u8 pad_000[0x1C8];
    GuestPtr holder_1C8;
    u8 pad_1CC[0x200 - 0x1CC];
    s16 color_200;
    s16 color_202;
    u8 pad_204[0x268 - 0x204];
    GuestPtr previous_268;
} Owner;

typedef struct RenderContext {
    u8 fields_00[0x20];
    s32 mode_20;
    u32 field_24;
} RenderContext;

typedef struct RadialRingMeshBuildOutput {
    u32 flags_00;
    u8 pad_04[0x1C - 0x04];
    f32 height_1C;
    f32 transformed_height_20;
    u8 pad_24[0x28 - 0x24];
    f32 inverse_28;
    f32 inverse_2C;
    f32 position_x_30;
    f32 position_y_34;
    f32 position_z_38;
    f32 scale_3C;
    s32 angle_40;
    f32 scale_44;
    f32 rate_48;
    f32 color_as_float_4C;
    s32 value_50;
    s32 value_54;
    s32 value_58;
    s16 frame_5C;
    s16 end_frame_5E;
    s16 node_count_60;
    s16 field_62;
    s16 segment_count_64;
    s16 level_count_66;
    u16 field_68;
    u8 flag_6A;
    u8 flag_6B;
    s16 depth_6C;
    s8 field_6E;
    s8 state_6F;
    s8 field_70;
    s8 field_71;
    s8 field_72;
    s8 field_73;
    s16 count_74;
    s16 limit_76;
    u8 pad_78[0x7C - 0x78];
    s32 field_7C;
    Vec4f vector_80;
    Vec4f vector_90;
    Vec4f vector_A0;
    Vec4f vector_B0;
    Vec4f vector_C0;
    Vec4f vector_D0;
    RenderContext context_E0;
    RadialRingMeshBuildNode *head_108;
    RadialRingMeshBuildNode *first_ring_10C;
    RadialRingMeshBuildNode *current_ring_110;
} RadialRingMeshBuildOutput;

typedef struct RadialMeshStepValues {
    u32 first;
    u32 second;
    u32 third;
} RadialMeshStepValues;

typedef struct RadialMeshStepResource {
    u8 pad_00[0x10];
    u32 field_10;
    u8 pad_14[0x30];
    s32 field_44;
} RadialMeshStepResource;

typedef struct RadialMeshStepContainer {
    u8 pad_00[0x10];
    GuestPtr resource_10;
} RadialMeshStepContainer;

typedef struct RadialMeshStepOutput {
    u8 pad_00[0x4];
    RadialMeshStepValues values_04;
    RadialMeshStepValues values_10;
    u8 pad_1c[0x6f - 0x1c];
    s8 state_6f;
} RadialMeshStepOutput;

typedef struct RadialMeshStepRecord {
    u8 pad_000[0x1c8];
    GuestPtr container_1c8;
    u8 pad_1cc[0xc];
    GuestPtr task_1d8;
    u8 pad_1dc[0x1fa - 0x1dc];
    s8 pending_1fa;
    u8 pad_1fb[0x20c - 0x1fb];
    RadialMeshStepValues values_20c;
    u8 pad_218[0x24c - 0x218];
    RadialMeshStepValues values_24c;
    u8 pad_258[0x268 - 0x258];
    GuestPtr output_268;
} RadialMeshStepRecord;

typedef struct RadialMeshStepTask RadialMeshStepTask;
typedef struct RadialMeshStepOwner {
    u8 pad_00[0x19];
    u8 flag_19;
    u8 pad_1a[0xa];
    RadialMeshStepTask *task_24;
} RadialMeshStepOwner;

typedef struct RadialMeshStepTask {
    u8 pad_000[0x1fb];
    u8 flag_1fb;
} RadialMeshStepTask;

typedef struct RadialMeshTaskTwinTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a[6];
    float value_20;
    RadialMeshTaskOwner *owner_24;
} RadialMeshTaskTwinTask;

typedef struct RadialMeshTaskTwinRecord {
    u8 pad_000[0x1a0];
    u32 callback_1a0;
    u8 pad_1a4[0xbc];
    GuestPtr callback_260;
    u8 pad_264[0xb8];
    GuestPtr callback_31c;
} RadialMeshTaskTwinRecord;

typedef struct Vec2 {
    f32 x;
    f32 y;
} Vec2;

typedef struct ProjectedQuad {
    Vec2 first;
    Vec2 second;
    Vec2 third;
    Vec2 fourth;
} ProjectedQuad;

typedef struct WorldQuad {
    Vec3f first;
    Vec3f second;
    Vec3f third;
    Vec3f fourth;
} WorldQuad;

typedef struct TrailSettings {
    u8 pad_00[0x4c];
    u32 use_resource_4c;
    u32 blend_mode_50;
    u8 pad_54[4];
    u32 project_58;
    u8 pad_5c[0x7c - 0x5c];
    u32 color_mode_7c;
    u32 opacity_80;
    u8 pad_84[0xd0 - 0x84];
    u32 angle_step_0_d0;
    u32 angle_step_1_d4;
} TrailSettings;

typedef struct TrailContainer {
    u8 pad_00[0x10];
    unsigned int settings_10 /* guest address: TrailSettings * */;
} TrailContainer;

typedef struct TrailNode TrailNode;
typedef struct TrailNode {
    u8 pad_00[0x0c];
    Vec3f first_0c;
    Vec3f second_18;
    Vec3f first_24;
    Vec3f second_30;
    u32 flags_3c;
    u8 primary_40[4];
    u8 pad_44;
    u8 alternate_45[3];
    u8 pad_48[4];
    s32 resource_index_4c;
    s16 sequence_50;
    u8 pad_52[2];
    s16 edge_54;
    s16 edge_56;
    TrailNode *next_58;
} TrailNode;

typedef struct TrailPacket {
    u32 unused_00;
    u32 unused_04;
    u16 resource_08;
    s16 sequence_0a;
    s16 next_sequence_0c;
    s16 edge_0e;
    s16 next_edge_10;
    s16 pass_12;
    s32 mode_14;
    s32 use_color_18;
    u8 colors_1c[8];
    s16 angles_24[2];
    void *resource_28;
} TrailPacket;

typedef float Matrix4x4[4][4];

typedef struct TrailPushNodeTrailSettings {
    u8 pad_00[0x54];
    u32 wrap_frames_54;
    u32 pad_58;
    s32 primary_r_5c;
    s32 primary_g_60;
    s32 primary_b_64;
    u32 primary_mode_68;
    s32 primary_target_r_6c;
    s32 primary_target_g_70;
    s32 primary_target_b_74;
    u32 width_78;
    u32 alternate_mode_7c;
    u32 pad_80;
    s32 alternate_r_84;
    s32 alternate_g_88;
    s32 alternate_b_8c;
    s32 alternate_target_r_90;
    s32 alternate_target_g_94;
    s32 alternate_target_b_98;
    Vec3f first_offset_9c;
    Vec3f second_offset_a8;
    u32 fade_in_b4;
    u32 max_nodes_b8;
    u32 fade_out_bc;
    u32 sequence_period_c0;
    s32 ramp_in_c4;
    s32 ramp_out_c8;
    s32 lifetime_cc;
} TrailPushNodeTrailSettings;

typedef struct TrailPushNodeTrailNode TrailPushNodeTrailNode;
typedef struct TrailPushNodeTrailNode {
    Vec3f base_00;
    Vec3f edge_a_0c;
    Vec3f edge_b_18;
    Vec3f inner_a_24;
    Vec3f inner_b_30;
    u32 flags_3c;
    union {
        u8 c[4];
        u32 word;
    } primary_40;
    union {
        u8 c[4];
        u32 word;
    } alternate_44;
    s32 frame_timer_48;
    s32 frame_4c;
    s16 sequence_50;
    s16 field_52;
    s16 blend_54;
    s16 blend_56;
    TrailPushNodeTrailNode *next_58;
} TrailPushNodeTrailNode;

typedef struct TrailPushNodeTrailOwner {
    u8 pad_000[0x1c];
    f32 fade_01c;
    u8 pad_020[0x1c8 - 0x20];
    GuestPtr container_1c8;
    u8 pad_1cc[0x1fc - 0x1cc];
    s16 delay_1fc;
    u8 pad_1fe[0x20c - 0x1fe];
    s32 rotation_20c[3];
    u8 pad_218[0x24c - 0x218];
    Vec3f position_24c;
    u8 pad_258[4];
    GuestPtr nodes_25c;
} TrailPushNodeTrailOwner;

typedef struct TrailEffectTaskOwner TrailEffectTaskOwner;
typedef struct TrailEffectTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a[0x20 - 0x1a];
    f32 value_20;
    TrailEffectTaskOwner *owner_24;
} TrailEffectTaskTask;

typedef struct TrailEffectTaskSettings {
    u32 frame_00;
    u8 pad_04[0x48 - 0x04];
    u32 mode_48;
    u8 pad_4c[0xcc - 0x4c];
    u32 delay_cc;
} TrailEffectTaskSettings;

typedef struct TrailEffectTaskRecordTask {
    u8 pad_000[0x1a0];
    s32 ready_1a0;
} TrailEffectTaskRecordTask;

typedef struct TrailEffectTaskNode TrailEffectTaskNode;
typedef struct TrailEffectTaskNode {
    u8 pad_00[0x58];
    TrailEffectTaskNode *next_58;
} TrailEffectTaskNode;

typedef struct TrailEffectTaskResource {
    GuestPtr inner_00;
    u32 count_04;
} TrailEffectTaskResource;

typedef struct TrailEffectTaskResourceInner {
    u8 pad_00[0x8];
    GuestPtr field_08;
} TrailEffectTaskResourceInner;

typedef struct TrailEffectTaskOwner {
    u8 pad_000[0x18];
    u32 flags_18;
    u8 pad_01c[0xe4];
    GuestPtr resource_100;
    u8 pad_104[0x80];
    s32 field_184;
    u8 pad_188[0x40];
    GuestPtr container_1c8;
    u8 pad_1cc[0xc];
    GuestPtr record_task_1d8;
    u8 pad_1dc[0x1e];
    s8 pending_1fa;
    s8 active_1fb;
    s16 delay_1fc;
    u8 pad_1fe[0x5e];
    GuestPtr nodes_25c;
    GuestPtr field_260;
    GuestPtr field_264;
    u8 pad_268[4];
    u8 field_26c;
} TrailEffectTaskOwner;

typedef union Color {
    u8 bytes[4];
    u32 word;
} Color;

typedef struct RouteRibbonDrawNode RouteRibbonDrawNode;
typedef struct RouteRibbonDrawNode {
    Vec3f position;
    f32 width_0c;
    RouteRibbonDrawNode *next_10;
} RouteRibbonDrawNode;

typedef struct Settings {
    s32 count_00;
    u8 pad_04[0x10];
    u32 flags_14;
    u8 pad_18[0x74 - 0x18];
    u32 color_mode_74;
    u32 color0_r_78;
    u32 color0_g_7c;
    u32 color0_b_80;
    f32 outline_84;
    u32 color1_r_88;
    u32 color1_g_8c;
    u32 color1_b_90;
    u8 pad_94[8];
    u32 textured_9c;
    u32 texture_index_a0;
    u8 pad_a4[0x1c];
    u32 perspective_c0;
} Settings;

typedef struct RouteRibbonDrawOwner {
    u8 pad_000[0x2c];
    u32 context_value_2c;
    u8 pad_030[0xd0];
    GuestPtr resource_100;
    u8 pad_104[0x72];
    u16 flags_176;
    u8 pad_178[0x50];
    GuestPtr manager_1c8;
    u8 pad_1cc[0x90];
    GuestPtr nodes_25c;
} RouteRibbonDrawOwner;

typedef struct RouteRibbonDrawRenderState {
    u8 pad_00[8];
    s16 texture_index_08;
    s16 tex_s0_0a;
    s16 tex_s1_0c;
    s16 tex_t0_0e;
    s16 tex_t1_10;
    u16 color_mode_12;
    s32 scale_color_14;
    s32 color_mode_18;
    Color color0_1c;
    Color color1_20;
    s16 coord_s_24;
    s16 coord_t_26;
    void *resource_28;
} RouteRibbonDrawRenderState;

typedef struct RouteRibbonDrawRouteState {
    s32 route_00;
    s32 course_04;
} RouteRibbonDrawRouteState;

typedef struct GeometryScratch {
    Vec3f translation;
    Vec3f transformed;
    Vec2 a;
    Vec2 b;
} GeometryScratch;

typedef struct ProjectionPair {
    Vec2 a;
    Vec2 b;
} ProjectionPair;

typedef enum RouteRibbonDrawBool {
    ROUTE_RIBBON_DRAW_BOOL_FALSE,
    ROUTE_RIBBON_DRAW_BOOL_TRUE
} RouteRibbonDrawBool;

typedef struct TrailLayoutArcNode {
    Vec3f position_00;
    f32 width_0C;
    struct TrailLayoutArcNode *next_10;
} TrailLayoutArcNode;

typedef struct TrailLayoutArcSettings {
    u8 pad_00[0x4C];
    u32 target_4C;
    s32 mode_50;
    Vec3f offset_54;
    f32 base_60;
    f32 jitter_64;
    u32 twist_68;
    u32 bend_6C;
    s32 turn_70;
    u8 pad_74[0x24];
    f32 spread_98;
    u8 pad_9C[0x1C];
    u32 attach_B8;
    f32 reach_BC;
} TrailLayoutArcSettings;

typedef struct TrailLayoutArcOwner {
    u8 pad_000[0x1C8];
    GuestPtr container_1C8;
    u8 pad_1CC[0x10];
    s32 id_1DC;
    u8 pad_1E0[0x2C];
    s32 rotation_20C[3];
    u8 pad_218[0x14];
    u16 count_22C;
    u8 pad_22E[0x1E];
    Vec3f position_24C;
    f32 scale_258;
    GuestPtr nodes_25C;
} TrailLayoutArcOwner;

typedef struct ArcEffectNodesRebuildNode ArcEffectNodesRebuildNode;
typedef struct ArcEffectNodesRebuildNode {
    u8 pad_00[0x10];
    ArcEffectNodesRebuildNode *next_10;
} ArcEffectNodesRebuildNode;

typedef struct ArcEffectNodesRebuildSettings {
    u8 pad_00[0xB0];
    int count_B0;
} ArcEffectNodesRebuildSettings;

typedef struct ArcEffectNodesRebuildSelf {
    u8 pad_000[0x1C8];
    unsigned int manager_1C8 /* guest address: TrailContainer * */;
    u8 pad_1CC[0x22C - 0x1CC];
    u16 count_22C;
    u8 pad_22E[0x258 - 0x22E];
    float inverse_258;
    unsigned int nodes_25C /* guest address: ArcEffectNodesRebuildNode * */;
} ArcEffectNodesRebuildSelf;

typedef struct ArcEffectTaskOwner ArcEffectTaskOwner;
typedef struct ArcEffectTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a[0x20 - 0x1a];
    f32 value_20;
    ArcEffectTaskOwner *owner_24;
} ArcEffectTaskTask;

typedef struct ArcEffectTaskSettings {
    u32 frame_00;
    u8 pad_04[0x10 - 0x04];
    s32 value_10;
    u8 pad_14[0x48 - 0x14];
    u32 mode_48;
    u8 pad_4c[0x94 - 0x4c];
    f32 spread_94;
    u8 pad_98[0xa4 - 0x98];
    u32 timer_min_a4;
    u32 timer_max_a8;
    u32 interval_ac;
    u32 pad_b0;
    u32 delay_b4;
} ArcEffectTaskSettings;

typedef struct ArcEffectTaskOwner {
    u8 pad_000[0x18];
    u32 flags_18;
    u8 pad_01c[0xe4];
    GuestPtr resource_100;
    u8 pad_104[0x80];
    s32 field_184;
    u8 pad_188[0x40];
    GuestPtr container_1c8;
    u8 pad_1cc[0xc];
    GuestPtr record_task_1d8;
    u8 pad_1dc[0x1e];
    s8 pending_1fa;
    s8 active_1fb;
    s16 delay_1fc;
    u8 pad_1fe[0x22c - 0x1fe];
    u16 field_22c;
    u16 timer_22e;
    u16 interval_230;
    u8 pad_232[0x24c - 0x232];
    Vec3f position_24c;
    u8 pad_258[4];
    GuestPtr nodes_25c;
    GuestPtr field_260;
    GuestPtr field_264;
    u8 pad_268[4];
    u8 field_26c;
} ArcEffectTaskOwner;

typedef struct RibbonSegmentTextureIndexSegment {
    u8 pad_00[0x0C];
    Vec3f outer_0C;
    Vec3f inner_18;
    u8 pad_24[0x1C];
    u8 alpha_40;
    u8 pad_41[0x0B];
    s32 frame_4C;
    s16 texture_50;
    u8 pad_52[6];
    struct RibbonSegmentTextureIndexSegment *next_58;
} RibbonSegmentTextureIndexSegment;

typedef struct RibbonSegmentTextureIndexView {
    u8 pad_00[0x18];
    u32 flags_18;
    u8 pad_1C[0x30];
    u32 blend_4C;
    u32 shade_mode_50;
    u8 pad_54[4];
    u32 projected_58;
    u32 red_5C;
    u32 green_60;
    u32 blue_64;
    u8 pad_68[0x2C];
    s32 scroll_x_94;
    s32 scroll_y_98;
} RibbonSegmentTextureIndexView;

typedef struct RibbonSegmentTextureIndexCamera {
    u8 pad_00[0x10];
    unsigned int view_10 /* guest address: RibbonSegmentTextureIndexView * */;
} RibbonSegmentTextureIndexCamera;

typedef struct RibbonSegmentTextureIndexTrail {
    u8 pad_000[0x2C];
    u32 value_2C;
    u8 pad_030[0xD0];
    unsigned int texture_100 /* guest address: void * */;
    u8 pad_104[0x72];
    u16 texture_index_176;
    u8 pad_178[0x50];
    unsigned int camera_1C8 /* guest address: RibbonSegmentTextureIndexCamera * */;
    u8 pad_1CC[0x3C];
    s16 scroll_x_208;
    s16 scroll_y_20A;
    u8 pad_20C[0x50];
    unsigned int segments_25C /* guest address: RibbonSegmentTextureIndexSegment * */;
} RibbonSegmentTextureIndexTrail;

typedef struct RibbonSegmentTextureIndexState {
    u8 pad_00[0x08];
    s16 index_08;
    s16 x_0A;
    s16 y_0C;
    s16 z_0E;
    s16 w_10;
    u16 mode_12;
    s32 color_scale_14;
    s32 color_mode_18;
    u8 color_a_1C[4];
    u8 color_b_20[4];
    s16 offset_x_24;
    s16 offset_y_26;
    void *texture_28;
} RibbonSegmentTextureIndexState;

typedef struct RibbonSegmentTextureIndexRecord {
    u32 words[9];
    u32 value_24;
} RibbonSegmentTextureIndexRecord;

typedef struct RibbonTrailAdvanceNode {
    Vec3f origin_00;
    Vec3f left_0C;
    Vec3f right_18;
    u8 pad_24[0x1C];
    u8 alpha_40;
    u8 pad_41[7];
    s32 step_48;
    s32 frame_4C;
    s16 phase_50;
    s16 field_52;
    u8 pad_54[4];
    struct RibbonTrailAdvanceNode *next_58;
} RibbonTrailAdvanceNode;

typedef struct RibbonTrailAdvanceConfig {
    u8 pad_00[0x54];
    u32 loop_54;
    u8 pad_58[0x10];
    Vec3f left_68;
    Vec3f right_74;
    u32 count_80;
    u32 limit_84;
    u32 fade_88;
    u32 divisor_8C;
} RibbonTrailAdvanceConfig;

typedef struct RibbonTrailAdvanceOwner {
    u8 pad_000[0x1C8];
    GuestPtr resource_1C8;
    u8 pad_1CC[0x40];
    u32 rotation_20C;
    u32 rotation_210;
    u32 rotation_214;
    u8 pad_218[0x34];
    Vec3f position_24C;
    u8 pad_258[4];
    GuestPtr trail_25C;
} RibbonTrailAdvanceOwner;

typedef struct RibbonTrailTaskOwner RibbonTrailTaskOwner;
typedef struct RibbonTrailTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a;
    u8 timer_1b;
    u8 pad_1c[0x04];
    f32 field_20;
    RibbonTrailTaskOwner *owner_24;
} RibbonTrailTaskTask;

typedef struct RibbonTrailTaskSettings {
    u32 kind_00;
    u8 pad_04[0x44];
    u32 mode_48;
    u8 pad_4c[0x44];
    u32 timer_90;
} RibbonTrailTaskSettings;

typedef struct RibbonTrailTaskInner {
    u8 pad_00[0x08];
    GuestPtr field_08;
} RibbonTrailTaskInner;

struct RibbonTrailTaskData1D8 {
    u8 pad_000[0x1a0];
    u32 field_1a0;
    u8 pad_1a4[0xbc];
    GuestPtr field_260;
    u8 pad_264[0xb8];
    GuestPtr field_31c;
};

typedef struct RibbonTrailTaskOwner {
    u8 pad_000[0x18];
    u32 flags_18;
    u8 pad_1c[0xe4];
    GuestPtr data_100;
    u8 pad_104[0x80];
    s32 field_184;
    u8 pad_188[0x40];
    GuestPtr manager_1c8;
    u8 pad_1cc[0x0c];
    GuestPtr data_1d8;
    u8 pad_1dc[0x1e];
    s8 byte_1fa;
    s8 byte_1fb;
    s16 timer_1fc;
    u8 pad_200[0x0a];
    u16 value_208;
    u16 value_20a;
    u8 pad_20c[0x40];
    u8 pad_24c[0x10];
    GuestPtr nodes_25c;
    GuestPtr data_260;
    GuestPtr data_264;
    u8 pad_268[0x04];
    u8 byte_26c;
} RibbonTrailTaskOwner;

typedef struct ChildParticleTaskCulledBlend {
    f32 fade;
    u32 rest[3];
} ChildParticleTaskCulledBlend;

typedef struct ChildParticleTaskCulledSlotList {
    void **slots;
    u32 count;
} ChildParticleTaskCulledSlotList;

typedef struct ChildParticleTaskCulledData {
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
} ChildParticleTaskCulledData;

typedef struct ChildParticleTaskCulledController {
    u8 pad_00[0x10];
    GuestPtr data;
} ChildParticleTaskCulledController;

typedef struct ChildParticleTaskCulledRelation {
    u8 pad_000[0x1A0];
    s32 mode;
} ChildParticleTaskCulledRelation;

typedef struct ChildParticleTaskCulledPayload {
    Vec3f position;
    u8 pad_0c[0x04];
    s32 rotation;
    u8 pad_14[0x04];
    Angles orientation;
    f32 speed;
    f32 acceleration;
    s32 angular_speed;
    s16 tick;
    s16 frame_delay;
    s32 frame;
    f32 matrix[16];
    f32 radius;
    f32 radius_delta;
} ChildParticleTaskCulledPayload;

typedef struct ChildParticleTaskCulledParentPayload {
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
} ChildParticleTaskCulledParentPayload;

typedef struct ChildParticleTaskCulledObject {
    u8 pad_000[0x18];
    u32 flags;
    ChildParticleTaskCulledBlend blend;
    u8 pad_02c[0x0C];
    Vec3f position;
    Angles orientation;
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
} ChildParticleTaskCulledObject;

typedef struct ChildParticleTaskCulledTask ChildParticleTaskCulledTask;
typedef struct ChildParticleTaskCulledTask {
    u32 word_00;
    u8 pad_04[0x04];
    ChildParticleTaskCulledTask *parent;
    u8 pad_10[0x08];
    u8 flags;
    u8 state;
    u8 pad_1a;
    u8 byte_1b;
    u8 pad_1c[0x08];
    ChildParticleTaskCulledObject *object;
} ChildParticleTaskCulledTask;

typedef f32 ChildParticleTaskCulledMatrix[4][4];

_Static_assert(__builtin_offsetof(QuadEffectStepConfig, refresh_44) == 0x44, "parameter word +0x44 keeps its retail offset");
_Static_assert(__builtin_offsetof(QuadEffectStepConfig, start) == 0x8C, "the start keys are at retail +0x8C");
_Static_assert(__builtin_offsetof(QuadEffectStepConfig, end) == 0xFC, "the end keys are at retail +0xFC");
_Static_assert(__builtin_offsetof(QuadEffectStepConfig, frames_18c) == 0x18C, "the frame table is at retail +0x18C");
_Static_assert(__builtin_offsetof(QuadEffectStepHolder, config_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(sizeof(QuadEffectStepRelation) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(QuadEffectStepObject, value_2c) == 0x2C, "actor +0x2C keeps its retail offset");
_Static_assert(__builtin_offsetof(QuadEffectStepObject, texture_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(QuadEffectStepObject, holder_1c8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(QuadEffectStepObject, relation_1d8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(QuadEffectStepObject, restart_1fa) == 0x1FA, "actor +0x1FA keeps its retail offset");
_Static_assert(__builtin_offsetof(QuadEffectStepObject, frame_1fc) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(__builtin_offsetof(QuadEffectStepObject, delay_200) == 0x200, "actor +0x200 keeps its retail offset");
_Static_assert(__builtin_offsetof(QuadEffectStepObject, scroll_u_208) == 0x208, "actor +0x208 keeps its retail offset");
_Static_assert(__builtin_offsetof(QuadEffectStepObject, rotation_20c) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(QuadEffectStepObject, anim_frame_218) == 0x218, "actor +0x218 keeps its retail offset");
_Static_assert(__builtin_offsetof(QuadEffectStepObject, anim_delay_234) == 0x234, "actor +0x234 keeps its retail offset");
_Static_assert(__builtin_offsetof(QuadEffectStepObject, position_24c) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(QuadEffectStepObject, data_25c) == 0x25C, "actor slot +0x25C is retail");
_Static_assert(sizeof(QuadEffectStepObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(QuadEffectStepTask, state_19) == __builtin_offsetof(SkiesTask, state),
               "task state stays at retail +0x19");
_Static_assert(__builtin_offsetof(QuadEffectStepTask, owner_24) == __builtin_offsetof(SkiesTask, slots),
               "task slot 0 is at host +0x28");
_Static_assert(__builtin_offsetof(QuadEffectClockTaskTask, flags_18) == __builtin_offsetof(SkiesTask, flags),
               "task flags stay at retail +0x18");
_Static_assert(__builtin_offsetof(QuadEffectClockTaskTask, owner_24) == __builtin_offsetof(SkiesTask, slots),
               "task slot 0 is at host +0x28");
_Static_assert(__builtin_offsetof(QuadEffectClockTaskClockHolder, clock_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(QuadEffectClockTaskOwner, data_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(QuadEffectClockTaskOwner, clock_holder_1c8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(QuadEffectClockTaskOwner, byte_1fa) == 0x1FA, "actor +0x1FA keeps its retail offset");
_Static_assert(__builtin_offsetof(QuadEffectClockTaskOwner, byte_1fb) == 0x1FB, "actor +0x1FB keeps its retail offset");
_Static_assert(__builtin_offsetof(QuadEffectClockTaskOwner, data_25c) == 0x25C, "actor slot +0x25C is retail");
_Static_assert(sizeof(QuadEffectClockTaskOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RadialRingTintTaskTask, owner_24) == __builtin_offsetof(SkiesTask, slots),
               "task slot 0 is at host +0x28");
_Static_assert(__builtin_offsetof(RadialRingTintTaskClock, field_1C) == 0x1C, "record parameter words keep their retail offsets");
_Static_assert(sizeof(RadialRingTintTaskSub) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(RadialRingTintTaskOwner, clock_holder_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(RadialRingTintTaskOwner, sub_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(RadialRingTintTaskOwner, flag_1FB) == 0x1FB, "actor +0x1FB keeps its retail offset");
_Static_assert(__builtin_offsetof(RadialRingTintTaskOwner, byte_26C) == 0x26C, "actor +0x26C keeps its retail offset");
_Static_assert(sizeof(RadialRingTintTaskOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RadialRingTintTaskData, source_04) == 0x08, "radial_mesh_spread_task reads the id at host +0x08");
_Static_assert(__builtin_offsetof(RadialRingTintTaskData, field_A8) == 0xAC, "radial_mesh_spread_task reads arg_A8 at host +0xAC");
_Static_assert(__builtin_offsetof(RadialRingTintTaskData, field_AC) == 0xB0, "radial_mesh_spread_task reads arg_AC at host +0xB0");
_Static_assert(sizeof(RadialRingTintTaskData) <= 2 * 0xB0, "the payload fits the creator's 2 * size room");
_Static_assert(__builtin_offsetof(RadialRingTintTaskNode, data_24) == __builtin_offsetof(SkiesTask, slots),
               "task slot 0 is at host +0x28");
_Static_assert(__builtin_offsetof(TimelineStepDispatchSpec, loop_0C) == 0x0C, "parameter word +0x0C keeps its retail offset");
_Static_assert(__builtin_offsetof(TimelineStepDispatchSpec, steps_24) == 0x24, "the steps start at retail +0x24");
_Static_assert(__builtin_offsetof(TimelineStepDispatchNode, spec_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(TimelineStepDispatchRoute, node_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(TimelineStepDispatchRoute, pending_1FA) == 0x1FA, "actor +0x1FA keeps its retail offset");
_Static_assert(__builtin_offsetof(TimelineStepDispatchRoute, frame_22E) == 0x22E, "actor +0x22E keeps its retail offset");
_Static_assert(__builtin_offsetof(TimelineStepDispatchRoute, length_230) == 0x230, "actor +0x230 keeps its retail offset");
_Static_assert(__builtin_offsetof(TimelineStepDispatchRoute, owner_268) == 0x268, "actor slot +0x268 is retail");
_Static_assert(sizeof(TimelineStepDispatchRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(TimelineStepDispatchTask, state_19) == __builtin_offsetof(SkiesTask, state),
               "task state stays at retail +0x19");
_Static_assert(sizeof(RadialMeshState0Sub) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(RadialMeshState0Owner, clock_holder_1c8) == 0x1C8, "actor field record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(RadialMeshState0Owner, sub_1d8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(RadialMeshState0Owner, byte_1fa) == 0x1FA, "actor +0x1FA keeps its retail offset");
_Static_assert(__builtin_offsetof(RadialMeshState0Owner, data_25c) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(__builtin_offsetof(RadialMeshState0Owner, record_268) == 0x268, "actor per-kind slot is retail +0x268");
_Static_assert(__builtin_offsetof(RadialMeshState0Owner, byte_26c) == 0x26C, "actor +0x26C keeps its retail offset");
_Static_assert(sizeof(RadialMeshState0Owner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RadialMeshTaskContainer, settings_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(RadialMeshTaskRecord, callback_31c) == 0x31C, "script state +0x31C keeps its retail offset");
_Static_assert(sizeof(RadialMeshTaskRecord) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(RadialMeshTaskNode, next_7c) == 0x88, "retail +0x7C link is at host +0x88 in radial_ring_mesh_build's node view");
_Static_assert(__builtin_offsetof(RadialMeshTaskResource, field_10c) == 0x110, "retail +0x10C is at host +0x110 in radial_ring_mesh_build's output view");
_Static_assert(__builtin_offsetof(RadialMeshTaskOwner, container_1c8) == 0x1C8, "actor field record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(RadialMeshTaskOwner, record_1d8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(RadialMeshTaskOwner, resource_268) == 0x268, "actor per-kind slot is retail +0x268");
_Static_assert(__builtin_offsetof(RadialMeshTaskOwner, field_26c) == 0x26C, "actor +0x26C keeps its retail offset");
_Static_assert(sizeof(RadialMeshTaskOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RadialMeshSetOutputValueChild, value_78) == 0x78, "the output's +0x78 word (radial_ring_mesh_build)");
_Static_assert(__builtin_offsetof(RadialMeshSetOutputValueRoot, child_268) == 0x268, "actor per-kind slot is retail +0x268");
_Static_assert(sizeof(RadialMeshSetOutputValueRoot) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(RadialMeshNodeStartChangeNode) == 0x90, "the host node is 0x90 bytes (radial_ring_mesh_build)");
_Static_assert(__builtin_offsetof(RadialMeshNodeStartChangeActor, output_268) == 0x268, "actor per-kind slot is retail +0x268");
_Static_assert(__builtin_offsetof(RadialRingBlendColourState, color_78) == 0x78, "the blend colour is the output's +0x78 word");
_Static_assert(__builtin_offsetof(Record, drawBlock) == 0x184, "actor +0x184 keeps its retail offset");
_Static_assert(__builtin_offsetof(Record, task) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(sizeof(Record) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(Task) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(RadialMeshLightRingsNode, child_78) == 0x80, "radial_ring_mesh_build's host node: child at host +0x80");
_Static_assert(__builtin_offsetof(RadialMeshLightRingsNode, next_7C) == 0x88, "radial_ring_mesh_build's host node: next at host +0x88");
_Static_assert(sizeof(RadialMeshLightRingsNode) == 0x90, "the host node is 0x90 bytes (retail 0x80)");
_Static_assert(__builtin_offsetof(RadialMeshLightRingsOutput, field_7C) == 0x7C, "output scalars keep their offsets");
_Static_assert(__builtin_offsetof(RadialMeshLightRingsOutput, node_110) == 0x118, "radial_ring_mesh_build's host output: current ring at host +0x118");
_Static_assert(sizeof(RadialMeshLightRingsOutput) == 0x120, "the host output is 0x120 bytes (retail 0x114)");
_Static_assert(__builtin_offsetof(RadialMeshLightRingsRecord, depth_1FC) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(__builtin_offsetof(RadialMeshLightRingsRecord, remaining_22E) == 0x22E, "actor +0x22E keeps its retail offset");
_Static_assert(__builtin_offsetof(RadialMeshLightRingsRecord, delay_230) == 0x230, "actor +0x230 keeps its retail offset");
_Static_assert(__builtin_offsetof(RadialMeshPutOutRingsNode, child_74) == 0x78, "radial_ring_mesh_build's host node: retail +0x74 link at host +0x78");
_Static_assert(__builtin_offsetof(RadialMeshPutOutRingsNode, next_7C) == 0x88, "radial_ring_mesh_build's host node: next at host +0x88");
_Static_assert(sizeof(RadialMeshPutOutRingsNode) == 0x90, "the host node is 0x90 bytes (retail 0x80)");
_Static_assert(__builtin_offsetof(RadialMeshPutOutRingsOutput, spawn_count_74) == 0x74, "output scalars keep their offsets");
_Static_assert(__builtin_offsetof(RadialMeshPutOutRingsOutput, node_110) == 0x118, "radial_ring_mesh_build's host output: current ring at host +0x118");
_Static_assert(sizeof(RadialMeshPutOutRingsOutput) == 0x120, "the host output is 0x120 bytes (retail 0x114)");
_Static_assert(sizeof(RadialRingMeshBuildNode) == 0x90, "the host node is 0x90 bytes (retail 0x80)");
_Static_assert(__builtin_offsetof(Owner, holder_1C8) == 0x1C8, "actor field record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(Owner, color_200) == 0x200, "actor +0x200 keeps its retail offset");
_Static_assert(__builtin_offsetof(Owner, color_202) == 0x202, "actor +0x202 keeps its retail offset");
_Static_assert(__builtin_offsetof(Owner, previous_268) == 0x268, "actor per-kind slot is retail +0x268");
_Static_assert(sizeof(Owner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(RadialRingMeshBuildOutput) == 0x120, "the host output is 0x120 bytes (retail 0x114)");
_Static_assert(__builtin_offsetof(RadialMeshStepResource, field_44) == 0x44, "parameter list +0x44 keeps its retail offset");
_Static_assert(__builtin_offsetof(RadialMeshStepContainer, resource_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(RadialMeshStepRecord, container_1c8) == 0x1C8, "actor field record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(RadialMeshStepRecord, task_1d8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(RadialMeshStepRecord, pending_1fa) == 0x1FA, "actor +0x1FA keeps its retail offset");
_Static_assert(__builtin_offsetof(RadialMeshStepRecord, values_20c) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(RadialMeshStepRecord, values_24c) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(RadialMeshStepRecord, output_268) == 0x268, "actor per-kind slot is retail +0x268");
_Static_assert(sizeof(RadialMeshStepRecord) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RadialMeshStepOwner, task_24) == 0x28, "task slot 0 is host +0x28");
_Static_assert(__builtin_offsetof(RadialMeshTaskTwinRecord, callback_260) == 0x260, "script state callback slot 0 is retail +0x260");
_Static_assert(__builtin_offsetof(RadialMeshTaskTwinRecord, callback_31c) == 0x31C, "script state slot-47 hook is retail +0x31C");
_Static_assert(sizeof(RadialMeshTaskTwinRecord) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(TrailPushNodeTrailOwner, container_1c8) == 0x1C8, "actor field record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(TrailPushNodeTrailOwner, delay_1fc) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(__builtin_offsetof(TrailPushNodeTrailOwner, rotation_20c) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(TrailPushNodeTrailOwner, position_24c) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(TrailPushNodeTrailOwner, nodes_25c) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(sizeof(TrailPushNodeTrailOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(TrailEffectTaskRecordTask) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(sizeof(TrailEffectTaskResource) == 8, "texture lists are 8 bytes");
_Static_assert(__builtin_offsetof(TrailEffectTaskResourceInner, field_08) == 0x08, "texture record resource word is +0x08");
_Static_assert(__builtin_offsetof(TrailEffectTaskOwner, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(TrailEffectTaskOwner, field_184) == 0x184, "actor +0x184 keeps its retail offset");
_Static_assert(__builtin_offsetof(TrailEffectTaskOwner, container_1c8) == 0x1C8, "actor field record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(TrailEffectTaskOwner, record_task_1d8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(TrailEffectTaskOwner, pending_1fa) == 0x1FA, "actor +0x1FA keeps its retail offset");
_Static_assert(__builtin_offsetof(TrailEffectTaskOwner, delay_1fc) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(__builtin_offsetof(TrailEffectTaskOwner, nodes_25c) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(__builtin_offsetof(TrailEffectTaskOwner, field_260) == 0x260, "actor per-kind slot is retail +0x260");
_Static_assert(__builtin_offsetof(TrailEffectTaskOwner, field_264) == 0x264, "actor per-kind slot is retail +0x264");
_Static_assert(__builtin_offsetof(TrailEffectTaskOwner, field_26c) == 0x26C, "actor +0x26C keeps its retail offset");
_Static_assert(sizeof(TrailEffectTaskOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Settings, textured_9c) == 0x9C, "parameter list +0x9C keeps its retail offset");
_Static_assert(__builtin_offsetof(Settings, perspective_c0) == 0xC0, "parameter list +0xC0 keeps its retail offset");
_Static_assert(__builtin_offsetof(RouteRibbonDrawOwner, context_value_2c) == 0x2C, "actor +0x2C keeps its retail offset");
_Static_assert(__builtin_offsetof(RouteRibbonDrawOwner, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(RouteRibbonDrawOwner, flags_176) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(RouteRibbonDrawOwner, manager_1c8) == 0x1C8, "actor field record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(RouteRibbonDrawOwner, nodes_25c) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(sizeof(RouteRibbonDrawOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(TrailLayoutArcSettings, attach_B8) == 0xB8, "parameter list +0xB8 keeps its retail offset");
_Static_assert(__builtin_offsetof(TrailLayoutArcSettings, reach_BC) == 0xBC, "parameter list +0xBC keeps its retail offset");
_Static_assert(__builtin_offsetof(TrailLayoutArcOwner, container_1C8) == 0x1C8, "actor field record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(TrailLayoutArcOwner, id_1DC) == 0x1DC, "actor +0x1DC keeps its retail offset");
_Static_assert(__builtin_offsetof(TrailLayoutArcOwner, rotation_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(TrailLayoutArcOwner, count_22C) == 0x22C, "actor +0x22C keeps its retail offset");
_Static_assert(__builtin_offsetof(TrailLayoutArcOwner, position_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(TrailLayoutArcOwner, scale_258) == 0x258, "actor +0x258 keeps its retail offset");
_Static_assert(__builtin_offsetof(TrailLayoutArcOwner, nodes_25C) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(sizeof(TrailLayoutArcOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ArcEffectTaskOwner, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(ArcEffectTaskOwner, field_184) == 0x184, "actor +0x184 keeps its retail offset");
_Static_assert(__builtin_offsetof(ArcEffectTaskOwner, container_1c8) == 0x1C8, "actor field record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ArcEffectTaskOwner, record_task_1d8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(ArcEffectTaskOwner, pending_1fa) == 0x1FA, "actor +0x1FA keeps its retail offset");
_Static_assert(__builtin_offsetof(ArcEffectTaskOwner, delay_1fc) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(__builtin_offsetof(ArcEffectTaskOwner, field_22c) == 0x22C, "actor +0x22C keeps its retail offset");
_Static_assert(__builtin_offsetof(ArcEffectTaskOwner, interval_230) == 0x230, "actor +0x230 keeps its retail offset");
_Static_assert(__builtin_offsetof(ArcEffectTaskOwner, position_24c) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(ArcEffectTaskOwner, nodes_25c) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(__builtin_offsetof(ArcEffectTaskOwner, field_260) == 0x260, "actor per-kind slot is retail +0x260");
_Static_assert(__builtin_offsetof(ArcEffectTaskOwner, field_264) == 0x264, "actor per-kind slot is retail +0x264");
_Static_assert(__builtin_offsetof(ArcEffectTaskOwner, field_26c) == 0x26C, "actor +0x26C keeps its retail offset");
_Static_assert(sizeof(ArcEffectTaskOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(RibbonTrailAdvanceNode) == 0x60, "the host node is 0x60 bytes (retail 0x5C)");
_Static_assert(__builtin_offsetof(RibbonTrailAdvanceOwner, resource_1C8) == 0x1C8, "actor field record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(RibbonTrailAdvanceOwner, rotation_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(RibbonTrailAdvanceOwner, position_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(RibbonTrailAdvanceOwner, trail_25C) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(sizeof(RibbonTrailAdvanceOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RibbonTrailTaskInner, field_08) == 0x08, "texture record resource word is +0x08");
_Static_assert(__builtin_offsetof(struct RibbonTrailTaskData1D8, field_260) == 0x260, "script state callback slot 0 is retail +0x260");
_Static_assert(__builtin_offsetof(struct RibbonTrailTaskData1D8, field_31c) == 0x31C, "script state slot-47 hook is retail +0x31C");
_Static_assert(sizeof(struct RibbonTrailTaskData1D8) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(RibbonTrailTaskOwner, data_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(RibbonTrailTaskOwner, field_184) == 0x184, "actor +0x184 keeps its retail offset");
_Static_assert(__builtin_offsetof(RibbonTrailTaskOwner, manager_1c8) == 0x1C8, "actor field record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(RibbonTrailTaskOwner, data_1d8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(RibbonTrailTaskOwner, byte_1fa) == 0x1FA, "actor +0x1FA keeps its retail offset");
_Static_assert(__builtin_offsetof(RibbonTrailTaskOwner, timer_1fc) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(__builtin_offsetof(RibbonTrailTaskOwner, value_208) == 0x208, "actor +0x208 keeps its retail offset");
_Static_assert(__builtin_offsetof(RibbonTrailTaskOwner, pad_24c) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(RibbonTrailTaskOwner, nodes_25c) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(__builtin_offsetof(RibbonTrailTaskOwner, data_260) == 0x260, "actor per-kind slot is retail +0x260");
_Static_assert(__builtin_offsetof(RibbonTrailTaskOwner, data_264) == 0x264, "actor per-kind slot is retail +0x264");
_Static_assert(__builtin_offsetof(RibbonTrailTaskOwner, byte_26c) == 0x26C, "actor +0x26C keeps its retail offset");
_Static_assert(sizeof(RibbonTrailTaskOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ChildParticleTaskCulledController, data) == 0x10, "record parameter list is retail +0x10");
_Static_assert(sizeof(ChildParticleTaskCulledRelation) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(ChildParticleTaskCulledParentPayload, frames) == 0x2C, "runtime state frame table is retail +0x2C");
_Static_assert(__builtin_offsetof(ChildParticleTaskCulledParentPayload, matrix) == 0xC0, "runtime state +0xC0 keeps its retail offset");
_Static_assert(sizeof(ChildParticleTaskCulledParentPayload) <= 0x108, "the runtime state is 0x108 bytes (countdown_child_emitter_task)");
_Static_assert(__builtin_offsetof(ChildParticleTaskCulledObject, position) == 0x38, "actor +0x38 keeps its retail offset");
_Static_assert(__builtin_offsetof(ChildParticleTaskCulledObject, resource_e8) == 0xE8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ChildParticleTaskCulledObject, resource_ec) == 0xEC, "actor resource slot is retail +0xEC");
_Static_assert(__builtin_offsetof(ChildParticleTaskCulledObject, word_100) == 0x100, "actor +0x100 keeps its retail offset");
_Static_assert(__builtin_offsetof(ChildParticleTaskCulledObject, half_176) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(ChildParticleTaskCulledObject, position_mode) == 0x184, "actor +0x184 keeps its retail offset");
_Static_assert(__builtin_offsetof(ChildParticleTaskCulledObject, controller) == 0x1C8, "actor field record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ChildParticleTaskCulledObject, relation) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(ChildParticleTaskCulledObject, delay) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(__builtin_offsetof(ChildParticleTaskCulledObject, vector_20c) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(ChildParticleTaskCulledObject, slot) == 0x238, "actor +0x238 keeps its retail offset");
_Static_assert(__builtin_offsetof(ChildParticleTaskCulledObject, offset) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(ChildParticleTaskCulledObject, pending) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(__builtin_offsetof(ChildParticleTaskCulledObject, payload) == 0x260, "actor per-kind slot is retail +0x260");
_Static_assert(__builtin_offsetof(ChildParticleTaskCulledObject, list) == 0x264, "actor per-kind slot is retail +0x264");
_Static_assert(sizeof(ChildParticleTaskCulledObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ChildParticleTaskCulledTask, parent) == 0x08, "task parent is host +0x08 (SkiesTask)");
_Static_assert(__builtin_offsetof(ChildParticleTaskCulledTask, flags) == 0x18, "task flags stay at retail +0x18 (SkiesTask)");
_Static_assert(__builtin_offsetof(ChildParticleTaskCulledTask, byte_1b) == 0x1B, "task +0x1B stays at retail +0x1B (SkiesTask)");
_Static_assert(__builtin_offsetof(ChildParticleTaskCulledTask, object) == 0x28, "task slot 0 is host +0x28 (SkiesTask)");

extern const MatrixWords radial_ring_transform;
extern void skies_frame_rate_born(const void *task);  /* src/features/graphics/frame_rate.c */
extern void skies_frame_rate_piece(unsigned int piece); /* src/features/graphics/frame_rate.c */
extern Vec3f culled_child_particle_pivot;
extern f32 trail_arc_bend_vector[4];
extern ScreenTransitionReleaseTransition screen_transition_grid;
extern ScreenTransitionStartGridStrip screen_transition_wave;
extern u32 event_flag_bits[];
extern CameraProjection camera_projection;
extern RadialRingTintTaskTiming party_route;
extern void *task_layer6;

extern double __fabs(double);
extern s32 texture_list_load_all(ScreenTransitionList *textures);
extern void effect_task_clear_callback(u32 *word);
extern void slot_list_clear_slot(ChildParticleTaskCulledSlotList *list, int slot);
extern void effect_blend_mode_apply(QuadEffectStepData *data, s32 mode, u8 *shade);
extern void *actor_node_pose_sample_at(void *object, s32 mode, f32 *first, s32 first_mode, f32 *second, s32 *second_mode, u32 final_mode);
extern void effect_object_resolve_placement(QuadEffectStepObject *object);
extern void *pair_table_second_word(void **frames, s32 frame, s32 count);
extern void *pair_table_first_word(void **frames, s32 frame, s32 count);
extern void effect_rotation_from_points(Vec3f *from, Vec3f *to, u32 *out, s8 mode, u32 mask);
extern void *effect_parameter_address(FieldActor *owner, u32 index);
extern s32 effect_param_pairs_count(QuadEffectStepObject *object, s32 kind);
extern void *object_texture_list(FieldActor *owner);
extern void effect_quad_draw_projected(f32 scale, TrailPacket *packet, Vec2 *corners, s32 draw_id, s32 mode);
extern void effect_quad_draw_world(TrailPacket *packet, Vec3f *corners, u32 draw_id, s32 mode);
extern s32 particle_emitter_callback13(void);
extern s32 effect_callback0_empty(void);
extern void effect_attach_update(QuadEffectStepObject *object, QuadEffectStepRelation *relation);
extern void effect_attach_apply_if_fixed(FieldActor *owner);
extern void attached_particle_place_draw(ChildParticleTaskCulledObject *self, ChildParticleTaskCulledObject *parent);
extern int point_push_from_centre(Vec3f *point, Vec3f *center, s32 planar, f32 distance);
extern void route_task_release(QuadEffectClockTaskTask *task);
extern void *field_record_spawned_object(s32 identifier);
extern s32 script_actor_step(QuadEffectStepObject *object);
extern void script_handler_install(RadialRingTintTaskOwner *owner, s32 id, void *callback);
extern void actor_script_state_free(QuadEffectClockTaskOwner *owner);
extern void actor_script_state_create(MotionLightEffectSetupTask *task);
extern void *actor_script_target(void *root);
extern u8 *actor_find_by_id(u16 identifier);
extern s32 actor_poll_sync_record(QuadEffectClockTaskOwner *owner);
extern void draw_context_pop(s32 mode);
extern int draw_context_push(const void *record);
extern void draw_context_init_default(void *state);
extern void arena_free_list0(void *resource);
extern void *arena_allocate_counted_list0(u32 count, u32 size);
extern void vector_rotate_by_angles(const void *input, void *output, s32 x, s32 y, s32 z);
extern ScreenTransitionStartGridTask *task_create_payload_after_parent(void *owner, void *callback, s32 size);
extern void capture_copy_frame(void);
extern void texture_cache_release_list(void *resource, s32 mode);
extern void texture_cache_register_list(void *resource);
extern s32 texture_cache_next_serial(void);
extern void fn_8024E020(void);
extern void fn_8024E938(u16, u16, u16, u16);
extern void fn_8024EA04(u16, u16, u32, int);
extern void fn_8024F2F0(void *, int);
extern s32 fn_8025A1A4(f32 value);
extern int game_rand(void);
extern f64 fn_802629F0(f64 value, f64 power);
extern void light_bank1_to_view_space(void);
extern void primitive_end_coloured_strip_3d(void);
extern void primitive_draw_coloured_strip_3d(ColouredVertex *,s32);
extern void primitive_begin_coloured_strip_3d(s32);
extern void primitive_coloured_strip_3d(void *vertices, s32 count, s32 matrix_id);
extern void primitive_textured_strip_3d(void *vertices, s32 count, s32 matrix_id);
extern void light_bank2_to_view_space(void);
extern void primitive_textured_strip_2d(ScreenTransitionGridDrawEntry *entries, int count, int mode);
extern f32 angle_cosine_16bit(s32 angle);
extern f32 angle_sine_16bit(s32 angle);
extern float math_signed_sqrt(double);
extern void render_matrix_transform_point(void *,Vec3f *,Vec3f *);
extern void render_matrix_transform_direction(void *matrix, const Vec3f *input, Vec3f *output);
extern void render_matrix_copy_current_out(void *);
extern void render_matrix_get_translation(void *matrix, Vec3f *output);
extern void render_matrix_multiply(void *,void *);
extern void render_matrix_project_to_screen(void *matrix, const Vec3f *input, Vec2 *output);
extern void render_matrix_rotate_x(void *matrix, s32 angle);
extern void render_matrix_rotate_zyx(void *matrix, s32 x, s32 y, s32 z);
extern void render_matrix_rotate_y(void *,s32);
extern void render_matrix_rotate_yxz(void *matrix, s32 x, s32 y, s32 z);
extern void render_matrix_copy(void *,void *);
extern void render_matrix_translate(void *matrix, f32 x, f32 y, f32 z);
extern void render_matrix_set_identity(void *matrix);
extern void render_matrix_clear_translation(void *matrix);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void render_matrix_current_rotate_euler(void *rotation, s32 mode);
extern void render_matrix_current_scale(Vec3f *);
extern void render_matrix_current_translate(void *position);
extern void render_set_clamped_wrap(s32 mode);
extern void render_set_texture_filter(s32 value);
extern void render_set_depth_test(s32,s32,s32);
extern s32 render_texture_release_by_key(u32 owner);
extern void render_texture_fill_name(void *name_record, void *name, s32 texture_record, s32 flags);
extern void render_texture_fill_descriptor(void *descriptor, void *image, s32 format, s32 width, s32 height);
extern s32 render_texture_bind_by_key(u32);
extern unsigned char *render_texture_get_error(void);
extern s32 render_texture_invalidate_entry(u32);
extern s32 render_texture_bind_current_list(s32 index);
extern s32 render_texture_select_list(void *);
extern void *block_copy_words(void *destination, const void *source, u32 count);
extern void *memcpy(void *destination, const void *source, u32 length);
extern void *memset(void *destination, int value, u32 size);

void radial_mesh_spread_task(RadialMeshSpreadTaskTask *task);
void hex_cell_number(s32 cell, s32 *neighbors);
void screen_transition_grid_draw(void);
void screen_transition_swirl(void);
void *screen_transition_start_grid(f32 depth, f32 steps, f32 scale, f32 limit, f32 speed, int mode_wide, int flagged_wide);
void screen_transition_create_capture(void);
void screen_transition_wave_draw(void);
void screen_transition_release(void);
void *screen_transition_start_wave(f32 depth, f32 x, f32 y, f32 turns, f32 speed, int mode_wide, int flagged_wide);
void screen_transition_release_and_clear(void);
void screen_transition_reset(void);
void screen_transition_task(ScreenTransitionTaskTask *task);
void quad_effect_step(QuadEffectStepTask *task, QuadEffectStepObject *object);
void motion_light_effect_setup(MotionLightEffectSetupTask *task, FieldActor *owner);
void quad_effect_clock_task(QuadEffectClockTaskTask *task, QuadEffectClockTaskOwner *owner);
void radial_ring_tint_task(RadialRingTintTaskTask *task);
void timeline_step_dispatch(TimelineStepDispatchTask *task, TimelineStepDispatchRoute *route);
void timeline_effect_task(TimelineEffectTaskTask *task);
void radial_mesh_state0(RadialMeshState0Task *task, RadialMeshState0Owner *owner);
void radial_mesh_task(RadialMeshTaskTask *task);
void radial_mesh_set_output_value(RadialMeshSetOutputValueRoot* root, void* value);
int radial_mesh_node_start_change(RadialMeshNodeStartChangeActor *actor, int index, int amount, int value_word, f32 weight);
int radial_mesh_node_reset(RadialMeshNodeStartChangeActor *actor, int index, int value_word);
u32 radial_ring_blend_colour(RadialRingBlendColourState *state, f32 amount, u32 color, int preserve_alpha);
void radial_mesh_draw_nodes(Record *record,Output *output);
void radial_mesh_light_rings(RadialMeshLightRingsRecord *record, RadialMeshLightRingsOutput *output);
void radial_mesh_pulse_step(RadialMeshPulseStepRecord *record, RadialMeshPulseStepOutput *output);
void radial_mesh_put_out_rings(RadialMeshLightRingsRecord *record, RadialMeshPutOutRingsOutput *output);
void radial_mesh_reset_nodes(RadialMeshResetNodesRecord *record, RadialMeshResetNodesOutput *output);
void radial_ring_mesh_build(Owner *owner, RadialRingMeshBuildOutput *output);
void radial_mesh_step(RadialMeshStepOwner *owner, RadialMeshStepRecord *record);
void radial_mesh_task_twin(RadialMeshTaskTwinTask *task);
void trail_effect_draw(FieldActor *owner);
void trail_push_node(TrailPushNodeTrailOwner *owner);
void trail_effect_task(TrailEffectTaskTask *task);
void route_ribbon_draw(RouteRibbonDrawOwner *owner);
void trail_layout_arc(TrailLayoutArcOwner *owner);
void arc_effect_nodes_rebuild(ArcEffectNodesRebuildSelf *self);
void arc_effect_task(ArcEffectTaskTask *task);
void ribbon_segment_texture_index(RibbonSegmentTextureIndexTrail *trail);
void ribbon_trail_advance(RibbonTrailAdvanceOwner *owner);
void ribbon_trail_task(RibbonTrailTaskTask *task);
void child_particle_task_culled(ChildParticleTaskCulledTask *task);

/* --- 0x800AE300: task that spreads a change across hexagonal cells --- */

static inline s32 radial_mesh_spread_task_contains(RadialMeshSpreadTaskPayload *payload, s32 value)
{
    s32 n = payload->count_A0;

    do {
        n--;
        if (n < 0) {
            return 0;
        }
    } while (value != payload->list_0C[n]);
    return 1;
}

/*
 * radial_mesh_spread_task: task that spreads a change across hexagonal cells.
 *
 * Game: starts the change at one cell, then each step at every neighbour of the cells reached so
 *   far, for a number of steps.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void radial_mesh_spread_task(RadialMeshSpreadTaskTask *task)
{
    RadialMeshSpreadTaskOwner *parent = task->parent_08;
    RadialMeshSpreadTaskPayload *payload = task->payload_24;
    RadialMeshSpreadTaskOwner *owner;
    s32 k;
    s32 j;
    s32 count;
    s32 results[6];

    if ((parent->flags_18 & 0x40) || ((owner = payload->owner_00)->flags_18 & 0x40)) {
        task->flags_18 |= 0x40;
        return;
    }

    switch (task->state_19) {
    case 0:
        radial_mesh_node_start_change(owner->object_24, payload->first_04, payload->arg_A8, payload->arg_AC, 1.0f);
        payload->list_0C[payload->count_A0++] = payload->first_04;
        task->state_19++;
        break;
    case 1:
        count = payload->count_A0;
        for (k = 0; k < count; k++) {
            hex_cell_number(payload->list_0C[k], results);
            for (j = 0; j < 6; j++) {
                if (!radial_mesh_spread_task_contains(payload, results[j])) {
                    radial_mesh_node_start_change(payload->owner_00->object_24, results[j], payload->arg_A8, payload->arg_AC, 0.25f * (f32)payload->countdown_08);
                    payload->list_0C[payload->count_A0++] = results[j];
                }
            }
        }
        task->state_19++;
        break;
    case 2:
        payload->countdown_08--;
        if (payload->countdown_08 != 0) {
            task->state_19 = 1;
        } else {
            task->flags_18 |= 0x40;
        }
        break;
    }
}

/* --- 0x800AE4E0: hexagonal cell numbering --- */

/*
 * Hexagonal cell numbering: cell 0 is the centre and ring r (r >= 1) holds cells
 * ring_first(r) .. ring_last(r), 6r cells numbered around the ring.
 */
static inline s32 hex_cell_number_ring_first(s32 ring)
{
    s32 i;
    s32 sum;

    if (ring == 0) {
        return 0;
    }
    sum = 1;
    for (i = 1; i < ring; i++) {
        sum += i * 6;
    }
    return sum;
}

static inline s32 hex_cell_number_ring_last(s32 ring)
{
    s32 i;
    s32 sum;

    if (ring == 0) {
        return 0;
    }
    sum = 0;
    for (i = 1; i <= ring; i++) {
        sum += i * 6;
    }
    return sum;
}

static inline s32 hex_cell_number_ring_next(s32 cell, s32 ring)
{
    return (cell == hex_cell_number_ring_last(ring)) ? hex_cell_number_ring_first(ring) : cell + 1;
}

static inline s32 hex_cell_number_ring_prev(s32 cell, s32 ring)
{
    return (cell == hex_cell_number_ring_first(ring)) ? hex_cell_number_ring_last(ring) : cell - 1;
}

/*
 * Writes the six neighbours of hex cell `cell` to neighbors[0..5] (a copy of storm_hex_cell_number in the radial_mesh_spread_task unit). Cell 0 yields 1..6. Otherwise the cell's ring
 * and its index along the ring select the inner-ring and outer-ring cells at the same angular position. A cell
 * on a corner of its ring (index * 6 divisible by the ring size) has one inner neighbour, its two ring neighbours
 * and three outer neighbours; an edge cell has two inner, two ring and two outer neighbours.
 */
void hex_cell_number(s32 cell, s32 *neighbors)
{
    s32 ring;
    s32 rest;
    s32 step;
    s32 index;
    s32 count;

    if (cell == 0) {
        neighbors[0] = 1;
        neighbors[1] = 2;
        neighbors[2] = 3;
        neighbors[3] = 4;
        neighbors[4] = 5;
        neighbors[5] = 6;
        return;
    }

    ring = 0;
    rest = cell;
    step = 6;
    while (rest > 0) {
        rest -= step;
        ring++;
        step += 6;
    }
    index = cell - hex_cell_number_ring_first(ring);
    count = ring * 6;
    if ((index * 6) % count != 0) {
        neighbors[0] = (index * ((ring - 1) * 6)) / count + hex_cell_number_ring_first(ring - 1);
        neighbors[1] = hex_cell_number_ring_next(neighbors[0], ring - 1);
        neighbors[2] = hex_cell_number_ring_next(cell, ring);
        neighbors[3] = hex_cell_number_ring_prev(cell, ring);
        neighbors[4] = (index * ((ring + 1) * 6)) / count + hex_cell_number_ring_first(ring + 1);
        neighbors[5] = hex_cell_number_ring_next(neighbors[4], ring + 1);
    } else {
        neighbors[0] = (index * ((ring - 1) * 6)) / count + hex_cell_number_ring_first(ring - 1);
        neighbors[1] = hex_cell_number_ring_next(cell, ring);
        neighbors[2] = hex_cell_number_ring_prev(cell, ring);
        neighbors[3] = (index * ((ring + 1) * 6)) / count + hex_cell_number_ring_first(ring + 1);
        neighbors[4] = hex_cell_number_ring_next(neighbors[3], ring + 1);
        neighbors[5] = hex_cell_number_ring_prev(neighbors[3], ring + 1);
    }
}

/* --- 0x800AF780: draw the grid screen transition --- */

/*
 * screen_transition_grid_draw: draw the grid screen transition.
 *
 * Game: captures the frame on the first call, then draws it as a grid of quads whose depth falls
 *   with distance from the centre; releases the transition after its frame limit.
 * In: none.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void screen_transition_grid_draw(void) {
    int offset;
    int i;
    int entry_count;
    u32 sequence;
    ScreenTransitionGridDrawEntry *entry;
    ScreenTransitionGridDrawState *grid;
    ScreenTransitionGridDrawState *state;
    f32 dx;
    f32 scale;
    f32 dy;
    f32 distance;

    draw_context_push(&((unsigned char *)&screen_transition_render)[4]);
    state = &(*(ScreenTransitionGridDrawState *)&screen_transition_grid);
    if (state->sequence == 0) {
        capture_copy_frame();
    }

    grid = &(*(ScreenTransitionGridDrawState *)&screen_transition_grid);
    entry_count = grid->count * grid->count * 4;
    i = 0;
    offset = 0;
    while (i < entry_count) {
        entry = (ScreenTransitionGridDrawEntry *)((unsigned char *)grid->entries + offset);
        scale = grid->scale;
        dx = scale * (entry->x - 320.0f);
        dy = scale * (entry->y - 240.0f);
        dx *= dx;
        dy *= dy;
        distance = dx + dy;
        if (distance != 0.0f) {
            entry->depth = grid->default_depth / distance;
        } else {
            entry->depth = grid->default_depth;
        }

        if (i % 4 == 3) {
            ((void (*)(void *))render_texture_bind_by_key)((void *)0x1869E);
            primitive_textured_strip_2d(&grid->entries[i - 3], 4, 0);
        }
        offset += sizeof(ScreenTransitionGridDrawEntry);
        i++;
    }

    sequence = (*(ScreenTransitionGridDrawState *)&screen_transition_grid).sequence + 1;
    (*(ScreenTransitionGridDrawState *)&screen_transition_grid).sequence = sequence;
    if (sequence >= (*(ScreenTransitionGridDrawState *)&screen_transition_grid).limit) {
        screen_transition_release();
    }
    ((void (*)(void *))draw_context_pop)(0);
}

/* --- 0x800AF8F8: screen transition over a captured frame (battle-intro swirl) --- */

/*
 * Departure from the decomp: the decomp's view of screen_transition_render read the
 * texture list as a pointer at host +0x50 while screen_transition_create_capture's view put it at +0x58,
 * and followed the list's name record (+0x00), the record's cache record (+0x08), the
 * cache record's slot (+0x0C) and the texture's texels (slot +0x20) as 8-byte
 * pointers; all of them are retail-layout records whose words hold guest addresses
 * (texture_list_load_all, render_texture_bind_record_to_entry, render_texture_bind_by_key, render_texture_init_gx_object). Here the block is the
 * generated host layout and those words are followed as guest addresses
 * (screen_transition.h, guest.h).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Applies the module's render context. While the transition runs it draws the 640 x
 * 480 quad (scaled out for modes 4 and 5) faded by the remaining sequence through
 * math_signed_sqrt, alternating between the capture texture and texture 0x1869E each frame
 * while a buffer exists (flag 0x10). With flag 0x10 set it selects the capture list,
 * invalidates the cached texture and copies the 1024 x 512 frame into the texture's
 * texels; otherwise it calls capture_copy_frame. It then draws the white 640 x 480 quad with
 * texture 0x1869E, advances the sequence (ending the transition, screen_transition_release, at its
 * limit) and restores the render context.
 */

/* The texture the list's one name record is bound to: its cache record's slot. */
static inline ScreenTransitionSlot *image_of(ScreenTransitionList *list)
{
    ScreenTransitionName *name = HOST(list->entries_00);
    ScreenTransitionCacheRecord *record = HOST(name->record_08);
    return HOST(record->slot_0C);
}

/*
 * screen_transition_swirl: draws the screen transition over a captured copy of the frame.
 *
 * Game: the battle-intro swirl (and the module's other transition modes): the last field
 *   frame, captured into a 1024x512 texture, drawn as a 640x480 quad that fades out.
 * In: none (the module's block screen_transition_grid/screen_transition_render: depth, mode, flags, sequence,
 *   capture texture list).
 * Out: nothing.
 * Side effects: draws the quad (scaled out for modes 4 and 5) and the white quad with texture
 *   0x1869E; with flag 0x10 invalidates the capture texture and copies the frame into its
 *   texels, otherwise captures through capture_copy_frame; advances the sequence and ends the
 *   transition (screen_transition_release) at its limit.
 * Confirmed: a run against Dolphin at port frame 8853: the swirl showed a magnified corner
 *   (the deck floor and rail) until the port's texture copy wrote one to one; mean pixel
 *   difference 21-26 before, 2-3 after. The function's
 *   guest-address views are in the header.
 */
void screen_transition_swirl(void) {
    Vertex quad[4];
    float depth = (*(Transition *)&screen_transition_grid).depth;
    Transition *state;
    u32 sequence;
    quad[0].x = quad[1].x = 0.0f;
    quad[2].x = quad[3].x = 640.0f;
    quad[0].y = quad[2].y = 0.0f;
    quad[1].y = quad[3].y = 480.0f;
    quad[0].z = quad[1].z = quad[2].z = quad[3].z = depth;
    quad[0].u = quad[1].u = 0.0f;
    quad[2].u = quad[3].u = 0.625f;
    quad[0].v = quad[2].v = 0.0f;
    quad[1].v = quad[3].v = 0.9375f;
    draw_context_push(screen_transition_render.state_04);
    state = &(*(Transition *)&screen_transition_grid);
    sequence = state->sequence;
    if (sequence != 0) {
        switch (state->mode) {
        case 4:
        case 5: {
            float amount = state->scale - 1.0f;
            float x = 320.0f * amount;
            float y = 240.0f * amount;
            quad[0].x = quad[1].x = -x;
            quad[2].x = quad[3].x = 640.0f + x;
            quad[0].y = quad[2].y = -y;
            quad[1].y = quad[3].y = 480.0f + y;
            break;
        }
        }
        quad[0].color = quad[1].color = quad[2].color = quad[3].color =
            ((u32)(int)(255.0f * math_signed_sqrt((float)((*(Transition *)&screen_transition_grid).limit - sequence) /
                                             (1.0f + (float)(*(Transition *)&screen_transition_grid).limit)))
             << 24) |
            0xFFFFFFu;
        if (screen_transition_render.resource_34 != 0) {
            if (screen_transition_render.flags_00 & 0x10) {
                render_texture_bind_by_key((u32)screen_transition_render.id_38);
                primitive_textured_strip_2d(quad, 4, 1);
                screen_transition_render.flags_00 &= ~0x10u;
            } else {
                render_texture_bind_by_key(0x1869E);
                primitive_textured_strip_2d(quad, 4, 1);
                screen_transition_render.flags_00 |= 0x10;
            }
        } else {
            render_texture_bind_by_key(0x1869E);
            primitive_textured_strip_2d(quad, 4, 1);
        }
    }
    if (screen_transition_render.flags_00 & 0x10) {
        ScreenTransitionList *resource = &screen_transition_render.list_48;
        skies_scene_barrier(); /* port: the frame is read: what waits is drawn first (decision 0054) */
        render_texture_select_list(resource);
        render_texture_invalidate_entry(0);
        fn_8024E020();
        fn_8024E938(0, 0, 1024, 512);
        fn_8024EA04((u16)image_of(resource)->width_10,
                    (u16)image_of(resource)->height_14,
                    image_of(resource)->format_04, 0);
        fn_8024F2F0(HOST(image_of(resource)->pixels_20), 1);
    } else
        capture_copy_frame();
    quad[0].x = quad[1].x = 0.0f;
    quad[2].x = quad[3].x = 640.0f;
    quad[0].y = quad[2].y = 0.0f;
    quad[1].y = quad[3].y = 480.0f;
    quad[0].z = quad[1].z = quad[2].z = quad[3].z = depth;
    quad[0].color = quad[1].color = quad[2].color = quad[3].color = 0xFFFFFFFFu;
    if (screen_transition_render.resource_34 != 0) {
        if (screen_transition_render.flags_00 & 0x10) {
            render_texture_bind_by_key(0x1869E);
            primitive_textured_strip_2d(quad, 4, 0);
        } else {
            render_texture_bind_by_key(0x1869E);
            primitive_textured_strip_2d(quad, 4, 0);
        }
    } else {
        render_texture_bind_by_key(0x1869E);
        primitive_textured_strip_2d(quad, 4, 0);
    }
    if ((state->sequence = state->sequence + 1) >= (*(Transition *)&screen_transition_grid).limit)
        screen_transition_release();
    ((void (*)(void *))draw_context_pop)(0);
}

/* --- 0x800AFCC0: start a capture or grid screen transition --- */

#define RELEASE(slot) if (slot) { arena_free_list0(slot); slot = 0; }

/* The screen-transition module's private state (owned by the screen_transition_reset
 * unit); addressing all three from one section base needs the objects to be
 * translation-unit-local here as in retail. */

static inline f32 screen_transition_start_grid_rate(double value)
{
    if (0.0f == (f32)value) {
        return 0.033333335f;
    }
    return 1.0f / (f32)value;
}

/* Retail tests each slot twice (outer guard plus the release macro). */

/* Matching-only emission-order aid: the unit's earlier functions touch the
 * first record before this one, which fixes the retail layout; the function
 * selector drops this helper's text. */
ScreenTransitionStartGridTransition *screen_transition_start_grid_state(void)
{
    return &(*(ScreenTransitionStartGridTransition *)&screen_transition_grid);
}

/*
 * screen_transition_start_grid: start a capture or grid screen transition.
 *
 * Game: frees the last transition, stores the settings and, for mode 6, builds the grid of quads
 *   over the 640 by 480 screen; creates the transition task if none runs.
 * In: depth, steps, scale, frame limit, cells a side, mode, a filter flag.
 * Out: nothing useful.
 * Side effects: allocates; spawns screen_transition_task.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void *screen_transition_start_grid(f32 depth, f32 steps, f32 scale, f32 limit, f32 speed, int mode_wide, int flagged_wide)
{ s8 mode = (s8)mode_wide; s8 flagged = (s8)flagged_wide; /* skies: narrowed on entry, as on PowerPC */
    ScreenTransitionStartGridTransition *state;
    ScreenTransitionStartGridTask *task;
    s32 row;
    s32 col;
    s32 quad;
    f32 base;
    f32 v0;
    f32 v1;
    f32 y0;
    f32 y1;
    f32 x0;
    f32 x1;
    f32 width;
    f32 height;

    if (screen_transition_wave.vertices) {
        RELEASE(screen_transition_wave.vertices);
    }
    if ((*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries) {
        RELEASE((*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries);
    }

    state = &(*(ScreenTransitionStartGridTransition *)&screen_transition_grid);
    state->count = (s16)speed;
    state->a = 0;
    state->b = (s16)steps;
    state->sequence = 0;
    state->scale = scale;
    state->depth = depth;
    state->mode = mode;

    switch (state->mode) {
    case 5:
        screen_transition_create_capture();
        break;
    case 6:
        state->scale = screen_transition_start_grid_rate(scale);
        (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries = arena_allocate_counted_list0(1, fn_8025A1A4(24.0f * (4.0f * (speed * speed))));
        width = 640.0f / speed;
        height = 480.0f / speed;
        for (row = 0; (f32)row < speed; row++) {
            base = 4.0f * ((f32)row * speed);
            y0 = (f32)row * height;
            v0 = 0.001953125f * y0;
            y1 = (f32)(row + 1) * height;
            v1 = 0.001953125f * y1;
            for (col = 0; (f32)col < speed; col++) {
                quad = (s32)(base + (f32)(col * 4));
                (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries[quad + 0].x = (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries[quad + 1].x = x0 = (f32)col * width;
                (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries[quad + 2].x = (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries[quad + 3].x = x1 = (f32)(col + 1) * width;
                (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries[quad + 0].y = (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries[quad + 2].y = y0;
                (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries[quad + 1].y = (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries[quad + 3].y = y1;
                (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries[quad + 0].z = (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries[quad + 1].z = (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries[quad + 2].z = (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries[quad + 3].z = depth;
                (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries[quad + 0].u = (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries[quad + 1].u = 0.0009765625f * x0;
                (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries[quad + 2].u = (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries[quad + 3].u = 0.0009765625f * x1;
                (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries[quad + 0].v = (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries[quad + 2].v = v0;
                (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries[quad + 1].v = (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries[quad + 3].v = v1;
                (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries[quad + 0].color = (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries[quad + 1].color = (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries[quad + 2].color = (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).entries[quad + 3].color = 0xFFFFFFFF;
            }
        }
        break;
    }

    if (flagged) {
        (*(ScreenTransitionRender *)&screen_transition_render).flags_00 |= 8;
    }
    if (!limit) {
        (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).limit = 30;
    } else {
        (*(ScreenTransitionStartGridTransition *)&screen_transition_grid).limit = (s16)limit;
    }
    if (state->b == 0) {
        state->b = 1;
    }
    (*(ScreenTransitionRender *)&screen_transition_render).flags_00 |= 1;
    if ((*(ScreenTransitionRender *)&screen_transition_render).flags_00 & 1) {
        if (!((*(ScreenTransitionRender *)&screen_transition_render).flags_00 & 4)) {
            task = task_create_payload_after_parent(task_layer6, screen_transition_task, 0x28);
            if (task) {
                task->payload_24 = task->storage_28;
                task->payload_24[0] = 0;
                task->payload_24[1] = 1;
                (*(ScreenTransitionRender *)&screen_transition_render).flags_00 |= 4;
            }
        }
    }
}

/* --- 0x800B016C: create the screen-transition capture texture --- */

/*
 * Departure from the decomp: the decomp's view of screen_transition_render gave the name record, the texture list
 * and the descriptor 8-byte pointers, which put the list at host +0x58 (screen_transition_swirl
 * reads it at +0x50), stored the list's entries as a host pointer that texture_list_load_all
 * reads as a retail {entries, count} list, and had render_texture_fill_descriptor write the descriptor
 * at host +0x68, past the 0xA0-byte block (config/retail_data.json). Here the block is
 * the generated host layout and the records in it keep their retail shape
 * (screen_transition.h): the list's entries word holds the name record's guest
 * address (guest.h).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Allocates a 1 MiB texel buffer; on success takes a texture id (texture_cache_next_serial), fills
 * a 1024 x 512 format-6 descriptor over the buffer (render_texture_fill_descriptor) and a name record
 * for it (render_texture_fill_name, flags 0x08800000), points the one-entry list at the record and
 * loads it (texture_list_load_all). On failure it keeps the error code (render_texture_get_error's word 2),
 * releases the id (render_texture_release_by_key) and the buffer; otherwise it clears the error.
 */

void screen_transition_create_capture(void) {
    screen_transition_render.resource_34 = arena_allocate_counted_list0(1, 0x100000);
    if (screen_transition_render.resource_34 != 0) {
        screen_transition_render.id_38 = texture_cache_next_serial();
        render_texture_fill_descriptor(screen_transition_render.descriptor_50,
                    screen_transition_render.resource_34, 6, 0x400, 0x200);
        render_texture_fill_name(&screen_transition_render.registration_3C,
                    screen_transition_render.descriptor_50,
                    screen_transition_render.id_38, 0x08800000);
        screen_transition_render.list_48.entries_00 = GUEST(&screen_transition_render.registration_3C);
        screen_transition_render.list_48.count_04 = 1;

        if (texture_list_load_all(&screen_transition_render.list_48) < 0) {
            screen_transition_render.error_2C = ((s32 *)render_texture_get_error())[2];
            render_texture_release_by_key((u32)screen_transition_render.id_38);
            if (screen_transition_render.resource_34 != 0) {
                arena_free_list0(screen_transition_render.resource_34);
                screen_transition_render.resource_34 = 0;
            }
        } else {
            screen_transition_render.error_2C = 0;
        }
    }
}

/* --- 0x800B0278: draw the wave screen transition --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * screen_transition_wave_draw: draw the wave screen transition.
 *
 * Game: redraws the captured frame as strips whose texture edge follows a sine wave, horizontal or
 *   vertical by mode, with a second darker pass in modes 2 and 3; advances the two phases.
 * In: none.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void screen_transition_wave_draw(void)
{
    f32 base;
    f32 ratio;
    f32 freq;
    f32 wave_value;
    f32 height;
    s32 i;
    f32 amp;
    ScreenTransitionStartGridVertex *pair;
    f32 scale_uv;
    f32 step = 0.0f;

    pair = (*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).vertices_00;
    switch ((*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).state_06) {
    case 2:
        step = -0.01f;
    case 0:
        base = 0.25f * (0.0049087387f * (*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).scale_08);
        ratio = 1280.0f / (f32)(*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).count_04;
        freq = base * ratio;
        amp = 0.001953125f * (*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).height_0C;
        scale_uv = 0.9375f;
        {
        for (i = 0; i < (*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).count_04; i += 2) {
            wave_value = amp * angle_sine_16bit((s32)(10430.37835 * (freq * (f32)i + (*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).phase_10)));
            if (wave_value > 0.0f) {
                pair[0].v = wave_value;
                pair[0].z += step;
                pair[1].v = 0.9375f;
                pair[1].z += step;
                pair += 2;
            } else {
                pair[0].v = 0.0f;
                pair[0].z += step;
                pair[1].v = 0.9375f + wave_value;
                pair[1].z += step;
                pair += 2;
            }
        }
        }
        break;
    case 3:
        step = -0.01f;
    case 1:
        base = 0.25f * (0.006544984f * (*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).scale_08);
        ratio = 960.0f / (f32)(*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).count_04;
        freq = base * ratio;
        amp = 0.0009765625f * (*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).height_0C;
        scale_uv = 0.625f;
        {
        for (i = 0; i < (*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).count_04; i += 2) {
            wave_value = amp * angle_sine_16bit((s32)(10430.37835 * (freq * (f32)i + (*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).phase_10)));
            if (wave_value > 0.0f) {
                pair[0].u = wave_value;
                pair[0].z += step;
                pair[1].u = 0.625f;
                pair[1].z += step;
                pair += 2;
            } else {
                pair[0].u = 0.0f;
                pair[0].z += step;
                pair[1].u = 0.625f + wave_value;
                pair[1].z += step;
                pair += 2;
            }
        }
        }
        break;
    }

    draw_context_push((*(ScreenTransitionWaveDrawScreen *)&screen_transition_render).record_04);
    render_texture_bind_by_key(0x1869E);
    primitive_textured_strip_2d((*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).vertices_00, (*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).count_04, 0);
    ((int (*)(void *))draw_context_pop)(0);

    switch ((*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).state_06) {
    case 2:
        pair = (*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).vertices_00;
        {
        for (i = 0; i < (*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).count_04; i += 2) {
            height = -(0.5f * ((amp * angle_cosine_16bit((s32)(10430.37835 * (freq * (f32)i + (*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).phase2_14)))) * (1.0f + angle_cosine_16bit((s32)(*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).phase2_14))));
            if (height > 0.0f) {
                pair[0].v = height;
                pair[0].z -= step;
                pair[1].v = scale_uv;
                pair[1].z -= step;
                pair += 2;
            } else {
                pair[0].v = 0.0f;
                pair[0].z -= step;
                pair[1].v = scale_uv + height;
                pair[1].z -= step;
                pair += 2;
            }
        }
        }
        (*(ScreenTransitionWaveDrawScreen *)&screen_transition_render).mode_24 = 10;
        draw_context_push((*(ScreenTransitionWaveDrawScreen *)&screen_transition_render).record_04);
        render_texture_bind_by_key(0x1869E);
        primitive_textured_strip_2d((*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).vertices_00, (*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).count_04, 1);
        (*(ScreenTransitionWaveDrawScreen *)&screen_transition_render).mode_24 = 6;
        ((int (*)(void *))draw_context_pop)(0);
        break;
    case 3:
        pair = (*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).vertices_00;
        {
        for (i = 0; i < (*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).count_04; i += 2) {
            height = -(0.5f * ((amp * angle_cosine_16bit((s32)(10430.37835 * (freq * (f32)i + (*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).phase2_14)))) * (1.0f + angle_cosine_16bit((s32)(*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).phase2_14))));
            if (height > 0.0f) {
                pair[0].u = height;
                pair[0].z -= step;
                pair[1].u = scale_uv;
                pair[1].z -= step;
                pair += 2;
            } else {
                pair[0].u = 0.0f;
                pair[0].z -= step;
                pair[1].u = scale_uv + height;
                pair[1].z -= step;
                pair += 2;
            }
        }
        }
        (*(ScreenTransitionWaveDrawScreen *)&screen_transition_render).mode_24 = 10;
        draw_context_push((*(ScreenTransitionWaveDrawScreen *)&screen_transition_render).record_04);
        render_texture_bind_by_key(0x1869E);
        primitive_textured_strip_2d((*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).vertices_00, (*(ScreenTransitionWaveDrawWave *)&screen_transition_wave).count_04, 1);
        (*(ScreenTransitionWaveDrawScreen *)&screen_transition_render).mode_24 = 6;
        ((int (*)(void *))draw_context_pop)(0);
        break;
    }

    {
        ScreenTransitionWaveDrawWave *wave = &(*(ScreenTransitionWaveDrawWave *)&screen_transition_wave);
        wave->phase_10 += wave->speed_18;
        wave->phase2_14 += 0.6666f * wave->speed_18;
        if (wave->phase_10 > 3.1415927f) {
            wave->phase_10 -= 6.2831855f;
        } else if (wave->phase_10 < -3.1415927f) {
            wave->phase_10 += 6.2831855f;
        }
        if (wave->phase2_14 > 3.1415927f) {
            wave->phase2_14 -= 6.2831855f;
        } else if (wave->phase2_14 < -3.1415927f) {
            wave->phase2_14 += 6.2831855f;
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800B0900: release the screen transition's buffers --- */

/* The screen-transition module's private state (owned by the screen_transition_reset
 * unit); addressing all three from one section base needs the objects to be
 * translation-unit-local here as in retail. */

/* Retail tests each slot twice (outer guard plus the release macro). */

/* Matching-only emission-order aid: the unit's earlier functions touch the
 * first record before this one, which fixes the retail layout; the function
 * selector drops this helper's text. */
ScreenTransitionReleaseTransition *screen_transition_release_state(void)
{
    return &screen_transition_grid;
}

/*
 * screen_transition_release: release the screen transition's buffers.
 *
 * Game: frees the strip, the grid and the capture texture and clears the running flags.
 * In: none.
 * Out: none.
 * Side effects: frees.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void screen_transition_release(void)
{
    if ((*(ScreenTransitionReleaseCapture *)&screen_transition_wave).buffer) {
        RELEASE((*(ScreenTransitionReleaseCapture *)&screen_transition_wave).buffer);
    }
    if (screen_transition_grid.entries) {
        RELEASE(screen_transition_grid.entries);
    }
    if ((*(ScreenTransitionReleaseRender *)&screen_transition_render).resource_34 != 0) {
        ((s32 (*)(void *))render_texture_release_by_key)((void *)(__INTPTR_TYPE__)(*(ScreenTransitionReleaseRender *)&screen_transition_render).id_38);
        RELEASE((*(ScreenTransitionReleaseRender *)&screen_transition_render).resource_34);
    }
    (*(ScreenTransitionReleaseRender *)&screen_transition_render).error_2C = 0;
    (*(ScreenTransitionReleaseRender *)&screen_transition_render).flags &= ~1u;
    (*(ScreenTransitionReleaseRender *)&screen_transition_render).flags &= ~4u;
}

/* --- 0x800B09C0: start a wave screen transition --- */

#define PAIR_COUNT(length, speed) (2.0f + (length) / (speed))

/* The screen-transition module's private state (owned by the screen_transition_reset
 * unit); addressing all three from one section base needs the objects to be
 * translation-unit-local here as in retail. */

/* Pairs of strip vertices needed to cover the screen at this wipe speed. */

/* Retail tests each slot twice (outer guard plus the release macro). */

/* Matching-only emission-order aid: the unit's earlier functions touch the
 * first record before this one, which fixes the retail layout; the function
 * selector drops this helper's text. */
ScreenTransitionReleaseTransition *screen_transition_start_wave_state(void)
{
    return &screen_transition_grid;
}

/*
 * screen_transition_start_wave: start a wave screen transition.
 *
 * Game: frees the last transition and builds the strip of vertex pairs across the screen (modes 0
 *   and 2 horizontal, 1 and 3 vertical, 2 and 3 dimmed); creates the transition task if none
 *   runs.
 * In: depth, x, y, period, strip width, mode, a filter flag.
 * Out: nothing useful; 0 for an unknown mode.
 * Side effects: allocates; spawns screen_transition_task.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void *screen_transition_start_wave(f32 depth, f32 x, f32 y, f32 turns, f32 speed, int mode_wide, int flagged_wide)
{ s8 mode = (s8)mode_wide; s8 flagged = (s8)flagged_wide; /* skies: narrowed on entry, as on PowerPC */
    ScreenTransitionStartGridVertex *vertex;
    ScreenTransitionStartGridTask *task;
    f32 step;
    f32 shift;

    if (screen_transition_wave.vertices) {
        RELEASE(screen_transition_wave.vertices);
    }
    if (screen_transition_grid.entries) {
        RELEASE(screen_transition_grid.entries);
    }

    switch (mode) {
    case 0:
    case 2:
        {
            s32 k;
            s32 i;
            ScreenTransitionStartGridVertex *out;

            vertex = arena_allocate_counted_list0(1, fn_8025A1A4(24.0f * PAIR_COUNT(1280.0f, speed)));
            screen_transition_wave.vertices = vertex;
            screen_transition_wave.count = (s16)PAIR_COUNT(1280.0f, speed);
            vertex[0].x = 0.0f;
            vertex[0].y = 0.0f;
            vertex[0].z = depth;
            vertex[0].u = 0.0f;
            vertex[0].v = 0.0f;
            if (mode == 2) {
                vertex[0].color = 0xFF7F7F7F;
            } else {
                vertex[0].color = 0xFFFFFFFF;
            }
            vertex[1].x = 0.0f;
            vertex[1].y = 480.0f;
            vertex[1].z = depth;
            vertex[1].u = 0.0f;
            vertex[1].v = 0.9375f;
            if (mode == 2) {
                vertex[1].color = 0xFF7F7F7F;
            } else {
                vertex[1].color = 0xFFFFFFFF;
            }
            out = vertex + 2;
            for (i = 2, k = 1; i < screen_transition_wave.count; k++, i += 2) {
                step = (f32)k * speed;
                shift = 0.0009765625f * step;
                out[0] = screen_transition_wave.vertices[0];
                out[0].x += step;
                out[0].u += shift;
                out[1] = screen_transition_wave.vertices[1];
                out[1].x += step;
                out[1].u += shift;
                out += 2;
            }
        }
        break;
    case 1:
    case 3:
        {
            s32 k;
            ScreenTransitionStartGridVertex *out;
            s32 i;

            vertex = arena_allocate_counted_list0(1, fn_8025A1A4(24.0f * PAIR_COUNT(960.0f, speed)));
            screen_transition_wave.vertices = vertex;
            screen_transition_wave.count = (s16)PAIR_COUNT(960.0f, speed);
            vertex[0].x = 0.0f;
            vertex[0].y = 0.0f;
            vertex[0].z = depth;
            vertex[0].u = 0.0f;
            vertex[0].v = 0.0f;
            if (mode == 3) {
                vertex[0].color = 0xFF7F7F7F;
            } else {
                vertex[0].color = 0xFFFFFFFF;
            }
            vertex[1].x = 640.0f;
            vertex[1].y = 0.0f;
            vertex[1].z = depth;
            vertex[1].u = 0.625f;
            vertex[1].v = 0.0f;
            if (mode == 3) {
                vertex[1].color = 0xFF7F7F7F;
            } else {
                vertex[1].color = 0xFFFFFFFF;
            }
            out = vertex + 2;
            for (i = 2, k = 1; i < screen_transition_wave.count; k++, i += 2) {
                step = (f32)k * speed;
                shift = 0.001953125f * step;
                out[0] = screen_transition_wave.vertices[0];
                out[0].y += step;
                out[0].v += shift;
                out[1] = screen_transition_wave.vertices[1];
                out[1].y += step;
                out[1].v += shift;
                out += 2;
            }
        }
        break;
    default:
        return 0;
    }

    screen_transition_wave.mode = mode;
    screen_transition_wave.x = x;
    screen_transition_wave.y = y;
    screen_transition_wave.phase_14 = 0.0f;
    screen_transition_wave.phase_10 = 0.0f;
    if (flagged) {
        (*(ScreenTransitionRender *)&screen_transition_render).flags_00 |= 8;
    }
    if (!turns) {
        screen_transition_wave.rate_18 = 0.05235988f;
    } else {
        screen_transition_wave.rate_18 = 6.2831855f / turns;
    }
    (*(ScreenTransitionRender *)&screen_transition_render).flags_00 |= 1;
    if ((*(ScreenTransitionRender *)&screen_transition_render).flags_00 & 1) {
        if (!((*(ScreenTransitionRender *)&screen_transition_render).flags_00 & 4)) {
            task = task_create_payload_after_parent(task_layer6, screen_transition_task, 0x28);
            if (task) {
                task->payload_24 = task->storage_28;
                task->payload_24[0] = 0;
                task->payload_24[1] = 0;
                (*(ScreenTransitionRender *)&screen_transition_render).flags_00 |= 4;
            }
        }
    }
}

/* --- 0x800B0F0C: release the screen transition and clear its records --- */

/*
 * screen_transition_release_and_clear: release the screen transition and clear its records.
 *
 * Game: none.
 * In: none.
 * Out: none.
 * Side effects: frees; clears the two records.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void screen_transition_release_and_clear(void) {
    screen_transition_release();
    memset(((unsigned char *)&screen_transition_grid), 0, sizeof(unsigned char[0x1C]));
    memset(((unsigned char *)&screen_transition_wave), 0, sizeof(unsigned char[0x1C]));
}

/* --- 0x800B0F54: reset the screen transition module --- */

/* The screen-transition module's private state. All three objects are
 * addressed from one section base in retail, which the compiler only emits
 * for translation-unit-local data; the split exposes them as global symbols
 * for the neighbouring functions of the same unit. */

/*
 * screen_transition_reset: reset the screen transition module.
 *
 * Game: clears the two records and the flags and gives the draw context its defaults.
 * In: none.
 * Out: none.
 * Side effects: writes the module's state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void screen_transition_reset(void)
{
    memset(&screen_transition_grid, 0, sizeof(screen_transition_grid));
    memset(&(*(ScreenTransitionResetCapture *)&screen_transition_wave), 0, sizeof((*(ScreenTransitionResetCapture *)&screen_transition_wave)));
    (*(ScreenTransitionResetCapture *)&screen_transition_wave).vertices = 0;
    screen_transition_grid.entries = 0;
    (*(ScreenTransitionResetCapture *)&screen_transition_wave).count = 0;
    (*(ScreenTransitionResetRender *)&screen_transition_render).flags = 0;
    (*(ScreenTransitionResetRender *)&screen_transition_render).field_2C = 0;
    (*(ScreenTransitionResetRender *)&screen_transition_render).buffer = 0;
    draw_context_init_default((*(ScreenTransitionResetRender *)&screen_transition_render).state_04);
}

/* --- 0x800B0FD0: task that draws the running screen transition --- */

/*
 * screen_transition_task: task that draws the running screen transition.
 *
 * Game: each frame draws the wave transition (kind 0) or the grid or swirl (kind 1) while the
 *   running flag is set; ends otherwise.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void screen_transition_task(ScreenTransitionTaskTask *task)
{
    u8 flags = task->flags_18;
    ScreenTransitionTaskPayload *payload = task->payload_24;

    if (flags & 0x20) {
        task->flags_18 = flags | 0x40;
        return;
    }
    switch (task->state_19) {
    case 0:
    case 0xFE:
        task->state_19 = 0x0A;
    case 0x0A:
        switch (payload->mode_04) {
        case 0:
            if (!((*(ScreenTransitionRender *)&screen_transition_render).flags_00 & 1)) {
                task->state_19 = 0xFF;
                return;
            }
            capture_copy_frame();
            if (!((*(ScreenTransitionRender *)&screen_transition_render).flags_00 & 8)) {
                render_set_texture_filter(0);
            }
            screen_transition_wave_draw();
            render_set_texture_filter(0x2000);
            break;
        case 1: {
            u32 render_flags = (*(ScreenTransitionRender *)&screen_transition_render).flags_00;

            if (!(render_flags & 1)) {
                task->state_19 = 0xFF;
                return;
            }
            if (!(render_flags & 8)) {
                render_set_texture_filter(0);
            }
            if ((*(ScreenTransitionTaskTransition *)&screen_transition_grid).mode == 6) {
                screen_transition_grid_draw();
            } else {
                screen_transition_swirl();
            }
            render_set_texture_filter(0x2000);
            break;
        }
        }
        break;
    case 0xFF:
        task->flags_18 = flags | 0x40;
        break;
    }
}

/* --- 0x800B1108: quad effect per-frame step --- */

#define QUAD_EFFECT_STEP_CONFIG(object) ((QuadEffectStepConfig *)HOST(((QuadEffectStepHolder *)HOST((object)->holder_1c8))->config_10))

#define RELATION(object) ((QuadEffectStepRelation *)HOST((object)->relation_1d8))

#define DATA(object) ((QuadEffectStepData *)HOST((object)->data_25c))

/*
 * Departure from the decomp: the actor (a 0x270-byte
 * payload) and its script state (actor +0x1D8, 0x320 bytes) keep their retail layout,
 * so the actor's texture list (+0x100), field record (+0x1C8), script state (+0x1D8)
 * and draw data (+0x25C) slots hold guest addresses (guest.h), read through HOST(); so
 * does the record's parameter list (+0x10, model_data.h). The decomp's 8-byte pointers
 * moved every later actor member; they are back at their retail offsets. The
 * parameter list keeps its retail layout: the frame table is inline at +0x18C
 * (parameter word 0x62) as retail words, where the decomp's pointer array put it at
 * host +0x190. pair_table_second_word and pair_table_first_word return a table word through a `void *`; its
 * low 32 bits are taken, and the frame word goes to render_texture_bind_current_list as the s32 index its
 * definition takes. Task slot 0 is the host pointer at host +0x28, where the decomp's
 * declaration already puts it (task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout). The corner colours
 * are built byte by byte in retail order (alpha, red, green, blue) and drawn as
 * words, so each is packed into its ARGB word before the draw; retail's
 * `word |= 0xFFFFFF` sets the red, green and blue bytes.
 *
 * Runs the effect's message handler (effect_attach_update) and the script (script_actor_step); a
 * pending restart resets the counters, the shade and the draw data. It fades in and
 * out over the parameter durations, steps the texture animation, builds the four
 * corners (positions, alpha and colour blended from the start to the end key after
 * the delay, faded and brightness-scaled), draws them textured (primitive_textured_strip_3d) or plain
 * (primitive_coloured_strip_3d) while the script allows, scrolls the UVs and, at the end of the
 * duration, sets the owner's done byte and task state 1.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

/* Textured vertex handed to primitive_textured_strip_3d. */

/* Untextured vertex handed to primitive_coloured_strip_3d. */

static void pack_color(QuadEffectStepColor *color) {
    color->word = (u32)color->bytes[0] << 24 | (u32)color->bytes[1] << 16 | (u32)color->bytes[2] << 8 | color->bytes[3];
}

/* The record's parameter list, the script state and the draw data. */

/*
 * quad_effect_step: the quad effect's per-frame step.
 *
 * Game: a scripted effect quad that fades in and out with an animated texture and blended
 *   corner colours, then reports done.
 * In: the task and the effect actor (0x270-byte payload): texture list +0x100, field record
 *   +0x1C8 (parameter list with durations, colour keys, frame table at +0x18C), script state
 *   +0x1D8, draw data +0x25C.
 * Out: nothing.
 * Side effects: runs the message handler (effect_attach_update) and the script; writes the counters,
 *   shade, UV scroll and corner colours (packed ARGB words) and draws the quad textured
 *   (primitive_textured_strip_3d) or plain (primitive_coloured_strip_3d); at the end sets the owner's done byte and task state
 *   1.
 * Confirmed: read from code; fixed in PR #23, the first round of the colour hunt
 *   (the development notes).
 */
void quad_effect_step(QuadEffectStepTask *task, QuadEffectStepObject *object)
{
    u8 shade;
    QuadEffectStepColorVertex plain[4];
    QuadEffectStepVertex vertices[4];
    QuadEffectStepConfig *config;
    QuadEffectStepVertex *second;
    QuadEffectStepVertex *third;
    QuadEffectStepVertex *fourth;
    QuadEffectStepData *data;
    void **frames;
    s32 count;
    QuadEffectStepRelation *relation;
    f32 blend;
    s32 frame;
    u32 fade_in;
    s16 scroll_v;
    s16 scroll_u;

    data = DATA(object);
    config = QUAD_EFFECT_STEP_CONFIG(object);
    frames = (void **)config->frames_18c;
    count = effect_param_pairs_count(object, 0x62);
    relation = RELATION(object);
    if (config->blend_frames_78 != 0) {
        blend = (f32)object->blend_202 / (f32)config->blend_frames_78;
    }
    effect_attach_update(object, relation);
    script_actor_step(object);
    if (object->restart_1fa) {
        QuadEffectStepData *restart_data = DATA(object);
        QuadEffectStepConfig *restart_config = QUAD_EFFECT_STEP_CONFIG(object);

        object->frame_1fc = 0;
        object->delay_200 = 0;
        object->blend_202 = 0;
        object->scroll_u_208 = 0;
        object->scroll_v_20a = 0;
        effect_blend_mode_apply(restart_data, restart_config->brightness_mode_60, &shade);
        restart_data->value_24 = object->value_2c;
        if (config->refresh_44 == 1) {
            effect_object_resolve_placement(object);
        }
        object->restart_1fa = 0;
    }
    if (config->refresh_44 <= 0) {
        effect_object_resolve_placement(object);
    }

    frame = object->frame_1fc;
    fade_in = config->fade_in_68;
    if (frame < fade_in) {
        object->fade_1c = 1.0f / fade_in * frame + -1.0f;
    } else if (frame == fade_in) {
        object->fade_1c = 0.0f;
    } else {
        u32 duration;
        u32 fade_out;

        fade_out = config->fade_out_70;
        duration = config->duration_6c;

        if (frame > duration - fade_out && duration != 0) {
            object->fade_1c = 1.0f / fade_out * (duration - frame) + -1.0f;
        } else if (frame == duration) {
            object->fade_1c = -1.0f;
        }
    }

    if (object->texture_100 != 0) {
        if (object->anim_delay_234 == 0 && object->anim_frame_218 < count) {
            ++object->anim_frame_218;
            if (object->anim_frame_218 == count && config->loop_54 == 1) {
                object->anim_frame_218 = 0;
            }
            if (object->anim_frame_218 < count) {
                object->anim_delay_234 = (u32)(__UINTPTR_TYPE__)pair_table_second_word(frames, object->anim_frame_218, count) - 1;
            }
        } else if (object->anim_frame_218 != count) {
            --object->anim_delay_234;
        }
        if (object->anim_frame_218 == count && object->anim_frame_218 > 0) {
            object->anim_frame_218 = count - 1;
        }
    }

    block_copy_words(&vertices[0], &config->start[0], 3);
    second = &vertices[1];
    block_copy_words(second, &config->start[3], 3);
    third = &vertices[2];
    block_copy_words(third, &config->start[1], 3);
    fourth = &vertices[3];
    block_copy_words(fourth, &config->start[2], 3);

    if (config->use_alpha_5c != 0) {
        vertices[0].color.bytes[0] = config->start[0].color[0] > 0xFF ? 0xFF : config->start[0].color[0];
        second->color.bytes[0] = config->start[3].color[0] > 0xFF ? 0xFF : config->start[3].color[0];
        third->color.bytes[0] = config->start[1].color[0] > 0xFF ? 0xFF : config->start[1].color[0];
        fourth->color.bytes[0] = config->start[2].color[0] > 0xFF ? 0xFF : config->start[2].color[0];
        if (object->delay_200 >= (s16)config->delay_74 && object->blend_202 != 0) {
            vertices[0].color.bytes[0] =
                blend * (f32)((u8)config->end[0].color[0] - (u8)config->start[0].color[0]) +
                (f32)vertices[0].color.bytes[0];
            second->color.bytes[0] =
                blend * (f32)((u8)config->end[3].color[0] - (u8)config->start[3].color[0]) +
                (f32)second->color.bytes[0];
            third->color.bytes[0] =
                blend * (f32)((u8)config->end[1].color[0] - (u8)config->start[1].color[0]) +
                (f32)third->color.bytes[0];
            fourth->color.bytes[0] =
                blend * (f32)((u8)config->end[2].color[0] - (u8)config->start[2].color[0]) +
                (f32)fourth->color.bytes[0];
        }
    } else {
        vertices[0].color.bytes[0] = second->color.bytes[0] = third->color.bytes[0] =
            fourth->color.bytes[0] = 0xFF;
    }

    if (object->delay_200 >= (s16)config->delay_74 && object->blend_202 != 0) {
        vertices[0].position[0] =
            blend * (config->end[0].position[0] - config->start[0].position[0]) + vertices[0].position[0];
        vertices[0].position[1] =
            blend * (config->end[0].position[1] - config->start[0].position[1]) + vertices[0].position[1];
        vertices[0].position[2] =
            blend * (config->end[0].position[2] - config->start[0].position[2]) + vertices[0].position[2];
        second->position[0] =
            blend * (config->end[3].position[0] - config->start[3].position[0]) + second->position[0];
        second->position[1] =
            blend * (config->end[3].position[1] - config->start[3].position[1]) + second->position[1];
        second->position[2] =
            blend * (config->end[3].position[2] - config->start[3].position[2]) + second->position[2];
        third->position[0] =
            blend * (config->end[1].position[0] - config->start[1].position[0]) + third->position[0];
        third->position[1] =
            blend * (config->end[1].position[1] - config->start[1].position[1]) + third->position[1];
        third->position[2] =
            blend * (config->end[1].position[2] - config->start[1].position[2]) + third->position[2];
        fourth->position[0] =
            blend * (config->end[2].position[0] - config->start[2].position[0]) + fourth->position[0];
        fourth->position[1] =
            blend * (config->end[2].position[1] - config->start[2].position[1]) + fourth->position[1];
        fourth->position[2] =
            blend * (config->end[2].position[2] - config->start[2].position[2]) + fourth->position[2];
    }

    if (config->use_color_58 != 0) {
        vertices[0].color.bytes[1] = config->start[0].color[1];
        vertices[0].color.bytes[2] = config->start[0].color[2];
        vertices[0].color.bytes[3] = config->start[0].color[3];
        second->color.bytes[1] = config->start[3].color[1];
        second->color.bytes[2] = config->start[3].color[2];
        second->color.bytes[3] = config->start[3].color[3];
        third->color.bytes[1] = config->start[1].color[1];
        third->color.bytes[2] = config->start[1].color[2];
        third->color.bytes[3] = config->start[1].color[3];
        fourth->color.bytes[1] = config->start[2].color[1];
        fourth->color.bytes[2] = config->start[2].color[2];
        fourth->color.bytes[3] = config->start[2].color[3];
        if (object->delay_200 >= (s16)config->delay_74 && object->blend_202 != 0) {
            vertices[0].color.bytes[1] = blend * (f32)((u8)config->end[0].color[1] - vertices[0].color.bytes[1]) +
                                         (f32)vertices[0].color.bytes[1];
            vertices[0].color.bytes[2] = blend * (f32)((u8)config->end[0].color[2] - vertices[0].color.bytes[2]) +
                                         (f32)vertices[0].color.bytes[2];
            vertices[0].color.bytes[3] = blend * (f32)((u8)config->end[0].color[3] - vertices[0].color.bytes[3]) +
                                         (f32)vertices[0].color.bytes[3];
            second->color.bytes[1] = blend * (f32)((u8)config->end[3].color[1] - second->color.bytes[1]) +
                                         (f32)second->color.bytes[1];
            second->color.bytes[2] = blend * (f32)((u8)config->end[3].color[2] - second->color.bytes[2]) +
                                         (f32)second->color.bytes[2];
            second->color.bytes[3] = blend * (f32)((u8)config->end[3].color[3] - second->color.bytes[3]) +
                                         (f32)second->color.bytes[3];
            third->color.bytes[1] = blend * (f32)((u8)config->end[1].color[1] - third->color.bytes[1]) +
                                         (f32)third->color.bytes[1];
            third->color.bytes[2] = blend * (f32)((u8)config->end[1].color[2] - third->color.bytes[2]) +
                                         (f32)third->color.bytes[2];
            third->color.bytes[3] = blend * (f32)((u8)config->end[1].color[3] - third->color.bytes[3]) +
                                         (f32)third->color.bytes[3];
            fourth->color.bytes[1] = blend * (f32)((u8)config->end[2].color[1] - fourth->color.bytes[1]) +
                                         (f32)fourth->color.bytes[1];
            fourth->color.bytes[2] = blend * (f32)((u8)config->end[2].color[2] - fourth->color.bytes[2]) +
                                         (f32)fourth->color.bytes[2];
            fourth->color.bytes[3] = blend * (f32)((u8)config->end[2].color[3] - fourth->color.bytes[3]) +
                                         (f32)fourth->color.bytes[3];
        }
    } else {
        vertices[0].color.bytes[1] = vertices[0].color.bytes[2] = vertices[0].color.bytes[3] = 0xFF; /* skies: retail's word |= 0xFFFFFF */
        second->color.bytes[1] = second->color.bytes[2] = second->color.bytes[3] = 0xFF; /* skies: retail's word |= 0xFFFFFF */
        third->color.bytes[1] = third->color.bytes[2] = third->color.bytes[3] = 0xFF; /* skies: retail's word |= 0xFFFFFF */
        fourth->color.bytes[1] = fourth->color.bytes[2] = fourth->color.bytes[3] = 0xFF; /* skies: retail's word |= 0xFFFFFF */
    }

    vertices[0].color.bytes[0] = (f32)vertices[0].color.bytes[0] * (1.0f + object->fade_1c);
    second->color.bytes[0] = (f32)second->color.bytes[0] * (1.0f + object->fade_1c);
    third->color.bytes[0] = (f32)third->color.bytes[0] * (1.0f + object->fade_1c);
    fourth->color.bytes[0] = (f32)fourth->color.bytes[0] * (1.0f + object->fade_1c);
    if (config->brightness_mode_60 == 3) {
        vertices[0].color.bytes[1] = (f32)vertices[0].color.bytes[1] * (1.0f + object->fade_1c);
        vertices[0].color.bytes[2] = (f32)vertices[0].color.bytes[2] * (1.0f + object->fade_1c);
        vertices[0].color.bytes[3] = (f32)vertices[0].color.bytes[3] * (1.0f + object->fade_1c);
        second->color.bytes[1] = (f32)second->color.bytes[1] * (1.0f + object->fade_1c);
        second->color.bytes[2] = (f32)second->color.bytes[2] * (1.0f + object->fade_1c);
        second->color.bytes[3] = (f32)second->color.bytes[3] * (1.0f + object->fade_1c);
        third->color.bytes[1] = (f32)third->color.bytes[1] * (1.0f + object->fade_1c);
        third->color.bytes[2] = (f32)third->color.bytes[2] * (1.0f + object->fade_1c);
        third->color.bytes[3] = (f32)third->color.bytes[3] * (1.0f + object->fade_1c);
        fourth->color.bytes[1] = (f32)fourth->color.bytes[1] * (1.0f + object->fade_1c);
        fourth->color.bytes[2] = (f32)fourth->color.bytes[2] * (1.0f + object->fade_1c);
        fourth->color.bytes[3] = (f32)fourth->color.bytes[3] * (1.0f + object->fade_1c);
    } else if (config->brightness_mode_60 == 1) {
        f32 scale = 0.01f * config->brightness_64;

        if (scale > 1.0f) {
            scale = 1.0f;
        } else if (!scale) {
            scale = 0.5f;
        }
        vertices[0].color.bytes[0] = (f32)vertices[0].color.bytes[0] * scale;
        second->color.bytes[0] = (f32)second->color.bytes[0] * scale;
        third->color.bytes[0] = (f32)third->color.bytes[0] * scale;
        fourth->color.bytes[0] = (f32)fourth->color.bytes[0] * scale;
    }

    /* skies: the colour bytes above are alpha, red, green, blue in retail memory order;
     * the draw reads each colour as one word, the packed ARGB value of those bytes. */
    pack_color(&vertices[0].color);
    pack_color(&second->color);
    pack_color(&third->color);
    pack_color(&fourth->color);

    if (config->textured_4c != 0 && object->texture_100 != 0) {
        void *texture_frame = pair_table_first_word(frames, object->anim_frame_218, count);
        s16 scroll;
        f32 s1;
        f32 s0;
        f32 t0;
        f32 t1;

        render_texture_select_list(HOST(object->texture_100));
        render_texture_bind_current_list((s32)(__UINTPTR_TYPE__)texture_frame);
        scroll = object->scroll_u_208;
        if (scroll < 0) {
            s0 = scroll / 256.0f;
        } else {
            s0 = scroll / 255.0f;
        }
        s1 = 1.0f + s0;
        scroll = object->scroll_v_20a;
        if (scroll < 0) {
            t0 = -scroll / 256.0f;
        } else {
            t0 = -scroll / 255.0f;
        }
        t1 = 1.0f + t0;
        vertices[0].s = second->s = s0;
        third->s = fourth->s = s1;
        vertices[0].t = third->t = t0;
        second->t = fourth->t = t1;
        if ((object->relation_1d8 ? RELATION(object)->mode_1a0 : 1) == 0) {
            render_matrix_push();
            light_bank1_to_view_space();
            light_bank2_to_view_space();
            render_matrix_current_translate(object->position_24c);
            render_matrix_current_rotate_euler(object->rotation_20c, 0);
            draw_context_push(data);
            render_set_clamped_wrap(0);
            if (config->triangles_50 != 0) {
                primitive_textured_strip_3d(vertices, 3, 1);
            } else {
                primitive_textured_strip_3d(vertices, 4, 1);
            }
            draw_context_pop(0);
            render_matrix_pop();
        }
    } else {
        block_copy_words(&plain[0], &vertices[0], 3);
        block_copy_words(&plain[1], second, 3);
        block_copy_words(&plain[2], third, 3);
        block_copy_words(&plain[3], fourth, 3);
        plain[0].color = vertices[0].color;
        plain[1].color = second->color;
        plain[2].color = third->color;
        plain[3].color = fourth->color;
        if ((object->relation_1d8 ? RELATION(object)->mode_1a0 : 1) == 0) {
            render_matrix_push();
            light_bank1_to_view_space();
            light_bank2_to_view_space();
            render_matrix_current_translate(object->position_24c);
            render_matrix_current_rotate_euler(object->rotation_20c, 0);
            draw_context_push(data);
            render_set_clamped_wrap(0);
            if (config->triangles_50 != 0) {
                primitive_coloured_strip_3d(plain, 3, 1);
            } else {
                primitive_coloured_strip_3d(plain, 4, 1);
            }
            draw_context_pop(0);
            render_matrix_pop();
        }
    }

    scroll_u = config->scroll_u_7c;
    scroll_v = config->scroll_v_80;
    if (object->delay_200 >= (s16)config->delay_74 && object->blend_202 != 0) {
        scroll_u += (s16)(blend * (f32)((s16)config->scroll_u_end_84 - (s16)config->scroll_u_7c));
        scroll_v += (s16)(blend * (f32)((s16)config->scroll_v_end_88 - (s16)config->scroll_v_80));
    }
    object->scroll_u_208 += scroll_u;
    object->scroll_v_20a += scroll_v;
    if (object->scroll_u_208 < -0x100) {
        object->scroll_u_208 = 0xFF;
    } else if (object->scroll_u_208 > 0xFF) {
        object->scroll_u_208 = -0x100;
    }
    if (object->scroll_v_20a < -0x100) {
        object->scroll_v_20a = 0xFF;
    } else if (object->scroll_v_20a > 0xFF) {
        object->scroll_v_20a = -0x100;
    }

    if (object->frame_1fc >= config->duration_6c && config->duration_6c != 0) {
        object->frame_1fc = 0;
        task->owner_24->done_1fb = 1;
        task->state_19 = 1;
    } else {
        if ((object->frame_1fc < config->fade_in_68 && config->duration_6c == 0) || config->duration_6c != 0) {
            object->frame_1fc++;
        }
        if (object->delay_200 < config->delay_74) {
            object->delay_200++;
        } else if (object->blend_202 < config->blend_frames_78) {
            object->blend_202++;
        }
    }
}

/* --- 0x800B2334: set up a motion light effect --- */

/*
 * motion_light_effect_setup: set up a motion light effect.
 *
 * Game: creates the script state, registers textures, applies the attach record, allocates a draw
 *   context and starts running or idle by parameter +0x48.
 * In: task, owner.
 * Out: none.
 * Side effects: allocates; writes the task state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void motion_light_effect_setup(MotionLightEffectSetupTask *task, FieldActor *owner) {
    MotionLightEffectSetupSub *sub;
    void *data;

    task->timer_1b = 0xfa;
    owner->marker_26C = 1;
    actor_script_state_create(task);

    sub = ((MotionLightEffectSetupSub *)skies_host_address(owner->node_1D8));
    if (sub != 0) {
        sub->field_1a0 = 0;
        sub->callback_260 = skies_guest_address(effect_callback0_empty);
        sub->callback_31c = skies_guest_address(particle_emitter_callback13);
    }

    owner->resource_100 = skies_guest_address(object_texture_list(owner));
    if (owner->resource_100 != 0) {
        texture_cache_register_list(((void *)skies_host_address(owner->resource_100)));
    }

    effect_attach_apply_if_fixed(owner);
    data = arena_allocate_counted_list0(1, 0x28);
    owner->slots_25C = skies_guest_address(data);
    draw_context_init_default(data);
    owner->flags_18 |= 0x1800;

    if (((MotionLightEffectSetupGroupData *)skies_host_address(((MotionLightEffectSetupGroup *)skies_host_address(owner->input))->data_10))->field_48 != 0) {
        task->owner_24->pending_u8 = 1;
        task->state_19 = 2;
    } else {
        task->owner_24->active_u8 = 1;
        task->state_19 = 1;
    }
}

/* --- 0x800B2428: clock-gated quad effect task --- */

#define TEXTURES(owner) ((QuadEffectClockTaskData100 *)HOST((owner)->data_100))

#define QUAD_EFFECT_CLOCK_TASK_CLOCK(owner) ((QuadEffectClockTaskClock *)HOST(((QuadEffectClockTaskClockHolder *)HOST((owner)->clock_holder_1c8))->clock_10))

/*
 * Departure from the decomp: the actor (a
 * 0x270-byte payload, the task's slot 0) keeps its retail layout, so its texture list
 * (+0x100), field record (+0x1C8) and draw data (+0x25C) slots hold guest addresses
 * (guest.h), read through HOST(); so does the record's parameter list (+0x10,
 * model_data.h). A texture list is {entries, count} in retail words, so its entry
 * pointer is a guest address and the word tested at entry +0x08 is 32-bit. The
 * decomp's 8-byte pointers moved every later actor member; they are back at their
 * retail offsets. Task slot 0 is the host pointer at host +0x28, where the decomp's
 * declaration already puts it (task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Flag 0x20 forces state 0xFF. State 0 initialises (motion_light_effect_setup) and falls into state
 * 1, which clears +0x1FB and runs the script until script_actor_step and actor_poll_sync_record allow
 * the quad, then sets +0x1FA and state 2, which steps and draws the quad
 * (quad_effect_step). States 3/0xFF free the script state and the draw data, release the
 * texture list and end the task. State 4 waits for the record's clock to reach 0x33.
 */

/* A texture list entry (retail words): only the word at +0x08 is tested. */

/* A texture list: {entries, count} in retail words. */

void quad_effect_clock_task(QuadEffectClockTaskTask *task, QuadEffectClockTaskOwner *owner) {
    QuadEffectClockTaskOwner *task_owner;
    s32 state;

    task_owner = task->owner_24;
    if ((task->flags_18 & 0x20) != 0) {
        task->state_19 = 0xff;
    }

    state = task->state_19;
    if (state == 4) {
        goto state_4;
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
            goto state_cleanup;
        }
        goto state_2;
    } else {
        if (state == 0xff) {
            goto state_cleanup;
        }
        if (state >= 0xff) {
            return;
        }
        return;
    }

state_0:
        motion_light_effect_setup(task, task_owner);
state_1:
        if (task_owner->byte_1fb != 0) {
            task_owner->byte_1fb = 0;
        }
        if (script_actor_step(task_owner) == 0) {
            goto done;
        }
        if (actor_poll_sync_record(task_owner) != 1) {
            goto done;
        }
        task->owner_24->byte_1fa = 1;
        task->state_19 = 2;
state_2:
        quad_effect_step(task, task_owner);
        goto done;
state_cleanup:
        actor_script_state_free(task_owner);
        if (task_owner->data_25c != 0) {
            if (task_owner->data_25c != 0) {
                arena_free_list0(HOST(task_owner->data_25c));
                task_owner->data_25c = 0;
            }
        }
        if (task_owner->data_100 != 0) {
            if (((QuadEffectClockTaskData100Inner *)HOST(TEXTURES(task_owner)->inner_00))->field_08 != 0) {
                texture_cache_release_list(TEXTURES(task_owner), 0);
            }
        }
        route_task_release(task);
        goto done;
state_4:
    if (QUAD_EFFECT_CLOCK_TASK_CLOCK(task_owner)->frame_00 >= 0x33) {
        task->state_19 = 0;
    }
done:
    ;
}

/* --- 0x800B2588: clock-gated actor task that tints the radial ring --- */

#define RADIAL_RING_TINT_TASK_CLOCK(owner) ((RadialRingTintTaskClock *)HOST(((QuadEffectClockTaskClockHolder *)HOST((owner)->clock_holder_1C8))->clock_10))

#define SUB(owner) ((RadialRingTintTaskSub *)HOST((owner)->sub_1D8))

/*
 * Departure from the decomp: the actors (0x270-byte payloads; this one is the task's slot
 * 0) and the script state (actor +0x1D8, 0x320 bytes) keep their retail layout, so the
 * field record slot (+0x1C8), the state slot and the resolved actor's per-kind slot
 * (+0x268) hold guest addresses (guest.h), read through HOST(); +0x1FB and +0x26C are
 * back at their retail offsets. The record keeps its retail layout (model_data.h): its
 * parameter list (+0x10) is a guest address, and the list's words are all 32-bit, so
 * word 2 (the decomp's `void *source_08`, an id radial_mesh_spread_task takes as an s32) is a u32
 * and words 3..7 keep their retail offsets. Tasks keep the host header (task.h):
 * slot 0 is the host pointer at host +0x28 and the child's embedded payload starts at
 * SKIES_TASK_PAYLOAD, not +0x40; the child payload keeps radial_mesh_spread_task's host view
 * (record pointer, then the id at host +0x08).
 * The clock colour goes to the +0x268 object's +0x78 as the packed 0xFFRRGGBB word
 * radial_ring_blend_colour blends toward (retail stored the bytes FF, r, g, b as that word).
 * Port rule: preserve retail ABI and data assumptions (Endianness and serialized
 * data; see the development notes); Decision 0008 and Decision 0009 (task header and
 * actor layout).
 *
 * As timeline_effect_task, plus state 2: runs the script, resolves the clock identifier's
 * record (field_record_spawned_object) and actor (actor_find_by_id), gives the actor's +0x268 object the
 * clock colour and flag 0x200, spawns a 0xB0-byte radial_mesh_spread_task child carrying the
 * record, the id, mode 3 and parameter words 6/7 (13 when zero), sets +0x1FB and
 * returns to state 1.
 */

/* The record's parameter list: word 0 is the clock frame, words 1..7 the spawn's. */

/* radial_mesh_spread_task's payload, in the host view that unit declares: the record (a task)
 * pointer, then the id at +0x08 and the words up to arg_A8/arg_AC at +0xAC/+0xB0. */

/*
 * radial_ring_tint_task: a clock-gated scripted actor task that tints the radial ring and spawns a
 *   spread effect.
 *
 * Game: drives the radial ring's colour: it hands the ring object the clock colour it blends
 *   toward (radial_ring_blend_colour), then spawns the spread effect.
 * In: the task; slot 0 actor (field record +0x1C8, parameter words 2..7), the clock timing
 *   party_route.
 * Out: nothing.
 * Side effects: state 2 resolves the clock's record (field_record_spawned_object) and actor (actor_find_by_id),
 *   stores the packed 0xFFRRGGBB clock colour at the actor's +0x268 object's +0x78 with flag
 *   0x200, spawns a 0xB0-byte radial_mesh_spread_task child, sets +0x1FB and returns to state 1.
 * Confirmed: read from code in the byte-order sweep's triage (the ring drew red and green
 *   swapped and the alpha as blue); the development notes, bug 3.
 */
void radial_ring_tint_task(RadialRingTintTaskTask *task) {
    RadialRingTintTaskClock *clock;
    RadialRingTintTaskOwner *owner;

    owner = task->owner_24;
    clock = RADIAL_RING_TINT_TASK_CLOCK(owner);
    if ((task->flags_18 & 0x20) != 0) {
        task->state_19 = 0xFF;
    }

    switch (task->state_19) {
    case 0:
        if (RADIAL_RING_TINT_TASK_CLOCK(owner)->frame_00 < 8) {
            task->state_19 = 4;
            break;
        }
        task->timer_1B = 0xFA;
        owner->byte_26C = 1;
        actor_script_state_create(task);
        script_handler_install(owner, 0, effect_callback0_empty);
        script_handler_install(owner, 0x0D, particle_emitter_callback13);
        if (owner->sub_1D8 != 0) {
            SUB(owner)->field_1A0 = 0;
        }
        task->state_19 = 1;
    case 1: {
        s32 blocked = 0;

        if (party_route.phase_04 >= 500 && party_route.phase_04 < 600) {
            blocked = 1;
        }
        /* The retail build normalizes the range flag before testing it. */
        blocked = blocked != 0;
        if (blocked) {
            break;
        }
        script_actor_step(owner);
        break;
    }
    case 2: {
        s32 identifier;
        void *record;
        RadialRingTintTaskTarget *target;
        u32 source;
        RadialRingTintTaskNode *node;

        script_actor_step(owner);
        identifier = clock->identifier_04;
        record = field_record_spawned_object(identifier);
        target = (RadialRingTintTaskTarget *)HOST(*(GuestPtr *)(actor_find_by_id(identifier) + 0x268));
        source = clock->source_08;
        if (target != 0) {
            /* skies: retail stored the bytes FF, red, green, blue as one word, which is
             * 0xFFRRGGBB on the console; radial_ring_blend_colour reads +0x78 as that packed word. */
            target->color_78 = 0xFF000000u | (u32)(u8)clock->red_0C << 16 | (u32)(u8)clock->green_10 << 8 |
                               (u8)clock->blue_14;
            target->flags_00 |= 0x200;
        }
        node = task_create_payload_after_parent(task, radial_mesh_spread_task, 0xB0);
        if (node != 0) {
            node->data_24 = (RadialRingTintTaskData *)SKIES_TASK_PAYLOAD(node);
            node->data_24->record_00 = record;
            node->data_24->source_04 = source;
            node->data_24->mode_08 = 3;
            node->data_24->field_A8 = clock->field_18;
            node->data_24->field_AC = clock->field_1C;
            if (node->data_24->field_AC == 0) {
                node->data_24->field_AC = 0xD;
            }
        }
        task->owner_24->flag_1FB = 1;
        task->state_19 = 1;
        break;
    }
    case 3:
    case 0xFF:
        actor_script_state_free(owner);
        route_task_release(task);
        break;
    case 4:
        if (RADIAL_RING_TINT_TASK_CLOCK(owner)->frame_00 >= 8) {
            task->state_19 = 0;
        }
        break;
    case 0xFE:
        break;
    default:
        break;
    }
}

/* --- 0x800B2800: timeline step dispatch --- */

#define SPEC(route) ((TimelineStepDispatchSpec *)HOST(((TimelineStepDispatchNode *)HOST((route)->node_1C8))->spec_10))

/*
 * Departure from the decomp: the actor (a
 * 0x270-byte payload) keeps its retail layout, so its field record slot (+0x1C8) and
 * its +0x268 slot (the actor actor_find_by_id looks up) hold guest addresses (guest.h),
 * read through HOST() and stored with GUEST(); so does the record's parameter list
 * (+0x10, model_data.h). The decomp's 8-byte record pointer moved every later actor
 * member; they are back at their retail offsets. The parameter list keeps its retail
 * layout: its +0x0C loop word is only tested against 0, so it is a u32, which keeps
 * the steps at retail +0x24 (an 8-byte pointer moved them to host +0x30).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Runs the script (script_actor_step). When +0x1FA is pending it looks up the target actor
 * by the spec's id, restarts the frame and takes the length. At the end of the length
 * it loops (when the spec says so) or sets task state 1. Each step (up to 0x30, while
 * the spec's word count allows) whose frame is the current one plays radial_mesh_node_start_change (a
 * nonzero mode) or radial_mesh_node_reset on the target with the step's weight (0.01 x, clamped
 * to (0, 1]). Then the frame advances.
 */

/* The record's parameter list (the timeline spec). */

void timeline_step_dispatch(TimelineStepDispatchTask *task, TimelineStepDispatchRoute *route)
{
    TimelineStepDispatchSpec *spec;
    TimelineStepDispatchStep *step;
    u32 limit;
    s32 i;
    f32 weight;
    s32 index;
    s32 frame;
    s32 value;
    s32 mode;

    limit = 7;
    spec = SPEC(route);
    script_actor_step(route);
    if (route->pending_1FA != 0) {
        route->owner_268 = GUEST(((void * (*)(u16))actor_find_by_id)(spec->id_04 & 0xFFFF));
        route->frame_22E = 0;
        route->length_230 = spec->length_08;
        route->pending_1FA = 0;
    }
    if (route->frame_22E >= route->length_230) {
        if (spec->loop_0C != 0) {
            route->frame_22E = 0;
        } else {
            task->state_19 = 1;
        }
    }
    step = SPEC(route)->steps_24;
    for (i = 0; i < 0x30; i++) {
        limit += 4;
        if (SPEC(route)->count_00 < limit) {
            break;
        }
        index = step->index_00;
        frame = step->frame_04;
        mode = step->mode_0C;
        value = step->value_10;
        weight = 0.01f * (f32)step->weight_08;
        step++;
        if (weight <= 0.0f || weight > 1.0f) {
            weight = 1.0f;
        }
        if (index != 0 && value != 0 && frame == route->frame_22E) {
            if (mode != 0) {
                radial_mesh_node_start_change(HOST(route->owner_268), index - 1, mode, value, weight);
            } else {
                ((void (*)(void *, s32, s32, f32))radial_mesh_node_reset)(HOST(route->owner_268), index - 1, value, weight);
            }
        }
    }
    route->frame_22E++;
}

/* --- 0x800B29AC: task of a timeline effect --- */

/*
 * timeline_effect_task: task of a timeline effect.
 *
 * Game: waits for parameter version 8, runs its script outside the 500s stages and, while
 *   triggered, steps its timeline (timeline_step_dispatch).
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void timeline_effect_task(TimelineEffectTaskTask *task) {
    TimelineEffectTaskOwner *owner;

    owner = task->owner_24;
    if ((task->flags_18 & 0x20) != 0) {
        task->state_19 = 0xFF;
    }

    switch (task->state_19) {
    case 0:
        if (((QuadEffectClockTaskClock *)skies_host_address(((TimelineEffectTaskClockHolder *)skies_host_address(owner->clock_holder_1C8))->clock_10))->frame_00 < 8) {
            task->state_19 = 4;
            break;
        }
        task->timer_1B = 0xFA;
        owner->byte_26C = 1;
        actor_script_state_create(task);
        script_handler_install(owner, 0, effect_callback0_empty);
        script_handler_install(owner, 0x0D, particle_emitter_callback13);
        if (owner->sub_1D8 != 0) {
            ((RadialRingTintTaskSub *)skies_host_address(owner->sub_1D8))->field_1A0 = 0;
        }
        task->state_19 = 1;
    case 1: {
        s32 blocked = 0;

        if (party_route.phase_04 >= 500 && party_route.phase_04 < 600) {
            blocked = 1;
        }
        /* The retail build normalizes the range flag before testing it. */
        blocked = blocked != 0;
        if (blocked) {
            break;
        }
        script_actor_step(owner);
        break;
    }
    case 2:
        timeline_step_dispatch(task, owner);
        break;
    case 3:
    case 0xFF:
        actor_script_state_free(owner);
        route_task_release(task);
        break;
    case 4:
        if (((QuadEffectClockTaskClock *)skies_host_address(((TimelineEffectTaskClockHolder *)skies_host_address(owner->clock_holder_1C8))->clock_10))->frame_00 >= 8) {
            task->state_19 = 0;
        }
        break;
    case 0xFE:
        break;
    default:
        break;
    }
}

/* --- 0x800B2B34: state 0 of the radial mesh effect task --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its script state (actor +0x1D8, 0x320 bytes)
 * keep their retail layout, so the field record (+0x1C8), its parameter list (record
 * +0x10), the state slot and the per-kind output slot (+0x268) hold guest addresses
 * (guest.h), read through HOST() and stored through GUEST(); the pending (+0x1FA) and
 * busy (+0x26C) bytes are back at their retail offsets. The output keeps the host view
 * radial_ring_mesh_build declares and is allocated at its host size, 0x120 bytes, where the
 * decomp allocated retail's 0x114 and radial_ring_mesh_build wrote 12 bytes past the block.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Waits (state 4) until the record's parameter count reaches 0x33; otherwise sets the
 * task timer, marks the actor busy, creates the script state (actor_script_state_create), installs
 * the default handlers for slots 0 and 13, clears the state's +0x1A0 word, allocates
 * the output, builds the mesh into it (radial_ring_mesh_build), raises the pending
 * byte and moves the task to state 2.
 */

void radial_mesh_state0(RadialMeshState0Task *task, RadialMeshState0Owner *owner) {
    QuadEffectClockTaskClockHolder *clock_holder = (QuadEffectClockTaskClockHolder *)HOST(owner->clock_holder_1c8);

    if (((QuadEffectClockTaskClock *)HOST(clock_holder->clock_10))->frame_00 < 0x33) {
        task->state_19 = 4;
        return;
    }

    task->timer_1b = 0xFA;
    owner->byte_26c = 1;
    actor_script_state_create(task);
    script_handler_install(owner, 0, effect_callback0_empty);
    script_handler_install(owner, 13, particle_emitter_callback13);
    if (owner->sub_1d8 != 0) {
        ((RadialMeshState0Sub *)HOST(owner->sub_1d8))->field_1a0 = 0;
    }
    owner->record_268 = GUEST(((RadialMeshState0Record * (*)(int, u32))arena_allocate_counted_list0)(1, 0x120));
    owner->flags_018 |= 0x1800;
    owner->field_008 = 1;
    radial_ring_mesh_build(owner, (RadialMeshState0Record *)HOST(owner->record_268));
    task->owner_24->byte_1fa = 1;
    task->state_19 = 2;
}

/* --- 0x800B2C1C: task callback of the radial mesh effect, radial_mesh_task_twin twin --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its script state (actor
 * +0x1D8, 0x320 bytes) keep their retail layout, so the field record (+0x1C8), its
 * parameter list (record +0x10), the state slot and the per-kind output slot (+0x268)
 * hold guest addresses (guest.h), read through HOST(). The output and its node list
 * keep the host views radial_ring_mesh_build builds them with: the decomp's `u8 pad_00[0x7c]`
 * put the node link at host +0x80 (radial_ring_mesh_build's child link), where that
 * view has it at host +0x88; the pad is 0x88 bytes.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Flag 0x20 forces state 0xFF. State 0 initialises through radial_mesh_state0 and sets the
 * priority, then falls into state 1, which runs the script (script_actor_step). State 2 mirrors
 * option bit 0x200 into the state's +0x1A0 word and steps the effect (radial_mesh_step).
 * States 3 and 0xFF free the script state, every node of the output's list and the
 * output, then finish the task (route_task_release). State 4 waits for the record's
 * parameter count to reach 0x33 and restarts at state 0.
 */

void radial_mesh_task(RadialMeshTaskTask *task) {
    RadialMeshTaskRecord *record;
    RadialMeshTaskNode *node;
    RadialMeshTaskResource *resource;
    int state;
    RadialMeshTaskOwner *owner;

    owner = task->owner_24;
    if ((task->flags_18 & 0x20) != 0) {
        task->state_19 = 0xff;
    }

    state = task->state_19;
    if (state == 4) {
        goto state_4;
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
            goto state_cleanup;
        }
        goto state_2;
    }
    if (state == 0xff) {
        goto state_cleanup;
    }
    if (state >= 0xff) {
        return;
    }
    return;

state_0:
    radial_mesh_state0(task, owner);
    task->value_20 = -10064.0f;

state_1:
    script_actor_step(owner);
    goto done;

state_2:
    record = (RadialMeshTaskRecord *)HOST(owner->record_1d8);
    if ((event_flag_bits[0x13C / 4] & 0x200) != 0) {
        record->callback_1a0 = 1;
    } else {
        record->callback_1a0 = 0;
    }
    radial_mesh_step(task, owner);
    goto done;

state_cleanup:
    actor_script_state_free(owner);
    resource = (RadialMeshTaskResource *)HOST(owner->resource_268);
    if (resource != 0) {
        node = resource->head_108;
        if (node != 0) {
            goto node_loop_check;
        } else {
            goto resource_release;
        }
    node_loop_body:
        {
            RadialMeshTaskNode *old_node = node;
            node = node->next_7c;
            if (old_node != 0) {
                arena_free_list0(old_node);
            }
        }
    node_loop_check:
        if (node != 0) {
            goto node_loop_body;
        }
        resource->field_10c = 0;
        resource->head_108 = 0;
    resource_release:
        resource = (RadialMeshTaskResource *)HOST(owner->resource_268);
        if (resource != 0) {
            arena_free_list0(resource);
            owner->resource_268 = 0;
        }
    }
resource_cleanup_done:
    route_task_release(task);
    goto done;

state_4:
    if (((QuadEffectClockTaskClock *)HOST(((RadialMeshTaskContainer *)HOST(owner->container_1c8))->settings_10))->frame_00 >= 0x33) {
        task->state_19 = 0;
    }
done:
    ;
}

/* --- 0x800B2DA0: set a value and flag 0x200 in an actor's radial mesh output --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so
 * its per-kind output slot (+0x268) holds a guest address (guest.h), read through
 * HOST(). The output keeps the host view radial_ring_mesh_build declares (allocated at 0x120 host
 * bytes by radial_mesh_state0), where +0x78 is a 32-bit word; the value the only caller
 * passes (world_cell_dome_task, 0xFF40D060, a colour) arrives as a pointer and is stored as
 * that 32-bit word, where the decomp's 8-byte store ran over +0x7C.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * When the actor has an output, stores `value` at its +0x78 and sets its flag 0x200.
 */

/* Stores `value` at the child +0x78 of root +0x268 and sets its flag 0x200;
 * world_cell_dome_task passes 0xFF40D060. */
void radial_mesh_set_output_value(RadialMeshSetOutputValueRoot* root, void* value) {
    RadialMeshSetOutputValueChild* child = (RadialMeshSetOutputValueChild*)HOST(root->child_268);

    if (child != 0) {
        child->value_78 = (u32)(__UINTPTR_TYPE__)value;
        child->flags_00 |= 0x200;
    }
}

/* --- 0x800B2DC0: start a timed change or a reset on a node of an actor's radial mesh --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout,
 * so its per-kind output slot (+0x268) holds a guest address (guest.h), read through
 * HOST(). The output and its nodes keep the host views radial_ring_mesh_build declares: the list
 * head at +0x108 and, in the 0x90-byte host node, the next link (retail +0x7C) at
 * +0x88 behind the parent and child links; the decomp's view read it at +0x80.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Walks to node `index`; returns 0 when the list is empty or too short. A non-zero
 * amount stores its negation and `value` at +0x54/+0x56 and ramps +0x50 from the
 * current +0x48 (clamped at lbl_80348F04, or a reset to one and zero); a zero amount
 * stores `value`, clears +0x56 and sets both floats to one. Stores `field_4c` and
 * returns 1.
 */

/* A node of the radial mesh, as radial_ring_mesh_build lays it out on the host: retail's
 * 0x80 bytes with the three links (retail +0x74, +0x78, +0x7C) as 8-byte pointers. */

/* The mesh's output record (radial_ring_mesh_build's Output): the node list's head. */

/* The actor: its per-kind slot holds the output's guest address. */

/*
 * Game: starts a change on one node of an actor's radial mesh (the rings of light
 *   round effect actors and storms): timed when `amount` is not zero, a reset when it is.
 * In: the actor; the node's index in the mesh's list; amount; value (16 bits);
 *   weight.
 * Out: 1 when the node exists, 0 when the list is empty or shorter than `index`.
 * Side effects: writes the node's mode (+0x54), value (+0x56), level (+0x48), step
 *   (+0x50) and weight (+0x4C).
 * Confirmed: written from the decomp's matching source (src/matching/fn_800B2DC0.c);
 *   not yet seen in a run. The port had the comment above and no body until 2026-11-15.
 */
int radial_mesh_node_start_change(RadialMeshNodeStartChangeActor *actor, int index, int amount, int value_word, f32 weight)
{
    u16 value = (u16)value_word; /* retail takes a u16 (decision 0013: narrowed on entry) */
    RadialMeshNodeStartChangeOutput *output = (RadialMeshNodeStartChangeOutput *)HOST(actor->output_268);
    int current_index = 0;
    RadialMeshNodeStartChangeNode *node;

    if ((node = output->head_108) == 0) {
        return 0;
    }

    while (current_index < index && node != 0) {
        node = node->next_88;
        current_index++;
    }

    if (node != 0) {
        if (amount != 0) {
            f32 zero = 0.0f;
            f32 current;

            node->mode_54 = (u16)-amount;
            node->value_56 = value;
            current = node->level_48;
            if (current > zero) {
                node->step_50 = 1.0f - current;
                if (node->step_50 < 0.001f) {
                    node->step_50 = 0.001f;
                }
            } else {
                node->step_50 = 1.0f;
                node->level_48 = zero;
            }
        } else {
            f32 one;

            node->mode_54 = value;
            one = 1.0f;
            node->value_56 = 0;
            node->level_48 = one;
            node->step_50 = one;
        }
        node->weight_4C = weight;
        return 1;
    }

    return 0;
}

/* --- 0x800B2E84: reset a node of an actor's radial mesh --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its per-kind output
 * slot (+0x268) holds a guest address (guest.h), read through HOST(). The output and
 * its nodes keep the host views radial_ring_mesh_build declares: the list head at +0x108 and, in
 * the 0x90-byte host node, the next link (retail +0x7C) at +0x88 behind the parent and
 * child links; the decomp's view read it at +0x80.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Walks to node `index`; returns 0 when the list is empty or too short. Otherwise
 * stores `value` at +0x54, clears +0x56, sets +0x48 and +0x50 to one and returns 1.
 */

/* A node of the radial mesh, as radial_ring_mesh_build lays it out on the host: retail's
 * 0x80 bytes with the three links (retail +0x74, +0x78, +0x7C) as 8-byte pointers. */

/* The mesh's output record (radial_ring_mesh_build's Output): the node list's head. */

/* The actor: its per-kind slot holds the output's guest address. */

/*
 * Game: resets one node of an actor's radial mesh: its level and step go to one.
 * In: the actor; the node's index in the mesh's list; value (16 bits).
 * Out: 1 when the node exists, 0 when the list is empty or shorter than `index`.
 * Side effects: writes the node's mode (+0x54, the value), clears +0x56, sets the
 *   level (+0x48) and step (+0x50) to one.
 * Confirmed: written from the decomp's matching source (src/matching/fn_800B2E84.c);
 *   not yet seen in a run. The port had the comment above and no body until 2026-11-15.
 */
int radial_mesh_node_reset(RadialMeshNodeStartChangeActor *actor, int index, int value_word)
{
    u16 value = (u16)value_word; /* retail takes a u16 (decision 0013: narrowed on entry) */
    RadialMeshNodeStartChangeOutput *output = (RadialMeshNodeStartChangeOutput *)HOST(actor->output_268);
    int current_index = 0;
    RadialMeshNodeStartChangeNode *node;

    if ((node = output->head_108) == 0) {
        return 0;
    }

    while (current_index < index && node != 0) {
        node = node->next_88;
        current_index++;
    }

    if (node != 0) {
        f32 one;

        node->mode_54 = value;
        one = 1.0f;
        node->value_56 = 0;
        node->level_48 = one;
        node->step_50 = one;
        return 1;
    }

    return 0;
}

/* --- 0x800B2EEC: radial ring vertex colour blend --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the colour and the output's +0x78 blend colour are
 * packed 0xAARRGGBB words (radial_ring_mesh_build packs the vertex colours, radial_ring_tint_task and
 * radial_mesh_set_output_value store the blend colour, radial_mesh_draw_nodes masks the alpha with 0xFF000000).
 * Retail read both through their bytes in memory order, which on the big-endian
 * console is alpha, red, green, blue; on the host the bytes run the other way, so
 * the channels are named by significance instead.
 * Port rule: preserve retail ABI and data assumptions (Endianness and serialized
 * data; see the development notes).
 *
 * With flag 0x200 the base is the blend colour scaled by `amount`, else every channel
 * of it is lbl_80348E9C * amount. Blue, green and red become channel * (lbl_80348E70 -
 * amount) + base; the alpha too, unless `preserve_alpha` keeps it.
 */

/*
 * radial_ring_blend_colour: blends a radial ring vertex colour toward the ring's blend colour.
 *
 * Game: the colour of the radial ring's vertices as the ring fades or tints.
 * In: the ring output (flags; blend colour at +0x78, packed 0xAARRGGBB); amount; the vertex
 *   colour (packed 0xAARRGGBB); preserve_alpha.
 * Out: the blended packed colour: each channel * (lbl_80348E70 - amount) + base, where base is
 *   the blend colour * amount with flag 0x200, else lbl_80348E9C * amount; the alpha kept when
 *   preserve_alpha is set.
 * Side effects: none.
 * Confirmed: read from code in the byte-order sweep's triage (retail read both words through
 *   their bytes, so every reader changed with the producers);
 *   the development notes, bug 3.
 */
u32 radial_ring_blend_colour(RadialRingBlendColourState *state, f32 amount, u32 color, int preserve_alpha)
{
    u32 a;
    u32 r;
    u32 g;
    u32 b;
    f32 base_a;
    f32 base_r;
    f32 base_g;
    f32 base_b;
    f32 inverse = 1.0f - amount;

    if (state->flags & 0x200) {
        base_a = (f32)(u8)(state->color_78 >> 24) * amount;
        base_r = (f32)(u8)(state->color_78 >> 16) * amount;
        base_g = (f32)(u8)(state->color_78 >> 8) * amount;
        base_b = (f32)(u8)state->color_78 * amount;
    } else {
        base_b = 255.0f * amount;
        base_g = base_b;
        base_r = base_b;
        base_a = base_b;
    }

    b = (u8)((f32)(u8)color * inverse + base_b);
    g = (u8)((f32)(u8)(color >> 8) * inverse + base_g);
    r = (u8)((f32)(u8)(color >> 16) * inverse + base_r);
    if (preserve_alpha != 0) {
        a = color >> 24;
    } else {
        a = (u8)((f32)(u8)(color >> 24) * inverse + base_a);
    }

    return a << 24 | r << 16 | g << 8 | b;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800B304C: three-mode node renderer of the radial mesh effect --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its
 * script state slot (+0x1D8) holds a guest address (guest.h), read through HOST().
 * The output (the actor's 0x114-byte +0x268 object, passed in) and its node list keep
 * the views the decomp declares.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Draws only when the script state is missing or idle (+0x1A0 == 0) and the actor's
 * +0x184 draw block is clear; mode 1 returns early otherwise. Mode 0 grows each node
 * (value, translation, rotation, scale) and fades it out, mode 1 pulses node fades and
 * mode 2 shrinks nodes under gravity and spin; each node's quad is coloured from the
 * output's packet, optionally depth-faded between the actor's near and far depths,
 * and drawn under the output's render context.
 */

static inline void blend(Output *output,Packet *packet,f32 amount,int preserve) {
    u32 color=radial_ring_blend_colour((RadialRingBlendColourState *)output,amount,packet->vertices[0].color,preserve);
    packet->vertices[0].color=packet->vertices[1].color=packet->vertices[4].color=color;
    color=radial_ring_blend_colour((RadialRingBlendColourState *)output,amount,packet->vertices[2].color,preserve);
    packet->vertices[2].color=packet->vertices[3].color=packet->vertices[5].color=color;
}
static inline void setAlpha(Packet *packet,u32 alpha) {
    u32 color=(packet->vertices[0].color&0xFFFFFF)|alpha;
    packet->vertices[0].color=packet->vertices[1].color=packet->vertices[4].color=color;
    color=(packet->vertices[2].color&0xFFFFFF)|alpha;
    packet->vertices[2].color=packet->vertices[3].color=packet->vertices[5].color=color;
}
void radial_mesh_draw_nodes(Record *record,Output *output) {
    Node *node;
    s32 mode=output->mode;
    u32 savedAlpha;
    int updateAlpha=1, draw=0;
    f32 fadeRate, inverseRange;
    Packet packet;
    f32 matrix[16];
    Vec3f fallTranslation, growTranslation, growScale, motionTranslation;
    Angles angles;
    Vec3f motionScale, transformed;
    if ((record->task ? ((Task *)HOST(record->task))->enabled : 1)==0 && record->drawBlock==0) draw=1;
    if (!draw && output->mode==1) return;
    node=output->head;
    packet=output->packet;
    inverseRange=1.0f/(record->farDepth-record->nearDepth);
    switch(mode) {
    case 0:
        if (output->flags&0x10) fadeRate=1.0f/(f32)output->fadeTicks;
        if ((output->flags&0x20) && output->current<=output->end) {
            int preserve=output->flags&0x40;
            output->frame++;
            updateAlpha=0;
            fadeRate=1.0f-(f32)(output->frame-1)/(f32)output->delay;
            fadeRate*=sqrtf(fadeRate);
            blend(output,&packet,fadeRate,preserve);
        }
        break;
    case 2:
        if (output->motionMode==1 || output->motionMode==3) fadeRate=1.0f/(f32)output->baseTime;
        break;
    }
    draw_context_push(&output->context);
    render_matrix_push(); light_bank1_to_view_space(); light_bank2_to_view_space();
    render_matrix_current_translate(&output->translation); render_matrix_current_rotate_euler(&output->rotation,0);
    render_matrix_current_scale(&record->scale); render_matrix_copy_current_out(matrix);
    if ((*(RouteState *)&party_route).previousRoute!=0x20C && (*(RouteState *)&party_route).previousRoute!=0x203 && (*(RouteState *)&party_route).previousRoute!=0x1FA) render_set_depth_test(1,3,0);
    for (;node;node=node->next) {
        while (node->value==-1.0f) { node=node->next; if (!node) break; }
        if (!node || (!node->child && !node->next)) break;
        if (updateAlpha) {
            u32 alpha=(u32)(s32)(output->alpha*node->value)<<24;
            u32 color=(output->packet.vertices[0].color&0xFFFFFF)|alpha;
            packet.vertices[0].color=packet.vertices[1].color=packet.vertices[4].color=color;
            color=(output->packet.vertices[2].color&0xFFFFFF)|alpha;
            packet.vertices[2].color=packet.vertices[3].color=packet.vertices[5].color=color;
        }
        switch(mode) {
        case 0:
            if (output->frame!=0) {
                node->flags&=~1u; node->fade=-1.0f; node->value=1.0f;
            } else if (node->value<1.0f) {
                node->value+=output->grow;
                if (node->value>=1.0f) {
                    node->value=1.0f; node->velocity=0.0f;
                    node->flags&=~2u; node->flags&=~4u; node->flags&=~8u;
                    if(output->flags&0x10) { node->fade=1.0f; node->flags|=1; }
                    else output->finished++;
                    output->end++;
                }
            } else if(node->flags&1) {
                int preserve=output->flags&0x40;
                blend(output,&packet,node->fade*node->fade,preserve);
                node->fade-=fadeRate;
                if(node->fade<=0.0f) { output->finished++; node->flags&=~1u; node->fade=-1.0f; }
            }
            break;
        case 1:
            if(node->fade>=0.0f) {
                int preserve=output->flags&0x40;
                f32 amount=node->amplitude*(node->fade*node->fade);
                fadeRate=node->fadeStep/(f32)node->timer;
                blend(output,&packet,amount,preserve);
                node->fade-=fadeRate;
                if(node->timer<0) {
                    if(node->fade>=1.0f) { node->fade=1.0f; node->fadeStep=1.0f; node->timer=node->nextTimer; node->nextTimer=0; }
                } else if(node->fade<=0.0f) { node->fade=-1.0f; node->timer=0; }
            }
            break;
        case 2:
            if((node->flags&0x10) && node->value!=-1.0f) {
                if(node->timer>=0) {
                    node->value-=output->shrink;
                    if(node->value<=0.0f) { node->value=-1.0f; output->finished++; }
                    else if(output->motionMode==1 || output->motionMode==3) {
                        int preserve=output->flags&0x40;
                        blend(output,&packet,1.0f,preserve);
                    }
                } else if(output->motionMode==1 || output->motionMode==3) {
                    int preserve=output->flags&0x40;
                    blend(output,&packet,fadeRate*(f32)node->timer+1.0f,preserve);
                }
                node->timer++;
            }
            break;
        }
        render_matrix_copy(0,matrix);
        switch(output->mode) {
        case 0: {
            f32 fraction=1.0f-node->value;
            if(output->rotationMode==1 && (node->flags&4)) render_matrix_rotate_y(0,(s32)((f32)output->rotation40*fraction));
            break;
        }
        case 2:
            if(node->flags&0x10) {
                s32 time=node->timer+output->baseTime;
                if(output->flags&0x80) {
                    fallTranslation.x=fallTranslation.z=0.0f; fallTranslation.y=node->velocity*(f32)time;
                    if(time<output->gravityCap) fallTranslation.y+=output->gravity*((0.5*time)*(time+1));
                    else fallTranslation.y+=output->gravity*((0.5*output->gravityCap)*(output->gravityCap+1));
                    render_matrix_current_translate(&fallTranslation);
                }
                if((output->flags&0x100) && (output->motionMode==1 || output->motionMode==2 || output->motionMode==3)) render_matrix_rotate_y(0,node->rotateY*time);
            }
            break;
        }
        render_matrix_multiply(0,node->matrix);
        switch(output->mode) {
        case 0: {
            f32 fraction=1.0f-node->value;
            if(node->flags&2) { growTranslation.x=growTranslation.z=0.0f; growTranslation.y=node->velocity*fraction; render_matrix_current_translate(&growTranslation); }
            if(output->rotationMode==0 && (node->flags&4)) render_matrix_rotate_y(0,(s32)((f32)output->rotation40*fraction));
            if(node->flags&8) { growScale.x=growScale.y=growScale.z=output->scaleTarget*fraction+node->value; render_matrix_current_scale(&growScale); }
            break;
        }
        case 2:
            if(node->flags&0x10) {
                s32 time=node->timer+output->baseTime;
                if((output->flags&0x80) && (output->motionMode==2 || output->motionMode==3)) {
                    motionTranslation.x=motionTranslation.z=0.0f; motionTranslation.y=node->velocity*(f32)time;
                    if(time<output->gravityCap) motionTranslation.y+=output->gravity*((0.5*time)*(time+1));
                    else motionTranslation.y+=output->gravity*((0.5*output->gravityCap)*(output->gravityCap+1));
                    render_matrix_current_translate(&motionTranslation);
                }
                if(output->motionMode==1) { motionScale.x=motionScale.y=motionScale.z=node->value; render_matrix_current_scale(&motionScale); }
                if(output->flags&0x100) {
                    angles.x=node->rotateX*time; angles.z=node->rotateZ*time;
                    if(output->motionMode==1 || output->motionMode==2 || output->motionMode==3) angles.y=0;
                    else angles.y=node->rotateY*time;
                    render_matrix_current_rotate_euler(&angles,1);
                }
            }
            break;
        }
        if(record->depthFade==1) {
            f32 depth,factor;
            render_matrix_transform_point(0,&packet.vertices[0].position,&transformed);
            depth=1.1f*transformed.z;
            if(depth<record->nearDepth && depth>record->farDepth) factor=1.0f-inverseRange*(depth-record->nearDepth);
            else if(depth>record->nearDepth) factor=1.0f;
            else factor=0.0f;
            savedAlpha=packet.vertices[0].color&0xFF000000;
            setAlpha(&packet,(u32)(s32)((f32)(packet.vertices[0].color>>24)*factor)<<24);
        }
        if(draw && node->value>0.0f) { primitive_begin_coloured_strip_3d(1); primitive_draw_coloured_strip_3d(packet.vertices,6); primitive_end_coloured_strip_3d(); }
        if(record->depthFade==1) setAlpha(&packet,savedAlpha);
    }
    render_set_depth_test(1,3,1); render_matrix_pop(); ((int (*)(RenderState *))draw_context_pop)(0);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800B3D78: radial mesh: light the next rings' nodes --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the mesh's nodes and output are host blocks that radial_ring_mesh_build and radial_mesh_reset_nodes build
 * at their host sizes (nodes 0x90 bytes with the parent, child and next links at host
 * +0x78, +0x80 and +0x88; output 0x120 bytes with the head, first ring and current
 * ring at host +0x108, +0x110 and +0x118). The decomp's view kept retail's 4-byte gap
 * at +0x74 and its 0x110 offset, so on the host it read the parent link as the child
 * and the child as the next link, and walked and advanced the first ring in place of
 * the current one. Here the links and the ring pointers sit where the builders put
 * them. The actor (first parameter, a 0x270-byte payload) is read only at its retail
 * scalar offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * While the output's current frame (+0x60) is not past its end frame (+0x5E) it only
 * sets state 3, once the current frame is not past +0x62. Otherwise, after the actor's
 * delay (+0x230, reset from +0x71), it lights up to +0x76 nodes while the actor has
 * some left (+0x22E): each one a random unflagged node of the current ring
 * (game_rand) whose +0x44 value is lbl_80348E70, flagged 0x10 and given random
 * ranges and a scale from the output's settings; when a ring is used up it moves to
 * the next ring out (child link) and the actor's depth (+0x1FC) grows.
 */

void radial_mesh_light_rings(RadialMeshLightRingsRecord *record, RadialMeshLightRingsOutput *output)
{
    int i;
    RadialMeshLightRingsNode *node;
    RadialMeshLightRingsNode *base;

    if (output->current_frame_60 <= output->end_frame_5E) {
        if (output->current_frame_60 <= output->field_62) {
            output->state_6F = 3;
        }
        return;
    }

    if (record->delay_230 != 0) {
        record->delay_230--;
        return;
    }
    record->delay_230 = output->delay_reset_71;

    if (record->remaining_22E != 0) {
        i = 0;
        while (i < output->spawn_count_76) {
            f32 factor;

            node = 0;
            if (record->remaining_22E == 0) {
                break;
            }
            while (node == 0) {
                RadialMeshLightRingsNode *next;
                int count;
                RadialMeshLightRingsNode *current;

                base = output->node_110;
                current = base;
                count = (int)((3.0517578e-5f * (f32)game_rand()) * (f32)(record->depth_1FC * 6));
                while (count != 0) {
                    next = current->next_7C;
                    if (next == 0 || next->child_78 != 0) {
                        break;
                    }
                    current = next;
                    count--;
                }

                if ((current->flags_00 & 0x10) == 0 && base->available_58 != 0 &&
                    1.0f == current->value_44) {
                    node = current;
                    record->remaining_22E--;
                }
            }

            node->flags_00 |= 0x10;
            factor = 3.0517578e-5f * (f32)game_rand();
            node->field_68 = (int)((f32)output->range_50 * factor);
            node->field_6C = (int)((f32)output->range_54 * factor);
            node->field_70 = (int)((f32)output->range_58 * factor);
            node->scale_60 = output->scale_30 * factor + output->offset_34;
            output->end_frame_5E++;
            node->field_54 = -output->field_7C;
            if (record->remaining_22E == 0) {
                if (record->depth_1FC < output->max_depth_66 - 1) {
                    record->depth_1FC++;
                    record->remaining_22E = record->depth_1FC * 6;
                    if (record->remaining_22E == 0) {
                        record->remaining_22E = 1;
                    }
                    output->node_110 = output->node_110->child_78;
                }
            }
            i++;
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800B4038: pulse a radial mesh between two values --- */

/*
 * radial_mesh_pulse_step: pulse a radial mesh between two values.
 *
 * Game: moves the output along a cosine between the record's two values; when asked to finish
 *   counts down and then moves on to state 2.
 * In: record, output.
 * Out: none.
 * Side effects: writes both.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
#pragma STDC FP_CONTRACT ON /* skies: on */
void radial_mesh_pulse_step(RadialMeshPulseStepRecord *record, RadialMeshPulseStepOutput *output) {
    s32 first;
    s32 second;
    s16 frame;
    f32 cosine;
    f32 delta;

    output->frame_5C++;
    first = record->first_200;
    second = record->second_202;
    if (output->frame_5C >= output->frame_limit_68 * 2) {
        output->frame_5C = 0;
    }

    frame = output->frame_5C;
    cosine = angle_cosine_16bit((s32)(10430.37835 * (output->speed_48 * frame)));
    delta = 0.5f * (f32)(first - second);
    cosine = delta * cosine;
    output->value_4C = 0.5f * (f32)(first + second) + cosine;

    if (output->finish_6C != 0) {
        if (record->countdown_1FC == 0) {
            output->frame_5C = 0;
            record->delay_230 = 0;
            output->state_6F = 2;
            output->current_110 = output->source_108;
            record->countdown_1FC = 0;
            record->remaining_22E = 1;
        } else {
            record->countdown_1FC--;
        }
    }
}

/* --- 0x800B4184: radial mesh: put out the rings' nodes from the outside in --- */

/*
 * Departure from the decomp: the mesh's output is a host block that radial_ring_mesh_build and radial_mesh_reset_nodes
 * build at its host size, 0x120 bytes, with the head, first ring and current ring at
 * host +0x108, +0x110 and +0x118. The decomp's view put its ring pointer after a pad
 * to +0x110, so on the host it walked and advanced the first ring in place of the
 * current one. Here the ring pointers sit where the builders put them, and the
 * nodes' links are spelled at their host offsets (+0x78 for retail's +0x74 link,
 * +0x88 for next), where the decomp's view only reached them by alignment. The actor
 * (first parameter, a 0x270-byte payload) is read only at its retail scalar offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * After the actor's delay (+0x230, reset from +0x70, only counted at frame 0) it puts
 * out up to +0x74 nodes while the actor has some left (+0x22E): each one a random node
 * of the current ring (game_rand) whose +0x44 value is lbl_80348EF4, which takes
 * the output's flags 2 (with a random scale), 4 and 8 and gets lbl_80348E88; when a
 * ring is used up it moves one ring in (the +0x74 link) and the actor's depth
 * (+0x1FC) shrinks. Once the current frame is not past the end frame it resets the
 * frames and sets state 1 (with flag 0x20, only after the +0x6B delay) and restores
 * the actor's depth from the output.
 */

void radial_mesh_put_out_rings(RadialMeshLightRingsRecord *record, RadialMeshPutOutRingsOutput *output) {
    int i;
    RadialMeshPutOutRingsNode *node;
    RadialMeshPutOutRingsNode *base;
    RadialMeshPutOutRingsNode *current;

    if (output->frame_5C == 0) {
        if (record->delay_230 != 0) {
            record->delay_230--;
            return;
        } else {
            record->delay_230 = output->delay_reset_70;
        }
    }

    if (record->remaining_22E != 0) {
        i = 0;
        while (i < output->spawn_count_74) {
            node = 0;
            if (record->remaining_22E == 0) {
                break;
            }
            while (node == 0) {
                RadialMeshPutOutRingsNode *next;
                int count;

                base = output->node_110;
                current = base;
                count = (int)((3.0517578e-5f * (f32)game_rand()) *
                              (f32)(record->depth_1FC * 6));
                while (count != 0) {
                    next = current->next_7C;
                    if (next == 0 || next->child_74 != 0) {
                        break;
                    }
                    current = next;
                    count--;
                }

                if (-1.0f == current->value_44 && base->available_58 != 0) {
                    node = current;
                    record->remaining_22E--;
                    if ((output->flags_00 & 0x2) != 0) {
                        current->flags_00 |= 2;
                        current->scale_60 =
                            output->scale_44 * (3.0517578e-5f * (f32)game_rand());
                    }
                    if ((output->flags_00 & 0x4) != 0) {
                        current->flags_00 |= 4;
                    }
                    if ((output->flags_00 & 0x8) != 0) {
                        current->flags_00 |= 8;
                    }
                }
            }

            node->value_44 = 0.0f;
            if (record->remaining_22E == 0) {
                if (record->depth_1FC != 0) {
                    record->depth_1FC--;
                    record->remaining_22E = record->depth_1FC * 6;
                    if (record->remaining_22E == 0) {
                        record->remaining_22E = 1;
                    }
                    output->node_110 = output->node_110->child_74;
                }
            }
            i++;
        }
    }

    if (output->current_frame_60 <= output->end_frame_5E) {
        if ((output->flags_00 & 0x20) != 0) {
            if (output->frame_5C >= output->delay_6B) {
                output->frame_5C = 0;
                output->field_62 = 0;
                output->end_frame_5E = 0;
                output->state_6F = 1;
            }
        } else {
            output->frame_5C = 0;
            output->field_62 = 0;
            output->end_frame_5E = 0;
            output->state_6F = 1;
        }
        record->depth_1FC = output->depth_6C;
    }
}

/* --- 0x800B444C: reset a radial mesh's rings --- */

/*
 * Whole body in a static inline helper (whole-body wrapper precedent, e.g.
 * collision_pool_table_reset): its `slot = 0` is then an inlined local whose zero the
 * true-arm `stb` reuses (retail `li r5, 0` ... `stb r5, 0x6f(r4)`).
 * The spawn depth/total are named locals updated in place, so the depth chain
 * (lha/subi/sth/lha/mulli/sth, retail r6) is coloured as locals after `slot`
 * (r5) instead of as expression temporaries; needs -opt nopropagation.
 */
static inline void reset_node_chain(RadialMeshResetNodesRecord *record, RadialMeshResetNodesOutput *output)
{
    RadialMeshResetNodesNode *node;
    s16 depth;
    s32 total;
    s32 slot;

    slot = 0;
    node = output->nodes_108;
    if (output->flags_00 & 1) {
        output->state_6F = 0;
    } else {
        output->state_6F = 1;
    }
    if (record->mode_08 == 1 && record->x_0C == 0.0f && record->y_10 == 0.0f) {
        record->x_0C = -1100.0f;
        record->y_10 = -1200.0f;
    }
    depth = output->count_66;
    depth--;
    record->depth_1FC = depth;
    total = record->depth_1FC;
    total *= 6;
    record->remaining_22E = total;
    record->delay_230 = 0;
    while (node != 0) {
        if (node->next_7C != 0) {
            node->field_70 = 0;
            node->field_6C = 0;
            node->field_68 = 0;
            node->value_64 = 0.0f;
            node->value_60 = 0.0f;
            node->value_5C = 0.0f;
            if (node->child_78 != 0) {
                node->slot_58 = slot;
                slot += 6;
            }
            node->flags_00 = 0;
            node->frame_54 = 0;
            node->low_48 = -1.0f;
            node->high_4C = 1.0f;
            if (output->state_6F == 0) {
                node->scale_44 = -1.0f;
            } else {
                node->scale_44 = 1.0f;
                record->depth_1FC = output->depth_6C;
            }
        }
        node = node->next_7C;
    }
    output->nodes_108->slot_58 = 1;
    output->frame_5C = 0;
    output->field_62 = 0;
    output->end_frame_5E = 0;
    output->node_110 = output->current_10C;
    output->delay_4C = (f32)output->delay_8C;
    output->position_04 = record->position_24C;
    output->rotation_10 = record->rotation_20C;
}

/*
 * radial_mesh_reset_nodes: reset a radial mesh's rings.
 *
 * Game: restarts every ring node (frame, scale, slot) and the mesh's counters, lit or unlit by
 *   flag 1.
 * In: record, output.
 * Out: none.
 * Side effects: writes both.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void radial_mesh_reset_nodes(RadialMeshResetNodesRecord *record, RadialMeshResetNodesOutput *output)
{
    reset_node_chain(record, output);
}

/* --- 0x800B45D4: build the radial ring mesh --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the actor
 * (a 0x270-byte payload) keeps its retail layout, so its field record slot (+0x1C8),
 * the record's parameter list (record +0x10) and the per-kind output slot (+0x268)
 * hold guest addresses (guest.h), read through HOST(); the colour halfwords (+0x200,
 * +0x202) are back at their retail offsets. The output (passed in, allocated at its
 * host size 0x120 by radial_mesh_state0 / radial_mesh_task_twin) and the nodes it links keep the views
 * the decomp declares; the nodes' three 8-byte links end at host +0x90, so they are
 * allocated at that host size, where the decomp allocated retail's 0x80 bytes and
 * wrote 0x10 bytes past each block.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Marks the previous output (+0x268) finished, copies the record's parameters (height,
 * segment and level counts, colours, render mode, depth, motion, fade and scale
 * settings) into the output and derives its flags, then builds the mesh: a centre
 * node and rings of 6, 12, .. nodes (arena_allocate_counted_list0, one block each), linked through
 * child/next, each placed by the matrix stack, plus a closing node under the first
 * ring; finally it lifts every node by the base vertex height and applies the
 * pending rotations.
 *
 * The packet's vertex colours are packed 0xAARRGGBB words (radial_mesh_draw_nodes masks the alpha
 * with 0xFF000000 and primitive_draw_coloured_strip_3d rotates the word into the FIFO's RGBA). Retail built
 * each one as the bytes alpha, red, green, blue of a union and stored the word; on the
 * little-endian host that word had blue on top, so the ring drew with red and green
 * swapped and the alpha as blue. The word is packed by significance instead.
 * Port rule: preserve retail ABI and data assumptions (Endianness and serialized
 * data).
 */

/*
 * radial_ring_mesh_build: builds the radial ring mesh from its field record.
 *
 * Game: the radial ring effect: a centre node and rings of 6, 12, .. vertices, coloured
 *   from the record.
 * In: the actor (field record +0x1C8 with its parameter list, colour halfwords +0x200/+0x202,
 *   previous output +0x268); the output block (0x120 host bytes).
 * Out: nothing.
 * Side effects: marks the previous output finished; copies the record's parameters into the
 *   output and sets its flags; allocates and links the nodes (arena_allocate_counted_list0, 0x90 host bytes
 *   each) and stores their vertex colours as packed 0xAARRGGBB words.
 * Confirmed: read from code in the byte-order sweep's triage: the ring drew red and green
 *   swapped and the alpha as blue; the development notes, bug 3.
 */
void radial_ring_mesh_build(Owner *owner, RadialRingMeshBuildOutput *output) {
    Vec3f source;
    Angles rotation;
    ColorPair colors;
    Config *config;
    PreviousOutput *previous_output;
    RadialRingMeshBuildNode *last;
    s32 ring_width;
    s32 accumulated_angle;
    RadialRingMeshBuildNode *current;
    RadialRingMeshBuildNode *previous;
    RadialRingMeshBuildNode *base;
    RadialRingMeshBuildNode *first_child;
    s32 step_angle;
    s32 run_index;
    s32 level;
    s32 total_nodes;
    s32 base_index;
    s32 node_index;
    s32 found_child;
    RadialRingMeshBuildNode *anchor;
    s32 ring_index;
    s32 run_length;
    s32 requested_levels;
    s32 secondary_angle;
    s32 level_count;
    u8 primary_color;
    u8 secondary_color;
    f32 vertical_offset;
    f32 reciprocal;
    f32 inverse_value_2C;
    f32 inverse_value_28;
    f32 level_count_value;

    config = (Config *)HOST(((QuadEffectStepHolder *)HOST(owner->holder_1C8))->config_10);
    output->flags_00 = 0;
    previous_output = (PreviousOutput *)HOST(owner->previous_268);
    if (previous_output != 0) {
        previous_output->field_78 = -1;
        previous_output->flags_00 |= 0x200;
    }

    output->height_1C = config->height_48;
    output->segment_count_64 = config->segment_count_4C;
    requested_levels = config->requested_levels_50;
    if (requested_levels > output->segment_count_64) {
        requested_levels = output->segment_count_64;
    }
    output->segment_count_64 *= 2;

    colors.first.channel.second = config->color_54;
    colors.first.channel.third = config->color_58;
    colors.first.channel.fourth = config->color_5C;
    colors.second.channel.second = config->color_60;
    colors.second.channel.third = config->color_64;
    colors.second.channel.fourth = config->color_68;
    primary_color = config->color_6C;
    colors.first.channel.first = colors.second.channel.first = primary_color;
    /* skies: retail stored the bytes alpha, red, green, blue and copied the word, which
     * on the big-endian console is 0xAARRGGBB, the packed colour radial_mesh_draw_nodes and the
     * vertex emitter read. Pack it by significance. */
    colors.first.packed = (u32)colors.first.channel.first << 24 | (u32)colors.first.channel.second << 16 |
                          (u32)colors.first.channel.third << 8 | colors.first.channel.fourth;
    colors.second.packed = (u32)colors.second.channel.first << 24 | (u32)colors.second.channel.second << 16 |
                           (u32)colors.second.channel.third << 8 | colors.second.channel.fourth;
    secondary_color = config->color_70;
    output->field_68 = config->field_74;
    output->color_as_float_4C = primary_color;
    draw_context_init_default(&output->context_E0);
    if (config->field_78 != 0) {
        output->context_E0.mode_20 = 10;
    } else {
        output->context_E0.mode_20 = 6;
    }
    output->depth_6C = config->depth_7C;
    if (config->flag_80 != 0) {
        output->flags_00 |= 1;
    }
    output->field_73 = config->field_84;
    output->position_x_30 = config->position_x_88;
    output->position_y_34 = config->position_y_8C;
    output->position_z_38 = config->position_z_90;
    output->field_6E = config->field_94;
    output->value_50 = config->value_98;
    output->value_54 = config->value_9C;
    output->value_58 = config->value_A0;
    output->field_71 = config->field_A4;
    output->limit_76 = config->limit_A8;
    output->field_7C = config->field_AC;
    if (config->divisor_B0 == 0) {
        inverse_value_2C = 1.0f;
    } else {
        inverse_value_2C = 1.0f / (f32)config->divisor_B0;
    }
    output->inverse_2C = inverse_value_2C;
    output->field_72 = config->field_B4;
    if (config->divisor_B8 == 0) {
        inverse_value_28 = 1.0f;
    } else {
        inverse_value_28 = 1.0f / (f32)config->divisor_B8;
    }
    output->inverse_28 = inverse_value_28;
    output->field_70 = config->field_BC;
    output->count_74 = config->count_C0;
    output->flag_6A = config->flag_C4;
    output->flag_6B = config->flag_C8;
    if (config->flag_CC != 0) {
        output->flags_00 |= 0x40;
    }
    output->scale_3C = config->scale_D0;
    output->angle_40 = (s32)(182.04445f * (f32)config->angle_D4);
    output->scale_44 = config->scale_D8;

    if (output->flag_6A != 0) output->flags_00 |= 0x10;
    if (output->flag_6B != 0) output->flags_00 |= 0x20;
    if (output->angle_40 != 0) output->flags_00 |= 4;
    if (output->scale_3C != 0.0f) output->flags_00 |= 8;
    if (output->scale_44 != 0.0f) output->flags_00 |= 2;
    if (output->value_50 != 0 || output->value_54 != 0 ||
        output->value_58 != 0) {
        output->flags_00 |= 0x100;
    }
    if (output->position_x_30 != 0.0f ||
        output->position_y_34 != 0.0f ||
        output->position_z_38 != 0.0f) {
        output->flags_00 |= 0x80;
    }

    output->frame_5C = 0;
    output->position_x_30 -= output->position_y_34;
    output->rate_48 = 3.1415927f / (f32)output->field_68;
    owner->color_200 = primary_color;
    owner->color_202 = secondary_color;

    reciprocal = 1.0f / (f32)output->segment_count_64;
    step_angle = (s32)(10430.37835 * (f64)(7.2551975f * reciprocal));
    secondary_angle =
        (s32)(10430.37835 * (f64)(4.1887903f * reciprocal));

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();

    source.z = 0.0f;
    source.x = 0.0f;
    source.y = output->height_1C;
    rotation.y = 0;
    rotation.x = 0;
    rotation.z = secondary_angle;
    output->transformed_height_20 =
        output->height_1C * angle_cosine_16bit(secondary_angle);
    render_matrix_current_rotate_euler(&rotation, 1);
    render_matrix_transform_point(0, &source, &output->vector_80);
    render_matrix_pop();

    rotation.y = 0x2AAA;
    rotation.z = 0;
    level = 1;
    if (requested_levels > output->segment_count_64) {
        level_count_value = 0.21650635f * (f32)output->segment_count_64 +
                            1.0f;
    } else {
        level_count_value = (f32)requested_levels;
    }
    level_count = (s32)level_count_value;
    output->level_count_66 = level_count;
    render_matrix_current_rotate_euler(&rotation, 1);
    render_matrix_transform_point(0, &output->vector_80, &output->vector_90);
    render_matrix_transform_point(0, &output->vector_90, &output->vector_B0);
    render_matrix_transform_point(0, &output->vector_B0, &output->vector_D0);
    render_matrix_transform_point(0, &output->vector_D0, &output->vector_C0);
    render_matrix_transform_point(0, &output->vector_C0, &output->vector_A0);

    output->vector_D0.color = colors.second.packed;
    output->vector_B0.color = colors.second.packed;
    output->vector_A0.color = colors.second.packed;
    output->vector_C0.color = colors.first.packed;
    output->vector_90.color = colors.first.packed;
    output->vector_80.color = colors.first.packed;
    vertical_offset = output->vector_80.y;
    output->vector_D0.y = 0.0f;
    output->vector_C0.y = 0.0f;
    output->vector_B0.y = 0.0f;
    output->vector_A0.y = 0.0f;
    output->vector_90.y = 0.0f;
    output->vector_80.y = 0.0f;
    render_matrix_pop();

    current = arena_allocate_counted_list0(1, sizeof(RadialRingMeshBuildNode));
    current->transform_04 = radial_ring_transform;
    current->value_44 = 0.0f;
    base = current;
    last = base;
    accumulated_angle = step_angle;
    total_nodes = 1;
    ring_width = 6;
    output->head_108 = last;

    while (level < level_count) {
        total_nodes += ring_width;
        base_index = 0;
        node_index = 0;
        ring_index = 0;
        while (ring_index < ring_width) {
            previous = current;
            current = arena_allocate_counted_list0(1, sizeof(RadialRingMeshBuildNode));
            if (ring_index == 0) {
                base->child_78 = current;
                first_child = current;
                current->parent_74 = base;
            } else {
                previous->next_7C = current;
            }
            ring_index++;
            current->value_44 = base->value_44;
        }

        last->next_7C = first_child;
        previous = current;
        last = current;
        current = first_child;
        rotation.x = 0;
        rotation.y = 0x2AAA;
        found_child = 0;
        render_matrix_copy(0, &base->transform_04);

        while (base->child_78 == 0 || base->child_78 == 0 ||
               found_child == 0) {
            if (base->child_78 != 0) {
                anchor = base;
                found_child = 1;
            }
            run_length = 1;
            if (level != 1) {
                if ((base_index % (level - 1)) == 0) {
                    run_length = 2;
                }
            } else {
                run_length = 6;
            }

            run_index = 0;
            while (run_index < run_length) {
                if ((node_index % level) > 1 && (level % 2) == 0) {
                    render_matrix_push();
                    light_bank1_to_view_space();
                    light_bank2_to_view_space();
                    if (base->next_7C == first_child) {
                        render_matrix_copy(&current->transform_04,
                                    &anchor->transform_04);
                    } else {
                        render_matrix_copy(&current->transform_04,
                                    &base->next_7C->transform_04);
                    }
                    render_matrix_rotate_y(&current->transform_04, -0x2AAA);
                    render_matrix_rotate_x(&current->transform_04, step_angle);
                    render_matrix_rotate_y(&current->transform_04, 0x2AAA);
                    render_matrix_pop();
                    current->pending_rotation_6C = 0x2AAA;
                } else {
                    render_matrix_copy_current_out(&current->transform_04);
                    render_matrix_rotate_x(&current->transform_04, step_angle);
                }
                previous = current;
                current = current->next_7C;
                node_index++;
                render_matrix_current_rotate_euler(&rotation, 1);
                run_index++;
            }

            if (current == 0) {
                break;
            }
            base = base->next_7C;
            render_matrix_copy(0, &base->transform_04);
            base_index++;
        }

        accumulated_angle += step_angle;
        base = first_child;
        ring_width += 6;
        level++;
        angle_sine_16bit(accumulated_angle);
    }

    output->first_ring_10C = first_child;
    current = arena_allocate_counted_list0(1, sizeof(RadialRingMeshBuildNode));
    current->parent_74 = output->first_ring_10C;
    output->first_ring_10C->child_78 = current;
    previous->next_7C = current;
    output->node_count_60 = total_nodes;
    if (output->count_74 == 0) output->count_74 = total_nodes;
    if (output->limit_76 == 0) output->limit_76 = total_nodes;

    current = output->head_108;
    while (current != 0) {
        render_matrix_translate(&current->transform_04, 0.0f, vertical_offset, 0.0f);
        current = current->next_7C;
    }
    render_matrix_pop();

    current = output->head_108;
    while (current != 0) {
        if (current->pending_rotation_6C != 0) {
            render_matrix_rotate_y(&current->transform_04,
                        current->pending_rotation_6C);
            current->pending_rotation_6C = 0;
        }
        current = current->next_7C;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800B4EEC: per-frame step of the radial mesh effect --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its script state (actor +0x1D8, 0x320 bytes)
 * keep their retail layout, so the field record (+0x1C8), its parameter list (record
 * +0x10), the state slot and the per-kind output slot (+0x268) hold guest addresses
 * (guest.h), read through HOST(); the pending byte (+0x1FA) and the value groups
 * (+0x20C, +0x24C) are back at their retail offsets. The parameter list's +0x10 word,
 * declared `void *`, is only tested against 0: a u32. The output keeps the
 * view the decomp declares; the task (first parameter) is the host header, whose
 * slot 0 the decomp's view already puts at +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * With a pending change it applies it to the state (effect_attach_update); it runs the script
 * (script_actor_step) and effect_object_resolve_placement, then rebuilds the output once pending (radial_mesh_reset_nodes)
 * or, while the parameter list's +0x44 word is not positive, copies the actor's value
 * groups into it. Output states 0..2 run radial_mesh_put_out_rings / radial_mesh_pulse_step / radial_mesh_light_rings;
 * state 3 either rebuilds (parameter +0x10 set) or marks the actor done (+0x1FB) and
 * the task's state 1; other states draw (radial_mesh_draw_nodes).
 */

void radial_mesh_step(RadialMeshStepOwner *owner, RadialMeshStepRecord *record) {
    RadialMeshStepContainer *container;
    RadialMeshStepTask *task;
    RadialMeshStepResource *resource;
    RadialMeshStepOutput *output;

    container = (RadialMeshStepContainer *)HOST(record->container_1c8);
    task = (RadialMeshStepTask *)HOST(record->task_1d8);
    resource = (RadialMeshStepResource *)HOST(container->resource_10);
    output = (RadialMeshStepOutput *)HOST(record->output_268);

    if (record->pending_1fa != 0) {
        effect_attach_update(record, task);
    }
    script_actor_step(record);
    effect_object_resolve_placement(record);

    if (record->pending_1fa != 0) {
        radial_mesh_reset_nodes(record, output);
        record->pending_1fa = 0;
    } else if (resource->field_44 <= 0) {
        output->values_04 = record->values_24c;
        output->values_10 = record->values_20c;
    }

    switch (output->state_6f) {
    case 0:
        radial_mesh_put_out_rings(record, output);
        break;
    case 1:
        radial_mesh_pulse_step(record, output);
        break;
    case 2:
        radial_mesh_light_rings(record, output);
        break;
    default:
        break;
    }

    if (output->state_6f == 3) {
        if (resource->field_10 != 0) {
            radial_mesh_reset_nodes(record, output);
        } else {
            owner->task_24->flag_1fb = 1;
            owner->flag_19 = 1;
        }
    } else {
        radial_mesh_draw_nodes(record, output);
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800B5064: task callback of the radial mesh effect, radial_mesh_task twin --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its script state (actor
 * +0x1D8, 0x320 bytes) keep their retail layout, so the field record (+0x1C8), its
 * parameter list (record +0x10), the state slot and the per-kind output slot (+0x268)
 * hold guest addresses (guest.h), read through HOST() and stored through GUEST(). The
 * handlers stored into the state's callback slots (+0x260, +0x31C) are guest addresses
 * of the retail functions: retail's `(u32)fn` cast would truncate a host pointer. The
 * output and its node list keep the host views radial_ring_mesh_build builds them with: the
 * decomp's `u8 pad_00[0x7c]` put the node link at host +0x80 (radial_ring_mesh_build's child
 * link), where that view has it at host +0x88; the pad is 0x88 bytes. The output is
 * allocated at that view's host size, 0x120 bytes, where the decomp allocated
 * retail's 0x114 and radial_ring_mesh_build wrote 12 bytes past the block.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Flag 0x20 forces state 0xFF. State 0 sets the task timer, marks the actor busy,
 * creates the script state (actor_script_state_create) and installs its handlers, allocates the
 * output, builds the mesh (radial_ring_mesh_build), sets the priority and falls into
 * state 1, which runs the script (script_actor_step). State 2 steps the effect
 * (radial_mesh_step). States 3 and 0xFF free the script state, every node of the output's
 * list and the output, then finish the task (route_task_release). State 4 waits for the
 * record's parameter count to reach 0x33 and restarts at state 0.
 */

void radial_mesh_task_twin(RadialMeshTaskTwinTask *task) {
    RadialMeshTaskOwner *owner;
    RadialMeshTaskTwinRecord *record;
    RadialMeshTaskNode *node;
    RadialMeshTaskResource *resource;
    int state;

    owner = task->owner_24;
    if ((task->flags_18 & 0x20) != 0) {
        task->state_19 = 0xff;
    }

    state = task->state_19;
    if (state == 4) {
        goto state_4;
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
            goto state_cleanup;
        }
        goto state_2;
    }
    if (state == 0xff) {
        goto state_cleanup;
    }
    if (state >= 0xff) {
        return;
    }
    return;

state_0:
    task->pad_1a[1] = 0xfa;
    owner->field_26c = 1;
    actor_script_state_create(task);
    record = (RadialMeshTaskTwinRecord *)HOST(owner->record_1d8);
    if (record != 0) {
        record->callback_1a0 = 0;
        record->callback_260 = GUEST((void *)effect_callback0_empty);
        record->callback_31c = GUEST((void *)particle_emitter_callback13);
    }
    owner->resource_268 = GUEST(arena_allocate_counted_list0(1, 0x120));
    owner->flags_018 |= 0x1800;
    owner->field_008 = 0;
    radial_ring_mesh_build(owner, (RadialMeshTaskResource *)HOST(owner->resource_268));
    task->state_19 = 1;
    task->value_20 = -200.0f;

state_1:
    script_actor_step(owner);
    goto done;

state_2:
    radial_mesh_step(task, owner);
    goto done;

state_cleanup:
    actor_script_state_free(owner);
    resource = (RadialMeshTaskResource *)HOST(owner->resource_268);
    if (resource != 0) {
        node = resource->head_108;
        if (node != 0) {
            goto node_loop_check;
        } else {
            goto resource_release;
        }
    node_loop_body:
        {
            RadialMeshTaskNode *old_node = node;
            node = node->next_7c;
            if (old_node != 0) {
                arena_free_list0(old_node);
            }
        }
    node_loop_check:
        if (node != 0) {
            goto node_loop_body;
        }
        resource->field_10c = 0;
        resource->head_108 = 0;
    resource_release:
        resource = (RadialMeshTaskResource *)HOST(owner->resource_268);
        if (resource != 0) {
            arena_free_list0(resource);
            owner->resource_268 = 0;
        }
    }
resource_cleanup_done:
    route_task_release(task);
    goto done;

state_4:
    if (((QuadEffectClockTaskClock *)HOST(((RadialMeshTaskContainer *)HOST(owner->container_1c8))->settings_10))->frame_00 >= 0x33) {
        task->state_19 = 0;
    }
done:
    ;
}

/* --- 0x800B522C: draw a ribbon trail --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

static inline void project_quad(WorldQuad *corners, ProjectedQuad *projected)
{
    render_matrix_project_to_screen(0, &corners->first, &projected->first);
    render_matrix_project_to_screen(0, &corners->second, &projected->second);
    render_matrix_project_to_screen(0, &corners->third, &projected->third);
    render_matrix_project_to_screen(0, &corners->fourth, &projected->fourth);
}

/*
 * Settings are fetched through an inline accessor: the inlined result is
 * coloured like a call-result local, ranking above the six hoisted
 * corner/projection address temporaries (retail settings r30, addresses
 * r29..r24). A plain initialiser ranks it below them (r24).
 */
static inline const TrailSettings *trail_settings(FieldActor *owner)
{
    return ((TrailSettings *)skies_host_address(((TrailContainer *)skies_host_address(owner->input))->settings_10));
}

/*
 * trail_effect_draw: draw a ribbon trail.
 *
 * Game: for each pair of neighbouring nodes draws a quad, in world or screen space by the
 *   settings, and for nodes with an inset the two fading side strips; then advances the two
 *   scroll angles.
 * In: the effect object.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void trail_effect_draw(FieldActor *owner)
{
    u8 blend_alpha = 0;
    const TrailSettings *settings = trail_settings(owner);
    WorldQuad corners;
    ProjectedQuad projected;
    TrailPacket packet;
    RenderState context;
    TrailNode *node;
    TrailPacket *packet_ptr = &packet;
    s16 angle_step_0;
    s16 angle_step_1;
    f32 opacity;

    draw_context_init_default(&context);

    opacity = (f32)settings->opacity_80 / 100.0f;
    node = ((TrailNode *)skies_host_address(owner->slots_25C));
    if (opacity <= 0.0f) {
        opacity = 0.5f;
    } else if (opacity > 1.0f) {
        opacity = 1.0f;
    }

    effect_blend_mode_apply(&context, settings->blend_mode_50, &blend_alpha);
    if (settings->blend_mode_50 == 3) {
        packet_ptr->mode_14 = 1;
    } else {
        packet_ptr->mode_14 = 0;
    }
    context.words[9] = owner->render_value_2C;

    render_set_clamped_wrap(0);
    render_set_texture_filter(0x2000);
    render_set_depth_test(1, 3, 0);

    while (node != 0 && node->next_58 != 0) {
        if ((node->flags_3c & 1) != 0) {
            corners.first = node->first_24;
            corners.second = node->next_58->first_24;
            corners.third = node->next_58->second_30;
            corners.fourth = node->second_30;
            packet_ptr->edge_0e = node->edge_54;
            packet_ptr->next_edge_10 = node->edge_56;
        } else {
            corners.first = node->first_0c;
            corners.second = node->next_58->first_0c;
            corners.third = node->next_58->second_18;
            corners.fourth = node->second_18;
            packet_ptr->edge_0e = 0;
            packet_ptr->next_edge_10 = 0xff;
        }

        if (settings->project_58 == 1) {
            project_quad(&corners, &projected);
        }

        if (settings->use_resource_4c == 1 && owner->resource_100 != 0) {
            packet_ptr->resource_08 =
                (u16)(u32)(__UINTPTR_TYPE__)pair_table_first_word(effect_parameter_address(owner, 0x3d),
                                     node->resource_index_4c,
                                     ((u32 (*)(FieldActor *, u32))effect_param_pairs_count)(owner, 0x3d));
            packet_ptr->resource_28 = ((void *)skies_host_address(owner->resource_100));
        } else {
            packet_ptr->resource_28 = 0;
        }

        packet_ptr->colors_1c[0] =
            (u8)((f32)node->primary_40[0] *
                 (1.0f + owner->fade));
        packet_ptr->colors_1c[4] =
            (u8)((f32)node->next_58->primary_40[0] *
                 (1.0f + owner->fade));
        packet_ptr->angles_24[0] = owner->scroll_u;
        packet_ptr->angles_24[1] = owner->scroll_v;
        packet_ptr->sequence_0a = node->sequence_50;
        packet_ptr->next_sequence_0c = node->next_58->sequence_50;
        if (packet_ptr->sequence_0a > packet_ptr->next_sequence_0c) {
            packet_ptr->next_sequence_0c = 0xff;
        }

        packet_ptr->colors_1c[1] = node->primary_40[1];
        packet_ptr->colors_1c[2] = node->primary_40[2];
        packet_ptr->colors_1c[3] = node->primary_40[3];
        packet_ptr->colors_1c[5] = node->next_58->primary_40[1];
        packet_ptr->colors_1c[6] = node->next_58->primary_40[2];
        packet_ptr->colors_1c[7] = node->next_58->primary_40[3];
        packet_ptr->use_color_18 = 1;
        packet_ptr->pass_12 = 0;
        packet_ptr->colors_1c[0] =
            (u8)((f32)((s32)packet_ptr->colors_1c[0] * blend_alpha) /
                 255.0f);
        packet_ptr->colors_1c[4] =
            (u8)((f32)((s32)packet_ptr->colors_1c[4] * blend_alpha) /
                 255.0f);

        draw_context_push(&context);
        if (settings->project_58 == 1) {
            effect_quad_draw_projected(-1.99f, packet_ptr, &projected.first,
                        owner->draw, 0);
        } else {
            effect_quad_draw_world(packet_ptr, &corners.first, owner->draw, 0);
        }

        if ((node->flags_3c & 1) != 0) {
            packet_ptr->colors_1c[0] = (u8)((f32)packet_ptr->colors_1c[0] * opacity);
            packet_ptr->colors_1c[4] = (u8)((f32)packet_ptr->colors_1c[4] * opacity);

            if (settings->color_mode_7c == 1 ||
                settings->color_mode_7c == 2) {
                packet_ptr->colors_1c[1] = node->alternate_45[0];
                packet_ptr->colors_1c[2] = node->alternate_45[1];
                packet_ptr->colors_1c[3] = node->alternate_45[2];
                packet_ptr->colors_1c[5] = node->next_58->alternate_45[0];
                packet_ptr->colors_1c[6] = node->next_58->alternate_45[1];
                packet_ptr->colors_1c[7] = node->next_58->alternate_45[2];
            }

            packet_ptr->pass_12 = 1;
            corners.first = node->first_0c;
            corners.second = node->next_58->first_0c;
            corners.third = node->next_58->first_24;
            corners.fourth = node->first_24;
            packet_ptr->edge_0e = 0;
            packet_ptr->next_edge_10 = node->edge_54;

            if (settings->project_58 == 1) {
                project_quad(&corners, &projected);
            }
            if (settings->project_58 == 1) {
                effect_quad_draw_projected(-1.99f, packet_ptr, &projected.first,
                            owner->draw, 0);
            } else {
                effect_quad_draw_world(packet_ptr, &corners.first, owner->draw, 0);
            }

            corners.first = node->second_18;
            corners.second = node->next_58->second_18;
            corners.third = node->next_58->second_30;
            corners.fourth = node->second_30;
            packet_ptr->edge_0e = 0xff;
            packet_ptr->next_edge_10 = node->edge_56;

            if (settings->project_58 == 1) {
                project_quad(&corners, &projected);
            }
            if (settings->project_58 == 1) {
                effect_quad_draw_projected(-1.99f, packet_ptr, &projected.first,
                            owner->draw, 0);
            } else {
                effect_quad_draw_world(packet_ptr, &corners.first, owner->draw, 0);
            }
        }

        draw_context_pop(0);
        node = node->next_58;
    }

    render_set_depth_test(1, 3, 1);

    angle_step_0 = (s16)settings->angle_step_0_d0;
    angle_step_1 = (s16)settings->angle_step_1_d4;
    owner->scroll_u += angle_step_0;
    owner->scroll_v += angle_step_1;
    if (owner->scroll_u < -0xff) {
        owner->scroll_u += 0x1fe;
    }
    if (owner->scroll_u > 0xff) {
        owner->scroll_u -= 0x1fe;
    }
    if (owner->scroll_v < -0xff) {
        owner->scroll_v += 0x1fe;
    }
    if (owner->scroll_v > 0xff) {
        owner->scroll_v -= 0x1fe;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800B5A04: push a trail node and restyle the trail --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its field
 * record (+0x1C8), the record's parameter list (record +0x10) and the trail node list
 * (+0x25C) hold guest addresses (guest.h), read through HOST() and stored through
 * GUEST(); the delay (+0x1FC), rotation (+0x20C) and position (+0x24C) are back at
 * their retail offsets. The trail nodes keep the view the decomp declares (allocated
 * at its host size). Retail tests and sets a node colour's red, green and blue as
 * `word & 0xffffff`; with the bytes in retail order those are c[1..3], so the test and
 * the fill name the bytes.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Sets the actor's fade from its age against the record's ramp-in/out and lifetime,
 * pushes a node at the actor's position with its two edges rotated from the record's
 * offsets (and inset inner edges for a width), its colours and first frame timer,
 * then walks the older nodes: frees those past the record's maximum count, fades
 * them in and out along the trail, blends their colours toward the targets, sets
 * their sequence values and steps their texture frames.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline TrailPushNodeTrailSettings *trail_push_node_trail_settings(TrailPushNodeTrailOwner *owner)
{
    return (TrailPushNodeTrailSettings *)HOST(((RadialMeshTaskContainer *)HOST(owner->container_1c8))->settings_10);
}

static inline s32 trail_age(s32 lifetime, int delay_wide)
{
    s16 delay = (s16)delay_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 age = lifetime - delay;

    if (delay < 0) {
        age = -1 - delay;
    }
    return age;
}

/*
 * trail_push_node: pushes a new trail node and restyles the trail.
 *
 * Game: a trail effect as it grows, fades along its length and expires.
 * In: the trail actor (0x270-byte payload): field record +0x1C8 (ramp in/out, lifetime,
 *   maximum count, edge offsets, colours), delay +0x1FC, rotation +0x20C, position +0x24C,
 *   node list +0x25C.
 * Out: nothing.
 * Side effects: sets the actor's fade; allocates a node at the actor's position and links it;
 *   frees nodes past the maximum; writes each node's fade, colours (blended toward the
 *   targets), sequence values and texture frame.
 * Confirmed: read from code; fixed in PR #24, the second round of the colour hunt: the
 *   `word & 0xffffff` test and fill took in the alpha on the host
 *   (the development notes).
 */
void trail_push_node(TrailPushNodeTrailOwner *owner)
{
    s32 index;
    TrailPushNodeTrailSettings *settings;
    s16 delay;
    s32 age;
    TrailPushNodeTrailNode *next;
    TrailPushNodeTrailNode *node;
    s32 frame_count;
    s32 ramp_in;
    s32 primary_b;
    s32 primary_g;
    s32 ramp_out;
    s32 primary_r;
    s32 lifetime;
    s32 alternate_r;
    s32 alternate_g;
    s32 alternate_b;
    TrailPushNodeTrailNode *prev;
    f32 position;
    f32 primary_dr;
    f32 primary_dg;
    f32 primary_db;
    f32 alternate_dr;
    f32 alternate_dg;
    f32 alternate_db;
    f32 spacing;
    f32 count;
    f32 one;
    f32 width;
    s32 blend;
    f32 t;
    f32 scale;
    s32 period;
    Matrix4x4 matrix;
    s32 target_r;
    s32 target_g;
    Vec3f first_delta;
    Vec3f second_delta;
    Vec3f first;
    Vec3f second;

    settings = trail_push_node_trail_settings(owner);
    delay = owner->delay_1fc;
    lifetime = settings->lifetime_cc;
    ramp_in = settings->ramp_in_c4;
    ramp_out = settings->ramp_out_c8;
    age = trail_age(lifetime, delay);

    one = count = 1.0f;
    for (next = (TrailPushNodeTrailNode *)HOST(owner->nodes_25c); next != 0; next = next->next_58) {
        count += one;
    }
    next = (TrailPushNodeTrailNode *)HOST(owner->nodes_25c);
    spacing = (f32)settings->max_nodes_b8 / count;

    node = arena_allocate_counted_list0(1, sizeof(TrailPushNodeTrailNode));
    node->flags_3c = 0;
    frame_count = effect_param_pairs_count(owner, 0x3d);

    if (age < ramp_in) {
        owner->fade_01c = 1.0f / ramp_in * age + -1.0f;
    } else if (age == ramp_in) {
        owner->fade_01c = 0.0f;
    } else if (age > 0) {
        if (age > lifetime - ramp_out && lifetime > 0) {
            owner->fade_01c = 1.0f / ramp_out * (lifetime - age) + -1.0f;
        } else if (age == lifetime) {
            owner->fade_01c = -1.0f;
        }
    }

    node->base_00 = owner->position_24c;
    node->edge_a_0c = node->base_00;
    node->edge_b_18 = node->base_00;
    first.x = settings->first_offset_9c.x;
    first.y = settings->first_offset_9c.y;
    first.z = settings->first_offset_9c.z;
    second.x = settings->second_offset_a8.x;
    second.y = settings->second_offset_a8.y;
    second.z = settings->second_offset_a8.z;
    ((void (*)(Matrix4x4))render_matrix_set_identity)(matrix);
    ((void (*)(Matrix4x4, s32, s32, s32))render_matrix_rotate_zyx)(matrix, owner->rotation_20c[0], owner->rotation_20c[1],
                owner->rotation_20c[2]);
    ((void (*)(Matrix4x4, const void *, void *))render_matrix_transform_point)(matrix, &first, &first_delta);
    ((void (*)(Matrix4x4, const void *, void *))render_matrix_transform_point)(matrix, &second, &second_delta);
    node->edge_a_0c.x += first_delta.x;
    node->edge_a_0c.y += first_delta.y;
    node->edge_a_0c.z += first_delta.z;
    node->edge_b_18.x += second_delta.x;
    node->edge_b_18.y += second_delta.y;
    node->edge_b_18.z += second_delta.z;

    if (settings->width_78 != 0) {
        width = 0.005f * (f32)settings->width_78;
        width = width > 0.5f ? 0.5f : width;
        first.x = node->edge_b_18.x - node->edge_a_0c.x;
        first.y = node->edge_b_18.y - node->edge_a_0c.y;
        first.z = node->edge_b_18.z - node->edge_a_0c.z;
        blend = (s16)(255.0f * width);
        node->blend_54 = blend;
        node->blend_56 = 0xff - blend;
        first.x *= width;
        first.y *= width;
        first.z *= width;
        node->inner_a_24.x = node->edge_a_0c.x + first.x;
        node->inner_a_24.y = node->edge_a_0c.y + first.y;
        node->inner_a_24.z = node->edge_a_0c.z + first.z;
        node->inner_b_30.x = node->edge_b_18.x - first.x;
        node->inner_b_30.y = node->edge_b_18.y - first.y;
        node->inner_b_30.z = node->edge_b_18.z - first.z;
        node->flags_3c |= 1;
    } else {
        node->inner_a_24 = node->edge_a_0c;
        node->inner_b_30 = node->edge_b_18;
    }

    if (settings->fade_in_b4 != 0) {
        node->primary_40.c[0] = 0;
    } else {
        node->primary_40.c[0] = 0xff;
    }
    node->primary_40.c[1] = settings->primary_r_5c;
    node->primary_40.c[2] = settings->primary_g_60;
    node->primary_40.c[3] = settings->primary_b_64;
    /* skies: retail's `(word & 0xffffff) == 0` and `word |= 0xffffff` test and set the
     * red, green and blue bytes c[1..3]; on this host the word's low bytes are c[0..2]. */
    if ((node->primary_40.c[1] | node->primary_40.c[2] | node->primary_40.c[3]) == 0) {
        node->primary_40.c[1] = node->primary_40.c[2] = node->primary_40.c[3] = 0xff;
    }

    if (settings->alternate_mode_7c != 1 && settings->alternate_mode_7c != 2) {
        node->alternate_44.word = node->primary_40.word;
    } else {
        node->alternate_44.c[1] = settings->alternate_r_84;
        node->alternate_44.c[2] = settings->alternate_g_88;
        node->alternate_44.c[3] = settings->alternate_b_8c;
        if ((node->alternate_44.c[1] | node->alternate_44.c[2] | node->alternate_44.c[3]) == 0) {
            node->alternate_44.word = node->primary_40.word;
        }
    }

    primary_r = settings->primary_r_5c;
    primary_g = settings->primary_g_60;
    primary_b = settings->primary_b_64;
    alternate_r = settings->alternate_r_84;
    alternate_g = settings->alternate_g_88;
    alternate_b = settings->alternate_b_8c;
    target_r = settings->primary_target_r_6c;
    target_g = settings->primary_target_g_70;
    primary_dr = target_r - primary_r;
    primary_dg = target_g - primary_g;
    primary_db = settings->primary_target_b_74 - primary_b;
    target_r = settings->alternate_target_r_90;
    target_g = settings->alternate_target_g_94;
    alternate_dr = target_r - alternate_r;
    alternate_dg = target_g - alternate_g;
    alternate_db = settings->alternate_target_b_98 - alternate_b;

    node->frame_4c = 0;
    node->frame_timer_48 =
        ((s32 (*)(void *, s32, s32))pair_table_second_word)(effect_parameter_address(owner, 0x3d), 0, effect_param_pairs_count(owner, 0x3d)) - 1;
    node->field_52 = 0;
    node->sequence_50 = 0;
    node->next_58 = next;
    owner->nodes_25c = GUEST(node);

    position = spacing + spacing;
    index = 2;
    prev = node;
    while (next != 0) {
        if (index > settings->max_nodes_b8) {
            prev->next_58 = 0;
            while (next != 0) {
                prev = next;
                next = next->next_58;
                if (prev != 0) {
                    arena_free_list0(prev);
                    prev = 0;
                }
            }
        } else {
            if ((f32)settings->fade_in_b4 > position) {
                scale = 255.0f /
                    (f32)trail_push_node_trail_settings(owner)->fade_in_b4;
                next->primary_40.c[0] = scale * position;
            } else {
                next->primary_40.c[0] = 0xff;
            }
            if ((f32)(settings->max_nodes_b8 - settings->fade_out_bc) <= position) {
                next->primary_40.c[0] = 255.0f / (f32)settings->fade_out_bc *
                    ((f32)settings->fade_out_bc -
                     (position - (s32)(settings->max_nodes_b8 - settings->fade_out_bc)));
            }

            t = (f32)(index - 1) / (f32)settings->max_nodes_b8;
            if (settings->primary_mode_68 == 1) {
                next->primary_40.c[1] = primary_r + primary_dr * t;
                next->primary_40.c[2] = primary_g + primary_dg * t;
                next->primary_40.c[3] = primary_b + primary_db * t;
            }
            if (settings->alternate_mode_7c == 2) {
                next->alternate_44.c[1] = alternate_r + alternate_dr * t;
                next->alternate_44.c[2] = alternate_g + alternate_dg * t;
                next->alternate_44.c[3] = alternate_b + alternate_db * t;
            }

            period = 1;
            if (settings->sequence_period_c0 != 0) {
                period = settings->sequence_period_c0;
            }
            next->sequence_50 = (index - 1) % period * 0xff / period;

            if (next->frame_timer_48 == 0 && next->frame_4c < frame_count) {
                next->frame_4c++;
                if (next->frame_4c == frame_count && settings->wrap_frames_54 == 1) {
                    next->frame_4c = 0;
                }
                if (next->frame_4c < frame_count) {
                    next->frame_timer_48 = ((s32 (*)(void *, s32, s32))pair_table_second_word)(effect_parameter_address(owner, 0x3d),
                                                       next->frame_4c, frame_count) - 1;
                }
            } else if (next->frame_4c != frame_count) {
                next->frame_timer_48--;
            }
            if (next->frame_4c == frame_count && next->frame_4c > 0) {
                next->frame_4c = frame_count - 1;
            }

            position += spacing;
            prev = next;
            next = next->next_58;
            index++;
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800B63A4: task callback of the trail effect --- */

#define TRAIL_EFFECT_TASK_SETTINGS(owner) ((TrailEffectTaskSettings *)HOST(((RadialMeshTaskContainer *)HOST((owner)->container_1c8))->settings_10))

#define TRAIL_EFFECT_TASK_RESOURCE(owner) ((TrailEffectTaskResource *)HOST((owner)->resource_100))

/*
 * Departure from the decomp: the
 * actor (a 0x270-byte payload) and its script state (actor +0x1D8, 0x320 bytes) keep
 * their retail layout, so the texture list (+0x100), field record (+0x1C8), the
 * record's parameter list (record +0x10), the state slot, the trail node list
 * (+0x25C) and the per-kind slots (+0x260, +0x264) hold guest addresses (guest.h),
 * read through HOST() and stored through GUEST(); the pending/active bytes (+0x1FA,
 * +0x1FB), delay (+0x1FC) and busy byte (+0x26C) are back at their retail offsets.
 * The handlers stored into the state's callback slots (+0x260, +0x31C) are guest
 * addresses of the retail functions: a host function pointer does not fit there. The
 * texture list keeps its retail layout (texture_cache_release_list: entry word, then 12-byte records
 * whose +0x08 resource word is a guest address). The trail nodes keep the view the
 * decomp declares.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Flag 0x20, or route mode 15 (main_mode_states), forces state 0xFF. State 0 waits (state
 * 4) until the record's parameter count reaches 0x3E, then creates the script state
 * and installs its handlers, registers the texture list (object_texture_list, texture_cache_register_list),
 * and goes to state 2 (mode 1: pending) or 1 (active). State 1 frees the trail when
 * active and runs the script until actor_poll_sync_record asks to start. State 2 applies a
 * pending start (delay from the record, angles and trail cleared) or pushes a node
 * (trail_push_node), draws (trail_effect_draw) unless the state is blocked or +0x184 is set,
 * and counts the delay down (back to state 1 at zero). States 3 and 0xFF free the
 * script state, release the textures and the trail, and finish the task.
 */

void trail_effect_task(TrailEffectTaskTask *task) {
    TrailEffectTaskOwner *owner;
    TrailEffectTaskRecordTask *record_task;
    TrailEffectTaskNode *node;
    s32 state;
    u32 flags_18;
    f32 value_20;
    s16 delay_1fc;

    owner = task->owner_24;
    if ((task->flags_18 & 0x20) != 0) {
        task->state_19 = 0xff;
    }
    if (main_mode_states[MAIN_MODE_FIELD] == 0xf) {
        task->state_19 = 0xff;
    }

    state = task->state_19;
    if (state == 4) {
        goto state_4;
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
            goto state_cleanup;
        }
        goto state_2;
    }
    else {
        if (state == 0xff) {
            goto state_cleanup;
        }
        if (state >= 0xff) {
            return;
        }
        return;
    }

state_0:
    task->pad_1a[1] = 0xfa;
    owner->field_26c = 1;
    if (TRAIL_EFFECT_TASK_SETTINGS(owner)->frame_00 < 0x3e) {
        task->state_19 = 4;
        goto done;
    }
    actor_script_state_create(task);
    record_task = (TrailEffectTaskRecordTask *)HOST(owner->record_task_1d8);
    if (record_task != 0) {
        *(u32 *)((u8 *)record_task + 0x1a0) = 0;
        *(GuestPtr *)((u8 *)record_task + 0x260) = GUEST((void *)effect_callback0_empty);
        *(GuestPtr *)((u8 *)record_task + 0x31c) = GUEST((void *)particle_emitter_callback13);
    }
    owner->resource_100 = GUEST(object_texture_list(owner));
    if (owner->resource_100 != 0) {
        texture_cache_register_list(TRAIL_EFFECT_TASK_RESOURCE(owner));
    }
    effect_attach_apply_if_fixed(owner);
    flags_18 = owner->flags_18;
    value_20 = -16.0f;
    owner->flags_18 = flags_18 | 0x1000;
    task->value_20 = value_20;
    if (TRAIL_EFFECT_TASK_SETTINGS(owner)->mode_48 == 1) {
        task->owner_24->pending_1fa = 1;
        task->state_19 = 2;
    } else {
        task->owner_24->active_1fb = 1;
        task->state_19 = 1;
    }
state_1:
    if (owner->active_1fb != 0) {
        node = (TrailEffectTaskNode *)HOST(owner->nodes_25c);
        if (node != 0) {
            while (node != 0) {
                TrailEffectTaskNode *old_node = node;
                node = node->next_58;
                if (old_node != 0) {
                    arena_free_list0(old_node);
                }
            }
            owner->nodes_25c = 0;
        }
        owner->active_1fb = 0;
    }
    if (script_actor_step(owner) == 0) {
        goto done;
    }
    if (actor_poll_sync_record(owner) != 1) {
        goto done;
    }
    task->owner_24->pending_1fa = 1;
    task->state_19 = 2;

state_2:
    record_task = (TrailEffectTaskRecordTask *)HOST(owner->record_task_1d8);
    effect_attach_update(owner, record_task);
    script_actor_step(owner);
    effect_object_resolve_placement(owner);
    if (owner->pending_1fa == 1) {
        owner->pending_1fa = 0;
        owner->active_1fb = 0;
        owner->delay_1fc = (s16)TRAIL_EFFECT_TASK_SETTINGS(owner)->delay_cc;
        if (owner->delay_1fc == 0) {
            owner->delay_1fc = -1;
        }
        *(s16 *)((u8 *)owner + 0x208) = 0;
        *(s16 *)((u8 *)owner + 0x20a) = 0;
        node = (TrailEffectTaskNode *)HOST(owner->nodes_25c);
        if (node != 0) {
            while (node != 0) {
                TrailEffectTaskNode *old_node = node;
                node = node->next_58;
                if (old_node != 0) {
                    arena_free_list0(old_node);
                }
            }
            owner->nodes_25c = 0;
        }
        goto done;
    }
    trail_push_node(owner);
    record_task = (TrailEffectTaskRecordTask *)HOST(owner->record_task_1d8);
    if (record_task != 0) {
        state = record_task->ready_1a0;
    } else {
        state = 1;
    }
    if (state == 0 && owner->field_184 == 0) {
        trail_effect_draw(owner);
    }
    delay_1fc = owner->delay_1fc;
    if (delay_1fc > 0) {
        owner->delay_1fc = (s16)(delay_1fc - 1);
        goto done;
    }
    if (delay_1fc == 0) {
        task->owner_24->active_1fb = 1;
        task->state_19 = 1;
        goto done;
    }
    if (-(delay_1fc + 1) <= (s16)TRAIL_EFFECT_TASK_SETTINGS(owner)->delay_cc) {
        owner->delay_1fc = (s16)(delay_1fc - 1);
    }
    goto done;

state_cleanup:
    actor_script_state_free(owner);
    if (owner->resource_100 != 0 && ((TrailEffectTaskResourceInner *)HOST(TRAIL_EFFECT_TASK_RESOURCE(owner)->inner_00))->field_08 != 0) {
        texture_cache_release_list(TRAIL_EFFECT_TASK_RESOURCE(owner), 0);
    }
    node = (TrailEffectTaskNode *)HOST(owner->nodes_25c);
    if (node != 0) {
        while (node != 0) {
            TrailEffectTaskNode *old_node = node;
            node = node->next_58;
            if (old_node != 0) {
                arena_free_list0(old_node);
            }
        }
        owner->nodes_25c = 0;
    }
    owner->field_264 = 0;
    owner->field_260 = 0;
    owner->nodes_25c = 0;
    route_task_release(task);
    goto done;

state_4:
    if (TRAIL_EFFECT_TASK_SETTINGS(owner)->frame_00 >= 0x3e) {
        task->state_19 = 0;
    }
done:
    ;
}

/* --- 0x800B676C: route ribbon renderer --- */

#define ROUTE_RIBBON_DRAW_SETTINGS(owner) ((Settings *)HOST(((RadialMeshTaskContainer *)HOST((owner)->manager_1c8))->settings_10))

/*
 * Departure from the decomp: the actor (a
 * 0x270-byte payload) keeps its retail layout, so its texture list (+0x100), field
 * record (+0x1C8), the record's parameter list (record +0x10) and the node list
 * (+0x25C) hold guest addresses (guest.h), read through HOST(); the draw flags
 * (+0x176) are back at their retail offset. The parameter list is retail words: its
 * +0x9C and +0xC0 words, declared `void *` but only tested against 0, are u32. The
 * render state is a host stack object, so it gets the texture list's host pointer.
 * The ribbon nodes keep the view the decomp declares.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Projects each pair of linked nodes to the screen and draws a camera-facing quad of
 * the node's width between them (textured and coloured from the record), plus two
 * outline strips when the record sets an outline, skipping clipped segments; on
 * courses 500..599 it raises the draw flags (0x5000 or 0x1000) for the duration.
 */

static inline s32 is_special_course(s32 course)
{
    return course >= 500 && course < 600;
}

static inline RouteRibbonDrawBool normalize_special(s32 value)
{
    return value != 0;
}

void route_ribbon_draw(RouteRibbonDrawOwner *owner)
{
    u8 alpha;
    unsigned int piece = 0; /* skies: --fps, which of the arc's quads (draw_names.h) */
    ProjectionPair projected;
    Vec3f transformed;
    Vec3f translation;
    Vec2 inner_quad[4];
    Vec2 outline_quad[4];
    RouteRibbonDrawRenderState render;
    u32 context[10];
    f32 matrix[16];
    Settings *settings;
    s32 color0_r;
    s32 color0_g;
    s32 color0_b;
    s32 color1_r;
    s32 color1_g;
    s32 color1_b;
    Vec2 *b_ptr;
    RouteRibbonDrawNode *node;
    RouteRibbonDrawRenderState *render_ptr;
    s32 first;
    s32 has_secondary;
    s32 has_texture;
    RouteRibbonDrawRouteState *route;
    u32 saved_flags;
    f32 outline;
    f64 outline_abs;
    f32 dy_squared;
    f32 start_y;
    f32 start_x;
    f32 prior_inner_minus_x;
    f32 prior_inner_minus_y;
    f32 prior_inner_plus_x;
    f32 prior_inner_plus_y;
    f32 prior_outer_minus_x;
    f32 prior_outer_minus_y;
    f32 prior_outer_plus_x;
    f32 prior_outer_plus_y;

    alpha = 0;
    render_ptr = &render;
    first = 1;
    node = (RouteRibbonDrawNode *)HOST(owner->nodes_25c);
    has_secondary = 0;
    settings = ROUTE_RIBBON_DRAW_SETTINGS(owner);
    has_texture = 0;
    saved_flags = 0;
    outline_abs = __fabs(settings->outline_84);
    outline = (f32)outline_abs;
    draw_context_init_default(context);
    effect_blend_mode_apply(context, settings->color_mode_74, &alpha);
    if (settings->color_mode_74 == 3) {
        render.scale_color_14 = 1;
    } else {
        render.scale_color_14 = 0;
    }

    color0_r = settings->color0_r_78;
    color0_g = settings->color0_g_7c;
    color0_b = settings->color0_b_80;
    if (color0_r != 0 || color0_g != 0 || color0_b != 0) {
        render.color_mode_18 = 1;
    } else {
        render.color_mode_18 = 0;
    }

    if (settings->textured_9c != 0) {
        has_texture = 1;
        render.texture_index_08 = (s16)settings->texture_index_a0;
    }

    render.coord_t_26 = 0;
    render.coord_s_24 = 0;
    render.tex_s0_0a = 0;
    render.tex_s1_0c = 0xff;
    render.tex_t0_0e = 0;
    render.tex_t1_10 = 0xff;
    render.color_mode_12 = 0;

    color1_r = settings->color1_r_88;
    color1_g = settings->color1_g_8c;
    color1_b = settings->color1_b_90;
    if ((color1_r != 0 || color1_g != 0 || color1_b != 0) &&
        render.color_mode_18 != 0) {
        has_secondary = 1;
    }

    context[9] = owner->context_value_2c;
    draw_context_push(context);

    {
        RouteRibbonDrawBool special = ROUTE_RIBBON_DRAW_BOOL_FALSE;

        render.resource_28 = 0;
        route = (RouteRibbonDrawRouteState *)((u8 *)&party_route);
        special = normalize_special(is_special_course(route->course_04));
        if (special != ROUTE_RIBBON_DRAW_BOOL_FALSE) {
            saved_flags = owner->flags_176;
            if (((RouteRibbonDrawRouteState *)((u8 *)&party_route))->route_00 == 0x219 ||
                ((RouteRibbonDrawRouteState *)((u8 *)&party_route))->route_00 == 0x1fa ||
                ((ROUTE_RIBBON_DRAW_SETTINGS(owner)->count_00 > 4
                      ? ROUTE_RIBBON_DRAW_SETTINGS(owner)->flags_14
                      : 0) & 4) != 0) {
                owner->flags_176 |= 0x5000;
            } else {
                owner->flags_176 |= 0x1000;
            }
        }
    }

    b_ptr = &projected.b;
    while (node != 0 && node->next_10 != 0) {
        f32 depth;
        f32 perspective;
        f32 dx_squared;
        f32 length;
        f32 expanded;
        f32 x_normal;
        f32 inner_x;
        f32 inner_y;
        f32 outer_y;
        f32 outer_x;
        f32 node_width;
        f32 y_normal;
        s32 clipped = 0;
        s32 alpha_value;

        render_matrix_project_to_screen(0, &node->position, &projected.a);
        render_matrix_project_to_screen(0, &node->next_10->position, b_ptr);
        render_matrix_copy_current_out(matrix);
        render_matrix_transform_direction(matrix, &node->position, &transformed);
        render_matrix_get_translation(matrix, &translation);

        depth = -1.0f * (transformed.z + translation.z);
        if (depth < 0.0f) {
            clipped = 1;
        }
        if (!(depth < 0.0f)) {
            depth *= -1.0f;
        }

        if (settings->perspective_c0 != 0 && depth < 0.0f) {
            f32 depth_scale = -1.0f / depth;
            perspective = 0.1f * (depth_scale * camera_projection.scale);
        } else {
            perspective = 1.0f;
        }

        {
            f32 x;
            f32 y;
            const f32 side = skies_widescreen_margin(); /* skies: --widescreen's sides too */
            if ((x = projected.a.x) < 640.0f + side && x > -side &&
                (y = projected.a.y) < 480.0f && y > 0.0f) {
            } else if ((x = projected.b.x) < 640.0f + side && x > -side &&
                       (y = projected.b.y) < 480.0f && y > 0.0f) {
            } else {
                clipped = 1;
            }
        }

        dy_squared = (f32)fn_802629F0(projected.b.y - projected.a.y,
                                      2.0);
        dx_squared = (f32)fn_802629F0(projected.b.x - projected.a.x,
                                      2.0);
        length = math_signed_sqrt(dx_squared + dy_squared);
        x_normal = perspective * ((projected.b.y - (start_y = projected.a.y)) / length);
        y_normal = perspective * ((projected.b.x - (start_x = projected.a.x)) / length);
        node_width = node->width_0c;
        expanded = node_width + outline;
        inner_x = node_width * x_normal;
        inner_y = node_width * y_normal;
        outer_x = x_normal * expanded;
        outer_y = y_normal * expanded;

        if (first != 0) {
            inner_quad[0].x = start_x - inner_x;
            inner_quad[0].y = start_y + inner_y;
            inner_quad[1].x = start_x + inner_x;
            inner_quad[1].y = start_y - inner_y;
        } else {
            inner_quad[0].x = prior_inner_minus_x;
            inner_quad[0].y = prior_inner_minus_y;
            inner_quad[1].x = prior_inner_plus_x;
            inner_quad[1].y = prior_inner_plus_y;
        }

        prior_inner_minus_x = projected.b.x - inner_x;
        prior_inner_minus_y = projected.b.y + inner_y;
        prior_inner_plus_x = projected.b.x + inner_x;
        prior_inner_plus_y = projected.b.y - inner_y;
        inner_quad[3].x = prior_inner_minus_x;
        inner_quad[3].y = prior_inner_minus_y;
        inner_quad[2].x = prior_inner_plus_x;
        inner_quad[2].y = prior_inner_plus_y;

        render.color0_1c.bytes[0] = 0xff;
        if (render.color_mode_18 != 0) {
            render.color1_20.bytes[1] = (u8)color0_r;
            render.color0_1c.bytes[1] = (u8)color0_r;
            render.color1_20.bytes[2] = (u8)color0_g;
            render.color0_1c.bytes[2] = (u8)color0_g;
            render.color1_20.bytes[3] = (u8)color0_b;
            render.color0_1c.bytes[3] = (u8)color0_b;
        }
        if (has_texture != 0) {
            render.resource_28 = HOST(owner->resource_100);
        }

        alpha_value = (u8)(0.003921569f *
                           (f32)(render.color0_1c.bytes[0] * alpha));
        render.color1_20.bytes[0] = (u8)alpha_value;
        render.color0_1c.bytes[0] = (u8)alpha_value;
        if (clipped == 0) {
            skies_frame_rate_piece(++piece);
            ((void (*)(f32, RouteRibbonDrawRenderState *, Vec2 *, s32, s32))effect_quad_draw_projected)(depth, render_ptr, inner_quad, owner->flags_176, 0);
        }

        {
            u8 old_alpha = render.color0_1c.bytes[0];
            render.color1_20.bytes[0] = 0;
            render.resource_28 = 0;
            render.color0_1c.bytes[0] =
                (u8)(0.5f * (f32)old_alpha);
        }
        if (has_secondary != 0) {
            render.color1_20.bytes[1] = (u8)color1_r;
            render.color0_1c.bytes[1] = (u8)color1_r;
            render.color1_20.bytes[2] = (u8)color1_g;
            render.color0_1c.bytes[2] = (u8)color1_g;
            render.color1_20.bytes[3] = (u8)color1_b;
            render.color0_1c.bytes[3] = (u8)color1_b;
        }

        if (0.0f != outline) {
            outline_quad[0].x = inner_quad[0].x;
            outline_quad[0].y = inner_quad[0].y;
            outline_quad[3].x = inner_quad[3].x;
            outline_quad[3].y = inner_quad[3].y;
            if (first != 0) {
                outline_quad[1].x = projected.a.x - outer_x;
                outline_quad[1].y = projected.a.y + outer_y;
            } else {
                outline_quad[1].x = prior_outer_minus_x;
                outline_quad[1].y = prior_outer_minus_y;
            }
            prior_outer_minus_x = projected.b.x - outer_x;
            prior_outer_minus_y = projected.b.y + outer_y;
            outline_quad[2].x = prior_outer_minus_x;
            outline_quad[2].y = prior_outer_minus_y;
            if (clipped == 0) {
                skies_frame_rate_piece(++piece);
                ((void (*)(f32, RouteRibbonDrawRenderState *, Vec2 *, s32, s32))effect_quad_draw_projected)(depth, render_ptr, outline_quad,
                            owner->flags_176, 1);
            }

            outline_quad[0].x = inner_quad[1].x;
            outline_quad[0].y = inner_quad[1].y;
            outline_quad[3].x = inner_quad[2].x;
            outline_quad[3].y = inner_quad[2].y;
            if (first != 0) {
                outline_quad[1].x = projected.a.x + outer_x;
                outline_quad[1].y = projected.a.y - outer_y;
            } else {
                outline_quad[1].x = prior_outer_plus_x;
                outline_quad[1].y = prior_outer_plus_y;
            }
            prior_outer_plus_x = projected.b.x + outer_x;
            prior_outer_plus_y = projected.b.y - outer_y;
            outline_quad[2].x = prior_outer_plus_x;
            outline_quad[2].y = prior_outer_plus_y;
            if (clipped == 0) {
                skies_frame_rate_piece(++piece);
                ((void (*)(f32, RouteRibbonDrawRenderState *, Vec2 *, s32, s32))effect_quad_draw_projected)(depth, render_ptr, outline_quad,
                            owner->flags_176, 1);
            }
        }

        if (first != 0) {
            first = 0;
        }
        node = node->next_10;
    }

    {
        s32 restore = 0;

        if (route->course_04 >= 500 && route->course_04 < 600) {
            restore = 1;
        }
        restore = restore != 0;
        if (restore != 0) {
            owner->flags_176 = (u16)saved_flags;
        }
    }
    skies_frame_rate_piece(0);
    draw_context_pop(0);
}

/* --- 0x800B6F00: lay out a trail's nodes as a jittered arc --- */

/*
 * Departure from the decomp (its audited nonmatching source, port/nonmatching): the
 * actor (a 0x270-byte payload) keeps its retail layout, so its field record (+0x1C8),
 * the record's parameter list (record +0x10) and the node list (+0x25C) hold guest
 * addresses (guest.h), read through HOST(); the id (+0x1DC), rotation (+0x20C), count
 * (+0x22C), position (+0x24C) and scale (+0x258) are back at their retail offsets. The
 * parameter list is retail words: its +0xB8 word, declared `void *` but only tested
 * against 0, is a u32. The arc nodes keep the view the decomp declares.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Picks the arc's end: a point at the record's reach in front of the actor, or the
 * record's offset from the target actor (record id + the actor's id, actor_find_by_id),
 * randomly spread. It then places the first node at the actor with a random width
 * and the following nodes, up to the actor's count, along the straight line to the
 * end, bent toward the arc's circle (with random turns) and twisted by random offsets
 * as the record asks.
 */

/* trail_layout_arc: written from the decomp's audited source of 2026-10-02, which had the exact retail size
 * and differed from retail in 3 instruction rows, all register choices. The decomp has since matched the
 * function byte for byte under the reconstructed GC/1.3.2-skies-callcopy compiler variant (skiesrebuilt-direct
 * cd70f0c, src/matching). The match changed which registers the compiler picks and nothing the function
 * does, so this copy needed no change (compared 2026-11-21).
 */

static inline f32 random_unit(void)
{
    return 3.0517578e-5f * (f32)(s32)((u32 (*)(void))game_rand)();
}

static inline void init_arc_basis(f32 from_x, f32 from_y, f32 from_z, f32 to_x, f32 to_y, f32 to_z,
                                  f32 scale, f32 *mid_x_out, f32 *mid_y_out, f32 *mid_z_out,
                                  f32 *step_x_out, f32 *step_y_out, f32 *step_z_out)
{
    *mid_x_out = 0.5f * (to_x + from_x);
    *mid_y_out = 0.5f * (to_y + from_y);
    *mid_z_out = 0.5f * (to_z + from_z);
    *step_x_out = scale * (to_x - from_x);
    *step_y_out = scale * (to_y - from_y);
    *step_z_out = scale * (to_z - from_z);
}

/* trail_layout_arc: lay out a trail's nodes as a jittered arc
 *
 * Game: places every node of a trail effect (a chain of nodes)
 *   between its actor and a far end point. The first node sits on the actor; the rest
 *   are spaced evenly along the straight line to the end, each with a random width. When
 *   the record asks for a bend, the middle nodes are pushed out toward a circle through
 *   both ends, with optional random turns around the line; when it asks for a twist, each
 *   is also knocked off the line by a small random offset. The result is a line that
 *   bows and wobbles differently every time it is laid out. Which effects in the game use
 *   it has not been identified.
 * In: owner, the effect actor. Reads its position (+0x24C), rotation (+0x20C), id
 *   (+0x1DC), node count (+0x22C), step scale (+0x258) and node list (+0x25C), and from
 *   its record's parameter list (record at +0x1C8, list at record +0x10): attach flag
 *   (+0xB8), reach (+0xBC), target (+0x4C), mode (+0x50), offset (+0x54), spread (+0x98),
 *   width base and jitter (+0x60, +0x64), twist (+0x68), bend (+0x6C) and turn (+0x70).
 *   With no attach flag the end point comes from the target actor (record target + the
 *   actor's id, through actor_find_by_id and actor_node_pose_sample_at), or is the offset itself when there
 *   is no target.
 * Out: none.
 * Side effects: writes each node's position and width; writes the module scratch vector
 *   trail_arc_bend_vector[0]; draws many random numbers (game_rand), so it moves the shared
 *   random stream. The loop assumes the chain has exactly `count` nodes, as retail does:
 *   a shorter chain is read past its end and a longer one never leaves the loop.
 * Confirmed: read from code only, not yet watched in a port run or in Dolphin. The decomp
 *   matched this function byte for byte on 2026-11-15 (skiesrebuilt-direct cd70f0c,
 *   the decompiled source) from this same source, under a reconstructed compiler variant
 *   (GC/1.3.2-skies-callcopy; stock GC/1.3.2 leaves three register choices different).
 */
void trail_layout_arc(TrailLayoutArcOwner *owner)
{
    u8 matrix[0x40];
    Vec3f local;
    Vec3f start;
    u32 angles[3];
    Vec3f delta;
    TrailLayoutArcSettings *settings;
    TrailLayoutArcNode *cursor;
    s32 done;
    s32 index;
    TrailLayoutArcNode *node;
    s32 missing;
    s32 turn_x;
    s32 turn_y;
    s32 turn;
    void *handle;
    f32 radius2;
    f32 base;
    f32 jitter;
    f32 twist;
    f32 bend;
    f32 turn_unit;
    f32 mid_x;
    f32 mid_y;
    f32 mid_z;
    f32 length;
    f32 dy;
    f32 dx;
    f32 ey;
    f32 ex;
    f32 step_x;
    f32 acc_x;
    f32 step_y;
    f32 acc_y;
    f32 step_z;
    f32 acc_z;
    f32 half_step;
    f32 step;
    f32 spread;
    f32 dz;
    f32 ez;
    f32 offset;

    handle = 0;
    done = 0;
    missing = 0;
    settings = (TrailLayoutArcSettings *)HOST(((RadialMeshTaskContainer *)HOST(owner->container_1C8))->settings_10);
    if (settings->attach_B8 != 0) {
        local.y = 0.0f;
        local.x = 0.0f;
        local.z = settings->reach_BC;
        vector_rotate_by_angles(&local, &local, owner->rotation_20C[0], owner->rotation_20C[1], owner->rotation_20C[2]);
        start.x = local.x + owner->position_24C.x;
        start.y = local.y + owner->position_24C.y;
        start.z = local.z + owner->position_24C.z;
    } else {
        if (settings->target_4C != 0) {
            handle = ((void * (*)(u32))actor_find_by_id)((u16)(settings->target_4C + owner->id_1DC));
        }
        if (handle == 0) {
            missing = 1;
        }
        if (handle != 0) {
            handle = actor_script_target(handle);
        }
        local.x = settings->offset_54.x;
        local.y = settings->offset_54.y;
        local.z = settings->offset_54.z;
        if (missing == 0) {
            actor_node_pose_sample_at(handle, settings->mode_50, &start.x, 0, &local.x, 0, 1);
        } else {
            start = local;
        }
    }

    spread = settings->spread_98;
    if (0.0f != spread) {
        render_matrix_set_identity(matrix);
        local.z = spread;
        local.y = 0.0f;
        local.x = 0.0f;
        turn_x = (s32)(182.04445f * (360.0f * (3.0517578e-5f * (f32)(s32)((u32 (*)(void))game_rand)())));
        turn_y = (s32)(182.04445f * (360.0f * (3.0517578e-5f * (f32)(s32)((u32 (*)(void))game_rand)())));
        render_matrix_rotate_zyx(matrix, turn_x, turn_y, 0);
        render_matrix_transform_point(matrix, &local, &delta);
        start.x += delta.x;
        start.y += delta.y;
        start.z += delta.z;
    }

    base = settings->base_60;
    jitter = settings->jitter_64 * (3.0517578e-5f * (f32)(s32)((u32 (*)(void))game_rand)());
    node = (TrailLayoutArcNode *)HOST(owner->nodes_25C);
    node->position_00 = owner->position_24C;
    node->width_0C = jitter * (3.0517578e-5f * (f32)(s32)((u32 (*)(void))game_rand)()) + base;
    if (node->width_0C < 0.0f) {
        node->width_0C = 0.5f;
    }

    index = 2;
    cursor = node->next_10;
    dy = (f32)fn_802629F0(start.y - owner->position_24C.y, 2.0);
    dx = (f32)fn_802629F0(start.x - owner->position_24C.x, 2.0);
    dz = (f32)fn_802629F0(start.z - owner->position_24C.z, 2.0);
    length = math_signed_sqrt(dz + (dx + dy));
    step = length / (f32)owner->count_22C;
    effect_rotation_from_points(&owner->position_24C, &start, angles, 0, 3);
    angles[2] = (s32)(182.04445f * (360.0f * (3.0517578e-5f * (f32)(s32)((u32 (*)(void))game_rand)())));

    radius2 = length * (0.4f + random_unit());
    radius2 *= 0.25f * radius2;
    {
        f32 to_x;
        f32 from_y;
        f32 to_y;
        f32 scale;
        f32 from_z;
        f32 to_z;
        to_x = start.x;
        to_y = start.y;
        to_z = start.z;
        from_y = owner->position_24C.y;
        from_z = owner->position_24C.z;
        scale = owner->scale_258;
        init_arc_basis(owner->position_24C.x, from_y, from_z, to_x, to_y, to_z, scale,
                           &mid_x, &mid_y, &mid_z, &step_x, &step_y, &step_z);
    }
    acc_x = step_x;
    acc_y = step_y;
    acc_z = step_z;
    bend = 0.01f * (f32)settings->bend_6C;
    turn_unit = 360.0f / (f32)owner->count_22C;
    twist = (f32)settings->twist_68;
    turn = settings->turn_70;
    half_step = 0.5f * step;
    local.y = 0.0f;
    local.x = 0.0f;

    while (done == 0 || cursor != 0) {
        if (index > owner->count_22C) {
            done = 1;
            continue;
        }
        cursor->position_00.x = owner->position_24C.x + acc_x;
        acc_x += step_x;
        cursor->position_00.y = owner->position_24C.y + acc_y;
        acc_y += step_y;
        cursor->position_00.z = owner->position_24C.z + acc_z;
        acc_z += step_z;
        cursor->width_0C = jitter * (3.0517578e-5f * (f32)(s32)((u32 (*)(void))game_rand)()) + base;
        if (cursor->width_0C < 0.0f) {
            cursor->width_0C = 0.5f;
        }
        if (cursor->next_10 != 0) {
            if (0.0f != bend) {
                ey = (f32)fn_802629F0(mid_y - cursor->position_00.y, 2.0);
                ex = (f32)fn_802629F0(mid_x - cursor->position_00.x, 2.0);
                ez = (f32)fn_802629F0(mid_z - cursor->position_00.z, 2.0);
                trail_arc_bend_vector[0] = math_signed_sqrt(radius2 - (ez + (ex + ey)));
                if (turn != 0) {
                    angles[2] += (s32)(182.04445f * (3.0f * (turn_unit * (3.0517578e-5f * (f32)(s32)((u32 (*)(void))game_rand)())) - turn_unit));
                }
                render_matrix_set_identity(matrix);
                render_matrix_rotate_yxz(matrix, angles[0], angles[1], angles[2]);
                render_matrix_transform_point(matrix, trail_arc_bend_vector, &delta);
                delta.x *= bend;
                delta.y *= bend;
                delta.z *= bend;
                cursor->position_00.x += delta.x;
                cursor->position_00.y += delta.y;
                cursor->position_00.z += delta.z;
            }
            if (0.0f != twist) {
                offset = 0.01f * (twist * (3.0517578e-5f * (f32)(s32)((u32 (*)(void))game_rand)()));
                render_matrix_set_identity(matrix);
                local.z = half_step * offset;
                turn_x = (s32)(182.04445f * (360.0f * (3.0517578e-5f * (f32)(s32)((u32 (*)(void))game_rand)())));
                turn_y = (s32)(182.04445f * (360.0f * (3.0517578e-5f * (f32)(s32)((u32 (*)(void))game_rand)())));
                render_matrix_rotate_zyx(matrix, turn_x, turn_y, 0);
                render_matrix_transform_point(matrix, &local, &delta);
                cursor->position_00.x += delta.x;
                cursor->position_00.y += delta.y;
                cursor->position_00.z += delta.z;
            }
        }
        cursor = cursor->next_10;
        index++;
    }
}

/* --- 0x800B77E4: rebuild an arc effect's node chain --- */

/*
 * arc_effect_nodes_rebuild: rebuild an arc effect's node chain.
 *
 * Game: frees the chain and allocates parameter +0xB0 plus one nodes (at least two).
 * In: the effect object.
 * Out: none.
 * Side effects: frees and allocates.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void arc_effect_nodes_rebuild(ArcEffectNodesRebuildSelf *self) {
    ArcEffectNodesRebuildNode *node;
    int done;
    int index;
    int count;

    done = 0;
    node = ((ArcEffectNodesRebuildNode *)skies_host_address(self->nodes_25C));
    while (node != 0) {
        ArcEffectNodesRebuildNode *old_node = node;

        node = node->next_10;
        if (old_node != 0) {
            arena_free_list0(old_node);
        }
    }

    self->nodes_25C = 0;
    self->count_22C = 0;
    node = arena_allocate_counted_list0(1, 0x18);
    node->next_10 = 0;
    index = 2;
    self->nodes_25C = skies_guest_address(node);

    count = ((ArcEffectNodesRebuildSettings *)skies_host_address(((TrailContainer *)skies_host_address(self->manager_1C8))->settings_10))->count_B0 + 1;
    if (count <= 1) {
        count = 2;
    }
    self->count_22C = count;
    self->inverse_258 = 1.0f / (self->count_22C - 1);

    while (!done) {
        if (index > self->count_22C) {
            done = 1;
        } else {
            ArcEffectNodesRebuildNode *new_node = arena_allocate_counted_list0(1, 0x18);

            new_node->next_10 = node;
            node = new_node;
            index++;
            self->nodes_25C = skies_guest_address(node);
        }
    }
}

/* --- 0x800B7900: task callback of the arc effect --- */

#define ARC_EFFECT_TASK_SETTINGS(owner) ((ArcEffectTaskSettings *)HOST(((RadialMeshTaskContainer *)HOST((owner)->container_1c8))->settings_10))

#define ARC_EFFECT_TASK_RESOURCE(owner) ((TrailEffectTaskResource *)HOST((owner)->resource_100))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the actor
 * (a 0x270-byte payload) and its script state (actor +0x1D8, 0x320 bytes) keep their
 * retail layout, so the texture list (+0x100), field record (+0x1C8), the record's
 * parameter list (record +0x10), the state slot, the node list (+0x25C) and the
 * per-kind slots (+0x260, +0x264) hold guest addresses (guest.h), read through HOST()
 * and stored through GUEST(); the pending/active bytes (+0x1FA, +0x1FB), delay
 * (+0x1FC), counters (+0x22C..+0x230), position (+0x24C) and busy byte (+0x26C) are
 * back at their retail offsets. The handlers stored into the state's callback slots
 * (+0x260, +0x31C) are guest addresses of the retail functions: a host function
 * pointer does not fit there. The texture list keeps its retail layout (texture_cache_release_list:
 * entry word, then 12-byte records whose +0x08 resource word is a guest address). The
 * nodes keep the view the decomp declares.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Flag 0x20, or route mode 15 (main_mode_states), forces state 0xFF. State 0 waits (state
 * 4) until the record's parameter count reaches 0x33, then resets the counters, draws
 * a random interval, registers the texture list, creates the script state and
 * installs its handlers, sets the priority from the record and goes to state 2 (mode
 * 1: pending) or 1 (active). State 1 frees the chain when active and runs the script
 * until actor_poll_sync_record asks to start. State 2 returns to state 1 when the script asks to
 * stop, rebuilds the chain on a pending start (arc_effect_nodes_rebuild), jitters the position,
 * lays out and draws the arc (trail_layout_arc, route_ribbon_draw) when its timer is idle and
 * the state is ready, rearms the timer at random intervals and counts the delay down.
 * States 3 and 0xFF free the chain, release the textures and the script state, and
 * finish the task.
 *
 * Seen in: Bluheim's lightning along its wings (session 37, ticks 49819 to 50016: ten of these tasks, 60 quads
 * each). Every tick's arc is a new one (trail_layout_arc's random numbers), so --fps never blends it.
 */

static inline u16 random_timer(ArcEffectTaskSettings *settings) {
    f32 random;
    f32 range;
    f32 value;

    random = 3.0517578e-5f * (f32)game_rand();
    range = (f32)settings->timer_max_a8;
    value = (f32)settings->timer_min_a4;
    return (u16)(range * random + value);
}

void arc_effect_task(ArcEffectTaskTask *task) {
    ArcEffectTaskOwner *owner = task->owner_24;
    TrailEffectTaskRecordTask *record_task;
    ArcEffectNodesRebuildNode *node;
    ArcEffectTaskSettings *settings;
    s32 state;
    s16 delay;
    s32 value;
    f32 spread;
    f32 task_value;

    if ((task->flags_18 & 0x20) != 0) task->state_19 = 0xff;
    if (main_mode_states[MAIN_MODE_FIELD] == 0xf) task->state_19 = 0xff;

    state = task->state_19;
    if (state == 4) goto state_4;
    if (state < 4) {
        if (state == 1) goto state_1;
        if (state >= 1) goto state_2_dispatch;
        if (state >= 0) goto state_0;
        goto done;
state_2_dispatch:
        if (state >= 3) goto state_cleanup;
        goto state_2;
    } else {
        if (state == 0xff) goto state_cleanup;
        if (state >= 0xff) return;
        return;
    }

state_0:
    task->pad_1a[1] = 0xfa;
    owner->field_26c = 1;
    if (ARC_EFFECT_TASK_SETTINGS(owner)->frame_00 < 0x33) {
        task->state_19 = 4;
        goto done;
    }
    owner->pending_1fa = 0;
    owner->active_1fb = 0;
    owner->timer_22e = 0;
    owner->field_22c = 0;
    settings = ARC_EFFECT_TASK_SETTINGS(owner);
    owner->interval_230 = random_timer(settings);
    owner->delay_1fc = (s16)ARC_EFFECT_TASK_SETTINGS(owner)->delay_b4;
    if (owner->delay_1fc == 0) owner->delay_1fc = -1;
    owner->resource_100 = GUEST(object_texture_list(owner));
    if (owner->resource_100 != 0) texture_cache_register_list(ARC_EFFECT_TASK_RESOURCE(owner));
    actor_script_state_create(task);
    record_task = (TrailEffectTaskRecordTask *)HOST(owner->record_task_1d8);
    if (record_task != 0) {
        record_task->ready_1a0 = 0;
        *(GuestPtr *)((u8 *)record_task + 0x260) = GUEST((void *)effect_callback0_empty);
        *(GuestPtr *)((u8 *)record_task + 0x31c) = GUEST((void *)particle_emitter_callback13);
    }
    effect_attach_apply_if_fixed(owner);
    value = (s32)ARC_EFFECT_TASK_SETTINGS(owner)->frame_00 > 3
                ? ARC_EFFECT_TASK_SETTINGS(owner)->value_10 : 0;
    if (value > 0) task_value = (f32)-value;
    else task_value = -100.0f;
    task->value_20 = task_value;
    if (ARC_EFFECT_TASK_SETTINGS(owner)->mode_48 == 1) {
        task->owner_24->pending_1fa = 1;
        task->state_19 = 2;
    } else {
        task->owner_24->active_1fb = 1;
        task->state_19 = 1;
    }
state_1:
    if (owner->active_1fb != 0) {
        node = (ArcEffectNodesRebuildNode *)HOST(owner->nodes_25c);
        while (node != 0) {
            ArcEffectNodesRebuildNode *old_node = node;
            node = node->next_10;
            if (old_node != 0) arena_free_list0(old_node);
        }
        owner->nodes_25c = 0;
        owner->field_22c = 0;
        owner->active_1fb = 0;
    }
    if (script_actor_step(owner) == 0) goto done;
    if (actor_poll_sync_record(owner) != 1) goto done;
    task->owner_24->pending_1fa = 1;
    task->state_19 = 2;

state_2:
    record_task = (TrailEffectTaskRecordTask *)HOST(owner->record_task_1d8);
    effect_attach_update(owner, record_task);
    if (script_actor_step(owner) != 0 && actor_poll_sync_record(owner) == 2) {
        task->owner_24->active_1fb = 1;
        task->state_19 = 1;
        goto done;
    }
    effect_object_resolve_placement(owner);
    if (owner->pending_1fa != 0) {
        owner->pending_1fa = 0;
        owner->active_1fb = 0;
        owner->timer_22e = 0;
        owner->field_22c = 0;
        settings = ARC_EFFECT_TASK_SETTINGS(owner);
        owner->interval_230 = random_timer(settings);
        owner->delay_1fc = (s16)ARC_EFFECT_TASK_SETTINGS(owner)->delay_b4;
        if (owner->delay_1fc == 0) owner->delay_1fc = -1;
        arc_effect_nodes_rebuild(owner);
        owner->pending_1fa = 0;
    }

    settings = ARC_EFFECT_TASK_SETTINGS(owner);
    spread = settings->spread_94;
    if (spread == 0.0f) {
        f32 matrix[16];
        Vec3f angles;
        Vec3f delta;
        s32 x, y;
        render_matrix_set_identity(matrix);
        angles.y = 0.0f;
        angles.x = 0.0f;
        angles.z = spread;
        x = (s32)(182.04445f * (360.0f *
                    (3.0517578e-5f * (f32)game_rand())));
        y = (s32)(182.04445f * (360.0f *
                    (3.0517578e-5f * (f32)game_rand())));
        render_matrix_rotate_zyx(matrix, x, y, 0);
        render_matrix_transform_point(matrix, &angles, &delta);
        owner->position_24c.x += delta.x;
        owner->position_24c.y += delta.y;
        owner->position_24c.z += delta.z;
    }
    if (owner->timer_22e == 0) {
        record_task = (TrailEffectTaskRecordTask *)HOST(owner->record_task_1d8);
        state = record_task != 0 ? record_task->ready_1a0 : 1;
        if (state == 0 && owner->field_184 == 0) {
            trail_layout_arc(owner);
            /* skies: an arc laid out again is another arc, at random points: --fps has nothing of the last
             * tick's to blend it with, and shows it as the tick has it. */
            skies_frame_rate_born(task);
            SKIES_TASK_BORN((SkiesTask *)task); /* and the scene (task.h) */
            route_ribbon_draw(owner);
        }
    } else {
        owner->timer_22e--;
    }
    if (ARC_EFFECT_TASK_SETTINGS(owner)->interval_ac != 0) {
        owner->interval_230--;
        if (owner->interval_230 == 0) {
            owner->timer_22e = (u16)(ARC_EFFECT_TASK_SETTINGS(owner)->interval_ac *
                (3.0517578e-5f * (f32)game_rand()));
            if (owner->timer_22e == 0) owner->timer_22e = 1;
            settings = ARC_EFFECT_TASK_SETTINGS(owner);
            owner->interval_230 = random_timer(settings);
        }
    }
    delay = owner->delay_1fc;
    if (delay > 0) {
        owner->delay_1fc = (s16)(delay - 1);
        goto done;
    }
    if (delay == 0) {
        task->owner_24->active_1fb = 1;
        task->state_19 = 1;
        goto done;
    }
    goto done;

state_cleanup:
    node = (ArcEffectNodesRebuildNode *)HOST(owner->nodes_25c);
    while (node != 0) {
        ArcEffectNodesRebuildNode *old_node = node;
        node = node->next_10;
        if (old_node != 0) arena_free_list0(old_node);
    }
    owner->nodes_25c = 0;
    owner->field_22c = 0;
    if (owner->resource_100 != 0 && ((TrailEffectTaskResourceInner *)HOST(ARC_EFFECT_TASK_RESOURCE(owner)->inner_00))->field_08 != 0)
        texture_cache_release_list(ARC_EFFECT_TASK_RESOURCE(owner), 0);
    actor_script_state_free(owner);
    owner->field_264 = 0;
    owner->field_260 = 0;
    owner->nodes_25c = 0;
    route_task_release(task);
    goto done;

state_4:
    if (ARC_EFFECT_TASK_SETTINGS(owner)->frame_00 >= 0x33)
        task->state_19 = 0;
done:
    ;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800B8028: resolves the segment's animation frame to a texture index in table 0x26 --- */

/* Resolves the segment's animation frame to a texture index in table 0x26. */
static inline s16 ribbon_segment_texture_index_frame_index(RibbonSegmentTextureIndexTrail *trail, RibbonSegmentTextureIndexSegment *segment)
{
    u32 count = ((u32 (*)(void *, u32))effect_param_pairs_count)(trail, 0x26);
    void *table = effect_parameter_address(trail, 0x26);

    return (s32)(__UINTPTR_TYPE__)pair_table_first_word(table, segment->frame_4C, count);
}

void ribbon_segment_texture_index(RibbonSegmentTextureIndexTrail *trail)
{
    Vec3f corners[4];
    RibbonSegmentTextureIndexState state;
    RibbonSegmentTextureIndexRecord record;
    Vec2 projected[4];
    u8 shade;
    RibbonSegmentTextureIndexSegment *segment;
    RibbonSegmentTextureIndexState *output;
    RibbonSegmentTextureIndexView *view;
    s16 scroll_dx;
    s16 scroll_dy;

    shade = 0;
    output = &state;
    for (segment = ((RibbonSegmentTextureIndexSegment *)skies_host_address(trail->segments_25C)); segment != 0 && segment->next_58 != 0; segment = segment->next_58) {
        corners[0] = segment->outer_0C;
        corners[1] = segment->next_58->outer_0C;
        corners[2] = segment->next_58->inner_18;
        corners[3] = segment->inner_18;
        if (((RibbonSegmentTextureIndexView *)skies_host_address(((RibbonSegmentTextureIndexCamera *)skies_host_address(trail->camera_1C8))->view_10))->projected_58 == 1) {
            render_matrix_project_to_screen(0, &corners[0], &projected[0]);
            render_matrix_project_to_screen(0, &corners[1], &projected[1]);
            render_matrix_project_to_screen(0, &corners[2], &projected[2]);
            render_matrix_project_to_screen(0, &corners[3], &projected[3]);
        }
        if (((RibbonSegmentTextureIndexView *)skies_host_address(((RibbonSegmentTextureIndexCamera *)skies_host_address(trail->camera_1C8))->view_10))->blend_4C == 1 && trail->texture_100 != 0) {
            state.index_08 = ribbon_segment_texture_index_frame_index(trail, segment);
            state.texture_28 = ((void *)skies_host_address(trail->texture_100));
        } else {
            state.texture_28 = 0;
        }
        state.color_a_1C[0] = segment->alpha_40;
        state.color_b_20[0] = segment->next_58->alpha_40;
        state.offset_x_24 = trail->scroll_x_208;
        state.offset_y_26 = trail->scroll_y_20A;
        state.mode_12 = 0;
        state.x_0A = segment->texture_50;
        state.y_0C = segment->next_58->texture_50;
        state.z_0E = 0;
        state.w_10 = 0xFF;
        if (state.x_0A > state.y_0C) {
            state.y_0C = 0xFF;
        }
        view = ((RibbonSegmentTextureIndexView *)skies_host_address(((RibbonSegmentTextureIndexCamera *)skies_host_address(trail->camera_1C8))->view_10));
        state.color_b_20[1] = state.color_a_1C[1] = view->red_5C;
        state.color_b_20[2] = state.color_a_1C[2] = view->green_60;
        state.color_b_20[3] = state.color_a_1C[3] = view->blue_64;
        if (state.color_a_1C[1] != 0 || state.color_a_1C[2] != 0 || state.color_a_1C[3] != 0) {
            state.color_mode_18 = 1;
        } else {
            state.color_mode_18 = 0;
        }
        draw_context_init_default(&record);
        effect_blend_mode_apply(&record, ((RibbonSegmentTextureIndexView *)skies_host_address(((RibbonSegmentTextureIndexCamera *)skies_host_address(trail->camera_1C8))->view_10))->shade_mode_50, &shade);
        state.color_a_1C[0] = 0.003921569f * (state.color_a_1C[0] * shade);
        state.color_b_20[0] = 0.003921569f * (state.color_b_20[0] * shade);
        if (((RibbonSegmentTextureIndexView *)skies_host_address(((RibbonSegmentTextureIndexCamera *)skies_host_address(trail->camera_1C8))->view_10))->shade_mode_50 == 3) {
            state.color_scale_14 = 1;
        } else {
            state.color_scale_14 = 0;
        }
        record.value_24 = trail->value_2C;
        draw_context_push(&record);
        render_set_clamped_wrap(0);
        render_set_texture_filter(0x2000);
        view = ((RibbonSegmentTextureIndexView *)skies_host_address(((RibbonSegmentTextureIndexCamera *)skies_host_address(trail->camera_1C8))->view_10));
        if (view->projected_58 == 1) {
            if (view->flags_18 & 0x80000) {
                trail->texture_index_176 = view->flags_18;
                effect_quad_draw_projected(-1.99f, output, projected, trail->texture_index_176, 1);
            } else {
                effect_quad_draw_projected(-1.99f, output, projected, trail->texture_index_176, 0);
            }
        } else {
            if (view->flags_18 & 0x80000) {
                trail->texture_index_176 = view->flags_18;
                effect_quad_draw_world(output, corners, trail->texture_index_176, 1);
            } else {
                effect_quad_draw_world(output, corners, trail->texture_index_176, 0);
            }
        }
        ((s32 (*)(void *))draw_context_pop)(0);
    }
    view = ((RibbonSegmentTextureIndexView *)skies_host_address(((RibbonSegmentTextureIndexCamera *)skies_host_address(trail->camera_1C8))->view_10));
    scroll_dx = view->scroll_x_94;
    scroll_dy = view->scroll_y_98;
    trail->scroll_x_208 += scroll_dx;
    trail->scroll_y_20A += scroll_dy;
    if (trail->scroll_x_208 < -0xFF) {
        trail->scroll_x_208 += 0x1FE;
    }
    if (trail->scroll_x_208 > 0xFF) {
        trail->scroll_x_208 -= 0x1FE;
    }
    if (trail->scroll_y_20A < -0xFF) {
        trail->scroll_y_20A += 0x1FE;
    }
    if (trail->scroll_y_20A > 0xFF) {
        trail->scroll_y_20A -= 0x1FE;
    }
}

/* --- 0x800B847C: advance a ribbon trail --- */

#define RIBBON_TRAIL_ADVANCE_CONFIG(owner) ((RibbonTrailAdvanceConfig *)HOST(((QuadEffectStepHolder *)HOST((owner)->resource_1C8))->config_10))

/*
 * Departure from the decomp: the actor (a
 * 0x270-byte payload) keeps its retail layout, so its field record (+0x1C8), the
 * record's parameter list (record +0x10) and the trail node list (+0x25C) hold guest
 * addresses (guest.h), read through HOST() and stored through GUEST(); the rotation
 * (+0x20C..+0x214) and position (+0x24C) are back at their retail offsets. The trail
 * nodes keep the view the decomp declares, whose 8-byte link ends at host +0x60: they
 * are allocated at that host size, where the decomp allocated retail's 0x5C bytes and
 * wrote 4 bytes past the block.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Pushes a node at the actor's position with its left and right edges rotated from
 * the record's offsets, its alpha and first frame timer, then walks the older nodes:
 * frees those past the record's limit, fades them in and out along the trail, sets
 * their phase and steps their texture frames.
 */

void ribbon_trail_advance(RibbonTrailAdvanceOwner *owner)
{
    RibbonTrailAdvanceNode *node;
    RibbonTrailAdvanceNode *head;
    RibbonTrailAdvanceNode *prev;
    RibbonTrailAdvanceConfig *config;
    u32 index;
    u32 count;
    u32 remaining;
    s32 divisor;
    f32 scale;
    u8 matrix[0x40];
    Vec3f offset_left;
    Vec3f offset_right;
    Vec3f left;
    Vec3f right;

    node = (RibbonTrailAdvanceNode *)HOST(owner->trail_25C);
    head = arena_allocate_counted_list0(1, sizeof(RibbonTrailAdvanceNode));
    head->origin_00 = owner->position_24C;
    head->left_0C = head->origin_00;
    head->right_18 = head->origin_00;
    config = RIBBON_TRAIL_ADVANCE_CONFIG(owner);
    left.x = config->left_68.x;
    left.y = config->left_68.y;
    left.z = config->left_68.z;
    right.x = config->right_74.x;
    right.y = config->right_74.y;
    right.z = config->right_74.z;
    render_matrix_set_identity(matrix);
    render_matrix_rotate_zyx(matrix, owner->rotation_20C, owner->rotation_210, owner->rotation_214);
    render_matrix_transform_point(matrix, &left, &offset_left);
    render_matrix_transform_point(matrix, &right, &offset_right);
    head->left_0C.x = head->left_0C.x + offset_left.x;
    head->left_0C.y = head->left_0C.y + offset_left.y;
    head->left_0C.z = head->left_0C.z + offset_left.z;
    head->right_18.x = head->right_18.x + offset_right.x;
    head->right_18.y = head->right_18.y + offset_right.y;
    head->right_18.z = head->right_18.z + offset_right.z;
    count = RIBBON_TRAIL_ADVANCE_CONFIG(owner)->count_80;
    if (count > 1) {
        scale = 255.0f / (f32)count;
        head->alpha_40 = (s32)(scale * 1.0f);
    } else {
        head->alpha_40 = 0xFF;
    }
    head->frame_4C = 0;
    head->step_48 = ((s32 (*)(void *, s32, s32))pair_table_second_word)(effect_parameter_address(owner, 0x26), 0, effect_param_pairs_count(owner, 0x26)) - 1;
    index = 2;
    head->field_52 = 0;
    head->phase_50 = 0;
    head->next_58 = node;
    owner->trail_25C = GUEST(head);
    prev = head;
    while (node != 0) {
        config = RIBBON_TRAIL_ADVANCE_CONFIG(owner);
        if (index > config->limit_84) {
            prev->next_58 = 0;
            while (node != 0) {
                prev = node;
                node = node->next_58;
                if (prev != 0) {
                    arena_free_list0(prev);
                    prev = 0;
                }
            }
        } else {
            count = config->count_80;
            if (count > index) {
                scale = 255.0f / (f32)count;
                node->alpha_40 = (s32)(scale * (f32)(s32)index);
            } else {
                node->alpha_40 = 0xFF;
            }
            config = RIBBON_TRAIL_ADVANCE_CONFIG(owner);
            remaining = config->limit_84 - config->fade_88;
            if (remaining <= index) {
                scale = 255.0f / (f32)config->fade_88;
                node->alpha_40 = (s32)(scale * (f32)(config->fade_88 - (index - remaining)));
            }
            divisor = 1;
            if (RIBBON_TRAIL_ADVANCE_CONFIG(owner)->divisor_8C != 0) {
                divisor = RIBBON_TRAIL_ADVANCE_CONFIG(owner)->divisor_8C;
            }
            node->phase_50 = (((s32)(index - 1) % divisor) * 0xFF) / divisor;
            if (node->step_48 == 0 && node->frame_4C < effect_param_pairs_count(owner, 0x26)) {
                node->frame_4C++;
                if (node->frame_4C == effect_param_pairs_count(owner, 0x26) &&
                    RIBBON_TRAIL_ADVANCE_CONFIG(owner)->loop_54 == 1) {
                    node->frame_4C = 0;
                }
                if (node->frame_4C < effect_param_pairs_count(owner, 0x26)) {
                    node->step_48 = ((s32 (*)(void *, s32, s32))pair_table_second_word)(effect_parameter_address(owner, 0x26), node->frame_4C,
                                                effect_param_pairs_count(owner, 0x26)) - 1;
                }
            } else {
                if (node->frame_4C != effect_param_pairs_count(owner, 0x26)) {
                    node->step_48--;
                }
            }
            if (node->frame_4C == effect_param_pairs_count(owner, 0x26) && node->frame_4C > 0) {
                node->frame_4C = effect_param_pairs_count(owner, 0x26) - 1;
            }
            prev = node;
            node = node->next_58;
            index++;
        }
    }
}

/* --- 0x800B88F8: task callback of the ribbon trail effect --- */

#define RIBBON_TRAIL_TASK_SETTINGS(owner) ((RibbonTrailTaskSettings *)HOST(((RadialMeshTaskContainer *)HOST((owner)->manager_1c8))->settings_10))

#define RIBBON_TRAIL_TASK_RESOURCE(owner) ((TrailEffectTaskResource *)HOST((owner)->data_100))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its script state (actor +0x1D8, 0x320 bytes)
 * keep their retail layout, so the texture list (+0x100), field record (+0x1C8), the
 * record's parameter list (record +0x10), the state slot, the trail node list
 * (+0x25C) and the per-kind slots (+0x260, +0x264) hold guest addresses (guest.h),
 * read through HOST() and stored through GUEST(); the pending/active bytes (+0x1FA,
 * +0x1FB), timer (+0x1FC), scroll offsets (+0x208, +0x20A) and busy byte (+0x26C) are
 * back at their retail offsets, and the view stops at the actor's 0x270 bytes (the
 * decomp's unused trailing pad is dropped). The handlers stored into the state's
 * callback slots (+0x260, +0x31C) are guest addresses of the retail functions: a host
 * function pointer does not fit there. The texture list keeps its retail layout
 * (texture_cache_release_list: entry word, then 12-byte records whose +0x08 resource word is a guest
 * address). The trail nodes keep the view the decomp declares.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Flag 0x20, or route mode 15 (main_mode_states), forces state 0xFF. State 0 waits (state
 * 4) until the record's parameter count reaches 0x27, then creates the script state
 * and installs its handlers, registers the texture list (object_texture_list, texture_cache_register_list)
 * and goes to state 2 (mode 1: pending) or 1 (active). State 1 frees the trail when
 * active and runs the script until actor_poll_sync_record asks to start. State 2 applies a
 * pending start (timer from the record, scroll and trail cleared) or advances the
 * trail (ribbon_trail_advance), sets the task priority from the actor's view depth, draws
 * (ribbon_segment_texture_index) unless the state is blocked or +0x184 is set, and counts the timer
 * down (back to state 1 at zero). States 3 and 0xFF free the script state and the
 * trail, release the textures and finish the task.
 */

void ribbon_trail_task(RibbonTrailTaskTask *task) {
    RibbonTrailTaskOwner *owner;
    struct RibbonTrailTaskData1D8 *record_task;
    TrailEffectTaskNode *node;
    s32 state;

    owner = task->owner_24;
    if ((task->flags_18 & 0x20) != 0) {
        task->state_19 = 0xff;
    }
    if (main_mode_states[MAIN_MODE_FIELD] == 0xf) {
        task->state_19 = 0xff;
    }
    state = task->state_19;
    if (state == 4) {
        goto state_4;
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
            goto state_cleanup;
        }
        goto state_2;
    } else {
        if (state == 0xff) {
            goto state_cleanup;
        }
        if (state >= 0xff) {
            return;
        }
        return;
    }

state_0:
    task->timer_1b = 0xfa;
    owner->byte_26c = 1;
    if (RIBBON_TRAIL_TASK_SETTINGS(owner)->kind_00 < 0x27) {
        task->state_19 = 4;
        goto done;
    }
    actor_script_state_create(task);
    record_task = (struct RibbonTrailTaskData1D8 *)HOST(owner->data_1d8);
    if (record_task != 0) {
        *(u32 *)((u8 *)record_task + 0x1a0) = 0;
        *(GuestPtr *)((u8 *)record_task + 0x260) = GUEST((void *)effect_callback0_empty);
        *(GuestPtr *)((u8 *)record_task + 0x31c) = GUEST((void *)particle_emitter_callback13);
    }
    owner->data_100 = GUEST(object_texture_list(owner));
    if (owner->data_100 != 0) {
        texture_cache_register_list(RIBBON_TRAIL_TASK_RESOURCE(owner));
    }
    effect_attach_apply_if_fixed(owner);
    owner->data_100 = GUEST(object_texture_list(owner));
    owner->flags_18 |= 0x1000;
    if (RIBBON_TRAIL_TASK_SETTINGS(owner)->mode_48 == 1) {
        task->owner_24->byte_1fa = 1;
        task->state_19 = 2;
    } else {
        task->owner_24->byte_1fb = 1;
        task->state_19 = 1;
    }
state_1:
    if (owner->byte_1fb == 1) {
        node = (TrailEffectTaskNode *)HOST(owner->nodes_25c);
        if (node != 0) {
            while (node != 0) {
                TrailEffectTaskNode *old_node = node;
                node = node->next_58;
                if (old_node != 0) {
                    arena_free_list0(old_node);
                }
            }
            owner->nodes_25c = 0;
        }
        owner->byte_1fb = 0;
    }
    if (script_actor_step(owner) == 0) {
        goto done;
    }
    if (actor_poll_sync_record(owner) != 1) {
        goto done;
    }
    task->owner_24->byte_1fa = 1;
    task->state_19 = 2;

state_2:
    record_task = (struct RibbonTrailTaskData1D8 *)HOST(owner->data_1d8);
    effect_attach_update(owner, record_task);
    script_actor_step(owner);
    effect_object_resolve_placement(owner);
    if (owner->byte_1fa == 1) {
        owner->byte_1fa = 0;
        owner->byte_1fb = 0;
        owner->timer_1fc = RIBBON_TRAIL_TASK_SETTINGS(owner)->timer_90;
        if (owner->timer_1fc == 0) {
            owner->timer_1fc = -1;
        }
        owner->value_208 = 0;
        owner->value_20a = 0;
        node = (TrailEffectTaskNode *)HOST(owner->nodes_25c);
        if (node != 0) {
            while (node != 0) {
                TrailEffectTaskNode *old_node = node;
                node = node->next_58;
                if (old_node != 0) {
                    arena_free_list0(old_node);
                }
            }
            owner->nodes_25c = 0;
        }
        goto done;
    }
    ribbon_trail_advance(owner);
    {
        Vec3f value;
        ((void (*)(s32, void *, Vec3f *))render_matrix_transform_point)(0, &owner->pad_24c, &value);
        task->field_20 = -200.0f + value.z;
        record_task = (struct RibbonTrailTaskData1D8 *)HOST(owner->data_1d8);
        if (record_task != 0) {
            state = record_task->field_1a0;
        } else {
            state = 1;
        }
        if (state != 0) {
            goto timer;
        }
    }
    if (owner->field_184 == 0) {
        ribbon_segment_texture_index(owner);
    }
timer:
    if (owner->timer_1fc > 0) {
        owner->timer_1fc--;
    } else if (owner->timer_1fc == 0) {
        task->owner_24->byte_1fb = 1;
        task->state_19 = 1;
    }
    goto done;

state_cleanup:
    actor_script_state_free(owner);
    node = (TrailEffectTaskNode *)HOST(owner->nodes_25c);
    if (node != 0) {
        while (node != 0) {
            TrailEffectTaskNode *old_node = node;
            node = node->next_58;
            if (old_node != 0) {
                arena_free_list0(old_node);
            }
        }
        owner->nodes_25c = 0;
    }
    if (owner->data_100 != 0 && ((RibbonTrailTaskInner *)HOST(RIBBON_TRAIL_TASK_RESOURCE(owner)->inner_00))->field_08 != 0) {
        texture_cache_release_list(RIBBON_TRAIL_TASK_RESOURCE(owner), 0);
    }
    owner->data_264 = 0;
    owner->data_260 = 0;
    owner->nodes_25c = 0;
    route_task_release(task);
    goto done;
state_4:
    if (RIBBON_TRAIL_TASK_SETTINGS(owner)->kind_00 >= 0x27) {
        task->state_19 = 0;
    }
done:
    ;
}

/* --- 0x800B8CB8: child effect particle task step, depth-culled variant --- */

#define SLOTS(object) ((ChildParticleTaskCulledSlotList *)HOST((object)->list))

/*
 * Departure from the decomp: the effect objects (0x270-byte actor payloads, this task's
 * and its parent's) keep their retail layout, so the animation and resource slots
 * (+0xE8, +0xEC), field record (+0x1C8), the record's parameter list (record +0x10),
 * script state (+0x1D8) and the per-kind slots (+0x25C pending, +0x260 particle
 * payload, +0x264 slot list) hold guest addresses (guest.h), read through HOST(); a
 * slot copied from the parent copies the word. The task header is the host SkiesTask
 * (task.h): the decomp's `u8 pad_0c[0x0C]` after the 8-byte parent pointer put the
 * flags at host +0x1C; the pad is 0x8 bytes, keeping flags, state and timer at their
 * retail +0x18..+0x1B and the object in slot 0 at host +0x28. pair_table_second_word returns the
 * frame entry's first word through a `void *`; its low 32 bits are taken as the
 * value. The parent's 0x108-byte runtime state (+0x260) keeps its retail layout, as
 * emitter_rebuild_state builds it: its frame table (+0x2C) is a guest address, which the
 * decomp's `void **` moved to host +0x30 along with the matrix. The particle payload
 * (0x80 bytes, scalars only) and the slot list keep the views the decomp declares.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * The child_particle_task particle state machine: state 0 inherits the parent's draw words
 * and goes to state 6, which copies the parent's matrix, offsets, scale and blend,
 * randomises scale and angle, inherits the animation and starts state 1. State 1
 * refreshes from the parent when asked, fades in and out over the parent's duration,
 * places the particle through the parent's matrix and draws it (attached_particle_place_draw) when it
 * is on screen and in front of the camera, moves it radially and around the pivot,
 * grows it (state 4 when its scale reaches zero), steps its texture frames and ends
 * at the parent's duration (state 2, or 4 when the parent left state 1). States 4,
 * 2 and 0xFF free the payload (2 also releases the parent's slot) and clear the task
 * (effect_task_clear_callback); the parent counts completed children and resets the draw state
 * once all are done.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

/* Retail callers also pass the frame count in r5; pair_table_second_word ignores it. */

void child_particle_task_culled(ChildParticleTaskCulledTask *task)
{
    ChildParticleTaskCulledData *d;
    ChildParticleTaskCulledTask *parent_task;
    ChildParticleTaskCulledObject *o;
    ChildParticleTaskCulledObject *p;
    ChildParticleTaskCulledParentPayload *b;
    ChildParticleTaskCulledPayload *a;
    int completed;
    f32 dx;
    f32 dz;

    o = task->object;
    d = (ChildParticleTaskCulledData *)HOST(((ChildParticleTaskCulledController *)HOST(o->controller))->data);
    a = (ChildParticleTaskCulledPayload *)HOST(o->payload);
    parent_task = task->parent;
    completed = 0;
    /* Retail leaves p/b unset on the two forced-exit paths
       */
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
        b = (ChildParticleTaskCulledParentPayload *)HOST(p->payload);
    }

    switch (task->state) {
    case 0:
        task->byte_1b = 251;
        o->word_100 = p->word_100;
        o->half_176 = p->half_176;
        o->flags |= 0x1000;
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
                f32 fraction = (f32)(s32)((u32 (*)(void))game_rand)() * (1.0f / 32768.0f);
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
            o->orientation.z = (s32)(65536.0f * ((f32)(s32)((u32 (*)(void))game_rand)() * (1.0f / 32768.0f)));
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
        if ((p->relation ? ((ChildParticleTaskCulledRelation *)HOST(p->relation))->mode : 1) == 0) {
            if (o->position_mode == 0) {
                Vec3f local = a->position;

                if (d->scale_local) {
                    local.x *= d->local_x;
                    local.z *= d->local_z;
                }
                render_matrix_push();
                light_bank1_to_view_space();
                light_bank2_to_view_space();
                render_matrix_copy(0, a->matrix);
                render_matrix_clear_translation(0);
                render_matrix_transform_point(0, &local, &o->position);
                render_matrix_pop();
                o->position.x += o->offset.x;
                o->position.y += o->offset.y;
                o->position.z += o->offset.z;
            }
            if (o->delay == 0) {
                ChildParticleTaskCulledMatrix view;
                Vec3f camera_space;
                Vec3f origin;
                Vec2 projected;
                f32 depth;
                f32 extent;

                ((void (*)(ChildParticleTaskCulledMatrix))render_matrix_copy_current_out)(view);
                ((void (*)(ChildParticleTaskCulledMatrix, const Vec3f *, Vec3f *))render_matrix_transform_direction)(view, &o->position, &camera_space);
                ((void (*)(ChildParticleTaskCulledMatrix, Vec3f *))render_matrix_get_translation)(view, &origin);
                depth = camera_space.z + origin.z;
                extent = 0.2f * (camera_projection.scale * (a->radius * (1.0f / depth)));
                render_matrix_project_to_screen(0, &o->position, &projected);
                if (projected.x < 640.0f + (extent + skies_widescreen_margin()) && /* skies: --widescreen's sides too */
                    projected.x > -(extent + skies_widescreen_margin()) &&
                    projected.y < 480.0f + extent && projected.y > -extent && depth >= 0.0f) {
                    attached_particle_place_draw(o, p);
                } else {
                    SKIES_PHOTO_DRAW_PAST_EDGE(o, attached_particle_place_draw(o, p));
                }
            }
        }
        {
            Vec3f pivot = culled_child_particle_pivot;
            /* Unset when the radial step is below 0.001 (retail bug). */
            int result;
            f32 step;
            s32 angle;

            a->position.y = a->speed * b->vertical_factor + a->position.y;
            step = a->speed * b->radial_factor;
            if (__fabs(step) >= (double)0.001f) {
                if (d->mode == 0 || d->mode == 4) {
                    result = point_push_from_centre(&a->position, &pivot, 0, step);
                } else {
                    pivot.y = a->position.y;
                    result = point_push_from_centre(&a->position, &pivot, 1, step);
                }
            }
            a->speed += a->acceleration;
            angle = a->angular_speed;
            if ((angle != 0 || b->angular_accel != 0) && result) {
                dx = a->position.x - pivot.x;
                dz = a->position.z - pivot.z;
                if (dx || dz) {
                    f32 s = angle_sine_16bit(angle);
                    f32 c = angle_cosine_16bit(angle);

                    a->position.x = dx * c - dz * s;
                    a->position.z = dx * s + dz * c;
                    a->position.x += pivot.x;
                    a->position.z += pivot.z;
                }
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
                        (s32)(__UINTPTR_TYPE__)pair_table_second_word((void **)HOST(b->frames), a->frame, b->frame_count) - 1;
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
        slot_list_clear_slot(SLOTS(p), o->slot);
    case 255:
        if (a) {
            arena_free_list0(a);
        }
        o->list = 0;
        o->payload = 0;
        o->pending = 0;
        task->state = 5;
    case 5:
        effect_task_clear_callback(&task->word_00);
        completed = 1;
        break;
    case 254:
        break;
    default:
        if (parent_task->state == 1) {
            slot_list_clear_slot(SLOTS(p), o->slot);
            task->state = 5;
        }
        break;
    }
    if (b && !completed) {
        ++p->completed;
    }
    if (b && p->completed == SLOTS(p)->count && (b->flags & 2)) {
        draw_context_pop(0);
    }
}
