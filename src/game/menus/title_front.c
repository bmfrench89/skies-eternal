/*
 * title_front: the title front end, main mode 3.
 *
 * title_front_run_frame runs the state main_mode_states[3] through the table title_front_states:
 * reset (0, title_state0_reset_subsystems), the boot screens (2 to 8), the title screen (9 to 13:
 * set-up title_screen_setup, the movie-screen states title_movie_state_advance_or_leave to title_movie_state_restart_music, the
 * sky's day cycle title_day_night_cycle, the scene title_draw_cycle_scene, teardown title_screen_teardown), a
 * new game (14, title_front_state14_clear_for_new_game, then the storage screen in 15), and the start-up
 * task (16 and 17). title_menu.c holds the tasks these states make.
 */

#include "guest.h"
#include "widescreen_pin.h" /* skies: --widescreen edge pins */
#include "main_mode.h"
#include "pad_record.h"
#include "vec3f.h"
#include "camera_view.h"
#include "sprite.h"
#include "scene_hooks.h" /* port: the 2.0 scene path (off by default) */

typedef signed int s32;

typedef unsigned char u8;
typedef unsigned int u32;
typedef signed char s8;
typedef float f32;
typedef unsigned short u16;
typedef signed short s16;

typedef struct TitleMovieStateAdvanceOrLeaveSlot {
    u32 flags_00;
    u8 pad_04[0x30];
    f32 value_34;
    u8 pad_38[0x18];
} TitleMovieStateAdvanceOrLeaveSlot;

typedef struct TitleMovieStateAdvanceOrLeaveHolder {
    u8 pad_00[0x20];
    GuestPtr resource_20;
} TitleMovieStateAdvanceOrLeaveHolder;

typedef struct TitleMovieStateAdvanceOrLeaveOwner {
    u8 pad_00[4];
    GuestPtr holder_04;
} TitleMovieStateAdvanceOrLeaveOwner;

typedef struct TitleMovieStateAdvanceOrLeaveMainState {
    u8 pad_000[0x18];
    s8 kind_18;
    u8 pad_019[0x10F];
    TitleMovieStateAdvanceOrLeaveSlot slots_128[5];
    u8 pad_2B8[0xA4];
    TitleMovieStateAdvanceOrLeaveOwner *owner_35C;
} TitleMovieStateAdvanceOrLeaveMainState;

typedef struct TitleMovieStateRunMenuResource {
    u8 pad_00[0x20];
    GuestPtr field_20;
} TitleMovieStateRunMenuResource;

typedef struct TitleMovieStateRunMenuHolder {
    u8 pad_00[4];
    GuestPtr resource;
} TitleMovieStateRunMenuHolder;

typedef struct TitleMovieStateRunMenuSlot {
    u8 pad_00[0x34];
    f32 value_34;
    u8 pad_38[0x18];
} TitleMovieStateRunMenuSlot;

typedef struct TitleMovieStateRunMenuRoot {
    u8 pad_00[0x18];
    s8 result_18;
    u8 pad_19[0xF3];
    u32 field_10C;
    u8 pad_110[0x18];
    TitleMovieStateRunMenuSlot slots_128[5];
    u8 pad_2B8[0xA4];
    TitleMovieStateRunMenuHolder *holder;
} TitleMovieStateRunMenuRoot;

typedef struct TitleMovieStateFadeListHolder {
    u8 pad_00[4];
    GuestPtr resource_04;
} TitleMovieStateFadeListHolder;

typedef struct TitleMovieStateFadeListRoot {
    u8 pad_000[0x18];
    u8 state_18;
    u8 pad_019[0x10F];
    TitleMovieStateAdvanceOrLeaveSlot slots_128[5];
    u8 pad_2B8[0xA4];
    TitleMovieStateFadeListHolder *holder_35C;
} TitleMovieStateFadeListRoot;

typedef struct TitleMovieStateFadeListList {
    u8 pad_00[0x1C];
} TitleMovieStateFadeListList;

typedef struct TitleMovieStateFadeListScreen {
    u8 pad_000[0x138];
    TitleMovieStateFadeListList list_138;
    u8 pad_154[0xD4];
    TitleMovieStateFadeListList list_228;
    u8 pad_244[0x2B4];
    TitleMovieStateFadeListList list_4F8;
} TitleMovieStateFadeListScreen;

typedef struct TitleMovieStateRestartMusicRoot {
    u8 pad_000[0x18];
    u8 pad_018[0x110];
    TitleMovieStateAdvanceOrLeaveSlot slots_128[5];
    u8 pad_2B8[0xA4];
    TitleMovieStateFadeListHolder *holder_35C;
} TitleMovieStateRestartMusicRoot;

typedef struct TitleStartFadeListRoot {
    u8 pad_000[0x128];
    TitleMovieStateAdvanceOrLeaveSlot slots_128[5];
    u8 pad_2B8[0xA4];
    TitleMovieStateFadeListHolder *holder_35C;
} TitleStartFadeListRoot;

typedef struct TitleStartFadeListList {
    u8 pad_00[0x14];
    f32 limit_14;
} TitleStartFadeListList;

typedef struct TitleSubmitSpriteResource {
    char pad_00[0x20];
    GuestPtr field_20;
} TitleSubmitSpriteResource;

typedef struct TitleSubmitSpriteHolder {
    char pad_00[0x4];
    GuestPtr resource;
} TitleSubmitSpriteHolder;

typedef struct TitleSubmitSpriteRoot {
    char pad_00[0x35c];
    TitleSubmitSpriteHolder *holder;
} TitleSubmitSpriteRoot;

typedef struct TitleDrawCycleSceneColor {
    f32 r;
    f32 g;
    f32 b;
    f32 a;
} TitleDrawCycleSceneColor;

typedef struct TitleDrawCycleSceneVectorTween {
    u32 active;
    f32 start[4];
    f32 end[4];
    f32 step[4];
    f32 current[4];
    u32 duration;
    u32 elapsed;
    s32 delay;
} TitleDrawCycleSceneVectorTween;

typedef struct TitleDrawCycleSceneScalarTween {
    u32 active;
    f32 start;
    u8 pad_08[0xC];
    f32 end;
    u8 pad_18[0xC];
    f32 step;
    u8 pad_28[0xC];
    f32 current;
    u8 pad_38[0xC];
    u32 duration;
    u32 elapsed;
    s32 delay;
} TitleDrawCycleSceneScalarTween;

typedef struct TitleDrawCycleSceneTweenPair {
    TitleDrawCycleSceneVectorTween vector;
    TitleDrawCycleSceneScalarTween scalar;
} TitleDrawCycleSceneTweenPair;

typedef struct TitleDrawCycleSceneMesh {
    u8 pad_00[8];
    u8 data_08[1];
} TitleDrawCycleSceneMesh;

typedef struct TitleDrawCycleSceneModel {
    GuestPtr mesh_00;
    u8 pad_04[4];
    u8 texture_08[1];
} TitleDrawCycleSceneModel;

typedef struct TitleDrawCycleSceneModelHolder {
    u8 pad_00[4];
    GuestPtr model_04;
} TitleDrawCycleSceneModelHolder;

typedef struct TitleDrawCycleSceneEntry {
    u8 pad_00[0x14];
    GuestPtr holder_14;
    u8 pad_18[0x2C];
    Vec3f position_44;
    u8 pad_50[0x18];
} TitleDrawCycleSceneEntry;

typedef struct TitleDrawCycleSceneEntryTable {
    u8 pad_00[4];
    GuestPtr entries_04;
} TitleDrawCycleSceneEntryTable;

typedef struct TitleDrawCycleScenePlacement {
    Vec3f rotation_00;
    Vec3f position_0C;
    u8 pad_18[4];
} TitleDrawCycleScenePlacement;

typedef struct TitleDrawCycleSceneRoot {
    u8 pad_000[0x40];
    TitleDrawCycleScenePlacement placements_040[3];
    u8 pad_094[0x34];
    Vec3f eye_0C8;
    f32 zoom_0D4;
    f32 lift_0D8;
    Vec3f target_0DC;
    u8 pad_0E8[0xE];
    u16 selected_0F6;
    u8 kinds_0F8[8];
    f32 fade_100;
    u8 pad_104[0x1B4];
    TitleDrawCycleSceneTweenPair tweens_2B8;
    TitleDrawCycleSceneEntryTable *table_358;
} TitleDrawCycleSceneRoot;

typedef struct ScalarTween {
    u32 active;
    f32 start;
    u8 pad_08[0xC];
    f32 end;
    u8 pad_18[0xC];
    f32 step;
    f32 field_28;
    f32 field_2C;
    f32 field_30;
    f32 current;
    u8 pad_38[0xC];
    u32 duration;
    u32 elapsed;
    s32 delay;
} ScalarTween;

typedef struct TweenPair {
    TitleDrawCycleSceneVectorTween vector;
    ScalarTween scalar;
} TweenPair;

typedef struct CycleState {
    u8 pad_00[0xF4];
    u16 mode;
    u8 pad_F6[2];
    u8 current;
    u8 next;
    s16 timer;
    u8 pad_FC[4];
    f32 progress;
    u8 pad_104[0x1B4];
    TweenPair tweens;
} CycleState;

typedef struct TitleScreenTeardownModelOwner {
    u8 pad_00[0x20];
    GuestPtr model_20;
} TitleScreenTeardownModelOwner;

typedef struct TitleScreenTeardownResource {
    u8 pad_00[0x04];
    GuestPtr field_04;
} TitleScreenTeardownResource;

typedef struct TitleScreenTeardownArrayEntry {
    u8 pad_00[0x14];
    GuestPtr resource_14;
    u8 pad_18[0x50];
} TitleScreenTeardownArrayEntry;

typedef struct TitleScreenTeardownMainState {
    u8 pad_00[0x358];
    TitleScreenTeardownResource *list_358;
    TitleScreenTeardownResource *single_35c;
} TitleScreenTeardownMainState;

typedef struct TextureOwner {
    u8 pad_00[0x20];
    GuestPtr textures_20;
} TextureOwner;

typedef struct Model {
    GuestPtr mesh_00;
    u8 pad_04[4];
    u8 textures_08[1];
} Model;

typedef struct Entry {
    u8 pad_00[0x14];
    GuestPtr holder_14;
    u8 pad_18[0x50];
} Entry;

typedef struct TitleScene {
    u8 pad_00[4];
    TitleDrawCycleScenePlacement placements_04[3];
    u8 pad_58[0x34];
} TitleScene;

typedef struct TitleCycle {
    u16 mode_00;
    u16 selected_02;
    u8 current_04;
    u8 next_05;
    s16 timer_06;
    u8 pad_08[4];
    f32 progress_0C;
    u8 pad_10[4];
    u32 field_14;
    u32 field_18;
    u8 flags_1C;
    u8 pad_1D[0x17];
} TitleCycle;

typedef struct TitleAnimation {
    TitleDrawCycleSceneScalarTween slots[5];
    TitleDrawCycleSceneTweenPair tweens;
} TitleAnimation;

typedef struct TitleState {
    u8 pad_00[2];
    u8 field_02;
    u8 pad_03[5];
    f32 field_08;
    s32 field_0C;
    f32 field_10;
    s32 field_14;
    s8 kind_18;
    u8 pad_19[0x1B];
    f32 field_34;
    s8 page_38;
    u8 pad_39[3];
    TitleScene scene_3C;
    Vec3f eye_C8;
    f32 zoom_D4;
    f32 lift_D8;
    Vec3f target_DC;
    Vec3f scale_E8;
    TitleCycle cycle_F4;
    TitleAnimation animation_128;
    TitleDrawCycleSceneEntryTable *table_358;
    SpriteModel *single_35C;
} TitleState;

typedef struct TitleReleaseBootModelsInner {
    char pad_00[0x20];
    GuestPtr value_20;
} TitleReleaseBootModelsInner;

typedef struct TitleReleaseBootModelsObject {
    char pad_00[4];
    GuestPtr inner_04;
} TitleReleaseBootModelsObject;

typedef struct TitleBootScreenWaitLoadResource {
    u8 pad_00[0x04];
    GuestPtr owner_04;
} TitleBootScreenWaitLoadResource;

typedef struct TitleBootScreenWaitLoadTransform {
    u8 pad_00[0x14];
    f32 field_14;
} TitleBootScreenWaitLoadTransform;

_Static_assert(sizeof(TitleMovieStateAdvanceOrLeaveHolder) == 0x24, "the model record's texture list word is at +0x20");
_Static_assert(sizeof(TitleMovieStateAdvanceOrLeaveOwner) == 8, "the model file's record word is at +0x4");
_Static_assert(sizeof(TitleMovieStateRunMenuResource) == 0x24, "the model record's texture list word is at +0x20");
_Static_assert(sizeof(TitleMovieStateRunMenuHolder) == 8, "the model file's record word is at +0x4");
_Static_assert(sizeof(TitleMovieStateFadeListHolder) == 8, "the model file's record word is at +0x4");
_Static_assert(sizeof(TitleSubmitSpriteResource) == 0x24, "the model record's texture list word is at +0x20");
_Static_assert(sizeof(TitleSubmitSpriteHolder) == 8, "the model file's record word is at +0x4");
_Static_assert(sizeof(TitleDrawCycleSceneEntry) == 0x68, "model records are 0x68 bytes");
_Static_assert(sizeof(TitleScreenTeardownModelOwner) == 0x24, "the model record's texture list word is at +0x20");
_Static_assert(sizeof(TitleScreenTeardownResource) == 8, "the record word and the first list item are at +0x4");
_Static_assert(sizeof(TitleScreenTeardownArrayEntry) == 0x68, "model records are 0x68 bytes");
_Static_assert(sizeof(TextureOwner) == 0x24, "the model record's texture list word is at +0x20");
_Static_assert(sizeof(Entry) == 0x68, "model records are 0x68 bytes");
_Static_assert(sizeof(TitleReleaseBootModelsInner) == 0x24, "the model record's texture list word is at +0x20");
_Static_assert(sizeof(TitleReleaseBootModelsObject) == 8, "the model file's record word is at +0x4");
_Static_assert(sizeof(TitleBootScreenWaitLoadResource) == 8, "the model file's record word is at +0x4");

extern u8 title_front_state15_storage_screen_stage_name[];
extern const char title_music_path[];
extern char title_leave_with_script_9724_stage_name[];
extern char title_leave_with_script_9730_stage_name[];
extern char title_state2_load_boot_models_path1[];
extern char title_state2_load_boot_models_path2[];
extern u8 title_sprite_data[];
extern TitleStartFadeListList title_start_group;
extern TitleBootScreenWaitLoadTransform title_boot_timer_logo;
extern TitleBootScreenWaitLoadTransform title_boot_load_logo;
extern char boot_screen_quad[];
extern f32 title_day_night_keys[][5];
extern void (*title_front_states[])(void);
extern u8 field_persistent_state[];
extern u32 event_flag_bits[];
extern CameraView camera_view;
extern char title_boot_draw_context[];
extern float fog_near;
extern float fog_far;
extern s32 field_leave_to_title;
extern s32 screen_fading;
extern s32 field_stage_requested;
extern s32 lbl_80347818;
extern s32 title_boot_screen_count;
extern s32 title_fade_mode;
extern u32 title_fade_tick;
extern s32 title_aram_fill_state;
extern s32 title_leaving;
extern s32 title_after_ending;
extern u32 title_stream_handle;
extern u32 title_start_sound_handle;
extern s32 title_music_failed;
extern u32 title_stream_milliseconds;
extern u32 title_stream_start_tick;
extern s32 title_startup_result;
extern TitleMovieStateAdvanceOrLeaveMainState *title_screen_root;
extern TitleReleaseBootModelsObject *warning_screen_model;
extern TitleBootScreenWaitLoadResource* boot_screen_model;
extern s32 title_front_last_state;

extern u32 OSGetTick(void);
extern void warp_request_stage(void *route_name);
extern void memory_card_service_channel(void);
extern void memory_card_unmount_both(void);
extern void memory_card_clear_channel_flags(void);
extern void draw_context_pop(char* destination);
extern void draw_context_push(char* source);
extern void draw_context_fill_defaults(s32 mode, char* record);
extern void flags_clear_all(void);
extern void fade_start_from_black(f32 value);
extern void fade_start_to_black(f32 value);
extern void fade_clear_now(void);
extern void fade_set_black_now(void);
extern void fade_request_step_flag(void);
extern void fade_restart_with_idle_dimmer(void);
extern void render_flags_clear_extra(void);
extern void render_flags_set_extra(int value);
extern void disc_error_clear_latch(void);
extern s32 disc_error_read_latch(void);
extern void sprite_group_emit_to_ring_logo(void *text, s32 state_flags, u32 mode, f32 value0, f32 value1, f32 value2, f32 value3, f32 value4, f32 value5, void *resource);
extern void controller_store_flag_word(s32 value);
extern void stepped_values_advance_four(TitleMovieStateAdvanceOrLeaveSlot *slot);
extern void stepped_values_start_four(TitleDrawCycleSceneVectorTween *, u32, s32, f32, f32, f32, f32, f32, f32, f32, f32);
extern void stepped_values_start_one(TitleMovieStateAdvanceOrLeaveSlot *record, u32 duration, s32 delay, f32 first, f32 second);
extern void startup_task_make(void);
extern s32 startup_sequence_result(void);
extern void title_menu_request_end(void);
extern void title_menu_make_task(void);
extern s32 title_menu_choice(void);
extern void scene_light_set_defaults(void);
extern TitleDrawCycleSceneEntryTable *model_file_load_and_relocate(const char *name);
extern SpriteModel *model_load_with_textures(const char *name);
extern void boot_store_three_words(u32 red, u32 green, u32 blue);
extern void main_mode_enter(s32 index);
extern void* words_clear_block(void *dst, s32 size);
extern void arena_free_list0_clone(void *resource);
extern void *arena_allocate_tracked(u32 size);
extern void arena_free_all_list0_clone(void);
extern s32 font_is_loaded(void);
extern void text_reset_display_state(void);
extern s32 font_loader_step(void);
extern void growth_tables_load(void);
extern void script_set_variable15(s32 value);
extern u32 audio_stream_request_mode1(u32 mode, u32 rate, u32 channels, u32 unused3, u32 unused4, u32 unused5, const char *path, u32 size);
extern void audio_stream_start_by_handle(u32 object);
extern s32 sound_handle_is_playing(u32 object);
extern void sound_handle_stop_fading(u32 object, s32 mode);
extern void sound_request_stop_by_id(u32 id);
extern s32 sound_effect_play(s32 first, s32 second, s32 third);
extern void sound_bank_load_and_wait(const char *name);
extern void task_reset_with_layer_task(void);
extern void task_run_scheduler_pass(void);
extern void texture_cache_release_list(void *model, int value);
extern s32 texture_cache_register_list(void *table);
extern void texture_cache_reset(s32 unused);
extern void play_time_reset(void);
extern s32 party_add_member_with_defaults(s32 value);
extern char *skies_start_scene_take(void);  /* --start-scene (docs/start-scene.md) */
extern int skies_start_scene_pending(void);
extern s32 aram_cache_fill_step(s32* state);
extern s32 storage_screen_run_frame(void);
extern void storage_screen_clear_record(void);
extern void camera_reset_view_from_eye(void *camera);
extern void camera_set_default_projection(void);
extern void camera_reset_module(void);
extern void light_bank1_to_view_space(void);
extern void chunk_cpu_draw_tree_effect(void *mesh);
extern void chunk_cpu_set_four_values(TitleDrawCycleSceneColor *color);
extern void chunk_cpu_set_forced_strip_flags(s32 first, s32 second);
extern void chunk_cpu_set_control_flags(s32 value);
extern void light_bank2_to_view_space(void);
extern void render_camera_clear_view_slot(void);
extern void render_camera_set_defaults(char* camera);
extern void primitive_coloured_strip_2d(char* vertices, s32 count, s32 enabled);
extern void render_matrix_rotate_zyx(void *matrix, s32 x, s32 y, s32 z);
extern void render_matrix_scale(s32 matrix, f32 x, f32 y, f32 z);
extern void render_matrix_translate(void *matrix, f32 x, f32 y, f32 z);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void render_set_blend_side(s32 index, s32 value);
extern void render_set_texture_filter(s32 value_wide);
extern void render_set_depth_test(s32 enabled, s32 mode, s32 update);
extern void render_texture_select_list(void *texture);
extern void view_set_near_far(float near, float far);
extern void simple_light2_set_colour(f32 x, f32 y, f32 z);
extern void simple_light2_set_gains(f32 zoom, f32 lift);
extern void simple_light2_set_direction(f32 x, f32 y, f32 z);
extern void *memset(void *destination, int value, u32 size);

void title_front_run_frame(void);
void title_front_reset_state_words(void);
void title_front_state18_empty(void);
void title_front_state17_wait_startup(void);
void title_front_state16_make_startup(void);
void title_front_state15_storage_screen(void);
void title_front_state14_clear_for_new_game(void);
void title_movie_state_advance_or_leave(void);
void title_movie_state_run_menu(void);
void title_movie_state_fade_list(void);
void title_movie_state_restart_music(void);
s32 title_start_fade_list(void);
f32 title_submit_sprite(void *list, f32 first, f32 second, f32 third, f32 fourth, u32 flags, u32 mode);
void title_draw_cycle_scene(void);
void title_day_night_cycle(CycleState *state);
void title_screen_teardown(void);
void title_screen_setup(void);
void title_leave_with_script_9724(void);
void title_leave_with_script_9730(void);
void title_release_boot_models(void);
void title_enter_state6(void);
void title_boot_screen_wait_load(void);
void title_boot_screen_wait_timer(void);
void title_state2_load_boot_models(void);
void title_state1_choose_screens(void);
void title_state0_reset_subsystems(void);
s32 title_front_fade_screen(s32* state, u32* counter, u32 limit);

extern int skies_scene_title_state(int state);
extern int skies_scene_skips_boot_screens(void);
extern void skies_new_game_plus_pick(int on); /* --new-game-plus (docs/new-game-plus.md) */
extern int skies_new_game_plus_taken(void);

/* --- 0x80228A20: run a frame of the title front end --- */

void title_front_run_frame(void) {
    s32 state = main_mode_states[MAIN_MODE_TITLE];

    if ((state >= 9) && (state <= 13)) {
        memory_card_service_channel();
    }

    if (title_front_last_state != main_mode_states[MAIN_MODE_TITLE]) {
        lbl_80347818 = 0;
    }

    state = main_mode_states[MAIN_MODE_TITLE];
    if (skies_scene_title_state(state)) { /* skies: --scene starts here (src/features/scenes) */
        return;
    }
    title_front_last_state = state;
    title_front_states[state]();
}

/* --- 0x80228A98: reset the front end's state words --- */

void title_front_reset_state_words(void) {
    title_front_last_state = -1;
    lbl_80347818 = 0;
    title_boot_screen_count = 0;
    title_leaving = 0;
    render_flags_clear_extra();
}

/* --- 0x80228AD0: empty state (18) --- */

/* Empty handler for route-warp state 18 (last entry of title_front_states). */
void title_front_state18_empty(void) {
}

/* --- 0x80228AD4: state 17: wait for the start-up task's result --- */

/* Mode-3 (title front end) state 17: waits for the bootstrap task's result
 * (-1 = pending). Result 1 goes to the title screen (state 9); any other
 * result switches to main mode 6 via state 18. */
void title_front_state17_wait_startup(void) {
    s32 result = startup_sequence_result();
    title_startup_result = result;

    if (result != -1) {
        if (result == 1) {
            main_mode_states[MAIN_MODE_TITLE] = 9; /* title screen setup, title_screen_setup */
        } else if (skies_new_game_plus_taken()) { /* skies: --new-game-plus, on to a new game */
            main_mode_states[MAIN_MODE_TITLE] = 0xE;
        } else {
            main_mode_states[MAIN_MODE_TITLE] = 0x12; /* idle state title_front_state18_empty */
            main_mode_enter(6); /* select main mode 6 */
        }

        task_run_scheduler_pass();
        task_run_scheduler_pass();
    }

    task_run_scheduler_pass();
}

/* --- 0x80228B40: state 16: make the start-up task --- */

/* Mode-3 state 16: create the bootstrap task, run one task-list pass and
 * move to state 17 (title_front_state17_wait_startup), which waits for its result. */
void title_front_state16_make_startup(void) {
    startup_task_make();
    task_run_scheduler_pass();
    main_mode_states[MAIN_MODE_TITLE] = 0x11;
}

/* --- 0x80228B74: state 15: run the storage screen and act on its result --- */

void title_front_state15_storage_screen(void)
{
    switch (storage_screen_run_frame()) {
    case 0:
        play_time_reset();
        warp_request_stage(title_front_state15_storage_screen_stage_name);
        main_mode_enter(6);
        break;
    case 1:
        fade_restart_with_idle_dimmer();
        main_mode_states[MAIN_MODE_TITLE] = 2;
        break;
    case 2:
        break;
    }

    task_run_scheduler_pass();
}

extern void skies_dialogue_log_clear(void); /* --dialogue-log (docs/dialogue-log.md) */
extern void skies_new_game_plus_begin(void);

/* --- 0x80228BE4: state 14: clear the game for a new game --- */

/* Mode-3 state 14: clear the script flag tables and progress data, set the
 * new-game flags, reset the storage-menu block and enter state 15 (the
 * memory-card screen, title_front_state15_storage_screen -> storage_screen_run_frame). */
void title_front_state14_clear_for_new_game(void) {
    u32 *event_flags;

    skies_dialogue_log_clear(); /* skies: --dialogue-log, a New Game's log starts empty */
    flags_clear_all();
    growth_tables_load();
    words_clear_block(field_persistent_state, 0xCC0);
    script_set_variable15(0);

    event_flags = event_flag_bits;
    field_stage_requested = 1;
    event_flags[0x22] |= 0x20; /* byte offset +0x88 of the flag table */

    storage_screen_clear_record();
    skies_new_game_plus_begin(); /* skies: --new-game-plus, what the finished game hands over */
    main_mode_states[MAIN_MODE_TITLE] = 0xF;
}

/* --- 0x80228C50: title movie-screen state: draw the panels, then advance or leave the title --- */

/*
 * Departure from the decomp: the model file keeps its retail layout,
 * as the model relocation (model_load_relocate_mld) leaves it, so the header's record word at
 * +0x4 and the first record's texture list word at +0x20 hold guest addresses
 * (guest.h) and are read through HOST().
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Draws the scene and the title panels; when the fade (title_front_fade_screen) ends,
 * stops the music (sound_request_stop_by_id), tears the title down (title_screen_teardown) and enters mode
 * 2, 0xE or 0x10 by the menu result.
 */

static inline void update_items(void)
{
    s32 i;

    for (i = 0; i < 5; i++) {
        stepped_values_advance_four(&title_screen_root->slots_128[i]);
    }
}

static inline void draw_panels(void)
{
    u8 *table = title_sprite_data;
    TitleMovieStateAdvanceOrLeaveSlot *slots;
    int skies_pin;

    title_draw_cycle_scene();
    slots = title_screen_root->slots_128;
    update_items();
    sprite_group_emit_to_ring_logo(table + 0x138, 0, 0, 1.0f, 1.0f, 99.99f, 0.0f,
                1.0f, slots[0].value_34, HOST(((TitleMovieStateAdvanceOrLeaveHolder *)HOST(title_screen_root->owner_35C->holder_04))->resource_20));
    /* skies: --widescreen, the copyright line goes to the wide frame's bottom right. Retail
     * then draws a third list, +0x4F8 ("Licensed by Nintendo"); the port leaves it out
     * (docs/title-logo.md). */
    skies_pin = skies_widescreen_pin(SKIES_PIN_RIGHT);
    sprite_group_emit_to_ring_logo(table + 0x228, 0, 0, 1.0f, 1.0f, 100.04f, 0.0f,
                1.0f, slots[4].value_34, HOST(((TitleMovieStateAdvanceOrLeaveHolder *)HOST(title_screen_root->owner_35C->holder_04))->resource_20));
    skies_widescreen_pin(skies_pin);
}

/*
 * title_movie_state_advance_or_leave: a title movie-screen state.
 *
 * Game: draws the title scene and its panels (logo, copyright line) until the fade ends, then leaves the title by the menu's choice.
 * In: none (the title root title_screen_root and its fade slots).
 * Out: nothing.
 * Side effects: draws; at the fade's end stops the music, tears the title down and sets the main mode. With --widescreen the copyright line (the second
 *   panel) is drawn at the wide frame's bottom right; the logo stays centred
 *   (skies_widescreen_pin; port only, off by default). Host: retail's third panel, "Licensed
 *   by Nintendo" (title_sprite_data +0x4F8), is not drawn (docs/title-logo.md).
 * Confirmed: read from the code and the decompiled source; the copyright's place from captures
 *   of the title (opening 1160-1440) at 4:3, 16:9, 21:9 and 32:9 (2026-11-24,
 *   docs/widescreen.md); the third panel's text from captures of frame 4620 from boot
 *   with and without it (2026-12-10).
 */
void title_movie_state_advance_or_leave(void)
{

    draw_panels();
    if (title_front_fade_screen(&title_fade_mode, &title_fade_tick, 0) != 0) {
        sound_request_stop_by_id(title_stream_handle);
        title_screen_teardown();
        skies_new_game_plus_pick(title_screen_root->kind_18 == 2); /* skies: --new-game-plus */
        switch (title_screen_root->kind_18) {
        case 'w':
            main_mode_states[MAIN_MODE_TITLE] = 2;
            break;
        case 0:
        default:
            controller_store_flag_word(1);
            main_mode_states[MAIN_MODE_TITLE] = 0xE;
            break;
        case 2: /* skies: --new-game-plus, the load screen picks the save to start from */
        case 1:
            controller_store_flag_word(1);
            main_mode_states[MAIN_MODE_TITLE] = 0x10;
            break;
        }
    }
}

/* --- 0x80228E00: title movie-screen state: draw the panels and run the title menu --- */

/*
 * Departure from the decomp: the model file keeps its retail layout, as the
 * model relocation (model_load_relocate_mld) leaves it, so the header's record word at +0x4 and
 * the first record's texture list word at +0x20 hold guest addresses (guest.h) and
 * are read through HOST().
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * The music stream handle title_stream_handle is the 4-byte u32 the other title units
 * (title_screen_setup, title_movie_state_fade_list, title_movie_state_restart_music) declare, and the stream path reaches
 * audio_stream_request_mode1 as a pointer, as title_screen_setup passes it; the decomp unit declared the
 * handle `void *` and cast both to u32. Built from the busclock-transformed source.
 *
 * Draws the scene and the title panels. When the music has run out it fades
 * out to title state 0xD; otherwise it restarts the stream ("/sound/m02s.p16")
 * after a second of silence, runs the title menu (title_menu_choice) and on a choice
 * fades out to state 0xD.
 */

static inline void title_movie_state_run_menu_draw_panels(void) {
    u8 *base;
    TitleMovieStateRunMenuSlot *slots;
    int skies_pin;

    base = title_sprite_data;
    title_draw_cycle_scene();
    slots = (*(TitleMovieStateRunMenuRoot * *)&title_screen_root)->slots_128;
    update_items();

    sprite_group_emit_to_ring_logo(base + 0x138, 0, 0, 1.0f, 1.0f,
                99.99f, 0.0f, 1.0f, slots[0].value_34,
                HOST(((TitleMovieStateRunMenuResource *)HOST((*(TitleMovieStateRunMenuRoot * *)&title_screen_root)->holder->resource))->field_20));
    /* skies: --widescreen, the copyright line goes to the wide frame's bottom right. Retail
     * then draws a third list, +0x4F8 ("Licensed by Nintendo"); the port leaves it out
     * (docs/title-logo.md). */
    skies_pin = skies_widescreen_pin(SKIES_PIN_RIGHT);
    sprite_group_emit_to_ring_logo(base + 0x228, 0, 0, 1.0f, 1.0f,
                100.04f, 0.0f, 1.0f, slots[4].value_34,
                HOST(((TitleMovieStateRunMenuResource *)HOST((*(TitleMovieStateRunMenuRoot * *)&title_screen_root)->holder->resource))->field_20));
    skies_widescreen_pin(skies_pin);

}

/*
 * title_movie_state_run_menu: a title movie-screen state.
 *
 * Game: draws the title scene and its panels and runs the title menu (New Game, Continue); restarts the music after a second of silence.
 * In: none (the title root title_screen_root and its fade slots).
 * Out: nothing.
 * Side effects: draws; on a choice starts the fade to state 0xD. With --widescreen the copyright line (the second
 *   panel) is drawn at the wide frame's bottom right; the logo stays centred
 *   (skies_widescreen_pin; port only, off by default). Host: retail's third panel, "Licensed
 *   by Nintendo" (title_sprite_data +0x4F8), is not drawn (docs/title-logo.md).
 * Confirmed: read from the code and the decompiled source; the copyright's place from captures
 *   of the title (opening 1160-1440) at 4:3, 16:9, 21:9 and 32:9 (2026-11-24,
 *   docs/widescreen.md); the third panel's text from captures of frame 4620 from boot
 *   with and without it (2026-12-10).
 */
void title_movie_state_run_menu(void) {
    s32 ready;
    u32 now;
    u32 bus_clock;
    s8 result;

    title_movie_state_run_menu_draw_panels();
    task_run_scheduler_pass();
    ready = (title_stream_milliseconds > 0x1686B) ? sound_handle_is_playing(title_stream_handle) : 1;
    if (ready == 0) {
        main_mode_states[MAIN_MODE_TITLE] = 0xD;
        fade_clear_now();
        fade_start_to_black(15.0f);
        title_fade_mode = 3;
        title_fade_tick = 0;
        task_run_scheduler_pass();

        ready = (title_stream_milliseconds > 0x1686B) ? sound_handle_is_playing(title_stream_handle) : 1;
        if (ready != 0) {
            sound_handle_stop_fading(title_stream_handle, 0x1A);
        }
        title_menu_request_end();
        task_run_scheduler_pass();
        task_run_scheduler_pass();
        task_run_scheduler_pass();
        (*(TitleMovieStateRunMenuRoot * *)&title_screen_root)->result_18 = 0x77;
        return;
    }

    now = OSGetTick();
    bus_clock = (SKIES_BUS_CLOCK >> 2) / 1000;
    title_stream_milliseconds = (now - title_stream_start_tick) / bus_clock;
    if (title_stream_milliseconds < 0x1686B && title_stream_milliseconds > 1000) {
        if (sound_handle_is_playing(title_stream_handle) == 0) {
            title_stream_start_tick = OSGetTick();
            title_stream_milliseconds = 0;
            title_stream_handle = audio_stream_request_mode1(1, 0xAC44, 2, 0, 0, 0,
                                       title_music_path, 0x3C000);
            if (title_stream_handle != 0) {
                audio_stream_start_by_handle(title_stream_handle);
            } else {
                title_music_failed = -1;
            }
        }
    }

    result = (s8)title_menu_choice();
    (*(TitleMovieStateRunMenuRoot * *)&title_screen_root)->result_18 = result;
    if (result >= 0) {
        main_mode_states[MAIN_MODE_TITLE] = 0xD;
        fade_clear_now();
        fade_start_to_black(15.0f);
        title_fade_mode = 3;
        title_fade_tick = 0;
        task_run_scheduler_pass();

        ready = (title_stream_milliseconds > 0x1686B) ? sound_handle_is_playing(title_stream_handle) : 1;
        if (ready != 0) {
            sound_handle_stop_fading(title_stream_handle, 0x1A);
        }
    } else if ((*(TitleMovieStateRunMenuRoot * *)&title_screen_root)->result_18 == -2) {
        (*(TitleMovieStateRunMenuRoot * *)&title_screen_root)->field_10C = 0;
    }
}

/* --- 0x80229124: title movie-screen state: draw the panels and the fade list --- */

#define OS_TIMER_CLOCK (SKIES_BUS_CLOCK / 4)

/*
 * Departure from the decomp: the model file keeps its retail layout, as the model
 * relocation (model_load_relocate_mld) leaves it, so the header's record word at +0x4 and the
 * first record's texture list word at +0x20 hold guest addresses (guest.h) and are
 * read through HOST().
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Built from the busclock-transformed source (decision 0004).
 *
 * Draws the scene, the title panels and the fade list (title_start_fade_list). When the
 * music has run out it fades out to title state 0xD; on controller flag 0x1000 it
 * opens state 0xC. It restarts the music stream after a second of silence.
 */

/* skies: __OSBusClock is SKIES_BUS_CLOCK */

static inline s32 title_movie_state_fade_list_stream_active(void)
{
    if (title_stream_milliseconds > 0x1686B) {
        return sound_handle_is_playing(title_stream_handle);
    }
    return 1;
}

static inline void title_movie_state_fade_list_draw_panels(void)
{
    TitleMovieStateFadeListScreen *screen = &(*(TitleMovieStateFadeListScreen *)&title_sprite_data);
    TitleMovieStateAdvanceOrLeaveSlot *slots;
    int skies_pin;

    title_draw_cycle_scene();
    slots = (*(TitleMovieStateFadeListRoot * *)&title_screen_root)->slots_128;
    update_items();
    sprite_group_emit_to_ring_logo(&screen->list_138, 0, 0, 1.0f, 1.0f, 99.99f, 0.0f,
                1.0f, slots[0].value_34,
                HOST(((TitleMovieStateRunMenuResource *)HOST((*(TitleMovieStateFadeListRoot * *)&title_screen_root)->holder_35C->resource_04))->field_20));
    /* skies: --widescreen, the copyright line goes to the wide frame's bottom right. Retail
     * then draws a third list, +0x4F8 ("Licensed by Nintendo"); the port leaves it out
     * (docs/title-logo.md). */
    skies_pin = skies_widescreen_pin(SKIES_PIN_RIGHT);
    sprite_group_emit_to_ring_logo(&screen->list_228, 0, 0, 1.0f, 1.0f, 100.04f, 0.0f,
                1.0f, slots[4].value_34,
                HOST(((TitleMovieStateRunMenuResource *)HOST((*(TitleMovieStateFadeListRoot * *)&title_screen_root)->holder_35C->resource_04))->field_20));
    skies_widescreen_pin(skies_pin);
}

/*
 * title_movie_state_fade_list: a title movie-screen state.
 *
 * Game: draws the title scene, its panels and the fade list (PRESS START); START opens the title menu.
 * In: none (the title root title_screen_root and its fade slots).
 * Out: nothing.
 * Side effects: draws; sets title states 0xC or 0xD; restarts the music. With --widescreen the copyright line (the second
 *   panel) is drawn at the wide frame's bottom right; the logo stays centred
 *   (skies_widescreen_pin; port only, off by default). Host: retail's third panel, "Licensed
 *   by Nintendo" (title_sprite_data +0x4F8), is not drawn (docs/title-logo.md).
 * Confirmed: read from the code and the decompiled source; the copyright's place from captures
 *   of the title (opening 1160-1440) at 4:3, 16:9, 21:9 and 32:9 (2026-11-24,
 *   docs/widescreen.md); the third panel's text from captures of frame 4620 from boot
 *   with and without it (2026-12-10).
 */
void title_movie_state_fade_list(void)
{
    u32 elapsed;
    u32 handle;

    title_movie_state_fade_list_draw_panels();
    title_start_fade_list();

    if (title_movie_state_fade_list_stream_active() == 0) {
        main_mode_states[MAIN_MODE_TITLE] = 0xD;
        fade_clear_now();
        fade_start_to_black(15.0f);
        title_fade_mode = 3;
        (*(s32 *)&title_fade_tick) = 0;
        task_run_scheduler_pass();
        if (title_movie_state_fade_list_stream_active() != 0) {
            sound_handle_stop_fading(title_stream_handle, 0x1A);
        }
        (*(TitleMovieStateFadeListRoot * *)&title_screen_root)->state_18 = 0x77;
    } else if (pad_record_table[0]->pressed & 0x1000) {
        main_mode_states[MAIN_MODE_TITLE] = 0xC;
        title_menu_make_task();
        (*(s32 *)&title_start_sound_handle) = sound_effect_play(0xE, 5, 1);
    }

    elapsed = (OSGetTick() - title_stream_start_tick) / (OS_TIMER_CLOCK / 1000);
    title_stream_milliseconds = elapsed;
    if (elapsed < 0x1686B && elapsed > 1000 && sound_handle_is_playing(title_stream_handle) == 0) {
        title_stream_start_tick = OSGetTick();
        title_stream_milliseconds = 0;
        handle = audio_stream_request_mode1(1, 0xAC44, 2, 0, 0, 0, title_music_path, 0x3C000);
        title_stream_handle = handle;
        if (handle != 0) {
            audio_stream_start_by_handle(handle);
        } else {
            title_music_failed = -1;
        }
    }
    task_run_scheduler_pass();

}

/* --- 0x802293E0: title movie-screen state: draw the panels and restart the title music --- */

/*
 * Departure from the decomp: the model file keeps its retail layout, as
 * the model relocation (model_load_relocate_mld) leaves it, so the header's record word at +0x4
 * and the first record's texture list word at +0x20 hold guest addresses (guest.h)
 * and are read through HOST().
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Built from the busclock-transformed source (decision 0004).
 *
 * Draws the scene and the title panels; when the fade list has no active slot
 * left (title_start_fade_list) it enters title state 0xB. It restarts the music stream after
 * a second of silence.
 */

/* skies: __OSBusClock is SKIES_BUS_CLOCK */

static inline void title_movie_state_restart_music_draw_panels(void)
{
    TitleMovieStateFadeListScreen *screen = &(*(TitleMovieStateFadeListScreen *)&title_sprite_data);
    TitleMovieStateAdvanceOrLeaveSlot *slots;
    int skies_pin;

    title_draw_cycle_scene();
    slots = (*(TitleMovieStateRestartMusicRoot * *)&title_screen_root)->slots_128;
    update_items();
    sprite_group_emit_to_ring_logo(&screen->list_138, 0, 0, 1.0f, 1.0f, 99.99f, 0.0f,
                1.0f, slots[0].value_34,
                HOST(((TitleMovieStateRunMenuResource *)HOST((*(TitleMovieStateRestartMusicRoot * *)&title_screen_root)->holder_35C->resource_04))->field_20));
    /* skies: --widescreen, the copyright line goes to the wide frame's bottom right. Retail
     * then draws a third list, +0x4F8 ("Licensed by Nintendo"); the port leaves it out
     * (docs/title-logo.md). */
    skies_pin = skies_widescreen_pin(SKIES_PIN_RIGHT);
    sprite_group_emit_to_ring_logo(&screen->list_228, 0, 0, 1.0f, 1.0f, 100.04f, 0.0f,
                1.0f, slots[4].value_34,
                HOST(((TitleMovieStateRunMenuResource *)HOST((*(TitleMovieStateRestartMusicRoot * *)&title_screen_root)->holder_35C->resource_04))->field_20));
    skies_widescreen_pin(skies_pin);
}

/*
 * title_movie_state_restart_music: a title movie-screen state.
 *
 * Game: draws the title scene and its panels while the fade list runs, then enters state 0xB.
 * In: none (the title root title_screen_root and its fade slots).
 * Out: nothing.
 * Side effects: draws; sets title state 0xB; restarts the music. With --widescreen the copyright line (the second
 *   panel) is drawn at the wide frame's bottom right; the logo stays centred
 *   (skies_widescreen_pin; port only, off by default). Host: retail's third panel, "Licensed
 *   by Nintendo" (title_sprite_data +0x4F8), is not drawn (docs/title-logo.md).
 * Confirmed: read from the code and the decompiled source; the copyright's place from captures
 *   of the title (opening 1160-1440) at 4:3, 16:9, 21:9 and 32:9 (2026-11-24,
 *   docs/widescreen.md); the third panel's text from captures of frame 4620 from boot
 *   with and without it (2026-12-10).
 */
void title_movie_state_restart_music(void)
{
    u32 elapsed;
    u32 handle;

    title_movie_state_restart_music_draw_panels();
    if (title_start_fade_list() != 0) {
        main_mode_states[MAIN_MODE_TITLE] = 0xB;
    }

    elapsed = (OSGetTick() - title_stream_start_tick) / (OS_TIMER_CLOCK / 1000);
    title_stream_milliseconds = elapsed;
    if (elapsed < 0x1686B && elapsed > 1000 && sound_handle_is_playing(title_stream_handle) == 0) {
        title_stream_start_tick = OSGetTick();
        title_stream_milliseconds = 0;
        handle = audio_stream_request_mode1(1, 0xAC44, 2, 0, 0, 0, title_music_path, 0x3C000);
        title_stream_handle = handle;
        if (handle != 0) {
            audio_stream_start_by_handle(handle);
        } else {
            title_music_failed = -1;
        }
    }
    task_run_scheduler_pass();
}

/* --- 0x802295D0: start the title fade list and count the active title slots --- */

/*
 * Departure from the decomp: the model file keeps its retail layout, as the model
 * relocation (model_load_relocate_mld) leaves it, so the header's record word at +0x4 and the
 * first record's texture list word at +0x20 hold guest addresses (guest.h) and are
 * read through HOST().
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Starts the fade list title_start_group (sprite_group_emit_to_ring_logo) with the title texture list,
 * marks the active slots when the first controller has flag 0x1000, and when no
 * slot is active starts slot 2's interpolation; returns whether it did.
 */

s32 title_start_fade_list(void)
{
    s32 started = 0;
    TitleStartFadeListRoot *root;
    s32 count;
    s32 i;

    title_start_group.limit_14 = 172.0f;
    sprite_group_emit_to_ring_logo(&title_start_group, 0, 0, 1.0f, 1.0f, 99.99f, 0.0f,
                1.0f, (*(TitleStartFadeListRoot * *)&title_screen_root)->slots_128[2].value_34,
                HOST(((TitleMovieStateRunMenuResource *)HOST((*(TitleStartFadeListRoot * *)&title_screen_root)->holder_35C->resource_04))->field_20));

    if ((pad_record_table[0]->pressed & 0x1000) != 0) {
        for (i = 0; i < 5; i++) {
            if (((*(TitleStartFadeListRoot * *)&title_screen_root)->slots_128[i].flags_00 & 1) != 0) {
                (*(TitleStartFadeListRoot * *)&title_screen_root)->slots_128[i].flags_00 |= 0x80;
            }
        }
    }

    root = (*(TitleStartFadeListRoot * *)&title_screen_root);
    count = 0;
    for (i = 0; i < 5; i++) {
        if ((root->slots_128[i].flags_00 & 1) != 0) {
            count++;
        }
    }

    if (count == 0) {
        stepped_values_start_one(&root->slots_128[2], 30, 20, 1.0f, 0.0f);
        started = 1;
        (*(TitleStartFadeListRoot * *)&title_screen_root)->slots_128[2].flags_00 |= 6;
    }

    return started;
}

/* --- 0x8022975C: submit one title sprite with the title texture list --- */

/*
 * Departure from the decomp: the model file keeps its retail layout, as the model relocation
 * (model_load_relocate_mld) leaves it, so the header's record word at +0x4 and the first
 * record's texture list word at +0x20 hold guest addresses (guest.h) and are read
 * through HOST().
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Submits the sprite list through sprite_group_emit_to_ring_logo with the title texture list and
 * returns `first` plus lbl_8034C65C.
 */

f32 title_submit_sprite(void *list, f32 first, f32 second, f32 third, f32 fourth,
                 u32 flags, u32 mode) {
    sprite_group_emit_to_ring_logo(list, flags, mode, 1.0f, 1.0f, first, second,
                third, fourth,
                HOST(((TitleSubmitSpriteResource *)HOST((*(TitleSubmitSpriteRoot * *)&title_screen_root)->holder->resource))->field_20));
    return 0.05f + first;
}

/* --- 0x802297C4: draw the title-cycle scene --- */

/*
 * Departure from the decomp: the model
 * file keeps its retail layout, as the model relocation (model_load_relocate_mld) leaves it, so
 * the header's record word (+0x4), a record's model list word (+0x14), the list's
 * first item and the model's mesh word (its Ninja chunk) hold guest addresses
 * (guest.h) and are read through HOST(). The title state stays a host-layout heap
 * record.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Advances the cycle state (title_day_night_cycle), sets the first camera and draws the two
 * selectable ship models (records kinds_0F8[1], kinds_0F8[0]: the selected one with
 * the fade colour and alternate blend and tex-coord modes) at their record
 * positions, each with its model's texture list (render_texture_select_list) and object tree
 * (chunk_cpu_draw_tree_effect). It then lifts the three placements, applies the tween pair to the
 * camera, sets the second camera and draws record 0's model at the three placements
 * (retail does not advance the entry).
 */

/* skies: the widest width factor (frame aspect over 4:3) the title's sky panels cover
 * as retail draws them: they end at about 1.95:1 (2108 of 2340 pixels at 2340x1080,
 * 2026-12-20), k 1.46; a little under it, so the widened panel overlaps the sides. */
#define TITLE_SKY_REACH 1.44f

/* The first model of a record's model list (+0x14). */
static inline TitleDrawCycleSceneModel *model_of(TitleDrawCycleSceneEntry *entry)
{
    return HOST(((TitleDrawCycleSceneModelHolder *)HOST(entry->holder_14))->model_04);
}

void title_draw_cycle_scene(void)
{
    TitleDrawCycleSceneColor base = { 0.0f, 0.0f, 0.0f, 0.0f };
    TitleDrawCycleSceneColor dim = { 0.0f, 0.0f, 0.0f, 0.0f };
    TitleDrawCycleSceneColor lit = { 0.0f, 0.0f, 0.0f, 0.0f };
    u8 *texture;
    u8 *mesh_data;
    TitleDrawCycleSceneEntry *entries;
    TitleDrawCycleSceneEntry *entry;
    u8 *data;
    TitleDrawCycleSceneTweenPair *tweens;
    s32 i;
    s32 offset;

    title_day_night_cycle((*(TitleDrawCycleSceneRoot * *)&title_screen_root));
    chunk_cpu_set_control_flags(0xB28);
    camera_view.position.x = 0.0f;
    camera_view.position.y = -15.63f;
    camera_view.position.z = 584.51f;
    camera_view.offset_0C.x = 0.0f;
    camera_view.offset_0C.y = -6.0f;
    camera_view.offset_0C.z = 1.0f;
    camera_reset_view_from_eye(&camera_view);

    for (i = 1; i >= 0; i--) {
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        entry = &((TitleDrawCycleSceneEntry *)HOST((*(TitleDrawCycleSceneRoot * *)&title_screen_root)->table_358->entries_04))[(*(TitleDrawCycleSceneRoot * *)&title_screen_root)->kinds_0F8[i]];
        texture = model_of(entry)->texture_08;
        mesh_data = ((TitleDrawCycleSceneMesh *)HOST(model_of(entry)->mesh_00))->data_08;
        render_camera_clear_view_slot();
        /* skies: --widescreen. The sky panel is flat and of fixed width under this fixed
         * camera, and reaches the frame's sides only up to about 1.95:1 (k 1.46): on a
         * 19.5:9 phone the sides showed the clear colour and the cloud floor behind it.
         * A wider frame stretches the panel in view space, about the screen's centre
         * (docs/widescreen.md, "The title's sky"); at 16:9 and below, and with the
         * option off, nothing changes. */
        if (skies_widescreen_factor() > TITLE_SKY_REACH) {
            render_matrix_scale(0, skies_widescreen_factor() / TITLE_SKY_REACH, 1.0f, 1.0f);
        }
        render_matrix_translate(0, entry->position_44.x, entry->position_44.y, entry->position_44.z + 1.0f);
        render_texture_select_list(texture);
        if (i == (*(TitleDrawCycleSceneRoot * *)&title_screen_root)->selected_0F6) {
            chunk_cpu_set_forced_strip_flags(-1, 0x900);
            render_set_blend_side(0, 10);
            render_set_blend_side(1, 10);
            lit.r = (*(TitleDrawCycleSceneRoot * *)&title_screen_root)->fade_100;
            chunk_cpu_set_four_values(&lit);
        } else {
            chunk_cpu_set_forced_strip_flags(-0x801, 0x100);
            render_set_blend_side(0, 8);
            render_set_blend_side(1, 6);
            chunk_cpu_set_four_values(&dim);
        }
        if (skies_scene_live == 0 ||
            skies_scene_take_chunks(mesh_data, SKIES_SCENE_CHUNKS_EFFECT, __builtin_return_address(0)) == 0) {
            chunk_cpu_draw_tree_effect(mesh_data); /* port: else the scene draws it (decision 0054) */
        }
        render_matrix_pop();
    }

    chunk_cpu_set_forced_strip_flags(-0x101, 0x800);
    chunk_cpu_set_four_values(&base);
    render_set_blend_side(0, 8);
    render_set_blend_side(1, 6);
    (*(TitleDrawCycleSceneRoot * *)&title_screen_root)->placements_040[0].position_0C.z += 1.0f;
    (*(TitleDrawCycleSceneRoot * *)&title_screen_root)->placements_040[1].position_0C.z += 1.0f;
    (*(TitleDrawCycleSceneRoot * *)&title_screen_root)->placements_040[2].position_0C.z += 1.0f;
    if (disc_error_read_latch() != 0) {
        (*(TitleDrawCycleSceneRoot * *)&title_screen_root)->placements_040[0].position_0C.z = -700.0f;
        (*(TitleDrawCycleSceneRoot * *)&title_screen_root)->placements_040[1].position_0C.z = -3100.0f;
        (*(TitleDrawCycleSceneRoot * *)&title_screen_root)->placements_040[2].position_0C.z = -5500.0f;
        disc_error_clear_latch();
    }
    tweens = &(*(TitleDrawCycleSceneRoot * *)&title_screen_root)->tweens_2B8;
    stepped_values_advance_four(&tweens->vector);
    (*(TitleDrawCycleSceneRoot * *)&title_screen_root)->lift_0D8 = tweens->vector.current[0];
    (*(TitleDrawCycleSceneRoot * *)&title_screen_root)->target_0DC.x = tweens->vector.current[1];
    (*(TitleDrawCycleSceneRoot * *)&title_screen_root)->target_0DC.y = tweens->vector.current[2];
    (*(TitleDrawCycleSceneRoot * *)&title_screen_root)->target_0DC.z = tweens->vector.current[3];
    stepped_values_advance_four(&tweens->scalar);
    (*(TitleDrawCycleSceneRoot * *)&title_screen_root)->zoom_0D4 = tweens->scalar.current;
    simple_light2_set_direction((*(TitleDrawCycleSceneRoot * *)&title_screen_root)->eye_0C8.x, (*(TitleDrawCycleSceneRoot * *)&title_screen_root)->eye_0C8.y, (*(TitleDrawCycleSceneRoot * *)&title_screen_root)->eye_0C8.z);
    simple_light2_set_gains((*(TitleDrawCycleSceneRoot * *)&title_screen_root)->zoom_0D4, (*(TitleDrawCycleSceneRoot * *)&title_screen_root)->lift_0D8);
    simple_light2_set_colour((*(TitleDrawCycleSceneRoot * *)&title_screen_root)->target_0DC.x, (*(TitleDrawCycleSceneRoot * *)&title_screen_root)->target_0DC.y, (*(TitleDrawCycleSceneRoot * *)&title_screen_root)->target_0DC.z);
    camera_view.position.x = 0.0f;
    camera_view.position.y = -113.63f;
    camera_view.position.z = 376.51f;
    camera_view.offset_0C.x = 0.0f;
    camera_view.offset_0C.y = 29.03f;
    camera_view.offset_0C.z = -574.0f;
    camera_view.angle_1A = 0x2AAA;
    camera_view.mode = 2;
    camera_reset_view_from_eye(&camera_view);
    render_set_depth_test(1, 7, 0);
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    entries = (TitleDrawCycleSceneEntry *)HOST((*(TitleDrawCycleSceneRoot * *)&title_screen_root)->table_358->entries_04);
    for (i = 0; i < 3; i++) {
        render_camera_clear_view_slot();
        render_matrix_translate(0, (*(TitleDrawCycleSceneRoot * *)&title_screen_root)->placements_040[i].position_0C.x, (*(TitleDrawCycleSceneRoot * *)&title_screen_root)->placements_040[i].position_0C.y,
                    (*(TitleDrawCycleSceneRoot * *)&title_screen_root)->placements_040[i].position_0C.z);
        render_matrix_rotate_zyx(0, (s32)(*(TitleDrawCycleSceneRoot * *)&title_screen_root)->placements_040[i].rotation_00.x, (s32)(*(TitleDrawCycleSceneRoot * *)&title_screen_root)->placements_040[i].rotation_00.y,
                    (s32)(*(TitleDrawCycleSceneRoot * *)&title_screen_root)->placements_040[i].rotation_00.z);
        render_matrix_scale(0, 1.0f, 1.0f, 1.0f);
        data = ((TitleDrawCycleSceneMesh *)HOST(model_of(entries)->mesh_00))->data_08;
        render_texture_select_list(model_of(entries)->texture_08);
        if (skies_scene_live == 0 ||
            skies_scene_take_chunks(data, SKIES_SCENE_CHUNKS_EFFECT, __builtin_return_address(0)) == 0) {
            chunk_cpu_draw_tree_effect(data); /* port: else the scene draws it (decision 0054) */
        }
    }
    render_matrix_pop();
    render_set_depth_test(1, 3, 1);
}

/* --- 0x80229BEC: title screen day, sunset, night and dawn cycle --- */

void title_day_night_cycle(CycleState *state)
{
    u32 limits[5] = {0, 780, 240, 780, 270};

    switch (state->mode) {
    case 0:
        if (state->timer < limits[state->next]) {
            state->timer++;
        } else {
            u32 index;
            TweenPair *pair;

            state->progress = 0.0f;
            state->current = state->next;
            if (state->next < 4) {
                state->next++;
            } else {
                state->next = 1;
            }
            state->timer = 0;
            state->mode = 1;
            pair = &state->tweens;
            index = (u8)(state->next - 1);
            stepped_values_start_four(&pair->vector, 200, 10,
                       pair->vector.current[0], pair->vector.current[1],
                       pair->vector.current[2], pair->vector.current[3],
                       title_day_night_keys[index][0], title_day_night_keys[index][1],
                       title_day_night_keys[index][2], title_day_night_keys[index][3]);
            stepped_values_start_one(&pair->scalar, 260, 30,
                       pair->scalar.current, title_day_night_keys[index][4]);
        }
        break;
    case 1:
        if (state->progress > -1.0f) {
            state->progress -= 0.005f;
        } else {
            state->mode = 0;
        }
        break;
    default:
        state->mode = 0;
        break;
    }
}

/* --- 0x80229D74: tear the title screen down --- */

/*
 * Departure from the decomp: the model
 * files keep their retail layout, as the model relocation (model_load_relocate_mld) leaves them,
 * so the header's record word (+0x4), a record's model list word (+0x14) and the
 * list's first item (also at +0x4) and the record's texture list word (+0x20) hold
 * guest addresses (guest.h) and are read through HOST(). The title state stays a
 * host-layout heap record.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Flushes three frames (task_run_scheduler_pass). When ts900000.mld is loaded, releases its
 * first record's textures (texture_cache_release_list), frees it (arena_free_list0_clone) and clears the slot.
 * Releases the texture list (+8 of the model wrapper) of each of title0.mld's five
 * records' first model, frees title0.mld and clears its slot, then retires the fade
 * task (fade_request_step_flag) and flushes six more frames.
 */

void title_screen_teardown(void) {
    u16 i;

    task_run_scheduler_pass();
    task_run_scheduler_pass();
    task_run_scheduler_pass();

    if ((*(TitleScreenTeardownMainState * *)&title_screen_root)->single_35c != 0) {
        texture_cache_release_list(
            HOST(((TitleScreenTeardownModelOwner *)HOST((*(TitleScreenTeardownMainState * *)&title_screen_root)->single_35c->field_04))->model_20),
            1);
        arena_free_list0_clone((*(TitleScreenTeardownMainState * *)&title_screen_root)->single_35c);
        (*(TitleScreenTeardownMainState * *)&title_screen_root)->single_35c = 0;
    }

    for (i = 0; i < 5; i++) {
        texture_cache_release_list(
            (u8 *)HOST(((TitleScreenTeardownResource *)HOST(
                ((TitleScreenTeardownArrayEntry *)HOST((*(TitleScreenTeardownMainState * *)&title_screen_root)->list_358->field_04))[i]
                    .resource_14))->field_04) + 8,
            1);
    }

    arena_free_list0_clone((*(TitleScreenTeardownMainState * *)&title_screen_root)->list_358);
    (*(TitleScreenTeardownMainState * *)&title_screen_root)->list_358 = 0;

    fade_request_step_flag();
    task_run_scheduler_pass();
    task_run_scheduler_pass();
    task_run_scheduler_pass();
    task_run_scheduler_pass();
    task_run_scheduler_pass();
    task_run_scheduler_pass();
}

/* --- 0x80229E54: title-screen setup --- */

/*
 * Departure from the decomp: the model files keep
 * their retail layout, as the model relocation (model_load_relocate_mld) leaves them, so the
 * header's record word (+0x4), a record's model list word (+0x14), the list's items
 * and the first record's texture list word (+0x20) hold guest addresses (guest.h) and
 * are read through HOST(). The title state stays a host-layout heap record.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Resets the frame state and fade, allocates the title state title_screen_root, loads
 * "/title/title0.mld" (model_file_load_and_relocate) and registers the texture list of each of its
 * five records' first model (texture_cache_register_list), clears and seeds the scene, cycle and
 * tweens, loads "/title/ts900000.mld" (model_load_with_textures) and registers its first record's
 * texture list, loads the title sound bank and starts the "/sound/m02s.p16" stream,
 * and enters mode 10.
 */

/* Title presets (writable .data): four targets plus a zoom per cycle step. */

/*
 * title_screen_setup: sets up the title screen.
 *
 * Game: the title screen after the attract sequence: its models, the title music bank and
 *   the m02 title stream.
 * In: none.
 * Out: nothing.
 * Side effects: resets the frame state and fade; allocates the title state title_screen_root;
 *   loads /title/title0.mld and /title/ts900000.mld and registers their texture lists
 *   (texture_cache_register_list); seeds the scene, cycle and tweens; loads the title sound bank, starts the
 *   /sound/m02s.p16 stream; enters mode 10.
 * Confirmed: the boot sequence plays to the title screen as in Dolphin, compared frame by
 *   frame (the development notes; the title stream loads, PRs #17 and #34); the title
 *   stream agreed with Dolphin's to 3 LSB index for index (the development notes, "Compare
 *   audio with Dolphin sample for sample").
 */
void title_screen_setup(void)
{
    TitleDrawCycleSceneTweenPair *tweens;
    u32 handle;
    s32 i;

    controller_store_flag_word(0);
    title_stream_milliseconds = 0;
    title_stream_start_tick = OSGetTick();
    fade_restart_with_idle_dimmer();
    fade_clear_now();
    fade_set_black_now();
    fade_start_from_black(15.0f);
    task_run_scheduler_pass();

    (*(TitleState * *)&title_screen_root) = arena_allocate_tracked(sizeof(TitleState));
    (*(TitleState * *)&title_screen_root)->field_02 = 0;
    memset(&(*(TitleState * *)&title_screen_root)->cycle_F4, 0, sizeof(TitleCycle));
    (*(TitleState * *)&title_screen_root)->table_358 = model_file_load_and_relocate("/title/title0.mld");
    for (i = 0; i < 5; i++) {
        texture_cache_register_list(((Model *)HOST(((TitleDrawCycleSceneModelHolder *)HOST(
            ((Entry *)HOST((*(TitleState * *)&title_screen_root)->table_358->entries_04))[i].holder_14))->model_04))->textures_08);
    }

    memset(&(*(TitleState * *)&title_screen_root)->scene_3C, 0, sizeof(TitleScene));
    memset(&(*(TitleState * *)&title_screen_root)->cycle_F4, 0, sizeof(TitleCycle));
    memset(&(*(TitleState * *)&title_screen_root)->animation_128, 0, sizeof(TitleAnimation));

    (*(TitleState * *)&title_screen_root)->scene_3C.placements_04[0].position_0C.z = -700.0f;
    (*(TitleState * *)&title_screen_root)->scene_3C.placements_04[1].position_0C.z = -3100.0f;
    (*(TitleState * *)&title_screen_root)->scene_3C.placements_04[2].position_0C.z = -5500.0f;
    (*(TitleState * *)&title_screen_root)->page_38 = 1;
    if ((*(TitleState * *)&title_screen_root)->page_38 < 0 || (*(TitleState * *)&title_screen_root)->page_38 > 4) {
        (*(TitleState * *)&title_screen_root)->page_38 = 1;
    }

    (*(TitleState * *)&title_screen_root)->cycle_F4.selected_02 = 0;
    (*(TitleState * *)&title_screen_root)->cycle_F4.current_04 = 4;
    (*(TitleState * *)&title_screen_root)->cycle_F4.next_05 = 1;
    (*(TitleState * *)&title_screen_root)->cycle_F4.progress_0C = -1.0f;
    (*(TitleState * *)&title_screen_root)->cycle_F4.field_14 = 0;
    (*(TitleState * *)&title_screen_root)->cycle_F4.field_18 = 0;

    tweens = &(*(TitleState * *)&title_screen_root)->animation_128.tweens;
    stepped_values_start_four(&tweens->vector, 1, 0, 1.0f, 0.0f, 0.0f, 0.0f,
                title_day_night_keys[0][0], title_day_night_keys[0][1],
                title_day_night_keys[0][2], title_day_night_keys[0][3]);
    stepped_values_advance_four(&tweens->vector);
    (*(TitleState * *)&title_screen_root)->lift_D8 = tweens->vector.current[0];
    (*(TitleState * *)&title_screen_root)->target_DC.x = tweens->vector.current[1];
    (*(TitleState * *)&title_screen_root)->target_DC.y = tweens->vector.current[2];
    (*(TitleState * *)&title_screen_root)->target_DC.z = tweens->vector.current[3];
    (*(TitleState * *)&title_screen_root)->scale_E8.x = 1.0f;
    (*(TitleState * *)&title_screen_root)->scale_E8.y = 1.0f;
    (*(TitleState * *)&title_screen_root)->scale_E8.z = 1.0f;
    stepped_values_start_one(&tweens->scalar, 1, 0, 1.0f, title_day_night_keys[0][4]);
    stepped_values_advance_four(&tweens->scalar);
    (*(TitleState * *)&title_screen_root)->zoom_D4 = tweens->scalar.current;

    (*(TitleState * *)&title_screen_root)->eye_C8.x = 0.0f;
    (*(TitleState * *)&title_screen_root)->eye_C8.y = 0.0f;
    (*(TitleState * *)&title_screen_root)->eye_C8.z = 1.0f;
    (*(TitleState * *)&title_screen_root)->field_08 = 1.0f;
    (*(TitleState * *)&title_screen_root)->field_0C = 1;
    (*(TitleState * *)&title_screen_root)->field_10 = 1.0f;
    (*(TitleState * *)&title_screen_root)->field_14 = 0;
    (*(TitleState * *)&title_screen_root)->field_34 = 0.0f;
    (*(TitleState * *)&title_screen_root)->kind_18 = -1;
    (*(TitleState * *)&title_screen_root)->cycle_F4.flags_1C = 0xFF;
    (*(TitleState * *)&title_screen_root)->cycle_F4.flags_1C &= ~2;
    (*(TitleState * *)&title_screen_root)->cycle_F4.timer_06 = 0;
    (*(TitleState * *)&title_screen_root)->cycle_F4.mode_00 = 0;

    stepped_values_start_one(&(*(TitleState * *)&title_screen_root)->animation_128.slots[0], 60, 180, 0.0f, 1.0f);
    stepped_values_start_one(&(*(TitleState * *)&title_screen_root)->animation_128.slots[1], 60, 300, 0.0f, 1.0f);
    stepped_values_start_one(&(*(TitleState * *)&title_screen_root)->animation_128.slots[2], 60, 360, 0.0f, 1.0f);
    stepped_values_start_one(&(*(TitleState * *)&title_screen_root)->animation_128.slots[3], 60, 300, 0.0f, 1.0f);
    stepped_values_start_one(&(*(TitleState * *)&title_screen_root)->animation_128.slots[4], 60, 300, 0.0f, 1.0f);

    camera_set_default_projection();
    (*(TitleState * *)&title_screen_root)->single_35C = model_load_with_textures("/title/ts900000.mld");
    texture_cache_register_list(HOST(((TextureOwner *)HOST((*(TitleState * *)&title_screen_root)->single_35C->records_04))->textures_20));
    sound_bank_load_and_wait("/sound/m5000000.mlt");
    handle = audio_stream_request_mode1(1, 0xAC44, 2, 0, 0, 0, "/sound/m02s.p16", 0x3C000);
    title_stream_handle = handle;
    if (handle != 0) {
        audio_stream_start_by_handle(handle);
    } else {
        title_music_failed = -1;
    }
    memory_card_clear_channel_flags();
    main_mode_states[MAIN_MODE_TITLE] = 10;
}

/*
 * skies: --start-scene (docs/start-scene.md). In place of the first demo the title plays, sets
 * up a new game as state 14 (title_front_state14_clear_for_new_game) and the storage screen's
 * New Game (state 15) do, puts Vyse in the party with his starting equipment, which the game's
 * own first scene does in its script, and warps to the scene. Returns 0, having done nothing,
 * when no scene was asked for (or it has been started already).
 */
static int title_start_chosen_scene(void) {
    char *scene = skies_start_scene_take();

    if (scene == 0) {
        return 0;
    }
    title_front_state14_clear_for_new_game();
    controller_store_flag_word(1);
    party_add_member_with_defaults(0);
    play_time_reset();
    title_leaving = 1; /* the title, if the game comes back to it, goes to its menu */
    warp_request_stage(scene);
    main_mode_enter(6);
    arena_free_all_list0_clone();
    disc_error_clear_latch();
    return 1;
}

/* --- 0x8022A25C: leave for main mode 6 with the script title_leave_with_script_9724_stage_name --- */

void title_leave_with_script_9724(void) {
    if (title_start_chosen_scene()) { /* skies: --start-scene */
        return;
    }
    title_leaving = 1;
    warp_request_stage(title_leave_with_script_9724_stage_name);
    main_mode_enter(6);
    arena_free_all_list0_clone();
    disc_error_clear_latch();
}

/* --- 0x8022A29C: leave for main mode 6 with the script title_leave_with_script_9730_stage_name --- */

void title_leave_with_script_9730(void) {
    if (title_start_chosen_scene()) { /* skies: --start-scene */
        return;
    }
    title_leaving = 1;
    warp_request_stage(title_leave_with_script_9730_stage_name);
    main_mode_enter(6);
    render_flags_set_extra(0x5000);
    arena_free_all_list0_clone();
    disc_error_clear_latch();
}

/* --- 0x8022A2E4: release the two boot-screen models and advance the title state --- */

/*
 * Departure from the decomp: the model file keeps its retail layout, as the model
 * relocation (model_load_relocate_mld) leaves it, so the header's record word at +0x4 and the
 * first record's texture list word at +0x20 hold guest addresses (guest.h) and are
 * read through HOST().
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * For boot_screen_model and warning_screen_model (ts900026.mld, warning.mld): releases the first
 * record's textures (texture_cache_release_list), frees the file (arena_free_list0_clone) and clears the
 * global; then runs memory_card_unmount_both and enters title state 7 or 8 by the parity of
 * title_boot_screen_count.
 */

void title_release_boot_models(void) {
    u32 count;
    u32 next;
    u32 state;

    texture_cache_release_list(HOST(((TitleReleaseBootModelsInner *)HOST((*(TitleReleaseBootModelsObject * *)&boot_screen_model)->inner_04))->value_20), 1);
    arena_free_list0_clone((*(TitleReleaseBootModelsObject * *)&boot_screen_model));
    (*(TitleReleaseBootModelsObject * *)&boot_screen_model) = 0;

    texture_cache_release_list(HOST(((TitleReleaseBootModelsInner *)HOST(warning_screen_model->inner_04))->value_20), 1);
    arena_free_list0_clone(warning_screen_model);
    warning_screen_model = 0;

    memory_card_unmount_both();
    count = (*(u32 *)&title_boot_screen_count);
    next = count + 1;
    state = (count & 1) + 7;
    (*(u32 *)&title_boot_screen_count) = next;
    main_mode_states[MAIN_MODE_TITLE] = state;
}

/* --- 0x8022A36C: enter state 6 with its timers cleared --- */

void title_enter_state6(void) {
    main_mode_states[MAIN_MODE_TITLE] = 6;
    title_fade_mode = 0;
    (*(int *)&title_fade_tick) = 0;
}

/* --- 0x8022A38C: draw the boot screen and wait for the load to finish --- */

/*
 * Departure from the decomp: the model file keeps its retail layout, as the model relocation
 * (model_load_relocate_mld) leaves it, so the header's record word at +0x4 and the first
 * record's texture list word at +0x20 hold guest addresses (guest.h) and are read
 * through HOST().
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Sets up the render state, draws the boot screen sprite from ts900026.mld's first
 * record's texture list (sprite_group_emit_to_ring_logo), and enters title state 5 once the timer
 * (title_front_fade_screen) and the pending load (aram_cache_fill_step) are both done.
 */

void title_boot_screen_wait_load(void) {
    TitleBootScreenWaitLoadTransform* transform;
    s32 ready;
    s32 zero;
    f32 value;

    primitive_coloured_strip_2d(boot_screen_quad, 4, 0);
    draw_context_push(title_boot_draw_context);
    render_set_texture_filter(0x2000);

    transform = &title_boot_load_logo;
    value = 1.0f;
    transform->field_14 = 37.0f;
    ((void (*)(TitleBootScreenWaitLoadTransform *, s32, s32, f32, f32, f32, f32, f32, f32, void *))sprite_group_emit_to_ring_logo)(transform, 0, 0, 1.1f,
                value, -1000.0f, 0.0f, value, value,
                HOST(((TitleScreenTeardownModelOwner *)HOST(boot_screen_model->owner_04))->model_20));

    draw_context_pop(title_boot_draw_context);
    ready = aram_cache_fill_step(&title_aram_fill_state);

    if ((title_front_fade_screen(&title_fade_mode, &title_fade_tick, 0x96) != 0) &&
        (ready != 0)) {
        zero = 0;
        main_mode_states[MAIN_MODE_TITLE] = 5;
        title_fade_mode = zero;
        title_fade_tick = zero;
    }
}

/* --- 0x8022A46C: draw the boot screen and wait for its timer --- */

/*
 * Departure from the decomp: the model file keeps its retail layout, as the model relocation
 * (model_load_relocate_mld) leaves it, so the header's record word at +0x4 and the first
 * record's texture list word at +0x20 hold guest addresses (guest.h) and are read
 * through HOST().
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Sets up the render state, draws the boot screen sprite from ts900026.mld's first
 * record's texture list (sprite_group_emit_to_ring_logo), and enters title state 4 once the timer
 * (title_front_fade_screen) and font_loader_step are both done.
 */

void title_boot_screen_wait_timer(void) {
    TitleBootScreenWaitLoadTransform* transform;
    s32 ready;
    s32 zero;
    f32 value;

    primitive_coloured_strip_2d(boot_screen_quad, 4, 0);
    draw_context_push(title_boot_draw_context);
    render_set_texture_filter(0x2000);

    transform = &title_boot_timer_logo;
    value = 1.0f;
    transform->field_14 = 140.0f;
    ((void (*)(TitleBootScreenWaitLoadTransform *, s32, s32, f32, f32, f32, f32, f32, f32, void *))sprite_group_emit_to_ring_logo)(transform, 0, 0, 1.1f,
                value, -1000.0f, 0.0f, value, value, HOST(((TitleScreenTeardownModelOwner *)HOST(boot_screen_model->owner_04))->model_20));

    draw_context_pop(title_boot_draw_context);
    ready = font_loader_step();

    if ((title_front_fade_screen(&title_fade_mode, &title_fade_tick, 0x96) != 0) &&
        (ready != 0)) {
        zero = 0;
        main_mode_states[MAIN_MODE_TITLE] = 4;
        title_fade_mode = zero;
        title_fade_tick = zero;
    }
}

/* --- 0x8022A548: title state 2: load the boot-screen models and register their textures --- */

/*
 * Departure from the decomp: the model file keeps its retail layout, as the model
 * relocation (model_load_relocate_mld) leaves it, so the header's record word at +0x4 and the
 * first record's texture list word at +0x20 hold guest addresses (guest.h).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Loads "/title/ts900026.mld" and "/title/warning.mld" (model_load_with_textures), keeps them in
 * boot_screen_model and warning_screen_model and registers each first record's texture list
 * (texture_cache_register_list); sets the fade colour to black (boot_store_three_words), resets the fade
 * (fade_restart_with_idle_dimmer, fade_clear_now) and enters title state 3 with the title_front_fade_screen phase
 * and counter cleared.
 */

/* Mode-3 state 2: load the two boot-screen models ("/title/ts900026.mld",
 * "/title/warning.mld"), register their textures, reset the fade and enter
 * state 3 with the title_front_fade_screen phase/counter cleared. */
void title_state2_load_boot_models(void) {
    TitleBootScreenWaitLoadResource* resource;
    s32 zero;

    resource = model_load_with_textures(title_state2_load_boot_models_path1);
    boot_screen_model = resource;
    texture_cache_register_list(HOST(((TitleScreenTeardownModelOwner*)HOST(resource->owner_04))->model_20));

    resource = model_load_with_textures(title_state2_load_boot_models_path2);
    (*(TitleBootScreenWaitLoadResource* *)&warning_screen_model) = resource;
    texture_cache_register_list(HOST(((TitleScreenTeardownModelOwner*)HOST(resource->owner_04))->model_20));

    boot_store_three_words(0xFF000000, 0xFF000000, 0xFF000000);
    fade_restart_with_idle_dimmer();
    fade_clear_now();

    zero = 0;
    main_mode_states[MAIN_MODE_TITLE] = 3; /* state 3: title_boot_screen_wait_timer */
    title_fade_mode = zero;
    (*(s32 *)&title_fade_tick) = zero;
}

/* --- 0x8022A5D0: state 1: choose the boot screens or the title screen --- */

/* Mode-3 state 1: after an ending go to the boot screens (2); if not ready
 * go to 2; after a script launched by state 7/8 go to the title screen (9);
 * otherwise alternate between the script states 7 and 8. */
void title_state1_choose_screens(void) {
    s32 zero;
    s32 value;

    render_flags_clear_extra();

    if (title_after_ending != 0) { /* set by the ending task ending_task_step */
        zero = 0;
        title_after_ending = zero;
        main_mode_states[MAIN_MODE_TITLE] = 2;
        title_boot_screen_count = zero;
        return;
    }

    if (font_is_loaded() == 0) { /* font_loader_state < 3 */
        main_mode_states[MAIN_MODE_TITLE] = 2;
        return;
    }

    if (title_leaving != 0) { /* a state-7/8 script has run */
        zero = 0;
        title_leaving = zero;
        main_mode_states[MAIN_MODE_TITLE] = 9;
        render_flags_clear_extra();
        return;
    }

    memory_card_unmount_both();
    value = title_boot_screen_count;
    main_mode_states[MAIN_MODE_TITLE] = (value & 1) + 7; /* 7: ME299A.SCT, 8: ME297A.SCT */
    title_boot_screen_count = value + 1;
}

/* --- 0x8022A68C: state 0: reset the subsystems for the front end --- */

/* Mode-3 state 0: reset the task, resource, camera, motion and display
 * subsystems for the front end, set the near/far planes (-1, -65535) and
 * enter state 1 (title_state1_choose_screens). */
void title_state0_reset_subsystems(void) {

    arena_free_all_list0_clone();
    task_reset_with_layer_task();
    texture_cache_reset(0x400);
    camera_reset_module();
    scene_light_set_defaults();
    boot_store_three_words(0xFF000000, 0xFF000000, 0xFF000000);
    render_camera_set_defaults(((char *)&camera_view));

    {
        float temp_f1 = -1.0f;
        float temp_f2 = -65535.0f;
        fog_near = temp_f1;
        fog_far = temp_f2;
        view_set_near_far(temp_f1, temp_f2);
    }

    draw_context_fill_defaults(1, title_boot_draw_context);
    text_reset_display_state();

    if (field_leave_to_title == 1) {
        field_leave_to_title = 0;
    }

    main_mode_states[MAIN_MODE_TITLE] = 1;
}

/* --- 0x8022A728: fade in, hold and fade out a front-end screen --- */

/* Per-frame fade helper for the front-end screens: fade in from black,
 * hold until *counter exceeds limit, fade out; returns 1 once the fade-out
 * has finished (and on every later call), else 0. */
s32 title_front_fade_screen(s32* state, u32* counter, u32 limit) {
    s32 result;
    s32 current;

    result = 0;
    current = *state;

    switch (current) {
    case 0: /* start: full black, then fade in (15.0) */
        *state = current + 1;
        fade_set_black_now();
        fade_start_from_black(15.0f);
        break;
    case 1: /* wait for the fade-in to finish */
        if (screen_fading != 1) {
            *state = current + 1;
        }
        break;
    case 2: /* hold for limit frames, then fade out */
        *counter = *counter + 1;
        if (*counter > limit || skies_start_scene_pending() ||
            skies_scene_skips_boot_screens()) { /* skies: --start-scene and --scene, no wait at the logos */
            {
                s32 next;
                f32 value;

                next = *state;
                value = 15.0f;
                *state = next + 1;
                fade_start_to_black(value);
            }
        }
        break;
    case 3: /* done once the fade-out has finished */
        if (screen_fading != 1) {
            result = 1;
        }
        break;
    }

    task_run_scheduler_pass();
    return result;
}
