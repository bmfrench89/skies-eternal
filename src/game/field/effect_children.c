/*
 * effect_children: child emitters, the eff_putmodelEx pose context and forced encounters.
 */

#include "guest.h"
#include "task.h"
#include "battle_data.h"
#include "loader.h"
#include "main_mode.h"
#include "vec3f.h"
#include "live_camera.h"
#include "facing_hooks.h"
#include "widescreen_pin.h" /* skies_widescreen_margin */
#include "field_actor.h"
#include "route_path.h"
#include "effect_children_global.h"

typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef float f32;
typedef double f64;

#define KEY_FIRST_WORD 27
#define KEY_WORDS 9
#define KEY_MAX 8

typedef struct Owner Owner;
typedef struct Task {
    u8 pad_00[0x0c];
    void *list_0c;
    u8 flags_18;
    u8 state_19;
    u8 pad_1a;
    u8 priority_1b;
    u8 pad_1c[8];
    Owner *owner_24;
} Task;

typedef struct Settings {
    u8 pad_00[0x20 - 0x00];
    Vec3f position_20;
    u8 pad_2c[0x40 - 0x2c];
    s32 position_mode_40;
    u32 active_mode_44;
    u8 pad_48[0x64 - 0x48];
    f32 spread_64;
    u8 pad_68[0x7c - 0x68];
    u32 direction_mode_7c;
    u8 pad_80[0xb0 - 0x80];
    u32 countdown_max_b0;
    u32 countdown_min_b4;
} Settings;

typedef struct Parameters {
    u32 frame_00;
    Settings settings_04;
} Parameters;

typedef struct Group {
    u8 pad_00[0x10];
    GuestPtr parameters_10;
} Group;

typedef struct RecordTask {
    u8 pad_000[0x178];
    s32 id_178;
    u8 pad_17c[0x1a0 - 0x17c];
    s32 ready_1a0;
    u8 pad_1a4[0x260 - 0x1a4];
    GuestPtr callback_260;
    u8 pad_264[0x31c - 0x264];
    GuestPtr callback_31c;
} RecordTask;

typedef struct Resource { GuestPtr inner_00; u32 count_04; } Resource;

typedef struct ResourceInner { u8 pad_00[8]; GuestPtr field_08; } ResourceInner;

typedef struct SlotList {
    void **slots;
    s32 count;
} SlotList;

typedef struct Slot {
    Vec3f position_00;
    s32 angle_0c;
    s32 countdown_10;
    f32 random_14;
} Slot;

typedef struct ChildPayload {
    u32 words_00[4];
    s32 direction_10;
    u32 words_14[4];
    f32 field_24;
    f32 field_28;
    u32 words_2c[21];
} ChildPayload;

typedef struct ParentPayload {
    u32 flags_00;
    f32 random_24_range_04;
    f32 random_28_range_08;
    s32 angle_0c;
    u8 pad_10[0x24 - 0x10];
    f32 position_scale_24;
    u8 pad_28[0x60 - 0x28];
    u8 object_60[0x28];
    ChildPayload child_template_88;
} ParentPayload;

typedef struct Owner {
    u8 pad_000[0x18];
    u32 flags_18;
    u8 pad_01c[0x38 - 0x1c];
    Vec3f position_38;
    u8 pad_044[0x50 - 0x44];
    Vec3f source_position_50;
    Vec3f derived_position_5c;
    u8 pad_068[0x100 - 0x68];
    GuestPtr resource_100;
    u8 pad_104[0x178 - 0x104];
    u16 id_178;
    u8 pad_17a[0x1c8 - 0x17a];
    GuestPtr group_1c8;
    u8 pad_1cc[0x1d8 - 0x1cc];
    GuestPtr record_task_1d8;
    s32 cleanup_gate_1dc;
    u8 pad_1e0[0x1fa - 0x1e0];
    s8 pending_1fa;
    s8 active_1fb;
    s16 delay_1fc;
    u16 auxiliary_1fe;
    u8 pad_200[0x22c - 0x200];
    u16 slot_count_22c;
    u8 pad_22e[0x236 - 0x22e];
    u16 selector_236;
    u16 child_index_238;
    u8 pad_23a[0x258 - 0x23a];
    f32 scale_258;
    GuestPtr slots_25c;
    GuestPtr parent_payload_260;
    GuestPtr external_task_264;
    u8 pad_268[4];
    u8 marker_26c;
} Owner;

typedef struct PutmodelExParamsFromSettingsSettings {
    u8 pad_00[0x50];
    u32 field_50;
    u32 field_54;
    u32 field_58;
    u32 field_5c;
    u8 pad_60[0x4];
    u32 field_64;
    u8 pad_68[0x38];
    u32 field_a0;
    u8 pad_a4[0x9c];
    u32 field_140;
} PutmodelExParamsFromSettingsSettings;

typedef struct PutmodelExParamsFromSettingsManager {
    u8 pad_00[0x10];
    unsigned int settings_10 /* guest address: PutmodelExParamsFromSettingsSettings * */;
} PutmodelExParamsFromSettingsManager;

typedef struct PutmodelExParamsFromSettingsOwner {
    u8 pad_000[0x20];
    f32 field_20;
    f32 field_24;
    f32 field_28;
    u8 pad_2c[0xd4];
    u32 field_100;
    u8 pad_104[0x72];
    u16 field_176;
    u8 pad_178[0x50];
    unsigned int manager_1c8 /* guest address: PutmodelExParamsFromSettingsManager * */;
} PutmodelExParamsFromSettingsOwner;

typedef struct PutmodelExParamsFromSettingsInput {
    u8 pad_00[0x1c];
    s32 field_1c;
    s32 field_20;
} PutmodelExParamsFromSettingsInput;

typedef struct PutmodelExParamsFromSettingsParams {
    u32 flags_00;
    u8 pad_04[0x76];
    u16 field_7a;
    s32 field_7c;
    s32 field_80;
    u8 field_84;
    u8 field_85;
    u8 field_86;
    u8 field_87;
    u8 pad_88[0x4];
    u32 field_8c;
    u8 pad_90[0x69];
    u8 field_f9;
    u8 pad_fa[0x7c];
} PutmodelExParamsFromSettingsParams;

typedef struct PutmodelExAdvanceClockResource {
    u8 pad_00[4];
    u32 value_04;
} PutmodelExAdvanceClockResource;

typedef struct PutmodelExAdvanceClockOwner {
    u8 pad_00[0x50];
    f32 value_50;
    f32 value_54;
    f32 value_58;
    u8 pad_5c[0x8c];
    unsigned int resource_e8 /* guest address: PutmodelExAdvanceClockResource * */;
    u8 pad_ec[0x30];
    f32 value_11c;
    f32 value_120;
    f32 value_124;
    u8 pad_128[0x64];
    f32 value_18c;
    f32 value_190;
    u8 pad_194[0x68];
    s16 state_1fc;
    u8 pad_1fe[0x1f];
    u8 mode_21d;
} PutmodelExAdvanceClockOwner;

typedef struct PutmodelExAdvanceClockContext {
    u32 flags_00;
    u8 pad_04[8];
    s32 count_0c;
    u32 value_10;
    u32 value_14;
    u8 pad_18[0xe2];
    s16 limit_fa;
} PutmodelExAdvanceClockContext;

typedef struct PutmodelExDrawAfterimagesTriple {
    u32 x;
    u32 y;
    u32 z;
} PutmodelExDrawAfterimagesTriple;

typedef struct PutmodelExDrawAfterimagesNode {
    PutmodelExDrawAfterimagesTriple value_00;
    PutmodelExDrawAfterimagesTriple value_0c;
    PutmodelExDrawAfterimagesTriple value_18;
    f32 value_24;
    f32 value_28;
    s16 value_2c;
    s16 duration_2e;
    f32 value_30;
    struct PutmodelExDrawAfterimagesNode *next_34;
} PutmodelExDrawAfterimagesNode;

typedef struct PutmodelExDrawAfterimagesOwner {
    u8 pad_00[0x1c];
    f32 value_1c;
    u8 pad_20[0x0c];
    u32 value_2c;
    u8 pad_30[0x08];
    PutmodelExDrawAfterimagesTriple value_38;
    PutmodelExDrawAfterimagesTriple value_44;
    PutmodelExDrawAfterimagesTriple value_50;
    u8 pad_5c[0xa4];
    unsigned int resource_100 /* guest address: PutmodelExAdvanceClockResource * */;
    u8 pad_104[0x88];
    f32 value_18c;
    u8 pad_190[0xd0];
    unsigned int nodes_260 /* guest address: PutmodelExDrawAfterimagesNode * */;
} PutmodelExDrawAfterimagesOwner;

typedef struct PutmodelExDrawAfterimagesContext {
    u8 pad_00[0x110];
    s16 limit_110;
    u8 pad_112[6];
    u32 color_118;
    f32 gate_11c;
} PutmodelExDrawAfterimagesContext;

typedef struct PutmodelExDrawAfterimagesSaved {
    u32 value_44;
    u32 value_48;
    u32 value_4c;
    u32 value_50;
    u32 value_54;
    u32 value_58;
    u32 value_38;
    u32 value_3c;
    u32 value_40;
} PutmodelExDrawAfterimagesSaved;

typedef struct PutmodelExDrawSpriteAfterimagesOutput {
    f32 value_00;
    f32 value_04;
    u8 pad_08[0x0c];
    u8 value_14;
} PutmodelExDrawSpriteAfterimagesOutput;

typedef struct PutmodelExDrawSpriteAfterimagesNode PutmodelExDrawSpriteAfterimagesNode;
typedef struct PutmodelExDrawSpriteAfterimagesNode {
    u8 pad_00[0x18];
    f32 value_18;
    f32 value_1c;
    u8 pad_20[0x4];
    f32 value_24;
    f32 value_28;
    u8 pad_2c[0x2];
    s16 value_2e;
    u8 pad_30[0x4];
    PutmodelExDrawSpriteAfterimagesNode *next_34;
} PutmodelExDrawSpriteAfterimagesNode;

typedef struct PutmodelExDrawSpriteAfterimagesOwner {
    u8 pad_000[0x260];
    unsigned int nodes_260 /* guest address: PutmodelExDrawSpriteAfterimagesNode * */;
} PutmodelExDrawSpriteAfterimagesOwner;

typedef struct PutmodelExDrawSpriteAfterimagesContext {
    u8 pad_000[0x70];
    u8 output_070[0x15];
    u8 pad_085[0x8b];
    s16 limit_110;
    u8 pad_112[0x6];
    u32 color_118;
    f32 gate_11c;
} PutmodelExDrawSpriteAfterimagesContext;

typedef struct PutmodelExDrawModelNode {
    Vec3f position_00;
    Vec3f rotation_0C;
    Vec3f scale_18;
    f32 value_24;
    f32 step_28;
    s16 frame_2C;
    s16 end_2E;
    f32 value_30;
    struct PutmodelExDrawModelNode *next_34;
} PutmodelExDrawModelNode;

typedef struct PutmodelExDrawModelResource {
    u8 pad_00[0x4];
    u32 field_04;
} PutmodelExDrawModelResource;

typedef struct PutmodelExDrawModelOwner {
    u8 pad_000[0x1C];
    f32 field_1C;
    u8 pad_020[0x18];
    Vec3f position_38;
    Vec3f rotation_44;
    Vec3f scale_50;
    u8 pad_05C[0xC];
    u8 matrix_68[0x30];
    u8 pad_098[0x68];
    GuestPtr resource_100;
    u8 pad_104[0x88];
    f32 field_18C;
    u8 pad_190[0x7C];
    u8 matrix_20C[0x30];
    u8 pad_23C[0x24];
    GuestPtr nodes_260;
} PutmodelExDrawModelOwner;

typedef struct PutmodelExDrawModelContext {
    u32 flags_00;
    u32 field_04;
    GuestPtr frames_08;
    u8 pad_0C[0x4];
    s32 field_10;
    s32 frame_14;
    u8 pad_18[0x1C];
    Vec3f offset_34;
    u8 pad_40[0xB8];
    s8 mode_F8;
    u8 pad_F9[0x17];
    s16 limit_110;
    s16 extra_112;
    s16 wait_114;
    s16 interval_116;
    u8 pad_118[0x8];
    f32 scale_120;
} PutmodelExDrawModelContext;

typedef struct PutmodelExDrawSpriteNode PutmodelExDrawSpriteNode;
typedef struct PutmodelExDrawSpriteNode {
    Vec3f position_00;
    Vec3f rotation_0C;
    Vec3f scale_18;
    f32 value_24;
    f32 value_28;
    s16 value_2C;
    s16 value_2E;
    f32 timer_30;
    PutmodelExDrawSpriteNode *next_34;
} PutmodelExDrawSpriteNode;

typedef struct PutmodelExDrawSpriteOwner {
    u8 pad_000[0x1C];
    f32 value_01C;
    u8 pad_020[0x18];
    Vec3f position_038;
    Vec3f rotation_044;
    Vec3f scale_050;
    f32 factor_05C;
    f32 factor_060;
    u8 pad_064[4];
    u8 matrix_068[0x80];
    GuestPtr record_0E8;
    u8 pad_0EC[0xA0];
    f32 timer_18C;
    f32 step_190;
    u8 pad_194[4];
    s32 flag_198;
    u8 pad_19C[0x68];
    s16 delta_204;
    s16 delta_206;
    s16 offset_208;
    s16 offset_20A;
    Vec3f vector_20C;
    u8 pad_218[0x48];
    GuestPtr nodes_260;
} PutmodelExDrawSpriteOwner;

typedef struct PutmodelExDrawSpriteOutput {
    f32 x_00;
    f32 y_04;
    s16 value_08;
    u8 pad_0A[0x0A];
    s8 value_14;
    u8 pad_15[3];
    s16 offset_18;
    s16 offset_1A;
} PutmodelExDrawSpriteOutput;

typedef struct PutmodelExDrawSpriteContext {
    u32 flags_000;
    s32 value_004;
    GuestPtr value_008;
    u8 pad_00C[4];
    s32 value_010;
    u32 value_014;
    u8 pad_018[0x1C];
    Vec3f vector_034;
    u8 pad_040[0x30];
    PutmodelExDrawSpriteOutput output_070;
    u8 pad_08C[4];
    u8 record_090[0x68];
    s8 kind_0F8;
    u8 alpha_0F9;
    u8 pad_0FA[0x16];
    s16 limit_110;
    s16 extra_112;
    s16 counter_114;
    s16 interval_116;
    u8 pad_118[8];
    f32 factor_120;
} PutmodelExDrawSpriteContext;

typedef struct BAC_Owner {
    u8 pad_000[0x1c];
    f32 motion_1c;
    u8 pad_020[0x5c - 0x20];
    Vec3f result_5c;
    u8 pad_068[0xe4 - 0x68];
    GuestPtr resource_owner_e4;
    GuestPtr resource_e8;
    u8 pad_0ec[0x100 - 0xec];
    GuestPtr model_100;
    u8 pad_104[0x11c - 0x104];
    Vec3f speed_11c;
    Vec3f fallback_128;
    u8 pad_134[0x18c - 0x134];
    f32 resource_motion_18c;
    u8 pad_190[0x204 - 0x190];
    s16 sound_a_204;
    s16 sound_b_206;
    u8 pad_208[4];
    Vec3f field_20c;
    u8 pad_218[0x24c - 0x218];
    Vec3f field_24c;
} BAC_Owner;

typedef struct BAC_Frame {
    s32 flags;
    s32 count;
    GuestPtr table;
    s32 index;
    s32 current;
    s32 position;
    f32 distance;
    u8 pad_1c[0x28 - 0x1c];
    Vec3f input;
    Vec3f output;
    Vec3f work;
    Vec3f angles;
    u8 pad_58[0x64 - 0x58];
    s32 value_64;
    s32 value_68;
    s32 value_6c;
    u8 pad_70[0xb8 - 0x70];
    f32 delta_x;
    f32 delta_y;
    f32 delta_z;
    u16 range_c4;
    u16 range_c6;
    s32 value_c8;
    s32 value_cc;
    s32 value_d0;
    s16 range_d4;
    s16 range_d6;
    Vec3f add_d8;
    s16 range_e4;
    s16 range_e6;
    Vec3f add_e8;
    s16 range_f4;
    s16 range_f6;
    s8 angle_gate_f8;
    u8 pad_f9;
    s16 range_fa;
    s16 range_fc;
    s16 range_fe;
    s16 range_100;
    s16 range_102;
    f32 step_104;
    f32 step_108;
    s16 range_10c;
    s16 range_10e;
} BAC_Frame;

typedef struct BAC_Constants {
    u8 pad_000[0xcc];
    Vec3f base_cc;
    Vec3f extra_d8;
    u8 pad_0e4[0xf0 - 0xe4];
    Vec3f resource_base_f0;
    Vec3f resource_angles_fc;
    Vec3f resource_extra_108;
} BAC_Constants;

typedef struct PutmodelExRestartPoseFrame {
    u8 pad_00[0x74];
    f32 scale_74;
} PutmodelExRestartPoseFrame;

typedef struct PutmodelExRestartPoseLink {
    u8 pad_00[0x10];
    GuestPtr frame_10;
} PutmodelExRestartPoseLink;

typedef struct PutmodelExRestartPoseObject {
    u8 pad_000[0x2C];
    s32 field_2C;
    u8 pad_030[0x20];
    Vec3f position_50;
    u8 pad_05C[0x88];
    GuestPtr resource_E4;
    u8 pad_0E8[0x34];
    Vec3f start_11C;
    u8 pad_128[0x48];
    s16 mode_170;
    u8 pad_172[4];
    s16 state_176;
    u8 pad_178[0x14];
    f32 float_18C;
    f32 scale_190;
    u8 pad_194[4];
    s32 field_198;
    u8 pad_19C[0x2C];
    GuestPtr link_1C8;
    u8 pad_1CC[0x30];
    s16 depth_1FC;
    u8 pad_1FE[0x0A];
    s16 field_208;
    s16 field_20A;
    Vec3f rotation_20C;
    u8 pad_218[5];
    u8 flag_21D;
    u8 pad_21E[0x2E];
    Vec3f target_24C;
    u8 pad_258[4];
    GuestPtr handle_25C;
} PutmodelExRestartPoseObject;

typedef struct PutmodelExRestartPoseOwner {
    u8 pad_00[0x24];
    PutmodelExRestartPoseObject *object_24;
} PutmodelExRestartPoseOwner;

typedef struct PutmodelExRestartPoseRecord {
    s32 flags_00;
    s32 count_04;
    GuestPtr entries_08;
    s32 field_0C;
    s32 index_10;
    s32 cursor_14;
    u8 pad_18[0x10];
    Vec3f position_28;
    Vec3f rotation_34;
    u8 pad_40[0x24];
    s32 field_64;
    s32 field_68;
    s32 field_6C;
    u8 pad_70[0x44];
    s32 field_B4;
    u8 pad_B8[0x46];
    s16 kind_FE;
} PutmodelExRestartPoseRecord;

typedef struct PutmodelExFillPoseRanges {
    s32 count_00;
    s32 rows_04;
    s32 columns_08;
    s32 extra_0C;
    u32 flag_10;
    s32 range_14;
    s32 range_18;
    s32 range_1C;
    s32 range_20;
    s32 range_24;
    s32 range_28;
    s32 range_2C;
    s32 range_30;
    f32 gate_34;
    Vec3f delta_38;
    s32 value_44;
    s32 value_48;
    s32 value_4C;
    Vec3f add_50;
    Vec3f add_5C;
    s32 sound_a_68;
    s32 sound_b_6C;
} PutmodelExFillPoseRanges;

typedef struct PutmodelExFillPoseConfig {
    u8 pad_000[0x20];
    u32 count_020;
    u8 pad_024[0x28];
    u32 mode_04C;
    u8 pad_050[0x10];
    u32 flag_060;
    u32 flag_064;
    u32 flag_068;
    u32 flag_06C;
    u32 flag_070;
    f32 motion_074;
    PutmodelExFillPoseRanges ranges_078;
    u8 pad_0E8[0x208];
    s32 extra_2F0;
    s32 extra_2F4;
    s32 extra_2F8;
    s32 extra_2FC;
    s32 extra_300;
    f32 extra_304;
    f32 extra_308;
    s32 color_30C;
    s32 color_310;
    s32 color_314;
} PutmodelExFillPoseConfig;

typedef struct PutmodelExFillPoseResource {
    u8 pad_00[0x10];
    GuestPtr config_10;
} PutmodelExFillPoseResource;

typedef struct PutmodelExFillPoseOwner {
    u8 pad_000[0x50];
    Vec3f position_50;
    u8 pad_05C[0x88];
    u32 field_0E4;
    u32 field_0E8;
    u8 pad_0EC[0x30];
    Vec3f speed_11C;
    u8 pad_128[0x68];
    f32 resource_motion_190;
    u8 pad_194[0x34];
    GuestPtr resource_1C8;
    u8 pad_1CC[0x38];
    s16 sound_a_204;
    s16 sound_b_206;
} PutmodelExFillPoseOwner;

typedef struct PutmodelExFillPoseFrame {
    u32 flags;
    s32 value_04;
    GuestPtr value_08;
    u8 pad_0C[0x0C];
    f32 gate_18;
    u8 pad_1C[0x74];
    u8 render_90[0x28];
    Vec3f delta_B8;
    s16 range_C4;
    s16 range_C6;
    s32 value_C8;
    s32 value_CC;
    s32 value_D0;
    s16 range_D4;
    s16 range_D6;
    Vec3f add_D8;
    s16 range_E4;
    s16 range_E6;
    Vec3f add_E8;
    s16 range_F4;
    s16 range_F6;
    s8 count_F8;
    u8 pad_F9;
    s16 range_FA;
    s16 rows_FC;
    s16 range_FE;
    s16 range_100;
    s16 range_102;
    f32 step_104;
    f32 step_108;
    s16 extra_10C;
    s16 extra_10E;
    s16 extra_110;
    s16 extra_112;
    s16 extra_114;
    s16 extra_116;
    u8 alpha_118;
    s8 red_119;
    s8 green_11A;
    s8 blue_11B;
    f32 extra_11C;
    f32 scale_120;
} PutmodelExFillPoseFrame;

typedef struct PutmodelExRunFrameTarget {
    u8 pad_000[0x1A0];
    s32 blocked_1A0;
} PutmodelExRunFrameTarget;

typedef struct PutmodelExRunFrameContext {
    u32 flags_00;
    u8 pad_04[0x3C];
    Vec3f position_40;
    Vec3f rotation_4C;
} PutmodelExRunFrameContext;

typedef struct PutmodelExRunFrameOwner {
    u8 pad_000[0x38];
    Vec3f position_38;
    Vec3f rotation_44;
    Vec3f scale_50;
    u8 pad_05C[0xC0];
    Vec3f base_scale_11C;
    u8 pad_128[0xB0];
    unsigned int target_1D8 /* guest address: PutmodelExRunFrameTarget * */;
    u8 pad_1DC[0x1E];
    s8 pending_1FA;
    u8 pad_1FB[0x6D];
    unsigned int context_268 /* guest address: PutmodelExRunFrameContext * */;
} PutmodelExRunFrameOwner;

typedef struct PutmodelExRunFrameTask {
    u8 pad_00[0x19];
    u8 state_19;
} PutmodelExRunFrameTask;

typedef struct PutmodelExWaitTriggerNode {
    u8 pad_00[0x34];
    struct PutmodelExWaitTriggerNode *next_34;
} PutmodelExWaitTriggerNode;

typedef struct PutmodelExWaitTriggerChild {
    u8 pad_000[0x1FA];
    u8 ready_1FA;
    s8 active_1FB;
    u8 pad_1FC[0x3E];
    u16 flags_23A;
    u8 pad_23C[0x20];
    unsigned int resource_25C /* guest address: void * */;
    unsigned int list_260 /* guest address: PutmodelExWaitTriggerNode * */;
} PutmodelExWaitTriggerChild;

typedef struct PutmodelExWaitTriggerObject {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    PutmodelExWaitTriggerChild *child_24;
} PutmodelExWaitTriggerObject;

typedef struct PutmodelExSetupTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a;
    u8 timer_1b;
    u8 pad_1c[0x24 - 0x1c];
    FieldActor *owner_24;
} PutmodelExSetupTask;

typedef struct PutmodelExSetupSub {
    u8 pad_000[0x1a0];
    u32 field_1a0;
    u8 pad_1a4[0x260 - 0x1a4];
    unsigned int callback_260 /* guest address: void (*)(void) */;
    u8 pad_264[0x31c - 0x264];
    unsigned int callback_31c /* guest address: void (*)(void) */;
} PutmodelExSetupSub;

typedef struct PutmodelExSetupGroupData {
    u32 field_00;
    u8 pad_04[0x44];
    u32 field_48;
} PutmodelExSetupGroupData;

typedef struct PutmodelExSetupGroup {
    u8 pad_00[0x10];
    unsigned int data_10 /* guest address: PutmodelExSetupGroupData * */;
} PutmodelExSetupGroup;

typedef struct PutmodelExTaskOwner PutmodelExTaskOwner;
typedef struct PutmodelExTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a;
    u8 pad_1b[0x24 - 0x1b];
    PutmodelExTaskOwner *owner_24;
} PutmodelExTaskTask;

typedef struct PutmodelExTaskData100Inner {
    u8 pad_00[8];
    u32 field_08;
} PutmodelExTaskData100Inner;

typedef struct PutmodelExTaskData100 {
    GuestPtr inner_00;
} PutmodelExTaskData100;

typedef struct PutmodelExTaskResource PutmodelExTaskResource;
typedef struct PutmodelExTaskResource {
    u8 pad_00[0x34];
    PutmodelExTaskResource *next_34;
} PutmodelExTaskResource;

typedef struct PutmodelExTaskClock {
    u32 frame_00;
} PutmodelExTaskClock;

typedef struct PutmodelExTaskClockHolder {
    u8 pad_00[0x10];
    GuestPtr clock_10;
} PutmodelExTaskClockHolder;

typedef struct PutmodelExTaskOwner {
    u8 pad_000[0x100];
    GuestPtr data_100;
    u8 pad_104[0xc4];
    GuestPtr clock_holder_1c8;
    u8 pad_1cc[0x2e];
    u8 byte_1fa;
    u8 byte_1fb;
    u8 pad_1fc[0x60];
    GuestPtr data_25c;
    GuestPtr data_260;
    GuestPtr data_264;
    GuestPtr data_268;
} PutmodelExTaskOwner;

typedef struct SourceObject SourceObject;

typedef struct SourceOwner SourceOwner;

typedef struct SourceSettings SourceSettings;

typedef struct DestinationState DestinationState;

typedef struct Vec3s32 {
    s32 x;
    s32 y;
    s32 z;
} Vec3s32;

typedef struct SnapshotChildStepMotionBAC_Owner {
    u8 pad_000[0x1c];
    f32 motion_1c;
    u8 pad_020[0x38 - 0x20];
    Vec3f position;
    Vec3s32 angles;
    Vec3f speed;
    Vec3f result_5c;
    u8 pad_068[0xe4 - 0x68];
    GuestPtr resource_owner_e4;
    GuestPtr resource_e8;
    u8 pad_0ec[0x100 - 0xec];
    GuestPtr model_100;
    u8 pad_104[0x11c - 0x104];
    Vec3f speed_11c;
    Vec3f fallback_128;
    u8 pad_134[0x18c - 0x134];
    f32 resource_motion_18c;
    u8 pad_190[0x1c8 - 0x190];
    GuestPtr motion;
    u8 pad_1cc[0x204 - 0x1cc];
    s16 sound_a_204;
    s16 sound_b_206;
    u8 pad_208[4];
    Vec3s32 field_20c;
    u8 pad_218[0x24c - 0x218];
    Vec3f field_24c;
} SnapshotChildStepMotionBAC_Owner;

typedef struct SnapshotChildStepMotionBAC_Frame {
    s32 flags;
    s32 count;
    GuestPtr table;
    s32 index;
    s32 current;
    s32 position;
    f32 distance;
    u8 pad_1c[0x28 - 0x1c];
    Vec3f input;
    Vec3s32 output;
    Vec3f work;
    Vec3f angles;
    u8 pad_58[0x64 - 0x58];
    Vec3s32 spin;
    u8 pad_70[0xb8 - 0x70];
    f32 delta_x;
    f32 delta_y;
    f32 delta_z;
    u16 range_c4;
    u16 range_c6;
    s32 value_c8;
    s32 value_cc;
    s32 value_d0;
    s16 range_d4;
    s16 range_d6;
    Vec3f add_d8;
    s16 range_e4;
    s16 range_e6;
    Vec3f add_e8;
    s16 range_f4;
    s16 range_f6;
    s8 angle_gate_f8;
    u8 pad_f9;
    s16 range_fa;
    s16 range_fc;
    s16 range_fe;
    s16 range_100;
    s16 range_102;
    f32 step_104;
    f32 step_108;
    s16 range_10c;
    s16 range_10e;
} SnapshotChildStepMotionBAC_Frame;

typedef struct Setup {
 u8 p0[0x40]; s32 input_mode; u8 p44[4]; u32 resource_mode; u8 p4c[0x18]; u32 angle_gate; u8 p68[0x40]; f32 distance; u8 pac[0x30]; u32 sound_a, sound_b;
} Setup;

typedef struct SnapshotChildStepMotionParameters { u32 version_00; Setup settings_04; } SnapshotChildStepMotionParameters;

typedef struct Motion { u8 pad[0x10]; GuestPtr parameters_10; } Motion;

typedef struct SnapshotChildStepMotionBAC_Constants {
    u8 pad_000[0x84];
    Vec3f base_cc;
    Vec3f extra_d8;
    u8 pad_0e4[0xC];
    Vec3f resource_base_f0;
    Vec3f resource_angles_fc;
    Vec3f resource_extra_108;
} SnapshotChildStepMotionBAC_Constants;

typedef struct SnapshotChildTaskSlotList SnapshotChildTaskSlotList;

typedef struct RenderContext {
    u32 words[9];
    u32 tint_24;
} RenderContext;

typedef struct SnapshotChildTaskSettings {
    s32 count_00;
    u8 pad_04[0x0C];
    s32 value_10;
    u32 flags_14;
    u32 draw_18;
    u8 pad_1C[4];
    u32 rotate_20;
    u8 pad_24[0x28];
    u32 mode_4C;
    u32 color_50;
    u32 red_54;
    u32 green_58;
    u32 blue_5C;
    u8 pad_60[4];
    u32 lit_64;
    u32 fixed_68;
    u8 pad_6C[4];
    u32 manual_70;
    f32 scale_74;
    u8 pad_78[0x10];
    u32 loop_88;
    u8 pad_8C[0x54];
    s32 spin_x_E0;
    s32 spin_y_E4;
} SnapshotChildTaskSettings;

typedef struct Context {
    u8 pad_00[0x10];
    GuestPtr settings;
} Context;

typedef struct SnapshotChildTaskResource {
    u8 pad_00[4];
    u32 handle_04;
} SnapshotChildTaskResource;

typedef struct Controller {
    u8 pad_000[8];
    GuestPtr mirror_08;
    u8 pad_00C[0x194];
    s32 state_1A0;
} Controller;

typedef struct DrawInput {
    f32 x_00;
    f32 y_04;
    u16 index_08;
    u8 pad_0A[2];
    s32 additive_0C;
    u8 pad_10[4];
    u8 alpha_14;
    u8 pad_15[3];
    s16 spin_x_18;
    s16 spin_y_1A;
} DrawInput;

typedef struct Snapshot {
    u32 flags_00;
    u32 count_04;
    GuestPtr table_08;
    s32 timer_0C;
    u8 pad_10[4];
    u32 index_14;
    u8 pad_18[0x10];
    Vec3s32 target_28;
    Vec3s32 offset_34;
    u8 pad_40[0x24];
    s32 zero_64;
    s32 zero_68;
    s32 zero_6C;
    DrawInput input_70;
    u8 pad_8C[0x6E];
    s16 limit_FA;
} Snapshot;

typedef struct Actor {
    u8 pad_000[0x18];
    u32 flags_18;
    f32 level_1C;
    f32 red_20;
    f32 green_24;
    f32 blue_28;
    u32 word_2C;
    u8 pad_030[8];
    Vec3f origin_38;
    Vec3s32 position_44;
    f32 x_50;
    f32 y_54;
    f32 z_58;
    f32 scale_x_5C;
    f32 scale_y_60;
    u8 pad_064[0x80];
    GuestPtr model_E4;
    GuestPtr frames_E8;
    u8 pad_0EC[0x14];
    GuestPtr resource_100;
    u8 pad_104[0x72];
    u16 draw_176;
    u8 pad_178[2];
    u16 id_17A;
    u8 pad_17C[0x10];
    f32 frame_18C;
    f32 speed_190;
    u8 pad_194[4];
    s32 done_198;
    s32 word_19C;
    u8 pad_1A0[0x28];
    GuestPtr context;
    u8 pad_1CC[0xC];
    GuestPtr controller;
    u8 pad_1DC[0x2C];
    s16 spin_x_208;
    s16 spin_y_20A;
    Vec3s32 offset_20C;
    u8 pad_218[5];
    u8 play_21D;
    u8 pad_21E[0x1A];
    u16 slot_238;
    u8 pad_23A[0x12];
    Vec3s32 target_24C;
    u8 pad_258[4];
    GuestPtr handle_25C;
    GuestPtr snapshot_260;
    GuestPtr children_264;
} Actor;

typedef struct SnapshotChildTaskTask SnapshotChildTaskTask;
typedef struct SnapshotChildTaskTask {
    u8 pad_00[8];
    SnapshotChildTaskTask *parent;
    u8 pad_10[8];
    u8 flags;
    u8 state;
    u8 unused;
    u8 priority;
    u8 pad_1C[4];
    f32 depth_20;
    Actor *actor;
} SnapshotChildTaskTask;

typedef struct SnapshotEffectStateFromSettingsSource {
    u8 pad_000[0x1c8];
    unsigned int owner_1c8 /* guest address: SnapshotEffectStateFromSettingsOwner * */;
} SnapshotEffectStateFromSettingsSource;

typedef struct SnapshotEffectStateFromSettingsOwner {
    u8 pad_000[0x10];
    unsigned int settings_010 /* guest address: SnapshotEffectStateFromSettingsSettings * */;
} SnapshotEffectStateFromSettingsOwner;

typedef struct SnapshotEffectStateFromSettingsSettings {
    u8 pad_000[0x78];
    u32 count_078;
    u32 count_07c;
    u32 count_080;
    u32 count_084;
    u8 pad_088[0x8c - 0x88];
    u32 field_08c;
    u32 field_090;
    u32 count_094;
    u32 count_098;
    u32 count_09c;
    u32 count_0a0;
    u32 field_0a4;
    u32 field_0a8;
    u8 pad_0ac[0xb0 - 0xac];
    f32 vector_0b0;
    f32 vector_0b4;
    f32 vector_0b8;
    s32 field_0bc;
    s32 field_0c0;
    s32 field_0c4;
    f32 vector_0c8;
    f32 vector_0cc;
    f32 vector_0d0;
    f32 vector_0d4;
    f32 vector_0d8;
    f32 vector_0dc;
} SnapshotEffectStateFromSettingsSettings;

typedef struct SnapshotEffectStateFromSettingsState {
    u32 flags;
    u8 pad_004[0xb8 - 0x04];
    f32 vector_b8;
    f32 vector_bc;
    f32 vector_c0;
    s16 count_c4;
    s16 count_c6;
    s32 field_c8;
    s32 field_cc;
    s32 field_d0;
    s16 count_d4;
    s16 count_d6;
    f32 vector_d8;
    f32 vector_dc;
    f32 vector_e0;
    s16 count_e4;
    s16 count_e6;
    f32 vector_e8;
    f32 vector_ec;
    f32 vector_f0;
    s16 count_f4;
    s16 count_f6;
    u8 pad_f8[0xfa - 0xf8];
    s16 count_fa;
    s16 count_fc;
    s16 count_fe;
    s16 count_100;
    s16 count_102;
    f32 scale_104;
    f32 scale_108;
} SnapshotEffectStateFromSettingsState;

typedef struct SnapshotChildPrimeOwner SnapshotChildPrimeOwner;

typedef struct SnapshotChildPrimeState SnapshotChildPrimeState;

typedef struct SnapshotEffectTaskSnapshot {
    u32 words[0x49];
} SnapshotEffectTaskSnapshot;

typedef struct SnapshotEffectTaskController {
    u8 pad[0x1A0];
    u32 state;
    u8 pad1A4[0xBC];
    GuestPtr update;
    u8 pad264[0xB8];
    GuestPtr finish;
} SnapshotEffectTaskController;

typedef struct SnapshotEffectTaskContext {
    u8 pad[0x10];
    GuestPtr settings;
} SnapshotEffectTaskContext;

typedef struct SnapshotEffectTaskTask SnapshotEffectTaskTask;
typedef struct SnapshotEffectTaskSlotList {
    SnapshotEffectTaskTask **slots;
    u32 count;
} SnapshotEffectTaskSlotList;

typedef struct SnapshotEffectTaskActor SnapshotEffectTaskActor;
typedef struct SnapshotEffectTaskTask {
    u8 pad00[0xC];
    void *owner;
    u8 flags, state, unused, priority;
    u8 pad1C[8];
    SnapshotEffectTaskActor *actor;
} SnapshotEffectTaskTask;

typedef struct SnapshotEffectTaskActor {
    u8 pad0[0xE4];
    GuestPtr model;
    u8 padE8[0x18];
    GuestPtr render_model;
    u8 pad104[0x72];
    u16 variant;
    u16 type;
    u16 id;
    u8 pad17C[0x4C];
    GuestPtr context;
    u8 pad1CC[0xC];
    GuestPtr controller;
    u8 pad1DC[0x1E];
    s8 start_child;
    s8 restart;
    u16 status;
    u8 pad1FE[0x1E];
    u8 flag21C;
    u8 pad21D[0x15];
    u16 counter;
    u8 pad234[0x2];
    u16 capacity;
    u16 slot;
    u8 pad23A[0x22];
    GuestPtr model_handle;
    GuestPtr child_or_snapshot;
    GuestPtr children;
    GuestPtr snapshot;
    u8 active;
} SnapshotEffectTaskActor;

typedef struct AttachedParticlePlaceDrawConfig {
    u8 pad_00[0x10];
    u32 word_10;
    u8 pad_14[4];
    Vec3f vector_18;
    u8 pad_24[0x0C];
    s16 half_30;
    u8 pad_32[2];
    s32 table_34;
} AttachedParticlePlaceDrawConfig;

typedef struct AttachedParticlePlaceDrawInput {
    f32 x_00;
    f32 y_04;
    u16 index_08;
    u8 pad_0A[0x0A];
    u8 alpha_14;
} AttachedParticlePlaceDrawInput;

typedef struct AttachedParticlePlaceDrawState {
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
    AttachedParticlePlaceDrawInput input_40;
} AttachedParticlePlaceDrawState;

typedef struct AttachedParticlePlaceDrawMetadata {
    s32 count_00;
    u8 pad_04[0x10];
    u32 flags_14;
    u32 draw_18;
} AttachedParticlePlaceDrawMetadata;

typedef struct AttachedParticlePlaceDrawNode {
    u8 pad_00[0x10];
    GuestPtr metadata_10;
} AttachedParticlePlaceDrawNode;

typedef struct AttachedParticlePlaceDrawObject {
    u8 pad_000[0x1C];
    f32 level_1C;
    u8 pad_020[0x18];
    Vec3f origin_38;
    Vec3f position_44;
    f32 f_50;
    f32 f_54;
    u8 pad_058[0xA8];
    GuestPtr resource_100;
    u8 pad_104[0x72];
    u16 draw_176;
    u8 pad_178[0x50];
    GuestPtr node_1C8;
    u8 pad_1CC[0x40];
    Vec3f offset_20C;
    u8 pad_218[0x34];
    Vec3f target_24C;
    u8 pad_258[8];
    GuestPtr config_260;
} AttachedParticlePlaceDrawObject;

typedef struct AttachedParticlePlaceDrawOther {
    u8 pad_000[0x260];
    GuestPtr state_260;
} AttachedParticlePlaceDrawOther;

typedef struct InnerState {
    char pad0[0x4c];
    unsigned int field_4c;
} InnerState;

typedef struct OwnerState {
    char pad0[0x10];
    GuestPtr inner;
} OwnerState;

typedef struct ChildParticleTaskVec2 {
    f32 x;
    f32 y;
} ChildParticleTaskVec2;

typedef struct ChildParticleTaskBlend {
    f32 fade;
    u32 rest[3];
} ChildParticleTaskBlend;

typedef struct ChildParticleTaskSlotList {
    void **slots;
    u32 count;
} ChildParticleTaskSlotList;

typedef struct ChildParticleTaskData {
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
} ChildParticleTaskData;

typedef struct ChildParticleTaskController {
    u8 pad_00[0x10];
    GuestPtr data;
} ChildParticleTaskController;

typedef struct ChildParticleTaskRelation {
    u8 pad_000[0x1A0];
    s32 mode;
} ChildParticleTaskRelation;

typedef struct ChildParticleTaskPayload {
    Vec3f position;
    u8 pad_0c[0x04];
    s32 rotation;
    u8 pad_14[0x04];
    Vec3s32 orientation;
    f32 speed;
    f32 acceleration;
    s32 angular_speed;
    s16 tick;
    s16 frame_delay;
    s32 frame;
    f32 matrix[16];
    f32 radius;
    f32 radius_delta;
} ChildParticleTaskPayload;

typedef struct ChildParticleTaskParentPayload {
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
} ChildParticleTaskParentPayload;

typedef struct ChildParticleTaskObject {
    u8 pad_000[0x18];
    u32 flags;
    ChildParticleTaskBlend blend;
    u8 pad_02c[0x0C];
    Vec3f position;
    Vec3s32 orientation;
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
} ChildParticleTaskObject;

typedef struct ChildParticleTaskTask ChildParticleTaskTask;
typedef struct ChildParticleTaskTask {
    u32 word_00;
    u8 pad_04[0x04];
    ChildParticleTaskTask *parent;
    u8 pad_10[0x08];
    u8 flags;
    u8 state;
    u8 pad_1a;
    u8 byte_1b;
    u8 pad_1c[0x08];
    ChildParticleTaskObject *object;
} ChildParticleTaskTask;

typedef struct ShipParticleStateCopyJitteredPayload {
    u32 words_00[9];
    f32 field_24;
    f32 field_28;
    u32 words_2c[21];
} ShipParticleStateCopyJitteredPayload;

typedef struct ShipParticleStateCopyJitteredSource {
    u32 field_00;
    f32 field_04;
    f32 field_08;
    char pad_0c[0x7c];
    ShipParticleStateCopyJitteredPayload payload_88;
} ShipParticleStateCopyJitteredSource;

typedef struct Config {
    u8 pad_000[0x4C];
    u32 field_4C;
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
    s32 field_A4;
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

typedef struct EmitterRebuildStateOwner {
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
} EmitterRebuildStateOwner;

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

typedef enum EmitterRebuildStateBool {
    EMITTER_REBUILD_STATE_BOOL_FALSE,
    EMITTER_REBUILD_STATE_BOOL_TRUE
} EmitterRebuildStateBool;

typedef struct EmitterFreeTwoListsResource {
    char nested_00[1];
} EmitterFreeTwoListsResource;

typedef struct RingEmitterEntriesInitEntry {
    Vec3f position_00;
    s32 angle_0C;
    s32 phase_10;
    f32 span_14;
} RingEmitterEntriesInitEntry;

typedef struct RingEmitterEntriesInitFrame {
    u8 pad_00[0x68];
    f32 scale_68;
    u8 pad_6C[0x14];
    s32 mode_80;
    u8 pad_84[0x54];
    u32 depth_D8;
} RingEmitterEntriesInitFrame;

typedef struct RingEmitterEntriesInitLink {
    u8 pad_00[0x10];
    unsigned int frame_10 /* guest address: RingEmitterEntriesInitFrame * */;
} RingEmitterEntriesInitLink;

typedef struct BurstEmitterTaskOwner BurstEmitterTaskOwner;
typedef struct BurstEmitterTaskTask {
    u8 pad_00[0x0c];
    void *list_0c;
    u8 flags_18;
    u8 state_19;
    u8 pad_1a;
    u8 priority_1b;
    u8 pad_1c[4];
    f32 field_20;
    BurstEmitterTaskOwner *owner_24;
} BurstEmitterTaskTask;

typedef struct BurstEmitterTaskSettings {
    u32 frame_00;
    u8 pad_04[0x10 - 0x04];
    s32 mode_10;
    u8 pad_14[0x24 - 0x14];
    Vec3f position_24;
    u8 pad_30[0x44 - 0x30];
    s32 position_mode_44;
    u32 active_mode_48;
    u8 pad_4c[0x68 - 0x4c];
    f32 spread_68;
    u8 pad_6c[0x80 - 0x6c];
    u32 direction_mode_80;
    u8 pad_84[0xb4 - 0x84];
    u32 countdown_max_b4;
    u32 countdown_min_b8;
} BurstEmitterTaskSettings;

typedef struct BurstEmitterTaskGroup {
    u8 pad_00[0x10];
    GuestPtr settings_10;
} BurstEmitterTaskGroup;

typedef struct ExternalTask {
    BurstEmitterTaskTask **tasks_00;
    u32 active_count_04;
} ExternalTask;

typedef struct BurstEmitterTaskOwner {
    u8 pad_000[0x18];
    u32 flags_18;
    u8 pad_01c[0x38 - 0x1c];
    Vec3f position_38;
    u8 pad_044[0x50 - 0x44];
    Vec3f source_position_50;
    Vec3f derived_position_5c;
    u8 pad_068[0x100 - 0x68];
    GuestPtr resource_100;
    u8 pad_104[0x178 - 0x104];
    u16 id_178;
    u8 pad_17a[0x1c8 - 0x17a];
    GuestPtr group_1c8;
    u8 pad_1cc[0x1d8 - 0x1cc];
    GuestPtr record_task_1d8;
    s32 cleanup_gate_1dc;
    u8 pad_1e0[0x1ec - 0x1e0];
    s8 field_1ec;
    u8 pad_1ed[0x1fa - 0x1ed];
    s8 pending_1fa;
    s8 active_1fb;
    s16 delay_1fc;
    u16 auxiliary_1fe;
    u8 pad_200[0x22c - 0x200];
    u16 slot_count_22c;
    u8 pad_22e[0x236 - 0x22e];
    u16 selector_236;
    u16 child_index_238;
    u8 pad_23a[0x258 - 0x23a];
    f32 scale_258;
    GuestPtr slots_25c;
    GuestPtr parent_payload_260;
    GuestPtr external_task_264;
    u8 pad_268[4];
    u8 marker_26c;
} BurstEmitterTaskOwner;

typedef struct LightTrackPositionNowRouteKey {
    f32 x_00;
    f32 y_04;
    f32 z_08;
    u8 pad_0C[0x0C];
    u32 duration_18;
    f32 u_1C;
    f32 v_20;
} LightTrackPositionNowRouteKey;

typedef struct LightTrackPositionNowRoute {
    LightTrackPositionNowRouteKey keys_00[8];
} LightTrackPositionNowRoute;

typedef struct LightTrackPositionNowRuntime {
    u8 pad_0000[0xC8A];
    u16 key_counts_C8A[11];
    u32 remaining_CA0[227];
    LightTrackPositionNowRoute routes_102C[1];
} LightTrackPositionNowRuntime;

typedef struct KeyInput {
    Vec3f position;
    f32 extra0;
    f32 extra1;
    s32 angle0;
    s32 angle1;
    s32 angle2;
    s32 duration;
} KeyInput;

typedef union LightTrackResourceBuildParameters {
    s32 words[KEY_FIRST_WORD + KEY_MAX * KEY_WORDS];
    struct {
        u8 unknown_00[0x48];
        u32 kind;
        u32 unknown_4C;
        u32 loop;
        u8 unknown_54[0x14];
        s32 count;
    } header;
} LightTrackResourceBuildParameters;

typedef struct FullParameters {
    u32 type;
    LightTrackResourceBuildParameters body;
} FullParameters;

typedef struct LightTrackResourceBuildContext {
    u8 unknown_00[0x10];
    unsigned int parameters /* guest address: FullParameters * */;
} LightTrackResourceBuildContext;

typedef struct Angles {
    u8 unused;
    u8 x;
    u8 y;
    u8 z;
} Angles;

typedef struct LightTrackResourceBuildResource {
    u8 kind;
    u8 unknown_01;
    u8 count;
    u8 unknown_03;
    s32 reverse;
    s32 durations[KEY_MAX + 1];
    u32 total;
    Vec3f positions[KEY_MAX + 1];
    u8 unknown_9C[0xD8];
    f32 extra0[KEY_MAX + 1];
    f32 extra1[KEY_MAX + 1];
    Angles angles[KEY_MAX + 1];
} LightTrackResourceBuildResource;

typedef struct LightTrackResourceBuildOwner {
    u8 unknown_000[0x1C8];
    unsigned int context /* guest address: LightTrackResourceBuildContext * */;
    u8 unknown_1CC[0x90];
    unsigned int resource /* guest address: LightTrackResourceBuildResource * */;
} LightTrackResourceBuildOwner;

typedef struct Selector {
    u32 header;
    u32 enabled;
    Vec3f position;
    f32 extra0;
    f32 extra1;
    Vec3f rotation;
} Selector;

typedef struct EffectKeyframeTrackRestartSettings {
    u8 pad_00[0x2c];
    f32 value_2c;
    f32 value_30;
    f32 value_34;
    u32 value_38;
    u32 value_3c;
    u32 value_40;
    u32 value_44;
    u8 pad_48[0x20];
    f32 value_68;
} EffectKeyframeTrackRestartSettings;

typedef struct EffectKeyframeTrackRestartOwner {
    u8 pad_000[0xb4];
    f32 field_b4;
    f32 field_b8;
    f32 field_bc;
    u32 field_c0;
    u32 field_c4;
    u32 field_c8;
    u8 pad_cc[0x16c - 0xcc];
    u16 field_16c;
    u8 pad_16e[0x1c8 - 0x16e];
    GuestPtr context_1c8;
    u8 pad_1cc[0x1fa - 0x1cc];
    u8 field_1fa;
    u8 field_1fb;
    u16 field_1fc;
    u8 pad_1fe[0x25c - 0x1fe];
    GuestPtr resource_25c;
} EffectKeyframeTrackRestartOwner;

typedef f32 Mtx[4][4];

typedef struct RouteAngles {
    u8 pad_00;
    u8 x;
    u8 y;
    u8 z;
} RouteAngles;

typedef struct RouteResource {
    u8 kind_00;
    u8 pad_01;
    u8 count_02;
    u8 pad_03;
    s32 active_04;
    u32 durations_08[9];
    u32 total_2c;
    Vec3f positions_30[27];
    f32 u_174[9];
    f32 v_198[9];
    RouteAngles angles_1bc[9];
} RouteResource;

typedef struct RouteKey {
    f32 x;
    f32 y;
    f32 z;
    f32 ax;
    f32 ay;
    f32 az;
    u32 duration_18;
    f32 u;
    f32 v;
} RouteKey;

typedef struct RouteRuntime {
    u8 pad_0000[0xC68];
    u32 active_C68[7];
    u16 counts_C84[8];
    u32 remaining_C94[7];
    u32 end_CB0[7];
    RouteKey keys_CCC[7][8];
    u32 enabled_14AC[7];
    u8 values_14C8[8];
    s32 valid_14D0[7];
    Vec3f positions_14EC[7];
} RouteRuntime;

typedef struct SelectorRecord {
    u8 pad_00[8];
    f32 x0;
    f32 y0;
    f32 z0;
    f32 x1;
    f32 y1;
    f32 z1;
    f32 x2;
    f32 y2;
} SelectorRecord;

typedef struct SelectorBank {
    u8 pad_000[0x168];
    SelectorRecord saved_168[5];
} SelectorBank;

typedef struct RouteConstants {
    u8 pad_00[0x30];
    Vec3f origin_30;
    Vec3f origin_3C;
    Vec3f position_48;
} RouteConstants;

typedef struct RouteSettings {
    u8 pad_00[0x44];
    u32 start_active_44;
    u8 pad_48[0x08];
    u32 loop_50;
    u32 has_value_54;
    u32 value_58;
    f32 angle_scale_5C;
    u32 use_path_60;
} RouteSettings;

typedef struct RouteParameters {
    u32 version_00;
    RouteSettings settings_04;
} RouteParameters;

typedef struct RouteContext {
    u8 pad_00[0x10];
    unsigned int parameters_10 /* guest address: RouteParameters * */;
} RouteContext;

typedef struct Attached {
    u8 pad_000[0x1A0];
    u32 field_1A0;
    u8 pad_1A4[0x260 - 0x1A4];
    unsigned int callback_260 /* guest address: void (*)(void) */;
    u8 pad_264[0x31C - 0x264];
    unsigned int callback_31C /* guest address: void (*)(void) */;
} Attached;

typedef struct RouteOwner {
    u8 pad_000[0x38];
    Vec3f position_38;
    u8 pad_044[0xE8 - 0x44];
    unsigned int path_E8 /* guest address: PutmodelExDrawSpriteRecord * */;
    u8 pad_0EC[0x18C - 0xEC];
    f32 frame_18C;
    f32 frame_step_190;
    u8 pad_194[0x1C8 - 0x194];
    unsigned int context_1C8 /* guest address: RouteContext * */;
    u8 pad_1CC[0x1D8 - 0x1CC];
    unsigned int attached_1D8 /* guest address: Attached * */;
    u8 pad_1DC[0x1FA - 0x1DC];
    s8 start_1FA;
    s8 stop_1FB;
    s16 timer_1FC;
    u8 pad_1FE[0x20C - 0x1FE];
    s32 rotation_20C[3];
    u8 pad_218[0x24C - 0x218];
    Vec3f origin_24C;
    u8 pad_258[4];
    unsigned int resource_25C /* guest address: RouteResource * */;
    unsigned int field_260 /* guest address: void * */;
    unsigned int field_264 /* guest address: void * */;
    u8 pad_268[4];
    u8 field_26C;
} RouteOwner;

typedef struct RouteTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A;
    u8 field_1B;
    u8 pad_1C[0x24 - 0x1C];
    RouteOwner *owner_24;
} RouteTask;

typedef struct LoaderState {
    s16 count;
    u8 pad_002[0x402];
    void *owned[32];
    void *pending[32];
} LoaderState;

typedef struct RuntimeFlags {
    u8 pad_00[0x80];
    u32 flags_80;
    u32 flags_84;
    u32 flags_88;
} RuntimeFlags;

typedef struct RouteChoice {
    u16 id;
    u16 weight;
} RouteChoice;

typedef struct RouteRecord {
    u16 count;
    u16 threshold;
    RouteChoice choices[32];
} RouteRecord;

typedef struct RouteGate {
    s32 blocked;
    s32 mode_or_override;
    s32 mode;
} RouteGate;

typedef struct EncounterFilesReleaseState {
    s16 count_0;
    char pad_02[0x402];
    void *owned_404[32];
    void *pending_484[32];
} EncounterFilesReleaseState;

typedef struct CleanupLoop {
    s32 index;
    EncounterFilesReleaseState *entry;
} CleanupLoop;

typedef struct EncounterFilesLoadFlags {
    char pad_00[0x88];
    s32 flags_88;
} EncounterFilesLoadFlags;

_Static_assert(__builtin_offsetof(Task, list_0c) == 0x10, "task link (retail +0x0C) is host +0x10 (SkiesTask)");
_Static_assert(__builtin_offsetof(Task, flags_18) == 0x18, "task flags stay at retail +0x18 (SkiesTask)");
_Static_assert(__builtin_offsetof(Task, priority_1b) == 0x1B, "task +0x1B stays at retail +0x1B (SkiesTask)");
_Static_assert(__builtin_offsetof(Task, owner_24) == 0x28, "task slot 0 is host +0x28 (SkiesTask)");
_Static_assert(__builtin_offsetof(Group, parameters_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(RecordTask, id_178) == 0x178, "script state +0x178 keeps its retail offset");
_Static_assert(__builtin_offsetof(RecordTask, callback_260) == 0x260, "script state callback slot 0 is retail +0x260");
_Static_assert(__builtin_offsetof(RecordTask, callback_31c) == 0x31C, "script state slot-47 hook is retail +0x31C");
_Static_assert(sizeof(RecordTask) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(sizeof(Resource) == 8, "texture lists are 8 bytes");
_Static_assert(__builtin_offsetof(ResourceInner, field_08) == 0x08, "texture record resource word is +0x08");
_Static_assert(sizeof(ChildPayload) == 0x80, "the child payload is 0x80 bytes");
_Static_assert(sizeof(ParentPayload) == 0x108, "the runtime state is 0x108 bytes");
_Static_assert(__builtin_offsetof(Owner, position_38) == 0x38, "actor +0x38 keeps its retail offset");
_Static_assert(__builtin_offsetof(Owner, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(Owner, id_178) == 0x178, "actor +0x178 keeps its retail offset");
_Static_assert(__builtin_offsetof(Owner, group_1c8) == 0x1C8, "actor field record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(Owner, record_task_1d8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(Owner, cleanup_gate_1dc) == 0x1DC, "actor +0x1DC keeps its retail offset");
_Static_assert(__builtin_offsetof(Owner, pending_1fa) == 0x1FA, "actor +0x1FA keeps its retail offset");
_Static_assert(__builtin_offsetof(Owner, slot_count_22c) == 0x22C, "actor +0x22C keeps its retail offset");
_Static_assert(__builtin_offsetof(Owner, child_index_238) == 0x238, "actor +0x238 keeps its retail offset");
_Static_assert(__builtin_offsetof(Owner, scale_258) == 0x258, "actor +0x258 keeps its retail offset");
_Static_assert(__builtin_offsetof(Owner, slots_25c) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(__builtin_offsetof(Owner, parent_payload_260) == 0x260, "actor per-kind slot is retail +0x260");
_Static_assert(__builtin_offsetof(Owner, external_task_264) == 0x264, "actor per-kind slot is retail +0x264");
_Static_assert(__builtin_offsetof(Owner, marker_26c) == 0x26C, "actor +0x26C keeps its retail offset");
_Static_assert(sizeof(Owner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(PutmodelExDrawModelOwner, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(PutmodelExDrawModelOwner, field_18C) == 0x18C, "actor +0x18C keeps its retail offset");
_Static_assert(__builtin_offsetof(PutmodelExDrawModelOwner, matrix_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(PutmodelExDrawModelOwner, nodes_260) == 0x260, "actor per-kind slot is retail +0x260");
_Static_assert(sizeof(PutmodelExDrawModelOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(PutmodelExDrawModelContext, frames_08) == 0x08, "pose context frame table is retail +0x08");
_Static_assert(__builtin_offsetof(PutmodelExDrawModelContext, scale_120) == 0x120, "pose context keeps its retail layout");
_Static_assert(sizeof(PutmodelExDrawModelContext) == 0x124, "the pose context is 0x124 bytes (putmodel_ex_setup)");
_Static_assert(__builtin_offsetof(PutmodelExDrawSpriteOwner, record_0E8) == 0xE8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(PutmodelExDrawSpriteOwner, timer_18C) == 0x18C, "actor +0x18C keeps its retail offset");
_Static_assert(__builtin_offsetof(PutmodelExDrawSpriteOwner, delta_204) == 0x204, "actor +0x204 keeps its retail offset");
_Static_assert(__builtin_offsetof(PutmodelExDrawSpriteOwner, vector_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(PutmodelExDrawSpriteOwner, nodes_260) == 0x260, "actor per-kind slot is retail +0x260");
_Static_assert(sizeof(PutmodelExDrawSpriteOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(PutmodelExDrawSpriteContext, value_008) == 0x08, "pose context frame table is retail +0x08");
_Static_assert(__builtin_offsetof(PutmodelExDrawSpriteContext, output_070) == 0x70, "pose context keeps its retail layout");
_Static_assert(__builtin_offsetof(PutmodelExDrawSpriteContext, factor_120) == 0x120, "pose context keeps its retail layout");
_Static_assert(sizeof(PutmodelExDrawSpriteContext) == 0x124, "the pose context is 0x124 bytes (putmodel_ex_setup)");
_Static_assert(__builtin_offsetof(BAC_Owner, resource_owner_e4) == 0xE4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(BAC_Owner, resource_e8) == 0xE8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(BAC_Owner, model_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(BAC_Owner, sound_a_204) == 0x204, "actor +0x204 keeps its retail offset");
_Static_assert(__builtin_offsetof(BAC_Owner, field_24c) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(sizeof(BAC_Owner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(BAC_Frame, table) == 0x08, "pose context frame table is retail +0x08");
_Static_assert(__builtin_offsetof(BAC_Frame, range_10e) == 0x10E, "pose context keeps its retail layout");
_Static_assert(sizeof(BAC_Frame) <= 0x124, "the pose context is 0x124 bytes (putmodel_ex_setup)");
_Static_assert(__builtin_offsetof(PutmodelExRestartPoseLink, frame_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(PutmodelExRestartPoseObject, resource_E4) == 0xE4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(PutmodelExRestartPoseObject, start_11C) == 0x11C, "actor +0x11C keeps its retail offset");
_Static_assert(__builtin_offsetof(PutmodelExRestartPoseObject, link_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(PutmodelExRestartPoseObject, depth_1FC) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(__builtin_offsetof(PutmodelExRestartPoseObject, target_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(PutmodelExRestartPoseObject, handle_25C) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(sizeof(PutmodelExRestartPoseObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(PutmodelExRestartPoseOwner, object_24) == 0x28, "task slot 0 is host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(PutmodelExRestartPoseRecord, entries_08) == 0x08, "pose context frame table is retail +0x08");
_Static_assert(__builtin_offsetof(PutmodelExRestartPoseRecord, kind_FE) == 0xFE, "pose context keeps its retail layout");
_Static_assert(sizeof(PutmodelExRestartPoseRecord) <= 0x124, "the pose context is 0x124 bytes (putmodel_ex_setup)");
_Static_assert(__builtin_offsetof(PutmodelExFillPoseResource, config_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(PutmodelExFillPoseOwner, field_0E4) == 0xE4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(PutmodelExFillPoseOwner, field_0E8) == 0xE8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(PutmodelExFillPoseOwner, resource_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(PutmodelExFillPoseOwner, sound_b_206) == 0x206, "actor +0x206 keeps its retail offset");
_Static_assert(sizeof(PutmodelExFillPoseOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(PutmodelExFillPoseFrame, value_08) == 0x08, "pose context frame table is retail +0x08");
_Static_assert(__builtin_offsetof(PutmodelExFillPoseFrame, scale_120) == 0x120, "pose context keeps its retail layout");
_Static_assert(sizeof(PutmodelExFillPoseFrame) == 0x124, "the pose context is 0x124 bytes (putmodel_ex_setup)");
_Static_assert(__builtin_offsetof(PutmodelExTaskTask, flags_18) == 0x18, "task flags at +0x18 (task.h)");
_Static_assert(__builtin_offsetof(PutmodelExTaskTask, owner_24) == 0x28, "task slot 0 is host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(PutmodelExTaskOwner, data_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(PutmodelExTaskOwner, clock_holder_1c8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(PutmodelExTaskOwner, data_25c) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(__builtin_offsetof(PutmodelExTaskOwner, data_268) == 0x268, "actor per-kind slot is retail +0x268");
_Static_assert(sizeof(PutmodelExTaskOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SnapshotChildStepMotionBAC_Owner, resource_owner_e4) == 0xE4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(SnapshotChildStepMotionBAC_Owner, resource_e8) == 0xE8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(SnapshotChildStepMotionBAC_Owner, model_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(SnapshotChildStepMotionBAC_Owner, motion) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(SnapshotChildStepMotionBAC_Owner, field_20c) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(SnapshotChildStepMotionBAC_Owner, field_24c) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(sizeof(SnapshotChildStepMotionBAC_Owner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SnapshotChildStepMotionBAC_Frame, table) == 0x08, "snapshot frame table is retail +0x08");
_Static_assert(__builtin_offsetof(SnapshotChildStepMotionBAC_Frame, range_10e) == 0x10E, "the snapshot keeps its retail layout");
_Static_assert(sizeof(SnapshotChildStepMotionBAC_Frame) <= 0x124, "the snapshot is 0x124 bytes (snapshot_effect_task)");
_Static_assert(__builtin_offsetof(Context, settings) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(Controller, mirror_08) == 0x08, "script state target is retail +0x08");
_Static_assert(__builtin_offsetof(Controller, state_1A0) == 0x1A0, "script state +0x1A0 keeps its retail offset");
_Static_assert(sizeof(Controller) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(Snapshot, table_08) == 0x08, "snapshot frame table is retail +0x08");
_Static_assert(__builtin_offsetof(Snapshot, input_70) == 0x70, "the snapshot keeps its retail layout");
_Static_assert(__builtin_offsetof(Snapshot, limit_FA) == 0xFA, "the snapshot keeps its retail layout");
_Static_assert(sizeof(Snapshot) <= 0x124, "the snapshot is 0x124 bytes (snapshot_effect_task)");
_Static_assert(__builtin_offsetof(struct Actor, model_E4) == 0xE4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(struct Actor, frames_E8) == 0xE8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(struct Actor, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(struct Actor, id_17A) == 0x17A, "actor +0x17A keeps its retail offset");
_Static_assert(__builtin_offsetof(struct Actor, context) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(struct Actor, controller) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(struct Actor, spin_x_208) == 0x208, "actor +0x208 keeps its retail offset");
_Static_assert(__builtin_offsetof(struct Actor, play_21D) == 0x21D, "actor +0x21D keeps its retail offset");
_Static_assert(__builtin_offsetof(struct Actor, slot_238) == 0x238, "actor +0x238 keeps its retail offset");
_Static_assert(__builtin_offsetof(struct Actor, target_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(struct Actor, handle_25C) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(__builtin_offsetof(struct Actor, snapshot_260) == 0x260, "actor per-kind slot is retail +0x260");
_Static_assert(__builtin_offsetof(struct Actor, children_264) == 0x264, "actor per-kind slot is retail +0x264");
_Static_assert(sizeof(struct Actor) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(struct SnapshotChildTaskTask, parent) == 0x08, "task parent at +0x08 (task.h)");
_Static_assert(__builtin_offsetof(struct SnapshotChildTaskTask, flags) == 0x18, "task flags at +0x18 (task.h)");
_Static_assert(__builtin_offsetof(struct SnapshotChildTaskTask, priority) == 0x1B, "task kind at +0x1B (task.h)");
_Static_assert(__builtin_offsetof(struct SnapshotChildTaskTask, depth_20) == 0x20, "task priority at +0x20 (task.h)");
_Static_assert(__builtin_offsetof(struct SnapshotChildTaskTask, actor) == 0x28, "task slot 0 is host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(SnapshotEffectTaskController, update) == 0x260, "script state callback slot 0 is retail +0x260");
_Static_assert(__builtin_offsetof(SnapshotEffectTaskController, finish) == 0x31C, "script state slot-47 hook is retail +0x31C");
_Static_assert(sizeof(SnapshotEffectTaskController) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(SnapshotEffectTaskContext, settings) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(SnapshotEffectTaskTask, owner) == 0x10, "task link (retail +0x0C) is host +0x10 (task.h)");
_Static_assert(__builtin_offsetof(SnapshotEffectTaskTask, flags) == 0x18, "task flags at +0x18 (task.h)");
_Static_assert(__builtin_offsetof(SnapshotEffectTaskTask, priority) == 0x1B, "task kind at +0x1B (task.h)");
_Static_assert(__builtin_offsetof(SnapshotEffectTaskTask, actor) == 0x28, "task slot 0 is host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(SnapshotEffectTaskActor, model) == 0xE4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(SnapshotEffectTaskActor, render_model) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(SnapshotEffectTaskActor, id) == 0x17A, "actor +0x17A keeps its retail offset");
_Static_assert(__builtin_offsetof(SnapshotEffectTaskActor, context) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(SnapshotEffectTaskActor, controller) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(SnapshotEffectTaskActor, start_child) == 0x1FA, "actor +0x1FA keeps its retail offset");
_Static_assert(__builtin_offsetof(SnapshotEffectTaskActor, counter) == 0x232, "actor +0x232 keeps its retail offset");
_Static_assert(__builtin_offsetof(SnapshotEffectTaskActor, slot) == 0x238, "actor +0x238 keeps its retail offset");
_Static_assert(__builtin_offsetof(SnapshotEffectTaskActor, model_handle) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(__builtin_offsetof(SnapshotEffectTaskActor, child_or_snapshot) == 0x260, "actor per-kind slot is retail +0x260");
_Static_assert(__builtin_offsetof(SnapshotEffectTaskActor, children) == 0x264, "actor per-kind slot is retail +0x264");
_Static_assert(__builtin_offsetof(SnapshotEffectTaskActor, snapshot) == 0x268, "actor per-kind slot is retail +0x268");
_Static_assert(__builtin_offsetof(SnapshotEffectTaskActor, active) == 0x26C, "actor +0x26C keeps its retail offset");
_Static_assert(sizeof(SnapshotEffectTaskActor) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(SnapshotEffectTaskSnapshot) == 0x124, "the snapshot is 0x124 bytes");
_Static_assert(__builtin_offsetof(AttachedParticlePlaceDrawConfig, table_34) == 0x34, "particle state frame is retail +0x34");
_Static_assert(sizeof(AttachedParticlePlaceDrawConfig) <= 0x80, "a child's particle state is 0x80 bytes (burst_emitter_task)");
_Static_assert(__builtin_offsetof(AttachedParticlePlaceDrawState, table_2C) == 0x2C, "runtime state frame table is retail +0x2C");
_Static_assert(__builtin_offsetof(AttachedParticlePlaceDrawState, scale_38) == 0x38, "the runtime state keeps its retail layout");
_Static_assert(__builtin_offsetof(AttachedParticlePlaceDrawState, input_40) == 0x40, "the runtime state keeps its retail layout");
_Static_assert(sizeof(AttachedParticlePlaceDrawState) <= 0x108, "the runtime state is 0x108 bytes (burst_emitter_task)");
_Static_assert(__builtin_offsetof(AttachedParticlePlaceDrawNode, metadata_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(AttachedParticlePlaceDrawObject, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(AttachedParticlePlaceDrawObject, draw_176) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(AttachedParticlePlaceDrawObject, node_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(AttachedParticlePlaceDrawObject, offset_20C) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(AttachedParticlePlaceDrawObject, target_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(AttachedParticlePlaceDrawObject, config_260) == 0x260, "actor per-kind slot is retail +0x260");
_Static_assert(sizeof(AttachedParticlePlaceDrawObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(AttachedParticlePlaceDrawOther, state_260) == 0x260, "actor per-kind slot is retail +0x260");
_Static_assert(sizeof(AttachedParticlePlaceDrawOther) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(OwnerState, inner) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(ChildParticleTaskController, data) == 0x10, "record parameter list is retail +0x10");
_Static_assert(sizeof(ChildParticleTaskRelation) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(sizeof(ChildParticleTaskPayload) == 0x80, "a child's particle state is 0x80 bytes (burst_emitter_task)");
_Static_assert(__builtin_offsetof(ChildParticleTaskParentPayload, frames) == 0x2C, "runtime state frame table is retail +0x2C");
_Static_assert(__builtin_offsetof(ChildParticleTaskParentPayload, matrix) == 0xC0, "the runtime state keeps its retail layout");
_Static_assert(sizeof(ChildParticleTaskParentPayload) <= 0x108, "the runtime state is 0x108 bytes (burst_emitter_task)");
_Static_assert(__builtin_offsetof(ChildParticleTaskObject, resource_e8) == 0xE8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ChildParticleTaskObject, resource_ec) == 0xEC, "actor resource slot is retail +0xEC");
_Static_assert(__builtin_offsetof(ChildParticleTaskObject, word_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(ChildParticleTaskObject, half_176) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(ChildParticleTaskObject, resource_state) == 0x19C, "actor +0x19C keeps its retail offset");
_Static_assert(__builtin_offsetof(ChildParticleTaskObject, controller) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ChildParticleTaskObject, relation) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(ChildParticleTaskObject, delay) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(__builtin_offsetof(ChildParticleTaskObject, vector_20c) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(ChildParticleTaskObject, slot) == 0x238, "actor +0x238 keeps its retail offset");
_Static_assert(__builtin_offsetof(ChildParticleTaskObject, offset) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(ChildParticleTaskObject, pending) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(__builtin_offsetof(ChildParticleTaskObject, payload) == 0x260, "actor per-kind slot is retail +0x260");
_Static_assert(__builtin_offsetof(ChildParticleTaskObject, list) == 0x264, "actor per-kind slot is retail +0x264");
_Static_assert(sizeof(ChildParticleTaskObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ChildParticleTaskTask, parent) == 0x08, "task parent at +0x08 (task.h)");
_Static_assert(__builtin_offsetof(ChildParticleTaskTask, flags) == 0x18, "task flags at +0x18 (task.h)");
_Static_assert(__builtin_offsetof(ChildParticleTaskTask, byte_1b) == 0x1B, "task kind at +0x1B (task.h)");
_Static_assert(__builtin_offsetof(ChildParticleTaskTask, object) == 0x28, "task slot 0 is host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(EmitterRebuildStateOwner, field_E4) == 0xE4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(EmitterRebuildStateOwner, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(EmitterRebuildStateOwner, mode_176) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(EmitterRebuildStateOwner, holder_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(EmitterRebuildStateOwner, short_202) == 0x202, "actor +0x202 keeps its retail offset");
_Static_assert(__builtin_offsetof(EmitterRebuildStateOwner, node_count_22C) == 0x22C, "actor +0x22C keeps its retail offset");
_Static_assert(__builtin_offsetof(EmitterRebuildStateOwner, owner_scale_258) == 0x258, "actor +0x258 keeps its retail offset");
_Static_assert(__builtin_offsetof(EmitterRebuildStateOwner, nodes_25C) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(__builtin_offsetof(EmitterRebuildStateOwner, table_264) == 0x264, "actor per-kind slot is retail +0x264");
_Static_assert(sizeof(EmitterRebuildStateOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RuntimeData, path_2C) == 0x2C, "runtime state frame table is retail +0x2C");
_Static_assert(__builtin_offsetof(RuntimeData, owner_resource_5C) == 0x5C, "runtime state texture list is retail +0x5C");
_Static_assert(__builtin_offsetof(RuntimeData, value_AC) == 0xAC, "the runtime state keeps its retail layout");
_Static_assert(__builtin_offsetof(RuntimeData, random_100) == 0x100, "the runtime state keeps its retail layout");
_Static_assert(sizeof(RuntimeData) <= 0x108, "the runtime state is 0x108 bytes (burst_emitter_task)");
_Static_assert(__builtin_offsetof(struct BurstEmitterTaskTask, list_0c) == 0x10, "task link (retail +0x0C) is host +0x10 (task.h)");
_Static_assert(__builtin_offsetof(struct BurstEmitterTaskTask, flags_18) == 0x18, "task flags at +0x18 (task.h)");
_Static_assert(__builtin_offsetof(struct BurstEmitterTaskTask, priority_1b) == 0x1B, "task kind at +0x1B (task.h)");
_Static_assert(__builtin_offsetof(struct BurstEmitterTaskTask, field_20) == 0x20, "task priority at +0x20 (task.h)");
_Static_assert(__builtin_offsetof(struct BurstEmitterTaskTask, owner_24) == 0x28, "task slot 0 is host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(struct BurstEmitterTaskGroup, settings_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(struct RecordTask, callback_260) == 0x260, "script state callback slot 0 is retail +0x260");
_Static_assert(__builtin_offsetof(struct RecordTask, callback_31c) == 0x31C, "script state slot-47 hook is retail +0x31C");
_Static_assert(sizeof(struct RecordTask) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(sizeof(struct ChildPayload) == 0x80, "a child's particle state is 0x80 bytes");
_Static_assert(__builtin_offsetof(struct ParentPayload, object_60) == 0x60, "the runtime state keeps its retail layout");
_Static_assert(sizeof(struct ParentPayload) == 0x108, "the runtime state is 0x108 bytes");
_Static_assert(__builtin_offsetof(struct BurstEmitterTaskOwner, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(struct BurstEmitterTaskOwner, id_178) == 0x178, "actor +0x178 keeps its retail offset");
_Static_assert(__builtin_offsetof(struct BurstEmitterTaskOwner, group_1c8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(struct BurstEmitterTaskOwner, record_task_1d8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(struct BurstEmitterTaskOwner, pending_1fa) == 0x1FA, "actor +0x1FA keeps its retail offset");
_Static_assert(__builtin_offsetof(struct BurstEmitterTaskOwner, child_index_238) == 0x238, "actor +0x238 keeps its retail offset");
_Static_assert(__builtin_offsetof(struct BurstEmitterTaskOwner, scale_258) == 0x258, "actor +0x258 keeps its retail offset");
_Static_assert(__builtin_offsetof(struct BurstEmitterTaskOwner, slots_25c) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(__builtin_offsetof(struct BurstEmitterTaskOwner, parent_payload_260) == 0x260, "actor per-kind slot is retail +0x260");
_Static_assert(__builtin_offsetof(struct BurstEmitterTaskOwner, external_task_264) == 0x264, "actor per-kind slot is retail +0x264");
_Static_assert(__builtin_offsetof(struct BurstEmitterTaskOwner, marker_26c) == 0x26C, "actor +0x26C keeps its retail offset");
_Static_assert(sizeof(struct BurstEmitterTaskOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(EffectKeyframeTrackRestartSettings, value_68) == 0x68, "parameter list +0x68 keeps its retail offset");
_Static_assert(__builtin_offsetof(BurstEmitterTaskGroup, settings_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(EffectKeyframeTrackRestartOwner, field_c8) == 0x0C8, "actor +0xC8 keeps its retail offset");
_Static_assert(__builtin_offsetof(EffectKeyframeTrackRestartOwner, context_1c8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(EffectKeyframeTrackRestartOwner, field_1fc) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(__builtin_offsetof(EffectKeyframeTrackRestartOwner, resource_25c) == 0x25C, "actor +0x25C slot is retail +0x25C");
_Static_assert(sizeof(EffectKeyframeTrackRestartOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(EncounterFilesReleaseState, owned_404) == 0x408, "battle_stage_files's host layout");
_Static_assert(__builtin_offsetof(EncounterFilesReleaseState, pending_484) == 0x508, "battle_stage_files's host layout");

extern BAC_Constants effect_children_vector_constants;
extern const Vec3f burst_emitter_circle_centre;
extern const Vec3f ring_emitter_circle_centre;
extern Vec3f child_particle_pivot;
extern Vec3f countdown_emitter_circle_centre;
extern char putmodel_ex_draw_model_message[];
extern char burst_emitter_message[];
extern const char light_track_resource_build_message[];
extern char encounter_file_strings[];
extern char encounter_pick_entry_message[];
extern char encounter_data_copy[];
extern s16 battle_setup[];
extern LoaderState battle_stage_files;
extern u8 party_derived_stats[];
extern LightTrackPositionNowRuntime field_script_state;
extern Selector scene_lights[];
extern s8 script_byte_variables[];
extern RuntimeFlags event_flag_bits;
extern LiveCamera live_camera;
extern f32 camera_view[3];
extern EffectChildrenGlobal party_route;
extern f32 fog_near;
extern f32 fog_far;
extern s32 worldmap_zone_found;
extern s32 worldmap_encounter_zone;
extern s32 worldmap_encounter_area;
extern s32 snapshot_special_actor_id;
extern u16 encounter_picked_zone;
extern f32 encounter_meter;
extern void *encounter_enemies_file;
extern void *encounter_rates_file;
extern s32 encounter_step_count;
extern int forced_battle_index;
extern int forced_battle_event;
extern int forced_battle_setup_event;
extern u32 forced_battle_pending;
extern int forced_battle_transition;
extern s32 encounter_scheduler_state;
extern s32 field_menu_open;
extern s32 player_script_held;
extern u16 floor_encounter_zone;
extern f32 encounter_move_amount;
extern s32 encounter_gate;
extern s32 player_input_diverted;
extern void *player_actor;
extern s32 player_footprint_points;
extern char *field_directory;
extern void *encounter_data;
extern u8 *encounter_rates_block;
extern s32 fade_overlay_shown;
extern s32 object_draw_cull_off;
extern f32 view_near;

extern f64 __fabs(f64 value);
extern void battle_shared_state_init_for_index(int route);
extern u32 route_chain_list_word(FieldActor *owner, s32 index);
extern void texcoord_translate_tree_forward(void *, s16, s16, s32);
extern void *model_uv_table_build(void *owner);
extern void effect_chunk_select(Owner *owner, s32 index);
extern void effect_motion_start(Owner *owner, s32 index, f32 value);
extern Task *effect_child_spawn(Task *task, void *callback, u16 id, Group *group);
extern void effect_object_draw_offset(PutmodelExDrawModelOwner *owner, s32 frame, u32 resource);
extern void effect_object_param_flags(PutmodelExFillPoseOwner *owner);
extern void effect_attach_record_apply(Owner *owner, Vec3f *position);
extern f32 model_extent_scaled(s32, void *, f32 *);
extern u8 unit_float_to_alpha(f32 value);
extern f32 alpha_to_unit_float(u8 value);
extern u8 negative_float_to_alpha(f32 value);
extern f32 byte_offset_from_255_scaled(u8 value);
extern Task *slot_list_find_finished(void *external_task, s32 count);
extern void effect_particles_run(void *list);
extern void effect_task_clear_callback(SnapshotChildTaskTask *task);
extern void slot_list_release_children(void *external_task, s32 count);
extern void slot_list_free(void *external_task, s32 count);
extern void slot_list_clear_slot(SnapshotChildTaskSlotList *list, s32 index);
extern s32 slot_list_insert(void *external_task, Task *child, s32 count);
extern SnapshotEffectTaskSlotList *slot_list_allocate(int);
extern void effect_blend_mode_apply(PutmodelExParamsFromSettingsInput *input, s32 mode, u8 *value);
extern void attached_actor_pose(BurstEmitterTaskOwner *owner);
extern void effect_emitter_pose_resolve(Owner *owner, void *object);
extern void effect_object_resolve_placement(BAC_Owner *);
extern u32 pair_table_second_word(void *, u32, u32);
extern u32 pair_table_first_word(void *table, u32 index, u32 count);
extern void point_push_from_origin(Vec3f *, Vec3f *, f32);
extern void point_on_horizontal_circle(Vec3f *out, Vec3f *base, f32 scale, s32 angle);
extern void matrix_rotation_angles_yxz(s32 mode, Vec3f *rotation);
extern void matrix_rotation_angles_zyx(s32 mode, void *matrix);
extern void camera_angles_copy_masked(Vec3f *position, Vec3f *rotation, s32 mode);
extern void effect_rotation_from_points(Vec3f *from, Vec3f *to, void *out, s8 mode, u32 mask);
extern void *effect_parameter_address(PutmodelExFillPoseOwner *owner, s32 kind);
extern s32 effect_param_pairs_count(PutmodelExFillPoseOwner *owner, s32 kind);
extern Resource *object_texture_list(Owner *owner);
extern void effect_quad_draw_input(void *input, void *origin, void *position, u32 flags);
extern void effect_quad_draw_offset(PutmodelExDrawSpriteAfterimagesOutput *output, PutmodelExDrawSpriteAfterimagesNode *node, void *payload);
extern void effect_quad_draw_scrolling(DrawInput *input, Vec3f *origin, Vec3s32 *position, s32 z, f32 *scale, u32 draw, s32 flags);
extern void particle_emitter_callback13(void);
extern void effect_callback0_empty(void);
extern void effect_attach_update(PutmodelExRunFrameOwner *owner, PutmodelExRunFrameTarget *target);
extern void effect_attach_apply_if_fixed(Owner *owner);
extern void child_particle_task_culled(Task *task);
extern void fog_turn_off(void);
extern void fog_set_linear(u32 color, f32 scale);
extern s32 fade_layer_object_shown(Actor *route);
extern void route_task_release(Task *task);
extern s32 player_action_class(void);
extern s32 script_actor_step(Owner *owner);
extern void actor_script_state_free(Owner *owner);
extern s32 actor_script_state_create(RouteTask *task);
extern s32 actor_poll_sync_record(Owner *owner);
extern s32 pose_link_active(RouteOwner *owner);
extern void route_object_refresh_chain_word(s32 index, FieldActor *owner);
extern s32 actor_route_animation(s32 index, FieldActor *owner, f32 value);
extern void loader_release(SkiesLoader *loader);
extern SkiesLoader *loader_open_sync(const char *path);
extern s32 loader_load_sync(SkiesLoader *loader);
extern void *model_chunk_skip_known_header(void *resource);
extern void clip_planes_pop(void);
extern void clip_planes_push(void);
extern void draw_context_pop(s32 mode);
extern s32 draw_context_push(void *record);
extern void draw_context_init_default(void *render);
extern void *file_request_take_result(void *pending);
extern void file_request_cancel_owner(void *pending);
extern s32 file_request_is_complete(void *pending);
extern int file_exists_on_disc(char *path);
extern void scene_light_set_numbered(s32 route, s32 selector, f32 x, f32 y, f32 z, f32 u, f32 v, f32 ax, f32 ay, f32 az);
extern void scene_light_set_directional(s32 selector, f32 x, f32 y, f32 z, f32 ax, f32 ay, f32 az);
extern void scene_light_set_colour(s32 selector, f32 ax, f32 ay, f32 az);
extern void scene_light_set_point(s32 selector, f32 x, f32 y, f32 z, f32 u, f32 v, f32 ax, f32 ay, f32 az);
extern s32 model_load_background_flag(void);
extern void debug_print_compiled_out(char *format, ...);
extern void words_copy_block(void *destination, void *source, unsigned int size);
extern void arena_free_list0(void *allocation);
extern void arena_free_list0_clone(void *resource);
extern void *arena_allocate_counted_list0(s32 heap, u32 size);
extern void *arena_allocate_tracked(int size);
extern void arena_move_to_list(s32 mode, void *resource);
extern void motion_sample_first_node(void *, Vec3f *, Vec3f *, Vec3f *, f32);
extern u16 motion_drive_targets_from_path(RoutePath *path, Vec3f *current, f32 frame, Vec3f *next);
extern void texcoord_clear_tree_flags(void *);
extern void texcoord_table_free(void *resource);
extern s32 resource_group_ids_all_status_one(s32 id);
extern void texture_cache_release_list(Resource *resource, s32 mode);
extern s32 texture_cache_register_list(Resource *resource);
extern int fn_8025CB24(char *destination, const char *format, ...);
extern u32 game_rand(void);
extern f64 fn_8026216C(f64);
extern f64 fn_802629F0(f64, f64);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern f32 angle_cosine_16bit(s32);
extern f32 angle_sine_16bit(s32);
extern f32 math_signed_sqrt(double value);
extern void render_matrix_transform_point(void *matrix, Vec3f *in, Vec3f *out);
extern void render_matrix_project_to_screen(void *camera, const Vec3f *position, ChildParticleTaskVec2 *projected);
extern void render_matrix_rotate_zyx(Mtx matrix, s32 x, s32 y, s32 z);
extern void render_matrix_translate(Mtx matrix, f32 x, f32 y, f32 z);
extern void render_matrix_set_identity(s32 mode);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void render_matrix_current_rotate_euler(Vec3f *vector, s32 mode);
extern void render_matrix_current_translate(void *vector);
extern void render_set_clamped_wrap(s32 mode);
extern void render_set_depth_test(s32 enabled, s32 mode, s32 update);
extern void render_texture_select_list(Resource *resource);
extern void view_set_near_far(f32 first, f32 second);
extern void *memcpy(void *destination, const void *source, u32 length);

void countdown_child_emitter_task(Task *task);
void putmodel_ex_params_from_settings(PutmodelExParamsFromSettingsOwner *owner, PutmodelExParamsFromSettingsParams *params);
void putmodel_ex_advance_clock(PutmodelExAdvanceClockOwner *owner, PutmodelExAdvanceClockContext *context);
void putmodel_ex_draw_afterimages(PutmodelExDrawAfterimagesOwner *owner, PutmodelExDrawAfterimagesContext *context);
void putmodel_ex_draw_sprite_afterimages(PutmodelExDrawSpriteAfterimagesOwner *owner, PutmodelExDrawSpriteAfterimagesContext *context);
void putmodel_ex_draw_model(PutmodelExDrawModelOwner *owner, PutmodelExDrawModelContext *context);
void putmodel_ex_draw_sprite(PutmodelExDrawSpriteOwner *owner, PutmodelExDrawSpriteContext *context);
void putmodel_ex_step_pose(BAC_Owner *owner, BAC_Frame *frame);
void putmodel_ex_restart_pose(PutmodelExRestartPoseOwner *owner, PutmodelExRestartPoseRecord *record);
void putmodel_ex_fill_pose(PutmodelExFillPoseOwner *owner, PutmodelExFillPoseFrame *frame);
void putmodel_ex_run_frame(PutmodelExRunFrameTask *task, PutmodelExRunFrameOwner *owner);
void putmodel_ex_wait_trigger(PutmodelExWaitTriggerObject *object, PutmodelExWaitTriggerChild *child);
void putmodel_ex_setup(PutmodelExSetupTask *task, FieldActor *owner);
void putmodel_ex_task(PutmodelExTaskTask *task, PutmodelExTaskOwner *owner);
void snapshot_fill_draw_input(SourceObject *source, DestinationState *destination);
void snapshot_child_step_motion(SnapshotChildStepMotionBAC_Owner *owner, SnapshotChildStepMotionBAC_Owner *input_owner, SnapshotChildStepMotionBAC_Frame *frame);
void snapshot_child_task(SnapshotChildTaskTask *task);
void snapshot_effect_state_from_settings(SnapshotEffectStateFromSettingsSource *source, SnapshotEffectStateFromSettingsState *state);
void snapshot_child_prime(SkiesTask *source, SnapshotChildPrimeState *state);
void snapshot_effect_task(SnapshotEffectTaskTask *task);
void attached_particle_place_draw(AttachedParticlePlaceDrawObject *self, AttachedParticlePlaceDrawOther *other);
int effect_input_missing(FieldActor *obj);
void rotate_point_xz_about(f32 *out, f32 *base, s32 angle);
s32 point_push_from_centre(Vec3f *point, Vec3f *center, s32 planar, f32 distance);
void child_particle_task(ChildParticleTaskTask *task);
void ship_particle_state_copy_jittered(ShipParticleStateCopyJitteredSource *source, ShipParticleStateCopyJitteredPayload *destination);
void emitter_rebuild_state(EmitterRebuildStateOwner *owner, RuntimeData *data);
void emitter_free_two_lists(FieldActor *owner);
void ring_emitter_entries_init(FieldActor *object);
void burst_emitter_task(BurstEmitterTaskTask *task);
void light_track_position_now(s32 route, f32 *position, f32 *extra);
void light_track_resource_build(LightTrackResourceBuildOwner *owner);
void effect_keyframe_track_restart(EffectKeyframeTrackRestartOwner *owner);
void light_track_effect_task(RouteTask *task);
void encounter_request_battle(int setup_event, int event, int battle_index, int transition);
s32 encounter_pick_entry(void);
s32 encounter_scheduler_step(void);
void encounter_files_release(void);
unsigned int skies_rates_encounter_steps(void); /* src/features/cheats/rates.c */
float skies_rates_encounter_weight(void);
float skies_rule_encounter_scale(void); /* src/features/scripting/mod_rules.c */
void skies_intro_logo_afterimage(const void *node, const u32 *pose, f32 frame); /* src/features/logo/intro_logo.cpp */
void encounter_files_load(void);

/* --- 0x800B96D8: slot-countdown child emitter task --- */

#define COUNTDOWN_CHILD_EMITTER_TASK_PARAMETERS(owner) ((Parameters *)HOST(((Group *)HOST((owner)->group_1c8))->parameters_10))

#define RESOURCE(owner) ((Resource *)HOST((owner)->resource_100))

#define COUNTDOWN_CHILD_EMITTER_TASK_EXTERNAL(owner) ((SlotList *)HOST((owner)->external_task_264))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the
 * actor (a 0x270-byte payload) and its script state (actor +0x1D8, 0x320 bytes) keep
 * their retail layout, so the texture list (+0x100), field record (+0x1C8), the
 * record's parameter list (record +0x10), the state slot and the per-kind slots
 * (+0x25C emitter slots, +0x260 runtime state, +0x264 child slot list) hold guest
 * addresses (guest.h), read through HOST() and stored through GUEST(), in this actor
 * and in each child's (+0x260 particle payload). The handlers stored into the state's
 * callback slots (+0x260, +0x31C) are guest addresses of the retail functions: a
 * host function pointer does not fit there. The texture list keeps its retail layout
 * (texture_cache_release_list: entry word, then 12-byte records whose +0x08 resource word is a guest
 * address). The task header is the host SkiesTask (task.h): the decomp's 8-byte link
 * (retail +0x0C) at host +0x10 and its `u8 pad_10[8]` put the flags at host +0x20; the
 * pad is dropped, keeping flags, state and priority at their retail +0x18..+0x1B and
 * the object in slot 0 at host +0x28. The 0x108-byte runtime state (scalars in this
 * view; emitter_rebuild_state builds it), the 0x80-byte child payload, the emitter slots and the
 * child slot list keep the views the decomp's units declare; the slot list's count is
 * read where its allocator family (slot_list_allocate, slot_list_insert) keeps it on the host,
 * after the 8-byte slots pointer, not at retail +0x04.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Flag 0x20 forces state 0xFF. State 0 waits (state 4) until the record's parameter
 * count reaches 0x37, then creates the script state and installs its handlers, sets
 * up the emitter's colour (effect_motion_start, effect_chunk_select), registers the texture list,
 * allocates and fills the runtime state (emitter_rebuild_state) and goes to state 2 (pending)
 * or 1 (active). State 1 runs the script (unless courses 500..599 block it), keeps
 * drawing live children, and starts on actor_poll_sync_record's request. State 2 applies a
 * pending start (position, children released, slots rebuilt by ring_emitter_entries_init), runs
 * the script, derives the offset position, counts the delay down (back to state 1 at
 * zero) and, for each emitter slot whose countdown expired, reuses or spawns a child
 * particle task (effect_child_spawn with child_particle_task_culled), gives it a randomised copy of the
 * child template, places it at the slot and rearms the countdown. States 3 and 0xFF
 * free the script state, the children and slot list (slot_list_free), the textures, the
 * slots and the runtime state, and finish the task.
 */

/* The child slot list as its allocator family declares it (slot_list_allocate, slot_list_insert). */

static inline s32 frame_is_blocked(void)
{
    s32 blocked = 0;
    if (party_route.route_id >= 500 &&
        party_route.route_id < 600) {
        blocked = 1;
    }
    return blocked ? 1 : 0;
}

static inline void release_allocation(void *allocation)
{
    if (allocation != 0) arena_free_list0(allocation);
}

void countdown_child_emitter_task(Task *task)
{
    ChildPayload *child_payload;
    Settings *settings;
    Slot *slot;
    Owner *owner;
    s32 ready;
    Slot *slots;

    owner = task->owner_24;
    settings = &COUNTDOWN_CHILD_EMITTER_TASK_PARAMETERS(owner)->settings_04;

    if ((task->flags_18 & 0x20) != 0) task->state_19 = 0xff;

    switch (task->state_19) {
    case 0:
    task->priority_1b = 0xfa;
    owner->marker_26c = 1;
    if (COUNTDOWN_CHILD_EMITTER_TASK_PARAMETERS(owner)->frame_00 < 0x37) {
        task->state_19 = 4;
        break;
    }
    actor_script_state_create(task);
    if (owner->record_task_1d8 != 0) {
        RecordTask *record_task = (RecordTask *)HOST(owner->record_task_1d8);
        record_task->ready_1a0 = 0;
        record_task->callback_260 = GUEST((void *)effect_callback0_empty);
        record_task->callback_31c = GUEST((void *)particle_emitter_callback13);
    }
    effect_attach_apply_if_fixed(owner);
    effect_motion_start(owner, 0, 1.0f);
    effect_chunk_select(owner, 1);
    owner->resource_100 = GUEST(object_texture_list(owner));
    if (owner->resource_100 != 0) texture_cache_register_list(RESOURCE(owner));
    {
        ParentPayload *payload;

        payload = arena_allocate_counted_list0(1, 0x108);
        emitter_rebuild_state(owner, payload);
        owner->parent_payload_260 = GUEST(payload);
    }
    if (settings->active_mode_44 != 0) {
        task->owner_24->pending_1fa = 1;
        task->state_19 = 2;
    } else {
        task->owner_24->active_1fb = 1;
        task->state_19 = 1;
    }

    case 1: {
        ParentPayload *payload;

        payload = (ParentPayload *)HOST(owner->parent_payload_260);
        if (owner->external_task_264 != 0) {
            if (COUNTDOWN_CHILD_EMITTER_TASK_EXTERNAL(owner)->count != 0) {
                task->state_19 = 2;
                ready = script_actor_step(owner);
                effect_emitter_pose_resolve(owner, (u8 *)payload + 0xc0);
                task->state_19 = 1;
                if ((payload->flags_00 & 2) != 0) {
                    owner->auxiliary_1fe = 0;
                    render_texture_select_list(RESOURCE(owner));
                    draw_context_push(payload->object_60);
                }
            } else if (!frame_is_blocked()) {
                ready = script_actor_step(owner);
            }
        } else if (!frame_is_blocked()) {
            ready = script_actor_step(owner);
        }
        if (!frame_is_blocked() && ready != 0 && settings->active_mode_44 != 0 &&
            actor_poll_sync_record(owner) == 1) {
            task->owner_24->pending_1fa = 1;
            task->state_19 = 2;
        }
        break;
    }
    case 2: {
        ParentPayload *payload;
        RecordTask *record_task;
        slots = (Slot *)HOST(owner->slots_25c);
        payload = (ParentPayload *)HOST(owner->parent_payload_260);
        record_task = (RecordTask *)HOST(owner->record_task_1d8);

        if (owner->pending_1fa != 0) {
            f32 absolute_mode = (f32)__fabs((f32)settings->position_mode_40);
            s32 position_mode = (s32)absolute_mode;
            if (position_mode == 1) {
                effect_attach_record_apply(owner, &settings->position_20);
            } else if (position_mode == 0) {
                record_task->id_178 = 0;
            }
            slot_list_release_children(COUNTDOWN_CHILD_EMITTER_TASK_EXTERNAL(owner), owner->selector_236);
            ring_emitter_entries_init(owner);
            owner->pending_1fa = 0;
            slots = (Slot *)HOST(owner->slots_25c);
        }
        script_actor_step(owner);
        effect_emitter_pose_resolve(owner, (u8 *)payload + 0xc0);
        owner->derived_position_5c.x = owner->source_position_50.x *
            payload->position_scale_24 - owner->source_position_50.x;
        owner->derived_position_5c.y = owner->source_position_50.y *
            payload->position_scale_24 - owner->source_position_50.y;
        owner->derived_position_5c.z = owner->source_position_50.z *
            payload->position_scale_24 - owner->source_position_50.z;

        if (owner->delay_1fc > 0) {
            owner->delay_1fc--;
        } else if (owner->delay_1fc == 0) {
            task->owner_24->active_1fb = 1;
            task->state_19 = 1;
            if ((payload->flags_00 & 2) != 0) {
                owner->auxiliary_1fe = 0;
                render_texture_select_list(RESOURCE(owner));
                draw_context_push(payload->object_60);
            }
            break;
        }

        {
            s32 index = 0;

            slot = slots;
            for (; index < owner->slot_count_22c; slot++, index++) {
                if (slot->countdown_10 == 0) {
                    Task *child = slot_list_find_finished(COUNTDOWN_CHILD_EMITTER_TASK_EXTERNAL(owner),
                                              owner->selector_236);
                    if (child != 0) {
                        child->state_19 = 6;
                    } else {
                        child = effect_child_spawn(task, child_particle_task_culled, owner->id_178,
                                           (Group *)HOST(owner->group_1c8));
                        child->owner_24->child_index_238 = slot_list_insert(
                            COUNTDOWN_CHILD_EMITTER_TASK_EXTERNAL(owner), child, owner->selector_236);
                    }
                    {
                        child_payload = arena_allocate_counted_list0(1, 0x80);
                        child->owner_24->parent_payload_260 =
                            GUEST(child_payload);
                        child_payload = (ChildPayload *)
                            HOST(child->owner_24->parent_payload_260);
                        *child_payload = payload->child_template_88;
                        child_payload->field_24 += payload->random_24_range_04 *
                            (3.0517578e-5f * (f32)(s32)game_rand());
                        child_payload->field_28 += payload->random_28_range_08 *
                            (3.0517578e-5f * (f32)(s32)game_rand());
                    }

                    {
                            f32 spread;

                            child_payload = (ChildPayload *)
                                HOST(child->owner_24->parent_payload_260);
                            spread = settings->spread_64;
                            if (settings->direction_mode_7c != 0) {
                                if (spread) {
                                    s32 random_angle = (s32)((s32)slots->random_14 *
                                        (3.0517578e-5f * (f32)(s32)game_rand()));
                                    point_on_horizontal_circle(&slot->position_00, &countdown_emitter_circle_centre,
                                               spread, random_angle);
                                    child_payload->direction_10 = (s32)(
                                        182.04445f * (-slots->random_14 -
                                                       90.0f));
                                }
                            } else {
                                child_payload->direction_10 = (s32)(0xFFFFC000u - (u32)slot->angle_0c);
                            }
                            child->owner_24->position_38 = slot->position_00;
                            if (spread) {
                                point_push_from_centre(&child->owner_24->position_38, &countdown_emitter_circle_centre, 1,
                                            owner->scale_258 *
                                                (3.0517578e-5f * (f32)(s32)game_rand()));
                            }
                    }

                    {
                        s32 range = (s32)(settings->countdown_max_b0 -
                                    settings->countdown_min_b4);
                        if (range < 0) range = 0;
                        slot->countdown_10 = settings->countdown_min_b4 +
                            (s32)((f32)range *
                                  (3.0517578e-5f * (f32)(s32)game_rand()));
                        if (slot->countdown_10 == 0) slot->countdown_10 = 1;
                    }
                } else {
                    slot->countdown_10 = (s32)((u32)slot->countdown_10 - 1);
                }
            }
        }
        if ((payload->flags_00 & 2) != 0) {
            owner->auxiliary_1fe = 0;
            render_texture_select_list(RESOURCE(owner));
            draw_context_push(payload->object_60);
        }
        break;
    }
    case 3:
    case 0xff: {
        Slot *owned_slots;
        ParentPayload *owned_payload;
    actor_script_state_free(owner);
    slot_list_free(COUNTDOWN_CHILD_EMITTER_TASK_EXTERNAL(owner), owner->selector_236);
    if (owner->cleanup_gate_1dc == 0 && owner->resource_100 != 0 &&
        ((ResourceInner *)HOST(RESOURCE(owner)->inner_00))->field_08 != 0) {
        texture_cache_release_list(RESOURCE(owner), 0);
    }
    owned_slots = (Slot *)HOST(owner->slots_25c);
    owned_payload = (ParentPayload *)HOST(owner->parent_payload_260);
    if (owned_slots != 0) release_allocation(owned_slots);
    if (owned_payload != 0) release_allocation(owned_payload);
    owner->external_task_264 = 0;
    owner->parent_payload_260 = 0;
    owner->slots_25c = 0;
    route_task_release(task);
        break;
    }
    case 4:
        if (COUNTDOWN_CHILD_EMITTER_TASK_PARAMETERS(owner)->frame_00 >= 0x37)
            task->state_19 = 0;
        break;
    case 5:
    default:
        break;
    }
    effect_particles_run(task->list_0c);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800B9ED8: fill a placed model's draw parameters from its settings --- */

/*
 * putmodel_ex_params_from_settings: fill a placed model's draw parameters from its settings.
 *
 * Game: for a sprite (flag 4) sets the blend mode, a mode byte, three colour bytes and the texture
 *   list; for a model turns three setting bytes into the owner's colour offsets (+0x20) and picks
 *   its draw id.
 * In: owner, parameters.
 * Out: none.
 * Side effects: writes both.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void putmodel_ex_params_from_settings(PutmodelExParamsFromSettingsOwner *owner, PutmodelExParamsFromSettingsParams *params) {
    PutmodelExParamsFromSettingsSettings *settings;

    settings = ((PutmodelExParamsFromSettingsSettings *)skies_host_address(((PutmodelExParamsFromSettingsManager *)skies_host_address(owner->manager_1c8))->settings_10));
    if (params->flags_00 & 4) {
        params->field_f9 = 0;
        effect_blend_mode_apply((PutmodelExParamsFromSettingsInput *)&params->pad_90,
                    settings->field_50, &params->field_f9);
        if (settings->field_a0 == 3) {
            params->field_7c = 1;
        } else {
            params->field_7c = 0;
        }
        params->field_85 = settings->field_54;
        params->field_86 = settings->field_58;
        params->field_87 = settings->field_5c;
        if (params->field_85 != 0 || params->field_86 != 0 ||
            params->field_87 != 0) {
            params->field_80 = 1;
        } else {
            params->field_80 = 0;
        }
        params->field_8c = owner->field_100;
        params->field_7a = settings->field_140;
    } else {
        owner->field_20 = ((f32 (*)(int))byte_offset_from_255_scaled)(settings->field_54);
        owner->field_24 = ((f32 (*)(int))byte_offset_from_255_scaled)(settings->field_58);
        owner->field_28 = ((f32 (*)(int))byte_offset_from_255_scaled)(settings->field_5c);
        if (-1.0f == owner->field_20 &&
            -1.0f == owner->field_24 &&
            -1.0f == owner->field_28) {
            owner->field_28 = 0.0f;
            owner->field_24 = 0.0f;
            owner->field_20 = 0.0f;
        }
        if (settings->field_64 != 0) {
            owner->field_176 = 0;
        } else {
            owner->field_176 = 3;
        }
    }
}

/* --- 0x800BA04C: advance a placed model's frame count and animation ends --- */

/*
 * putmodel_ex_advance_clock: advance a placed model's frame count and animation ends.
 *
 * Game: counts frames to the limit, then either restarts (flag 0x400) or flags the end (flag 1);
 *   tracks whether the model's animation has reached its first or last frame in +0x21D.
 * In: owner, context.
 * Out: none.
 * Side effects: writes both.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void putmodel_ex_advance_clock(PutmodelExAdvanceClockOwner *owner, PutmodelExAdvanceClockContext *context) {
    if (context->count_0c >= context->limit_fa && owner->state_1fc == 0) {
        if (context->flags_00 & 0x400) {
            context->count_0c = 0;
            context->value_14 = 0;
            context->value_10 = 0;
            owner->mode_21d = 0;
            context->flags_00 &= 0xffffff7f;
            context->flags_00 &= 0xffffdfff;
            owner->value_11c = owner->value_50;
            owner->value_120 = owner->value_54;
            owner->value_124 = owner->value_58;
        } else {
            context->flags_00 |= 1;
        }
    } else {
        context->count_0c++;
    }

    if ((context->flags_00 & 1) == 0 &&
        (context->flags_00 & 0x200) == 0 &&
        owner->resource_e8 != 0 && owner->mode_21d != 3) {
        if (owner->mode_21d == 1) {
            owner->value_18c = 0.0f;
        } else if (owner->mode_21d == 2) {
            owner->value_18c = (f32)((PutmodelExAdvanceClockResource *)skies_host_address(owner->resource_e8))->value_04 - 1.0f;
        }

        if (0.0f < owner->value_190) {
            if (owner->value_18c >=
                (f32)((PutmodelExAdvanceClockResource *)skies_host_address(owner->resource_e8))->value_04 - 1.001f) {
                owner->value_190 = 0.0f;
                owner->mode_21d = 3;
            } else if (owner->value_18c + owner->value_190 >
                       (f32)((PutmodelExAdvanceClockResource *)skies_host_address(owner->resource_e8))->value_04 - 1.0f) {
                owner->mode_21d = 2;
            }
        } else {
            if (owner->value_18c < __fabs(owner->value_190)) {
                if (0.0f != owner->value_18c) {
                    owner->mode_21d = 1;
                } else {
                    owner->value_190 = 0.0f;
                    owner->mode_21d = 3;
                }
            } else if (owner->value_18c + owner->value_190 < 0.0f) {
                owner->mode_21d = 1;
            }
        }
    }
}

/* --- 0x800BA220: draw a placed model's trail of afterimages --- */

/*
 * putmodel_ex_draw_afterimages: draw a placed model's trail of afterimages.
 *
 * Game: for each stored node within the limit draws the model at the node's pose and fade, ages
 *   the node and frees it when its time is up; the owner's own pose is restored afterwards. Fog
 *   is set from the context when it has one.
 * In: owner, context.
 * Out: none.
 * Side effects: draws; frees nodes. The port names each node to the intro logo while it
 *   is drawn (skies_intro_logo_afterimage), so --fps pairs each afterimage only with itself.
 * Confirmed: read from the code and the decompiled source; traced in the boot
 *   intro's logo (2026-12-07): the nodes draw newest first, and each keeps its pose and frame
 *   while the camera moves away from it, the oldest freed every 2 frames (the last A's at
 *   1058, 1060, 1062 and 1064).
 */
void putmodel_ex_draw_afterimages(PutmodelExDrawAfterimagesOwner *owner, PutmodelExDrawAfterimagesContext *context) {
    PutmodelExDrawAfterimagesNode *current;
    PutmodelExDrawAfterimagesNode *previous;
    PutmodelExDrawAfterimagesNode *next;
    PutmodelExDrawAfterimagesSaved saved;
    PutmodelExDrawAfterimagesSaved *saved_ptr = &saved;
    f32 saved_value = owner->value_1c;

    saved_ptr->value_38 = owner->value_38.x;
    saved_ptr->value_3c = owner->value_38.y;
    saved_ptr->value_40 = owner->value_38.z;
    saved_ptr->value_44 = owner->value_44.x;
    saved_ptr->value_48 = owner->value_44.y;
    saved_ptr->value_4c = owner->value_44.z;
    saved_ptr->value_50 = owner->value_50.x;
    saved_ptr->value_54 = owner->value_50.y;
    saved_ptr->value_58 = owner->value_50.z;
    current = ((PutmodelExDrawAfterimagesNode *)skies_host_address(owner->nodes_260));
    previous = 0;
    owner->value_2c = 0;
    if (context->gate_11c != 0.0f) {
        fog_set_linear(context->color_118, context->gate_11c);
    }
    while (current != 0) {
        current->duration_2e--;
        if (current->duration_2e <= context->limit_110) {
            owner->value_38 = current->value_00;
            owner->value_44 = current->value_0c;
            owner->value_50 = current->value_18;
            owner->value_18c = current->value_30;
            owner->value_1c = current->value_24;
            /* skies: names the afterimage being drawn, so --fps can tell the intro logo's copies apart
             * (src/features/logo/intro_logo.cpp). */
            skies_intro_logo_afterimage(current, &current->value_00.x, current->value_30);
            ((void (*)(PutmodelExDrawAfterimagesOwner *, int, u32))effect_object_draw_offset)(owner, current->value_2c,
                        ((PutmodelExAdvanceClockResource *)skies_host_address(owner->resource_100))->value_04);
            skies_intro_logo_afterimage(0, 0, 0.0f);
            next = current->next_34;
            if (current->duration_2e <= 0) {
                if (current != 0) {
                    arena_free_list0(current);
                    current = 0;
                }
                if (previous != 0) {
                    previous->next_34 = 0;
                } else {
                    owner->nodes_260 = 0;
                }
            } else {
                current->value_24 -= current->value_28;
                previous = current;
                current = next;
            }
        } else {
            previous = current;
            current = current->next_34;
        }
    }
    if (context->gate_11c != 0.0f) {
        fog_turn_off();
    }
    owner->value_1c = saved_value;
    owner->value_38.x = saved_ptr->value_38;
    owner->value_38.y = saved_ptr->value_3c;
    owner->value_38.z = saved_ptr->value_40;
    owner->value_44.x = saved_ptr->value_44;
    owner->value_44.y = saved_ptr->value_48;
    owner->value_44.z = saved_ptr->value_4c;
    owner->value_50.x = saved_ptr->value_50;
    owner->value_50.y = saved_ptr->value_54;
    owner->value_50.z = saved_ptr->value_58;
}

/* --- 0x800BA444: draw a placed sprite's trail of afterimages --- */

/*
 * putmodel_ex_draw_sprite_afterimages: draw a placed sprite's trail of afterimages.
 *
 * Game: as putmodel_ex_draw_afterimages for the sprite form: each node gives the quad's size and
 *   alpha.
 * In: owner, context.
 * Out: none.
 * Side effects: draws; frees nodes.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void putmodel_ex_draw_sprite_afterimages(PutmodelExDrawSpriteAfterimagesOwner *owner, PutmodelExDrawSpriteAfterimagesContext *context) {
    PutmodelExDrawSpriteAfterimagesOutput *output;
    PutmodelExDrawSpriteAfterimagesNode *current;
    PutmodelExDrawSpriteAfterimagesNode *previous;
    PutmodelExDrawSpriteAfterimagesNode *next;

    previous = 0;
    output = (PutmodelExDrawSpriteAfterimagesOutput *)context->output_070;
    current = ((PutmodelExDrawSpriteAfterimagesNode *)skies_host_address(owner->nodes_260));
    if (context->gate_11c != 0.0f) {
        fog_set_linear(context->color_118, context->gate_11c);
    }
    while (current != 0) {
        current->value_2e--;
        if (current->value_2e <= context->limit_110) {
            output->value_00 = current->value_18;
            output->value_04 = current->value_1c;
            output->value_14 = negative_float_to_alpha(current->value_24);
            effect_quad_draw_offset(output, current, &current->pad_00[0x0c]);
            next = current->next_34;

            if (current->value_2e <= 0) {
                if (current != 0) {
                    arena_free_list0(current);
                    current = 0;
                }
                if (previous != 0) {
                    previous->next_34 = 0;
                } else {
                    owner->nodes_260 = 0;
                }
            } else {
                current->value_24 -= current->value_28;
                previous = current;
                current = next;
            }
        } else {
            previous = current;
            current = current->next_34;
        }
    }
    if (context->gate_11c != 0.0f) {
        fog_turn_off();
    }
}

/* --- 0x800BA564: draw the "eff_putmodelEx" model and push a trail node --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its
 * texture list (+0x100) and trail list (+0x260) slots hold guest addresses (guest.h),
 * read through HOST() and stored with GUEST(); the decomp's 8-byte pointer moved
 * +0x18C, +0x20C and +0x260, which are back at their retail offsets. The 0x124-byte
 * pose context keeps its retail layout (see putmodel_ex_fill_pose), so its frame table (+0x08)
 * is a guest address, read through HOST(), and the members after it are back at their
 * retail offsets. The trail nodes keep the decomp's view (putmodel_ex_draw_sprite_afterimages, putmodel_ex_draw_sprite,
 * putmodel_ex_draw_afterimages), whose host pointer `next_34` sits at host +0x38: a node is allocated
 * at that view's host size (0x40) instead of retail's 0x38, as putmodel_ex_draw_sprite already
 * does with sizeof.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Applies the context's billboard mode (camera_angles_copy_masked), builds the model matrix from
 * the context offset (mode 0), the actor's rotation and translation, advances the
 * frame index (pair_table_first_word), and with trail flag 0x100 draws the trail
 * (putmodel_ex_draw_afterimages) and every interval pushes a node with the actor's placement, scaled
 * fade and frame; it then draws the model (effect_object_draw_offset) with the frame and the
 * texture list's handle.
 */

void putmodel_ex_draw_model(PutmodelExDrawModelOwner *owner, PutmodelExDrawModelContext *context)
{
    PutmodelExDrawModelNode *node;
    f32 saved;
    f32 scaled;
    u32 resource;

    switch (context->mode_F8) {
    case 1:
    case 2:
        camera_angles_copy_masked(&owner->position_38, &owner->rotation_44, 3);
        break;
    case 3:
        camera_angles_copy_masked(&owner->position_38, &owner->rotation_44, 1);
        break;
    case 4:
        camera_angles_copy_masked(&owner->position_38, &owner->rotation_44, 2);
        break;
    case 5:
        camera_angles_copy_masked(&owner->position_38, &owner->rotation_44, 4);
        break;
    }
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    if (context->mode_F8 == 0) {
        render_matrix_current_rotate_euler(&context->offset_34, 0);
        render_matrix_current_rotate_euler(&owner->rotation_44, 1);
        matrix_rotation_angles_yxz(0, &owner->rotation_44);
    }
    render_matrix_current_rotate_euler((Vec3f *)owner->matrix_20C, 0);
    render_matrix_current_rotate_euler(&owner->rotation_44, 1);
    matrix_rotation_angles_zyx(0, owner->matrix_68);
    render_matrix_pop();
    context->frame_14 = ((s32 (*)(void *, s32, s32))pair_table_first_word)(HOST(context->frames_08), context->frame_14, context->field_04);
    if (context->flags_00 & 0x100) {
        saved = owner->field_18C;
        putmodel_ex_draw_afterimages(owner, context);
        owner->field_18C = saved;
        if ((context->flags_00 & 0x1000) || (context->flags_00 & 0x2000)) {
            if (context->wait_114 == 0) {
                node = arena_allocate_counted_list0(1, sizeof(PutmodelExDrawModelNode));
                if (node == 0) {
                    debug_print_compiled_out(putmodel_ex_draw_model_message);
                }
                node->position_00 = owner->position_38;
                node->rotation_0C = owner->rotation_44;
                node->scale_18 = owner->scale_50;
                scaled = context->scale_120 * (1.0f + owner->field_1C);
                node->value_24 = scaled - 1.0f;
                node->step_28 = scaled / (f32)context->limit_110;
                node->frame_2C = context->frame_14;
                node->end_2E = context->limit_110 + context->extra_112;
                node->value_30 = owner->field_18C;
                node->next_34 = (PutmodelExDrawModelNode *)HOST(owner->nodes_260);
                owner->nodes_260 = GUEST(node);
                context->wait_114 = context->interval_116;
            } else {
                context->wait_114--;
            }
        }
    }
    if (owner->resource_100 != 0) {
        resource = ((PutmodelExDrawModelResource *)HOST(owner->resource_100))->field_04;
    } else {
        resource = 0;
    }
    if (context->field_10 >= 0) {
        effect_object_draw_offset(owner, context->frame_14, resource);
    } else {
        effect_object_draw_offset(owner, 0, resource);
    }
}

/* --- 0x800BA820: draw the "eff_putmodelEx" sprite and push a trail node --- */

#define RECORD_0E8(owner) ((RoutePath *)HOST((owner)->record_0E8))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its
 * animation (+0xE8) and trail list (+0x260) slots hold guest addresses (guest.h), read
 * through HOST() and stored with GUEST(); the decomp's 8-byte pointer moved every
 * member after +0xE8, which are back at their retail offsets. The 0x124-byte pose
 * context keeps its retail layout (see putmodel_ex_fill_pose): its frame table (+0x08), which
 * the decomp passed to pair_table_first_word as a u32, is a guest address, read through HOST().
 * The trail nodes keep the decomp's view (host pointer `next_34` at host +0x38,
 * allocated at the view's size).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Scrolls the sprite's texture offsets (wrapping at +-0xFF), applies the context's
 * billboard mode, builds the matrix, fills the sprite input (scale, frame index from
 * pair_table_first_word, alpha from the fade), draws it (effect_quad_draw_offset) with the context's render
 * state, and with trail flag 0x100 draws the trail (putmodel_ex_draw_sprite_afterimages) and every interval
 * pushes a node; it then steps the animation frame, flagging the end (+0x198).
 */

void putmodel_ex_draw_sprite(PutmodelExDrawSpriteOwner *owner, PutmodelExDrawSpriteContext *context)
{
    PutmodelExDrawSpriteOutput *output;
    void *record;
    PutmodelExDrawSpriteNode *node;
    f32 amount;

    output = &context->output_070;
    record = context->record_090;
    owner->offset_208 += owner->delta_204;
    owner->offset_20A += owner->delta_206;
    if (owner->offset_208 < -0xFF) {
        owner->offset_208 += 0x1FF;
    }
    if (owner->offset_208 > 0xFF) {
        owner->offset_208 -= 0x1FF;
    }
    if (owner->offset_20A < -0xFF) {
        owner->offset_20A += 0x1FF;
    }
    if (owner->offset_20A > 0xFF) {
        owner->offset_20A -= 0x1FF;
    }
    output->offset_18 = owner->offset_208;
    output->offset_1A = owner->offset_20A;

    switch (context->kind_0F8) {
    case 1:
    case 2:
        camera_angles_copy_masked(&owner->position_038, &owner->rotation_044, 3);
        break;
    case 3:
        camera_angles_copy_masked(&owner->position_038, &owner->rotation_044, 1);
        break;
    case 4:
        camera_angles_copy_masked(&owner->position_038, &owner->rotation_044, 2);
        break;
    case 5:
        camera_angles_copy_masked(&owner->position_038, &owner->rotation_044, 4);
        break;
    }

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    if (context->kind_0F8 == 0) {
        render_matrix_current_rotate_euler(&context->vector_034, 0);
        render_matrix_current_rotate_euler(&owner->rotation_044, 1);
        matrix_rotation_angles_yxz(0, &owner->rotation_044);
    }
    render_matrix_current_rotate_euler(&owner->vector_20C, 0);
    render_matrix_current_rotate_euler(&owner->rotation_044, 1);
    matrix_rotation_angles_zyx(0, owner->matrix_068);
    render_matrix_pop();

    output->x_00 = owner->scale_050.x;
    output->y_04 = owner->scale_050.y;
    if (owner->factor_05C != 0.0f) {
        output->x_00 *= owner->factor_05C;
    }
    if (owner->factor_060 != 0.0f) {
        output->y_04 *= owner->factor_060;
    }
    if (context->value_010 >= 0) {
        output->value_08 = ((s16 (*)(void *, u32, s32))pair_table_first_word)(HOST(context->value_008), context->value_014, context->value_004);
    } else {
        output->value_08 = 0;
    }
    output->value_14 = (s8)((1.0f + owner->value_01C) * (f32)context->alpha_0F9);
    draw_context_push(record);
    render_set_clamped_wrap(0);
    effect_quad_draw_offset(output, &owner->position_038, &owner->rotation_044);

    if (context->flags_000 & 0x100) {
        putmodel_ex_draw_sprite_afterimages(owner, context);
        if ((context->flags_000 & 0x1000) || (context->flags_000 & 0x2000)) {
            if (context->counter_114 == 0) {
                node = arena_allocate_counted_list0(1, sizeof(PutmodelExDrawSpriteNode));
                if (node == 0) {
                    debug_print_compiled_out("eff_putmodelEx: Can't allocate memory.");
                }
                node->position_00 = owner->position_038;
                node->rotation_0C = owner->rotation_044;
                node->scale_18 = owner->scale_050;
                amount = context->factor_120 * (1.0f + owner->value_01C);
                node->value_24 = amount - 1.0f;
                node->value_28 = amount / (f32)context->limit_110;
                node->value_2C = context->value_014;
                node->value_2E = context->limit_110 + context->extra_112;
                node->timer_30 = owner->timer_18C;
                node->next_34 = (PutmodelExDrawSpriteNode *)HOST(owner->nodes_260);
                owner->nodes_260 = GUEST(node);
                context->counter_114 = context->interval_116;
            } else {
                context->counter_114--;
            }
        }
    }

    if (owner->record_0E8 != 0) {
        owner->timer_18C += owner->step_190;
        if (0.0f > owner->step_190) {
            if (0.0f > owner->timer_18C) {
                owner->flag_198 = 1;
                owner->timer_18C = (f32)RECORD_0E8(owner)->count - 1.0f;
            }
        } else {
            if (owner->timer_18C > (f32)RECORD_0E8(owner)->count - 1.0f) {
                owner->flag_198 = 1;
                owner->timer_18C = 0.0f;
            }
        }
    }
    ((void (*)(void *))draw_context_pop)(0);
}

/* --- 0x800BAC88: per-frame motion of the "eff_putmodelEx" pose context --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its
 * model (+0xE4), animation (+0xE8) and texture list (+0x100) slots hold guest
 * addresses (guest.h), read through HOST(); the decomp's 8-byte pointers moved every
 * member after +0xE4, which are back at their retail offsets. The 0x124-byte pose
 * context keeps its retail layout (see putmodel_ex_fill_pose), so its frame table (+0x08) is a
 * guest address, read through HOST(), and the members after it are back at their
 * retail offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Refreshes the context's input and rotation from the actor on the first or looping
 * pass, pulls the work position back by the context distance, takes the base and
 * extra offsets from the animation (motion_sample_first_node) for an idle context, applies the
 * per-frame deltas, speed additions (clamped at 0), fade ramp and texture frame
 * stepping (pair_table_second_word delays), the spin, the model's sounds (texcoord_clear_tree_flags,
 * texcoord_translate_tree_forward) and the trail window flag, then transforms the base offset into the
 * work position and the angles into the actor.
 */

void putmodel_ex_step_pose(BAC_Owner *owner, BAC_Frame *frame)
{
    BAC_Constants *constants = &effect_children_vector_constants;
    Vec3f base = constants->base_cc;
    Vec3f extra = constants->extra_d8;
    Vec3f local_a;
    Vec3f local_b;
    Vec3f local_c;
    Vec3f resource_extra;
    Vec3f transformed;
    f32 zero;
    s32 sound_mode;

    if ((frame->flags & 1) == 0 || (frame->flags & 2) != 0) {
        effect_object_resolve_placement(owner);
        frame->input = owner->field_24c;
        frame->output = owner->field_20c;
    }

    frame->work = frame->input;
    local_a.x = camera_view[0];
    local_a.y = camera_view[1];
    local_a.z = camera_view[2];
    zero = 0.0f;
    if (frame->distance != zero) {
        point_push_from_origin(&frame->work, &local_a, -frame->distance);
    }

    if ((frame->flags & 4) != 0 && owner->resource_e8 != 0) {
        local_b = constants->resource_base_f0;
        local_c = constants->resource_angles_fc;
        resource_extra = constants->resource_extra_108;
        motion_sample_first_node(HOST(owner->resource_e8), &local_b, &local_c, &resource_extra,
                    owner->resource_motion_18c);
        base = local_b;
        extra = resource_extra;
    }

    if ((frame->flags & 8) != 0 && frame->index >= frame->range_c4) {
        if (frame->index < frame->range_c6 || frame->range_c6 == 0) {
            s32 step = frame->index - frame->range_c4 + 1;

            base.x += frame->delta_x * (f32)step;
            base.y += frame->delta_y * (f32)step;
            base.z += frame->delta_z * (f32)step;
        } else if (frame->index >= frame->range_c6 && frame->range_c6 != 0) {
            s32 step = frame->range_c6 - frame->range_c4 + 1;

            base.x += frame->delta_x * (f32)step;
            base.y += frame->delta_y * (f32)step;
            base.z += frame->delta_z * (f32)step;
        }
    }

    if ((frame->flags & 0x20) != 0 && frame->index >= frame->range_e4 &&
        frame->index < frame->range_e4 + frame->range_e6) {
        owner->speed_11c.x += frame->add_d8.x;
        owner->speed_11c.y += frame->add_d8.y;
        owner->speed_11c.z += frame->add_d8.z;
    }
    if ((frame->flags & 0x40) != 0 && frame->index >= frame->range_f4 &&
        frame->index < frame->range_f4 + frame->range_f6) {
        owner->speed_11c.x += frame->add_e8.x;
        owner->speed_11c.y += frame->add_e8.y;
        owner->speed_11c.z += frame->add_e8.z;
    }
    if ((frame->flags & 0x20) != 0 || (frame->flags & 0x40) != 0) {
        if (owner->speed_11c.x < 0.0f) owner->speed_11c.x = 0.0f;
        if (owner->speed_11c.y < 0.0f) owner->speed_11c.y = 0.0f;
        if (owner->speed_11c.z < 0.0f) owner->speed_11c.z = 0.0f;
    }

    if ((frame->flags & 0x80) == 0) {
        if (frame->index >= frame->range_fc) {
            if (frame->index < frame->range_fc + frame->range_100) {
                owner->motion_1c = -1.0f + frame->step_104 *
                    (f32)(frame->index - frame->range_fc + 1);
            } else {
                owner->motion_1c = 0.0f;
                frame->flags |= 0x80;
            }
        } else {
            owner->motion_1c = -1.0f;
        }
    } else if (frame->range_fe > 1 && frame->index > frame->range_fe) {
        owner->motion_1c = frame->step_108 * (f32)(frame->index - frame->range_fe);
    }
    if (owner->motion_1c < -1.0f) owner->motion_1c = -1.0f;

    if (owner->model_100 != 0 && frame->current >= 0) {
        if (frame->current == 0 && frame->position < frame->count) {
            frame->position++;
            if (frame->position == frame->count && (frame->flags & 2) != 0)
                frame->position = 0;
            if (frame->position < frame->count)
                frame->current = pair_table_second_word(HOST(frame->table), frame->position,
                                              frame->count) - 1;
        } else if (frame->position != frame->count) {
            frame->current--;
        }
        if (frame->position == frame->count && frame->position > 0)
            frame->position = frame->count - 1;
    }

    if ((frame->flags & 0x10) != 0 && frame->index >= frame->range_d4 &&
        (frame->index < frame->range_d6 || frame->range_d6 == 0)) {
        frame->value_6c += frame->value_d0;
        if (frame->angle_gate_f8 == 0) {
            frame->value_64 += frame->value_c8;
            frame->value_68 += frame->value_cc;
        }
    }

    sound_mode = -1;
    if ((frame->flags & 4) == 0) {
        if (owner->sound_a_204 != 0 && owner->sound_b_206 != 0)
            sound_mode = 2;
        else if (owner->sound_a_204 != 0)
            sound_mode = 0;
        else if (owner->sound_b_206 != 0)
            sound_mode = 1;
        if (sound_mode != -1) {
            texcoord_clear_tree_flags(HOST(owner->resource_owner_e4));
            texcoord_translate_tree_forward(HOST(owner->resource_owner_e4), owner->sound_a_204,
                        owner->sound_b_206, sound_mode);
        }
    }

    if ((frame->flags & 0x100) != 0 && (frame->flags & 0x1000) == 0 &&
        frame->index >= frame->range_10c) {
        if (frame->index >= frame->range_10e)
            frame->flags &= ~0x2000;
        else
            frame->flags |= 0x2000;
    }

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_current_rotate_euler(&frame->output, 0);
    ((void (*)(s32, Vec3f *, Vec3f *))render_matrix_transform_point)(0, &base, &transformed);
    frame->work.x += transformed.x;
    frame->work.y += transformed.y;
    frame->work.z += transformed.z;
    owner->fallback_128 = base;
    render_matrix_pop();
    render_matrix_current_rotate_euler(&frame->value_64, 0);
    matrix_rotation_angles_yxz(0, &frame->angles);
    owner->result_5c = extra;
    render_matrix_pop();
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800BB3DC: restart the "eff_putmodelEx" pose context on a pending change --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so
 * its model (+0xE4), field record (+0x1C8) and per-kind handle (+0x25C) slots hold
 * guest addresses (guest.h), read through HOST() and stored with GUEST(); so does the
 * record's parameter list (+0x10, model_data.h). The decomp's 8-byte pointers moved
 * every actor member after +0xE4; they are back at their retail offsets. The 0x124-byte
 * pose context keeps its retail layout (see putmodel_ex_fill_pose), so its frame table (+0x08)
 * is a guest address, read through HOST(). The task header is the host SkiesTask
 * (task.h), which the decomp's view (object in slot 0, host +0x28) already matches.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Picks the draw state from context flag 0x800, clears the context's done/loop/trail
 * flags and counters, restarts the frame table (pair_table_second_word delay of entry 0), resets
 * the owner's play state and placement (effect_object_resolve_placement), snapshots its position, target
 * and rotation into the context, takes the motion speed from parameter +0x74, picks
 * the depth from the context kind and, for a non-idle context with a model and no
 * handle yet, builds the model's handle (model_uv_table_build).
 */

void putmodel_ex_restart_pose(PutmodelExRestartPoseOwner *owner, PutmodelExRestartPoseRecord *record)
{
    PutmodelExRestartPoseFrame *frame;
    PutmodelExRestartPoseObject *object;

    object = owner->object_24;
    frame = (PutmodelExRestartPoseFrame *)HOST(((PutmodelExRestartPoseLink *)HOST(object->link_1C8))->frame_10);
    if (record->flags_00 & 0x800) {
        object->state_176 = 0;
    } else {
        object->state_176 = 3;
    }
    record->flags_00 &= ~0x80;
    record->flags_00 &= ~1;
    record->flags_00 &= ~0x2000;
    record->cursor_14 = 0;
    record->field_0C = 0;
    if (record->count_04 > 1) {
        record->index_10 = ((s32 (*)(void **, s32, s32))pair_table_second_word)((void **)HOST(record->entries_08), record->cursor_14, record->count_04) + 1;
    } else {
        record->index_10 = -1;
    }
    object->flag_21D = 0;
    effect_object_resolve_placement(object);
    object->start_11C = object->position_50;
    record->position_28 = object->target_24C;
    record->rotation_34 = object->rotation_20C;
    record->field_6C = 0;
    record->field_68 = 0;
    record->field_64 = 0;
    object->field_20A = 0;
    object->field_208 = 0;
    record->field_B4 = object->field_2C;
    object->scale_190 = frame->scale_74;
    object->float_18C = 0.0f;
    object->field_198 = 0;
    if (record->kind_FE == 1) {
        object->depth_1FC = -1;
    } else {
        object->depth_1FC = 0;
    }
    if (!(record->flags_00 & 4) && object->resource_E4 != 0 && object->handle_25C == 0) {
        object->handle_25C = GUEST(model_uv_table_build(model_chunk_skip_known_header(HOST(object->resource_E4))));
    }
}

/* --- 0x800BB574: fill the "eff_putmodelEx" pose context from the input record --- */

#define PUTMODEL_EX_FILL_POSE_CONFIG(owner) ((PutmodelExFillPoseConfig *)HOST(((PutmodelExFillPoseResource *)HOST((owner)->resource_1C8))->config_10))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout,
 * so its field record slot (+0x1C8) holds a guest address (guest.h), read through
 * HOST(), and so does the record's parameter list (+0x10, model_data.h); the decomp's
 * 8-byte pointer moved the sound halfwords (+0x204/+0x206) and its view of the model
 * (+0xE4) and animation (+0xE8) slots, which this unit only tests against 0, are u32
 * words. The 0x124-byte pose context (putmodel_ex_setup, actor +0x268) keeps its retail
 * layout, since its units disagree on +0x08 (u32 in putmodel_ex_draw_sprite, `void *` in
 * putmodel_ex_draw_model/putmodel_ex_restart_pose): its frame table (+0x08) is a guest address. effect_parameter_address
 * returns the table's host address (the parameter list's word 0x3B onwards), which the
 * decomp stored through an s32; it is stored with GUEST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Clears the context flags, places the owner (effect_object_param_flags), marks an idle context
 * (flag 4) for input mode 0 or mode 1 without a model, initialises the render state
 * (draw_context_init_default, putmodel_ex_params_from_settings), copies the frame table (effect_param_pairs_count/effect_parameter_address entry
 * 0x3B), the fade ranges and steps, motion deltas, spins and additions (flags 8, 0x10,
 * 0x20, 0x40) and the sound ids, and with flag 0x100 the trail settings and colour.
 */

void putmodel_ex_fill_pose(PutmodelExFillPoseOwner *owner, PutmodelExFillPoseFrame *frame)
{
    PutmodelExFillPoseConfig *config = PUTMODEL_EX_FILL_POSE_CONFIG(owner);
    PutmodelExFillPoseRanges *ranges;
    s32 idle;

    frame->flags = 0;
    effect_object_param_flags(owner);
    idle = 0;
    owner->speed_11C = owner->position_50;
    if (PUTMODEL_EX_FILL_POSE_CONFIG(owner)->mode_04C == 0 ||
        (PUTMODEL_EX_FILL_POSE_CONFIG(owner)->mode_04C == 1 && owner->field_0E4 == 0)) {
        idle = 1;
    }
    if (idle) {
        frame->flags |= 4;
    }
    draw_context_init_default(frame->render_90);
    putmodel_ex_params_from_settings(owner, frame);
    if (config->flag_060 != 0) {
        frame->flags |= 0x100;
    }
    if (config->flag_064 != 0) {
        frame->flags |= 0x800;
    }
    if (config->flag_068 != 0) {
        frame->count_F8 = 1;
    } else if (config->count_020 != 0) {
        frame->count_F8 = config->count_020 + 1;
    } else {
        frame->count_F8 = 0;
    }
    if (config->flag_06C != 0) {
        frame->flags |= 2;
    }
    frame->value_04 = effect_param_pairs_count(owner, 0x3B);
    frame->value_08 = GUEST(effect_parameter_address(owner, 0x3B));
    if (owner->field_0E8 != 0) {
        if (config->flag_070 != 0) {
            frame->flags |= 0x200;
        }
        owner->resource_motion_190 = config->motion_074;
        ranges = &config->ranges_078;
    } else {
        ranges = &config->ranges_078;
    }
    frame->rows_FC = ranges->count_00;
    frame->range_100 = ranges->rows_04 + 1;
    frame->range_102 = ranges->columns_08;
    frame->range_FE = ranges->extra_0C;
    frame->range_FA = frame->range_FE + frame->range_102;
    frame->range_102++;
    frame->range_FE++;
    frame->step_104 = 1.0f / (f32)frame->range_100;
    frame->step_108 = -1.0f / (f32)frame->range_102;
    if (ranges->flag_10 != 0) {
        frame->flags |= 0x400;
    }
    frame->range_C4 = ranges->range_14;
    frame->range_C6 = ranges->range_18;
    frame->range_E4 = ranges->range_1C;
    frame->range_E6 = ranges->range_20 + 1;
    frame->range_F4 = ranges->range_24;
    frame->range_F6 = ranges->range_28 + 1;
    frame->range_D4 = ranges->range_2C;
    frame->range_D6 = ranges->range_30;
    frame->gate_18 = __fabs(ranges->gate_34);
    if (frame->gate_18 < 0.001f) {
        frame->gate_18 = 0.0f;
    }
    frame->delta_B8.x = ranges->delta_38.x;
    frame->delta_B8.y = ranges->delta_38.y;
    frame->delta_B8.z = ranges->delta_38.z;
    if (__fabs(frame->delta_B8.x) >= 0.0010000000474974513 || __fabs(frame->delta_B8.y) >= 0.0010000000474974513 ||
        __fabs(frame->delta_B8.z) >= 0.0010000000474974513) {
        frame->flags |= 8;
    }
    frame->value_C8 = ranges->value_44;
    frame->value_CC = ranges->value_48;
    frame->value_D0 = ranges->value_4C;
    if (frame->value_D0 != 0 || frame->value_CC != 0 || frame->value_C8 != 0) {
        frame->flags |= 0x10;
    }
    frame->add_D8.x = ranges->add_50.x;
    frame->add_D8.y = ranges->add_50.y;
    frame->add_D8.z = ranges->add_50.z;
    if (__fabs(frame->add_D8.x) >= 0.0010000000474974513 || __fabs(frame->add_D8.y) >= 0.0010000000474974513 ||
        __fabs(frame->add_D8.z) >= 0.0010000000474974513) {
        frame->flags |= 0x20;
    }
    frame->add_E8.x = ranges->add_5C.x;
    frame->add_E8.y = ranges->add_5C.y;
    frame->add_E8.z = ranges->add_5C.z;
    if (__fabs(frame->add_E8.x) >= 0.0010000000474974513 || __fabs(frame->add_E8.y) >= 0.0010000000474974513 ||
        __fabs(frame->add_E8.z) >= 0.0010000000474974513) {
        frame->flags |= 0x40;
    }
    owner->sound_a_204 = ranges->sound_a_68;
    owner->sound_b_206 = ranges->sound_b_6C;
    if (frame->flags & 0x100) {
        frame->extra_10C = config->extra_2F0;
        frame->extra_10E = config->extra_2F4;
        frame->extra_110 = config->extra_2F8;
        frame->extra_112 = config->extra_2FC;
        frame->extra_116 = config->extra_300;
        frame->extra_114 = 0;
        frame->scale_120 = 0.01f * config->extra_304;
        frame->extra_11C = config->extra_308;
        frame->alpha_118 = 0xFF;
        frame->red_119 = config->color_30C;
        frame->green_11A = config->color_310;
        frame->blue_11B = config->color_314;
        if (frame->extra_110 == 0) {
            frame->extra_110 = 1;
        }
        if (frame->scale_120 == 0.0f) {
            frame->scale_120 = 100.0f;
        }
        if (frame->extra_10C + frame->extra_10E == 0) {
            frame->flags |= 0x1000;
        }
    }
}

/* --- 0x800BBA70: one active frame of a placed model --- */

/*
 * putmodel_ex_run_frame: one active frame of a placed model.
 *
 * Game: re-attaches when restarted, steps the script and the pose, draws the model or sprite at
 *   the context's pose unless its link is blocked, advances the clock and moves the task to state
 *   1 when the end is flagged.
 * In: task, owner.
 * Out: none.
 * Side effects: draws; writes the task state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void putmodel_ex_run_frame(PutmodelExRunFrameTask *task, PutmodelExRunFrameOwner *owner) {
    PutmodelExRunFrameTarget *target = ((PutmodelExRunFrameTarget *)skies_host_address(owner->target_1D8));
    PutmodelExRunFrameContext *context = ((PutmodelExRunFrameContext *)skies_host_address(owner->context_268));
    Vec3f saved_rotation;
    Vec3f saved_scale;
    Vec3f saved_position;
    s32 blocked;

    if (owner->pending_1FA != 0) {
        effect_attach_update(owner, target);
    }
    script_actor_step(owner);
    if (owner->pending_1FA != 0) {
        putmodel_ex_restart_pose(task, context);
        owner->pending_1FA = 0;
    }
    putmodel_ex_step_pose(owner, context);

    if (owner->target_1D8 != 0) {
        blocked = ((PutmodelExRunFrameTarget *)skies_host_address(owner->target_1D8))->blocked_1A0;
    } else {
        blocked = 1;
    }
    if (blocked == 0) {
        saved_position = owner->position_38;
        saved_rotation = owner->rotation_44;
        saved_scale = owner->scale_50;
        owner->position_38 = context->position_40;
        owner->rotation_44 = context->rotation_4C;
        owner->scale_50 = owner->base_scale_11C;
        if ((context->flags_00 & 4) != 0) {
            putmodel_ex_draw_sprite(owner, context);
        } else {
            putmodel_ex_draw_model(owner, context);
        }
        owner->position_38 = saved_position;
        owner->rotation_44 = saved_rotation;
        owner->scale_50 = saved_scale;
    }

    putmodel_ex_advance_clock(owner, context);
    if ((context->flags_00 & 1) != 0) {
        task->state_19 = 1;
    }
}

/* --- 0x800BBC3C: a placed model's idle frame --- */

/*
 * putmodel_ex_wait_trigger: a placed model's idle frame.
 *
 * Game: frees what the last run left (texture table, afterimage nodes), and outside the 500s
 *   stages starts the next run when the script has finished and the sync record asks.
 * In: task, owner.
 * Out: none.
 * Side effects: frees; writes the task state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void putmodel_ex_wait_trigger(PutmodelExWaitTriggerObject *object, PutmodelExWaitTriggerChild *child) {
    PutmodelExWaitTriggerNode *node;
    s32 busy;

    if (child->active_1FB != 0) {
        if (child->resource_25C != 0) {
            texcoord_table_free(((void *)skies_host_address(child->resource_25C)));
            child->resource_25C = 0;
        }
        node = ((PutmodelExWaitTriggerNode *)skies_host_address(child->list_260));
        if (node != 0) {
            while (node != 0) {
                PutmodelExWaitTriggerNode *next;

                next = node->next_34;
                if (node != 0) {
                    arena_free_list0(node);
                }
                node = next;
            }
            child->list_260 = 0;
        }
        child->active_1FB = 0;
    }

    busy = 0;
    if ((*(EffectChildrenGlobal *)&party_route).route_id >= 500 && (*(EffectChildrenGlobal *)&party_route).route_id < 600) {
        busy = 1;
    }
    if ((u32)(-busy | busy) >> 31) {
        return;
    }
    if (script_actor_step(child) != 0 && (child->flags_23A & 4) != 0 && actor_poll_sync_record(child) == 1) {
        object->child_24->ready_1FA = 1;
        object->state_19 = 2;
    }
}

/* --- 0x800BBD4C: set up a placed model --- */

/*
 * putmodel_ex_setup: set up a placed model.
 *
 * Game: waits (state 4) for parameter version 60; then creates the script state, allocates the
 *   0x124-byte context, registers textures, starts animation and fills the pose; starts running
 *   or idle by parameter +0x48.
 * In: task, owner.
 * Out: none.
 * Side effects: allocates; writes the task state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void putmodel_ex_setup(PutmodelExSetupTask *task, FieldActor *owner) {
    PutmodelExSetupSub *sub;
    PutmodelExSetupGroupData *group_data;
    void *data;

    group_data = ((PutmodelExSetupGroupData *)skies_host_address(((PutmodelExSetupGroup *)skies_host_address(owner->input))->data_10));
    task->timer_1b = 0xfa;
    owner->marker_26C = 1;
    if (((PutmodelExSetupGroupData *)skies_host_address(((PutmodelExSetupGroup *)skies_host_address(owner->input))->data_10))->field_00 < 60) {
        task->state_19 = 4;
    } else {
        actor_script_state_create(task);

        sub = ((PutmodelExSetupSub *)skies_host_address(owner->node_1D8));
        if (sub != 0) {
            sub->field_1a0 = 0;
            sub->callback_260 = skies_guest_address(effect_callback0_empty);
            sub->callback_31c = skies_guest_address(particle_emitter_callback13);
        }

        owner->draw_268 = skies_guest_address(arena_allocate_counted_list0(1, 0x124));
        owner->resource_100 = skies_guest_address(object_texture_list(owner));
        if (owner->resource_100 != 0) {
            texture_cache_register_list(((void *)skies_host_address(owner->resource_100)));
        }

        if (route_chain_list_word(owner, 0) != 0) {
            actor_route_animation(0, owner, 0.0f);
        }
        if (route_chain_list_word(owner, 1) != 0) {
            route_object_refresh_chain_word(1, owner);
        }

        owner->flags_18 |= 0x1800;
        data = ((void *)skies_host_address(owner->draw_268));
        putmodel_ex_fill_pose(owner, data);

        if (group_data->field_48 != 0) {
            task->owner_24->pending_u8 = 1;
            task->state_19 = 2;
        } else {
            task->owner_24->active_u8 = 1;
            task->state_19 = 1;
        }
    }
}

/* --- 0x800BBEAC: task step of the "eff_putmodelEx" script effect --- */

#define DATA_100(owner) ((PutmodelExTaskData100 *)HOST((owner)->data_100))

#define CLOCK(owner) \
    ((PutmodelExTaskClock *)HOST(((PutmodelExTaskClockHolder *)HOST((owner)->clock_holder_1c8))->clock_10))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its texture
 * list (+0x100), field record (+0x1C8) and per-kind slots (+0x25C model handle, +0x260
 * trail list, +0x264, +0x268 pose context) hold guest addresses (guest.h), read through
 * HOST() and cleared as 0; so does the record's parameter list (+0x10, model_data.h).
 * A texture list is {entries, count} in retail words, so its entries (+0x00) are a
 * guest address and the word tested at entry +0x08 is 32-bit. The trail nodes keep
 * the decomp's view (host pointer `next_34` at host +0x38). The task header is the
 * host SkiesTask (task.h), which the decomp's view (owner in slot 0, host +0x28)
 * already matches.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Entry 108 of the named handler table lbl_802E2888: states 0/1/2 delegate to
 * putmodel_ex_setup, putmodel_ex_wait_trigger and putmodel_ex_run_frame; states 3/0xFF free the script state, the
 * model handle, the texture list, the pose context and the trail, clear the slots and
 * free the task (route_task_release); state 4 waits for input clock 60. The second parameter
 * is unused.
 */

/* Task step of the "eff_putmodelEx" script effect (entry 108 of the named
 * handler table lbl_802E2888): states 0/1/2 delegate to putmodel_ex_setup,
 * putmodel_ex_wait_trigger and putmodel_ex_run_frame; states 3/0xFF free everything; state 4 waits
 * for input clock 60. The second parameter is unused. */
void putmodel_ex_task(PutmodelExTaskTask *task, PutmodelExTaskOwner *owner) {
    PutmodelExTaskResource *next;
    PutmodelExTaskResource *resource;
    PutmodelExTaskOwner *task_owner;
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
    putmodel_ex_setup(task, task_owner);
state_1:
    putmodel_ex_wait_trigger(task, task_owner);
    goto done;
state_2:
    putmodel_ex_run_frame(task, task_owner);
    goto done;
state_cleanup:
    actor_script_state_free(task_owner);
    if (task_owner->data_25c != 0) {
        texcoord_table_free(HOST(task_owner->data_25c));
    }
    if (task_owner->data_100 != 0) {
        if (((PutmodelExTaskData100Inner *)HOST(DATA_100(task_owner)->inner_00))->field_08 != 0) {
            texture_cache_release_list(DATA_100(task_owner), 0);
        }
    }
    if (task_owner->data_268 != 0) {
        if (task_owner->data_268 != 0) {
            arena_free_list0(HOST(task_owner->data_268));
            task_owner->data_268 = 0;
        }
    }
    resource = (PutmodelExTaskResource *)HOST(task_owner->data_260);
    if (resource != 0) {
        while (resource != 0) {
            next = resource->next_34;
            if (resource != 0) {
                arena_free_list0(resource);
            }
            resource = next;
        }
    }
    task_owner->data_268 = 0;
    task_owner->data_264 = 0;
    task_owner->data_260 = 0;
    task_owner->data_25c = 0;
    route_task_release(task);
    goto done;
state_4:
    if (CLOCK(task_owner)->frame_00 >= 0x3c) {
        task->state_19 = 0;
    }
done:
    ;
}

/* --- 0x800BC02C: fill a snapshot's draw input from its actor --- */

#define U8_AT(base, offset) (*(u8 *)((u8 *)(base) + (offset)))

#define U16_AT(base, offset) (*(u16 *)((u8 *)(base) + (offset)))

#define U32_AT(base, offset) (*(u32 *)((u8 *)(base) + (offset)))

#define PTR_AT(type, base, offset) (*(type **)((u8 *)(base) + (offset)))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its field record keep their retail
 * layout (decision 0009), so the record slot (+0x1C8) and the record's parameter list
 * (+0x10) are guest addresses read with HOST(); the decomp read 8 bytes at each. The
 * texture list word (+0x100) is copied to the input's +0x8C as the guest address it
 * is.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009.
 *
 * Copies the texture list word, the colour bytes (parameters +0x54..+0x5C, with a
 * colour flag when any is set), parameter +0xE8 as the input's +0x7A and whether
 * parameter +0x50 is mode 3.
 */

void snapshot_fill_draw_input(SourceObject *source, DestinationState *destination) {
    SourceOwner *owner = (SourceOwner *)HOST(U32_AT(source, 0x1C8));
    SourceSettings *settings = (SourceSettings *)HOST(U32_AT(owner, 0x10));

    U32_AT(destination, 0x8C) = U32_AT(source, 0x100);
    U8_AT(destination, 0x85) = U32_AT(settings, 0x54);
    U8_AT(destination, 0x86) = U32_AT(settings, 0x58);
    U8_AT(destination, 0x87) = U32_AT(settings, 0x5C);

    if (U8_AT(destination, 0x85) != 0 ||
        U8_AT(destination, 0x86) != 0 ||
        U8_AT(destination, 0x87) != 0) {
        U32_AT(destination, 0x80) = 1;
    } else {
        U32_AT(destination, 0x80) = 0;
    }

    U16_AT(destination, 0x7A) = U32_AT(settings, 0xE8);

    if (U32_AT(settings, 0x50) == 3) {
        U32_AT(destination, 0x7C) = 1;
    } else {
        U32_AT(destination, 0x7C) = 0;
    }
}

/* --- 0x800BC0B8: per-frame motion of an snapshot_effect_task child's snapshot --- */

#define SNAPSHOT_CHILD_STEP_MOTION_PARAMETERS(owner) ((SnapshotChildStepMotionParameters *)HOST(((Motion *)HOST((owner)->motion))->parameters_10))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the actors (0x270-byte payloads) keep their retail layout, so their model
 * (+0xE4), animation (+0xE8), texture list (+0x100) and input record (+0x1C8) slots
 * hold guest addresses (guest.h), read through HOST(); so does the record's parameter
 * list (+0x10, model_data.h). The decomp's 8-byte pointers moved every actor member
 * after +0xE4; they are back at their retail offsets. The 0x124-byte snapshot (the
 * child's +0x260, a copy of the parent's pose context, see putmodel_ex_fill_pose) keeps its
 * retail layout, so its frame table (+0x08) is a guest address, read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Takes the snapshot's input and rotation from the parent unless the input mode is
 * positive, places the actor there pulled back by the input distance, takes the base
 * and extra offsets from the animation (motion_sample_first_node) when the resource mode allows,
 * applies the per-frame deltas, speed additions (clamped at 0), fade ramp, texture
 * frame stepping (pair_table_second_word delays), spin and the model's sounds, then transforms
 * the base offset into the position and wraps or transforms the spin into the angles.
 */

void snapshot_child_step_motion(SnapshotChildStepMotionBAC_Owner *owner, SnapshotChildStepMotionBAC_Owner *input_owner, SnapshotChildStepMotionBAC_Frame *frame)
{
    SnapshotChildStepMotionBAC_Constants *constants = &(*(SnapshotChildStepMotionBAC_Constants *)&effect_children_vector_constants);
    Setup *setup = &SNAPSHOT_CHILD_STEP_MOTION_PARAMETERS(owner)->settings_04;
    Vec3f base = constants->base_cc;
    Vec3f extra = constants->extra_d8;
    double magnitude = __fabs(setup->distance);
    f32 distance = (f32)magnitude;
    Vec3f direction;
    Vec3s32 orientation;
    Vec3f local_b;
    Vec3f local_c;
    Vec3f resource_extra;
    Vec3f transformed;
    f32 zero;
    s32 sound_mode;
    int use_resource;
    u16 sound_a, sound_b;

    if (setup->input_mode <= 0) {
        frame->input = input_owner->field_24c;
        frame->output = input_owner->field_20c;
    }

    owner->position = frame->input;
    /* Retail keeps this never-read copy (0x0C8..0x0E4, 0x38(r1)); the CW __memcpy builtin
       expands inline and is not removed as a dead store, a plain struct assignment is. */
    __memcpy(&orientation, &frame->output, sizeof(orientation));
    direction.x = camera_view[0];
    direction.y = camera_view[1];
    direction.z = camera_view[2];
    zero = 0.0f;
    if (distance != zero) {
        point_push_from_origin(&owner->position, &direction, -distance);
    }

    use_resource = SNAPSHOT_CHILD_STEP_MOTION_PARAMETERS(owner)->settings_04.resource_mode == 0 ||
        (SNAPSHOT_CHILD_STEP_MOTION_PARAMETERS(owner)->settings_04.resource_mode == 1 && owner->resource_owner_e4 == 0);
    if (use_resource && owner->resource_e8 != 0) {
        local_b = constants->resource_base_f0;
        local_c = constants->resource_angles_fc;
        resource_extra = constants->resource_extra_108;
        motion_sample_first_node(HOST(owner->resource_e8), &local_b, &local_c, &resource_extra,
                    owner->resource_motion_18c);
        base = local_b;
        extra = resource_extra;
    }

    if ((frame->flags & 8) != 0) {
        if (frame->index >= frame->range_c4 &&
            (frame->index < frame->range_c6 || frame->range_c6 == 0)) {
            s32 step = frame->index - frame->range_c4 + 1;
            base.x += frame->delta_x * (f32)step;
            base.y += frame->delta_y * (f32)step;
            base.z += frame->delta_z * (f32)step;
        } else if (frame->index >= frame->range_c4 &&
                   frame->index >= frame->range_c6 && frame->range_c6 != 0) {
            s32 step = frame->range_c6 - frame->range_c4 + 1;
            base.x += frame->delta_x * (f32)step;
            base.y += frame->delta_y * (f32)step;
            base.z += frame->delta_z * (f32)step;
        }
    }

    if ((frame->flags & 0x20) != 0 && frame->index >= frame->range_e4 &&
        frame->index < frame->range_e4 + frame->range_e6) {
        owner->speed.x += frame->add_d8.x;
        owner->speed.y += frame->add_d8.y;
        owner->speed.z += frame->add_d8.z;
    }
    if ((frame->flags & 0x40) != 0 && frame->index >= frame->range_f4 &&
        frame->index < frame->range_f4 + frame->range_f6) {
        owner->speed.x += frame->add_e8.x;
        owner->speed.y += frame->add_e8.y;
        owner->speed.z += frame->add_e8.z;
    }
    if ((frame->flags & 0x20) != 0 || (frame->flags & 0x40) != 0) {
        if (owner->speed.x < 0.0f) owner->speed.x = 0.0f;
        if (owner->speed.y < 0.0f) owner->speed.y = 0.0f;
        if (owner->speed.z < 0.0f) owner->speed.z = 0.0f;
    }

    if ((frame->flags & 0x80) == 0) {
        if (frame->index >= frame->range_fc) {
            if (frame->index < frame->range_fc + frame->range_100) {
                owner->motion_1c = -1.0f + frame->step_104 *
                    (f32)(frame->index - frame->range_fc + 1);
            } else {
                owner->motion_1c = 0.0f;
                frame->flags |= 0x80;
            }
        } else {
            owner->motion_1c = -1.0f;
        }
    } else if (frame->range_fe > 1 && frame->index > frame->range_fe) {
        owner->motion_1c = frame->step_108 * (f32)(frame->index - frame->range_fe);
    }
    if (owner->motion_1c < -1.0f) owner->motion_1c = -1.0f;

    if (owner->model_100 != 0 || frame->count != 0) {
        if (frame->current == 0 && frame->position < frame->count) {
            frame->position++;
            if (frame->position == frame->count && (frame->flags & 2) != 0)
                frame->position = 0;
            if (frame->position < frame->count)
                frame->current = pair_table_second_word(HOST(frame->table), frame->position,
                                              frame->count) - 1;
        } else if (frame->position != frame->count) {
            frame->current--;
        }
        if (frame->position == frame->count && frame->position > 0)
            frame->position = frame->count - 1;
    }

    if ((frame->flags & 0x10) != 0 && frame->index >= frame->range_d4 &&
        (frame->index < frame->range_d6 || frame->range_d6 == 0)) {
        frame->spin.z += frame->value_d0;
        if (setup->angle_gate != 0) {
            frame->spin.y = 0;
            frame->spin.x = 0;
        } else {
            frame->spin.x += frame->value_c8;
            frame->spin.y += frame->value_cc;
        }
    }

    sound_a = setup->sound_a;
    sound_b = setup->sound_b;
    sound_mode = -1;
    if (!use_resource) {
        if (sound_a != 0 && sound_b != 0)
            sound_mode = 2;
        else if (sound_a != 0)
            sound_mode = 0;
        else if (sound_b != 0)
            sound_mode = 1;
        if (sound_mode != -1) {
            texcoord_clear_tree_flags(HOST(owner->resource_owner_e4));
            texcoord_translate_tree_forward(HOST(owner->resource_owner_e4), sound_a,
                        sound_b, sound_mode);
        }
    }

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_current_rotate_euler(&frame->output, 0);
    ((void (*)(s32, Vec3f *, Vec3f *))render_matrix_transform_point)(0, &base, &transformed);
    owner->position.x += transformed.x;
    owner->position.y += transformed.y;
    owner->position.z += transformed.z;
    owner->field_24c = base;
    render_matrix_pop();
    if (frame->spin.z == 0 || (frame->spin.x == 0 && frame->spin.y == 0)) {
        owner->angles = frame->spin;
        if (owner->angles.x >= 32768) {
            do { owner->angles.x -= 65536; } while (owner->angles.x >= 32768);
        } else if (owner->angles.x < -32768) {
            do { owner->angles.x += 65536; } while (owner->angles.x < -32768);
        }
        if (owner->angles.y >= 32768) {
            do { owner->angles.y -= 65536; } while (owner->angles.y >= 32768);
        } else if (owner->angles.y < -32768) {
            do { owner->angles.y += 65536; } while (owner->angles.y < -32768);
        }
        if (owner->angles.z >= 32768) {
            do { owner->angles.z -= 65536; } while (owner->angles.z >= 32768);
        } else if (owner->angles.z < -32768) {
            do { owner->angles.z += 65536; } while (owner->angles.z < -32768);
        }
    } else {
        render_matrix_current_rotate_euler(&frame->spin, 0);
        matrix_rotation_angles_yxz(0, &owner->angles);
    }
    owner->result_5c = extra;
    render_matrix_pop();
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800BC960: child effect task spawned by snapshot_effect_task --- */

#define SNAPSHOT_CHILD_TASK_SETTINGS(actor) ((SnapshotChildTaskSettings *)HOST(((Context *)HOST((actor)->context))->settings))

#define CONTROLLER(actor) ((Controller *)HOST((actor)->controller))

#define FRAMES(actor) ((RoutePath *)HOST((actor)->frames_E8))

/*
 * Departure from the decomp: the actors (0x270-byte payloads) keep their retail layout, so their model (+0xE4),
 * animation (+0xE8), texture list (+0x100), input record (+0x1C8), script state
 * (+0x1D8) and per-kind slots (+0x25C handle, +0x260 snapshot, +0x264 child slot list)
 * hold guest addresses (guest.h), read through HOST(); so do the record's parameter
 * list (+0x10, model_data.h) and the script state's mirror actor (+0x08). The decomp's
 * 8-byte pointers moved every actor member after +0xE4; they are back at their retail
 * offsets. The 0x124-byte snapshot (a copy of the parent's, see putmodel_ex_fill_pose) keeps its
 * retail layout, so its frame table (+0x08) is a guest address, read through HOST().
 * The slot list keeps the decomp's view. The task header is the host SkiesTask
 * (task.h): the decomp's `u8 pad_0C[0xC]` after the 8-byte parent pointer put the
 * flags at host +0x1C; the pad is 8 bytes, keeping flags, state and kind at their
 * retail +0x18..+0x1B, the depth at +0x20 and the actor in slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0 inherits the parent's texture list and draw flags, then (with 6 = restart)
 * copies the parent's placement/scale, clears the snapshot and rotation, applies stage
 * effects, derives the RGB tint and picks a depth bias from stage flags before entering
 * state 1. State 1 (running) returns to state 2 when the parent is in state 1;
 * otherwise it updates the snapshot (snapshot_child_step_motion), sets the depth, and while the
 * parent's script is idle draws either a textured quad (effect_quad_draw_scrolling, with frame
 * advance) or the model through effect_object_draw_offset around a temporarily restored position. It
 * then runs the snapshot lifetime (loop or finish = state 3), the ping-pong frame
 * playback state in play_21D, and mirrors the frame state to the parent and the
 * script state's mirror actor. State 2 releases the slot and falls into 0xFF, which
 * frees the snapshot and deletes the task. Other states (3 = finished) wait for the
 * parent to enter state 1.
 */

static inline u32 StageFlags(Actor *actor)
{
    return SNAPSHOT_CHILD_TASK_SETTINGS(actor)->count_00 > 4 ? SNAPSHOT_CHILD_TASK_SETTINGS(actor)->flags_14 : 0;
}

static inline s32 StageValue(Actor *actor)
{
    SnapshotChildTaskSettings *settings = SNAPSHOT_CHILD_TASK_SETTINGS(actor);
    return settings->count_00 > 3 ? settings->value_10 : 0;
}

static inline int SpecialStage(void)
{
    int result = 0;
    if (*(int *)(((u8 *)&party_route) + 4) >= 500 && *(int *)(((u8 *)&party_route) + 4) < 600)
        result = 1;
    return result ? 1 : 0;
}

static inline void ApplyEffects(Actor *actor, f32 value)
{
    if (route_chain_list_word(actor, 0) != 0)
        actor_route_animation(0, actor, value);
    if (route_chain_list_word(actor, 1) != 0)
        route_object_refresh_chain_word(1, actor);
}

static inline void RotateByMode(Actor *actor, SnapshotChildTaskSettings *settings)
{
    if (settings->fixed_68 != 0) {
        camera_angles_copy_masked(&actor->origin_38, &actor->position_44, 3);
    } else if (settings->rotate_20 != 0) {
        switch (settings->rotate_20) {
        case 1:
            camera_angles_copy_masked(&actor->origin_38, &actor->position_44, 3);
            break;
        case 2:
            camera_angles_copy_masked(&actor->origin_38, &actor->position_44, 1);
            break;
        case 3:
            camera_angles_copy_masked(&actor->origin_38, &actor->position_44, 2);
            break;
        case 4:
            camera_angles_copy_masked(&actor->origin_38, &actor->position_44, 4);
            break;
        }
    }
}

static inline void BuildMatrices(Actor *actor, Actor *parent, Snapshot *snapshot, SnapshotChildTaskSettings *settings)
{
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    ((void (*)(void *))render_matrix_set_identity)(0);
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    if (settings->fixed_68 == 0)
        render_matrix_current_rotate_euler(&snapshot->offset_34, 0);
    render_matrix_current_rotate_euler(&actor->position_44, 1);
    ((void (*)(void *, Vec3s32 *))matrix_rotation_angles_yxz)(0, &actor->position_44);
    render_matrix_pop();
    render_matrix_current_rotate_euler(&parent->offset_20C, 0);
    render_matrix_current_rotate_euler(&actor->position_44, 1);
    ((void (*)(void *, Vec3s32 *))matrix_rotation_angles_zyx)(0, &actor->offset_20C);
    render_matrix_pop();
}

/*
 * Child effect task spawned by snapshot_effect_task (task->parent is the spawner; its actor is the parent actor).
 * State 0 inherits the parent's resource and draw flags, then (with 6 = restart) copies the parent's
 * placement/scale, clears the snapshot and rotation, applies stage effects, derives the RGB tint and
 * picks a depth bias from stage flags before entering state 1. State 1 (running) returns to state 2 when
 * the parent is in state 1; otherwise it updates the snapshot (snapshot_child_step_motion), sets the depth, and while the
 * parent controller is idle draws either a textured quad (spinning DrawInput through effect_quad_draw_scrolling, with
 * frame advance) or the model through effect_object_draw_offset around a temporarily restored position. It then runs
 * the snapshot lifetime (loop or finish = state 3), the ping-pong frame playback state in play_21D, and
 * mirrors the frame state to the parent and the controller's mirror actor. State 2 releases the slot and
 * falls into 0xFF, which frees the snapshot and deletes the task. Other states (3 = finished) wait for
 * the parent to enter state 1.
 */
void snapshot_child_task(SnapshotChildTaskTask *task)
{
    RenderContext context;
    Vec3s32 saved;
    Vec3f view;
    u8 alpha;
    SnapshotChildTaskSettings *settings;
    Actor *actor;
    Actor *parent;
    Snapshot *snapshot;
    SnapshotChildTaskTask *owner;
    s32 saved_flag;
    u32 resource;
    DrawInput *input;

    owner = task->parent;
    actor = task->actor;
    snapshot = (Snapshot *)HOST(actor->snapshot_260);
    settings = SNAPSHOT_CHILD_TASK_SETTINGS(actor);
    if (owner->flags & 0x40)
        task->state = 0xFF;
    else {
        parent = owner->actor;
        fade_layer_object_shown(parent);
    }
    if (task->flags & 0x20)
        task->state = 0xFF;
    if (actor->id_17A == 13000)
        snapshot_special_actor_id = 13000;
    else if (actor->id_17A == 13005)
        snapshot_special_actor_id = 13005;
    else
        snapshot_special_actor_id = 0;

    switch (task->state) {
    case 0:
        task->priority = 0xFB;
        actor->resource_100 = parent->resource_100;
        actor->flags_18 |= 0x1800;
        /* fall through */
    case 6:
        actor->word_2C = parent->word_2C;
        actor->x_50 = parent->x_50;
        actor->y_54 = parent->y_54;
        actor->z_58 = parent->z_58;
        snapshot->zero_64 = snapshot->zero_68 = snapshot->zero_6C = 0;
        actor->position_44.x = actor->position_44.y = actor->position_44.z = 0;
        snapshot->target_28 = parent->target_24C;
        snapshot->offset_34 = parent->offset_20C;
        actor->spin_x_208 = actor->spin_y_20A = 0;
        ApplyEffects(actor, settings->scale_74);
        actor->red_20 = byte_offset_from_255_scaled(settings->red_54);
        actor->green_24 = byte_offset_from_255_scaled(settings->green_58);
        actor->blue_28 = byte_offset_from_255_scaled(settings->blue_5C);
        if (actor->red_20 == -1.0f && actor->green_24 == -1.0f && actor->blue_28 == -1.0f)
            actor->red_20 = actor->green_24 = actor->blue_28 = 0.0f;
        actor->draw_176 &= 0xFF00;
        if (settings->lit_64 == 0)
            actor->draw_176 |= 3;
        task->state = 1;
        if (!(StageFlags(actor) & 4)) {
            task->depth_20 = -100.0f;
            break;
        } else if (StageFlags(actor) & 8) {
            task->depth_20 = -240.0f;
            break;
        } else if (StageFlags(actor) & 0x10) {
            task->depth_20 = -16.0f;
            break;
        }
        /* fall through */
    case 1:
        if (owner->state == 1) {
            task->state = 2;
            break;
        }
        snapshot_child_step_motion(actor, parent, snapshot);
        {
            s32 stage = StageValue(actor);
            if (stage > 0) {
                task->depth_20 = -16.0f;
            } else if (stage == 0) {
                render_matrix_transform_point(0, &actor->origin_38, &view);
                task->depth_20 = view.z;
            }
        }
        if ((parent->controller ? CONTROLLER(parent)->state_1A0 : 1) == 0) {
            int simple = 0;
            if (SNAPSHOT_CHILD_TASK_SETTINGS(actor)->mode_4C == 0 ||
                (SNAPSHOT_CHILD_TASK_SETTINGS(actor)->mode_4C == 1 && actor->model_E4 == 0))
                simple = 1;
            if (simple) {
                if (actor->resource_100 != 0) {
                    alpha = 0;
                    input = &snapshot->input_70;
                    actor->spin_x_208 += (s16)settings->spin_x_E0;
                    actor->spin_y_20A += (s16)settings->spin_y_E4;
                    if (actor->spin_x_208 < -0xFF)
                        actor->spin_x_208 += 0x1FF;
                    if (actor->spin_x_208 > 0xFF)
                        actor->spin_x_208 -= 0x1FF;
                    if (actor->spin_y_20A < -0xFF)
                        actor->spin_y_20A += 0x1FF;
                    if (actor->spin_y_20A > 0xFF)
                        actor->spin_y_20A -= 0x1FF;
                    RotateByMode(actor, settings);
                    BuildMatrices(actor, parent, snapshot, settings);
                    input->x_00 = actor->x_50;
                    input->y_04 = actor->y_54;
                    if (0.0f != actor->scale_x_5C)
                        input->x_00 *= actor->scale_x_5C;
                    if (0.0f != actor->scale_y_60)
                        input->y_04 *= actor->scale_y_60;
                    input->spin_x_18 = actor->spin_x_208;
                    input->spin_y_1A = actor->spin_y_20A;
                    if (snapshot->table_08 != 0)
                        input->index_08 = pair_table_first_word(HOST(snapshot->table_08), snapshot->index_14, snapshot->count_04);
                    else
                        input->index_08 = 0;
                    input->alpha_14 = (s32)(255.0f * (1.0f + actor->level_1C));
                    draw_context_init_default(&context);
                    effect_blend_mode_apply(&context, settings->color_50, &alpha);
                    input->alpha_14 = (s32)(0.003921569f * (f32)(input->alpha_14 * alpha));
                    if (settings->color_50 == 3)
                        input->additive_0C = 1;
                    else
                        input->additive_0C = 0;
                    context.tint_24 = actor->word_2C;
                    draw_context_push(&context);
                    render_set_clamped_wrap(0);
                    if (SpecialStage() || (StageFlags(actor) & 1)) {
                        render_set_depth_test(1, 3, 0);
                        effect_quad_draw_scrolling(input, &actor->origin_38, &actor->position_44, actor->position_44.z,
                                    &actor->x_50, actor->draw_176,
                                    SNAPSHOT_CHILD_TASK_SETTINGS(actor)->draw_18 & 0x80000);
                        render_set_depth_test(1, 3, 1);
                    } else if (SNAPSHOT_CHILD_TASK_SETTINGS(actor)->draw_18 & 0x80000) {
                        effect_quad_draw_scrolling(input, &actor->origin_38, &actor->position_44, actor->position_44.z,
                                    &actor->x_50, actor->draw_176, 1);
                    } else {
                        effect_quad_draw_scrolling(input, &actor->origin_38, &actor->position_44, actor->position_44.z,
                                    &actor->x_50, actor->draw_176, 0);
                    }
                    if (actor->frames_E8 != 0) {
                        actor->frame_18C += actor->speed_190;
                        if (0.0f > actor->speed_190) {
                            if (0.0f > actor->frame_18C) {
                                actor->done_198 = 1;
                                actor->frame_18C = (f32)FRAMES(actor)->count - 1.0f;
                            }
                        } else if (actor->frame_18C > (f32)FRAMES(actor)->count - 1.0f) {
                            actor->done_198 = 1;
                            actor->frame_18C = 0.0f;
                        }
                    }
                    draw_context_pop(0);
                }
            } else {
                RotateByMode(actor, settings);
                saved = actor->position_44;
                BuildMatrices(actor, parent, snapshot, settings);
                saved_flag = object_draw_cull_off;
                object_draw_cull_off = 1;
                if (actor->resource_100 != 0)
                    resource = ((SnapshotChildTaskResource *)HOST(actor->resource_100))->handle_04;
                else
                    resource = 0;
                if (StageFlags(actor) & 1)
                    render_set_depth_test(1, 3, 0);
                if (StageFlags(actor) & 0x40) {
                    clip_planes_push();
                    fog_near = view_near;
                    fog_far = -61000.0f;
                    view_set_near_far(fog_near, fog_far);
                }
                if (snapshot->table_08 != 0)
                    effect_object_draw_offset(actor, pair_table_first_word(HOST(snapshot->table_08), snapshot->index_14, snapshot->count_04), resource);
                else
                    effect_object_draw_offset(actor, 0, resource);
                render_set_depth_test(1, 3, 1);
                if (StageFlags(actor) & 0x40)
                    clip_planes_pop();
                object_draw_cull_off = saved_flag;
                actor->position_44 = saved;
            }
        }
        if (snapshot->limit_FA != 0 && snapshot->timer_0C > snapshot->limit_FA) {
            if (settings->loop_88 != 0) {
                snapshot->timer_0C = 0;
                snapshot->flags_00 &= 0xFFFFFF7F;
                actor->x_50 = parent->x_50;
                actor->y_54 = parent->y_54;
                actor->z_58 = parent->z_58;
            } else {
                task->state = 3;
            }
        } else {
            snapshot->timer_0C++;
        }
        if (actor->frames_E8 != 0 && settings->manual_70 == 0 && actor->play_21D != 3) {
            if (actor->play_21D == 1)
                actor->frame_18C = 0.0f;
            else if (actor->play_21D == 2)
                actor->frame_18C = (f32)FRAMES(actor)->count - 1.0f;
            if (0.0f < actor->speed_190) {
                if (actor->frame_18C >= (f32)FRAMES(actor)->count - 1.001f) {
                    actor->speed_190 = 0.0f;
                    actor->play_21D = 3;
                } else if (actor->frame_18C + actor->speed_190 > (f32)FRAMES(actor)->count - 1.0f) {
                    actor->play_21D = 2;
                }
            } else if (actor->frame_18C < __fabs(actor->speed_190)) {
                if (actor->frame_18C) {
                    actor->play_21D = 1;
                } else {
                    actor->speed_190 = 0.0f;
                    actor->play_21D = 3;
                }
            } else if (actor->frame_18C + actor->speed_190 < 0.0f) {
                actor->play_21D = 1;
            }
        }
        parent->frame_18C = actor->frame_18C;
        parent->speed_190 = actor->speed_190;
        parent->word_19C = actor->word_19C;
        parent->done_198 = actor->done_198;
        {
            Actor *mirror = (Actor *)HOST(CONTROLLER(parent)->mirror_08);
            if (mirror != 0) {
                mirror->frame_18C = actor->frame_18C;
                mirror->speed_190 = actor->speed_190;
                mirror->word_19C = actor->word_19C;
                mirror->done_198 = actor->done_198;
            }
        }
        break;
    case 2:
        slot_list_clear_slot((SnapshotChildTaskSlotList *)HOST(parent->children_264), actor->slot_238);
        /* fall through */
    case 0xFF:
        if (actor->snapshot_260 != 0) {
            arena_free_list0(HOST(actor->snapshot_260));
            actor->snapshot_260 = 0;
        }
        actor->children_264 = 0;
        actor->snapshot_260 = 0;
        actor->handle_25C = 0;
        effect_task_clear_callback(task);
        break;
    case 0xFE:
        break;
    case 3:
    default:
        if (owner->state == 1)
            task->state = 2;
        break;
    }
}

/* --- 0x800BD668: fill a snapshot effect's state from its settings --- */

/*
 * snapshot_effect_state_from_settings: fill a snapshot effect's state from its settings.
 *
 * Game: copies the counts, three vector groups and their steps, and sets a flag bit for each group
 *   that is nonzero.
 * In: source, state.
 * Out: none.
 * Side effects: writes the state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
#pragma STDC FP_CONTRACT ON /* skies: on */
void snapshot_effect_state_from_settings(SnapshotEffectStateFromSettingsSource *source, SnapshotEffectStateFromSettingsState *state) {
    SnapshotEffectStateFromSettingsSettings *settings = ((SnapshotEffectStateFromSettingsSettings *)skies_host_address(((SnapshotEffectStateFromSettingsOwner *)skies_host_address(source->owner_1c8))->settings_010));

    state->count_fe = settings->count_084 + 1;
    state->count_fa = settings->count_084 + settings->count_080;
    state->count_fc = settings->count_078;
    state->count_100 = settings->count_07c + 1;
    state->count_102 = settings->count_080 + 1;
    state->scale_104 = 1.0f / (f32)state->count_100;
    state->scale_108 = -1.0f / (f32)state->count_102;

    state->count_c4 = settings->field_08c;
    state->count_c6 = settings->field_090;
    state->vector_b8 = settings->vector_0b0;
    state->vector_bc = settings->vector_0b4;
    state->vector_c0 = settings->vector_0b8;

    if (__fabs(state->vector_b8) >= 0.0010000000474974513 ||
        __fabs(state->vector_bc) >= 0.0010000000474974513 ||
        __fabs(state->vector_c0) >= 0.0010000000474974513) {
        state->flags |= 8;
    } else {
        state->flags &= 0xfffffff7;
    }

    state->count_d4 = settings->field_0a4;
    state->count_d6 = settings->field_0a8;
    state->field_c8 = settings->field_0bc;
    state->field_cc = settings->field_0c0;
    state->field_d0 = settings->field_0c4;

    if (state->field_d0 != 0 || state->field_cc != 0 || state->field_c8 != 0) {
        state->flags |= 0x10;
    } else {
        state->flags &= 0xffffffef;
    }

    state->count_e4 = settings->count_094;
    state->count_e6 = settings->count_098 + 1;
    state->vector_d8 = settings->vector_0c8;
    state->vector_dc = settings->vector_0cc;
    state->vector_e0 = settings->vector_0d0;

    if (__fabs(state->vector_d8) >= 0.0010000000474974513 ||
        __fabs(state->vector_dc) >= 0.0010000000474974513 ||
        __fabs(state->vector_e0) >= 0.0010000000474974513) {
        state->flags |= 0x20;
    } else {
        state->flags &= 0xffffffdf;
    }

    state->count_f4 = settings->count_09c;
    state->count_f6 = settings->count_0a0 + 1;
    state->vector_e8 = settings->vector_0d4;
    state->vector_ec = settings->vector_0d8;
    state->vector_f0 = settings->vector_0dc;

    if (__fabs(state->vector_e8) >= 0.0010000000474974513 ||
        __fabs(state->vector_ec) >= 0.0010000000474974513 ||
        __fabs(state->vector_f0) >= 0.0010000000474974513) {
        state->flags |= 0x40;
    } else {
        state->flags &= 0xffffffbf;
    }
}

/* --- 0x800BD904: prime a child's snapshot from its actor --- */

#define F32_AT(base, offset) (*(f32 *)((u8 *)(base) + (offset)))

/*
 * Departure from the decomp: the task header is the host SkiesTask (task.h), so the actor is slot 0 at host
 * +0x28, not retail +0x24. The actor (a 0x270-byte payload), its field record (+0x1C8)
 * and the 0x124-byte snapshot keep their retail layout (decision 0009), so the record
 * slot and the record's parameter list (+0x10) are guest addresses read with HOST(),
 * and the snapshot's frame table word (+0x08) is stored as a guest address
 * (GUEST(effect_parameter_address(...))). pair_table_second_word returns the frame entry's word through a
 * `void *`; its low 32 bits plus one are the snapshot's +0x10 word, as in child_particle_task_culled.
 * The parameter word +0x6C is tested as the 4-byte word it is.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009.
 *
 * Without an actor or a snapshot does nothing. Otherwise sets snapshot flag 2 from
 * the parameter word +0x6C, takes parameter 59's frame count (effect_param_pairs_count) and table
 * (effect_parameter_address), starts at frame 0 with the first entry's word + 1, copies the
 * actor's +0x50/+0x54 floats, clears flag 0x80 and fills the draw input
 * (snapshot_fill_draw_input).
 */

void snapshot_child_prime(SkiesTask *source, SnapshotChildPrimeState *state) {
    SnapshotChildPrimeOwner *owner = (SnapshotChildPrimeOwner *)source->slots[0];
    void *manager;
    void *settings;

    if (owner == 0) {
        return;
    }
    if (state == 0) {
        return;
    }
    manager = HOST(U32_AT(owner, 0x1c8));
    settings = HOST(U32_AT(manager, 0x10));

    if (U32_AT(settings, 0x6c) != 0) {
        U32_AT(state, 0x00) = U32_AT(state, 0x00) | 2;
    } else {
        U32_AT(state, 0x00) = U32_AT(state, 0x00) & 0xFFFFFFFDu;
    }

    U32_AT(state, 0x04) = ((u32 (*)(SnapshotChildPrimeOwner *, u32))effect_param_pairs_count)(owner, 59);
    U32_AT(state, 0x08) = GUEST(effect_parameter_address(owner, 59));
    U32_AT(state, 0x14) = 0;
    U32_AT(state, 0x0c) = 0;
    U32_AT(state, 0x10) = (u32)(__UINTPTR_TYPE__)((void * (*)(void *, u32, u32))pair_table_second_word)(
        HOST(U32_AT(state, 0x08)), U32_AT(state, 0x14), U32_AT(state, 0x04)) + 1;
    F32_AT(state, 0x1c) = F32_AT(owner, 0x50);
    F32_AT(state, 0x20) = F32_AT(owner, 0x54);
    U32_AT(state, 0x00) = U32_AT(state, 0x00) & 0xFFFFFF7Fu;
    snapshot_fill_draw_input(owner, state);
}

/* --- 0x800BD9E4: actor child-task lifecycle of the snapshot effect --- */

#define SNAPSHOT_EFFECT_TASK_SETTINGS(actor) ((u8 *)HOST(((SnapshotEffectTaskContext *)HOST((actor)->context))->settings))

#define CHILDREN(actor) ((SnapshotEffectTaskSlotList *)HOST((actor)->children))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its model
 * (+0xE4), texture list (+0x100), field record (+0x1C8), script state (+0x1D8) and
 * per-kind slots (+0x25C model handle, +0x260 child task in the parent / snapshot in a
 * child, +0x264 child slot list, +0x268 snapshot) hold guest addresses (guest.h), read
 * through HOST() and stored with GUEST(); so does the record's parameter list (+0x10,
 * model_data.h). The child task is a tracked-arena block, so its guest address is
 * kept in +0x260. The decomp's 8-byte pointers moved every member after +0xE4; they
 * are back at their retail offsets. The script state keeps its retail 0x320 layout, so
 * the callbacks installed in its slot 0 (+0x260) and slot-47 hook (+0x31C) are the
 * guest addresses of effect_callback0_empty and particle_emitter_callback13. A texture list is {entries, count}
 * in retail words, so the word tested at entry +0x08 is 32-bit. The 0x124-byte
 * snapshot is copied by value at its retail size. The slot list (slot_list_allocate) keeps
 * the decomp's view. The task header is the host SkiesTask (task.h): the 8-byte link
 * (retail +0x0C) sits at host +0x10..+0x18, so the decomp's `u8 pad10[8]` after it put
 * the flags at host +0x20; without the pad the flags, state and kind stay at
 * +0x18..+0x1B and the actor in slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Publishes the actor id 0x4E17/0x7562 (else 0) to snapshot_special_actor_id; task flag 0x20 or
 * global mode 15 force state 0xFF. State 0 waits in state 4 for input frame 60, then
 * initialises the actor (model handle, script state and callbacks, one child slot, the
 * snapshot, the texture list, snapshot_effect_state_from_settings) and falls into state 1, which restarts on
 * `restart` and, outside route ids 500..599, starts a child (state 2) when the script
 * agrees. State 2 reuses or spawns the child task (effect_child_spawn with snapshot_child_task),
 * copies the snapshot into the child's and calls snapshot_child_prime; a child in state 3
 * restarts the parent. States 3/0xFF tear everything down and free the task
 * (route_task_release). Every pass ends in effect_particles_run(link).
 */

static inline void ClearSnapshot(GuestPtr *slot)
{
    if (*slot) {
        arena_free_list0(HOST(*slot));
        *slot = 0;
    }
}
void snapshot_effect_task(SnapshotEffectTaskTask *task)
{
    u8 *settings;
    SnapshotEffectTaskActor *actor = task->actor;
    SnapshotEffectTaskTask *child;
    SnapshotEffectTaskSnapshot *destination;
    SnapshotEffectTaskController *controller;

    settings = SNAPSHOT_EFFECT_TASK_SETTINGS(actor);
    if (actor->id == 0x4E17)
        snapshot_special_actor_id = 0x4E17;
    else if (actor->id == 0x7562)
        snapshot_special_actor_id = 0x7562;
    else
        snapshot_special_actor_id = 0;
    if (task->flags & 0x20)
        task->state = 0xFF;
    if (main_mode_states[MAIN_MODE_FIELD] == 15)
        task->state = 0xFF;
    switch (task->state) {
    case 0:
        task->priority = 250;
        actor->active = 1;
        if (*(u32 *)SNAPSHOT_EFFECT_TASK_SETTINGS(actor) < 60) {
            task->state = 4;
            break;
        }
        actor->status = 0;
        actor->start_child = 0;
        actor->restart = 0;
        actor->counter = 0;
        actor->flag21C = 0;
        if (actor->model && !actor->model_handle)
            actor->model_handle = GUEST(model_uv_table_build((u8 *)HOST(actor->model) + 8));
        actor_script_state_create(task);
        controller = (SnapshotEffectTaskController *)HOST(actor->controller);
        if (controller) {
            controller->state = 0;
            controller->update = GUEST((void *)effect_callback0_empty);
            controller->finish = GUEST((void *)particle_emitter_callback13);
        }
        effect_attach_apply_if_fixed(actor);
        actor->capacity = 1;
        actor->children = GUEST(slot_list_allocate(actor->capacity));
        actor->snapshot = GUEST(arena_allocate_counted_list0(1, 0x124));
        actor->render_model = GUEST(((u8 ** (*)(SnapshotEffectTaskActor *))object_texture_list)(actor));
        if (actor->render_model)
            texture_cache_register_list(HOST(actor->render_model));
        snapshot_effect_state_from_settings(actor, (SnapshotEffectTaskSnapshot *)HOST(actor->snapshot));
        if (*(u32 *)(settings + 0x48) != 0) {
            task->actor->start_child = 1;
            task->state = 2;
        } else {
            task->actor->restart = 1;
            task->state = 1;
        }
        /* Initialization deliberately performs the active-state update too. */
    case 1:
        if (actor->restart) {
            effect_motion_start(actor, 0, *(float *)(settings + 0x74));
            effect_chunk_select(actor, 1);
            if (actor->model_handle) {
                texcoord_table_free(HOST(actor->model_handle));
                actor->model_handle = 0;
            }
            actor->child_or_snapshot = 0;
            actor->restart = 0;
        }
        if (!SpecialStage() && script_actor_step(actor) != 0 && *(u32 *)(settings + 0x48) != 0 &&
            actor_poll_sync_record(actor) == 1) {
            task->actor->start_child = 1;
            task->state = 2;
        }
        break;
    case 2:
        controller = (SnapshotEffectTaskController *)HOST(actor->controller);
        child = (SnapshotEffectTaskTask *)HOST(actor->child_or_snapshot);
        if (actor->start_child)
            effect_attach_update(actor, controller);
        script_actor_step(actor);
        effect_object_resolve_placement(actor);
        if (actor->start_child) {
            actor->status = 0;
            actor->start_child = 0;
            actor->restart = 0;
            actor->counter = 0;
            actor->flag21C = 0;
            if (actor->model && !actor->model_handle)
                actor->model_handle = GUEST(model_uv_table_build((u8 *)HOST(actor->model) + 8));
            child = slot_list_find_finished(CHILDREN(actor), actor->capacity);
            if (child == 0) {
                if (CHILDREN(actor)->count >= actor->capacity)
                    slot_list_release_children(CHILDREN(actor), actor->capacity);
                child = effect_child_spawn(task, snapshot_child_task, actor->type, (SnapshotEffectTaskContext *)HOST(actor->context));
                child->actor->child_or_snapshot = GUEST(arena_allocate_counted_list0(1, 0x124));
                child->actor->slot = slot_list_insert(CHILDREN(actor), child, actor->capacity);
                child->actor->variant = *(u32 *)(SNAPSHOT_EFFECT_TASK_SETTINGS(child->actor) + 0x18);
                if (child->actor->id == 13000)
                    snapshot_special_actor_id = 13000;
                else if (child->actor->id == 13005)
                    snapshot_special_actor_id = 13005;
                else
                    snapshot_special_actor_id = 0;
            } else
                child->state = 6;
            destination = (SnapshotEffectTaskSnapshot *)HOST(child->actor->child_or_snapshot);
            *destination = *(SnapshotEffectTaskSnapshot *)HOST(actor->snapshot);
            snapshot_child_prime(task, destination);
            actor->start_child = 0;
            actor->child_or_snapshot = GUEST(child);
        }
        if (child->state == 3) {
            task->actor->restart = 1;
            task->state = 1;
        }
        break;
    case 3:
    case 0xFF:
        actor_script_state_free(actor);
        slot_list_free(CHILDREN(actor), actor->capacity);
        if (actor->model_handle)
            texcoord_table_free(HOST(actor->model_handle));
        if (actor->render_model &&
            *(u32 *)((u8 *)HOST(*(GuestPtr *)HOST(actor->render_model)) + 8) != 0)
            texture_cache_release_list(HOST(actor->render_model), 0);
        if (actor->snapshot)
            ClearSnapshot(&actor->snapshot);
        actor->snapshot = 0;
        actor->children = 0;
        actor->child_or_snapshot = 0;
        actor->model_handle = 0;
        route_task_release(task);
        break;
    case 4:
        if (*(u32 *)SNAPSHOT_EFFECT_TASK_SETTINGS(actor) >= 60)
            task->state = 0;
        break;
    case 5: /* no update in this state */
    default:
        break;
    }
    effect_particles_run(task->owner);
}

/* --- 0x800BDF14: attached effect particle position and draw --- */

#define METADATA(self) \
    ((AttachedParticlePlaceDrawMetadata *)HOST(((AttachedParticlePlaceDrawNode *)HOST((self)->node_1C8))->metadata_10))

/*
 * Departure from the decomp: the particle's and its parent's objects (0x270-byte actor payloads) keep their
 * retail layout, so their texture list (+0x100), input record (+0x1C8) and per-kind
 * state (+0x260) slots hold guest addresses (guest.h), read through HOST(); so does
 * the record's parameter list (+0x10, model_data.h). The decomp's 8-byte pointers
 * moved +0x1C8..+0x260; they are back at their retail offsets. The parent's 0x108-byte
 * runtime state keeps its retail layout (see emitter_rebuild_state), so its frame table (+0x2C)
 * is a guest address, read through HOST(), and the members after it are back at their
 * retail offsets. The particle's 0x80-byte state (burst_emitter_task, child_particle_task) has no
 * pointers: its +0x34, which the decomp declared `void *` and passed to pair_table_first_word as
 * the frame index, is the particle's s32 frame (child_particle_task `frame`).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Saves the object's raw z word (+0x4C), computes `offset = z + state->scale_38 *
 * config->half_30` and places `position_44` by the state's mode. With state flag 2 and
 * a bound texture list it fills the render input (scale, frame index pair_table_first_word,
 * alpha from the level and fade) and draws it through effect_quad_draw_input with the input's
 * draw mode (bit 0x80000) or 0x4000; otherwise it registers the sprite through
 * effect_object_draw_offset with the frame index and the texture list's handle. Input flag 1 turns
 * render state render_set_depth_test(1, 3, 0) off around the draw. The z word is restored on
 * every exit.
 */

/*
 * Positions and draws an attached effect for one frame (sibling of ship_smoke_draw_particle). The object's raw z word is
 * saved, offset by state->scale_38 * config->half_30 and restored on every exit. With state flag 2 and a bound
 * resource the effect is drawn textured through effect_quad_draw_input (alpha 255 * (1 + level) scaled by the fade);
 * otherwise it is registered through effect_object_draw_offset. Node metadata flag bit 1 disables render state
 * render_set_depth_test(1, 3, 0) around the draw, and metadata draw bit 0x80000 selects the stored draw mode.
 */
void attached_particle_place_draw(AttachedParticlePlaceDrawObject *self, AttachedParticlePlaceDrawOther *other)
{
    s32 origin;
    AttachedParticlePlaceDrawState *state;
    AttachedParticlePlaceDrawConfig *config;
    s32 offset;
    PutmodelExDrawAfterimagesTriple vector;
    PutmodelExDrawAfterimagesTriple second;
    PutmodelExDrawAfterimagesTriple third;
    PutmodelExDrawAfterimagesTriple fourth;
    u32 resource;
    AttachedParticlePlaceDrawInput *input;

    state = (AttachedParticlePlaceDrawState *)HOST(other->state_260);
    config = (AttachedParticlePlaceDrawConfig *)HOST(self->config_260);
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
            ((void (*)(void *))render_matrix_set_identity)(0);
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
            ((void (*)(void *))render_matrix_set_identity)(0);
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
            ((void (*)(void *))render_matrix_set_identity)(0);
            render_matrix_current_translate(&self->target_24C);
            render_matrix_current_rotate_euler(&self->offset_20C, 0);
            effect_rotation_from_points(&self->origin_38, &self->target_24C, &self->position_44, 0, 2);
            *(u32 *)&self->position_44.x = state->word_10;
            *(s32 *)&self->position_44.z = offset;
            render_matrix_pop();
            break;
        }
        {
            AttachedParticlePlaceDrawMetadata *metadata = METADATA(self);
            u32 flags = metadata->count_00 > 4 ? metadata->flags_14 : 0;
            if (flags & 1) {
                render_set_depth_test(1, 3, 0);
            }
        }
        {
            u32 draw = METADATA(self)->draw_18;
            if (draw & 0x80000) {
                self->draw_176 = draw;
                effect_quad_draw_input(input, &self->origin_38, &self->position_44, self->draw_176);
            } else {
                effect_quad_draw_input(input, &self->origin_38, &self->position_44, 0x4000);
            }
        }
        render_set_depth_test(1, 3, 1);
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
        ((void (*)(void *))render_matrix_set_identity)(0);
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
        ((void (*)(void *))render_matrix_set_identity)(0);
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
        ((void (*)(void *))render_matrix_set_identity)(0);
        render_matrix_current_translate(&self->target_24C);
        render_matrix_current_rotate_euler(&self->offset_20C, 0);
        effect_rotation_from_points(&self->origin_38, &self->target_24C, &self->position_44, 0, 2);
        *(u32 *)&self->position_44.x = state->word_10;
        *(s32 *)&self->position_44.z = offset;
        render_matrix_pop();
        break;
    }
    if (self->resource_100 != 0) {
        resource = ((SnapshotChildTaskResource *)HOST(self->resource_100))->handle_04;
    } else {
        resource = 0;
    }
    {
        AttachedParticlePlaceDrawMetadata *metadata = METADATA(self);
        u32 flags = metadata->count_00 > 4 ? metadata->flags_14 : 0;
        if (flags & 1) {
            render_set_depth_test(1, 3, 0);
        }
    }
    if (state->table_2C != 0) {
        effect_object_draw_offset(self, pair_table_first_word(HOST(state->table_2C), config->table_34, state->count_28), resource);
    } else {
        effect_object_draw_offset(self, 0, resource);
    }
    render_set_depth_test(1, 3, 1);
done:
    *(s32 *)&self->position_44.z = origin;
}

/* --- 0x800BE430: test for a missing input word or model --- */

/*
 * Departure from the decomp: the object (a 0x270-byte actor payload) keeps its retail layout, so its model
 * (+0xE4) and field record (+0x1C8) slots hold guest addresses (guest.h); so does the
 * record's parameter list (+0x10, model_data.h), read through HOST(). The input word
 * (parameter list +0x4C) is a 32-bit word, which the decomp declared `void *` (it read
 * 8 bytes).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Returns 1 when the input word (+0x1C8 -> +0x10 -> +0x4C) or the model +0xE4 is 0,
 * otherwise 0. Its only caller is ship_particle_emitter_setup_record.
 */

/* Returns 1 when the input word (+0x1C8 -> +0x10 -> +0x4C) or the handle +0xE4
 * is null, otherwise 0. */
int effect_input_missing(FieldActor *obj) {
    int result = 0;
    InnerState *inner = (InnerState *)HOST(((OwnerState *)HOST(obj->input))->inner);

    if (inner->field_4c == 0) {
        goto set_true;
    }
    if (inner->field_4c == 0) {
        goto done;
    }
    if (obj->model_E4 != 0) {
        goto done;
    }

set_true:
    result = 1;
done:
    return result;
}

/* --- 0x800BE464: rotates `out` about `base` in the X/Z plane by a 16-bit angle --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/* Rotates `out` about `base` in the X/Z plane by a 16-bit angle; y is
 * unchanged (same operation as point_rotate_about_xz). */
void rotate_point_xz_about(f32 *out, f32 *base, s32 angle) {
    f32 x = out[0] - base[0];
    f32 z = out[2] - base[2];
    f32 zero = 0.0f;

    if (x == zero && z == zero) {
        return;
    }

    {
        f32 sin = angle_sine_16bit(angle);
        f32 cos = angle_cosine_16bit(angle);

        out[0] = x * cos - z * sin;
        out[2] = x * sin + z * cos;
        out[0] += base[0];
        out[2] += base[2];
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800BE54C: move a point further from a centre --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

static inline f32 square(f32 v)
{
    return v * v;
}

/*
 * point_push_from_centre: move a point further from a centre.
 *
 * Game: lengthens the ray from the centre to the point by a distance, in the horizontal plane only
 *   when asked.
 * In: point, centre, planar flag, distance.
 * Out: 0 when the point is on the centre, else 1.
 * Side effects: writes the point.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 point_push_from_centre(Vec3f *point, Vec3f *center, s32 planar, f32 distance)
{
    Vec3f delta;
    Vec3f *view = &delta;
    f32 length;
    f32 scale;

    if (planar) {
        delta.x = point->x - center->x;
        delta.z = point->z - center->z;
        if (!view->x && !view->z) {
            return 0;
        }
        length = math_signed_sqrt(view->x * view->x + view->z * view->z);
        scale = (length + distance) / length;
        point->x = view->x * scale + center->x;
        point->z = view->z * scale + center->z;
    } else {
        delta.x = point->x - center->x;
        delta.y = point->y - center->y;
        delta.z = point->z - center->z;
        if (!delta.x && !delta.y && !delta.z) {
            return 0;
        }
        {
            f32 zz = view->z * view->z;

            length = math_signed_sqrt(square(view->x) + square(view->y) + zz);
        }
        scale = 1.0f / length * (length + distance);
        point->z = view->z * scale + center->z;
        point->y = view->y * scale + center->y;
        point->x = view->x * scale + center->x;
        if (!view->x && !view->z) {
            return 0;
        }
    }
    return 1;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800BE6EC: child effect particle task step --- */

#define LIST(object) ((ChildParticleTaskSlotList *)HOST((object)->list))

/*
 * Departure from the decomp: the
 * particle's and its parent's objects (0x270-byte actor payloads) keep their retail
 * layout, so their animation (+0xE8, +0xEC), input record (+0x1C8), script state
 * (+0x1D8) and per-kind slots (+0x25C, +0x260 particle / runtime state, +0x264 child
 * slot list) hold guest addresses (guest.h), read through HOST(), copied as words or
 * cleared as 0; so does the record's parameter list (+0x10, model_data.h). The
 * decomp's 8-byte pointers moved every member after +0xE8; they are back at their
 * retail offsets. The parent's 0x108-byte runtime state keeps its retail layout (see
 * emitter_rebuild_state), so its frame table (+0x2C) is a guest address, read through HOST(),
 * and the members after it are back at their retail offsets; the particle's 0x80-byte
 * state has no pointer members. pair_table_second_word returns a table word through a `void *`;
 * its low 32 bits are taken. The slot list keeps the decomp's view. The task
 * header is the host SkiesTask (task.h): the decomp's `u8 pad_0c[0x0C]` after the
 * 8-byte parent pointer put the flags at host +0x1C; the pad is 8 bytes, keeping
 * flags, state and kind at their retail +0x18..+0x1B and the object in slot 0 at host
 * +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Task flag 0x20 forces state 255; parent flag 0x40 turns state 3 into 5 and anything
 * else into 255; otherwise the parent object/runtime state become `p`/`b`. State 0
 * copies the parent's texture list and draw mode and falls into 6: copy the parent's
 * matrix and placement, set the radius step, the random scale, start fade, delay, z
 * angle and the parent's animation, then state 1. State 1 refreshes the matrix, ramps
 * the fade, places and draws the particle (attached_particle_place_draw, when projected on screen),
 * moves it radially (point_push_from_centre) and rotates it, grows scale/radius (all zero: state
 * 4), advances its frames (pair_table_second_word delays) and ends at `duration` (state 2 while
 * the parent is in state 1, else 4). States 4/2/255/5 release the particle state,
 * unlink it from the parent's list and finish through effect_task_clear_callback. A live parent counts
 * finished children in `completed` and calls draw_context_pop(0) when the count reaches its
 * list size with flag 2.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

/* Retail callers also pass the frame count in r5; pair_table_second_word ignores it. */

void child_particle_task(ChildParticleTaskTask *task)
{
    ChildParticleTaskData *d;
    ChildParticleTaskTask *parent_task;
    ChildParticleTaskObject *o;
    ChildParticleTaskObject *p;
    ChildParticleTaskPayload *a;
    ChildParticleTaskParentPayload *b;
    int completed;
    f32 dx;
    f32 dz;

    o = task->object;
    d = (ChildParticleTaskData *)HOST(((ChildParticleTaskController *)HOST(o->controller))->data);
    parent_task = task->parent;
    a = (ChildParticleTaskPayload *)HOST(o->payload);
    b = 0;
    completed = 0;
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
        b = (ChildParticleTaskParentPayload *)HOST(p->payload);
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
        if ((p->relation ? ((ChildParticleTaskRelation *)HOST(p->relation))->mode : 1) == 0) {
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
                int direct = 0;

                if (((s32 *)&party_route)[1] >= 500 && ((s32 *)&party_route)[1] < 600) {
                    direct = 1;
                }
                if ((direct ? 1 : 0) == 0) {
                    ChildParticleTaskVec2 projected;
                    const f32 side = a->radius + skies_widescreen_margin(); /* skies: --widescreen's sides too */

                    render_matrix_project_to_screen(0, &o->position, &projected);
                    if (!(projected.x > 640.0f + side) && !(projected.x < -side) &&
                        !(projected.y > 480.0f + a->radius) && !(projected.y < -a->radius)) {
                        attached_particle_place_draw(o, p);
                    } else {
                        SKIES_PHOTO_DRAW_PAST_EDGE(o, attached_particle_place_draw(o, p));
                    }
                } else {
                    attached_particle_place_draw(o, p);
                }
            }
        }
        {
            Vec3f pivot = child_particle_pivot;
            int result = 1;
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
                        (s16)(u32)(__UINTPTR_TYPE__)((void * (*)(void **, int, s32))pair_table_second_word)((void **)HOST(b->frames), a->frame, b->frame_count) - 1;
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
        effect_task_clear_callback(&task->word_00);
        completed = 1;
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
    if (b && !completed) {
        ++p->completed;
    }
    if (b && p->completed == LIST(p)->count && (b->flags & 2)) {
        draw_context_pop(0);
    }
}

/* --- 0x800BF0CC: copy a ship particle's spawn state with random spread --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * ship_particle_state_copy_jittered: copy a ship particle's spawn state with random spread.
 *
 * Game: copies the 0x80-byte payload and adds a random amount, scaled by two source fields, to
 *   +0x24 and +0x28.
 * In: source, destination.
 * Out: none.
 * Side effects: writes the destination; draws random numbers.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void ship_particle_state_copy_jittered(ShipParticleStateCopyJitteredSource *source, ShipParticleStateCopyJitteredPayload *destination) {
    *destination = source->payload_88;
    destination->field_24 +=
        source->field_04 * (3.0517578e-5f * (f32)((s32 (*)(void))game_rand)());
    destination->field_28 +=
        source->field_08 * (3.0517578e-5f * (f32)((s32 (*)(void))game_rand)());
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800BF194: rebuild an emitter's runtime state from its input --- */

#define EMITTER_REBUILD_STATE_CONFIG(owner) ((Config *)HOST(((PutmodelExFillPoseResource *)HOST((owner)->holder_1C8))->config_10))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its model
 * (+0xE4), texture list (+0x100), field record (+0x1C8) and per-kind slots (+0x25C
 * entry table, +0x264 child slot list) hold guest addresses (guest.h), read through
 * HOST() and stored with GUEST(); so does the record's parameter list (+0x10,
 * model_data.h). The decomp's 8-byte pointers moved every member after +0xE4; they are
 * back at their retail offsets. The 0x108-byte runtime state (burst_emitter_task's +0x260,
 * also read by child_particle_task and attached_particle_place_draw at retail offsets) keeps its retail layout:
 * its frame table (+0x2C, an address inside the parameter list) and texture list
 * (+0x5C, the draw input's texture word, copied from the actor's +0x100 slot) are
 * guest addresses. The entry table and slot list keep the decomp's views.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Frees the old entry table, initialises the render state and colour (draw_context_init_default,
 * effect_blend_mode_apply), the tint and draw mode, allocates count 0x18-byte entries (returning
 * without them), and copies the emitter's speeds, angles, fade windows and steps, the
 * frame table (effect_param_pairs_count entry 0x36, first delay from pair_table_second_word), the texture
 * list, alpha and mode; it picks the spread radius (random or model_extent_scaled from the
 * model) and sizes the child slot list (slot_list_allocate) from the burst parameters.
 */

static inline s32 is_nonzero(f32 value) {
    return value != 0.0f;
}

static inline EmitterRebuildStateBool logical_not(s32 value) {
    return !value;
}

void emitter_rebuild_state(EmitterRebuildStateOwner *owner, RuntimeData *data) {
    Config *config = EMITTER_REBUILD_STATE_CONFIG(owner);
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
    s32 enable_randomized_angle;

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
    if (logical_not(is_nonzero(config->scale_6C)) != EMITTER_REBUILD_STATE_BOOL_FALSE) {
        node_scale = 360.0f;
    } else {
        node_scale = config->scale_6C;
    }
    owner->node_count_22C = config->count_7C;
    if (owner->node_count_22C != 0) {
        owner->nodes_25C = GUEST(arena_allocate_counted_list0(1, owner->node_count_22C * 0x18));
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
        ((s16 (*)(void *, s32, s32))pair_table_second_word)(HOST(data->path_2C), data->cursor_state_BC, data->resource_28);
    if (data->resource_28 >= 1) {
        data->flags_00 |= 4;
    }

    data->field_5A = 0;
    data->field_58 = 0;
    data->owner_resource_5C = owner->resource_100;
    data->field_4A = 0;
    config = EMITTER_REBUILD_STATE_CONFIG(owner);
    data->alpha_3C = 0.003921569f * (f32)alpha;
    data->owner_field_84 = owner->field_2C;
    if (config->color_50 == 3) {
        data->mode_4C = 1;
    } else {
        data->mode_4C = 0;
    }
    enable_randomized_angle = 0;
    if (EMITTER_REBUILD_STATE_CONFIG(owner)->field_4C == 0 ||
        (EMITTER_REBUILD_STATE_CONFIG(owner)->field_4C != 0 &&
         owner->field_E4 == 0)) {
        enable_randomized_angle = 1;
    }
    if (enable_randomized_angle != 0) {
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

    owner->short_202 = config->short_BC;
    base_value = (s16)config->field_A4;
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
    owner->table_264 = GUEST(((void * (*)(s32))slot_list_allocate)(angle));
    owner->chosen_236 = angle;
}

/* --- 0x800BF7AC: free an emitter's two entry lists --- */

/*
 * emitter_free_two_lists: free an emitter's two entry lists.
 *
 * Game: frees the blocks the records at +0x25C and +0x260 point at.
 * In: the emitter.
 * Out: none.
 * Side effects: frees.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void emitter_free_two_lists(FieldActor *owner) {
    EmitterFreeTwoListsResource *first = ((EmitterFreeTwoListsResource *)skies_host_address(owner->slots_25C));
    EmitterFreeTwoListsResource *second = ((EmitterFreeTwoListsResource *)skies_host_address(owner->parent_payload_260));

    if (first != 0 && first->nested_00 != 0) {
        arena_free_list0(first->nested_00);
    }
    if (second != 0 && second->nested_00 != 0) {
        arena_free_list0(second->nested_00);
    }
}

/* --- 0x800BF800: lay out a ring emitter's entries --- */

/*
 * ring_emitter_entries_init: lay out a ring emitter's entries.
 *
 * Game: gives every entry but the first a random phase and, in mode 0, places the entries evenly
 *   round a circle of the settings' radius.
 * In: the emitter.
 * Out: none.
 * Side effects: writes the entries; draws random numbers.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void ring_emitter_entries_init(FieldActor *object)
{
    s32 mode;
    RingEmitterEntriesInitEntry *entry;
    s32 i;
    RingEmitterEntriesInitFrame *frame;
    RingEmitterEntriesInitEntry *entries;
    s32 angle;
    s16 spread;
    u32 depth;
    f32 scale;
    f32 step;

    frame = ((RingEmitterEntriesInitFrame *)skies_host_address(((RingEmitterEntriesInitLink *)skies_host_address(object->input))->frame_10));
    depth = frame->depth_D8;
    object->delay = depth != 0 ? depth : -1;
    i = 0;
    angle = 0;
    entries = ((RingEmitterEntriesInitEntry *)skies_host_address(object->slots_25C));
    scale = frame->scale_68;
    mode = frame->mode_80;
    spread = object->blend_202;
    entry = entries;
    if (entries != 0) {
        step = entries->span_14 / (f32)object->slot_count_22C;
    }
    for (; i < object->slot_count_22C; i++, entry++) {
        if (i == 0) {
            entry->phase_10 = 0;
        } else {
            entry->phase_10 = (s32)((f32)spread * (3.0517578e-5f * (f32)((s32 (*)(void))game_rand)()));
        }
        if (mode == 0) {
            point_on_horizontal_circle(&entry->position_00, &ring_emitter_circle_centre, scale, angle);
            entry->angle_0C = (s32)(182.04445f * (f32)angle);
            angle = (s32)((f32)angle + step);
        }
    }
}

/* --- 0x800BF9A0: task step of a burst emitter that spawns child_particle_task particle children --- */

#define BURST_EMITTER_TASK_RESOURCE(owner) ((PutmodelExTaskData100 *)HOST((owner)->resource_100))

#define BURST_EMITTER_TASK_SETTINGS(owner) ((BurstEmitterTaskSettings *)HOST(((BurstEmitterTaskGroup *)HOST((owner)->group_1c8))->settings_10))

#define BURST_EMITTER_TASK_EXTERNAL(owner) ((ExternalTask *)HOST((owner)->external_task_264))

#define PAYLOAD(owner) ((ParentPayload *)HOST((owner)->parent_payload_260))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the actors (0x270-byte payloads) keep their retail
 * layout, so their texture list (+0x100), field record (+0x1C8), script state (+0x1D8)
 * and per-kind slots (+0x25C entry table, +0x260 runtime state / a child's particle
 * state, +0x264 child slot list) hold guest addresses (guest.h), read through HOST()
 * and stored with GUEST(); so does the record's parameter list (+0x10, model_data.h).
 * The decomp's 8-byte pointers moved every member after +0x100; they are back at their
 * retail offsets. The script state keeps its retail 0x320 layout, so the callbacks
 * installed in its slot 0 (+0x260) and slot-47 hook (+0x31C) are the guest addresses
 * of effect_callback0_empty and particle_emitter_callback13. A texture list is {entries, count} in retail words,
 * so the word tested at entry +0x08 is 32-bit. The 0x108-byte runtime state keeps its
 * retail layout (see emitter_rebuild_state); this view has no pointer members, and the 0x80-byte
 * child template is copied by value at its retail size. The entry table and the slot
 * list keep the decomp's views. The task header is the host SkiesTask (task.h): the
 * 8-byte link (retail +0x0C) sits at host +0x10..+0x18, so the decomp's `u8 pad_10[8]`
 * after it put the flags at host +0x20; without the pad the flags, state and kind stay
 * at +0x18..+0x1B, the depth at +0x20 and the owner in slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0 waits in state 4 for input frame 0x37, then creates the script state and
 * callbacks, binds the texture list, builds the runtime state (emitter_rebuild_state), picks the
 * depth from the input mode and falls into state 1 (pending start: state 2). State 1
 * runs the script, refreshing the shared matrix while children live, and starts a
 * burst (state 2) when the script agrees. State 2 restarts the burst when pending,
 * counts the delay down, and for every entry whose countdown expires reuses or spawns
 * a child task, gives it a 0x80-byte copy of the child template with randomised
 * speeds, a direction and a start position on the ring. States 3/0xFF release
 * everything and free the task (route_task_release). Every pass ends in effect_particles_run(link).
 */

void burst_emitter_task(BurstEmitterTaskTask *task)
{
    BurstEmitterTaskSettings *settings;
    BurstEmitterTaskOwner *owner;
    ParentPayload *payload;
    s32 ready;

    owner = task->owner_24;
    settings = BURST_EMITTER_TASK_SETTINGS(owner);
    if ((task->flags_18 & 0x20) != 0 || (task->flags_18 & 0x40) != 0)
        task->state_19 = 0xff;
    if (main_mode_states[MAIN_MODE_FIELD] == 0xf)
        task->state_19 = 0xff;

    switch (task->state_19) {
    case 0: {
        s32 mode;
        Vec3f temp;

        task->priority_1b = 0xfa;
        owner->marker_26c = 1;
        if (BURST_EMITTER_TASK_SETTINGS(owner)->frame_00 < 0x37) {
            task->state_19 = 4;
            break;
        }
        actor_script_state_create(task);
        if (owner->record_task_1d8 != 0) {
            RecordTask *record_task = (RecordTask *)HOST(owner->record_task_1d8);
            record_task->ready_1a0 = 0;
            record_task->callback_260 = GUEST((void *)effect_callback0_empty);
            record_task->callback_31c = GUEST((void *)particle_emitter_callback13);
        }
        effect_attach_apply_if_fixed(owner);
        effect_motion_start(owner, 0, 1.0f);
        effect_chunk_select(owner, 1);
        owner->resource_100 = GUEST(((PutmodelExTaskData100 * (*)(BurstEmitterTaskOwner *))object_texture_list)(owner));
        if (owner->resource_100 != 0 && texture_cache_register_list(BURST_EMITTER_TASK_RESOURCE(owner)) == -1)
            debug_print_compiled_out(burst_emitter_message);
        payload = arena_allocate_counted_list0(1, 0x108);
        emitter_rebuild_state(owner, payload);
        owner->parent_payload_260 = GUEST(payload);
        mode = (s32)BURST_EMITTER_TASK_SETTINGS(owner)->frame_00 > 3 ? BURST_EMITTER_TASK_SETTINGS(owner)->mode_10 : 0;
        if (mode == 0) {
            f32 maximum;
            render_matrix_transform_point(0, &owner->position_38, &temp);
            maximum = -32.0f;
            task->field_20 = -100.0f + temp.z;
            if (task->field_20 > maximum)
                task->field_20 = maximum;
        } else if (mode == 0xff) {
            task->field_20 = -16.0f;
        } else if (mode >= 0x100) {
            task->field_20 = -240.0f - (f32)(mode - 0x100);
        } else if (mode > 0) {
            task->field_20 = -200.0f;
        }
        if (settings->active_mode_48 != 0) {
            task->owner_24->pending_1fa = 1;
            task->state_19 = 2;
        } else {
            task->owner_24->active_1fb = 1;
            task->state_19 = 1;
        }
    }
    case 1:
        if (owner->external_task_264 != 0) {
            if (BURST_EMITTER_TASK_EXTERNAL(owner)->active_count_04 != 0) {
                payload = PAYLOAD(owner);
                task->state_19 = 2;
                ready = script_actor_step(owner);
                effect_emitter_pose_resolve(owner, (u8 *)payload + 0xc0);
                task->state_19 = 1;
                if ((payload->flags_00 & 2) != 0) {
                    owner->auxiliary_1fe = 0;
                    render_texture_select_list(BURST_EMITTER_TASK_RESOURCE(owner));
                    draw_context_push(payload->object_60);
                }
            } else if (!frame_is_blocked()) {
                ready = script_actor_step(owner);
            }
        } else if (!frame_is_blocked()) {
            ready = script_actor_step(owner);
        }
        if (!frame_is_blocked() && ready != 0 && settings->active_mode_48 != 0 && actor_poll_sync_record(owner) == 1) {
            task->owner_24->pending_1fa = 1;
            task->state_19 = 2;
        }
        break;
    case 2: {
        RecordTask *record_task;
        Slot *slots;
        Slot *slot;
        BurstEmitterTaskTask *child;
        ChildPayload *child_payload;
        ParentPayload *payload;
        s32 countdown_range;
        s32 index;
        s32 direction_mode;
        f32 spread;

        payload = PAYLOAD(owner);
        record_task = (RecordTask *)HOST(owner->record_task_1d8);
        if (owner->pending_1fa != 0) {
            s32 position_mode = (s32)(f32)__fabs((f32)settings->position_mode_44);
            if (position_mode == 1) {
                effect_attach_record_apply(owner, &settings->position_24);
            } else if (position_mode == 0) {
                record_task->id_178 = 0;
            }
            if (owner->external_task_264 != 0 && BURST_EMITTER_TASK_EXTERNAL(owner)->active_count_04 != 0)
                slot_list_release_children(BURST_EMITTER_TASK_EXTERNAL(owner), owner->selector_236);
            owner->field_1ec = 0;
            ring_emitter_entries_init(owner);
            owner->pending_1fa = 0;
            slots = (Slot *)HOST(owner->slots_25c);
        } else {
            slots = (Slot *)HOST(owner->slots_25c);
        }
        if (frame_is_blocked())
            attached_actor_pose(owner);
        else
            script_actor_step(owner);
        effect_emitter_pose_resolve(owner, (u8 *)payload + 0xc0);
        {
            f32 scale = payload->position_scale_24 - 1.0f;
            owner->derived_position_5c.x = owner->source_position_50.x * scale;
            owner->derived_position_5c.y = owner->source_position_50.y * scale;
            owner->derived_position_5c.z = owner->source_position_50.z * scale;
        }
        if (owner->delay_1fc > 0) {
            owner->delay_1fc--;
        } else if (owner->delay_1fc == 0) {
            task->state_19 = 1;
            if ((payload->flags_00 & 2) != 0) {
                owner->auxiliary_1fe = 0;
                render_texture_select_list(BURST_EMITTER_TASK_RESOURCE(owner));
                draw_context_push(payload->object_60);
            }
            break;
        }
        {
            s32 countdown_min = (s32)settings->countdown_min_b8;
            s32 countdown_max = (s32)settings->countdown_max_b4;

            slot = slots;
            index = 0;
            direction_mode = settings->direction_mode_80;
            countdown_range = (s32)((u32)countdown_max - (u32)countdown_min);
            if (countdown_range < 0)
                countdown_range = 0;
            spread = settings->spread_68;
        }
        for (; index < owner->slot_count_22c; index++, slot++) {
            if (slot->countdown_10 == 0) {
            child = 0;
            if (BURST_EMITTER_TASK_EXTERNAL(owner)->active_count_04 >= owner->selector_236 - 1)
                child = slot_list_find_finished(BURST_EMITTER_TASK_EXTERNAL(owner), owner->selector_236);
            if (child != 0) {
                child->state_19 = 6;
            } else {
                s32 child_index;
                BurstEmitterTaskTask **child_slot;

                child = effect_child_spawn(task, child_particle_task, owner->id_178, (BurstEmitterTaskGroup *)HOST(owner->group_1c8));
                child_slot = BURST_EMITTER_TASK_EXTERNAL(owner)->tasks_00;
                for (child_index = 0; child_index < owner->selector_236; child_slot++, child_index++) {
                    if (*child_slot == 0) {
                        child->owner_24->child_index_238 = child_index;
                        *child_slot = child;
                        BURST_EMITTER_TASK_EXTERNAL(owner)->active_count_04++;
                        break;
                    }
                }
                if (child_index == owner->selector_236)
                    child->state_19 = 0xff;
            }
            child->owner_24->parent_payload_260 = GUEST(arena_allocate_counted_list0(1, 0x80));
            child_payload = (ChildPayload *)PAYLOAD(child->owner_24);
            *child_payload = payload->child_template_88;
            child_payload->field_24 += payload->random_24_range_04 * (0.000030517578f * (f32)(s32)game_rand());
            child_payload->field_28 += payload->random_28_range_08 * (0.000030517578f * (f32)(s32)game_rand());
            child_payload = (ChildPayload *)PAYLOAD(child->owner_24);
            if (spread) {
                if (direction_mode != 0) {
                    f32 angle = slots->random_14 * (0.000030517578f * (f32)(s32)game_rand());
                    point_on_horizontal_circle(&slot->position_00, &burst_emitter_circle_centre, spread, (s32)angle);
                    child_payload->direction_10 = (s32)(182.04445f * (-angle - 90.0f));
                } else {
                    child_payload->direction_10 = (s32)(0xFFFFC000u - (u32)slot->angle_0c);
                }
                child->owner_24->position_38 = slot->position_00;
                point_push_from_centre(&child->owner_24->position_38, (Vec3f *)&burst_emitter_circle_centre, 1,
                            owner->scale_258 * (0.000030517578f * (f32)(s32)game_rand()));
            } else {
                if (direction_mode == 0)
                    child_payload->direction_10 = (s32)(0xFFFFC000u - (u32)slot->angle_0c);
                child->owner_24->position_38 = burst_emitter_circle_centre;
            }
            slot->countdown_10 =
                (s16)settings->countdown_min_b8 + (s32)((f32)countdown_range * (0.000030517578f * (f32)(s32)game_rand()));
            if (slot->countdown_10 == 0)
                slot->countdown_10 = 1;
            } else {
                slot->countdown_10 = (s32)((u32)slot->countdown_10 - 1);
            }
        }
        if ((payload->flags_00 & 2) != 0) {
            owner->auxiliary_1fe = 0;
            render_texture_select_list(BURST_EMITTER_TASK_RESOURCE(owner));
            draw_context_push(payload->object_60);
        }
        break;
    }
    case 3:
    case 0xff: {
        Slot *slots;
        ParentPayload *parent_payload;

        actor_script_state_free(owner);
        slot_list_free(BURST_EMITTER_TASK_EXTERNAL(owner), owner->selector_236);
        if (owner->resource_100 != 0 && ((PutmodelExTaskData100Inner *)HOST(BURST_EMITTER_TASK_RESOURCE(owner)->inner_00))->field_08 != 0)
            texture_cache_release_list(BURST_EMITTER_TASK_RESOURCE(owner), 0);
        slots = (Slot *)HOST(owner->slots_25c);
        parent_payload = PAYLOAD(owner);
        if (slots != 0)
            release_allocation(slots);
        if (parent_payload != 0)
            release_allocation(parent_payload);
        owner->external_task_264 = 0;
        owner->parent_payload_260 = 0;
        owner->slots_25c = 0;
        route_task_release(task);
        break;
    }
    case 4:
        if (BURST_EMITTER_TASK_SETTINGS(owner)->frame_00 >= 0x37)
            task->state_19 = 0;
        break;
    case 5:
    default:
        break;
    }
    effect_particles_run(task->list_0c);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800C0368: current position on a numbered light's key track --- */

#define ROUTE_KEY(route, index) field_script_state.routes_102C[route].keys_00[index]

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

static inline s32 light_track_position_now_next_key(s32 key, s32 count)
{
    if (key == count - 1) {
        return 1;
    }
    return (key + 1) % count;
}

/*
 * light_track_position_now: current position on a numbered light's key track.
 *
 * Game: finds the key the track's remaining time falls in and interpolates the position (and the
 *   two extra floats) to the next key.
 * In: track, output position, output extras or 0.
 * Out: none.
 * Side effects: writes the outputs.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void light_track_position_now(s32 route, f32 *position, f32 *extra)
{
    s32 count;
    s32 key;
    u32 remaining;
    s32 next;
    f32 t;

    remaining = field_script_state.remaining_CA0[route];
    for (key = 0; key < field_script_state.key_counts_C8A[route]; key++) {
        if (remaining <= ROUTE_KEY(route, key).duration_18) {
            break;
        }
        remaining -= ROUTE_KEY(route, key).duration_18;
    }
    count = field_script_state.key_counts_C8A[route];
    if (key == count) {
        key = 1;
    }
    next = light_track_position_now_next_key(key, count);
    t = (f32)(s32)remaining / (f32)ROUTE_KEY(route, key).duration_18;
    position[0] = t * (ROUTE_KEY(route, next).x_00 - ROUTE_KEY(route, key).x_00) + ROUTE_KEY(route, key).x_00;
    position[1] = t * (ROUTE_KEY(route, next).y_04 - ROUTE_KEY(route, key).y_04) + ROUTE_KEY(route, key).y_04;
    position[2] = t * (ROUTE_KEY(route, next).z_08 - ROUTE_KEY(route, key).z_08) + ROUTE_KEY(route, key).z_08;
    if (extra != 0) {
        extra[0] = t * (ROUTE_KEY(route, next).u_1C - ROUTE_KEY(route, key).u_1C) + ROUTE_KEY(route, key).u_1C;
        extra[1] = t * (ROUTE_KEY(route, next).v_20 - ROUTE_KEY(route, key).v_20) + ROUTE_KEY(route, key).v_20;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800C04D8: build a light key track from an effect's parameters --- */

#define KEY_AT(parameters, i) \
    ((KeyInput *)&(parameters)->words[KEY_FIRST_WORD + (i) * KEY_WORDS])

/* One input keyframe: nine 32-bit words of the parameter block. */

/* Effect parameter block, addressed as named header fields or as raw words. */

/*
 * light_track_resource_build: build a light key track from an effect's parameters.
 *
 * Game: allocates a 0x1E0-byte record with up to eight keys of position, colour, duration and two
 *   extras; the first key is the light's current state. Kind 0 is the light colour, 1 the
 *   directional light, 5 the point light, 2 to 4 the numbered lights.
 * In: the effect object.
 * Out: none.
 * Side effects: allocates; stores the record at +0x25C.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void light_track_resource_build(LightTrackResourceBuildOwner *owner) {
    s32 count;
    LightTrackResourceBuildParameters *parameters;
    u32 total;
    LightTrackResourceBuildResource *resource;

    total = 0;
    parameters = &((FullParameters *)skies_host_address(((LightTrackResourceBuildContext *)skies_host_address(owner->context))->parameters))->body;
    count = parameters->header.count;
    resource = arena_allocate_counted_list0(1, sizeof(LightTrackResourceBuildResource));
    if (resource == 0) {
        debug_print_compiled_out(light_track_resource_build_message);
    }
    if (count <= 0) {
        count = -count;
        resource->reverse = 1;
    } else {
        resource->reverse = 0;
    }
    if (count > KEY_MAX) {
        count = KEY_MAX;
    }
    resource->kind = parameters->header.kind > 5 ? 0 : parameters->header.kind;
    resource->count = count;
    resource->unknown_03 = 0;

    switch (resource->kind) {
    case 0: {
        s32 i;
        KeyInput *key;

        resource->count++;
        resource->angles[0].x = unit_float_to_alpha(scene_lights[7].rotation.x);
        resource->angles[0].y = unit_float_to_alpha(scene_lights[7].rotation.y);
        resource->angles[0].z = unit_float_to_alpha(scene_lights[7].rotation.z);
        for (i = 0; i < resource->count - 1; i++) {
            key = KEY_AT(parameters, i);
            resource->angles[i + 1].x = key->angle0;
            resource->angles[i + 1].y = key->angle1;
            resource->angles[i + 1].z = key->angle2;
            resource->durations[i] = key->duration;
            if (resource->durations[i] == 0) {
                resource->durations[i] = 1;
            }
            total += resource->durations[i];
        }
        break;
    }
    case 1: {
        s32 i;
        KeyInput *key;

        resource->count++;
        resource->positions[0].x = scene_lights[8].position.x;
        resource->positions[0].y = scene_lights[8].position.y;
        resource->positions[0].z = scene_lights[8].position.z;
        resource->angles[0].x = unit_float_to_alpha(scene_lights[8].rotation.x);
        resource->angles[0].y = unit_float_to_alpha(scene_lights[8].rotation.y);
        resource->angles[0].z = unit_float_to_alpha(scene_lights[8].rotation.z);
        for (i = 0; i < resource->count - 1; i++) {
            key = KEY_AT(parameters, i);
            resource->positions[i + 1].x = key->position.x;
            resource->positions[i + 1].y = key->position.y;
            resource->positions[i + 1].z = key->position.z;
            resource->angles[i + 1].x = key->angle0;
            resource->angles[i + 1].y = key->angle1;
            resource->angles[i + 1].z = key->angle2;
            resource->durations[i] = key->duration;
            if (resource->durations[i] == 0) {
                resource->durations[i] = 1;
            }
            total += resource->durations[i];
        }
        break;
    }
    case 5: {
        s32 i;
        KeyInput *key;

        resource->count++;
        resource->positions[0].x = scene_lights[1].position.x;
        resource->positions[0].y = scene_lights[1].position.y;
        resource->positions[0].z = scene_lights[1].position.z;
        resource->angles[0].x = unit_float_to_alpha(scene_lights[1].rotation.x);
        resource->angles[0].y = unit_float_to_alpha(scene_lights[1].rotation.y);
        resource->angles[0].z = unit_float_to_alpha(scene_lights[1].rotation.z);
        resource->extra0[0] = scene_lights[1].extra0;
        resource->extra1[0] = scene_lights[1].extra1;
        for (i = 0; i < resource->count - 1; i++) {
            key = KEY_AT(parameters, i);
            resource->positions[i + 1].x = key->position.x;
            resource->positions[i + 1].y = key->position.y;
            resource->positions[i + 1].z = key->position.z;
            resource->angles[i + 1].x = key->angle0;
            resource->angles[i + 1].y = key->angle1;
            resource->angles[i + 1].z = key->angle2;
            resource->durations[i] = key->duration;
            if (resource->durations[i] == 0) {
                resource->durations[i] = 1;
            }
            resource->extra0[i + 1] = key->extra0;
            resource->extra1[i + 1] = key->extra1;
            total += resource->durations[i];
        }
        break;
    }
    default: {
        s32 i;
        s32 selector;
        KeyInput *key;

        resource->count++;
        selector = resource->kind - 2;
        resource->positions[0].x = scene_lights[9 + selector].position.x;
        resource->positions[0].y = scene_lights[9 + selector].position.y;
        resource->positions[0].z = scene_lights[9 + selector].position.z;
        resource->angles[0].x = unit_float_to_alpha(scene_lights[9 + selector].rotation.x);
        resource->angles[0].y = unit_float_to_alpha(scene_lights[9 + selector].rotation.y);
        resource->angles[0].z = unit_float_to_alpha(scene_lights[9 + selector].rotation.z);
        resource->extra0[0] = scene_lights[9 + selector].extra0;
        resource->extra1[0] = scene_lights[9 + selector].extra1;
        for (i = 0; i < resource->count - 1; i++) {
            key = KEY_AT(parameters, i);
            resource->positions[i + 1].x = key->position.x;
            resource->positions[i + 1].y = key->position.y;
            resource->positions[i + 1].z = key->position.z;
            resource->angles[i + 1].x = key->angle0;
            resource->angles[i + 1].y = key->angle1;
            resource->angles[i + 1].z = key->angle2;
            resource->durations[i] = key->duration;
            if (resource->durations[i] == 0) {
                resource->durations[i] = 1;
            }
            resource->extra0[i + 1] = key->extra0;
            resource->extra1[i + 1] = key->extra1;
            total += resource->durations[i];
        }
        break;
    }
    }

    resource->durations[resource->count - 1] = resource->durations[0];
    if (parameters->header.loop != 0 || resource->kind <= 1 || resource->kind >= 5) {
        total += resource->durations[0];
    }
    resource->total = total;
    owner->resource = skies_guest_address(resource);
}

/* --- 0x800C09E4: restart an effect object's keyframe track --- */

/*
 * Departure from the decomp: the object (a 0x270-byte actor payload) keeps its retail layout, so its context
 * record slot (+0x1C8) and its track slot (+0x25C) hold guest addresses (guest.h),
 * read through HOST(); the context record's parameter list (+0x10) is a guest address
 * too. The list's words +0x38..+0x40 and the object's +0xC0/+0xC4/+0xC8, which the
 * decomp declares `void *` but only copies or clears, are u32 (the offset rotation).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Clears the track state (+0x1FA..+0x1FC), frees the old track, rebuilds it
 * (light_track_resource_build), sets the timing (effect_motion_start with the list's +0x68), and copies the
 * list's offset position and rotation into the object when +0x44 is 1 (attached,
 * +0x16C = 1), else clears them.
 */

void effect_keyframe_track_restart(EffectKeyframeTrackRestartOwner *owner) {
    EffectKeyframeTrackRestartSettings *settings =
        (EffectKeyframeTrackRestartSettings *)HOST(((BurstEmitterTaskGroup *)HOST(owner->context_1c8))->settings_10);

    owner->field_1fa = 0;
    owner->field_1fb = 0;
    owner->field_1fc = 0;

    if (owner->resource_25c != 0) {
        if (owner->resource_25c != 0) {
            arena_free_list0(HOST(owner->resource_25c));
        }
        owner->resource_25c = 0;
    }

    light_track_resource_build(owner);
    effect_motion_start(owner, 0, settings->value_68);

    if (settings->value_44 == 1) {
        owner->field_b4 = settings->value_2c;
        owner->field_b8 = settings->value_30;
        owner->field_bc = settings->value_34;
        owner->field_c0 = settings->value_38;
        owner->field_c4 = settings->value_3c;
        owner->field_c8 = settings->value_40;
        owner->field_16c = 1;
    } else {
        owner->field_bc = 0.0f;
        owner->field_b8 = 0.0f;
        owner->field_b4 = 0.0f;
        owner->field_c8 = 0;
        owner->field_c4 = 0;
        owner->field_c0 = 0;
        owner->field_16c = 0;
    }
}

/* --- 0x800C0ACC: task of an effect that animates a scene light --- */

/*
 * light_track_effect_task: task of an effect that animates a scene light.
 *
 * Game: when triggered copies its key track into the script's light tracks (field_script_state +0xCCC)
 *   and marks the track active, so script_light_tracks_step plays it; follows its attach point or
 *   a path for the light's position; when the track ends loops or restores the light.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void light_track_effect_task(RouteTask *task)
{
    Mtx path_matrix;
    Mtx route_matrix;
    Vec3f current;
    Vec3f next;
    Vec3f path_origin;
    Vec3f route_position;
    Vec3f route_origin;
    Vec3f position;
    f32 extra[2];
    RouteOwner *owner;
    s32 is_route;
    s32 count;
    RouteSettings *settings;
    RouteConstants *constants;
    RouteResource *resource;
    s32 slot;
    s32 route;
    s32 i;
    f32 scale;
    Attached *attached;

    owner = task->owner_24;
    constants = &(*(RouteConstants *)&effect_children_vector_constants);
    is_route = 0;
    settings = &((RouteParameters *)skies_host_address(((RouteContext *)skies_host_address(owner->context_1C8))->parameters_10))->settings_04;
    if (task->flags_18 & 0x20) {
        task->state_19 = 0xFF;
    }

    switch (task->state_19) {
    case 0:
        task->field_1B = 0xFA;
        owner->field_26C = 1;
        if (((RouteParameters *)skies_host_address(((RouteContext *)skies_host_address(owner->context_1C8))->parameters_10))->version_00 < 27) {
            task->state_19 = 4;
            break;
        }
        actor_script_state_create(task);
        attached = ((Attached *)skies_host_address(owner->attached_1D8));
        if (attached != 0) {
            attached->field_1A0 = 0;
            attached->callback_260 = skies_guest_address(effect_callback0_empty);
            attached->callback_31C = skies_guest_address(particle_emitter_callback13);
        }
        effect_attach_apply_if_fixed(owner);
        if (settings->start_active_44 == 1) {
            task->owner_24->start_1FA = 1;
            task->state_19 = 2;
        } else {
            task->state_19 = 1;
        }
    case 1:
        if (owner->stop_1FB == 1) {
            resource = ((RouteResource *)skies_host_address(owner->resource_25C));
            if (resource != 0) {
                switch (resource->kind_00) {
                case 0:
                    (*(RouteRuntime *)&field_script_state).active_C68[1] = 0;
                    if (resource->active_04 != 0) {
                        scene_light_set_colour(1, (*(RouteRuntime *)&field_script_state).keys_CCC[1][0].ax, (*(RouteRuntime *)&field_script_state).keys_CCC[1][0].ay,
                                    (*(RouteRuntime *)&field_script_state).keys_CCC[1][0].az);
                    }
                    break;
                case 1:
                    (*(RouteRuntime *)&field_script_state).active_C68[2] = 0;
                    if (resource->active_04 != 0) {
                        scene_light_set_directional(1, (*(RouteRuntime *)&field_script_state).keys_CCC[2][0].x, (*(RouteRuntime *)&field_script_state).keys_CCC[2][0].y,
                                    (*(RouteRuntime *)&field_script_state).keys_CCC[2][0].z, (*(RouteRuntime *)&field_script_state).keys_CCC[2][0].ax,
                                    (*(RouteRuntime *)&field_script_state).keys_CCC[2][0].ay, (*(RouteRuntime *)&field_script_state).keys_CCC[2][0].az);
                    }
                    break;
                case 5:
                    (*(RouteRuntime *)&field_script_state).active_C68[0] = 0;
                    if (resource->active_04 != 0) {
                        scene_light_set_point(1, (*(RouteRuntime *)&field_script_state).keys_CCC[0][0].x, (*(RouteRuntime *)&field_script_state).keys_CCC[0][0].y,
                                    (*(RouteRuntime *)&field_script_state).keys_CCC[0][0].z, (*(RouteRuntime *)&field_script_state).keys_CCC[0][0].u,
                                    (*(RouteRuntime *)&field_script_state).keys_CCC[0][0].v, (*(RouteRuntime *)&field_script_state).keys_CCC[0][0].ax,
                                    (*(RouteRuntime *)&field_script_state).keys_CCC[0][0].ay, (*(RouteRuntime *)&field_script_state).keys_CCC[0][0].az);
                    }
                    break;
                default:
                    (*(RouteRuntime *)&field_script_state).active_C68[resource->kind_00 + 2] = 0;
                    scene_light_set_numbered(resource->kind_00 - 1, 0, (*(SelectorBank *)&scene_lights).saved_168[resource->kind_00 - 2U].x0,
                                (*(SelectorBank *)&scene_lights).saved_168[resource->kind_00 - 2U].y0,
                                (*(SelectorBank *)&scene_lights).saved_168[resource->kind_00 - 2U].z0,
                                (*(SelectorBank *)&scene_lights).saved_168[resource->kind_00 - 2U].x1,
                                (*(SelectorBank *)&scene_lights).saved_168[resource->kind_00 - 2U].y1,
                                (*(SelectorBank *)&scene_lights).saved_168[resource->kind_00 - 2U].z1,
                                (*(SelectorBank *)&scene_lights).saved_168[resource->kind_00 - 2U].x2,
                                (*(SelectorBank *)&scene_lights).saved_168[resource->kind_00 - 2U].y2);
                    break;
                }
            }
            owner->stop_1FB = 0;
        }
        if (script_actor_step(owner) == 0 || actor_poll_sync_record(owner) != 1) {
            break;
        }
        task->owner_24->start_1FA = 1;
        task->state_19 = 2;
    case 2:
        effect_attach_update(owner, ((Attached *)skies_host_address(owner->attached_1D8)));
        if (script_actor_step(owner) != 0 && actor_poll_sync_record(owner) == 2) {
            task->owner_24->stop_1FB = 1;
            task->state_19 = 1;
            break;
        }
        effect_object_resolve_placement(owner);
        if (owner->start_1FA == 1) {
            effect_keyframe_track_restart(owner);
            resource = ((RouteResource *)skies_host_address(owner->resource_25C));
            switch (resource->kind_00) {
            case 0:
                count = (*(RouteRuntime *)&field_script_state).counts_C84[1] = resource->count_02;
                (*(RouteRuntime *)&field_script_state).remaining_C94[1] = 0;
                (*(RouteRuntime *)&field_script_state).keys_CCC[1][0].ax = alpha_to_unit_float(resource->angles_1bc[0].x);
                (*(RouteRuntime *)&field_script_state).keys_CCC[1][0].ay = alpha_to_unit_float(resource->angles_1bc[0].y);
                (*(RouteRuntime *)&field_script_state).keys_CCC[1][0].az = alpha_to_unit_float(resource->angles_1bc[0].z);
                for (i = 0; i < count - 1; i++) {
                    (*(RouteRuntime *)&field_script_state).keys_CCC[1][i + 1].ax = alpha_to_unit_float(resource->angles_1bc[i + 1].x);
                    (*(RouteRuntime *)&field_script_state).keys_CCC[1][i + 1].ay = alpha_to_unit_float(resource->angles_1bc[i + 1].y);
                    (*(RouteRuntime *)&field_script_state).keys_CCC[1][i + 1].az = alpha_to_unit_float(resource->angles_1bc[i + 1].z);
                    (*(RouteRuntime *)&field_script_state).keys_CCC[1][i].duration_18 = resource->durations_08[i];
                }
                (*(RouteRuntime *)&field_script_state).keys_CCC[1][count - 1].duration_18 = resource->durations_08[0];
                (*(RouteRuntime *)&field_script_state).end_CB0[1] = resource->total_2c;
                if (count == 2) {
                    (*(RouteRuntime *)&field_script_state).active_C68[1] = 0;
                    scene_light_set_colour(1, (*(RouteRuntime *)&field_script_state).keys_CCC[1][1].ax, (*(RouteRuntime *)&field_script_state).keys_CCC[1][1].ay,
                                (*(RouteRuntime *)&field_script_state).keys_CCC[1][1].az);
                } else {
                    (*(RouteRuntime *)&field_script_state).active_C68[1] = 1;
                }
                owner->timer_1FC = resource->total_2c - resource->durations_08[0] + 1;
                break;
            case 1:
                count = (*(RouteRuntime *)&field_script_state).counts_C84[2] = resource->count_02;
                (*(RouteRuntime *)&field_script_state).remaining_C94[2] = 0;
                (*(RouteRuntime *)&field_script_state).keys_CCC[2][0].ax = alpha_to_unit_float(resource->angles_1bc[0].x);
                (*(RouteRuntime *)&field_script_state).keys_CCC[2][0].ay = alpha_to_unit_float(resource->angles_1bc[0].y);
                (*(RouteRuntime *)&field_script_state).keys_CCC[2][0].az = alpha_to_unit_float(resource->angles_1bc[0].z);
                (*(RouteRuntime *)&field_script_state).keys_CCC[2][0].x = resource->positions_30[0].x;
                (*(RouteRuntime *)&field_script_state).keys_CCC[2][0].y = resource->positions_30[0].y;
                (*(RouteRuntime *)&field_script_state).keys_CCC[2][0].z = resource->positions_30[0].z;
                for (i = 0; i < count - 1; i++) {
                    (*(RouteRuntime *)&field_script_state).keys_CCC[2][i + 1].ax = alpha_to_unit_float(resource->angles_1bc[i + 1].x);
                    (*(RouteRuntime *)&field_script_state).keys_CCC[2][i + 1].ay = alpha_to_unit_float(resource->angles_1bc[i + 1].y);
                    (*(RouteRuntime *)&field_script_state).keys_CCC[2][i + 1].az = alpha_to_unit_float(resource->angles_1bc[i + 1].z);
                    (*(RouteRuntime *)&field_script_state).keys_CCC[2][i + 1].x = resource->positions_30[i + 1].x;
                    (*(RouteRuntime *)&field_script_state).keys_CCC[2][i + 1].y = resource->positions_30[i + 1].y;
                    (*(RouteRuntime *)&field_script_state).keys_CCC[2][i + 1].z = resource->positions_30[i + 1].z;
                    (*(RouteRuntime *)&field_script_state).keys_CCC[2][i].duration_18 = resource->durations_08[i];
                }
                (*(RouteRuntime *)&field_script_state).keys_CCC[2][count - 1].duration_18 = resource->durations_08[0];
                (*(RouteRuntime *)&field_script_state).end_CB0[2] = resource->total_2c;
                if (count == 2) {
                    (*(RouteRuntime *)&field_script_state).active_C68[2] = 0;
                    scene_light_set_directional(1, (*(RouteRuntime *)&field_script_state).keys_CCC[2][1].x, (*(RouteRuntime *)&field_script_state).keys_CCC[2][1].y,
                                (*(RouteRuntime *)&field_script_state).keys_CCC[2][1].z, (*(RouteRuntime *)&field_script_state).keys_CCC[2][1].ax,
                                (*(RouteRuntime *)&field_script_state).keys_CCC[2][1].ay, (*(RouteRuntime *)&field_script_state).keys_CCC[2][1].az);
                } else {
                    (*(RouteRuntime *)&field_script_state).active_C68[2] = 1;
                }
                owner->timer_1FC = resource->total_2c - resource->durations_08[0] + 1;
                break;
            case 5:
                scale = settings->angle_scale_5C;
                if (0.0f == scale) {
                    scale = 1.0f;
                }
                count = (*(RouteRuntime *)&field_script_state).counts_C84[0] = resource->count_02;
                (*(RouteRuntime *)&field_script_state).remaining_C94[0] = 0;
                (*(RouteRuntime *)&field_script_state).keys_CCC[0][0].u = resource->u_174[0];
                (*(RouteRuntime *)&field_script_state).keys_CCC[0][0].v = resource->v_198[0];
                (*(RouteRuntime *)&field_script_state).keys_CCC[0][0].x = resource->positions_30[0].x;
                (*(RouteRuntime *)&field_script_state).keys_CCC[0][0].y = resource->positions_30[0].y;
                (*(RouteRuntime *)&field_script_state).keys_CCC[0][0].z = resource->positions_30[0].z;
                (*(RouteRuntime *)&field_script_state).keys_CCC[0][0].ax = scale * alpha_to_unit_float(resource->angles_1bc[0].x);
                (*(RouteRuntime *)&field_script_state).keys_CCC[0][0].ay = scale * alpha_to_unit_float(resource->angles_1bc[0].y);
                (*(RouteRuntime *)&field_script_state).keys_CCC[0][0].az = scale * alpha_to_unit_float(resource->angles_1bc[0].z);
                for (i = 0; i < count - 1; i++) {
                    (*(RouteRuntime *)&field_script_state).keys_CCC[0][i + 1].u = resource->u_174[i + 1];
                    (*(RouteRuntime *)&field_script_state).keys_CCC[0][i + 1].v = resource->v_198[i + 1];
                    (*(RouteRuntime *)&field_script_state).keys_CCC[0][i + 1].x = resource->positions_30[i + 1].x;
                    (*(RouteRuntime *)&field_script_state).keys_CCC[0][i + 1].y = resource->positions_30[i + 1].y;
                    (*(RouteRuntime *)&field_script_state).keys_CCC[0][i + 1].z = resource->positions_30[i + 1].z;
                    (*(RouteRuntime *)&field_script_state).keys_CCC[0][i + 1].ax = scale * alpha_to_unit_float(resource->angles_1bc[i + 1].x);
                    (*(RouteRuntime *)&field_script_state).keys_CCC[0][i + 1].ay = scale * alpha_to_unit_float(resource->angles_1bc[i + 1].y);
                    (*(RouteRuntime *)&field_script_state).keys_CCC[0][i + 1].az = scale * alpha_to_unit_float(resource->angles_1bc[i + 1].z);
                    (*(RouteRuntime *)&field_script_state).keys_CCC[0][i].duration_18 = resource->durations_08[i];
                }
                (*(RouteRuntime *)&field_script_state).keys_CCC[0][count - 1].duration_18 = resource->durations_08[0];
                (*(RouteRuntime *)&field_script_state).end_CB0[0] = resource->total_2c;
                if (count == 2) {
                    (*(RouteRuntime *)&field_script_state).active_C68[0] = 0;
                    scene_light_set_point(1, (*(RouteRuntime *)&field_script_state).keys_CCC[0][1].x, (*(RouteRuntime *)&field_script_state).keys_CCC[0][1].y,
                                (*(RouteRuntime *)&field_script_state).keys_CCC[0][1].z, (*(RouteRuntime *)&field_script_state).keys_CCC[0][1].u,
                                (*(RouteRuntime *)&field_script_state).keys_CCC[0][1].v, (*(RouteRuntime *)&field_script_state).keys_CCC[0][1].ax,
                                (*(RouteRuntime *)&field_script_state).keys_CCC[0][1].ay, (*(RouteRuntime *)&field_script_state).keys_CCC[0][1].az);
                } else {
                    (*(RouteRuntime *)&field_script_state).active_C68[0] = 1;
                }
                owner->timer_1FC = resource->total_2c - resource->durations_08[0];
                break;
            default:
                scale = settings->angle_scale_5C;
                if (0.0f == scale) {
                    scale = 1.0f;
                }
                route = resource->kind_00 - 1;
                count = (*(RouteRuntime *)&field_script_state).counts_C84[route + 3] = resource->count_02;
                (*(RouteRuntime *)&field_script_state).remaining_C94[route + 3] = 0;
                (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][0].u = resource->u_174[0];
                (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][0].v = resource->v_198[0];
                (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][0].x = resource->positions_30[0].x;
                (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][0].y = resource->positions_30[0].y;
                (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][0].z = resource->positions_30[0].z;
                (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][0].ax = scale * alpha_to_unit_float(resource->angles_1bc[0].x);
                (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][0].ay = scale * alpha_to_unit_float(resource->angles_1bc[0].y);
                (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][0].az = scale * alpha_to_unit_float(resource->angles_1bc[0].z);
                for (i = 0; i < count - 1; i++) {
                    (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][i + 1].u = resource->u_174[i + 1];
                    (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][i + 1].v = resource->v_198[i + 1];
                    (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][i + 1].x = resource->positions_30[i + 1].x;
                    (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][i + 1].y = resource->positions_30[i + 1].y;
                    (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][i + 1].z = resource->positions_30[i + 1].z;
                    (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][i + 1].ax = scale * alpha_to_unit_float(resource->angles_1bc[i + 1].x);
                    (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][i + 1].ay = scale * alpha_to_unit_float(resource->angles_1bc[i + 1].y);
                    (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][i + 1].az = scale * alpha_to_unit_float(resource->angles_1bc[i + 1].z);
                    (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][i].duration_18 = resource->durations_08[i];
                }
                (*(RouteRuntime *)&field_script_state).remaining_C94[route + 3] = resource->durations_08[0];
                (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][count - 1].duration_18 = resource->durations_08[0];
                (*(RouteRuntime *)&field_script_state).end_CB0[route + 3] = resource->total_2c;
                if (count == 2) {
                    (*(RouteRuntime *)&field_script_state).active_C68[route + 3] = 0;
                    scene_light_set_numbered(route, 1, (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][1].x,
                                (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][1].y, (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][1].z,
                                (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][1].u, (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][1].v,
                                (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][1].ax, (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][1].ay,
                                (*(RouteRuntime *)&field_script_state).keys_CCC[route + 3][1].az);
                } else {
                    (*(RouteRuntime *)&field_script_state).active_C68[route + 3] = 1;
                }
                owner->timer_1FC = resource->total_2c - resource->durations_08[0];
                break;
            }
            owner->start_1FA = 0;
        }

        resource = ((RouteResource *)skies_host_address(owner->resource_25C));
        switch (resource->kind_00) {
        case 0:
            slot = 1;
            break;
        case 1:
            slot = 2;
            break;
        case 5:
            slot = 0;
            break;
        default:
            slot = resource->kind_00 + 2;
            is_route = 1;
            break;
        }

        if (settings->has_value_54 == 1) {
            (*(RouteRuntime *)&field_script_state).enabled_14AC[slot] = 1;
            (*(RouteRuntime *)&field_script_state).values_14C8[slot] = settings->value_58;
        } else {
            (*(RouteRuntime *)&field_script_state).enabled_14AC[slot] = 0;
        }

        if (pose_link_active(owner) == 1) {
            (*(RouteRuntime *)&field_script_state).valid_14D0[slot] = 1;
            (*(RouteRuntime *)&field_script_state).positions_14EC[slot] = owner->origin_24C;
        } else {
            (*(RouteRuntime *)&field_script_state).valid_14D0[slot] = 0;
        }

        if (settings->use_path_60 == 1 && owner->path_E8 != 0) {
            path_origin = constants->origin_30;
            if (motion_drive_targets_from_path(((RoutePath *)skies_host_address(owner->path_E8)), &current, owner->frame_18C, &next) & 1) {
                if (pose_link_active(owner) == 1) {
                    ((void (*)(Mtx))render_matrix_set_identity)(path_matrix);
                    render_matrix_translate(path_matrix, owner->origin_24C.x, owner->origin_24C.y, owner->origin_24C.z);
                    render_matrix_rotate_zyx(path_matrix, owner->rotation_20C[0], owner->rotation_20C[1],
                                owner->rotation_20C[2]);
                    render_matrix_translate(path_matrix, current.x, current.y, current.z);
                    ((void (*)(Mtx, Vec3f *, Vec3f *))render_matrix_transform_point)(path_matrix, &path_origin, &current);
                }
                (*(RouteRuntime *)&field_script_state).valid_14D0[slot] = 1;
                (*(RouteRuntime *)&field_script_state).positions_14EC[slot] = current;
            }
            owner->frame_18C = owner->frame_18C + owner->frame_step_190;
            if (0.0f > owner->frame_step_190) {
                if (0.0f > owner->frame_18C) {
                    owner->frame_18C = (f32)((RoutePath *)skies_host_address(owner->path_E8))->count - 1.0f;
                }
            } else if (owner->frame_18C > (f32)((RoutePath *)skies_host_address(owner->path_E8))->count - 1.0f) {
                owner->frame_18C = 0.0f;
            }
        } else {
            route_origin = constants->origin_3C;
            if (pose_link_active(owner) == 1) {
                ((void (*)(Mtx))render_matrix_set_identity)(route_matrix);
                light_track_position_now(resource->kind_00 - 1, &route_position, 0);
                render_matrix_translate(route_matrix, owner->origin_24C.x, owner->origin_24C.y, owner->origin_24C.z);
                render_matrix_rotate_zyx(route_matrix, owner->rotation_20C[0], owner->rotation_20C[1],
                            owner->rotation_20C[2]);
                render_matrix_translate(route_matrix, route_position.x, route_position.y, route_position.z);
                ((void (*)(Mtx, Vec3f *, Vec3f *))render_matrix_transform_point)(route_matrix, &route_origin, &route_position);
                (*(RouteRuntime *)&field_script_state).valid_14D0[slot] = 1;
                (*(RouteRuntime *)&field_script_state).positions_14EC[slot] = route_position;
            }
        }

        if (is_route) {
            position = constants->position_48;
            light_track_position_now(resource->kind_00 - 1, &position, extra);
            if ((*(RouteRuntime *)&field_script_state).valid_14D0[slot] == 1 && resource->kind_00 > 1) {
                position = (*(RouteRuntime *)&field_script_state).positions_14EC[slot];
            }
            owner->position_38 = position;
        }

        if (owner->timer_1FC == 0) {
            if (settings->loop_50 == 1) {
                owner->timer_1FC = resource->total_2c - resource->durations_08[0];
            } else {
                switch (resource->kind_00) {
                case 0:
                    (*(RouteRuntime *)&field_script_state).active_C68[1] = 0;
                    break;
                case 1:
                    (*(RouteRuntime *)&field_script_state).active_C68[2] = 0;
                    break;
                case 5:
                    (*(RouteRuntime *)&field_script_state).active_C68[0] = 0;
                    break;
                default:
                    (*(RouteRuntime *)&field_script_state).active_C68[resource->kind_00 + 2] = 0;
                    scene_light_set_numbered(resource->kind_00 - 1, 0, (*(SelectorBank *)&scene_lights).saved_168[resource->kind_00 - 2U].x0,
                                (*(SelectorBank *)&scene_lights).saved_168[resource->kind_00 - 2U].y0,
                                (*(SelectorBank *)&scene_lights).saved_168[resource->kind_00 - 2U].z0,
                                (*(SelectorBank *)&scene_lights).saved_168[resource->kind_00 - 2U].x1,
                                (*(SelectorBank *)&scene_lights).saved_168[resource->kind_00 - 2U].y1,
                                (*(SelectorBank *)&scene_lights).saved_168[resource->kind_00 - 2U].z1,
                                (*(SelectorBank *)&scene_lights).saved_168[resource->kind_00 - 2U].x2,
                                (*(SelectorBank *)&scene_lights).saved_168[resource->kind_00 - 2U].y2);
                    break;
                }
                task->owner_24->stop_1FB = 1;
                task->state_19 = 1;
            }
        }
        owner->timer_1FC--;
        break;
    case 3:
    case 0xFF:
        resource = ((RouteResource *)skies_host_address(owner->resource_25C));
        if (resource != 0) {
            switch (resource->kind_00) {
            case 0:
                (*(RouteRuntime *)&field_script_state).active_C68[1] = 0;
                break;
            case 1:
                (*(RouteRuntime *)&field_script_state).active_C68[2] = 0;
                break;
            case 5:
                (*(RouteRuntime *)&field_script_state).active_C68[0] = 0;
                scene_light_set_point(1, (*(RouteRuntime *)&field_script_state).keys_CCC[0][0].x, (*(RouteRuntime *)&field_script_state).keys_CCC[0][0].y,
                            (*(RouteRuntime *)&field_script_state).keys_CCC[0][0].z, (*(RouteRuntime *)&field_script_state).keys_CCC[0][0].u,
                            (*(RouteRuntime *)&field_script_state).keys_CCC[0][0].v, (*(RouteRuntime *)&field_script_state).keys_CCC[0][0].ax,
                            (*(RouteRuntime *)&field_script_state).keys_CCC[0][0].ay, (*(RouteRuntime *)&field_script_state).keys_CCC[0][0].az);
                break;
            default:
                (*(RouteRuntime *)&field_script_state).active_C68[resource->kind_00 + 2] = 0;
                scene_light_set_numbered(resource->kind_00 - 1, 0, (*(SelectorBank *)&scene_lights).saved_168[resource->kind_00 - 2U].x0,
                            (*(SelectorBank *)&scene_lights).saved_168[resource->kind_00 - 2U].y0,
                            (*(SelectorBank *)&scene_lights).saved_168[resource->kind_00 - 2U].z0,
                            (*(SelectorBank *)&scene_lights).saved_168[resource->kind_00 - 2U].x1,
                            (*(SelectorBank *)&scene_lights).saved_168[resource->kind_00 - 2U].y1,
                            (*(SelectorBank *)&scene_lights).saved_168[resource->kind_00 - 2U].z1,
                            (*(SelectorBank *)&scene_lights).saved_168[resource->kind_00 - 2U].x2,
                            (*(SelectorBank *)&scene_lights).saved_168[resource->kind_00 - 2U].y2);
                break;
            }
        }
        if (owner->resource_25C != 0) {
            if (owner->resource_25C != 0) {
                arena_free_list0(((RouteResource *)skies_host_address(owner->resource_25C)));
            }
            owner->resource_25C = 0;
        }
        owner->field_264 = 0;
        owner->field_260 = 0;
        owner->resource_25C = 0;
        actor_script_state_free(owner);
        route_task_release(task);
        break;
    case 4:
        if (((RouteParameters *)skies_host_address(((RouteContext *)skies_host_address(owner->context_1C8))->parameters_10))->version_00 >= 27) {
            task->state_19 = 0;
        }
        break;
    case 5:
    default:
        break;
    }
}

/* --- 0x800C1A34: request a battle on demand --- */

/* Posts a script-forced encounter request (script command script_cmd_request_battle).
 * encounter_scheduler_step consumes it: D4 = request flag, D0 selects CC as the
 * previous route, C8 is the encounter passed to battle_shared_state_init_for_index. */
void encounter_request_battle(int setup_event, int event, int battle_index, int transition) {
    forced_battle_setup_event = setup_event;
    /* request pending */
    (*(int *)&forced_battle_pending) = 1;
    forced_battle_event = event;
    forced_battle_index = battle_index;
    forced_battle_transition = transition;
}

/* --- 0x800C1A50: pick the current encounter entry and enemy table --- */

s32 encounter_pick_entry(void)
{
    s32 kind;
    u8 *entry;
    u8 *base;
    s32 changed;
    s32 value;

    if (*(s32 *)(((u8 *)&party_route) + 4) != 0x63) {
        entry = (*(u8 * *)&encounter_rates_file);
        base = (*(u8 * *)&encounter_enemies_file);
    } else {
        if (worldmap_encounter_area < 1 || worldmap_encounter_area > 0xF) {
            encounter_rates_block = 0;
            (*(u8 * *)&encounter_data) = 0;
            return 0;
        }
        value = script_byte_variables[6];
        if (value == 0) {
            kind = 0;
        } else if (value == 1) {
            kind = 1;
        } else if (value == 2) {
            kind = 2;
        } else if (value == 3) {
            kind = 3;
        } else if (value == 4) {
            kind = 4;
        } else if (value == 5 || value == 7) {
            kind = 5;
        } else if (value == 6) {
            kind = 6;
        } else if (value == 0xC) {
            kind = 8;
        } else if ((value >= 8 && value <= 0xB) || (value >= 0xE && value <= 0x10)) {
            kind = 7;
        } else {
            debug_print_compiled_out(encounter_pick_entry_message);
        }
        kind = worldmap_encounter_area + kind * 0xF - 1;
        entry = (*(u8 * *)&encounter_rates_file) + ((s32 *)((*(u8 * *)&encounter_rates_file) + 0x1C))[kind * 8];
        base = (*(u8 * *)&encounter_enemies_file) + ((s32 *)((*(u8 * *)&encounter_enemies_file) - 4))[worldmap_encounter_area * 8];
    }

    if (entry != encounter_rates_block || base != (*(u8 * *)&encounter_data)) {
        changed = 1;
    } else {
        changed = 0;
    }
    if (((s8 *)entry)[0] == 'D' && ((s8 *)entry)[1] == 'M' || *(u16 *)(entry + 2) == 0) {
        encounter_rates_block = 0;
        (*(u8 * *)&encounter_data) = 0;
        return 0;
    }
    encounter_rates_block = entry;
    (*(u8 * *)&encounter_data) = base;
    return changed;
}

/* --- 0x800C1C24: random encounter scheduler --- */

static inline void release_loader_entries(void) {
    s32 index;

    if (encounter_scheduler_state != 0) {
        for (index = 0; index < battle_stage_files.count; index++) {
            if (battle_stage_files.owned[index] != 0) {
                arena_free_list0_clone(battle_stage_files.owned[index]);
                battle_stage_files.owned[index] = 0;
            } else {
                file_request_cancel_owner(battle_stage_files.pending[index]);
            }
        }
    }
}

static inline s32 poll_loader_entries(void) {
    s32 index;
    s32 all_ready;

    all_ready = 1;
    for (index = 0; index < battle_stage_files.count; index++) {
        if (battle_stage_files.owned[index] == 0) {
            if (file_request_is_complete(battle_stage_files.pending[index]) == 1) {
                battle_stage_files.owned[index] =
                    file_request_take_result(battle_stage_files.pending[index]);
            } else {
                all_ready = 0;
            }
        }
    }
    return all_ready;
}

static inline void bind_loader_entries(void) {
    s32 index;

    for (index = 0; index < battle_stage_files.count; index++) {
        if (battle_stage_files.owned[index] != 0) {
            arena_move_to_list(2, battle_stage_files.owned[index]);
        }
    }
}

/*
 * encounter_scheduler_step: the random encounter scheduler.
 *
 * Game: random battles in the field and on the world map: on each frame the player moved in
 *   an encounter zone, counts up the moving frames since the last battle and starts one when a
 *   draw comes under a threshold that grows with them, then picks the formation by weight
 *   (docs/game/random-encounters.md, "The roll").
 * In: none; the encounter zone (the floor's low four flag bits, floor_encounter_zone; on route 99
 *   the word worldmap_encounter_zone (read as a u16), which the ambience task field_ambience_task writes from its
 *   ambient map), the zone records, the forced-request and disable flags.
 * Out: 0 with no encounter; 1 or 2 for a forced request; 1 once a picked encounter's files
 *   are loaded and bound (state 10).
 * Side effects: publishes the previous route and group into battle_setup[0..2], starts and
 *   releases loader entries, calls rand. On the host, the rate settings scale the counter's
 *   step and the threshold, and a held B (--hold-b-skips-battles) makes both 0
 *   (src/features/cheats/rates.c); at 1x they are the console's 1 and 1.0. The mod rule
 *   encounter_scale (docs/modding/rules.md) changes the factor.
 * Confirmed: the field mode's state machine (field_mode_machine) sees its result > 0 and captures
 *   the frame for the battle's shatter (PR #93; the development notes). It returns
 *   at once while bit 2 of event_flag_bits's word +0x80 is set, which the cheats menu and
 *   tools/routes/no-encounters.cheat use to turn random battles off (PR #71). The zone reading
 *   is from docs/game/field-collision.md ("appear to be the encounter zone"). The rate hooks:
 *   a run on the Mac (docs/cheats.md, "Rates").
 */
#pragma STDC FP_CONTRACT ON /* skies: on */
s32 encounter_scheduler_step(void) {
    s32 index;
    u16 route;
    s16 selected;
    RouteRecord *records;
    s8 *config;
    s16 *selection;
    s32 result;
    s32 found;
    s32 previous_route;

    if (forced_battle_pending == 1) {
        forced_battle_pending = 0;
        if (encounter_scheduler_state != 0) {
            release_loader_entries();
        }

        encounter_scheduler_state = 0;
        encounter_step_count = 0;
        encounter_meter = 0.0f;
        previous_route = (u32)forced_battle_setup_event != 0 ? forced_battle_event : -1;
        forced_battle_setup_event = previous_route;
        battle_setup[0] = (s16)previous_route;
        battle_setup[1] = (s16)forced_battle_event;
        battle_setup[2] = (s16)forced_battle_index;
        battle_shared_state_init_for_index((s16)forced_battle_index);
        return forced_battle_setup_event == -1 ? 1 : 2;
    }

    if (player_script_held == 1 ||
        (event_flag_bits.flags_80 & 2) != 0 ||
        (event_flag_bits.flags_88 & 0x80) != 0) {
        if (encounter_scheduler_state != 0) {
            release_loader_entries();
            encounter_scheduler_state = 0;
            encounter_step_count = 0;
            encounter_meter = 0.0f;
        }
        event_flag_bits.flags_88 &= ~0x80U;
        return 0;
    }

    if (player_actor == 0) {
        return 0;
    }
    if (field_menu_open == 1) {
        return 0;
    }
    {
        RouteGate gate;

        gate.blocked = 1;
        gate.mode_or_override = gate.blocked;
        gate.mode = gate.blocked;

        if (player_input_diverted != 1 && (event_flag_bits.flags_84 & 0x80000000) == 0) {
            gate.mode = 0;
        }
        if (gate.mode == 0 && encounter_gate != -1) {
            gate.mode_or_override = 0;
        }
        if (gate.mode_or_override == 0 && fade_overlay_shown != 1) {
            gate.blocked = 0;
        }
        if (gate.blocked != 0) {
            return 0;
        }
    }
    if (model_load_background_flag() == 1) {
        return 0;
    }

    if ((*(EffectChildrenGlobal *)&party_route).route_id == 0x63) {
        if (worldmap_zone_found == 0) {
            return 0;
        }
        if (encounter_pick_entry() == 1) {
            release_loader_entries();
            encounter_scheduler_state = 0;
            encounter_step_count = 0;
            encounter_meter = 0.0f;
        }
    }

    if (encounter_rates_block == 0) {
        return 0;
    }
    if (player_footprint_points != 1 && player_action_class() != 0) {
        encounter_move_amount = 0.0f;
        return 0;
    }

    route = (*(EffectChildrenGlobal *)&party_route).route_id != 0x63 ? floor_encounter_zone : (u16)worldmap_encounter_zone;
    result = 0;

    switch (encounter_scheduler_state) {
    case 0: {
        f32 threshold;
        f32 progress_random;

        if (route < 1 || route > 8) {
            break;
        }
        if (encounter_move_amount == 0.0f) {
            break;
        }

        records = (RouteRecord *)encounter_rates_block;
        /* skies: rates: the counter steps by the encounter rate (1 at 1x, rates.c). */
        encounter_step_count = (s32)((u32)encounter_step_count + skies_rates_encounter_steps());
        encounter_move_amount = 0.0f;
        threshold = ((f32)encounter_step_count - 30.0f) *
                    ((f32)records[route - 1].threshold /
                     14400.0f);
        if (*(s8 *)(party_derived_stats + 0x2D9) != -1) {
            threshold *= (f32)*(s8 *)(party_derived_stats + 0x2D9) /
                         50.0f;
        }
        if (threshold < 0.0f) {
            threshold = 0.0f;
        }
        /* skies: mod rules: 0.5 on the console (mod_rules.h, encounter_scale). */
        threshold *= skies_rule_encounter_scale();
        /* skies: rates: and the threshold is multiplied by it (1.0 at 1x, 0 while B is held). */
        threshold *= skies_rates_encounter_weight();

        progress_random = 100.0f *
                              ((1.0f / 32768.0f) * (f32)(s32)game_rand()) -
                          50.0f;
        if (progress_random < 0.0f) {
            progress_random = 100.0f + progress_random;
        }
        if (encounter_step_count >= 0x1E0) {
            progress_random /= (f32)(((s32)((u32)encounter_step_count * 6U)) / 0x1E0);
        }
        encounter_meter += progress_random;
        if (progress_random >= threshold) {
            break;
        }

        encounter_picked_zone = 0;
        if (records[route - 1].count == 0) {
            break;
        }
        config = (s8 *)((u8 *)&script_byte_variables);
        selected = (s16)records[route - 1].count;
        selection = battle_setup;
        do {
            f32 remaining;

            found = 0;
            index = 0;
            remaining = 100.0f;
            while (remaining > 0.0f && index < 32) {
                s32 config_level;

                if ((f32)records[route - 1].choices[index].weight >=
                    remaining *
                        ((1.0f / 32768.0f) * (f32)(s32)game_rand())) {
                    config_level = config[6];
                    if ((*(EffectChildrenGlobal *)&party_route).route_id != 0x63 ||
                        config_level > 4 ||
                        resource_group_ids_all_status_one(records[route - 1].choices[index].id) != 0) {
                        battle_setup[0] = -1;
                        selection[2] = selected;
                        selection[1] = records[route - 1].choices[index].id;
                        found = 1;
                        battle_shared_state_init_for_index(selected);
                        encounter_picked_zone = route;
                        result = 1;
                        encounter_step_count = 0;
                        battle_stage_files.count = 0;
                        break;
                    }
                }
                remaining -= (f32)records[route - 1].choices[index].weight;
                index++;
            }
        } while (found == 0);
        break;
    }
    case 10: {
        encounter_meter = 100.0f;
        if (route == 0) {
            break;
        }
        if (route != encounter_picked_zone) {
            release_loader_entries();
            encounter_scheduler_state = 0;
            break;
        }

        if (poll_loader_entries() == 1) {
            bind_loader_entries();
            encounter_scheduler_state = 0;
            result = 1;
        }
        break;
    }
    }
    return result;
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/*
 * encounter_zone_formations: the formations an encounter zone of the map can start.
 *
 * Game: none; the port's, for the battle bot (docs/bot.md, "Phase 3"): a zone record's list
 *   as encounter_scheduler_step draws from it.
 * In: the zone (1 to 8), where to put the formation numbers, how many fit, where to put
 *   the zone's stage number.
 * Out: how many different formations have a weight; 0 without encounter files (on the
 *   world map, until encounter_pick_entry has picked a block).
 * Side effects: none.
 * Confirmed: requesting each with encounter_request_battle started it (docs/bot.md).
 */
s32 encounter_zone_formations(s32 zone, s32 *formations, s32 maximum, s32 *stage) {
    const RouteRecord *record;
    f32 remaining = 100.0f;
    s32 count = 0;
    s32 i;

    if (encounter_rates_block == 0 || zone < 1 || zone > 8) {
        return 0;
    }
    record = &((const RouteRecord *)encounter_rates_block)[zone - 1];
    *stage = record->count;
    if (record->count == 0) {
        return 0;
    }
    for (i = 0; i < 32 && remaining > 0.0f; i++) {
        s32 k;

        if (record->choices[i].weight == 0) {
            continue;
        }
        remaining -= (f32)record->choices[i].weight;
        for (k = 0; k < count && formations[k] != record->choices[i].id; k++) {
        }
        if (k == count && count < maximum) {
            formations[count++] = record->choices[i].id;
        }
    }
    return count;
}

/* --- 0x800C23CC: release the field map's encounter files --- */

/*
 * Departure from the decomp: two host fixes. battle_stage_files keeps a host layout (config/retail_data.json: its
 * owned and pending tables are 8-byte pointers from +0x408 and +0x508, as
 * battle_shared_state_release_entries, battle_shared_state_init_for_index and encounter_scheduler_step declare them), so the walk indexes the
 * tables instead of stepping a 4-byte retail stride, which on the host would read
 * halves of two pointers. And the copy of the .enp into encounter_data_copy takes no more
 * than the converted file holds after encounter_data (battle_data.h): retail copies
 * 0x2000 bytes whatever the file's length, reading past the heap block (the .enp
 * files are 0x7A0..0x1C18 bytes).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010 (battle data).
 *
 * When the loader table is active (encounter_scheduler_state), releases each owned entry and
 * clears it, or cancels its pending load. When the .enp and encounter_data are set,
 * copies the encounter data to the fixed buffer encounter_data_copy (still in host order)
 * and points encounter_data at it, so the battle can read it after the field's files
 * are gone. Releases the .enp and the .ect under retail's guards (both on the .enp)
 * and clears the two file globals and worldmap_zone_found.
 */

void encounter_files_release(void) {
    EncounterFilesReleaseState *state;
    CleanupLoop loop;
    void *empty = 0;
    unsigned int size;

    if (encounter_scheduler_state != 0) {
        if (encounter_scheduler_state != 0) {
            state = &(*(EncounterFilesReleaseState *)&battle_stage_files);
            loop.index = 0;
            loop.entry = state;
            while (loop.index < state->count_0) {
                if (loop.entry->owned_404[loop.index] != 0) {
                    arena_free_list0_clone(loop.entry->owned_404[loop.index]);
                    loop.entry->owned_404[loop.index] = empty;
                } else {
                    file_request_cancel_owner(loop.entry->pending_484[loop.index]);
                }
                loop.index++;
            }
        }
    }

    if (encounter_enemies_file != 0 && encounter_data != 0) {
        size = skies_battle_bytes_after(encounter_data);
        if (size == 0 || size > 0x2000) {
            size = 0x2000;
        }
        words_copy_block(encounter_data_copy, encounter_data, size);
        encounter_data = encounter_data_copy;
    }
    if (encounter_enemies_file != 0) {
        arena_free_list0_clone(encounter_enemies_file);
    }
    if (encounter_enemies_file != 0) {
        arena_free_list0_clone(encounter_rates_file);
    }

    encounter_rates_file = 0;
    encounter_enemies_file = 0;
    worldmap_zone_found = 0;
}

/* --- 0x800C24CC: load the field map's encounter files --- */

/*
 * Departure from the decomp: both
 * files are put into host byte order right after the load (battle_data.h; plan
 * section 5.3), with their lengths from the loader record (loader.h): the .ect
 * (encounter rates, encounter_rates_file) and the .enp (enemy records and formations,
 * encounter_enemies_file), or on the world map (route 0x63) their containers a099a.ect and
 * a099a_ep.enp. Nothing else converts them; encounter_pick_entry, encounter_scheduler_step, resource_group_ids_all_status_one,
 * battle_enemy_config_lookup and battle_setup_members_and_formation read them, and encounter_files_release's copy, in host order.
 * On the world map retail formats the .ect path without its route argument, so %03d
 * reads whatever r6 holds: the route, left there by the code before the call (0x63
 * in Dolphin, giving a099a.ect). The host's variadic call read garbage, no file
 * matched, and encounter_pick_entry then read the missing table at address 0 when the world
 * map opened. The route is passed explicitly.
 * Port rule: preserve retail ABI and data assumptions and "Retail bugs the port
 * must handle"; Decision 0010 (battle data).
 *
 * Clears the four file globals and builds the two paths from the map's route number
 * and letter ("%sa%03d%c.ect", "%sa%03d%c_ep.enp"; on route 0x63 "%sa%03da.ect" and
 * "%sa%03da_ep.enp"). When the .ect exists it loads both (reporting a missing .enp)
 * and, off the world map, also publishes them as encounter_data/encounter_rates_block; a lone
 * .enp is reported. Then it resets the encounter counters, the encounter meter
 * (encounter_meter) and runtime flag 0x80 at event_flag_bits +0x88.
 */

/* file_load_whole (load a whole file), then `to_host` on it. The bytes the loader wrote:
 * the decompressed length of an AKLZ file, the file's length otherwise. */
static void *load(const char *path, int (*to_host)(void *file, unsigned int length))
{
    SkiesLoader *loader;
    void *buffer;
    u32 length;

    loader = loader_open_sync(path);
    if (loader == 0) {
        return 0;
    }
    buffer = arena_allocate_tracked(loader->aligned);
    if (buffer == 0) {
        loader_release(loader);
        return 0;
    }
    loader->buffer = buffer;
    loader_load_sync(loader);
    length = (u32)(loader->compressed != 0 ? loader->count : loader->total);
    if (length > loader->aligned) {
        length = loader->aligned;
    }
    loader_release(loader);
    to_host(buffer, length);
    return buffer;
}

/*
 * encounter_files_load: loads the field map's encounter files.
 *
 * Game: decides which random-encounter rates and enemy formations a map uses; on the world map
 *   (route 0x63) loads a099a.ect and a099a_ep.enp.
 * In: none (the map's route number and letter).
 * Out: nothing.
 * Side effects: clears and sets the encounter file globals encounter_rates_file (.ect) and
 *   encounter_enemies_file (.enp), converting both to host order; off the world map also publishes them
 *   as encounter_data/encounter_rates_block; resets the encounter counters, the encounter meter
 *   (encounter_meter) and runtime flag 0x80 at event_flag_bits +0x88.
 * Confirmed: the world map crashed at port frame 34520 in encounter_pick_entry until the route was
 *   passed explicitly; in Dolphin a breakpoint on fn_8025CB24 from 0x800C2564 showed r6 = 0x63
 *   and a099a.ect loaded at frame 34541.
 */
void encounter_files_load(void) {
    char first[0x40];
    char second[0x40];
    char *strings = encounter_file_strings;
    EffectChildrenGlobal *state = &(*(EffectChildrenGlobal *)&party_route);

    (*(void * *)&encounter_rates_block) = 0;
    encounter_rates_file = 0;
    encounter_data = 0;
    encounter_enemies_file = 0;

    if (state->route_id != 0x63) {
        fn_8025CB24(first, strings + 0x20, field_directory,
                    state->route_id, state->route_letter_s8);
        fn_8025CB24(second, strings + 0x30, field_directory,
                    state->route_id, state->route_letter_s8);
    } else {
        /* skies: retail passes no route to "%sa%03da.ect"; its %03d took r6, which still
         * held the route (0x63, read in Dolphin at the world map's load), so the
         * route is passed as the second path's call passes it. */
        fn_8025CB24(first, strings + 0x44, field_directory, state->route_id);
        fn_8025CB24(second, strings + 0x54,
                    field_directory, state->route_id);
    }

    if (file_exists_on_disc(first) == 1) {
        if (file_exists_on_disc(second) == 0) {
            debug_print_compiled_out(strings + 0x64, second);
        }
        encounter_rates_file = load(first, skies_encounter_table_to_host);
        encounter_enemies_file = load(second, skies_encounter_file_to_host);

        if (state->route_id != 0x63) {
            encounter_data = encounter_enemies_file;
            (*(void * *)&encounter_rates_block) = encounter_rates_file;
        }
    } else {
        if (file_exists_on_disc(second) == 1) {
            debug_print_compiled_out(strings + 0x80, first);
        }
    }

    (*(u32 *)&worldmap_zone_found) = 0;
    (*(u32 *)&encounter_step_count) = 0;
    forced_battle_pending = 0;
    (*(u32 *)&encounter_scheduler_state) = 0;
    (*(u32 *)&forced_battle_transition) = (u32)-1;
    encounter_meter = 0.0f;
    (*(EncounterFilesLoadFlags *)&event_flag_bits).flags_88 &= ~(1 << 7);
}
