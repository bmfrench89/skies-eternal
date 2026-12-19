/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Renders one Dreamcast Skies of Arcadia music sequence to 44.1 kHz stereo PCM by
 * running the game's own sound driver (BONITO.DRV, Sega "bonito ver.2.00") on an
 * emulated AICA (Highly Theoretical's ARM7 + AICA core).
 *
 * Because it links Highly Theoretical, dcaudio is GPLv3. It is a separate program the
 * user runs on their own discs; nothing of it is linked into the port.
 *
 * A mute mask silences the MIDI channels whose bits are set: every MUTE_STEP samples,
 * each voice the driver has given one of them is set to full attenuation. The driver
 * runs exactly as without it, so renders with different masks stay sample-aligned and
 * add up to the full mix (stems for the world-map songs, README.md).
 *
 * Besides the samples it logs each change of the sequence's state: the frame, whether it
 * plays, and its read position. It stops early once the sequence has stopped, or its read
 * position has stood still for PARK_SECONDS, and the output has then been silent for half
 * a second (cut.c trims and classifies from the log).
 *
 * Driver contract (from disassembly of BONITO.DRV; docs in README.md):
 * - the image starts at file offset 0x20 and loads at AICA address 0;
 * - the driver writes 0xFF to word 0xF8 at reset and "EXEC" when it is ready;
 * - bank tables are 8-byte {address, size} entries: 0x14000 + 8 * bank for SMSB
 *   (sequences), 0x14080 SMPB (instruments), 0x14100 SOSB, 0x14200 SFPB, 0x14280 SFOB;
 * - up to 32 commands of 16 bytes go at 0x12200, then byte 0x12400 is set to 1;
 * - command 0x01 starts a sequence: byte 2 port, 3 SMSB bank, 4 song, 5 priority;
 * - port 0's status block is at 0x12600: word 0 is 1 while its sequence plays and 0
 *   once it has ended, word 6 counts the passes of a looping sequence (it goes up as the
 *   sequence jumps back), word 7 a read position in the sequence data, word 8 a beat count;
 * - the voice table at 0x10000 has a 0x40-byte entry per AICA channel, in channel order:
 *   word 0's low byte is non-zero while the voice is in use, word 1's second byte is the
 *   MIDI channel (track) that started it. The channel's total level (TL) is the high
 *   byte of AICA register 0x28 + 0x80 * channel.
 */
#include "render.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dcsound.h"
#include "sega.h"
#include "yam.h"

#define EXEC_MAGIC 0x43455845u /* "EXEC" */
#define STEP 64                  /* samples between status reads */
#define PARK_SECONDS 10          /* a read position held this long is a parked rest */
#define SILENT 8                 /* |sample| at or below this counts as silence */
#define MUTE_STEP 16             /* samples between mutes with a mask */

typedef struct {
    void *dc;
    uint32_t mute_mask;
} Machine;

static void say(char *err, size_t size, const char *format, ...) {
    va_list args;
    va_start(args, format);
    vsnprintf(err, size, format, args);
    va_end(args);
}

static uint32_t le32(const uint8_t *p) {
    return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24;
}

/* Sets every voice of a muted MIDI channel to full attenuation. */
static void mute_voices(Machine *m) {
    void *yam = dcsound_get_yam_state(m->dc);
    for (uint32_t v = 0; v < 64; v++) {
        uint32_t entry = 0x10000 + v * 0x40;
        if (!(dcsound_getword(m->dc, entry) & 0xFF))
            continue;
        if (m->mute_mask >> ((dcsound_getword(m->dc, entry + 4) >> 8) & 0xF) & 1)
            yam_aica_store_reg(yam, v * 0x80 + 0x28, 0xFF00, 0xFF00, NULL);
    }
}

/* An MLT is a 0x20-byte "SMLT" header and 0x20-byte unit entries: tag, bank, AICA
 * address, reserved size, file offset and size (0xFFFFFFFF when the unit is not in
 * this file). Each present unit is copied to its address and entered in its table. */
static int load_mlt(Machine *m, DcBlob mlt) {
    uint32_t count;
    if (mlt.size < 0x20 || memcmp(mlt.data, "SMLT", 4) != 0)
        return 0;
    count = le32(mlt.data + 8);
    for (uint32_t i = 0; i < count && 0x40 + i * 0x20 <= mlt.size; i++) {
        const uint8_t *unit = mlt.data + 0x20 + i * 0x20;
        uint32_t bank = le32(unit + 4), address = le32(unit + 8);
        uint32_t offset = le32(unit + 16), length = le32(unit + 20);
        uint32_t table = 0;
        if (offset == 0xFFFFFFFFu)
            continue;
        if ((uint64_t)offset + length > mlt.size || (uint64_t)address + length > 0x200000)
            return 0;
        dcsound_upload_to_ram(m->dc, address, (void *)(mlt.data + offset), length);
        if (!memcmp(unit, "SMSB", 4))
            table = 0x14000;
        else if (!memcmp(unit, "SMPB", 4))
            table = 0x14080;
        else if (!memcmp(unit, "SOSB", 4))
            table = 0x14100;
        else if (!memcmp(unit, "SFPB", 4))
            table = 0x14200;
        else if (!memcmp(unit, "SFOB", 4))
            table = 0x14280;
        if (table) {
            dcsound_setword(m->dc, table + bank * 8, address);
            dcsound_setword(m->dc, table + bank * 8 + 4, length);
        }
    }
    return 1;
}

static int run(Machine *m, long samples, int16_t *buffer) {
    while (samples > 0) {
        uint32_t got = samples > 4096 ? 4096 : (uint32_t)samples;
        if (m->mute_mask) {
            mute_voices(m);
            if (got > MUTE_STEP)
                got = MUTE_STEP;
        }
        if (dcsound_execute(m->dc, 0x7FFFFFFF, buffer, &got) < 0)
            return 0;
        buffer += 2 * got;
        samples -= got;
    }
    return 1;
}

void dc_render_init(void) { sega_init(); }

static int grow(void **items, size_t *capacity, size_t need, size_t item) {
    if (need <= *capacity)
        return 1;
    size_t next = *capacity ? *capacity : 1024;
    while (next < need)
        next *= 2;
    void *bigger = realloc(*items, next * item);
    if (bigger == NULL)
        return 0;
    *items = bigger;
    *capacity = next;
    return 1;
}

int dc_render(DcBlob driver, const DcBlob *banks, int bank_count, uint32_t bank, uint32_t song,
              uint32_t mute_mask, long max_seconds, DcRender *out, char *err, size_t err_size) {
    int16_t scratch[2 * 441]; /* the start-up's output, thrown away */
    Machine m = {0};
    void *state;
    long waited = 0, sounded = 0, moved = 0, limit = (long)DC_RATE * max_seconds;
    uint32_t last_playing = 0xFFFFFFFFu, last_position = 0xFFFFFFFFu, last_pass = 0;
    size_t pcm_capacity = 0, event_capacity = 0;
    int ok = 0;
    memset(out, 0, sizeof *out);
    if (driver.size <= 0x20) {
        say(err, err_size, "the sound driver is too short");
        return 0;
    }
    state = malloc(sega_get_state_size(2));
    if (state == NULL) {
        say(err, err_size, "out of memory");
        return 0;
    }
    sega_clear_state(state, 2);
    m.dc = sega_get_dcsound_state(state);
    m.mute_mask = mute_mask;
    dcsound_upload_to_ram(m.dc, 0, (void *)(driver.data + 0x20), (uint32_t)(driver.size - 0x20));
    while (dcsound_getword(m.dc, 0xF8) != EXEC_MAGIC) {
        if (waited > (long)DC_RATE * 5 || !run(&m, 441, scratch)) {
            say(err, err_size, "the sound driver never reported EXEC");
            goto done;
        }
        waited += 441;
    }
    /* The driver clears its bank tables while it starts, so banks load after EXEC. */
    for (int i = 0; i < bank_count; i++) {
        if (!load_mlt(&m, banks[i])) {
            say(err, err_size, "a sound bank doesn't load (not an MLT, or past sound RAM)");
            goto done;
        }
    }
    dcsound_setword(m.dc, 0x12200, 0x01u | bank << 24); /* command, -, port 0, bank */
    dcsound_setword(m.dc, 0x12204, song | 0x7Fu << 8);  /* song, priority */
    dcsound_setword(m.dc, 0x12208, 0);
    dcsound_setword(m.dc, 0x1220C, 0);
    dcsound_setword(m.dc, 0x12400, 1);
    for (long at = 0; at < limit; at += STEP) {
        uint32_t playing, position;
        int16_t *block;
        if (!grow((void **)&out->pcm, &pcm_capacity, (size_t)(at + STEP) * 2, sizeof(int16_t))) {
            say(err, err_size, "out of memory");
            goto done;
        }
        block = out->pcm + at * 2;
        if (!run(&m, STEP, block)) {
            say(err, err_size, "emulation error");
            goto done;
        }
        out->frames = at + STEP;
        for (int i = 0; i < 2 * STEP; i++)
            if (block[i] > SILENT || block[i] < -SILENT)
                sounded = at + i / 2 + 1;
        playing = dcsound_getword(m.dc, 0x12600);
        position = dcsound_getword(m.dc, 0x1261C);
        {
            uint32_t pass = dcsound_getword(m.dc, 0x12618);
            if (pass > last_pass && out->loop_mark_count < 2)
                out->loop_marks[out->loop_mark_count++] = at + STEP;
            last_pass = pass;
        }
        if (playing != last_playing || position != last_position) {
            if (!grow((void **)&out->events, &event_capacity, out->event_count + 1, sizeof(DcEvent))) {
                say(err, err_size, "out of memory");
                goto done;
            }
            out->events[out->event_count++] = (DcEvent){at + STEP, playing, position};
            last_playing = playing;
            last_position = position;
            moved = at + STEP;
        }
        /* ended, or parked on a rest, and quiet for half a second */
        if ((!playing || at + STEP - moved >= (long)DC_RATE * PARK_SECONDS) && at + STEP - sounded >= DC_RATE / 2)
            break;
    }
    ok = 1;
done:
    free(state);
    if (!ok)
        dc_render_free(out);
    return ok;
}

void dc_render_free(DcRender *render) {
    free(render->pcm);
    free(render->events);
    memset(render, 0, sizeof *render);
}
