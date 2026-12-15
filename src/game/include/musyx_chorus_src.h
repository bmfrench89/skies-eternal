/*
 * MusyX chorus resampling (fn_80286680, fn_80286818): the decomp has no source for
 * these two asm kernels, so the host versions follow the retail instructions. The
 * function bodies are in the two overrides; this header holds what they share.
 *
 * Each produces 160 output samples at `destination` from the input ring at
 * `sample_base`, stepping a 32.32 fixed-point position by the pitch: the fraction
 * advances by pitch_low, and each carry out of it moves the integer position on by
 * one more sample. Every output is a 4-tap filter over a window of four input
 * samples, with the taps of phase (position_low >> 25) from the 128 x 4 table
 * lbl_802FFDA0: the first product rounds to single, the other three are fused
 * (fmuls, then fmadds), and the sum converts as fctiwz (toward zero, saturating).
 * When the integer position reaches `trigger` it wraps to `target`. The first three
 * window samples carry over in `history` (stored back as fctiwz of the floats); the
 * fourth is reloaded from the ring at the saved position.
 */

#ifndef SKIES_OVERRIDE_MUSYX_CHORUS_SRC_H
#define SKIES_OVERRIDE_MUSYX_CHORUS_SRC_H

#include <math.h>

#include "musyx_aux.h"

extern const float lbl_802FFDA0[128][4];

static inline s32 chorus_to_s32(float value)
{
    if (value != value) {
        return (s32)0x80000000u;
    }
    if (value >= 2147483648.0f) {
        return 0x7FFFFFFF;
    }
    if (value < -2147483648.0f) {
        return (s32)0x80000000u;
    }
    return (s32)value;
}

static inline float chorus_tap(const float *window, const float *taps)
{
    float sum = window[0] * taps[0];

    sum = __builtin_fmaf(window[1], taps[1], sum);
    sum = __builtin_fmaf(window[2], taps[2], sum);
    return __builtin_fmaf(window[3], taps[3], sum);
}

static inline u32 chorus_wrap(const ChorusSource *source, u32 position)
{
    return position == source->trigger ? source->target : position;
}

static inline void chorus_save(ChorusSource *source, const float *window, u32 position_low, u32 position_high)
{
    source->history[0] = chorus_to_s32(window[0]);
    source->history[1] = chorus_to_s32(window[1]);
    source->history[2] = chorus_to_s32(window[2]);
    source->position_low = position_low;
    source->position_high = position_high;
}

#endif
