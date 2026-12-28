/*
 * field_runtime: the field runtime: the controller, warps, the default route handler and the sound bank choice.
 */

#include "guest.h"
#include "main_mode.h"
#include "pad_record.h"
#include "character_record.h"
#include "game_progress.h"
#include "vec3f.h"
#include "field_actor.h"
#include "field_queued_sprite_groups.h"
#include "field_lookup.h"
#include "battle_data.h"

typedef signed int s32;
typedef float f32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef signed short s16;
typedef unsigned short u16;
typedef signed char s8;
typedef double f64;

typedef struct FieldSpriteGroupQueueEntry {
    u8 payload[0x1C];
    f32 first;
    f32 second;
    f32 third;
    s32 value;
} FieldSpriteGroupQueueEntry;

typedef struct RouteWarpSubState {
    u8 pad_00[0x28];
    unsigned short value_28;
    unsigned short value_2A;
    s16 value_2C;
    s16 value_2E;
} RouteWarpSubState;

typedef struct RouteWarpState {
    u8 pad_00[0x38];
    f32 coords_38[3];
    s32 values_44[3];
    u8 pad_50[0x168];
    unsigned int sub_1B8 /* guest address: RouteWarpSubState * */;
} RouteWarpState;

typedef struct WarpSavePlayerPoseRouteWarpSubState {
    u8 pad_00[0x2A];
    u16 value_2A;
} WarpSavePlayerPoseRouteWarpSubState;

typedef struct RouteWarpMenuState {
    s32 previous_route_id_00;
    s32 route_id_04;
    u8 route_letter_08;
    u8 pad_09[0xB];
} RouteWarpMenuState;

typedef struct RouteWarpMenuRouteWarpMenuState {
    s32 previous_route_id_00;
    s32 route_id_04;
    u8 route_letter_08;
} RouteWarpMenuRouteWarpMenuState;

typedef struct RouteInput {
    s8 letter_down_00;
    s8 letter_up_01;
    s8 route_down_02;
    s8 route_up_03;
    s8 pad_04;
    s8 route_page_down_05;
    s8 route_page_up_06;
    s8 pad_07[5];
} RouteInput;

typedef struct ChannelResetLoop {
    s32 channel;
    CharacterRecord *record;
} ChannelResetLoop;

typedef struct RouteLookup {
    s16 route_id_00;
    s8 route_letter_02;
    u8 pad_03;
    GuestPtr value_04;
} RouteLookup;

typedef struct WarpHeadParseBufferRouteWarpMenuState WarpHeadParseBufferRouteWarpMenuState;

typedef struct WarpHeadNameParseRecord {
    s32 first_00;
    s32 second_04;
    s8 letter_08;
} WarpHeadNameParseRecord;

typedef struct {
    u32 count;
    GuestPtr entries;
} FieldRecordFindKeyTable;

typedef struct RouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    void* route_24;
} RouteTask;

typedef struct RouteCleanupTask {
    u8 pad_00[0x24];
    FieldActor* route_24;
} RouteCleanupTask;

typedef struct RouteBackref {
    u8 pad_00[0x38];
    GuestPtr task_38;
    u8 active_3C;
} RouteBackref;

typedef struct MapDrawModHandlerRouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    FieldActor* route_24;
} MapDrawModHandlerRouteTask;

typedef struct RoutePath {
    u8 pad_00[0x4];
    u32 count_04;
} RoutePath;

typedef struct RouteResource {
    u8 pad_00[0x24];
    GuestPtr field_24;
    GuestPtr field_28;
} RouteResource;

typedef struct RouteNameBlock {
    u8 pad_00[0x24];
    char name_24[1];
} RouteNameBlock;

typedef struct FieldRouteDefaultHandlerRouteObject {
    u8 pad_00[0xB4];
    Vec3f vec_B4;
    Vec3f vec_C0;
    u8 pad_CC[0x1C];
    GuestPtr path_E8;
    u8 pad_EC[0x80];
    u16 field_16C;
    u8 pad_16E[0x1E];
    f32 frame_18C;
    u8 pad_190[0x2C];
    GuestPtr resource_1BC;
    u8 pad_1C0[0x8];
    GuestPtr name_block_1C8;
} FieldRouteDefaultHandlerRouteObject;

typedef struct FieldRouteDefaultHandlerRouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    FieldRouteDefaultHandlerRouteObject* route_24;
} FieldRouteDefaultHandlerRouteTask;

typedef struct StageDefaultHandlerRouteBackref {
    u8 pad_00[0x38];
    unsigned int task_38 /* guest address: MapDrawModHandlerRouteTask * */;
    u8 active_3C;
} StageDefaultHandlerRouteBackref;

typedef struct StageDefaultHandlerRouteObject {
    u8 pad_00[0x1BC];
    unsigned int resource_1BC /* guest address: void * */;
    u8 pad_1C0[0x8];
    unsigned int backref_1C8 /* guest address: StageDefaultHandlerRouteBackref * */;
} StageDefaultHandlerRouteObject;

typedef struct StageDefaultHandlerRouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    StageDefaultHandlerRouteObject* route_24;
} StageDefaultHandlerRouteTask;

typedef struct RouteTaskReleaseRouteTask {
    u8 pad_00[0x24];
    StageDefaultHandlerRouteObject* route_24;
} RouteTaskReleaseRouteTask;

typedef struct SpawnedTaskInitObjectRouteObject SpawnedTaskInitObjectRouteObject;
typedef struct SpawnedTaskInitObjectRouteTask {
    void* callback_00;
    u8 pad_04[0x20];
    SpawnedTaskInitObjectRouteObject* route_24;
} SpawnedTaskInitObjectRouteTask;

typedef struct SpawnedTaskInitObjectRouteObject {
    u8 pad_000[0x4];
    u32 field_004;
    u8 pad_008[0x24];
    u32 field_02C;
    u8 pad_030[0x8];
    float x_038;
    float y_03C;
    float z_040;
    s32 field_044;
    s32 field_048;
    s32 field_04C;
    float field_050;
    float field_054;
    float field_058;
    u8 pad_05C[0x88];
    GuestPtr field_0E4;
    GuestPtr field_0E8;
    u8 pad_0EC[0x14];
    GuestPtr field_100;
    u8 pad_104[0x6A];
    u16 field_16E;
    u8 pad_170[0x6];
    u16 field_176;
    u16 selector_178;
    u16 field_17A;
    u32 field_17C;
    u8 pad_180[0x48];
    GuestPtr backref_1C8;
} SpawnedTaskInitObjectRouteObject;

typedef struct RouteBackrefOption {
    s32 count_00;
    u8 pad_04[0x14];
    u32 field_18;
    u32 field_1C;
    u32 field_20;
} RouteBackrefOption;

typedef struct RouteBackrefResource {
    u32 field_00;
    GuestPtr field_04;
} RouteBackrefResource;

typedef struct SpawnedTaskInitObjectRouteBackref {
    u8 pad_00[0x4];
    u32 field_04;
    u8 pad_08[0x8];
    GuestPtr option_10;
    u8 pad_14[0x8];
    GuestPtr resource_1C;
    u8 pad_20[0x18];
    GuestPtr task_38;
    s8 active_3C;
    u8 pad_3D[0x7];
    float x_44;
    float y_48;
    float z_4C;
    float field_50;
    float field_54;
    float field_58;
    float field_5C;
    float field_60;
    float field_64;
} SpawnedTaskInitObjectRouteBackref;

typedef struct RouteTaskSpawnWithObjectRouteTask RouteTaskSpawnWithObjectRouteTask;

typedef struct RouteTaskSpawnWithObjectRouteBackref RouteTaskSpawnWithObjectRouteBackref;

typedef struct FieldRecordSpawnObjectRouteObject {
    u8 pad_000[0x1CC];
    GuestPtr owner_1CC;
} FieldRecordSpawnObjectRouteObject;

typedef struct FieldRecordSpawnObjectRouteTask {
    void *callback_00;
    u8 pad_04[0x20];
    FieldRecordSpawnObjectRouteObject *route_24;
} FieldRecordSpawnObjectRouteTask;

typedef struct FieldRecordSpawnObjectRouteRecord {
    u8 pad_00[4];
    u32 number_04;
    u8 pad_08[0x1C];
    s8 name_24[0x44];
} FieldRecordSpawnObjectRouteRecord;

typedef struct RouteOwner {
    u8 pad_00[4];
    GuestPtr records_04;
} RouteOwner;

typedef struct RouteScript {
    s8 name_00[0x10];
    void (*handler_10)(void);
} RouteScript;

typedef struct RouteBackrefTable RouteBackrefTable;

typedef struct FieldModeTeardownState {
    char pad_00[0x0C];
    GuestPtr field_0C;
    GuestPtr field_10;
} FieldModeTeardownState;

typedef struct FieldModeSetupState {
    s32 field_00;
    s32 route_id_04;
    s8 route_letter_08;
    u8 pad_09[0xB];
} FieldModeSetupState;

typedef struct StageHandlerFindStage {
    s32 kind_00;
    s32 number_04;
    s8 variant_08;
    u8 pad_09[0xB];
} StageHandlerFindStage;

typedef struct StageHandlerFindFlags {
    u8 pad_00[0xC8];
    u32 flags_C8;
} StageHandlerFindFlags;

typedef struct StageHandlerFindOptions {
    u8 pad_00[6];
    u8 slot_06;
    u8 pad_07[0x11];
    s8 busy_18;
} StageHandlerFindOptions;

typedef struct QueryParams {
    s8 enabled;
    s8 include_primary;
    s8 include_secondary;
    s8 separator;
    s8 terminator;
} QueryParams;

typedef struct RuntimeWork {
    s32 type;
    s32 count;
    u8 result;
    u8 pad_09[3];
    GuestPtr primary_resource;
    GuestPtr secondary_resource;
} RuntimeWork;

typedef struct RouteCompanion {
    u8 pad_00[0x2A];
    u16 route_id;
} RouteCompanion;

typedef struct GlobalFlags {
    u8 pad_00[0x88];
    s32 flags;
    u8 pad_8C[0xCCC];
} GlobalFlags;

_Static_assert(__builtin_offsetof(RouteTask, state_19) == 0x19, "task state stays at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(RouteTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(RouteCleanupTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(RouteBackref, task_38) == 0x38, "record task slot is retail +0x38");
_Static_assert(__builtin_offsetof(RouteBackref, active_3C) == 0x3C, "record active byte is retail +0x3C");
_Static_assert(__builtin_offsetof(MapDrawModHandlerRouteTask, state_19) == 0x19, "task state stays at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(MapDrawModHandlerRouteTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(FieldRouteDefaultHandlerRouteTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(FieldRouteDefaultHandlerRouteObject, path_E8) == 0x0E8, "actor path slot is retail +0xE8");
_Static_assert(__builtin_offsetof(FieldRouteDefaultHandlerRouteObject, frame_18C) == 0x18C, "actor frame is retail +0x18C");
_Static_assert(__builtin_offsetof(FieldRouteDefaultHandlerRouteObject, resource_1BC) == 0x1BC, "actor descriptor slot is retail +0x1BC");
_Static_assert(__builtin_offsetof(FieldRouteDefaultHandlerRouteObject, name_block_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(FieldRouteDefaultHandlerRouteObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SpawnedTaskInitObjectRouteTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(SpawnedTaskInitObjectRouteObject, field_004) == 0x004, "actor +0x04 keeps its retail offset");
_Static_assert(__builtin_offsetof(SpawnedTaskInitObjectRouteObject, field_02C) == 0x02C, "actor +0x2C keeps its retail offset");
_Static_assert(__builtin_offsetof(SpawnedTaskInitObjectRouteObject, field_0E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(SpawnedTaskInitObjectRouteObject, field_0E8) == 0x0E8, "actor motion slot is retail +0xE8");
_Static_assert(__builtin_offsetof(SpawnedTaskInitObjectRouteObject, field_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(SpawnedTaskInitObjectRouteObject, field_17C) == 0x17C, "actor +0x17C keeps its retail offset");
_Static_assert(__builtin_offsetof(SpawnedTaskInitObjectRouteObject, backref_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(SpawnedTaskInitObjectRouteObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(SpawnedTaskInitObjectRouteBackref) == 0x68, "field records are 0x68 bytes");
_Static_assert(sizeof(FieldRecordSpawnObjectRouteRecord) == 0x68, "field records are 0x68 bytes");
_Static_assert(__builtin_offsetof(FieldRecordSpawnObjectRouteObject, owner_1CC) == 0x1CC, "actor owner slot is retail +0x1CC");
_Static_assert(sizeof(FieldRecordSpawnObjectRouteObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(FieldRecordSpawnObjectRouteTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(sizeof(FieldModeTeardownState) == 0x14, "the stage state keeps its retail 0x14 bytes");
_Static_assert(sizeof(RuntimeWork) == 0x14, "the stage state keeps its retail 0x14 bytes");

extern char party_member_join_message[];
extern char party_member_leave_message[];
extern char default_stage_name[];
extern char warp_request_by_name_message[];
extern char field_stage_path_format[];
extern const char stage_handler_find_format1[];
extern char named_file_none_name[];
extern char path_follower_record_name[];
extern const char stage_handler_find_format2[];
extern const char field_sound_bank_path[];
extern RouteScript lbl_802E2888[];
extern u8 battle_sound_bank_by_event[];
extern RouteLookup route_names[];
extern char warp_name[];
extern char field_draw_context[];
extern u32 floor_mesh_id_pair[];
extern u8 lbl_8030A3D4[];
extern u8 stage_file_path[];
extern u8 field_stage_path[];
extern s32 saved_pose_values[];
extern f32 saved_pose_coords[];
extern char field_persistent_state[];
extern StageHandlerFindOptions script_byte_variables;
extern u32 event_flag_bits[];
extern RouteInput pad_button_hold_frames[];
extern RouteWarpMenuState party_route;
extern s32 marker_label_shown;
extern void *field_queued_sprite_group_count;
extern void *field_queued_sprite_groups;
extern void *field_queued_menu_node_count;
extern void *field_queued_menu_nodes;
extern s32 encounter_rumble_pad;
extern int encounter_start_kind;
extern s32 field_leave_to_title;
extern void *field_message_window_task;
extern void *player_model_file_request;
extern void *stage_file_request;
extern s32 field_after_ship_battle;
extern s32 ship_route_warp_pending;
extern s32 debug_battle_mode;
extern s32 player_ship_placed;
extern u32 forced_battle_event;
extern s32 forced_battle_transition;
extern s32 field_menu_allowed;
extern s32 player_control_locked;
extern s32 encounter_gate;
extern void* player_actor;
extern u16 field_file_request_id;
extern s32 player_footprint_points;
extern void *manship_records;
extern char *field_directory;
extern s32 default_warp_reset_request;
extern s32 field_left_for_stage;
extern u16 player_resume_route_id;
extern s32 player_resume_heading;
extern f32 player_resume_z;
extern f32 player_resume_y;
extern float player_resume_x;
extern u32 deferred_callback_argument;
extern void* deferred_callback;
extern void *field_route_handler;
extern void *field_route_task;
extern s16 saved_pose_floors[2];
extern s32 saved_pose_valid[2];
extern u8 uv_manager[];
extern s32 active_pad_index;
extern void *task_layer7;
extern void *window_task_layer;
extern void *task_layer2;
extern s32 field_after_battle;
extern s32 field_stage_requested;
extern s32 reset_in_progress;
extern char field_directory_path[];

extern unsigned int OSGetTick(void);
extern void battle_ship_link_route_object(void);
extern u32 battle_issue_next_id(void);
extern void battle_reset_id_counter(void);
extern s32 battle_results_run_and_poll(void);
extern void battle_results_begin(void);
extern void camera_request_clear(void);
extern void encounter_transition_restart(void);
extern s32 encounter_transition_step_cleared(s32);
extern void encounter_transition_set_render_state(void);
extern s32 encounter_scheduler_step(void);
extern void encounter_files_release(void);
extern void encounter_files_load(void);
extern void route_task_release_models(FieldRouteDefaultHandlerRouteTask *task);
extern void object_textures_register(FieldRouteDefaultHandlerRouteObject* route);
extern void* field_record_model_textures(void** out, SpawnedTaskInitObjectRouteBackref* backref, s32 index);
extern s32 board_tiles_pending(void);
extern s32 world_cell_files_ready(void);
extern void world_cell_files_request(void);
extern void map_cell_clear_last_row(void);
extern s32 stage_is_open_sky(void);
extern void field_record_table_free(void);
extern void field_message_merge_pending(void);
extern void field_message_queue_allocate(s32 capacity);
extern int fade_layer_object_shown(struct FieldActor *object);
extern void fade_layer_set_target_id(int value);
extern void fade_layer_set_floats(float first, float second);
extern void fade_layer_set_colour(void *color);
extern void fade_layer_set_mode(int mode);
extern void fade_layer_set_active(int active);
extern void light_area_step(void);
extern void fade_layer_reset(void);
extern void minimap_toggle_on_start(void);
extern void minimap_clear_dirty_flags(void);
extern void field_owner_table_reset(void);
extern LookupNode* field_data_find_node(char *path);
extern void field_data_registry_drain(void);
extern void field_data_table_reset(void);
extern void field_data_release_path(char* path);
extern void field_data_teardown(void *block);
extern void *field_data_take_result(void *);
extern void* field_data_request(char* path, int value);
extern s16 warp_menu_entry_count(void);
extern void *message_window_create_task(void);
extern void player_stand_in_child_task(void);
extern void route_command_reset(void);
extern void stage_class_from_table(void);
extern void *player_model_request(s32 mode);
extern void debug_format_lines(s32 id, char *format, ...);
extern void field_quads_sort_and_draw(void);
extern void ship_route_transition_request_stored(void);
extern void ship_route_transition_release(void);
extern void ship_route_transition_task_create(void);
extern s32 ship_shared_object_finalise_when_ready(void);
extern void ship_route_warp_load(void);
extern void ship_crew_entry_register(SpawnedTaskInitObjectRouteTask* task);
extern void ship_battle_clock_step(void);
extern void ship_route_mode_select_and_update(void);
extern void ship_route_timeline_frame(void);
extern void ship_route_segment_end(void);
extern void ship_route_entries_register(void);
extern void ship_battle_scene_reset(void);
extern s32 ship_route_id_is_500_or_more(void);
extern void sfx_tasks_stop_all(void);
extern void positional_sfx_list_reset(void);
extern void sailing_panels_load_model_for_ship(void);
extern void field_menu_release_root_task(void);
extern void field_menu_create_opener_task(void);
extern void menu_node_draw_sprite_layers(void *entry);
extern void task_flag_finished_set(RouteTask* task);
extern RouteTaskSpawnWithObjectRouteTask* route_actor_task_spawn(void* allocator, void* kind);
extern void frame_callbacks_clear_and_hook(void);
extern void clip_planes_set(f32 x, f32 y);
extern void draw_context_reapply_full(void);
extern void draw_context_pop(int destination);
extern void draw_context_push(void *source);
extern void draw_context_init_mode1(void *record);
extern void field_teardown_hook_stub(void);
extern void fade_request_step_flag(void);
extern void fade_restart_with_idle_dimmer(void);
extern void file_path_join_or_split(char* path, char* parent, char* basename);
extern s32 file_exists_on_disc(char *text);
extern void sprite_group_draw_quads_state_default(FieldQueuedSpriteGroups *effect, s32 a, s32 b, s32 c, f32 scale, f32 x, f32 y, f32 offset);
extern void sprite_group_draw_quads_state2_default(FieldQueuedSpriteGroups *effect, s32 a, s32 b, s32 c, f32 scale, f32 x, f32 y, f32 offset);
extern void sprite_group_emit_menu_fourth(FieldQueuedSpriteGroups *effect, s32 a, s32 b, f32 scale, f32 x, f32 y, f32 offset);
extern s32 rumble_stop_and_clear(s32);
extern s32 rumble_apply_packet(s32, s8 *);
extern s32 rumble_channel_available(s32 value);
extern void scene_light_give_all(void);
extern void scene_light_set_defaults(void);
extern void model_load_end_background_tasks(void);
extern void model_load_reset_task_table(void);
extern void debug_print_compiled_out(const char *format, ...);
extern void main_mode_enter(s32 index);
extern void texture_slot_manager_destroy(void *manager);
extern void texture_slot_manager_create(void *manager, s32 count);
extern void arena_free_list0(void* resource);
extern void arena_free_list0_clone(void *value);
extern void* arena_find_or_allocate_stage_block(u32 route_id, u32 route_letter, u32 entry_id, u32 size);
extern void *arena_allocate_tracked(s32 size);
extern void arena_free_all_list1(void);
extern void arena_free_all_list0(void);
extern void text_queue_at_position(s32 x, s32 y, char *text);
extern void text_reset_display_state(void);
extern void route_object_draw_plain_wrapped(FieldRouteDefaultHandlerRouteObject* route);
extern void route_object_draw_deferred_state(FieldActor* route);
extern void route_object_draw_deferred_fog(FieldActor* route);
extern void actor_draw_init_float_records(void);
extern void motion_drive_targets_from_path(RoutePath* path, Vec3f* current, f32 frame, Vec3f* next);
extern void party_refresh_summary(void);
extern void party_member_rebuild_growth(s32 index);
extern s32 party_remove_member_with_equipment(s32 index);
extern s32 party_remove_member(s32 index);
extern void party_add_member(s32 index);
extern void party_add_member_with_defaults(s32 index);
extern void field_script_load(void *path);
extern void actor_pose_cache_clear(void);
extern void field_script_scene_teardown(void);
extern void field_script_runtime_init(void);
extern void script_set_variable15(s32 route_slot);
extern void field_script_runtime_tick(void);
extern void field_script_runtime_reset(void);
extern void sound_track_wait_loads(void);
extern void music_resume_set_aside(void);
extern void music_pause_set_aside(void);
extern void sound_request_stop_by_id(s32 mode);
extern void sound_slots_stop_copy(void);
extern void audio_manager_stream_shutdown(void);
extern void sound_effect_play(s32 priority, s32 index_wide, s32 variant_wide);
extern void music_queue_request(s32, s32, s32);
extern void sound_track_release_until(s32);
extern void sound_bank_load_and_wait(char *text);
extern void collision_list_update_world(RouteResource* resource);
extern void collision_list_unlink(void* resource);
extern void collision_list_build_attach(SpawnedTaskInitObjectRouteBackref* backref, SpawnedTaskInitObjectRouteObject* route);
extern void collision_pools_release(void);
extern void collision_pool_table_reset(void);
extern void task_release(void *object);
extern void task_reset_scheduler(void);
extern void task_run_scheduler_pass(void);
extern void task_set_index_limit(u32 index_limit);
extern void capture_copy_frame(void);
extern void capture_reload_texture(void);
extern void capture_find_or_setup_texture(s32 create_if_missing);
extern void texture_cache_release_list(void* field, int force);
extern void texture_cache_register_list(void* field);
extern void texture_cache_release_all_but_capture(void);
extern void camera_start_transition(void);
extern void camera_reset_module(void);
extern void chunk_draw_empty_teardown(void);
extern void fn_80250850(void);
extern int fn_8025CB24(void *destination, const char *format, ...);
extern void game_srand(s32 value);
extern int fn_8025EF88(char* lhs, char* rhs);
extern void fn_8025F0B0(char* dst, char* src);
extern char* fn_8025F120(char* dst, const char* src);
extern s32 fn_8025F2B4(s8 *text, s8 **end, s32 base);
extern void debug_text_set_glyph_size(s32 value);
extern void *memcpy(void *destination, const void *source, u32 size);
extern void skies_capture_frame_kept(void);

void field_queued_sprites_draw(void);
void field_sprite_group_queue(const void *source, s32 value, f32 first, f32 second, f32 third);
void field_menu_node_queue(const void *source);
s32 rumble_active_controller(void);
s32 deferred_callback_register(void* callback, u32 argument);
void deferred_callback_run(void);
void party_member_leave_with_equipment(s32 index);
void party_member_leave(s32 index);
void party_member_join(s32 index);
void route_transition_request(u32 unused);
void saved_pose_apply(u8 *unused);
void warp_save_player_pose(void);
void field_mode_request_leave_flagged(void);
void warp_request_default_stage(u8* unused);
s32 route_warp_menu(void);
void warp_entry_ids_set(u32 value, u32 next_value);
void warp_head_parse_buffer(WarpHeadParseBufferRouteWarpMenuState* state);
void warp_request_stage(char* route_name);
void warp_request_by_name(const char* route_name);
void warp_request_stage_unparsed(char* route_name);
s32 named_file_take_if_loaded(char *path);
void field_data_unload_base_name(char* path);
void* named_file_request(char* route);
void warp_head_name_parse(WarpHeadNameParseRecord *record, s8 *cursor);
void* field_record_find_key(FieldRecordFindKeyTable* table, u32 key);
void* field_record_find_id(FieldRecordFindKeyTable* table, u32 key);
void* stage_block_find_or_allocate(u32 entry_id, u32 size);
int route_object_shown(FieldActor *object);
void route_object_fade_set_floats(float first, float second);
void route_object_fade_set_colour(void *color);
void route_object_fade_set_mode(int mode_wide);
void route_object_fade_set_active(int active_wide);
void plain_route_object_task(RouteTask* task);
void map_draw_mod_handler(MapDrawModHandlerRouteTask* task);
void field_route_default_handler(FieldRouteDefaultHandlerRouteTask* task);
void stage_default_handler(StageDefaultHandlerRouteTask* task);
void route_task_release(RouteTaskReleaseRouteTask* task);
SpawnedTaskInitObjectRouteTask* spawned_task_init_object(SpawnedTaskInitObjectRouteTask* task, int selector_wide, SpawnedTaskInitObjectRouteBackref* backref);
RouteTaskSpawnWithObjectRouteTask* route_task_spawn_with_object(void* allocator, void* kind, int selector_wide, RouteTaskSpawnWithObjectRouteBackref* backref);
FieldRecordSpawnObjectRouteTask *field_record_spawn_object(FieldRecordSpawnObjectRouteTask *task, void *allocator, s32 selector, RouteOwner *owner);
RouteTaskSpawnWithObjectRouteTask* route_script_spawn_into(RouteTaskSpawnWithObjectRouteTask* task, s32 selector, RouteBackrefTable* table);
RouteTaskSpawnWithObjectRouteTask* route_script_spawn_new(void* allocator, s32 selector, RouteBackrefTable* table);
int sound_bank_mode_get(void);
s32 field_pick_battle_bank(void);
void field_mode_teardown(void);
void field_mode_setup(void);
void field_mode_init(void);
void field_mode_leave(void);
s32 stage_handler_find(void);
void field_mode_machine(void);

/* --- 0x800FF218: draw the frame's queued field sprites --- */

/*
 * field_queued_sprites_draw: draw the frame's queued field sprites.
 *
 * Game: unless the field is paused (reset_in_progress): sorts and draws the field quads, then draws the
 *   queued menu nodes (field_queued_menu_nodes) and the queued sprite groups (field_queued_sprite_groups) by their kind,
 *   and empties both queues.
 * In: none.
 * Out: none.
 * Side effects: draws; clears the two counts.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void field_queued_sprites_draw(void)
{
    s32 i;
    char *entry;
    FieldQueuedSpriteGroups *effect;

    if (reset_in_progress != 0) {
        return;
    }
    field_quads_sort_and_draw();
    if ((*(char * *)&field_queued_menu_nodes) == 0 || (*(FieldQueuedSpriteGroups * *)&field_queued_sprite_groups) == 0) {
        return;
    }
    entry = (*(char * *)&field_queued_menu_nodes);
    for (i = 0; i < (*(s32 *)&field_queued_menu_node_count); entry += 0xC0, i++) {
        menu_node_draw_sprite_layers(entry);
    }
    effect = (*(FieldQueuedSpriteGroups * *)&field_queued_sprite_groups);
    for (i = 0; i < (*(s32 *)&field_queued_sprite_group_count); effect++, i++) {
        if (effect->kind == 0) {
            sprite_group_draw_quads_state2_default(effect, 0, 0, 1, effect->scale, 0.0f, 1.0f, effect->offset);
        } else if (effect->kind == 1) {
            sprite_group_draw_quads_state_default(effect, 0, 0, 1, effect->scale, 0.0f, effect->rate, effect->offset);
        } else {
            sprite_group_emit_menu_fourth(effect, 0, 1, effect->scale, 0.0f, 1.0f, effect->offset);
        }
    }
    (*(s32 *)&field_queued_menu_node_count) = 0;
    (*(s32 *)&field_queued_sprite_group_count) = 0;
}

/* --- 0x800FF348: queue a sprite group for the end of the frame --- */

/*
 * field_sprite_group_queue: queue a sprite group for the end of the frame.
 *
 * Game: copies the 0x1C-byte group and its depth, two floats and kind into the queue
 *   field_queued_sprites_draw empties.
 * In: group, kind, three floats.
 * Out: none.
 * Side effects: appends to the queue (no bound check).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void field_sprite_group_queue(const void *source, s32 value,
                 f32 first, f32 second, f32 third)
{
    FieldSpriteGroupQueueEntry *entry;

    if (reset_in_progress == 0 && (*(FieldSpriteGroupQueueEntry * *)&field_queued_sprite_groups) != 0) {
        entry = &(*(FieldSpriteGroupQueueEntry * *)&field_queued_sprite_groups)[(*(s32 *)&field_queued_sprite_group_count)];
        memcpy(entry, source, 0x1C);
        entry->first = first;
        entry->second = second;
        entry->third = third;
        entry->value = value;
        (*(s32 *)&field_queued_sprite_group_count)++;
    }
}

/* --- 0x800FF3EC: queue a menu node for the end of the frame --- */

/*
 * field_menu_node_queue: queue a menu node for the end of the frame.
 *
 * Game: copies the 0xC0-byte node into the queue field_queued_sprites_draw empties.
 * In: the node.
 * Out: none.
 * Side effects: appends to the queue (no bound check).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void field_menu_node_queue(const void *source) {
    if ((*(unsigned char * *)&field_queued_menu_nodes) != 0) {
        memcpy((*(unsigned char * *)&field_queued_menu_nodes) + (*(s32 *)&field_queued_menu_node_count) * 0xC0, source, 0xC0);
        (*(s32 *)&field_queued_menu_node_count)++;
    }
}

/* --- 0x800FF438: controller to rumble, if rumble is on --- */

/* Returns the active controller index when flag 0x10 is set and
   rumble_channel_available reports 1 (only index 0 qualifies), else -1. */
/*
 * rumble_active_controller: controller to rumble, if rumble is on.
 *
 * Game: the active controller when option bit 0x10 (event_flag_bits +0x88) is set and its rumble
 *   channel is available.
 * In: none.
 * Out: the controller index, or -1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 rumble_active_controller(void) {
    s32 result = -1;

    if ((*(u32 *)(((char *)&event_flag_bits) + 0x88) & 0x10) != 0) {
        if (rumble_channel_available(active_pad_index) == 1) {
            result = active_pad_index;
        }
    }

    return result;
}

/* --- 0x800FF48C: registers a one-shot deferred callback and its argument when the slot is empty (returns 1) --- */

/* Registers a one-shot deferred callback and its argument when the slot is
   empty (returns 1); returns 0 if one is already pending. */
s32 deferred_callback_register(void* callback, u32 argument) {
    s32 result = 0;

    if (deferred_callback == 0) {
        deferred_callback = callback;
        result = 1;
        deferred_callback_argument = argument;
    }

    return result;
}

/* --- 0x800FF4B0: run the deferred callback once --- */

/* Runs and clears the deferred callback registered by deferred_callback_register; main
   calls it while mode main_mode is 6. */
/*
 * deferred_callback_run: run the deferred callback once.
 *
 * Game: calls deferred_callback with deferred_callback_argument and clears it.
 * In: none.
 * Out: none.
 * Side effects: runs the callback.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void deferred_callback_run(void) {
    if ((*(void (**)(u32))&deferred_callback) != 0) {
        (*(void (**)(u32))&deferred_callback)(deferred_callback_argument);
        (*(void (**)(u32))&deferred_callback) = 0;
    }
}

/* --- 0x800FF4EC: take a character out of the party, equipment and all --- */

/*
 * party_member_leave_with_equipment: take a character out of the party, equipment and all.
 *
 * Game: when the "in the party" flag (0x408 + member) is set: party_remove_member_with_equipment,
 *   clears that flag and sets the "has been in the party" flag (0x402 + member).
 * In: member 0 to 5.
 * Out: none.
 * Side effects: writes the party and the flags.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void party_member_leave_with_equipment(s32 index)
{
    u32 joined_word;
    int joined_bit;
    u32 slot;
    s32 flag;

    if (index < 0 || index >= 6) {
        debug_print_compiled_out(party_member_join_message);
    }
    slot = index + 0x408;
    joined_word = slot >> 5;
    joined_bit = 1 << (slot & 0x1F);
    flag = event_flag_bits[joined_word] & joined_bit;
    flag = flag != 0;
    if (flag) {
        if (party_remove_member_with_equipment(index) == 0) {
            debug_print_compiled_out(party_member_leave_message);
        }
        event_flag_bits[joined_word] &= ~joined_bit;
        slot = index + 0x402;
        event_flag_bits[slot >> 5] |= 1 << (slot & 0x1F);
    }
}

/* --- 0x800FF5D0: take a character out of the party --- */

/*
 * party_member_leave: take a character out of the party.
 *
 * Game: when the "in the party" flag (0x408 + member) is set: party_remove_member, clears that
 *   flag and sets the "has been in the party" flag (0x402 + member).
 * In: member 0 to 5.
 * Out: none.
 * Side effects: writes the party and the flags.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void party_member_leave(s32 index)
{
    u32 joined_word;
    int joined_bit;
    u32 slot;
    s32 flag;

    if (index < 0 || index >= 6) {
        debug_print_compiled_out(party_member_join_message);
    }
    slot = index + 0x408;
    joined_word = slot >> 5;
    joined_bit = 1 << (slot & 0x1F);
    flag = event_flag_bits[joined_word] & joined_bit;
    flag = flag != 0;
    if (flag) {
        if (party_remove_member(index) == 0) {
            debug_print_compiled_out(party_member_leave_message);
        }
        event_flag_bits[joined_word] &= ~joined_bit;
        slot = index + 0x402;
        event_flag_bits[slot >> 5] |= 1 << (slot & 0x1F);
    }
}

/* --- 0x800FF6B4: put a character in the party --- */

/*
 * party_member_join: put a character in the party.
 *
 * Game: unless already in: a character who has never been in the party (flag 0x402 + member clear)
 *   joins with default stats and equipment (party_add_member_with_defaults), one who has returns
 *   as they left (party_add_member); sets both flags.
 * In: member 0 to 5.
 * Out: none.
 * Side effects: writes the party and the flags.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void party_member_join(s32 index)
{
    u32 seen_bit;
    u32 joined_word;
    u32 seen_word;
    u32 joined_bit;
    s32 flag;
    u32 slot;

    if (index < 0 || index >= 6) {
        debug_print_compiled_out(party_member_join_message);
    }
    slot = index + 0x408;
    joined_word = slot >> 5;
    joined_bit = 1 << (slot & 0x1F);
    flag = (event_flag_bits[joined_word] & joined_bit) != 0;
    if (!flag) {
        slot = index + 0x402;
        seen_word = slot >> 5;
        seen_bit = 1 << (slot & 0x1F);
        flag = (event_flag_bits[seen_word] & seen_bit) != 0;
        if (!flag) {
            party_add_member_with_defaults(index);
        } else {
            party_add_member(index);
        }
        event_flag_bits[joined_word] |= joined_bit;
        event_flag_bits[seen_word] |= seen_bit;
    }
}

/* --- 0x800FF780: ask for the route transition --- */

/*
 * route_transition_request: ask for the route transition.
 *
 * Game: calls ship_route_transition_request_stored; the argument is not used.
 * In: unused.
 * Out: none.
 * Side effects: as ship_route_transition_request_stored.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void route_transition_request(u32 unused) {
    (void)unused;
    ship_route_transition_request_stored();
}

/* --- 0x800FF7A0: apply the saved pose (script command 0x9C) --- */

void saved_pose_apply(u8 *unused)
{
    (void)unused;
    if ((*(RouteWarpState * *)&player_actor) == 0) {
        return;
    }

    if (player_footprint_points == 1) {
        goto alternate;
    }
    if (saved_pose_valid[0] != 1) {
        goto alternate;
    }

    {
        (*(RouteWarpState * *)&player_actor)->coords_38[0] = *(f32 *)((u8 *)saved_pose_coords + 0x00);
        (*(RouteWarpState * *)&player_actor)->coords_38[1] = *(f32 *)((u8 *)saved_pose_coords + 0x04);
        (*(RouteWarpState * *)&player_actor)->coords_38[2] = *(f32 *)((u8 *)saved_pose_coords + 0x08);
        (*(RouteWarpState * *)&player_actor)->values_44[0] = saved_pose_values[0];
        (*(RouteWarpState * *)&player_actor)->values_44[1] = saved_pose_values[1];
        (*(RouteWarpState * *)&player_actor)->values_44[2] = saved_pose_values[2];
        ((RouteWarpSubState *)skies_host_address((*(RouteWarpState * *)&player_actor)->sub_1B8))->value_2A = saved_pose_floors[0];
        ((RouteWarpSubState *)skies_host_address((*(RouteWarpState * *)&player_actor)->sub_1B8))->value_28 = (unsigned short)-1;
        ((RouteWarpSubState *)skies_host_address((*(RouteWarpState * *)&player_actor)->sub_1B8))->value_2E = (s16)-1;
        ((RouteWarpSubState *)skies_host_address((*(RouteWarpState * *)&player_actor)->sub_1B8))->value_2C = (s16)-1;
    }
    return;

alternate:
    if (saved_pose_valid[1] != 1) {
        return;
    }
    {
        (*(RouteWarpState * *)&player_actor)->coords_38[0] = saved_pose_coords[3];
        (*(RouteWarpState * *)&player_actor)->coords_38[1] = saved_pose_coords[4];
        (*(RouteWarpState * *)&player_actor)->coords_38[2] = saved_pose_coords[5];
        (*(RouteWarpState * *)&player_actor)->values_44[0] = saved_pose_values[3];
        (*(RouteWarpState * *)&player_actor)->values_44[1] = saved_pose_values[4];
        (*(RouteWarpState * *)&player_actor)->values_44[2] = saved_pose_values[5];
        ((RouteWarpSubState *)skies_host_address((*(RouteWarpState * *)&player_actor)->sub_1B8))->value_2A = saved_pose_floors[1];
        ((RouteWarpSubState *)skies_host_address((*(RouteWarpState * *)&player_actor)->sub_1B8))->value_28 = (unsigned short)-1;
        ((RouteWarpSubState *)skies_host_address((*(RouteWarpState * *)&player_actor)->sub_1B8))->value_2E = (s16)-1;
        ((RouteWarpSubState *)skies_host_address((*(RouteWarpState * *)&player_actor)->sub_1B8))->value_2C = (s16)-1;
    }
}

/* --- 0x800FF908: remember where the player stands before a warp --- */

/*
 * warp_save_player_pose: remember where the player stands before a warp.
 *
 * Game: stores the player's position, rotation and floor id in the first set of saved_pose_coords,
 *   saved_pose_values and saved_pose_floors, or in the second when player_footprint_points is 1, and marks the set
 *   valid (saved_pose_valid).
 * In: none.
 * Out: none.
 * Side effects: writes the saved pose.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void warp_save_player_pose(void) {
    RouteWarpState *state = (*(RouteWarpState * *)&player_actor);

    if (state == 0) {
        return;
    }

    if (player_footprint_points != 1) {
        saved_pose_valid[0] = 1;
        saved_pose_coords[0] = state->coords_38[0];
        saved_pose_coords[1] = state->coords_38[1];
        saved_pose_coords[2] = state->coords_38[2];
        saved_pose_values[0] = state->values_44[0];
        saved_pose_values[1] = state->values_44[1];
        saved_pose_values[2] = state->values_44[2];
        if (state->sub_1B8 != 0) {
            saved_pose_floors[0] = ((WarpSavePlayerPoseRouteWarpSubState *)skies_host_address(state->sub_1B8))->value_2A;
        } else {
            saved_pose_floors[0] = -1;
        }
    } else {
        saved_pose_valid[1] = 1;
        saved_pose_coords[3] = state->coords_38[0];
        saved_pose_coords[4] = state->coords_38[1];
        saved_pose_coords[5] = state->coords_38[2];
        saved_pose_values[3] = state->values_44[0];
        saved_pose_values[4] = state->values_44[1];
        saved_pose_values[5] = state->values_44[2];
        if (state->sub_1B8 != 0) {
            saved_pose_floors[1] = ((WarpSavePlayerPoseRouteWarpSubState *)skies_host_address(state->sub_1B8))->value_2A;
        } else {
            saved_pose_floors[1] = -1;
        }
    }
}

/* --- 0x800FF9FC: ask the field mode to leave, flagged --- */

/*
 * field_mode_request_leave_flagged: ask the field mode to leave, flagged.
 *
 * Game: sets the field mode state (main_mode_states +0x18) to 0xF and field_leave_to_title to 1.
 * In: none.
 * Out: none.
 * Side effects: writes both.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void field_mode_request_leave_flagged(void) {
    main_mode_states[MAIN_MODE_FIELD] = 0xF;
    field_leave_to_title = 1;
}

/* --- 0x800FFA18: warp to the default stage --- */

/*
 * warp_request_default_stage: warp to the default stage.
 *
 * Game: copies the fixed stage name (default_stage_name) into the warp name buffer, saves the player's
 *   pose, stores the leaving stage in script variable 15 (stage number * 10 + letter) and sets
 *   the field mode state to 0xF, parsing the name unless paused or flagged.
 * In: unused.
 * Out: none.
 * Side effects: writes the warp state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void warp_request_default_stage(u8* unused) {
    s8 route_slot;
    s32 mode;

    default_warp_reset_request = 1;
    if (default_stage_name == 0) {
        debug_print_compiled_out(warp_request_by_name_message, default_stage_name);
    }

    fn_8025F120(warp_name, default_stage_name);
    warp_save_player_pose();

    if (player_footprint_points == 1 && party_route.route_id_04 == 0x63) {
        route_slot = 0;
    } else {
        route_slot = (s8)(party_route.route_letter_08 - 0x61);
    }

    script_set_variable15((s32)route_slot + (party_route.route_id_04 * 10));

    mode = reset_in_progress;
    player_resume_x = 3.4028235e38f;
    main_mode_states[MAIN_MODE_FIELD] = 0xF;
    field_stage_requested = 1;

    if (mode != 1 && field_leave_to_title != 1) {
        warp_head_name_parse(&party_route, warp_name);
    }

    main_mode_states[MAIN_MODE_FIELD] = 0xF;
}

/* --- 0x800FFB24: the route-warp menu --- */

/*
 * Departure from the decomp: the field
 * directory field_directory is passed to fn_8025CB24's %s as the char * it is
 * (config/retail_data.json lays it out as a host pointer), where the decomp passed
 * 4 bytes as an s32. The route name table route_names keeps its retail layout, so
 * an entry's name (+0x04) is a guest address (guest.h), read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * On the confirm button, formats the route's two file names in the field directory;
 * when both exist it sets up the three status bits and channel records if none of
 * the six route flags is set, requests transition 2 and returns 1, else requests
 * transition 3. Otherwise steps the route number and letter by the pad and its
 * repeat counters, wraps them, prints the route and its name (route_names, or the
 * fallback text) and returns 0.
 */

static inline u8 get_bit_flags(u32 bit)
{
    return (event_flag_bits[bit >> 5] & (1U << (bit & 31))) != 0;
}

s32 route_warp_menu(void) {
    char text[0x40];
    s32 i;
    s32 found;
    s32 bit_index;
    s32 active_count;
    s16 lookup_count;
    s32 route_letter;
    s32 route_id;
    s32 lookup_index;
    u32 bit;
    u32 bit_flags;
    PadRecord *controller;
    RouteLookup *lookup;
    RouteLookup *match;
    char *messages = party_member_join_message;
    ChannelResetLoop reset;

    controller = pad_record_table[active_pad_index];
    if ((controller->pressed & 0x1000) != 0) {
        fn_8025CB24(text, messages + 0x5C, field_directory,
                    (*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_id_04, *(s8 *)&(*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_letter_08);
        if (file_exists_on_disc(text) != 1) {
            found = 0;
        } else {
            fn_8025CB24(text, messages + 0x6C, field_directory,
                        (*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_id_04, *(s8 *)&(*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_letter_08);
            if (file_exists_on_disc(text) != 1) {
                found = 0;
            } else {
                found = 1;
            }
        }

        if (found == 1) {
            if ((*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_id_04 >= 500 && (*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_id_04 < 600) {
                sound_bank_load_and_wait(messages + 0x7C);
            }

            active_count = 0;
            for (bit_index = 0; bit_index < 6; bit_index++) {
                bit = (u32)(bit_index + 0x408);
                bit_flags = get_bit_flags(bit);
                if ((bit_flags & 1U) != 0) {
                    active_count++;
                }
            }

            if (active_count == 0) {
                if (((event_flag_bits[0x20] >> 8) & 1) == 0) {
                    if ((event_flag_bits[0x20] & 4) == 0) {
                        party_add_member_with_defaults(0);
                    } else {
                        party_add_member(0);
                    }
                    event_flag_bits[0x20] |= 0x100;
                    event_flag_bits[0x20] |= 4;
                }
                if (((event_flag_bits[0x20] >> 9) & 1) == 0) {
                    if ((event_flag_bits[0x20] & 8) == 0) {
                        party_add_member_with_defaults(1);
                    } else {
                        party_add_member(1);
                    }
                    event_flag_bits[0x20] |= 0x200;
                    event_flag_bits[0x20] |= 8;
                }
                if (((event_flag_bits[0x20] >> 10) & 1) == 0) {
                    if ((event_flag_bits[0x20] & 0x10) == 0) {
                        party_add_member_with_defaults(2);
                    } else {
                        party_add_member(2);
                    }
                    event_flag_bits[0x20] |= 0x400;
                    event_flag_bits[0x20] |= 0x10;
                }

                reset.record = ((CharacterRecord *)&game_progress);
                for (reset.channel = 0; reset.channel < 3; reset.channel++) {
                    reset.record->exp = 500;
                    party_member_rebuild_growth(reset.channel);
                    reset.record++;
                }
                party_refresh_summary();
            }

            player_ship_placed = 1;
            sound_effect_play(0xE, 1, 2);
            return 1;
        }

        sound_effect_play(0xE, 1, 3);
    }

    (*(RouteWarpMenuRouteWarpMenuState *)&party_route).previous_route_id_00 = (*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_id_04;
    controller = pad_record_table[active_pad_index];
    if ((controller->pressed & 0x200) != 0) {
        (*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_id_04 = 0;
        (*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_letter_08 = 'a';
    }

    if ((controller->pressed & 0x40) != 0 ||
        pad_button_hold_frames[active_pad_index].route_page_up_06 > 10) {
        (*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_id_04 += 100;
    }
    if ((controller->pressed & 0x20) != 0 ||
        pad_button_hold_frames[active_pad_index].route_page_down_05 > 10) {
        (*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_id_04 -= 100;
    }
    if (pad_button_hold_frames[active_pad_index].route_up_03 > 25) {
        (*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_id_04 += 5;
    } else if ((controller->pressed & 8) != 0 ||
               pad_button_hold_frames[active_pad_index].route_up_03 > 10) {
        (*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_id_04++;
    }
    if (pad_button_hold_frames[active_pad_index].route_down_02 > 25) {
        (*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_id_04 -= 5;
    } else if ((controller->pressed & 4) != 0 ||
               pad_button_hold_frames[active_pad_index].route_down_02 > 10) {
        (*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_id_04--;
    }

    if ((*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_id_04 < 0) {
        (*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_id_04 += 600;
    } else if ((*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_id_04 > 599) {
        (*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_id_04 -= 599;
    }

    if ((s8)(*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_letter_08 < 'a' ||
        (s8)(*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_letter_08 > 'z') {
        (*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_letter_08 = 'a';
    }

    found = (s8)((*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_letter_08 - 'a');
    if (pad_button_hold_frames[active_pad_index].letter_up_01 > 25) {
        found += 5;
    } else if ((controller->pressed & 2) != 0 ||
               pad_button_hold_frames[active_pad_index].letter_up_01 > 10) {
        found++;
    }
    if (pad_button_hold_frames[active_pad_index].letter_down_00 > 25) {
        found -= 5;
    } else if ((controller->pressed & 1) != 0 ||
               pad_button_hold_frames[active_pad_index].letter_down_00 > 10) {
        found--;
    }

    if ((s8)found < 0) {
        found = (s8)(found + 26);
    } else if ((s8)found > 25) {
        found = (s8)(found - 26);
    }
    (*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_letter_08 = (u8)(found + 'a');
    (*(RouteWarpMenuRouteWarpMenuState *)&party_route).previous_route_id_00 = (*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_id_04;

    debug_text_set_glyph_size(0x10);
    debug_format_lines(0xA000A, messages + 0x90, (*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_id_04,
                *(s8 *)&(*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_letter_08);

    found = 0;
    lookup_count = warp_menu_entry_count();
    route_letter = (s8)(*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_letter_08;
    route_id = (*(RouteWarpMenuRouteWarpMenuState *)&party_route).route_id_04;
    lookup = route_names;
    for (lookup_index = 0; (s16)lookup_index < lookup_count; lookup_index++) {
        match = &lookup[lookup_index];
        if (match->route_id_00 == route_id &&
            match->route_letter_02 == route_letter) {
            found = 1;
            break;
        }
    }

    if (found == 1) {
        text_queue_at_position(0xD8, 0x48, (char *)HOST(match->value_04));
    } else {
        text_queue_at_position(0xD8, 0x48, messages + 0xA4);
    }
    return 0;
}

/* --- 0x801000F0: sets the entry id pair floor_mesh_id_pair[0..1] --- */

/* Sets the entry id pair floor_mesh_id_pair[0..1]; 0x7FFFFFFF leaves a word
   unchanged. Word 0 is also passed on to fade_layer_set_target_id. */
void warp_entry_ids_set(u32 value, u32 next_value) {
    /* 0x7FFFFFFF = keep the current value. */
    if (value != 0x7FFFFFFF) {
        floor_mesh_id_pair[0] = value;
        fade_layer_set_target_id((u16)value);
    }

    if (next_value != 0x7FFFFFFF) {
        floor_mesh_id_pair[1] = next_value;
    }
}

/* --- 0x80100150: parse the warp name buffer --- */

/*
 * warp_head_parse_buffer: parse the warp name buffer.
 *
 * Game: calls warp_head_name_parse with warp_name.
 * In: the stage record.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void warp_head_parse_buffer(WarpHeadParseBufferRouteWarpMenuState* state) {
    warp_head_name_parse(state, warp_name);
}

/* --- 0x80100178: requests a warp to a named stage --- */

/* Requests a warp to a named stage: stores the name, snapshots the route,
   publishes route*10+letter, sets field exit state 15 and parses the warp
   name unless aborting. */
void warp_request_stage(char* route_name) {
    s8 route_slot;
    s32 mode;

    if (route_name == 0) {
        /* "Warp Name Is Illegal!! %s"; the logger is an empty stub. */
        debug_print_compiled_out(warp_request_by_name_message, route_name);
    }

    fn_8025F120(warp_name, route_name);
    warp_save_player_pose();

    /* Warp-menu route 99 always uses slot 0; else letter - 'a'. */
    if (player_footprint_points == 1 && party_route.route_id_04 == 0x63) {
        route_slot = 0;
    } else {
        route_slot = (s8)(party_route.route_letter_08 - 0x61);
    }

    script_set_variable15((s32)route_slot + (party_route.route_id_04 * 10));

    mode = reset_in_progress;
    /* FLT_MAX. */
    player_resume_x = 3.4028235e38f;
    /* Field runtime state 15: exit (field_mode_leave). */
    main_mode_states[MAIN_MODE_FIELD] = 0xF;
    field_stage_requested = 1;

    if (mode != 1 && field_leave_to_title != 1) {
        warp_head_name_parse(&party_route, warp_name);
    }
}

/* --- 0x80100270: warp to a named stage --- */

/*
 * warp_request_by_name: warp to a named stage.
 *
 * Game: copies the name into the warp name buffer and sets the field mode state to 0xF.
 * In: the name.
 * Out: none.
 * Side effects: writes the warp state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void warp_request_by_name(const char* route_name) {

    if (route_name == 0) {
        debug_print_compiled_out(warp_request_by_name_message, route_name);
    }

    fn_8025F120(warp_name, route_name);

    main_mode_states[MAIN_MODE_FIELD] = 0xF;
}

/* --- 0x801002D0: like warp_request_stage but without the early warp-name parse --- */

/* Like warp_request_stage but without the early warp-name parse: stores the name,
   snapshots the route, publishes the selection and sets exit state 15. */
void warp_request_stage_unparsed(char* route_name) {
    s8 route_slot;

    if (route_name == 0) {
        /* "Warp Name Is Illegal!! %s"; the logger is an empty stub. */
        debug_print_compiled_out(warp_request_by_name_message, route_name);
    }

    fn_8025F120(warp_name, route_name);
    warp_save_player_pose();

    if (player_footprint_points == 1 && party_route.route_id_04 == 0x63) {
        route_slot = 0;
    } else {
        route_slot = (s8)(party_route.route_letter_08 - 0x61);
    }

    script_set_variable15((s32)route_slot + (party_route.route_id_04 * 10));
    /* Field runtime state 15: exit (field_mode_leave). */
    main_mode_states[MAIN_MODE_FIELD] = 0xF;
}

/* --- 0x8010038C: whether a named field file has loaded --- */

/*
 * named_file_take_if_loaded: whether a named field file has loaded.
 *
 * Game: finds the file's node; when it has a block, collects a pending read result.
 * In: the path.
 * Out: 1 when loaded, else 0.
 * Side effects: may free the request.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 named_file_take_if_loaded(char *path) {
    LookupNode* parser;

    parser = field_data_find_node(path);
    if (parser == 0) {
        return 0;
    }

    if (parser->block_04 == 0) {
        return 0;
    }

    if (parser->pending_08 != 0) {
        field_data_take_result(parser->pending_08);
        parser->pending_08 = 0;
    }

    return 1;
}

/* --- 0x801003F4: unload a field data file by its path's base name --- */

/* Releases the lookup entry named by the base name of path (file_path_join_or_split
   splits it, field_data_release_path releases it). */
void field_data_unload_base_name(char* path) {
    char basename[0x28];

    file_path_join_or_split(path, 0, basename);
    field_data_release_path(basename);
}

/* --- 0x80100424: ask for a named field file --- */

/*
 * named_file_request: ask for a named field file.
 *
 * Game: builds the path under the field directory and requests it with the next request id
 *   (field_file_request_id), unless the name has the wrong extension or the file is already known.
 * In: the name.
 * Out: the request, or 0.
 * Side effects: queues a read.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void* named_file_request(char* route) {
    char basename[0x20];
    char path[0x40];

    fn_80250850();
    fn_8025F120(path, field_directory);
    file_path_join_or_split(route, 0, basename);
    fn_8025F0B0(path, basename);

    if (fn_8025EF88(basename, named_file_none_name) == 0) {
        return 0;
    }

    if (field_data_find_node(basename) != 0) {
        return 0;
    }

    return field_data_request(path, field_file_request_id++);
}

/* --- 0x801004C4: parse a stage name like "ME123a" --- */

/*
 * warp_head_name_parse: parse a stage name like "ME123a".
 *
 * Game: checks the "ME" prefix, reads the number (0 to 599) into the record's first two words and
 *   the letter, lower-cased, into +8; the complaints are compiled out.
 * In: the record, the name.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void warp_head_name_parse(WarpHeadNameParseRecord *record, s8 *cursor)
{
    s8 *messages = ((s8 *)&party_member_join_message);
    s8 *text = cursor;
    if (*cursor != 'M' && *cursor != 'm') {
        debug_print_compiled_out(messages + 0xC0, text);
    }
    cursor++;
    if (*cursor != 'E' && *cursor != 'e') {
        debug_print_compiled_out(messages + 0xC0, text);
    }
    cursor++;
    record->first_00 = record->second_04 = fn_8025F2B4(cursor, &cursor, 10);
    if (record->second_04 < 0 || record->second_04 > 599) {
        debug_print_compiled_out(messages + 0xE4, text);
    }
    record->letter_08 = text[5];
    if (record->letter_08 >= 'A' && record->letter_08 <= 'Z') {
        record->letter_08 += 0x20;
    } else if (record->letter_08 < 'a' || record->letter_08 > 'z') {
        debug_print_compiled_out(messages + 0x108, text);
    }
}

/* --- 0x801005F8: find a field record by key --- */

/*
 * Departure from the decomp: the file
 * keeps its retail layout, so its records word is a guest address (guest.h,
 * model_data.h).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Walks the 0x68-byte records for the first whose key word (+0x04) equals
 * `(u16)key` and returns it, or 0.
 */

/* Linear search of the 0x68-byte map entries for the id word at +0x04 equal
   to (u16)key; returns the entry or null. */
void* field_record_find_key(FieldRecordFindKeyTable* table, u32 key) {
    s32 count = table->count;
    u32 target = (u16)key;
    u8* entry = HOST(table->entries);

    while (count > 0) {
        if (target == *(u32*)(entry + 4)) {
            return entry;
        }

        entry += 0x68;
        count--;
    }

    return 0;
}

/* --- 0x8010062C: find a field record by id --- */

/*
 * Departure from the decomp: the file
 * keeps its retail layout, so its records word is a guest address (guest.h,
 * model_data.h).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Only for `(u16)key` below the record count: returns record `key` when its id word
 * (+0x00) is `key`, else the first record with that id, or 0.
 */

/* Finds the map entry whose +0x00 id equals (u16)key: tries entries[key]
   first, then a linear search. Only runs when key < count. */
void* field_record_find_id(FieldRecordFindKeyTable* table, u32 key) {
    s32 count = table->count;
    u32 target = (unsigned short)key;

    if (count > target) {
        u32 offset = target * 0x68;
        u8* entry = HOST(table->entries);

        if (*(u32*)(entry + offset) != target) {
            while (count > 0) {
                if (target == *(u32*)entry) {
                    return entry;
                }

                entry += 0x68;
                count--;
            }

        } else {
            return entry + offset;
        }
    }

    return 0;
}

/* --- 0x80100684: find or allocate a block kept for this stage --- */

/* Gets or allocates a keyed resource block for the current stage
   (route id and letter from party_route). */
/*
 * stage_block_find_or_allocate: find or allocate a block kept for this stage.
 *
 * Game: calls arena_find_or_allocate_stage_block with the current stage's number and letter.
 * In: entry id, size.
 * Out: the block.
 * Side effects: may allocate.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void* stage_block_find_or_allocate(u32 entry_id, u32 size) {
    return arena_find_or_allocate_stage_block((u16)party_route.route_id_04, party_route.route_letter_08, entry_id, size);
}

/* --- 0x801006C0: forward to fade_layer_object_shown --- */

/*
 * Departure from the decomp: the actor (the task's 0x270-byte payload) keeps its
 * retail layout, so its texture list (+0x100), descriptor (+0x1BC) and field record
 * (+0x1C8) slots hold guest addresses (guest.h), read through HOST(). The record's
 * task slot (+0x38, model_data.h) holds the task's guest address, so the task is
 * compared as GUEST(task). The task's state and slot 0 (host +0x28) are where the
 * host header (task.h) has them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * route_object_shown .. route_object_fade_set_active forward to the field visibility and light helpers
 * (fade_layer_object_shown, fade_layer_set_floats .. fade_layer_set_active). plain_route_object_task registers the texture list
 * (state 0/0xFE), draws the object (state 1) and at 0xFF releases the texture list,
 * detaches and frees the descriptor, unregisters the task (task_flag_finished_set) and unbinds
 * it from its record.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/*
 * route_object_shown: forward to fade_layer_object_shown.
 *
 * Game: returns whether the fade layer shows the object.
 * In: the object.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int route_object_shown(FieldActor *object) {
    return fade_layer_object_shown(object);
}

/* --- 0x801006E0: forward to fade_layer_set_floats --- */

/*
 * route_object_fade_set_floats: forward to fade_layer_set_floats.
 *
 * Game: a route object script's way to the fade layer.
 * In: two floats.
 * Out: none.
 * Side effects: as fade_layer_set_floats.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void route_object_fade_set_floats(float first, float second) {
    fade_layer_set_floats(first, second);
}

/* --- 0x80100700: forward to fade_layer_set_colour --- */

/*
 * route_object_fade_set_colour: forward to fade_layer_set_colour.
 *
 * Game: a route object script's way to the fade layer.
 * In: the colour record.
 * Out: none.
 * Side effects: as fade_layer_set_colour.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void route_object_fade_set_colour(void *color) {
    fade_layer_set_colour(color);
}

/* --- 0x80100720: forward to fade_layer_set_mode --- */

/*
 * route_object_fade_set_mode: forward to fade_layer_set_mode.
 *
 * Game: a route object script's way to the fade layer.
 * In: the mode (signed 8-bit).
 * Out: none.
 * Side effects: as fade_layer_set_mode.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void route_object_fade_set_mode(int mode_wide) {
    s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    fade_layer_set_mode(mode);
}

/* --- 0x80100744: forward to fade_layer_set_active --- */

/*
 * route_object_fade_set_active: forward to fade_layer_set_active.
 *
 * Game: a route object script's way to the fade layer.
 * In: the flag (signed 8-bit).
 * Out: none.
 * Side effects: as fade_layer_set_active.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void route_object_fade_set_active(int active_wide) {
    s8 active = (s8)active_wide; /* skies: narrowed on entry, as on PowerPC */
    fade_layer_set_active(active);
}

/* --- 0x80100768: the plain route object's task --- */

/*
 * plain_route_object_task: the plain route object's task.
 *
 * Game: the task of a route object with no behaviour of its own: state 0 or 0xFE registers its
 *   texture list and moves to state 1, state 1 draws it (route_object_draw_deferred_state), and
 *   state 0xFF releases the texture list, unlinks and frees its collision resource (+0x1BC),
 *   marks the task finished and unbinds it from its field record.
 * In: the task.
 * Out: none.
 * Side effects: as described.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void plain_route_object_task(RouteTask* task) {
    FieldActor* initial_route;
    FieldActor* route;
    RouteBackref* backref;

    initial_route = (FieldActor*)task->route_24;
    switch (task->state_19) {
    case 0:
    case 0xFE:
        if (initial_route->resource_100 != 0) {
            texture_cache_register_list(HOST(initial_route->resource_100));
        }
        task->state_19 = 1;
        break;
    case 1:
        route_object_draw_deferred_state((FieldActor*)initial_route);
        break;
    case 0xFF:
        if (initial_route->resource_100 != 0) {
            texture_cache_release_list(HOST(initial_route->resource_100), 0);
        }

        route = ((RouteCleanupTask*)task)->route_24;
        if (route->resource != 0) {
            collision_list_unlink(HOST(route->resource));
            arena_free_list0(HOST(route->resource));
            route->resource = 0;
        }

        task_flag_finished_set(task);

        backref = (RouteBackref *)HOST(route->input);
        if (backref != 0 && backref->task_38 == GUEST(task)) {
            backref->task_38 = 0;
            ((RouteBackref *)HOST(route->input))->active_3C = 0;
        }
        break;
    }
}

/* --- 0x8010085C: the "mapDrawMod" route handler --- */

/*
 * Departure from the decomp: the
 * actor (the task's 0x270-byte payload) keeps its retail layout, so its descriptor
 * (+0x1BC) and field record (+0x1C8) slots hold guest addresses (guest.h), read
 * through HOST(). The record's task slot (+0x38, model_data.h) holds the task's guest
 * address, so the task is compared as GUEST(task). The task's state and slot 0 (host
 * +0x28) are where the host header (task.h) has them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Draws the map overlay (route_object_draw_deferred_fog) each frame in state 1; at 0xFF detaches and
 * frees the descriptor, unregisters the task (task_flag_finished_set) and unbinds it from its
 * record, as route_task_release does.
 */

/* "mapDrawMod" handler (lbl_802E2888): runs route_object_draw_deferred_fog each frame in
   state 1 and releases the route task in state 0xFF. */
void map_draw_mod_handler(MapDrawModHandlerRouteTask* task) {
    FieldActor* route;
    RouteBackref* backref;

    route = task->route_24;
    switch (task->state_19) {
    case 0:
    case 0xFE:
        task->state_19 = 1;
        break;
    case 1:
        route_object_draw_deferred_fog(route);
        break;
    /* Same release sequence as route_task_release. */
    case 0xFF:
        if (route->resource != 0) {
            collision_list_unlink(HOST(route->resource));
            arena_free_list0(HOST(route->resource));
            route->resource = 0;
        }

        task_flag_finished_set(task);

        backref = (RouteBackref *)HOST(route->input);
        if (backref != 0 && backref->task_38 == GUEST(task)) {
            backref->task_38 = 0;
            ((RouteBackref *)HOST(route->input))->active_3C = 0;
        }
        break;
    }
}

/* --- 0x8010092C: the default field route handler, field_route_handler --- */

/*
 * Departure from the decomp: the task's object (its 0x270-byte actor payload) keeps its retail
 * layout, so its route path (+0xE8), resource descriptor (+0x1BC) and field record
 * (+0x1C8) slots hold guest addresses (guest.h), read through HOST(). The descriptor
 * is the collision volume list collision_list_from_tree allocates, which keeps its retail layout
 * (collision_list_update_world, collision_list_build_attach): its second position and rotation words (+0x24/+0x28)
 * receive the guest addresses of the object's own vectors. The task's slot 0 is at
 * host +0x28, as the host header (task.h) has it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0 sets the object's model up (object_textures_register); a record named path_follower_record_name with
 * a path and a descriptor starts following the path (state 3), other such records
 * stop (2), the rest run the route (1). State 3 advances the frame along the path,
 * wrapping at its end, and updates the descriptor; state 1 runs route_object_draw_plain_wrapped; state
 * 0xFF releases the task (route_task_release_models).
 */

void field_route_default_handler(FieldRouteDefaultHandlerRouteTask* task) {
    FieldRouteDefaultHandlerRouteObject* route;
    s32 state;
    f32 zero;

    route = task->route_24;
    state = task->state_19;
    switch (state) {
    case 3:
        goto update_resource;
    case 1:
        goto run_route;
    case 0:
        goto begin_route;
    case 0xFE:
        goto done_fe;
    case 0xFF:
        goto stop_route;
    }
    goto done;

done_fe:
    goto done;

begin_route:
    object_textures_register(route);
    if (fn_8025EF88(((RouteNameBlock*)HOST(route->name_block_1C8))->name_24, path_follower_record_name) == 0) {
        if (route->path_E8 != 0 && route->resource_1BC != 0) {
            zero = 0.0f;
            route->frame_18C = zero;
            ((RouteResource*)HOST(route->resource_1BC))->field_24 = GUEST(&route->vec_B4);
            ((RouteResource*)HOST(route->resource_1BC))->field_28 = GUEST(&route->vec_C0);
            route->vec_B4.z = zero;
            route->vec_B4.y = zero;
            route->vec_B4.x = zero;
            route->field_16C = 1;
            task->state_19 = 3;
            goto done;
        }

        task->state_19 = 2;
        goto done;
    }

    task->state_19 = 1;
    goto done;

update_resource:
    collision_list_update_world(HOST(route->resource_1BC));
    route->frame_18C = route->frame_18C + 1.0f;
    /* Keep the unsigned conversion in the retail single-precision family. */
    if (route->frame_18C > ((((RoutePath*)HOST(route->path_E8))->count_04 - 1) * 1.0f)) {
        route->frame_18C = 0.0f;
    }
    motion_drive_targets_from_path(HOST(route->path_E8), &route->vec_B4, route->frame_18C, &route->vec_C0);
    goto done;

run_route:
    route_object_draw_plain_wrapped(route);
    goto done;

stop_route:
    route_task_release_models(task);

done:
    ;
}

/* --- 0x80100AA4: default stage handler (stage_handler_find fallback) --- */

/* Default stage handler (stage_handler_find fallback): waits for the player, then
   idles; state 0xFF releases the task as route_task_release. */
void stage_default_handler(StageDefaultHandlerRouteTask* task) {
    StageDefaultHandlerRouteObject* route;
    StageDefaultHandlerRouteBackref* backref;
    s32 state;

    state = task->state_19;
    if (state == 0xFE) {
        goto maybe_start;
    }
    if (state >= 0xFE) {
        goto high_state;
    }
    if (state == 1) {
        return;
    }
    if (state >= 1) {
        return;
    }
    if (state >= 0) {
        goto maybe_start;
    }
    return;

high_state:
    /* Unreachable for the u8 state. */
    if (state >= 0x100) {
        goto done;
    }
    goto cleanup;

maybe_start:
    if (player_actor != 0) {
        task->state_19 = 1;
    }
    return;

cleanup:
    route = task->route_24;
    if (route->resource_1BC != 0) {
        collision_list_unlink(((void *)skies_host_address(route->resource_1BC)));
        arena_free_list0(((void *)skies_host_address(route->resource_1BC)));
        route->resource_1BC = 0;
    }

    task_flag_finished_set(task);

    backref = ((StageDefaultHandlerRouteBackref *)skies_host_address(route->backref_1C8));
    if (backref != 0 && ((StageDefaultHandlerRouteTask *)skies_host_address(backref->task_38)) == task) {
        backref->task_38 = 0;
        ((StageDefaultHandlerRouteBackref *)skies_host_address(route->backref_1C8))->active_3C = 0;
    }

done:
    ;
}

/* --- 0x80100B74: common route task release --- */

/* Common route task release: frees the route resource at +0x1BC, flags the
   task for removal and clears the back-reference if it points here. */
void route_task_release(RouteTaskReleaseRouteTask* task) {
    StageDefaultHandlerRouteObject* route;
    StageDefaultHandlerRouteBackref* backref;

    route = task->route_24;
    if (route->resource_1BC != 0) {
        collision_list_unlink(((void *)skies_host_address(route->resource_1BC)));
        arena_free_list0(((void *)skies_host_address(route->resource_1BC)));
        route->resource_1BC = 0;
    }

    /* Sets task flag 0x40 (remove). */
    task_flag_finished_set(task);

    backref = ((StageDefaultHandlerRouteBackref *)skies_host_address(route->backref_1C8));
    if (backref != 0 && ((RouteTaskReleaseRouteTask *)skies_host_address(backref->task_38)) == task) {
        backref->task_38 = 0;
        ((StageDefaultHandlerRouteBackref *)skies_host_address(route->backref_1C8))->active_3C = 0;
    }
}

/* --- 0x80100BF8: initialise a spawned task's object from its field record --- */

/*
 * Departure from the decomp: the record keeps its retail layout in the field data file
 * (model_data.h), so its parameter list (+0x10), its +0x1C chunk list and its task
 * slot (+0x38) are guest addresses (guest.h): the slot receives the task's guest
 * address. The object (the task's 0x270-byte actor payload) keeps its retail layout
 * too: its record (+0x1C8), model (+0xE4), first motion (+0xE8) and texture list
 * (+0x100) slots are guest addresses, and +0x04 and +0x2C, which the decomp declares
 * `void *` but only clears, are u32. The model and texture list come back from
 * field_record_model_textures as host pointers through a local; the first chunk's guest address is
 * copied as it is. The task's slot 0 is at host +0x28, as the host header (task.h)
 * has it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Binds the record to the object (+0x1C8) and, the first time, the task to the
 * record (+0x38, with its active byte set). For the battle_ship_link_route_object callback swaps the
 * record's key for a fresh one (battle_issue_next_id), keeping the old in the object. Copies
 * the selector, key, position, rotation (scaled to angle units) and scale into the
 * object; takes up to three optional parameters (words 6..8 of the parameter list)
 * as the object's mode byte, a flag that clears +0x2C, and +0x16E. Then sets the
 * object's model and texture list (field_record_model_textures), its first motion when the +0x1C
 * list has one, attaches its collision (collision_list_build_attach) and registers the task
 * (ship_crew_entry_register).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 *
 * Game: places every object a field map file lists (NPCs, chests, doors, triggers) where
 *   its record says; the parameters it reads are the ones every kind shares
 *   (docs/modding/map-objects.md, "Parameters every kind has").
 * In: task (its object), selector (the record's number in the file the object's owner
 *   holds), backref (the callback slot); the record's id, key, placement and parameter
 *   list words p5 (the draw flags, into the halfword at +0x176: the low byte a draw mode,
 *   where 9 and up also clears +0x04, hiding the object, and has 9 taken off;
 *   0x1000/0x4000/0x8000 flags), p6 (nonzero clears +0x2C) and p7 (into +0x16E), each
 *   0 when the list's count does not reach it.
 * Out: the task.
 * Side effects: writes the object's record, key, placement, model, textures, first
 *   motion and collision; binds the task into the record's +0x38 slot.
 * Confirmed: read from code while naming the map object parameters (decision 0026); the
 *   parameter words were surveyed over every map file of the disc on the Mac.
 */

SpawnedTaskInitObjectRouteTask* spawned_task_init_object(SpawnedTaskInitObjectRouteTask* task, int selector_wide, SpawnedTaskInitObjectRouteBackref* backref) {
    u16 selector = (u16)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    SpawnedTaskInitObjectRouteObject* route = task->route_24;
    RouteBackrefOption* option;
    RouteBackrefResource* resource;
    u32 value;
    float scale;

    if (backref->active_3C == 0) {
        route->backref_1C8 = GUEST(backref);
        if (backref->task_38 == 0) {
            backref->task_38 = GUEST(task);
        }
        backref->active_3C = 1;
    } else {
        route->backref_1C8 = GUEST(backref);
    }

    if (task->callback_00 == battle_ship_link_route_object) {
        route->field_17C = backref->field_04;
        backref->field_04 = battle_issue_next_id();
    }

    route->selector_178 = selector;
    scale = 182.04445f;
    route->field_17A = backref->field_04;
    route->x_038 = backref->x_44;
    route->y_03C = backref->y_48;
    route->z_040 = backref->z_4C;
    route->field_044 = scale * backref->field_50;
    route->field_048 = scale * backref->field_54;
    route->field_04C = scale * backref->field_58;
    route->field_050 = backref->field_5C;
    route->field_054 = backref->field_60;
    route->field_058 = backref->field_64;

    option = HOST(backref->option_10);
    if (option != 0) {
        if (option->count_00 > 5) {
            value = option->field_18;
        } else {
            value = 0;
        }
        route->field_176 = value;

        if ((s32)(u8)route->field_176 >= 9) {
            route->field_004 = 0;
            route->field_176 -= 9;
        }

        if (option->count_00 > 6) {
            value = option->field_1C;
        } else {
            value = 0;
        }
        if (value != 0) {
            route->field_02C = 0;
        }

        if (option->count_00 > 7) {
            value = option->field_20;
        } else {
            value = 0;
        }
        route->field_16E = value;
    }

    route->field_0E4 = 0;
    route->field_100 = 0;
    if (backref != 0) {
        void* textures = 0;

        route->field_0E4 = GUEST(field_record_model_textures(&textures, backref, 0));
        route->field_100 = GUEST(textures);
        resource = HOST(backref->resource_1C);
        if (resource->field_00 != 0 && resource->field_04 != 0) {
            route->field_0E8 = resource->field_04;
        }
        collision_list_build_attach(backref, route);
    }

    ship_crew_entry_register(task);
    return task;
}

/* --- 0x80100E10: spawn a route task and set up its object --- */

/* Allocates a route task (route_actor_task_spawn) and initialises its route from
   the selector and back-reference (spawned_task_init_object). */
/*
 * route_task_spawn_with_object: spawn a route task and set up its object.
 *
 * Game: route_actor_task_spawn, then spawned_task_init_object with the selector and the record.
 * In: parent, handler, selector, record.
 * Out: the task, or 0.
 * Side effects: allocates.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
RouteTaskSpawnWithObjectRouteTask* route_task_spawn_with_object(void* allocator, void* kind, int selector_wide, RouteTaskSpawnWithObjectRouteBackref* backref) { u16 selector = (u16)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    RouteTaskSpawnWithObjectRouteTask* task;

    if ((task = route_actor_task_spawn(allocator, kind)) != 0) {
        spawned_task_init_object(task, selector, backref);
    }

    return task;
}

/* --- 0x80100E68: spawn the object a field record defines --- */

/*
 * Departure from the decomp: the field data file keeps its retail layout (model_data.h), so its
 * records word is a guest address (guest.h). The record name's first word is read
 * big-endian, as retail compares it with "comm". The task's object (its 0x270-byte
 * actor payload) keeps its retail layout, so its owner slot (+0x1CC) gets the file's
 * guest address; the task's slot 0 is at host +0x28, as the host header (task.h) has
 * it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Record `selector` of the file: a record named "comm" spawns nothing (0). The
 * handler is the route script table's entry for the record's name (lbl_802E2888),
 * else field_route_handler for numbers below 10000 and player_stand_in_child_task from 10000. Without a
 * task it creates one (route_actor_task_spawn then spawned_task_init_object): "kmap" records under
 * task_layer7, others under `allocator` or, when that is null, window_task_layer; with a
 * task it re-initialises it (spawned_task_init_object) and sets its callback. The task's object
 * gets the file as its owner (+0x1CC), and becomes player_actor for numbers
 * 0xC6D4..0xC737. Returns the task.
 *
 * Game: turns a map file's record into a running object: the record's name is its kind,
 *   one of the 185 entries of lbl_802E2888 (config/map_objects.json names each with its
 *   handler).
 * In: task (to re-initialise, or null), allocator, selector (the record's number), table
 *   (the callback slot); the record's name and key.
 * Out: the task, or 0 for a "comm..." record.
 * Side effects: creates or re-initialises the task, sets its callback and the object's
 *   owner; may set player_actor.
 * Confirmed: read from code; --extract-maps compares every entry of lbl_802E2888 with
 *   config/map_objects.json before it writes anything (decision 0026).
 */

/* Looks the route script handler up by name (null when absent). Written with the
 * index alone (no named cursor); retail's walker is compiler-created. */
static inline void (*find_handler(const s8 *name))(void)
{
    s32 index;

    for (index = 0; lbl_802E2888[index].name_00[0] != 0; index++) {
        if (fn_8025EF88(name, lbl_802E2888[index].name_00) == 0) {
            return lbl_802E2888[index].handler_10;
        }
    }
    return 0;
}

/* The name's first four bytes as the console reads them as a word ("comm" is
 * 0x636F6D6D); the name is bytes, so a native read would see them reversed. */
static inline u32 name_word(const s8 *name)
{
    return (u32)(u8)name[0] << 24 | (u32)(u8)name[1] << 16 | (u32)(u8)name[2] << 8 | (u32)(u8)name[3];
}

/* Same body as the accepted route_task_spawn_with_object, inlined four times in retail. */
static inline FieldRecordSpawnObjectRouteTask *spawn_task(void *allocator, void *kind, s32 selector,
                                    FieldRecordSpawnObjectRouteRecord *record)
{
    FieldRecordSpawnObjectRouteTask *task;

    if ((task = route_actor_task_spawn(allocator, kind)) != 0) {
        spawned_task_init_object(task, selector, record);
    }
    return task;
}

FieldRecordSpawnObjectRouteTask *field_record_spawn_object(FieldRecordSpawnObjectRouteTask *task, void *allocator, s32 selector, RouteOwner *owner)
{
    FieldRecordSpawnObjectRouteRecord *record = &((FieldRecordSpawnObjectRouteRecord *)HOST(owner->records_04))[selector];
    void (*handler)(void);
    FieldRecordSpawnObjectRouteTask *result;

    if (name_word(record->name_24) == 0x636F6D6D) {
        return 0;
    }

    if ((handler = find_handler(record->name_24)) == 0) {
        if (record->number_04 < 10000) {
            handler = (*(void (**)(void))&field_route_handler);
        } else if (record->number_04 >= 10000) {
            handler = player_stand_in_child_task;
        } else {
            handler = (*(void (**)(void))&field_route_handler);
        }
    }

    if (task == 0) {
        if (allocator == 0) {
            if (fn_8025EF88((const s8 *)"kmap", record->name_24) == 0) {
                result = spawn_task(task_layer7, handler, selector, record);
            } else {
                result = spawn_task(window_task_layer, handler, selector, record);
            }
        } else {
            if (fn_8025EF88((const s8 *)"kmap", record->name_24) == 0) {
                result = spawn_task(task_layer7, handler, selector, record);
            } else {
                result = spawn_task(allocator, handler, selector, record);
            }
        }
    } else {
        spawned_task_init_object(task, selector, record);
        task->callback_00 = handler;
        result = task;
    }

    result->route_24->owner_1CC = GUEST(owner);
    if (record->number_04 >= 0xC6D4 && record->number_04 <= 0xC737) {
        (*(FieldRecordSpawnObjectRouteObject * *)&player_actor) = result->route_24;
    }
    return result;
}

/* --- 0x80101060: spawns route script `selector` into an existing task --- */

/* Spawns route script `selector` into an existing task. */
RouteTaskSpawnWithObjectRouteTask* route_script_spawn_into(RouteTaskSpawnWithObjectRouteTask* task, s32 selector, RouteBackrefTable* table) {
    return field_record_spawn_object(task, 0, selector, table);
}

/* --- 0x8010108C: spawns route script `selector` into a newly allocated task --- */

/* Spawns route script `selector` into a newly allocated task. */
RouteTaskSpawnWithObjectRouteTask* route_script_spawn_new(void* allocator, s32 selector, RouteBackrefTable* table) {
    return field_record_spawn_object(0, allocator, selector, table);
}

/* --- 0x801010C4: returns the mode word encounter_start_kind (2 selects per-area sound banks) --- */

/* Returns the mode word encounter_start_kind (2 selects per-area sound banks). */
int sound_bank_mode_get(void) {
    return encounter_start_kind;
}

/* --- 0x801010CC: pick the battle sound bank --- */

/* Selects the sound bank id 0x3A..0x3E from the mode encounter_start_kind and the
   area index forced_battle_event (table battle_sound_bank_by_event below 0x3B). */
s32 field_pick_battle_bank(void) {
    if (encounter_start_kind == 2 && forced_battle_event >= 0xA7 && forced_battle_event <= 0xB5) {
        return 0x3D;
    }

    /* Port addition: retail stops at 0x100; the rows a mod adds go on past it (battle_data.h). */
    if (encounter_start_kind == 2 && forced_battle_event >= 0x48 && forced_battle_event <= SKIES_EVENT_ROW_LAST) {
        return 0x3C;
    }

    if (forced_battle_event < 0x3B && encounter_start_kind == 2) {
        /* Table bytes are the characters ':'..'>' (0x3A..0x3E). */
        return battle_sound_bank_by_event[forced_battle_event];
    }

    if (player_footprint_points == 1) {
        return 0x3B;
    }

    return 0x3A;
}

/* --- 0x80101158: field teardown --- */

/*
 * Departure from the decomp: the stage
 * state party_route keeps its retail layout (config/data_layouts.json), so the
 * stage map and player files it holds (+0x0C, +0x10) are guest addresses (guest.h),
 * converted before they are torn down.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Shuts the field subsystems down in a fixed order, tears down the player model
 * (when present) and the stage map (field_data_teardown; the map without a null test, as
 * retail), the remaining field data files (field_data_registry_drain) and the field work blocks.
 */

/*
 * field_mode_teardown: tears down the field mode.
 *
 * Game: runs when the field scene ends (the teardown after the crystal vision, ~frame 30954).
 * In: none; the stage state party_route (stage map +0x0C, player file +0x10).
 * Out: nothing.
 * Side effects: shuts the field subsystems down in a fixed order (among them the texture-scroll
 *   manager, texture_slot_manager_destroy(uv_manager)), tears down the player model and the stage map
 *   (field_data_teardown), the other field data files (field_data_registry_drain) and frees the two work blocks from
 *   field_mode_init; drops the attached actors' pose cache (port only).
 * Confirmed: ASan stopped in this teardown at ~30954 on a texture-scroll slot into a freed file
 *   (PR #46; the development notes). The pose cache: an ASan replay of the
 *   Blackbeard battle stopped in attached_actor_pose on the next map's first pass (2026-12-15).
 */
void field_mode_teardown(void) {
    sfx_tasks_stop_all();
    minimap_clear_dirty_flags();
    field_menu_release_root_task();
    chunk_draw_empty_teardown();
    ship_route_transition_release();
    fade_request_step_flag();
    texture_slot_manager_destroy(uv_manager);
    task_release(field_route_task);
    field_route_task = 0;

    if ((*(FieldModeTeardownState *)&party_route).field_10 != 0) {
        field_data_teardown(HOST((*(FieldModeTeardownState *)&party_route).field_10));
        (*(FieldModeTeardownState *)&party_route).field_10 = 0;
    }

    /* Unlike +0x10, +0x0C is torn down without a null test. */
    field_data_teardown(HOST((*(FieldModeTeardownState *)&party_route).field_0C));
    (*(FieldModeTeardownState *)&party_route).field_0C = 0;
    encounter_files_release();

    if ((signed char)field_stage_path[1] != 0) {
        field_script_scene_teardown();
    }

    draw_context_pop(0);
    task_release(field_message_window_task);
    field_message_window_task = 0;
    sound_track_wait_loads();
    field_data_registry_drain();
    field_teardown_hook_stub();
    field_record_table_free();
    collision_pools_release();
    model_load_end_background_tasks();
    texture_cache_release_all_but_capture();

    if (field_queued_menu_nodes != 0) {
        arena_free_list0_clone(field_queued_menu_nodes);
        field_queued_menu_nodes = 0;
    }

    if (field_queued_sprite_groups != 0) {
        arena_free_list0_clone(field_queued_sprite_groups);
        field_queued_sprite_groups = 0;
    }

    /* Departure: every actor is gone now, so the attached actors' pose cache lets go of its anchor.
     * Retail clears it only as the next map's script starts (field_script_runtime_reset), and that
     * map's first scheduler pass, before it, read the freed anchor's flags (attached_actor_pose). */
    actor_pose_cache_clear();
}

/* --- 0x80101264: field mode set-up (reseed) --- */

/*
 * Departure from the decomp: the current
 * player actor player_actor is a host pointer (8 bytes on the host); the decomp
 * declares it `s32`, so clearing it would clear only half of it. It is declared as
 * a pointer here.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (actor layout).
 *
 * Initialises the field systems (task tree, resource pools, script state, tables,
 * random seed from the tick), clears the player and the encounter state, picks the
 * area letter for route 99, builds the field path from the route id and letter, and
 * starts the field scripts and lights.
 */

/*
 * field_mode_setup: sets up the field mode for a scene.
 *
 * Game: runs at every field scene load: initialises the field systems, reseeds the game
 *   RNG from the clock, clears the player and the encounter state, picks route 99's area
 *   letter and builds the field's file path (route id and letter), then starts the field
 *   scripts and lights.
 * In: none. Reads the stage state party_route (route id +0x04).
 * Out: nothing.
 * Side effects: game_srand(OSGetTick()); clears player_actor (player), encounter_gate,
 *   field_leave_to_title; writes the path into field_stage_path and the route letter.
 * Confirmed: Dolphin vs port seed traces: it reseeds at frames 367 and 1419 of the
 *   opening and 10948, 11267, 12797 and 18854 on the route, and the port's seeds are
 *   written into Dolphin to compare (PR #78, --trace-seeds; the development notes
 *   "Match every RNG seed"; the development notes).
 */
void field_mode_setup(void) {
    collision_pool_table_reset();
    texture_slot_manager_create(uv_manager, 0x80);
    field_message_queue_allocate(0x100);
    field_message_window_task = message_window_create_task();
    ship_route_transition_task_create();
    field_menu_create_opener_task();
    player_control_locked = 1;
    field_menu_allowed = 0;
    field_owner_table_reset();
    game_srand((s32)OSGetTick());
    ((u8 *)&warp_name)[0] = 0;
    scene_light_set_defaults();
    player_actor = 0;
    encounter_gate = 0;
    route_command_reset();
    field_leave_to_title = 0;
    fade_restart_with_idle_dimmer();
    stage_class_from_table();

    if ((*(FieldModeSetupState *)&party_route).route_id_04 == 0x63) {
        (*(FieldModeSetupState *)&party_route).route_letter_08 = ((u8 *)&script_byte_variables)[6] + 0x61;
    }

    fn_8025CB24(
        (char *)field_stage_path,
        field_stage_path_format,
        field_directory,
        (*(FieldModeSetupState *)&party_route).route_id_04,
        (*(FieldModeSetupState *)&party_route).route_letter_08);

    stage_file_path[0] = 0;
    lbl_8030A3D4[0] = 0;
    camera_request_clear();
    field_script_runtime_init();
    field_script_load(field_stage_path);
    encounter_files_load();
}

/* --- 0x80101378: initialise the field mode --- */

/*
 * Departure from the decomp: the route
 * global field_route_task is a host pointer (8 bytes on the host); the decomp declares
 * it `s32`, so clearing it would clear only half of it. It is declared as a pointer
 * here, and so is the deferred callback deferred_callback (the host function pointer
 * deferred_callback_register stores and deferred_callback_run and main read), which the decomp also cleared
 * as an s32.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009.
 *
 * See the comment above the function.
 */

/* Field initialisation (runtime state 0): allocates the 0xF00/0x1B8 work
   blocks, initialises the field subsystems and resets the field globals. */
void field_mode_init(void) {
    (*(s32 *)&field_queued_menu_node_count) = 0;
    (*(s32 *)&field_queued_sprite_group_count) = 0;
    field_queued_menu_nodes = arena_allocate_tracked(0xF00);
    field_queued_sprite_groups = arena_allocate_tracked(0x1B8);
    player_footprint_points = stage_is_open_sky();
    /* "/field/". */
    field_directory = field_directory_path;
    arena_free_all_list0();
    task_reset_scheduler();
    model_load_reset_task_table();
    texture_cache_release_all_but_capture();
    camera_reset_module();
    draw_context_init_mode1(field_draw_context);
    draw_context_push(field_draw_context);
    fade_layer_reset();
    clip_planes_set(-1.1f, -60000.0f);

    if (field_after_battle != 1 && field_after_ship_battle != 1) {
        capture_find_or_setup_texture(0);
    } else {
        capture_reload_texture();
    }

    /* Drop any pending deferred callback (deferred_callback_register). */
    deferred_callback = 0;
    encounter_transition_set_render_state();
    text_reset_display_state();
    actor_draw_init_float_records();
    field_data_table_reset();
    battle_reset_id_counter();
    positional_sfx_list_reset();
    frame_callbacks_clear_and_hook();

    field_route_task = 0;
    *(u32 *)(((char *)&party_route) + 0x10) = 0;
    *(u32 *)(((char *)&party_route) + 0x0C) = 0;
    *(u32 *)(((char *)&event_flag_bits) + 0x88) &= 0xFFFEFFFF;
    player_ship_placed = 0;
    ship_route_warp_pending = 0;
    manship_records = field_persistent_state + 0xA0;
}

/* --- 0x80101494: leave the field mode --- */

/*
 * Departure from the decomp: the current
 * player actor player_actor is a host pointer (8 bytes on the host); the decomp
 * declares it `s32`, so clearing it would clear only half of it. It is declared as
 * a pointer here.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (actor layout).
 *
 * See the comment above the function.
 */

/* Field exit (runtime state 15): frees the work blocks, runs the teardown,
   clears the player, parses the warp name and selects the next mode
   (9, 6 or 3). */
void field_mode_leave(void) {
    if (field_queued_menu_nodes != 0) {
        arena_free_list0_clone(field_queued_menu_nodes);
        field_queued_menu_nodes = 0;
    }

    if (field_queued_sprite_groups != 0) {
        arena_free_list0_clone(field_queued_sprite_groups);
        field_queued_sprite_groups = 0;
    }

    task_set_index_limit(0x7FFFFFFF);
    field_left_for_stage = 1;
    field_mode_teardown();
    ship_route_segment_end();
    task_run_scheduler_pass();
    task_run_scheduler_pass();
    task_run_scheduler_pass();
    player_actor = 0;
    arena_free_all_list1();

    /* 0x4C ('L') marker byte: skips the warp-name parse and selects mode 9. */
    if (((s8 *)&script_byte_variables)[0x4C] != 0x4C) {
        field_stage_requested = 1;
        /* FLT_MAX. */
        player_resume_x = 3.4028235e38f;

        if (reset_in_progress != 1 && field_leave_to_title != 1) {
            warp_head_name_parse(((u8 *)&party_route), ((u8 *)&warp_name));
        }
    }

    if (((s8 *)&script_byte_variables)[0x4C] == 0x4C) {
        ((s8 *)&script_byte_variables)[0x4C] = 0;
        main_mode_enter(9);
    } else if (field_leave_to_title == 0) {
        main_mode_enter(6);
    } else {
        main_mode_enter(3);
    }
}

/* --- 0x801015AC: looks the stage script handler up by name (null when absent) --- */

/* Looks the stage script handler up by name (null when absent). */
static inline void (*stage_handler_find_find_handler(const char *name))(void)
{
    RouteScript *script;
    s32 index;

    for (index = 0, script = lbl_802E2888; script->name_00[0] != 0; script++, index++) {
        if (fn_8025EF88(name, script->name_00) == 0) {
            return lbl_802E2888[index].handler_10;
        }
    }
    return 0;
}

/* Falls back to the default stage handler; both helpers are inlined into the
 * call argument as in retail. */
static inline void (*select_handler(const char *name))(void)
{
    void (*handler)(void);

    handler = stage_handler_find_find_handler(name);
    if (handler == 0) {
        handler = stage_default_handler;
    }
    return handler;
}

s32 stage_handler_find(void)
{
    char name[0x10];
    s32 result;

    if (((*(StageHandlerFindStage *)&party_route).kind_00 != 0x83 || (*(StageHandlerFindStage *)&party_route).variant_08 != 'e') && field_after_battle == 1) {
        script_set_variable15(10000);
    }
    if ((field_after_battle == 1 || field_after_ship_battle == 1) && ((*(StageHandlerFindFlags *)&event_flag_bits).flags_C8 & 0x200) == 0 && script_byte_variables.busy_18 == 0) {
        battle_results_begin();
        task_run_scheduler_pass();
        task_run_scheduler_pass();
        result = 4;
    } else {
        if (field_after_battle == 1) {
            sound_request_stop_by_id(2);
        }
        result = 5;
    }
    field_mode_setup();
    ship_battle_scene_reset();
    if (player_footprint_points == 1) {
        sailing_panels_load_model_for_ship();
    }
    if (player_footprint_points != 1 && player_actor == 0 && ship_route_id_is_500_or_more() != 1) {
        player_model_file_request = player_model_request(0);
    } else {
        player_model_file_request = 0;
    }
    field_route_handler = field_route_default_handler;
    if (((s8 *)&stage_file_path)[0] == 0) {
        fn_8025CB24(name, stage_handler_find_format2, (*(StageHandlerFindStage *)&party_route).number_04);
        field_route_task = route_actor_task_spawn(task_layer2, select_handler(name));
        if ((*(StageHandlerFindStage *)&party_route).number_04 == 99) {
            (*(StageHandlerFindStage *)&party_route).variant_08 = script_byte_variables.slot_06 + 'a';
            map_cell_clear_last_row();
        }
        fn_8025CB24(((s8 *)&stage_file_path), stage_handler_find_format1, field_directory, (*(StageHandlerFindStage *)&party_route).number_04, (*(StageHandlerFindStage *)&party_route).variant_08);
        stage_file_request = field_data_request(((s8 *)&stage_file_path), 0);
    } else {
        stage_file_request = 0;
    }
    world_cell_files_request();
    field_queued_menu_node_count = 0;
    field_queued_sprite_group_count = 0;
    field_queued_menu_nodes = arena_allocate_tracked(0xF00);
    field_queued_sprite_groups = arena_allocate_tracked(0x1B8);
    return result;
}

/* --- 0x80101828: field mode state machine --- */

#define NULL ((void *)0)

/*
 * Departure from the decomp: the
 * stage state party_route keeps its retail layout (config/data_layouts.json), so
 * the stage map and player files it holds (+0x0C, +0x10) are guest addresses
 * (guest.h) instead of truncated pointers; field_data_take_result takes the request handles and
 * returns the files as pointers, and the two handle globals are pointer-sized. The
 * player (a 0x270-byte actor payload) keeps its retail layout, so its collision slot
 * (+0x1B8) holds a guest address, read through HOST(); the collision node keeps the
 * view the decomp declares.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Steps the field mode: set up (field_mode_init), wait for the previous mode, start the
 * stage (stage_handler_find: loads the player and the stage map), wait for the fade, then
 * (state 5) take the stage map and the player model once both reads have completed
 * (field_data_take_result) into the stage state, finish any pending field files (board_tiles_pending,
 * world_cell_files_ready), start the field scripts and run the field frame (state 8) until a
 * route change, battle, save or exit moves it on to its teardown states.
 *
 * A battle's start captures the finished frame for the shatter without the copy's
 * clear (skies_capture_frame_kept, src/engine/graphics/fn_80226D14.c), so the port does not show
 * a black frame there that Dolphin does not show.
 */

/*
 * field_mode_machine: the field mode's per-frame state machine.
 *
 * Game: runs the field: set-up, stage and player loading, then the field frame (state 8)
 *   until a route change, a battle, the save screen or an exit moves it to teardown. When
 *   an encounter starts (encounter_scheduler_step > 0) it captures the finished frame for the battle's
 *   shatter effect.
 * In: none. Reads the stage state party_route and the field globals.
 * Out: nothing.
 * Side effects: loads the stage map and player (stage_handler_find, field_data_take_result), starts the
 *   field scripts, runs the task tree each frame (task_run_scheduler_pass), captures the frame
 *   (skies_capture_frame_kept), advances the state.
 * Confirmed: per-frame captures in the port and Dolphin of the Blackbeard battle's start
 *   (frame 6,571): retail's capture with a clear flashed a black frame in the port only;
 *   the battle starts now capture without it (PR #93,
 *   the development notes "A black frame before the shatter"). A sample of a
 *   hung save screen showed it at the root of the save screen's card scan (PR #91,
 *   the development notes "The game thread must never write to the console").
 */
void field_mode_machine(void) {
    QueryParams primary_query;
    QueryParams alternate_query;
    s32 entity_count;
    s32 query_result;
    s32 alternate_query_result;
    s32 cleanup_result;
    s32 final_cleanup_result;
    s32 special_result;
    s32 resources_ready;
    s32 wait_count;
    s32 save_slot;
    s32 query_retries;
    s32 fallback_slot;
    s32 alternate_query_retries;
    s32 cleanup_retries;
    s32 final_cleanup_retries;
    s32 has_route;
    void *primary_resource;
    void *secondary_resource;
    u32 next_state;

    special_result = 0;
    if ((s32) reset_in_progress == 1) {
        main_mode_states[MAIN_MODE_FIELD] = 0xFU;
    }
    switch (main_mode_states[MAIN_MODE_FIELD]) {
    case 0:
        field_mode_init();
        main_mode_states[MAIN_MODE_FIELD] = 1U;
        return;
    case 2:
        if (route_warp_menu() == 0) {
            return;
        }
        main_mode_states[MAIN_MODE_FIELD] = 3U;
        return;
    case 1:
        if ((s32) field_stage_requested == 0) {
            ((s8 *)&field_stage_path)[0] = 0;
            ((s8 *)&field_stage_path)[1] = 0;
            main_mode_states[MAIN_MODE_FIELD] = 2U;
            return;
        }
        field_stage_requested = 0;
        main_mode_states[MAIN_MODE_FIELD] = 3U;
        /* Fall through. */
    case 3:
        main_mode_states[MAIN_MODE_FIELD] = ((u32 (*)(u32))stage_handler_find)(main_mode_states[MAIN_MODE_FIELD]);
        return;
    case 4:
        if (battle_results_run_and_poll() == 1) {
            music_resume_set_aside();
            main_mode_states[MAIN_MODE_FIELD] = 5U;
            return;
        }
        break;
    case 5:
        resources_ready = 0;
        primary_resource = field_data_take_result(stage_file_request);
        (*(RuntimeWork *)&party_route).primary_resource = GUEST(primary_resource);
        if (primary_resource != 0) {
            if (player_model_file_request != 0) {
                secondary_resource = field_data_take_result(player_model_file_request);
                (*(RuntimeWork *)&party_route).secondary_resource = GUEST(secondary_resource);
                if (secondary_resource == 0) {
                    resources_ready = 0;
                } else {
                    resources_ready = 1;
                }
            } else {
                resources_ready = 1;
            }
        }
        if (resources_ready == 1) {
            if (board_tiles_pending() == 1) {
                main_mode_states[MAIN_MODE_FIELD] = 6U;
                return;
            }
            main_mode_states[MAIN_MODE_FIELD] = 7U;
            return;
        }
        break;
    case 6:
        if (world_cell_files_ready() == 1) {
            main_mode_states[MAIN_MODE_FIELD] = 7U;
            /* Fall through. */
        case 7:
            task_run_scheduler_pass();
            if (((*(RuntimeWork *)&party_route).type == 0x83) && ((s32)(*(RuntimeWork *)&party_route).result == 0x65)) {
                field_script_runtime_reset();
                wait_count = 0;
                do {
                    field_script_runtime_tick();
                    wait_count += 1;
                } while (wait_count < 0xC8);
                special_result = 1;
            }
            ship_route_entries_register();
            task_run_scheduler_pass();
            main_mode_states[MAIN_MODE_FIELD] = 8U;
            if (special_result == 0) {
                field_script_runtime_reset();
            }
            player_control_locked = 0;
            field_menu_allowed = 1;
            field_after_battle = 0;
            field_after_ship_battle = 0;
            return;
        }
        break;
    case 8:
        marker_label_shown = 0;
        ship_route_timeline_frame();
        minimap_toggle_on_start();
        camera_start_transition();
        field_script_runtime_tick();
        ship_route_mode_select_and_update();
        field_message_merge_pending();
        draw_context_reapply_full();
        scene_light_give_all();
        task_run_scheduler_pass();
        ship_battle_clock_step();
        field_queued_sprites_draw();
        light_area_step();
        entity_count = encounter_scheduler_step();
        encounter_start_kind = entity_count;
        if (entity_count > 0) {
            skies_capture_frame_kept(); /* src/engine/graphics/fn_80226D14.c */
            has_route = 1;
            player_resume_x = (*(FieldActor * *)&player_actor)->position.x;
            player_resume_y = (*(FieldActor * *)&player_actor)->position.y;
            player_resume_z = (*(FieldActor * *)&player_actor)->position.z;
            player_resume_heading = (*(FieldActor * *)&player_actor)->angle;
            player_resume_route_id = ((RouteCompanion *)HOST((*(FieldActor * *)&player_actor)->collision))->route_id;
        } else {
            has_route = 0;
        }
        if ((has_route == 1) && ((s32)main_mode_states[MAIN_MODE_FIELD] == 8)) {
            if (field_queued_menu_nodes != NULL) {
                arena_free_list0_clone(field_queued_menu_nodes);
                field_queued_menu_nodes = NULL;
            }
            if (field_queued_sprite_groups != NULL) {
                arena_free_list0_clone(field_queued_sprite_groups);
                field_queued_sprite_groups = NULL;
            }
            sound_slots_stop_copy();
            music_pause_set_aside();
            sound_track_release_until(5);
            sound_track_release_until(6);
            encounter_transition_restart();
            encounter_transition_step_cleared(forced_battle_transition);
            save_slot = -1;
            if (((*(GlobalFlags *)&event_flag_bits).flags & 0x10) && (rumble_channel_available(active_pad_index) == 1)) {
                save_slot = active_pad_index;
            }
            encounter_rumble_pad = save_slot;
            if (save_slot >= 0) {
                primary_query.enabled = 1;
                query_retries = 9;
                primary_query.include_primary = 1;
                primary_query.include_secondary = 1;
                primary_query.separator = 0x2E;
                primary_query.terminator = 0;
retry_primary_query:
                query_result = rumble_apply_packet(encounter_rumble_pad, (s8 *)&primary_query);
                if ((query_result != 0) && (query_result != -2)) {
                    if (query_retries-- != 0) {
                        goto retry_primary_query;
                    }
                }
            }
            main_mode_states[MAIN_MODE_FIELD] = 9U;
            return;
        }
        if ((s32) ship_route_warp_pending == 1) {
            ship_route_warp_pending = 0;
            ship_route_warp_load();
            audio_manager_stream_shutdown();
            if ((*(RuntimeWork *)&party_route).count < 0x1F4) {
                skies_capture_frame_kept(); /* src/engine/graphics/fn_80226D14.c */
                encounter_transition_restart();
                main_mode_states[MAIN_MODE_FIELD] = 0xCU;
                encounter_transition_step_cleared(forced_battle_transition);
                fallback_slot = -1;
                if (((*(GlobalFlags *)&event_flag_bits).flags & 0x10) && (rumble_channel_available(active_pad_index) == 1)) {
                    fallback_slot = active_pad_index;
                }
                encounter_rumble_pad = fallback_slot;
                if (fallback_slot >= 0) {
                    alternate_query.enabled = 1;
                    alternate_query_retries = 9;
                    alternate_query.include_primary = 1;
                    alternate_query.include_secondary = 1;
                    alternate_query.separator = 0x2E;
                    alternate_query.terminator = 0;
retry_alternate_query:
                    alternate_query_result = rumble_apply_packet(encounter_rumble_pad, (s8 *)&alternate_query);
                    if ((alternate_query_result != 0) && (alternate_query_result != -2)) {
                        if (alternate_query_retries-- != 0) {
                            goto retry_alternate_query;
                        }
                    }
                }
                next_state = 0xC;
            } else {
                next_state = 0xE;
            }
            main_mode_states[MAIN_MODE_FIELD] = next_state;
            return;
        }
        if ((s32)((u8 *)&script_byte_variables)[0x4C] == 0x4C) {
            main_mode_states[MAIN_MODE_FIELD] = 0xFU;
            return;
        }
        break;
    case 12:
        sound_effect_play(-2, 1, 0xE);
        main_mode_states[MAIN_MODE_FIELD] = 0xDU;
        /* fallthrough */
    case 13:
        if (encounter_transition_step_cleared(forced_battle_transition) == 1) {
            forced_battle_transition = -1;
            main_mode_states[MAIN_MODE_FIELD] = 0xEU;
            return;
        }
        break;
    case 9:
        sound_bank_load_and_wait(field_sound_bank_path);
        sound_effect_play(-2, 1, 0xE);
        field_left_for_stage = 0;
        main_mode_states[MAIN_MODE_FIELD] = 0xAU;
        /* fallthrough */
    case 10:
        if (encounter_transition_step_cleared(forced_battle_transition) == 1) {
            if ((s32) encounter_rumble_pad >= 0) {
                cleanup_retries = 9;
retry_cleanup:
                cleanup_result = rumble_stop_and_clear(encounter_rumble_pad);
                if ((cleanup_result != 0) && (cleanup_result != -2)) {
                    if (cleanup_retries-- != 0) {
                        goto retry_cleanup;
                    }
                }
                encounter_rumble_pad = -1;
            }
            forced_battle_transition = -1;
            main_mode_states[MAIN_MODE_FIELD] = 0xBU;
            return;
        }
        break;
    case 14:
        if (ship_shared_object_finalise_when_ready() == 1) {
            music_queue_request(0, 4, 0);
            if ((s32) encounter_rumble_pad >= 0) {
                final_cleanup_retries = 9;
retry_final_cleanup:
                final_cleanup_result = rumble_stop_and_clear(encounter_rumble_pad);
                if ((final_cleanup_result != 0) && (final_cleanup_result != -2)) {
                    if (final_cleanup_retries-- != 0) {
                        goto retry_final_cleanup;
                    }
                }
                encounter_rumble_pad = -1;
            }
            main_mode_states[MAIN_MODE_FIELD] = 0xFU;
            /* Fall through. */
        case 15:
            field_mode_leave();
            return;
        }
        break;
    case 11:
        if (field_queued_menu_nodes != NULL) {
            arena_free_list0_clone(field_queued_menu_nodes);
            field_queued_menu_nodes = NULL;
        }
        if (field_queued_sprite_groups != NULL) {
            arena_free_list0_clone(field_queued_sprite_groups);
            field_queued_sprite_groups = NULL;
        }
        task_set_index_limit(0x7FFFFFFF);
        warp_save_player_pose();
        field_mode_teardown();
        ship_route_segment_end();
        task_run_scheduler_pass();
        task_run_scheduler_pass();
        task_run_scheduler_pass();
        sound_bank_load_and_wait(field_sound_bank_path);
        (*(FieldActor * *)&player_actor) = NULL;
        debug_battle_mode = 0;
        field_stage_requested = 1;
        main_mode_enter(7);
        break;
    }
}
