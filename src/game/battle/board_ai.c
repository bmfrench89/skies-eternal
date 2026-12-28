/*
 * board_ai: the battle board's collision grid and the AI's conditions..
 */

#include "battle_setup.h"
#include "guest.h"
#include "battle_stage.h"
#include "battle_piece.h"
#include "battle_data.h"
#include "battle_command.h"
#include "battle_slot.h"
#include "task.h"
#include "battle_party.h"
#include "enemy_move.h"
#include "battle_formation.h"
#include "magic_record.h"
#include "item_record.h"
#include "game_progress.h"

typedef signed char s8;
typedef signed int s32;
typedef float f32;
typedef signed short s16;
typedef unsigned char u8;
typedef unsigned int u32;
typedef unsigned short u16;
struct BattlePieceTaskIdleObject;

typedef struct BattleBoardCreateGridPiecePiece {
    s16 index_00;
    s16 kind_02;
    u8 pad_04[4];
    GuestPtr ship_08;
    s8 x_0C;
    s8 y_0D;
    s8 previous_x_0E;
    s8 previous_y_0F;
    GuestPtr state_10;
} BattleBoardCreateGridPiecePiece;

typedef struct BattleCommandItemsData {
    s16 index_00;
    char pad_02[2];
    u32 flags_04;
} BattleCommandItemsData;

typedef struct BattleCommandItemsObject {
    void (*callback)(void);
    char pad_04[0x11];
    u8 state_19;
    char pad_1A[0x0A];
    BattleCommandItemsData *data_24;
} BattleCommandItemsObject;

typedef struct BattleCommandVyseSpecialFirstData {
    s16 index_00;
    char pad_02[2];
    u32 flags_04;
    char pad_08[0x34];
    s32 value_3C;
} BattleCommandVyseSpecialFirstData;

typedef struct BattleCommandVyseSpecialFirstObject {
    void (*callback)(void);
    char pad_04[0x11];
    u8 state_19;
    char pad_1A[0x0A];
    BattleCommandVyseSpecialFirstData* data_24;
} BattleCommandVyseSpecialFirstObject;

typedef struct BattlePartySlotPickItemPayload {
    u8 pad_00[0x02];
    s16 kind_02;
} BattlePartySlotPickItemPayload;

typedef struct BattlePartySlotChooseTargetState {
    char pad_00[0x14];
    s8 state;
} BattlePartySlotChooseTargetState;

typedef struct BattleCommandRunObject {
    void (*callback)(void);
    char pad_04[0x11];
    u8 state_19;
    char pad_1A[0x0A];
    BattleCommandItemsData* work_24;
} BattleCommandRunObject;

typedef struct Work { s16 index_0; char pad_2[2]; u32 flags_4; } Work;

typedef struct BattleSlotTaskTargetedInteractionWork {
    s16 index_00;
    char pad_02[2];
    u32 flags_04;
    char pad_08[0x34];
    s32 value_3C;
    char pad_40[0x10];
    u8 state_50;
} BattleSlotTaskTargetedInteractionWork;

typedef struct Object {
    void (*callback)(void);
    char pad_04[0x11];
    u8 state_19;
    char pad_1A[0xA];
    BattleSlotTaskTargetedInteractionWork *work_24;
} Object;

typedef struct BattleCommandWeaponAttackWork {
    s16 index_00;
    char pad_02[2];
    u32 flags_04;
    char pad_08[0xC];
    s8 count_14;
    s8 cursor_15;
    char pad_16;
    s8 pairs_17[2];
    char pad_19[0x23];
    s32 value_3C;
    char pad_40[0x10];
    u8 state_50;
} BattleCommandWeaponAttackWork;

typedef struct BattleCommandWeaponAttackObject {
    void (*callback)(void);
    char pad_04[0x11];
    u8 state_19;
    char pad_1A[0xA];
    BattleCommandWeaponAttackWork *work_24;
} BattleCommandWeaponAttackObject;

typedef struct SavedPartnerValue {
    s16 value;
} SavedPartnerValue;

typedef struct BattlePartyCommandDispatchData {
    s16 index;
    char pad_02[2];
    u32 flags;
    GuestPtr record;
} BattlePartyCommandDispatchData;

typedef struct BattlePartyCommandDispatchObject BattlePartyCommandDispatchObject;
typedef struct BattlePartyCommandDispatchObject {
    void (*callback)(BattlePartyCommandDispatchObject*);
    char pad_08[0x11];
    u8 state;
    char pad_1A[0xA];
    BattlePartyCommandDispatchData* data;
} BattlePartyCommandDispatchObject;

typedef struct BattleActionObjectAdvanceWork {
    s16 index_00;
    s16 type_02;
    u32 flags_04;
    char pad_08[4];
    s8 mode_0C;
    s8 value_0D;
    char pad_0E[0x29];
    s8 value_37;
    char pad_38[4];
    s32 value_3C;
    char pad_40[0x10];
    u8 state_50;
} BattleActionObjectAdvanceWork;

typedef struct BattleActionObjectAdvanceObject {
    void (*callback)(void);
    char pad_04[0x10];
    u8 flags_18;
    u8 state_19;
    char pad_1A[0xA];
    BattleActionObjectAdvanceWork *work_24;
} BattleActionObjectAdvanceObject;

typedef struct Record {
    char pad_00[0x10];
    s32 flags_10;
    char pad_14[0x10];
    s16 field_24;
} Record;

typedef struct BattleSlotTaskPairedInteractionWork {
    s16 index_00;
    s16 type_02;
    u32 flags_04;
    char pad_08[4];
    s8 mode_0C;
    s8 value_0D;
    char pad_0E[0x2E];
    s32 value_3C;
    char pad_40[0x10];
    u8 state_50;
} BattleSlotTaskPairedInteractionWork;

typedef struct BattleSlotTaskPairedInteractionObject {
    void (*callback)(void);
    char pad_04[0x10];
    u8 flags_18;
    u8 state_19;
    char pad_1A[0xA];
    BattleSlotTaskPairedInteractionWork *work_24;
} BattleSlotTaskPairedInteractionObject;

typedef struct BattlePieceTaskMoveWork {
    s16 index_00;
    s16 kind_02;
    u32 flags_04;
    char pad_08[4];
    s8 choice_0C;
    s8 choice_0D;
    char pad_0E[6];
    s8 count_14;
    s8 cursor_15;
    char pad_16;
    u8 first_pair_17[2];
    char pad_19[0x23];
    s32 value_3C;
    char pad_40[0x10];
    u8 state_50;
    u8 pad_51[2];
    u8 grid_53[0x79];
    s16 timeout_CC;
} BattlePieceTaskMoveWork;

typedef struct BattlePieceTaskMoveObject {
    void (*callback)(void);
    char pad_04[0x10];
    u8 flags_18;
    u8 state_19;
    char pad_1A[0xA];
    BattlePieceTaskMoveWork *work_24;
} BattlePieceTaskMoveObject;

typedef struct BattleAiAssignEnemyCommandStep {
    s16 kind_00;
    s16 index_02;
    s16 next_04;
} BattleAiAssignEnemyCommandStep;

typedef struct BattleAiAssignEnemyCommandScript {
    u8 pad_00[0x8A];
    BattleAiAssignEnemyCommandStep steps_8A[];
} BattleAiAssignEnemyCommandScript;

typedef struct BattleEnemySlotFreeForSummonState {
    u8 pad_00[0x56];
    s16 value_56;
} BattleEnemySlotFreeForSummonState;

typedef struct BattleAiVyseLevelLeadsBy8Record {
    u8 pad0[0x80];
    s16 value;
} BattleAiVyseLevelLeadsBy8Record;

typedef struct BattleAiActorStatus200Record {
    u8 pad0[0x1C];
    u32 flags;
} BattleAiActorStatus200Record;

_Static_assert(__builtin_offsetof(BattleBoardCreateGridPiecePiece, ship_08) == 0x08, "the piece's member is retail +0x08 (battle_piece.h)");
_Static_assert(__builtin_offsetof(BattleBoardCreateGridPiecePiece, x_0C) == 0x0C, "cell at retail +0x0C");
_Static_assert(__builtin_offsetof(BattleBoardCreateGridPiecePiece, state_10) == 0x10, "next callback at retail +0x10");
_Static_assert(sizeof(BattlePiece) == 0xD4, "the piece is allocated at sizeof(BattlePiece)");
_Static_assert(__builtin_offsetof(BattlePartyCommandDispatchData, record) == 0x08, "the piece's member is retail +0x08 (battle_piece.h)");
_Static_assert(__builtin_offsetof(struct BattlePartyCommandDispatchObject, state) == 0x19, "task state at retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(struct BattlePartyCommandDispatchObject, data) == 0x28, "task slot 0 at host +0x28 (task.h)");

extern EnemyMove enemy_moves[];
extern char battle_ai_no_target_message[];
extern char battle_enemy_target_error[];
extern char battle_enemy_target_error2[];
extern const char battle_enemy_command_kind_error[];
extern s32 (*ai_tests[])(s32 slot, SkiesBattleMember *actor);
extern s32 (*ai_target_pickers[])(s32 slot);
extern int ai_target_candidates[];
extern BattleCommandRecord battle_command_records[];
extern SkiesTask *battle_piece_tasks[];
extern BattleSlotMotion battle_slots[];
extern BattleSetup battle_setup;
extern s16 battle_slot_characters[];
extern SkiesBattleMember* battle_members[];
extern BattleStageState battle_stage_state;
extern s32 battle_piece_move_target;
extern u8 battle_round_counter;
extern s32 battle_initiative;
extern s32 lbl_80347348;
extern u8 *board_grid_empty;
extern u8 *board_grid;
extern s16 battle_turn_wait_bits;
extern s16 battle_step_wait_bits;
extern BattleFormation *battle_formation;
extern BattleParty *party_spirit;
extern void *task_layer4;

extern int battle_slot_random_progress_test(int index);
extern void battle_slot_update_low_value_flag(int index);
extern int battle_party_slot_record_value_1c(int index);
extern void battle_roll_start_mode(void);
extern void battle_effect_apply_to_slot(int index, int mode, int value);
extern s32 battle_action_dispatch(int source, int target, int mode, int value);
extern int battle_resources_ready(void);
extern void battle_id_table_release(int kind);
extern unsigned char battle_move_targeting_code(int index);
extern s32 battle_slot_is_able(int index);
extern s32 battle_slot_resolve_command_against_target(s32 attacker, s32 index);
extern void battle_piece_path_skip_straight_run(BattleCommandWeaponAttackWork *work);
extern int battle_slot_readiness_filter(s16 index, int mode);
extern void battle_piece_task_idle(struct BattlePieceTaskIdleObject *object);
extern void battle_board_restore_footprint(s32 index);
extern void battle_slot_state_reset_to_4(s16 index);
extern void battle_slot_state_change(s16 index, int mode);
extern void battle_slot_pick_idle_state(int index, int mode);
extern void battle_piece_trace_path(BattleCommandWeaponAttackWork *work, int index);
extern s32 battle_piece_try_move_footprint(BattlePieceTaskMoveWork *work, int first, int second, int index);
extern void battle_slot_apply_pending_effect(int index, int mode);
extern s32 battle_current_slot_command_resource_byte_discard(void);
extern int battle_piece_moves_twice(int index);
extern s8 battle_piece_path_walk_and_mark(BattleCommandWeaponAttackWork *work);
extern s32 battle_board_formation_fits(int first, int second, u8 *grid, unsigned int index);
extern int battle_piece_touches(int index, int value);
extern int battle_piece_validate_candidate(int index, int value);
extern int battle_board_pick_last_candidate(int index, int flags);
extern s32 battle_board_pick_first_candidate(s32 index, s32 flags);
extern int battle_board_pick_first_valid_candidate(int index, int mode);
extern int battle_ai_all_party_beyond_45(int index);
extern void battle_slot_task_state13_then_release(void);
extern void debug_print_compiled_out(char *format, ...);
extern void *arena_allocate_counted_flagged_list0(s32 size, s32 count);
extern void *arena_allocate_tracked(s32 size);
extern s32 party_member_has_learned(u8 *record, int selector);
extern SkiesTask *task_set_task(void *owner, void (*callback)(void));
extern int game_rand(void);
extern void block_copy_bytes(void *destination, const void *source, u32 size);

f32 battle_board_cell_coordinate(s32 value, s32 mode);
f32 battle_board_cell_position(s32 value, s32 mode);
void battle_board_build_collision_grid(void);
void battle_board_create_grid_piece(int index_wide);
void battle_board_place_all_pieces(void);
void battle_board_setup_grid_and_pieces(void);
void battle_command_items(BattleCommandItemsObject *object);
void battle_command_vyse_special_first(BattleCommandVyseSpecialFirstObject* object);
void battle_command_vyse_special_second(BattleCommandVyseSpecialFirstObject* object);
void battle_command_magic_and_smove(BattleCommandVyseSpecialFirstObject* object);
void battle_party_slot_pick_item(int slot_wide);
int battle_party_slot_choose_target(int index);
int battle_party_slot_target_for_command(int index);
void battle_command_run(BattleCommandRunObject* object);
void battle_command_focus(BattleCommandVyseSpecialFirstObject* object);
void battle_command_guard(SkiesTask *input);
void battle_slot_task_targeted_interaction(Object *object);
void battle_command_weapon_attack(BattleCommandWeaponAttackObject *object);
void battle_piece_task_idle_forward(struct BattlePieceTaskIdleObject *object);
void battle_party_command_dispatch(BattlePartyCommandDispatchObject* object);
void battle_piece_task_idle_forward_twin(struct BattlePieceTaskIdleObject *object);
void battle_action_object_advance(BattleActionObjectAdvanceObject *object);
void battle_slot_task_paired_interaction(BattleSlotTaskPairedInteractionObject *object);
void battle_piece_task_move(BattlePieceTaskMoveObject *object);
void battle_command_guard_twin(SkiesTask *input);
void battle_slot_task_flee(BattleCommandRunObject* object);
int battle_ai_pick_party_forced_or_random(int slot);
int battle_ai_target_selector23(int slot);
int battle_ai_pick_self_stub(int slot);
int battle_ai_pick_party_highest_magic(void);
int battle_ai_pick_party_highest_attack(void);
int battle_ai_pick_party_without_status_80(void);
int battle_ai_pick_party_without_status_1000(void);
int battle_ai_pick_party_without_status_80000(void);
int battle_ai_pick_party_without_status_400(void);
int battle_ai_pick_party_without_status_200(void);
int battle_ai_pick_party_without_status_800(void);
int battle_ai_pick_party_without_status_4000(void);
int battle_ai_pick_target_either_side(int index);
int battle_ai_pick_enemy_without_flags(int fallback);
int battle_ai_pick_enemy_highest_quick(void);
int battle_ai_pick_enemy_highest_magic_defence(void);
int battle_ai_pick_enemy_highest_magic(void);
int battle_ai_pick_enemy_lowest_hp(void);
int battle_ai_pick_enemy_highest_hp(void);
int battle_ai_pick_enemy_random(void);
int battle_ai_pick_party_lowest_hp(void);
int battle_ai_pick_party_highest_hp(void);
int battle_ai_pick_party_random(void);
int battle_ai_pick_target_party_side(int index);
int battle_ai_target_selector(int slot);
int battle_enemy_slot_choose_target(int index);
int battle_enemy_slot_target_for_command(int index);
s32 battle_ai_assign_enemy_command(s32 slot);
int battle_enemy_slot_free_for_summon(void);
int battle_enemy_slot_fallen(int slot);
int battle_ai_take_pending_20000(int index);
int battle_ai_take_pending_100(int index);
int battle_ai_enemies_number_three(void);
int battle_ai_party_numbers_four(void);
int battle_ai_party_numbers_three(void);
int battle_ai_party_numbers_two(void);
int battle_ai_party_numbers_one(void);
int battle_ai_actor_word0_is_zero(void *unused0, short *member);
int battle_ai_actor_word24_or_26_is_one(void *unused0, short *member);
int battle_ai_any_party_word0_positive(void);
int battle_ai_any_party_status_200000(void);
int battle_ai_any_party_status_100000(void);
int battle_ai_all_party_status_80000(void);
int battle_ai_take_pending_100_cond55(int index);
int battle_ai_at_most_three_enemies(void);
int battle_ai_take_pending_2000(int index);
int battle_ai_take_pending_100_cond52(int index);
int battle_ai_take_pending_100_cond51(int index);
int battle_ai_pending_bit15(int index);
int battle_ai_pending_bit14(int index);
int battle_ai_take_pending_2000_cond48(int index);
int battle_ai_pending_bit12(int index);
int battle_ai_pending_bit11(int index);
int battle_ai_vyse_level_leads_by_8(int unused, BattleAiVyseLevelLeadsBy8Record* record);
int battle_ai_vyse_level_leads_by_4(int unused, BattleAiVyseLevelLeadsBy8Record *record);
int battle_ai_pending_bit10(int index);
int battle_ai_pending_bit9(int index);
int battle_ai_take_pending_100_cond41(int index);
int battle_ai_take_pending_100_cond40(int index);
int battle_ai_any_enemy_hp_at_most_quarter(void);
int battle_ai_any_enemy_hp_at_most_half(void);
u32 battle_ai_round_at_least_5(void);
u32 battle_ai_pending_bit7(u32 index);
u32 battle_ai_pending_bit6(u32 index);
u32 battle_ai_pending_bit5(u32 index);
u32 battle_ai_pending_bit4(u32 index);
u32 battle_ai_pending_bit3(u32 index);
u32 battle_ai_pending_bit2(u32 index);
int battle_ai_always(void);
int battle_ai_chance_91(void);
int battle_ai_chance_81(void);
int battle_ai_chance_71(void);
int battle_ai_chance_61(void);
int battle_ai_chance_51(void);
int battle_ai_chance_41(void);
int battle_ai_chance_31(void);
int battle_ai_chance_21(void);
int battle_ai_chance_11(void);
u32 battle_ai_spirit_at_most_quarter(void);
u32 battle_ai_spirit_at_most_half(void);
u32 battle_ai_spirit_is_full(void);
u32 battle_ai_is_last_enemy(int skip);
u32 battle_ai_actor_status_200(void* unused, BattleAiActorStatus200Record* record);
u32 battle_ai_round_is_8(void);
u32 battle_ai_round_is_4(void);
u32 battle_ai_round_is_3(void);
u32 battle_ai_round_is_2(void);
u32 battle_ai_round_is_1(void);
int battle_ai_all_party_beyond_45_entry(int index);

/* --- 0x80083F34: turn a board cell number into a coordinate --- */

/*
 * battle_board_cell_coordinate: turn a board cell number into a coordinate.
 *
 * Game: converts a signed cell value to a float position by mode, through the conversion
 *   constants.
 * In: value (8-bit), mode.
 * Out: the coordinate.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
f32 battle_board_cell_coordinate(s32 value, s32 mode)
{
    f32 result;

    switch ((s8)mode) {
    case 1:
        result = (f32)((s8)value * 15 - 75);
        break;
    case 2:
        result = (f32)((s8)value * 15 - 75);
        result += 7.0f;
        break;
    case 3:
        result = (f32)((s8)value * 15 - 75);
        result += 15.0f;
        break;
    }

    return result;
}

/* --- 0x80083FF8: turn three board cell numbers into a position --- */

/*
 * battle_board_cell_position: turn three board cell numbers into a position.
 *
 * Game: applies the same conversion to three components.
 * In: three values, output.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
f32 battle_board_cell_position(s32 value, s32 mode)
{
    f32 result;

    switch ((s8)mode) {
    case 1:
        result = (f32)((s8)value * 15 - 75);
        break;
    case 2:
        result = (f32)((s8)value * 15 - 75);
        result += 7.0f;
        break;
    case 3:
        result = (f32)((s8)value * 15 - 75);
        result += 15.0f;
        break;
    }

    return result;
}

/* --- 0x800840BC: build the battle board's collision grid --- */

/*
 * Departure from the decomp: the
 * stage's cell map, the bytes after the stage commands of the first .sst entry, is
 * reached through battle_stage_state +0x24, which battle_stage_layout_command_buffer's override stores as a guest
 * address: the word is 4 bytes on the host too (the stage slot pointer follows at host
 * +0x28), where the decomp's view read an 8-byte pointer at +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Allocates the 11x11 grid board_grid once, maps the 9x9 cell bytes into its interior
 * (1 -> 0x7D, 2 and 4 -> 0x7C, else 0), walls the border with 0x7F and copies the grid to
 * board_grid_empty (allocated once).
 */

void battle_board_build_collision_grid(void)
{
    u8 *cell;
    u8 *grid;
    u8 *source;
    u8 *row;
    s16 y;
    s16 x;

    if (board_grid == 0) {
        board_grid = arena_allocate_tracked(0x79);
    }
    row = board_grid;
    source = HOST(battle_stage_state.cell_map);
    for (y = 0; y < 9; y++) {
        cell = source;
        grid = row;
        for (x = 0; x < 9; x++) {
            switch (*cell) {
            case 1:
                grid[0xC] = 0x7D;
                break;
            case 2:
            case 4:
                grid[0xC] = 0x7C;
                break;
            default:
                grid[0xC] = 0;
                break;
            }
            cell++;
            grid++;
        }
        source += 9;
        row += 11;
    }
    grid = board_grid;
    for (x = 0; x < 11; x++) {
        *grid++ = 0x7F;
    }
    for (y = 0; y < 9; y++) {
        grid[0] = 0x7F;
        grid[10] = 0x7F;
        grid += 11;
    }
    for (x = 0; x < 11; x++) {
        *grid++ = 0x7F;
    }
    if (board_grid_empty == 0) {
        board_grid_empty = arena_allocate_tracked(0x79);
    }
    block_copy_bytes(board_grid_empty, board_grid, 0x79);
}

/* --- 0x800842A0: create the grid piece of a battle slot --- */

/*
 * Departure from the decomp: the piece keeps its retail layout and size (battle_piece.h; sizeof(BattlePiece) is
 * the 0xD4 allocated), so the slot's member (+0x08) is stored as a guest address (the
 * member is a MEM1 block) and read back through HOST(), and the next-callback word
 * +0x10, which the decomp names state_10, is a 32-bit guest-address slot cleared to
 * 0. The piece task (task_set_task) keeps the piece at slot 0, host +0x28 (task.h).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * Clears battle_piece_tasks[index]; for a slot with a kind (battle_slot_characters), creates the
 * piece task (battle_piece_task_idle) under task_layer4 and its 0xD4-byte piece, fills index,
 * kind, member and cell, computes the slot's board position from the member's
 * footprint, resets the slot's motion record and starts the piece (battle_slot_update_low_value_flag,
 * battle_slot_pick_idle_state).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline f32 battle_board_cell_position_inline(s32 value, s32 mode)
{
    f32 result;

    switch ((s8)mode) {
    case 1:
        result = (f32)((s8)value * 15 - 75);
        break;
    case 2:
        result = (f32)((s8)value * 15 - 75);
        result += 7.0f;
        break;
    case 3:
        result = (f32)((s8)value * 15 - 75);
        result += 15.0f;
        break;
    }

    return result;
}

static inline f32 battle_board_cell_coordinate_inline(s32 value, s32 mode)
{
    f32 result;

    switch ((s8)mode) {
    case 1:
        result = (f32)((s8)value * 15 - 75);
        break;
    case 2:
        result = (f32)((s8)value * 15 - 75);
        result += 7.0f;
        break;
    case 3:
        result = (f32)((s8)value * 15 - 75);
        result += 15.0f;
        break;
    }

    return result;
}

void battle_board_create_grid_piece(int index_wide)
{
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *task;
    BattleBoardCreateGridPiecePiece *piece;
    SkiesBattleMember *ship;
    s32 kind;
    s8 size_x;
    s8 size_y;
    s8 x;
    s8 y;
    f32 position_x;
    f32 position_y;

    ((SkiesTask * *)&battle_piece_tasks)[index] = 0;
    kind = battle_slot_characters[index];
    if (kind == -1) {
        return;
    }
    task = task_set_task(task_layer4, battle_piece_task_idle);
    ((SkiesTask * *)&battle_piece_tasks)[index] = task;
    piece = arena_allocate_counted_flagged_list0(sizeof(BattlePiece), 1);
    TASK_SLOT0(task) = piece;
    piece->index_00 = index;
    piece->ship_08 = GUEST(battle_members[index]);
    /* Port addition: an enemy a mod added to epevent.evp (patch.enemy's copy_of) has a
     * kind of its own for its config, and its source's for its model, action records
     * and effects, all of which are named from this kind (enemy_hook.c). */
    piece->kind_02 = index >= 4 && battle_setup.event != -1 ? skies_enemy_event_model_kind(kind) : kind;
    ((BattleBoardCreateGridPiecePiece *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->state_10 = 0;
    ship = (SkiesBattleMember *)HOST(piece->ship_08);
    size_x = ship->width;
    size_y = ship->height;
    x = battle_setup.slots[index].cell_x;
    y = battle_setup.slots[index].cell_y;
    position_x = battle_board_cell_position_inline(x, size_x);
    position_y = battle_board_cell_coordinate_inline(y, size_y);
    battle_setup.slots[index].x = position_x;
    battle_setup.slots[index].z = position_y;
    piece->x_0C = x;
    piece->y_0D = y;
    piece->previous_x_0E = 0;
    piece->previous_y_0F = 0;
    battle_command_records[index].prior_kind = 0;
    battle_command_records[index].prior_target = 0;
    battle_command_records[index].prior_value = 0;
    battle_command_records[index].menu_target_18 = 0;
    battle_command_records[index].item_value = 0;
    battle_command_records[index].item_target = 0;
    ((void (*)(s16))battle_slot_update_low_value_flag)(index);
    ((void (*)(s16, s32))battle_slot_pick_idle_state)(index, 0);
    battle_slots[index].target = index;
}

/* skies: whether the battle has no place for a party member: a story battle's row is written for
 * the story's party at that point, and leaves the slots past it empty (255) or on the wall. */
static int skies_member_unplaced(s32 slot, const BattleFormationSlot *start)
{
    return slot < 4 && (start->kind == 0xFF || (start->x != -1 && board_grid_empty[start->y * 11 + start->x] == 0x7F));
}

/* skies: puts such a member on the free cell nearest the leader. */
static void skies_place_member_by_leader(s32 slot)
{
    const s32 leader_x = battle_setup.slots[0].cell_x;
    const s32 leader_y = battle_setup.slots[0].cell_y;
    s32 best = 0x7FFFFFFF;
    s32 best_x = -1;
    s32 best_y = -1;
    s32 x;
    s32 y;

    for (y = 9; y >= 1; y--) {
        for (x = 1; x <= 9; x++) {
            const s32 dx = x - leader_x;
            const s32 dy = y - leader_y;

            if (board_grid[y * 11 + x] == 0 && dx * dx + dy * dy < best) {
                best = dx * dx + dy * dy;
                best_x = x;
                best_y = y;
            }
        }
    }
    if (best_x > 0) {
        board_grid[best_y * 11 + best_x] = slot + 0x50;
        battle_setup.slots[slot].cell_x = best_x;
        battle_setup.slots[slot].cell_y = best_y;
    }
}

/* --- 0x80084570: place every piece on the board grid --- */

/*
 * Departure from the decomp: a party member the battle's row has no place for stands by the
 * leader. Retail leaves them at 0,0, on the board's wall, from where they step off the board and
 * mark the heap (the development notes, "A party the story never has stands on the board's
 * wall"). The story's own parties never need it; the cheats menu's and Open Skies' do.
 */

/*
 * battle_board_place_all_pieces: place every piece on the board grid.
 *
 * Game: for each of the 12 slots takes its start cell from the start table, or a random free one
 *   (party in rows 6 to 10, enemies in the upper rows), and marks the 11-wide grid.
 * In: none.
 * Out: none.
 * Side effects: writes the grid and the placement table.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_board_place_all_pieces(void)
{
    s8 y;
    s32 a;
    s32 b;
    s32 ok;
    s8 cell;
    s32 i;
    s32 attempts;
    BattleFormationSlot *start;
    s16 mask;
    s8 x;
    s8 width;
    s8 height;

restart:
    attempts = 0;
    i = 0;
    do {
        if (battle_members[i] == 0) {
            continue;
        }
        start = &battle_formation->slots[i];
        if (start->kind == 0xFF || skies_member_unplaced(i, start)) {
            continue;
        }
        if (start->x == -1) {
            if (i < 4) {
                width = 1;
                height = 1;
                for (;;) {
                    x = (s32)((u32 (*)(void))game_rand)() % 10 + 1;
                    y = (s32)((u32 (*)(void))game_rand)() % 5 + 6;
                    if (*((*(s8 * *)&board_grid) + y * 11 + x) == 0) {
                        break;
                    }
                }
            } else {
                mask = battle_members[i]->flags & 0xC;
                width = battle_members[i]->width;
                height = battle_members[i]->height;
                for (;;) {
                    x = (s32)((u32 (*)(void))game_rand)() % 10 + 1;
                    y = (s32)((u32 (*)(void))game_rand)() % 5 + 1;
                    ok = 1;
                    a = 0;
                    do {
                        b = 0;
                        do {
                            if (mask == 4 || mask == 0) {
                                if ((*(s8 * *)&board_grid)[(x + (s8)a) + (y + (s8)b) * 11] != 0) {
                                    ok = 0;
                                    break;
                                }
                            } else if (mask == 8) {
                                if ((*(s8 * *)&board_grid)[(x + (s8)a) + (y + (s8)b) * 11] != 0x7C) {
                                    ok = 0;
                                    break;
                                }
                            } else if (mask == 0xC) {
                                cell = (*(s8 * *)&board_grid)[(x + (s8)a) + (y + (s8)b) * 11];
                                if (cell != 0 && cell != 0x7C) {
                                    ok = 0;
                                    break;
                                }
                            }
                            b++;
                        } while ((s8)b < height);
                        a++;
                    } while ((s8)a < width);
                    if (ok == 1) {
                        break;
                    }
                    attempts++;
                    if (attempts > 50) {
                        battle_board_build_collision_grid();
                        for (i = 0; i < 12; i++) {
                            battle_formation->slots[i].x = -1;
                        }
                        goto restart;
                    }
                }
            }
            start->x = x;
            start->y = y;
        } else {
            x = start->x;
            y = start->y;
            width = battle_members[i]->width;
            height = battle_members[i]->height;
        }
        a = 0;
        do {
            b = 0;
            do {
                (*(s8 * *)&board_grid)[(x + (s8)a) + (y + (s8)b) * 11] = i + 0x50;
                b++;
            } while ((s8)b < height);
            a++;
        } while ((s8)a < width);
        battle_setup.slots[i].cell_x = x;
        battle_setup.slots[i].cell_y = y;
    } while (++i < 12);
    for (i = 1; i < 4; i++) {
        if (battle_members[i] != 0 && skies_member_unplaced(i, &battle_formation->slots[i])) {
            skies_place_member_by_leader(i);
        }
    }

    switch (battle_initiative) {
    case 0:
        for (i = 0; i <= 11; i++) {
            if (battle_slot_is_able(i)) {
                battle_setup.slots[i].facing = 0;
            }
        }
        break;
    case 2:
        for (i = 0; i <= 11; i++) {
            if (battle_slot_is_able(i)) {
                battle_setup.slots[i].facing = 0x8000;
            }
        }
        break;
    default:
        for (i = 0; i <= 3; i++) {
            if (battle_slot_is_able(i)) {
                battle_setup.slots[i].facing = 0x8000;
            }
        }
        for (i = 4; i <= 11; i++) {
            if (battle_slot_is_able(i)) {
                battle_setup.slots[i].facing = 0;
            }
        }
        break;
    }
}

/* --- 0x800849A8: set up the battle grid and pieces --- */

/*
 * Departure from the decomp: the
 * grid buffers board_grid and board_grid_empty are pointer globals (battle_board_build_collision_grid
 * allocates them when null; config/retail_data.json lays them out as host pointers),
 * so they are declared as pointers and cleared whole. As s32s the clear left the high
 * halves behind, and the next battle's battle_board_build_collision_grid took the stale pointers for live
 * buffers.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes).
 *
 * Clears the two grid buffers, builds the board grid (battle_board_build_collision_grid), the slot layout
 * (battle_roll_start_mode, battle_board_place_all_pieces) and the twelve slot pieces (battle_board_create_grid_piece), and marks the
 * grid ready (battle_round_counter).
 */

void battle_board_setup_grid_and_pieces(void)
{
    s16 i;
    board_grid = 0;
    board_grid_empty = 0;
    battle_board_build_collision_grid();
    battle_roll_start_mode();
    battle_board_place_all_pieces();
    i = 0;
    do {
        ((void (*)(s16))battle_board_create_grid_piece)(i);
        i++;
    } while (i < 12);
    battle_round_counter = 1;
}

/* --- 0x80084A08: Items (command kind 5) --- */

void battle_command_items(BattleCommandItemsObject *object) {
    int target;
    s16 index;
    int kind;
    int value;
    BattleCommandItemsData *data;
    u8 state;

    data = object->data_24;
    index = data->index_00;
    value = battle_command_records[index].target;
    kind = battle_command_records[index].value - 0xF0;
    state = object->state_19;

    switch (state) {
    case 0:
        if (battle_slot_readiness_filter(index, 0x16) != 0) {
            battle_slot_pick_idle_state(index, 0);
            object->state_19 = 1;
            if (kind != -1) {
                ItemRecord *entry = &item_records[kind];

                battle_command_records[index].field_0E = 0;
                if (entry->value_14 > game_rand() % 100) {
                    battle_id_table_release(kind + 0xF0);
                    battle_command_records[index].field_0E = 1;
                    if (entry->value_14 == 100) {
                        battle_command_records[index].field_0E = 0;
                    }
                }
            }
        }
        break;

    case 1:
        target = index;
        if (battle_slot_readiness_filter(index, 0) != 0 &&
            battle_slot_resolve_command_against_target(target, value) != 0) {
            battle_slot_state_change(index, 0xD);
            battle_slots[index].target = value;
            battle_slots[index].value_06 = kind;
            object->state_19 = 0xB;
        }
        break;

    case 0xB:
        if (battle_slot_readiness_filter(index, 0xD) != 0) {
            battle_slot_pick_idle_state(index, 0);
            object->state_19 = 0xD;
        }
        break;

    case 0xD:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            ItemRecord *entry = &item_records[kind];

            if ((index != value && entry->target != 2) ||
                battle_resources_ready() == 1) {
                battle_slot_update_low_value_flag(index);
                battle_slot_pick_idle_state(index, 0);
                object->state_19 = 0xC;
            }
        }
        break;

    case 0xC:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            data->flags_04 |= 1;
            battle_piece_tasks[index]->callback = battle_piece_task_idle_forward;
            battle_piece_tasks[index]->state = 0;
        }
        break;

    default:
        break;
    }
}

/* --- 0x80084C78: Vyse's special commands (command kind 8), first handler --- */

void battle_command_vyse_special_first(BattleCommandVyseSpecialFirstObject* object) {
    s16 index;
    int value;
    BattleCommandVyseSpecialFirstData* data;
    u8 state;

    data = object->data_24;
    index = data->index_00;
    value = battle_command_records[index].target;
    state = object->state_19;

    switch (state) {
    case 0:
        if (battle_slot_readiness_filter(index, 0x16) != 0) {
            battle_slot_pick_idle_state(index, 0);
            object->state_19 = 1;
        }
        break;

    case 1:
    {
        s16 previous;

        if (battle_slot_readiness_filter(0, 0) != 0 &&
            ((int (*)(int, int))battle_slot_resolve_command_against_target)(index, (s8)value) != 0) {
            previous = data->value_3C;
            data->value_3C = (*(BattleParty* *)&party_spirit)->current;
            battle_command_records[index].field_0D = 0;
            battle_effect_apply_to_slot(index, 0, 100);
            data->value_3C = previous;
            battle_slot_state_change(index, 0xC);
            battle_slots[index].target = value;
            battle_slots[index].value_06 = 0x3C;
            object->state_19 = 0xB;
        }
        break;
    }

    case 0xB:
        if (battle_slot_readiness_filter(index, 0x15) != 0) {
            battle_slot_pick_idle_state(index, 0);
            object->state_19 = 0xC;
        }
        break;

    case 0xC:
        if (battle_slot_readiness_filter(index, 0x16) != 0 &&
            battle_resources_ready() == 1) {
            data->flags_04 |= 1;
            battle_piece_tasks[index]->callback = battle_piece_task_idle_forward;
            battle_piece_tasks[index]->state = 0;
        }
        break;

    default:
        break;
    }
}

/* --- 0x80084E38: Vyse's special commands (command kind 8), second handler --- */

void battle_command_vyse_special_second(BattleCommandVyseSpecialFirstObject* object) {
    s16 index;
    int value;
    BattleCommandVyseSpecialFirstData* data;
    u8 state;

    data = object->data_24;
    index = data->index_00;
    value = battle_command_records[index].target;
    state = object->state_19;

    switch (state) {
    case 0:
        if (battle_slot_readiness_filter(index, 0x16) != 0) {
            battle_slot_pick_idle_state(index, 0);
            object->state_19 = 1;
        }
        break;

    case 1:
        if (battle_slot_readiness_filter(0, 0) != 0 &&
            battle_slot_readiness_filter(1, 0) != 0 &&
            battle_slot_readiness_filter(2, 0) != 0 &&
            battle_slot_readiness_filter(3, 0) != 0 &&
            ((int (*)(int, int))battle_slot_resolve_command_against_target)(index, (s8)value) != 0) {
            s16 previous;

            previous = data->value_3C;
            data->value_3C = (*(BattleParty* *)&party_spirit)->current;
            battle_command_records[index].field_0D = 0;
            battle_effect_apply_to_slot(index, 0, 100);
            data->value_3C = previous;
            battle_slot_state_change(index, 0xC);
            battle_slots[index].target = value;
            battle_slots[index].value_06 = 0x3D;
            object->state_19 = 0xB;
        }
        break;

    case 0xB:
        if (battle_slot_readiness_filter(index, 0xC) != 0) {
            battle_slot_pick_idle_state(index, 0);
            object->state_19 = 0xC;
        }
        break;

    case 0xC:
        if (battle_slot_readiness_filter(0, 0x16) != 0 &&
            battle_slot_readiness_filter(1, 0x16) != 0 &&
            battle_slot_readiness_filter(2, 0x16) != 0 &&
            battle_slot_readiness_filter(3, 0x16) != 0) {
            data->flags_04 |= 1;
            battle_piece_tasks[index]->callback = battle_piece_task_idle_forward;
            battle_piece_tasks[index]->state = 0;
        }
        break;

    default:
        break;
    }
}

/* --- 0x80085064: Magic and S-Move (command kinds 1 and 2) --- */

void battle_command_magic_and_smove(BattleCommandVyseSpecialFirstObject* object) {
    s16 index;
    int value;
    BattleCommandVyseSpecialFirstData* data;

    data = object->data_24;
    index = data->index_00;
    value = battle_command_records[index].target;

    switch (object->state_19) {
    case 0:
        if (((int (*)(int, int))battle_slot_readiness_filter)(index, 0x16) != 0) {
            battle_slot_pick_idle_state(index, 0);
            object->state_19 = 1;
            if (battle_command_records[index].value == 0x77) {
                battle_party_slot_pick_item(index);
                battle_command_records[index].field_0D = 0;
            }
        }
        break;

    case 1:
        if (((int (*)(int, int))battle_slot_readiness_filter)(index, 0) != 0 &&
            battle_slot_resolve_command_against_target(index, value) != 0) {
            const MagicRecord* table;
            s16 previous;

            table = &magic_records[(u8)battle_command_records[index].value];
            previous = data->value_3C;
            data->value_3C = (s8)battle_command_records[index].field_0D;
            battle_command_records[index].field_0D = 0;
            battle_effect_apply_to_slot(index, 0, 100);
            data->value_3C = previous;

            if (table->kind == 0) {
                switch (table->effect) {
                case 0:
                case 4:
                case 0x11:
                    if ((battle_members[index]->round_flags & 0x10) != 0) {
                        battle_members[index]->round_flags |= 0x20;
                    } else {
                        battle_members[index]->round_flags |= 0x10;
                    }
                    break;

                case 0x1F:
                case 0x20:
                    if ((battle_members[index]->round_flags & 4) != 0) {
                        battle_members[index]->round_flags |= 8;
                    } else {
                        battle_members[index]->round_flags |= 4;
                    }
                    break;

                case 0x12:
                case 0x13:
                case 0x14:
                case 0x15:
                case 0x16:
                    if ((battle_members[index]->round_flags & 0x40) != 0) {
                        battle_members[index]->round_flags |= 0x80;
                    } else {
                        battle_members[index]->round_flags |= 0x40;
                    }
                    break;
                }
                battle_members[index]->mp--;
            }

            ((void (*)(int, int))battle_slot_state_change)(index, 0xC);
            battle_slots[index].target = value;
            battle_slots[index].value_06 = battle_command_records[index].value;
            object->state_19 = 0xB;
        }
        break;

    case 0xB:
        if (((int (*)(int, int))battle_slot_readiness_filter)(index, 0xC) != 0) {
            battle_slot_pick_idle_state(index, 0);
            object->state_19 = 0xC;
        }
        break;

    case 0xC:
        if (((int (*)(int, int))battle_slot_readiness_filter)(index, 0) != 0) {
            const MagicRecord* table = &magic_records[(u8)battle_command_records[index].value];
            if ((index == value || table->target == 2) &&
                battle_resources_ready() != 1) {
                break;
            }
            battle_slot_update_low_value_flag(index);
            battle_slot_pick_idle_state(index, 0);
            object->state_19 = 0xD;
        }
        break;

    case 0xD:
        if (battle_resources_ready() == 1 && ((int (*)(int, int))battle_slot_readiness_filter)(index, 0) != 0) {
            data->flags_04 |= 1;
            battle_piece_tasks[index]->callback = battle_piece_task_idle_forward;
            battle_piece_tasks[index]->state = 0;
            battle_members[index]->status &= ~0x00400000u;
        }
        break;
    }
}

/* --- 0x80085414: choose an item for a party slot at random --- */

/*
 * battle_party_slot_pick_item: choose an item for a party slot at random.
 *
 * Game: collects up to three of item ids 0x24 to 0x31 that the member's kind has and picks one,
 *   favouring the later ones; stores it in the slot's command record (+6).
 * In: the slot (16-bit).
 * Out: none.
 * Side effects: writes battle_command_records; draws random numbers.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_party_slot_pick_item(int slot_wide)
{ s16 slot = (s16)slot_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 list[3];
    s32 item;
    s32 count;
    u8 *record;
    s32 pick;
    s32 result;
    MagicRecord *entry;

    record = ((u8 *)&game_progress) + ((BattlePartySlotPickItemPayload *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[slot]))->kind_02 * 0x5C;
    list[0] = -1;
    list[1] = -1;
    list[2] = -1;
    item = 0x24;
    count = 0;
    for (; item <= 0x31; item++) {
        if (party_member_has_learned(record, item) != 0) {
            list[count++] = item;
        }
    }
    switch (count) {
    case 1:
        item = list[0];
        battle_command_records[slot].value = item;
        break;
    case 2:
        item = list[((u32 (*)(void))game_rand)() & 1];
        battle_command_records[slot].value = item;
        break;
    case 3:
        if (((u32 (*)(void))game_rand)() & 1) {
            pick = 2;
        } else if (((u32 (*)(void))game_rand)() & 1) {
            pick = 1;
        } else {
            pick = 0;
        }
        item = list[pick];
        battle_command_records[slot].value = item;
        break;
    }
    entry = &magic_records[item];
    if (entry->target == 4) {
        result = -1;
    } else {
        result = battle_board_pick_first_candidate(slot, 1);
    }
    battle_command_records[slot].target = result;
}

/* --- 0x800855AC: choose or keep a party slot's target --- */

/*
 * battle_party_slot_choose_target: choose or keep a party slot's target.
 *
 * Game: a member flagged 0x800 gets a target from either side; otherwise keeps its enemy target
 *   while that is still valid, else picks a new enemy. A failed pick sets the slot's timer to 1.
 * In: the slot.
 * Out: 2 for a new target, 1 for a kept one, 0 on failure.
 * Side effects: writes the slot records.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_party_slot_choose_target(int index) {
    int result;
    s8 value;

    if ((battle_members[index]->status & 0x800) != 0) {
        result = (s8)battle_board_pick_first_valid_candidate(index, 3);
        if (result == -1) {
            battle_command_records[index].value = 1;
            return 0;
        }

        battle_command_records[index].target = result;
        return 2;
    }

    value = battle_command_records[index].target;
    if (value != -1 && value > 3 && battle_slot_is_able((u8)value) != 0) {
        if (battle_piece_validate_candidate(index, value) != 0) {
            if (battle_piece_moves_twice(index) == 0 &&
                ((BattlePartySlotChooseTargetState *)TASK_SLOT0(((SkiesTask* *)&battle_piece_tasks)[index]))->state <= 4) {
                return 1;
            }
        }

        battle_command_records[index].value = 1;
        return 1;
    }

    result = (s8)battle_board_pick_first_valid_candidate(index, 2);
    if (result == -1) {
        battle_command_records[index].value = 1;
        return 0;
    }

    battle_command_records[index].target = result;
    return 2;
}

/* --- 0x8008571C: set a party slot's target to suit its command --- */

/*
 * battle_party_slot_target_for_command: set a party slot's target to suit its command.
 *
 * Game: by the command's targeting code: enemy-side commands keep or pick an enemy, own-side
 *   commands keep an ally or fall back to the slot itself; flag 0x800 picks from either side.
 * In: the slot.
 * Out: 1 or 2 as battle_party_slot_choose_target.
 * Side effects: writes the slot records.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_party_slot_target_for_command(int index)
{
    int result;
    s8 value;

    if ((battle_members[index]->status & 0x800) != 0) {
        value = (s8)battle_board_pick_first_candidate(index, 3);
        if (value == -1) {
            return 0;
        }

        battle_command_records[index].target = value;
        return 2;
    }

    result = (u8)battle_move_targeting_code(index);
    if (result == 3 || (result >= 0x20 && result < 0x40)) {
        value = battle_command_records[index].target;
        if (value != -1 && value > 3 && battle_slot_is_able(value) != 0) {
            return 1;
        }

        value = (s8)battle_board_pick_first_candidate(index, 2);
        if (value == -1) {
            return 0;
        }

        battle_command_records[index].target = value;
        return 2;
    }

    if (result == 1 || (result >= 0x60 && result < 0xC8)) {
        value = battle_command_records[index].target;
        if (value != -1) {
            result = battle_current_slot_command_resource_byte_discard();
            if ((u8)(result - 0x1B) <= 1 || (s8)result == 0x2F) {
                return 1;
            }

            if (battle_slot_is_able(value) != 0) {
                return 1;
            }
        }

        battle_command_records[index].target = (s8)index;
        return 2;
    }

    return 1;
}

/* --- 0x800858B8: Run (command kind 6) --- */

/*
 * battle_command_run: the Run command of a party member.
 *
 * Game: the member plays the run motion (10) and rolls the escape (battle_slot_random_progress_test). On
 *   success the member leaves (flag 0x2000, piece kind -3). On failure every able
 *   party member gets the guard bit for the rest of the round.
 * In: object, the member's piece task.
 * Out: nothing.
 * Side effects: member flags (+0x1C: 0x2000, or bit 0 on all four), battle_slot_characters,
 *   battle_slots[index] +0x08 (1 escaped, 0 failed), the piece's flags (0x10 escaped,
 *   1 done).
 * Confirmed: read from code (2026-11-16).
 */

void battle_command_run(BattleCommandRunObject* object)
{
    s16 index;
    BattleCommandItemsData* work;
    SkiesBattleMember* record;

    work = object->work_24;
    index = work->index_00;

    switch (object->state_19) {
    case 0:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            object->state_19 = 10;
        }
        break;

    case 10:
        battle_slot_state_change(index, 10);
        if (battle_slot_random_progress_test(index) != 0) {
            object->state_19 = 1;
            battle_slots[index].kind_08 = 1;
        } else {
            object->state_19 = 2;
            battle_slots[index].kind_08 = 0;
        }
        break;

    case 1:
        if (battle_slot_readiness_filter(index, 10) != 0) {
            record = battle_members[index];
            record->status |= 0x2000;
            battle_slot_characters[index] = -3;
            work->flags_04 |= 0x10;
            battle_piece_tasks[index]->callback = battle_piece_task_idle_forward;
            battle_piece_tasks[index]->state = 0;
        }
        break;

    case 2:
        if (battle_slot_readiness_filter(index, 10) != 0) {
            int i;

            for (i = 0; i <= 3; i++) {
                if (battle_slot_is_able((signed char)i) != 0) {
                    battle_members[i]->status |= 1;
                }
            }
            battle_slot_pick_idle_state(index, 0);
            object->state_19 = 3;
        }
        break;

    case 3:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            work->flags_04 |= 1;
            battle_piece_tasks[index]->callback = battle_piece_task_idle_forward;
            battle_piece_tasks[index]->state = 0;
        }
        break;
    }
}

/* --- 0x80085ADC: Focus (command kind 0) --- */

/*
 * battle_command_focus: the Focus command of a party member.
 *
 * Game: the member plays the focus motion (9) and adds its Spirit value to the
 *   battle's gauge: the amount is the 16-bit value at +0x1C of the member's party
 *   record (battle_party_slot_record_value_1c), or 0 while the member has a status in 0x3100.
 * In: object, the member's piece task.
 * Out: nothing.
 * Side effects: stores the amount in the piece's result (+0x3C), queues effect 101
 *   with it (battle_effect_apply_to_slot), sets the done flag and returns the task to battle_piece_task_idle_forward.
 * Confirmed: read from code (2026-11-16); the handler table is in battle_party_command_dispatch.
 */

void battle_command_focus(BattleCommandVyseSpecialFirstObject* object)
{
    s16 index;
    BattleCommandVyseSpecialFirstData* data = object->data_24;
    index = data->index_00;

    switch (object->state_19) {
    case 0:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            battle_slot_pick_idle_state(index, 0);
            object->state_19 = 10;
        }
        break;

    case 10:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            battle_slot_state_change(index, 9);
            if ((battle_members[index]->status & 0x3100) != 0) {
                battle_slots[index].kind_08 = 0;
                data->value_3C = 0;
            } else {
                battle_slots[index].kind_08 = 1;
                data->value_3C = (s16)battle_party_slot_record_value_1c(index);
            }
            battle_effect_apply_to_slot(index, 15, 101);
            object->state_19 = 1;
        }
        break;

    case 1:
        if (battle_slot_readiness_filter(index, 9) != 0) {
            battle_slot_pick_idle_state(index, 0);
            object->state_19 = 2;
        }
        break;

    case 2:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            data->flags_04 |= 1;
            battle_piece_tasks[index]->callback = battle_piece_task_idle_forward;
            battle_piece_tasks[index]->state = 0;
        }
        break;
    }
}

/* --- 0x80085C88: Guard (command kind 4) --- */

/*
 * battle_command_guard: the Guard command.
 *
 * Game: sets the member's guard bit (bit 0 of flags +0x1C), which halves the damage
 *   it takes (battle_roll_scaled_amount), and ends the turn at once. The order builder battle_phase_build_turn_order
 *   has already set the same bit at the start of the round, so a guard protects from
 *   the round's first action.
 * In: input, the piece task.
 * Out: nothing.
 * Side effects: the member's flags, the piece's done flag, the task's callback.
 * Confirmed: read from code (2026-11-16).
 */

void battle_command_guard(SkiesTask *input)
{
    Work *work = ((Work *)TASK_SLOT0(input));
    s16 index = work->index_0;
    battle_members[index]->status |= 1;
    work->flags_4 |= 1;
    battle_piece_tasks[index]->callback = battle_piece_task_idle_forward;
    battle_piece_tasks[index]->state = 0;
}

/* --- 0x80085CE0: slot task: an interaction applied to a target --- */

static inline s8 map_value(int value_wide)
{ s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    switch (value) {
    case 0x46:
        return 11;
    case 0x45:
        return 9;
    case 0x47:
        return 12;
    case 0x48:
        return 14;
    case 0x49:
        return 26;
    case 4:
        return 3;
    case 8:
        return 7;
    default:
        return value;
    }
}

/*
 * battle_slot_task_targeted_interaction: slot task: an interaction applied to a target.
 *
 * Game: sets up, dispatches to the target with its code remapped for the two transfers, polls for
 *   completion, updates the paired records, and clears references to the finished slot in slots 4
 *   to 11.
 * In: the slot's task (state byte +0x19; data at +0x24 with the slot index at +0).
 * Out: none.
 * Side effects: writes the task, its data and the slot records (battle_slots).
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_slot_task_targeted_interaction(Object *object)
{
    s16 index;
    int value;
    BattleSlotTaskTargetedInteractionWork *work;
    u8 state;

    work = object->work_24;
    index = work->index_00;
    value = battle_command_records[index].target;
    state = object->state_19;

    switch (state) {
    case 0:
        if (value == -1) {
            battle_slot_pick_idle_state(index, 0);
            object->state_19 = 20;
        } else {
            object->state_19 = 1;
        }
        break;

    case 1:
        if (((int (*)(int, int))battle_slot_resolve_command_against_target)(index, (s8)value) != 0) {
            s8 target_value = battle_command_records[value].reaction_09;

            if (target_value != -1) {
                s16 previous;

                target_value = map_value(target_value);
                previous = ((BattleSlotTaskTargetedInteractionWork *)TASK_SLOT0(battle_piece_tasks[value]))->value_3C;
                battle_action_dispatch(index, value, 0, target_value);
                ((BattleSlotTaskTargetedInteractionWork *)TASK_SLOT0(battle_piece_tasks[value]))->value_3C = previous;
            }
            object->state_19 = 100;
        } else {
            break;
        }
        /* fall through */

    case 100:
        battle_slot_state_change(index, 7);
        battle_slots[index].target = value;
        ((BattleSlotTaskTargetedInteractionWork *)TASK_SLOT0(battle_piece_tasks[value]))->flags_04 |= 0x20;
        ((BattleSlotTaskTargetedInteractionWork *)TASK_SLOT0(battle_piece_tasks[value]))->state_50 = 4;
        battle_slots[value].ready = 0;
        object->state_19 = 11;
        break;

    case 11:
        if (battle_slot_readiness_filter(index, 7) != 0) {
            s8 target_value;

            lbl_80347348 = 1;
            target_value = battle_command_records[value].reaction_09;
            if (target_value != -1) {
                switch (target_value) {
                case 0x46:
                    target_value = 11;
                    break;
                case 0x45:
                    target_value = 9;
                    break;
                case 0x47:
                    target_value = 12;
                    break;
                case 0x48:
                    target_value = 14;
                    break;
                case 0x49:
                    target_value = 26;
                    break;
                case 4:
                    target_value = 3;
                    break;
                case 8:
                    target_value = 7;
                    break;
                }
                battle_effect_apply_to_slot(value, 0, target_value);
            }

            if (battle_command_records[value].linked_0A != 0) {
                ((BattleSlotTaskTargetedInteractionWork *)TASK_SLOT0(battle_piece_tasks[value]))->state_50 = 4;
                battle_slots[index].ready = 0;
                object->state_19 = 14;
            } else {
                object->state_19 = 15;
                battle_slot_pick_idle_state(index, 0);
            }
        }
        break;

    case 14:
        if (battle_slot_readiness_filter(index, 18) != 0) {
            battle_command_records[value].linked_0A = 0;
            battle_slots[value].flag_0A = 0;
            battle_slot_pick_idle_state(index, 0);
            object->state_19 = 15;
        }
        break;

    case 15:
        if (battle_slot_readiness_filter(index, 22) != 0 &&
            battle_slot_readiness_filter(value, 22) != 0) {
            if ((battle_members[index]->status & 0x2100) != 0) {
                battle_slot_state_change(index, 14);
                battle_slot_characters[index] = -2;
                object->state_19 = 17;
            } else {
                battle_slot_pick_idle_state(index, 0);
                object->state_19 = 16;
            }
        }
        break;

    case 16:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            work->flags_04 |= 1;
            battle_piece_tasks[index]->callback = battle_piece_task_idle_forward;
            battle_piece_tasks[index]->state = 0;
        }
        break;

    case 17:
        if (battle_slot_readiness_filter(index, 14) != 0) {
            int i;

            work->flags_04 |= 1;
            battle_piece_tasks[index]->callback = battle_slot_task_state13_then_release;
            battle_piece_tasks[index]->state = 0;
            for (i = 4; i < 12; i++) {
                if (battle_slots[i].target == index) {
                    battle_slots[i].target = i;
                }
                if (battle_slots[i].value_0D == index) {
                    battle_slots[i].value_0D = i;
                }
            }
            battle_turn_wait_bits &= ~(1 << index);
        }
        break;

    case 20:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            battle_piece_tasks[index]->callback = battle_piece_task_idle_forward;
            battle_piece_tasks[index]->state = 0;
            work->flags_04 |= 2;
        }
        break;

    default:
        break;
    }
}

/* --- 0x80086308: weapon attack (command kind 3) of a party member; intentional fallthrough --- */

/*
 * battle_command_weapon_attack: a party member's weapon attack, as a board piece's state machine.
 *
 * Game: the Attack command. The attacker's piece plans a path to its target
 *   (battle_piece_path_walk_and_mark), walks it cell by cell (motion 4), and once it touches the target
 *   (battle_slot_resolve_command_against_target) swings (motion 5, or 6 when the hit result stored for the target,
 *   battle_command_records[target] +0x08, is 2). The target's piece is put in its "being hit"
 *   state at the start of the swing. The damage itself lands from the attacking
 *   character's hit event (battle_actor_apply_action_event), not from here; what this
 *   applies once the swing motion is up (battle_effect_apply_to_slot) is the status the
 *   hit carried, when one was rolled (the target's command record +0x09), mapped to
 *   the effect kind that sets the status without taking the damage a second time.
 *   If the target answers with a counterattack (its +0x0A byte) the
 *   attacker waits for motion 18, then both settle (motion 22) and the turn is
 *   reported done. With no path it attacks from where it stands (state 10). A weapon
 *   attack is this state machine and numbered motions, not one of the command lists
 *   that spells and S-moves play.
 * In: object, the attacker's piece task (state byte +0x19, the piece at slot 0); the
 *   target slot in battle_command_records[index] +0x04 (-1: nothing to attack, state 20).
 * Out: nothing.
 * Side effects: moves the piece along its path, sets the target piece's flag 0x20 and
 *   state_50 = 4, dispatches the target's reaction (battle_action_dispatch), sets lbl_80347348,
 *   and ends by setting the piece's done flag (+0x04 bit 0) and handing the task back
 *   to the idle callback battle_piece_task_idle_forward. An attacker that died in the exchange (flags
 *   0x2100) plays motion 14 and is retired (battle_slot_task_state13_then_release).
 * Confirmed: read from code (2026-11-16), for docs/game/battles.md; not traced in a
 *   run.
 */

void battle_command_weapon_attack(BattleCommandWeaponAttackObject *object)
{
    s16 index;
    int value;
    int source;
    BattleCommandWeaponAttackWork *work;
    u8 state;

    work = object->work_24;
    index = work->index_00;
    value = battle_command_records[index].target;
    state = object->state_19;

    switch (state) {
    case 0:
        battle_slots[index].target = value;
        if (value == -1) {
            object->state_19 = 20;
            break;
        }
        object->state_19 = 1;
        work->cursor_15 = 0;
        if (battle_piece_path_walk_and_mark(work) == 0) {
            object->state_19 = 10;
            break;
        }
        /* Intentional fallthrough: state 14 continues through state 15. */

    case 1:
        if (battle_slot_readiness_filter(index, 22) != 0) {
            battle_slot_pick_idle_state(index, 0);
            object->state_19 = 2;
        }
        break;

    case 2:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            battle_piece_path_skip_straight_run(work);
            battle_piece_try_move_footprint(work, work->pairs_17[work->cursor_15 * 2],
                        work->pairs_17[work->cursor_15 * 2 + 1], index);
            battle_slot_state_reset_to_4(index);
            object->state_19 = 3;
        }
        break;

    case 3: {
        source = index;

        if (battle_slot_readiness_filter(index, 4) != 0) {
            battle_piece_trace_path(work, index);
            work->cursor_15++;
            if (work->cursor_15 == work->count_14) {
                if (((int (*)(int, int))battle_slot_resolve_command_against_target)(source, (s8)value) != 0) {
                    s8 target_value = battle_command_records[value].reaction_09;

                    if (target_value != -1) {
                        s16 previous;

                        target_value = map_value(target_value);
                        previous = ((BattleCommandWeaponAttackWork *)TASK_SLOT0(battle_piece_tasks[value]))->value_3C;
                        battle_action_dispatch(index, value, 0, target_value);
                        ((BattleCommandWeaponAttackWork *)TASK_SLOT0(battle_piece_tasks[value]))->value_3C = previous;
                    }
                    if (battle_command_records[value].result_08 == 2) {
                        battle_slot_state_change(index, 6);
                    } else {
                        battle_slot_state_change(index, 5);
                    }
                    battle_slots[index].target = value;
                    ((BattleCommandWeaponAttackWork *)TASK_SLOT0(battle_piece_tasks[value]))->flags_04 |= 0x20;
                    battle_slots[value].ready = 0;
                    ((BattleCommandWeaponAttackWork *)TASK_SLOT0(battle_piece_tasks[value]))->state_50 = 4;
                    object->state_19 = 11;
                } else {
                    object->state_19 = 10;
                }
            } else {
                battle_piece_path_skip_straight_run(work);
                battle_piece_try_move_footprint(work, work->pairs_17[work->cursor_15 * 2],
                            work->pairs_17[work->cursor_15 * 2 + 1], index);
                battle_slot_state_reset_to_4(index);
            }
        }
        break;
    }

    case 10: {
        source = index;

        if (battle_slot_readiness_filter(index, 22) == 0) {
            break;
        }
        if (((int (*)(int, int))battle_slot_resolve_command_against_target)(source, (s8)value) == 0) {
            break;
        }
        {
            s8 target_value = battle_command_records[value].reaction_09;

            if (target_value != -1) {
                SavedPartnerValue saved;

                switch (target_value) {
                case 0x46: target_value = 11; break;
                case 0x45: target_value = 9; break;
                case 0x47: target_value = 12; break;
                case 0x48: target_value = 14; break;
                case 0x49: target_value = 26; break;
                case 4: target_value = 3; break;
                case 8: target_value = 7; break;
                }
                saved.value = ((BattleCommandWeaponAttackWork *)TASK_SLOT0(battle_piece_tasks[value]))->value_3C;
                battle_action_dispatch(index, value, 0, target_value);
                ((BattleCommandWeaponAttackWork *)TASK_SLOT0(battle_piece_tasks[value]))->value_3C = saved.value;
            }
        }
        object->state_19 = 100;
        /* fall through */
    }

    case 100:
        if (battle_command_records[value].result_08 == 2) {
            battle_slot_state_change(index, 6);
        } else {
            battle_slot_state_change(index, 5);
        }
        battle_slots[index].target = value;
        ((BattleCommandWeaponAttackWork *)TASK_SLOT0(battle_piece_tasks[value]))->flags_04 |= 0x20;
        ((BattleCommandWeaponAttackWork *)TASK_SLOT0(battle_piece_tasks[value]))->state_50 = 4;
        battle_slots[value].ready = 0;
        object->state_19 = 11;
        break;

    case 11:
        if (battle_slot_readiness_filter(index, 5) != 0) {
            s8 target_value;

            lbl_80347348 = 1;
            target_value = battle_command_records[value].reaction_09;
            if (target_value != -1) {
                switch (target_value) {
                case 0x46: target_value = 11; break;
                case 0x45: target_value = 9; break;
                case 0x47: target_value = 12; break;
                case 0x48: target_value = 14; break;
                case 0x49: target_value = 26; break;
                case 4: target_value = 3; break;
                case 8: target_value = 7; break;
                }
                battle_effect_apply_to_slot(value, 0, target_value);
            }

            if (battle_command_records[value].linked_0A != 0) {
                object->state_19 = 14;
                battle_slots[index].ready = 0;
            } else {
                object->state_19 = 15;
                battle_slot_pick_idle_state(index, 0);
            }
        }
        break;

    case 14:
        if (battle_slot_readiness_filter(index, 18) != 0) {
            battle_command_records[value].linked_0A = 0;
            battle_slots[value].flag_0A = 0;
            battle_slot_pick_idle_state(index, 0);
            object->state_19 = 15;
            break;
        }
        /* fall through */

    case 15:
        if (battle_slot_readiness_filter(index, 22) == 0 || battle_slot_readiness_filter(value, 22) == 0) {
            break;
        }
        if ((battle_members[index]->status & 0x2100) != 0) {
            battle_slot_state_change(index, 14);
            battle_slot_characters[index] = -2;
            object->state_19 = 17;
        } else {
            battle_slot_pick_idle_state(index, 0);
            object->state_19 = 16;
        }
        /* fall through */

    case 16:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            work->flags_04 |= 1;
            battle_piece_tasks[index]->callback = battle_piece_task_idle_forward;
            battle_piece_tasks[index]->state = 0;
        }
        break;

    case 17:
        if (battle_slot_readiness_filter(index, 14) != 0) {
            int i;

            work->flags_04 |= 1;
            battle_piece_tasks[index]->callback = battle_slot_task_state13_then_release;
            battle_piece_tasks[index]->state = 0;
            for (i = 4; i < 12; i++) {
                if (battle_slots[i].target == index) {
                    battle_slots[i].target = i;
                }
                if (battle_slots[i].value_0D == index) {
                    battle_slots[i].value_0D = i;
                }
            }
            battle_turn_wait_bits &= ~(1 << index);
        }
        break;

    case 20:
        if (battle_slot_readiness_filter(index, 22) != 0) {
            battle_slot_pick_idle_state(index, 0);
        }
        break;

    case 21:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            battle_piece_tasks[index]->callback = battle_piece_task_idle_forward;
            battle_piece_tasks[index]->state = 0;
            work->flags_04 |= 2;
        }
        break;

    default:
        break;
    }
}

/* --- 0x80086C48: forward to battle_piece_task_idle --- */

/*
 * battle_piece_task_idle_forward: forward to battle_piece_task_idle.
 *
 * Game: a callback that passes its task on.
 * In: the slot's task (state byte +0x19; data at +0x24 with the slot index at +0).
 * Out: none.
 * Side effects: as battle_piece_task_idle.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_piece_task_idle_forward(struct BattlePieceTaskIdleObject *object) {
    battle_piece_task_idle(object);
}

/* --- 0x80086C68: party turn start callback --- */

/*
 * Departure from the decomp: the task
 * header is the host SkiesTask (task.h), whose callback at +0x00 is an 8-byte host
 * pointer, so the decomp's view `callback; pad[0x15]; ...` of the piece tasks in
 * battle_piece_tasks put the state byte at host +0x1D; the pad is 0x11 bytes here, which
 * keeps it at retail +0x19 (and slot 0 at host +0x28). The grid piece keeps its
 * retail layout (battle_piece.h): its member (+0x08) is a guest address, read through
 * HOST().
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * Party turn start callback (installed by battle_phase_start_acting_slot for slots < 4): it resolves the
 * slot's command, then hands battle_piece_tasks[index] to the phase handler for the command
 * kind and resets its state byte (+0x19).
 */

/* Party turn start callback (installed by battle_phase_start_acting_slot for slots < 4).
   It resolves the slot's command, then hands battle_piece_tasks[index] to the
   phase handler for the command kind and resets its state byte (+0x19). */
void battle_party_command_dispatch(BattlePartyCommandDispatchObject* object) {
    s16 index;
    BattlePartyCommandDispatchData* data;
    SkiesBattleMember* record;
    int state;

    data = object->data;
    record = (SkiesBattleMember *)HOST(data->record);
    index = data->index;

    switch (object->state) {
    case 0:
        /* Record flags 0x6500: set data flag 2 and stay in state 0. */
        if (record->status & 0x6500) {
            data->flags |= 2;
            break;
        }

        /* Flag 0x800 or no target (-1): fall back to kind 3 via battle_party_slot_choose_target. */
        if ((record->status & 0x800) != 0 || battle_command_records[index].target == -1) {
            battle_command_records[index].kind = 3;
            battle_command_records[index].value = 0;
            ((void (*)(int))battle_party_slot_choose_target)(index);
        } else if (battle_command_records[index].kind == 11) {
            data->flags |= 2;
        }

        object->state = 3;
        break;

    case 1:
        if (battle_slot_readiness_filter(index, 0x16) != 0) {
            ((void (*)(s16, int))battle_slot_pick_idle_state)(index, 0);
            object->state = 2;
        }
        break;

    case 2:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            object->state = 3;
        }
        break;

    case 3:
        state = battle_command_records[index].kind;
        if (state != 4 && state != 6 && state != 0) {
            if (state == 3 && battle_command_records[index].value == 0) {
                ((void (*)(int))battle_party_slot_choose_target)(index);
            }

            state = battle_command_records[index].kind;
            /* battle_party_slot_target_for_command runs unless kind 3 has timer != 1; the timer resets
               only for kind 3 with timer 1 and the target in contact (battle_piece_touches). */
            if ((state != 3 || battle_command_records[index].value == 1) &&
                ((int (*)(s16))battle_party_slot_target_for_command)(index) != 0 && state == 3 &&
                battle_piece_touches(index, battle_command_records[index].target) != 0) {
                battle_command_records[index].value = 0;
            }
        }

        data->flags |= 1;

        switch (battle_command_records[index].kind) {
        case 0:
            battle_piece_tasks[index]->callback = battle_command_focus;
            battle_piece_tasks[index]->state = 0;
            break;

        case 6:
            battle_piece_tasks[index]->callback = battle_command_run;
            battle_piece_tasks[index]->state = 0;
            break;

        case 4:
            battle_piece_tasks[index]->callback = battle_command_guard;
            battle_piece_tasks[index]->state = 0;
            break;

        case 3:
            if (battle_command_records[index].value == 0) {
                battle_piece_tasks[index]->callback = battle_command_weapon_attack;
                battle_piece_tasks[index]->state = 0;
                battle_command_weapon_attack(object);
            } else {
                battle_piece_tasks[index]->callback = battle_slot_task_targeted_interaction;
                battle_piece_tasks[index]->state = 0;
            }
            break;

        case 1:
        case 2:
            battle_piece_tasks[index]->callback = battle_command_magic_and_smove;
            battle_piece_tasks[index]->state = 0;
            break;

        case 8:
            /* Kind 8 id 0x3D takes its own handler. */
            if (battle_command_records[index].value == 0x3D) {
                battle_piece_tasks[index]->callback = battle_command_vyse_special_second;
                battle_piece_tasks[index]->state = 0;
            } else {
                battle_piece_tasks[index]->callback = battle_command_vyse_special_first;
                battle_piece_tasks[index]->state = 0;
            }
            break;

        case 5:
            battle_piece_tasks[index]->callback = battle_command_items;
            battle_piece_tasks[index]->state = 0;
            break;
        }
        break;
    }
}

/* --- 0x80087054: forward to battle_piece_task_idle (second copy) --- */

/*
 * battle_piece_task_idle_forward_twin: forward to battle_piece_task_idle (second copy).
 *
 * Game: a callback that passes its task on.
 * In: the slot's task (state byte +0x19; data at +0x24 with the slot index at +0).
 * Out: none.
 * Side effects: as battle_piece_task_idle.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_piece_task_idle_forward_twin(struct BattlePieceTaskIdleObject *object) {
    battle_piece_task_idle(object);
}

/* --- 0x80087074: advances an action-driven object through setup, dispatch, and cleanup --- */

/* Advances an action-driven object through setup, dispatch, and cleanup. */
void battle_action_object_advance(BattleActionObjectAdvanceObject *object)
{
    s16 index;
    int value;
    s32 slot;
    BattleActionObjectAdvanceWork *work;
    u8 state;

    work = object->work_24;
    index = work->index_00;
    value = battle_command_records[index].target;
    state = object->state_19;

    switch (state) {
    case 0:
        if (battle_slot_readiness_filter(index, 22) != 0) {
            battle_slot_pick_idle_state(index, 0);
            if (battle_command_records[index].value == 0x37 &&
                (work->type_02 == 0x8A || work->type_02 == 0x8B)) {
                object->state_19 = 100;
            } else {
                object->state_19 = 1;
            }
        }
        break;

    case 100: {
        s8 mode;
        s8 handshake_value;

        if (work->mode_0C == 1) {
            if (work->value_0D == 1) {
                mode = 1;
                handshake_value = 7;
            } else {
                mode = 7;
                handshake_value = 7;
            }
        } else if (work->value_0D == 1) {
            mode = 1;
            handshake_value = 1;
        } else {
            mode = 7;
            handshake_value = 1;
        }

        battle_piece_try_move_footprint(work, mode, handshake_value, index);
        battle_slot_state_reset_to_4(index);
        object->state_19 = 101;
        /* fall through */
    }

    case 101:
        if (battle_slot_readiness_filter(index, 4) != 0) {
            battle_slot_pick_idle_state(index, 0);
            battle_piece_trace_path(work, index);
            object->state_19 = 1;
        }
        break;

    case 1:
        slot = index;
        if (battle_slot_readiness_filter(index, 0) != 0) {
            if (battle_slot_resolve_command_against_target(slot, value) != 0) {
                EnemyMove *action;
                s16 timer;
                s8 opcode;

            timer = battle_command_records[index].value;

            if (battle_command_records[index].kind == 12) {
                action = &enemy_moves[timer + 0x24];
                battle_slot_state_change(index, 11);
            } else {
                action = &enemy_moves[timer];
                battle_slot_state_change(index, 12);
            }

            if (action->spell != 0) {
                opcode = action->effect;
                ((Record * *)&battle_members)[index]->flags_10 |= 0x4000;

                switch (opcode) {
                case 0:
                case 4:
                case 17:
                    if ((((Record * *)&battle_members)[index]->flags_10 & 0x10) != 0) {
                        ((Record * *)&battle_members)[index]->flags_10 |= 0x20;
                    } else {
                        ((Record * *)&battle_members)[index]->flags_10 |= 0x10;
                    }
                    break;
                case 31:
                case 32:
                    if ((((Record * *)&battle_members)[index]->flags_10 & 4) != 0) {
                        ((Record * *)&battle_members)[index]->flags_10 |= 8;
                    } else {
                        ((Record * *)&battle_members)[index]->flags_10 |= 4;
                    }
                    break;
                case 5:
                case 6:
                case 9:
                case 11:
                case 12:
                case 20:
                case 21:
                case 26:
                    if ((((Record * *)&battle_members)[index]->flags_10 & 0x40) != 0) {
                        ((Record * *)&battle_members)[index]->flags_10 |= 0x80;
                    } else {
                        ((Record * *)&battle_members)[index]->flags_10 |= 0x40;
                    }
                    break;
                default:
                    break;
                }
            } else {
                ((Record * *)&battle_members)[index]->flags_10 |= 0x8000;

                if ((s8)battle_current_slot_command_resource_byte_discard() == 0x2B || (s8)battle_current_slot_command_resource_byte_discard() == 0x40) {
                    value = battle_command_records[index].target;
                    timer = battle_command_records[index].value;
                }

                switch (timer) {
                case 0x2E:
                case 0x41:
                case 0x56:
                    ((Record * *)&battle_members)[index]->field_24 = 1;
                    break;
                case 0x0D:
                case 0x14:
                case 0x25:
                case 0x2F:
                case 0x3F:
                case 0x11E:
                    ((Record * *)&battle_members)[index]->flags_10 |= 0x100;
                    break;
                case 9:
                case 0x37:
                    ((Record * *)&battle_members)[index]->flags_10 |= 0x2000;
                    break;
                case 0x12D:
                    ((Record * *)&battle_members)[index]->flags_10 |= 0x20000;
                    break;
                default:
                    switch ((s8)action->effect) { /* retail reads the effect code signed here */
                    case 0x1F:
                        if ((((Record * *)&battle_members)[index]->flags_10 & 0x200) != 0) {
                            ((Record * *)&battle_members)[index]->flags_10 |= 0x400;
                        } else {
                            ((Record * *)&battle_members)[index]->flags_10 |= 0x200;
                        }
                        break;
                    case 0x2C:
                        if ((((Record * *)&battle_members)[index]->flags_10 & 0x800) != 0) {
                            ((Record * *)&battle_members)[index]->flags_10 |= 0x1000;
                        } else {
                            ((Record * *)&battle_members)[index]->flags_10 |= 0x800;
                        }
                        break;
                    case 0x3D:
                    case 0x3E:
                        ((BattleActionObjectAdvanceWork *)TASK_SLOT0(battle_piece_tasks[index]))->value_37 = 1;
                        /* fall through */
                    case 0x25:
                    case 0x26:
                        battle_slot_apply_pending_effect(index, 0);
                        break;
                    default:
                        break;
                    }
                    break;
                }
            }

                battle_slots[index].target = value;
                battle_slots[index].value_06 = timer;
                object->state_19 = 11;
            }
        }
        break;

    case 11:
        slot = index;
        if (battle_slot_readiness_filter(index, 11) != 0) {
            s16 timer;
            EnemyMove *action;

            battle_slot_pick_idle_state(index, 0);
            object->state_19 = 12;
            timer = battle_command_records[index].value;
            if (battle_command_records[index].kind == 12) {
                action = &enemy_moves[timer + 0x24];
            } else {
                action = &enemy_moves[timer];
            }

            switch ((s8)action->effect) { /* retail reads the effect code signed here */
            case 0x3D:
            case 0x3E: {
                    int i;

                    for (i = 4; i < 12; i++) {
                        if (battle_slots[i].target == slot) {
                            battle_slots[i].target = i;
                        }
                        if (battle_slots[i].value_0D == slot) {
                            battle_slots[i].value_0D = i;
                        }
                    }
                    battle_board_restore_footprint(slot);
                    object->flags_18 |= 0x40;
                    ((BattleActionObjectAdvanceObject * *)&battle_piece_tasks)[index] = 0;
                    battle_slot_characters[index] = -2;
                    battle_turn_wait_bits &= ~(1 << slot);
                    break;
            }
            default:
                break;
            }
        }
        break;

    case 12:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            s16 timer = battle_command_records[index].value;
            EnemyMove *action;

            if (battle_command_records[index].kind == 12) {
                action = &enemy_moves[timer + 0x24];
            } else {
                action = &enemy_moves[timer];
            }

            if ((index != value && action->targeting != 2) ||
                ((int (*)(EnemyMove *))battle_resources_ready)(action) == 1) {
                battle_slot_update_low_value_flag(index);
                battle_slot_pick_idle_state(index, 0);
                object->state_19 = 13;
            }
        }
        break;

    case 13:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            work->flags_04 |= 1;
            battle_piece_tasks[index]->callback = battle_piece_task_idle_forward_twin;
            battle_piece_tasks[index]->state = 0;
            if ((s8)battle_current_slot_command_resource_byte_discard() == 0x40) {
                work->flags_04 |= 0x10;
            }
        }
        break;

    default:
        break;
    }
}

/* --- 0x80087844: slot task: an interaction between two slots --- */

/*
 * battle_slot_task_paired_interaction: slot task: an interaction between two slots.
 *
 * Game: runs the optional set-up handshakes, activates, waits for both sides' modes, passes the
 *   mapped status on and cleans up or restores the callbacks.
 * In: the slot's task (state byte +0x19; data at +0x24 with the slot index at +0).
 * Out: none.
 * Side effects: writes the task, its data and the slot records (battle_slots).
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_slot_task_paired_interaction(BattleSlotTaskPairedInteractionObject *object)
{
    s16 index;
    int value;
    s32 slot;
    BattleSlotTaskPairedInteractionWork *work;
    u8 state;

    work = object->work_24;
    index = work->index_00;
    value = battle_command_records[index].target;
    state = object->state_19;

    switch (state) {
    case 0:
        if (value == -1) {
            battle_slot_pick_idle_state(index, 0);
            object->state_19 = 20;
        } else if (work->type_02 == 0x8A || work->type_02 == 0x8B) {
            object->state_19 = 100;
        } else {
            object->state_19 = 1;
        }
        break;

    case 100: {
        s8 mode;
        s8 handshake_value;

        if (work->mode_0C == 1) {
            if (work->value_0D == 1) {
                mode = 1;
                handshake_value = 7;
            } else {
                mode = 7;
                handshake_value = 7;
            }
        } else if (work->value_0D == 1) {
            mode = 1;
            handshake_value = 1;
        } else {
            mode = 7;
            handshake_value = 1;
        }

        battle_piece_try_move_footprint(work, mode, handshake_value, index);
        battle_slot_state_reset_to_4(index);
        object->state_19 = 101;
        break;
    }

    case 101:
        if (battle_slot_readiness_filter(index, 4) != 0) {
            battle_slot_pick_idle_state(index, 0);
            battle_piece_trace_path(work, index);
            object->state_19 = 102;
        }
        break;

    case 102:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            object->state_19 = 1;
        }
        break;

    case 1:
        if (((int (*)(int, int))battle_slot_resolve_command_against_target)(index, (s8)value) != 0) {
            s8 target_value = battle_command_records[value].reaction_09;

            if (target_value != -1) {
                s16 previous;

                target_value = map_value(target_value);
                previous = ((BattleSlotTaskPairedInteractionWork *)TASK_SLOT0(battle_piece_tasks[value]))->value_3C;
                battle_action_dispatch(index, value, 0, target_value);
                ((BattleSlotTaskPairedInteractionWork *)TASK_SLOT0(battle_piece_tasks[value]))->value_3C = previous;
            }
            object->state_19 = 2;
        } else {
            break;
        }
        /* fall through */

    case 2:
        battle_slot_state_change(index, 7);
        battle_slots[index].target = value;
        ((BattleSlotTaskPairedInteractionWork *)TASK_SLOT0(battle_piece_tasks[value]))->flags_04 |= 0x20;
        battle_slots[value].ready = 0;
        ((BattleSlotTaskPairedInteractionWork *)TASK_SLOT0(battle_piece_tasks[value]))->state_50 = 4;
        object->state_19 = 11;
        break;

    case 11:
        if (battle_slot_readiness_filter(index, 7) != 0) {
            lbl_80347348 = 1;
            if (battle_command_records[value].linked_0A != 0) {
                object->state_19 = 14;
                battle_slots[index].ready = 0;
            } else {
                object->state_19 = 15;
                battle_slot_pick_idle_state(index, 0);
            }
        }
        break;

    case 14:
        if (battle_slot_readiness_filter(index, 18) != 0) {
            battle_command_records[value].linked_0A = 0;
            battle_slots[value].flag_0A = 0;
            battle_slot_pick_idle_state(index, 0);
            object->state_19 = 15;
        }
        break;

    case 15:
        if (battle_slot_readiness_filter(index, 22) != 0 &&
            battle_slot_readiness_filter(value, 22) != 0) {
            s8 target_value;

            if ((battle_members[index]->status & 0x2100) != 0) {
                battle_slot_state_change(index, 14);
                battle_slot_characters[index] = -2;
                object->state_19 = 17;
            } else {
                battle_slot_pick_idle_state(index, 0);
                object->state_19 = 16;
            }

            target_value = battle_command_records[value].reaction_09;
            if (target_value != -1) {
                switch (target_value) {
                case 0x46:
                    target_value = 11;
                    break;
                case 0x45:
                    target_value = 9;
                    break;
                case 0x47:
                    target_value = 12;
                    break;
                case 0x48:
                    target_value = 14;
                    break;
                case 0x49:
                    target_value = 26;
                    break;
                case 4:
                    target_value = 3;
                    break;
                case 8:
                    target_value = 7;
                    break;
                }
                battle_effect_apply_to_slot(value, 0, target_value);
            }
        }
        break;

    case 16:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            work->flags_04 |= 1;
            battle_piece_tasks[index]->callback = battle_piece_task_idle_forward_twin;
            battle_piece_tasks[index]->state = 0;
        }
        break;

    case 17: {
        slot = index;

        if (battle_slot_readiness_filter(index, 14) != 0) {
            int i;

            for (i = 4; i < 12; i++) {
                if (battle_slots[i].target == slot) {
                    battle_slots[i].target = i;
                }
                if (battle_slots[i].value_0D == slot) {
                    battle_slots[i].value_0D = i;
                }
            }
            battle_board_restore_footprint(slot);
            object->flags_18 |= 0x40;
            ((BattleSlotTaskPairedInteractionObject * *)&battle_piece_tasks)[index] = 0;
            battle_slot_characters[index] = -2;
            battle_turn_wait_bits &= ~(1 << slot);
        }
        break;
    }

    case 20:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            battle_piece_tasks[index]->callback = battle_piece_task_idle_forward_twin;
            battle_piece_tasks[index]->state = 0;
            work->flags_04 |= 2;
        }
        break;

    default:
        break;
    }
}

/* --- 0x80087F6C: slot task: move a piece across the board --- */

/*
 * battle_piece_task_move: slot task: move a piece across the board.
 *
 * Game: states 0 and 1 find and continue the path (resetting the piece when the search fails) and
 *   commit each step; state 2 on arrival resolves the cell's event and applies its status effect.
 * In: the slot's task (state byte +0x19; data at +0x24 with the slot index at +0).
 * Out: none.
 * Side effects: writes the task, its data and the slot records (battle_slots).
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_piece_task_move(BattlePieceTaskMoveObject *object)
{
    s16 index;
    s32 value;
    s32 source;
    BattlePieceTaskMoveWork *work;
    u8 second;
    s16 previous;
    u8 first;

    work = object->work_24;
    index = work->index_00;
    value = battle_command_records[index].target;
    switch (object->state_19) {
    case 0:
        battle_piece_move_target = -1;
        battle_slots[index].target = value;
        if (value == -1) {
            battle_slot_pick_idle_state(index, 0);
            battle_step_wait_bits |= 0x2000;
            work->timeout_CC = 60;
            object->state_19 = 21;
            break;
        }
        if (work->kind_02 == 0x8A || work->kind_02 == 0x8B) {
            object->state_19 = 200;
            break;
        }
        object->state_19 = 1;
        work->cursor_15 = 0;
        if ((s8)((s32 (*)(BattlePieceTaskMoveWork *))battle_piece_path_walk_and_mark)(work) == 0) {
            object->state_19 = 10;
            break;
        }
        /* fall through */
    case 1:
        battle_piece_path_skip_straight_run(work);
        first = ((u8 *)work)[0x17 + work->cursor_15 * 2];
        second = ((u8 *)work)[0x18 + work->cursor_15 * 2];
        if (battle_board_formation_fits(first, second, work->grid_53, index) == 0) {
            battle_slot_pick_idle_state(index, 0);
            battle_step_wait_bits |= 0x2000;
            work->timeout_CC = 60;
            object->state_19 = 21;
            break;
        }
        battle_piece_try_move_footprint(work, first, second, index);
        battle_slot_state_reset_to_4(index);
        object->state_19 = 2;
        break;
    case 2:
        source = index;
        if (battle_slot_readiness_filter(index, 4) != 0) {
            battle_piece_trace_path(work, index);
            work->cursor_15++;
            if (work->cursor_15 == work->count_14) {
                if (battle_slot_resolve_command_against_target(source, value) != 0) {
                    s8 target_value;
                    target_value = (s8)battle_command_records[value].reaction_09;
                    battle_piece_move_target = target_value;
                    if (target_value != -1) {
                        target_value = map_value(target_value);
                        previous = ((BattlePieceTaskMoveWork *)TASK_SLOT0(battle_piece_tasks[value]))->value_3C;
                        battle_action_dispatch(index, value, 0, target_value);
                        ((BattlePieceTaskMoveWork *)TASK_SLOT0(battle_piece_tasks[value]))->value_3C = previous;
                    }
                    if (battle_command_records[value].result_08 == 2) battle_slot_state_change(index, 6);
                    else battle_slot_state_change(index, 5);
                    ((BattlePieceTaskMoveWork *)TASK_SLOT0(battle_piece_tasks[value]))->flags_04 |= 0x20;
                    battle_slots[value].ready = 0;
                    ((BattlePieceTaskMoveWork *)TASK_SLOT0(battle_piece_tasks[value]))->state_50 = 4;
                    object->state_19 = 11;
                } else object->state_19 = 10;
            } else {
                battle_piece_path_skip_straight_run(work);
                first = ((u8 *)work)[0x17 + work->cursor_15 * 2];
                second = ((u8 *)work)[0x18 + work->cursor_15 * 2];
                if (battle_board_formation_fits(first, second, work->grid_53, source) == 0) {
                    battle_slot_pick_idle_state(index, 0);
                    battle_step_wait_bits |= 0x2000;
                    work->timeout_CC = 60;
                    object->state_19 = 21;
                    break;
                }
                battle_piece_try_move_footprint(work, first, second, index);
                battle_slot_state_reset_to_4(index);
            }
        }
        break;
    case 200:
        if (work->choice_0C == 1) {
            if (work->choice_0D == 1) { first = 1; second = 7; }
            else { first = 7; second = 7; }
        } else {
            if (work->choice_0D == 1) { first = 1; second = 1; }
            else { first = 7; second = 1; }
        }
        battle_piece_try_move_footprint(work, first, second, index);
        battle_slot_state_reset_to_4(index);
        object->state_19 = 201;
        break;
    case 201:
        if (battle_slot_readiness_filter(index, 4) != 0) {
            battle_slot_pick_idle_state(index, 0);
            battle_piece_trace_path(work, index);
            object->state_19 = 202;
        }
        break;
    case 202:
        if (battle_slot_readiness_filter(index, 0) != 0) object->state_19 = 10;
        break;
    case 10:
        if (battle_slot_resolve_command_against_target(index, value) == 0) break;
        {
            s8 target_value;
            target_value = (s8)battle_command_records[value].reaction_09;
            battle_piece_move_target = target_value;
            if (target_value != -1) {
                switch (target_value) {
                case 0x46: target_value = 11; break;
                case 0x45: target_value = 9; break;
                case 0x47: target_value = 12; break;
                case 0x48: target_value = 14; break;
                case 0x49: target_value = 26; break;
                case 4: target_value = 3; break;
                case 8: target_value = 7; break;
                }
                previous = ((BattlePieceTaskMoveWork *)TASK_SLOT0(battle_piece_tasks[value]))->value_3C;
                battle_action_dispatch(index, value, 0, target_value);
                ((BattlePieceTaskMoveWork *)TASK_SLOT0(battle_piece_tasks[value]))->value_3C = previous;
            }
        }
        object->state_19 = 100;
        /* fall through */
    case 100:
        if (battle_command_records[value].result_08 == 2) battle_slot_state_change(index, 6);
        else battle_slot_state_change(index, 5);
        battle_slots[index].target = value;
        ((BattlePieceTaskMoveWork *)TASK_SLOT0(battle_piece_tasks[value]))->flags_04 |= 0x20;
        battle_slots[value].ready = 0;
        ((BattlePieceTaskMoveWork *)TASK_SLOT0(battle_piece_tasks[value]))->state_50 = 4;
        object->state_19 = 11;
        break;
    case 11:
        if (battle_slot_readiness_filter(index, 5) != 0) {
            lbl_80347348 = 1;
            if (battle_command_records[value].linked_0A != 0) {
                object->state_19 = 14;
                battle_slots[index].ready = 0;
            } else {
                object->state_19 = 15;
                battle_slot_pick_idle_state(index, 0);
            }
        }
        break;
    case 14:
        if (battle_slot_readiness_filter(index, 18) != 0) {
            battle_command_records[value].linked_0A = 0;
            battle_slots[value].flag_0A = 0;
            battle_slot_pick_idle_state(index, 0);
            object->state_19 = 15;
            break;
        }
        /* fall through */
    case 15:
        if (battle_slot_readiness_filter(index, 22) == 0 || battle_slot_readiness_filter(value, 22) == 0) break;
        if ((battle_members[index]->status & 0x2100) != 0) {
            battle_slot_state_change(index, 14);
            battle_slot_characters[index] = -2;
            object->state_19 = 17;
        } else {
            battle_slot_pick_idle_state(index, 0);
            object->state_19 = 16;
        }
        {
            s8 target_value;
            target_value = battle_command_records[value].reaction_09;
            if (battle_piece_move_target != target_value) { for (;;) {} }
            if (target_value != -1) {
                target_value = map_value(target_value);
                if (battle_piece_move_target == -1) { for (;;) {} }
                battle_effect_apply_to_slot(value, 0, target_value);
            }
        }
        break;
    case 16:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            work->flags_04 |= 1;
            battle_piece_tasks[index]->callback = battle_piece_task_idle_forward_twin;
            battle_piece_tasks[index]->state = 0;
        }
        break;
    case 17:
        source = index;
        if (battle_slot_readiness_filter(index, 14) != 0) {
            s32 i;
            for (i = 4; i < 12; i++) {
                if (battle_slots[i].target == source) battle_slots[i].target = i;
                if (battle_slots[i].value_0D == source) battle_slots[i].value_0D = i;
            }
            battle_board_restore_footprint(source);
            object->flags_18 |= 0x40;
            ((BattlePieceTaskMoveObject * *)&battle_piece_tasks)[index] = 0;
            battle_slot_characters[index] = -2;
            battle_turn_wait_bits &= ~(1 << source);
        }
        break;
    case 20:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            battle_piece_tasks[index]->callback = battle_piece_task_idle_forward_twin;
            battle_piece_tasks[index]->state = 0;
            work->flags_04 |= 2;
        }
        break;
    case 21:
        if (battle_slot_readiness_filter(index, 0) != 0) object->state_19 = 22;
        break;
    case 22:
        if (work->timeout_CC-- <= 0) {
            battle_piece_tasks[index]->callback = battle_piece_task_idle_forward_twin;
            battle_piece_tasks[index]->state = 0;
            work->flags_04 |= 2;
            battle_step_wait_bits &= ~0x2000;
        }
        break;
    }
}

/* --- 0x80088ABC: the guard command's twin with its own idle callback --- */

/*
 * battle_command_guard_twin: the guard command's twin with its own idle callback.
 *
 * Game: does what battle_command_guard does and installs battle_piece_task_idle_forward_twin.
 * In: as battle_command_guard.
 * Out: none.
 * Side effects: writes the slot records.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_command_guard_twin(SkiesTask *input)
{
    Work *work = ((Work *)TASK_SLOT0(input));
    s16 index = work->index_0;
    battle_members[index]->status |= 1;
    work->flags_4 |= 1;
    battle_piece_tasks[index]->callback = battle_piece_task_idle_forward_twin;
    battle_piece_tasks[index]->state = 0;
}

/* --- 0x80088B14: slot task: try to leave the battle --- */

/*
 * battle_slot_task_flee: slot task: try to leave the battle.
 *
 * Game: requests slot mode 0x0A and rolls for success; on success stores -3 in battle_slot_characters, flags
 *   the member 0x2000 and goes idle; on failure returns to mode 0 and flags the member 1.
 * In: the slot's task (state byte +0x19; data at +0x24 with the slot index at +0).
 * Out: none.
 * Side effects: writes the task, its data and the slot records (battle_slots).
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_slot_task_flee(BattleCommandRunObject* object)
{
    BattleCommandItemsData* work = object->work_24;
    s16 index = work->index_00;

    switch (object->state_19) {
    case 0:
        battle_slot_state_change(index, 0xA);
        if (battle_slot_random_progress_test(index) != 0) {
            object->state_19 = 1;
            battle_slots[index].kind_08 = 1;
        } else {
            battle_slots[index].kind_08 = 0;
            object->state_19 = 2;
        }
        break;

    case 1:
        if (battle_slot_readiness_filter(index, 0xA) != 0) {
            battle_slot_characters[index] = -3;
            battle_members[index]->status |= 0x2000;
            work->flags_04 |= 0x10;
            battle_piece_tasks[index]->callback = battle_piece_task_idle_forward_twin;
            battle_piece_tasks[index]->state = 0;
        }
        break;

    case 2:
        if (battle_slot_readiness_filter(index, 0xA) != 0) {
            object->state_19 = 3;
            battle_slot_pick_idle_state(index, 0);
            battle_members[index]->status |= 1;
        }
        break;

    case 3:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            work->flags_04 |= 1;
            battle_piece_tasks[index]->callback = battle_piece_task_idle_forward_twin;
            battle_piece_tasks[index]->state = 0;
        }
        break;
    }
}

/* --- 0x80088CE8: AI target pick: the forced target, or a random party member without status 0x4000 --- */

static inline int PickAnySlot(void)
{
    int index;
    int count = 0;

    ai_target_candidates[0] = -1;

    for (index = 1; index <= 3; index++) {
        ai_target_candidates[index] = -1;
    }

    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            ai_target_candidates[count] = index;
            count++;
        }
    }

    return ai_target_candidates[game_rand() % count];
}

/*
 * battle_ai_pick_party_forced_or_random: AI target pick: the forced target, or a random party member without status 0x4000.
 *
 * Game: when the slot's command record names a forced target (+4, at most 3) returns it; otherwise
 *   a random eligible party slot; with none eligible marks the command 0x226 and picks any.
 *   Members are the 12 records of battle_members: slots 0 to 3 the party, 4 to 11 the enemies; a
 *   slot counts when it is present and not flagged 0x2100.
 * In: the acting slot (unused by most).
 * Out: the chosen slot.
 * Side effects: draws a random number; writes the scratch list ai_target_candidates.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_pick_party_forced_or_random(int slot)
{
    int index;
    int count = 0;
    int result;

    for (index = 0; index <= 3; index++) {
        ai_target_candidates[index] = -1;
    }

    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            if ((battle_members[index]->status & 0x4000) == 0) {
                ai_target_candidates[count] = index;
                count++;
            }
        }
    }

    if (count != 0) {
        if (battle_command_records[slot].target > 3) {
            result = ai_target_candidates[game_rand() % count];
        } else {
            return battle_command_records[slot].target;
        }
    } else {
        battle_command_records[slot].kind = 0x226;
        result = PickAnySlot();
    }
    return result;
}

/* --- 0x80088E4C: AI script target selector 23 --- */

static inline int BattleAiTargetSelector23PickAnySlot(void)
{
    int index;
    int count = 0;

    for (index = 0; index <= 3; index++) {
        ai_target_candidates[index] = -1;
    }

    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            ai_target_candidates[count] = index;
            count++;
        }
    }

    return ai_target_candidates[game_rand() % count];
}

/* AI script target selector 23 (ai_target_pickers): returns the party slot holding
   character 1 (Aika) when it is able to act. If she cannot act it sets the
   actor's command to 0x226 and returns a random able party slot. */
int battle_ai_target_selector23(int slot)
{
    int index;

    for (index = 0; index < 4; index++) {
        if ((s32)((u8 *)&game_progress)[0x328 + index] == 1) {
            if (battle_slot_is_able((signed char)index) != 0) {
                return index;
            }
            *(s32 *)(((u8 *)&battle_command_records) + slot * 0x20) = 0x226;
            /* count may be 0 here (no able party slot): the modulo divides by
               zero. */
            return BattleAiTargetSelector23PickAnySlot();
        }
    }
    /* "Where is AIKA ?" (stubbed print); falls through returning 4. */
    debug_print_compiled_out(battle_ai_no_target_message);
    return index;
}

/* --- 0x80088F60: AI target pick 22: empty, so the target is the acting slot --- */

/* AI script target selector 22 (ai_target_pickers) with an empty body: the caller
   battle_ai_assign_enemy_command reads r3, which still holds the slot argument, so the target
   is the actor itself. */
/*
 * battle_ai_pick_self_stub: AI target pick 22: empty, so the target is the acting slot.
 *
 * Game: does nothing; the caller reads the slot still in the result register, so the
 *   target is the acting enemy itself.
 * In: the slot.
 * Out: the slot.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_pick_self_stub(int slot) {
    /* Departure from the decomp: its body is empty and it is declared void; retail returns the
     * untouched r3, the slot (porting rules, 0x80088F60). */
    return slot;
}

/* --- 0x80088F64: AI target pick: the party member with the highest magic --- */

/* Fallback: random present party slot. Divides by zero if no party slot
 * is present (see the PORTING notes).
 */
static inline int BattleAiPickPartyHighestMagicPickAnySlot(void)
{
    int index;
    int count = 0;

    for (index = 0; index <= 3; index++) {
        ai_target_candidates[index] = -1;
    }

    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            ai_target_candidates[count] = index;
            count++;
        }
    }

    return ai_target_candidates[game_rand() % count];
}

/* AI target selector (ai_target_pickers[21]): the present party slot without
 * status bit 0x80000 that has the greatest positive s16 at +0x94 (first
 * tie kept); otherwise a random present party slot.
 */
/*
 * battle_ai_pick_party_highest_magic: AI target pick: the party member with the highest magic.
 *
 * Game: takes the highest +0x94 among party slots without status 0x80000; with none, a random
 *   party slot. Members are the 12 records of battle_members: slots 0 to 3 the party, 4 to 11 the
 *   enemies; a slot counts when it is present and not flagged 0x2100.
 * In: the acting slot (unused by most).
 * Out: the chosen slot.
 * Side effects: draws a random number; writes the scratch list ai_target_candidates.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_pick_party_highest_magic(void)
{
    int index;
    int best = -1;
    int bestValue = 0;

    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            u8 *record = ((u8 * *)&battle_members)[index];

            /* Skip slots with status bit 0x80000 in flags_1C (+0x1C). */
            if ((*(int *)(record + 0x1C) & 0x80000) == 0) {
                if (bestValue < *(s16 *)(record + 0x94)) {
                    best = index;
                    bestValue = *(s16 *)(record + 0x94);
                }
            }
        }
    }

    if (best == -1) {
        return BattleAiPickPartyHighestMagicPickAnySlot();
    }

    return best;
}

/* --- 0x80089074: AI target pick: the party member with the highest attack --- */

static inline int random_active(void) {
    int index;
    int count;

    for (index = 0; index <= 3; index++) {
        ai_target_candidates[index] = -1;
    }

    count = 0;
    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able((s8)index) != 0) {
            ai_target_candidates[count] = index;
            count++;
        }
    }

    return ai_target_candidates[game_rand() % count];
}

/*
 * battle_ai_pick_party_highest_attack: AI target pick: the party member with the highest attack.
 *
 * Game: takes the highest +0x82 among party slots without status 0x200; with none, a random party
 *   slot. Members are the 12 records of battle_members: slots 0 to 3 the party, 4 to 11 the
 *   enemies; a slot counts when it is present and not flagged 0x2100.
 * In: the acting slot (unused by most).
 * Out: the chosen slot.
 * Side effects: draws a random number; writes the scratch list ai_target_candidates.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_pick_party_highest_attack(void)
{
    int index;
    int selected = -1;
    int greatest = 0;
    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able((s8)index) != 0) {
            SkiesBattleMember *record = battle_members[index];
            if (!(record->status & 0x200) && greatest < record->stats[1]) {
                selected = index;
                greatest = record->stats[1];
            }
        }
    }
    if (selected == -1) return random_active();
    return selected;
}

/* --- 0x80089184: AI target pick: a random party member without status bit 0x80 --- */

/* Fallback: random present party slot. Divides by zero if no party slot
 * is present (see the PORTING notes).
 */

/* AI target selector (ai_target_pickers[19]): a random present party slot
 * (0-3) whose status flags lack 0x80; if none, any present party slot.
 */
/*
 * battle_ai_pick_party_without_status_80: AI target pick: a random party member without status bit 0x80.
 *
 * Game: collects the party slots whose status word (+0x1C) lacks 0x80 and picks one at random;
 *   with none, picks among all party slots. Members are the 12 records of battle_members: slots 0
 *   to 3 the party, 4 to 11 the enemies; a slot counts when it is present and not flagged 0x2100.
 * In: the acting slot (unused by most).
 * Out: the chosen slot.
 * Side effects: draws a random number; writes the scratch list ai_target_candidates.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_pick_party_without_status_80(void)
{
    int index;
    int count = 0;

    for (index = 0; index <= 3; index++) {
        ai_target_candidates[index] = -1;
    }

    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            if ((*(int *)(((u8 * *)&battle_members)[index] + 0x1C) & 0x80) == 0) {
                ai_target_candidates[count] = index;
                count++;
            }
        }
    }

    if (count != 0) {
        return ai_target_candidates[game_rand() % count];
    }

    return PickAnySlot();
}

/* --- 0x800892AC: AI target pick: a random party member without status bit 0x1000 --- */

/* Fallback: random present party slot. Divides by zero if no party slot
 * is present (see the PORTING notes).
 */

/* AI target selector (ai_target_pickers[18]): a random present party slot
 * (0-3) whose status flags lack 0x1000; if none, any present party slot.
 */
/*
 * battle_ai_pick_party_without_status_1000: AI target pick: a random party member without status bit 0x1000.
 *
 * Game: collects the party slots whose status word (+0x1C) lacks 0x1000 and picks one at random;
 *   with none, picks among all party slots. Members are the 12 records of battle_members: slots 0
 *   to 3 the party, 4 to 11 the enemies; a slot counts when it is present and not flagged 0x2100.
 * In: the acting slot (unused by most).
 * Out: the chosen slot.
 * Side effects: draws a random number; writes the scratch list ai_target_candidates.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_pick_party_without_status_1000(void)
{
    int index;
    int count = 0;

    for (index = 0; index <= 3; index++) {
        ai_target_candidates[index] = -1;
    }

    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            if ((*(int *)(((u8 * *)&battle_members)[index] + 0x1C) & 0x1000) == 0) {
                ai_target_candidates[count] = index;
                count++;
            }
        }
    }

    if (count != 0) {
        return ai_target_candidates[game_rand() % count];
    }

    return PickAnySlot();
}

/* --- 0x800893D4: AI target pick: a random party member without status bit 0x80000 --- */

/* Fallback: random present party slot. Divides by zero if no party slot
 * is present (see the PORTING notes).
 */

/* AI target selector (ai_target_pickers[17]): a random present party slot
 * (0-3) whose status flags lack 0x80000; if none, any present party slot.
 */
/*
 * battle_ai_pick_party_without_status_80000: AI target pick: a random party member without status bit 0x80000.
 *
 * Game: collects the party slots whose status word (+0x1C) lacks 0x80000 and picks one at random;
 *   with none, picks among all party slots. Members are the 12 records of battle_members: slots 0
 *   to 3 the party, 4 to 11 the enemies; a slot counts when it is present and not flagged 0x2100.
 * In: the acting slot (unused by most).
 * Out: the chosen slot.
 * Side effects: draws a random number; writes the scratch list ai_target_candidates.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_pick_party_without_status_80000(void)
{
    int index;
    int count = 0;

    for (index = 0; index <= 3; index++) {
        ai_target_candidates[index] = -1;
    }

    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            if ((*(int *)(((u8 * *)&battle_members)[index] + 0x1C) & 0x80000) == 0) {
                ai_target_candidates[count] = index;
                count++;
            }
        }
    }

    if (count != 0) {
        return ai_target_candidates[game_rand() % count];
    }

    return PickAnySlot();
}

/* --- 0x800894FC: AI target pick: a random party member without status bit 0x400 --- */

/* Fallback: random present party slot. Divides by zero if no party slot
 * is present (see the PORTING notes).
 */

/* AI target selector (ai_target_pickers[16]): a random present party slot
 * (0-3) whose status flags lack 0x400; if none, any present party slot.
 */
/*
 * battle_ai_pick_party_without_status_400: AI target pick: a random party member without status bit 0x400.
 *
 * Game: collects the party slots whose status word (+0x1C) lacks 0x400 and picks one at random;
 *   with none, picks among all party slots. Members are the 12 records of battle_members: slots 0
 *   to 3 the party, 4 to 11 the enemies; a slot counts when it is present and not flagged 0x2100.
 * In: the acting slot (unused by most).
 * Out: the chosen slot.
 * Side effects: draws a random number; writes the scratch list ai_target_candidates.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_pick_party_without_status_400(void)
{
    int index;
    int count = 0;

    for (index = 0; index <= 3; index++) {
        ai_target_candidates[index] = -1;
    }

    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            if ((*(int *)(((u8 * *)&battle_members)[index] + 0x1C) & 0x400) == 0) {
                ai_target_candidates[count] = index;
                count++;
            }
        }
    }

    if (count != 0) {
        return ai_target_candidates[game_rand() % count];
    }

    return PickAnySlot();
}

/* --- 0x80089624: AI target pick: a random party member without status bit 0x200 --- */

/* Fallback: random present party slot. Divides by zero if no party slot
 * is present (see the PORTING notes).
 */

/* AI target selector (ai_target_pickers[15]): a random present party slot
 * (0-3) whose status flags lack 0x200; if none, any present party slot.
 */
/*
 * battle_ai_pick_party_without_status_200: AI target pick: a random party member without status bit 0x200.
 *
 * Game: collects the party slots whose status word (+0x1C) lacks 0x200 and picks one at random;
 *   with none, picks among all party slots. Members are the 12 records of battle_members: slots 0
 *   to 3 the party, 4 to 11 the enemies; a slot counts when it is present and not flagged 0x2100.
 * In: the acting slot (unused by most).
 * Out: the chosen slot.
 * Side effects: draws a random number; writes the scratch list ai_target_candidates.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_pick_party_without_status_200(void)
{
    int index;
    int count = 0;

    for (index = 0; index <= 3; index++) {
        ai_target_candidates[index] = -1;
    }

    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            if ((*(int *)(((u8 * *)&battle_members)[index] + 0x1C) & 0x200) == 0) {
                ai_target_candidates[count] = index;
                count++;
            }
        }
    }

    if (count != 0) {
        return ai_target_candidates[game_rand() % count];
    }

    return PickAnySlot();
}

/* --- 0x8008974C: AI target pick: a random party member without status bit 0x800 --- */

/* Fallback: random present party slot. Divides by zero if no party slot
 * is present (see the PORTING notes).
 */

/* AI target selector (ai_target_pickers[14]): a random present party slot
 * (0-3) whose status flags lack 0x800; if none, any present party slot.
 */
/*
 * battle_ai_pick_party_without_status_800: AI target pick: a random party member without status bit 0x800.
 *
 * Game: collects the party slots whose status word (+0x1C) lacks 0x800 and picks one at random;
 *   with none, picks among all party slots. Members are the 12 records of battle_members: slots 0
 *   to 3 the party, 4 to 11 the enemies; a slot counts when it is present and not flagged 0x2100.
 * In: the acting slot (unused by most).
 * Out: the chosen slot.
 * Side effects: draws a random number; writes the scratch list ai_target_candidates.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_pick_party_without_status_800(void)
{
    int index;
    int count = 0;

    for (index = 0; index <= 3; index++) {
        ai_target_candidates[index] = -1;
    }

    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            if ((*(int *)(((u8 * *)&battle_members)[index] + 0x1C) & 0x800) == 0) {
                ai_target_candidates[count] = index;
                count++;
            }
        }
    }

    if (count != 0) {
        return ai_target_candidates[game_rand() % count];
    }

    return PickAnySlot();
}

/* --- 0x80089874: AI target pick: a random party member without status bit 0x4000 --- */

/* Fallback: random present party slot. Divides by zero if no party slot
 * is present (see the PORTING notes).
 */

/* AI target selector (ai_target_pickers[13]): a random present party slot
 * (0-3) whose status flags lack 0x4000; if none, any present party slot.
 */
/*
 * battle_ai_pick_party_without_status_4000: AI target pick: a random party member without status bit 0x4000.
 *
 * Game: collects the party slots whose status word (+0x1C) lacks 0x4000 and picks one at random;
 *   with none, picks among all party slots. Members are the 12 records of battle_members: slots 0
 *   to 3 the party, 4 to 11 the enemies; a slot counts when it is present and not flagged 0x2100.
 * In: the acting slot (unused by most).
 * Out: the chosen slot.
 * Side effects: draws a random number; writes the scratch list ai_target_candidates.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_pick_party_without_status_4000(void)
{
    int index;
    int count = 0;

    for (index = 0; index <= 3; index++) {
        ai_target_candidates[index] = -1;
    }

    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            if ((*(int *)(((u8 * *)&battle_members)[index] + 0x1C) & 0x4000) == 0) {
                ai_target_candidates[count] = index;
                count++;
            }
        }
    }

    if (count != 0) {
        return ai_target_candidates[game_rand() % count];
    }

    return PickAnySlot();
}

/* --- 0x8008999C: pick a target from either side --- */

/*
 * battle_ai_pick_target_either_side: pick a target from either side.
 *
 * Game: returns battle_board_pick_first_candidate(slot, 3).
 * In: the slot.
 * Out: the target.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_pick_target_either_side(int index) {
    return battle_board_pick_first_candidate(index, 3);
}

/* --- 0x800899C0: AI target pick: a random enemy without flag bits 3 and 4 --- */

/*
 * battle_ai_pick_enemy_without_flags: AI target pick: a random enemy without flag bits 3 and 4.
 *
 * Game: collects enemy slots whose +0x0E flags lack bits 3 and 4; with none, a random enemy.
 *   Members are the 12 records of battle_members: slots 0 to 3 the party, 4 to 11 the enemies; a
 *   slot counts when it is present and not flagged 0x2100.
 * In: the acting slot (unused by most).
 * Out: the chosen slot.
 * Side effects: draws a random number; writes the scratch list ai_target_candidates.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_pick_enemy_without_flags(int fallback)
{
    int index;
    int count = 0;

    for (index = 0; index <= 7; index++) {
        ai_target_candidates[index] = -1;
    }

    for (index = 4; index <= 0xB; index++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            short flags = *(short *)(((u8 * *)&battle_members)[index] + 0xE);

            if (((flags >> 3) & 1) == 0 && (flags & 0x10) == 0) {
                ai_target_candidates[count] = index;
                count++;
            }
        }
    }

    if (count != 0) {
        return ai_target_candidates[game_rand() % count];
    }

    return ((int (*)(int))battle_ai_pick_enemy_random)(fallback);
}

/* --- 0x80089AA0: AI target pick: the enemy with the highest Quick --- */

/*
 * battle_ai_pick_enemy_highest_quick: AI target pick: the enemy with the highest Quick.
 *
 * Game: takes the highest +0x88 among enemy slots, at random among ties. Members are the 12
 *   records of battle_members: slots 0 to 3 the party, 4 to 11 the enemies; a slot counts when it
 *   is present and not flagged 0x2100.
 * In: the acting slot (unused by most).
 * Out: the chosen slot.
 * Side effects: draws a random number; writes the scratch list ai_target_candidates.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_pick_enemy_highest_quick(void)
{
    int index;
    int count;
    int greatest = 0;

    {
        int *choices = ai_target_candidates;

        for (index = 0; index <= 7; index++) {
            *choices = -1;
            choices++;
        }
    }

    for (index = 4; index <= 0xB; index++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            short value = battle_members[index]->stats[4];

            if (greatest < value) {
                greatest = value;
            }
        }
    }

    count = 0;
    for (index = 4; index <= 0xB; index++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            short value = battle_members[index]->stats[4];

            if (greatest == value) {
                ai_target_candidates[count] = index;
                count++;
            }
        }
    }

    return ai_target_candidates[game_rand() % count];
}

/* --- 0x80089BA4: AI target pick: the enemy with the highest magic defence --- */

/*
 * battle_ai_pick_enemy_highest_magic_defence: AI target pick: the enemy with the highest magic defence.
 *
 * Game: takes the highest +0x96 among enemy slots, at random among ties. Members are the 12
 *   records of battle_members: slots 0 to 3 the party, 4 to 11 the enemies; a slot counts when it
 *   is present and not flagged 0x2100.
 * In: the acting slot (unused by most).
 * Out: the chosen slot.
 * Side effects: draws a random number; writes the scratch list ai_target_candidates.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_pick_enemy_highest_magic_defence(void)
{
    int index;
    int count;
    int greatest = 0;

    {
        int *choices = ai_target_candidates;

        for (index = 0; index <= 7; index++) {
            *choices = -1;
            choices++;
        }
    }

    for (index = 4; index <= 0xB; index++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            short value = battle_members[index]->extras[1];

            if (greatest < value) {
                greatest = value;
            }
        }
    }

    count = 0;
    for (index = 4; index <= 0xB; index++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            short value = battle_members[index]->extras[1];

            if (greatest == value) {
                ai_target_candidates[count] = index;
                count++;
            }
        }
    }

    return ai_target_candidates[game_rand() % count];
}

/* --- 0x80089CA8: AI target pick: the enemy with the highest magic --- */

/*
 * battle_ai_pick_enemy_highest_magic: AI target pick: the enemy with the highest magic.
 *
 * Game: takes the highest +0x94 among enemy slots, at random among ties. Members are the 12
 *   records of battle_members: slots 0 to 3 the party, 4 to 11 the enemies; a slot counts when it
 *   is present and not flagged 0x2100.
 * In: the acting slot (unused by most).
 * Out: the chosen slot.
 * Side effects: draws a random number; writes the scratch list ai_target_candidates.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_pick_enemy_highest_magic(void)
{
    int index;
    int count;
    int greatest = 0;

    {
        int *choices = ai_target_candidates;

        for (index = 0; index <= 7; index++) {
            *choices = -1;
            choices++;
        }
    }

    for (index = 4; index <= 0xB; index++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            short value = battle_members[index]->extras[0];

            if (greatest < value) {
                greatest = value;
            }
        }
    }

    count = 0;
    for (index = 4; index <= 0xB; index++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            short value = battle_members[index]->extras[0];

            if (greatest == value) {
                ai_target_candidates[count] = index;
                count++;
            }
        }
    }

    return ai_target_candidates[game_rand() % count];
}

/* --- 0x80089DAC: AI target pick: the enemy with the least HP --- */

/*
 * battle_ai_pick_enemy_lowest_hp: AI target pick: the enemy with the least HP.
 *
 * Game: takes the lowest +0x14 among enemy slots. Members are the 12 records of battle_members:
 *   slots 0 to 3 the party, 4 to 11 the enemies; a slot counts when it is present and not flagged
 *   0x2100.
 * In: the acting slot (unused by most).
 * Out: the chosen slot.
 * Side effects: draws a random number; writes the scratch list ai_target_candidates.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_pick_enemy_lowest_hp(void)
{
    u8 **records;
    int index;
    int selected;
    int least = 99999;

    records = &((u8 * *)&battle_members)[4];
    for (index = 4; index <= 0xB; index++, records++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            int value = *(int *)(*records + 0x14);

            if (least > value) {
                selected = index;
                least = value;
            }
        }
    }

    return selected;
}

/* --- 0x80089E3C: AI target pick: the enemy with the most HP --- */

/*
 * battle_ai_pick_enemy_highest_hp: AI target pick: the enemy with the most HP.
 *
 * Game: takes the highest +0x14 among enemy slots. Members are the 12 records of battle_members:
 *   slots 0 to 3 the party, 4 to 11 the enemies; a slot counts when it is present and not flagged
 *   0x2100.
 * In: the acting slot (unused by most).
 * Out: the chosen slot.
 * Side effects: draws a random number; writes the scratch list ai_target_candidates.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_pick_enemy_highest_hp(void)
{
    u8 **records = &((u8 * *)&battle_members)[4];
    int index;
    int selected;
    int greatest = 0;

    for (index = 4; index <= 0xB; index++, records++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            int value = *(int *)(*records + 0x14);

            if (greatest < value) {
                selected = index;
                greatest = value;
            }
        }
    }

    return selected;
}

/* --- 0x80089EC8: AI target pick: a random enemy --- */

/*
 * battle_ai_pick_enemy_random: AI target pick: a random enemy.
 *
 * Game: picks among the enemy slots. Members are the 12 records of battle_members: slots 0 to 3 the
 *   party, 4 to 11 the enemies; a slot counts when it is present and not flagged 0x2100.
 * In: the acting slot (unused by most).
 * Out: the chosen slot.
 * Side effects: draws a random number; writes the scratch list ai_target_candidates.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_pick_enemy_random(void) {
    int index;
    int count;

    for (index = 0; index <= 7; index++) {
        ai_target_candidates[index] = -1;
    }

    count = 0;
    for (index = 4; index <= 0xB; index++) {
        if (battle_slot_is_able((s8)index) != 0) {
            ai_target_candidates[count] = index;
            count++;
        }
    }

    return ai_target_candidates[game_rand() % count];
}

/* --- 0x80089F78: AI target pick: the party member with the least HP --- */

/*
 * battle_ai_pick_party_lowest_hp: AI target pick: the party member with the least HP.
 *
 * Game: takes the lowest +0x14 among party slots. Members are the 12 records of battle_members:
 *   slots 0 to 3 the party, 4 to 11 the enemies; a slot counts when it is present and not flagged
 *   0x2100.
 * In: the acting slot (unused by most).
 * Out: the chosen slot.
 * Side effects: draws a random number; writes the scratch list ai_target_candidates.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_pick_party_lowest_hp(void)
{
    int index;
    int selected;
    int least = 99999;

    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            int value = *(int *)(((u8 * *)&battle_members)[index] + 0x14);

            if (least > value) {
                selected = index;
                least = value;
            }
        }
    }

    return selected;
}

/* --- 0x8008A004: AI target pick: the party member with the most HP --- */

/*
 * battle_ai_pick_party_highest_hp: AI target pick: the party member with the most HP.
 *
 * Game: takes the highest +0x14 among party slots. Members are the 12 records of battle_members:
 *   slots 0 to 3 the party, 4 to 11 the enemies; a slot counts when it is present and not flagged
 *   0x2100.
 * In: the acting slot (unused by most).
 * Out: the chosen slot.
 * Side effects: draws a random number; writes the scratch list ai_target_candidates.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_pick_party_highest_hp(void)
{
    int index;
    int selected;
    int greatest = 0;

    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            int value = *(int *)(((u8 * *)&battle_members)[index] + 0x14);

            if (greatest < value) {
                selected = index;
                greatest = value;
            }
        }
    }

    return selected;
}

/* --- 0x8008A08C: AI target pick: a random party member --- */

/*
 * battle_ai_pick_party_random: AI target pick: a random party member.
 *
 * Game: picks among the party slots. Members are the 12 records of battle_members: slots 0 to 3 the
 *   party, 4 to 11 the enemies; a slot counts when it is present and not flagged 0x2100.
 * In: the acting slot (unused by most).
 * Out: the chosen slot.
 * Side effects: draws a random number; writes the scratch list ai_target_candidates.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_pick_party_random(void) {
    int index;
    int count;

    for (index = 0; index <= 3; index++) {
        ai_target_candidates[index] = -1;
    }

    count = 0;
    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able((s8)index) != 0) {
            ai_target_candidates[count] = index;
            count++;
        }
    }

    return ai_target_candidates[game_rand() % count];
}

/* --- 0x8008A12C: pick a target on the party side --- */

/*
 * battle_ai_pick_target_party_side: pick a target on the party side.
 *
 * Game: returns battle_board_pick_first_candidate(slot, 1).
 * In: the slot.
 * Out: the target.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_pick_target_party_side(int index) {
    return battle_board_pick_first_candidate(index, 1);
}

/* --- 0x8008A150: AI target selector --- */

/*
 * battle_ai_target_selector: AI target pick 0, the default.
 *
 * Game: rebuilds the slot's candidate list on the party side (battle_board_pick_last_candidate
 *   with flags 1) and returns its last entry. Entry 0 of the target table ai_target_pickers, which
 *   battle_ai_assign_enemy_command calls with the slot.
 * In: the slot.
 * Out: the target slot, or -1 (the caller then targets the slot itself).
 * Side effects: those of battle_board_pick_last_candidate.
 * Confirmed: read from the decompiled source and the code; not traced in a run.
 *
 * Departure from the decomp: the decomp declares it void. Retail leaves
 * battle_board_pick_last_candidate's result in r3 for the table caller, so the port returns it
 * (porting rules, 0x8008A150).
 */
int battle_ai_target_selector(int slot) {
    return battle_board_pick_last_candidate(slot, 1);
}

/* --- 0x8008A174: choose or keep an enemy slot's target --- */

/*
 * battle_enemy_slot_choose_target: choose or keep an enemy slot's target.
 *
 * Game: a member flagged 0x800 gets a target from either side; otherwise keeps its cached target
 *   while it is in range and valid, else picks a party target; stores -1 when none.
 * In: the slot.
 * Out: 2 with a target, 0 without.
 * Side effects: writes the slot records.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_enemy_slot_choose_target(int index) {
    int result;
    int value;

    if ((battle_members[index]->status & 0x800) != 0) {
        result = battle_board_pick_first_valid_candidate(index, 3);
        if (result == -1) {
            battle_command_records[index].target = result;
            return 0;
        }

        battle_command_records[index].target = result;
        return 2;
    }

    value = battle_command_records[index].target;
    if (value != -1 && value <= 3 && battle_piece_validate_candidate(index, value) != 0) {
        battle_command_records[index].target = value;
        return 2;
    }

    result = battle_board_pick_first_valid_candidate(index, 1);
    if (result == -1) {
        battle_command_records[index].target = -1;
        return 0;
    }

    battle_command_records[index].target = result;
    return 2;
}

/* --- 0x8008A280: set an enemy slot's target to suit its command --- */

/*
 * battle_enemy_slot_target_for_command: set an enemy slot's target to suit its command.
 *
 * Game: by the command's targeting code keeps or picks an enemy-side ally or a party target; flag
 *   0x800 picks from either side; a failed own-side pick falls back to the slot itself.
 * In: the slot.
 * Out: 1 for a kept or default target, 2 for a new one.
 * Side effects: writes the slot records.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_enemy_slot_target_for_command(int index)
{
    s8 value;
    int result;

    value = battle_command_records[index].target;
    if ((battle_members[index]->status & 0x800) != 0) {
        value = (s8)battle_board_pick_first_candidate(index, 3);
        if (value == -1) {
            for (;;) {
                debug_print_compiled_out(battle_enemy_target_error);
            }
        }

        battle_command_records[index].target = value;
        return 2;
    }

    result = (u8)battle_move_targeting_code(index);
    if (result == 3 || (result >= 0x20 && result < 0x40)) {
        if (value != -1 && value > 3 && battle_slot_is_able(value) != 0) {
            return 1;
        }

        value = (s8)battle_board_pick_first_candidate(index, 2);
        if (value == -1) {
            battle_command_records[index].target = (s8)index;
            return 2;
        }

        battle_command_records[index].target = value;
        return 2;
    }

    if (result == 1 || (result >= 0x60 && result < 0xC8)) {
        if (value != -1 && value <= 3 && battle_slot_is_able(value) != 0) {
            battle_command_records[index].target = value;
            return 1;
        }

        value = (s8)battle_board_pick_first_candidate(index, 1);
        if (value == -1) {
            for (;;) {
                debug_print_compiled_out(battle_enemy_target_error2);
            }
        }

        battle_command_records[index].target = value;
        return 2;
    }

    return 1;
}

/* --- 0x8008A424: assign an enemy's command from its AI program --- */

/*
 * Departure from the decomp: the battle member keeps its retail 0x114-byte layout, so its config
 * slot at +0x110 holds a guest address (guest.h) instead of a pointer, which on the
 * host would grow the member past its allocation (decision 0010); the config is
 * read through HOST(), in host byte order (battle_data.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * A member with flag 0x800 takes command 0x226 (handler 12). Otherwise it walks the
 * 6-byte {kind, index, next} steps at its config's +0x8A: kind 0 tests condition
 * ai_tests[index] and jumps to step next - 1 or falls through, kind 1 assigns
 * command index with handler next, anything else loops on the error report. The
 * command is then mapped to the slot's action kind and value.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 *
 * The port's addition (decision 0023, docs/enemy-scripts.md): with --scripts, an enemy
 * whose program has a Lua script decides through it (skies_enemy_script_decide), which
 * asks the same tests of ai_tests in the same order and answers with the command
 * and the picker the step loop would have found; the loop runs for every other enemy.
 * With --check-scripts the Lua runs in the loop's shadow and skies_enemy_script_disc_chose
 * compares the two at the choice. Without either option nothing changes.
 */

/* skies: --scripts and --check-scripts (src/features/scripting/enemy_hook.c) */
extern int skies_enemy_script_decide(s32 slot, void *member, s16 *command, s16 *picker);
extern void skies_enemy_script_disc_chose(s32 slot, void *member, s32 command, s32 next);
/* Port addition: the scripts' own pickers, numbered from SKIES_ENEMY_PICK_WITH_STATUS (enemy_api.h) on. */
extern int skies_enemy_script_pick(int picker);

static inline s16 battle_ai_assign_enemy_command_assign(s32 slot, s32 command, int handler_wide)
{
    u8 handler = (u8)handler_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 target;
    u8 selected;

    battle_command_records[slot].kind = command;
    battle_command_records[slot].handler_05 = handler;
    selected = battle_command_records[slot].handler_05;
    if (selected == 0xFF) {
        target = slot;
    } else {
        target = selected >= 64 ? skies_enemy_script_pick(selected) : ai_target_pickers[selected](slot);
        if (target == -1) {
            target = slot;
        }
    }
    battle_command_records[slot].target = target;
    return battle_command_records[slot].kind;
}

s32 battle_ai_assign_enemy_command(s32 slot)
{
    SkiesBattleMember *actor;
    BattleAiAssignEnemyCommandScript *script;
    BattleAiAssignEnemyCommandStep *step;
    s32 position;
    s16 command;
    s16 flags;
    s16 kind;
    s16 index;
    s16 next;

    actor = battle_members[slot];
    if (actor->status & 0x800) {
        command = battle_ai_assign_enemy_command_assign(slot, 0x226, 0x0C);
    } else if (skies_enemy_script_decide(slot, actor, &index, &next)) {
        /* skies: --scripts, the enemy's Lua script chose (src/features/scripting/enemy_hook.c) */
        command = battle_ai_assign_enemy_command_assign(slot, index, next);
    } else {
        script = (BattleAiAssignEnemyCommandScript *)HOST(actor->config);
        position = 0;
        step = &script->steps_8A[0];
        for (;;) {
            kind = step->kind_00;
            index = step->index_02;
            next = step->next_04;
            switch (kind) {
            case 0:
                if (ai_tests[index](slot, actor) != 0) {
                    position = next - 1;
                } else {
                    position = position + 1;
                }
                step = &script->steps_8A[position];
                continue;
            case 1:
                /* skies: --check-scripts compares the Lua's choice with this one (enemy_hook.c) */
                skies_enemy_script_disc_chose(slot, actor, index, next);
                command = battle_ai_assign_enemy_command_assign(slot, index, next);
                break;
            default:
                for (;;) {
                    debug_print_compiled_out(battle_enemy_command_kind_error);
                }
            }
            break;
        }
    }
    switch (command) {
    case 0x226:
        battle_command_records[slot].kind = 3;
        flags = actor->flags;
        if (!((flags & 0x20) && (flags & 0x80))) {
            if (flags & 0x80) {
                if ((s32)((u32 (*)(void))game_rand)() % 10 > 3 && (actor->flags & 0x40)) {
                    battle_command_records[slot].value = 0;
                    break;
                }
            } else {
                battle_command_records[slot].value = 0;
                break;
            }
        }
        battle_command_records[slot].value = 1;
        break;
    case 0x227:
        battle_command_records[slot].kind = 4;
        break;
    case 0x228:
        battle_command_records[slot].kind = 6;
        break;
    default:
        if (command >= 0x1F4) {
            battle_command_records[slot].kind = 1;
            battle_command_records[slot].value = command - 0x1F4;
        } else {
            battle_command_records[slot].kind = 0x0C;
            battle_command_records[slot].value = command;
        }
        break;
    }
    return battle_command_records[slot].kind;
}

/* --- 0x8008A738: whether an enemy slot is free for a summon --- */

/*
 * Departure from the decomp: the battle member keeps its retail 0x114-byte layout, so its config slot
 * at +0x110 holds a guest address (guest.h) instead of a pointer, which on the host
 * would grow the member past its allocation (decision 0010); the config is read
 * through HOST(), in host byte order (battle_data.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Scans enemy slots 4..11 while the summed cost (config +0x56 of each slot with an
 * object) is at most 3000: returns 1 at the first empty slot, 0 past the limit or
 * when every slot is taken. Fork: in a story battle whose row a mod wrote with
 * summons_fill_fallen = true, the slot of an enemy that fell is free too
 * (battle_enemy_slot_fallen), as battle_summon_enemy fills it.
 */

int battle_enemy_slot_fallen(int slot) {
    return battle_setup.event != -1 && skies_enemy_event_summons_fill_fallen(battle_setup.event) &&
           battle_members[slot] != 0 && ((SkiesTask * *)&battle_piece_tasks)[slot] == 0 &&
           battle_slot_characters[slot] == -2;
}

int battle_enemy_slot_free_for_summon(void) {
    int index;
    SkiesBattleMember *record;
    s16 total = 0;

    for (index = 4; index < 12; index++) {
        if ((s16)total <= 3000) {
            record = battle_members[index];
            if (record == 0 || battle_enemy_slot_fallen(index)) {
                return 1;
            }

            if (((void * *)&battle_piece_tasks)[index] != 0) {
                total = total + ((BattleEnemySlotFreeForSummonState *)HOST(record->config))->value_56;
            }
        } else {
            break;
        }
    }

    return 0;
}

/* --- 0x8008A880: AI condition: take the actor's Target Search bit (+0x10 bit 0x20000) --- */

/*
 * battle_ai_take_pending_20000: AI condition: take the actor's pending bit 0x20000.
 *
 * Game: Has used Target Search, move 301 (Gunnerm's), this round (bit 0x20000); answers it once,
 *   clearing it: the script's `self.take_target_searched()`. Set by battle_action_object_advance
 *   (an enemy's spell or move), battle_command_magic_and_smove (the party's Magic) and
 *   battle_effect_damage_member (a hit); battle_round_begin clears bits 0x2E103 each round and
 *   keeps the others for the battle.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: clears the bit.
 * Confirmed: the setters read from the code; on the Mac (2026-11-18, watches on the member words in
 *   two battles) bits 0x1, 0x2, 0x10, 0x40, 0x4000 and 0x8000 were seen set as described and the
 *   round reset seen clearing 0x1, 0x4000 and 0x8000 and keeping 0x40; the other bits are read from
 *   the code only
 */
int battle_ai_take_pending_20000(int index) {
    SkiesBattleMember* record = battle_members[index];
    u32 flags = record->round_flags;

    if (flags & 0x20000) {
        record->round_flags = flags & ~0x20000u;
        return 1;
    }

    return 0;
}

/* --- 0x8008A8B4: AI condition: take the actor's charged-this-round bit (+0x10 bit 0x100) --- */

/*
 * battle_ai_take_pending_100: AI condition: take the actor's pending bit 0x100.
 *
 * Game: Has used a charging move this round (Charge, Gather Strength, Focus, Tremble, Digest,
 *   Legendary Charge: moves 13, 20, 37, 47, 63, 286; bit 0x100), for a boss that acts again in the
 *   round; answers it once, clearing it: the script's `self.take_charged()`. Set by
 *   battle_action_object_advance (an enemy's spell or move), battle_command_magic_and_smove (the
 *   party's Magic) and battle_effect_damage_member (a hit); battle_round_begin clears bits 0x2E103
 *   each round and keeps the others for the battle.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: clears the bit.
 * Confirmed: the setters read from the code; on the Mac (2026-11-18, watches on the member words in
 *   two battles) bits 0x1, 0x2, 0x10, 0x40, 0x4000 and 0x8000 were seen set as described and the
 *   round reset seen clearing 0x1, 0x4000 and 0x8000 and keeping 0x40; the other bits are read from
 *   the code only
 */
int battle_ai_take_pending_100(int index) {
    SkiesBattleMember *record = battle_members[index];
    u32 flags = record->round_flags;

    if (flags & 0x100) {
        record->round_flags = flags & ~0x100u;
        return 1;
    }

    return 0;
}

/* --- 0x8008A8E8: AI condition: exactly three enemies are present --- */

/*
 * battle_ai_enemies_number_three: AI condition: exactly three enemies are present.
 *
 * Game: counts slots 4 to 11. An entry of the condition table ai_tests, called with the slot
 *   and its member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_enemies_number_three(void) {
    int index;
    int count = 0;

    for (index = 4; index <= 11; index++) {
        if (battle_slot_is_able(index) != 0) {
            count++;
        }
    }

    return !(3 - count);
}

/* --- 0x8008A948: AI condition: all four party members are present --- */

/*
 * battle_ai_party_numbers_four: AI condition: all four party members are present.
 *
 * Game: counts slots 0 to 3. An entry of the condition table ai_tests, called with the slot
 *   and its member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_party_numbers_four(void) {
    int index;
    int count = 0;

    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able(index) != 0) {
            count++;
        }
    }

    return !(4 - count);
}

/* --- 0x8008A9A8: AI condition: exactly three party members are present --- */

/*
 * battle_ai_party_numbers_three: AI condition: exactly three party members are present.
 *
 * Game: counts slots 0 to 3. An entry of the condition table ai_tests, called with the slot
 *   and its member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_party_numbers_three(void) {
    int index;
    int count = 0;

    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able(index) != 0) {
            count++;
        }
    }

    return !(3 - count);
}

/* --- 0x8008AA08: AI condition: exactly two party members are present --- */

/*
 * battle_ai_party_numbers_two: AI condition: exactly two party members are present.
 *
 * Game: counts slots 0 to 3. An entry of the condition table ai_tests, called with the slot
 *   and its member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_party_numbers_two(void) {
    int index;
    int count = 0;

    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able(index) != 0) {
            count++;
        }
    }

    return !(2 - count);
}

/* --- 0x8008AA68: AI condition: exactly one party member is present --- */

/*
 * battle_ai_party_numbers_one: AI condition: exactly one party member is present.
 *
 * Game: counts slots 0 to 3. An entry of the condition table ai_tests, called with the slot
 *   and its member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_party_numbers_one(void) {
    int index;
    int count = 0;

    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able(index) != 0) {
            count++;
        }
    }

    return !(1 - count);
}

/* --- 0x8008AAC8: AI condition: the actor's first halfword is zero --- */

/* AI condition (ai_tests[61]): the acting record's s16 at +0x00 is zero. */
/*
 * battle_ai_actor_word0_is_zero: AI condition: the actor's first halfword is zero.
 *
 * Game: condition 61: the member record's s16 at +0. An entry of the condition table ai_tests,
 *   called with the slot and its member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_actor_word0_is_zero(void *unused0, short *member) {
    return !(int)member[0];
}

/* --- 0x8008AAD8: AI condition: the actor used Destruction or Neglora this round or last --- */

/* AI condition (ai_tests[60]): the acting record's s16 at +0x24 or
 * +0x26 equals 1.
 */
/*
 * battle_ai_actor_word24_or_26_is_one: AI condition: the actor's +0x24 or +0x26 halfword is 1.
 *
 * Game: Used Destruction or Neglora (moves 46, 65, 86) this round or the round before (its +0x24
 *   halfword this round, +0x26 last round, swapped by the round reset): the script's
 *   `self.used_destruction_lately()`. Set by battle_action_object_advance (an enemy's spell or
 *   move), battle_command_magic_and_smove (the party's Magic) and battle_effect_damage_member (a
 *   hit); battle_round_begin clears bits 0x2E103 each round and keeps the others for the battle.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: the setters read from the code; on the Mac (2026-11-18, watches on the member words in
 *   two battles) bits 0x1, 0x2, 0x10, 0x40, 0x4000 and 0x8000 were seen set as described and the
 *   round reset seen clearing 0x1, 0x4000 and 0x8000 and keeping 0x40; the other bits are read from
 *   the code only
 */
int battle_ai_actor_word24_or_26_is_one(void *unused0, short *member) {
    if (member[0x12] == 1) {
        return 1;
    }

    return member[0x13] == 1;
}

/* --- 0x8008AB00: AI condition: some party member's first halfword is positive --- */

/* AI condition (ai_tests[59]): some present party slot (0-3) has a
 * positive s16 at record +0x00.
 */
/*
 * battle_ai_any_party_word0_positive: AI condition: some party member's first halfword is positive.
 *
 * Game: condition 59. An entry of the condition table ai_tests, called with the slot and its
 *   member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_any_party_word0_positive(void) {
    int index;

    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able((signed char)index) != 0 && battle_members[index]->state > 0) {
            return 1;
        }
    }

    return 0;
}

/* --- 0x8008AB74: AI condition: some party member has status bit 0x200000 --- */

/* AI condition (ai_tests[58]): some present party slot has status
 * bit 0x200000.
 */
/*
 * battle_ai_any_party_status_200000: AI condition: some party member has status bit 0x200000.
 *
 * Game: condition 58. An entry of the condition table ai_tests, called with the slot and its
 *   member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_any_party_status_200000(void) {
    int index;

    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able((signed char)index) != 0 && (battle_members[index]->status & 0x200000)) {
            return 1;
        }
    }

    return 0;
}

/* --- 0x8008ABE8: AI condition: some party member has status bit 0x100000 --- */

/* AI condition (ai_tests[57]): some present party slot has status
 * bit 0x100000.
 */
/*
 * battle_ai_any_party_status_100000: AI condition: some party member has status bit 0x100000.
 *
 * Game: condition 57. An entry of the condition table ai_tests, called with the slot and its
 *   member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_any_party_status_100000(void) {
    int index;

    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able((signed char)index) != 0 && (battle_members[index]->status & 0x100000)) {
            return 1;
        }
    }

    return 0;
}

/* --- 0x8008AC5C: AI condition: every party member has status bit 0x80000 --- */

/* AI condition (ai_tests[56]): every present party slot has status
 * bit 0x80000 (also true when none is present).
 */
/*
 * battle_ai_all_party_status_80000: AI condition: every party member has status bit 0x80000.
 *
 * Game: condition 56; also true with no party member present. An entry of the condition table
 *   ai_tests, called with the slot and its member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_all_party_status_80000(void) {
    int index;

    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able((signed char)index) != 0 && !(battle_members[index]->status & 0x80000)) {
            return 0;
        }
    }

    return 1;
}

/* --- 0x8008ACD0: AI condition: take the actor's charged-this-round bit (+0x10 bit 0x100) (condition 55) --- */

/* AI condition (ai_tests[55]): test-and-clear pending bit 0x100
 * in the acting slot's +0x10 word; returns 1 if it was set.
 */
/*
 * battle_ai_take_pending_100_cond55: AI condition: take the actor's pending bit 0x100 (condition 55).
 *
 * Game: Has used a charging move this round (Charge, Gather Strength, Focus, Tremble, Digest,
 *   Legendary Charge: moves 13, 20, 37, 47, 63, 286; bit 0x100), for a boss that acts again in the
 *   round; answers it once, clearing it: the script's `self.take_charged()`. Set by
 *   battle_action_object_advance (an enemy's spell or move), battle_command_magic_and_smove (the
 *   party's Magic) and battle_effect_damage_member (a hit); battle_round_begin clears bits 0x2E103
 *   each round and keeps the others for the battle.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: clears the bit.
 * Confirmed: the setters read from the code; on the Mac (2026-11-18, watches on the member words in
 *   two battles) bits 0x1, 0x2, 0x10, 0x40, 0x4000 and 0x8000 were seen set as described and the
 *   round reset seen clearing 0x1, 0x4000 and 0x8000 and keeping 0x40; the other bits are read from
 *   the code only
 */
int battle_ai_take_pending_100_cond55(int index) {
    SkiesBattleMember* record = battle_members[index];
    u32 flags = record->round_flags;

    if (flags & 0x100) {
        record->round_flags = flags & ~0x100u;
        return 1;
    }

    return 0;
}

/* --- 0x8008AD04: AI condition: at most three enemies are present --- */

/* AI condition (ai_tests[54]): at most three enemy slots (4-11)
 * are present.
 */
/*
 * battle_ai_at_most_three_enemies: AI condition: at most three enemies are present.
 *
 * Game: condition 54. An entry of the condition table ai_tests, called with the slot and its
 *   member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_at_most_three_enemies(void) {
    int index;
    int count = 0;

    for (index = 4; index <= 0xB; index++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            count++;
        }
    }

    if (count > 3) {
        return 0;
    }

    return 1;
}

/* --- 0x8008AD6C: AI condition: take the actor's aimed-this-round bit (+0x10 bit 0x2000) --- */

/* AI condition (ai_tests[53]): test-and-clear pending bit 0x2000
 * in the acting slot's +0x10 word; returns 1 if it was set.
 */
/*
 * battle_ai_take_pending_2000: AI condition: take the actor's pending bit 0x2000.
 *
 * Game: Has used Target Search (move 9) or Engage (move 55) this round, or was dismissed by a
 *   summon (bit 0x2000); answers it once, clearing it: the script's `self.take_aimed()`. Set by
 *   battle_action_object_advance (an enemy's spell or move), battle_command_magic_and_smove (the
 *   party's Magic) and battle_effect_damage_member (a hit); battle_round_begin clears bits 0x2E103
 *   each round and keeps the others for the battle.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: clears the bit.
 * Confirmed: the setters read from the code; on the Mac (2026-11-18, watches on the member words in
 *   two battles) bits 0x1, 0x2, 0x10, 0x40, 0x4000 and 0x8000 were seen set as described and the
 *   round reset seen clearing 0x1, 0x4000 and 0x8000 and keeping 0x40; the other bits are read from
 *   the code only
 */
int battle_ai_take_pending_2000(int index) {
    SkiesBattleMember* record = battle_members[index];
    u32 flags = record->round_flags;

    if (flags & 0x2000) {
        record->round_flags = flags & ~0x2000u;
        return 1;
    }

    return 0;
}

/* --- 0x8008ADA0: AI condition: take the actor's charged-this-round bit (+0x10 bit 0x100) (condition 52) --- */

/* AI condition (ai_tests[52]): test-and-clear pending bit 0x100
 * in the acting slot's +0x10 word; returns 1 if it was set.
 */
/*
 * battle_ai_take_pending_100_cond52: AI condition: take the actor's pending bit 0x100 (condition 52).
 *
 * Game: Has used a charging move this round (Charge, Gather Strength, Focus, Tremble, Digest,
 *   Legendary Charge: moves 13, 20, 37, 47, 63, 286; bit 0x100), for a boss that acts again in the
 *   round; answers it once, clearing it: the script's `self.take_charged()`. Set by
 *   battle_action_object_advance (an enemy's spell or move), battle_command_magic_and_smove (the
 *   party's Magic) and battle_effect_damage_member (a hit); battle_round_begin clears bits 0x2E103
 *   each round and keeps the others for the battle.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: clears the bit.
 * Confirmed: the setters read from the code; on the Mac (2026-11-18, watches on the member words in
 *   two battles) bits 0x1, 0x2, 0x10, 0x40, 0x4000 and 0x8000 were seen set as described and the
 *   round reset seen clearing 0x1, 0x4000 and 0x8000 and keeping 0x40; the other bits are read from
 *   the code only
 */
int battle_ai_take_pending_100_cond52(int index) {
    SkiesBattleMember* record = battle_members[index];
    u32 flags = record->round_flags;

    if (flags & 0x100) {
        record->round_flags = flags & ~0x100u;
        return 1;
    }

    return 0;
}

/* --- 0x8008ADD4: AI condition: take the actor's charged-this-round bit (+0x10 bit 0x100) (condition 51) --- */

/* AI condition (ai_tests[51]): test-and-clear pending bit 0x100
 * in the acting slot's +0x10 word; returns 1 if it was set.
 */
/*
 * battle_ai_take_pending_100_cond51: AI condition: take the actor's pending bit 0x100 (condition 51).
 *
 * Game: Has used a charging move this round (Charge, Gather Strength, Focus, Tremble, Digest,
 *   Legendary Charge: moves 13, 20, 37, 47, 63, 286; bit 0x100), for a boss that acts again in the
 *   round; answers it once, clearing it: the script's `self.take_charged()`. Set by
 *   battle_action_object_advance (an enemy's spell or move), battle_command_magic_and_smove (the
 *   party's Magic) and battle_effect_damage_member (a hit); battle_round_begin clears bits 0x2E103
 *   each round and keeps the others for the battle.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: clears the bit.
 * Confirmed: the setters read from the code; on the Mac (2026-11-18, watches on the member words in
 *   two battles) bits 0x1, 0x2, 0x10, 0x40, 0x4000 and 0x8000 were seen set as described and the
 *   round reset seen clearing 0x1, 0x4000 and 0x8000 and keeping 0x40; the other bits are read from
 *   the code only
 */
int battle_ai_take_pending_100_cond51(int index) {
    SkiesBattleMember* record = battle_members[index];
    u32 flags = record->round_flags;

    if (flags & 0x100) {
        record->round_flags = flags & ~0x100u;
        return 1;
    }

    return 0;
}

/* --- 0x8008AE08: AI condition: the actor used an enemy move this round (+0x10 bit 0x8000) --- */

/*
 * battle_ai_pending_bit15: AI condition: the actor's pending bit 15.
 *
 * Game: Has used an enemy move this round (bit 0x8000; seen in a run): the script's
 *   `self.used_move_this_round()`. Set by battle_action_object_advance (an enemy's spell or move),
 *   battle_command_magic_and_smove (the party's Magic) and battle_effect_damage_member (a hit);
 *   battle_round_begin clears bits 0x2E103 each round and keeps the others for the battle.
 * In: the member index.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: the setters read from the code; on the Mac (2026-11-18, watches on the member words in
 *   two battles) bits 0x1, 0x2, 0x10, 0x40, 0x4000 and 0x8000 were seen set as described and the
 *   round reset seen clearing 0x1, 0x4000 and 0x8000 and keeping 0x40; the other bits are read from
 *   the code only
 */
int battle_ai_pending_bit15(int index) {
    return (battle_members[index]->round_flags >> 15) & 1;
}

/* --- 0x8008AE24: AI condition: the actor cast a spell this round (+0x10 bit 0x4000) --- */

/*
 * battle_ai_pending_bit14: AI condition: the actor's pending bit 14.
 *
 * Game: Has cast a spell this round (bit 0x4000; seen in a run): the script's
 *   `self.cast_magic_this_round()`. Set by battle_action_object_advance (an enemy's spell or move),
 *   battle_command_magic_and_smove (the party's Magic) and battle_effect_damage_member (a hit);
 *   battle_round_begin clears bits 0x2E103 each round and keeps the others for the battle.
 * In: the member index.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: the setters read from the code; on the Mac (2026-11-18, watches on the member words in
 *   two battles) bits 0x1, 0x2, 0x10, 0x40, 0x4000 and 0x8000 were seen set as described and the
 *   round reset seen clearing 0x1, 0x4000 and 0x8000 and keeping 0x40; the other bits are read from
 *   the code only
 */
int battle_ai_pending_bit14(int index) {
    return (battle_members[index]->round_flags >> 14) & 1;
}

/* --- 0x8008AE40: AI condition: take the actor's aimed-this-round bit (+0x10 bit 0x2000) (condition 48) --- */

/* AI condition (ai_tests[48]): test-and-clear pending bit 0x2000
 * in the acting slot's +0x10 word; returns 1 if it was set.
 */
/*
 * battle_ai_take_pending_2000_cond48: AI condition: take the actor's pending bit 0x2000 (condition 48).
 *
 * Game: Has used Target Search (move 9) or Engage (move 55) this round, or was dismissed by a
 *   summon (bit 0x2000); answers it once, clearing it: the script's `self.take_aimed()`. Set by
 *   battle_action_object_advance (an enemy's spell or move), battle_command_magic_and_smove (the
 *   party's Magic) and battle_effect_damage_member (a hit); battle_round_begin clears bits 0x2E103
 *   each round and keeps the others for the battle.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: clears the bit.
 * Confirmed: the setters read from the code; on the Mac (2026-11-18, watches on the member words in
 *   two battles) bits 0x1, 0x2, 0x10, 0x40, 0x4000 and 0x8000 were seen set as described and the
 *   round reset seen clearing 0x1, 0x4000 and 0x8000 and keeping 0x40; the other bits are read from
 *   the code only
 */
int battle_ai_take_pending_2000_cond48(int index) {
    SkiesBattleMember* record = battle_members[index];
    u32 flags = record->round_flags;

    if (flags & 0x2000) {
        record->round_flags = flags & ~0x2000u;
        return 1;
    }

    return 0;
}

/* --- 0x8008AE74: AI condition: the actor has used HP Absorb twice this battle (+0x10 bit 0x1000) --- */

/*
 * battle_ai_pending_bit12: AI condition: the actor's pending bit 0x1000 is set.
 *
 * Game: Has used HP Absorb at least twice, for the rest of the battle (the round reset,
 *   battle_round_begin, keeps it) (bit 0x1000): the script's `self.used_absorb_move(2)`. Set by
 *   battle_action_object_advance (an enemy's spell or move), battle_command_magic_and_smove (the
 *   party's Magic) and battle_effect_damage_member (a hit); battle_round_begin clears bits 0x2E103
 *   each round and keeps the others for the battle.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: the setters read from the code; on the Mac (2026-11-18, watches on the member words in
 *   two battles) bits 0x1, 0x2, 0x10, 0x40, 0x4000 and 0x8000 were seen set as described and the
 *   round reset seen clearing 0x1, 0x4000 and 0x8000 and keeping 0x40; the other bits are read from
 *   the code only
 */
int battle_ai_pending_bit12(int index) {
    return (battle_members[index]->round_flags >> 12) & 1;
}

/* --- 0x8008AE90: AI condition: the actor has used HP Absorb this battle (+0x10 bit 0x800) --- */

/*
 * battle_ai_pending_bit11: AI condition: the actor's pending bit 0x800 is set.
 *
 * Game: Has used HP Absorb (a move with effect 0x2C) at least once, for the rest of the battle (the
 *   round reset, battle_round_begin, keeps it) (bit 0x800): the script's
 *   `self.used_absorb_move(1)`. Set by battle_action_object_advance (an enemy's spell or move),
 *   battle_command_magic_and_smove (the party's Magic) and battle_effect_damage_member (a hit);
 *   battle_round_begin clears bits 0x2E103 each round and keeps the others for the battle.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: the setters read from the code; on the Mac (2026-11-18, watches on the member words in
 *   two battles) bits 0x1, 0x2, 0x10, 0x40, 0x4000 and 0x8000 were seen set as described and the
 *   round reset seen clearing 0x1, 0x4000 and 0x8000 and keeping 0x40; the other bits are read from
 *   the code only
 */
int battle_ai_pending_bit11(int index) {
    return (battle_members[index]->round_flags >> 11) & 1;
}

/* --- 0x8008AEAC: AI condition: Vyse's level is at least 8 above the actor's --- */

/*
 * battle_ai_vyse_level_leads_by_8: AI condition: Vyse's level is at least 8 above the actor's.
 *
 * Game: compares the level byte of the first party record (game_progress +0x0B) with the member's
 *   +0x80. An entry of the condition table ai_tests, called with the slot and its member
 *   record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_vyse_level_leads_by_8(int unused, BattleAiVyseLevelLeadsBy8Record* record) {
    s16 recordValue = record->value;
    s8 globalValue = game_progress.characters[0].level;

    (void)unused;
    if (globalValue - recordValue >= 8) {
        return 1;
    }
    return 0;
}

/* --- 0x8008AEDC: AI condition: Vyse's level is at least 4 above the actor's --- */

/*
 * battle_ai_vyse_level_leads_by_4: AI condition: Vyse's level is at least 4 above the actor's.
 *
 * Game: as battle_ai_vyse_level_leads_by_8 with 4. An entry of the condition table ai_tests, called with the slot
 *   and its member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_vyse_level_leads_by_4(int unused, BattleAiVyseLevelLeadsBy8Record *record) {
    s16 recordValue = record->value;
    s8 globalValue = game_progress.characters[0].level;

    (void)unused;
    if (globalValue - recordValue >= 4) {
        return 1;
    }
    return 0;
}

/* --- 0x8008AF0C: AI condition: the actor has used healing moves twice this battle (+0x10 bit 0x400) --- */

/* AI condition (ai_tests[43]): bit 10 (0x400) of the acting slot's
 * +0x10 word, without clearing it.
 */
/*
 * battle_ai_pending_bit10: AI condition: the actor's pending bit 0x400 is set.
 *
 * Game: Has used a healing move at least twice, for the rest of the battle (the round reset,
 *   battle_round_begin, keeps it) (bit 0x400): the script's `self.used_healing_move(2)`. Set by
 *   battle_action_object_advance (an enemy's spell or move), battle_command_magic_and_smove (the
 *   party's Magic) and battle_effect_damage_member (a hit); battle_round_begin clears bits 0x2E103
 *   each round and keeps the others for the battle.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: the setters read from the code; on the Mac (2026-11-18, watches on the member words in
 *   two battles) bits 0x1, 0x2, 0x10, 0x40, 0x4000 and 0x8000 were seen set as described and the
 *   round reset seen clearing 0x1, 0x4000 and 0x8000 and keeping 0x40; the other bits are read from
 *   the code only
 */
int battle_ai_pending_bit10(int index) {
    return (battle_members[index]->round_flags >> 10) & 1;
}

/* --- 0x8008AF28: AI condition: the actor has used a healing move this battle (+0x10 bit 0x200) --- */

/*
 * battle_ai_pending_bit9: AI condition: the actor's pending bit 0x200 is set.
 *
 * Game: Has used a healing move (the enemies' Sacri, Sacres, Sacrum and Sacrulen Crystal: a move
 *   with effect 0x1F) at least once, for the rest of the battle (the round reset,
 *   battle_round_begin, keeps it) (bit 0x200): the script's `self.used_healing_move(1)`. Set by
 *   battle_action_object_advance (an enemy's spell or move), battle_command_magic_and_smove (the
 *   party's Magic) and battle_effect_damage_member (a hit); battle_round_begin clears bits 0x2E103
 *   each round and keeps the others for the battle.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: the setters read from the code; on the Mac (2026-11-18, watches on the member words in
 *   two battles) bits 0x1, 0x2, 0x10, 0x40, 0x4000 and 0x8000 were seen set as described and the
 *   round reset seen clearing 0x1, 0x4000 and 0x8000 and keeping 0x40; the other bits are read from
 *   the code only
 */
int battle_ai_pending_bit9(int index) {
    return (battle_members[index]->round_flags >> 9) & 1;
}

/* --- 0x8008AF44: AI condition: take the actor's charged-this-round bit (+0x10 bit 0x100) (condition 41) --- */

/* AI condition (ai_tests[41]): test-and-clear pending bit 0x100
 * in the acting slot's +0x10 word; returns 1 if it was set.
 */
/*
 * battle_ai_take_pending_100_cond41: AI condition: take the actor's pending bit 0x100 (condition 41).
 *
 * Game: Has used a charging move this round (Charge, Gather Strength, Focus, Tremble, Digest,
 *   Legendary Charge: moves 13, 20, 37, 47, 63, 286; bit 0x100), for a boss that acts again in the
 *   round; answers it once, clearing it: the script's `self.take_charged()`. Set by
 *   battle_action_object_advance (an enemy's spell or move), battle_command_magic_and_smove (the
 *   party's Magic) and battle_effect_damage_member (a hit); battle_round_begin clears bits 0x2E103
 *   each round and keeps the others for the battle.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: clears the bit.
 * Confirmed: the setters read from the code; on the Mac (2026-11-18, watches on the member words in
 *   two battles) bits 0x1, 0x2, 0x10, 0x40, 0x4000 and 0x8000 were seen set as described and the
 *   round reset seen clearing 0x1, 0x4000 and 0x8000 and keeping 0x40; the other bits are read from
 *   the code only
 */
int battle_ai_take_pending_100_cond41(int index) {
    SkiesBattleMember* record = battle_members[index];
    u32 flags = record->round_flags;

    if (flags & 0x100) {
        record->round_flags = flags & ~0x100u;
        return 1;
    }

    return 0;
}

/* --- 0x8008AF78: AI condition: take the actor's charged-this-round bit (+0x10 bit 0x100) (condition 40) --- */

/* AI condition (ai_tests[40]): test-and-clear pending bit 0x100
 * in the acting slot's +0x10 word; returns 1 if it was set.
 */
/*
 * battle_ai_take_pending_100_cond40: AI condition: take the actor's pending bit 0x100 (condition 40).
 *
 * Game: Has used a charging move this round (Charge, Gather Strength, Focus, Tremble, Digest,
 *   Legendary Charge: moves 13, 20, 37, 47, 63, 286; bit 0x100), for a boss that acts again in the
 *   round; answers it once, clearing it: the script's `self.take_charged()`. Set by
 *   battle_action_object_advance (an enemy's spell or move), battle_command_magic_and_smove (the
 *   party's Magic) and battle_effect_damage_member (a hit); battle_round_begin clears bits 0x2E103
 *   each round and keeps the others for the battle.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: clears the bit.
 * Confirmed: the setters read from the code; on the Mac (2026-11-18, watches on the member words in
 *   two battles) bits 0x1, 0x2, 0x10, 0x40, 0x4000 and 0x8000 were seen set as described and the
 *   round reset seen clearing 0x1, 0x4000 and 0x8000 and keeping 0x40; the other bits are read from
 *   the code only
 */
int battle_ai_take_pending_100_cond40(int index) {
    SkiesBattleMember* record = battle_members[index];
    u32 flags = record->round_flags;

    if (flags & 0x100) {
        record->round_flags = flags & ~0x100u;
        return 1;
    }

    return 0;
}

/* --- 0x8008AFAC: AI condition: some enemy has a quarter of its HP or less --- */

/* AI condition (ai_tests[39]): some present enemy has
 * +0x18 >= +0x14 * 4 (HP at most a quarter of max if +0x14/+0x18 are HP/max).
 */
/*
 * battle_ai_any_enemy_hp_at_most_quarter: AI condition: some enemy has a quarter of its HP or less.
 *
 * Game: condition 39. An entry of the condition table ai_tests, called with the slot and its
 *   member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_any_enemy_hp_at_most_quarter(void) {
    SkiesBattleMember **records = &battle_members[4];
    int index;

    for (index = 4; index <= 0xB; index++, records++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            SkiesBattleMember *record = *records;

            if (record->hp_max >= record->hp * 4) {
                return 1;
            }
        }
    }

    return 0;
}

/* --- 0x8008B02C: AI condition: some enemy has half of its HP or less --- */

/* AI condition (ai_tests[38]): some present enemy has
 * +0x18 >= +0x14 * 2 (HP at most half of max if +0x14/+0x18 are HP/max).
 */
/*
 * battle_ai_any_enemy_hp_at_most_half: AI condition: some enemy has half of its HP or less.
 *
 * Game: condition 38. An entry of the condition table ai_tests, called with the slot and its
 *   member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_any_enemy_hp_at_most_half(void) {
    SkiesBattleMember **records = &battle_members[4];
    int index;

    for (index = 4; index <= 0xB; index++, records++) {
        if (battle_slot_is_able((signed char)index) != 0) {
            SkiesBattleMember *record = *records;

            if (record->hp_max >= record->hp * 2) {
                return 1;
            }
        }
    }

    return 0;
}

/* --- 0x8008B0AC: AI condition: the round counter is 5 or more --- */

/* AI condition (ai_tests[37]): the round counter battle_round_counter is at
 * least 5.
 */
/*
 * battle_ai_round_at_least_5: AI condition: the round counter is 5 or more.
 *
 * Game: condition 37; the counter is battle_round_counter. An entry of the condition table ai_tests,
 *   called with the slot and its member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
u32 battle_ai_round_at_least_5(void) {
    return (s8)battle_round_counter >= 5;
}

/* --- 0x8008B0CC: AI condition: the actor has cast other spells twice this battle (+0x10 bit 0x80) --- */

/*
 * battle_ai_pending_bit7: AI condition: the actor's pending bit 7.
 *
 * Game: Has cast such a spell at least twice, for the rest of the battle (the round reset,
 *   battle_round_begin, keeps it) (bit 0x80): the script's `self.cast_other_magic(2)`. Set by
 *   battle_action_object_advance (an enemy's spell or move), battle_command_magic_and_smove (the
 *   party's Magic) and battle_effect_damage_member (a hit); battle_round_begin clears bits 0x2E103
 *   each round and keeps the others for the battle.
 * In: the member index.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: the setters read from the code; on the Mac (2026-11-18, watches on the member words in
 *   two battles) bits 0x1, 0x2, 0x10, 0x40, 0x4000 and 0x8000 were seen set as described and the
 *   round reset seen clearing 0x1, 0x4000 and 0x8000 and keeping 0x40; the other bits are read from
 *   the code only
 */
u32 battle_ai_pending_bit7(u32 index) {
    return (battle_members[index]->round_flags >> 7) & 1;
}

/* --- 0x8008B0E8: AI condition: the actor has cast another spell this battle (+0x10 bit 0x40) --- */

/*
 * battle_ai_pending_bit6: AI condition: the actor's pending bit 6.
 *
 * Game: Has cast a spell that neither attacks nor heals (Eterni, Eternum, Slipara, Panika, Sylenis,
 *   Quika, Increm, Incremus, Driln, Drilnos) at least once, for the rest of the battle (the round
 *   reset, battle_round_begin, keeps it) (bit 0x40; seen in a run): the script's
 *   `self.cast_other_magic(1)`. Set by battle_action_object_advance (an enemy's spell or move),
 *   battle_command_magic_and_smove (the party's Magic) and battle_effect_damage_member (a hit);
 *   battle_round_begin clears bits 0x2E103 each round and keeps the others for the battle.
 * In: the member index.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: the setters read from the code; on the Mac (2026-11-18, watches on the member words in
 *   two battles) bits 0x1, 0x2, 0x10, 0x40, 0x4000 and 0x8000 were seen set as described and the
 *   round reset seen clearing 0x1, 0x4000 and 0x8000 and keeping 0x40; the other bits are read from
 *   the code only
 */
u32 battle_ai_pending_bit6(u32 index) {
    return (battle_members[index]->round_flags >> 6) & 1;
}

/* --- 0x8008B104: AI condition: the actor has cast attack spells twice this battle (+0x10 bit 0x20) --- */

/*
 * battle_ai_pending_bit5: AI condition: the actor's pending bit 5.
 *
 * Game: Has cast an attack spell at least twice, for the rest of the battle (the round reset,
 *   battle_round_begin, keeps it) (bit 0x20): the script's `self.cast_attack_magic(2)`. Set by
 *   battle_action_object_advance (an enemy's spell or move), battle_command_magic_and_smove (the
 *   party's Magic) and battle_effect_damage_member (a hit); battle_round_begin clears bits 0x2E103
 *   each round and keeps the others for the battle.
 * In: the member index.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: the setters read from the code; on the Mac (2026-11-18, watches on the member words in
 *   two battles) bits 0x1, 0x2, 0x10, 0x40, 0x4000 and 0x8000 were seen set as described and the
 *   round reset seen clearing 0x1, 0x4000 and 0x8000 and keeping 0x40; the other bits are read from
 *   the code only
 */
u32 battle_ai_pending_bit5(u32 index) {
    return (battle_members[index]->round_flags >> 5) & 1;
}

/* --- 0x8008B120: AI condition: the actor has cast an attack spell this battle (+0x10 bit 0x10) --- */

/*
 * battle_ai_pending_bit4: AI condition: the actor's pending bit 4.
 *
 * Game: Has cast an attack spell (the damage spells, Noxi and Noxus; Destruction and Neglora count
 *   too: effect 0, 4 or 0x11) at least once, for the rest of the battle (the round reset,
 *   battle_round_begin, keeps it) (bit 0x10; seen in a run): the script's
 *   `self.cast_attack_magic(1)`. Set by battle_action_object_advance (an enemy's spell or move),
 *   battle_command_magic_and_smove (the party's Magic) and battle_effect_damage_member (a hit);
 *   battle_round_begin clears bits 0x2E103 each round and keeps the others for the battle.
 * In: the member index.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: the setters read from the code; on the Mac (2026-11-18, watches on the member words in
 *   two battles) bits 0x1, 0x2, 0x10, 0x40, 0x4000 and 0x8000 were seen set as described and the
 *   round reset seen clearing 0x1, 0x4000 and 0x8000 and keeping 0x40; the other bits are read from
 *   the code only
 */
u32 battle_ai_pending_bit4(u32 index) {
    return (battle_members[index]->round_flags >> 4) & 1;
}

/* --- 0x8008B13C: AI condition: the actor has cast healing spells twice this battle (+0x10 bit 0x8) --- */

/*
 * battle_ai_pending_bit3: AI condition: the actor's pending bit 3.
 *
 * Game: Has cast a healing spell at least twice, for the rest of the battle (the round reset,
 *   battle_round_begin, keeps it) (bit 0x8): the script's `self.cast_healing_magic(2)`. Set by
 *   battle_action_object_advance (an enemy's spell or move), battle_command_magic_and_smove (the
 *   party's Magic) and battle_effect_damage_member (a hit); battle_round_begin clears bits 0x2E103
 *   each round and keeps the others for the battle.
 * In: the member index.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: the setters read from the code; on the Mac (2026-11-18, watches on the member words in
 *   two battles) bits 0x1, 0x2, 0x10, 0x40, 0x4000 and 0x8000 were seen set as described and the
 *   round reset seen clearing 0x1, 0x4000 and 0x8000 and keeping 0x40; the other bits are read from
 *   the code only
 */
u32 battle_ai_pending_bit3(u32 index) {
    return (battle_members[index]->round_flags >> 3) & 1;
}

/* --- 0x8008B158: AI condition: the actor has cast a healing spell this battle (+0x10 bit 0x4) --- */

/*
 * battle_ai_pending_bit2: AI condition: the actor's pending bit 2.
 *
 * Game: Has cast a healing spell (Sacri, Sacres, Sacrum, Sacrulen: effect 0x1F or 0x20) at least
 *   once, for the rest of the battle (the round reset, battle_round_begin, keeps it) (bit 0x4): the
 *   script's `self.cast_healing_magic(1)`. Set by battle_action_object_advance (an enemy's spell or
 *   move), battle_command_magic_and_smove (the party's Magic) and battle_effect_damage_member (a
 *   hit); battle_round_begin clears bits 0x2E103 each round and keeps the others for the battle.
 * In: the member index.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: the setters read from the code; on the Mac (2026-11-18, watches on the member words in
 *   two battles) bits 0x1, 0x2, 0x10, 0x40, 0x4000 and 0x8000 were seen set as described and the
 *   round reset seen clearing 0x1, 0x4000 and 0x8000 and keeping 0x40; the other bits are read from
 *   the code only
 */
u32 battle_ai_pending_bit2(u32 index) {
    return (battle_members[index]->round_flags >> 2) & 1;
}

/* --- 0x8008B174: AI condition: always true --- */

/* AI condition (ai_tests[30]): always true. */
/*
 * battle_ai_always: AI condition: always true.
 *
 * Game: condition 30. An entry of the condition table ai_tests, called with the slot and its
 *   member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_always(void) {
    return 1;
}

/* --- 0x8008B17C: AI condition: a 91 in 100 chance --- */

/* AI condition (ai_tests[29]): 91% random chance
 * (rand() % 100 <= 90).
 */
/*
 * battle_ai_chance_91: AI condition: a 91 in 100 chance.
 *
 * Game: true when a random number modulo 100 is at most 90. An entry of the condition table
 *   ai_tests, called with the slot and its member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: draws a random number.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_chance_91(void) {
    int roll = game_rand() % 100;

    if (roll <= 0x5A) {
        return 1;
    }

    return 0;
}

/* --- 0x8008B1D0: AI condition: a 81 in 100 chance --- */

/* AI condition (ai_tests[28]): 81% random chance
 * (rand() % 100 <= 80).
 */
/*
 * battle_ai_chance_81: AI condition: a 81 in 100 chance.
 *
 * Game: true when a random number modulo 100 is at most 80. An entry of the condition table
 *   ai_tests, called with the slot and its member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: draws a random number.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_chance_81(void) {
    int roll = game_rand() % 100;

    if (roll <= 0x50) {
        return 1;
    }

    return 0;
}

/* --- 0x8008B224: AI condition: a 71 in 100 chance --- */

/* AI condition (ai_tests[27]): 71% random chance
 * (rand() % 100 <= 70).
 */
/*
 * battle_ai_chance_71: AI condition: a 71 in 100 chance.
 *
 * Game: true when a random number modulo 100 is at most 70. An entry of the condition table
 *   ai_tests, called with the slot and its member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: draws a random number.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_chance_71(void) {
    int roll = game_rand() % 100;

    if (roll <= 0x46) {
        return 1;
    }

    return 0;
}

/* --- 0x8008B278: AI condition: a 61 in 100 chance --- */

/* AI condition (ai_tests[26]): 61% random chance
 * (rand() % 100 <= 60).
 */
/*
 * battle_ai_chance_61: AI condition: a 61 in 100 chance.
 *
 * Game: true when a random number modulo 100 is at most 60. An entry of the condition table
 *   ai_tests, called with the slot and its member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: draws a random number.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_chance_61(void) {
    int roll = game_rand() % 100;

    if (roll <= 0x3C) {
        return 1;
    }

    return 0;
}

/* --- 0x8008B2CC: AI condition: a 51 in 100 chance --- */

/* AI condition (ai_tests[25]): 51% random chance
 * (rand() % 100 <= 50).
 */
/*
 * battle_ai_chance_51: AI condition: a 51 in 100 chance.
 *
 * Game: true when a random number modulo 100 is at most 50. An entry of the condition table
 *   ai_tests, called with the slot and its member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: draws a random number.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_chance_51(void) {
    int roll = game_rand() % 100;

    if (roll <= 0x32) {
        return 1;
    }

    return 0;
}

/* --- 0x8008B320: AI condition: a 41 in 100 chance --- */

/* AI condition (ai_tests[24]): 41% random chance
 * (rand() % 100 <= 40).
 */
/*
 * battle_ai_chance_41: AI condition: a 41 in 100 chance.
 *
 * Game: true when a random number modulo 100 is at most 40. An entry of the condition table
 *   ai_tests, called with the slot and its member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: draws a random number.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_chance_41(void) {
    int roll = game_rand() % 100;

    if (roll <= 0x28) {
        return 1;
    }

    return 0;
}

/* --- 0x8008B374: AI condition: a 31 in 100 chance --- */

/* AI condition (ai_tests[23]): 31% random chance
 * (rand() % 100 <= 30).
 */
/*
 * battle_ai_chance_31: AI condition: a 31 in 100 chance.
 *
 * Game: true when a random number modulo 100 is at most 30. An entry of the condition table
 *   ai_tests, called with the slot and its member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: draws a random number.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_chance_31(void) {
    int roll = game_rand() % 100;

    if (roll <= 0x1E) {
        return 1;
    }

    return 0;
}

/* --- 0x8008B3C8: AI condition: a 21 in 100 chance --- */

/* AI condition (ai_tests[22]): 21% random chance
 * (rand() % 100 <= 20).
 */
/*
 * battle_ai_chance_21: AI condition: a 21 in 100 chance.
 *
 * Game: true when a random number modulo 100 is at most 20. An entry of the condition table
 *   ai_tests, called with the slot and its member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: draws a random number.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_chance_21(void) {
    int roll = game_rand() % 100;

    if (roll <= 0x14) {
        return 1;
    }

    return 0;
}

/* --- 0x8008B41C: AI condition: a 11 in 100 chance --- */

/* AI condition (ai_tests[21]): 11% random chance
 * (rand() % 100 <= 10).
 */
/*
 * battle_ai_chance_11: AI condition: a 11 in 100 chance.
 *
 * Game: true when a random number modulo 100 is at most 10. An entry of the condition table
 *   ai_tests, called with the slot and its member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: draws a random number.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_chance_11(void) {
    int roll = game_rand() % 100;

    if (roll <= 0x0A) {
        return 1;
    }

    return 0;
}

/* --- 0x8008B470: AI condition: the party's Spirit is at or below a quarter of its limit --- */

/*
 * battle_ai_spirit_at_most_quarter: enemy script condition on the party's Spirit gauge.
 *
 * Game: true when the battle's Spirit (party_spirit: limit +0x06, current +0x08) is
 *   at or below a quarter of its limit (current * 4 <= limit). An enemy script can branch on how much
 *   Spirit the party is holding.
 * In: none.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from code (2026-11-16); the same record is what battle_spirit_recover_end_of_round fills
 *   each round.
 */

/* AI condition (ai_tests[20]): shared gauge check
 * value_06 >= value_08 * 4 on party_spirit, written as CodeWarrior's
 * branchless signed >= expansion (a clear sign bit gives 1).
 */
u32 battle_ai_spirit_at_most_quarter(void) {
    BattleParty *record = party_spirit;
    int rhs = record->current;
    int lhs = record->limit;
    int shifted = rhs << 2;
    int half;

    rhs = shifted ^ lhs;
    half = rhs >> 1;
    rhs &= shifted;
    rhs = half - rhs;

    return (u32)__cntlzw((u32)rhs >> 31) >> 5;
}

/* --- 0x8008B4A0: AI condition: the party's Spirit is at or below half of its limit --- */

/*
 * battle_ai_spirit_at_most_half: enemy script condition on the party's Spirit gauge.
 *
 * Game: true when the battle's Spirit (party_spirit: limit +0x06, current +0x08) is
 *   at or below half of its limit (current * 2 <= limit). An enemy script can branch on how much
 *   Spirit the party is holding.
 * In: none.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from code (2026-11-16); the same record is what battle_spirit_recover_end_of_round fills
 *   each round.
 */

/* AI condition (ai_tests[19]): shared gauge check
 * value_06 >= value_08 * 2 on party_spirit, written as CodeWarrior's
 * branchless signed >= expansion (a clear sign bit gives 1).
 */
u32 battle_ai_spirit_at_most_half(void) {
    BattleParty *record = party_spirit;
    int rhs = record->current;
    int lhs = record->limit;
    int shifted = rhs << 1;
    int half;

    rhs = shifted ^ lhs;
    half = rhs >> 1;
    rhs &= shifted;
    rhs = half - rhs;

    return (u32)__cntlzw((u32)rhs >> 31) >> 5;
}

/* --- 0x8008B4D0: AI condition: the party's Spirit is equal to its limit --- */

/*
 * battle_ai_spirit_is_full: enemy script condition on the party's Spirit gauge.
 *
 * Game: true when the battle's Spirit (party_spirit: limit +0x06, current +0x08) is
 *   equal to its limit (current == limit). An enemy script can branch on how much
 *   Spirit the party is holding.
 * In: none.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from code (2026-11-16); the same record is what battle_spirit_recover_end_of_round fills
 *   each round.
 */

/* AI condition (ai_tests[18]): party_spirit value_06 == value_08
 * (both differences non-negative).
 */
u32 battle_ai_spirit_is_full(void) {
    s16 lhs = party_spirit->limit;
    s16 rhs = party_spirit->current;
    int forward = rhs - lhs;
    int backward = lhs - rhs;

    return (u32)__cntlzw((u32)(forward | backward) >> 31) >> 5;
}

/* --- 0x8008B4F8: AI condition: the actor is the only enemy left --- */

/* AI condition (ai_tests[17]): no enemy slot (4-11) other than the
 * acting slot `skip` is present.
 */
/*
 * battle_ai_is_last_enemy: AI condition: the actor is the only enemy left.
 *
 * Game: condition 17. An entry of the condition table ai_tests, called with the slot and its
 *   member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
u32 battle_ai_is_last_enemy(int skip) {
    int i;

    for (i = 4; i <= 0xB; i++) {
        if (i != skip && battle_slot_is_able((s8)i) != 0) {
            return 0;
        }
    }

    return 1;
}

/* --- 0x8008B55C: AI condition: the actor has status bit 0x200 --- */

/* AI condition (ai_tests[16]): the acting record has status bit 0x200. */
/*
 * battle_ai_actor_status_200: AI condition: the actor has status bit 0x200.
 *
 * Game: condition 16. An entry of the condition table ai_tests, called with the slot and its
 *   member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
u32 battle_ai_actor_status_200(void* unused, BattleAiActorStatus200Record* record) {
    return (record->flags >> 9) & 1;
}

/* --- 0x8008B568: AI condition: the round counter equals 8 --- */

/* AI condition (ai_tests[15]): the round counter battle_round_counter is 8. */
/*
 * battle_ai_round_is_8: AI condition: the round counter equals 8.
 *
 * Game: the counter (battle_round_counter) starts at 1 and rises each round. An entry of the condition
 *   table ai_tests, called with the slot and its member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
u32 battle_ai_round_is_8(void) {
    return (s8)battle_round_counter == 8;
}

/* --- 0x8008B580: AI condition: the round counter equals 4 --- */

/* AI condition (ai_tests[14]): the round counter battle_round_counter is 4. */
/*
 * battle_ai_round_is_4: AI condition: the round counter equals 4.
 *
 * Game: the counter (battle_round_counter) starts at 1 and rises each round. An entry of the condition
 *   table ai_tests, called with the slot and its member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
u32 battle_ai_round_is_4(void) {
    return (s8)battle_round_counter == 4;
}

/* --- 0x8008B598: AI condition: the round counter equals 3 --- */

/* AI condition (ai_tests[13]): the round counter battle_round_counter is 3. */
/*
 * battle_ai_round_is_3: AI condition: the round counter equals 3.
 *
 * Game: the counter (battle_round_counter) starts at 1 and rises each round. An entry of the condition
 *   table ai_tests, called with the slot and its member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
u32 battle_ai_round_is_3(void) {
    return (s8)battle_round_counter == 3;
}

/* --- 0x8008B5B0: AI condition: the round counter equals 2 --- */

/* Predicate-table entry (ai_tests[12]): tests the cycle counter
   battle_round_counter (set to 1 at init, incremented by battle_phase_upkeep per new
   round while both slot groups are active) against 2. */
/*
 * battle_ai_round_is_2: AI condition: the round counter equals 2.
 *
 * Game: the counter (battle_round_counter) starts at 1 and rises each round. An entry of the condition
 *   table ai_tests, called with the slot and its member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
u32 battle_ai_round_is_2(void) {
    return (s8)battle_round_counter == 2;
}

/* --- 0x8008B5C8: AI condition: the round counter equals 1 --- */

/* Predicate-table entry (ai_tests[11]): tests the cycle counter
   battle_round_counter (set to 1 at init, incremented by battle_phase_upkeep per new
   round while both slot groups are active) against 1. */
/*
 * battle_ai_round_is_1: AI condition: the round counter equals 1.
 *
 * Game: the counter (battle_round_counter) starts at 1 and rises each round. An entry of the condition
 *   table ai_tests, called with the slot and its member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
u32 battle_ai_round_is_1(void) {
    return (s8)battle_round_counter == 1;
}

/* --- 0x8008B5E0: AI condition: every party member is more than 45 away (table entry 10) --- */

/*
 * battle_ai_all_party_beyond_45_entry: AI condition: every party member is more than 45 away (table entry 10).
 *
 * Game: calls battle_ai_all_party_beyond_45 and returns its answer. An entry of the condition
 *   table ai_tests, called with the slot and its member record.
 * In: the slot, the member record (as used).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_all_party_beyond_45_entry(int index) {
    /* Departure from the decomp: declared void there; retail leaves battle_ai_all_party_beyond_45's
     * result in r3 for the table caller (porting rules, 0x8008B5E0). */
    return battle_ai_all_party_beyond_45(index);
}
