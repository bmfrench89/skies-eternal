/*
 * stage_effects: stage effect objects and the scenes' edge factors..
 */

#include "battle_setup.h"
#include "battle_stage_files.h"
#include "guest.h"
#include "battle_object.h"
#include "battle_resource.h"
#include "battle_files.h"
#include "battle_stage.h"
#include "look_hooks.h"
#include "task.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef signed int s32;
typedef float f32;
typedef double f64;
typedef signed char s8;
typedef signed short s16;
typedef unsigned int u32;

typedef struct BattleStageWaveVerticesObject {
    u8 pad_00[0x0C];
    f32 speed_0C;
    f32 scale_10;
    GuestPtr values_14;
    u8 pad_18[4];
    f32 lower_1C;
    GuestPtr points_20;
    u8 pad_24;
    s8 axis_25;
    u8 pad_26[6];
    f32 upper_2C;
} BattleStageWaveVerticesObject;

typedef struct BattleStageWaveVerticesDescriptor {
    s16 kind;
    s16 count;
    s16 field_04;
    u8 pad_06[2];
    f32 *values;
    void *owner;
} BattleStageWaveVerticesDescriptor;

typedef struct ResourceHolder {
    char pad_00[8];
    void *root;
} ResourceHolder;

typedef struct RenderCommand {
    GuestPtr object;
    char pad_04[8];
    GuestPtr auxiliary;
    GuestPtr resource;          /* the registry node */
    char pad_14[2];
    s16 record_index;
    char pad_18[4];
    Vec3f position;
    u32 rotation[3];
    Vec3f scale;
    char pad_40[4];
    u8 mode;
} RenderCommand;

typedef struct BattleStageObjectDrawRenderCommand {
    GuestPtr object_00;
    char pad_04[0x18];
    f32 position_1C[3];
    u32 rotation_28[3];
    f32 scale_34[3];
    char pad_40[4];
    u8 mode_44;
} BattleStageObjectDrawRenderCommand;

typedef struct BattleModelTreeFadeVertexAlphaAlphas BattleModelTreeFadeVertexAlphaAlphas;
typedef struct BattleModelTreeFadeVertexAlphaAlphas {
    u8 *bytes_00;
    BattleModelTreeFadeVertexAlphaAlphas *child_04;
    BattleModelTreeFadeVertexAlphaAlphas *sibling_08;
} BattleModelTreeFadeVertexAlphaAlphas;

typedef struct BattleModelTreeFadeVertexAlphaModel {
    GuestPtr vertices_00;
} BattleModelTreeFadeVertexAlphaModel;

typedef struct BattleModelTreeFadeVertexAlphaNode {
    u32 flags_00;
    GuestPtr model_04;
    u8 pad_08[0x24];
    GuestPtr child_2C;
    GuestPtr sibling_30;
} BattleModelTreeFadeVertexAlphaNode;

typedef struct BattleModelTreeBuildAlphaTableOut {
    u8 *bytes_00;
    struct BattleModelTreeBuildAlphaTableOut *child_04;
    struct BattleModelTreeBuildAlphaTableOut *next_08;
} BattleModelTreeBuildAlphaTableOut;

typedef struct BattleModelTreeBuildAlphaTableNode {
    u8 pad_00[4];
    GuestPtr data_04;           /* the model; its +0x00 is the vertex list */
    u8 pad_08[0x24];
    GuestPtr child_2C;
    GuestPtr next_30;
} BattleModelTreeBuildAlphaTableNode;

typedef struct Record {
    GuestPtr model;
    u32 field4;
    GuestPtr animation;
    u32 extra;                  /* battle_model_record_read_chunk_value's word */
    u8 pad10[6];
    s16 resource;
    s16 type;
    u8 pad1A[0x26];
    u32 handle;                 /* texture_cache_register_list's status */
    u8 pad44[8];
} Record;

typedef struct Extra {
    u8 pad[0x4C];
    GuestPtr nested;            /* the alpha tree (host nodes) */
    u32 flags;
} Extra;

typedef struct Payload {
    Record record;
    Extra *extra;
    u32 flags;
    u32 field54;
} Payload;

typedef struct Resource {
    u8 pad[8];
    void *data;
} Resource;

typedef struct Object {
    u8 pad[0x24];
    Payload *payload;
} Object;

typedef struct BattleStageEffectCreateKindCInput {
    s16 index;
    s16 field_02;
    s16 field_04;
    s16 field_06;
    float x;
    float y;
    float z;
    char pad_14[0xC];
    s16 field_20;
    s16 field_22;
    s16 field_24;
} BattleStageEffectCreateKindCInput;

typedef struct BattleStageEffectCreateKindCPayload {
    u32 value_0;
    u32 value_4;
    s16 field_08;
    s16 field_0A;
    float x;
    float y;
    float z;
    char pad_18[0xC];
    s16 field_24;
    s16 field_26;
    s16 field_28;
} BattleStageEffectCreateKindCPayload;

typedef struct BattleStageEffectCreateKindCInner {
    char pad0[0x4C];
    BattleStageEffectCreateKindCPayload *payload;
} BattleStageEffectCreateKindCInner;

typedef struct BattleStageEffectCreateKindCObject {
    char pad0[0x24];
    BattleStageEffectCreateKindCInner *inner;
} BattleStageEffectCreateKindCObject;

typedef struct BattleStageEffectCreateKindCOuter {
    char pad0[0xC];
    GuestPtr input;
} BattleStageEffectCreateKindCOuter;

typedef struct BattleStageEffectCreateKindBInput {
    s16 index;
    char pad2[0x2];
    u32 value_4;
    float x;
    float y;
    float z;
    s16 count;
} BattleStageEffectCreateKindBInput;

typedef struct BattleStageEffectCreateKindBPayload {
    char pad0[0x8];
    u32 value_8;
    float x;
    float y;
    float z;
    s16 count;
} BattleStageEffectCreateKindBPayload;

typedef struct BattleStageEffectCreateKindBInner {
    char pad0[0x4C];
    BattleStageEffectCreateKindBPayload* payload;
} BattleStageEffectCreateKindBInner;

typedef struct BattleStageEffectCreateKindBObject {
    char pad0[0x24];
    BattleStageEffectCreateKindBInner* inner;
} BattleStageEffectCreateKindBObject;

typedef struct BattleStageRotationCreateInput {
    s16 index;
    s16 pad_02;
    u32 value_04;
    f32 axes[3];
} BattleStageRotationCreateInput;

typedef struct BattleStageRotationCreatePayload {
    s32 rates[3];
    u32 value_0C;
    f32 axes[3];
    u32 value_1C;
} BattleStageRotationCreatePayload;

typedef struct BattleStageRotationCreateInner {
    char pad0[0x4C];
    BattleStageRotationCreatePayload *payload;
} BattleStageRotationCreateInner;

typedef struct BattleStageRotationCreateObject {
    char pad0[0x24];
    BattleStageRotationCreateInner *inner;
} BattleStageRotationCreateObject;

typedef struct BattleStageRunCommandListRecord {
    GuestPtr model_00;
    u8 pad_04[0xC];
    GuestPtr resource_10;
    u8 pad_14[0x38];
} BattleStageRunCommandListRecord;

typedef struct BattleStageRunCommandListResource {
    u8 pad_00[0x8];
    u32 *data_08;
} BattleStageRunCommandListResource;

typedef struct BattleStageRunCommandListCommand {
    s16 kind_00;
    s16 group_02;
    u8 pad_04[0x8];
    GuestPtr data_0C;
} BattleStageRunCommandListCommand;

typedef struct BattleStageRunCommandListBlock {
    u32 words[16];
} BattleStageRunCommandListBlock;

typedef struct BattleStageRunCommandListSpawn {
    s16 index_00;
    s16 key_02;
    BattleStageRunCommandListBlock block_04;
} BattleStageRunCommandListSpawn;

typedef struct BattleStageRunCommandListPair {
    s16 index_00;
    s16 key_02;
    s16 first_04;
    s16 second_06;
} BattleStageRunCommandListPair;

typedef struct BattleStageRunCommandListFloatEntry {
    s16 index_00;
    s16 pad_02;
    f32 value_04;
    s16 value_08;
} BattleStageRunCommandListFloatEntry;

typedef struct BattleStageRunCommandListFloatPair {
    s16 index_00;
    s16 pad_02;
    f32 first_04;
    f32 second_08;
} BattleStageRunCommandListFloatPair;

typedef struct BattleStageRunCommandListFive {
    s16 index_00;
    s16 key_02;
    s16 values_04[5];
} BattleStageRunCommandListFive;

typedef struct BattleStageRunCommandListShort {
    s16 index_00;
    s16 pad_02[3];
    s16 value_08;
} BattleStageRunCommandListShort;

typedef struct BattleStageRunCommandListPayloadA {
    u8 pad_00[0x4];
    s16 marker_04;
    u8 pad_06[0x6];
    BattleStageRunCommandListBlock block_0C;
} BattleStageRunCommandListPayloadA;

typedef struct BattleStageRunCommandListPayloadB {
    u8 pad_00[0x4];
    s16 first_04;
    s16 second_06;
} BattleStageRunCommandListPayloadB;

typedef struct BattleStageRunCommandListPayloadC {
    f32 value_00;
    s16 value_04;
    u8 pad_06[0x2];
    GuestPtr runtime_08;
} BattleStageRunCommandListPayloadC;

typedef struct BattleStageRunCommandListPayloadD {
    f32 first_00;
    f32 second_04;
    f32 third_08;
    GuestPtr runtime_0C;
} BattleStageRunCommandListPayloadD;

typedef struct BattleStageRunCommandListPayloadE {
    s16 values_00[5];
} BattleStageRunCommandListPayloadE;

typedef struct BattleStageRunCommandListPayloadF {
    GuestPtr runtime_00;
    s16 value_04;
} BattleStageRunCommandListPayloadF;

typedef union BattleStageRunCommandListPayload {
    BattleStageRunCommandListPayloadA *spawn;
    BattleStageRunCommandListPayloadB *pair;
    BattleStageRunCommandListPayloadC *scalar;
    BattleStageRunCommandListPayloadD *vector;
    BattleStageRunCommandListPayloadE *five;
    BattleStageRunCommandListPayloadF *single;
} BattleStageRunCommandListPayload;

typedef struct BattleStageRunCommandListInner {
    GuestPtr model_00;
    u8 pad_04[0x48];
    BattleStageRunCommandListPayload payload_4C;
} BattleStageRunCommandListInner;

typedef struct BattleStageRunCommandListObject {
    u8 pad_00[0x24];
    BattleStageRunCommandListInner *inner_24;
} BattleStageRunCommandListObject;

typedef struct CommandRecord {
    s16 type;
    char pad_02[0xA];
    GuestPtr payload;
} CommandRecord;

typedef struct CommandBuffer {
    u32 count;
    CommandRecord records[1];
} CommandBuffer;

typedef struct BattleSharedBuffersLoadLoader {
    char pad_00[0x54];
    u32 size_54;
} BattleSharedBuffersLoadLoader;

typedef struct Model {
    u8 pad[0x10];
    float value10, value14, value18, value1C;
    u8 pad20[0x20];
    int enabled;
    u32 color;
    float amount;
    u32 reserved;
    u32 flags;
} Model;

typedef struct Inner {
    u8 pad[0x4C];
    Model *model;
} Inner;

_Static_assert(__builtin_offsetof(BattleStageWaveVerticesObject, axis_25) == 0x25 && __builtin_offsetof(BattleStageWaveVerticesObject, upper_2C) == 0x2C, "the path record keeps retail offsets");
_Static_assert(__builtin_offsetof(RenderCommand, record_index) == 0x16 && __builtin_offsetof(RenderCommand, position) == 0x1C, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(RenderCommand, scale) == 0x34 && __builtin_offsetof(RenderCommand, mode) == 0x44, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(ResourceHolder, root) == __builtin_offsetof(BattleResourceNode, model_08), "the node view matches the host registry node");
_Static_assert(__builtin_offsetof(BattleStageObjectDrawRenderCommand, position_1C) == 0x1C && __builtin_offsetof(BattleStageObjectDrawRenderCommand, rotation_28) == 0x28, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleStageObjectDrawRenderCommand, scale_34) == 0x34 && __builtin_offsetof(BattleStageObjectDrawRenderCommand, mode_44) == 0x44, "the model reference keeps retail offsets");
_Static_assert(sizeof(BattleModelTreeFadeVertexAlphaNode) == 0x34, "a Ninja object keeps its retail 0x34 bytes");
_Static_assert(__builtin_offsetof(BattleModelTreeFadeVertexAlphaNode, model_04) == 0x04, "model at retail +0x04");
_Static_assert(__builtin_offsetof(BattleModelTreeFadeVertexAlphaNode, child_2C) == 0x2C, "child at retail +0x2C");
_Static_assert(__builtin_offsetof(BattleModelTreeFadeVertexAlphaNode, sibling_30) == 0x30, "sibling at retail +0x30");
_Static_assert(sizeof(BattleModelTreeBuildAlphaTableNode) == 0x34, "a Ninja object keeps its retail 0x34 bytes");
_Static_assert(__builtin_offsetof(BattleModelTreeBuildAlphaTableNode, child_2C) == 0x2C, "child at retail +0x2C");
_Static_assert(sizeof(Record) == 0x4C, "the stage record keeps retail layout");
_Static_assert(sizeof(Extra) == 0x54, "the stage extra keeps its retail 0x54 bytes");
_Static_assert(__builtin_offsetof(Payload, extra) == 0x50, "the extra is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(Payload, flags) == 0x58, "the retail tail follows at +0x58");
_Static_assert(sizeof(Payload) == sizeof(BattleObject), "the stage object is a host battle object");
_Static_assert(__builtin_offsetof(Object, payload) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(__builtin_offsetof(BattleStageEffectCreateKindCInner, payload) == 0x50, "the payload is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleStageEffectCreateKindCObject, inner) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(__builtin_offsetof(BattleStageEffectCreateKindBInner, payload) == 0x50, "the payload is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleStageEffectCreateKindBObject, inner) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(__builtin_offsetof(BattleStageRotationCreateInner, payload) == 0x50, "the payload is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleStageRotationCreateObject, inner) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(sizeof(BattleStageRunCommandListRecord) == 0x4C, "stage records keep their retail 0x4C bytes");
_Static_assert(sizeof(BattleStageRunCommandListCommand) == 0x10, "command records keep their retail 0x10 bytes");
_Static_assert(sizeof(BattleStageRunCommandListPayloadC) == 0xC && sizeof(BattleStageRunCommandListPayloadD) == 0x10 && sizeof(BattleStageRunCommandListPayloadF) == 8, "command payloads keep their retail sizes");
_Static_assert(__builtin_offsetof(BattleStageRunCommandListInner, payload_4C) == 0x50, "the payload is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleStageRunCommandListObject, inner_24) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(sizeof(CommandRecord) == 0x10, "command records are 0x10 retail bytes");

extern const char battle_stage_buffer0_format[];
extern const char battle_stage_buffer1_format[];
extern const char battle_stage_model_format[];
extern u8 battle_stage_vertex_strides[20];
extern BattleSetup battle_setup;
extern BattleStageFiles battle_stage_files;
extern BattleStageState battle_stage_state;
extern BattleResourceNode *battle_loaded_resources;
extern void *task_layer4;

extern double __fabs(double value);
extern s32 battle_position_reached_reference(int direction);
extern int battle_ninja_has_chunk_tag_2a(void *);
extern void *battle_stage_task_kind_callback(int);
extern void battle_camera_copy_state_64(Vec3f *destination);
extern void battle_camera_copy_target(Vec3f *destination);
extern void battle_camera_copy_eye(Vec3f *destination);
extern void battle_shared_model_load(void);
extern void battle_model_dispatch_op1(void *object, s32 mode);
extern void battle_model_dispatch_op2_scalar_alt(void *object, void *auxiliary, f32 value, s32 mode);
extern void battle_model_dispatch_op3_scalar(void *object, void *auxiliary, void *selected, f32 value, s32 mode);
extern void arena_allocate_filled(void *, u32, int);
extern void battle_stage_lights_start_list(void *data);
extern void *ninja_tree_nth_node_preorder(void *model, u16 key);
extern s32 battle_model_record_read_chunk_value(void *root, u32 *out, u32 value_index, s32 record_index);
extern void battle_model_record_first_chunk_item(void *, u32 **, int);
extern void battle_model_skip_chunk_headers(BattleResourceNode *node);
extern s16 battle_resource_node_from_memory(const char *path, char *name, void *resource, void *data);
extern void battle_vector_copy(Vec3f *source, Vec3f *destination);
extern f32 battle_distance_3d(Vec3f *first, Vec3f *second);
extern int file_load_into_buffer_waiting(BattleSharedBuffersLoadLoader *loader, void *buffer, u32 size);
extern void stepped_loader_release_forward(BattleSharedBuffersLoadLoader *loader);
extern BattleSharedBuffersLoadLoader *file_open_forward(const char *path);
extern void *model_load_register_textures(void *payload);
extern void arena_free_list0_clone(void *resource);
extern void *arena_allocate_tracked(u32 size);
extern void arena_move_to_list(int mode, void *resource);
extern Object *task_set_task(void *, void *);
extern s32 texture_cache_register_list(void *);
extern void chunk_edit_set_flag_4000_file(void *);
extern s32 chunk_edit_describe_vertex_chunk(void *input, BattleStageWaveVerticesDescriptor *descriptor);
extern s32 chunk_edit_test_vertex_bands(BattleStageWaveVerticesObject *object, s32 index, f32 value);
extern int fn_8025CB24(char *destination, const char *format, ...);
extern int fn_8025EF88(const char *left, const char *right);
extern char *fn_8025F120(char *destination, const char *source);
extern double fn_802623AC(double value);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern f32 angle_sine_16bit(s32 angle);
extern void render_matrix_rotate_zyx(s32 matrix, u32 x, u32 y, u32 z);
extern void render_matrix_scale(s32 matrix, f32 x, f32 y, f32 z);
extern void render_matrix_translate(s32 matrix, f32 x, f32 y, f32 z);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void *memcpy(void *destination, const void *source, u32 size);
extern void *memset(void *destination, int value, u32 size);

s32 battle_stage_edge_approach_factor(Vec3f *position, f32 *out, int direction_wide);
s32 battle_stage_wave_vertices(void *input, BattleStageWaveVerticesObject *object, f32 delta);
void battle_stage_object_draw_animated(RenderCommand *command, f32 value);
void battle_stage_object_draw(BattleStageObjectDrawRenderCommand *command);
void battle_model_tree_fade_vertex_alpha(void *alphas, void *node, f32 fade);
void battle_model_tree_build_alpha_table(BattleModelTreeBuildAlphaTableOut *out, BattleModelTreeBuildAlphaTableNode *node);
void battle_stage_object_create(int index_wide);
void battle_stage_effect_create_kind_c(BattleStageEffectCreateKindCOuter *command);
void battle_stage_effect_create_kind_b(BattleStageEffectCreateKindCOuter* command);
void battle_stage_rotation_create(BattleStageEffectCreateKindCOuter *command);
void battle_stage_run_command_list(BattleStageRunCommandListCommand *command);
void battle_stage_layout_command_buffer(int mode, CommandBuffer *buffer);
void battle_stage_load_model(BattleArchiveEntry *input);
void battle_shared_buffers_load(void **output_0, void **output_1);
void battle_stage_load_models_and_buffers(void);
void battle_stage_set_flag_1000000(int enable);
int battle_model_fade_channel_step(SkiesTask *task, int channel_wide);

/* --- 0x8000AE08: give the edge factor for a step along a direction --- */

/* Scenes whose edge factor is capped at -0.9 instead of -1.0. */
static inline void battle_stage_edge_approach_factor_limit(f32 *out)
{
    switch (battle_stage_state.stage_number) {
    case 0x46:
    case 0x47:
    case 0x49:
    case 0x4B:
    case 0x80:
    case 0x81:
    case 0x82:
    case 0x92:
    case 0x93:
    case 0x94:
    case 0x95:
        *out = -0.9f;
        break;
    default:
        *out = -1.0f;
        break;
    }
}

/* Edge approach factor: steps `position` 2.5 units along `direction`
 * (0 +x, 1 -x, 2 +z, 3 -z, 4 +y) toward the edge point from battle_camera_copy_eye and
 * reports -1.0 (-0.9 in the scenes above) once the step reaches it;
 * otherwise, unless battle_position_reached_reference vetoes the direction (scenes 0x3E and 6 are
 * exempt), scales the remaining distance over 15 or 45 units into (-1, 0).
 * Returns 1 when *out was written. The vectors from battle_camera_copy_state_64 and
 * battle_camera_copy_target are fetched but not read here. */
/*
 * battle_stage_edge_approach_factor: give the edge factor for a step along a direction.
 *
 * Game: tests whether the position stepped 2.5 units along one of five directions reaches the edge
 *   point and returns the factor the sound source tasks use.
 * In: as the decompiled source.
 * Out: the factor.
 * Side effects: none.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s32 battle_stage_edge_approach_factor(Vec3f *position, f32 *out, int direction_wide)
{ u8 direction = (u8)direction_wide; /* skies: narrowed on entry, as on PowerPC */
    Vec3f edge;
    Vec3f second;
    Vec3f probe;
    Vec3f first;
    f32 distance;
    f32 range;
    u16 id;

    battle_camera_copy_eye(&edge);
    battle_camera_copy_state_64(&first);
    battle_camera_copy_target(&second);
    battle_vector_copy(position, &probe);
    switch (direction) {
    case 0:
        probe.z = edge.z;
        probe.y = edge.y;
        probe.x += 2.5f;
        if (edge.x >= probe.x) {
            battle_stage_edge_approach_factor_limit(out);
            return 1;
        }
        break;
    case 1:
        probe.z = edge.z;
        probe.y = edge.y;
        probe.x -= 2.5f;
        if (edge.x <= probe.x) {
            battle_stage_edge_approach_factor_limit(out);
            return 1;
        }
        break;
    case 2:
        probe.x = edge.x;
        probe.y = edge.y;
        probe.z += 2.5f;
        if (edge.z >= probe.z) {
            battle_stage_edge_approach_factor_limit(out);
            return 1;
        }
        break;
    case 3:
        probe.x = edge.x;
        probe.y = edge.y;
        probe.z -= 2.5f;
        if (edge.z <= probe.z) {
            battle_stage_edge_approach_factor_limit(out);
            return 1;
        }
        break;
    case 4:
        probe.z = edge.z;
        probe.x = edge.x;
        probe.y += 2.5f;
        if (edge.y >= probe.y) {
            battle_stage_edge_approach_factor_limit(out);
            return 1;
        }
        break;
    }

    if (battle_stage_state.stage_number != 0x3E && battle_stage_state.stage_number != 6 && battle_position_reached_reference(direction) == 1) {
        return 0;
    }
    distance = battle_distance_3d(&edge, &probe);
    id = battle_stage_state.stage_number;
    switch (id) {
    case 0x46:
    case 0x47:
    case 0x4B:
    case 0x81:
        range = 15.0f;
        break;
    default:
        range = 45.0f;
        break;
    }
    if (distance < 0.0f) {
        distance = 0.0f;
    }
    distance = -(1.0f - distance / range);
    if (distance < 0.0f) {
        if (distance <= -1.0) {
            distance = -1.0f;
        }
        switch (id) {
        case 0x46:
        case 0x47:
        case 0x49:
        case 0x4B:
        case 0x80:
        case 0x81:
        case 0x82:
        case 0x92:
        case 0x93:
        case 0x94:
        case 0x95:
            if (distance <= -0.9f) {
                distance = -0.9f;
            }
            *out = distance;
            break;
        default:
            *out = distance;
            break;
        }
        return 1;
    }
    return 0;
}

/* --- 0x8000B320: wave a stage model's vertices along its path record --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the path record keeps its retail layout (it lives in the stage
 * object's retail work record, battle_stage_vector_stream_task), so its distance and point arrays
 * (+0x14, +0x20) are guest addresses (host pointers would move the axis at +0x25
 * and the band at +0x2C), read through HOST(). chunk_edit_test_vertex_bands reads the same record.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Finds the model's vertex chunk (chunk_edit_describe_vertex_chunk; none returns 2). For each vertex
 * with a distance: a vertex that passes chunk_edit_test_vertex_bands is set on the axis (default y,
 * 1 x, 2 z) to its saved point plus scale * sin(speed * (distance + delta)),
 * weighted by its place in the band; any other vertex is reset to its saved point.
 * Missing points return 2; otherwise returns 0.
 */

s32 battle_stage_wave_vertices(void *input, BattleStageWaveVerticesObject *object, f32 delta)
{
    BattleStageWaveVerticesDescriptor descriptor;
    f32 value;
    f32 rate;
    f32 wave;
    Vec3f *target;
    f32 *cursor;
    f32 x;
    f32 y;
    f32 z;
    u16 slot;
    s32 i;
    u16 index;
    s32 stride;

    if (chunk_edit_describe_vertex_chunk(input, &descriptor) == 0) {
        return 2;
    }
    descriptor.owner = input;
    for (i = 0; (slot = i) < descriptor.count; i++) {
        if (object->values_14 == 0) {
            continue;
        }
        value = ((f32 *)HOST(object->values_14))[(u16)i];
        index = i;
        if (chunk_edit_test_vertex_bands(object, i, value) != 0) {
            if (object->upper_2C > 0.0f) {
                rate = (object->lower_1C - value) / (object->lower_1C * object->upper_2C);
                if (rate >= 1.0f) {
                    rate = 1.0f;
                }
            } else if (object->upper_2C < 0.0f) {
                rate = value / (object->lower_1C * (f32)__fabs(object->upper_2C));
                if (rate >= 1.0f) {
                    rate = 1.0f;
                }
            } else {
                rate = 1.0f;
            }
            value += delta;
            value *= object->speed_0C;
            wave = angle_sine_16bit((s32)(182.04445f * value));
            if (object->points_20 != 0) {
                switch (object->axis_25) {
                default:
                    stride = battle_stage_vertex_strides[(u8)descriptor.kind - 0x20];
                    cursor = descriptor.values;
                    cursor += stride * slot;
                    target = (Vec3f *)cursor;
                    target->y = rate * (wave * object->scale_10) + ((Vec3f *)HOST(object->points_20))[index].y;
                    break;
                case 1:
                    stride = battle_stage_vertex_strides[(u8)descriptor.kind - 0x20];
                    cursor = descriptor.values;
                    cursor += stride * slot;
                    target = (Vec3f *)cursor;
                    target->x = rate * (wave * object->scale_10) + ((Vec3f *)HOST(object->points_20))[index].x;
                    break;
                case 2:
                    stride = battle_stage_vertex_strides[(u8)descriptor.kind - 0x20];
                    cursor = descriptor.values;
                    cursor += stride * slot;
                    target = (Vec3f *)cursor;
                    target->z = rate * (wave * object->scale_10) + ((Vec3f *)HOST(object->points_20))[index].z;
                    break;
                }
            } else {
                return 2;
            }
        } else {
            Vec3f *points = HOST(object->points_20);
            if (points != 0) {
                stride = battle_stage_vertex_strides[(u8)descriptor.kind - 0x20];
                cursor = (f32 *)&points[index];
                x = cursor[0];
                y = cursor[1];
                z = cursor[2];
                cursor = descriptor.values;
                cursor += stride * slot;
                cursor[0] = x;
                cursor[1] = y;
                cursor[2] = z;
            } else {
                return 2;
            }
        }
    }
    return 0;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8000B5F4: draw an animated stage object --- */

/*
 * Departure from the decomp: the
 * command is the stage object's retail model reference (BattleModelRef,
 * battle_object.h): its model, motion and node words (+0x00, +0x0C, +0x10) are
 * guest addresses (host pointers would move the position, rotation, scale and
 * mode), read through HOST(); the node is a host registry node (BattleResourceNode,
 * battle_resource.h) whose model is at host +0x08. battle_model_record_read_chunk_value stores a 32-bit
 * guest word, read through a u32 local.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Places the model at the object's position, rotation and scale, looks up the
 * record's blend motion (value 1 of model record `record_index`, battle_model_record_read_chunk_value) and
 * draws the model with its motion and the blend (battle_model_dispatch_op3_scalar), its motion alone
 * (battle_model_dispatch_op2_scalar_alt) or bare (battle_model_dispatch_op1) at the frame `value`, in the object's mode.
 */

void battle_stage_object_draw_animated(RenderCommand *command, f32 value) {
    u32 selected = 0;

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_translate(0, command->position.x, command->position.y, command->position.z);
    render_matrix_rotate_zyx(0, command->rotation[0], command->rotation[1], command->rotation[2]);
    render_matrix_scale(0, command->scale.x, command->scale.y, command->scale.z);

    battle_model_record_read_chunk_value(((ResourceHolder *)HOST(command->resource))->root, &selected, 1, command->record_index);

    if (command->object != 0) {
        if (command->auxiliary != 0 && selected != 0) {
            battle_model_dispatch_op3_scalar(HOST(command->object), HOST(command->auxiliary), HOST(selected), value, command->mode);
        } else if (command->auxiliary != 0) {
            battle_model_dispatch_op2_scalar_alt(HOST(command->object), HOST(command->auxiliary), value, command->mode);
        } else {
            battle_model_dispatch_op1(HOST(command->object), command->mode);
        }
    }

    render_matrix_pop();
}

/* --- 0x8000B6F0: draw a stage object --- */

/*
 * Departure from the decomp: the command is the
 * stage object's retail model reference (BattleModelRef, battle_object.h): its
 * model word (+0x00) is a guest address (a host pointer would move the position,
 * rotation, scale and mode), passed to battle_model_dispatch_op1 through HOST().
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the object has a model, places it at the object's position, rotation and
 * scale and draws it in the object's mode (battle_model_dispatch_op1).
 */

void battle_stage_object_draw(BattleStageObjectDrawRenderCommand *command) {
    if (command->object_00 != 0) {
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        render_matrix_translate(0, command->position_1C[0], command->position_1C[1], command->position_1C[2]);
        render_matrix_rotate_zyx(0, command->rotation_28[0], command->rotation_28[1], command->rotation_28[2]);
        render_matrix_scale(0, command->scale_34[0], command->scale_34[1], command->scale_34[2]);
        battle_model_dispatch_op1(HOST(command->object_00), command->mode_44);
        render_matrix_pop();
    }
}

/* --- 0x8000B77C: fade a model tree's vertex alpha bytes --- */

/*
 * Whole-function asm in the decomp, written from its C reference and the
 * arithmetic of the asm. The nodes are the Ninja objects of model file data at their
 * retail layout (model_data.h): the model word (+0x04), the model's vertex list word
 * (+0x00) and the child and sibling links (+0x2C, +0x30) hold guest addresses, read
 * through HOST(), and the vertex list is host-order 32-bit words, so retail's
 * halfword loads of the chunk header (+0x00, +0x02) are the high and low halves of
 * its first word. The alpha tree is the host view its builder battle_model_tree_build_alpha_table declares:
 * three host pointers (base bytes, child, sibling).
 * porting rules: "Assembly-owned replacement boundaries" (battle_model_tree_fade_vertex_alpha); "ABI and data
 * assumptions to preserve now"; Decision 0008.
 *
 * When the node has a model and the alpha node has base bytes: format and size are
 * the chunk header's halves, stride = battle_stage_vertex_strides[(s16)(format - 0x20)] words and
 * count = (s16)(size - 1) / stride. For each i < count, a = u8sat(floor(base[i] *
 * (1 - -1 * fade))) replaces the top byte of the last word of vertex i (the vertices
 * start at +0x08, `stride` words each), keeping its other 24 bits. It then recurses
 * into (alphas->child, node->child_2C) and (alphas->sibling, node->sibling_30) when
 * those nodes exist. Retail loads the base byte through the GQR2 u8 fast cast
 * (psq_l), an exact conversion, rounds floor's double result to single and stores
 * through the GQR2 u8 fast cast (psq_st), which truncates toward zero and saturates
 * to 0..255, as below. A zero stride (a divw by zero, undefined in retail) is taken
 * as no vertices instead of trapping.
 */

static u32 u8sat(f32 value)
{
    if (!(value > 0.0f)) {
        return 0;
    }
    if (value >= 255.0f) {
        return 255;
    }
    return (u32)value;
}

void battle_model_tree_fade_vertex_alpha(void *alphas, void *node, f32 fade)
{
    BattleModelTreeFadeVertexAlphaAlphas *tree = alphas;
    BattleModelTreeFadeVertexAlphaNode *object = node;

    if (object->model_04 != 0 && tree->bytes_00 != 0) {
        BattleModelTreeFadeVertexAlphaModel *model = (BattleModelTreeFadeVertexAlphaModel *)HOST(object->model_04);
        u32 *block = (u32 *)HOST(model->vertices_00);
        s16 format = (s16)(block[0] >> 16);
        s16 size = (s16)(block[0] & 0xFFFF);
        s32 stride = battle_stage_vertex_strides[(s16)(format - 0x20)];
        f32 scale = 1.0f - (-1.0f) * fade;
        s32 count = stride != 0 ? (s16)(size - 1) / stride : 0;
        u32 *word = block + 1;
        s32 i;

        for (i = 0; (s16)i < count; i++) {
            f32 base = (f32)tree->bytes_00[(s16)i];
            f32 faded = (f32)fn_802623AC(base * scale);

            word += stride;
            *word = (*word & 0x00FFFFFFu) | (u8sat(faded) << 24);
        }
    }

    if (object->child_2C != 0) {
        battle_model_tree_fade_vertex_alpha(tree->child_04, HOST(object->child_2C), fade);
    }
    if (object->sibling_30 != 0) {
        battle_model_tree_fade_vertex_alpha(tree->sibling_08, HOST(object->sibling_30), fade);
    }
}

/* --- 0x8000B8E4: build a model tree's vertex alpha table --- */

/*
 * Departure from the decomp: the nodes are the Ninja objects of model file data at their retail layout
 * (model_data.h): the model word (+0x04), the model's vertex list word (+0x00) and
 * the child and sibling links (+0x2C, +0x30) hold guest addresses, read through
 * HOST(), and the vertex list is host-order 32-bit words, so retail's halfword
 * loads of the chunk header (+0x00, +0x02) are the high and low halves of its first
 * word (as battle_model_tree_fade_vertex_alpha reads it). The alpha tree is host nodes of three host
 * pointers (battle_model_tree_fade_vertex_alpha reads them; battle_stage_object_create allocates the root), so each child
 * is allocated at sizeof(BattleModelTreeBuildAlphaTableOut) instead of retail 0xC. A zero stride (a
 * divw by zero, undefined in retail) is taken as no vertices, as in battle_model_tree_fade_vertex_alpha.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * For a node with a model: count = chunk size / stride (stride =
 * battle_stage_vertex_strides[format - 0x20] words), allocates count bytes and stores the top byte
 * of each vertex's last word (the vertices start at +0x08). It then builds the
 * child and sibling alpha nodes for the node's child and sibling.
 */

void battle_model_tree_build_alpha_table(BattleModelTreeBuildAlphaTableOut *out, BattleModelTreeBuildAlphaTableNode *node)
{
    u32 *header;
    u32 *cursor;
    s16 stride;
    s32 count;
    s16 processed;
    s16 written;
    u32 word;

    if (node->data_04 != 0) {
        header = HOST(*(GuestPtr *)HOST(node->data_04));
        cursor = header + 2;
        stride = battle_stage_vertex_strides[(s16)((s16)(header[0] >> 16) - 0x20)];
        count = stride != 0 ? (s16)(header[0] & 0xFFFF) / stride : 0;
        out->bytes_00 = arena_allocate_tracked(count);
        written = 0;
        processed = 0;
        if ((s16)count > 0) {
            /* Retail 8000BA3C/8000BA44 order the bulk increments differently
               from 8000BAA8/8000BAB0 in the scalar tail.
               Process eight records per batch, leaving one to eight for the tail. */
            s32 batch_limit = (s16)count - 8;
            if ((s16)count > 8) {
                for (; processed < (s16)batch_limit;) {
                    processed += 8;
                    word = cursor[stride - 1];
                    cursor += stride;
                    out->bytes_00[written] = word >> 24;
                    written++;
                    word = cursor[stride - 1];
                    cursor += stride;
                    out->bytes_00[written] = word >> 24;
                    written++;
                    word = cursor[stride - 1];
                    cursor += stride;
                    out->bytes_00[written] = word >> 24;
                    written++;
                    word = cursor[stride - 1];
                    cursor += stride;
                    out->bytes_00[written] = word >> 24;
                    written++;
                    word = cursor[stride - 1];
                    cursor += stride;
                    out->bytes_00[written] = word >> 24;
                    written++;
                    word = cursor[stride - 1];
                    cursor += stride;
                    out->bytes_00[written] = word >> 24;
                    written++;
                    word = cursor[stride - 1];
                    cursor += stride;
                    out->bytes_00[written] = word >> 24;
                    written++;
                    /* Finish the batch before advancing to its successor. */
                    word = cursor[stride - 1];
                    out->bytes_00[written] = word >> 24;
                    written++;
                    cursor += stride;
                }
            }
            for (; processed < (s16)count; processed++) {
                word = cursor[stride - 1];
                cursor += stride;
                out->bytes_00[written] = word >> 24;
                written++;
            }
        }
    }
    if (node->child_2C != 0) {
        ((s32 (*)(void **, s32, u8))arena_allocate_filled)((void **)&out->child_04, sizeof(BattleModelTreeBuildAlphaTableOut), 0);
        battle_model_tree_build_alpha_table(out->child_04, HOST(node->child_2C));
    }
    if (node->next_30 != 0) {
        ((s32 (*)(void **, s32, u8))arena_allocate_filled)((void **)&out->next_08, sizeof(BattleModelTreeBuildAlphaTableOut), 0);
        battle_model_tree_build_alpha_table(out->next_08, HOST(node->next_30));
    }
}

/* --- 0x8000BB28: create a stage object from the selected stage entry's record --- */

#define BATTLE_STAGE_OBJECT_CREATE_ENTRY(state) (&(state)->entries[(state)->selected])

#define BATTLE_STAGE_OBJECT_CREATE_RECORDS(state) ((Record *)HOST(BATTLE_STAGE_OBJECT_CREATE_ENTRY(state)->records))

/*
 * Departure from the decomp: the stage object is the host battle object shape
 * (battle_object.h), allocated at sizeof instead of retail 0x58: its 0x4C-byte record
 * (a BattleModelRef) keeps retail layout, so its model and texture-list words are guest
 * addresses, the 0x54-byte stage extra is the host pointer at +0x50 and the tail
 * follows at +0x58. The stage entries (battle_stage_state +0x28, 0x14 retail bytes each,
 * allocated by battle_stage_load_models_and_buffers) keep retail layout: their records, resource node, object
 * table and extra words are guest addresses; the records array is count * 0x50 bytes,
 * the 0x4C records followed by the 4-byte object table. The extra keeps retail layout
 * too (its alpha tree word at +0x4C a guest address), and the alpha tree root is
 * allocated as the three host pointers battle_model_tree_build_alpha_table and battle_model_tree_fade_vertex_alpha use. battle_model_record_read_chunk_value
 * stores a 32-bit word and texture_cache_register_list returns an s32 status, so both go through
 * 32-bit locals.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Looks up the record's model resource (battle_model_record_first_chunk_item) and, for the auxiliary types,
 * its first value (battle_model_record_read_chunk_value); creates the task for the record's type (battle_stage_task_kind_callback
 * kinds 0..3), copies the record into the object with the resource's texture list,
 * registers the object in the entry's table, loads the textures (or clears the list
 * when it is empty), sets the model and auxiliary word and writes the record back.
 * Unless the type is 255 it allocates the extra, records it in the entry and prepares
 * the model (chunk_edit_set_flag_4000_file); for the faded types whose second-level node carries chunk
 * tag 0x2A it builds the model's alpha tree (battle_model_tree_build_alpha_table) and sets extra flag
 * 0x40000000.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* The stage record, retail 0x4C bytes (BattleModelRef's slots). */
/* The stage extra, retail 0x54 bytes. */
/* A stage entry, retail 0x14 bytes. */

void battle_stage_object_create(int index_wide) {
    u8 index = (u8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 *resource;
    u32 extra;
    BattleStageState *state = &battle_stage_state;
    Object *object = 0;
    Payload *p;
    int resource_index = BATTLE_STAGE_OBJECT_CREATE_RECORDS(state)[index].resource;
    int type = BATTLE_STAGE_OBJECT_CREATE_RECORDS(state)[index].type;
    battle_model_record_first_chunk_item(((Resource *)HOST(BATTLE_STAGE_OBJECT_CREATE_ENTRY(state)->resource))->data, &resource, resource_index);
    switch (type) {
    case 7:
    case 8:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
        battle_model_record_read_chunk_value(((Resource *)HOST(BATTLE_STAGE_OBJECT_CREATE_ENTRY(state)->resource))->data, &extra, 0, resource_index);
        break;
    }
    switch (type) {
    case 1:
    case 7:
    case 15:
        object = task_set_task(task_layer4, battle_stage_task_kind_callback(0));
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 13:
    case 17:
    case 18:
    case 19:
    case 20:
        object = task_set_task(task_layer4, battle_stage_task_kind_callback(1));
        break;
    case 6:
    case 8:
    case 16:
        object = task_set_task(task_layer4, battle_stage_task_kind_callback(2));
        break;
    case 9:
    case 10:
    case 11:
    case 12:
    case 14:
        object = task_set_task(task_layer4, battle_stage_task_kind_callback(3));
        break;
    }
    arena_allocate_filled(&object->payload, sizeof(Payload), 0);
    p = object->payload;
    p->record = BATTLE_STAGE_OBJECT_CREATE_RECORDS(state)[index];
    p->record.animation = GUEST(resource + 2);
    ((GuestPtr *)HOST(BATTLE_STAGE_OBJECT_CREATE_ENTRY(state)->objects))[index] = GUEST(p);
    if (*(u32 *)HOST(p->record.animation))
        p->record.handle = (u32)texture_cache_register_list(HOST(p->record.animation));
    else
        p->record.animation = 0;
    p->record.model = resource[0];
    switch (type) {
    case 7:
    case 8:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
        p->record.extra = extra;
        break;
    }
    BATTLE_STAGE_OBJECT_CREATE_RECORDS(state)[index] = p->record;
    if (type != 255) {
        arena_allocate_filled(&p->extra, 0x54, 0);
        BATTLE_STAGE_OBJECT_CREATE_ENTRY(state)->extra = GUEST(p->extra);
        chunk_edit_set_flag_4000_file(HOST(p->record.model));
    }
    switch (type) {
    case 6:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 14:
    case 16:
        if (battle_ninja_has_chunk_tag_2a(HOST(*(GuestPtr *)((u8 *)HOST(*(GuestPtr *)((u8 *)HOST(p->record.model) + 0x2C)) + 0x2C))) == 1) {
            Extra *x = p->extra;
            void *alphas;
            /* Retail allocates 12 bytes: three pointers, host-sized here. */
            arena_allocate_filled(&alphas, 3 * sizeof(void *), 0);
            x->nested = GUEST(alphas);
            battle_model_tree_build_alpha_table(alphas, HOST(p->record.model));
            p->extra->flags |= 0x40000000u;
        }
        break;
    }
}

/* --- 0x8000BE28: create a stage effect object (kind 0xC --- */

/*
 * Departure from the decomp: the .sst command record keeps its retail 0x10 bytes, so
 * its data word (+0x0C) is a guest address; the stage entry (battle_stage_state +0x28)
 * keeps retail layout, so its object table word (+0x08) is a guest address. The
 * object is a host battle object (battle_object.h), allocated at sizeof instead of
 * retail 0x58, with its 0x50-byte payload as the host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the command's index is below the selected entry's count and its +0x20 value
 * is nonzero, creates a kind 0xC task (battle_stage_task_kind_callback) with an object and a 0x50-byte
 * payload, and copies the command's values and position into it, with the entry's
 * first stage object address and its extra address.
 */

void battle_stage_effect_create_kind_c(BattleStageEffectCreateKindCOuter *command) {
    BattleStageEffectCreateKindCInput *input = HOST(command->input);
    BattleStageState *state = &battle_stage_state;

    if (input->index < state->entries[state->selected].count && input->field_20 != 0) {
        BattleStageEffectCreateKindCObject *object = task_set_task(task_layer4, battle_stage_task_kind_callback(0xC));
        BattleStageEffectCreateKindCInner *inner;
        BattleStageEffectCreateKindCPayload *payload;

        arena_allocate_filled(&object->inner, sizeof(BattleObject), 0);
        inner = object->inner;
        arena_allocate_filled(&inner->payload, 0x50, 0);
        payload = inner->payload;

        payload->field_26 = input->field_22;
        payload->field_08 = input->field_04;
        payload->field_24 = input->field_20;
        payload->field_0A = input->field_06;
        payload->field_28 = input->field_24;
        payload->x = input->x;
        payload->y = input->y;
        payload->z = input->z;
        payload->value_0 = *(u32 *)HOST(state->entries[state->selected].objects);
        payload->value_4 = state->entries[state->selected].extra;
    }
}

/* --- 0x8000BF48: create a stage effect object (kind 0xB --- */

/*
 * Departure from the decomp: the .sst command record keeps its retail 0x10 bytes, so
 * its data word (+0x0C) is a guest address. The object is a host battle object
 * (battle_object.h), allocated at sizeof instead of retail 0x58, with its 0x38-byte
 * payload as the host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the command's index is below the selected entry's count and its count is
 * nonzero, creates a kind 0xB task (battle_stage_task_kind_callback) with an object and a 0x38-byte
 * payload, and copies the command's position, value and count into it.
 */

/* Spawns a kind-0xB effect task from a command when its index is below
   the selected entry's limit and its count is nonzero. Copies position,
   value and count into the task payload. */
void battle_stage_effect_create_kind_b(BattleStageEffectCreateKindCOuter* command) {
    BattleStageEffectCreateKindBInput* input = HOST(command->input);
    BattleStageState* state = &battle_stage_state;

    if (input->index < state->entries[state->selected].count && input->count != 0) {
        BattleStageEffectCreateKindBObject* object = task_set_task(task_layer4, battle_stage_task_kind_callback(0xB));
        BattleStageEffectCreateKindBInner* inner;
        BattleStageEffectCreateKindBPayload* payload;

        arena_allocate_filled(&object->inner, sizeof(BattleObject), 0);
        inner = object->inner;
        arena_allocate_filled(&inner->payload, 0x38, 0);
        payload = inner->payload;

        payload->x = input->x;
        payload->y = input->y;
        payload->z = input->z;
        payload->value_8 = input->value_4;
        payload->count = input->count;
    }
}

/* --- 0x8000C014: create a stage rotation object (kind 6 --- */

/*
 * Departure from the decomp: the .sst command record keeps its retail 0x10 bytes, so
 * its data word (+0x0C) is a guest address; the stage entry (battle_stage_state +0x28)
 * keeps retail layout, so its object table word (+0x08) is a guest address and the
 * table holds guest addresses. The object is a host battle object
 * (battle_object.h), allocated at sizeof instead of retail 0x58, with its 0x20-byte
 * payload as the host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the command's index is below the selected entry's count, creates a kind 6
 * task (battle_stage_task_kind_callback) with an object and a 0x20-byte payload: the command's value
 * and three axis values, a per-axis rate (0 for a zero axis, else lbl_80348128 *
 * (lbl_8034812C / (lbl_80348130 * axis)) truncated), and the address of the indexed
 * stage object.
 */

void battle_stage_rotation_create(BattleStageEffectCreateKindCOuter *command) {
    BattleStageRotationCreateInput *input = HOST(command->input);
    BattleStageState *state = &battle_stage_state;

    if (input->index < state->entries[state->selected].count) {
        BattleStageRotationCreateObject *object = task_set_task(task_layer4, battle_stage_task_kind_callback(6));
        BattleStageRotationCreateInner *inner;
        BattleStageRotationCreatePayload *payload;
        s32 i;
        arena_allocate_filled(&object->inner, sizeof(BattleObject), 0);
        inner = object->inner;
        arena_allocate_filled(&inner->payload, 0x20, 0);
        payload = inner->payload;
        payload->value_0C = input->value_04;
        for (i = 0; i < 3; i++) {
            payload->axes[i] = input->axes[i];
            if (0.0f == input->axes[i]) {
                payload->rates[i] = 0;
            } else {
                payload->rates[i] = (s32)(182.04445f * (360.0f / (30.0f * input->axes[i])));
            }
        }
        payload->value_1C = ((u32 *)HOST(state->entries[state->selected].objects))[input->index];
    }
}

/* --- 0x8000C19C: run a stage table's command list --- */

#define BATTLE_STAGE_RUN_COMMAND_LIST_ENTRY battle_stage_state.entries[battle_stage_state.selected]

#define BATTLE_STAGE_RUN_COMMAND_LIST_RECORDS ((BattleStageRunCommandListRecord *)HOST(BATTLE_STAGE_RUN_COMMAND_LIST_ENTRY.records))

#define BATTLE_STAGE_RUN_COMMAND_LIST_RUNTIME ((GuestPtr *)HOST(BATTLE_STAGE_RUN_COMMAND_LIST_ENTRY.objects))

/*
 * Departure from the decomp: the
 * .sst command records keep their retail 0x10 bytes, so their data word (+0x0C,
 * relocated by battle_stage_layout_command_buffer) is a guest address; the stage entries (battle_stage_state
 * +0x28) keep retail layout (0x14 bytes: records, resource node, object table and
 * extra words are guest addresses) and so do the 0x4C-byte stage records copied
 * from the command data (model and node words guest addresses) and the small
 * command payloads (their object words are copied from the entry's object table).
 * The objects created here are host battle objects (battle_object.h), allocated at
 * sizeof instead of retail 0x58, with the command payload as the host pointer at
 * +0x50 and the model word a guest address.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Walks the command records until a negative kind, dispatching on (group << 16) |
 * kind: 0 loads the selected entry's records (the count is the node model's first
 * word; each record is copied from the command data, given the entry's node and
 * created by battle_stage_object_create); 1 runs battle_stage_lights_start_list; 2, 3, 8 create a kind 4, 5 or 9
 * object on a node of a record's model (ninja_tree_nth_node_preorder) with a block, a pair or five
 * values; 6, 7, 9 create kind 7, 8 or 10 objects that point at a record's stage
 * object; 4, 10, 11 go to battle_stage_rotation_create, battle_stage_effect_create_kind_b, battle_stage_effect_create_kind_c. Index checks use
 * the entry's count.
 */

static inline void battle_stage_run_command_list_load(BattleStageRunCommandListCommand *command) {
    BattleStageRunCommandListRecord *source;
    s32 i;

    battle_stage_state.entries[battle_stage_state.selected].count =
        (u8)*((BattleStageRunCommandListResource *)HOST(BATTLE_STAGE_RUN_COMMAND_LIST_ENTRY.resource))->data_08;
    battle_stage_state.entries[battle_stage_state.selected].records =
        GUEST(arena_allocate_tracked(battle_stage_state.entries[battle_stage_state.selected].count * 0x50));
    battle_stage_state.entries[battle_stage_state.selected].objects =
        GUEST(BATTLE_STAGE_RUN_COMMAND_LIST_RECORDS + battle_stage_state.entries[battle_stage_state.selected].count);
    source = HOST(command->data_0C);
    for (i = 0; i < battle_stage_state.entries[battle_stage_state.selected].count; i++) {
        BATTLE_STAGE_RUN_COMMAND_LIST_RECORDS[i] = source[i];
        BATTLE_STAGE_RUN_COMMAND_LIST_RECORDS[i].resource_10 =
            battle_stage_state.entries[battle_stage_state.selected].resource;
        ((void (*)(u8))battle_stage_object_create)((u8)i);
    }
}

static inline void battle_stage_run_command_list_spawn(BattleStageRunCommandListCommand *command) {
    BattleStageRunCommandListObject *object;
    BattleStageRunCommandListSpawn *input;
    BattleStageRunCommandListInner *inner;

    input = HOST(command->data_0C);
    if (input->index_00 < battle_stage_state.entries[battle_stage_state.selected].count) {
        object = task_set_task(task_layer4, battle_stage_task_kind_callback(4));
        arena_allocate_filled(&object->inner_24, sizeof(BattleObject), 0);
        inner = object->inner_24;
        inner->model_00 = GUEST(ninja_tree_nth_node_preorder(HOST(BATTLE_STAGE_RUN_COMMAND_LIST_RECORDS[input->index_00].model_00), input->key_02));
        arena_allocate_filled(&inner->payload_4C, 0x4C, 0);
        inner->payload_4C.spawn->block_0C = input->block_04;
        inner->payload_4C.spawn->marker_04 = -1;
    }
}

static inline void battle_stage_run_command_list_pair(BattleStageRunCommandListCommand *command) {
    BattleStageRunCommandListObject *object;
    BattleStageRunCommandListPair *input;
    BattleStageRunCommandListInner *inner;

    input = HOST(command->data_0C);
    if (input->index_00 < battle_stage_state.entries[battle_stage_state.selected].count) {
        object = task_set_task(task_layer4, battle_stage_task_kind_callback(5));
        arena_allocate_filled(&object->inner_24, sizeof(BattleObject), 0);
        inner = object->inner_24;
        inner->model_00 = GUEST(ninja_tree_nth_node_preorder(HOST(BATTLE_STAGE_RUN_COMMAND_LIST_RECORDS[input->index_00].model_00), input->key_02));
        arena_allocate_filled(&inner->payload_4C, 0x8, 0);
        inner->payload_4C.pair->first_04 = input->first_04;
        inner->payload_4C.pair->second_06 = input->second_06;
    }
}

static inline void battle_stage_run_command_list_scalar(BattleStageRunCommandListCommand *command) {
    BattleStageRunCommandListObject *object;
    BattleStageRunCommandListFloatEntry *input;
    BattleStageRunCommandListInner *inner;

    input = HOST(command->data_0C);
    if (input->index_00 < battle_stage_state.entries[battle_stage_state.selected].count) {
        object = task_set_task(task_layer4, battle_stage_task_kind_callback(7));
        arena_allocate_filled(&object->inner_24, sizeof(BattleObject), 0);
        inner = object->inner_24;
        arena_allocate_filled(&inner->payload_4C, 0xC, 0);
        inner->payload_4C.scalar->value_00 = input->value_04;
        inner->payload_4C.scalar->value_04 = input->value_08;
        inner->payload_4C.scalar->runtime_08 = BATTLE_STAGE_RUN_COMMAND_LIST_RUNTIME[input->index_00];
    }
}

static inline void battle_stage_run_command_list_vector(BattleStageRunCommandListCommand *command) {
    BattleStageRunCommandListObject *object;
    BattleStageRunCommandListFloatPair *input;
    BattleStageRunCommandListInner *inner;

    input = HOST(command->data_0C);
    if (input->index_00 < battle_stage_state.entries[battle_stage_state.selected].count) {
        object = task_set_task(task_layer4, battle_stage_task_kind_callback(8));
        arena_allocate_filled(&object->inner_24, sizeof(BattleObject), 0);
        inner = object->inner_24;
        arena_allocate_filled(&inner->payload_4C, 0x10, 0);
        inner->payload_4C.vector->first_00 = input->first_04;
        inner->payload_4C.vector->second_04 = input->second_08;
        inner->payload_4C.vector->third_08 = 0.0f;
        inner->payload_4C.vector->runtime_0C = BATTLE_STAGE_RUN_COMMAND_LIST_RUNTIME[input->index_00];
    }
}

static inline void battle_stage_run_command_list_five(BattleStageRunCommandListCommand *command) {
    BattleStageRunCommandListObject *object;
    BattleStageRunCommandListFive *input;
    BattleStageRunCommandListInner *inner;

    input = HOST(command->data_0C);
    if (input->index_00 < battle_stage_state.entries[battle_stage_state.selected].count) {
        object = task_set_task(task_layer4, battle_stage_task_kind_callback(9));
        arena_allocate_filled(&object->inner_24, sizeof(BattleObject), 0);
        inner = object->inner_24;
        inner->model_00 = GUEST(ninja_tree_nth_node_preorder(HOST(BATTLE_STAGE_RUN_COMMAND_LIST_RECORDS[input->index_00].model_00), input->key_02));
        arena_allocate_filled(&inner->payload_4C, 0x10, 0);
        inner->payload_4C.five->values_00[0] = input->values_04[0];
        inner->payload_4C.five->values_00[1] = input->values_04[1];
        inner->payload_4C.five->values_00[2] = input->values_04[2];
        inner->payload_4C.five->values_00[3] = input->values_04[3];
        inner->payload_4C.five->values_00[4] = input->values_04[4];
    }
}

static inline void battle_stage_run_command_list_single(BattleStageRunCommandListCommand *command) {
    BattleStageRunCommandListObject *object;
    BattleStageRunCommandListShort *input;
    BattleStageRunCommandListInner *inner;

    input = HOST(command->data_0C);
    if (input->index_00 < battle_stage_state.entries[battle_stage_state.selected].count) {
        object = task_set_task(task_layer4, battle_stage_task_kind_callback(10));
        arena_allocate_filled(&object->inner_24, sizeof(BattleObject), 0);
        inner = object->inner_24;
        arena_allocate_filled(&inner->payload_4C, 0x8, 0);
        inner->payload_4C.single->value_04 = input->value_08;
        inner->payload_4C.single->runtime_00 = BATTLE_STAGE_RUN_COMMAND_LIST_RUNTIME[input->index_00];
    }
}

void battle_stage_run_command_list(BattleStageRunCommandListCommand *command) {
    s16 kind;
    s16 group;

    for (;;) {
        kind = command->kind_00;
        group = command->group_02;
        if (kind < 0) {
            break;
        }
        switch ((group << 16) | kind) {
        case 0:
            battle_stage_run_command_list_load(command);
            break;
        case 1:
            battle_stage_lights_start_list(HOST(command->data_0C));
            break;
        case 2:
            battle_stage_run_command_list_spawn(command);
            break;
        case 3:
            battle_stage_run_command_list_pair(command);
            break;
        case 4:
            battle_stage_rotation_create(command);
            break;
        case 6:
            battle_stage_run_command_list_scalar(command);
            break;
        case 7:
            battle_stage_run_command_list_vector(command);
            break;
        case 8:
            battle_stage_run_command_list_five(command);
            break;
        case 9:
            battle_stage_run_command_list_single(command);
            break;
        case 10:
            battle_stage_effect_create_kind_b(command);
            break;
        case 11:
            battle_stage_effect_create_kind_c(command);
            break;
        }
        command++;
    }
}

/* --- 0x8000C7C0: lay out a stage command buffer --- */

/*
 * Departure from the decomp: the buffer
 * keeps its retail layout (a .sst archive payload, already in host order: battle_stage_load_models_and_buffers
 * converts it; battle_files.h), so each 0x10-byte record's payload word at +0xC holds a
 * guest address instead of a pointer, which the host would store at +0x10 over the next
 * record. The end of the payloads goes to battle_stage_state +0x24 as a guest address: that
 * word is 4 bytes on the host as well, and an 8-byte pointer would overwrite the stage
 * slot pointer behind it (battle_board_build_collision_grid reads the end).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * The payloads follow the count + 1 records back to back; each record gets the address
 * of its payload, the cursor advancing by the type's size (0: 0x4C, 1: 0xD0, 2: 0x44,
 * 3: 8, 4: 0x18, 6: 0x10, 7: 0x14, 8: 0x14, 9: 0xC, 10: 0x18, 11: 0x18; other types do
 * not advance). In mode 1 the end of the payloads goes to battle_stage_state +0x24. Then the
 * records are run (battle_stage_run_command_list).
 */

/* battle_stage_state: +0x24 is a 4-byte word on the host too (config/retail_data.json; the
 * stage slot pointer follows at host +0x28), so the end is kept as a guest address. */

void battle_stage_layout_command_buffer(int mode, CommandBuffer *buffer) {
    u32 count;
    u8 index;
    CommandRecord *records;
    u8 *payload;

    payload = (u8 *)buffer->records;
    index = 0;
    records = buffer->records;
    count = buffer->count;
    payload += (count + 1) * sizeof(CommandRecord);

    while (index < count) {
        CommandRecord *record = &records[index];
        record->payload = GUEST(payload);

        switch (record->type) {
        case 0:
            payload += 0x4C;
            break;
        case 1:
            payload += 0xD0;
            break;
        case 2:
            payload += 0x44;
            break;
        case 3:
            payload += 0x08;
            break;
        case 4:
            payload += 0x18;
            break;
        case 6:
            payload += 0x10;
            break;
        case 7:
            payload += 0x14;
            break;
        case 8:
            payload += 0x14;
            break;
        case 9:
            payload += 0x0C;
            break;
        case 10:
            payload += 0x18;
            break;
        case 11:
            payload += 0x18;
            break;
        }
        index++;
    }

    if (mode == 1) {
        battle_stage_state.cell_map = GUEST(payload);
    }

    battle_stage_run_command_list(records);
}

/* --- 0x8000C8AC: load a stage model into the resource list --- */

/*
 * Departure from the decomp: the loaded-resource list holds the host nodes of battle_resource.h, so a new node is
 * allocated and cleared at sizeof(BattleResourceNode) instead of 0x44, and the archive
 * entry keeps its retail layout: its data word is the guest address battle_stage_load_models_and_buffers
 * relocated it to.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Names the model "s%02d%02d"-style from the stage number (battle_stage_state +0x00) and the
 * entry key. With an empty list head, copies the entry's data into a new block, relocates
 * it (model_load_register_textures), adjusts its chunk models (battle_model_skip_chunk_headers) and names the head, count 0.
 * Otherwise walks the list: a node with this name ends the walk; at the end a new node is
 * appended and loaded the same way.
 */

void battle_stage_load_model(BattleArchiveEntry *input) {
    char name[0x20];
    BattleResourceNode *next;
    BattleResourceNode *node;

    fn_8025CB24(name, battle_stage_model_format, battle_stage_state.stage_number, (s16)input->key_00);
    node = battle_loaded_resources;

    if (node->model_08 == 0) {
        void *payload;

        payload = arena_allocate_tracked(input->size_08);
        memcpy(payload, HOST(input->data_04), input->size_08);
        node->model_08 = model_load_register_textures(payload);
        battle_model_skip_chunk_headers(node);
        fn_8025F120(node->name_10, name);
        node->count_04 = 0;
    } else {
        for (;;) {
            if (node->model_08 != 0) {
                if (fn_8025EF88(name, node->name_10) == 0) {
                    break;
                }
            }

            if (node->next_40 != 0) {
                node = node->next_40;
            } else {
                void *payload;

                node->next_40 = arena_allocate_tracked(sizeof(BattleResourceNode));
                next = node->next_40;
                memset(next, 0, sizeof(BattleResourceNode));
                next->previous_48 = node;
                payload = arena_allocate_tracked(input->size_08);
                memcpy(payload, HOST(input->data_04), input->size_08);
                next->model_08 = model_load_register_textures(payload);
                battle_model_skip_chunk_headers(next);
                fn_8025F120(next->name_10, name);
                next->count_04 = 0;
                break;
            }
        }
    }
}

/* --- 0x8000C9F8: load or transfer the two sequence resource buffers --- */

/*
 * battle_shared_buffers_load: load or transfer the two sequence resource buffers.
 *
 * Game: for each of the two slots of battle_stage_files loads the buffer or takes it over, as the decomp
 *   note.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes battle_stage_files.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_shared_buffers_load(void **output_0, void **output_1) {
    char path[0x20];
    BattleSharedBuffersLoadLoader *loader_0;
    u32 size_0;

    if (battle_stage_files.owned[0] == 0) {
        fn_8025CB24(path, battle_stage_buffer0_format, battle_stage_state.stage_number);
        loader_0 = file_open_forward(path);
        size_0 = loader_0->size_54;
        *output_0 = arena_allocate_tracked(size_0);
        file_load_into_buffer_waiting(loader_0, *output_0, size_0);
        stepped_loader_release_forward(loader_0);
    } else {
        arena_move_to_list(0, battle_stage_files.owned[0]);
        *output_0 = battle_stage_files.owned[0];
        battle_stage_files.owned[0] = 0;
    }

    if (battle_stage_files.owned[1] == 0) {
        BattleSharedBuffersLoadLoader *loader_1;
        u32 size_1;

        fn_8025CB24(path, battle_stage_buffer1_format, battle_stage_state.stage_number);
        loader_1 = file_open_forward(path);
        size_1 = loader_1->size_54;
        *output_1 = arena_allocate_tracked(size_1);
        file_load_into_buffer_waiting(loader_1, *output_1, size_1);
        stepped_loader_release_forward(loader_1);
    } else {
        arena_move_to_list(0, battle_stage_files.owned[1]);
        *output_1 = battle_stage_files.owned[1];
        battle_stage_files.owned[1] = 0;
    }
}

/* --- 0x8000CB44: load the stage's models and command buffers --- */

/*
 * Departure from the decomp: the stage archives sNNN.sml (models) and sNNN.sst (command buffers) are put
 * into host byte order here, where both arrive (battle_shared_buffers_load reads them or hands over
 * the read-ahead copies), together with each command buffer (battle_files.h; plan
 * section 5.3); the archives keep their retail layout (battle_resource.h,
 * BattleArchive), so each entry's data offset is relocated to a guest address instead
 * of `offset + (u32)table`. The model goes to battle_resource_node_from_memory as a pointer. The stage slots
 * (battle_stage_state +0x28, retail 0x14 bytes each in a count * 0x2C block) keep their retail
 * layout as their readers do (battle_stage_object_create's override), so the resource node battle_resource_node_from_memory
 * finds is stored as a guest address through a local instead of straight into the
 * slot.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Clears the stage (battle_shared_model_load), takes the stage number, gets both archives, allocates
 * the slot array and for each model entry: relocates it, loads it into the resource list
 * (battle_stage_load_model), finds or loads it again by its "s%02d%02d.mld" / "s%03d%02d.mld" name
 * into the slot (battle_resource_node_from_memory), relocates the matching command entry and runs its buffer
 * (battle_stage_layout_command_buffer, mode i * 2 + 1). Frees the model archive.
 */

/* A stage slot, retail layout (battle_stage_object_create, battle_stage_run_command_list). */

void battle_stage_load_models_and_buffers(void)
{
    char name[0x40];
    void *resource_0;
    void *resource_1;
    BattleArchive *table;
    BattleArchive *commands;
    BattleArchiveEntry *entries;
    BattleArchiveEntry *records;
    u8 i;
    BattleResourceNode *node;

    battle_shared_model_load();
    battle_stage_state.stage_number = (u8)battle_setup.stage;
    battle_shared_buffers_load(&resource_0, &resource_1);
    table = resource_0;
    commands = resource_1;
    skies_battle_archive_to_host(table, battle_block_length(table));
    if (skies_battle_archive_to_host(commands, battle_block_length(commands))) {
        s16 k;

        for (k = 0; k < commands->count_04; k++) {
            skies_battle_stage_commands_to_host((u8 *)commands + commands->entries_08[k].data_04,
                                                commands->entries_08[k].size_08);
        }
    }
    entries = table->entries_08;
    records = commands->entries_08;
    battle_stage_state.entries = arena_allocate_tracked(table->count_04 * 0x2C);
    for (i = 0; i < table->count_04; i++) {
        battle_stage_state.selected = i;
        entries[i].data_04 = GUEST((u8 *)table + entries[i].data_04);
        battle_stage_load_model(&entries[i]);
        if (battle_stage_state.stage_number < 100) {
            fn_8025CB24(name, "s%02d%02d.mld", battle_stage_state.stage_number, i);
        } else {
            fn_8025CB24(name, "s%03d%02d.mld", battle_stage_state.stage_number, i);
        }
        node = HOST(battle_stage_state.entries[i].resource);
        battle_resource_node_from_memory("/battle/", name, &node, HOST(entries[i].data_04));
        battle_stage_state.entries[i].resource = GUEST(node);
        records[i].data_04 = GUEST((u8 *)commands + records[i].data_04);
        battle_stage_layout_command_buffer(i * 2 + 1, HOST(records[i].data_04));
    }
    arena_free_list0_clone(resource_0);
}

/* --- 0x8000CC84: set or clear the stage state's flag 0x01000000 --- */

/* Sets (enable == 1) or clears flag 0x01000000 in battle_stage_state + 0x8. */
/*
 * battle_stage_set_flag_1000000: set or clear the stage state's flag 0x01000000.
 *
 * Game: sets it in battle_stage_state +8 when enable is 1, else clears it.
 * In: enable.
 * Out: none.
 * Side effects: writes battle_stage_state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_stage_set_flag_1000000(int enable) {
    if (enable == 1) {
        battle_stage_state.flags |= 0x01000000u;
    } else {
        battle_stage_state.flags &= ~0x01000000u;
    }
}

/* --- 0x8000CCBC: step one fade channel of a model --- */

/*
 * battle_model_fade_channel_step: step one fade channel of a model.
 *
 * Game: how a battle's stage fades away and back, for a spell with surroundings of its own among others. Channel 0 uses
 *   the +0x14 rate and flags 0x20000000 and 0x10000000, the other the +0x10 rate and the high pair; the model's
 *   opacity goes to -1 and back to 0 (or, with flag 0x01000000, its tint to 1 and back), and at 0 the flag is cleared.
 * In: the task of one of the stage's models; the channel (low 16 bits).
 * Out: 0 once the model is wholly faded out (its callers then don't draw it), else 1.
 * Side effects: writes the model's fade and the stage state; port: skies_battle_stage, for --weather.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int battle_model_fade_channel_step(SkiesTask *task, int channel_wide) { short channel = (short)channel_wide; /* skies: narrowed on entry, as on PowerPC */
    Model *model = ((Inner *)TASK_SLOT0(task))->model;
    int visible = 1;
    int mask = 0;
    short mode = 0;
    float step;
    if (channel == 0) {
        step = battle_stage_state.channel0_fade_step;
        if (battle_stage_state.flags & 0x20000000u) {
            mode = 2;
            mask = 0x20000000u;
        } else if (battle_stage_state.flags & 0x10000000u) {
            mode = 1;
            mask = 0x10000000u;
        }
    } else {
        step = battle_stage_state.fade_step;
        if (battle_stage_state.flags & 0x80000000u) {
            mode = 2;
            mask = 0x80000000u;
        } else if (battle_stage_state.flags & 0x40000000u) {
            mode = 1;
            mask = 0x40000000u;
        }
    }
    if (mode == 2) {
        if (!(battle_stage_state.flags & 0x01000000u)) {
            model->value10 += step;
            if (model->value10 <= -1.0f) {
                model->value10 = -1.0f;
                visible = 0;
            }
        } else {
            model->color = 255;
            model->amount -= step;
            if (model->amount >= 1.0f) {
                model->enabled = 0;
                model->amount = 1.0f;
                visible = 0;
            } else
                model->enabled = 1;
        }
    } else if (mode == 1) {
        if (!(battle_stage_state.flags & 0x01000000u)) {
            model->value10 += step;
            if (model->value10 >= 0.0f) {
                model->value10 = 0.0f;
                battle_stage_state.flags &= ~mask;
            }
        } else {
            model->enabled = 1;
            model->color = 255;
            model->amount -= step;
            if (model->amount <= 0.0f) {
                model->enabled = 0;
                model->amount = 0.0f;
                battle_stage_state.flags &= ~mask;
            } else
                model->enabled = 1;
        }
    } else {
        if (!(model->flags & 0x80000000u))
            model->value10 = 0.0f;
        model->value14 = 0.0f;
        model->value18 = 0.0f;
        model->value1C = 0.0f;
        if (battle_stage_state.flags & 0x01000000u) {
            if (battle_stage_state.flags & 0x08000000u) {
                model->enabled = 1;
                model->color = battle_stage_state.tint_color;
                model->amount = battle_stage_state.tint_level;
            } else {
                model->enabled = 0;
                model->amount = 0.0f;
            }
        }
    }
    skies_battle_stage |= visible ? SKIES_STAGE_RAN | SKIES_STAGE_SHOWS : SKIES_STAGE_RAN; /* port: --weather */
    return visible;
}
