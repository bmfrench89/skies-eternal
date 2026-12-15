/*
 * Override for src/matching/fn_80285FD8.c (MusyX high-quality reverb, one channel),
 * whole-function asm, written from its C reference. The
 * work area is the host ReverbHiWork (musyx_aux.h). porting rules: "Assembly-owned
 * replacement boundaries"; the reverb pre-delay defect entry.
 *
 * Processes the 160 signed 32-bit samples of `channel` (0..2) in place through three
 * comb filters and three all-pass filters (lines 3 * channel .. + 2) with a low-pass
 * between the second and third all-pass, and mixes wet against dry at 0.6. Products
 * and sums marked fused in the reference use fmaf, which rounds once to single as the
 * Gekko's fmadds does; the output converts as fctiwz (toward zero, saturating).
 *
 * Pre-delay: retail stores the advanced cursor at byte 0x1B8 of the delay buffer
 * instead of the work area's cursor, so the cursor never moves: every
 * sample reads the same slot and replaces it, a one-sample delay, and the stray store
 * lands in a buffer slot that cursor never reads. The host keeps that observable
 * behaviour and drops the stray store, which on a 64-bit host would write a host
 * pointer into the sample buffer.
 */

#include <math.h>

#include "musyx_aux.h"

static s32 to_s32_toward_zero(float value)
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

static float read_advance(DelayLine *line)
{
    float value = line->inputs[line->outPoint / 4];

    line->inPoint += 4;
    if (line->inPoint == line->length) {
        line->inPoint = 0;
    }
    line->outPoint += 4;
    if (line->outPoint == line->length) {
        line->outPoint = 0;
    }
    return value;
}

static float comb(DelayLine *line, float coefficient, float input)
{
    line->inputs[line->inPoint / 4] = __builtin_fmaf(coefficient, line->lastOutput, input);
    line->lastOutput = read_advance(line);
    return line->lastOutput;
}

static float all_pass(DelayLine *line, float coefficient, float input)
{
    float last = line->lastOutput;
    float written = __builtin_fmaf(coefficient, last, input);
    float result;

    line->inputs[line->inPoint / 4] = written;
    result = __builtin_fmaf(-coefficient, written, last);
    line->lastOutput = read_advance(line);
    return result;
}

/*
 * fn_80285FD8: MusyX high-quality reverb (ReverbHI) for one channel of a sound frame.
 *
 * Game: the one reverb the game sets on aux A when sound starts (audio_system_start, time 3.5 s),
 *   applied to every sound sent to that bus.
 * In: the 160 s32 samples; the ReverbHI work area; the channel (0..2).
 * Out: nothing.
 * Side effects: filters the samples in place through three combs, three all-passes and a
 *   low-pass, wet against dry at 0.6; updates the delay lines; keeps retail's one-sample
 *   pre-delay (see header).
 * Confirmed: written from the decomp's C reference; with the effect
 *   kernels in place the title screen matched Dolphin's DSP dump to within 3 LSB and the New
 *   Game opening's field song to within 0.05 dB (docs/decisions/0006-musyx-over-host-dsp.md;
 *   docs/audio.md, "Reverb").
 */
void fn_80285FD8(s32 *samples, ReverbHiWork *work, s32 channel)
{
    DelayLine *combs = &work->C[channel * 3];
    DelayLine *passes = &work->AP[channel * 3];
    float *coefficients = &work->combCoef[channel * 3];
    float wet = work->level * 0.6f;
    float dry = 0.6f - wet;
    s32 i;

    for (i = 0; i < 160; i++) {
        float original = (float)samples[i];
        float input = original;
        float sum;
        float value;

        if (work->preDelayTime != 0) {
            float *cursor = work->preDelayPtr[channel];
            input = *cursor;
            *cursor = original;
        }
        sum = comb(&combs[0], coefficients[0], input) + comb(&combs[1], coefficients[1], input);
        sum = sum + comb(&combs[2], coefficients[2], input);

        value = all_pass(&passes[0], work->allPassCoeff, sum);
        value = all_pass(&passes[1], work->allPassCoeff, value);
        work->lpLastout[channel] = __builtin_fmaf(work->damping, work->lpLastout[channel], 0.3f * value);
        value = all_pass(&passes[2], work->allPassCoeff, work->lpLastout[channel]);

        samples[i] = to_s32_toward_zero(__builtin_fmaf(wet, value, dry * original));
    }
}
