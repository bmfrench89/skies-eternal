/*
 * party_positions: the party actors' average position, and prepared PCM streams for sounds..
 */

#include "guest.h"
#include "route_owner.h"
#include "ship_route.h"
#include "task.h"
#include "field_script_state.h"
#include "ship_combo_queue.h"
#include "ship_multi_se_state.h"

typedef signed int s32;
typedef unsigned char u8;
typedef float f32;
typedef signed short s16;
typedef unsigned int u32;
typedef signed char s8;
typedef unsigned short u16;
typedef unsigned int skies_size_t;

typedef struct ShipPartyAveragePositionState {
    char pad_000[0x44];
    f32 field_044;
    f32 field_048;
    f32 field_04c;
} ShipPartyAveragePositionState;

typedef struct ShipPartyAveragePositionObject {
    char pad_000[0x1c8];
    GuestPtr state;
} ShipPartyAveragePositionObject;

typedef struct ShipPickSlotFacingFarthestState {
    char pad_000[0x54];
    f32 field_054;
} ShipPickSlotFacingFarthestState;

typedef struct ShipRecordsClearPendingFlagsChild {
    u8 pad_000[0x1EC];
    u8 state_1EC;
} ShipRecordsClearPendingFlagsChild;

typedef struct ShipOwnerMarkOutputPendingResource {
    u8 pad_00[0x1EC];
    u8 dirty_1EC;
} ShipOwnerMarkOutputPendingResource;

typedef struct ShipSideGatherBoundsNode {
    s32 type;
    char pad_004[0x44];
    u32 value_048;
    u32 value_04C;
} ShipSideGatherBoundsNode;

typedef struct ShipSideGatherBoundsState {
    char pad_000[0x10];
    GuestPtr node;
    char pad_014[0x30];
    f32 value_044;
    f32 value_048;
    f32 value_04C;
} ShipSideGatherBoundsState;

typedef struct ShipSideGatherBoundsObject {
    char pad_000[0x1C8];
    GuestPtr state;
} ShipSideGatherBoundsObject;

typedef struct ShipSideGatherBoundsOutput {
    f32 value_000;
    f32 value_004;
    f32 value_008;
    f32 value_00C;
    f32 value_010;
    f32 value_014;
    f32 value_018;
    f32 value_01C;
    f32 value_020;
    f32 value_024;
    f32 value_028;
    f32 value_02C;
    f32 value_030;
    f32 value_034;
    f32 value_038;
    f32 value_03C;
    f32 value_040;
    f32 value_044;
    f32 value_048;
    f32 value_04C;
    f32 value_050;
} ShipSideGatherBoundsOutput;

typedef struct ShipCombinationQueueStepSlot {
    s32 active;
    s16 value;
    s16 timer;
} ShipCombinationQueueStepSlot;

typedef struct ShipCombinationQueueStepState {
    char pad_000[0x10];
    u32 count;
    char pad_014[0x174];
    ShipCombinationQueueStepSlot slots[10];
} ShipCombinationQueueStepState;

typedef struct Triplet { s32 first; s32 second; s32 timer; } Triplet;

typedef struct Pair { s32 first; s32 second; } Pair;

typedef struct ShipCombinationStartPool {
    Triplet records[44];
    s8 input[72][3];
    s8 rows[24][3];
    s8 selection[72][2];
} ShipCombinationStartPool;

typedef struct { s8 first; s8 second; u16 timer; } Entry;

typedef struct {
    u32 field_00;
    u32 field_04;
    u32 elapsed;
    u16 index;
    u16 field_0E;
    u32 field_10;
    Entry entries[31];
    Pair pairs[31];
} ShipTimedQueueMergeTrackState;

typedef struct ShipCombinationStartInputQueueEntry {
    u8 kind_00;
    u8 level_01;
    u16 id_02;
} ShipCombinationStartInputQueueEntry;

typedef struct ShipCombinationStartInputQueuePair {
    s32 first_00;
    s32 second_04;
} ShipCombinationStartInputQueuePair;

typedef struct ShipCombinationStartInputQueueState {
    s32 count_00;
    char pad_04[0x10];
    ShipCombinationStartInputQueueEntry entries_14[0x1F];
    ShipCombinationStartInputQueuePair pairs_90[0x1F];
} ShipCombinationStartInputQueueState;

typedef struct ShipCombinationStartInputQueueSource {
    char pad_00[0x24];
    ShipCombinationStartInputQueueEntry entries_24[0x1F];
    ShipCombinationStartInputQueuePair pairs_A0[0x1F];
} ShipCombinationStartInputQueueSource;

typedef struct InputTriplet {
    u32 first;
    u32 second;
    u32 timer;
} InputTriplet;

typedef struct InputPair {
    u32 first;
    u32 second;
} InputPair;

typedef struct QueueEntry {
    u8 first;
    u8 second;
    u16 timer;
} QueueEntry;

typedef struct Payload {
    u32 owner;
    u32 field_04;
    u16 index;
    u16 count;
    u32 field_0C;
    s32 field_10;
    u32 field_14;
    u32 field_18;
    u8 active;
    u8 field_1D;
    u8 current_first;
    u8 current_second;
    u8 field_20;
    u8 pad_21[3];
    QueueEntry entries[31];
    InputPair pairs[31];
    u8 tail[0xA0];
} Payload;

typedef struct Owner {
    u8 pad_00[0x18];
    u8 flags;
    u8 pad_19[0x0B];
    Payload *payload;
} Owner;

typedef struct ShipRumbleSequenceStepEntry {
    u8 first;
    u8 second;
    u16 duration;
} ShipRumbleSequenceStepEntry;

typedef struct ShipRumbleSequenceStepState {
    s32 handle;
    u32 counter;
    u16 entry_index;
    u16 entry_count;
    u32 loop_count;
    u32 loop_limit;
    u32 field14;
    u32 field18;
    u8 unk1C;
    u8 unk1D;
    u8 active0;
    u8 active1;
    u8 unk20;
    u8 pad21[3];
    ShipRumbleSequenceStepEntry entries[31];
    InputPair pairs[31];
} ShipRumbleSequenceStepState;

typedef struct ShipRumbleSequenceStepObj {
    u8 pad0[0x18];
    u8 flags18;
    u8 pad19[0xB];
    ShipRumbleSequenceStepState *state;
} ShipRumbleSequenceStepObj;

typedef struct ShipRumbleSequenceStepGlobal {
    u32 field00;
    u16 field04;
    u16 field06;
    u32 field08;
    u16 field0C;
    u16 field0E;
    u8 pad10[4];
    ShipRumbleSequenceStepEntry entries[31];
    InputPair pairs[31];
} ShipRumbleSequenceStepGlobal;

typedef struct QueueState {
    u32 field_00;
    u16 field_04;
    s16 field_06;
    u32 field_08;
    u16 field_0C;
    u16 field_0E;
    u8 pad_10[4];
    QueueEntry entries[31];
} QueueState;

typedef struct ShipTimedQueueTakeIntoPayloadPayload {
    u8 pad_00[4];
    u32 field_04;
    u16 index;
    u8 pad_0A[0x14];
    u8 current_first;
    u8 current_second;
    u8 pad_20[4];
    QueueEntry entries[31];
    u8 pad_A0[0x98];
} ShipTimedQueueTakeIntoPayloadPayload;

typedef struct ShipAssociationReapplyEntry {
    s32 active;
    s32 firstValue;
    s32 secondValue;
    s32 thirdValue;
    s32 thirdIndex;
} ShipAssociationReapplyEntry;

typedef struct ShipScriptStoreAssociationInput {
    s32 index;
    s32 words[4];
} ShipScriptStoreAssociationInput;

typedef struct ShipScriptStoreAssociationEntry {
    s32 active;
    s32 words[4];
} ShipScriptStoreAssociationEntry;

typedef void (*ShipScriptFloatCommandDispatchHandler)(s32 count, u32 *values);

typedef struct ShipScriptFloatCommandDispatchRecord {
    u32 words[128];
} ShipScriptFloatCommandDispatchRecord;

typedef struct {
    int field_0;
    void *field_4;
} ShipPcmStreamTakeAndStartEntry;

typedef struct {
    int words[5];
    char byte_14;
} ShipPcmStreamPrepareSoundPath;

typedef struct ShipPcmStreamReleaseCurrentEntry {
    int field_0;
    void *handle;
} ShipPcmStreamReleaseCurrentEntry;

typedef union {
    int words[5];
    char bytes[20];
} ShipSoundBankSelectSoundPath;

typedef struct ShipOwnerUpdateFrameCallback {
    char pad_0[0x4];
    void *arg;
    void (*callback)(void *);
} ShipOwnerUpdateFrameCallback;

_Static_assert(__builtin_offsetof(ShipPartyAveragePositionState, field_04c) == 0x4C, "record position z is retail +0x4C");
_Static_assert(sizeof(ShipPartyAveragePositionState) <= 0x68, "field records are 0x68 bytes");
_Static_assert(__builtin_offsetof(ShipPartyAveragePositionObject, state) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(ShipPartyAveragePositionObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipPickSlotFacingFarthestState, field_054) == 0x54, "record +0x54 keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipSideGatherBoundsNode, value_048) == 0x48, "parameter word 17 is retail +0x48");
_Static_assert(__builtin_offsetof(ShipSideGatherBoundsState, node) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(ShipSideGatherBoundsState, value_044) == 0x44, "record position is retail +0x44");
_Static_assert(__builtin_offsetof(ShipSideGatherBoundsObject, state) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(ShipSideGatherBoundsObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipCombinationStartPool, input) == 0x210, "input map at pool +0x210");
_Static_assert(__builtin_offsetof(ShipCombinationStartPool, rows) == 0x2E8, "row map at pool +0x2E8");
_Static_assert(__builtin_offsetof(ShipCombinationStartPool, selection) == 0x330, "selection map at pool +0x330");
_Static_assert(sizeof(ShipCombinationStartPool) == 0x3C0, "the pool is ship_combination_pool's 0x3C0 bytes");
_Static_assert(__builtin_offsetof(ShipRumbleSequenceStepState, counter) == 0x04, "pattern counter at +0x04 (ship_timed_queue_task_create field_04)");
_Static_assert(__builtin_offsetof(ShipRumbleSequenceStepState, entry_index) == 0x08, "entry index at +0x08 (ship_timed_queue_take_into_payload index)");
_Static_assert(__builtin_offsetof(ShipRumbleSequenceStepState, unk1C) == 0x1C, "rumble packet at +0x1C (ship_timed_queue_task_create active)");
_Static_assert(__builtin_offsetof(ShipRumbleSequenceStepState, entries) == 0x24, "entries from +0x24 (ship_timed_queue_task_create, ship_timed_queue_take_into_payload)");
_Static_assert(__builtin_offsetof(ShipRumbleSequenceStepState, pairs) == 0xA0, "pairs from +0xA0 (ship_timed_queue_task_create)");
_Static_assert(sizeof(ShipRumbleSequenceStepState) <= 0x198, "the rumble payload is 0x198 bytes (ship_timed_queue_task_create)");
_Static_assert(__builtin_offsetof(ShipRumbleSequenceStepObj, state) == 0x28, "task slot 0 is at host +0x28 (task.h)");

extern char ship_party_position_error[];
extern const ShipScriptFloatCommandDispatchRecord ship_float_command_records;
extern ShipSoundBankSelectSoundPath ship_sound_bank_path;
extern ShipPcmStreamPrepareSoundPath ship_pcm_stream_path;
extern char ship_se_prepare_miss_message[];
extern char ship_se_preparing_message[];
extern char ship_pcm_handle_error[];
extern char ship_multi_se_prepare_miss[];
extern const ShipCombinationStartPool ship_combination_pool;
extern ShipScriptFloatCommandDispatchHandler ship_script_float_handlers[4];
extern ShipRoute ship_live_route_table[];
extern ShipRoute ship_route_table[];
extern FieldScriptState field_script_state;
extern u8 event_flag_bits[];
extern void* ship_camera_table_entries;
extern void* ship_auto_camera_table;
extern void* ship_camera_slots;
extern s32 ship_route_frame;
extern s32 ship_round_phase;
extern s32 ship_round_start_clock;
extern void *ship_channel_flags;
extern void *ship_lane_table;
extern void *ship_lane_stores[];
extern void* ship_combo_queue;
extern void *ship_associations;
extern int ship_pcm_stream_take_index;
extern int ship_pcm_stream_prepare_index;
extern ShipPcmStreamTakeAndStartEntry ship_pcm_streams[];
extern ShipMultiSeState *ship_multi_se_state;
extern void *ship_first_diagnostic;
extern int lbl_8034700C;
extern int ship_route_sources_applied;
extern void *ship_route_applied_values[];
extern void *ship_route_pending_values[];
extern s32 ship_next_id_range;
extern ShipRoute *ship_selected_route;
extern s32 ship_round_counter;
extern s32 ship_rounds_per_turn;
extern f32 ship_battle_clock;
extern void *task_layer6;

extern void field_index_free(void);
extern void field_index_allocate(void);
extern void ship_scene_bind_camera_path_ships(u32 first, s32 second);
extern void ship_link_to_route(u16 first, s32 second);
extern void ship_shared_table_release(void);
extern void ship_shared_table_allocate(void);
extern void ship_record_reset_frame_fields(void* object);
extern void ship_cells_find_change_boundaries(void *self);
extern void ship_camera_blocks_free(void);
extern void ship_camera_blocks_allocate(void);
extern void ship_route_reset_frame_state(void);
extern void ship_camera_table_entry_configure(void* state, void *block);
extern void ship_camera_state_register(void* state, void *block);
extern void ship_camera_slot_dispatch_checked(void* state, void *block);
extern void ship_effect_slot_start_deferred(void *object);
extern void ship_effect_slot_enable(void *object, s32 first, s32 second, s32 third, s32 fourth);
extern void ship_model_loader_release_path(void);
extern void ship_model_loader_clear_state(void);
extern void ship_model_loader_finish_when_ready(void);
extern void ship_roll_frame_effect_flags(void);
extern void ship_subsystem_hook_shutdown_empty(void);
extern void ship_subsystem_hook_refresh_empty(void);
extern void ship_subsystem_hook_empty(void);
extern void ship_subsystem_hook_init_empty(void);
extern void ship_hit_cells_free(void);
extern void ship_hit_cells_allocate(void);
extern s32 ship_resource_slots_refresh(void);
extern void ship_combine_channel_flags(s32 channel);
extern void ship_board_mark_range_lanes(s32 channel);
extern void ship_diagnostic_record(char *, int, int);
extern void ship_diagnostic_format(char *message, s32 index);
extern void ship_motion_channel_retarget(void *state, s32 channel, s32 reference, s32 slot);
extern void ship_lane_samples_for_route(void *state, s32 channel, s32 slot, void *source, s32 second, s32 first);
extern void ship_grid_store_four_bytes(s32 table_index, s32 record_index, s32 value_0, s32 value_1, s32 value_2, s32 value_3);
extern void ship_table_record_copy_to_live(s32 table_index, s32 record_index);
extern s32 rumble_stop_and_clear(void *channel);
extern s32 rumble_apply_packet(void *channel, s8 *input);
extern s32 rumble_channel_available(s32 value);
extern void arena_free_list0(void *resource);
extern void arena_free_list0_clone(void* object);
extern void *arena_allocate_counted_list0(s32 heap, u32 size);
extern ShipMultiSeState *arena_allocate_counted_flagged_list0(int heap, int size);
extern void* arena_allocate_tracked(unsigned int size);
extern f32 script_eval_expression(u8 **cursor);
extern s32 rumble_default_channel(void);
extern void *audio_stream_request_mode1_large(int, int, int, int, int, int, ShipPcmStreamPrepareSoundPath *);
extern int audio_stream_always_ready(void *);
extern void audio_stream_start_by_handle(void *);
extern int sound_track_none_loading(void *);
extern void sound_track_start_loading(ShipSoundBankSelectSoundPath *);
extern void sound_handle_stop(unsigned int handle);
extern void *sound_effect_play_kind15(int, int);
extern void sound_request_stop_by_id(void *);
extern u8 *sound_effect_play(int, int, int);
extern Owner *task_create_payload_after_parent(void *owner, void (*callback)(Owner *), u32 size);
extern void fn_8025CCF8(char *, ...);
extern void fn_8025F120(char *, ShipSoundBankSelectSoundPath *);
extern void *memcpy(void *dest, const void *src, skies_size_t count);
extern void* memset(void* destination, int value, unsigned int length);

void ship_party_average_position(s32 index);
s32 ship_pick_slot_facing_farthest(s32 side, s32 target);
void ship_records_clear_pending_flags(void);
void ship_owner_mark_output_pending(s32 index, s32 slot);
void ship_side_gather_bounds(s32 side, ShipSideGatherBoundsOutput *output);
void ship_timed_queue_free(void);
void ship_timed_queue_allocate(void);
void ship_combination_queue_step(void);
void ship_combination_queue_add(s32 value, s32 timer);
void ship_combination_start(s32 index);
void ship_timed_queue_merge_track(Triplet *triplets, Pair *pairs);
void ship_combination_start_input_queue(const void *first, const void *second);
Owner *ship_timed_queue_task_create(void *owner, const InputTriplet *triplets, const InputPair *pairs);
void ship_rumble_sequence_step(ShipRumbleSequenceStepObj *obj);
void ship_timed_queue_take_into_payload(ShipTimedQueueTakeIntoPayloadPayload *payload);
void ship_table_record_refresh_bytes(s32 table_index, s32 record_index);
void ship_association_reapply(s32 index);
void ship_script_store_association(ShipScriptStoreAssociationInput *input);
void ship_association_array_free(void);
void ship_association_array_allocate(void);
void ship_script_configure_camera_table(void *block);
void ship_script_register_auto_camera(void *block);
void ship_script_configure_basic_camera(void *block);
void ship_script_float_command_dispatch(u8 *cursor);
void ship_script_float_command_empty(void);
void ship_record20_clear(void *dest);
void *ship_pcm_stream_take_and_start(int stream_number);
int ship_pcm_stream_prepare(int stream_number);
int ship_pcm_stream_release_current(void);
void ship_sound_hook_shutdown_empty(void);
void ship_pcm_stream_slot_reset(void);
void ship_multi_se_stop(void);
void *ship_multi_se_start(int effect, int sequence);
void ship_sound_bank_select(int group, int number);
void ship_sound_bank_free_state(void);
void ship_sound_bank_allocate_state(void);
void ship_effect_slot_stop_sound(unsigned int handle);
u8 *ship_sound_event_post(int index_wide, int kind_wide, int priority);
void ship_route_segment_release(void);
void ship_route_owners_init(void);
void ship_route_refresh_frame(void);
void ship_route_owner_forward_command(void *unused, float *values);
void ship_owners_reset_work_blocks(void);
void ship_lane_building(void);
void ship_battle_start_hook_empty(void);
void ship_owner_update_frame(void);
void ship_owner_bind_matrices(int index, void *matrix_a, void *matrix_b);

/* --- 0x801541D8: average the four party actors' positions --- */

#define RECORD(context) ((ShipPartyAveragePositionState *)HOST(((ShipPartyAveragePositionObject *)(context))->state))

/*
 * Departure from the decomp: each actor (a 0x270-byte payload) keeps its retail layout, so its field record slot
 * (+0x1C8) holds a guest address (guest.h), read through HOST(); the record (0x68
 * bytes, model_data.h) has its position at +0x44..+0x4C. The route owners
 * route_owners have one host layout (route_owner.h): the decomp's view put the four
 * actors (the contexts of output records 0..3, retail +0x184/+0x19C/+0x1B4/+0x1CC)
 * at host +0x188/+0x1A8/+0x1C8/+0x1E8 and the mean offset and valid flag (retail
 * +0x5F4/+0x600) at +0x614/+0x620, where ship_aim_relative_angles and ship_motion_channel_retarget read +0x5F4; the
 * override uses owner->output[0..3].context and owner->offset/valid (host
 * +0x7D8/+0x7E4).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout); Decision 0010 (private payloads).
 *
 * When all four party actors exist, stores the mean of their record positions in the
 * owner's offset and marks it valid (1); otherwise reports the missing actor
 * (ship_diagnostic_format), stores the fallback position and clears the flag.
 */

void ship_party_average_position(s32 index) {
    SkiesRouteOwner *root = route_owners[index];
    f32 average;

    if (root->output[0].context != 0 && root->output[1].context != 0 &&
        root->output[2].context != 0 && root->output[3].context != 0) {
        average = RECORD(root->output[0].context)->field_044 +
                  RECORD(root->output[1].context)->field_044 +
                  RECORD(root->output[2].context)->field_044 +
                  RECORD(root->output[3].context)->field_044;
        average *= 0.25f;
        root->offset.x = average;
        average = RECORD(root->output[0].context)->field_048 +
                  RECORD(root->output[1].context)->field_048 +
                  RECORD(root->output[2].context)->field_048 +
                  RECORD(root->output[3].context)->field_048;
        average *= 0.25f;
        root->offset.y = average;
        average = RECORD(root->output[0].context)->field_04c +
                  RECORD(root->output[1].context)->field_04c +
                  RECORD(root->output[2].context)->field_04c +
                  RECORD(root->output[3].context)->field_04c;
        average *= 0.25f;
        root->offset.z = average;
        root->valid = 1;
    } else {
        ship_diagnostic_format(ship_party_position_error, index);
        root->offset.x = 0.0f;
        root->offset.y = 0.0f;
        root->offset.z = 0.0f;
        root->valid = 0;
    }
}

/* --- 0x8015432C: pick the battle slot whose ship faces farthest from an angle --- */

/*
 * Departure from the decomp: the slot's object (a 0x270-byte actor payload) keeps its
 * retail layout, so its field record slot (+0x1C8) holds a guest address (guest.h),
 * read through HOST(); the record (model_data.h) keeps its retail rotation at +0x54.
 * The route owners route_owners have one host layout (route_owner.h): the decomp's
 * view walked `{object; pad[0x14]}` slots from retail +0x184 (the output records'
 * contexts), which the host compiled to 0x20-byte slots from +0x188; the override
 * reads owner->output[i].context (host +0x1E8 + 0x20 i).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout); Decision 0010 (private payloads).
 */

s32 ship_pick_slot_facing_farthest(s32 side, s32 target) {
    s32 i;
    s32 result;
    s32 difference;
    s32 angle;
    f32 best;
    ShipPartyAveragePositionObject *object;
    f32 absolute;
    SkiesRouteOwner **table;

    result = 0;
    best = 0.0f;
    table = route_owners;
    for (i = 0; i < 8; i++) {
        object = (ShipPartyAveragePositionObject *)table[side]->output[i].context;
        if (object != 0) {
            angle = (s32)(182.04445f * ((ShipPickSlotFacingFarthestState *)HOST(object->state))->field_054);
            angle &= 0xffff;
            if (angle >= 0x8000) {
                angle = -(0x10000 - angle);
            }
            difference = (angle - target) & 0xffff;
            if (difference >= 0x8000) {
                difference = -(0x10000 - difference);
            }
            absolute = __fabs((f32)difference);
            if (absolute > best) {
                best = absolute;
                result = i;
            }
        }
    }
    return result;
}

/* --- 0x80154404: clear the pending flags of every output and input record --- */

#define CHILD(record) ((ShipRecordsClearPendingFlagsChild *)(record).context)

/*
 * Departure from the decomp: the route owners route_owners have one host layout (route_owner.h).
 * The decomp's view started at a record's context (retail +0x184 for the output
 * records, +0x244 for the input records) with `{child; void *field_004; pad[0x10]}`
 * records, which the host compiles to 0x20 bytes from +0x188; the pending word became
 * an 8-byte pointer store. The override walks owner->output and owner->input and clears
 * each record's u32 pending word.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010 (private payloads).
 *
 * For both owners, clears the pending word of every output record (8) and input record
 * (32) that has a context, and the context actor's +0x1EC flag.
 */

void ship_records_clear_pending_flags(void)
{
    s32 i;

    for (i = 0; i < 8; i++) {
        if (route_owners[0]->output[i].context != 0) {
            route_owners[0]->output[i].pending = 0;
            CHILD(route_owners[0]->output[i])->state_1EC = 0;
        }
        if (route_owners[1]->output[i].context != 0) {
            route_owners[1]->output[i].pending = 0;
            CHILD(route_owners[1]->output[i])->state_1EC = 0;
        }
    }

    for (i = 0; i < 32; i++) {
        if (route_owners[0]->input[i].context != 0) {
            route_owners[0]->input[i].pending = 0;
            CHILD(route_owners[0]->input[i])->state_1EC = 0;
        }
        if (route_owners[1]->input[i].context != 0) {
            route_owners[1]->input[i].pending = 0;
            CHILD(route_owners[1]->input[i])->state_1EC = 0;
        }
    }
}

/* --- 0x801545AC: mark an owner's output record pending --- */

/*
 * Departure from the decomp: the
 * route owners route_owners have one host layout (route_owner.h). The decomp's view read
 * the record's context at raw `+ slot * 0x18 + 0x184` (retail stride and offset) and
 * its pending word through `{resource_00; pending_04; pad[0x10]}` records from host
 * +0x188; the override reads owner->output[slot].context and writes its pending word.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010 (private payloads).
 *
 * When output record `slot` of owner `index` has a context, sets the record's pending
 * word and the context actor's +0x1EC flag to 1.
 */

void ship_owner_mark_output_pending(s32 index, s32 slot)
{
    if ((ShipOwnerMarkOutputPendingResource *)route_owners[index]->output[slot].context == 0) {
        return;
    }
    route_owners[index]->output[slot].pending = 1;
    ((ShipOwnerMarkOutputPendingResource *)route_owners[index]->output[slot].context)->dirty_1EC = 1;
}

/* --- 0x801545EC: gather a battle side's ship bounds and parameters --- */

#define STATE(object) ((ShipSideGatherBoundsState *)HOST((object)->state))

#define NODE(object) ((ShipSideGatherBoundsNode *)HOST(STATE(object)->node))

#define OBJECT(record) ((ShipSideGatherBoundsObject *)(record).context)

/*
 * Departure from the decomp: the ships (0x270-byte actor payloads) keep their retail layout, so their
 * field record slot (+0x1C8) holds a guest address (guest.h); the record
 * (model_data.h) keeps its parameter list (+0x10) as a guest address too, both read
 * through HOST(). The route owners route_owners have one host layout (route_owner.h):
 * the decomp's view put the four ships (the contexts of output records 0..3, retail
 * +0x184/+0x19C/+0x1B4/+0x1CC) at host +0x188/+0x1A8/+0x1C8/+0x1E8 and the mean offset
 * and valid flag (retail +0x5F4/+0x600) at +0x614/+0x620; the override uses
 * owner->output[0..3].context and owner->offset/valid (host +0x7D8/+0x7E4).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout); Decision 0010 (private payloads).
 */

void ship_side_gather_bounds(s32 side, ShipSideGatherBoundsOutput *output)
{
    SkiesRouteOwner *root = route_owners[side];
    s32 type;
    u32 value;

    if (root->valid == 0) {
        output->value_008 = 0.0f;
        output->value_00C = 0.0f;
        output->value_000 = 0.0f;
        output->value_004 = 0.0f;
        output->value_010 = 0.0f;
        output->value_014 = 3.0f;
        output->value_018 = 3.0f;
        output->value_01C = 3.0f;
        output->value_020 = 3.0f;
        output->value_024 = 3.0f;
        output->value_028 = 3.0f;
        output->value_02C = 3.0f;
        output->value_030 = 3.0f;
        output->value_044 = 3.0f;
        output->value_048 = 3.0f;
        output->value_04C = 8.0f;
        output->value_050 = 8.0f;
        output->value_034 = 3.0f;
        output->value_038 = 3.0f;
        output->value_03C = 8.0f;
        output->value_040 = 8.0f;
    } else {
        output->value_008 = STATE(OBJECT(root->output[0]))->value_044;
        output->value_00C = -STATE(OBJECT(root->output[1]))->value_044;
        output->value_000 = STATE(OBJECT(root->output[2]))->value_04C;
        output->value_004 = -STATE(OBJECT(root->output[3]))->value_04C;
        output->value_010 = root->offset.y;

        type = NODE(OBJECT(root->output[2]))->type;
        if (type > 0x12) {
            value = NODE(OBJECT(root->output[2]))->value_04C;
        } else {
            value = 0;
        }
        output->value_014 = (f32)(value >> 1);

        type = NODE(OBJECT(root->output[2]))->type;
        if (type > 0x12) {
            value = NODE(OBJECT(root->output[2]))->value_04C;
        } else {
            value = 0;
        }
        output->value_018 = (f32)(value >> 1);

        type = NODE(OBJECT(root->output[2]))->type;
        if (type > 0x11) {
            value = NODE(OBJECT(root->output[2]))->value_048;
        } else {
            value = 0;
        }
        output->value_01C = (f32)(value >> 1);

        type = NODE(OBJECT(root->output[2]))->type;
        if (type > 0x11) {
            value = NODE(OBJECT(root->output[2]))->value_048;
        } else {
            value = 0;
        }
        output->value_020 = (f32)(value >> 1);

        type = NODE(OBJECT(root->output[3]))->type;
        if (type > 0x12) {
            value = NODE(OBJECT(root->output[3]))->value_04C;
        } else {
            value = 0;
        }
        output->value_024 = (f32)(value >> 1);

        type = NODE(OBJECT(root->output[3]))->type;
        if (type > 0x12) {
            value = NODE(OBJECT(root->output[3]))->value_04C;
        } else {
            value = 0;
        }
        output->value_028 = (f32)(value >> 1);

        type = NODE(OBJECT(root->output[3]))->type;
        if (type > 0x11) {
            value = NODE(OBJECT(root->output[3]))->value_048;
        } else {
            value = 0;
        }
        output->value_02C = (f32)(value >> 1);

        type = NODE(OBJECT(root->output[3]))->type;
        if (type > 0x11) {
            value = NODE(OBJECT(root->output[3]))->value_048;
        } else {
            value = 0;
        }
        output->value_030 = (f32)(value >> 1);

        type = NODE(OBJECT(root->output[0]))->type;
        if (type > 0x12) {
            value = NODE(OBJECT(root->output[0]))->value_04C;
        } else {
            value = 0;
        }
        output->value_034 = (f32)(value >> 1);

        type = NODE(OBJECT(root->output[0]))->type;
        if (type > 0x12) {
            value = NODE(OBJECT(root->output[0]))->value_04C;
        } else {
            value = 0;
        }
        output->value_038 = (f32)(value >> 1);

        type = NODE(OBJECT(root->output[0]))->type;
        if (type > 0x11) {
            value = NODE(OBJECT(root->output[0]))->value_048;
        } else {
            value = 0;
        }
        output->value_03C = (f32)(value >> 1);

        type = NODE(OBJECT(root->output[0]))->type;
        if (type > 0x11) {
            value = NODE(OBJECT(root->output[0]))->value_048;
        } else {
            value = 0;
        }
        output->value_040 = (f32)(value >> 1);

        type = NODE(OBJECT(root->output[1]))->type;
        if (type > 0x12) {
            value = NODE(OBJECT(root->output[1]))->value_04C;
        } else {
            value = 0;
        }
        output->value_044 = (f32)(value >> 1);

        type = NODE(OBJECT(root->output[1]))->type;
        if (type > 0x12) {
            value = NODE(OBJECT(root->output[1]))->value_04C;
        } else {
            value = 0;
        }
        output->value_048 = (f32)(value >> 1);

        type = NODE(OBJECT(root->output[1]))->type;
        if (type > 0x11) {
            value = NODE(OBJECT(root->output[1]))->value_048;
        } else {
            value = 0;
        }
        output->value_04C = (f32)(value >> 1);

        type = NODE(OBJECT(root->output[1]))->type;
        if (type > 0x11) {
            value = NODE(OBJECT(root->output[1]))->value_048;
        } else {
            value = 0;
        }
        output->value_050 = (f32)(value >> 1);
    }
}

/* --- 0x80154B04: frees the timed-entry queue state and clears its pointer --- */

/* Frees the timed-entry queue state and clears its pointer. */
void ship_timed_queue_free(void) {
    if (ship_combo_queue != 0) {
        arena_free_list0_clone(ship_combo_queue);
        ship_combo_queue = 0;
    }
}

/* --- 0x80154B38: allocates and zeroes the 0x1D8-byte timed-entry queue state --- */

/* Allocates and zeroes the 0x1D8-byte timed-entry queue state. */
void ship_timed_queue_allocate(void) {
    void* allocation = arena_allocate_tracked(0x1D8);
    ship_combo_queue = allocation;
    memset(allocation, 0, 0x1D8);
}

/* --- 0x80154B6C: count down the ten queued combinations and start those due --- */

/*
 * ship_combination_queue_step: count down the ten queued combinations and start those due.
 *
 * Game: for each active slot of ship_combo_queue decrements its timer and, when it passes zero and
 *   rumble is available, calls ship_combination_start with its value.
 * In: none.
 * Out: none.
 * Side effects: writes the queue; starts rumble.
 * Confirmed: read from the code; not traced in a run
 */
void ship_combination_queue_step(void) {
    ShipCombinationQueueStepState *state = (*(ShipCombinationQueueStepState * *)&ship_combo_queue);
    s32 i;
    ShipCombinationQueueStepSlot *slot;
    FieldScriptState *global;

    if (state == 0) {
        return;
    }

    state->count = 0;
    slot = state->slots;
    global = &field_script_state;
    for (i = 0; i < 10; i++, slot++) {
        if (slot->active != 0) {
            slot->timer--;
            if (slot->timer < 0) {
                if (rumble_channel_available(rumble_default_channel()) != 0) {
                    ship_combination_start(slot->value);
                    if (global->mode != 0) {
                        global->mode = 4;
                    }
                }
                slot->active = 0;
                slot->value = 0;
                slot->timer = 0;
            }
        }
    }
}

/* --- 0x80154C34: queue a combination in the first free slot of ten --- */

/*
 * ship_combination_queue_add: queue a combination in the first free slot of ten.
 *
 * Game: takes the first inactive slot of the queue at ship_combo_queue; a value of 72 or more becomes
 *   1, and a value of 0 or less leaves the slot free. The slot's timer is the delay plus the
 *   number already queued, so entries queued together start one after another
 *   (ship_combination_queue_step counts them down).
 * In: the combination value, the delay.
 * Out: none.
 * Side effects: fills a slot and increments the queue count; nothing when the queue is absent or
 *   full.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void ship_combination_queue_add(s32 value, s32 timer) {
    ShipCombinationQueueStepState *state = (*(ShipCombinationQueueStepState * *)&ship_combo_queue);
    ShipCombinationQueueStepSlot *slot;
    s32 i;

    if (state == 0) {
        return;
    }

    slot = state->slots;
    for (i = 0; i < 10; i++, slot++) {
        if (slot->active == 0) {
            if (value >= 72) {
                value = 1;
            }
            if (value <= 0) {
                slot->active = 0;
                return;
            }
            slot->active = 1;
            slot->value = value;
            if ((*(ShipCombinationQueueStepState * *)&ship_combo_queue)->count != 0) {
                slot->timer = (*(ShipCombinationQueueStepState * *)&ship_combo_queue)->count + timer;
            } else {
                slot->timer = timer;
            }
            (*(ShipCombinationQueueStepState * *)&ship_combo_queue)->count++;
            return;
        }
    }
}

/* --- 0x80154CC4: start a command combination (rumble) --- */

#define s_records ship_combination_pool.records

#define s_input ship_combination_pool.input

#define s_rows ship_combination_pool.rows

#define s_selection ship_combination_pool.selection

/*
 * Departure from the decomp: the decomp unit includes a header generated from the retail image
 * (generated/battle_802E6B30.h) for its four .data tables, pooled at the unit's section
 * base ship_combination_pool (0x3C0 bytes); the port has no such header, so the unit was a trap.
 * Here the pool is read in the retail image: it is declared with its real type (the
 * 44 {s32, s32, s32} records at +0x000, then the s8 input [72][3] at +0x210, rows
 * [24][3] at +0x2E8 and selection [72][2] at +0x330, as config/GEAE8P/generated_data.json
 * lays them out), so config/retail_data.json swaps the records as words in place and
 * leaves the byte maps alone. No pointers, so the pool keeps retail layout.
 * The queue state ship_combo_queue (ship_timed_queue_allocate's zeroed 0x1D8-byte heap block) holds no
 * pointers; this unit reads its +0x00 flag and +0x06 repeat count.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0005 (retail data loaded from the disc, laid out by declared type).
 *
 * Builds a four-step combination for `index`: three records s_records[input[k]] and
 * three pairs from the two rows s_selection picks, the fourth step zeroed; starts it
 * (ship_combination_start_input_queue) when the queue is idle, otherwise continues it on the first repeat
 * (ship_timed_queue_merge_track) and counts the repeats.
 */

/* The unit's .data pool in the retail image (generated_data.json battle_802E6B30.h). */

/*
 * ship_combination_start: starts a ship-battle command combination (its rumble pattern).
 *
 * Game: a four-step combination built for a ship-battle command (inferred: PR #88 ported it
 *   as one of the ship-battle commands' units), which ends up as a controller rumble pattern
 *   (ship_timed_queue_task_create, ship_rumble_sequence_step). Which command uses it is not recorded.
 * In: index, the combination; the pool ship_combination_pool (records, input, rows and selection
 *   tables); the queue state ship_combo_queue (+0x00 flag, +0x06 repeats).
 * Out: nothing.
 * Side effects: starts it (ship_combination_start_input_queue) when the queue is idle, otherwise continues it
 *   (ship_timed_queue_merge_track) and counts the repeats.
 * Confirmed: read from code; ported from a trap unit in PR #88 (the development notes,
 *   "Check config/units.json for trap units before a new area"). Not recorded as run.
 */
void ship_combination_start(s32 index)
{
    const s8 *input = s_input[index];
    const s8 *row0;
    const s8 *row1;
    Triplet triplet_buffer[4];
    Pair pair_buffer[4];
    Triplet *triplets = triplet_buffer;
    Pair *pairs = pair_buffer;

    triplets[0] = s_records[input[0]];
    row0 = s_rows[s_selection[index][0]];
    row1 = s_rows[s_selection[index][1]];
    pairs[0].first = row0[0];
    pairs[0].second = row1[0];
    triplets[1] = s_records[input[1]];
    pairs[1].first = row0[1];
    pairs[1].second = row1[1];
    triplets[2] = s_records[input[2]];
    pairs[2].first = row0[2];
    pairs[2].second = row1[2];
    triplets[3].first = 0;
    triplets[3].second = 0;
    triplets[3].timer = 0;
    pairs[3].first = 0;
    pairs[3].second = 0;

    if ((*(ShipComboQueue * *)&ship_combo_queue)->count_00 == 0) {
        (*(ShipComboQueue * *)&ship_combo_queue)->count_00 = 1;
        ship_combination_start_input_queue(triplets, pairs);
    } else {
        if ((*(ShipComboQueue * *)&ship_combo_queue)->counter == 0) {
            ship_timed_queue_merge_track(triplets, pairs);
        }
        (*(ShipComboQueue * *)&ship_combo_queue)->counter++;
    }
}

/* --- 0x80154E54: merge an input track into the timed entry list --- */

static inline s8 merge_first(int old_wide, int incoming_wide)
{ s8 old = (s8)old_wide; s8 incoming = (s8)incoming_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 average;
    if (old <= 0) return incoming;
    if (incoming <= 0) return old;
    average = (old + incoming) >> 1;
    if (old > incoming) incoming = old;
    incoming = average + (incoming >> 1);
    if (incoming > 7) incoming = 7;
    return incoming;
}
static inline s8 merge_second(int old_wide, int incoming_wide, int first_wide)
{ s8 old = (s8)old_wide; s8 incoming = (s8)incoming_wide; s8 first = (s8)first_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 merged;
    if (old <= 0) return incoming;
    if (incoming <= 0) return old;
    merged = ((old + incoming) >> 1) - (first * 4);
    if (merged < 15) merged = 15;
    return merged;
}
/*
 * ship_timed_queue_merge_track: merge an input track into the timed entry list.
 *
 * Game: merges (first, second, duration) values into the 31-entry list of ship_combo_queue and
 *   compacts equal neighbours.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the list.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_timed_queue_merge_track(Triplet *triplets, Pair *pairs)
{
    Entry local[31];
    Pair *pair_destination;
    Entry *source;
    Pair *pair_source;
    s16 i;
    s16 j;
    Entry *destination;
    u16 index;
    u16 elapsed;

    elapsed = (*(ShipTimedQueueMergeTrackState * *)&ship_combo_queue)->elapsed;
    index = (*(ShipTimedQueueMergeTrackState * *)&ship_combo_queue)->index;
    destination = local;
    source = (*(ShipTimedQueueMergeTrackState * *)&ship_combo_queue)->entries;
    for (i = 0; i < 31; i++, source++, destination++) {
        if (source->timer == 0) {
            destination->first = 0;
            destination->second = 0;
            destination->timer = 0;
            break;
        }
        *destination = *source;
    }
    for (j = 0; j < 31 - i; j++, destination++) {
        destination->first = 0;
        destination->second = 0;
        destination->timer = 0;
    }
    source = &local[index];
    destination = (*(ShipTimedQueueMergeTrackState * *)&ship_combo_queue)->entries;
    pair_destination = (*(ShipTimedQueueMergeTrackState * *)&ship_combo_queue)->pairs;
    source->timer -= elapsed;
    if (source->timer == 0) source = &local[index + 1];
    for (i = 0; i < 31; i++, destination++, pair_destination++) {
        u16 old_timer;
        s32 input_timer;
        destination->first = merge_first(source->first, (s8)triplets->first);
        destination->second = merge_second(source->second, (s8)triplets->second, destination->first);
        old_timer = source->timer;
        pair_destination->first = pairs->first;
        pair_destination->second = pairs->second;
        input_timer = triplets->timer;
        if (old_timer == input_timer) {
            destination->timer = old_timer;
            source++;
            triplets++;
            pairs++;
        } else if (old_timer == 0) {
            destination->timer = input_timer;
            break;
        } else if (input_timer == 0) {
            destination->timer = old_timer;
            break;
        } else if (old_timer <= input_timer) {
            triplets->timer = input_timer - old_timer;
            destination->timer = old_timer;
            source++;
        } else {
            destination->timer = input_timer;
            pairs++;
            triplets++;
            source->timer = old_timer - input_timer;
        }
    }
    destination++;
    source++;
    for (j = 0; j < 31 - i; j++, source++, destination++) {
        if (source->timer == 0) {
            destination->first = 0;
            destination->second = 0;
            destination->timer = 0;
            break;
        }
        *destination = *source;
    }
    destination = (*(ShipTimedQueueMergeTrackState * *)&ship_combo_queue)->entries;
    pair_destination = (*(ShipTimedQueueMergeTrackState * *)&ship_combo_queue)->pairs;
    source = destination + 1;
    pair_source = pair_destination + 1;
    for (i = 0; i < 31; i++) {
        if (destination->timer == 0) break;
        if (destination->first == source->first && destination->second == source->second) {
            destination->timer += source->timer;
            source++;
            pair_source++;
        } else {
            destination[1].first = source->first;
            destination[1].second = source->second;
            destination[1].timer = source->timer;
            destination++;
            source++;
            pair_destination[1].first = pair_source->first;
            pair_destination[1].second = pair_source->second;
            pair_destination++;
            pair_source++;
        }
    }
}

/* --- 0x8015519C: start a combination's input queue --- */

/*
 * Departure from the decomp. The decomp passes the caller's triplet and pair buffers (ship_combination_start's stack
 * arrays) as s32 and hands them on to ship_timed_queue_task_create, which is defined taking pointers.
 * On the host a stack address does not fit 32 bits, so they are taken and passed as
 * pointers here; the owner handle from rumble_default_channel stays an int, passed in
 * ship_timed_queue_task_create's pointer parameter as on retail.
 * Port rule: preserve retail ABI and data assumptions.
 */

/*
 * ship_combination_start_input_queue: starts a ship-battle command combination's input queue.
 *
 * Game: the rumble side of a ship-battle command combination (ship_combination_start; inferred).
 * In: first and second, ship_combination_start's stack triplet and pair buffers.
 * Out: nothing.
 * Side effects: registers the entries (rumble_default_channel) and builds the rumble payload
 *   (ship_timed_queue_task_create).
 * Confirmed: read from code; the decomp took the buffers as s32, found when porting
 *   ship_combination_start (PR #88; the development notes, "Check config/units.json for trap units").
 */
void ship_combination_start_input_queue(const void *first, const void *second)
{
    ShipCombinationStartInputQueueEntry *entry = (*(ShipCombinationStartInputQueueState * *)&ship_combo_queue)->entries_14;
    ShipCombinationStartInputQueuePair *pair = (*(ShipCombinationStartInputQueueState * *)&ship_combo_queue)->pairs_90;
    ShipCombinationStartInputQueuePair *source_pair;
    ShipCombinationStartInputQueueEntry *source_entry;
    ShipCombinationStartInputQueueSource *source;
    s32 i;
    s32 unused;

    if (*(u32 *)(event_flag_bits + 0x88) & 0x10) {
        source = ((ShipCombinationStartInputQueueSource *)TASK_SLOT0(((SkiesTask * (*)(void *, const void *, const void *))ship_timed_queue_task_create)((void *)(long)((s32 (*)(ShipCombinationStartInputQueueEntry *, s32, ShipCombinationStartInputQueuePair *))rumble_default_channel)(entry, unused, pair), first, second)));
        source_entry = source->entries_24;
        source_pair = source->pairs_A0;
        for (i = 0; i < 0x1F; i++) {
            entry->kind_00 = source_entry->kind_00;
            entry->level_01 = source_entry->level_01;
            entry->id_02 = source_entry->id_02;
            pair->first_00 = source_pair->first_00;
            pair->second_04 = source_pair->second_04;
            if (entry->id_02 == 0) {
                break;
            }
            entry++;
            source_entry++;
            pair++;
            source_pair++;
        }
    } else {
        ShipCombinationStartInputQueueEntry *clear = (*(ShipCombinationStartInputQueueState * *)&ship_combo_queue)->entries_14;
        ShipCombinationStartInputQueuePair *zero = (*(ShipCombinationStartInputQueueState * *)&ship_combo_queue)->pairs_90;

        for (i = 0; i < 0x1F; i++, clear++, zero++) {
            clear->kind_00 = 0;
            clear->level_01 = 0;
            clear->id_02 = 0;
            zero->first_00 = 0;
            zero->second_04 = 0;
        }
        (*(ShipCombinationStartInputQueueState * *)&ship_combo_queue)->count_00 = 0;
    }
}

/* --- 0x801552B0: create the timed queue's owner and payload --- */

/*
 * ship_timed_queue_task_create: create the timed queue's owner and payload.
 *
 * Game: allocates the 0x28-byte owner and 0x198-byte payload, copies the 31 records and publishes
 *   the current entry; a failed allocation marks the state.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: allocates.
 * Confirmed: read from the decompiled source; not traced in a run
 */
Owner *ship_timed_queue_task_create(void *owner, const InputTriplet *triplets,
                   const InputPair *pairs) {
    Owner *result;
    void *raw_payload;
    s32 count;
    Payload *payload;
    QueueEntry *destination;
    InputPair *pair_destination;

    if (rumble_channel_available((s32)(__UINTPTR_TYPE__)owner) == 0) {
        return 0;
    }

    result = task_create_payload_after_parent(task_layer6, ship_rumble_sequence_step, 0x28);
    if (result == 0) {
        return 0;
    }

    raw_payload = arena_allocate_counted_list0(1, 0x198);
    result->payload = raw_payload;
    if (raw_payload == 0) {
        result->flags |= 0x40;
        return 0;
    }

    payload = result->payload;
    payload->owner = (u32)(__UINTPTR_TYPE__)owner;
    payload->index = 0;
    payload->field_0C = 0;
    payload->field_04 = 0;
    for (count = 0, destination = payload->entries,
         pair_destination = payload->pairs;
         count < 31; count++) {
        destination->first = (u8)triplets->first;
        destination->second = (u8)triplets->second;
        destination->timer = (u16)triplets->timer;
        pair_destination->first = pairs->first;
        pair_destination->second = pairs->second;
        if (destination->timer == 0) {
            payload->field_10 = (s32)(signed char)destination->second;
            payload->count = (u16)(count + 1);
            break;
        }
        destination++;
        triplets++;
        pair_destination++;
        pairs++;
    }

    if (count >= 31) {
        destination[-1].timer = 0;
        payload->count = 31;
        payload->field_10 = (s32)(signed char)destination[-1].second;
    }

    payload->active = 1;
    payload->field_1D = 0;
    payload->field_20 = 0;
    payload->current_first = payload->entries[0].first;
    payload->current_second = payload->entries[0].second;
    return result;
}

/* --- 0x80155438: step a rumble sequence task --- */

/*
 * Departure from the decomp: the 0x198-byte
 * rumble payload ship_timed_queue_task_create allocates keeps the retail layout that ship_timed_queue_task_create and
 * ship_timed_queue_take_into_payload declare: the channel word at +0x00, counter +0x04, entry index +0x08,
 * packet +0x1C, 31 entries from +0x24 and 31 pairs from +0xA0. The decomp declares the
 * channel as `void *`, which on a 64-bit host moves every later field by 4 bytes, so
 * this unit read the counter, entries and pairs 4 bytes from where they are written.
 * The channel is a pad number (ship_timed_queue_task_create stores it as a u32; rumble_channel_available compares it
 * with 0), so it is a 32-bit word, converted to the callees' pointer parameter.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Per frame: publishes progress to the shared queue (ship_timed_queue_take_into_payload), takes the entry's
 * pair, flips the level's sign off the pair's first period and gates the packet by its
 * second, re-sends the rumble packet, advances to the next entry on its duration
 * boundary and loops up to the loop limit; at the end stops the motor, frees the
 * payload, kills the task and clears the shared queue's entries.
 */

void ship_rumble_sequence_step(ShipRumbleSequenceStepObj *obj) {
    ShipRumbleSequenceStepState *state = obj->state;
    u32 counter;
    u32 duration;
    s32 i;
    ShipRumbleSequenceStepEntry *entry;
    InputPair *pair;

    ship_timed_queue_take_into_payload(state);
    state->field14 = state->pairs[state->entry_index].first;
    state->field18 = state->pairs[state->entry_index].second;
    state->counter++;
    duration = state->entries[state->entry_index].duration + 1;
    counter = state->counter;

    if (counter % duration != 0) {
        if (state->field14 != 0) {
            if (counter % state->field14 != 0) {
                state->entries[state->entry_index].first *= -1;
            }
        }
        if (state->field18 != 0) {
            u32 remainder = state->counter % state->field18;
            if (remainder < state->field18 / 2) {
                return;
            }
        }
        rumble_apply_packet((void *)(__INTPTR_TYPE__)state->handle, (s8 *)&state->unk1C);
    } else {
        state->entry_index++;
        if (state->entries[state->entry_index].duration == 0) {
            state->loop_count++;
            if (state->loop_count >= state->loop_limit) {
                rumble_stop_and_clear((void *)(__INTPTR_TYPE__)state->handle);
                if (obj->state != 0) {
                    arena_free_list0(obj->state);
                    obj->state = 0;
                }
                obj->flags18 |= 0x40;
                entry = (*(ShipRumbleSequenceStepGlobal * *)&ship_combo_queue)->entries;
                pair = (*(ShipRumbleSequenceStepGlobal * *)&ship_combo_queue)->pairs;
                for (i = 31; i != 0; i--) {
                    entry->first = 0;
                    entry->second = 0;
                    entry->duration = 0;
                    pair->first = 0;
                    pair->second = 0;
                    entry++;
                    pair++;
                }
                (*(ShipRumbleSequenceStepGlobal * *)&ship_combo_queue)->field00 = 0;
                return;
            }
            state->entry_index = 0;
        }
        rumble_apply_packet((void *)(__INTPTR_TYPE__)state->handle, (s8 *)&state->unk1C);
        state->counter = 0;
        state->active0 = state->entries[state->entry_index].first;
        state->active1 = state->entries[state->entry_index].second;
    }
}

/* --- 0x80155624: move the active queue into the payload --- */

/* Publishes a playback state's progress to the shared queue and, when the
 * queue has a pending list (field_06), reloads the 31 entries from it and
 * restarts playback at entry 0. */
/*
 * ship_timed_queue_take_into_payload: move the active queue into the payload.
 *
 * Game: copies the 31 entries, clears expired ones, transfers the index and timing and resets the
 *   shared queue.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the payload and queue.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_timed_queue_take_into_payload(ShipTimedQueueTakeIntoPayloadPayload *payload) {
    u32 field_04;
    u16 index;
    s32 i;
    s32 count;
    QueueState *state;
    QueueEntry *src;
    QueueEntry *dst;

    field_04 = payload->field_04;
    (*(QueueState * *)&ship_combo_queue)->field_08 = field_04;
    index = payload->index;
    (*(QueueState * *)&ship_combo_queue)->field_0C = index;
    index = payload->index;
    (*(QueueState * *)&ship_combo_queue)->field_0E = payload->entries[index].timer;

    state = (*(QueueState * *)&ship_combo_queue);
    if (state->field_06 == 0) {
        return;
    }

    count = 0;
    src = state->entries;
    dst = payload->entries;
    for (i = 0; i < 31; i++) {
        *dst = *src;
        /* durations above 180 terminate the list */
        if (src->timer > 0xB4) {
            src->timer = 0;
        }
        if (src->timer == 0) {
            break;
        }
        count++;
        dst++;
        src++;
    }

    /* retail quirk: dst never advances, so only the stop entry is cleared */
    for (i = 0; i < 31 - count; i++) {
        dst->first = 0;
        dst->second = 0;
        dst->timer = 0;
    }

    payload->field_04 = 0;
    (*(QueueState * *)&ship_combo_queue)->field_08 = 0;
    payload->index = 0;
    (*(QueueState * *)&ship_combo_queue)->field_0C = 0;
    payload->current_first = payload->entries[0].first;
    payload->current_second = payload->entries[0].second;
    (*(QueueState * *)&ship_combo_queue)->field_06 = 0;
}

/* --- 0x801557A8: refresh a table record and publish four of its fields as bytes --- */

/*
 * ship_table_record_refresh_bytes: refresh a table record and publish four of its fields as bytes.
 *
 * Game: copies the selected 0x58-byte record (ship_table_record_copy_to_live) and stores four scalars as byte state.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_table_record_refresh_bytes(s32 table_index, s32 record_index) {
    ShipRouteRecord *record;

    ship_table_record_copy_to_live(table_index, record_index);
    record = (ShipRouteRecord *)((u8 *)ship_route_table[table_index].records +
                        record_index * 0x58);
    ship_grid_store_four_bytes(table_index, record_index,
                (s32)record->value_34,
                (s32)record->value_38,
                (s32)record->value_3C,
                (s32)record->value_40);
}

/* --- 0x80155848: reapply an active entry's three stored associations --- */

/*
 * ship_association_reapply: reapply an active entry's three stored associations.
 *
 * Game: links index 0 and the following values through ship_link_to_route; inactive entries do
 *   nothing.
 * In: the index.
 * Out: none.
 * Side effects: as the callee.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_association_reapply(s32 index)
{
    ShipAssociationReapplyEntry *entry = &(*(ShipAssociationReapplyEntry * *)&ship_associations)[index];

    if (entry->active != 0) {
        ship_link_to_route(0, entry->firstValue);
        ship_link_to_route((u16)entry->thirdIndex, entry->secondValue);
        ship_scene_bind_camera_path_ships(0x7FFFFFFF, entry->thirdValue);
    }
}

/* --- 0x801558B0: script consumer: store one association record --- */

/* Script consumer (script_op_ship_association): stores four words into association record
 * input->index (unchecked, 32 records) and marks it active. */
/*
 * ship_script_store_association: script consumer: store one association record.
 *
 * Game: copies the four words into ship_associations[index] and marks it active.
 * In: the input.
 * Out: none.
 * Side effects: writes ship_associations.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_script_store_association(ShipScriptStoreAssociationInput *input) {
    ShipScriptStoreAssociationEntry *entry = &(*(ShipScriptStoreAssociationEntry * *)&ship_associations)[input->index];

    entry->words[0] = input->words[0];
    entry->words[1] = input->words[1];
    entry->words[2] = input->words[2];
    entry->words[3] = input->words[3];
    entry->active = 1;
}

/* --- 0x801558EC: free the association array --- */

/*
 * ship_association_array_free: free the association array.
 *
 * Game: releases ship_associations.
 * In: none.
 * Out: none.
 * Side effects: frees.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_association_array_free(void) {
    arena_free_list0_clone(ship_associations);
}

/* --- 0x80155910: allocates and zeroes the 32-record (0x280-byte) association array --- */

/* Allocates and zeroes the 32-record (0x280-byte) association array. */
void ship_association_array_allocate(void) {
    void* allocation = arena_allocate_tracked(0x280);
    ship_associations = allocation;
    memset(allocation, 0, 0x280);
}

/* --- 0x80155944: script consumer: fill an entry of the camera table --- */

/* Script consumer (script_op_ship_camera_table): forwards the decoded block to ship_camera_table_entry_configure.
 * */
/*
 * ship_script_configure_camera_table: script consumer: fill an entry of the camera table.
 *
 * Departure from the decomp: the parameter is the pointer it is; the decomp's int loses the
 * address's upper half on a 64-bit host (the Mac's compiler happened to keep it).
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Game: calls ship_camera_table_entry_configure(ship_camera_table_entries, block) with the decoded 25-integer block.
 * In: the block.
 * Out: none.
 * Side effects: writes the table.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_script_configure_camera_table(void *block) {
    ship_camera_table_entry_configure(ship_camera_table_entries, block);
}

/* --- 0x8015596C: script consumer: register an auto-camera record --- */

/* Script consumer (script_op_ship_auto_camera): registers an auto-camera record through
 * ship_camera_state_register. */
/*
 * ship_script_register_auto_camera: script consumer: register an auto-camera record.
 *
 * Departure from the decomp: the parameter is the pointer it is; the decomp's int loses the
 * address's upper half on a 64-bit host (the Mac's compiler happened to keep it).
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Game: calls ship_camera_state_register(ship_auto_camera_table, block) with the decoded 14-integer block.
 * In: the block.
 * Out: none.
 * Side effects: writes the camera state.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_script_register_auto_camera(void *block) {
    ship_camera_state_register(ship_auto_camera_table, block);
}

/* --- 0x80155994: script consumer: configure a basic-camera slot --- */

/* Script consumer (script_op_ship_basic_camera): configures a basic-camera slot through
 * ship_camera_slot_dispatch_checked. */
/*
 * ship_script_configure_basic_camera: script consumer: configure a basic-camera slot.
 *
 * Departure from the decomp: the parameter is the pointer it is; the decomp's int loses the
 * address's upper half on a 64-bit host (the Mac's compiler happened to keep it).
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Game: calls ship_camera_slot_dispatch_checked(ship_camera_slots, block).
 * In: the block.
 * Out: none.
 * Side effects: writes the camera slot.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_script_configure_basic_camera(void *block) {
    ship_camera_slot_dispatch_checked(ship_camera_slots, block);
}

/* --- 0x801559BC: decode a float-argument command and dispatch it --- */

/*
 * ship_script_float_command_dispatch: decode a float-argument command and dispatch it.
 *
 * Game: copies the 128-word template, decodes the counted floats and calls the handler of
 *   ship_script_float_handlers the first value selects.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: as the handler.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_script_float_command_dispatch(u8 *cursor)
{
    u8 *startCursor;
    ShipScriptFloatCommandDispatchRecord record;
    s32 i;
    s32 count;

    record = ship_float_command_records;
    startCursor = cursor;
    cursor = startCursor + 4;
    count = *(s32 *)startCursor;

    for (i = 0; i < count; i++) {
        *(f32 *)&record.words[i] = script_eval_expression(&cursor);
    }

    ship_script_float_handlers[(s32)*(f32 *)&record.words[0]](count - 1, &record.words[1]);
}

/* --- 0x80155A88: empty handler of float commands 0 and 3 --- */

/* Empty script command handler (slots 0 and 3 of ship_script_float_handlers). */
/*
 * ship_script_float_command_empty: empty handler of float commands 0 and 3.
 *
 * Game: does nothing.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_script_float_command_empty(void) {
}

/* --- 0x80155A8C: clear a 20-byte record --- */

void *memset(void *dest, int value, unsigned int n);

/*
 * ship_record20_clear: clear a 20-byte record.
 *
 * Game: zero-fills it.
 * In: the record.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_record20_clear(void *dest) {
    memset(dest, 0, 0x14);
}

/* --- 0x80155AB4: takes the prepared PCM stream for sound `stream_number` from the one-entry ring and starts it --- */

/* Takes the prepared PCM stream for sound `stream_number` from the one-entry ring and
 * starts it; returns its handle, or 0 on a sequence mismatch. */
void *ship_pcm_stream_take_and_start(int stream_number) {
    ShipPcmStreamTakeAndStartEntry *entry = &ship_pcm_streams[ship_pcm_stream_take_index];

    if (entry->field_0 != stream_number) {
        /* "SE preparation sequence miss %d" */
        ship_diagnostic_format(ship_se_prepare_miss_message, stream_number);
        return 0;
    }

    if (entry->field_4 != 0) {
        /* audio_stream_always_ready always returns 1 in retail: dead path */
        if (audio_stream_always_ready(entry->field_4) == 0) {
            sound_request_stop_by_id(entry->field_4);
            ship_diagnostic_format(ship_se_preparing_message, stream_number);
            return 0;
        }
        audio_stream_start_by_handle(entry->field_4);
    }

    /* ring of one entry: the index always wraps to 0 */
    ship_pcm_stream_take_index++;
    if (ship_pcm_stream_take_index >= 1) {
        ship_pcm_stream_take_index = 0;
    }

    return entry->field_4;
}

/* --- 0x80155B78: prepare a PCM sound stream by file number --- */

/* Prepares the PCM stream "/SOUND/f71000NNs.p04" (NN = stream_number % 100) in the
 * one-entry ring, replacing any previous handle. Returns 1 on success. */
int ship_pcm_stream_prepare(int stream_number) {
    ShipPcmStreamPrepareSoundPath path;
    ShipPcmStreamTakeAndStartEntry *entry = &ship_pcm_streams[ship_pcm_stream_prepare_index];

    path.words[0] = ship_pcm_stream_path.words[0];
    path.words[1] = ship_pcm_stream_path.words[1];
    path.words[2] = ship_pcm_stream_path.words[2];
    path.words[3] = ship_pcm_stream_path.words[3];
    path.words[4] = ship_pcm_stream_path.words[4];
    path.byte_14 = ship_pcm_stream_path.byte_14;

    if (entry->field_4 != 0) {
        sound_request_stop_by_id(entry->field_4);
        entry->field_4 = 0;
    }

    entry->field_0 = stream_number;

    /* overwrite the two digits after "/SOUND/f71000" */
    ((char *)&path)[13] = ((stream_number % 100) / 10) + '0';
    ((char *)&path)[14] = (stream_number % 10) + '0';

    entry->field_4 = audio_stream_request_mode1_large(2, 0x5622, 2, 0, 0, 0, &path);
    if (entry->field_4 == 0) {
        /* printf: "sndPCMReq handle unavailable %s" */
        fn_8025CCF8(ship_pcm_handle_error, &path);
        return 0;
    }

    ship_pcm_stream_prepare_index++;
    if (ship_pcm_stream_prepare_index >= 1) {
        ship_pcm_stream_prepare_index = 0;
    }

    return 1;
}

/* --- 0x80155CD8: release the current stream handle --- */

/*
 * ship_pcm_stream_release_current: release the current stream handle.
 *
 * Game: stops the stream of ship_pcm_streams[ship_pcm_stream_prepare_index] when its handle is set and clears it.
 * In: none.
 * Out: none.
 * Side effects: stops a stream.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
int ship_pcm_stream_release_current(void)
{
    ShipPcmStreamReleaseCurrentEntry *entry = &((ShipPcmStreamReleaseCurrentEntry *)&ship_pcm_streams)[ship_pcm_stream_prepare_index];

    if (entry->handle != 0) {
        sound_request_stop_by_id(entry->handle);
        entry->handle = 0;
    }
}

/* --- 0x80155D28: empty subsystem hook (shutdown) --- */

/* Empty subsystem hook (segment-end shutdown sequence). */
/*
 * ship_sound_hook_shutdown_empty: empty subsystem hook (shutdown).
 *
 * Game: does nothing.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_sound_hook_shutdown_empty(void) {
}

/* --- 0x80155D2C: reset the stream slot and its two counters --- */

/*
 * ship_pcm_stream_slot_reset: reset the stream slot and its two counters.
 *
 * Game: clears the entry, zeroes both counters and stores -1 as the entry's id.
 * In: none.
 * Out: none.
 * Side effects: writes the slot.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_pcm_stream_slot_reset(void) {
    ShipPcmStreamTakeAndStartEntry *entry;

    memset(ship_pcm_streams, 0, sizeof(ship_pcm_streams[0]));
    ship_pcm_stream_prepare_index = 0;
    ship_pcm_stream_take_index = 0;
    ship_pcm_streams[ship_pcm_stream_prepare_index].field_0 = -1;
    entry = &ship_pcm_streams[ship_pcm_stream_prepare_index];
    entry->field_4 = 0;
}

/* --- 0x80155D74: stops and clears the multi-SE handle --- */

/* Stops and clears the multi-SE handle (ship_multi_se_state->field_C). */
void ship_multi_se_stop(void) {
    ShipMultiSeState *state = (*(ShipMultiSeState * *)&ship_multi_se_state);
    void *field_C = state->sound;

    if (field_C != 0) {
        sound_request_stop_by_id(field_C);
        state->sound = 0;
    }
}

/* --- 0x80155DB4: starts multi-SE `sequence` from bank `effect` once the bank has finished loading --- */

/* Starts multi-SE `sequence` from bank `effect` once the bank has finished
 * loading. Returns the handle, or 0 on a bank mismatch or while loading. */
void *ship_multi_se_start(int effect, int sequence) {
    ShipMultiSeState *state = ship_multi_se_state;

    if (state->group != effect) {
        /* "MLT SE preparation miss Bank=%d No=%d" */
        ship_diagnostic_record(ship_multi_se_prepare_miss, effect, sequence);
        return 0;
    }

    if (state->loading != 0) {
        if (sound_track_none_loading(&state->field_10_18) != 0) {
            state->loading = 0;
        } else {
            return 0;
        }
    }

    state->sound = sound_effect_play_kind15((s8)effect, (s8)sequence);
    return state->sound;
}

/* --- 0x80155E60: select the ship battle sound bank and start loading it --- */

/*
 * Selects the ship-battle sound bank "/SOUND/F<group>000<nn>.mlt" and starts
 * loading it when (group, number) differs from the cached pair.
 */
/*
 * ship_sound_bank_select: select the ship battle sound bank and start loading it.
 *
 * Game: stores group and number in ship_multi_se_state and loads the bank when the selection changed.
 * In: group, number.
 * Out: none.
 * Side effects: loads a bank.
 * Confirmed: with the template swapped as words, runs of battles 506, 530, 545 and 547 asked the disc
 *   for UOS/F/DN3003.info (2026-12-24, the development notes); its layout is curated as bytes
 */
void ship_sound_bank_select(int group, int number) {
    ShipSoundBankSelectSoundPath path = ship_sound_bank_path;
    ShipMultiSeState *state = ship_multi_se_state;

    if (state->group != group || state->number != number) {
        state->group = group;
        state->number = number;

        /* Template "/SOUND/F3000012.mlt": byte 8 = group digit, 13..14 = number % 100. */
        path.bytes[8] = group + '0';
        path.bytes[13] = ((number % 100) / 10) + '0';
        path.bytes[14] = (number % 10) + '0';

        sound_track_start_loading(&path);
        fn_8025F120(state->field_10_18, &path);
        /* Load pending; ship_multi_se_start waits for it before playing. */
        state->loading = 1;
    }
}

/* --- 0x80155F5C: frees the ship-battle sound bank state (the pointer is left dangling) --- */

/*
 * Frees the ship-battle sound bank state (the pointer is left dangling).
 */
void ship_sound_bank_free_state(void) {
    arena_free_list0_clone((*(void * *)&ship_multi_se_state));
}

/* --- 0x80155F80: allocate and reset the sound bank state --- */

/*
 * Allocates the 0x90-byte sound bank state and invalidates the cached
 * group/number (-1) so the first ship_sound_bank_select call always loads.
 */
/*
 * ship_sound_bank_allocate_state: allocate and reset the sound bank state.
 *
 * Game: allocates 0x90 bytes into ship_multi_se_state, clears them and sets group and number to -1.
 * In: none.
 * Out: none.
 * Side effects: allocates.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_sound_bank_allocate_state(void) {
    ShipMultiSeState *state;

    ship_multi_se_state = arena_allocate_counted_flagged_list0(1, 0x90);
    ((void * (*)(void *, int, skies_size_t))memset)(ship_multi_se_state, 0, 0x90);

    state = ship_multi_se_state;
    state->number = -1;
    state->group = -1;
    state->loading = 0;
}

/* --- 0x80155FD0: stops an effect slot's sound handle through sound_handle_stop --- */

/*
 * Stops an effect slot's sound handle through sound_handle_stop.
 */
void ship_effect_slot_stop_sound(unsigned int handle) {
    sound_handle_stop(handle);
}

/* --- 0x80155FF0: post a sound event --- */

/*
 * ship_sound_event_post: play a ship battle sound effect and return its handle.
 *
 * Game: reorders two selector bytes and an id for sound_effect_play; the ship battle's
 *   effect spawners keep the handle to place the sound (positional_emitter_start).
 * In: index, the track index; kind, the sequence; priority, the priority.
 * Out: sound_effect_play's handle: the slot's id + 0x100, or 0 when refused.
 * Side effects: as sound_effect_play.
 * Confirmed: retail tail-calls sound_effect_play, so its r3 is the result, and ship_actors.c
 *   passes it to positional_emitter_start. The copy was declared void and returned it only
 *   while the host compiler made the same tail call; it returns it outright since the function
 *   trace build (the development notes, "Host runtime and aurora"; 2026-11-16). Read from
 *   code; not traced in a run.
 */
u8 *ship_sound_event_post(int index_wide, int kind_wide, int priority) { s8 index = (s8)index_wide; s8 kind = (s8)kind_wide; /* skies: narrowed on entry, as on PowerPC */
    return sound_effect_play(priority, index, kind);
}

/* --- 0x80156024: release the route's resources at the end of a segment --- */

static inline void release_route_resources(void)
{
    s32 i;

    for (i = 0; i < 0x20; i++) {
        if (ship_live_route_table[i].records != 0) {
            arena_free_list0_clone(ship_live_route_table[i].records);
        }
        ship_live_route_table[i].records = 0;
    }
    ship_subsystem_hook_shutdown_empty();
    ship_sound_hook_shutdown_empty();
    ship_sound_bank_free_state();
    ship_next_id_range = 50000;
    arena_free_list0_clone(ship_lane_stores[0]);
    arena_free_list0_clone(ship_lane_stores[1]);
    for (i = 0; i < 2; i++) {
        arena_free_list0_clone(((void * *)&route_owners)[i]);
    }
    ship_model_loader_release_path();
    ship_association_array_free();
    ship_camera_blocks_free();
    ship_timed_queue_free();
    ship_hit_cells_free();
    arena_free_list0_clone(ship_channel_flags);
    ship_shared_table_release();
    field_index_free();
}

/*
 * ship_route_segment_release: release the route's resources at the end of a segment.
 *
 * Game: frees the payload of each of the 32 slots of ship_live_route_table, runs the shutdown helpers and
 *   resets the rest as the decompiled source.
 * In: none.
 * Out: none.
 * Side effects: frees.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_route_segment_release(void)
{
    release_route_resources();
}

/* --- 0x801560FC: init the route owners --- */

/*
 * Departure from the decomp: ship_first_diagnostic is a pointer global (ship_diagnostic_record and ship_diagnostic_format declare
 * it a pointer; host layout), so it is cleared as a pointer instead of through the low
 * half of an int. The two route owners route_owners have one host layout
 * (route_owner.h), whose real pointers make it larger than retail's 0x62C bytes, so
 * each is allocated at sizeof(SkiesRouteOwner) (0x818) instead.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010 (private payloads).
 *
 * Runs the subsystem initialisers, allocates the 0x200-byte block ship_channel_flags, the
 * two route owners route_owners (retail 0x62C bytes each), two cleared 0x4234C-byte
 * backing stores ship_lane_stores (the first current in ship_lane_table) and a 0x160-byte
 * record for each of the 32 entries of ship_live_route_table, and clears the shared state.
 */

/*
 * ship_route_owners_init: initialises the paired route owners and their state.
 *
 * Game: sets up the two route owners the ship-battle code shares (inferred, as ship_route_owner_effect_slot).
 * In: none; ship_live_route_table (32 entries).
 * Out: nothing.
 * Side effects: runs the subsystem initialisers, allocates ship_channel_flags (0x200 bytes), the two
 *   owners route_owners (host size 0x818, retail 0x62C), two 0x4234C-byte backing stores
 *   ship_lane_stores (ship_lane_table current), a 0x160-byte record per ship_live_route_table entry, and clears
 *   ship_first_diagnostic and the shared state.
 * Confirmed: read from code; one block had 27 host layouts across its users (the mean position
 *   written at +0x614 and read at +0x5F4), now src/game/include/route_owner.h
 *   (the development notes).
 */
void ship_route_owners_init(void) {
    SkiesRouteOwner **owner;
    int index;

    ship_roll_frame_effect_flags();
    ship_roll_frame_effect_flags();
    field_index_allocate();
    ship_shared_table_allocate();
    ship_channel_flags = arena_allocate_counted_flagged_list0(1, 0x200);
    ship_hit_cells_allocate();
    ship_timed_queue_allocate();
    ship_camera_blocks_allocate();
    ship_association_array_allocate();
    ship_model_loader_clear_state();

    index = 0;
    owner = route_owners;
    while (index < 2) {
        *owner = arena_allocate_counted_flagged_list0(1, sizeof(SkiesRouteOwner));
        index++;
        owner++;
    }

    ship_next_id_range = 0xC350;
    ship_first_diagnostic = 0;
    lbl_8034700C = 0;
    ship_sound_bank_allocate_state();
    ship_pcm_stream_slot_reset();
    ship_subsystem_hook_init_empty();

    ship_route_pending_values[0] = 0;
    ship_route_pending_values[1] = 0;
    ship_route_applied_values[0] = 0;
    ship_route_applied_values[1] = 0;

    {
        void *allocation = arena_allocate_counted_flagged_list0(1, 0x4234C);
        ((void * (*)(void *, int, skies_size_t))memset)(allocation, 0, 0x4234C);
        ship_lane_stores[0] = allocation;
    }
    {
        void *allocation = arena_allocate_counted_flagged_list0(1, 0x4234C);
        ((void * (*)(void *, int, skies_size_t))memset)(allocation, 0, 0x4234C);
        ship_lane_stores[1] = allocation;
    }

    ship_route_sources_applied = 0;
    ship_lane_table = ship_lane_stores[0];
    for (index = 0; index < 32; index++) {
        ship_live_route_table[index].records = arena_allocate_counted_flagged_list0(1, 0x160);
    }
}

/* --- 0x80156250: per-frame route refresh --- */

/*
 * Departure from the decomp: the route
 * owners route_owners have one host layout (route_owner.h). The decomp passed each
 * owner's effect slot as the raw retail offset `+ 0x604`; the host keeps it at
 * &owner->effect (host +0x7E8), which the override passes instead.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010 (private payloads).
 *
 * Advances the frame counter ship_route_frame, runs ship_roll_frame_effect_flags, starts each owner's
 * pending effect (ship_effect_slot_start_deferred), then runs ship_combination_queue_step, ship_subsystem_hook_refresh_empty and ship_model_loader_finish_when_ready.
 */

void ship_route_refresh_frame(void) {
    ship_route_frame++;
    ship_roll_frame_effect_flags();
    ship_effect_slot_start_deferred(&route_owners[0]->effect);
    ship_effect_slot_start_deferred(&route_owners[1]->effect);
    ship_combination_queue_step();
    ship_subsystem_hook_refresh_empty();
    ship_model_loader_finish_when_ready();
}

/* --- 0x801562A4: forward a five-float command to a route owner's effect slot --- */

/*
 * Departure from the decomp: the route owners route_owners have one host layout
 * (route_owner.h). The decomp passed the owner's effect slot as the raw retail offset
 * `+ 0x604`; the host keeps it at &owner->effect (host +0x7E8), which the override
 * passes instead.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010 (private payloads).
 *
 * Truncates the five float arguments; the first selects the owner, and the other four
 * go to ship_effect_slot_enable with that owner's effect slot.
 */

void ship_route_owner_forward_command(void *unused, float *values) {
    ship_effect_slot_enable(
        &route_owners[(s32)values[0]]->effect,
        (s32)values[1],
        (s32)values[2],
        (s32)values[3],
        (s32)values[4]);
}

/* --- 0x80156324: reset both owners' work blocks --- */

/*
 * Departure from the decomp: the route
 * owners route_owners have one host layout (route_owner.h). The decomp's view read the
 * secondary work block at +0x10, which the host keeps at owner->secondary (host +0x20);
 * the override reads that instead.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010 (private payloads).
 *
 * Calls ship_record_reset_frame_fields on owner 0's work block, then owner 1's.
 */

void ship_owners_reset_work_blocks(void) {
    ship_record_reset_frame_fields(route_owners[0]->secondary);
    ship_record_reset_frame_fields(route_owners[1]->secondary);
}

/* --- 0x8015635C: lane building --- */

/*
 * Departure from the decomp: the route owners route_owners have one host layout
 * (route_owner.h). The decomp's view read the secondary work block at +0x10, which the
 * host keeps at owner->secondary (host +0x20); the override reads that instead. The
 * selected route's entries are 0x58-byte retail records whose +0x04 and +0x08 words
 * are the entry's duration and start frame (ship_clock_route_entry, ship_route_timeline_frame); the decomp's
 * `void *` view read them 4 bytes late at a 0x68-byte stride, so every lane was built
 * with a frame count of 0 and the ships sat at twice their start position
 * (the development notes).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010 (private payloads).
 *
 * For each channel with a pending source, installs it, rebuilds that channel's entries
 * (ship_lane_samples_for_route) and resets the two lanes of the owner's work block (+0x38, +0xE0,
 * ship_cells_find_change_boundaries); once neither is pending, refreshes the slots, positions, rotations and
 * boards of both channels.
 */

/* ship_route_entries_allocate allocates the entries as 0x58-byte retail records of words; the decomp's
 * `void *` views would put them 4 bytes late at a 0x68-byte stride on the host. */

static inline void notify_channel0(void)
{
    s32 i;

    if (ship_selected_route != 0) {
        s32 count = ship_selected_route->count;
        for (i = 0; i < count; i++) {
            ship_motion_channel_retarget((*(char * *)&ship_lane_table), 0, 1, i);
        }
    }
}

static inline void notify_channel1(void)
{
    s32 i;

    if (ship_selected_route != 0) {
        s32 count = ship_selected_route->count;
        for (i = 0; i < count; i++) {
            ship_motion_channel_retarget((*(char * *)&ship_lane_table), 1, 0, i);
        }
    }
}

static inline void apply_pending_sources(void)
{
    if (ship_route_pending_values[0] != 0) {
        ship_route_applied_values[0] = ship_route_pending_values[0];
        if (ship_selected_route != 0) {
            ShipRouteRecord *entry;
            s32 count;
            s32 i;

            count = ship_selected_route->count;
            entry = ship_selected_route->records;
            for (i = 0; i < count; i++, entry++) {
                ship_lane_samples_for_route((*(char * *)&ship_lane_table), 0, i, ship_route_applied_values[0], entry->start, entry->duration);
            }
            *(s32 *)((*(char * *)&ship_lane_table) + 0x211A0) = count;
        }
        ship_cells_find_change_boundaries(route_owners[0]->secondary + 0x38);
        ship_cells_find_change_boundaries(route_owners[0]->secondary + 0xE0);
        ship_route_pending_values[0] = 0;
        ship_route_sources_applied = 1;
    }

    if (ship_route_pending_values[1] != 0) {
        ship_route_applied_values[1] = ship_route_pending_values[1];
        if (ship_selected_route != 0) {
            ShipRouteRecord *entry;
            s32 count;
            s32 i;

            count = ship_selected_route->count;
            entry = ship_selected_route->records;
            for (i = 0; i < count; i++, entry++) {
                ship_lane_samples_for_route((*(char * *)&ship_lane_table), 1, i, ship_route_applied_values[1], entry->start, entry->duration);
            }
            *(s32 *)((*(char * *)&ship_lane_table) + 0x42344) = count;
        }
        ship_route_pending_values[1] = 0;
        ship_cells_find_change_boundaries(route_owners[1]->secondary + 0x38);
        ship_cells_find_change_boundaries(route_owners[1]->secondary + 0xE0);
        ship_route_sources_applied = 1;
    }

    if (ship_route_sources_applied != 0 && ship_route_pending_values[0] == 0 && ship_route_pending_values[1] == 0) {
        ship_resource_slots_refresh();
        ship_party_average_position(0);
        ship_party_average_position(1);
        notify_channel0();
        notify_channel1();
        ship_board_mark_range_lanes(0);
        ship_board_mark_range_lanes(1);
        ship_combine_channel_flags(0);
        ship_combine_channel_flags(1);
        ship_route_sources_applied = 0;
    }
}

/*
 * ship_lane_building: builds the ship lanes for the selected route's entries, then refreshes
 *   both channels.
 *
 * Game: places the ships of a ship battle: for each pending channel it rebuilds the lanes
 *   (ship_lane_samples_for_route, one per route entry) that each ship then reads its place from; at the
 *   first menu Little Jack sits at (150, 25, 0).
 * In: none. Reads the route owners route_owners (route_owner.h) and the selected route's
 *   entries ship_selected_route (0x58-byte words: duration at +0x04, start frame at +0x08).
 * Out: nothing.
 * Side effects: installs the pending motion sources, fills the lane table ship_lane_table (through
 *   ship_lane_samples_for_route),
 *   resets the two lanes of the owner's work block (+0x38, +0xE0, ship_cells_find_change_boundaries), refreshes
 *   slots, positions, rotations and boards.
 * Confirmed: port vs Dolphin from the same card, then lldb watchpoints: reading the entries
 *   through `void *` built every lane with a count of 0 and Little Jack sat at (300, 50);
 *   after the fix the menu matches Dolphin (mean pixel difference 1.9 to 2.0 over 12
 *   frames) (PR #93; the development notes "Little Jack at twice its place").
 */
void ship_lane_building(void)
{
    apply_pending_sources();
}

/* --- 0x80156584: empty ship battle start hook --- */

/*
 * Empty hook, called once by the cut-in timeline start (ship_cut_in_timeline_step).
 */
/*
 * ship_battle_start_hook_empty: empty ship battle start hook.
 *
 * Game: the cut-in timeline calls it once after ship_battle_setup_sides; does nothing.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_battle_start_hook_empty(void) {
}

/* --- 0x80156588: per-frame ship-battle owner update (called by ship_route_timeline_frame) --- */

/*
 * Per-frame ship-battle owner update (called by ship_route_timeline_frame): retargets the
 * motion channels after a cell change, publishes progress globals, runs
 * both owners' registered callbacks and the fixed per-frame helpers.
 */
void ship_owner_update_frame(void) {
    s32 count0;
    s32 index0;
    s32 count1;
    s32 index1;
    ShipOwnerUpdateFrameCallback *callback;

    if (ship_resource_slots_refresh() == 1) {
        ship_party_average_position(0);
        ship_party_average_position(1);

        if (ship_selected_route != 0) {
            count0 = ship_selected_route->count;
            for (index0 = 0; index0 < count0; index0++) {
                ship_motion_channel_retarget(ship_lane_table, 0, 1, index0);
            }
        }

        if (ship_selected_route != 0) {
            count1 = ship_selected_route->count;
            for (index1 = 0; index1 < count1; index1++) {
                ship_motion_channel_retarget(ship_lane_table, 1, 0, index1);
            }
        }
    }

    ship_round_start_clock = (s32)ship_battle_clock;
    /* ship_rounds_per_turn counts story flags 0x408..0x40D and may be 0. */
    ship_round_phase = ship_round_counter % ship_rounds_per_turn;

    /* Owner +0x08 is the callback and +0x04 its argument (ship_route_owner_register). */
    callback = ((ShipOwnerUpdateFrameCallback * *)&route_owners)[0];
    if (callback->callback != 0) {
        callback->callback(callback->arg);
    }

    callback = ((ShipOwnerUpdateFrameCallback * *)&route_owners)[1];
    if (callback->callback != 0) {
        callback->callback(callback->arg);
    }

    ship_route_reset_frame_state();
    ship_records_clear_pending_flags();
    ship_subsystem_hook_empty();
}

/* --- 0x801566B4: bind an owner's two matrices, keeping the previous contents --- */

/*
 * Departure from the decomp: the route owners route_owners have one host layout
 * (route_owner.h), and this unit defines the table. The decomp's view put the matrix
 * pointers after a 0x14-byte pad, at host +0x18/+0x20, and the saved copies at
 * +0x28/+0x68; the override uses owner->matrix_a/matrix_b (host +0x28/+0x30) and
 * owner->saved_a/saved_b (host +0x38/+0x78), where ship_follow_side_transform reads the pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010 (private payloads).
 */

SkiesRouteOwner *route_owners[2];

/*
 * Binds two 4x4 matrices to owner `index`, first saving the previously bound
 * matrices (or the new ones on first use) into the owner's copies at +0x1C/+0x5C.
 */
void ship_owner_bind_matrices(int index, void *matrix_a, void *matrix_b) {
    SkiesRouteOwner *state = route_owners[index];
    void *old = state->matrix_a;

    if (old != 0) {
        memcpy(state->saved_a, old, 0x40);
        state = route_owners[index];
        memcpy(state->saved_b, state->matrix_b, 0x40);
    } else {
        memcpy(state->saved_a, matrix_a, 0x40);
        state = route_owners[index];
        memcpy(state->saved_b, matrix_b, 0x40);
    }

    state = route_owners[index];
    state->matrix_a = matrix_a;
    state = route_owners[index];
    state->matrix_b = matrix_b;
}
