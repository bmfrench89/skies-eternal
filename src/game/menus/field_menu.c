/*
 * field_menu: the field menu: its root task, the screen task and the opener.
 */

#include "task.h"
#include "menu_payload.h"
#include "guest.h"
#include "archive_data.h"
#include "menu_page.h"
#include "pad_record.h"
#include "crew_record.h"
#include "game_progress.h"

extern const char *skies_language_string(const char *us);

typedef unsigned char u8;

typedef signed char s8;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;
typedef signed short s16;
typedef unsigned short u16;

typedef SkiesTask FieldMenuOpenerTask;

typedef struct FieldMenuReleaseArchiveRecord {
    u8 pad_00[0x20];
    GuestPtr textures_20;
} FieldMenuReleaseArchiveRecord;

typedef struct FieldMenuReleaseArchiveModel {
    u8 pad_00[4];
    GuestPtr records_04; /* FieldMenuReleaseArchiveRecord[] */
} FieldMenuReleaseArchiveModel;

typedef struct FieldMenuLoadArchiveResourceOwner {
    char pad_00[0x20];
    GuestPtr model_20;
} FieldMenuLoadArchiveResourceOwner;

typedef struct FieldMenuLoadArchiveResource {
    char pad_00[4];
    GuestPtr owner_04; /* FieldMenuLoadArchiveResourceOwner[] */
} FieldMenuLoadArchiveResource;

typedef struct ShipEquipmentRemoveFromInventoryState {
    u8 pad_00[0x18];
    s16 first_18[5];
    s16 second_22[3];
} ShipEquipmentRemoveFromInventoryState;

typedef struct GridMapEntry {
    u32 field_00[9];
    int key_24;
} GridMapEntry;

/* A journal entry (panel_labels): its number, the story flag that writes it and its title. The title
 * is a host pointer, so a record is 0x10 bytes here (0xC in retail). */
typedef struct GridEntry {
    u32 field0, bitmap_index;
    const char *title;
} GridEntry;

typedef struct FieldMenuListHasTwoFoundGridMapEntry {
    u32 fields[9];
    int key;
} FieldMenuListHasTwoFoundGridMapEntry;

typedef struct GridSearch {
    int row_00;
    int column_04;
    int direction_08;
    int mode_0C;
    int result_index_10;
    int found_14;
} GridSearch;

typedef struct FieldMenuGridCellCountGridEntry {
    s32 field_00[9];
    s32 key_24;
} FieldMenuGridCellCountGridEntry;

typedef struct FieldMenuGridCellCountCursor {
    s32 row_00;
    s32 column_04;
    s32 direction_08;
    s32 wide_0C;
    s32 index_10;
    s32 found_14;
} FieldMenuGridCellCountCursor;

typedef struct SettingsApplyRumbleGlobals {
    char pad_00[0x8B4];
    s32 busy_8B4;
} SettingsApplyRumbleGlobals;

typedef struct SettingsApplyRumbleProbe {
    char pad_00[0x08];
    s32 ready_08;
} SettingsApplyRumbleProbe;

typedef struct FieldMenuFormatListSelectionGridIterator {
    s32 index;
    FieldMenuGridCellCountGridEntry *entry;
} FieldMenuFormatListSelectionGridIterator;

typedef struct FieldMenuListEntryFoundConfig {
    u8 pad_000[0x70C];
    s32 mode_70C;
} FieldMenuListEntryFoundConfig;

typedef struct FieldMenuSelectedGridRowTable {
    u8 pad_00[4];
    int data_04;
    u8 pad_08[0x3C];
    int index_44;
} FieldMenuSelectedGridRowTable;

typedef struct CrewRoleNameRecordEntry {
    u8 bytes[9];
} CrewRoleNameRecordEntry;

typedef struct QueryRow {
    u8 state;
    s8 status;
    u8 category;
    u8 unknown03[3];
    s16 id;
    u8 unknown08[4];
    u32 first, second;
} QueryRow;

typedef struct Query {
    s32 member, category;
    u8 page;
    s8 pages;
    u8 flag, unknown0B[5];
    QueryRow rows[6];
} Query;

typedef struct Config {
    u8 unknown00[0x52C];
    s32 member;
    u8 unknown530[0x1C];
    s32 category;
} Config;

_Static_assert(__builtin_offsetof(FieldMenuReleaseArchiveModel, records_04) == 0x04, "the model file's records word is +0x04 (model_data.h)");
_Static_assert(__builtin_offsetof(FieldMenuReleaseArchiveRecord, textures_20) == 0x20, "a record's texture list is +0x20 (model_data.h)");
_Static_assert(__builtin_offsetof(FieldMenuLoadArchiveResource, owner_04) == 0x04, "the model file's records word is +0x04 (model_data.h)");
_Static_assert(__builtin_offsetof(FieldMenuLoadArchiveResourceOwner, model_20) == 0x20, "a record's texture list is +0x20 (model_data.h)");
_Static_assert(__builtin_offsetof(FieldMenuSelectedGridRowTable, index_44) == 0x44, "the cursor is retail +0x44 of the table");

extern const char field_menu_opener_path[];
extern char vm_exploration_count_stub_message[];
extern char settings_vm_option_available_stub_message[];
extern char field_menu_format_list_selection_format1[];
extern char field_menu_format_list_selection_format2[];
extern CrewRoleNameRecordEntry crew_role_names[];
extern GridEntry panel_labels[];
extern FieldMenuGridCellCountGridEntry discovery_entries[];
extern void* crew_help_texts[];
extern s32 rumble_option_probe[];
extern char menu_page_records[];
extern void *menu_sound_handles[];
extern s8 script_byte_variables[];
extern u32 event_flag_bits[];
extern int inventory_sort_order;
extern int inventory_sort_toggle;
extern void *field_menu_sprites0;
extern void *field_menu_sprites;
extern void *field_menu_sprites2;
extern void *field_menu_sprites3;
extern void *field_menu_archive;
extern FieldMenuOpenerTask *field_menu_screen_controller;
extern void *field_menu_archive_request;
extern int field_menu_no_request;
extern SkiesTask *field_menu_root;
extern s32 field_menu_screen;
extern void *field_menu_opener;
extern s32 equipment_changes_shown;
extern s32 lbl_8034712C;
extern s32 lbl_80347130;
extern u8 rumble_sample_packet[5];
extern s32 rumble_sample_frames;
extern s32 rumble_sample_pad;
extern int sound_mode_setting;
extern s8 settings_option_values;
extern u32 field_menu_sound_handles[2];
extern void *menu_pad_index;
extern s32 field_menu_open_enabled;
extern s32 field_menu_open;
extern s32 field_menu_allowed;
extern s32 player_control_locked;
extern s32 screen_fading;
extern s32 field_fog_enabled;
extern void *task_layer2;
extern void *task_layer1;
extern s32 reset_in_progress;
extern FieldMenuReleaseArchiveModel *field_menu_status_model;

extern s32 camera_kind_current(void);
extern void route_manager_request_end(void);
extern void route_manager_create(void);
extern s32 rumble_active_controller(void);
extern s32 field_menu_ship_target_available(void);
extern void field_menu_select_screen_record(s32 next);
extern void field_menu_clear_page_records(void);
extern void field_menu_active_state(void);
extern void field_menu_request_close_nodes(void);
extern void field_menu_build_node_set(void);
extern void field_menu_fill_party_descriptor(void);
extern void *menu_sound_play(int slot);
extern void menu_input_repeat_reset(void);
extern void inventory_remove_count(int id, s32 mode);
extern void inventory_add_count(int id, s32 mode);
extern void draw_context_reapply_full(void);
extern void draw_context_pop(s32 mode);
extern s32 draw_context_push(void *record);
extern void draw_context_init_default(void *record);
extern void fade_start_from_black(f32 value);
extern void fade_start_to_black(f32 value);
extern void *file_request_take_result(void *owner);
extern void menu_sprite_model_release(void);
extern void menu_sprite_model_load(void);
extern void sprite_file_release_table(void *resource);
extern void sprite_file_index(void *resource, void *file);
extern s32 rumble_stop_and_clear(s32 handle);
extern s32 rumble_channel_available(s32 value);
extern FieldMenuLoadArchiveResource *model_load_register_textures(void *data);
extern void debug_print_compiled_out(const char* format, ...);
extern void words_copy_block(void *dst, void *src, s32 size);
extern void *arena_allocate_or_move_list0(void *archive, s32 size);
extern void arena_free_list0_clone(void *resource);
extern void *arena_allocate_tracked(s32 size);
extern s32 archive_total_size(void *archive);
extern s32 archive_member_size(void *archive, s32 index);
extern void *archive_member_data(void *archive, s32 index);
extern s32 archive_read_completed(void *resource);
extern void *archive_queue_read(const char *path);
extern int flag_425_test(int selector);
extern int flag_40f_test(int selector);
extern void inventory_query_equipment(Query *query);
extern char *party_title_name_record(int);
extern void inventory_sort_category(int index, int flags);
extern void sound_sequences_apply_levels(void);
extern void sound_sequences_scale_master(s32 value);
extern void sound_request_stop_by_id(u32 handle);
extern int ship_stats_option_value(int index, int kind);
extern s32 ship_stats_active_selectors(void *output, void *context);
extern s32 ship_stats_maximum_hp(void *loadout, void *selectors);
extern void ship_stats_selectors_apply_shared(void* object);
extern void task_release(FieldMenuOpenerTask *task);
extern void *task_create_after_parent(void *parent, void (*callback)(u8 *));
extern void task_set_index_limit(s32 value);
extern void texture_cache_release_list(void *resource, int mode);
extern void texture_cache_register_list(void *model);
extern void play_time_resume(void);
extern void play_time_pause(void);
extern void camera_restore_view(void);
extern void camera_save_view(void);
extern void camera_capture_target(void);
extern unsigned int fn_80237328(void);
extern void fn_802373A8(int);
extern int fn_8025CB24(int, char *, ...);
extern void fn_8026DEB8(int);
extern void *memset(void *destination, s32 value, u32 size);
extern void skies_language_field_menu_labels(void *sprites); /* skies: language (src/features/language/european_labels.c) */

void field_menu_root_task(u8* task);
void field_menu_screen_task(u8 *task);
void field_menu_opener_task(FieldMenuOpenerTask *task);
void field_menu_release_archive(void);
void field_menu_load_archive(void);
void field_menu_release_root_task(void);
void field_menu_create_opener_task(void);
void ship_equipment_remove_from_inventory(void);
void ship_equipment_add_to_inventory(void);
void *field_menu_resolve_resource_slot(int slot);
int discovery_index_for_grid_position(int key);
int field_menu_list_has_two_found(void);
void field_menu_list_step_to_found(GridSearch *search);
void field_menu_grid_cell_count(FieldMenuGridCellCountCursor *cursor);
int vm_exploration_count_stub(void);
u16 field_menu_gold_found(void);
int field_menu_feature_always_on(void);
char *party_current_title_name(void);
char *field_menu_cupil_name(void);
void inventory_sort_with_toggle(int category, int flip_order);
void inventory_sort_flip_order(int category);
s32 field_menu_ship_max_hp(void);
int settings_vm_option_available_stub(void);
s32 settings_rumble_option_available(void);
int settings_option1_available(void);
int settings_option0_available(void);
void settings_apply_option3(void);
void settings_apply_rumble(void);
void settings_apply_option1(void);
void settings_store_sound_mode(void);
void field_menu_apply_sound_mode(void);
void settings_refresh_option_bytes(void);
void field_menu_seed_sound_mode(void);
int field_menu_option_display_byte(int index_wide);
int field_menu_list_mode_is_1(void);
int field_menu_list_mode_const_10(void);
int field_menu_list_columns(void);
int field_menu_list_node_8e_or_90(void);
int field_menu_list_node_8d_or_8f(void);
int field_menu_list_node_87_or_88(void);
int field_menu_two_state_mode_word(void);
int field_menu_format_model_name(int buffer, int member);
s32 field_menu_format_list_selection(void *dst, s32 unused1, s32 fallback);
s32 field_menu_list_entry_found(s32 value, s32 base, s32 step);
int field_menu_selected_grid_row(void);
int field_menu_crew_member_value(int table, int kind);
int crew_role_off_duty_member(int index);
int crew_role_shown_member(int index);
int crew_member_is_on_duty(int selector);
void crew_snapshot_duty_states(s8 *results);
CrewRoleNameRecordEntry* crew_role_name_record(int index);
s32 crew_member_role(int index_wide);
void* crew_member_description(int index_wide);
CrewRecord* crew_member_record(int index_wide);
void field_menu_store_table_cell(u32 *base, u32 row, u32 column, u32 value);
s32 field_menu_table_cell_is_set(s32* table, s32 row, s32 column);
int route_page_option1_available(void);
int route_page_option0_available(void);
int formation_slot4_available(void);
int party_status_always_true(void);
int formation_slot3_available(void);
s32 flags_ac8_count_set(void);
int formation_crew_slot_available(void);
int formation_slot0_available(void);
s32 equipment_page_count_pages(void);
s16 equipment_page_selected_id(void);
void field_menu_recompute_ship_stats(void* object);
int field_menu_stat_comparison_colour(int left, int right);

/* --- 0x80191E94: menu root task callback --- */

/*
 * Menu root task callback: only state 0xFF acts, marking the task for
 * deletion (flag 0x40).
 */
void field_menu_root_task(u8* task) {
    int state = task[0x19];

    if (state == 0xfe) {
        return;
    }

    /* Dead range tests kept from retail's compare tree. */
    if (state < 0xfe) {
        if (state >= 2) {
            return;
        }
        return;
    }

    if (state >= 0x100) {
        return;
    }

    task[0x18] |= 0x40;
}

/* --- 0x80191EC8: the menu screen task --- */

/*
 * Departure from the decomp: the menu root
 * field_menu_root is a SkiesTask (task.h) whose slot 0 (host +0x28, the decomp's raw
 * +0x24) holds the holder block of one host pointer that the readers (`pad[0x24];
 * T **holder`) dereference: it is allocated at the host pointer's size instead of 4
 * bytes. The close walk follows each task's next link, retail +0x04, which the host
 * header keeps at next_58.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header) and Decision 0012.
 *
 * A nonzero reset_in_progress selects state 0xFF. States 0/0xFE create the menu root under
 * field_menu_opener (callback field_menu_root_task) with its holder, and clamp each of the six party
 * records' +0x0D to +0x0E. State 1 sets up the screens (field_menu_select_screen_record(1), field_menu_fill_party_descriptor,
 * field_menu_clear_page_records, field_menu_build_node_set, menu_input_repeat_reset) and moves to 2, which runs field_menu_active_state. State
 * 3 tears the screens down (field_menu_request_close_nodes), sets every task from the root up to
 * task_layer2 to state 0xFF and itself to 0xFF; state 0xFF sets flag 0x40.
 */

void field_menu_screen_task(u8 *task) {
    u8 state;

    if (reset_in_progress != 0) {
        task[0x19] = 0xff;
    }

    state = task[0x19];
    switch (state) {
    case 0:
    case 0xfe: {
        u8 *entry;
        s32 i;

        (*(u8 * *)&field_menu_root) = task_create_after_parent(field_menu_opener, field_menu_root_task);
        ((SkiesTask *)(*(u8 * *)&field_menu_root))->slots[0] = arena_allocate_tracked((s32)sizeof(void *));
        task[0x19] = 1;

        entry = ((u8 *)&game_progress);
        for (i = 0; i < 6; i++) {
            if ((s8)entry[0xD] > (s8)entry[0xE]) {
                entry[0xD] = entry[0xE];
            }
            entry += 0x5c;
        }
        break;
    }
    case 1:
        field_menu_screen = 1;
        field_menu_select_screen_record(1);
        field_menu_fill_party_descriptor();
        field_menu_clear_page_records();
        field_menu_build_node_set();
        menu_input_repeat_reset();
        task[0x19] = 2;
        break;
    case 2:
        field_menu_active_state();
        break;
    case 3: {
        u8 *cursor;

        field_menu_request_close_nodes();
        if ((cursor = (*(u8 * *)&field_menu_root)) != 0) {
            do {
                cursor[0x19] = 0xff;
                cursor = (u8 *)((SkiesTask *)cursor)->next;
            } while (cursor != (u8 *)task_layer2);
        }
        task[0x19] = 0xff;
        break;
    }
    case 0xff:
        task[0x18] |= 0x40;
        break;
    }
}

/* --- 0x801920AC: the field menu opener task --- */

#define SCALE(offset) (*(f32 *)(MENU_BYTES + (offset)))

/*
 * Departure from the decomp: tasks have the
 * host header (SkiesTask, task.h). The decomp's view put an 8-byte `payload_14` at host
 * +0x18, which moved flags/state to host +0x20/+0x21 and slot 0 to +0x30: the word it
 * hands to task_set_index_limit is the task's index (retail +0x14, an int: task_set_index_limit sets the
 * scheduler's index limit, 0x7FFFFFFF when resuming), index_64 on the host, and the
 * menu task's slot 0 is slots[0]. That slot holds a holder of one host pointer to the
 * screen table, allocated at the host pointer's size instead of 4 bytes. The screen
 * table menu_screen_table keeps its retail layout (MenuScreen, menu_payload.h): it is
 * cleared over its retail 0x35C bytes and its scale words at +0x34C .. +0x358 are set
 * in place. The menu sound handles menu_sound_handles are a host pointer array (field_menu_resolve_resource_slot
 * stores sound_effect_play's pointer-width handle there), so they are cleared and passed on
 * as pointers, not as 27 u32 words over the first 13.5 entries. The controller index
 * menu_pad_index is a pointer-width slot (the 43 menu units that pass it to menu_input_fires
 * declare it `void *`), so it is cleared as one and read through its low int.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header) and Decision 0012.
 *
 * States 0/0xFE reset the menu task and controller and move to 1. State 1 waits for
 * the menu button with no message, event or menu-blocking mode active, then fades out,
 * stops the field sound, clears the resource handles, runs the pre-menu hooks, limits
 * the scheduler to this task's index, loads /field/HrsBin_Status.mll and moves to 3.
 * State 3 waits for the load, fades in, creates the menu task field_menu_screen_task with its
 * holder, clears the screen table with its four scales at 1.0, primes the message
 * record and moves to 4; 4 .. 6 run until the menu button closes it (6 sets the menu
 * task to state 3). State 7 releases the handles, lifts the scheduler limit, runs the
 * post-menu hooks and returns to 1. State 0xFF destroys the menu task and sets flag
 * 0x40.
 */

/* The screen table's scale words, retail +0x34C .. +0x358 (state words, read in place). */

void field_menu_opener_task(FieldMenuOpenerTask *task)
{
    u32 record[10];
    u32 handle;
    s32 status;
    s32 i;

    switch (task->state) {
    case 0:
    case 0xFE:
        field_menu_screen_controller = 0;
        task->state = 1;
        menu_pad_index = 0;
        break;
    case 1:
        if (player_control_locked == 1) {
            break;
        }
        if (*(u32 *)(((u8 *)&event_flag_bits) + 0x84) & 0x80000000) {
            break;
        }
        if ((s8)camera_kind_current() == 0x0C) {
            break;
        }
        if (screen_fading == 1) {
            break;
        }
        if (field_menu_allowed != 1) {
            break;
        }
        if (!(pad_record_table[(s32)(__INTPTR_TYPE__)menu_pad_index]->pressed & 0x400)) {
            break;
        }
        fade_start_to_black(3.0f);
        lbl_80347130 = 0;
        lbl_8034712C = 0;
        status = rumble_active_controller();
        if (status != -1) {
            handle = status;
            do {
                status = rumble_stop_and_clear(handle);
                if (status == 0) {
                    break;
                }
            } while (status != -2);
        }
        sound_sequences_scale_master(-0x1F);
        for (i = 0; i < 27; i++) {
            menu_sound_handles[i] = 0;
        }
        field_menu_sound_handles[0] = 0;
        field_menu_sound_handles[1] = 0;
        camera_save_view();
        camera_capture_target();
        if ((script_byte_variables[6] == 0x0C || (script_byte_variables[6] >= 0 && script_byte_variables[6] <= 4)) &&
            ((s8 *)&game_progress)[0x328] == 0) {
            ship_equipment_remove_from_inventory();
        }
        task_set_index_limit(task->index);
        field_menu_open = 1;
        rumble_sample_frames = 0;
        route_manager_create();
        field_menu_archive_request = archive_queue_read(field_menu_opener_path);
        play_time_pause();
        if (field_menu_ship_target_available() != 0) {
            ((void (*)(void))field_menu_recompute_ship_stats)();
        }
        task->state = 3;
        break;
    case 3:
        if (screen_fading != 1 && archive_read_completed(field_menu_archive_request) == 1) {
            fade_start_from_black(3.0f);
            field_menu_load_archive();
            menu_sprite_model_load();
            field_menu_screen_controller = task_create_after_parent(task, field_menu_screen_task);
            field_menu_screen_controller->slots[0] = arena_allocate_tracked((s32)sizeof(void *));
            *(MenuScreen **)field_menu_screen_controller->slots[0] = &menu_screen_table;
            memset(&menu_screen_table, 0, 0x35C);
            SCALE(0x34C) = 1.0f;
            SCALE(0x350) = 1.0f;
            SCALE(0x354) = 1.0f;
            SCALE(0x358) = 1.0f;
            equipment_changes_shown = 0;
            rumble_stop_and_clear(0);
            field_menu_seed_sound_mode();
            settings_refresh_option_bytes();
            field_fog_enabled = 0;
            draw_context_init_default(record);
            draw_context_push(record);
            task->state = 4;
        }
        camera_capture_target();
        break;
    case 4:
        if (screen_fading != 1) {
            task->state = 5;
        }
        camera_capture_target();
        break;
    case 5:
        if ((player_control_locked == 1 || (pad_record_table[(s32)(__INTPTR_TYPE__)menu_pad_index]->pressed & 0x400)) &&
            field_menu_open_enabled == 1) {
            fade_start_to_black(3.0f);
            task->state = 6;
        }
        camera_capture_target();
        break;
    case 6:
        if (screen_fading != 1) {
            field_menu_screen_controller->state = 3;
            field_menu_screen_controller = 0;
            fade_start_from_black(3.0f);
            task->state = 7;
            camera_restore_view();
            camera_capture_target();
        } else {
            camera_capture_target();
        }
        break;
    case 7:
        task_set_index_limit(0x7FFFFFFF);
        for (i = 0; i < 27; i++) {
            if (menu_sound_handles[i] != 0) {
                sound_request_stop_by_id((u32)(__INTPTR_TYPE__)menu_sound_handles[i]);
                menu_sound_handles[i] = 0;
            }
        }
        for (i = 0; i < 2; i++) {
            if (field_menu_sound_handles[i] != 0) {
                sound_request_stop_by_id(field_menu_sound_handles[i]);
                field_menu_sound_handles[i] = 0;
            }
        }
        sound_sequences_apply_levels();
        player_control_locked = 0;
        field_menu_open = 0;
        menu_sprite_model_release();
        field_menu_release_archive();
        if ((script_byte_variables[6] == 0x0C || (script_byte_variables[6] >= 0 && script_byte_variables[6] <= 4)) &&
            ((s8 *)&game_progress)[0x328] == 0) {
            ship_equipment_add_to_inventory();
        }
        play_time_resume();
        rumble_stop_and_clear(0);
        field_menu_apply_sound_mode();
        draw_context_pop(0);
        draw_context_reapply_full();
        route_manager_request_end();
        task->state = 1;
        break;
    case 0xFF:
        if (field_menu_screen_controller != 0) {
            task_release(field_menu_screen_controller);
        }
        task->flags |= 0x40;
        break;
    case 2:
        break;
    }
}

/* --- 0x801925D8: release the resources field_menu_load_archive loaded --- */

#define FIELD_MENU_RELEASE_ARCHIVE_MODEL_TEXTURES(model) HOST(((FieldMenuReleaseArchiveRecord *)HOST((model)->records_04))->textures_20)

/*
 * Departure from the decomp: the model file field_menu_status_model keeps its retail layout with guest addresses
 * (model_data.h), so its records word (+0x04) and the first record's texture list
 * (+0x20) are read through HOST(); the decomp's raw reads took 8 bytes at +0x04 and
 * +0x20.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Releases and frees the four sprite resources field_menu_sprites0 .. field_menu_sprites3
 * (sprite_file_release_table, arena_free_list0_clone); releases the model file's first-record textures
 * (texture_cache_release_list, mode 1) and frees the file; then frees the archive field_menu_archive,
 * clearing each global.
 */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/* A model file's header (model_data.h): the records at +0x04. */

/* The texture list of a model file's first record. */

void field_menu_release_archive(void)
{
    if (field_menu_sprites0 != 0) {
        sprite_file_release_table(field_menu_sprites0);
        arena_free_list0_clone(field_menu_sprites0);
        field_menu_sprites0 = 0;
    }

    if (field_menu_sprites != 0) {
        sprite_file_release_table(field_menu_sprites);
        arena_free_list0_clone(field_menu_sprites);
        field_menu_sprites = 0;
    }

    if (field_menu_sprites2 != 0) {
        sprite_file_release_table(field_menu_sprites2);
        arena_free_list0_clone(field_menu_sprites2);
        field_menu_sprites2 = 0;
    }

    if (field_menu_sprites3 != 0) {
        sprite_file_release_table(field_menu_sprites3);
        arena_free_list0_clone(field_menu_sprites3);
        field_menu_sprites3 = 0;
    }

    if (field_menu_status_model != 0) {
        texture_cache_release_list(FIELD_MENU_RELEASE_ARCHIVE_MODEL_TEXTURES(field_menu_status_model), 1);
        arena_free_list0_clone(field_menu_status_model);
        field_menu_status_model = 0;
    }

    if (field_menu_archive != 0) {
        arena_free_list0_clone(field_menu_archive);
        field_menu_archive = 0;
    }
}

/* --- 0x801926B8: load the archive field_menu_archive_request names --- */

#define FIELD_MENU_LOAD_ARCHIVE_MODEL_TEXTURES(model) HOST(((FieldMenuLoadArchiveResourceOwner *)HOST((model)->owner_04))->model_20)

/*
 * Departure from the decomp: the
 * model file field_menu_status_model (model_load_register_textures) keeps its retail layout with guest addresses
 * (model_data.h), so its records word (+0x04) and the first record's texture list
 * (+0x20) are read through HOST(); the decomp's view read 8 bytes at host +0x08 and
 * +0x20. Archive entry 0 is kept as a pointer, where the decomp passed it through an
 * s32, truncating it. The archive (/field/HrsBin_Status.mll, which field_menu_opener_task queued
 * through archive_queue_read) arrives here from the file queue, so its header and directory
 * are put into host byte order here, bounded by its block's size, before the archive
 * module reads them (archive_data.h; plan section 5.3, "Byte order of disc data").
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Takes the archive field_menu_archive_request names (file_request_take_result, field_menu_archive), copies its entry 4
 * into a new block, shrinks the archive by that size, registers and relocates the copy
 * as a model file (field_menu_status_model), registers its first record's textures and indexes
 * archive entries 0-3 into four new 0x14-byte sprite resources (field_menu_sprites0 ..
 * field_menu_sprites3).
 */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/* A model file's header (model_data.h): the records at +0x04. */

/* The texture list of a model file's first record. */

void field_menu_load_archive(void) {
    void *archive;
    void *copy;
    void *entry;
    void *first_entry;
    s32 first;
    s32 end;

    archive = file_request_take_result(field_menu_archive_request);
    skies_archive_to_host(archive, skies_archive_block_length(archive), "/field/HrsBin_Status.mll");
    field_menu_archive = archive;

    first = archive_member_size(archive, 4);
    end = archive_total_size(field_menu_archive);

    copy = arena_allocate_tracked(first);
    entry = archive_member_data(field_menu_archive, 4);
    words_copy_block(copy, entry, first);

    field_menu_archive = arena_allocate_or_move_list0(field_menu_archive, end - first);

    (*(FieldMenuLoadArchiveResource * *)&field_menu_status_model) = model_load_register_textures(copy);
    texture_cache_register_list(FIELD_MENU_LOAD_ARCHIVE_MODEL_TEXTURES((*(FieldMenuLoadArchiveResource * *)&field_menu_status_model)));

    field_menu_sprites0 = arena_allocate_tracked(0x14);
    first_entry = archive_member_data(field_menu_archive, 0);
    sprite_file_index(field_menu_sprites0, first_entry);

    field_menu_sprites = arena_allocate_tracked(0x14);
    entry = archive_member_data(field_menu_archive, 1);
    sprite_file_index(field_menu_sprites, entry);

    field_menu_sprites2 = arena_allocate_tracked(0x14);
    entry = archive_member_data(field_menu_archive, 2);
    sprite_file_index(field_menu_sprites2, entry);

    field_menu_sprites3 = arena_allocate_tracked(0x14);
    entry = archive_member_data(field_menu_archive, 3);
    sprite_file_index(field_menu_sprites3, entry);
    skies_language_field_menu_labels(field_menu_sprites3);
}

/* --- 0x80192800: releases the menu system root task field_menu_opener and clears it --- */

/* Releases the menu system root task field_menu_opener and clears it. */
void field_menu_release_root_task(void) {
    task_release(field_menu_opener);
    field_menu_opener = 0;
}

/* --- 0x8019282C: create the task that opens the field menu --- */

/*
 * field_menu_create_opener_task: create the task that opens the field menu.
 *
 * Game: set up when the field starts: the task that watches for the menu button and opens the
 *   field menu.
 * In: none. The parent is the task at task_layer1.
 * Out: none.
 * Side effects: creates field_menu_opener_task after the parent, gives it a 4-byte payload, stores
 *   it at field_menu_opener; sets field_menu_allowed and field_menu_open_enabled to 1, field_menu_open to 0 and points
 *   field_menu_archive_request at field_menu_no_request.
 * Confirmed: read from the code; field_mode_setup calls it
 */
void field_menu_create_opener_task(void)
{
    (*(SkiesTask * *)&field_menu_opener) = task_create_after_parent(task_layer1, field_menu_opener_task);
    TASK_SLOT0(*(SkiesTask * *)&field_menu_opener) = arena_allocate_tracked(4);
    field_menu_allowed = 1;
    field_menu_open_enabled = 1;
    field_menu_open = 0;
    (*(int * *)&field_menu_archive_request) = &field_menu_no_request;
}

/* --- 0x80192888: take the ship's fitted parts out of the inventory --- */

/*
 * ship_equipment_remove_from_inventory: take the ship's fitted parts out of the inventory.
 *
 * Game: the inventory counts include what the ship has fitted; this takes one of each fitted
 *   cannon (five slots) and ship accessory (three slots) out, so that the lists show spares only.
 * In: none. Reads the ship record's part slots at game_progress +0x1568 +0x18 and +0x22.
 * Out: none.
 * Side effects: inventory_remove_count(id, 1) for each fitted part, which lowers its count and empties the
 *   entry at zero.
 * Confirmed: read from the code; field_menu_opener_task calls it
 */
void ship_equipment_remove_from_inventory(void)
{
    ShipEquipmentRemoveFromInventoryState *state =
        (ShipEquipmentRemoveFromInventoryState *)(((u8 *)&game_progress) + 0x1568);
    s32 i;

    for (i = 0; i < 5; i++) {
        if (state->first_18[i] != -1) {
            inventory_remove_count(state->first_18[i], 1);
        }
    }

    for (i = 0; i < 3; i++) {
        if (state->second_22[i] != -1) {
            inventory_remove_count(state->second_22[i], 1);
        }
    }
}

/* --- 0x80192920: put the ship's fitted parts back into the inventory --- */

/*
 * ship_equipment_add_to_inventory: put the ship's fitted parts back into the inventory.
 *
 * Game: the reverse of ship_equipment_remove_from_inventory: adds one of each fitted cannon and ship accessory back to the
 *   inventory lists.
 * In: none. Reads the same eight part slots of the ship record.
 * Out: none.
 * Side effects: inventory_add_count(id, 1) for each fitted part.
 * Confirmed: read from the code; field_menu_opener_task calls it
 */
void ship_equipment_add_to_inventory(void)
{
    u8 *state = ((u8 *)&game_progress) + 0x1568;
    s32 i;

    for (i = 0; i < 5; i++) {
        s16 id = *(s16 *)(state + 0x18 + i * 2);
        if (id != -1) {
            inventory_add_count(id, 1);
        }
    }

    for (i = 0; i < 3; i++) {
        s16 id = *(s16 *)(state + 0x22 + i * 2);
        if (id != -1) {
            inventory_add_count(id, 1);
        }
    }
}

/* --- 0x801929B8: resolves a menu resource slot (menu_sound_play), caches the handle in menu_sound_handles[slot] and returns it --- */

/*
 * Resolves a menu resource slot (menu_sound_play), caches the handle in
 * menu_sound_handles[slot] and returns it. The slot is not range-checked.
 */
void *field_menu_resolve_resource_slot(int slot) {
    menu_sound_handles[slot] = menu_sound_play((s16)slot);
    return menu_sound_handles[slot];
}

/* --- 0x801929FC: the discovery whose grid position is a key --- */

/*
 * discovery_index_for_grid_position: the discovery whose grid position is a key.
 *
 * Game: the Discoveries page is a grid; each of the 88 records of the discovery table discovery_entries
 *   carries its grid position at +0x24.
 * In: key (a grid position).
 * Out: the index of the first record with that position, or 0 when none has it.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int discovery_index_for_grid_position(int key)
{
    int index;

    for (index = 0; index < 88; index++) {
        if (((GridMapEntry *)&discovery_entries)[index].key_24 == key) {
            return index;
        }
    }
    if (index == 88) {
        key = 0;
    }
    return key;
}

/* --- 0x80192B04: whether the current list has at least two found entries --- */

static inline int selection_mode(void)
{
    int result = 0;
    switch (*(int *)(menu_page_records + 0x70C)) {
    case 0:
        result = 0;
        break;
    case 1:
        result = 1;
        break;
    }
    return result;
}
static inline int find_grid_index(int key)
{
    int i, result;
    /* A successful lookup skips the exhausted-search fallback. Every failed
     * search finishes with i == 88, so result is initialized on every path. */
    for (i = 0; i < 88; i++) {
        if (((FieldMenuListHasTwoFoundGridMapEntry *)&discovery_entries)[i].key == key) {
            result = i;
            goto found;
        }
    }
    if (i == 88)
        result = 0;
found:
    return result;
}
static inline u8 bitmap_is_set(u32 bit)
{
    return (event_flag_bits[bit >> 5] & (1U << (bit & 31))) != 0;
}
/*
 * field_menu_list_has_two_found: whether the current list has at least two found entries.
 *
 * Game: decides whether the list screen has anything to step between. The mode word menu_page_records
 *   +0x70C chooses the list: 0 the 24 records of panel_labels (each names a game flag), 1 the 88
 *   discoveries (flags 0xB54 + index).
 * In: none.
 * Out: 1 once two entries with their flag set have been seen, else 0.
 * Side effects: none.
 * Confirmed: the journal's list against Dolphin, which showed a retail-stride view of panel_labels
 *   hiding written entries (2026-12-15; the development notes).
 */
int field_menu_list_has_two_found(void)
{
    int selected = selection_mode();
    int found = 0;
    int i;
    switch (selected) {
    case 0:
        for (i = 0; i < 24; i++) {
            if ((bitmap_is_set(panel_labels[i].bitmap_index) & 1U) != 0) {
                if (found == 1)
                    return 1;
                found = 1;
            }
        }
        break;
    case 1:
        for (i = 0; i < 88; i++) {
            if (event_flag_bits[(u32)(find_grid_index(i) + 0xB54) >> 5] &
                (1U << ((find_grid_index(i) + 0xB54) & 31))) {
                if (found == 1)
                    return 1;
                found = 1;
            }
        }
        break;
    }
    return 0;
}

/* --- 0x80192EDC: step the list selection to the next found entry --- */

static inline unsigned char field_menu_list_step_to_found_bitmap_is_set(u32 bit)
{
    return (event_flag_bits[bit >> 5] & (1U << (bit & 31))) != 0;
}

/*
 * field_menu_list_step_to_found: step the list selection to the next found entry.
 *
 * Game: moves the cursor of the list screen's grid (6 columns and 24 entries in mode 0, 8 columns
 *   and 88 in mode 1) forward or back to the nearest entry whose flag is set, wrapping round.
 * In: search (row, column, direction -1 for back, mode, and the result fields). Reads the flag ids
 *   of panel_labels.
 * Out: none; found_14 is 1 and row and column are updated when an entry was found.
 * Side effects: none.
 * Confirmed: the journal's list against Dolphin, which showed a retail-stride view of panel_labels
 *   hiding written entries (2026-12-15; the development notes).
 */
void field_menu_list_step_to_found(GridSearch *search)
{
    int width = 8;
    int row = search->row_00;
    int column = search->column_04;
    int count;

    if (search->mode_0C == 0) {
        width = 6;
    }
    count = 88;
    if (search->mode_0C == 0) {
        count = 24;
    }

    search->found_14 = 0;
    if (search->direction_08 == -1) {
        int index;
        int current = row * width + column;
        index = current - 1;
        for (; index >= 0; index--) {
            u32 bitmap_index = panel_labels[index].bitmap_index;
            u32 bit_flags = field_menu_list_step_to_found_bitmap_is_set(bitmap_index);
            if ((bit_flags & 1U) != 0) {
                search->found_14 = 1;
                search->result_index_10 = index;
                break;
            }
        }
        if (search->found_14 != 1) {
            for (index = count - 1; index > current; index--) {
                u32 bitmap_index = panel_labels[index].bitmap_index;
                int mask = event_flag_bits[bitmap_index >> 5] &
                           (1 << (bitmap_index & 0x1F));
                if (((u32)(-mask | mask) >> 31) != 0) {
                    search->found_14 = 1;
                    search->result_index_10 = index;
                    break;
                }
            }
        }
    } else {
        int current = row * width + column;
        int index;
        index = current + 1;
        for (; index < count; index++) {
            u32 bitmap_index = panel_labels[index].bitmap_index;
            int mask = event_flag_bits[bitmap_index >> 5] &
                       (1 << (bitmap_index & 0x1F));
            if (((u32)(-mask | mask) >> 31) != 0) {
                search->found_14 = 1;
                search->result_index_10 = index;
                break;
            }
        }
        if (search->found_14 != 1) {
            for (index = 0; index < current; index++) {
                u32 bitmap_index = panel_labels[index].bitmap_index;
                u32 bit_flags = field_menu_list_step_to_found_bitmap_is_set(bitmap_index);
                if ((bit_flags & 1U) != 0) {
                    search->found_14 = 1;
                    search->result_index_10 = index;
                    break;
                }
            }
        }
    }

    if (search->found_14 == 1) {
        search->row_00 = search->result_index_10 / width;
        search->column_04 = search->result_index_10 % width;
    }
}

/* --- 0x80193138: number of grid cells --- */

#define FIELD_MENU_GRID_CELL_COUNT_FLAG(n) (event_flag_bits[(u32)(n) >> 5] & (1 << ((u32)(n) & 0x1F)))

/* Number of grid cells: 0x58 (8 columns x 11 rows) for the wide grid, else 0x18 (6 x 4). */
static inline s32 field_menu_grid_cell_count_cell_count(FieldMenuGridCellCountCursor *cursor)
{
    s32 count;

    count = 0x58;
    if (cursor->wide_0C == 0) {
        count = 0x18;
    }
    return count;
}

static inline s32 field_menu_grid_cell_count_grid_index(s32 target)
{
    s32 i;

    for (i = 0; i < 0x58; i++) {
        if (target == discovery_entries[i].key_24) {
            return i;
        }
    }
    if (i == 0x58) {
        return 0;
    }
}

/* Moves the cursor to the next flagged cell (event flag 0xB54 + grid index) in its
 * direction (-1 = backwards), wrapping around the grid; the cell position is
 * recomputed as column + row * columns at each use. */
void field_menu_grid_cell_count(FieldMenuGridCellCountCursor *cursor)
{
    s32 columns;
    s32 count;
    s32 i;
    s32 position;
    s32 row;
    s32 column;

    row = cursor->row_00;
    column = cursor->column_04;
    columns = 8;
    if (cursor->wide_0C == 0) {
        columns = 6;
    }
    count = field_menu_grid_cell_count_cell_count(cursor);
    cursor->found_14 = 0;
    if (cursor->direction_08 == -1) {
        for (i = column + row * columns - 1; i >= 0; i--) {
            if (FIELD_MENU_GRID_CELL_COUNT_FLAG(field_menu_grid_cell_count_grid_index(i) + 0xB54)) {
                cursor->found_14 = 1;
                cursor->index_10 = field_menu_grid_cell_count_grid_index(i);
                position = i;
                break;
            }
        }
        if (cursor->found_14 != 1) {
            for (i = count - 1; i > column + row * columns; i--) {
                if (FIELD_MENU_GRID_CELL_COUNT_FLAG(field_menu_grid_cell_count_grid_index(i) + 0xB54)) {
                    cursor->found_14 = 1;
                    cursor->index_10 = field_menu_grid_cell_count_grid_index(i);
                    position = i;
                    break;
                }
            }
        }
    } else {
        for (i = column + row * columns + 1; i < count; i++) {
            if (FIELD_MENU_GRID_CELL_COUNT_FLAG(field_menu_grid_cell_count_grid_index(i) + 0xB54)) {
                cursor->found_14 = 1;
                cursor->index_10 = field_menu_grid_cell_count_grid_index(i);
                position = i;
                break;
            }
        }
        if (cursor->found_14 != 1) {
            for (i = 0; i < column + row * columns; i++) {
                if (FIELD_MENU_GRID_CELL_COUNT_FLAG(field_menu_grid_cell_count_grid_index(i) + 0xB54)) {
                    cursor->found_14 = 1;
                    cursor->index_10 = field_menu_grid_cell_count_grid_index(i);
                    position = i;
                    break;
                }
            }
        }
    }
    if (cursor->found_14 == 1) {
        cursor->row_00 = position / columns;
        cursor->column_04 = position % columns;
    }
}

/* --- 0x80193F28: the VM exploration counter, compiled out --- */

/*
 * Stubbed VM-exploration counter: prints "Nothing VM Tanken." through the
 * empty debug print and returns 0 (shown in sequence_panel_draw_item_page's footer).
 */
/*
 * vm_exploration_count_stub: the VM exploration counter, compiled out.
 *
 * Game: a leftover of the Dreamcast's VMU minigame: the item page's footer prints this number,
 *   which is always 0 on the GameCube.
 * In: none.
 * Out: 0.
 * Side effects: passes "Nothing VM Tanken." to the compiled-out debug print.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int vm_exploration_count_stub(void) {
    debug_print_compiled_out(vm_exploration_count_stub_message);
    return 0;
}

/* --- 0x80193F58: read the "Gold Found" value --- */

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so the node word +0x278
 * (node 0x9A, field_menu_create_nodes_89_8c_97_9a) is a guest address (MENU_AT). The node is a SkiesTask
 * (task.h) whose payload is slot 0 at host +0x28, not the decomp's raw +0x24. The
 * payload keeps its retail 0xC0-byte layout, so the kind's record at +0xBC (sequence_panel_run_node's
 * 0x0C-byte block) is a guest address, as is the record's +0x04 (sequence_panel_init_header stores
 * lbl_8030741C + 8 there): both are read through HOST().
 * porting rules: "Retail bugs the port must handle" (sequence_panel_draw_item_page declares this unit
 * `s32`, definition `u16`, PPC-equal only); "ABI and data assumptions to preserve now"
 * (see the development notes); Decision 0008, Decision 0009 (task header) and Decision
 * 0012.
 *
 * Returns the u16 at +0x18 of the table the node's record points at; no pointer in the
 * chain is null-checked.
 */

u16 field_menu_gold_found(void) {
    char *ptr = MENU_AT(0x278);
    ptr = (char *)MENU_PAYLOAD_BYTES(ptr);
    ptr = HOST(*(GuestPtr *)(ptr + 0xbc));
    ptr = HOST(*(GuestPtr *)(ptr + 4));
    return *(u16 *)(ptr + 0x18);
}

/* --- 0x80193F78: a feature check that always passes --- */

/* Feature check used by the item pages; always returns 1. */
/*
 * field_menu_feature_always_on: a feature check that always passes.
 *
 * Game: a condition the character screen tests before its item rows; it is always true in this
 *   build.
 * In: none.
 * Out: 1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int field_menu_feature_always_on(void) {
    return 1;
}

/* --- 0x80193F80: Vyse's current title --- */

/*
 * Returns the current Vyse title string (party_title_name_record indexes the title
 * table vyse_titles through party_work_out_vyse_title and ignores its argument).
 */
/*
 * party_current_title_name: Vyse's current title.
 *
 * Game: the title shown on the status panel ("Vyse the ...").
 * In: none. Reads the halfword at game_progress +0x348, which the callee ignores.
 * Out: the title's name record (party_title_name_record).
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
char *party_current_title_name(void) {
    return party_title_name_record(*(short *)(((char *)&game_progress) + 0x348));
}

/* --- 0x80193FAC: returns the Cupil name buffer in the game-state block (+0x331) --- */

/* Returns the Cupil name buffer in the game-state block (+0x331). */
char *field_menu_cupil_name(void) {
    return ((char *)&game_progress) + 0x331;
}

/* --- 0x80193FBC: sort an item category, flipping the order first when asked --- */

/*
 * Sorts an item category through inventory_sort_category, first flipping the shared
 * sort-order flag inventory_sort_toggle when toggle is non-zero.
 */
/*
 * inventory_sort_with_toggle: sort an item category, flipping the order first when asked.
 *
 * Game: the sort command of the item lists.
 * In: category (the category), flip_order (non-zero flips the shared order flag inventory_sort_toggle first).
 * Out: none.
 * Side effects: may flip inventory_sort_toggle; inventory_sort_category.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void inventory_sort_with_toggle(int category, int flip_order) {
    if (flip_order != 0) {
        inventory_sort_toggle = inventory_sort_toggle == 0;
    }

    inventory_sort_category(category, inventory_sort_toggle);
}

/* --- 0x80193FF8: flip the sort order and sort an item category --- */

/*
 * Toggles the sort-direction word and sorts inventory category category
 * with it (inventory_sort_category comparator flag). Called by inventory_sort_apply_choice.
 */
/*
 * inventory_sort_flip_order: flip the sort order and sort an item category.
 *
 * Game: each press of the sort command sorts the other way.
 * In: category (the category).
 * Out: none.
 * Side effects: inverts inventory_sort_order and sorts with it (inventory_sort_category).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void inventory_sort_flip_order(int category) {
    /* inventory_sort_order starts at 1 in the DOL image, so the first sort uses flag 0. */
    int state = inventory_sort_order == 0;

    inventory_sort_order = state;
    inventory_sort_category(category, state);
}

/* --- 0x80194028: compute the ship's maximum HP --- */

/*
 * Departure from the decomp: the screen
 * table menu_screen_table keeps its retail layout (menu_payload.h), so the ship word +0x04
 * (field_menu_fill_party_descriptor) is a guest address (MENU_AT); the decomp read an 8-byte pointer there.
 * The function returns ship_stats_maximum_hp's result as s32, which retail leaves in r3 for both
 * callers (ship_status_draw_line, item_use_target_hp_below_max) though the source is `void`, and the selector
 * buffer is 0x16 bytes, which ship_stats_active_selectors always fills.
 * porting rules: "Recovered 2026-09-27 (batch 11)" (both field_menu_ship_max_hp entries); "ABI and
 * data assumptions to preserve now"; Decision 0008 and
 * Decision 0012.
 *
 * Builds the active crew selector list (ship_stats_active_selectors) and evaluates ship_stats_maximum_hp on the
 * ship record.
 */

s32 field_menu_ship_max_hp(void) {
    char local[0x16];
    void *ptr = MENU_AT(4);

    ship_stats_active_selectors(local, &menu_screen_table);
    return ship_stats_maximum_hp(ptr, local);
}

/* --- 0x8019406C: settings option 3 availability, a VM leftover --- */

/*
 * Unused availability callback (settings_option_available entry 3): prints "What is VM?"
 * twice through the no-op sink debug_print_compiled_out and reports "not available".
 */
/*
 * settings_vm_option_available_stub: settings option 3 availability, a VM leftover.
 *
 * Game: entry 3 of the settings screen's availability table settings_option_available: a Dreamcast VMU option
 *   that is never available here.
 * In: none.
 * Out: 0.
 * Side effects: passes "What is VM?" to the compiled-out debug print twice.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int settings_vm_option_available_stub(void) {
    debug_print_compiled_out(settings_vm_option_available_stub_message);
    debug_print_compiled_out(settings_vm_option_available_stub_message);
    return 0;
}

/* --- 0x801940AC: whether the rumble option is available --- */

/*
 * settings_rumble_option_available: whether the rumble option is available.
 *
 * Game: entry 2 of the settings screen's availability table: the vibration option is offered only
 *   when the controller in port 0 can rumble.
 * In: none. Asks rumble_channel_available(0).
 * Out: 1 if it can, else 0.
 * Side effects: stores the answer at rumble_option_probe +8.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 settings_rumble_option_available(void) {
    s32 result = rumble_channel_available(0);
    s32 is_ready;

    if (result == 1) {
        is_ready = 1;
    } else {
        is_ready = 0;
    }
    rumble_option_probe[2] = result;
    if (is_ready == 1) {
        return 1;
    }
    return 0;
}

/* --- 0x801940FC: settings option 1 is always available --- */

/* Availability callback, settings_option_available entry 1: always available. */
/*
 * settings_option1_available: settings option 1 is always available.
 *
 * Game: an always-true entry of settings_option_available: entry 1, which the settings screen polls.
 * In: none.
 * Out: 1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int settings_option1_available(void) {
    return 1;
}

/* --- 0x80194104: settings option 0 is always available --- */

/* Availability callback, settings_option_available entry 0: always available. */
/*
 * settings_option0_available: settings option 0 is always available.
 *
 * Game: an always-true entry of settings_option_available: entry 0 (the sound mode), which the settings screen
 *   polls.
 * In: none.
 * Out: 1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int settings_option0_available(void) {
    return 1;
}

/* --- 0x8019410C: apply settings option 3: game flag 0x445 --- */

/*
 * Option-apply handler, settings_option_apply entry 3: chosen value 0 sets game
 * flag 0x445 (word 0x22 bit 5), anything else clears it.
 */
/*
 * settings_apply_option3: apply settings option 3: game flag 0x445.
 *
 * Game: entry 3 of the settings screen's apply table settings_option_apply.
 * In: the chosen value at menu_page_records +0x8B4.
 * Out: none.
 * Side effects: value 0 sets game flag 0x445, any other clears it.
 * Confirmed: read from the code; which setting flag 0x445 is has not been seen in a run
 */
void settings_apply_option3(void) {
    /* +0x8B4: the value chosen for the current option row. */
    if (*(int *)(menu_page_records + 0x8B4) == 0) {
        *(unsigned int *)(((char *)&event_flag_bits) + 0x88) |= 0x20;
        return;
    }

    *(unsigned int *)(((char *)&event_flag_bits) + 0x88) &= ~0x20;
}

/* --- 0x80194150: apply the rumble setting: game flag 0x444 --- */

static inline s32 flag_get(u32 n)
{
    return (event_flag_bits[n >> 5] >> (n & 0x1F)) & 1;
}

static inline void flag_set(u32 n)
{
    event_flag_bits[n >> 5] |= 1U << (n & 0x1F);
}

static inline void flag_clear(u32 n)
{
    event_flag_bits[n >> 5] &= ~(1U << (n & 0x1F));
}

/*
 * settings_apply_rumble: apply the rumble setting: game flag 0x444.
 *
 * Game: entry 2 of the apply table: turning vibration on gives a short rumble as feedback.
 * In: the chosen value at menu_page_records +0x8B4 (0 is on).
 * Out: none.
 * Side effects: value 0: sets flag 0x444 if it was clear and starts a 15-frame rumble packet
 *   (rumble_sample_packet, rumble_sample_frames), stopping one in progress. Other values clear the flag.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void settings_apply_rumble(void)
{
    if ((*(SettingsApplyRumbleGlobals *)&menu_page_records).busy_8B4 == 0) {
        if (flag_get(0x444) == 0) {
            flag_set(0x444);
            if ((*(SettingsApplyRumbleProbe *)&rumble_option_probe).ready_08 != 0) {
                rumble_sample_pad = 0;
            }
            if (rumble_sample_frames != 0) {
                rumble_stop_and_clear(rumble_sample_pad);
            }
            rumble_sample_frames = 0xF;
            rumble_sample_packet[0] = 1;
            rumble_sample_packet[1] = 1;
            rumble_sample_packet[2] = 7;
            rumble_sample_packet[3] = 0xF;
            rumble_sample_packet[4] = 0;
        }
    } else {
        flag_clear(0x444);
    }
}

/* --- 0x80194210: apply settings option 1: game flag 0x443 --- */

/*
 * Option-apply handler, settings_option_apply entry 1: chosen value 0 clears game
 * flag 0x443 (word 0x22 bit 3), anything else sets it.
 */
/*
 * settings_apply_option1: apply settings option 1: game flag 0x443.
 *
 * Game: entry 1 of the settings screen's apply table.
 * In: the chosen value at menu_page_records +0x8B4.
 * Out: none.
 * Side effects: value 0 clears game flag 0x443, any other sets it.
 * Confirmed: read from the code; which setting flag 0x443 is has not been seen in a run
 */
void settings_apply_option1(void) {
    if (*(int *)(menu_page_records + 0x8B4) == 0) {
        *(unsigned int *)(((char *)&event_flag_bits) + 0x88) &= ~0x8;
        return;
    }

    *(unsigned int *)(((char *)&event_flag_bits) + 0x88) |= 0x8;
}

/* --- 0x80194254: store the chosen sound mode --- */

/*
 * Option-apply handler, settings_option_apply entry 0: stores the chosen sound
 * mode (0 = stereo, 1 = mono) for field_menu_apply_sound_mode to apply.
 */
/*
 * settings_store_sound_mode: store the chosen sound mode.
 *
 * Game: entry 0 of the apply table: stereo (0) or mono (1).
 * In: the chosen value at menu_page_records +0x8B4.
 * Out: none.
 * Side effects: writes sound_mode_setting, which field_menu_apply_sound_mode applies.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void settings_store_sound_mode(void) {
    sound_mode_setting = *(int *)(menu_page_records + 0x8B4);
}

/* --- 0x80194268: applies the sound-mode word to MusyX (sndOutputMode) and to the SRAM setting (OSSetSoundMode) --- */

/*
 * Applies the sound-mode word to MusyX (sndOutputMode) and to the SRAM
 * setting (OSSetSoundMode): 0 selects stereo, non-zero mono.
 */
void field_menu_apply_sound_mode(void) {
    fn_8026DEB8(sound_mode_setting == 0);
    fn_802373A8(sound_mode_setting == 0);
}

/* --- 0x801942A4: refresh the settings screen's four option bytes --- */

static inline u32 flag_test(u32 n)
{
    return event_flag_bits[n >> 5] & (1U << (n & 0x1F));
}

/*
 * settings_refresh_option_bytes: refresh the settings screen's four option bytes.
 *
 * Game: what each settings row shows as its current choice.
 * In: the sound mode sound_mode_setting and game flags 0x443, 0x444 and 0x445.
 * Out: none.
 * Side effects: writes the four bytes at settings_option_values: mono, flag 0x443 set, flag 0x444 clear,
 *   flag 0x445 set.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void settings_refresh_option_bytes(void)
{
    s32 set;

    ((s8 *)&settings_option_values)[0] = sound_mode_setting != 0;
    set = flag_get(0x443);
    if (set) {
        ((s8 *)&settings_option_values)[1] = 1;
    } else {
        ((s8 *)&settings_option_values)[1] = 0;
    }
    if (flag_test(0x444)) {
        ((s8 *)&settings_option_values)[2] = 0;
    } else {
        ((s8 *)&settings_option_values)[2] = 1;
    }
    if (flag_test(0x445)) {
        ((s8 *)&settings_option_values)[3] = 1;
    } else {
        ((s8 *)&settings_option_values)[3] = 0;
    }
}

/* --- 0x80194334: seeds the sound-mode option from SRAM (OSGetSoundMode) --- */

/*
 * Seeds the sound-mode option from SRAM (OSGetSoundMode): stereo -> 0,
 * mono -> 1, in both the mode word and display byte 0.
 */
void field_menu_seed_sound_mode(void) {
    if (fn_80237328() == 1) {
        /* settings_option_values is byte 0 of the s8[4] option display array. */
        settings_option_values = 0;
        sound_mode_setting = 0;
    } else {
        settings_option_values = 1;
        sound_mode_setting = 1;
    }
}

/* --- 0x80194378: returns option display byte [index] (0..3, unchecked), filled by settings_refresh_option_bytes --- */

/*
 * Returns option display byte [index] (0..3, unchecked), filled by settings_refresh_option_bytes:
 * [0] mono, [1] flag 0x443, [2] !flag 0x444, [3] flag 0x445.
 */
int field_menu_option_display_byte(int index_wide) { s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    return (&settings_option_values)[index];
}

/* --- 0x8019438C: whether the list mode is 1 --- */

/* Two-state mode query (menu_page_records + 0x70C): 1 for mode 1, else 0. */
/*
 * field_menu_list_mode_is_1: whether the list mode is 1.
 *
 * Game: the list screens serve two lists, chosen by the mode word menu_page_records +0x70C (1 is the
 *   discoveries).
 * In: none.
 * Out: 1 in mode 1, else 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int field_menu_list_mode_is_1(void) {
    int result = 0;
    int state = *(int*)(menu_page_records + 0x70c);

    switch (state) {
    case 0:
        result = 0;
        break;
    case 1:
        result = 1;
        break;
    }

    return result;
}

/* --- 0x801943C0: the list mode constant 0x10 --- */

/* Two-state mode query: 0x10 for every mode (retail keeps the switch). */
/*
 * field_menu_list_mode_const_10: the list mode constant 0x10.
 *
 * Game: a per-mode value that is the same for both list modes.
 * In: none.
 * Out: 0x10.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int field_menu_list_mode_const_10(void) {
    int result = 0x10;
    int state = *(int*)(menu_page_records + 0x70c);

    switch (state) {
    case 0:
        result = 0x10;
        break;
    case 1:
        result = 0x10;
        break;
    }

    return result;
}

/* --- 0x801943F4: the number of columns of the list grid --- */

/* Two-state mode query: 8 for mode 1, else 6. */
/*
 * field_menu_list_columns: the number of columns of the list grid.
 *
 * Game: the list grid is 6 wide in mode 0 and 8 wide for the discoveries.
 * In: the mode word menu_page_records +0x70C.
 * Out: 6 or 8.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int field_menu_list_columns(void) {
    int result = 6;
    int state = *(int*)(menu_page_records + 0x70c);

    switch (state) {
    case 0:
        result = 6;
        break;
    case 1:
        result = 8;
        break;
    }

    return result;
}

/* --- 0x80194428: the list mode node 0x8E or 0x90 --- */

/* Two-state mode query: 0x90 for mode 1, else 0x8E. */
/*
 * field_menu_list_node_8e_or_90: the list mode node 0x8E or 0x90.
 *
 * Game: which menu node a list screen uses, by mode.
 * In: the mode word.
 * Out: 0x8E, or 0x90 in mode 1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int field_menu_list_node_8e_or_90(void) {
    int result = 0x8e;
    int state = *(int*)(menu_page_records + 0x70c);

    switch (state) {
    case 0:
        result = 0x8e;
        break;
    case 1:
        result = 0x90;
        break;
    }

    return result;
}

/* --- 0x8019445C: the list mode node 0x8D or 0x8F --- */

/* Two-state mode query: 0x8F for mode 1, else 0x8D. */
/*
 * field_menu_list_node_8d_or_8f: the list mode node 0x8D or 0x8F.
 *
 * Game: which menu node a list screen uses, by mode.
 * In: the mode word.
 * Out: 0x8D, or 0x8F in mode 1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int field_menu_list_node_8d_or_8f(void) {
    int result = 0x8d;
    int state = *(int*)(menu_page_records + 0x70c);

    switch (state) {
    case 0:
        result = 0x8d;
        break;
    case 1:
        result = 0x8f;
        break;
    }

    return result;
}

/* --- 0x80194490: the list mode node 0x87 or 0x88 --- */

/* Two-state mode query: 0x88 for mode 1, else 0x87. */
/*
 * field_menu_list_node_87_or_88: the list mode node 0x87 or 0x88.
 *
 * Game: which menu node a list screen uses, by mode.
 * In: the mode word.
 * Out: 0x87, or 0x88 in mode 1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int field_menu_list_node_87_or_88(void) {
    int result = 0x87;
    int state = *(int*)(menu_page_records + 0x70c);

    switch (state) {
    case 0:
        result = 0x87;
        break;
    case 1:
        result = 0x88;
        break;
    }

    return result;
}

/* --- 0x801944C4: returns the two-state mode word at menu_page_records + 0x70C --- */

/* Returns the two-state mode word at menu_page_records + 0x70C. */
int field_menu_two_state_mode_word(void) {
    return *(int *)(menu_page_records + 0x70C);
}

/* --- 0x801944D4: formats the mode's model file name into buffer buffer with sprintf --- */

/*
 * Formats the mode's model file name into buffer buffer with sprintf:
 * mode 0 "ts0007%02d.mld", mode 1 "hakken%02d.mld". Other modes write
 * nothing and return buffer.
 */
int field_menu_format_model_name(int buffer, int member) {
    int state = *(int *)(menu_page_records + 0x70c);

    switch (state) {
    case 0:
        return (signed char)fn_8025CB24(buffer, field_menu_format_list_selection_format1, member);
    case 1:
        return (signed char)fn_8025CB24(buffer, field_menu_format_list_selection_format2, member);
    default:
        return buffer;
    }
}

/* --- 0x80194548: format the number of the list selection --- */

/*
 * field_menu_format_list_selection: format the number of the list selection.
 *
 * Game: prints the selected entry's number on the list screen: its grid index in mode 0, the index
 *   of the discovery at that grid position in mode 1.
 * In: dst, an unused argument, fallback. Reads the cursor (column at +4, row at +0x44) of the
 *   screen task's record (field_menu_root).
 * Out: the formatter's result as a signed byte, or fallback in any other mode.
 * Side effects: formats into dst (fn_8025CB24).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 field_menu_format_list_selection(void *dst, s32 unused1, s32 fallback) {
    MenuPageRecord *child = MENU_PAGE();
    s32 state = *(s32 *)(((u8 *)&menu_page_records) + 0x70c);
    s32 selected_result = fallback;

    if (state == 1) {
        goto state_1;
    }
    if (state >= 1) {
        goto done;
    }
    if (state < 0) {
        selected_result = fallback;
    } else {
        selected_result = (s8)((s32 (*)(void *, char *, ...))fn_8025CB24)(
            dst, field_menu_format_list_selection_format1,
            child->lists[0].selected + child->lists[4].selected * 6);
    }
    goto done;

state_1:
    {
        FieldMenuFormatListSelectionGridIterator iterator;
        s32 value = child->lists[0].selected + child->lists[4].selected * 8;

        iterator.index = 0;
        iterator.entry = discovery_entries;
        for (; iterator.index < 0x58;
             iterator.entry++, iterator.index++) {
            if (value == iterator.entry->key_24) {
                selected_result = iterator.index;
                goto format_state_1;
            }
        }

        if (iterator.index == 0x58) {
            selected_result = 0;
        }

format_state_1:
        selected_result = (s8)((s32 (*)(void *, char *, ...))fn_8025CB24)(
            dst, field_menu_format_list_selection_format2, selected_result);
        goto done;
    }

done:
    return selected_result;
}

/* --- 0x801946E8: whether a list entry has been found --- */

#define FIELD_MENU_LIST_ENTRY_FOUND_FLAG(n) (event_flag_bits[(u32)(n) >> 5] & (1 << ((u32)(n) & 0x1F)))

/* Bit test on the global flag words; the argument is evaluated once per use. */

/* Index of the grid entry keyed `target`, 0 when absent. Retail has no return
 * on the (unreachable) path where the scan ends early without a match. */
static inline s32 field_menu_list_entry_found_grid_index(s32 target)
{
    s32 i;

    for (i = 0; i < 0x58; i++) {
        if (target == discovery_entries[i].key_24) {
            return i;
        }
    }
    if (i == 0x58) {
        return 0;
    }
}

/* Returns whether the event `base + value * step` is flagged (mode 0: its own flag
 * id; mode 1: flag 0xB54 + its grid index); other modes return `value`. The
 * switch returns keep retail's explicit 1/0 branches. */
/*
 * field_menu_list_entry_found: whether a list entry has been found.
 *
 * Game: whether the entry at a grid position shows on the list screen: in mode 0 its own game flag
 *   (panel_labels +4), in mode 1 discovery flag 0xB54 + index.
 * In: value, base, step (the entry is base + value * step).
 * Out: 1 or 0; in any other mode, value.
 * Side effects: none.
 * Confirmed: the journal's list against Dolphin, which showed a retail-stride view of panel_labels
 *   hiding written entries (2026-12-15; the development notes).
 */
s32 field_menu_list_entry_found(s32 value, s32 base, s32 step)
{
    u32 flag;

    switch ((*(FieldMenuListEntryFoundConfig *)&menu_page_records).mode_70C) {
    case 0:
        flag = panel_labels[base + value * step].bitmap_index;
        switch (FIELD_MENU_LIST_ENTRY_FOUND_FLAG(flag) != 0) {
        default:
            return 1;
        case 0:
            return 0;
        }
    case 1:
        switch (FIELD_MENU_LIST_ENTRY_FOUND_FLAG(field_menu_list_entry_found_grid_index(base + value * step) + 0xB54)) {
        default:
            return 1;
        case 0:
            return 0;
        }
    }
    return value;
}

/* --- 0x801949AC: compute the selected grid row --- */

/*
 * Departure from the decomp: the words at
 * menu_page_records + 0x784 and + 0x7C4 are s32 indices (status_panel_list_cursor_callback writes them), the first
 * page and the cursor, which retail adds as `data_04 + index_44 * stride` through a
 * `u8 *` member and returns as a pointer; the only caller, panel_label_draw, uses the result
 * as a row index. On the host the pointer member made the view read 8 bytes at +0x788
 * and the index at +0x7CC, so the override reads both words at their retail offsets and
 * returns the row as an int (panel_label_draw declares it so). Retail leaves the stride
 * unassigned for a mode other than 0 or 1; the override uses 0 there.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0012.
 *
 * Reads the mode at menu_page_records + 0x70C and returns the table's first word plus its
 * cursor times the stride, six for mode 0 and eight for mode 1.
 */

int field_menu_selected_grid_row(void) {
    FieldMenuSelectedGridRowTable *table = (FieldMenuSelectedGridRowTable *)(((u8 *)&menu_page_records) + 0x780);
    int stride = 0;

    switch (*(int *)(((u8 *)&menu_page_records) + 0x70C)) {
    case 0:
        stride = 6;
        break;
    case 1:
        stride = 8;
        break;
    }

    return table->data_04 + table->index_44 * stride;
}

/* --- 0x801949F8: look up a crew member's value --- */

/*
 * Departure from the decomp: retail returns
 * ship_stats_option_value's result, left in r3 by the tail of a function the decomp declares `void`;
 * on the host the value has to be returned, as crew_stat_panel_draw reads it.
 * porting rules: "Additional numeric and dispatch contracts" (field_menu_crew_member_value returns
 * ship_stats_option_value's lookup result).
 *
 * Returns ship_stats_option_value(table, kind).
 */

int field_menu_crew_member_value(int table, int kind) {
    return ship_stats_option_value(table, kind);
}

/* --- 0x80194A18: the off-duty crew member of a role, when both are recruited --- */

/*
 * crew_role_off_duty_member: the off-duty crew member of a role, when both are recruited.
 *
 * Game: the 22 crew members are eleven roles with two candidates each (ids 2n and 2n+1); game flag
 *   0x40F + id is "recruited", 0x425 + id is "on duty".
 * In: index (the role).
 * Out: -1 unless both are recruited; else the first if it is off duty, otherwise the second.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int crew_role_off_duty_member(int index) {
    int selector = index * 2;

    if (flag_40f_test((s8)selector) == 0) {
        return -1;
    }
    if (flag_40f_test((s8)(selector + 1)) == 0) {
        return -1;
    }

    if (flag_425_test((s8)selector) == 0) {
        return selector;
    }
    return selector + 1;
}

/* --- 0x80194A8C: the crew member a role shows --- */

/*
 * crew_role_shown_member: the crew member a role shows.
 *
 * Game: which of a role's two candidates the crew screen shows: the only recruited one, or with
 *   both recruited the first when it is on duty, else the second.
 * In: index (the role).
 * Out: the crew id, or -1 when neither is recruited.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int crew_role_shown_member(int index) {
    int selector = index * 2;

    if (flag_40f_test((s8)selector) == 0) {
        if (flag_40f_test((s8)(selector + 1)) == 0) {
            return -1;
        }
        return selector + 1;
    }

    if (flag_40f_test((s8)(selector + 1)) == 0) {
        return selector;
    }
    if (flag_425_test((s8)selector) == 0) {
        return selector + 1;
    }
    return selector;
}

/* --- 0x80194B18: whether a crew member is on duty --- */

/*
 * crew_member_is_on_duty: whether a crew member is on duty.
 *
 * Game: the mark beside a crew member on the crew screen.
 * In: selector (the crew id).
 * Out: 1 if game flag 0x425 + id is set, else 0.
 * Side effects: none (the loop over the recruited members discards its results).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int crew_member_is_on_duty(int selector) {
    int i;

    for (i = 0; i < 0x16; i++) {
        if (flag_40f_test((s8)i) == 1) {
            flag_425_test((s8)i);
        }
    }

    if (flag_425_test((s8)selector) == 1) {
        return 1;
    }
    return 0;
}

/* --- 0x80194B84: snapshot the duty state of the 22 crew members --- */

/*
 * crew_snapshot_duty_states: snapshot the duty state of the 22 crew members.
 *
 * Game: the crew screen keeps a copy of who was on duty when it opened.
 * In: results (22 bytes).
 * Out: none.
 * Side effects: writes -1 for a member not recruited, 1 on duty, 0 off duty.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void crew_snapshot_duty_states(s8 *results) {
    s8 *output = results;
    int i;
    s8 result;

    for (i = 0; i < 0x16; i++) {
        if (flag_40f_test((s8)i) == 1) {
            if (flag_425_test((s8)i) == 1) {
                result = 1;
            } else {
                result = 0;
            }
        } else {
            result = -1;
        }
        *output++ = result;
    }
}

/* --- 0x80194C00: a crew role's name record --- */

/*
 * crew_role_name_record: a crew role's name record.
 *
 * Game: the role names ("Helmsman", "Engineer", ...) are nine-byte records in crew_role_names.
 * In: index (the role).
 * Out: the record.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
CrewRoleNameRecordEntry* crew_role_name_record(int index) {
    return (CrewRoleNameRecordEntry *)skies_language_string((const char *)&crew_role_names[(s8)index]); /* skies: language */
}

/* --- 0x80194C18: a crew member's role --- */

/* 22 crew records of 0x24 bytes; the name string is at +0. */

/*
 * Returns crew member [index]'s role index (record byte +0x11), used to
 * select the role name (Helmsman, Engineer, ...) via crew_role_name_record.
 */
/*
 * crew_member_role: a crew member's role.
 *
 * Game: which of the roles a crew member fills.
 * In: index (the crew id).
 * Out: byte +0x11 of the crew record (crew_records, 0x24 bytes each).
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 crew_member_role(int index_wide) { s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 value = (s8)crew_records[index].value_11;

    return value;
}

/* --- 0x80194C38: a crew member's description text --- */

/*
 * crew_member_description: a crew member's description text.
 *
 * Game: the help line shown for the selected crew member.
 * In: index (the crew id).
 * Out: the text pointer from crew_help_texts.
 * Side effects: none.
 * Confirmed: read from the code: the crew screen passes it to field_menu_set_help_text, and the
 *   ship battle reads the same table for a crew command's line
 */
void* crew_member_description(int index_wide) { s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    return crew_help_texts[index];
}

/* --- 0x80194C50: a crew member's record --- */

/*
 * crew_member_record: a crew member's record.
 *
 * Game: the crew roster crew_records: 22 records of 0x24 bytes, the name first ("Lawrence", "Don",
 *   ...).
 * In: index (the crew id).
 * Out: the record.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
CrewRecord* crew_member_record(int index_wide) { s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    return &crew_records[index];
}

/* --- 0x80194C68: stores value in cell (row, column) of a two-column word table (8-byte rows) --- */

/* Stores value in cell (row, column) of a two-column word table (8-byte rows). */
void field_menu_store_table_cell(u32 *base, u32 row, u32 column, u32 value) {
    *(u32 *)((char *)base + row * 8 + column * 4) = value;
}

/* --- 0x80194C7C: returns 1 when cell (row, column) of a two-column word table is not -1 --- */

/* Returns 1 when cell (row, column) of a two-column word table is not -1. */
s32 field_menu_table_cell_is_set(s32* table, s32 row, s32 column) {
    s32 value = *(s32*)((char*)table + row * 8 + column * 4);

    /* Branch-free (value != -1): both terms are non-negative only for -1. */
    return (u32)((-1 - value) | (value + 1)) >> 31;
}

/* --- 0x80194CA0: route page callback 1 is always available --- */

/* Callback table route_page_option_available entry 1 (polled by route_page_refresh_options): always true. */
/*
 * route_page_option1_available: route page callback 1 is always available.
 *
 * Game: an always-true entry of the two-entry table route_page_option_available: entry 1, which route_page_refresh_options
 *   (route_page.c) polls.
 * In: none.
 * Out: 1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int route_page_option1_available(void) {
    return 1;
}

/* --- 0x80194CA8: route page callback 0 is always available --- */

/* Callback table route_page_option_available entry 0 (polled by route_page_refresh_options): always true. */
/*
 * route_page_option0_available: route page callback 0 is always available.
 *
 * Game: an always-true entry of the two-entry table route_page_option_available: entry 0, which route_page_refresh_options
 *   (route_page.c) polls.
 * In: none.
 * Out: 1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int route_page_option0_available(void) {
    return 1;
}

/* --- 0x80194CB0: formation slot 4 is always available --- */

/* Five-slot availability table formation_slot_available entry 4: always true. */
/*
 * formation_slot4_available: formation slot 4 is always available.
 *
 * Game: an always-true entry of the five-slot table formation_slot_available: entry 4, which the formation
 *   screen polls.
 * In: none.
 * Out: 1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int formation_slot4_available(void) {
    return 1;
}

/* --- 0x80194CB8: a party status check that always passes --- */

/*
 * Constant-true predicate called directly by the party_status_set_targets..party_status_switch_nodes_on
 * menu family.
 */
/*
 * party_status_always_true: a party status check that always passes.
 *
 * Game: a condition the party status screen tests before placing and animating its rows; always
 *   true in this build.
 * In: none.
 * Out: 1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int party_status_always_true(void) {
    return 1;
}

/* --- 0x80194CC0: formation slot 3 is always available --- */

/* Five-slot availability table formation_slot_available entry 3: always true. */
/*
 * formation_slot3_available: formation slot 3 is always available.
 *
 * Game: an always-true entry of the five-slot table formation_slot_available: entry 3, which the formation
 *   screen polls.
 * In: none.
 * Out: 1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int formation_slot3_available(void) {
    return 1;
}

/* --- 0x80194CC8: count the set flags among 0xAC8 to 0xACF --- */

#define FLAGS_AC8_COUNT_SET_FLAG(n) (event_flag_bits[(u32)(n) >> 5] & (1 << ((u32)(n) & 0x1F)))

/* Bit test on the global flag words. */

/* Counts how many of the eight flags 0xAC8..0xACF are set. The switch keeps
 * retail's normalised truth value and branch (an `if` folds into an add). */
/*
 * flags_ac8_count_set: count the set flags among 0xAC8 to 0xACF.
 *
 * Game: entry 2 of the formation screen's five-slot table and a count it reads directly: how many
 *   of eight game flags are set. What the eight flags record is not worked out.
 * In: none.
 * Out: 0 to 8.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 flags_ac8_count_set(void)
{
    s32 count;
    s32 i;

    count = 0;
    for (i = 0; i < 8; i++) {
        switch (FLAGS_AC8_COUNT_SET_FLAG(i + 0xAC8) != 0) {
        case 0:
            break;
        default:
            count++;
            break;
        }
    }
    return count;
}

/* --- 0x80194DA0: whether the crew slot is available --- */

/*
 * Five-slot availability table formation_slot_available entry 1: true only when one of
 * game flags 0x40F..0x424 is set, the ship slot byte is not 0..5, 7 or 12,
 * and party slot 0 holds member 0.
 */
/*
 * formation_crew_slot_available: whether the crew slot is available.
 *
 * Game: entry 1 of the five-slot table formation_slot_available: the crew entry is offered only with at least
 *   one crew member recruited, Vyse leading the party, and the ship byte script_byte_variables +6 not one
 *   of 0 to 5, 7 or 12.
 * In: none.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int formation_crew_slot_available(void) {
    int i;
    int state;
    int enabled;

    /* flag_40f_test(i) tests game flag 0x40F + i (22 flags, likely one per crew member). */
    for (i = 0; i < 0x16; i++) {
        if (flag_40f_test((signed char)i) == 1) {
            break;
        }
    }

    if (i == 0x16) {
        return 0;
    }

    /* Signed slot byte that indexes the ship table bridge_ship_records. */
    state = *(signed char *)(((char *)&script_byte_variables) + 6);
    switch (state) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 7:
    case 12:
        enabled = 0;
        break;
    default:
        /* First party slot byte (member id in slot 0). */
        if (*(signed char *)(((char *)&game_progress) + 0x328) != 0) {
            enabled = 0;
        } else {
            enabled = 1;
        }
        break;
    }

    return enabled == 1;
}

/* --- 0x80194E64: formation slot 0 is always available --- */

/* Five-slot availability table formation_slot_available entry 0: always true. */
/*
 * formation_slot0_available: formation slot 0 is always available.
 *
 * Game: an always-true entry of the five-slot table formation_slot_available: entry 0, which the formation
 *   screen polls.
 * In: none.
 * Out: 1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int formation_slot0_available(void) {
    return 1;
}

/* --- 0x80194E6C: the equipment page's page count --- */

/*
 * equipment_page_count_pages: the equipment page's page count.
 *
 * Game: how many pages the equip list has for the selected member and category (the arrows are
 *   drawn from it).
 * In: none. Reads the member and category of menu_page_records and the page of the screen task's
 *   record.
 * Out: the query's page count.
 * Side effects: runs inventory_query_equipment on a query on the stack.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 equipment_page_count_pages(void) {
    Query query;
    Config *config = &(*(Config *)&menu_page_records);
    MenuPageRecord *member;
    s32 number;
    s32 category;
    s32 page;

    member = MENU_PAGE();
    category = config->category + 6;
    number = (s8)config->member;
    page = member->lists[4].selected;
    query.member = number;
    query.category = category;
    query.page = page;
    inventory_query_equipment(&query);
    return query.pages;
}

/* --- 0x80194ECC: the equipment page's selected item --- */

/*
 * equipment_page_selected_id: the equipment page's selected item.
 *
 * Game: the id of the piece under the cursor of the equip list.
 * In: none. Reads the member and category of menu_page_records and the page and selection of the screen
 *   task's record.
 * Out: the item id of the selected row.
 * Side effects: runs inventory_query_equipment on a query on the stack.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s16 equipment_page_selected_id(void) {
    Query query;
    Config *config = &(*(Config *)&menu_page_records);
    MenuPageRecord *member;
    s32 number;
    s32 category;
    s32 page;

    member = MENU_PAGE();
    category = config->category + 6;
    number = (s8)config->member;
    page = member->lists[4].selected;
    query.member = number;
    query.category = category;
    query.page = page;
    inventory_query_equipment(&query);
    return query.rows[member->lists[0].selected].id;
}

/* --- 0x80194F3C: recompute the ship's stats --- */

/* Conflicts with the definition `void ship_stats_selectors_apply_shared(void)` (fn_8021B2B4.c);
   the argument is only forwarded in r3 and never read. */

/*
 * Rebuilds the crew selector list and reapplies the ship configuration
 * (ship_stats_selectors_apply_shared). Callers use void(void); the object argument is not real,
 * since ship_stats_selectors_apply_shared takes none.
 */
/*
 * field_menu_recompute_ship_stats: recompute the ship's stats.
 *
 * Game: after the crew or the ship's parts change in the menu, the ship's numbers are worked out
 *   again.
 * In: an argument that is forwarded and never read.
 * Out: none.
 * Side effects: ship_stats_selectors_apply_shared.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void field_menu_recompute_ship_stats(void* object) {
    ship_stats_selectors_apply_shared(object);
}

/* --- 0x80194F5C: colour for a stat comparison (0xAARRGGBB) --- */

/*
 * Colour for a stat comparison (0xAARRGGBB): dark green when the new value
 * rose, dark red when it fell, default text colour when unchanged.
 */
int field_menu_stat_comparison_colour(int left, int right) {
    if (left > right) {
        return 0xFF2B5000;
    }
    if (left < right) {
        return 0xFF800000;
    }
    return 0xFF201008;
}
