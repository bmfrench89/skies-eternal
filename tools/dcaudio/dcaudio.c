/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * dcaudio: renders the Dreamcast Skies of Arcadia soundtrack from the player's own discs
 * (README.md, decision 0018).
 *
 *   dcaudio --disc DISC1 [--disc DISC2] --out DIR [--max-seconds N] [--only M0231]...
 *           [--jobs N] [--format flac|wav] [--tempo m0372_0=732]...
 *   dcaudio --list DISC
 *   dcaudio --textures NAMES --disc DISC1 [--disc DISC2] --out FILE
 *
 * A disc is a .gdi or a .chd. It reads the sound driver, the resident bank and every music
 * bank (/SOUND/M0xxx.MLT) from the discs (a later disc fills in what an earlier one lacks),
 * runs each sequence through the real driver on an emulated AICA (render.c), one song a
 * CPU, and writes one file per song of each bank, DIR/<bank>_<song>.flac (m0231_0.flac,
 * m0460_8.flac: the bank as the GameCube names it, the song as the game requests it), each
 * cut where its sequence ends or loops (cut.c), and DIR/manifest.json describing them. The
 * disc's PCM streams (the .P16 files in /SOUND: the title and ending music) are converted
 * as they are (DIR/m02s.flac). The files are FLAC (flac.c), lossless and about half the
 * size of WAV; --format wav writes WAV instead, for tools that read only that.
 *
 * The launcher runs it and reads its progress from standard output, one line each:
 *   renders N            the renders ahead (a song, and each of its stems)
 *   done K/N LABEL: ...  one more finished
 *   error MESSAGE        it failed, and why (it then exits with status 1)
 *   finished SONGS       all written
 *
 * --textures does another job with the same discs: it copies the textures NAMES lists out of
 * the model files into FILE, undecoded, for the game to make replacements from (textures.c).
 * It prints the same lines, counting files.
 *
 * This program links Highly Theoretical, which is GPLv3, so it is GPLv3 too, and stays a
 * program of its own: the port runs it and reads what it writes, and links none of it.
 */
#include "cut.h"
#include "disc.h"
#include "flac.h"
#include "json.h"
#include "render.h"
#include "textures.h"
#include "util.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
/* After windows.h, which defines the types shellapi.h uses. */
#include <shellapi.h>
#endif

#define MAX_DISCS 4
#define MAX_WANTED 512
#define MAX_JOBS 1024
#define MAX_ONLY 64
#define MAX_TEMPOS 16

/* The world-map songs: on the world map the game sets the volume of their tracks 10 to 17
 * from the ship's distance to points on the map (fn_8009CDB8/fn_8009CBBC through
 * fn_80218DC4; docs/audio.md). Their sequences start those tracks at volume 0 or 1, so each
 * is rendered as stems: the song without them, and each layer alone at full volume, for
 * the player to mix by the game's levels. M0231 is the song the port loads on reaching the
 * world map; M0232 and M0233 are the other songs the world-map script (me099) names. The
 * Dreamcast sequences start their layers silent on MIDI channels 12 to 15, and M0233 also
 * on 10 and 11 (fn_8009CBBC raises tracks 10 to 15); a channel the sequence starts at full
 * volume is no layer and stays in the song. */
static const char *const LAYERED[] = {"M0231", "M0232", "M0233"};
#define LAYER_FIRST 10
#define LAYER_LAST 15
#define LAYER_LEVEL 127

typedef struct {
    char name[64]; /* "M0231.MLT" */
    int disc;
    const DiscFile *file;
} Wanted;

typedef struct {
    const Wanted *mlt;
    char label[64]; /* "m0231_0" */
    uint32_t bank, song;
    uint32_t tempo_offset; /* the file offset of the song's opening tempo event, or 0 */
    int tempo_ms;          /* --tempo: its milliseconds per beat instead, or 0 */
    int layer_channel[16];
    uint32_t layer_at[16]; /* the file offset of each layer's setup volume */
    int layer_count;
    /* the result */
    DcCut cut;
    int ok;
} Job;

static struct {
    Disc *discs[MAX_DISCS];
    int disc_count;
    Wanted wanted[MAX_WANTED];
    int wanted_count;
    DcBlob driver, resident;
    const char *out;
    const char *format; /* "flac" or "wav", the files' extension */
    long max_seconds;
    Job jobs[MAX_JOBS];
    int job_count, next_job, renders, renders_done;
    int failed;
    DcLock *lock;      /* the job queue, the progress count and the output */
    DcLock *disc_lock; /* reading the discs */
    struct {
        char label[64];
        int ms;
        int used;
    } tempos[MAX_TEMPOS]; /* --tempo */
    int tempo_count;
} g;

static void say(const char *format, ...) {
    va_list args;
    dc_lock(g.lock);
    va_start(args, format);
    vfprintf(stdout, format, args);
    va_end(args);
    fputc('\n', stdout);
    fflush(stdout);
    dc_unlock(g.lock);
}

static void fail(const char *format, ...) {
    char message[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(message, sizeof message, format, args);
    va_end(args);
    say("error %s", message);
    dc_lock(g.lock);
    g.failed = 1;
    dc_unlock(g.lock);
}

static uint32_t le32(const uint8_t *p) {
    return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24;
}

static void lower(char *text) {
    for (; *text; text++)
        if (*text >= 'A' && *text <= 'Z')
            *text += 'a' - 'A';
}

static const char *base_name(const char *path) {
    const char *slash = strrchr(path, '/');
    return slash != NULL ? slash + 1 : path;
}

/* ---- Files ------------------------------------------------------------------------------ */

/* Writes DIR/<name>.flac (or .wav), 16-bit stereo 44.1 kHz. */
static int write_recording(const char *name, const int16_t *pcm, long frames) {
    char path[2048];
    uint8_t header[44];
    uint32_t bytes = (uint32_t)frames * 4;
    FILE *f;
    snprintf(path, sizeof path, "%s/%s.%s", g.out, name, g.format);
    f = dc_fopen(path, "wb");
    if (f == NULL)
        return 0;
    if (strcmp(g.format, "flac") == 0) {
        int ok = dc_flac_write(f, pcm, frames);
        return fclose(f) == 0 && ok;
    }
    memcpy(header, "RIFF", 4);
    header[4] = (uint8_t)(bytes + 36), header[5] = (uint8_t)((bytes + 36) >> 8);
    header[6] = (uint8_t)((bytes + 36) >> 16), header[7] = (uint8_t)((bytes + 36) >> 24);
    memcpy(header + 8, "WAVEfmt ", 8);
    static const uint8_t format[20] = {16, 0, 0, 0, 1, 0, 2, 0, 0x44, 0xAC, 0, 0, 0x10, 0xB1, 2, 0, 4, 0, 16, 0};
    memcpy(header + 16, format, 20); /* PCM, 2 channels, 44100 Hz, 176400 bytes/s, 4-byte frames, 16 bits */
    memcpy(header + 36, "data", 4);
    header[40] = (uint8_t)bytes, header[41] = (uint8_t)(bytes >> 8);
    header[42] = (uint8_t)(bytes >> 16), header[43] = (uint8_t)(bytes >> 24);
    int ok = fwrite(header, 1, 44, f) == 44;
    /* Little-endian samples, as the host keeps them (every target is little-endian). */
    ok = ok && fwrite(pcm, 4, (size_t)frames, f) == (size_t)frames;
    ok = fclose(f) == 0 && ok;
    return ok;
}

static uint8_t *read_wanted(const Wanted *w, size_t *size) {
    char err[512];
    uint8_t *data;
    dc_lock(g.disc_lock);
    data = disc_read_file(g.discs[w->disc], w->file, err, sizeof err);
    dc_unlock(g.disc_lock);
    if (data == NULL)
        fail("%s", err);
    *size = data != NULL ? w->file->size : 0;
    return data;
}

static const Wanted *find_wanted(const char *name) {
    for (int i = 0; i < g.wanted_count; i++)
        if (strcmp(g.wanted[i].name, name) == 0)
            return &g.wanted[i];
    return NULL;
}

/* P16 streams are 16-bit little-endian PCM, left and right in alternating 8 KB blocks,
 * 44.1 kHz (the title stream matches the GameCube's m02 to the sample). */
static long p16_convert(const uint8_t *data, size_t size, const char *name) {
    const size_t block = 8192;
    size_t left = 0, right = 0;
    for (size_t o = 0; o < size; o += 2 * block) {
        left += size - o < block ? size - o : block;
        right += o + block < size ? (size - o - block < block ? size - o - block : block) : 0;
    }
    long n = (long)((left < right ? left : right) / 2);
    int16_t *pcm = malloc(sizeof(int16_t) * 2 * (n > 0 ? n : 1));
    if (pcm == NULL)
        return -1;
    for (long i = 0; i < n; i++) {
        size_t byte = (size_t)i * 2, o = byte / block * 2 * block + byte % block;
        pcm[2 * i] = (int16_t)(data[o] | data[o + 1] << 8);
        pcm[2 * i + 1] = (int16_t)(data[o + block] | data[o + block + 1] << 8);
    }
    int ok = write_recording(name, pcm, n);
    free(pcm);
    return ok ? n : -1;
}

/* ---- Banks ------------------------------------------------------------------------------ */

/* The file's own SMSB unit: its (offset, size), or 0. */
static int smsb_unit(const uint8_t *mlt, size_t size, uint32_t *offset, uint32_t *length) {
    uint32_t count = size >= 12 ? le32(mlt + 8) : 0;
    for (uint32_t i = 0; i < count && 0x40 + i * 0x20 <= size; i++) {
        const uint8_t *unit = mlt + 0x20 + i * 0x20;
        if (memcmp(unit, "SMSB", 4) == 0 && le32(unit + 16) != 0xFFFFFFFFu) {
            *offset = le32(unit + 16);
            *length = le32(unit + 20);
            return 1;
        }
    }
    return 0;
}

/* The layer channels the sequence starts silent: a song's setup block sets each channel's
 * volume with a 4-byte event, B<channel> 07 <volume> <delta>; the layers' volume is 0 or 1. */
static void layer_volumes(const uint8_t *mlt, size_t size, Job *job) {
    uint32_t offset, length;
    if (!smsb_unit(mlt, size, &offset, &length) || offset >= size)
        return;
    uint32_t span = length < 0x200 ? length : 0x200;
    if (offset + span > size)
        span = (uint32_t)(size - offset);
    for (int channel = LAYER_FIRST; channel <= LAYER_LAST; channel++) {
        for (uint32_t at = 0; at + 1 < span; at++) {
            if (mlt[offset + at] == (0xB0 | channel) && mlt[offset + at + 1] == 0x07) {
                if (at + 2 < span && mlt[offset + at + 2] <= 1) {
                    job->layer_channel[job->layer_count] = channel;
                    job->layer_at[job->layer_count] = offset + at + 2;
                    job->layer_count++;
                }
                break;
            }
        }
    }
}

/*
 * --tempo: where the song's opening tempo event is. A song's data in its SMSB unit starts
 * with "SMSD" and two words, then the events; the first is the tempo, 0x84, the beat in
 * milliseconds as a big-endian halfword, and a delta of 0 (every song on the discs starts
 * so: m0372_0's is 722 ms, 83.1 a minute). Rewriting it changes the tempo the driver
 * plays the whole song at, unless the song changes tempo later; the instruments and the
 * pitch stay as they are (README.md, "Tempo").
 */
static uint32_t tempo_offset(const uint8_t *mlt, size_t size, uint32_t smsb, uint32_t song) {
    uint32_t at;
    if (smsb + 0x14 + 4 * song > size)
        return 0;
    at = smsb + le32(mlt + smsb + 0x10 + 4 * song);
    if (at + 0x10 > size || memcmp(mlt + at, "SMSD", 4) != 0 || mlt[at + 0xC] != 0x84)
        return 0;
    return at + 0xC;
}

/* Adds a job for each sequence in the file's own SMSB units. */
static void plan_bank(const Wanted *w, const uint8_t *mlt, size_t size) {
    char stem[64];
    int layered = 0;
    snprintf(stem, sizeof stem, "%.*s", (int)(strrchr(w->name, '.') - w->name), w->name);
    for (size_t i = 0; i < sizeof LAYERED / sizeof *LAYERED; i++)
        layered |= strcmp(stem, LAYERED[i]) == 0;
    lower(stem);
    uint32_t count = size >= 12 ? le32(mlt + 8) : 0;
    for (uint32_t i = 0; i < count && 0x40 + i * 0x20 <= size; i++) {
        const uint8_t *unit = mlt + 0x20 + i * 0x20;
        uint32_t bank = le32(unit + 4), offset = le32(unit + 16);
        if (memcmp(unit, "SMSB", 4) != 0 || offset == 0xFFFFFFFFu || offset + 0xC >= size)
            continue;
        for (uint32_t song = 0; song < mlt[offset + 0xC] && g.job_count < MAX_JOBS; song++) {
            Job *job = &g.jobs[g.job_count++];
            memset(job, 0, sizeof *job);
            job->mlt = w;
            job->bank = bank;
            job->song = song;
            snprintf(job->label, sizeof job->label, "%s_%u", stem, song);
            for (int t = 0; t < g.tempo_count; t++)
                if (strcmp(g.tempos[t].label, job->label) == 0) {
                    job->tempo_ms = g.tempos[t].ms;
                    job->tempo_offset = tempo_offset(mlt, size, offset, song);
                    g.tempos[t].used = 1;
                }
            if (layered)
                layer_volumes(mlt, size, job);
            g.renders += 1 + job->layer_count;
        }
    }
}

/* ---- Rendering -------------------------------------------------------------------------- */

static int render(const DcBlob *bank, uint32_t mask, const Job *job, DcRender *out) {
    char err[512];
    DcBlob banks[2] = {g.resident, *bank};
    if (!dc_render(g.driver, banks, 2, job->bank, job->song, mask, g.max_seconds, out, err, sizeof err)) {
        fail("%s: %s", job->label, err);
        return 0;
    }
    return 1;
}

static void finished_one(const char *what) {
    dc_lock(g.lock);
    int done = ++g.renders_done, total = g.renders;
    dc_unlock(g.lock);
    say("done %d/%d %s", done, total, what);
}

static void run_job(Job *job) {
    size_t size;
    uint8_t *mlt = read_wanted(job->mlt, &size);
    DcRender r;
    uint32_t mask = 0;
    if (mlt == NULL)
        return;
    if (job->tempo_ms > 0) {
        if (job->tempo_offset == 0) {
            fail("%s: --tempo: the song doesn't start with a tempo event", job->label);
            free(mlt);
            return;
        }
        mlt[job->tempo_offset + 1] = (uint8_t)(job->tempo_ms >> 8);
        mlt[job->tempo_offset + 2] = (uint8_t)job->tempo_ms;
    }
    DcBlob bank = {mlt, size};
    for (int i = 0; i < job->layer_count; i++)
        mask |= 1u << job->layer_channel[i];
    if (!render(&bank, mask, job, &r)) {
        free(mlt);
        return;
    }
    job->cut = dc_cut(&r, job->tempo_ms > 0);
    if (!write_recording(job->label, r.pcm, job->cut.frames)) {
        fail("can't write %s/%s.%s", g.out, job->label, g.format);
        dc_render_free(&r);
        free(mlt);
        return;
    }
    dc_render_free(&r);
    {
        char line[256];
        const char *kind = job->cut.held ? "held" : job->cut.loops ? "loops" : "ends";
        int n = snprintf(line, sizeof line, "%s bank %u song %u: %s, %.1f s", job->label, job->bank, job->song, kind,
                         job->cut.frames / (double)DC_RATE);
        for (int i = 0; i < job->layer_count && n < (int)sizeof line; i++)
            n += snprintf(line + n, sizeof line - n, "%s%d%s", i == 0 ? ", layers [" : ", ", job->layer_channel[i],
                          i + 1 == job->layer_count ? "]" : "");
        finished_one(line);
    }
    /* Each layer at full volume, every other channel silent, cut to the song's length. */
    for (int i = 0; i < job->layer_count && !g.failed; i++) {
        uint8_t *patched = malloc(size);
        char name[96];
        if (patched == NULL) {
            fail("out of memory");
            break;
        }
        memcpy(patched, mlt, size);
        patched[job->layer_at[i]] = LAYER_LEVEL;
        DcBlob solo = {patched, size};
        int ok = render(&solo, 0xFFFFu & ~(1u << job->layer_channel[i]), job, &r);
        free(patched);
        if (!ok)
            break;
        int16_t *pcm = calloc((size_t)job->cut.frames * 2 + 2, sizeof(int16_t));
        if (pcm == NULL) {
            dc_render_free(&r);
            fail("out of memory");
            break;
        }
        memcpy(pcm, r.pcm, sizeof(int16_t) * 2 * (size_t)(r.frames < job->cut.frames ? r.frames : job->cut.frames));
        dc_render_free(&r);
        snprintf(name, sizeof name, "%s_t%d", job->label, job->layer_channel[i]);
        ok = write_recording(name, pcm, job->cut.frames);
        free(pcm);
        if (!ok) {
            fail("can't write %s/%s.%s", g.out, name, g.format);
            break;
        }
        finished_one(name);
    }
    free(mlt);
    job->ok = !g.failed;
}

static void worker(void *unused) {
    (void)unused;
    for (;;) {
        Job *job = NULL;
        dc_lock(g.lock);
        if (!g.failed && g.next_job < g.job_count)
            job = &g.jobs[g.next_job++];
        dc_unlock(g.lock);
        if (job == NULL)
            return;
        run_job(job);
    }
}

/* ---- The manifest ----------------------------------------------------------------------- */

static JValue *song_entry(const Job *job) {
    JValue *entry = j_object();
    j_set(entry, "frames", j_int(job->cut.frames));
    j_set(entry, "end_frames", j_int(job->cut.end_frames));
    j_set(entry, "loops", j_bool(job->cut.loops));
    if (job->cut.held)
        j_set(entry, "held", j_bool(1));
    if (job->cut.loops && job->cut.loop_found)
        j_set(entry, "loop_start_frames", j_int(job->cut.loop_start));
    if (job->cut.loops && !job->cut.loop_found)
        j_set(entry, "loop_found", j_bool(0));
    if (job->tempo_ms > 0)
        j_set(entry, "tempo_ms", j_int(job->tempo_ms));
    if (job->layer_count > 0) {
        JValue *layers = j_object();
        for (int i = 0; i < job->layer_count; i++) {
            char channel[8], name[96];
            snprintf(channel, sizeof channel, "%d", job->layer_channel[i]);
            snprintf(name, sizeof name, "%s_t%d", job->label, job->layer_channel[i]);
            j_set(layers, channel, j_string(name));
        }
        j_set(entry, "layers", layers);
        j_set(entry, "layer_level", j_int(LAYER_LEVEL));
    }
    return entry;
}

/* The manifest already in the folder, when it is this version: a run with --only adds to it. */
static JValue *old_manifest(const char *path) {
    FILE *f = dc_fopen(path, "rb");
    JValue *old = NULL;
    if (f == NULL)
        return NULL;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    rewind(f);
    char *text = malloc(size + 1);
    if (text != NULL && fread(text, 1, size, f) == (size_t)size) {
        text[size] = 0;
        old = j_parse(text);
    }
    free(text);
    fclose(f);
    JValue *version = j_get(old, "version");
    if (version == NULL || version->type != J_INT || version->number != 1) {
        j_free(old);
        return NULL;
    }
    return old;
}

static int write_manifest(const char *path, const JValue *manifest) {
    FILE *f = dc_fopen(path, "wb");
    if (f == NULL)
        return 0;
    j_write(f, manifest);
    return fclose(f) == 0;
}

/* ---- Main ------------------------------------------------------------------------------- */

static int usage(void) {
    fprintf(stderr, "usage: dcaudio --disc DISC.gdi|.chd [--disc DISC2] --out DIR [--max-seconds N] "
                    "[--only M0231]... [--jobs N] [--format flac|wav] [--tempo m0372_0=732]...\n"
                    "       dcaudio --list DISC\n"
                    "       dcaudio --textures NAMES --disc DISC [--disc DISC2] --out FILE\n");
    return 2;
}

static int keep(const char *path) {
    const char *name = base_name(path);
    size_t n = strlen(name);
    if (strcmp(path, "/BONITO.DRV") == 0 || strcmp(path, "/ARESNEW.MLT") == 0)
        return 1;
    if (strncmp(path, "/SOUND/", 7) != 0 || n < 4)
        return 0;
    return (strncmp(name, "M0", 2) == 0 && strcmp(name + n - 4, ".MLT") == 0) || strcmp(name + n - 4, ".P16") == 0;
}

static int list(const char *path) {
    char err[512];
    Disc *disc = disc_open(path, err, sizeof err);
    if (disc == NULL) {
        fprintf(stderr, "dcaudio: %s\n", err);
        return 1;
    }
    for (size_t i = 0; i < disc_file_count(disc); i++) {
        const DiscFile *f = disc_file(disc, i);
        printf("%11u %7u %s\n", f->size, f->lba, f->path);
    }
    disc_close(disc);
    return 0;
}

static int compare_wanted(const void *a, const void *b) {
    return strcmp(((const Wanted *)a)->name, ((const Wanted *)b)->name);
}

/* --textures: the discs opened, textures.c's copy, and the discs closed. */
static int copy_textures(const char *names, const char *const *paths, int count) {
    char err[1024];
    int ok = 1;
    for (int d = 0; ok && d < count; d++) {
        g.discs[d] = disc_open(paths[d], err, sizeof err);
        ok = g.discs[d] != NULL;
        g.disc_count += ok;
    }
    ok = ok && dc_textures_copy(g.discs, g.disc_count, names, g.out, err, sizeof err);
    if (!ok)
        fail("%s", err);
    for (int d = 0; d < g.disc_count; d++)
        disc_close(g.discs[d]);
    return ok ? 0 : 1;
}

static int run(int argc, char **argv) {
    const char *discs[MAX_DISCS], *only[MAX_ONLY], *textures = NULL;
    int disc_count = 0, only_count = 0, threads = 0;
    char err[1024], path[2048];
    double started = dc_seconds();
    g.max_seconds = 360;
    g.format = "flac";
    for (int i = 1; i < argc; i += 2) {
        const char *next = i + 1 < argc ? argv[i + 1] : NULL;
        if (strcmp(argv[i], "--list") == 0 && next != NULL)
            return list(next);
        if (next == NULL)
            return usage();
        if (strcmp(argv[i], "--disc") == 0 && disc_count < MAX_DISCS)
            discs[disc_count++] = next;
        else if (strcmp(argv[i], "--out") == 0)
            g.out = next;
        else if (strcmp(argv[i], "--textures") == 0)
            textures = next;
        else if (strcmp(argv[i], "--max-seconds") == 0)
            g.max_seconds = atol(next);
        else if (strcmp(argv[i], "--only") == 0 && only_count < MAX_ONLY)
            only[only_count++] = next;
        else if (strcmp(argv[i], "--jobs") == 0)
            threads = atoi(next);
        else if (strcmp(argv[i], "--format") == 0 && (strcmp(next, "flac") == 0 || strcmp(next, "wav") == 0))
            g.format = next;
        else if (strcmp(argv[i], "--tempo") == 0 && g.tempo_count < MAX_TEMPOS && strchr(next, '=') != NULL &&
                 (size_t)(strchr(next, '=') - next) < sizeof g.tempos[0].label) {
            int ms = atoi(strchr(next, '=') + 1);
            if (ms < 100 || ms > 5000)
                return usage();
            snprintf(g.tempos[g.tempo_count].label, sizeof g.tempos[0].label, "%.*s", (int)(strchr(next, '=') - next),
                     next);
            lower(g.tempos[g.tempo_count].label);
            g.tempos[g.tempo_count++].ms = ms;
        }
        else
            return usage();
    }
    if (disc_count == 0 || g.out == NULL || g.max_seconds <= 0)
        return usage();
    g.lock = dc_lock_new();
    g.disc_lock = dc_lock_new();
    if (textures != NULL)
        return copy_textures(textures, discs, disc_count);
    if (dc_mkdir(g.out) != 0) {
        fail("can't make the folder %s", g.out);
        return 1;
    }

    /* The files, the first disc's where both have one. */
    for (int d = 0; d < disc_count; d++) {
        Disc *disc = disc_open(discs[d], err, sizeof err);
        if (disc == NULL) {
            fail("%s", err);
            return 1;
        }
        g.discs[g.disc_count++] = disc;
        for (size_t i = 0; i < disc_file_count(disc); i++) {
            const DiscFile *file = disc_file(disc, i);
            if (!keep(file->path) || find_wanted(base_name(file->path)) != NULL || g.wanted_count == MAX_WANTED)
                continue;
            Wanted *w = &g.wanted[g.wanted_count++];
            snprintf(w->name, sizeof w->name, "%s", base_name(file->path));
            w->disc = d;
            w->file = file;
        }
    }
    qsort(g.wanted, g.wanted_count, sizeof(Wanted), compare_wanted);
    const Wanted *driver = find_wanted("BONITO.DRV"), *resident = find_wanted("ARESNEW.MLT");
    if (driver == NULL || resident == NULL) {
        fail("no Skies of Arcadia sound driver on %s (BONITO.DRV and ARESNEW.MLT): is it the Dreamcast "
             "Skies of Arcadia?",
             disc_count > 1 ? "these discs" : "this disc");
        return 1;
    }
    g.driver.data = read_wanted(driver, &g.driver.size);
    g.resident.data = read_wanted(resident, &g.resident.size);
    if (g.driver.data == NULL || g.resident.data == NULL)
        return 1;

    /* What to render, and the streams, converted as they are. */
    snprintf(path, sizeof path, "%s/manifest.json", g.out);
    JValue *manifest = old_manifest(path);
    if (manifest == NULL) {
        manifest = j_object();
        j_set(manifest, "version", j_int(1));
    }
    j_set(manifest, "rate", j_int(DC_RATE));
    if (j_get(manifest, "songs") == NULL)
        j_set(manifest, "songs", j_object());
    if (j_get(manifest, "streams") == NULL)
        j_set(manifest, "streams", j_object());
    int streams = 0;
    for (int i = 0; i < g.wanted_count; i++) {
        const Wanted *w = &g.wanted[i];
        const char *dot = strrchr(w->name, '.');
        char stem[64];
        int wanted = only_count == 0;
        snprintf(stem, sizeof stem, "%.*s", (int)(dot - w->name), w->name);
        for (int k = 0; k < only_count; k++)
            wanted |= strcmp(stem, only[k]) == 0;
        if (!wanted || (strcmp(dot, ".P16") != 0 && strncmp(stem, "M0", 2) != 0))
            continue;
        size_t size;
        uint8_t *data = read_wanted(w, &size);
        if (data == NULL)
            return 1;
        if (strcmp(dot, ".P16") == 0) {
            lower(stem);
            long frames = p16_convert(data, size, stem);
            if (frames < 0) {
                fail("can't write %s/%s.%s", g.out, stem, g.format);
                return 1;
            }
            JValue *entry = j_object();
            j_set(entry, "frames", j_int(frames));
            j_set(j_get(manifest, "streams"), stem, entry);
            say("stream %s", stem);
            streams++;
        } else {
            plan_bank(w, data, size);
        }
        free(data);
    }
    for (int t = 0; t < g.tempo_count; t++)
        if (!g.tempos[t].used) {
            fail("--tempo: no song %s", g.tempos[t].label);
            return 1;
        }
    say("renders %d", g.renders);

    /* One song a CPU. A render holds up to max_seconds of audio and the loop search a
     * second copy (about 130 MB at 360 s), so a phone gets fewer. */
    if (threads <= 0) {
        threads = dc_cpu_count();
#ifdef __ANDROID__
        if (threads > 4)
            threads = 4;
#else
        if (threads > 12)
            threads = 12;
#endif
    }
    if (threads > g.job_count)
        threads = g.job_count > 0 ? g.job_count : 1;
    dc_render_init();
    DcThread *pool[64];
    int started_threads = 0;
    for (int i = 0; i < threads && i < 64; i++) {
        pool[i] = dc_thread_start(worker, NULL);
        if (pool[i] == NULL)
            break;
        started_threads++;
    }
    if (started_threads == 0)
        worker(NULL);
    for (int i = 0; i < started_threads; i++)
        dc_thread_join(pool[i]);
    if (g.failed)
        return 1;

    JValue *songs = j_get(manifest, "songs");
    for (int i = 0; i < g.job_count; i++)
        j_set(songs, g.jobs[i].label, song_entry(&g.jobs[i]));
    if (!write_manifest(path, manifest)) {
        fail("can't write %s", path);
        return 1;
    }
    j_free(manifest);
    say("finished %d songs, %d streams, in %.0f s", g.job_count, streams, dc_seconds() - started);
    for (int d = 0; d < g.disc_count; d++)
        disc_close(g.discs[d]);
    return 0;
}

int main(int argc, char **argv) {
#ifdef _WIN32
    /* The arguments as UTF-8, whatever the console's code page. */
    int wide_count = 0;
    wchar_t **wide = CommandLineToArgvW(GetCommandLineW(), &wide_count);
    if (wide != NULL) {
        argv = calloc(wide_count + 1, sizeof(char *));
        for (int i = 0; i < wide_count; i++) {
            int n = WideCharToMultiByte(CP_UTF8, 0, wide[i], -1, NULL, 0, NULL, NULL);
            argv[i] = malloc(n > 0 ? n : 1);
            WideCharToMultiByte(CP_UTF8, 0, wide[i], -1, argv[i], n, NULL, NULL);
        }
        argc = wide_count;
        LocalFree(wide);
    }
#endif
    return run(argc, argv);
}
