/*
 * disc_error: the disc-error screen.
 *
 * disc_error_message_for_status maps the drive's status to one of five messages (fatal error, no disc,
 * cover open, wrong disc, read retry) and latches disc_error_latch for the three that
 * mean the disc left the drive. disc_error_show_until_recovered is the modal loop that shows the
 * message, three lines of text from disc_error_messages, until the drive recovers, or shuts
 * the game down and resets the console when a reset is asked for.
 */

#include "battle/boot/transition_loop.h"

typedef struct {
    s16 x;
    s16 y;
    u8 data[0x40];
} DiscMessageLine;

typedef struct {
    DiscMessageLine entries[3];
} DiscMessage;

extern int disc_error_latch;

/* skies: --disc-error, for seeing this screen (src/devtools/disc_status.c). */
int skies_drive_status(int status);

void disc_error_clear_latch(void);
int disc_error_read_latch(void);
s32 disc_error_show_until_recovered(void);
s32 disc_error_message_for_status(void);

/* --- 0x801D14F8: clear the disc-left-the-drive latch --- */

/* Clears the disc-error latch that disc_error_message_for_status sets. */
void disc_error_clear_latch(void) {
    disc_error_latch = 0;
}

/* --- 0x801D1504: read the latch --- */

/* Returns the disc-error latch that disc_error_message_for_status sets. */
int disc_error_read_latch(void) {
    return disc_error_latch;
}

/* --- 0x801D150C: show the message until the drive recovers --- */

/*
 * Modal disc-error screen: each frame shows the three-line message for
 * the current drive state until the drive recovers (-1), or destroys the
 * heaps and hot-resets the console when a reset is requested.
 */
s32 disc_error_show_until_recovered(void) {
    DiscMessageLine* entry;
    s32 running = 1;
    float saved = text_style_get_depth();

    text_style_set_depth(lbl_8034BD58);
    text_colour_stack_push();
    text_style_set_colour(-1);
    rumble_stop_and_clear(0);

    while (running != 0) {
        s32 status;

        frame_pacing_wait();
        boot_store_three_words(0xFF000000, 0xFF000000, 0xFF000000);
        controller_read_pads();
        controller_update_directions();
        pad_rows_update();
        system_poll_reset_and_disc(1);
        loader_cache_drive_status();
        loader_cached_drive_status();

        status = disc_error_message_for_status();
        if (status != -1) {
            s32 i;

            /* five messages: fatal, no disc, cover open, wrong disc, read retry */
            entry = ((DiscMessage*)disc_error_messages)[status].entries;
            for (i = 0; i < 3; i++, entry++) {
                if (entry->x == 0 && entry->y == 0) {
                    /* skies: from the European disc alone the table has the text but not the
                     * places: that executable (0x801D2B8C) draws each message as one string at
                     * (0x44, 0xCC), its lines 24 apart, which are the US lines' places. */
                    text_queue_at_position(0x44, (s16)(0xCC + 24 * i), entry->data);
                    continue;
                }
                text_queue_at_position(entry->x, entry->y, entry->data);
            }
            text_draw_queued_records();
        }

        if (status == -1) {
            running = 0;
        }

        /* reset requested: shut down and restart */
        if (game_is_running() == 0) {
            fn_8024E020();
            fn_8024E020();
            fn_8024E020();
            shutdown_hook_stub();
            controller_stop_motor_and_reset();
            audio_manager_stream_shutdown();
            fn_80281464();
            heap_destroy(main_heap);
            heap_destroy(text_heap);
            heap_destroy(sound_heap);
            heap_destroy(arena_heap);
            heap_destroy(deferred_heap);
            OSResetSystem(1, 0, 0);
            for (;;) {
            }
        }
    }

    text_colour_stack_pop(1);
    text_style_set_depth(saved);
    return 0;
}

/* --- 0x801D168C: the message for the drive status --- */

/*
 * Maps DVDGetDriveStatus to a disc-error message index (0..4), or -1
 * when there is no error to show. No disc, cover open and wrong disc
 * also set the disc-error latch.
 */
s32 disc_error_message_for_status(void) {
    s32 status = skies_drive_status(DVDGetDriveStatus()) + 1; /* skies: --disc-error */

    switch (status) {
    /* DVD_STATE_FATAL_ERROR (-1) */
    case 0:
        return 0;
    /* DVD_STATE_NO_DISK */
    case 5:
        disc_error_latch = 1;
        return 1;
    /* DVD_STATE_COVER_OPEN */
    case 6:
        disc_error_latch = 1;
        return 2;
    /* DVD_STATE_WRONG_DISK */
    case 7:
        disc_error_latch = 1;
        return 3;
    /* DVD_STATE_RETRY */
    case 12:
        return 4;
    }

    return -1;
}
