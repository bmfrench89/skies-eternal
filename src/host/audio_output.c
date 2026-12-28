/*
 * The host's audio output (decision 0006): the host DSP's frames (dsp.c), 160 stereo
 * samples at 32 kHz per AI buffer, go to SDL's default playback device and, with
 * --dump-audio, to a WAV file.
 *
 * The AI clock (audio.c) sets the rate: one frame per 5 ms of the host's clock, or of
 * the virtual clock under --fast. The device runs on its own clock, so the queue
 * between them drifts; the stream's playback ratio leans on it gently (at most
 * 0.2%) to hold about 60 ms queued, and a frame that finds more than 250 ms queued
 * (after a hitch) is dropped. Playback starts paused and resumes once 40 ms are
 * queued, and pauses again to refill whenever the queue runs dry (a stall that the
 * AI's catch-up limit turned into lost frames).
 *
 * Nothing plays under --fast (the game runs faster than real time) unless --pace holds
 * its clock to real time, under --background (unattended runs) or with --mute. The WAV dump takes every frame in
 * every mode, so under --fast it records game time, not host time.
 *
 * With --dreamcast-music, the Dreamcast recordings (dc_music.c) play on a second
 * stream bound to the same device at 44.1 kHz, advanced with each frame here.
 */

#include "platform.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_init.h>

#define MODULE "skies::audio"
#define OUTPUT_RATE 32000
#define FRAME_BYTES 4 /* 16-bit stereo */
#define QUEUE_START_MS 40
#define QUEUE_TARGET_MS 60
#define QUEUE_LIMIT_MS 250
#define MS_BYTES(ms) ((ms) * OUTPUT_RATE / 1000 * FRAME_BYTES)

static int output_muted;
static int output_tried;
static SDL_AudioStream *output_stream;
static SDL_AudioDeviceID output_device;
static int output_paused = 1;
static float output_ratio = 1.0f;
static float output_speed = 1.0f; /* the spell skip: skies_audio_output_speed */
static float output_rate = 1.0f;  /* display sync: skies_audio_output_rate */

static FILE *dump_file;
static FILE *dump_ticks_file; /* <file>.ticks.txt: skies_audio_dump_tick */
static unsigned int dump_ticks_last;
static char *dump_path;
static unsigned long long dump_limit; /* frames, 0 for no limit */
static unsigned long long dump_frames;
static unsigned long long dump_header_frames;
static int dump_armed;
static int dump_done;

/*
 * skies_audio_mute (port; --mute, --background and the launcher's options in the game).
 * Game: none.
 * In: whether the output is silent.
 * Out: none.
 * Side effects: silences the open output, the Dreamcast music's stream with it, or lets it sound
 *   again; a muted game that never opened one opens it with the next sound it makes.
 */
void skies_audio_mute(int mute) {
    output_muted = mute;
    if (output_device != 0) {
        skies_audio_output_gain(1.0f);
    } else if (!mute) {
        output_tried = 0;
    }
}

/* SKIES_AUDIO_TRACE: how often the output ran dry (the device drained the queue: a gap) or
 * dropped a frame (more than QUEUE_LIMIT_MS queued), each logged as it happens. */
static int queue_traced = -1;
static unsigned int queue_dry, queue_dropped;

static void queue_trace_summary(void);

static int queue_trace_on(void) {
    if (queue_traced < 0) {
        queue_traced = getenv("SKIES_AUDIO_TRACE") != NULL;
        if (queue_traced) {
            skies_at_exit(queue_trace_summary);
        }
    }
    return queue_traced;
}

static void queue_trace_summary(void) {
    skies_log(SKIES_LOG_INFO, MODULE, "SKIES_AUDIO_TRACE: the output ran dry %u times and dropped %u frames",
              queue_dry, queue_dropped);
}

static void output_open(void) {
    SDL_AudioSpec spec;
    if (!output_muted && skies_fast() && !skies_paced()) {
        return; /* --pace-from: asked again each frame until the pacing starts */
    }
    output_tried = 1;
    if (output_muted) {
        return;
    }
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        skies_log(SKIES_LOG_WARNING, MODULE, "no audio output: %s", SDL_GetError());
        return;
    }
    spec.format = SDL_AUDIO_S16;
    spec.channels = 2;
    spec.freq = OUTPUT_RATE;
    /* The device is opened on its own, not with SDL_OpenAudioDeviceStream, so the
     * Dreamcast music's stream can be bound to it too (SDL refuses more bindings on
     * a device that call opened). */
    output_device = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec);
    if (output_device == 0) {
        skies_log(SKIES_LOG_WARNING, MODULE, "no audio output: %s", SDL_GetError());
        return;
    }
    SDL_PauseAudioDevice(output_device);
    output_stream = SDL_CreateAudioStream(&spec, NULL);
    if (output_stream == NULL || !SDL_BindAudioStream(output_device, output_stream)) {
        skies_log(SKIES_LOG_WARNING, MODULE, "no audio output: %s", SDL_GetError());
        if (output_stream != NULL) {
            SDL_DestroyAudioStream(output_stream);
            output_stream = NULL;
        }
        SDL_CloseAudioDevice(output_device);
        output_device = 0;
        return;
    }
    output_paused = 1;
    queue_trace_on();
    skies_log(SKIES_LOG_INFO, MODULE, "playing audio at %d Hz on %s (%s)", OUTPUT_RATE,
              SDL_GetAudioDeviceName(output_device), SDL_GetCurrentAudioDriver());
}

/* Queues the frame; 0 if it was dropped. */
static int output_play(const short *samples, unsigned int frames) {
    int queued = SDL_GetAudioStreamQueued(output_stream);
    float ratio;

    if (queued < 0) {
        return 0;
    }
    if (queued == 0 && !output_paused) {
        SDL_PauseAudioDevice(output_device);
        output_paused = 1;
        if (queue_trace_on()) {
            queue_dry++;
            skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: the output ran dry", skies_vi_frames());
        }
    }
    if (queued > MS_BYTES(QUEUE_LIMIT_MS)) {
        if (queue_trace_on()) {
            queue_dropped++;
            skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: dropped a frame, %d ms queued", skies_vi_frames(),
                      queued / MS_BYTES(1));
        }
        return 0;
    }
    SDL_PutAudioStreamData(output_stream, samples, (int)(frames * FRAME_BYTES));
    queued += (int)(frames * FRAME_BYTES);
    if (output_paused) {
        if (queued >= MS_BYTES(QUEUE_START_MS)) {
            SDL_ResumeAudioDevice(output_device);
            output_paused = 0;
        }
        return 1;
    }
    ratio = 1.0f + 0.002f * (float)(queued - MS_BYTES(QUEUE_TARGET_MS)) / (float)MS_BYTES(QUEUE_TARGET_MS);
    ratio = ratio < 0.998f ? 0.998f : ratio > 1.002f ? 1.002f : ratio;
    SDL_SetAudioStreamFrequencyRatio(output_stream, ratio * output_speed * output_rate);
    output_ratio = ratio * output_speed * output_rate;
    return 1;
}

/*
 * skies_audio_output_speed (port; the spell skip, and --quick-doors until 2026-12-16).
 * Game: none. While --pace plays the game's frames `speed` times faster than real time,
 *   the AI makes its buffers that much faster too; the output plays them that much
 *   faster (pitched up, as an emulator's fast-forward sounds) rather than dropping all
 *   but the queue's room. The dsp makes the same samples; the WAV dump is unchanged.
 * In: speed, 1 for real time.
 * Out: none.
 * Side effects: scales the playback ratio of the output stream (and, through
 *   output_ratio, the Dreamcast music's, skies_dc_music_advance) from the next frame.
 * Confirmed: --quick-doors runs (docs/quick-move.md).
 */
void skies_audio_output_speed(unsigned int speed) {
    output_speed = speed != 0 ? (float)speed : 1.0f;
}

/*
 * skies_audio_output_rate (port; display sync, src/host/vi.c, docs/display-sync.md).
 * Game: none. While display sync ticks the game on the display's refresh (0.17% faster than
 *   the console on a 60 Hz screen), the AI makes its buffers that much faster too
 *   (skies_ai_host_period, or --pace's scaled clock); the output plays them that much faster,
 *   2.9 cents sharper, rather than leaning on the queue's own correction (which reaches only
 *   0.2%, and would sit at its limit).
 * In: rate, the playback rate (1 for the console's).
 * Out: none.
 * Side effects: scales the output stream's playback ratio (and through output_ratio the
 *   Dreamcast music's) from the next frame. The samples made, and the WAV dump, are unchanged.
 * Confirmed: not yet run on a device.
 */
void skies_audio_output_rate(float rate) { output_rate = rate > 0.9f && rate < 1.1f ? rate : 1.0f; }

/* For display sync's trace: the output's queue in ms and its last playback ratio. */
void skies_audio_output_state(float *queued_ms, float *ratio) {
    int queued = output_stream != NULL ? SDL_GetAudioStreamQueued(output_stream) : 0;
    *queued_ms = queued > 0 ? (float)queued / (float)MS_BYTES(1) : 0.0f;
    *ratio = output_ratio;
}

/*
 * skies_audio_output_gain (port; the spell skip).
 * Game: none. Turns the whole output down, the Dreamcast music's stream with it, while a
 *   skipped spell runs fast behind a black screen (src/features/fastforward/spell_skip.cpp).
 * In: gain, 0 (silent) to 1 (as made).
 * Out: none.
 * Side effects: sets the logical device's gain (SDL_SetAudioDeviceGain), when one is open; it
 *   stays 0 while the output is muted.
 *   The samples made, and the WAV dump, are unchanged.
 * Confirmed: Mac runs of the spell skip (docs/fast-forward.md, "Skipping a spell").
 */
void skies_audio_output_gain(float gain) {
    if (output_device != 0) {
        gain = output_muted ? 0.0f : gain;
        SDL_SetAudioDeviceGain(output_device, gain < 0.0f ? 0.0f : gain > 1.0f ? 1.0f : gain);
    }
}

/*
 * skies_audio_output_flush (port; the spell skip).
 * Game: none. Drops what the output has queued and not yet played, when it was made while
 *   the game ran fast and silenced, so the sound resumes with the game's.
 * In: none.
 * Out: none.
 * Side effects: clears the output stream's queue (SDL_ClearAudioStream); it pauses until
 *   QUEUE_START_MS of new sound has queued, as at the start.
 * Confirmed: Mac runs of the spell skip (docs/fast-forward.md, "Skipping a spell").
 */
void skies_audio_output_flush(void) {
    if (output_stream != NULL) {
        SDL_ClearAudioStream(output_stream);
        if (!output_paused) {
            SDL_PauseAudioDevice(output_device);
            output_paused = 1;
        }
    }
}

unsigned int skies_audio_output_device(void) {
    return (unsigned int)output_device;
}

/* --------------------------------------------------------------------------- */
/* --dump-audio */

static void put_u32(unsigned char *at, unsigned int value) {
    at[0] = (unsigned char)value;
    at[1] = (unsigned char)(value >> 8);
    at[2] = (unsigned char)(value >> 16);
    at[3] = (unsigned char)(value >> 24);
}

/* The 44-byte header of a 16-bit stereo PCM WAV holding `frames` frames. */
static void dump_write_header(unsigned long long frames) {
    unsigned char header[44];
    unsigned long long bytes = frames * FRAME_BYTES;
    unsigned int data = bytes > 0xFFFFFFF0ull - 36 ? 0xFFFFFFF0u - 36 : (unsigned int)bytes;
    long position = ftell(dump_file);

    memcpy(header, "RIFF", 4);
    put_u32(header + 4, 36 + data);
    memcpy(header + 8, "WAVEfmt ", 8);
    put_u32(header + 16, 16);
    header[20] = 1; /* PCM */
    header[21] = 0;
    header[22] = 2; /* channels */
    header[23] = 0;
    put_u32(header + 24, OUTPUT_RATE);
    put_u32(header + 28, OUTPUT_RATE * FRAME_BYTES);
    header[32] = FRAME_BYTES;
    header[33] = 0;
    header[34] = 16;
    header[35] = 0;
    memcpy(header + 36, "data", 4);
    put_u32(header + 40, data);
    fseek(dump_file, 0, SEEK_SET);
    fwrite(header, 1, sizeof(header), dump_file);
    if (position > 0) {
        fseek(dump_file, position, SEEK_SET);
    }
    dump_header_frames = frames;
}

static void dump_close(void) {
    if (dump_file == NULL) {
        return;
    }
    dump_write_header(dump_frames);
    fclose(dump_file);
    dump_file = NULL;
    if (dump_ticks_file != NULL) {
        fclose(dump_ticks_file);
        dump_ticks_file = NULL;
    }
    skies_dc_music_dump_close();
    skies_log(SKIES_LOG_INFO, MODULE, "wrote %.1f s of audio to %s", (double)dump_frames / OUTPUT_RATE, dump_path);
}

int skies_audio_dump_configure(const char *path, const char *seconds) {
    double limit = 0.0;
    if (seconds != NULL) {
        char *end;
        limit = strtod(seconds, &end);
        if (*end != '\0' || limit <= 0.0) {
            skies_log(SKIES_LOG_ERROR, MODULE, "--dump-seconds wants a positive number of seconds, not \"%s\"",
                      seconds);
            return 0;
        }
    }
    dump_path = malloc(strlen(path) + 1);
    strcpy(dump_path, path);
    dump_limit = (unsigned long long)(limit * OUTPUT_RATE);
    dump_armed = 1;
    skies_at_exit(dump_close);
    return 1;
}

void skies_audio_dump_start(void) {
    if (dump_path == NULL || dump_file != NULL || dump_done) {
        return;
    }
    dump_file = fopen(dump_path, "wb");
    if (dump_file == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "cannot write %s", dump_path);
        dump_done = 1;
        return;
    }
    dump_frames = 0;
    dump_write_header(0);
    {
        char name[1024];
        size_t length = strlen(dump_path);
        if (length > 4 && strcmp(dump_path + length - 4, ".wav") == 0) {
            length -= 4;
        }
        snprintf(name, sizeof(name), "%.*s.ticks.txt", (int)length, dump_path);
        dump_ticks_file = fopen(name, "w");
        if (dump_ticks_file == NULL) {
            skies_log(SKIES_LOG_WARNING, MODULE, "cannot write %s", name);
        } else {
            fprintf(dump_ticks_file, "# tick, then the sample of %s at the retrace that shows the tick's picture\n",
                    dump_path);
        }
    }
    skies_log(SKIES_LOG_INFO, MODULE, "recording audio to %s", dump_path);
    skies_dc_music_dump_start(dump_path);
}

void skies_audio_dump_hold(void) { dump_armed = 0; }

int skies_audio_dump_finished(void) { return dump_done; }

static void dump_frame(const short *samples, unsigned int frames) {
    unsigned char bytes[2 * 2 * 1024];
    unsigned int count = frames;
    unsigned int i;

    if (dump_file == NULL) {
        if (!dump_armed) {
            return;
        }
        skies_audio_dump_start();
        if (dump_file == NULL) {
            return;
        }
    }
    {
        /* SKIES_AUDIO_TRACE: where each 100th presented frame starts in the dump, so two
         * dumps can be lined up by frame. */
        static unsigned int marked;
        unsigned int frame = skies_vi_frames();
        if (frame != marked && frame % 100 == 0 && queue_trace_on()) {
            marked = frame;
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the dump is at sample %llu", frame, dump_frames);
        }
    }
    if (dump_limit != 0 && dump_frames + count > dump_limit) {
        count = (unsigned int)(dump_limit - dump_frames);
    }
    if (count > 1024) {
        count = 1024;
    }
    for (i = 0; i < count * 2; i++) {
        bytes[i * 2] = (unsigned char)samples[i];
        bytes[i * 2 + 1] = (unsigned char)((unsigned short)samples[i] >> 8);
    }
    fwrite(bytes, FRAME_BYTES, count, dump_file);
    dump_frames += count;
    if (dump_frames - dump_header_frames >= OUTPUT_RATE) {
        dump_write_header(dump_frames);
    }
    if (dump_limit != 0 && dump_frames >= dump_limit) {
        dump_close();
        dump_done = 1;
    }
}

/*
 * skies_audio_dump_tick (port; --dump-audio).
 * Game: none. Ties the dump to the game's ticks, so pictures captured of a run (--capture)
 *   can be put on the dump's timeline: a tick lasts as many fields as the game waited, two
 *   for most but more for a load (16 to 34 at the title's), and without
 *   --retail-disc-polls 3 to 9 at each refill of a streamed song. Under --fast the
 *   virtual clock, and so the dump, runs through those fields, so the dump's samples per
 *   tick vary and no fixed rate of pictures follows it (the development notes, "Put
 *   captured pictures on the audio dump's timeline").
 * In: tick, the frame just presented (skies_vi_frames), called once its retrace is reached
 *   and the AI buffers that ended by then have been delivered.
 * Out: none.
 * Side effects: the first call for a tick appends "<tick> <sample>" to <file>.ticks.txt
 *   beside the dump, the sample being the dump's length then: where the tick's picture
 *   starts to show, to the AI buffer (5 ms, 160 samples). Nothing without --dump-audio or
 *   before the dump starts.
 * Confirmed: the title clip's run, 2026-12-07 (the lessons entry).
 */
void skies_audio_dump_tick(unsigned int tick) {
    if (dump_ticks_file == NULL || tick == dump_ticks_last) {
        return;
    }
    dump_ticks_last = tick;
    fprintf(dump_ticks_file, "%u %llu\n", tick, dump_frames);
}

/* SKIES_AUDIO_TRACE: logs where the output turns silent or audible, by frame. */
static void trace(const short *samples, unsigned int frames) {
    static int traced = -1;
    static int sounding;
    unsigned int i;
    int loud = 0;
    if (traced < 0) {
        traced = getenv("SKIES_AUDIO_TRACE") != NULL;
    }
    if (!traced) {
        return;
    }
    for (i = 0; i < frames * 2; i++) {
        if (samples[i] > 64 || samples[i] < -64) {
            loud = 1;
            break;
        }
    }
    if (loud != sounding) {
        sounding = loud;
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: output turns %s", skies_vi_frames(), loud ? "audible" : "silent");
    }
}

void skies_audio_output(const short *samples, unsigned int frames) {
    int played = 0;
    trace(samples, frames);
    if (!output_tried) {
        output_open();
    }
    if (output_stream != NULL) {
        played = output_play(samples, frames);
    }
    /* The Dreamcast music's frames for the same 5 ms, on their own stream, dropped
     * with these and following their playback ratio. */
    skies_dc_music_advance(frames, played, output_ratio);
    if (dump_path != NULL && !dump_done) {
        dump_frame(samples, frames);
    }
}
