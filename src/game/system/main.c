#include "field_script_state.h"
#include "coloured_vertex.h"
#include "scene_hooks.h" /* port: the 2.0 scene path (off by default) */
typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;

typedef struct MainView {
    u32 mode_00;
    u16 width_04;
    u16 height_06;
    u8 pad_08[0x10];
    u8 enabled_18;
} MainView;

extern ColouredVertex fade_quad[4];   /* full-screen fade quad */
extern u32 main_fade_quad_colors[4];          /* its four corner colours */
extern FieldScriptState field_script_state;
extern int boot_first_session;
extern int reset_in_progress;             /* frame loop: skip the game update when set */
extern int card_write_in_progress;
extern int session_loop_running;             /* session loop keeps running while set */
extern int frame_loop_running;             /* frame loop keeps running while set */
/* skies: language (decision 0046, src/features/language). */
extern int skies_language_european(void);
extern int skies_language_script_value(void);
extern unsigned char script_byte_variables[];
extern int main_mode;             /* game mode */
extern int devkit_report_enabled;             /* report the reset */
extern u32 frame_start_retrace_count;
extern void *deferred_callback;
extern MainView *video_render_mode;
extern const char main_loop_message[];    /* "[System] OSResetSystem (%s:%d)\n" */
extern const char boot_source_name[7];   /* "main.c" */

extern int game_boot(void);
extern u32 fn_8023F704(void);
extern void video_start_frame(void);
extern int fn_8023F774(void);
extern void render_note_frame_start(int);
extern void fn_8025228C(u32 field, float left, float top, float width, float height, float near, float far);
extern void render_set_clear_colour(int, int, int);
extern void primitive_coloured_strip_2d(ColouredVertex *vertices, int count, int blend);
extern void controller_read_pads(void);
extern void controller_update_directions(void);
extern void pad_rows_update(void);
extern void system_poll_reset_and_disc(int);
extern void deferred_frame_reset(int);
extern void deferred_replay_sorted(int);
extern void main_mode_dispatch(void);
extern void script_fade_overlay_draw(void);
extern void deferred_callback_run(void);
extern void fade_wipe_draw(void);
extern void message_window_draw(void);
extern void text_draw_queued_records(void);
extern void fade_flush_quads(void);
extern void loader_cache_drive_status(void);
extern void disc_error_show_until_recovered(void);
extern void frame_pacing_wait(void);
extern void game_shut_down(void);
extern int disc_error_message_for_status(void);
extern void OSReport(const char *format, ...);
extern void OSResetSystem(int reset, u32 reset_code, int force_menu);
extern void skies_save_state_poll(void); /* src/features/savestate/save_state.c */
extern void skies_options_poll(void);    /* src/features/options/options_screen.cpp */

/*
 * Game entry point. Runs sessions until session_loop_running clears; each session (game_boot) runs frames until
 * frame_loop_running clears. A frame sets the viewport when the view is enabled, draws the four-colour fade quad (blended
 * when any corner is not opaque), runs the per-frame systems and, unless reset_in_progress is set, the game update, with
 * the mode-6 effect script_fade_overlay_draw before or after the object updates depending on the phase threshold. Afterwards it
 * optionally reports and resets the console, then halts.
 */
void skies_game_main(void)
{
    MainView *view;
    int blend;
    int i;

    boot_first_session = 1;
    reset_in_progress = 0;
    card_write_in_progress = 0;
    session_loop_running = 1;
    while (session_loop_running) {
        frame_loop_running = game_boot();
        while (frame_loop_running) {
            skies_save_state_poll(); /* port: nothing of a frame is under way here (save_state.c) */
            skies_options_poll();    /* port: nor here, for the options in the game */
            frame_start_retrace_count = fn_8023F704();
            video_start_frame();
            render_note_frame_start(0);
            view = video_render_mode;
            if (view->enabled_18) {
                fn_8025228C(fn_8023F774(), 0.0f, 0.0f, view->width_04, view->height_06, 0.0f, 1.0f);
            }
            blend = 0;
            render_set_clear_colour(0, 0, 0);
            for (i = 0; i < 4; i++) {
                fade_quad[i].color = main_fade_quad_colors[i];
                if ((main_fade_quad_colors[i] & 0xFF000000) != 0xFF000000) {
                    blend = 1;
                }
            }
            primitive_coloured_strip_2d(fade_quad, 4, blend);
            controller_read_pads();
            controller_update_directions();
            pad_rows_update();
            system_poll_reset_and_disc(1);
            if (reset_in_progress == 0) {
                /* skies: language. The European executable's main (0x801DE7E8, at 0x801DE980)
                 * writes the chosen language into script byte 87 every frame, so a new game,
                 * a load or a reset never leaves it at another value; its scripts test it on
                 * every line (0 English, 1 French, 2 Spanish, 3 German). With the US disc
                 * alone, nothing is written. */
                if (skies_language_european()) {
                    script_byte_variables[0x57] = (unsigned char)skies_language_script_value();
                }
                deferred_frame_reset(1);
                main_mode_dispatch();
                deferred_replay_sorted(1);
                if (skies_scene_live != 0) {
                    skies_scene_tasks_done(); /* port: what follows lies over the scene (decision 0054) */
                }
                if (main_mode == 6 && field_script_state.phase < -1.023f) {
                    script_fade_overlay_draw();
                }
                if (deferred_callback != 0) {
                    message_window_draw();
                    text_draw_queued_records();
                    if (main_mode == 6) {
                        deferred_callback_run();
                    }
                    fade_wipe_draw();
                } else {
                    if (main_mode == 6) {
                        deferred_callback_run();
                    }
                    fade_wipe_draw();
                    message_window_draw();
                    text_draw_queued_records();
                }
                if (main_mode == 6 && field_script_state.phase >= -1.023f) {
                    script_fade_overlay_draw();
                }
                fade_flush_quads();
                loader_cache_drive_status();
                if (disc_error_message_for_status() != -1) {
                    disc_error_show_until_recovered();
                }
                frame_pacing_wait();
            }
        }
        game_shut_down();
    }
    if (devkit_report_enabled) {
        OSReport(main_loop_message, boot_source_name, 0x242);
    }
    OSResetSystem(1, 0, 0);
    for (;;) {
    }
}
