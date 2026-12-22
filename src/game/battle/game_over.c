/*
 * game_over: the game-over prompt and the party portrait model task..
 */

#include "task.h"
#include "battle_stage_files.h"
#include "guest.h"
#include "battle_data.h"
#include "vec3f.h"
#include "portrait_model_file.h"
#include "sprite.h"

#include "language_text.h"

typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;
typedef unsigned short u16;

typedef struct BattleGameOverPromptPad {
    u8 pad_00[0x8];
    u32 held_08;
    u32 pressed_0C;
    u8 pad_10[0x14];
} BattleGameOverPromptPad;

typedef SkiesTask BattleGameOverPromptTask;

typedef struct BattleDrawSelectionBarVertex {
    f32 x;
    f32 y;
    f32 z;
    u32 color;
} BattleDrawSelectionBarVertex;

typedef struct BattleTaskListAnchorCallbackRecord {
    u8 pad0[0x18];
    u8 flags;
    u8 marker;
} BattleTaskListAnchorCallbackRecord;

typedef struct BattleTeardownState {
    u8 pad0[0x18];
    u8 flag;
} BattleTeardownState;

typedef struct BattlePortraitRequestShutdownState {
    u8 pad0[0x19];
    u8 state;
} BattlePortraitRequestShutdownState;

typedef struct BattlePortraitCreateTaskSlot {
    void* owner;
    void* entry;
    float time;
} BattlePortraitCreateTaskSlot;

typedef struct BattlePortraitTaskAnimation {
    u8 pad_00[0x4];
    u32 length_04;
} BattlePortraitTaskAnimation;

typedef struct BattlePortraitTaskEntry {
    void *model_00;
    BattlePortraitTaskAnimation *animation_04;
    void *handle_08;
    Vec3f position_0C;
    Vec3f rotation_18;
    Vec3f scale_24;
    u32 flag_30;
} BattlePortraitTaskEntry;

typedef struct BattlePortraitTaskSlot {
    u8 pad_00[0x4];
    GuestPtr data_04;
} BattlePortraitTaskSlot;

typedef struct BattlePortraitTaskNode {
    u8 pad_00[0x14];
    GuestPtr model_14;
    u8 pad_18[0x4];
    GuestPtr animation_1C;
    GuestPtr extra_20;
} BattlePortraitTaskNode;

typedef struct BattlePortraitTaskRoot {
    u8 pad_00[0x4];
    GuestPtr node_04;
} BattlePortraitTaskRoot;

typedef struct BattlePortraitTaskOwner {
    BattlePortraitTaskRoot *root_00;
    BattlePortraitTaskEntry *entry_04;
    f32 time_08;
} BattlePortraitTaskOwner;

typedef struct BattlePortraitTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0xA];
    BattlePortraitTaskOwner *owner_24;
} BattlePortraitTaskTask;

typedef struct BattlePortraitReleaseModelResource {
    char pad_0[0x20];
    GuestPtr model_20;
} BattlePortraitReleaseModelResource;

typedef struct BattlePortraitLoadModelResourceOwner {
    char pad_00[0x20];
    GuestPtr model_20;
} BattlePortraitLoadModelResourceOwner;

_Static_assert(sizeof(BattlePortraitCreateTaskSlot) == 0x18, "battle_portrait_task's owner block {root, entry, time} is 0x18 host bytes");
_Static_assert(__builtin_offsetof(BattlePortraitTaskNode, model_14) == 0x14, "model list at record +0x14 (model_data.h)");
_Static_assert(__builtin_offsetof(BattlePortraitTaskNode, animation_1C) == 0x1C, "chunk list at record +0x1C");
_Static_assert(__builtin_offsetof(BattlePortraitTaskNode, extra_20) == 0x20, "texture list at record +0x20");
_Static_assert(__builtin_offsetof(BattlePortraitReleaseModelResource, model_20) == 0x20, "texture list at record +0x20 (model_data.h)");
_Static_assert(__builtin_offsetof(BattlePortraitLoadModelResourceOwner, model_20) == 0x20, "texture list at record +0x20 (model_data.h)");

extern char battle_teardown_stage_name[];
extern void (*battle_phase_handlers[])(void);
extern BattleStageFiles battle_stage_files;
extern SkiesBattleMember *battle_members[];
extern BattleGameOverPromptPad pad_inputs[];
extern BattleTeardownState script_byte_variables;
extern s32 game_over_choice;
extern f32 battle_game_over_pulse_step;
extern f32 battle_game_over_pulse;
extern s32 battle_game_over_timer;
extern s32 game_over_prompt_state;
extern s32 battle_debug_bank_loaded;
extern BattleGameOverPromptTask *battle_task;
extern BattlePortraitTaskRoot *portrait_model_file;
extern void *portrait_task;
extern s32 boss_music_m0462_layout;
extern void *party_gauge_hud_task;
extern s32 battle_previous_selected_slot;
extern s32 battle_selected_slot;
extern s32 current_battle_phase_step;
extern s32 current_battle_phase;
extern u32 battle_win_music;
extern s16 battle_music_queue_active;
extern s16 battle_exit_route;
extern s32 debug_battle_mode;
extern s32 battle_mode_state;
extern s32 lbl_80347380;
extern s32 battle_bank_is_boss;
extern char battle_portrait_textures;
extern s32 screen_fading;
extern f32 fade_level;
extern s32 fade_toward_black;
extern s32 active_pad_index;
extern void* task_layer4;
extern s32 field_stage_requested;
extern s32 reset_in_progress;
extern s32 lbl_80347704;
extern char battle_disc_directory;

extern u32 OSGetTick(void);
extern void battle_camera_copy_target(Vec3f *dst);
extern void battle_camera_copy_eye(Vec3f *dst);
extern void battle_character_copy_rotation(Vec3f *output, s8 index);
extern void battle_character_local_position_to_world(Vec3f *output, s8 index);
extern void battle_gauge_request_shutdown(void);
extern void battle_music_step_queue_advance(void);
extern void battle_two_pass_reset(void);
extern void battle_setup_hook_empty(void);
extern void battle_frame_end(void);
extern void battle_resource_tables_reset(void);
extern void battle_field_state_reset(void);
extern void battle_main_create_task(void);
extern void battle_stage_load_and_init_states(void);
extern void battle_frame_run_tasks(void);
extern void battle_start_reset_subsystems(void);
extern void battle_stv_random_family_name(char *path);
extern void battle_stv_load_random_bank_sync(void);
extern void battle_field_bootstrap_state_reset(void);
extern int battle_main_always_ready(void);
extern void battle_setup_members_and_formation(void);
extern void battle_board_setup_grid_and_pieces(void);
extern void warp_request_stage(const char *script);
extern s8 field_pick_battle_bank(void);
extern void pad_rows_reset(void);
extern void draw_context_reset_stacks(void);
extern void fade_queue_overlay_quad(f32 alpha, f32 depth);
extern void fade_start_to_black(f32 value);
extern void fade_set_black_now(void);
extern void fade_request_step_flag(void);
extern void fade_restart_with_idle_dimmer(void);
extern void disc_change_directory(char*);
extern void battle_sprites_release(void);
extern void battle_sprites_load(void);
extern SpriteModel *model_load_from_aram_cache(int kind);
extern void boot_store_three_words(s32, s32, s32);
extern f32 screen_depth_map_range(f32 depth);
extern void main_mode_enter(int value);
extern void *texture_slot_acquire(void *manager, void *key, void *resource, void *other, void *point);
extern void texture_slot_manager_destroy(void *manager);
extern int texture_slot_manager_create(void *manager, int count);
extern void texture_slot_draw_model_with_motion(int field_176, void *field_1AC, f32 frame, s16 value, void *field_0E8);
extern void arena_free_list2(void *object);
extern void arena_free_list0_clone(void *resource);
extern void* arena_allocate_tracked(unsigned int size);
extern void arena_free_all_list0_clone(void);
extern void text_add_debug_line(int x, int y, const char *format, ...);
extern void text_style_set_depth(f32 value);
extern f32 text_style_get_depth(void);
extern void text_style_set_colour(s32 color);
extern void text_reset_display_state(void);
extern s32 party_is_healthy(void);
extern void sound_request_stop_by_id(u32 value);
extern void sound_slots_stop(void);
extern void music_queue_request_list(s32 first, s32 count, ...);
extern void music_queue_request(s32 a, s32 b, s32 c);
extern void sound_bank_load_and_wait(const char *path);
extern void task_reset_with_layer_task(void);
extern void task_run_scheduler_pass(void);
extern void* task_set_task(void*, void (*)(void*));
extern void texture_cache_release_list(void *model, int mode);
extern void texture_cache_register_list(void *model);
extern void texture_cache_reset_and_free_list(void);
extern int fn_8025CB24(char *destination, const char *format, ...);
extern void game_srand(u32);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern void primitive_coloured_strip_2d(const BattleDrawSelectionBarVertex *vertices, s32 count, s32 enabled);
extern f32 math_signed_sqrt(double value);
extern void render_matrix_rotate_zyx(s32 matrix, s32 x, s32 y, s32 z);
extern void render_matrix_scale(s32 matrix, f32 x, f32 y, f32 z);
extern void render_matrix_translate(s32 matrix, f32 x, f32 y, f32 z);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void render_set_blend_side(s32 stage, s32 mode);
/* skies: --live-battles (src/features/live_battle/live_battle.c); with it off they do nothing */
extern void skies_live_battle_set_up(void);
extern void skies_smoking_pose_battle(void);
extern int skies_live_battle_phase(void);

void battle_game_over_prompt(void);
void battle_draw_selection_bar(f32 opacity, f32 depth);
void battle_task_list_anchor_callback(BattleTaskListAnchorCallbackRecord* record);
void battle_teardown(void);
void battle_mode_state_machine(void);
void battle_portrait_request_shutdown(void);
void battle_portrait_create_task(void* owner);
void battle_portrait_task(BattlePortraitTaskTask *task);
void battle_portrait_release_model(void);
void battle_portrait_load_model(void);
void battle_shared_state_release_entries(void);
void battle_shared_state_init_for_index(int index_wide);
int battle_state_predicate_true(void);
f32 battle_vector_magnitude(Vec3f *vec);
int battle_position_reached_reference(int direction_wide);

/* --- 0x80009874: game-over prompt --- */

/*
 * Departure from the decomp: the return-to-title path
 * walks the scheduler's list from the battle task battle_task through the host
 * SkiesTask (task.h): its link (retail +0x04) is next_58 and the kill flag goes into
 * flags_18. The decomp's `u8 pad_00[0x4]; next_04; u8 pad_08[0x10]; flags_18` view
 * followed the parent pointer at host +0x08 instead and set 0x40 in the priority at
 * host +0x20, so no task after the battle task was killed.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009.
 *
 * States 0/1 dim the screen for 60 frames, then play the game-over jingle and enter 2,
 * which draws the retry prompt and moves and blinks its cursor; the first answer fades
 * and either returns to the title (killing every task from the battle task on) or
 * reloads the area's music and sound banks, the second runs the ME090A.sct script.
 * State 100 is the plain shutdown path.
 */

/* The task header (task.h): the scheduler's list link is next_58, the flags +0x18. */

static inline void return_to_title(void)
{
    BattleGameOverPromptTask *task;

    battle_gauge_request_shutdown();
    battle_sprites_release();
    battle_portrait_release_model();
    battle_shared_state_release_entries();
    fade_request_step_flag();
    task = battle_task;
    if (task != 0) {
        do {
            task->flags |= 0x40;
            task = task->next;
        } while (task != 0);
    }
    task_run_scheduler_pass();
    arena_free_all_list0_clone();
    texture_cache_reset_and_free_list();
}

/*
 * battle_game_over_prompt: the game-over prompt ("Would you like to try again?").
 *
 * Game: after a lost battle: dims the screen for 60 frames, plays the game-over jingle
 *   (/sound/m0367.mlt) and offers "I never give up!" / "I quit.".
 *   "I never give up!" kills every task from the battle task on and reloads the battle sound bank
 *   (/sound/m04%02d.samp with field_pick_battle_bank's id) and its music lists, the same lists the
 *   m0460/m0462 battles queue; "I quit." runs ME090A.sct. State 100 is the plain shutdown path.
 * In: none; the state game_over_prompt_state, the pad pad_inputs[active_pad_index] (bits 4/8 move the
 *   cursor, 0x100 confirms), battle_bank_is_boss and boss_music_m0462_layout (which music lists).
 * Out: nothing.
 * Side effects: sets the kill flag (0x40) of every task from battle_task to the list's end,
 *   shuts down HUD tasks and subsystems, queues music (music_queue_request_list), runs a script.
 * Confirmed: read from code. The kill walk followed the parent link and set 0x40 in the
 *   priority until PR #40. Its music lists are from
 *   docs/audio.md "Battle mood"; its variadic music call is
 *   the development notes.
 */
void battle_game_over_prompt(void)
{
    char path[0x40];
    f32 saved;
    s32 timer;

    switch (game_over_prompt_state) {
    case 0:
        game_over_prompt_state = 1;
        fade_level = 0.5f;
        battle_game_over_timer = 60;
        battle_frame_run_tasks();
        fade_queue_overlay_quad(fade_level, -1.0699999f);
        break;
    case 1:
        timer = battle_game_over_timer;
        fade_level = 0.5f;
        battle_game_over_timer = timer - 1;
        if (timer > 0) {
            battle_frame_run_tasks();
            fade_queue_overlay_quad(fade_level, -1.0699999f);
            break;
        }
        sound_bank_load_and_wait("/sound/m0367.mlt");
        music_queue_request(0, 3, 0);
        game_over_prompt_state = 2;
        battle_game_over_pulse_step = -0.010000001f;
        game_over_choice = 0;
    case 2:
        fade_level = 0.5f;
        text_style_set_colour(-1);
        saved = text_style_get_depth();
        text_style_set_depth(-1.02f);
        text_add_debug_line(0x50, 0x140, (char *)skies_language_text_at(0x802ACC64, "Would you like to try again?")); /* skies: language */
        text_add_debug_line(0xA0, 0x168, (char *)skies_language_text_at(0x802ACC84, "I never give up!")); /* skies: language */
        text_add_debug_line(0xA0, 0x180, (char *)skies_language_text_at(0x80348090, "I quit.")); /* skies: language */
        text_style_set_depth(saved);
        if (pad_inputs[active_pad_index].pressed_0C & 4) {
            game_over_choice++;
        }
        if (pad_inputs[active_pad_index].pressed_0C & 8) {
            game_over_choice--;
        }
        game_over_choice &= 1;
        if (pad_inputs[active_pad_index].held_08 & 0x100) {
            game_over_prompt_state = game_over_choice + 3;
            break;
        }
        battle_game_over_pulse += battle_game_over_pulse_step;
        if (0.0f > battle_game_over_pulse_step) {
            if (0.7f > battle_game_over_pulse) {
                battle_game_over_pulse = 0.7f;
                battle_game_over_pulse_step = 0.010000001f;
            }
        } else if (1.0f < battle_game_over_pulse) {
            battle_game_over_pulse = 1.0f;
            battle_game_over_pulse_step = -0.010000001f;
        }
        battle_frame_run_tasks();
        fade_queue_overlay_quad(fade_level, -1.023f);
        battle_draw_selection_bar(battle_game_over_pulse, -1.021f);
        break;
    case 4:
        if (screen_fading != 1) {
            if (fade_toward_black == 0) {
                fade_restart_with_idle_dimmer();
                fade_start_to_black(7.5f);
                screen_fading = 1;
            }
            game_over_prompt_state = 10;
        } else {
            battle_frame_run_tasks();
        }
        break;
    case 10:
        if (screen_fading != 1) {
            game_over_prompt_state = 11;
        }
        battle_frame_run_tasks();
        break;
    case 11:
        field_stage_requested = 1;
        ((u8 *)&script_byte_variables)[0x18] = 1;
        warp_request_stage("ME090A.sct");
        main_mode_enter(6);
        lbl_80347704 = 0;
        break;
    case 3:
        if (screen_fading != 1) {
            if (fade_toward_black == 0) {
                fade_restart_with_idle_dimmer();
                fade_start_to_black(7.5f);
                screen_fading = 1;
            }
            game_over_prompt_state = 20;
        } else {
            battle_frame_run_tasks();
        }
        break;
    case 20:
        if (screen_fading != 1) {
            if (fade_toward_black == 0) {
                fade_set_black_now();
            }
            game_over_prompt_state = 21;
            return_to_title();
        } else {
            battle_frame_run_tasks();
        }
        break;
    case 21:
        battle_mode_state = 0;
        sound_slots_stop();
        sound_request_stop_by_id(1);
        fn_8025CB24(path, "/sound/m04%02d.samp", field_pick_battle_bank());
        sound_bank_load_and_wait(path);
        battle_stv_random_family_name(path);
        sound_bank_load_and_wait(path);
        if (battle_bank_is_boss == 1) {
            if (party_is_healthy() == 1) {
                if (boss_music_m0462_layout == 1) {
                    music_queue_request_list(0, 9, 4, 12, 4, 0, 4, 1, 4, 2, 4, 3, 4, 4, 4, 5, 4, 6, 4, 7);
                } else {
                    music_queue_request_list(0, 5, 4, 9, 4, 0, 4, 1, 4, 2, 4, 3);
                }
            } else if (boss_music_m0462_layout == 1) {
                music_queue_request_list(0, 9, 4, 12, 4, 0, 4, 1, 4, 2, 4, 3, 4, 4, 4, 5, 4, 6, 4, 7);
            } else {
                music_queue_request_list(0, 3, 4, 8, 4, 4, 4, 5);
            }
        } else {
            music_queue_request(0, 4, 0);
        }
        game_over_prompt_state = 0;
        break;
    case 100:
        return_to_title();
        break;
    }
}

/* --- 0x80009E5C: draw the translucent selection bar --- */

/*
 * Whole-function asm in the decomp, written from its C reference and the
 * arithmetic of the asm.
 * porting rules: "Assembly-owned replacement boundaries" (battle_draw_selection_bar) (see
 * the development notes).
 *
 * Sets both blend stages with render_set_blend_side(0, 8) and (1, 8). The colour is 0 when
 * `opacity` is 0.0, otherwise (a << 24) | (g << 16) | (g << 8) | g with
 * a = u8sat(255 * opacity) and g = u8sat(64 * opacity). The bar spans x 160..364 and
 * y0 = 24 * row + 360 (one fmadds over the row word `game_over_choice`) to y1 = 24 + y0,
 * at z = screen_depth_map_range(depth); the four {x, y, z, colour} vertices (160, y0) (160, y1)
 * (364, y0) (364, y1) go to primitive_coloured_strip_2d as a blended strip. Retail packs the colour
 * through the GQR2 u8 fast cast (psq_st), which truncates toward zero and saturates
 * to 0..255, as below.
 */

static u32 u8sat(f32 value)
{
    if (!(value > 0.0f)) {
        return 0;
    }
    if (value >= 255.0f) {
        return 255;
    }
    return (u32)value;
}

/*
 * Game: the additive bar behind the chosen answer of the game-over screen's "Would you like to
 *   try again?".
 * In: opacity 0 to 1 (the pulse), the screen depth; game_over_choice, which answer (0 or 1).
 * Out: nothing.
 * Side effects: draws a quad from x 160, 204 wide (216 in German, 276 in French), at y 360 or 384.
 * Confirmed: fr-game-over's captures (the bar behind the first answer); the widths read from the
 *   European executable's copy at 0x80009F84.
 */
void battle_draw_selection_bar(f32 opacity, f32 depth)
{
    BattleDrawSelectionBarVertex vertices[4];
    u32 color;
    u32 grey;
    f32 z;
    f32 left;
    f32 right;
    f32 top;
    f32 bottom;
    s32 i;

    render_set_blend_side(0, 8);
    render_set_blend_side(1, 8);

    if (0.0f == opacity) {
        color = 0;
    } else {
        grey = u8sat(64.0f * opacity);
        color = (u8sat(255.0f * opacity) << 24) | (grey << 16) | (grey << 8) | grey;
    }

    z = screen_depth_map_range(depth);
    left = 160.0f;
    /* skies: language: the European executable (0x80009F84) widens the bar to the answers'
     * length in German and French (decision 0049). */
    right = (skies_language_script_value() == SKIES_SCRIPT_GERMAN   ? 216.0f
             : skies_language_script_value() == SKIES_SCRIPT_FRENCH ? 276.0f
                                                                    : 204.0f) + 160.0f;
    top = __builtin_fmaf(24.0f, (f32)game_over_choice, 360.0f);
    bottom = 24.0f + top;

    vertices[0].x = left;
    vertices[0].y = top;
    vertices[1].x = left;
    vertices[1].y = bottom;
    vertices[2].x = right;
    vertices[2].y = top;
    vertices[3].x = right;
    vertices[3].y = bottom;
    for (i = 0; i < 4; i++) {
        vertices[i].z = z;
        vertices[i].color = color;
    }

    primitive_coloured_strip_2d(vertices, 4, 1);
}

/* --- 0x80009FBC: callback of the battle task-list anchor --- */

/* Callback of the battle task-list anchor: on its release call (state
   0xFF) it marks itself with task flag 0x40. */
void battle_task_list_anchor_callback(BattleTaskListAnchorCallbackRecord* record) {
    if (record->marker != 0xFF) {
        return;
    }

    record->flags |= 0x40;
}

/* --- 0x80009FD8: battle teardown --- */

/*
 * Departure from the decomp: the walk that kills every
 * task from the battle task battle_task on follows the scheduler's list through the
 * host SkiesTask (task.h): its link (retail +0x04) is next_58 and the kill flag goes
 * into flags_18. The decomp's `u8 pad0[0x4]; next; u8 pad8[0x10]; flags` view followed
 * the parent pointer at host +0x08 instead and set 0x40 in the priority at host +0x20,
 * so the battle's tasks were never killed here.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009.
 *
 * Shuts down the HUD tasks and battle subsystems, sets the kill flag of every task
 * from the battle task to the end of the list, runs one scheduler pass, resets the
 * battle state and routes the exit by the outcome in battle_exit_route (a script, the field
 * or the game-over prompt).
 */

/* The task header (task.h): the scheduler's list link is next_58, the flags +0x18. */

/*
 * battle_teardown: the battle teardown (state 8 of battle_mode_state_machine).
 *
 * Game: runs as a battle ends: removes every battle task and routes the exit by the outcome
 *   battle_exit_route (2 runs the ME090A.sct script; 1 resets the game-over prompt's state
 *   game_over_prompt_state; 0, 3 and 4 switch to mode 6 through main_mode_enter), or, when debug_battle_mode is
 *   set, switches to mode 7 and restores the music battle_win_music.
 * In: none; battle_task (the battle task), battle_exit_route, debug_battle_mode, battle_win_music.
 * Out: nothing.
 * Side effects: shuts down HUD tasks and subsystems, sets the kill flag 0x40 of every task from
 *   the battle task to the end of the scheduler's list, runs one scheduler pass (task_run_scheduler_pass),
 *   clears battle_mode_state and sets the mode globals for the exit.
 * Confirmed: the battle's tasks were never killed here (the walk followed the parent pointer
 *   and set 0x40 in the priority); found by a libclang two-layout pass, fixed in PR #40; an ASan
 *   run of opening-second-battle.txt went through both battles to frame 24000 clean
 *   (the development notes).
 */
void battle_teardown(void) {
    BattleGameOverPromptTask* node;

    battle_gauge_request_shutdown();
    battle_sprites_release();
    battle_portrait_release_model();
    battle_shared_state_release_entries();
    fade_request_step_flag();

    if ((node = battle_task) != 0) {
        do {
            /* Task flag 0x40, also set by the scheduler's release path. */
            node->flags |= 0x40;
            node = node->next;
        } while (node != 0);
    }

    task_run_scheduler_pass();
    battle_mode_state = 0;

    if (debug_battle_mode != 0) {
        arena_free_all_list0_clone();
        main_mode_enter(7);
        texture_cache_reset_and_free_list();
        if (battle_win_music != 0xFFFF) {
            sound_request_stop_by_id(battle_win_music);
        }
        return;
    }

    switch (battle_exit_route) {
    case 2:
        field_stage_requested = 1;
        script_byte_variables.flag = 1;
        /* "ME090A.sct" */
        warp_request_stage(battle_teardown_stage_name);
        main_mode_enter(6);
        lbl_80347704 = 0;
        break;
    case 0:
        arena_free_all_list0_clone();
        main_mode_enter(6);
        lbl_80347704 = 0;
        script_byte_variables.flag = 0;
        break;
    case 1:
        game_over_prompt_state = 0;
        break;
    case 3:
    case 4:
        arena_free_all_list0_clone();
        main_mode_enter(6);
        script_byte_variables.flag = 1;
        lbl_80347704 = 0;
        break;
    }
}

/* --- 0x8000A118: battle mode state machine --- */

/*
 * Departure from the decomp: the
 * battle state pointer portrait_task, the battle task battle_task and the gauge HUD
 * task party_gauge_hud_task (battle_gauge_create_tasks, battle_gauge_request_shutdown, battle_gauge_hud_task) are host pointers
 * (8 bytes on the host, config/retail_data.json); the decomp declares them `s32`, so
 * clearing the first and third would clear only half of each and the second would
 * keep a truncated task pointer from task_set_task. They are declared as pointers here
 * and the task is stored without the cast.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009.
 *
 * See the comment above the function.
 */

/*
 * battle_mode_state_machine: the battle mode's per-frame state machine (battle_mode_state).
 *
 * Game: runs every battle from the field's hand-over to the teardown: setup (states 0-3:
 *   seed the RNG, anchor task, load "/battle" data, enemy and stage set-up), run (4: the
 *   intro, 5: the ten-entry phase table battle_phase_handlers), fade out (6-7, 7.5-frame fade),
 *   teardown (8, battle_teardown) and the game-over prompt (9, battle_game_over_prompt); 11 and 12 are
 *   side paths back to 3.
 * In: none. Reads the state battle_mode_state, reset_in_progress (1 forces the teardown),
 *   debug_battle_mode and battle_music_queue_active.
 * Out: nothing.
 * Side effects: state 1 seeds the game RNG twice from OSGetTick (game_srand), clears the
 *   gauge HUD and battle state pointers (party_gauge_hud_task, portrait_task) and spawns the
 *   battle anchor task battle_task (battle_task_list_anchor_callback), from which battle_teardown later kills
 *   every task; advances battle_mode_state.
 * Confirmed: read from code; the state-1 seed is why real-time runs take different battle
 *   paths and the battle seed has to be matched for Dolphin comparisons (seen in runs,
 *   the development notes "Battles vary between
 *   runs"); the state-8 teardown's task walk (battle_teardown) had its own host-layout bug,
 *   found by the task-header pass (PR #40, the development notes).
 */
void battle_mode_state_machine(void) {
    s32 temp;

    if (reset_in_progress == 1) {
        battle_mode_state = 8;
        battle_debug_bank_loaded = 0;
    }

    if (battle_music_queue_active != 0) {
        battle_music_step_queue_advance();
    }

    switch (battle_mode_state) {
    case 0:
        (*(void * *)&battle_task) = 0;
        if (battle_debug_bank_loaded == 0 && debug_battle_mode != 0) {
            battle_debug_bank_loaded = 1;
            battle_stv_load_random_bank_sync();
        }
        boot_store_three_words(0, 0, 0);
        battle_mode_state = 1;
    case 1:
        lbl_80347704 = 1;
        party_gauge_hud_task = 0;
        portrait_task = 0;
        /* Seeds the game RNG. */
        game_srand(OSGetTick());
        game_srand(OSGetTick());
        task_reset_with_layer_task();
        /* Anchor task; battle_teardown flags every task after it. */
        (*(void * *)&battle_task) = task_set_task(task_layer4, battle_task_list_anchor_callback);
        fade_restart_with_idle_dimmer();
        pad_rows_reset();
        draw_context_reset_stacks();
        battle_resource_tables_reset();
        battle_field_state_reset();
        skies_smoking_pose_battle(); /* skies: --dreamcast-victory-pose (src/features/restorations) */
        pad_rows_reset();
        text_reset_display_state();
        task_run_scheduler_pass();
        temp = debug_battle_mode;
        lbl_80347380 = 0;
        if (temp != 0) {
            battle_mode_state = 2;
        } else {
            battle_mode_state = 3;
        }
        break;
    case 2:
        battle_mode_state = 3;
        break;
    case 11:
        if (battle_state_predicate_true() != 0) {
            battle_mode_state = 12;
        }
        break;
    case 12:
        if (battle_main_always_ready() != 0) {
            battle_mode_state = 3;
        }
        break;
    case 3:
        battle_field_bootstrap_state_reset();
        battle_two_pass_reset();
        /* "/battle" */
        disc_change_directory(&battle_disc_directory);
        battle_setup_members_and_formation();
        battle_start_reset_subsystems();
        battle_stage_load_and_init_states();
        battle_board_setup_grid_and_pieces();
        battle_sprites_load();
        battle_portrait_load_model();
        temp = debug_battle_mode;
        current_battle_phase = 0;
        current_battle_phase_step = 0;
        if (temp != 0) {
            battle_stv_load_random_bank_sync();
        }
        battle_main_create_task();
        skies_live_battle_set_up(); /* skies: --live-battles (src/features/live_battle) */
        battle_mode_state = 4;
        break;
    case 4:
        battle_frame_run_tasks();
        break;
    case 5:
        /* Ten-entry phase handler table (battle_phase_init ... battle_phase_side_ran).
         * skies: --live-battles may run a phase itself (src/features/live_battle). */
        if (skies_live_battle_phase() == 0) {
            battle_phase_handlers[current_battle_phase]();
        }
        battle_frame_run_tasks();
        battle_frame_end();
        break;
    case 6:
        if (screen_fading != 1) {
            if (fade_toward_black == 0) {
                fade_restart_with_idle_dimmer();
                /* lbl_803480B0 = 7.5f, lbl_80348098 = 0.0f. */
                fade_start_to_black(7.5f);
                screen_fading = 1;
                fade_level = 0.0f;
            }
            battle_mode_state = 7;
        }
        battle_frame_run_tasks();
        break;
    case 7:
        if (screen_fading != 1) {
            if (fade_toward_black == 0) {
                fade_set_black_now();
            }
            battle_mode_state = 8;
        }
        battle_frame_run_tasks();
        break;
    case 8:
        battle_teardown();
        break;
    case 9:
        battle_game_over_prompt();
        break;
    }
}

/* --- 0x8000A38C: requests shutdown of the party portrait task (state 3 --- */

/* Requests shutdown of the party portrait task (state 3; see
   battle_portrait_task). */
void battle_portrait_request_shutdown(void) {
    BattlePortraitRequestShutdownState* state = (*(BattlePortraitRequestShutdownState* *)&portrait_task);

    if (state == 0) {
        return;
    }

    state->state = 3;
}

/* --- 0x8000A3A4: create the party portrait model task --- */

/*
 * Departure from the decomp: the
 * owner block {root, entry, time} is a host record private to this unit and
 * battle_portrait_task, which declares it with two pointers (0x18 host bytes), so it is
 * allocated at that size instead of retail's 0xC.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header).
 *
 * Creates the party portrait model task (callback battle_portrait_task) in portrait_task and
 * its owner block, whose first word is `owner` (the portrait model file).
 */

/* Creates the party portrait model task (callback battle_portrait_task) and its
   0xC-byte owner block, whose first word is `owner`. */
void battle_portrait_create_task(void* owner) {
    (*(SkiesTask* *)&portrait_task) = task_set_task(task_layer4, battle_portrait_task);
    TASK_SLOT0(*(SkiesTask* *)&portrait_task) = arena_allocate_tracked(sizeof(BattlePortraitCreateTaskSlot));
    ((BattlePortraitCreateTaskSlot *)TASK_SLOT0(*(SkiesTask* *)&portrait_task))->owner = owner;
}

/* --- 0x8000A3FC: party portrait model task --- */

#define FIRST_RECORD(root) ((BattlePortraitTaskNode *)HOST((root)->node_04))

#define FIRST_ITEM(list) HOST(((BattlePortraitTaskSlot *)HOST(list))->data_04)

/*
 * Departure from the decomp: the root
 * portrait_model_file is a model file (battle_portrait_load_model, model_load_from_aram_cache), which keeps its retail
 * layout with guest addresses (model_data.h): the header's records word (+0x04), the
 * record's model list (+0x14), chunk list (+0x1C) and texture list (+0x20), the list
 * items and the model reference's mesh word are read through HOST(). The model,
 * motion and texture list are handed on as host pointers, as field_record_model_textures does for the
 * field. The owner block {root, entry, time} and the entry are host records private
 * to this task and battle_portrait_create_task (which allocates the owner at its host size). The task
 * pointer portrait_task is a pointer global (battle_portrait_create_task stores the task), so it is
 * declared as one and cleared whole.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header).
 *
 * State 0 builds the portrait entry from the file's first record (first model and
 * motion, texture list) and its animation handle (texture_slot_acquire); states 1/2 draw the
 * current (and previous) member's portrait in battle mode 1 and advance the motion;
 * state 3 frees the entry; 0xFF finishes the task and clears portrait_task.
 *
 * State 3 in retail also frees the entry's handle, reading it from the entry it has
 * just freed (porting rules "Retail bugs the port must handle", battle_portrait_task). That
 * second free does nothing. The handle is what texture_slot_acquire returns, &slot->handle_04
 * inside battle_portrait_textures's slot array, not an arena block (state 0's 0x20-byte block is
 * overwritten by it and never freed). arena_free_tracked finds the header state byte at
 * handle - 3, which is byte 1 of the slot's big-endian reference count (0, or 0xFF
 * for a free slot), never 'M' or 'R', so it returns after logging. On the host the
 * slot has another layout, and for slot 0 those header reads land before the slot
 * array. So the override does not make the call, and the use after free goes with it.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* The file's first record, and the first item of one of its lists. */

static inline void battle_portrait_task_place(BattlePortraitTaskTask *task, s32 index, Vec3f *point) {
    task->owner_24->entry_04->flag_30 = 1;
    battle_character_local_position_to_world(point, (s8)index);
    task->owner_24->entry_04->position_0C.x = point->x;
    task->owner_24->entry_04->position_0C.y = point->y;
    task->owner_24->entry_04->position_0C.z = point->z;
    battle_character_copy_rotation(point, (s8)index);
    task->owner_24->entry_04->rotation_18.y = point->x;
    task->owner_24->entry_04->rotation_18.y = point->y;
    task->owner_24->entry_04->rotation_18.y = point->z;
    task->owner_24->entry_04->scale_24.x = (f32)(s8)battle_members[index]->width; /* retail reads the cell counts signed here */
    task->owner_24->entry_04->scale_24.y = 1.0f;
    task->owner_24->entry_04->scale_24.z = (f32)(s8)battle_members[index]->height;
}

static inline void battle_portrait_task_draw_current(BattlePortraitTaskTask *task) {
    f32 frame;
    BattlePortraitTaskEntry *entry;
    s32 z;
    s32 y;
    s32 x;
    void *handle;

    entry = task->owner_24->entry_04;
    frame = task->owner_24->time_08;
    x = (s32)(182.04445f * entry->rotation_18.x);
    y = (s32)(182.04445f * entry->rotation_18.y);
    z = (s32)(182.04445f * entry->rotation_18.z);
    handle = entry->handle_08;
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_translate(0, entry->position_0C.x, entry->position_0C.y, entry->position_0C.z);
    render_matrix_rotate_zyx(0, x, y, z);
    render_matrix_scale(0, entry->scale_24.x, entry->scale_24.y, entry->scale_24.z);
    texture_slot_draw_model_with_motion(0x5002, handle, frame, 0, entry->animation_04);
    render_matrix_pop();
}

static inline void battle_portrait_task_draw_previous(BattlePortraitTaskTask *task, int mode_wide) {
    s16 mode = (s16)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    f32 frame;
    void *handle;
    s32 z;
    s32 y;
    s32 x;
    BattlePortraitTaskEntry *entry;

    entry = task->owner_24->entry_04;
    frame = task->owner_24->time_08;
    x = (s32)(182.04445f * entry->rotation_18.x);
    y = (s32)(182.04445f * entry->rotation_18.y);
    z = (s32)(182.04445f * entry->rotation_18.z);
    handle = entry->handle_08;
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_translate(0, entry->position_0C.x, entry->position_0C.y, entry->position_0C.z);
    render_matrix_rotate_zyx(0, x, y, z);
    render_matrix_scale(0, entry->scale_24.x, entry->scale_24.y, entry->scale_24.z);
    texture_slot_draw_model_with_motion(0x5002, handle, frame, mode, entry->animation_04);
    render_matrix_pop();
}

/*
 * battle_portrait_task: the battle's party portrait model task.
 *
 * Game: draws the selected party member's portrait model (and the previous one while the
 *   selection changes) during battle phase 1 (current_battle_phase == 1), looping its motion.
 * In: task, the portrait task (owner block {root model file, entry, time} at +0x24).
 *   Reads the selection battle_selected_slot and the previous one battle_previous_selected_slot.
 * Out: nothing.
 * Side effects: state 0 allocates the entry and its animation handle (texture_slot_acquire, slot
 *   in battle_portrait_textures); state 3 frees the entry; 0xFF sets task flag 0x40 and clears
 *   portrait_task.
 * Confirmed: read from code. Retail's state 3 also frees a handle read from the freed
 *   entry, a no-op the port skips (see header); found by ASan, PR #17
 *   (the development notes "Retail reads freed or unterminated memory").
 */
void battle_portrait_task(BattlePortraitTaskTask *task) {
    Vec3f point;
    s32 current;
    s32 previous;
    s32 mode;

    switch (task->state_19) {
    case 0:
    case 0xFE:
        task->owner_24->entry_04 = arena_allocate_tracked(sizeof(BattlePortraitTaskEntry));
        task->owner_24->entry_04->handle_08 = arena_allocate_tracked(0x20);
        task->owner_24->entry_04->model_00 = HOST(*(GuestPtr *)FIRST_ITEM(FIRST_RECORD(task->owner_24->root_00)->model_14));
        task->owner_24->entry_04->animation_04 = (BattlePortraitTaskAnimation *)FIRST_ITEM(FIRST_RECORD(task->owner_24->root_00)->animation_1C);
        task->owner_24->entry_04->flag_30 = 0;
        task->owner_24->entry_04->position_0C.x = 0.0f;
        task->owner_24->entry_04->position_0C.y = 0.0f;
        task->owner_24->entry_04->position_0C.z = 0.0f;
        task->owner_24->entry_04->rotation_18.x = 0.0f;
        task->owner_24->entry_04->rotation_18.y = 0.1f;
        task->owner_24->entry_04->rotation_18.z = 0.0f;
        task->owner_24->entry_04->scale_24.x = 1.0f;
        task->owner_24->entry_04->scale_24.x = 1.0f;
        task->owner_24->entry_04->scale_24.x = 1.0f;
        task->owner_24->time_08 = 0.0f;
        task->owner_24->entry_04->handle_08 =
            texture_slot_acquire(((u8 *)&battle_portrait_textures), task->owner_24->entry_04->model_00,
                        (u8 *)FIRST_ITEM(FIRST_RECORD(portrait_model_file)->model_14) + 8, HOST(FIRST_RECORD(portrait_model_file)->extra_20), 0);
        task->state_19 = 2;
        break;
    case 1:
    case 2:
        switch (current_battle_phase) {
        case 1:
            current = battle_selected_slot;
            previous = battle_previous_selected_slot;
            battle_portrait_task_place(task, current, &point);
            if (previous != current) {
                battle_portrait_task_draw_current(task);
            }
            if (previous != -1) {
                battle_portrait_task_place(task, previous, &point);
                if (previous >= 0 && previous <= 3) {
                    mode = 1;
                } else {
                    mode = 2;
                }
                battle_portrait_task_draw_previous(task, mode);
            }
            task->owner_24->time_08 += 1.0f;
            if (task->owner_24->time_08 >= (f32)task->owner_24->entry_04->animation_04->length_04) {
                task->owner_24->time_08 -= (f32)task->owner_24->entry_04->animation_04->length_04;
            }
            break;
        case 4:
            break;
        }
        break;
    case 3:
        /* Retail then reads the handle from the freed entry and passes it to
         * arena_free_list0_clone, which frees nothing (see the header comment). */
        arena_free_list0_clone(task->owner_24->entry_04);
        task->state_19 = 0xFF;
        break;
    case 0xFF:
        task->flags_18 |= 0x40;
        portrait_task = 0;
        break;
    }
}

/* --- 0x8000AA08: release the party portrait model --- */

/*
 * Departure from the decomp: the
 * model file keeps its retail layout with guest addresses (model_data.h), so its
 * records word (+0x04) and the first record's texture list (+0x20) are read through
 * HOST().
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Destroys the portrait animation manager (texture_slot_manager_destroy) and, when portrait_model_file is
 * loaded, releases its first record's textures (texture_cache_release_list), frees the file and
 * clears portrait_model_file.
 */

void battle_portrait_release_model(void) {
    texture_slot_manager_destroy(&battle_portrait_textures);

    if ((*(PortraitModelFile * *)&portrait_model_file) != 0) {
        texture_cache_release_list(HOST(((BattlePortraitReleaseModelResource *)HOST((*(PortraitModelFile * *)&portrait_model_file)->resource))->model_20), 1);
        arena_free_list0_clone((*(PortraitModelFile * *)&portrait_model_file));
        (*(PortraitModelFile * *)&portrait_model_file) = 0;
    }
}

/* --- 0x8000AA58: load the party portrait model --- */

/*
 * Departure from the decomp: the model
 * file keeps its retail layout with guest addresses (model_data.h), so its records
 * word (+0x04) and the first record's texture list (+0x20) are read through HOST().
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Loads model file 4 from the ARAM cache (model_load_from_aram_cache) into portrait_model_file, registers
 * the textures of its first record's texture list (texture_cache_register_list) and creates one
 * animation manager slot (texture_slot_manager_create).
 */

void battle_portrait_load_model(void) {
    SpriteModel *handle = model_load_from_aram_cache(4);

    (*(SpriteModel * *)&portrait_model_file) = handle;
    texture_cache_register_list(HOST(((BattlePortraitLoadModelResourceOwner *)HOST(handle->records_04))->model_20));
    texture_slot_manager_create(&battle_portrait_textures, 1);
}

/* --- 0x8000AA98: release the shared state's active entries --- */

/*
 * battle_shared_state_release_entries: release the shared state's active entries.
 *
 * Game: frees every pointer of the counted table at battle_stage_files +0x404 and clears the second
 *   table.
 * In: none.
 * Out: none.
 * Side effects: frees; writes battle_stage_files.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_shared_state_release_entries(void) {
    int i;

    for (i = 0; i < battle_stage_files.count; i++) {
        if (battle_stage_files.owned[i] != 0) {
            arena_free_list2(battle_stage_files.owned[i]);
            battle_stage_files.owned[i] = 0;
        }
    }

    for (i = 0; i < 32; i++) {
        if (battle_stage_files.pending[i] != 0) {
            battle_stage_files.pending[i] = 0;
        }
    }
}

/* --- 0x8000ABCC: initialise the shared state's file names for an index --- */

static const char padding_0[12] = { 0 };
static const char small_name_format[] = "s%03d.sml";
static const char state_name_format[] = "s%03d.sst";
static const char icon_name[] = "stsicon.mld";

/*
 * battle_shared_state_init_for_index: initialise the shared state's file names for an index.
 *
 * Game: formats three resource file names, calls the empty setup hook and clears the 32-entry
 *   object table.
 * In: the index.
 * Out: none.
 * Side effects: writes battle_stage_files.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_shared_state_init_for_index(int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    int i;

    battle_stage_files.count = 3;
    fn_8025CB24(battle_stage_files.names[0], small_name_format, index);
    fn_8025CB24(battle_stage_files.names[1], state_name_format, index);
    fn_8025CB24(battle_stage_files.names[2], icon_name);
    battle_setup_hook_empty();

    for (i = 0; i < 32; i++) {
        battle_stage_files.owned[i] = 0;
    }
}

/* --- 0x8000ACE8: always-true battle state predicate --- */

/* Always-true predicate gating battle state 11 -> 12. */
/*
 * battle_state_predicate_true: always-true battle state predicate.
 *
 * Game: returns 1; state 11 of the battle main machine uses it to move to state 12.
 * In: none.
 * Out: 1.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_state_predicate_true(void) {
    return 1;
}

/* --- 0x8000ACF0: returns the magnitude of a 3D vector --- */

/* Returns the magnitude of a 3D vector. */
f32 battle_vector_magnitude(Vec3f *vec) {
    return math_signed_sqrt((vec->x * vec->x) + (vec->y * vec->y) + (vec->z * vec->z));
}

/* --- 0x8000AD30: tests whether the current position is at or beyond the reference point --- */

/* Tests whether the current position is at or beyond the reference
   point: direction 0 x>=, 1 x<=, 2 z>=, 3 z<=. */
int battle_position_reached_reference(int direction_wide) { u8 direction = (u8)direction_wide; /* skies: narrowed on entry, as on PowerPC */
    Vec3f min;
    Vec3f pos;

    /* Reference point battle_camera_globals[0x13]; position battle_camera_globals[0x16]. */
    battle_camera_copy_eye(&min);
    battle_camera_copy_target(&pos);

    switch (direction) {
    case 0:
        if (pos.x >= min.x) {
            return 1;
        }
        break;
    case 1:
        if (pos.x <= min.x) {
            return 1;
        }
        break;
    case 2:
        if (pos.z >= min.z) {
            return 1;
        }
        break;
    case 3:
        if (pos.z <= min.z) {
            return 1;
        }
        break;
    }

    return 0;
}
