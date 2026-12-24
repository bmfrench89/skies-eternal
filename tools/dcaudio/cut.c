/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Cuts a render and finds its loop (cut.h). This is the same procedure dcaudio.py had in
 * numpy until 2026-11-24, step for step, so the native tool's manifest gives the loop
 * points that were checked by ear; README.md "What it writes" says why each step is there.
 */
#include "cut.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define RATE DC_RATE
#define PARK (10 * RATE) /* render.c's PARK_SECONDS */
#define TAIL (RATE / 2)  /* silence kept after the last sound */
#define BIN 441          /* frames per envelope value */
#define PI 3.14159265358979323846

/* ---- FFT ------------------------------------------------------------------------------ */

/* An in-place radix-2 complex FFT of a power-of-two size. */
typedef struct {
    int n;
    double *cos, *sin;
    int *reverse;
} Fft;

static int fft_init(Fft *f, int n) {
    int bits = 0;
    while ((1 << bits) < n)
        bits++;
    f->n = n;
    f->cos = malloc(sizeof(double) * (n / 2));
    f->sin = malloc(sizeof(double) * (n / 2));
    f->reverse = malloc(sizeof(int) * n);
    if (f->cos == NULL || f->sin == NULL || f->reverse == NULL)
        return 0;
    for (int k = 0; k < n / 2; k++) {
        f->cos[k] = cos(2.0 * PI * k / n);
        f->sin[k] = sin(2.0 * PI * k / n);
    }
    for (int i = 0; i < n; i++) {
        int r = 0;
        for (int b = 0; b < bits; b++)
            r |= ((i >> b) & 1) << (bits - 1 - b);
        f->reverse[i] = r;
    }
    return 1;
}

static void fft_free(Fft *f) {
    free(f->cos);
    free(f->sin);
    free(f->reverse);
}

/* Forward (inverse = 0) or unscaled inverse transform of re + i im. */
static void fft_run(const Fft *f, double *re, double *im, int inverse) {
    int n = f->n;
    for (int i = 0; i < n; i++) {
        int j = f->reverse[i];
        if (j > i) {
            double t = re[i];
            re[i] = re[j];
            re[j] = t;
            t = im[i];
            im[i] = im[j];
            im[j] = t;
        }
    }
    for (int size = 2; size <= n; size *= 2) {
        int half = size / 2, step = n / size;
        for (int start = 0; start < n; start += size) {
            for (int k = 0; k < half; k++) {
                double wr = f->cos[k * step], wi = inverse ? f->sin[k * step] : -f->sin[k * step];
                int a = start + k, b = a + half;
                double tr = re[b] * wr - im[b] * wi, ti = re[b] * wi + im[b] * wr;
                re[b] = re[a] - tr;
                im[b] = im[a] - ti;
                re[a] += tr;
                im[a] += ti;
            }
        }
    }
}

static int pow2_at_least(long n) {
    int p = 1;
    while (p < n)
        p *= 2;
    return p;
}

/* ---- Helpers -------------------------------------------------------------------------- */

static int compare_doubles(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return x < y ? -1 : x > y;
}

/* numpy's median: the middle value, or the mean of the two middle ones. */
static double median(double *values, int count) {
    qsort(values, count, sizeof(double), compare_doubles);
    return count % 2 ? values[count / 2] : (values[count / 2 - 1] + values[count / 2]) / 2.0;
}

static int peak(const int16_t *pcm, long frame) {
    int l = abs(pcm[2 * frame]), r = abs(pcm[2 * frame + 1]);
    return l > r ? l : r;
}

/* The frame after the last one louder than `silent` at or after `from`. */
static long last_sound(const DcRender *r, long from, int silent) {
    for (long i = r->frames - 1; i >= from; i--)
        if (peak(r->pcm, i) > silent)
            return i + 1;
    return from;
}

/* ---- The loop's length, from the envelope --------------------------------------------- */

typedef struct {
    int lag;
    double score;
} Candidate;

static int by_correlation(const void *a, const void *b) {
    const Candidate *x = a, *y = b;
    if (x->score != y->score)
        return x->score > y->score ? -1 : 1;
    return x->lag - y->lag;
}

/* Median best correlation of 1 s windows with their copy `lag` bins later, and the median
 * offset (frames) that gave it. */
static void match(const float *x, long total, int lag, const Fft *f, double *re, double *im, double *score,
                  int *offset) {
    const int window = RATE, slack = 2 * BIN, n = f->n;
    double *scores = NULL, *offsets = NULL;
    int count = 0, capacity = 0;
    for (long at = RATE * 2; at < total - (long)lag * BIN - window - slack; at += RATE * 4) {
        const float *a = x + at, *b = x + at + (long)lag * BIN - slack;
        int any = 0;
        for (int i = 0; i < window && !any; i++)
            any = a[i] != 0.0f;
        if (!any)
            continue;
        /* Both windows in one transform: a in the real part, b in the imaginary. */
        for (int i = 0; i < n; i++) {
            re[i] = i < window ? a[i] : 0.0;
            im[i] = i < window + 2 * slack ? b[i] : 0.0;
        }
        fft_run(f, re, im, 0);
        /* B * conj(A), from Z = A + iB: A = (Z[k] + conj Z[-k]) / 2, B = (Z[k] - conj Z[-k]) / 2i. */
        for (int k = 0; k <= n / 2; k++) {
            int m = (n - k) % n;
            double zr = re[k], zi = im[k], wr = re[m], wi = im[m];
            double ar = (zr + wr) / 2, ai = (zi - wi) / 2;
            double br = (zi + wi) / 2, bi = -(zr - wr) / 2;
            double cr = br * ar + bi * ai, ci = bi * ar - br * ai;
            re[k] = cr;
            im[k] = ci;
            if (m != k) {
                re[m] = cr;
                im[m] = -ci;
            }
        }
        fft_run(f, re, im, 1);
        int best = 0;
        for (int k = 1; k <= 2 * slack; k++)
            if (re[k] > re[best])
                best = k;
        double na = 0.0, nb = 0.0;
        for (int i = 0; i < window; i++) {
            na += (double)a[i] * a[i];
            nb += (double)b[best + i] * b[best + i];
        }
        if (count == capacity) {
            capacity = capacity ? capacity * 2 : 64;
            scores = realloc(scores, sizeof(double) * capacity);
            offsets = realloc(offsets, sizeof(double) * capacity);
        }
        scores[count] = (re[best] / n) / (sqrt(na) * sqrt(nb) + 1e-12);
        offsets[count] = best - slack;
        count++;
    }
    if (count < 3) {
        *score = 0.0;
        *offset = 0;
    } else {
        *score = median(scores, count);
        *offset = (int)median(offsets, count);
    }
    free(scores);
    free(offsets);
}

/* For a song that never ends: its loop's start and length in frames, or 0.
 *
 * The driver's passes repeat the notes exactly but not the waveform (the AICA's LFOs run
 * free). Candidate lengths are the peaks of the envelope's self-correlation; the one whose
 * samples match best a loop later, through the whole render, wins (a bar of rhythm
 * matches its envelope but not its notes). The start is the first second that matches its
 * copy one loop later. */
static int find_loop(const DcRender *r, long *loop_start, long *loop_length) {
    long total = r->frames, n = total / BIN;
    int found = 0;
    float *x = malloc(sizeof(float) * (total > 0 ? total : 1));
    double *e = malloc(sizeof(double) * (n > 0 ? n : 1));
    if (x == NULL || e == NULL)
        goto done;
    for (long i = 0; i < total; i++)
        x[i] = ((float)r->pcm[2 * i] + (float)r->pcm[2 * i + 1]) / 2.0f;
    double mean = 0.0;
    for (long i = 0; i < n; i++) {
        double sum = 0.0;
        for (int j = 0; j < BIN; j++)
            sum += (double)x[i * BIN + j] * x[i * BIN + j];
        e[i] = log1p(sqrt(sum / BIN));
        mean += e[i];
    }
    mean = n > 0 ? mean / n : 0.0;
    for (long i = 0; i < n; i++)
        e[i] -= mean;
    if (n / 2 <= 500) /* loops of 5 s and more */
        goto done;

    /* The envelope's self-correlation, each lag over the energy it overlaps. */
    Candidate *lags;
    {
        Fft f;
        int size = pow2_at_least(2 * n);
        double *re = calloc(size, sizeof(double)), *im = calloc(size, sizeof(double));
        double *energy = malloc(sizeof(double) * n);
        lags = malloc(sizeof(Candidate) * (n / 2 - 500));
        if (re == NULL || im == NULL || energy == NULL || lags == NULL || !fft_init(&f, size)) {
            free(re), free(im), free(energy), free(lags);
            goto done;
        }
        for (long i = 0; i < n; i++)
            re[i] = e[i];
        fft_run(&f, re, im, 0);
        for (int k = 0; k < size; k++) {
            re[k] = re[k] * re[k] + im[k] * im[k];
            im[k] = 0.0;
        }
        fft_run(&f, re, im, 1);
        energy[n - 1] = e[n - 1] * e[n - 1];
        for (long i = n - 2; i >= 0; i--)
            energy[i] = energy[i + 1] + e[i] * e[i];
        for (long lag = 500; lag < n / 2; lag++) {
            lags[lag - 500].lag = (int)lag;
            lags[lag - 500].score = (re[lag] / size) / (sqrt(energy[lag] * energy[0]) + 1e-12);
        }
        fft_free(&f);
        free(re), free(im), free(energy);
    }
    long lag_count = n / 2 - 500;
    qsort(lags, lag_count, sizeof(Candidate), by_correlation);
    if (lag_count > 40)
        lag_count = 40;

    /* The candidate whose samples match best, rounded to 0.01; the shorter of equals. */
    {
        Fft f;
        int size = pow2_at_least(RATE + 4 * BIN); /* the later window and its slack */
        double *re = malloc(sizeof(double) * size), *im = malloc(sizeof(double) * size);
        double best_key = -INFINITY, best_score = 0.0;
        int best_lag = 0, best_offset = 0;
        if (re == NULL || im == NULL || !fft_init(&f, size)) {
            free(re), free(im), free(lags);
            goto done;
        }
        for (long i = 0; i < lag_count; i++) {
            double score;
            int offset;
            match(x, total, lags[i].lag, &f, re, im, &score, &offset);
            double key = nearbyint(score * 100.0);
            if (key > best_key || (key == best_key && lags[i].lag < best_lag)) {
                best_key = key;
                best_score = score;
                best_lag = lags[i].lag;
                best_offset = offset;
            }
        }
        fft_free(&f);
        free(re), free(im), free(lags);
        if (best_score < 0.5)
            goto done;
        long length = (long)best_lag * BIN + best_offset;
        long step = length / BIN;
        for (long t = 0; t < n - step - 100; t++) {
            double ma = 0.0, mb = 0.0, dot = 0.0, na = 0.0, nb = 0.0;
            for (int i = 0; i < 100; i++) {
                ma += e[t + i];
                mb += e[t + step + i];
            }
            ma /= 100, mb /= 100;
            for (int i = 0; i < 100; i++) {
                double a = e[t + i] - ma, b = e[t + step + i] - mb;
                dot += a * b;
                na += a * a;
                nb += b * b;
            }
            na = sqrt(na), nb = sqrt(nb);
            if (na > 0 && dot / (na * nb + 1e-12) > 0.8) {
                *loop_start = t * BIN;
                *loop_length = length;
                found = 1;
                break;
            }
        }
    }
done:
    free(x);
    free(e);
    return found;
}

/* ---- The loop's start, from the driver ------------------------------------------------- */

/* The read position at a frame: the last event at or before it (the first event's, before
 * any). */
static uint32_t position_at(const DcRender *r, long frame) {
    size_t lo = 0, hi = r->event_count;
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        if (r->events[mid].at <= frame)
            lo = mid + 1;
        else
            hi = mid;
    }
    return r->events[lo > 0 ? lo - 1 : 0].position;
}

/* Where a loop of `length` frames really starts, from the driver's read position: the
 * first frame that starts 10 s in which every 1 s window has the position at t equal to
 * the position at t + length (within 8 log steps) nine times in ten, from its first
 * match. -1 when the log never settles into the loop. The envelope's guess (find_loop) can
 * land in an intro that sounds like the loop but isn't it: M0232's said 15.4 s, while the
 * position repeats only from 40.6 s, so every pass replayed 25 s of the intro. */
static long loop_start_from_log(const DcRender *r, long length) {
    const int step = 64, window = RATE, per = window / step, run = 10 * per;
    long total = r->frames, count, result = -1;
    if (r->event_count == 0 || total <= length + window)
        return -1;
    count = (total - length + step - 1) / step;
    if (count < per)
        return -1;
    unsigned char *same = calloc(count, 1);
    unsigned char *ok = calloc(count - per + 1, 1);
    if (same == NULL || ok == NULL)
        goto done;
    for (long i = 0; i < count; i++) {
        long t = i * step;
        uint32_t here = position_at(r, t);
        for (int slack = -8 * step; slack <= 8 * step && !same[i]; slack += step) /* the log's steps land a few blocks apart */
            same[i] = here == position_at(r, t + length + slack);
    }
    long hits = 0, ok_count = count - per + 1;
    for (long i = 0; i < per; i++)
        hits += same[i];
    for (long j = 0; j < ok_count; j++) {
        ok[j] = hits * 10 >= 9L * per;
        if (j + per < count)
            hits += same[j + per] - same[j];
    }
    if (ok_count < run)
        goto done;
    long run_hits = 0;
    for (long j = 0; j < run; j++)
        run_hits += ok[j];
    for (long j = 0; j + run <= ok_count; j++) {
        if (run_hits >= run) {
            long first = j, k = 0;
            for (long i = 0; i < per && first + i < count; i++) {
                if (same[first + i]) {
                    k = i;
                    break;
                }
            }
            result = (first + k) * step;
            break;
        }
        if (j + run < ok_count)
            run_hits += ok[j + run] - ok[j];
    }
done:
    free(same);
    free(ok);
    return result;
}

/* Where a loop of the render really ends, when the driver waits silently each time round:
 * the start of the first stretch of 1 s or more after `start` in which the read position
 * stands still, silent from 1 s in, at the position the first pass had at the loop's start
 * and left at once. 0 when there is none.
 *
 * M0460 song 6 (the boss battle's "opportunity" music) jumps back to its loop point every
 * 13.25 s and stands there for 3.5 s, where the first pass went straight on; the
 * GameCube's sequence loops without the gap, so the recording paused and started over.
 * The envelope's loop took two passes, gaps and all. A rest written in the music (M0376
 * song 0's 2 s at its loop) waits on the first pass too, and is kept. */
static long loop_wait(const DcRender *r, long start, int quiet) {
    const DcEvent *ev = r->events;
    size_t count = r->event_count, left_count = 0;
    long result = 0;
    /* The positions the first pass held at the loop's start and left at once. */
    uint32_t *left = malloc(sizeof(uint32_t) * (count > 0 ? count : 1));
    if (left == NULL)
        return 0;
    for (size_t j = 0; j + 1 < count; j++)
        if (labs(ev[j].at - start) <= RATE / 4 && ev[j + 1].at - ev[j].at < RATE / 2)
            left[left_count++] = ev[j].position;
    for (size_t i = 0; i + 1 < count && result == 0; i++) {
        long a = ev[i].at, b = ev[i + 1].at;
        int held = 0;
        if (a <= start || b - a < RATE)
            continue;
        for (size_t j = 0; j < left_count && !held; j++)
            held = left[j] == ev[i].position;
        if (!held)
            continue;
        /* the log notes the next pass a block late: its first note sounds just before b */
        long from = a + RATE, to = b - RATE / 4;
        if (to > r->frames)
            to = r->frames;
        if (from >= to)
            continue;
        int loud = 0;
        for (long k = from; k < to && !loud; k++)
            loud = peak(r->pcm, k) > quiet;
        if (!loud)
            result = a;
    }
    free(left);
    return result;
}

/* How much of the 10 s after frame `a` the driver reads as it does the 10 s after `b`: 0 to
 * 1, by the read position (within 14 log steps), or -1 when the render is too short. */
static double same_reading(const DcRender *r, long a, long b) {
    const int step = 64;
    int hits = 0, count = 0;
    if (r->event_count == 0 || b + 10 * RATE + 16 * step > r->frames)
        return -1.0;
    for (long u = 16 * step; u < 10 * RATE; u += BIN) {
        uint32_t here = position_at(r, a + u);
        int same = 0;
        for (int slack = -14 * step; slack <= 14 * step && !same; slack += step)
            same = position_at(r, b + u + slack) == here;
        hits += same;
        count++;
    }
    return (double)hits / count;
}

/* The loop by the driver alone: it ends at the first jump back (the pass count's first
 * step) and starts at the first place the driver read what it reads after the jump. One
 * pass is enough, where find_loop needs two in the render. 0 when there is none. */
static int loop_from_driver(const DcRender *r, long *start, long *end) {
    if (r->loop_mark_count == 0)
        return 0;
    long jump = r->loop_marks[0];
    size_t landed = 0;
    while (landed < r->event_count && r->events[landed].at < jump)
        landed++;
    /* The position logged at the jump itself can be the tracks' in another order (M0465),
     * so the few after it are looked for too. */
    for (size_t k = landed; k < landed + 4 && k < r->event_count; k++) {
        long after = r->events[k].at - jump;
        for (size_t i = 0; i < landed && r->events[i].at + 5L * RATE <= jump; i++) {
            long at = r->events[i].at - after;
            if (at >= 0 && r->events[i].position == r->events[k].position && same_reading(r, at, jump) >= 0.95) {
                *start = at;
                *end = jump;
                return 1;
            }
        }
    }
    return 0;
}

/* ---- Classifying ------------------------------------------------------------------------ */

DcCut dc_cut(const DcRender *r, int driver_loop) {
    DcCut cut = {0};
    size_t began = r->event_count;
    long stopped = -1;
    for (size_t i = 0; i < r->event_count; i++) {
        if (r->events[i].playing) {
            began = i;
            break;
        }
    }
    for (size_t i = began; i < r->event_count; i++) {
        if (r->events[i].playing == 0) {
            stopped = r->events[i].at;
            break;
        }
    }
    if (stopped >= 0) {
        long frames = last_sound(r, stopped, 8) + TAIL;
        cut.frames = frames < r->frames ? frames : r->frames;
        cut.end_frames = stopped;
    } else if (r->event_count > 0 && r->frames - r->events[r->event_count - 1].at >= PARK) {
        /* the read position stood still: a phrase followed by a rest the game never waits out */
        long end = r->events[r->event_count - 1].at;
        long frames = last_sound(r, end, 8) + TAIL;
        cut.frames = frames < r->frames ? frames : r->frames;
        cut.end_frames = end;
        cut.held = 1;
    } else {
        long start = 0, length = 0;
        int found = find_loop(r, &start, &length);
        cut.loops = 1;
        if (!found && driver_loop && r->loop_mark_count == 2 && r->loop_marks[1] > r->loop_marks[0] &&
            r->loop_marks[0] >= r->loop_marks[1] - r->loop_marks[0]) {
            /* A song played at another tempo (--tempo) lands its notes a few milliseconds
             * off the samples' grid, differently each pass, so the passes' samples match
             * too loosely for find_loop (m0372_0 at 734 ms: 0.485 against 0.638 as
             * written). The driver's pass count gives the length: the time between its
             * first two jumps back (97.003 s; the first pass's own length, which the
             * player repeats). The first jump ends the first pass, so the loop starts one
             * length before it, unless the read position says otherwise. */
            length = r->loop_marks[1] - r->loop_marks[0];
            start = r->loop_marks[0] - length;
            found = 1;
        }
        if (found) {
            /* the envelope finds the length well; the driver's own read position says where
             * the repeat begins */
            long settled = loop_start_from_log(r, length);
            if (settled >= 0 && settled > start)
                start = settled;
            long end = loop_wait(r, start, 64);
            if (end == 0) {
                end = start + length;
                /* The envelope can take half a song for its loop when two passes don't fit the
                 * render (M0315: 85.3 s of a 181.3 s loop); the driver's reading tells. */
                double same = same_reading(r, start, end);
                if (same >= 0.0 && same < 0.9)
                    loop_from_driver(r, &start, &end);
            }
            cut.frames = cut.end_frames = end;
            cut.loop_start = start;
            cut.loop_found = 1;
        } else if (loop_from_driver(r, &cut.loop_start, &cut.frames)) {
            cut.end_frames = cut.frames;
            cut.loop_found = 1;
        } else {
            cut.frames = cut.end_frames = r->frames;
        }
    }
    return cut;
}
