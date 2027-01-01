/*
 * party_members: party-member tasks and the weighted-state clock..
 */

#include "guest.h"
#include "ship_table.h"
#include "ship_route.h"
#include "crew_entry.h"
#include "task.h"
#include "field_script_state.h"
#include "field_actor.h"
#include "resource_data.h"

typedef unsigned char u8;
typedef signed int s32;
typedef float f32;
typedef signed short s16;
typedef unsigned int u32;
typedef unsigned short u16;
typedef double f64;
typedef signed char s8;

typedef struct ShipRouteStateTaskState {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    FieldActor *owner_24;
} ShipRouteStateTaskState;

typedef struct {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    void *handle_24;
} ShipObjectLifecycleStepTwinState;

typedef struct ShipOwnerApplyTransformAndActionOwner ShipOwnerApplyTransformAndActionOwner;
typedef struct ShipOwnerApplyTransformAndActionOwner {
    unsigned char pad_00[0x38];
    f32 value_38;
    f32 value_3C;
    f32 value_40;
    s32 value_44;
    s32 value_48;
    s32 value_4C;
    f32 value_50;
    f32 value_54;
    f32 value_58;
    unsigned char pad_5C[0x58];
    f32 value_B4;
    f32 value_B8;
    f32 value_BC;
    unsigned char pad_C0[0xAC];
    s16 value_16C;
    s16 value_16E;
} ShipOwnerApplyTransformAndActionOwner;

typedef struct ShipCrewEntryRegisterRecord {
    char pad_00[0x24];
    char name_24[1];
} ShipCrewEntryRegisterRecord;

typedef struct ShipCrewEntryRegisterValues {
    s32 value_00;
    s32 value_04;
    s32 value_08;
    s32 value_0C;
} ShipCrewEntryRegisterValues;

/* A CrewEntry seen as the task and four values, as ship_crew_entry_register writes it
 * (through a pointer to the values): CrewEntry's own fields would compile to other code. */
typedef struct ShipCrewEntryRegisterEntry {
    CrewTask *object_00;
    ShipCrewEntryRegisterValues values_04;
} ShipCrewEntryRegisterEntry;

typedef struct ShipResourceNamePrefixClassNameBlock {
    u8 pad_00[0x24];
    char name_24[1];
} ShipResourceNamePrefixClassNameBlock;

typedef struct ShipRouteTimelineFrameSlot {
    u8 pad_00[0x18];
    s32 flag_18;
    u8 pad_1C[0xF0];
} ShipRouteTimelineFrameSlot;

typedef struct ShipRouteEntriesRegisterGroupData {
    s32 count_00;
    u8 pad_04[0x38];
    s32 value_3C;
} ShipRouteEntriesRegisterGroupData;

typedef struct ShipRouteEntriesRegisterGroup {
    u8 pad_00[0x10];
    unsigned int data_10 /* guest address: ShipRouteEntriesRegisterGroupData * */;
} ShipRouteEntriesRegisterGroup;

typedef struct ShipRouteEntriesRegisterRecord {
    s32 value_00;
    u32 key_04;
} ShipRouteEntriesRegisterRecord;

typedef struct ShipRouteEntriesRegisterInput {
    s32 field_00;
    s32 field_04;
    s16 slot;
    s32 field_0C;
    s32 field_10;
} ShipRouteEntriesRegisterInput;

typedef struct ShipRouteEntriesRegisterShipRecord {
    u8 pad_00[0x14];
    s32 field_14;
    s32 field_18;
    u8 pad_1C[0xF0];
} ShipRouteEntriesRegisterShipRecord;

typedef struct ShipRouteEntriesRegisterShipState {
    u8 pad_000[0x24C];
    s32 field_24C;
    s32 field_250;
} ShipRouteEntriesRegisterShipState;

typedef struct RouteState {
    s32 field_00;
    s32 route_id_04;
    u8 pad_08[0xC];
} RouteState;


extern const char ship_warp_sound_bank[];
extern char ship_crew_entries_full_message[];
extern char ship_crew_prefix[];
extern char ship_search_error[];
extern char ship_route_entries_file[];
extern s32 ship_route_auxiliary_values[];
extern ShipRouteEntriesRegisterRecord ship_route_records[];
extern CrewEntry ship_crew_entries[];
extern ShipRoute ship_route_table[];
extern FieldScriptState field_script_state;
extern s8 script_byte_variables[];
extern u32 event_flag_bits[];
extern RouteState party_route;
extern s32 ship_route_timeline_idle;
extern int ship_route_mode;
extern f32 ship_battle_previous_clock;
extern s32 ship_route_entries_pending;
extern ShipBattleTable *ship_battle_table;
extern s32 field_after_ship_battle;
extern s32 ship_route_record_count;
extern int ship_round_running;
extern int ship_orders_pending;
extern s32 ship_party_menu_active;
extern s32 ship_party_menu_handle;
extern int ship_crew_entry_count;
extern void *ship_scene_camera;
extern ShipRouteRecord *ship_route_entry;
extern ShipRoute *ship_selected_route;
extern s32 enemy_ship_id;
extern int party_ship_id;
extern s32 ship_route_entry_index;
extern s32 ship_round_counter;
extern s32 ship_pending_route;
extern s32 ship_route_entry_count;
extern char *ship_scene_buffer;
extern s32 ship_rounds_per_turn;
extern s32 ship_rounds_elapsed;
extern s32 ship_turn_counter;
extern f32 ship_battle_clock_rate;
extern f32 ship_battle_clock;
extern s32 ship_route_finished;
extern s32 field_menu_allowed;
extern s32 player_control_locked;
extern CrewShipActor *player_actor;
extern CrewTask *player_task;
extern void *task_layer6;
extern char ship_crew_prefix_b[8];

extern void camera_view_request_start(int value);
extern void field_camera_task_create(void);
extern void route_task_release(ShipRouteStateTaskState *state);
extern CrewTask *field_record_spawned_object(s32 identifier);
extern void field_data_load_sync(char *path, s32 flags);
extern void ship_scripted_camera(void);
extern void ship_hud_tasks_shutdown(void);
extern void ship_hud_tasks_create(void);
extern void ship_summary_refresh_with_values(s32 count, s32 *values);
extern ShipRouteTimelineFrameSlot *ship_side_records(void);
extern u8 *ship_party_record(void);
extern void ship_command_entry_menu(void);
extern void ship_party_menu_close(void);
extern void ship_party_menu_reset(void);
extern void ship_battle_end_round(void);
extern void ship_clock_update_callback_empty(void);
extern void ship_state_store_float_as_int(void);
extern void ship_route_commit_selection(void);
extern void ship_route_entries_free(void);
extern void ship_route_scene_reset_globals(void);
extern void ship_route_segment_release(void);
extern void ship_route_owners_init(void);
extern void ship_route_refresh_frame(void);
extern void ship_owners_reset_work_blocks(void);
extern void ship_owner_update_frame(s32 flag);
extern void ship_diagnostic_format(const char *message, s32 index);
extern void ship_gauge_window_create(ShipRouteEntriesRegisterInput *input);
extern void ship_gauge_windows_shutdown(void);
extern void ship_shared_model_load(void);
extern void ship_cut_in_update_dispatch(void);
extern void ship_subsystem_update_two_stages(void);
extern void ship_route_file_free(void);
extern void ship_route_file_load(void);
extern void ship_battle_distribute_results(void);
extern void ship_battle_allocate_state(void);
extern s32 script_actor_step(FieldActor *owner);
extern void actor_script_state_free(FieldActor *owner);
extern void actor_script_state_create(ShipRouteStateTaskState *state);
extern void pad_rows_reset(void);
extern void fade_restart(void);
extern void debug_print_compiled_out(char *format, ...);
extern void arena_free_list0_clone(void *payload);
extern void *arena_allocate_counted_flagged_list0(s32 count, s32 size);
extern void matrix_rotate_by_object_mode(void *object, ShipOwnerApplyTransformAndActionOwner *owner);
extern void matrix_rotate_by_mode_masked(void *object, int value, s32 value0, s32 value1, s32 value2);
extern void actor_switch_motion(s32 index, FieldActor *owner, f32 value);
extern void audio_manager_stream_shutdown(void);
extern void task_release(void *context);
extern void task_run_scheduler_pass(void);
extern SkiesTask *task_create_after_parent(void *manager, void (*callback)(void));
extern int fn_8025EF48(const char *left, const char *right, u32 count);
extern s32 fn_8025EF88(const char *left, const char *right);
extern char *fn_8025F120(char *dst, const char *src);
extern void render_matrix_rotate_yxz(void *object, s32 value0, s32 value1, s32 value2);
extern void render_matrix_scale(void *object, f32 value0, f32 value1, f32 value2);
extern void render_matrix_translate(void *object, f32 value0, f32 value1, f32 value2);

void ship_route_state_task(ShipRouteStateTaskState *state);
void ship_object_lifecycle_step_twin(ShipObjectLifecycleStepTwinState *state);
void ship_owner_apply_transform_and_action(void *object, SkiesTask *state);
void ship_crew_entry_register(CrewTask *object);
void *ship_weighted_record_slot_base(void);
s32 ship_weighted_state_boundary_test(void);
void ship_weighted_clock_run(void);
void ship_weighted_clock_pause(void);
void ship_weighted_clock_reset(void);
void ship_battle_clock_step(void);
void ship_route_mode_select_and_update(void);
void ship_clock_route_entry(void);
s32 ship_resource_name_prefix_class(ResourceData *data);
CrewEntry *ship_crew_entry_find(int id);
void ship_route_timeline_frame(void);
void ship_route_segment_end(void);
void ship_route_entries_register(void);
void ship_battle_scene_reset(void);
int ship_route_id_is_500_or_more(void);

/* --- 0x801295EC: task: advance an asynchronous route state --- */

/*
 * ship_route_state_task: task: advance an asynchronous route state.
 *
 * Game: dispatches by state, updates the handle and finishes through the shared cleanup.
 * In: the task.
 * Out: none.
 * Side effects: writes the task.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_route_state_task(ShipRouteStateTaskState *state)
{
    FieldActor *owner = state->owner_24;

    switch (state->state_19) {
    case 0:
    case 0xFE:
        actor_script_state_create(state);
        owner->angle_20C = -1;
        state->state_19 = 1;
        break;
    case 1:
        if (script_actor_step(state->owner_24) == 0) {
            if (owner->angle_20C != ship_round_counter) {
                owner->angle_20C = ship_round_counter;
                actor_switch_motion(ship_round_counter % ship_rounds_per_turn,
                            owner,
                            1.0f);
            }
        }
        break;
    case 0xFF:
        actor_script_state_free(owner);
        route_task_release(state);
        break;
    }
}

/* --- 0x801296C4: advance or tear down an object by its lifecycle state (second copy) --- */

/*
 * ship_object_lifecycle_step_twin: advance or tear down an object by its lifecycle state (second copy).
 *
 * Game: as ship_object_lifecycle_step.
 * In: the object.
 * Out: none.
 * Side effects: writes the object.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_object_lifecycle_step_twin(ShipObjectLifecycleStepTwinState *state)
{
    switch (state->state_19) {
    case 0:
    case 254:
        actor_script_state_create(state);
        state->state_19 = 1;
        break;
    case 1:
        script_actor_step(state->handle_24);
        break;
    case 255:
        actor_script_state_free(state->handle_24);
        route_task_release(state);
        break;
    }
}

/* --- 0x80129750: apply an owner record's transform and action to an object --- */

/*
 * ship_owner_apply_transform_and_action: apply an owner record's transform and action to an object.
 *
 * Game: publishes the position, picks the indexed action configuration or the owner-driven setup,
 *   and publishes the trailing transform.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the object.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_owner_apply_transform_and_action(void *object, SkiesTask *state)
{
    ShipOwnerApplyTransformAndActionOwner *owner = ((ShipOwnerApplyTransformAndActionOwner *)TASK_SLOT0(state));

    if (owner->value_16C == 0) {
        render_matrix_translate(object, owner->value_38, owner->value_3C, owner->value_40);
        matrix_rotate_by_mode_masked(object,
                    owner->value_16E,
                    owner->value_44,
                    owner->value_48,
                    owner->value_4C);
    } else {
        render_matrix_translate(object, owner->value_38, owner->value_3C, owner->value_40);
        render_matrix_rotate_yxz(object, owner->value_44, owner->value_48, owner->value_4C);
        render_matrix_translate(object, owner->value_B4, owner->value_B8, owner->value_BC);
        matrix_rotate_by_object_mode(object, owner);
    }

    render_matrix_scale(object, owner->value_50, owner->value_54, owner->value_58);
}

/* --- 0x80129814: crew entry registration --- */

/*
 * Departure from the decomp: the task's
 * object (its 0x270-byte actor payload) keeps its retail layout, so its record slot
 * (+0x1C8) holds a guest address (guest.h) and is read through HOST(). The task's
 * slot 0 is at host +0x28, as the host header (task.h) has it; the ship_crew_entries
 * entries keep host task pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Reports (debug_print_compiled_out) when eight are already registered. A task whose record name
 * starts with either of two seven-character prefixes (ship_crew_prefix_b, ship_crew_prefix) is
 * appended to ship_crew_entries with both values 1000.
 */

/*
 * ship_crew_entry_register: registers a ship's task in the ship-battle crew entry table.
 *
 * Game: as a ship battle sets up, each ship actor (Little Jack, the enemy ship) gets an
 *   entry in ship_crew_entries whose value is the HP the battle screen shows and that sinks
 *   the ship; both values start at 1000 until ship_route_entries_register gives the real HP.
 * In: object, the ship task (actor payload in slot 0, record name at +0x24 of its field
 *   record +0x1C8). Reads the count ship_crew_entry_count.
 * Out: nothing.
 * Side effects: when the record name starts with one of two seven-character prefixes
 *   (ship_crew_prefix_b, ship_crew_prefix), appends {task, 1000, 1000} to ship_crew_entries and bumps
 *   ship_crew_entry_count; reports (debug_print_compiled_out) when eight are already registered.
 * Confirmed: read from code; the crew entry value as the ship's HP was found by an lldb
 *   watchpoint and per-250-frame logs in a Blackbeard replay (PR #91;
 *   the development notes "The HP that counts", docs/game/ship-battles.md).
 */
void ship_crew_entry_register(CrewTask *object)
{
    ShipCrewEntryRegisterEntry *entry;
    ShipCrewEntryRegisterValues *values;
    ShipCrewEntryRegisterRecord *record;

    if (ship_crew_entry_count >= 8) {
        debug_print_compiled_out(ship_crew_entries_full_message);
    }
    record = (ShipCrewEntryRegisterRecord *)HOST(object->actor_24->record_1C8);
    if (fn_8025EF48(record->name_24, ship_crew_prefix_b, 7) == 0
        || fn_8025EF48(record->name_24, ship_crew_prefix, 7) == 0) {
        entry = &((ShipCrewEntryRegisterEntry *)&ship_crew_entries)[ship_crew_entry_count];
        entry->object_00 = object;
        values = &entry->values_04;
        values->value_04 = 1000;
        values->value_08 = 1000;
        ship_crew_entry_count++;
    }
}

/* --- 0x801298CC: get the slot table base of the active weighted record --- */

/* Returns ship_scene_buffer + 4 * (u16 at +0x46 of the active weighted record's
   first entry); battle menus index the result as a record array. */
/*
 * ship_weighted_record_slot_base: get the slot table base of the active weighted record.
 *
 * Game: returns ship_scene_buffer + 4 * the active entry's index.
 * In: none.
 * Out: the pointer.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void *ship_weighted_record_slot_base(void) {
    ShipRoute *state = ship_selected_route;
    char *base = ship_scene_buffer;

    return base + (state->records->value_46 << 2);
}

/* --- 0x801298E8: weighted-state boundary test for ship_route_commit_selection --- */

/* Weighted-state boundary test for ship_route_commit_selection: non-zero when the clock is
   0 or at the current entry's start; 2 on multiples of ship_rounds_per_turn. */
s32 ship_weighted_state_boundary_test(void) {
    if (0.0f == ship_battle_clock) { /* clock == 0.0f */
        return !(ship_round_counter % ship_rounds_per_turn) + 1;
    }

    if (ship_selected_route != 0 && ship_battle_clock == (f32)ship_route_entry->start) {
        return !(ship_round_counter % ship_rounds_per_turn) + 1;
    }

    return 0;
}

/* --- 0x80129988: runs the weighted-state clock --- */

/* Runs the weighted-state clock: step ship_battle_clock_rate = 1.0f. */
void ship_weighted_clock_run(void) {
    ship_battle_clock_rate = 1.0f;
}

/* --- 0x80129994: pauses the weighted-state clock --- */

/* Pauses the weighted-state clock: step ship_battle_clock_rate = 0.0f. */
void ship_weighted_clock_pause(void) {
    ship_battle_clock_rate = 0.0f;
}

/* --- 0x801299A0: resets the weighted-state clock to 0.0f and the previous clock to -1.0f --- */

/* Resets the weighted-state clock to 0.0f and the previous clock to -1.0f. */
void ship_weighted_clock_reset(void) {
    f32 value_0 = 0.0f;
    f32 value_1 = -1.0f;
    ship_battle_clock = value_0;
    ship_battle_previous_clock = value_1;
}

/* --- 0x801299B4: battle clock step and the stop at the end of a turn --- */

static inline s32 route_active(s32 route_id) {
    return route_id >= 0x1F4;
}

void ship_battle_clock_step(void) {
    s32 sum;
    s32 count;
    s32 active;
    ShipRouteRecord *entry;
    f32 current;

    active = route_active(*(s32 *)(((u8 *)&party_route) + 4));
    if (active == 0) {
        return;
    }

    ship_battle_previous_clock = ship_battle_clock;
    if (ship_party_menu_handle == 1) {
        ship_party_menu_active = 0;
    }

    ship_battle_clock += ship_battle_clock_rate;
    ship_route_refresh_frame();

    current = ship_battle_clock;
    entry = ship_route_entry;
    sum = entry->start + entry->duration;
    if (current >= (f32)sum) {
        if (ship_battle_previous_clock != current) {
            ship_clock_update_callback_empty();
            count = ship_round_counter + 1;
            ship_round_counter = count;
            if (count % ship_rounds_per_turn == 0) {
                ship_battle_clock_rate = 0.0f;
                ship_turn_counter++;
            }
        }
    }
}

/* --- 0x80129AA4: select the route's object on a mode change and update it --- */

static inline CrewEntry *find_entry(int id, CrewEntry *entry, int count) {
    CrewEntry *found = 0;

    while (count > 0) {
        if (id == entry->task_00->actor_24->id_17A) {
            found = entry;
        }
        entry++;
        count--;
    }

    return found;
}

static inline CrewEntry *lookup_entry(int id) {
    CrewEntry *found;

    if (id == 0xFFFF) {
        id = party_ship_id;
    }

    found = find_entry(id, ship_crew_entries, ship_crew_entry_count);

    if (found == 0) {
        debug_print_compiled_out(ship_search_error, id); /* "Search Ship Error %d" */
    }

    return found;
}

static inline int ship_route_mode_select_and_update_route_active(int route_id) {
    return route_id >= 500;
}
/* Route update while the route id >= 500: on a mode change selects the
   ship entry for the current weighted entry's id (sets the focused object
   and actor), handles the pending reset, then runs the two route updates. */
/*
 * ship_route_mode_select_and_update: select the route's object on a mode change and update it.
 *
 * Game: while the route is active finds the mode's object by id (with the 0xFFFF fallback) and
 *   reports a miss.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the route state.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_route_mode_select_and_update(void) {
    int active = ship_route_mode_select_and_update_route_active(*(int *)(((unsigned char *)&party_route) + 4));
    int mode;
    if (active == 0)
        return;
    mode = script_byte_variables[0x10B];
    if (mode != ship_route_mode) {
        int id;
        CrewEntry *found;
        ship_route_mode = mode;
        if (mode == 0)
            id = 0;
        else
            id = ship_route_entry->ship_id;
        found = lookup_entry(id);
        /* Retail dereferences a null result after the (no-op) error print. */
        player_task = found->task_00;
        player_actor = found->task_00->actor_24;
    }
    if (ship_orders_pending == 1 && ship_party_menu_active == 0) {
        ship_subsystem_update_two_stages();
        ship_orders_pending = 0;
        ship_round_running = 1;
    }
    ship_cut_in_update_dispatch();
    ship_owners_reset_work_blocks();
}

/* --- 0x80129BD4: route entry for the clock --- */

/* Selects the weighted entry for the current clock: wraps the clock at the
   record total, finds the first entry whose cumulative weight exceeds it,
   and publishes its pointer and id. */
void ship_clock_route_entry(void) {
    ShipRoute *state = ship_selected_route;
    s32 count;
    s32 i;
    s32 sum;

    if (ship_battle_clock >= (f32)state->total) {
        ship_battle_clock = 0.0f;
        ship_battle_previous_clock = -1.0f;
    }

    sum = 0;
    i = 0;
    count = state->count;
    while (count > 0) {
        sum += state->records[i].duration;
        if ((f32)sum > ship_battle_clock) {
            ship_route_entry_index = i;
            break;
        }
        i++;
        count--;
    }

    /* With no hit ship_route_entry_index keeps its previous value. */
    ship_route_entry = (ShipRouteRecord *)((char *)state->records + ship_route_entry_index * 0x58);
    enemy_ship_id = ship_route_entry->ship_id;
}

/* --- 0x80129CA8: classify a resource name by its prefix --- */

/*
 * ship_resource_name_prefix_class: classify a resource name by its prefix.
 *
 * Game: returns 0 or 1 for the two known prefixes and reports an unknown one.
 * In: as the decompiled source.
 * Out: the class.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_resource_name_prefix_class(ResourceData *data) {
    char name[0x38];
    const char *const messages = ship_warp_sound_bank;

    fn_8025F120(name, ((ShipResourceNamePrefixClassNameBlock *)skies_host_address(data->name_block))->name_24);
    name[8] = 0;

    if (fn_8025EF88(name, messages + 0x7C) == 0) {
        return 0;
    }

    if (fn_8025EF88(name, messages + 0x58) == 0) {
        return 1;
    }

    ship_diagnostic_format(messages + 0x88, data->field_17A);
    return 0;
}

/* --- 0x80129D40: crew entry lookup by id --- */

CrewEntry *ship_crew_entry_find(int id) {
    CrewEntry *found;

    if (id == 0xFFFF) {
        id = party_ship_id;
    }

    found = find_entry(id, ship_crew_entries, ship_crew_entry_count);

    if (found == 0) {
        debug_print_compiled_out(ship_search_error, id);
    }

    return found;
}

/* --- 0x80129DD0: route timeline per frame --- */

static inline CrewEntry *search_ship(s32 id)
{
    CrewEntry *found;
    s32 i;

    if (id == 0xFFFF) {
        id = party_ship_id;
    }
    found = 0;
    for (i = 0; i < ship_crew_entry_count; i++) {
        if (id == ship_crew_entries[i].task_00->actor_24->id_17A) {
            found = &ship_crew_entries[i];
        }
    }
    if (found == 0) {
        debug_print_compiled_out(ship_search_error, id);
    }
    return found;
}

static inline void select_row(ShipRoute *route)
{
    s32 i;
    s32 sum = 0;

    for (i = 0; i < route->count; i++) {
        sum += route->records[i].duration;
        if ((f32)sum > ship_battle_clock) {
            ship_route_entry_index = i;
            break;
        }
    }
}

void ship_route_timeline_frame(void)
{
    u32 ready;
    ShipRoute *route;
    ShipRouteRecord *row;
    s32 mode;
    s32 flag;
    CrewEntry *first;
    CrewEntry *second;
    u8 *status;
    s8 ratio;
    s8 ratio2;
    ShipRouteTimelineFrameSlot *slots;

    ready = *(s32 *)(((u8 *)&party_route) + 4) >= 500;
    if (ready == 0) {
        return;
    }
    player_control_locked = 1;
    route = ship_selected_route;
    field_menu_allowed = 0;
    if (ship_battle_clock >= (f32)route->total) {
        ship_battle_clock = 0.0f;
        ship_battle_previous_clock = -1.0f;
    }
    select_row(route);
    row = &route->records[ship_route_entry_index];
    ship_route_entry = row;
    enemy_ship_id = row->ship_id;
    ship_route_commit_selection();
    if (0.0f == ship_battle_clock) {
        if (ship_round_counter % ship_rounds_per_turn == 0) {
            mode = 2;
        } else {
            mode = 1;
        }
    } else if (ship_selected_route != 0 && ship_battle_clock == (f32)ship_route_entry->start) {
        if (ship_round_counter % ship_rounds_per_turn == 0) {
            mode = 2;
        } else {
            mode = 1;
        }
    } else {
        mode = 0;
    }
    if (mode != 0) {
        flag = 0;
        if (mode == 2) {
            ((u8 *)&script_byte_variables)[0x101] = 0;
            flag = 1;
            ship_battle_clock_rate = 0.0f;
            if (ship_route_timeline_idle == 0) {
                ship_battle_end_round();
                ship_round_running = 0;
            }
        } else {
            ((u8 *)&script_byte_variables)[0x101] = 1;
        }
        ship_owner_update_frame(flag);
        ship_route_timeline_idle = 1;
        ship_route_finished = 1;
    } else {
        if (ship_battle_clock == (f32)(ship_route_entry->start + ship_route_entry->duration) - 1.0f) {
            ((u8 *)&script_byte_variables)[0x101] = 3;
        } else {
            ((u8 *)&script_byte_variables)[0x101] = 2;
        }
        ship_route_timeline_idle = 0;
    }
    if (0.0f == ship_battle_clock_rate) {
        ((u8 *)&script_byte_variables)[0x100] = 0;
    } else {
        ((u8 *)&script_byte_variables)[0x100] = 1;
    }
    first = search_ship(party_ship_id);
    status = ship_party_record();
    ratio = first->value_08 * 100 / first->maximum_0C;
    if (ratio == 0 && (first->value_08 != 0 || *(s32 *)(status + 0x250) != 0)) {
        ratio = 1;
    }
    ((u8 *)&script_byte_variables)[0x105] = ratio;
    second = search_ship(enemy_ship_id);
    slots = ship_side_records();
    ratio2 = second->value_08 * 100 / second->maximum_0C;
    if (ratio2 == 0 && (second->value_08 != 0 || slots[second->index_10].flag_18 != 0)) {
        ratio2 = 1;
    }
    ((u8 *)&script_byte_variables)[0x106] = ratio2;
    if (ship_turn_counter > 100) {
        ((u8 *)&script_byte_variables)[0x107] = 100;
    } else {
        ((u8 *)&script_byte_variables)[0x107] = ship_turn_counter;
    }
    ((u8 *)&script_byte_variables)[0x108] = ship_round_counter % ship_rounds_per_turn;
    ship_command_entry_menu();
    if (ship_party_menu_handle == 1) {
        ((u8 *)&script_byte_variables)[0x102] = 1;
    } else {
        ((u8 *)&script_byte_variables)[0x102] = 0;
    }
    ship_state_store_float_as_int();
}

/* --- 0x8012A26C: end a route segment --- */

static inline void ship_route_segment_end_release(void *payload)
{
    if (payload != 0) {
        arena_free_list0_clone(payload);
    }
}

/*
 * ship_route_segment_end: end a route segment.
 *
 * Game: ends a ship battle as its field is left (field_mode_leave, after field_mode_teardown has freed
 *   the actors). Below route id 500 only clears field_after_ship_battle; otherwise closes the gauges,
 *   hands out the results and releases the battle's records, files and camera task.
 * In: none.
 * Out: none.
 * Side effects: frees; runs six scheduler passes (ship_gauge_windows_shutdown); sets
 *   field_after_ship_battle (the results screen follows) unless the party's ship sank; unlocks the player and the field menu.
 * Confirmed: ASan replays of two story sessions (battles 524 and 530) and of the Blackbeard battle
 *   entered by its own scene (500) all stopped here, in ship_scripted_camera under the first of the
 *   six passes; the last one then stopped on the outcome read from the freed table (2026-12-15;
 *   the development notes).
 */
void ship_route_segment_end(void)
{
    s32 i;
    s32 sunk;
    u32 ready;

    ready = *(s32 *)(((u8 *)&party_route) + 4) >= 500;
    if (ready == 0) {
        field_after_ship_battle = 0;
        return;
    }
    /* Departure: the battle camera lets go of its anchor and scene actor here. field_mode_leave has
     * just freed every actor, and ship_gauge_windows_shutdown runs the tasks six more times: retail's
     * ship_scripted_camera reads the freed actor on each pass (its bytes are still there). With no
     * actor it waits, as it does before a battle's script binds one. */
    ((s32 *)TASK_SLOT0(*(SkiesTask * *)&ship_scene_camera))[0] = 0;
    ((s32 *)TASK_SLOT0(*(SkiesTask * *)&ship_scene_camera))[1] = 0;
    ship_gauge_windows_shutdown();
    /* Departure: retail reads the row's outcome at the end, out of the table
     * ship_battle_distribute_results has freed by then; nothing writes it in between. */
    sunk = ship_battle_table->rows[ship_route_entry_index].status == 2;
    ship_battle_distribute_results();
    ship_route_segment_release();
    ship_party_menu_close();
    if (ship_route_entries_pending == 1) {
        ship_hud_tasks_shutdown();
        ship_route_entries_pending = 0;
    }
    ship_route_file_free();
    ship_route_entries_free();
    for (i = 0; i < ship_route_entry_count; i++) {
        if (ship_route_table[i].records != 0) {
            ship_route_segment_end_release(ship_route_table[i].records);
            ship_route_table[i].records = 0;
        }
    }
    ship_route_entry_count = 0;
    task_release(ship_scene_camera);
    player_control_locked = 0;
    field_menu_allowed = 1;
    audio_manager_stream_shutdown();
    fade_restart();
    field_script_state.pending = 0;
    if (!sunk) {
        field_after_ship_battle = 1;
    }
}

/* --- 0x8012A39C: register the ship route entries --- */

static inline s32 route_auxiliary(CrewShipActor *route) {
    ShipRouteEntriesRegisterGroupData *data = ((ShipRouteEntriesRegisterGroupData *)skies_host_address(((ShipRouteEntriesRegisterGroup *)skies_host_address(route->record_1C8))->data_10));

    if (data->count_00 > 0xE) {
        return data->value_3C;
    }
    return 0;
}

static inline s32 find_record_value(u32 key) {
    s32 value = 0;
    s32 i;

    for (i = 0; i < ship_route_record_count; i++) {
        if (ship_route_records[i].key_04 == key) {
            value = ship_route_records[i].value_00;
            break;
        }
    }
    return value;
}

/* Second copy of find_record_value for the idle-route branch. Matching note: retail colours the
 * two inlined lookups differently (value below the index here, above it in the active branch),
 * which one shared helper cannot reproduce. */
static inline s32 find_idle_record_value(u32 key) {
    s32 i;
    s32 value = 0;

    for (i = 0; i < ship_route_record_count; i++) {
        if (ship_route_records[i].key_04 == key) {
            value = ship_route_records[i].value_00;
            break;
        }
    }
    return value;
}

/*
 * ship_route_entries_register: register the ship route entries.
 *
 * Game: once the route id reaches 500 rebuilds the entry list and submits one record per entry to
 *   ship_gauge_window_create.
 * In: none.
 * Out: none.
 * Side effects: creates tasks.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_route_entries_register(void) {
    u32 ready;
    s32 count;
    s32 i;
    ShipRouteEntriesRegisterShipRecord *records;
    ShipRouteEntriesRegisterShipState *state;
    ShipRouteEntriesRegisterInput input;

    ready = *(s32 *)(((u8 *)&party_route) + 4) >= 500;
    if (ready == 0) {
        return;
    }
    ((u8 *)&script_byte_variables)[0x10B] = 0;
    (*(CrewTask * *)&player_task) = field_record_spawned_object(0);
    (*(CrewShipActor * *)&player_actor) = (*(CrewTask * *)&player_task)->actor_24;
    camera_view_request_start(0);

    count = 0;
    for (i = 0; i < ship_crew_entry_count; i++) {
        CrewShipActor *route = ship_crew_entries[i].task_00->actor_24;

        if (route->id_17A != 0) {
            ship_route_auxiliary_values[count] = route_auxiliary(route);
            ship_crew_entries[i].index_10 = count;
            count++;
        } else {
            ship_crew_entries[i].index_10 = route_auxiliary(route);
        }
    }
    ship_summary_refresh_with_values(count, ship_route_auxiliary_values);
    records = ship_side_records();
    state = ship_party_record();
    ship_shared_model_load();

    count = 0;
    for (i = 0; i < ship_crew_entry_count; i++) {
        if (ship_crew_entries[i].task_00->actor_24->id_17A != 0) {
            input.slot = count + 1;
            input.field_00 = find_record_value(ship_crew_entries[i].task_00->actor_24->id_17A);
            input.field_04 = 0;
            input.field_0C = records[ship_crew_entries[i].index_10].field_14;
            ship_crew_entries[i].maximum_0C = input.field_0C;
            input.field_10 = records[ship_crew_entries[i].index_10].field_18;
            ship_crew_entries[i].value_08 = input.field_10;
            ship_crew_entries[i].flags_04 = 0;
            ship_gauge_window_create(&input);
            count++;
        } else {
            input.slot = 0;
            input.field_00 = find_idle_record_value(ship_crew_entries[i].task_00->actor_24->id_17A);
            input.field_04 = 0;
            input.field_0C = state->field_24C;
            ship_crew_entries[i].maximum_0C = input.field_0C;
            input.field_10 = state->field_250;
            ship_crew_entries[i].value_08 = input.field_10;
            ship_crew_entries[i].flags_04 = 0;
            ship_gauge_window_create(&input);
        }
    }
    ship_party_menu_reset();
    ship_route_entries_pending = 1;
    ship_hud_tasks_create();
}

/* --- 0x8012A634: ship-battle scene reset --- */

/*
 * Departure from the decomp: the route table ship_route_table has host layout (ship_route_segment_end, ship_script_publish_parameter_record and
 * the other readers declare its 32 entries as two s32 and a record pointer, 16 host
 * bytes each), so its entries are cleared through that layout. The decomp cleared it
 * as four 0x60-byte blocks of s32 words with a pointer at +0x08, which on the host
 * stored over the later entries' pointers in halves and left the table's tail as it
 * was.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Only when the route id (party_route +4) is at least 500: resets the field-scene
 * globals, counts the set flags 0x408 .. 0x40D, clears the eight entries ship_crew_entries
 * and the route table, creates the task ship_scripted_camera with its 0x70-byte state, runs the
 * scene's reset helpers and loads ship_route_entries_file (field_data_load_sync).
 */

/* ship_route_segment_end's layout: 32 entries, retail 12 bytes each, host 16. */

/* skies: counts the ship battles set up, for who must know that the crew entries are this one's
 * (src/features/companion/companion.c). */
unsigned int skies_ship_scene_resets;

static inline s32 ship_battle_scene_reset_route_active(s32 route_id)
{
    return route_id >= 500;
}

/*
 * ship_battle_scene_reset: resets the field scene for a ship battle.
 *
 * Game: runs when a ship battle's route is active (route id at party_route + 4 is 500 or
 *   more; the first battle, the Blackbeard, is 500), once per battle phase: clears the
 *   crew entries and route table, creates the battle's scripted camera and loads a
 *   file (ship_route_entries_file).
 * In: none. Reads the route id and the event flags 0x408..0x40D.
 * Out: nothing.
 * Side effects: resets the field-scene globals, clears ship_crew_entries and the route table
 *   ship_route_table, creates the camera task ship_scripted_camera with its 0x70-byte record (mode
 *   word at +0x08 set to 1), runs the reset helpers (ship_battle_allocate_state calls ship_battle_create_table, which
 *   allocates the ship-battle table ship_battle_table) and loads ship_route_entries_file (field_data_load_sync).
 * Confirmed: read from code and replays of the Blackbeard battle (PR #91, PR #93;
 *   docs/game/ship-battles.md "Starting one", the development notes).
 */
void ship_battle_scene_reset(void)
{
    s32 active = ship_battle_scene_reset_route_active(*(s32 *)(((u8 *)&party_route) + 4));
    u32 i;
    u32 flag;

    if (active == 0) {
        return;
    }
    pad_rows_reset();
    ship_route_entry = 0;
    party_ship_id = 0;
    enemy_ship_id = -1;
    ship_battle_clock = 0.0f;
    ship_battle_previous_clock = -1.0f;
    ship_battle_clock_rate = 0.0f;
    ship_turn_counter = 0;
    ship_rounds_elapsed = 0;
    ship_round_counter = 0;
    ship_route_entry_index = 0;
    (*(SkiesTask * *)&ship_scene_camera) = 0;
    ship_orders_pending = 0;
    ship_route_record_count = 0;
    ship_route_timeline_idle = 1;
    ship_round_running = 0;
    ship_route_scene_reset_globals();
    ship_route_file_load();
    ship_rounds_per_turn = 0;
    for (i = 0x408; i < 0x40E; i++) {
        flag = event_flag_bits[i >> 5] & (1 << (i & 0x1F));
        flag = flag != 0;
        if (flag) {
            ship_rounds_per_turn++;
        }
    }
    ship_crew_entry_count = 0;
    for (i = 0; i < 8; i++) {
        ship_crew_entries[i].task_00 = 0;
    }
    skies_ship_scene_resets++; /* skies */
    ship_pending_route = -1;
    ship_route_entry_count = 0;
    for (i = 0; i < 32; i++) {
        ship_route_table[i].count = 0;
        ship_route_table[i].total = 0;
        ship_route_table[i].records = 0;
    }
    (*(void * *)&player_task) = 0;
    script_byte_variables[0x101] = 0;
    script_byte_variables[0x100] = 0;
    script_byte_variables[0x107] = 0;
    script_byte_variables[0x108] = 0;
    script_byte_variables[0x109] = 0;
    script_byte_variables[0x10B] = 0;
    script_byte_variables[0x10D] = 0;
    (*(void * *)&player_actor) = 0;
    ship_route_mode = 0;
    field_camera_task_create();
    (*(SkiesTask * *)&ship_scene_camera) = task_create_after_parent(task_layer6, ship_scripted_camera);
    TASK_SLOT0(*(SkiesTask * *)&ship_scene_camera) = arena_allocate_counted_flagged_list0(1, 0x70);
    ((s32 *)TASK_SLOT0(*(SkiesTask * *)&ship_scene_camera))[0] = 0;
    ((s32 *)TASK_SLOT0(*(SkiesTask * *)&ship_scene_camera))[2] = 1;
    ship_battle_allocate_state();
    ship_route_owners_init();
    field_data_load_sync(ship_route_entries_file, 0x7FFF);
    task_run_scheduler_pass();
}

/* --- 0x8012A8DC: test whether the route id is 500 or more --- */

/*
 * ship_route_id_is_500_or_more: test whether the route id is 500 or more.
 *
 * Game: as titled.
 * In: none.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_route_id_is_500_or_more(void) {
    return party_route.route_id_04 >= 500;
}
