/*
 * overlays_trails: full-screen scrolling overlays and trail copies..
 */

#include "battle_object.h"
#include "battle_resource.h"
#include "guest.h"
#include "battle_globals.h"
#include "task.h"
#include "color_bytes.h"
#include "../../features/graphics/trail_numbers.h"

typedef float f32;
typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef signed char s8;
typedef unsigned short u16;
typedef double f64;

typedef struct BattleScrollingOverlayTaskConfig {
    u8 pad_00[8];
    u32 model_08;
    u8 pad_0C[4];
    u32 flags_10;
    s16 start_14;
    s16 end_16;
    s16 fade_in_start_18;
    s16 fade_in_1A;
    s16 fade_out_1C;
    u8 pad_1E[0x100];
    s16 transform_start_11E;
    s16 transform_end_120;
    s16 scroll_x_122;
    s16 scroll_y_124;
    u8 blue_126;
    u8 green_127;
    u8 red_128;
} BattleScrollingOverlayTaskConfig;

typedef struct BattleScrollingOverlayTaskState {
    s16 frame_00;
    s16 counter_02;
    u8 pad_04[4];
    f32 opacity_08;
    s16 transform_0C;
    s16 offset_x_0E;
    s16 offset_y_10;
    u8 pad_12[2];
    GuestPtr config_14;
} BattleScrollingOverlayTaskState;

typedef struct BattleScrollingOverlayTaskPayload {
    u8 pad_00[8];
    GuestPtr resource_08;
    u8 pad_0C[0x40];
    BattleScrollingOverlayTaskState *state_4C;
    s32 model_50;
    s32 marker_54;
} BattleScrollingOverlayTaskPayload;

typedef struct BattleScrollingOverlayTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 phase_19;
    u8 pad_1A[0xA];
    BattleScrollingOverlayTaskPayload *payload_24;
} BattleScrollingOverlayTaskTask;

typedef struct BattleScrollingOverlayTaskQuad {
    s16 x0;
    s16 y0;
    s16 x1;
    s16 y1;
    s16 texture;
    u8 pad_0A[6];
    u8 color0[4];
    u8 color1[4];
    u8 color2[4];
    u8 color3[4];
    s16 u0;
    s16 v0;
    s16 u1;
    s16 v1;
    s16 u2;
    s16 v2;
    s16 u3;
    s16 v3;
    void *resource;
} BattleScrollingOverlayTaskQuad;

typedef struct BattleScrollingOverlayTaskRenderState {
    u32 values[10];
} BattleScrollingOverlayTaskRenderState;

typedef struct BattleCharacterDrawWithEffectColourSource {
    u8 pad_00[0x2C];
    u8 *records;
} BattleCharacterDrawWithEffectColourSource;

typedef union BattleCharacterDrawWithEffectColourWordFloat {
    u32 word;
    f32 floating;
} BattleCharacterDrawWithEffectColourWordFloat;

typedef struct BattleCharacterDrawWithEffectColourBlock {
    BattleCharacterDrawWithEffectColourWordFloat value[15];
} BattleCharacterDrawWithEffectColourBlock;

typedef struct BattleCharacterDrawWithEffectColourData BattleCharacterDrawWithEffectColourData;
typedef struct BattleCharacterDrawWithEffectColourObject {
    u8 pad_00[0x10];
    GuestPtr source;
    s16 count;
    u8 pad_16[0x12];
    u32 transform_x;
    u32 transform_y;
    u32 transform_z;
    f32 scale_x;
    f32 scale_y;
    f32 scale_z;
    u32 flags;
    u8 state;
    u8 pad_45[7];
    BattleCharacterDrawWithEffectColourData *data;
} BattleCharacterDrawWithEffectColourObject;

typedef struct BattleCharacterDrawWithEffectColourData {
    u8 pad_00[0x5C];
    GuestPtr animation;
    u8 pad_60[0x7C];
    GuestPtr mode_table;
    u8 pad_e0[8];
    s16 index_e8;
    s16 index_ea;
    u8 pad_ec[0x68];
    GuestPtr helper_resource;
    GuestPtr resource;
    u8 pad_15C[8];
    BattleCharacterDrawWithEffectColourBlock input;
    BattleCharacterDrawWithEffectColourBlock output;
} BattleCharacterDrawWithEffectColourData;

typedef struct BattleCharacterDrawWithEffectColourLocal {
    u8 pad_00[8];
    u32 flags;
    f32 limit;
    f32 color_x;
    f32 color_y;
    f32 color_z;
    u8 pad_1C[0xC]; /* to the 0x28 bytes draw_context_fill_defaults fills (via draw_context_init_default) */
} BattleCharacterDrawWithEffectColourLocal;

typedef struct BattleDrawFadedQuadColor {
    u8 red;
    u8 green;
    u8 blue;
    u8 alpha;
} BattleDrawFadedQuadColor;

typedef struct BattleDrawFadedQuadTexcoord {
    s16 u;
    s16 v;
} BattleDrawFadedQuadTexcoord;

typedef struct BattleDrawFadedQuadInput {
    u8 pad_00[4];
    Vec3f positions[4];
    s16 index_34;
    u8 pad_36[2];
    u32 field_38;
    BattleDrawFadedQuadColor colors[4];
    BattleDrawFadedQuadTexcoord texcoords[4];
    void *resource;
} BattleDrawFadedQuadInput;

typedef struct BattleDrawFadedQuadObject {
    u8 pad_00[0x6C];
    BattleDrawFadedQuadColor colors_6C[4];
    u8 pad_7C[4];
    u32 field_80;
} BattleDrawFadedQuadObject;

typedef struct Entry {
    GuestPtr positions;
    GuestPtr colors;
    GuestPtr values;
    u32 count;
    u32 resource;
    u32 flags;
    Vec3f scale, rotation, angles;
} Entry;

typedef struct Callback {
    u32 words[4];
} Callback;

typedef struct State {
    s16 current, start, end;
    u8 reserved06[2];
    Vec3f first, second, third;
    f32 step, scale;
    u32 reserved34;
    GuestPtr resource;
    u32 reserved3c;
    u32 flags;
    u8 alpha, alpha_step;
    s16 bounce, bounce_limit;
    u8 reserved4a[2];
    u32 count;
    GuestPtr entries;
    Entry entry;
    Vec3f positions[3];
    u32 colors[3];
    u32 values[3];
    u32 reservedcc;
    u32 handle;
    s32 enabled;
    Callback callback;
} State;

typedef struct Payload {
    u8 reserved00[0x4c];
    State *state;
    u32 resource;
    s32 other;
} Payload;

typedef struct Task {
    u8 reserved00[0x24];
    Payload *payload;
} Task;

typedef struct Settings {
    u8 reserved00[0x10];
    f32 step;
    s16 divisor, end;
    f32 alpha;
    u8 reserved1c[8];
    GuestPtr entries;
} Settings;

typedef struct Owner {
    u8 reserved00[8];
    GuestPtr resource;
    u8 reserved0c[4];
    GuestPtr record;
    u8 reserved14[0x38];
    Settings *settings;
} Owner;

typedef struct BattleDrawWavyLineState {
    f32 start_x; f32 start_y; f32 start_z;
    f32 end_x; f32 end_y; f32 end_z;
    s16 field_18; u8 reserved_1a[2]; u32 field_1c; u32 flags20; f32 field_24;
    s16 count28; u16 field_2a; f32 field_2c; u32 field_30;
    u8 padding_34[4]; f32 field_38; f32 field_3c; u8 color40;
    s16 angle42; Vec3f *vertices44;
} BattleDrawWavyLineState;

typedef struct BattleDrawWavyLineColor { u8 alpha, red, green, blue; } BattleDrawWavyLineColor;

typedef struct BattleDrawWavyLineRecord {
    u8 kind; u8 reserved_01[3];
    Vec3f first, second;
    u8 reserved_1c[0x0c];
    f32 width, height;
    u32 reserved_30;
    s16 material; u16 reserved_36;
    u32 flags;
    BattleDrawWavyLineColor colors[4];
    u32 resource;
} BattleDrawWavyLineRecord;

typedef struct BattleFragmentsDrawEntry {
    GuestPtr positions_00;
    GuestPtr colors_04;
    GuestPtr texcoords_08;
    u32 count_0C;
    s32 index_10;
    u8 pad_14[4];
    f32 x_18;
    f32 y_1C;
    f32 z_20;
    u8 pad_24[0x0C];
    f32 rotate_x_30;
    f32 rotate_y_34;
    f32 rotate_z_38;
} BattleFragmentsDrawEntry;

typedef struct BattleFragmentsDrawContainer {
    u32 count_00;
    GuestPtr entries_04;
} BattleFragmentsDrawContainer;

typedef struct BattleFragmentsDrawVertex {
    f32 x;
    f32 y;
    f32 z;
    u32 color;
} BattleFragmentsDrawVertex;

typedef struct BattleFragmentsDrawTexturedVertex {
    f32 x;
    f32 y;
    f32 z;
    f32 u;
    f32 v;
    u32 color;
} BattleFragmentsDrawTexturedVertex;

typedef struct BattleFragmentsSetScatterDirectionsVector {
    f32 component[3];
} BattleFragmentsSetScatterDirectionsVector;

typedef struct BattleFragmentsSetScatterDirectionsEntry {
    u32 unknown_00[6];
    f32 target[3];
    f32 delta[3];
    u32 unknown_30[3];
} BattleFragmentsSetScatterDirectionsEntry;

typedef struct BattleFragmentsSetScatterDirectionsContainer {
    u32 count;
    GuestPtr entries;
} BattleFragmentsSetScatterDirectionsContainer;

typedef struct BattleFragmentsFreeEntry {
    GuestPtr position_data;
    GuestPtr index_data;
    GuestPtr attribute_data;
    u32 count;
    u32 render_data;
    u32 mode;
    Vec3f origin;
    Vec3f delta;
    Vec3f color;
} BattleFragmentsFreeEntry;

typedef struct OutputRecord { u8 bytes[0x3C]; } OutputRecord;

typedef struct Output { s32 count; GuestPtr records; } Output;

typedef struct BattleFragmentsFillFromTreeNode {
    u32 unk00;
    GuestPtr child_04;
    f32 x;
    f32 y;
    f32 z;
    u32 value_14;
    u32 value_18;
    u32 value_1C;
    f32 x2;
    f32 y2;
    f32 z2;
    GuestPtr child_2C;
    GuestPtr child_30;
} BattleFragmentsFillFromTreeNode;

typedef struct BattleFragmentsBuildFromModelNode {
    u32 count;
    GuestPtr records;
} BattleFragmentsBuildFromModelNode;

typedef struct BattleFragmentsCountInTreeSource {
    u32 value_00;
    GuestPtr value_04;
    u8 padding_08[0x24];
    GuestPtr child_2C;
    GuestPtr child_30;
} BattleFragmentsCountInTreeSource;

typedef struct Pair { s16 x, y; } Pair;

typedef struct Polygon {
    GuestPtr points;  /* 0x00: three vertices, relative to center */
    GuestPtr colors;  /* 0x04: three 0xFFFFFFFF words */
    GuestPtr pairs;   /* 0x08: three halfword pairs or NULL */
    s32 count;        /* 0x0C: always 3 */
    s32 flags;        /* 0x10 */
    u32 unknown14;
    Vec3f center;       /* 0x18 */
    u8 unknown24[0x18];
} Polygon;

typedef struct BattleNinjaCopyFirstChunkVertexInput {
    u8 pad_00[4];
    GuestPtr data_04;
} BattleNinjaCopyFirstChunkVertexInput;

typedef struct BattleShatterSpawnTaskInput {
    u8 prefix[0x1C];
    f32 translation_x;
    f32 translation_y;
    f32 translation_z;
    u32 value_28;
    s32 angle;
    u32 value_30;
    u32 suffix[6];
} BattleShatterSpawnTaskInput;

typedef struct BattleShatterSpawnTaskPair {
    u32 first;
    u32 second;
} BattleShatterSpawnTaskPair;

typedef struct BattleShatterSpawnTaskSource {
    BattleShatterSpawnTaskPair pair_00;
    BattleShatterSpawnTaskPair pair_08;
} BattleShatterSpawnTaskSource;

typedef struct BattleShatterSpawnTaskChild {
    s16 value_00;
    s16 value_02;
    u8 vector_bytes[0x0C];
    f32 value_10;
    s16 value_14;
    s16 value_16;
    f32 value_18;
    u32 padding_1C[3];
    GuestPtr matrix;
    u32 value_2C;
    u32 value_30;
    BattleShatterSpawnTaskPair pair_34;
    BattleShatterSpawnTaskPair pair_3C;
} BattleShatterSpawnTaskChild;

typedef struct BattleShatterSpawnTaskPayload {
    BattleShatterSpawnTaskInput record;
    BattleShatterSpawnTaskChild *child;
} BattleShatterSpawnTaskPayload;

typedef struct BattleShatterSpawnTaskNode {
    u8 padding[0x24];
    BattleShatterSpawnTaskPayload *payload;
} BattleShatterSpawnTaskNode;

typedef struct MatrixTranslateThenRotateConfig {
    s32 unused;
    s32 rotation;
} MatrixTranslateThenRotateConfig;

typedef struct {
    u32 words_00[5];
} BattleTrailTaskSpawnFromRecordHeader;

typedef struct {
    BattleTrailTaskSpawnFromRecordHeader header_00;
    Vec3f position_14;
    f32 scale_20;
    u8 pad_24[0x0C];
} BattleTrailTaskSpawnFromRecordBlock;

typedef struct BattleTrailTaskSpawnFromRecordRecord {
    u8 pad_00[0x04];
    u32 value_04;
    GuestPtr data_08;
    GuestPtr data_0C;
    f32 scale_10;
    u8 pad_14[0x08];
    BattleTrailTaskSpawnFromRecordHeader header_1C;
    u8 pad_30[0x0C];
    Vec3f position_3C;
    u8 pad_48[0x62];
    s16 limit_AA;
} BattleTrailTaskSpawnFromRecordRecord;

typedef struct BattleTrailTaskSpawnFromRecordState {
    u8 pad_00[0x02];
    s16 current_02;
    s16 limit_04;
    u8 pad_06[0x06];
    u32 value_0C;
    GuestPtr data_10;
    u32 handle_14;
    BattleTrailTaskSpawnFromRecordBlock block_18;
} BattleTrailTaskSpawnFromRecordState;

typedef struct BattleTrailTaskSpawnFromRecordCommon {
    u8 pad_00[0x10];
    GuestPtr owner_10;
    u8 pad_14[0x38];
} BattleTrailTaskSpawnFromRecordCommon;

typedef struct BattleTrailTaskSpawnFromRecordPayload {
    BattleTrailTaskSpawnFromRecordCommon common_00;
    void *record_4C;
    u32 resource_50;
    s32 marker_54;
} BattleTrailTaskSpawnFromRecordPayload;

typedef struct BattleTrailTaskSpawnFromRecordTask {
    u8 pad_00[0x24];
    BattleTrailTaskSpawnFromRecordPayload *payload_24;
} BattleTrailTaskSpawnFromRecordTask;

typedef struct {
    u32 words_00[4];
} BattleTrailTaskSpawnFromPayloadHeader;

typedef struct {
    BattleTrailTaskSpawnFromPayloadHeader header_00;
    u8 pad_10[0x04];
    Vec3f position_14;
    u8 pad_20[0x10];
} BattleTrailTaskSpawnFromPayloadBlock;

typedef struct BattleTrailTaskSpawnFromPayloadSource {
    BattleTrailTaskSpawnFromPayloadHeader header_00;
    u8 pad_10[0x46];
    s16 value_56;
} BattleTrailTaskSpawnFromPayloadSource;

typedef struct BattleTrailTaskSpawnFromPayloadRecord {
    u8 pad_00[0x04];
    u32 value_04;
    GuestPtr data_08;
    u8 pad_0C[0x10];
    GuestPtr source_1C;
} BattleTrailTaskSpawnFromPayloadRecord;

typedef struct BattleTrailTaskSpawnFromPayloadState {
    u8 pad_00[0x02];
    s16 current_02;
    s16 limit_04;
    u8 pad_06[0x06];
    u32 value_0C;
    GuestPtr data_10;
    u32 handle_14;
    BattleTrailTaskSpawnFromPayloadBlock block_18;
} BattleTrailTaskSpawnFromPayloadState;

typedef struct BattleTrailTaskSpawnFromPayloadCommon {
    u8 pad_00[0x10];
    GuestPtr owner_10;
    u8 pad_14[0x08];
    Vec3f position_1C;
    u8 pad_28[0x24];
} BattleTrailTaskSpawnFromPayloadCommon;

typedef struct BattleTrailTaskSpawnFromPayloadPayload {
    BattleTrailTaskSpawnFromPayloadCommon common_00;
    void *record_4C;
    u32 resource_50;
    s32 marker_54;
} BattleTrailTaskSpawnFromPayloadPayload;

typedef struct BattleTrailTaskSpawnFromPayloadTask {
    u8 pad_00[0x24];
    BattleTrailTaskSpawnFromPayloadPayload *payload_24;
} BattleTrailTaskSpawnFromPayloadTask;

typedef struct {
    BattleTrailTaskSpawnFromRecordHeader header_00;
    Vec3f position_14;
    f32 scale_20;
    s16 count_24;
    u8 pad_26[0x02];
    f32 rate_28;
    s16 kind_2C;
    u8 pad_2E[0x02];
} BattleTrailTaskSpawnFromRecordFieldsBlock;

typedef struct BattleTrailTaskSpawnFromRecordFieldsRecord {
    u8 pad_00[0x04];
    u32 value_04;
    GuestPtr data_08;
    f32 scale_0C;
    s16 count_10;
    u8 pad_12[0x02];
    f32 rate_14;
    u8 pad_18[0x04];
    BattleTrailTaskSpawnFromRecordHeader header_1C;
    u8 pad_30[0x10];
    Vec3f position_40;
    u8 pad_4C[0x150];
    s16 kind_19C;
    u8 pad_19E[0x1C];
    s16 limit_1BA;
} BattleTrailTaskSpawnFromRecordFieldsRecord;

typedef struct BattleTrailTaskSpawnFromRecordFieldsState {
    u8 pad_00[0x02];
    s16 current_02;
    s16 limit_04;
    u8 pad_06[0x06];
    u32 value_0C;
    GuestPtr data_10;
    u32 handle_14;
    BattleTrailTaskSpawnFromRecordFieldsBlock block_18;
} BattleTrailTaskSpawnFromRecordFieldsState;

typedef struct BattleBeamEffectTaskPayload BattleBeamEffectTaskPayload;
typedef struct BattleBeamEffectTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    struct BattleBeamEffectTaskPayload *payload_24;
} BattleBeamEffectTaskTask;

typedef struct BattleBeamEffectTaskChild BattleBeamEffectTaskChild;
typedef struct BattleBeamEffectTaskPayload {
    u8 snapshot_00[0x4C];
    struct BattleBeamEffectTaskChild *child_4C;
    int helper_50;
    int helper_status_54;
} BattleBeamEffectTaskPayload;

typedef struct BattleBeamEffectTaskChild {
    s16 current_00;
    s16 index_02;
    GuestPtr object_04;
    GuestPtr handle_08;
    f32 progress_0C;
    Vec3f vector_10;
    Vec3f vector_1C;
    Vec3f vector_28;
    s16 result_34;
    u8 pad_36[2];
    GuestPtr matrix_38;
    GuestPtr resource_3C;
} BattleBeamEffectTaskChild;

typedef struct BattleBeamEffectTaskResource {
    s16 pad_00;
    u8 pad_02[6];
    int helper_08;
    u8 pad_0C[4];
    u32 flags_10;
    s16 start_14;
    s16 threshold_16;
    s16 end_18;
    s16 duration_1A;
    s16 duration_1C;
    u8 pad_1C[0x104];
    s16 index_122;
    u8 pad_124[4];
    Vec3f vector_128;
    u8 pad_134[0x0C];
    f32 value_140;
    u8 pad_144[2];
    s16 count_146;
    u16 count_148;
    f32 value_14C;
    u32 value_150;
    u32 value_154;
    f32 value_158;
    f32 value_15C;
    f32 offset_160;
    f32 offset_164;
    f32 offset_168;
    s16 start_16C;
    s16 end_16E;
    s16 multiplier_170;
} BattleBeamEffectTaskResource;

typedef struct BattleBeamEffectTaskContext {
    Vec3f first;
    Vec3f second;
    s16 result;
    u8 pad_16[2];
    u32 snapshot_value;
    u32 flags;
    f32 value_2C;
    s16 count_30;
    u16 count_32;
    f32 value_34;
    u32 value_38;
    u32 value_3C;
    f32 value_40;
    f32 value_44;
    u8 alpha_48;
    u8 pad_49[1];
    s16 multiplier_4A;
    void *matrix_4C;
} BattleBeamEffectTaskContext;

typedef struct BattleTextureFlashTaskConfig {
    u8 pad_00[8];
    u32 model_08;
    u8 pad_0C[4];
    u32 flags_10;
    s16 start_14;
    s16 end_16;
    s16 fade_in_start_18;
    s16 fade_in_1A;
    s16 fade_out_1C;
    u8 pad_1E[0x100];
    s16 transform_start_11E;
    s16 transform_end_120;
    u8 blue_122;
    u8 green_123;
    u8 red_124;
    u8 pad_125[3];
} BattleTextureFlashTaskConfig;

typedef struct BattleTextureFlashTaskState {
    s16 frame_00;
    s16 counter_02;
    u8 pad_04[4];
    f32 opacity_08;
    s16 transform_0C;
    u8 pad_0E[2];
    s32 flags_10;
    GuestPtr config_14;
    GuestPtr copy_18;
} BattleTextureFlashTaskState;

typedef struct BattleTextureFlashTaskPayload {
    u8 pad_00[8];
    GuestPtr resource_08;
    u8 pad_0C[0x40];
    BattleTextureFlashTaskState *state_4C;
    s32 model_50;
    s32 marker_54;
} BattleTextureFlashTaskPayload;

typedef struct BattleTextureFlashTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 phase_19;
    u8 pad_1A[0xA];
    BattleTextureFlashTaskPayload *payload_24;
} BattleTextureFlashTaskTask;

typedef struct Resource {
    u8 unknown_00[0x10];
    u32 flags;
    u8 unknown_14[4];
    s16 duration;
    u8 unknown_1A[2];
    u8 color[4];
    u8 vector[12];
    u8 transform[0x24];
    float scale;
    s16 delay;
} Resource;

typedef struct Data {
    u8 unknown_00[0x68];
    float value;
    u8 unknown_6C[0xEC];
    GuestPtr resource;
    u8 unknown_15C[0x98];
    GuestPtr alternate;
} Data;

typedef struct Source {
    u8 unknown_00[0x2C];
    void *records;
} Source;

typedef struct Object {
    u8 unknown_00[8];
    GuestPtr resource;
    u8 unknown_0C[4];
    GuestPtr source;
    s16 count;
    u8 unknown_16[6];
    u8 vector[12];
    u8 unknown_28[0x24];
    Data *data;
} Object;

typedef struct BattleCharacterColourFlashTaskPayload {
    s16 frame;
    u8 unknown_02[2];
    GuestPtr context;
    float value;
    float scale;
    s16 start;
    s16 end;
    u8 unknown_14[0x4C];
    GuestPtr resource;
} BattleCharacterColourFlashTaskPayload;

typedef struct BattleCharacterColourFlashTaskTask {
    u8 unknown_00[0x18];
    u8 flags;
    u8 state;
    u8 unknown_1A[0xA];
    BattleCharacterColourFlashTaskPayload *payload;
} BattleCharacterColourFlashTaskTask;

typedef struct BattleCommandTaskFourTimedActionsPayload {
    u16 count_00;
    u8 pad_02[0x12];
    u16 threshold_14;
    u16 action_16;
    u16 threshold_18;
    u16 action_1A;
    u16 threshold_1C;
    u16 action_1E;
    u16 threshold_20;
    u16 action_22;
    u16 flags_24;
} BattleCommandTaskFourTimedActionsPayload;

typedef struct BattleCommandTaskFourTimedActionsTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandTaskFourTimedActionsPayload *payload_24;
} BattleCommandTaskFourTimedActionsTask;

typedef struct Table {
    void *entries;
    u32 count;
} Table;

typedef struct OwnerState {
    char pad0[0x70];
    s32 finished;
    char pad74[0x7C];
    u32 flags;
} OwnerState;

typedef struct OwnerPayload {
    char pad0[8];
    GuestPtr table;
    char padC[0x3C];
    GuestPtr fallback;
    OwnerState *state;
} OwnerPayload;

typedef struct BattleTextureAnimationEffectTaskOwner {
    char pad0[0x24];
    OwnerPayload *payload;
} BattleTextureAnimationEffectTaskOwner;

typedef struct Config {
    char pad0[0x18];
    s16 table[0x80];
    s16 first, last;
} Config;

typedef struct BattleTextureAnimationEffectTaskState {
    u16 tick;
    u16 field2;
    GuestPtr owner;
    Config config;
} BattleTextureAnimationEffectTaskState;

typedef struct BattleTextureAnimationEffectTaskPayload {
    char pad0[8];
    GuestPtr table;
    char padC[0x40];
    BattleTextureAnimationEffectTaskState *state;
} BattleTextureAnimationEffectTaskPayload;

typedef struct BattleTextureAnimationEffectTaskTask {
    char pad0[0x18];
    u8 flags, state;
    char pad1A[0xA];
    BattleTextureAnimationEffectTaskPayload *payload;
} BattleTextureAnimationEffectTaskTask;

typedef struct EffectHeader {
    u8 sequence_00[0x10];
    u32 flags_10;
} EffectHeader;

typedef struct EffectAnimation {
    u32 pad_00;
    u32 frame_count_04;
} EffectAnimation;

typedef struct EffectModel {
    u8 pad_00[0x08];
    void *resource_08;
    u8 registry_0C[0x04];
} EffectModel;

typedef struct EffectCommon {
    GuestPtr object_00;
    GuestPtr context_04;
    GuestPtr resource_08;
    GuestPtr animation_0C;
    GuestPtr model_10;
    u8 pad_14[0x02];
    s16 model_index_16;
    u8 pad_18[0x04];
    Vec3f position_1C;
    s32 angle_28[3];
    Vec3f scale_34;
    u8 pad_40[0x04];
    u8 output_44;
    u8 pad_45[0x07];
} EffectCommon;

typedef struct EffectState EffectState;
typedef struct EffectPayload {
    EffectCommon common_00;
    EffectState *state_4C;
    u32 resource_50;
    s32 marker_54;
} EffectPayload;

typedef struct EffectTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    EffectPayload *payload_24;
} EffectTask;

typedef struct BattleOrbitingEffectTaskOwnerState {
    u8 pad_000[0xF0];
    s32 flags_F0;
    u8 pad_0F4[0xF8];
    s32 flags_1EC;
} BattleOrbitingEffectTaskOwnerState;

typedef struct BattleOrbitingEffectTaskOwnerPayload {
    u8 pad_00[0x4C];
    BattleOrbitingEffectTaskOwnerState *state_4C;
} BattleOrbitingEffectTaskOwnerPayload;

typedef struct EffectState {
    s16 frame_00;
    s16 count_02;
    f32 angle_04;
    GuestPtr owner_08;
    GuestPtr attachment_0C;
    f32 fade_10;
    s16 computed_14;
    u8 pad_16[0x02];
    f32 phase_18;
    Vec3f position_1C;
    GuestPtr handle_28;
    EffectHeader header_2C;
    s16 start_40;
    s16 motion_start_42;
    s16 duration_44;
    s16 fade_start_46;
    s16 fade_in_48;
    s16 fade_out_4A;
    s16 parameter_4C;
    u8 pad_4E[0x02];
    Vec3f base_50;
    Vec3f initial_angle_5C;
    Vec3f initial_scale_68;
    u8 transform_74[0x100];
    s16 transform_start_174;
    s16 transform_end_176;
    f32 angle_step_178;
    Vec3f angle_step_17C;
    f32 scale_188;
    s16 pair_18C[2];
    f32 phase_step_190;
    s16 angle_start_194;
    s16 angle_end_196;
    s16 spawn_interval_198;
    s16 child_duration_19A;
    s16 render_value_19C;
    s16 owner_flag_mode_19E;
} EffectState;

typedef struct ChildInit {
    EffectHeader header_00;
    Vec3f base_14;
    f32 fade_20;
    s16 computed_24;
    u8 pad_26[0x02];
    f32 phase_28;
    s16 render_value_2C;
    u8 pad_2E[0x02];
} ChildInit;

typedef struct ChildState {
    s16 frame_00;
    s16 start_02;
    s16 duration_04;
    u8 pad_06[0x02];
    f32 fade_step_08;
    GuestPtr owner_0C;
    GuestPtr attachment_10;
    u32 handle_14;
    ChildInit init_18;
} ChildState;

typedef struct RenderContext {
    u32 words[10];
} RenderContext;

typedef struct BattleCommandWeaponContTaskState {
    u8 pad_00[0xF0];
    u32 flags_F0;
    u8 pad_F4[0x70];
    f32 value_164;
} BattleCommandWeaponContTaskState;

typedef struct BattleCommandWeaponContTaskEntryPayload {
    u8 pad_00[0x4C];
    BattleCommandWeaponContTaskState *state_4C;
} BattleCommandWeaponContTaskEntryPayload;

typedef struct BattleCommandWeaponContTaskPayload {
    u16 count_00;
    u8 pad_02[6];
    GuestPtr entry_08;
    f32 delta_0C;
    f32 delta_10;
    u8 pad_14[0x1C];
    s16 start_30;
    s16 duration_30;
    s16 start_34;
    s16 duration_34;
} BattleCommandWeaponContTaskPayload;

typedef struct BattleCommandWeaponContTaskNode {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0xA];
    BattleCommandWeaponContTaskPayload *payload_24;
} BattleCommandWeaponContTaskNode;

typedef struct BattleWeaponEffectControllerTaskHead {
    u32 word_00;
    u32 word_04;
    u32 word_08;
    u32 word_0C;
    u32 mode_10;
} BattleWeaponEffectControllerTaskHead;

typedef struct BattleWeaponEffectControllerTaskParams {
    BattleWeaponEffectControllerTaskHead head;
    f32 extra_14[3];
    f32 value_20;
    /* Retail copies these twelve unwritten trailing bytes with the record. */
    u8 trailing_24[12];
} BattleWeaponEffectControllerTaskParams;

typedef struct BattleWeaponEffectControllerTaskState {
    u8 pad_00[0x02];
    s16 field_02;
    s16 kind_04;
    u8 pad_06[0x02];
    u32 flags_04_unused;
    GuestPtr data_0C;
    GuestPtr copy_10;
    u32 handle_14;
    BattleWeaponEffectControllerTaskParams params_18;
} BattleWeaponEffectControllerTaskState;

typedef struct BattleWeaponEffectControllerTaskSource {
    u32 pad_00;
    u32 flags_04;
    GuestPtr data_08;
    GuestPtr data_0C;
    f32 value_10;
    u8 pad_14[0x04];
    BattleWeaponEffectControllerTaskHead head_18;
    u8 pad_2C[0x04];
    f32 extra_30[3];
} BattleWeaponEffectControllerTaskSource;

typedef struct BattleWeaponEffectControllerTaskHeader {
    u8 pad_00[0x10];
    GuestPtr table_10;
    u8 pad_14[0x4C - 0x14];
} BattleWeaponEffectControllerTaskHeader;

typedef struct BattleWeaponEffectControllerTaskMiddle {
    BattleWeaponEffectControllerTaskHeader header;
    BattleWeaponEffectControllerTaskSource *source_4C;
} BattleWeaponEffectControllerTaskMiddle;

typedef struct BattleWeaponEffectControllerTaskNewMiddle {
    BattleWeaponEffectControllerTaskHeader header;
    BattleWeaponEffectControllerTaskState *state_4C;
} BattleWeaponEffectControllerTaskNewMiddle;

typedef struct BattleWeaponEffectControllerTaskPayload {
    u16 count_00;
    u8 pad_02[2];
    GuestPtr arg_04;
    GuestPtr entry_08;
    f32 delta_0C;
    f32 delta_10;
    u8 pad_14[0x10];
    s16 spawn_start_24;
    s16 spawn_end_26;
    s16 spawn_interval_28;
    s16 spawn_kind_2A;
    s16 event_2C;
    s16 event_2E;
    s16 start_30;
    s16 duration_30;
    s16 start_34;
    s16 duration_34;
    s16 arg_38;
} BattleWeaponEffectControllerTaskPayload;

typedef struct BattleWeaponEffectControllerTaskNode {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0xA];
    BattleWeaponEffectControllerTaskPayload *payload_24;
} BattleWeaponEffectControllerTaskNode;

typedef struct BattleWeaponEffectControllerTaskNewNode {
    u8 pad_00[0x24];
    BattleWeaponEffectControllerTaskNewMiddle *middle_24;
} BattleWeaponEffectControllerTaskNewNode;

typedef struct BattleTrailCopyTaskState {
    s16 count_00;
    s16 limit_02;
    s16 duration_04;
    u8 pad_06[2];
    f32 rate_08;
    GuestPtr resource_0C;
    GuestPtr resource_10;
    u32 handle_14;
    u8 pad_18[0x10];
    u32 flags_28;
    Vec3f position_2C;
    f32 value_38;
    s16 index_3C;
    u8 pad_3E[2];
    f32 value_40;
    s16 index_44;
    u8 pad_46[2];
} BattleTrailCopyTaskState;

typedef struct BattleTrailCopyTaskPayload {
    GuestPtr resource_00;
    u8 pad_04[4];
    GuestPtr resource_08;
    GuestPtr resource_0C;
    GuestPtr resource_10;
    u8 pad_14[2];
    s16 index_16;
    u8 pad_18[4];
    Vec3f position_1C;
    u8 pad_28[0x1C];
    u8 active_44;
    u8 pad_45[7];
    BattleTrailCopyTaskState *state_4C;
    u32 resource_50;
    u32 resource_54;
} BattleTrailCopyTaskPayload;

typedef struct BattleTrailCopyTaskNode {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0xA];
    BattleTrailCopyTaskPayload *payload_24;
} BattleTrailCopyTaskNode;

typedef struct BattleTargetSweepTaskPayload {
    u16 frame_00;
    u8 pad_02[2];
    GuestPtr owner_04;
    GuestPtr transform_08;
    s8 occupied_0C[14];
    s16 argument_1A;
    s16 argument_1C;
    u8 pad_1E[2];
    s32 triggered_20;
    u8 pad_24[6];
    s16 sync_flags_2A;
    u8 pad_2C[8];
    s32 options_34;
    s16 start_38;
    s16 end_3A;
    s16 resource_value_3C;
    u8 pad_3E[2];
    Vec3f position_40;
    Vec3f velocity_4C;
    u32 flags_58;
} BattleTargetSweepTaskPayload;

typedef struct BattleTargetSweepTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleTargetSweepTaskPayload *payload_24;
} BattleTargetSweepTaskTask;

typedef struct VisibilityState {
    u8 pad_00[0x3C];
    u32 flags_3C;
} VisibilityState;

typedef struct BattleCharacterEnableActionStateSourceState {
    u8 pad_00[0x5A];
    u8 index_5A;
} BattleCharacterEnableActionStateSourceState;

typedef struct BattleCharacterEnableActionStateSourceOwner {
    u8 pad_00[0x4C];
    BattleCharacterEnableActionStateSourceState* state_4C;
} BattleCharacterEnableActionStateSourceOwner;

typedef struct BattleCommandMotionPauseTaskState {
    u8 pad_00[0x50];
    u32 flags_50;
    u8 pad_54[0x98];
    u32 flags_EC;
} BattleCommandMotionPauseTaskState;

typedef struct BattleCommandMotionPauseTaskChild BattleCommandMotionPauseTaskChild;
typedef struct BattleCommandMotionPauseTaskChild {
    u8 pad_00[0x4C];
    BattleCommandMotionPauseTaskState *state_4C;
} BattleCommandMotionPauseTaskChild;

typedef struct BattleCommandMotionPauseTaskPayload {
    s16 count_00;
    u8 pad_02[2];
    GuestPtr owner_04;
    u8 pad_08[0x5C];
    u32 flags_64;
    s16 limit_68;
    s16 limit_6A;
    u8 pad_6C[0xB8];
} BattleCommandMotionPauseTaskPayload;

typedef struct BattleCommandMotionPauseTaskNode {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0xA];
    BattleCommandMotionPauseTaskPayload *payload_24;
} BattleCommandMotionPauseTaskNode;

typedef struct Related { u8 unknown0[0x154]; GuestPtr model; u8 unknown158[0x99]; u8 color; } Related;

typedef struct ContextData { u8 unknown0[0x4c]; Related *related; } ContextData;

typedef struct Child {
 s16 tick; u8 unknown2[2]; GuestPtr context; GuestPtr transform; u32 unknownC;
 u32 flags; u8 fadeStep; u8 unknown15; s16 value; GuestPtr historyA,historyB;
 u8 owner20[8]; u32 handle; u32 unknown2C; u32 renderFlags;
 s16 start,end,fadeDiv,count,period,transformIndex;
 Vec3f endpointA,endpointB,anchor;
 u8 alpha,r,g,b; u32 unknown68; s16 drawArgument; u8 unknown6E[2];
} Child;

typedef struct BattleTrailRibbonTaskPayload { u8 unknown0[8]; GuestPtr resource; u8 unknownC[0x40]; Child *child; u32 handle; int value; } BattleTrailRibbonTaskPayload;

typedef struct BattleTrailRibbonTaskTask { u8 unknown0[0x18]; u8 flags,state; u8 unknown1A[6]; float depth; BattleTrailRibbonTaskPayload *payload; } BattleTrailRibbonTaskTask;

typedef struct DrawRecord { u32 unknown0; Vec3f points[4]; s16 value; u8 unknown36[2]; u32 field38; ColorBytes colors[4]; u8 unknown4C[0x10]; void *resource; } DrawRecord;

typedef struct RenderState { u32 flags; int identifier; u32 value8; float values[4]; u32 value1C,value20,value24; } RenderState;

typedef struct CurveDescriptor { void *unused0; int *count; void *unused8; } CurveDescriptor;

typedef char check_child_size[(sizeof(Child)==0x70)?1:-1];

typedef char check_draw_size[(sizeof(DrawRecord)==0x68)?1:-1];

typedef char check_state_size[(sizeof(RenderState)==0x28)?1:-1];

typedef struct BattleShatterTaskParticle {
    u8 pad_00[0x18];
    f32 x_18;
    f32 y_1C;
    f32 z_20;
    f32 dx_24;
    f32 dy_28;
    f32 dz_2C;
    f32 rx_30;
    f32 ry_34;
    f32 rz_38;
} BattleShatterTaskParticle;

typedef struct BattleShatterTaskEmitter {
    s16 counter_00;
    u8 pad_02[0x02];
    u8 vector_04[0x0C];
    f32 rate_10;
    s16 count_14;
    s16 limit_16;
    f32 value_18;
    f32 step_1C;
    u32 count_20;
    GuestPtr particles_24;
    GuestPtr field_28;
    u32 resource_2C;
    s32 mode_30;
    u8 record_34[0x04];
} BattleShatterTaskEmitter;

typedef struct BattleShatterTaskPayload {
    GuestPtr object_00;
    u8 pad_04[0x04];
    GuestPtr context_08;
    u8 pad_0C[0x10];
    u8 transform_1C[0x0C];
    s32 angle_28;
    s32 angle_2C;
    s32 angle_30;
    u8 vector_34[0x18];
    BattleShatterTaskEmitter *emitter_4C;
    u32 resource_50;
    s32 marker_54;
} BattleShatterTaskPayload;

typedef struct BattleShatterTaskNode {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleShatterTaskPayload *payload_24;
} BattleShatterTaskNode;

typedef struct BattleFourPointQuadTaskOwner {
    u8 pad_00[0x08];
    u32 resource_08;
    u8 pad_0C[0x04];
    u32 flags_10;
    s16 value_14;
    s16 value_16;
    s16 value_18;
    s16 value_1A;
    s16 value_1C;
    s16 value_1E;
    u8 pad_20[0x0C];
    float value_2C;
    float value_30;
    float value_34;
    s16 value_38;
    s16 value_3A;
    u8 pad_3C[0x40];
    s16 value_7C;
    s16 value_7E;
} BattleFourPointQuadTaskOwner;

typedef struct BattleFourPointQuadTaskItem {
    s16 frame;
    s16 count;
    s16 value_04;
    u8 pad_06[0x02];
    GuestPtr context_08;
    float progress;
    s16 values_10[8];
    Vec3f vectors_20[4];
    GuestPtr owner_50;
} BattleFourPointQuadTaskItem;

typedef struct BattleFourPointQuadTaskPayload {
    u8 pad_00[0x08];
    GuestPtr context_08;
    u8 pad_0C[0x28];
    Vec3f vector_34;
    u8 pad_40[0x0C];
    BattleFourPointQuadTaskItem *item_4C;
    u32 resource_50;
    int marker_54;
} BattleFourPointQuadTaskPayload;

typedef struct BattleFourPointQuadTaskNode {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleFourPointQuadTaskPayload *payload_24;
} BattleFourPointQuadTaskNode;

typedef struct BattleCommandCharaColorTaskOwner {
    u8 pad_00[0x06];
    s16 flags_06;
    u8 pad_08[0x08];
    u8 alpha_10;
    u8 red_11;
    u8 green_12;
    u8 blue_13;
    f32 initial_14;
    f32 limit_18;
    f32 rate_in_1C;
    f32 rate_out_20;
    s16 in_start_24;
    s16 in_end_26;
    s16 out_start_28;
    s16 out_end_2A;
} BattleCommandCharaColorTaskOwner;

typedef struct BattleCommandCharaColorTaskTarget {
    u8 pad_000[0x164];
    f32 scale_164;
    u8 pad_168[0x2C];
    s32 active_194;
    u32 colour_198;
    f32 value_19C;
} BattleCommandCharaColorTaskTarget;

typedef struct BattleCommandCharaColorTaskHolder {
    u8 pad_00[0x4C];
    BattleCommandCharaColorTaskTarget *target_4C;
} BattleCommandCharaColorTaskHolder;

typedef struct BattleCommandCharaColorTaskPayload {
    u16 frame_00;
    s16 mode_02;
    s32 flags_04;
    GuestPtr object_08;
    GuestPtr owner_0C;
} BattleCommandCharaColorTaskPayload;

typedef struct BattleCommandCharaColorTaskNode {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleCommandCharaColorTaskPayload *payload_24;
} BattleCommandCharaColorTaskNode;

typedef struct BattleEffectCopyTextureToCharacterList {
    GuestPtr entries_00;
    u32 count_04;
} BattleEffectCopyTextureToCharacterList;

typedef struct BattleEffectCopyTextureToCharacterTarget {
    u8 pad_000[0x1F4];
    GuestPtr list_1F4;
} BattleEffectCopyTextureToCharacterTarget;

typedef struct BattleEffectCopyTextureToCharacterOwner {
    u8 pad_00[0x08];
    u32 resource_08;
} BattleEffectCopyTextureToCharacterOwner;

typedef struct BattleEffectCopyTextureToCharacterPayload {
    u8 pad_00[0x08];
    GuestPtr list_08;
    u8 pad_0C[0x40];
    void *record_4C;
    u32 resource_50;
    s32 marker_54;
} BattleEffectCopyTextureToCharacterPayload;

typedef struct BattleEffectCopyTextureToCharacterRecord {
    GuestPtr object_00;
    GuestPtr owner_04;
} BattleEffectCopyTextureToCharacterRecord;

typedef struct BattleEffectCopyTextureToCharacterNode {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleEffectCopyTextureToCharacterPayload *payload_24;
} BattleEffectCopyTextureToCharacterNode;

typedef struct BattleEffectBroadcastToRelatedRecord {
    u8 kind_00;
    u8 pad_01[0x59];
    u8 kind_5A;
    u8 pad_5B[0x91];
    s32 flags_EC;
} BattleEffectBroadcastToRelatedRecord;

typedef struct BattleEffectBroadcastToRelatedPayload {
    u8 pad_00[0x4C];
    BattleEffectBroadcastToRelatedRecord *record_4C;
} BattleEffectBroadcastToRelatedPayload;

_Static_assert(sizeof(BattleScrollingOverlayTaskState) == 0x18, "the work record is 0x18 retail bytes");
_Static_assert(__builtin_offsetof(BattleScrollingOverlayTaskPayload, state_4C) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleScrollingOverlayTaskPayload, model_50) == 0x58, "the retail tail is at host +0x58");
_Static_assert(__builtin_offsetof(BattleScrollingOverlayTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleCharacterDrawWithEffectColourLocal) == 0x28, "the render-state record draw_context_fill_defaults fills is 0x28 bytes");
_Static_assert(__builtin_offsetof(BattleCharacterDrawWithEffectColourObject, transform_x) == 0x28, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCharacterDrawWithEffectColourObject, state) == 0x44, "retail +0x44");
_Static_assert(__builtin_offsetof(BattleCharacterDrawWithEffectColourObject, data) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCharacterDrawWithEffectColourData, mode_table) == 0xDC, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCharacterDrawWithEffectColourData, resource) == 0x158, "state +0x158");
_Static_assert(__builtin_offsetof(BattleCharacterDrawWithEffectColourData, input) == 0x164, "state +0x164");
_Static_assert(sizeof(Entry) == 0x3C, "a fragment record is 0x3C retail bytes");
_Static_assert(__builtin_offsetof(State, resource) == 0x38, "the piece record keeps retail offsets (battle_falling_model_piece_task)");
_Static_assert(__builtin_offsetof(State, entries) == 0x50, "retail +0x50");
_Static_assert(__builtin_offsetof(State, handle) == 0xD0, "retail +0xD0");
_Static_assert(sizeof(State) == 0xE8, "the piece record is 0xE8 retail bytes");
_Static_assert(sizeof(Payload) == sizeof(BattleObject), "the payload is a host battle object");
_Static_assert(__builtin_offsetof(Payload, state) == 0x50, "the piece record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(Payload, resource) == 0x58, "the retail tail is at host +0x58");
_Static_assert(__builtin_offsetof(Settings, entries) == 0x24, "the emitter keeps retail offsets");
_Static_assert(__builtin_offsetof(Owner, settings) == 0x50, "the emitter is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(Task, payload) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleFragmentsDrawContainer) == 8, "the fragment container keeps its retail 8 bytes");
_Static_assert(sizeof(BattleFragmentsDrawEntry) == 0x3C, "a fragment record is 0x3C retail bytes");
_Static_assert(sizeof(BattleFragmentsSetScatterDirectionsContainer) == 8, "the fragment container keeps its retail 8 bytes");
_Static_assert(sizeof(BattleFragmentsSetScatterDirectionsEntry) == 0x3C, "a fragment record is 0x3C retail bytes");
_Static_assert(sizeof(BattleFragmentsFreeEntry) == 0x3C, "a fragment record is 0x3C retail bytes");
_Static_assert(sizeof(Output) == 8, "the fragment container keeps its retail 8 bytes");
_Static_assert(sizeof(OutputRecord) == 0x3C, "a fragment record is 0x3C retail bytes");
_Static_assert(sizeof(struct BattleFragmentsFillFromTreeNode) == 0x34, "a Ninja object is 0x34 retail bytes");
_Static_assert(__builtin_offsetof(struct BattleFragmentsFillFromTreeNode, x2) == 0x20, "the scale is retail +0x20");
_Static_assert(sizeof(BattleFragmentsBuildFromModelNode) == 8, "the fragment container keeps its retail 8 bytes");
_Static_assert(sizeof(struct BattleFragmentsCountInTreeSource) == 0x34, "a Ninja object is 0x34 retail bytes");
_Static_assert(sizeof(Polygon) == 0x3C, "a fragment record is 0x3C retail bytes");
_Static_assert(__builtin_offsetof(Polygon, center) == 0x18, "the centre is retail +0x18");
_Static_assert(sizeof(BattleNinjaCopyFirstChunkVertexInput) == 8, "the Ninja object's model word is at retail +0x04");
_Static_assert(sizeof(BattleShatterSpawnTaskInput) == 0x4C, "the model reference is 0x4C retail bytes");
_Static_assert(__builtin_offsetof(BattleShatterSpawnTaskPayload, child) == 0x50, "the emitter is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleShatterSpawnTaskChild, matrix) == 0x28, "the emitter keeps retail offsets");
_Static_assert(sizeof(BattleShatterSpawnTaskChild) == 0x44, "the emitter is 0x44 retail bytes");
_Static_assert(__builtin_offsetof(BattleShatterSpawnTaskNode, payload) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleTrailTaskSpawnFromRecordRecord, header_1C) == 0x1C, "the projectile record keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleTrailTaskSpawnFromRecordRecord, limit_AA) == 0xAA, "retail +0xAA");
_Static_assert(sizeof(BattleTrailTaskSpawnFromRecordState) == 0x48, "the trail record is 0x48 retail bytes");
_Static_assert(sizeof(BattleTrailTaskSpawnFromRecordPayload) == sizeof(BattleObject), "the payload is a host battle object");
_Static_assert(__builtin_offsetof(BattleTrailTaskSpawnFromRecordPayload, record_4C) == 0x50, "the record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleTrailTaskSpawnFromRecordTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleTrailTaskSpawnFromPayloadRecord, source_1C) == 0x1C, "the source record keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleTrailTaskSpawnFromPayloadCommon, position_1C) == 0x1C, "the model reference keeps retail offsets");
_Static_assert(sizeof(BattleTrailTaskSpawnFromPayloadState) == 0x48, "the trail record is 0x48 retail bytes");
_Static_assert(sizeof(BattleTrailTaskSpawnFromPayloadPayload) == sizeof(BattleObject), "the payload is a host battle object");
_Static_assert(__builtin_offsetof(BattleTrailTaskSpawnFromPayloadPayload, record_4C) == 0x50, "the record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleTrailTaskSpawnFromPayloadTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleTrailTaskSpawnFromRecordFieldsRecord, header_1C) == 0x1C, "the effect record keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleTrailTaskSpawnFromRecordFieldsRecord, limit_1BA) == 0x1BA, "retail +0x1BA");
_Static_assert(sizeof(BattleTrailTaskSpawnFromRecordFieldsState) == 0x48, "the trail record is 0x48 retail bytes");
_Static_assert(sizeof(BattleBeamEffectTaskChild) == 0x40, "the work record is 0x40 retail bytes");
_Static_assert(__builtin_offsetof(BattleBeamEffectTaskChild, matrix_38) == 0x38, "the work record keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleBeamEffectTaskPayload, child_4C) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleBeamEffectTaskPayload, helper_50) == 0x58, "the retail tail is at host +0x58");
_Static_assert(__builtin_offsetof(BattleBeamEffectTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleBeamEffectTaskContext, snapshot_value) == 0x1C, "battle_draw_wavy_line's view: the texture word at +0x1C");
_Static_assert(__builtin_offsetof(BattleBeamEffectTaskContext, flags) == 0x20, "battle_draw_wavy_line's view: flags at +0x20");
_Static_assert(__builtin_offsetof(BattleBeamEffectTaskContext, multiplier_4A) == 0x42, "battle_draw_wavy_line's view: +0x42");
_Static_assert(__builtin_offsetof(BattleBeamEffectTaskContext, matrix_4C) == 0x48, "battle_draw_wavy_line's host view: the point buffer pointer at +0x48");
_Static_assert(sizeof(BattleTextureFlashTaskConfig) == 0x128, "the params copy is 0x128 retail bytes");
_Static_assert(sizeof(BattleTextureFlashTaskState) == 0x1C, "the work record is 0x1C retail bytes");
_Static_assert(__builtin_offsetof(BattleTextureFlashTaskPayload, state_4C) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleTextureFlashTaskPayload, model_50) == 0x58, "the retail tail is at host +0x58");
_Static_assert(__builtin_offsetof(BattleTextureFlashTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleCharacterColourFlashTaskPayload) == 0x64, "the payload is 0x64 retail bytes (battle_command_putcopymodel_start)");
_Static_assert(__builtin_offsetof(BattleCharacterColourFlashTaskPayload, resource) == 0x60, "the payload keeps retail offsets");
_Static_assert(__builtin_offsetof(Object, vector) == 0x1C, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(Object, data) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(Data, resource) == 0x158, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(Data, alternate) == 0x1F4, "state +0x1F4");
_Static_assert(__builtin_offsetof(BattleCharacterColourFlashTaskTask, payload) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(OwnerPayload, fallback) == 0x48, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(OwnerPayload, state) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleTextureAnimationEffectTaskPayload, state) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleTextureAnimationEffectTaskState) == 0x124, "the work record is 0x124 retail bytes");
_Static_assert(__builtin_offsetof(BattleTextureAnimationEffectTaskOwner, payload) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleTextureAnimationEffectTaskTask, payload) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(EffectCommon) == 0x4C, "the model reference is 0x4C retail bytes");
_Static_assert(__builtin_offsetof(EffectCommon, position_1C) == 0x1C, "retail +0x1C");
_Static_assert(sizeof(EffectPayload) == sizeof(BattleObject), "the payload is a host battle object");
_Static_assert(__builtin_offsetof(EffectPayload, state_4C) == 0x50, "the record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(EffectPayload, resource_50) == 0x58, "the retail tail is at host +0x58");
_Static_assert(__builtin_offsetof(EffectTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleOrbitingEffectTaskOwnerPayload, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(struct EffectState, header_2C) == 0x2C, "the record keeps retail offsets");
_Static_assert(__builtin_offsetof(struct EffectState, transform_74) == 0x74, "retail +0x74");
_Static_assert(sizeof(struct EffectState) == 0x1A0, "the record is 0x1A0 retail bytes");
_Static_assert(sizeof(ChildState) == 0x48, "the trail record is 0x48 retail bytes");
_Static_assert(__builtin_offsetof(struct BattleCommandWeaponContTaskPayload, start_30) == 0x30, "the payload keeps retail offsets (battle_command_weapon_cont_start allocates 0x3C)");
_Static_assert(__builtin_offsetof(struct BattleCommandWeaponContTaskState, value_164) == 0x164, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(struct BattleCommandWeaponContTaskNode, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleWeaponEffectControllerTaskPayload) == 0x3C, "the payload is 0x3C retail bytes (battle_command_weapon_cont_start)");
_Static_assert(__builtin_offsetof(BattleWeaponEffectControllerTaskPayload, spawn_start_24) == 0x24, "the payload keeps retail offsets");
_Static_assert(sizeof(BattleWeaponEffectControllerTaskState) == 0x48, "the trail record is 0x48 retail bytes");
_Static_assert(__builtin_offsetof(BattleWeaponEffectControllerTaskSource, head_18) == 0x18, "the attachment's record keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleWeaponEffectControllerTaskSource, extra_30) == 0x30, "retail +0x30");
_Static_assert(__builtin_offsetof(struct BattleWeaponEffectControllerTaskMiddle, source_4C) == 0x50, "the record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleWeaponEffectControllerTaskNewMiddle, state_4C) == 0x50, "the record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(struct BattleWeaponEffectControllerTaskNode, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleTrailCopyTaskState) == 0x48, "the trail record is 0x48 retail bytes");
_Static_assert(__builtin_offsetof(BattleTrailCopyTaskState, flags_28) == 0x28, "the trail record keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleTrailCopyTaskPayload, position_1C) == 0x1C, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleTrailCopyTaskPayload, state_4C) == 0x50, "the record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleTrailCopyTaskPayload, resource_50) == 0x58, "the retail tail is at host +0x58");
_Static_assert(__builtin_offsetof(BattleTrailCopyTaskNode, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleTargetSweepTaskPayload) == 0x5C, "the payload is 0x5C retail bytes (battle_command_colision_box_start)");
_Static_assert(__builtin_offsetof(BattleTargetSweepTaskPayload, occupied_0C) == 0x0C, "the payload keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleTargetSweepTaskPayload, position_40) == 0x40, "retail +0x40");
_Static_assert(__builtin_offsetof(BattleTargetSweepTaskTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(struct BattleCommandMotionPauseTaskPayload, limit_6A) == 0x6A, "the payload keeps retail offsets");
_Static_assert(__builtin_offsetof(struct BattleCommandMotionPauseTaskState, flags_EC) == 0xEC, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(struct BattleCommandMotionPauseTaskChild, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(struct BattleCommandMotionPauseTaskNode, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleShatterTaskParticle) == 0x3C, "a fragment record is 0x3C retail bytes");
_Static_assert(__builtin_offsetof(BattleShatterTaskEmitter, count_20) == 0x20, "the emitter keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleShatterTaskEmitter, resource_2C) == 0x2C, "retail +0x2C");
_Static_assert(__builtin_offsetof(BattleShatterTaskEmitter, record_34) == 0x34, "retail +0x34");
_Static_assert(__builtin_offsetof(BattleShatterTaskPayload, transform_1C) == 0x1C, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleShatterTaskPayload, emitter_4C) == 0x50, "the emitter is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleShatterTaskPayload, resource_50) == 0x58, "the retail tail is at host +0x58");
_Static_assert(__builtin_offsetof(BattleShatterTaskNode, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(__builtin_offsetof(BattleFourPointQuadTaskOwner, flags_10) == 0x10, "the params keep retail offsets");
_Static_assert(__builtin_offsetof(BattleFourPointQuadTaskOwner, value_7C) == 0x7C, "params +0x7C");
_Static_assert(sizeof(BattleFourPointQuadTaskItem) == 0x54, "the work record is 0x54 retail bytes");
_Static_assert(__builtin_offsetof(BattleFourPointQuadTaskPayload, vector_34) == 0x34, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleFourPointQuadTaskPayload, item_4C) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleFourPointQuadTaskPayload, resource_50) == 0x58, "the retail tail is at host +0x58");
_Static_assert(__builtin_offsetof(BattleFourPointQuadTaskNode, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleCommandCharaColorTaskPayload) == 0x10, "battle_command_chara_color_start allocates the payload at 0x10 retail bytes");
_Static_assert(__builtin_offsetof(BattleCommandCharaColorTaskTarget, value_19C) == 0x19C, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(BattleCommandCharaColorTaskHolder, target_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCommandCharaColorTaskNode, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleEffectCopyTextureToCharacterList) == 8, "a texture list keeps its retail 8 bytes");
_Static_assert(__builtin_offsetof(BattleEffectCopyTextureToCharacterTarget, list_1F4) == 0x1F4, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleEffectCopyTextureToCharacterPayload, record_4C) == 0x50, "the record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleEffectCopyTextureToCharacterPayload, resource_50) == 0x58, "the retail tail is at host +0x58");
_Static_assert(sizeof(BattleEffectCopyTextureToCharacterRecord) == 8, "the work record is 8 retail bytes");
_Static_assert(__builtin_offsetof(BattleEffectCopyTextureToCharacterNode, payload_24) == 0x28, "slot 0 of the host task header (task.h)");

extern Vec3f battle_orbit_direction;
extern u8 battle_fragment_vertex_strides[];
extern SkiesTask *battle_character_tasks[];
extern BattleGlobals battle_state;
extern u32 battle_debug_flags;
extern SkiesTask *battle_debug_root;

extern void battle_stage_set_flag_1000000(int enable);
extern int battle_ma_model_find_first(SkiesTask **out);
extern u32 battle_palette_colour(u8,int,ColorBytes*);
extern int battle_character_attachment_task(void *obj, SkiesTask **out, s16 mode);
extern s16 battle_texture_find_tk_or_tx(Table *table);
extern void battle_characters_clear_control_flag(void);
extern s32 battle_grid_character_at(Vec3f *position, s8 mode);
extern s32 battle_point_xz_within_67_5(Vec3f *position);
extern void battle_character_pop_draw_context(void);
extern void battle_character_finish_history_entry(BattleState *object);
extern s32 battle_characters_on_opposite_sides(s32 index, SkiesTask *owner);
extern s32 battle_actor_state_byte_equals(s32 index, SkiesTask *owner);
extern void battle_object_copy_registry_position(void *source, Vec3f *destination);
extern void battle_character_aim_at_last_node(void *source, void *destination, void *context);
extern void battle_object_local_to_world(Vec3f *input, Vec3f *output, void *object);
extern void battle_actor_effective_mode(SkiesTask *owner, s16 *first, s16 *second);
extern void battle_object_prepare_update(SkiesTask *owner, s16 first, s16 second, s32 helper_flag);
extern SkiesTask *battle_character_find_by_id_or_first(u8 index);
extern void battle_effect_draw_quad(int direct, EffectPayload *payload, s16 computed, f32 fade, void *value, s16 render_value, int mode);
extern void battle_draw_quad_record(BattleDrawFadedQuadInput *input);
extern void battle_ribbon_submit_segment(DrawRecord*,s16);
extern void battle_draw_quad(BattleScrollingOverlayTaskQuad *quad);
extern void battle_preset_copy_eight(s16 *destination, s16 preset_index);
extern void battle_draw_record_quad(BattleDrawWavyLineRecord *);
extern void battle_draw_axis_marker(void *destination, s32 value, s32 radius);
extern void battle_model_reference_draw_blended(EffectPayload *payload, s16 computed, void *resource, EffectAnimation *animation, void *frame, f32 phase);
extern void battle_model_reference_draw_with_motion(EffectPayload *payload, s16 computed, void *resource, EffectAnimation *animation, f32 phase, void *frame);
extern void battle_texture_list_copy_entry(Table *destination, u16 destination_index, Table *source, u16 source_index);
extern void battle_model_dispatch_animation(void *resource, void *table, f32 value, int state);
extern void battle_model_dispatch_op2_scalar_alt(void *resource, void *table, f32 value, u8 state);
extern s32 battle_render_get_submit_flags(void);
extern void battle_render_set_submit_flags(s32 mode);
extern int battle_command_task_abort_check(void *config, u8 *state);
extern void battle_stage_fades_reset(void);
extern Task *battle_task_node_create_counted(void (*callback)(Task *));
extern int battle_effect_flags_to_render_mode(u32 flags);
extern void battle_effect_render_context_init(RenderContext *context, f32 fade, u32 flags, u8 *output);
extern void battle_effect_attachment_matrix_free(u32 flags, void *object, u32 index, void **handle);
extern void battle_effect_attachment_matrix_create(u32 flags, void *object, u32 index, void **handle);
extern s16 battle_effect_keyframe_value(s16 counter, void *table, s16 start, s16 end);
extern void battle_falling_model_piece_task(Task *task);
extern int fade_value_step_toward_minus_one(float *, s16);
extern void battle_object_submit_glow(void *state);
extern void battle_camera_offset_rotated_by_distance(Vec3f *output, Vec3f *position, Vec3f *direction, f32 unused, f32 angle, f32 scale);
extern void battle_point_transform_optional(void *source, void *destination, void *handle);
extern void battle_camera_project_distance_signed(Vec3f *, BattleDrawWavyLineState *, f32 *, f32, f32);
extern void arena_allocate_filled(void *out, int size, int value_wide);
extern void battle_model_record_read_chunk_value(void *object, void *destination, int mode, int value);
extern void battle_mld_file_id_release(u32 model);
extern void battle_mld_add_reference(u32 model);
extern void vec3_pair_move_toward_each_other(Vec3f*,Vec3f*,float);
extern void battle_vector_copy(const Vec3f *source, Vec3f *dest);
extern void battle_vector_normalise(BattleFragmentsSetScatterDirectionsVector *vector);
extern void ninja_records_apply_selection_bitset(u8 *src, u8 *resource, s16 count, u32 *selection, s16 limit);
extern void battle_object_operation_return_one(void *object, void *destination);
extern s32 battle_character_start_action_motion(SkiesTask *object, s32 action, s32 slot);
extern void battle_motion_matrix_suspend_or_resume(void *data);
extern void battle_motion_matrix_remove_by_node(void *destination, void *source, u16 value);
extern s32 battle_motion_matrix_push(void *destination, void *source, u16 value, u8 mode);
extern void battle_stage_start_fade_bit30(u32 value);
extern void battle_stage_start_fade_bit31(u32 value);
extern void battle_stage_start_fade_bit28(u32 value);
extern void battle_stage_start_fade_bit29(u32 value);
extern void battle_stage_set_flag_4000000(int enable);
extern void battle_state_set_bit_800(void *resource, BattleCharacterDrawWithEffectColourLocal *local);
extern int draw_context_pop(int value);
extern s32 draw_context_push(BattleScrollingOverlayTaskRenderState *render);
extern void draw_context_init_default(BattleScrollingOverlayTaskRenderState *render);
extern void effect_draw_coloured_strip(BattleFragmentsDrawVertex *records, s32 count, s32 mode, s32 flags);
extern void effect_draw_textured_strip(void *resource, s32 index, BattleFragmentsDrawTexturedVertex *records, s32 count, s32 mode, s32 flags);
extern void debug_print_compiled_out(char *fmt, ...);
extern void arena_free_list0_clone(BattleScrollingOverlayTaskState *state);
extern void *arena_allocate_counted_flagged_list0(s32 count, s32 size);
extern void *arena_allocate_tracked(s32 size);
extern void sound_effect_play(s32 first, s32 second, s32 third);
extern s32 chunk_edit_find_next_chunk(u8, void *, void **, void **, s32, s32, s32);
extern void chunk_edit_set_texture_flags_file(void *object, int value);
extern void chunk_edit_first_drawable_chunk(void *handle, s16 *values, int mode);
extern s32 chunk_edit_find_nth_chunk(u8, void *, void **, u16);
extern s32 chunk_edit_find_chunk(u8 kind, const BattleNinjaCopyFirstChunkVertexInput* input, s16** cursor);
extern int game_rand(void);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern void curve_bezier_any_degree(Vec3f*,Vec3f*,CurveDescriptor*,float);
extern f32 angle_sine_16bit(int);
extern void render_matrix_transform_point(void *matrix, BattleFragmentsSetScatterDirectionsVector *input, BattleFragmentsSetScatterDirectionsVector *output);
extern void render_matrix_multiply(s32 matrix, void *callback);
extern void render_matrix_rotate_zyx(s32 matrix, s32 x, s32 y, s32 z);
extern void render_matrix_rotate_y(void *matrix, s32 angle);
extern void render_matrix_scale(s32 matrix, f32 x, f32 y, f32 z);
extern void render_matrix_translate(s32 matrix, f32 x, f32 y, f32 z);
extern void render_matrix_translate_by_vector(void *matrix, Vec3f *translation);
extern void render_matrix_set_identity(void *matrix);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void render_set_mirrored_wrap(u32 value);
extern void render_set_clamped_wrap(u32 value);
extern s32 render_texture_select_list(void *resource);
extern void *memcpy(void *destination, const void *source, unsigned int size);
extern void *memset(void *, int, unsigned int);

void battle_scrolling_overlay_task(BattleScrollingOverlayTaskTask *task);
u8 battle_parse_save_command_name(s8 *name, s32 *output);
void battle_character_draw_with_effect_colour(SkiesTask *context, void *resource, u8 *source, Vec3f *scale, u8 *color, Vec3f *position, s32 mode, f32 value, f32 limit, f32 weight);
void battle_draw_faded_quad(BattleDrawFadedQuadObject *object, Vec3f *position, void *resource, BattleDrawFadedQuadTexcoord *texcoords, f32 fade, Vec3f *scales);
void battle_render_set_blend_from_flags(u32 flags);
void battle_fragment_spawn_falling_piece(SkiesTask *parent, int index_wide, s32 enabled, const Callback *callback);
void battle_draw_wavy_line(BattleDrawWavyLineState *state);
void battle_fragments_draw(f32 alpha, BattleFragmentsDrawContainer *container);
void battle_fragments_set_scatter_directions(BattleFragmentsSetScatterDirectionsContainer *container, BattleFragmentsSetScatterDirectionsVector *source, BattleFragmentsSetScatterDirectionsVector *direction, void *matrix);
void battle_fragments_free(BattleFragmentsSetScatterDirectionsContainer *container);
int battle_ninja_count_texture_chunks(void *object);
s16 battle_fragments_fill_from_strips(Output *output, void *source, s32 *index);
void battle_fragments_fill_from_tree(void *output, BattleFragmentsFillFromTreeNode *node, void *index);
s32 battle_fragments_build_from_model(BattleFragmentsBuildFromModelNode *node, void *source, Vec3f *position, u32 *rotation, Vec3f *scale, void *callback);
void battle_fragments_count_in_tree(BattleFragmentsCountInTreeSource *source, BattleFragmentsBuildFromModelNode *node);
s32 battle_fragments_count_strip_triangles(s16 *input);
void battle_fragments_from_strip_list(s16 *input, Polygon *out, int *total, int flags_wide, void *source);
s32 battle_ninja_copy_first_chunk_vertex(const BattleNinjaCopyFirstChunkVertexInput* input, Vec3f* out, int index_wide);
void battle_shatter_spawn_task(BattleShatterSpawnTaskInput *input, void *optional_matrix, f32 value_10, s32 value_02, void *vector_source, int value_14_wide, int value_16_wide, s32 value_30, BattleShatterSpawnTaskSource *source, f32 value_18);
void matrix_translate_then_rotate(void *matrix, Vec3f *translation, MatrixTranslateThenRotateConfig *config);
void battle_trail_task_spawn_from_record(BattleTrailTaskSpawnFromRecordTask *task);
void battle_trail_task_spawn_from_payload(BattleTrailTaskSpawnFromPayloadTask *task);
void battle_trail_task_spawn_from_record_fields(BattleTrailTaskSpawnFromRecordTask *task);
void battle_beam_effect_task(BattleBeamEffectTaskTask *task);
void battle_texture_flash_task(BattleTextureFlashTaskTask *task);
void battle_character_colour_flash_task(BattleCharacterColourFlashTaskTask *task);
void battle_command_task_four_timed_actions(BattleCommandTaskFourTimedActionsTask *task);
void battle_texture_animation_effect_task(BattleTextureAnimationEffectTaskTask *task);
void battle_orbiting_effect_task(EffectTask *task);
void battle_command_weapon_cont_task(BattleCommandWeaponContTaskNode *node);
void battle_weapon_effect_controller_task(BattleWeaponEffectControllerTaskNode *node);
void battle_trail_copy_task(BattleTrailCopyTaskNode *node);
void battle_target_sweep_task(BattleTargetSweepTaskTask *task);
void battle_character_enable_action_state(SkiesTask* source);
void battle_command_motion_pause_task(BattleCommandMotionPauseTaskNode *node);
void battle_trail_ribbon_task(BattleTrailRibbonTaskTask *task);
void battle_shatter_task(BattleShatterTaskNode *node);
void battle_four_point_quad_task(BattleFourPointQuadTaskNode *node);
void battle_command_chara_color_task(BattleCommandCharaColorTaskNode *node);
void battle_effect_copy_texture_to_character(BattleEffectCopyTextureToCharacterNode *node);
void battle_effect_broadcast_to_related(void *first, void *second, SkiesTask *node, int exclude_wide, void *third);

/* --- 0x80046704: per-frame handler of a full-screen scrolling texture overlay --- */

#define BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state) ((BattleScrollingOverlayTaskConfig *)HOST((state)->config_14))

/*
 * Departure from the decomp: the payload is a host battle object
 * (battle_object.h): its texture word (+0x08) is a guest address in the retail
 * model reference, the work record is the host pointer at +0x50 and the retail tail
 * at host +0x58. The 0x18-byte work record keeps retail layout, so its params word
 * (+0x14) is a guest address.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Phase 0 references the params' model and records it in the payload tail. At the
 * start frame phase 1 sets the starting opacity. Phase 2 fades in and out, picks
 * the texture frame from the params' frame table (battle_effect_keyframe_value) and draws a 640x480
 * quad with the payload's texture (or none with params flag 0x200000), tinted by
 * the params colour and scrolled by the params steps (wrapping at +-0xFF), with
 * blend mode 0x1000 for model 0x19E15 and 0x5000 otherwise. Phases 0xF9/0xFA
 * release the model, free the work, kill the task and lower the pending count.
 */

void battle_scrolling_overlay_task(BattleScrollingOverlayTaskTask *task)
{
    BattleScrollingOverlayTaskPayload *payload = task->payload_24;
    BattleScrollingOverlayTaskState *state = payload->state_4C;
    BattleScrollingOverlayTaskRenderState render;
    BattleScrollingOverlayTaskQuad quad;
    s32 saved;

    switch (task->phase_19) {
    case 0:
        battle_mld_add_reference(BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->model_08);
        task->phase_19 = 1;
        task->payload_24->model_50 = BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->model_08;
        task->payload_24->marker_54 = -1;
    case 1:
        if (state->frame_00 < BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->start_14) {
            break;
        }
        if (state->frame_00 >= BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->fade_in_start_18) {
            if (BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->fade_in_1A != 0) {
                state->opacity_08 = -1.0f + 1.0f / (f32)BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->fade_in_1A;
            } else {
                state->opacity_08 = -1.0f;
            }
        } else {
            state->opacity_08 = -1.0f;
        }
        task->phase_19 = 2;
    case 2:
        if (state->frame_00 >= BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->fade_in_start_18 &&
            state->opacity_08 < 0.0f &&
            state->frame_00 < BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->end_16) {
            state->opacity_08 += 1.0f / (f32)BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->fade_in_1A;
            if (state->opacity_08 > 0.0f) {
                state->opacity_08 = 0.0f;
            }
        }
        if (state->frame_00 >= BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->end_16 &&
            BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->start_14 < BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->end_16) {
            if (BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->fade_out_1C != 0) {
                state->opacity_08 -= 1.0f / (f32)BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->fade_out_1C;
                if (state->opacity_08 <= -1.0f) {
                    state->opacity_08 = -1.0f;
                    task->phase_19 = 0xFA;
                }
            } else {
                task->phase_19 = 0xFA;
            }
        }
        state->transform_0C = battle_effect_keyframe_value(state->counter_02, (u8 *)BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state) + 0x1E,
                                          BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->transform_start_11E,
                                          BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->transform_end_120);
        draw_context_init_default(&render);
        if (BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->flags_10 & 0x20000000) {
            render.values[7] = 8;
            render.values[8] = 10;
        }
        if (draw_context_push(&render) != 0) {
            quad.x0 = 0;
            quad.y0 = 0;
            quad.x1 = 0x280;
            quad.y1 = 0x1E0;
            if (BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->flags_10 & 0x200000) {
                quad.resource = 0;
                state->transform_0C = 0;
            } else {
                quad.resource = HOST(payload->resource_08);
                if (state->transform_0C < 0) {
                    state->transform_0C = 0;
                }
            }
            quad.texture = state->transform_0C;
            quad.color0[0] = (s32)(255.0f * state->opacity_08) + 0xFF;
            quad.color0[1] = BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->red_128;
            quad.color0[2] = BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->green_127;
            quad.color0[3] = BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->blue_126;
            quad.color1[0] = (s32)(255.0f * state->opacity_08) + 0xFF;
            quad.color1[1] = BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->red_128;
            quad.color1[2] = BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->green_127;
            quad.color1[3] = BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->blue_126;
            quad.color2[0] = (s32)(255.0f * state->opacity_08) + 0xFF;
            quad.color2[1] = BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->red_128;
            quad.color2[2] = BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->green_127;
            quad.color2[3] = BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->blue_126;
            quad.color3[0] = (s32)(255.0f * state->opacity_08) + 0xFF;
            quad.color3[1] = BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->red_128;
            quad.color3[2] = BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->green_127;
            quad.color3[3] = BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->blue_126;
            state->offset_x_0E += BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->scroll_x_122;
            state->offset_y_10 += BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->scroll_y_124;
            if (state->offset_x_0E < -0xFF) {
                state->offset_x_0E = 0xFF;
            }
            if (state->offset_x_0E > 0xFF) {
                state->offset_x_0E = -0xFF;
            }
            if (state->offset_y_10 < -0xFF) {
                state->offset_y_10 = 0xFF;
            }
            if (state->offset_y_10 > 0xFF) {
                state->offset_y_10 = -0xFF;
            }
            quad.u0 = state->offset_x_0E;
            quad.v0 = state->offset_y_10;
            quad.u1 = quad.u0 + 0xFF;
            quad.v1 = quad.v0;
            quad.u2 = quad.u1;
            quad.v2 = quad.v0 + 0xFF;
            quad.u3 = quad.u0;
            quad.v3 = quad.v2;
            battle_render_set_blend_from_flags(0);
            saved = battle_render_get_submit_flags();
            switch (payload->model_50) {
            case 0x19E15:
                battle_render_set_submit_flags(0x1000);
                break;
            default:
                battle_render_set_submit_flags(0x5000);
                break;
            }
            battle_draw_quad(&quad);
            battle_render_set_submit_flags(saved);
            ((void (*)(void *))draw_context_pop)(0);
        }
        state->counter_02++;
        break;
    case 0xF9:
    case 0xFA:
        battle_mld_file_id_release(BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state)->model_08);
        arena_free_list0_clone(state);
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    }
    state->frame_00++;
    battle_command_task_abort_check(BATTLE_SCROLLING_OVERLAY_TASK_CONFIG(state), &task->phase_19);
}

/* --- 0x80046BB0: parses a save-command name --- */

/* Parses a save-command name: returns its kind (-1 → 0xFF for unknown) and
 * writes the numeric value encoded after the command letter. */
u8 battle_parse_save_command_name(s8 *name, s32 *output)
{
    s8 digits[] = "0123456789";
    s8 letters[] = "abgABG";
    s32 factor = 1000000;
    s32 value = 0;
    s32 kind = -1;
    s16 i, j;

    switch (name[0]) {
    case 'P':
    case 'p':
        kind = 3;
        break;
    case 'C':
    case 'c':
        return 0;
    case 'M':
    case 'm':
        for (j = 0; j < 3; ++j) {
            if (name[1] == letters[j] || name[1] == letters[j + 3]) {
                value += j * 1000;
                break;
            }
        }
        {
            s16 i;
            s32 factor = 100;

            for (i = 2; i < 5; ++i) {
                for (j = 0; j < 10; ++j) {
                    if (digits[j] == name[i]) {
                        value += factor * j;
                        break;
                    }
                }
                factor /= 10;
            }
        }
        value += 10000000;
        kind = 0;
        break;
    case 'E':
    case 'e':
        for (i = 1; i < 8; ++i) {
            for (j = 0; j < 10; ++j) {
                if (digits[j] == name[i]) {
                    value += factor * j;
                    break;
                }
            }
            factor /= 10;
        }
        kind = 1;
        break;
    case 'F':
    case 'f':
        kind = 2;
        break;
    case 'D':
    case 'd':
        if (name[1] == '0') {
            kind = 2;
        }
        break;
    }
    *output = value;
    return kind;
}

/* --- 0x80046DE4: draw a battle character with an effect colour --- */

/*
 * Departure from the decomp: the character's battle object keeps its model reference
 * in retail layout (battle_object.h): its handle (+0x10) is a guest address of a
 * host registry node whose records (retail +0x2C) are at host +0x30, and its
 * rotation words (+0x28..+0x30) are the 32-bit angles the decomp declares as
 * pointers and casts back; the state stays the host pointer at +0x50. The 0x29C
 * battle state keeps retail layout, so its animation (+0x5C), mode table (+0xDC),
 * helper resource (+0x154) and resource (+0x158) are guest addresses.
 * The render-state record on its stack is the 0x28 bytes draw_context_fill_defaults fills, where it
 * was declared 0x24 bytes, so draw_context_fill_defaults's last store went past it.
 * Port rule: preserve retail ABI and data assumptions and "Retail bugs the port
 * must handle"; Decision 0008; Decision 0010.
 *
 * Optionally selects model records (ninja_records_apply_selection_bitset with `source`), loads the texture,
 * builds the model matrix from `position`, the object's rotation and its scale
 * times `scale`. With an animation it sets up a render state from the helper
 * resource (battle_state_set_bit_800), capped at `limit` and tinted by `color`; in `mode` it
 * copies the state's light block and sets its colour, weight and flag
 * (battle_object_submit_glow); below the fade threshold it draws translucent. It draws the
 * animated model (battle_model_dispatch_animation when either selected mode-table entry has flag
 * 0x00200000, else battle_model_dispatch_op2_scalar_alt) and restores the object's state.
 */

/*
 * battle_character_draw_with_effect_colour: draws a battle character's model with an effect colour and blend.
 *
 * Game: battle effects that tint or fade a character (the colour, limit and fade arguments);
 *   which effects call it is not recorded.
 * In: the character's battle object (its handle +0x10, rotation words +0x28..+0x30, scale and
 *   state +0x50 into the 0x29C battle state), the source records, position, scale, limit,
 *   colour and mode.
 * Out: nothing.
 * Side effects: loads the texture, builds the model matrix, sets up a render state from the
 *   helper resource (battle_state_set_bit_800), draws translucent below the fade threshold, draws the
 *   animated model (battle_model_dispatch_animation or battle_model_dispatch_op2_scalar_alt) and restores the object's state.
 * Confirmed: read from code. Its stack render-state record was 0x24 bytes where draw_context_fill_defaults
 *   fills 0x28: found by a libclang pass over all 121 calls of draw_context_init_default/draw_context_fill_defaults, fixed
 *   in PR #70 (the development notes "Scan every caller when a record turns out short").
 */
void battle_character_draw_with_effect_colour(SkiesTask *context, void *resource, u8 *source,
                 Vec3f *scale, u8 *color, Vec3f *position,
                 s32 mode, f32 value, f32 limit, f32 weight)
{
    BattleCharacterDrawWithEffectColourObject *object = ((BattleCharacterDrawWithEffectColourObject *)TASK_SLOT0(context));
    BattleCharacterDrawWithEffectColourData *data = object->data;
    u8 saved_state = object->state;
    BattleCharacterDrawWithEffectColourLocal local;

    if (source != 0) {
        ninja_records_apply_selection_bitset(((BattleResourceNode *)HOST(object->source))->records_30, HOST(data->resource), object->count,
                    (u32 *)source, 0x100);
    }

    render_texture_select_list(resource);
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    ((void (*)(void *, f32, f32, f32))render_matrix_translate)(0, position->x, position->y, position->z);
    ((void (*)(void *, u32, u32, u32))render_matrix_rotate_zyx)(0, (u32)object->transform_x, (u32)object->transform_y,
                (u32)object->transform_z);
    ((void (*)(void *, f32, f32, f32))render_matrix_scale)(0, object->scale_x * scale->x,
                object->scale_y * scale->y, object->scale_z * scale->z);

    if (data->animation != 0) {
        draw_context_init_default(&local);
        battle_state_set_bit_800(HOST(data->helper_resource), &local);
        if (local.limit > limit) {
            local.limit = limit;
        }
        if (color != 0) {
            local.color_x = -1.0f + ((f32)color[1] / 255.0f);
            local.color_y = -1.0f + ((f32)color[2] / 255.0f);
            local.color_z = -1.0f + ((f32)color[3] / 255.0f);
        }

        if (mode != 0) {
            data->output = data->input;
            data->output.value[13].word = ((u32)color[3] << 24) |
                              ((u32)color[2] << 16) |
                              ((u32)color[1] << 8) | 0xFF;
            data->output.value[14].floating = weight;
            data->output.value[12].word = 1;
            battle_object_submit_glow(&data->output);
        }

        if (limit < 0.0f) {
            local.flags |= 0x300;
            object->state = 2;
        }

        if (draw_context_push(&local) != 0) {
            if (((u32 *)((u8 *)HOST(data->mode_table) + 8))[data->index_ea * 6] & 0x00200000 ||
                ((u32 *)((u8 *)HOST(data->mode_table) + 8))[data->index_e8 * 6] & 0x00200000) {
                battle_model_dispatch_animation(HOST(data->resource), HOST(data->animation), value, (u8)object->state);
            } else {
                battle_model_dispatch_op2_scalar_alt(HOST(data->resource), HOST(data->animation), value, object->state);
            }
            battle_character_pop_draw_context();
        }

        if (limit < 0.0f) {
            object->state = saved_state;
        }
    }
    render_matrix_pop();
}

/* --- 0x800470F0: submit a quad with a fade added to its colours --- */

/*
 * battle_draw_faded_quad: submit a quad with a fade added to its colours.
 *
 * Game: builds a draw record: each corner is the position scaled by its scale and each colour the
 *   object's plus 255 times the fade, clamped; submits through battle_draw_quad_record.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: draws.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void battle_draw_faded_quad(BattleDrawFadedQuadObject *object, Vec3f *position, void *resource, BattleDrawFadedQuadTexcoord *texcoords, f32 fade, Vec3f *scales)
{
    BattleDrawFadedQuadInput input;
    s16 i;
    s16 offset;
    s16 red;

    input.field_38 = 0;
    input.index_34 = 0;
    input.resource = resource;
    offset = (s16)(255.0f * fade);
    for (i = 0; i < 4; i++) {
        Vec3f *scale = &scales[i];
        Vec3f *out = &input.positions[i];
        BattleDrawFadedQuadTexcoord *uv = &input.texcoords[i];
        BattleDrawFadedQuadTexcoord *in = &texcoords[i];

        out->x = position->x * scale->x;
        out->y = position->y * scale->y;
        out->z = position->z * scale->z;
        red = object->colors_6C[i].red + offset;
        if (red < 0) {
            red = 0;
        }
        if (red > 255) {
            red = 255;
        }
        if (red > object->colors_6C[i].red) {
            red = object->colors_6C[i].red;
        }
        input.colors[i].red = red;
        input.colors[i].green = object->colors_6C[i].green;
        input.colors[i].blue = object->colors_6C[i].blue;
        input.colors[i].alpha = object->colors_6C[i].alpha;
        uv->u = in->u;
        uv->v = in->v;
    }
    battle_render_set_blend_from_flags(object->field_80);
    battle_draw_quad_record(&input);
}

/* --- 0x80047214: set two render states from four flag bits --- */

/*
 * battle_render_set_blend_from_flags: set two render states from four flag bits.
 *
 * Game: the high pair picks 0x18000, 0x10000, 0x8000 or 0 for render_set_clamped_wrap and the next pair
 *   0x60000, 0x40000, 0x20000 or 0 for render_set_mirrored_wrap.
 * In: the flags.
 * Out: none.
 * Side effects: writes the render state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_render_set_blend_from_flags(u32 flags) {
    if ((flags & 0x80000000U) && (flags & 0x40000000U)) {
        render_set_clamped_wrap(0x18000);
    } else {
        if (flags & 0x80000000U) {
            render_set_clamped_wrap(0x10000);
        } else if (flags & 0x40000000U) {
            render_set_clamped_wrap(0x8000);
        } else {
            render_set_clamped_wrap(0);
        }
    }

    if ((flags & 0x20000000U) && (flags & 0x10000000U)) {
        render_set_mirrored_wrap(0x60000);
    } else {
        if (flags & 0x20000000U) {
            render_set_mirrored_wrap(0x40000);
        } else if (flags & 0x10000000U) {
            render_set_mirrored_wrap(0x20000);
        } else {
            render_set_mirrored_wrap(0);
        }
    }
}

/* --- 0x800472DC: spawn a falling fragment piece (battle_falling_model_piece_task task --- */

#define STATE_ENTRY(state) ((Entry *)HOST((state)->entries))

/*
 * Departure from the decomp: the shatter task's payload is a host
 * battle object (battle_object.h): its texture (+0x08) and handle (+0x10, a host
 * registry node whose name is at host +0x10) words are guest addresses and its
 * emitter is the host pointer at +0x50. The emitter keeps retail layout, so its
 * fragment list (+0x24) is a guest address, and the 0x3C-byte fragment records keep
 * retail layout with their position, colour and value buffers as guest addresses.
 * The new payload's retail tail is 32 bits, so the payload is sizeof(BattleObject),
 * and the 0xE8-byte piece record keeps retail layout (texture +0x38, fragment list
 * +0x50 and each buffer word guest addresses), as battle_falling_model_piece_task and the fragment
 * units read it.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When fragment `index` of the shatter emitter has values, creates a battle_falling_model_piece_task
 * task whose piece record takes the shatter's texture, the fragment's scale and
 * rotation as start position and velocity, the emitter's gravity, end frame and
 * opacity, bounce flags (limit 5), the callback record and a one-fragment list
 * holding a copy of the fragment (its three positions, colours and values); the
 * source fragment's count is cleared. The piece's resource id is parsed from the
 * shatter's model name (battle_parse_save_command_name).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_fragment_spawn_falling_piece(SkiesTask *parent, int index_wide, s32 enabled, const Callback *callback) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    Entry *entry;
    Vec3f *first, *second;
    State *state;
    Task *task;
    Settings *settings;
    Entry *entries;
    Owner *owner;
    u32 position_offset, word_offset;
    s8 i;
    u32 handle;
    s32 divisor;
    owner = ((Owner *)TASK_SLOT0(parent));
    settings = owner->settings;
    entries = (Entry *)HOST(settings->entries);
    if (entries[index].values == 0)
        return;
    task = battle_task_node_create_counted(battle_falling_model_piece_task);
    ((int (*)(void *, s32, u8))arena_allocate_filled)(&task->payload, sizeof(Payload), 0);
    ((int (*)(void *, s32, u8))arena_allocate_filled)(&task->payload->state, sizeof(State), 0);
    state = task->payload->state;
    entry = &entries[index];
    first = &entry->scale;
    state->resource = owner->resource;
    battle_vector_copy(first, &state->first);
    second = &entry->rotation;
    battle_vector_copy(second, &state->second);
    state->step = settings->step;
    state->scale = 0.9f;
    state->flags = 0xB4000000;
    state->bounce_limit = 5;
    state->start = 0;
    state->end = settings->end;
    state->alpha = (s32)(255.0f * (1.0f + settings->alpha));
    state->callback = *callback;
    divisor = settings->divisor;
    if ((s16)divisor != 0)
        state->alpha_step = state->alpha / divisor;
    else
        state->alpha_step = state->alpha;
    state->count = 1;
    state->entries = GUEST(&state->entry);
    STATE_ENTRY(state)->resource = entries[index].resource;
    STATE_ENTRY(state)->flags = entries[index].flags;
    battle_vector_copy(first, &STATE_ENTRY(state)->scale);
    battle_vector_copy(second, &STATE_ENTRY(state)->rotation);
    STATE_ENTRY(state)->positions = GUEST(state->positions);
    STATE_ENTRY(state)->colors = GUEST(state->colors);
    STATE_ENTRY(state)->values = GUEST(state->values);
    word_offset = position_offset = 0;
    for (i = 0; i < 3; i++, position_offset += sizeof(Vec3f), word_offset += sizeof(u32)) {
        *(Vec3f *)((u8 *)HOST(STATE_ENTRY(state)->positions) + position_offset) =
            *(Vec3f *)((u8 *)HOST(entry->positions) + position_offset);
        *(u32 *)((u8 *)HOST(STATE_ENTRY(state)->colors) + word_offset) =
            *(u32 *)((u8 *)HOST(entry->colors) + word_offset);
        *(u32 *)((u8 *)HOST(STATE_ENTRY(state)->values) + word_offset) =
            *(u32 *)((u8 *)HOST(entry->values) + word_offset);
    }
    STATE_ENTRY(state)->count = entries[index].count;
    entries[index].count = 0;
    battle_parse_save_command_name(((BattleResourceNode *)HOST(owner->record))->name_10, &handle);
    state->handle = handle;
    state->enabled = enabled;
}

/* --- 0x8004754C: draw a polyline with a sine displacement --- */

/*
 * battle_draw_wavy_line: draw a polyline with a sine displacement.
 *
 * Game: interpolates between the endpoints, adds the curve displacement and submits the vertex
 *   pairs, with optional alpha decay.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the decompiled source; not traced in a run
 */
#pragma STDC FP_CONTRACT ON /* skies: on */
void battle_draw_wavy_line(BattleDrawWavyLineState *state)
{
    Vec3f position;
    Vec3f result;
    BattleDrawWavyLineRecord record;
    u32 query[10];
    u16 i;
    u16 color_index;
    u16 vertex_index;
    f32 step_x, step_y, step_z, alpha_step, alpha, sine;
    u8 value;

    alpha_step = 180.0f / (f32)state->count28;
    state->vertices44[0].x = state->start_x;
    state->vertices44[0].y = state->start_y;
    state->vertices44[0].z = state->start_z;
    step_x = (state->end_x - state->start_x) / (f32)(state->count28 - 1);
    step_y = (state->end_y - state->start_y) / (f32)(state->count28 - 1);
    step_z = (state->end_z - state->start_z) / (f32)(state->count28 - 1);
    alpha = 0.0f;
    battle_vector_copy(state, &position);
    for (i = 1; i < state->count28 - 1; i++) {
        position.x += step_x; position.y += step_y; position.z += step_z;
        alpha += alpha_step;
        state->vertices44[i].x = position.x;
        state->vertices44[i].y = position.y;
        state->vertices44[i].z = position.z;
        battle_camera_project_distance_signed(&result, state, &state->end_x, state->field_24, alpha);
        state->vertices44[i].y += result.y;
    }
    state->vertices44[i].x = state->end_x;
    state->vertices44[i].y = state->end_y;
    state->vertices44[i].z = state->end_z;
    draw_context_init_default(query);
    if (state->flags20 & 0x20000000) { query[7] = 8; query[8] = 10; }
    if (draw_context_push(query) != 0) {
        memset(&record, 0, 0x50);
        record.material = state->field_18;
        record.kind = 2;
        record.flags = 0;
        record.width = state->field_38;
        record.height = state->field_3c;
        record.resource = state->field_1c;
        record.colors[0].alpha = state->color40;
        record.colors[0].red = 0xff;
        record.colors[0].green = 0xff;
        record.colors[0].blue = 0xff;
        record.colors[1].alpha = state->color40;
        record.colors[1].red = 0xff;
        record.colors[1].green = 0xff;
        record.colors[1].blue = 0xff;
        record.colors[2].alpha = state->color40;
        record.colors[2].red = 0xff;
        record.colors[2].green = 0xff;
        record.colors[2].blue = 0xff;
        record.colors[3].alpha = state->color40;
        record.colors[3].red = 0xff;
        record.colors[3].green = 0xff;
        record.colors[3].blue = 0xff;
        vertex_index = 0;
        while (vertex_index < state->count28 - 1) {
            (void)angle_sine_16bit((s32)(182.04445f * (f32)(state->angle42 * 7 + vertex_index * 0x1b)));
            if (state->field_30 & 0x20000000) {
                value = state->color40 / state->count28;
                for (color_index = 0; color_index < 4; color_index++) {
                    switch (color_index) {
                    case 0: case 1:
                        record.colors[color_index].alpha = record.colors[2].alpha; break;
                    case 2:
                        if (record.colors[color_index].alpha >= value)
                            record.colors[color_index].alpha -= value;
                        break;
                    case 3:
                        record.colors[color_index].alpha = record.colors[2].alpha; break;
                    default: break;
                    }
                }
            }
            record.first.x = state->vertices44[vertex_index].x;
            record.first.y = state->vertices44[vertex_index].y;
            record.first.z = state->vertices44[vertex_index].z;
            if (vertex_index != 0) {
                sine = angle_sine_16bit((s32)(182.04445f * (f32)(state->angle42 + vertex_index * state->field_2a)));
                record.first.y += state->field_2c * sine;
            }
            record.second.x = state->vertices44[vertex_index + 1].x;
            record.second.y = state->vertices44[vertex_index + 1].y;
            record.second.z = state->vertices44[vertex_index + 1].z;
            if (vertex_index < state->count28 - 2) {
                sine = angle_sine_16bit((s32)(182.04445f * (f32)(state->angle42 + (vertex_index + 1) * state->field_2a)));
                record.second.y += state->field_2c * sine;
            }
            battle_draw_record_quad(&record);
            vertex_index++;
        }
        battle_character_pop_draw_context();
    }
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x80047A68: draw an effect's triangle fragments at one alpha --- */

/*
 * Departure from the decomp: the fragment container keeps its retail 8 bytes {count, records} with the records
 * word a guest address (battle_fragments_build_from_model stores GUEST()), inside the retail effect
 * records that hold it (battle_shatter_task +0x20, battle_falling_particle_task +0x54, battle_falling_model_piece_task +0x4C);
 * the 0x3C-byte records keep retail layout, so their point, colour and texture-pair
 * buffers (+0x00, +0x04, +0x08) are guest addresses. The fragment colours are
 * packed ARGB words, so the alpha goes into each word's most significant byte, the
 * byte retail writes at offset 0 (on a little-endian host that byte is blue).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); "Packed color conversion and equality contracts"; Decision
 * 0008; Decision 0010.
 *
 * Sets every fragment's colour alpha from `alpha`, then draws each non-empty
 * fragment at its position and rotation: textured (texture pairs scaled to UVs,
 * effect_draw_textured_strip with the fragment's texture index) or flat (effect_draw_coloured_strip), through a
 * temporary vertex buffer.
 */

/*
 * battle_fragments_draw: draws an effect's triangle fragments at one alpha.
 *
 * Game: effects drawn as loose triangle pieces that fade together (inferred from the code;
 *   callers battle_shatter_task, battle_falling_particle_task, battle_falling_model_piece_task).
 * In: alpha (0..1); the fragment container {count, records}, each 0x3C-byte record holding
 *   point, colour and texture-pair buffers (+0x00, +0x04, +0x08), a count (+0x0C), a texture
 *   index (+0x10), a position (+0x18) and a rotation (+0x30).
 * Out: nothing.
 * Side effects: writes every fragment colour's alpha (the packed word's top byte); allocates
 *   and frees a temporary vertex buffer (arena_allocate_tracked, arena_free_list0_clone); draws each non-empty
 *   fragment textured (effect_draw_textured_strip) or flat (effect_draw_coloured_strip).
 * Confirmed: read from code; found by the caller sweep from the quad emitters in the third
 *   round of the colour hunt; the development notes.
 */
void battle_fragments_draw(f32 alpha, BattleFragmentsDrawContainer *container)
{
    BattleFragmentsDrawEntry *entry;
    void *buffer;
    f32 scaled;
    u32 i;
    s8 k;
    u8 value;
    u32 j;
    f32 *positions;
    u32 *colors;
    s16 *texcoords;
    BattleFragmentsDrawTexturedVertex *textured;
    BattleFragmentsDrawVertex *vertex;

    if (container->entries_04 == 0) {
        return;
    }
    entry = (BattleFragmentsDrawEntry *)HOST(container->entries_04);
    scaled = 255.0f * (1.0f + alpha);
    for (i = 0; i < container->count_00; entry++, i++) {
        if (entry->count_0C == 0) {
            continue;
        }
        value = (u8)scaled;
        for (k = 0; (u32)k < entry->count_0C; k++) {
            /* skies: retail stores the alpha as byte 0 of each colour word, its most
             * significant byte; the words are host-order u32s (battle_fragments_from_strip_list), so set
             * that byte of the value. */
            ((u32 *)HOST(entry->colors_04))[k] = (((u32 *)HOST(entry->colors_04))[k] & 0x00FFFFFFu) | (u32)value << 24;
        }
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        render_matrix_translate(0, entry->x_18, entry->y_1C, entry->z_20);
        render_matrix_rotate_zyx(0, (s32)entry->rotate_x_30, (s32)entry->rotate_y_34, (s32)entry->rotate_z_38);
        if (entry->texcoords_08 != 0) {
            buffer = arena_allocate_tracked(entry->count_0C * 0x18);
            positions = HOST(entry->positions_00);
            colors = HOST(entry->colors_04);
            texcoords = HOST(entry->texcoords_08);
            textured = buffer;
            for (j = 0; j < entry->count_0C; j++) {
                textured->x = positions[0];
                textured->y = positions[1];
                textured->z = positions[2];
                positions += 3;
                textured->u = 0.003921569f * (f32)texcoords[0];
                textured->v = 0.003921569f * (f32)texcoords[1];
                texcoords += 2;
                textured->color = *colors++;
                textured++;
            }
            effect_draw_textured_strip(0, entry->index_10, buffer, entry->count_0C, 1, 0);
            arena_free_list0_clone(buffer);
        } else {
            buffer = arena_allocate_tracked(entry->count_0C << 4);
            positions = HOST(entry->positions_00);
            colors = HOST(entry->colors_04);
            vertex = buffer;
            for (j = 0; j < entry->count_0C; j++) {
                vertex->x = positions[0];
                vertex->y = positions[1];
                vertex->z = positions[2];
                positions += 3;
                vertex->color = *colors++;
                vertex++;
            }
            effect_draw_coloured_strip(buffer, entry->count_0C, 1, 0);
            arena_free_list0_clone(buffer);
        }
        render_matrix_pop();
    }
}

/* --- 0x80047CF0: give an effect's fragments their scatter directions --- */

/*
 * Departure from the decomp: the fragment container keeps its retail 8 bytes {count, records}
 * with the records word a guest address (battle_fragments_build_from_model stores GUEST()), inside the
 * retail effect records that hold it (battle_shatter_task emitter +0x20); the records keep
 * their 0x3C retail stride.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Takes the burst origin, through the matrix when there is one (render_matrix_transform_point), and
 * gives each fragment the unit direction from its centre away from the origin
 * (toward it when any direction component is negative), scaled by a random amount
 * and by the direction's magnitude per axis.
 */

void battle_fragments_set_scatter_directions(BattleFragmentsSetScatterDirectionsContainer *container,
                 BattleFragmentsSetScatterDirectionsVector *source,
                 BattleFragmentsSetScatterDirectionsVector *direction,
                 void *matrix)
{
    BattleFragmentsSetScatterDirectionsVector transformed;
    BattleFragmentsSetScatterDirectionsVector input_vector;
    BattleFragmentsSetScatterDirectionsVector output;
    BattleFragmentsSetScatterDirectionsEntry *entry;
    f32 random_scale;
    u32 i;
    u32 j;

    if (matrix != 0) {
        input_vector.component[0] = source->component[0];
        input_vector.component[1] = source->component[1];
        input_vector.component[2] = source->component[2];
        render_matrix_transform_point(matrix, &input_vector, &output);
        transformed.component[0] = output.component[0];
        transformed.component[1] = output.component[1];
        transformed.component[2] = output.component[2];
    } else {
        battle_vector_copy(source, &transformed);
    }

    entry = (BattleFragmentsSetScatterDirectionsEntry *)HOST(container->entries);

    for (i = 0; i < container->count; entry++, i++) {
        for (j = 3; j-- != 0;) {
            if (direction->component[0] < 0.0f ||
                direction->component[1] < 0.0f ||
                direction->component[2] < 0.0f) {
                entry->delta[j] = transformed.component[j] - entry->target[j];
            } else {
                entry->delta[j] = entry->target[j] - transformed.component[j];
            }
        }

        battle_vector_normalise((BattleFragmentsSetScatterDirectionsVector *)entry->delta);
        random_scale = 2.0f * (3.0517578e-5f * (f32)game_rand());

        for (j = 3; j-- != 0;) {
            entry->delta[j] *= random_scale;
            if (direction->component[j] < 0.0f) {
                entry->delta[j] *= -direction->component[j];
            } else {
                entry->delta[j] *= direction->component[j];
            }
        }
    }
}

/* --- 0x80047EDC: free an effect's triangle fragments --- */

/*
 * Departure from the decomp: the fragment container keeps its retail 8 bytes {count, records} with the records
 * word a guest address (battle_fragments_build_from_model stores GUEST()), inside the retail effect
 * records that hold it; the 0x3C-byte records keep retail layout, so their three
 * buffer words (+0x00, +0x04, +0x08) are guest addresses and +0x10 is the texture
 * index, not a pointer.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the container has records, frees each record's three buffers and clears the
 * record, then frees the records and clears the container.
 */

void battle_fragments_free(BattleFragmentsSetScatterDirectionsContainer *container)
{
    BattleFragmentsFreeEntry *entry;
    u32 i;

    if (container != 0) {
        if (container->entries != 0) {
            entry = (BattleFragmentsFreeEntry *)HOST(container->entries);
            for (i = 0; i < container->count; entry++, i++) {
                if (entry->position_data != 0) {
                    arena_free_list0_clone(HOST(entry->position_data));
                }
                if (entry->index_data != 0) {
                    arena_free_list0_clone(HOST(entry->index_data));
                }
                if (entry->attribute_data != 0) {
                    arena_free_list0_clone(HOST(entry->attribute_data));
                }
                memset(entry, 0, sizeof(*entry));
            }

            arena_free_list0_clone(HOST(container->entries));
            memset(container, 0, sizeof(*container));
        }
    }
}

/* --- 0x80047F9C: count the texture chunks of a Ninja object's polygon list --- */

/*
 * Departure from the decomp: chunk_edit_find_next_chunk stores its chunk cursors as host pointers, which
 * overran the decomp's u32 cursor locals; they are pointers to the polygon list's
 * 16-bit units here.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Counts the kind-8 chunks chunk_edit_find_next_chunk finds from the head of the polygon list, each
 * search starting at the chunk after the previous one, and returns the count (0 when
 * there is none).
 */

int battle_ninja_count_texture_chunks(void *object)
{
    s16 *next_cursor;
    s16 *cursor;
    int count = 0;

    if (((int (*)(int, void *, s16 **, s16 **, int, int, int))chunk_edit_find_next_chunk)(8, object, &cursor, &next_cursor,
                    1, 0, 0) != 0) {
        count = 1;
        cursor = next_cursor;

        while (((int (*)(int, void *, s16 **, s16 **, int, int, int))chunk_edit_find_next_chunk)(8, object, &cursor, &next_cursor,
                           0, 0, 0) != 0) {
            cursor = next_cursor;
            count++;
        }
    }

    return count;
}

/* --- 0x80048040: fill fragment records from one model's polygon strips --- */

/*
 * Departure from the decomp: the fragment container keeps its retail 8 bytes {count, records}
 * with the records word a guest address (battle_fragments_build_from_model stores GUEST()); the records
 * keep their 0x3C retail stride.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Counts the object's polygon lists (chunk_edit_find_next_chunk, kind 8) and returns 0 when there
 * are none; finds the first strip kind (0x40..0xFE) and, for each list, takes its
 * material flags (chunk_edit_find_nth_chunk) and turns its strips into fragment records at the
 * container's running index (battle_fragments_from_strip_list). Returns the list count.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline s16 entry_flags(void *source, int ordinal_wide)
{
    u16 ordinal = (u16)ordinal_wide; /* skies: narrowed on entry, as on PowerPC */
    void *tag = 0;
    chunk_edit_find_nth_chunk(8, source, &tag, ordinal);
    if (tag == 0) return 0;
    tag = (u8 *)tag + 2;
    return *(s16 *)tag & 0x1FFF;
}
s16 battle_fragments_fill_from_strips(Output *output, void *source, s32 *index)
{
    s16 count;
    s16 i;
    u8 kind;
    void *entry_next;
    void *entry;
    void *cursor;
    void *next;
    s16 flags;
    OutputRecord *record;
    u16 scan_kind;
    kind = 0x40;
    count = 0;
    if (chunk_edit_find_next_chunk(8, source, &cursor, &next, 1, 0, 0)) {
        count = 1;
        cursor = next;
        while (chunk_edit_find_next_chunk(8, source, &cursor, &next, 0, 0, 0)) {
            cursor = next;
            count++;
        }
    }
    if (!count) return 0;
    for (scan_kind = 0x40; scan_kind < 0xFF; scan_kind++) {
        if (chunk_edit_find_next_chunk((u8)scan_kind, source, &entry, &entry_next, 1, 0, 0)) {
            kind = (u8)scan_kind;
            break;
        }
    }
    for (i = 0; i < count; i++) {
        flags = entry_flags(source, (u16)(i + 1));
        record = &((OutputRecord *)HOST(output->records))[*index];
        if (chunk_edit_find_next_chunk(kind, source, &entry, &entry_next, 0, 0, 0)) {
            ((void (*)(void *, OutputRecord *, s32 *, s16, void *))battle_fragments_from_strip_list)(entry, record, index, flags, source);
            entry = entry_next;
        }
    }
    return count;
}

/* --- 0x800481F4: fill an effect's fragment records from a model's object tree --- */

/*
 * Departure from the decomp: the model's Ninja objects keep their retail 0x34-byte
 * layout with guest-address words after relocation (model_data.c), so the object's
 * model (+0x04) and child and sibling links (+0x2C, +0x30) are guest addresses; the
 * decomp's host pointers would move the transform to host +0x10 and read the links
 * at +0x38 and +0x40. The first word is the object's flags.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Pushes the object's transform (position, rotation, scale) onto the matrix stack,
 * fills fragment records from its model (battle_fragments_fill_from_strips), recurses into the child
 * under this transform and into the sibling under the parent's, then pops.
 */

void battle_fragments_fill_from_tree(void *output, BattleFragmentsFillFromTreeNode *node, void *index)
{
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_translate(0, node->x, node->y, node->z);
    render_matrix_rotate_zyx(0, node->value_14, node->value_18, node->value_1C);
    render_matrix_scale(0, node->x2, node->y2, node->z2);

    if (node->child_04 != 0) {
        battle_fragments_fill_from_strips(output, node, index);
    }
    if (node->child_2C != 0) {
        battle_fragments_fill_from_tree(output, (BattleFragmentsFillFromTreeNode *)HOST(node->child_2C), index);
    }
    if (node->child_30 != 0) {
        render_matrix_pop();
        battle_fragments_fill_from_tree(output, (BattleFragmentsFillFromTreeNode *)HOST(node->child_30), index);
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
    }
    render_matrix_pop();
}

/* --- 0x800482E0: build an effect's fragment records from a model --- */

/*
 * Departure from the decomp: the fragment container {count, records} lives inside retail-layout
 * effect records (emitter +0x20 in battle_shatter_task, particle +0x54, work record +0x4C),
 * so it keeps its retail 8-byte layout and its records word is a guest address; the
 * decomp's host pointer at +0x08 overwrote the emitter's matrix and resource id
 * words. The records keep their retail 0x3C stride.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Counts the model's fragments (battle_fragments_count_in_tree), allocates that many 0x3C-byte records
 * (spinning on failure, as retail does), sets up the matrix from the optional
 * callback matrix, the position, rotation and scale, fills the records by walking
 * the model (battle_fragments_fill_from_tree) and spins unless every record was filled. Returns 1.
 */

s32 battle_fragments_build_from_model(BattleFragmentsBuildFromModelNode *node, void *source,
                Vec3f *position, u32 *rotation,
                Vec3f *scale, void *callback)
{
    s32 done;

    node->count = 0;
    battle_fragments_count_in_tree(source, node);
    node->records = 0;
    if ((node->records = GUEST(arena_allocate_counted_flagged_list0(node->count, 0x3C))) == 0) {
        for (;;) {
        }
    }

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    ((void (*)(s32))render_matrix_set_identity)(0);
    if (callback != 0) {
        render_matrix_multiply(0, callback);
    }
    render_matrix_translate(0, position->x, position->y, position->z);
    render_matrix_rotate_zyx(0, rotation[0], rotation[1], rotation[2]);
    render_matrix_scale(0, scale->x, scale->y, scale->z);

    done = 0;
    battle_fragments_fill_from_tree(node, source, &done);
    if (done != node->count) {
        for (;;) {
        }
    }
    render_matrix_pop();
    return 1;
}

/* --- 0x800483EC: count the polygon fragments of a model's object tree --- */

/*
 * Departure from the decomp: the model's Ninja objects keep their retail 0x34-byte layout with
 * guest-address words after relocation (model_data.c), so the object's model
 * (+0x04) and child and sibling links (+0x2C, +0x30) are guest addresses, where the
 * decomp's host pointers would read +0x08 and +0x38; the fragment container keeps
 * its retail 8 bytes with the records word a guest address (battle_fragments_build_from_model).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * For an object with a model, counts the model's polygon lists (chunk_edit_find_next_chunk, kind
 * 8), finds the first strip kind (0x40..0xFE) and adds each strip list's triangle
 * count (battle_fragments_count_strip_triangles) to the container's count; then recurses into the child and
 * the sibling.
 */

void battle_fragments_count_in_tree(BattleFragmentsCountInTreeSource *source, BattleFragmentsBuildFromModelNode *node)
{
    s16 count;
    s16 index;
    u16 scan_kind;
    u8 kind;
    void *entry_next_cursor;
    void *entry_cursor;
    void *cursor;
    void *next_cursor;

    kind = 0x40;
    if (source->value_04 != 0) {
        count = 0;
        if (chunk_edit_find_next_chunk(8, source, &cursor, &next_cursor,
                        1, 0, 0) != 0) {
            count = 1;
            cursor = next_cursor;
            while (chunk_edit_find_next_chunk(8, source, &cursor, &next_cursor,
                               0, 0, 0) != 0) {
                cursor = next_cursor;
                count++;
            }
        }

        if (count != 0) {
            scan_kind = 0x40;
            while (scan_kind < 0xFF) {
                if (chunk_edit_find_next_chunk((u8)scan_kind, source,
                                &entry_cursor, &entry_next_cursor,
                                1, 0, 0) != 0) {
                    kind = (u8)scan_kind;
                    break;
                }
                scan_kind++;
            }

        }

        for (index = 0; index < count; index++) {
            if (chunk_edit_find_next_chunk(kind, source, &entry_cursor,
                            &entry_next_cursor,
                            0, 0, 0) != 0) {
                node->count += battle_fragments_count_strip_triangles(entry_cursor);
                entry_cursor = entry_next_cursor;
            }
        }
    }

    if (source->child_2C != 0) {
        battle_fragments_count_in_tree((BattleFragmentsCountInTreeSource *)HOST(source->child_2C), node);
    }
    if (source->child_30 != 0) {
        battle_fragments_count_in_tree((BattleFragmentsCountInTreeSource *)HOST(source->child_30), node);
    }
}

/* --- 0x80048570: count the triangles described by one model polygon-strip record without decoding it --- */

/*
 * Count the triangles described by one model polygon-strip record without
 * decoding it.  Same record layout as battle_fragments_from_strip_list: s16 kind at +0, s16 header
 * at +4 (low 14 bits = strip count, high 2 bits = extra halfwords per vertex
 * after the first two), strips start at +6.  Each strip is a signed s16 vertex
 * count (negative = reversed winding) followed by per-vertex data whose size
 * depends on kind.  A strip of N vertices yields N - 2 triangles.
 */
s32 battle_fragments_count_strip_triangles(s16 *input)
{
    int kind;
    u8 extra;
    s16 count;
    s16 i;
    s16 strips;
    s32 total;
    int header;

    header = input[2];
    strips = header & 0x3fff;
    extra = header >> 14;
    kind = input[0];
    input += 3;
    total = 0;
    while (strips != 0) {
        count = *input++;
        if (count < 0) count *= -1;
        total += count - 2;
        for (i = 0; i < count; i++) {
            input++; /* vertex index */
            switch ((u8)kind) {
            case 0x41: case 0x42: case 0x44: case 0x45: case 0x47: case 0x48:
                input += 2; /* halfword pair */
                break;
            }
            switch ((u8)kind) {
            case 0x43: case 0x44: case 0x45: input += 3; break;
            case 0x46: case 0x47: case 0x48: input += 2; break;
            }
            if (i >= 2) input += extra;
        }
        strips--;
    }
    return total;
}

/* --- 0x80048654: turn one polygon-strip list into triangle fragment records --- */

#define POINTS(out) ((Vec3f *)HOST((out)->points))

#define COLORS(out) ((s32 *)HOST((out)->colors))

#define PAIRS(out) ((Pair *)HOST((out)->pairs))

/*
 * Departure from the decomp: the 0x3C-byte fragment records keep their retail
 * layout (battle_fragments_build_from_model allocates them at 0x3C, and battle_fragments_draw, battle_fragments_free,
 * battle_fragment_spawn_falling_piece, battle_shatter_task read them at retail offsets), so their point, colour and
 * texture-pair buffer words (+0x00, +0x04, +0x08) are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Walks the list's strips (kind and strip count from its header, extra units per
 * vertex from the header's top bits), copying each strip's vertex indices and, for
 * textured kinds, its texture pairs. Each strip of N vertices gives N - 2 triangle
 * records: three model vertices (battle_ninja_copy_first_chunk_vertex) transformed by the current matrix and
 * made relative to their centre, three white colours, the texture pairs or none,
 * the material flags and count 3; the running total is raised per record.
 * Allocation failures only report through debug_print_compiled_out.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* 0x3C-byte output record (stride confirmed by the accepted caller battle_fragments_fill_from_strips). */

void battle_fragments_from_strip_list(s16 *input, Polygon *out, int *total, int flags_wide, void *source) {
    s16 flags = (s16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 j;
    s16 strips;
    int has_pairs;
    int kind;
    u8 extra;
    s16 *indices;
    Pair *pairs;
    Vec3f vertex;
    s16 count, i, k;
    int n;
    int header;

    header = input[2];
    strips = header & 0x3fff;
    extra = header >> 14;
    kind = input[0];
    input += 3;
    has_pairs = 0;
    while (strips != 0) {
        count = *input++;
        if (count < 0) count *= -1;
        arena_allocate_filled(&indices, (int)count * 2, 0);
        arena_allocate_filled(&pairs, (int)count * 4, 0);
        for (i = 0; i < count; i++) {
            indices[i] = *input++;
            switch ((u8)kind) {
            case 0x41: case 0x42: case 0x44: case 0x45: case 0x47: case 0x48:
                has_pairs = 1;
                pairs[i].x = *input++;
                pairs[i].y = *input++;
                break;
            default: has_pairs = 0; break;
            }
            switch ((u8)kind) {
            case 0x43: case 0x44: case 0x45: input += 3; break;
            case 0x46: case 0x47: case 0x48: input += 2; break;
            }
            if (i >= 2) input += extra;
        }
        for (j = 0; j < count - 2; j++) {
            out->flags = flags;
            out->count = 3;
            out->points = GUEST(arena_allocate_tracked(0x24));
            if (!out->points) debug_print_compiled_out("Memory Allocate Error(bGetModelPolygonData)");
            for (k = j, n = 0; k < j + 3; k++, n++) {
                ((s32 (*)(void *, Vec3f *, s16))battle_ninja_copy_first_chunk_vertex)(source, &vertex, indices[k]);
                ((void (*)(s32, Vec3f *, Vec3f *))render_matrix_transform_point)(0, &vertex, &POINTS(out)[n]);
            }
            out->center.x = 0.0f;
            out->center.y = 0.0f;
            out->center.z = 0.0f;
            for (n = 0; n < 3; n++) {
                out->center.x += POINTS(out)[n].x;
                out->center.y += POINTS(out)[n].y;
                out->center.z += POINTS(out)[n].z;
            }
            out->center.x /= 3.0f;
            out->center.y /= 3.0f;
            out->center.z /= 3.0f;
            for (n = 0; n < 3; n++) {
                POINTS(out)[n].x -= out->center.x;
                POINTS(out)[n].y -= out->center.y;
                POINTS(out)[n].z -= out->center.z;
            }
            out->colors = GUEST(arena_allocate_tracked(12));
            if (!out->colors) debug_print_compiled_out("Memory Allocate Error(bGetModelPolygonData)");
            COLORS(out)[0] = -1;
            COLORS(out)[1] = -1;
            COLORS(out)[2] = -1;
            if (!has_pairs) out->pairs = 0;
            else {
                out->pairs = GUEST(arena_allocate_tracked(12));
                if (!out->pairs) debug_print_compiled_out("Memory Allocate Error(bGetModelPolygonData)");
                for (k = j, n = 0; k < j + 3; k++, n++) PAIRS(out)[n] = pairs[k];
            }
            out++;
            (*total)++;
        }
        arena_free_list0_clone(indices);
        arena_free_list0_clone(pairs);
        strips--;
    }
}

/* --- 0x80048B08: copy one vertex of a Ninja object's first vertex chunk --- */

/*
 * Departure from the decomp: the object keeps its retail layout (model_data.h), so its
 * model word (+0x04) is a guest address, compared with 0 and passed on. The vertex
 * list is host-order 32-bit words (model_data.h), so retail's halfword loads of the
 * chunk header (+0x02 kind, +0x04 count) are the low half of its first word and the
 * high half of its second, as chunk_edit_describe_vertex_chunk reads them.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Finds the model's first vertex chunk (kinds 0x20..0x37, chunk_edit_find_chunk) and walks
 * its vertices at the kind's stride in floats (battle_fragment_vertex_strides), copying each position
 * into `out` until vertex `index`: returns 1 when found, else 0 (also without a
 * model or a vertex chunk).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/*
 * Copy vertex `index` of the first vertex-array record (kinds
 * 0x20..0x37) in a model stream into `out`. Returns 1 when found,
 * else 0.
 */
s32 battle_ninja_copy_first_chunk_vertex(const BattleNinjaCopyFirstChunkVertexInput* input, Vec3f* out, int index_wide) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    u16 kind;
    s16* cursor;
    s16 entry;
    s16 count;
    f32* values;
    u16 n;
    if (input->data_04 == 0) {
        return 0;
    }
    for (kind = 0x20; kind < 0x38; kind++) {
        if (chunk_edit_find_chunk((u8)kind, input, &cursor) != 0) {
            /* Found: force the loop to exit (kind becomes 0x3A). */
            kind = 0x39;
        }
    }
    if (kind == 0x38) {
        return 0;
    }
    /* Host-order header words: retail halfwords +0x02 and +0x04. */
    entry = (s16)(((u32 *)cursor)[0] & 0xFFFF);
    count = (s16)(((u32 *)cursor)[1] >> 16);
    cursor += 4;
    values = (f32*)cursor;
    for (n = 0; n < count; n++) {
        /* Floats per vertex; the table only has entries for kinds 0x20..0x33. */
        u8 stride = battle_fragment_vertex_strides[(u8)entry - 0x20];
        out->x = values[0];
        out->y = values[1];
        out->z = values[2];
        values += 3;
        if (n == index) {
            return 1;
        }
        values += stride - 3;
    }
    return 0;
}

/* --- 0x80048C40: spawn a model shatter effect task (battle_shatter_task --- */

/*
 * Departure from the decomp: the new payload is a host battle object (battle_object.h): the
 * copied 0x4C-byte model reference and the emitter as the host pointer at +0x50,
 * allocated at sizeof(BattleObject) instead of retail 0x58. The 0x44-byte emitter
 * keeps retail layout, as battle_shatter_task reads it, so its matrix word (+0x28) is a
 * guest address. optional_matrix stays a host pointer (battle_attached_effect_model_task passes HOST() of
 * its attachment).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Creates a battle_shatter_task task (battle_task_node_create_counted) whose payload copies the model reference
 * and whose 0x44-byte emitter holds the frame values, the start vector, the amounts
 * and the callback record (the resource id at +0x2C). The matrix is a copy of
 * optional_matrix, or one built from the reference's position and heading, whose
 * position and rotation are then cleared.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_shatter_spawn_task(BattleShatterSpawnTaskInput *input, void *optional_matrix,
                 f32 value_10, s32 value_02, void *vector_source,
                 int value_14_wide, int value_16_wide, s32 value_30,
                 BattleShatterSpawnTaskSource *source, f32 value_18)
{
    s16 value_14 = (s16)value_14_wide; s16 value_16 = (s16)value_16_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleShatterSpawnTaskNode *node;
    BattleShatterSpawnTaskPayload *payload;
    BattleShatterSpawnTaskChild *child;
    Vec3f translation;
    void *matrix;
    f32 zero;

    node = battle_task_node_create_counted(battle_shatter_task);
    arena_allocate_filled(&node->payload, sizeof(BattleObject), 0);
    payload = node->payload;
    payload->record = *input;
    arena_allocate_filled(&payload->child, 0x44, 0);
    child = payload->child;
    child->value_02 = (s16)value_02;
    battle_vector_copy(vector_source, &child->vector_bytes[0]);
    child->value_10 = value_10;
    child->value_14 = value_14;
    child->value_18 = value_18;
    child->value_16 = value_16;
    child->value_2C = source->pair_08.first;
    child->pair_34 = source->pair_00;
    child->pair_3C = source->pair_08;

    if (optional_matrix != 0) {
        child->matrix = GUEST(arena_allocate_tracked(0x40));
        memcpy(HOST(child->matrix), optional_matrix, 0x40);
    } else {
        child->matrix = GUEST(arena_allocate_tracked(0x40));
        matrix = HOST(child->matrix);
        translation.x = input->translation_x;
        translation.y = input->translation_y;
        translation.z = input->translation_z;
        render_matrix_set_identity(matrix);
        render_matrix_translate_by_vector(matrix, &translation);
        render_matrix_rotate_y(matrix, input->angle);
        zero = 0.0f;
        payload->record.translation_x = zero;
        payload->record.translation_y = zero;
        payload->record.translation_z = zero;
        payload->record.value_28 = 0;
        payload->record.angle = 0;
        payload->record.value_30 = 0;
    }
    child->value_30 = (u32)value_30;
}

/* --- 0x80048DF0: initialise a matrix, translate and rotate --- */

/*
 * matrix_translate_then_rotate: initialise a matrix, translate and rotate.
 *
 * Game: copies the translation, initialises, translates (render_matrix_translate_by_vector) and applies the configured
 *   rotation.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the matrix.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void matrix_translate_then_rotate(void *matrix, Vec3f *translation, MatrixTranslateThenRotateConfig *config)
{
    Vec3f translationCopy;

    translationCopy.x = translation->x;
    translationCopy.y = translation->y;
    translationCopy.z = translation->z;

    render_matrix_set_identity(matrix);
    render_matrix_translate_by_vector(matrix, &translationCopy);
    render_matrix_rotate_y(matrix, config->rotation);
}

/* --- 0x80048E58: spawn the trail task from a record with optional override data --- */

/*
 * Departure from the decomp: the trail's payload is a host battle object
 * (battle_object.h) of sizeof(BattleObject): the copied model reference (its handle
 * +0x10 a guest address of a host registry node whose name is at host +0x10), the
 * 0x48-byte trail record as the host pointer at +0x50 and a 32-bit retail tail at
 * host +0x58. The trail record keeps retail layout, as battle_trail_copy_task reads it, so its
 * matrix copy (+0x10) is a guest address. battle_model_projectile_task's 0xAC-byte record keeps
 * retail layout, so its attachment and model matrices (+0x08, +0x0C) are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Copies the projectile's callback header, position and scale into a 0x30-byte
 * block and spawns a battle_trail_copy_task task with the projectile's model reference, the
 * block, the owner word, a copy of the model matrix (or, without one, the
 * attachment matrix; with the model matrix the position is cleared), the trail
 * length and the resource id parsed from the model name (battle_parse_save_command_name).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline void battle_trail_task_spawn_from_record_spawn(BattleTrailTaskSpawnFromRecordTask *task, BattleTrailTaskSpawnFromRecordBlock *block, u32 value, void *data, int limit_wide)
{
    s16 limit = (s16)limit_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleTrailTaskSpawnFromRecordTask *child;
    BattleTrailTaskSpawnFromRecordPayload *spawned;
    BattleTrailTaskSpawnFromRecordState *state;
    u32 handle;

    child = battle_task_node_create_counted(battle_trail_copy_task);
    arena_allocate_filled(&child->payload_24, sizeof(BattleTrailTaskSpawnFromRecordPayload), 0);
    spawned = child->payload_24;
    spawned->common_00 = task->payload_24->common_00;
    arena_allocate_filled(&spawned->record_4C, sizeof(BattleTrailTaskSpawnFromRecordState), 0);
    state = (BattleTrailTaskSpawnFromRecordState *)spawned->record_4C;
    state->block_18 = *block;
    state->value_0C = value;
    if (data != 0) {
        state->data_10 = GUEST(arena_allocate_tracked(0x40));
        memcpy(HOST(state->data_10), data, 0x40);
    }
    state->current_02 = 0;
    state->limit_04 = limit;
    battle_parse_save_command_name(((BattleResourceNode *)HOST(spawned->common_00.owner_10))->name_10, &handle);
    state->handle_14 = handle;
}

/*
 * battle_trail_task_spawn_from_record: spawn the trail task from a record with optional override data.
 *
 * Game: fills a 0x30-byte block from the record's header, position and scale and creates a
 *   battle_trail_copy_task.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: creates a task.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_trail_task_spawn_from_record(BattleTrailTaskSpawnFromRecordTask *task)
{
    BattleTrailTaskSpawnFromRecordRecord *record;
    void *data;
    BattleTrailTaskSpawnFromRecordBlock block;

    memset(&block, 0, sizeof(BattleTrailTaskSpawnFromRecordBlock));
    record = (BattleTrailTaskSpawnFromRecordRecord *)task->payload_24->record_4C;
    block.header_00 = record->header_1C;
    battle_vector_copy(&record->position_3C, &block.position_14);
    block.scale_20 = record->scale_10;
    data = HOST(record->data_0C);
    if (data != 0) {
        block.position_14.x = 0.0f;
        block.position_14.y = 0.0f;
        block.position_14.z = 0.0f;
        battle_trail_task_spawn_from_record_spawn(task, &block, record->value_04, HOST(record->data_0C), record->limit_AA);
    } else {
        battle_trail_task_spawn_from_record_spawn(task, &block, record->value_04, HOST(record->data_08), record->limit_AA);
    }
}

/* --- 0x80049130: spawn the trail task from the current task's payload --- */

/*
 * Departure from the decomp: the trail's payload is a host battle object (battle_object.h) of
 * sizeof(BattleObject): the copied model reference (its handle +0x10 a guest
 * address of a host registry node whose name is at host +0x10), the 0x48-byte trail
 * record as the host pointer at +0x50 and a 32-bit retail tail at host +0x58. The
 * trail record keeps retail layout, as battle_trail_copy_task reads it, so its matrix copy
 * (+0x10) is a guest address. The source record (battle_command_draqma_hand_task) keeps retail layout,
 * so its matrix (+0x08) and params (+0x1C) words are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Copies the effect's position and its params' header into a zeroed 0x30-byte block
 * and spawns a battle_trail_copy_task task with the effect's model reference, the block, the
 * owner word, a copy of the matrix when there is one, the params' trail length
 * (+0x56) and the resource id parsed from the model name (battle_parse_save_command_name).
 */

/*
 * battle_trail_task_spawn_from_payload: spawn the trail task from the current task's payload.
 *
 * Game: fills the block from the payload's position and the source entry's header and creates a
 *   battle_trail_copy_task.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: creates a task.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_trail_task_spawn_from_payload(BattleTrailTaskSpawnFromPayloadTask *task)
{
    BattleTrailTaskSpawnFromPayloadState *state;
    BattleTrailTaskSpawnFromPayloadTask *child;
    BattleTrailTaskSpawnFromPayloadPayload *spawned;
    BattleTrailTaskSpawnFromPayloadRecord *record;
    u32 value;
    void *data;
    BattleTrailTaskSpawnFromPayloadPayload *payload;
    s16 limit;
    BattleTrailTaskSpawnFromPayloadSource *source;
    BattleTrailTaskSpawnFromPayloadBlock block;
    u32 handle;

    payload = task->payload_24;
    record = (BattleTrailTaskSpawnFromPayloadRecord *)payload->record_4C;
    memset(&block, 0, sizeof(BattleTrailTaskSpawnFromPayloadBlock));
    battle_vector_copy(&payload->common_00.position_1C, &block.position_14);
    source = (BattleTrailTaskSpawnFromPayloadSource *)HOST(record->source_1C);
    block.header_00 = source->header_00;
    data = HOST(record->data_08);
    limit = source->value_56;
    value = record->value_04;
    child = battle_task_node_create_counted(battle_trail_copy_task);
    arena_allocate_filled(&child->payload_24, sizeof(BattleTrailTaskSpawnFromPayloadPayload), 0);
    spawned = child->payload_24;
    spawned->common_00 = task->payload_24->common_00;
    arena_allocate_filled(&spawned->record_4C, sizeof(BattleTrailTaskSpawnFromPayloadState), 0);
    state = (BattleTrailTaskSpawnFromPayloadState *)spawned->record_4C;
    state->block_18 = block;
    state->value_0C = value;
    if (data != 0) {
        state->data_10 = GUEST(arena_allocate_tracked(0x40));
        memcpy(HOST(state->data_10), data, 0x40);
    }
    state->current_02 = 0;
    state->limit_04 = limit;
    battle_parse_save_command_name(((BattleResourceNode *)HOST(spawned->common_00.owner_10))->name_10, &handle);
    state->handle_14 = handle;
}

/* --- 0x800492C0: spawn the trail task from a record carrying its own block fields --- */

/*
 * Departure from the decomp: the trail's payload is a host battle object
 * (battle_object.h) of sizeof(BattleObject): the copied model reference (its handle
 * +0x10 a guest address of a host registry node whose name is at host +0x10), the
 * 0x48-byte trail record as the host pointer at +0x50 and a 32-bit retail tail at
 * host +0x58. The trail record keeps retail layout, as battle_trail_copy_task reads it, so its
 * matrix copy (+0x10) is a guest address. battle_attached_effect_model_task's 0x1C0-byte record keeps
 * retail layout, so its attachment matrix (+0x08) is a guest address.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Copies the effect's callback header, position, scale, frame count, rate and kind
 * into a 0x30-byte block and spawns a battle_trail_copy_task task with the effect's model
 * reference, the block, the owner word, a copy of the attachment matrix when there
 * is one, the trail length and the resource id parsed from the model name
 * (battle_parse_save_command_name).
 */

/*
 * battle_trail_task_spawn_from_record_fields: spawn the trail task from a record carrying its own block fields.
 *
 * Game: as battle_trail_task_spawn_from_payload with the header, position, scale, count, rate and kind taken from the
 *   record.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: creates a task.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_trail_task_spawn_from_record_fields(BattleTrailTaskSpawnFromRecordTask *task)
{
    BattleTrailTaskSpawnFromRecordFieldsState *state;
    BattleTrailTaskSpawnFromRecordTask *child;
    BattleTrailTaskSpawnFromRecordPayload *spawned;
    BattleTrailTaskSpawnFromRecordFieldsRecord *record;
    u32 value;
    void *data;
    s16 limit;
    BattleTrailTaskSpawnFromRecordFieldsBlock block;
    u32 handle;

    record = (BattleTrailTaskSpawnFromRecordFieldsRecord *)task->payload_24->record_4C;
    block.header_00 = record->header_1C;
    battle_vector_copy(&record->position_40, &block.position_14);
    block.scale_20 = record->scale_0C;
    block.count_24 = record->count_10;
    block.rate_28 = record->rate_14;
    block.kind_2C = record->kind_19C;
    limit = record->limit_1BA;
    data = HOST(record->data_08);
    value = record->value_04;
    child = battle_task_node_create_counted(battle_trail_copy_task);
    arena_allocate_filled(&child->payload_24, sizeof(BattleTrailTaskSpawnFromRecordPayload), 0);
    spawned = child->payload_24;
    spawned->common_00 = task->payload_24->common_00;
    arena_allocate_filled(&spawned->record_4C, sizeof(BattleTrailTaskSpawnFromRecordFieldsState), 0);
    state = (BattleTrailTaskSpawnFromRecordFieldsState *)spawned->record_4C;
    state->block_18 = block;
    state->value_0C = value;
    if (data != 0) {
        state->data_10 = GUEST(arena_allocate_tracked(0x40));
        memcpy(HOST(state->data_10), data, 0x40);
    }
    state->current_02 = 0;
    state->limit_04 = limit;
    battle_parse_save_command_name(((BattleResourceNode *)HOST(spawned->common_00.owner_10))->name_10, &handle);
    state->handle_14 = handle;
}

/* --- 0x80049464: per-frame handler of a beam / ribbon effect between two points --- */

#define RESOURCE(child) ((struct BattleBeamEffectTaskResource *)HOST((child)->resource_3C))

/*
 * Departure from the decomp: the payload is the host battle object
 * (battle_object.h): the model snapshot keeps retail layout (its texture word +0x08
 * a guest address), the work record is the host pointer at +0x50 and the retail
 * tail at host +0x58. The 0x40-byte work record keeps retail layout, so its owner
 * task (+0x04), attachment matrix (+0x08), point buffer (+0x38) and params (+0x3C)
 * are guest addresses; the matrix passes through a host local (battle_effect_attachment_matrix_create,
 * battle_effect_attachment_matrix_free take a host `void **`). The draw context handed to battle_draw_wavy_line
 * carries the texture as the 32-bit word battle_draw_wavy_line declares at +0x1C, where the
 * decomp's `void *` would move every later field on the host.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 references the params' resource and records it in the payload tail. At
 * the start frame state 1 attaches the matrix to the owner (battle_effect_attachment_matrix_create), sets the
 * fade-in, fixes the move window, takes the end offset and allocates the point
 * buffer (12 bytes per segment; none ends the effect). State 3 fades in and out,
 * places the start point relative to the owner or through the matrix and the end
 * point relative to the owner, moves the end inside the move window, picks the
 * frame from the params' frame table and draws the beam (battle_draw_wavy_line) with the
 * params' widths, counts and colours. States 0xF9/0xFA release the resource, free
 * the buffer, detach and free the matrix (battle_effect_attachment_matrix_free), free the work, kill the
 * task and lower the pending count.
 */

void battle_beam_effect_task(BattleBeamEffectTaskTask *task)
{
    BattleBeamEffectTaskPayload *payload = task->payload_24;
    BattleBeamEffectTaskChild *child = payload->child_4C;
    void *handle;
    switch (task->state_19) {
    case 0:
        battle_mld_add_reference(RESOURCE(child)->helper_08);
        task->state_19 = 1;
        task->payload_24->helper_50 = RESOURCE(child)->helper_08;
        task->payload_24->helper_status_54 = -1;
        /* fall through */
    case 1:
        if (child->current_00 < RESOURCE(child)->start_14) {
            break;
        }
        handle = HOST(child->handle_08);
        battle_effect_attachment_matrix_create(RESOURCE(child)->flags_10, HOST(child->object_04),
                    RESOURCE(child)->index_122, &handle);
        child->handle_08 = GUEST(handle);
        if (child->current_00 >= RESOURCE(child)->end_18) {
            if (RESOURCE(child)->duration_1A != 0) {
                child->progress_0C = 1.0f /
                                     (f32)RESOURCE(child)->duration_1A +
                                     (-1.0f);
            } else {
                child->progress_0C = -1.0f;
            }
        } else {
            child->progress_0C = -1.0f;
        }
        if (RESOURCE(child)->start_16C >= RESOURCE(child)->end_16E) {
            RESOURCE(child)->end_16E = RESOURCE(child)->threshold_16;
        }
        task->state_19 = 3;
        battle_vector_copy((u8 *)RESOURCE(child) + 0x134, &child->vector_28);
        child->matrix_38 = GUEST(arena_allocate_tracked(*(s16 *)((u8 *)RESOURCE(child) + 0x146) * 0xC));
        if (child->matrix_38 == 0) {
            task->state_19 = 0xFA;
            break;
        }
        break;
    case 3:
        if (child->current_00 >= RESOURCE(child)->end_18 &&
            child->progress_0C < 0.0f &&
            child->current_00 < RESOURCE(child)->threshold_16) {
            child->progress_0C += 1.0f /
                                  (f32)RESOURCE(child)->duration_1A;
            if (child->progress_0C > 0.0f) {
                child->progress_0C = 0.0f;
            }
        }
        if (child->current_00 >= RESOURCE(child)->threshold_16 &&
            RESOURCE(child)->start_14 < RESOURCE(child)->threshold_16) {
            if (RESOURCE(child)->duration_1C != 0) {
                f32 duration = (f32)RESOURCE(child)->duration_1C;
                f32 decrement = 1.0f / duration;
                f32 progress = child->progress_0C;
                child->progress_0C = progress - decrement;
                if (child->progress_0C <= -1.0f) {
                    child->progress_0C = -1.0f;
                    task->state_19 = 0xFA;
                }
            } else {
                task->state_19 = 0xFA;
            }
        }
        if (child->handle_08 == 0) {
            battle_object_local_to_world((Vec3f *)((u8 *)RESOURCE(child) + 0x128),
                        &child->vector_10, HOST(child->object_04));
        } else {
            battle_point_transform_optional((Vec3f *)((u8 *)RESOURCE(child) + 0x128),
                        &child->vector_10, HOST(child->handle_08));
        }
        battle_object_local_to_world(&child->vector_28, &child->vector_1C,
                    HOST(child->object_04));
        if (child->current_00 >= RESOURCE(child)->start_16C &&
            child->current_00 < RESOURCE(child)->end_16E) {
            child->vector_28.x += RESOURCE(child)->offset_160;
            child->vector_28.y += RESOURCE(child)->offset_164;
            child->vector_28.z += RESOURCE(child)->offset_168;
        }
        child->result_34 = battle_effect_keyframe_value(child->index_02,
                                       (u8 *)RESOURCE(child) + 0x1E,
                                       *(s16 *)((u8 *)RESOURCE(child) + 0x11E),
                                       *(s16 *)((u8 *)RESOURCE(child) + 0x120));
        {
            BattleBeamEffectTaskContext context;
            battle_vector_copy(&child->vector_10, &context.first);
            battle_vector_copy(&child->vector_1C, &context.second);
            context.result = child->result_34;
            context.snapshot_value = *(GuestPtr *)(payload->snapshot_00 + 8);
            context.value_2C = RESOURCE(child)->value_140;
            context.count_30 = RESOURCE(child)->count_146;
            context.count_32 = RESOURCE(child)->count_148;
            context.value_34 = RESOURCE(child)->value_14C;
            context.value_38 = RESOURCE(child)->value_150;
            context.value_3C = RESOURCE(child)->value_154;
            context.value_40 = RESOURCE(child)->value_158;
            context.value_44 = RESOURCE(child)->value_15C;
            context.flags = RESOURCE(child)->flags_10;
            context.alpha_48 = (u8)(s32)((255.0f *
                                         (1.0f + child->progress_0C)));
            context.matrix_4C = HOST(child->matrix_38);
            context.multiplier_4A = child->index_02 *
                                   RESOURCE(child)->multiplier_170;
            battle_draw_wavy_line(&context.first);
        }
        child->index_02++;
        break;
    case 0xF9:
    case 0xFA:
        battle_mld_file_id_release(RESOURCE(child)->helper_08);
        if (child->matrix_38 != 0) {
            arena_free_list0_clone(HOST(child->matrix_38));
        }
        handle = HOST(child->handle_08);
        battle_effect_attachment_matrix_free(RESOURCE(child)->flags_10, HOST(child->object_04),
                    RESOURCE(child)->index_122, &handle);
        arena_free_list0_clone(child);
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    child->current_00++;
    battle_command_task_abort_check(RESOURCE(child), &task->state_19);
}

/* --- 0x800498F0: per-frame handler of a full-screen texture flash --- */

#define BATTLE_TEXTURE_FLASH_TASK_CONFIG(state) ((BattleTextureFlashTaskConfig *)HOST((state)->config_14))

/*
 * Departure from the decomp: the payload is a host battle object (battle_object.h): its
 * texture word (+0x08) is a guest address in the retail model reference, the work
 * record is the host pointer at +0x50 and the retail tail at host +0x58. The
 * 0x1C-byte work record keeps retail layout, so its params (+0x14) and params copy
 * (+0x18) words are guest addresses; the copy is allocated through a host local.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Uses the params copy when there is one. Phase 0 references the params' model,
 * records it in the payload tail and, with params flag 0x8000, makes a private
 * 0x128-byte copy of the params. At the start frame phase 1 sets the starting
 * opacity and, for flag 0x8000 without 0x80000, starts a rumble (sound_effect_play).
 * Phase 2 fades in, waits for battle flag 0x1000000 before ending (flag 0x8000),
 * fades out after the end frame, picks the texture frame (battle_effect_keyframe_value) and draws a
 * 640x480 quad with the payload's texture (or none with flag 0x200000), tinted by
 * the params colour, in blend mode 0x5000. Phases 0xF9/0xFA free the copy, release
 * the model, free the work, kill the task and lower the pending count.
 */

void battle_texture_flash_task(BattleTextureFlashTaskTask *task)
{
    BattleTextureFlashTaskPayload *payload = task->payload_24;
    BattleTextureFlashTaskState *state = payload->state_4C;
    BattleTextureFlashTaskConfig *copy;
    BattleTextureFlashTaskConfig *config;
    BattleScrollingOverlayTaskRenderState render;
    BattleScrollingOverlayTaskQuad quad;
    s32 saved;

    copy = (BattleTextureFlashTaskConfig *)HOST(state->copy_18);
    if (copy != 0) {
        config = copy;
    } else {
        config = BATTLE_TEXTURE_FLASH_TASK_CONFIG(state);
    }

    switch (task->phase_19) {
    case 0:
        battle_mld_add_reference(BATTLE_TEXTURE_FLASH_TASK_CONFIG(state)->model_08);
        task->payload_24->model_50 = BATTLE_TEXTURE_FLASH_TASK_CONFIG(state)->model_08;
        task->payload_24->marker_54 = -1;
        if (BATTLE_TEXTURE_FLASH_TASK_CONFIG(state)->flags_10 & 0x8000) {
            BattleTextureFlashTaskConfig *block;

            arena_allocate_filled(&block, 0x128, 0);
            state->copy_18 = GUEST(block);
            *block = *BATTLE_TEXTURE_FLASH_TASK_CONFIG(state);
        }
        task->phase_19 = 1;
    case 1:
        if (state->frame_00 < config->start_14) {
            break;
        }
        if (state->frame_00 >= config->fade_in_start_18) {
            if (config->fade_in_1A != 0) {
                state->opacity_08 = -1.0f + 1.0f / (f32)config->fade_in_1A;
            } else {
                state->opacity_08 = -1.0f;
            }
        } else {
            state->opacity_08 = -1.0f;
        }
        task->phase_19 = 2;
        if ((config->flags_10 & 0x8000) && !(config->flags_10 & 0x80000)) {
            sound_effect_play(4, 1, 0x1E);
        }
    case 2:
        if (state->frame_00 >= config->fade_in_start_18 &&
            state->opacity_08 < 0.0f &&
            state->frame_00 < config->end_16) {
            state->opacity_08 += 1.0f / (f32)config->fade_in_1A;
            if (state->opacity_08 > 0.0f) {
                state->opacity_08 = 0.0f;
            }
        }
        if (config->flags_10 & 0x8000) {
            if (state->flags_10 == 0 && (battle_state.flags & 0x1000000)) {
                state->flags_10 = 1;
            }
        } else {
            state->flags_10 = 1;
        }
        if (state->flags_10 != 0 && state->frame_00 >= config->end_16 &&
            config->start_14 < config->end_16) {
            if (config->fade_out_1C != 0) {
                state->opacity_08 -= 1.0f / (f32)config->fade_out_1C;
                if (state->opacity_08 <= -1.0f) {
                    state->opacity_08 = -1.0f;
                    task->phase_19 = 0xFA;
                }
            } else {
                task->phase_19 = 0xFA;
            }
        }
        state->transform_0C = battle_effect_keyframe_value(state->counter_02, (u8 *)config + 0x1E,
                                          config->transform_start_11E,
                                          config->transform_end_120);
        draw_context_init_default(&render);
        if (config->flags_10 & 0x20000000) {
            render.values[7] = 8;
            render.values[8] = 10;
        }
        if (draw_context_push(&render) != 0) {
            quad.x0 = 0;
            quad.y0 = 0;
            quad.x1 = 0x280;
            quad.y1 = 0x1E0;
            if (config->flags_10 & 0x200000) {
                quad.resource = 0;
                state->transform_0C = 0;
            } else {
                quad.resource = HOST(payload->resource_08);
                if (state->transform_0C < 0) {
                    state->transform_0C = 0;
                }
            }
            quad.texture = state->transform_0C;
            quad.color0[0] = (s32)(255.0f * state->opacity_08) + 0xFF;
            quad.color0[1] = config->red_124;
            quad.color0[2] = config->green_123;
            quad.color0[3] = config->blue_122;
            quad.color1[0] = (s32)(255.0f * state->opacity_08) + 0xFF;
            quad.color1[1] = config->red_124;
            quad.color1[2] = config->green_123;
            quad.color1[3] = config->blue_122;
            quad.color2[0] = (s32)(255.0f * state->opacity_08) + 0xFF;
            quad.color2[1] = config->red_124;
            quad.color2[2] = config->green_123;
            quad.color2[3] = config->blue_122;
            quad.color3[0] = (s32)(255.0f * state->opacity_08) + 0xFF;
            quad.color3[1] = config->red_124;
            quad.color3[2] = config->green_123;
            quad.color3[3] = config->blue_122;
            quad.u0 = 0;
            quad.v0 = 0;
            quad.u1 = 0xFF;
            quad.v1 = 0;
            quad.u2 = 0xFF;
            quad.v2 = 0xFF;
            quad.u3 = 0;
            quad.v3 = 0xFF;
            saved = battle_render_get_submit_flags();
            battle_render_set_submit_flags(0x5000);
            battle_draw_quad(&quad);
            battle_render_set_submit_flags(saved);
            ((void (*)(void *))draw_context_pop)(0);
        }
        state->counter_02++;
        break;
    case 0xF9:
    case 0xFA:
        if (copy != 0) {
            arena_free_list0_clone(copy);
        }
        battle_mld_file_id_release(config->model_08);
        arena_free_list0_clone(state);
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    }
    state->frame_00++;
    battle_command_task_abort_check(config, &task->phase_19);
}

/* --- 0x80049DC0: per-frame handler of a character colour flash --- */

#define RES(payload) ((Resource *)HOST((payload)->resource))

/*
 * Departure from the decomp: the 0x64-byte payload (battle_command_putcopymodel_start allocates it at retail size) keeps
 * retail layout, so its actor task (+0x04) and params (+0x60) words are guest
 * addresses. The actor's battle object keeps its model reference in retail layout
 * (battle_object.h): its texture (+0x08) and handle (+0x10, a host registry node
 * whose records (retail +0x2C) are at host +0x30) words are guest addresses and its
 * state is the host pointer at +0x50. The 0x29C battle state keeps retail layout,
 * so its resource (+0x158) and alternate texture (+0x1F4) are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * At the start frame state 0 sets the flash strength from the params colour, takes
 * the character's scale value (flag 0x80000000), selects the params' model records
 * (ninja_records_apply_selection_bitset) and waits for the params delay (flag 0x10000000). State 2 runs
 * until the end frame plus the duration, fading the strength (fade_value_step_toward_minus_one), and
 * draws the character (battle_character_draw_with_effect_colour) with its texture or, for flag 0x40000000, the
 * state's alternate texture, the params colour, offset and scale (mode 1 for flag
 * 0x20000000). States 0xF9/0xFA kill the task and lower the pending count.
 */

void battle_character_colour_flash_task(BattleCharacterColourFlashTaskTask *task)
{
    Object *object;
    BattleCharacterColourFlashTaskPayload *payload;
    Data *data;
    int mode = 0;
    payload = task->payload;
    object = ((Object *)TASK_SLOT0((SkiesTask *)HOST(payload->context)));
    data = object->data;
    switch (task->state)
    {
    case 0:
        if (payload->frame < payload->start)
            break;
        payload->value =
            -1.0f + (float)RES(payload)->color[0] / 255.0f;
        if ((RES(payload)->flags & 0x10000000) && RES(payload)->delay != 0)
            task->state = 1;
        else
            task->state = 2;
        if (RES(payload)->flags & 0x80000000)
            payload->scale = data->value;
        ninja_records_apply_selection_bitset(((BattleResourceNode *)HOST(object->source))->records_30, HOST(data->resource), object->count,
                    (u32 *)RES(payload)->transform, 0x100);
    case 1:
        if (payload->frame < payload->start + RES(payload)->delay)
            break;
        task->state = 2;
    case 2:
    {
        s16 end = payload->end;
        void *resource;
        if (RES(payload)->flags & 0x10000000)
            end += RES(payload)->delay;
        if (payload->frame > end + RES(payload)->duration)
            task->state = 0xFA;
        if (payload->frame >= end &&
            fade_value_step_toward_minus_one(&payload->value, RES(payload)->duration) == 0)
            task->state = 0xFA;
        if (!(RES(payload)->flags & 0x80000000))
            payload->scale = data->value;
        if (data->alternate && (RES(payload)->flags & 0x40000000))
            resource = HOST(data->alternate);
        else
            resource = HOST(object->resource);
        if (RES(payload)->flags & 0x20000000)
            mode = 1;
        battle_character_draw_with_effect_colour(HOST(payload->context), resource, 0, RES(payload)->vector,
                    RES(payload)->color, object->vector, mode, payload->scale,
                    payload->value, RES(payload)->scale);
    }
    break;
    case 0xF9:
    case 0xFA:
        task->flags |= 0x40;
        --battle_state.pending_command_tasks;
        return;
    }
    ++payload->frame;
    battle_command_task_abort_check(RES(payload), &task->state);
}

/* --- 0x8004A028: command task: run four timed actions --- */

/*
 * battle_command_task_four_timed_actions: command task: run four timed actions.
 *
 * Game: runs four timed actions with the global cancel and update controls; update mode skips the
 *   first two; cleanup restores the optional global setting and lowers the callback count.
 * In: the task.
 * Out: none.
 * Side effects: writes the stage state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_command_task_four_timed_actions(BattleCommandTaskFourTimedActionsTask *task) {
    u32 flags;
    signed char update = 0;

    if ((task->payload_24->flags_24 & 0x8000) != 0) {
        flags = battle_state.flags;
        if ((flags & 0x08000000) != 0) {
            if (task->payload_24->count_00 > task->payload_24->threshold_14 &&
                task->payload_24->count_00 > task->payload_24->threshold_18) {
                task->flags_18 |= 0x40;
                return;
            }
        }
        if ((flags & 0x04000000) != 0) {
            task->flags_18 |= 0x40;
            return;
        } else if ((flags & 0x02000000) != 0) {
            update = 1;
        }
    }

    switch (task->state_19) {
    case 0:
        if (update == 0) {
            if (task->payload_24->threshold_14 == task->payload_24->count_00 &&
                task->payload_24->action_16 != 0) {
                battle_stage_start_fade_bit29(task->payload_24->action_16);
            }
            if (task->payload_24->threshold_18 == task->payload_24->count_00 &&
                task->payload_24->action_1A != 0) {
                battle_stage_start_fade_bit31(task->payload_24->action_1A);
                battle_stage_set_flag_4000000(1);
            }
        }
        if (task->payload_24->threshold_1C == task->payload_24->count_00 &&
            task->payload_24->action_1E != 0) {
            battle_stage_start_fade_bit28(task->payload_24->action_1E);
        }
        if (task->payload_24->threshold_20 == task->payload_24->count_00 &&
            task->payload_24->action_22 != 0) {
            battle_stage_start_fade_bit30(task->payload_24->action_22);
            battle_stage_set_flag_4000000(0);
        }
        if ((task->payload_24->flags_24 & 0x4000) != 0) {
            battle_stage_set_flag_1000000(1);
        }
        if (task->payload_24->count_00 > task->payload_24->threshold_14 &&
            task->payload_24->count_00 > task->payload_24->threshold_18 &&
            task->payload_24->count_00 >
                task->payload_24->threshold_1C + task->payload_24->action_1E &&
            task->payload_24->count_00 >
                task->payload_24->threshold_20 + task->payload_24->action_22) {
            task->state_19 = 0xFA;
        }
        break;
    case 0xF9:
        battle_stage_fades_reset();
        /* fall through */
    case 0xFA:
        if ((task->payload_24->flags_24 & 0x4000) != 0) {
            battle_stage_set_flag_1000000(0);
        }
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    task->payload_24->count_00++;
    battle_command_task_abort_check((u8 *)task->payload_24 + 4, &task->state_19);
}

/* --- 0x8004A260: per-frame handler of a texture-animation effect on a character --- */

#define OWNER_PAYLOAD(state) (((BattleTextureAnimationEffectTaskOwner *)HOST((state)->owner))->payload)

/*
 * Departure from the decomp: both battle objects keep their model reference in retail
 * layout (battle_object.h), so their texture lists (+0x08) and the owner's fallback
 * list (+0x48) are guest addresses, and the states stay host pointers at +0x50. The
 * 0x124-byte work record keeps retail layout, so its owner task word (+0x04) is a
 * guest address.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Waits out (state 1 clears) the owner's flag 8. Each frame picks a texture frame
 * from the params' frame table (battle_effect_keyframe_value) and copies it from this effect's
 * texture list, or the owner's fallback list, into the owner's current texture slot
 * (battle_texture_find_tk_or_tx, battle_texture_list_copy_entry); it ends on the owner's flag 8, when there is no
 * source list, or when the owner's state reports finished (+0x70). States 249/250
 * free the work, kill the task and lower the pending count.
 */

void battle_texture_animation_effect_task(BattleTextureAnimationEffectTaskTask *task) {
    BattleTextureAnimationEffectTaskPayload *payload = task->payload;
    BattleTextureAnimationEffectTaskState *state = payload->state;
    OwnerState *owner_state = OWNER_PAYLOAD(state)->state;
    switch (task->state) {
    case 1:
        owner_state->flags &= ~8u;
        task->state = 2;
        break;
    case 0:
        if (owner_state->flags & 8) {
            task->state = 1;
            return;
        }
        task->state = 2;
    case 2:
        if (owner_state->flags & 8) {
            task->state = 250;
            return;
        }
        {
            s16 selected = battle_effect_keyframe_value((s16)state->tick, state->config.table,
                                       state->config.first, state->config.last);
            if (selected >= 0) {
                s16 destination = battle_texture_find_tk_or_tx(HOST(OWNER_PAYLOAD(state)->table));
                if (payload->table != 0)
                    battle_texture_list_copy_entry(HOST(OWNER_PAYLOAD(state)->table), (u16)destination, HOST(payload->table),
                                (u16)selected);
                else if (OWNER_PAYLOAD(state)->fallback != 0)
                    battle_texture_list_copy_entry(HOST(OWNER_PAYLOAD(state)->table), (u16)destination,
                                HOST(OWNER_PAYLOAD(state)->fallback), (u16)selected);
                else
                    task->state = 250;
            }
        }
        if (owner_state->finished != 0)
            task->state = 250;
        break;
    case 249:
    case 250:
        arena_free_list0_clone(state);
        task->flags |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }
    state->tick++;
    battle_command_task_abort_check(&state->config, &task->state);
}

/* --- 0x8004A40C: per-frame handler of an effect that orbits its owner --- */

/*
 * Departure from the decomp: the payload is a host battle object (battle_object.h): the
 * model reference keeps retail layout, so its model (+0x00), +0x04, texture
 * (+0x08), motion (+0x0C, the 32-bit word battle_model_record_read_chunk_value stores) and handle (+0x10, a
 * host registry node whose model file is at +0x08 and name at host +0x10) words are
 * guest addresses; the record is the host pointer at +0x50 and the retail tail is
 * at host +0x58, the id 32 bits where the decomp declares a pointer. The 0x1A0-byte
 * record keeps retail layout: the owner task (+0x08), attachment matrix (+0x0C) and
 * model node (+0x28) are guest addresses; the matrix and node pass through a host
 * local (battle_effect_attachment_matrix_create, battle_effect_attachment_matrix_free and battle_object_operation_return_one take host pointers), and
 * battle_model_record_read_chunk_value's second record value through a 32-bit local. Trail copies
 * (battle_trail_copy_task) get a sizeof(BattleObject) payload and a 0x48-byte retail record
 * with the owner word as a guest address. The owner's slot 0 and state are where
 * the decomp's views put them (host +0x28, +0x50).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 1 attaches the matrix to the owner (battle_effect_attachment_matrix_create). At the start frame state
 * 2 places the orbit centre relative to the owner by attach mode or through the
 * matrix, sets the fade-in, the start rotation and scale, loads the motion
 * (battle_model_record_read_chunk_value) and finds the textured node (battle_object_operation_return_one). State 3 sets the owner's
 * flag 0x80000000 or 0x40000000 by mode, fades in and out, spins, picks the sprite
 * frame, steps the motion phase, animates the texture, re-places the centre after a
 * half turn, orbits it around the owner's attach direction (battle_object_copy_registry_position,
 * battle_camera_offset_rotated_by_distance), and draws it as a sprite (battle_effect_draw_quad) or a model (battle_model_reference_draw_blended /
 * battle_model_reference_draw_with_motion); every `spawn_interval` frames it spawns a trail copy (battle_trail_copy_task).
 * States 0xF9/0xFA set the owner's flag 0x00200000, clear its mode flag, detach and
 * free the matrix (battle_effect_attachment_matrix_free), free the record, kill the task and lower the
 * pending count.
 */

/* Sequencer block driven by battle_command_task_abort_check followed by the effect flags word:
 * bits 0-3 select the position source, 0x04000000 forces direct rendering,
 * 0x08000000 clamps the animation phase, 0x20000000 selects the direct variant.
 */

/* Initial block copied into a spawned battle_trail_copy_task child at offset 0x18. */

static inline void SpawnChild(EffectTask *task)
{
    EffectState *source;
    s16 duration;
    SkiesTask *owner;
    EffectTask *spawned;
    EffectPayload *payload;
    ChildState *child;
    ChildInit init;
    u32 handle;

    source = task->payload_24->state_4C;
    init.header_00 = source->header_2C;
    init.header_00.flags_10 = source->header_2C.flags_10 & ~0xF;
    init.header_00.flags_10 |= 1;
    battle_vector_copy(&source->base_50, &init.base_14);
    init.fade_20 = source->fade_10;
    init.computed_24 = source->computed_14;
    init.phase_28 = source->phase_18;
    init.render_value_2C = source->render_value_19C;
    duration = source->child_duration_19A;
    owner = (SkiesTask *)HOST(source->owner_08);

    spawned = battle_task_node_create_counted(battle_trail_copy_task);
    arena_allocate_filled(&spawned->payload_24, sizeof(EffectPayload), 0);
    payload = spawned->payload_24;
    payload->common_00 = task->payload_24->common_00;
    arena_allocate_filled(&payload->state_4C, sizeof(ChildState), 0);
    child = (ChildState *)payload->state_4C;
    child->init_18 = init;
    child->owner_0C = GUEST(owner);
    child->start_02 = 0;
    child->duration_04 = duration;
    battle_parse_save_command_name(((BattleResourceNode *)HOST(payload->common_00.model_10))->name_10, &handle);
    child->handle_14 = handle;
}

void battle_orbiting_effect_task(EffectTask *task)
{
    EffectState *state = task->payload_24->state_4C;
    EffectPayload *payload = task->payload_24;
    BattleOrbitingEffectTaskOwnerState *owner = ((BattleOrbitingEffectTaskOwnerPayload *)TASK_SLOT0((SkiesTask *)HOST(state->owner_08)))->state_4C;
    void *pointer;

    switch (task->state_19) {
    case 0:
        task->state_19 = 1;
        /* fall through */
    case 1:
        pointer = HOST(state->attachment_0C);
        ((void (*)(u32, void *, int, void *))battle_effect_attachment_matrix_create)(state->header_2C.flags_10, HOST(state->owner_08),
                    (s16)state->parameter_4C, &pointer);
        state->attachment_0C = GUEST(pointer);
        task->state_19 = 2;
        break;

    case 2:
        if (state->frame_00 < state->start_40) {
            break;
        }
        task->state_19 = 3;
        if (state->attachment_0C == 0) {
            switch (state->header_2C.flags_10 & 0xF) {
            case 3:
                battle_character_aim_at_last_node(&state->base_50, &state->position_1C,
                            HOST(state->owner_08));
                break;
            case 0:
                battle_object_local_to_world(&state->base_50, &state->position_1C,
                            HOST(state->owner_08));
                break;
            case 1:
                battle_vector_copy(&state->base_50, &state->position_1C);
                break;
            }
        } else {
            battle_point_transform_optional(&state->base_50, &state->position_1C,
                        HOST(state->attachment_0C));
        }
        if (state->frame_00 >= state->fade_start_46) {
            if (state->fade_in_48 != 0) {
                state->fade_10 = -1.0f + 1.0f / (f32)state->fade_in_48;
            } else {
                state->fade_10 = -1.0f;
            }
        } else {
            state->fade_10 = -1.0f;
        }
        /* Degrees to 16-bit binary angle units (65536 / 360). */
        payload->common_00.angle_28[0] = (s32)(182.04445f * state->initial_angle_5C.x);
        payload->common_00.angle_28[1] = (s32)(182.04445f * state->initial_angle_5C.y);
        payload->common_00.angle_28[2] = (s32)(182.04445f * state->initial_angle_5C.z);
        battle_vector_copy(&state->initial_scale_68, &payload->common_00.scale_34);
        battle_model_record_read_chunk_value(((BattleResourceNode *)HOST(payload->common_00.model_10))->model_08, &payload->common_00.animation_0C, 0,
                    (s16)payload->common_00.model_index_16);
        if (state->pair_18C[0] != 0 || state->pair_18C[1] != 0) {
            battle_object_operation_return_one(HOST(payload->common_00.object_00), &pointer);
            state->handle_28 = GUEST(pointer);
            chunk_edit_set_texture_flags_file(HOST(payload->common_00.object_00), 0);
        }
        /* fall through */

    case 3:
        switch (state->owner_flag_mode_19E) {
        case 1:
            owner->flags_1EC |= 0x80000000;
            break;
        case 2:
            owner->flags_1EC |= 0x40000000;
            break;
        }

        if (state->frame_00 >= state->fade_start_46 && state->fade_10 < 0.0f &&
            state->angle_04 < (f32)state->duration_44) {
            state->fade_10 += 1.0f / (f32)state->fade_in_48;
            if (state->fade_10 > 0.0f) {
                state->fade_10 = 0.0f;
            }
        }
        if (state->count_02 >= state->duration_44) {
            if (state->fade_out_4A != 0) {
                state->fade_10 -= 1.0f / (f32)state->fade_out_4A;
                if (state->fade_10 <= -1.0f) {
                    state->fade_10 = -1.0f;
                    task->state_19 = 0xFA;
                }
            } else {
                task->state_19 = 0xFA;
            }
        }

        if (state->angle_start_194 == state->angle_end_196 ||
            (state->angle_end_196 > state->frame_00 &&
             state->angle_start_194 <= state->frame_00)) {
            payload->common_00.angle_28[0] += (s32)(182.04445f * state->angle_step_17C.x);
            payload->common_00.angle_28[1] += (s32)(182.04445f * state->angle_step_17C.y);
            payload->common_00.angle_28[2] += (s32)(182.04445f * state->angle_step_17C.z);
        }

        state->computed_14 = battle_effect_keyframe_value(state->count_02, state->transform_74,
                                         state->transform_start_174,
                                         state->transform_end_176);
        if (payload->common_00.animation_0C != 0) {
            state->phase_18 += state->phase_step_190;
            if (state->phase_18 >=
                (f32)((EffectAnimation *)HOST(payload->common_00.animation_0C))->frame_count_04 - 1.0f) {
                if ((state->header_2C.flags_10 & 0x08000000) != 0) {
                    state->phase_18 =
                        (f32)((EffectAnimation *)HOST(payload->common_00.animation_0C))->frame_count_04 - 1.0f;
                } else {
                    state->phase_18 = 0.0f;
                }
            }
        }
        if (state->pair_18C[0] != 0 || state->pair_18C[1] != 0) {
            s16 values[2];
            values[0] = state->pair_18C[0];
            values[1] = state->pair_18C[1];
            chunk_edit_first_drawable_chunk(HOST(state->handle_28), values, 0);
        }

        {
            Vec3f direction = battle_orbit_direction;
            if (state->angle_04 >= 180.0f || state->angle_04 <= -180.0f) {
                if (state->attachment_0C == 0) {
                    switch (state->header_2C.flags_10 & 0xF) {
                    case 3:
                        battle_character_aim_at_last_node(&state->base_50, &state->position_1C,
                                    HOST(state->owner_08));
                        break;
                    case 0:
                        battle_object_local_to_world(&state->base_50, &state->position_1C,
                                    HOST(state->owner_08));
                        break;
                    case 1:
                        battle_vector_copy(&state->base_50, &state->position_1C);
                        break;
                    }
                } else {
                    battle_point_transform_optional(&state->base_50, &state->position_1C,
                                HOST(state->attachment_0C));
                }
            }
            battle_object_copy_registry_position(HOST(state->owner_08), &direction);
            battle_camera_offset_rotated_by_distance(&payload->common_00.position_1C, &state->position_1C, &direction,
                        0.0f, state->angle_04, state->scale_188);
        }

        if (state->frame_00 >= state->motion_start_42 &&
            state->frame_00 < state->duration_44 + state->start_40) {
            state->angle_04 += state->angle_step_178;
        }

        if ((state->header_2C.flags_10 & 0x04000000) != 0 ||
            payload->common_00.object_00 == 0) {
            int direct = 0;
            int mode;
            if ((state->header_2C.flags_10 & 0x20000000) != 0) {
                direct = 1;
            }
            if (state->computed_14 < 0) {
                state->computed_14 = 0;
            }
            mode = battle_effect_flags_to_render_mode(state->header_2C.flags_10);
            battle_effect_draw_quad(direct, payload, state->computed_14,
                        state->fade_10, 0, state->render_value_19C, mode);
        } else {
            RenderContext context;
            u8 saved_output;
            void *frame;
            GuestPtr found;

            draw_context_init_default(&context);
            saved_output = payload->common_00.output_44;
            battle_effect_render_context_init(&context, state->fade_10, state->header_2C.flags_10,
                        &payload->common_00.output_44);
            if (draw_context_push(&context) != 0) {
                render_texture_select_list(HOST(payload->common_00.resource_08));
                found = 0;
                battle_model_record_read_chunk_value(((BattleResourceNode *)HOST(payload->common_00.model_10))->model_08, &found, 1,
                            (s16)payload->common_00.model_index_16);
                frame = HOST(found);
                if (frame != 0) {
                    battle_model_reference_draw_blended(payload, state->computed_14, 0,
                                HOST(payload->common_00.animation_0C), frame, state->phase_18);
                } else {
                    battle_model_reference_draw_with_motion(payload, state->computed_14, 0,
                                HOST(payload->common_00.animation_0C), state->phase_18, frame);
                }
                draw_context_pop(0);
            }
            payload->common_00.output_44 = saved_output;
        }

        if (state->spawn_interval_198 != 0 &&
            state->frame_00 >= state->motion_start_42 &&
            state->frame_00 < state->duration_44 + state->start_40 &&
            state->count_02 % state->spawn_interval_198 == 0) {
            SpawnChild(task);
        }
        state->count_02++;
        break;

    case 0xF9:
    case 0xFA:
        owner->flags_F0 |= 0x00200000;
        switch (state->owner_flag_mode_19E) {
        case 1:
            owner->flags_1EC &= ~0x80000000;
            break;
        case 2:
            owner->flags_1EC &= ~0x40000000;
            break;
        }
        pointer = HOST(state->attachment_0C);
        ((void (*)(u32, void *, s16, void *))battle_effect_attachment_matrix_free)(state->header_2C.flags_10, HOST(state->owner_08),
                    state->parameter_4C, &pointer);
        arena_free_list0_clone(state);
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    }

    state->frame_00++;
    battle_command_task_abort_check(state->header_2C.sequence_00, &task->state_19);
}

/* --- 0x8004AD38: per-frame handler of the "WEAPON CONT" command task (kind-2 model --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the 0x3C-byte task payload keeps the retail layout
 * battle_command_weapon_cont_start creates it in: the context actor task (+0x04) and the found entry
 * task (+0x08) are guest addresses, where the decomp's view put a host pointer at
 * +0x08 that moved every later field; battle_ma_model_find_first returns the entry through a host
 * pointer, so it goes through a host local. The entry's battle object state is its
 * host pointer at +0x50. When battle_ma_model_find_first finds no entry the task ends through
 * state 250 with an empty entry word; retail then writes through address 0 (low
 * memory on the console), the host skips that store.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Finds the first "MA?1"/"MA?2" battle model (battle_ma_model_find_first; ends when none), marks
 * it (flag 0x80000000 of its +0xF0) and fades its +0x164 value over the params' two
 * windows (+0x30/+0x32 and +0x34/+0x36) by per-frame steps, then clears the mark
 * and decrements the pending count; state 249 also restores the value. Advances the
 * command script (the params copy at +0x14) each frame.
 */

void battle_command_weapon_cont_task(BattleCommandWeaponContTaskNode *node) {
    BattleCommandWeaponContTaskPayload *payload = node->payload_24;
    s16 duration;
    BattleCommandWeaponContTaskState *state;
    SkiesTask *found;

    switch (node->state_19) {
    case 0:
        if (battle_ma_model_find_first(&found) != 0) {
            payload->entry_08 = GUEST(found);
            node->state_19 = 1;
            state = ((BattleCommandWeaponContTaskEntryPayload *)TASK_SLOT0((SkiesTask *)HOST(payload->entry_08)))->state_4C;
            state->flags_F0 |= 0x80000000;
        } else {
            node->state_19 = 250;
            break;
        }
        /* fall through */
    case 1:
        state = ((BattleCommandWeaponContTaskEntryPayload *)TASK_SLOT0((SkiesTask *)HOST(payload->entry_08)))->state_4C;
        state->flags_F0 |= 0x80000000;

        if (payload->count_00 >= payload->start_34) {
            duration = payload->duration_34;

            if (duration != 0) {
                if (payload->count_00 == payload->start_34 &&
                    state->value_164 < 0.0f) {
                    payload->delta_0C =
                        state->value_164 / (f32)duration * -1.0f;
                }
                if (payload->count_00 <
                    payload->start_34 + payload->duration_34) {
                    state->value_164 += payload->delta_0C;
                    if (state->value_164 > 0.0f) {
                        state->value_164 = 0.0f;
                    }
                }
            }
        }

        if (payload->count_00 >= payload->start_30) {
            duration = payload->duration_30;

            if (duration != 0) {
                if (payload->count_00 == payload->start_30 &&
                    state->value_164 > -1.0f) {
                    payload->delta_10 =
                        (1.0f + state->value_164) /
                        (f32)duration * -1.0f;
                }
                if (payload->count_00 <
                    payload->start_30 + payload->duration_30) {
                    state->value_164 += payload->delta_10;
                    if (state->value_164 <= -1.0f) {
                        state->value_164 = -1.0f;
                    }
                }
            }
        }

        if (payload->count_00 >= payload->start_34 + payload->duration_34 &&
            payload->count_00 >= payload->start_30 + payload->duration_30) {
            node->state_19 = 250;
        }
        break;

    case 249:
        if (payload->entry_08 != 0) {
            ((BattleCommandWeaponContTaskEntryPayload *)TASK_SLOT0((SkiesTask *)HOST(payload->entry_08)))->state_4C->value_164 = 0.0f;
        }
        /* fall through */
    case 250:
        if (payload->entry_08 != 0) {
            ((BattleCommandWeaponContTaskEntryPayload *)TASK_SLOT0((SkiesTask *)HOST(payload->entry_08)))->state_4C->flags_F0 &= ~0x80000000;
        }
        node->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;

    default:
        break;
    }

    payload->count_00++;
    battle_command_task_abort_check((u8 *)payload + 0x14, &node->state_19);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8004AFD8: per-frame handler of the weapon effect controller (battle_command_weapon_cont_start's task --- */

#define ENTRY(payload) ((SkiesTask *)HOST((payload)->entry_08))

/*
 * Departure from the decomp: the 0x3C-byte payload keeps retail layout
 * (battle_command_weapon_cont_start allocates it at retail size), so its actor task (+0x04) and
 * attachment task (+0x08) words are guest addresses; battle_character_attachment_task returns the
 * attachment through a host local. The attachment's battle object keeps its model
 * reference in retail layout (battle_object.h; its handle +0x10 a host registry
 * node whose name is at host +0x10) and its work record is the host pointer at
 * +0x50; that record keeps retail layout, so its two matrices (+0x08, +0x0C) are
 * guest addresses. Trail copies (battle_trail_copy_task) get a sizeof(BattleObject) payload
 * instead of 0x58 and a 0x48-byte retail record whose matrix words (+0x0C, +0x10)
 * are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 fetches the actor's attachment task (battle_character_attachment_task, slot arg_38), or ends,
 * and marks its record (flag 0x08000000). State 1 spawns trail copies (battle_trail_copy_task)
 * of the attachment in the spawn window every spawn_interval frames, each with the
 * record's header in world mode 2, its offset and fade and a copy of its model
 * matrix; fades the attachment out and back in over the two windows; toggles the
 * attachment's matrix (battle_motion_matrix_suspend_or_resume) at the two event frames; and ends after every
 * window. State 249 restores the fade; 250 clears the mark, kills the task and
 * lowers the pending count.
 */

/* Matching-only literal ordering for the shared retail pool at 80348698.
 * The production function selector discards these helpers and this duplicate
 * pool, retaining the target body and references to the existing constants.
 */
f32 order_minus_one(void) { return -1.0f; }
f32 order_one(void) { return 1.0f; }
f32 order_zero(void) { return 0.0f; }
f32 order_byte_max(void) { return 255.0f; }

static inline void SpawnNode(BattleWeaponEffectControllerTaskPayload *payload, SkiesTask *entry, BattleWeaponEffectControllerTaskSource *source)
{
    BattleWeaponEffectControllerTaskParams params;
    u32 handle;
    u8 *data_0C;
    u8 *data_08;
    BattleWeaponEffectControllerTaskNewNode *spawned;
    BattleWeaponEffectControllerTaskNewMiddle *middle;
    BattleWeaponEffectControllerTaskState *state;
    s16 kind;

    kind = payload->spawn_kind_2A;
    params.head = source->head_18;
    params.head.mode_10 &= 0xFFFFFFF0;
    params.head.mode_10 |= 2;
    battle_vector_copy(source->extra_30, params.extra_14);
    params.value_20 = source->value_10;
    data_0C = HOST(source->data_0C);
    data_08 = HOST(source->data_08);

    spawned = battle_task_node_create_counted(battle_trail_copy_task);
    arena_allocate_filled(&spawned->middle_24, sizeof(BattleObject), 0);
    middle = spawned->middle_24;
    middle->header = ((BattleWeaponEffectControllerTaskMiddle *)TASK_SLOT0(entry))->header;
    arena_allocate_filled(&middle->state_4C, 0x48, 0);
    state = middle->state_4C;
    state->params_18 = params;
    state->data_0C = GUEST(data_08);
    if (data_0C != 0) {
        state->copy_10 = GUEST(arena_allocate_tracked(0x40));
        memcpy(HOST(state->copy_10), data_0C, 0x40);
    }
    state->field_02 = 0;
    state->kind_04 = kind;
    battle_parse_save_command_name(((BattleResourceNode *)HOST(middle->header.table_10))->name_10, &handle);
    state->handle_14 = handle;
}

void battle_weapon_effect_controller_task(BattleWeaponEffectControllerTaskNode *node) {
    BattleWeaponEffectControllerTaskPayload *payload = node->payload_24;
    s16 duration;
    s32 count;
    s32 first_event;
    BattleWeaponEffectControllerTaskSource *source;
    SkiesTask *entry;
    SkiesTask *found;

    switch (node->state_19) {
    case 0:
        if (battle_character_attachment_task(HOST(payload->arg_04), &found, payload->arg_38) != 0) {
            payload->entry_08 = GUEST(found);
            node->state_19 = 1;
            source = ((BattleWeaponEffectControllerTaskMiddle *)TASK_SLOT0(ENTRY(payload)))->source_4C;
            source->flags_04 |= 0x08000000u;
        } else {
            node->state_19 = 250;
            break;
        }
        /* fall through */
    case 1:
        entry = ENTRY(payload);
        source = ((BattleWeaponEffectControllerTaskMiddle *)TASK_SLOT0(entry))->source_4C;

        if (payload->count_00 >= payload->spawn_start_24 &&
            payload->count_00 < payload->spawn_end_26 &&
            payload->spawn_start_24 != payload->spawn_end_26 &&
            payload->count_00 % payload->spawn_interval_28 == 0) {
            SpawnNode(payload, entry, source);
        }

        if (payload->count_00 >= payload->start_34) {
            duration = payload->duration_34;

            if (duration != 0) {
                if (payload->count_00 == payload->start_34 &&
                    source->value_10 < 0.0f) {
                    payload->delta_0C =
                        source->value_10 / (f32)duration * -1.0f;
                }
                if (payload->count_00 <
                    payload->start_34 + payload->duration_34) {
                    source->value_10 += payload->delta_0C;
                    if (source->value_10 > 0.0f) {
                        source->value_10 = 0.0f;
                    }
                }
            }
        }

        if (payload->count_00 >= payload->start_30) {
            duration = payload->duration_30;

            if (duration != 0) {
                if (payload->count_00 == payload->start_30 &&
                    source->value_10 > -1.0f) {
                    payload->delta_10 =
                        (1.0f + source->value_10) /
                        (f32)duration * -1.0f;
                }
                if (payload->count_00 <
                    payload->start_30 + payload->duration_30) {
                    source->value_10 += payload->delta_10;
                    if (source->value_10 <= -1.0f) {
                        source->value_10 = -1.0f;
                    }
                }
            }
        }

        count = payload->count_00;
        first_event = payload->event_2C;
        if ((count == first_event || count == payload->event_2E) &&
            first_event != payload->event_2E) {
            battle_motion_matrix_suspend_or_resume(HOST(source->data_0C));
        }

        if (payload->count_00 >= payload->spawn_end_26 &&
            payload->count_00 >= payload->event_2E &&
            payload->count_00 >= payload->start_34 + payload->duration_34 &&
            payload->count_00 >= payload->start_30 + payload->duration_30) {
            node->state_19 = 250;
        }
        break;

    case 249:
        ((BattleWeaponEffectControllerTaskMiddle *)TASK_SLOT0(ENTRY(payload)))->source_4C->value_10 = 0.0f;
        /* fall through */
    case 250:
        ((BattleWeaponEffectControllerTaskMiddle *)TASK_SLOT0(ENTRY(payload)))->source_4C->flags_04 &= ~0x08000000u;
        node->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;

    default:
        break;
    }

    payload->count_00++;
    battle_command_task_abort_check((u8 *)payload + 0x14, &node->state_19);
}

/* --- 0x8004B458: per-frame handler of an effect trail copy --- */

/*
 * Departure from the decomp: the payload is a host battle object (battle_object.h): the model reference
 * keeps retail layout, so its model (+0x00), texture (+0x08), motion (+0x0C) and
 * handle (+0x10, a host registry node whose model file is at +0x08) words are guest
 * addresses, the record is the host pointer at +0x50 and the retail tail is at host
 * +0x58. The 0x48-byte record (battle_trail_task_spawn_from_record, battle_trail_task_spawn_from_payload, battle_trail_task_spawn_from_record_fields, battle_orbiting_effect_task,
 * battle_weapon_effect_controller_task) keeps retail layout: the owner task (+0x0C) and matrix copy (+0x10)
 * are guest addresses and the resource word (+0x14) is a 32-bit id. battle_model_record_read_chunk_value's
 * second record value comes back through a 32-bit local.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 references the record's resource and records it in the payload tail;
 * state 1 sets the fade rate. State 2 fades the copy out after its delay (ending at
 * full transparency or after the fade time), places it relative to the owner by
 * attach mode unless it has its own matrix, and draws it as a sprite (battle_effect_draw_quad;
 * flag 0x04000000 or no model) or as a model with its frozen motion phase
 * (battle_model_reference_draw_blended with a second motion, else battle_model_reference_draw_with_motion). States 249/250 release the
 * resource, free the matrix copy and the record, kill the task and lower the
 * pending count.
 */

void battle_trail_copy_task(BattleTrailCopyTaskNode *node) {
    BattleTrailCopyTaskPayload *payload = node->payload_24;
    BattleTrailCopyTaskState *state = payload->state_4C;

    switch (node->state_19) {
    case 0:
        battle_mld_add_reference(state->handle_14);
        node->state_19 = 1;
        node->payload_24->resource_50 = (u32)state->handle_14;
        node->payload_24->resource_54 = (u32)-1;
        /* fall through */
    case 1:
        if (state->duration_04 != 0) {
            state->rate_08 = (1.0f + state->value_38) / (f32)state->duration_04;
        }
        node->state_19 = 2;
        /* fall through */
    case 2:
        if (state->count_00 >= state->limit_02) {
            if (state->rate_08 != 0.0f) {
                state->value_38 -= state->rate_08;
                if (state->count_00 > state->limit_02 + state->duration_04 ||
                    state->value_38 <= -1.0f) {
                    state->value_38 = -1.0f;
                    node->state_19 = 250;
                }
            } else {
                node->state_19 = 250;
            }
        }

        if (state->resource_10 == 0) {
            switch (state->flags_28 & 0xF) {
            case 2:
                break;
            case 3:
                battle_character_aim_at_last_node(&state->position_2C, &payload->position_1C, HOST(state->resource_0C));
                break;
            case 0:
                battle_object_local_to_world(&state->position_2C, &payload->position_1C, HOST(state->resource_0C));
                break;
            }
        } else {
            battle_vector_copy(&state->position_2C, &payload->position_1C);
        }

        if ((state->flags_28 & 0x04000000) != 0 || payload->resource_00 == 0) {
            int enabled = 0;
            int mode;
            f32 amount;
            if ((state->flags_28 & 0x20000000) != 0) {
                enabled = 1;
            }
            if (state->index_3C < 0) {
                state->index_3C = 0;
            }
            mode = battle_effect_flags_to_render_mode(state->flags_28);
            amount = state->value_38;
            battle_effect_draw_quad(enabled, payload, state->index_3C, amount, HOST(state->resource_10),
                        state->index_44, mode);
        } else {
            RenderContext context;
            u8 old_active;
            f32 amount;
            draw_context_init_default(&context);
            old_active = payload->active_44;
            amount = state->value_38;
            battle_effect_render_context_init(&context, amount, state->flags_28, &payload->active_44);
            if (draw_context_push(&context) != 0) {
                render_texture_select_list(HOST(payload->resource_08));
                {
                    GuestPtr found = 0;
                    void *handle;
                    battle_model_record_read_chunk_value(((BattleResourceNode *)HOST(payload->resource_10))->model_08, &found, 1,
                                (s16)payload->index_16);
                    handle = HOST(found);
                    if (handle != 0) {
                        battle_model_reference_draw_blended(payload, state->index_3C, HOST(state->resource_10),
                                    HOST(payload->resource_0C), handle, state->value_40);
                    } else if ((state->flags_28 & 0x8000) != 0 && state->resource_10 != 0 &&
                               payload->resource_0C != 0) {
                        ((void (*)(BattleTrailCopyTaskPayload *, s16, void *, void *, f32))battle_model_reference_draw_with_motion)(payload, state->index_3C, HOST(state->resource_10), 0,
                                    state->value_40);
                    } else {
                        ((void (*)(BattleTrailCopyTaskPayload *, s16, void *, void *, f32))battle_model_reference_draw_with_motion)(payload, state->index_3C, HOST(state->resource_10),
                                    HOST(payload->resource_0C), state->value_40);
                    }
                }
                draw_context_pop(0);
            }
            payload->active_44 = old_active;
        }
        break;
    case 249:
    case 250:
        battle_mld_file_id_release(state->handle_14);
        if (state->resource_10 != 0) {
            arena_free_list0_clone(HOST(state->resource_10));
        }
        arena_free_list0_clone(state);
        node->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    state->count_00++;
    battle_command_task_abort_check(&state->pad_18[0], &node->state_19);
}

/* --- 0x8004B7C4: per-frame handler of a target sweep that picks grid cells under a moving probe --- */

/* skies: --trace-area (src/devtools/trace.c). */
extern void skies_trace_area_probe(int owner, int found, int probes, float x, float z);

#define BATTLE_TARGET_SWEEP_TASK_OWNER(payload) ((SkiesTask *)HOST((payload)->owner_04))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the 0x5C-byte payload keeps retail layout
 * (battle_command_colision_box_start allocates it at retail size), so its owner task (+0x04) and joint
 * matrix (+0x08) words are guest addresses. The owner's slot 0 and state are where
 * the decomp's views put them (host +0x28, +0x50), and the 0x29C battle state keeps
 * retail layout, so its model table (+0x154) is a guest address.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 marks the owner busy (flags 0x80000, 0x40000) and fetches its action pair
 * (battle_actor_effective_mode). At the start frame state 1 builds a joint matrix on the owner's
 * model for attach mode 2. State 2 moves a probe (one, three or five points by
 * flags 0x1000/0x800) by its velocity, through the matrix or relative to the owner,
 * finds the grid cell under it (battle_grid_character_at, retrying one step back) and, for a
 * free cell other than the owner's, marks it, makes it the owner's selection and,
 * when a target is there (battle_actor_state_byte_equals, or battle_characters_on_opposite_sides with flag 0x2000), triggers
 * the owner's action or (flag 0x400) the selected member's counter; it ends when
 * every probe leaves the screen, falling back to the owner's own cell. State 4
 * waits for battle flag 0x20 to restart. State 0xFA releases the owner
 * (battle_character_finish_history_entry), frees the matrix, kills the task and lowers the pending count.
 * With sync flag 0x2000 it raises and follows the battle's sync flags (battle_state
 * + 0x1CC).
 */

static inline void activate_selected(BattleTargetSweepTaskPayload *payload,
                                     BattleState *controlled,
                                     s32 helper_flag)
{
    if ((payload->flags_58 & 0x400U) != 0) {
        SkiesTask *object;
        BattleState *state;

        object = battle_character_find_by_id_or_first(
            ((BattleObject *)TASK_SLOT0(BATTLE_TARGET_SWEEP_TASK_OWNER(payload)))->state->byte_5A);
        state = ((BattleObject *)TASK_SLOT0(object))->state;
        state->flags_F0 |= 0x00400000U;
        state->flags_EC |= 1U;
        if (battle_character_start_action_motion(object, 0x20, -1) == 0 &&
            battle_character_start_action_motion(object, 0x0B, -1) == 0) {
            state->flags_EC &= ~1U;
        }
    } else {
        controlled->flags_EC |= 0x80U;
        battle_object_prepare_update(BATTLE_TARGET_SWEEP_TASK_OWNER(payload), payload->argument_1A,
                    payload->argument_1C, helper_flag);
        controlled->flags_EC &= ~0x80U;
    }
}

static inline void accept_index(BattleTargetSweepTaskTask *task, BattleTargetSweepTaskPayload *payload,
                                BattleState *controlled, s32 index,
                                s32 helper_flag)
{
    payload->occupied_0C[(s8)index] = 1;
    controlled->byte_5A = index;
    if (battle_actor_state_byte_equals(index, BATTLE_TARGET_SWEEP_TASK_OWNER(payload)) != 0) {
        if ((payload->flags_58 & 0x4000U) == 0) {
            task->state_19 = 0xFA;
        }
        activate_selected(payload, controlled, helper_flag);
        payload->triggered_20 = 1;
    } else if ((payload->flags_58 & 0x2000U) != 0 &&
               battle_characters_on_opposite_sides(index, BATTLE_TARGET_SWEEP_TASK_OWNER(payload)) != 0) {
        activate_selected(payload, controlled, helper_flag);
    }
}

void battle_target_sweep_task(BattleTargetSweepTaskTask *task)
{
    BattleTargetSweepTaskPayload *payload;
    BattleState *controlled;
    s16 iteration;
    s32 count;
    s32 index;
    s32 helper_flag;
    s32 search_count;

    payload = task->payload_24;
    controlled = ((BattleObject *)TASK_SLOT0(BATTLE_TARGET_SWEEP_TASK_OWNER(payload)))->state;
    helper_flag = 0;
    search_count = 1;

    if ((payload->options_34 & 0x400U) != 0) {
        helper_flag = 1;
    }

    switch (task->state_19) {
    case 0:
        controlled->flags_EC |= 0x00080000U;
        controlled->flags_EC |= 0x00040000U;
        battle_characters_clear_control_flag();
        battle_actor_effective_mode(BATTLE_TARGET_SWEEP_TASK_OWNER(payload), &payload->argument_1A,
                    &payload->argument_1C);
        task->state_19 = 1;
        /* fall through */

    case 1:
        if (payload->frame_00 < payload->start_38) {
            break;
        }
        task->state_19 = 2;
        switch (payload->options_34 & 0xF) {
        case 2:
            payload->transform_08 = GUEST(arena_allocate_tracked(0x40));
            battle_motion_matrix_push(HOST(payload->transform_08), HOST(controlled->model),
                        (u16)payload->resource_value_3C, 0);
            break;
        }
        break;

    case 2:
        if ((payload->flags_58 & 0x1000U) != 0) {
            search_count = 3;
        } else if ((payload->flags_58 & 0x800U) != 0) {
            search_count = 5;
        }

        count = search_count;
        for (iteration = 0; iteration < (s16)search_count; iteration++) {
            Vec3f transformed;
            Vec3f probe;

            battle_vector_copy(&payload->position_40, &probe);
            switch (iteration) {
            case 1:
                probe.x += 15.0f;
                break;
            case 2:
                probe.x -= 15.0f;
                break;
            case 3:
                battle_vector_copy(&payload->position_40, &probe);
                probe.x -= 30.0f;
                break;
            case 4:
                battle_vector_copy(&payload->position_40, &probe);
                probe.x += 30.0f;
                break;
            }

            if (payload->transform_08 != 0) {
                battle_point_transform_optional(&probe, &transformed, HOST(payload->transform_08));
            } else {
                battle_object_local_to_world(&probe, &transformed, BATTLE_TARGET_SWEEP_TASK_OWNER(payload));
            }
            index = battle_grid_character_at(&transformed, 0);

            if ((battle_debug_root != 0 &&
                 (((VisibilityState *)TASK_SLOT0(battle_debug_root))->flags_3C & 0x40U) != 0) ||
                (battle_debug_flags & 0x20000000U) != 0) {
                battle_draw_axis_marker(&transformed, 0, 2);
            }

            if ((s8)index < 0) {
                Vec3f retry;

                battle_vector_copy(&probe, &retry);
                retry.x -= payload->velocity_4C.x * 0.5f;
                retry.y -= payload->velocity_4C.y * 0.5f;
                retry.z -= payload->velocity_4C.z * 0.5f;
                if (payload->transform_08 != 0) {
                    battle_point_transform_optional(&retry, &transformed, HOST(payload->transform_08));
                } else {
                    battle_object_local_to_world(&retry, &transformed, BATTLE_TARGET_SWEEP_TASK_OWNER(payload));
                }
                index = battle_grid_character_at(&transformed, 0);
            }

            if (battle_point_xz_within_67_5(&transformed) == 0) {
                count--;
            }

            if ((s8)index >= 0 && (s8)index != (s8)controlled->slot_unsigned &&
                payload->occupied_0C[(s8)index] == 0) {
                skies_trace_area_probe(controlled->slot_unsigned, (s8)index, search_count, transformed.x, transformed.z); /* skies: --trace-area */
                accept_index(task, payload, controlled, index, helper_flag);
                if ((payload->flags_58 & 0x8000U) != 0) {
                    task->state_19 = 0xFA;
                }
            }
        }

        if (payload->frame_00 < payload->end_3A || payload->end_3A == 0) {
            payload->position_40.x += payload->velocity_4C.x;
            payload->position_40.y += payload->velocity_4C.y;
            payload->position_40.z += payload->velocity_4C.z;
        }
        if ((s16)count > 0) {
            break;
        }
        if (payload->triggered_20 == 0) {
            index = controlled->secondary_04_unsigned;
            if (payload->occupied_0C[(s8)index] == 0) {
                skies_trace_area_probe(controlled->slot_unsigned, (s8)index, 0, 0.0f, 0.0f); /* skies: --trace-area */
                accept_index(task, payload, controlled, index, helper_flag);
            }
        }
        task->state_19 = 0xFA;
        break;

    case 4:
        if ((battle_state.command_flags & 0x20U) != 0) {
            task->state_19 = 1;
            payload->frame_00 = payload->start_38;
        }
        break;

    case 0xFA:
        battle_character_finish_history_entry(controlled);
        if (payload->transform_08 != 0) {
            battle_motion_matrix_remove_by_node(HOST(payload->transform_08), HOST(controlled->model),
                        (u16)payload->resource_value_3C);
            arena_free_list0_clone(HOST(payload->transform_08));
        }
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;

    default:
        break;
    }

    payload->frame_00++;
    if ((payload->sync_flags_2A & 0x2000) != 0) {
        if ((s32)task->state_19 != 1) {
            battle_state.command_flags |= 0x10;
        }
        if ((battle_state.command_flags & 0x80) != 0 &&
            (battle_state.command_flags & 0x20) == 0) {
            switch (task->state_19) {
            case 1:
                task->state_19 = 4;
                break;
            }
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8004BFD8: enable an action-gated state on a character --- */

/*
 * battle_character_enable_action_state: enable an action-gated state on a character.
 *
 * Game: resolves the character named by the source's +0x5A byte and enables the state when the
 *   action allows.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the character.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_character_enable_action_state(SkiesTask* source) {
    SkiesTask* object;
    BattleState* state;

    object = ((SkiesTask* (*)(int))battle_character_find_by_id_or_first)(((BattleCharacterEnableActionStateSourceOwner *)TASK_SLOT0(source))->state_4C->index_5A);
    state = ((BattleObject *)TASK_SLOT0(object))->state;
    state->flags_F0 |= 0x00400000;
    state->flags_EC |= 1;

    if (battle_character_start_action_motion(object, 0x20, -1) == 0 &&
        battle_character_start_action_motion(object, 0xB, -1) == 0) {
        state->flags_EC &= ~1U;
    }
}

/* --- 0x8004C070: per-frame handler of the "MOTION PAUSE" command task --- */

/*
 * Departure from the decomp: the command payload (allocated 0x6C retail bytes by battle_command_motion_pause_start)
 * keeps retail layout, so its owner task (+0x04) is a guest address, where the
 * decomp's view put a host pointer that moved the params copy (+0x54) and its flags
 * and frames (+0x64..+0x6A). The owner's battle object state is its host pointer at
 * +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * From the params' start frame (+0x68) pauses the owner's motion (flag 0x20000000
 * of +0xEC) until the end frame (+0x6A), or, with params flag 0x8000, sets flag
 * 0x10000 of +0x50 at the end frame instead; then ends. Advances the command script
 * (the params copy at +0x54) each frame.
 */

void battle_command_motion_pause_task(BattleCommandMotionPauseTaskNode *node) {
    switch (node->state_19) {
    case 0:
        if (node->payload_24->count_00 < node->payload_24->limit_68) {
            break;
        }
        {
            u32 flags = ((BattleCommandMotionPauseTaskChild *)TASK_SLOT0((SkiesTask *)HOST(node->payload_24->owner_04)))->state_4C->flags_EC;
            flags |= 0x20000000;
            ((BattleCommandMotionPauseTaskChild *)TASK_SLOT0((SkiesTask *)HOST(node->payload_24->owner_04)))->state_4C->flags_EC = flags;
        }
        if ((node->payload_24->flags_64 & 0x8000) != 0) {
            node->state_19 = 2;
            return;
        }
        node->state_19 = 1;
        /* fall through */
    case 1:
        if (node->payload_24->count_00 >= node->payload_24->limit_6A) {
            u32 flags = ((BattleCommandMotionPauseTaskChild *)TASK_SLOT0((SkiesTask *)HOST(node->payload_24->owner_04)))->state_4C->flags_EC;
            flags &= ~0x20000000;
            ((BattleCommandMotionPauseTaskChild *)TASK_SLOT0((SkiesTask *)HOST(node->payload_24->owner_04)))->state_4C->flags_EC = flags;
            node->state_19 = 250;
            break;
        }
        break;
    case 2:
        if (node->payload_24->count_00 >= node->payload_24->limit_6A) {
            u32 flags = ((BattleCommandMotionPauseTaskChild *)TASK_SLOT0((SkiesTask *)HOST(node->payload_24->owner_04)))->state_4C->flags_50;
            flags |= 0x00010000;
            ((BattleCommandMotionPauseTaskChild *)TASK_SLOT0((SkiesTask *)HOST(node->payload_24->owner_04)))->state_4C->flags_50 = flags;
            node->state_19 = 250;
            break;
        }
        break;
    case 249:
        {
            u32 flags = ((BattleCommandMotionPauseTaskChild *)TASK_SLOT0((SkiesTask *)HOST(node->payload_24->owner_04)))->state_4C->flags_EC;
            flags &= ~0x20000000;
            ((BattleCommandMotionPauseTaskChild *)TASK_SLOT0((SkiesTask *)HOST(node->payload_24->owner_04)))->state_4C->flags_EC = flags;
        }
        /* fall through */
    case 250:
        node->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    }

    node->payload_24->count_00++;
    battle_command_task_abort_check((u8 *)node->payload_24 + 0x54, &node->state_19);
}

/* --- 0x8004C1E4: per-frame handler of a trail / ribbon effect --- */

#define HIST_A(child) ((Vec3f *)HOST((child)->historyA))

#define HIST_B(child) ((Vec3f *)HOST((child)->historyB))

#define COMPONENTS(dst,src) do { (dst).x=(src).x; (dst).y=(src).y; (dst).z=(src).z; } while(0)

#define offsetof(T,F) __builtin_offsetof(T,F)

#define OFFSET(T,F,N) typedef char check_##T##_##F[(offsetof(T,F)==N)?1:-1]

/*
 * Departure from the decomp: the payload is a host battle object (battle_object.h): its texture word
 * (+0x08) is a guest address in the retail model reference, the 0x70-byte child
 * (battle_command_start_trail_effect) is the host pointer at +0x50 and the retail tail (+0x50 resource
 * id, +0x54 marker) is at host +0x58, the id 32 bits where the decomp declares a
 * pointer. The child keeps retail layout, so its actor task (+0x04), matrix (+0x08)
 * and two history buffers (+0x18, +0x1C) are guest addresses and its resource word
 * (+0x28, the params' id) is a 32-bit id. The actor's 0x29C battle state keeps
 * retail layout, so its model table (+0x154) is a guest address. The local draw
 * record stays the host shape battle_ribbon_submit_segment reads (texture pointer at host +0x60).
 * The compile-time layout checks use __builtin_offsetof and the host offsets of the
 * task slot, the payload's child and the draw record (the decomp's checks assume
 * 4-byte pointers; units.json traps the unit for them).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 references the child's resource and records it in the payload tail. State
 * 1 registers a matrix on the actor model's joint (battle_motion_matrix_push) and allocates the
 * two point histories (at most 10 points). At the start frame state 2 fills both
 * histories with the transformed endpoints and sets the fade step. State 4 fades
 * out after the end frame (then ends), records the endpoints and the optional
 * anchor, shifts or collapses the histories every `period` frames, and draws the
 * ribbon as 19 spline segments (curve_bezier_any_degree) with the payload's texture and the
 * child's or the actor's colour (battle_ribbon_submit_segment). States 0xF9/0xFA release the
 * resource, unregister the matrix, free the histories and the child, kill the task
 * and lower the pending count.
 *
 * Game: the ribbon a swung weapon leaves behind it (Vyse's cutlasses, Aika's boomerang, the enemies' weapons). It is
 *   not the swing's path itself but one curve through at most ten past places of the blade's two edges, cut into 19
 *   pieces, wide and bright at the blade and narrow and clear at the tail.
 * In: the task's payload and child (the blade's two edge points, the model's joint, start, end, period, count, colour).
 * Out: none.
 * Side effects: the histories, the child's alpha, tick and flags; one strip a piece, and one or two that join the
 *   blade to it. Each is numbered for smooth motion (trail_piece_number).
 * Confirmed: read from the code; session 37, ticks 9003 to 9006, at 60 and 120 pictures a second
 *   (the development notes).
 */

extern void skies_frame_rate_part(unsigned int part); /* src/features/graphics/frame_rate.c */

/* battle_trail_ribbon_task: trail/ribbon effect task callback.
 * */
/* Spline descriptor passed to curve_bezier_any_degree, which reads only the count pointer at +4.
 * Retail reserves 12 bytes at sp+0x1C..0x27 (count pointer stored at sp+0x20, anchor
 * starts at sp+0x28); the third word is not referenced by this caller or the helper.
 * Matching-only storage: unused8 reproduces that slot. */
/* Caller passes a zero-extended byte; formal signedness needs reconciliation. */
/* Retail caller emits r4 even though this wrapper does not consume it. */
void battle_trail_ribbon_task(BattleTrailRibbonTaskTask *task) {
 BattleTrailRibbonTaskPayload *payload=task->payload;
 Child *child=payload->child;
 Related *related=((ContextData *)TASK_SLOT0((SkiesTask *)HOST(child->context)))->related;
 DrawRecord draw;
 RenderState state;
 Vec3f endpointA,endpointB,anchorResult,anchor;
 CurveDescriptor descriptor;
 Vec3f *tempA,*tempB,*samplesA,*samplesB;
 int count;
 s16 i,j;
 int next;
 int k;
 float t;
 u8 delta;
 switch(task->state) {
 case 0:
  if(payload->resource) {
   battle_mld_add_reference(child->handle);
   task->payload->handle=child->handle;
   task->payload->value=-1;
  }
  task->state=1;
  /* fall through */
 case 1:
  child->transform=GUEST(arena_allocate_tracked(0x40));
  ((void (*)(void *, void *, u16, int))battle_motion_matrix_push)(HOST(child->transform),HOST(related->model),(u16)child->transformIndex,0);
  if(child->count>10) child->count=10;
  child->historyA=GUEST(arena_allocate_tracked(12*child->count));
  child->historyB=GUEST(arena_allocate_tracked(12*child->count));
  task->depth=-1000.0f;
  task->state=2;
  break;
 case 2:
  if(child->tick<child->start) break;
  battle_point_transform_optional(&child->endpointA,&endpointA,HOST(child->transform));
  battle_point_transform_optional(&child->endpointB,&endpointB,HOST(child->transform));
  for(i=0;i<child->count;i++) {
   COMPONENTS(HIST_A(child)[i],endpointA);
   COMPONENTS(HIST_B(child)[i],endpointB);
  }
  if(child->fadeDiv) child->fadeStep=child->alpha/child->fadeDiv;
  else child->fadeStep=child->alpha;
  task->state=4;
  break;
 case 4:
  if(child->tick>=child->end) {
   child->flags|=0x80000000;
   if(child->alpha>child->fadeStep) child->alpha-=child->fadeStep;
   else { child->alpha=0; task->state=0xfa; }
  }
  if(!(child->flags&0x80000000)) {
   battle_point_transform_optional(&child->endpointA,&endpointA,HOST(child->transform));
   battle_point_transform_optional(&child->endpointB,&endpointB,HOST(child->transform));
   COMPONENTS(HIST_A(child)[0],endpointA);
   COMPONENTS(HIST_B(child)[0],endpointB);
  }
  if(child->anchor.x || child->anchor.y || child->anchor.z) {
   battle_point_transform_optional(&child->anchor,&anchorResult,HOST(child->transform));
   COMPONENTS(anchor,anchorResult);
  }
  /* Requires the retail caller's nonzero-period domain; no invented guard. */
  if(child->tick%child->period==0) {
   for(i=1;i<child->count;i++) {
    if(HIST_A(child)[i].x!=HIST_A(child)[i-1].x ||
       HIST_A(child)[i].y!=HIST_A(child)[i-1].y ||
       HIST_A(child)[i].z!=HIST_A(child)[i-1].z) break;
   }
   if(i!=1 && !(child->flags&0x80000000)) {
    for(j=1;j<(u16)i-1;j++) {
     HIST_A(child)[j]=HIST_A(child)[0];
     HIST_B(child)[j]=HIST_B(child)[0];
    }
   } else if(!(child->flags&0x80000000)) {
    for(j=child->count-1;j>0;j--) {
     HIST_A(child)[j]=HIST_A(child)[j-1];
     HIST_B(child)[j]=HIST_B(child)[j-1];
    }
   }
  }
  memset(&draw,0,0x60);
  draw.value=child->value;
  draw.resource=HOST(payload->resource);
  draw.field38=0;
  for(i=0;i<4;i++) {
   draw.colors[i].alpha=child->alpha;
   if(!(child->renderFlags&0x8000)) {
    draw.colors[i].red=child->r;draw.colors[i].green=child->g;draw.colors[i].blue=child->b;
   } else battle_palette_colour(related->color,0,&draw.colors[i]);
  }
  draw_context_init_default(&state);
  if(child->renderFlags&0x20000000) { state.value1C=8;state.value20=10; }
  if(!draw_context_push(&state)) break;
  ((int (*)(void *, int, u8))arena_allocate_filled)(&tempA,12*child->count,0);
  ((int (*)(void *, int, u8))arena_allocate_filled)(&tempB,12*child->count,0);
  /* Retail keeps separate source/destination offsets (r8/r9) with an s16 counter. */
  for(i=0,k=0;i<child->count;i++,k++) {
   COMPONENTS(tempA[k],HIST_A(child)[i]);
   COMPONENTS(tempB[k],HIST_B(child)[i]);
  }
  count=child->count;
  descriptor.count=&count;
  ((int (*)(void *, int, u8))arena_allocate_filled)(&samplesA,0xf0,0);
  ((int (*)(void *, int, u8))arena_allocate_filled)(&samplesB,0xf0,0);
  for(i=0;i<20;i++) {
   t=0.05f*(float)i;
   if(t<=0.0f) t=0.01f;
   if(t>=1.0f) t=0.09f;
   curve_bezier_any_degree(tempA,&samplesA[i],&descriptor,t);
   curve_bezier_any_degree(tempB,&samplesB[i],&descriptor,t);
   if(!(child->renderFlags&0x00800000))
    vec3_pair_move_toward_each_other(&samplesA[i],&samplesB[i],(float)i/19.0f);
  }
  /* skies: --fps names each of the ribbon's segments (draw_names.h), by a number that goes along the ribbon with it
   * (trail_piece_number, trail_numbers.h). */
  for(j=0;j<19;j++) {
   delta=child->alpha/20;
   for(k=0;k<4;k++) {
    switch(k) {
    case 0: case 1: draw.colors[k].alpha=draw.colors[2].alpha;break;
    case 2:
     if(draw.colors[k].alpha>=delta) draw.colors[k].alpha-=delta;
     else draw.colors[k].alpha=0;
     break;
    case 3: draw.colors[k].alpha=draw.colors[2].alpha;break;
    }
   }
   COMPONENTS(draw.points[0],samplesB[j]);
   COMPONENTS(draw.points[1],samplesA[j]);
   /* Retail computes (j + 1) * 12 per segment rather than a second induction offset. */
   next=j+1;
   COMPONENTS(draw.points[2],samplesA[next]);
   COMPONENTS(draw.points[3],samplesB[next]);
   skies_frame_rate_part(trail_piece_number(child->tick,child->end,child->period,child->count,j));
   battle_ribbon_submit_segment(&draw,child->drawArgument);
   if(j==0) {
    draw.points[0]=HIST_B(child)[0];
    COMPONENTS(draw.points[1],samplesB[j]);
    COMPONENTS(draw.points[2],samplesA[j]);
    draw.points[3]=HIST_A(child)[0];
    skies_frame_rate_part(20);
    battle_ribbon_submit_segment(&draw,child->drawArgument);
    if(child->anchor.x || child->anchor.y || child->anchor.z) {
     draw.points[0]=anchor;
     COMPONENTS(draw.points[1],samplesA[j]);
     COMPONENTS(draw.points[2],samplesB[j]);
     COMPONENTS(draw.points[3],samplesB[j]);
     skies_frame_rate_part(21);
     battle_ribbon_submit_segment(&draw,child->drawArgument);
    }
   }
  }
  skies_frame_rate_part(0);
  arena_free_list0_clone(samplesA); arena_free_list0_clone(samplesB);
  arena_free_list0_clone(tempB); arena_free_list0_clone(tempA);
  draw_context_pop(0);
  break;
 case 0xf9: case 0xfa:
  if(payload->resource) battle_mld_file_id_release(child->handle);
  battle_motion_matrix_remove_by_node(HOST(child->transform),HOST(related->model),(u16)child->transformIndex);
  arena_free_list0_clone(HIST_A(child)); arena_free_list0_clone(HIST_B(child));
  arena_free_list0_clone(child);
  task->flags|=0x40;
  battle_state.pending_command_tasks--;
  return;
 }
 child->tick++;
 battle_command_task_abort_check(child->owner20,&task->state);
}

OFFSET(Child,context,4); OFFSET(Child,transform,8); OFFSET(Child,flags,0x10);
OFFSET(Child,historyA,0x18); OFFSET(Child,handle,0x28);
OFFSET(Child,renderFlags,0x30); OFFSET(Child,count,0x3a);
OFFSET(Child,endpointA,0x40); OFFSET(Child,anchor,0x58);
OFFSET(Child,alpha,0x64); OFFSET(Child,drawArgument,0x6c);
OFFSET(Related,color,0x1f1); OFFSET(BattleTrailRibbonTaskPayload,child,0x50); OFFSET(BattleTrailRibbonTaskPayload,handle,0x58);
OFFSET(BattleTrailRibbonTaskTask,state,0x19); OFFSET(BattleTrailRibbonTaskTask,depth,0x20); OFFSET(BattleTrailRibbonTaskTask,payload,0x28);
OFFSET(DrawRecord,points,4); OFFSET(DrawRecord,colors,0x3c);
OFFSET(DrawRecord,resource,0x60); OFFSET(RenderState,value20,0x20);

/* --- 0x8004CF14: per-frame handler of a model shatter effect --- */

/*
 * Departure from the decomp: the payload is a host battle object (battle_object.h): its model (+0x00)
 * and texture (+0x08) words are guest addresses in the retail model reference, the
 * emitter is the host pointer at +0x50 and the retail tail (+0x50 resource id,
 * +0x54 marker) is at host +0x58, the id 32 bits where the decomp declares a
 * pointer. The 0x44-byte emitter (battle_shatter_spawn_task) keeps retail layout: its fragment
 * list (+0x20 count, +0x24 records) is the {count, guest address} container the
 * fragment units read, the matrix (+0x28) is a guest address and the resource word
 * (+0x2C) a 32-bit id.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 references the emitter's resource and records it in the payload tail.
 * State 1 sets the fade step, breaks the model into fragments placed by the
 * reference's position, rotation and scale (battle_fragments_build_from_model) and the matrix, gives them
 * directions from the start vector (battle_fragments_set_scatter_directions), frees the matrix, and spawns a
 * spark (battle_fragment_spawn_falling_piece) at about a quarter of them. State 3 fades out after the limit
 * frame, moves the fragments under gravity (spinning them in mode 1), and draws
 * them with the texture (battle_fragments_draw). States 249/250 release the resource, free
 * the fragments (battle_fragments_free) and the emitter, kill the task and lower the pending
 * count.
 */

void battle_shatter_task(BattleShatterTaskNode *node)
{
    BattleShatterTaskPayload *payload = node->payload_24;
    BattleShatterTaskEmitter *emitter = payload->emitter_4C;
    s32 angles[3];
    s16 index;
    u32 i;
    BattleShatterTaskParticle *particle;
    f32 rate;

    switch (node->state_19) {
    case 0:
        battle_mld_add_reference(emitter->resource_2C);
        node->state_19 = 1;
        node->payload_24->resource_50 = emitter->resource_2C;
        node->payload_24->marker_54 = -1;
        /* fall through */
    case 1:
        node->state_19 = 3;
        {
            s16 count = emitter->count_14;
            if (count != 0) {
                emitter->step_1C = (1.0f + emitter->value_18) / (f32)count;
            }
        }
        angles[0] = (s32)(182.04445f * (f32)payload->angle_28);
        angles[1] = (s32)(182.04445f * (f32)payload->angle_2C);
        angles[2] = (s32)(182.04445f * (f32)payload->angle_30);
        battle_fragments_build_from_model(&emitter->count_20, HOST(payload->object_00), payload->transform_1C, angles, payload->vector_34, HOST(emitter->field_28));
        battle_fragments_set_scatter_directions(&emitter->count_20, payload->transform_1C, emitter->vector_04, HOST(emitter->field_28));
        if (emitter->field_28 != 0) {
            arena_free_list0_clone(HOST(emitter->field_28));
        }
        for (index = 0; (u32)index < emitter->count_20; index++) {
            if (game_rand() % 4 == 0) {
                ((void (*)(BattleShatterTaskNode *, s16, s32, void *))battle_fragment_spawn_falling_piece)(node, index, emitter->mode_30, emitter->record_34);
            }
        }
        break;
    case 3:
        if (emitter->counter_00 >= emitter->limit_16) {
            if (emitter->count_14 != 0) {
                emitter->value_18 -= emitter->step_1C;
                if (emitter->value_18 <= -1.0f) {
                    emitter->value_18 = -1.0f;
                    node->state_19 = 250;
                }
            } else {
                node->state_19 = 250;
            }
        }
        render_texture_select_list(HOST(payload->context_08));
        i = 0;
        rate = emitter->rate_10;
        particle = (BattleShatterTaskParticle *)HOST(emitter->particles_24);
        if (emitter->mode_30 != 0) {
            for (; i < emitter->count_20; i++, particle++) {
                particle->dy_28 += rate;
                particle->x_18 += particle->dx_24;
                particle->y_1C += particle->dy_28;
                particle->z_20 += particle->dz_2C;
                particle->rx_30 += (f32)(s32)(182.04445f * (10.0f * particle->dx_24));
                particle->ry_34 += (f32)(s32)(182.04445f * (10.0f * particle->dy_28));
                particle->rz_38 += (f32)(s32)(182.04445f * (10.0f * particle->dz_2C));
            }
        } else {
            for (; i < emitter->count_20; i++, particle++) {
                particle->dy_28 += rate;
                particle->x_18 += particle->dx_24;
                particle->y_1C += particle->dy_28;
                particle->z_20 += particle->dz_2C;
            }
        }
        {
            struct {
                u32 words[11];
            } context;

            draw_context_init_default(&context);
            if (draw_context_push(&context) != 0) {
                battle_fragments_draw(emitter->value_18, &emitter->count_20);
                battle_character_pop_draw_context();
            }
        }
        break;
    case 249:
    case 250:
        battle_mld_file_id_release(emitter->resource_2C);
        battle_fragments_free(&emitter->count_20);
        arena_free_list0_clone(emitter);
        node->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    emitter->counter_00++;
    battle_command_task_abort_check(emitter->record_34, &node->state_19);
}

/* --- 0x8004D378: per-frame handler of a four-point textured quad effect --- */

#define BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item) ((BattleFourPointQuadTaskOwner *)HOST((item)->owner_50))

/*
 * Departure from the decomp: the payload is a host battle object (battle_object.h): its
 * texture word (+0x08) is a guest address in the retail model reference, the work
 * record is the host pointer at +0x50 and the retail tail (+0x50 resource id, +0x54
 * marker) is at host +0x58, the id 32 bits where the decomp declares a pointer. The
 * 0x54-byte work record keeps retail layout, so its owner task (+0x08) and params
 * (+0x50) words are guest addresses; the params' resource word (+0x08) is a 32-bit
 * id the decomp declares as a pointer, which would move every later params field on
 * the host.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 references the params' resource and records it in the payload tail. At
 * the start frame state 1 sets the fade-in, loads the texture coordinates
 * (battle_preset_copy_eight), copies the params scale into the payload and places the four
 * corners in world space (mode 1) or relative to the owner (battle_object_local_to_world). State 3
 * fades in and out (no fade-out with params flag 0x10000), grows the scale for a
 * number of frames, scrolls the texture coordinates and draws the quad
 * (battle_draw_faded_quad) with the payload's texture. States 249/250 release the resource,
 * free the work, kill the task and lower the pending count.
 */

void battle_four_point_quad_task(BattleFourPointQuadTaskNode *node)
{
    BattleFourPointQuadTaskPayload *payload = node->payload_24;
    BattleFourPointQuadTaskItem *item = payload->item_4C;
    s16 index;

    switch (node->state_19) {
    case 0:
        battle_mld_add_reference(BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->resource_08);
        node->state_19 = 1;
        node->payload_24->resource_50 = BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->resource_08;
        node->payload_24->marker_54 = -1;
        /* fall through */
    case 1:
        if (item->frame < BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_14) {
            goto advance;
        }
        if (item->frame >= BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_18) {
            if (BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_1A != 0) {
                item->progress = -1.0f +
                                 (1.0f /
                                  (float)BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_1A);
            } else {
                item->progress = -1.0f;
            }
        } else {
            item->progress = -1.0f;
        }

        battle_preset_copy_eight(item->values_10, 0);
        battle_vector_copy((void *)((u8 *)BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item) + 0x20),
                    (void *)((u8 *)payload + 0x34));

        item->value_04 = BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_3A;
        switch ((int)(BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->flags_10 & 0xF)) {
        case 1:
            for (index = 0; index < 4; index++) {
                battle_vector_copy((void *)((u8 *)BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item) +
                                    0x3C + index * 0x0C),
                            (void *)((u8 *)item + 0x20 + index * 0x0C));
            }
            break;
        default:
            for (index = 0; index < 4; index++) {
                battle_object_local_to_world((void *)((u8 *)BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item) +
                                    0x3C + index * 0x0C),
                            (void *)((u8 *)item + 0x20 + index * 0x0C),
                            HOST(item->context_08));
            }
            break;
        }
        node->state_19 = 3;
        /* fall through */
    case 3:
        if (item->frame >= BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_18 &&
            item->progress < 0.0f &&
            item->frame < BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_16) {
            item->progress += 1.0f /
                              (float)BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_1A;
            if (item->progress > 0.0f) {
                item->progress = 0.0f;
            }
        }

        if (item->frame >= BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_16 &&
            BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_14 < BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_16 &&
            (BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->flags_10 & 0x10000) == 0) {
            if (BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_1C != 0) {
                item->progress -= 1.0f /
                                  (float)BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_1C;
                if (item->progress <= -1.0f) {
                    item->progress = -1.0f;
                    node->state_19 = 250;
                }
            } else {
                node->state_19 = 250;
            }
        }

        if (item->value_04 > 0 &&
            item->frame >= BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_38) {
            payload->vector_34.x += BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_2C;
            payload->vector_34.y += BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_30;
            payload->vector_34.z += BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_34;
            item->value_04--;
        }

        if (BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_7C != 0 ||
            BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_7E != 0) {
            item->values_10[0] += BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_7C;
            item->values_10[1] += BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_7E;
            item->values_10[2] += BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_7C;
            item->values_10[3] += BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_7E;
            item->values_10[4] += BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_7C;
            item->values_10[5] += BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_7E;
            item->values_10[6] += BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_7C;
            item->values_10[7] += BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->value_7E;
        }

        {
            struct {
                u32 words[10];
            } context;

            draw_context_init_default(&context);
            if ((BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->flags_10 & 0x20000000) != 0) {
                context.words[7] = 8;
                context.words[8] = 10;
            }
            if (draw_context_push(&context) != 0) {
                battle_draw_faded_quad(BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item),
                            (void *)((u8 *)payload + 0x34),
                            HOST(payload->context_08),
                            (void *)((u8 *)item + 0x10),
                            item->progress,
                            (void *)((u8 *)item + 0x20));
                draw_context_pop(0);
            }
        }
        item->count++;
        break;
    case 249:
    case 250:
        battle_mld_file_id_release(BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item)->resource_08);
        arena_free_list0_clone(item);
        node->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

advance:
    item->frame++;
    battle_command_task_abort_check(BATTLE_FOUR_POINT_QUAD_TASK_OWNER(item), &node->state_19);
}

/* --- 0x8004D828: per-frame handler of the "CHARA COLOR" command task --- */

/*
 * Departure from the decomp: the command payload (allocated 0x10 retail bytes by battle_command_chara_color_start)
 * keeps retail layout, so its owner task (+0x08) and params (+0x0C, the resource
 * entry's payload) are guest addresses, where the decomp's view put host pointers
 * at +0x08 and +0x10, past the allocation. The owner's battle object state is its
 * host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Takes MLD 1, marks the params (flag 0x2000 of +0x06) and, from the params' first
 * window start, tints the owner: publishes the params' colour to the battle
 * globals' colour (+0x188, flag 0x80000 of +0x6C) unless another colour holds it
 * (or params flag 0x4000), writes it with an alpha bounded by the owner's +0x164 to
 * the state's colour (+0x198, +0x194), and ramps the state's +0x19C in and out over
 * the params' two windows before releasing everything.
 */

void battle_command_chara_color_task(BattleCommandCharaColorTaskNode *node)
{
    BattleCommandCharaColorTaskPayload *payload = node->payload_24;
    BattleCommandCharaColorTaskTarget *target = ((BattleCommandCharaColorTaskHolder *)TASK_SLOT0((SkiesTask *)HOST(payload->object_08)))->target_4C;
    BattleCommandCharaColorTaskOwner *owner;
    s32 in_start;
    s32 out_start;
    u32 colour;
    s32 alpha;
    s32 limit;

    switch (node->state_19) {
    case 0:
        battle_mld_add_reference(1);
        node->state_19 = 1;
        ((BattleCommandCharaColorTaskOwner *)HOST(payload->owner_0C))->flags_06 |= 0x2000;
        /* fall through */
    case 1:
        in_start = ((BattleCommandCharaColorTaskOwner *)HOST(payload->owner_0C))->in_start_24;
        out_start = ((BattleCommandCharaColorTaskOwner *)HOST(payload->owner_0C))->out_start_28;
        if (in_start > out_start) {
            if (payload->frame_00 < out_start) {
                break;
            }
            node->state_19 = 2;
        } else {
            if (payload->frame_00 < in_start) {
                break;
            }
            node->state_19 = 2;
        }
        /* fall through */
    case 2:
        payload->flags_04 = ((BattleCommandCharaColorTaskOwner *)HOST(payload->owner_0C))->flags_06;
        owner = ((BattleCommandCharaColorTaskOwner *)HOST(payload->owner_0C));
        colour = ((u32)owner->blue_13 << 24) | ((u32)owner->green_12 << 16) | ((u32)owner->red_11 << 8);
        if ((payload->flags_04 & 0x4000) == 0) {
            if ((battle_state.flags & 0x80000) == 0) {
                battle_state.flags |= 0x80000;
                battle_state.colour_188 = colour;
                payload->mode_02 = 1;
            } else if (battle_state.colour_188 != colour) {
                payload->mode_02 = 3;
            } else {
                payload->mode_02 = 2;
            }
        } else {
            payload->mode_02 = 4;
        }
        owner = ((BattleCommandCharaColorTaskOwner *)HOST(payload->owner_0C));
        alpha = owner->alpha_10;
        limit = ((s32)(255.0f * target->scale_164) & 0xFF) + 0xFF;
        if (alpha > limit) {
            alpha = limit & 0xFF;
        }
        if (payload->mode_02 == 3 || payload->mode_02 == 4) {
            target->colour_198 = ((u32)owner->blue_13 << 24) | ((u32)owner->green_12 << 16) | ((u32)owner->red_11 << 8);
        } else {
            target->colour_198 = ((u32)owner->blue_13 << 24) | ((u32)owner->green_12 << 16) | ((u32)owner->red_11 << 8) | (u8)alpha;
            target->active_194 = 1;
        }
        target->value_19C = ((BattleCommandCharaColorTaskOwner *)HOST(payload->owner_0C))->initial_14;
        node->state_19 = 3;
        /* fall through */
    case 3:
        if (payload->frame_00 >= ((BattleCommandCharaColorTaskOwner *)HOST(payload->owner_0C))->in_start_24 && payload->frame_00 < ((BattleCommandCharaColorTaskOwner *)HOST(payload->owner_0C))->in_end_26) {
            target->value_19C += ((BattleCommandCharaColorTaskOwner *)HOST(payload->owner_0C))->rate_in_1C;
        }
        if (payload->frame_00 >= ((BattleCommandCharaColorTaskOwner *)HOST(payload->owner_0C))->out_start_28 && payload->frame_00 < ((BattleCommandCharaColorTaskOwner *)HOST(payload->owner_0C))->out_end_2A) {
            target->value_19C += ((BattleCommandCharaColorTaskOwner *)HOST(payload->owner_0C))->rate_out_20;
            if (target->value_19C < 0.0f) {
                node->state_19 = 250;
            }
        }
        if (target->value_19C > ((BattleCommandCharaColorTaskOwner *)HOST(payload->owner_0C))->limit_18) {
            target->value_19C = ((BattleCommandCharaColorTaskOwner *)HOST(payload->owner_0C))->limit_18;
        }
        if (target->value_19C < 0.0f) {
            target->value_19C = 0.0f;
        }
        if (payload->frame_00 > ((BattleCommandCharaColorTaskOwner *)HOST(payload->owner_0C))->in_end_26 && payload->frame_00 > ((BattleCommandCharaColorTaskOwner *)HOST(payload->owner_0C))->out_end_2A) {
            node->state_19 = 250;
        }
        break;
    case 249:
    case 250:
        battle_mld_file_id_release(1);
        if (payload->mode_02 == 1) {
            battle_state.flags &= ~0x80000;
        }
        if (target->active_194 != 0) {
            target->active_194 = 0;
        }
        target->value_19C = 0.0f;
        node->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    payload->frame_00++;
    battle_command_task_abort_check(((BattleCommandCharaColorTaskOwner *)HOST(payload->owner_0C)), &node->state_19);
}

/* --- 0x8004DB90: copy an effect's texture into a character's alternate texture list --- */

#define BATTLE_EFFECT_COPY_TEXTURE_TO_CHARACTER_OWNER(record) ((BattleEffectCopyTextureToCharacterOwner *)HOST((record)->owner_04))

#define LIST(slot) ((BattleEffectCopyTextureToCharacterList *)HOST(slot))

/*
 * Departure from the decomp: texture lists keep their retail 8-byte
 * layout {entries, count} with the entries word a guest address; both battle
 * objects keep their model reference in retail layout (battle_object.h), so their
 * texture words (+0x08) are guest addresses, and the 0x29C battle state keeps
 * retail layout, so its alternate list (+0x1F4) is a guest address. The list and
 * its entries are allocated through host locals (arena_allocate_filled writes host pointers;
 * the decomp passes the list itself as the entries slot). The 8-byte work record
 * keeps retail layout, so its target task (+0x00) and params (+0x04) are guest
 * addresses; the params' resource word (+0x08) is a 32-bit id, and the payload's
 * retail tail is at host +0x58.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 references the params' resource and records it in the payload tail. State
 * 1 ends at once when the target character's state already has an alternate texture
 * list (+0x1F4); otherwise it gives it a copy of the character's own list whose
 * every entry is this effect's first texture entry. The task then ends: states
 * 249/250 release the resource, free the work record, kill the task and lower the
 * pending count.
 */

void battle_effect_copy_texture_to_character(BattleEffectCopyTextureToCharacterNode *node)
{
    BattleEffectCopyTextureToCharacterPayload *source;
    BattleEffectCopyTextureToCharacterPayload *payload;
    BattleEffectCopyTextureToCharacterRecord *record;
    BattleEffectCopyTextureToCharacterTarget *target;
    s16 i;
    BattleEffectCopyTextureToCharacterList *list;
    void *entries;

    payload = node->payload_24;
    record = payload->record_4C;
    source = ((BattleEffectCopyTextureToCharacterPayload *)TASK_SLOT0((SkiesTask *)HOST(record->object_00)));
    target = (BattleEffectCopyTextureToCharacterTarget *)source->record_4C;

    switch (node->state_19) {
    case 0:
        battle_mld_add_reference(BATTLE_EFFECT_COPY_TEXTURE_TO_CHARACTER_OWNER(record)->resource_08);
        node->state_19 = 1;
        node->payload_24->resource_50 = BATTLE_EFFECT_COPY_TEXTURE_TO_CHARACTER_OWNER(record)->resource_08;
        node->payload_24->marker_54 = -1;
        /* fall through */
    case 1:
        if (target->list_1F4 != 0) {
            node->state_19 = 250;
        } else {
            arena_allocate_filled(&list, sizeof(BattleEffectCopyTextureToCharacterList), 0);
            target->list_1F4 = GUEST(list);
            *list = *LIST(source->list_08);
            arena_allocate_filled(&entries, LIST(source->list_08)->count_04 * sizeof(Vec3f), 0);
            list->entries_00 = GUEST(entries);
            memcpy(entries, HOST(LIST(source->list_08)->entries_00), LIST(source->list_08)->count_04 * sizeof(Vec3f));
            for (i = 0; (u32)i < LIST(source->list_08)->count_04; i++) {
                ((Vec3f *)entries)[i] = *(Vec3f *)HOST(LIST(payload->list_08)->entries_00);
            }
            node->state_19 = 2;
        }
        break;
    case 2:
        node->state_19 = 250;
        break;
    case 249:
    case 250:
        battle_mld_file_id_release(BATTLE_EFFECT_COPY_TEXTURE_TO_CHARACTER_OWNER(record)->resource_08);
        arena_free_list0_clone(record);
        node->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        return;
    default:
        break;
    }

    battle_command_task_abort_check(BATTLE_EFFECT_COPY_TEXTURE_TO_CHARACTER_OWNER(record), &node->state_19);
}

/* --- 0x8004DD54: broadcast an effect to the characters related to a node --- */

/*
 * battle_effect_broadcast_to_related: broadcast an effect to the characters related to a node.
 *
 * Game: for each occupied slot of battle_character_tasks asks battle_characters_on_opposite_sides and
 *   applies the effect when the relation differs from exclude.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: as the effect.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_effect_broadcast_to_related(void *first, void *second, SkiesTask *node, int exclude_wide, void *third)
{ s8 exclude = (s8)exclude_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleEffectBroadcastToRelatedRecord *record;
    BattleEffectBroadcastToRelatedRecord *other;
    s16 i;
    s32 matched;
    s32 related;

    record = ((BattleEffectBroadcastToRelatedPayload *)TASK_SLOT0(node))->record_4C;
    for (i = 0; i < 12; i++) {
        if (battle_character_tasks[i] != 0) {
            other = ((BattleEffectBroadcastToRelatedPayload *)TASK_SLOT0(battle_character_tasks[i]))->record_4C;
            related = battle_characters_on_opposite_sides(other->kind_00, node);
            if (exclude != 0 && related != 0) {
                matched = 0;
            } else if (exclude == 0 && related == 0) {
                matched = 0;
            } else {
                matched = 1;
            }
            if (matched != 0) {
                record->kind_5A = other->kind_00;
                record->flags_EC |= 0x80;
                ((void (*)(SkiesTask *, void *, void *, void *))battle_object_prepare_update)(node, first, second, third);
                record->flags_EC &= ~0x80;
            }
        }
    }
}
