/*
 * field_archives: the discovery and route archives and a field object's record textures.
 */

#include "guest.h"
#include "discovery_archive.h"
#include "field_actor.h"

typedef signed short s16;

typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;
typedef signed int s32;

typedef struct MarkerFrameDrawSmallObject {
    f32 value_00;
    s16 value_04;
    s16 value_06;
    f32 value_08;
    f32 value_0C;
} MarkerFrameDrawSmallObject;

typedef struct DiscoveryArchiveReleaseInner {
    char pad_00[0x20];
    GuestPtr value_20; /* texture list */
} DiscoveryArchiveReleaseInner;

typedef struct DiscoveryArchiveReleaseObject {
    char pad_00[4];
    GuestPtr inner_04; /* DiscoveryArchiveReleaseInner * */
} DiscoveryArchiveReleaseObject;

typedef struct DiscoveryArchiveLoadResourceOwner {
    char pad_00[0x20];
    GuestPtr model_20; /* texture list */
} DiscoveryArchiveLoadResourceOwner;

typedef struct DiscoveryArchiveLoadResource {
    char pad_00[4];
    GuestPtr owner_04; /* DiscoveryArchiveLoadResourceOwner * */
} DiscoveryArchiveLoadResource;

typedef struct Resource {
    u8 pad0[0x14];
    float x;
} Resource;

typedef struct ResourceStripDrawShiftedRecord {
    unsigned char pad_00[0x20];
    GuestPtr textures_20;
} ResourceStripDrawShiftedRecord;

typedef struct ResourceStripDrawShiftedModel {
    unsigned char pad_00[4];
    GuestPtr records_04; /* ResourceStripDrawShiftedRecord[] */
} ResourceStripDrawShiftedModel;

typedef struct FieldObjectRegisterTexturesInner {
    u8 pad_00[0x04];
    u32 field_04;
} FieldObjectRegisterTexturesInner;

typedef struct FieldObjectRegisterTexturesMiddle {
    u8 pad_00[0x20];
    GuestPtr inner_20;
} FieldObjectRegisterTexturesMiddle;

typedef struct FieldObjectRegisterTexturesOuter {
    u8 pad_000[0x1C8];
    GuestPtr middle_1C8;
} FieldObjectRegisterTexturesOuter;

typedef struct ObjectTexturesRegisterInner {
    u8 pad0[0x4];
    unsigned int field_04 /* guest address: void * */;
} ObjectTexturesRegisterInner;

typedef struct FieldRecordModelTexturesEntry {
    GuestPtr result_00;
    u32 field_04;
} FieldRecordModelTexturesEntry;

typedef struct FieldRecordModelTexturesList {
    s32 count_00;
    GuestPtr entries_04[1];
} FieldRecordModelTexturesList;

typedef struct FieldRecordModelTexturesBackref {
    char pad_00[0x14];
    GuestPtr list_14;
} FieldRecordModelTexturesBackref;

typedef struct SelectionArchive SelectionArchive;

typedef struct SelectionState SelectionState;

typedef struct SelectionPayload {
    GuestPtr resource;
    u32 owner;
} SelectionPayload;

typedef struct SelectionEntry {
    GuestPtr resource;
    u32 flags;
    SelectionPayload payload;
} SelectionEntry;

typedef struct SelectionTable {
    int count;
    GuestPtr entries[1];
} SelectionTable;

_Static_assert(__builtin_offsetof(DiscoveryArchiveReleaseInner, value_20) == 0x20, "texture list at record +0x20 (model_data.h)");
_Static_assert(__builtin_offsetof(DiscoveryArchiveReleaseObject, inner_04) == 0x04, "records word at file +0x04 (model_data.h)");
_Static_assert(__builtin_offsetof(DiscoveryArchiveLoadResourceOwner, model_20) == 0x20, "texture list at record +0x20 (model_data.h)");
_Static_assert(__builtin_offsetof(DiscoveryArchiveLoadResource, owner_04) == 0x04, "records word at file +0x04 (model_data.h)");
_Static_assert(__builtin_offsetof(ResourceStripDrawShiftedModel, records_04) == 0x04, "the model file's records word is +0x04 (model_data.h)");
_Static_assert(__builtin_offsetof(ResourceStripDrawShiftedRecord, textures_20) == 0x20, "a record's texture list is +0x20 (model_data.h)");
_Static_assert(__builtin_offsetof(FieldObjectRegisterTexturesMiddle, inner_20) == 0x20, "record texture list is retail +0x20");
_Static_assert(__builtin_offsetof(FieldObjectRegisterTexturesOuter, middle_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(FieldObjectRegisterTexturesOuter) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(SelectionEntry) == 0x10, "a resolved model reference is 0x10 bytes");
_Static_assert(__builtin_offsetof(SelectionTable, entries) == 0x04, "model list items start at +0x04");

extern char discovery_archive_load_path[];
extern char route_archive_path[];
extern void *discovery_sprites_1;
extern void *discovery_sprites_0;
extern void *discovery_archive;
extern void *route_archive_sprites;
extern void *route_archive;
extern ResourceStripDrawShiftedModel *route_archive_model;
extern void *field_menu_sprites0;
extern void *field_menu_sprites2;
extern void *field_menu_sprites3;
extern void *player_actor;
extern u8 uv_manager;
extern DiscoveryArchiveReleaseObject *menu_sprite_model;

extern s32 camera_input_step(s32 mode);
extern s32 angle_ease_toward(s32 target, s32 current, float step);
extern void camera_tracked_actor_pose(void *transform, void *result);
extern s32 angle_difference_wrapped(s32 first, s32 second);
extern void field_sprite_group_queue(const void *source, s32 value, f32 first, f32 second, f32 third);
extern void route_task_release(void *object);
extern s32 actor_has_script_target(void *object);
extern void sprite_group_draw_quads_state_default(void *list, void *state_flags, void *mode, void *flags, f32 value0, f32 value1, f32 value2, f32 value3);
extern void sprite_group_draw_quads_state2_default(void *resource, void *state_flags, void *mode, void *flags, f32 value0, f32 value1, f32 value2, f32 value3);
/* skies: the definition's unused fourth pointer is passed (0), so the floats reach the registers Windows x64 reads them from (the development notes, "Windows x64 numbers argument registers by position") */
extern void sprite_group_emit_menu_second(void *group, void *state_flags, void *state_mode, void *unused, f32 value0, f32 value1, f32 value2, f32 value3);
extern void sprite_group_emit_menu_fourth(void *resource, void *depth, void *state_mode, f32 value0, f32 value1, f32 value2, f32 value3);
extern void sprite_group_emit_to_ring_state2(Resource *, int, int, float, float, float, float, float, float, void *);
extern u8 *sprite_file_find_group(void *table, u32 index);
extern void sprite_file_release_table(void *object);
extern void sprite_file_index(void *resource, void *file);
extern DiscoveryArchiveLoadResource *model_load_register_textures(void *resource);
extern void rotation_length_vector(void *output, void *input, float angle);
extern void texture_slot_free_allocation(void *allocation);
extern void texture_slot_release(void *owner, void *allocation);
extern void words_copy_block(void *dst, void *src, s32 size);
extern DiscoveryArchive *arena_allocate_or_move_list0(DiscoveryArchive *archive, s32 size);
extern void arena_free_list0_clone(void *object);
extern void *arena_allocate_tracked(s32 size);
extern s32 archive_total_size(DiscoveryArchive *archive);
extern s32 archive_member_size(DiscoveryArchive *archive, s32 index);
extern void *archive_member_data(DiscoveryArchive *archive, s32 index);
extern DiscoveryArchive *archive_load_whole(char *path);
extern void texture_cache_release_list(void *value, int mode);
extern void texture_cache_register_list(void *model);

f32 marker_frame_draw_small(MarkerFrameDrawSmallObject *object);
void marker_draw_mode2(void* object);
f32 marker_frame_draw_small_twin(MarkerFrameDrawSmallObject *object);
f32 marker_frame_draw_large(MarkerFrameDrawSmallObject *object);
f32 discovery_banner_frame_draw(MarkerFrameDrawSmallObject *object);
void discovery_archive_release(void);
void discovery_resources_start_load(void* object);
DiscoveryArchive *discovery_archive_load(void);
float resource_strip_draw_shifted(float offset, float scale);
void route_archive_release(void);
void route_archive_load(void);
void route_task_release_models(void *object);
int field_object_register_textures(FieldObjectRegisterTexturesOuter *outer);
int object_textures_register(FieldActor *outer);
void *field_record_model_textures(void **out, FieldRecordModelTexturesBackref *backref, s32 index);
void field_object_select_model(SelectionState* state, int index);
void camera_kind11_update(u8 *object);

/* --- 0x800C2650: draw the four pieces of the small marker frame --- */

/*
 * marker_frame_draw_small: draw the four pieces of the small marker frame.
 *
 * Game: draws sprite groups 0x51, 7, 0x54 and 0x47 at the marker's position, each a little nearer.
 * In: the marker record: depth, x, y, two scales.
 * Out: the depth after the last piece.
 * Side effects: draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
f32 marker_frame_draw_small(MarkerFrameDrawSmallObject *object)
{
    u8 *resource;
    f32 value;

    value = object->value_00;

    resource = sprite_file_find_group(field_menu_sprites2, 0x51);
    *(f32 *)(resource + 0x14) = (f32)object->value_04;
    *(f32 *)(resource + 0x18) = (f32)object->value_06;
    sprite_group_draw_quads_state2_default(resource, (void *)0, (void *)0, (void *)1,
                value, 0.0f, object->value_0C, object->value_08);

    value += 10.0f;
    resource = sprite_file_find_group(field_menu_sprites0, 7);
    *(f32 *)(resource + 0x14) = (f32)object->value_04;
    *(f32 *)(resource + 0x18) = (f32)object->value_06;
    sprite_group_draw_quads_state2_default(resource, (void *)0, (void *)0, (void *)0,
                value, 0.0f, object->value_0C, object->value_08);

    value += 100.0f;
    resource = sprite_file_find_group(field_menu_sprites2, 0x54);
    *(f32 *)(resource + 0x14) = (f32)object->value_04;
    *(f32 *)(resource + 0x18) = (f32)object->value_06;
    sprite_group_draw_quads_state2_default(resource, (void *)0, (void *)0, (void *)1,
                value, 0.0f, object->value_0C, object->value_08);

    value += 20.0f;
    resource = sprite_file_find_group(field_menu_sprites3, 0x47);
    *(f32 *)(resource + 0x14) = (f32)object->value_04;
    *(f32 *)(resource + 0x18) = (f32)object->value_06;
    sprite_group_emit_menu_fourth(resource, (void *)0, (void *)0,
                value, 0.0f, object->value_0C, object->value_08);

    value += 20.0f;
    return value;
}

/* --- 0x800C285C: marker draw mode 2 (menu_node_draw_object_marker) --- */

/* Marker draw mode 2 (menu_node_draw_object_marker): calls marker_frame_draw_large and drops its f32
 * result (the callee is declared void here). */
void marker_draw_mode2(void* object) {
    marker_frame_draw_large(object);
}

/* --- 0x800C287C: draw the four pieces of the small marker frame (twin) --- */

/*
 * marker_frame_draw_small_twin: draw the four pieces of the small marker frame (twin).
 *
 * Game: the same code as marker_frame_draw_small.
 * In: the marker record: depth, x, y, two scales.
 * Out: the depth after the last piece.
 * Side effects: draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
f32 marker_frame_draw_small_twin(MarkerFrameDrawSmallObject *object)
{
    u8 *resource;
    f32 value;

    value = object->value_00;

    resource = sprite_file_find_group(field_menu_sprites2, 0x51);
    *(f32 *)(resource + 0x14) = (f32)object->value_04;
    *(f32 *)(resource + 0x18) = (f32)object->value_06;
    sprite_group_draw_quads_state2_default(resource, (void *)0, (void *)0, (void *)1,
                value, 0.0f, object->value_0C, object->value_08);

    value += 10.0f;
    resource = sprite_file_find_group(field_menu_sprites0, 7);
    *(f32 *)(resource + 0x14) = (f32)object->value_04;
    *(f32 *)(resource + 0x18) = (f32)object->value_06;
    sprite_group_draw_quads_state2_default(resource, (void *)0, (void *)0, (void *)0,
                value, 0.0f, object->value_0C, object->value_08);

    value += 100.0f;
    resource = sprite_file_find_group(field_menu_sprites2, 0x54);
    *(f32 *)(resource + 0x14) = (f32)object->value_04;
    *(f32 *)(resource + 0x18) = (f32)object->value_06;
    sprite_group_draw_quads_state2_default(resource, (void *)0, (void *)0, (void *)1,
                value, 0.0f, object->value_0C, object->value_08);

    value += 20.0f;
    resource = sprite_file_find_group(field_menu_sprites3, 0x47);
    *(f32 *)(resource + 0x14) = (f32)object->value_04;
    *(f32 *)(resource + 0x18) = (f32)object->value_06;
    sprite_group_emit_menu_fourth(resource, (void *)0, (void *)0,
                value, 0.0f, object->value_0C, object->value_08);

    value += 20.0f;
    return value;
}

/* --- 0x800C2A88: draw the five pieces of the large marker frame --- */

/*
 * marker_frame_draw_large: draw the five pieces of the large marker frame.
 *
 * Game: draws sprite groups 0x50, 6, 0x53, 0x46 and 0x70 at the marker's position, each a little
 *   nearer.
 * In: the marker record: depth, x, y, two scales.
 * Out: the depth after the last piece.
 * Side effects: draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
f32 marker_frame_draw_large(MarkerFrameDrawSmallObject *object)
{
    u8 *resource;
    f32 value;

    value = object->value_00;

    resource = sprite_file_find_group(field_menu_sprites2, 0x50);
    *(f32 *)(resource + 0x14) = (f32)object->value_04;
    *(f32 *)(resource + 0x18) = (f32)object->value_06;
    sprite_group_draw_quads_state2_default(resource, (void *)0, (void *)0, (void *)1,
                value, 0.0f, object->value_0C, object->value_08);

    value += 10.0f;
    resource = sprite_file_find_group(field_menu_sprites0, 6);
    *(f32 *)(resource + 0x14) = (f32)object->value_04;
    *(f32 *)(resource + 0x18) = (f32)object->value_06;
    sprite_group_draw_quads_state2_default(resource, (void *)0, (void *)0, (void *)0,
                value, 0.0f, object->value_0C, object->value_08);

    value += 100.0f;
    resource = sprite_file_find_group(field_menu_sprites2, 0x53);
    *(f32 *)(resource + 0x14) = (f32)object->value_04;
    *(f32 *)(resource + 0x18) = (f32)object->value_06;
    sprite_group_draw_quads_state2_default(resource, (void *)0, (void *)0, (void *)1,
                value, 0.0f, object->value_0C, object->value_08);

    value += 20.0f;
    resource = sprite_file_find_group(field_menu_sprites3, 0x46);
    *(f32 *)(resource + 0x14) = (f32)(object->value_04 + 0x20);
    *(f32 *)(resource + 0x18) = (f32)(object->value_06 + 0x1F);
    sprite_group_emit_menu_fourth(resource, (void *)0, (void *)0,
                value, 0.0f, object->value_0C, object->value_08);

    value += 20.0f;
    resource = sprite_file_find_group(field_menu_sprites2, 0x70);
    *(f32 *)(resource + 0x14) = (f32)(object->value_04 + 0x1D0);
    *(f32 *)(resource + 0x18) = (f32)(object->value_06 - 0x1B);
    sprite_group_draw_quads_state2_default(resource, (void *)0, (void *)0, (void *)1,
                value, 0.0f, object->value_0C, object->value_08);

    value += 20.0f;
    return value;
}

/* --- 0x800C2D18: draw the three pieces of the discovery banner --- */

/* Draws the three discovery banner frame pieces (HrsBin_Hakken tables
 * discovery_sprites_0 entries 1/3, discovery_sprites_1 entry 1) at the banner y/width,
 * advancing x by 0.01f/0.002f steps; returns the final x (discovery_banner_draw uses
 * it as the text scale). Fields: x, y, width, sx, sy. */
/*
 * discovery_banner_frame_draw: draw the three pieces of the discovery banner.
 *
 * Game: queues the first piece and draws the other two at the banner's position, each a little
 *   nearer.
 * In: the marker record: depth, x, y, two scales.
 * Out: the depth after the last piece, which discovery_banner_draw draws its text at.
 * Side effects: draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
f32 discovery_banner_frame_draw(MarkerFrameDrawSmallObject *object)
{
    u8 *resource;
    f32 value;

    value = object->value_00;

    resource = sprite_file_find_group(discovery_sprites_0, 1);
    *(f32 *)(resource + 0x14) = (f32)object->value_04;
    *(f32 *)(resource + 0x18) = (f32)object->value_06;
    field_sprite_group_queue(resource, 1, value, object->value_0C, object->value_08);

    /* +0.01f */
    value += 0.010000001f;
    resource = sprite_file_find_group(discovery_sprites_0, 3);
    *(f32 *)(resource + 0x14) = (f32)object->value_04;
    *(f32 *)(resource + 0x18) = (f32)object->value_06;
    sprite_group_draw_quads_state_default(resource, (void *)0, (void *)0, (void *)1,
                value, 0.0f, object->value_0C, object->value_08);

    value += 0.010000001f;
    /* +0.002f */
    value += 0.002f;
    resource = sprite_file_find_group(discovery_sprites_1, 1);
    *(f32 *)(resource + 0x14) = (f32)object->value_04;
    *(f32 *)(resource + 0x18) = (f32)object->value_06;
    sprite_group_emit_menu_second(resource, (void *)0, (void *)0, (void *)0,
                value, 0.0f, object->value_0C, object->value_08);

    value += 0.002f;
    return value;
}

/* --- 0x800C2EAC: release the discovery archive --- */

/*
 * Departure from the decomp: the model file
 * in menu_sprite_model (menu_sprite_model_load or discovery_archive_load) keeps its retail layout with guest
 * addresses (model_data.h), so its records word (+0x04) and the first record's texture
 * list (+0x20) are read through HOST(), as src/game/battle/fn_8000AA58.c reads them; the
 * decomp's 8-byte pointers read the records word at host +0x08 and the list as 8 bytes.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Releases the two sprite resources (sprite_file_release_table), shuts the model's textures down
 * (texture_cache_release_list) and frees it, then frees the archive, clearing the globals.
 */

void discovery_archive_release(void)
{
    if (discovery_sprites_0 != 0) {
        sprite_file_release_table(discovery_sprites_0);
    }
    if (discovery_sprites_1 != 0) {
        sprite_file_release_table(discovery_sprites_1);
    }
    if (menu_sprite_model != 0) {
        texture_cache_release_list(HOST(((DiscoveryArchiveReleaseInner *)HOST(menu_sprite_model->inner_04))->value_20), 1);
        arena_free_list0_clone(menu_sprite_model);
        menu_sprite_model = 0;
    }
    if (discovery_archive != 0) {
        arena_free_list0_clone(discovery_archive);
        discovery_archive = 0;
    }
}

/* --- 0x800C2F2C: starts loading the discovery resources (script_cmd_hakken phase 0) --- */

/* Starts loading the discovery resources (script_cmd_hakken phase 0).
 * discovery_archive_load takes no parameters, so the forwarded pointer is ignored. */
void discovery_resources_start_load(void* object) {
    ((void (*)(void *))discovery_archive_load)(object);
}

/* --- 0x800C2F4C: load the discovery archive --- */

/*
 * Departure from the decomp: the model file
 * model_load_register_textures parses from the archive's third entry (menu_sprite_model) keeps its retail
 * layout with guest addresses (model_data.h), so its records word (+0x04) and the first
 * record's texture list (+0x20) are read through HOST(), as src/game/battle/fn_8000AA58.c reads
 * them; the decomp's 8-byte pointers read the records word at host +0x08 and the list as
 * 8 bytes. The first entry's address is kept as a pointer for sprite_file_index, where the
 * decomp passed it through an s32.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Opens /field/HrsBin_Hakken.mll, copies entry 2 and truncates the archive past it,
 * parses the copy's model and registers its textures, then builds the sprite resources
 * of entries 0 and 1 (discovery_sprites_0, discovery_sprites_1). Returns the archive.
 */

/* Loads /field/HrsBin_Hakken.mll: copies entry 2 into its own allocation,
 * shrinks the archive by that size, relocates the copy and registers its
 * textures (menu_sprite_model), and builds resource tables for entries 0 and 1
 * (discovery_sprites_0, discovery_sprites_1). Released by discovery_archive_release. */
DiscoveryArchive *discovery_archive_load(void) {
    DiscoveryArchive *archive;
    void *copy;
    void *entry;
    void *first_entry;
    s32 first;
    s32 end;

    archive = archive_load_whole(discovery_archive_load_path);
    (*(DiscoveryArchive * *)&discovery_archive) = archive;

    /* entry 2 size and total archive size */
    first = archive_member_size(archive, 2);
    end = archive_total_size((*(DiscoveryArchive * *)&discovery_archive));

    copy = arena_allocate_tracked(first);
    entry = archive_member_data((*(DiscoveryArchive * *)&discovery_archive), 2);
    words_copy_block(copy, entry, first);

    /* drop the tail; assumes entry 2 is the last entry */
    (*(DiscoveryArchive * *)&discovery_archive) = arena_allocate_or_move_list0((*(DiscoveryArchive * *)&discovery_archive), end - first);

    (*(DiscoveryArchiveLoadResource * *)&menu_sprite_model) = model_load_register_textures(copy);
    texture_cache_register_list(HOST(((DiscoveryArchiveLoadResourceOwner *)HOST((*(DiscoveryArchiveLoadResource * *)&menu_sprite_model)->owner_04))->model_20));

    discovery_sprites_0 = arena_allocate_tracked(0x14);
    first_entry = archive_member_data((*(DiscoveryArchive * *)&discovery_archive), 0);
    sprite_file_index(discovery_sprites_0, first_entry);

    discovery_sprites_1 = arena_allocate_tracked(0x14);
    entry = archive_member_data((*(DiscoveryArchive * *)&discovery_archive), 1);
    sprite_file_index(discovery_sprites_1, entry);

    return (*(DiscoveryArchive * *)&discovery_archive);
}

/* --- 0x800C3054: draw the resource strip shifted by an offset --- */

#define RESOURCE_STRIP_DRAW_SHIFTED_MODEL_TEXTURES(model) HOST(((ResourceStripDrawShiftedRecord *)HOST(((ResourceStripDrawShiftedModel *)(model))->records_04))->textures_20)

/*
 * Departure from the decomp: the sprite groups are at retail layout (sprite.h), whose origin x (+0x14) the decomp's
 * padded view already reads. The model file
 * route_archive_model (model_load_register_textures) keeps its retail layout with guest addresses (model_data.h),
 * so its records word (+0x04) and the first record's texture list (+0x20) are read
 * through HOST(); the decomp's view read 8 bytes at host +0x08 and +0x20.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Draws groups 0 and 1 of route_archive_sprites plainly (sprite_group_draw_quads_state_default) and groups 2-9 with the
 * model file's texture list (sprite_group_emit_to_ring_state2), each shifted right by the offset and 0.01
 * deeper than the last from -2.0, and returns the next depth.
 */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/* A model file's header (model_data.h): the records at +0x04. */

/* The texture list of a model file's first record. */

float resource_strip_draw_shifted(float offset, float scale)
{
    float position = -2.0f;
    Resource *resource;
    int i;
    resource = sprite_file_find_group(route_archive_sprites, 0);
    resource->x = (float)((int)resource->x + (int)offset);
    ((void (*)(Resource *, int, int, int, float, float, float, float))sprite_group_draw_quads_state_default)(resource, 0, 0, 1, position, 0.0f, 1.0f, scale);
    resource->x = (float)((int)resource->x - (int)offset);
    position += 0.010000001f;
    resource = sprite_file_find_group(route_archive_sprites, 1);
    resource->x = (float)((int)resource->x + (int)offset);
    ((void (*)(Resource *, int, int, int, float, float, float, float))sprite_group_draw_quads_state_default)(resource, 0, 0, 1, position, 0.0f, 1.0f, scale);
    resource->x = (float)((int)resource->x - (int)offset);
    position += 0.010000001f;
    for (i = 2; i < 10; i++) {
        resource = sprite_file_find_group(route_archive_sprites, i);
        resource->x = (float)((int)resource->x + (int)offset);
        sprite_group_emit_to_ring_state2(resource, 0, 0, 1.0f, 1.0f, position, 0.0f,
                    1.0f, scale, RESOURCE_STRIP_DRAW_SHIFTED_MODEL_TEXTURES(route_archive_model));
        resource->x = (float)((int)resource->x - (int)offset);
        position += 0.010000001f;
    }
    return position;
}

/* --- 0x800C32D8: release the route archive --- */

#define ROUTE_ARCHIVE_RELEASE_MODEL_TEXTURES(model) HOST(((ResourceStripDrawShiftedRecord *)HOST(((ResourceStripDrawShiftedModel *)(model))->records_04))->textures_20)

/*
 * Departure from the decomp: the model file
 * route_archive_model (model_load_register_textures) keeps its retail layout with guest addresses (model_data.h),
 * so its records word (+0x04) and the first record's texture list (+0x20) are read
 * through HOST(); the decomp's view read 8 bytes at host +0x08 and +0x20.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Releases and frees the sprite resource route_archive_sprites when set, releases the model
 * file's textures (texture_cache_release_list, mode 0) and frees it, frees the archive, and clears
 * all three.
 */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/* A model file's header (model_data.h): the records at +0x04. */

/* The texture list of a model file's first record. */

void route_archive_release(void) {
    if (route_archive_sprites != 0) {
        sprite_file_release_table(route_archive_sprites);
        arena_free_list0_clone(route_archive_sprites);
        route_archive_sprites = 0;
    }

    texture_cache_release_list(ROUTE_ARCHIVE_RELEASE_MODEL_TEXTURES(route_archive_model), 0);
    arena_free_list0_clone(route_archive_model);
    route_archive_model = 0;

    arena_free_list0_clone(route_archive);
    route_archive = 0;
}

/* --- 0x800C3348: load the route archive --- */

#define ROUTE_ARCHIVE_LOAD_MODEL_TEXTURES(model) HOST(((ResourceStripDrawShiftedRecord *)HOST(((ResourceStripDrawShiftedModel *)(model))->records_04))->textures_20)

/*
 * Departure from the decomp: the model file
 * route_archive_model (model_load_register_textures) keeps its retail layout with guest addresses (model_data.h),
 * so its records word (+0x04) and the first record's texture list (+0x20) are read
 * through HOST(); the decomp's raw reads took 8 bytes at +0x04 and +0x20. Archive entry 0
 * is kept as a pointer, where the decomp passed it through an s32, truncating it.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Opens the archive route_archive_path (route_archive), copies its entry 1 into a new block,
 * shrinks the archive by that size, registers and relocates the copy as a model file
 * (route_archive_model, model_load_register_textures), registers its first record's textures and indexes
 * archive entry 0 into a new 0x14-byte sprite resource (route_archive_sprites).
 */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/* A model file's header (model_data.h): the records at +0x04. */

/* The texture list of a model file's first record. */

void route_archive_load(void) {
    void *archive;
    void *copy;
    void *entry;
    void *first_entry;
    s32 first;
    s32 end;

    archive = archive_load_whole(route_archive_path);
    route_archive = archive;

    first = archive_member_size(archive, 1);
    end = archive_total_size(route_archive);

    copy = arena_allocate_tracked(first);
    entry = archive_member_data(route_archive, 1);
    words_copy_block(copy, entry, first);

    route_archive = arena_allocate_or_move_list0(route_archive, end - first);

    (*(void * *)&route_archive_model) = model_load_register_textures(copy);
    texture_cache_register_list(ROUTE_ARCHIVE_LOAD_MODEL_TEXTURES((*(void * *)&route_archive_model)));

    route_archive_sprites = arena_allocate_tracked(0x14);
    first_entry = archive_member_data(route_archive, 0);
    sprite_file_index(route_archive_sprites, first_entry);
}

/* --- 0x800C3428: release a field route task's model resources --- */

/*
 * Departure from the decomp: the task's slot 0 is at host +0x28 (task.h), not +0x24, and the
 * object (its 0x270-byte actor payload) keeps its retail layout, so its texture list
 * (+0x100), resource (+0x1AC) and animation (+0x1B0) slots hold guest addresses
 * (guest.h), read through HOST(). The texture list keeps its retail layout (as
 * texture_cache_register_list and texture_cache_release_list read it): its count at +0x04 is a u32, not a pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Releases the object's texture list when it has images (texture_cache_release_list), its resource
 * (texture_slot_release) and its animation state (texture_slot_free_allocation), clearing each slot, then
 * releases the task (route_task_release). Retail reads the slots without the null check
 * it makes for the object first.
 */

void route_task_release_models(void *object) {
    u8 *state = *(u8 **)((u8 *)object + 0x28);

    if (state != 0) {
        u8 *resource = (u8 *)HOST(*(GuestPtr *)(state + 0x100));

        if (resource != 0) {
            if (*(u32 *)(resource + 4) != 0) {
                texture_cache_release_list(resource, 0);
            }
            *(GuestPtr *)(state + 0x100) = 0;
        }
    }

    if (*(GuestPtr *)(state + 0x1AC) != 0) {
        texture_slot_release(&uv_manager, HOST(*(GuestPtr *)(state + 0x1AC)));
        *(GuestPtr *)(state + 0x1AC) = 0;
    }

    if (*(GuestPtr *)(state + 0x1B0) != 0) {
        texture_slot_free_allocation(HOST(*(GuestPtr *)(state + 0x1B0)));
        *(GuestPtr *)(state + 0x1B0) = 0;
    }

    route_task_release(object);
}

/* --- 0x800C34C8: register a field object's record textures --- */

/*
 * Departure from the decomp: the object (a 0x270-byte actor payload) keeps its retail layout, so its field record
 * slot (+0x1C8) holds a guest address (guest.h), and the record (model_data.h) keeps
 * its texture list at +0x20 as a guest address too; both are read through HOST(). The
 * list keeps its retail layout (as texture_cache_register_list reads it): its count at +0x04 is a u32,
 * where the decomp's `void *` after four bytes of padding read eight bytes at +0x08.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Registers the record's texture list (texture_cache_register_list) when the object has a record with
 * a non-empty list; returns 1 then, else 0.
 */

int field_object_register_textures(FieldObjectRegisterTexturesOuter *outer) {
    FieldObjectRegisterTexturesMiddle *middle = (FieldObjectRegisterTexturesMiddle *)HOST(outer->middle_1C8);

    if (middle != 0 && middle->inner_20 != 0 &&
        ((FieldObjectRegisterTexturesInner *)HOST(middle->inner_20))->field_04 != 0) {
        texture_cache_register_list((FieldObjectRegisterTexturesInner *)HOST(middle->inner_20));
        return 1;
    }
    return 0;
}

/* --- 0x800C3518: register an object's texture list --- */

/*
 * object_textures_register: register an object's texture list.
 *
 * Game: registers the list at the object's texture pointer when it has entries.
 * In: the object.
 * Out: 1 when registered, else 0.
 * Side effects: registers textures.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int object_textures_register(FieldActor *outer) {
    ObjectTexturesRegisterInner *inner = ((ObjectTexturesRegisterInner *)skies_host_address(outer->resource_100));

    if (inner != 0 && inner->field_04 != 0) {
        texture_cache_register_list(inner);
        return 1;
    }
    return 0;
}

/* --- 0x800C355C: a field record's model and texture list --- */

/*
 * Departure from the decomp: the record keeps its retail layout in the field data file (model_data.h), so its
 * +0x14 model list and its items are guest addresses (guest.h), and so is the
 * resolved model reference's mesh word; the texture list's count is a 32-bit word,
 * not a pointer. The model and the texture list go back as host pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * For a non-negative index within the record's +0x14 list, a non-null item is a
 * resolved model reference {mesh, -1, texture names, texture count} (model_file_resolve_chunk):
 * returns the mesh and reports the texture list (+0x08) through `out` when its
 * count is non-zero (else 0). Otherwise returns 0 and reports 0.
 */

/* Returns the resource of entry `index` in backref->list_14 (or null) and
 * reports the entry's texture table (entry + 8) through `out` when its
 * count word is non-zero. */
void *field_record_model_textures(void **out, FieldRecordModelTexturesBackref *backref, s32 index) {
    void *result = 0;
    void *entry_out = 0;

    if (index >= 0) {
        FieldRecordModelTexturesList *list = HOST(backref->list_14);

        if (index <= list->count_00 - 1) {
            FieldRecordModelTexturesEntry *entry = HOST(list->entries_04[index]);

            if (entry != 0) {
                result = HOST(entry->result_00);
                if ((entry_out = (char *)entry + 0x8) != 0) {
                    /* texture table count_04 == 0 */
                    if (*(u32 *)((char *)entry_out + 0x4) == 0) {
                        entry_out = 0;
                    }
                }
            }
        }
    }

    if (out != 0) {
        *out = entry_out;
    }
    return result;
}

/* --- 0x800C35C4: select a field object's model --- */

/*
 * Departure from the decomp: the object
 * (a 0x270-byte actor payload) keeps its retail layout, so its field record (+0x1C8),
 * model (+0xE4) and texture list (+0x100) slots hold guest addresses (guest.h). The
 * record keeps its retail layout in the field data file (model_data.h): its +0x14 model
 * list is {s32 count, GuestPtr items[]}, and each item a resolved model reference
 * {GuestPtr mesh, u32, texture list {GuestPtr names, u32 count}} (as field_record_model_textures reads
 * it). The mesh's guest address is copied into +0xE4 as it is; the texture list (item +
 * 0x08) is stored with GUEST(). Replaces the `long` transform: u32 is 32 bits, and the
 * decomp's `(u32)state + 0x100 != 0` test (always true) no longer truncates a pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Without a record clears both slots. Otherwise, for a non-negative index within the
 * record's model list, a non-null item gives the model (+0xE4) and, when its texture
 * count is non-zero, the texture list (+0x100); anything else stores 0.
 */

static inline SelectionTable* GetSelectionTable(SelectionArchive* archive)
{
    return (SelectionTable*)HOST(*(GuestPtr*)((unsigned char*)archive + 0x14));
}

static inline GuestPtr GetSelection(
    SelectionState* state,
    SelectionArchive* archive,
    int index)
{
    GuestPtr result = 0;
    SelectionPayload* payload = 0;

    if (index >= 0) {
        SelectionTable* table = GetSelectionTable(archive);

        if (index <= table->count - 1) {
            SelectionEntry* entry = (SelectionEntry*)HOST(table->entries[index]);

            if (entry != 0) {
                result = entry->resource;
                if ((payload =
                         (SelectionPayload*)((unsigned char*)entry + 0x8)) !=
                    0) {
                    if (payload->owner == 0) {
                        payload = 0;
                    }
                }
            }
        }
    }

    if ((u8*)state + 0x100 != 0) {
        *(GuestPtr*)((u8*)state + 0x100) = GUEST(payload);
    }
    return result;
}

void field_object_select_model(SelectionState* state, int index)
{
    SelectionArchive* archive =
        (SelectionArchive*)HOST(*(GuestPtr*)((u8*)state + 0x1C8));

    if (archive != 0) {
        *(GuestPtr*)((u8*)state + 0xE4) = GetSelection(state, archive, index);
    } else {
        *(GuestPtr*)((u8*)state + 0x100) = 0;
        *(GuestPtr*)((u8*)state + 0xE4) = 0;
    }
}

/* --- 0x800C3648: per-frame update of camera kind 11 --- */

/*
 * camera_kind11_update: per-frame update of camera kind 11.
 *
 * Game: the player-turned view: reads the camera turn input (unless camera flag 0x10 or a script
 *   target), keeps the look-at point on the tracked actor at the height offset, turns the wanted
 *   yaw by the input (or back behind the actor), eases pitch and yaw toward the wanted ones and
 *   places the eye at distance +0xD0. Entry 11 of the update table.
 * In: the camera record.
 * Out: none.
 * Side effects: writes the camera record.
 * Confirmed: read from the code and the decompiled source; not traced in a run; which
 *   scenes use this kind is not worked out
 */
void camera_kind11_update(u8 *object) {
    s32 derived[3];
    float rotated[3];
    float component;
    s32 difference;

    if ((*(s16 *)(object + 2) & 0x10) == 0) {
        if (actor_has_script_target(player_actor) == 0) {
            *(s32 *)(object + 0x10C) = camera_input_step(1);
        }
    }

    camera_tracked_actor_pose(object + 0x0C, derived);
    *(s32 *)(object + 0x3C) = derived[1] + 0x8000;

    component = *(float *)(object + 0x0C);
    *(float *)(object + 0x24) = component;
    *(float *)(object + 0xF0) = component;
    component =
        *(float *)(object + 0x10) + *(float *)(object + 0x34);
    *(float *)(object + 0x28) = component;
    *(float *)(object + 0xF4) = component;
    component = *(float *)(object + 0x14);
    *(float *)(object + 0x2C) = component;
    *(float *)(object + 0xF8) = component;

    if (*(s32 *)(object + 0x10C) != 0) {
        difference =
            angle_difference_wrapped(*(s32 *)(object + 0x74),
                        *(s32 *)(object + 0x44));
        if (difference < 0) {
            difference = (s32)(0U - (u32)difference);
        }

        if (difference < 0x1000) {
            if (*(s32 *)(object + 0x10C) == 0x10000) {
                *(s32 *)(object + 0x10C) =
                    angle_difference_wrapped(*(s32 *)(object + 0x3C),
                                *(s32 *)(object + 0x74));
                if (*(s32 *)(object + 0x10C) > 0x200) {
                    *(s32 *)(object + 0x10C) = 0x200;
                } else if (*(s32 *)(object + 0x10C) < -0x200) {
                    *(s32 *)(object + 0x10C) = -0x200;
                }
            }
            *(s32 *)(object + 0x74) += *(s32 *)(object + 0x10C);
        }
        *(s32 *)(object + 0x10C) = 0;
    }

    rotation_length_vector(rotated,
                object + 0x70,
                -*(float *)(object + 0xD0));
    *(float *)(object + 0x64) =
        *(float *)(object + 0xF0) + rotated[0];
    *(float *)(object + 0x68) =
        *(float *)(object + 0xF4) + rotated[1];
    *(float *)(object + 0x6C) =
        *(float *)(object + 0xF8) + rotated[2];

    *(s32 *)(object + 0x40) =
        angle_ease_toward(*(s32 *)(object + 0x70),
                    *(s32 *)(object + 0x40),
                    6.0f);
    *(s32 *)(object + 0x44) =
        angle_ease_toward(*(s32 *)(object + 0x74),
                    *(s32 *)(object + 0x44),
                    6.0f);

    rotation_length_vector(rotated,
                object + 0x40,
                -*(float *)(object + 0xD0));
    *(float *)(object + 0x4C) =
        *(float *)(object + 0xF0) + rotated[0];
    *(float *)(object + 0x50) =
        *(float *)(object + 0xF4) + rotated[1];
    *(float *)(object + 0x54) =
        *(float *)(object + 0xF8) + rotated[2];
}
