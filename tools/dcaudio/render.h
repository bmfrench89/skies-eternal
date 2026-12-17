/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Runs one music sequence through the Dreamcast's own sound driver on an emulated AICA
 * (render.c).
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

#define DC_RATE 44100

/* A change of the sequence's state: the frame it was seen at, whether it plays, and its
 * read position in the sequence data. */
typedef struct {
    long at;
    uint32_t playing;
    uint32_t position;
} DcEvent;

typedef struct {
    int16_t *pcm; /* interleaved stereo */
    long frames;
    DcEvent *events;
    size_t event_count;
    /* The frames at which the driver's pass count (port 0's status word 6, 0x12618) went
     * up the first two times: a looping sequence's jumps back to its loop. */
    long loop_marks[2];
    int loop_mark_count;
} DcRender;

typedef struct {
    const uint8_t *data;
    size_t size;
} DcBlob;

/* Once, before any render (the emulator's tables). */
void dc_render_init(void);

/* Renders `song` of SMSB `bank` with the driver and the banks (MLT files, loaded in
 * order) for up to max_seconds, silencing the MIDI channels set in mute_mask. Stops early
 * once the sequence has ended, or parked, and the output has been quiet for half a second.
 * Thread-safe. Returns 0 and a reason in err on failure. */
int dc_render(DcBlob driver, const DcBlob *banks, int bank_count, uint32_t bank, uint32_t song,
              uint32_t mute_mask, long max_seconds, DcRender *out, char *err, size_t err_size);

void dc_render_free(DcRender *render);
