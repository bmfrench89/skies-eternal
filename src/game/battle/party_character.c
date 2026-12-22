/*
 * party_character: the per-frame handler of a party battle character, and the menu icon task..
 */

#include "battle_object.h"
#include "guest.h"
#include "task.h"
#include "battle_globals.h"
#include "battle_slot.h"
#include "sprite.h"

typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;

typedef struct BattlePartyCharacterFrameTaskState {
    s8 slot_00;
    u8 pad_01[5];
    s16 mode_06;
    u8 pad_08[0xA];
    s16 field_12;
    u8 pad_14[8];
    s16 field_1C;
    u8 pad_1E[0xC2];
    GuestPtr callback_E0;
    s16 field_E4;
    u8 pad_E6[2];
    s16 field_E8;
    u8 pad_EA[2];
    u32 flags_EC;
    u8 pad_F0[0x44];
    s32 field_134;
    u8 pad_138[0x1C];
    GuestPtr records_154;
    GuestPtr records_158;
    u8 pad_15C[0x80];
    u32 field_1DC;
} BattlePartyCharacterFrameTaskState;

typedef struct BattlePartyCharacterFrameTaskHolder {
    u8 pad_00[0x2C];
    void *source_2C;
} BattlePartyCharacterFrameTaskHolder;

typedef struct BattlePartyCharacterFrameTaskOwner {
    u8 pad_00[0x10];
    GuestPtr holder_10;
    u8 pad_14[8];
    f32 x_1C;
    u8 pad_20[4];
    f32 y_24;
    u8 pad_28[0x24];
    BattlePartyCharacterFrameTaskState *state_4C;
} BattlePartyCharacterFrameTaskOwner;

typedef struct BattlePartyCharacterFrameTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0xA];
    BattlePartyCharacterFrameTaskOwner *owner_24;
} BattlePartyCharacterFrameTaskTask;

typedef struct BattleEnemyCharacterFrameTaskState {
    s8 slot_00;
    u8 pad_01[5];
    s16 mode_06;
    u8 pad_08[0xA];
    s16 field_12;
    u8 pad_14[8];
    s16 field_1C;
    u8 pad_1E[0x32];
    u32 flags_50;
    u8 pad_54[0x8C];
    GuestPtr callback_E0;
    s16 field_E4;
    u8 pad_E6[2];
    s16 field_E8;
    u8 pad_EA[2];
    u32 flags_EC;
    u8 pad_F0[0x44];
    s32 field_134;
    u8 pad_138[0x1C];
    GuestPtr records_154;
    GuestPtr records_158;
    f32 height_15C;
    u8 pad_160[0x7C];
    u32 field_1DC;
} BattleEnemyCharacterFrameTaskState;

typedef struct BattleEnemyCharacterFrameTaskOwner {
    u8 pad_00[0x10];
    GuestPtr holder_10;
    u8 pad_14[8];
    f32 x_1C;
    u8 pad_20[4];
    f32 y_24;
    u8 pad_28[0x24];
    BattleEnemyCharacterFrameTaskState *state_4C;
} BattleEnemyCharacterFrameTaskOwner;

typedef struct BattleEnemyCharacterFrameTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0xA];
    BattleEnemyCharacterFrameTaskOwner *owner_24;
} BattleEnemyCharacterFrameTaskTask;

typedef struct BattleMenuIconTaskMenu {
    u8 pad_00;
    s8 selected_01;
    s8 enabled_02;
} BattleMenuIconTaskMenu;

typedef struct BattleMenuIconTaskState {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state;
    u8 pad_1A[0x6];
    f32 depth_20;
    BattleMenuIconTaskMenu **menu_24;
    SpriteGroup **sprites;
} BattleMenuIconTaskState;

_Static_assert(sizeof(BattlePartyCharacterFrameTaskState) == 0x1E0, "the state view keeps retail offsets");
_Static_assert(__builtin_offsetof(BattlePartyCharacterFrameTaskOwner, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleEnemyCharacterFrameTaskState) == 0x1E0, "the state view keeps retail offsets");
_Static_assert(__builtin_offsetof(BattleEnemyCharacterFrameTaskOwner, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");

extern BattleSlotMotion battle_slots[];
extern SkiesTask *battle_character_tasks[];
extern BattleGlobals battle_state;
extern f32 battle_menu_icon_blink;
extern s8 battle_menu_icon_blink_direction;
extern unsigned char *battle_menu_icon_task_ptr;
extern unsigned char *battle_status_text_task_ptr;
extern s32 current_battle_phase;
extern void *battle_resource_registry;
extern void* task_layer4;
extern void *battle_menu_sprites;

extern s32 battle_action_collect_candidates(SkiesTask *object, void *entries, s16 action_wide, s16 slot_wide);
extern s32 battle_slot_status_bits(s8 player_id, s32 mask);
extern u32 battle_route_key_classify(s16 type, s16 alternate);
extern f32 battle_character_height_above_position(s8 slot, f32 *scratch);
extern s8 battle_actor_classify_state_record(BattleState *state);
extern s32 battle_character_must_change_motion(BattleState *state, s16 entry_index, s16 type, s16 alternate);
extern void battle_actor_derive_request_bits(SkiesTask *object);
extern s32 battle_selection_pair_resolved(s16 *id, s16 *other);
extern void battle_character_history_push(BattleState *state, s8 value);
extern s16 battle_actor_find_record_with_callback(BattlePartyCharacterFrameTaskOwner *owner, s16 mode, s16 value, s8 flag);
extern s32 battle_actor_may_start_action(SkiesTask *object, s16 mode);
extern void battle_actor_substitute_action(s16 *type, s16 *alternate, SkiesTask *object);
extern void battle_character_remove_from_registry(void *object);
extern s16 battle_selector_result_code(u32 type, u32 *flags);
extern s32 battle_actor_resolve_mode_change(BattlePartyCharacterFrameTaskTask *task);
extern void battle_status_panel_task(void* task);
extern void battle_resources_finish_cleanup(void);
extern void battle_start_character_file_loader(void);
extern void ninja_records_allocate_from_object(void *source, void **records_out);
extern void sprite_arena_release(SpriteGroup *sprite);
extern SpriteGroup *sprite_copy_draw_context_head(SpriteGroup *source);
extern void sprite_group_emit_battle_menu(SpriteGroup *sprite, s32 state_flags, s32 state_mode, f32 depth, f32 value1, f32 scale, f32 alpha);
extern SpriteGroup *sprite_file_find_group(void *table, s32 index);
extern void arena_free_list0_clone(void *value);
extern void* arena_allocate_tracked(int size);
extern SkiesTask* task_set_task(void* parent, void (*callback)(void*));

void battle_party_character_frame_task(BattlePartyCharacterFrameTaskTask *task);
s32 battle_actor_choose_and_queue_command(SkiesTask *object);
void battle_enemy_character_frame_task(BattleEnemyCharacterFrameTaskTask *task);
void battle_menu_icon_request_release(void);
void battle_menu_icon_create_task(void* icon_owner);
void battle_menu_icon_task(BattleMenuIconTaskState *state);
void battle_status_text_request_release(void);
void battle_status_text_create_task(void* panel);

/* --- 0x80021FCC: per-frame handler of a party battle character --- */

/*
 * Departure from the decomp: the battle object keeps its model reference in retail layout
 * (battle_object.h), so its handle word (+0x10, a host registry node whose records
 * pointer is at host +0x30) is a guest address and the state stays the host pointer
 * at +0x50; the 0x29C battle state keeps retail layout, so its callback (+0xE0, a
 * retail function address) and its two record tables (+0x154, +0x158) are guest
 * addresses. ninja_records_allocate_from_object returns each table through a host local.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 places the character: it takes its registry slot (or the first free one)
 * unless it has an owner, sets its grid position from the slot (three per row),
 * loads both record tables from the model and starts mode 1 (battle_actor_find_record_with_callback). State 1
 * runs the character update (battle_actor_resolve_mode_change) and the state's callback, and moves to
 * state 2 once flag 0x400000 is set. State 2 detaches the character, frees the
 * state and kills the task.
 */

/* Index of the task's slot, or of the first free slot, in the task table. */
static inline s8 find_slot(BattlePartyCharacterFrameTaskTask *task, s8 *index)
{
    BattlePartyCharacterFrameTaskTask **walker = (BattlePartyCharacterFrameTaskTask **)battle_character_tasks + *index;

    for (; *index < 14; ++walker, ++*index) {
        if (*walker == task) {
            return *index;
        }
        if (*walker == 0) {
            return *index;
        }
    }
    return *index;
}

/* Enter the placement state and return the reloaded owner. */
static inline BattlePartyCharacterFrameTaskOwner *prepare_slot(BattlePartyCharacterFrameTaskTask *task, s8 *index)
{
    BattlePartyCharacterFrameTaskOwner *current;
    BattlePartyCharacterFrameTaskState *place;

    *index = 0;
    task->state_19 = 1;
    current = task->owner_24;
    place = current->state_4C;
    if (place->field_1DC == 0) {
        *index = find_slot(task, index);
        if (place->slot_00 != *index && place->slot_00 < 12) {
            place->slot_00 = *index;
        }
    }
    return current;
}

void battle_party_character_frame_task(BattlePartyCharacterFrameTaskTask *task)
{
    BattlePartyCharacterFrameTaskOwner *owner = task->owner_24;
    BattlePartyCharacterFrameTaskState *state = owner->state_4C;
    s8 i;
    s8 column;
    s8 row;
    s16 result;
    void *records;
    BattlePartyCharacterFrameTaskOwner *current;
    BattlePartyCharacterFrameTaskState *fresh;

    switch (task->state_19) {
    case 0:
        current = prepare_slot(task, &i);
        row = i / 3;
        column = i % 3;
        current->x_1C = 3.0f * (15.0f * (f32)column);
        current->y_24 = 3.0f * (15.0f * (f32)row);
        current->x_1C -= 60.0f;
        current->y_24 -= 60.0f;
        ninja_records_allocate_from_object(((BattlePartyCharacterFrameTaskHolder *)HOST(owner->holder_10))->source_2C, &records);
        state->records_154 = GUEST(records);
        ninja_records_allocate_from_object(((BattlePartyCharacterFrameTaskHolder *)HOST(owner->holder_10))->source_2C, &records);
        state->records_158 = GUEST(records);
        state->mode_06 = 1;
        fresh = owner->state_4C;
        result = battle_actor_find_record_with_callback(owner, fresh->mode_06, 0, 0);
        if (result >= 0) {
            fresh->field_1C = fresh->mode_06;
            fresh->field_12 = 0;
            fresh->field_E8 = fresh->field_E4;
            fresh->field_E4 = result;
            fresh->field_134 = 0;
        }
        state->field_134 = 0;
        break;
    case 1:
        battle_actor_resolve_mode_change(task);
        ((void (*)(BattlePartyCharacterFrameTaskTask *))HOST(state->callback_E0))(task);
        if ((state->flags_EC & 0x00400000) != 0) {
            task->state_19 = 2;
        }
        break;
    case 2:
        battle_character_remove_from_registry(task);
        arena_free_list0_clone(state);
        task->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x800221FC: choose and queue a battle actor's command --- */

/*
 * Departure from the decomp: the battle globals battle_state keep their retail layout
 * (src/game/include/battle_globals.h), so the task at +0x68 is a guest address (guest.h), only
 * tested against 0 here. The battle state keeps retail layout (decision 0010): its word
 * at +0x1DC is a guest address, also only tested against 0; declared as a pointer it
 * moved the queued command at +0x20C on the host. The battle objects (slot 0, task.h)
 * and their state pointer at host +0x50 are where the decomp's views put them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Resolves the acting state and its command type; types 0x18/0x19/0x1D/0x1E choose a
 * rank-dependent kind. Checks the command is usable (battle_actor_may_start_action), resolves the action
 * entry (battle_actor_find_record_with_callback, adjusted by battle_actor_substitute_action) and queues it (battle_character_must_change_motion). Types
 * 0x10/0x17 queue or clear the turn owner; 0x1D checks the target pair and, with +0x68
 * clear, queues the cooperative action or starts it (battle_action_collect_candidates between battle_resources_finish_cleanup
 * and battle_start_character_file_loader).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline s16 rank_kind(BattleState *state, int kind_wide, s32 rank)
{
    s16 kind = (s16)kind_wide; /* skies: narrowed on entry, as on PowerPC */
    if (state->slot >= 12) {
        return kind;
    }
    if (current_battle_phase == 7) {
        return kind;
    }
    switch (rank) {
    case 0:
    case 1:
    case 2:
    case 3:
        if (battle_slot_status_bits(state->slot, 0x400) != 0 || battle_slot_status_bits(state->slot, 0x800) != 0) {
            return 0x1E;
        }
        return -1;
    default:
        return -1;
    }
}

static inline s16 choose_kind(BattleState *state, int kind_wide)
{
    s16 kind = (s16)kind_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 rank;

    if (state->owner_1DC == 0) {
        return 2;
    }
    rank = battle_slots[state->slot].state;
    state->value_24 = rank;
    kind = rank_kind(state, kind, rank);
    state->flags_EC &= ~0x100000U;
    if (kind < 0) {
        kind = battle_selector_result_code(rank, &state->flags_EC);
    }
    if (kind < 0) {
        kind = 2;
    }
    return kind;
}

static inline SkiesTask *find_actor(s32 id)
{
    s8 index;

    for (index = 0; index < 14; index++) {
        SkiesTask *object = ((SkiesTask * *)&battle_character_tasks)[index];

        if (object != 0 && ((BattleObject *)TASK_SLOT0(object))->state->slot == id) {
            return ((SkiesTask * *)&battle_character_tasks)[index];
        }
    }
    return 0;
}

static inline SkiesTask *find_leader(void)
{
    s8 index;

    for (index = 0; index < 14; index++) {
        if (((SkiesTask * *)&battle_character_tasks)[index] != 0 && ((BattleObject *)TASK_SLOT0(((SkiesTask * *)&battle_character_tasks)[index]))->state->slot == 0) {
            return ((SkiesTask * *)&battle_character_tasks)[index];
        }
    }
    return 0;
}

static inline SkiesTask *find_owner(s32 id)
{
    SkiesTask *found;

    found = find_actor(id);
    if (found != 0) {
        return found;
    }
    return find_leader();
}

static inline s32 owns_turn(int id_wide)
{
    s16 id = (s16)id_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *found;
    s16 owner;
    s16 other;

    if (current_battle_phase == 7) {
        found = find_owner(id);
        if ((((BattleObject *)TASK_SLOT0(found))->state->flags_F0 & 0x8000) == 0) {
            return 1;
        }
    }
    battle_selection_pair_resolved(&owner, &other);
    if (owner == id) {
        return 1;
    }
    return 0;
}

static inline s32 special_alternate(BattleState *state)
{
    s32 result;

    if (state->slot >= 12) {
        result = 0x23;
    } else if (battle_slot_status_bits(state->slot, 0x400) != 0) {
        result = 0x23;
    } else if (battle_slot_status_bits(state->slot, 0x800) != 0) {
        switch (state->value_24) {
        default:
            result = 0x24;
            break;
        case 1:
        case 3:
            result = 0x25;
            break;
        }
    } else {
        result = 0x23;
    }

    return result;
}

static inline s32 queues_type(int type_wide)
{
    s16 type = (s16)type_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 queue = 1;

    switch (type) {
    case 2:
    case 7:
        queue = 0;
        break;
    }
    return queue;
}

s32 battle_actor_choose_and_queue_command(SkiesTask *object)
{
    s32 id;
    BattleState *state;
    BattleObject *inner;
    BattleState *actor;
    s16 entry;
    s16 type;
    s16 alternate;
    s16 kind;
    s32 chosen;
    s16 target;
    s16 second;

    alternate = kind = -1;
    inner = ((BattleObject *)TASK_SLOT0(object));
    actor = state = inner->state;
    if (state->flags_EC & 0x40000000) {
        type = state->scripted_event;
        switch (type) {
        case 0x18:
        case 0x19:
        case 0x1D:
        case 0x1E:
            alternate = actor->scripted_event_alternate;
            break;
        default:
            alternate = -1;
            break;
        }
    } else {
        kind = choose_kind(state, kind);
        type = kind;
        switch (kind) {
        case 0x18:
            alternate = battle_slots[actor->slot].value_06;
            break;
        case 0x19:
            alternate = battle_slots[actor->slot].value_06;
            break;
        case 0x1D:
            alternate = battle_slots[actor->slot].value_06;
            break;
        case 0x1E:
            alternate = special_alternate(actor);
            break;
        default:
            alternate = -1;
            break;
        }
    }
    if (battle_actor_may_start_action(object, type) == 0) {
        return 0;
    }
    actor->value_20 = actor->value_24;
    target = type;
    second = alternate;
    if (((s16 (*)(BattleObject *, s32, s32, s32))battle_actor_find_record_with_callback)(inner, type, alternate, 1) >= 0) {
        battle_actor_substitute_action(&type, &alternate, object);
    }
    entry = ((s16 (*)(BattleObject *, s32, s32, s32))battle_actor_find_record_with_callback)(inner, type, alternate, 0);
    if (entry >= 0) {
        if (battle_character_must_change_motion(actor, entry, type, alternate) != 0) {
            actor->value_26 = actor->value_20;
            if (actor->event_14 == 0x18) {
                actor->stored_10 = type;
            }
            actor->flags_50 &= ~0x200000U;
            actor->flags_EC &= ~0x8U;
            if (actor->flags_EC & 0x100000) {
                actor->saved_event = actor->event;
            }
            if (actor->owner_1DC != 0) {
                actor->secondary_04_unsigned = battle_slots[actor->slot].target;
                battle_actor_derive_request_bits(object);
            }
            switch (type) {
            case 0x10:
            case 0x17:
                target = actor->event_14;
                second = actor->alternate_16;
                break;
            case 0x1D:
                if (battle_route_key_classify(0x1D, second) != 0) {
                    target = actor->event_14;
                    second = actor->alternate_16;
                }
                break;
            }
            id = actor->slot;
            chosen = owns_turn(id);
            if (chosen && battle_state.main_task == 0) {
                if (queues_type(type)) {
                    actor->queued_event = type;
                    actor->queued_event_alternate = alternate;
                    actor->queued_target_210 = target;
                    actor->queued_target_212 = second;
                    actor->flags_F0 |= 0x20;
                    battle_resources_finish_cleanup();
                    if (battle_action_collect_candidates(object, battle_resource_registry, target, second) != 0) {
                        battle_start_character_file_loader();
                    }
                }
            }
            actor->previous_event = actor->event;
            actor->event = type;
            actor->event_alternate = alternate;
            actor->target_0C = target;
            actor->target_0E = second;
            actor->event_step = 0;
            actor->previous_record_index = actor->record_index;
            if (battle_actor_classify_state_record(actor) != 2) {
                actor->record_index = entry;
            }
            actor->action_ended = 0;
            actor->flags_EC &= ~0x20000U;
            return 1;
        }
    } else {
        if (actor->owner_1DC != 0) {
            battle_character_history_push(actor, (s8)actor->value_20);
            battle_slots[actor->slot].ready = 1;
        }
    }
    if (actor->flags_EC & 0x8000) {
        actor->flags_EC &= ~0x8000U;
    }
    return 0;
}

/* --- 0x80022850: per-frame handler of an enemy battle character --- */

/*
 * Departure from the decomp: the battle object keeps its model reference in retail layout
 * (battle_object.h), so its handle word (+0x10, a host registry node whose records
 * pointer is at host +0x30) is a guest address and the state stays the host pointer
 * at +0x50; the 0x29C battle state keeps retail layout, so its callback (+0xE0, a
 * retail function address) and its two record tables (+0x154, +0x158) are guest
 * addresses. ninja_records_allocate_from_object returns each table through a host local.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 places the enemy: it takes its registry slot (or the first free one)
 * unless it has an owner, sets its grid position from the slot (three per row),
 * loads both record tables from the model, records its height (battle_character_height_above_position) and
 * starts mode 1 (battle_actor_find_record_with_callback). State 1 runs the enemy update (battle_actor_choose_and_queue_command) and the
 * state's callback, and moves to state 2 once flag 0x400000 is set without flag
 * 0x80000 at +0x50. State 2 detaches the enemy, frees the state and kills the task.
 */

/* Index of the task's slot, or of the first free slot, in the task table. */
static inline s8 battle_enemy_character_frame_task_find_slot(BattleEnemyCharacterFrameTaskTask *task, s8 *index)
{
    BattleEnemyCharacterFrameTaskTask **walker = ((BattleEnemyCharacterFrameTaskTask * *)&battle_character_tasks) + *index;

    for (; *index < 14; ++walker, ++*index) {
        if (*walker == task) {
            return *index;
        }
        if (*walker == 0) {
            return *index;
        }
    }
    return *index;
}

/* Enter the placement state and return the reloaded owner. */
static inline BattleEnemyCharacterFrameTaskOwner *battle_enemy_character_frame_task_prepare_slot(BattleEnemyCharacterFrameTaskTask *task, s8 *index)
{
    BattleEnemyCharacterFrameTaskOwner *current;
    BattleEnemyCharacterFrameTaskState *place;

    *index = 0;
    task->state_19 = 1;
    current = task->owner_24;
    place = current->state_4C;
    if (place->field_1DC == 0) {
        *index = battle_enemy_character_frame_task_find_slot(task, index);
        if (place->slot_00 != *index && place->slot_00 < 12) {
            place->slot_00 = *index;
        }
    }
    return current;
}

void battle_enemy_character_frame_task(BattleEnemyCharacterFrameTaskTask *task)
{
    BattleEnemyCharacterFrameTaskOwner *owner = task->owner_24;
    BattleEnemyCharacterFrameTaskState *state = owner->state_4C;
    s8 i;
    s8 column;
    s8 row;
    s16 result;
    void *records;
    BattleEnemyCharacterFrameTaskOwner *current;
    BattleEnemyCharacterFrameTaskState *fresh;
    f32 scratch[4];

    switch (task->state_19) {
    case 0:
        current = battle_enemy_character_frame_task_prepare_slot(task, &i);
        row = i / 3;
        column = i % 3;
        current->x_1C = 3.0f * (15.0f * (f32)column);
        current->y_24 = 3.0f * (15.0f * (f32)row);
        current->x_1C -= 60.0f;
        current->y_24 -= 60.0f;
        ninja_records_allocate_from_object(((BattlePartyCharacterFrameTaskHolder *)HOST(owner->holder_10))->source_2C, &records);
        state->records_154 = GUEST(records);
        ninja_records_allocate_from_object(((BattlePartyCharacterFrameTaskHolder *)HOST(owner->holder_10))->source_2C, &records);
        state->records_158 = GUEST(records);
        state->height_15C = battle_character_height_above_position(state->slot_00, scratch);
        state->mode_06 = 1;
        fresh = owner->state_4C;
        result = battle_actor_find_record_with_callback(owner, fresh->mode_06, 0, 0);
        if (result >= 0) {
            fresh->field_1C = fresh->mode_06;
            fresh->field_12 = 0;
            fresh->field_E8 = fresh->field_E4;
            fresh->field_E4 = result;
            fresh->field_134 = 0;
        }
        state->field_134 = 0;
        break;
    case 1:
        battle_actor_choose_and_queue_command(task);
        ((void (*)(BattleEnemyCharacterFrameTaskTask *))HOST(state->callback_E0))(task);
        if ((state->flags_EC & 0x00400000) != 0 && (state->flags_50 & 0x00080000) == 0) {
            task->state_19 = 2;
        }
        break;
    case 2:
        battle_character_remove_from_registry(task);
        arena_free_list0_clone(state);
        task->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x80022A9C: requests release (state 2) of the menu icon task battle_menu_icon_task --- */

/* Requests release (state 2) of the menu icon task battle_menu_icon_task. */
void battle_menu_icon_request_release(void) {
    /* +0x19: task state */
    battle_menu_icon_task_ptr[0x19] = 2;
}

/* --- 0x80022AAC: create the menu icon task --- */

/*
 * Departure from the decomp: the
 * one-pointer payload holds a host pointer, so the block is sizeof(void *) instead of
 * retail's 4 bytes, which the 8-byte store overran.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header).
 *
 * Creates the menu icon task (battle_menu_icon_task) under task_layer4 in battle_menu_icon_task_ptr with a
 * one-pointer payload at slot 0 holding icon_owner (the menu data).
 */

/* Creates the menu icon task (battle_menu_icon_task) under task_layer4 with a
   one-pointer payload at +0x24 holding icon_owner (the menu data). */
void battle_menu_icon_create_task(void* icon_owner) {
    (*(SkiesTask* *)&battle_menu_icon_task_ptr) = task_set_task(task_layer4, battle_menu_icon_task);
    TASK_SLOT0(*(SkiesTask* *)&battle_menu_icon_task_ptr) = arena_allocate_tracked(sizeof(void *));
    *(void**)((void *)TASK_SLOT0(*(SkiesTask* *)&battle_menu_icon_task_ptr)) = icon_owner;
}

/* --- 0x80022B04: battle menu icon task --- */

/*
 * Departure from the decomp: its sprite table
 * is an array of host pointers (sprite_copy_draw_context_head results) private to this task, so it is
 * allocated at 14 host pointers instead of retail's 0x38 bytes (14 words), which the
 * host table overran.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header).
 *
 * Loads the menu's 14 icon sprites, then each frame places and draws the category
 * icons of the shown menu data; on close releases them.
 */

void battle_menu_icon_task(BattleMenuIconTaskState *state) {
    SpriteGroup *resource;
    f32 y;
    s32 i;
    s8 bits;
    s8 selected;
    f32 scale;

    switch (state->state) {
    case 0:
    case 0xFE:
        battle_menu_icon_blink_direction = 1;
        battle_menu_icon_blink = 0.0f;
        state->sprites = arena_allocate_tracked(14 * sizeof(*state->sprites));

        resource = sprite_file_find_group(battle_menu_sprites, 0x5F);
        state->sprites[0] = sprite_copy_draw_context_head(resource);
        resource = sprite_file_find_group(battle_menu_sprites, 0x60);
        state->sprites[1] = sprite_copy_draw_context_head(resource);
        resource = sprite_file_find_group(battle_menu_sprites, 0x62);
        state->sprites[3] = sprite_copy_draw_context_head(resource);
        resource = sprite_file_find_group(battle_menu_sprites, 0x63);
        state->sprites[4] = sprite_copy_draw_context_head(resource);
        resource = sprite_file_find_group(battle_menu_sprites, 0x61);
        state->sprites[2] = sprite_copy_draw_context_head(resource);
        resource = sprite_file_find_group(battle_menu_sprites, 0x64);
        state->sprites[5] = sprite_copy_draw_context_head(resource);
        resource = sprite_file_find_group(battle_menu_sprites, 0x65);
        state->sprites[6] = sprite_copy_draw_context_head(resource);
        resource = sprite_file_find_group(battle_menu_sprites, 0x60);
        state->sprites[7] = sprite_copy_draw_context_head(resource);
        resource = sprite_file_find_group(battle_menu_sprites, 0x62);
        state->sprites[9] = sprite_copy_draw_context_head(resource);
        resource = sprite_file_find_group(battle_menu_sprites, 0x63);
        state->sprites[10] = sprite_copy_draw_context_head(resource);
        resource = sprite_file_find_group(battle_menu_sprites, 0x61);
        state->sprites[8] = sprite_copy_draw_context_head(resource);
        resource = sprite_file_find_group(battle_menu_sprites, 0x64);
        state->sprites[11] = sprite_copy_draw_context_head(resource);
        resource = sprite_file_find_group(battle_menu_sprites, 0x65);
        state->sprites[12] = sprite_copy_draw_context_head(resource);
        resource = sprite_file_find_group(battle_menu_sprites, 0x66);
        state->sprites[13] = sprite_copy_draw_context_head(resource);

        state->state = 1;
        state->depth_20 = -1.3f;
        break;
    case 1:
        if (battle_menu_icon_blink > 1.0 || 0.0 > battle_menu_icon_blink) {
            battle_menu_icon_blink_direction *= -1;
        }

        y = -1.1003001f;
        battle_menu_icon_blink += ((f32)battle_menu_icon_blink_direction) / 15.0f;
        sprite_group_emit_battle_menu(state->sprites[0], 0, 0, y, 0.0f, 1.0f, 1.0f);
        y += 0.0001f;

        for (i = 0; i < 6; i++) {
            bits = state->menu_24[0]->enabled_02;
            if (bits & (1 << i)) {
                sprite_group_emit_battle_menu(state->sprites[i + 1], 0, 0, y, 0.0f, 1.0f, 1.0f);

                selected = state->menu_24[0]->selected_01;
                if (i == selected) {
                    scale = 1.0f;
                } else {
                    scale = 0.5f;
                }
                sprite_group_emit_battle_menu(state->sprites[i + 7], 0, 0, y, 0.0f, scale, 1.0f);
            }
        }

        y += 0.0001f;
        state->sprites[13]->origin_x_14 = (f32)(state->menu_24[0]->selected_01 * 0x18) + sprite_file_find_group(battle_menu_sprites, 0x66)->origin_x_14;
        sprite_group_emit_battle_menu(state->sprites[13], 0, 1, y, 0.0f, 1.0f, battle_menu_icon_blink);
        break;
    case 2:
        for (i = 0; i < 14; i++) {
            sprite_arena_release(state->sprites[i]);
            state->sprites[i] = 0;
        }
        state->state = 0xFF;
        break;
    case 0xFF:
        state->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x80022F0C: requests release (state 2) of the party status text task battle_status_panel_task --- */

/* Requests release (state 2) of the party status text task battle_status_panel_task. */
void battle_status_text_request_release(void) {
    /* +0x19: task state */
    battle_status_text_task_ptr[0x19] = 2;
}

/* --- 0x80022F1C: create the party status text task --- */

/*
 * Departure from the decomp: the
 * one-pointer payload holds a host pointer, so the block is sizeof(void *) instead of
 * retail's 4 bytes, which the 8-byte store overran.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header).
 *
 * Creates the party status text task (battle_status_panel_task) under task_layer4 in battle_status_text_task_ptr
 * with a one-pointer payload at slot 0 holding panel (the status panel).
 */

/* Creates the party status text task (battle_status_panel_task) under task_layer4 with
   a one-pointer payload at +0x24 holding panel (the status panel). */
void battle_status_text_create_task(void* panel) {
    (*(SkiesTask* *)&battle_status_text_task_ptr) = task_set_task(task_layer4, battle_status_panel_task);
    TASK_SLOT0(*(SkiesTask* *)&battle_status_text_task_ptr) = arena_allocate_tracked(sizeof(void *));
    *(void**)((void *)TASK_SLOT0(*(SkiesTask* *)&battle_status_text_task_ptr)) = panel;
}
