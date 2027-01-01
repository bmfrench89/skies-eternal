/*
 * The host DSP under MusyX (decision 0006): runs the command lists MusyX mails to
 * its microcode, and mixes the voices they link.
 *
 * MusyX's microcode is the GameCube's first AX microcode (Dolphin's AX HLE knows it
 * by CRC 0x4E8A8B21, the variant whose parameter block has no low-pass filter): the
 * command numbers salBuildCommandList (fn_8027CDF4, hw_dspctrl.c) writes are AX's,
 * and its 0xBC-byte _PB is AX's parameter block. This file does what that microcode
 * does with a list, after the semantics Dolphin's HLE gives it
 * (Source/Core/Core/HW/DSPHLE/UCodes/AX.cpp, AXVoice.h and Core/DSP/DSPAccelerator.cpp
 * in Dolphin; read for reference, not copied), so the port's output can be compared
 * with Dolphin's sample for sample in principle.
 *
 * A frame is 160 samples at 32 kHz (one 0x280-byte AI buffer), in five sub-frames of
 * 32. The DSP keeps nine 32-bit mixing buffers: main, aux A and aux B, each left,
 * right and surround. For each active studio the list sets them up from the studio's
 * depop record (SETUP), mixes other studios' output in (DL_AND_VOL_MIX), mixes the
 * studio's voices (PB_ADDR and PROCESS), hands the aux buses to MusyX's aux effects
 * and mixes back what they returned two frames earlier (MIX_AUXA, MIX_AUXB: MusyX
 * triple-buffers them, salHandleAuxProcessing running the effects on the CPU in
 * between), and stores the studio's main mix (UPLOAD_LRS). Then the master studios'
 * mixes are summed (SET_OPPOSITE_LR, MIX_AUXB_NOWRITE) and the left and right go out
 * (OUTPUT), clamped to 16 bits, to the host's audio output (audio_output.c).
 *
 * Addresses. The list holds 32-bit addresses that decomp C wrote as (u32)pointer, so
 * on a 64-bit host each is the low half of a host pointer. Everything MusyX names in
 * a list (the list's continuation, parameter blocks and their patch buffers, studio
 * records and buffers, the surround buffer) comes from salMalloc, which allocates in
 * the port's MEM1, so the low half places the pointer: MEM1 is 64 MB, and its host
 * base plus the half's distance from the base's own low half gives the pointer back
 * (dsp_host). The list's own address arrives as a guest address (fn_8028541C).
 *
 * The parameter blocks and depop records are u16 words in host order, since decomp C
 * writes them; the mixing buffers MusyX shares with the DSP (studio mixes, aux
 * buffers, the surround buffer) are s32 in host order, as the aux effects (decomp C
 * and the overrides of their asm kernels) read them. Sample data is read from ARAM
 * as stored there: big-endian, as on the disc.
 */

#include "../features/savestate/save_state.h"
#include "platform.h"

#include <dolphin/types.h>
#include <dolphin/ar.h>
#include <dolphin/os.h>

#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define MODULE "skies::dsp"

#define DSP_SUBFRAMES 5
#define DSP_SUBFRAME_SAMPLES 32
#define DSP_FRAME_SAMPLES (DSP_SUBFRAMES * DSP_SUBFRAME_SAMPLES)
#define DSP_PATCH_WORDS (0x80 / 2) /* salInitDspCtrl allocates 0x80 bytes per voice */
#define DSP_MAX_PROCESSED 256      /* more blocks than MusyX has voices: a cycle */
#define DSP_MAX_COMMANDS 4096      /* MusyX's list buffer is 1024 words */

/* --------------------------------------------------------------------------- */
/* Parameter blocks */

/* MusyX's _PB (third_party/musyx-154/include/musyx/voice.h in the decomp). */
typedef struct DspParameterBlock {
    u16 next_high;
    u16 next_low;
    u16 current_high;
    u16 current_low;
    u16 source_select;
    u16 coefficient_select;
    u16 mixer_control;
    u16 state;
    u16 loop_type;
    u16 mix[18]; /* (volume, delta) for L, R, aux A L, R, aux B L, R, S, then S, aux A S */
    u16 itd[7];
    u16 update_count[5];
    u16 update_high;
    u16 update_low;
    u16 depop[9]; /* L, aux A L, aux B L, R, aux A R, aux B R, S, aux A S, aux B S */
    u16 envelope_volume;
    u16 envelope_delta;
    u16 fir[3];
    u16 loop_flag;
    u16 format;
    u16 loop_address_high;
    u16 loop_address_low;
    u16 end_address_high;
    u16 end_address_low;
    u16 current_address_high;
    u16 current_address_low;
    u16 coefficients[16];
    u16 gain;
    u16 pred_scale;
    u16 yn1;
    u16 yn2;
    u16 ratio_high;
    u16 ratio_low;
    u16 current_address_fraction;
    u16 last_samples[4];
    u16 loop_pred_scale;
    u16 loop_yn1;
    u16 loop_yn2;
    u16 stream_loop_count;
} DspParameterBlock;

_Static_assert(sizeof(DspParameterBlock) == 0xBC, "_PB is 0xBC bytes");
_Static_assert(offsetof(DspParameterBlock, state) == 0x0E, "_PB.state at 0x0E");
_Static_assert(offsetof(DspParameterBlock, mix) == 0x12, "_PB.mix at 0x12");
_Static_assert(offsetof(DspParameterBlock, update_count) == 0x44, "_PB.update at 0x44");
_Static_assert(offsetof(DspParameterBlock, depop) == 0x52, "_PB.dpop at 0x52");
_Static_assert(offsetof(DspParameterBlock, envelope_volume) == 0x64, "_PB.ve at 0x64");
_Static_assert(offsetof(DspParameterBlock, loop_flag) == 0x6E, "_PB.addr at 0x6E");
_Static_assert(offsetof(DspParameterBlock, coefficients) == 0x7E, "_PB.adpcm at 0x7E");
_Static_assert(offsetof(DspParameterBlock, ratio_high) == 0xA6, "_PB.src at 0xA6");
_Static_assert(offsetof(DspParameterBlock, loop_pred_scale) == 0xB4, "_PB.adpcmLoop at 0xB4");
_Static_assert(offsetof(DspParameterBlock, stream_loop_count) == 0xBA, "_PB.streamLoopCnt at 0xBA");

static u32 dsp_join(u16 high, u16 low) { return ((u32)high << 16) | low; }

static s16 dsp_clamp16(s64 value) {
    return (s16)(value < -0x8000 ? -0x8000 : value > 0x7FFF ? 0x7FFF : value);
}

/* --------------------------------------------------------------------------- */
/* Addresses */

static BOOL dsp_address_logged;

/* The host pointer whose low 32 bits are `address`, for `length` bytes in MEM1; NULL
 * (logged once) for an address that is not in MEM1. */
static void *dsp_host(u32 address, u32 length) {
    u8 *mem1 = OSPhysicalToCached(0);
    u32 offset = address - (u32)(uintptr_t)mem1;
    if (address != 0 && offset < SKIES_MEM1_SIZE && length <= SKIES_MEM1_SIZE - offset) {
        return mem1 + offset;
    }
    if (!dsp_address_logged) {
        dsp_address_logged = TRUE;
        skies_log(SKIES_LOG_ERROR, MODULE, "a command list names 0x%08X, which is not in MEM1; skipping it", address);
    }
    return NULL;
}

/* --------------------------------------------------------------------------- */
/* Polyphase resampling filters
 *
 * The DSP's polyphase sample-rate conversion reads 4-tap filters from its coefficient
 * ROM: tables of 128 phases, one per coefSelect. The console's ROM is Nintendo's;
 * the port builds the same tables Dolphin ships in place of it (its free DSP ROM's
 * dsp_coef.bin, docs/DSP/free_dsp_rom/generate_coefs.py in Dolphin): a 512-point
 * windowed sinc over [-2, 2] with cutoff 0.5 (Hamming window), 0.75 (Kaiser, beta
 * 9 pi / 4) and 1 (Hamming), cut into phases and scaled so the largest phase sums to
 * 32767; the fourth table is silence. Dolphin's HLE reads that file, so the two
 * resample alike. (Dolphin also patches 23 words of it for its GBA microcode, which
 * the port leaves out.)
 */

#define DSP_FILTER_POINTS 512
#define DSP_FILTER_PHASES 128
#define DSP_FILTER_TABLES 4

static s16 dsp_filters[DSP_FILTER_TABLES][DSP_FILTER_PHASES][4];
static BOOL dsp_filters_ready;

static double dsp_bessel_i0(double x) {
    double sum = 1.0;
    double term = 1.0;
    int k;
    for (k = 1; k < 64; k++) {
        term *= (x / (2.0 * k)) * (x / (2.0 * k));
        sum += term;
    }
    return sum;
}

static void dsp_build_filter(int table, double cutoff, BOOL kaiser) {
    static double points[DSP_FILTER_POINTS];
    const double pi = 3.14159265358979323846;
    const double beta = pi * 9.0 / 4.0;
    double largest = 0.0;
    int n;
    int phase;

    for (n = 0; n < DSP_FILTER_POINTS; n++) {
        double x = -2.0 + 4.0 * n / (DSP_FILTER_POINTS - 1);
        double t = x * cutoff;
        double sinc = t == 0.0 ? 1.0 : sin(pi * t) / (pi * t);
        double window;
        if (kaiser) {
            double r = 2.0 * n / (DSP_FILTER_POINTS - 1) - 1.0;
            window = dsp_bessel_i0(beta * sqrt(1.0 - r * r)) / dsp_bessel_i0(beta);
        } else {
            window = 0.54 - 0.46 * cos(2.0 * pi * n / (DSP_FILTER_POINTS - 1));
        }
        points[n] = sinc * window;
    }
    /* Phase p's taps, oldest sample first, are the points 127 - p, 255 - p, 383 - p
     * and 511 - p. */
    for (phase = 0; phase < DSP_FILTER_PHASES; phase++) {
        double sum = 0.0;
        int tap;
        for (tap = 0; tap < 4; tap++) {
            sum += points[tap * DSP_FILTER_PHASES + DSP_FILTER_PHASES - 1 - phase];
        }
        if (sum > largest) {
            largest = sum;
        }
    }
    for (phase = 0; phase < DSP_FILTER_PHASES; phase++) {
        int tap;
        for (tap = 0; tap < 4; tap++) {
            double value = points[tap * DSP_FILTER_PHASES + DSP_FILTER_PHASES - 1 - phase] / largest * 32767.0;
            dsp_filters[table][phase][tap] = (s16)(u16)(int)lround(value);
        }
    }
}

static void dsp_build_filters(void) {
    dsp_build_filter(0, 0.5, FALSE);
    dsp_build_filter(1, 0.75, TRUE);
    dsp_build_filter(2, 1.0, FALSE);
    memset(dsp_filters[3], 0, sizeof(dsp_filters[3]));
    dsp_filters_ready = TRUE;
}

/* --------------------------------------------------------------------------- */
/* The accelerator
 *
 * The DSP reads a voice's samples through its ARAM accelerator, which decodes as it
 * reads. Addresses count in the format's unit: nibbles for ADPCM (format 0), bytes
 * for PCM8 (0x19), 16-bit words for PCM16 (0xA). ADPCM data is 8-byte frames of a
 * predictor/scale byte, a padding byte and 14 nibbles; the accelerator steps over a
 * frame's header as it reaches it, loading the new predictor/scale. A voice's loop
 * address is the accelerator's start address. Reading the sample at the end address
 * returns to the start: a looping voice takes its loop predictor/scale (and, unless
 * it is a stream, its loop history), and a stream counts the loop in streamLoopCnt;
 * a voice without a loop stops, and reads give 0 for the rest of the sub-frame.
 */

typedef struct DspAccelerator {
    DspParameterBlock *block;
    const u8 *aram;
    u32 aram_size;
    u32 start;
    u32 end;
    u32 current;
    u16 format;
    u16 pred_scale;
    s16 yn1;
    s16 yn2;
    BOOL stopped;
    /* Fixed for the sub-frame (patches land before it): format's fields and the gain. */
    u8 sample_format; /* format & 3: 4-bit, 8-bit or 16-bit samples */
    u8 adpcm;         /* ((format >> 2) & 3) == 0 */
    u8 pcm_shift;     /* the PCM gain's scale: 11, 0 or 16 */
    s32 gain;
    const u16 *coefficients;
} DspAccelerator;

static u8 dsp_aram_byte(const DspAccelerator *accelerator, u32 address) {
    return address < accelerator->aram_size ? accelerator->aram[address] : 0;
}

static void dsp_accelerator_setup(DspAccelerator *accelerator, DspParameterBlock *block) {
    accelerator->block = block;
    accelerator->aram = ARGetStorageAddress();
    accelerator->aram_size = accelerator->aram != NULL ? ARGetSize() : 0;
    accelerator->start = dsp_join(block->loop_address_high, block->loop_address_low) & 0x3FFFFFFF;
    accelerator->end = dsp_join(block->end_address_high, block->end_address_low) & 0x3FFFFFFF;
    accelerator->current = dsp_join(block->current_address_high, block->current_address_low) & 0xBFFFFFFF;
    accelerator->format = block->format;
    accelerator->pred_scale = block->pred_scale;
    accelerator->yn1 = (s16)block->yn1;
    accelerator->yn2 = (s16)block->yn2;
    accelerator->stopped = FALSE;
    accelerator->sample_format = (u8)(block->format & 3);
    accelerator->adpcm = ((block->format >> 2) & 3) == 0;
    {
        int shift = (block->format >> 4) & 3;
        accelerator->pcm_shift = (u8)(shift == 0 ? 11 : shift == 1 ? 0 : 16);
    }
    accelerator->gain = (s32)block->gain;
    accelerator->coefficients = block->coefficients;
}

static void dsp_accelerator_store(const DspAccelerator *accelerator) {
    DspParameterBlock *block = accelerator->block;
    block->current_address_high = (u16)(accelerator->current >> 16);
    block->current_address_low = (u16)accelerator->current;
    block->yn1 = (u16)accelerator->yn1;
    block->yn2 = (u16)accelerator->yn2;
    block->pred_scale = accelerator->pred_scale;
}

static void dsp_accelerator_end(DspAccelerator *accelerator) {
    DspParameterBlock *block = accelerator->block;
    if (block->loop_flag == 0) {
        block->state = 0;
        return;
    }
    accelerator->pred_scale = block->loop_pred_scale;
    if (block->loop_type != 1) {
        accelerator->yn1 = (s16)block->loop_yn1;
        accelerator->yn2 = (s16)block->loop_yn2;
    } else {
        block->stream_loop_count++;
    }
    accelerator->stopped = FALSE;
}

/* Inlined into the resampler's loops; the format's fields come from dsp_accelerator_setup
 * rather than the block, which the compiler must otherwise reload after every store. */
static inline __attribute__((always_inline)) s16 dsp_accelerator_read(DspAccelerator *accelerator) {
    u32 address = accelerator->current;
    int index = (accelerator->pred_scale >> 4) & 7;
    s32 coefficient1 = (s16)accelerator->coefficients[index * 2];
    s32 coefficient2 = (s16)accelerator->coefficients[index * 2 + 1];
    u16 raw = 0;
    s16 value = 0;
    u32 step = 2;

    if (accelerator->stopped) {
        return 0;
    }
    switch (accelerator->sample_format) {
    case 0:
        raw = dsp_aram_byte(accelerator, address >> 1);
        raw = (address & 1) != 0 ? (raw & 0xF) : (raw >> 4);
        break;
    case 1:
        raw = dsp_aram_byte(accelerator, address);
        break;
    case 2:
        raw = (u16)((dsp_aram_byte(accelerator, address * 2) << 8) | dsp_aram_byte(accelerator, address * 2 + 1));
        break;
    default:
        break;
    }

    if (accelerator->adpcm) {
        /* ADPCM */
        s32 nibble = raw & 0xF;
        s32 decoded;
        if (nibble >= 8) {
            nibble -= 16;
        }
        decoded = (1 << (accelerator->pred_scale & 0xF)) * nibble +
                  ((0x400 + coefficient1 * accelerator->yn1 + coefficient2 * accelerator->yn2) >> 11);
        value = (s16)(decoded < -0x7FFF ? -0x7FFF : decoded > 0x7FFF ? 0x7FFF : decoded);
        accelerator->yn2 = accelerator->yn1;
        accelerator->yn1 = value;
        accelerator->current++;
        /* An end address on a frame's header word wraps without the end exception and
         * without loading a header. MusyX never sets one; kept as the hardware does. */
        if ((accelerator->end & 0xF) == 0 && accelerator->current == accelerator->end) {
            accelerator->current = accelerator->start + 1;
        } else if ((accelerator->end & 0xF) == 1 && accelerator->current == accelerator->end - 1) {
            accelerator->current = accelerator->start;
        } else if ((accelerator->current & 0xF) == 0) {
            accelerator->pred_scale = dsp_aram_byte(accelerator, (accelerator->current & ~0xFu) >> 1);
            accelerator->current += 2;
            step += 2;
        }
    } else {
        /* PCM: the gain scales the sample, by 1/2048, 1 or 1/65536. MusyX sets the
         * gain so that PCM16 reads as is and PCM8 (unsigned in the accelerator, so it
         * wraps through the 16-bit result) as signed bytes times 256. */
        int shift = accelerator->pcm_shift;
        s32 sum = ((accelerator->gain * (s16)raw) >> shift) + ((coefficient1 * accelerator->yn1) >> shift) +
                  ((coefficient2 * accelerator->yn2) >> shift);
        value = (s16)(u16)sum;
        accelerator->yn2 = accelerator->yn1;
        accelerator->yn1 = value;
        accelerator->current++;
    }

    if (accelerator->current == accelerator->end + step - 1) {
        accelerator->current = accelerator->start;
        accelerator->stopped = TRUE;
        dsp_accelerator_end(accelerator);
    }
    return value;
}

/* --------------------------------------------------------------------------- */
/* Sample-rate conversion
 *
 * src.ratio is 16.16 source samples per output sample and currentAddressFrac the
 * position's fraction. srcSelect 0 is the polyphase filter (coefSelect's table, the
 * phase from the fraction's top 7 bits), 1 linear interpolation between the two
 * oldest of the last four samples, 2 none: one source sample per output sample. The
 * last four source samples carry over in src.last_samples, oldest first.
 */

static void dsp_resample(DspAccelerator *accelerator, DspParameterBlock *block, s16 *output, int count) {
    s16 history[4];
    u32 position = block->current_address_fraction;
    u32 ratio = dsp_join(block->ratio_high, block->ratio_low);
    /* Read once: the stores to output may alias the block (both are 16-bit). */
    const u16 source_select = block->source_select;
    const s16(*filter)[4] = dsp_filters[block->coefficient_select & 3];
    int i;

    for (i = 0; i < 4; i++) {
        history[i] = (s16)block->last_samples[i];
    }
    if (source_select >= 2) {
        for (i = 0; i < count; i++) {
            output[i] = dsp_accelerator_read(accelerator);
        }
        for (i = 0; i < 4; i++) {
            block->last_samples[i] = (u16)output[count - 4 + i];
        }
        return;
    }
    for (i = 0; i < count; i++) {
        position += ratio;
        while (position >= 0x10000) {
            history[0] = history[1];
            history[1] = history[2];
            history[2] = history[3];
            history[3] = dsp_accelerator_read(accelerator);
            position -= 0x10000;
        }
        if (source_select == 0) {
            const s16 *taps = filter[(position & 0xFFFF) >> 9];
            s64 sum = (s64)history[0] * taps[0] + (s64)history[1] * taps[1] + (s64)history[2] * taps[2] +
                      (s64)history[3] * taps[3];
            output[i] = dsp_clamp16(sum >> 15);
        } else {
            u32 fraction = position & 0xFFFF;
            output[i] = fraction == 0
                            ? history[0]
                            : (s16)(((s32)history[0] * (s32)(0x10000 - fraction) + (s32)history[1] * (s32)fraction) >>
                                    16);
        }
    }
    block->current_address_fraction = (u16)position;
    for (i = 0; i < 4; i++) {
        block->last_samples[i] = (u16)history[i];
    }
}

/* --------------------------------------------------------------------------- */
/* Mixing */

enum {
    DSP_MAIN_L,
    DSP_MAIN_R,
    DSP_MAIN_S,
    DSP_AUXA_L,
    DSP_AUXA_R,
    DSP_AUXA_S,
    DSP_AUXB_L,
    DSP_AUXB_R,
    DSP_AUXB_S,
    DSP_BUFFERS
};

static s32 dsp_buffers[DSP_BUFFERS][DSP_FRAME_SAMPLES];

/* SKIES_DSP_TRACE, read once: the mixer asks for every voice of every list, and getenv
 * there cost about 2% of a spell skip's time (2026-12-14). */
static int dsp_traced(void) {
    static int traced = -1;
    if (traced < 0) {
        traced = getenv("SKIES_DSP_TRACE") != NULL;
    }
    return traced;
}

/* SKIES_DSP_TRACE's peaks: the largest decoded sample, envelope and mix volume. */
static int dsp_trace_sample;
static int dsp_trace_envelope;
static int dsp_trace_volume;

/* Where each buffer's volume pair and depop word are in the block. */
static const u8 dsp_mix_word[DSP_BUFFERS] = {0, 2, 14, 4, 6, 16, 8, 10, 12};
static const u8 dsp_depop_word[DSP_BUFFERS] = {0, 3, 6, 1, 4, 7, 2, 5, 8};

/* Which buffers a voice mixes into, from mixerCtrl as this microcode reads it:
 * main left and right always; bit 0 aux A, bit 1 aux B, bit 2 surround (for each bus
 * mixed); bit 4 Dolby Pro Logic II, where aux B is mixed when bits 1 and 2 are clear
 * and aux A (with surround) when bits 0..2 are 1. Bit 3 ramps every volume. */
static u32 dsp_mixed_buffers(u16 mixer_control) {
    u32 mixed = (1u << DSP_MAIN_L) | (1u << DSP_MAIN_R);
    if ((mixer_control & 0x10) != 0) {
        if ((mixer_control & 0x6) == 0) {
            mixed |= (1u << DSP_AUXB_L) | (1u << DSP_AUXB_R);
        }
        if ((mixer_control & 0x7) == 1) {
            mixed |= (1u << DSP_AUXA_L) | (1u << DSP_AUXA_R) | (1u << DSP_AUXA_S);
        }
        return mixed;
    }
    if ((mixer_control & 0x1) != 0) {
        mixed |= (1u << DSP_AUXA_L) | (1u << DSP_AUXA_R);
    }
    if ((mixer_control & 0x2) != 0) {
        mixed |= (1u << DSP_AUXB_L) | (1u << DSP_AUXB_R);
    }
    if ((mixer_control & 0x4) != 0) {
        mixed |= 1u << DSP_MAIN_S;
        if ((mixed & (1u << DSP_AUXA_L)) != 0) {
            mixed |= 1u << DSP_AUXA_S;
        }
        if ((mixed & (1u << DSP_AUXB_L)) != 0) {
            mixed |= 1u << DSP_AUXB_S;
        }
    }
    return mixed;
}

/* Runs a voice for one sub-frame: reads and converts 32 samples, applies the volume
 * envelope (signed volume, per-sample delta), and adds them to each buffer the mixer
 * control names at that buffer's volume (ramped by its delta when bit 3 is set). The
 * last sample added to a buffer stays in its depop word, which MusyX fades out of the
 * studio's mix when it cuts the voice off (HandleDepopVoice, DoDepopFade). `gain`, in
 * 32768ths, is the player's own volume for it (src/features/music/volume.c): on what it
 * adds to every buffer, so its echo goes down with it. */
static void dsp_run_subframe(DspParameterBlock *block, int subframe, int gain) {
    s16 samples[DSP_SUBFRAME_SAMPLES];
    DspAccelerator accelerator;
    u16 *words = (u16 *)block;
    u32 mixed;
    BOOL ramp = (block->mixer_control & 0x8) != 0;
    int buffer;
    int i;

    if (block->state != 1) {
        return;
    }
    if (dsp_traced()) {
        static u32 seen[64];
        static int seen_count;
        u32 key = ((u32)block->source_select << 24) | ((u32)block->coefficient_select << 16) | block->format << 8 |
                  block->ratio_high;
        int k;
        for (k = 0; k < seen_count && seen[k] != key; k++) {
        }
        if (k == seen_count && seen_count < 64) {
            seen[seen_count++] = key;
            skies_log(SKIES_LOG_INFO, MODULE, "voice: src %u coef %u format 0x%X ratio 0x%08X mixer 0x%X",
                      block->source_select, block->coefficient_select, block->format,
                      dsp_join(block->ratio_high, block->ratio_low), block->mixer_control);
        }
    }
    dsp_accelerator_setup(&accelerator, block);
    dsp_resample(&accelerator, block, samples, DSP_SUBFRAME_SAMPLES);
    dsp_accelerator_store(&accelerator);

    {
        /* The envelope in locals, stored once (the block is 16-bit, like the samples, so
         * stores through either would make the compiler reload the other). */
        u16 envelope = block->envelope_volume;
        const u16 envelope_delta = block->envelope_delta;
        if (dsp_traced()) {
            for (i = 0; i < DSP_SUBFRAME_SAMPLES; i++) {
                int magnitude = samples[i] < 0 ? -samples[i] : samples[i];
                dsp_trace_sample = magnitude > dsp_trace_sample ? magnitude : dsp_trace_sample;
                dsp_trace_envelope = (s16)(u16)(envelope + i * envelope_delta) > dsp_trace_envelope
                                         ? (s16)(u16)(envelope + i * envelope_delta)
                                         : dsp_trace_envelope;
            }
        }
        for (i = 0; i < DSP_SUBFRAME_SAMPLES; i++) {
            samples[i] = dsp_clamp16(((s32)samples[i] * (s16)envelope) >> 15);
            envelope = (u16)(envelope + envelope_delta);
        }
        block->envelope_volume = envelope;
    }

    mixed = dsp_mixed_buffers(block->mixer_control);
    for (buffer = 0; buffer < DSP_BUFFERS; buffer++) {
        u16 *volume = &words[offsetof(DspParameterBlock, mix) / 2 + dsp_mix_word[buffer]];
        u16 delta = ramp ? volume[1] : 0;
        s32 *out = &dsp_buffers[buffer][subframe * DSP_SUBFRAME_SAMPLES];
        s16 last = 0;
        if ((mixed & (1u << buffer)) == 0) {
            continue;
        }
        u16 level = volume[0];
        dsp_trace_volume = level > dsp_trace_volume ? level : dsp_trace_volume;
        for (i = 0; i < DSP_SUBFRAME_SAMPLES; i++) {
            last = dsp_clamp16((((s64)samples[i] * level) * gain) >> 30);
            out[i] += last;
            level = (u16)(level + delta);
        }
        volume[0] = level;
        block->depop[dsp_depop_word[buffer]] = (u16)last;
    }
}

/* Runs the voices linked from `address`: for each block, in each sub-frame, the
 * block's update.updNum[s] patches from its patch buffer ((u16 word index, value)
 * pairs, read in order across the sub-frames: MusyX starts and stops voices, changes
 * pitch, resets volume ramps and steps the envelope this way), then the voice. */
static BOOL dsp_patch_overflow_logged;

static unsigned int dsp_trace_lists;
static unsigned int dsp_trace_blocks;
static unsigned int dsp_trace_running;

static void dsp_process(u32 address) {
    int processed = 0;

    while (address != 0) {
        DspParameterBlock *block = dsp_host(address, sizeof(DspParameterBlock));
        const u16 *patch;
        u16 *words;
        u32 next = 0;
        int subframe;
        int gain;

        if (block == NULL) {
            return;
        }
        if (++processed > DSP_MAX_PROCESSED) {
            skies_log(SKIES_LOG_ERROR, MODULE, "the parameter blocks link in a cycle; stopping the list");
            return;
        }
        words = (u16 *)block;
        gain = skies_volume_voice(block);
        dsp_trace_blocks++;
        patch = dsp_host(dsp_join(block->update_high, block->update_low), DSP_PATCH_WORDS * 2);
        for (subframe = 0; subframe < DSP_SUBFRAMES; subframe++) {
            u32 updates = block->update_count[subframe];
            while (updates-- > 0) {
                if (patch == NULL || next + 2 > DSP_PATCH_WORDS) {
                    if (!dsp_patch_overflow_logged) {
                        dsp_patch_overflow_logged = TRUE;
                        skies_log(SKIES_LOG_ERROR, MODULE, "a voice's patches run past its 0x80-byte patch buffer");
                    }
                    break;
                }
                if (patch[next] < sizeof(DspParameterBlock) / sizeof(u16)) {
                    words[patch[next]] = patch[next + 1];
                }
                next += 2;
            }
            dsp_run_subframe(block, subframe, gain);
        }
        dsp_trace_running += block->state == 1;
        address = dsp_join(block->next_high, block->next_low);
    }
}

/* --------------------------------------------------------------------------- */
/* Commands */

enum {
    DSP_SETUP = 0x00,
    DSP_DL_AND_VOL_MIX = 0x01,
    DSP_PB_ADDR = 0x02,
    DSP_PROCESS = 0x03,
    DSP_MIX_AUXA = 0x04,
    DSP_MIX_AUXB = 0x05,
    DSP_UPLOAD_LRS = 0x06,
    DSP_SET_LR = 0x07,
    DSP_UNKNOWN_08 = 0x08,
    DSP_MIX_AUXB_NOWRITE = 0x09,
    DSP_NOP_0A = 0x0A,
    DSP_NOP_0B = 0x0B,
    DSP_NOP_0C = 0x0C,
    DSP_MORE = 0x0D,
    DSP_OUTPUT = 0x0E,
    DSP_END = 0x0F,
    DSP_MIX_AUXB_LR = 0x10,
    DSP_SET_OPPOSITE_LR = 0x11,
};

#define DSP_LRS_BYTES (3 * DSP_FRAME_SAMPLES * 4)

/* Each buffer starts the frame at its depop value, moving by its delta per sample:
 * nine (high, low, delta) triples. A zero start leaves the buffer silent. MusyX's
 * DoDepopFade stores the start as one 32-bit write over the high and low words
 * (`*(long *)&spb->dpopLHi`, an int on the host), so on the host it is an s32 in
 * host order, not a high word and a low word. A start without a delta is one DoDepopFade
 * (hw_dspctrl.c) leaves as it is, or, with a volume turned down, lets go: then it ramps to
 * nothing here. */
static void dsp_setup(u32 address) {
    const u16 *record = dsp_host(address, DSP_BUFFERS * 3 * 2);
    const int let_go = skies_volume_turned_down();
    int buffer;
    if (record == NULL) {
        memset(dsp_buffers, 0, sizeof(dsp_buffers));
        return;
    }
    for (buffer = 0; buffer < DSP_BUFFERS; buffer++) {
        s32 value;
        memcpy(&value, &record[buffer * 3], sizeof(value));
        s16 delta = (s16)record[buffer * 3 + 2];
        int i;
        for (i = 0; i < DSP_FRAME_SAMPLES; i++) {
            dsp_buffers[buffer][i] = value == 0               ? 0
                                     : delta == 0 && let_go ? value * (DSP_FRAME_SAMPLES - i) / DSP_FRAME_SAMPLES
                                                            : value + i * delta;
        }
    }
}

/* Another studio's stored mix (its left, right and surround) added to main, aux A and
 * aux B, each at its own volume. */
static void dsp_download_and_mix(u32 address, const u16 volumes[3]) {
    const s32 *source = dsp_host(address, DSP_LRS_BYTES);
    int bus;
    if (source == NULL) {
        return;
    }
    for (bus = 0; bus < 3; bus++) {
        int channel;
        for (channel = 0; channel < 3; channel++) {
            s32 *out = dsp_buffers[bus * 3 + channel];
            const s32 *in = source + channel * DSP_FRAME_SAMPLES;
            int i;
            for (i = 0; i < DSP_FRAME_SAMPLES; i++) {
                out[i] += (s32)(((s64)in[i] * volumes[bus]) >> 15);
            }
        }
    }
}

/* Adds a left, right and surround block to the main buffers. */
static void dsp_add_to_main(u32 address) {
    const s32 *source = dsp_host(address, DSP_LRS_BYTES);
    int channel;
    if (source == NULL) {
        return;
    }
    for (channel = 0; channel < 3; channel++) {
        int i;
        for (i = 0; i < DSP_FRAME_SAMPLES; i++) {
            dsp_buffers[DSP_MAIN_L + channel][i] += source[channel * DSP_FRAME_SAMPLES + i];
        }
    }
}

/* MIX_AUXA and MIX_AUXB: hands the bus to the CPU's effect at `write` (left, right,
 * surround) and adds the effect's output at `read` to main. */
static void dsp_mix_aux(int first, u32 write, u32 read) {
    if (write != 0) {
        s32 *out = dsp_host(write, DSP_LRS_BYTES);
        if (out != NULL) {
            memcpy(out, dsp_buffers[first], DSP_LRS_BYTES);
        }
    }
    dsp_add_to_main(read);
}

static void dsp_upload(u32 address) {
    s32 *out = dsp_host(address, DSP_LRS_BYTES);
    if (out != NULL) {
        memcpy(out, dsp_buffers[DSP_MAIN_L], DSP_LRS_BYTES);
    }
}

/* SET_LR and SET_OPPOSITE_LR: main starts from one buffer, in phase on both sides or
 * inverted on the left, with no surround. */
static void dsp_set_main(u32 address, s32 left_sign) {
    const s32 *source = dsp_host(address, DSP_FRAME_SAMPLES * 4);
    int i;
    for (i = 0; i < DSP_FRAME_SAMPLES; i++) {
        s32 value = source != NULL ? source[i] : 0;
        dsp_buffers[DSP_MAIN_L][i] = left_sign * value;
        dsp_buffers[DSP_MAIN_R][i] = value;
        dsp_buffers[DSP_MAIN_S][i] = 0;
    }
}

/* MIX_AUXB_LR (Dolby Pro Logic II studios): hands aux B's left and right to the CPU
 * and takes back what is at `read` as both aux B and an addition to main. */
static void dsp_mix_auxb_lr(u32 write, u32 read) {
    s32 *out = dsp_host(write, 2 * DSP_FRAME_SAMPLES * 4);
    const s32 *in = dsp_host(read, 2 * DSP_FRAME_SAMPLES * 4);
    int channel;
    if (out != NULL) {
        memcpy(out, dsp_buffers[DSP_AUXB_L], 2 * DSP_FRAME_SAMPLES * 4);
    }
    if (in == NULL) {
        return;
    }
    for (channel = 0; channel < 2; channel++) {
        int i;
        for (i = 0; i < DSP_FRAME_SAMPLES; i++) {
            s32 value = in[channel * DSP_FRAME_SAMPLES + i];
            dsp_buffers[DSP_AUXB_L + channel][i] = value;
            dsp_buffers[DSP_MAIN_L + channel][i] += value;
        }
    }
}

/* OUTPUT: the surround goes back to the CPU's buffer (MusyX feeds it to the next
 * frame's SET_OPPOSITE_LR) and left and right, clamped to 16 bits, to the AI. The AI
 * buffer itself (the second address) is not written: nothing on the host reads it;
 * the samples go to the host's audio output instead. */
static void dsp_output(u32 surround) {
    s16 frame[DSP_FRAME_SAMPLES * 2];
    s32 *out = dsp_host(surround, DSP_FRAME_SAMPLES * 4);
    int i;
    if (out != NULL) {
        memcpy(out, dsp_buffers[DSP_MAIN_S], DSP_FRAME_SAMPLES * 4);
    }
    for (i = 0; i < DSP_FRAME_SAMPLES; i++) {
        frame[i * 2] = dsp_clamp16(dsp_buffers[DSP_MAIN_L][i]);
        frame[i * 2 + 1] = dsp_clamp16(dsp_buffers[DSP_MAIN_R][i]);
    }
    skies_audio_output(frame, DSP_FRAME_SAMPLES);
}

static BOOL dsp_unknown_logged;

void skies_dsp_run(const void *command_list) {
    const u16 *list = command_list;
    u32 pb_address = 0;
    int executed = 0;

    if (!dsp_filters_ready) {
        dsp_build_filters();
    }
    /* SKIES_DSP_TRACE: every 1000 lists (5 s), how many blocks they linked. */
    if (++dsp_trace_lists == 1000) {
        if (dsp_traced()) {
            skies_log(SKIES_LOG_INFO, MODULE,
                      "frame %u: 1000 lists linked %u blocks, %u running at their end; largest sample %d, "
                      "envelope 0x%X, volume 0x%X",
                      skies_vi_frames(), dsp_trace_blocks, dsp_trace_running, dsp_trace_sample, dsp_trace_envelope,
                      dsp_trace_volume);
        }
        dsp_trace_lists = 0;
        dsp_trace_blocks = 0;
        dsp_trace_running = 0;
        dsp_trace_sample = 0;
        dsp_trace_envelope = 0;
        dsp_trace_volume = 0;
    }
    skies_volume_frame();
    while (list != NULL) {
        u16 command = *list++;
        if (++executed > DSP_MAX_COMMANDS) {
            skies_log(SKIES_LOG_ERROR, MODULE, "a command list runs past %d commands; stopping it", DSP_MAX_COMMANDS);
            return;
        }
        switch (command) {
        case DSP_SETUP:
            dsp_setup(dsp_join(list[0], list[1]));
            list += 2;
            break;
        case DSP_DL_AND_VOL_MIX:
            dsp_download_and_mix(dsp_join(list[0], list[1]), &list[2]);
            list += 5;
            break;
        case DSP_PB_ADDR:
            pb_address = dsp_join(list[0], list[1]);
            list += 2;
            break;
        case DSP_PROCESS:
            dsp_process(pb_address);
            break;
        case DSP_MIX_AUXA:
        case DSP_MIX_AUXB:
            dsp_mix_aux(command == DSP_MIX_AUXA ? DSP_AUXA_L : DSP_AUXB_L, dsp_join(list[0], list[1]),
                        dsp_join(list[2], list[3]));
            list += 4;
            break;
        case DSP_UPLOAD_LRS:
            dsp_upload(dsp_join(list[0], list[1]));
            list += 2;
            break;
        case DSP_SET_LR:
            dsp_set_main(dsp_join(list[0], list[1]), 1);
            list += 2;
            break;
        case DSP_UNKNOWN_08:
            list += 10;
            break;
        case DSP_MIX_AUXB_NOWRITE:
            dsp_add_to_main(dsp_join(list[0], list[1]));
            list += 2;
            break;
        case DSP_NOP_0A:
        case DSP_NOP_0B:
        case DSP_NOP_0C:
            break;
        case DSP_MORE:
            list = dsp_host(dsp_join(list[0], list[1]), 2);
            break;
        case DSP_OUTPUT:
            dsp_output(dsp_join(list[0], list[1]));
            list += 4;
            break;
        case DSP_END:
            return;
        case DSP_MIX_AUXB_LR:
            dsp_mix_auxb_lr(dsp_join(list[0], list[1]), dsp_join(list[2], list[3]));
            list += 4;
            break;
        case DSP_SET_OPPOSITE_LR:
            dsp_set_main(dsp_join(list[0], list[1]), -1);
            list += 2;
            break;
        default:
            if (!dsp_unknown_logged) {
                dsp_unknown_logged = TRUE;
                skies_log(SKIES_LOG_ERROR, MODULE, "unknown command 0x%04X in a command list; ending the list", command);
            }
            return;
        }
    }
}

/* Save states (src/features/savestate). */
void skies_state_dsp(SkiesState *state) { SKIES_STATE_VALUE(state, dsp_buffers); }
