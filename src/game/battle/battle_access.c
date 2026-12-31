/*
 * battle_access: the battle module's game-state interface (battle_access.h).
 *
 * Typed calls over the battle's slots, board, commands, phases, command ring and
 * Spirit, written for the live battles prototype (src/features/live_battle,
 * the development notes) and shaped as the architecture plan's game-state
 * interface, so a feature reaches the battle without naming retail addresses. None of
 * them is a retail function and nothing in the classic game calls them: with no add-on
 * using them the battle runs exactly as before. Each says which retail code it wraps;
 * where one repeats a few lines of a phase handler (battle_round_begin,
 * battle_action_prepare, battle_action_start) it repeats them exactly, so an action
 * started one at a time is set up as the round loop would have set it up.
 *
 * The records are the battle's own, at their retail layouts (decision 0010):
 *   battle_members[12]  the members (battle_data.h), host pointers
 *   battle_piece_tasks[12]  the piece tasks; the piece (battle_piece.h) is slot 0, host +0x28
 *   battle_character_tasks[14]  the character tasks; the battle object (battle_object.h) is slot 0
 *   battle_command_records      the command records, 0x20 bytes a slot
 *   battle_slots      the slots' motion records, 0x10 bytes a slot
 *   battle_setup      the board's placements from +0x18, 0x10 bytes a slot
 *   board_grid      the 11 by 11 board grid (0 free, 0x50 + slot a piece, 0x7C and
 *                     0x7D stage cells, 0x7F wall), and board_grid_empty its empty copy
 */

#include <stdio.h>
#include "battle_slot.h"
#include "battle_setup.h"
#include "camera_projection.h"
#include "render_state.h"
#include "battle_access.h"
#include "battle_data.h"
#include "battle_object.h"
#include "battle_piece.h"
#include "battle_resource.h"
#include "guest.h"
#include "task.h"
#include "widescreen_pin.h"
#include "battle_command.h"
#include "battle_party.h"
#include "magic_record.h"
#include "item_record.h"
#include "game_progress.h"
#include "main_mode.h"

extern char *magic_descriptions[];
extern char *item_descriptions[];

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;

/* The round fields of a member, as battle_phase_build_turn_order reads them. */
typedef struct AccessMemberRound {
    u8 pad_00[0x10];
    u32 flags_10;
    u8 pad_14[0x10];
    s16 current_24;
    s16 previous_26;
} AccessMemberRound;

/* A command record (battle_command_records), as battle_phase_build_turn_order reads it. */
/* A slot's motion record (battle_slots). */
/* A board placement (battle_setup +0x18): the cell, its world position, the facing. */
/* The battle's Spirit record (party_spirit). */

extern SkiesBattleMember *battle_members[];
extern SkiesTask *battle_piece_tasks[12];
extern SkiesTask *battle_character_tasks[];
extern BattleCommandRecord battle_command_records[];
extern BattleSlotMotion battle_slots[12];
extern BattleSetup battle_setup;
extern CameraProjection camera_projection;
extern s8 battle_turn_order[12];
extern s16 battle_slot_characters[];
extern u8 *board_grid;
extern BattleParty *party_spirit;
extern SkiesTask *command_ring_task;   /* the command ring task */
extern u8 party_derived_stats[];         /* the character table; +0x2D4 read by phase 2 */
extern u8 enemy_moves[];         /* the enemy actions, 0x24 bytes each */
extern s32 battle_selected_slot;
extern s32 battle_turn_slot;
extern u8 acting_battle_slot;
extern s8 battle_turn_index;
extern s32 current_battle_phase_step;
extern s32 current_battle_phase;
extern u8 battle_round_counter;
extern s32 battle_initiative;
extern s32 battle_mode_state;
extern s32 main_mode;
extern void *battle_results_state;
extern s16 battle_turn_wait_bits;
extern s16 battle_step_wait_bits;
extern s16 battle_slot_wait_bits;

extern int battle_slot_is_able(int index_wide);
extern u8 *sound_effect_play(s32 priority, int index, int variant);
extern float battle_character_height_above_position(int id_wide, Vec3f *output);
extern int battle_party_slot_record_value_1c(int index_wide);
extern s8 moon_stones_owned_mask(void);
extern s32 battle_piece_touches(s32 index, s32 otherIndex);
extern s32 battle_piece_try_move_footprint(BattlePiece *piece, int x_wide, int y_wide, int slot_wide);
extern void battle_piece_trace_path(BattlePiece *piece, int slot_wide);
extern void battle_slot_state_change(int index, int value);
extern void battle_slot_pick_idle_state(int index_wide, s32 mode);
extern int battle_slot_readiness_filter(int index, int mode);
extern s32 battle_ai_assign_enemy_command(s32 slot);
extern void battle_menu_tasks_finish(void);
extern void battle_command_menu_open(void);
extern s32 battle_resources_ready(void);
extern int battle_state_word_68_is_zero(void);
extern void battle_id_table_add(int id_wide);
extern void battle_command_weapon_attack(void *object);
extern void battle_slot_task_targeted_interaction(void *object);
extern void battle_slot_apply_command_to_target(int index_wide);
extern void battle_slot_apply_pending_effect(int index_wide, int hit_kind_wide);
extern void battle_effect_apply_to_slot(int index, int hit_kind_wide, int target_value);
extern s32 battle_board_restore_footprint(s32 slot);

/* Piece task callbacks, for traces. */
extern void battle_piece_task_idle_forward();
extern void battle_slot_task_two_state_step();
extern void battle_piece_task_idle_forward_twin();
extern void battle_slot_task_state13_then_release();
extern void battle_piece_task_mode_gate();
extern void battle_slot_task_paired_action();
extern void battle_slot_task_interaction();
extern void battle_piece_task_wait_then_callback();
extern void battle_piece_task_two_stage();
extern void battle_piece_task_reset_then_reapply();
extern void battle_piece_task_reapply_then_release();
extern void battle_slot_task_wait_then_interaction();
extern void battle_slot_task_two_mode_operation();
extern void battle_slot_task_paired_interaction();
extern void battle_slot_task_flee();
extern void battle_slot_task_choose_action();
extern void battle_slot_task_after_state16();
extern void battle_slot_candidate_step();
extern void battle_slot_callback_routing();
extern void battle_piece_task_wait_and_rebuild();
extern void battle_piece_task_pick_move_cell();
extern void battle_piece_task_move();
extern void battle_piece_task_idle_then_release();
extern void battle_piece_task_idle();
extern void battle_party_command_dispatch();
extern void battle_command_vyse_special_second();
extern void battle_command_vyse_special_first();
extern void battle_command_run();
extern void battle_command_magic_and_smove();
extern void battle_command_items();
extern void battle_command_guard_twin();
extern void battle_command_guard();
extern void battle_command_focus();
extern void battle_action_object_advance();
static const struct { void *function; const char *name; } callback_names[] = {
    {(void *)battle_piece_task_idle_forward, "battle_piece_task_idle_forward"},
    {(void *)battle_slot_task_two_state_step, "battle_slot_task_two_state_step"},
    {(void *)battle_piece_task_idle_forward_twin, "battle_piece_task_idle_forward_twin"},
    {(void *)battle_slot_task_state13_then_release, "battle_slot_task_state13_then_release"},
    {(void *)battle_piece_task_mode_gate, "battle_piece_task_mode_gate"},
    {(void *)battle_slot_task_paired_action, "battle_slot_task_paired_action"},
    {(void *)battle_slot_task_interaction, "battle_slot_task_interaction"},
    {(void *)battle_piece_task_wait_then_callback, "battle_piece_task_wait_then_callback"},
    {(void *)battle_piece_task_two_stage, "battle_piece_task_two_stage"},
    {(void *)battle_piece_task_reset_then_reapply, "battle_piece_task_reset_then_reapply"},
    {(void *)battle_piece_task_reapply_then_release, "battle_piece_task_reapply_then_release"},
    {(void *)battle_slot_task_wait_then_interaction, "battle_slot_task_wait_then_interaction"},
    {(void *)battle_slot_task_two_mode_operation, "battle_slot_task_two_mode_operation"},
    {(void *)battle_slot_task_targeted_interaction, "battle_slot_task_targeted_interaction"},
    {(void *)battle_slot_task_paired_interaction, "battle_slot_task_paired_interaction"},
    {(void *)battle_slot_task_flee, "battle_slot_task_flee"},
    {(void *)battle_slot_task_choose_action, "battle_slot_task_choose_action"},
    {(void *)battle_slot_task_after_state16, "battle_slot_task_after_state16"},
    {(void *)battle_slot_candidate_step, "battle_slot_candidate_step"},
    {(void *)battle_slot_callback_routing, "battle_slot_callback_routing"},
    {(void *)battle_piece_task_wait_and_rebuild, "battle_piece_task_wait_and_rebuild"},
    {(void *)battle_piece_task_pick_move_cell, "battle_piece_task_pick_move_cell"},
    {(void *)battle_piece_task_move, "battle_piece_task_move"},
    {(void *)battle_piece_task_idle_then_release, "battle_piece_task_idle_then_release"},
    {(void *)battle_piece_task_idle, "battle_piece_task_idle"},
    {(void *)battle_party_command_dispatch, "battle_party_command_dispatch"},
    {(void *)battle_command_weapon_attack, "battle_command_weapon_attack"},
    {(void *)battle_command_vyse_special_second, "battle_command_vyse_special_second"},
    {(void *)battle_command_vyse_special_first, "battle_command_vyse_special_first"},
    {(void *)battle_command_run, "battle_command_run"},
    {(void *)battle_command_magic_and_smove, "battle_command_magic_and_smove"},
    {(void *)battle_command_items, "battle_command_items"},
    {(void *)battle_command_guard_twin, "battle_command_guard_twin"},
    {(void *)battle_command_guard, "battle_command_guard"},
    {(void *)battle_command_focus, "battle_command_focus"},
    {(void *)battle_action_object_advance, "battle_action_object_advance"},
};

static int valid(int slot) {
    return slot >= 0 && slot < BATTLE_SLOTS;
}

static SkiesBattleMember *member(int slot) {
    return valid(slot) ? battle_members[slot] : 0;
}

static BattlePiece *piece(int slot) {
    if (!valid(slot) || battle_piece_tasks[slot] == 0) {
        return 0;
    }
    return (BattlePiece *)battle_piece_tasks[slot]->slots[0];
}

/* The battle object of a slot's character: the character task whose state's first
 * byte is the slot (as battle_character_find_by_id_or_first finds it, without its fall-back to slot 0). */
static BattleObject *character(int slot) {
    int i;

    for (i = 0; i < 14; i++) {
        BattleObject *object;

        if (battle_character_tasks[i] == 0) {
            continue;
        }
        object = (BattleObject *)battle_character_tasks[i]->slots[0];
        if (object != 0 && object->state != 0 && object->state->slot == slot) {
            return object;
        }
    }
    return 0;
}

/* The model's position, retail +0x1C (x, y, z), and its turn about y, +0x2C. */
static f32 *character_position(BattleObject *object) {
    return &object->ref.position.x;
}

static s32 *character_yaw(BattleObject *object) {
    return &object->ref.rotation[1];
}

/* --- slots --- */

int battle_slot_present(int slot) {
    return valid(slot) && battle_slot_is_able(slot) != 0;
}

/* The flags battle_phase_command_entry skips a member for: 0x100, 0x400, 0x800 (confused),
 * 0x1000, 0x2000 (gone) and 0x4000. */
int battle_slot_able(int slot) {
    return battle_slot_present(slot) && (member(slot)->status & 0x6D00) == 0;
}

/* The flags battle_phase_build_turn_order skips an enemy's script for. */
int battle_enemy_able(int slot) {
    return battle_slot_present(slot) && (member(slot)->status & 0x6500) == 0;
}

/* Quick: the halfword the order builder keys on (member +0x88). */
int battle_slot_quick(int slot) {
    return member(slot) != 0 ? member(slot)->stats[4] : 0;
}

int battle_slot_hp(int slot, int *maximum) {
    SkiesBattleMember *m = member(slot);

    if (maximum != 0) {
        *maximum = m != 0 ? m->hp_max : 0;
    }
    return m != 0 ? m->hp : 0;
}

int battle_slot_size(int slot) {
    return member(slot) != 0 && member(slot)->width > 0 ? member(slot)->width : 1;
}

int battle_slot_character(int slot) {
    return valid(slot) ? battle_slot_characters[slot] : -1;
}

/* The counterattack chance battle_slot_try_status_on_target rolls against (member +0xB4). */
int battle_slot_counter_chance(int slot) {
    return member(slot) != 0 ? member(slot)->counter_chance : 0;
}

unsigned int battle_slot_flags(int slot) {
    return member(slot) != 0 ? member(slot)->status : 0;
}

/* The guard bit (member +0x1C bit 0): the damage code halves a hit on a member that has
 * it (battle_roll_scaled_amount), and the upkeep clears it each round. */
void battle_slot_set_guard(int slot, int guarding) {
    if (member(slot) == 0) {
        return;
    }
    if (guarding) {
        member(slot)->status |= 1;
    } else {
        member(slot)->status &= ~1u;
    }
}

static const char *const party_names[] = {"Vyse", "Aika", "Fina", "Drachma", "Enrique", "Gilder"};

/* A printable copy of a fixed-length name, or 0 when it is not plain text. */
static const char *plain_name(const u8 *source, int length, char *out) {
    int i;

    for (i = 0; i < length && source[i] != 0 && source[i] != 0xFF; i++) {
        if (source[i] < 0x20 || source[i] > 0x7E) {
            return 0;
        }
        out[i] = (char)source[i];
    }
    out[i] = 0;
    return i > 0 ? out : 0;
}

const char *battle_slot_name(int slot) {
    static char names[BATTLE_SLOTS][0x16];
    SkiesBattleMember *m = member(slot);
    int kind = battle_slot_character(slot);

    if (m == 0) {
        return "";
    }
    if (slot < BATTLE_PARTY_SLOTS) {
        return kind >= 0 && kind < 6 ? party_names[kind] : "party";
    }
    if (m->config != 0) {
        const SkiesEnemyConfig *config = (const SkiesEnemyConfig *)HOST(m->config);
        const char *name = plain_name((const u8 *)config->name_00, 0x15, names[slot]);
        if (name != 0) {
            return name;
        }
    }
    /* The config's name is the Japanese one (SJIS), so most enemies come here: name
     * them by slot. */
    names[slot][0] = 'e';
    names[slot][1] = 'n';
    names[slot][2] = 'e';
    names[slot][3] = 'm';
    names[slot][4] = 'y';
    names[slot][5] = ' ';
    names[slot][6] = slot >= 10 ? '1' : (char)('0' + slot);
    names[slot][7] = slot >= 10 ? (char)('0' + slot - 10) : 0;
    names[slot][8] = 0;
    return names[slot];
}

/* --- where everyone stands --- */

int battle_slot_position(int slot, float *x, float *z) {
    BattleObject *object = character(slot);

    if (object == 0) {
        return 0;
    }
    *x = character_position(object)[0];
    *z = character_position(object)[2];
    return 1;
}

/* How far the 4:3 picture reaches to each side and up from its middle, a unit ahead of the camera.
 * The game's field of view (60 degrees in battle) is the angle across the picture, not up it:
 * camera_projection.scale is half the width over its half-angle's tangent. The projection then
 * stretches the picture sideways (projection_state.aspect_x, 1.1). */
void battle_picture_slopes(float *across, float *up) {
    *across = camera_projection.width * 0.5f / (camera_projection.scale * projection_state.aspect_x);
    *up = camera_projection.height * 0.5f / (camera_projection.scale * projection_state.aspect_y);
}

/* Puts a slot's model at x, z facing `yaw`, and its board placement with it, so that
 * whatever the battle later starts from the placement (an action's first motion copies
 * it into the model, battle_character_motion_task's state 3) starts where the model
 * stands. The walk motion has a target of its own, which battle_actor_move_finished steps
 * the model to each time the motion comes round: it goes with the place too, or the walker is
 * set back to where the last classic move ended. The grid of who stands where (battle_character_mark_grid_cells) follows the
 * model on the next frame by itself. */
void battle_slot_place(int slot, float x, float z, int yaw) {
    BattleObject *object = character(slot);

    if (!valid(slot)) {
        return;
    }
    battle_setup.slots[slot].x = x;
    battle_setup.slots[slot].z = z;
    battle_setup.slots[slot].facing = yaw & 0xFFFF;
    if (object != 0) {
        character_position(object)[0] = x;
        character_position(object)[2] = z;
        *character_yaw(object) = yaw & 0xFFFF;
        if (object->state != 0) {
            object->state->move_target[0] = x;
            object->state->move_target[2] = z;
        }
    }
}

int battle_slot_cell(int slot, int *x, int *y) {
    BattlePiece *p = piece(slot);

    if (p == 0) {
        return 0;
    }
    *x = p->x_0C;
    *y = p->y_0D;
    return 1;
}

static int grid(int x, int y) {
    if (board_grid == 0 || x < 0 || x > 10 || y < 0 || y > 10) {
        return 0x7F;
    }
    return board_grid[x + y * 11];
}

int battle_board_cell_blocked(int x, int y) {
    int cell = grid(x, y);

    return cell == 0x7C || cell == 0x7D || cell == 0x7F;
}

/* Whether a slot's footprint fits with its corner at x, y: every cell inside the walls
 * and free or the slot's own (battle_piece_try_move_footprint tests only the other pieces). */
int battle_board_fits(int slot, int x, int y) {
    int size = battle_slot_size(slot);
    int i;
    int j;

    for (i = 0; i < size; i++) {
        for (j = 0; j < size; j++) {
            int cell = grid(x + i, y + j);

            if (cell != 0 && cell != 0x50 + slot) {
                return 0;
            }
        }
    }
    return 1;
}

/* Moves a slot's piece to the cell x, y as one step of a walk does (the weapon attack's
 * states 2 and 3): battle_piece_try_move_footprint stamps the footprint there and battle_piece_trace_path gives the
 * cells it left back to the board. Returns 0, changing nothing, when it does not fit. */
int battle_board_move_piece(int slot, int x, int y) {
    BattlePiece *p = piece(slot);

    if (p == 0 || !battle_board_fits(slot, x, y)) {
        return 0;
    }
    if (p->x_0C == x && p->y_0D == y) {
        return 1;
    }
    if (battle_piece_try_move_footprint(p, x, y, slot) == 0) {
        return 0;
    }
    battle_piece_trace_path(p, slot);
    return 1;
}

int battle_slot_touches(int slot, int target) {
    return battle_slot_present(slot) && battle_slot_present(target) && battle_piece_touches(slot, target) != 0;
}

/* Motion 4 is the walk (the weapon attack's state 2); battle_slot_pick_idle_state mode 0 is idle. */
void battle_slot_walk(int slot, int walking) {
    if (!battle_slot_present(slot) || battle_piece_tasks[slot] == 0) {
        return;
    }
    if (walking) {
        battle_slot_state_change(slot, 4);
    } else {
        battle_slot_pick_idle_state(slot, 0);
    }
}

int battle_slot_settled(int slot) {
    return battle_slot_present(slot) && battle_slot_readiness_filter(slot, 0) > 0;
}

/* --- commands --- */

void battle_command_set(int slot, int kind, int value, int target) {
    if (!valid(slot)) {
        return;
    }
    battle_command_records[slot].kind = kind;
    battle_command_records[slot].value = (s16)value;
    battle_command_records[slot].target = (s8)target;
}

int battle_command_kind(int slot) {
    return valid(slot) ? battle_command_records[slot].kind : BATTLE_COMMAND_NONE;
}

int battle_command_value(int slot) {
    return valid(slot) ? battle_command_records[slot].value : -1;
}

int battle_command_target(int slot) {
    return valid(slot) ? battle_command_records[slot].target : -1;
}

/* The enemy's script (battle_ai_assign_enemy_command) fills its command record: the kind,
 * the move and the target its picker chose. */
int battle_enemy_choose(int slot) {
    if (!battle_enemy_able(slot) || slot < BATTLE_PARTY_SLOTS) {
        return BATTLE_COMMAND_NONE;
    }
    battle_command_records[slot].kind = battle_ai_assign_enemy_command(slot);
    return battle_command_records[slot].kind;
}

/* An enemy action's record is enemy_moves[move + 0x24] (battle_action_dispatch) and a spell's
 * magic_records[move]; both start with the move's name, by the look of the bytes before
 * their flags (+0x15, +0x16). A name that is not plain text gives the kind instead. */
const char *battle_enemy_move_name(int slot) {
    static char name[0x16];
    const char *found = 0;

    if (!valid(slot)) {
        return "";
    }
    switch (battle_command_records[slot].kind) {
    case BATTLE_COMMAND_ATTACK:
        return "Attack";
    case BATTLE_COMMAND_GUARD:
        return "Guard";
    case BATTLE_COMMAND_RUN:
        return "Run";
    case BATTLE_COMMAND_ENEMY_ACTION:
        found = plain_name(enemy_moves + (battle_command_records[slot].value + 0x24) * 0x24, 0x15, name);
        return found != 0 ? found : "Special";
    case BATTLE_COMMAND_MAGIC:
        found = plain_name((const u8 *)magic_records[battle_command_records[slot].value].name, 0x14, name);
        return found != 0 ? found : "Magic";
    }
    return "";
}

/* --- phases and actions --- */

/* battle_mode_state_machine state 5 runs the phase table. */
int battle_running(void) {
    return battle_mode_state == 5;
}

/* The battle's mode is the one that runs, or its results screens are up: the field's mode shows those
 * (battle_results_begin), and their block is there from then until they have ended. */
int battle_mode_on(void) {
    return main_mode == MAIN_MODE_BATTLE || battle_results_state != NULL;
}

int battle_phase(void) {
    return current_battle_phase;
}

int battle_phase_step(void) {
    return current_battle_phase_step;
}

void battle_phase_set(int phase, int step) {
    current_battle_phase = phase;
    current_battle_phase_step = step;
}

int battle_start_mode(void) {
    return battle_initiative;
}

int battle_round_number(void) {
    return battle_round_counter;
}

/* What the order builder (battle_state_word_68_is_zero) and the after-action phase (battle_resources_ready) wait for. */
int battle_loaders_idle(void) {
    return battle_state_word_68_is_zero() != 0 && battle_resources_ready() == 1;
}

/* The first half of that: no file is being loaded for a battle action. Effects may still hold theirs. */
int battle_loader_unclaimed(void) {
    return battle_state_word_68_is_zero() != 0;
}

/* For traces: the MLD files referenced (battle_mld_references, id and count), which
 * battle_resources_pending_total sums, written to `out`. */
void battle_mld_references_trace(char *out, int size) {
    extern void *battle_mld_references;
    BattleMldReference *node = (BattleMldReference *)battle_mld_references;
    int used = 0;

    out[0] = 0;
    for (; node != 0 && used < size - 24; node = node->next_10) {
        if (node->id_00 > 0 && node->count_04 > 0) {
            used += snprintf(out + used, (size_t)(size - used), " %d:%d", node->id_00, node->count_04);
        }
    }
}

/* For traces: what battle_loaders_idle waits on. `busy` has bit 0 for the claim word at
 * the globals' +0x68, bit 1 + slot for a slot whose status window is busy, and 0x10000
 * for an MLD file still referenced (battle_resources_pending_total), which
 * battle_resources_ready tests; then battle_resources_ready and the phase. */
void battle_loaders_trace(int *busy, int *resources_ready, int *phase) {
    extern s16 battle_slot_activity_mode(int index_wide);
    extern s16 battle_resources_pending_total(s32 unused);
    int i;

    *busy = !battle_state_word_68_is_zero();
    for (i = 0; i < 12; i++) {
        if (battle_slot_activity_mode(i) == 3) {
            *busy |= 2 << i;
        }
    }
    if (battle_resources_pending_total(1) != 0) {
        *busy |= 0x10000;
    }
    *resources_ready = battle_resources_ready();
    *phase = (int)current_battle_phase;
}

int battle_acting_slot(void) {
    return (s8)acting_battle_slot;
}

/* The per-round part of battle_phase_build_turn_order: the round flags of every member,
 * the party's statuses restored from their sources, and the order builder's read of the
 * character table. It runs once a round there, before the order is sorted. */
void battle_round_begin(void) {
    s32 slot;
    s32 j;

    battle_selected_slot = (s8)party_derived_stats[0x2D4];
    for (slot = 0; slot <= 11; slot++) {
        SkiesBattleMember *m = battle_members[slot];

        if (battle_slot_is_able(slot) != 0) {
            AccessMemberRound *round = (AccessMemberRound *)m;

            round->flags_10 &= 0xFFFD1EFC;
            round->previous_26 = round->current_24;
            round->current_24 = 0;
        }
        if (m == 0 || slot > 3) {
            continue;
        }
        m->status &= 0xFFFCFFB3;
        if (m->base_flags_20 & 0x8) m->status |= 0x8;
        if (m->base_flags_20 & 0x10000) m->status |= 0x10000;
        if (m->base_flags_20 & 0x4) m->status |= 0x4;
        if (m->base_flags_20 & 0x10) m->status |= 0x10;
        if (m->base_flags_20 & 0x40) {
            m->status |= 0x40;
            for (j = 0; j < 16; j++) {
                m->resistances[j] = 0;
            }
        }
        if (m->base_flags_20 & 0x40000) {
            m->status |= 0x40000;
            m->state = m->base_state;
        }
        if (m->base_flags_20 & 0x20000) m->status |= 0x20000;
    }
}

/* The per-command part of battle_phase_build_turn_order, for one slot: a confused member
 * attacks, the command is remembered for the ring (+0x10..+0x1C), and the party's items
 * and spells are booked as the order builder books them before the round plays (an item
 * battle_id_table_add puts back in the bag for its use to take, a spell counted at +0xFE). */
void battle_action_prepare(int slot) {
    BattleCommandRecord *command = &battle_command_records[slot];
    SkiesBattleMember *m = member(slot);

    if (m == 0) {
        return;
    }
    if ((m->status & 0x800) != 0) {
        command->kind = BATTLE_COMMAND_ATTACK;
    }
    switch (command->kind) {
    case 3:
        command->prior_kind = command->kind;
        command->prior_target = command->target;
        break;
    case 1:
    case 2:
    case 8:
        command->prior_kind = command->kind;
        command->prior_value = command->value;
        command->prior_target = command->target;
        break;
    case 5:
        command->prior_kind = command->kind;
        command->item_value = command->value;
        command->item_target = command->target;
        break;
    case 0:
    case 4:
    case 6:
        command->prior_kind = command->kind;
        break;
    }
    if (slot > 3) {
        return;
    }
    switch (command->kind) {
    case 5:
        if (command->value != -1 && item_records[command->value - 0xF0].value_14 != 0) {
            battle_id_table_add(command->value);
        }
        break;
    case 1:
        m->mp++;
        break;
    }
}

/* An order of one: battle_phase_start_acting_slot then runs `slot`'s command as it runs any
 * slot's in a round (phases 3, 4 and 5), and phase 5, finding no next slot, goes to the
 * upkeep (phase 6), which a caller that wants no upkeep turns back. */
void battle_action_start(int slot) {
    int i;

    for (i = 0; i < 12; i++) {
        battle_turn_order[i] = -1;
    }
    battle_turn_order[0] = (s8)slot;
    battle_turn_index = 0;
    current_battle_phase = BATTLE_PHASE_START_ACTION;
    current_battle_phase_step = 0;
}

/* A party member's Attack that finds itself in reach swings from where it stands: the
 * weapon attack planned a walk (state 1 or 2, before its first step is stamped), and
 * state 10 is its own "no path" branch, which swings at once (battle_command_weapon_attack). */
int battle_strike_in_place(int slot) {
    SkiesTask *task = valid(slot) ? battle_piece_tasks[slot] : 0;

    if (task == 0 || task->callback != (void *)battle_command_weapon_attack) {
        return 0;
    }
    if (task->state == 1 || task->state == 2) {
        task->state = 10;
        return 1;
    }
    return 0;
}

/* The piece task's callback and state (for traces): -1 without one. */
int battle_piece_task_state(int slot, void **callback) {
    SkiesTask *task = valid(slot) ? battle_piece_tasks[slot] : 0;

    if (callback != 0) {
        *callback = task != 0 ? (void *)task->callback : 0;
    }
    return task != 0 ? task->state : -1;
}

/* The waits of phases 3 and 5 (for traces): battle_turn_wait_bits (slots whose turn waits, a bit
 * each), battle_step_wait_bits and battle_slot_wait_bits, and the acting piece's result flags (+0x04 of its
 * state, which phases 3 and 4 read). */
void battle_waits(int *slots_waiting, int *wait_76, int *wait_78, int *acting_flags) {
    s8 acting = (s8)acting_battle_slot;
    BattlePiece *p = piece(acting);

    *slots_waiting = battle_turn_wait_bits & 0xFFFF;
    *wait_76 = battle_step_wait_bits;
    *wait_78 = battle_slot_wait_bits;
    *acting_flags = p != 0 ? (int)p->flags_04 : -1;
}

/* The name of a piece task's callback, for traces ("?" for one not in the table). */
const char *battle_task_callback_name(void *callback) {
    int i;

    if (callback == 0) {
        return "none";
    }
    for (i = 0; i < (int)(sizeof(callback_names) / sizeof(callback_names[0])); i++) {
        if (callback_names[i].function == callback) {
            return callback_names[i].name;
        }
    }
    return "?";
}

/* The slot's character's owner task word (state +0x1DC, a guest address): the motion code
 * sets the ready byte only for a character that has one. -1 without a character. For traces. */
long battle_slot_owner_task(int slot) {
    BattleObject *object = character(slot);

    if (object == 0 || object->state == 0) {
        return -1;
    }
    return (long)object->state->owner_1DC;
}

/* The slot's motion record's ready byte (+0x09, which battle_slot_readiness_filter reads),
 * for traces. */
int battle_slot_motion_ready(int slot) {
    return valid(slot) ? battle_slots[slot].ready : 0;
}

/* For traces: the slot's motion record state (+0x00), its ready byte (+0x09), and the
 * state its character is in (the character state's +0x06, which
 * battle_slot_readiness_filter compares with the motion asked for); -1 for each that has
 * no record or character. */
void battle_slot_motion_trace(int slot, int *motion, int *ready, int *character_state) {
    BattleObject *object = character(slot);

    *motion = valid(slot) ? battle_slots[slot].state : -1;
    *ready = valid(slot) ? battle_slots[slot].ready : -1;
    *character_state = object != 0 && object->state != 0 ? object->state->event : -1;
}

/* For traces: the slot's character's +0xEC and +0xF0 flags, its +0x134 (set when its
 * motion has ended, which battle_actor_may_start_action reads), the step of its event's
 * handler (+0x12) and the character a hit reaction waits for (+0x48); -1 for each with no
 * character. */
void battle_slot_character_trace(int slot, int *flags_ec, int *flags_f0, int *progress, int *step, int *waits_for) {
    BattleObject *object = valid(slot) ? character(slot) : 0;
    BattleState *state = object != 0 ? object->state : 0;

    *flags_ec = state != 0 ? (int)state->flags_EC : -1;
    *flags_f0 = state != 0 ? (int)state->flags_F0 : -1;
    *progress = state != 0 ? (int)state->action_ended : -1;
    *step = state != 0 ? state->event_step : -1;
    *waits_for = state != 0 ? state->reaction_waits_for : -1;
}

int battle_character_switch_event_by_id(int value_wide, int event_wide, s32 argument);

/* Cuts the swing the slot's character is playing: its event (state +0x06, the selector
 * the traces read) switched to 2, the idle event, which takes up the motion record's next
 * request about 8 frames later. A character playing a motion reads its record only once
 * the motion ends: the second pass's first deck run asked for a swing over a swing's tail
 * and the character played the tail out first (frames 12404 to 12425). The registry finds
 * a character by its state's first byte, which is its slot. Bit 0 of the state's +0xEC,
 * which battle_actor_may_start_action needs, is set as the swing's own end would leave
 * it. Only for a party member's swing: a character cut out of a hit reaction (state 11)
 * took no request up again, even with that bit set (the deck enemy from frame 13559 of
 * the second pass's runs). Returns 1 when it switched. */
int battle_slot_cut_motion(int slot) {
    BattleObject *object = valid(slot) ? character(slot) : 0;

    if (object == 0 || object->state == 0) {
        return 0;
    }
    object->state->flags_EC |= 1;
    return battle_character_switch_event_by_id(slot, 2, slot);
}

/* Clears the slot's motion record's ready byte, which the motion sets again when it ends. */
void battle_slot_clear_motion_ready(int slot) {
    if (valid(slot)) {
        battle_slots[slot].ready = 0;
    }
}

/* Gives an idle or walking character (event 2 or 6) back bit 0 of its state's +0xEC,
 * which a hit reaction clears (battle_character_apply_mode_by_id) and
 * battle_actor_may_start_action needs while the motion playing has not ended (+0x134
 * clear): a character whose reaction ended by itself, with no swing played since, keeps
 * it clear, and the next classic action it takes never starts its motion (the deck
 * enemy's third Burst in the second pass's runs sat in phase 4, task state 1), nor, from
 * a walk, the next swing (Enrique and Vyse after enemy 6's Magic in the s35-sail runs).
 * Returns 1 when it set it. */
int battle_slot_enable_actions(int slot) {
    BattleObject *object = valid(slot) ? character(slot) : 0;

    if (object == 0 || object->state == 0 ||
        (object->state->event != 2 && object->state->event != 6) ||
        (object->state->flags_EC & 1) != 0) {
        return 0;
    }
    object->state->flags_EC |= 1;
    return 1;
}


/* The idle events: 2, and 7, the stance a character whose slot data has flag 0x8000 (the
 * alternate idle states 1 and 3 battle_slot_pick_idle_state picks) idles in: enemy 5 at
 * 30 of 177 HP in the second pass's s35-sail runs idled in event 7 with record 1. */
static int idle_event(int selector) {
    return selector == 2 || selector == 7;
}

/* Settles an idle character (event 2 or 7, its record an idle state, 0 to 3) whose ready byte
 * is clear, as a motion that had ended would leave it: a classic action's
 * battle_action_object_advance waits in its state 1 for battle_slot_readiness_filter(slot,
 * 0), and a swing whose end the idle event took over left the byte clear for good (the
 * deck enemy's second Burst in the second pass's runs, frame 13142). Returns 1 when it set
 * it. */
int battle_slot_settle_idle(int slot) {
    BattleObject *object = valid(slot) ? character(slot) : 0;

    if (object == 0 || object->state == 0 || !idle_event(object->state->event) ||
        battle_slots[slot].state < 0 || battle_slots[slot].state > 3 || battle_slots[slot].ready != 0) {
        return 0;
    }
    battle_slots[slot].ready = 1;
    return 1;
}

/* Whether the slot's character is idle (event 2, or 7) with its motion record asking for
 * an idle state (0 to 3) and the ready byte clear: what battle_slot_settle_idle settles. */
int battle_slot_idle_unready(int slot) {
    BattleObject *object = valid(slot) ? character(slot) : 0;

    return object != 0 && object->state != 0 && idle_event(object->state->event) &&
           battle_slots[slot].state >= 0 && battle_slots[slot].state <= 3 && battle_slots[slot].ready == 0;
}

/* Takes a swing left in the slot's motion record out of it while its character is in a
 * hit reaction (state 11), which takes no request up: the record back to the idle state
 * with the ready byte set, as a reaction's own end leaves it. A request left there was
 * played once the reaction ended, even in the middle of a classic action, whose hit then
 * started the game's own counter (Aika's finisher on enemy 6 during enemy 5's Call Allies
 * in the second pass's s35-sail runs: enemy 6's bit in battle_slot_wait_bits held phase 5 for good). */
void battle_slot_cancel_request(int slot) {
    if (!battle_slot_present(slot) || battle_piece_tasks[slot] == 0) {
        return;
    }
    battle_slot_pick_idle_state(slot, 2);
    battle_slots[slot].ready = 1;
}

/* The character a slot's hit reaction waits for, or -1 when it is not waiting. A hit
 * reaction (event 0x0B, whose handler is battle_party_character_task, 0x8001A4F0, for
 * party and enemies alike; it runs event 0x20 too) holds its pose in its states 2, 8 and 11 until
 * battle_input_selected_object_ready: until the character named at the state's +0x48 (the
 * switch's value, the one that struck it) has its +0x134 set, which a character's action
 * sets when it ends. */
int battle_slot_reaction_waits_for(int slot) {
    BattleObject *object = valid(slot) ? character(slot) : 0;
    BattleState *state = object != 0 ? object->state : 0;
    s16 step;
    s8 other;

    if (state == 0 || (state->event != 0x0B && state->event != 0x20) || state->event_handler != 0x8001A4F0u) {
        return -1;
    }
    step = state->event_step; /* +0x12 */
    other = state->reaction_waits_for;
    if ((step != 2 && step != 8 && step != 11) || other == state->slot) {
        return -1;
    }
    return other;
}

/* The slots whose hit reaction has been told to stop waiting, a bit each (battle_slot_release_hold). */
static unsigned holds_released;

/* Ends a slot's wait in its hit reaction (battle_slot_reaction_waits_for): the next time the
 * reaction asks battle_input_selected_object_ready it hears that its striker is ready, so it plays
 * on to its end and takes up its motion record as when its striker's action had ended. Live
 * battles need it because a striker no longer ends its action before the next blow: in the second
 * pass's deck runs the enemy's counter left Vyse waiting for the enemy, and a blow on the enemy
 * left it waiting for Vyse, so neither reaction ever ended and the enemy's next Burst waited for
 * it (frame 12933 to the end of the run). The striker's name at +0x48 stays: until 2026-12-23 the
 * reaction was made to name the character itself there, which the game also takes as ready, and
 * four of the enemy's swings that followed hit the enemy. Returns 1 when it ended a wait. */
int battle_slot_release_hold(int slot) {
    if (battle_slot_reaction_waits_for(slot) < 0) {
        return 0;
    }
    holds_released |= 1u << slot;
    return 1;
}

/* Whether the slot's hit reaction was told to stop waiting; asked by the wait itself
 * (battle_input_selected_object_ready), which takes the word once. */
int battle_slot_hold_released(int slot) {
    unsigned bit = valid(slot) ? 1u << slot : 0;
    int released = (holds_released & bit) != 0;

    holds_released &= ~bit;
    return released;
}

/* Lets go of the busy flag a cut-off hit reaction leaves (state +0xF0, 0x80000). Only the
 * reaction's handler (battle_party_character_task, 0x8001A4F0) sets it, each frame until its
 * wait for the striker ends, and only it clears it; battle_actor_may_start_action refuses
 * every action, idling included, while it is set. A blow that puts the character in another
 * event during that wait leaves it set for good: Vyse's counter took the deck enemy from its
 * reaction (event 0x0B) to event 0x0D at frame 19089, that event ended at 19131, and the
 * enemy's next Burst waited for it from 19572 on. Only once the event that took over has
 * ended (+0x134). Returns 1 when it cleared it. */
int battle_slot_release_busy(int slot) {
    BattleObject *object = valid(slot) ? character(slot) : 0;
    BattleState *state = object != 0 ? object->state : 0;

    if (state == 0 || state->event_handler == 0x8001A4F0u || state->action_ended == 0 ||
        (state->flags_F0 & 0x80000) == 0) {
        return 0;
    }
    state->flags_F0 &= ~0x80000u;
    return 1;
}

/* The fields of an attached effect's 0x1C0-byte record (battle_attached_effect_model_task,
 * retail layout; effect_render.c's BattleAttachedEffectModelTaskStateView) that the light hits read. */
typedef struct AccessAttachedEffect {
    s16 frame_00;
    s16 count_02;
    GuestPtr context_04;          /* the owner's task */
    unsigned char pad_08[0x28];
    unsigned short control_flags_30; /* 0x8000: starts on the partner's reaction */
    unsigned char pad_32[0x18A];
    int partner_1BC;              /* the partner's reaction, latched */
} AccessAttachedEffect;

_Static_assert(__builtin_offsetof(AccessAttachedEffect, control_flags_30) == 0x30, "record +0x30");
_Static_assert(__builtin_offsetof(AccessAttachedEffect, partner_1BC) == 0x1BC, "record +0x1BC");

extern void battle_attached_effect_model_task();
extern SkiesTaskRoot task_scheduler_root;

/* Ends the slot's swing effects that wait for their target's reaction. An effect a
 * character's motion attaches (battle_attached_effect_model_task) latches at +0x1BC the
 * moment the character it aims at (its owner's +0x48) is in a hit reaction or a dodge
 * (battle_character_partner_property, events 0x0B and 0x20): one without flag 0x8000
 * plays until then and fades out, one with it waits for it to start. Each holds its MLD
 * file until it ends, and battle_resources_ready waits for every MLD file to be let go, so
 * a light blow that starts no reaction (a quiet blow, one the mode landed itself, a
 * dropped swing) kept its effects, and every classic action and bell after them, waiting
 * for good: Enrique's second swing in the second pass's s35-sail runs, from frame 15454.
 * With `landed`, the reaction is taken as come (the effects play on as on a reaction);
 * without, the effects still waiting to start are ended. Returns how many it changed. */
int battle_slot_end_swing_effects(int slot, int landed) {
    SkiesTask *owner = 0;
    SkiesTask *task;
    BattleObject *object = valid(slot) ? character(slot) : 0;
    int i;
    int changed = 0;

    if (object == 0) {
        return 0;
    }
    for (i = 0; i < 14; i++) {
        if (battle_character_tasks[i] != 0 && battle_character_tasks[i]->slots[0] == (void *)object) {
            owner = battle_character_tasks[i];
        }
    }
    if (owner == 0) {
        return 0;
    }
    for (task = &task_scheduler_root.sentinel_10; (task = task->next) != 0;) {
        BattleObject *payload;
        AccessAttachedEffect *effect;

        if (task->callback != (void *)battle_attached_effect_model_task || (task->flags & 0x40) != 0 ||
            task->state >= 0xF9) {
            continue;
        }
        payload = (BattleObject *)task->slots[0];
        effect = payload != 0 ? (AccessAttachedEffect *)payload->state : 0;
        if (effect == 0 || HOST(effect->context_04) != (void *)owner || effect->partner_1BC != 0) {
            continue;
        }
        if (landed || (effect->control_flags_30 & 0x8000) == 0) {
            effect->partner_1BC = 1;
        } else if (task->state == 0) {
            continue; /* it has not taken its MLD file yet: left for the next call */
        } else {
            task->state = 0xFA; /* its release, as its own end */
        }
        changed++;
    }
    return changed;
}

int battle_piece_running_attack(int slot) {
    SkiesTask *task = valid(slot) ? battle_piece_tasks[slot] : 0;

    return task != 0 && (task->callback == (void *)battle_command_weapon_attack ||
                         task->callback == (void *)battle_slot_task_targeted_interaction);
}

/* --- the command ring --- */

/* --- light hits (the development notes, "How a light hit lands") --- */

/* The piece's "result pending" byte, which battle_slot_apply_command_to_target sets and
 * battle_slot_apply_pending_effect clears as it lands the result. */
#define PIECE_PENDING(p) ((p)->bytes_14[0x37 - 0x14])

static struct {
    int borrowed;
    int attacker;
    u8 acting;
    BattleCommandRecord command;
} borrow;

/* Swings a slot's weapon at a target from where it stands, as the weapon attack's state
 * 100 starts its swing: the motion record's target (+0x04), then motion 5 (6, the second
 * swing, for a critical in the classic game). Nothing is rolled here and nothing is
 * marked on the target: the result is rolled when the swing's hit event reaches it. */
void battle_light_swing(int attacker, int target, int second) {
    if (!battle_slot_present(attacker) || !valid(target)) {
        return;
    }
    battle_slots[attacker].target = (u8)target;
    battle_slot_state_change(attacker, second ? 6 : 5);
}

/* A swing that is cut short: the slot's motion record names whom the blow left it aimed at (itself,
 * or the attacker it counters), as battle_board_attack_resolve sets it for the reaction. */
void battle_slot_target_as_struck(int slot) {
    if (valid(slot)) {
        battle_slots[slot].target = battle_slots[slot].byte_0B;
    }
}

/* Asks the target's next motion to be its hit reaction (the piece's +0x04 bit 0x20,
 * which the weapon attack sets on its target as the swing starts). */
void battle_light_flinch(int target) {
    BattlePiece *p = piece(target);

    if (p != 0) {
        p->flags_04 |= 0x20;
    }
}

/* Whether a slot's motion record has finished the motion (battle_slot_readiness_filter,
 * as the weapon attack waits on motion 5 in its state 11). */
int battle_slot_motion_done(int slot, int motion) {
    return battle_slot_present(slot) && battle_slot_readiness_filter(slot, motion) != 0;
}

/* Makes `attacker` the acting slot with an Attack on `target` in its command record, for
 * the length of one landing; battle_light_return puts both back. Everything the hit
 * chain reads the acting slot for (the counter, the effect class, the kill credit)
 * then sees the attacker. */
void battle_light_borrow(int attacker, int target) {
    if (borrow.borrowed || !valid(attacker)) {
        return;
    }
    borrow.borrowed = 1;
    borrow.attacker = attacker;
    borrow.acting = acting_battle_slot;
    borrow.command = battle_command_records[attacker];
    acting_battle_slot = (u8)attacker;
    battle_command_records[attacker].kind = BATTLE_COMMAND_ATTACK;
    battle_command_records[attacker].target = (s8)target;
}

void battle_light_return(void) {
    if (!borrow.borrowed) {
        return;
    }
    battle_command_records[borrow.attacker] = borrow.command;
    acting_battle_slot = borrow.acting;
    borrow.borrowed = 0;
}

/* Rolls the borrowed attacker's Attack on the target as the classic attack does when it
 * touches (battle_slot_apply_command_to_target: the hit chain, the status and counter
 * rolls), leaving the result pending in the target's piece. */
void battle_light_resolve(int target) {
    if (borrow.borrowed && battle_slot_present(target)) {
        battle_slot_apply_command_to_target(target);
    }
}

/* A swing that reached nobody: the target's motion record says a miss (kind 0, so its
 * character dodges) and nothing is pending. */
void battle_light_whiff(int target) {
    BattlePiece *p = piece(target);

    if (!valid(target)) {
        return;
    }
    battle_slots[target].kind_08 = 0;
    if (p != 0) {
        PIECE_PENDING(p) = 0;
        p->result_3C = 0;
        p->values_44[0] = 0;
        p->values_44[1] = -1;
        p->values_44[2] = -1;
        p->values_44[3] = -1;
    }
}

/* Lands what the target's piece holds now (battle_slot_apply_pending_effect with 1, as a
 * character's hit event does): for a swing whose event never came. */
void battle_light_land(int target) {
    if (valid(target) && battle_piece_tasks[target] != 0) {
        battle_slot_apply_pending_effect(target, 1);
    }
}

/* What the last roll left: the kind of blow (the motion record's +0x08: 0 miss, 1 hit,
 * 2 critical, 3 guarded, 4 nothing, 5 knocked out). */
int battle_slot_hit_kind(int slot) {
    return valid(slot) ? battle_slots[slot].kind_08 : -1;
}

/* The weapon status a hit rolled on its target (the command record's +0x09), -1 none. */
int battle_command_status(int slot) {
    return valid(slot) ? battle_command_records[slot].reaction_09 : -1;
}

void battle_command_clear_status(int slot) {
    if (valid(slot)) {
        battle_command_records[slot].reaction_09 = -1;
    }
}

/* Applies a weapon status as the weapon attack's state 11 does once the swing is up: the
 * status mapped to the effect kind that sets it without taking the damage again. */
void battle_light_apply_status(int target, int status) {
    int kind = status;

    if (!battle_slot_present(target)) {
        return;
    }
    switch (status) {
    case 0x46: kind = 11; break;
    case 0x45: kind = 9; break;
    case 0x47: kind = 12; break;
    case 0x48: kind = 14; break;
    case 0x49: kind = 26; break;
    case 4: kind = 3; break;
    case 8: kind = 7; break;
    }
    battle_effect_apply_to_slot(target, 0, kind);
}

/* Whether the target answered the hit with a counter (the command record's +0x0A, which
 * battle_board_attack_resolve links to the attacker); the counter's own result is then
 * pending on the attacker. Clearing it keeps the classic staging (the target's counter
 * reaction, the attacker's wait for motion 18) out of a light hit. */
int battle_command_countered(int slot) {
    return valid(slot) && battle_command_records[slot].linked_0A != 0;
}

void battle_command_clear_counter(int slot) {
    if (!valid(slot)) {
        return;
    }
    battle_command_records[slot].linked_0A = 0;
    battle_command_records[slot].target_0B = (s8)slot;
    battle_slots[slot].flag_0A = 0;
    battle_slots[slot].byte_0B = (u8)slot;
}

void battle_slot_set_counter_chance(int slot, int chance) {
    if (valid(slot) && battle_members[slot] != 0) {
        battle_members[slot]->counter_chance = chance;
    }
}

/* The fall: motion 14, as the upkeep's state 10 asks it of a slot that could not pay. */
void battle_slot_fall(int slot) {
    if (valid(slot) && battle_piece_tasks[slot] != 0) {
        battle_slot_state_change(slot, 14);
    }
}

/* The retirement of a fallen slot once its fall is over, as the upkeep's state 11 does
 * it: an enemy gives its cells back and its piece task is released; a party member's
 * piece goes to the state-13 task. Anyone aiming at it aims at themselves again, as the
 * weapon attack's state 17 repoints them. Returns 0 while the fall is still playing. */
int battle_slot_retire(int slot) {
    int i;

    if (!valid(slot) || battle_piece_tasks[slot] == 0) {
        return 1;
    }
    if (battle_slot_readiness_filter(slot, 14) == 0) {
        return 0;
    }
    if (slot >= BATTLE_PARTY_SLOTS) {
        battle_board_restore_footprint(slot);
        battle_piece_tasks[slot]->flags |= 0x40;
        battle_piece_tasks[slot] = 0;
    } else {
        battle_piece_tasks[slot]->callback = (void *)battle_slot_task_state13_then_release;
        battle_piece_tasks[slot]->state = 0;
    }
    battle_slot_characters[slot] = -2;
    battle_turn_wait_bits &= ~(1 << slot);
    for (i = 0; i < BATTLE_SLOTS; i++) {
        if (battle_slots[i].target == slot) {
            battle_slots[i].target = (u8)i;
        }
        if (battle_slots[i].value_0D == slot) {
            battle_slots[i].value_0D = (u8)i;
        }
    }
    return 1;
}

/* Opens the ring for one member as battle_phase_command_entry does for each in turn: the ring
 * task (battle_command_menu_open) prepares the member battle_turn_slot's wheel, and phase 1 waits in its
 * step 2 until a menu reports a choice (step 3) or a step back (step 4). */
void battle_ring_open(int slot) {
    battle_turn_slot = slot;
    battle_selected_slot = slot;
    battle_command_menu_open();
    current_battle_phase = BATTLE_PHASE_CHOOSE;
    current_battle_phase_step = 2;
}

void battle_ring_close(void) {
    battle_menu_tasks_finish();
}

int battle_ring_task_state(void) {
    return command_ring_task != 0 ? command_ring_task->state : -1;
}

/* --- Spirit --- */

int battle_spirit(int *limit) {
    if (party_spirit == 0) {
        if (limit != 0) {
            *limit = 0;
        }
        return 0;
    }
    if (limit != 0) {
        *limit = party_spirit->limit;
    }
    return party_spirit->current;
}

/* --- the menus and the programs, for the battle bot (src/devtools/battle_driver.c) --- */

/* A menu task's data as its creators allocate it (slot_state.c): 0x88 bytes, an 8-byte
 * header and eight 0x10-byte entries, the same for every menu but the ring. The two
 * target cursors use only the count and the cursor. */
typedef struct AccessMenuEntry {
    s8 active;
    s8 marker;
    s16 cost;
    s16 id;
    u8 pad_06[2];
    GuestPtr record;
    GuestPtr text;
} AccessMenuEntry;

typedef struct AccessMenuData {
    s8 count;
    s8 category;
    s8 available;
    s8 cursor;
    s8 page;
    s8 pages;
    s8 transition;
    u8 flags;
    AccessMenuEntry entries[8];
} AccessMenuData;

_Static_assert(sizeof(AccessMenuData) == 0x88, "a battle menu's data is 0x88 bytes");

/* The ring's record (slot_state.c, Menu). */
typedef struct AccessRing {
    s8 *availability;
    u8 count;
    s8 selected;
    u8 command, hint, actor, active;
    u8 unknown_0A[2];
} AccessRing;

extern SkiesTask *battle_skill_category_menu;
extern SkiesTask *battle_skill_menu;
extern SkiesTask *battle_special_menu_running;
extern SkiesTask *battle_category_menu;
extern SkiesTask *battle_category_menu_task;
extern SkiesTask *battle_refund_task;
extern SkiesTask *battle_item_menu;
extern s8 battle_item_targets[];      /* the party slots the party cursor lists */
extern s8 battle_item_target_flags[]; /* the enemy slots the enemy cursor lists, eight */
extern s32 party_member_has_learned(u8 *record, int selector);

/* Which menu is on top: a submenu opens over the ring and a target cursor over either, each
 * leaving the one under it alive in a state that takes no input. */
static SkiesTask *top_menu(int *menu) {
    static const struct { SkiesTask **task; int menu; } order[] = {
        {&battle_refund_task, BATTLE_MENU_ENEMY},          {&battle_item_menu, BATTLE_MENU_PARTY},
        {&battle_category_menu_task, BATTLE_MENU_ELEMENT}, {&battle_category_menu, BATTLE_MENU_ITEMS},
        {&battle_skill_category_menu, BATTLE_MENU_MAGIC},  {&battle_skill_menu, BATTLE_MENU_SMOVE},
        {&battle_special_menu_running, BATTLE_MENU_SPECIAL}, {&command_ring_task, BATTLE_MENU_RING},
    };
    int i;

    for (i = 0; i < (int)(sizeof(order) / sizeof(order[0])); i++) {
        if (*order[i].task != 0) {
            *menu = order[i].menu;
            return *order[i].task;
        }
    }
    *menu = BATTLE_MENU_NONE;
    return 0;
}

/*
 * battle_menu_view: the battle menu that has the player's input.
 *
 * Game: none; a reading of the command phase's menu tasks for the battle bot.
 * In: the view to fill.
 * Out: 1 in the command phase with a menu, else 0 (the view then says BATTLE_MENU_NONE).
 *   `ready` is 1 only while the task is in its input state with its cursor at rest and the
 *   phase waits for the player (current_battle_phase_step 2), so a press then is read.
 * Side effects: none.
 * Confirmed: the states are read from slot_state.c's menu tasks; runs of the bot (docs/bot.md).
 */
int battle_menu_view(BattleMenuView *view) {
    SkiesTask *task;
    int i;

    view->menu = BATTLE_MENU_NONE;
    view->state = view->ready = view->count = view->available = view->page = view->pages = 0;
    view->cursor = view->category = -1;
    view->member = battle_turn_slot;
    for (i = 0; i < 8; i++) {
        view->ids[i] = -1;
        view->active[i] = 0;
    }
    if (battle_mode_state != 5 || current_battle_phase != BATTLE_PHASE_CHOOSE) {
        return 0;
    }
    task = top_menu(&view->menu);
    if (task == 0) {
        return 0;
    }
    view->state = task->state;
    if (task->slots[0] == 0 || view->state == 0) {
        return 1;
    }
    if (view->menu == BATTLE_MENU_RING) {
        AccessRing *ring = (AccessRing *)task->slots[0];

        view->count = ring->count;
        view->cursor = ring->selected;
        if (view->state == 3 && ring->availability != 0) {
            for (i = 0; i < 7; i++) {
                view->available |= ring->availability[i] != 0 ? 1 << i : 0;
            }
            view->ready = current_battle_phase_step == 2 && view->cursor >= 0;
        }
        return 1;
    } else {
        AccessMenuData *data = (AccessMenuData *)task->slots[0];

        view->count = data->count;
        view->cursor = data->cursor;
        view->ready = current_battle_phase_step == 2 && view->state == 2;
        if (view->menu == BATTLE_MENU_ENEMY || view->menu == BATTLE_MENU_PARTY) {
            const s8 *slots = view->menu == BATTLE_MENU_ENEMY ? battle_item_target_flags : battle_item_targets;

            for (i = 0; i < view->count && i < (view->menu == BATTLE_MENU_ENEMY ? 8 : 4); i++) {
                view->ids[i] = slots[i];
                view->active[i] = 1;
            }
            return 1;
        }
        if (view->menu == BATTLE_MENU_ELEMENT) {
            return 1;
        }
        for (i = 0; i < view->count && i < 8; i++) {
            view->ids[i] = data->entries[i].id;
            view->active[i] = data->entries[i].active != 0;
        }
        if (view->menu == BATTLE_MENU_ITEMS) {
            view->category = data->category;
            view->available = data->available;
            view->page = data->page;
            view->pages = data->pages;
            /* state 2 is the category row, with the cursor at -1 */
            view->ready = current_battle_phase_step == 2 &&
                          (view->state == 2 || (view->state == 3 && view->cursor >= 0));
        } else {
            view->category = view->menu == BATTLE_MENU_MAGIC ? data->category - 3 : -1;
            view->available = view->menu == BATTLE_MENU_MAGIC ? data->available : 0;
            view->ready = view->ready && view->cursor >= 0;
        }
    }
    return 1;
}

int battle_turn_position(void) {
    return battle_turn_index;
}

int battle_formation_ids(int *event, int *stage) {
    *event = battle_setup.event;
    *stage = battle_setup.stage;
    return battle_setup.formation;
}

int battle_party_character(int position) {
    return position >= 0 && position < BATTLE_PARTY_SLOTS ? game_progress.party[position] : -1;
}

/* As the Magic menu (ids below 0x24) and the S-move menu (battle_smove_list) list them. */
int battle_move_known(int character, int id) {
    if (character < 0 || character > 5 || id < 0 || id >= 0x3C ||
        (id >= 0x24 && magic_records[id].kind != 1 && magic_records[id].kind != 2)) {
        return 0;
    }
    return party_member_has_learned((u8 *)&game_progress + character * 0x5C, id) != 0;
}

int battle_party_spirit(void) {
    return party_spirit->display;
}

/*
 * battle_spirit_refill: what the end of the round will add to the party's Spirit as things stand.
 *
 * Game: none; battle_spirit_recover_end_of_round's sum, without its cap.
 * In: none.
 * Out: the points.
 * Side effects: none.
 * Confirmed: read from code.
 */
int battle_spirit_refill(void) {
    int slot, total = 0;

    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        SkiesBattleMember *m = member(slot);

        if (m != 0 && battle_slot_is_able((s8)slot) != 0 && (m->status & 0x3100) == 0) {
            total += *(s16 *)(party_derived_stats + battle_slot_characters[slot] * 0x78 + 6) + m->spirit_bonus;
        }
    }
    return total;
}

/*
 * battle_focus_gain: what a member's Focus would add to the party's Spirit.
 *
 * Game: none; the amount battle_command_focus takes, the member's own Spirit value.
 * In: a party slot.
 * Out: the points, 0 for an empty slot or under a status in 0x3100.
 * Side effects: none.
 * Confirmed: read from code.
 */
int battle_focus_gain(int slot) {
    SkiesBattleMember *m = slot >= 0 && slot < BATTLE_PARTY_SLOTS ? member(slot) : 0;

    return m != 0 && (m->status & 0x3100) == 0 ? battle_party_slot_record_value_1c(slot) : 0;
}

int battle_slot_mp(int slot) {
    return member(slot) != 0 ? member(slot)->mp : -1;
}

/* The menus' own tests: the Spirit, for a spell some MP and no silence (the ring's Magic,
 * status 0x200), and move 0x39 greyed under status 0x1000. 1 when the slot can pick it now,
 * -1 when only Spirit it could still gather is short, else 0. */
int battle_move_payable(int slot, int id) {
    SkiesBattleMember *m = member(slot);

    if (m == 0 || slot >= BATTLE_PARTY_SLOTS || !battle_move_known(battle_party_character(slot), id) ||
        (id < 0x24 && (m->mp <= 0 || (m->status & 0x200) != 0)) || (id == 0x39 && (m->status & 0x1000) != 0)) {
        return 0;
    }
    if (party_spirit->display >= magic_records[id].sp) {
        return 1;
    }
    return party_spirit->limit >= magic_records[id].sp ? -1 : 0;
}

int battle_move_element(int id) {
    return id >= 0 && id < 0x24 ? magic_records[id].element : -1;
}

/*
 * battle_move_about: what a spell, an S-move or an item does.
 *
 * Game: none; the records the menus read.
 * In: a magic table number (0 to 0x3B) or an item id (0xF0 to 0x13F).
 * Out: 1 with the record's effect, target, power and cost; 0 for another number.
 * Side effects: none.
 * Confirmed: read from code.
 */
int battle_move_about(int id, BattleMoveAbout *about) {
    *about = (BattleMoveAbout){0};
    if (id >= 0 && id < 0x3C) {
        const MagicRecord *record = &magic_records[id];

        about->effect = record->effect;
        about->target = record->target;
        about->power = record->power;
        about->spirit = record->sp;
        about->attack = record->kind == 1;
        return 1;
    }
    if (id >= 0xF0 && id < 0x140) {
        const ItemRecord *record = &item_records[id - 0xF0];

        about->effect = record->effect;
        about->target = record->target;
        about->power = record->power;
        return 1;
    }
    return 0;
}

const char *battle_move_name(int id) {
    return id >= 0 && id < 0x3C ? magic_records[id].name : id >= 0xF0 && id < 0x140 ? item_records[id - 0xF0].name : 0;
}

const char *battle_move_help(int id) {
    return id >= 0 && id < 0x3C ? magic_descriptions[id] : id >= 0xF0 && id < 0x140 ? item_descriptions[id - 0xF0] : 0;
}

int battle_item_count(int id) {
    int i;

    for (i = 0; i < 80; i++) {
        if (party_spirit->items[i].id == id) {
            return party_spirit->items[i].count;
        }
    }
    return 0;
}

/* A row of the open list's own texts, for Vyse's special commands, which have no table row of their own. */
static const AccessMenuEntry *menu_row(int row) {
    int menu;
    SkiesTask *task = battle_mode_state == 5 && current_battle_phase == BATTLE_PHASE_CHOOSE ? top_menu(&menu) : 0;
    const AccessMenuData *data;

    if (task == 0 || task->state == 0 || task->slots[0] == 0 || menu < BATTLE_MENU_MAGIC || menu > BATTLE_MENU_ITEMS) {
        return 0;
    }
    data = (const AccessMenuData *)task->slots[0];
    return row >= 0 && row < 8 && row < data->count ? &data->entries[row] : 0;
}

const char *battle_menu_row_name(int row) {
    const AccessMenuEntry *entry = menu_row(row);

    return entry != 0 && entry->record != 0 ? (const char *)HOST(entry->record) : 0;
}

const char *battle_menu_row_help(int row) {
    const AccessMenuEntry *entry = menu_row(row);

    return entry != 0 && entry->text != 0 ? (const char *)HOST(entry->text) : 0;
}

int battle_special_ready(void) {
    const AccessRing *ring = command_ring_task != 0 ? (const AccessRing *)command_ring_task->slots[0] : 0;

    return ring != 0 && command_ring_task->state != 0 && ring->availability != 0 && ring->availability[6] == 2;
}

void battle_menu_sound(int variant) {
    sound_effect_play(0, 1, variant);
}

/* As a status window measures its actor (battle_status_window_create_or_reset). */
float battle_slot_height(int slot) {
    Vec3f position;

    return character(slot) != 0 ? battle_character_height_above_position(slot, &position) : 0.0f;
}

int battle_slot_level(int slot) {
    int who = battle_party_character(slot);

    return who >= 0 ? *(s8 *)((u8 *)&game_progress + who * 0x5C + 0xB) : 0;
}

int battle_slot_mp_max(int slot) {
    return member(slot) != 0 ? (s8)member(slot)->max_mp : 0;
}

/* The icons a member's status box shows, as battle_party_slot_character_id gathers them. */
int battle_slot_ailments(int slot) {
    SkiesBattleMember *m = member(slot);
    s16 status = 0;
    u32 flags;
    s16 other;

    if (m == 0) {
        return 0;
    }
    flags = m->status;
    if (flags & 0x80) status += 1;
    if (flags & 0x100) status += 2;
    if (flags & 0x200) status += 4;
    if (flags & 0x400) status += 8;
    if (flags & 0x800) status += 16;
    if (flags & 0x1000) status += 32;
    if (flags & 0x4000) status += 64;
    other = m->field_0E;
    if (other & 1) status |= 0x80;
    if (other & 2) status |= 0x80;
    if (other & 8) status |= 0x80;
    if (other & 0x10) status |= 0x80;
    if (other & 4) status |= 0x100;
    if (other & 0x20) status |= 0x200;
    if (other & 0x40) status |= 0x200;
    if (other & 0x80) status |= 0x200;
    if (other & 0x100) status |= 0x200;
    if (other & 0x200) status |= 0x400;
    return status;
}

int battle_weapon_colour(int slot) {
    return member(slot) != 0 && slot < BATTLE_PARTY_SLOTS ? member(slot)->weapon_element : -1;
}

int battle_colours_owned(void) {
    return moon_stones_owned_mask() & 0x3F;
}

/* The attack battle_attack_power_and_hit reads (+0x94) against its base (+0xF2): Increm and the like add a
 * quarter, Driln takes one. */
int battle_attack_percent(int slot) {
    return member(slot) != 0 && member(slot)->base_extras[0] > 0 ? member(slot)->extras[0] * 100 / member(slot)->base_extras[0] : 100;
}

/* As battle_action_status_roll reads it. */
int battle_status_resistance(int slot, int id) {
    int status = id >= 0 && id < 0x3C ? magic_records[id].status : -1;

    return member(slot) != 0 && status >= 0 && status < 16 ? member(slot)->resistances[status] : 10;
}

int battle_colour_taken(int slot, int colour) {
    return member(slot) != 0 && colour >= 0 && colour < 6 ? member(slot)->values[colour] : 10;
}

/*
 * battle_move_damage: what a party member's spell, S-move or Attack would take from an enemy.
 *
 * Game: none; the sums of battle_action_damage (moves) and battle_attack_power_and_hit (Attack)
 *   times the target's factor for the colour, as battle_roll_scaled_amount does, with the middle
 *   of its roll. Vyse's title's bonus, a guard's halving, misses and critical hits are left out.
 * In: a party slot, a magic table number (0 to 0x3B) or -1 for Attack, an enemy's slot, the colour
 *   the weapon would have (a move with a colour of its own keeps that).
 * Out: the HP, 0 for a move that is no attack; never below 0.
 * Side effects: none.
 * Confirmed: read from code.
 */
int battle_move_damage(int slot, int id, int target, int colour) {
    SkiesBattleMember *m = member(slot), *enemy = member(target);
    const MagicRecord *record = id >= 0 && id < 0x3C ? &magic_records[id] : 0;
    int character = battle_party_character(slot);
    int power;

    if (m == 0 || enemy == 0 || slot >= BATTLE_PARTY_SLOTS || id >= 0x3C || (record != 0 && record->kind > 1)) {
        return 0;
    }
    if (record != 0 && record->element >= 0 && record->element <= 5) {
        colour = record->element;
    }
    if (record != 0 && (record->kind == 0 || character == 1 || character == 2)) {
        power = (m->stats[1] + record->power) * 2 - enemy->extras[2];
    } else {
        power = m->extras[0] * 2 - enemy->extras[1];
        power = record != 0 ? power * record->power / 10 : power;
    }
    power = power > 0 ? power * battle_colour_taken(target, colour) / 10 : 0;
    return power > 9999 ? 9999 : power;
}

int battle_item_ids(int *ids, int maximum) {
    int count = 0;
    int i;

    for (i = 0; i < 80 && count < maximum; i++) {
        int id = party_spirit->items[i].id;

        if (id >= 0xF0 && id < 0x140 && party_spirit->items[i].count > 0 && (item_records[id - 0xF0].usable & 2) != 0) {
            ids[count++] = id;
        }
    }
    return count;
}

/*
 * battle_enemy_moves: the commands an enemy's program can assign.
 *
 * Game: none; walks the steps battle_ai_assign_enemy_command would (kind 0 a test, to `next` - 1 or
 *   the step after; kind 1 an assignment), both ways at every test, from step 0.
 * In: an enemy slot, where to put the command numbers, how many fit.
 * Out: how many different commands: 500 on a spell, 550 the attack, 551 the guard, 552 the
 *   escape, below 500 an action of its own (enemy_moves).
 * Side effects: none.
 * Confirmed: read from code; a run of the bot against each formation of a map (docs/bot.md).
 */
int battle_enemy_moves(int slot, int *commands, int maximum) {
    const SkiesEnemyConfig *config;
    u8 seen[64] = {0};
    s8 waiting[65];
    int waiting_count = 1;
    int count = 0;

    if (slot < BATTLE_PARTY_SLOTS || member(slot) == 0 || member(slot)->config == 0) {
        return 0;
    }
    config = (const SkiesEnemyConfig *)HOST(member(slot)->config);
    waiting[0] = 0;
    seen[0] = 1;
    while (waiting_count > 0) {
        const s16 *step = config->steps_8A[(int)waiting[--waiting_count]];
        int at = waiting[waiting_count];
        int ways[2];
        int i;

        if (step[0] == 1) {
            for (i = 0; i < count && commands[i] != step[1]; i++) {
            }
            if (i == count && count < maximum) {
                commands[count++] = step[1];
            }
            continue;
        }
        if (step[0] != 0) {
            continue;
        }
        ways[0] = at + 1;
        ways[1] = step[2] - 1;
        for (i = 0; i < 2; i++) {
            if (ways[i] >= 0 && ways[i] < 64 && !seen[ways[i]]) {
                seen[ways[i]] = 1;
                waiting[waiting_count++] = (s8)ways[i];
            }
        }
    }
    return count;
}

/* The program's number for a slot's command, back from the kind and value
 * battle_ai_assign_enemy_command turned it into; -1 for none. */
int battle_enemy_command_number(int slot) {
    if (!valid(slot)) {
        return -1;
    }
    switch (battle_command_records[slot].kind) {
    case BATTLE_COMMAND_ATTACK:
        return 550;
    case BATTLE_COMMAND_GUARD:
        return 551;
    case BATTLE_COMMAND_RUN:
        return 552;
    case BATTLE_COMMAND_MAGIC:
        return 500 + battle_command_records[slot].value;
    case BATTLE_COMMAND_ENEMY_ACTION:
        return battle_command_records[slot].value;
    }
    return -1;
}

/* --- the HUD kept up through a live battle --- */

/* The party status panel's rows (battle_party_slot_character_id fills them for the ring
 * menu's panel): the header, then four 14-byte rows that battle_status_draw_member_row
 * reads as its records. */
typedef struct AccessPanelRow {
    s16 level;
    s16 hp, hp_max;
    s16 mp, mp_max;
    s16 status;
    u8 choice;
    u8 pad_0D;
} AccessPanelRow;

typedef struct AccessPanel {
    u8 all;
    u8 pad_01;
    AccessPanelRow rows[BATTLE_PARTY_SLOTS];
} AccessPanel;

_Static_assert(sizeof(AccessPanelRow) == 14, "a panel row is 14 bytes");
_Static_assert(sizeof(AccessPanel) == 58, "the panel is 58 bytes, as the ring menu allocates it");

extern void *task_layer4;          /* the battle's interface tasks */
extern SkiesTask *task_set_task(void *parent, void (*callback)(void *));
extern void battle_status_panel_task(void *task);
extern void battle_status_draw_member_row(u8 *records, void **sprites, int row_wide, int column_wide);

extern s32 ring_status_panel_view; /* the ring's status panel: its view, 0 the chooser's box, else all four */
static AccessPanel hud_panel;
static AccessPanel *hud_panel_owner = &hud_panel; /* the task's slot 0 points here */
static SkiesTask *hud_box_task;
static int hud_panel_show = -2;
static float hud_panel_scale = 1.0f;

/* The top-left corner of the first box as battle_status_draw_member_row draws it (the 2D
 * frame's 640x480 units), which the boxes shrink towards (hud_panel_task). */
#define HUD_PANEL_LEFT 22.0f
#define HUD_PANEL_TOP 114.0f

/* A party member's row as battle_party_slot_character_id fills it. */
static void hud_panel_fill(void) {
    int i;

    for (i = 0; i < BATTLE_PARTY_SLOTS; i++) {
        SkiesBattleMember *m = battle_members[i];
        AccessPanelRow *row = &hud_panel.rows[i];
        s8 character;

        if (m == 0) {
            continue;
        }
        character = (s8)((u8 *)&game_progress)[0x328 + i];
        row->level = *(s8 *)(((u8 *)&game_progress) + character * 92 + 0xB);
        row->hp = (s16)m->hp;
        row->hp_max = (s16)m->hp_max;
        row->mp = (s16)(s8)m->mp;
        row->mp_max = (s16)(s8)m->max_mp;
        row->choice = m->weapon_element;
        row->status = (s16)battle_slot_ailments(i);
    }
}

/* Whether a task is the kept panel's (slow time leaves it at full speed). */
int battle_party_panel_is(const void *task) { return hud_box_task != 0 && task == hud_box_task; }

/*
 * hud_panel_task (port; SKIES_LIVE=hud with --live-battles, battle_party_panel_open).
 * Game: the party status boxes the command ring shows (battle_status_panel_task), kept on
 *   screen while a live battle plays.
 * In: task (state +0x19; slot 0 the panel, slot 1 the sprites battle_status_panel_task
 *   copies); hud_panel_show; the party's members; while the ring is open, its panel's
 *   view (ring_status_panel_view, the X view); hud_panel_scale.
 * Out: nothing.
 * Side effects: states 0 and 2 are battle_status_panel_task's (copy the sprites, free
 *   them). In state 1 it refreshes the rows from the members every frame (the ring's
 *   panel copies them once, when the ring opens) and draws one member's box at the
 *   left (hud_panel_show a party slot) or all four side by side (-1, or the ring's X
 *   view while the ring is open), or nothing (-2). While it draws, the ring's own panel
 *   draws nothing (battle_party_panel_drawing), so the boxes stay through the ring's
 *   opening, its lists and its target selection, where the ring's panel hides. With
 *   --widescreen and a scale below 1 (SKIES_LIVE=hud_scale, 0.5 by default) the boxes
 *   are drawn that much smaller, shrunk towards the first box's top-left corner, so
 *   all four make a strip at the top left under the SP gauge (skies_widescreen_pin_scale).
 * Confirmed: the deck battle of session 35 with SKIES_LIVE=hud=1 and 2 (2026-12-07,
 *   docs/live-battles.md "Keeping the HUD up"): the boxes no longer blink for a tick as
 *   the ring opens, and stay through target selection; at half size, the same battle
 *   (2026-12-07).
 */
static void hud_panel_task(void *object) {
    SkiesTask *task = object;
    int i;

    if (task->state != 1) {
        battle_status_panel_task(task);
        return;
    }
    if (hud_panel_show == -2) {
        return;
    }
    hud_panel_fill();
    skies_widescreen_pin_scale(hud_panel_scale, HUD_PANEL_LEFT, HUD_PANEL_TOP);
    if (hud_panel_show >= 0 && hud_panel_show < BATTLE_PARTY_SLOTS
        && !(battle_ring_task_state() >= 0 && ring_status_panel_view != 0)) {
        battle_status_draw_member_row((u8 *)&hud_panel, (void **)task->slots[1], hud_panel_show, 0);
    } else {
        for (i = 0; i < BATTLE_PARTY_SLOTS; i++) {
            if (battle_members[i] != 0) {
                battle_status_draw_member_row((u8 *)&hud_panel, (void **)task->slots[1], i, i);
            }
        }
    }
    skies_widescreen_pin_scale(1.0f, 0.0f, 0.0f);
}

void battle_party_panel_open(float scale) {
    if (hud_box_task != 0) {
        return;
    }
    hud_panel_scale = scale > 0.0f && scale < 1.0f ? scale : 1.0f;
    hud_panel.all = 0;
    hud_panel_show = -2;
    hud_box_task = task_set_task(task_layer4, hud_panel_task);
    hud_box_task->slots[0] = &hud_panel_owner;
}

void battle_party_panel_show(int slot) {
    hud_panel_show = slot;
}

/* Whether the kept boxes are on screen; battle_status_panel_task then leaves the ring's own
 * box undrawn, so the two never overlap and the boxes never blink as the ring comes and
 * goes. */
int battle_party_panel_drawing(void) {
    return hud_box_task != 0 && hud_panel_show != -2;
}

void battle_party_panel_close(void) {
    if (hud_box_task == 0) {
        return;
    }
    hud_box_task->state = 2; /* battle_status_panel_task frees the sprites and ends */
    hud_box_task = 0;
    hud_panel_show = -2;
}
