#ifndef BATTLE_BOOT_SCENE_FRAME_H
#define BATTLE_BOOT_SCENE_FRAME_H

typedef unsigned char u8;
typedef signed int s32;
typedef unsigned int u32;

extern const char shut_down_message[];
extern const char shut_down_mode_idle[0x9];
extern void* heap_current_index;
extern s32 devkit_report_enabled;
extern u32 frame_rate_measured;
extern u32 frame_rate_sample_frame;
extern u32 main_frame_count;
extern u32 frame_rate_sample_seconds;
extern u32 frame_pacing_tick_seconds;
extern void* vertex_stream_buffer;
extern void* texture_slot_buffer;
extern void* texture_cache_records;
extern void* effect_system_buffer;
extern void* render_matrix_stack_buffer;
extern u32 frame_start_retrace_count;
extern u8 video_unblank_pending;
extern void* main_heap;
extern void* text_heap;
extern void* sound_heap;
extern void* arena_heap;
extern void* deferred_heap;
extern void* video_next_framebuffer;
extern void* framebuffer_1;
extern void* framebuffer_0;
extern s32 session_loop_running;
extern const char boot_source_name[0x7];
extern const char shut_down_mode_running[0x8];

extern u32 OSGetTick(void);
extern void OSReport(const char* format, ...);

extern void heap_destroy(void* ptr);
extern void heap_free(void* heap, void* ptr);
extern void camera_request_reset_and_rearm(void);
extern void save_menu_teardown(void);
extern void loader_step_all(s32 unused0);
extern void loader_clear_pending_flag(void);
extern void shutdown_hook_stub(void);
extern void deferred_free_arena(void);
extern void video_end_frame(void);
extern void controller_stop_motor_and_reset(void);
extern void arena_clear_list_heads(void);
extern void font_free_all(void);
extern void audio_system_shutdown(void);
extern void texture_cache_free_loaded_list(void);
extern void play_time_cancel_alarm(void);
extern void chunk_draw_free_ring(void);
extern void fn_8023E460(void);
extern void fn_8023F4E4(void);
extern void fn_8023F614(void* arg0);
extern void fn_8023F688(s32 arg0);
extern u32 fn_8023F704(void);
extern void fn_8024F194(void* arg0, s32 arg1);
extern void render_note_frame_end(void);
extern void render_texture_reset_cache(void);

void frame_pacing_wait(void);
void game_shut_down(void);

#endif
