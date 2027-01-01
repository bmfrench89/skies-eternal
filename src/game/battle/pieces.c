/*
 * pieces: piece tasks..
 */

#include "battle_setup.h"
#include "battle_object.h"
#include "guest.h"
#include "battle_data.h"
#include "battle_command.h"
#include "enemy_move.h"
#include "battle_slot.h"
#include "battle_stage.h"
#include "look_hooks.h"
#include "task.h"
#include "magic_record.h"
#include "item_record.h"
#include "battle_piece.h"

typedef unsigned int u32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef signed short s16;
typedef float f32;
typedef signed int s32;
typedef signed char s8;
struct ResourceTable;

typedef struct BattleStageNodeColourAnimationTaskWork {
    u16 counter;
    u16 limit;
    u8 payload[1];
} BattleStageNodeColourAnimationTaskWork;

typedef struct BattleStageNodeColourAnimationTaskInner {
    GuestPtr target;
    char pad_04[0x48];
    BattleStageNodeColourAnimationTaskWork *work;
} BattleStageNodeColourAnimationTaskInner;

typedef struct BattleStageNodeColourAnimationTaskState {
    char pad_00[0x18];
    u8 flags;
    u8 mode;
    char pad_1A[0xA];
    BattleStageNodeColourAnimationTaskInner *inner;
} BattleStageNodeColourAnimationTaskState;

typedef struct BattleStageNodePathWaveTaskWork {
    u16 counter;
    u16 limit;
    s16 wait_id;
    char pad_06[2];
    u32 field_08;
    u8 payload[0x14];
    GuestPtr resource_20;
    char pad_24[8];
    GuestPtr resource_2C;
} BattleStageNodePathWaveTaskWork;

typedef struct BattleStageNodePathWaveTaskInner {
    GuestPtr target;
    char pad_04[0x48];
    BattleStageNodePathWaveTaskWork *work;
} BattleStageNodePathWaveTaskInner;

typedef struct BattleStageNodePathWaveTaskState {
    char pad_00[0x18];
    u8 flags;
    u8 mode;
    char pad_1A[0xA];
    BattleStageNodePathWaveTaskInner *inner;
} BattleStageNodePathWaveTaskState;

typedef struct BattleCharacterPushDrawContextArg {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0C;
    u8 pad_10[8];
    u32 word_18;
    u32 word_1C;
    u8 pad_20[8];
    int flag_28;
    u32 word_2C;
} BattleCharacterPushDrawContextArg;

typedef struct BattleStageBackdropMotionWork {
    u8 pad_00[0x0C];
    f32 field_0C;
    BattleCharacterPushDrawContextArg motion;
    u32 field_40;
    u32 field_44;
    f32 field_48;
} BattleStageBackdropMotionWork;

typedef struct BattleStageBackdropMotionInner {
    GuestPtr object;
    u8 pad_04[4];
    GuestPtr resource;
    u8 pad_0C[0x40];
    BattleStageBackdropMotionWork *work;
} BattleStageBackdropMotionInner;

typedef struct BattleStageBackdropMotionState {
    u8 pad_00[0x19];
    u8 initialized;
    u8 pad_1A[0xA];
    BattleStageBackdropMotionInner *inner;
} BattleStageBackdropMotionState;

typedef struct BattleNinjaTreeFirstModelNode {
    u32 field_00;
    GuestPtr field_04;
    Vec3f position;
} BattleNinjaTreeFirstModelNode;

typedef struct BattleStageForegroundMotionContext {
    u32 flags;
    int identifier;
    u32 value;
    f32 values[4];
    u32 value_1C;
    u32 value_20;
    u32 value_24;
} BattleStageForegroundMotionContext;

typedef struct BattleStageObjectCreateForRecordEntry {
    GuestPtr object_00;
    u8 pad_04[0x04];
    GuestPtr source_08;
    u8 pad_0C[0x0A];
    s16 id_16;
    s16 kind_18;
    u8 pad_1A[0x26];
    u32 handle_40;
    u8 pad_44[0x08];
} BattleStageObjectCreateForRecordEntry;

typedef struct BattleStageObjectCreateForRecordPayload {
    BattleStageObjectCreateForRecordEntry entry_00;
    void *inner_4C;
} BattleStageObjectCreateForRecordPayload;

typedef struct BattleStageObjectCreateForRecordNode {
    u8 pad_00[0x24];
    BattleStageObjectCreateForRecordPayload *payload_24;
} BattleStageObjectCreateForRecordNode;

/* battle_stage_state as battle_stage_object_create_for_record reads it: the selected index
 * unsigned (the shared BattleStageState has it signed, and the host widens the two
 * differently), so this view stays. */
typedef struct BattleStageObjectCreateForRecordDescriptor {
    u8 pad_00[0x08];
    void *owner_08;
} BattleStageObjectCreateForRecordDescriptor;

typedef struct Inner {
    u8 pad_00[0x3C];
    int value_3C;
} Inner;

typedef struct BattleCommandApplyHitReactionsInner {
    char pad_00[0x50];
    s8 state_50;
} BattleCommandApplyHitReactionsInner;

typedef struct BattleCommandHitReactionOneInner {
    char pad_00[4];
    u32 flags_04;
    char pad_08[0x34];
    s32 field_3C;
    s32 field_40;
    s16 field_44;
    s16 field_46;
    s16 field_48;
    s16 field_4A;
    char pad_4C[4];
    s8 state_50;
} BattleCommandHitReactionOneInner;

typedef struct BattleCommandAttackApplyHitReactionsInner {
    char pad_00[0x1C];
    s32 field_1C;
    char pad_20[0x1C];
    s32 field_3C;
    s32 field_40;
    s16 field_44;
    s16 field_46;
    s16 field_48;
    s16 field_4A;
    char pad_4C[4];
    s8 state_50;
} BattleCommandAttackApplyHitReactionsInner;

typedef struct BattleSlotResolveCommandAgainstTargetInner {
    char pad_00[4];
    u32 flags_04;
    char pad_08[0x48];
    s8 state_50;
} BattleSlotResolveCommandAgainstTargetInner;

typedef struct Work {
    u8 pad_00[0x0C];
    s8 x_0C;
    s8 y_0D;
    u8 pad_0E[0x06];
    s8 count_14;
    s8 cursor_15;
    u8 pad_16;
    s8 pairs_17[0x25];
} Work;


typedef struct BattlePieceTaskWaitThenCallbackState {
    s16 index;
    char pad_02[0x0E];
    GuestPtr callback_10;
} BattlePieceTaskWaitThenCallbackState;

typedef struct BattlePieceTaskWaitThenCallbackObject BattlePieceTaskWaitThenCallbackObject;
typedef struct BattlePieceTaskWaitThenCallbackObject {
    void (*callback)(BattlePieceTaskWaitThenCallbackObject *);
    char pad_08[0x11];
    u8 state;
    char pad_1A[0x0A];
    BattlePieceTaskWaitThenCallbackState *state_24;
} BattlePieceTaskWaitThenCallbackObject;

typedef struct BattlePieceTaskStartCommandObject {
    void (*callback)(void);
    char pad_08[0x11];
    s8 slot_state;
    char pad_1A[0x0A];
    BattlePieceTaskWaitThenCallbackState *state;
} BattlePieceTaskStartCommandObject;

typedef struct BattleBoardRestoreFootprintPayload {
    u8 pad_00[0x0C];
    s8 column_0C;
    s8 row_0D;
} BattleBoardRestoreFootprintPayload;

typedef struct BattlePieceStepAwayFromTargetTarget {
    u8 pad_00[0x0C];
    u8 x_0C;
    u8 y_0D;
} BattlePieceStepAwayFromTargetTarget;

typedef struct BattlePieceStepAwayFromTargetData {
    s16 index_00;
    u8 pad_02[0x0A];
    u8 x_0C;
    u8 y_0D;
    u8 pad_0E[9];
    s8 next_x_17;
    s8 next_y_18;
} BattlePieceStepAwayFromTargetData;

typedef union BattlePieceStepAwayFromTargetPosition {
    u16 pair;
    s8 bytes[2];
} BattlePieceStepAwayFromTargetPosition;

typedef struct BattleSlotStateChangeInner {
    char pad_0[4];
    u32 flags;
} BattleSlotStateChangeInner;

typedef struct BattleSlotPickIdleStateInner {
    u8 pad_00[0x4];
    u32 flags_04;
} BattleSlotPickIdleStateInner;

typedef struct BattleBoardCopyGridAndMarkPieceData {
    char pad_00[0x0C];
    s8 column;
    s8 row;
} BattleBoardCopyGridAndMarkPieceData;

typedef struct BattleBoardAttackResolveData {
    u8 pad_00[0x3C];
    s32 value_3C;
    u8 pad_40[4];
    s16 field_44;
    s16 field_46;
    s16 field_48;
    s16 field_4A;
} BattleBoardAttackResolveData;

typedef struct BattleActionBeginOnTargetState {
    u8 pad_00[0x3C];
    s32 result_3C;
    u8 pad_40[4];
    s16 value_44;
    s16 value_46;
    s16 value_48;
    s16 value_4A;
} BattleActionBeginOnTargetState;

typedef struct BattleSlotApplyPendingEffectState {
    char pad_00[0x37];
    s8 active;
    char pad_38[4];
    s32 field_3C;
    char pad_40[4];
    s16 field_44;
    s16 field_46;
    s16 field_48;
    s16 field_4A;
} BattleSlotApplyPendingEffectState;

typedef struct BattleSlotApplyCommandToTargetBody { char reserved[0x37]; u8 active; } BattleSlotApplyCommandToTargetBody;

typedef struct {
    s8 x;
    s8 y;
} BattleBoardClaimCellCell;

typedef struct BattleBoardFormationFitsActor {
    u8 pad_00[0xAC];
    s8 size_AC;
    u8 pad_AD[0x01];
    s16 flags_AE;
} BattleBoardFormationFitsActor;

typedef struct BattlePieceCanReachShape {
    u8 pad_00[0xAC];
    s8 width_AC;
    s8 height_AD;
} BattlePieceCanReachShape;

typedef struct BattlePieceCanReachPiece {
    s16 index_00;
    u8 pad_02[0x06];
    GuestPtr shape_08;
    BattleBoardClaimCellCell pos_0C;
    BattleBoardClaimCellCell home_0E;
    u8 pad_10[0x04];
    u8 target_14;
    u8 pad_15[0x3E];
    u8 grid_53[121];
} BattlePieceCanReachPiece;

typedef struct BattleBoardShipFootprintFitsShip {
    u8 pad_00[0xAC];
    s8 width_AC;
    s8 height_AD;
    s16 flags_AE;
} BattleBoardShipFootprintFitsShip;

typedef struct BattleBoardShipFootprintFitsContext {
    s16 index_00;
    u8 pad_02[0x06];
    GuestPtr shape_08;
} BattleBoardShipFootprintFitsContext;

typedef struct BattleBoardFindAdjacentCellPiece {
    s16 index_00;
    u8 pad_02[0x06];
    GuestPtr shape_08;
    s8 x_0C;
    s8 y_0D;
} BattleBoardFindAdjacentCellPiece;

typedef struct BattlePieceValidateCandidateState {
    char pad_00[0x0E];
    u8 field_0E;
    char pad_0F[0x07];
    u8 field_16;
} BattlePieceValidateCandidateState;

typedef struct BattlePieceDistanceAndCostCell {
    u8 pad_00[0x0C];
    s8 x_0C;
    s8 y_0D;
} BattlePieceDistanceAndCostCell;

typedef struct BattlePieceDistanceAndCostResult {
    u8 pad_00[0x04];
    s32 distance_04;
    s32 cost_08;
} BattlePieceDistanceAndCostResult;

typedef struct BattleBoardCollectCandidatesActor BattleBoardCollectCandidatesActor;

/* A candidate target for a piece, as battle_board_collect_candidates fills
 * board_step_candidates (twelve, sorted; -1 ends them). */
typedef struct BoardCandidate {
    s8 slot;                            /* +0x00 the candidate's battle slot, -1 for none */
    u8 pad_01[3];
    s32 distance;                       /* +0x04 its distance from the piece (127 for none) */
    s32 cost;                           /* +0x08 */
} BoardCandidate;

_Static_assert(__builtin_offsetof(BattleStageNodeColourAnimationTaskInner, work) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleStageNodePathWaveTaskWork) == 0x30, "the work record keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleStageNodePathWaveTaskInner, work) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleStageBackdropMotionInner, work) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleStageObjectCreateForRecordEntry) == 0x4C, "stage records keep their retail 0x4C stride");
_Static_assert(__builtin_offsetof(BattleStageObjectCreateForRecordPayload, inner_4C) == 0x50, "the stage extra is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleStageObjectCreateForRecordNode, payload_24) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(__builtin_offsetof(BattlePieceTaskWaitThenCallbackState, callback_10) == 0x10, "next callback at retail +0x10 (battle_piece.h)");
_Static_assert(__builtin_offsetof(struct BattlePieceTaskWaitThenCallbackObject, state) == 0x19, "task state at retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(struct BattlePieceTaskWaitThenCallbackObject, state_24) == 0x28, "task slot 0 at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(struct BattlePieceTaskStartCommandObject, slot_state) == 0x19, "task state at retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(struct BattlePieceTaskStartCommandObject, state) == 0x28, "task slot 0 at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(BattlePieceCanReachPiece, shape_08) == 0x08, "the piece's member is retail +0x08 (battle_piece.h)");
_Static_assert(__builtin_offsetof(BattlePieceCanReachPiece, target_14) == 0x14, "piece +0x14 at retail");
_Static_assert(__builtin_offsetof(BattlePieceCanReachPiece, grid_53) == 0x53, "reach grid at retail +0x53");
_Static_assert(__builtin_offsetof(BattleBoardShipFootprintFitsContext, shape_08) == 0x08, "the piece's member is retail +0x08 (battle_piece.h)");
_Static_assert(__builtin_offsetof(BattleBoardFindAdjacentCellPiece, shape_08) == 0x08, "the piece's member is retail +0x08 (battle_piece.h)");
_Static_assert(__builtin_offsetof(BattleBoardFindAdjacentCellPiece, x_0C) == 0x0C, "cell at retail +0x0C");

extern EnemyMove enemy_moves[];
extern u16 battle_slot_wait_counters[12];
extern BoardCandidate board_step_candidates[];
extern BattleCommandRecord battle_command_records[];
extern BattleBoardClaimCellCell battle_board_cells[];
extern SkiesTask *battle_piece_tasks[];
extern BattleSlotMotion battle_slots[];
extern BattleSetup battle_setup;
extern SkiesBattleMember *battle_members[];
extern int skies_easy_battles_holds(int slot);
extern BattleStageState battle_stage_state;
extern s8 acting_battle_slot;
extern s32 current_battle_phase;
extern void skies_trace_area_released(int slot, int actor_mode); /* skies: --trace-area (src/devtools/trace.c) */
/* skies: --live-battles (src/features/live_battle/live_battle.c); with it off they change nothing */
extern void skies_live_battle_before_hit(int attacker, int target);
extern int skies_live_battle_swing_target(int slot);
extern int skies_live_battle_hit(int attacker, int target, int kind, int value);
extern int skies_live_battle_counter(int attacker, int target);
extern s32 lbl_80347348;
extern s16 battle_board_cell_read;
extern s16 battle_board_cell_count;
extern u8 *board_grid_empty;
extern u8 *board_grid;
extern s16 battle_turn_wait_bits;
extern void *task_layer4;

extern s32 __abs(s32 value);
extern void battle_roll_cross_side_status(int attacker, int target);
extern s16 battle_attack_power_and_hit(int attacker, int target, s32 kind, s32 mode);
extern s32 battle_predicate_true(s16 source, s16 target);
extern s32 battle_roll_hit_between_records(int attacker, int target);
extern s32 sort_compare_second_word(const void *a, const void *b);
extern int battle_camera_axis_boundary_adjust(Vec3f *value, f32 *result, u8 axis);
extern int battle_character_exists(int value);
extern int battle_character_push_draw_context(BattleCharacterPushDrawContextArg *state);
extern void battle_character_pop_draw_context(void);
extern SkiesTask *battle_character_find_by_id_or_first(int index);
extern void battle_effect_apply_to_slot(int index, int hit_kind_wide, int target_value);
extern void *battle_task_kind_callback(s32 kind);
extern void battle_model_reference_draw(BattleStageBackdropMotionInner *inner);
extern void arena_allocate_filled(void *out, s32 size, s32 value);
extern void battle_action_dispatch(int,int,int,int);
extern void battle_model_record_first_chunk_item(void *owner, u32 **out, s32 id);
extern s32 battle_resources_ready(void);
extern int battle_object_operation_return_one(void *object, BattleNinjaTreeFirstModelNode **result);
extern s32 battle_resource_class_byte(s32 index);
extern s32 battle_item_class_byte(s32 index);
extern s32 battle_weapon_class_byte(s32 index);
extern unsigned char battle_move_targeting_code(s32 index);
extern s32 battle_record_is_able(BattleBoardCollectCandidatesActor *actor);
extern s32 battle_slot_is_able(int index);
extern f32 battle_board_cell_coordinate(s8 y, s8 size);
extern f32 battle_board_cell_position(s8 x, s8 size);
extern void draw_context_init_default(BattleStageForegroundMotionContext *context);
extern void arena_free_list0_clone(void *resource);
extern s32 flags_count_set_of_22(void);
extern BattleStageObjectCreateForRecordNode *task_set_task(void *owner, void *callback);
extern s32 texture_cache_register_list(struct ResourceTable *table);
extern void chunk_edit_set_flag_4000_file(void *object);
extern void chunk_edit_write_material_file_forward(void *object, s32 index, s32 enabled);
extern void chunk_edit_wave_vertices(void *target, void *payload, float value);
extern void chunk_edit_copy_vertex_positions(void *target, void *payload);
extern void chunk_edit_measure_vertex_distances(void *target, void *payload);
extern void chunk_edit_first_drawable_forward(void *target, void *payload, int mode);
extern void game_qsort(void *base, u32 count, u32 size, s32 (*compare)(const void *, const void *));
extern int game_rand(void);
extern void render_texture_select_list(void *resource);
extern void *memcpy(void *dst, const void *src, unsigned int n);

int float_store_zero_return_one(float *value_out);
int battle_stage_start_fade_bit30(u32 duration);
int battle_stage_start_fade_bit31(u32 duration);
int battle_stage_start_fade_bit28(u32 color);
int battle_stage_start_fade_bit29(u32 color);
void battle_stage_set_flag_4000000(int enable);
void battle_stage_node_colour_animation_task(BattleStageNodeColourAnimationTaskState *state);
void battle_stage_node_path_wave_task(BattleStageNodePathWaveTaskState *state);
void battle_state_set_bit_800(int unused, u32 *state);
void battle_stage_backdrop_motion(BattleStageBackdropMotionState *state);
void battle_stage_foreground_motion(BattleStageBackdropMotionState *state);
void battle_stage_object_create_for_record(int index_wide);
int battle_slot_payload_pointer(unsigned int index);
int battle_piece_touches_forward(int index, int target);
s32 battle_command_apply_hit_reactions(s32 attacker, s32 index, s32 type, s32 mode);
void battle_command_hit_reaction_one(s32 attacker, s32 index);
s32 battle_command_attack_apply_hit_reactions(s32 attacker, s32 index, s32 type, s32 mode);
void battle_command_attack_hit_reaction_one(s32 attacker, s32 index);
s32 battle_slot_resolve_command_against_target(s32 attacker, s32 index);
s16 battle_slot_payload_value_06(int index);
s32 battle_slot_release_untouched(s32 index);
void battle_piece_path_skip_straight_run(Work *work);
int battle_slot_readiness_filter(int index, int mode);
void battle_piece_task_wait_then_callback(BattlePieceTaskWaitThenCallbackObject *object);
int battle_piece_task_start_command(BattlePieceTaskStartCommandObject *object);
s32 battle_piece_task_interrupt(u8 *object);
void battle_piece_task_idle(BattlePieceTaskStartCommandObject *object);
s32 battle_board_restore_footprint(s32 slot);
void battle_piece_step_away_from_target(BattlePieceStepAwayFromTargetData *data, s32 mode);
s32 battle_target_is_selectable(s32 index);
void battle_slot_state_reset_to_4(int index);
void battle_slot_state_set_and_restart(int index_wide, int value);
void battle_slot_state_change(int index, int value);
void battle_slot_pick_idle_state(int index_wide, s32 mode);
void battle_board_copy_grid_and_mark_piece(BattleBoardCopyGridAndMarkPieceData *data, int index_wide, int count_wide, int source_column_wide, int source_row_wide);
void battle_piece_trace_path(BattlePiece *piece, int slot_wide);
s32 battle_piece_try_move_footprint(BattlePiece *piece, int x_wide, int y_wide, int slot_wide);
int battle_slot_try_status_on_target(int source_wide, int target);
s32 battle_board_attack_resolve(int index_wide, int attacker_wide);
s16 battle_action_begin_on_target(int target_wide, int source_wide);
void battle_slot_apply_pending_effect(int index_wide, int hit_kind_wide);
s32 battle_slot_command_resource_byte(int index_wide);
s32 battle_current_slot_command_resource_byte_discard(void);
void battle_slot_apply_command_to_target(int index_wide);
int battle_piece_moves_twice(int index);
int battle_piece_path_walk_and_mark(s8 *state);
int battle_board_pick_neighbour_by_direction(s8 *position, int value_wide, u8 *grid, u8 *direction);
s32 battle_board_claim_cell(int x_wide, int y_wide, int value_wide, char *grid, s32 first);
void battle_board_spread_from_cell(int x_wide, int y_wide, u8 *grid, int index, int other);
s32 battle_board_formation_fits(int x_wide, int y_wide, u8 *grid, s32 index);
void battle_board_record_formation_cell(int x_wide, int y_wide, u8 *grid, s32 first, s32 second);
s32 battle_piece_can_reach(s32 index, s32 otherIndex);
s32 battle_board_ship_footprint_fits(BattleBoardShipFootprintFitsContext *context, void *other, int column_wide, int row_wide);
s32 battle_board_find_adjacent_cell(s32 index, s32 otherIndex);
s32 battle_piece_touches(s32 index, s32 otherIndex);
int battle_piece_validate_candidate(int index, int value);
void battle_piece_distance_and_cost(s32 unused, BattlePieceDistanceAndCostResult *result, s32 index, BattlePieceCanReachShape *actor, int x_wide, int y_wide);
void battle_board_collect_candidates(s32 index, BoardCandidate *entries, s32 flags);
int battle_board_pick_last_candidate(int index, int flags);
int battle_board_pick_first_candidate(int index, int flags);
s32 battle_board_pick_first_valid_candidate(s32 index, s32 mode);
void battle_board_place_ship_randomly(s32 index);

/* --- 0x8007E264: store 0.0 and return 1 --- */

/* Stores 0.0f (0.0f) in value_out[0] and returns 1. */
/*
 * float_store_zero_return_one: store 0.0 and return 1.
 *
 * Game: writes 0.0 to the output; seven battle callers use it as a default.
 * In: output.
 * Out: 1.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int float_store_zero_return_one(float *value_out) {
    value_out[0] = 0.0f;
    return 1;
}

/* --- 0x8007E274: start the stage state's bit-30 transition --- */

/*
 * battle_stage_start_fade_bit30: start the stage state's bit-30 transition.
 *
 * Game: returns 1 when flag 0x40000000 is already set; otherwise clears 0x80000000, sets
 *   0x40000000 and stores the rate constant / duration at +0x10. The stage state is battle_stage_state
 *   (flags +0x08, rates +0x10 and +0x14).
 * In: duration (low 16 bits).
 * Out: 0 when started, 1 when already running.
 * Side effects: writes battle_stage_state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_stage_start_fade_bit30(u32 duration) {
    BattleStageState *state = &battle_stage_state;
    u32 flags = state->flags;

    if (flags & 0x40000000u) {
        return 1;
    }

    duration &= 0xFFFFu;
    state->flags = flags & 0x7FFFFFFFu;
    state->flags |= 0x40000000u;
    state->fade_step = 1.0f / (float)duration;
    return 0;
}

/* --- 0x8007E2D8: start the stage state's bit-31 transition --- */

/* Starts the battle_stage_state mode bit 31 unless it or bit 30 is active
   (returns 2 or 1). Otherwise sets bit 31 and value_10 = -1.0f / (duration &
   0xFFFF), then returns 0. Caller: battle_command_task_four_timed_actions. */
/*
 * battle_stage_start_fade_bit31: start the stage state's bit-31 transition.
 *
 * Game: returns 2 when flag 0x80000000 is set and 1 when 0x40000000 is; otherwise sets 0x80000000
 *   and stores -1.0 / duration at +0x10. The stage state is battle_stage_state (flags +0x08, rates
 *   +0x10 and +0x14).
 * In: duration (low 16 bits).
 * Out: 0, 1 or 2.
 * Side effects: writes battle_stage_state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_stage_start_fade_bit31(u32 duration) {
    BattleStageState *state = &battle_stage_state;
    u32 flags = state->flags;

    if (flags & 0x80000000u) {
        return 2;
    }
    if (flags & 0x40000000u) {
        return 1;
    }

    duration &= 0xffffu;
    state->flags = flags | 0x80000000u;
    state->fade_step = -1.0f / (float)duration;
    return 0;
}

/* --- 0x8007E344: start the stage state's bit-28 transition --- */

/*
 * battle_stage_start_fade_bit28: start the stage state's bit-28 transition.
 *
 * Game: returns 1 when flag 0x10000000 is already set; otherwise clears the opposing flag, sets it
 *   and stores the rate at +0x14. The stage state is battle_stage_state (flags +0x08, rates +0x10 and
 *   +0x14).
 * In: duration (low 16 bits).
 * Out: 0 or 1.
 * Side effects: writes battle_stage_state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_stage_start_fade_bit28(u32 color) {
    BattleStageState *state = &battle_stage_state;
    u32 flags = state->flags;

    if (flags & 0x10000000u) {
        return 1;
    }

    color &= 0xFFFFu;
    state->flags = flags & 0xDFFFFFFFu;
    state->flags |= 0x10000000u;
    state->channel0_fade_step = 1.0f / (float)color;
    return 0;
}

/* --- 0x8007E3A8: start the stage state's bit-29 transition --- */

/*
 * battle_stage_start_fade_bit29: start the stage state's bit-29 transition.
 *
 * Game: returns 2 when flag 0x20000000 is set and 1 when 0x10000000 is; otherwise sets 0x20000000
 *   and stores the rate constant / duration at +0x14. The stage state is battle_stage_state (flags
 *   +0x08, rates +0x10 and +0x14).
 * In: duration (low 16 bits).
 * Out: 0, 1 or 2.
 * Side effects: writes battle_stage_state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_stage_start_fade_bit29(u32 color) {
    BattleStageState *state = &battle_stage_state;
    u32 flags = state->flags;

    if (flags & 0x20000000u) {
        return 2;
    }
    if (flags & 0x10000000u) {
        return 1;
    }

    color &= 0xFFFFu;
    state->flags = flags | 0x20000000u;
    state->channel0_fade_step = -1.0f / (float)color;
    return 0;
}

/* --- 0x8007E414: set or clear the stage state's flag 0x04000000 --- */

/* Sets (enable != 0) or clears flag 0x04000000 in battle_stage_state.flags. */
/*
 * battle_stage_set_flag_4000000: set or clear the stage state's flag 0x04000000.
 *
 * Game: sets it when enable is non-zero, else clears it. The stage state is battle_stage_state (flags
 *   +0x08, rates +0x10 and +0x14).
 * In: enable.
 * Out: none.
 * Side effects: writes battle_stage_state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_stage_set_flag_4000000(int enable) {
    if (enable != 0) {
        battle_stage_state.flags |= 0x04000000u;
    } else {
        battle_stage_state.flags &= ~0x04000000u;
    }
}

/* --- 0x8007E44C: per-frame handler of a kind 5 stage node object: plays a node colour animation after a delay --- */

/*
 * Departure from the decomp: the object is a host battle
 * object (battle_object.h): its node word (+0x00, battle_stage_node_create_kind5 stores ninja_tree_nth_node_preorder's
 * node) is a guest address and its 8-byte work record is the host pointer at +0x50,
 * where the decomp's host pointer at +0x00 would move it to +0x58.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Mode 0 counts up to the work record's limit, mode 1 plays the colour pair at
 * +0x04 on the node every frame (chunk_edit_first_drawable_forward), and mode 3 (forced when there is no
 * node) ends the task.
 */

/* SkiesTask-kind task callback (entry 5 of battle_kind_task_callbacks and effect_character_kind_callbacks).
   Mode 0 counts up to work->limit, mode 1 calls chunk_edit_first_drawable_forward(target,
   payload, 0) every frame, and mode 3 (forced when target is null) sets
   task flag 0x40 to end the task. */
void battle_stage_node_colour_animation_task(BattleStageNodeColourAnimationTaskState *state) {
    BattleStageNodeColourAnimationTaskInner *inner = state->inner;
    BattleStageNodeColourAnimationTaskWork *work = inner->work;
    void *target = HOST(inner->target);

    if (target == 0) {
        state->mode = 3;
    }

    switch (state->mode) {
    case 0:
        if (work->counter >= work->limit) {
            state->mode = 1;
        } else {
            work->counter++;
        }
        break;
    case 1:
        chunk_edit_first_drawable_forward(target, work->payload, 0);
        break;
    case 3:
        state->flags |= 0x40;
        break;
    }
}

/* --- 0x8007E4F8: per-frame handler of a kind 4 stage node object: runs a path wave on the node --- */

/*
 * Departure from the decomp: the object is a host battle object
 * (battle_object.h): its node word (+0x00, battle_stage_node_create_kind4 stores ninja_tree_nth_node_preorder's node)
 * is a guest address and its 0x4C-byte work record is the host pointer at +0x50.
 * The work record keeps retail layout: the path record at +0x0C (chunk_edit_measure_vertex_distances,
 * chunk_edit_copy_vertex_positions, chunk_edit_wave_vertices) holds its distance and point tables (+0x20, +0x2C) as
 * guest addresses, which the decomp's host pointers would move.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Mode 0 waits the work record's delay, then records the node's +0x04 word; mode 1
 * builds the path's distance and point tables (chunk_edit_measure_vertex_distances, chunk_edit_copy_vertex_positions); mode 2
 * applies the wave at the elapsed time every frame (chunk_edit_wave_vertices) until the watched
 * member is gone (battle_character_exists); mode 3 (forced when there is no node) frees the
 * tables and ends the task.
 */

/* SkiesTask-kind task callback (entry 4 of battle_kind_task_callbacks and effect_character_kind_callbacks)
   that animates a path wave. Mode 0 waits `limit` frames, mode 1 builds the
   path tables and mode 2 applies chunk_edit_wave_vertices each frame. Mode 3 frees the
   tables and ends the task. */
void battle_stage_node_path_wave_task(BattleStageNodePathWaveTaskState *state) {
    BattleStageNodePathWaveTaskInner *inner = state->inner;
    void *target = HOST(inner->target);
    BattleStageNodePathWaveTaskWork *work = inner->work;

    if (target == 0) {
        state->mode = 3;
    }

    switch (state->mode) {
    case 0:
        if (work->counter >= work->limit) {
            state->mode = 1;
            /* Captures word +0x04 of the target when the delay expires. */
            work->field_08 = *(u32 *)((char *)target + 4);
        } else {
            work->counter++;
        }
        break;
    case 1:
        /* Distance table (payload +0x14 = resource_20), then point list
           (payload +0x20 = resource_2C). */
        chunk_edit_measure_vertex_distances(target, work->payload);
        chunk_edit_copy_vertex_positions(target, work->payload);
        state->mode = 2;
        break;
    case 2:
        /* Ends once the watched id (if any) reports zero through battle_character_exists. */
        if (work->wait_id >= 0 && battle_character_exists(work->wait_id) == 0) {
            state->mode = 3;
        }
        chunk_edit_wave_vertices(target, work->payload, (float)work->counter);
        /* counter += 1.0f: the elapsed time passed to chunk_edit_wave_vertices. */
        work->counter = (u16)(int)((float)work->counter + 1.0f);
        break;
    case 3:
        if (work->resource_20 != 0) {
            arena_free_list0_clone(HOST(work->resource_20));
        }
        if (work->resource_2C != 0) {
            arena_free_list0_clone(HOST(work->resource_2C));
        }
        /* Task flag 0x40: the task is finished. */
        state->flags |= 0x40;
        break;
    }
}

/* --- 0x8007E678: set bit 0x800 and store the mask --- */

/* Sets bit 0x800 in state[0] and stores 0x800 in state[2]; the first
   argument is unused. */
/*
 * battle_state_set_bit_800: set bit 0x800 and store the mask.
 *
 * Game: sets state[0] |= 0x800 and state[2] = 0x800.
 * In: unused, the state words.
 * Out: none.
 * Side effects: writes the state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_state_set_bit_800(int unused, u32 *state) {
    u32 value = state[0];
    u32 mask = 0x800;

    value |= mask;
    state[0] = value;
    state[2] = mask;
}

/* --- 0x8007E690: per-frame motion of a stage backdrop object --- */

/*
 * Departure from the decomp: the object is the host battle object (battle_object.h): its model and
 * resource words (+0x00, +0x08) are guest addresses in the retail model reference,
 * and its work record is the host pointer at +0x50, where the decomp declares host
 * pointers that would move it to +0x58. The model node battle_object_operation_return_one finds keeps its
 * retail layout (flags, model word, position at +0x08).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * On the first frame sets the work scale to 0.0f. Then moves the motion
 * value by the stage state's step (battle_stage_state) while flag 0x80000000 (clamped at
 * -1) or 0x40000000 (until it reaches 0.0f, then clears the flag) is set,
 * else holds it at 0.0001; mirrors flag 0x08000000 and its two values into the
 * work; unless flag 0x04000000 is set, clamps the value to the collision height
 * under the model's first node (battle_camera_axis_boundary_adjust). When the motion (battle_character_push_draw_context) reports
 * a change it reloads the resource, attaches the object if the value is above -1
 * and runs battle_character_pop_draw_context.
 */

void battle_stage_backdrop_motion(BattleStageBackdropMotionState *state) {
    BattleStageBackdropMotionInner *inner = state->inner;
    BattleStageBackdropMotionWork *work = inner->work;

    switch (state->initialized) {
    case 0:
        state->initialized = 1;
        work->field_0C = 0.0f;
        return;
    default:
        break;
    }

    if ((battle_stage_state.flags & 0x80000000u) != 0) {
        work->motion.field_00 += battle_stage_state.fade_step;
        if (work->motion.field_00 <= -1.0f) {
            work->motion.field_00 = -1.0f;
        }
    } else if ((battle_stage_state.flags & 0x40000000u) != 0) {
        work->motion.field_00 += battle_stage_state.fade_step;
        if (work->motion.field_00 >= 0.0f) {
            work->motion.field_00 = 0.0001f;
            battle_stage_state.flags &= ~0x40000000u;
        }
    } else {
        work->motion.field_00 = 0.0001f;
    }

    if ((battle_stage_state.flags & 0x08000000u) != 0) {
        work->field_40 = 1;
        work->field_44 = battle_stage_state.tint_color;
        work->field_48 = battle_stage_state.tint_level;
    } else {
        work->field_40 = 0;
    }

    if ((battle_stage_state.flags & 0x04000000u) == 0) {
        struct MotionProbe {
            f32 collision;
            BattleNinjaTreeFirstModelNode *value;
            Vec3f result;
        } probe;
        u8 axis;
        double magnitude_x;
        double magnitude_z;

        battle_object_operation_return_one(HOST(inner->object), &probe.value);
        probe.result.x = probe.value->position.x;
        probe.result.y = probe.value->position.y;
        probe.result.z = probe.value->position.z;
        magnitude_x = __fabs(probe.result.x);
        magnitude_z = __fabs(probe.result.z);
        if ((f32)magnitude_x > (f32)magnitude_z)
            axis = 0;
        else
            axis = 1;

        if (battle_camera_axis_boundary_adjust(&probe.result, &probe.collision, axis) != 0) {
            if ((battle_stage_state.flags & 0x40000000u) != 0) {
                if (probe.collision < work->motion.field_00) {
                    work->motion.field_00 = probe.collision;
                    battle_stage_state.flags &= ~0x40000000u;
                }
            } else {
                work->motion.field_00 = probe.collision;
            }
        }
    }

    skies_battle_stage |= work->motion.field_00 > -1.0f ? SKIES_STAGE_RAN | SKIES_STAGE_SHOWS : SKIES_STAGE_RAN; /* port: --weather */
    if (battle_character_push_draw_context(&work->motion) != 0) {
        render_texture_select_list(HOST(inner->resource));
        if (work->motion.field_00 > -1.0f) {
            battle_model_reference_draw(inner);
        }
        battle_character_pop_draw_context();
    }
}

/* --- 0x8007E88C: per-frame motion of a stage foreground object --- */

/*
 * Departure from the decomp: the object is the host battle object (battle_object.h): its model and
 * resource words (+0x00, +0x08) are guest addresses in the retail model reference,
 * and its work record is the host pointer at +0x50, where the decomp declares host
 * pointers that would move it to +0x58.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * On the first frame zeroes the work scale. Then reads the pad (draw_context_init_default) and
 * moves the motion value by the stage state's second step (battle_stage_state) while flag
 * 0x20000000 (clamped at -1) or 0x10000000 (until it reaches 0, then clears the
 * flag) is set, else holds it at 0; mirrors flag 0x08000000 and its two values into
 * the work. When the motion (battle_character_push_draw_context) reports a change it reloads the resource,
 * attaches the object if the value is above -1 and runs battle_character_pop_draw_context.
 */

void battle_stage_foreground_motion(BattleStageBackdropMotionState *state) {
    BattleStageBackdropMotionInner *inner = state->inner;
    BattleStageBackdropMotionWork *work = inner->work;
    BattleStageForegroundMotionContext context;

    switch (state->initialized) {
    case 0:
        state->initialized = 1;
        work->field_0C = 0.0f;
        return;
    default:
        break;
    }

    draw_context_init_default(&context);
    if ((battle_stage_state.flags & 0x20000000u) != 0) {
        work->motion.field_00 += battle_stage_state.channel0_fade_step;
        if (work->motion.field_00 <= -1.0f) {
            work->motion.field_00 = -1.0f;
        }
    } else if ((battle_stage_state.flags & 0x10000000u) != 0) {
        work->motion.field_00 += battle_stage_state.channel0_fade_step;
        if (work->motion.field_00 >= 0.0f) {
            work->motion.field_00 = 0.0f;
            battle_stage_state.flags &= ~0x10000000u;
        }
    } else {
        work->motion.field_00 = 0.0f;
    }

    if ((battle_stage_state.flags & 0x08000000u) != 0) {
        work->field_40 = 1;
        work->field_44 = battle_stage_state.tint_color;
        work->field_48 = battle_stage_state.tint_level;
    } else {
        work->field_40 = 0;
    }

    skies_battle_stage |= work->motion.field_00 > -1.0f ? SKIES_STAGE_RAN | SKIES_STAGE_SHOWS : SKIES_STAGE_RAN; /* port: --weather */
    if (battle_character_push_draw_context(&work->motion) != 0) {
        render_texture_select_list(HOST(inner->resource));
        if (work->motion.field_00 > -1.0f) {
            battle_model_reference_draw(inner);
        }
        battle_character_pop_draw_context();
    }
}

/* --- 0x8007E9E0: create the stage object for one stage record --- */

/*
 * Departure from the decomp: the stage entry (battle_stage_state +0x28) keeps retail 0x14 bytes, so its
 * records and resource node words (+0x00, +0x04) are guest addresses (the node is
 * the host BattleResourceNode, its model file at host +0x08); the stage records
 * keep their retail 0x4C stride with the model and resource words (+0x00, +0x08)
 * guest addresses and +0x40 texture_cache_register_list's 32-bit status. battle_model_record_first_chunk_item returns a host
 * pointer to the retail chunk item, whose model word (+0x00) is already a guest
 * address and whose resource (+0x08) is stored with GUEST(). The object is a host
 * battle object (battle_object.h), allocated at sizeof(BattleObject) instead of
 * retail 0x58, with the 0x54-byte stage extra (retail layout) as the host pointer
 * at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Looks up the stage record's chunk item in the entry's model file (battle_model_record_first_chunk_item),
 * creates a task with the callback for the record's kind (battle_task_kind_callback) and an
 * object holding a copy of the record with the item's model and resource
 * (registering the resource's textures with texture_cache_register_list when it has any), writes
 * the copy back into the stage records and, unless the kind is 0xFF, allocates the
 * 0x54-byte stage extra and resets the model's animation (chunk_edit_set_flag_4000_file,
 * chunk_edit_write_material_file_forward).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_stage_object_create_for_record(int index_wide) {
    u8 index = (u8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleStageState *state;
    BattleStageObjectCreateForRecordEntry *record;
    BattleStageObjectCreateForRecordEntry *entry;
    BattleStageObjectCreateForRecordNode *node;
    u32 *source;
    s32 kind;

    state = &(*(BattleStageState *)&battle_stage_state);
    record = &((BattleStageObjectCreateForRecordEntry *)HOST(state->entries[state->selected].records))[index];
    kind = record->kind_18;
    battle_model_record_first_chunk_item(((BattleStageObjectCreateForRecordDescriptor *)HOST(state->entries[state->selected].resource))->owner_08, &source,
                record->id_16);
    node = task_set_task(task_layer4, battle_task_kind_callback(kind));
    arena_allocate_filled(&node->payload_24, sizeof(BattleObject), 0);
    entry = &node->payload_24->entry_00;
    *entry = ((BattleStageObjectCreateForRecordEntry *)HOST(state->entries[state->selected].records))[index];
    entry->source_08 = GUEST(source + 2);
    if (*(u32 *)HOST(entry->source_08) != 0) {
        entry->handle_40 = texture_cache_register_list((struct ResourceTable *)HOST(entry->source_08));
    } else {
        entry->source_08 = 0;
    }
    entry->object_00 = *source;
    ((BattleStageObjectCreateForRecordEntry *)HOST(state->entries[state->selected].records))[index] = *entry;
    if (kind != 0xFF) {
        arena_allocate_filled(&((BattleStageObjectCreateForRecordPayload *)entry)->inner_4C, 0x54, 0);
        chunk_edit_set_flag_4000_file(HOST(entry->object_00));
        chunk_edit_write_material_file_forward(HOST(entry->object_00), -1, 1);
    }
}

/* --- 0x8007EB74: get a slot's nested payload pointer --- */

/*
 * battle_slot_payload_pointer: get a slot's nested payload pointer.
 *
 * Game: returns the nested pointer of the indexed slot object when the slot exists.
 * In: the slot.
 * Out: the pointer, or null.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_slot_payload_pointer(unsigned int index) {
    SkiesTask* player = ((SkiesTask* *)&battle_piece_tasks)[index];
    int result = 0;

    if (player != 0) {
        result = ((Inner *)TASK_SLOT0(player))->value_3C;
    }
    return result;
}

/* --- 0x8007EB9C: forward to battle_piece_touches --- */

/*
 * battle_piece_touches_forward: forward to battle_piece_touches.
 *
 * Game: calls it and returns.
 * In: as the callee.
 * Out: as the callee.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_piece_touches_forward(int index, int target) {
    return battle_piece_touches(index, target);
}

/* --- 0x8007EBBC: applies a command's hit reaction (battle_command_hit_reaction_one) to its targets for command kinds 2/3/5/8/12 --- */

/* Applies a command's hit reaction (battle_command_hit_reaction_one) to its targets for
   command kinds 2/3/5/8/12. `type` is the battle_move_targeting_code code: 0/5 the target
   at once, 1/3 the target once idle, 2/0x60+ the party, 4/0x20..0x5F the
   enemies, 6 all.
   Returns 0 while a target is not yet idle (state_50 1 or 3), else 1. */
s32 battle_command_apply_hit_reactions(s32 attacker, s32 index, s32 type, s32 mode) {
    s32 result = 0;
    s32 i;
    s32 flags;

    switch (type) {
    case 1:
    case 3:
        if (((BattleCommandApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->state_50 != 3 &&
            ((BattleCommandApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->state_50 != 1) {
            break;
        }

        result = 1;
        /* Command id 0x53 leaves the target in state 5 and sets slot byte +9. */
        if (battle_command_records[attacker].value == 0x53) {
            battle_command_hit_reaction_one(attacker, index);
            ((BattleCommandApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->state_50 = 5;
            battle_slots[index].ready = 1;
        } else {
            battle_command_hit_reaction_one(attacker, index);
        }
        break;

    case 0:
        result = 1;
        battle_command_hit_reaction_one(attacker, index);
        break;

    case 5:
        battle_command_hit_reaction_one(attacker, index);
        result = 1;
        break;

    case 2:
        for (i = 0; i <= 3; i++) {
            if (battle_slot_is_able((s8)i) != 0 &&
                ((BattleCommandApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 3 &&
                ((BattleCommandApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 1) {
                goto done;
            }
        }
        for (i = 0; i <= 3; i++) {
            battle_command_hit_reaction_one(attacker, i);
        }
        result = 1;
        break;

    case 4:
        for (i = 4; i <= 11; i++) {
            if (battle_slot_is_able((s8)i) != 0 &&
                ((BattleCommandApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 3 &&
                ((BattleCommandApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 1) {
                goto done;
            }
        }
        for (i = 4; i <= 11; i++) {
            battle_command_hit_reaction_one(attacker, i);
        }
        result = 1;
        break;

    case 6:
        /* Kind 8: flags_count_set_of_22 counts entries, 0x100 per nonzero flag_group_classes
           byte and 1 per zero byte; each nonzero half selects one group. */
        if (mode == 8) {
            flags = flags_count_set_of_22();
            if (flags & 0xFF00) {
                for (i = 0; i <= 3; i++) {
                    if (battle_slot_is_able((s8)i) != 0 &&
                        ((BattleCommandApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 3 &&
                        ((BattleCommandApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 1) {
                        goto done;
                    }
                }
                for (i = 0; i <= 3; i++) {
                    battle_command_hit_reaction_one(attacker, i);
                }
            }

            if (flags & 0xFF) {
                for (i = 4; i <= 11; i++) {
                    if (battle_slot_is_able((s8)i) != 0 &&
                        ((BattleCommandApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 3 &&
                        ((BattleCommandApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 1) {
                        goto done;
                    }
                }
                for (i = 4; i <= 11; i++) {
                    battle_command_hit_reaction_one(attacker, i);
                }
            }
            result = 1;
        } else {
            for (i = 0; i <= 11; i++) {
                if (battle_slot_is_able((s8)i) != 0 &&
                    ((BattleCommandApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 3 &&
                    ((BattleCommandApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 1) {
                    goto done;
                }
            }
            for (i = 0; i <= 11; i++) {
                battle_command_hit_reaction_one(attacker, i);
            }
            result = 1;
        }
        break;

    default:
        if (type >= 0x20 && type < 0x60) {
            for (i = 4; i <= 11; i++) {
                if (battle_slot_is_able((s8)i) != 0 &&
                    ((BattleCommandApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 3 &&
                    ((BattleCommandApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 1) {
                    goto done;
                }
            }
            for (i = 4; i <= 11; i++) {
                battle_command_hit_reaction_one(attacker, i);
            }
            result = 1;
        } else if (type >= 0x60) {
            for (i = 0; i <= 3; i++) {
                if (battle_slot_is_able((s8)i) != 0 &&
                    ((BattleCommandApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 3 &&
                    ((BattleCommandApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 1) {
                    goto done;
                }
            }
            for (i = 0; i <= 3; i++) {
                battle_command_hit_reaction_one(attacker, i);
            }
            result = 1;
        } else {
            result = 1;
        }
        break;
    }

done:
    return result;
}

/* --- 0x8007F00C: hit reaction of one target (command kinds 2, 3, 5, 8, 12) --- */

/* Applies the hit reaction of attacker attacker's command to slot `index`.
   The effect class comes from the command kind's table (kind 3/8: 0).
   Live targets flagged 0x40 ignore listed classes (state_50 = 5); other
   live ones react (flag 0x20, state 4, battle_slot_apply_command_to_target). */
/*
 * battle_command_hit_reaction_one: hit reaction of one target (command kinds 2, 3, 5, 8, 12).
 *
 * Game: picks the effect class from the command kind and sets the target's reaction state from the
 *   target and attacker flags; called only by battle_command_apply_hit_reactions.
 * In: attacker slot, target slot.
 * Out: none.
 * Side effects: writes the target's state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_command_hit_reaction_one(s32 attacker, s32 index) {
    s32 value;

    /* `value` is only set for kinds 2, 3, 5, 8 and 12, the kinds
       battle_slot_resolve_command_against_target routes here. */
    switch (battle_command_records[attacker].kind) {
    case 3:
    case 8:
        value = 0;
        break;
    case 5:
        value = battle_item_class_byte(battle_command_records[attacker].value);
        break;
    case 12:
        /* Kind 12 indexes the table with the slot, then with the result
           (battle_slot_command_resource_byte uses value_06 instead). */
        value = battle_resource_class_byte(battle_resource_class_byte(attacker));
        break;
    case 2:
        value = battle_weapon_class_byte(battle_command_records[attacker].value);
        break;
    }

    if (battle_slot_is_able((s8)index) != 0) {
        if ((battle_members[index]->status & 0x40) != 0) {
            switch (value) {
            case 3:
            case 4:
            case 5:
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
            case 12:
            case 13:
            case 14:
            case 26:
            case 62:
            case 68:
            case 69:
            case 70:
            case 71:
            case 72:
            case 73:
                ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->state_50 = 5;
                return;
            }
        }

        ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->flags_04 |= 0x20;
        ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->state_50 = 4;
        battle_slot_apply_command_to_target((s16)index);
        if (attacker != index) {
            battle_slots[index].ready = 0;
        }
        return;
    }

    /* Inactive but present target: classes 27/28/39/47 still react;
       others clear the target fields 0x3C..0x4A. */
    if (battle_members[index] != 0 && battle_piece_tasks[index] != 0) {
        switch (value) {
        case 27:
        case 28:
        case 39:
        case 47:
            battle_slot_apply_command_to_target((s16)index);
            if (attacker != index) {
                battle_slots[index].ready = 0;
            }
            break;
        default:
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->field_3C = 0;
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->field_40 = 0;
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->field_44 = -1;
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->field_46 = -1;
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->field_48 = -1;
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->field_4A = -1;
            break;
        }
    }
}

/* --- 0x8007F270: apply a kind-1 command's reaction to its target group --- */

/* Command kind 1 counterpart of battle_command_apply_hit_reactions: applies battle_command_attack_hit_reaction_one to the
   targets chosen by `type`. Types 0 and 5 call battle_slot_apply_command_to_target directly
   (type 5 on the attacker unless flagged 0x18). Returns 0 while a target
   is not idle. */
/*
 * battle_command_attack_apply_hit_reactions: apply a kind-1 command's reaction to its target group.
 *
 * Game: the command-kind-1 counterpart of battle_command_apply_hit_reactions: walks the target
 *   group by targeting type and calls battle_command_attack_hit_reaction_one for each.
 * In: attacker slot, target, type, mode.
 * Out: as the decompiled source.
 * Side effects: writes the targets' states.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 battle_command_attack_apply_hit_reactions(s32 attacker, s32 index, s32 type, s32 mode) {
    s32 result = 0;
    s32 i;
    s32 flags;

    switch (type) {
    case 1:
    case 3:
        if (((BattleCommandAttackApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->state_50 != 3 &&
            ((BattleCommandAttackApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->state_50 != 1) {
            break;
        }
        result = 1;
        battle_command_attack_hit_reaction_one(attacker, index);
        break;

    case 0:
        result = 1;
        battle_slot_apply_command_to_target((s16)index);
        break;

    case 5:
        if ((battle_members[attacker]->status & 0x18) == 0) {
            battle_slot_apply_command_to_target((s16)attacker);
        } else {
            ((BattleCommandAttackApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[attacker]))->field_3C = 0;
            ((BattleCommandAttackApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[attacker]))->field_40 = 0;
            ((BattleCommandAttackApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[attacker]))->field_44 = -1;
            ((BattleCommandAttackApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[attacker]))->field_46 = -1;
            ((BattleCommandAttackApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[attacker]))->field_48 = -1;
            ((BattleCommandAttackApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[attacker]))->field_4A = -1;
        }
        result = 1;
        break;

    case 2:
        for (i = 0; i <= 3; i++) {
            if (battle_slot_is_able((s8)i) != 0 &&
                ((BattleCommandAttackApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 3 &&
                ((BattleCommandAttackApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 1) {
                goto done;
            }
        }
        for (i = 0; i <= 3; i++) {
            battle_command_attack_hit_reaction_one(attacker, i);
        }
        result = 1;
        break;

    case 4:
        for (i = 4; i <= 11; i++) {
            if (battle_slot_is_able((s8)i) != 0 &&
                ((BattleCommandAttackApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 3 &&
                ((BattleCommandAttackApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 1) {
                goto done;
            }
        }
        for (i = 4; i <= 11; i++) {
            battle_command_attack_hit_reaction_one(attacker, i);
        }
        result = 1;
        break;

    case 6:
        if (mode == 8) {
            flags = flags_count_set_of_22();
            if (flags & 0xFF00) {
                for (i = 0; i <= 3; i++) {
                    if (battle_slot_is_able((s8)i) != 0 &&
                        ((BattleCommandAttackApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 3 &&
                        ((BattleCommandAttackApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 1) {
                        goto done;
                    }
                }
                for (i = 0; i <= 3; i++) {
                    battle_command_attack_hit_reaction_one(attacker, i);
                }
            }

            if (flags & 0xFF) {
                for (i = 4; i <= 11; i++) {
                    if (battle_slot_is_able((s8)i) != 0 &&
                        ((BattleCommandAttackApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 3 &&
                        ((BattleCommandAttackApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 1) {
                        goto done;
                    }
                }
                for (i = 4; i <= 11; i++) {
                    battle_command_attack_hit_reaction_one(attacker, i);
                }
            }
            result = 1;
        } else {
            for (i = 0; i <= 11; i++) {
                if (battle_slot_is_able((s8)i) != 0 &&
                    ((BattleCommandAttackApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 3 &&
                    ((BattleCommandAttackApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 1) {
                    goto done;
                }
            }
            for (i = 0; i <= 11; i++) {
                battle_command_attack_hit_reaction_one(attacker, i);
            }
            result = 1;
        }
        break;

    default:
        if (type >= 0x20 && type < 0x60) {
            for (i = 4; i <= 11; i++) {
                if (battle_slot_is_able((s8)i) != 0 &&
                    ((BattleCommandAttackApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 3 &&
                    ((BattleCommandAttackApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 1) {
                    goto done;
                }
            }
            for (i = 4; i <= 11; i++) {
                battle_command_attack_hit_reaction_one(attacker, i);
            }
            result = 1;
        } else if (type >= 0x60) {
            for (i = 0; i <= 3; i++) {
                if (battle_slot_is_able((s8)i) != 0 &&
                    ((BattleCommandAttackApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 3 &&
                    ((BattleCommandAttackApplyHitReactionsInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 1) {
                    goto done;
                }
            }
            for (i = 0; i <= 3; i++) {
                battle_command_attack_hit_reaction_one(attacker, i);
            }
            result = 1;
        } else {
            result = 1;
        }
        break;
    }

done:
    return result;
}

/* --- 0x8007F6E4: hit reaction of one target (command kind 1) --- */

/* Kind 1 counterpart of battle_command_hit_reaction_one, class read via battle_weapon_class_byte. Live
   targets flagged 8, or an attacker flagged 0x200, give state_50 = 5.
   Others react (flag 0x20, state 4, battle_slot_apply_command_to_target), except targets flagged
   0x18, which get state 5 with cleared fields. */
/*
 * battle_command_attack_hit_reaction_one: hit reaction of one target (command kind 1).
 *
 * Game: a target flagged 8, or an attacker flagged 0x200, gives reaction state 5; a target flagged
 *   0x40 resists some classes; otherwise the class picks the reaction.
 * In: attacker slot, target slot.
 * Out: none.
 * Side effects: writes the target's state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_command_attack_hit_reaction_one(s32 attacker, s32 index) {
    s32 value;

    if (battle_slot_is_able((s8)index) != 0 &&
        (battle_members[index]->status & 8) != 0) {
        ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->state_50 = 5;
        return;
    }

    if (battle_slot_is_able((s8)attacker) != 0 &&
        (battle_members[attacker]->status & 0x200) != 0) {
        if (battle_piece_tasks[index] != 0) {
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->state_50 = 5;
        }
        return;
    }

    if (battle_slot_is_able((s8)index) != 0) {
        if ((battle_members[index]->status & 0x40) != 0) {
            value = battle_weapon_class_byte(battle_command_records[attacker].value);
            switch (value) {
            case 3:
            case 5:
            case 7:
            case 9:
            case 11:
            case 12:
            case 14:
            case 26:
                ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->state_50 = 5;
                return;
            case 4:
            case 8:
            case 10:
            case 13:
            case 62:
            case 68:
            case 69:
            case 70:
            case 71:
            case 72:
            case 73:
                break;
            }
        }

        ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->flags_04 |= 0x20;
        ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->state_50 = 4;
        if ((battle_members[index]->status & 0x18) == 0) {
            battle_slot_apply_command_to_target((s16)index);
            if (attacker != index) {
                battle_slots[index].ready = 0;
            }
        } else {
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->state_50 = 5;
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->field_3C = 0;
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->field_40 = 0;
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->field_44 = -1;
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->field_46 = -1;
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->field_48 = -1;
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->field_4A = -1;
        }
        return;
    }

    if (battle_members[index] != 0 && battle_piece_tasks[index] != 0) {
        value = battle_weapon_class_byte(battle_command_records[attacker].value);
        switch (value) {
        case 27:
        case 28:
        case 47:
            if ((battle_members[index]->status & 0x18) == 0) {
                battle_slot_apply_command_to_target((s16)index);
                if (attacker != index) {
                    battle_slots[index].ready = 0;
                }
                break;
            }
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->state_50 = 5;
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->field_3C = 0;
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->field_40 = 0;
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->field_44 = -1;
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->field_46 = -1;
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->field_48 = -1;
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->field_4A = -1;
            break;
        default:
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->field_3C = 0;
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->field_40 = 0;
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->field_44 = -1;
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->field_46 = -1;
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->field_48 = -1;
            ((BattleCommandHitReactionOneInner *)TASK_SLOT0(battle_piece_tasks[index]))->field_4A = -1;
            break;
        }
    }
}

/* --- 0x8007FAB0: resolves slot attacker's executed command against target `index` (-1 = self if flag 0x400000, else done) --- */

/* Resolves slot attacker's executed command against target `index`
   (-1 = self if flag 0x400000, else done). Kind 2 with class 0x2F reacts
   all party members; kinds 2/3/5/8/12 use battle_command_apply_hit_reactions and kind 1
   battle_command_attack_apply_hit_reactions. Returns 1 when done, 0 while waiting. */
s32 battle_slot_resolve_command_against_target(s32 attacker, s32 index) {
    s32 result = 0;
    s32 state;
    s32 i;
    u8 type;

    /* The acting slot enters state_50 = 3. */
    ((BattleSlotResolveCommandAgainstTargetInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[attacker]))->state_50 = 3;

    if (index == -1) {
        if ((battle_members[attacker]->status & 0x00400000) != 0) {
            index = attacker;
        } else {
            return 1;
        }
    }

    state = battle_command_records[attacker].kind;
    type = battle_move_targeting_code(attacker);

    switch (state) {
    case 2:
        if (battle_weapon_class_byte(battle_command_records[attacker].value) == 0x2F) {
            for (i = 0; i <= 3; i++) {
                if (((SkiesTask * *)&battle_piece_tasks)[i] != 0 &&
                    ((BattleSlotResolveCommandAgainstTargetInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 3 &&
                    ((BattleSlotResolveCommandAgainstTargetInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 != 1) {
                    goto done;
                }
            }

            for (i = 0; i <= 3; i++) {
                if (((SkiesTask * *)&battle_piece_tasks)[i] != 0) {
                    ((BattleSlotResolveCommandAgainstTargetInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->flags_04 |= 0x20;
                    ((BattleSlotResolveCommandAgainstTargetInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->state_50 = 4;
                    battle_slot_apply_command_to_target((s16)i);
                    if (attacker != i) {
                        battle_slots[i].ready = 0;
                    }
                }
            }
            result = 1;
        } else {
            result = battle_command_apply_hit_reactions(attacker, index, type, state);
        }
        break;

    case 3:
    case 5:
    case 8:
    case 12:
        result = battle_command_apply_hit_reactions(attacker, index, type, state);
        break;

    case 1:
        result = battle_command_attack_apply_hit_reactions(attacker, index, type, state);
        break;
    }

done:
    return result;
}

/* --- 0x8007FCF0: read a slot payload's signed +6 halfword --- */

/*
 * battle_slot_payload_value_06: read a slot payload's signed +6 halfword.
 *
 * Game: returns the s16 at +6 of the indexed object's nested payload.
 * In: the slot.
 * Out: the value.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s16 battle_slot_payload_value_06(int index) {
    return ((BattleObject *)TASK_SLOT0(battle_character_find_by_id_or_first((s8)index)))->state->event;
}

/* --- 0x8007FD20: let off a slot that a move with an area did not touch --- */

/*
 * battle_slot_release_untouched: whether a target slot was passed over by the acting slot's move.
 *
 * Game: a move with an area (targeting code above 6) gives every slot on the target
 *   side a result, and the move's effect then picks who it really reaches by where
 *   they stand. A character the effect touched is in a hit motion (actor mode 11 to
 *   13, or 0x20); this finds the ones that are not, marks them done, and their piece
 *   task drops the result unapplied.
 * In: the slot; the acting slot acting_battle_slot, the phase current_battle_phase (never during
 *   phase 4), the actor's mode.
 * Out: 1 when the slot is let off (or cannot act), else 0.
 * Side effects: sets the slot's done byte (battle_slots +0x09).
 * Confirmed: a port run on the Mac with --trace-area (2026-11-16): for every traced
 *   move the slots let off were exactly the target side's slots that lost no HP.
 */

s32 battle_slot_release_untouched(s32 index) {
    s32 value;
    s16 state;

    if (current_battle_phase == 4) {
        return 0;
    }

    if (battle_resources_ready() == 1) {
        value = (u8)battle_move_targeting_code(*(s8 *)&(*(u8 *)&acting_battle_slot));
        if (battle_slot_is_able((s8)index) == 0) {
            battle_slots[index].ready = 1;
            return 1;
        }

        if (value > 6) {
            state = ((BattleObject *)TASK_SLOT0(battle_character_find_by_id_or_first((s8)index)))->state->event;
            if (state != 0x20 && (state >= 0x20 || state >= 0xE || state < 0xB)) {
                battle_slots[index].ready = 1;
                skies_trace_area_released(index, state); /* skies: --trace-area */
                return 1;
            }
        }
    }

    return 0;
}

/* --- 0x8007FE0C: skip the straight run of a grid path --- */

/*
 * battle_piece_path_skip_straight_run: skip the straight run of a grid path.
 *
 * Game: advances the path cursor over the following (x, y) pairs (up to 11) that continue the
 *   first step's straight line.
 * In: the work record.
 * Out: none.
 * Side effects: writes the cursor.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_piece_path_skip_straight_run(Work *work)
{
    s8 index;
    s8 dx;
    s8 dy;
    s32 i;
    s32 k;
    s32 ex;
    s32 ey;
    s8 bx;
    s8 by;
    s8 ddy;
    s8 ddx;
    s8 px;
    s8 py;
    s8 first;

    index = work->cursor_15;
    px = work->x_0C;
    py = work->y_0D;
    first = work->pairs_17[index * 2];
    if (first == -1) {
        return;
    }
    i = k = 0;
    dx = first - px;
    dy = work->pairs_17[index * 2 + 1] - py;
    for (; i <= 10; i++) {
        if (work->pairs_17[(index + i + 1) * 2] == -1) {
            break;
        }
        ex = (s8)(work->pairs_17[(index + i + 1) * 2] - px);
        ey = (s8)(work->pairs_17[(index + i + 1) * 2 + 1] - py);
        if (ex != dx * (i + 2) || ey != dy * (i + 2)) {
            bx = work->pairs_17[(index + i) * 2];
            by = work->pairs_17[(index + i) * 2 + 1];
            ddx = work->pairs_17[(index + i) * 2 + 2] - bx;
            ddy = work->pairs_17[(index + i) * 2 + 3] - by;
            if (dx == ddx || dy == ddy) {
                for (k = 1; k <= 20; k++) {
                    if (work->pairs_17[(index + i + k + 1) * 2] == -1) {
                        break;
                    }
                    ey = (s8)(work->pairs_17[(index + i + k + 1) * 2 + 1] - by);
                    ex = (s8)(work->pairs_17[(index + i + k + 1) * 2] - bx);
                    if (ex != ddx * (k + 2) || ey != ddy * (k + 2)) {
                        break;
                    }
                }
            }
            break;
        }
    }
    work->cursor_15 = index + i + k;
}

/* --- 0x8007FFE8: filter a slot's readiness against its actor state --- */

/*
 * battle_slot_readiness_filter: filter a slot's readiness against its actor state.
 *
 * Game: by mode tests the readiness value; when it is zero and the global conditions allow counts
 *   the per-slot timer up and eventually marks the slot ready.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: writes the timer and slot state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_slot_readiness_filter(int index, int mode) {
    BattleObject *body = ((BattleObject *)TASK_SLOT0(((SkiesTask * (*)(int))battle_character_find_by_id_or_first)((s8)index)));
    int result = battle_slots[index].ready;
    s16 state = body->state->event;
    if (result) {
        switch (mode) {
        case 0: case 1: case 2: case 3:
            if (state != 2 && state != 7 && state != 11 && state != 32 && state != 13) result = -1;
            break;
        case 4:
            if (state != 3 && state != 6) result = -1;
            break;
        case 5: case 6: case 17:
            if (state != 4 && state != 8) result = -1;
            break;
        case 7: if (state != 5) result = -1; break;
        case 8: if (state != 12) result = -1; break;
        case 9: if (state != 17) result = -1; break;
        case 10: if (state != 20) result = -1; break;
        case 18:
            if (state != 11 && state != 32 && state != 13 && state != 12) result = -1;
            break;
        case 11: case 12: case 13: case 14: case 15: case 16:
        case 19: case 20: case 21: case 22: break;
        }
    }
    if (!result && battle_resources_ready() == 1 && current_battle_phase != 4) {
        if (((s16 *)&battle_slot_wait_counters)[index]++ > 30) {
            if (((s16 *)&battle_slot_wait_counters)[index] > 240) {
                ((s16 *)&battle_slot_wait_counters)[index] = 0;
                battle_slots[index].ready = 1;
                return 1;
            }
        }
    }
    return result;
}

/* --- 0x800801A8: piece task: wait, then run the queued callback --- */

/*
 * Departure from the decomp: the task header is the host SkiesTask (task.h), whose callback at +0x00
 * is an 8-byte host pointer, so the decomp's view `callback; pad[0x15]; ...` of the
 * piece tasks in battle_piece_tasks put the state byte at host +0x1D; the pad is 0x11 bytes
 * here, which keeps it at retail +0x19 (and slot 0 at host +0x28). The grid piece
 * keeps its retail layout (battle_piece.h): its next-callback word +0x10 holds the
 * guest address of a retail function, so it is tested as a u32 and installed into the
 * task through HOST().
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * State 0 waits for the piece's motion 0x16 (battle_slot_readiness_filter), restarts its idle motion
 * and moves to state 1; state 1 waits for motion 0 and, when the piece has a queued
 * callback (+0x10), installs it as the task's callback in state 0 and clears it.
 */

void battle_piece_task_wait_then_callback(BattlePieceTaskWaitThenCallbackObject *object) {
    s16 index;

    index = object->state_24->index;
    switch (object->state) {
    case 0:
        if (((int (*)(int, int))battle_slot_readiness_filter)(index, 0x16) != 0) {
            ((void (*)(s16, int))battle_slot_pick_idle_state)(index, 0);
            object->state = 1;
        }
        break;

    case 1:
        if (((int (*)(int, int))battle_slot_readiness_filter)(index, 0) != 0) {
            if (((BattlePieceTaskWaitThenCallbackState *)TASK_SLOT0(battle_piece_tasks[index]))->callback_10 != 0) {
                battle_piece_tasks[index]->callback = (void (*)(BattlePieceTaskWaitThenCallbackObject *))
                    HOST(((BattlePieceTaskWaitThenCallbackState *)TASK_SLOT0(battle_piece_tasks[index]))->callback_10);
                battle_piece_tasks[index]->state = 0;
                ((BattlePieceTaskWaitThenCallbackState *)TASK_SLOT0(battle_piece_tasks[index]))->callback_10 = 0;
            }
        }
        break;
    }
}

/* --- 0x80080278: piece task: start a queued command --- */

/*
 * Departure from the decomp: the
 * task header is the host SkiesTask (task.h), whose callback at +0x00 is an 8-byte
 * host pointer, so the decomp's view `callback; pad[0x15]; ...` of the piece tasks in
 * battle_piece_tasks put the state byte at host +0x1D; the pad is 0x11 bytes here, which
 * keeps it at retail +0x19 (and slot 0 at host +0x28). The grid piece keeps its
 * retail layout (battle_piece.h): its next-callback word +0x10 holds the guest
 * address of a retail function, so it is tested as a u32 and installed into the task
 * through HOST().
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * When the piece has a queued callback (+0x10), switches the task to battle_piece_task_wait_then_callback in
 * state 0 and, once motion 0x16 is reached, picks the slot's target cell (battle_board_collect_candidates
 * over twelve work entries; mode 2 for the party, 1 for enemies), stores it and
 * starts motion 2; returns 1. Returns 0 with nothing queued.
 */

int battle_piece_task_start_command(BattlePieceTaskStartCommandObject *object)
{
    BattlePieceTaskWaitThenCallbackState *state;
    s16 index;
    int count;
    s32 value;

    state = object->state;
    index = state->index;
    state = ((BattlePieceTaskWaitThenCallbackState *)TASK_SLOT0(battle_piece_tasks[index]));
    if (state->callback_10 != 0) {
        battle_piece_tasks[index]->callback = battle_piece_task_wait_then_callback;
        battle_piece_tasks[index]->state = 0;
        if (((int (*)(int, int))battle_slot_readiness_filter)(index, 0x16) != 0) {
            if (index <= 3) {
                for (count = 0; count < 12; count++) {
                    board_step_candidates[count].distance = 127;
                    board_step_candidates[count].slot = -1;
                }
                battle_board_collect_candidates(index, board_step_candidates, 2);
                value = board_step_candidates[0].slot;
            } else {
                for (count = 0; count < 12; count++) {
                    board_step_candidates[count].distance = 127;
                    board_step_candidates[count].slot = -1;
                }
                battle_board_collect_candidates(index, board_step_candidates, 1);
                value = board_step_candidates[0].slot;
            }
            battle_slots[index].value_0D = value;
            ((void (*)(s16, int))battle_slot_pick_idle_state)(index, 2);
        }
        return 1;
    }

    return 0;
}

/* --- 0x80080438: interrupt a piece task --- */

/*
 * Departure from the decomp: the piece task
 * keeps its grid piece at slot 0, host +0x28 (task.h), where the decomp reads retail
 * +0x24. The task's callback (+0x00, a host function pointer) and state (+0x19) are
 * where the decomp writes them.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header); Decision 0010.
 *
 * In battle modes 3, 5, 6 or with lbl_80347348 == 1: clears the piece's bit in
 * battle_turn_wait_bits, switches its task to battle_piece_task_start_command in state 0, clears the piece's +0x50
 * byte and returns 1; else 0.
 */

s32 battle_piece_task_interrupt(u8 *object) {
    u8 *state;
    s16 index;

    state = *(u8 **)(object + 0x28);
    index = *(s16 *)state;

    if ((u32)(current_battle_phase - 5) <= 1 ||
        current_battle_phase == 3 ||
        lbl_80347348 == 1) {
        battle_turn_wait_bits &= ~(1 << index);
        *(void (**)(void))((u8 * *)&battle_piece_tasks)[index] = battle_piece_task_start_command;
        ((u8 * *)&battle_piece_tasks)[index][0x19] = 0;
        (*(u8 **)(object + 0x28))[0x50] = 0;
        return 1;
    }
    return 0;
}

/* --- 0x800804B8: piece task idle callback --- */

/*
 * Departure from the decomp: the task header
 * is the host SkiesTask (task.h), whose callback at +0x00 is an 8-byte host pointer,
 * so the decomp's view `callback; pad[0x15]; ...` of the piece tasks in battle_piece_tasks
 * put the state byte at host +0x1D; the pad is 0x11 bytes here, which keeps it at
 * retail +0x19 (and slot 0 at host +0x28). The grid piece keeps its retail layout
 * (battle_piece.h): its next-callback word +0x10 holds the guest address of a retail
 * function, so it is tested as a u32 and installed into the task through HOST().
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * When the piece has a queued callback (+0x10), switches the task to battle_piece_task_wait_then_callback in
 * state 0 and, once motion 0x16 is reached, picks the slot's target cell
 * (battle_board_collect_candidates; mode 2 for the party, 1 for enemies), stores it and starts motion 2.
 */

void battle_piece_task_idle(BattlePieceTaskStartCommandObject *object)
{
    BattlePieceTaskWaitThenCallbackState *state;
    s16 index;
    int count;
    s32 value;

    state = object->state;
    index = state->index;
    state = ((BattlePieceTaskWaitThenCallbackState *)TASK_SLOT0(battle_piece_tasks[index]));
    if (state->callback_10 != 0) {
        battle_piece_tasks[index]->callback = battle_piece_task_wait_then_callback;
        battle_piece_tasks[index]->state = 0;
        if (((int (*)(int, int))battle_slot_readiness_filter)(index, 0x16) != 0) {
            if (index <= 3) {
                for (count = 0; count < 12; count++) {
                    board_step_candidates[count].distance = 127;
                    board_step_candidates[count].slot = -1;
                }
                battle_board_collect_candidates(index, board_step_candidates, 2);
                value = board_step_candidates[0].slot;
            } else {
                for (count = 0; count < 12; count++) {
                    board_step_candidates[count].distance = 127;
                    board_step_candidates[count].slot = -1;
                }
                battle_board_collect_candidates(index, board_step_candidates, 1);
                value = board_step_candidates[0].slot;
            }
            battle_slots[index].value_0D = value;
            ((void (*)(s16, int))battle_slot_pick_idle_state)(index, 2);
        }
    }
}

/* --- 0x8008066C: restores slot's footprint on the 11-wide board --- */

/* Restores slot's footprint on the 11-wide board: copies the columns x rows block at the slot's
 * payload position from the saved grid (board_grid_empty) back into the live grid (board_grid).
 * Both loops are do-while (at least one cell), with signed-byte counters. Returns slot. */
s32 battle_board_restore_footprint(s32 slot)
{
    SkiesBattleMember *record;
    s8 x;
    s8 width;
    s8 height;
    s8 i;
    s8 j;
    BattleBoardRestoreFootprintPayload *payload;
    s8 y;

    payload = ((BattleBoardRestoreFootprintPayload *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[slot]));
    record = battle_members[slot];
    width = record->width;
    height = record->height;
    x = payload->column_0C;
    y = payload->row_0D;
    j = 0;
    do {
        i = 0;
        do {
            board_grid[(x + i) + (y + j) * 11] = board_grid_empty[(x + i) + (y + j) * 11];
            i++;
        } while (i < width);
        j++;
    } while (j < height);
    return slot;
}

/* --- 0x80080710: choose a one-cell step away from the nearest candidate --- */

/*
 * battle_piece_step_away_from_target: choose a one-cell step away from the nearest candidate.
 *
 * Game: tries a step, re-collects the candidates from the new cell and keeps the step only when
 *   the best candidate's cost rises.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: writes the candidate table board_step_candidates and the piece.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_piece_step_away_from_target(BattlePieceStepAwayFromTargetData *data, s32 mode)
{
    BattlePieceStepAwayFromTargetPosition position;
    s16 index;
    s32 current;
    s32 i; /* entry counter, reused for the stepped x coordinate */
    s32 target;
    s8 y;
    s32 previous;
    BattlePieceStepAwayFromTargetTarget *goal;
    s8 sx;
    s8 sy;
    s8 dx;
    s8 dy;
    s8 x;
    s8 ny;
    s8 *grid;
    s32 step_y;

    index = data->index_00;
    for (i = 0; i < 12; i++) {
        board_step_candidates[i].distance = 127;
        board_step_candidates[i].slot = -1;
    }
    battle_board_collect_candidates(index, board_step_candidates, mode);
    position.pair = *(u16 *)&data->x_0C;
    previous = board_step_candidates[0].cost;
    target = board_step_candidates[0].slot;
    if (target == -1) {
        data->next_x_17 = 0;
        data->next_y_18 = 0;
    } else {
        ny = y = position.bytes[1];
        x = position.bytes[0];
        sy = y;
        sx = x;
        grid = (*(s8 * *)&board_grid);
        goal = ((BattlePieceStepAwayFromTargetTarget *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]));
        dx = sx - goal->x_0C;
        dy = sy - goal->y_0D;
        if (dx == 0) {
            if (dy > 0) {
                if (battle_board_formation_fits(x, (s8)(sy + 1), grid, index) != 0) {
                    ny++;
                } else if ((s8)x > 5) {
                    if (battle_board_formation_fits((s8)(sx - 1), ny, grid, index) != 0) {
                        x--;
                    } else if (battle_board_formation_fits((s8)(sx + 1), ny, grid, index) != 0) {
                        x++;
                    }
                } else {
                    if (battle_board_formation_fits((s8)(sx + 1), ny, grid, index) != 0) {
                        x++;
                    } else if (battle_board_formation_fits((s8)(sx - 1), ny, grid, index) != 0) {
                        x--;
                    }
                }
            } else {
                if (battle_board_formation_fits(x, (s8)(sy - 1), grid, index) != 0) {
                    ny--;
                } else if ((s8)x > 5) {
                    if (battle_board_formation_fits((s8)(sx - 1), ny, grid, index) != 0) {
                        x--;
                    } else if (battle_board_formation_fits((s8)(sx + 1), ny, (*(s8 * *)&board_grid), index) != 0) {
                        x++;
                    }
                } else {
                    if (battle_board_formation_fits((s8)(sx + 1), ny, (*(s8 * *)&board_grid), index) != 0) {
                        x++;
                    } else if (battle_board_formation_fits((s8)(sx - 1), ny, (*(s8 * *)&board_grid), index) != 0) {
                        x--;
                    }
                }
            }
        }
        if (dx > 0) {
            if (dy == 0) {
                i = (s8)x + 1;
                if (battle_board_formation_fits((s8)i, ny, (*(s8 * *)&board_grid), index) != 0) {
                    x++;
                } else {
                    step_y = (s8)ny;
                    if (step_y > 5) {
                        if (battle_board_formation_fits((s8)i, (s8)(step_y - 1), (*(s8 * *)&board_grid), index) != 0) {
                            x++;
                            ny--;
                        } else if (battle_board_formation_fits((s8)i, (s8)(step_y + 1), grid, index) != 0) {
                            x++;
                            ny++;
                        }
                    } else {
                        if (battle_board_formation_fits((s8)i, (s8)(step_y + 1), grid, index) != 0) {
                            x++;
                            ny++;
                        } else if (battle_board_formation_fits((s8)i, (s8)(step_y - 1), grid, index) != 0) {
                            x++;
                            ny--;
                        }
                    }
                }
            }
            if (dy > 0) {
                i = (s8)x + 1;
                step_y = (s8)ny + 1;
                if (battle_board_formation_fits((s8)i, (s8)step_y, grid, index) != 0) {
                    x++;
                    ny++;
                } else if (dx > dy) {
                    if (battle_board_formation_fits((s8)i, ny, grid, index) != 0) {
                        x++;
                    } else if (battle_board_formation_fits(x, (s8)step_y, grid, index) != 0) {
                        ny++;
                    }
                } else {
                    if (battle_board_formation_fits(x, (s8)step_y, grid, index) != 0) {
                        ny++;
                    } else if (battle_board_formation_fits((s8)i, ny, grid, index) != 0) {
                        x++;
                    }
                }
            }
            if (dy < 0) {
                i = (s8)x + 1;
                step_y = (s8)ny - 1;
                if (battle_board_formation_fits((s8)i, (s8)step_y, grid, index) != 0) {
                    x++;
                    ny--;
                } else if (dx > __abs(dy)) {
                    if (battle_board_formation_fits((s8)i, ny, grid, index) != 0) {
                        x++;
                    } else if (battle_board_formation_fits(x, (s8)step_y, grid, index) != 0) {
                        ny--;
                    }
                } else {
                    if (battle_board_formation_fits(x, (s8)step_y, grid, index) != 0) {
                        ny--;
                    } else if (battle_board_formation_fits((s8)i, ny, grid, index) != 0) {
                        x++;
                    }
                }
            }
        }
        if (dx < 0) {
            if (dy == 0) {
                i = (s8)x - 1;
                if (battle_board_formation_fits((s8)i, ny, grid, index) != 0) {
                    x--;
                } else {
                    step_y = (s8)ny;
                    if (step_y > 5) {
                        if (battle_board_formation_fits((s8)i, (s8)(step_y - 1), grid, index) != 0) {
                            x--;
                            ny--;
                        } else if (battle_board_formation_fits((s8)i, (s8)(step_y + 1), grid, index) != 0) {
                            x--;
                            ny++;
                        }
                    } else {
                        if (battle_board_formation_fits((s8)i, (s8)(step_y + 1), grid, index) != 0) {
                            x--;
                            ny++;
                        } else if (battle_board_formation_fits((s8)i, (s8)(step_y - 1), grid, index) != 0) {
                            x--;
                            ny--;
                        }
                    }
                }
            }
            if (dy > 0) {
                i = (s8)x - 1;
                step_y = (s8)ny + 1;
                if (battle_board_formation_fits((s8)i, (s8)step_y, grid, index) != 0) {
                    x--;
                    ny++;
                } else if (__abs(dx) > dy) {
                    if (battle_board_formation_fits((s8)i, ny, grid, index) != 0) {
                        x--;
                    } else if (battle_board_formation_fits(x, (s8)step_y, grid, index) != 0) {
                        ny++;
                    }
                } else {
                    if (battle_board_formation_fits(x, (s8)step_y, grid, index) != 0) {
                        ny++;
                    } else if (battle_board_formation_fits((s8)i, ny, grid, index) != 0) {
                        x--;
                    }
                }
            }
            if (dy < 0) {
                i = (s8)x - 1;
                step_y = (s8)ny - 1;
                if (battle_board_formation_fits((s8)i, (s8)step_y, grid, index) != 0) {
                    x--;
                    ny--;
                } else if (__abs(dx) > __abs(dy)) {
                    if (battle_board_formation_fits((s8)i, ny, grid, index) != 0) {
                        x--;
                    } else if (battle_board_formation_fits(x, (s8)step_y, grid, index) != 0) {
                        ny--;
                    }
                } else {
                    if (battle_board_formation_fits(x, (s8)step_y, grid, index) != 0) {
                        ny--;
                    } else if (battle_board_formation_fits((s8)i, ny, grid, index) != 0) {
                        x--;
                    }
                }
            }
        }
        data->x_0C = x;
        data->y_0D = ny;
        for (i = 0; i < 12; i++) {
            board_step_candidates[i].distance = 127;
            board_step_candidates[i].slot = -1;
        }
        battle_board_collect_candidates(index, board_step_candidates, mode);
        current = board_step_candidates[0].cost;
        data->x_0C = position.bytes[0];
        data->y_0D = y;
        if (previous < current) {
            data->next_x_17 = x;
            data->next_y_18 = ny;
        } else {
            data->next_x_17 = 0;
            data->next_y_18 = 0;
        }
    }
}

/* --- 0x8008100C: decide whether a target slot can be chosen by the acting slot --- */

/*
 * battle_target_is_selectable: decide whether a target slot can be chosen by the acting slot.
 *
 * Game: accepts the acting slot's own stored target; otherwise the move's targeting code decides:
 *   2 the party, 4 the enemies, 6 anyone, with the further cases of the decompiled source.
 * In: the target slot.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 battle_target_is_selectable(s32 index)
{
    s32 self;
    s32 mode;

    self = battle_command_records[acting_battle_slot].target;
    mode = (u8)battle_move_targeting_code(acting_battle_slot);
    if (index == self) {
        return 1;
    }
    switch (mode) {
    case 2:
        if (index < 4) {
            return 1;
        }
        break;
    case 4:
        if (index >= 4) {
            return 1;
        }
        break;
    case 6:
        return 1;
    }
    if (index >= 0x20 && index < 0x60 && index >= 4) {
        return 1;
    }
    if (index >= 0x60 && index < 4) {
        return 1;
    }
    return 0;
}

/* --- 0x800810FC: reset a slot to state 4 --- */

/*
 * battle_slot_state_reset_to_4: reset a slot to state 4.
 *
 * Game: stores 4 in the slot record (battle_slots), clears its byte +9 and the slot's counter
 *   (battle_slot_wait_counters).
 * In: the slot.
 * Out: none.
 * Side effects: writes the records named.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_slot_state_reset_to_4(int index) {
    short slot = (short)index;

    battle_slots[slot].state = 4;
    battle_slots[slot].ready = 0;
    battle_slot_wait_counters[slot] = 0;
}

/* --- 0x80081134: set a slot's state and restart it --- */

/* Sets slot record battle_slots[index] (16 bytes) state word to `value`,
   clears its byte +9 and the slot counter battle_slot_wait_counters[index]. */
/*
 * battle_slot_state_set_and_restart: set a slot's state and restart it.
 *
 * Game: stores the value in the slot record and clears its byte +9 and counter.
 * In: the slot (16-bit), the state.
 * Out: none.
 * Side effects: writes the records named.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_slot_state_set_and_restart(int index_wide, int value) { short index = (short)index_wide; /* skies: narrowed on entry, as on PowerPC */
    battle_slots[index].state = value;
    battle_slots[index].ready = 0;
    battle_slot_wait_counters[index] = 0;
}

/* --- 0x80081168: change a slot's state, consuming the pending reaction flag --- */

/* Changes the slot state of battle_slots[index] to `value`, restarting
   byte +9 and counter battle_slot_wait_counters only when the state changes. A pending
   reaction flag (0x20) is consumed first and forces state 0x12. */
/*
 * battle_slot_state_change: change a slot's state, consuming the pending reaction flag.
 *
 * Game: when the actor's inner flag 0x20 is set clears it and sets state 0x12; then stores a
 *   differing value and restarts the state.
 * In: the slot, the state.
 * Out: none.
 * Side effects: writes the records named.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_slot_state_change(int index, int value) {
    int slot = (short)index;
    BattleSlotStateChangeInner* inner = ((BattleSlotStateChangeInner *)TASK_SLOT0(((SkiesTask* *)&battle_piece_tasks)[slot]));

    if (inner->flags & 0x20) {
        /* flags & ~0x20. */
        inner->flags = __rlwinm(inner->flags, 0, 27, 25);
        battle_slots[slot].state = 0x12;
    }

    if (value != battle_slots[slot].state) {
        battle_slots[slot].state = value;
        battle_slots[slot].ready = 0;
        battle_slot_wait_counters[slot] = 0;
    }
}

/* --- 0x800811E4: pick a slot's idle state --- */

/* A pending flag (inner +4 bit 0x20) forces the slot into state 0x12 once. */
static inline void consume_pending_reset(int index_wide)
{ s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (((BattleSlotPickIdleStateInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->flags_04 & 0x20) {
        ((BattleSlotPickIdleStateInner *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->flags_04 &= 0xFFFFFFDF;
        battle_slots[index].state = 0x12;
    }
}

static inline void enter_state(int index_wide, s32 state)
{ s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    battle_slots[index].state = state;
    battle_slots[index].ready = 0;
    battle_slot_wait_counters[index] = 0;
}

/* Selects the slot's idle state from mode: 0/1 -> state 0, 2/3 -> state 2,
   plus one when data flag 0x8000 is set. Moving between states of the same
   parity only rewrites the state; anything else restarts it through enter_state.
   A mode outside 0..3 leaves `state` unassigned (retail reads the stale r3). */
/*
 * battle_slot_pick_idle_state: pick a slot's idle state.
 *
 * Game: chooses the idle state from a mode and the member's data flag, restarting only when the
 *   state's parity group changes.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the records named.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_slot_pick_idle_state(int index_wide, s32 mode)
{ s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 alternate = 0;
    s32 state;

    if (((SkiesTask * *)&battle_piece_tasks)[index] == 0) {
        return;
    }
    consume_pending_reset(index);
    if (battle_members[index]->status & 0x8000) {
        alternate = 1;
    }
    switch (mode) {
    case 0:
    case 1:
        state = alternate != 0;
        break;
    case 2:
    case 3:
        state = 2;
        if (alternate) {
            state = 3;
        }
        break;
    }
    switch (battle_slots[index].state) {
    case 0:
    case 2:
        if (state == 0 || state == 2) {
            battle_slots[index].state = state;
            return;
        }
        break;
    case 1:
    case 3:
        if (state == 1 || state == 3) {
            battle_slots[index].state = state;
            return;
        }
        break;
    }
    consume_pending_reset(index);
    if (state != battle_slots[index].state) {
        enter_state(index, state);
    }
}

/* --- 0x80081350: copy the board grid and mark a piece's cell --- */

/*
 * battle_board_copy_grid_and_mark_piece: copy the board grid and mark a piece's cell.
 *
 * Game: copies the square byte block board_grid_empty into board_grid and fills the object's cell
 *   with its index + 0x50.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes board_grid.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_board_copy_grid_and_mark_piece(BattleBoardCopyGridAndMarkPieceData *data, int index_wide, int count_wide, int source_column_wide, int source_row_wide)
{ s16 index = (s16)index_wide; s16 count = (s16)count_wide; s8 source_column = (s8)source_column_wide; s8 source_row = (s8)source_row_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 destination_column = data->column;
    s8 destination_row = data->row;
    int column;
    int row;

    for (column = 0; column < count; column++) {
        for (row = 0; row < count; row++) {
            board_grid[(source_row + row) * 0xB + source_column + column] =
                board_grid_empty[(source_row + row) * 0xB + source_column + column];
        }
    }

    for (column = 0; column < count; column++) {
        for (row = 0; row < count; row++) {
            board_grid[(destination_row + row) * 0xB + destination_column + column] =
                index + 0x50;
        }
    }
}

/* --- 0x80081648: mark the cells a piece crossed on its last move --- */

/* Walk a piece's footprint from its previous square toward its current one,
 * restoring each intermediate square and stamping the current square. */
/*
 * battle_piece_trace_path: mark the cells a piece crossed on its last move.
 *
 * Game: from the piece's previous and current cell steps along the larger axis and marks each
 *   footprint on the way; returns at once when it has not moved.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the grid.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_piece_trace_path(BattlePiece *piece, int slot_wide)
{ s16 slot = (s16)slot_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 x;
    s8 y;
    s8 previous_x;
    s8 previous_y;

    x = piece->x_0C;
    y = piece->y_0D;
    previous_x = piece->previous_x_0E;
    previous_y = piece->previous_y_0F;
    if (x != previous_x || y != previous_y) {
        s8 size;
        s8 steps;
        s8 step_y;
        s8 step_x;
        s32 i;
        s8 dx;
        s8 dy;

        dx = previous_x - x;
        dy = previous_y - y;
        size = battle_members[slot]->width;
        if (__abs(dx) > __abs(dy)) {
            steps = __abs(dx);
            step_x = dx / steps;
            step_y = dy / steps;
        } else {
            steps = __abs(dy);
            step_x = dx / steps;
            step_y = dy / steps;
        }
        for (i = 0; i < steps; i++) {
            battle_board_copy_grid_and_mark_piece(piece, slot, size, previous_x - i * step_x, previous_y - i * step_y);
        }
    }
}

/* --- 0x8008178C: move a piece's footprint to a cell if it fits --- */

/*
 * battle_piece_try_move_footprint: move a piece's footprint to a cell if it fits.
 *
 * Game: tests whether the slot's footprint (size at member +0xAC) can occupy the cell on the
 *   11-wide grid board_grid and, if so, moves it and its placement there.
 * In: slot, x, y.
 * Out: 1 when moved.
 * Side effects: writes the grid and battle_setup.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 battle_piece_try_move_footprint(BattlePiece *piece, int x_wide, int y_wide, int slot_wide)
{ s8 x = (s8)x_wide; s8 y = (s8)y_wide; s16 slot = (s16)slot_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 i;
    s32 j;
    s8 size;
    s8 cell;
    s8 previous_x;
    s8 previous_y;

    size = battle_members[slot]->width;
    for (i = 0; i < size; i++) {
        for (j = 0; j < size; j++) {
            cell = (*(s8 * *)&board_grid)[(x + i) + (y + j) * 11];
            if (cell >= 0x50 && cell < 0x60 && cell != slot + 0x50) {
                return 0;
            }
        }
    }
    previous_x = piece->x_0C;
    previous_y = piece->y_0D;
    piece->previous_x_0E = previous_x;
    piece->previous_y_0F = previous_y;
    for (i = 0; i < size; i++) {
        for (j = 0; j < size; j++) {
            (*(s8 * *)&board_grid)[(x + i) + (y + j) * 11] = slot + 0x50;
        }
    }
    piece->x_0C = x;
    piece->y_0D = y;
    battle_setup.slots[slot].x = battle_board_cell_position(x, size);
    battle_setup.slots[slot].z = battle_board_cell_coordinate(y, size);
    return 1;
}

/* --- 0x800819D0: test and start a status interaction between two slots --- */

/*
 * battle_slot_try_status_on_target: the counterattack roll of a weapon hit.
 *
 * Game: after battle_board_attack_resolve has resolved a weapon hit on the attacker's chosen target, the
 *   target answers with a counterattack when it can act, is on the other side, was not
 *   hit critically (its motion record's kind +0x08 is not 2) and either has a forced
 *   counter (flags 0x2 or 0x800000) or passes the roll of its chance (+0xB4) with
 *   counters enabled (+0xBA). The kind of counter (+0x0C of its command record) comes
 *   from its config flags (+0xAE 0x40, or 0x80 against a source in motion 7), and the
 *   chance is then reset (100 with a forced counter, else 0).
 * In: the attacking slot and the target slot.
 * Out: 1 when the target counterattacks, else 0.
 * Side effects: draws from the battle RNG for the roll; the target's command record
 *   +0x0C and member +0xB4.
 * Confirmed: read from code (2026-11-16) for the live battles prototype, whose timed guard
 *   forces the counter through skies_live_battle_counter (src/features/live_battle;
 *   the development notes, "Timed guard and the counter stat"); with
 *   --live-battles off that call returns 0 and draws nothing.
 */
int battle_slot_try_status_on_target(int source_wide, int target)
{ s16 source = (s16)source_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 target_index = (s16)target;
    SkiesBattleMember *object = battle_members[target_index];
    SkiesBattleMember **objects = battle_members;

    if ((object->status & 0x6D00) != 0) {
        return 0;
    }

    if ((target_index < 4 && source < 4) ||
        ((s16)target >= 4 && source >= 4)) {
        return 0;
    }

    if (battle_slots[target_index].kind_08 == 2) {
        return 0;
    }

    if ((object->status & 0x2) == 0 &&
        (object->status & 0x800000) == 0 &&
        skies_live_battle_counter(source, target_index) == 0) { /* skies: --live-battles' timed guard */
        if (object->base_rank == 0) {
            return 0;
        }

        if (game_rand() % 100 >= object->counter_chance) {
            return 0;
        }
    }

    if (battle_slots[source].state == 7) {
        if ((objects[target_index]->flags & 0x80) == 0) {
            return 0;
        }
        ((u8 (*)[0x20])&battle_command_records)[target_index][0x0C] = 1;
    } else if ((objects[target_index]->flags & 0x40) == 0) {
        ((u8 (*)[0x20])&battle_command_records)[target_index][0x0C] = 1;
    } else {
        ((u8 (*)[0x20])&battle_command_records)[target_index][0x0C] = 0;
    }

    if ((object->status & 0x2) != 0 ||
        (object->status & 0x800000) != 0) {
        object->counter_chance = 100;
    } else {
        object->counter_chance = 0;
    }

    return 1;
}

/* --- 0x80081B94: resolve a board attack on a slot --- */

static inline void link_targets(int index_wide, int linked_wide, int target_wide)
{ s16 index = (s16)index_wide; u8 linked = (u8)linked_wide; s16 target = (s16)target_wide; /* skies: narrowed on entry, as on PowerPC */
    battle_command_records[index].linked_0A = linked;
    battle_command_records[index].target_0B = target;
    battle_slots[index].flag_0A = linked;
    battle_slots[index].byte_0B = target;
    battle_slots[index].byte_0C = battle_command_records[index].flag_0C;
    battle_slots[index].target = battle_command_records[index].target_0B;
    /* skies: with --live-battles the slot may be struck in the middle of its own swing, which
     * retail's turns rule out: the swing keeps its target, or it would land on the slot itself. */
    if (skies_live_battle_swing_target(index) >= 0) {
        battle_slots[index].target = (u8)skies_live_battle_swing_target(index);
    }
}

/*
 * battle_board_attack_resolve: resolves a weapon hit of `attacker` on the slot `index_wide`.
 *
 * Game: the hit chain of the Attack command (docs/game/battles.md, "Hits and damage"):
 *   battle_roll_hit_between_records rolls miss (0), hit (1) or critical (2); a target with flag 0x4 takes
 *   nothing (kind 4) and a guarding one (flag 0x1) is guarded (kind 3);
 *   battle_attack_power_and_hit gives the damage, which goes to the target's piece
 *   (+0x3C). A hit short of the target's HP may give a status (battle_roll_cross_side_status), and the
 *   attacker's chosen target may answer with a counterattack (battle_slot_try_status_on_target), resolved at
 *   once on the attacker; a hit that takes all its HP marks it knocked out (kind 5).
 * In: the target slot and the attacking slot.
 * Out: nothing the caller reads (see below).
 * Side effects: the target's motion record kind (+0x08), its command record's result
 *   (+0x08) and links (+0x0A, +0x0B), its piece's result halfwords (+0x3C..+0x4A);
 *   draws from the battle RNG.
 * Confirmed: read from code (2026-11-16) for the live battles prototype; counters seen in
 *   runs. The skies_live_battle_ calls (one of them in
 *   link_targets) are --live-battles' guard, strike scaling and a struck swinger's target, and
 *   change nothing without it.
 *
 * Retail keeps r3 out of every scratch web after battle_attack_power_and_hit (lis r4, li r4, 5,
 * lbz r4) on all exit paths: an s32 definition with no return statement, as
 * bound_sfx_slots_service (standing allowance). The only caller (battle_slot_apply_command_to_target) ignores the value. */
s32 battle_board_attack_resolve(int index_wide, int attacker_wide)
{ s16 index = (s16)index_wide; s16 attacker = (s16)attacker_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleBoardAttackResolveData *data;
    s32 result;
    s32 kind;
    s16 value;

    data = ((BattleBoardAttackResolveData *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]));
    data->field_44 = 0;
    data->field_46 = -1;
    data->field_48 = -1;
    data->field_4A = -1;
    skies_live_battle_before_hit(attacker, index); /* skies: --live-battles' guard (src/features/live_battle) */
    kind = battle_roll_hit_between_records(attacker, index);
    result = kind;
    if (kind != 0) {
        if (battle_members[index]->status & 4) {
            kind = 4;
        } else if (battle_members[index]->status & 1) {
            kind = 3;
        }
    }
    battle_slots[index].kind_08 = kind;
    battle_command_records[index].result_08 = result;
    value = battle_attack_power_and_hit(attacker, index, kind, result);
    value = (s16)skies_live_battle_hit(attacker, index, kind, value); /* skies: --live-battles' strike damage */
    data->value_3C = value;
    battle_command_records[index].linked_0A = 0;
    link_targets(index, 0, index);
    if (kind != 0) {
        if (kind != 4 || (battle_members[index]->status & 0x800000)) {
            if (battle_members[index]->hp > value) {
                battle_roll_cross_side_status(attacker, index);
                if (index == battle_command_records[attacker].target) {
                    switch (battle_command_records[index].reaction_09) {
                    case 5:
                    case 6:
                    case 0x44:
                        break;
                    default:
                        if (((s32 (*)(int, s16))battle_slot_try_status_on_target)(attacker, index) != 0) {
                            battle_slot_apply_command_to_target(attacker);
                            link_targets(index, 1, attacker);
                        }
                        break;
                    }
                }
            } else {
                battle_slots[index].kind_08 = 5;
                battle_command_records[index].linked_0A = 0;
                battle_slots[index].flag_0A = 0;
                battle_command_records[index].target_0B = index;
                battle_slots[index].byte_0B = index;
            }
        }
    }
}

/* --- 0x80081DE0: start an action on the chosen target and pick its effect --- */

/* Retail passes value in r5; the selector returns its signed-byte result. */

/* Returns the computed value, or the selected effect result when that path runs. */
/*
 * battle_action_begin_on_target: start an action on the chosen target and pick its effect.
 *
 * Game: records the computed value and, when the target's limit exceeds it, selects an effect
 *   result through battle_roll_cross_side_status; otherwise (the value is at least the
 *   target's HP, +0x14) marks the target knocked out (battle_slots +0x08 = 5), which on the
 *   host --easy-battles skips for a party member it holds up (skies_easy_battles_holds).
 * In: target, source (16-bit).
 * Out: 0 or the value, else the roll's result.
 * Side effects: writes the records named.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s16 battle_action_begin_on_target(int target_wide, int source_wide)
{ s16 target = (s16)target_wide; s16 source = (s16)source_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleActionBeginOnTargetState *state = ((BattleActionBeginOnTargetState *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]));
    s32 kind;
    s32 result;
    s16 value;

    state->value_44 = 0;
    state->value_46 = -1;
    state->value_48 = -1;
    state->value_4A = -1;
    kind = battle_predicate_true(source, target);
    result = kind;
    if (kind != 0) {
        if (battle_members[target]->status & 4) {
            kind = 4;
        } else if (battle_members[target]->status & 1) {
            kind = 3;
        }
    }
    battle_slots[target].kind_08 = kind;
    battle_command_records[target].result_08 = result;
    value = battle_attack_power_and_hit(source, target, kind, result);
    state->result_3C = value;
    if (value != 0) {
        if (battle_members[target]->hp > value) {
            return (s16)((s8 (*)(int, int, s32))battle_roll_cross_side_status)(source, target, value);
        } else if (!skies_easy_battles_holds(target)) {
            /* skies: --easy-battles holds the party up, so no hit knocks a party member
             * out (src/features/cheats/easy_battles.c). */
            battle_slots[target].kind_08 = 5;
        }
    }
    return value;
}

/* --- 0x80081EF4: apply a slot's pending effect --- */

/*
 * battle_slot_apply_pending_effect: lands the result a slot's piece is holding.
 *
 * Game: the moment a resolved hit takes effect (docs/game/battles.md, "When the damage
 *   lands"). The resolvers (battle_board_attack_resolve, battle_action_dispatch) only fill
 *   a result into the target's piece: the amount (+0x3C, +0x40), three status results
 *   (+0x44..+0x48) and a "result pending" byte (+0x37, set by
 *   battle_slot_apply_command_to_target). This applies that result once: the effect kind
 *   is the acting slot's move class (battle_slot_command_resource_byte, 0 for a weapon
 *   attack, which is plain damage), and battle_effect_apply_to_slot does the rest. A slot
 *   that is down takes only classes 27, 28, 39 and 47.
 * In: the target slot; a value passed through to the effect record's +0x02 (1 from a
 *   character's hit event, 10 from an S-move or enemy action, 0 from a piece task); the
 *   acting slot acting_battle_slot.
 * Out: none.
 * Side effects: clears the piece's pending byte; through battle_effect_apply_to_slot the
 *   target's HP and statuses, and everything a knock-out counts.
 * Confirmed: read from code (2026-11-16) for the live battles design
 *   (the development notes, "Light hits"); not traced in a run.
 */
void battle_slot_apply_pending_effect(int index_wide, int hit_kind_wide) { s16 index = (s16)index_wide; s16 hit_kind = (s16)hit_kind_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 result;
    BattleSlotApplyPendingEffectState* state;

    result = ((s8 (*)(int))battle_slot_command_resource_byte)(acting_battle_slot);

    if (result != 0x1B && result != 0x1C && result != 0x2F && result != 0x27 &&
        battle_slot_is_able((s8)index) == 0) {
        return;
    }

    state = ((BattleSlotApplyPendingEffectState *)TASK_SLOT0(((SkiesTask* *)&battle_piece_tasks)[index]));
    if (state->active == 0) {
        return;
    }

    if (state->field_3C == -1 && state->field_44 == -1 &&
        state->field_46 == -1 && state->field_48 == -1 && state->field_4A == -1) {
        return;
    }

    state->active = 0;
    battle_effect_apply_to_slot(index, hit_kind, result);
}

/* --- 0x80081FEC: classify a slot's command into its resource byte --- */

/*
 * battle_slot_command_resource_byte: classify a slot's command into its resource byte.
 *
 * Game: rejects command state 3 and states outside 0 to 12; states 1, 2 and 8 read the weapon or
 *   resource tables, 5 the item table item_records and 12 the resource table enemy_moves.
 * In: the slot.
 * Out: the byte.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 battle_slot_command_resource_byte(int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (index == battle_command_records[(s8)acting_battle_slot].target &&
        battle_command_records[(s8)acting_battle_slot].kind == 3) {
        return 0;
    }

    switch (battle_command_records[index].kind) {
    case 3:
        return 0;

    case 1:
    case 2:
    case 8: {
        s16 value = battle_command_records[index].value;

        if (index < 4) {
            return magic_records[value].effect;
        }
        return (s8)enemy_moves[value].effect;
    }

    case 5:
        return item_records[battle_command_records[index].value - 0xF0].effect;

    case 12:
        return (s8)enemy_moves[battle_command_records[index].value + 36].effect; /* an enemy special: move N is record N + 36 */

    default:
        return 0;
    }
}

/* --- 0x8008210C: the acting slot's command resource byte (retail's r3 from a void function) --- */

/*
 * Departure from the decomp: returns battle_slot_command_resource_byte's result. The decomp
 * declares this function void, but on the console the callee's result is still in r3 when it
 * returns, and all three callers use it as the return value: battle_party_slot_target_for_command
 * (0x8008571C, retarget bytes 0x1B, 0x1C, 0x2F), battle_slot_task_interaction (0x8008CDA8, how a
 * target reacts: 5, 6, 0x2C and battle_action_reverses_value) and the enemy action task
 * 0x80087074 (summons: 0x2B, 0x40). Declared void, the port's body compiled to a bare `ret`
 * (the callee has no side effects), so every caller read whatever was left in w0: a called
 * enemy's new slot never reached the caller's slot record, CALL CHARA attached the new
 * enemy's character to slot 0, and the battle waited forever on the called enemy's first
 * action (the development notes, "A void function's r3").
 * Port rule: preserve retail ABI and data assumptions.
 *
 * battle_current_slot_command_resource_byte_discard: the acting slot's command resource byte.
 *
 * Game: battle_slot_command_resource_byte(acting_battle_slot): the resource byte of the acting slot's
 *   command (weapon, spell, item or enemy move class), 0 for a guarding or unclassified command.
 * In: none (the acting slot acting_battle_slot).
 * Out: the byte, sign-extended.
 * Side effects: none.
 * Confirmed: traced in a run (2026-11-16): the s35-sail random battle with slot 4's command
 *   written to Call Allies (kind 12, move 0x1D); the compiled void body was a bare `ret`, the
 *   caller's slot record kept target 0 and the battle hung at frame 17387; returning the byte,
 *   the summon's slot reaches battle_slots[source] +4 and the battle goes on.
 */
s32 battle_current_slot_command_resource_byte_discard(void) {
    return battle_slot_command_resource_byte(acting_battle_slot);
}

/* --- 0x80082134: apply the acting slot's command to one target --- */

/*
 * battle_slot_apply_command_to_target: resolves the acting slot's command against one target.
 *
 * Game: by the acting slot's command kind (battle_command_records[acting_battle_slot] +0x00):
 *   Attack (3) runs the weapon hit chain (battle_board_attack_resolve); Magic (1), S-Move (2), Items
 *   (5), Vyse's special commands (8) and enemy actions (12) dispatch the move's
 *   effect class through battle_action_dispatch.
 * In: the target slot; the acting slot acting_battle_slot.
 * Out: nothing.
 * Side effects: marks the target's actor active and fills its result record.
 * Confirmed: read from code (2026-11-16).
 */

void battle_slot_apply_command_to_target(int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    struct { s16 target; int value; } selection;
    selection.target = index;
    selection.value = battle_slot_command_resource_byte(acting_battle_slot);
    if ((s8)selection.value == 27 || (s8)selection.value == 28 || (s8)selection.value == 47 || (s8)selection.value == 39 || battle_slot_is_able((s8)selection.target)) {
        int current;
        ((BattleSlotApplyCommandToTargetBody *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[selection.target]))->active = 1;
        current = acting_battle_slot;
        switch(battle_command_records[current].kind) {
        case 3:
            if (current != selection.target) battle_board_attack_resolve(selection.target,current);
            else battle_action_begin_on_target(selection.target,battle_command_records[selection.target].target);
            break;
        case 1: battle_action_dispatch(current,selection.target,1,selection.value); break;
        case 2:
            battle_action_dispatch(current,selection.target,1,selection.value);
            if (current <= 3) {
                s16 action = battle_command_records[current].value;
                int kind = (u8)magic_records[action].kind;
                if (kind == 2 && action != 56) ((void (*)(s16, s16))battle_slot_apply_pending_effect)(selection.target,10);
            }
            break;
        case 5: battle_action_dispatch(current,selection.target,4,selection.value); break;
        case 8:
            if (battle_command_records[current].value == 61) battle_action_dispatch(current,selection.target,2,selection.value);
            else battle_action_dispatch(current,selection.target,3,selection.value);
            break;
        case 12:
            battle_action_dispatch(current,selection.target,5,selection.value);
            if ((s8)selection.value == 39) ((void (*)(s16, s16))battle_slot_apply_pending_effect)(selection.target,10);
            break;
        }
    }
}

/* --- 0x80082340: test whether a piece moves at least twice --- */

/*
 * Departure from the decomp: the piece task keeps its grid piece at slot 0, host +0x28 (task.h), where
 * the decomp reads retail +0x24.
 * The walk also stops at the end of the 0xD4-byte piece: the phase handler battle_party_slot_choose_target
 * calls this right after battle_piece_validate_candidate has set the move count but before battle_piece_path_walk_and_mark
 * writes the path and its -1 end, so retail walks the zeroed path and on past the
 * piece until some later byte happens to be 0xFF. Every such step counts when the
 * first delta is not 0, so stopping at the piece's end gives retail's answer.
 * Port rule: preserve retail ABI and data assumptions; "Retail bugs the port
 * must handle"; Decision 0009 (task header); Decision 0010.
 *
 * Counts the piece's path steps (+0x17/+0x18 pairs up to a -1 at +0x19) that differ
 * from its cell (+0x0C/+0x0D); returns count >= 2.
 */

int battle_piece_moves_twice(int index)
{
    s8 *state = *(s8 **)(((u8 * *)&battle_piece_tasks)[index] + 0x28);
    s8 *end = state + 0xD4; /* sizeof(BattlePiece) */
    s8 initial_x = state[0x17];
    s8 delta_x;
    s8 delta_y;
    int count = 0;

    if (initial_x == -1) {
        return 0;
    }
    if (state[0x19] == -1) {
        return 0;
    }

    delta_x = initial_x - state[0x0C];
    delta_y = state[0x18] - state[0x0D];

    do {
        if (delta_x != 0 || delta_y != 0) {
            count++;
        }
        state += 2;
    } while (state + 0x19 < end && state[0x19] != -1);

    return count >= 2;
}

/* --- 0x800823E4: walk the rest of a piece's path and mark the grid --- */

/*
 * battle_piece_path_walk_and_mark: walk the rest of a piece's path and mark the grid.
 *
 * Game: asks battle_board_pick_neighbour_by_direction for each step, records the coordinate, marks the visited cell with a
 *   descending marker and ends the stored path with -1; states 1 and 2 cancel the path.
 * In: as the decompiled source.
 * Out: the step count.
 * Side effects: writes the path and grid.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_piece_path_walk_and_mark(s8 *state)
{
    s8 position[2];
    s8 delta[2];
    s8 old_x;
    s8 old_y;
    s8 *path;
    int remaining;
    int count;
    u8 *grid;
    s8 marker;
    s8 grid_y;
    s8 grid_x;
    int offset;

    if (state[0x16] == 1 || state[0x16] == 2) {
        state[0x14] = 0;
        return 0;
    }

    count = ((u8 *)state)[0x14];
    position[0] = state[0x0C];
    path = state;
    remaining = count;
    grid = (u8 *)(state + 0x53);
    position[1] = state[0x0D];
    delta[0] = 0;
    delta[1] = 0;

    while ((s8)remaining > 0) {
        old_x = position[0];
        old_y = position[1];
        battle_board_pick_neighbour_by_direction(position, remaining, grid, delta);
        marker = remaining + 0x60;
        remaining--;
        delta[0] = old_x - position[0];
        delta[1] = old_y - position[1];
        path[0x17] = position[0];
        path[0x18] = position[1];
        path += 2;
        grid_y = position[1];
        grid_x = position[0];
        (board_grid + (s8)grid_y * 11)[(s8)grid_x] = marker;
    }

    offset = (s8)count * 2;
    state[0x17 + offset] = -1;
    return count;
}

/* --- 0x800824F0: choose a neighbouring cell by preferred direction --- */

/*
 * battle_board_pick_neighbour_by_direction: choose a neighbouring cell by preferred direction.
 *
 * Game: from the signed x, y and a packed preferred direction picks one of the eight neighbours on
 *   the 11-wide grid, falling back as the decompiled source describes.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: writes the position.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_board_pick_neighbour_by_direction(s8 *position, int value_wide, u8 *grid, u8 *direction)
{ s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 x = position[0];
    s8 mode = ((s8)direction[0] + 1) * 16 + direction[1] + 1;
    s8 y = position[1];
    s8 *row;

    switch (mode) {
    case 0x00:
        if ((s8)(grid + y * 11)[x - 12] == value) {
            position[1] = y - 1;
            position[0] = x - 1;
            return 1;
        }
        break;
    case 0x01:
        if ((s8)(grid + y * 11)[x - 1] == value) {
            position[0] = x - 1;
            return 1;
        }
        break;
    case 0x02:
        if ((s8)(grid + y * 11)[x + 10] == value) {
            position[1] = y + 1;
            position[0] = x - 1;
            return 1;
        }
        break;
    case 0x10:
        if ((s8)(grid + y * 11)[x - 11] == value) {
            position[1] = y - 1;
            return 1;
        }
        break;
    case 0x12:
        if ((s8)(grid + y * 11)[x + 11] == value) {
            position[1] = y + 1;
            return 1;
        }
        break;
    case 0x20:
        if ((s8)(grid + y * 11)[x - 10] == value) {
            position[1] = y - 1;
            position[0] = x + 1;
            return 1;
        }
        break;
    case 0x21:
        if ((s8)(grid + y * 11)[x + 1] == value) {
            position[0] = x + 1;
            return 1;
        }
        break;
    case 0x22:
        if ((s8)(grid + y * 11)[x + 12] == value) {
            position[1] = y + 1;
            position[0] = x + 1;
            return 1;
        }
        break;
    }
    row = (s8 *)(grid + y * 11);
    if (row[x - 1] == value) {
        position[0] = x - 1;
    } else if (row[x + 1] == value) {
        position[0] = x + 1;
    } else if (row[x - 11] == value) {
        position[1] = y - 1;
    } else if (row[x + 11] == value) {
        position[1] = y + 1;
    } else if (row[x - 12] == value) {
        position[1] = y - 1;
        position[0] = x - 1;
    } else if (row[x + 10] == value) {
        position[1] = y + 1;
        position[0] = x - 1;
    } else if (row[x - 10] == value) {
        position[1] = y - 1;
        position[0] = x + 1;
    } else if (row[x + 12] == value) {
        position[1] = y + 1;
        position[0] = x + 1;
    } else {
        return 0;
    }
    return 1;
}

/* --- 0x80082840: claim a placement cell and queue it --- */

/* The grid is plain char here: retail re-masks the cell (clrlwi.) before the
 * zero test, which a u8 view never emits. */
/*
 * battle_board_claim_cell: claim a placement cell and queue it.
 *
 * Game: rejects cells out of range or refused by the validity check, keeps a claim no larger than
 *   value + 1, otherwise pushes the cell on the shared ring queue and writes value + 1.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: writes the grid and queue.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 battle_board_claim_cell(int x_wide, int y_wide, int value_wide, char *grid, s32 first)
{ s8 x = (s8)x_wide; s8 y = (s8)y_wide; s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 row;
    u8 cell;

    if (x > 11) {
        return 0;
    }
    if (y > 11) {
        return 0;
    }
    if (battle_board_formation_fits(x, y, (u8 *)grid, first) == 0) {
        return 0;
    }
    row = y * 11;
    cell = grid[row + x];
    if (cell <= value + 1 && cell != 0) {
        return 1;
    }
    battle_board_cells[battle_board_cell_count].x = x;
    battle_board_cells[battle_board_cell_count].y = y;
    grid[row + x] = value + 1;
    battle_board_cell_count++;
    if (battle_board_cell_count >= 0x200) {
        battle_board_cell_count = 0;
    }
    return 2;
}

/* --- 0x80082948: spread a claim to a cell's neighbours --- */

/*
 * battle_board_spread_from_cell: spread a claim to a cell's neighbours.
 *
 * Game: tests the four cardinal neighbours and, where the mask tests are clear, the diagonals,
 *   claiming each through battle_board_claim_cell.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the grid and queue.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_board_spread_from_cell(int x_wide, int y_wide, u8 *grid, int index, int other)
{ s8 x = (s8)x_wide; s8 y = (s8)y_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 value = (grid + y * 11)[x];
    s8 mask = 0;

    if (battle_board_claim_cell(x - 1, y, value, grid, index) == 0) {
        mask = 4;
    }
    if (battle_board_claim_cell(x, y - 1, value, grid, index) == 0) {
        mask += 1;
    }
    if (battle_board_claim_cell(x, y + 1, value, grid, index) == 0) {
        mask += 2;
    }
    if (battle_board_claim_cell(x + 1, y, value, grid, index) == 0) {
        mask += 8;
    }

    if ((mask & 5) == 0) {
        battle_board_claim_cell(x - 1, y - 1, value, grid, index);
    }
    if ((mask & 6) == 0) {
        battle_board_claim_cell(x - 1, y + 1, value, grid, index);
    }
    if ((mask & 9) == 0) {
        battle_board_claim_cell(x + 1, y - 1, value, grid, index);
    }
    if ((mask & 10) == 0) {
        battle_board_claim_cell(x + 1, y + 1, value, grid, index);
    }
}

/* --- 0x80082AC0: test whether an actor's square footprint fits at a cell --- */

/*
 * battle_board_formation_fits: test whether an actor's square footprint fits at a cell.
 *
 * Game: every cell of the size x size block must be free of other actors and allowed for the
 *   actor's cell class (member +0xAE bits 0xC).
 * In: x, y, grid, slot.
 * Out: 1 when it fits.
 * Side effects: none.
 * Confirmed: read from the decompiled source. An ASan run (2026-12-25) had Fina step
 *   from the board's wall off the grid, writing its piece's mark into the heap
 *   (the development notes, "A party the story never has stands on the board's wall")
 */
s32 battle_board_formation_fits(int x_wide, int y_wide, u8 *grid, s32 index)
{ s8 x = (s8)x_wide; s8 y = (s8)y_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 mask;
    s32 size;
    s32 i;
    s32 j;
    s32 raw;
    u8 cell;

    mask = ((BattleBoardFormationFitsActor * *)&battle_members)[index]->flags_AE & 0xC;
    size = ((BattleBoardFormationFitsActor * *)&battle_members)[index]->size_AC;
    /* skies: a block that leaves the 121 cells never fits (porting rules on
     * battle_board_place_ship_randomly: "The port must bound the grid access"). */
    if (x + y * 11 < 0 || x + size - 1 + (y + size - 1) * 11 >= 121) {
        return 0;
    }
    switch (mask) {
    case 4:
        for (i = 0; i < size; i++) {
            for (j = 0; j < size; j++) {
                raw = grid[x + i + (y + j) * 11];
                cell = raw;
                if (raw != index + 0x50) {
                    if (cell >= 0x7C) {
                        return 0;
                    }
                    if (cell >= 0x50 && cell <= 0x7F) {
                        return 0;
                    }
                }
            }
        }
        break;
    case 8:
        for (i = 0; i < size; i++) {
            for (j = 0; j < size; j++) {
                raw = grid[x + i + (y + j) * 11];
                cell = raw;
                if (raw != index + 0x50) {
                    if (cell == 0 || cell >= 0x7D) {
                        return 0;
                    }
                    if (cell >= 0x50 && cell <= 0x7F) {
                        return 0;
                    }
                }
            }
        }
        break;
    case 0xC:
        for (i = 0; i < size; i++) {
            for (j = 0; j < size; j++) {
                raw = grid[x + i + (y + j) * 11];
                cell = raw;
                if (raw != index + 0x50) {
                    if (cell >= 0x7D) {
                        return 0;
                    }
                    if (cell >= 0x50 && cell <= 0x7F) {
                        return 0;
                    }
                }
            }
        }
        break;
    }
    return 1;
}

/* --- 0x80082C98: record a formation cell for a pair of actors --- */

/*
 * battle_board_record_formation_cell: record a formation cell for a pair of actors.
 *
 * Game: ignores positions outside 0 to 10; when the footprint fits and battle_board_ship_footprint_fits finds the
 *   placement free appends (x, y) to the list battle_board_cells.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes battle_board_cells.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_board_record_formation_cell(int x_wide, int y_wide, u8 *grid, s32 first, s32 second)
{ s8 x = (s8)x_wide; s8 y = (s8)y_wide; /* skies: narrowed on entry, as on PowerPC */
    void *context;
    void *other;
    s32 row;

    if (x < 0) {
        return;
    }
    if (x > 10) {
        return;
    }
    if (y < 0) {
        return;
    }
    if (y > 10) {
        return;
    }
    context = ((void *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[first]));
    other = ((void *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[second]));
    if (battle_board_formation_fits(x, y, grid, first) == 0) {
        return;
    }
    if (battle_board_ship_footprint_fits(context, other, x, y) == 0) {
        return;
    }
    battle_board_cells[battle_board_cell_count].x = x;
    battle_board_cells[battle_board_cell_count].y = y;
    row = y * 11;
    grid[row + x] = 1;
    battle_board_cell_count++;
    if (battle_board_cell_count >= 0x200) {
        battle_board_cell_count = 0;
    }
}

/* --- 0x80082D8C: test whether a piece can reach another --- */

/*
 * Departure from the decomp: the grid piece keeps its retail layout (battle_piece.h), so its member (+0x08) is a
 * guest address, read through HOST(), and the cell bytes after it stay at retail
 * +0x0C/+0x0D.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * Copies the board grid into the piece's work grid (+0x53), marks the piece's own
 * footprint (and, in mode 4, its home cells), then scores the cells around the other
 * piece (battle_board_record_formation_cell) and fills the cells it can reach.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Retail passes otherIndex in r7 (mr r7, r30 before bl): the callee's unused fifth
   parameter, as in sibling battle_board_record_formation_cell. */

static inline s32 battle_piece_can_reach_reachable(BattlePieceCanReachPiece *piece, int x_wide, int y_wide, u8 *grid, s32 index)
{
    s8 x = (s8)x_wide; s8 y = (s8)y_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 dx;
    s8 dy;

    dx = __abs(piece->pos_0C.x - x);
    dy = __abs(piece->pos_0C.y - y);
    if (dx + dy == 1) {
        return 1;
    }
    if (dx == 1 && dy == 1) {
        if (((s32 (*)(s8, s8, u8 *, s32))battle_board_formation_fits)(x, piece->pos_0C.y, grid, index) == 0) {
            return 0;
        }
        if (((s32 (*)(s8, s8, u8 *, s32))battle_board_formation_fits)(piece->pos_0C.x, y, grid, index) == 0) {
            return 0;
        }
        return 1;
    }
    return 0;
}

s32 battle_piece_can_reach(s32 index, s32 otherIndex)
{
    BattlePieceCanReachPiece *piece;
    BattlePieceCanReachPiece *other;
    BattleBoardClaimCellCell pos;
    BattleBoardClaimCellCell otherPos;
    u8 size;
    u8 *grid;
    u8 *p;
    u8 otherWidth;
    u8 otherHeight;
    u8 i;
    u8 j;
    s8 column;
    s8 row;
    BattleBoardClaimCellCell *cell;

    battle_board_cell_count = 0;
    battle_board_cell_read = 0;
    piece = ((BattlePieceCanReachPiece *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]));
    other = ((BattlePieceCanReachPiece *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[otherIndex]));
    pos = piece->pos_0C;
    otherPos = other->pos_0C;
    memcpy(piece->grid_53, board_grid, 121);
    size = ((BattlePieceCanReachShape *)HOST(piece->shape_08))->width_AC;
    grid = piece->grid_53;
    piece->target_14 = 0;
    if (battle_slots[index].state == 4 && (column = piece->home_0E.x) != 0) {
        for (; column < piece->home_0E.x + size; column++) {
            p = grid + column;
            for (row = piece->home_0E.y; row < piece->home_0E.y + size; row++) {
                p[row * 11] = 0x7D;
            }
        }
        for (column = piece->pos_0C.x; column < piece->pos_0C.x + size; column++) {
            p = grid + column;
            for (row = piece->pos_0C.y; row < piece->pos_0C.y + size; row++) {
                p[row * 11] = index + 0x50;
            }
        }
    }

    i = size;
    while (i-- != 0) {
        row = pos.y;
        j = size;
        while (j-- != 0) {
            if (i != 0 || j != 0) {
                (grid + (row + j) * 11)[pos.x + i] = (board_grid_empty + (row + j) * 11)[pos.x + i];
            }
        }
    }

    otherWidth = ((BattlePieceCanReachShape *)HOST(other->shape_08))->width_AC;
    otherHeight = ((BattlePieceCanReachShape *)HOST(other->shape_08))->height_AD;
    column = otherPos.x - size;
    for (row = otherPos.y - size; row < otherPos.y + otherHeight + 1; row++) {
        ((void (*)(s8, s8, u8 *, s32, s32))battle_board_record_formation_cell)(column, row, grid, index, otherIndex);
    }
    column = otherPos.x + otherWidth;
    for (row = otherPos.y - size; row < otherPos.y + otherHeight + 1; row++) {
        ((void (*)(s8, s8, u8 *, s32, s32))battle_board_record_formation_cell)(column, row, grid, index, otherIndex);
    }
    row = otherPos.y - size;
    for (column = otherPos.x - size + 1; column < otherPos.x + otherWidth; column++) {
        ((void (*)(s8, s8, u8 *, s32, s32))battle_board_record_formation_cell)(column, row, grid, index, otherIndex);
    }
    row = otherPos.y + otherHeight;
    for (column = otherPos.x - size + 1; column < otherPos.x + otherWidth; column++) {
        ((void (*)(s8, s8, u8 *, s32, s32))battle_board_record_formation_cell)(column, row, grid, index, otherIndex);
    }
    for (row = otherPos.y - size + 1; row < otherPos.y; row++) {
        for (column = otherPos.x - size + 1; column < otherPos.x + otherWidth; column++) {
            if ((s8)grid[row * 11 + column] == 0) {
                grid[row * 11 + column] = index + 0x50;
            }
        }
    }
    for (row = otherPos.y; row < otherPos.y + otherHeight; row++) {
        for (column = otherPos.x - size + 1; column < otherPos.x; column++) {
            if ((s8)grid[row * 11 + column] == 0) {
                grid[row * 11 + column] = index + 0x50;
            }
        }
    }

    do {
        cell = &battle_board_cells[battle_board_cell_read];
        battle_board_cell_read++;
        column = cell->x;
        row = cell->y;
        if (battle_board_cell_read >= 0x200) {
            battle_board_cell_read = 0;
        }
        if (battle_piece_can_reach_reachable(piece, column, row, grid, index)) {
            piece->target_14 = (grid + row * 11)[column];
            return 1;
        }
        ((void (*)(s8, s8, u8 *, s32, s32))battle_board_spread_from_cell)(column, row, grid, index, otherIndex);
    } while (battle_board_cell_read != battle_board_cell_count);
    return 0;
}

/* --- 0x8008328C: test whether a ship footprint fits at a grid cell --- */

/*
 * Departure from the decomp: the grid piece keeps its retail layout (battle_piece.h), so its member
 * (+0x08) is a guest address, read through HOST(), and the cell bytes after it stay
 * at retail +0x0C/+0x0D.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * Checks whether the piece's ship footprint (width x height cells of the 11-wide
 * board grid) can be placed with its top-left corner at (column, row): every cell
 * other than the ship's own marker (0x50 + index) must not hold another ship marker
 * and must suit the ship's terrain mask. Returns 1 when the whole footprint fits.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Checks whether the context's ship footprint (width x height cells of the 11-wide board grid) can be placed
 * with its top-left corner at (column, row): every cell other than the ship's own marker (0x50 + index) must not
 * hold another ship marker (0x50..0x7F) and must suit the ship's terrain mask (4: below 0x7C; 8: nonzero and
 * below 0x7D; 0xC: below 0x7D). Returns 1 when the whole footprint fits, 0 otherwise. */
s32 battle_board_ship_footprint_fits(BattleBoardShipFootprintFitsContext *context, void *other, int column_wide, int row_wide)
{
    s8 column = (s8)column_wide; s8 row = (s8)row_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 y;
    s32 raw;
    s32 mask;
    u8 *cell;
    u8 *grid;
    s32 x;
    s32 index;
    s32 key;
    s8 w;
    s16 width;
    s16 height;
    s32 i;
    s32 j;
    u8 value;

    y = row;
    x = column;
    index = context->index_00;
    mask = ((BattleBoardShipFootprintFitsShip * *)&battle_members)[index]->flags_AE & 0xC;
    w = ((BattleBoardShipFootprintFitsShip *)HOST(context->shape_08))->width_AC;
    width = w;
    height = ((BattleBoardShipFootprintFitsShip *)HOST(context->shape_08))->height_AD;
    key = index + 0x50;
    grid = board_grid;
    /* skies: as battle_board_formation_fits. A wide enemy asks about the cells past the wall when
     * its target stands in a corner. */
    if (x + y * 11 < 0 || x + width - 1 + (y + height - 1) * 11 >= 121) {
        return 0;
    }
    for (i = 0; i < height; i++) {
        cell = grid + (y + i) * 11 + x;
        for (j = 0; j < width; j++) {
            raw = *cell;
            value = raw;
            if (raw != key) {
                if (value >= 0x50 && value <= 0x7F) {
                    return 0;
                }
                switch (mask) {
                case 4:
                    if (value >= 0x7C) {
                        return 0;
                    }
                    break;
                case 8:
                    if (value == 0 || value >= 0x7D) {
                        return 0;
                    }
                    break;
                case 0xC:
                    if (value >= 0x7D) {
                        return 0;
                    }
                    break;
                }
            }
            cell++;
        }
    }
    return 1;
}

/* --- 0x80083398: find a cell next to another piece --- */

/*
 * Departure from the decomp: the
 * grid piece keeps its retail layout (battle_piece.h), so its member (+0x08) is a
 * guest address, read through HOST(), and the cell bytes after it stay at retail
 * +0x0C/+0x0D.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * Tries the cells around the other piece (left, right, above, below) for one where
 * this piece's footprint fits (battle_board_ship_footprint_fits).
 */

s32 battle_board_find_adjacent_cell(s32 index, s32 otherIndex)
{
    s16 i;
    s16 count;
    BattleBoardFindAdjacentCellPiece *piece;
    BattleBoardFindAdjacentCellPiece *other;
    u8 x;
    u8 y;
    u8 otherHeight;
    u8 otherWidth;
    u8 column;
    u8 row;
    u8 width;
    u8 height;

    piece = ((BattleBoardFindAdjacentCellPiece *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]));
    other = ((BattleBoardFindAdjacentCellPiece *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[otherIndex]));
    width = ((BattlePieceCanReachShape *)HOST(piece->shape_08))->width_AC;
    height = ((BattlePieceCanReachShape *)HOST(piece->shape_08))->height_AD;
    otherWidth = ((BattlePieceCanReachShape *)HOST(other->shape_08))->width_AC;
    otherHeight = ((BattlePieceCanReachShape *)HOST(other->shape_08))->height_AD;
    x = other->x_0C;
    y = other->y_0D;

    count = height + otherHeight + 1;
    row = y - height;
    column = x - width;
    for (i = 0; i < count; i++) {
        if (((s32 (*)(BattleBoardFindAdjacentCellPiece *, BattleBoardFindAdjacentCellPiece *, s8, s8))battle_board_ship_footprint_fits)(piece, other, column, row)) {
            return 1;
        }
        row++;
    }
    column = x + otherWidth;
    row = y - height;
    for (i = 0; i < count; i++) {
        if (((s32 (*)(BattleBoardFindAdjacentCellPiece *, BattleBoardFindAdjacentCellPiece *, s8, s8))battle_board_ship_footprint_fits)(piece, other, column, row)) {
            return 1;
        }
        row++;
    }

    count = height + otherHeight - 1;
    row = y - height;
    column = x - width + 1;
    for (i = 0; i < count; i++) {
        if (((s32 (*)(BattleBoardFindAdjacentCellPiece *, BattleBoardFindAdjacentCellPiece *, s8, s8))battle_board_ship_footprint_fits)(piece, other, column, row)) {
            return 1;
        }
        column++;
    }
    row = y + otherHeight;
    column = x - width + 1;
    for (i = 0; i < count; i++) {
        if (((s32 (*)(BattleBoardFindAdjacentCellPiece *, BattleBoardFindAdjacentCellPiece *, s8, s8))battle_board_ship_footprint_fits)(piece, other, column, row)) {
            return 1;
        }
        column++;
    }
    return 0;
}

/* --- 0x80083558: test whether a piece touches another --- */

/*
 * Departure from the decomp: the
 * grid piece keeps its retail layout (battle_piece.h), so its member (+0x08) is a
 * guest address, read through HOST(), and the cell bytes after it stay at retail
 * +0x0C/+0x0D.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * Scans the ring of grid cells around the piece's footprint for the other piece's
 * marker (0x50 + other); returns 1 when found.
 */

/* Returns 1 when piece otherIndex's marker (0x50 + otherIndex) occupies a cell of the one-cell ring around piece
 * index on the 11-wide board: the column left of and the column right of the footprint (height + 2 rows starting
 * one row above), then the row above and the row below it (width columns). Coordinates above 11 are skipped, and
 * the scan position only advances after an in-range cell (retail behaviour). */
s32 battle_piece_touches(s32 index, s32 otherIndex)
{
    BattleBoardFindAdjacentCellPiece *piece;
    u8 key;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 column;
    u8 row;
    s16 i;

    key = otherIndex + 0x50;
    piece = ((BattleBoardFindAdjacentCellPiece *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]));
    x = (s32)piece->x_0C;
    y = (s32)piece->y_0D;
    width = ((BattlePieceCanReachShape *)HOST(piece->shape_08))->width_AC;
    height = ((BattlePieceCanReachShape *)HOST(piece->shape_08))->height_AD;

    column = x - 1;
    row = y - 1;
    for (i = 0; i < height + 2; i++) {
        if (column <= 11 && row <= 11) {
            if ((*(s8 * *)&board_grid)[row * 11 + column] == key) {
                return 1;
            }
            row++;
        }
    }
    column = x + width;
    row = y - 1;
    for (i = 0; i < height + 2; i++) {
        if (column <= 11 && row <= 11) {
            if ((*(s8 * *)&board_grid)[row * 11 + column] == key) {
                return 1;
            }
            row++;
        }
    }
    row = y - 1;
    column = x;
    for (i = 0; i < width; i++) {
        if (column <= 11 && row <= 11) {
            if ((*(s8 * *)&board_grid)[row * 11 + column] == key) {
                return 1;
            }
            column++;
        }
    }
    row = y + height;
    column = x;
    for (i = 0; i < width; i++) {
        if (column <= 11 && row <= 11) {
            if ((*(s8 * *)&board_grid)[row * 11 + column] == key) {
                return 1;
            }
            column++;
        }
    }
    return 0;
}

/* --- 0x80083728: validate a candidate target for a piece --- */

/*
 * battle_piece_validate_candidate: validate a candidate target for a piece.
 *
 * Game: clears the object's byte +0x16, requires the candidate present, then accepts through the
 *   touch and reach checks with result 1, 2 or 4.
 * In: the object, the candidate.
 * Out: 0, 1, 2 or 4.
 * Side effects: writes the object.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_piece_validate_candidate(int index, int value)
{
    BattlePieceValidateCandidateState *state;

    state = ((BattlePieceValidateCandidateState *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]));
    state->field_16 = 0;
    if (battle_slot_is_able((s8)value) == 0) {
        return 0;
    }

    if (battle_piece_touches(index, value) != 0) {
        state->field_16 = 1;
        return 1;
    }

    if (battle_board_find_adjacent_cell(index, value) == 0) {
        return 0;
    }

    if ((battle_members[index]->flags & 1) == 0) {
        return 0;
    }

    if (battle_piece_touches(index, value) != 0) {
        state->field_16 = 2;
        return 2;
    }

    if (battle_piece_can_reach(index, value) != 0) {
        state->field_16 = 4;
        return 4;
    }

    state->field_0E = 0;
    if (battle_piece_can_reach(index, value) != 0) {
        state->field_16 = 4;
        return 4;
    }

    return 0;
}

/* --- 0x80083878: measure a slot's grid distance and move cost to a point --- */

/*
 * battle_piece_distance_and_cost: measure a slot's grid distance and move cost to a point.
 *
 * Game: takes the largest horizontal and vertical distances over the actor's footprint and derives
 *   a movement cost.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: writes the outputs.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_piece_distance_and_cost(s32 unused, BattlePieceDistanceAndCostResult *result, s32 index, BattlePieceCanReachShape *actor, int x_wide, int y_wide)
{ s8 x = (s8)x_wide; s8 y = (s8)y_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 distance;
    s8 dx;
    s8 dy;
    s8 height;
    s16 width;
    s8 best;
    s32 half;

    width = actor->width_AC;
    height = actor->height_AD;
    dx = __abs(((BattlePieceDistanceAndCostCell *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->x_0C - x);
    while (--width > 0) {
        distance = __abs(width + ((BattlePieceDistanceAndCostCell *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->x_0C - x);
        dx = (dx > distance) ? dx : distance;
    }
    dy = __abs(((BattlePieceDistanceAndCostCell *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->y_0D - y);
    while (--height > 0) {
        distance = __abs(((BattlePieceDistanceAndCostCell *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->y_0D - y);
        dy = (dy > distance) ? dy : distance;
    }
    best = (dy > dx) ? dy : dx;
    result->distance_04 = best;
    if (dy > dx) {
        half = dx / 2;
    } else {
        half = dy / 2;
    }
    best += half;
    result->cost_08 = best;
}

/* --- 0x800839D8: collect the board's candidate targets for a slot --- */

static inline s32 battle_board_collect_candidates_first_slot(s32 flags)
{
    s32 start;

    start = 4;
    if (flags & 1) {
        start = 0;
    }
    return start;
}

/*
 * battle_board_collect_candidates: collect the board's candidate targets for a slot.
 *
 * Game: flags pick the slot range (bit 0 includes the party, bit 1 the enemies); each able slot
 *   but the owner gets its distance and cost, and the entries are sorted.
 * In: slot, entries, flags.
 * Out: as the decompiled source.
 * Side effects: writes the entries.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void battle_board_collect_candidates(s32 index, BoardCandidate *entries, s32 flags)
{
    s32 last;
    BattleBoardCollectCandidatesActor **slot;
    s8 y;
    s8 x;
    s32 i;
    BattleBoardCollectCandidatesActor *actor;
    BoardCandidate *entry;
    u32 start;

    start = battle_board_collect_candidates_first_slot(flags);
    last = 3;
    if (flags & 2) {
        last = 11;
    }
    entry = entries;
    x = ((BattlePieceStepAwayFromTargetTarget *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->x_0C;
    y = ((BattlePieceStepAwayFromTargetTarget *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->y_0D;
    i = start;
    slot = &((BattleBoardCollectCandidatesActor * *)&battle_members)[start];
    do {
        if (i != index) {
            actor = *slot;
            if (battle_record_is_able(actor)) {
                battle_piece_distance_and_cost(index, entry, i, actor, x, y);
                entry->slot = i;
                entry++;
            }
        }
        i++;
        slot++;
    } while (i <= last);
    game_qsort(entries, 12, sizeof(BoardCandidate), sort_compare_second_word);
}

/* --- 0x80083ACC: pick the last of the sorted candidates --- */

/* Fills the 12 candidate entries of board_step_candidates through battle_board_collect_candidates
   (sorted), then returns the slot byte of the last entry with a distance
   (+4 != 127), or -1. Caller: battle_ai_target_selector (flags 1). */
/*
 * battle_board_pick_last_candidate: pick the last of the sorted candidates.
 *
 * Game: resets the 12 entries of board_step_candidates, collects and sorts, and returns the last filled
 *   one.
 * In: slot, flags.
 * Out: the slot, or -1.
 * Side effects: writes board_step_candidates.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_board_pick_last_candidate(int index, int flags)
{
    u8 *entry = ((u8 *)&board_step_candidates);
    int count;

    for (count = 0; count < 12; count++) {
        /* 127 marks an empty entry; the slot byte is -1. */
        *(int *)(entry + 4) = 127;
        *(s8 *)entry = -1;
        entry += 12;
    }

    battle_board_collect_candidates(index, ((u8 *)&board_step_candidates), flags);

    entry = ((u8 *)&board_step_candidates) + 0x84;
    for (count = 11; count >= 0; count--) {
        if (*(int *)(entry + 4) != 127) {
            return *(s8 *)(((u8 *)&board_step_candidates) + count * 12);
        }
        entry -= 12;
    }

    return -1;
}

/* --- 0x80083BAC: pick the first of the sorted candidates --- */

/*
 * battle_board_pick_first_candidate: pick the first of the sorted candidates.
 *
 * Game: resets the 12 entries of board_step_candidates, collects and sorts, and returns the first; the AI
 *   target picks use it with flags 1 (party), 2 (enemies) and 3.
 * In: slot, flags.
 * Out: the slot, or -1.
 * Side effects: writes board_step_candidates.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_board_pick_first_candidate(int index, int flags)
{
    u8 *entry = ((u8 *)&board_step_candidates);
    int count;

    for (count = 0; count < 12; count++) {
        *(int *)(entry + 4) = 127;
        *(s8 *)entry = -1;
        entry += 12;
    }

    battle_board_collect_candidates(index, ((u8 *)&board_step_candidates), flags);
    return *(s8 *)((u8 *)&board_step_candidates);
}

/* --- 0x80083C50: pick the first candidate the piece accepts --- */

/*
 * battle_board_pick_first_valid_candidate: pick the first candidate the piece accepts.
 *
 * Game: collects and sorts, then returns the first entry battle_piece_validate_candidate accepts, or -1.
 * In: slot, mode.
 * Out: the slot, or -1.
 * Side effects: writes board_step_candidates.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 battle_board_pick_first_valid_candidate(s32 index, s32 mode) {
    BoardCandidate *slot;
    s32 value;
    s32 i;

    slot = board_step_candidates;
    for (i = 0; i < 12; i++) {
        slot[i].distance = 0x7F;
        slot[i].slot = -1;
    }
    battle_board_collect_candidates(index, slot, mode);
    value = slot->slot;
    do {
        if (battle_piece_validate_candidate(index, value) != 0) {
            return value;
        }
        slot++;
        value = slot->slot;
    } while (value != -1);
    return -1;
}

/* --- 0x80083D3C: places ship `index` at a random position on the 11-wide board grid --- */

/* Places ship `index` at a random position on the 11-wide board grid: retries random (x, y) in 1..10 until
 * every cell of its width x height footprint suits the ship's flag mask (4: cell 0, 8: cell 0x7C, 0xC: 0 or
 * 0x7C, otherwise 0), then marks the footprint with 0x50 + index and records the position. The retail loops
 * are do-while, and a failing cell only leaves the inner loop. */
void battle_board_place_ship_randomly(s32 index)
{
    s32 mask;
    s8 width;
    s8 height;
    s8 x;
    s8 y;
    s32 i;
    s32 j;
    s32 fits;
    s8 cell;

    mask = ((BattleBoardShipFootprintFitsShip * *)&battle_members)[index]->flags_AE & 0xC;
    width = ((BattleBoardShipFootprintFitsShip * *)&battle_members)[index]->width_AC;
    height = ((BattleBoardShipFootprintFitsShip * *)&battle_members)[index]->height_AD;
    do {
        x = game_rand() % 10 + 1;
        y = game_rand() % 10 + 1;
        fits = 1;
        i = 0;
        do {
            j = 0;
            do {
                if (mask == 4) {
                    if ((*(s8 * *)&board_grid)[(x + (s8)i) + (y + (s8)j) * 11] != 0) {
                        fits = 0;
                        break;
                    }
                } else if (mask == 8) {
                    if ((*(s8 * *)&board_grid)[(x + (s8)i) + (y + (s8)j) * 11] != 0x7C) {
                        fits = 0;
                        break;
                    }
                } else if (mask == 0xC) {
                    cell = (*(s8 * *)&board_grid)[(x + (s8)i) + (y + (s8)j) * 11];
                    if (cell != 0 && cell != 0x7C) {
                        fits = 0;
                        break;
                    }
                } else if ((*(s8 * *)&board_grid)[(x + (s8)i) + (y + (s8)j) * 11] != 0) {
                    fits = 0;
                    break;
                }
                j++;
            } while ((s8)j < height);
            i++;
        } while ((s8)i < width);
    } while (fits != 1);
    i = 0;
    do {
        j = 0;
        do {
            (*(s8 * *)&board_grid)[(x + (s8)i) + (y + (s8)j) * 11] = index + 0x50;
            j++;
        } while ((s8)j < height);
        i++;
    } while ((s8)i < width);
    battle_setup.slots[index].cell_x = x;
    battle_setup.slots[index].cell_y = y;
}
