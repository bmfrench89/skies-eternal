/*
 * effect_object: effect objects: motions from a chunk list, Ninja tree lookups, effect polygons and the switch-linked objects.
 */

#include "guest.h"
#include "task.h"
#include "vec3f.h"
#include "live_camera.h"
#include "facing_hooks.h"
#include "field_actor.h"
#include "coloured_vertex.h"
#include "draw_input.h"
#include "render_params.h"
#include "look_hooks.h"

typedef signed int s32;

typedef unsigned int u32;
typedef unsigned char u8;
typedef float f32;
typedef int s32;
typedef unsigned short u16;
typedef signed short s16;
typedef signed char s8;
struct ActorHasScriptTargetRoot;

typedef struct EffectMotionStartOwner EffectMotionStartOwner;

typedef struct EffectMotionStartSelection {
    s32 count;
    GuestPtr entries[];
} EffectMotionStartSelection;

typedef struct EffectMotionStartEntry {
    u32 kind;
    u32 duration;
} EffectMotionStartEntry;

typedef SkiesTask effect_child_spawn_task;

typedef struct EffectChildSpawnPayload {
    char pad_000[0x14];
    s32 index_014;
    s32 count_018;
    char pad_01C[0x10];
    s32 copied_02C;
    s32 unk_030;
    s32 unk_034;
    char pad_038[0xE4 - 0x38];
    s32 copied_0E4;
    char pad_0E8[0x178 - 0xE8];
    u16 field_178;
    u16 field_17A;
    char pad_17C[0x1BC - 0x17C];
    s32 field_1BC;
    char pad_1C0[0x1C8 - 0x1C0];
    GuestPtr parent_1C8;
    char pad_1CC[0x1D8 - 0x1CC];
    s32 field_1D8;
    char pad_1DC[0x25C - 0x1DC];
    s32 field_25C;
    s32 field_260;
    s32 field_264;
    s32 field_268;
} EffectChildSpawnPayload;

typedef struct EffectChildSpawnContext {
    char pad_000[0x04];
    s32 field_004;
    char pad_008[0x38 - 0x08];
    GuestPtr field_038;
} EffectChildSpawnContext;

typedef union EffectObjectDrawContextPushWordFloat {
    f32 f;
    u32 u;
} EffectObjectDrawContextPushWordFloat;

typedef struct EffectObjectDrawContextPushPayload {
    EffectObjectDrawContextPushWordFloat value_1C;
    u32 word_20;
    u32 word_24;
    u32 word_28;
} EffectObjectDrawContextPushPayload;

typedef struct EffectObjectDrawContextPushArg {
    unsigned char pad_00[0x14];
    u32 mask_14;
    u32 flags_18;
    EffectObjectDrawContextPushPayload payload;
    u32 word_2C;
    u32 word_30;
    u32 word_34;
} EffectObjectDrawContextPushArg;

typedef struct EffectObjectDrawContextPushContext {
    u32 flags_00;
    u32 mask_04;
    u32 flags_08;
    EffectObjectDrawContextPushPayload payload;
    u32 word_1C;
    u32 word_20;
    u32 word_24;
} EffectObjectDrawContextPushContext;

typedef struct EffectObjectDrawOffsetResource {
    u32 pad_00;
    u32 count_04;
} EffectObjectDrawOffsetResource;

typedef struct EffectObjectDrawOffsetEntry {
    u32 value_00;
    u32 value_04;
    u32 value_08;
} EffectObjectDrawOffsetEntry;

typedef struct EffectObjectDrawOffsetPair {
    u32 entry;
    u32 resource;
} EffectObjectDrawOffsetPair;

typedef struct EffectObjectDrawOffsetPayload {
    char pad_000[0x1A0];
    u32 active_1A0;
} EffectObjectDrawOffsetPayload;

typedef struct EffectObjectDrawOffsetObject {
    char pad_000[0x1C];
    f32 field_01C;
    char pad_020[0x18];
    f32 vector_038[3];
    f32 vector_044[3];
    f32 vector_050[3];
    char pad_05C[0x88];
    u32 handle_0E4;
    GuestPtr resource_0E8;
    GuestPtr value_0EC;
    char pad_0F0[0x10];
    GuestPtr table_100;
    char pad_104[0x72];
    u16 flags_176;
    char pad_178[0x0C];
    s32 field_184;
    char pad_188[0x04];
    f32 frame_18C;
    f32 step_190;
    char pad_194[0x04];
    s32 done_198;
    char pad_19C[0x2C];
    GuestPtr context_1C8;
    char pad_1CC[0x0C];
    GuestPtr payload_1D8;
} EffectObjectDrawOffsetObject;

typedef struct EffectObjectDrawOffsetContextEntry {
    s32 value_00;
    char pad_04[0x0C];
    u32 value_10;
    char pad_14[0x04];
    u32 value_18;
} EffectObjectDrawOffsetContextEntry;

typedef struct EffectObjectDrawOffsetContext {
    char pad_00[0x10];
    GuestPtr entry_10;
} EffectObjectDrawOffsetContext;

typedef struct StateEntry {
    char pad_00[0x44];
    u32 field_44;
} StateEntry;

typedef struct EffectAttachRecordApplyPayload {
    char pad_000[0x178];
    s32 state_178;
    u32 value_17c;
    u32 value_180;
    f32 value_184;
    f32 value_188;
    f32 value_18c;
    s32 value_190;
    s32 value_194;
    s32 value_198;
} EffectAttachRecordApplyPayload;

typedef struct EffectAttachRecordApplyRecord {
    u32 value_00;
    u32 value_04;
    f32 value_08;
    f32 value_0c;
    f32 value_10;
    s32 value_14;
    s32 value_18;
    s32 value_1c;
} EffectAttachRecordApplyRecord;

typedef struct Resource {
    GuestPtr descriptor;
} Resource;

typedef struct NinjaTreeExtentNode {
    GuestPtr value_00;
    GuestPtr value_04;
    f32 value_08;
    f32 value_0c;
    f32 value_10;
    s32 value_14;
    s32 value_18;
    s32 value_1c;
    f32 value_20;
    f32 value_24;
    f32 value_28;
    GuestPtr child_2c;
    GuestPtr child_30;
} NinjaTreeExtentNode;

typedef void (*EffectParticlesRunCallback)(SkiesTask *);

typedef struct SlotList {
    void** slots;
    int count;
} SlotList;

typedef struct SlotListInsertSlotList {
    void **slots;
    s32 count;
} SlotListInsertSlotList;

typedef struct SlotListInsertResource {
    u8 pad_00[0x19];
    u8 status;
} SlotListInsertResource;

typedef struct SlotListAllocateList {
    void **slots;
    int count;
} SlotListAllocateList;

typedef struct EffectBlendModeApplyRecord {
    u8 pad_00[0x1C];
    s32 field_1C;
    s32 field_20;
} EffectBlendModeApplyRecord;

typedef struct NinjaTreeFindNthNode {
    u32 flags;
    u8 pad_04[0x4];
    f32 field_08;
    f32 field_0C;
    f32 field_10;
    u32 field_14;
    u32 field_18;
    u32 field_1C;
    f32 field_20;
    f32 field_24;
    f32 field_28;
    GuestPtr field_2C;
    GuestPtr field_30;
} NinjaTreeFindNthNode;

typedef struct NinjaTreeFindMarkerColourOwner {
    u8 pad_00[0x4];
    GuestPtr field_04;
} NinjaTreeFindMarkerColourOwner;

typedef struct NinjaTreeFindMarkerColourRecord {
    s16 type;
    u8 pad_02[0x2];
    u32 field_04;
    u32 field_08;
    u32 field_0C;
} NinjaTreeFindMarkerColourRecord;

typedef struct NinjaTreeFindMarkerColourNode {
    u32 flags;
    GuestPtr field_04;
    f32 field_08;
    f32 field_0C;
    f32 field_10;
    u32 field_14;
    u32 field_18;
    u32 field_1C;
    f32 field_20;
    f32 field_24;
    f32 field_28;
    GuestPtr field_2C;
    GuestPtr field_30;
} NinjaTreeFindMarkerColourNode;

typedef struct Node Node;

typedef struct Angles {
    s32 x, y, z;
} Angles;

typedef struct ModelRoot {
    u8 header[8];
} ModelRoot;

typedef struct Anim {
    GuestPtr tracks;
    u32 frames;
    u16 channels, flags;
} Anim;

typedef struct ResourceTable {
    u8 unknown[0x48];
    u32 field48, field4C;
} ResourceTable;

typedef struct ActorNodePoseSampleResource {
    u8 unknown[0x10];
    GuestPtr table;
} ActorNodePoseSampleResource;

typedef struct Object Object;
typedef struct Attachment {
    u8 unknown[0x18];
    u8 flags, kind;
    u8 gap[0xA];
    Object *object;
} Attachment;

typedef struct AttachmentHolder {
    u32 unknown;
    GuestPtr attachment;
} AttachmentHolder;

typedef struct Outputs {
    Vec3f *position;
    Angles *rotation;
    Vec3f *scale;
} Outputs;

typedef struct Object {
    u8 unknown_000[0x38];
    Vec3f position;
    Angles rotation;
    Vec3f scale;
    u8 unknown_05C[0xC];
    Angles offset_rotation;
    u8 unknown_074[0x40];
    Vec3f extra_position;
    Angles extra_rotation;
    u8 unknown_0CC[0x18];
    GuestPtr model;
    GuestPtr animation;
    u8 unknown_0EC[0x4];
    GuestPtr secondary_animation;
    u8 unknown_0F4[0x10];
    Vec3f local_position;
    Angles local_rotation;
    u8 unknown_11C[0xC];
    Vec3f offset_position;
    u8 unknown_134[0x38];
    s16 extra_transform;
    u8 unknown_16E[0x1E];
    float frame;
    u8 unknown_190[0xC];
    s32 disable_secondary;
    float secondary_frame;
    float blend;
    u8 unknown_1A8[0x20];
    GuestPtr resource;
    u8 unknown_1CC[0xC];
    GuestPtr attachment_holder;
    u8 unknown_1DC[0x30];
    Angles attachment_rotation;
    u8 unknown_218[0x34];
    Vec3f attachment_position;
    u8 unknown_258[0x8];
    GuestPtr attachment;
} Object;

typedef struct ActorNodePoseSampleAtState {
    Vec3f first_state;
    Angles second_state;
} ActorNodePoseSampleAtState;

typedef struct ActorNodePoseSampleAtObject {
    unsigned char pad_000[0x104];
    ActorNodePoseSampleAtState state;
    unsigned char pad_11c[0xAC];
    unsigned int resource_1c8 /* guest address: void * */;
} ActorNodePoseSampleAtObject;

typedef struct AttachedActorPoseObject AttachedActorPoseObject;
typedef struct AttachedActorPoseResource {
    u8 pad_00[0x18];
    u8 flags;
    u8 kind;
    u8 pad_1A[0xA];
    struct AttachedActorPoseObject *active;
} AttachedActorPoseResource;

typedef struct AttachedActorPoseLink {
    u32 field_00;
    GuestPtr resource;
    GuestPtr object;
} AttachedActorPoseLink;

typedef struct AttachedActorPoseName {
    u8 pad_00[0x24];
    char name[1];
} AttachedActorPoseName;

typedef struct AttachedActorPoseObject {
    u8 pad_000[0x38];
    Vec3f position;
    Angles rotation;
    u8 pad_050[0x64];
    Vec3f position_2;
    Angles rotation_2;
    u8 pad_0CC[0x1C];
    u32 cache_word;
    u8 pad_0EC[0x18];
    Vec3f state_position;
    Angles state_rotation;
    u8 pad_11C[0x50];
    s16 enabled;
    u8 pad_16E[0x1E];
    f32 cache_float;
    u8 pad_190[0x38];
    GuestPtr name_resource;
    u8 pad_1CC[0x0C];
    GuestPtr link;
} AttachedActorPoseObject;

typedef struct AttachedActorPoseChild {
    u8 pad_000[4];
    GuestPtr status;
    GuestPtr destination;
    u8 pad_00C[0x16C];
    s32 state;
    u32 resource_and_class;
    u32 mode;
    Vec3f position;
    Angles rotation;
} AttachedActorPoseChild;

typedef struct AttachedActorPoseCache {
    AttachedActorPoseResource *resource;
    AttachedActorPoseObject *object;
    u32 resource_id;
    u32 mode;
    Vec3f position;
    Angles rotation;
    f32 object_float;
    u32 object_word;
} AttachedActorPoseCache;

typedef struct EffectEmitterPoseResolveTriple {
    s32 value[3];
} EffectEmitterPoseResolveTriple;

typedef struct EffectEmitterPoseResolveRecord {
    u8 pad_00[0x38];
    EffectEmitterPoseResolveTriple position;
    EffectEmitterPoseResolveTriple rotation;
    EffectEmitterPoseResolveTriple output;
    u8 pad_5C[0x58];
    EffectEmitterPoseResolveTriple position_2;
    EffectEmitterPoseResolveTriple rotation_2;
    u8 pad_CC[0xA0];
    s16 enabled;
    u8 pad_16E[0x6A];
    unsigned int descriptor /* guest address: EffectEmitterPoseResolveDescriptor * */;
    u8 pad_1DC[0x30];
    EffectEmitterPoseResolveTriple transformed;
    u8 pad_218[0x34];
    EffectEmitterPoseResolveTriple source;
} EffectEmitterPoseResolveRecord;

typedef struct EffectEmitterPoseResolveDescriptor {
    u32 field_00;
    unsigned int field_04 /* guest address: EffectEmitterPoseResolveRecord * */;
    unsigned int field_08 /* guest address: EffectEmitterPoseResolveRecord * */;
} EffectEmitterPoseResolveDescriptor;

typedef struct EffectObjectResolvePlacementRecord {
    u8 pad_00[0x38];
    EffectEmitterPoseResolveTriple position;
    EffectEmitterPoseResolveTriple rotation;
    EffectEmitterPoseResolveTriple output;
    u8 pad_5C[0x58];
    EffectEmitterPoseResolveTriple position_2;
    EffectEmitterPoseResolveTriple rotation_2;
    u8 pad_CC[0xA0];
    s16 enabled;
    u8 pad_16E[0x6A];
    GuestPtr descriptor;
    u8 pad_1DC[0x30];
    EffectEmitterPoseResolveTriple transformed;
    u8 pad_218[0x34];
    EffectEmitterPoseResolveTriple source;
} EffectObjectResolvePlacementRecord;

typedef struct EffectObjectResolvePlacementDescriptor {
    u32 field_00;
    GuestPtr field_04;
    GuestPtr field_08;
} EffectObjectResolvePlacementDescriptor;

typedef f32 Matrix4x4[4][4];

typedef struct Vec6 {
    f32 value[6];
} Vec6;

typedef struct EffectParameterAddressList {
    u32 count;
    u32 values[];
} EffectParameterAddressList;

typedef struct EffectParameterAddressInner {
    char pad_0[0x10];
    unsigned int list /* guest address: EffectParameterAddressList * */;
} EffectParameterAddressInner;

typedef struct ObjectTextureListEntry {
    GuestPtr field_0;
    unsigned int field_4;
} ObjectTextureListEntry;

typedef struct ObjectTextureListChild {
    char pad_0[0x20];
    GuestPtr entry;
} ObjectTextureListChild;

typedef struct EffectQuadDrawFullscreenInput {
    f32 *positions;
    u8 *colors;
    s16 *rotations;
    s32 count;
} EffectQuadDrawFullscreenInput;

typedef struct EffectQuadDrawFullscreenEntry {
    f32 x_00;
    f32 y_04;
    u32 color_08;
} EffectQuadDrawFullscreenEntry;

typedef struct EffectQuadDrawFullscreenState {
    u8 pad_00[0x08];
    s16 index_08;
    u8 alpha_0A;
    u8 pad_0B;
    EffectQuadDrawFullscreenEntry entries_0C[4];
    s16 offset_x_3C;
    s16 offset_y_3E;
    void *texture_40;
} EffectQuadDrawFullscreenState;

typedef struct EffectQuadDrawProjectedGeometry {
    f32 *vertices;
    u8 *colors;
    s16 *rotations;
    s32 count;
} EffectQuadDrawProjectedGeometry;

typedef struct EffectQuadDrawProjectedState {
    u8 pad_00[0x08];
    s16 index_08;
    s16 x_0A;
    s16 y_0C;
    s16 z_0E;
    s16 w_10;
    u16 mode_12;
    s32 color_scale_14;
    s32 color_mode_18;
    u8 color_a_1c[4];
    u8 color_b_20[4];
    s16 offset_x_24;
    s16 offset_y_26;
    void *texture_28;
} EffectQuadDrawProjectedState;

typedef struct EffectQuadDrawInputResource {
    u8 pad_00[4];
    u32 count_04;
} EffectQuadDrawInputResource;

typedef struct EffectQuadDrawInputInput {
    f32 width_00;
    f32 height_04;
    s16 index_08;
    u8 pad_0a[2];
    s32 color_scale_0c;
    s32 color_type_10;
    u8 color_14[4];
    u8 pad_18[4];
    GuestPtr resource_1c;
} EffectQuadDrawInputInput;

typedef union EffectQuadDrawInputColor {
    u8 bytes[4];
    u32 word;
} EffectQuadDrawInputColor;

typedef struct EffectQuadDrawInputRecord {
    f32 x;
    f32 y;
    f32 z;
    f32 s;
    f32 t;
    u32 color;
} EffectQuadDrawInputRecord;

typedef struct EffectQuadDrawOffsetInput {
    f32 width_00;
    f32 height_04;
    s16 index_08;
    u16 mode_0a;
    s32 color_scale_0c;
    s32 color_type_10;
    u8 color_14[4];
    s16 offset_x_18;
    s16 offset_y_1a;
    GuestPtr resource_1c;
} EffectQuadDrawOffsetInput;

typedef struct EffectQuadDrawScrollingPair {
    s16 u;
    s16 v;
} EffectQuadDrawScrollingPair;

typedef struct AttachedChildStateCodeChild {
    u8 pad_00[0x19];
    u8 state_19;
} AttachedChildStateCodeChild;

typedef struct AttachedChildStateCodeState {
    u8 pad_00[4];
    unsigned int child_04 /* guest address: AttachedChildStateCodeChild * */;
} AttachedChildStateCodeState;

typedef struct AttachedChildStateCodeObject {
    u8 pad_00[0x1D8];
    unsigned int state_1D8 /* guest address: AttachedChildStateCodeState * */;
} AttachedChildStateCodeObject;

typedef struct ActorPoseCacheClearCache {
    void *resource;
    void *object;
    u32 resource_id;
    u32 mode;
    Vec3f position;
    Angles rotation;
    f32 object_float;
    u32 object_word;
} ActorPoseCacheClearCache;

typedef struct SwitchObjectsKillRestartShip SwitchObjectsKillRestartShip;
typedef struct SwitchObjectsKillRestartCallback {
    void (*call)(SwitchObjectsKillRestartShip *ship);
} SwitchObjectsKillRestartCallback;

typedef struct SwitchObjectsKillRestartState {
    u32 field_00;
    GuestPtr callback_04;
} SwitchObjectsKillRestartState;

typedef struct SwitchObjectsKillRestartResource {
    u8 pad_00[0x1D8];
    GuestPtr state_1D8;
    u8 pad_1DC[0x1F];
    u8 handled_1FB;
    u8 pad_1FC[0x70];
    u8 ready_26C;
} SwitchObjectsKillRestartResource;

typedef struct SwitchObjectsKillRestartShip {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    SwitchObjectsKillRestartResource *resource_24;
} SwitchObjectsKillRestartShip;

typedef struct SwitchObjectsKillRestartEntry {
    u32 resource_id;
    u32 route_id;
} SwitchObjectsKillRestartEntry;

typedef struct SwitchObjectsKillRestartList {
    s32 count;
    u32 state;
    SwitchObjectsKillRestartEntry entries[1];
} SwitchObjectsKillRestartList;

typedef struct SwitchObjectsKillRestartGroup {
    u8 pad_00[0x10];
    GuestPtr list_10;
} SwitchObjectsKillRestartGroup;

typedef struct SwitchObjectsKillRestartOwner {
    u8 pad_000[0x1C8];
    GuestPtr group_1C8;
    u8 pad_1CC[0x10];
    u32 route_base_1DC;
    u8 pad_1E0[0x1C];
    u16 current_1FC;
} SwitchObjectsKillRestartOwner;

typedef struct SwitchObjectsRestartOwner {
    u8 pad_000[0x1C8];
    GuestPtr group_1C8;
    u8 pad_1CC[0x10];
    u32 route_base_1DC;
    u8 pad_1E0[0x1C];
    s16 current_1FC;
} SwitchObjectsRestartOwner;

typedef struct SwitchObjectsAdvanceResource {
    u8 pad_00[0x1FA];
    u8 handled_1FA;
    u8 pad_1FB[0x71];
    u8 ready_26C;
} SwitchObjectsAdvanceResource;

typedef struct SwitchObjectsAdvanceShip {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    SwitchObjectsAdvanceResource *resource_24;
} SwitchObjectsAdvanceShip;

typedef struct SwitchObjectsAdvanceOwner {
    u8 pad_000[0x1C8];
    GuestPtr group_1C8;
    u8 pad_1CC[0x10];
    u32 route_base_1DC;
    u8 pad_1E0[0x1C];
    s16 current_1FC;
    s16 limit_1FE;
} SwitchObjectsAdvanceOwner;

typedef struct SyncSequenceTaskEntry {
    u32 offset;
    u32 index;
} SyncSequenceTaskEntry;

typedef struct SyncSequenceTaskList {
    s32 count;
    u32 value_04;
    SyncSequenceTaskEntry entries[1];
} SyncSequenceTaskList;

typedef struct SyncSequenceTaskGroup {
    u8 pad_00[0x04];
    u32 value_04;
    u8 pad_08[0x08];
    GuestPtr list_10;
} SyncSequenceTaskGroup;

typedef struct SyncSequenceTaskChild {
    u8 pad_000[0x1C8];
    GuestPtr group_1C8;
    GuestPtr resource_1CC;
    u8 pad_1D0[0x2C];
    s16 index_1FC;
    u16 limit_1FE;
    u8 pad_200[0x6C];
    u8 payload_26C;
} SyncSequenceTaskChild;

typedef struct SyncSequenceTaskObject {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    SyncSequenceTaskChild *child_24;
} SyncSequenceTaskObject;

typedef struct SyncSequenceTaskRecordPayload {
    s32 mode_00;
    s32 value_04;
} SyncSequenceTaskRecordPayload;

typedef struct SyncSequenceTaskRecord {
    u32 kind_00;
    u32 id_04;
    u32 packed_08;
    GuestPtr payload_0C;
} SyncSequenceTaskRecord;

typedef struct SyncSequenceTaskGlobal {
    s32 previous_route_id_00;
    s32 route_id_04;
    u8 route_letter_08;
    u8 pad_09[0xB];
} SyncSequenceTaskGlobal;

typedef struct SyncSequenceTaskTwinChild {
    u8 pad_000[0x1C8];
    GuestPtr group_1C8;
    u8 pad_1CC[0x30];
    s16 index_1FC;
    u16 limit_1FE;
    u8 pad_200[0x6C];
    u8 payload_26C;
} SyncSequenceTaskTwinChild;

typedef struct SyncSequenceTaskTwinObject {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    SyncSequenceTaskTwinChild *child_24;
} SyncSequenceTaskTwinObject;

typedef struct SyncSequenceDestroyObj {
    char pad0[0x19];
    unsigned char state;
} SyncSequenceDestroyObj;

typedef struct EffectActorTaskCreateList {
    s32 count_00;
    char pad_04[0x1C - 0x04];
    unsigned int field_1C;
    unsigned int field_20;
} EffectActorTaskCreateList;

typedef struct EffectActorTaskCreateTable {
    unsigned int count_00;
    s32 field_04;
    s32 field_08;
} EffectActorTaskCreateTable;

typedef struct EffectActorTaskCreateInput {
    char pad_00[0x04];
    s32 id_04;
    char pad_08[0x10 - 0x08];
    GuestPtr list_10;
    char pad_14[0x1C - 0x14];
    GuestPtr table_1C;
    char pad_20[0x38 - 0x20];
    GuestPtr task_38;
    char pad_3C[0x44 - 0x3C];
    f32 x_44;
    f32 y_48;
    f32 z_4C;
    f32 field_50;
    f32 field_54;
    f32 field_58;
    f32 field_5C;
    f32 field_60;
    f32 field_64;
} EffectActorTaskCreateInput;

typedef struct EffectActorTaskCreatePayload {
    u16 id_00;
    char pad_02[0x2C - 0x02];
    s32 mode_2C;
    s32 unk_30;
    s32 unk_34;
    f32 x_38;
    f32 y_3C;
    f32 z_40;
    s32 field_44;
    s32 field_48;
    s32 field_4C;
    f32 field_50;
    f32 field_54;
    f32 field_58;
    char pad_5C[0xE4 - 0x5C];
    GuestPtr field_E4;
    s32 table_0_E8;
    s32 table_1_EC;
    char pad_F0[0x100 - 0xF0];
    GuestPtr backref_100;
    char pad_104[0x16E - 0x104];
    u16 field_16E;
    char pad_170[0x178 - 0x170];
    u16 arg_178;
    u16 id_17A;
    char pad_17C[0x190 - 0x17C];
    f32 frame_190;
    char pad_194[0x1A8 - 0x194];
    f32 speed_1A8;
    char pad_1AC[0x1C8 - 0x1AC];
    GuestPtr input_1C8;
} EffectActorTaskCreatePayload;

typedef struct EffectActorTaskCreateTask {
    char pad_00[0x18];
    u8 flags_18;
    char pad_19[0x24 - 0x19];
    EffectActorTaskCreatePayload *payload_24;
} EffectActorTaskCreateTask;

typedef struct SyncSequenceTaskObjectView SyncSequenceTaskObjectView;

typedef struct EffectManagerCopyKey {
    u32 key;
    u32 index;
} EffectManagerCopyKey;

typedef struct EffectManagerCopyKeyList {
    s32 count;
    u32 value_04;
    EffectManagerCopyKey entries[1];
} EffectManagerCopyKeyList;

typedef struct EffectManagerCopyEntry {
    u8 pad_00[4];
    u32 id_04;
    u8 pad_08[0x08];
    GuestPtr list_10;
    u8 pad_14[0x10];
    char name_24[0x14];
    GuestPtr task_38;
    u8 pad_3C[0x2C];
} EffectManagerCopyEntry;

typedef struct EffectManagerCopyList {
    u32 count_00;
    GuestPtr entries_04;
    s32 pad_08;
    s32 pad_0C;
    s32 pad_10;
    EffectManagerCopyEntry first_14;
} EffectManagerCopyList;

typedef struct EffectManagerCopyState {
    u16 id_00;
    u8 pad_02[0x178];
    u16 id_17A;
    u8 pad_17C[0x4C];
    GuestPtr entry_1C8;
    GuestPtr block_1CC;
    u8 pad_1D0[0x0C];
    s32 id_shift_1DC;
    u8 pad_1E0[0x8C];
    u8 active_26C;
} EffectManagerCopyState;

typedef struct EffectManagerCopyTask {
    void *callback_00;
    u8 pad_04[0x20];
    EffectManagerCopyState *state_24;
} EffectManagerCopyTask;

_Static_assert(__builtin_offsetof(EffectChildSpawnPayload, copied_0E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(EffectChildSpawnPayload, field_1BC) == 0x1BC, "actor +0x1BC keeps its retail offset");
_Static_assert(__builtin_offsetof(EffectChildSpawnPayload, parent_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(EffectChildSpawnPayload, field_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(EffectChildSpawnPayload, field_268) == 0x268, "actor +0x268 keeps its retail offset");
_Static_assert(sizeof(EffectChildSpawnPayload) == 0x26C, "the view stops before +0x26C of the 0x270-byte payload");
_Static_assert(__builtin_offsetof(EffectChildSpawnContext, field_038) == 0x38, "the record's task slot is retail +0x38");
_Static_assert(__builtin_offsetof(EffectObjectDrawOffsetObject, handle_0E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(EffectObjectDrawOffsetObject, resource_0E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(EffectObjectDrawOffsetObject, value_0EC) == 0x0EC, "actor resource slot is retail +0xEC");
_Static_assert(__builtin_offsetof(EffectObjectDrawOffsetObject, table_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(EffectObjectDrawOffsetObject, flags_176) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(EffectObjectDrawOffsetObject, done_198) == 0x198, "actor +0x198 keeps its retail offset");
_Static_assert(__builtin_offsetof(EffectObjectDrawOffsetObject, context_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(EffectObjectDrawOffsetObject, payload_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(sizeof(EffectObjectDrawOffsetObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(EffectObjectDrawOffsetPayload, active_1A0) == 0x1A0, "script state +0x1A0 keeps its retail offset");
_Static_assert(sizeof(EffectObjectDrawOffsetPayload) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(sizeof(StateEntry) == 0x48, "the view steps by retail 0x48 bytes");
_Static_assert(sizeof(NinjaTreeExtentNode) == 0x34, "a Ninja object keeps its retail 0x34 bytes");
_Static_assert(sizeof(Anim) == 0xC, "animation chunk headers are 12 bytes");
_Static_assert(__builtin_offsetof(Attachment, object) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(AttachmentHolder, attachment) == 0x04, "script state task slot is retail +0x04");
_Static_assert(__builtin_offsetof(Object, model) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(Object, animation) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(Object, secondary_animation) == 0x0F0, "actor previous animation slot is retail +0xF0");
_Static_assert(__builtin_offsetof(Object, offset_position) == 0x128, "actor +0x128 keeps its retail offset");
_Static_assert(__builtin_offsetof(Object, blend) == 0x1A4, "actor +0x1A4 keeps its retail offset");
_Static_assert(__builtin_offsetof(Object, resource) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(Object, attachment_holder) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(Object, attachment_position) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(Object, attachment) == 0x260, "actor +0x260 slot is retail +0x260");
_Static_assert(sizeof(Object) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(AttachedActorPoseResource, active) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(AttachedActorPoseObject, cache_word) == 0x0E8, "actor +0xE8 keeps its retail offset");
_Static_assert(__builtin_offsetof(AttachedActorPoseObject, cache_float) == 0x18C, "actor +0x18C keeps its retail offset");
_Static_assert(__builtin_offsetof(AttachedActorPoseObject, name_resource) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(AttachedActorPoseObject, link) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(sizeof(AttachedActorPoseObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(AttachedActorPoseLink, object) == 0x08, "script state target is retail +0x08");
_Static_assert(__builtin_offsetof(AttachedActorPoseChild, destination) == 0x08, "script state target is retail +0x08");
_Static_assert(__builtin_offsetof(AttachedActorPoseChild, rotation) == 0x190, "script state +0x190 keeps its retail offset");
_Static_assert(sizeof(AttachedActorPoseChild) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(EffectObjectResolvePlacementRecord, enabled) == 0x16C, "actor +0x16C keeps its retail offset");
_Static_assert(__builtin_offsetof(EffectObjectResolvePlacementRecord, descriptor) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(EffectObjectResolvePlacementRecord, transformed) == 0x20C, "actor +0x20C keeps its retail offset");
_Static_assert(__builtin_offsetof(EffectObjectResolvePlacementRecord, source) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(sizeof(EffectObjectResolvePlacementRecord) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(EffectObjectResolvePlacementDescriptor, field_04) == 0x04, "script state task is retail +0x04");
_Static_assert(__builtin_offsetof(EffectObjectResolvePlacementDescriptor, field_08) == 0x08, "script state target is retail +0x08");
_Static_assert(__builtin_offsetof(SwitchObjectsKillRestartResource, state_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(SwitchObjectsKillRestartResource, handled_1FB) == 0x1FB, "actor +0x1FB keeps its retail offset");
_Static_assert(__builtin_offsetof(SwitchObjectsKillRestartResource, ready_26C) == 0x26C, "actor busy byte is retail +0x26C");
_Static_assert(sizeof(SwitchObjectsKillRestartResource) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SwitchObjectsKillRestartState, callback_04) == 0x04, "script state task is retail +0x04");
_Static_assert(__builtin_offsetof(SwitchObjectsKillRestartOwner, group_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(SwitchObjectsKillRestartOwner, route_base_1DC) == 0x1DC, "actor route base is retail +0x1DC");
_Static_assert(__builtin_offsetof(SwitchObjectsKillRestartOwner, current_1FC) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(sizeof(SwitchObjectsKillRestartOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SwitchObjectsKillRestartShip, state_19) == 0x19, "the task state stays at retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(SwitchObjectsKillRestartShip, resource_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(SwitchObjectsRestartOwner, group_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(SwitchObjectsRestartOwner, route_base_1DC) == 0x1DC, "actor route base is retail +0x1DC");
_Static_assert(__builtin_offsetof(SwitchObjectsRestartOwner, current_1FC) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(sizeof(SwitchObjectsRestartOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SwitchObjectsAdvanceResource, handled_1FA) == 0x1FA, "actor +0x1FA keeps its retail offset");
_Static_assert(__builtin_offsetof(SwitchObjectsAdvanceResource, ready_26C) == 0x26C, "actor busy byte is retail +0x26C");
_Static_assert(sizeof(SwitchObjectsAdvanceResource) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SwitchObjectsAdvanceOwner, group_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(SwitchObjectsAdvanceOwner, route_base_1DC) == 0x1DC, "actor route base is retail +0x1DC");
_Static_assert(__builtin_offsetof(SwitchObjectsAdvanceOwner, limit_1FE) == 0x1FE, "actor +0x1FE keeps its retail offset");
_Static_assert(sizeof(SwitchObjectsAdvanceOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SwitchObjectsAdvanceShip, state_19) == 0x19, "the task state stays at retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(SwitchObjectsAdvanceShip, resource_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(SyncSequenceTaskChild, group_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(SyncSequenceTaskChild, resource_1CC) == 0x1CC, "actor field file slot is retail +0x1CC");
_Static_assert(__builtin_offsetof(SyncSequenceTaskChild, index_1FC) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(__builtin_offsetof(SyncSequenceTaskChild, payload_26C) == 0x26C, "actor busy byte is retail +0x26C");
_Static_assert(sizeof(SyncSequenceTaskChild) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SyncSequenceTaskObject, flags_18) == 0x18, "the task flags stay at retail +0x18 (task.h)");
_Static_assert(__builtin_offsetof(SyncSequenceTaskObject, state_19) == 0x19, "the task state stays at retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(SyncSequenceTaskObject, child_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(sizeof(SyncSequenceTaskRecord) == 0x10, "a queue record is 0x10 bytes");
_Static_assert(__builtin_offsetof(SyncSequenceTaskTwinChild, group_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(SyncSequenceTaskTwinChild, index_1FC) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(__builtin_offsetof(SyncSequenceTaskTwinChild, payload_26C) == 0x26C, "actor busy byte is retail +0x26C");
_Static_assert(sizeof(SyncSequenceTaskTwinChild) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SyncSequenceTaskTwinObject, flags_18) == 0x18, "the task flags stay at retail +0x18 (task.h)");
_Static_assert(__builtin_offsetof(SyncSequenceTaskTwinObject, state_19) == 0x19, "the task state stays at retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(SyncSequenceTaskTwinObject, child_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(sizeof(EffectActorTaskCreateInput) == 0x68, "field records are 0x68 bytes");
_Static_assert(__builtin_offsetof(EffectActorTaskCreatePayload, field_E4) == 0xE4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(EffectActorTaskCreatePayload, table_0_E8) == 0xE8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(EffectActorTaskCreatePayload, backref_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(EffectActorTaskCreatePayload, id_17A) == 0x17A, "actor id is retail +0x17A");
_Static_assert(__builtin_offsetof(EffectActorTaskCreatePayload, speed_1A8) == 0x1A8, "actor +0x1A8 keeps its retail offset");
_Static_assert(__builtin_offsetof(EffectActorTaskCreatePayload, input_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(EffectActorTaskCreatePayload) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(EffectActorTaskCreateTask, flags_18) == 0x18, "the task flags stay at retail +0x18 (task.h)");
_Static_assert(__builtin_offsetof(EffectActorTaskCreateTask, payload_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(EffectManagerCopyEntry, name_24) == 0x24, "the record name is retail +0x24");
_Static_assert(__builtin_offsetof(EffectManagerCopyEntry, task_38) == 0x38, "the record task slot is retail +0x38");
_Static_assert(sizeof(EffectManagerCopyEntry) == 0x68, "field records are 0x68 bytes");
_Static_assert(__builtin_offsetof(EffectManagerCopyList, first_14) == 0x14, "the file header is 0x14 bytes");
_Static_assert(__builtin_offsetof(EffectManagerCopyState, id_17A) == 0x17A, "actor id is retail +0x17A");
_Static_assert(__builtin_offsetof(EffectManagerCopyState, entry_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(EffectManagerCopyState, block_1CC) == 0x1CC, "actor field file slot is retail +0x1CC");
_Static_assert(__builtin_offsetof(EffectManagerCopyState, id_shift_1DC) == 0x1DC, "actor route base is retail +0x1DC");
_Static_assert(__builtin_offsetof(EffectManagerCopyState, active_26C) == 0x26C, "actor busy byte is retail +0x26C");
_Static_assert(sizeof(EffectManagerCopyState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(EffectManagerCopyTask, state_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");

/* Sixteen floats (an identity matrix the drawers copy), then the names that follow
 * them in .rodata, which two functions reach from this label. */
extern const f32 actor_pose_constants[];
extern const f32 rotation_zyx_basis[];
extern const f32 rotation_yxz_basis[];
extern const u32 effect_placement_origin[];
extern const u32 effect_emitter_pose_origin[];
extern const Vec3f actor_node_pose_origin;
extern u8 marker_node_origin[];
extern u8 found_node_origin[];
extern char effect_child_spawn_message[];
extern u8 slot_list_allocate_message[];
extern f32 rotation_yxz_axes[];
extern f32 rotation_zyx_axes[6];
extern AttachedActorPoseCache actor_pose_cache;
extern u8 ninja_tree_rotation_matrix[];
extern u8 ninja_tree_node_matrix[];
extern EffectManagerCopyTask *effect_copy_child_tasks[];
extern LiveCamera live_camera;
extern SyncSequenceTaskGlobal party_route;
extern f32 *rotation_zyx_first_axis;
extern f32 *rotation_zyx_second_axis;
extern f32 *rotation_yxz_first_axis;
extern f32 *rotation_yxz_second_axis;
extern s32 actor_pose_cache_users;
extern u32 pose_sample_channels;
extern u32 ninja_tree_node_counter;
extern s32 pose_sample_rest_only;
extern NinjaTreeFindNthNode *ninja_tree_found_node;
extern u32 actor_model_class;
extern s32 pose_sample_add_attachment;
extern AttachedActorPoseObject *player_actor;
extern s32 object_draw_cull_off;
extern void *window_task_layer;
extern const char special_model_name_a[];
extern const char special_model_name_b[];
extern const char special_model_name_c[];
extern const char class6_model_name[];

extern int __cntlzw(u32 value);
extern double __fabs(double value);
extern void motion_sampler_next_node(void);
extern int motion_sampler_scale_channel(f32 *out, void *callback_index);
extern int motion_sampler_rotation_channel(u32 *out, void *callback_index);
extern int motion_sampler_position_channel(f32 *out, void *callback_index);
extern void motion_sampler_select(Anim *, float);
extern void battle_effect_quad_build(void *texture, s32 index, EffectQuadDrawFullscreenInput *input, s32 with_rotation, void *call_arg);
extern void *field_record_model_textures(void **out, EffectActorTaskCreateInput *input, s32 index);
extern SyncSequenceTaskRecord *field_record_find_lowest(s32 kind, u32 id);
extern void field_data_drop_node(void *resource);
extern void field_data_register_mode0(void *first, void *second, void *third);
extern AttachedActorPoseResource *field_index_spawned_object(u32 resource_id);
extern void script_actor_step(SyncSequenceTaskChild *child);
extern void actor_script_state_free(SyncSequenceTaskChild *child);
extern void actor_script_state_create(SyncSequenceTaskObject *object);
extern s32 actor_has_script_target(FieldActor *root);
extern s32 actor_poll_sync_record(SyncSequenceTaskChild *child);
extern void *model_chunk_vertex_data_offset(int token, u8 *base);
extern void draw_context_copy_current(EffectObjectDrawContextPushContext* context);
extern void draw_context_pop(s32 mode);
extern void draw_context_push(EffectObjectDrawContextPushContext* context);
extern NinjaTreeFindMarkerColourRecord *ninja_find_chunk_in_range(void *cursor, s32 minimum_wide, s32 maximum_wide);
extern void effect_draw_strip_or_loop(EffectQuadDrawProjectedGeometry *geometry, s32 count, u32 mode, s32 flags, void *texture, s32 index);
extern void effect_draw_polygon_2d(EffectQuadDrawFullscreenInput *input, s32 count, s32 has_texture, void *texture, s32 index, s32 flags, f32 value);
extern void effect_draw_textured_strip(void *resource, s32 index, EffectQuadDrawInputRecord *records, s32 count, s32 flag, void *flags);
extern f32 screen_depth_map_range(f32 value);
extern void debug_print_compiled_out(char *format, ...);
extern void viewport_unproject_point(f32 *out, f32 x, f32 y, f32 z);
extern void matrix_stack_pop(void *matrix);
extern void matrix_stack_push(const void *);
extern void *words_copy_block(u8 *destination, u8 *source, u32 count);
extern void arena_free_list0(void *);
extern void arena_free_list0_clone(void *allocation);
extern void *arena_allocate_counted_list0(unsigned int,unsigned int);
extern void *arena_allocate_list0(u32 size);
extern void model_draw_with_staged_command(int flags, u32 handle);
extern void model_draw_with_motions(s32 flags, u32 handle, f32 frame, void *resource, void *value);
extern u32 motion_sample_first_node(Anim *, Vec3f *, Angles *, Vec3f *, float);
extern void script_task_destruct(s32 index);
extern void direction_to_rotation();
extern effect_child_spawn_task *task_create_payload_after_parent(void *allocator, void *kind, s32 size);
extern void task_queue_by_priority(SkiesTask *node);
extern s32 fn_8025EF88(const char *name, const char *resource);
extern char *fn_8025F120(char *destination, const char *source);
extern double fn_802629B0(double y, double x);
extern double fn_802629F0(double base, double exponent);
extern void light_bank1_to_view_space(void);
extern void primitive_coloured_strip_3d(ColouredVertex *vertices, s32 count, s32 matrix_id);
extern void primitive_textured_strip_3d(EffectQuadDrawInputRecord *records, s32 count, s32 matrix_id);
extern void light_bank2_to_view_space(void);
extern f32 angle_cosine_16bit(s32 angle);
extern f32 angle_sine_16bit(s32 angle);
extern f32 math_signed_sqrt(double value);
extern void render_matrix_transform_point(void *matrix, Vec3f *input, Vec3f *output);
extern void render_matrix_transform_points();
extern void render_matrix_transform_directions();
extern void render_matrix_copy_current_out(void *destination);
extern s32 render_matrix_pop_several(s32 levels);
extern s32 render_matrix_push_copy(void *source);
extern void render_matrix_rotate_x(void *matrix, s32 angle);
extern void render_matrix_rotate_zyx(void *matrix, s32 x, s32 y, s32 z);
extern void render_matrix_rotate_y(void *matrix, s32 angle);
extern void render_matrix_rotate_z(void *matrix, s32 angle);
extern void render_matrix_rotate_yxz(s32 matrix, u32 x, u32 y, void *z);
extern void render_matrix_scale(void *matrix, f32 x, f32 y, f32 z);
extern float vector_length(Vec3f *vector);
extern void render_matrix_copy(s32 destination, void *source);
extern void render_matrix_translate(void *matrix, f32 x, f32 y, f32 z);
extern void render_matrix_set_identity(void *matrix);
extern void render_matrix_clear_translation(void *matrix);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void render_matrix_current_rotate_euler(void *vector, s32 mode);
extern void render_matrix_current_translate(void *vector);
extern void render_set_depth_test(s32 enabled, s32 mode, s32 update);
extern void render_texture_bind_current_list(s32 index);
extern s32 render_texture_select_list(void *texture);
extern void block_copy_bytes(void *destination, const void *source, u32 size);
extern s32 skies_intro_logo_quad(void *list, s32 index, f32 *corners);
extern void skies_intro_logo_quad_end(void);
extern unsigned skies_weather_glow(void); /* src/features/worldmap/weather.cpp */
extern int skies_widescreen_picture(int on);

void effect_motion_start(EffectMotionStartOwner *owner, s32 index, f32 value);
effect_child_spawn_task *effect_child_spawn(effect_child_spawn_task *owner, void *kind, int actor_id_wide, EffectChildSpawnContext *context);
void effect_object_draw_context_push(EffectObjectDrawContextPushArg* draw_record);
void effect_object_draw_offset(EffectObjectDrawOffsetObject *object, s32 index, u32 resource);
void effect_object_param_flags(FieldActor *object);
void effect_attach_record_apply(FieldActor *owner, EffectAttachRecordApplyRecord *record);
float chunk_model_extent(s32 axes, void *matrix, Resource *resource, Vec3f *scale);
f32 ninja_tree_extent(f32 best, void *owner, void *matrix, NinjaTreeExtentNode *node, void *vector);
f32 model_extent_scaled(void *owner, void *root, const Vec3f *scale);
u8 unit_float_to_alpha(f32 value);
f32 alpha_to_unit_float(int value_wide);
u8 negative_float_to_alpha(f32 value);
f32 byte_offset_from_255_scaled(int value_wide);
u8 *slot_list_find_finished(u8 ***root, int count);
void effect_particles_run(SkiesTask *first);
void effect_task_clear_callback(SkiesTask *task);
void slot_list_release_children(SlotList* list, int count);
void slot_list_free(SlotList* list, int count);
void slot_list_clear_slot(SlotList* list, int index);
s32 slot_list_insert(SlotListInsertSlotList *list, SlotListInsertResource *resource, s32 capacity);
void *slot_list_allocate(int count);
void effect_blend_mode_apply(EffectBlendModeApplyRecord *context, s32 mode, u8 *alpha);
NinjaTreeFindNthNode *ninja_tree_find_nth(NinjaTreeFindNthNode *node, void *motion, u32 target_index, void **transform_out);
NinjaTreeFindMarkerColourNode *ninja_tree_find_marker_colour(NinjaTreeFindMarkerColourNode *node, void *motion, u32 marker_color, void **transform_out);
Node *actor_node_pose_sample(Object *object, u32 mode, Vec3f *position_out, Angles *rotation_out);
void *actor_node_pose_sample_at(ActorNodePoseSampleAtObject *object, s32 mode, f32 *first, s32 first_mode, f32 *second, s32 *second_mode, u32 final_mode);
void attached_actor_pose(FieldActor *root);
f32 effect_progress_curve(s32 numerator, s32 denominator, u32 packed, f32 scale);
void effect_emitter_pose_resolve(EffectEmitterPoseResolveRecord *state, void *matrix);
void effect_object_resolve_placement(EffectObjectResolvePlacementRecord *state);
void *pair_table_second_word(void **base, int index);
void* pair_table_first_word(void* table, s32 index, s32 count);
void point_push_from_origin(Vec3f *point, Vec3f *origin, f32 distance);
void point_on_horizontal_circle(Vec3f *out, Vec3f *base, f32 scale, s32 angle);
void point_rotate_about_xz(Vec3f *out, Vec3f *base, s32 angle);
void matrix_rotation_angles_yxz(void *matrix, s32 rotation[3]);
void matrix_rotation_angles_zyx(void *matrix, s32 rotation[3]);
void camera_angles_copy_masked(void *unused, u32 *out, u32 flags);
void effect_rotation_from_points(Vec3f *from, Vec3f *to, u32 *out, int mode_wide, u32 mask);
void *effect_parameter_address(FieldActor *root, u32 index);
u32 effect_param_pairs_count(u8 *owner, u32 index);
void* object_texture_list(FieldActor* owner);
void effect_quad_draw_fullscreen(f32 depth, EffectQuadDrawFullscreenState *self, s32 triangle, s32 flags, s32 masked);
void effect_quad_draw_projected(f32 depth, EffectQuadDrawProjectedState *self, f32 *positions, s32 flags);
void effect_quad_draw_world(EffectQuadDrawProjectedState *self, void *positions, u32 draw, s32 blend_mode);
void effect_quad_draw_input(EffectQuadDrawInputInput *input, void *position, void *angles, void *draw_flags);
void effect_quad_draw_offset(EffectQuadDrawOffsetInput *input, void *position, void *angles);
void effect_quad_draw_scrolling(DrawInput *self, f32 *position, u32 *angles, void *angle_z, void *unused4, u32 draw_flags, s32 additive_flag);
void effect_sprite_draw_facing(RenderParams *self, f32 *position, void *angle_z, void *unused3, u32 draw_flags, s32 additive_flag);
int attached_child_state_code(AttachedChildStateCodeObject *object);
void actor_pose_cache_clear(void);
void switch_objects_kill_restart(SwitchObjectsKillRestartOwner *owner);
void switch_objects_restart(SwitchObjectsRestartOwner *owner);
s32 switch_objects_advance(SwitchObjectsAdvanceOwner *owner);
s32 switch_objects_advance_twin(SwitchObjectsAdvanceOwner *owner);
void sync_sequence_task(SyncSequenceTaskObject *object);
void sync_sequence_task_twin(SyncSequenceTaskTwinObject *object);
int sync_sequence_destroy(unsigned int id);
EffectActorTaskCreateTask *effect_actor_task_create(void *allocator, void *kind, int actor_id_wide, EffectActorTaskCreateInput *input);
EffectManagerCopyTask *effect_manager_copy(int source_wide, int target_wide);

/* --- 0x8009D6C0: start a motion from the context's chunk list --- */

/*
 * Departure from the decomp: the owner (a 0x270-byte actor payload, read by raw offsets) keeps its retail
 * layout, so its context record (+0x1C8, the field record's shape) and its animation
 * (+0xE8) slots hold guest addresses (guest.h); so do the record's +0x1C chunk list
 * and its items (model_data.h). The chosen item's guest address is stored as it is and
 * read back through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Selects entry `index` of the context's +0x1C list; when present clears the update
 * state (+0x198), stores the requested value (+0x190) and the entry (+0xE8), and
 * starts the countdown (+0x18C) at the entry's duration minus one when the value is
 * negative, else at 0. Without an entry clears +0xE8 and the requested value.
 */

static inline GuestPtr *selected_entry(EffectMotionStartOwner *owner) {
    return (GuestPtr *)((u8 *)owner + 0xE8);
}

static inline f32 *countdown(EffectMotionStartOwner *owner) {
    return (f32 *)((u8 *)owner + 0x18C);
}

static inline f32 *requested_value(EffectMotionStartOwner *owner) {
    return (f32 *)((u8 *)owner + 0x190);
}

static inline s32 *update_state(EffectMotionStartOwner *owner) {
    return (s32 *)((u8 *)owner + 0x198);
}

void effect_motion_start(EffectMotionStartOwner *owner, s32 index, f32 value) {
    void *context = HOST(*(GuestPtr *)((u8 *)owner + 0x1C8));
    EffectMotionStartSelection *selection =
        (EffectMotionStartSelection *)HOST(*(GuestPtr *)((u8 *)context + 0x1C));
    EffectMotionStartEntry *entry;

    if (selection->count > index) {
        entry = (EffectMotionStartEntry *)HOST(selection->entries[index]);
    } else {
        entry = 0;
    }

    if (entry != 0) {
        *update_state(owner) = 0;
        *requested_value(owner) = value;
        *selected_entry(owner) = GUEST(entry);

        if (0.0f > value) {
            *countdown(owner) =
                (f32)((EffectMotionStartEntry *)HOST(*selected_entry(owner)))->duration -
                1.0f;
        } else {
            *countdown(owner) = 0.0f;
        }
    } else {
        *selected_entry(owner) = 0;
        *requested_value(owner) = 0.0f;
    }
}

/* --- 0x8009D760: spawn a particle/effect child actor --- */

#define PAYLOAD(task) ((EffectChildSpawnPayload *)(task)->slots[0])

/*
 * Departure from the decomp: the
 * task header is the host SkiesTask (task.h), so retail's sibling link (+0x04) is
 * next_58, the child/back link (+0x0C) is link_10, slot 0 is at host +0x28 and the
 * embedded 0x270-byte payload starts at host +0x80 (SKIES_TASK_PAYLOAD), not where
 * the decomp's `payload_040` member puts it. The payload keeps its retail layout, so
 * its context record slot (+0x1C8) holds the context's guest address (guest.h), and
 * the context record (the field record's shape) gets the task's guest address in its
 * task slot (+0x38).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Allocates a 0x270-byte child task under `owner` (task_create_payload_after_parent), takes it out of the
 * scheduler list after the owner and links it as the owner's first child, then
 * initialises its payload from `context` and the owner's payload. The task is
 * dereferenced before the null test (retail).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/*
 * effect_child_spawn: spawns a particle or effect actor as a child task of an owner.
 *
 * Game: effects and particles, as children of an owner: one of the four functions that make a
 *   task with a 0x270-byte actor payload.
 * In: owner (the parent task), kind (the child's task function), actor_id_wide (narrowed on entry),
 *   context (the field record the child is made from; its +0x38 task slot gets the child).
 * Out: the new task.
 * Side effects: allocates the task (task_create_payload_after_parent, 0x270-byte payload at host +0x80), moves it
 *   from the scheduler list after the owner to the owner's first child, and initialises the
 *   payload from the context and the owner's payload. The task is dereferenced before its null
 *   test (retail).
 * Confirmed: read from code; docs/game/tasks-and-actors.md "Actors" and
 *   the development notes (its calls seed the actor solve, PR #59).
 */
effect_child_spawn_task *effect_child_spawn(effect_child_spawn_task *owner, void *kind, int actor_id_wide, EffectChildSpawnContext *context) {
    u16 actor_id = (u16)actor_id_wide; /* skies: narrowed on entry, as on PowerPC */
    effect_child_spawn_task *task;
    effect_child_spawn_task *prev;
    EffectChildSpawnPayload *payload;
    EffectChildSpawnPayload *owner_payload;
    s32 zero;

    task = task_create_payload_after_parent(owner, kind, 0x270);
    if (task == 0) {
        /* "Effect: Particle task make failed."; empty diagnostic, the task is
         * dereferenced below before the null test. */
        debug_print_compiled_out(effect_child_spawn_message);
    }

    task->flags |= 1;
    task->slots[0] = SKIES_TASK_PAYLOAD(task);

    if (task != 0) {
        /* Retail +0x04 (next_58) links siblings; +0x0C (link_10) is the first
         * child (in a parent) or the back link to the parent/previous sibling
         * (in a child). */
        owner->next = task->next;
        task->next = (effect_child_spawn_task *)owner->link;
        owner->link = task;
        task->link = owner;
        prev = task->next;
        if (prev != 0) {
            prev->link = task;
        }

        payload = PAYLOAD(task);
        payload->parent_1C8 = GUEST(context);
        if (context->field_038 == 0) {
            context->field_038 = GUEST(task);
        }

        zero = 0;
        payload->field_1D8 = zero;
        payload->field_268 = zero;
        payload->field_264 = zero;
        payload->field_260 = zero;
        payload->field_25C = zero;
        payload->index_014 = -1;
        payload->count_018 = zero;
        payload->unk_030 = 8;
        payload->unk_034 = 6;
        payload->field_178 = actor_id;
        payload->field_17A = context->field_004;
        payload->field_1BC = zero;

        owner_payload = PAYLOAD(owner);
        PAYLOAD(task)->copied_0E4 = owner_payload->copied_0E4;
        owner_payload = PAYLOAD(owner);
        PAYLOAD(task)->copied_02C = owner_payload->copied_02C;
    }

    return task;
}

/* --- 0x8009D88C: push the draw context of an effect object --- */

/*
 * effect_object_draw_context_push: push the draw context of an effect object.
 *
 * Game: copies the current context, sets its base flags to 0x820, flag 0x800 by whether the
 *   payload's float is nonzero, and takes the payload, mask, blend flags and three words from the
 *   record.
 * In: the record.
 * Out: none.
 * Side effects: pushes a draw context.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void effect_object_draw_context_push(EffectObjectDrawContextPushArg* draw_record) {
    EffectObjectDrawContextPushContext context;

    draw_context_copy_current(&context);

    if (object_draw_cull_off == 1) {
        context.flags_00 &= ~0x100;
    }

    /* Retail preserves these intermediate flag writes before replacing them. */
    context.flags_00 &= ~0x204;
    context.flags_00 = 0x820;

    if (draw_record->payload.value_1C.f == 0.0f) {
        context.flags_08 &= ~0x800;
    } else {
        context.flags_08 |= 0x800;
    }

    context.flags_00 &= ~0x400;

    context.payload = draw_record->payload;
    context.mask_04 &= draw_record->mask_14;
    context.flags_08 &= ~0x6000;
    context.flags_08 |= draw_record->flags_18;

    context.flags_00 &= ~0x40;

    context.word_1C = draw_record->word_30;
    context.word_20 = draw_record->word_34;
    context.word_24 = draw_record->word_2C;

    draw_context_push(&context);
}

/* --- 0x8009D994: draw an animated effect object with a texture offset --- */

#define RESOURCE(object) ((EffectObjectDrawOffsetResource *)HOST((object)->resource_0E8))

/*
 * Departure from the decomp: the object (a 0x270-byte actor payload) and its script state
 * (+0x1D8, 0x320 bytes) keep their retail layout, so the animation (+0xE8), secondary
 * motion (+0xEC), texture list (+0x100), context record (+0x1C8) and script state
 * (+0x1D8) slots hold guest addresses (guest.h), read through HOST(); so does the
 * record's parameter list (+0x10, model_data.h). model_draw_with_motions takes the animation and
 * secondary motion as pointers (as route_object_draw_animated passes them); the decomp passed the
 * +0xEC word as a u32. The texture list keeps its retail layout {entries, count}, so
 * the one-entry-offset list built on the stack for render_texture_select_list holds the entries'
 * guest address plus the offset.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * While the script keeps the object busy or it is hidden (+0x1C above the threshold),
 * only advances the frame. Otherwise selects texture entry `index`, builds the matrix
 * from position, rotation and scale, takes the draw mode from parameter word 6 (flags
 * 0x5000 when it has no high bits) and draws with its animation (model_draw_with_motions, then
 * advances and wraps the frame, setting done at the end) or without (model_draw_with_staged_command).
 */

static inline void advance_frame(EffectObjectDrawOffsetObject *object) {
    object->frame_18C += object->step_190;
    if (0.0f > object->step_190) {
        if (0.0f > object->frame_18C) {
            object->done_198 = 1;
            object->frame_18C =
                (f32)RESOURCE(object)->count_04 - 1.0f;
        }
    } else if (object->frame_18C >
               (f32)RESOURCE(object)->count_04 - 1.0f) {
        object->done_198 = 1;
        object->frame_18C = 0.0f;
    }
}

static inline void update_frame(EffectObjectDrawOffsetObject *object) {
    if (object->resource_0E8 != 0) {
        advance_frame(object);
    } else {
        object->done_198 = 1;
    }
}

void effect_object_draw_offset(EffectObjectDrawOffsetObject *object, s32 index, u32 resource) {
    /* render_texture_select_list keeps a pointer to it until the draw below; retail's frame holds it
       for the whole call, so it lives at function scope here. */
    EffectObjectDrawOffsetPair pair;
    EffectObjectDrawOffsetPayload *payload;
    EffectObjectDrawOffsetContextEntry *entry;
    s32 active;

    payload = (EffectObjectDrawOffsetPayload *)HOST(object->payload_1D8);
    if (payload != 0) {
        active = payload->active_1A0;
    } else {
        active = 1;
    }
    if (active == 0) {
        goto threshold;
    }
    if (object->field_184 == 0) {
        goto threshold;
    }
    goto update;

threshold:
    if (!(-1.0f >= object->field_01C)) {
        goto render;
    }

update:
    update_frame(object);
    return;

render:
    if (object->table_100 != 0) {
        pair.resource = resource;
        pair.entry = ((EffectObjectDrawOffsetEntry *)HOST(object->table_100))->value_00 + index * 12;
        render_texture_select_list(&pair);
    }
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    effect_object_draw_context_push(object);
    render_matrix_current_translate(object->vector_038);
    render_matrix_current_rotate_euler(object->vector_044, 1);
    ((void (*)(s32, f32, f32, f32))render_matrix_scale)(0, object->vector_050[0], object->vector_050[1],
                object->vector_050[2]);

    entry = (EffectObjectDrawOffsetContextEntry *)HOST(((struct EffectObjectDrawOffsetContext *)HOST(object->context_1C8))->entry_10);
    {
        s32 mode = entry->value_00;

        if (((mode > 5 ? entry->value_18 : 0) & ~0xFF) == 0) {
            object->flags_176 |= 0x5000;
        } else {
            object->flags_176 = (u16)(mode > 5 ? entry->value_18 : 0);
        }
    }

    if (object->resource_0E8 != 0) {
        model_draw_with_motions(object->flags_176, object->handle_0E4,
                    object->frame_18C, HOST(object->resource_0E8),
                    HOST(object->value_0EC));
        advance_frame(object);
    } else {
        model_draw_with_staged_command(object->flags_176, object->handle_0E4);
        object->done_198 = 1;
    }
    draw_context_pop(0);
    render_matrix_pop();
}

/* --- 0x8009DC58: effect object's parameter flags --- */

/*
 * Departure from the decomp: the
 * object (a 0x270-byte actor payload) keeps its retail layout, so its context record
 * slot (+0x1C8, the field record's shape) holds a guest address (guest.h), and so does
 * the record's parameter list (+0x10, model_data.h). The two parameter words tested at
 * +0x44 and +0x48 are u32 words, not pointers: the decomp's `void *` made the stride
 * of its 0x48-byte view 0x50 on the host, so the second test read +0x50.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Clears +0x23A, then sets bit 1 when parameter word 16 (+0x44) is nonzero and bit 4
 * when word 17 (+0x48) is nonzero.
 */

void effect_object_param_flags(FieldActor *object) {
    StateEntry *entry = (StateEntry *)HOST(((EffectObjectDrawOffsetContext *)HOST(object->input))->entry_10);

    object->flags_23A = 0;
    if (entry->field_44 != 0) {
        object->flags_23A |= 1;
        entry++;
    } else {
        entry++;
    }
    if (*(u32 *)entry != 0) {
        object->flags_23A |= 4;
    }
}

/* --- 0x8009DCA8: apply an effect's attach record --- */

/*
 * effect_attach_record_apply: apply an effect's attach record.
 *
 * Game: copies the record's eight words into the script link (+0x17C target id plus the owner's
 *   offset +0x1DC, then an offset and a rotation), sets the owner's +0x16C by whether the offset
 *   and rotation are nonzero, and marks the link (+0x178) to re-resolve when the target changed.
 * In: owner, record.
 * Out: none.
 * Side effects: writes the owner and its link.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void effect_attach_record_apply(FieldActor *owner, EffectAttachRecordApplyRecord *record) {
    u16 previous;
    EffectAttachRecordApplyPayload *payload;

    payload = ((EffectAttachRecordApplyPayload *)skies_host_address(owner->node_1D8));
    if (payload == 0) {
        return;
    }

    previous = payload->value_17c;
    owner->enabled_16C_u16 = 1;
    payload->value_17c = record->value_00 + owner->cleanup_gate;
    payload->value_180 = record->value_04;
    payload->value_184 = record->value_08;
    payload->value_188 = record->value_0c;
    payload->value_18c = record->value_10;
    payload->value_190 = record->value_14;
    payload->value_194 = record->value_18;
    payload->value_198 = record->value_1c;

    if (payload->value_184 == 0.0f && payload->value_188 == 0.0f &&
        payload->value_18c == 0.0f && payload->value_190 == 0 &&
        payload->value_194 == 0 && payload->value_198 == 0) {
        owner->enabled_16C_u16 = 0;
    } else {
        owner->enabled_16C_u16 = 1;
    }

    if (previous != payload->value_17c) {
        payload->state_178 = 1;
        return;
    }

    if (payload->state_178 == 3) {
        payload->value_17c |= 0xffff0000;
    } else {
        payload->state_178 = 1;
    }
}

/* --- 0x8009DDA8: largest extent of a chunk model's vertices --- */

/*
 * Departure from the decomp: the model (NJS_CNK_MODEL, model file data) keeps its retail layout, so
 * its vertex list word (+0x00) is a guest address (the POF0 relocation model_chunk_apply_pof0
 * stores it so), read through HOST(); the vertex chunk itself is in host order
 * (src/formats/model_data.c).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Transforms each vertex of the first chunk, scaled per axis on the axes `axes`
 * selects, and returns the largest length.
 */

float chunk_model_extent(s32 axes, void *matrix, Resource *resource, Vec3f *scale)
{
    Vec3f input, output;
    u32 *descriptor;
    u32 format;
    s16 count;
    float *cursor;
    s32 i;
    float best, length;

    render_matrix_set_identity(matrix);
    descriptor = (u32 *)HOST(resource->descriptor);
    best = 0.0f;
    if (descriptor == 0) {
        return best;
    }
    format = *descriptor++;
    count = (s16)(*descriptor++ >> 16);
    cursor = (float *)descriptor;
    for (i = 0; i < count; i++) {
        if (axes & 1) {
            input.x = cursor[0] * scale->x;
        } else {
            input.x = 0.0f;
        }
        if (axes & 2) {
            input.y = cursor[1] * scale->y;
        } else {
            input.y = 0.0f;
        }
        if (axes & 4) {
            input.z = cursor[2] * scale->z;
        } else {
            input.z = 0.0f;
        }
        cursor = model_chunk_vertex_data_offset(format, (u8 *)cursor);
        render_matrix_transform_point(matrix, &input, &output);
        length = vector_length(&output);
        if (length > best) {
            best = length;
        }
    }
    matrix_stack_pop(matrix);
    return best;
}

/* --- 0x8009DEF0: largest extent of a Ninja object tree along the chosen axes --- */

#define PROCESS_NODE(current) \
    do { \
        f32 value; \
        render_matrix_set_identity(matrix); \
        render_matrix_translate(matrix, (current)->value_08, (current)->value_0c, \
                    (current)->value_10); \
        render_matrix_rotate_zyx(matrix, (current)->value_14, (current)->value_18, \
                    (current)->value_1c); \
        render_matrix_scale(matrix, (current)->value_20, (current)->value_24, \
                    (current)->value_28); \
        if ((current)->value_04 != 0) { \
            value = ((f32 (*)(void *, void *, void *, void *))chunk_model_extent)(owner, matrix, HOST((current)->value_04), vector); \
            if (value > best) { \
                best = value; \
            } \
        } \
    } while (0)

/*
 * Departure from the decomp: the objects are model file data at their retail 0x34-byte layout,
 * so the model word (+0x04) and the child and sibling links (+0x2C, +0x30) hold guest
 * addresses (the POF0 relocation model_chunk_apply_pof0 stores them so), read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * For each object, two levels unrolled as retail does, builds its local matrix from
 * position, angles and scale and keeps the largest extent of its model's vertices
 * (chunk_model_extent); descends into children and siblings, popping the matrix between.
 */

f32 ninja_tree_extent(f32 best, void *owner, void *matrix,
                NinjaTreeExtentNode *node, void *vector) {
    NinjaTreeExtentNode *child_2c;
    NinjaTreeExtentNode *child_30;
    NinjaTreeExtentNode *child;

    PROCESS_NODE(node);

    child_2c = ((NinjaTreeExtentNode *)HOST(node->child_2c));
    if (child_2c != 0) {
        NinjaTreeExtentNode *right;

        PROCESS_NODE(child_2c);
        child = ((NinjaTreeExtentNode *)HOST(child_2c->child_2c));
        if (child != 0) {
            PROCESS_NODE(child);
            if (((NinjaTreeExtentNode *)HOST(child->child_2c)) != 0) {
                best = ninja_tree_extent(best, owner, matrix, ((NinjaTreeExtentNode *)HOST(child->child_2c)), vector);
            }
            matrix_stack_pop(matrix);
            if (((NinjaTreeExtentNode *)HOST(child->child_30)) != 0) {
                best = ninja_tree_extent(best, owner, matrix, ((NinjaTreeExtentNode *)HOST(child->child_30)), vector);
            }
        }

        matrix_stack_pop(matrix);

        right = ((NinjaTreeExtentNode *)HOST(child_2c->child_30));
        if (right != 0) {
            PROCESS_NODE(right);
            if (((NinjaTreeExtentNode *)HOST(right->child_2c)) != 0) {
                best = ninja_tree_extent(best, owner, matrix, ((NinjaTreeExtentNode *)HOST(right->child_2c)), vector);
            }
            matrix_stack_pop(matrix);
            if (((NinjaTreeExtentNode *)HOST(right->child_30)) != 0) {
                best = ninja_tree_extent(best, owner, matrix, ((NinjaTreeExtentNode *)HOST(right->child_30)), vector);
            }
        }

    }

    matrix_stack_pop(matrix);

    child_30 = ((NinjaTreeExtentNode *)HOST(node->child_30));
    if (child_30 != 0) {
        NinjaTreeExtentNode *right;

        PROCESS_NODE(child_30);
        child = ((NinjaTreeExtentNode *)HOST(child_30->child_2c));
        if (child != 0) {
            PROCESS_NODE(child);
            if (((NinjaTreeExtentNode *)HOST(child->child_2c)) != 0) {
                best = ninja_tree_extent(best, owner, matrix, ((NinjaTreeExtentNode *)HOST(child->child_2c)), vector);
            }
            matrix_stack_pop(matrix);
            if (((NinjaTreeExtentNode *)HOST(child->child_30)) != 0) {
                best = ninja_tree_extent(best, owner, matrix, ((NinjaTreeExtentNode *)HOST(child->child_30)), vector);
            }
        }

        matrix_stack_pop(matrix);

        right = ((NinjaTreeExtentNode *)HOST(child_30->child_30));
        if (right != 0) {
            PROCESS_NODE(right);
            if (((NinjaTreeExtentNode *)HOST(right->child_2c)) != 0) {
                best = ninja_tree_extent(best, owner, matrix, ((NinjaTreeExtentNode *)HOST(right->child_2c)), vector);
            }
            matrix_stack_pop(matrix);
            if (((NinjaTreeExtentNode *)HOST(right->child_30)) != 0) {
                best = ninja_tree_extent(best, owner, matrix, ((NinjaTreeExtentNode *)HOST(right->child_30)), vector);
            }
        }
    }

    return best;
}

/* --- 0x8009E3D0: extent of a model under a scale --- */

/*
 * model_extent_scaled: extent of a model under a scale.
 *
 * Game: pushes a scaled matrix and calls ninja_tree_extent.
 * In: owner, model, scale.
 * Out: the extent; 0 without a model.
 * Side effects: allocates and frees a matrix.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
f32 model_extent_scaled(void *owner, void *root, const Vec3f *scale) {
    void *matrix;
    f32 result;
    if (root == 0) {
        return 0.0f;
    }
    matrix = arena_allocate_counted_list0(1, 0x40);
    render_matrix_set_identity(matrix);
    matrix_stack_push(matrix);
    render_matrix_scale(matrix, scale->x, scale->y, scale->z);
    result = ninja_tree_extent(0.0f, owner, matrix, root, scale);
    matrix_stack_pop(0);
    if (matrix != 0) {
        arena_free_list0(matrix);
    }
    return result;
}

/* --- 0x8009E49C: convert a 0..1 float to an alpha byte --- */

/*
 * Whole-function asm in the decomp, written from its C reference: u8sat(v *
 * 255). Retail converts through the GQR2 u8 fast cast (psq_st/psq_l), which truncates
 * toward zero and saturates to 0..255 on a store and is exact on a load.
 * porting rules: "Assembly-owned replacement boundaries".
 */

static inline u8 u8sat(f32 value)
{
    if (!(value > 0.0f)) {
        return 0;
    }
    if (value >= 255.0f) {
        return 255;
    }
    return (u8)value;
}

u8 unit_float_to_alpha(f32 value)
{
    return u8sat(255.0f * value);
}

/* --- 0x8009E4B8: convert an alpha byte to a 0..1 float --- */

/*
 * Whole-function asm in the decomp, written from its C reference: (f32)b *
 * (1 / 255). Retail loads the byte through the GQR2 u8 fast cast (psq_l), an exact
 * conversion. porting rules: "Assembly-owned replacement boundaries" (see
 * the development notes).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

f32 alpha_to_unit_float(int value_wide)
{
    u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    return (f32)value * 0.003921569f;
}

/* --- 0x8009E4D4: convert a -1..0 float to an alpha byte --- */

/*
 * Whole-function asm in the decomp, written from its C reference: u8sat((1
 * + v) * 255). Retail converts through the GQR2 u8 fast cast (psq_st/psq_l), which
 * truncates toward zero and saturates to 0..255 on a store and is exact on a load.
 * porting rules: "Assembly-owned replacement boundaries".
 */

u8 negative_float_to_alpha(f32 value)
{
    return u8sat(255.0f * (1.0f + value));
}

/* --- 0x8009E4F8: a byte's distance below 255, scaled --- */

/*
 * byte_offset_from_255_scaled: a byte's distance below 255, scaled.
 *
 * Game: (value - 255) * lbl_80348D88.
 * In: the byte.
 * Out: the float.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
f32 byte_offset_from_255_scaled(int value_wide) { u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 offset = value - 255;

    return 0.003921569f * (f32)offset;
}

/* --- 0x8009E530: find a finished child in a slot list --- */

#pragma scheduling off
/* Returns the first child task in the slot list whose state (+0x19) is 3
 * (finished), so a spawner can reuse it; null when there is none. */
/*
 * slot_list_find_finished: find a finished child in a slot list.
 *
 * Game: the first child task whose state is 3, which a spawner can reuse.
 * In: list, count.
 * Out: the task, or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
u8 *slot_list_find_finished(u8 ***root, int count) {
    u8 **cursor;

    if (root == 0) {
        return 0;
    }

    cursor = *root;
    while (count > 0) {
        if (*cursor != 0) {
            if ((*cursor)[0x19] == 3) {
                return *cursor;
            }
        }
        cursor++;
        count--;
    }

    return 0;
}
#pragma scheduling reset

/* --- 0x8009E578: run an effect's particle tasks and free the finished ones --- */

extern void skies_frame_rate_born(const void *task);    /* src/features/graphics/frame_rate.c */
extern void *skies_frame_rate_child(void *child);

/*
 * Departure from the decomp: the particles are tasks, whose header is the host SkiesTask
 * (task.h), so the callback (retail +0x00), the next link (+0x04, host next_58) and
 * the link back to the previous particle or the parent (+0x0C, host link_10) are
 * host pointers at their host offsets; the kind byte (+0x1B) and the remaining-time
 * float (+0x20) keep their offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009.
 *
 * For each particle with a callback: one whose remaining time is below lbl_80348D70
 * is finished (task_queue_by_priority), any other runs its callback. A particle left without a
 * callback is unlinked (its previous particle, kind 0xFB, gets its next link; else
 * the parent gets it as first child; the next particle takes over the link back) and
 * freed (arena_free_list0_clone).
 */

void effect_particles_run(SkiesTask *first) {
    SkiesTask *node = first;

    while (node != 0) {
        EffectParticlesRunCallback callback = (EffectParticlesRunCallback)node->callback;
        SkiesTask *removed = node;

        if (callback != 0) {
            /* skies: --fps names each child apart (draw_names.h); one started again in place is another. */
            if (node->state == 6) {
                skies_frame_rate_born(node);
                SKIES_TASK_BORN(node); /* and the scene (task.h) */
            }
            if (node->priority < 0.0f) {
                task_queue_by_priority(node);
            } else {
                void *outer = skies_frame_rate_child(node);
                callback(node);
                skies_frame_rate_child(outer);
            }
        }
        node = node->next;
        if (removed->callback == 0) {
            SkiesTask *owner = (SkiesTask *)removed->link;

            if (owner->depth == 0xFB) {
                owner->next = node;
            } else {
                owner->link = node;
            }
            if (node != 0) {
                node->link = removed->link;
            }
            arena_free_list0_clone(removed);
        }
    }
}

/* --- 0x8009E630: clear a task's callback --- */

/*
 * Departure from the decomp: the header is the
 * host SkiesTask (task.h), whose callback is a host pointer; the decomp cleared only
 * the first 4 of its 8 bytes, which left the scheduler a half pointer to call.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009.
 *
 * The last step of the effect tasks' 0xFF cleanup.
 */

void effect_task_clear_callback(SkiesTask *task) {
    task->callback = 0;
}

/* --- 0x8009E63C: release the child tasks of a slot list --- */

/*
 * Departure from the decomp: the children are tasks, whose
 * header is the host SkiesTask (task.h): the callback (retail +0x00), the next link
 * (+0x04, host next_58) and the link back to the previous child or the parent (+0x0C,
 * host link_10) are host pointers at their host offsets, and the state (+0x19) and
 * kind (+0x1B) bytes keep theirs. The decomp's retail-offset view read the links at
 * the wrong places.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009.
 *
 * For each of the first `count` slots holding a child: sets its state to 0xFF and runs
 * its callback once, unlinks it (a previous child of kind 0xFB gets its next link,
 * else the parent gets it as first child; the next child takes over the link back),
 * frees it (arena_free_list0_clone) and clears the slot. Then resets the list's count.
 */

/* Releases every child task in the first `count` slots: runs its callback
 * once in state 0xFF, unlinks it, frees it and clears the slot; then resets
 * the list count. */
void slot_list_release_children(SlotList* list, int count) {
    int i = 0;
    SkiesTask** cursor;

    if (list != 0) {
        cursor = (SkiesTask**)list->slots;
        while (i < count) {
            if (*cursor != 0) {
                (*cursor)->state = 0xFF;
                ((void (*)(SkiesTask *))(*cursor)->callback)(*cursor);

                /* Previous node is a sibling particle (kind 0xFB): fix its next link;
                 * otherwise it is the parent: fix its first-child link. */
                if (((SkiesTask *)(*cursor)->link)->depth == 0xFB) {
                    ((SkiesTask *)(*cursor)->link)->next = (*cursor)->next;
                } else {
                    ((SkiesTask *)(*cursor)->link)->link = (*cursor)->next;
                }

                if ((*cursor)->next != 0) {
                    (*cursor)->next->link = (*cursor)->link;
                }

                arena_free_list0_clone(*cursor);
                *cursor = 0;
            }
            cursor++;
            i++;
        }
        list->count = 0;
    }
}

/* --- 0x8009E71C: release the child tasks of a slot list and free it --- */

/*
 * Departure from the decomp: the children are tasks, whose
 * header is the host SkiesTask (task.h): the callback (retail +0x00), the next link
 * (+0x04, host next_58) and the link back to the previous child or the parent (+0x0C,
 * host link_10) are host pointers at their host offsets, and the state (+0x19) and
 * kind (+0x1B) bytes keep theirs. The decomp's retail-offset view read the links at
 * the wrong places.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009.
 *
 * For each of the first `count` slots holding a child: sets its state to 0xFF and runs
 * its callback once, unlinks it (a previous child of kind 0xFB gets its next link,
 * else the parent gets it as first child; the next child takes over the link back),
 * frees it (arena_free_list0_clone) and clears the slot. Then frees the list (arena_free_list0).
 */

/* Same child release loop as slot_list_release_children, but frees the slot list itself
 * instead of resetting its count. */
void slot_list_free(SlotList* list, int count) {
    int i = 0;
    SkiesTask** cursor;

    if (list != 0) {
        cursor = (SkiesTask**)list->slots;
        while (i < count) {
            if (*cursor != 0) {
                (*cursor)->state = 0xFF;
                ((void (*)(SkiesTask *))(*cursor)->callback)(*cursor);

                /* Previous node is a sibling particle (kind 0xFB): fix its next link;
                 * otherwise it is the parent: fix its first-child link. */
                if (((SkiesTask *)(*cursor)->link)->depth == 0xFB) {
                    ((SkiesTask *)(*cursor)->link)->next = (*cursor)->next;
                } else {
                    ((SkiesTask *)(*cursor)->link)->link = (*cursor)->next;
                }

                if ((*cursor)->next != 0) {
                    (*cursor)->next->link = (*cursor)->link;
                }

                arena_free_list0_clone(*cursor);
                *cursor = 0;
            }
            cursor++;
            i++;
        }

        if (list != 0) {
            arena_free_list0(list);
        }
    }
}

/* --- 0x8009E804: clears slot `index` of a slot list and decrements its count --- */

/* Clears slot `index` of a slot list and decrements its count; negative
 * indices, a null list and empty slots are ignored. */
void slot_list_clear_slot(SlotList* list, int index) {
    void** slots;

    if (index < 0) {
        return;
    }
    if (list == 0) {
        return;
    }

    slots = list->slots;
    if (slots[index] == 0) {
        return;
    }

    slots[index] = 0;
    list->count--;
}

/* --- 0x8009E840: put a child in the first free slot of a list --- */

/*
 * slot_list_insert: put a child in the first free slot of a list.
 *
 * Game: stores the child and counts it; with no room sets the child's status to 0xFF.
 * In: list, child, capacity.
 * Out: the slot, or -1.
 * Side effects: writes the list.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 slot_list_insert(SlotListInsertSlotList *list, SlotListInsertResource *resource, s32 capacity)
{
    s32 i = 0;
    s32 result = -1;
    void **cursor;

    if (list == 0) {
        return -1;
    }

    cursor = list->slots;
    while (i < capacity) {
        if (*cursor == 0) {
            *cursor = resource;
            result = i;
            list->count++;
            break;
        }
        cursor++;
        i++;
    }

    if (result == -1) {
        resource->status = 0xFF;
    }
    return result;
}

/* --- 0x8009E8B0: allocate a slot list --- */

/*
 * Departure from the decomp: the list is a host
 * object, {void **slots; int count} followed by `count` slots, as every reader declares
 * it (slot_list_find_finished, slot_list_release_children, slot_list_free, slot_list_clear_slot, slot_list_insert, countdown_child_emitter_task),
 * so its header and slots take their host sizes; retail's `count * 4 + 8` bytes held
 * half the host slots.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Allocates the list from arena 1 and points its slots after the header; logs
 * slot_list_allocate_message when the allocation fails. Returns an uninitialised value when
 * `count <= 0`, as retail does.
 */

void *slot_list_allocate(int count) {
    u8 *block;

    if (count > 0) {
        block = arena_allocate_counted_list0(1, (unsigned int)(count * sizeof(void *) + sizeof(SlotListAllocateList)));
        if (block == 0) {
            /* "Effect: Particle table get failed."; empty diagnostic. */
            debug_print_compiled_out((const char *)slot_list_allocate_message);
        }
        *(u8 **)block = block + sizeof(SlotListAllocateList);
    }
    return block;
}

/* --- 0x8009E910: set a draw context's blend pair for an effect blend mode --- */

/* Sets the render-state record's +0x1C/+0x20 pair (draw_context_fill_defaults defaults
 * 8/6) for an effect blend mode and normalises the alpha byte. */
/*
 * effect_blend_mode_apply: set a draw context's blend pair for an effect blend mode.
 *
 * Game: mode 0 (and others) 8/6, 1 8/6 with the alpha byte kept (0 becomes 0x80), 2 8/10, 3 11/7;
 *   all but mode 1 force the alpha byte to 0xFF.
 * In: context, mode, alpha byte.
 * Out: none.
 * Side effects: writes the context and the byte.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void effect_blend_mode_apply(EffectBlendModeApplyRecord *context, s32 mode, u8 *alpha) {
    s32 first;
    u8 value;

    if (context == 0) {
        return;
    }
    if (alpha == 0) {
        return;
    }

    switch (mode) {
    case 0:
    default:
        first = 8;
        mode = 6;
        context->field_1C = first;
        context->field_20 = mode;
        *alpha = 0xFF;
        return;
    case 1:
        mode = 8;
        first = 6;
        context->field_1C = mode;
        context->field_20 = first;
        value = *alpha;
        if (value == 0) {
            *alpha = 0x80;
        /* Never true for a u8 value; retail keeps the test. */
        } else if (value > 0xFF) {
            *alpha = 0xFF;
        }
        return;
    case 2:
        first = 8;
        mode = 10;
        context->field_1C = first;
        context->field_20 = mode;
        *alpha = 0xFF;
        return;
    case 3:
        first = 11;
        mode = 7;
        context->field_1C = first;
        context->field_20 = mode;
        *alpha = 0xFF;
        return;
    }
}

/* --- 0x8009E9D8: find the n-th object of a Ninja tree and its world placement --- */

/*
 * Departure from the decomp: the objects are model file data at their retail 0x34-byte
 * layout, so the child and sibling links (+0x2C, +0x30) hold guest addresses (the
 * POF0 relocation model_chunk_apply_pof0 stores them so), read through HOST(); the caller's
 * output record holds host pointers, which the decomp passed through u32 words.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Pre-order, accumulating each object's transform (sampled from the current motion
 * when one is active, else its rest values) into ninja_tree_node_matrix and its rotation into
 * ninja_tree_rotation_matrix; the object numbered `target_index` (counter ninja_tree_node_counter) is recorded in
 * ninja_tree_found_node with its world position and rotation written through the record.
 */

/* Pre-order walk of a node hierarchy (first child +0x2C, next sibling +0x30)
 * that accumulates each node's transform in ninja_tree_node_matrix (full) and
 * ninja_tree_rotation_matrix (rotation only). The node whose pre-order number
 * (ninja_tree_node_counter) equals `target_index` is recorded with its world position and
 * rotation in transform_out[0]/transform_out[1]. */
NinjaTreeFindNthNode *ninja_tree_find_nth(NinjaTreeFindNthNode *node, void *motion, u32 target_index, void **transform_out) {
    f32 position[3];
    f32 angles[3];
    u32 words[3];

    if (node != 0) {
        /* Load each parent matrix as current and push it, so it can be restored
         * after the children are visited. */
        render_matrix_copy(0, ninja_tree_node_matrix);
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        render_matrix_copy(0, ninja_tree_rotation_matrix);
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();

        /* Animated: sample the tracks (mode bits in pose_sample_channels), falling back to
         * the node's rest values; static: apply rest values unless node flags
         * 1/2/4 suppress them. */
        if (pose_sample_rest_only == 0) {
            if (pose_sample_channels & 1) {
                if (motion_sampler_position_channel(position, motion) == 0) {
                    position[0] = node->field_08;
                    position[1] = node->field_0C;
                    position[2] = node->field_10;
                }
                render_matrix_translate(ninja_tree_node_matrix, position[0], position[1], position[2]);
            }

            if (pose_sample_channels & 2) {
                if (motion_sampler_rotation_channel(words, motion) == 0) {
                    words[0] = node->field_14;
                    words[1] = node->field_18;
                    words[2] = node->field_1C;
                }
                render_matrix_rotate_zyx(ninja_tree_node_matrix, words[0], words[1], words[2]);
            }

            if (pose_sample_channels & 4) {
                if (motion_sampler_scale_channel(angles, motion) == 0) {
                    angles[0] = node->field_20;
                    angles[1] = node->field_24;
                    angles[2] = node->field_28;
                }
                render_matrix_scale(ninja_tree_node_matrix, angles[0], angles[1], angles[2]);
            }

            if (pose_sample_channels & 2) {
                if (motion_sampler_rotation_channel(words, motion) == 0) {
                    words[0] = node->field_14;
                    words[1] = node->field_18;
                    words[2] = node->field_1C;
                }
                render_matrix_rotate_zyx(ninja_tree_rotation_matrix, words[0], words[1], words[2]);
            }
            motion_sampler_next_node();
        } else {
            if (!(node->flags & 1)) {
                render_matrix_translate(ninja_tree_node_matrix, node->field_08, node->field_0C, node->field_10);
            }
            if (!(node->flags & 2)) {
                render_matrix_rotate_zyx(ninja_tree_node_matrix, node->field_14, node->field_18, node->field_1C);
            }
            if (!(node->flags & 4)) {
                render_matrix_scale(ninja_tree_node_matrix, node->field_20, node->field_24, node->field_28);
            }
            if (!(node->flags & 2)) {
                render_matrix_rotate_zyx(ninja_tree_rotation_matrix, node->field_14, node->field_18, node->field_1C);
            }
        }

        if (ninja_tree_node_counter == target_index) {
            ninja_tree_found_node = node;
            render_matrix_transform_point(ninja_tree_node_matrix, found_node_origin, transform_out[0]);
            matrix_rotation_angles_zyx(ninja_tree_rotation_matrix, transform_out[1]);
        }

        ninja_tree_node_counter++;
        if (ninja_tree_found_node == 0 && node->field_2C != 0) {
            ninja_tree_found_node = ninja_tree_find_nth((NinjaTreeFindNthNode *)HOST(node->field_2C), motion, target_index, transform_out);
        }

        /* Pop and restore both parent matrices before visiting the next sibling. */
        render_matrix_pop();
        render_matrix_copy_current_out(ninja_tree_rotation_matrix);
        render_matrix_pop();
        render_matrix_copy_current_out(ninja_tree_node_matrix);

        if (ninja_tree_found_node == 0 && node->field_30 != 0) {
            ninja_tree_found_node = ninja_tree_find_nth((NinjaTreeFindNthNode *)HOST(node->field_30), motion, target_index, transform_out);
        }
    }

    return ninja_tree_found_node;
}

/* --- 0x8009ED04: find the Ninja object whose material carries a marker colour, and its world placement --- */

#define SWAP_U32(value) \
    ((((value) & 0xFF00FF00u) >> 8) | (((value) & 0x00FF00FFu) << 8))

/*
 * Departure from the decomp: the objects and models are
 * model file data at their retail layout, so the model word (+0x04), the model's
 * polygon list word (+0x04) and the child and sibling links (+0x2C, +0x30) hold
 * guest addresses (the POF0 relocation model_chunk_apply_pof0 stores them so), read through
 * HOST(); the caller's output record holds host pointers, which the decomp passed
 * through u32 words; the material word is recovered from the converter's 16-bit host
 * order (see SWAP_U32), as in ninja_tree_find_material_key.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Walks the tree as ninja_tree_find_nth does; the object whose first material chunk (types
 * 0x14..0x17) carries `marker_color` in the low 24 bits of its colour word is recorded in
 * ninja_tree_found_node, its world position and rotation (with its first child's local
 * transform applied) written through the record.
 */

/* Retail swaps the material word it reads big-endian, which gives the four bytes'
 * little-endian value. The model converter put the polygon list in host order as
 * 16-bit units (model_data.c), so a native read gives the bytes as b2 b3 b0 b1;
 * swapping the bytes within each half gives retail's b3 b2 b1 b0. */

/* Colour-keyed version of ninja_tree_find_nth: finds the hierarchy node whose owner
 * record (opcode 0x14..0x17) carries the 24-bit marker colour `marker_color`
 * (0xFF0000/0xFF00/0xFF from actor_node_pose_sample) and outputs its world position and
 * rotation, including its first child's local transform. */
NinjaTreeFindMarkerColourNode *ninja_tree_find_marker_colour(NinjaTreeFindMarkerColourNode *node, void *motion, u32 marker_color, void **transform_out) {
    f32 position[3];
    u32 words[3];
    f32 angles[3];
    NinjaTreeFindMarkerColourNode *child;
    NinjaTreeFindMarkerColourRecord *record;
    u32 color;

    if (node != 0) {
        render_matrix_copy(0, ninja_tree_node_matrix);
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        render_matrix_copy(0, ninja_tree_rotation_matrix);
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();

        if (pose_sample_rest_only == 0) {
            if (pose_sample_channels & 1) {
                if (motion_sampler_position_channel(position, motion) == 0) {
                    position[0] = node->field_08;
                    position[1] = node->field_0C;
                    position[2] = node->field_10;
                }
                render_matrix_translate(ninja_tree_node_matrix, position[0], position[1], position[2]);
            }

            if (pose_sample_channels & 2) {
                if (motion_sampler_rotation_channel(words, motion) == 0) {
                    words[0] = node->field_14;
                    words[1] = node->field_18;
                    words[2] = node->field_1C;
                }
                render_matrix_rotate_zyx(ninja_tree_node_matrix, words[0], words[1], words[2]);
                render_matrix_rotate_zyx(ninja_tree_rotation_matrix, words[0], words[1], words[2]);
            }

            if (pose_sample_channels & 4) {
                if (motion_sampler_scale_channel(angles, motion) == 0) {
                    angles[0] = node->field_20;
                    angles[1] = node->field_24;
                    angles[2] = node->field_28;
                }
                render_matrix_scale(ninja_tree_node_matrix, angles[0], angles[1], angles[2]);
            }
            motion_sampler_next_node();
        } else {
            if (!(node->flags & 1)) {
                render_matrix_translate(ninja_tree_node_matrix, node->field_08, node->field_0C, node->field_10);
            }
            if (!(node->flags & 2)) {
                render_matrix_rotate_zyx(ninja_tree_node_matrix, node->field_14, node->field_18, node->field_1C);
            }
            if (!(node->flags & 4)) {
                render_matrix_scale(ninja_tree_node_matrix, node->field_20, node->field_24, node->field_28);
            }
            if (!(node->flags & 2)) {
                render_matrix_rotate_zyx(ninja_tree_rotation_matrix, node->field_14, node->field_18, node->field_1C);
            }
        }

        if (node->field_04 != 0) {
            /* Colour words are stored little-endian; SWAP_U32 converts them. */
            record = ninja_find_chunk_in_range(HOST(((NinjaTreeFindMarkerColourOwner *)HOST(node->field_04))->field_04), 0x14, 0x17);
            if (record != 0) {
                color = 0;
                switch ((u8)record->type) {
                case 0x14:
                    color = SWAP_U32(record->field_04) & 0xFFFFFF;
                    break;
                case 0x15:
                case 0x16:
                    color = SWAP_U32(record->field_08) & 0xFFFFFF;
                    break;
                case 0x17:
                    color = SWAP_U32(record->field_0C) & 0xFFFFFF;
                    break;
                }

                if (color == marker_color) {
                    (*(NinjaTreeFindMarkerColourNode * *)&ninja_tree_found_node) = node;
                    child = (NinjaTreeFindMarkerColourNode *)HOST(node->field_2C);
                    if (child != 0) {
                        if (pose_sample_rest_only == 0) {
                            if (pose_sample_channels & 1) {
                                if (motion_sampler_position_channel(position, motion) == 0) {
                                    position[0] = child->field_08;
                                    position[1] = child->field_0C;
                                    position[2] = child->field_10;
                                }
                                render_matrix_translate(ninja_tree_node_matrix, position[0], position[1], position[2]);
                            }

                            if (pose_sample_channels & 2) {
                                if (motion_sampler_rotation_channel(words, motion) == 0) {
                                    words[0] = child->field_14;
                                    words[1] = child->field_18;
                                    words[2] = child->field_1C;
                                }
                                render_matrix_rotate_zyx(ninja_tree_node_matrix, words[0], words[1], words[2]);
                                render_matrix_rotate_zyx(ninja_tree_rotation_matrix, words[0], words[1], words[2]);
                            }

                            if (pose_sample_channels & 4) {
                                if (motion_sampler_scale_channel(angles, motion) == 0) {
                                    angles[0] = child->field_20;
                                    angles[1] = child->field_24;
                                    angles[2] = child->field_28;
                                }
                                render_matrix_scale(ninja_tree_node_matrix, angles[0], angles[1], angles[2]);
                            }
                        } else {
                            if (!(child->flags & 1)) {
                                render_matrix_translate(ninja_tree_node_matrix, child->field_08, child->field_0C, child->field_10);
                            }
                            if (!(child->flags & 2)) {
                                render_matrix_rotate_zyx(ninja_tree_node_matrix, child->field_14, child->field_18, child->field_1C);
                            }
                            if (!(child->flags & 4)) {
                                render_matrix_scale(ninja_tree_node_matrix, child->field_20, child->field_24, child->field_28);
                            }
                            if (!(child->flags & 2)) {
                                render_matrix_rotate_zyx(ninja_tree_rotation_matrix, child->field_14, child->field_18, child->field_1C);
                            }
                        }
                    }

                    render_matrix_transform_point(ninja_tree_node_matrix, marker_node_origin, transform_out[0]);
                    matrix_rotation_angles_zyx(ninja_tree_rotation_matrix, transform_out[1]);
                }
            }
        }

        if ((*(NinjaTreeFindMarkerColourNode * *)&ninja_tree_found_node) == 0 && node->field_2C != 0) {
            (*(NinjaTreeFindMarkerColourNode * *)&ninja_tree_found_node) = ninja_tree_find_marker_colour((NinjaTreeFindMarkerColourNode *)HOST(node->field_2C), motion, marker_color, transform_out);
        }

        render_matrix_pop();
        render_matrix_copy_current_out(ninja_tree_rotation_matrix);
        render_matrix_pop();
        render_matrix_copy_current_out(ninja_tree_node_matrix);

        if ((*(NinjaTreeFindMarkerColourNode * *)&ninja_tree_found_node) == 0 && node->field_30 != 0) {
            (*(NinjaTreeFindMarkerColourNode * *)&ninja_tree_found_node) = ninja_tree_find_marker_colour((NinjaTreeFindMarkerColourNode *)HOST(node->field_30), motion, marker_color, transform_out);
        }
    }

    return (*(NinjaTreeFindMarkerColourNode * *)&ninja_tree_found_node);
}

/* --- 0x8009F22C: sample an actor's animated node pose --- */

#define ANIM(word) ((Anim *)HOST(word))

#define ACTOR_NODE_POSE_SAMPLE_TABLE(object) ((ResourceTable *)HOST(((ActorNodePoseSampleResource *)HOST((object)->resource))->table))

#define HOLDER(object) ((AttachmentHolder *)HOST((object)->attachment_holder))

#define ATTACHED(object) ((Attachment *)HOST((object)->attachment))

/*
 * Departure from the decomp: the actors (0x270-byte payloads) and their script states (actor +0x1D8, 0x320
 * bytes) keep their retail layout, so the actor's model (+0xE4), animation (+0xE8),
 * secondary animation (+0xF0), field record (+0x1C8), state (+0x1D8) and attached
 * task (+0x260) slots and the state's task slot (+0x04) hold guest addresses
 * (guest.h), read through HOST(). The record and its chunks keep their retail
 * layout (model_data.h): the record's parameter list (+0x10) is a guest address and
 * its words 18 and 19 are u32; an animation chunk is {track word, u32 frames, u16
 * channels, u16 flags}, where the decomp's `void *` moved the counts by four bytes.
 * Tasks keep the host header (task.h): a task's object (slot 0) is the host pointer
 * at +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * See the comment below the includes.
 */

/* actor_node_pose_sample: sample an object's animated pose (optionally blended with its
 * secondary animation and composed with an attachment's offsets) and return it
 * as a position/rotation pair or through the matrix stack.
 * GC/1.3, -use_lmw_stmw on -opt nocse.
 *
 * */
/* Output record read by ninja_tree_find_nth/ninja_tree_find_marker_colour (words 0 and 1). The third
 * pointer is never set or read here; retail's frame reserves it (record at
 * sp+0x08..0x14, first triplet at sp+0x14). */

static inline s32 attachment_category(Object *object)
{
    AttachmentHolder *holder;
    Attachment *attachment;

    if (object != 0 && (holder = HOLDER(object)) != 0 &&
        (attachment = (Attachment *)HOST(holder->attachment)) != 0) {
        switch (attachment->kind) {
        case 1:
            return 0;
        case 2:
            return 1;
        default:
            return 2;
        }
    }
    return 2;
}

/* Use unsigned arithmetic for the retail 32-bit wrap, then the compiler's
 * signed-word interpretation. No signed-overflow assumption is required. */
static inline s32 word_add(s32 a, s32 b)
{
    return (s32)((u32)a + (u32)b);
}
static inline s32 word_sub(s32 a, s32 b)
{
    return (s32)((u32)a - (u32)b);
}

static inline void add_angles(Angles *a, const Angles *b)
{
    a->x = word_add(a->x, b->x);
    a->y = word_add(a->y, b->y);
    a->z = word_add(a->z, b->z);
}
static inline void scale_position(Vec3f *p, const Vec3f *scale)
{
    p->x *= scale->x;
    p->y *= scale->y;
    p->z *= scale->z;
}
static inline void offset_position(Vec3f *p, const Vec3f *offset)
{
    p->x += offset->x;
    p->y += offset->y;
    p->z += offset->z;
}

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
Node *actor_node_pose_sample(Object *object, u32 mode, Vec3f *position_out, Angles *rotation_out)
{
    Object *selected;
    Object *restore = 0;
    Attachment *attachment;
    Node *node = 0;
    s32 selector;
    s32 object_transform = 0;
    s32 local_transform = 0;
    s32 indexed = 0;
    Vec3f sampled_position, position, secondary_position, sampled_scale;
    Angles sampled_rotation, rotation, secondary_rotation;
    Outputs outputs;
    float weight;

    if (object == 0)
        return 0;
    attachment = object->attachment_holder != 0 ? (Attachment *)HOST(HOLDER(object)->attachment) : 0;
    selected = object;
    if (object->model != 0)
        node = (Node *)((ModelRoot *)HOST(object->model) + 1);
    if (object->animation != 0)
        selector = (ANIM(object->animation)->flags >> 6) & 3;
    else
        selector = 0;
    (*(Node * *)&ninja_tree_found_node) = 0;
    render_matrix_set_identity(((float *)&ninja_tree_node_matrix));
    render_matrix_set_identity(((float *)&ninja_tree_rotation_matrix));
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    if (mode & 0x80000000U) {
        mode &= 0x7FFFFFFFU;
        object_transform = 1;
    }
    if (mode & 0x40000000U) {
        mode &= 0x3FFFFFFFU; /* bit 31 is already clear here */
        local_transform = 1;
    }

    if (object->animation == 0) {
        pose_sample_rest_only = 1;
        pose_sample_channels = 3;
        if (attachment != 0) {
            switch (actor_model_class) {
            case 3:
                if (mode == 3 && attachment_category(object) == 1) {
                    Attachment *linked = ATTACHED(attachment->object);
                    if (linked != 0) {
                        if (!(linked->flags & 0x40)) {
                            selected = linked->object;
                            restore = object;
                            pose_sample_add_attachment = 1;
                        } else
                            pose_sample_add_attachment = 0;
                    }
                }
                break;
            case 4:
                if (mode == 3 && attachment_category(object) == 1) {
                    restore = object;
                    pose_sample_add_attachment = 1;
                } else
                    pose_sample_add_attachment = 0;
                break;
            }
        }
    } else {
        switch (actor_model_class) {
        case 1:
            pose_sample_rest_only = 1;
            pose_sample_channels = ANIM(object->animation)->channels;
            break;
        case 2:
            pose_sample_rest_only = 0;
            motion_sampler_select(ANIM(object->animation), object->frame);
            pose_sample_channels = ANIM(object->animation)->channels;
            if (ACTOR_NODE_POSE_SAMPLE_TABLE(object)->field48 == 0 && mode != 4)
                mode = 3;
            break;
        case 3:
            pose_sample_rest_only = 0;
            if (attachment != 0 && mode != 4 && attachment_category(object) == 1) {
                Attachment *linked = ATTACHED(attachment->object);
                if (linked != 0 && !(linked->flags & 0x40)) {
                    restore = object;
                    selected = linked->object;
                    if (ACTOR_NODE_POSE_SAMPLE_TABLE(object)->field4C != 0)
                        pose_sample_add_attachment = 1;
                    else
                        pose_sample_add_attachment = 0;
                }
            }
            motion_sampler_select(ANIM(selected->animation), selected->frame);
            pose_sample_channels = ANIM(selected->animation)->channels;
            if (ACTOR_NODE_POSE_SAMPLE_TABLE(object)->field4C == 0 && mode != 4)
                mode = 3;
            break;
        case 4:
            pose_sample_rest_only = 0;
            if (attachment != 0) {
                selected = attachment->object;
                restore = selected;
                if (mode != 4 && ACTOR_NODE_POSE_SAMPLE_TABLE(object)->field4C == 0)
                    pose_sample_add_attachment = 0;
                else
                    pose_sample_add_attachment = 1;
            }
            motion_sampler_select(ANIM(selected->animation), selected->frame);
            pose_sample_channels = ANIM(selected->animation)->channels;
            if (ACTOR_NODE_POSE_SAMPLE_TABLE(object)->field4C == 0 && mode != 4)
                mode = 3;
            break;
        default:
            pose_sample_rest_only = 0;
            motion_sampler_select(ANIM(object->animation), object->frame);
            pose_sample_channels = ANIM(object->animation)->channels;
            break;
        }
    }
    if (mode >= 1000) {
        indexed = 1;
        mode -= 1000;
    }
    position.x = position.y = position.z = 0.0f;
    rotation.x = rotation.y = rotation.z = 0;
    outputs.position = &position;
    outputs.rotation = &rotation;
    if (indexed) {
        ninja_tree_node_counter = 0;
        ((Node * (*)(Node *, s32, u32, Outputs *))ninja_tree_find_nth)(node, selector, mode, &outputs);
    } else {
        switch (mode) {
        case 0:
            ((Node * (*)(Node *, s32, u32, Outputs *))ninja_tree_find_marker_colour)(node, selector, 0xFF0000, &outputs);
            break;
        case 1:
            ((Node * (*)(Node *, s32, u32, Outputs *))ninja_tree_find_marker_colour)(node, selector, 0xFF00, &outputs);
            break;
        case 2:
            ((Node * (*)(Node *, s32, u32, Outputs *))ninja_tree_find_marker_colour)(node, selector, 0xFF, &outputs);
            break;
        case 3:
            if (pose_sample_rest_only == 0) {
                u16 mask = motion_sample_first_node(ANIM(selected->animation), &sampled_position, &sampled_rotation,
                                       &sampled_scale, selected->frame);
                if (mask & 1)
                    position = sampled_position;
                if (mask & 2)
                    rotation = sampled_rotation;
            }
            break;
        case 4:
            break;
        }
    }
    if (selected->disable_secondary == 0 && selected->secondary_animation != 0) {
        Node *secondary_node;
        s32 secondary_selector;
        render_matrix_set_identity(((float *)&ninja_tree_node_matrix));
        render_matrix_set_identity(((float *)&ninja_tree_rotation_matrix));
        if (pose_sample_rest_only == 0 && selected->secondary_animation != 0) {
            motion_sampler_select(ANIM(selected->secondary_animation), selected->secondary_frame);
            pose_sample_channels = ANIM(selected->secondary_animation)->channels;
        } else
            pose_sample_rest_only = 1;
        secondary_node = (Node *)((ModelRoot *)HOST(selected->model) + 1);
        secondary_selector =
            selected->secondary_animation != 0 ? (ANIM(selected->secondary_animation)->flags >> 6) & 3 : 0;
        (*(Node * *)&ninja_tree_found_node) = 0;
        secondary_position.x = secondary_position.y = secondary_position.z = 0.0f;
        secondary_rotation.x = secondary_rotation.y = secondary_rotation.z = 0;
        outputs.position = &secondary_position;
        outputs.rotation = &secondary_rotation;
        if (indexed) {
            ninja_tree_node_counter = 0;
            ((Node * (*)(Node *, s32, u32, Outputs *))ninja_tree_find_nth)(secondary_node, secondary_selector, mode, &outputs);
        } else {
            switch (mode) {
            case 0:
                ((Node * (*)(Node *, s32, u32, Outputs *))ninja_tree_find_marker_colour)(secondary_node, secondary_selector, 0xFF0000, &outputs);
                break;
            case 1:
                ((Node * (*)(Node *, s32, u32, Outputs *))ninja_tree_find_marker_colour)(secondary_node, secondary_selector, 0xFF00, &outputs);
                break;
            case 2:
                ((Node * (*)(Node *, s32, u32, Outputs *))ninja_tree_find_marker_colour)(secondary_node, secondary_selector, 0xFF, &outputs);
                break;
            case 3:
                if (pose_sample_rest_only == 0) {
                    u16 mask = motion_sample_first_node(ANIM(selected->animation), &sampled_position, &sampled_rotation,
                                           &sampled_scale, selected->frame);
                    if (mask & 1)
                        secondary_position = sampled_position;
                    if (mask & 2)
                        secondary_rotation = sampled_rotation;
                }
                break;
            case 4:
                break;
            }
        }
        weight = 1.0f - selected->blend;
        position.x += (secondary_position.x - position.x) * weight;
        position.y += (secondary_position.y - position.y) * weight;
        position.z += (secondary_position.z - position.z) * weight;
        rotation.x = (s32)((float)word_sub(secondary_rotation.x, rotation.x) * weight + (float)rotation.x);
        rotation.y = (s32)((float)word_sub(secondary_rotation.y, rotation.y) * weight + (float)rotation.y);
        rotation.z = (s32)((float)word_sub(secondary_rotation.z, rotation.z) * weight + (float)rotation.z);
    }
    render_matrix_pop();
    if (restore != 0) {
        if (pose_sample_add_attachment != 0) {
            scale_position(&position, &selected->scale);
            if (actor_model_class == 3) {
                offset_position(&position, &selected->attachment_position);
                add_angles(&rotation, &selected->attachment_rotation);
            } else {
                offset_position(&position, &selected->offset_position);
                add_angles(&rotation, &selected->offset_rotation);
            }
        } else {
            if (actor_model_class == 3) {
                position = selected->attachment_position;
                add_angles(&rotation, &selected->attachment_rotation);
            } else {
                position = selected->offset_position;
                add_angles(&rotation, &selected->offset_rotation);
            }
        }
    } else
        scale_position(&position, &selected->scale);
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_set_identity(0);
    if (restore != 0)
        selected = restore;
    if (object_transform || local_transform) {
        if (object_transform) {
            render_matrix_current_translate(&selected->position);
            render_matrix_current_rotate_euler(&selected->rotation, 1);
            if (selected->extra_transform == 1) {
                render_matrix_current_translate(&selected->extra_position);
                render_matrix_current_rotate_euler(&selected->extra_rotation, 0);
            }
        }
        render_matrix_current_translate(&position);
        render_matrix_current_rotate_euler(&rotation, 0);
        if (local_transform && restore == 0) {
            render_matrix_current_translate(&selected->local_position);
            render_matrix_current_rotate_euler(&selected->local_rotation, 0);
        }
        if (position_out != 0)
            render_matrix_transform_point(0, &actor_node_pose_origin, position_out);
        if (rotation_out != 0)
            matrix_rotation_angles_zyx(0, rotation_out);
    } else {
        if (position_out != 0)
            *position_out = position;
        if (rotation_out != 0)
            *rotation_out = rotation;
    }
    render_matrix_pop();
    return (*(Node * *)&ninja_tree_found_node);
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x8009FDA0: sample an actor node's pose, optionally from another pose --- */

/*
 * actor_node_pose_sample_at: sample an actor node's pose, optionally from another pose.
 *
 * Game: classifies the actor's resource name into actor_model_class, then calls actor_node_pose_sample;
 *   when a position or rotation is given, the actor's own are swapped for them during the call.
 * In: actor, node and mode, output, output mode, position or 0, rotation or 0, a flag for mode bit
 *   31.
 * Out: the callee's answer.
 * Side effects: writes actor_model_class.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void *actor_node_pose_sample_at(ActorNodePoseSampleAtObject *object, s32 mode, f32 *first,
                  s32 first_mode, f32 *second, s32 *second_mode,
                  u32 final_mode)
{
    const char *table = (const char *)actor_pose_constants;

    if (fn_8025EF88(table + 0x100,
                    (const char *)((void *)skies_host_address(object->resource_1c8)) + 0x24) == 0) {
        (*(int *)&actor_model_class) = 3;
    } else if (fn_8025EF88(table + 0x110,
                           (const char *)((void *)skies_host_address(object->resource_1c8)) + 0x24) == 0) {
        (*(int *)&actor_model_class) = 4;
    } else {
        s32 in_special_range = 0;

        if ((s32)((u32 *)&party_route)[1] >= 500 &&
            (s32)((u32 *)&party_route)[1] < 600) {
            in_special_range = 1;
        }

        if ((in_special_range ? 1 : 0) == 0) {
            if (fn_8025EF88(table + 0x120,
                            (const char *)((void *)skies_host_address(object->resource_1c8)) + 0x24) == 0) {
                (*(int *)&actor_model_class) = 2;
            } else if (fn_8025EF88(special_model_name_a,
                                   (const char *)((void *)skies_host_address(object->resource_1c8)) + 0x24) == 0 ||
                       fn_8025EF88(special_model_name_b,
                                   (const char *)((void *)skies_host_address(object->resource_1c8)) + 0x24) == 0 ||
                       fn_8025EF88(table + 0x130,
                                   (const char *)((void *)skies_host_address(object->resource_1c8)) + 0x24) == 0) {
                (*(int *)&actor_model_class) = 1;
            } else if (fn_8025EF88(special_model_name_c,
                                   (const char *)((void *)skies_host_address(object->resource_1c8)) + 0x24) == 0) {
                (*(int *)&actor_model_class) = 5;
            } else {
                (*(int *)&actor_model_class) = 0;
            }
        } else {
            (*(int *)&actor_model_class) = 0;
        }
    }

    mode &= 0x3FFFFFFF;
    if (final_mode != 0) {
        mode |= 0x80000000;
    }

    if (second != 0 || second_mode != 0) {
        Vec3f saved_first = object->state.first_state;
        Angles saved_second = object->state.second_state;
        void *result;

        if (second != 0) {
            object->state.first_state = *(Vec3f *)second;
        } else {
            object->state.first_state.z = 0.0f;
            object->state.first_state.y = 0.0f;
            object->state.first_state.x = 0.0f;
        }

        if (second_mode != 0) {
            object->state.second_state = *(Angles *)second_mode;
        } else {
            object->state.second_state.z = 0;
            object->state.second_state.y = 0;
            object->state.second_state.x = 0;
        }

        result = ((void * (*)(ActorNodePoseSampleAtObject *, u32, f32 *, int))actor_node_pose_sample)(object, mode | 0x40000000, first, first_mode);

        object->state.first_state = saved_first;
        object->state.second_state = saved_second;
        return result;
    } else {
        return ((void * (*)(ActorNodePoseSampleAtObject *, u32, f32 *, int))actor_node_pose_sample)(object, mode, first, first_mode);
    }
}

/* --- 0x800A0028: attached actor pose --- */

#define LINK(object) ((AttachedActorPoseLink *)HOST((object)->link))

/*
 * Departure from the decomp: the actors (0x270-byte payloads) and their script states (actor +0x1D8,
 * 0x320 bytes) keep their retail layout, so the actor's field record (+0x1C8) and
 * state (+0x1D8) slots and the state's task (+0x04) and target (+0x08) slots hold
 * guest addresses (guest.h), read through HOST(); the state's +0x00 word is a u32.
 * Tasks keep the host header (task.h), so a task's object (slot 0) is the host
 * pointer at +0x28. The pose cache actor_pose_cache keeps host pointers, cleared with 0
 * rather than an int cast. The cache keeps its resource after the last user leaves
 * (the count at actor_pose_cache_users drops to 0), and retail tests that resource's flags on
 * the next call even when the resource has been freed (the field's tasks, during
 * Antonio's battle; Dolphin read 0 there, from reused memory). The test is skipped
 * while the count is 0, which re-resolves the cache anyway. Actors freed with their map leave the
 * count above 0, so field_mode_teardown clears the cache as well.
 * Port rule: preserve retail ABI and data assumptions;
 * "Retail bugs the port must handle"; Decision 0008 and Decision 0009 (task header
 * and actor layout).
 *
 * Resolves the anchor actor named by the state's resource id (the player for
 * 0xFFFF, else the registry's task, field_index_spawned_object), cached in actor_pose_cache; classifies
 * it by its record name the first time; copies the state's offset into the
 * destination (the script target, or the actor itself), samples the anchor's node
 * transform (actor_node_pose_sample, cached while unchanged) and composes the destination's
 * position and rotation from it, or copies the anchor's when there is nothing to
 * apply.
 */

/* Same body as actor_pose_cache_clear (pose cache reset), expanded inline here. */
static inline void ClearCache(void)
{
    AttachedActorPoseCache *cache = &actor_pose_cache;
    int zero = 0;
    float fzero = 0.0f;

    cache->resource = 0;
    cache->object = 0;
    cache->mode = zero;
    cache->resource_id = zero;
    cache->position.z = fzero;
    cache->position.y = fzero;
    cache->position.x = fzero;
    cache->rotation.z = zero;
    cache->rotation.y = zero;
    cache->rotation.x = zero;
    cache->object_word = zero;
    cache->object_float = fzero;
    actor_pose_cache_users = zero;
}

/* party_route[1] is the current scene id; 500..599 are battle scenes. */
static inline s32 InBattleScene(void)
{
    s32 scene = 0;

    if (((s32 *)&party_route)[1] >= 500 && ((s32 *)&party_route)[1] < 600) {
        scene = 1;
    }
    scene = scene != 0;
    return scene;
}

static inline s32 IsSpecialScene(void)
{
    s32 special = 0;

    if (((s32 *)&party_route)[1] == 107 || ((s32 *)&party_route)[1] == 209) {
        special = 1;
    }
    special = special != 0;
    return special;
}

static inline void Classify(AttachedActorPoseObject *object, const char *table)
{
    const char *name = ((AttachedActorPoseName *)HOST(object->name_resource))->name;

    if (InBattleScene() == 0) {
        if (fn_8025EF88(table + 0x100, name) == 0) {
            actor_model_class = 3;
        } else if (fn_8025EF88(table + 0x110, name) == 0) {
            actor_model_class = 4;
        } else if (fn_8025EF88(table + 0x120, name) == 0) {
            actor_model_class = 2;
        } else if (IsSpecialScene()) {
            if (fn_8025EF88(special_model_name_a, name) == 0 ||
                fn_8025EF88(special_model_name_b, name) == 0 ||
                fn_8025EF88(table + 0x130, name) == 0) {
                actor_model_class = 1;
            } else {
                actor_model_class = 0;
            }
        } else if (fn_8025EF88(table + 0x13C, name) == 0) {
            actor_model_class = 1;
        } else if (fn_8025EF88(special_model_name_c, name) == 0) {
            actor_model_class = 5;
        } else {
            actor_model_class = 0;
        }
    } else if (fn_8025EF88(class6_model_name, name) == 0 ||
               fn_8025EF88(table + 0x148, name) == 0) {
        actor_model_class = 6;
    } else if (fn_8025EF88(table + 0x100, name) == 0) {
        actor_model_class = 3;
    } else if (fn_8025EF88(table + 0x110, name) == 0) {
        actor_model_class = 4;
    } else {
        actor_model_class = 0;
    }
}

static inline void ClassifyChild(AttachedActorPoseChild *child,
                                 AttachedActorPoseObject *object, const char *table)
{
    Classify(object, table);
    child->resource_and_class = (u16)child->resource_and_class;
    child->resource_and_class |= actor_model_class << 16;
}

static inline s32 GetStatus(FieldActor *root, AttachedActorPoseChild *child)
{
    if (root != 0 && child != 0 && child->status != 0) {
        switch (((AttachedActorPoseResource *)HOST(child->status))->kind) {
        case 1:
            return 0;
        case 2:
            return 1;
        default:
            return 2;
        }
    }
    return 2;
}

/*
 * attached_actor_pose: poses an attached actor on its anchor actor's node (once a frame).
 *
 * Game: keeps a field actor attached to another actor (or to the player) by sampling the
 *   anchor's node transform; Fina in the escape pod is posed by the pod's root node.
 * In: root, the attached actor's payload (0x270 bytes, retail layout; script state at
 *   +0x1D8). Reads the anchor's model and the pose cache actor_pose_cache (users at
 *   actor_pose_cache_users).
 * Out: nothing.
 * Side effects: writes the destination's position and rotation; caches the anchor and
 *   its node sample in actor_pose_cache.
 * Confirmed: Dolphin vs port: Fina faced the pod's wall because motion_sample_first_node handed this
 *   function an empty root-node sample; after Antonio's battle ASan reported its cache
 *   reading a freed resource's flags, which the port skips while the cache has no users
 *   (PR #45; the development notes); after a ship battle it did so again with users left
 *   over, so field_mode_teardown clears the cache (2026-12-15). Its once-a-frame call per actor is the hook used
 *   to dump every actor in both emulators.
 */
void attached_actor_pose(FieldActor *root)
{
    const char *table = (const char *)actor_pose_constants;
    Vec3f position;
    Vec3f saved_position;
    Angles rotation;
    Angles saved_rotation;
    AttachedActorPoseCache *cache;
    AttachedActorPoseChild *child;
    AttachedActorPoseObject *object;
    AttachedActorPoseObject *destination;
    AttachedActorPoseResource *resource;
    u16 id;
    s32 cached = 0;

    if (actor_pose_cache_users < 0) {
        ClearCache();
        return;
    }

    /* skies: once the user count is back to 0 the cached resource can be a freed task
     * (the field's, after a battle), whose flags retail reads from freed memory; the
     * cache is resolved again below in that case, so its flags are not read. */
    if (actor_pose_cache_users > 0 && actor_pose_cache.resource != 0 &&
        (actor_pose_cache.resource->flags & 0x40) != 0) {
        ClearCache();
        return;
    }

    if (root == 0) {
        return;
    }
    child = (AttachedActorPoseChild *)HOST(root->node_1D8);
    if (child == 0) {
        return;
    }
    if (child->state == 0) {
        return;
    }

    if (root->marker_26C == 1) {
        if (GetStatus(root, child) == 0 && child->state == 3) {
            return;
        }
    }

    cache = &actor_pose_cache;
    /* Cache hit needs the same resource id, a resolved object and a live
     * update count; otherwise resolve the object again. */
    if (cache->resource_id != (id = child->resource_and_class) ||
        cache->object == 0 || actor_pose_cache_users <= 0) {
        if (id == 0xFFFF) {
            object = player_actor;
            if (object != 0) {
                if (object->link != 0) {
                    actor_pose_cache.resource = (AttachedActorPoseResource *)HOST(LINK(object)->resource);
                }
            } else {
                return;
            }
        } else {
            resource = field_index_spawned_object(id);
            if (resource != 0) {
                actor_pose_cache.resource = resource;
                object = resource->active;
            } else {
                return;
            }
        }
        cache->resource_id = (u16)child->resource_and_class;
        actor_pose_cache.object = object;
    } else {
        cached = 1;
        object = cache->object;
    }

    if (child->state == 1) {
        actor_pose_cache_users++;
        ClassifyChild(child, object, table);
        child->state = 3;
    } else {
        actor_model_class = child->resource_and_class >> 16;
        if (actor_model_class == 0xFFFF) {
            Classify(object, table);
            child->resource_and_class = (u16)child->resource_and_class;
            child->resource_and_class |= actor_model_class << 16;
        }
    }

    if (actor_has_script_target(root) != 0) {
        destination = (AttachedActorPoseObject *)HOST(child->destination);
    } else {
        destination = (AttachedActorPoseObject *)root;
    }

    destination->position_2 = child->position;
    destination->rotation_2 = child->rotation;

    if (object->link != 0 && LINK(object)->object != 0) {
        object = (AttachedActorPoseObject *)HOST(LINK(object)->object);
    }

    position.z = 0.0f;
    position.y = 0.0f;
    position.x = 0.0f;
    rotation.z = 0;
    rotation.y = 0;
    rotation.x = 0;

    child = (AttachedActorPoseChild *)HOST(root->node_1D8);
    if (child->state == 2) {
        saved_position = object->state_position;
        saved_rotation = object->state_rotation;
        object->state_position = destination->position_2;
        object->state_rotation = destination->rotation_2;
        actor_node_pose_sample(object, child->mode | 0x40000000, &position, &rotation);
        object->state_position = saved_position;
        object->state_rotation = saved_rotation;
        if (root->cleanup_gate == 0) {
            actor_pose_cache_users--;
        }
    } else if (cached != 0) {
        cache = &actor_pose_cache;
        if (cache->mode == child->mode &&
            cache->object_word == object->cache_word &&
            cache->object_float == object->cache_float &&
            actor_model_class != 3) {
            position = cache->position;
            rotation = cache->rotation;
        } else {
            actor_node_pose_sample(object, child->mode, &position, &rotation);
            actor_pose_cache.position = position;
            actor_pose_cache.rotation = rotation;
            cache->mode = child->mode;
            actor_pose_cache.object_word = object->cache_word;
            actor_pose_cache.object_float = object->cache_float;
        }
    } else {
        if (actor_model_class != 6) {
            actor_node_pose_sample(object, child->mode, &position, &rotation);
        }
        actor_pose_cache.position = position;
        actor_pose_cache.rotation = rotation;
        actor_pose_cache.mode = child->mode;
        actor_pose_cache.object_word = object->cache_word;
        actor_pose_cache.object_float = object->cache_float;
    }

    if (actor_model_class == 6) {
        destination->position = object->position;
        destination->rotation = object->rotation;
        return;
    }

    if (object->enabled == 0 && actor_model_class != 5 &&
        position.x == 0.0f && position.y == 0.0f &&
        position.z == 0.0f && rotation.x == 0 && rotation.y == 0 &&
        rotation.z == 0) {
        destination->position = object->position;
        destination->rotation = object->rotation;
        return;
    }

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    ((void (*)(s32))render_matrix_set_identity)(0);
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_current_translate(&object->position);
    render_matrix_current_rotate_euler(&object->rotation, 1);
    if (actor_model_class == 5) {
        ((void (*)(s32, f32, f32, f32))render_matrix_translate)(0, 0.0f, object->position_2.y, 0.0f);
    } else if (object->enabled != 0) {
        render_matrix_current_translate(&object->position_2);
        render_matrix_current_rotate_euler(&object->rotation_2, 0);
    }
    render_matrix_current_translate(&position);
    ((void (*)(s32, const void *, void *))render_matrix_transform_point)(0, table + 0x88, &destination->position);
    render_matrix_pop();
    render_matrix_current_rotate_euler(&object->rotation, 1);
    if (object->enabled != 0) {
        render_matrix_current_rotate_euler(&object->rotation_2, 0);
    }
    render_matrix_current_rotate_euler(&rotation, 0);
    ((void (*)(s32, void *))matrix_rotation_angles_yxz)(0, &destination->rotation);
    render_matrix_pop();
}

/* --- 0x800A0ADC: curved progress of an effect --- */

/*
 * effect_progress_curve: curved progress of an effect.
 *
 * Game: (elapsed / total), reversed when the middle byte of the packed word is set, raised to the
 *   power in its third byte; times the scale when the low byte is 0.
 * In: elapsed, total, packed controls, scale.
 * Out: the factor; the scale when total is 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
f32 effect_progress_curve(s32 numerator, s32 denominator, u32 packed, f32 scale) {
    s32 low = packed & 0xFF;
    f32 ratio;
    f32 result;
    f32 value;

    s32 middle = (packed >> 8) & 0xFF;
    s32 high = (packed >> 16) & 0xFF;

    if (denominator > 0) {
        ratio = (f32)numerator / (f32)denominator;
        if (middle != 0) {
            ratio = 1.0f - ratio;
        }
        value = (f32)fn_802629F0(ratio, (f32)high);
        result = value;
        if (low == 0) {
            result = value * scale;
        }
        return result;
    }
    return scale;
}

/* --- 0x800A0BA0: work out an emitter's world position and rotation --- */

/*
 * effect_emitter_pose_resolve: work out an emitter's world position and rotation.
 *
 * Game: builds the matrix of the emitter (or of its script state copy when a script moves it) from
 *   its two position and rotation pairs, stores the world position at the source and the
 *   rotation, wrapped to 16 bits, beside it, and hands the rotation-only matrix out.
 * In: emitter, output matrix.
 * Out: none.
 * Side effects: writes the emitter.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void effect_emitter_pose_resolve(EffectEmitterPoseResolveRecord *state, void *matrix) {
    EffectEmitterPoseResolveDescriptor *descriptor;
    EffectEmitterPoseResolveRecord *record;
    s32 *source;
    s32 *transformed;
    s16 enabled;

    descriptor = ((EffectEmitterPoseResolveDescriptor *)skies_host_address(state->descriptor));
    if (descriptor != 0 && descriptor->field_04 != 0) {
        if ((s32)actor_has_script_target((struct ActorHasScriptTargetRoot *)state) != 0) {
            record = ((EffectEmitterPoseResolveRecord *)skies_host_address(descriptor->field_08));
        } else {
            record = (EffectEmitterPoseResolveRecord *)state;
        }

        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        ((void (*)(s32))render_matrix_set_identity)(0);
        enabled = record->enabled;
        source = state->source.value;
        transformed = state->transformed.value;

        if (enabled != 0) {
            render_matrix_current_translate(&record->position);
            render_matrix_current_rotate_euler(&record->rotation, 1);
            render_matrix_current_translate(&record->position_2);
            render_matrix_current_rotate_euler(&record->rotation_2, 0);
            ((void (*)(s32, const void *, void *))render_matrix_transform_point)(0, effect_emitter_pose_origin, source);
            ((void (*)(s32, void *))matrix_rotation_angles_zyx)(0, transformed);
        } else {
            render_matrix_current_translate(&record->position);
            render_matrix_current_rotate_euler(&record->rotation, 1);
            if (record->rotation.value[2] == 0 ||
                (record->rotation.value[0] == 0 && record->rotation.value[1] == 0)) {
                *(EffectEmitterPoseResolveTriple *)source = record->position;
                *(EffectEmitterPoseResolveTriple *)transformed = record->rotation;
                if (transformed[0] >= 0x8000) {
                    do {
                        transformed[0] -= 0x10000;
                    } while (transformed[0] >= 0x8000);
                } else if (transformed[0] < -0x8000) {
                    do {
                        transformed[0] += 0x10000;
                    } while (transformed[0] < -0x8000);
                }
                if (transformed[1] >= 0x8000) {
                    do {
                        transformed[1] -= 0x10000;
                    } while (transformed[1] >= 0x8000);
                } else if (transformed[1] < -0x8000) {
                    do {
                        transformed[1] += 0x10000;
                    } while (transformed[1] < -0x8000);
                }
                if (transformed[2] >= 0x8000) {
                    do {
                        transformed[2] -= 0x10000;
                    } while (transformed[2] >= 0x8000);
                } else if (transformed[2] < -0x8000) {
                    do {
                        transformed[2] += 0x10000;
                    } while (transformed[2] < -0x8000);
                }
            } else {
                *(EffectEmitterPoseResolveTriple *)source = record->position;
                ((void (*)(s32, void *))matrix_rotation_angles_zyx)(0, transformed);
            }
        }

        render_matrix_copy_current_out(matrix);
        render_matrix_clear_translation(matrix);
        render_matrix_pop();
        state->output = record->output;
    }
}

/* --- 0x800A0E1C: resolve an object's position/rotation and hand its +0x50 vector to the script task's object --- */

/*
 * Departure from the decomp: the object (a 0x270-byte actor
 * payload) and its script state (+0x1D8, 0x320 bytes) keep their retail layout, so the
 * state slot (+0x1D8) holds a guest address (guest.h) and so do the state's task
 * (+0x04) and target (+0x08), read through HOST(); the decomp's 8-byte state pointer
 * put the transformed/source vectors at host +0x210/+0x250. The state's task has the
 * host header (task.h), so its object (retail +0x24) is slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * With a script state that has a task, uses the script target while a script runs
 * (actor_has_script_target), else the object itself: records the resolved position (+0x24C) and
 * rotation (+0x20C, wrapped to +-0x8000; through the attached offset when +0x16C is
 * set or the rotation is not trivial) of the object, then copies the chosen object's
 * +0x50 vector into the task's object.
 */

void effect_object_resolve_placement(EffectObjectResolvePlacementRecord *state) {
    EffectObjectResolvePlacementDescriptor *descriptor;
    EffectObjectResolvePlacementRecord *record;
    SkiesTask *node;
    s16 enabled;

    descriptor = (EffectObjectResolvePlacementDescriptor *)HOST(state->descriptor);
    if (descriptor != 0 && (node = (SkiesTask *)HOST(descriptor->field_04)) != 0) {
        if ((s32)actor_has_script_target((struct ActorHasScriptTargetRoot *)state) != 0) {
            record = (EffectObjectResolvePlacementRecord *)HOST(descriptor->field_08);
        } else {
            record = (EffectObjectResolvePlacementRecord *)state;
        }

        enabled = record->enabled;

        if (enabled != 0) {
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        ((void (*)(s32))render_matrix_set_identity)(0);

            render_matrix_current_translate(&record->position);
            render_matrix_current_rotate_euler(&record->rotation, 1);
            render_matrix_current_translate(&record->position_2);
            render_matrix_current_rotate_euler(&record->rotation_2, 0);
            ((void (*)(s32, const void *, void *))render_matrix_transform_point)(0, effect_placement_origin, state->source.value);
            ((void (*)(s32, void *))matrix_rotation_angles_zyx)(0, state->transformed.value);
            render_matrix_pop();
        } else {
            if (record->rotation.value[2] == 0 ||
                (record->rotation.value[0] == 0 && record->rotation.value[1] == 0)) {
                *(EffectEmitterPoseResolveTriple *)state->source.value = record->position;
                *(EffectEmitterPoseResolveTriple *)state->transformed.value = record->rotation;
                if (state->transformed.value[0] >= 0x8000) {
                    do {
                        state->transformed.value[0] -= 0x10000;
                    } while (state->transformed.value[0] >= 0x8000);
                } else if (state->transformed.value[0] < -0x8000) {
                    do {
                        state->transformed.value[0] += 0x10000;
                    } while (state->transformed.value[0] < -0x8000);
                }
                if (state->transformed.value[1] >= 0x8000) {
                    do {
                        state->transformed.value[1] -= 0x10000;
                    } while (state->transformed.value[1] >= 0x8000);
                } else if (state->transformed.value[1] < -0x8000) {
                    do {
                        state->transformed.value[1] += 0x10000;
                    } while (state->transformed.value[1] < -0x8000);
                }
                if (state->transformed.value[2] >= 0x8000) {
                    do {
                        state->transformed.value[2] -= 0x10000;
                    } while (state->transformed.value[2] >= 0x8000);
                } else if (state->transformed.value[2] < -0x8000) {
                    do {
                        state->transformed.value[2] += 0x10000;
                    } while (state->transformed.value[2] < -0x8000);
                }
            } else {
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        ((void (*)(s32))render_matrix_set_identity)(0);
                render_matrix_current_translate(&record->position);
                render_matrix_current_rotate_euler(&record->rotation, 1);
                *(EffectEmitterPoseResolveTriple *)state->source.value = record->position;
                ((void (*)(s32, void *))matrix_rotation_angles_zyx)(0, state->transformed.value);
                render_matrix_pop();
            }
        }

        ((EffectObjectResolvePlacementRecord *)node->slots[0])->output = record->output;
    }
}

/* --- 0x800A10A8: second word of an entry in a table of pairs --- */

/* Returns word +4 of entry `index` in a table of 8-byte entries (for example
 * a frame's delay). The null test on the element address is effectively dead. */
/*
 * pair_table_second_word: second word of an entry in a table of pairs.
 *
 * Game: base[2 * index + 1]: for example a frame's delay.
 * In: table, index.
 * Out: the word.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void *pair_table_second_word(void **base, int index) {
    int offset;
    void **slot;

    index <<= 1;
    offset = index + 1;
    offset <<= 2;
    slot = (void **)((char *)base + offset);

    if (slot != 0) {
        return *slot;
    }

    return base;
}

/* --- 0x800A10C4: first word of an entry in a table of pairs --- */

/* Returns word +0 of entry `index` in a table of 8-byte entries, or null when
 * `index >= count` (for example a frame's texture). */
/*
 * pair_table_first_word: first word of an entry in a table of pairs.
 *
 * Game: base[2 * index], or 0 past the count: for example a frame's texture.
 * In: table, index, count.
 * Out: the word.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void* pair_table_first_word(void* table, s32 index, s32 count) {
    void** entry;

    if (index >= count) {
        return 0;
    }

    entry = (void**)((char*)table + index * 8);
    if (entry == 0) {
        return table;
    }

    return *entry;
}

/* --- 0x800A10E8: move a point further from an origin --- */

#pragma STDC FP_CONTRACT ON /* skies: on */
/* Moves `point` along the ray from `origin` (or the world origin) so that its
 * distance grows by `distance`; a point at the origin is left unchanged. */
/*
 * point_push_from_origin: move a point further from an origin.
 *
 * Game: lengthens the ray from the origin (or the world origin) to the point by a distance.
 * In: point, origin or 0, distance.
 * Out: none.
 * Side effects: writes the point.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void point_push_from_origin(Vec3f *point, Vec3f *origin, f32 distance) {
    Vec3f base;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 length;
    f32 scale;

    if (origin != 0) {
        base = *origin;
        dx = point->x - base.x;
        dy = point->y - base.y;
        dz = point->z - base.z;
    } else {
        base.z = 0.0f;
        base.y = 0.0f;
        base.x = 0.0f;
        dx = point->x;
        dy = point->y;
        dz = point->z;
    }

    if (dx || dy || dz) {
        length = math_signed_sqrt((dx * dx) + (dy * dy) + (dz * dz));
        scale = (length + distance) / length;
        point->x = base.x + (dx * scale);
        point->y = base.y + (dy * scale);
        point->z = base.z + (dz * scale);
    }
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x800A1210: place a point on a horizontal circle --- */

/* Places `out` on a horizontal circle around `base`: angle in degrees,
 * x = cos * scale, z = sin * scale, y = base y. */
/*
 * point_on_horizontal_circle: place a point on a horizontal circle.
 *
 * Game: base plus radius at an angle in degrees, at the base's height.
 * In: output, base, radius, degrees.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void point_on_horizontal_circle(Vec3f *out, Vec3f *base, f32 scale, s32 angle) {
    /* 182.04445 = 65536 / 360: degrees to 16-bit angle units. */
    s32 scaled_angle = (s32)(182.04445f * (f32)angle);

    out->x = scale * angle_cosine_16bit(scaled_angle);
    out->z = scale * angle_sine_16bit(scaled_angle);
    out->x += base->x;
    out->y = base->y;
    out->z += base->z;
}

/* --- 0x800A12D8: rotate a point around another in the horizontal plane --- */

/*
 * point_rotate_about_xz: rotate a point around another in the horizontal plane.
 *
 * Game: turns the point's x and z about the base by a 16-bit angle.
 * In: point, base, angle.
 * Out: none.
 * Side effects: writes the point.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
#pragma STDC FP_CONTRACT ON /* skies: on */
void point_rotate_about_xz(Vec3f *out, Vec3f *base, s32 angle) {
    Vec3f delta = *out;
    Vec3f *delta_view = &delta;

    delta.x -= base->x;
    delta.z -= base->z;

    if (delta.x || delta.z) {
        math_signed_sqrt((delta.x * delta.x) + (delta.z * delta.z));
        {
            f32 sin = angle_sine_16bit(angle);
            f32 cos = angle_cosine_16bit(angle);
            f32 x = delta_view->x;
            f32 z = delta_view->z;

            out->x = (x * cos) - (z * sin);
            out->z = (x * sin) + (z * cos);
            out->x += base->x;
            out->z += base->z;
        }
    }
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x800A13D8: rotation angles of a matrix, yaw first --- */

/*
 * matrix_rotation_angles_yxz: rotation angles of a matrix, yaw first.
 *
 * Game: transforms two reference directions by the matrix and peels off yaw, pitch and roll in
 *   that order, negated at the end.
 * In: matrix or 0 for the current one, output.
 * Out: none.
 * Side effects: writes the output and scratch globals.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
#pragma STDC FP_CONTRACT ON /* skies: on */
void matrix_rotation_angles_yxz(void *matrix, s32 rotation[3])
{
    f32 transformed[6];
    Matrix4x4 state;
    Matrix4x4 scratch;
    f32 x;
    f32 y;
    f32 z;
    f32 horizontal;
    f32 angle;
    f32 scaled;
    s32 result;

    if (matrix != 0) {
        block_copy_bytes(state, matrix, 0x40);
    } else {
        render_matrix_copy_current_out(state);
    }
    render_matrix_clear_translation(state);
    render_matrix_transform_directions(state, rotation_yxz_basis, rotation_yxz_axes, 2);

    x = rotation_yxz_second_axis[0];
    if (__fabs(x) < 9.999999974752427e-7) {
        x = 0.0f;
    }
    y = rotation_yxz_second_axis[1];
    if (__fabs(y) < 9.999999974752427e-7) {
        y = 0.0f;
    }
    z = rotation_yxz_second_axis[2];
    if (__fabs(z) < 9.999999974752427e-7) {
        z = 0.0f;
    }

    horizontal = math_signed_sqrt(x * x + z * z);
    if (x == 0.0f && z == 0.0f) {
        rotation[1] = 0;
    } else {
        scaled = (f32)fn_802629B0(x, z);
        scaled = 10430.381f * scaled;
        result = -(s32)scaled;
        rotation[1] = result;
    }

    block_copy_bytes(scratch, actor_pose_constants, 0x40);
    render_matrix_rotate_y(scratch, rotation[1]);
    render_matrix_transform_points(scratch, rotation_yxz_axes, transformed, 2);
    *(Vec6 *)rotation_yxz_axes = *(Vec6 *)transformed;

    scaled = (f32)fn_802629B0(y, horizontal);
    scaled = 10430.381f * scaled;
    rotation[0] = (s32)scaled;

    block_copy_bytes(scratch, actor_pose_constants, 0x40);
    render_matrix_rotate_x(scratch, rotation[0]);
    render_matrix_transform_points(scratch, rotation_yxz_axes, transformed, 2);
    *(Vec6 *)rotation_yxz_axes = *(Vec6 *)transformed;

    angle = (f32)fn_802629B0(rotation_yxz_first_axis[0], rotation_yxz_first_axis[1]);
    scaled = 10430.381f * angle;
    rotation[2] = (s32)scaled;

    rotation[0] *= -1;
    rotation[1] *= -1;
    rotation[2] *= -1;
}

/* --- 0x800A1690: rotation angles of a matrix, roll first --- */

/*
 * matrix_rotation_angles_zyx: rotation angles of a matrix, roll first.
 *
 * Game: transforms two reference directions by the matrix and peels off the z, y and x angles in
 *   that order, negated at the end.
 * In: matrix or 0 for the current one, output.
 * Out: none.
 * Side effects: writes the output and scratch globals.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
#pragma STDC FP_CONTRACT ON /* skies: on */
void matrix_rotation_angles_zyx(void *matrix, s32 rotation[3]) {
    f32 transformed[6];
    Matrix4x4 state;
    Matrix4x4 scratch;
    f32 x;
    f32 y;
    f32 z;
    f32 horizontal;
    f32 angle;
    f32 scaled;
    s32 result;

    if (matrix != 0) {
        block_copy_bytes(state, matrix, 0x40);
    } else {
        render_matrix_copy_current_out(state);
    }
    render_matrix_clear_translation(state);
    render_matrix_transform_directions(state, rotation_zyx_basis, rotation_zyx_axes, 2);

    x = rotation_zyx_first_axis[0];
    if (__fabs(x) < 9.999999974752427e-7) {
        x = 0.0f;
    }
    y = rotation_zyx_first_axis[1];
    if (__fabs(y) < 9.999999974752427e-7) {
        y = 0.0f;
    }
    z = rotation_zyx_first_axis[2];
    if (__fabs(z) < 9.999999974752427e-7) {
        z = 0.0f;
    }

    horizontal = math_signed_sqrt(x * x + y * y);
    if (x == 0.0f && y == 0.0f) {
        rotation[2] = 0;
    } else {
        scaled = (f32)fn_802629B0(y, x);
        scaled = 10430.381f * scaled;
        result = -(s32)scaled;
        rotation[2] = result;
    }

    block_copy_bytes(scratch, actor_pose_constants, 0x40);
    render_matrix_rotate_z(scratch, rotation[2]);
    render_matrix_transform_points(scratch, rotation_zyx_axes, transformed, 2);
    *(Vec6 *)rotation_zyx_axes = *(Vec6 *)transformed;

    scaled = (f32)fn_802629B0(z, horizontal);
    scaled = 10430.381f * scaled;
    rotation[1] = (s32)scaled;

    block_copy_bytes(scratch, actor_pose_constants, 0x40);
    render_matrix_rotate_y(scratch, rotation[1]);
    render_matrix_transform_points(scratch, rotation_zyx_axes, transformed, 2);
    *(Vec6 *)rotation_zyx_axes = *(Vec6 *)transformed;

    angle = (f32)fn_802629B0(rotation_zyx_second_axis[1], rotation_zyx_second_axis[2]);
    scaled = 10430.381f * angle;
    rotation[0] = (s32)scaled;

    rotation[0] *= -1;
    rotation[1] *= -1;
    rotation[2] *= -1;
}

/* --- 0x800A1948: copy the camera's angles by a mask --- */

/* Copies the mask-selected words +0x1C, +0x20 and +0x34 of the reference
 * record live_camera into out[0..2] (mask bits 1, 2, 4). */
/*
 * camera_angles_copy_masked: copy the camera's angles by a mask.
 *
 * Game: copies words +0x1C, +0x20 and +0x34 of the camera snapshot live_camera into the three
 *   outputs for mask bits 1, 2 and 4: how particles face the camera.
 * In: unused, output, mask.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void camera_angles_copy_masked(void *unused, u32 *out, u32 flags) {
    u8 byte_flags = flags;

    if (skies_facing_on && (flags & 2)) { /* photo mode */
        skies_facing_taken((flags & 1) ? SKIES_FACING_CAMERA : SKIES_FACING_UPRIGHT);
    }
    if (flags & 1) {
        out[0] = live_camera.rotation_x;
    }

    if (byte_flags & 2) {
        out[1] = live_camera.rotation_y;
    }

    if (byte_flags & 4) {
        out[2] = live_camera.roll;
    }
}

/* --- 0x800A1998: derives three rotation words from the direction `to - from` (mode 1 --- */

/* Derives three rotation words from the direction `to - from` (mode 1:
 * matrix method matrix_rotation_angles_zyx, mode 2: matrix_rotation_angles_yxz, otherwise direction_to_rotation)
 * and copies the mask-selected words into out[0..2]. */
void effect_rotation_from_points(Vec3f *from, Vec3f *to, u32 *out, int mode_wide, u32 mask) { s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    Vec3f delta;
    u32 result[3];
    u32 byte_mask;

    delta.x = to->x - from->x;
    delta.y = to->y - from->y;
    delta.z = to->z - from->z;

    switch (mode) {
    case 1:
        goto mode1;
    case 2:
        goto mode2;
    case 0:
    default:
        goto mode_default;
    }

mode1:
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    ((void (*)())render_matrix_set_identity)(0);
    ((void (*)())render_matrix_current_translate)(&delta);
    ((void (*)())matrix_rotation_angles_zyx)(0, &result);
    render_matrix_pop();
    goto done;

mode2:
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    ((void (*)())render_matrix_set_identity)(0);
    ((void (*)())render_matrix_current_translate)(&delta);
    ((void (*)())matrix_rotation_angles_yxz)(0, &result);
    render_matrix_pop();
    goto done;

mode_default:
    direction_to_rotation(&delta, &result);

done:

    byte_mask = (unsigned char)mask;
    if (mask & 1) {
        out[0] = result[0];
    }

    if (byte_mask & 2) {
        out[1] = result[1];
    }

    if (byte_mask & 4) {
        out[2] = result[2];
    }
}

/* --- 0x800A1ABC: address of one of an effect's parameters --- */

/* Returns &values[index] of the effect input's count-prefixed list
 * (root +0x1C8 -> +0x10), or null when index >= count. */
/*
 * effect_parameter_address: address of one of an effect's parameters.
 *
 * Game: &values[index] of the parameter list (object +0x1C8, then +0x10).
 * In: object, index.
 * Out: the address, or 0 past the count.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void *effect_parameter_address(FieldActor *root, u32 index) {
    EffectParameterAddressList *list = ((EffectParameterAddressList *)skies_host_address(((EffectParameterAddressInner *)skies_host_address(root->input))->list));

    if (index >= list->count) {
        return 0;
    }

    return &list->values[index];
}

/* --- 0x800A1AE8: count an effect's parameter word pairs --- */

/*
 * Departure from the decomp: the object (a 0x270-byte actor payload, read by raw offsets) keeps its retail
 * layout, so its input record slot (+0x1C8, the field record's shape) holds a guest
 * address (guest.h), and so does the record's parameter list (+0x10, model_data.h);
 * both are read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Counts consecutive (value, nonzero) word pairs of the effect input's list, starting
 * at `index`; stops at the first pair whose second word is 0. Reads one word past the
 * list when index == count - 1 (retail).
 */

/* Counts consecutive (value, nonzero) word pairs of the effect input's list,
 * starting at `index`; stops at the first pair whose second word is 0. */
u32 effect_param_pairs_count(u8 *owner, u32 index) {
    u32 result = 0;
    int stop = 0;
    u32 *cursor = (u32 *)HOST(*(GuestPtr *)((u8 *)HOST(*(GuestPtr *)(owner + 0x1C8)) + 0x10));
    u32 count = *cursor;

    cursor++;
    if (index >= count) {
        return 0;
    }

    cursor += index;
    while (index < count && stop == 0) {
        /* Reads one word past the list when index == count - 1. */
        if (cursor[1] == 0) {
            stop = 1;
        } else {
            result++;
            cursor += 2;
            index += 2;
        }
    }

    return result;
}

/* --- 0x800A1B50: an object's texture list --- */

#define OBJECT_TEXTURE_LIST_ENTRY(child) ((ObjectTextureListEntry*)HOST((child)->entry))

/*
 * Departure from the decomp: the object (a
 * 0x270-byte actor payload) keeps its retail layout, so its texture list (+0x100) and
 * field record (+0x1C8) slots hold guest addresses (guest.h), and so does the record's
 * texture list (+0x20, model_data.h). A texture list is {entries, count} in retail
 * words, so the word tested is its 32-bit count. The list goes back as a host pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Returns the record's texture list when it has entries, else the object's own
 * (+0x100); 0 without an object.
 */

void* object_texture_list(FieldActor* owner) {
    void* result = 0;

    if (owner != 0) {
        ObjectTextureListChild* child = (ObjectTextureListChild*)HOST(owner->input);

        result = child != 0 && child->entry != 0 && OBJECT_TEXTURE_LIST_ENTRY(child)->field_4 != 0
                     ? (void*)OBJECT_TEXTURE_LIST_ENTRY(child)
                     : HOST(owner->resource_100);
    }

    return result;
}

/* --- 0x800A1BA4: draw a full-screen effect quad with its fade --- */

/*
 * Override for src/matching/fn_800A1BA4.c (draw a sprite quad with its fade). Each
 * vertex colour is a packed ARGB word, which primitive_textured_strip_2d and primitive_coloured_strip_2d send to the
 * FIFO as a number. The unit scales the alpha through byte 0 of the stored word, the
 * most significant byte only on a big-endian host; this version scales the word's
 * most significant byte. Its one producer, fullscreen_quad_effect_task, writes the word's bytes by
 * their retail significance (src/game/field/fn_800A9D24.c).
 * Port rule: preserve retail ABI and data assumptions (endianness); "Packed
 * color conversion and equality contracts".
 */

/* Port (--weather). Dims a glow's four packed ARGB corners by the storm (skies_weather_glow). A glow is
 * black at one corner at least and not at all of them; flashes and fades are one colour all over. */
static void dim_glow_in_storm(u32 *corners) {
    u32 shade = skies_weather_glow();
    s32 black = 0;
    s32 i;

    if (shade >= 256) {
        return;
    }
    for (i = 0; i < 4; i++) {
        black += (corners[i] & 0x00FFFFFFu) == 0;
    }
    if (black == 0 || black == 4) {
        return;
    }
    for (i = 0; i < 4; i++) {
        u32 color = corners[i];

        corners[i] = (color & 0xFF000000u) | (((color >> 16 & 0xFF) * shade >> 8) << 16) |
                     (((color >> 8 & 0xFF) * shade >> 8) << 8) | ((color & 0xFF) * shade >> 8);
    }
}

/*
 * effect_quad_draw_fullscreen: draws a full-screen effect's quad (or triangle) with its fade.
 *
 * Game: the 2D overlay quads of fullscreen_quad_effect_task's effect task: in the opening, the bars over the
 *   opening text and the logo flash.
 * In: depth; the draw data (four corners with x, y and a packed ARGB colour, the fade alpha at
 *   +0x0A, frame index +0x08, UV scroll +0x3C/+0x3E, texture list +0x40); triangle (draw 3
 *   corners, not 4); flags, used only when masked is 1.
 * Out: nothing.
 * Side effects: wraps the UV scroll offsets into -256..255; binds the texture frame (clamped
 *   to the list's count); draws through effect_draw_polygon_2d. The boot intro's flat logo and flash
 *   quads are moved and retextured by skies_intro_logo_quad (docs/title-logo.md). With
 *   --widescreen a textured quad is drawn in picture mode (skies_widescreen_picture): one
 *   textured with a picture (the boot intro's text, a 512x512 C4 texture over x -32..672;
 *   the attract's story pans; the opening's emblem) keeps its 4:3 shape, cut at the 4:3
 *   edges, and the texel columns there run out to the sides, where the spans-the-screen
 *   rule stretched it; the grey behind the text (8x8) and the smoke, haze and flashes
 *   (64, 128) still stretch. Port only, off by default.
 *   With --weather a plain quad that is a glow (black at some corners, light at others: the warm
 *   light over Vyse's introduction) is dimmed by the storm it would else tint (docs/weather.md).
 * Confirmed: a run of the opening against Dolphin: with the fade applied by byte address it
 *   drew coloured bars over the opening text and a flat cream logo flash; fixed with
 *   fullscreen_quad_effect_task in PR #12 (the development notes, "A colour built as bytes").
 *   The pictures it draws over a whole screen, from --trace-2d-stretched runs of the boot,
 *   the attract, the four replay sessions, the credits and a Game Over (2026-11-23).
 */
void effect_quad_draw_fullscreen(f32 depth, EffectQuadDrawFullscreenState *self, s32 triangle, s32 flags, s32 masked) {
    EffectQuadDrawFullscreenInput input;
    u8 colors[16];
    s16 rotations[8];
    f32 positions[8];
    EffectQuadDrawFullscreenInput *descriptor;
    s32 i;
    s16 texture_index;
    s32 count;
    s32 has_texture;
    u32 texture_count;
    u32 color;
    u8 alpha;

    descriptor = &input;
    descriptor->positions = positions;
    descriptor->colors = colors;
    descriptor->rotations = rotations;
    descriptor->count = 4;
    count = 4;
    descriptor->positions[0] = self->entries_0C[0].x_00;
    descriptor->positions[1] = self->entries_0C[0].y_04;
    descriptor->positions[2] = self->entries_0C[1].x_00;
    descriptor->positions[3] = self->entries_0C[1].y_04;
    descriptor->positions[4] = self->entries_0C[2].x_00;
    descriptor->positions[5] = self->entries_0C[2].y_04;
    descriptor->positions[6] = self->entries_0C[3].x_00;
    descriptor->positions[7] = self->entries_0C[3].y_04;
    if (triangle != 0) {
        descriptor->count = count = 3;
    }

    for (i = 0; i < 4; i++) {
        descriptor->positions[i * 2] = self->entries_0C[i].x_00;
        descriptor->positions[i * 2 + 1] = self->entries_0C[i].y_04;
        /* skies: alpha is the packed word's most significant byte (byte 0 on the
         * GameCube). */
        color = self->entries_0C[i].color_08;
        alpha = (u8)(0.003921569f * (f32)(self->alpha_0A * (color >> 24)));
        *(u32 *)&descriptor->colors[i * 4] = (color & 0x00FFFFFFu) | ((u32)alpha << 24);
    }
    if (self->texture_40 == 0) {
        dim_glow_in_storm((u32 *)colors); /* skies: --weather */
    }

    if (self->texture_40 != 0) {
        texture_index = self->index_08;
        texture_count = *(u32 *)((u8 *)self->texture_40 + 4);
        if (texture_count <= (u32)texture_index) {
            texture_index = (s16)(texture_count - 1);
        }
        render_texture_select_list(self->texture_40);
        render_texture_bind_current_list(texture_index);
        has_texture = 1;
        if (self->offset_x_3C < -256) {
            self->offset_x_3C = 255;
        }
        if (self->offset_x_3C > 255) {
            self->offset_x_3C = -256;
        }
        if (self->offset_y_3E < -256) {
            self->offset_y_3E = 255;
        }
        if (self->offset_y_3E > 255) {
            self->offset_y_3E = -256;
        }
        descriptor->rotations[0] = self->offset_x_3C + 1;
        descriptor->rotations[1] = 1 - self->offset_y_3E;
        descriptor->rotations[2] = self->offset_x_3C + 254;
        descriptor->rotations[3] = 1 - self->offset_y_3E;
        descriptor->rotations[4] = self->offset_x_3C + 254;
        descriptor->rotations[5] = 254 - self->offset_y_3E;
        descriptor->rotations[6] = self->offset_x_3C + 1;
        descriptor->rotations[7] = 254 - self->offset_y_3E;
    } else {
        has_texture = 0;
    }

    /* skies: the boot intro's flat logo and flash quads draw the Eternal logo over the
     * intro cards' layout (src/features/logo/intro_logo.cpp). */
    if (self->texture_40 != 0) {
        skies_intro_logo_quad(self->texture_40, texture_index, positions);
    }

    /* skies: --widescreen: a full-screen picture (the intro text, the story pans, the
     * emblem) keeps its 4:3 shape, its 4:3 edges run out to the sides (skies_widescreen_picture,
     * docs/widescreen.md); port only, off by default. */
    if (has_texture) {
        skies_widescreen_picture(1);
    }
    effect_draw_polygon_2d(descriptor, count, has_texture, self->texture_40, texture_index,
                (masked == 1) ? flags : 0, screen_depth_map_range(depth));
    if (has_texture) {
        skies_widescreen_picture(0);
    }
    skies_intro_logo_quad_end();
}

/* --- 0x800A1EB0: screen-projected effect quad --- */

/*
 * Departure from the decomp: the four vertex colours are built byte by
 * byte in retail order (alpha, red, green, blue) and read back by line_mesh_draw_strip_or_loop (through
 * effect_draw_strip_or_loop) as u32 words, so each is stored as the packed ARGB word; read as bytes
 * on a little-endian host, the alpha landed in blue and fading quads drew yellow.
 * Port rule: preserve retail ABI and data assumptions (endianness); "Packed
 * color conversion and equality contracts".
 */

/*
 * effect_quad_draw_projected: builds and submits a screen-projected effect quad (the projected form of
 *   effect_quad_draw_world).
 *
 * Game: fading effect quads drawn at a projected screen position.
 * In: depth; the effect's draw state (corner colours, fade, texture list, offsets); four
 *   world positions; flags.
 * Out: nothing.
 * Side effects: projects the points (viewport_unproject_point), binds the texture frame and submits the
 *   quad through effect_draw_strip_or_loop with packed ARGB corner colours.
 * Confirmed: read from code; a plain decomp unit that kept the colour bug after PR #23, found
 *   in the third round of the colour hunt; the development notes.
 */
void effect_quad_draw_projected(f32 depth, EffectQuadDrawProjectedState *self, f32 *positions, s32 flags)
{
    EffectQuadDrawFullscreenInput input;
    u32 colors[4];
    s16 rotations[8];
    f32 vertices[12];
    EffectQuadDrawProjectedGeometry geometry;
    EffectQuadDrawFullscreenInput *descriptor;
    s32 base;
    u8 color;
    f32 scale;
    s16 *rotation_table;
    s32 i;
    s16 texture_index;
    f32 *position;
    f32 *vertex;
    u32 mode;

    descriptor = &input;
    descriptor->positions = positions;
    descriptor->colors = (u8 *)colors;
    descriptor->rotations = rotations;
    descriptor->count = 4;
    texture_index = 0;

    for (i = 0, base = 0; i < 4; base += 4, i++) {
        if (i == 0 || i == 3) {
            color = self->color_a_1c[0];
        } else {
            color = self->color_b_20[0];
        }
        if (self->mode_12 == 1 && (i == 0 || i == 1)) {
            color = 0;
        }
        input.colors[base] = color;

        if (self->color_mode_18 != 0) {
            if (i == 0 || i == 3) {
                input.colors[base + 1] = self->color_a_1c[1];
                input.colors[base + 2] = self->color_a_1c[2];
                input.colors[base + 3] = self->color_a_1c[3];
            } else {
                input.colors[base + 1] = self->color_b_20[1];
                input.colors[base + 2] = self->color_b_20[2];
                input.colors[base + 3] = self->color_b_20[3];
            }
        } else {
            input.colors[base + 3] = 0xff;
            input.colors[base + 2] = 0xff;
            input.colors[base + 1] = 0xff;
        }

        if (self->color_scale_14 != 0) {
            scale = 0.003921569f * (f32)color;
            input.colors[base + 1] = (u8)(scale * (f32)input.colors[base + 1]);
            input.colors[base + 2] = (u8)(scale * (f32)input.colors[base + 2]);
            input.colors[base + 3] = (u8)(scale * (f32)input.colors[base + 3]);
        }
        /* skies: the bytes above are A, R, G, B in retail memory order; line_mesh_draw_strip_or_loop
         * reads each vertex colour as one u32, so store the word. */
        colors[i] = (u32)input.colors[base] << 24 | (u32)input.colors[base + 1] << 16 |
                    (u32)input.colors[base + 2] << 8 | input.colors[base + 3];
    }

    if (self->texture_28 != 0) {
        if (self->offset_x_24 < -256) {
            self->offset_x_24 = 255;
        }
        if (self->offset_x_24 > 255) {
            self->offset_x_24 = -256;
        }
        if (self->offset_y_26 < -256) {
            self->offset_y_26 = 255;
        }
        if (self->offset_y_26 > 255) {
            self->offset_y_26 = -256;
        }
        descriptor->rotations[0] = self->x_0A + self->offset_x_24;
        descriptor->rotations[1] = self->z_0E - self->offset_y_26;
        descriptor->rotations[2] = self->y_0C + self->offset_x_24;
        descriptor->rotations[3] = self->z_0E - self->offset_y_26;
        descriptor->rotations[4] = self->y_0C + self->offset_x_24;
        descriptor->rotations[5] = self->w_10 - self->offset_y_26;
        descriptor->rotations[6] = self->x_0A + self->offset_x_24;
        descriptor->rotations[7] = self->w_10 - self->offset_y_26;
        texture_index = self->index_08;
        if (*(u32 *)((u8 *)self->texture_28 + 4) <= (u32)texture_index) {
            texture_index = 0;
        }
        render_texture_select_list(self->texture_28);
        render_texture_bind_current_list(texture_index);
        mode = 0x80000060;
    } else {
        mode = 0x60;
    }

    geometry.vertices = vertices;
    geometry.colors = (u8 *)colors;
    if (mode & 0x80000000) {
        rotation_table = rotations;
    } else {
        rotation_table = 0;
    }
    geometry.rotations = rotation_table;
    geometry.count = 4;

    for (i = 0; i < 4; i++) {
        viewport_unproject_point(&vertices[i * 3], positions[i * 2], positions[i * 2 + 1], depth);
    }

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    ((void (*)(s32))render_matrix_set_identity)(0);
    effect_draw_strip_or_loop(&geometry, 4, mode, flags, self->texture_28, texture_index);
    render_matrix_pop();
}

/* --- 0x800A2264: world-space effect quad (ribbon trail segments) --- */

/*
 * Departure from the decomp: the four vertex colours are
 * built byte by byte in retail order (alpha, red, green, blue) and read back by
 * battle_effect_quad_build as u32 words, so each is stored as the packed ARGB word; read as bytes
 * on a little-endian host, the alpha landed in blue and fading trails drew yellow
 * (the pod launch's flak trail in the opening).
 * Port rule: preserve retail ABI and data assumptions (endianness); "Packed
 * color conversion and equality contracts".
 */

/*
 * effect_quad_draw_world: builds and submits a world-space effect quad.
 *
 * Game: the segments of ribbon trails (ribbon_segment_texture_index), among them the flak trail of the pod
 *   launch in the opening.
 * In: the effect's draw state (two colours, fade, offsets, texture list); the quad's
 *   positions; two mode words.
 * Out: nothing.
 * Side effects: binds the texture frame and submits the quad through battle_effect_quad_build with packed
 *   ARGB corner colours.
 * Confirmed: a run of the opening: the pod launch's flak trail drew yellow, and faded
 *   segments opaque yellow, until this unit stored packed words (third round of the colour
 *   hunt; the development notes).
 */
void effect_quad_draw_world(EffectQuadDrawProjectedState *self, void *positions, u32 draw, s32 blend_mode) {
    EffectQuadDrawFullscreenInput input;
    EffectQuadDrawFullscreenInput *descriptor;
    u32 colors[4];
    s16 rotations[8];
    s32 base;
    s32 i;
    s16 texture_index;
    u8 color;
    s32 count;
    f32 scale;
    u32 call_arg;

    descriptor = &input;
    descriptor->positions = positions;
    descriptor->colors = (u8 *)colors;
    descriptor->rotations = rotations;
    descriptor->count = 4;

    for (i = 0, base = 0; i < 4; base += 4, i++) {

        if (i == 0 || i == 3) {
            color = self->color_a_1c[0];
        } else {
            color = self->color_b_20[0];
        }
        if (self->mode_12 == 1 && (i == 0 || i == 1)) {
            color = 0;
        }
        descriptor->colors[base] = color;

        if (self->color_mode_18 == 1) {
            if (i == 0 || i == 3) {
                descriptor->colors[base + 1] = self->color_a_1c[1];
                descriptor->colors[base + 2] = self->color_a_1c[2];
                descriptor->colors[base + 3] = self->color_a_1c[3];
            } else {
                descriptor->colors[base + 1] = self->color_b_20[1];
                descriptor->colors[base + 2] = self->color_b_20[2];
                descriptor->colors[base + 3] = self->color_b_20[3];
            }
        } else {
            descriptor->colors[base + 3] = 0xff;
            descriptor->colors[base + 2] = 0xff;
            descriptor->colors[base + 1] = 0xff;
        }

        if (self->color_scale_14 == 1) {
            scale = 0.003921569f * (f32)color;
            descriptor->colors[base + 1] =
                (u8)((f32)descriptor->colors[base + 1] * scale);
            descriptor->colors[base + 2] =
                (u8)((f32)descriptor->colors[base + 2] * scale);
            descriptor->colors[base + 3] =
                (u8)((f32)descriptor->colors[base + 3] * scale);
        }
        /* skies: the bytes above are A, R, G, B in retail memory order; battle_effect_quad_build
         * reads each vertex colour as one u32, so store the word. */
        colors[i] = (u32)descriptor->colors[base] << 24 | (u32)descriptor->colors[base + 1] << 16 |
                    (u32)descriptor->colors[base + 2] << 8 | descriptor->colors[base + 3];
    }

    if (self->texture_28 != 0) {
        texture_index = self->index_08;
        count = *(u32 *)((u8 *)self->texture_28 + 4);

        if (count <= (u32)texture_index) {
            texture_index = (s16)(count - 1);
        }
        render_texture_select_list(self->texture_28);
        render_texture_bind_current_list(texture_index);
        if (self->offset_x_24 < -256) {
            self->offset_x_24 = 255;
        }
        if (self->offset_x_24 > 255) {
            self->offset_x_24 = -256;
        }
        if (self->offset_y_26 < -256) {
            self->offset_y_26 = 255;
        }
        if (self->offset_y_26 > 255) {
            self->offset_y_26 = -256;
        }
        descriptor->rotations[0] = self->x_0A + self->offset_x_24;
        descriptor->rotations[1] = self->z_0E - self->offset_y_26;
        descriptor->rotations[2] = self->y_0C + self->offset_x_24;
        descriptor->rotations[3] = self->z_0E - self->offset_y_26;
        descriptor->rotations[4] = self->y_0C + self->offset_x_24;
        descriptor->rotations[5] = self->w_10 - self->offset_y_26;
        descriptor->rotations[6] = self->x_0A + self->offset_x_24;
        descriptor->rotations[7] = self->w_10 - self->offset_y_26;
    }

    call_arg = 0x00084000;
    if (blend_mode == 1) {
        call_arg = draw | 0x00080000;
    }
    call_arg |= SKIES_STRIP_OF_RIBBON; /* port: under the real clouds it is drawn after them */

    if (self->texture_28 != 0) {
        battle_effect_quad_build(self->texture_28, texture_index, descriptor, 1,
                    (void *)(__INTPTR_TYPE__)call_arg);
    } else {
        battle_effect_quad_build(self->texture_28, texture_index, descriptor, 0,
                    (void *)(__INTPTR_TYPE__)call_arg);
    }
}

/* --- 0x800A25E0: effect quad from its draw input --- */

/*
 * Departure from the decomp: the draw input lives inside a
 * retail-layout record (the pose context or snapshot at +0x70, the runtime state at
 * +0x40), so its texture list word (+0x1C) holds a guest address (putmodel_ex_params_from_settings and
 * snapshot_fill_draw_input copy the actor's +0x100 slot into it), read with HOST(); the decomp's
 * pointer read 8 bytes there. The quad colour is built byte by byte in retail order
 * (alpha, red, green, blue) and read back as one word; that word is the packed ARGB
 * value, not the host's view of the bytes, or the alpha lands in blue on a
 * little-endian host and fading effects draw yellow.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009.
 */

/*
 * effect_quad_draw_input: draws an effect quad from its draw input.
 *
 * Game: fading effect quads of field and battle effects (the input sits in the pose context,
 *   snapshot or runtime state of the effect record).
 * In: the draw input (colour bytes alpha, red, green, blue; texture list word +0x1C, a guest
 *   address); three more pointers.
 * Out: nothing.
 * Side effects: binds the texture and draws the quad through effect_draw_textured_strip in the colour's
 *   packed ARGB word.
 * Confirmed: read from code; fixed in PR #23, the first round of the colour hunt
 *   (the development notes), with the opening's clouds drawing yellow as the
 *   symptom of that round.
 * Port (--weather): on map 247 a grey picture added to the scene (the puffs round Bluheim, smoke) is darkened by
 *   skies_mist_shade in a storm; the fire and the glows there are coloured or blended (Mac, 2027-01-01, docs/real-clouds.md).
 */
void effect_quad_draw_input(EffectQuadDrawInputInput *input, void *position, void *angles, void *draw_flags) {
    f32 x;
    f32 y;
    u8 first_color;
    EffectQuadDrawInputColor color;
    EffectQuadDrawInputRecord records[4];

    x = 0.5f * input->width_00;
    y = 0.5f * input->height_04;
    first_color = input->color_14[0];
    color.bytes[0] = first_color;
    if (input->color_type_10 != 0) {
        color.bytes[1] = input->color_14[1];
        color.bytes[2] = input->color_14[2];
        color.bytes[3] = input->color_14[3];
    } else {
        color.bytes[3] = 0xff;
        color.bytes[2] = 0xff;
        color.bytes[1] = 0xff;
    }

    if (input->color_scale_0c != 0) {
        f32 scale = 0.003921569f * (f32)first_color;
        color.bytes[1] = (u8)((f32)color.bytes[1] * scale);
        color.bytes[2] = (u8)((f32)color.bytes[2] * scale);
        color.bytes[3] = (u8)((f32)color.bytes[3] * scale);
    }

    /* skies: the word the records take is the packed ARGB value of the bytes. */
    color.word = (u32)color.bytes[0] << 24 | (u32)color.bytes[1] << 16 | (u32)color.bytes[2] << 8 | color.bytes[3];

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_current_translate(position);
    render_matrix_current_rotate_euler(angles, 1);

    if (((EffectQuadDrawInputResource *)HOST(input->resource_1c)) != 0) {
        s16 index = input->index_08;
        if (((EffectQuadDrawInputResource *)HOST(input->resource_1c))->count_04 <= index) {
            index = ((EffectQuadDrawInputResource *)HOST(input->resource_1c))->count_04 - 1;
        }
        render_texture_select_list(((EffectQuadDrawInputResource *)HOST(input->resource_1c)));
        render_texture_bind_current_list(index);
        if (skies_mist_shade < 256 && skies_mist_left_out() && skies_scene_added_light() &&
            skies_list_texture_grey((unsigned int)index)) {
            /* port: mist, smoke and puffs drawn after a storm's clouds, which darken only what is behind them */
            color.word = (color.word & 0xFF000000) | (((color.word >> 16 & 0xFF) * skies_mist_shade >> 8) << 16) |
                         (((color.word >> 8 & 0xFF) * skies_mist_shade >> 8) << 8) |
                         ((color.word & 0xFF) * skies_mist_shade >> 8);
        }

        {
            f32 tex_coord = 1.0f;
            f32 base_coord = 0.0f;

            records[3].x = x;
            records[2].x = x;
            x *= -1.0f;
            records[2].y = y;
            records[0].y = y;
            y *= -1.0f;
            records[2].t = base_coord;
            records[0].t = base_coord;
            records[1].s = base_coord;
            records[0].s = base_coord;
            records[3].t = tex_coord;
            records[1].t = tex_coord;
            records[3].s = tex_coord;
            records[2].s = tex_coord;
            records[1].z = base_coord;
            records[3].z = base_coord;
            records[2].z = base_coord;
            records[0].z = base_coord;
            records[1].x = x;
            records[0].x = x;
            records[1].y = y;
            records[3].y = y;
            records[3].color = color.word;
            records[2].color = color.word;
            records[1].color = color.word;
            records[0].color = color.word;
        }
        effect_draw_textured_strip(((EffectQuadDrawInputResource *)HOST(input->resource_1c)), index, records, 4, 1, draw_flags);
    }
    render_matrix_pop();
}

/* --- 0x800A2830: effect quad with a texture offset --- */

/*
 * Departure from the decomp: the draw input lives inside a
 * retail-layout record (the pose context or snapshot at +0x70, the runtime state at
 * +0x40), so its texture list word (+0x1C) holds a guest address (putmodel_ex_params_from_settings and
 * snapshot_fill_draw_input copy the actor's +0x100 slot into it), read with HOST(); the decomp's
 * pointer read 8 bytes there. The quad colour is built byte by byte in retail order
 * (alpha, red, green, blue) and drawn as one word, the packed ARGB value of those
 * bytes (as in effect_quad_draw_input).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009.
 */

/*
 * effect_quad_draw_offset: draws an effect quad with a texture offset from its draw input.
 *
 * Game: fading effect quads with a scrolling texture (same draw input as effect_quad_draw_input).
 * In: the draw input (colour bytes alpha, red, green, blue; texture list word +0x1C, a guest
 *   address); two more pointers.
 * Out: nothing.
 * Side effects: binds the texture and draws through the quad emitter primitive_textured_strip_3d or
 *   primitive_coloured_strip_3d in the colour's packed ARGB word.
 * Confirmed: read from code; fixed in PR #23, the first round of the colour hunt;
 *   the development notes.
 */
void effect_quad_draw_offset(EffectQuadDrawOffsetInput *input, void *position, void *angles)
{
    f32 x;
    f32 y;
    u8 first_color;
    EffectQuadDrawInputColor color;
    ColouredVertex vertices[4];
    EffectQuadDrawInputRecord records[4];
    s16 index;
    f32 saved;

    x = 0.5f * input->width_00;
    y = 0.5f * input->height_04;
    first_color = input->color_14[0];
    color.bytes[0] = first_color;
    if (input->color_type_10 == 1) {
        color.bytes[1] = input->color_14[1];
        color.bytes[2] = input->color_14[2];
        color.bytes[3] = input->color_14[3];
    } else {
        color.bytes[3] = 0xff;
        color.bytes[2] = 0xff;
        color.bytes[1] = 0xff;
    }

    if (input->color_scale_0c != 0) {
        f32 scale = 0.003921569f * (f32)first_color;
        color.bytes[1] = (u8)((f32)color.bytes[1] * scale);
        color.bytes[2] = (u8)((f32)color.bytes[2] * scale);
        color.bytes[3] = (u8)((f32)color.bytes[3] * scale);
    }
    /* skies: the word the vertices take is the packed ARGB value of the bytes. */
    color.word = (u32)color.bytes[0] << 24 | (u32)color.bytes[1] << 16 | (u32)color.bytes[2] << 8 | color.bytes[3];

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_current_translate(position);
    render_matrix_current_rotate_euler(angles, 1);

    if (((EffectQuadDrawInputResource *)HOST(input->resource_1c)) != 0) {
        index = input->index_08;
        if (((EffectQuadDrawInputResource *)HOST(input->resource_1c))->count_04 <= index) {
            index = ((EffectQuadDrawInputResource *)HOST(input->resource_1c))->count_04 - 1;
        }
        render_texture_select_list(((EffectQuadDrawInputResource *)HOST(input->resource_1c)));
        render_texture_bind_current_list(index);

        if (input->offset_x_18 == 0 && input->offset_y_1a == 0) {
            f32 base_coord = 0.0f;

            records[2].t = base_coord;
            records[0].t = base_coord;
            records[1].s = base_coord;
            records[0].s = base_coord;
            records[3].t = 1.0f;
            records[1].t = 1.0f;
            records[3].s = 1.0f;
            records[2].s = 1.0f;
        } else {
            f32 one;
            f32 u;
            f32 v;

            if (input->offset_x_18 < -256) {
                input->offset_x_18 = 255;
            } else if (input->offset_x_18 > 255) {
                input->offset_x_18 = -256;
            }
            if (input->offset_y_1a < -256) {
                input->offset_y_1a = 255;
            } else if (input->offset_y_1a > 255) {
                input->offset_y_1a = -256;
            }
            one = 1.0f;
            u = 0.003921569f * (f32)input->offset_x_18;
            v = 0.003921569f * (f32)-input->offset_y_1a;
            records[1].s = u;
            records[0].s = u;
            records[3].s = one + u;
            records[2].s = records[3].s;
            records[2].t = v;
            records[0].t = v;
            records[3].t = one + v;
            records[1].t = records[3].t;
        }

        if (input->mode_0a != 0) {
        switch (input->mode_0a) {
        case 1:
            saved = records[0].s;
            records[0].s = records[2].s;
            records[2].s = saved;
            saved = records[3].s;
            records[3].s = records[1].s;
            records[1].s = saved;
            break;
        case 2:
            saved = records[0].t;
            records[0].t = records[1].t;
            records[1].t = saved;
            saved = records[3].t;
            records[3].t = records[2].t;
            records[2].t = saved;
            break;
        case 3:
        {
            f32 saved_t;
            f32 saved_s;

            saved_s = records[0].s;
            saved_t = records[0].t;
            records[0].s = records[1].s;
            records[1].s = records[3].s;
            records[3].s = records[2].s;
            records[2].s = saved_s;
            records[0].t = records[1].t;
            records[1].t = records[3].t;
            records[3].t = records[2].t;
            records[2].t = saved_t;
            break;
        }
        case 4:
            saved = records[0].s;
            records[0].s = records[3].s;
            records[3].s = saved;
            saved = records[1].s;
            records[1].s = records[2].s;
            records[2].s = saved;
            saved = records[0].t;
            records[0].t = records[3].t;
            records[3].t = saved;
            saved = records[1].t;
            records[1].t = records[2].t;
            records[2].t = saved;
            break;
        case 5:
        {
            f32 saved_t;
            f32 saved_s;

            saved_s = records[0].s;
            saved_t = records[0].t;
            records[0].s = records[2].s;
            records[2].s = records[3].s;
            records[3].s = records[1].s;
            records[1].s = saved_s;
            records[0].t = records[2].t;
            records[2].t = records[3].t;
            records[3].t = records[1].t;
            records[1].t = saved_t;
            break;
        }
        }
        }

        {
            f32 neg_y;
            f32 neg_x;
            f32 base;

            neg_x = -x;
            base = 0.0f;
            neg_y = -y;
            records[1].z = base;
            records[3].z = base;
            records[2].z = base;
            records[0].z = base;
            records[1].x = neg_x;
            records[0].x = neg_x;
            records[2].y = y;
            records[0].y = y;
            records[3].x = x;
            records[2].x = x;
            records[1].y = neg_y;
            records[3].y = neg_y;
        }
        records[3].color = color.word;
        records[2].color = color.word;
        records[1].color = color.word;
        records[0].color = color.word;
        render_set_depth_test(0, 3, 0);
        primitive_textured_strip_3d(records, 4, 1);
        render_set_depth_test(1, 3, 1);
    } else {
        {
            f32 neg_y;
            f32 neg_x;
            f32 base;

            neg_x = -x;
            base = 0.0f;
            neg_y = -y;
            vertices[1].position.z = base;
            vertices[3].position.z = base;
            vertices[2].position.z = base;
            vertices[0].position.z = base;
            vertices[1].position.x = neg_x;
            vertices[0].position.x = neg_x;
            vertices[2].position.y = y;
            vertices[0].position.y = y;
            vertices[3].position.x = x;
            vertices[2].position.x = x;
            vertices[1].position.y = neg_y;
            vertices[3].position.y = neg_y;
        }
        vertices[3].color = color.word;
        vertices[2].color = color.word;
        vertices[1].color = color.word;
        vertices[0].color = color.word;
        render_set_depth_test(0, 3, 0);
        primitive_coloured_strip_3d(vertices, 4, 1);
        render_set_depth_test(1, 3, 1);
    }
    render_matrix_pop();
}

/* --- 0x800A2D2C: sized effect quad with a scrolling, flippable texture --- */

/*
 * Departure from the decomp: the draw input lives inside a
 * retail-layout record (the pose context or snapshot at +0x70, the runtime state at
 * +0x40), so its texture list word (+0x1C) holds a guest address (putmodel_ex_params_from_settings and
 * snapshot_fill_draw_input copy the actor's +0x100 slot into it), read with HOST(); the decomp's
 * pointer read 8 bytes there. The four vertex colours are built byte by byte in
 * retail order (alpha, red, green, blue) and read back by battle_effect_quad_build/battle_draw_source_quad as
 * u32 words, so each is stored as the packed ARGB word; read as bytes on a
 * little-endian host, the alpha landed in blue and fading effects drew yellow.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009.
 */

static inline void effect_quad_draw_scrolling_swap(EffectQuadDrawFullscreenInput *descriptor, s32 a, s32 b)
{
    EffectQuadDrawScrollingPair saved = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[a];

    ((EffectQuadDrawScrollingPair *)descriptor->rotations)[a] = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[b];
    ((EffectQuadDrawScrollingPair *)descriptor->rotations)[b] = saved;
}

static inline void effect_quad_draw_scrolling_rotate(EffectQuadDrawFullscreenInput *descriptor, s32 a, s32 b, s32 c, s32 d)
{
    EffectQuadDrawScrollingPair saved = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[a];

    ((EffectQuadDrawScrollingPair *)descriptor->rotations)[a] = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[b];
    ((EffectQuadDrawScrollingPair *)descriptor->rotations)[b] = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[c];
    ((EffectQuadDrawScrollingPair *)descriptor->rotations)[c] = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[d];
    ((EffectQuadDrawScrollingPair *)descriptor->rotations)[d] = saved;
}

/*
 * effect_quad_draw_scrolling: draws a sized effect quad with a scrolling, flippable texture.
 *
 * Game: fading effect sprites (same draw input as effect_quad_draw_input).
 * In: the draw state (width +0x00, height +0x04, corner mode +0x0A, colour mode +0x10, colour
 *   scaling +0x0C, colour bytes +0x14, UV scroll +0x18/+0x1A); a position; angles; mode
 *   arguments.
 * Out: nothing.
 * Side effects: wraps the UV scroll into -256..255; corner modes 1-5 flip or rotate the
 *   texture corners; draws through battle_effect_quad_build, with the four vertex colours (the alpha with
 *   the draw state's colour, or white, optionally scaled by the alpha) stored as packed ARGB
 *   words.
 * Confirmed: read from code; fixed in PR #23, the first round of the colour hunt;
 *   the development notes.
 */
void effect_quad_draw_scrolling(DrawInput *self, f32 *position, u32 *angles, void *angle_z, void *unused4, u32 draw_flags, s32 additive_flag) {
    EffectQuadDrawFullscreenInput input;
    EffectQuadDrawScrollingPair saved;
    f32 vertices[12];
    u32 colors[4];
    s16 rotations[8];
    s32 base;
    s32 i;
    EffectQuadDrawFullscreenInput *descriptor;
    s16 texture_index;
    f32 depth;
    f32 neg_width;
    f32 neg_height;
    f32 half_width;
    f32 half_height;
    s32 count;
    u32 call_arg;

    descriptor = &input;
    descriptor->positions = vertices;
    descriptor->colors = (u8 *)colors;
    descriptor->rotations = rotations;
    descriptor->count = 4;

    if (self->spin_x_18 < -256) {
        self->spin_x_18 = 255;
    }
    if (self->spin_x_18 > 255) {
        self->spin_x_18 = -256;
    }
    if (self->spin_y_1A < -256) {
        self->spin_y_1A = 255;
    }
    if (self->spin_y_1A > 255) {
        self->spin_y_1A = -256;
    }

    half_width = 0.5f * self->width;
    half_height = 0.5f * self->height;
    depth = 0.0f;
    neg_width = -half_width;
    neg_height = -half_height;

    descriptor->positions[0] = neg_width;
    descriptor->positions[1] = half_height;
    descriptor->positions[2] = depth;
    descriptor->rotations[0] = self->spin_x_18;
    descriptor->rotations[1] = -self->spin_y_1A;
    descriptor->positions[3] = half_width;
    descriptor->positions[4] = half_height;
    descriptor->positions[5] = depth;
    descriptor->rotations[2] = self->spin_x_18 + 255;
    descriptor->rotations[3] = -self->spin_y_1A;
    descriptor->positions[6] = half_width;
    descriptor->positions[7] = neg_height;
    descriptor->positions[8] = depth;
    descriptor->rotations[4] = self->spin_x_18 + 255;
    descriptor->rotations[5] = 255 - self->spin_y_1A;
    descriptor->positions[9] = neg_width;
    descriptor->positions[10] = neg_height;
    descriptor->positions[11] = depth;
    descriptor->rotations[6] = self->spin_x_18;
    descriptor->rotations[7] = 255 - self->spin_y_1A;

    if (self->mode != 0) {
    switch (self->mode) {
    case 1:
        saved = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[0];
        ((EffectQuadDrawScrollingPair *)descriptor->rotations)[0] = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[1];
        ((EffectQuadDrawScrollingPair *)descriptor->rotations)[1] = saved;
        saved = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[3];
        ((EffectQuadDrawScrollingPair *)descriptor->rotations)[3] = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[2];
        ((EffectQuadDrawScrollingPair *)descriptor->rotations)[2] = saved;
        break;
    case 2:
        saved = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[0];
        ((EffectQuadDrawScrollingPair *)descriptor->rotations)[0] = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[3];
        ((EffectQuadDrawScrollingPair *)descriptor->rotations)[3] = saved;
        saved = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[1];
        ((EffectQuadDrawScrollingPair *)descriptor->rotations)[1] = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[2];
        ((EffectQuadDrawScrollingPair *)descriptor->rotations)[2] = saved;
        break;
    case 3:
        saved = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[0];
        ((EffectQuadDrawScrollingPair *)descriptor->rotations)[0] = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[3];
        ((EffectQuadDrawScrollingPair *)descriptor->rotations)[3] = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[2];
        ((EffectQuadDrawScrollingPair *)descriptor->rotations)[2] = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[1];
        ((EffectQuadDrawScrollingPair *)descriptor->rotations)[1] = saved;
        break;
    case 4:
        saved = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[0];
        ((EffectQuadDrawScrollingPair *)descriptor->rotations)[0] = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[2];
        ((EffectQuadDrawScrollingPair *)descriptor->rotations)[2] = saved;
        saved = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[1];
        ((EffectQuadDrawScrollingPair *)descriptor->rotations)[1] = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[3];
        ((EffectQuadDrawScrollingPair *)descriptor->rotations)[3] = saved;
        break;
    case 5:
        saved = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[0];
        ((EffectQuadDrawScrollingPair *)descriptor->rotations)[0] = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[1];
        ((EffectQuadDrawScrollingPair *)descriptor->rotations)[1] = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[2];
        ((EffectQuadDrawScrollingPair *)descriptor->rotations)[2] = ((EffectQuadDrawScrollingPair *)descriptor->rotations)[3];
        ((EffectQuadDrawScrollingPair *)descriptor->rotations)[3] = saved;
        break;
    }
    }

    for (i = 0, base = 0; i < 4; base += 4, i++) {
        descriptor->colors[base] = self->color[0];
        if (self->color_mode == 1) {
            descriptor->colors[base + 1] = self->color[1];
            descriptor->colors[base + 2] = self->color[2];
            descriptor->colors[base + 3] = self->color[3];
        } else {
            descriptor->colors[base + 3] = 0xff;
            descriptor->colors[base + 2] = 0xff;
            descriptor->colors[base + 1] = 0xff;
        }
        if (self->additive_0C == 1) {
            descriptor->colors[base + 1] =
                (u8)(0.003921569f * (f32)(self->color[0] * descriptor->colors[base + 1]));
            descriptor->colors[base + 2] =
                (u8)(0.003921569f * (f32)(self->color[0] * descriptor->colors[base + 2]));
            descriptor->colors[base + 3] =
                (u8)(0.003921569f * (f32)(self->color[0] * descriptor->colors[base + 3]));
        }
        /* skies: the bytes above are A, R, G, B in retail memory order; battle_effect_quad_build
         * and battle_draw_source_quad read each vertex colour as one u32, so store the word. */
        colors[i] = (u32)descriptor->colors[base] << 24 | (u32)descriptor->colors[base + 1] << 16 |
                    (u32)descriptor->colors[base + 2] << 8 | descriptor->colors[base + 3];
    }

    if (HOST(self->texture) != 0) {
        texture_index = self->index_s16;
        count = *(u32 *)((u8 *)HOST(self->texture) + 4);
        if (count <= (u32)texture_index) {
            texture_index = (s16)(count - 1);
        }
        render_texture_select_list(HOST(self->texture));
        render_texture_bind_current_list(texture_index);
    }

    render_matrix_push_copy(0);
    ((void (*)(s32, f32, f32, f32))render_matrix_translate)(0, position[0], position[1], position[2]);
    render_matrix_rotate_yxz(0, angles[0], angles[1], angle_z);

    call_arg = 0x00085000;
    if (additive_flag == 1) {
        call_arg = draw_flags | 0x00080000;
    }

    if (HOST(self->texture) != 0) {
        battle_effect_quad_build(HOST(self->texture), texture_index, descriptor, 1, (void *)(__INTPTR_TYPE__)call_arg);
    } else {
        battle_effect_quad_build(HOST(self->texture), texture_index, descriptor, 0, (void *)(__INTPTR_TYPE__)call_arg);
    }
    render_matrix_pop_several(1);
}

/* --- 0x800A322C: camera-facing scrolling effect sprite --- */

/*
 * Departure from the decomp: the four vertex colours are built byte by byte in retail order
 * (alpha, red, green, blue) and read back by battle_effect_quad_build as u32 words, so each is
 * stored as the packed ARGB word; read as bytes on a little-endian host, the alpha
 * landed in blue and fading sprites drew yellow.
 * Port rule: preserve retail ABI and data assumptions (endianness); "Packed
 * color conversion and equality contracts".
 */

/*
 * effect_sprite_draw_facing: draws a sized, scrolling effect sprite facing the camera.
 *
 * Game: fading billboard sprites of effects.
 * In: the sprite's draw state (colours, fade, size, scroll, texture list); a position; mode
 *   arguments.
 * Out: nothing.
 * Side effects: binds the texture frame, places the sprite at the position (render_matrix_translate)
 *   and draws through battle_effect_quad_build with packed ARGB corner colours.
 * Confirmed: read from code; a plain decomp unit that kept the colour bug after PR #23, found
 *   in the third round of the colour hunt; the development notes.
 */
void effect_sprite_draw_facing(RenderParams *self, f32 *position, void *angle_z, void *unused3, u32 draw_flags, s32 additive_flag) {
    EffectQuadDrawFullscreenInput input;
    f32 vertices[12];
    u32 colors[4];
    s16 rotations[8];
    s32 base;
    s32 i;
    u32 angle_a;
    u32 angle_b;
    EffectQuadDrawFullscreenInput *descriptor;
    s16 texture_index;
    f32 depth;
    f32 neg_width;
    f32 neg_height;
    f32 half_width;
    f32 half_height;
    s32 count;
    u32 call_arg;

    descriptor = &input;
    descriptor->positions = vertices;
    descriptor->colors = (u8 *)colors;
    descriptor->rotations = rotations;
    descriptor->count = 4;
    angle_a = (*(LiveCamera *)&live_camera).rotation_x;
    angle_b = (*(LiveCamera *)&live_camera).rotation_y;
    if (skies_facing_on) { /* photo mode */
        skies_facing_taken(SKIES_FACING_CAMERA);
    }

    if (self->offset_x < -256) {
        self->offset_x = 255;
    }
    if (self->offset_x > 255) {
        self->offset_x = -256;
    }
    if (self->offset_y < -256) {
        self->offset_y = 255;
    }
    if (self->offset_y > 255) {
        self->offset_y = -256;
    }

    half_width = 0.5f * self->width;
    half_height = 0.5f * self->height;
    depth = 0.0f;
    neg_width = -half_width;
    neg_height = -half_height;

    descriptor->positions[0] = neg_width;
    descriptor->positions[1] = half_height;
    descriptor->positions[2] = depth;
    descriptor->rotations[0] = self->offset_x;
    descriptor->rotations[1] = -self->offset_y;
    descriptor->positions[3] = half_width;
    descriptor->positions[4] = half_height;
    descriptor->positions[5] = depth;
    descriptor->rotations[2] = self->offset_x + 255;
    descriptor->rotations[3] = -self->offset_y;
    descriptor->positions[6] = half_width;
    descriptor->positions[7] = neg_height;
    descriptor->positions[8] = depth;
    descriptor->rotations[4] = self->offset_x + 255;
    descriptor->rotations[5] = 255 - self->offset_y;
    descriptor->positions[9] = neg_width;
    descriptor->positions[10] = neg_height;
    descriptor->positions[11] = depth;
    descriptor->rotations[6] = self->offset_x;
    descriptor->rotations[7] = 255 - self->offset_y;

    for (i = 0, base = 0; i < 4; base += 4, i++) {
        descriptor->colors[base] = self->color[0];
        if (self->color_mode_10 == 1) {
            descriptor->colors[base + 1] = self->color[1];
            descriptor->colors[base + 2] = self->color[2];
            descriptor->colors[base + 3] = self->color[3];
        } else {
            descriptor->colors[base + 3] = 0xff;
            descriptor->colors[base + 2] = 0xff;
            descriptor->colors[base + 1] = 0xff;
        }
        if (self->color_scale_0C == 1) {
            descriptor->colors[base + 1] =
                (u8)(0.003921569f * (f32)(self->color[0] * descriptor->colors[base + 1]));
            descriptor->colors[base + 2] =
                (u8)(0.003921569f * (f32)(self->color[0] * descriptor->colors[base + 2]));
            descriptor->colors[base + 3] =
                (u8)(0.003921569f * (f32)(self->color[0] * descriptor->colors[base + 3]));
        }
        /* skies: the bytes above are A, R, G, B in retail memory order; battle_effect_quad_build
         * reads each vertex colour as one u32, so store the word. */
        colors[i] = (u32)descriptor->colors[base] << 24 | (u32)descriptor->colors[base + 1] << 16 |
                    (u32)descriptor->colors[base + 2] << 8 | descriptor->colors[base + 3];
    }

    if (self->texture_1C_20 != 0) {
        texture_index = self->index_08;
        count = *(u32 *)((u8 *)self->texture_1C_20 + 4);
        if (count <= (u32)texture_index) {
            texture_index = (s16)(count - 1);
        }
        render_texture_select_list(self->texture_1C_20);
        render_texture_bind_current_list(texture_index);
    }

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    ((void (*)(s32, f32, f32, f32))render_matrix_translate)(0, position[0], position[1], position[2]);
    render_matrix_rotate_yxz(0, angle_a, angle_b, angle_z);

    call_arg = 0x00084000;
    if (additive_flag == 1) {
        call_arg = draw_flags | 0x00080000;
    }

    if (self->texture_1C_20 != 0) {
        battle_effect_quad_build(self->texture_1C_20, texture_index, descriptor, 1, (void *)(__INTPTR_TYPE__)call_arg);
    } else {
        battle_effect_quad_build(self->texture_1C_20, texture_index, descriptor, 0, (void *)(__INTPTR_TYPE__)call_arg);
    }
    render_matrix_pop();
}

/* --- 0x800A35E0: state of an object's attached child as a code --- */

/*
 * attached_child_state_code: state of an object's attached child as a code.
 *
 * Game: 0 for child state 1, 1 for state 2, 2 for anything else or no child.
 * In: the object.
 * Out: 0, 1 or 2.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int attached_child_state_code(AttachedChildStateCodeObject *object) {
    if (object != 0 && object->state_1D8 != 0 &&
        ((AttachedChildStateCodeState *)skies_host_address(object->state_1D8))->child_04 != 0) {
        switch (((AttachedChildStateCodeChild *)skies_host_address(((AttachedChildStateCodeState *)skies_host_address(object->state_1D8))->child_04))->state_19) {
        case 1:
            return 0;
        case 2:
            return 1;
        default:
            return 2;
        }
    }

    return 2;
}

/* --- 0x800A363C: clear the actor pose cache --- */

/*
 * Departure from the decomp: the cache
 * actor_pose_cache has the host layout of src/game/field/fn_800A0028.c (AttachedActorPoseCache), its
 * first two words host pointers (the anchor's resource and object), so they are
 * cleared as null pointers and every later field at its host place. The decomp's
 * all-4-byte view put its twelve words at retail +0x00..+0x2C, which on the host
 * clears the pointers through ints and misses the object float and word that the
 * pointers moved to host +0x30 and +0x34.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Zeroes the cached resource, object, resource id and mode, the position (f32) and
 * rotation (s32) triples, the object float and word, and the update counter
 * actor_pose_cache_users (attached_actor_pose inlines the same body).
 */

/* AttachedActorPoseCache (src/game/field/fn_800A0028.c). */

void actor_pose_cache_clear(void) {
    ActorPoseCacheClearCache *state = &(*(ActorPoseCacheClearCache *)&actor_pose_cache);
    int zero = 0;
    float fzero = 0.0f;

    state->resource = 0;
    state->object = 0;
    state->mode = zero;
    state->resource_id = zero;
    state->position.z = fzero;
    state->position.y = fzero;
    state->position.x = fzero;
    state->rotation.z = zero;
    state->rotation.y = zero;
    state->rotation.x = zero;
    state->object_word = zero;
    state->object_float = fzero;
    actor_pose_cache_users = zero;
}

/* --- 0x800A3680: kill and restart the switch-linked objects --- */

/*
 * Departure from the decomp: the owner and the objects of the linked tasks (0x270-byte actor payloads)
 * keep their retail layout, so the owner's field record slot (+0x1C8) holds a guest
 * address (guest.h), read through HOST(), and so does the record's parameter list
 * (+0x10, model_data.h); the decomp's 8-byte record pointer put the route base at host
 * +0x1E0. The route base (+0x1DC) is a u32 id added to each entry's offset, which the
 * decomp routed through a `u8 *`; it is now added as a u32. The tasks from field_index_spawned_object
 * have the host header (task.h): state at +0x19, object in slot 0 at host +0x28. The
 * linked object's script state (+0x1D8) is a guest address too; the state's task
 * (+0x04) is the object's own task, whose callback (host +0x00) is a host function
 * pointer called with the task.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * For each (offset, route) pair of the parameter list resolves the task of route base
 * + offset; when its object is ready (+0x26C == 1) sets the task to state 0xFF and
 * runs its callback once (the teardown), then, when attached_child_state_code accepts the object,
 * marks it handled (+0x1FB) and restarts the task (state 1). Resets the owner's
 * current index (+0x1FC).
 */

void switch_objects_kill_restart(SwitchObjectsKillRestartOwner *owner) {
    SwitchObjectsKillRestartList *list;
    SwitchObjectsKillRestartShip *ship;
    s32 limit;
    SwitchObjectsKillRestartEntry *entry;
    s32 i;
    u32 route_base;
    SwitchObjectsKillRestartResource *resource;
    SwitchObjectsKillRestartState *state;

    list = (SwitchObjectsKillRestartList *)HOST(((SwitchObjectsKillRestartGroup *)HOST(owner->group_1C8))->list_10);
    if (list != 0) {
        route_base = owner->route_base_1DC;
        entry = list->entries;
        limit = list->count;
        limit--;
        owner->current_1FC = 0;
        i = 1;
        for (; i < limit; entry++, i += 2) {
            ship = field_index_spawned_object(route_base + entry->resource_id);
            if (ship != 0) {
                resource = ship->resource_24;
                if (resource->ready_26C == 1) {
                    state = (SwitchObjectsKillRestartState *)HOST(resource->state_1D8);
                    ship->state_19 = 0xFF;
                    ((void (*)(SwitchObjectsKillRestartShip *))((SkiesTask *)HOST(state->callback_04))->callback)(ship);
                    if (attached_child_state_code(resource) == 1) {
                        ship->resource_24->handled_1FB = 1;
                        ship->state_19 = 1;
                    }
                }
            }
        }
    }
}

/* --- 0x800A3744: restart the switch-linked objects --- */

/*
 * Departure from the decomp: the
 * owner and the objects of the linked tasks (0x270-byte actor payloads) keep their
 * retail layout, so the owner's field record slot (+0x1C8) holds a guest address
 * (guest.h), read through HOST(), and so does the record's parameter list (+0x10,
 * model_data.h); the decomp's 8-byte record pointer put the route base at host +0x1E0.
 * The route base (+0x1DC) is a u32 id added to each entry's offset, which the decomp
 * routed through a `u8 *`; it is now added as a u32. The tasks from field_index_spawned_object have
 * the host header (task.h): state at +0x19, object in slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * For each (offset, route) pair of the parameter list resolves the task of route base
 * + offset; when its object is ready (+0x26C == 1) and attached_child_state_code accepts it, marks
 * it handled (+0x1FB) and restarts the task (state 1). Resets the owner's current
 * index (+0x1FC).
 */

void switch_objects_restart(SwitchObjectsRestartOwner *owner) {
    SwitchObjectsKillRestartList *list;
    SwitchObjectsKillRestartShip *ship;
    u8 one;
    s32 limit;
    SwitchObjectsKillRestartEntry *entry;
    s32 i;
    u32 route_base;

    list = (SwitchObjectsKillRestartList *)HOST(((SwitchObjectsKillRestartGroup *)HOST(owner->group_1C8))->list_10);
    if (list != 0) {
        route_base = owner->route_base_1DC;
        entry = list->entries;
        limit = list->count;
        limit--;
        owner->current_1FC = 0;
        one = 1;
        i = 1;
        for (; i < limit; entry++, i += 2) {
            ship = field_index_spawned_object(route_base + entry->resource_id);
            if (ship != 0) {
                if (ship->resource_24->ready_26C == 1 &&
                    attached_child_state_code(ship->resource_24) == 1) {
                    ship->resource_24->handled_1FB = one;
                    ship->state_19 = one;
                }
            }
        }
    }
}

/* --- 0x800A37E8: advance the switch-linked objects of the current step --- */

/*
 * Departure from the decomp: the owner and the objects of the linked tasks (0x270-byte actor
 * payloads) keep their retail layout, so the owner's field record slot (+0x1C8) holds
 * a guest address (guest.h), read through HOST(), and so does the record's parameter
 * list (+0x10, model_data.h); the decomp's 8-byte record pointer put the route base at
 * host +0x1E0. The route base (+0x1DC) is a u32 id added to each entry's offset, which
 * the decomp routed through a `u8 *`; it is now added as a u32. The tasks from
 * field_index_spawned_object have the host header (task.h): state at +0x19, object in slot 0 at host
 * +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * For each (offset, route) pair of the parameter list whose route is the owner's
 * current step (+0x1FC), resolves the task of route base + offset and, when its object
 * is ready (+0x26C == 1) and the task is in state 1, marks the object (+0x1FA) and
 * moves the task to state 2. At the last step (+0x1FE) resets the step and returns
 * whether the list's state word is 0; otherwise advances the step and returns 1.
 * Returns 0 without a list.
 */

s32 switch_objects_advance(SwitchObjectsAdvanceOwner *owner) {
    s32 limit;
    SwitchObjectsKillRestartEntry *entry;
    u32 route_base;
    SwitchObjectsKillRestartList *list;
    s32 i;
    SwitchObjectsAdvanceShip *ship;
    SwitchObjectsAdvanceResource *resource;
    u32 active;

    list = (SwitchObjectsKillRestartList *)HOST(((SwitchObjectsKillRestartGroup *)HOST(owner->group_1C8))->list_10);
    if (list == 0) {
        return 0;
    }

    entry = list->entries;
    route_base = owner->route_base_1DC;
    i = 1;
    limit = list->count - 1;
    for (; i < limit; entry++, i += 2) {
        u32 offset = entry->resource_id;

        if (offset != 0 && owner->current_1FC == entry->route_id) {
            ship = field_index_spawned_object(route_base + offset);
            if (ship != 0) {
                resource = ship->resource_24;
                active = (u32)__cntlzw(1 - resource->ready_26C) >> 5;
                if (active && ship->state_19 == 1) {
                    resource->handled_1FA = 1;
                    ship->state_19 = 2;
                }
            }
        }
    }

    if (owner->current_1FC == owner->limit_1FE) {
        owner->current_1FC = 0;
        return list->state == 0;
    }

    owner->current_1FC++;
    return 1;
}

/* --- 0x800A38E4: advance the switch-linked objects of the current step --- */

/*
 * Departure from the decomp: the owner and the objects of the linked tasks (0x270-byte actor
 * payloads) keep their retail layout, so the owner's field record slot (+0x1C8) holds
 * a guest address (guest.h), read through HOST(), and so does the record's parameter
 * list (+0x10, model_data.h); the decomp's 8-byte record pointer put the route base at
 * host +0x1E0. The route base (+0x1DC) is a u32 id added to each entry's offset, which
 * the decomp routed through a `u8 *`; it is now added as a u32. The tasks from
 * field_index_spawned_object have the host header (task.h): state at +0x19, object in slot 0 at host
 * +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * For each (offset, route) pair of the parameter list whose route is the owner's
 * current step (+0x1FC), resolves the task of route base + offset and, when its object
 * is ready (+0x26C == 1) and the task is in state 1, marks the object (+0x1FA) and
 * moves the task to state 2. At the last step (+0x1FE) resets the step and returns
 * whether the list's state word is 0; otherwise advances the step and returns 1.
 * Returns 0 without a list.
 */

s32 switch_objects_advance_twin(SwitchObjectsAdvanceOwner *owner) {
    s32 limit;
    SwitchObjectsKillRestartEntry *entry;
    u32 route_base;
    SwitchObjectsKillRestartList *list;
    s32 i;
    SwitchObjectsAdvanceShip *ship;
    SwitchObjectsAdvanceResource *resource;
    u32 active;

    list = (SwitchObjectsKillRestartList *)HOST(((SwitchObjectsKillRestartGroup *)HOST(owner->group_1C8))->list_10);
    if (list == 0) {
        return 0;
    }

    entry = list->entries;
    route_base = owner->route_base_1DC;
    i = 1;
    limit = list->count - 1;
    for (; i < limit; entry++, i += 2) {
        u32 offset = entry->resource_id;

        if (offset != 0 && owner->current_1FC == entry->route_id) {
            ship = field_index_spawned_object(route_base + offset);
            if (ship != 0) {
                resource = ship->resource_24;
                active = (u32)__cntlzw(1 - resource->ready_26C) >> 5;
                if (active && ship->state_19 == 1) {
                    resource->handled_1FA = 1;
                    ship->state_19 = 2;
                }
            }
        }
    }

    if (owner->current_1FC == owner->limit_1FE) {
        owner->current_1FC = 0;
        return list->state == 0;
    }

    owner->current_1FC++;
    return 1;
}

/* --- 0x800A39E0: sequence task with a kind-9 sync record --- */

#define SYNC_SEQUENCE_TASK_GROUP(child) ((SyncSequenceTaskGroup *)HOST((child)->group_1C8))

/*
 * Departure from the decomp: the field message queue field_message_queue keeps its retail 0x10-byte records of four u32
 * words, so the posted object at +0x0C is a guest address (guest.h), as script_command_post_object
 * posts it, instead of a pointer that would make the record 0x18 bytes on a 64-bit
 * host. The kind-9 object keeps its retail header: +0x00 the state word and +0x04 the
 * task record's index, which script_command_parse stores there and script_task_destruct takes as an s32;
 * the decomp's `void *` would read +0x08 on the host. The task's object (a 0x270-byte
 * actor payload) keeps its retail layout too, so its field record (+0x1C8) and field
 * file (+0x1CC) slots hold guest addresses, read through HOST(), and so does the
 * record's parameter list (+0x10, model_data.h); the decomp's 8-byte pointers put the
 * step index and limit at host +0x200/+0x202. The task has the host header (task.h):
 * flags +0x18, state +0x19, object in slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Initializes the sequence bound and resource state and falls through to setup, which
 * polls the kind-9 record: it marks the object finished, destroys its task for
 * statuses below 3 (script_task_destruct) and moves to state 2 or resets the child by status,
 * then runs script_actor_step outside route ids 500..599. State 2 updates the sequence and
 * follows actor_poll_sync_record's status; the remaining states release.
 */

static inline void initialize_sequence_bounds(SyncSequenceTaskChild *child) {
    SyncSequenceTaskList *list;
    SyncSequenceTaskEntry *entry;
    u32 max;
    s32 limit;
    s32 i;

    max = 0;
    child->index_1FC = 0;
    list = (SyncSequenceTaskList *)HOST(SYNC_SEQUENCE_TASK_GROUP(child)->list_10);
    entry = list->entries;
    limit = list->count - 1;
    i = 1;
    for (; i < limit; i += 2) {
        if (entry->index > max) {
            max = entry->index;
        }
        entry++;
    }
    child->limit_1FE = max + 1;
}

void sync_sequence_task(SyncSequenceTaskObject *object) {
    SyncSequenceTaskObject *self = object;
    SyncSequenceTaskChild *child = self->child_24;
    switch (self->state_19) {
    case 0: {
        initialize_sequence_bounds(self->child_24);
        actor_script_state_create(self);
        child->payload_26C = 1;
        self->state_19 = 1;
    }
    /* Initialization falls through to resource setup. */
    case 1: {
        SyncSequenceTaskRecord *record;
        SyncSequenceTaskRecordPayload *payload;
        s32 state;

        record = field_record_find_lowest(9, SYNC_SEQUENCE_TASK_GROUP(child)->value_04 & 0xFFFF);
        if (record != 0) {
            payload = (SyncSequenceTaskRecordPayload *)HOST(record->payload_0C);
            payload->mode_00 = 2;
            state = record->packed_08 >> 16;
            if (state < 3) {
                script_task_destruct(payload->value_04);
            }
            switch (state) {
            case 1:
                self->state_19 = 2;
                break;
            case 2:
                switch_objects_restart(child);
                break;
            }
        }
    }
        {
            s32 in_special_range = 0;
            if (party_route.route_id_04 >= 500 && party_route.route_id_04 < 600) {
                in_special_range = 1;
            }
            if ((in_special_range ? 1 : 0) == 0) {
                script_actor_step(child);
            }
        }
        break;

    case 2:
        {
            s32 in_special_range = 0;
            if (party_route.route_id_04 >= 500 && party_route.route_id_04 < 600) {
                in_special_range = 1;
            }
            if ((in_special_range ? 1 : 0) == 0) {
                script_actor_step(child);
            }
        }
        if (((s32 (*)(SyncSequenceTaskChild *, s32))switch_objects_advance)(child, 0) == 0) {
            self->state_19 = 1;
        }
        switch (actor_poll_sync_record(child)) {
        case 2:
            switch_objects_restart(child);
            self->state_19 = 1;
            break;
        case 3:
            self->flags_18 |= 0x20;
            self->state_19 = 4;
            break;
        }
        break;

    case 3:
    case 0xFE:
        break;
    case 4:
        actor_script_state_free(self->child_24);
        switch_objects_kill_restart(child);
        self->flags_18 |= 0x40;
        field_data_drop_node(HOST(child->resource_1CC));
        if (child->resource_1CC != 0) {
            arena_free_list0(HOST(child->resource_1CC));
        }
        break;
    case 0xFF:
        actor_script_state_free(self->child_24);
        switch_objects_restart(child);
        self->flags_18 |= 0x40;

        break;
    }

}

/* --- 0x800A3C68: sequence task with a kind-9 sync record --- */

#define SYNC_SEQUENCE_TASK_TWIN_GROUP(child) ((SyncSequenceTaskGroup *)HOST((child)->group_1C8))

/*
 * Departure from the decomp: the field message queue field_message_queue keeps its retail 0x10-byte records of four u32
 * words, so the posted object at +0x0C is a guest address (guest.h), as script_command_post_object
 * posts it, instead of a pointer that would make the record 0x18 bytes on a 64-bit
 * host. The kind-9 object keeps its retail header: +0x00 the state word and +0x04 the
 * task record's index, which script_command_parse stores there and script_task_destruct takes as an s32;
 * the decomp's `void *` would read +0x08 on the host. The task's object (a 0x270-byte
 * actor payload) keeps its retail layout too, so its field record slot (+0x1C8) holds
 * a guest address, read through HOST(), and so does the record's parameter list
 * (+0x10, model_data.h); the decomp's 8-byte record pointer put the step index and
 * limit at host +0x200/+0x202. The task has the host header (task.h): flags +0x18,
 * state +0x19, object in slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Initializes the sequence bound and resource state and falls through to setup, which
 * polls the kind-9 record: it marks the object finished, destroys its task for
 * statuses below 3 (script_task_destruct) and moves to state 2 or resets the child by status,
 * then runs script_actor_step outside route ids 500..599. State 2 updates the sequence and
 * follows actor_poll_sync_record's status; the remaining states release.
 */

static inline void sync_sequence_task_twin_initialize_sequence_bounds(SyncSequenceTaskTwinChild *child) {
    SyncSequenceTaskList *list;
    SyncSequenceTaskEntry *entry;
    u32 max;
    s32 limit;
    s32 i;

    max = 0;
    child->index_1FC = 0;
    list = (SyncSequenceTaskList *)HOST(SYNC_SEQUENCE_TASK_TWIN_GROUP(child)->list_10);
    entry = list->entries;
    limit = list->count - 1;
    i = 1;
    for (; i < limit; i += 2) {
        if (entry->index > max) {
            max = entry->index;
        }
        entry++;
    }
    child->limit_1FE = max + 1;
}

void sync_sequence_task_twin(SyncSequenceTaskTwinObject *object) {
    SyncSequenceTaskTwinObject *self = object;
    SyncSequenceTaskTwinChild *child = self->child_24;
    switch (self->state_19) {
    case 0: {
        sync_sequence_task_twin_initialize_sequence_bounds(self->child_24);
        actor_script_state_create(self);
        child->payload_26C = 1;
        self->state_19 = 1;
    }
    /* Initialization falls through to resource setup. */
    case 1: {
        SyncSequenceTaskRecord *record;
        SyncSequenceTaskRecordPayload *payload;
        s32 state;

        record = field_record_find_lowest(9, SYNC_SEQUENCE_TASK_TWIN_GROUP(child)->value_04 & 0xFFFF);
        if (record != 0) {
            payload = (SyncSequenceTaskRecordPayload *)HOST(record->payload_0C);
            payload->mode_00 = 2;
            state = record->packed_08 >> 16;
            if (state < 3) {
                script_task_destruct(payload->value_04);
            }
            switch (state) {
            case 1:
                self->state_19 = 2;
                break;
            case 2:
                switch_objects_restart(child);
                break;
            }
        }
    }
        {
            s32 in_special_range = 0;
            if (party_route.route_id_04 >= 500 && party_route.route_id_04 < 600) {
                in_special_range = 1;
            }
            if ((in_special_range ? 1 : 0) == 0) {
                script_actor_step(child);
            }
        }
        break;

    case 2:
        {
            s32 in_special_range = 0;
            if (party_route.route_id_04 >= 500 && party_route.route_id_04 < 600) {
                in_special_range = 1;
            }
            if ((in_special_range ? 1 : 0) == 0) {
                script_actor_step(child);
            }
        }
        if (((s32 (*)(SyncSequenceTaskTwinChild *, s32))switch_objects_advance_twin)(child, 0) == 0) {
            self->state_19 = 1;
        }
        if (actor_poll_sync_record(child) == 2) {
            switch_objects_restart(child);
            self->state_19 = 1;
        }
        break;

    case 3:
    case 0xFE:
        break;
    case 4:
    case 0xFF:
        switch_objects_restart(child);
        actor_script_state_free(child);
        self->flags_18 |= 0x40;

        break;
    }

}

/* --- 0x800A3E90: tears down the sequence object with id `id` by running sync_sequence_task in state 4 --- */

/* Tears down the sequence object with id `id` by running sync_sequence_task in
 * state 4; returns 0 when no object has that id. */
int sync_sequence_destroy(unsigned int id) {
    SyncSequenceDestroyObj *obj = field_index_spawned_object((unsigned short)id);

    if (obj == 0) {
        return 0;
    }

    obj->state = 4;
    sync_sequence_task(obj);
    return 1;
}

/* --- 0x800A3ED4: create an effect actor task --- */

#define EFFECT_ACTOR_TASK_CREATE_TABLE(input) ((EffectActorTaskCreateTable *)HOST((input)->table_1C))

/*
 * Departure from the decomp: the task header is the host SkiesTask (task.h), so the embedded 0x270-byte
 * payload starts at host +0x80 (SKIES_TASK_PAYLOAD), not where the decomp's
 * `payload_40` member puts it; slot 0 is at host +0x28. The payload keeps its retail
 * layout, so its model (+0xE4), texture list (+0x100) and input record (+0x1C8) slots
 * hold guest addresses (guest.h). The input record has the field record's shape
 * (model_data.h): its parameter list (+0x10) and chunk list (+0x1C) are guest
 * addresses read through HOST(), its task slot (+0x38) gets the task's guest address,
 * and the chunk list's first two entries are copied into +0xE8/+0xEC as they are. The
 * model and texture list come back from field_record_model_textures as host pointers through a local.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Creates a 0x270-byte effect task (callback `kind`) and initialises its inline
 * payload from `input`: position, angles in 16-bit units, scale, id, the optional
 * parameters 7 and 8 (+0x2C clear, +0x16E), the model, texture list and first motions.
 * Hangs if the allocation fails.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/*
 * effect_actor_task_create: creates an effect actor task from an input record.
 *
 * Game: effect objects of the field (one of the four actor spawners; an effect manager's
 *   children come through here, as effect_manager_copy shows).
 * In: allocator (the parent), kind (the task function), actor_id_wide (narrowed on entry), input (a
 *   field record: position, angles, scale, id, parameter list +0x10, chunk list +0x1C).
 * Out: the new task. Hangs if the allocation fails.
 * Side effects: allocates a task with a 0x270-byte actor payload and fills it: position, angles
 *   in 16-bit units, scale, id, parameters 7 and 8, model and texture list (field_record_model_textures) and the
 *   first two motions; stores the task in the record's +0x38 slot.
 * Confirmed: read from code; docs/game/tasks-and-actors.md "Actors" and
 *   the development notes (PR #59).
 */
EffectActorTaskCreateTask *effect_actor_task_create(void *allocator, void *kind, int actor_id_wide, EffectActorTaskCreateInput *input) {
    u16 actor_id = (u16)actor_id_wide; /* skies: narrowed on entry, as on PowerPC */
    EffectActorTaskCreateTask *task;
    EffectActorTaskCreatePayload *payload;
    EffectActorTaskCreateList *list;
    f32 speed;
    f32 scale;
    f32 frame;
    f32 x;
    f32 y;
    f32 z;
    unsigned int utemp;
    s32 temp;

    task = task_create_payload_after_parent(allocator, kind, 0x270);
    if (task == 0) {
        while (1) {
        }
    }

    task->flags_18 |= 1;
    frame = 1.0f;
    task->payload_24 = (EffectActorTaskCreatePayload *)SKIES_TASK_PAYLOAD(task);
    speed = 0.2f;
    payload = task->payload_24;
    scale = 182.04445f;

    payload->unk_30 = 8;
    payload->unk_34 = 6;
    payload->mode_2C = 1;
    payload->frame_190 = frame;
    payload->speed_1A8 = speed;
    payload->input_1C8 = GUEST(input);
    input->task_38 = GUEST(task);
    payload->arg_178 = actor_id;
    payload->id_17A = input->id_04;
    payload->id_00 = input->id_04;
    x = input->x_44;
    y = input->y_48;
    z = input->z_4C;
    payload->z_40 = z;
    payload->y_3C = y;
    payload->x_38 = x;
    temp = (s32)(scale * input->field_50);
    payload->field_44 = temp;
    temp = (s32)(scale * input->field_54);
    payload->field_48 = temp;
    temp = (s32)(scale * input->field_58);
    payload->field_4C = temp;
    x = input->field_5C;
    y = input->field_60;
    z = input->field_64;
    payload->field_58 = z;
    payload->field_54 = y;
    payload->field_50 = x;

    list = (EffectActorTaskCreateList *)HOST(input->list_10);
    /* Optional list: entry 7 (+0x1C) nonzero clears mode +0x2C; entry 8 (+0x20)
     * goes to +0x16E. */
    if (list != 0) {
        if (list->count_00 > 6) {
            utemp = list->field_1C;
        } else {
            utemp = 0;
        }
        if (utemp != 0) {
            payload->mode_2C = 0;
        }

        if (list->count_00 > 7) {
            utemp = list->field_20;
        } else {
            utemp = 0;
        }
        payload->field_16E = utemp;
    }

    payload->field_E4 = 0;
    payload->backref_100 = 0;
    if (input != 0) {
        void *textures = 0;

        payload->field_E4 = GUEST(field_record_model_textures(&textures, input, 0));
        payload->backref_100 = GUEST(textures);
        if (EFFECT_ACTOR_TASK_CREATE_TABLE(input)->count_00 != 0) {
            payload->table_0_E8 = EFFECT_ACTOR_TASK_CREATE_TABLE(input)->field_04;
            if (EFFECT_ACTOR_TASK_CREATE_TABLE(input)->count_00 > 1) {
                payload->table_1_EC = EFFECT_ACTOR_TASK_CREATE_TABLE(input)->field_08;
            }
        }
    }

    return task;
}

/* --- 0x800A40B0: copy an effect manager --- */

#define EFFECT_MANAGER_COPY_ENTRY(state) ((EffectManagerCopyEntry *)HOST((state)->entry_1C8))

/*
 * Departure from the decomp (its audited nonmatching source, port/nonmatching): the effect objects (0x270-byte actor payloads) keep their
 * retail layout, so their record (+0x1C8) and field file (+0x1CC) slots hold guest
 * addresses (guest.h); the records keep the field record's 0x68-byte layout
 * (model_data.h), so the parameter list (+0x10) and the task slot (+0x38) are guest
 * addresses too, and the new file block (arena_allocate_list0) is the field file header {count,
 * records} in retail words followed by the records. The decomp's 8-byte pointers put
 * the record's name at host +0x28 and its task slot at host +0x40. While the copies
 * are made, a copied record's task slot holds the guest address of the source task's
 * callback (a retail function), as retail stored the callback there; it goes back to a
 * host pointer through HOST() for effect_actor_task_create. The tasks have the host header
 * (task.h): the object is slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Resolves the source manager task, collects its live child effects (keyed by its
 * parameter list) into effect_copy_child_tasks, builds a file block holding a copy of the
 * manager's record and of each live child's record with the ids shifted by target -
 * source, names the manager "eff_man2" and spawns it (sync_sequence_task) with a child effect
 * task per copied record, registers the block (field_data_register_mode0, id 0x7FFF), applies the id
 * shift to every new object and stores the block in the new manager's object (+0x1CC).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* PORT SOURCE, NOT A MATCHING DECOMPILATION.
 * effect_manager_copy: exact retail size, 2 instruction rows differ from retail under GC/1.3.2 with -use_lmw_stmw on -rostr.
 * Behaviour audit (2026-10-02): every differing row is register rename (1 row); retail reuses a saved copy of &list->first_14 where this build recomputes the same address (1 row); operations, immediates,
 * memory offsets, relocation targets and control flow are identical to retail.
 * Kept out of src/matching (not accepted).
 */

/* Id shift applied to every copied effect (dst - src). Research note: no
 * accepted sibling witnesses this helper; without it the build is 18 differ. */
static inline s32 task_offset(int source_wide, int target_wide)
{
    u16 source = (u16)source_wide; u16 target = (u16)target_wide; /* skies: narrowed on entry, as on PowerPC */
    return target - source;
}

/*
 * effect_manager_copy: copies an effect manager and its live effects under a new id.
 *
 * Game: duplicates a running effect group (the copy is named "eff_man2"); which scene uses it is
 *   not recorded.
 * In: source_wide and target_wide (u16 ids, narrowed on entry); the source manager task.
 * Out: the new manager task.
 * Side effects: collects the live child effects into effect_copy_child_tasks, allocates a file block
 *   (arena_allocate_list0) holding copies of the manager's and children's records with ids shifted by
 *   target - source, spawns the manager (sync_sequence_task) and a child per record (effect_actor_task_create),
 *   registers the block (field_data_register_mode0, id 0x7FFF) and stores it at the new object's +0x1CC.
 * Confirmed: read from code; it is where the actor solve first joined every family's payload
 *   (the development notes, PR #59); its pointer views were fixed in
 *   the never-run audit (PR #85, docs/coverage.md).
 */
EffectManagerCopyTask *effect_manager_copy(int source_wide, int target_wide)
{
    u16 source = (u16)source_wide; u16 target = (u16)target_wide; /* skies: narrowed on entry, as on PowerPC */
    EffectManagerCopyTask **slot;
    EffectManagerCopyKey *key;
    EffectManagerCopyKeyList *keys;
    s32 i;
    EffectManagerCopyTask *task;
    EffectManagerCopyTask *child;
    s32 offset;
    EffectManagerCopyEntry *first;
    EffectManagerCopyState *state;
    s32 count;
    EffectManagerCopyTask *parent;
    s32 copied;
    EffectManagerCopyList *list;
    EffectManagerCopyEntry *walk;
    EffectManagerCopyEntry *source_entry;

    if (source == target) {
        debug_print_compiled_out("EFFECT COPY: TASKNUM SAME #%d", source);
    }
    task = field_index_spawned_object(source);
    if (task == 0) {
        debug_print_compiled_out("EFFECT COPY: NO EFF_MAN #%d", source);
    }
    state = task->state_24;
    offset = task_offset(source, target);
    slot = effect_copy_child_tasks;
    copied = 0;
    keys = (EffectManagerCopyKeyList *)HOST(EFFECT_MANAGER_COPY_ENTRY(state)->list_10);
    count = keys->count;
    key = keys->entries;
    for (i = 1; i < count - 1; key++, i += 2) {
        child = field_index_spawned_object(key->key);
        if (child != 0 && child->state_24->active_26C == 1) {
            copied++;
        }
        *slot++ = child;
    }
    list = arena_allocate_list0((copied + 1) * 0x68 + 0x14);
    list->count_00 = copied + 1;
    first = &list->first_14;
    list->entries_04 = GUEST(first);
    list->pad_08 = list->pad_0C = list->pad_10 = 0;
    words_copy_block((u8 *)first, (u8 *)EFFECT_MANAGER_COPY_ENTRY(state), 0x68);
    slot = effect_copy_child_tasks;
    walk = first + 1;
    first->id_04 = state->id_17A + offset;
    first->task_38 = GUEST(task->callback_00);
    count--;
    for (i = 1; i < count; i += 2) {
        child = *slot++;
        if (child != 0 && child->state_24->active_26C == 1) {
            source_entry = EFFECT_MANAGER_COPY_ENTRY(child->state_24);
            words_copy_block((u8 *)walk, (u8 *)source_entry, 0x68);
            walk->id_04 = source_entry->id_04 + offset;
            walk->task_38 = GUEST(child->callback_00);
            walk++;
        }
    }
    walk = first + 1;
    fn_8025F120(first->name_24, "eff_man2");
    first->task_38 = 0;
    parent = ((EffectManagerCopyTask * (*)(void *, void *, u16, EffectManagerCopyEntry *))effect_actor_task_create)(window_task_layer, sync_sequence_task, 0, &list->first_14);
    state = parent->state_24;
    state->id_shift_1DC = offset;
    state->id_00 = source;
    state->id_17A = target;
    for (i = 1; i < copied + 1; i++) {
        void *callback = HOST(walk->task_38);

        walk->task_38 = 0;
        ((EffectManagerCopyTask * (*)(void *, void *, u16, EffectManagerCopyEntry *))effect_actor_task_create)(parent, callback, 0, walk);
        walk++;
    }
    field_data_register_mode0((void *)0x7FFF, list, 0);
    walk = (EffectManagerCopyEntry *)HOST(list->entries_04);
    count = list->count_00;
    do {
        state = ((EffectManagerCopyTask *)HOST(walk->task_38))->state_24;
        walk++;
        state->id_shift_1DC = offset;
        state->id_00 = state->id_17A;
        state->id_17A += offset;
    } while (--count != 0);
    parent->state_24->block_1CC = GUEST(list);
    return parent;
}
