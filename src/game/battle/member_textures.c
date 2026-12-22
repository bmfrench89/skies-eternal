/*
 * member_textures: a member's texture lists and the entries named in them..
 */

#include "battle_object.h"
#include "task.h"
#include "guest.h"
#include "battle_resource.h"
#include "battle_globals.h"
#include "battle_data.h"

typedef signed short s16;
typedef signed int s32;
typedef float f32;
typedef signed char s8;
typedef unsigned char u8;
typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned int skies_size_t;

typedef struct BattleTextureFindByPrefixEntry {
    GuestPtr text;
    char pad_04[8];
} BattleTextureFindByPrefixEntry;

typedef struct BattleTextureFindByPrefixTable {
    GuestPtr entries;
    u32 count;
} BattleTextureFindByPrefixTable;

typedef struct BattleTextureFindTkOrTxEntry {
    GuestPtr name_00;
    u32 type_04;
    u32 flags_08;
} BattleTextureFindTkOrTxEntry;

typedef struct BattleTextureFindTkOrTxList {
    GuestPtr entries_00;
    u32 count_04;
} BattleTextureFindTkOrTxList;

typedef struct BattleAreaQueryTriangleColor {
    u8 red;
    u8 green;
    u8 blue;
    u8 alpha;
} BattleAreaQueryTriangleColor;

typedef struct State {
    s8 id;
} State;

typedef struct Middle {
    char pad[0x4c];
    State *state;
} Middle;

typedef struct BattleGridScanForTileAtSideState {
    s8 tile_00;
    u8 pad_01[3];
    s8 tile_04;
} BattleGridScanForTileAtSideState;

typedef struct BattleGridScanForTileAtSideMiddle {
    u8 pad_00[0x4C];
    BattleGridScanForTileAtSideState *state_4C;
} BattleGridScanForTileAtSideMiddle;

typedef struct BattleGridScanForTileWithFallbackCell {
    s8 kind_00;
    u8 pad_01[3];
    s8 alternate_04;
} BattleGridScanForTileWithFallbackCell;

typedef struct BattleGridScanForTileWithFallbackInner {
    u8 pad_00[0x4C];
    BattleGridScanForTileWithFallbackCell *cell_4C;
} BattleGridScanForTileWithFallbackInner;

typedef struct BattleOpeningStatusTaskState {
    s16 timer_00;
    u8 pad_02[0x02];
    u32 flags_04;
} BattleOpeningStatusTaskState;

typedef struct BattleOpeningStatusTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleOpeningStatusTaskState *state_24;
} BattleOpeningStatusTaskTask;

typedef struct BattleQueueEndOfTurnTaskPayload {
    char pad_00[4];
    void *value_04;
    u8 group_08;
} BattleQueueEndOfTurnTaskPayload;

typedef struct BattleQueueEndOfTurnTaskNode {
    char pad_00[0x24];
    BattleQueueEndOfTurnTaskPayload *payload_24;
} BattleQueueEndOfTurnTaskNode;

typedef struct BattleEndOfTurnDrainTaskObject {
    u8 pad_00[0x04];
    u32 flags_04;
} BattleEndOfTurnDrainTaskObject;

typedef struct BattleEndOfTurnDrainTaskPayload {
    s16 timer_00;
    u8 pad_02[0x02];
    BattleEndOfTurnDrainTaskObject *object_04;
    u8 side_08;
} BattleEndOfTurnDrainTaskPayload;

typedef struct BattleEndOfTurnDrainTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleEndOfTurnDrainTaskPayload *payload_24;
} BattleEndOfTurnDrainTaskTask;

typedef struct BattleCharacterSetScaleFromRecordEntry {
    char pad_00[0x0E];
    s16 value_0E;
    char pad_10[0x08];
} BattleCharacterSetScaleFromRecordEntry;

typedef struct BattleCharacterRecordSizeRecord {
    char pad_00[0x0E];
    s16 value_0E;
    f32 value_10;
    f32 value_14;
} BattleCharacterRecordSizeRecord;

typedef struct BattleCharacterRecordSizeState {
    u8 id;
    char pad_01[0xDB];
    GuestPtr table_DC;
    char pad_E0[0x48];
    f32 field_128;
    f32 field_12C;
    f32 field_130;
    char pad_134[0x28];
    char field_15C[1];
} BattleCharacterRecordSizeState;

typedef struct BattleCharacterRecordSizeInner {
    char pad_00[0x4C];
    BattleCharacterRecordSizeState *state_4C;
} BattleCharacterRecordSizeInner;

typedef struct BattlePairDistanceTransformObject {
    char pad_00[0x24];
    BattleObject *owner_24;
} BattlePairDistanceTransformObject;

typedef struct Entry { char fields_00[0xE]; s16 height; char fields_10[8]; } Entry;

typedef struct Node { char fields[0x34]; } Node;

typedef struct Inner { char fields_00[0x10]; GuestPtr path; s16 count; char fields_16[6]; Vec3f position; char fields_28[0x24]; BattleState *state; } Inner;

typedef struct BattleCharacterHeightAbovePositionObject { char fields_00[0x24]; Inner *inner; } BattleCharacterHeightAbovePositionObject;

typedef struct {
    unsigned char unk0;
    char pad1[0xeb];
    unsigned int unkEC;
    unsigned int unkF0;
} BattleActorClassifyStateRecordUnk;

typedef struct {
    char pad0[0x12];
    s16 state_12;
    char pad14[0xd0];
    s16 field_e4;
    char pade6[0x12];
    float vec_f8[3];
    char pad104[0x30];
    int flag_134;
} BattleCharacterHandlerOriginThenDrawState;

typedef struct {
    char pad0[0x1c];
    float vec_1c[3];
    char pad28[0x24];
    BattleCharacterHandlerOriginThenDrawState *state;
} BattleCharacterHandlerOriginThenDrawInner;

typedef struct {
    char pad0[0x24];
    BattleCharacterHandlerOriginThenDrawInner *inner;
} BattleCharacterHandlerOriginThenDrawObj;

typedef struct BattleCharacterTurnStartTaskState {
    s8 id_00;
    u8 pad_01[5];
    s16 kind_06;
    s16 value_08;
    u8 pad_0A[8];
    s16 phase_12;
    u8 pad_14[0xD0];
    s16 target_E4;
    u8 pad_E6[0x0A];
    s32 flags_F0;
    u8 pad_F4[0x40];
    s32 flag_134;
    s16 wait_138;
} BattleCharacterTurnStartTaskState;

typedef struct BattleCharacterTurnStartTaskRoute {
    u8 pad_00[0x30];
    void *path_30;
} BattleCharacterTurnStartTaskRoute;

typedef struct BattleCharacterTurnStartTaskMiddle {
    u8 pad_00[0x10];
    GuestPtr route_10;
    u8 pad_14[0x38];
    BattleCharacterTurnStartTaskState *state_4C;
} BattleCharacterTurnStartTaskMiddle;

typedef struct BattleCharacterTurnStartTaskObject {
    u8 pad_00[0x24];
    BattleCharacterTurnStartTaskMiddle *middle_24;
} BattleCharacterTurnStartTaskObject;

_Static_assert(sizeof(BattleTextureFindByPrefixEntry) == 0xC, "texture entries are 0xC retail bytes");
_Static_assert(sizeof(BattleTextureFindByPrefixTable) == 8, "the texture list is 8 retail bytes");
_Static_assert(sizeof(BattleTextureFindTkOrTxEntry) == 0xC, "texture entries are 0xC retail bytes");
_Static_assert(sizeof(BattleTextureFindTkOrTxList) == 8, "the texture list is 8 retail bytes");
_Static_assert(sizeof(BattleQueueEndOfTurnTaskPayload) == 0x18, "the payload's host view is 0x18 bytes");
_Static_assert(__builtin_offsetof(BattleQueueEndOfTurnTaskNode, payload_24) == __builtin_offsetof(SkiesTask, slots),
               "the payload is slot 0 of the host task header");
_Static_assert(sizeof(BattleCharacterSetScaleFromRecordEntry) == 0x18, "the .std records are 0x18 bytes");
_Static_assert(sizeof(BattleCharacterRecordSizeRecord) == 0x18, "the .std records are 0x18 bytes");
_Static_assert(__builtin_offsetof(BattleCharacterRecordSizeState, field_128) == 0x128 && __builtin_offsetof(BattleCharacterRecordSizeState, field_15C) == 0x15C, "the battle state keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleCharacterRecordSizeInner, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(Inner, count) == 0x14 && __builtin_offsetof(Inner, position) == 0x1C, "the model reference keeps retail offsets");
_Static_assert(__builtin_offsetof(Inner, state) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCharacterHeightAbovePositionObject, inner) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(__builtin_offsetof(BattleCharacterTurnStartTaskMiddle, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");

extern SkiesBattleMember *battle_members[];
extern SkiesTask *battle_character_tasks[];
extern BattleGlobals battle_state;
extern s16 battle_slot_wait_bits;
extern char battle_secondary_texture_prefix_a[];
extern char battle_secondary_texture_prefix_b[];

extern s16 battle_action_id_range_group(s16 value);
extern void battle_match_dispatch_list_nodes(void *actor, s32 first, s32 second, void *third, void *list);
extern int battle_slot_status_bits(int value, int mask);
extern void battle_slot_group_reconcile_capabilities(u8 group);
extern void battle_character_draw_for_record(BattleCharacterHandlerOriginThenDrawObj *obj, int value);
extern int battle_grid_collect_triangle(Vec3f *a, Vec3f *b, Vec3f *c, s8 *output);
extern s8 battle_grid_character_at(Vec3f *, int);
extern int battle_point_xz_within_67_5(Vec3f *);
extern void battle_actor_route_dispatch(BattleCharacterTurnStartTaskObject *object);
extern int battle_characters_on_opposite_sides(int, SkiesTask *);
extern s32 battle_record_find_entry_30032(BattleCharacterTurnStartTaskObject *object, void *path);
extern void battle_character_angle_and_scaled_vector(Vec3f *transform, Vec3f *output, BattlePairDistanceTransformObject *object, Vec3f *position);
extern void battle_object_local_to_world(Vec3f *input, Vec3f *output, void *object);
extern void battle_character_copy_position(Vec3f *destination, int tile);
extern s32 battle_actor_move_finished(BattleCharacterTurnStartTaskObject *object);
extern s32 battle_actor_choose_record_for_motion(BattleCharacterTurnStartTaskObject *object, s16 kind, s16 *out, s16 value);
extern s16 battle_actor_find_record_with_callback(BattleObject *inner, int kind_wide, int value_wide, int flag_wide);
extern s32 battle_actor_id_is_current(s16 id);
extern s8 battle_name_classify_six_pairs(const char *value);
extern void battle_character_switch_event_by_id(s8 index, s16 event, int argument);
extern SkiesTask *battle_character_find_by_id(s32 index);
extern void *battle_character_find_by_id_or_first(s8 index);
extern void battle_status_window_set_pending_step(s16 index, s32 value);
extern void battle_status_window_set_mask_gated(u8 index, s32 state);
extern void battle_status_window_reset_forward(void);
extern void battle_status_window_set_step_gated(u8 index, s32 state);
extern void battle_status_window_show_or_hide_gated(u8 index, s32 state);
extern void battle_wait_fallback_hook_empty(void);
extern void battle_draw_coloured_line(const Vec3f *first, const Vec3f *second, const BattleAreaQueryTriangleColor *color_a, const BattleAreaQueryTriangleColor *color_b);
extern BattleQueueEndOfTurnTaskNode *battle_task_node_create_counted(void (*callback)(void));
extern void battle_spread_to_xz_direction(Vec3f *out, f32 value);
extern void arena_allocate_filled(void *out, int size, int value);
extern s32 battle_registry_resources_loaded(void);
extern void battle_vector_copy(Vec3f *source, Vec3f *destination);
extern f32 battle_distance_3d(f32 *from, f32 *to);
extern void battle_chain_sum_first_children(s16, Node *, float *);
extern s32 battle_character_restart_looping_motion(BattleCharacterTurnStartTaskObject *object);
extern s32 battle_slot_is_able(u8 index);
extern s32 battle_slot_payload_pointer(s32 index);
extern void sound_effect_play(s32 a, s32 b, s32 c);
extern int chunk_edit_read_vertex_position(Vec3f *, Node *, int);
extern int game_rand(void);
extern void curve_catmull_rom(Vec3f *samples, Vec3f *out, Vec3f *scratch, f32 t);
extern void *memset(void *dest, int value, skies_size_t count);
extern unsigned int strlen(const signed char *text);

void keyframe_ring_sample_by_angle(Vec3f *keys, int count_wide, Vec3f *out, f32 angle);
void *battle_member_find_secondary_texture(int index_wide, s16 *result_out);
s16 battle_texture_find_by_prefix(BattleTextureFindByPrefixTable *table, signed char *text);
s16 battle_texture_find_tk_or_tx(BattleTextureFindTkOrTxList *list);
int battle_area_query_dispatch(void *owner, int value_wide, int lane_wide, int column_wide, int row_wide, int mode_wide, float spread);
int battle_area_query_triangle(void *object, s8 *targets, int debug_wide, f32 spread);
void battle_area_query_lanes(SkiesTask *object, s8 *output, int width_wide, int mode_wide);
s32 battle_grid_scan_for_tile_at_side(SkiesTask *object, int side_wide, int wanted_wide, int width_wide, int height_wide);
s32 battle_grid_scan_for_tile_with_fallback(SkiesTask *object, int alternate_wide, int mode_wide, int target_wide, int width_wide, int height_wide);
void battle_opening_status_task(BattleOpeningStatusTaskTask *task);
s32 battle_queue_end_of_turn_task(s32 mask, void *value, int group_wide);
s32 battle_slots_any_state_above_reference(int mode_wide);
s32 battle_slots_any_masked_state_set(int mode_wide);
void battle_end_of_turn_drain_task(BattleEndOfTurnDrainTaskTask *task);
void battle_end_of_turn_regeneration_task(BattleEndOfTurnDrainTaskTask *task);
int battle_character_set_scale_from_record(int id_wide);
int battle_character_record_size(int index_wide, f32 *output);
void battle_pair_distance_transform(int first_index_wide, int second_index_wide, Vec3f *first_output, Vec3f *second_output);
void battle_frame_end_hook_empty(void);
int battle_character_pick_random_by_class(int mode_arg);
void battle_party_start_turn_poses(int selected_wide);
s8 battle_character_find_by_class(int value_wide);
void battle_characters_clear_control_flag(void);
float battle_character_height_above_position(int id_wide, Vec3f *output);
int battle_character_exists_s8(int value_wide);
int battle_character_exists(int value);
int battle_actor_classify_state_record(BattleActorClassifyStateRecordUnk *arg);
void battle_character_handler_origin_then_draw(BattleCharacterHandlerOriginThenDrawObj *obj);
void battle_character_turn_start_task(BattleCharacterTurnStartTaskObject *object);

/* --- 0x80015A58: sample a ring of keyframe vectors by angle --- */

/*
 * keyframe_ring_sample_by_angle: sample a ring of keyframe vectors by angle.
 *
 * Game: wraps the angle at 360, picks the four keys around it (step 360 / count) and evaluates the
 *   shared cubic at the fraction.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void keyframe_ring_sample_by_angle(Vec3f *keys, int count_wide, Vec3f *out, f32 angle)
{ s16 count = (s16)count_wide; /* skies: narrowed on entry, as on PowerPC */
    Vec3f scratch;
    Vec3f samples[4];
    s32 step;
    s16 position;
    s16 remainder;
    s16 index;
    s16 i;
    s32 quotient;
    f32 t;

    if (angle >= 360.0f) {
        angle -= 360.0f;
    }
    step = 360 / count;
    position = (s32)angle;
    quotient = position / step;
    remainder = position - quotient * step;
    index = (s16)quotient - 1;
    if (index < 0) {
        index = count - 1;
    }
    for (i = 0; i < 4; i++) {
        battle_vector_copy(&keys[index], &samples[i]);
        index++;
        if (index >= count) {
            index = 0;
        }
    }
    t = (f32)remainder / (f32)step;
    if (t <= 0.0f) {
        t = 0.01f;
    }
    if (t >= 1.0f) {
        t = 0.09f;
    }
    curve_catmull_rom(samples, out, &scratch, t);
}

/* --- 0x80015B94: find a member's secondary texture list and the entry named by one of two prefixes --- */

/*
 * Departure from the decomp: the member task's slot 0 (its battle
 * object) is at host +0x28 (task.h), where the decomp reads retail +0x24, and the
 * battle object keeps its model reference in retail layout (battle_object.h), so
 * the secondary texture list word (+0x48) is a guest address, read with HOST(). The
 * list is returned as a host pointer, as before.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * Looks up member `index` (member 0 when it is missing) and, when its battle object
 * has a secondary texture list, finds the first entry named by battle_secondary_texture_prefix_a, else
 * by battle_secondary_texture_prefix_b (battle_texture_find_by_prefix); on a match stores the index in *result_out and
 * returns the list, otherwise returns 0.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void *battle_member_find_secondary_texture(int index_wide, s16 *result_out)
{
    s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 *object = battle_character_find_by_id_or_first(index);
    void *source;
    s16 result;

    if (object == 0) {
        object = battle_character_find_by_id_or_first(0);
    }

    source = HOST(((BattleObject *)((SkiesTask *)object)->slots[0])->ref.secondary_48);
    if (source == 0) {
        return 0;
    }

    result = battle_texture_find_by_prefix(source, battle_secondary_texture_prefix_a);
    if (result < 0) {
        source = HOST(((BattleObject *)((SkiesTask *)object)->slots[0])->ref.secondary_48);
        result = battle_texture_find_by_prefix(source, battle_secondary_texture_prefix_b);
    }

    if (result >= 0) {
        *result_out = result;
        return HOST(((BattleObject *)((SkiesTask *)object)->slots[0])->ref.secondary_48);
    }

    return 0;
}

/* --- 0x80015C30: find the first texture-list entry whose name starts with a given prefix --- */

/*
 * Departure from the decomp: a texture list is retail data (relocated model
 * data, or a loaded texture-list file): {GuestPtr entries; u32 count}, 8 bytes,
 * whose 0xC-byte entries start with a guest-address name word (as battle_character_swap_texture and
 * battle_texture_animation_effect_task read them), so the entries and name words are read with HOST(); the
 * decomp's host pointers would read the count at +0x08 and step entries by 0x10.
 * The list stays a host pointer, as its callers (battle_member_find_secondary_texture, battle_draw_slot_panels,
 * battle_cut_copy_texture_entry) pass it.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Returns the index of the first entry whose name begins with `text`, or -1 for no
 * list, no entries or no match.
 */

s16 battle_texture_find_by_prefix(BattleTextureFindByPrefixTable *table, signed char *text)
{
    s16 text_index;
    s16 text_length;
    s16 table_index;

    if (table == 0 || table->entries == 0) {
        return -1;
    }

    text_length = strlen(text);

    for (table_index = 0; table_index < table->count; table_index++) {
        signed char *candidate = (signed char *)HOST(((BattleTextureFindByPrefixEntry *)HOST(table->entries))[table_index].text);

        text_index = 0;
        while (text_index < text_length) {
            if (candidate[text_index] != text[text_index]) {
                break;
            }

            text_index++;
        }

        if (text_index == text_length) {
            return table_index;
        }
    }

    return -1;
}

/* --- 0x80015CFC: find the first texture-list entry named "tk..." or "tx..." --- */

/*
 * Departure from the decomp: a texture list is retail data (relocated model data, or a
 * loaded texture-list file): {GuestPtr entries; u32 count}, 8 bytes, whose 0xC-byte
 * entries start with a guest-address name word (as battle_character_swap_texture reads them), so the
 * entries and name words are read with HOST(); the decomp's host pointers would
 * read the count at +0x08 and step entries by 0x10. The list stays a host pointer,
 * as battle_texture_animation_effect_task passes it.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Returns the index of the first entry whose name starts with "tk" or "tx" (either
 * case), or -1.
 */

s16 battle_texture_find_tk_or_tx(BattleTextureFindTkOrTxList *list)
{
    s16 index;

    for (index = 0; index < list->count_04; index++) {
        signed char *name = (signed char *)HOST(((BattleTextureFindTkOrTxEntry *)HOST(list->entries_00))[index].name_00);

        if ((name[0] == 't' || name[0] == 'T') &&
            (name[1] == 'k' || name[1] == 'K' ||
             name[1] == 'x' || name[1] == 'X')) {
            return index;
        }
    }

    return -1;
}

/* --- 0x80015D78: dispatch one of three area queries and test a selector against the result --- */

/*
 * battle_area_query_dispatch: dispatch one of three area queries and test a selector against the result.
 *
 * Game: calls the helper of the mode and, where it fills the 14-entry result table, tests the
 *   signed selector against it.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_area_query_dispatch(void *owner, int value_wide, int lane_wide, int column_wide, int row_wide, int mode_wide, float spread)
{ s16 value = (s16)value_wide; s16 lane = (s16)lane_wide; s16 column = (s16)column_wide; s16 row = (s16)row_wide; s16 mode = (s16)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 values[14];
    s8 index;

    for (index = 0; index < 14; index++) {
        values[index] = -1;
    }

    switch (mode) {
    case 0:
        battle_area_query_lanes(owner, values, lane, 2);
        break;
    case 1:
        return battle_grid_scan_for_tile_at_side(owner, 0, value, column, row);
    case 2:
        return battle_grid_scan_for_tile_at_side(owner, 1, value, column, row);
    case 3:
        battle_area_query_triangle(owner, values, 0, spread);
        break;
    default:
        break;
    }

    for (index = 0; index < 14; index++) {
        if (values[index] == value) {
            return 1;
        }
    }

    return 0;
}

/* --- 0x80015EC8: find the targets inside a triangle from the origin --- */

/*
 * battle_area_query_triangle: find the targets inside a triangle from the origin.
 *
 * Game: builds a triangle from the spread (battle_spread_to_xz_direction) and collects the
 *   characters inside into the signed-byte table.
 * In: object, output table, debug flag (8-bit), spread.
 * Out: as the decompiled source.
 * Side effects: writes the table.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
int battle_area_query_triangle(void *object, s8 *targets, int debug_wide, f32 spread)
{ s8 debug = (s8)debug_wide; /* skies: narrowed on entry, as on PowerPC */
    int found;
    Vec3f corners[2];
    Vec3f screen[2];
    Vec3f extent;
    Vec3f apex;
    Vec3f origin = { 0.0f, 0.0f, 0.0f };
    BattleAreaQueryTriangleColor color_a;
    BattleAreaQueryTriangleColor color_b;

    battle_spread_to_xz_direction(&extent, spread);
    extent.x = 270.0f * extent.x;
    extent.z = 270.0f * extent.z;
    battle_vector_copy(&origin, &corners[0]);
    battle_vector_copy(&origin, &corners[1]);
    corners[0].x = corners[0].x + extent.x;
    corners[0].z = corners[0].z + extent.z;
    corners[1].x = corners[1].x - extent.x;
    corners[1].z = corners[1].z + extent.z;
    battle_object_local_to_world(&origin, &apex, object);
    battle_object_local_to_world(&corners[0], &screen[0], object);
    battle_object_local_to_world(&corners[1], &screen[1], object);
    found = battle_grid_collect_triangle(&apex, &screen[0], &screen[1], targets);
    if (debug) {
        color_a.red = 0xFF;
        color_a.green = 0xFF;
        color_a.blue = 0;
        color_a.alpha = 0;
        color_b.red = 0xFF;
        color_b.green = 0xFF;
        color_b.blue = 0;
        color_b.alpha = 0;
        battle_draw_coloured_line(&apex, &screen[0], &color_a, &color_b);
        battle_draw_coloured_line(&apex, &screen[1], &color_a, &color_b);
        battle_draw_coloured_line(&screen[0], &screen[1], &color_a, &color_b);
    }
    return found;
}

/* --- 0x8001604C: scan lanes along Z for distinct character ids --- */

/*
 * battle_area_query_lanes: scan lanes along Z for distinct character ids.
 *
 * Game: clears eight output slots, steps a point along Z over one to three lanes and records each
 *   id found once.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: writes the output.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void battle_area_query_lanes(SkiesTask *object, s8 *output, int width_wide, int mode_wide) { s16 width = (s16)width_wide; s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    Vec3f offset, world, position;
    s16 lane, i;
    s16 remaining;
    s8 id;
    State *state;
    state = ((Middle *)TASK_SLOT0(object))->state;
    remaining = width;
    offset.x = 0.0f;
    offset.y = 0.0f;
    offset.z = 0.0f;
    for (i = 0; i < 8; i++)
        output[i] = -1;
    while (remaining > 0) {
        remaining = width;
        for (lane = 0; lane < width; lane++) {
            battle_vector_copy(&offset, &position);
            switch (lane) {
            case 1:
                position.x += 15.0f;
                break;
            case 2:
                position.x -= 15.0f;
                break;
            }
            battle_object_local_to_world(&position, &world, object);
            id = battle_grid_character_at(&world, 0);
            if (!battle_point_xz_within_67_5(&world))
                remaining--;
            if (id >= 0 && id != state->id) {
                if ((mode == 0 && battle_characters_on_opposite_sides(id, object)) ||
                    (mode == 1 && !battle_characters_on_opposite_sides(id, object)) || mode == 2) {
                    for (i = 0; i < 8; i++) {
                        if (output[i] < 0) {
                            output[i] = id;
                            break;
                        }
                        if (id == output[i])
                            break;
                    }
                }
            }
        }
        offset.z += 7.5f;
    }
}

/* --- 0x80016234: scan a lattice around a side anchor for a tile id --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * battle_grid_scan_for_tile_at_side: scan a lattice around a side anchor for a tile id.
 *
 * Game: from the world position of the object's side tile scans a height by width lattice of
 *   15-unit cells for the wanted id.
 * In: as the decompiled source.
 * Out: 1 when found.
 * Side effects: none.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s32 battle_grid_scan_for_tile_at_side(SkiesTask *object, int side_wide, int wanted_wide, int width_wide, int height_wide)
{ s8 side = (s8)side_wide; s16 wanted = (s16)wanted_wide; s16 width = (s16)width_wide; s16 height = (s16)height_wide; /* skies: narrowed on entry, as on PowerPC */
    Vec3f position;
    BattleGridScanForTileAtSideState *state;
    s32 tile;
    f32 start_x;
    s8 column;
    s8 row;
    s8 id;

    state = ((BattleGridScanForTileAtSideMiddle *)TASK_SLOT0(object))->state_4C;
    if (side) {
        tile = state->tile_04;
    } else {
        tile = state->tile_00;
    }
    battle_character_copy_position(&position, tile);
    position.x -= 15.0f * (f32)(width / 2);
    position.z -= 15.0f * (f32)(height / 2);
    start_x = position.x;
    for (row = 0; row < height; row++) {
        for (column = 0; column < width; column++) {
            id = battle_grid_character_at(&position, 0);
            if (id >= 0 && id < 12 && id == wanted) {
                return 1;
            }
            position.x += 15.0f;
        }
        position.x = start_x;
        position.z += 15.0f;
    }
    return 0;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800163A4: scan a lattice for a tile id with a mode fallback --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * battle_grid_scan_for_tile_with_fallback: scan a lattice for a tile id with a mode fallback.
 *
 * Game: the twin of battle_grid_scan_for_tile_at_side; when no cell matches, the mode picks the fallback check.
 * In: as the decompiled source.
 * Out: 1 when found.
 * Side effects: none.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s32 battle_grid_scan_for_tile_with_fallback(SkiesTask *object, int alternate_wide, int mode_wide, int target_wide, int width_wide, int height_wide)
{ s8 alternate = (s8)alternate_wide; s8 mode = (s8)mode_wide; s16 target = (s16)target_wide; s16 width = (s16)width_wide; s16 height = (s16)height_wide; /* skies: narrowed on entry, as on PowerPC */
    Vec3f position;
    BattleGridScanForTileWithFallbackCell *cell;
    s32 kind;
    s8 id;
    s8 column;
    s8 row;
    f32 left;

    cell = ((BattleGridScanForTileWithFallbackInner *)TASK_SLOT0(object))->cell_4C;
    kind = (s8)cell->kind_00;
    if (kind == target) {
        return 0;
    }
    if (alternate != 0) {
        kind = cell->alternate_04;
    } else {
        kind = cell->kind_00;
    }
    battle_character_copy_position(&position, kind);
    position.x -= 15.0f * (f32)(width / 2);
    position.z -= 15.0f * (f32)(height / 2);
    left = position.x;
    for (row = 0; row < height; row++) {
        for (column = 0; column < width; column++) {
            id = battle_grid_character_at(&position, 1);
            if (id >= 0 && id < 12 && id == target) {
                return 1;
            }
            position.x += 15.0f;
        }
        position.x = left;
        position.z += 15.0f;
    }
    switch (mode) {
    default:
        return 0;
    case 1:
        if (battle_characters_on_opposite_sides(target, object) == 0) {
            return 0;
        }
        break;
    case 2:
        if (battle_characters_on_opposite_sides(target, object) != 0) {
            return 0;
        }
        break;
    }
    return 1;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80016580: battle opening status task --- */

/*
 * Departure from the decomp: the 0x29C
 * battle state keeps retail layout (battle_object.h), so its owner task slot
 * (+0x1DC) is a guest address, compared with 0 (a host pointer there would be read
 * at +0x1E0); the state is the battle object's host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Holds the four input-lock bits of battle_slot_wait_bits while it runs. States 20..22 show
 * the two opening notices (battle_slots_any_state_above_reference, battle_slot_group_reconcile_capabilities) for 0x78 frames each; states
 * 1..8 run the status checks for masks 0x40000 and 0x80 on both sides
 * (battle_queue_end_of_turn_task), waiting while each sets flag 0x80000000. State 9 releases the
 * bits, copies each live character's member +0x1C word into its state's +0x44 (when
 * it has an owner task and lacks flag 0x01000000), sets task flag 0x40 and
 * decrements the live command count (battle_state +0x1C4).
 */

void battle_opening_status_task(BattleOpeningStatusTaskTask *task)
{
    BattleOpeningStatusTaskState *state;
    SkiesTask *root;
    BattleState *object;
    s32 index;

    state = task->state_24;
    battle_slot_wait_bits = battle_slot_wait_bits | 1;
    battle_slot_wait_bits = battle_slot_wait_bits | 2;
    battle_slot_wait_bits = battle_slot_wait_bits | 4;
    battle_slot_wait_bits = battle_slot_wait_bits | 8;

    switch (task->state_19) {
    case 0:
        task->state_19 = 0x14;
        break;
    case 20:
        if (((s32 (*)(s8))battle_slots_any_state_above_reference)(0) != 0) {
            battle_slot_group_reconcile_capabilities(0);
            state->timer_00 = 0x78;
        } else {
            state->timer_00 = 0;
        }
        task->state_19 = 0x15;
        break;
    case 21:
        if (state->timer_00 == 0) {
            if (((s32 (*)(s8))battle_slots_any_state_above_reference)(1) != 0) {
                battle_status_window_reset_forward();
                battle_slot_group_reconcile_capabilities(1);
                state->timer_00 = 0x78;
            }
            task->state_19 = 0x16;
        } else {
            state->timer_00--;
        }
        break;
    case 22:
        if (state->timer_00 == 0) {
            task->state_19 = 1;
        } else {
            state->timer_00--;
        }
        break;
    case 1:
        if (((s32 (*)(u32, void *, u8))battle_queue_end_of_turn_task)(0x40000, state, 0) != 0) {
            task->state_19 = 2;
            state->flags_04 |= 0x80000000;
        } else {
            task->state_19 = 3;
        }
        break;
    case 2:
        if ((state->flags_04 & 0x80000000) == 0) {
            task->state_19 = 3;
        }
        break;
    case 3:
        if (((s32 (*)(u32, void *, u8))battle_queue_end_of_turn_task)(0x80, state, 0) != 0) {
            task->state_19 = 4;
            state->flags_04 |= 0x80000000;
        } else {
            task->state_19 = 5;
        }
        break;
    case 4:
        if ((state->flags_04 & 0x80000000) == 0) {
            task->state_19 = 5;
        }
        break;
    case 5:
        if (((s32 (*)(u32, void *, u8))battle_queue_end_of_turn_task)(0x40000, state, 1) != 0) {
            task->state_19 = 6;
            state->flags_04 |= 0x80000000;
        } else {
            task->state_19 = 7;
        }
        break;
    case 6:
        if ((state->flags_04 & 0x80000000) == 0) {
            task->state_19 = 7;
        }
        break;
    case 7:
        if (((s32 (*)(u32, void *, u8))battle_queue_end_of_turn_task)(0x80, state, 1) != 0) {
            task->state_19 = 8;
            state->flags_04 |= 0x80000000;
        } else {
            task->state_19 = 9;
        }
        break;
    case 8:
        if ((state->flags_04 & 0x80000000) == 0) {
            task->state_19 = 9;
        }
        break;
    case 9:
        battle_slot_wait_bits &= ~1;
        battle_slot_wait_bits &= ~2;
        battle_slot_wait_bits &= ~4;
        battle_slot_wait_bits &= ~8;
        index = 0;
        while ((s8)index < 12) {
            root = battle_character_find_by_id(index);
            if (root != 0) {
                object = ((BattleObject *)TASK_SLOT0(root))->state;
                if ((object->flags_50 & 0x01000000) == 0) {
                    root = battle_character_find_by_id(index);
                    if (root != 0) {
                        object = ((BattleObject *)TASK_SLOT0(root))->state;
                        if (object->owner_1DC != 0) {
                            object->member_status = battle_members[object->slot]->status;
                        }
                    }
                }
            }
            index++;
        }
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        break;
    default:
        break;
    }
}

/* --- 0x800168D8: queue the end-of-turn drain or regeneration task for a side --- */

/*
 * Departure from the decomp: the 0x0C-byte payload is private to this unit and its callbacks
 * battle_end_of_turn_drain_task / battle_end_of_turn_regeneration_task; its object pointer at retail +0x04 lands at host +0x08 and
 * the side byte at host +0x10, which makes the host view 0x18 bytes, so it is allocated
 * at its host size instead of 0x0C. The actors' slot 0 (task.h) and the battle state at
 * host +0x50 (decision 0010) are where the decomp's views put them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010.
 *
 * Scans the side's slots (party 0..3 or enemies 4..11) for a live member whose record
 * flags intersect the mask; mask 0x80 queues battle_end_of_turn_drain_task and 0x40000 battle_end_of_turn_regeneration_task with
 * the object and side, returning 1. Returns 0 when nothing matched.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 battle_queue_end_of_turn_task(s32 mask, void *value, int group_wide)
{
    u8 group = (u8)group_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 start;
    s8 end;
    s32 start_temp;
    s8 end_temp;
    s32 matched;

    if (group != 0) {
        start_temp = 4;
        end_temp = 12;
    } else {
        start_temp = 0;
        end_temp = 4;
    }

    start = start_temp;
    end = end_temp;

    for (; (s8)start < end; start++) {
        SkiesTask *root = battle_character_find_by_id(start);

        if (root != 0) {
            BattleState *object = ((BattleObject *)TASK_SLOT0(root))->state;

            if (object->slot < 12) {
                matched = battle_members[object->slot]->status & mask;
            } else {
                matched = 0;
            }

            if (matched != 0) {
                BattleQueueEndOfTurnTaskNode *node;
                BattleQueueEndOfTurnTaskPayload *payload;

                switch (mask) {
                case 0x00000080:
                    node = battle_task_node_create_counted(battle_end_of_turn_drain_task);
                    arena_allocate_filled(&node->payload_24, sizeof(BattleQueueEndOfTurnTaskPayload), 0);
                    payload = node->payload_24;
                    payload->group_08 = group;
                    payload->value_04 = value;
                    return 1;
                case 0x00040000:
                    node = battle_task_node_create_counted(battle_end_of_turn_regeneration_task);
                    arena_allocate_filled(&node->payload_24, sizeof(BattleQueueEndOfTurnTaskPayload), 0);
                    payload = node->payload_24;
                    payload->group_08 = group;
                    payload->value_04 = value;
                    return 1;
                default:
                    break;
                }
            }
        }
    }

    return 0;
}

/* --- 0x80016A18: test whether a slot range has a masked state above its reference --- */

/*
 * battle_slots_any_state_above_reference: test whether a slot range has a masked state above its reference.
 *
 * Game: modes 0, 1 and 2 scan slots 0 to 3, 4 to 11 and all twelve.
 * In: mode.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 battle_slots_any_state_above_reference(int mode_wide)
{ s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 start;
    s8 end;
    s32 start_temp;
    s8 end_temp;

    switch (mode) {
    case 0:
        start_temp = 0;
        end_temp = 4;
        break;
    case 1:
        start_temp = 4;
        end_temp = 12;
        break;
    case 2:
        start_temp = 0;
        end_temp = 12;
        break;
    default:
        return 0;
    }

    start = start_temp;
    end = end_temp;

    for (; (s8)start < end; start++) {
        SkiesTask *root = battle_character_find_by_id(start);

        if (root != 0) {
            BattleState *state = ((BattleObject *)TASK_SLOT0(root))->state;

            if ((state->member_status & 0x00044E80) >
                (battle_members[state->slot]->status & 0x00044E80)) {
                return 1;
            }
        }
    }

    return 0;
}

/* --- 0x80016B20: test whether a slot range has a masked state set --- */

/*
 * battle_slots_any_masked_state_set: test whether a slot range has a masked state set.
 *
 * Game: scans the mode's slot range for a record with either masked state.
 * In: mode.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 battle_slots_any_masked_state_set(int mode_wide)
{ s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 start;
    s8 end;
    s32 start_temp;
    s8 end_temp;
    s32 value;

    switch (mode) {
    case 0:
        start_temp = 0;
        end_temp = 4;
        break;
    case 1:
        start_temp = 4;
        end_temp = 12;
        break;
    case 2:
        start_temp = 0;
        end_temp = 12;
        break;
    default:
        return 0;
    }

    start = start_temp;
    end = end_temp;

    for (; (s8)start < end; start++) {
        SkiesTask *root = battle_character_find_by_id(start);

        if (root != 0) {
            BattleState *state = ((BattleObject *)TASK_SLOT0(root))->state;

            if (state->slot < 12) {
                value = battle_members[state->slot]->status & 0x80;
            } else {
                value = 0;
            }
            if (value != 0) {
                return 1;
            }
            if (state->slot < 12) {
                value = battle_members[state->slot]->status & 0x40000;
            } else {
                value = 0;
            }
            if (value != 0) {
                return 1;
            }
        }
    }

    return 0;
}

/* --- 0x80016C54: end-of-turn drain task for one side --- */

/*
 * Departure from the decomp: the
 * battle globals battle_state keep their retail layout (src/game/include/battle_globals.h), so
 * the damage.std entry table at +0x0C and its match tree at +0x180 are guest addresses
 * (guest.h); the tree declared as a pointer moved the pending count at +0x1C4 on the
 * host, and the table, read as an s32, was passed to battle_match_dispatch_list_nodes through an int. Both
 * are converted with HOST(), and battle_match_dispatch_list_nodes takes pointers (its override). The tasks'
 * slot 0 (task.h) and the battle state at host +0x50 (decision 0010) are where the
 * decomp's views put them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * For each live actor of the side (party 0..3 or enemies 4..11), members flagged 0x80 lose the HP battle_slot_payload_pointer reports, then match (0x1E, 0x14) runs on them.
 * Then waits 90 frames, clears bit 31 of the object's flags, ends the task and drops the
 * pending count.
 */

void battle_end_of_turn_drain_task(BattleEndOfTurnDrainTaskTask *task) {
    BattleEndOfTurnDrainTaskPayload *payload = task->payload_24;
    s8 end;
    s32 start;
    SkiesTask *root;
    BattleState *state;
    s32 start_temp;
    s8 end_temp;
    s32 value;
    s16 amount;
    s16 clamped;
    s32 index;
    SkiesBattleMember *record;

    if (payload->side_08 != 0) {
        start_temp = 4;
        end_temp = 12;
    } else {
        start_temp = 0;
        end_temp = 4;
    }

    switch (task->state_19) {
    case 0:
        task->state_19 = 1;
        break;
    case 1:
        start = start_temp;
        end = end_temp;
        for (; (s8)start < end; start++) {
            root = battle_character_find_by_id(start);

            if (root != 0) {
                state = ((BattleObject *)TASK_SLOT0(root))->state;

                index = state->slot;
                if (index < 12) {
                    record = battle_members[index];
                    value = record->status;
                    value &= 0x80;
                } else {
                    value = 0;
                }
                if (value != 0) {
                    battle_status_window_show_or_hide_gated(state->slot, 1);
                    battle_status_window_set_step_gated(state->slot, 8);
                    amount = battle_slot_payload_pointer(state->slot);
                    clamped = amount;
                    if (amount < 0) {
                        clamped = 0;
                    }
                    battle_status_window_set_pending_step(state->slot, (s16)-clamped);
                    battle_status_window_set_mask_gated(state->slot, 1);
                    battle_match_dispatch_list_nodes(root, 0x1E, 0x14, HOST(battle_state.damage_entries), HOST(battle_state.damage_match_tree));
                }
            }
        }
        payload->timer_00 = 0x5A;
        task->state_19 = 2;
        break;
    case 2:
        if (payload->timer_00 != 0) {
            payload->timer_00--;
        } else {
            task->state_19 = 3;
        }
        break;
    case 3:
        payload->object_04->flags_04 = (payload->object_04->flags_04 << 1) >> 1;
        battle_status_window_reset_forward();
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        break;
    }
}

/* --- 0x80016E1C: end-of-turn regeneration task for one side --- */

/*
 * Departure from the decomp: the
 * battle globals battle_state keep their retail layout (src/game/include/battle_globals.h), so
 * the common.std entry table at +0x10 and its match tree at +0x184 are guest addresses
 * (guest.h); the tree declared as a pointer moved the pending count at +0x1C4 on the
 * host, and the table, read as an s32, was passed to battle_match_dispatch_list_nodes through an int. Both
 * are converted with HOST(), and battle_match_dispatch_list_nodes takes pointers (its override). The tasks'
 * slot 0 (task.h) and the battle state at host +0x50 (decision 0010) are where the
 * decomp's views put them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * For each live actor of the side (party 0..3 or enemies 4..11), members flagged 0x40000 recover their record value, then match (0x1F, -1) runs on them; plays effect (3, 1, 0x14).
 * Then waits 90 frames, clears bit 31 of the object's flags, ends the task and drops the
 * pending count.
 */

void battle_end_of_turn_regeneration_task(BattleEndOfTurnDrainTaskTask *task) {
    s32 start;
    SkiesTask *root;
    BattleState *state;
    BattleEndOfTurnDrainTaskPayload *payload = task->payload_24;
    s8 end;
    s32 start_temp;
    s8 end_temp;
    s32 value;
    s16 amount;
    s16 clamped;
    s8 index;

    if (payload->side_08 != 0) {
        start_temp = 4;
        end_temp = 12;
    } else {
        start_temp = 0;
        end_temp = 4;
    }

    switch (task->state_19) {
    case 0:
        task->state_19 = 1;
        break;
    case 1:
        start = start_temp;
        end = end_temp;
        for (; (s8)start < end; start++) {
            root = battle_character_find_by_id(start);

            if (root != 0) {
                state = ((BattleObject *)TASK_SLOT0(root))->state;

                if (state->slot < 12) {
                    value = battle_members[state->slot]->status & 0x40000;
                } else {
                    value = 0;
                }
                if (value != 0) {
                    battle_status_window_show_or_hide_gated(state->slot, 1);
                    battle_status_window_set_step_gated(state->slot, 8);
                    index = state->slot;
                    amount = 0;
                    if (battle_slot_is_able(index) != 0) {
                        amount = battle_members[index]->state;
                    }
                    clamped = amount;
                    if (amount < 0) {
                        clamped = 0;
                    }
                    battle_status_window_set_pending_step(state->slot, clamped);
                    battle_status_window_set_mask_gated(state->slot, 0x100);
                    battle_match_dispatch_list_nodes(root, 0x1F, -1, HOST(battle_state.common_entries), HOST(battle_state.common_match_tree));
                }
            }
        }
        sound_effect_play(3, 1, 0x14);
        payload->timer_00 = 0x5A;
        task->state_19 = 2;
        break;
    case 2:
        if (payload->timer_00 != 0) {
            payload->timer_00--;
        } else {
            task->state_19 = 3;
        }
        break;
    case 3:
        payload->object_04->flags_04 = (payload->object_04->flags_04 << 1) >> 1;
        battle_status_window_reset_forward();
        task->flags_18 |= 0x40;
        battle_state.pending_command_tasks--;
        break;
    }
}

/* --- 0x80017018: set a battle character's scale from its current record --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout (battle_object.h), so
 * its records (+0xDC) are a guest address; the state is the battle object's host
 * pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * For the battle character `id` (battle_character_find_by_id_or_first) with a usable record (battle_actor_find_record_with_callback
 * mode 1), sets the object's three scales to lbl_80348274 when its kind maps to
 * 0xE9 (battle_action_id_range_group), else to lbl_80348250 + lbl_80348278 * the record's +0x0E when
 * that is nonzero; returns 1 when it set them, else 0.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

int battle_character_set_scale_from_record(int id_wide) {
    u8 id = (u8)id_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *object = ((SkiesTask * (*)(u8))battle_character_find_by_id_or_first)(id);
    BattleObject *inner;
    BattleState *state;
    s16 index;
    s16 value;
    f32 result;

    if (object == 0) {
        return 0;
    }

    inner = ((BattleObject *)TASK_SLOT0(object));
    state = inner->state;
    index = battle_actor_find_record_with_callback(inner, 1, -1, 1);
    if (index < 0) {
        return 0;
    }

    if (battle_action_id_range_group(state->id_02) == 0xE9) {
        result = 0.8f;
        ((BattleObject *)TASK_SLOT0(object))->ref.scale[0] = result;
        ((BattleObject *)TASK_SLOT0(object))->ref.scale[1] = result;
        ((BattleObject *)TASK_SLOT0(object))->ref.scale[2] = result;
        return 1;
    }

    value = ((BattleCharacterSetScaleFromRecordEntry *)HOST(state->records))[index].value_0E;
    if (value == 0) {
        return 0;
    }

    result = 1.0f + 0.1f * (f32)value;
    ((BattleObject *)TASK_SLOT0(object))->ref.scale[0] = result;
    ((BattleObject *)TASK_SLOT0(object))->ref.scale[1] = result;
    ((BattleObject *)TASK_SLOT0(object))->ref.scale[2] = result;
    return 1;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8001712C: a battle character's current record size --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout (battle_object.h), so its
 * records (+0xDC) are a guest address (a host pointer there would also move
 * +0x128..+0x15C); the state is the battle object's host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * For the battle character `index` (battle_character_find_by_id_or_first) with a usable record (battle_actor_find_record_with_callback
 * mode 0) whose +0x0E is nonzero, stores that value * 15 * 0.25 in *output and
 * returns 1; otherwise returns 0.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

int battle_character_record_size(int index_wide, f32 *output) {
    u8 index = (u8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *object = ((SkiesTask * (*)(u8))battle_character_find_by_id_or_first)(index);
    BattleCharacterRecordSizeInner *inner;
    BattleCharacterRecordSizeState *state;
    s16 record_index;
    s16 value;
    f32 converted;

    if (object == 0) {
        return 0;
    }

    inner = ((BattleCharacterRecordSizeInner *)TASK_SLOT0(object));
    state = inner->state_4C;
    record_index = battle_actor_find_record_with_callback(inner, 0, -1, 1);
    if (record_index < 0) {
        return 0;
    }

    value = ((BattleCharacterRecordSizeRecord *)HOST(state->table_DC))[record_index].value_0E;
    if (value == 0) {
        return 0;
    }

    converted = (f32)value;
    *output = converted * 15.0f * 0.25f;
    return 1;
}

/* --- 0x800171F0: compute a pair's distance transform and both directions --- */

/*
 * battle_pair_distance_transform: compute a pair's distance transform and both directions.
 *
 * Game: measures the two owners' distance, adds 7.5 or 22.5 by each state's flag 0x200000 and
 *   writes both directional outputs.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the outputs.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_pair_distance_transform(int first_index_wide, int second_index_wide, Vec3f *first_output,
                 Vec3f *second_output)
{ u8 first_index = (u8)first_index_wide; u8 second_index = (u8)second_index_wide; /* skies: narrowed on entry, as on PowerPC */
    BattlePairDistanceTransformObject *first = ((BattlePairDistanceTransformObject * (*)(int))battle_character_find_by_id_or_first)(first_index);
    BattlePairDistanceTransformObject *second = ((BattlePairDistanceTransformObject * (*)(int))battle_character_find_by_id_or_first)(second_index);
    Vec3f first_position;
    Vec3f second_position;
    Vec3f transform;
    f32 distance;

    battle_vector_copy(&first->owner_24->ref.position, &first_position);
    battle_vector_copy(&second->owner_24->ref.position, &second_position);
    distance = battle_distance_3d(&first_position.x, &second_position.x);
    if (first->owner_24->state->flags_EC & 0x00200000) {
        distance += 22.5f;
    } else {
        distance += 7.5f;
    }
    transform.x = distance;
    transform.y = 0.0f;
    battle_character_angle_and_scaled_vector(&transform, first_output, second,
                &first->owner_24->ref.position);

    distance = battle_distance_3d(&first_position.x, &second_position.x);
    if (second->owner_24->state->flags_EC & 0x00200000) {
        distance += 22.5f;
    } else {
        distance += 7.5f;
    }
    transform.x = distance;
    transform.y = 0.0f;
    battle_character_angle_and_scaled_vector(&transform, second_output, first,
                &second->owner_24->ref.position);
}

/* --- 0x80017320: empty hook at the end of the battle frame --- */

/* Empty hook called by battle_frame_end. */
/*
 * battle_frame_end_hook_empty: empty hook at the end of the battle frame.
 *
 * Game: battle_frame_end calls it before its switch; does nothing.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_frame_end_hook_empty(void) {
}

/* --- 0x80017324: pick a random battle character by model class --- */

/*
 * Departure from the decomp: the battle object is the host battle object (battle_object.h): its handle
 * word (+0x10) is a guest address in the retail model reference, a host registry
 * node (BattleResourceNode, battle_resource.h) whose name (retail +0x0C) is at host
 * +0x10; the state is the host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Cycles the model classes 0..5 until it finds one held by one of the first 12
 * battle characters (by model name, battle_name_classify_six_pairs) on a one-in-four draw
 * (game_rand); with mode 1 the character must also lack state flag 0x100. Returns
 * the character's index.
 */

int battle_character_pick_random_by_class(int mode_arg)
{
    int mode = (u16)mode_arg;
    s8 category;
    int result = -1;
    category = 0;

    while ((s8)result < 0) {
        int object_index = category;
        BattleObject *inner;
        s8 index;
        SkiesTask **entries = battle_character_tasks;

        for (index = 0; index < 12; index++) {
            SkiesTask *object = *entries;

            if (object != 0) {
                inner = ((BattleObject *)TASK_SLOT0(object));

                if (object_index == battle_name_classify_six_pairs(((BattleResourceNode *)HOST(inner->ref.resource_node))->name_10)) {
                    object_index = inner->state->slot_unsigned;
                    goto object_found;
                }
            }

            entries++;
        }

        object_index = -1;

    object_found:
        if ((s8)object_index >= 0 && game_rand() % 4 == 0) {
            if (mode != 1) {
                result = object_index;
            } else {
                SkiesTask *object = ((SkiesTask * (*)(int))battle_character_find_by_id_or_first)(object_index);

                if ((((BattleObject *)TASK_SLOT0(object))->state->flags_EC & 0x100) == 0) {
                    result = object_index;
                }
            }
        }

        category++;
        if (category == 6) {
            category = 0;
        }
    }

    return result;
}

/* --- 0x80017430: start the party's turn poses --- */

/*
 * Departure from the decomp: the
 * battle object is the host battle object (battle_object.h): its handle word
 * (+0x10) is a guest address in the retail model reference, a host registry node
 * (BattleResourceNode, battle_resource.h) whose name (retail +0x0C) is at host
 * +0x10; the state is the host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * For each model class 0..5 held by a battle character (by model name), saves the
 * character's state, marks it selected (flag 0x20) or not (0x8000), and starts its
 * pose (battle_character_switch_event_by_id): event 0xF for characters with state flag 0x100, else 0x1A +
 * kind, where kind is 1 at three quarters of full HP or more when no character has
 * member flags 0xCD80, 2 for member flag 0x8000 otherwise, else 0.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline s8 find_slot(int position_wide) {
    s8 position = (s8)position_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 i;

    for (i = 0; i < 12; i++) {
        SkiesTask *entry = ((SkiesTask * *)&battle_character_tasks)[i];

        if (entry != 0) {
            BattleObject *inner = ((BattleObject *)TASK_SLOT0(entry));

            if (position == battle_name_classify_six_pairs(((BattleResourceNode *)HOST(inner->ref.resource_node))->name_10)) {
                return inner->state->slot;
            }
        }
    }
    return -1;
}

static inline s32 slot_flags(int slot_wide, s32 mask) {
    s8 slot = (s8)slot_wide; /* skies: narrowed on entry, as on PowerPC */
    if (slot < 12) {
        return battle_members[slot]->status & mask;
    }
    return 0;
}

static inline s32 no_slot_flagged(void) {
    s8 position;
    s8 slot;

    for (position = 0; position < 6; position++) {
        slot = find_slot(position);
        if (slot >= 0 && slot_flags(slot, 0xCD80) != 0) {
            return 0;
        }
    }
    return 1;
}

void battle_party_start_turn_poses(int selected_wide) {
    s8 selected = (s8)selected_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 position;
    s8 slot;
    s32 all_clear = no_slot_flagged();

    for (position = 0; position < 6; position++) {
        BattleState *actor;
        s8 kind;

        slot = find_slot(position);
        if (slot < 0) {
            continue;
        }
        actor = ((BattleObject *)TASK_SLOT0(((SkiesTask * (*)(s8))battle_character_find_by_id_or_first)(slot)))->state;
        actor->secondary_04 = actor->slot;
        if (slot != selected) {
            actor->flags_F0 |= 0x8000;
        } else {
            actor->flags_F0 |= 0x20;
        }
        if (actor->flags_EC & 0x100) {
            battle_character_switch_event_by_id(slot, 0xF, slot);
        } else {
            if (all_clear) {
                if ((f32)(s16)battle_members[slot]->hp / (f32)(s16)battle_members[slot]->hp_max >= 0.75f) {
                    kind = 1;
                } else {
                    kind = 0;
                }
            } else {
                if (slot_flags(slot, 0x8000) != 0) {
                    kind = 2;
                } else {
                    kind = 0;
                }
            }
            battle_character_switch_event_by_id(slot, kind + 0x1A, slot);
        }
    }
}

/* --- 0x800176DC: find the battle character holding a model class --- */

/*
 * Departure from the decomp: the battle object is the host battle object (battle_object.h): its
 * handle word (+0x10) is a guest address in the retail model reference, a host
 * registry node (BattleResourceNode, battle_resource.h) whose name (retail +0x0C)
 * is at host +0x10; the state is the host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Returns the state index of the first of the 12 battle characters whose model name
 * has class `value` (battle_name_classify_six_pairs), or -1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s8 battle_character_find_by_class(int value_wide)
{
    s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 index;

    for (index = 0; index < 12; index++) {
        SkiesTask *object = ((SkiesTask * *)&battle_character_tasks)[index];

        if (object != 0) {
            BattleObject *inner = ((BattleObject *)TASK_SLOT0(object));

            if (value == battle_name_classify_six_pairs(((BattleResourceNode *)HOST(inner->ref.resource_node))->name_10)) {
                return inner->state->slot;
            }
        }
    }

    return -1;
}

/* --- 0x80017778: clear one control flag on every battle character --- */

/*
 * battle_characters_clear_control_flag: clear one control flag on every battle character.
 *
 * Game: scans the 14 entries of battle_character_tasks.
 * In: none.
 * Out: none.
 * Side effects: writes the objects.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_characters_clear_control_flag(void) {
    s8 index;

    for (index = 0; index < 14; index++) {
        SkiesTask *object = ((SkiesTask * *)&battle_character_tasks)[index];

        if (object != 0) {
            ((BattleObject *)TASK_SLOT0(object))->state->flags_F0 &= ~0x00400000;
        }
    }
}

/* --- 0x800177C0: a battle character's height above its position --- */

#define PATH_HEIGHT(inner) (*(float *)&((BattleResourceNode *)HOST((inner)->path))->word_54)

/*
 * Departure from the decomp: the battle object is the host battle object (battle_object.h): its
 * handle word (+0x10) is a guest address in the retail model reference (a host
 * pointer there would move the count and position), a host registry node
 * (BattleResourceNode, battle_resource.h) whose cached height (retail +0x40) is its
 * word at host +0x54. The 0x29C battle state keeps retail layout, so its records
 * (+0xDC) and node table (+0x154) are guest addresses; the state is the host
 * pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Uses the height cached in the character's registry node when it is not
 * lbl_80348248; otherwise takes it from the current record's +0x0E (scaled by
 * lbl_8034826C and lbl_8034827C), or failing that, the highest vertex over the
 * model's nodes (battle_chain_sum_first_children, chunk_edit_read_vertex_position), and caches it. Writes the object's
 * position with that height into *output and returns the height. As in retail, the
 * object is used before its null test.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* The registry node (BattleResourceNode): retail +0x40 caches the height. */

static inline int lookup_height(int id_wide, float *output) {
    s8 id = (s8)id_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleCharacterHeightAbovePositionObject *object = battle_character_find_by_id_or_first(id);
    Inner *inner;
    BattleState *state;
    s16 index, value;
    if (object == 0) return 0;
    inner = object->inner;
    state = inner->state;
    index = battle_actor_find_record_with_callback(inner, 0, -1, 1);
    if (index < 0) return 0;
    value = ((Entry *)HOST(state->records))[index].height;
    if (value == 0) return 0;
    *output = 0.25f * (15.0f * (float)value);
    return 1;
}

float battle_character_height_above_position(int id_wide, Vec3f *output) {
    unsigned char id = (unsigned char)id_wide; /* skies: narrowed on entry, as on PowerPC */
    float height = 0.0f;
    BattleCharacterHeightAbovePositionObject *object = battle_character_find_by_id_or_first(id);
    BattleState *state;
    Node *node;
    s16 i;
    int j;
    float base;
    Vec3f vertex;
    if (PATH_HEIGHT(object->inner) != 0.0f) {
        height = PATH_HEIGHT(object->inner);
    } else {
        if (!lookup_height(id, &height)) {
            if (object == 0) {
                output->x = 0.0f;
                output->y = 0.0f;
                output->z = 0.0f;
                return 0.0f;
            }
            state = object->inner->state;
            for (i = 0; i < object->inner->count; i++) {
                node = &((Node *)HOST(state->model))[i];
                j = 0;
                base = 0.0f;
                battle_chain_sum_first_children(i, HOST(state->model), &base);
                while (chunk_edit_read_vertex_position(&vertex, node, j)) {
                    if (base + vertex.y > height) height = base + vertex.y;
                    j++;
                }
                if (base > height) height = base;
            }
        }
        PATH_HEIGHT(object->inner) = height;
    }
    battle_vector_copy(&object->inner->position, output);
    output->y = height;
    return height;
}

/* --- 0x800179B4: test whether a character exists for a state id (8-bit) --- */

/* Returns whether an object exists for the signed-byte state index. */
/*
 * battle_character_exists_s8: test whether a character exists for a state id (8-bit).
 *
 * Game: returns battle_character_find_by_id(value) != 0.
 * In: the id (8-bit).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_character_exists_s8(int value_wide) { signed char value = (signed char)value_wide; /* skies: narrowed on entry, as on PowerPC */
    return ((int (*)(int))battle_character_find_by_id)(value) != 0;
}

/* --- 0x800179E4: test whether a character exists for a state id --- */

/* Returns whether an object exists for the state index (truncated to s8). */
/*
 * battle_character_exists: test whether a character exists for a state id.
 *
 * Game: as battle_character_exists_s8, narrowing the int itself.
 * In: the id.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_character_exists(int value) {
    return ((int (*)(int))battle_character_find_by_id)((signed char)value) != 0;
}

/* --- 0x80017A14: classifies an actor state record --- */

/* Classifies an actor state record: 1 when +0xF0 has 0x800, 2 when the
   battle actor mask has 0x400 and +0xEC has 8, else 0. */
int battle_actor_classify_state_record(BattleActorClassifyStateRecordUnk *arg) {
    if (arg->unkF0 & 0x800) {
        return 1;
    }
    if (battle_slot_status_bits(arg->unk0, 0x400) && (arg->unkEC & 8)) {
        return 2;
    }
    return 0;
}

/* --- 0x80017A7C: character handler 19: reset to the origin, then draw --- */

/* Handler 19 of battle_kind_task_callbacks: phase 0 zeroes the inner position, copies it
   to state +0xF8 and starts the current transition; phase 1 marks +0x134.
   Every phase then draws the actor for its current record (battle_character_draw_for_record). */
/*
 * battle_character_handler_origin_then_draw: character handler 19: reset to the origin, then draw.
 *
 * Game: entry 19 of battle_kind_task_callbacks: by the phase halfword +0x12 resets the position, then draws the
 *   actor.
 * In: the object.
 * Out: none.
 * Side effects: writes the object; draws.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void battle_character_handler_origin_then_draw(BattleCharacterHandlerOriginThenDrawObj *obj) {
    BattleCharacterHandlerOriginThenDrawInner *inner = ((BattleCharacterHandlerOriginThenDrawInner *)TASK_SLOT0(obj));
    BattleCharacterHandlerOriginThenDrawState *state = inner->state;

    switch (state->state_12) {
    /* state_12: handler phase */
    case 0:
        memset(inner->vec_1c, 0, 0xc);
        battle_vector_copy(inner->vec_1c, state->vec_f8);
        battle_character_restart_looping_motion(obj);
        state->state_12 = 1;
    case 1:
        state->flag_134 = 1;
    }

    battle_character_draw_for_record(obj, state->field_e4);
}

/* --- 0x80017B18: per-frame handler of a battle character starting its turn --- */

/*
 * Departure from the decomp: the battle object keeps its model reference in retail layout
 * (battle_object.h): its handle (+0x10, a host registry node, whose resource entry
 * table (retail +0x30) is at host +0x38, battle_resource.h) is a guest address and
 * the state stays the host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Waits (state 1) until the character is ready (battle_actor_id_is_current) and the globals are
 * not busy, retrying the loader (battle_wait_fallback_hook_empty) while battle_registry_resources_loaded reports it pending;
 * then starts its action (battle_actor_choose_record_for_motion, battle_character_restart_looping_motion), runs the model resource's
 * sequence (battle_record_find_entry_30032) and waits out its timer, sets flag 0x10000000, and hands
 * over to battle_actor_route_dispatch and battle_actor_move_finished until they report done (state 7, flag
 * +0x134). Draws the character (battle_character_draw_for_record) in every state but 1.
 */

void battle_character_turn_start_task(BattleCharacterTurnStartTaskObject *object)
{
    BattleCharacterTurnStartTaskState *state;
    s32 ready;
    s16 slot;

    ready = 0;
    state = object->middle_24->state_4C;
    if (battle_actor_id_is_current(state->id_00)) {
        ready = 1;
    }
    switch (state->phase_12) {
    case 0:
        state->flags_F0 &= ~0x10000000;
        state->phase_12 = 1;
    case 1:
        if (ready && battle_state.main_task == 0) {
            if (battle_registry_resources_loaded()) {
                state->phase_12 = 2;
            } else {
                battle_wait_fallback_hook_empty();
                break;
            }
        } else {
            state->phase_12 = 2;
        }
    case 2:
        battle_actor_choose_record_for_motion(object, state->kind_06, &slot, state->value_08);
        battle_character_restart_looping_motion(object);
        state->phase_12 = 3;
    case 3:
        state->wait_138 = battle_record_find_entry_30032(object, ((BattleResourceNode *)HOST(object->middle_24->route_10))->table_38);
        state->phase_12 = 4;
    case 4:
        if (state->wait_138 != 0) {
            state->wait_138--;
            break;
        }
        state->phase_12 = 5;
    case 5:
        state->flags_F0 |= 0x10000000;
        battle_actor_route_dispatch(object);
        state->phase_12 = 6;
    case 6:
        switch ((s8)battle_actor_move_finished(object)) {
        case 1:
        case 2:
            state->phase_12 = 7;
            state->flag_134 = 1;
            break;
        }
        break;
    case 7:
        break;
    }
    switch (state->phase_12) {
    case 1:
        break;
    default:
        ((void (*)(BattleCharacterTurnStartTaskObject *, s16))battle_character_draw_for_record)(object, state->target_E4);
        break;
    }
}
