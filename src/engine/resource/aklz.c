/*
 * aklz: decoding AKLZ, the LZ compression of the game's disc files.
 *
 * aklz_decode_slice decodes a slice of the stream and keeps its state, so a stepped
 * loader can decode as the file arrives. aklz_decode_file_sync decodes a whole file for a
 * synchronous load, taking its bytes from aklz_next_byte_sync, which reads the file in
 * 0x20000-byte chunks as they are needed.
 */

#include "loader.h"

extern void disc_error_show_until_recovered(void);
extern s32 disc_error_message_for_status(void);
extern void system_poll_reset_and_disc(s32 reset);
extern s32 fn_8023AB88(void *stream, void *buffer, s32 size, s32 offset, void (*callback)(void), s32 priority);
extern s32 fn_8023CD10(void *stream);

s32 aklz_next_byte_sync(SkiesLoader *state, u8 *out);
void aklz_decode_slice(SkiesLoader *loader);
void aklz_decode_file_sync(SkiesLoader *loader);

/* --- 0x801C6E14: next compressed byte of a synchronous load, reading 0x20000-byte chunks as needed --- */

/*
 * Departure from the decomp: the record is the host layout in
 * loader.h.
 * Port rule: preserve retail ABI and data assumptions.
 */

s32 aklz_next_byte_sync(SkiesLoader *state, u8 *out) {
    s32 size;
    s32 marker;

    if (state->position >= state->total) {
        return 0;
    }

    state->index &= ((u32)-1 >> 15);
    if (state->index == 0) {
        if (state->offset + 0x20000 < state->total) {
            size = 0x20000;
        } else {
            size = state->total - state->offset;
        }
        size = (size + 0x1F) & ~0x1F;
        fn_8023AB88(state->file, state->chunk, size, state->offset, 0, 2);
        while (fn_8023CD10(state->file) != 0) {
            system_poll_reset_and_disc(0);
            marker = disc_error_message_for_status();
            if (marker != -1) {
                disc_error_show_until_recovered();
            }
        }
        state->offset += size;
    }

    *out = ((u8 *)state->chunk)[state->index++];
    state->position++;
    return 1;
}

/* --- 0x801C6F1C: AKLZ slice decode --- */

/*
 * Departure from the decomp: the
 * record is the host layout in loader.h. The decoding is retail's.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * LZSS with a 0x1000-byte window: a flag byte selects literals or (offset, length)
 * references, each output byte also goes to the window. It returns to the stepper
 * when the chunk is used up (step 6 reads the next) or the input ends (state 4).
 */

static inline s32 aklz_decode_slice_read(SkiesLoader *loader, u8 *out)
{
    if (loader->position >= loader->total) {
        return 0;
    }
    loader->index &= ((u32)-1 >> 15);
    *out = ((u8 *)loader->chunk)[loader->index++];
    loader->position++;
    return 1;
}

/*
 * aklz_decode_slice: decodes one slice of an AKLZ (LZSS) chunk.
 *
 * Game: the decompression step of every compressed file load, run by the loader's stepper
 *   a slice at a time across frames.
 * In: loader, the loader record (loader.h): input chunk, position, 0x1000-byte window.
 * Out: nothing; returns to the stepper when the chunk is used up (step 6 reads the next)
 *   or the input ends (state 4).
 * Side effects: writes the output and the window, advances the record.
 * Confirmed: Dolphin vs port frame traces of the Antonio intro: in Dolphin a frame that
 *   decodes an AKLZ chunk stretches to three fields, where the port gives the decoding no
 *   time, which is the remaining 2-frame difference at the intro
 *   (the development notes "Milestone 3").
 */
void aklz_decode_slice(SkiesLoader *loader)
{
    u8 value;
    u32 flags;
    s32 ok;
    s32 k;
    s32 offset;
    s32 length;
    u8 *output;

    output = (u8 *)loader->buffer;
    for (;;) {
        switch (loader->decoder_step) {
        case 1:
            flags = loader->flags >> 1;
            loader->flags = flags;
            if ((flags & 0x100) == 0) {
                ok = aklz_decode_slice_read(loader, &value);
                if (ok == 0) {
                    loader->state = 4;
                    loader->decoder_step = 0;
                    return;
                }
                loader->flags = value | 0xFF00;
                if (loader->flags & 1) {
                    loader->decoder_step = 2;
                } else {
                    loader->decoder_step = 3;
                }
                if (loader->index >= 0x20000) {
                    loader->step = 6;
                    return;
                }
                break;
            }
            if (loader->flags & 1) {
                loader->decoder_step = 2;
            } else {
                loader->decoder_step = 3;
            }
            break;
        case 2:
            ok = aklz_decode_slice_read(loader, &value);
            if (ok == 0) {
                loader->state = 4;
                loader->decoder_step = 0;
                return;
            }
            output[loader->count++] = value;
            loader->window[loader->fill++] = value;
            loader->fill &= ((u32)-1 >> 20);
            loader->decoder_step = 1;
            if (loader->index >= 0x20000) {
                loader->step = 6;
                return;
            }
            break;
        case 3:
            ok = aklz_decode_slice_read(loader, &loader->low);
            if (ok == 0) {
                loader->state = 4;
                loader->decoder_step = 0;
                return;
            }
            loader->decoder_step = 4;
            if (loader->index >= 0x20000) {
                loader->step = 6;
                return;
            }
        case 4:
            ok = aklz_decode_slice_read(loader, &loader->high);
            if (ok == 0) {
                loader->state = 4;
                loader->decoder_step = 0;
                return;
            }
            offset = loader->low | ((loader->high & 0xF0) << 4);
            length = (loader->high & 0x0F) + 2;
            for (k = 0; k <= length; k++) {
                value = loader->window[(offset + k) & ((u32)-1 >> 20)];
                output[loader->count++] = value;
                loader->window[loader->fill++] = value;
                loader->fill &= ((u32)-1 >> 20);
            }
            loader->decoder_step = 1;
            if (loader->index >= 0x20000) {
                loader->step = 6;
                return;
            }
            break;
        case 0:
            return;
        }
    }
}

/* --- 0x801C74D0: decode a whole AKLZ file for a synchronous load --- */

/*
 * Departure from the decomp: the record is the host layout in loader.h. The decoding is
 * retail's; aklz_next_byte_sync supplies the compressed bytes.
 * Port rule: preserve retail ABI and data assumptions.
 */

void aklz_decode_file_sync(SkiesLoader *loader)
{
    u8 *output;
    u8 value;
    u8 low;
    u8 high;
    u32 flags;
    s32 position;
    s32 k;
    s32 length;

    output = (u8 *)loader->buffer;
    for (;;) {
        flags = loader->flags >> 1;
        loader->flags = flags;
        if ((flags & 0x100) == 0) {
            if (aklz_next_byte_sync(loader, &value) == 0) {
                return;
            }
            loader->flags = value | 0xFF00;
        }
        if (loader->flags & 1) {
            if (aklz_next_byte_sync(loader, &value) == 0) {
                return;
            }
            output[loader->count++] = value;
            loader->window[loader->fill++] = value;
            loader->fill &= 0xFFF;
        } else {
            if (aklz_next_byte_sync(loader, &low) == 0) {
                return;
            }
            if (aklz_next_byte_sync(loader, &high) == 0) {
                return;
            }
            position = low | ((high & 0xF0) << 4);
            length = (high & 0x0F) + 2;
            for (k = 0; k <= length; k++) {
                value = loader->window[(position + k) & 0xFFF];
                output[loader->count++] = value;
                loader->window[loader->fill++] = value;
                loader->fill &= 0xFFF;
            }
        }
    }
}
