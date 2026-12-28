/*
 * boot: game boot, the main modes and the frame's end.
 *
 * game_boot is the game's entry: it sets up the hardware and the heaps and
 * runs the main loop. Each frame the loop calls the main-mode dispatcher
 * main_mode_dispatch (the mode is main_mode, one state word per mode in
 * main_mode_states; main_mode_enter enters a mode) and ends the frame in frame_pacing_wait.
 * game_reset_every_system resets every game system (mode 0) and game_shut_down shuts the game
 * down. boot_report_fatal_error reports a fatal error; debug_print_compiled_out is the debug print retail
 * compiled out.
 */

#include <stdarg.h>
#include "render_state.h"
#include <stdio.h>
#include "battle/boot/scene_frame.h"
#include "main_mode.h"
#include "pad_record.h"

typedef unsigned int u32;

typedef unsigned char u8;
typedef signed int s32;
typedef float f32;
typedef signed short s16;
typedef unsigned short u16;

typedef struct BridgeArgumentRecord {
    u32 field_00;
    u32 field_04;
    u32 field_08;
    u32 field_0c;
} BridgeArgumentRecord;

typedef struct Color { unsigned char r, g, b, a; } Color;

typedef struct BootSetDepthStateAndQuadVertex {
    f32 x;
    f32 y;
    f32 z;
    u32 color;
} BootSetDepthStateAndQuadVertex;

typedef struct RouteWarpMenuState {
    s32 previous_route_id_00;
    s32 route_id_04;
    u8 route_letter_08;
} RouteWarpMenuState;

typedef struct RenderMode {
    u32 viTVmode;
    u16 fbWidth;
    u16 efbHeight;
    u16 xfbHeight;
    u16 viXOrigin;
    u16 viYOrigin;
    u16 viWidth;
    u16 viHeight;
    u32 xFBmode;
    u8 field_rendering;
    u8 aa;
    u8 sample_pattern[12][2];
    u8 vfilter[7];
} RenderMode;

extern char reset_poll_strings[];
extern const char depth_range_message[];
extern char main_sound_bank_path1[];
extern char main_sound_bank_path2[];
extern char reset_button_message[];
extern char game_boot_message[];
extern u8 battle_wheel_angles[];
extern BootSetDepthStateAndQuadVertex coloured_strip_vertices[4];
extern u8 event_flag_bits[];
extern RouteWarpMenuState party_route;
extern BridgeArgumentRecord main_fade_quad_colors;
extern char fatal_error_text[];
extern u8 static_data_clear_end[];
extern u8 game_over_choice[];
extern s32 field_after_ship_battle;
extern s32 minimap_hidden;
extern s32 default_warp_reset_request;
extern f32 player_resume_x;
extern s32 sound_initialised;
extern s32 lbl_80347554;
extern s32 lbl_80347558;
extern s32 stick_input_locked;
extern s32 field_after_battle;
extern s32 vsyncs_per_frame;
extern s32 main_mode;
extern s32 card_write_in_progress;
extern s32 field_stage_requested;
extern s32 reset_in_progress;
extern s32 boot_first_session;
extern s32 reset_combo_wait_release;
extern s32 reset_requested;
extern u32 static_band_clear_count;
extern u8 *static_clear_cursor;
extern s32 lbl_80347680;
extern s32 boot_heap_check_result;
extern s32 lbl_80347688;
extern void *gx_fifo;
extern char *boot_arena_cursor;
extern char *boot_arena_end;
extern RenderMode *video_render_mode;
extern char *boot_arena_hi;
extern char *boot_arena_lo;
extern s32 reset_waiting_for_card;
extern s32 reset_combo_start_tick;
extern volatile u32 reset_button_state;
extern s32 frame_loop_running;
extern u8 heap_arena_end_retail[];
extern const float text_draw_depth;
extern const float projection_2d_near;
extern const char reset_disc_ready_text[4];
extern u8 fog_off_color[];
extern Color boot_clear_colour;
extern u8 constants_clear_end[];

extern void DVDInit(void);
extern void *GXInit(void *base, u32 size);
extern void *OSGetArenaHi(void);
extern void *OSGetArenaLo(void);
extern void OSInit(void);
extern void OSResetSystem(s32 reset, s32 reset_code, s32 force_menu);
extern void OSSetArenaLo(void *lo);
extern s32 heap_check(s32 heap);
extern s32 heap_create(void *start, void *end);
extern void *heap_init_descriptors(void *start, void *end, s32 count);
extern s32 heap_set_current(s32 heap);
extern void *heap_allocate_zeroed(s32 heap, u32 size);
extern void battle_mode_state_machine(void);
extern void field_mode_machine(void);
extern void fade_wipe_clear_globals(void);
extern void pad_rows_empty_stub(void);
extern void model_chunk_clear_slots(void);
extern void ending_task_step(void);
extern void draw_context_reset_stacks(void);
extern void boot_hook_stub(void);
extern void flags_clear_all(void);
extern void fade_discard_overlay_quads(void);
extern void file_request_pump_once(void);
extern s32 deferred_enable_sorting(void);
extern void deferred_setup_arena(void);
extern s32 disc_error_message_for_status(void);
extern void deferred_forget_model_lists_copy(void);
extern void video_show_frame(void);
extern void video_give_render_mode(void);
extern void video_pick_render_mode(void);
extern void video_reset_fifo_pointers(u32 high_water_mark, u32 low_water_mark);
extern void video_install_watchdog(void);
extern void controller_clear_state(void);
extern void controller_choose_active_pad(void);
extern void controller_reset_module(void);
extern void scene_light_set_defaults(void);
extern void matrix_stack_empty(void);
extern void arena_reset(void);
extern void text_reset_display_state(void);
extern void text_setup_console_font(void);
extern void model_draw_install_default_config(void);
extern void actor_draw_init_float_records(void);
extern void script_set_variable15(s32 value);
extern void audio_manager_stream_shutdown(void);
extern void sound_manager_update(void);
extern void sound_bank_load_and_wait(char *path);
extern void audio_system_start(void);
extern void task_reset_with_layer_task(void);
extern void texture_cache_reset(s32 size);
extern void play_time_start_alarm(void);
extern void title_front_run_frame(void);
extern void title_front_reset_state_words(void);
extern void camera_reset_module(void);
extern void chunk_draw_make_ring(void);
extern void fn_80234444(Color foreground, Color background, const char *message);
extern s32 fn_802368A8(void);
extern u32 fn_80237328(void);
extern s32 fn_8023D160(void);
extern void *fn_8023DCCC(void *callback);
extern void fn_8023DFB0(void);
extern void fn_80245758(void);
extern void fn_8024EEE8(Color clear, u32 z);
extern void fn_8024F178(u32 gamma);
extern void fn_80251A58(u32 type, u32 src, u32 dst, u32 op);
extern void fn_80251AAC(int update_enable);
extern void fn_80251AD8(int update_enable);
extern void fn_80251B04(int compare_enable, int function, int update_enable);
extern void fn_80251B70(u32 pixel_format, u32 z_format);
extern void fn_80251D00(u8 field_mode, u8 half_aspect);
extern void fn_8026DEB8(s32 output_mode);
extern void chunk_cpu_set_word_7ed8(f32 value);
extern void effect_system_reset(void *buffer);
extern void render_camera_clear_view_slot(void);
extern void primitive_coloured_strip_2d(void *vertices, int count, int mode);
extern void render_matrix_stack_setup(void *base, u32 capacity);
extern void motion_set_node_callback(void (*callback)(void));
extern void motion_set_unwrapped_blend(s32 value);
extern void render_set_clear_colour(u32 color, s32 unused0, s32 unused1);
extern void render_set_depth_test(s32 enabled, s32 mode, s32 update);
extern void render_setup_for_screen_size(RenderMode *mode, void *storage, u32 size);
extern void render_texture_install_tables(void *records, s32 record_count, void *slots, s32 slot_count);
extern void view_set_aspect_scales(f32 width, f32 height);
extern void shape_set_output_buffer(void *buffer);
extern void skies_restart(void);

void boot_store_three_words(u32 value_00, u32 value_04, u32 value_08);
void boot_report_fatal_error(const char *file, int line, const char *format, ...);
void boot_clear_static_data_band(void);
s32 game_is_running(void);
void boot_set_depth_state_and_quad(void);
float screen_depth_map_range(float value);
void debug_print_compiled_out(int unused0, ...);
void main_mode_enter(s32 index);
void game_reset_every_system(void);
void boot_empty_stub(void);
void system_poll_reset_and_disc(s32 reset);
void reset_button_track(void);
void main_mode_dispatch(void);
void reset_button_track_copy(void);
int game_boot(void);

/* --- 0x801DBA58: store the three words of main_fade_quad_colors --- */

void boot_store_three_words(u32 value_00, u32 value_04, u32 value_08) {
    main_fade_quad_colors.field_00 = value_00;
    main_fade_quad_colors.field_04 = value_04;
    main_fade_quad_colors.field_08 = value_08;
    main_fade_quad_colors.field_0c = value_08;
}

/* --- 0x801DBA70: fatal-error report --- */

#define MESSAGE_SIZE 0x800

/*
 * Departure from the decomp: CodeWarrior varargs (__builtin_va_info)
 * replaced by <stdarg.h>, and the PPC back-chain walk dropped.
 * Port rule: preserve retail ABI and data assumptions and "Diagnostic
 * stack-frame boundary: fn_8023369C".
 *
 * The game's fatal-error report: formats the message and its file and line into
 * fatal_error_text (0x800 bytes) and shows it white on blue through OSFatal
 * (fn_80234444). Retail then lists up to 16 PPC stack frames (back chain and saved
 * LR) from fn_8023369C. Host frames have no such layout, so the port prints the
 * header with no frames and leaves backtraces to the platform's crash reporting.
 */

static int append(int length, const char *format, ...)
{
    va_list arguments;
    int written;

    if (length >= MESSAGE_SIZE) {
        return length;
    }
    va_start(arguments, format);
    written = vsnprintf(fatal_error_text + length, MESSAGE_SIZE - length, format, arguments);
    va_end(arguments);
    return written < 0 ? length : length + written;
}

/*
 * boot_report_fatal_error: the game's fatal-error report.
 *
 * Game: the white-on-blue error screen retail shows on a fatal error.
 * In: file, line, format and its arguments.
 * Out: nothing (OSFatal does not return).
 * Side effects: formats into fatal_error_text (0x800 bytes) and calls OSFatal (fn_80234444); the
 *   port prints no stack frames (retail lists 16 PPC frames).
 * Confirmed: read from code; one of the six vsprintf wrappers needing <stdarg.h>
 *   (the development notes, Prelude). Override since the milestone 2 import (PR #44).
 */
void boot_report_fatal_error(const char *file, int line, const char *format, ...)
{
    Color background = {0, 0, 255, 0};
    Color foreground = {255, 255, 255, 0};
    va_list arguments;
    int length;

    va_start(arguments, format);
    length = vsnprintf(fatal_error_text, MESSAGE_SIZE, format, arguments);
    va_end(arguments);
    if (length < 0) {
        length = 0;
    }
    length = append(length, " in \"%s\" on line %d.\n", file, line);
    length = append(length, "\nAddress:    Back Chain LR Save\n");
    (void)length;
    fn_80234444(foreground, background, fatal_error_text);
}

/* --- 0x801DBBF0: clear the static data band for a soft reset --- */

void boot_clear_static_data_band(void) {
    static_clear_cursor = battle_wheel_angles;
    static_band_clear_count = static_data_clear_end - battle_wheel_angles;
    while (static_band_clear_count-- != 0) {
        *static_clear_cursor++ = 0;
    }

    static_clear_cursor = game_over_choice;
    static_band_clear_count = heap_arena_end_retail - game_over_choice;
    while (static_band_clear_count-- != 0) {
        *static_clear_cursor++ = 0;
    }

    static_clear_cursor = fog_off_color;
    static_band_clear_count = constants_clear_end - fog_off_color;
    while (static_band_clear_count-- != 0) {
        *static_clear_cursor++ = 0;
    }
}

/* --- 0x801DBCCC: whether the game is still running --- */

/*
 * game_is_running: whether the game is still running.
 *
 * Game: reads the word the main loop runs on (frame_loop_running): game_boot sets it and a shutdown
 *   clears it. The disc error screen uses it to stop waiting.
 * In: none.
 * Out: the word.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 game_is_running(void) {
    return frame_loop_running;
}

/* --- 0x801DBCD4: set the depth state and the full-screen quad coloured_strip_vertices --- */

void boot_set_depth_state_and_quad(void) {
    f32 fill;

    fn_80251AAC(0);
    fn_80251AD8(0);
    fn_80251B04(1, 7, 1);

    fill = 0.0f;
    coloured_strip_vertices[0].y = fill;
    coloured_strip_vertices[0].x = fill;
    coloured_strip_vertices[0].z = fill;
    coloured_strip_vertices[0].color = (u32)-1;
    coloured_strip_vertices[1].x = fill;
    coloured_strip_vertices[1].y = projection_state.height;
    coloured_strip_vertices[1].z = fill;
    coloured_strip_vertices[1].color = (u32)-1;
    coloured_strip_vertices[2].x = projection_state.width;
    coloured_strip_vertices[2].y = fill;
    coloured_strip_vertices[2].z = fill;
    coloured_strip_vertices[2].color = (u32)-1;
    coloured_strip_vertices[3].x = projection_state.width;
    coloured_strip_vertices[3].y = projection_state.height;
    coloured_strip_vertices[3].z = fill;
    coloured_strip_vertices[3].color = (u32)-1;

    primitive_coloured_strip_2d(&coloured_strip_vertices, 4, 0);
    fn_80251B04(1, 3, 1);
    fn_80251AAC(1);
    fn_80251AD8(1);
}

/* --- 0x801DBD9C: map a depth onto the screen depth range --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

float screen_depth_map_range(float value)
{
    if (value > -1.0f) {
        value = -1.0f;
    }

    if (value < -65535.0f) {
        ((void (*)(const char *, ...))debug_print_compiled_out)(depth_range_message, value);
    }

    return text_draw_depth -
           ((1.0f + value) / -65535.0f) *
               (text_draw_depth - projection_2d_near);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801DBE1C: the debug print, compiled out --- */

/* Disabled debug print: accepts a format and arguments and does nothing. */
void debug_print_compiled_out(int unused0, ...) {
}

/* --- 0x801DBE6C: enter a main mode --- */

void main_mode_enter(s32 index) {
    main_mode = index;
    main_mode_states[index] = 0;
}

/* --- 0x801DBE88: reset every game system --- */

void game_reset_every_system(void)
{
    u32 tick;

    reset_in_progress = 0;
    default_warp_reset_request = 0;
    (*(s32 *)&reset_button_state) = 0;
    reset_combo_start_tick = 0;
    reset_waiting_for_card = 0;
    reset_requested = 0;
    arena_reset();
    task_reset_with_layer_task();
    audio_system_start();
    texture_cache_reset(0x400);
    controller_reset_module();
    pad_rows_empty_stub();
    camera_reset_module();
    scene_light_set_defaults();
    matrix_stack_empty();
    draw_context_reset_stacks();
    actor_draw_init_float_records();
    model_chunk_clear_slots();
    (*(s32 *)&main_frame_count) = 0;
    (*(s32 *)&frame_rate_sample_frame) = 0;
    (*(s32 *)&frame_rate_measured) = 0;
    tick = OSGetTick();
    frame_pacing_tick_seconds = tick;
    tick = tick / ((SKIES_BUS_CLOCK / 4) / 1000);
    stick_input_locked = 0;
    player_resume_x = 3.4028235e38f;
    field_after_battle = 0;
    field_after_ship_battle = 0;
    minimap_hidden = 0;
    vsyncs_per_frame = 2;
    frame_rate_sample_seconds = tick;
    frame_pacing_tick_seconds = tick;
    *(u32 *)(event_flag_bits + 0x88) &= 0xFFFFFFEF;
    *(u32 *)(event_flag_bits + 0x88) |= 0x20;
    flags_clear_all();
    chunk_draw_make_ring();
    motion_set_node_callback(boot_empty_stub);
    play_time_start_alarm();
    text_reset_display_state();
}

/* --- 0x801DBF90: empty stub --- */

void boot_empty_stub(void) {
}

/* --- 0x801DBF94: per-frame system poll: the reset request and the disc --- */

void system_poll_reset_and_disc(s32 reset)
{
    char *strings = reset_poll_strings;
    s32 result = 0;
    s32 dvd_ready = fn_8023D160();

    if (reset_waiting_for_card != 0) {
        reset_requested = 1;
    } else {
        reset_requested = 0;

        if (reset_combo_wait_release != 0) {
            if (pad_record_table[0]->held != 0x1600) {
                reset_combo_wait_release = 0;
            }
        }

        if (default_warp_reset_request != 0) {
            reset_requested = 1;
        } else if ((reset_button_state & 2) != 0 && card_write_in_progress == 0) {
            reset_requested = 1;
        } else if (reset_combo_wait_release == 0) {
            if (pad_record_table[0]->held == 0x1600 &&
                pad_record_table[0]->substick_x == 0 &&
                pad_record_table[0]->substick_y == 0) {
                if ((*(u32 *)&reset_combo_start_tick) == 0) {
                    (*(u32 *)&reset_combo_start_tick) = OSGetTick();
                } else {
                    u32 elapsed = OSGetTick() - (*(u32 *)&reset_combo_start_tick);
                    u32 milliseconds = elapsed / ((SKIES_BUS_CLOCK >> 2) / 1000);
                    if (milliseconds >= 500) {
                        reset_requested = 1;
                    }
                }
            } else {
                (*(u32 *)&reset_combo_start_tick) = 0;
            }
        }
    }

    if (reset_requested != 0) {
        if (reset != 0) {
            if (card_write_in_progress != 0) {
                reset_waiting_for_card = 1;
            } else {
                audio_manager_stream_shutdown();
                if (dvd_ready == 0) {
                    goto set_result_one;
                }
                if (disc_error_message_for_status() == -1) {
                    goto set_result_two;
                }
set_result_one:
                result = 1;
                goto result_done;
set_result_two:
                result = 2;
result_done:
                ;
            }
        } else if (dvd_ready == 0) {
            result = 1;
        }
    }

    if (result == 1) {
        frame_loop_running = 0;
        session_loop_running = 0;
        game_shut_down();
        if (devkit_report_enabled != 0) {
            const char *format = strings + 0x9C;
            const char *message = reset_disc_ready_text;
            if (dvd_ready == 0) {
                message = strings + 0xB8;
            }
            OSReport(format, message);
            OSReport(strings + 0xD4, boot_source_name, 0x6F8);
        }
        OSResetSystem(1, 0, 0);
        for (;;) {
        }
    } else if (result == 2) {
        s32 had_error = devkit_report_enabled;
        boot_first_session = 0;
        reset_in_progress = 1;
        reset_combo_wait_release = 1;
        reset_waiting_for_card = 0;
        reset_button_state = 0;
        session_loop_running = 1;
        frame_loop_running = 0;
        if (had_error != 0) {
            OSReport(strings + 0xF4);
        }
    }
}

/* --- 0x801DC214: track the reset button --- */

void reset_button_track(void) {
    s32 reset = fn_802368A8();
    u32 state = reset_button_state;

    if ((state & 1) != 0) {
        if (reset == 0) {
            state &= ~1U;
            reset_button_state = state;
            reset_button_state = state | 2;
        }
    } else if (reset != 0) {
        reset_button_state = state | 1;
        if (devkit_report_enabled != 0) {
            OSReport(reset_button_message);
        }
    }
}

/* --- 0x801DC288: the main-mode dispatcher --- */

void main_mode_dispatch(void) {
    switch ((*(u32 *)&main_mode)) {
    case 0:
        game_reset_every_system();
        (*(u32 *)&main_mode) = 2;
        main_mode_states[MAIN_MODE_BOOT] = 0;
        break;
    case 2:
        sound_initialised = 1;
        sound_bank_load_and_wait(main_sound_bank_path1);
        fn_8026DEB8((s32)(fn_80237328() == 1));
        sound_bank_load_and_wait(main_sound_bank_path2);
        if (field_stage_requested == 0) {
            party_route.previous_route_id_00 = 2;
            party_route.route_id_04 = 2;
            party_route.route_letter_08 = 'a';
        }
        (*(u32 *)&main_mode) = 3;
        main_mode_states[MAIN_MODE_TITLE] = 0;
        break;
    case 3:
        controller_choose_active_pad();
        title_front_run_frame();
        break;
    case 6:
        field_mode_machine();
        break;
    case 7:
        battle_mode_state_machine();
        script_set_variable15(10000);
        field_after_battle = 1;
        break;
    case 9:
        ending_task_step();
        break;
    default:
        break;
    }

    file_request_pump_once();
    if (sound_initialised == 1) {
        sound_manager_update();
    }
    (*(s32 *)&main_frame_count)++;
}

/* --- 0x801DC3AC: track the reset button (a retail copy of reset_button_track) --- */

void reset_button_track_copy(void) {
    s32 reset = fn_802368A8();
    u32 state = reset_button_state;

    if ((state & 1) != 0) {
        if (reset == 0) {
            state &= ~1U;
            reset_button_state = state;
            reset_button_state = state | 2;
        }
    } else if (reset != 0) {
        reset_button_state = state | 1;
        if (devkit_report_enabled != 0) {
            OSReport(reset_button_message);
        }
    }
}

/* --- 0x801DC420: frame pacing --- */

#define OS_BUS_CLOCK (SKIES_BUS_CLOCK)

void frame_pacing_wait(void) {
    u32 now;
    u32 delta;

    now = OSGetTick();
    frame_pacing_tick_seconds = now;
    now /= OS_BUS_CLOCK >> 2;
    delta = now - frame_rate_sample_seconds;
    frame_pacing_tick_seconds = now;
    if (delta >= 0x7A120) {
        frame_rate_sample_seconds = now;
        frame_rate_measured = ((u32)main_frame_count - frame_rate_sample_frame) << 1;
        frame_rate_sample_frame = main_frame_count;
    }

    fn_8024F194(video_next_framebuffer, 1);
    video_end_frame();
    loader_clear_pending_flag();

    do {
        loader_step_all(0);
    } while ((fn_8023F704() - frame_start_retrace_count) < 1);

    if (video_unblank_pending != 0) {
        fn_8023F688(0);
        video_unblank_pending = 0;
    }

    fn_8023F614(video_next_framebuffer);
    fn_8023F4E4();
    render_note_frame_end();
    fn_8023E460();

    if (video_next_framebuffer == framebuffer_0) {
        video_next_framebuffer = framebuffer_1;
    } else {
        video_next_framebuffer = framebuffer_0;
    }
}

/* --- 0x801DC504: shut the game down --- */

void game_shut_down(void) {
    const char *mode;

    frame_pacing_wait();
    fn_8023F688(1);
    fn_8023F4E4();
    fn_8023E460();
    camera_request_reset_and_rearm();
    chunk_draw_free_ring();
    shutdown_hook_stub();
    texture_cache_free_loaded_list();
    deferred_free_arena();
    arena_clear_list_heads();
    font_free_all();
    render_texture_reset_cache();
    play_time_cancel_alarm();
    save_menu_teardown();
    controller_stop_motor_and_reset();
    audio_system_shutdown();

    if (vertex_stream_buffer != 0) {
        heap_free(heap_current_index, vertex_stream_buffer);
    }
    if (texture_cache_records != 0) {
        heap_free(heap_current_index, texture_cache_records);
    }
    if (texture_slot_buffer != 0) {
        heap_free(heap_current_index, texture_slot_buffer);
    }
    if (effect_system_buffer != 0) {
        heap_free(heap_current_index, effect_system_buffer);
    }
    if (render_matrix_stack_buffer != 0) {
        heap_free(heap_current_index, render_matrix_stack_buffer);
    }

    heap_destroy(main_heap);
    heap_destroy(text_heap);
    heap_destroy(sound_heap);
    heap_destroy(arena_heap);
    heap_destroy(deferred_heap);

    if (devkit_report_enabled != 0) {
        mode = session_loop_running != 0 ? shut_down_mode_running : shut_down_mode_idle;
        OSReport(shut_down_message, mode, boot_source_name, 0x4BA);
    }
}

/* --- 0x801DC62C: game boot --- */

#define HOST_SCALE 2

#define DISPLAY_LIST_SCALE 4

/*
 * skies: language (decision 0046). The European executable's game_boot (0x801DE2B8) gives
 * the arena heap 0x640000 bytes where the US one gives 0x600000: its field scripts carry four
 * languages (field/me250a.sct unpacks to 1,413,546 bytes against the US 840,318) and load
 * from that heap (field_script_load, arena_allocate_counted_list0). With the European scripts
 * the arena takes the European size; with the US disc alone it stays the US one. A language
 * mod's lines can be longer than the English, so it takes the European size too.
 */
extern int skies_language_european(void);
extern int skies_language_is_mod(void);
#define ARENA_HEAP_SIZE (skies_language_european() || skies_language_is_mod() ? 0x640000 : 0x600000)

/*
 * skies: language (decision 0048). The Japanese executable's game_boot gives the text heap
 * 0x120000 bytes where the US one gives 0x70000: FontData.JP (0xE3860 bytes,
 * text_setup_console_font) is read whole into it.
 */
extern int skies_language_japanese(void);
#define TEXT_HEAP_SIZE (skies_language_japanese() ? 0x120000 : 0x70000)

#define ALIGN32(pointer) ((char *)(((__UINTPTR_TYPE__)(pointer) + 0x1F) & ~(__UINTPTR_TYPE__)0x1F))

/*
 * Whole-function asm in the decomp. Written from its C reference (the decompiled source, game_boot).
 * porting rules: "Assembly-owned replacement boundaries" (game_boot) and "ABI
 * and data assumptions to preserve now".
 *
 * Keeps what the game can see: the arena layout globals, the five heaps and
 * their handles, the five fixed buffers, the 24 MB flag, and the order of every
 * subsystem init. Host changes:
 *
 * - No GQR fast-cast setup: the prelude's paired-single casts use those
 *   quantisation settings directly.
 * - devkit_report_enabled (set on development hardware with more than 24 MB) is 0: the
 *   port behaves as a retail console, whatever MEM1 size aurora is given.
 * - The fixed heaps and buffers are twice their retail size, because host
 *   structs holding pointers are larger; the display-list heap is four times, for
 *   aurora's longer lists (DISPLAY_LIST_SCALE). Element counts passed to the
 *   subsystems stay retail's. The last heap takes the rest of the arena as before.
 * - First boot is decided by the host. Retail tests boot_first_session, which the DOL
 *   initializes to 1; it reaches the other path only after a soft reset (a game
 *   over), where the host restarts the process (skies_restart, src/host/log.c).
 */

/* The SDK's GXRenderModeObj: 32-bit and smaller fields only, so the host layout
 * is retail's. */

/* The display-list heap holds the render arena (deferred_setup_arena). Aurora records lists in
 * its own, longer encoding (host-only commands carry 8-byte pointers), and a field's
 * lists reach about 0.5 MB each against the arena's retail 1.5 MB, so the heap and
 * the arena are four times their retail size. */

/* SDK calls (aurora, or the bridge for fn_X names). */

/* The game's heap allocator (src/game/include/heap.h). */

/* Game subsystems. */

/* Arena layout. */

/* Heap handles, the current heap index and the fixed buffers. */

static int booted;

/* Takes `size` bytes at the carving cursor for a new heap and returns its handle. */
static s32 carve_heap(u32 size)
{
    s32 heap;

    OSSetArenaLo(boot_arena_cursor);
    heap = heap_create(boot_arena_cursor, boot_arena_cursor + size);
    boot_arena_cursor = ALIGN32(boot_arena_cursor + size);
    return heap;
}

/*
 * game_boot: boots the game (arena, heaps, buffers, GX and every subsystem).
 *
 * Game: runs once before the boot logos; main calls it again after a game over, as the soft
 *   reset that brings back the logos and the title.
 * In: none. Reads the arena bounds (OSGetArenaLo/Hi) and the render mode video_render_mode.
 * Out: 1 when booted; 0 when one of the five fixed buffers can't be allocated.
 * Side effects: initialises the OS, DVD, VI and pad; carves the frame buffers and GX FIFO,
 *   the five game heaps (handles deferred_heap..main_heap) and the five fixed buffers
 *   (render_matrix_stack_buffer..vertex_stream_buffer); sets up GX and the renderer, then the game's subsystems in
 *   retail order; clears main_mode and main_mode_states[11]. On the host the heaps are larger
 *   (see header) and a second call restarts the process (skies_restart).
 * Confirmed: every port run boots through it (the development notes "Boot"); the second
 *   call: an autopilot soak from beside Shrine Island ended in a game over against a Pyri
 *   group and stopped on the trap here; with the restart the game returns to the boot logos
 *   and the title, and the new session ran 20,000 frames (PR #78; the development notes "A
 *   soft reset is main calling boot again, not OSResetSystem").
 */
int game_boot(void)
{
    s32 status;
    int i;

    if (booted) {
        /* Retail re-runs boot after a soft reset (aram_cache_save_directory, boot_clear_static_data_band,
         * aram_cache_restore_directory first); the host restarts the process instead
         * (skies_restart, src/host/log.c). */
        skies_restart();
    }
    booted = 1;

    OSInit();
    DVDInit();
    fn_8023DFB0();
    fn_80245758();
    boot_arena_lo = OSGetArenaLo();
    boot_arena_hi = OSGetArenaHi();

    devkit_report_enabled = 0;
    controller_clear_state();
    video_pick_render_mode();

    /* Frame buffers and the GX FIFO. Aurora presents its own framebuffer, but the
     * game passes these to VISetNextFrameBuffer and reuses one as a FIFO when it
     * recovers from a GPU hang, so they stay real memory. */
    boot_arena_cursor = boot_arena_lo;
    boot_arena_end = boot_arena_hi;
    framebuffer_0 = ALIGN32(boot_arena_cursor);
    framebuffer_1 = ALIGN32((char *)framebuffer_0 + 0xA5000);
    video_next_framebuffer = framebuffer_1;
    gx_fifo = ALIGN32((char *)framebuffer_1 + 0xA5000);
    boot_arena_cursor = ALIGN32((char *)gx_fifo + 0x40000);
    OSSetArenaLo(boot_arena_cursor);

    boot_arena_cursor = heap_init_descriptors(boot_arena_cursor, boot_arena_end, 5);
    (*(s32 *)&deferred_heap) = carve_heap(0x180000 * DISPLAY_LIST_SCALE);
    (*(s32 *)&arena_heap) = carve_heap(ARENA_HEAP_SIZE * HOST_SCALE);
    (*(s32 *)&sound_heap) = carve_heap(0x64000 * HOST_SCALE);
    (*(s32 *)&text_heap) = carve_heap(TEXT_HEAP_SIZE * HOST_SCALE);
    OSSetArenaLo(boot_arena_cursor);
    (*(s32 *)&main_heap) = heap_create(boot_arena_cursor, boot_arena_end);
    heap_set_current((*(s32 *)&main_heap));
    OSSetArenaLo(boot_arena_end);

    render_matrix_stack_buffer = heap_allocate_zeroed((*(volatile s32 *)&heap_current_index), 0x1000 * HOST_SCALE);
    effect_system_buffer = heap_allocate_zeroed((*(volatile s32 *)&heap_current_index), 0x80000 * HOST_SCALE);
    texture_cache_records = heap_allocate_zeroed((*(volatile s32 *)&heap_current_index), 0x6000 * HOST_SCALE);
    texture_slot_buffer = heap_allocate_zeroed((*(volatile s32 *)&heap_current_index), 0x12000 * HOST_SCALE);
    vertex_stream_buffer = heap_allocate_zeroed((*(volatile s32 *)&heap_current_index), 0x70000 * HOST_SCALE);
    if (render_matrix_stack_buffer == 0 || effect_system_buffer == 0 || texture_cache_records == 0 || texture_slot_buffer == 0 ||
        vertex_stream_buffer == 0) {
        return 0;
    }

    GXInit(gx_fifo, 0x40000);
    video_give_render_mode();
    fn_80251B70(video_render_mode->aa != 0 ? 2 : 0, 0);
    fn_80251D00(video_render_mode->field_rendering, video_render_mode->xfbHeight < video_render_mode->viHeight);
    fn_80251A58(1, 4, 5, 0);
    ((void (*)(u8, u32, u8))fn_80251B04)(1, 3, 1);
    ((void (*)(u8))fn_80251AAC)(1);
    fn_8024EEE8(boot_clear_colour, 0xFFFFFF);
    ((void (*)(void *, u8))fn_8024F194)(video_next_framebuffer, 1);
    fn_8024F178(0);
    video_show_frame();
    fn_8023DCCC((void *)reset_button_track_copy);
    video_install_watchdog();
    video_reset_fifo_pointers(0x3C000, 0x10000);
    /* The second argument is the heap handle, which render_setup_for_screen_size declares as a pointer. */
    render_setup_for_screen_size(video_render_mode, (void *)(__INTPTR_TYPE__)(*(s32 *)&arena_heap), ARENA_HEAP_SIZE * HOST_SCALE);
    render_matrix_stack_setup(render_matrix_stack_buffer, 0x40);
    effect_system_reset(effect_system_buffer);
    shape_set_output_buffer(vertex_stream_buffer);
    render_set_depth_test(1, 3, 1);
    view_set_aspect_scales(1.1f, 1.0f);              /* lbl_8034BED8, lbl_8034BEB4 */
    render_texture_install_tables(texture_cache_records, 0x400, texture_slot_buffer, 0x400);   /* 0x400 records of 0x18 bytes, 0x400 slots of 0x48 */
    chunk_cpu_set_word_7ed8(1.0f / 255.0f);           /* lbl_8034BEDC */
    motion_set_unwrapped_blend(1);
    model_draw_install_default_config();
    render_set_clear_colour(0, 0, 0);
    render_camera_clear_view_slot();

    status = heap_check((*(s32 *)&main_heap));
    if (status == -1) {
        ((void (*)(const char *, ...))debug_print_compiled_out)(game_boot_message);        /* "mem allocate error OSCheckHeap" */
    }
    boot_heap_check_result = status;
    lbl_80347554 = 0;
    lbl_80347558 = 0;
    lbl_80347688 = 0;
    lbl_80347680 = 0;
    text_setup_console_font();
    fade_discard_overlay_quads();
    boot_hook_stub();
    video_unblank_pending = 1;
    deferred_setup_arena();
    deferred_forget_model_lists_copy();
    deferred_enable_sorting();
    fade_wipe_clear_globals();
    main_mode = 0;
    for (i = 0; i < 11; i++) {
        main_mode_states[i] = 0;
    }
    title_front_reset_state_words();
    return 1;
}
