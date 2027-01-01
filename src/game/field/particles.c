/*
 * particles: particle effects: geometry particles, bursts and smoke emitters.
 */

#include "guest.h"
#include "main_mode.h"
#include "facing_hooks.h"
#include "widescreen_pin.h" /* skies_widescreen_margin */
#include "vec3f.h"
#include "field_actor.h"

typedef signed int s32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef float f32;
typedef signed char s8;
typedef signed short s16;
typedef double f64;

typedef struct Vec2 {
    f32 x;
    f32 y;
} Vec2;

typedef union FloatOrInt {
    f32 f;
    s32 i;
} FloatOrInt;

typedef struct RawVec3 {
    f32 x;
    f32 y;
    u32 z_bits;
} RawVec3;

typedef struct Resource {
    u32 pad_00;
    u32 count_04;
} Resource;

typedef struct TableEntry {
    u32 value_00;
    u32 value_04;
    u32 value_08;
} TableEntry;

typedef struct Payload {
    char pad_000[0x1A0];
    u32 active_1A0;
} Payload;

typedef struct ContextEntry {
    s32 value_00;
    char pad_04[0x48];
    u32 mode_4C;
    char pad_50[4];
    u32 flag_54;
    char pad_58[4];
    u32 flag_5C;
} ContextEntry;

typedef struct Context {
    char pad_00[0x10];
    GuestPtr entry_10;
} Context;

typedef struct Object {
    char pad_000[0x1C];
    f32 scale_01C;
    char pad_020[0x18];
    Vec3f vector_038;
    RawVec3 vector_044;
    Vec3f vector_050;
    char pad_05C[0x88];
    u32 handle_0E4;
    GuestPtr resource_0E8;
    u32 value_0EC;
    char pad_0F0[0x10];
    GuestPtr table_100;
    char pad_104[0x72];
    u16 flags_176;
    char pad_178[0x14];
    f32 frame_18C;
    f32 step_190;
    char pad_194[4];
    s32 done_198;
    char pad_19C[0x2C];
    GuestPtr context_1C8;
    char pad_1CC[0x0C];
    GuestPtr payload_1D8;
    char pad_1DC[0x30];
    Vec3f vector_20C;
    s32 count_218;
    char pad_21C;
    u8 state_21D;
    u8 color_21E;
    u8 color_21F;
    u8 color_220;
    u8 use_color_221;
    u8 active_222;
    char pad_223[0x35];
    f32 threshold_258;
    GuestPtr params_25C;
} Object;

typedef struct Record {
    Vec3f position_00;
    f32 vector_0C_x;
    f32 vector_0C_y;
    FloatOrInt vector_0C_z;
    Vec3f position_18;
    char pad_24[4];
    s32 table_index_28;
    u8 intensity_2C;
    char pad_2D[3];
    f32 frame_30;
} Record;

typedef struct RenderParams {
    f32 x_00;
    f32 y_04;
    u16 table_value_08;
    char pad_0A[2];
    s32 mode_0C;
    s32 use_color_10;
    u8 intensity_14;
    u8 color_15;
    u8 color_16;
    u8 color_17;
    u16 field_18;
    u16 field_1A;
    void *projected_1C;
} RenderParams;

typedef struct TrailParticleChildTaskRotation {
    s32 x;
    s32 y;
    s32 z;
} TrailParticleChildTaskRotation;

typedef struct TrailParticleChildTaskConfig {
    s32 count_00;
    u8 pad_04[0x0C];
    u32 value_10;
    u8 pad_14[0x30];
    s32 follow_44;
    u32 render_48;
    u32 texture_4c;
    u32 blend_50;
    u8 pad_54[0x04];
    f32 value_58;
    u8 pad_5c[0x04];
    u32 loop_60;
    u8 pad_64[0x04];
    f32 length_68;
    f32 length_range_6c;
    u32 check_70;
    u8 pad_74[0x04];
    s32 fade_78;
    s32 life_7c;
    s32 life_range_80;
    u32 spread_84;
    f32 gravity_88;
    u32 no_floor_8c;
    u32 scale_90;
    Vec3f scale_94;
    f32 spin_a0;
    u32 random_rotation_a4;
    s32 rotation_a8[3];
    s32 rotation_step_b4[3];
    u8 pad_c0[0x208];
    u32 color_2c8[3];
} TrailParticleChildTaskConfig;

typedef struct TrailParticleChildTaskHolder {
    u8 pad_00[0x10];
    GuestPtr config_10;
} TrailParticleChildTaskHolder;

typedef struct TrailParticleChildTaskRelation {
    u8 pad_000[0x1A0];
    s32 mode_1a0;
} TrailParticleChildTaskRelation;

typedef struct TrailParticleChildTaskParticle {
    Vec3f position;
    TrailParticleChildTaskRotation rotation;
    Vec3f scale;
    s32 delay_24;
    s32 frame_28;
    u8 alpha_2c;
    u8 pad_2d[0x03];
    f32 value_30;
} TrailParticleChildTaskParticle;

typedef struct TrailParticleChildTaskStrand {
    u8 pad_00[0x04];
    s32 done_04;
    s32 count_08;
    s32 life_0c;
    s32 fade_10;
    s32 age_14;
    f32 floor_18;
    f32 radius_1c;
    Vec3f velocity_20;
    u8 pad_2c[0x0C];
    f32 lift_38;
    u8 pad_3c[0x0C];
    u8 alpha_48;
    u8 pad_49[0x03];
} TrailParticleChildTaskStrand;

typedef struct TrailParticleChildTaskObject {
    u8 pad_000[0x18];
    u32 flags_18;
    f32 fade_1c;
    f32 color_20[3];
    u32 value_2c;
    u8 pad_030[0x20];
    Vec3f scale_50;
    u8 pad_05c[0x88];
    u32 handle_e4;
    u8 pad_0e8[0x18];
    u32 value_100;
    u8 pad_104[0x72];
    u16 draw_176;
    u8 pad_178[0x14];
    f32 value_18c;
    u8 pad_190[0x38];
    GuestPtr holder_1c8;
    u8 pad_1cc[0x0C];
    GuestPtr relation_1d8;
    u8 pad_1dc[0x10];
    s8 floor_1ec;
    u8 pad_1ed[0x19];
    s16 strand_count_206;
    u8 pad_208[0x04];
    TrailParticleChildTaskRotation rotation_20c;
    s32 anim_frames_218;
    u8 alpha_21c;
    u8 pad_21d;
    u8 color_21e[3];
    u8 colored_221;
    u8 plain_222;
    u8 pad_223[0x0F];
    u16 children_232;
    u16 segments_234;
    u8 pad_236[0x02];
    u16 value_238;
    u8 pad_23a[0x12];
    Vec3f position_24c;
    f32 radius_258;
    GuestPtr context_25c;
    GuestPtr strands_260;
    GuestPtr particles_264;
    GuestPtr draw_268;
} TrailParticleChildTaskObject;

typedef struct TrailParticleChildTaskTask TrailParticleChildTaskTask;
typedef struct TrailParticleChildTaskTask {
    u8 pad_00[0x08];
    TrailParticleChildTaskTask *parent_08;
    u8 pad_10[0x08];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a;
    u8 kind_1b;
    u8 pad_1c[0x04];
    f32 depth_20;
    TrailParticleChildTaskObject *object_24;
} TrailParticleChildTaskTask;

typedef struct TrailParticleChildTaskContext {
    u8 pad_00[0x24];
    u32 value_24;
} TrailParticleChildTaskContext;

typedef struct TrailColour {
    u8 a;
    u8 r;
    u8 g;
    u8 b;
} TrailColour;

typedef struct TrailPoint {
    Vec3f position;
    u8 pad_0C[0x08];
} TrailPoint;

typedef struct TrailPacket {
    Vec3f *positions_00;
    u32 *colours_04; /* packed ARGB words */
    void *extra_08;
    s32 count_0C;
} TrailPacket;

typedef struct TrailResource {
    TrailPacket *packet_00;
    s32 count_04;
    s32 type_08;
    s32 value_0C;
} TrailResource;

typedef struct Trail {
    TrailPoint *points_00;
    s32 done_04;
    s32 count_08;
    s32 limit_0C;
    s32 frame_10;
    u8 pad_14[0x08];
    Vec3f velocity_1C;
    f32 lift_28;
    f32 spread_2C;
    TrailColour colour_30;
    f32 colour_step_34[3];
} Trail;

typedef struct Config {
    s32 kind_00;
    u8 pad_04[0x0C];
    u32 value_10;
    u8 pad_14[0x30];
    s32 follow_44;
    u8 pad_48[0x04];
    f32 length_4C;
    f32 length_range_50;
    u8 pad_54[0x04];
    s32 life_58;
    s32 life_range_5C;
    u32 red_60;
    u32 green_64;
    u32 blue_68;
    u32 spread_6C;
    f32 gravity_70;
    u8 pad_74[0x08];
    u32 mode_7C;
    u32 no_floor_80;
} Config;

typedef struct Relation {
    u8 pad_000[0x1A0];
    s32 mode_1A0;
} Relation;

typedef struct SparkTrailChildTaskObject {
    u8 pad_000[0x2C];
    u32 value_2C;
    u8 pad_030[0x198];
    GuestPtr holder_1C8;
    u8 pad_1CC[0x0C];
    GuestPtr relation_1D8;
    u8 pad_1DC[0x10];
    s8 floor_1EC;
    u8 pad_1ED[0x19];
    s16 trail_count_206;
    u8 pad_208[0x04];
    TrailParticleChildTaskRotation rotation_20C;
    u8 pad_218[0x04];
    u8 alpha_21C;
    u8 pad_21D[0x15];
    u16 children_232;
    u16 segments_234;
    u8 pad_236[0x02];
    u16 value_238;
    u8 pad_23A[0x12];
    Vec3f position_24C;
    f32 floor_258;
    GuestPtr resource_25C;
    GuestPtr trails_260;
    GuestPtr particles_264;
} SparkTrailChildTaskObject;

typedef struct Task Task;
typedef struct Task {
    u8 pad_00[0x08];
    Task *parent_08;
    u8 pad_10[0x08];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A;
    u8 kind_1B;
    u8 pad_1C[0x04];
    f32 depth_20;
    SparkTrailChildTaskObject *object_24;
} Task;

typedef struct RenderContext {
    u8 pad_00[0x1C];
    s32 x_1C;
    s32 y_20;
    u32 value_24;
} RenderContext;

typedef struct Entry {
    u8 pad_00[0x48];
    u32 render_mode_48;
    u8 pad_4C[0x54 - 0x4C];
    u32 transform_mode_54;
    u8 pad_58[0x60 - 0x58];
    u32 fade_in_start_60;
    u32 fade_in_span_64;
    u32 fade_out_span_68;
    u32 fade_out_start_6C;
    u32 motion_start_70;
    u32 motion_end_74;
    u32 color_start_78;
    u32 color_span_7C;
    u32 color2_start_80;
    u32 color2_span_84;
    u32 rotation_start_88;
    u32 rotation_end_8C;
    f32 distance_90;
    Vec3f motion_step_94;
    TrailParticleChildTaskRotation rotation_step_A0;
    Vec3f color_step_AC;
    Vec3f color2_step_B8;
    u32 mode_x_C4;
    u32 mode_y_C8;
} Entry;

typedef struct ModelEffectPlaceParticleContext {
    u8 pad_00[0x10];
    GuestPtr entry_10;
} ModelEffectPlaceParticleContext;

typedef struct ModelEffectPlaceParticleObject ModelEffectPlaceParticleObject;
typedef struct ModelEffectPlaceParticleTask {
    u8 pad_00[0x24];
    ModelEffectPlaceParticleObject *owner_24;
} ModelEffectPlaceParticleTask;

typedef struct Work {
    ModelEffectPlaceParticleTask *source_task_00;
    s32 loop_04;
    void *cached_08;
    s32 count_0C;
    void *table_10;
    u32 frame_14;
    s32 delay_18;
    s32 index_1C;
} Work;

typedef struct ModelEffectPlaceParticleObject {
    u8 pad_000[0x1C];
    f32 scale_01C;
    u8 pad_020[0x38 - 0x20];
    Vec3f position_038;
    TrailParticleChildTaskRotation rotation_044;
    Vec3f color_050;
    Vec3f scale_05C;
    u8 pad_068[0xE4 - 0x68];
    GuestPtr handle_0E4;
    GuestPtr animation_0E8;
    u8 pad_0EC[0x100 - 0xEC];
    GuestPtr resource_100;
    u8 pad_104[0x18C - 0x104];
    f32 frame_18C;
    u8 pad_190[0x1C8 - 0x190];
    GuestPtr context_1C8;
    u8 pad_1CC[0x20C - 0x1CC];
    TrailParticleChildTaskRotation orientation_20C;
    u8 pad_218[0x24C - 0x218];
    Vec3f position_24C;
} ModelEffectPlaceParticleObject;

typedef struct ModelEffectPlaceParticleConstants {
    u8 pad_000[0x9C];
    Vec3f motion_9C;
    Vec3f scale_A8;
    TrailParticleChildTaskRotation rotation_B4;
    Vec3f anim_position_C0;
    TrailParticleChildTaskRotation anim_rotation_CC;
    Vec3f anim_scale_D8;
    Vec3f forward_E4;
} ModelEffectPlaceParticleConstants;

typedef struct GeometryEffectPlaceParticleRecord { s32 resource, duration; } GeometryEffectPlaceParticleRecord;

typedef struct GeometryConfig {
    u8 pad_00[0x24];
    u32 render_mode;
    u8 pad_28[8];
    u32 transform_mode;
    u8 pad_34[8];
    u32 fade_start, fade_length, fade_out_length, fade_end;
    u32 move_start, move_end;
    u32 scale_start, scale_length, scale2_start, scale2_length;
    u32 rotate_start, rotate_end;
    f32 distance;
    Vec3f movement;
    TrailParticleChildTaskRotation rotation;
    u8 pad_88[0xC];
    Vec3f scale_delta, scale2_delta;
    u32 first, second;
} GeometryConfig;

typedef struct Holder { u8 pad[0x10]; GuestPtr entry; } Holder;

typedef struct GeometryEffectPlaceParticleObject {
    u8 pad_00[0x1C];
    f32 opacity;
    u8 pad_20[0x18];
    Vec3f position;
    TrailParticleChildTaskRotation angles;
    Vec3f scale;
    u8 pad_5C[0x88];
    GuestPtr handle;
    u8 pad_E8[0x18];
    GuestPtr resource;
    u8 pad_104[0xC4];
    GuestPtr holder;
    u8 pad_1CC[0x40];
    TrailParticleChildTaskRotation orientation;
    u8 pad_218[0x34];
    Vec3f origin;
} GeometryEffectPlaceParticleObject;

typedef struct GeometryEffectPlaceParticleTask { u8 pad[0x24]; GeometryEffectPlaceParticleObject *owner; } GeometryEffectPlaceParticleTask;

typedef struct State {
    GeometryEffectPlaceParticleTask *task;
    s32 repeat;
    void *cached;
    s32 count;
    GeometryEffectPlaceParticleRecord *records;
    u32 tick;
    s32 remaining, index;
} State;

typedef struct GeometryEffectPlaceParticleConstants {
    u8 pad_00[0x78];
    Vec3f movement_78;
    TrailParticleChildTaskRotation rotation_84;
    Vec3f translated_90;
} GeometryEffectPlaceParticleConstants;

typedef struct Node {
    u8 pad_00[0x18];
    u8 flags_18;
} Node;

typedef struct ParticleEffectTaskObject ParticleEffectTaskObject;
typedef struct ParticleEffectTaskTask {
    u8 pad_00[0x08];
    Node *node_08;
    u8 pad_10[0x18 - 0x10];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A;
    u8 timer_1B;
    u8 pad_1C[4];
    f32 projected_20;
    ParticleEffectTaskObject *owner_24;
} ParticleEffectTaskTask;

typedef struct ParticleEffectTaskEntry {
    s32 kind_00;
    u8 pad_04[0x10 - 0x04];
    s32 value_10;
    u8 pad_14[4];
    u32 flags_18;
    u8 pad_1C[0x48 - 0x1C];
    u32 render_mode_48;
    u32 mode_4C;
    u32 flag_50;
    u32 transform_54;
    u32 animation_gate_58;
    u8 pad_5C[0x6C - 0x5C];
    u32 frame_limit_6C;
    u8 pad_70[0xC4 - 0x70];
    s32 delta_x_C4;
    s32 delta_y_C8;
    u8 pad_CC[4];
    f32 speed_D0;
} ParticleEffectTaskEntry;

typedef struct ParticleEffectTaskPayload {
    u8 pad_000[0x1A0];
    u32 active_1A0;
} ParticleEffectTaskPayload;

typedef struct ResourceData {
    u8 pad_00[8];
    GuestPtr data_08;
} ResourceData;

typedef struct ParticleEffectTaskResource {
    GuestPtr inner_00;
    u32 count_04;
} ParticleEffectTaskResource;

typedef struct ParticleEffectTaskWork {
    ParticleEffectTaskTask *source_task_00;
    s32 field_04;
    void *cached_08;
    s32 count_0C;
    void *table_10;
    u32 frame_14;
    u32 limit_18;
    s32 index_1C;
    f32 x_20;
    f32 y_24;
} ParticleEffectTaskWork;

typedef struct ParticleEffectTaskObject {
    u8 pad_000[0x18];
    u32 flags_018;
    f32 scale_01C;
    u8 pad_020[0x2C - 0x20];
    u32 context_value_02C;
    s32 field_030;
    s32 field_034;
    Vec3f vector_038;
    TrailParticleChildTaskRotation vector_044;
    Vec3f vector_050;
    f32 scale_x_05C;
    f32 scale_y_060;
    u8 pad_064[0xE4 - 0x64];
    GuestPtr handle_0E4;
    GuestPtr resource_0E8;
    u8 pad_0EC[0x100 - 0xEC];
    GuestPtr resource_100;
    u8 pad_104[0x176 - 0x104];
    u16 flags_176;
    u8 pad_178[0x18C - 0x178];
    f32 frame_18C;
    f32 step_190;
    u8 pad_194[4];
    s32 done_198;
    u32 value_19C;
    u8 pad_1A0[0x1C8 - 0x1A0];
    GuestPtr context_1C8;
    u8 pad_1CC[0x1D8 - 0x1CC];
    GuestPtr payload_1D8;
    u8 pad_1DC[0x208 - 0x1DC];
    s16 angle_x_208;
    s16 angle_y_20A;
    TrailParticleChildTaskRotation vector_20C;
    u8 pad_218[5];
    u8 state_21D;
    u8 pad_21E[0x232 - 0x21E];
    u16 refs_232;
    u8 pad_234[4];
    u16 field_238;
    u8 pad_23A[0x25C - 0x23A];
    GuestPtr parent_task_25C;
    GuestPtr work_260;
    GuestPtr list_264;
} ParticleEffectTaskObject;

typedef struct ParticleEffectTaskRenderParams {
    f32 x_00;
    f32 y_04;
    u16 table_value_08;
    u8 pad_0A[2];
    s32 mode_0C;
    s32 flag_10;
    u8 intensity_14;
    u8 pad_15[3];
    s16 angle_x_18;
    s16 angle_y_1A;
    void *resource_1C;
} ParticleEffectTaskRenderParams;

typedef struct GeometryParticleChildTaskResource {
    GuestPtr data;
    u32 payload;
} GeometryParticleChildTaskResource;

typedef struct Input {
    u8 gap_0[36];
    u32 mode24;
    u32 mode28;
    u32 mode2c;
    u32 mode30;
    u8 gap_34[20];
    u32 limit;
    u8 gap_4C[60];
    f32 scale[3];
    u8 gap_94[24];
    u32 width;
    u32 height;
} Input;

typedef struct Mid {
    u8 gap_0[16];
    GuestPtr input;
} Mid;

typedef struct GeometryParticleChildTaskTask GeometryParticleChildTaskTask;
typedef struct Owner Owner;
typedef struct GeometryParticleChildTaskTask {
    u8 gap_0[8];
    GeometryParticleChildTaskTask *parent;
    u8 gap_10[8];
    u8 flags;
    u8 state;
    u8 gap_1A[1];
    u8 type;
    u8 gap_1C[8];
    Owner *owner;
} GeometryParticleChildTaskTask;

typedef struct Storage {
    GeometryParticleChildTaskTask *source;
    u8 gap_4[4];
    GeometryParticleChildTaskResource *resource;
    s32 count;
    void *table;
    u32 frame;
    u8 gap_18[4];
    s32 index;
    f32 scale[2];
} Storage;

typedef struct Owner {
    u8 gap_0[28];
    f32 alpha;
    u8 gap_20[12];
    u32 context_value;
    u32 blend[2];
    f32 position[3];
    s32 rotation[3];
    f32 scale[3];
    u8 gap_5C[136];
    GuestPtr object;
    u8 gap_E8[24];
    GuestPtr resource;
    u8 gap_104[114];
    u16 mode;
    u8 gap_178[80];
    GuestPtr mid;
    u8 gap_1CC[12];
    GuestPtr payload;
    u8 gap_1DC[48];
    s32 rotation2[3];
    u8 gap_218[26];
    u16 count;
    u8 gap_234[40];
    GuestPtr aux;
    GuestPtr storage;
    GuestPtr children;
} Owner;

typedef struct Render {
    f32 x, y;
    u16 index;
    u8 gapA[2];
    u32 a, b;
    u8 alpha;
    u8 gap15[3];
    u16 width, height;
    GeometryParticleChildTaskResource *resource;
} Render;

typedef struct Smoke2ChildParticleTaskModel {
    u32 pad_00;
    u32 value_04;
    u32 flag_08;
} Smoke2ChildParticleTaskModel;

typedef struct Smoke2ChildParticleTaskModelRef {
    GuestPtr model_00;
    u32 resource_04;
} Smoke2ChildParticleTaskModelRef;

typedef struct Smoke2ChildParticleTaskPayload {
    u8 pad_000[0x1A0];
    s32 active_1A0;
} Smoke2ChildParticleTaskPayload;

typedef struct Metadata { u8 pad_00[0x44]; s32 tracking_44; } Metadata;

typedef struct Smoke2ChildParticleTaskNode { u8 pad_00[0x10]; GuestPtr metadata_10; } Smoke2ChildParticleTaskNode;

typedef struct Smoke2ChildParticleTaskParent {
    u8 pad_000[0x50];
    Vec3f color_050;
    u8 pad_05C[0x1C8 - 0x5C];
    GuestPtr node_1C8;
    u8 pad_1CC[0xC];
    GuestPtr payload_1D8;
    u8 pad_1DC[0x30];
    TrailParticleChildTaskRotation rotation_20C;
    u8 pad_218[0x34];
    Vec3f origin_24C;
    u8 pad_258[0xC];
    GuestPtr field_264;
} Smoke2ChildParticleTaskParent;

typedef struct Smoke2ChildParticleTaskOwner {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 pad_19[0x24 - 0x19];
    Smoke2ChildParticleTaskParent *parent_24;
} Smoke2ChildParticleTaskOwner;

typedef struct Smoke2ChildParticleTaskWork {
    GuestPtr reference_00;
    GuestPtr origin_04;
    GuestPtr rotation_08;
    Vec3f offset_0C;
    u8 pad_18[0x24 - 0x18];
    f32 velocity_24;
    u8 pad_28[4];
    f32 acceleration_2C;
    u8 pad_30[4];
    s32 angle_34;
    s32 angular_velocity_38;
    s32 orbit_angle_3C;
    s32 orbit_velocity_40;
    s32 phase_44;
    s32 fade_in_48;
    s32 lifetime_4C;
    s32 fade_out_50;
    f32 scale_factor_54;
    s32 loop_58;
    GuestPtr cached_5C;
    s32 frame_count_60;
    GuestPtr frames_64;
    s32 frame_68;
    s32 delay_6C;
    s32 frame_index_70;
} Smoke2ChildParticleTaskWork;

typedef struct Smoke2ChildParticleTaskObject {
    u8 pad_000[0x18];
    u32 flags_018;
    f32 scale_01C;
    u8 pad_020[0x18];
    Vec3f position_038;
    Vec3f previous_044;
    Vec3f color_050;
    u8 pad_05C[0x88];
    GuestPtr field_0E4;
    u8 pad_0E8[0x18];
    GuestPtr model_100;
    u8 pad_104[0x6A];
    u16 mode_16E;
    u8 pad_170[6];
    u16 flags_176;
    u8 pad_178[0xC];
    s32 fixed_184;
    u8 pad_188[0x84];
    TrailParticleChildTaskRotation rotation_20C;
    u8 pad_218[0x20];
    u16 index_238;
    u8 pad_23A[0x12];
    Vec3f origin_24C;
    u8 pad_258[4];
    s32 field_25C;
    GuestPtr work_260;
    s32 field_264;
} Smoke2ChildParticleTaskObject;

typedef struct Smoke2ChildParticleTaskTask {
    u8 pad_00[8];
    Smoke2ChildParticleTaskOwner *owner_08;
    u8 pad_10[0x18 - 0x10];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A;
    u8 kind_1B;
    u8 pad_1C[4];
    f32 depth_20;
    Smoke2ChildParticleTaskObject *object_24;
} Smoke2ChildParticleTaskTask;

typedef struct ParticleBurstChildTaskParent {
    u8 pad_000[0x50];
    Vec3f color_050;
    u8 pad_05C[0x1D8 - 0x5C];
    GuestPtr payload_1D8;
} ParticleBurstChildTaskParent;

typedef struct ParticleBurstChildTaskOwner {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 pad_19[0x24 - 0x19];
    ParticleBurstChildTaskParent *parent_24;
} ParticleBurstChildTaskOwner;

typedef struct ParticleBurstChildTaskWork {
    GuestPtr reference_00;
    GuestPtr origin_04;
    GuestPtr rotation_08;
    Vec3f offset_0C;
    u8 pad_18[0x24 - 0x18];
    f32 velocity_24;
    u8 pad_28[4];
    f32 acceleration_2C;
    u8 pad_30[4];
    s32 angle_34;
    s32 angular_velocity_38;
    u8 pad_3C[8];
    s32 phase_44;
    s32 fade_in_48;
    s32 lifetime_4C;
    s32 fade_out_50;
    f32 scale_factor_54;
    s32 loop_58;
    GuestPtr cached_5C;
    s32 frame_count_60;
    GuestPtr frames_64;
    s32 frame_68;
    s32 delay_6C;
    s32 frame_index_70;
} ParticleBurstChildTaskWork;

typedef struct ParticleBurstChildTaskObject {
    u8 pad_000[0x1C];
    f32 scale_01C;
    u8 pad_020[0x38 - 0x20];
    Vec3f position_038;
    Vec3f previous_044;
    Vec3f color_050;
    u8 pad_05C[0x100 - 0x5C];
    GuestPtr model_100;
    u8 pad_104[0x176 - 0x104];
    u16 flags_176;
    u8 pad_178[0x25C - 0x178];
    s32 field_25C;
    GuestPtr work_260;
    s32 field_264;
} ParticleBurstChildTaskObject;

typedef struct ParticleBurstChildTaskTask {
    u8 pad_00[8];
    ParticleBurstChildTaskOwner *owner_08;
    u8 pad_10[0x18 - 0x10];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A;
    u8 kind_1B;
    u8 pad_1C[8];
    ParticleBurstChildTaskObject *object_24;
} ParticleBurstChildTaskTask;

typedef struct FullscreenQuadEffectTaskKeyVertex {
    f32 s;
    f32 t;
    u32 color[3];
} FullscreenQuadEffectTaskKeyVertex;

typedef struct FullscreenQuadEffectTaskConfig {
    u32 count_00;
    u8 pad_04[0x10];
    u32 flags_14;
    u32 draw_flags_18;
    u8 pad_1c[0x08];
    u32 use_texture_24;
    u32 default_uv_28;
    u32 uv_mode_2c;
    u32 brightness_mode_30;
    u32 loop_34;
    u32 alpha_38;
    u32 use_color_3c;
    u32 fade_in_40;
    u32 duration_44;
    u32 fade_out_48;
    s32 scroll_u_4c;
    s32 scroll_v_50;
    u32 depth_54;
    FullscreenQuadEffectTaskKeyVertex start[4];
    u32 delay_a8;
    u32 blend_frames_ac;
    s32 scroll_u_end_b0;
    s32 scroll_v_end_b4;
    FullscreenQuadEffectTaskKeyVertex end[4];
} FullscreenQuadEffectTaskConfig;

typedef struct FullscreenQuadEffectTaskModelInner {
    u8 pad_00[0x08];
    u32 field_08;
} FullscreenQuadEffectTaskModelInner;

typedef struct FullscreenQuadEffectTaskVertex {
    f32 s;
    f32 t;
    u8 color[4];
} FullscreenQuadEffectTaskVertex;

typedef struct FullscreenQuadEffectTaskData {
    u8 pad_00[0x08];
    u16 frame_08;
    u8 alpha_0a;
    u8 pad_0b;
    FullscreenQuadEffectTaskVertex vertices[4];
    s16 scroll_u_3c;
    s16 scroll_v_3e;
    ParticleEffectTaskResource *texture_40;
} FullscreenQuadEffectTaskData;

typedef struct FullscreenQuadEffectTaskContext {
    u8 pad_00[0x24];
    u32 value_24;
    u8 pad_28[0x04];
} FullscreenQuadEffectTaskContext;

typedef struct FullscreenQuadEffectTaskOwner {
    u8 pad_000[0x1C];
    f32 fade_1c;
    u8 pad_020[0x0C];
    u32 value_2c;
    u8 pad_030[0xD0];
    GuestPtr texture_100;
    u8 pad_104[0x6C];
    s16 field_170;
    s16 field_172;
    u8 pad_174[0x02];
    u16 draw_176;
    u8 pad_178[0x50];
    GuestPtr holder_1c8;
    u8 pad_1cc[0x0C];
    GuestPtr relation_1d8;
    u8 pad_1dc[0x1E];
    s8 restart_1fa;
    u8 done_1fb;
    s16 frame_1fc;
    u8 pad_1fe[0x02];
    s16 delay_200;
    s16 blend_202;
    s16 field_204;
    s16 field_206;
    s16 scroll_u_208;
    s16 scroll_v_20a;
    u8 pad_20c[0x0C];
    s32 anim_frame_218;
    u8 pad_21c[0x12];
    s16 field_22e;
    u8 pad_230[0x02];
    s16 field_232;
    u16 anim_delay_234;
    u8 pad_236[0x26];
    GuestPtr data_25c;
    u32 field_260;
    u32 field_264;
    u8 pad_268[0x04];
    u8 field_26c;
} FullscreenQuadEffectTaskOwner;

typedef struct FullscreenQuadEffectTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a;
    u8 kind_1b;
    u8 pad_1c[0x04];
    f32 depth_20;
    FullscreenQuadEffectTaskOwner *owner_24;
} FullscreenQuadEffectTaskTask;

typedef struct TrailBurstEmitterTaskInput {
    u32 frame_00;
    u8 pad_04[0x20];
    u8 transform_24[0x20];
    s32 mode_44;
    u8 pad_48[0x1C];
    s32 burst_64;
    u8 pad_68[0xC];
    s32 limit_74;
    u8 pad_78[4];
    s32 lead_7C;
    u32 tail_80;
    u8 pad_84[0x3C];
    s32 period_C0;
    u32 bursts_C4;
} TrailBurstEmitterTaskInput;

typedef struct TrailBurstEmitterTaskMid {
    u8 pad_00[0x10];
    GuestPtr input_10;
} TrailBurstEmitterTaskMid;

typedef struct TrailBurstEmitterTaskModel {
    u8 pad_00[8];
    u32 data_08;
} TrailBurstEmitterTaskModel;

typedef struct TrailBurstEmitterTaskResource {
    GuestPtr model_00;
    u32 count_04;
} TrailBurstEmitterTaskResource;

typedef struct TrailBurstEmitterTaskRecordTask {
    u8 pad_000[0x178];
    s32 mode_178;
    u8 pad_17C[0x24];
    u32 field_1A0;
    u8 pad_1A4[0xBC];
    GuestPtr callback_260;
    u8 pad_264[0xB8];
    GuestPtr callback_31C;
} TrailBurstEmitterTaskRecordTask;

typedef struct TrailBurstEmitterTaskOwner {
    u8 pad_000[0x100];
    GuestPtr resource_100;
    u8 pad_104[0x68];
    u16 field_16C;
    u8 pad_16E[2];
    u16 field_170;
    u16 field_172;
    u8 pad_174[4];
    u16 value_178;
    u8 pad_17A[0x4E];
    GuestPtr mid_1C8;
    u8 pad_1CC[0xC];
    GuestPtr record_task_1D8;
    u8 pad_1DC[0x1E];
    s8 pending_1FA;
    s8 active_1FB;
    s16 bursts_1FC;
    u8 pad_1FE[6];
    s16 lead_204;
    s16 burst_206;
    u8 pad_208[0x26];
    u16 wait_22E;
    u16 period_230;
    u16 count_232;
    u16 limit_234;
    u16 slots_236;
    u16 slot_238;
    u8 pad_23A[0x22];
    GuestPtr parent_25C;
    GuestPtr record_260;
    GuestPtr field_264;
    u8 pad_268[4];
    u8 field_26C;
} TrailBurstEmitterTaskOwner;

typedef struct TrailBurstEmitterTaskObject {
    u8 pad_00[0x0C];
    void *field_0C;
    u8 flags_18;
    u8 state_19;
    u8 pad_1A;
    u8 kind_1B;
    u8 pad_1C[8];
    TrailBurstEmitterTaskOwner *owner_24;
} TrailBurstEmitterTaskObject;

typedef struct TrailBurstEmitterTaskTiming {
    u8 pad_00[4];
    s32 phase_04;
    u8 pad_08[8];
} TrailBurstEmitterTaskTiming;

typedef struct SparkTrailChildAcquireInput {
    u8 pad_00[0x48];
    s32 count_48;
    u8 pad_4C[0x0C];
    s32 value_58;
} SparkTrailChildAcquireInput;

typedef struct SparkTrailChildAcquireMid {
    u8 pad_00[0x10];
    unsigned int input_10 /* guest address: SparkTrailChildAcquireInput * */;
} SparkTrailChildAcquireMid;

typedef struct SparkTrailChildAcquireOwner {
    u8 pad_000[0x178];
    u16 value_178;
    u8 pad_17A[0x1C8 - 0x17A];
    unsigned int mid_1C8 /* guest address: SparkTrailChildAcquireMid * */;
    u8 pad_1CC[0x204 - 0x1CC];
    s16 value_204;
    u16 value_206;
    u8 pad_208[0x234 - 0x208];
    u16 value_234;
    u16 value_236;
    u16 value_238;
    u8 pad_23A[0x260 - 0x23A];
    unsigned int storage_260 /* guest address: void * */;
    unsigned int children_264 /* guest address: void * */;
} SparkTrailChildAcquireOwner;

typedef struct SparkTrailChildAcquireObject {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    SparkTrailChildAcquireOwner *owner_24;
} SparkTrailChildAcquireObject;

typedef struct SparkTrailEmitterTaskOwner SparkTrailEmitterTaskOwner;
typedef struct SparkTrailEmitterTaskTask {
    u8 pad_00[0x0c];
    void *nodes_0c;
    u8 pad_10[0x0];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a;
    u8 timer_1b;
    u8 pad_1c[0x24 - 0x1c];
    SparkTrailEmitterTaskOwner *owner_24;
} SparkTrailEmitterTaskTask;

typedef struct SparkTrailEmitterTaskSettings {
    u32 frame_00;
    u8 pad_04[0x44 - 0x04];
    s32 value_44;
    u8 pad_48[0x0c];
    u32 value_54;
    u32 value_58;
    u32 value_5c;
    u8 pad_60[0x14];
    s32 value_74;
    u32 value_78;
} SparkTrailEmitterTaskSettings;

typedef struct SparkTrailEmitterTaskContext {
    u8 pad_00[0x10];
    unsigned int settings_10 /* guest address: SparkTrailEmitterTaskSettings * */;
} SparkTrailEmitterTaskContext;

typedef struct SparkTrailEmitterTaskSub {
    u8 pad_000[0x178];
    s32 state_178;
    u8 pad_17c[0x24];
    s32 field_1a0;
    u8 pad_1a4[0xBC];
    unsigned int callback_260 /* guest address: void (*)(void) */;
    u8 pad_264[0xB8];
    unsigned int callback_31c /* guest address: void (*)(void) */;
} SparkTrailEmitterTaskSub;

typedef struct SparkTrailEmitterTaskOwner {
    u8 pad_000[0x16c];
    u16 field_16c;
    u8 pad_16e[0x170 - 0x16e];
    u16 field_170;
    u16 field_172;
    u8 pad_174[0x1c8 - 0x174];
    unsigned int context_1c8 /* guest address: SparkTrailEmitterTaskContext * */;
    u8 pad_1cc[0x0c];
    unsigned int sub_1d8 /* guest address: SparkTrailEmitterTaskSub * */;
    u8 pad_1dc[0x1fa - 0x1dc];
    s8 pending_1fa;
    s8 active_1fb;
    s16 delay_1fc;
    u8 pad_1fe[0x22e - 0x1fe];
    u16 timer_22e;
    u16 field_230;
    u16 field_232;
    u16 field_234;
    u16 count_236;
    u8 pad_238[0x24];
    unsigned int field_25c /* guest address: void * */;
    unsigned int field_260 /* guest address: void * */;
    unsigned int field_264 /* guest address: void * */;
    u8 pad_268[4];
    u8 field_26c;
} SparkTrailEmitterTaskOwner;

typedef struct SparkTrailEmitterTaskMenu {
    s32 previous_00;
    s32 value_04;
} SparkTrailEmitterTaskMenu;

typedef struct {
    u8 pad[0x1fb];
    u8 field_1fb;
} ChildFlagRecord;

typedef struct {
    u8 pad_0[0x19];
    u8 field_19;
    u8 pad_1a[0xa];
    ChildFlagRecord *field_24;
} ParentFlagRecord;

typedef struct EffectOwnerResetSpawnDescriptor {
    u8 pad_00[0x2C];
    float value_2c;
    float value_30;
    float value_34;
    u32 value_38;
    u32 value_3c;
    u32 value_40;
    u32 mode_44;
} EffectOwnerResetSpawnDescriptor;

typedef struct EffectOwnerResetSpawnMid {
    u8 pad_00[0x10];
    unsigned int desc_10 /* guest address: EffectOwnerResetSpawnDescriptor * */;
} EffectOwnerResetSpawnMid;

typedef struct EffectOwnerResetSpawnSelf {
    u8 pad_000[0xB4];
    float value_b4;
    float value_b8;
    float value_bc;
    u32 value_c0;
    u32 value_c4;
    u32 value_c8;
    u8 pad_0cc[0x18];
    unsigned int field_e4 /* guest address: void * */;
    u8 pad_0e8[0x84];
    u16 field_16c;
    u8 pad_16e[0x5A];
    unsigned int mid_1c8 /* guest address: EffectOwnerResetSpawnMid * */;
    u8 pad_1cc[0x2E];
    u8 field_1fa;
    u8 field_1fb;
    u16 field_1fc;
    u8 pad_1fe[0x1E];
    u8 field_21c;
    u8 pad_21d[0x15];
    u16 field_232;
    u8 pad_234[0x2];
    u16 field_236;
    u8 pad_238[0x24];
    unsigned int field_25c /* guest address: void * */;
    u8 pad_260[0x4];
    unsigned int field_264 /* guest address: void * */;
} EffectOwnerResetSpawnSelf;

typedef struct ModelParticleEmitterTaskInput {
    u32 frame_00;
    u8 pad_04[0x0C];
    s32 flags_10;
    u8 pad_14[4];
    u32 flags_18;
    u8 pad_1C[8];
    u8 transform_24[0x20];
    s32 mode_44;
    u8 pad_48[0x14];
    u32 value_5C;
    u8 pad_60[0x70];
    f32 sound_D0;
} ModelParticleEmitterTaskInput;

typedef struct ModelParticleEmitterTaskObject ModelParticleEmitterTaskObject;
typedef struct ModelParticleEmitterTaskRecord {
    ModelParticleEmitterTaskObject *self_00;
    u32 value_04;
    void *resource_08;
    u32 entry_0C;
    void *entry_10;
    s32 field_14;
    s32 index_18;
    s32 field_1C;
    f32 x_20;
    f32 y_24;
} ModelParticleEmitterTaskRecord;

typedef struct ModelParticleEmitterTaskRecordTask {
    u8 pad_000[0x178];
    s32 mode_178;
    u8 pad_17C[0x24];
    u32 field_1A0;
} ModelParticleEmitterTaskRecordTask;

typedef struct ModelParticleEmitterTaskOwner {
    u8 pad_000[0x50];
    f32 x_50;
    f32 y_54;
    u8 pad_058[0x16C - 0x58];
    u16 field_16C;
    u8 pad_16E[2];
    u16 field_170;
    u16 field_172;
    u8 pad_174[2];
    u16 field_176;
    u16 value_178;
    u8 pad_17A[0x1C8 - 0x17A];
    GuestPtr mid_1C8;
    u8 pad_1CC[0x0C];
    GuestPtr record_task_1D8;
    u8 pad_1DC[0x1E];
    s8 pending_1FA;
    s8 active_1FB;
    s16 delay_1FC;
    u8 pad_1FE[0x1E];
    u8 field_21C;
    u8 pad_21D[0x15];
    u16 count_232;
    u8 pad_234[2];
    u16 slots_236;
    u16 slot_238;
    u8 pad_23A[0x22];
    GuestPtr resource_25C;
    GuestPtr record_260;
    GuestPtr field_264;
    u8 pad_268[4];
    u8 field_26C;
} ModelParticleEmitterTaskOwner;

typedef struct ModelParticleEmitterTaskObject {
    u8 pad_00[0x0C];
    void *field_0C;
    u8 flags_18;
    u8 state_19;
    u8 pad_1A;
    u8 kind_1B;
    u8 pad_1C[4];
    f32 priority_20;
    ModelParticleEmitterTaskOwner *owner_24;
} ModelParticleEmitterTaskObject;

typedef struct Inner {
    unsigned char pad0[0x19];
    u8 state;
} Inner;

typedef struct Container Container;
typedef struct EmitterInnerStartOwner {
    unsigned char pad0[0x19];
    u8 state;
    unsigned char pad1[0xA];
    struct Container *container;
} EmitterInnerStartOwner;

typedef struct Container {
    unsigned char pad0[0x25C];
    unsigned int inner /* guest address: Inner * */;
} Container;

typedef struct GeometryParticleEmitterTaskInput {
    u32 frame_00;
    u8 pad_04[0x34];
    u32 value_38;
} GeometryParticleEmitterTaskInput;

typedef struct GeometryParticleEmitterTaskObject GeometryParticleEmitterTaskObject;
typedef struct GeometryParticleEmitterTaskRecord {
    GeometryParticleEmitterTaskObject *self_00;
    u32 value_04;
    void *resource_08;
    u32 entry_0C;
    void *entry_10;
    s32 field_14;
    s32 index_18;
    s32 field_1C;
    f32 x_20;
    f32 y_24;
} GeometryParticleEmitterTaskRecord;

typedef struct GeometryParticleEmitterTaskRecordTask {
    u8 pad_000[0x1A0];
    u32 field_1A0;
} GeometryParticleEmitterTaskRecordTask;

typedef struct GeometryParticleEmitterTaskOwner {
    u8 pad_000[0x50];
    f32 x_50;
    f32 y_54;
    u8 pad_058[0x170 - 0x58];
    u16 field_170;
    u16 field_172;
    u8 pad_174[4];
    u16 value_178;
    u8 pad_17A[0x1C8 - 0x17A];
    GuestPtr mid_1C8;
    u8 pad_1CC[0x0C];
    GuestPtr record_task_1D8;
    u8 pad_1DC[0x1E];
    s8 pending_1FA;
    s8 active_1FB;
    s16 delay_1FC;
    u8 pad_1FE[0x1E];
    u8 field_21C;
    u8 pad_21D[0x15];
    u16 count_232;
    u8 pad_234[0x28];
    GuestPtr child_25C;
    GuestPtr record_260;
    GuestPtr field_264;
    u8 pad_268[4];
    u8 field_26C;
} GeometryParticleEmitterTaskOwner;

typedef struct GeometryParticleEmitterTaskObject {
    u8 pad_00[0x0C];
    void *field_0C;
    u8 flags_18;
    u8 state_19;
    u8 pad_1A;
    u8 kind_1B;
    u8 pad_1C[8];
    GeometryParticleEmitterTaskOwner *owner_24;
} GeometryParticleEmitterTaskObject;

typedef struct SmokeEmitterSetupInput {
    u8 pad_00[0x2C];
    f32 x_2C;
    f32 y_30;
    f32 z_34;
    u32 value_38;
    u32 value_3C;
    u32 value_40;
    u32 mode_44;
    f32 scale_48;
    u32 count_4C;
    s32 spread_mode_50;
    f32 value_54;
    f32 x_58;
    f32 y_5C;
    f32 z_60;
    f32 w_64;
    f32 pitch_68;
    f32 yaw_6C;
    u32 value_70;
    u32 value_74;
    u32 value_78;
    u32 value_7C;
    u32 value_80;
    u32 value_84;
    f32 value_88;
    u32 value_8C;
    u32 delay_90;
} SmokeEmitterSetupInput;

typedef struct SmokeEmitterSetupEntry {
    u8 pad_00[0x10];
    s32 value_10;
    u8 pad_14[4];
} SmokeEmitterSetupEntry;

typedef struct SmokeEmitterSetupOwner {
    u8 pad_000[0xB4];
    f32 x_B4;
    f32 y_B8;
    f32 z_BC;
    u32 value_C0;
    u32 value_C4;
    u32 value_C8;
    u8 pad_0CC[0x34];
    GuestPtr texture_100;
    u8 pad_104[0x68];
    u16 field_16C;
    u8 pad_16E[0x5A];
    GuestPtr mid_1C8;
    u8 pad_1CC[0x2E];
    s8 pending_1FA;
    s8 active_1FB;
    s16 delay_1FC;
    u8 pad_1FE[0x0E];
    u32 value_20C;
    u8 pad_210[0x1C];
    u16 count_22C;
    u16 value_22E;
    u16 value_230;
    u16 counter_232;
    u8 pad_234[2];
    u16 count_236;
    u8 pad_238[0x14];
    Vec3f position_24C;
    f32 value_258;
    GuestPtr entries_25C;
    u8 pad_260[4];
    GuestPtr field_264;
} SmokeEmitterSetupOwner;

typedef struct SmokeEmitterSetupRecord {
    GuestPtr counter_00;
    GuestPtr position_04;
    GuestPtr values_08;
    u8 pad_0C[0x18];
    f32 x_24;
    f32 y_28;
    f32 z_2C;
    f32 w_30;
    u8 pad_34[8];
    s32 pitch_3C;
    s32 yaw_40;
    u32 value_44;
    u32 value_48;
    s32 value_4C;
    u32 value_50;
    f32 value_54;
    u32 value_58;
    GuestPtr resource_5C;
    u32 entry_60;
    GuestPtr entry_64;
    s32 field_68;
    s32 index_6C;
    s32 field_70;
    f32 value_74;
    f32 value_78;
} SmokeEmitterSetupRecord;

typedef struct Settings {
    u32 frame_00;
    u8 pad_004[0x24 - 0x04];
    u8 descriptor_024[0x20];
    s32 mode_044;
    f32 scale_048;
    u32 slot_count_04C;
    u32 optional_mode_050;
    f32 random_scale_054;
    u8 holder_values_058[0x38];
    u32 delay_090;
} Settings;

typedef struct SmokeEmitterTaskContainer {
    u8 pad_00[0x10];
    GuestPtr settings_10;
} SmokeEmitterTaskContainer;

typedef struct RecordTask {
    u8 pad_000[0x178];
    s32 state_178;
    u8 pad_17C[0x1A0 - 0x17C];
    s32 ready_1A0;
} RecordTask;

typedef struct SpawnSlot {
    Vec3f offset_00;
    u32 value_0C;
    s32 countdown_10;
    u32 value_14;
} SpawnSlot;

typedef struct Holder7C {
    u32 value_00;
    GuestPtr origin_04;
    GuestPtr direction_08;
    u8 pad_0C[0x24 - 0x0C];
    f32 base_24;
    f32 range_28;
    f32 base_2C;
    f32 range_30;
    u8 pad_34[0x68 - 0x34];
    u32 value_68;
    u32 value_6C;
    u8 pad_70[0x7C - 0x70];
} Holder7C;

typedef struct SmokeEmitterTaskOwner SmokeEmitterTaskOwner;
typedef struct SmokeEmitterTaskTask {
    u8 pad_00[0x0C];
    void *link_0C;
    u8 flags_18;
    u8 state_19;
    u8 pad_1A;
    u8 priority_1B;
    u8 pad_1C[4];
    f32 value_20;
    SmokeEmitterTaskOwner *owner_24;
} SmokeEmitterTaskTask;

typedef struct ResourceInner {
    u8 pad_00[8];
    u32 field_08;
} ResourceInner;

typedef struct SmokeEmitterTaskOwner {
    u8 pad_000[0x38];
    Vec3f child_position_038;
    u32 child_values_044[3];
    u8 pad_050[0x100 - 0x50];
    GuestPtr resource_100;
    u8 pad_104[0x16C - 0x104];
    s16 field_16C;
    u8 pad_16E[2];
    s16 field_170;
    s16 field_172;
    u8 pad_174[4];
    u16 child_kind_178;
    u8 pad_17A[0x1C8 - 0x17A];
    GuestPtr container_1C8;
    u8 pad_1CC[0x1D8 - 0x1CC];
    GuestPtr record_task_1D8;
    u8 pad_1DC[0x1FA - 0x1DC];
    s8 pending_1FA;
    s8 active_1FB;
    s16 delay_1FC;
    u8 pad_1FE[0x20C - 0x1FE];
    Vec3f direction_20C;
    u8 pad_218[4];
    u8 mode_21C;
    u8 pad_21D[0x22C - 0x21D];
    u16 slot_count_22C;
    u16 child_delay_22E;
    u16 random_range_230;
    u16 live_child_count_232;
    u16 pad_234;
    u16 resource_count_236;
    u16 resource_index_238;
    u8 pad_23A[0x24C - 0x23A];
    Vec3f position_24C;
    f32 random_scale_258;
    /* emitter: the spawn slot array; spawned child: the emitter task that created it */
    GuestPtr link_25C;
    GuestPtr holder_260;
    GuestPtr resource_list_264;
    u8 pad_268[4];
    u8 marker_26C;
} SmokeEmitterTaskOwner;

typedef struct ParticleBurstCallback13Leaf {
    unsigned char pad0[0x6C];
    unsigned int value_6c;
} ParticleBurstCallback13Leaf;

typedef struct ParticleBurstCallback13Mid {
    unsigned char pad0[0x10];
    unsigned int leaf_10 /* guest address: ParticleBurstCallback13Leaf * */;
} ParticleBurstCallback13Mid;

typedef struct ParticleBurstCallback13Owner {
    unsigned char pad0[0x1C8];
    unsigned int mid_1c8 /* guest address: ParticleBurstCallback13Mid * */;
    unsigned char pad1[0x30];
    unsigned short value_1fc;
} ParticleBurstCallback13Owner;

typedef struct ParticleBurstCallback13Obj {
    unsigned char pad0[0x19];
    unsigned char flag_19;
    unsigned char pad1[0x0A];
    ParticleBurstCallback13Owner *owner_24;
} ParticleBurstCallback13Obj;

typedef struct Angles { int x, y, z; } Angles;

typedef struct Parameters { u8 pad[0x18]; u32 flags; } Parameters;

typedef struct Controller { u8 pad[0x10]; GuestPtr parameters; } Controller;

typedef struct Attachment { u32 first; GuestPtr task; } Attachment;

typedef struct Effect { u32 first; GuestPtr origin; GuestPtr angles; u8 tail[0x70]; } Effect;

typedef struct ParticleBurstSpawnChildrenEntry { Vec3f offset; u32 word0C; int countdown; u32 word14; } ParticleBurstSpawnChildrenEntry;

typedef struct ParticleBurstSpawnChildrenOwner {
    u8 pad00[0x38]; Vec3f position; Angles rotation;
    u8 pad50[0x64]; Vec3f offset; Angles offset_rotation;
    u8 padCC[0xAA]; s16 variant; u16 id;
    u8 pad17A[0x4E]; GuestPtr controller;
    u8 pad1CC[0xC]; GuestPtr attachment;
    u8 pad1DC[0x30]; Angles result_angles;
    u8 pad218[0x14]; u16 count, cooldown;
    u8 pad230[0x1C]; Vec3f result_position; float radius;
    GuestPtr resource; GuestPtr effect;
} ParticleBurstSpawnChildrenOwner;

typedef struct ParticleBurstSpawnChildrenTask { u8 pad00[0x19]; u8 state; u8 pad1A[10]; ParticleBurstSpawnChildrenOwner *data; } ParticleBurstSpawnChildrenTask;

typedef struct ParticleBurstStateCopyJitteredState {
    u32 field_00;
    u32 field_04;
    u32 field_08;
    unsigned char pad_0c[0x24 - 0x0c];
    f32 field_24;
    f32 field_28;
    f32 field_2c;
    f32 field_30;
    u32 field_34;
    u32 field_38;
    unsigned char pad_3c[0x44 - 0x3c];
    u32 field_44;
    u32 field_48;
    u32 field_4c;
    u32 field_50;
    f32 field_54;
    u32 field_58;
    u32 field_5c;
    u32 field_60;
    u32 field_64;
    u32 field_68;
    u32 field_6c;
    u32 field_70;
    f32 field_74;
    f32 field_78;
} ParticleBurstStateCopyJitteredState;

typedef struct ParticleBurstEmitterSetupInput {
    u8 pad_00[0x24];
    f32 scale_24;
    u32 count_28;
    s32 mode_2C;
    f32 value_30;
    f32 x_34;
    f32 y_38;
    f32 z_3C;
    f32 w_40;
    u32 value_44;
    u32 value_48;
    u32 value_4C;
    u32 value_50;
    u32 value_54;
    u32 value_58;
    u32 value_5C;
    u32 value_60;
    f32 value_64;
    u32 value_68;
    u32 value_6C;
} ParticleBurstEmitterSetupInput;

typedef struct ParticleBurstEmitterSetupOwner {
    u8 pad_000[0x38];
    f32 x_38;
    f32 y_3C;
    f32 z_40;
    u32 value_44;
    u32 value_48;
    u32 value_4C;
    u8 pad_050[0x1C8 - 0x50];
    GuestPtr mid_1C8;
    u8 pad_1CC[0x1FA - 0x1CC];
    s8 pending_1FA;
    s8 active_1FB;
    s16 delay_1FC;
    u8 pad_1FE[0x20C - 0x1FE];
    u32 value_20C;
    u32 value_210;
    u32 value_214;
    u8 pad_218[0x22C - 0x218];
    u16 count_22C;
    u16 value_22E;
    u16 value_230;
    u16 counter_232;
    u8 pad_234[0x24C - 0x234];
    Vec3f position_24C;
    f32 value_258;
    GuestPtr entries_25C;
} ParticleBurstEmitterSetupOwner;

typedef struct ParticleBurstEmitterSetupRecord {
    GuestPtr counter_00;
    GuestPtr position_04;
    GuestPtr values_08;
    u8 pad_0C[0x18];
    f32 x_24;
    f32 y_28;
    f32 z_2C;
    f32 w_30;
    u32 value_34;
    u32 value_38;
    u8 pad_3C[8];
    u32 value_44;
    u32 value_48;
    u32 value_4C;
    u32 value_50;
    f32 value_54;
    u32 value_58;
    GuestPtr resource_5C;
    u32 entry_60;
    GuestPtr entry_64;
    s32 field_68;
    s32 index_6C;
    s32 field_70;
    f32 value_74;
    f32 value_78;
} ParticleBurstEmitterSetupRecord;

typedef struct ParticleBurstEmitterTaskInput {
    u32 frame_00;
    u8 pad_04[0x14];
    u32 flags_18;
    u8 pad_1C[0x50];
    u32 delay_6C;
} ParticleBurstEmitterTaskInput;

typedef struct ParticleBurstEmitterTaskEntry {
    Vec3f offset_00;
    u8 pad_0C[4];
    s32 timer_10;
    u8 pad_14[4];
} ParticleBurstEmitterTaskEntry;

typedef struct ParticleBurstEmitterTaskRecord {
    u8 pad_00[4];
    GuestPtr origin_04;
    GuestPtr target_08;
} ParticleBurstEmitterTaskRecord;

typedef struct ParticleBurstEmitterTaskOwner {
    u8 pad_000[0x38];
    Vec3f position_38;
    u32 rotation_44;
    u32 rotation_48;
    u32 rotation_4C;
    u8 pad_050[0x120];
    u16 field_170;
    u16 field_172;
    u8 pad_174[2];
    u16 field_176;
    u16 value_178;
    u8 pad_17A[0x4E];
    GuestPtr mid_1C8;
    u8 pad_1CC[0x0C];
    GuestPtr record_task_1D8;
    u8 pad_1DC[0x1E];
    s8 pending_1FA;
    s8 active_1FB;
    s16 delay_1FC;
    u8 pad_1FE[0x0E];
    Vec3f target_20C;
    u8 pad_218[0x14];
    u16 count_22C;
    u16 timer_22E;
    u16 spread_230;
    u16 count_232;
    u8 pad_234[0x18];
    Vec3f origin_24C;
    f32 radius_258;
    GuestPtr entries_25C;
    GuestPtr record_260;
    GuestPtr field_264;
    u8 pad_268[4];
    u8 field_26C;
} ParticleBurstEmitterTaskOwner;

typedef struct ParticleBurstEmitterTaskObject {
    u8 pad_00[0x0C];
    void *field_0C;
    u8 flags_18;
    u8 state_19;
    u8 pad_1A;
    u8 kind_1B;
    u8 pad_1C[8];
    ParticleBurstEmitterTaskOwner *owner_24;
} ParticleBurstEmitterTaskObject;

typedef struct EffectAttachUpdateRecord {
    char pad_00[0x24];
    char field_24[0x20];
    s32 field_44;
} EffectAttachUpdateRecord;

typedef struct EffectAttachUpdateContainer {
    char pad_00[0x10];
    unsigned int record_10 /* guest address: EffectAttachUpdateRecord * */;
} EffectAttachUpdateContainer;

typedef struct EffectAttachUpdateChild {
    char pad_000[0x178];
    s32 state_178;
} EffectAttachUpdateChild;

typedef struct EffectAttachApplyIfFixedContainer {
    char pad_00[0x10];
    unsigned int record /* guest address: EffectAttachUpdateRecord * */;
} EffectAttachApplyIfFixedContainer;

typedef struct SoundFadeEffectTaskInput {
    u32 count_00;
} SoundFadeEffectTaskInput;

typedef struct SoundFadeEffectTaskRouteInput {
    s32 count_00;
    u8 pad_04[0x20];
    f32 rate_24;
    u32 duration_28;
} SoundFadeEffectTaskRouteInput;

typedef struct SoundFadeEffectTaskEntry {
    u8 pad_00[4];
    u32 length_04;
} SoundFadeEffectTaskEntry;

typedef struct SoundFadeEffectTaskList {
    s32 count_00;
    GuestPtr first_04;
    GuestPtr second_08;
} SoundFadeEffectTaskList;

typedef struct SoundFadeEffectTaskMid {
    u8 pad_00[0x10];
    GuestPtr input_10;
    u8 pad_14[8];
    GuestPtr list_1C;
} SoundFadeEffectTaskMid;

typedef struct SoundFadeEffectTaskRoute {
    u8 pad_000[0x1C8];
    GuestPtr mid_1C8;
} SoundFadeEffectTaskRoute;

typedef struct SoundFadeEffectTaskOwner {
    u8 pad_000[0x170];
    u16 phase_170;
    u8 pad_172[8];
    u16 identifier_17A;
    u8 pad_17C[0x4C];
    GuestPtr mid_1C8;
    u8 pad_1CC[0x2F];
    s8 active_1FB;
    u8 pad_1FC[0x50];
    f32 timer_24C;
    u8 pad_250[0x1C];
    u8 field_26C;
} SoundFadeEffectTaskOwner;

typedef struct SoundFadeEffectTaskObject {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    SoundFadeEffectTaskOwner *owner_24;
} SoundFadeEffectTaskObject;

_Static_assert(__builtin_offsetof(Object, handle_0E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(Object, resource_0E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(Object, table_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(Object, flags_176) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(Object, done_198) == 0x198, "actor +0x198 keeps its retail offset");
_Static_assert(__builtin_offsetof(Object, context_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(Object, payload_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(Object, vector_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(Object, active_222) == 0x222, "actor +0x222 keeps its retail offset");
_Static_assert(__builtin_offsetof(Object, params_25C) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(sizeof(Object) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RenderParams, projected_1C) == 0x20, "effect_sprite_draw_facing reads the texture list as a host pointer at +0x20");
_Static_assert(__builtin_offsetof(TrailParticleChildTaskConfig, color_2c8) == 0x2C8, "parameter words keep their retail offsets");
_Static_assert(__builtin_offsetof(TrailParticleChildTaskObject, handle_e4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(TrailParticleChildTaskObject, value_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(TrailParticleChildTaskObject, draw_176) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(TrailParticleChildTaskObject, holder_1c8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(TrailParticleChildTaskObject, relation_1d8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(TrailParticleChildTaskObject, floor_1ec) == 0x1EC, "actor +0x1EC keeps its retail offset");
_Static_assert(__builtin_offsetof(TrailParticleChildTaskObject, rotation_20c) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(TrailParticleChildTaskObject, children_232) == 0x232, "actor +0x232 keeps its retail offset");
_Static_assert(__builtin_offsetof(TrailParticleChildTaskObject, position_24c) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(TrailParticleChildTaskObject, context_25c) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(__builtin_offsetof(TrailParticleChildTaskObject, draw_268) == 0x268, "actor per-kind slot is retail +0x268");
_Static_assert(sizeof(TrailParticleChildTaskObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(TrailParticleChildTaskParticle) == 0x34, "particles are retail 0x34 bytes");
_Static_assert(__builtin_offsetof(TrailParticleChildTaskRelation, mode_1a0) == 0x1A0, "script state +0x1A0 keeps its retail offset");
_Static_assert(__builtin_offsetof(TrailParticleChildTaskTask, flags_18) == 0x18, "the task flags stay at retail +0x18 (task.h)");
_Static_assert(__builtin_offsetof(TrailParticleChildTaskTask, state_19) == 0x19, "the task state stays at retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(TrailParticleChildTaskTask, kind_1b) == 0x1B, "the task byte stays at retail +0x1B (task.h)");
_Static_assert(__builtin_offsetof(TrailParticleChildTaskTask, depth_20) == 0x20, "the task priority stays at retail +0x20 (task.h)");
_Static_assert(__builtin_offsetof(TrailParticleChildTaskTask, object_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(SparkTrailChildTaskObject, value_2C) == 0x02C, "actor +0x2C keeps its retail offset");
_Static_assert(__builtin_offsetof(SparkTrailChildTaskObject, holder_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(SparkTrailChildTaskObject, relation_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(SparkTrailChildTaskObject, floor_1EC) == 0x1EC, "actor +0x1EC keeps its retail offset");
_Static_assert(__builtin_offsetof(SparkTrailChildTaskObject, rotation_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(SparkTrailChildTaskObject, children_232) == 0x232, "actor +0x232 keeps its retail offset");
_Static_assert(__builtin_offsetof(SparkTrailChildTaskObject, position_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(SparkTrailChildTaskObject, resource_25C) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(__builtin_offsetof(SparkTrailChildTaskObject, particles_264) == 0x264, "actor per-kind slot is retail +0x264");
_Static_assert(sizeof(SparkTrailChildTaskObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Relation, mode_1A0) == 0x1A0, "script state +0x1A0 keeps its retail offset");
_Static_assert(sizeof(Trail) <= 0x80, "spark_trail_child_acquire allocates 0x80 bytes per trail");
_Static_assert(__builtin_offsetof(Task, flags_18) == 0x18, "the task flags stay at retail +0x18 (task.h)");
_Static_assert(__builtin_offsetof(Task, state_19) == 0x19, "the task state stays at retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(Task, kind_1B) == 0x1B, "the task byte stays at retail +0x1B (task.h)");
_Static_assert(__builtin_offsetof(Task, depth_20) == 0x20, "the task priority stays at retail +0x20 (task.h)");
_Static_assert(__builtin_offsetof(Task, object_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ModelEffectPlaceParticleTask, owner_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ModelEffectPlaceParticleObject, handle_0E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(ModelEffectPlaceParticleObject, animation_0E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ModelEffectPlaceParticleObject, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(ModelEffectPlaceParticleObject, frame_18C) == 0x18C, "actor +0x18C keeps its retail offset");
_Static_assert(__builtin_offsetof(ModelEffectPlaceParticleObject, context_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ModelEffectPlaceParticleObject, position_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(sizeof(ModelEffectPlaceParticleObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(GeometryEffectPlaceParticleObject, handle) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(GeometryEffectPlaceParticleObject, resource) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(GeometryEffectPlaceParticleObject, holder) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(GeometryEffectPlaceParticleObject, orientation) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(GeometryEffectPlaceParticleObject, origin) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(sizeof(GeometryEffectPlaceParticleObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(GeometryEffectPlaceParticleTask, owner) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ParticleEffectTaskTask, flags_18) == 0x18, "the task flags stay at retail +0x18 (task.h)");
_Static_assert(__builtin_offsetof(ParticleEffectTaskTask, state_19) == 0x19, "the task state stays at retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(ParticleEffectTaskTask, timer_1B) == 0x1B, "the task byte stays at retail +0x1B (task.h)");
_Static_assert(__builtin_offsetof(ParticleEffectTaskTask, projected_20) == 0x20, "the task priority stays at retail +0x20 (task.h)");
_Static_assert(__builtin_offsetof(ParticleEffectTaskTask, owner_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(Node, flags_18) == 0x18, "the task flags stay at retail +0x18 (task.h)");
_Static_assert(sizeof(ParticleEffectTaskResource) == 8, "a texture list is two retail words");
_Static_assert(__builtin_offsetof(ParticleEffectTaskObject, context_value_02C) == 0x02C, "actor +0x2C keeps its retail offset");
_Static_assert(__builtin_offsetof(ParticleEffectTaskObject, handle_0E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(ParticleEffectTaskObject, resource_0E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ParticleEffectTaskObject, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(ParticleEffectTaskObject, flags_176) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(ParticleEffectTaskObject, value_19C) == 0x19C, "actor +0x19C keeps its retail offset");
_Static_assert(__builtin_offsetof(ParticleEffectTaskObject, context_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ParticleEffectTaskObject, payload_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(ParticleEffectTaskObject, angle_x_208) == 0x208, "actor +0x208 keeps its retail offset");
_Static_assert(__builtin_offsetof(ParticleEffectTaskObject, state_21D) == 0x21D, "actor +0x21D keeps its retail offset");
_Static_assert(__builtin_offsetof(ParticleEffectTaskObject, refs_232) == 0x232, "actor +0x232 keeps its retail offset");
_Static_assert(__builtin_offsetof(ParticleEffectTaskObject, field_238) == 0x238, "actor +0x238 keeps its retail offset");
_Static_assert(__builtin_offsetof(ParticleEffectTaskObject, parent_task_25C) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(__builtin_offsetof(ParticleEffectTaskObject, list_264) == 0x264, "actor per-kind slot is retail +0x264");
_Static_assert(sizeof(ParticleEffectTaskObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ParticleEffectTaskPayload, active_1A0) == 0x1A0, "script state +0x1A0 keeps its retail offset");
_Static_assert(__builtin_offsetof(ParticleEffectTaskRenderParams, resource_1C) == 0x20, "effect_sprite_draw_facing reads the texture list as a host pointer at +0x20");
_Static_assert(__builtin_offsetof(GeometryParticleChildTaskTask, flags) == 0x18, "the task flags stay at retail +0x18 (task.h)");
_Static_assert(__builtin_offsetof(GeometryParticleChildTaskTask, type) == 0x1B, "the task byte stays at retail +0x1B (task.h)");
_Static_assert(__builtin_offsetof(GeometryParticleChildTaskTask, owner) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(Owner, context_value) == 0x2C, "actor +0x2C keeps its retail offset");
_Static_assert(__builtin_offsetof(Owner, object) == 0xE4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(Owner, resource) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(Owner, mode) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(Owner, mid) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(Owner, payload) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(Owner, rotation2) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(Owner, count) == 0x232, "actor +0x232 keeps its retail offset");
_Static_assert(__builtin_offsetof(Owner, aux) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(__builtin_offsetof(Owner, children) == 0x264, "actor per-kind slot is retail +0x264");
_Static_assert(sizeof(Owner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Render, resource) == 0x20, "effect_sprite_draw_facing reads the texture list as a host pointer at +0x20");
_Static_assert(sizeof(Smoke2ChildParticleTaskModelRef) == 0x08, "a texture list is {entries, count} in retail words");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskPayload, active_1A0) == 0x1A0, "script state +0x1A0 keeps its retail offset");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskNode, metadata_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskParent, node_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskParent, payload_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskParent, rotation_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskParent, origin_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskParent, field_264) == 0x264, "actor per-kind slot is retail +0x264");
_Static_assert(sizeof(Smoke2ChildParticleTaskParent) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskOwner, flags_18) == 0x18, "task flags at +0x18 (task.h)");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskOwner, parent_24) == 0x28, "task slot 0 is host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskWork, offset_0C) == 0x0C, "the spawn record keeps its retail layout (smoke_emitter_setup)");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskWork, cached_5C) == 0x5C, "the spawn record keeps its retail layout (smoke_emitter_setup)");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskWork, frames_64) == 0x64, "the spawn record keeps its retail layout (smoke_emitter_setup)");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskWork, frame_index_70) == 0x70, "the spawn record keeps its retail layout (smoke_emitter_setup)");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskObject, field_0E4) == 0xE4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskObject, model_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskObject, mode_16E) == 0x16E, "actor +0x16E keeps its retail offset");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskObject, fixed_184) == 0x184, "actor +0x184 keeps its retail offset");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskObject, rotation_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskObject, index_238) == 0x238, "actor +0x238 keeps its retail offset");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskObject, origin_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskObject, work_260) == 0x260, "actor per-kind slot is retail +0x260");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskObject, field_264) == 0x264, "actor per-kind slot is retail +0x264");
_Static_assert(sizeof(Smoke2ChildParticleTaskObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskTask, flags_18) == 0x18, "task flags at +0x18 (task.h)");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskTask, kind_1B) == 0x1B, "task kind at +0x1B (task.h)");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskTask, depth_20) == 0x20, "task priority at +0x20 (task.h)");
_Static_assert(__builtin_offsetof(Smoke2ChildParticleTaskTask, object_24) == 0x28, "task slot 0 is host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ParticleBurstChildTaskParent, payload_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(sizeof(ParticleBurstChildTaskParent) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ParticleBurstChildTaskOwner, flags_18) == 0x18, "task flags at +0x18 (task.h)");
_Static_assert(__builtin_offsetof(ParticleBurstChildTaskOwner, parent_24) == 0x28, "task slot 0 is host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ParticleBurstChildTaskWork, offset_0C) == 0x0C, "the spawn record keeps its retail layout (particle_burst_emitter_setup)");
_Static_assert(__builtin_offsetof(ParticleBurstChildTaskWork, cached_5C) == 0x5C, "the spawn record keeps its retail layout (particle_burst_emitter_setup)");
_Static_assert(__builtin_offsetof(ParticleBurstChildTaskWork, frames_64) == 0x64, "the spawn record keeps its retail layout (particle_burst_emitter_setup)");
_Static_assert(__builtin_offsetof(ParticleBurstChildTaskWork, frame_index_70) == 0x70, "the spawn record keeps its retail layout (particle_burst_emitter_setup)");
_Static_assert(__builtin_offsetof(ParticleBurstChildTaskObject, model_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(ParticleBurstChildTaskObject, flags_176) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(ParticleBurstChildTaskObject, work_260) == 0x260, "actor per-kind slot is retail +0x260");
_Static_assert(__builtin_offsetof(ParticleBurstChildTaskObject, field_264) == 0x264, "actor per-kind slot is retail +0x264");
_Static_assert(sizeof(ParticleBurstChildTaskObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ParticleBurstChildTaskTask, flags_18) == 0x18, "task flags at +0x18 (task.h)");
_Static_assert(__builtin_offsetof(ParticleBurstChildTaskTask, kind_1B) == 0x1B, "task kind at +0x1B (task.h)");
_Static_assert(__builtin_offsetof(ParticleBurstChildTaskTask, object_24) == 0x28, "task slot 0 is host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(TrailParticleChildTaskHolder, config_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(sizeof(ParticleEffectTaskResource) == 0x08, "a texture list is {entries, count} in retail words");
_Static_assert(__builtin_offsetof(FullscreenQuadEffectTaskData, texture_40) == 0x40, "effect_quad_draw_fullscreen reads the texture list at +0x40");
_Static_assert(__builtin_offsetof(FullscreenQuadEffectTaskOwner, value_2c) == 0x2C, "actor +0x2C keeps its retail offset");
_Static_assert(__builtin_offsetof(FullscreenQuadEffectTaskOwner, texture_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(FullscreenQuadEffectTaskOwner, draw_176) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(FullscreenQuadEffectTaskOwner, holder_1c8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(FullscreenQuadEffectTaskOwner, relation_1d8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(FullscreenQuadEffectTaskOwner, restart_1fa) == 0x1FA, "actor +0x1FA keeps its retail offset");
_Static_assert(__builtin_offsetof(FullscreenQuadEffectTaskOwner, anim_frame_218) == 0x218, "actor +0x218 keeps its retail offset");
_Static_assert(__builtin_offsetof(FullscreenQuadEffectTaskOwner, anim_delay_234) == 0x234, "actor +0x234 keeps its retail offset");
_Static_assert(__builtin_offsetof(FullscreenQuadEffectTaskOwner, data_25c) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(__builtin_offsetof(FullscreenQuadEffectTaskOwner, field_26c) == 0x26C, "actor +0x26C keeps its retail offset");
_Static_assert(sizeof(FullscreenQuadEffectTaskOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(FullscreenQuadEffectTaskTask, flags_18) == 0x18, "task flags at +0x18 (task.h)");
_Static_assert(__builtin_offsetof(FullscreenQuadEffectTaskTask, depth_20) == 0x20, "task priority at +0x20 (task.h)");
_Static_assert(__builtin_offsetof(FullscreenQuadEffectTaskTask, owner_24) == 0x28, "task slot 0 is host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(TrailBurstEmitterTaskMid, input_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(sizeof(TrailBurstEmitterTaskResource) == 0x08, "a texture list is {entries, count} in retail words");
_Static_assert(__builtin_offsetof(TrailBurstEmitterTaskRecordTask, field_1A0) == 0x1A0, "script state +0x1A0 keeps its retail offset");
_Static_assert(__builtin_offsetof(TrailBurstEmitterTaskRecordTask, callback_260) == 0x260, "script state callbacks start at retail +0x260");
_Static_assert(__builtin_offsetof(TrailBurstEmitterTaskRecordTask, callback_31C) == 0x31C, "script state slot-47 hook is retail +0x31C");
_Static_assert(sizeof(TrailBurstEmitterTaskRecordTask) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(TrailBurstEmitterTaskOwner, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(TrailBurstEmitterTaskOwner, value_178) == 0x178, "actor +0x178 keeps its retail offset");
_Static_assert(__builtin_offsetof(TrailBurstEmitterTaskOwner, mid_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(TrailBurstEmitterTaskOwner, record_task_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(TrailBurstEmitterTaskOwner, pending_1FA) == 0x1FA, "actor +0x1FA keeps its retail offset");
_Static_assert(__builtin_offsetof(TrailBurstEmitterTaskOwner, lead_204) == 0x204, "actor +0x204 keeps its retail offset");
_Static_assert(__builtin_offsetof(TrailBurstEmitterTaskOwner, wait_22E) == 0x22E, "actor +0x22E keeps its retail offset");
_Static_assert(__builtin_offsetof(TrailBurstEmitterTaskOwner, slot_238) == 0x238, "actor +0x238 keeps its retail offset");
_Static_assert(__builtin_offsetof(TrailBurstEmitterTaskOwner, parent_25C) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(__builtin_offsetof(TrailBurstEmitterTaskOwner, record_260) == 0x260, "actor per-kind slot is retail +0x260");
_Static_assert(__builtin_offsetof(TrailBurstEmitterTaskOwner, field_264) == 0x264, "actor per-kind slot is retail +0x264");
_Static_assert(__builtin_offsetof(TrailBurstEmitterTaskOwner, field_26C) == 0x26C, "actor +0x26C keeps its retail offset");
_Static_assert(sizeof(TrailBurstEmitterTaskOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(struct TrailBurstEmitterTaskObject, field_0C) == 0x10, "task link (retail +0x0C) is host +0x10 (task.h)");
_Static_assert(__builtin_offsetof(struct TrailBurstEmitterTaskObject, flags_18) == 0x18, "task flags at +0x18 (task.h)");
_Static_assert(__builtin_offsetof(struct TrailBurstEmitterTaskObject, kind_1B) == 0x1B, "task kind at +0x1B (task.h)");
_Static_assert(__builtin_offsetof(struct TrailBurstEmitterTaskObject, owner_24) == 0x28, "task slot 0 is host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ModelParticleEmitterTaskRecord, resource_08) == 0x10, "particle_effect_task reads the cached texture list at host +0x10");
_Static_assert(__builtin_offsetof(ModelParticleEmitterTaskRecord, entry_10) == 0x20, "particle_effect_task reads the frame table at host +0x20");
_Static_assert(__builtin_offsetof(ModelParticleEmitterTaskRecord, y_24) == 0x38, "particle_effect_task reads the work's last float at host +0x38");
_Static_assert(__builtin_offsetof(ModelParticleEmitterTaskRecordTask, field_1A0) == 0x1A0, "script state +0x1A0 keeps its retail offset");
_Static_assert(__builtin_offsetof(struct ModelParticleEmitterTaskOwner, x_50) == 0x50, "actor +0x50 keeps its retail offset");
_Static_assert(__builtin_offsetof(struct ModelParticleEmitterTaskOwner, value_178) == 0x178, "actor +0x178 keeps its retail offset");
_Static_assert(__builtin_offsetof(struct ModelParticleEmitterTaskOwner, mid_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(struct ModelParticleEmitterTaskOwner, record_task_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(struct ModelParticleEmitterTaskOwner, pending_1FA) == 0x1FA, "actor +0x1FA keeps its retail offset");
_Static_assert(__builtin_offsetof(struct ModelParticleEmitterTaskOwner, field_21C) == 0x21C, "actor +0x21C keeps its retail offset");
_Static_assert(__builtin_offsetof(struct ModelParticleEmitterTaskOwner, slot_238) == 0x238, "actor +0x238 keeps its retail offset");
_Static_assert(__builtin_offsetof(struct ModelParticleEmitterTaskOwner, resource_25C) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(__builtin_offsetof(struct ModelParticleEmitterTaskOwner, record_260) == 0x260, "actor per-kind slot is retail +0x260");
_Static_assert(__builtin_offsetof(struct ModelParticleEmitterTaskOwner, field_264) == 0x264, "actor per-kind slot is retail +0x264");
_Static_assert(__builtin_offsetof(struct ModelParticleEmitterTaskOwner, field_26C) == 0x26C, "actor +0x26C keeps its retail offset");
_Static_assert(sizeof(struct ModelParticleEmitterTaskOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(struct ModelParticleEmitterTaskObject, field_0C) == 0x10, "task link (retail +0x0C) is host +0x10 (task.h)");
_Static_assert(__builtin_offsetof(struct ModelParticleEmitterTaskObject, flags_18) == 0x18, "task flags at +0x18 (task.h)");
_Static_assert(__builtin_offsetof(struct ModelParticleEmitterTaskObject, priority_20) == 0x20, "task priority at +0x20 (task.h)");
_Static_assert(__builtin_offsetof(struct ModelParticleEmitterTaskObject, owner_24) == 0x28, "task slot 0 is host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(GeometryParticleEmitterTaskRecord, resource_08) == 0x10, "geometry_particle_child_task reads the cached texture list at host +0x10");
_Static_assert(__builtin_offsetof(GeometryParticleEmitterTaskRecord, entry_10) == 0x20, "geometry_particle_child_task reads the frame table at host +0x20");
_Static_assert(__builtin_offsetof(GeometryParticleEmitterTaskRecord, y_24) == 0x38, "geometry_particle_child_task reads the storage's last float at host +0x38");
_Static_assert(__builtin_offsetof(GeometryParticleEmitterTaskRecordTask, field_1A0) == 0x1A0, "script state +0x1A0 keeps its retail offset");
_Static_assert(__builtin_offsetof(struct GeometryParticleEmitterTaskOwner, x_50) == 0x50, "actor +0x50 keeps its retail offset");
_Static_assert(__builtin_offsetof(struct GeometryParticleEmitterTaskOwner, value_178) == 0x178, "actor +0x178 keeps its retail offset");
_Static_assert(__builtin_offsetof(struct GeometryParticleEmitterTaskOwner, mid_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(struct GeometryParticleEmitterTaskOwner, record_task_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(struct GeometryParticleEmitterTaskOwner, pending_1FA) == 0x1FA, "actor +0x1FA keeps its retail offset");
_Static_assert(__builtin_offsetof(struct GeometryParticleEmitterTaskOwner, field_21C) == 0x21C, "actor +0x21C keeps its retail offset");
_Static_assert(__builtin_offsetof(struct GeometryParticleEmitterTaskOwner, count_232) == 0x232, "actor +0x232 keeps its retail offset");
_Static_assert(__builtin_offsetof(struct GeometryParticleEmitterTaskOwner, child_25C) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(__builtin_offsetof(struct GeometryParticleEmitterTaskOwner, record_260) == 0x260, "actor per-kind slot is retail +0x260");
_Static_assert(__builtin_offsetof(struct GeometryParticleEmitterTaskOwner, field_264) == 0x264, "actor per-kind slot is retail +0x264");
_Static_assert(__builtin_offsetof(struct GeometryParticleEmitterTaskOwner, field_26C) == 0x26C, "actor +0x26C keeps its retail offset");
_Static_assert(sizeof(struct GeometryParticleEmitterTaskOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(struct GeometryParticleEmitterTaskObject, field_0C) == 0x10, "task link (retail +0x0C) is host +0x10 (task.h)");
_Static_assert(__builtin_offsetof(struct GeometryParticleEmitterTaskObject, flags_18) == 0x18, "task flags at +0x18 (task.h)");
_Static_assert(__builtin_offsetof(struct GeometryParticleEmitterTaskObject, kind_1B) == 0x1B, "task kind at +0x1B (task.h)");
_Static_assert(__builtin_offsetof(struct GeometryParticleEmitterTaskObject, owner_24) == 0x28, "task slot 0 is host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(SmokeEmitterSetupOwner, x_B4) == 0xB4, "actor +0xB4 keeps its retail offset");
_Static_assert(__builtin_offsetof(SmokeEmitterSetupOwner, texture_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(SmokeEmitterSetupOwner, field_16C) == 0x16C, "actor +0x16C keeps its retail offset");
_Static_assert(__builtin_offsetof(SmokeEmitterSetupOwner, mid_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(SmokeEmitterSetupOwner, pending_1FA) == 0x1FA, "actor +0x1FA keeps its retail offset");
_Static_assert(__builtin_offsetof(SmokeEmitterSetupOwner, value_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(SmokeEmitterSetupOwner, count_22C) == 0x22C, "actor +0x22C keeps its retail offset");
_Static_assert(__builtin_offsetof(SmokeEmitterSetupOwner, count_236) == 0x236, "actor +0x236 keeps its retail offset");
_Static_assert(__builtin_offsetof(SmokeEmitterSetupOwner, position_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(SmokeEmitterSetupOwner, entries_25C) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(__builtin_offsetof(SmokeEmitterSetupOwner, field_264) == 0x264, "actor per-kind slot is retail +0x264");
_Static_assert(sizeof(SmokeEmitterSetupOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SmokeEmitterSetupRecord, values_08) == 0x08, "the spawn record keeps its retail layout");
_Static_assert(__builtin_offsetof(SmokeEmitterSetupRecord, x_24) == 0x24, "the spawn record keeps its retail layout");
_Static_assert(__builtin_offsetof(SmokeEmitterSetupRecord, resource_5C) == 0x5C, "the spawn record keeps its retail layout");
_Static_assert(__builtin_offsetof(SmokeEmitterSetupRecord, entry_64) == 0x64, "the spawn record keeps its retail layout");
_Static_assert(sizeof(SmokeEmitterSetupRecord) == 0x7C, "smoke_emitter_task allocates the spawn record at 0x7C bytes");
_Static_assert(__builtin_offsetof(SmokeEmitterTaskContainer, settings_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(RecordTask, ready_1A0) == 0x1A0, "script state +0x1A0 keeps its retail offset");
_Static_assert(__builtin_offsetof(Holder7C, direction_08) == 0x08, "the spawn record keeps its retail layout (smoke_emitter_setup)");
_Static_assert(__builtin_offsetof(Holder7C, base_24) == 0x24, "the spawn record keeps its retail layout (smoke_emitter_setup)");
_Static_assert(__builtin_offsetof(Holder7C, value_68) == 0x68, "the spawn record keeps its retail layout (smoke_emitter_setup)");
_Static_assert(sizeof(Holder7C) == 0x7C, "the spawn record is 0x7C bytes, as retail allocates it");
_Static_assert(__builtin_offsetof(SmokeEmitterTaskTask, link_0C) == 0x10, "task link (retail +0x0C) is host +0x10 (task.h)");
_Static_assert(__builtin_offsetof(SmokeEmitterTaskTask, flags_18) == 0x18, "task flags at +0x18 (task.h)");
_Static_assert(__builtin_offsetof(SmokeEmitterTaskTask, priority_1B) == 0x1B, "task byte at +0x1B (task.h)");
_Static_assert(__builtin_offsetof(SmokeEmitterTaskTask, value_20) == 0x20, "task priority at +0x20 (task.h)");
_Static_assert(__builtin_offsetof(SmokeEmitterTaskTask, owner_24) == 0x28, "task slot 0 is host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(SmokeEmitterTaskOwner, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(SmokeEmitterTaskOwner, child_kind_178) == 0x178, "actor +0x178 keeps its retail offset");
_Static_assert(__builtin_offsetof(SmokeEmitterTaskOwner, container_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(SmokeEmitterTaskOwner, record_task_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(SmokeEmitterTaskOwner, pending_1FA) == 0x1FA, "actor +0x1FA keeps its retail offset");
_Static_assert(__builtin_offsetof(SmokeEmitterTaskOwner, direction_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(SmokeEmitterTaskOwner, slot_count_22C) == 0x22C, "actor +0x22C keeps its retail offset");
_Static_assert(__builtin_offsetof(SmokeEmitterTaskOwner, position_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(SmokeEmitterTaskOwner, link_25C) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(__builtin_offsetof(SmokeEmitterTaskOwner, holder_260) == 0x260, "actor per-kind slot is retail +0x260");
_Static_assert(__builtin_offsetof(SmokeEmitterTaskOwner, resource_list_264) == 0x264, "actor per-kind slot is retail +0x264");
_Static_assert(__builtin_offsetof(SmokeEmitterTaskOwner, marker_26C) == 0x26C, "actor +0x26C keeps its retail offset");
_Static_assert(sizeof(SmokeEmitterTaskOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Controller, parameters) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(Attachment, task) == 0x04, "script state task slot is retail +0x04");
_Static_assert(sizeof(Effect) == 0x7C, "the spawn record keeps its retail 0x7C layout (particle_burst_emitter_setup)");
_Static_assert(__builtin_offsetof(ParticleBurstSpawnChildrenOwner, offset) == 0xB4, "actor +0xB4 keeps its retail offset");
_Static_assert(__builtin_offsetof(ParticleBurstSpawnChildrenOwner, variant) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(ParticleBurstSpawnChildrenOwner, controller) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ParticleBurstSpawnChildrenOwner, attachment) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(ParticleBurstSpawnChildrenOwner, result_angles) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(ParticleBurstSpawnChildrenOwner, count) == 0x22C, "actor +0x22C keeps its retail offset");
_Static_assert(__builtin_offsetof(ParticleBurstSpawnChildrenOwner, result_position) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(ParticleBurstSpawnChildrenOwner, resource) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(__builtin_offsetof(ParticleBurstSpawnChildrenOwner, effect) == 0x260, "actor per-kind slot is retail +0x260");
_Static_assert(sizeof(ParticleBurstSpawnChildrenOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ParticleBurstSpawnChildrenTask, state) == 0x19, "task state at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(ParticleBurstSpawnChildrenTask, data) == 0x28, "task slot 0 is host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ParticleBurstEmitterSetupOwner, mid_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ParticleBurstEmitterSetupOwner, pending_1FA) == 0x1FA, "actor +0x1FA keeps its retail offset");
_Static_assert(__builtin_offsetof(ParticleBurstEmitterSetupOwner, value_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(ParticleBurstEmitterSetupOwner, count_22C) == 0x22C, "actor +0x22C keeps its retail offset");
_Static_assert(__builtin_offsetof(ParticleBurstEmitterSetupOwner, position_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(ParticleBurstEmitterSetupOwner, entries_25C) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(sizeof(ParticleBurstEmitterSetupOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ParticleBurstEmitterSetupRecord, values_08) == 0x08, "the spawn record keeps its retail layout");
_Static_assert(__builtin_offsetof(ParticleBurstEmitterSetupRecord, x_24) == 0x24, "the spawn record keeps its retail layout");
_Static_assert(__builtin_offsetof(ParticleBurstEmitterSetupRecord, resource_5C) == 0x5C, "the spawn record keeps its retail layout");
_Static_assert(__builtin_offsetof(ParticleBurstEmitterSetupRecord, entry_64) == 0x64, "the spawn record keeps its retail layout");
_Static_assert(sizeof(ParticleBurstEmitterSetupRecord) == 0x7C, "particle_burst_emitter_task allocates the spawn record at 0x7C bytes");
_Static_assert(__builtin_offsetof(ParticleBurstEmitterTaskRecord, target_08) == 0x08, "the spawn record keeps its retail layout (particle_burst_emitter_setup)");
_Static_assert(__builtin_offsetof(ParticleBurstEmitterTaskOwner, field_176) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(ParticleBurstEmitterTaskOwner, mid_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ParticleBurstEmitterTaskOwner, record_task_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(ParticleBurstEmitterTaskOwner, pending_1FA) == 0x1FA, "actor +0x1FA keeps its retail offset");
_Static_assert(__builtin_offsetof(ParticleBurstEmitterTaskOwner, target_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(ParticleBurstEmitterTaskOwner, count_22C) == 0x22C, "actor +0x22C keeps its retail offset");
_Static_assert(__builtin_offsetof(ParticleBurstEmitterTaskOwner, origin_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(ParticleBurstEmitterTaskOwner, entries_25C) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(__builtin_offsetof(ParticleBurstEmitterTaskOwner, record_260) == 0x260, "actor per-kind slot is retail +0x260");
_Static_assert(__builtin_offsetof(ParticleBurstEmitterTaskOwner, field_264) == 0x264, "actor per-kind slot is retail +0x264");
_Static_assert(__builtin_offsetof(ParticleBurstEmitterTaskOwner, field_26C) == 0x26C, "actor +0x26C keeps its retail offset");
_Static_assert(sizeof(ParticleBurstEmitterTaskOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ParticleBurstEmitterTaskObject, field_0C) == 0x10, "task link (retail +0x0C) is host +0x10 (task.h)");
_Static_assert(__builtin_offsetof(ParticleBurstEmitterTaskObject, flags_18) == 0x18, "task flags at +0x18 (task.h)");
_Static_assert(__builtin_offsetof(ParticleBurstEmitterTaskObject, owner_24) == 0x28, "task slot 0 is host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(SoundFadeEffectTaskList, second_08) == 0x08, "chunk list entries are retail words");
_Static_assert(__builtin_offsetof(SoundFadeEffectTaskMid, input_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(SoundFadeEffectTaskMid, list_1C) == 0x1C, "record chunk list is retail +0x1C");
_Static_assert(__builtin_offsetof(SoundFadeEffectTaskRoute, mid_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(SoundFadeEffectTaskRoute) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SoundFadeEffectTaskOwner, identifier_17A) == 0x17A, "actor +0x17A keeps its retail offset");
_Static_assert(__builtin_offsetof(SoundFadeEffectTaskOwner, mid_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(SoundFadeEffectTaskOwner, active_1FB) == 0x1FB, "actor +0x1FB keeps its retail offset");
_Static_assert(__builtin_offsetof(SoundFadeEffectTaskOwner, timer_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(SoundFadeEffectTaskOwner, field_26C) == 0x26C, "actor +0x26C keeps its retail offset");
_Static_assert(sizeof(SoundFadeEffectTaskOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SoundFadeEffectTaskObject, state_19) == 0x19, "task state at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(SoundFadeEffectTaskObject, owner_24) == 0x28, "task slot 0 is host +0x28 (task.h)");

extern ModelEffectPlaceParticleConstants particle_vector_constants;
extern const Vec3f particle_burst_child_origin;
extern Vec3f smoke_emitter_base;
extern Vec3f smoke_emitter_setup_base;
extern Vec3f particle_burst_child_step_origin;
extern Vec3f smoke2_child_origin;
extern const char smoke2_child_particle_message[];
extern f32 camera_view[3];
extern s32 party_route[];
extern s32 object_draw_cull_off;
/* --no-letterbox (src/features/graphics/widescreen.c): a cutscene's letterbox bar, left out. */
extern int skies_widescreen_letterbox_bar(const f32 *x, const f32 *y, const u8 *rgb, int stride, int textured);

extern double __fabs(double value);
extern void *route_chain_list_word(TrailParticleChildTaskObject *object, s32 index);
extern void camera_request_set_opt2000_values_scalar(u16 identifier, int enabled, f32 rate);
extern void camera_request_set_opt1000_values_scalar(u16 identifier, int value, f32 rate);
extern void camera_view_request_start(u8 value);
extern void camera_request_set_kind15(void);
extern void texcoord_translate_tree_forward(void *handle, s16 x, s16 y, s32 mode);
extern void *model_uv_table_build(void *owner);
extern void effect_chunk_select(ParticleEffectTaskObject *object, s32 mode);
extern void effect_motion_start(ParticleEffectTaskObject *object, s32 mode, f32 speed);
extern TrailBurstEmitterTaskObject *effect_child_spawn(TrailBurstEmitterTaskObject *self, void (*callback)(void), u16 value, TrailBurstEmitterTaskMid *mid);
extern void effect_object_draw_offset(Object *object, s32 index, u32 resource);
extern void effect_attach_record_apply(TrailBurstEmitterTaskOwner *owner, void *transform);
extern f32 model_extent_scaled(s32 kind, void *model, Vec3f *scale);
extern f32 byte_offset_from_255_scaled(u8 value);
extern SparkTrailChildAcquireObject *slot_list_find_finished(void *children, s32 count);
extern void effect_particles_run(void *field);
extern void effect_task_clear_callback(TrailParticleChildTaskTask *task);
extern void slot_list_free(void *slots, int count);
extern void slot_list_clear_slot(void *particles, int value);
extern s32 slot_list_insert(void *slots, TrailBurstEmitterTaskObject *child, int count);
extern void *slot_list_allocate(s32 count);
extern void effect_blend_mode_apply(void *params, s32 mode, u8 *value);
extern void attached_actor_pose(TrailBurstEmitterTaskOwner *owner);
extern f32 effect_progress_curve(s32 numerator, s32 denominator, u32 packed, f32 scale);
extern void effect_object_resolve_placement(TrailBurstEmitterTaskOwner *owner);
extern s32 pair_table_second_word(void *frames, s32 frame, s32 count);
extern void *pair_table_first_word(void *table, s32 index, s32 count);
extern void point_push_from_origin(Vec3f *point, Vec3f *origin, f32 distance);
extern void point_on_horizontal_circle(SmokeEmitterSetupEntry *out, Vec3f *base, f32 scale, s32 angle);
extern void point_rotate_about_xz(Vec3f *, Vec3f *, s32);
extern void matrix_rotation_angles_yxz(void *matrix, TrailParticleChildTaskRotation *rotation);
extern void matrix_rotation_angles_zyx(s32 mode, void *vector);
extern void camera_angles_copy_masked(Record *record, void *vector, s32 mode);
extern void *effect_parameter_address(void *owner, s32 type);
extern u32 effect_param_pairs_count(ModelParticleEmitterTaskOwner *owner, s32 type);
extern void *object_texture_list(ParticleEffectTaskObject *object);
extern void effect_quad_draw_fullscreen(f32 depth, FullscreenQuadEffectTaskData *data, s32 triangle, s32 flags, s32 masked);
extern void effect_sprite_draw_facing(RenderParams *params, Record *record, s32 resource, Vec3f *vector, s32 draw_flags, s32 additive_flag);
extern void fade_layer_object_shown(Smoke2ChildParticleTaskParent *);
extern void route_task_release(FullscreenQuadEffectTaskTask *task);
extern s32 script_actor_step(FullscreenQuadEffectTaskOwner *owner);
extern void script_handler_install(FullscreenQuadEffectTaskOwner *owner, s32 route, void *callback);
extern void actor_script_state_free(FullscreenQuadEffectTaskOwner *owner);
extern void actor_script_state_create(FullscreenQuadEffectTaskTask *task);
extern ParticleEffectTaskObject *actor_script_target(ParticleEffectTaskObject *object);
extern void matrix_to_rotation_angles(void *, Angles *);
extern s8 ground_snap_point_surface_id(Vec3f *position);
extern void route_object_refresh_chain_word(s32 mode, TrailParticleChildTaskObject *object);
extern void actor_route_animation(s32 mode, TrailParticleChildTaskObject *object, f32 value);
extern void *model_chunk_skip_known_header(void *handle);
extern void draw_context_pop(s32 mode);
extern s32 draw_context_push(void *);
extern void draw_context_init_default(TrailParticleChildTaskContext *context);
extern void effect_submit_line_packet(TrailPacket *packet, s32 count, s32 type, s32 flags);
extern void debug_print_compiled_out(const char *, ...);
extern void arena_free_list0(void *pointer);
extern void *arena_allocate_counted_list0(s32 heap, u32 size);
extern void route_object_draw_animated_model(Owner *, void *, void *);
extern void motion_sample_first_node(void *animation, Vec3f *position, TrailParticleChildTaskRotation *rotation, Vec3f *scale, f32 frame);
extern void texcoord_clear_tree_flags(void *handle);
extern void texcoord_table_free(void *resource);
extern void direction_to_rotation(Vec3f *vector, TrailParticleChildTaskRotation *angles);
extern void texture_cache_release_list(void *resource, s32 mode);
extern void *texture_cache_register_list(ParticleEffectTaskResource *model);
extern s32 game_rand(void);
extern double fn_8026216C(double value);
extern f64 fn_802629F0(f64 x, f64 y);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern f32 angle_cosine_16bit(s32 angle);
extern f32 angle_sine_16bit(s32 angle);
extern f32 math_signed_sqrt(double value);
extern void render_matrix_transform_point(void *matrix, Vec3f *input, Vec3f *output);
extern void render_matrix_project_to_screen(void *matrix, const Vec3f *input, Vec2 *output);
extern void render_matrix_rotate_zyx(void *matrix, s32 x, s32 y, s32 z);
extern void render_matrix_rotate_yxz(void *matrix, s32 x, s32 y, s32 z);
extern void render_matrix_copy(void *destination, void *source);
extern void render_matrix_translate(void *, float, float, float);
extern void render_matrix_set_identity(void *matrix);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void render_matrix_current_rotate_euler(void *vector, s32 mode);
extern void render_set_clamped_wrap(s32 mode);
extern void render_set_depth_test(s32, s32, s32);
extern void render_texture_bind_current_list(void *resource);
extern void render_texture_select_list(void *resource);

void effect_particle_draw(Object *object, void *owner, Record *record);
void trail_particle_child_task(TrailParticleChildTaskTask *task);
void spark_trail_child_task(Task *task);
void model_effect_place_particle(ModelEffectPlaceParticleObject *object, Work *work);
void geometry_effect_place_particle(GeometryEffectPlaceParticleObject *object, State *state);
void particle_effect_task(ParticleEffectTaskTask *task);
void geometry_particle_child_task(GeometryParticleChildTaskTask *self);
void smoke2_child_particle_task(Smoke2ChildParticleTaskTask *task);
void particle_burst_child_task(ParticleBurstChildTaskTask *task);
void fullscreen_quad_effect_task(FullscreenQuadEffectTaskTask *task);
void trail_burst_emitter_task(TrailBurstEmitterTaskObject *self);
void spark_trail_child_acquire(SparkTrailChildAcquireObject *self);
void spark_trail_emitter_task(SparkTrailEmitterTaskTask *self);
void particle_emitter_callback13(ParentFlagRecord *emitter);
void effect_callback0_empty(void);
void effect_owner_reset_spawn(EffectOwnerResetSpawnSelf *self);
void model_particle_emitter_task(ModelParticleEmitterTaskObject *self);
void emitter_inner_start(EmitterInnerStartOwner *owner);
void geometry_particle_emitter_task(GeometryParticleEmitterTaskObject *self);
void smoke_emitter_setup(SmokeEmitterSetupOwner *owner, SmokeEmitterSetupRecord *record);
void smoke_emitter_task(SmokeEmitterTaskTask *task);
void particle_burst_callback13(ParticleBurstCallback13Obj *obj);
void particle_burst_spawn_children(ParticleBurstSpawnChildrenOwner *owner);
void particle_burst_state_copy_jittered(ParticleBurstStateCopyJitteredState *src, ParticleBurstStateCopyJitteredState *dst);
void particle_burst_emitter_setup(ParticleBurstEmitterSetupOwner *owner, ParticleBurstEmitterSetupRecord *record);
void particle_burst_emitter_task(ParticleBurstEmitterTaskObject *self);
void effect_attach_update(FieldActor *root, EffectAttachUpdateChild *child);
void effect_attach_apply_if_fixed(FieldActor *owner);
void sound_fade_effect_task(SoundFadeEffectTaskObject *self);

/* --- 0x800A432C: draw one particle of an effect object --- */

#define EFFECT_PARTICLE_DRAW_RESOURCE(object) ((Resource *)HOST((object)->resource_0E8))

/*
 * Departure from the decomp: the
 * object (a 0x270-byte actor payload) keeps its retail layout, so its animation
 * (+0xE8), texture list (+0x100), context record (+0x1C8), script state (+0x1D8) and
 * per-kind parameter (+0x25C) slots hold guest addresses (guest.h), read through
 * HOST(); so does the record's parameter list (+0x10, model_data.h). The sprite
 * parameters this unit fills on its stack for effect_sprite_draw_facing take the texture list as a
 * host pointer where effect_sprite_draw_facing reads it (`void *` at host +0x20); the decomp stored
 * the address as an s32 at +0x1C. pair_table_first_word returns the entry's first word through a
 * `void *`; its low 32 bits are taken as the value.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * For a flat (sprite) particle builds the sprite parameters from the particle record
 * (position, table texture, intensity scaled by the object's alpha and the fade value
 * effect_blend_mode_apply reports, colour), draws it when its projection is on screen
 * (effect_sprite_draw_facing) and advances the frame. Otherwise temporarily moves the object to the
 * particle (rotation from the record or the object's direction), draws it through
 * effect_object_draw_offset when on screen, and drives the play/rewind state (+0x21D) of its
 * animation. Stores the frame back in the record.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

static inline f32 calculate_scale(int intensity_wide, f32 scale)
{
    u8 intensity = (u8)intensity_wide; /* skies: narrowed on entry, as on PowerPC */
    f32 adjusted_scale = 1.0f + scale;

    return 0.003921569f * (adjusted_scale * (f32)intensity) - 1.0f;
}

void effect_particle_draw(Object *object, void *owner, Record *record)
{
    ContextEntry *entry;
    s32 count;
    void *table;
    void *params;
    Vec2 screen;

    entry = (ContextEntry *)HOST(((Context *)HOST(object->context_1C8))->entry_10);
    count = object->count_218;
    table = effect_parameter_address(owner, 0x31);
    object->frame_18C = record->frame_30;

    if (object->active_222 != 0) {
        RenderParams render;
        RenderParams *render_ptr;
        f32 threshold;
        u8 value;

        if (object->table_100 == 0) {
            goto done;
        }

        params = HOST(object->params_25C);
        render_ptr = &render;
        value = 0;
        render_ptr->x_00 = record->position_18.x;
        render_ptr->y_04 = record->position_18.y;
        render_ptr->field_1A = 0;
        render_ptr->field_18 = 0;
        if (table != 0) {
            render_ptr->table_value_08 = (u16)(u32)(__UINTPTR_TYPE__)pair_table_first_word(
                table, record->table_index_28, count);
        } else {
            render_ptr->table_value_08 = 0;
        }
        render_ptr->intensity_14 =
            (u8)((f32)record->intensity_2C * (1.0f + object->scale_01C));
        render_ptr->projected_1C = HOST(object->table_100);
        if (object->use_color_221 != 0) {
            render_ptr->use_color_10 = 1;
            render_ptr->color_15 = object->color_21E;
            render_ptr->color_16 = object->color_21F;
            render_ptr->color_17 = object->color_220;
        } else {
            render_ptr->use_color_10 = 0;
        }
        effect_blend_mode_apply(params, entry->mode_4C, &value);
        render_ptr->intensity_14 =
            (u8)((f32)((s32)render_ptr->intensity_14 * value) / 255.0f);
        if (entry->mode_4C == 3) {
            render_ptr->mode_0C = 1;
        } else {
            render_ptr->mode_0C = 0;
        }

        threshold = object->threshold_258;
        render_matrix_project_to_screen(0, &record->position_00, &screen);
        /* The sprite's draw state is this function's own, so photo mode's tick (facing_hooks.h) can
         * draw it past the screen's edge as it is. */
        if (skies_photo_show_everything ||
            (screen.x < 640.0f + (threshold + skies_widescreen_margin()) && /* skies: --widescreen's sides too */
             screen.x > -(threshold + skies_widescreen_margin()) &&
             screen.y < 480.0f + threshold &&
             screen.y > -threshold)) {
            effect_sprite_draw_facing(render_ptr, record, record->vector_0C_z.i,
                       &object->vector_050, 0, 0);
        }

        if (object->resource_0E8 != 0) {
            object->frame_18C += object->step_190;
            if (0.0f > object->step_190) {
                if (0.0f > object->frame_18C) {
                    object->done_198 = 1;
                    object->frame_18C =
                        (f32)EFFECT_PARTICLE_DRAW_RESOURCE(object)->count_04 - 1.0f;
                }
            } else if (object->frame_18C >
                       (f32)EFFECT_PARTICLE_DRAW_RESOURCE(object)->count_04 - 1.0f) {
                object->done_198 = 1;
                object->frame_18C = 0.0f;
            }
        }
    } else {
        Vec3f saved_038 = object->vector_038;
        RawVec3 saved_044 = object->vector_044;
        f32 threshold;
        s32 saved_global;
        u32 resource;
        int past_edge;

        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        ((void (*)(s32))render_matrix_set_identity)(0);
        if (entry->flag_54 != 0) {
            camera_angles_copy_masked(record, &object->vector_044, 3);
            object->vector_044.z_bits = (u32)record->vector_0C_z.i;
            render_matrix_current_rotate_euler(&object->vector_044, 1);
        } else {
            render_matrix_current_rotate_euler(&object->vector_20C, 0);
            render_matrix_current_rotate_euler((Vec3f *)&record->vector_0C_x, 0);
        }
        matrix_rotation_angles_zyx(0, &object->vector_044);
        render_matrix_pop();

        object->vector_038 = record->position_00;
        object->vector_050 = record->position_18;
        object->scale_01C =
            calculate_scale(record->intensity_2C, object->scale_01C);
        saved_global = object_draw_cull_off;
        object_draw_cull_off = 1;
        threshold = object->threshold_258;
        render_matrix_project_to_screen(0, &object->vector_038, &screen);
        past_edge = !(screen.x < 640.0f + (threshold + skies_widescreen_margin()) && /* skies: as above */
                      screen.x > -(threshold + skies_widescreen_margin()) &&
                      screen.y < 480.0f + threshold &&
                      screen.y > -threshold);
        if (!past_edge || skies_photo_show_everything) { /* photo mode's tick: facing_hooks.h */
            unsigned char kept[SKIES_ACTOR_BYTES];
            if (past_edge) {
                __builtin_memcpy(kept, object, sizeof(kept));
            }
            if (object->table_100 != 0) {
                resource = ((TableEntry *)HOST(object->table_100))->value_04;
            } else {
                resource = 0;
            }
            if (table != 0) {
                effect_object_draw_offset(object,
                            (s32)(__UINTPTR_TYPE__)pair_table_first_word(table, record->table_index_28,
                                            count),
                            resource);
            } else {
                effect_object_draw_offset(object, 0, resource);
            }
            if (past_edge) {
                __builtin_memcpy(object, kept, sizeof(kept));
            }
        }
        object_draw_cull_off = saved_global;

        if (entry->flag_5C == 0 && object->resource_0E8 != 0 &&
            object->state_21D != 3) {
            if (object->state_21D == 1) {
                object->frame_18C = 0.0f;
            } else if (object->state_21D == 2) {
                object->frame_18C =
                    (f32)EFFECT_PARTICLE_DRAW_RESOURCE(object)->count_04 - 1.0f;
            }

            if (0.0f < object->step_190) {
                if (object->frame_18C >=
                    (f32)EFFECT_PARTICLE_DRAW_RESOURCE(object)->count_04 - 1.001f) {
                    object->step_190 = 0.0f;
                    object->state_21D = 3;
                } else if (object->frame_18C + object->step_190 >
                           (f32)EFFECT_PARTICLE_DRAW_RESOURCE(object)->count_04 -
                               1.0f) {
                    object->state_21D = 2;
                }
            } else if (object->frame_18C < __fabs(object->step_190)) {
                if (0.0f != object->frame_18C) {
                    object->state_21D = 1;
                } else {
                    object->step_190 = 0.0f;
                    object->state_21D = 3;
                }
            } else if (object->frame_18C + object->step_190 < 0.0f) {
                object->state_21D = 1;
            }
        }

        object->vector_038 = saved_038;
        object->vector_044 = saved_044;
    }

done:
    record->frame_30 = object->frame_18C;
}

/* --- 0x800A4924: trail-particle child effect task --- */

#define TRAIL_PARTICLE_CHILD_TASK_CONFIG(object) ((TrailParticleChildTaskConfig *)HOST(((TrailParticleChildTaskHolder *)HOST((object)->holder_1c8))->config_10))

/*
 * Departure from the decomp: the
 * object and its parent's object (0x270-byte actor payloads) keep their retail layout,
 * so their model (+0xE4), context record (+0x1C8), script state (+0x1D8) and per-kind
 * slots (+0x25C render context, +0x260 strands, +0x264 particles, +0x268 draw buffer)
 * hold guest addresses (guest.h), read through HOST(); so does the record's parameter
 * list (+0x10, model_data.h). The strands, particles and draw buffer keep the decomp's
 * views (retail-sized scalars). The model root goes to model_chunk_skip_known_header as a pointer, which
 * the decomp passed as a u32. The task header is the host SkiesTask (task.h): the
 * decomp's `u8 pad_0c[0x0C]` after the 8-byte parent pointer put the flags at host
 * +0x1C; the pad is 0x8 bytes, keeping flags, state, kind and depth at their retail
 * +0x18..+0x20 and the object in slot 0 at host +0x28. Retail hands the render
 * context it builds on this function's stack to effect_particle_draw through the object's
 * +0x25C slot; a host stack address has no guest address, so the context lives in a
 * game-heap block for the frame's drawing, freed when it is done.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Leaves when the parent is being killed or the task is told to stop. State 0
 * allocates the particle and draw buffers, launches each strand in a random direction
 * from the parent's placement (scaled, with random lifetime, fade and segment sizes)
 * and sets the colour and depth; state 1 moves each live strand's head by its velocity
 * and lift (bouncing off the floor outside battle), shifts its segments, emits the
 * draw particles with fading alpha, steps the animation frames and draws them through
 * effect_particle_draw while the parent's script allows; state 2 releases the parent's slot,
 * and 0xFF frees the buffers and the task.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

static inline f64 fabs(f64 value)
{
    return __fabs(value);
}

static inline s32 trail_particle_child_task_plain(TrailParticleChildTaskObject *object)
{
    s32 plain = 0;

    if (TRAIL_PARTICLE_CHILD_TASK_CONFIG(object)->render_48 == 0 ||
        (TRAIL_PARTICLE_CHILD_TASK_CONFIG(object)->render_48 != 0 && object->handle_e4 == 0)) {
        plain = 1;
    }
    return plain;
}

static inline void trail_particle_child_task_release(void *pointer)
{
    if (pointer != 0) {
        arena_free_list0(pointer);
    }
}

static inline s32 trail_particle_child_task_battle_scene(void)
{
    s32 scene = 0;

    if (party_route[1] >= 500 && party_route[1] < 600) {
        scene = 1;
    }
    scene = scene != 0;
    return scene;
}

static inline void trail_particle_child_task_copy_placement(TrailParticleChildTaskObject *object, TrailParticleChildTaskObject *source)
{
    object->position_24c = source->position_24c;
    object->rotation_20c = source->rotation_20c;
}

static inline void trail_particle_child_task_emit(TrailParticleChildTaskObject *object, TrailParticleChildTaskParticle *particles,
                                    TrailParticleChildTaskParticle *draw, s32 count)
{
    f32 alpha_step;
    s32 i;

    alpha_step = object->alpha_21c / count;
    for (i = 0; i < count; i++) {
        draw->position.x = particles->position.x + object->position_24c.x;
        draw->position.y = particles->position.y + object->position_24c.y;
        draw->position.z = particles->position.z + object->position_24c.z;
        draw->alpha_2c = alpha_step * (f32)(count - i);
        particles++;
        draw++;
    }
}

/*
 * trail_particle_child_task: runs a trail-particle child effect: sparks that fly out from a parent
 *   effect, trail their segments behind them and fade.
 *
 * Game: the spark trails thrown off by battle and ship-battle effects (a hit, a burst);
 *   the parent effect spawns one task per burst and counts its children down as they end.
 * In: task (slot 0 the effect's actor: its parent at +0x1C8's source, the config record,
 *   the strand, particle and draw buffers at +0x260..+0x268); the parent's script state
 *   (+0x1D8) decides whether the strands draw.
 * Out: nothing.
 * Side effects: state 0 allocates the strands, particles and draw buffer and launches the
 *   strands; state 1 moves and draws them, pushing a render context (draw_context_push) that it
 *   allocates for the frame and frees after drawing; state 2 releases the parent's
 *   slot; 0xFF frees the buffers and the task.
 * Confirmed: replay of Endymion's session 24 with the Grendel ship battle soaked under
 *   --invincible: the kept context block, freed at a scene change (frame 100,856,
 *   arena_free_all_list0), was overwritten from frame 117,025 inside Grendel's motion file, and
 *   the motion read crashed at frame 130,253; lldb watchpoints and free logging. With the
 *   context freed each frame the soak runs on (lessons-learned.md, "A port-made block in
 *   the game heap dies with the scene").
 */
void trail_particle_child_task(TrailParticleChildTaskTask *task)
{
    TrailParticleChildTaskConfig *config;
    TrailParticleChildTaskParticle *draw;
    TrailParticleChildTaskParticle *particles;
    TrailParticleChildTaskStrand *strand;
    s32 i;
    TrailParticleChildTaskParticle *target;
    TrailParticleChildTaskParticle *particle;
    s32 j;
    TrailParticleChildTaskParticle *first;
    s32 count;
    s32 base;
    TrailParticleChildTaskStrand *strands;
    TrailParticleChildTaskTask *parent;
    TrailParticleChildTaskObject *object;
    TrailParticleChildTaskObject *source;
    s32 done;
    s32 anim_frames;
    void *frames;

    Vec3f direction = {0.0f, 0.0f, 1.0f};
    Vec3f offset = {0.0f, 0.0f, 0.0f};
    f32 matrix[4][4];
    u8 out[4];
    done = 0;
    object = task->object_24;
    parent = task->parent_08;
    config = TRAIL_PARTICLE_CHILD_TASK_CONFIG(object);
    strands = (TrailParticleChildTaskStrand *)HOST(object->strands_260);
    if (parent->flags_18 & 0x40) {
        task->state_19 = 0xFF;
    } else {
        source = parent->object_24;
        anim_frames = ((s32 (*)(TrailParticleChildTaskObject *, s32))effect_param_pairs_count)(source, 0x31);
        object->anim_frames_218 = anim_frames;
        frames = effect_parameter_address(source, 0x31);
        object->plain_222 = trail_particle_child_task_plain(source);
    }
    if (task->flags_18 & 0x20) {
        task->state_19 = 0xFF;
    }
    switch (task->state_19) {
    case 0xfe:
    default:
        break;
    case 0: {
        TrailParticleChildTaskParticle *buffer;
        s32 n;
        s32 segment;
        f32 floor;
        f32 spread;
        f32 spin;

        task->kind_1b = 0xFB;
        if (!config->length_68) {
            task->state_19 = 2;
            break;
        }
        if (config->check_70 != 0 && (u32)TRAIL_PARTICLE_CHILD_TASK_CONFIG(source)->count_00 >= 0xB1) {
            object->colored_221 = 1;
        } else {
            object->colored_221 = 0;
        }
        object->value_100 = source->value_100;
        spin = config->value_58;
        if (route_chain_list_word(object, 0) != 0) {
            actor_route_animation(0, object, spin);
        }
        if (route_chain_list_word(object, 1) != 0) {
            route_object_refresh_chain_word(1, object);
        }
        object->flags_18 |= 0x1000;
        if (config->blend_50 == 1) {
            object->draw_176 = 0;
        } else {
            object->draw_176 = 3;
        }
        trail_particle_child_task_copy_placement(object, source);
        buffer = arena_allocate_counted_list0(1, object->segments_234 * 0x34);
        particle = arena_allocate_counted_list0(1, object->strand_count_206 * object->segments_234 * 0x34);
        object->draw_268 = GUEST(buffer);
        object->particles_264 = GUEST(particle);
        object->alpha_21c = 0xFF;
        if (!trail_particle_child_task_battle_scene()) {
            offset = object->position_24c;
            object->floor_1ec = ground_snap_point_surface_id(&offset);
            floor = offset.y;
        }
        spread = 1.8f * (f32)(100 - (config->spread_84 > 100 ? 100 : config->spread_84));
        for (n = 0; n < object->strand_count_206; n++) {
            s32 yaw;
            s32 pitch;

            strands->done_04 = 0;
            strands->count_08 = object->segments_234;
            strands->life_0c = (s16)config->life_7c +
                              (s16)(s32)((f32)(s16)config->life_range_80 *
                                         (3.0517578e-5f * (f32)game_rand()));
            strands->fade_10 = (s16)config->fade_78;
            if (strands->life_0c < 0) {
                strands->life_0c = 0;
            }
            if (strands->fade_10 > strands->life_0c) {
                strands->fade_10 = strands->life_0c - 1;
            }
            if (strands->fade_10 < 0) {
                strands->fade_10 = 0;
            }
            strands->age_14 = 0;
            strands->alpha_48 = 0xFF;
            yaw = 182.04445f * (spread * (3.0517578e-5f * (f32)game_rand()));
            pitch = 182.04445f * (360.0f * (3.0517578e-5f * (f32)game_rand()));
            direction.y = 0.0f;
            direction.x = 0.0f;
            direction.z = config->length_68 + config->length_range_6c * (3.0517578e-5f * (f32)game_rand());
            render_matrix_set_identity(matrix);
            render_matrix_rotate_zyx(matrix, object->rotation_20c.x, object->rotation_20c.y, object->rotation_20c.z);
            render_matrix_rotate_zyx(matrix, yaw, 0, pitch);
            render_matrix_transform_point(matrix, &direction, &strands->velocity_20);
            if (config->scale_90 != 0) {
                strands->velocity_20.x *= config->scale_94.x;
                strands->velocity_20.y *= config->scale_94.y;
                strands->velocity_20.z *= config->scale_94.z;
            }
            strands->lift_38 = 0.0f;
            for (segment = 0; segment < object->segments_234; segment++) {
                f32 size;

                if (config->spin_a0 <= 0.0f) {
                    size = 0.0f;
                } else {
                    size = config->spin_a0 - 1.0f;
                }
                size *= 3.0517578e-5f * (f32)game_rand();
                if (segment == 0) {
                    particle->rotation.x = config->rotation_a8[0];
                    particle->rotation.y = config->rotation_a8[1];
                    particle->rotation.z = config->rotation_a8[2];
                    if (config->random_rotation_a4 != 0) {
                        particle->rotation.x = 182.04445f * (360.0f * (3.0517578e-5f * (f32)game_rand()));
                        particle->rotation.y = 182.04445f * (360.0f * (3.0517578e-5f * (f32)game_rand()));
                        particle->rotation.z = 182.04445f * (360.0f * (3.0517578e-5f * (f32)game_rand()));
                    }
                    particle->value_30 = object->value_18c;
                    particle->scale.x = source->scale_50.x * (1.0f + size);
                    particle->scale.y = source->scale_50.y * (1.0f + size);
                    particle->scale.z = source->scale_50.z * (1.0f + size);
                    if (particle->scale.x < 0.0f) {
                        particle->scale.x = 0.0f;
                    }
                    if (particle->scale.y < 0.0f) {
                        particle->scale.y = 0.0f;
                    }
                    if (particle->scale.z < 0.0f) {
                        particle->scale.z = 0.0f;
                    }
                    particle->delay_24 = pair_table_second_word(frames, 0, anim_frames) + 1;
                    particle->frame_28 = 0;
                }
                if (trail_particle_child_task_plain(object)) {
                    strands->radius_1c = math_signed_sqrt((f32)fn_802629F0(particle->scale.x, 2.0) + (f32)fn_802629F0(particle->scale.y, 2.0));
                    strands->floor_18 = 0.5f * strands->radius_1c + floor;
                } else {
                    strands->radius_1c = model_extent_scaled(7, model_chunk_skip_known_header(HOST(object->handle_e4)), &particle->scale);
                    strands->floor_18 = floor + strands->radius_1c;
                }
                particle++;
            }
            strands++;
        }
        if (object->colored_221) {
            object->color_21e[0] = config->color_2c8[0];
            object->color_21e[1] = config->color_2c8[1];
            object->color_21e[2] = config->color_2c8[2];
            if (object->color_21e[0] == 0 && object->color_21e[1] == 0 && object->color_21e[2] == 0) {
                object->color_21e[0] = object->color_21e[1] = object->color_21e[2] = 0xFF;
            }
            object->color_20[0] = byte_offset_from_255_scaled(object->color_21e[0]);
            object->color_20[1] = byte_offset_from_255_scaled(object->color_21e[1]);
            object->color_20[2] = byte_offset_from_255_scaled(object->color_21e[2]);
        }
        source->children_232++;
        task->state_19 = 1;
        task->depth_20 = (TRAIL_PARTICLE_CHILD_TASK_CONFIG(object)->count_00 > 3 ? TRAIL_PARTICLE_CHILD_TASK_CONFIG(object)->value_10 : 0) == 0
                             ? -100.0f
                             : -300.0f;
        break;
    }
    case 1: {
        TrailParticleChildTaskContext *context = 0;

        draw = (TrailParticleChildTaskParticle *)HOST(object->draw_268);
        particles = (TrailParticleChildTaskParticle *)HOST(object->particles_264);
        strand = (TrailParticleChildTaskStrand *)HOST(object->strands_260);
        if (config->follow_44 <= -1) {
            trail_particle_child_task_copy_placement(object, source);
        }
        if (trail_particle_child_task_plain(object)) {
            /* Retail builds the context on this function's stack. A host stack address
             * has no guest address for the +0x25C slot, so it lives in the game heap
             * (MEM1) until the strands are drawn, as the stack frame does on the console.
             * A block kept across frames died with the scene: arena_free_all_list0 frees every
             * allocation on the arena list at a scene change, the next files loaded over
             * it, and the effect kept writing there. */
            context = arena_allocate_counted_list0(1, sizeof(*context));
            draw_context_init_default(context);
            context->value_24 = object->value_2c;
            effect_blend_mode_apply(context, config->texture_4c, out);
            object->context_25c = GUEST(context);
            draw_context_push(context);
        }
        for (i = 0; i < object->strand_count_206; i++) {
            count = 0;
            base = i * object->segments_234;
            first = &particles[base];

            if (strand->done_04 == 0) {
                if (strand->age_14 >= strand->life_0c) {
                    strand->count_08--;
                    if (strand->count_08 <= 0) {
                        strand->done_04 = 1;
                    } else {
                        TrailParticleChildTaskParticle *p = first;

                        strand->age_14++;
                        for (j = 0; j < strand->count_08; p++) {
                            count++;
                            if (!p->position.x && !p->position.y &&
                                !p->position.z) {
                                j = strand->count_08;
                            } else {
                                j++;
                            }
                        }
                        trail_particle_child_task_emit(object, first, draw, count);
                    }
                } else {
                    f32 decay;
                    f32 next_y;
                    f32 base_y;
                    f32 origin_y;

                    strand->age_14++;
                    for (j = strand->count_08 - 1; j >= 1; j--) {
                        particles[base + j] = particles[base + j - 1];
                    }
                    j = strand->life_0c + object->segments_234 - 1;
                    decay = effect_progress_curve(strand->age_14, j, 0x20101, 0.0f);
                    offset.x = strand->velocity_20.x * decay;
                    offset.y = strand->velocity_20.y * decay;
                    offset.z = strand->velocity_20.z * decay;
                    offset.y += strand->lift_38 * decay;
                    base_y = first->position.y;
                    origin_y = object->position_24c.y;
                    next_y = origin_y + (offset.y + base_y);
                    if (!trail_particle_child_task_battle_scene() && object->floor_1ec != -1 && next_y < strand->floor_18 &&
                        config->no_floor_8c == 0) {
                        f32 scale = origin_y + base_y - strand->floor_18;

                        scale /= fabs(offset.y);

                        offset.x *= scale;
                        offset.y *= scale;
                        offset.z *= scale;
                        strand->velocity_20.y *= -1.0f;
                        strand->lift_38 *= -1.0f;
                    }
                    strand->lift_38 -= config->gravity_88;
                    first->position.x += offset.x;
                    first->position.y += offset.y;
                    first->position.z += offset.z;
                    first->rotation.x += config->rotation_step_b4[0];
                    first->rotation.y += config->rotation_step_b4[1];
                    first->rotation.z += config->rotation_step_b4[2];
                    for (j = 0; j < strand->count_08;) {
                        count++;
                        if (!particles[base + j].position.x && !particles[base + j].position.y &&
                            !particles[base + j].position.z) {
                            j = strand->count_08;
                        } else {
                            j++;
                        }
                    }
                    trail_particle_child_task_emit(object, first, draw, count);
                }
                if (strand->done_04 == 0) {
                    if (anim_frames != 0) {
                        if (first->delay_24 == 0 && first->frame_28 < anim_frames) {
                            first->frame_28++;
                            if (first->frame_28 == anim_frames && config->loop_60 != 0) {
                                first->frame_28 = 0;
                            }
                            if (first->frame_28 < anim_frames) {
                                first->delay_24 = pair_table_second_word(frames, first->frame_28, anim_frames) - 1;
                            }
                        } else if (first->frame_28 != anim_frames) {
                            first->delay_24--;
                        }
                        if (first->frame_28 == anim_frames && first->frame_28 > 0) {
                            first->frame_28 = anim_frames - 1;
                        }
                    } else {
                        first->frame_28 = 0;
                    }
                    target = draw;
                    for (j = 0; j < count; j++) {
                        target->frame_28 = first->frame_28;
                        target->value_30 = first->value_30;
                        target->rotation = first->rotation;
                        target->scale = first->scale;
                        if ((source->relation_1d8 != 0 ? ((TrailParticleChildTaskRelation *)HOST(source->relation_1d8))->mode_1a0 : 1) == 0) {
                            object->radius_258 = strand->radius_1c;
                            object->fade_1c = byte_offset_from_255_scaled(strand->alpha_48);
                            effect_particle_draw(object, source, target);
                        }
                        first++;
                        target++;
                    }
                }
                j = strand->life_0c + object->segments_234 - 1;
                if (strand->age_14 + strand->fade_10 >= j) {
                    strand->alpha_48 = (255.0f / (f32)(strand->fade_10 + 1)) * (f32)(j - strand->age_14);
                }
            } else {
                done++;
            }
            if (done >= object->strand_count_206) {
                task->state_19 = 2;
            }
            strand++;
        }
        if (trail_particle_child_task_plain(object)) {
            draw_context_pop(0);
        }
        if (context != 0) {
            object->context_25c = 0;
            trail_particle_child_task_release(context);
        }
        break;
    }
    case 2:
        source->children_232--;
        if (source->children_232 == 0xFFFF) {
            source->children_232 = 0;
        }
        slot_list_clear_slot(HOST(source->particles_264), object->value_238);
    case 0xFF:
        particles = (TrailParticleChildTaskParticle *)HOST(object->particles_264);
        strands = (TrailParticleChildTaskStrand *)HOST(object->strands_260);

        if (object->draw_268 != 0) {
            trail_particle_child_task_release(HOST(object->draw_268));
        }
        if (strands != 0) {
            trail_particle_child_task_release(strands);
            trail_particle_child_task_release(particles);
        }
        object->draw_268 = 0;
        object->particles_264 = 0;
        object->strands_260 = 0;
        object->context_25c = 0;
        effect_task_clear_callback(task);
        break;
    }
}

/* --- 0x800A619C: spark trail child effect task --- */

/*
 * Departure from the decomp: the object
 * and its parent's object (0x270-byte actor payloads) keep their retail layout, so
 * their context record (+0x1C8), script state (+0x1D8) and per-kind slots (+0x25C
 * trail resource, +0x260 trails, +0x264 particle list) hold guest addresses (guest.h),
 * read through HOST(); so does the record's parameter list (+0x10, model_data.h). The
 * trails (0x80 bytes each from spark_trail_child_acquire) and the trail resource keep the decomp's
 * host views; the resource block is laid out by sizeof (resource, packet, positions,
 * colours) as its allocation already is, where the decomp placed the packet at +0x10
 * and the positions at +0x20, inside the host-sized resource and packet. The packet's
 * colours are built as bytes (alpha, red, green, blue) in retail and read back by
 * line_mesh_draw (through effect_submit_line_packet) as u32 words, so each is stored as the packed ARGB
 * word; as bytes on a little-endian host the alpha landed in blue. The task
 * header is the host SkiesTask (task.h): the decomp's `u8 pad_0C[0x0C]` after the
 * 8-byte parent pointer put the flags at host +0x1C; the pad is 0x8 bytes, keeping
 * flags, state, kind and depth at their retail +0x18..+0x20 and the object in slot 0
 * at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * "Packed color conversion and equality contracts"; Decision 0008 and Decision 0009
 * (task header and actor layout).
 *
 * Leaves when the parent is being killed or the task is told to stop. State 0
 * allocates the trail resource (packet, positions, colours) and sets the alpha, spread
 * and colour steps; state 6 launches every trail in a random direction from the
 * parent's placement; state 1 sets the render context by mode, moves each live trail's
 * head by its velocity and lift (bouncing off the floor outside battle), shifts its
 * points, fills the packet with positions and fading colours and draws it
 * (effect_submit_line_packet) while the parent's script allows, and when all trails are done
 * releases the parent's slot (state 3, then 2 when the parent restarts). State 2 frees
 * the parent's particle slot, 0xFF frees the buffers and the task.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

/* skies: retail writes a colour's bytes alpha, red, green, blue and line_mesh_draw reads
 * them as one word; the packet holds that word. */
static inline u32 trail_colour_word(TrailColour colour) {
    return (u32)colour.a << 24 | (u32)colour.r << 16 | (u32)colour.g << 8 | colour.b;
}

static inline s32 battle_scene(void)
{
    s32 scene = 0;

    if (party_route[1] >= 500 && party_route[1] < 600) {
        scene = 1;
    }
    scene = scene != 0;
    return scene;
}

static inline Config *object_config(SparkTrailChildTaskObject *object)
{
    return (Config *)HOST(((TrailParticleChildTaskHolder *)HOST(object->holder_1C8))->config_10);
}

static inline void copy_placement(SparkTrailChildTaskObject *object, SparkTrailChildTaskObject *source)
{
    object->position_24C = source->position_24C;
    object->rotation_20C = source->rotation_20C;
}

static inline void release(void *pointer)
{
    if (pointer != 0) {
        arena_free_list0(pointer);
    }
}

/*
 * spark_trail_child_task: the trail child effect task: a burst of trails thrown from the parent effect.
 *
 * Game: the spark trails of field and battle effects: trails launched in random directions,
 *   bouncing off the floor outside battle, fading as they go.
 * In: the task; its object and the parent's object (0x270-byte actor payloads): context
 *   record +0x1C8, script state +0x1D8, trail resource +0x25C, trails +0x260, particle list
 *   +0x264.
 * Out: nothing.
 * Side effects: allocates the trail resource (packet, positions, colours) and the trails;
 *   each frame moves them and draws the packet as lines (effect_submit_line_packet, then line_mesh_draw) with
 *   packed ARGB colours; releases the parent's slots and frees everything at the end.
 * Confirmed: read from code; found by the caller sweep of the line emitter line_mesh_draw in the
 *   fourth round of the colour hunt; the development notes.
 */
void spark_trail_child_task(Task *task)
{
    Trail *trail;
    s32 k;
    SparkTrailChildTaskObject *object;
    SparkTrailChildTaskObject *source;
    Task *parent;
    Trail *trails;
    TrailResource *resource;
    TrailPoint *points;
    TrailPoint *pool;
    s32 i;
    s32 done;
    Config *config;
    s32 count;
    s32 yaw;
    s32 pitch;
    f32 matrix2[4][4];
    f32 matrix[4][4];
    RenderContext context;
    Vec3f direction;
    Vec3f offset = {0.0f, 0.0f, 0.0f};

    done = 0;
    object = task->object_24;
    parent = task->parent_08;
    config = object_config(object);
    trails = (Trail *)HOST(object->trails_260);
    if (parent->flags_18 & 0x40) {
        task->state_19 = 0xFF;
    } else {
        source = parent->object_24;
    }
    if (task->flags_18 & 0x20) {
        task->state_19 = 0xFF;
    }

    switch (task->state_19) {
    case 0: {
        u8 *cursor;
        f32 step;
        u32 spread;
        u8 red;
        u32 green;
        u32 blue;

        task->kind_1B = 0xFB;
        cursor = arena_allocate_counted_list0(1, sizeof(TrailResource) + sizeof(TrailPacket) + (object->segments_234 + 1) * 12 + (object->segments_234 + 1) * 8);
        resource = (TrailResource *)cursor;
        resource->packet_00 = (TrailPacket *)(cursor + sizeof(TrailResource));
        cursor += sizeof(TrailResource) + sizeof(TrailPacket);
        resource->packet_00->positions_00 = (Vec3f *)cursor;
        cursor += (object->segments_234 + 1) * 12;
        resource->packet_00->colours_04 = (u32 *)cursor;
        cursor += (object->segments_234 + 1) * 8;
        resource->packet_00->extra_08 = cursor;
        if (config->mode_7C == 2 || config->mode_7C == 3) {
            object->alpha_21C = 0xFF;
        } else {
            object->alpha_21C = 0x80;
        }
        object->resource_25C = GUEST(resource);
        spread = config->spread_6C > 100 ? 100 : config->spread_6C;
        trails->spread_2C = 1.8f * (f32)(s32)(100 - spread);
        red = config->red_60;
        step = 1.0f / (f32)object->segments_234;
        trails->colour_30.r = red;
        green = config->green_64;
        trails->colour_30.g = green;
        blue = config->blue_68;
        trails->colour_30.b = blue;
        trails->colour_step_34[0] = red * step;
        trails->colour_step_34[1] = (u8)green * step;
        trails->colour_step_34[2] = (u8)blue * step;
        resource->type_08 = 0x62;
        task->state_19 = 6;
        task->depth_20 = (object_config(object)->kind_00 > 3 ? object_config(object)->value_10 : 0) == 0
                             ? -100.0f
                             : -300.0f;
        break;
    }
    case 6: {
        f32 length;
        f32 length_range;

        copy_placement(object, source);
        render_matrix_set_identity(matrix);
        render_matrix_rotate_zyx(matrix, object->rotation_20C.x, object->rotation_20C.y, object->rotation_20C.z);
        if (!battle_scene()) {
            offset = object->position_24C;
            object->floor_1EC = ((s32 (*)(Vec3f *))ground_snap_point_surface_id)(&offset);
            object->floor_258 = offset.y;
        }
        trail = trails;
        direction.x = direction.y = 0.0f;
        pool = arena_allocate_counted_list0(1, (object->segments_234 + 1) * object->trail_count_206 * sizeof(TrailPoint));
        length = config->length_4C;
        length_range = config->length_range_50;
        for (k = 0; k < object->trail_count_206; k++) {
            trail->points_00 = pool;
            pool += object->segments_234 + 1;
            trail->done_04 = 0;
            trail->count_08 = object->segments_234;
            trail->limit_0C = (s16)config->life_58 +
                              (s16)(s32)((f32)(s16)config->life_range_5C * (3.0517578e-5f * (f32)game_rand()));
            if (trail->limit_0C < 0) {
                trail->limit_0C = 0;
            }
            trail->frame_10 = 0;
            yaw = 182.04445f * (trails->spread_2C * (3.0517578e-5f * (f32)game_rand()));
            pitch = 182.04445f * (360.0f * (3.0517578e-5f * (f32)game_rand()));
            direction.z = length + length_range * (3.0517578e-5f * (f32)game_rand());
            render_matrix_copy(matrix2, matrix);
            render_matrix_rotate_zyx(matrix2, yaw, 0, pitch);
            render_matrix_transform_point(matrix2, &direction, &trail->velocity_1C);
            trail->lift_28 = 0.0f;
            trail++;
        }
        source->children_232++;
        task->state_19 = 1;
    }
    case 1:
        draw_context_init_default(&context);
        context.value_24 = object->value_2C;
        switch (config->mode_7C) {
        case 0:
            context.x_1C = 10;
            context.y_20 = 10;
            break;
        case 1:
            context.x_1C = 8;
            context.y_20 = 6;
            break;
        case 2:
            context.x_1C = 8;
            context.y_20 = 6;
            break;
        case 3:
            context.x_1C = 11;
            context.y_20 = 7;
            break;
        default:
            context.x_1C = 10;
            context.y_20 = 10;
            break;
        }
        draw_context_push(&context);
        resource = (TrailResource *)HOST(object->resource_25C);
        if (config->follow_44 <= -1) {
            copy_placement(object, source);
        }
        trail = trails;
        for (i = 0; i < object->trail_count_206; i++) {
            s32 j;

            count = 0;
            points = trail->points_00;
            if (trail->done_04 == 0) {
                if (trail->frame_10 >= trail->limit_0C) {
                    trail->count_08--;
                    if (trail->count_08 <= 1) {
                        trail->done_04 = 1;
                    } else {
                        for (j = 0; j < trail->count_08;) {
                            count++;
                            if (!points[j].position.x && !points[j].position.y && !points[j].position.z) {
                                j = trail->count_08;
                            } else {
                                j++;
                            }
                        }
                        if (count > 1) {
                            TrailPoint *point = points;
                            Vec3f *position = resource->packet_00->positions_00;
                            u32 *colour = resource->packet_00->colours_04;

                            for (j = 0; j < count; j++) {
                                TrailColour value;

                                position->x = point->position.x + object->position_24C.x;
                                position->y = point->position.y + object->position_24C.y;
                                position->z = point->position.z + object->position_24C.z;
                                if (j == count - 1) {
                                    if (config->mode_7C == 2 || config->mode_7C == 1) {
                                        value.r = trails->colour_step_34[0] * (f32)trail->count_08;
                                        value.g = trails->colour_step_34[1] * (f32)trail->count_08;
                                        value.b = trails->colour_step_34[2] * (f32)trail->count_08;
                                    } else {
                                        value.r = value.g = value.b = 0;
                                    }
                                    value.a = 0;
                                } else {
                                    value.a = object->alpha_21C;
                                    value.r = trails->colour_step_34[0] * (f32)trail->count_08;
                                    value.g = trails->colour_step_34[1] * (f32)trail->count_08;
                                    value.b = trails->colour_step_34[2] * (f32)trail->count_08;
                                }
                                *colour = trail_colour_word(value);
                                position++;
                                colour++;
                                point++;
                            }
                        }
                    }
                } else {
                    f32 decay;

                    trail->frame_10++;
                    for (j = trail->count_08 - 1; j >= 1; j--) {
                        s32 prev = j - 1;

                        points[j].position = points[prev].position;
                    }
                    decay = effect_progress_curve(trail->frame_10, trail->limit_0C, 0x30101, 0.0f);
                    offset.x = trail->velocity_1C.x * decay;
                    offset.y = trail->velocity_1C.y * decay;
                    offset.z = trail->velocity_1C.z * decay;
                    offset.y += trail->lift_28 * decay;
                    if (!battle_scene() && object->floor_1EC != -1) {
                        if (object->position_24C.y + (offset.y + points->position.y) < object->floor_258 &&
                            config->no_floor_80 == 0) {
                            f32 scale = points->position.y + object->position_24C.y - object->floor_258;

                            scale /= fabs(offset.y);

                            offset.x *= scale;
                            offset.y *= scale;
                            offset.z *= scale;
                            trail->velocity_1C.y *= -1.0f;
                            trail->lift_28 *= -1.0f;
                        }
                    }
                    trail->lift_28 -= config->gravity_70;
                    points->position.x += offset.x;
                    points->position.y += offset.y;
                    points->position.z += offset.z;
                    {
                        s32 n = trail->count_08;
                        TrailPoint *point = points;

                        for (j = 0; j < n; point++) {
                            count++;
                            if (point->position.x || point->position.y || point->position.z) {
                                j++;
                            } else {
                                j = n;
                            }
                        }
                    }
                    if (count > 1) {
                        TrailPoint *point = points;
                        Vec3f *position = resource->packet_00->positions_00;
                        u32 *colour = resource->packet_00->colours_04;

                        for (j = 0; j < count; j++) {
                            TrailColour value;

                            position->x = point->position.x + object->position_24C.x;
                            position->y = point->position.y + object->position_24C.y;
                            position->z = point->position.z + object->position_24C.z;
                            if (j == count - 1) {
                                if (config->mode_7C == 2 || config->mode_7C == 1) {
                                    value = trails->colour_30;
                                } else {
                                    value.r = value.g = value.b = 0;
                                }
                                value.a = 0;
                            } else {
                                value.a = object->alpha_21C;
                                value.r = trails->colour_30.r;
                                value.g = trails->colour_30.g;
                                value.b = trails->colour_30.b;
                            }
                            *colour = trail_colour_word(value);
                            position++;
                            colour++;
                            point++;
                        }
                    }
                }
                resource->packet_00->count_0C = count;
                resource->count_04 = count;
                resource->value_0C = 0;
                if (count > 1 && (source->relation_1D8 != 0 ? ((Relation *)HOST(source->relation_1D8))->mode_1A0 : 1) == 0) {
                    effect_submit_line_packet(resource->packet_00, resource->count_04, resource->type_08, 0x85000);
                }
            } else {
                done++;
            }
            if (done >= object->trail_count_206) {
                source->children_232--;
                if (source->children_232 == 0xFFFF) {
                    source->children_232 = 0;
                }
                if (trails->points_00 != 0) {
                    arena_free_list0(trails->points_00);
                    trails->points_00 = 0;
                }
                task->state_19 = 3;
            }
            trail++;
        }
        draw_context_pop(0);
        break;
    case 2:
        slot_list_clear_slot(HOST(source->particles_264), object->value_238);
    case 0xFF:
        release(HOST(object->resource_25C));
        if (trails != 0) {
            if (trails->points_00 != 0) {
                arena_free_list0(trails->points_00);
                trails->points_00 = 0;
            }
            release(trails);
        }
        object->particles_264 = 0;
        object->trails_260 = 0;
        object->resource_25C = 0;
        effect_task_clear_callback(task);
        break;
    case 0xFE:
        break;
    case 3:
    default:
        if (parent->state_19 == 1) {
            task->state_19 = 2;
        }
        break;
    }
}

/* --- 0x800A6F30: place one particle of a model effect --- */

#define MODEL_EFFECT_PLACE_PARTICLE_ENTRY(object) ((Entry *)HOST(((ModelEffectPlaceParticleContext *)HOST((object)->context_1C8))->entry_10))

/*
 * Departure from the decomp: the
 * particle and its source effect (0x270-byte actor payloads) keep their retail layout,
 * so their model (+0xE4), animation (+0xE8), texture list (+0x100) and context record
 * (+0x1C8) slots hold guest addresses (guest.h), read through HOST(); so does the
 * record's parameter list (+0x10, model_data.h). The work object (the source effect's
 * per-particle record) keeps the decomp's host view; its source task has the host
 * header (task.h), object in slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Places the particle on the source's position pushed back by the parameter distance
 * toward the camera, then applies the parameter motion, colour, fade-in/out, texture
 * frame, rotation and UV scroll windows for the work's frame (and the particle's own
 * animation on the direct path), and transforms the motion by the source's
 * orientation.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

/*
 * Initial values for this function's local vectors. The compiler addresses
 * them from the unit's shared .rodata base (particle_vector_constants), so the images of
 * the unit's other functions precede them.
 */

/* True unless the source effect is in handle mode 1 with a live handle. */
static inline s32 UsesDirectPath(ModelEffectPlaceParticleObject *object, Work *work)
{
    return MODEL_EFFECT_PLACE_PARTICLE_ENTRY(work->source_task_00->owner_24)->render_mode_48 == 0 ||
           (MODEL_EFFECT_PLACE_PARTICLE_ENTRY(work->source_task_00->owner_24)->render_mode_48 == 1 &&
            object->handle_0E4 == 0);
}

void model_effect_place_particle(ModelEffectPlaceParticleObject *object, Work *work)
{
    ModelEffectPlaceParticleConstants *constants = &particle_vector_constants;
    f32 matrix[0x10];
    Vec3f motion = constants->motion_9C;
    Vec3f origin;
    Vec3f delta;
    Vec3f scale = constants->scale_A8;
    TrailParticleChildTaskRotation rotation = constants->rotation_B4;
    TrailParticleChildTaskRotation angles;
    Vec3f anim_position;
    TrailParticleChildTaskRotation anim_rotation;
    Vec3f anim_scale;
    Vec3f transformed;
    s32 orientation_x;
    s32 orientation_y;
    s32 orientation_z;
    ModelEffectPlaceParticleObject *source;
    f32 distance;
    u32 start;
    u32 fade_start;
    u32 end;
    u32 count;
    s32 mode;
    u16 mode_x;
    u16 mode_y;

    source = work->source_task_00->owner_24;
    distance = MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->distance_90;
    if (distance < 0.0f) {
        distance *= -1.0f;
    }

    object->position_038.x = source->position_24C.x;
    object->position_038.y = source->position_24C.y;
    object->position_038.z = source->position_24C.z;
    orientation_x = source->orientation_20C.x;
    orientation_y = source->orientation_20C.y;
    orientation_z = source->orientation_20C.z;
    origin.x = camera_view[0];
    origin.y = camera_view[1];
    origin.z = camera_view[2];
    point_push_from_origin(&object->position_038, &origin, -distance);
    delta.x = origin.x - source->position_24C.x;
    delta.y = origin.y - source->position_24C.y;
    delta.z = origin.z - source->position_24C.z;

    if (UsesDirectPath(object, work) && object->animation_0E8 != 0) {
        anim_position = constants->anim_position_C0;
        anim_rotation = constants->anim_rotation_CC;
        anim_scale = constants->anim_scale_D8;
        motion_sample_first_node(HOST(object->animation_0E8), &anim_position, &anim_rotation, &anim_scale,
                    object->frame_18C);
        motion.x = anim_position.x;
        motion.y = anim_position.y;
        motion.z = anim_position.z;
        rotation.z = anim_rotation.z;
        scale.x = anim_scale.x;
        scale.y = anim_scale.y;
        scale.z = anim_scale.z;
    }

    start = MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->motion_start_70;
    end = MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->motion_end_74;
    if (work->frame_14 >= start && (work->frame_14 < end || end == 0)) {
        motion.x += MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->motion_step_94.x * (f32)(work->frame_14 - start + 1);
        motion.y += MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->motion_step_94.y * (f32)(work->frame_14 - start + 1);
        motion.z += MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->motion_step_94.z * (f32)(work->frame_14 - start + 1);
    } else if (work->frame_14 >= start && work->frame_14 >= end && end != 0) {
        motion.x += MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->motion_step_94.x * (f32)(end - start + 1);
        motion.y += MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->motion_step_94.y * (f32)(end - start + 1);
        motion.z += MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->motion_step_94.z * (f32)(end - start + 1);
    }

    start = MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->color_start_78;
    count = MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->color_span_7C + 1;
    if (work->frame_14 >= start && work->frame_14 < start + count) {
        object->color_050.x += MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->color_step_AC.x;
        object->color_050.y += MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->color_step_AC.y;
        object->color_050.z += MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->color_step_AC.z;
    }
    if (object->color_050.x < 0.0f) {
        object->color_050.x = 0.0f;
    }
    if (object->color_050.y < 0.0f) {
        object->color_050.y = 0.0f;
    }
    if (object->color_050.z < 0.0f) {
        object->color_050.z = 0.0f;
    }

    start = MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->color2_start_80;
    count = MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->color2_span_84 + 1;
    if (work->frame_14 >= start && work->frame_14 < start + count) {
        object->color_050.x += MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->color2_step_B8.x;
        object->color_050.y += MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->color2_step_B8.y;
        object->color_050.z += MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->color2_step_B8.z;
    }
    if (object->color_050.x < 0.0f) {
        object->color_050.x = 0.0f;
    }
    if (object->color_050.y < 0.0f) {
        object->color_050.y = 0.0f;
    }
    if (object->color_050.z < 0.0f) {
        object->color_050.z = 0.0f;
    }

    fade_start = MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->fade_in_start_60;
    count = MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->fade_in_span_64 + 1;
    if (work->frame_14 >= fade_start && work->frame_14 < fade_start + count) {
        object->scale_01C = -1.0f + 1.0f / (f32)count * (f32)(work->frame_14 - fade_start + 1);
    } else if (work->frame_14 < fade_start) {
        object->scale_01C = -1.0f;
    } else {
        object->scale_01C = 0.0f;
    }

    count = MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->fade_out_span_68 + 1;
    if (MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->fade_out_start_6C != 0 && work->frame_14 > MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->fade_out_start_6C) {
        object->scale_01C = -1.0f / (f32)count * (f32)(work->frame_14 - MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->fade_out_start_6C);
    }
    if (object->scale_01C < -1.0f) {
        object->scale_01C = -1.0f;
    }

    if (object->resource_100 != 0) {
        if (work->delay_18 == 0 && work->index_1C < work->count_0C) {
            work->index_1C++;
            if (work->index_1C == work->count_0C && work->loop_04 == 1) {
                work->index_1C = 0;
            }
            if (work->index_1C < work->count_0C) {
                work->delay_18 = ((u32 (*)(void *, s32, s32))pair_table_second_word)(work->table_10, work->index_1C, work->count_0C) - 1;
            }
        } else if (work->index_1C != work->count_0C) {
            work->delay_18--;
        }
        if (work->index_1C == work->count_0C && work->index_1C > 0) {
            work->index_1C = work->count_0C - 1;
        }
    }

    if (UsesDirectPath(object, work) || MODEL_EFFECT_PLACE_PARTICLE_ENTRY(work->source_task_00->owner_24)->transform_mode_54 == 1) {
        start = MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->rotation_start_88;
        end = MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->rotation_end_8C;
        if (work->frame_14 >= start && (work->frame_14 < end || end == 0)) {
            rotation.z += MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->rotation_step_A0.z * (work->frame_14 - start + 1);
        } else if (work->frame_14 >= start && work->frame_14 >= end && end != 0) {
            rotation.z += MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->rotation_step_A0.z * (end - start + 1);
        }
    } else if (MODEL_EFFECT_PLACE_PARTICLE_ENTRY(work->source_task_00->owner_24)->transform_mode_54 == 0) {
        start = MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->rotation_start_88;
        end = MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->rotation_end_8C;
        if (work->frame_14 >= start && (work->frame_14 < end || end == 0)) {
            count = work->frame_14 - start + 1;
            rotation.x = MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->rotation_step_A0.x * count;
            rotation.y = MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->rotation_step_A0.y * count;
            rotation.z = MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->rotation_step_A0.z * count;
        } else if (work->frame_14 >= start && work->frame_14 >= end && end != 0) {
            count = end - start + 1;
            rotation.x = MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->rotation_step_A0.x * count;
            rotation.y = MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->rotation_step_A0.y * count;
            rotation.z = MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->rotation_step_A0.z * count;
        }
    }

    mode = -1;
    mode_x = MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->mode_x_C4;
    mode_y = MODEL_EFFECT_PLACE_PARTICLE_ENTRY(source)->mode_y_C8;
    if (!UsesDirectPath(object, work)) {
        if (mode_x != 0 && mode_y != 0) {
            mode = 2;
        } else if (mode_x != 0) {
            mode = 0;
        } else if (mode_y != 0) {
            mode = 1;
        }
        if (mode != -1) {
            texcoord_clear_tree_flags(HOST(object->handle_0E4));
        }
        texcoord_translate_tree_forward(HOST(object->handle_0E4), mode_x, mode_y, mode);
    }

    transformed = constants->forward_E4;
    render_matrix_set_identity(matrix);
    direction_to_rotation(&delta, &angles);
    render_matrix_rotate_zyx(matrix, orientation_x, orientation_y, orientation_z);
    render_matrix_transform_point(matrix, &motion, &transformed);
    object->position_038.x += transformed.x;
    object->position_038.y += transformed.y;
    object->position_038.z += transformed.z;
    render_matrix_set_identity(matrix);
    render_matrix_rotate_zyx(matrix, rotation.x, rotation.y, rotation.z);
    matrix_rotation_angles_yxz(matrix, &object->rotation_044);
    object->scale_05C.x = scale.x;
    object->scale_05C.y = scale.y;
    object->scale_05C.z = scale.z;
}

/* --- 0x800A7860: place one particle of a geometry effect --- */

#define GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(object) ((GeometryConfig *)HOST(((Holder *)HOST((object)->holder))->entry))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the particle and its source effect (0x270-byte actor payloads) keep their retail
 * layout, so their model (+0xE4), texture list (+0x100) and context record (+0x1C8)
 * slots hold guest addresses (guest.h), read through HOST(); so does the record's
 * parameter list (+0x10, model_data.h). The state (the source effect's per-particle
 * record) keeps the decomp's host view; its source task has the host header (task.h),
 * object in slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Per-frame update of a geometry effect object that follows its source task's owner:
 * places it at the owner's origin pushed back by the configured distance, applies the
 * movement, scale, fade and rotation schedules, steps the frame animation and
 * transforms the movement into world space.
 */

/*
 * Returns records[index].duration. The definition takes (records, index);
 * retail passes the record count as a third argument (it is already in r5
 * from the preceding index < count test), like the accepted siblings
 * model_effect_place_particle and particle_burst_child_task.
 */

/*
 * Initial values for this function's local vectors. The compiler addresses
 * them from the unit's shared .rodata base (particle_vector_constants); the images of the
 * unit's later functions precede them, so pad_00 is a matching-only layout
 * declaration, as in the accepted twin model_effect_place_particle
 * (+0x9C) and putmodel_ex_step_pose. This unit does not own that data.
 */

/*
 * Per-frame update of a geometry effect object that follows its source task's
 * owner: places it at the owner's origin pushed back by the configured
 * distance, applies the movement, scale, fade and rotation schedules, steps the
 * frame animation and transforms the movement into world space.
 */
void geometry_effect_place_particle(GeometryEffectPlaceParticleObject *object, State *state) {
    GeometryEffectPlaceParticleConstants *constants = &(*(GeometryEffectPlaceParticleConstants *)&particle_vector_constants);
    Vec3f movement = constants->movement_78;
    Vec3f origin;
    Vec3f difference;
    TrailParticleChildTaskRotation rotation = constants->rotation_84;
    TrailParticleChildTaskRotation direction;
    s32 x, y, z;
    GeometryEffectPlaceParticleObject *source;
    f32 distance;
    u8 matrix[0x40];
    source = state->task->owner;
    distance = GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->distance;
    if (distance < 0.0f) distance *= -1.0f;
    object->position.x = source->origin.x;
    object->position.y = source->origin.y;
    object->position.z = source->origin.z;
    x = source->orientation.x;
    y = source->orientation.y;
    z = source->orientation.z;
    origin.x = (*(Vec3f *)&camera_view).x;
    origin.y = (*(Vec3f *)&camera_view).y;
    origin.z = (*(Vec3f *)&camera_view).z;
    point_push_from_origin(&object->position, &origin, -distance);
    difference.x = origin.x - source->origin.x;
    difference.y = origin.y - source->origin.y;
    difference.z = origin.z - source->origin.z;
    {
        u32 tick = state->tick;
        u32 start = GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->move_start;
        u32 end = GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->move_end;
        if (tick >= start && (tick < end || end == 0)) {
            movement.x = GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->movement.x * (f32)(state->tick - start + 1);
            movement.y = GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->movement.y * (f32)(state->tick - start + 1);
            movement.z = GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->movement.z * (f32)(state->tick - start + 1);
        } else if (tick >= start && tick >= end && end != 0) {
            movement.x = GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->movement.x * (f32)(end - start + 1);
            movement.y = GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->movement.y * (f32)(end - start + 1);
            movement.z = GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->movement.z * (f32)(end - start + 1);
        }
    }
    {
    u32 start = GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->scale_start;
    u32 duration = GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->scale_length + 1;
    if (state->tick >= start && state->tick < start + duration) {
        object->scale.x += GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->scale_delta.x;
        object->scale.y += GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->scale_delta.y;
        object->scale.z += GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->scale_delta.z;
    }
    }
    if (object->scale.x < 0.0f) object->scale.x = 0.0f;
    if (object->scale.y < 0.0f) object->scale.y = 0.0f;
    if (object->scale.z < 0.0f) object->scale.z = 0.0f;
    {
    u32 start = GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->scale2_start;
    u32 duration = GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->scale2_length + 1;
    if (state->tick >= start && state->tick < start + duration) {
        object->scale.x += GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->scale2_delta.x;
        object->scale.y += GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->scale2_delta.y;
        object->scale.z += GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->scale2_delta.z;
    }
    }
    if (object->scale.x < 0.0f) object->scale.x = 0.0f;
    if (object->scale.y < 0.0f) object->scale.y = 0.0f;
    if (object->scale.z < 0.0f) object->scale.z = 0.0f;
    {
        u32 tick = state->tick;
        u32 duration = GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->fade_length + 1;
        u32 start = GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->fade_start;
        if (tick >= start && tick < start + duration) {
            object->opacity = (1.0f / (f32)duration) * (f32)(tick - start + 1) + -1.0f;
        } else if (tick < start) {
            object->opacity = -1.0f;
        } else {
            object->opacity = 0.0f;
        }
    }
    {
        u32 duration = GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->fade_out_length + 1;
        u32 end = GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->fade_end;
        if (state->tick > end) {
            object->opacity = (-1.0f / (f32)duration) * (f32)(state->tick - end);
        }
    }
    if (object->resource != 0) {
        if (state->remaining == 0 && state->index < state->count) {
            state->index++;
            if (state->index == state->count && state->repeat == 1) state->index = 0;
            if (state->index < state->count) {
                state->remaining = pair_table_second_word(state->records, state->index, state->count) - 1;
            }
        } else if (state->index != state->count) {
            state->remaining--;
        }
        if (state->index == state->count && state->index > 0) state->index = state->count - 1;
    }
    {
        u32 render_mode = GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(state->task->owner)->render_mode;
        s32 render_path = render_mode == 0 || (render_mode == 1 && object->handle == 0);
        if (render_path || GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(state->task->owner)->transform_mode == 1) {
            u32 tick = state->tick;
            u32 start = GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->rotate_start;
            u32 end = GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->rotate_end;
            if (tick >= start && (tick < end || end == 0)) {
                rotation.z = (s32)(182.04445f * (f32)GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->rotation.z) * (tick - start + 1);
            } else if (tick >= start && tick >= end && end != 0) {
                rotation.z = (s32)(182.04445f * (f32)GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->rotation.z) * (end - start + 1);
            }
        } else if (GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(state->task->owner)->transform_mode == 0) {
            u32 tick = state->tick;
            u32 start = GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->rotate_start;
            u32 end = GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->rotate_end;
            if (tick >= start && (tick < end || end == 0)) {
                rotation.x = (s32)(182.04445f * (f32)GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->rotation.x) * (tick - start + 1);
                rotation.y = (s32)(182.04445f * (f32)GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->rotation.y) * (tick - start + 1);
                rotation.z = (s32)(182.04445f * (f32)GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->rotation.z) * (tick - start + 1);
            } else if (tick >= start && tick >= end && end != 0) {
                rotation.x = (s32)(182.04445f * (f32)GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->rotation.x) * (end - start + 1);
                rotation.y = (s32)(182.04445f * (f32)GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->rotation.y) * (end - start + 1);
                rotation.z = (s32)(182.04445f * (f32)GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->rotation.z) * (end - start + 1);
            }
        }
        render_path = render_mode == 0 || (render_mode == 1 && object->handle == 0);
        if (!render_path) {
            s32 mode = -1;
            u16 first = GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->first;
            u16 second = GEOMETRY_EFFECT_PLACE_PARTICLE_ENTRY(source)->second;
            if (first != 0 && second != 0) mode = 2;
            else if (first != 0) mode = 0;
            else if (second != 0) mode = 1;
            if (mode != -1) texcoord_translate_tree_forward(HOST(object->handle), (s16)first, (s16)second, mode);
        }
    }
    {
        Vec3f translated = constants->translated_90;
        render_matrix_set_identity(matrix);
        direction_to_rotation(&difference, &direction);
        render_matrix_rotate_zyx(matrix, x, y, z);
        render_matrix_transform_point(matrix, &movement, &translated);
        object->position.x += translated.x;
        object->position.y += translated.y;
        object->position.z += translated.z;
    }
    object->angles.x = rotation.x;
    object->angles.y = rotation.y;
    object->angles.z = rotation.z;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800A816C: particle effect task --- */

#define PARTICLE_EFFECT_TASK_ENTRY(object) ((ParticleEffectTaskEntry *)HOST(((ModelEffectPlaceParticleContext *)HOST((object)->context_1C8))->entry_10))

#define RESOURCE_0E8(object) ((ParticleEffectTaskResource *)HOST((object)->resource_0E8))

#define PARTICLE_EFFECT_TASK_TEXTURES(object) ((ParticleEffectTaskResource *)HOST((object)->resource_100))

/*
 * Departure from the decomp: the particle and its source effect (0x270-byte actor payloads) keep their retail
 * layout, so their model (+0xE4), animation (+0xE8), texture list (+0x100), context
 * record (+0x1C8), script state (+0x1D8) and per-kind slots (+0x25C, +0x260 work,
 * +0x264 particle list) hold guest addresses (guest.h), read through HOST(); so does
 * the record's parameter list (+0x10, model_data.h). A texture list is {entries,
 * count} in retail words and its entries are retail words, so the word tested at entry
 * +0x08 is 32-bit. The work record keeps the decomp's host view (it caches the texture
 * list as a host pointer). The sprite parameters for effect_sprite_draw_facing keep its host view,
 * whose texture list pointer is at host +0x20: they are allocated at their host size,
 * where the decomp allocated retail's 0x20 bytes and wrote 8 bytes past the block.
 * pair_table_first_word returns the entry's first word through a `void *`; its low 32 bits are
 * taken as the value. The task header is the host SkiesTask (task.h): the decomp's `u8
 * pad_0C[0x0C]` after the 8-byte parent pointer put the flags at host +0x1C; the pad
 * is 0x8 bytes, keeping flags, state, timer and depth at their retail +0x18..+0x20 and
 * the object in slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Leaves when the parent is being killed or the task is told to stop. State 0 takes
 * the texture list (cached in the work), the source's colour and the first motions,
 * the draw mode and depth; state 1 places the particle (model_effect_place_particle), keeps its depth,
 * and while the source's script allows draws it as a scrolling sprite (effect_sprite_draw_facing) or
 * as a model (effect_object_draw_offset), counts its frames and drives the play/rewind state
 * (+0x21D) of its animation, mirroring the frame into the source's script target.
 * State 2 releases the source's slot; 0xFF releases the texture list and the work and
 * frees the task.
 */

/*
 * particle_effect_task: per-frame task of a model or sprite particle of an effect.
 *
 * Game: the pieces of field effects, such as the opening explosion's fireball (frames 4270 to
 *   4320), drawn as scrolling sprites or models each frame.
 * In: task (slot 0 is the particle actor; its parent is the source effect, whose script state
 *   gates drawing).
 * Out: nothing.
 * Side effects: state 0 caches the texture list, colour and motions; state 1 places the particle
 *   (model_effect_place_particle), draws it (effect_sprite_draw_facing or effect_object_draw_offset), counts frames and drives its animation's
 *   play/rewind state (+0x21D), mirroring the frame into the source's script target; state 2
 *   releases the source's slot; 0xFF frees the work and the task.
 * Confirmed: compared with Dolphin: the effect tasks' per-frame state here agreed exactly once
 *   the port's frame N was matched to Dolphin's N+1.
 */
void particle_effect_task(ParticleEffectTaskTask *task)
{
    ParticleEffectTaskObject *object = task->owner_24;
    ParticleEffectTaskWork *work = (ParticleEffectTaskWork *)HOST(object->work_260);

    if ((task->node_08->flags_18 & 0x40) != 0) {
        task->state_19 = 0xFF;
    }
    if ((task->flags_18 & 0x20) != 0) {
        task->state_19 = 0xFF;
    }

    switch (task->state_19) {
    case 0:
        task->timer_1B = 0xFB;
        if (work->cached_08 != 0) {
            object->resource_100 = GUEST(work->cached_08);
        } else {
            object->resource_100 = GUEST(object_texture_list(object));
            work->cached_08 = PARTICLE_EFFECT_TASK_TEXTURES(object);
        }
        if (object->resource_100 != 0) {
            texture_cache_register_list(PARTICLE_EFFECT_TASK_TEXTURES(object));
        }
        object->vector_050.x = work->source_task_00->owner_24->vector_050.x;
        object->vector_050.y = work->source_task_00->owner_24->vector_050.y;
        object->vector_050.z = work->source_task_00->owner_24->vector_050.z;
        object->vector_044.x = object->vector_044.y = object->vector_044.z = 0;
        object->angle_x_208 = object->angle_y_20A = 0;
        object->flags_018 |= 0x1000;
        effect_motion_start(object, 0, PARTICLE_EFFECT_TASK_ENTRY(work->source_task_00->owner_24)->speed_D0);
        effect_chunk_select(object, 1);
        object->flags_176 &= 0xFF00;
        if (PARTICLE_EFFECT_TASK_ENTRY(work->source_task_00->owner_24)->flag_50 == 0) {
            object->flags_176 |= 3;
        }
        if (PARTICLE_EFFECT_TASK_ENTRY(work->source_task_00->owner_24)->mode_4C != 0) {
            object->field_030 = 8;
            object->field_034 = 10;
        }
        {
            s32 value =
                PARTICLE_EFFECT_TASK_ENTRY(object)->kind_00 > 3 ? PARTICLE_EFFECT_TASK_ENTRY(object)->value_10 : 0;
            if (value >= 0) {
                task->projected_20 = -10000.0f + (f32)value;
            }
        }
        task->state_19 = 1;
        /* fall through */
    case 1:
        if (work->source_task_00->state_19 == 1) {
            task->state_19 = 2;
        }
        model_effect_place_particle(object, work);
        if ((PARTICLE_EFFECT_TASK_ENTRY(object)->kind_00 > 3 ? PARTICLE_EFFECT_TASK_ENTRY(object)->value_10 : 0) == 0) {
            Vec3f projected;
            render_matrix_transform_point(0, &object->vector_038, &projected);
            task->projected_20 = -200.0f + projected.z;
        }
        if ((work->source_task_00->owner_24->payload_1D8 != 0
                 ? (s32)((ParticleEffectTaskPayload *)HOST(work->source_task_00->owner_24->payload_1D8))->active_1A0
                 : 1) == 0) {
            s32 render_path = PARTICLE_EFFECT_TASK_ENTRY(work->source_task_00->owner_24)->render_mode_48 == 0 ||
                              (PARTICLE_EFFECT_TASK_ENTRY(work->source_task_00->owner_24)->render_mode_48 == 1 &&
                               object->handle_0E4 == 0);
            if (render_path) {
                if (object->resource_100 != 0) {
                    ParticleEffectTaskRenderParams *render;
                    RenderContext context;

                    object->angle_x_208 +=
                        (s16)PARTICLE_EFFECT_TASK_ENTRY(work->source_task_00->owner_24)->delta_x_C4;
                    object->angle_y_20A +=
                        (s16)PARTICLE_EFFECT_TASK_ENTRY(work->source_task_00->owner_24)->delta_y_C8;
                    if (object->angle_x_208 < -255)
                        object->angle_x_208 += 510;
                    if (object->angle_x_208 > 255)
                        object->angle_x_208 -= 510;
                    if (object->angle_y_20A < -255)
                        object->angle_y_20A += 510;
                    if (object->angle_y_20A > 255)
                        object->angle_y_20A -= 510;

                    render = arena_allocate_counted_list0(1, sizeof(ParticleEffectTaskRenderParams));
                    render->x_00 = object->vector_050.x;
                    render->y_04 = object->vector_050.y;
                    if (0.0f != object->scale_x_05C)
                        render->x_00 *= object->scale_x_05C;
                    if (0.0f != object->scale_y_060)
                        render->y_04 *= object->scale_y_060;
                    render->angle_x_18 = object->angle_x_208;
                    render->angle_y_1A = object->angle_y_20A;
                    if (work->table_10 != 0) {
                        render->table_value_08 =
                            (u16)(u32)(__UINTPTR_TYPE__)pair_table_first_word(work->table_10, work->index_1C, work->count_0C);
                    } else {
                        render->table_value_08 = 0;
                    }
                    render->intensity_14 = (u8)(255.0f * (1.0f + object->scale_01C));
                    render->mode_0C = 0;
                    render->flag_10 = 0;
                    render->resource_1C = PARTICLE_EFFECT_TASK_TEXTURES(object);
                    draw_context_init_default(&context);
                    if (PARTICLE_EFFECT_TASK_ENTRY(work->source_task_00->owner_24)->mode_4C != 0) {
                        context.x_1C = 8;
                        context.y_20 = 10;
                    }
                    context.value_24 = object->context_value_02C;
                    draw_context_push(&context);
                    render_set_clamped_wrap(0);
                    if ((PARTICLE_EFFECT_TASK_ENTRY(object)->flags_18 & 0x80000) != 0) {
                        ((void (*)(ParticleEffectTaskRenderParams *, Vec3f *, u32, Vec3f *, int, s32))effect_sprite_draw_facing)(render, &object->vector_038, (u32)object->vector_044.z,
                                    &object->vector_050, object->flags_176, 1);
                    } else {
                        ((void (*)(ParticleEffectTaskRenderParams *, Vec3f *, u32, Vec3f *, int, s32))effect_sprite_draw_facing)(render, &object->vector_038, (u32)object->vector_044.z,
                                    &object->vector_050, object->flags_176, 0);
                    }

                    if (object->resource_0E8 != 0) {
                        object->frame_18C += object->step_190;
                        if (0.0f > object->step_190) {
                            if (0.0f > object->frame_18C) {
                                object->done_198 = 1;
                                object->frame_18C = (f32)RESOURCE_0E8(object)->count_04 - 1.0f;
                            }
                        } else if (object->frame_18C > (f32)RESOURCE_0E8(object)->count_04 - 1.0f) {
                            object->done_198 = 1;
                            object->frame_18C = 0.0f;
                        }
                    }
                    draw_context_pop(0);
                    if (render != 0)
                        arena_free_list0(render);
                }
            } else {
                s32 saved_x;
                s32 saved_y;
                s32 saved_z;
                s32 saved_global;
                u32 resource;
                u8 matrix[0x40];

                if (PARTICLE_EFFECT_TASK_ENTRY(work->source_task_00->owner_24)->transform_54 == 1) {
                    render_matrix_set_identity(matrix);
                    camera_angles_copy_masked(&object->vector_038, &object->vector_044, 3);
                }
                if (object->resource_100 != 0) {
                    render_texture_select_list(PARTICLE_EFFECT_TASK_TEXTURES(object));
                    if (work->table_10 != 0) {
                        render_texture_bind_current_list(pair_table_first_word(work->table_10, work->index_1C, work->count_0C));
                    } else {
                        render_texture_bind_current_list(0);
                    }
                }
                saved_x = object->vector_044.x;
                saved_y = object->vector_044.y;
                saved_z = object->vector_044.z;
                render_matrix_set_identity(matrix);
                if (PARTICLE_EFFECT_TASK_ENTRY(work->source_task_00->owner_24)->transform_54 == 0)
                    render_matrix_rotate_zyx(matrix, work->source_task_00->owner_24->vector_20C.x,
                                work->source_task_00->owner_24->vector_20C.y,
                                work->source_task_00->owner_24->vector_20C.z);
                render_matrix_rotate_yxz(matrix, object->vector_044.x, object->vector_044.y, object->vector_044.z);
                matrix_rotation_angles_yxz(matrix, &object->vector_044);
                saved_global = object_draw_cull_off;
                object_draw_cull_off = 1;
                if (object->resource_100 != 0) {
                    resource = PARTICLE_EFFECT_TASK_TEXTURES(object)->count_04;
                } else {
                    resource = 0;
                }
                if (work->table_10 != 0) {
                    effect_object_draw_offset(object, (s32)(__UINTPTR_TYPE__)pair_table_first_word(work->table_10, work->index_1C, work->count_0C),
                                resource);
                } else {
                    effect_object_draw_offset(object, 0, resource);
                }
                object_draw_cull_off = saved_global;
                object->vector_044.x = saved_x;
                object->vector_044.y = saved_y;
                object->vector_044.z = saved_z;
            }
        }
        if (work->frame_14 > PARTICLE_EFFECT_TASK_ENTRY(work->source_task_00->owner_24)->frame_limit_6C &&
            -1.0f == object->scale_01C) {
            task->state_19 = 2;
        } else {
            work->frame_14++;
        }
        if (PARTICLE_EFFECT_TASK_ENTRY(work->source_task_00->owner_24)->animation_gate_58 == 0 &&
            object->resource_0E8 != 0 && object->state_21D != 3) {
            if (object->state_21D == 1)
                object->frame_18C = 0.0f;
            else if (object->state_21D == 2)
                object->frame_18C = (f32)RESOURCE_0E8(object)->count_04 - 1.0f;
            if (0.0f < object->step_190) {
                if (object->frame_18C >= (f32)RESOURCE_0E8(object)->count_04 - 1.001f) {
                    object->step_190 = 0.0f;
                    object->state_21D = 3;
                } else if (object->frame_18C + object->step_190 >
                           (f32)RESOURCE_0E8(object)->count_04 - 1.0f) {
                    object->state_21D = 2;
                }
            } else if (object->frame_18C < __fabs(object->step_190)) {
                if (0.0f != object->frame_18C)
                    object->state_21D = 1;
                else {
                    object->step_190 = 0.0f;
                    object->state_21D = 3;
                }
            } else if (object->frame_18C + object->step_190 < 0.0f) {
                object->state_21D = 1;
            }
        }
        {
            ParticleEffectTaskObject *peer = actor_script_target(work->source_task_00->owner_24);
            peer->frame_18C = object->frame_18C;
            peer->step_190 = object->step_190;
            peer->value_19C = object->value_19C;
            peer->done_198 = object->done_198;
        }
        break;
    case 2:
        work->source_task_00->owner_24->refs_232--;
        if (work->source_task_00->owner_24->refs_232 == 0xFFFF)
            work->source_task_00->owner_24->refs_232 = 0;
        slot_list_clear_slot(HOST(work->source_task_00->owner_24->list_264), object->field_238);
        /* fall through */
    case 0xFF:
        if (object->resource_100 != 0 && ((ResourceData *)HOST(PARTICLE_EFFECT_TASK_TEXTURES(object)->inner_00))->data_08 != 0) {
            texture_cache_release_list(PARTICLE_EFFECT_TASK_TEXTURES(object), 0);
        }
        if (work != 0)
            arena_free_list0(work);
        object->list_264 = 0;
        object->work_260 = 0;
        object->parent_task_25C = 0;
        effect_task_clear_callback(task);
        break;
    case 254: /* no update in this state */
    default:
        break;
    }
}

/* --- 0x800A8A80: geometry particle child effect task --- */

#define GEOMETRY_PARTICLE_CHILD_TASK_TEXTURES(o) ((GeometryParticleChildTaskResource *)HOST((o)->resource))

/*
 * Departure from the decomp: the
 * particle and its source effect (0x270-byte actor payloads) keep their retail layout,
 * so their model (+0xE4), texture list (+0x100), context record (+0x1C8), script state
 * (+0x1D8) and per-kind slots (+0x25C, +0x260 storage, +0x264 children) hold guest
 * addresses (guest.h), read through HOST(); so does the record's parameter list
 * (+0x10, model_data.h). A texture list is {entries, count} in retail words: the count
 * goes to route_object_draw_animated_model (and on to route_object_draw_animated) in its pointer-typed parameter as retail
 * passed it, and the word tested at entry +0x08 is 32-bit. The storage record keeps
 * the decomp's host view (it caches the texture list as a host pointer). The sprite
 * parameters for effect_sprite_draw_facing keep its host view, whose texture list pointer is at host
 * +0x20: they are allocated at their host size, where the decomp allocated retail's
 * 0x20 bytes and wrote 8 bytes past the block. pair_table_first_word returns the entry's first
 * word through a `void *`; its low 32 bits are taken as the index. The task header is
 * the host SkiesTask (task.h): the decomp's `u8 gap_C[12]` after the 8-byte parent
 * pointer put the flags at host +0x1C; the gap is 8 bytes, keeping flags, state and
 * type at their retail +0x18..+0x1B and the object in slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Leaves when the parent is being killed or the task is told to stop. State 0 takes
 * the texture list (cached in the storage), the parameter scale and draw mode; state 1
 * places the particle (geometry_effect_place_particle) and draws it as a sized sprite (effect_sprite_draw_facing) or as
 * a model (route_object_draw_animated_model) while the source's script allows, counting frames until the
 * parameter limit with the particle faded out. State 2 releases the source's slot;
 * 0xFF releases the texture list and the storage and frees the task.
 */

static inline Input *input(Storage *s)
{
    return (Input *)HOST(((Mid *)HOST(s->source->owner->mid))->input);
}
static inline s32 unavailable(Owner *o)
{
    return o->payload ? *(s32 *)((u8 *)HOST(o->payload) + 0x1A0) : 1;
}
static inline void attach(Owner *o, Storage *s)
{
    if (s->resource)
        o->resource = GUEST(s->resource);
    else {
        o->resource = GUEST(((GeometryParticleChildTaskResource * (*)(Owner *))object_texture_list)(o));
        s->resource = GEOMETRY_PARTICLE_CHILD_TASK_TEXTURES(o);
    }
    if (o->resource)
        texture_cache_register_list(GEOMETRY_PARTICLE_CHILD_TASK_TEXTURES(o));
}
static inline void place(Owner *o, Storage *s, f32 *matrix)
{
    s32 angle;
    s32 z;
    s32 y;
    s32 x;
    if (input(s)->mode30 == 1) {
        render_matrix_set_identity(matrix);
        angle = o->rotation[2];
        camera_angles_copy_masked(o->position, o->rotation, 3);
        o->rotation[2] = angle;
        render_matrix_rotate_yxz(matrix, o->rotation[0], o->rotation[1], o->rotation[2]);
        ((void (*)(void *, s32 *))matrix_rotation_angles_zyx)(matrix, o->rotation);
    }
    if (o->resource) {
        render_texture_select_list(GEOMETRY_PARTICLE_CHILD_TASK_TEXTURES(o));
        if (s->table)
            render_texture_bind_current_list(pair_table_first_word(s->table, s->index, s->count));
        else
            render_texture_bind_current_list(0);
    }
    x = o->rotation[0];
    y = o->rotation[1];
    z = o->rotation[2];
    render_matrix_set_identity(matrix);
    if (input(s)->mode30 == 0)
        render_matrix_rotate_zyx(matrix, s->source->owner->rotation2[0], s->source->owner->rotation2[1],
                    s->source->owner->rotation2[2]);
    render_matrix_rotate_zyx(matrix, o->rotation[0], o->rotation[1], o->rotation[2]);
    ((void (*)(void *, s32 *))matrix_rotation_angles_zyx)(matrix, o->rotation);
    if (!unavailable(s->source->owner)) {
        if (s->table) {
            void *v = pair_table_first_word(s->table, s->index, s->count);
            route_object_draw_animated_model(o, v, (void *)(__UINTPTR_TYPE__)GEOMETRY_PARTICLE_CHILD_TASK_TEXTURES(o)->payload);
        } else
            route_object_draw_animated_model(o, 0, (void *)(__UINTPTR_TYPE__)GEOMETRY_PARTICLE_CHILD_TASK_TEXTURES(o)->payload);
    }
    o->rotation[0] = x;
    o->rotation[1] = y;
    o->rotation[2] = z;
}
void geometry_particle_child_task(GeometryParticleChildTaskTask *self)
{
    Owner *o = self->owner;
    Storage *s = (Storage *)HOST(o->storage);
    if (self->parent->flags & 0x40)
        self->state = 255;
    if (self->flags & 0x20)
        self->state = 255;
    switch ((s32)self->state) {
    case 0:
        self->type = 251;
        if (s->resource)
            attach(o, s);
        o->scale[0] = input(s)->scale[0];
        o->scale[1] = input(s)->scale[1];
        o->scale[2] = input(s)->scale[2];
        o->rotation[0] = o->rotation[1] = o->rotation[2] = 0;
        if (input(s)->mode2c == 1)
            o->mode = 0;
        else
            o->mode = 1;
        if (input(s)->mode28 == 1) {
            o->blend[0] = 8;
            o->blend[1] = 10;
        }
        self->state = 1;
    case 1: {
        u32 context[10];
        f32 matrix[16];
        s32 render;
        geometry_effect_place_particle(o, s);
        render = input(s)->mode24 == 0 || (input(s)->mode24 == 1 && o->object == 0);
        if (render) {
            if (o->resource && !unavailable(s->source->owner)) {
                Render *r;
                u16 width;
                u16 height;
                u16 w;
                u16 h;
                w = input(s)->width;
                h = input(s)->height;
                width = w * s->frame;
                height = h * s->frame;
                r = arena_allocate_counted_list0(1, sizeof(Render));
                r->x = s->scale[0] * o->scale[0];
                r->y = s->scale[1] * o->scale[1];
                r->width = width;
                r->height = height;
                if (s->table)
                    r->index = (u32)(__UINTPTR_TYPE__)pair_table_first_word(s->table, s->index, s->count);
                else
                    r->index = 0;
                r->alpha = (s32)(255.0f * (1.0f + o->alpha));
                r->a = 0;
                r->b = 0;
                r->resource = GEOMETRY_PARTICLE_CHILD_TASK_TEXTURES(o);
                draw_context_init_default(context);
                if (input(s)->mode28 == 1) {
                    context[7] = 8;
                    context[8] = 10;
                }
                context[9] = o->context_value;
                draw_context_push(context);
                effect_sprite_draw_facing(r, o->position, o->rotation[2], o->scale, 0, 0);
                draw_context_pop(0);
                if (r)
                    arena_free_list0(r);
            }
        } else {
            place(o, s, matrix);
        }
        if (s->frame > input(s)->limit && -1.0f == o->alpha)
            self->state = 2;
        else
            s->frame++;
        break;
    }
    case 2:
        s->source->owner->count--;
        if (s->source->owner->count == 65535)
            s->source->owner->count = 0;
    case 255:
        if (o->resource && *(u32 *)((u8 *)HOST(GEOMETRY_PARTICLE_CHILD_TASK_TEXTURES(o)->data) + 8))
            texture_cache_release_list(GEOMETRY_PARTICLE_CHILD_TASK_TEXTURES(o), 0);
        if (s)
            arena_free_list0(s);
        o->children = 0;
        o->storage = 0;
        o->aux = 0;
        effect_task_clear_callback(self);
        break;
    case 254:
    default:
        break;
    }
}

/* --- 0x800A8FE0: eff_smoke2 child particle task --- */

#define SMOKE2_CHILD_PARTICLE_TASK_TEXTURES(object) ((Smoke2ChildParticleTaskModelRef *)HOST((object)->model_100))

#define REFERENCE(work) (*(u16 *)HOST((work)->reference_00))

#define FRAMES(work) HOST((work)->frames_64)

/*
 * Departure from the decomp: the
 * particle and its parent's object (0x270-byte actor payloads) keep their retail
 * layout, so their model (+0xE4), texture list (+0x100), input record (+0x1C8, the
 * field record's shape), script state (+0x1D8) and per-kind slots (+0x260 spawn
 * record, +0x264 particle list) hold guest addresses (guest.h), read through HOST();
 * +0x25C (the emitter task) and the particle's +0x264 are only cleared; so does the
 * record's parameter list (+0x10, model_data.h). A texture list is {entries, count} in
 * retail words: the count bounds the frame's texture number and goes to route_object_draw_animated_model
 * in its pointer-typed parameter as retail passed it. The spawn record keeps its
 * retail 0x7C layout (smoke_emitter_setup, copied whole by smoke_emitter_task): its counter (+0x00),
 * cached texture list (+0x5C) and frame table (+0x64) are guest addresses.
 * pair_table_first_word and pair_table_second_word return a table word through a `void *`; its low 32 bits
 * are taken. The task header is the host SkiesTask (task.h): the decomp's `u8
 * pad_0C[0x0C]` after the 8-byte parent pointer put the flags at host +0x1C; the pad
 * is 8 bytes, keeping flags, state and kind at their retail +0x18..+0x1B, the depth at
 * +0x20 and the object in slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Per-frame step of one eff_smoke2 child particle: follows the parent transform,
 * fades its scale in and out, draws it when on screen, moves it (radial push,
 * vertical wave, orbit), animates texture frames and releases itself (and its slot in
 * the parent's particle list) when its lifetime ends.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

/* Matching-only literal ordering for the shared retail pool at 80348DF0.
 * These helper bodies and the duplicate pool are discarded by the relinker.
 * They do not participate in the smoke task's behavior. */
static f32 order_zero(void) { return 0.0f; }
static f32 order_byte_scale(void) { return 0.003921568859368563f; }
static f32 order_unit_scale(void) { return 1.0010000467300415f; }
static double order_unsigned_bias(void) { return 4503599627370496.0; }

/* Per-frame step of one eff_smoke2 child particle: follows the parent
 * transform, fades its scale in and out, draws it when on screen, moves it
 * (radial push, vertical wave, orbit), animates texture frames and releases
 * itself when its lifetime ends. */
void smoke2_child_particle_task(Smoke2ChildParticleTaskTask *task)
{
    Smoke2ChildParticleTaskObject *object = task->object_24;
    Smoke2ChildParticleTaskParent *parent;
    Smoke2ChildParticleTaskWork *work = (Smoke2ChildParticleTaskWork *)HOST(object->work_260);
    Smoke2ChildParticleTaskOwner *owner = task->owner_08;
    f32 matrix[0x10];
    Vec3f transformed;
    Vec3f origin;
    Vec2 screen;
    s32 active;
    f32 step;
    f32 radius;
    u32 texture;

    if (owner->flags_18 & 0x40) {
        task->state_19 = 0xFF;
    } else {
        parent = owner->parent_24;
        fade_layer_object_shown(parent);
    }
    if (task->flags_18 & 0x20) {
        task->state_19 = 0xFF;
    }

    switch (task->state_19) {
    /* 0: init, 1: live, 2: lifetime over, 0xFF: release, 0xFE: idle. */
    case 0:
        task->kind_1B = 0xFB;
        object->origin_24C.x = parent->origin_24C.x;
        object->origin_24C.y = parent->origin_24C.y;
        object->origin_24C.z = parent->origin_24C.z;
        object->rotation_20C.x = parent->rotation_20C.x;
        object->rotation_20C.y = parent->rotation_20C.y;
        object->rotation_20C.z = parent->rotation_20C.z;

        work->offset_0C.x = object->position_038.x - object->origin_24C.x;
        work->offset_0C.y = object->position_038.y - object->origin_24C.y;
        work->offset_0C.z = object->position_038.z - object->origin_24C.z;
        REFERENCE(work)++;
        if (work->cached_5C != 0) {
            object->model_100 = work->cached_5C;
        }
        if (work->fade_in_48 > 0) {
            object->scale_01C = -1.0f;
        } else {
            object->scale_01C = 0.0f;
        }
        object->color_050.x = parent->color_050.x;
        object->color_050.y = parent->color_050.y;
        object->color_050.z = parent->color_050.z;
        object->flags_018 |= 0x1000;
        object->flags_176 = 3;
        object->mode_16E = 1;
        task->state_19 = 1;
    case 1:
        if (((Metadata *)HOST(((Smoke2ChildParticleTaskNode *)HOST(parent->node_1C8))->metadata_10))->tracking_44 <= -1) {
            object->origin_24C.x = parent->origin_24C.x;
            object->origin_24C.y = parent->origin_24C.y;
            object->origin_24C.z = parent->origin_24C.z;
            object->rotation_20C.x = parent->rotation_20C.x;
            object->rotation_20C.y = parent->rotation_20C.y;
            object->rotation_20C.z = parent->rotation_20C.z;
        }
        if (object->model_100 != 0) {
            render_texture_select_list(SMOKE2_CHILD_PARTICLE_TASK_TEXTURES(object));
            if (work->frames_64 != 0) {
                texture = (u32)(__UINTPTR_TYPE__)pair_table_first_word(FRAMES(work), work->frame_index_70, work->frame_count_60);
                /* Out of range: "eff_smoke2: Texture No.%d not found.". */
                if (texture < SMOKE2_CHILD_PARTICLE_TASK_TEXTURES(object)->resource_04) {
                    render_texture_bind_current_list((void *)(__UINTPTR_TYPE__)texture);
                } else {
                    debug_print_compiled_out(smoke2_child_particle_message, texture);
                }
            } else {
                render_texture_bind_current_list(0);
            }
        }
        if (work->frame_68 < work->fade_in_48) {
            step = 1.0f / (f32)work->fade_in_48;
            object->scale_01C = step * (f32)work->frame_68 + (-1.0f);
        } else if (work->frame_68 == work->fade_in_48) {
            object->scale_01C = 0.0f;
        } else if (work->frame_68 > work->lifetime_4C - work->fade_out_50) {
            object->scale_01C = 1.0f / (f32)work->fade_out_50 * (f32)(work->lifetime_4C - work->frame_68) + (-1.0f);
        } else if (work->frame_68 == work->lifetime_4C) {
            object->scale_01C = -1.0f;
        }

        if (parent->payload_1D8 != 0) {
            active = ((Smoke2ChildParticleTaskPayload *)HOST(parent->payload_1D8))->active_1A0;
        } else {
            active = 1;
        }
        if (active == 0) {
            if (object->fixed_184 == 0) {
                render_matrix_set_identity(matrix);
                render_matrix_rotate_zyx(matrix, object->rotation_20C.x, object->rotation_20C.y, object->rotation_20C.z);
                render_matrix_transform_point(matrix, &work->offset_0C, &object->position_038);
                object->position_038.x = object->position_038.x + object->origin_24C.x;
                object->position_038.y = object->position_038.y + object->origin_24C.y;
                object->position_038.z = object->position_038.z + object->origin_24C.z;
            }
            int past_edge;
            radius = model_extent_scaled(7, model_chunk_skip_known_header(HOST(object->field_0E4)), &object->color_050);
            render_matrix_project_to_screen(0, &object->position_038, &screen);
            render_matrix_transform_point(0, &object->position_038, &transformed);
            task->depth_20 = -200.0f + transformed.z;
            /* Draw only when inside the 640x480 screen plus the radius margin (skies: and --widescreen's sides). */
            past_edge = !(screen.x < 640.0f + (radius + skies_widescreen_margin()) &&
                          screen.x > -(radius + skies_widescreen_margin()) &&
                          screen.y < 480.0f + radius && screen.y > -radius);
            if (!past_edge || skies_photo_show_everything) { /* photo mode's tick: facing_hooks.h */
                unsigned char kept[SKIES_ACTOR_BYTES];
                if (past_edge) {
                    __builtin_memcpy(kept, object, sizeof(kept));
                }
                render_set_depth_test(1, 3, 0);
                if (work->frames_64 != 0) {
                    route_object_draw_animated_model(object, pair_table_first_word(FRAMES(work), work->frame_index_70, work->frame_count_60), (void *)(__UINTPTR_TYPE__)SMOKE2_CHILD_PARTICLE_TASK_TEXTURES(object)->resource_04);
                } else {
                    route_object_draw_animated_model(object, 0, (void *)(__UINTPTR_TYPE__)SMOKE2_CHILD_PARTICLE_TASK_TEXTURES(object)->resource_04);
                }
                render_set_depth_test(1, 3, 1);
                if (past_edge) {
                    __builtin_memcpy(object, kept, sizeof(kept));
                }
            }
        }

        origin = smoke2_child_origin;
        work->offset_0C.y = work->velocity_24 * angle_cosine_16bit((s32)(182.04445f * (f32)work->phase_44)) + work->offset_0C.y;
        point_push_from_origin(&work->offset_0C, &origin, work->velocity_24 * angle_sine_16bit((s32)(182.04445f * (f32)work->phase_44)));
        work->velocity_24 += work->acceleration_2C;
        point_rotate_about_xz(&work->offset_0C, &origin, work->orbit_angle_3C);
        work->orbit_angle_3C += work->orbit_velocity_40;

        object->color_050.x += parent->color_050.x * work->scale_factor_54 - parent->color_050.x;
        object->color_050.y += parent->color_050.y * work->scale_factor_54 - parent->color_050.y;
        object->color_050.z += parent->color_050.z * work->scale_factor_54 - parent->color_050.z;
        if (object->color_050.x < 0.0f) {
            object->color_050.x = 0.0f;
        }
        if (object->color_050.y < 0.0f) {
            object->color_050.y = 0.0f;
        }
        if (object->color_050.z < 0.0f) {
            object->color_050.z = 0.0f;
        }

        if (work->delay_6C == 0 && work->frame_index_70 < work->frame_count_60) {
            work->frame_index_70++;
            if (work->frame_index_70 == work->frame_count_60 && work->loop_58 == 1) {
                work->frame_index_70 = 0;
            }
            if (work->frame_index_70 < work->frame_count_60) {
                work->delay_6C = ((u32 (*)(void *, s32, s32))pair_table_second_word)(FRAMES(work), work->frame_index_70, work->frame_count_60) - 1;
            }
        } else if (work->frame_index_70 != work->frame_count_60) {
            work->delay_6C--;
        }
        if (work->frame_index_70 == work->frame_count_60 && work->frame_index_70 > 0) {
            work->frame_index_70 = work->frame_count_60 - 1;
        }
        if (work->frame_68 == work->lifetime_4C) {
            task->state_19 = 2;
        } else {
            work->frame_68++;
        }
        break;
    case 2:
        REFERENCE(work)--;
        if (REFERENCE(work) == 0xFFFF) {
            REFERENCE(work) = 0;
        }
        slot_list_clear_slot(HOST(parent->field_264), object->index_238);
    case 0xFF:
        if (work != 0) {
            arena_free_list0(work);
        }
        object->field_264 = 0;
        object->work_260 = 0;
        object->field_25C = 0;
        effect_task_clear_callback(task);
        break;
        case 0xFE:
        break;
    }
}

/* --- 0x800A9708: particle burst child effect task --- */

#define PARTICLE_BURST_CHILD_TASK_TEXTURES(object) ((Smoke2ChildParticleTaskModelRef *)HOST((object)->model_100))

#define ORIGIN(work) ((Vec3f *)HOST((work)->origin_04))

#define ROTATION(work) ((TrailParticleChildTaskRotation *)HOST((work)->rotation_08))

/*
 * Departure from the decomp: the
 * particle and its parent's object (0x270-byte actor payloads) keep their retail
 * layout, so their texture list (+0x100), script state (+0x1D8) and per-kind slots
 * (+0x260 spawn record) hold guest addresses (guest.h), read through HOST() and stored
 * with GUEST(); +0x25C (the emitter task) and +0x264 are only cleared. A texture list
 * is {entries, count} in retail words: the count goes to route_object_draw_animated_model in its
 * pointer-typed parameter as retail passed it, and the word tested at entry +0x08 is
 * 32-bit. The spawn record keeps its retail 0x7C layout (particle_burst_emitter_setup, copied by
 * particle_burst_state_copy_jittered): its counter (+0x00), origin (+0x04), angles (+0x08), cached texture
 * list (+0x5C) and frame table (+0x64) are guest addresses. pair_table_first_word and
 * pair_table_second_word return a table word through a `void *`; its low 32 bits are taken. The
 * task header is the host SkiesTask (task.h): the decomp's `u8 pad_0C[0x0C]` after
 * the 8-byte parent pointer put the flags at host +0x1C; the pad is 8 bytes, keeping
 * flags, state and kind at their retail +0x18..+0x1B and the object in slot 0 at host
 * +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Leaves when the parent is being killed or the task is told to stop. State 0 takes
 * the offset from the emitter's origin, counts itself in the emitter's live children,
 * takes the texture list (cached in the record), the fade-in scale and the parent's
 * colour; state 1 fades, draws the particle at its rotated offset from the origin
 * while the parent's script allows, moves it (wave, radial push), fades its colour and
 * steps the frame animation until its lifetime ends. State 2 uncounts it; 0xFF
 * releases the texture list and the record and frees the task.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

void particle_burst_child_task(ParticleBurstChildTaskTask *task)
{
    ParticleBurstChildTaskObject *object = task->object_24;
    ParticleBurstChildTaskParent *parent;
    ParticleBurstChildTaskWork *work = (ParticleBurstChildTaskWork *)HOST(object->work_260);
    ParticleBurstChildTaskOwner *owner = task->owner_08;
    f32 matrix[0x10];
    Vec3f origin;
    s32 active;
    f32 step;

    if (owner->flags_18 & 0x40) {
        task->state_19 = 0xFF;
    } else {
        parent = owner->parent_24;
    }
    if (task->flags_18 & 0x20) {
        task->state_19 = 0xFF;
    }

    switch (task->state_19) {
    case 0:
        task->kind_1B = 0xFB;
        work->offset_0C.x = object->position_038.x - ORIGIN(work)->x;
        work->offset_0C.y = object->position_038.y - ORIGIN(work)->y;
        work->offset_0C.z = object->position_038.z - ORIGIN(work)->z;
        REFERENCE(work)++;
        if (work->cached_5C != 0) {
            object->model_100 = work->cached_5C;
        } else {
            object->model_100 = GUEST(((Smoke2ChildParticleTaskModelRef * (*)(ParticleBurstChildTaskObject *))object_texture_list)(object));
            work->cached_5C = object->model_100;
        }
        if (object->model_100 != 0) {
            texture_cache_register_list(PARTICLE_BURST_CHILD_TASK_TEXTURES(object));
        }
        if (work->fade_in_48 > 0) {
            object->scale_01C = -1.0f;
        } else {
            object->scale_01C = 0.0f;
        }
        object->color_050.x = parent->color_050.x;
        object->color_050.y = parent->color_050.y;
        object->color_050.z = parent->color_050.z;
        object->flags_176 &= 0xFF00;
        object->flags_176 |= 1;
        task->state_19 = 1;
    case 1:
        if (object->model_100 != 0) {
            render_texture_select_list(PARTICLE_BURST_CHILD_TASK_TEXTURES(object));
            if (work->frames_64 != 0) {
                render_texture_bind_current_list(pair_table_first_word(FRAMES(work), work->frame_index_70, work->frame_count_60));
            } else {
                render_texture_bind_current_list(0);
            }
        }
        if (work->frame_68 < work->fade_in_48) {
            step = 1.0f / (f32)work->fade_in_48;
            object->scale_01C = step * (f32)work->frame_68 + (-1.0f);
        } else if (work->frame_68 == work->fade_in_48) {
            object->scale_01C = 0.0f;
        } else if (work->frame_68 > work->lifetime_4C - work->fade_out_50) {
            object->scale_01C = 1.0f / (f32)work->fade_out_50 * (f32)(work->lifetime_4C - work->frame_68) + (-1.0f);
        } else if (work->frame_68 == work->lifetime_4C) {
            object->scale_01C = -1.0f;
        }

        if (parent->payload_1D8 != 0) {
            active = ((Smoke2ChildParticleTaskPayload *)HOST(parent->payload_1D8))->active_1A0;
        } else {
            active = 1;
        }
        if (active == 0) {
            render_matrix_set_identity(matrix);
            render_matrix_rotate_zyx(matrix, ROTATION(work)->x, ROTATION(work)->y, ROTATION(work)->z);
            render_matrix_transform_point(matrix, &work->offset_0C, &object->position_038);
            object->position_038.x = object->position_038.x + ORIGIN(work)->x;
            object->position_038.y = object->position_038.y + ORIGIN(work)->y;
            object->position_038.z = object->position_038.z + ORIGIN(work)->z;
            camera_angles_copy_masked(&object->position_038, &object->previous_044, 3);
            if (work->frames_64 != 0) {
                route_object_draw_animated_model(object, pair_table_first_word(FRAMES(work), work->frame_index_70, work->frame_count_60), (void *)(__UINTPTR_TYPE__)PARTICLE_BURST_CHILD_TASK_TEXTURES(object)->resource_04);
            } else {
                route_object_draw_animated_model(object, 0, (void *)(__UINTPTR_TYPE__)PARTICLE_BURST_CHILD_TASK_TEXTURES(object)->resource_04);
            }
        }

        origin = particle_burst_child_step_origin;
        work->offset_0C.y = work->velocity_24 * angle_cosine_16bit((s32)(182.04445f * (f32)work->phase_44)) + work->offset_0C.y;
        point_push_from_origin(&work->offset_0C, &origin, work->velocity_24 * angle_sine_16bit((s32)(182.04445f * (f32)work->phase_44)));
        work->velocity_24 += work->acceleration_2C;
        work->angle_34 += work->angular_velocity_38;

        object->color_050.x += parent->color_050.x * work->scale_factor_54 - parent->color_050.x;
        object->color_050.y += parent->color_050.y * work->scale_factor_54 - parent->color_050.y;
        object->color_050.z += parent->color_050.z * work->scale_factor_54 - parent->color_050.z;
        if (object->color_050.x < 0.0f) {
            object->color_050.x = 0.0f;
        }
        if (object->color_050.y < 0.0f) {
            object->color_050.y = 0.0f;
        }
        if (object->color_050.z < 0.0f) {
            object->color_050.z = 0.0f;
        }

        if (work->delay_6C == 0 && work->frame_index_70 < work->frame_count_60) {
            work->frame_index_70++;
            if (work->frame_index_70 == work->frame_count_60 && work->loop_58 == 1) {
                work->frame_index_70 = 0;
            }
            if (work->frame_index_70 < work->frame_count_60) {
                work->delay_6C = ((u32 (*)(void *, s32, s32))pair_table_second_word)(FRAMES(work), work->frame_index_70, work->frame_count_60) - 1;
            }
        } else if (work->frame_index_70 != work->frame_count_60) {
            work->delay_6C--;
        }
        if (work->frame_index_70 == work->frame_count_60 && work->frame_index_70 > 0) {
            work->frame_index_70 = work->frame_count_60 - 1;
        }
        if (work->frame_68 == work->lifetime_4C) {
            task->state_19 = 2;
        } else {
            work->frame_68++;
        }
        break;
    case 2:
        REFERENCE(work)--;
        if (REFERENCE(work) == 0xFFFF) {
            REFERENCE(work) = 0;
        }
    case 0xFF:
        if (object->model_100 != 0 && ((Smoke2ChildParticleTaskModel *)HOST(PARTICLE_BURST_CHILD_TASK_TEXTURES(object)->model_00))->flag_08 != 0) {
            texture_cache_release_list(PARTICLE_BURST_CHILD_TASK_TEXTURES(object), 0);
        }
        if (work != 0) {
            arena_free_list0(work);
        }
        object->field_264 = 0;
        object->work_260 = 0;
        object->field_25C = 0;
        effect_task_clear_callback(task);
        break;
    case 0xFE:
        break;
    }
}

/* --- 0x800A9D24: full-screen textured quad effect task --- */

#define FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner) \
    ((FullscreenQuadEffectTaskConfig *)HOST(((TrailParticleChildTaskHolder *)HOST((owner)->holder_1c8))->config_10))

#define FULLSCREEN_QUAD_EFFECT_TASK_TEXTURES(owner) ((ParticleEffectTaskResource *)HOST((owner)->texture_100))

#define RELATION(owner) ((TrailParticleChildTaskRelation *)HOST((owner)->relation_1d8))

/*
 * Departure from the decomp: the
 * owner (a 0x270-byte actor payload) keeps its retail layout, so its texture list
 * (+0x100), input record (+0x1C8, the field record's shape), script state (+0x1D8)
 * and draw data (+0x25C) slots hold guest addresses (guest.h), read through HOST() and
 * stored with GUEST(); so does the record's parameter list (+0x10, model_data.h). A
 * texture list is {entries, count} in retail words, so the word tested at entry +0x08
 * is 32-bit. The decomp's 8-byte pointers moved every member after +0x100 by 4 host
 * bytes or more; they are back at their retail offsets. The draw data keeps the host
 * view effect_quad_draw_fullscreen reads (the texture list as a host pointer at +0x40): it is
 * allocated at that host size, where the decomp allocated retail's 0x44 bytes and
 * wrote 4 bytes past the block. pair_table_first_word and pair_table_second_word return a table word
 * through a `void *`; its low 32 bits are taken. The task header is the host SkiesTask
 * (task.h): flags/state/kind at +0x18..+0x1B, depth at +0x20 and the owner in slot 0
 * at host +0x28, where the decomp's declaration already puts them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0 waits (state 4) for 0x42 parameters, resets the cycle, allocates the draw
 * data, takes the texture list, creates the script state with callbacks effect_callback0_empty
 * (slot 0) and particle_emitter_callback13 (slot 13) and sets the depth; state 1 runs the script;
 * state 2 fades in and out, steps the texture animation, builds the four corners'
 * UVs and colours (blending from the start to the end key after the delay), draws the
 * quad (effect_quad_draw_fullscreen) while the script allows, runs the script and scrolls the UVs,
 * restarting after the duration. States 3/0xFF release the texture list and the draw
 * data and free the task. The corner colours' bytes are written by significance
 * (ARGB_*), not address, so effect_quad_draw_fullscreen and the FIFO see retail's packed word.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

/* The vertex colour is the packed ARGB word effect_quad_draw_fullscreen reads as a u32 (color_08);
 * retail writes its bytes by address, alpha first. The port writes them by
 * significance, so the word has the retail value on a little-endian host. */
enum { ARGB_B = 0, ARGB_G = 1, ARGB_R = 2, ARGB_A = 3 };

/* The draw data keeps effect_quad_draw_fullscreen's host view: the texture list at host +0x40. */

static inline void fullscreen_quad_effect_task_restart(FullscreenQuadEffectTaskOwner *owner)
{
    owner->done_1fb = 0;
    owner->restart_1fa = 1;
    owner->field_232 = 0;
    owner->field_22e = 0;
    owner->field_206 = 0;
    owner->field_204 = 0;
    owner->blend_202 = 0;
    owner->delay_200 = 0;
    owner->scroll_v_20a = 0;
    owner->scroll_u_208 = 0;
    owner->anim_frame_218 = 0;
    owner->frame_1fc = 0;
}

/*
 * fullscreen_quad_effect_task: the full-screen textured quad effect task.
 *
 * Game: scripted 2D overlays that fade in and out over the screen with an animated, scrolling
 *   texture; in the opening, the bars over the opening text and the logo flash.
 * In: the task; its owner (a 0x270-byte actor payload) with the field record's input at
 *   +0x1C8 and its 0x42 parameters (start and end colours, delay, duration, scroll).
 * Out: nothing.
 * Side effects: allocates the draw data and script state, takes the texture list; each frame
 *   writes the four corners' UVs and colours and draws them (effect_quad_draw_fullscreen); on states 3/0xFF
 *   releases the texture list and draw data and frees the task.
 * Confirmed: a run of the opening against Dolphin (wrong-coloured bars and logo flash until
 *   the corner colours were written by significance), PR #12; the development notes, "A
 *   colour built as bytes".
 */
void fullscreen_quad_effect_task(FullscreenQuadEffectTaskTask *task)
{
    FullscreenQuadEffectTaskOwner *owner;
    FullscreenQuadEffectTaskData *data;

    owner = task->owner_24;
    owner->field_172 = 0;
    owner->field_170 = 0;
    if (task->flags_18 & 0x20) {
        task->state_19 = 0xFF;
    }
    switch (task->state_19) {
    case 0:
        task->kind_1b = 0xFA;
        owner->field_26c = 1;
        if (FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->count_00 < 0x42) {
            task->state_19 = 4;
            break;
        }
        fullscreen_quad_effect_task_restart(owner);
        /* Retail allocates 0x44 bytes; the host view (effect_quad_draw_fullscreen) is larger. */
        owner->data_25c = GUEST(arena_allocate_counted_list0(1, sizeof(FullscreenQuadEffectTaskData)));
        owner->texture_100 = GUEST(((ParticleEffectTaskResource * (*)(FullscreenQuadEffectTaskOwner *))object_texture_list)(owner));
        if (owner->texture_100 != 0) {
            texture_cache_register_list(FULLSCREEN_QUAD_EFFECT_TASK_TEXTURES(owner));
        }
        actor_script_state_create(task);
        script_handler_install(owner, 0, effect_callback0_empty);
        script_handler_install(owner, 0xD, particle_emitter_callback13);
        if (owner->relation_1d8 != 0) {
            RELATION(owner)->mode_1a0 = 0;
        }
        task->depth_20 = -0.03125f * FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->depth_54 + -1.5f;
        task->state_19 = 1;
    case 1:
        script_actor_step(owner);
        break;
    case 2: {
        u8 shade;
        FullscreenQuadEffectTaskContext context;
        f32 depth;
        s32 triangle;
        s16 scroll_u;
        s16 scroll_v;

        data = (FullscreenQuadEffectTaskData *)HOST(owner->data_25c);
        if (owner->restart_1fa == 1) {
            fullscreen_quad_effect_task_restart(owner);
            owner->restart_1fa = 0;
        }
        {
            s32 frame = owner->frame_1fc;
            FullscreenQuadEffectTaskConfig *config = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner);
            u32 fade_in = config->fade_in_40;

            if (frame < fade_in) {
                owner->fade_1c = 1.0f / fade_in * frame + -1.0f;
            } else if (frame == fade_in) {
                owner->fade_1c = 0.0f;
            } else {
                u32 duration;
                u32 fade_out;

                fade_out = config->fade_out_48;
                duration = config->duration_44;
                if (frame > duration - fade_out && duration != 0) {
                    owner->fade_1c = 1.0f / fade_out * (duration - frame) + -1.0f;
                } else if (frame == duration) {
                    owner->fade_1c = -1.0f;
                }
            }
        }
        if (owner->texture_100 != 0) {
            if (owner->anim_delay_234 == 0 && owner->anim_frame_218 < ((s32 (*)(FullscreenQuadEffectTaskOwner *, s32))effect_param_pairs_count)(owner, 0x41)) {
                owner->anim_frame_218++;
                if (owner->anim_frame_218 == ((s32 (*)(FullscreenQuadEffectTaskOwner *, s32))effect_param_pairs_count)(owner, 0x41) &&
                    FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->loop_34 == 1) {
                    owner->anim_frame_218 = 0;
                }
                if (owner->anim_frame_218 < ((s32 (*)(FullscreenQuadEffectTaskOwner *, s32))effect_param_pairs_count)(owner, 0x41)) {
                    owner->anim_delay_234 = (u32)(__UINTPTR_TYPE__)((void * (*)(void *, s32, s32))pair_table_second_word)(effect_parameter_address(owner, 0x41), owner->anim_frame_218,
                                                             ((s32 (*)(FullscreenQuadEffectTaskOwner *, s32))effect_param_pairs_count)(owner, 0x41)) - 1;
                }
            } else if (owner->anim_frame_218 != ((s32 (*)(FullscreenQuadEffectTaskOwner *, s32))effect_param_pairs_count)(owner, 0x41)) {
                owner->anim_delay_234--;
            }
            if (owner->anim_frame_218 == ((s32 (*)(FullscreenQuadEffectTaskOwner *, s32))effect_param_pairs_count)(owner, 0x41) && owner->anim_frame_218 > 0) {
                owner->anim_frame_218 = ((s32 (*)(FullscreenQuadEffectTaskOwner *, s32))effect_param_pairs_count)(owner, 0x41) - 1;
            }
        }

        if (FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->default_uv_28 == 1) {
            data->vertices[0].s = 0.0f;
            data->vertices[0].t = 0.0f;
            data->vertices[1].s = 640.0f;
            data->vertices[1].t = 0.0f;
            data->vertices[2].s = 640.0f;
            data->vertices[2].t = 480.0f;
            data->vertices[3].s = 0.0f;
            data->vertices[3].t = 480.0f;
        } else {
            data->vertices[0].s = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[0].s;
            data->vertices[0].t = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[0].t;
            data->vertices[1].s = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[1].s;
            data->vertices[1].t = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[1].t;
            data->vertices[2].s = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[2].s;
            data->vertices[2].t = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[2].t;
            data->vertices[3].s = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[3].s;
            data->vertices[3].t = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[3].t;
            if (owner->delay_200 >= (s16)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->delay_a8 && owner->blend_202 != 0) {
                data->vertices[0].s = (f32)owner->blend_202 *
                                          ((FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->end[0].s - FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[0].s) /
                                           (f32)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->blend_frames_ac) +
                                      data->vertices[0].s;
                data->vertices[0].t = (f32)owner->blend_202 *
                                          ((FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->end[0].t - FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[0].t) /
                                           (f32)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->blend_frames_ac) +
                                      data->vertices[0].t;
                data->vertices[1].s = (f32)owner->blend_202 *
                                          ((FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->end[1].s - FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[1].s) /
                                           (f32)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->blend_frames_ac) +
                                      data->vertices[1].s;
                data->vertices[1].t = (f32)owner->blend_202 *
                                          ((FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->end[1].t - FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[1].t) /
                                           (f32)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->blend_frames_ac) +
                                      data->vertices[1].t;
                data->vertices[2].s = (f32)owner->blend_202 *
                                          ((FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->end[2].s - FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[2].s) /
                                           (f32)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->blend_frames_ac) +
                                      data->vertices[2].s;
                data->vertices[2].t = (f32)owner->blend_202 *
                                          ((FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->end[2].t - FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[2].t) /
                                           (f32)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->blend_frames_ac) +
                                      data->vertices[2].t;
                data->vertices[3].s = (f32)owner->blend_202 *
                                          ((FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->end[3].s - FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[3].s) /
                                           (f32)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->blend_frames_ac) +
                                      data->vertices[3].s;
                data->vertices[3].t = (f32)owner->blend_202 *
                                          ((FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->end[3].t - FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[3].t) /
                                           (f32)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->blend_frames_ac) +
                                      data->vertices[3].t;
            }
        }
        if (FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->uv_mode_2c == 2) {
            data->vertices[1].s = data->vertices[2].s;
            data->vertices[1].t = data->vertices[0].t;
            data->vertices[3].s = data->vertices[0].s;
            data->vertices[3].t = data->vertices[2].t;
        }
        data->vertices[0].s = 1.1f * (data->vertices[0].s - 320.0f) + 320.0f;
        data->vertices[1].s = 1.1f * (data->vertices[1].s - 320.0f) + 320.0f;
        data->vertices[2].s = 1.1f * (data->vertices[2].s - 320.0f) + 320.0f;
        data->vertices[3].s = 1.1f * (data->vertices[3].s - 320.0f) + 320.0f;

        if (FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->use_color_3c == 1) {
            data->vertices[0].color[ARGB_R] = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[0].color[0];
            data->vertices[0].color[ARGB_G] = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[0].color[1];
            data->vertices[0].color[ARGB_B] = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[0].color[2];
            data->vertices[1].color[ARGB_R] = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[1].color[0];
            data->vertices[1].color[ARGB_G] = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[1].color[1];
            data->vertices[1].color[ARGB_B] = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[1].color[2];
            data->vertices[2].color[ARGB_R] = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[2].color[0];
            data->vertices[2].color[ARGB_G] = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[2].color[1];
            data->vertices[2].color[ARGB_B] = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[2].color[2];
            data->vertices[3].color[ARGB_R] = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[3].color[0];
            data->vertices[3].color[ARGB_G] = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[3].color[1];
            data->vertices[3].color[ARGB_B] = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[3].color[2];
            if (owner->delay_200 >= (s16)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->delay_a8 && owner->blend_202 != 0) {
                data->vertices[0].color[ARGB_R] =
                    (f32)owner->blend_202 *
                        ((f32)((u8)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->end[0].color[0] - (u8)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[0].color[0]) /
                         (f32)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->blend_frames_ac) +
                    (f32)data->vertices[0].color[ARGB_R];
                data->vertices[0].color[ARGB_G] =
                    (f32)owner->blend_202 *
                        ((f32)((u8)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->end[0].color[1] - (u8)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[0].color[1]) /
                         (f32)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->blend_frames_ac) +
                    (f32)data->vertices[0].color[ARGB_G];
                data->vertices[0].color[ARGB_B] =
                    (f32)owner->blend_202 *
                        ((f32)((u8)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->end[0].color[2] - (u8)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[0].color[2]) /
                         (f32)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->blend_frames_ac) +
                    (f32)data->vertices[0].color[ARGB_B];
                data->vertices[1].color[ARGB_R] =
                    (f32)owner->blend_202 *
                        ((f32)((u8)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->end[1].color[0] - (u8)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[1].color[0]) /
                         (f32)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->blend_frames_ac) +
                    (f32)data->vertices[1].color[ARGB_R];
                data->vertices[1].color[ARGB_G] =
                    (f32)owner->blend_202 *
                        ((f32)((u8)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->end[1].color[1] - (u8)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[1].color[1]) /
                         (f32)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->blend_frames_ac) +
                    (f32)data->vertices[1].color[ARGB_G];
                data->vertices[1].color[ARGB_B] =
                    (f32)owner->blend_202 *
                        ((f32)((u8)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->end[1].color[2] - (u8)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[1].color[2]) /
                         (f32)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->blend_frames_ac) +
                    (f32)data->vertices[1].color[ARGB_B];
                data->vertices[2].color[ARGB_R] =
                    (f32)owner->blend_202 *
                        ((f32)((u8)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->end[2].color[0] - (u8)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[2].color[0]) /
                         (f32)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->blend_frames_ac) +
                    (f32)data->vertices[2].color[ARGB_R];
                data->vertices[2].color[ARGB_G] =
                    (f32)owner->blend_202 *
                        ((f32)((u8)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->end[2].color[1] - (u8)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[2].color[1]) /
                         (f32)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->blend_frames_ac) +
                    (f32)data->vertices[2].color[ARGB_G];
                data->vertices[2].color[ARGB_B] =
                    (f32)owner->blend_202 *
                        ((f32)((u8)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->end[2].color[2] - (u8)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[2].color[2]) /
                         (f32)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->blend_frames_ac) +
                    (f32)data->vertices[2].color[ARGB_B];
                data->vertices[3].color[ARGB_R] =
                    (f32)owner->blend_202 *
                        ((f32)((u8)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->end[3].color[0] - (u8)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[3].color[0]) /
                         (f32)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->blend_frames_ac) +
                    (f32)data->vertices[3].color[ARGB_R];
                data->vertices[3].color[ARGB_G] =
                    (f32)owner->blend_202 *
                        ((f32)((u8)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->end[3].color[1] - (u8)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[3].color[1]) /
                         (f32)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->blend_frames_ac) +
                    (f32)data->vertices[3].color[ARGB_G];
                data->vertices[3].color[ARGB_B] =
                    (f32)owner->blend_202 *
                        ((f32)((u8)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->end[3].color[2] - (u8)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->start[3].color[2]) /
                         (f32)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->blend_frames_ac) +
                    (f32)data->vertices[3].color[ARGB_B];
            }
        } else {
            data->vertices[0].color[ARGB_R] = data->vertices[0].color[ARGB_G] = data->vertices[0].color[ARGB_B] = 0xFF;
            data->vertices[1].color[ARGB_R] = data->vertices[1].color[ARGB_G] = data->vertices[1].color[ARGB_B] = 0xFF;
            data->vertices[2].color[ARGB_R] = data->vertices[2].color[ARGB_G] = data->vertices[2].color[ARGB_B] = 0xFF;
            data->vertices[3].color[ARGB_R] = data->vertices[3].color[ARGB_G] = data->vertices[3].color[ARGB_B] = 0xFF;
        }
        data->vertices[0].color[ARGB_A] = data->vertices[1].color[ARGB_A] = data->vertices[2].color[ARGB_A] =
            data->vertices[3].color[ARGB_A] = 255.0f * (1.0f + owner->fade_1c);
        {
            s32 i;

            for (i = 0; i < 4; i++) {
                if (FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->brightness_mode_30 == 3) {
                    data->vertices[i].color[ARGB_R] = (f32)data->vertices[i].color[ARGB_R] * (1.0f + owner->fade_1c);
                    data->vertices[i].color[ARGB_G] = (f32)data->vertices[i].color[ARGB_G] * (1.0f + owner->fade_1c);
                    data->vertices[i].color[ARGB_B] = (f32)data->vertices[i].color[ARGB_B] * (1.0f + owner->fade_1c);
                }
            }
        }
        if (FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->use_texture_24 == 1) {
            data->texture_40 = FULLSCREEN_QUAD_EFFECT_TASK_TEXTURES(owner);
        } else {
            data->texture_40 = 0;
        }
        data->frame_08 = (u32)(__UINTPTR_TYPE__)pair_table_first_word(effect_parameter_address(owner, 0x41), owner->anim_frame_218, ((s32 (*)(FullscreenQuadEffectTaskOwner *, s32))effect_param_pairs_count)(owner, 0x41));
        data->scroll_u_3c = owner->scroll_u_208;
        {
            FullscreenQuadEffectTaskConfig *config = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner);
            u32 flags;

            if ((s32)config->count_00 > 4) {
                flags = config->flags_14;
            } else {
                flags = 0;
            }
            data->scroll_v_3e = (flags & 4) ? -2 : owner->scroll_v_20a;
        }
        data->alpha_0a = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->alpha_38;
        if (data->alpha_0a > 100) {
            data->alpha_0a = 100;
        }
        data->alpha_0a = 255.0f * ((f32)data->alpha_0a / 100.0f);
        shade = data->alpha_0a;
        draw_context_init_default(&context);
        effect_blend_mode_apply(&context, FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->brightness_mode_30, &shade);
        data->alpha_0a = shade;
        context.value_24 = owner->value_2c;
        depth = -0.03125f * FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->depth_54 + -1.5f;
        if (depth < -2.0f) {
            depth = -2.0f;
        }
        triangle = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->uv_mode_2c == 1;
        /* Port: under --widescreen --no-letterbox, a cutscene's black bar over the top or
         * bottom of the screen is not drawn (skies_widescreen_letterbox_bar); its script
         * still runs. Not the console's: a port option, off by default. */
        if ((owner->relation_1d8 ? RELATION(owner)->mode_1a0 : 1) == 0 &&
            !skies_widescreen_letterbox_bar(&data->vertices[0].s, &data->vertices[0].t, &data->vertices[0].color[0],
                                            (int)sizeof(data->vertices[0]), data->texture_40 != 0)) {
            u32 draw_flags;

            draw_context_push(&context);
            render_set_clamped_wrap(0);
            draw_flags = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->draw_flags_18;
            if (draw_flags & 0x80000) {
                owner->draw_176 = draw_flags;
                effect_quad_draw_fullscreen(depth, data, triangle, owner->draw_176, 1);
            } else {
                s32 direct = 0;

                if (party_route[1] >= 500 && party_route[1] < 600) {
                    direct = 1;
                }
                if (direct ? 1 : 0) {
                    u16 saved = owner->draw_176;

                    owner->draw_176 = saved | 0x5000;
                    effect_quad_draw_fullscreen(depth, data, triangle, owner->draw_176, 1);
                    owner->draw_176 = saved;
                } else {
                    effect_quad_draw_fullscreen(depth, data, triangle, owner->draw_176, 0);
                }
            }
            draw_context_pop(0);
        }
        script_actor_step(owner);
        scroll_u = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->scroll_u_4c;
        scroll_v = FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->scroll_v_50;
        if (owner->delay_200 >= (s16)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->delay_a8 && owner->blend_202 != 0) {
            scroll_u = (f32)owner->blend_202 *
                           ((f32)((s16)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->scroll_u_end_b0 - (s16)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->scroll_u_4c) / (f32)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->blend_frames_ac) +
                       (f32)scroll_u;
            scroll_v = (f32)owner->blend_202 *
                           ((f32)((s16)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->scroll_v_end_b4 - (s16)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->scroll_v_50) / (f32)FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->blend_frames_ac) +
                       (f32)scroll_v;
        }
        owner->scroll_u_208 += scroll_u;
        owner->scroll_v_20a += scroll_v;
        if (owner->scroll_u_208 < -0x100) {
            owner->scroll_u_208 += 0x200;
        }
        if (owner->scroll_u_208 > 0xFF) {
            owner->scroll_u_208 -= 0x200;
        }
        if (owner->scroll_v_20a < -0x100) {
            owner->scroll_v_20a += 0x200;
        }
        if (owner->scroll_v_20a > 0xFF) {
            owner->scroll_v_20a -= 0x200;
        }
        if (owner->frame_1fc >= FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->duration_44 && FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->duration_44 != 0) {
            owner->frame_1fc = 0;
            owner->restart_1fa = 1;
            task->state_19 = 1;
        } else if ((owner->frame_1fc < FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->fade_in_40 && FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->duration_44 == 0) ||
                   FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->duration_44 != 0) {
            owner->frame_1fc++;
        }
        if (owner->delay_200 < FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->delay_a8) {
            owner->delay_200++;
        } else if (owner->blend_202 < FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->blend_frames_ac) {
            owner->blend_202++;
        }
        break;
    }
    case 3:
    case 0xFF:
        data = (FullscreenQuadEffectTaskData *)HOST(owner->data_25c);
        actor_script_state_free(owner);
        if (owner->texture_100 != 0 &&
            ((FullscreenQuadEffectTaskModelInner *)HOST(FULLSCREEN_QUAD_EFFECT_TASK_TEXTURES(owner)->inner_00))->field_08 != 0) {
            texture_cache_release_list(FULLSCREEN_QUAD_EFFECT_TASK_TEXTURES(owner), 0);
        }
        if (data != 0) {
            arena_free_list0(data);
        }
        owner->field_264 = 0;
        owner->field_260 = 0;
        owner->data_25c = 0;
        route_task_release(task);
        break;
    case 4:
        if (FULLSCREEN_QUAD_EFFECT_TASK_CONFIG(owner)->count_00 >= 0x42) {
            task->state_19 = 0;
        }
        break;
     case 254:
        break;
    }
}

/* --- 0x800AB280: trail particle burst emitter task --- */

#define TRAIL_BURST_EMITTER_TASK_MID(owner) ((TrailBurstEmitterTaskMid *)HOST((owner)->mid_1C8))

#define TRAIL_BURST_EMITTER_TASK_INPUT(owner) ((TrailBurstEmitterTaskInput *)HOST(TRAIL_BURST_EMITTER_TASK_MID(owner)->input_10))

#define TRAIL_BURST_EMITTER_TASK_RESOURCE(owner) ((TrailBurstEmitterTaskResource *)HOST((owner)->resource_100))

/*
 * Departure from the decomp: the
 * owner and its children's objects (0x270-byte actor payloads) keep their retail
 * layout, so their texture list (+0x100), input record (+0x1C8, the field record's
 * shape), script state (+0x1D8) and per-kind slots (+0x25C, +0x260 strands, +0x264
 * particle list) hold guest addresses (guest.h), read through HOST() and stored with
 * GUEST(); so does the record's parameter list (+0x10, model_data.h). The script state
 * keeps its retail 0x320 layout too, so the callbacks installed in its slot 0 (+0x260)
 * and slot-47 hook (+0x31C) are the guest addresses of effect_callback0_empty and particle_emitter_callback13. A
 * texture list is {entries, count} in retail words, so the word tested at entry +0x08
 * is 32-bit. The decomp's 8-byte pointers moved every member after +0x100 by 4 host
 * bytes or more; they are back at their retail offsets. The strands (0x4C bytes each,
 * trail_particle_child_task) and the particle list keep the decomp's views. The task header is the
 * host SkiesTask (task.h): the 8-byte link (retail +0x0C) sits at host +0x10..+0x18, so
 * the decomp's `u8 pad_10[8]` after it put the flags at host +0x20; without the pad the
 * flags, state and kind stay at +0x18..+0x1B and the owner in slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0 waits for input frame 50, sizes the slot table, registers the script state
 * callbacks and the texture list, then falls into state 1, which runs the script
 * unless the global phase is in 500..599. State 2 (re)starts a cycle while pending,
 * runs the script and spawns one trail_particle_child_task burst child per period until the input's
 * burst count (or a single burst for period 0) is reached, then waits for all children
 * to end before returning to state 1. States 3/0xFF release everything; state 4 waits
 * for frame 50. Every pass ends in effect_particles_run(link).
 */

static inline void start_cycle(TrailBurstEmitterTaskOwner *owner)
{
    TrailBurstEmitterTaskInput *input;
    s32 period;
    s32 slots;

    owner->active_1FB = 0;
    owner->pending_1FA = 1;
    owner->count_232 = 0;
    owner->wait_22E = 0;
    owner->limit_234 = TRAIL_BURST_EMITTER_TASK_INPUT(owner)->limit_74 + 1;
    owner->bursts_1FC = 0;
    input = TRAIL_BURST_EMITTER_TASK_INPUT(owner);
    period = input->period_C0;
    if (period <= 0) {
        period = 1;
    }
    slots = (s32)(f32)fn_8026216C((f32)((input->lead_7C + input->tail_80) + owner->limit_234) / (f32)period) * 2;
    owner->field_264 = GUEST(slot_list_allocate(slots));
    owner->slots_236 = slots;
}

static inline void spawn_burst(TrailBurstEmitterTaskObject *self)
{
    TrailBurstEmitterTaskObject *child;
    TrailBurstEmitterTaskOwner *source = self->owner_24;
    s32 burst;

    burst = TRAIL_BURST_EMITTER_TASK_INPUT(source)->burst_64;

    if (burst <= 0) {
        burst = 1;
    }
    child = effect_child_spawn(self, trail_particle_child_task, source->value_178, TRAIL_BURST_EMITTER_TASK_MID(source));
    child->owner_24->record_260 = GUEST(arena_allocate_counted_list0(1, burst * 0x4C));
    child->owner_24->slot_238 = slot_list_insert(HOST(source->field_264), child, source->slots_236);
    child->owner_24->burst_206 = burst;
    child->owner_24->limit_234 = source->limit_234;
    child->owner_24->lead_204 = TRAIL_BURST_EMITTER_TASK_INPUT(source)->lead_7C;
    if (child->owner_24->lead_204 < 0) {
        child->owner_24->lead_204 = 0;
    }
}

/* Burst emitter task (sibling of model_particle_emitter_task). State 0 waits for input frame
   50, sizes the slot table, registers the record task callbacks and the
   resource, then falls into state 1, which ticks the owner unless the global
   phase is in 500..599. State 2 (re)starts a cycle while "pending", ticks,
   and spawns one burst child per period until the input's burst count (or a
   single burst for period 0) is reached, then waits for all children to end
   before returning to state 1. States 3/0xFF release everything; state 4
   waits for frame 50. The bare "case 5" keeps retail's compare tree. */
void trail_burst_emitter_task(TrailBurstEmitterTaskObject *self)
{
    TrailBurstEmitterTaskOwner *owner = self->owner_24;

    owner->field_172 = 0;
    owner->field_170 = 0;
    if ((self->flags_18 & 0x20) != 0) {
        self->state_19 = 0xFF;
    }
    switch (self->state_19) {
    case 0: {
        TrailBurstEmitterTaskInput *input;
        TrailBurstEmitterTaskRecordTask *task;

        self->kind_1B = 0xFA;
        owner->field_26C = 1;
        if (TRAIL_BURST_EMITTER_TASK_INPUT(owner)->frame_00 < 50) {
            self->state_19 = 4;
            break;
        }
        start_cycle(owner);
        actor_script_state_create(self);
        task = (TrailBurstEmitterTaskRecordTask *)HOST(owner->record_task_1D8);
        if (task != 0) {
            task->field_1A0 = 0;
            task->callback_260 = GUEST((void *)effect_callback0_empty);
            task->callback_31C = GUEST((void *)particle_emitter_callback13);
        }
        input = TRAIL_BURST_EMITTER_TASK_INPUT(owner);
        if ((s32)(f32)__fabs((f32)input->mode_44) == 1) {
            effect_attach_record_apply(owner, input->transform_24);
        }
        owner->resource_100 = GUEST(((TrailBurstEmitterTaskResource * (*)(TrailBurstEmitterTaskOwner *))object_texture_list)(owner));
        if (owner->resource_100 != 0) {
            texture_cache_register_list(TRAIL_BURST_EMITTER_TASK_RESOURCE(owner));
        }
        self->state_19 = 1;
    }
    case 1: {
        s32 blocked = 0;

        if ((*(TrailBurstEmitterTaskTiming *)&party_route).phase_04 >= 500 && (*(TrailBurstEmitterTaskTiming *)&party_route).phase_04 < 600) {
            blocked = 1;
        }
        blocked = blocked != 0;
        if (blocked) {
            break;
        }
        script_actor_step(owner);
        break;
    }
    case 2: {
        TrailBurstEmitterTaskRecordTask *task = (TrailBurstEmitterTaskRecordTask *)HOST(owner->record_task_1D8);

        if (owner->pending_1FA != 0) {
            TrailBurstEmitterTaskInput *input = TRAIL_BURST_EMITTER_TASK_INPUT(owner);
            s32 mode = (s32)(f32)__fabs((f32)input->mode_44);

            if (mode == 1) {
                effect_attach_record_apply(owner, input->transform_24);
            } else if (mode == 0 && (task->mode_178 == 1 || task->mode_178 == 3)) {
                if (owner->pending_1FA == 0) {
                    task->mode_178 = 2;
                    attached_actor_pose(owner);
                }
                task->mode_178 = 0;
                owner->field_16C = 0;
            }
            slot_list_free(HOST(owner->field_264), owner->slots_236);
            owner->field_264 = 0;
            start_cycle(owner);
            owner->pending_1FA = 0;
            owner->period_230 = TRAIL_BURST_EMITTER_TASK_INPUT(owner)->period_C0;
        }
        script_actor_step(owner);
        effect_object_resolve_placement(owner);
        if (owner->active_1FB != 0) {
            if (owner->count_232 == 0) {
                owner->bursts_1FC = 0;
                owner->wait_22E = owner->period_230;
                owner->pending_1FA = 1;
                self->state_19 = 1;
            }
            break;
        }
        if (owner->wait_22E != 0) {
            owner->wait_22E--;
            break;
        }
        spawn_burst(self);
        owner->bursts_1FC++;
        if ((owner->bursts_1FC >= (s16)TRAIL_BURST_EMITTER_TASK_INPUT(owner)->bursts_C4 &&
             TRAIL_BURST_EMITTER_TASK_INPUT(owner)->bursts_C4 != 0) ||
            (owner->period_230 == 0 && owner->bursts_1FC == 1)) {
            owner->active_1FB = 1;
        } else {
            owner->wait_22E = owner->period_230;
        }
        break;
    }
    case 3:
    case 0xFF:
        actor_script_state_free(owner);
        slot_list_free(HOST(owner->field_264), owner->slots_236);
        if (owner->resource_100 != 0 &&
            ((TrailBurstEmitterTaskModel *)HOST(TRAIL_BURST_EMITTER_TASK_RESOURCE(owner)->model_00))->data_08 != 0) {
            texture_cache_release_list(TRAIL_BURST_EMITTER_TASK_RESOURCE(owner), 0);
        }
        owner->field_264 = 0;
        owner->record_260 = 0;
        owner->parent_25C = 0;
        route_task_release(self);
        break;
    case 4:
        if (TRAIL_BURST_EMITTER_TASK_INPUT(owner)->frame_00 >= 50) {
            self->state_19 = 0;
        }
        break;
    case 5:
    default:
        break;
    }
    effect_particles_run(self->field_0C);
}

/* --- 0x800AB834: get a spark trail child for an emitter --- */

/*
 * spark_trail_child_acquire: get a spark trail child for an emitter.
 *
 * Game: reuses a finished child (state 3 becomes 6) or spawns one with storage for the parameter
 *   count of segments and a slot in the emitter's list; copies the emitter's settings to it.
 * In: the emitter task.
 * Out: none.
 * Side effects: may spawn and allocate.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void spark_trail_child_acquire(SparkTrailChildAcquireObject *self) {
    SparkTrailChildAcquireObject *child;
    SparkTrailChildAcquireOwner *owner;
    s32 count;
    void *storage;

    owner = self->owner_24;
    child = slot_list_find_finished(((void *)skies_host_address(owner->children_264)), owner->value_236);
    if (child != 0) {
        child->state_19 = 6;
    } else {
        count = ((SparkTrailChildAcquireInput *)skies_host_address(((SparkTrailChildAcquireMid *)skies_host_address(owner->mid_1C8))->input_10))->count_48;
        if (count <= 0) {
            count = 1;
        }

        child = ((SparkTrailChildAcquireObject * (*)(SparkTrailChildAcquireObject *, void (*)(void), int, SparkTrailChildAcquireMid *))effect_child_spawn)(self, spark_trail_child_task, owner->value_178,
                            ((SparkTrailChildAcquireMid *)skies_host_address(owner->mid_1C8)));
        storage = arena_allocate_counted_list0(1, count << 7);
        child->owner_24->storage_260 = skies_guest_address(storage);
        child->owner_24->value_238 =
            slot_list_insert(((void *)skies_host_address(owner->children_264)), child, owner->value_236);
        child->owner_24->value_206 = count;
    }

    child->owner_24->value_234 = owner->value_234;
    child->owner_24->value_204 = ((SparkTrailChildAcquireInput *)skies_host_address(((SparkTrailChildAcquireMid *)skies_host_address(owner->mid_1C8))->input_10))->value_58;
    if (child->owner_24->value_204 < 0) {
        child->owner_24->value_204 = 0;
    }
}

/* --- 0x800AB934: task of a spark trail emitter --- */

static inline void reset_slots(SparkTrailEmitterTaskOwner *owner)
{
    s32 period;
    s32 count;
    SparkTrailEmitterTaskSettings *settings;

    owner->active_1fb = 0;
    owner->pending_1fa = 1;
    owner->field_232 = 0;
    owner->timer_22e = 0;
    owner->field_234 = ((SparkTrailEmitterTaskSettings *)skies_host_address(((SparkTrailEmitterTaskContext *)skies_host_address(owner->context_1c8))->settings_10))->value_54 + 2;
    owner->delay_1fc = 0;
    settings = ((SparkTrailEmitterTaskSettings *)skies_host_address(((SparkTrailEmitterTaskContext *)skies_host_address(owner->context_1c8))->settings_10));
    period = settings->value_74;
    if (period <= 0)
        period = 1;
    count = (s32)(f32)fn_8026216C((f32)((settings->value_58 + settings->value_5c) + owner->field_234) /
                                  (f32)period) *
            2;
    owner->field_264 = skies_guest_address(slot_list_allocate(count));
    owner->count_236 = count;
}

static inline int in_menu_range(void)
{
    int found;
    SparkTrailEmitterTaskMenu *menu;

    found = 0;
    menu = (SparkTrailEmitterTaskMenu *)((u8 *)&party_route);
    if (menu->value_04 >= 500 && menu->value_04 < 600)
        found = 1;
    return found ? 1 : 0;
}

/*
 * spark_trail_emitter_task: task of a spark trail emitter.
 *
 * Game: waits for frame 32 of its settings, then runs its script; while triggered resolves its
 *   placement and acquires a child every period until the count or a stop, then rests. Ends on
 *   task flag 0x20 or when the field leaves.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: spawns children; frees its slot list at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void spark_trail_emitter_task(SparkTrailEmitterTaskTask *self)
{
    SparkTrailEmitterTaskSub *sub;
    SparkTrailEmitterTaskOwner *owner;

    owner = self->owner_24;
    owner->field_172 = 0;
    owner->field_170 = 0;
    if ((self->flags_18 & 0x20) != 0)
        self->state_19 = 0xFF;
    if (main_mode_states[MAIN_MODE_FIELD] == 0xF)
        self->state_19 = 0xFF;

    switch (self->state_19) {
    case 0: {
        SparkTrailEmitterTaskSettings *settings;
        self->timer_1b = 0xFA;
        owner->field_26c = 1;
        if (((SparkTrailEmitterTaskSettings *)skies_host_address(((SparkTrailEmitterTaskContext *)skies_host_address(owner->context_1c8))->settings_10))->frame_00 < 32) {
            self->state_19 = 4;
            break;
        }
        reset_slots(owner);
        actor_script_state_create(self);
        sub = ((SparkTrailEmitterTaskSub *)skies_host_address(owner->sub_1d8));
        if (sub != 0) {
            sub->field_1a0 = 0;
            sub->callback_260 = skies_guest_address(effect_callback0_empty);
            sub->callback_31c = skies_guest_address(particle_emitter_callback13);
        }
        settings = ((SparkTrailEmitterTaskSettings *)skies_host_address(((SparkTrailEmitterTaskContext *)skies_host_address(owner->context_1c8))->settings_10));
        if ((s32)(f32)__fabs((f32)settings->value_44) == 1)
            effect_attach_record_apply(owner, (u8 *)settings + 0x24);
        self->state_19 = 1;
        /* fallthrough */
    }
    case 1:
        if (!in_menu_range())
            script_actor_step(owner);
        if (owner->active_1fb != 0)
            owner->active_1fb = 0;
        break;
    case 2: {
        sub = ((SparkTrailEmitterTaskSub *)skies_host_address(owner->sub_1d8));
        if (owner->pending_1fa != 0) {
            SparkTrailEmitterTaskSettings *settings;
            s32 mode;
            settings = ((SparkTrailEmitterTaskSettings *)skies_host_address(((SparkTrailEmitterTaskContext *)skies_host_address(owner->context_1c8))->settings_10));
            if ((s32)(f32)__fabs((f32)settings->value_44) == 1)
                effect_attach_record_apply(owner, (u8 *)settings + 0x24);
            slot_list_free(((void *)skies_host_address(owner->field_264)), owner->count_236);
            settings = ((SparkTrailEmitterTaskSettings *)skies_host_address(((SparkTrailEmitterTaskContext *)skies_host_address(owner->context_1c8))->settings_10));
            mode = (s32)(f32)__fabs((f32)settings->value_44);
            if (mode == 1) {
                effect_attach_record_apply(owner, (u8 *)settings + 0x24);
            } else if (mode == 0 && (sub->state_178 == 1 || sub->state_178 == 3)) {
                if (owner->pending_1fa == 0) {
                    sub->state_178 = 2;
                    attached_actor_pose(owner);
                }
                sub->state_178 = 0;
                owner->field_16c = 0;
            }
            reset_slots(owner);
            owner->field_230 = ((SparkTrailEmitterTaskSettings *)skies_host_address(((SparkTrailEmitterTaskContext *)skies_host_address(owner->context_1c8))->settings_10))->value_74;
            owner->pending_1fa = 0;
        }
        script_actor_step(owner);
        effect_object_resolve_placement(owner);
        if (owner->active_1fb != 0) {
            if (owner->field_232 == 0) {
                owner->delay_1fc = 0;
                owner->timer_22e = owner->field_230;
                owner->pending_1fa = 1;
                self->state_19 = 1;
            }
        } else if (owner->timer_22e != 0) {
            owner->timer_22e--;
        } else {
            u32 limit;
            spark_trail_child_acquire(self);
            owner->delay_1fc++;
            limit = ((SparkTrailEmitterTaskSettings *)skies_host_address(((SparkTrailEmitterTaskContext *)skies_host_address(owner->context_1c8))->settings_10))->value_78;
            if ((owner->delay_1fc >= (s16)limit && limit != 0) ||
                (owner->field_230 == 0 && owner->delay_1fc == 1)) {
                owner->active_1fb = 1;
            } else {
                owner->timer_22e = owner->field_230;
            }
        }
        break;
    }
    case 3:
    case 0xFF:
        actor_script_state_free(owner);
        slot_list_free(((void *)skies_host_address(owner->field_264)), owner->count_236);
        owner->field_264 = 0;
        owner->field_260 = 0;
        owner->field_25c = 0;
        route_task_release(self);
        break;
    case 4:
        if (((SparkTrailEmitterTaskSettings *)skies_host_address(((SparkTrailEmitterTaskContext *)skies_host_address(owner->context_1c8))->settings_10))->frame_00 >= 32)
            self->state_19 = 0;
        break;
    case 5:
    default:
        break;
    }
    effect_particles_run(self->nodes_0c);
}

/* --- 0x800ABE9C: route callback slot 13 (model_particle_emitter_task) --- */

/* Route callback slot 13 (model_particle_emitter_task): sets the owner's pending byte
 * +0x1FB and puts the task in state 1. */
void particle_emitter_callback13(ParentFlagRecord *emitter) {
    ChildFlagRecord *child = emitter->field_24;
    child->field_1fb = 1;
    emitter->field_19 = 1;
}

/* --- 0x800ABEB0: empty route callback registered as slot 0 by many effect tasks --- */

/* Empty route callback registered as slot 0 by many effect tasks. */
void effect_callback0_empty(void) {
}

/* --- 0x800ABEB4: resets an effect owner's spawn state --- */

/* Resets an effect owner's spawn state: counters, offset position/angles from
 * the descriptor (mode 1 = attached), an 8-slot child list and the record
 * block at +0x25C. */
void effect_owner_reset_spawn(EffectOwnerResetSpawnSelf *self) {
    self->field_1fb = 0;
    self->field_1fa = 1;
    self->field_232 = 0;
    self->field_21c = 0;

    if (((EffectOwnerResetSpawnDescriptor *)skies_host_address(((EffectOwnerResetSpawnMid *)skies_host_address(self->mid_1c8))->desc_10))->mode_44 == 1) {
        self->value_b4 = ((EffectOwnerResetSpawnDescriptor *)skies_host_address(((EffectOwnerResetSpawnMid *)skies_host_address(self->mid_1c8))->desc_10))->value_2c;
        self->value_b8 = ((EffectOwnerResetSpawnDescriptor *)skies_host_address(((EffectOwnerResetSpawnMid *)skies_host_address(self->mid_1c8))->desc_10))->value_30;
        self->value_bc = ((EffectOwnerResetSpawnDescriptor *)skies_host_address(((EffectOwnerResetSpawnMid *)skies_host_address(self->mid_1c8))->desc_10))->value_34;
        self->value_c0 = ((EffectOwnerResetSpawnDescriptor *)skies_host_address(((EffectOwnerResetSpawnMid *)skies_host_address(self->mid_1c8))->desc_10))->value_38;
        self->value_c4 = ((EffectOwnerResetSpawnDescriptor *)skies_host_address(((EffectOwnerResetSpawnMid *)skies_host_address(self->mid_1c8))->desc_10))->value_3c;
        self->value_c8 = ((EffectOwnerResetSpawnDescriptor *)skies_host_address(((EffectOwnerResetSpawnMid *)skies_host_address(self->mid_1c8))->desc_10))->value_40;
        self->field_16c = 1;
    } else {
        self->value_bc = 0.0f;
        self->value_b8 = 0.0f;
        self->value_b4 = 0.0f;
        self->value_c8 = 0;
        self->value_c4 = 0;
        self->value_c0 = 0;
        self->field_16c = 0;
    }

    self->field_1fc = 0;
    self->field_236 = 8;

    if (self->field_264 == 0) {
        self->field_264 = skies_guest_address(slot_list_allocate(self->field_236));
    }

    if (self->field_e4 != 0 && self->field_25c == 0) {
        self->field_25c = skies_guest_address(model_uv_table_build(model_chunk_skip_known_header(((void *)skies_host_address(self->field_e4)))));
    }
}

/* --- 0x800ABFD4: model/sprite particle emitter task --- */

#define MODEL_PARTICLE_EMITTER_TASK_INPUT(owner) \
    ((ModelParticleEmitterTaskInput *)HOST(((TrailBurstEmitterTaskMid *)HOST((owner)->mid_1C8))->input_10))

#define RECORD_TASK(owner) ((ModelParticleEmitterTaskRecordTask *)HOST((owner)->record_task_1D8))

/*
 * Departure from the decomp: the
 * owner and its children's objects (0x270-byte actor payloads) keep their retail
 * layout, so their input record (+0x1C8, the field record's shape), script state
 * (+0x1D8) and per-kind slots (+0x25C, +0x260 work record, +0x264 particle list) hold
 * guest addresses (guest.h), read through HOST() and stored with GUEST(); so does the
 * record's parameter list (+0x10, model_data.h). +0x25C is the emitter's record block
 * (effect_owner_reset_spawn) and, in a child, this emitter task (GUEST(self): tasks are MEM1
 * blocks). The decomp's 8-byte pointers moved every member after +0x1C8 by 4 host bytes
 * or more; they are back at their retail offsets. The child's work record keeps the
 * host view particle_effect_task and model_effect_place_particle read (source task, cached texture list and
 * frame table as host pointers, the frame count effect_param_pairs_count's u32): it is allocated at
 * that host size, where the decomp allocated retail's 0x2C bytes. The particle list
 * keeps the decomp's host view (slot_list_allocate). The task header is the host SkiesTask
 * (task.h): the 8-byte link (retail +0x0C) sits at host +0x10..+0x18, so the decomp's
 * `u8 pad_10[8]` after it put the flags at host +0x20; without the pad the flags,
 * state and kind stay at +0x18..+0x1B, the priority at +0x20 and the owner in slot 0
 * at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Clears +0x170/+0x172; flag 0x20 or route mode 0xF force state 0xFF. State 0 resets
 * the spawn state (effect_owner_reset_spawn), creates the script state with callbacks effect_callback0_empty
 * (slot 0) and particle_emitter_callback13 (slot 13) and applies the descriptor for mode +-1; state 1
 * releases a finished cycle's particle list (playing its end sounds) and record block
 * and runs the script; state 2 applies the descriptor or stops the script's mode, runs
 * the script and, when pending, spawns an particle_effect_task child with its work record and
 * particle slot; a cycle without live children returns to state 1. States 3/0xFF
 * release everything and free the task; state 4 waits for input frame 0x36. Every pass
 * ends in effect_particles_run(link).
 */

/* The child's work record in particle_effect_task's (and model_effect_place_particle's) host view. */

static inline void setup_record(ModelParticleEmitterTaskObject *self, ModelParticleEmitterTaskRecord *record) {
    ModelParticleEmitterTaskOwner *owner;

    owner = self->owner_24;

    if (owner != 0 && record != 0) {
        record->self_00 = self;
        record->value_04 = MODEL_PARTICLE_EMITTER_TASK_INPUT(owner)->value_5C;
        record->resource_08 = object_texture_list(owner);
        record->entry_0C = effect_param_pairs_count(owner, 0x35);
        record->entry_10 = effect_parameter_address(owner, 0x35);
        record->field_1C = 0;
        record->field_14 = 0;
        record->index_18 = pair_table_second_word(record->entry_10, record->field_1C, record->entry_0C) + 1;
        record->x_20 = owner->x_50;
        record->y_24 = owner->y_54;
    }
}

void model_particle_emitter_task(ModelParticleEmitterTaskObject *self)
{
    ModelParticleEmitterTaskOwner *owner = self->owner_24;
    ModelParticleEmitterTaskObject *child;

    owner->field_172 = 0;
    owner->field_170 = 0;
    if ((self->flags_18 & 0x20) != 0) {
        self->state_19 = 0xFF;
    }
    if (main_mode_states[MAIN_MODE_FIELD] == 0xF) {
        self->state_19 = 0xFF;
    }
    switch (self->state_19) {
    case 0: {
        ModelParticleEmitterTaskInput *input;
        self->kind_1B = 0xFA;
        owner->field_26C = 1;
        effect_owner_reset_spawn(owner);
        actor_script_state_create(self);
        script_handler_install(owner, 0, effect_callback0_empty);
        script_handler_install(owner, 0xD, particle_emitter_callback13);
        if (owner->record_task_1D8 != 0) {
            RECORD_TASK(owner)->field_1A0 = 0;
        }
        input = MODEL_PARTICLE_EMITTER_TASK_INPUT(owner);
        if ((s32)(f32)__fabs((f32)input->mode_44) == 1) {
            effect_attach_record_apply(owner, input->transform_24);
        }
        self->state_19 = 1;
        /* fallthrough */
    }
    case 1:
        if (owner->field_264 != 0) {
            f32 sound;
            slot_list_free(HOST(owner->field_264), owner->slots_236);
            owner->field_264 = 0;
            sound = MODEL_PARTICLE_EMITTER_TASK_INPUT(owner)->sound_D0;
            if (route_chain_list_word(owner, 0) != 0) {
                ((void (*)(s32, ModelParticleEmitterTaskOwner *, f32))actor_route_animation)(0, owner, sound);
            }
            if (route_chain_list_word(owner, 1) != 0) {
                route_object_refresh_chain_word(1, owner);
            }
        }
        if (owner->resource_25C != 0) {
            texcoord_table_free(HOST(owner->resource_25C));
            owner->resource_25C = 0;
        }
        script_actor_step(owner);
        break;
    case 2: {
        ModelParticleEmitterTaskInput *input = MODEL_PARTICLE_EMITTER_TASK_INPUT(owner);
        ModelParticleEmitterTaskRecordTask *task = RECORD_TASK(owner);
        s32 mode = (s32)(f32)__fabs((f32)input->mode_44);
        if (mode == 1) {
            effect_attach_record_apply(owner, input->transform_24);
        } else if (mode == 0 && (task->mode_178 == 1 || task->mode_178 == 3)) {
            if (owner->pending_1FA == 0) {
                task->mode_178 = 2;
                attached_actor_pose(owner);
            }
            task->mode_178 = 0;
            owner->field_16C = 0;
        }
        script_actor_step(owner);
        effect_object_resolve_placement(owner);
        if (owner->pending_1FA == 1) {
            ModelParticleEmitterTaskRecord *record;
            s32 flags;
            effect_owner_reset_spawn(owner);
            child = effect_child_spawn(self, particle_effect_task, owner->value_178,
                                (TrailBurstEmitterTaskMid *)HOST(owner->mid_1C8));
            /* Retail allocates the record's 0x2C bytes; its host view is larger. */
            child->owner_24->record_260 = GUEST(arena_allocate_counted_list0(1, sizeof(ModelParticleEmitterTaskRecord)));
            /* The child's +0x25C holds this emitter task (GUEST(self)). */
            child->owner_24->resource_25C = GUEST(self);
            record = (ModelParticleEmitterTaskRecord *)HOST(child->owner_24->record_260);
            child->owner_24->slot_238 = slot_list_insert(HOST(owner->field_264), child, owner->slots_236);
            setup_record(self, record);
            owner->pending_1FA = 0;
            owner->count_232++;
            child->owner_24->field_176 = MODEL_PARTICLE_EMITTER_TASK_INPUT(child->owner_24)->flags_18;
            input = MODEL_PARTICLE_EMITTER_TASK_INPUT(owner);
            if ((s32)input->frame_00 > 3) {
                flags = input->flags_10;
            } else {
                flags = 0;
            }
            if (flags >= 0) {
                child->priority_20 = -1000.0f;
            }
        }
        if (owner->count_232 == 0) {
            owner->active_1FB = 1;
            owner->pending_1FA = 1;
            self->state_19 = 1;
        }
        break;
    }
    case 3:
    case 0xFF:
        actor_script_state_free(owner);
        slot_list_free(HOST(owner->field_264), owner->slots_236);
        if (owner->resource_25C != 0) {
            texcoord_table_free(HOST(owner->resource_25C));
        }
        owner->field_264 = 0;
        owner->record_260 = 0;
        owner->resource_25C = 0;
        route_task_release(self);
        break;
    case 4:
        if (MODEL_PARTICLE_EMITTER_TASK_INPUT(owner)->frame_00 >= 0x36) {
            self->state_19 = 0;
        }
        break;
    case 0xFE:
        break;
    }
    effect_particles_run(self->field_0C);
}

/* --- 0x800AC44C: restart an emitter and start its inner task --- */

/*
 * emitter_inner_start: restart an emitter and start its inner task.
 *
 * Game: sets the task state to 1 and moves the inner task (+0x25C) from state 1 to 2.
 * In: the task.
 * Out: none.
 * Side effects: writes both states.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void emitter_inner_start(EmitterInnerStartOwner *owner) {
    Inner *inner;
    owner->state = 1;
    inner = ((Inner *)skies_host_address(owner->container->inner));
    if (inner->state == 1) {
        inner->state = 2;
    }
}

/* --- 0x800AC474: geometry particle emitter task --- */

#define GEOMETRY_PARTICLE_EMITTER_TASK_INPUT(owner) \
    ((GeometryParticleEmitterTaskInput *)HOST(((TrailBurstEmitterTaskMid *)HOST((owner)->mid_1C8))->input_10))

/*
 * Departure from the decomp: the owner
 * and its child's object (0x270-byte actor payloads) keep their retail layout, so their
 * input record (+0x1C8, the field record's shape), script state (+0x1D8) and per-kind
 * slots (+0x25C, +0x260 storage record, +0x264) hold guest addresses (guest.h), read
 * through HOST() and stored with GUEST(); so does the record's parameter list (+0x10,
 * model_data.h). +0x25C holds a task: the last child in the emitter, the emitter in a
 * child (GUEST(task): tasks are MEM1 blocks). The decomp's 8-byte pointers moved every
 * member after +0x1C8 by 4 host bytes or more; they are back at their retail offsets.
 * The child's storage record keeps the host view geometry_particle_child_task reads (source task,
 * cached texture list and frame table as host pointers, the frame count effect_param_pairs_count's
 * u32): it is allocated at that host size, where the decomp allocated retail's 0x2C
 * bytes. The task header is the host SkiesTask (task.h): the 8-byte link (retail
 * +0x0C) sits at host +0x10..+0x18, so the decomp's `u8 pad_10[8]` after it put the
 * flags at host +0x20; without the pad the flags, state and kind stay at
 * +0x18..+0x1B and the owner in slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Clears +0x170/+0x172; flag 0x20 or route mode 0xF force state 0xFF. State 0 marks the
 * owner and resets its counters, creates the script state with callbacks effect_callback0_empty
 * (slot 0) and emitter_inner_start (slot 13) and falls into state 1, which steps the owner
 * (effect_object_resolve_placement) and runs the script. State 2, when pending, spawns an geometry_particle_child_task
 * child with its storage record (this task, the parameter word +0x38, texture list,
 * frame table and count, first delay, the owner's +0x50/+0x54); with no live children
 * it returns to state 1. States 3/0xFF free the script state and the task; state 4
 * waits for input frame 0x30. Every pass ends in effect_particles_run(link).
 */

/* The child's storage record in geometry_particle_child_task's host view. */

static inline void geometry_particle_emitter_task_setup_record(GeometryParticleEmitterTaskObject *self, GeometryParticleEmitterTaskObject *child) {
    GeometryParticleEmitterTaskRecord *record;
    GeometryParticleEmitterTaskOwner *owner;

    owner = self->owner_24;
    record = (GeometryParticleEmitterTaskRecord *)HOST(child->owner_24->record_260);

    if (owner != 0 && record != 0) {
        record->self_00 = self;
        record->value_04 = GEOMETRY_PARTICLE_EMITTER_TASK_INPUT(owner)->value_38;
        record->resource_08 = object_texture_list(owner);
        record->entry_0C = effect_param_pairs_count(owner, 0x2F);
        record->entry_10 = effect_parameter_address(owner, 0x2F);
        record->field_1C = 0;
        record->field_14 = 0;
        record->index_18 = pair_table_second_word(record->entry_10, record->field_1C, record->entry_0C) + 1;
        record->x_20 = owner->x_50;
        record->y_24 = owner->y_54;
    }
}

void geometry_particle_emitter_task(GeometryParticleEmitterTaskObject *self) {
    GeometryParticleEmitterTaskOwner *owner = self->owner_24;
    GeometryParticleEmitterTaskObject *child;

    owner->field_172 = 0;
    owner->field_170 = 0;
    if ((self->flags_18 & 0x20) != 0) {
        self->state_19 = 0xFF;
    }
    if (main_mode_states[MAIN_MODE_FIELD] == 0xF) {
        self->state_19 = 0xFF;
    }

    switch (self->state_19) {
    case 0:
        self->kind_1B = 0xFA;
        owner->field_26C = 1;
        owner->active_1FB = 0;
        owner->pending_1FA = 1;
        owner->count_232 = 0;
        owner->field_21C = 0;
        owner->delay_1FC = 0;
        actor_script_state_create(self);
        script_handler_install(owner, 0, effect_callback0_empty);
        script_handler_install(owner, 0xD, emitter_inner_start);
        if (owner->record_task_1D8 != 0) {
            ((GeometryParticleEmitterTaskRecordTask *)HOST(owner->record_task_1D8))->field_1A0 = 0;
        }
        self->state_19 = 1;
        /* fallthrough */
    case 1:
        effect_object_resolve_placement(owner);
        if (script_actor_step(owner) == 0) {
            owner->active_1FB = 0;
        }
        break;
    case 2:
        effect_object_resolve_placement(owner);
        if (owner->pending_1FA == 1) {
            child = effect_child_spawn(self, geometry_particle_child_task, owner->value_178,
                                (TrailBurstEmitterTaskMid *)HOST(owner->mid_1C8));
            /* Retail allocates the record's 0x2C bytes; its host view is larger. */
            child->owner_24->record_260 = GUEST(arena_allocate_counted_list0(1, sizeof(GeometryParticleEmitterTaskRecord)));
            child->owner_24->child_25C = GUEST(self);
            geometry_particle_emitter_task_setup_record(self, child);
            owner->child_25C = GUEST(child);
            owner->pending_1FA = 0;
            owner->count_232++;
        }
        if (owner->count_232 == 0) {
            owner->active_1FB = 1;
            owner->pending_1FA = 1;
            self->state_19 = 1;
        } else {
            script_actor_step(owner);
            effect_object_resolve_placement(owner);
        }
        break;
    case 3:
    case 0xFF:
        actor_script_state_free(owner);
        owner->field_264 = 0;
        owner->record_260 = 0;
        owner->child_25C = 0;
        route_task_release(self);
        break;
    case 4:
        if (GEOMETRY_PARTICLE_EMITTER_TASK_INPUT(owner)->frame_00 >= 0x30) {
            self->state_19 = 0;
        }
        break;
    case 0xFE:
        break;
    }
    effect_particles_run(self->field_0C);
}

/* --- 0x800AC728: set up a smoke emitter and its spawn record --- */

#define SMOKE_EMITTER_SETUP_INPUT(owner) \
    ((SmokeEmitterSetupInput *)HOST(((TrailBurstEmitterTaskMid *)HOST((owner)->mid_1C8))->input_10))

/*
 * Departure from the decomp: the owner (a 0x270-byte actor payload) keeps its retail layout, so its
 * texture list (+0x100), input record (+0x1C8, the field record's shape) and per-kind
 * slots (+0x25C spawn slots, +0x264 particle list) hold guest addresses (guest.h),
 * read through HOST() and stored with GUEST(); so does the record's parameter list
 * (+0x10, model_data.h). The decomp's 8-byte pointers moved every member after +0x100
 * by 4 host bytes or more; they are back at their retail offsets. The spawn record
 * (+0x260, 0x7C bytes from smoke_emitter_task, copied whole into every child) keeps its
 * retail layout, as particle_burst_emitter_setup's does: its counter (+0x00), origin (+0x04) and angles
 * (+0x08) pointers into the owner, its texture list (+0x5C) and its frame table
 * (+0x64, inside the parameter list) are guest addresses, and its frame count (+0x60,
 * effect_param_pairs_count's u32 answer) is a word. The spawn slots (0x18 bytes each) have no
 * pointers; the particle list keeps the decomp's host view (slot_list_allocate).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Allocates count_22C spawn slots, copies the radius, child delay, spread and repeat
 * delay from the parameters, fills the spawn record (motion, angles, fade and lifetime
 * words, frame table and count, texture list, origin/angles/counter pointers), lays
 * the slots out on a circle (evenly or at random angles), takes the offset transform
 * in mode 1 and sizes the particle list from the lifetime and child delay.
 */

void smoke_emitter_setup(SmokeEmitterSetupOwner *owner, SmokeEmitterSetupRecord *record)
{
    f32 scale = SMOKE_EMITTER_SETUP_INPUT(owner)->scale_48;
    SmokeEmitterSetupEntry *entry;
    s32 mode;
    s32 i;
    s32 angle;
    s32 slots;
    f32 spread;

    owner->count_22C = SMOKE_EMITTER_SETUP_INPUT(owner)->count_4C;
    if (owner->count_22C != 0) {
        owner->entries_25C = GUEST(arena_allocate_counted_list0(1, owner->count_22C * 0x18));
    }
    entry = (SmokeEmitterSetupEntry *)HOST(owner->entries_25C);
    mode = SMOKE_EMITTER_SETUP_INPUT(owner)->spread_mode_50;
    owner->value_258 = SMOKE_EMITTER_SETUP_INPUT(owner)->value_54;
    owner->value_22E = SMOKE_EMITTER_SETUP_INPUT(owner)->value_80;
    owner->value_230 = SMOKE_EMITTER_SETUP_INPUT(owner)->value_84;
    if (owner->value_22E == 0) {
        owner->value_22E = 1;
    }
    owner->delay_1FC = SMOKE_EMITTER_SETUP_INPUT(owner)->delay_90 != 0 ? SMOKE_EMITTER_SETUP_INPUT(owner)->delay_90 : -1;
    record->x_24 = SMOKE_EMITTER_SETUP_INPUT(owner)->x_58;
    record->y_28 = SMOKE_EMITTER_SETUP_INPUT(owner)->y_5C;
    record->z_2C = SMOKE_EMITTER_SETUP_INPUT(owner)->z_60;
    record->w_30 = SMOKE_EMITTER_SETUP_INPUT(owner)->w_64;
    record->pitch_3C = (s32)(182.04445f * SMOKE_EMITTER_SETUP_INPUT(owner)->pitch_68);
    record->yaw_40 = (s32)(182.04445f * SMOKE_EMITTER_SETUP_INPUT(owner)->yaw_6C);
    record->value_44 = SMOKE_EMITTER_SETUP_INPUT(owner)->value_70;
    record->value_48 = SMOKE_EMITTER_SETUP_INPUT(owner)->value_74;
    record->value_4C = SMOKE_EMITTER_SETUP_INPUT(owner)->value_78;
    record->value_50 = SMOKE_EMITTER_SETUP_INPUT(owner)->value_7C;
    record->value_54 = SMOKE_EMITTER_SETUP_INPUT(owner)->value_88;
    if (record->value_54 == 0.0f) {
        record->value_54 = 1.0f;
    }
    record->value_58 = SMOKE_EMITTER_SETUP_INPUT(owner)->value_8C;
    record->entry_64 = GUEST(effect_parameter_address(owner, 0x24));
    record->entry_60 = effect_param_pairs_count(owner, 0x24);
    record->resource_5C = owner->texture_100;
    record->field_70 = 0;
    record->field_68 = 0;
    record->index_6C = pair_table_second_word(HOST(record->entry_64), record->field_70, record->entry_60);
    record->value_74 = 16.0f;
    record->value_78 = 16.0f;
    record->position_04 = GUEST(&owner->position_24C);
    record->values_08 = GUEST(&owner->value_20C);
    owner->counter_232 = 0;
    record->counter_00 = GUEST(&owner->counter_232);
    owner->active_1FB = 0;
    owner->pending_1FA = 0;
    for (i = 0, angle = 0; i < owner->count_22C; entry++, i++) {
        Vec3f base = smoke_emitter_setup_base;
        if (i == 0) {
            entry->value_10 = 0;
        } else {
            entry->value_10 = (s32)((f32)owner->value_230 * (0.000030517578f * (f32)game_rand()));
        }
        if (mode == 1) {
            point_on_horizontal_circle(entry, &base, scale, (s32)(360.0f * (0.000030517578f * (f32)game_rand())));
        } else {
            point_on_horizontal_circle(entry, &base, scale, angle);
            angle += 0x168 / owner->count_22C;
        }
    }
    if (SMOKE_EMITTER_SETUP_INPUT(owner)->mode_44 == 1) {
        owner->x_B4 = SMOKE_EMITTER_SETUP_INPUT(owner)->x_2C;
        owner->y_B8 = SMOKE_EMITTER_SETUP_INPUT(owner)->y_30;
        owner->z_BC = SMOKE_EMITTER_SETUP_INPUT(owner)->z_34;
        owner->value_C0 = SMOKE_EMITTER_SETUP_INPUT(owner)->value_38;
        owner->value_C4 = SMOKE_EMITTER_SETUP_INPUT(owner)->value_3C;
        owner->value_C8 = SMOKE_EMITTER_SETUP_INPUT(owner)->value_40;
        owner->field_16C = 1;
    } else {
        owner->x_B4 = owner->y_B8 = owner->z_BC = 0.0f;
        owner->value_C0 = owner->value_C4 = owner->value_C8 = 0;
        owner->field_16C = 0;
    }
    spread = (f32)fn_8026216C((f32)record->value_4C / (f32)(s32)owner->value_22E) + 1.0f;
    slots = (s32)(f32)fn_8026216C(spread * (f32)owner->count_22C);
    owner->field_264 = GUEST(slot_list_allocate(slots));
    owner->count_236 = slots;
}

/* --- 0x800ACBC8: smoke emitter task --- */

#define CONTAINER(owner) ((SmokeEmitterTaskContainer *)HOST((owner)->container_1C8))

#define SETTINGS(owner) ((Settings *)HOST(CONTAINER(owner)->settings_10))

#define SMOKE_EMITTER_TASK_RESOURCE(owner) ((ParticleEffectTaskResource *)HOST((owner)->resource_100))

#define HOLDER(owner) ((Holder7C *)HOST((owner)->holder_260))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the owner and its
 * children's objects (0x270-byte actor payloads) keep their retail layout, so their
 * texture list (+0x100), input record (+0x1C8, the field record's shape), script
 * state (+0x1D8) and per-kind slots (+0x25C, +0x260 spawn record, +0x264 particle
 * list) hold guest addresses (guest.h), read through HOST() and stored with GUEST();
 * so does the record's parameter list (+0x10, model_data.h). +0x25C is the spawn slot
 * array in the emitter and the emitter task in a child (GUEST(task): tasks are MEM1
 * blocks). The spawn record keeps its retail 0x7C layout (smoke_emitter_setup), so the
 * allocation by sizeof and the whole-record copy into every child stay 0x7C bytes,
 * and its origin (+0x04) and direction (+0x08) pointers into the owner are guest
 * addresses. A texture list is {entries, count} in retail words, so the word tested at
 * entry +0x08 is 32-bit. The decomp's 8-byte pointers moved every member after +0x100
 * by 4 host bytes or more; they are back at their retail offsets. The particle list
 * and the spawn slots keep the decomp's host views. The task header is the host
 * SkiesTask (task.h): the 8-byte link (retail +0x0C) sits at host +0x10..+0x18, so the
 * decomp's `u8 pad_10[8]` after it put the flags at host +0x20; without the pad the
 * flags, state and kind stay at +0x18..+0x1B, the priority at +0x20 and the owner in
 * slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0 waits (state 4) for settings frame 0x25, creates the script state with
 * callbacks effect_callback0_empty (slot 0) and particle_emitter_callback13 (slot 13), applies the descriptor for
 * mode +-1, takes the texture list and allocates and fills the spawn record
 * (smoke_emitter_setup); state 1 frees stale spawn slots and runs the script; state 2 applies
 * the descriptor or stops the script's mode, restarts the cycle when pending, re-arms
 * the slots when the delay expires, else spawns an smoke2_child_particle_task child with a copy of
 * the spawn record for every slot whose countdown reached zero. States 3/0xFF release
 * everything and free the task. Every pass ends in effect_particles_run(link).
 */

/* Null-safe allocation release boundary visible in retail's nested checks. */
static inline void release_allocation(void *allocation) {
    if (allocation != 0) arena_free_list0(allocation);
}
static inline void clear_slots(SmokeEmitterTaskOwner *owner) {
    if (owner->link_25C != 0) {
        arena_free_list0(HOST(owner->link_25C));
        owner->link_25C = 0;
    }
}

/*
 * Emitter task: state 0 initialises the owner (callbacks, resource, a fresh
 * 0x7C spawn record), state 1 idles, state 2 runs the emitter (re-arming the
 * per-slot countdowns when the delay expires and spawning an smoke2_child_particle_task child
 * for every slot whose countdown reached zero), states 3/0xFF release
 * everything and state 4 waits for the frame threshold.
 */
void smoke_emitter_task(SmokeEmitterTaskTask *task) {
    Holder7C *child_holder;
    RecordTask *record_task;
    f32 saved_x;
    f32 saved_y;
    f32 saved_z;
    u32 saved_44;
    u32 saved_48;
    u32 saved_4C;
    SpawnSlot *spawn_slot;
    SmokeEmitterTaskOwner *owner;
    SmokeEmitterTaskTask *child;
    SpawnSlot *slots;
    Holder7C *holder;
    s32 spawn_index;

    owner = task->owner_24;
    owner->field_172 = 0;
    owner->field_170 = 0;
    if ((task->flags_18 & 0x20) != 0) task->state_19 = 0xFF;
    if (main_mode_states[MAIN_MODE_FIELD] == 0xF) task->state_19 = 0xFF;

    switch (task->state_19) {
    case 0:
        task->priority_1B = 0xFA;
        owner->marker_26C = 1;
        if (SETTINGS(owner)->frame_00 < 0x25) {
            task->state_19 = 4;
            break;
        }
        actor_script_state_create(task);
        script_handler_install(owner, 0, effect_callback0_empty);
        script_handler_install(owner, 0xD, particle_emitter_callback13);
        record_task = (RecordTask *)HOST(owner->record_task_1D8);
        if (record_task != 0) record_task->ready_1A0 = 0;
        {
            Settings *settings = SETTINGS(owner);
            f32 magnitude = __fabs((f32)settings->mode_044);
            if ((s32)magnitude == 1) effect_attach_record_apply(owner, settings->descriptor_024);
        }
        owner->resource_100 = GUEST(object_texture_list(owner));
        if (owner->resource_100 != 0) texture_cache_register_list(SMOKE_EMITTER_TASK_RESOURCE(owner));
        {
            Holder7C *allocated = (Holder7C *)arena_allocate_counted_list0(1, sizeof(Holder7C));
            smoke_emitter_setup(owner, allocated);
            owner->link_25C = 0;
            owner->resource_list_264 = 0;
            owner->holder_260 = GUEST(allocated);
        }
        task->state_19 = 1;
        /* fall through */
    case 1:
        if (owner->link_25C != 0) {
            clear_slots(owner);
            owner->link_25C = 0;
        }
        script_actor_step(owner);
        break;

    case 2:
        slots = (SpawnSlot *)HOST(owner->link_25C);
        holder = HOLDER(owner);
        record_task = (RecordTask *)HOST(owner->record_task_1D8);
        {
            Settings *settings = SETTINGS(owner);
            f32 magnitude = __fabs((f32)settings->mode_044);
            s32 mode = (s32)magnitude;
            if (mode == 1) {
                effect_attach_record_apply(owner, settings->descriptor_024);
            } else if (mode == 0 &&
                       (record_task->state_178 == 1 || record_task->state_178 == 3)) {
                if (owner->pending_1FA == 0) {
                    record_task->state_178 = 2;
                    attached_actor_pose(owner);
                }
                record_task->state_178 = 0;
                owner->field_16C = 0;
            }
        }
        script_actor_step(owner);
        if (owner->pending_1FA == 1) {
            slot_list_free(HOST(owner->resource_list_264), owner->resource_count_236);
            smoke_emitter_setup(owner, holder);
            owner->pending_1FA = 0;
            slots = (SpawnSlot *)HOST(owner->link_25C);
        }
        effect_object_resolve_placement(owner);
        if (owner->delay_1FC > 0) {
            owner->delay_1FC--;
        } else if (owner->delay_1FC == 0) {
            SpawnSlot *slot;
            s32 delay_index;
            if (owner->live_child_count_232 != 0) break;
            slot = slots;
            for (delay_index = 0; delay_index < owner->slot_count_22C;
                 slot++, delay_index++) {
                if (delay_index == 0) {
                    slot->countdown_10 = 0;
                } else {
                    slot->countdown_10 = (s32)((f32)owner->random_range_230 *
                                               ((1.0f / 32768.0f) * (f32)game_rand()));
                }
            }
            owner->delay_1FC = SETTINGS(owner)->delay_090 != 0
                                   ? SETTINGS(owner)->delay_090
                                   : -1;
            owner->active_1FB = 1;
            owner->pending_1FA = 1;
            task->state_19 = 1;
            break;
        }

        spawn_slot = slots;
        for (spawn_index = 0; spawn_index < owner->slot_count_22C;
             spawn_slot++, spawn_index++) {
            if (spawn_slot->countdown_10 == 0) {
                saved_x = owner->child_position_038.x;
                saved_y = owner->child_position_038.y;
                saved_z = owner->child_position_038.z;
                saved_44 = owner->child_values_044[0];
                saved_48 = owner->child_values_044[1];
                saved_4C = owner->child_values_044[2];
                child = effect_child_spawn(task, smoke2_child_particle_task,
                                    owner->child_kind_178, CONTAINER(owner));
                child->owner_24->holder_260 =
                    GUEST(arena_allocate_counted_list0(1, sizeof(Holder7C)));
                child->owner_24->resource_index_238 =
                    (u16)slot_list_insert(HOST(owner->resource_list_264), child,
                                     owner->resource_count_236);
                child_holder = HOLDER(child->owner_24);
                *child_holder = *holder;
                child_holder->value_68 = 0;
                child_holder->value_6C = holder->value_6C;
                child_holder->base_24 += child_holder->range_28 *
                                         ((1.0f / 32768.0f) * (f32)game_rand());
                child_holder->base_2C += child_holder->range_30 *
                                         ((1.0f / 32768.0f) * (f32)game_rand());
                child->value_20 = -200.0f;
                if (SETTINGS(owner)->optional_mode_050 == 1) {
                    f32 scale = SETTINGS(owner)->scale_048;
                    Vec3f base = smoke_emitter_base;
                    s32 angle = (s32)(360.0f *
                                      ((1.0f / 32768.0f) * (f32)game_rand()));
                    point_on_horizontal_circle(&spawn_slot->offset_00, &base, scale, angle);
                }
                child->owner_24->child_position_038.x =
                    owner->position_24C.x + spawn_slot->offset_00.x;
                child->owner_24->child_position_038.y =
                    owner->position_24C.y + spawn_slot->offset_00.y;
                child->owner_24->child_position_038.z =
                    owner->position_24C.z + spawn_slot->offset_00.z;
                holder->origin_04 = GUEST(&owner->position_24C);
                holder->direction_08 = GUEST(&owner->direction_20C);
                point_push_from_origin(&child->owner_24->child_position_038, HOST(holder->origin_04),
                            owner->random_scale_258 *
                                ((1.0f / 32768.0f) * (f32)game_rand()));
                child->owner_24->link_25C = GUEST(task);
                spawn_slot->countdown_10 = owner->child_delay_22E;
                owner->child_position_038.x = saved_x;
                owner->child_position_038.y = saved_y;
                owner->child_position_038.z = saved_z;
                owner->child_values_044[0] = saved_44;
                owner->child_values_044[1] = saved_48;
                owner->child_values_044[2] = saved_4C;
            } else {
                spawn_slot->countdown_10--;
            }
        }
        break;

    case 3:
    case 0xFF:
        actor_script_state_free(owner);
        slot_list_free(HOST(owner->resource_list_264), owner->resource_count_236);
        if (owner->resource_100 != 0 &&
            ((ResourceInner *)HOST(SMOKE_EMITTER_TASK_RESOURCE(owner)->inner_00))->field_08 != 0) {
            texture_cache_release_list(SMOKE_EMITTER_TASK_RESOURCE(owner), 0);
        }
        slots = (SpawnSlot *)HOST(owner->link_25C);
        holder = HOLDER(owner);
        if (slots != 0) {
            release_allocation(slots);
        }
        if (holder != 0) {
            release_allocation(holder);
        }
        owner->resource_list_264 = 0;
        owner->holder_260 = 0;
        owner->link_25C = 0;
        route_task_release(task);
        break;

    case 4:
        if (SETTINGS(owner)->frame_00 >= 0x25) task->state_19 = 0;
        break;

    case 0xFE:
        break;
    }

    effect_particles_run(task->link_0C);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800AD300: route callback slot 13 of the particle burst task (particle_burst_emitter_task) --- */

/* Route callback slot 13 of the particle burst task (particle_burst_emitter_task): loads
 * owner +0x1FC from input word +0x6C (0xFFFF when zero) and sets state 1. */
void particle_burst_callback13(ParticleBurstCallback13Obj *obj) {
    ParticleBurstCallback13Owner *owner = obj->owner_24;
    unsigned int value = (unsigned int)-1;
    unsigned int next;

    if ((next = ((ParticleBurstCallback13Leaf *)skies_host_address(((ParticleBurstCallback13Mid *)skies_host_address(owner->mid_1c8))->leaf_10))->value_6c) != 0) {
        value = next;
    }

    owner->value_1fc = value;
    obj->flag_19 = 1;
}

/* --- 0x800AD330: script slot-0 callback of the particle burst emitter: spawn a burst child per ready spawn slot --- */

#define PARAMETERS(owner) \
    ((Parameters *)HOST(((Controller *)HOST((owner)->controller))->parameters))

#define EFFECT(owner) ((Effect *)HOST((owner)->effect))

/*
 * Departure from the decomp: the owner and the
 * emitter's and children's objects (0x270-byte actor payloads) keep their retail
 * layout, so their input record (+0x1C8, the field record's shape), script state
 * (+0x1D8) and per-kind slots (+0x25C spawn slots, +0x260 spawn record) hold guest
 * addresses (guest.h), read through HOST() and stored with GUEST(); so do the
 * record's parameter list (+0x10, model_data.h) and the script state's task (+0x04).
 * A child's +0x25C holds the emitter task (GUEST(emitter): tasks are MEM1 blocks). The
 * spawn record keeps its retail 0x7C layout (particle_burst_emitter_setup): its origin (+0x04) and
 * angles (+0x08) pointers into the emitter's object are guest addresses. The decomp's
 * 8-byte pointers moved every member after +0x1C8 by 4 host bytes or more; they are
 * back at their retail offsets. The emitter task has the host SkiesTask header
 * (task.h): state at +0x19, its object in slot 0 at host +0x28, where the decomp's
 * declaration already puts them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Takes the emitter task from the owner's script state; unless the emitter is in
 * state 1, every spawn slot whose countdown is 0 spawns an particle_burst_child_task child with a
 * copy of the spawn record (particle_burst_state_copy_jittered), placed at the emitter's transformed origin
 * plus the slot offset and pushed out by a random radius, and reloads the countdown;
 * other slots count down.
 */

void particle_burst_spawn_children(ParticleBurstSpawnChildrenOwner *owner)
{
    float matrix[4][4];
    Vec3f point;
    ParticleBurstSpawnChildrenTask *child;
    ParticleBurstSpawnChildrenEntry *entry;
    ParticleBurstSpawnChildrenTask *emitter;
    ParticleBurstSpawnChildrenEntry *base;
    Effect *effect;
    int i;

    i = 0;
    if (owner->attachment != 0) {
        emitter = (ParticleBurstSpawnChildrenTask *)HOST(((Attachment *)HOST(owner->attachment))->task);
    } else {
        return;
    }
    if (emitter == 0) {
        return;
    }
    base = (ParticleBurstSpawnChildrenEntry *)HOST(emitter->data->resource);
    effect = EFFECT(emitter->data);
    if (emitter->state != 1) {
        entry = base;
        for (; i < emitter->data->count; entry++, i++) {
            if (entry->countdown == 0) {
                child = effect_child_spawn(emitter, particle_burst_child_task, owner->id, (Controller *)HOST(owner->controller));
                child->data->effect = GUEST(arena_allocate_counted_list0(1, 0x7C));
                particle_burst_state_copy_jittered(effect, EFFECT(child->data));
                point = particle_burst_child_origin;
                render_matrix_set_identity(matrix);
                render_matrix_translate(matrix, owner->position.x, owner->position.y, owner->position.z);
                render_matrix_rotate_zyx(matrix, owner->rotation.x, owner->rotation.y, owner->rotation.z);
                render_matrix_translate(matrix, owner->offset.x, owner->offset.y, owner->offset.z);
                render_matrix_rotate_zyx(matrix, owner->offset_rotation.x, owner->offset_rotation.y, owner->offset_rotation.z);
                render_matrix_transform_point(matrix, &point, &emitter->data->result_position);
                matrix_to_rotation_angles(matrix, &emitter->data->result_angles);
                child->data->position.x = emitter->data->result_position.x + entry->offset.x;
                child->data->position.y = emitter->data->result_position.y + entry->offset.y;
                child->data->position.z = emitter->data->result_position.z + entry->offset.z;
                effect->origin = GUEST(&emitter->data->result_position);
                effect->angles = GUEST(&emitter->data->result_angles);
                point_push_from_origin(&child->data->position, HOST(effect->origin),
                    emitter->data->radius * (3.0517578e-5f * game_rand()));
                /* The child's +0x25C holds the emitter task (particle_burst_child_task only clears it). */
                child->data->resource = GUEST(emitter);
                if (PARAMETERS(owner)->flags & 0x80000) {
                    child->data->variant = PARAMETERS(child->data)->flags;
                }
                entry->countdown = emitter->data->cooldown;
            } else {
                entry->countdown--;
            }
        }
    }
}

/* --- 0x800AD588: copy a burst particle's spawn state with random spread --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * particle_burst_state_copy_jittered: copy a burst particle's spawn state with random spread.
 *
 * Game: copies the fields and adds a random amount, scaled by the fields beside them, to +0x24 and
 *   +0x2C.
 * In: source, destination.
 * Out: none.
 * Side effects: writes the destination; draws random numbers.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void particle_burst_state_copy_jittered(ParticleBurstStateCopyJitteredState *src, ParticleBurstStateCopyJitteredState *dst) {
    dst->field_24 = src->field_24;
    dst->field_28 = src->field_28;
    dst->field_2c = src->field_2c;
    dst->field_30 = src->field_30;
    dst->field_34 = src->field_34;
    dst->field_38 = src->field_38;
    dst->field_44 = src->field_44;
    dst->field_48 = src->field_48;
    dst->field_4c = src->field_4c;
    dst->field_50 = src->field_50;
    dst->field_54 = src->field_54;
    dst->field_58 = src->field_58;
    dst->field_64 = src->field_64;
    dst->field_60 = src->field_60;
    dst->field_5c = src->field_5c;
    dst->field_70 = src->field_70;
    dst->field_74 = src->field_74;
    dst->field_78 = src->field_78;
    dst->field_04 = src->field_04;
    dst->field_08 = src->field_08;
    dst->field_00 = src->field_00;
    dst->field_68 = 0;
    dst->field_6c = src->field_6c;

    dst->field_24 += dst->field_28 * (3.0517578e-5f * game_rand());
    dst->field_2c += dst->field_30 * (3.0517578e-5f * game_rand());
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800AD6D8: set up a particle burst emitter and its spawn record --- */

#define PARTICLE_BURST_EMITTER_SETUP_INPUT(owner) \
    ((ParticleBurstEmitterSetupInput *)HOST(((TrailBurstEmitterTaskMid *)HOST((owner)->mid_1C8))->input_10))

/*
 * Departure from the decomp: the owner (a 0x270-byte actor payload) keeps its retail layout, so
 * its input record (+0x1C8, the field record's shape) and spawn slot array (+0x25C)
 * slots hold guest addresses (guest.h), and so does the record's parameter list
 * (+0x10, model_data.h). The decomp's 8-byte pointers moved every member after +0x1C8
 * by 4 host bytes; they are back at their retail offsets. The spawn record (+0x260,
 * arena_allocate_counted_list0(1, 0x7C) in particle_burst_emitter_task) keeps its retail 0x7C-byte layout too: retail
 * allocates it at that size and particle_burst_state_copy_jittered copies it word by word at retail offsets,
 * so its counter (+0x00), origin (+0x04) and angles (+0x08) pointers into the owner,
 * its texture list (+0x5C) and its frame table (+0x64, inside the parameter list)
 * are guest addresses, and its frame count (+0x60, effect_param_pairs_count's u32 answer) is a
 * word. The spawn slots (0x18 bytes each) have no pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Allocates count_22C spawn slots, copies the emitter's radius, child delay, spread
 * and repeat delay from the parameters, fills the spawn record (motion, fade and
 * lifetime words, frame table and count, texture list, origin and angles pointers,
 * the owner's live child counter) and lays the slots out on a circle, evenly or at
 * random angles (mode 1).
 */

void particle_burst_emitter_setup(ParticleBurstEmitterSetupOwner *owner, ParticleBurstEmitterSetupRecord *record) {
    f32 scale = PARTICLE_BURST_EMITTER_SETUP_INPUT(owner)->scale_24;
    SmokeEmitterSetupEntry *entries;
    s32 mode;
    s32 i;
    s32 angle;

    owner->count_22C = PARTICLE_BURST_EMITTER_SETUP_INPUT(owner)->count_28;
    if (owner->count_22C != 0) {
        owner->entries_25C = GUEST(arena_allocate_counted_list0(1, owner->count_22C * 0x18));
    }
    entries = (SmokeEmitterSetupEntry *)HOST(owner->entries_25C);
    mode = PARTICLE_BURST_EMITTER_SETUP_INPUT(owner)->mode_2C;
    owner->value_258 = PARTICLE_BURST_EMITTER_SETUP_INPUT(owner)->value_30;
    owner->value_22E = PARTICLE_BURST_EMITTER_SETUP_INPUT(owner)->value_5C;
    owner->value_230 = PARTICLE_BURST_EMITTER_SETUP_INPUT(owner)->value_60;
    if (owner->value_22E == 0) {
        owner->value_22E = 1;
    }
    owner->delay_1FC = PARTICLE_BURST_EMITTER_SETUP_INPUT(owner)->value_6C != 0 ? PARTICLE_BURST_EMITTER_SETUP_INPUT(owner)->value_6C : -1;
    record->x_24 = PARTICLE_BURST_EMITTER_SETUP_INPUT(owner)->x_34;
    record->y_28 = PARTICLE_BURST_EMITTER_SETUP_INPUT(owner)->y_38;
    record->z_2C = PARTICLE_BURST_EMITTER_SETUP_INPUT(owner)->z_3C;
    record->w_30 = PARTICLE_BURST_EMITTER_SETUP_INPUT(owner)->w_40;
    record->value_34 = PARTICLE_BURST_EMITTER_SETUP_INPUT(owner)->value_44;
    record->value_38 = PARTICLE_BURST_EMITTER_SETUP_INPUT(owner)->value_48;
    record->value_44 = PARTICLE_BURST_EMITTER_SETUP_INPUT(owner)->value_4C;
    record->value_48 = PARTICLE_BURST_EMITTER_SETUP_INPUT(owner)->value_50;
    record->value_4C = PARTICLE_BURST_EMITTER_SETUP_INPUT(owner)->value_54;
    record->value_50 = PARTICLE_BURST_EMITTER_SETUP_INPUT(owner)->value_58;
    record->value_54 = PARTICLE_BURST_EMITTER_SETUP_INPUT(owner)->value_64;
    record->value_58 = PARTICLE_BURST_EMITTER_SETUP_INPUT(owner)->value_68;
    record->entry_64 = GUEST(effect_parameter_address(owner, 0x1B));
    record->entry_60 = effect_param_pairs_count(owner, 0x1B);
    record->resource_5C = GUEST(object_texture_list(owner));
    record->field_70 = 0;
    record->field_68 = 0;
    record->index_6C = pair_table_second_word(HOST(record->entry_64), record->field_70, record->entry_60);
    record->value_74 = 16.0f;
    record->value_78 = 16.0f;
    owner->position_24C.x = owner->x_38;
    owner->position_24C.y = owner->y_3C;
    owner->position_24C.z = owner->z_40;
    record->position_04 = GUEST(&owner->position_24C);
    owner->value_20C = owner->value_44;
    owner->value_210 = owner->value_48;
    owner->value_214 = owner->value_4C;
    record->values_08 = GUEST(&owner->value_20C);
    owner->counter_232 = 0;
    record->counter_00 = GUEST(&owner->counter_232);
    owner->active_1FB = 0;
    owner->pending_1FA = 0;
    for (i = 0, angle = 0; i < owner->count_22C; i++) {
        Vec3f base = (*(Vec3f *)&particle_vector_constants);
        entries[i].value_10 = (s32)((f32)owner->value_230 * (3.0517578125e-05f * (f32)game_rand()));
        if (mode == 1) {
            point_on_horizontal_circle(&entries[i], &base, scale, (s32)(360.0f * (3.0517578125e-05f * (f32)game_rand())));
        } else {
            point_on_horizontal_circle(&entries[i], &base, scale, angle);
            angle += 0x168 / owner->count_22C;
        }
    }
}

/* --- 0x800ADA60: particle burst emitter task --- */

#define PARTICLE_BURST_EMITTER_TASK_MID(owner) ((TrailBurstEmitterTaskMid *)HOST((owner)->mid_1C8))

#define PARTICLE_BURST_EMITTER_TASK_INPUT(owner) ((ParticleBurstEmitterTaskInput *)HOST(PARTICLE_BURST_EMITTER_TASK_MID(owner)->input_10))

#define RECORD(owner) ((ParticleBurstEmitterTaskRecord *)HOST((owner)->record_260))

/*
 * Departure from the decomp: the owner and
 * its children's objects (0x270-byte actor payloads) keep their retail layout, so
 * their input record (+0x1C8, the field record's shape), script state (+0x1D8) and
 * per-kind slots (+0x25C spawn slots, +0x260 spawn record, +0x264) hold guest
 * addresses (guest.h), read through HOST() and stored with GUEST(); so does the
 * record's parameter list (+0x10, model_data.h). A child's +0x25C holds this emitter
 * task (GUEST(self): tasks are MEM1 blocks). The spawn record keeps its retail 0x7C
 * layout (particle_burst_emitter_setup): its origin (+0x04) and angles (+0x08) pointers into the owner
 * are guest addresses. The decomp's 8-byte pointers moved every member after +0x1C8 by
 * 4 host bytes or more; they are back at their retail offsets. The task header is the
 * host SkiesTask (task.h): the 8-byte link (retail +0x0C) sits at host +0x10..+0x18,
 * so the decomp's `u8 pad_10[8]` after it put the flags at host +0x20; without the pad
 * the flags/state/kind stay at +0x18..+0x1B and the owner in slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Clears +0x170/+0x172; flag 0x20 or route mode 0xF force state 0xFF. State 0 waits
 * (state 4) for input frame 0x1C, then allocates and fills the spawn record
 * (particle_burst_emitter_setup), creates the script state with callbacks particle_burst_spawn_children (slot 0) and
 * particle_burst_callback13 (slot 13) and runs it (state 1). State 2 re-arms the spawn slots when
 * the delay expires, else spawns an particle_burst_child_task child for every slot whose countdown
 * reached zero. States 3/0xFF free the script state, the slots and the record and the
 * task. Every pass ends in effect_particles_run(link).
 */

static inline void particle_burst_emitter_task_spawn(ParticleBurstEmitterTaskObject *self, ParticleBurstEmitterTaskOwner *owner, ParticleBurstEmitterTaskEntry *entry, ParticleBurstEmitterTaskRecord *record)
{
    u32 rotation_z;
    u32 rotation_y;
    u32 rotation_x;
    ParticleBurstEmitterTaskObject *child;
    f32 z;
    f32 y;
    f32 x;

    x = owner->position_38.x;
    y = owner->position_38.y;
    z = owner->position_38.z;
    rotation_x = owner->rotation_44;
    rotation_y = owner->rotation_48;
    rotation_z = owner->rotation_4C;
    child = effect_child_spawn(self, particle_burst_child_task, owner->value_178, PARTICLE_BURST_EMITTER_TASK_MID(owner));
    child->owner_24->record_260 = GUEST(arena_allocate_counted_list0(1, 0x7C));
    particle_burst_state_copy_jittered(record, RECORD(child->owner_24));
    child->owner_24->position_38.x = owner->position_38.x + entry->offset_00.x;
    child->owner_24->position_38.y = owner->position_38.y + entry->offset_00.y;
    child->owner_24->position_38.z = owner->position_38.z + entry->offset_00.z;
    record->origin_04 = GUEST(&owner->origin_24C);
    record->target_08 = GUEST(&owner->target_20C);
    point_push_from_origin(&child->owner_24->position_38, HOST(record->origin_04), owner->radius_258 * (0.000030517578f * (f32)game_rand()));
    /* The child's +0x25C holds the emitter task (particle_burst_child_task only clears it). */
    child->owner_24->entries_25C = GUEST(self);
    if (PARTICLE_BURST_EMITTER_TASK_INPUT(owner)->flags_18 & 0x80000) {
        child->owner_24->field_176 = PARTICLE_BURST_EMITTER_TASK_INPUT(child->owner_24)->flags_18;
    }
    entry->timer_10 = owner->timer_22E;
    owner->position_38.x = x;
    owner->position_38.y = y;
    owner->position_38.z = z;
    owner->rotation_44 = rotation_x;
    owner->rotation_48 = rotation_y;
    owner->rotation_4C = rotation_z;
}

void particle_burst_emitter_task(ParticleBurstEmitterTaskObject *self)
{
    ParticleBurstEmitterTaskOwner *owner = self->owner_24;

    owner->field_172 = 0;
    owner->field_170 = 0;
    if ((self->flags_18 & 0x20) != 0) {
        self->state_19 = 0xFF;
    }
    if (main_mode_states[MAIN_MODE_FIELD] == 0xF) {
        self->state_19 = 0xFF;
    }
    switch (self->state_19) {
    case 0: {
        ParticleBurstEmitterTaskRecord *record;
        self->kind_1B = 0xFA;
        owner->field_26C = 1;
        if (PARTICLE_BURST_EMITTER_TASK_INPUT(owner)->frame_00 < 0x1C) {
            self->state_19 = 4;
            break;
        }
        record = arena_allocate_counted_list0(1, 0x7C);
        particle_burst_emitter_setup(owner, record);
        owner->record_260 = GUEST(record);
        actor_script_state_create(self);
        script_handler_install(owner, 0, particle_burst_spawn_children);
        script_handler_install(owner, 0xD, particle_burst_callback13);
        if (owner->record_task_1D8 != 0) {
            ((GeometryParticleEmitterTaskRecordTask *)HOST(owner->record_task_1D8))->field_1A0 = 0;
        }
        self->state_19 = 1;
        /* fallthrough */
    }
    case 1:
        if (script_actor_step(owner) == 0) {
            owner->active_1FB = 0;
        }
        break;
    case 2: {
        ParticleBurstEmitterTaskEntry *entry = (ParticleBurstEmitterTaskEntry *)HOST(owner->entries_25C);
        ParticleBurstEmitterTaskRecord *record = RECORD(owner);
        if (owner->delay_1FC > 0) {
            owner->delay_1FC--;
        } else if (owner->delay_1FC == 0) {
            s32 i;
            s32 delay;
            if (owner->count_232 != 0) {
                break;
            }
            for (i = 0; i < owner->count_22C; entry++, i++) {
                if (i == 0) {
                    entry->timer_10 = 0;
                } else {
                    entry->timer_10 = (s32)((f32)owner->spread_230 * (0.000030517578f * (f32)game_rand()));
                }
            }
            delay = PARTICLE_BURST_EMITTER_TASK_INPUT(owner)->delay_6C != 0 ? PARTICLE_BURST_EMITTER_TASK_INPUT(owner)->delay_6C : -1;
            owner->delay_1FC = delay;
            owner->active_1FB = 1;
            owner->pending_1FA = 1;
            self->state_19 = 1;
            break;
        }
        if (script_actor_step(owner) == 0) {
            s32 i;

            for (i = 0; i < owner->count_22C; i++) {
                if (entry[i].timer_10 == 0) {
                    particle_burst_emitter_task_spawn(self, owner, &entry[i], record);
                } else {
                    entry[i].timer_10--;
                }
            }
        }
        break;
    }
    case 3:
    case 0xFF: {
        ParticleBurstEmitterTaskRecord *record;
        actor_script_state_free(owner);
        record = RECORD(owner);
        if (owner->entries_25C != 0) {
            arena_free_list0(HOST(owner->entries_25C));
        }
        if (record != 0) {
            arena_free_list0(record);
        }
        owner->field_264 = 0;
        owner->record_260 = 0;
        owner->entries_25C = 0;
        route_task_release(self);
        break;
    }
    case 4:
        if (PARTICLE_BURST_EMITTER_TASK_INPUT(owner)->frame_00 >= 0x1C) {
            self->state_19 = 0;
        }
        break;
    case 0xFE:
        break;
    }
    effect_particles_run(self->field_0C);
}

/* --- 0x800ADED0: keep an effect attached, or let it go --- */

/*
 * effect_attach_update: keep an effect attached, or let it go.
 *
 * Game: by the magnitude of parameter word +0x44: 1 applies the attach record
 *   (effect_attach_record_apply); 0 detaches a link that is attached, posing the actor once.
 * In: owner, its link.
 * Out: none.
 * Side effects: writes the owner and link.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void effect_attach_update(FieldActor *root, EffectAttachUpdateChild *child) {
    EffectAttachUpdateRecord *record = ((EffectAttachUpdateRecord *)skies_host_address(((EffectAttachUpdateContainer *)skies_host_address(root->input))->record_10));
    float absolute = __fabs((float)record->field_44);
    s32 value = (s32)absolute;

    if (value == 1) {
        effect_attach_record_apply(root, record->field_24);
    } else if (value == 0) {
        s32 state = child->state_178;

        if (state == 1 || state == 3) {
            if (root->pending == 0) {
                child->state_178 = 2;
                attached_actor_pose(root);
            }
            child->state_178 = 0;
            root->enabled_16C = 0;
        }
    }
}

/* --- 0x800ADF98: apply an effect's attach record when it has one --- */

/*
 * effect_attach_apply_if_fixed: apply an effect's attach record when it has one.
 *
 * Game: applies the record when the magnitude of parameter word +0x44 is 1.
 * In: owner.
 * Out: none.
 * Side effects: writes the owner and link.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void effect_attach_apply_if_fixed(FieldActor *owner) {
    EffectAttachUpdateRecord *record = ((EffectAttachUpdateRecord *)skies_host_address(((EffectAttachApplyIfFixedContainer *)skies_host_address(owner->input))->record));
    float absolute = __fabs((float)record->field_44);

    if ((s32)absolute == 1) {
        effect_attach_record_apply(owner, record->field_24);
    }
}

/* --- 0x800AE000: script-driven sound fade effect task --- */

#define SOUND_FADE_EFFECT_TASK_MID(actor) ((SoundFadeEffectTaskMid *)HOST((actor)->mid_1C8))

#define SOUND_FADE_EFFECT_TASK_INPUT(actor) ((SoundFadeEffectTaskInput *)HOST(SOUND_FADE_EFFECT_TASK_MID(actor)->input_10))

#define SOUND_FADE_EFFECT_TASK_LIST(actor) ((SoundFadeEffectTaskList *)HOST(SOUND_FADE_EFFECT_TASK_MID(actor)->list_1C))

#define ROUTE_INPUT(route) \
    ((SoundFadeEffectTaskRouteInput *)HOST(((TrailBurstEmitterTaskMid *)HOST((route)->mid_1C8))->input_10))

/*
 * Departure from the decomp: the
 * owner and the script target (0x270-byte actor payloads) keep their retail layout, so
 * their input record slot (+0x1C8, the field record's shape) holds a guest address
 * (guest.h), and so do the record's parameter list (+0x10) and chunk list (+0x1C,
 * whose entries are retail words; model_data.h); all are read through HOST(). The
 * decomp's 8-byte record pointer moved +0x1FB, +0x24C and +0x26C by 4 host bytes; they
 * are back at their retail offsets. The task header is the host SkiesTask (task.h):
 * state at +0x19, the owner in slot 0 at host +0x28, where the decomp's declaration
 * already puts them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0 marks the owner busy and creates its script state (waiting in state 4 for
 * 10 parameters); state 1 runs the script and stops a running fade when it is told
 * to; state 2 starts a fade over the longer of the first two chunks scaled by the
 * target's rate (parameter +0x24) plus its duration (+0x28), then counts it down;
 * 3/0xFF free the script state and the task.
 */

void sound_fade_effect_task(SoundFadeEffectTaskObject *self)
{
    SoundFadeEffectTaskOwner *owner = self->owner_24;
    SoundFadeEffectTaskRoute *route;
    SoundFadeEffectTaskList *list;
    SoundFadeEffectTaskEntry *first;
    SoundFadeEffectTaskEntry *second;
    SoundFadeEffectTaskRouteInput *input;
    u32 first_length;
    u32 second_length;
    u32 duration;
    f32 rate;
    f32 step;

    switch (self->state_19) {
    case 0:
    case 0xFE:
        owner->field_26C = 1;
        owner->phase_170 = 0;
        owner->active_1FB = 0;
        actor_script_state_create(self);
        if (SOUND_FADE_EFFECT_TASK_INPUT(owner)->count_00 < 10) {
            self->state_19 = 4;
            break;
        }
        self->state_19 = 1;
        /* fall through */
    case 1:
        script_actor_step(owner);
        if (owner->active_1FB != 0) {
            if (owner->timer_24C > 0.0f) {
                camera_request_set_kind15();
                owner->phase_170 = 0;
                owner->timer_24C = 0.0f;
            }
            owner->active_1FB = 0;
        }
        break;
    case 2:
        script_actor_step(owner);
        first = SOUND_FADE_EFFECT_TASK_LIST(owner)->count_00 > 0 ? (SoundFadeEffectTaskEntry *)HOST(SOUND_FADE_EFFECT_TASK_LIST(owner)->first_04) : 0;
        if (first == 0 || (SOUND_FADE_EFFECT_TASK_LIST(owner)->count_00 > 1 ? SOUND_FADE_EFFECT_TASK_LIST(owner)->second_08 : 0) == 0) {
            self->state_19 = 1;
            break;
        }
        switch (owner->phase_170) {
        case 0:
            route = actor_script_target(owner);
            rate = ROUTE_INPUT(route)->rate_24;
            camera_view_request_start(7);
            camera_request_set_opt1000_values_scalar(owner->identifier_17A, 0, rate);
            camera_request_set_opt2000_values_scalar(owner->identifier_17A, 1, rate);
            list = SOUND_FADE_EFFECT_TASK_LIST(owner);
            first = list->count_00 > 0 ? (SoundFadeEffectTaskEntry *)HOST(list->first_04) : 0;
            first_length = first->length_04;
            second = list->count_00 > 1 ? (SoundFadeEffectTaskEntry *)HOST(list->second_08) : 0;
            second_length = second->length_04;
            input = ROUTE_INPUT(route);
            duration = input->count_00 > 9 ? input->duration_28 : 0;
            owner->timer_24C = (f32)duration;
            if (first_length > second_length) {
                step = (f32)first_length * rate;
            } else {
                step = (f32)second_length * rate;
            }
            owner->timer_24C += step;
            owner->phase_170 = 1;
            break;
        case 1:
            owner->timer_24C -= 1.0f;
            if (owner->timer_24C <= 0.0f) {
                camera_request_set_kind15();
                owner->phase_170 = 0;
                self->state_19 = 1;
                owner->active_1FB = 0;
            }
            break;
        }
        break;
    case 3:
    case 0xFF:
        actor_script_state_free(owner);
        route_task_release(self);
        break;
    case 4:
        if (SOUND_FADE_EFFECT_TASK_INPUT(owner)->count_00 >= 10) {
            self->state_19 = 1;
        }
        break;
    }
}
