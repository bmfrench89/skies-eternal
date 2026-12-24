#ifndef BATTLE_BOOT_TRANSITION_LOOP_H
#define BATTLE_BOOT_TRANSITION_LOOP_H

typedef unsigned char u8;
typedef signed short s16;
typedef signed int s32;
typedef unsigned int u32;

extern u8 disc_error_messages[];
extern s32 disc_error_latch;
extern void* main_heap;
extern void* text_heap;
extern void* sound_heap;
extern void* arena_heap;
extern void* deferred_heap;

extern float text_style_get_depth(void);
extern void text_style_set_depth(float value);
extern void text_colour_stack_push(void);
extern void text_style_set_colour(s32 value);
extern void text_colour_stack_pop(s32 value);
extern void text_queue_at_position(s16 x, s16 y, void* data);
extern void text_draw_queued_records(void);
extern void rumble_stop_and_clear(s32 channel);
extern void frame_pacing_wait(void);
extern void boot_store_three_words(u32 value_00, u32 value_04, u32 value_08);
extern void controller_read_pads(void);
extern void controller_update_directions(void);
extern void pad_rows_update(void);
extern void system_poll_reset_and_disc(s32 reset);
extern void loader_cache_drive_status(void);
extern void loader_cached_drive_status(void);
extern s32 game_is_running(void);
extern void fn_8024E020(void);
extern void shutdown_hook_stub(void);
extern void controller_stop_motor_and_reset(void);
extern void audio_manager_stream_shutdown(void);
extern void fn_80281464(void);
extern void heap_destroy(void* ptr);
extern void OSResetSystem(s32 reset, s32 reset_code, s32 force_menu);
extern s32 DVDGetDriveStatus(void);

s32 disc_error_show_until_recovered(void);
s32 disc_error_message_for_status(void);

#endif
