/*
 * command_entries: quad draw records and the command table's small handlers..
 */

#include "guest.h"
#include "battle_resource.h"
#include "battle_files.h"
#include "battle_object.h"
#include "task.h"
#include "battle_globals.h"
#include "battle_camera.h"
#include "pad_record.h"
#include "scene_hooks.h" /* port: the 2.0 scene path (off by default) */

typedef signed short s16;
typedef unsigned int u32;
typedef unsigned char u8;
typedef signed char s8;
typedef signed int s32;
typedef float f32;
typedef unsigned short u16;

typedef struct BattleDrawQuadRecordColor { u8 red; u8 green; u8 blue; u8 alpha; } BattleDrawQuadRecordColor;

typedef struct BattleDrawQuadRecordInput {
    u8 pad_00[4];
    Vec3f positions[4];
    s16 index_34;
    u8 pad_36[6];
    BattleDrawQuadRecordColor colors[4];
    s16 texcoords[8];
    void *resource;
} BattleDrawQuadRecordInput;

typedef struct BattleDrawQuadRecordRecord {
    float x; float y; float z; float u; float v; u32 color;
} BattleDrawQuadRecordRecord;

typedef struct {
    u8 pad0[0x34];
    s16 field_34;
    u8 pad36[0x26];
    void *field_5c;
} BattleRibbonSubmitSegmentObj;

typedef struct {
    u32 field_0;
    u32 field_4;
} BattleDrawRecordInitConstantsObj;

typedef struct BattleDrawScreenQuadAtDepthQuad {
    f32 xy[4][2];
    u8 pad_20[8];
    u8 color[4][4];
    f32 uv[4][2];
} BattleDrawScreenQuadAtDepthQuad;

typedef struct BattleDrawScreenQuadAtDepthColorVertex {
    f32 x;
    f32 y;
    f32 z;
    u32 color;
} BattleDrawScreenQuadAtDepthColorVertex;

typedef struct BattleDrawScreenQuadAtDepthTexVertex {
    f32 x;
    f32 y;
    f32 z;
    f32 u;
    f32 v;
    u32 color;
} BattleDrawScreenQuadAtDepthTexVertex;

typedef struct {
    f32 x0;
    f32 y0;
    f32 x1;
    f32 y1;
    f32 x2;
    f32 y2;
    f32 x3;
    f32 y3;
    u32 field20;
    u32 field24;
    u32 color0;
    u32 color1;
    u32 color2;
    u32 color3;
    f32 u0;
    f32 v0;
    f32 u1;
    f32 v1;
    f32 u2;
    f32 v2;
    f32 u3;
    f32 v3;
} BattleDrawTexturedPacketAtDepthSource;

typedef struct BattleDrawQuadQuad {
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
} BattleDrawQuadQuad;

typedef struct BattlePresetCopyEightPreset {
    s16 values[8];
} BattlePresetCopyEightPreset;

typedef struct { s32 x,y,z; } Angles;

typedef struct {
    u32 header;
    Vec3f position, direction;
    u32 field1C,field20,field24;
    float width,height;
    s32 roll;
    s16 count;
    u16 field36,field38,field3A;
    BattleDrawQuadRecordColor colors[4];
    void *owner;
} Packet;

typedef struct { float u,v; } UV;

typedef struct { UV vertex[4]; } TextureCoords;

typedef struct BattleDrawRecordQuadCarrier {
    f32 *vertices;
    u32 *colors;
    u16 *uv;
    int count;
} BattleDrawRecordQuadCarrier;

typedef struct BattleEffectStateUpdateColoursAux {
    u16 values[8];
} BattleEffectStateUpdateColoursAux;

typedef struct BattleEffectStateUpdateColoursCarrier {
    f32 *state;
    u32 *colors;
    BattleEffectStateUpdateColoursAux *aux;
    int count;
} BattleEffectStateUpdateColoursCarrier;

typedef struct BattleEffectStateUpdateColoursSource {
    u8 pad0[4];
    f32 vector0[3];
    f32 vector1[3];
    u8 pad1c[0x20];
    u8 color0[4];
    u8 color1[4];
    u8 color2[4];
    u8 color3[4];
} BattleEffectStateUpdateColoursSource;

typedef struct BattleModelReferenceDrawObject {
    GuestPtr resource_00;
    u8 pad_04[0x18];
    f32 position_1c[3];
    s32 rotation_28[3];
    f32 scale_34[3];
    u8 pad_40[4];
    u8 mode_44;
} BattleModelReferenceDrawObject;

typedef struct BattleModelReferenceDrawBlendedRecord {
    u32 words[3];
} BattleModelReferenceDrawBlendedRecord;

typedef struct BattleModelReferenceDrawBlendedTable {
    GuestPtr entries;
    u32 count;
} BattleModelReferenceDrawBlendedTable;

typedef struct BattleModelReferenceDrawBlendedObject {
    GuestPtr resource_00;
    u8 pad_04[4];
    GuestPtr table_08;
    u8 pad_0c[0x10];
    f32 position_1c[3];
    u32 rotation_28[3];
    f32 scale_34[3];
    u8 pad_40[4];
    u8 mode_44;
} BattleModelReferenceDrawBlendedObject;

typedef struct BattleDrawFullscreenFadeObject {
    u8 pad_00[0x10];
    f32 alpha_10;
    f32 x_14;
    f32 y_18;
    u8 pad_1C[4];
    f32 depth_20;
    s16 mode_24;
    s16 width_26;
    s16 height_28;
} BattleDrawFullscreenFadeObject;

typedef struct BattleDrawFullscreenFadeContext {
    u32 words[10];
} BattleDrawFullscreenFadeContext;

typedef struct Model {
    GuestPtr model;
    u8 pad04[0x24];
    int rx;
    int ry;
    int rz;
    u8 pad34[0x10];
    u8 config[1];
} Model;

typedef struct Input {
    GuestPtr model;
    GuestPtr first;
    GuestPtr second;
    float blend;
    float alpha;
    float x;
    float y;
    float z;
} Input;

typedef struct Quad {
    float xy[4][2];
    u32 field20;
    u32 field24;
    u32 color[4]; /* packed ARGB words; battle_draw_textured_packet_at_depth reads each as one u32 */
    float uv[4][2];
    /* Matching-only: retail reserves eight unused bytes after this 0x58-byte
       quad, before the conversion slots. No gameplay fields are inferred. */
    u8 reserved_stack_tail[8];
} Quad;

typedef struct BattleModelReferenceDrawAttachedEntry {
    u32 field_00;
    u32 field_04;
    u32 field_08;
} BattleModelReferenceDrawAttachedEntry;

typedef struct BattleModelReferenceDrawAttachedPacket {
    GuestPtr resource_00;
    u32 field_04;
    GuestPtr table_08;
    u8 pad_0c[0x10];
    Vec3f position_1c;
    s32 rotation_28[3];
    Vec3f scale_34;
    u8 pad_40[4];
    u8 mode_44;
} BattleModelReferenceDrawAttachedPacket;

typedef struct BattleTextureListSelectClampedEntryTable {
    GuestPtr entries_00;
    u32 count_04;
} BattleTextureListSelectClampedEntryTable;

typedef struct BattleEffectQuadBuildSource {
    Vec3f *positions_00;
    u32 *colors_04;
    s16 *texcoords_08;
} BattleEffectQuadBuildSource;

typedef BattleResourceEntry BattleResourceAppendTableEntry;

typedef struct Entry {
    s16 id;
    s16 kind;
    u32 reserved;
    s32 size;
    union {
        GuestPtr pointer;
        u32 offset;
    } payload;
} Entry;

typedef struct BattleResourceLoadTableFileHeader {
    u8 bytes_00[0x10];
} BattleResourceLoadTableFileHeader;

typedef struct BattleCommandAllocatePayloadRecord {
    s16 field_00;
    s16 field_02;
    char pad_04[4];
    s32 size_08;
    GuestPtr payload_0C;
} BattleCommandAllocatePayloadRecord;

typedef struct Records16CountThroughSentinelEntry {
    s16 value;
    unsigned char payload[0xE];
} Records16CountThroughSentinelEntry;

typedef void (*BattleCommandTableFindHandlerCallback)(void);

typedef struct BattleCommandTableFindHandlerEntry {
    s16 field_00; /* command index */
    s16 field_02; /* command group (3 or 5 in the known tables) */
    char pad_04[0x24];
    BattleCommandTableFindHandlerCallback callback_28;
} BattleCommandTableFindHandlerEntry;

typedef int (*BattleMatchDispatchGroup3HandlerCallback)(void *first, void *second);

typedef struct BattleMatchDispatchGroup3HandlerEntry {
    s16 field_00;
    s16 field_02;
    char pad_04[0x24];
    BattleMatchDispatchGroup3HandlerCallback callback_28;
} BattleMatchDispatchGroup3HandlerEntry;

typedef struct Resource {
    char pad_00[0x0C];
    GuestPtr value_0C;
} Resource;

typedef struct ResourceValue {
    s16 value_00;
} ResourceValue;

typedef struct ContextInner {
    char pad_00[0x4C];
    void *value_4C;
} ContextInner;

typedef struct Payload {
    GuestPtr context_00;
    s16 value_04;
    char pad_06[2];
} Payload;

typedef struct Node {
    char pad_00[0x24];
    Payload *payload_24;
} Node;

typedef struct BattleCommandFpFadeFpStartPayload {
    GuestPtr context_00;
    GuestPtr resource_04;
    char pad_08[8];
} BattleCommandFpFadeFpStartPayload;

typedef struct BattleCommandFpFadeFpStartNode {
    char pad_00[0x24];
    BattleCommandFpFadeFpStartPayload *payload_24;
} BattleCommandFpFadeFpStartNode;

typedef struct BattleCommandMotPlayFpStartResourceValue {
    s16 value_00;
    char pad_02[0x0E];
    s16 value_10;
    s16 value_12;
    s16 value_14;
} BattleCommandMotPlayFpStartResourceValue;

typedef struct BattleCommandMotPlayFpStartPayload {
    GuestPtr context_00;
    s16 value_04;
    s16 value_06;
    s16 value_08;
    s16 value_0A;
    char pad_0C[8];
} BattleCommandMotPlayFpStartPayload;

typedef struct BattleCommandMotPlayFpStartNode {
    char pad_00[0x24];
    BattleCommandMotPlayFpStartPayload *payload_24;
} BattleCommandMotPlayFpStartNode;

typedef struct BattleCommandFpDamageFpStartResourceValue {
    s16 value_00;
    char pad_02[0x0E];
    s16 value_10;
    s16 value_12;
} BattleCommandFpDamageFpStartResourceValue;

typedef struct BattleCommandFpDamageFpStartPayload {
    GuestPtr context_00;
    char pad_04[8];
    s16 value_0C;
    s16 value_0E;
    s16 value_10;
    char pad_12[2];
} BattleCommandFpDamageFpStartPayload;

typedef struct BattleCommandFpDamageFpStartNode {
    char pad_00[0x24];
    BattleCommandFpDamageFpStartPayload *payload_24;
} BattleCommandFpDamageFpStartNode;

typedef struct BattleCommandFpFloatFpStartResourceValue {
    char pad_00[0x10];
    s16 value_10;
} BattleCommandFpFloatFpStartResourceValue;

typedef struct BattleCommandFpFloatFpStartPayload {
    GuestPtr context_00;
    char pad_04[4];
    s16 value_08;
    char pad_0A[2];
} BattleCommandFpFloatFpStartPayload;

typedef struct BattleCommandFpFloatFpStartNode {
    char pad_00[0x24];
    BattleCommandFpFloatFpStartPayload *payload_24;
} BattleCommandFpFloatFpStartNode;

typedef struct BattleCommandFpDropFpStartPayload {
    GuestPtr context_00;
    char pad_04[8];
    s16 value_0C;
    s16 value_0E;
    s16 value_10;
    s16 value_12;
    char pad_14[4];
} BattleCommandFpDropFpStartPayload;

typedef struct BattleCommandFpDropFpStartNode {
    char pad_00[0x24];
    BattleCommandFpDropFpStartPayload *payload_24;
} BattleCommandFpDropFpStartNode;

typedef struct BattleCommandFpAttackFpStartResourceValue {
    s16 value_00;
    char pad_02[0x0E];
    float value_10;
    s16 value_14;
    s16 value_16;
    s16 value_18;
    char pad_1A[2];
    float value_1C;
    s16 value_20;
} BattleCommandFpAttackFpStartResourceValue;

typedef struct BattleCommandFpAttackFpStartPayload {
    GuestPtr context_00;
    char pad_04[0x70];
    float value_74;
    float value_78;
    char pad_7C[4];
    s16 value_80;
    s16 value_82;
    s16 value_84;
    char pad_86[0x18];
    s16 value_9E;
    char pad_A0[4];
} BattleCommandFpAttackFpStartPayload;

typedef struct BattleCommandFpAttackFpStartNode {
    char pad_00[0x24];
    BattleCommandFpAttackFpStartPayload *payload_24;
} BattleCommandFpAttackFpStartNode;

typedef struct BattleCommandPubAngFpStartResourceValue {
    s16 value_00;
    char pad_02[0x22];
    float value_24;
    float value_28;
    float value_2C;
} BattleCommandPubAngFpStartResourceValue;

typedef struct BattleCommandPubAngFpStartPayload {
    GuestPtr context_00;
    char pad_04[0x20];
    float value_24;
    float value_28;
    float value_2C;
    char pad_30[0x50];
    s16 value_80;
    char pad_82[0x16];
} BattleCommandPubAngFpStartPayload;

typedef struct BattleCommandPubAngFpStartNode {
    char pad_00[0x24];
    BattleCommandPubAngFpStartPayload *payload_24;
} BattleCommandPubAngFpStartNode;

typedef struct BattleCommandInitPosFpStartResourceValue {
    s16 value_00;
    char pad_02[0x0E];
    float value_10;
    float value_14;
    float value_18;
} BattleCommandInitPosFpStartResourceValue;

typedef struct BattleCommandInitPosFpStartPayload {
    GuestPtr context_00;
    char pad_04[0x10];
    float value_14;
    float value_18;
    float value_1C;
    char pad_20[0x60];
    s16 value_80;
    char pad_82[0x16];
} BattleCommandInitPosFpStartPayload;

typedef struct BattleCommandInitPosFpStartNode {
    char pad_00[0x24];
    BattleCommandInitPosFpStartPayload *payload_24;
} BattleCommandInitPosFpStartNode;

typedef struct BattleCommandSetAng2FpStartResourceValue {
    s16 value_00;
    char pad_02[0x2E];
    float value_30;
    float value_34;
    float value_38;
} BattleCommandSetAng2FpStartResourceValue;

typedef struct BattleCommandSetAng2FpStartPayload {
    GuestPtr context_00;
    char pad_04[0x38];
    float value_3C;
    float value_40;
    float value_44;
    char pad_48[0x38];
    s16 value_80;
    char pad_82[0x16];
} BattleCommandSetAng2FpStartPayload;

typedef struct BattleCommandSetAng2FpStartNode {
    char pad_00[0x24];
    BattleCommandSetAng2FpStartPayload *payload_24;
} BattleCommandSetAng2FpStartNode;

typedef struct BattleCommandBoundFpStartResourceValue {
    s16 value_00;
    char pad_02[0x0E];
    float value_10;
    float value_14;
} BattleCommandBoundFpStartResourceValue;

typedef struct BattleCommandBoundFpStartPayload {
    GuestPtr context_00;
    char pad_04[0x60];
    float value_64;
    float value_68;
    char pad_6C[0x14];
    s16 value_80;
    char pad_82[0x16];
} BattleCommandBoundFpStartPayload;

typedef struct BattleCommandBoundFpStartNode {
    char pad_00[0x24];
    BattleCommandBoundFpStartPayload *payload_24;
} BattleCommandBoundFpStartNode;

typedef struct BattleCommandSetPosFpStartResourceValue {
    s16 value_00;
    char pad_02[0x0E];
    float value_10;
    float value_14;
    float value_18;
    float value_1C;
    char pad_20[4];
    float value_24;
    float value_28;
    float value_2C;
    float value_30;
    float value_34;
    float value_38;
} BattleCommandSetPosFpStartResourceValue;

typedef struct BattleCommandSetPosFpStartPayload {
    GuestPtr context_00;
    char pad_04[4];
    float value_08;
    float value_0C;
    float value_10;
    char pad_14[0x0C];
    float value_20;
    float value_24;
    float value_28;
    float value_2C;
    char pad_30[0x0C];
    float value_3C;
    float value_40;
    float value_44;
    char pad_48[0x38];
    s16 value_80;
    char pad_82[0x16];
} BattleCommandSetPosFpStartPayload;

typedef struct BattleCommandSetPosFpStartNode {
    char pad_00[0x24];
    BattleCommandSetPosFpStartPayload *payload_24;
} BattleCommandSetPosFpStartNode;

typedef struct BattleCommandSampleStartNode {
    char pad_00[0x24];
    BattleCameraBody *payload_24;
} BattleCommandSampleStartNode;

typedef s32 (*BattleCommandDispatchGroup5Callback)(void*, void*);

typedef struct BattleCommandDispatchGroup5Entry {
    s16 field_00;
    s16 field_02;
    char pad_04[0x24];
    BattleCommandDispatchGroup5Callback callback_28;
} BattleCommandDispatchGroup5Entry;

typedef struct BattleFieldTransitionStartInner {
    u8 kind_00;
    u8 pad_01[5];
    s16 mode_06;
    s16 phase_08;
    u8 pad_0A[0x132];
    u8 first_13C[0xC];
    u8 second_148[0xC];
} BattleFieldTransitionStartInner;

typedef struct BattleFieldTransitionStartState {
    u8 pad_00[0x4C];
    BattleFieldTransitionStartInner *inner_4C;
} BattleFieldTransitionStartState;

typedef struct BattleFieldTransitionStartPayload {
    u8 pad_00[8];
    SkiesTask *owner_08;
} BattleFieldTransitionStartPayload;

typedef struct BattleFieldTransitionStartTask {
    u8 pad_00[0x24];
    BattleFieldTransitionStartPayload *payload_24;
} BattleFieldTransitionStartTask;

typedef struct BattleFieldTransitionStartHeader {
    u32 words_00[0x19];
} BattleFieldTransitionStartHeader;

typedef struct BattleFieldTransitionStartSave {
    BattleFieldTransitionStartHeader header_00;
    u8 first_64[12][0xC];
    u8 second_F4[12][0xC];
} BattleFieldTransitionStartSave;

typedef struct BattleFieldTransitionTaskStats {
    u8 pad_00[4];
    u32 count_04;
} BattleFieldTransitionTaskStats;

typedef struct BattleFieldTransitionTaskActor {
    s8 index_00;
    u8 pad_01[0x5B];
    GuestPtr stats_5C;
    u8 pad_60[8];
    f32 limit_68;
} BattleFieldTransitionTaskActor;

typedef struct BattleFieldTransitionTaskState {
    u8 pad_00[0x4C];
    BattleFieldTransitionTaskActor *actor_4C;
} BattleFieldTransitionTaskState;

typedef struct BattleFieldTransitionTaskPayload {
    s16 counter_00;
    s16 timer_02;
    u8 pad_04[4];
    SkiesTask *owner_08;
} BattleFieldTransitionTaskPayload;

typedef struct BattleFieldTransitionTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0xA];
    BattleFieldTransitionTaskPayload *payload_24;
} BattleFieldTransitionTaskTask;

_Static_assert(__builtin_offsetof(BattleModelReferenceDrawObject, mode_44) == 0x44, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleModelReferenceDrawBlendedObject, mode_44) == 0x44, "the model reference keeps retail offsets");
_Static_assert(sizeof(BattleModelReferenceDrawBlendedTable) == 8, "the texture list keeps its retail layout");
_Static_assert(__builtin_offsetof(Model, rx) == 0x28, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(Model, config) == 0x44, "the model reference keeps retail offsets");
_Static_assert(sizeof(Input) == 0x20, "the input block keeps retail layout");
_Static_assert(__builtin_offsetof(BattleModelReferenceDrawAttachedPacket, mode_44) == 0x44, "the model reference keeps retail offsets");
_Static_assert(sizeof(BattleModelReferenceDrawBlendedTable) == 8, "the texture list header is 8 retail bytes");
_Static_assert(__builtin_offsetof(BattleModelReferenceDrawBlendedObject, position_1c) == 0x1C, "the model reference keeps retail offsets");
_Static_assert(sizeof(BattleModelReferenceDrawBlendedTable) == 8, "the texture list is 8 retail bytes");
_Static_assert(sizeof(BattleTextureListSelectClampedEntryTable) == 8, "a texture list is {entries, count}");
_Static_assert(sizeof(Entry) == 0x10, "a resource entry is 0x10 bytes");
_Static_assert(sizeof(Payload) == 0x8, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandFpFadeFpStartPayload) == 0x10, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandMotPlayFpStartPayload) == 0x14, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandFpDamageFpStartPayload) == 0x14, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandFpFloatFpStartPayload) == 0xC, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandFpDropFpStartPayload) == 0x18, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandFpAttackFpStartPayload) == 0xA4, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandPubAngFpStartPayload) == 0x98, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandInitPosFpStartPayload) == 0x98, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandSetAng2FpStartPayload) == 0x98, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandBoundFpStartPayload) == 0x98, "the payload keeps its retail layout and size");
_Static_assert(sizeof(BattleCommandSetPosFpStartPayload) == 0x98, "the payload keeps its retail layout and size");
_Static_assert(__builtin_offsetof(BattleFieldTransitionStartPayload, owner_08) == 8, "battle_field_transition_task's host view of the payload");
_Static_assert(__builtin_offsetof(BattleFieldTransitionStartState, inner_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleFieldTransitionStartTask, payload_24) == 0x28, "slot 0 of the host task header (task.h)");
_Static_assert(sizeof(BattleFieldTransitionStartSave) == 0x184, "the workspace snapshot keeps its retail size");
_Static_assert(__builtin_offsetof(BattleFieldTransitionTaskActor, stats_5C) == 0x5C, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleFieldTransitionTaskActor, limit_68) == 0x68, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleFieldTransitionTaskState, actor_4C) == 0x50, "the state is the battle object's host pointer at +0x50");

extern u32 battle_axis_marker_colors[4];
extern int battle_quad_strip_order[4];
extern BattlePresetCopyEightPreset battle_rectangle_presets[];
extern TextureCoords battle_rectangle_uvs[];
extern BattleMatchDispatchGroup3HandlerEntry effect_commands_group3[];
extern BattleCommandDispatchGroup5Entry effect_commands_group5[];
extern void *battle_character_tasks[];
extern BattleCameraGlobals battle_camera_globals;
extern BattleGlobals battle_state;
extern float camera_projection[];
extern void *battle_secondary_render_flags;
extern int render_submit_flags;
extern BattleFieldTransitionStartSave *battle_workspace_snapshot;
extern s32 current_battle_phase;
extern s32 screen_fading;
extern f32 fade_level;
extern char default_texture_list;
extern void *task_layer4;

extern s32 battle_slot_status_bits(u8 kind, u32 mask);
extern s32 battle_character_is_acting(s32 index, SkiesTask *owner);
extern void battle_context_apply_vector_pair(void *rotation, const Vec3f *position, void *matrix);
extern s32 battle_frame_counter_phase(void);
extern void battle_gauge_step_animator(void);
extern void battle_gauge_request_snap(void);
extern void battle_two_pass_advance_counter(void);
extern s32 battle_two_pass_fill_sizes(BattleDrawFullscreenFadeContext *, s32 *);
extern s32 battle_two_pass_enabled(void);
extern void battle_slots_reset_from_snapshot(void);
extern Node *battle_task_node_create(void (*callback)(void));
extern BattleCommandFpFadeFpStartNode *battle_task_node_create_counted(void (*callback)(void));
extern void battle_resource_id_format_name(int value, void* destination);
extern int battle_command_params_apply_to_actor(void *resource, void *value);
extern void battle_effect_render_context_init(BattleDrawFullscreenFadeContext *context, float alpha, u32 flags, void *config);
extern u8 battle_parse_save_command_name(char *name, s32 *key);
extern void battle_command_system_camera_task(void);
extern void battle_vector_copy_words(const u32 *source, u32 *destination);
extern void battle_point_transform_optional(Vec3f *,Vec3f *,void *);
extern void battle_vec3_copy(f32 *src, f32 *dst);
extern void arena_allocate_filled(void *out, int size, int value);
extern void battle_command_fp_fade_task(void);
extern void battle_command_task_shared_countdown(void);
extern void battle_cut_publish_mode_task(void);
extern void battle_command_nomdamage_task(void);
extern void battle_command_fp_damage_task(void);
extern void battle_command_fp_wait_task(void);
extern void battle_command_fp_float_task(void);
extern void battle_cut_sweep_camera_task(void);
extern void battle_cut_carry_actor_task(void);
extern void battle_command_pub_ang_task(void);
extern void battle_command_init_pos_task(void);
extern void battle_command_set_ang2_task(void);
extern void battle_command_set_ang1_task(void);
extern void battle_command_bound_task(void);
extern void battle_command_set_pos_task(void);
extern BattleFieldTransitionStartHeader *battle_descriptor_registry_entry(s16 index);
extern void battle_resource_directory_prefix(void* prefix_out, void* name);
extern s32 battle_resources_ready(void);
extern void *battle_record_table_find_named_payload(char *name);
extern void battle_vector_copy(Vec3f *,Vec3f *);
extern void direction_angles_from_a_to_b(Angles *,Vec3f *,Vec3f *);
extern void ninja_records_copy_first_word(void* src, void* dst, s32 count, int selector_wide);
extern void battle_model_reference_fill(void* path, void* name, void* out, int id_wide, int mode_wide);
extern void draw_context_pop(s32);
extern s32 draw_context_push(BattleDrawFullscreenFadeContext *);
extern void draw_context_init_default(BattleDrawFullscreenFadeContext *);
extern void fade_start_from_black(f32 value);
extern void fade_start_to_black(f32 value);
extern void fade_request_step_flag(void);
extern void fade_restart(void);
extern s32 file_load_into_buffer_waiting(void *owner, void *buffer, s32 size);
extern void stepped_loader_release_forward(void *owner);
extern void *file_open_forward(const char *path);
extern void effect_draw_depth_textured_strip(void *resource, int texture, BattleDrawScreenQuadAtDepthTexVertex *vertices, s32 count, s32 mode, s32 flags);
extern void effect_draw_depth_coloured_strip(BattleDrawScreenQuadAtDepthColorVertex *vertices, s32 count, s32 mode, s32 flags);
extern void effect_draw_coloured_strip(BattleDrawScreenQuadAtDepthColorVertex *points, s32 count, s32 flag, s32 flags);
extern void effect_draw_textured_strip(void *resource, int index, BattleDrawQuadRecordRecord *records, int count, int flag, int flags);
extern void render_command_run_08000000(void *object_tree, void *motion_link, float value, void *link_shape_motion, void *global);
extern void render_command_run_04000000(void *object_tree, void *motion_link, float value, void *pair, void *global);
extern void render_command_run_02000000(void *object_tree, void *motion_link, float value, void *link_shape_motion, void *global);
extern void render_command_run_01000000(void *object_tree, void *motion_link, float value, void *link_shape_motion, void *global);
extern void render_command_run_00800000(void *first, void *second, void *flags, float scale);
extern void render_command_run_00400000(void *object_tree, void *motion_link, float scale, void *flags);
extern void render_command_run_00200000(void *object_tree, void *motion_link, float scale, void *flags);
extern void render_command_run_00100000(void *object_tree, void *motion_link, float scale, void *flags);
extern void render_command_run_00080000(void *handle, void *value0, void *value1, f32 amount, void *global);
extern void render_command_run_00040000(void *handle, void *value0, void *value1, f32 amount, void *global);
extern void render_command_run_00020000(void *handle, void *value0, void *value1, f32 amount, void *global);
extern void render_command_run_00010000(void *handle, void *value0, void *value1, f32 amount, void *global);
extern void render_command_run_00008000(void *, void *, f32, void *);
extern void render_command_run_00004000(void *model, void *first, float blend, void *state);
extern void render_command_run_00002000(void *, void *, f32, void *);
extern void render_command_run_00001000(void *, void *, f32, void *);
extern void render_command_run_00000080(void *resource, void *global);
extern void render_command_run_00000040(void *resource, void *global);
extern void render_command_run_00000020(void *resource, void *global);
extern void render_command_run_00000010(void *resource, void *global);
extern void boot_set_depth_state_and_quad(void);
extern f32 screen_depth_map_range(f32 value);
extern void viewport_unproject_point(f32 *out, f32 x, f32 y, f32 z);
extern void arena_free_list0_clone(void *allocation);
extern void *arena_allocate_counted_flagged_list0(u32 size, int kind);
extern BattleResourceAppendTableEntry *arena_allocate_tracked(s32 size);
extern BattleFieldTransitionStartTask *task_set_task(void *pool, void (*callback)(void));
extern void light_bank1_to_view_space(void);
extern void primitive_draw_lines_3d(Vec3f *vertices, int count);
extern void primitive_end_lines_2d(void);
extern void primitive_setup_lines(u32 color, int enabled, f32 intensity);
extern void primitive_textured_strip_3d(void *vertices, s32 count, s32 blend);
extern void light_bank2_to_view_space(void);
extern void primitive_coloured_strip_2d(void *vertices, s32 count, s32 blend);
extern void primitive_textured_strip_2d(BattleDrawScreenQuadAtDepthTexVertex *vertices, int count, int mode);
extern void render_matrix_multiply(void *destination, void *source);
extern void render_matrix_rotate_zyx(void *,s32,s32,s32);
extern void render_matrix_rotate_yxz(void *,s32,s32,s32);
extern void render_matrix_scale(s32 matrix, f32 x, f32 y, f32 z);
extern float skies_widescreen_factor(void); /* src/features/graphics/widescreen.c */
extern void render_matrix_translate(void *,float,float,float);
extern void render_matrix_set_identity(s32 matrix);
extern void render_matrix_pop(void);
extern int render_matrix_push(void);
extern void motion_set_unwrapped_blend(int value);
extern s32 render_texture_bind_by_key(u32 id);
extern int render_texture_bind_current_list(int index);
extern void render_texture_select_list(void *resource);
extern void *memcpy(void *destination, const void *source, u32 length);
extern void *memset(void *, int, u32);

void battle_draw_quad_record(BattleDrawQuadRecordInput *input);
void battle_ribbon_submit_segment(BattleRibbonSubmitSegmentObj *obj);
void battle_draw_record_init_constants(BattleDrawRecordInitConstantsObj *obj);
void battle_draw_screen_quad_at_depth(BattleDrawScreenQuadAtDepthQuad *quad, int mode_wide, f32 depth);
void battle_draw_textured_packet_at_depth(BattleDrawTexturedPacketAtDepthSource *source, f32 depth);
void battle_draw_quad(BattleDrawQuadQuad *quad);
void battle_draw_flat_rectangle(int left_wide, int top_wide, int right_wide, int bottom_wide, u32 color, f32 scale, f32 depth);
void battle_preset_copy_eight(BattlePresetCopyEightPreset *destination, int preset_index_wide);
void battle_draw_camera_facing_quad(Packet *packet,int index_wide,void *transform,s32 mode);
void battle_draw_record_quad(u8 *source);
void battle_effect_state_update_colours(BattleEffectStateUpdateColoursCarrier *carrier, BattleEffectStateUpdateColoursSource *source, f32 delta_x, f32 delta_z, int mode_wide);
void battle_draw_axis_marker(Vec3f *center, int source_index, int radius);
void battle_model_reference_draw(BattleModelReferenceDrawObject *object);
void battle_model_reference_draw_blended(BattleModelReferenceDrawBlendedObject *object, int index_wide, void *matrix, void *value0, void *value1, f32 amount);
void battle_draw_fullscreen_fade(BattleDrawFullscreenFadeObject *object);
void battle_command_screen_effect(Input *object);
void battle_model_reference_draw_attached(BattleModelReferenceDrawAttachedPacket *packet, int index_wide, void *matrix, void *value0, void *value1, s32 apply_matrix, f32 amount);
void battle_model_reference_draw_with_motion(BattleModelReferenceDrawBlendedObject *object, int index_wide, void *matrix, void *value0, f32 amount);
void battle_texture_list_copy_entry(BattleModelReferenceDrawBlendedTable *dst, int dst_index_wide, BattleModelReferenceDrawBlendedTable *src, int src_index_wide);
void battle_model_dispatch_op1(void *object_tree, int mode);
void battle_model_dispatch_op2(void *object_tree, void *motion_link, int mode, float scale);
void battle_model_dispatch_op2_scalar(void *owner, void *motion, float value, int mode);
void battle_model_dispatch_animation(void *object_tree, void *motion, float value, int mode);
void battle_model_dispatch_op2_scalar_alt(void *object_tree, void *motion_link, float value, int mode);
void battle_model_dispatch_op3_scalar(void *owner, void *motion, void *shape_motion, float value, int mode);
void battle_model_dispatch_op3_scalar_alt(void *owner, void *motion_link, void *link_shape_motion, float value, int mode);
void battle_texture_list_select_clamped(BattleTextureListSelectClampedEntryTable *table, int index_wide);
void battle_effect_quad_build(void *resource, int index_wide, BattleEffectQuadBuildSource *source, s32 textured, s32 flags);
void battle_draw_source_quad(void *resource, int index_wide, BattleEffectQuadBuildSource *source, s32 textured);
int battle_render_get_submit_flags(void);
void battle_render_set_submit_flags(int value);
int battle_render_get_secondary_mode(void);
void battle_render_set_secondary_mode(int value);
void battle_resource_release_payloads(BattleResourceEntry *entries);
BattleResourceAppendTableEntry *battle_resource_append_table(BattleResourceAppendTableEntry *first, BattleResourceAppendTableEntry *second);
BattleResourceAppendTableEntry* battle_resource_unpack_file(BattleResourceAppendTableEntry* input);
void battle_resource_load_character_table(char *name, Entry **output);
void battle_resource_load_table_file(const char *path, BattleResourceAppendTableEntry **out, u32 flags);
s32 battle_command_allocate_payload(BattleCommandAllocatePayloadRecord *self);
int battle_entry_status_or_create(void *entry);
s16 records16_count_through_sentinel(Records16CountThroughSentinelEntry* entries);
int battle_model_reference_load_by_id(int resource_id, void* reference_out);
void battle_actor_apply_record_selection(void* owner, int selection);
int battle_table_first_null_slot(void);
void battle_command_callback_empty(void);
void battle_command_sys_camera2_hook(void);
void battle_command_ext_chara_hook(void);
void battle_command_screen_eff_hook(void);
void battle_command_pul_pack_hook(void);
void battle_command_high_shd_hook(void);
void battle_command_putmodel_minus_hook(void);
void battle_command_duplimotion_hook(void);
void battle_command_stage_light2_hook(void);
void battle_command_magic_haichi2_hook(void);
void battle_command_motion_load_hook(void);
void battle_command_crew_waza_hook(void);
void battle_command_parts_switch_hook(void);
void battle_command_gattai_haichi_hook(void);
void battle_command_upsmoke_dx_hook(void);
void battle_command_call_chara_hook(void);
void battle_command_chara_uv_hook(void);
void battle_command_sparc_model_hook(void);
void battle_command_motion_bind_plus_hook(void);
void battle_command_envtexfade_hook(void);
void battle_command_texcopymodel_hook(void);
void battle_command_screen_buller_hook(void);
void battle_command_mldlink_set_hook(void);
void battle_command_motion_pause2_hook(void);
void battle_command_motion_bind_hook(void);
void battle_command_camera_effect_hook(void);
void battle_command_tokushutaiki_hook(void);
void battle_command_dragonmove_hook(void);
void battle_command_stream_set_hook(void);
void battle_command_magic_haichi_hook(void);
void battle_command_texscreenex_hook(void);
void battle_command_offset_move_hook(void);
void battle_command_range_fade_hook(void);
void battle_command_se_request_hook(void);
void battle_command_debug_frame_hook(void);
void battle_command_zoom_screen_hook(void);
void battle_command_particle_spr_hook(void);
void battle_command_effect_wait_hook(void);
void battle_command_cone_colision_hook(void);
void battle_command_screenshot_hook(void);
void battle_command_upsmoke_sp_hook(void);
void battle_command_icon_controll_hook(void);
void battle_command_model_bind_hook(void);
void battle_command_chara_press_hook(void);
void battle_command_pause_range_hook(void);
void battle_command_thunder_hook(void);
void battle_command_smoke_hook(void);
void battle_command_putitem_hook(void);
void battle_command_motion_pause_hook(void);
void battle_command_chara_color_hook(void);
void battle_command_polybord_hook(void);
void battle_command_stage_fade_hook(void);
void battle_command_fade_model_hook(void);
void battle_command_target_spr_hook(void);
void battle_command_target_model_hook(void);
void battle_command_putmodel_ex_hook(void);
void battle_command_move_model_hook(void);
void battle_command_chara_break_hook(void);
void battle_command_rangehit_hook(void);
void battle_command_flairewing_hook(void);
void battle_command_draqma_hand_hook(void);
void battle_command_hit_weapon_hook(void);
void battle_command_putcopymodel_hook(void);
void battle_command_polywall_hook(void);
void battle_command_texscreen_hook(void);
void battle_command_point_light_hook(void);
void battle_command_stage_light_hook(void);
void battle_command_motion_camera_hook(void);
void battle_command_charashadow_hook(void);
void battle_command_putmodel_hook(void);
void battle_command_facechange_hook(void);
void battle_command_call_effect_hook(void);
void battle_command_allhit_hook(void);
void battle_command_colision_box_hook(void);
void battle_command_ranbu_haichi_hook(void);
void battle_command_chara_fade_hook(void);
void battle_command_stage_color_hook(void);
void battle_command_weapon_cont_hook(void);
void battle_command_sparc_hook(void);
void battle_command_upcircleex_hook(void);
void battle_command_upcircle_hook(void);
void battle_command_upsmoke_ex_hook(void);
void battle_command_system_camera_hook(void);
void battle_command_upsmoke_hook(void);
void battle_command_texchange_hook(void);
void battle_command_damage_set_hook(void);
void battle_command_set_command_hook(void);
void battle_command_set_pause_hook(void);
void battle_command_set_pause_ex_hook(void);
BattleCommandTableFindHandlerCallback battle_command_table_find_handler(u32 key, BattleCommandTableFindHandlerEntry* entries, int terminator_wide);
int battle_match_dispatch_group3_handler(u32 key, void *first, void *second);
int battle_command_nomdamage_fp_start(Resource *resource, SkiesTask *context);
int battle_command_fp_fade_fp_start(Resource *resource, SkiesTask *context);
int battle_command_init_dir_fp_start(Resource *resource, SkiesTask *context);
int battle_command_mot_play_fp_start(Resource *resource, SkiesTask *context);
int battle_command_fp_damage_fp_start(Resource *resource, SkiesTask *context);
int battle_command_fp_wait_fp_start(Resource *resource, SkiesTask *context);
int battle_command_fp_float_fp_start(Resource *resource, SkiesTask *context);
int battle_command_fp_drop_fp_start(Resource *resource, SkiesTask *context);
int battle_command_fp_attack_fp_start(Resource *resource, SkiesTask *context);
int battle_command_pub_ang_fp_start(Resource *resource, SkiesTask *context);
int battle_command_init_pos_fp_start(Resource *resource, SkiesTask *context);
int battle_command_set_ang2_fp_start(Resource *resource, SkiesTask *context);
int battle_command_set_ang1_fp_start(Resource *resource, SkiesTask *context);
int battle_command_bound_fp_start(Resource *resource, SkiesTask *context);
int battle_command_set_pos_fp_start(Resource *resource, SkiesTask *context);
int battle_command_sample_start(Resource *resource, SkiesTask *context);
void battle_command_nomdamage_fp_hook(void);
void battle_command_die_pattern_hook(void);
void battle_command_parts_break_hook(void);
void battle_command_fp_fade_fp_hook(void);
void battle_command_moving_far_atc_hook(void);
void battle_command_init_dir_fp_hook(void);
void battle_command_mot_play_fp_hook(void);
void battle_command_fp_damage_fp_hook(void);
void battle_command_fp_wait_fp_hook(void);
void battle_command_fp_float_fp_hook(void);
void battle_command_fp_drop_fp_hook(void);
void battle_command_fp_attack_fp_hook(void);
void battle_command_pub_ang_fp_hook(void);
void battle_command_init_pos_fp_hook(void);
void battle_command_set_ang2_fp_hook(void);
void battle_command_set_ang1_fp_hook(void);
void battle_command_bound_fp_hook(void);
void battle_command_set_pos_fp_hook(void);
void battle_command_sample_hook(void);
s32 battle_command_dispatch_group5(u32 key, void* entry, void* context);
s32 battle_command_allocate_payload_second(BattleCommandAllocatePayloadRecord* self);
void battle_field_transition_start(SkiesTask *object);
void battle_field_transition_task(BattleFieldTransitionTaskTask *task);

/* --- 0x80033050: submit a textured, coloured quad from a draw record --- */

/* Converts a quad draw record into four position/uv/colour vertices in strip
   order (battle_quad_strip_order = {0, 3, 1, 2}) and submits them with effect_draw_textured_strip. */
/*
 * battle_draw_quad_record: submit a textured, coloured quad from a draw record.
 *
 * Game: converts the record into four vertices in the strip order {0, 3, 1, 2} and submits them.
 * In: the record.
 * Out: none.
 * Side effects: draws.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void battle_draw_quad_record(BattleDrawQuadRecordInput *input) {
    BattleDrawQuadRecordRecord records[4];
    int indices[4];
    int i;
    BattleDrawQuadRecordRecord *record = records;
    int *table;

    table = battle_quad_strip_order;
    indices[0] = table[0];
    indices[1] = table[1];
    indices[2] = table[2];
    indices[3] = table[3];

    for (i = 0; i < 4; i++, record++) {
        int index = indices[i];
        int texcoord_index = index * 2;
        record->x = input->positions[index].x;
        record->y = input->positions[index].y;
        record->z = input->positions[index].z;
        /* lbl_80348578 = 1/255: s16 texcoords to float uv. */
        record->u = 0.003921569f * (float)input->texcoords[texcoord_index];
        record->v = 0.003921569f * (float)input->texcoords[texcoord_index + 1];
        record->color = ((u32)input->colors[index].red << 24) |
                           ((u32)input->colors[index].green << 16) |
                           ((u32)input->colors[index].blue << 8) |
                           input->colors[index].alpha;
    }
    effect_draw_textured_strip(input->resource, input->index_34, records, 4, 1,
                render_submit_flags);
}

/* --- 0x8003316C: submit a ribbon segment's draw record --- */

/*
 * Departure from the decomp: the record's four colours (+0x3C) are bytes in retail order
 * (alpha, red, green, blue), which battle_draw_source_quad reads as u32 words, so they are passed
 * as the packed ARGB words; read as bytes on a little-endian host, the alpha landed in
 * blue and the fading ribbon drew yellow.
 * Port rule: preserve retail ABI and data assumptions (endianness); "Packed
 * color conversion and equality contracts".
 */

/*
 * battle_ribbon_submit_segment: submits one ribbon segment's draw record (battle_trail_ribbon_task's).
 *
 * Game: one segment of a fading ribbon effect.
 * In: the draw record: four points at +0x04, four colours at +0x3C (bytes alpha, red, green,
 *   blue), the resource at +0x5C and a value at +0x34.
 * Out: nothing.
 * Side effects: draws through battle_draw_source_quad with the points and the packed ARGB words of the
 *   colours (only the first two slots of the range are written, as retail).
 * Confirmed: read from code; one of the five producers the caller sweep from every quad
 *   emitter found in the third round of the colour hunt (the ribbon drew yellow);
 *   the development notes.
 */
void battle_ribbon_submit_segment(BattleRibbonSubmitSegmentObj *obj) {
    void *range[4];
    unsigned int colors[4];
    const u8 *bytes = (u8 *)obj + 0x3C;
    int i;

    for (i = 0; i < 4; i++) {
        colors[i] = (unsigned int)bytes[i * 4] << 24 | (unsigned int)bytes[i * 4 + 1] << 16 |
                    (unsigned int)bytes[i * 4 + 2] << 8 | bytes[i * 4 + 3];
    }

    /* Only the first two slots are written. */
    range[0] = (u8 *)obj + 4;
    range[1] = colors; /* skies: the packed words of the bytes at +0x3C */
    battle_draw_source_quad(obj->field_5c, obj->field_34, range, 0);
}

/* --- 0x800331B0: initialise a two-word record with fixed constants --- */

/*
 * battle_draw_record_init_constants: initialise a two-word record with fixed constants.
 *
 * Game: stores 0x00F00F00 and 0x94062000.
 * In: the record.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_draw_record_init_constants(BattleDrawRecordInitConstantsObj *obj) {
    obj->field_0 = 0x00F00F00;
    obj->field_4 = 0x94062000;
}

/* --- 0x800331CC: draws a screen quad at depth --- */

/* Draws a screen quad at depth: each corner is unprojected by viewport_unproject_point at
   z = -1 / depth (clamped to at most -1.1) and packed with its RGBA colour.
   Mode 2 draws untextured coloured vertices; any other mode draws textured
   vertices after binding texture id 99998. Blending is requested for mode 1
   or when any corner's first colour byte is below 0xFF. */
void battle_draw_screen_quad_at_depth(BattleDrawScreenQuadAtDepthQuad *quad, int mode_wide, f32 depth)
{ s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 blend = 0;
    f32 z;
    s32 i;
    BattleDrawScreenQuadAtDepthColorVertex *vertex;
    BattleDrawScreenQuadAtDepthTexVertex *tex;
    f32 point[3];
    BattleDrawScreenQuadAtDepthColorVertex plain[4];
    BattleDrawScreenQuadAtDepthTexVertex textured[4];

    z = -1.0f / depth;
    if (z > -1.1f) {
        z = -1.1f;
    }
    if (mode == 1) {
        blend = 1;
    }
    if (mode == 2) {
        vertex = plain;
        for (i = 0; i < 4; i++) {
            viewport_unproject_point(point, quad->xy[i][0], quad->xy[i][1], z);
            vertex->x = point[0];
            vertex->y = point[1];
            vertex->z = point[2];
            vertex->color = ((u32)quad->color[i][0] << 24) | (quad->color[i][1] << 16) |
                             (quad->color[i][2] << 8) | quad->color[i][3];
            if (quad->color[i][0] < 0xFF) {
                blend = 1;
            }
            vertex++;
        }
        primitive_coloured_strip_2d(plain, 4, blend);
    } else {
        /* skies: --widescreen: the quad shows a copy of the whole frame and is drawn in the 3D view, so it is
         * widened with the view (docs/widescreen.md, "A light's glare covers the wide frame"). 1 with the option off. */
        const f32 k = skies_widescreen_factor();

        tex = textured;
        for (i = 0; i < 4; i++) {
            viewport_unproject_point(point, k == 1.0f ? quad->xy[i][0] : 320.0f + (quad->xy[i][0] - 320.0f) * k,
                                     quad->xy[i][1], z);
            tex->x = point[0];
            tex->y = point[1];
            tex->z = point[2];
            tex->u = quad->uv[i][0];
            tex->v = quad->uv[i][1];
            tex->color = ((u32)quad->color[i][0] << 24) | (quad->color[i][1] << 16) |
                                (quad->color[i][2] << 8) | quad->color[i][3];
            if (quad->color[i][0] < 0xFF) {
                blend = 1;
            }
            tex++;
        }
        render_texture_bind_by_key(99998);
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        render_matrix_set_identity(0);
        primitive_textured_strip_3d(textured, 4, blend);
        render_matrix_pop();
    }
}

/* --- 0x800333A0: submit a four-vertex textured packet at the shared depth --- */

/*
 * battle_draw_textured_packet_at_depth: submit a four-vertex textured packet at the shared depth.
 *
 * Game: selects render entry 0x1869E, takes the depth from screen_depth_map_range and submits four vertices
 *   from the source.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_draw_textured_packet_at_depth(BattleDrawTexturedPacketAtDepthSource *source, f32 depth) {
    BattleDrawScreenQuadAtDepthTexVertex vertices[4];

    render_texture_select_list(&default_texture_list);
    ((void (*)(void *))render_texture_bind_by_key)((void *)0x1869E);
    depth = screen_depth_map_range(depth);

    vertices[0].x = source->x0;
    vertices[0].y = source->y0;
    vertices[0].z = depth;
    vertices[0].u = source->u0;
    vertices[0].v = source->v0;
    vertices[0].color = source->color0;

    vertices[1].x = source->x1;
    vertices[1].y = source->y1;
    vertices[1].z = depth;
    vertices[1].u = source->u1;
    vertices[1].v = source->v1;
    vertices[1].color = source->color1;

    vertices[2].x = source->x2;
    vertices[2].y = source->y2;
    vertices[2].z = depth;
    vertices[2].u = source->u2;
    vertices[2].v = source->v2;
    vertices[2].color = source->color2;

    vertices[3].x = source->x3;
    vertices[3].y = source->y3;
    vertices[3].z = depth;
    vertices[3].u = source->u3;
    vertices[3].v = source->v3;
    vertices[3].color = source->color3;

    primitive_textured_strip_2d(vertices, 4, 1);
}

/* --- 0x800334B8: draw a textured or flat quad --- */

#define PACK_COLOR(c) (((u32)(c)[0] << 24) | ((u32)(c)[1] << 16) | ((u32)(c)[2] << 8) | (c)[3])

/* Same-TU copy of the retail accessor battle_render_get_submit_flags. */
static inline s32 get_draw_flags(void)
{
    return render_submit_flags;
}

/*
 * battle_draw_quad: draw a textured or flat quad.
 *
 * Game: from a record of corners, four colours, eight UVs and a resource; depth 100.0 with flag
 *   0x20000 of battle_state +0x6C, else 99.98.
 * In: the record.
 * Out: none.
 * Side effects: draws.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void battle_draw_quad(BattleDrawQuadQuad *quad)
{
    f32 depth;

    if (battle_state.flags & 0x20000) {
        depth = 100.0f;
    } else {
        depth = 99.98f;
    }
    if (quad->resource != 0) {
        BattleDrawScreenQuadAtDepthTexVertex vertices[4];

        vertices[0].x = (f32)quad->x0;
        vertices[0].y = (f32)quad->y0;
        vertices[0].u = (1.0f / 255.0f) * (f32)quad->u0;
        vertices[0].v = (1.0f / 255.0f) * (f32)quad->v0;
        vertices[1].x = vertices[0].x;
        vertices[1].y = (f32)quad->y1;
        vertices[1].u = (1.0f / 255.0f) * (f32)quad->u3;
        vertices[1].v = (1.0f / 255.0f) * (f32)quad->v3;
        vertices[2].x = (f32)quad->x1;
        vertices[2].y = vertices[0].y;
        vertices[2].u = (1.0f / 255.0f) * (f32)quad->u1;
        vertices[2].v = (1.0f / 255.0f) * (f32)quad->v1;
        vertices[3].x = vertices[2].x;
        vertices[3].y = vertices[1].y;
        vertices[3].u = (1.0f / 255.0f) * (f32)quad->u2;
        vertices[3].v = (1.0f / 255.0f) * (f32)quad->v2;
        vertices[0].z = depth;
        vertices[0].color = PACK_COLOR(quad->color0);
        vertices[1].z = depth;
        vertices[1].color = PACK_COLOR(quad->color1);
        vertices[2].z = depth;
        vertices[2].color = PACK_COLOR(quad->color2);
        vertices[3].z = depth;
        vertices[3].color = PACK_COLOR(quad->color3);
        effect_draw_depth_textured_strip(quad->resource, quad->texture, vertices, 4, 1, get_draw_flags());
    } else {
        BattleDrawScreenQuadAtDepthColorVertex vertices[4];

        vertices[0].x = (f32)quad->x0;
        vertices[0].y = (f32)quad->y0;
        vertices[1].x = vertices[0].x;
        vertices[1].y = (f32)quad->y1;
        vertices[2].x = (f32)quad->x1;
        vertices[2].y = vertices[0].y;
        vertices[3].x = vertices[2].x;
        vertices[3].y = vertices[1].y;
        vertices[0].z = depth;
        vertices[0].color = PACK_COLOR(quad->color0);
        vertices[1].z = depth;
        vertices[1].color = PACK_COLOR(quad->color1);
        vertices[2].z = depth;
        vertices[2].color = PACK_COLOR(quad->color2);
        vertices[3].z = depth;
        vertices[3].color = PACK_COLOR(quad->color3);
        effect_draw_depth_coloured_strip(vertices, 4, 1, get_draw_flags());
    }
}

/* --- 0x80033888: draws a flat-coloured rectangle scaled from integer screen bounds --- */

/* Draws a flat-coloured rectangle scaled from integer screen bounds. */
void battle_draw_flat_rectangle(int left_wide, int top_wide, int right_wide, int bottom_wide, u32 color, f32 scale, f32 depth)
{ s16 left = (s16)left_wide; s16 top = (s16)top_wide; s16 right = (s16)right_wide; s16 bottom = (s16)bottom_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleDrawScreenQuadAtDepthColorVertex vertices[4];
    f32 z;
    f32 x0;
    f32 y0;
    f32 y1;

    z = screen_depth_map_range(depth);
    x0 = vertices[0].x = (f32)left * scale;
    y0 = vertices[0].y = (f32)top * scale;
    vertices[1].x = x0;
    y1 = vertices[1].y = (f32)bottom * scale;
    vertices[2].x = (f32)right * scale;
    vertices[2].y = y0;
    /* Retail reads the first vertex's y here, not the right edge. */
    vertices[3].x = vertices[0].y;
    vertices[3].y = y1;
    vertices[0].z = z;
    vertices[0].color = color;
    vertices[1].z = z;
    vertices[1].color = color;
    vertices[2].z = z;
    vertices[2].color = color;
    vertices[3].z = z;
    vertices[3].color = color;
    effect_draw_depth_coloured_strip(vertices, 4, 1, (*(u32 *)&render_submit_flags) & ~0x4000);
}

/* --- 0x800339B0: copy one of four eight-value presets --- */

/*
 * battle_preset_copy_eight: copy one of four eight-value presets.
 *
 * Game: copies battle_rectangle_presets[index], index 4 or more falling back to 0.
 * In: destination, index.
 * Out: none.
 * Side effects: writes the destination.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_preset_copy_eight(BattlePresetCopyEightPreset *destination, int preset_index_wide) { s16 preset_index = (s16)preset_index_wide; /* skies: narrowed on entry, as on PowerPC */
    BattlePresetCopyEightPreset *source;
    int i;

    if (preset_index >= 4) {
        preset_index = 0;
    }

    source = &battle_rectangle_presets[preset_index];
    for (i = 0; i < 8; i++) {
        destination->values[i] = source->values[i];
    }
}

/* --- 0x80033A18: draws a camera-oriented effect quad --- */

/* Draws a camera-oriented effect quad: transforms the packet position, picks
   depth by mode, UVs by index, rolls by packet->roll or by index (4..7 = 45,
   135, 225, 315 degrees) and submits it with effect_draw_textured_strip. */
void battle_draw_camera_facing_quad(Packet *packet,int index_wide,void *transform,s32 mode) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    float depth;
    Vec3f position;
    Angles angles;
    BattleDrawQuadRecordRecord records[4];
    float width,height;
    s16 uv_index;
    TextureCoords *uv;
    if(packet->owner==0) return;
    /* Depth offsets: 1 = -5, 2 = -10, 3 = -15, default 0. */
    switch((s8)mode) {
    case 1: depth=-5.0f; break;
    case 2: depth=-10.0f; break;
    case 3: depth=-15.0f; break;
    default: depth=0.0f; break;
    }
    if(transform!=0) battle_point_transform_optional(&packet->position,&position,transform);
    else battle_vector_copy(&packet->position,&position);
    direction_angles_from_a_to_b(&angles,&position,&packet->direction);
    width=packet->width/2.0f;
    height=packet->height/2.0f;
    uv_index=index;
    if(index>=4) uv_index=0;
    /* Four UV sets of four corners; index >= 4 uses set 0. */
    uv=&battle_rectangle_uvs[uv_index];
    records[0].u=uv->vertex[0].u;
    records[0].v=uv->vertex[0].v;
    records[1].u=uv->vertex[1].u;
    records[1].v=uv->vertex[1].v;
    records[2].u=uv->vertex[2].u;
    records[2].v=uv->vertex[2].v;
    records[3].u=uv->vertex[3].u;
    records[3].v=uv->vertex[3].v;
    records[0].x=-width;
    records[0].y=height;
    records[1].x=-width;
    records[1].y=-height;
    records[2].x=width;
    records[2].y=height;
    records[3].x=width;
    records[3].y=-height;
    records[0].z=depth;
    records[0].color=((u32)packet->colors[0].red<<24) |
        ((u32)packet->colors[0].green<<16) |
        ((u32)packet->colors[0].blue<<8) | packet->colors[0].alpha;
    records[1].z=depth;
    records[1].color=((u32)packet->colors[1].red<<24) |
        ((u32)packet->colors[1].green<<16) |
        ((u32)packet->colors[1].blue<<8) | packet->colors[1].alpha;
    records[2].z=depth;
    records[2].color=((u32)packet->colors[2].red<<24) |
        ((u32)packet->colors[2].green<<16) |
        ((u32)packet->colors[2].blue<<8) | packet->colors[2].alpha;
    records[3].z=depth;
    records[3].color=((u32)packet->colors[3].red<<24) |
        ((u32)packet->colors[3].green<<16) |
        ((u32)packet->colors[3].blue<<8) | packet->colors[3].alpha;
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_translate(0,position.x,position.y,position.z);
    if(packet->roll!=0) {
        render_matrix_rotate_yxz(0,angles.x,angles.y,packet->roll);
    } else if(index>3) {
        /* lbl_803485A0 = 65536/360: degrees to binary angle units. */
        angles.z=(s32)(182.04445f*((index-4)*90+45));
        render_matrix_rotate_yxz(0,angles.x,angles.y,angles.z);
    } else {
        render_matrix_rotate_zyx(0,angles.x,angles.y,angles.z);
    }
    effect_draw_textured_strip(packet->owner,packet->count,records,4,1,render_submit_flags);
    render_matrix_pop();
}

/* --- 0x80033CF8: draw one textured or flat quad from a draw record --- */

/*
 * Departure from the decomp: the record is battle_draw_wavy_line's 0x50-byte draw record, whose texture (+0x4C) is
 * a 32-bit guest address (u32 in battle_draw_wavy_line, fed from battle_beam_effect_task's model snapshot);
 * the decomp's `*(void **)` read 8 bytes past the end of the record on the host. It is
 * read as a u32, tested against 0 and passed to battle_draw_source_quad with HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Allocates a four-point carrier (positions, colours, texture coordinates), halves the
 * record's width and height, sets up the draw state and, by the record's kind, builds
 * the quad with battle_effect_state_update_colours and draws it with battle_draw_source_quad (kind 2 draws its mode-2
 * quad and then falls through to the mode-0 quad; kind 1 draws mode 1), textured when
 * the record has a texture. Restores the draw state and frees the carrier.
 */

void battle_draw_record_quad(u8 *source)
{
    int textured = 0;
    BattleDrawRecordQuadCarrier *carrier;
    f32 half_x;
    f32 half_z;
    u32 texture = *(u32 *)(source + 0x4C);

    if (texture != 0) {
        textured = 1;
    }
    carrier = arena_allocate_counted_flagged_list0(sizeof(BattleDrawRecordQuadCarrier), 1);
    carrier->vertices = arena_allocate_counted_flagged_list0(48, 1);
    carrier->colors = arena_allocate_counted_flagged_list0(16, 1);
    carrier->uv = arena_allocate_counted_flagged_list0(16, 1);
    carrier->count = 4;
    half_x = *(f32 *)(source + 0x28) / 2.0f;
    half_z = *(f32 *)(source + 0x2C) / 2.0f;

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    switch (*source) {
    case 2:
        ((void (*)(BattleDrawRecordQuadCarrier *, u8 *, f32, f32, u8))battle_effect_state_update_colours)(carrier, source, half_x, half_z, 2);
        battle_draw_source_quad(HOST(texture), *(s16 *)(source + 0x34), carrier, textured);
    case 0:
        ((void (*)(BattleDrawRecordQuadCarrier *, u8 *, f32, f32, u8))battle_effect_state_update_colours)(carrier, source, half_x, half_z, 0);
        battle_draw_source_quad(HOST(texture), *(s16 *)(source + 0x34), carrier, textured);
        break;
    case 1:
        ((void (*)(BattleDrawRecordQuadCarrier *, u8 *, f32, f32, u8))battle_effect_state_update_colours)(carrier, source, half_x, half_z, 1);
        battle_draw_source_quad(HOST(texture), *(s16 *)(source + 0x34), carrier, textured);
        break;
    }
    render_matrix_pop();

    arena_free_list0_clone(carrier->vertices);
    arena_free_list0_clone(carrier->colors);
    arena_free_list0_clone(carrier->uv);
    arena_free_list0_clone(carrier);
}

/* --- 0x80033EA0: update an effect state and its four colours --- */

/*
 * battle_effect_state_update_colours: update an effect state and its four colours.
 *
 * Game: copies the three vector groups from the source configuration, advances the scalar state
 *   and updates the four packed colours by mode.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_effect_state_update_colours(BattleEffectStateUpdateColoursCarrier *carrier, BattleEffectStateUpdateColoursSource *source,
                 f32 delta_x, f32 delta_z, int mode_wide) { u8 mode = (u8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    battle_vec3_copy(source->vector0, carrier->state);
    switch (mode) {
    default:
        carrier->state[1] -= delta_z;
        break;
    case 1:
        carrier->state[0] -= delta_x;
        break;
    case 2:
        carrier->state[0] -= delta_x;
        carrier->state[2] -= delta_z;
        break;
    }

    carrier->aux->values[0] = 0;
    carrier->aux->values[1] = 0;
    carrier->colors[0] = ((u32)source->color0[1] << 24) |
                         ((u32)source->color0[2] << 16) |
                         ((u32)source->color0[3] << 8) |
                         source->color0[0];
    battle_vec3_copy(source->vector0, carrier->state + 3);
    switch (mode) {
    default:
        carrier->state[4] += delta_z;
        break;
    case 1:
        carrier->state[3] += delta_x;
        break;
    case 2:
        carrier->state[3] += delta_x;
        carrier->state[5] += delta_z;
        break;
    }

    carrier->aux->values[2] = 0xff;
    carrier->aux->values[3] = 0;
    carrier->colors[1] = ((u32)source->color1[1] << 24) |
                         ((u32)source->color1[2] << 16) |
                         ((u32)source->color1[3] << 8) |
                         source->color1[0];
    battle_vec3_copy(source->vector1, carrier->state + 6);
    switch (mode) {
    default:
        carrier->state[7] += delta_z;
        break;
    case 1:
        carrier->state[6] += delta_x;
        break;
    case 2:
        carrier->state[6] += delta_x;
        carrier->state[8] += delta_z;
        break;
    }

    carrier->aux->values[4] = 0xff;
    carrier->aux->values[5] = 0xff;
    carrier->colors[2] = ((u32)source->color2[1] << 24) |
                         ((u32)source->color2[2] << 16) |
                         ((u32)source->color2[3] << 8) |
                         source->color2[0];
    battle_vec3_copy(source->vector1, carrier->state + 9);
    switch (mode) {
    default:
        carrier->state[10] -= delta_z;
        break;
    case 1:
        carrier->state[9] -= delta_x;
        break;
    case 2:
        carrier->state[9] -= delta_x;
        carrier->state[11] -= delta_z;
        break;
    }

    carrier->aux->values[6] = 0;
    carrier->aux->values[7] = 0xff;
    carrier->colors[3] = ((u32)source->color3[1] << 24) |
                         ((u32)source->color3[2] << 16) |
                         ((u32)source->color3[3] << 8) |
                         source->color3[0];
}

/* --- 0x800341B0: draw a six-point axis marker around a centre --- */

/*
 * battle_draw_axis_marker: draw a six-point axis marker around a centre.
 *
 * Game: builds six endpoints at 1.5 times a byte radius and submits them with a colour index up to
 *   4.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_draw_axis_marker(Vec3f *center, int source_index, int radius) {
    enum { VertexCount = 9 };
    u32 colors[4];
    Vec3f vertices[VertexCount];
    f32 delta;

    colors[0] = battle_axis_marker_colors[0];
    colors[1] = battle_axis_marker_colors[1];
    colors[2] = battle_axis_marker_colors[2];
    colors[3] = battle_axis_marker_colors[3];

    if ((u8)source_index >= 4) {
        source_index = 1;
    }

    delta = 1.5f * (f32)(u8)radius;

    vertices[0].x = center->x + delta;
    vertices[0].y = center->y;
    vertices[0].z = center->z;
    vertices[1].x = center->x - delta;
    vertices[1].y = center->y;
    vertices[1].z = center->z;
    vertices[2].x = center->x;
    vertices[2].y = center->y + delta;
    vertices[2].z = center->z;
    vertices[3].x = center->x;
    vertices[3].y = center->y - delta;
    vertices[3].z = center->z;
    vertices[4].x = center->x;
    vertices[4].y = center->y;
    vertices[4].z = center->z + delta;
    vertices[5].x = center->x;
    vertices[5].y = center->y;
    vertices[5].z = center->z - delta;

    primitive_setup_lines(colors[(u8)source_index], 0, 0.5f);
    primitive_draw_lines_3d(vertices, VertexCount);
    primitive_end_lines_2d();
}

/* --- 0x800342BC: draw a battle model reference with its transform --- */

/*
 * Departure from the decomp: the object is a retail 0x4C-byte model reference (BattleModelRef,
 * battle_object.h), whose model word at +0x00 is a guest address; the decomp's host
 * pointer moved the position, rotation, scale and mode by 4 bytes.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Builds the model matrix from the position (+0x1C), the rotation in degrees
 * (+0x28) and the scale (+0x34), and when the model is set draws it in the mode
 * +0x44 selects (2, 4, 1 or 0) with battle_secondary_render_flags; then restores the matrix.
 */

void battle_model_reference_draw(BattleModelReferenceDrawObject *object)
{
    s32 angle_x;
    s32 angle_y;
    s32 angle_z;

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    ((void (*)(s32, f32, f32, f32))render_matrix_translate)(0, object->position_1c[0], object->position_1c[1],
                object->position_1c[2]);
    angle_x = (s32)(182.04445f * (f32)object->rotation_28[0]);
    angle_y = (s32)(182.04445f * (f32)object->rotation_28[1]);
    angle_z = (s32)(182.04445f * (f32)object->rotation_28[2]);
    ((void (*)(s32, s32, s32, s32))render_matrix_rotate_zyx)(0, angle_x, angle_y, angle_z);
    render_matrix_scale(0, object->scale_34[0], object->scale_34[1],
                object->scale_34[2]);

    if (object->resource_00 != 0) {
        switch (object->mode_44) {
        case 2:
            render_command_run_00000040(HOST(object->resource_00), battle_secondary_render_flags);
            break;
        case 4:
            render_command_run_00000080(HOST(object->resource_00), battle_secondary_render_flags);
            break;
        case 1:
            render_command_run_00000010(HOST(object->resource_00), battle_secondary_render_flags);
            break;
        case 0:
            render_command_run_00000020(HOST(object->resource_00), battle_secondary_render_flags);
            break;
        }
    }

    render_matrix_pop();
}

/* Port: two entries of a texture list are about to change places; the 2.0 scene may still have
 * to draw a model with them as they are (decision 0054). */
static inline void entries_swapped(void *entries, int index) {
    if (skies_scene_live != 0) {
        skies_scene_edit(entries, sizeof(BattleModelReferenceDrawBlendedRecord));
        skies_scene_edit((BattleModelReferenceDrawBlendedRecord *)entries + index,
                         sizeof(BattleModelReferenceDrawBlendedRecord));
    }
}

/* --- 0x8003440C: draw a battle model reference, optionally blended between two motions --- */

/*
 * Departure from the decomp: the object is a retail 0x4C-byte model
 * reference (BattleModelRef, battle_object.h): its model (+0x00) and texture list
 * (+0x08) are guest addresses, and the texture list keeps its retail {entries,
 * count} layout with a guest-address entries word; the decomp's host pointers put
 * the table at +0x10 and the position at +0x20.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Builds the model matrix (from `matrix` when given, then the position +0x1C,
 * rotation +0x28 and scale +0x34); when index >= 0 swaps texture entry `index` to
 * the front for the draw and back afterwards; then draws the model in the mode
 * +0x44 selects (2, 4, 1 or 0), blending value0 and value1 by `amount` when both
 * are given, with battle_secondary_render_flags.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_model_reference_draw_blended(BattleModelReferenceDrawBlendedObject *object, int index_wide, void *matrix,
                 void *value0, void *value1, f32 amount) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    void *handle;

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    if (matrix != 0) {
        render_matrix_multiply(0, matrix);
    }
    render_matrix_translate(0, object->position_1c[0], object->position_1c[1],
                object->position_1c[2]);
    render_matrix_rotate_zyx(0, object->rotation_28[0], object->rotation_28[1],
                object->rotation_28[2]);
    ((void (*)(void *, f32, f32, f32))render_matrix_scale)(0, object->scale_34[0], object->scale_34[1],
                object->scale_34[2]);

    if (index >= 0) {
        if ((u16)index < ((BattleModelReferenceDrawBlendedTable *)HOST(object->table_08))->count) {
            BattleModelReferenceDrawBlendedTable *table = (BattleModelReferenceDrawBlendedTable *)HOST(object->table_08);
            BattleModelReferenceDrawBlendedRecord *entries = (BattleModelReferenceDrawBlendedRecord *)HOST(table->entries);
            BattleModelReferenceDrawBlendedRecord temporary;

            entries_swapped(entries, (u16)index);
            temporary = entries[0];
            entries[0] = entries[(u16)index];
            entries[(u16)index] = temporary;
        }
    }

    handle = HOST(object->resource_00);
    if (handle != 0) {
        if (value0 != 0 && value1 != 0) {
            switch (object->mode_44) {
            case 2:
                render_command_run_00040000(handle, value0, value1, amount, battle_secondary_render_flags);
                break;
            case 4:
                render_command_run_00080000(handle, value0, value1, amount, battle_secondary_render_flags);
                break;
            case 1:
                render_command_run_00010000(handle, value0, value1, amount, battle_secondary_render_flags);
                break;
            case 0:
                render_command_run_00020000(handle, value0, value1, amount, battle_secondary_render_flags);
                break;
            }
        } else {
            switch (object->mode_44) {
            case 2:
                render_command_run_00000040(handle, battle_secondary_render_flags);
                break;
            case 4:
                render_command_run_00000080(handle, battle_secondary_render_flags);
                break;
            case 1:
                render_command_run_00000010(handle, battle_secondary_render_flags);
                break;
            case 0:
                render_command_run_00000020(handle, battle_secondary_render_flags);
                break;
            }
        }
    }

    render_matrix_pop();

    if (index >= 0) {
        if ((u16)index < ((BattleModelReferenceDrawBlendedTable *)HOST(object->table_08))->count) {
            BattleModelReferenceDrawBlendedTable *table = (BattleModelReferenceDrawBlendedTable *)HOST(object->table_08);
            BattleModelReferenceDrawBlendedRecord *entries = (BattleModelReferenceDrawBlendedRecord *)HOST(table->entries);
            BattleModelReferenceDrawBlendedRecord temporary;

            entries_swapped(entries, (u16)index);
            temporary = entries[0];
            entries[0] = entries[(u16)index];
            entries[(u16)index] = temporary;
        }
    }
}

/* --- 0x80034690: draw the full-screen fade quad --- */

/*
 * battle_draw_fullscreen_fade: draw the full-screen fade quad.
 *
 * Game: sets up a render context, fills its sizes for the current pass in two-pass mode, and draws
 *   the quad.
 * In: the object.
 * Out: none.
 * Side effects: draws.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void battle_draw_fullscreen_fade(BattleDrawFullscreenFadeObject *object)
{
    s32 first;
    BattleDrawFullscreenFadeContext context;
    BattleDrawScreenQuadAtDepthQuad quad;
    s32 handled;
    s16 i;

    draw_context_init_default(&context);
    if (battle_two_pass_enabled() != 0) {
        handled = battle_two_pass_fill_sizes(&context, &first);
    } else {
        context.words[7] = object->width_26;
        context.words[8] = object->height_28;
    }
    if (draw_context_push(&context) == 0) {
        return;
    }
    quad.xy[0][0] = -(object->x_14 - 1.0f);
    quad.xy[0][1] = -(object->y_18 - 1.0f);
    quad.uv[0][0] = 0.0f;
    quad.uv[0][1] = 0.0f;
    quad.xy[1][0] = -(object->x_14 - 1.0f);
    quad.xy[1][1] = 480.0f + (object->y_18 - 1.0f);
    quad.uv[1][0] = 0.0f;
    quad.uv[1][1] = 0.9375f;
    quad.xy[2][0] = 640.0f + (object->x_14 - 1.0f);
    quad.xy[2][1] = -(object->y_18 - 1.0f);
    quad.uv[2][0] = 0.625f;
    quad.uv[2][1] = 0.0f;
    quad.xy[3][0] = 640.0f + (object->x_14 - 1.0f);
    quad.xy[3][1] = 480.0f + (object->y_18 - 1.0f);
    quad.uv[3][0] = 0.625f;
    quad.uv[3][1] = 0.9375f;
    for (i = 0; i < 4; i++) {
        quad.color[i][0] = (s32)(255.0f * object->alpha_10) + 0xFF;
        if (object->mode_24 != 2) {
            quad.color[i][1] = 0xFF;
            quad.color[i][2] = 0xFF;
            quad.color[i][3] = 0xFF;
        } else {
            quad.color[i][1] = 0x80;
            quad.color[i][2] = 0x80;
            quad.color[i][3] = 0x80;
        }
    }
    if (battle_two_pass_enabled() != 0) {
        if (handled != 0) {
            battle_draw_screen_quad_at_depth(&quad, (s8)object->mode_24, object->depth_20);
            if (first != 0) {
                boot_set_depth_state_and_quad();
            }
        }
    } else {
        battle_draw_screen_quad_at_depth(&quad, (s8)object->mode_24, object->depth_20);
    }
    draw_context_pop(0);
    battle_two_pass_advance_counter();
}

/* --- 0x8003484C: command-task screen effect: model or full-screen fade quad --- */

/*
 * Departure from the decomp: the input block lives inside a command payload kept in retail
 * layout (battle_command_screen_buller_task at +0x5C/+0x88, battle_command_screenshot_task at +0x60): its model reference
 * (+0x00, the payload's own 0x4C-byte model record) and its two motion records
 * (+0x04, +0x08, MLD values stored by battle_model_record_read_chunk_value) are guest addresses, and so is
 * the model reference's model word (+0x00, battle_object.h); the rotation (+0x28)
 * and config (+0x44) stay at their retail offsets. The full-screen quad's corner
 * colours are built as bytes (alpha, red, green, blue) in retail and read back by
 * battle_draw_textured_packet_at_depth as u32 words, so each is stored as the packed ARGB word; as bytes on a
 * little-endian host the alpha landed in blue and the quad drew opaque yellow.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); "Packed color conversion and equality contracts"; Decision
 * 0008; Decision 0010.
 *
 * With a model reference: sets up the render context (battle_effect_render_context_init with the
 * reference's +0x44 config and the block's alpha), places the model in front of the
 * camera with the reference's rotation and the block's scale (1 for zero
 * components) and draws it, blending the two motions (render_command_run_00040000), playing one
 * (render_command_run_00004000) or none (render_command_run_00000040). Without one, draws a full-screen quad whose
 * alpha is the block's and whose size grows with its x/y (battle_draw_textured_packet_at_depth).
 */

/*
 * battle_command_screen_effect: draws a screen effect queued by a command task: a model in front of the
 *   camera, or a full-screen fading quad.
 *
 * Game: script-driven screen effects (callers battle_command_screen_buller_task, battle_command_screenshot_task); the quad form is a
 *   white full-screen flash or fade at the block's alpha.
 * In: the input block (retail layout, inside a command payload): model reference (+0x00),
 *   two motion records (+0x04, +0x08), blend (+0x0C), alpha (+0x10), scale x/y/z
 *   (+0x14..+0x1C).
 * Out: nothing.
 * Side effects: sets the render context (battle_effect_render_context_init, draw_context_init_default); with a model, writes 1
 *   into any zero scale component and draws the model with two, one or no motions; without
 *   one, draws the 640x480 quad (battle_draw_textured_packet_at_depth) grown by the block's x and y.
 *   With --widescreen the model is widened by the width factor (port only, off by default).
 * Confirmed: read from code; found by the caller sweep from the quad emitters in the third
 *   round of the colour hunt (the quad drew opaque yellow);
 *   the development notes.
 */
void battle_command_screen_effect(Input *object)
{
    BattleDrawFullscreenFadeContext context;
    Quad quad;
    s16 i;

    if (object->model) {
        draw_context_init_default(&context);
        battle_effect_render_context_init(&context, object->alpha, 0x800000, ((Model *)HOST(object->model))->config);
        if (draw_context_push(&context)) {
            render_matrix_push();
            light_bank1_to_view_space();
            light_bank2_to_view_space();
            render_matrix_set_identity(0);
            /* skies: --widescreen: the model carries a copy of the whole frame and is as wide as the 4:3 view, so it
             * is widened with the view (docs/widescreen.md, "A move's blur covers the wide frame"). 1 with the option off. */
            render_matrix_scale(0, skies_widescreen_factor(), 1.0f, 1.0f);
            ((void (*)(int, float, float, float))render_matrix_translate)(0, 0.0f, 0.0f, -camera_projection[6]);
            ((void (*)(int, int, int, int))render_matrix_rotate_zyx)(0, ((Model *)HOST(object->model))->rx, ((Model *)HOST(object->model))->ry, ((Model *)HOST(object->model))->rz);
            if (!object->x) {
                object->x = 1.0f;
            }
            if (!object->y) {
                object->y = 1.0f;
            }
            if (!object->z) {
                object->z = 1.0f;
            }
            render_matrix_scale(0, object->x, object->y, object->z);
            render_texture_select_list(&(*(u8 *)&default_texture_list));
            if (((Model *)HOST(object->model))->model) {
                if (object->first != 0 && object->second != 0) {
                    render_command_run_00040000(HOST(((Model *)HOST(object->model))->model), HOST(object->first), HOST(object->second), object->blend,
                                battle_secondary_render_flags);
                } else if (object->first != 0) {
                    render_command_run_00004000(HOST(((Model *)HOST(object->model))->model), HOST(object->first), object->blend, battle_secondary_render_flags);
                } else {
                    render_command_run_00000040(HOST(((Model *)HOST(object->model))->model), battle_secondary_render_flags);
                }
            }
            render_matrix_pop();
            draw_context_pop(0);
        }
    } else {
        draw_context_init_default(&context);
        if (draw_context_push(&context)) {
            quad.xy[0][0] = -(object->x - 1.0f);
            quad.xy[0][1] = -(object->y - 1.0f);
            quad.uv[0][0] = 0.0f;
            quad.uv[0][1] = 0.0f;
            quad.xy[1][0] = -(object->x - 1.0f);
            quad.xy[1][1] = 480.0f + (object->y - 1.0f);
            quad.uv[1][0] = 0.0f;
            quad.uv[1][1] = 0.9375f;
            quad.xy[2][0] = 640.0f + (object->x - 1.0f);
            quad.xy[2][1] = -(object->y - 1.0f);
            quad.uv[2][0] = 0.625f;
            quad.uv[2][1] = 0.0f;
            quad.xy[3][0] = 640.0f + (object->x - 1.0f);
            quad.xy[3][1] = 480.0f + (object->y - 1.0f);
            quad.uv[3][0] = 0.625f;
            quad.uv[3][1] = 0.9375f;
            for (i = 0; i < 4; i++) {
                /* skies: retail stores the bytes alpha, 0xFF, 0xFF, 0xFF and
                 * battle_draw_textured_packet_at_depth reads them as one word; store that word. */
                quad.color[i] = (u32)(u8)((int)(255.0f * object->alpha) + 0xFF) << 24 | 0xFFFFFF;
            }
            battle_draw_textured_packet_at_depth(&quad, -1.5f);
            draw_context_pop(0);
        }
    }
}

/* --- 0x80034AF0: draw a battle model reference in an attachment frame, optionally blended between two motions --- */

/*
 * Departure from the decomp: the packet is a retail
 * 0x4C-byte model reference (BattleModelRef, battle_object.h): its model (+0x00)
 * and texture list (+0x08) are guest addresses, and the texture list keeps its
 * retail {entries, count} layout with a guest-address entries word; the decomp's
 * host pointers put the table at +0x10 and the position at +0x20.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Builds the model matrix from the position and rotation, transformed through
 * `matrix` when apply_matrix is set (battle_context_apply_vector_pair, battle_point_transform_optional) or else multiplied
 * by it when given, and the scale; when index >= 0 swaps texture entry `index` to
 * the front for the draw and back afterwards; then draws the model in the mode
 * +0x44 selects, blending value0 and value1 by `amount` when both are given.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_model_reference_draw_attached(BattleModelReferenceDrawAttachedPacket *packet, int index_wide, void *matrix,
                 void *value0, void *value1, s32 apply_matrix, f32 amount) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 rotation[3];
    Vec3f position;
    BattleModelReferenceDrawAttachedEntry saved;

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    battle_vector_copy(&packet->position_1c, &position);
    battle_vector_copy_words((const u32 *)&packet->rotation_28, rotation);
    if (matrix != 0) {
        if (apply_matrix != 0) {
            battle_context_apply_vector_pair(rotation, &packet->position_1c, matrix);
            rotation[2] = packet->rotation_28[2];
            battle_point_transform_optional(&packet->position_1c, &position, matrix);
        } else {
            ((void (*)(s32, void *))render_matrix_multiply)(0, matrix);
        }
    } else if (apply_matrix != 0) {
        battle_context_apply_vector_pair(rotation, &packet->position_1c, matrix);
        rotation[2] = packet->rotation_28[2];
    }
    ((void (*)(s32, f32, f32, f32))render_matrix_translate)(0, position.x, position.y, position.z);
    ((void (*)(s32, s32, s32, s32))render_matrix_rotate_yxz)(0, rotation[0], rotation[1], rotation[2]);
    render_matrix_scale(0, packet->scale_34.x, packet->scale_34.y,
                packet->scale_34.z);

    if (index >= 0) {
        if ((u16)index < ((BattleModelReferenceDrawBlendedTable *)HOST(packet->table_08))->count) {
            BattleModelReferenceDrawBlendedTable *table = (BattleModelReferenceDrawBlendedTable *)HOST(packet->table_08);
            BattleModelReferenceDrawAttachedEntry *entries = (BattleModelReferenceDrawAttachedEntry *)HOST(table->entries);

            entries_swapped(entries, (u16)index);
            saved = entries[0];
            entries[0] = entries[(u16)index];
            entries[(u16)index] = saved;
        }
    }

    {
        void *resource = HOST(packet->resource_00);
        if (resource != 0) {
            if (value0 != 0 && value1 != 0) {
                switch (packet->mode_44) {
                case 2: render_command_run_00040000(resource, value0, value1, amount, battle_secondary_render_flags); break;
                case 4: render_command_run_00080000(resource, value0, value1, amount, battle_secondary_render_flags); break;
                case 1: render_command_run_00010000(resource, value0, value1, amount, battle_secondary_render_flags); break;
                case 0: render_command_run_00020000(resource, value0, value1, amount, battle_secondary_render_flags); break;
                default: break;
                }
            } else if (value0 != 0) {
                switch (packet->mode_44) {
                case 2: render_command_run_00004000(resource, value0, amount, battle_secondary_render_flags); break;
                case 4: render_command_run_00008000(resource, value0, amount, battle_secondary_render_flags); break;
                case 1: render_command_run_00001000(resource, value0, amount, battle_secondary_render_flags); break;
                case 0: render_command_run_00002000(resource, value0, amount, battle_secondary_render_flags); break;
                default: break;
                }
            } else {
                switch (packet->mode_44) {
                case 2: render_command_run_00000040(resource, battle_secondary_render_flags); break;
                case 4: render_command_run_00000080(resource, battle_secondary_render_flags); break;
                case 1: render_command_run_00000010(resource, battle_secondary_render_flags); break;
                case 0: render_command_run_00000020(resource, battle_secondary_render_flags); break;
                default: break;
                }
            }
        }
    }

    render_matrix_pop();

    if (index >= 0) {
        if ((u16)index < ((BattleModelReferenceDrawBlendedTable *)HOST(packet->table_08))->count) {
            BattleModelReferenceDrawBlendedTable *table = (BattleModelReferenceDrawBlendedTable *)HOST(packet->table_08);
            BattleModelReferenceDrawAttachedEntry *entries = (BattleModelReferenceDrawAttachedEntry *)HOST(table->entries);

            entries_swapped(entries, (u16)index);
            saved = entries[0];
            entries[0] = entries[(u16)index];
            entries[(u16)index] = saved;
        }
    }
}

/* --- 0x80034E6C: draw a battle model reference with an optional motion --- */

/*
 * Departure from the decomp: the object is a battle object's model reference
 * (battle_object.h), retail layout: its model (+0x00) and texture list (+0x08)
 * words are guest addresses, and the texture list is the retail 8-byte {entries,
 * count} record whose entries word is a guest address too (as battle_command_copy_texture_task builds
 * it). The decomp's view put host pointers there, which moved the position,
 * rotation, scale and mode.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Loads the matrix (or identity) and applies the reference's position, rotation and
 * scale; for `index` >= 0 swaps texture `index` into slot 0 for the draw and back
 * afterwards; draws the model with the motion `value0` at frame `amount` or without
 * one, by the reference's draw mode (+0x44: 0, 1, 2 or 4).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_model_reference_draw_with_motion(BattleModelReferenceDrawBlendedObject *object, int index_wide, void *matrix,
                 void *value0, f32 amount) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    void *handle;

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    if (matrix != 0) {
        render_matrix_multiply(0, matrix);
    }
    render_matrix_translate(0, object->position_1c[0], object->position_1c[1],
                object->position_1c[2]);
    render_matrix_rotate_zyx(0, object->rotation_28[0], object->rotation_28[1],
                object->rotation_28[2]);
    ((void (*)(void *, f32, f32, f32))render_matrix_scale)(0, object->scale_34[0], object->scale_34[1],
                object->scale_34[2]);

    if (index >= 0) {
        if ((u16)index < ((BattleModelReferenceDrawBlendedTable *)HOST(object->table_08))->count) {
            BattleModelReferenceDrawBlendedTable *table = (BattleModelReferenceDrawBlendedTable *)HOST(object->table_08);
            BattleModelReferenceDrawBlendedRecord *entries = (BattleModelReferenceDrawBlendedRecord *)HOST(table->entries);
            BattleModelReferenceDrawBlendedRecord temporary;

            entries_swapped(entries, (u16)index);
            temporary = entries[0];
            entries[0] = entries[(u16)index];
            entries[(u16)index] = temporary;
        }
    }

    handle = HOST(object->resource_00);
    if (handle != 0) {
        if (value0 != 0) {
            switch (object->mode_44) {
            case 2:
                render_command_run_00004000(handle, value0, amount, battle_secondary_render_flags);
                break;
            case 4:
                render_command_run_00008000(handle, value0, amount, battle_secondary_render_flags);
                break;
            case 1:
                render_command_run_00001000(handle, value0, amount, battle_secondary_render_flags);
                break;
            case 0:
                render_command_run_00002000(handle, value0, amount, battle_secondary_render_flags);
                break;
            }
        } else {
            switch (object->mode_44) {
            case 2:
                render_command_run_00000040(handle, battle_secondary_render_flags);
                break;
            case 4:
                render_command_run_00000080(handle, battle_secondary_render_flags);
                break;
            case 1:
                render_command_run_00000010(handle, battle_secondary_render_flags);
                break;
            case 0:
                render_command_run_00000020(handle, battle_secondary_render_flags);
                break;
            }
        }
    }

    render_matrix_pop();

    if (index >= 0) {
        if ((u16)index < ((BattleModelReferenceDrawBlendedTable *)HOST(object->table_08))->count) {
            BattleModelReferenceDrawBlendedTable *table = (BattleModelReferenceDrawBlendedTable *)HOST(object->table_08);
            BattleModelReferenceDrawBlendedRecord *entries = (BattleModelReferenceDrawBlendedRecord *)HOST(table->entries);
            BattleModelReferenceDrawBlendedRecord temporary;

            entries_swapped(entries, (u16)index);
            temporary = entries[0];
            entries[0] = entries[(u16)index];
            entries[(u16)index] = temporary;
        }
    }
}

/* --- 0x800350EC: copy one texture-list entry into another list --- */

/*
 * Departure from the decomp: a texture list is retail data (relocated model data, or a loaded
 * texture-list file): {GuestPtr entries; u32 count}, 8 bytes, whose 0xC-byte
 * entries start with a guest-address name word, so the entries words are read with
 * HOST() and the count is at +0x04 (the decomp's host pointer would put it at
 * +0x08); the 0xC-byte entry is copied as three words, its name a guest address
 * either way. The lists stay host pointers, as battle_character_swap_texture and battle_texture_animation_effect_task pass
 * them.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * When both indices are in range, copies entry `src_index` of `src` over entry
 * `dst_index` of `dst`.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_texture_list_copy_entry(BattleModelReferenceDrawBlendedTable *dst, int dst_index_wide,
                 BattleModelReferenceDrawBlendedTable *src, int src_index_wide) {
    /* skies: narrowed on entry, as on PowerPC */
    u16 dst_index = (u16)dst_index_wide;
    u16 src_index = (u16)src_index_wide;
    if (dst_index >= dst->count) {
        return;
    }
    if (src_index >= src->count) {
        return;
    }
    if (skies_scene_live != 0) { /* port: the scene may still have to draw with the entry (decision 0054) */
        skies_scene_edit((BattleModelReferenceDrawBlendedRecord *)HOST(dst->entries) + dst_index,
                         sizeof(BattleModelReferenceDrawBlendedRecord));
    }
    ((BattleModelReferenceDrawBlendedRecord *)HOST(dst->entries))[dst_index] = ((BattleModelReferenceDrawBlendedRecord *)HOST(src->entries))[src_index];
}

/* --- 0x80035140: dispatch a one-pointer model operation by mode --- */

/*
 * battle_model_dispatch_op1: dispatch a one-pointer model operation by mode.
 *
 * Game: dispatches modes 2 onward, as the decompiled source lists them, to the matching helper with the
 *   shared resource global.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: as the helper.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_model_dispatch_op1(void *object_tree, int mode) {
    switch ((u8)mode) {
    case 2:
        render_command_run_00000040(object_tree, battle_secondary_render_flags);
        break;
    case 4:
        render_command_run_00000080(object_tree, battle_secondary_render_flags);
        break;
    case 1:
        render_command_run_00000010(object_tree, battle_secondary_render_flags);
        break;
    case 0:
        render_command_run_00000020(object_tree, battle_secondary_render_flags);
        break;
    }
}

/* --- 0x800351B4: dispatch a two-pointer model operation by mode --- */

/*
 * battle_model_dispatch_op2: dispatch a two-pointer model operation by mode.
 *
 * Game: dispatches modes 2 onward, as the decompiled source lists them, to the matching helper with the
 *   shared resource global.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: as the helper.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_model_dispatch_op2(void *object_tree, void *motion_link, int mode, float scale) {
    switch ((u8)mode) {
    case 2:
        render_command_run_00400000(object_tree, motion_link, scale, battle_secondary_render_flags);
        break;
    case 4:
        render_command_run_00800000(object_tree, motion_link, battle_secondary_render_flags, scale);
        break;
    case 1:
        render_command_run_00100000(object_tree, motion_link, scale, battle_secondary_render_flags);
        break;
    case 0:
        render_command_run_00200000(object_tree, motion_link, scale, battle_secondary_render_flags);
        break;
    }
}

/* --- 0x80035228: dispatch a two-pointer and scalar model operation by mode --- */

/*
 * battle_model_dispatch_op2_scalar: dispatch a two-pointer and scalar model operation by mode.
 *
 * Game: dispatches modes 2 onward, as the decompiled source lists them, to the matching helper with the
 *   shared resource global.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: as the helper.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_model_dispatch_op2_scalar(void *owner, void *motion, float value, int mode) {
    switch ((u8)mode) {
    case 2:
        ((void (*)(void *, void *, float, void *))render_command_run_00400000)(owner, motion, value, battle_secondary_render_flags);
        break;
    case 4:
        ((void (*)(void *, void *, void *, float))render_command_run_00800000)(owner, motion, battle_secondary_render_flags, value);
        break;
    case 1:
        ((void (*)(void *, void *, float, void *))render_command_run_00100000)(owner, motion, value, battle_secondary_render_flags);
        break;
    case 0:
        ((void (*)(void *, void *, float, void *))render_command_run_00200000)(owner, motion, value, battle_secondary_render_flags);
        break;
    }
}

/* --- 0x8003529C: dispatch an animation operation by mode with the guard cleared --- */

/*
 * battle_model_dispatch_animation: dispatch an animation operation by mode with the guard cleared.
 *
 * Game: clears the motion_set_unwrapped_blend guard, calls the helper of the four supported modes and restores
 *   the guard to 1.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: as the helper.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_model_dispatch_animation(void *object_tree, void *motion, float value, int mode) {
    void *object = object_tree;
    int kind = mode;
    void *resource = motion;
    float frame = value;

    motion_set_unwrapped_blend(0);

    switch ((u8)kind) {
    case 2:
        render_command_run_00004000(object, resource, frame, battle_secondary_render_flags);
        break;
    case 4:
        render_command_run_00008000(object, resource, frame, battle_secondary_render_flags);
        break;
    case 1:
        render_command_run_00001000(object, resource, frame, battle_secondary_render_flags);
        break;
    case 0:
        render_command_run_00002000(object, resource, frame, battle_secondary_render_flags);
        break;
    }

    motion_set_unwrapped_blend(1);
}

/* --- 0x80035380: dispatch a two-pointer and scalar model operation by mode (second family) --- */

/*
 * battle_model_dispatch_op2_scalar_alt: dispatch a two-pointer and scalar model operation by mode (second family).
 *
 * Game: dispatches modes 2 onward, as the decompiled source lists them, to the matching helper with the
 *   shared resource global.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: as the helper.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_model_dispatch_op2_scalar_alt(void *object_tree, void *motion_link, float value, int mode) {
    switch ((u8)mode) {
    case 2:
        render_command_run_00004000(object_tree, motion_link, value, battle_secondary_render_flags);
        break;
    case 4:
        render_command_run_00008000(object_tree, motion_link, value, battle_secondary_render_flags);
        break;
    case 1:
        render_command_run_00001000(object_tree, motion_link, value, battle_secondary_render_flags);
        break;
    case 0:
        render_command_run_00002000(object_tree, motion_link, value, battle_secondary_render_flags);
        break;
    }
}

/* --- 0x800353F4: dispatch a three-pointer and scalar model operation by mode --- */

/*
 * battle_model_dispatch_op3_scalar: dispatch a three-pointer and scalar model operation by mode.
 *
 * Game: dispatches modes 2 onward, as the decompiled source lists them, to the matching helper with the
 *   shared resource global.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: as the helper.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_model_dispatch_op3_scalar(void *owner, void *motion, void *shape_motion, float value, int mode) {
    switch ((u8)mode) {
    case 2:
        render_command_run_00040000(owner, motion, shape_motion, value, battle_secondary_render_flags);
        break;
    case 4:
        render_command_run_00080000(owner, motion, shape_motion, value, battle_secondary_render_flags);
        break;
    case 1:
        render_command_run_00010000(owner, motion, shape_motion, value, battle_secondary_render_flags);
        break;
    case 0:
        render_command_run_00020000(owner, motion, shape_motion, value, battle_secondary_render_flags);
        break;
    }
}

/* --- 0x80035468: dispatch a three-pointer and scalar model operation by mode (second family) --- */

/*
 * battle_model_dispatch_op3_scalar_alt: dispatch a three-pointer and scalar model operation by mode (second family).
 *
 * Game: dispatches modes 2 onward, as the decompiled source lists them, to the matching helper with the
 *   shared resource global.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: as the helper.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_model_dispatch_op3_scalar_alt(void *owner, void *motion_link, void *link_shape_motion, float value, int mode) {
    switch ((u8)mode) {
    case 2:
        render_command_run_04000000(owner, motion_link, value, link_shape_motion, battle_secondary_render_flags);
        break;
    case 4:
        render_command_run_08000000(owner, motion_link, value, link_shape_motion, battle_secondary_render_flags);
        break;
    case 1:
        render_command_run_01000000(owner, motion_link, value, link_shape_motion, battle_secondary_render_flags);
        break;
    case 0:
        render_command_run_02000000(owner, motion_link, value, link_shape_motion, battle_secondary_render_flags);
        break;
    }
}

/* --- 0x800354DC: select a texture of a list, clamped --- */

/*
 * Departure from the decomp: the
 * list keeps its retail layout {entries, count} (model_data.h), as both callers hand
 * it over (battle_draw_slot_panels's status-window list, battle_command_particle_spr_task's effect texture), so the
 * count is read at +0x04; the decomp's `void *` entries word moved it to host +0x08.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Selects texture `index` of the current list (render_texture_bind_current_list), the last one when the
 * index is past the count.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_texture_list_select_clamped(BattleTextureListSelectClampedEntryTable *table, int index_wide)
{
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (table->count_04 <= (u16)index) {
        index = table->count_04 - 1;
    }
    render_texture_bind_current_list(index);
}

/* --- 0x80035518: effect quad builder (packed ARGB colour words) --- */

static inline void set_record(BattleDrawScreenQuadAtDepthTexVertex *record, BattleEffectQuadBuildSource *source, s32 slot)
{
    s32 texcoord = slot * 2;

    record->x = source->positions_00[slot].x;
    record->y = source->positions_00[slot].y;
    record->z = source->positions_00[slot].z;
    record->u = 0.003921569f * (f32)source->texcoords_08[texcoord];
    record->v = 0.003921569f * (f32)source->texcoords_08[texcoord + 1];
    record->color = source->colors_04[slot];
}

void battle_effect_quad_build(void *resource, int index_wide, BattleEffectQuadBuildSource *source, s32 textured, s32 flags)
{ s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 indices[4] = { 0, 3, 1, 2 };
    BattleDrawScreenQuadAtDepthColorVertex points[4];
    BattleDrawScreenQuadAtDepthTexVertex records[4];
    s32 i;

    if (textured != 0) {
        BattleDrawScreenQuadAtDepthTexVertex *record = records;

        for (i = 0; i < 4; i++) {
            set_record(record, source, indices[i]);
            record++;
        }
        effect_draw_textured_strip(resource, index, records, 4, 1, flags);
    } else {
        for (i = 0; i < 4; i++) {
            BattleDrawScreenQuadAtDepthColorVertex *point = &points[i];
            s32 slot = indices[i];

            point->x = source->positions_00[slot].x;
            point->y = source->positions_00[slot].y;
            point->z = source->positions_00[slot].z;
            point->color = source->colors_04[slot];
        }
        effect_draw_coloured_strip(points, 4, 1, flags);
    }
}

/* --- 0x80035708: draw a quad from a four-corner source, textured or coloured --- */

/*
 * battle_draw_source_quad: draw a quad from a four-corner source, textured or coloured.
 *
 * Game: orders the corners {0, 3, 1, 2} and submits a textured strip or a coloured strip with the
 *   flags word render_submit_flags.
 * In: resource, index (16-bit), source, textured.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void battle_draw_source_quad(void *resource, int index_wide, BattleEffectQuadBuildSource *source, s32 textured)
{ s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 indices[4] = { 0, 3, 1, 2 };
    BattleDrawScreenQuadAtDepthColorVertex points[4];
    BattleDrawScreenQuadAtDepthTexVertex records[4];
    s32 i;

    if (textured != 0) {
        BattleDrawScreenQuadAtDepthTexVertex *record = records;

        for (i = 0; i < 4; i++) {
            set_record(record, source, indices[i]);
            record++;
        }
        effect_draw_textured_strip(resource, index, records, 4, 1, render_submit_flags);
    } else {
        for (i = 0; i < 4; i++) {
            BattleDrawScreenQuadAtDepthColorVertex *point = &points[i];
            s32 slot = indices[i];

            point->x = source->positions_00[slot].x;
            point->y = source->positions_00[slot].y;
            point->z = source->positions_00[slot].z;
            point->color = source->colors_04[slot];
        }
        effect_draw_coloured_strip(points, 4, 1, render_submit_flags);
    }
}

/* --- 0x800358F8: get the render submit flags word --- */

/* Returns the render submit flags word render_submit_flags (the last
   effect_draw_textured_strip argument in battle_draw_quad_record/battle_draw_camera_facing_quad). */
/*
 * battle_render_get_submit_flags: get the render submit flags word.
 *
 * Game: returns render_submit_flags; callers save, override and restore it.
 * In: none.
 * Out: the word.
 * Side effects: none.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
int battle_render_get_submit_flags(void) {
    return render_submit_flags;
}

/* --- 0x80035900: sets the render submit flags word render_submit_flags --- */

/* Sets the render submit flags word render_submit_flags. */
void battle_render_set_submit_flags(int value) {
    render_submit_flags = value;
}

/* --- 0x80035908: returns the secondary render mode word battle_secondary_render_flags (callers save, override and restore it) --- */

/* Returns the secondary render mode word battle_secondary_render_flags (callers save,
   override and restore it). */
int battle_render_get_secondary_mode(void) {
    return (*(int *)&battle_secondary_render_flags);
}

/* --- 0x80035910: sets the secondary render mode word battle_secondary_render_flags --- */

/* Sets the secondary render mode word battle_secondary_render_flags. */
void battle_render_set_secondary_mode(int value) {
    (*(int *)&battle_secondary_render_flags) = value;
}

/* --- 0x80035918: release a resource table's payloads --- */

/*
 * Departure from the decomp: the
 * entries keep their retail layout (battle_resource.h, BattleResourceEntry), so the
 * payload is the guest address at +0xC instead of a pointer, which the host would read
 * at +0x10 with a 0x18 stride.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * For each entry before the negative-id terminator, frees the payload of every entry
 * whose kind is not 1 and clears its word.
 */

void battle_resource_release_payloads(BattleResourceEntry *entries)
{
    BattleResourceEntry *entry;
    s16 id;
    s16 type;

    if (entries == 0) {
        return;
    }

    for (entry = entries;; entry++) {
        id = entry->id_00;
        type = entry->kind_02;
        if (id < 0) {
            break;
        }
        if (type != 1) {
            arena_free_list0_clone(HOST(entry->payload_0C));
            entry->payload_0C = 0;
        }
    }
}

/* --- 0x8003598C: append a resource table to another --- */

/*
 * Departure from the decomp: the
 * entries keep their retail layout (battle_resource.h, BattleResourceEntry), so they are
 * 0x10 bytes (the decomp's sizeof is 0x18 on the host) and the +0xC word is a
 * file-relative offset in the source and the guest address of the new payload in the
 * result. The source table is already in host order (battle_resource_load_table_file converts it).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Counts both tables up to and including their terminators, allocates room for the
 * first without its terminator plus the second, copies the first and frees it, then
 * copies the second's entries, allocating each payload by key (battle_command_allocate_payload, then
 * battle_command_allocate_payload_second) and copying its bytes from the source. Returns the result.
 */

BattleResourceAppendTableEntry *battle_resource_append_table(BattleResourceAppendTableEntry *first, BattleResourceAppendTableEntry *second)
{
    s16 second_count;
    BattleResourceAppendTableEntry *result;
    s16 i;
    s16 first_count;
    BattleResourceAppendTableEntry *source;
    BattleResourceAppendTableEntry *target;
    s16 j;
    s32 found;
    s32 n;
    BattleResourceAppendTableEntry *walker;

    for (n = 0, walker = second;; walker++, n++) {
        if (walker->id_00 < 0) {
            second_count = n + 1;
            break;
        }
    }
    for (n = 0, walker = first;; walker++, n++) {
        if (walker->id_00 < 0) {
            first_count = n + 1;
            break;
        }
    }

    result = arena_allocate_tracked((second_count + first_count - 1) * sizeof(BattleResourceAppendTableEntry));

    for (i = 0; i < first_count - 1; i++) {
        result[i] = first[i];
    }
    arena_free_list0_clone(first);

    target = &result[i];
    source = second;
    for (j = 0; j < second_count; source++, j++, target++) {
        *target = *source;
        found = battle_command_allocate_payload(target);
        if (found == 0) {
            found = battle_command_allocate_payload_second(target);
        }
        if (found != 0) {
            memcpy(HOST(target->payload_0C), (u8 *)second + source->payload_0C, target->size_08);
        }
    }

    return result;
}

/* --- 0x80035C38: unpack a loaded resource table file --- */

/*
 * Departure from the decomp: the
 * file is put into host byte order first (battle_files.h; plan section 5.3), here where
 * battle_loader_read_registry_files_task hands over each "%s0.STD" file it loaded (this is its only consumer, and
 * the file is freed below), and the entries keep their retail layout (battle_resource.h,
 * BattleResourceEntry): the +0xC word is a file-relative offset in the source and the
 * guest address of the new payload in the copy.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Skips the 0x10-byte header, counts the entries up to and including the terminator,
 * allocates count + 1 entries and fills entries 1..count: each is copied, its payload
 * allocated by key (battle_command_allocate_payload, then battle_command_allocate_payload_second) and its bytes copied from the file.
 * BattleResourceAppendTableEntry 0 is left for the record header battle_resource_load_character_table copies in (as retail). Frees the
 * file and returns the table.
 */

BattleResourceAppendTableEntry* battle_resource_unpack_file(BattleResourceAppendTableEntry* input)
{
    BattleResourceAppendTableEntry header;
    s16 index;
    BattleResourceAppendTableEntry* out;
    s16 count;
    BattleResourceAppendTableEntry* dst;
    BattleResourceAppendTableEntry* src;
    BattleResourceAppendTableEntry* original;
    int copied;

    skies_battle_std_to_host(input, battle_block_length(input));
    original = input;
    memcpy(&header, input, 0x10);
    input++;
    src = input;

    {
        s16 scanned = 0;
        BattleResourceAppendTableEntry* entry = input;

        for (;;) {
            if (entry->id_00 < 0) {
                count = scanned + 1;
                break;
            }
            entry++;
            scanned++;
        }
    }

    out = arena_allocate_tracked((count + 1) * 0x10);
    dst = out;
    for (index = 0; index < count; index++) {
        dst[1] = *src;
        copied = battle_command_allocate_payload(&out[index + 1]);
        if (copied == 0) {
            copied = battle_command_allocate_payload_second(&out[index + 1]);
        }
        if (copied != 0) {
            memcpy(HOST(dst[1].payload_0C), (u8*)input + src->payload_0C, dst[1].size_08);
        }
        src++;
        dst++;
    }

    arena_free_list0_clone(original);
    return out;
}

/* --- 0x80035D4C: load a character's resource table, or reuse a cached one --- */

/*
 * Departure from the decomp: the battle globals battle_state keep their retail layout
 * (src/game/include/battle_globals.h), so the read-ahead table file at +0x100 and the twelve
 * cached tables at +0x108 are guest addresses (guest.h); declared as pointers they moved
 * the keys at +0x138 to host +0x170. The resource entries keep their retail 0x10 bytes
 * (decision 0010): the payload word at +0x0C, a heap allocation once loaded, is a guest
 * address too, and the tables are allocated and indexed at the retail stride. The
 * payload allocators battle_command_allocate_payload and battle_command_allocate_payload_second must store guest addresses there.
 * Retail copies the old table's first entry before testing it for null and scans the
 * cache with a key battle_parse_save_command_name may leave unset; the copy is cleared instead when there is
 * no old table (as battle_resource_load_table_file's override does) and the key starts at -1, which no cache
 * slot holds.
 * porting rules: "battle_resource_load_character_table"; "ABI and data assumptions to preserve now" (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * With the name's key cached, copies the cached table's header over the output's, frees
 * the output's loaded payloads (kind != 1) and the output, and returns the cached table.
 * Otherwise takes the read-ahead file (consuming it) or reads the file, counts its
 * entries, allocates a new table, frees the old one's payloads and the old table, and
 * copies each entry, allocating its payload by kind (battle_command_allocate_payload, then battle_command_allocate_payload_second) and
 * copying its bytes from the file; frees the file.
 */

void battle_resource_load_character_table(char *name, Entry **output)
{
    s32 key;
    Entry header;
    s16 i;
    Entry *entries;
    s16 count;
    Entry *src;
    Entry *dst;
    Entry *old;
    Entry *table;
    Entry *cursor;
    Entry *file;
    void *data;
    s32 copied;

    key = -1;
    battle_parse_save_command_name(name, &key);
    for (i = 0; i < 12; ++i) {
        if (battle_state.cached_table_keys[i] == key) {
            Entry *list = *output;
            Entry *cached = (Entry *)HOST(battle_state.cached_tables[i]);

            if (list != 0) {
                *cached = *list;
            } else {
                memset(cached, 0, sizeof(Entry));
            }
            if (list) {
                cursor = list;
                for (;;) {
                    s16 id = cursor->id;
                    s16 kind = cursor->kind;

                    if (id < 0) {
                        break;
                    }
                    if (kind != 1) {
                        arena_free_list0_clone(HOST(cursor->payload.pointer));
                        cursor->payload.pointer = 0;
                    }
                    ++cursor;
                }
            }
            arena_free_list0_clone(list);
            *output = cached;
            return;
        }
    }

    old = *output;
    if (battle_state.read_ahead_resources) {
        file = (Entry *)HOST(battle_state.read_ahead_resources);
        battle_state.read_ahead_resources = 0;
    } else {
        file = battle_record_table_find_named_payload(name);
    }
    data = file;
    memcpy(&header, file, 16);
    table = file + 1;

    {
        s16 scanned = 0;
        Entry *entry = table;

        for (;;) {
            if (entry->id < 0) {
                count = scanned + 1;
                break;
            }
            entry++;
            scanned++;
        }
    }

    entries = arena_allocate_tracked((count + 1) * 16);
    if (old != 0) {
        *entries = *old;
    } else {
        memset(entries, 0, sizeof(Entry));
    }
    if (old) {
        cursor = old;
        for (;;) {
            s16 id = cursor->id;
            s16 kind = cursor->kind;

            if (id < 0) {
                break;
            }
            if (kind != 1) {
                arena_free_list0_clone(HOST(cursor->payload.pointer));
                cursor->payload.pointer = 0;
            }
            ++cursor;
        }
    }
    arena_free_list0_clone(old);

    src = table;
    dst = entries;
    for (i = 0; i < count; i++) {
        dst[1] = *src;
        copied = battle_command_allocate_payload(&entries[i + 1]);
        if (copied == 0) {
            copied = battle_command_allocate_payload_second(&entries[i + 1]);
        }
        if (copied != 0) {
            memcpy(HOST(dst[1].payload.pointer), (u8 *)table + src->payload.offset, dst[1].size);
        }
        src++;
        dst++;
    }
    *output = entries;
    arena_free_list0_clone(data);
}

/* --- 0x80035FC0: load a resource table file from disc --- */

/*
 * Departure from the decomp: the
 * header's size word is read big-endian, and the table is put into host byte order
 * right after it is read (battle_files.h; plan section 5.3); the entries keep their
 * retail layout (battle_resource.h, BattleResourceEntry), so they are 0x10 bytes (the
 * decomp's sizeof is 0x18 on the host) and the +0xC word is a file-relative offset in
 * the source and the guest address of the new payload in the result. The merge copies
 * the old table's first entry only when there is an old table (retail reads through a
 * null pointer otherwise); with none, entry 0 is cleared.
 * porting rules: "battle_resource_load_table_file" (the merge's null old table); "ABI and data assumptions
 * to preserve now"; Decision 0008; Decision 0010.
 *
 * Opens `path` (file_open_forward), reads the 0x10-byte header and then the table of the
 * header's +0xC size into a new block, and closes the file. In merge mode (flags bit 0)
 * the result is a new table: entry 0 a copy of the old table's first entry (the record
 * header slot), then each loaded entry with its payload allocated by key (battle_command_allocate_payload,
 * then battle_command_allocate_payload_second) and copied; the old table's payloads (except kind 1) and the old
 * table are freed. Otherwise the table is appended to the old one (battle_resource_append_table). The
 * loaded block is freed and the result stored in *out.
 */

static inline BattleResourceAppendTableEntry *battle_resource_load_table_file_merge(BattleResourceAppendTableEntry *old, BattleResourceAppendTableEntry *table)
{
    BattleResourceAppendTableEntry *cursor;
    s16 count;
    s32 found;
    BattleResourceAppendTableEntry *merged;
    s16 i;
    BattleResourceAppendTableEntry *entry;
    BattleResourceAppendTableEntry *slot;
    s32 n;

    n = 0;
    for (entry = table; ; entry++, n++) {
        if (entry->id_00 < 0) {
            count = n + 1;
            break;
        }
    }
    merged = arena_allocate_tracked((count + 1) * 0x10);
    if (old != 0) {
        merged[0] = *old;
    } else {
        memset(&merged[0], 0, sizeof(merged[0]));
    }
    if (old != 0) {
        for (entry = old; ; entry++) {
            s16 kind = entry->kind_02;

            if (entry->id_00 < 0) {
                break;
            }
            if (kind != 1) {
                arena_free_list0_clone(HOST(entry->payload_0C));
                entry->payload_0C = 0;
            }
        }
    }
    arena_free_list0_clone(old);
    cursor = table;
    old = merged;
    for (i = 0; i < count; i++) {
        old[1] = *cursor;
        slot = &merged[i + 1];
        found = battle_command_allocate_payload(slot);
        if (found == 0) {
            found = battle_command_allocate_payload_second(slot);
        }
        if (found != 0) {
            memcpy(HOST(old[1].payload_0C), (u8 *)table + cursor->payload_0C, old[1].size_08);
        }
        cursor++;
        old++;
    }
    return merged;
}

void battle_resource_load_table_file(const char *path, BattleResourceAppendTableEntry **out, u32 flags)
{
    BattleResourceAppendTableEntry *table;
    BattleResourceAppendTableEntry *old;
    void *file;
    BattleResourceLoadTableFileHeader header;
    u32 size;

    old = *out;
    file = file_open_forward(path);
    file_load_into_buffer_waiting(file, &header, 0x10);
    /* The header's +0xC word: the table's size, big-endian on disc. */
    size = (u32)header.bytes_00[0xC] << 24 | (u32)header.bytes_00[0xD] << 16 |
           (u32)header.bytes_00[0xE] << 8 | header.bytes_00[0xF];
    table = arena_allocate_tracked(size);
    file_load_into_buffer_waiting(file, table, size);
    stepped_loader_release_forward(file);
    skies_battle_entries_to_host(table, size);
    if (flags & 1) {
        *out = battle_resource_load_table_file_merge(old, table);
    } else {
        *out = battle_resource_append_table(old, table);
    }
    arena_free_list0_clone(table);
}

/* --- 0x8003617C: allocate a command payload by key --- */

/*
 * Departure from the decomp: the entry
 * keeps its retail layout (battle_resource.h, BattleResourceEntry), so the payload is
 * allocated into a local and its guest address stored at +0xC; retail allocates
 * straight into the 4-byte slot, where a host pointer would overwrite the next entry's
 * id and kind.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Builds the key (kind << 16) | id from the entry's halfwords; for the keys
 * 0x30000..0x3005A (group 3) it allocates a cleared payload of that command's size
 * (arena_allocate_filled), stores it and the size (+0x08) and returns 1; any other key returns 0.
 */

s32 battle_command_allocate_payload(BattleCommandAllocatePayloadRecord *self) {
    u32 key = ((u32)self->field_02 << 16) | (u32)self->field_00;
    s32 size;
    void *payload;

    switch (key) {
    case 0x00030000:
        size = 0x4C;
        break;
    case 0x00030001:
        size = 0x44;
        break;
    case 0x00030011:
        size = 0x58;
        break;
    case 0x00030002:
    case 0x00030046:
        size = 0x164;
        break;
    case 0x00030003:
    case 0x00030048:
        size = 0x194;
        break;
    case 0x00030004:
        size = 0x1C;
        break;
    case 0x00030005:
        size = 0x1A8;
        break;
    case 0x00030006:
        size = 0x30;
        break;
    case 0x00030007:
        size = 0x14;
        break;
    case 0x00030008:
        size = 0x16C;
        break;
    case 0x00030009:
        size = 0x50;
        break;
    case 0x0003000A:
        size = 0x18;
        break;
    case 0x0003000B:
        size = 0x38;
        break;
    case 0x0003000C:
        size = 0x1A0;
        break;
    case 0x0003000D:
        size = 0x174;
        break;
    case 0x0003000E:
        size = 0x11C;
        break;
    case 0x0003000F:
        size = 0x28;
        break;
    case 0x00030010:
        size = 0x28;
        break;
    case 0x00030012:
        size = 0x90;
        break;
    case 0x00030013:
        size = 0x7C;
        break;
    case 0x00030014:
        size = 0x14C;
        break;
    case 0x00030015:
        size = 0x174;
        break;
    case 0x00030016:
        size = 0x2C;
        break;
    case 0x00030017:
        size = 0x84;
        break;
    case 0x00030018:
        size = 0x2C;
        break;
    case 0x00030019:
        size = 0x58;
        break;
    case 0x0003001A:
        size = 0x15C;
        break;
    case 0x0003001B:
        size = 0x128;
        break;
    case 0x0003001C:
        size = 0x174;
        break;
    case 0x0003001D:
        size = 0x70;
        break;
    case 0x0003001E:
        size = 0x70;
        break;
    case 0x0003001F:
        size = 0x1C;
        break;
    case 0x00030020:
        size = 0x20;
        break;
    case 0x00030021:
        size = 0x34;
        break;
    case 0x00030022:
        size = 0x1C;
        break;
    case 0x00030023:
        size = 0x1C;
        break;
    case 0x00030024:
        size = 0x20;
        break;
    case 0x00030025:
        size = 0x58;
        break;
    case 0x00030026:
        size = 0x34;
        break;
    case 0x00030027:
        size = 0x3C;
        break;
    case 0x00030028:
        size = 0x54;
        break;
    case 0x00030029:
        size = 0x28;
        break;
    case 0x0003002A:
        size = 0x24;
        break;
    case 0x0003002B:
        size = 0x2C;
        break;
    case 0x0003002C:
        size = 0x44;
        break;
    case 0x0003002D:
        size = 0x2C;
        break;
    case 0x0003002E:
        size = 0x20;
        break;
    case 0x0003002F:
        size = 0x178;
        break;
    case 0x00030030:
        size = 0x30;
        break;
    case 0x00030031:
        size = 0x34;
        break;
    case 0x00030032:
        size = 0x14;
        break;
    case 0x00030033:
        size = 0x15C;
        break;
    case 0x00030034:
        size = 0x38;
        break;
    case 0x00030035:
        size = 0x18;
        break;
    case 0x00030036:
        size = 0x2C;
        break;
    case 0x00030037:
        size = 0x28;
        break;
    case 0x00030038:
        size = 0x30;
        break;
    case 0x00030039:
        size = 0x12C;
        break;
    case 0x0003003A:
    case 0x0003004F:
        size = 0x28;
        break;
    case 0x0003003B:
        size = 0x24;
        break;
    case 0x0003003C:
        size = 0x54;
        break;
    case 0x0003003D:
        size = 0x18;
        break;
    case 0x0003003E:
        size = 0x30;
        break;
    case 0x0003003F:
        size = 0x2C;
        break;
    case 0x00030040:
        size = 0x18;
        break;
    case 0x00030041:
        size = 0x18;
        break;
    case 0x00030042:
        size = 0x3C;
        break;
    case 0x00030043:
        size = 0x58;
        break;
    case 0x00030044:
        size = 0x20;
        break;
    case 0x00030045:
        size = 0x3C;
        break;
    case 0x00030047:
        size = 0x20;
        break;
    case 0x00030049:
        size = 0x1C;
        break;
    case 0x0003004A:
        size = 0x188;
        break;
    case 0x0003004B:
        size = 0x68;
        break;
    case 0x0003004C:
        size = 0x1C;
        break;
    case 0x0003004D:
        size = 0x38;
        break;
    case 0x0003004E:
        size = 0x14;
        break;
    case 0x00030050:
        size = 0x50;
        break;
    case 0x00030051:
        size = 0x9C;
        break;
    case 0x00030052:
        size = 0x1C;
        break;
    case 0x00030053:
        size = 0x90;
        break;
    case 0x00030054:
        size = 0xA8;
        break;
    case 0x00030055:
        size = 0x3C;
        break;
    case 0x00030056:
        size = 0x44;
        break;
    case 0x00030057:
        size = 0x2C;
        break;
    case 0x00030058:
        size = 0x7C;
        break;
    case 0x00030059:
    case 0x0003005A:
        size = 0x18;
        break;
    default:
        return 0;
    }

    ((int (*)(void **, int, u8))arena_allocate_filled)(&payload, size, 0);
    self->payload_0C = GUEST(payload);
    self->size_08 = size;
    return 1;
}

/* --- 0x800364B8: get an entry's status, creating its fallback payload on failure --- */

/*
 * battle_entry_status_or_create: get an entry's status, creating its fallback payload on failure.
 *
 * Game: returns battle_command_allocate_payload(entry) when non-zero, else battle_command_allocate_payload_second(entry).
 * In: the entry.
 * Out: the status.
 * Side effects: may create the payload.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_entry_status_or_create(void *entry) {
    int result = battle_command_allocate_payload(entry);

    if (result == 0) {
        result = battle_command_allocate_payload_second(entry);
    }
    return result;
}

/* --- 0x800364F4: count 16-byte records through the sentinel --- */

/*
 * records16_count_through_sentinel: count 16-byte records through the sentinel.
 *
 * Game: counts records until and including the first whose leading s16 is negative.
 * In: the records.
 * Out: the count.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s16 records16_count_through_sentinel(Records16CountThroughSentinelEntry* entries)
{
    s16 count = 0;

    for (;;) {
        if (entries->value < 0) {
            return (s16)(count + 1);
        }
        entries++;
        count++;
    }
}

/* --- 0x80036520: load a battle model by numeric id into a model reference --- */

/*
 * Departure from the decomp: the output model reference (BattleModelRef, battle_object.h) is
 * passed on to battle_model_reference_fill as a pointer, where the decomp carries it through an int
 * parameter, which would cut a host address to 32 bits. The parameter is now a
 * pointer; the callers (the group-3 command handlers and the effect units) already
 * pass one.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0010.
 *
 * Formats the model file name for id resource_id ("E%02d%03d%02d.MLD" or "M%c%03d.MLD",
 * battle_resource_id_format_name), picks "/BCHARA/" or "/BEFF/" from it (battle_resource_directory_prefix) and fills the
 * caller's 0x4C-byte model reference through battle_model_reference_fill in mode 1. Always returns
 * 1.
 */

/* Loads the model with numeric ID resource_id into the caller's output record
   reference_out: formats "E%02d%03d%02d.MLD"/"M%c%03d.MLD", picks "/BCHARA/" or
   "/BEFF/" and resolves it through battle_model_reference_fill. Always returns 1. */
int battle_model_reference_load_by_id(int resource_id, void* reference_out) {
    u8 stack_28[0x20];
    u8 stack_08[0x20];

    /* Retail no-op. */
    if (resource_id == 0) {
        resource_id = 0;
    }

    /* File name; ID 9999999 returns 0 and leaves stack_28 unwritten. */
    battle_resource_id_format_name(resource_id, stack_28);
    /* Directory chosen from the name. */
    battle_resource_directory_prefix(stack_08, stack_28);
    battle_model_reference_fill(stack_08, stack_28, reference_out, 0, 1);
    return 1;
}

/* --- 0x80036584: apply or clear an actor's record-word selection --- */

/*
 * Departure from the decomp: the battle actor is a task whose slot 0 (its battle object) is at host
 * +0x28, as the host header (task.h) has it, where the decomp reads retail +0x24. The
 * battle object keeps its state as a host pointer at +0x50 (retail +0x4C) and its
 * model reference in retail layout, so the handle word (+0x10) and the state's model
 * table word (+0x154) are guest addresses (battle_object.h). The handle is a host
 * registry node (BattleResourceNode, battle_resource.h), whose records pointer
 * (retail +0x2C) is at host +0x30.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * See the comment above the function.
 */

/* Applies (selection >= 0) or clears (selection == -1) an actor's record-word
   selection through ninja_records_copy_first_word and mirrors it in state flag 0x02000000. */
void battle_actor_apply_record_selection(void* owner, int selection) {
    u8* inner;
    u8* object;

    inner = (u8*)((SkiesTask*)owner)->slots[0];
    object = (u8*)BATTLE_OBJECT_STATE(inner);
    ninja_records_copy_first_word(
        ((BattleResourceNode*)HOST(((BattleObject*)inner)->ref.resource_node))->records_30,
        HOST(((BattleState*)object)->model),
        *(s16*)(inner + 0x14),
        selection);

    if ((s16)selection == -1) {
        *(u32*)(object + 0xEC) &= ~0x02000000U;
    } else {
        *(u32*)(object + 0xEC) |= 0x02000000U;
    }
}

/* --- 0x800365FC: returns the first null slot of the 14-entry table battle_character_tasks, or 14 when full (caller --- */

/* Returns the first null slot of the 14-entry table battle_character_tasks, or 14
   when full (caller: battle_command_call_chara_task). */
int battle_table_first_null_slot(void) {
    int i;

    for (i = 0; (signed char)i < 14; i++) {
        if (battle_character_tasks[i] == 0) {
            return i;
        }
    }

    return i;
}

/* --- 0x80036630: empty callback of commands 0x59 and 0x5A --- */

/* No-op +0x24 callback of script command records
   0x59 "ALL FADE OUT" and 0x5A "REVIVE STOP" in effect_commands_group3;
   no direct callers. */
/*
 * battle_command_callback_empty: empty callback of commands 0x59 and 0x5A.
 *
 * Game: the +0x24 callback of "ALL FADE OUT" and "REVIVE STOP" in effect_commands_group3; does nothing.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_command_callback_empty(void) {
}

/* --- 0x80036634: no-op +0x24 callback of script command record 0x58 "SYS CAMERA2" in effect_commands_group3 --- */

/* No-op +0x24 callback of script command record
   0x58 "SYS CAMERA2" in effect_commands_group3;
   no direct callers. */
void battle_command_sys_camera2_hook(void) {
}

/* --- 0x80036638: no-op +0x24 callback of script command record 0x57 "EXT CHARA" in effect_commands_group3 --- */

/* No-op +0x24 callback of script command record
   0x57 "EXT CHARA" in effect_commands_group3;
   no direct callers. */
void battle_command_ext_chara_hook(void) {
}

/* --- 0x8003663C: no-op +0x24 callback of script command record 0x56 "SCREEN EFF" in effect_commands_group3 --- */

/* No-op +0x24 callback of script command record
   0x56 "SCREEN EFF" in effect_commands_group3;
   no direct callers. */
void battle_command_screen_eff_hook(void) {
}

/* --- 0x80036640: no-op +0x24 callback of script command record 0x55 "PUL PACK" in effect_commands_group3 --- */

/* No-op +0x24 callback of script command record
   0x55 "PUL PACK" in effect_commands_group3;
   no direct callers. */
void battle_command_pul_pack_hook(void) {
}

/* --- 0x80036644: no-op +0x24 callback of script command record 0x54 "HIGH SHD" in effect_commands_group3 --- */

/* No-op +0x24 callback of script command record
   0x54 "HIGH SHD" in effect_commands_group3;
   no direct callers. */
void battle_command_high_shd_hook(void) {
}

/* --- 0x80036648: no-op +0x24 callback of script command record 0x53 "PUTMODEL-" in effect_commands_group3 --- */

/* No-op +0x24 callback of script command record
   0x53 "PUTMODEL-" in effect_commands_group3;
   no direct callers. */
void battle_command_putmodel_minus_hook(void) {
}

/* --- 0x8003664C: no-op +0x24 callback of script command record 0x52 "DUPLIMOTION" in effect_commands_group3 --- */

/* No-op +0x24 callback of script command record
   0x52 "DUPLIMOTION" in effect_commands_group3;
   no direct callers. */
void battle_command_duplimotion_hook(void) {
}

/* --- 0x80036650: no-op +0x24 callback of script command record 0x51 "STAGE LIGHT2" in effect_commands_group3 --- */

/* No-op +0x24 callback of script command record
   0x51 "STAGE LIGHT2" in effect_commands_group3;
   no direct callers. */
void battle_command_stage_light2_hook(void) {
}

/* --- 0x80036654: no-op +0x24 callback of script command record 0x4F "MAGIC HAICHI2" in effect_commands_group3 --- */

/* No-op +0x24 callback of script command record
   0x4F "MAGIC HAICHI2" in effect_commands_group3;
   no direct callers. */
void battle_command_magic_haichi2_hook(void) {
}

/* --- 0x80036658: no-op +0x24 callback of script command record 0x4E "MOTION LOAD" in effect_commands_group3 --- */

/* No-op +0x24 callback of script command record
   0x4E "MOTION LOAD" in effect_commands_group3;
   no direct callers. */
void battle_command_motion_load_hook(void) {
}

/* --- 0x8003665C: no-op +0x24 callback of script command record 0x4D "CREW WAZA" in effect_commands_group3 --- */

/* No-op +0x24 callback of script command record
   0x4D "CREW WAZA" in effect_commands_group3;
   no direct callers. */
void battle_command_crew_waza_hook(void) {
}

/* --- 0x80036660: no-op +0x24 callback of script command record 0x4C "PARTS SWITCH" in effect_commands_group3 --- */

/* No-op +0x24 callback of script command record
   0x4C "PARTS SWITCH" in effect_commands_group3;
   no direct callers. */
void battle_command_parts_switch_hook(void) {
}

/* --- 0x80036664: no-op +0x24 callback of script command record 0x4B "GATTAI HAICHI" in effect_commands_group3 --- */

/* No-op +0x24 callback of script command record
   0x4B "GATTAI HAICHI" in effect_commands_group3;
   no direct callers. */
void battle_command_gattai_haichi_hook(void) {
}

/* --- 0x80036668: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x4A ("UPSMOKE DX") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x4A
 * ("UPSMOKE DX"). No retail code found reads that slot. */
void battle_command_upsmoke_dx_hook(void) {
}

/* --- 0x8003666C: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x49 ("CALL CHARA") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x49
 * ("CALL CHARA"). No retail code found reads that slot. */
void battle_command_call_chara_hook(void) {
}

/* --- 0x80036670: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x47 ("CHARA UV") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x47
 * ("CHARA UV"). No retail code found reads that slot. */
void battle_command_chara_uv_hook(void) {
}

/* --- 0x80036674: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x46 ("SPARC MODEL") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x46
 * ("SPARC MODEL"). No retail code found reads that slot. */
void battle_command_sparc_model_hook(void) {
}

/* --- 0x80036678: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x45 ("MOTION BIND+") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x45
 * ("MOTION BIND+"). No retail code found reads that slot. */
void battle_command_motion_bind_plus_hook(void) {
}

/* --- 0x8003667C: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x44 ("ENVTEXFADE") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x44
 * ("ENVTEXFADE"). No retail code found reads that slot. */
void battle_command_envtexfade_hook(void) {
}

/* --- 0x80036680: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x43 ("TEXCOPYMODEL") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x43
 * ("TEXCOPYMODEL"). No retail code found reads that slot. */
void battle_command_texcopymodel_hook(void) {
}

/* --- 0x80036684: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x42 ("SCREEN BULLER") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x42
 * ("SCREEN BULLER"). No retail code found reads that slot. */
void battle_command_screen_buller_hook(void) {
}

/* --- 0x80036688: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x41 ("MLDLINK SET") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x41
 * ("MLDLINK SET"). No retail code found reads that slot. */
void battle_command_mldlink_set_hook(void) {
}

/* --- 0x8003668C: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x40 ("MOTION PAUSE2") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x40
 * ("MOTION PAUSE2"). No retail code found reads that slot. */
void battle_command_motion_pause2_hook(void) {
}

/* --- 0x80036690: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x3F ("MOTION BIND") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x3F
 * ("MOTION BIND"). No retail code found reads that slot. */
void battle_command_motion_bind_hook(void) {
}

/* --- 0x80036694: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x3E ("CAMERA EFFECT") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x3E
 * ("CAMERA EFFECT"). No retail code found reads that slot. */
void battle_command_camera_effect_hook(void) {
}

/* --- 0x80036698: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x3D ("TOKUSHUTAIKI") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x3D
 * ("TOKUSHUTAIKI"). No retail code found reads that slot. */
void battle_command_tokushutaiki_hook(void) {
}

/* --- 0x8003669C: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x3C ("DRAGONMOVE") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x3C
 * ("DRAGONMOVE"). No retail code found reads that slot. */
void battle_command_dragonmove_hook(void) {
}

/* --- 0x800366A0: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x3B ("STREAM SET") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x3B
 * ("STREAM SET"). No retail code found reads that slot. */
void battle_command_stream_set_hook(void) {
}

/* --- 0x800366A4: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x3A ("MAGIC HAICHI") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x3A
 * ("MAGIC HAICHI"). No retail code found reads that slot. */
void battle_command_magic_haichi_hook(void) {
}

/* --- 0x800366A8: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x39 ("TEXSCREENEX") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x39
 * ("TEXSCREENEX"). No retail code found reads that slot. */
void battle_command_texscreenex_hook(void) {
}

/* --- 0x800366AC: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x38 ("OFFSET MOVE") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x38
 * ("OFFSET MOVE"). No retail code found reads that slot. */
void battle_command_offset_move_hook(void) {
}

/* --- 0x800366B0: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x37 ("RANGE FADE") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x37
 * ("RANGE FADE"). No retail code found reads that slot. */
void battle_command_range_fade_hook(void) {
}

/* --- 0x800366B4: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x36 ("SE REQUEST") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x36
 * ("SE REQUEST"). No retail code found reads that slot. */
void battle_command_se_request_hook(void) {
}

/* --- 0x800366B8: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x35 ("DEBUG FRAME") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x35
 * ("DEBUG FRAME"). No retail code found reads that slot. */
void battle_command_debug_frame_hook(void) {
}

/* --- 0x800366BC: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x34 ("ZOOM SCREEN") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x34
 * ("ZOOM SCREEN"). No retail code found reads that slot. */
void battle_command_zoom_screen_hook(void) {
}

/* --- 0x800366C0: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x33 ("PARTICLE SPR") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x33
 * ("PARTICLE SPR"). No retail code found reads that slot. */
void battle_command_particle_spr_hook(void) {
}

/* --- 0x800366C4: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x32 ("EFFECT WAIT") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x32
 * ("EFFECT WAIT"). No retail code found reads that slot. */
void battle_command_effect_wait_hook(void) {
}

/* --- 0x800366C8: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x31 ("CONE COLISION") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x31
 * ("CONE COLISION"). No retail code found reads that slot. */
void battle_command_cone_colision_hook(void) {
}

/* --- 0x800366CC: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x30 ("SCREENSHOT") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x30
 * ("SCREENSHOT"). No retail code found reads that slot. */
void battle_command_screenshot_hook(void) {
}

/* --- 0x800366D0: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x2F ("UPSMOKE SP") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x2F
 * ("UPSMOKE SP"). No retail code found reads that slot. */
void battle_command_upsmoke_sp_hook(void) {
}

/* --- 0x800366D4: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x2E ("ICON CONTROLL") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x2E
 * ("ICON CONTROLL"). No retail code found reads that slot. */
void battle_command_icon_controll_hook(void) {
}

/* --- 0x800366D8: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x2D ("MODEL BIND") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x2D
 * ("MODEL BIND"). No retail code found reads that slot. */
void battle_command_model_bind_hook(void) {
}

/* --- 0x800366DC: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x2C ("CHARA PRESS") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x2C
 * ("CHARA PRESS"). No retail code found reads that slot. */
void battle_command_chara_press_hook(void) {
}

/* --- 0x800366E0: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x2B ("PAUSE RANGE") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x2B
 * ("PAUSE RANGE"). No retail code found reads that slot. */
void battle_command_pause_range_hook(void) {
}

/* --- 0x800366E4: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x1C ("THUNDER") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x1C
 * ("THUNDER"). No retail code found reads that slot. */
void battle_command_thunder_hook(void) {
}

/* --- 0x800366E8: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x1A ("SMOKE") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x1A
 * ("SMOKE"). No retail code found reads that slot. */
void battle_command_smoke_hook(void) {
}

/* --- 0x800366EC: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x6 ("PUTITEM") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x6
 * ("PUTITEM"). No retail code found reads that slot. */
void battle_command_putitem_hook(void) {
}

/* --- 0x800366F0: empty handler in the +0x24 slot of effect_commands_group3 command entry 0xA ("MOTION PAUSE") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0xA
 * ("MOTION PAUSE"). No retail code found reads that slot. */
void battle_command_motion_pause_hook(void) {
}

/* --- 0x800366F4: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x16 ("CHARA COLOR") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x16
 * ("CHARA COLOR"). No retail code found reads that slot. */
void battle_command_chara_color_hook(void) {
}

/* --- 0x800366F8: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x9 ("POLYBORD") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x9
 * ("POLYBORD"). No retail code found reads that slot. */
void battle_command_polybord_hook(void) {
}

/* --- 0x800366FC: empty handler in the +0x24 slot of effect_commands_group3 command entry 0xF ("STAGE FADE") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0xF
 * ("STAGE FADE"). No retail code found reads that slot. */
void battle_command_stage_fade_hook(void) {
}

/* --- 0x80036700: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x12 ("FADE MODEL") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x12
 * ("FADE MODEL"). No retail code found reads that slot. */
void battle_command_fade_model_hook(void) {
}

/* --- 0x80036704: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x14 ("TARGET SPR") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x14
 * ("TARGET SPR"). No retail code found reads that slot. */
void battle_command_target_spr_hook(void) {
}

/* --- 0x80036708: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x13 ("TARGET MODEL") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x13
 * ("TARGET MODEL"). No retail code found reads that slot. */
void battle_command_target_model_hook(void) {
}

/* --- 0x8003670C: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x5 ("PUTMODEL EX") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x5
 * ("PUTMODEL EX"). No retail code found reads that slot. */
void battle_command_putmodel_ex_hook(void) {
}

/* --- 0x80036710: empty handler in the +0x24 slot of effect_commands_group3 command entry 0xC ("MOVE MODEL") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0xC
 * ("MOVE MODEL"). No retail code found reads that slot. */
void battle_command_move_model_hook(void) {
}

/* --- 0x80036714: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x26 ("CHARA BREAK") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x26
 * ("CHARA BREAK"). No retail code found reads that slot. */
void battle_command_chara_break_hook(void) {
}

/* --- 0x80036718: empty handler in the +0x24 slot of effect_commands_group3 command entry 0x29 ("RANGEHIT") --- */

/* Empty handler in the +0x24 slot of effect_commands_group3 command entry 0x29
 * ("RANGEHIT"). No retail code found reads that slot. */
void battle_command_rangehit_hook(void) {
}

/* --- 0x8003671C: empty `+0x24` hook of command 0x30015 "FLAIREWING" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x30015 "FLAIREWING" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_flairewing_hook(void) {
}

/* --- 0x80036720: empty `+0x24` hook of command 0x30025 "DRAQMA HAND" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x30025 "DRAQMA HAND" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_draqma_hand_hook(void) {
}

/* --- 0x80036724: empty `+0x24` hook of command 0x3000D "HIT WEAPON" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x3000D "HIT WEAPON" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_hit_weapon_hook(void) {
}

/* --- 0x80036728: empty `+0x24` hook of command 0x30019 "PUTCOPYMODEL" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x30019 "PUTCOPYMODEL" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_putcopymodel_hook(void) {
}

/* --- 0x8003672C: empty `+0x24` hook of command 0x30017 "POLYWALL" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x30017 "POLYWALL" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_polywall_hook(void) {
}

/* --- 0x80036730: empty `+0x24` hook of command 0x3001B "TEXSCREEN" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x3001B "TEXSCREEN" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_texscreen_hook(void) {
}

/* --- 0x80036734: empty `+0x24` hook of command 0x3001D "POINT LIGHT" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x3001D "POINT LIGHT" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_point_light_hook(void) {
}

/* --- 0x80036738: empty `+0x24` hook of command 0x3001E "STAGE LIGHT" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x3001E "STAGE LIGHT" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_stage_light_hook(void) {
}

/* --- 0x8003673C: empty `+0x24` hook of command 0x3001F "MOTION CAMERA" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x3001F "MOTION CAMERA" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_motion_camera_hook(void) {
}

/* --- 0x80036740: empty `+0x24` hook of command 0x30028 "CHARASHADOW" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x30028 "CHARASHADOW" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_charashadow_hook(void) {
}

/* --- 0x80036744: empty `+0x24` hook of command 0x30003 "PUTMODEL" / "PUTMODEL SP" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x30003 "PUTMODEL" / "PUTMODEL SP" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_putmodel_hook(void) {
}

/* --- 0x80036748: empty `+0x24` hook of command 0x3000E "FACECHANGE" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x3000E "FACECHANGE" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_facechange_hook(void) {
}

/* --- 0x8003674C: empty `+0x24` hook of command 0x30024 "CALL EFFECT" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x30024 "CALL EFFECT" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_call_effect_hook(void) {
}

/* --- 0x80036750: empty `+0x24` hook of command 0x30023 "ALLHIT" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x30023 "ALLHIT" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_allhit_hook(void) {
}

/* --- 0x80036754: empty `+0x24` hook of command 0x3000B "COLISION BOX" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x3000B "COLISION BOX" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_colision_box_hook(void) {
}

/* --- 0x80036758: empty `+0x24` hook of command 0x30021 "RANBU HAICHI" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x30021 "RANBU HAICHI" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_ranbu_haichi_hook(void) {
}

/* --- 0x8003675C: empty `+0x24` hook of command 0x30020 "CHARA FADE" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x30020 "CHARA FADE" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_chara_fade_hook(void) {
}

/* --- 0x80036760: empty `+0x24` hook of command 0x30022 "STAGE COLOR" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x30022 "STAGE COLOR" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_stage_color_hook(void) {
}

/* --- 0x80036764: empty `+0x24` hook of command 0x30010 "WEAPON CONT" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x30010 "WEAPON CONT" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_weapon_cont_hook(void) {
}

/* --- 0x80036768: empty `+0x24` hook of command 0x30002 "SPARC" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x30002 "SPARC" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_sparc_hook(void) {
}

/* --- 0x8003676C: empty `+0x24` hook of command 0x30011 "UPCIRCLEEX" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x30011 "UPCIRCLEEX" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_upcircleex_hook(void) {
}

/* --- 0x80036770: empty `+0x24` hook of command 0x30001 "UPCIRCLE" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x30001 "UPCIRCLE" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_upcircle_hook(void) {
}

/* --- 0x80036774: empty `+0x24` hook of command 0x30008 "UPSMOKE EX" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x30008 "UPSMOKE EX" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_upsmoke_ex_hook(void) {
}

/* --- 0x80036778: empty `+0x24` hook of command 0x3002A "SYSTEM CAMERA" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x3002A "SYSTEM CAMERA" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_system_camera_hook(void) {
}

/* --- 0x8003677C: empty `+0x24` hook of command 0x30000 "UPSMOKE" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x30000 "UPSMOKE" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_upsmoke_hook(void) {
}

/* --- 0x80036780: empty `+0x24` hook of command 0x30018 "TEXCHANGE" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x30018 "TEXCHANGE" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_texchange_hook(void) {
}

/* --- 0x80036784: empty `+0x24` hook of command 0x30007 "DAMAGE SET" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x30007 "DAMAGE SET" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_damage_set_hook(void) {
}

/* --- 0x80036788: empty `+0x24` hook of command 0x30004 "SET COMMAND" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x30004 "SET COMMAND" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_set_command_hook(void) {
}

/* --- 0x8003678C: empty `+0x24` hook of command 0x30027 "SET PAUSE" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x30027 "SET PAUSE" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_set_pause_hook(void) {
}

/* --- 0x80036790: empty `+0x24` hook of command 0x30050 "SET PAUSE EX" in effect_commands_group3 --- */

/* Empty `+0x24` hook of command 0x30050 "SET PAUSE EX" in effect_commands_group3;
   the known table readers only use the `+0x28` handler. */
void battle_command_set_pause_ex_hook(void) {
}

/* --- 0x80036794: look up a keyed command handler --- */

/* 0x2C-byte command entry (effect_commands_group3, effect_commands_group5): index, group,
   32-byte command name at +0x04 and an unread hook at +0x24 (both in pad). */

/* Returns the +0x28 handler of the first entry whose packed key
   (field_02 << 16) | field_00 equals key, or 0 once an entry's field_00
   equals terminator. Caller: battle_command_dispatch_group5 (effect_commands_group5, terminator 0x13). */
/*
 * battle_command_table_find_handler: look up a keyed command handler.
 *
 * Game: walks 0x2C-byte entries for the packed key and returns the +0x28 handler, or null.
 * In: key, entries, terminator (16-bit).
 * Out: the handler.
 * Side effects: none.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
BattleCommandTableFindHandlerCallback battle_command_table_find_handler(u32 key, BattleCommandTableFindHandlerEntry* entries, int terminator_wide) { s16 terminator = (s16)terminator_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleCommandTableFindHandlerEntry* current;
    s16 first;
    int index;

    current = entries;
    index = 0;

    while (1) {
        first = current->field_00;
        if (terminator == first) {
            break;
        }

        if (key == (u32)((current->field_02 << 16) | first)) {
            return entries[(s16)index].callback_28;
        }

        current++;
        index++;
    }

    return 0;
}

/* --- 0x800367E8: dispatch a match entry to its group-3 command handler --- */

/*
 * Departure from the decomp: the match entry and the context task are host pointers, which
 * the decomp passes through int parameters (and its handler type) and would cut to
 * 32 bits; they are pointers here, as the callers battle_match_dispatch_entries and battle_match_dispatch_pair
 * declare them and as the handlers in effect_commands_group3 take them.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0010.
 *
 * Looks the key ((field_02 << 16) | field_00) up in effect_commands_group3 (ended by a
 * field_00 of 0x5B) and returns its handler's result for (entry, context), or 0
 * when no entry matches.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline BattleMatchDispatchGroup3HandlerCallback find_callback(u32 key, BattleMatchDispatchGroup3HandlerEntry *entries, int terminator_wide)
{
    s16 terminator = (s16)terminator_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 first;
    BattleMatchDispatchGroup3HandlerEntry *current;
    int index;

    current = entries;
    index = 0;

    while (1) {
        first = current->field_00;
        if (terminator == first) {
            break;
        }

        if (key == (u32)((current->field_02 << 16) | first)) {
            return entries[(s16)index].callback_28;
        }

        current++;
        index++;
    }

    return 0;
}

int battle_match_dispatch_group3_handler(u32 key, void *first, void *second)
{
    int result = 0;
    BattleMatchDispatchGroup3HandlerCallback callback;

    callback = find_callback(key, effect_commands_group3, 0x5B);
    if (callback != 0) {
        result = callback(first, second);
    }
    return result;
}

/* --- 0x80036880: group-5 command 0x12 "NOMDAMAGE(FP --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 8-byte payload keeps its retail layout and size,
 * as its callback battle_command_nomdamage_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_nomdamage_task
 * task through battle_task_node_create and gives it a zeroed 0x8-byte payload holding the actor
 * and values copied from the params. Returns 1, else 0. The null and alignment
 * checks only report through the empty debug_print_compiled_out.
 */

int battle_command_nomdamage_fp_start(Resource *resource, SkiesTask *context) {
    ResourceValue *resource_value = (ResourceValue *)HOST(resource->value_0C);

    if (battle_command_params_apply_to_actor(resource_value, ((ContextInner *)TASK_SLOT0(context))->value_4C) != 0) {
        Node *node = battle_task_node_create(battle_command_nomdamage_task);
        Payload *payload;

        arena_allocate_filled(&node->payload_24, 8, 0);
        payload = node->payload_24;
        payload->context_00 = GUEST(context);
        payload->value_04 = resource_value->value_00;
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80036914: group-5 command 0x0F "FP FADE(FP --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0x10-byte payload keeps its retail layout and
 * size, as its callback battle_command_fp_fade_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_fp_fade_task
 * task through battle_task_node_create_counted and gives it a zeroed 0x10-byte payload holding the
 * actor and the params. Returns 1, else 0.
 */

int battle_command_fp_fade_fp_start(Resource *resource,
                 SkiesTask *context)
{
    void *resource_value = HOST(resource->value_0C);

    if (battle_command_params_apply_to_actor(resource_value, ((ContextInner *)TASK_SLOT0(context))->value_4C) != 0) {
        BattleCommandFpFadeFpStartNode *node = battle_task_node_create_counted(battle_command_fp_fade_task);
        BattleCommandFpFadeFpStartPayload *payload;

        arena_allocate_filled(&node->payload_24, 0x10, 0);
        payload = node->payload_24;
        payload->context_00 = GUEST(context);
        payload->resource_04 = GUEST(resource_value);
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x800369A4: group-5 command 0x0D "INIT DIR(FP --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 8-byte payload keeps its retail layout and size,
 * as its callback battle_command_task_shared_countdown reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_task_shared_countdown
 * task through battle_task_node_create and gives it a zeroed 0x8-byte payload holding the actor
 * and values copied from the params. Returns 1, else 0. The null and alignment
 * checks only report through the empty debug_print_compiled_out.
 */

int battle_command_init_dir_fp_start(Resource *resource, SkiesTask *context) {
    ResourceValue *resource_value = (ResourceValue *)HOST(resource->value_0C);

    if (battle_command_params_apply_to_actor(resource_value, ((ContextInner *)TASK_SLOT0(context))->value_4C) != 0) {
        Node *node = battle_task_node_create(battle_command_task_shared_countdown);
        Payload *payload;

        arena_allocate_filled(&node->payload_24, 8, 0);
        payload = node->payload_24;
        payload->context_00 = GUEST(context);
        payload->value_04 = resource_value->value_00;
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80036A38: resource command MOT PLAY(FP) --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0x14-byte payload keeps its retail layout and
 * size, as its callback battle_cut_publish_mode_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_cut_publish_mode_task
 * task through battle_task_node_create and gives it a zeroed 0x14-byte payload holding the
 * actor and values copied from the params. Returns 1, else 0. The null and
 * alignment checks only report through the empty debug_print_compiled_out.
 */

/* Queues a compatible resource as a callback payload. */

/*
 * battle_command_mot_play_fp_start: battle resource command 0x0C "MOT PLAY(FP)": starts a motion-play task.
 *
 * Game: a battle character's resource script plays a motion through it (inferred from the
 *   command name and its battle_cut_publish_mode_task task; no run has been traced through it).
 * In: resource (its entry +0x0C holds the params' guest address), context (the actor context;
 *   its +0x24 record's +0x4C is checked by battle_command_params_apply_to_actor).
 * Out: 1 when the params apply to the context actor and the task was made, else 0.
 * Side effects: creates a battle_cut_publish_mode_task task (battle_task_node_create) with a zeroed 0x14-byte payload: the
 *   context's guest address and four halfwords copied from the params (+0x00, +0x10, +0x12,
 *   +0x14).
 * Confirmed: read from code. The payload keeps retail layout because battle_cut_publish_mode_task reads it so,
 *   which is why this override stays (PR #60; the development notes
 *   "The next families: few retire").
 */
int battle_command_mot_play_fp_start(Resource *resource, SkiesTask *context) {
    BattleCommandMotPlayFpStartResourceValue *resource_value = (BattleCommandMotPlayFpStartResourceValue *)HOST(resource->value_0C);

    if (battle_command_params_apply_to_actor(resource_value, ((ContextInner *)TASK_SLOT0(context))->value_4C) != 0) {
        BattleCommandMotPlayFpStartNode *node = battle_task_node_create(battle_cut_publish_mode_task);
        BattleCommandMotPlayFpStartPayload *payload;

        arena_allocate_filled(&node->payload_24, 0x14, 0);
        payload = node->payload_24;
        payload->context_00 = GUEST(context);
        payload->value_04 = resource_value->value_00;
        payload->value_06 = resource_value->value_10;
        payload->value_08 = resource_value->value_12;
        payload->value_0A = resource_value->value_14;
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80036AE4: group-5 command 0x0B "FP DAMAGE(FP --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0x14-byte payload keeps its retail layout and
 * size, as its callback battle_command_fp_damage_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_fp_damage_task
 * task through battle_task_node_create and gives it a zeroed 0x14-byte payload holding the
 * actor and values copied from the params. Returns 1, else 0. The null and
 * alignment checks only report through the empty debug_print_compiled_out.
 */

/* Queues a compatible resource as a callback payload. */

int battle_command_fp_damage_fp_start(Resource *resource, SkiesTask *context) {
    BattleCommandFpDamageFpStartResourceValue *resource_value = (BattleCommandFpDamageFpStartResourceValue *)HOST(resource->value_0C);

    if (battle_command_params_apply_to_actor(resource_value, ((ContextInner *)TASK_SLOT0(context))->value_4C) != 0) {
        BattleCommandFpDamageFpStartNode *node = battle_task_node_create(battle_command_fp_damage_task);
        BattleCommandFpDamageFpStartPayload *payload;

        arena_allocate_filled(&node->payload_24, 0x14, 0);
        payload = node->payload_24;
        payload->context_00 = GUEST(context);
        payload->value_0C = resource_value->value_00;
        payload->value_0E = resource_value->value_10;
        payload->value_10 = resource_value->value_12;
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80036B88: group-5 command 0x0A "FP WAIT(FP --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 8-byte payload keeps its retail layout and size,
 * as its callback battle_command_fp_wait_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_fp_wait_task
 * task through battle_task_node_create and gives it a zeroed 0x8-byte payload holding the actor
 * and values copied from the params. Returns 1, else 0. The null and alignment
 * checks only report through the empty debug_print_compiled_out.
 */

int battle_command_fp_wait_fp_start(Resource *resource, SkiesTask *context) {
    ResourceValue *resource_value = (ResourceValue *)HOST(resource->value_0C);

    if (battle_command_params_apply_to_actor(resource_value, ((ContextInner *)TASK_SLOT0(context))->value_4C) != 0) {
        Node *node = battle_task_node_create(battle_command_fp_wait_task);
        Payload *payload;

        arena_allocate_filled(&node->payload_24, 8, 0);
        payload = node->payload_24;
        payload->context_00 = GUEST(context);
        payload->value_04 = resource_value->value_00;
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80036C1C: group-5 command 0x09 "FP FLOAT(FP --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0x0C-byte payload keeps its retail layout and
 * size, as its callback battle_command_fp_float_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_fp_float_task
 * task through battle_task_node_create and gives it a zeroed 0x0C-byte payload holding the
 * actor and values copied from the params. Returns 1, else 0. The null and
 * alignment checks only report through the empty debug_print_compiled_out.
 */

int battle_command_fp_float_fp_start(Resource *resource, SkiesTask *context) {
    BattleCommandFpFloatFpStartResourceValue *resource_value = (BattleCommandFpFloatFpStartResourceValue *)HOST(resource->value_0C);

    if (battle_command_params_apply_to_actor(resource_value, ((ContextInner *)TASK_SLOT0(context))->value_4C) != 0) {
        BattleCommandFpFloatFpStartNode *node = battle_task_node_create(battle_command_fp_float_task);
        BattleCommandFpFloatFpStartPayload *payload;

        arena_allocate_filled(&node->payload_24, 0x0C, 0);
        payload = node->payload_24;
        payload->context_00 = GUEST(context);
        payload->value_08 = resource_value->value_10;
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80036CB0: group-5 command 0x08 "FP DROP(FP --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0x18-byte payload keeps its retail layout and
 * size, as its callback battle_cut_sweep_camera_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_cut_sweep_camera_task
 * task through battle_task_node_create and gives it a zeroed 0x18-byte payload holding the
 * actor and values copied from the params. Returns 1, else 0. The null and
 * alignment checks only report through the empty debug_print_compiled_out.
 */

/* Queues a compatible resource as a callback payload. */

int battle_command_fp_drop_fp_start(Resource *resource, SkiesTask *context) {
    BattleCommandMotPlayFpStartResourceValue *resource_value = (BattleCommandMotPlayFpStartResourceValue *)HOST(resource->value_0C);

    if (battle_command_params_apply_to_actor(resource_value, ((ContextInner *)TASK_SLOT0(context))->value_4C) != 0) {
        BattleCommandFpDropFpStartNode *node = battle_task_node_create(battle_cut_sweep_camera_task);
        BattleCommandFpDropFpStartPayload *payload;

        arena_allocate_filled(&node->payload_24, 0x18, 0);
        payload = node->payload_24;
        payload->context_00 = GUEST(context);
        payload->value_0C = resource_value->value_10;
        payload->value_0E = resource_value->value_12;
        payload->value_10 = resource_value->value_14;
        payload->value_12 = resource_value->value_00;
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80036D5C: group-5 command 0x07 "FP ATTACK(FP --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0xA4-byte payload keeps its retail layout and
 * size, as its callback battle_cut_carry_actor_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_cut_carry_actor_task
 * task through battle_task_node_create and gives it a zeroed 0xA4-byte payload holding the
 * actor and values copied from the params. Returns 1, else 0. The null and
 * alignment checks only report through the empty debug_print_compiled_out.
 */

/* Queues a compatible resource as a callback payload. */

int battle_command_fp_attack_fp_start(Resource *resource, SkiesTask *context) {
    BattleCommandFpAttackFpStartResourceValue *resource_value = (BattleCommandFpAttackFpStartResourceValue *)HOST(resource->value_0C);

    if (battle_command_params_apply_to_actor(resource_value, ((ContextInner *)TASK_SLOT0(context))->value_4C) != 0) {
        BattleCommandFpAttackFpStartNode *node = battle_task_node_create(battle_cut_carry_actor_task);
        BattleCommandFpAttackFpStartPayload *payload;

        arena_allocate_filled(&node->payload_24, 0xA4, 0);
        payload = node->payload_24;
        payload->context_00 = GUEST(context);
        payload->value_84 = resource_value->value_18;
        payload->value_82 = resource_value->value_16;
        payload->value_80 = resource_value->value_14;
        payload->value_74 = resource_value->value_10;
        payload->value_78 = resource_value->value_1C;
        payload->value_9E = resource_value->value_20;
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80036E18: group-5 command 0x06 "PUB ANG(FP --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0x98-byte payload keeps its retail layout and
 * size, as its callback battle_command_pub_ang_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_pub_ang_task
 * task through battle_task_node_create and gives it a zeroed 0x98-byte payload holding the
 * actor and values copied from the params. Returns 1, else 0. The null and
 * alignment checks only report through the empty debug_print_compiled_out.
 */

/* Queues a compatible resource as a callback payload. */

int battle_command_pub_ang_fp_start(Resource *resource, SkiesTask *context) {
    BattleCommandPubAngFpStartResourceValue *resource_value = (BattleCommandPubAngFpStartResourceValue *)HOST(resource->value_0C);

    if (battle_command_params_apply_to_actor(resource_value, ((ContextInner *)TASK_SLOT0(context))->value_4C) != 0) {
        BattleCommandPubAngFpStartNode *node = battle_task_node_create(battle_command_pub_ang_task);
        BattleCommandPubAngFpStartPayload *payload;

        arena_allocate_filled(&node->payload_24, 0x98, 0);
        payload = node->payload_24;
        payload->context_00 = GUEST(context);
        payload->value_24 = resource_value->value_24;
        payload->value_28 = resource_value->value_28;
        payload->value_2C = resource_value->value_2C;
        payload->value_80 = resource_value->value_00;
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80036EC4: group-5 command 0x05 "INIT POS(FP --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0x98-byte payload keeps its retail layout and
 * size, as its callback battle_command_init_pos_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_init_pos_task
 * task through battle_task_node_create and gives it a zeroed 0x98-byte payload holding the
 * actor and values copied from the params. Returns 1, else 0. The null and
 * alignment checks only report through the empty debug_print_compiled_out.
 */

/* Queues a compatible resource as a callback payload. */

int battle_command_init_pos_fp_start(Resource *resource, SkiesTask *context) {
    BattleCommandInitPosFpStartResourceValue *resource_value = (BattleCommandInitPosFpStartResourceValue *)HOST(resource->value_0C);

    if (battle_command_params_apply_to_actor(resource_value, ((ContextInner *)TASK_SLOT0(context))->value_4C) != 0) {
        BattleCommandInitPosFpStartNode *node = battle_task_node_create(battle_command_init_pos_task);
        BattleCommandInitPosFpStartPayload *payload;

        arena_allocate_filled(&node->payload_24, 0x98, 0);
        payload = node->payload_24;
        payload->context_00 = GUEST(context);
        payload->value_14 = resource_value->value_10;
        payload->value_18 = resource_value->value_14;
        payload->value_1C = resource_value->value_18;
        payload->value_80 = resource_value->value_00;
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80036F70: group-5 command 0x04 "SET ANG2(FP --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0x98-byte payload keeps its retail layout and
 * size, as its callback battle_command_set_ang2_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_set_ang2_task
 * task through battle_task_node_create and gives it a zeroed 0x98-byte payload holding the
 * actor and values copied from the params. Returns 1, else 0. The null and
 * alignment checks only report through the empty debug_print_compiled_out.
 */

/* Queues a compatible resource as a callback payload. */

int battle_command_set_ang2_fp_start(Resource *resource, SkiesTask *context) {
    BattleCommandSetAng2FpStartResourceValue *resource_value = (BattleCommandSetAng2FpStartResourceValue *)HOST(resource->value_0C);

    if (battle_command_params_apply_to_actor(resource_value, ((ContextInner *)TASK_SLOT0(context))->value_4C) != 0) {
        BattleCommandSetAng2FpStartNode *node = battle_task_node_create(battle_command_set_ang2_task);
        BattleCommandSetAng2FpStartPayload *payload;

        arena_allocate_filled(&node->payload_24, 0x98, 0);
        payload = node->payload_24;
        payload->context_00 = GUEST(context);
        payload->value_3C = resource_value->value_30;
        payload->value_40 = resource_value->value_34;
        payload->value_44 = resource_value->value_38;
        payload->value_80 = resource_value->value_00;
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003701C: group-5 command 0x03 "SET ANG1(FP --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0x98-byte payload keeps its retail layout and
 * size, as its callback battle_command_set_ang1_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_set_ang1_task
 * task through battle_task_node_create and gives it a zeroed 0x98-byte payload holding the
 * actor and values copied from the params. Returns 1, else 0. The null and
 * alignment checks only report through the empty debug_print_compiled_out.
 */

/* Queues a compatible resource as a callback payload. */

int battle_command_set_ang1_fp_start(Resource *resource, SkiesTask *context) {
    BattleCommandSetAng2FpStartResourceValue *resource_value = (BattleCommandSetAng2FpStartResourceValue *)HOST(resource->value_0C);

    if (battle_command_params_apply_to_actor(resource_value, ((ContextInner *)TASK_SLOT0(context))->value_4C) != 0) {
        BattleCommandSetAng2FpStartNode *node = battle_task_node_create(battle_command_set_ang1_task);
        BattleCommandSetAng2FpStartPayload *payload;

        arena_allocate_filled(&node->payload_24, 0x98, 0);
        payload = node->payload_24;
        payload->context_00 = GUEST(context);
        payload->value_3C = resource_value->value_30;
        payload->value_40 = resource_value->value_34;
        payload->value_44 = resource_value->value_38;
        payload->value_80 = resource_value->value_00;
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x800370C8: group-5 command 0x02 "BOUND(FP --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0x98-byte payload keeps its retail layout and size, as its callback
 * battle_command_bound_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_bound_task
 * task through battle_task_node_create and gives it a zeroed 0x98-byte payload holding the
 * actor and values copied from the params. Returns 1, else 0. The null and
 * alignment checks only report through the empty debug_print_compiled_out.
 */

/* Queues a compatible resource as a callback payload. */

int battle_command_bound_fp_start(Resource *resource, SkiesTask *context) {
    BattleCommandBoundFpStartResourceValue *resource_value = (BattleCommandBoundFpStartResourceValue *)HOST(resource->value_0C);

    if (battle_command_params_apply_to_actor(resource_value, ((ContextInner *)TASK_SLOT0(context))->value_4C) != 0) {
        BattleCommandBoundFpStartNode *node = battle_task_node_create(battle_command_bound_task);
        BattleCommandBoundFpStartPayload *payload;

        arena_allocate_filled(&node->payload_24, 0x98, 0);
        payload = node->payload_24;
        payload->context_00 = GUEST(context);
        payload->value_64 = resource_value->value_10;
        payload->value_68 = resource_value->value_14;
        payload->value_80 = resource_value->value_00;
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x8003716C: group-5 command 0x01 "SET POS(FP --- */

/*
 * Departure from the decomp: the command's params are the resource entry's
 * payload (entry +0x0C), a guest address in the retail 0x10-byte entry
 * (battle_resource.h). The task's 0x98-byte payload keeps its retail layout and
 * size, as its callback battle_command_set_pos_task reads it, so the pointers it holds are guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_set_pos_task
 * task through battle_task_node_create and gives it a zeroed 0x98-byte payload holding the
 * actor and values copied from the params. Returns 1, else 0. The null and
 * alignment checks only report through the empty debug_print_compiled_out.
 */

/* Queues a compatible resource as a callback payload. */

int battle_command_set_pos_fp_start(Resource *resource, SkiesTask *context) {
    BattleCommandSetPosFpStartResourceValue *resource_value = (BattleCommandSetPosFpStartResourceValue *)HOST(resource->value_0C);

    if (battle_command_params_apply_to_actor(resource_value, ((ContextInner *)TASK_SLOT0(context))->value_4C) != 0) {
        BattleCommandSetPosFpStartNode *node = battle_task_node_create(battle_command_set_pos_task);
        BattleCommandSetPosFpStartPayload *payload;

        arena_allocate_filled(&node->payload_24, 0x98, 0);
        payload = node->payload_24;
        payload->context_00 = GUEST(context);
        payload->value_08 = resource_value->value_10;
        payload->value_24 = resource_value->value_24;
        payload->value_3C = resource_value->value_30;
        payload->value_0C = resource_value->value_14;
        payload->value_28 = resource_value->value_28;
        payload->value_40 = resource_value->value_34;
        payload->value_10 = resource_value->value_18;
        payload->value_2C = resource_value->value_2C;
        payload->value_44 = resource_value->value_38;
        payload->value_20 = resource_value->value_1C;
        payload->value_80 = resource_value->value_00;
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x80037250: group-5 command 0x00 "(SAMPLE --- */

/*
 * Departure from the decomp: the command's params are the resource entry's payload
 * (entry +0x0C), a guest address in the retail 0x10-byte entry (battle_resource.h).
 * The task's 0x17C-byte payload keeps its retail layout and size, as its callback
 * battle_command_system_camera_task reads it, so the pointers it holds are guest addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the context actor (battle_command_params_apply_to_actor), creates a battle_command_system_camera_task
 * task through battle_task_node_create_counted and gives it a zeroed 0x17C-byte payload holding the
 * actor and the params. Returns 1, else 0.
 */

int battle_command_sample_start(Resource *resource,
                 SkiesTask *context)
{
    void *resource_value = HOST(resource->value_0C);

    if (battle_command_params_apply_to_actor(resource_value, ((ContextInner *)TASK_SLOT0(context))->value_4C) != 0) {
        BattleCommandSampleStartNode *node = battle_task_node_create_counted(battle_command_system_camera_task);
        BattleCameraBody *payload;

        arena_allocate_filled(&node->payload_24, 0x17C, 0);
        payload = node->payload_24;
        payload->action = GUEST(resource_value);
        payload->owner = GUEST(context);
    } else {
        return 0;
    }

    return 1;
}

/* --- 0x800372E0: empty `+0x24` hook of command 0x50012 "NOMDAMAGE(FP)" in effect_commands_group5 --- */

/* Empty `+0x24` hook of command 0x50012 "NOMDAMAGE(FP)" in effect_commands_group5;
   the known table readers only use the `+0x28` handler. */
void battle_command_nomdamage_fp_hook(void) {
}

/* --- 0x800372E4: empty `+0x24` hook of command 0x50011 "DIE PATTERN" in effect_commands_group5 --- */

/* Empty `+0x24` hook of command 0x50011 "DIE PATTERN" in effect_commands_group5;
   the known table readers only use the `+0x28` handler. */
void battle_command_die_pattern_hook(void) {
}

/* --- 0x800372E8: empty `+0x24` hook of command 0x50010 "PARTS BREAK" in effect_commands_group5 --- */

/* Empty `+0x24` hook of command 0x50010 "PARTS BREAK" in effect_commands_group5;
   the known table readers only use the `+0x28` handler. */
void battle_command_parts_break_hook(void) {
}

/* --- 0x800372EC: empty `+0x24` hook of command 0x5000F "FP FADE(FP)" in effect_commands_group5 --- */

/* Empty `+0x24` hook of command 0x5000F "FP FADE(FP)" in effect_commands_group5;
   the known table readers only use the `+0x28` handler. */
void battle_command_fp_fade_fp_hook(void) {
}

/* --- 0x800372F0: empty `+0x24` hook of command 0x5000E "MOVING FAR ATC" in effect_commands_group5 --- */

/* Empty `+0x24` hook of command 0x5000E "MOVING FAR ATC" in effect_commands_group5;
   the known table readers only use the `+0x28` handler. */
void battle_command_moving_far_atc_hook(void) {
}

/* --- 0x800372F4: empty `+0x24` hook of command 0x5000D "INIT DIR(FP)" in effect_commands_group5 --- */

/* Empty `+0x24` hook of command 0x5000D "INIT DIR(FP)" in effect_commands_group5;
   the known table readers only use the `+0x28` handler. */
void battle_command_init_dir_fp_hook(void) {
}

/* --- 0x800372F8: empty `+0x24` hook of command 0x5000C "MOT PLAY(FP)" in effect_commands_group5 --- */

/* Empty `+0x24` hook of command 0x5000C "MOT PLAY(FP)" in effect_commands_group5;
   the known table readers only use the `+0x28` handler. */
void battle_command_mot_play_fp_hook(void) {
}

/* --- 0x800372FC: empty `+0x24` hook of command 0x5000B "FP DAMAGE(FP)" in effect_commands_group5 --- */

/* Empty `+0x24` hook of command 0x5000B "FP DAMAGE(FP)" in effect_commands_group5;
   the known table readers only use the `+0x28` handler. */
void battle_command_fp_damage_fp_hook(void) {
}

/* --- 0x80037300: empty `+0x24` hook of command 0x5000A "FP WAIT(FP)" in effect_commands_group5 --- */

/* Empty `+0x24` hook of command 0x5000A "FP WAIT(FP)" in effect_commands_group5;
   the known table readers only use the `+0x28` handler. */
void battle_command_fp_wait_fp_hook(void) {
}

/* --- 0x80037304: empty `+0x24` hook of command 0x50009 "FP FLOAT(FP)" in effect_commands_group5 --- */

/* Empty `+0x24` hook of command 0x50009 "FP FLOAT(FP)" in effect_commands_group5;
   the known table readers only use the `+0x28` handler. */
void battle_command_fp_float_fp_hook(void) {
}

/* --- 0x80037308: empty `+0x24` hook of command 0x50008 "FP DROP(FP)" in effect_commands_group5 --- */

/* Empty `+0x24` hook of command 0x50008 "FP DROP(FP)" in effect_commands_group5;
   the known table readers only use the `+0x28` handler. */
void battle_command_fp_drop_fp_hook(void) {
}

/* --- 0x8003730C: empty `+0x24` hook of command 0x50007 "FP ATTACK(FP)" in effect_commands_group5 --- */

/* Empty `+0x24` hook of command 0x50007 "FP ATTACK(FP)" in effect_commands_group5;
   the known table readers only use the `+0x28` handler. */
void battle_command_fp_attack_fp_hook(void) {
}

/* --- 0x80037310: empty `+0x24` hook of command 0x50006 "PUB ANG(FP)" in effect_commands_group5 --- */

/* Empty `+0x24` hook of command 0x50006 "PUB ANG(FP)" in effect_commands_group5;
   the known table readers only use the `+0x28` handler. */
void battle_command_pub_ang_fp_hook(void) {
}

/* --- 0x80037314: empty `+0x24` hook of command 0x50005 "INIT POS(FP)" in effect_commands_group5 --- */

/* Empty `+0x24` hook of command 0x50005 "INIT POS(FP)" in effect_commands_group5;
   the known table readers only use the `+0x28` handler. */
void battle_command_init_pos_fp_hook(void) {
}

/* --- 0x80037318: empty +0x24 hook of effect_commands_group5 group-5 command 0x04 "SET ANG2(FP)" --- */

/* Empty +0x24 hook of effect_commands_group5 group-5 command 0x04 "SET ANG2(FP)". */
void battle_command_set_ang2_fp_hook(void) {
}

/* --- 0x8003731C: empty +0x24 hook of effect_commands_group5 group-5 command 0x03 "SET ANG1(FP)" --- */

/* Empty +0x24 hook of effect_commands_group5 group-5 command 0x03 "SET ANG1(FP)". */
void battle_command_set_ang1_fp_hook(void) {
}

/* --- 0x80037320: empty +0x24 hook of effect_commands_group5 group-5 command 0x02 "BOUND(FP)" --- */

/* Empty +0x24 hook of effect_commands_group5 group-5 command 0x02 "BOUND(FP)". */
void battle_command_bound_fp_hook(void) {
}

/* --- 0x80037324: empty +0x24 hook of effect_commands_group5 group-5 command 0x01 "SET POS(FP)" --- */

/* Empty +0x24 hook of effect_commands_group5 group-5 command 0x01 "SET POS(FP)". */
void battle_command_set_pos_fp_hook(void) {
}

/* --- 0x80037328: empty +0x24 hook of effect_commands_group5 group-5 command 0x00 "(SAMPLE)" --- */

/* Empty +0x24 hook of effect_commands_group5 group-5 command 0x00 "(SAMPLE)". */
void battle_command_sample_hook(void) {
}

/* --- 0x8003732C: dispatch a group-5 "(FP)" command --- */

#define DISPATCH_CASE(value)                                                   \
    case value: {                                                              \
        BattleCommandDispatchGroup5Callback callback = ((BattleCommandDispatchGroup5Callback (*)(u32, BattleCommandDispatchGroup5Entry *, int))battle_command_table_find_handler)(key, effect_commands_group5, 0x13);    \
        s32 callbackResult;                                                    \
        if (callback != 0) {                                                   \
            callbackResult = callback(entry, context);                             \
        } else {                                                               \
            callbackResult = 0;                                                \
        }                                                                      \
        result = callbackResult;                                               \
        break;                                                                 \
    }

/* 0x2C-byte table entry: id, group, char name[0x20] at +0x4, hook at +0x24. */

/* Retail keeps one copy of this body per case. */

/*
 * Fallback dispatcher for group-5 command keys 0x50000..0x50012: looks the key
 * up in effect_commands_group5 (terminator id 0x13) and calls the +0x28 handler with
 * (entry, context). Other keys return 0.
 */
/*
 * battle_command_dispatch_group5: dispatch a group-5 "(FP)" command.
 *
 * Game: the fallback dispatcher for keys 0x50000 to 0x50012 through effect_commands_group5.
 * In: key, entry, context.
 * Out: 0 when not handled.
 * Side effects: as the handler.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s32 battle_command_dispatch_group5(u32 key, void* entry, void* context) {
    s32 result = 0;

    switch (key) {
    DISPATCH_CASE(0x00050000)
    DISPATCH_CASE(0x00050001)
    DISPATCH_CASE(0x00050002)
    DISPATCH_CASE(0x00050003)
    DISPATCH_CASE(0x00050004)
    DISPATCH_CASE(0x00050005)
    DISPATCH_CASE(0x00050006)
    DISPATCH_CASE(0x00050007)
    DISPATCH_CASE(0x00050008)
    DISPATCH_CASE(0x00050009)
    DISPATCH_CASE(0x0005000A)
    DISPATCH_CASE(0x0005000B)
    DISPATCH_CASE(0x0005000C)
    DISPATCH_CASE(0x0005000D)
    DISPATCH_CASE(0x0005000E)
    DISPATCH_CASE(0x0005000F)
    DISPATCH_CASE(0x00050010)
    DISPATCH_CASE(0x00050011)
    DISPATCH_CASE(0x00050012)
    }

    return result;
}

/* --- 0x800377FC: allocate a command payload by key --- */

/*
 * Departure from the decomp: the entry
 * keeps its retail layout (battle_resource.h, BattleResourceEntry), so the payload is
 * allocated into a local and its guest address stored at +0xC; retail allocates
 * straight into the 4-byte slot, where a host pointer would overwrite the next entry's
 * id and kind.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Builds the key (kind << 16) | id from the entry's halfwords; for the keys
 * 0x50000..0x50012 (group 5) it allocates a cleared payload of that command's size
 * (arena_allocate_filled), stores it and the size (+0x08) and returns 1; any other key returns 0.
 */

s32 battle_command_allocate_payload_second(BattleCommandAllocatePayloadRecord* self) {
    u32 key = ((u32)self->field_02 << 16) | (u32)self->field_00;
    s32 size;
    void *payload;

    switch (key) {
    case 0x00050000:
        size = 0x24;
        break;
    case 0x00050001:
        size = 0x3C;
        break;
    case 0x00050002:
        size = 0x18;
        break;
    case 0x00050003:
        size = 0x3C;
        break;
    case 0x00050004:
        size = 0x3C;
        break;
    case 0x00050005:
        size = 0x3C;
        break;
    case 0x00050006:
        size = 0x3C;
        break;
    case 0x00050007:
        size = 0x24;
        break;
    case 0x00050008:
        size = 0x18;
        break;
    case 0x00050009:
        size = 0x14;
        break;
    case 0x0005000A:
        size = 0x10;
        break;
    case 0x0005000B:
        size = 0x14;
        break;
    case 0x0005000C:
        size = 0x18;
        break;
    case 0x0005000D:
        size = 0x10;
        break;
    case 0x0005000E:
        size = 0x24;
        break;
    case 0x0005000F:
        size = 0x18;
        break;
    case 0x00050010:
        size = 0x20;
        break;
    case 0x00050011:
        size = 0x20;
        break;
    case 0x00050012:
        size = 0x10;
        break;
    default:
        return 0;
    }

    ((int (*)(void **, int, u8))arena_allocate_filled)(&payload, size, 0);
    self->payload_0C = GUEST(payload);
    self->size_08 = size;
    return 1;
}

/* --- 0x80037918: start the battle field save/restore transition --- */

/*
 * Departure from the decomp: the transition task's payload is private to this unit and its
 * callback battle_field_transition_task (decision 0010), which keeps the host view {counter, timer,
 * owner task at host +0x08}: allocated at sizeof(BattleFieldTransitionStartPayload) (0x10) instead
 * of retail 0xC, which the 8-byte owner pointer at +0x08 overran. The battle
 * object's state is its host pointer at +0x50 and the task's slot 0 is at host
 * +0x28, where the decomp's views put them.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header); Decision 0010.
 *
 * Clears the transition flags when the actor's member has flag 0x400000. Otherwise,
 * for an actor in mode 0x18 at phases 0x24..0x3B, clears the flags, starts a
 * battle_field_transition_task task holding the actor, replaces the workspace snapshot battle_workspace_snapshot
 * (0x184 bytes, freed and reallocated) with the base record from battle_descriptor_registry_entry(0),
 * and saves every live actor's two blocks (+0x13C, +0x148) into it.
 */

/* Reloads every character's saved blocks from the new save image; inlined
 * here as in retail (the helper keeps the retail cursor/offset colouring and
 * the offset register copied from the loop index). */
static inline void restore_all(void)
{
    s16 i;
    BattleFieldTransitionStartInner *inner;

    for (i = 0; i < 12; i++) {
        if (((SkiesTask * *)&battle_character_tasks)[i] != 0) {
            inner = ((BattleFieldTransitionStartState *)TASK_SLOT0(((SkiesTask * *)&battle_character_tasks)[i]))->inner_4C;
            battle_vector_copy(inner->first_13C, battle_workspace_snapshot->first_64[i]);
            battle_vector_copy_words(inner->second_148, battle_workspace_snapshot->second_F4[i]);
        }
    }
}

/* Shared reset of the field-state word and its four high flags. */
static inline void clear_flags(void)
{
    battle_state.value_1C8 = 0;
    battle_state.command_flags &= ~0x80;
    battle_state.command_flags &= ~0x40;
    battle_state.command_flags &= ~0x20;
    battle_state.command_flags &= ~0x10;
}

void battle_field_transition_start(SkiesTask *object)
{
    BattleFieldTransitionStartInner *inner;
    BattleFieldTransitionStartTask *task;

    inner = ((BattleFieldTransitionStartState *)TASK_SLOT0(object))->inner_4C;
    if (battle_slot_status_bits(inner->kind_00, 0x400000) != 0) {
        clear_flags();
    } else if (inner->mode_06 == 0x18) {
        switch (inner->phase_08) {
        case 0x24:
        case 0x25:
        case 0x26:
        case 0x27:
        case 0x28:
        case 0x29:
        case 0x2A:
        case 0x2B:
        case 0x2C:
        case 0x2D:
        case 0x2E:
        case 0x2F:
        case 0x30:
        case 0x31:
        case 0x32:
        case 0x33:
        case 0x34:
        case 0x35:
        case 0x36:
        case 0x37:
        case 0x38:
        case 0x39:
        case 0x3A:
        case 0x3B:
            clear_flags();
            task = task_set_task(task_layer4, battle_field_transition_task);
            arena_allocate_filled(&task->payload_24, sizeof(BattleFieldTransitionStartPayload), 0);
            task->payload_24->owner_08 = object;
            if (battle_workspace_snapshot != 0) {
                arena_free_list0_clone(battle_workspace_snapshot);
            }
            arena_allocate_filled(&battle_workspace_snapshot, 0x184, 0);
            battle_workspace_snapshot->header_00 = *battle_descriptor_registry_entry(0);
            restore_all();
            break;
        }
    }
}

/* --- 0x80037AF0: run the battle field save/restore transition task --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout (battle_object.h),
 * so its +0x5C record (whose +0x04 count bounds the limit at +0x68) is a guest
 * address, where the decomp's view put a host pointer that moved the limit (+0x68).
 * The task's 0xC-byte payload is private to this unit and its creator battle_field_transition_start
 * (decision 0010) and keeps the host view, its owner a host pointer at +0x08.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Steps a state machine once per frame. After five frames it starts the transition
 * when controller 0 has flag 0x1000 or the frame count equals battle_state +0x1CA
 * (setting flag 0x80 of +0x1CC and saving the count), and gives up when the owner
 * can no longer act (battle_character_is_acting), flag 0x10 is set, or the limit (+0x68) exceeds
 * two thirds of the +0x5C record's count less one. It then fades out (fade_restart,
 * fade_start_to_black), sets the limit to the count less one and updates the gauge
 * (battle_gauge_request_snap, battle_gauge_step_animator), restores the battle slots (battle_slots_reset_from_snapshot) and fades in,
 * setting flags 0x40 and 0x20, and ends (clearing the flags) when the battle phase
 * or the owner allows. State 7 kills the task.
 */

/* Shared clear of the four low state flags. */
static inline void battle_field_transition_task_clear_flags(void)
{
    battle_state.command_flags &= ~0x80;
    battle_state.command_flags &= ~0x40;
    battle_state.command_flags &= ~0x20;
    battle_state.command_flags &= ~0x10;
}

void battle_field_transition_task(BattleFieldTransitionTaskTask *task)
{
    BattleFieldTransitionTaskPayload *payload;
    BattleFieldTransitionTaskActor *actor;

    payload = task->payload_24;
    actor = ((BattleFieldTransitionTaskState *)TASK_SLOT0(task->payload_24->owner_08))->actor_4C;
    switch (task->state_19) {
    case 0:
        if (payload->counter_00 >= 5) {
            task->state_19 = 1;
        }
        break;
    case 1:
        if ((pad_record_table[0]->pressed & 0x1000) || payload->counter_00 == battle_state.value_1CA) {
            battle_state.command_flags |= 0x80;
            battle_state.value_1C8 = payload->counter_00;
            task->state_19 = 2;
        } else if (battle_character_is_acting(actor->index_00, task->payload_24->owner_08) == 0 ||
                   (battle_state.command_flags & 0x10) ||
                   actor->limit_68 > 2.0f * (((f32)((BattleFieldTransitionTaskStats *)HOST(actor->stats_5C))->count_04 - 1.0f) / 3.0f)) {
            task->state_19 = 7;
        }
        break;
    case 2:
        if (battle_state.command_flags & 0x10) {
            battle_field_transition_task_clear_flags();
            battle_state.value_1C8 = 0;
            task->state_19 = 7;
        } else {
            task->state_19 = 3;
            fade_restart();
            fade_start_to_black(10.0f);
            screen_fading = 1;
            fade_level = 0.0f;
        }
        break;
    case 3:
        if (payload->timer_02 > 10) {
            if (screen_fading == 0) {
                payload->timer_02 = 0;
                task->state_19 = 4;
                battle_state.command_flags |= 0x40;
                actor->limit_68 = (f32)((BattleFieldTransitionTaskStats *)HOST(actor->stats_5C))->count_04 - 1.0f;
                battle_gauge_request_snap();
                switch (battle_frame_counter_phase()) {
                case 3:
                    battle_gauge_step_animator();
                    break;
                }
            }
        } else {
            payload->timer_02++;
        }
        break;
    case 4:
        if (payload->timer_02 > 3) {
            battle_slots_reset_from_snapshot();
            task->state_19 = 5;
            battle_camera_globals.flags |= 0x20000000;
            fade_start_from_black(20.0f);
            screen_fading = 1;
        } else {
            payload->timer_02++;
        }
        battle_draw_flat_rectangle(0, 0, 0x50, 4, 0xFF, 8.0f, -1.0f);
        break;
    case 5:
        if (screen_fading == 0) {
            fade_request_step_flag();
            battle_state.command_flags |= 0x20;
            task->state_19 = 6;
        }
        break;
    case 6:
        if (battle_resources_ready() != 0 && current_battle_phase != 4) {
            battle_camera_globals.flags &= ~0x20000000;
            if (battle_character_is_acting(actor->index_00, task->payload_24->owner_08) == 0 ||
                !(battle_state.command_flags & 0x80) || current_battle_phase == 3 || current_battle_phase == 7 ||
                current_battle_phase == 1) {
                task->state_19 = 7;
                battle_state.value_1C8 = 0;
                battle_field_transition_task_clear_flags();
            }
        }
        break;
    case 7:
        task->flags_18 |= 0x40;
        return;
    }
    payload->counter_00++;
}
