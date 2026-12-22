/*
 * The display's refresh clock (docs/display-sync.md): when the refreshes of the display the
 * game's window is on happen, for display sync (src/host/vi.c), which ticks the game on them.
 *
 * Each platform's own record of its refreshes feeds one estimator on a thread of its own:
 * Android's Choreographer (the vsync time of each frame callback), macOS's CVDisplayLink (the
 * output time of each callback) and Windows's DWM (the last vertical blank after each DwmFlush).
 * The estimator numbers the refreshes (a callback that missed one counts two), fits a line
 * through the last RING of them, and so gives the refresh period to a few parts per million and
 * a refresh time to a few microseconds, both on SDL's clock (SDL_GetTicksNS). Elsewhere (Linux,
 * the Vita) there is no record of the refreshes, and display sync stays off: a display's stated
 * rate is no measure (a 59.94 Hz TV says 60), and ticking at a wrong one would make the very
 * judder it is meant to remove.
 */

#include "platform.h"

#include <aurora/aurora.h>

#include <SDL3/SDL_atomic.h>
#include <SDL3/SDL_thread.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_video.h>

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::display"

/* Refreshes the fit looks back over, and how many it needs before it is trusted. */
#define RING 256
#define TRUSTED 96
/* Refreshes timed before the first guess of the period (their median interval). */
#define FIRST 17

static SDL_SpinLock lock;
static Uint64 ring_t[RING];       /* refresh times, SDL ns */
static long long ring_n[RING];    /* their numbers */
static unsigned int ring_count;   /* refreshes in the ring */
static unsigned int ring_next;    /* where the next one goes */
static unsigned int ring_single;  /* of the ring's steps, ones of a single refresh */
static unsigned char ring_step[RING];
static double guess_ns;           /* the period the refreshes are numbered by; 0 until guessed */
static Uint64 first_t[FIRST];
static unsigned int first_count;
static Uint32 misfits;           /* of the last 32 refreshes, those off the numbering by over a quarter (bits) */
static unsigned int since_fit;
/* The fit: the period, a refresh time on the line, and when the last refresh was seen. */
static double fit_period;
static Uint64 fit_vsync;
static Uint64 fit_seen;
static int fit_valid;
static double fit_rms;            /* the refreshes' RMS distance from the line, ns */
static unsigned int restarts;
/* For the trace (skies_display_clock_stats), since it last read them: the refreshes seen by
 * their step, those off the numbering, repeats, the shortest and longest single step, and the
 * first and last pair of SDL's clock and the source's read together (how fast the two run). */
static unsigned int stat_steps[4], stat_misfits, stat_repeats;
static Uint64 stat_single_min, stat_single_max;
static Uint64 pair_sdl[2], pair_source[2];
static int pair_count;
/* Android 13 on: how long after each refresh a frame must be queued to be shown at the soonest
 * (Choreographer's earliest frame timeline's deadline) and when that is shown, ns after the
 * refresh; 0 where the platform does not say. */
static double deadline_after_ns, present_after_ns;

static void reset_locked(int keep_guess) {
    ring_count = ring_next = ring_single = 0;
    first_count = 0;
    misfits = 0;
    since_fit = 0;
    fit_valid = 0;
    if (!keep_guess) {
        guess_ns = 0.0;
    }
}

static int compare_u64(const void *a, const void *b) {
    Uint64 x = *(const Uint64 *)a, y = *(const Uint64 *)b;
    return x < y ? -1 : x > y;
}

/* Least squares through the ring: t = a + period * n. */
static void fit_locked(void) {
    unsigned int oldest = (ring_next + RING - ring_count) % RING;
    long long n0 = ring_n[oldest];
    Uint64 t0 = ring_t[oldest];
    double sn = 0, st = 0, snn = 0, snt = 0, count = ring_count;
    double period, a;
    for (unsigned int i = 0; i < ring_count; ++i) {
        unsigned int k = (oldest + i) % RING;
        double n = (double)(ring_n[k] - n0);
        double t = (double)(ring_t[k] - t0);
        sn += n;
        st += t;
        snn += n * n;
        snt += n * t;
    }
    if (count * snn - sn * sn <= 0.0) {
        return;
    }
    period = (count * snt - sn * st) / (count * snn - sn * sn);
    a = (st - period * sn) / count;
    if (!(period > guess_ns * 0.9 && period < guess_ns * 1.1)) {
        return;
    }
    /* The refreshes must sit on the line: on the Mac's ProMotion display the CVDisplayLink now
     * and then reports refreshes 2 ms off the grid (single steps of 6.2 to 9.2 ms against
     * 8.33), and a fit through them came out at 120.38 Hz. Trusted only when the RMS distance
     * from the line is under 2% of a refresh (the Mac's clean refreshes are within 0.1%, the
     * Odin 3's Choreographer within 1%). */
    {
        double sum = 0.0;
        for (unsigned int i = 0; i < ring_count; ++i) {
            unsigned int k = (oldest + i) % RING;
            double r = (double)(ring_t[k] - t0) - (a + period * (double)(ring_n[k] - n0));
            sum += r * r;
        }
        fit_rms = sqrt(sum / count);
    }
    guess_ns = period;
    fit_period = period;
    /* The newest refresh as the line has it. */
    {
        unsigned int newest = (ring_next + RING - 1) % RING;
        double n = (double)(ring_n[newest] - n0);
        fit_vsync = t0 + (Uint64)llround(a + period * n);
        fit_seen = ring_t[newest];
    }
    fit_valid = ring_count >= TRUSTED && fit_rms < 0.02 * period;
}

/* A refresh at `t` (SDL ns), from the platform's thread. */
static void refresh_seen(Uint64 t) {
    SDL_LockSpinlock(&lock);
    if (guess_ns == 0.0) {
        if (first_count > 0 && t <= first_t[first_count - 1]) {
            SDL_UnlockSpinlock(&lock);
            return;
        }
        first_t[first_count++] = t;
        if (first_count == FIRST) {
            Uint64 steps[FIRST - 1];
            for (unsigned int i = 0; i + 1 < FIRST; ++i) {
                steps[i] = first_t[i + 1] - first_t[i];
            }
            qsort(steps, FIRST - 1, sizeof steps[0], compare_u64);
            guess_ns = (double)steps[(FIRST - 1) / 2];
            if (guess_ns < 2.0e6 || guess_ns > 50.0e6) {
                guess_ns = 0.0; /* not a display's refresh: start again */
            } else {
                ring_t[0] = t;
                ring_n[0] = 0;
                ring_step[0] = 1;
                ring_count = 1;
                ring_next = 1;
            }
            first_count = 0;
        }
        SDL_UnlockSpinlock(&lock);
        return;
    }
    {
        unsigned int last = (ring_next + RING - 1) % RING;
        double steps = (double)(long long)(t - ring_t[last]) / guess_ns;
        long long step = llround(steps);
        if (step <= 0) {
            stat_repeats++;
            SDL_UnlockSpinlock(&lock); /* the same refresh again (DwmFlush), or out of order */
            return;
        }
        if (fabs(steps - (double)step) > 0.15) {
            /* Off the numbering (over 15% of a refresh from it): a glitch now and then, a new
             * rate when a quarter of the last 32 are (a doubled rate is off every other refresh). */
            unsigned int count = 0;
            stat_misfits++;
            misfits = misfits << 1 | 1u;
            for (Uint32 bits = misfits; bits != 0; bits &= bits - 1) {
                count++;
            }
            if (count >= 8) {
                restarts++;
                reset_locked(0);
            }
            SDL_UnlockSpinlock(&lock);
            return;
        }
        misfits <<= 1;
        stat_steps[step < 3 ? step : 3]++;
        if (step == 1) {
            Uint64 interval = t - ring_t[last];
            stat_single_min = stat_single_min == 0 || interval < stat_single_min ? interval : stat_single_min;
            stat_single_max = interval > stat_single_max ? interval : stat_single_max;
        }
        if (ring_count == RING) {
            ring_single -= ring_step[ring_next] == 1;
        } else {
            ring_count++;
        }
        ring_t[ring_next] = t;
        ring_n[ring_next] = ring_n[last] + step;
        ring_step[ring_next] = step > 255 ? 255 : (unsigned char)step;
        ring_single += step == 1;
        ring_next = (ring_next + 1) % RING;
        /* A display that halves its rate (Android moving a 120 Hz panel to 60) still fits the
         * numbering, every refresh a step of two: start again when single steps grow rare. */
        if (ring_count >= 64 && ring_single * 4 < ring_count) {
            restarts++;
            reset_locked(0);
            SDL_UnlockSpinlock(&lock);
            return;
        }
        if (++since_fit >= 16 || (!fit_valid && ring_count >= TRUSTED)) {
            since_fit = 0;
            fit_locked();
        }
    }
    SDL_UnlockSpinlock(&lock);
}

/* SDL's clock and the source's, read together (for the trace: how fast one runs against the
 * other), from the platform's thread. */
static void clock_pair(Uint64 sdl, Uint64 source) {
    SDL_LockSpinlock(&lock);
    if (pair_count == 0) {
        pair_sdl[0] = sdl;
        pair_source[0] = source;
    }
    pair_sdl[1] = sdl;
    pair_source[1] = source;
    pair_count++;
    SDL_UnlockSpinlock(&lock);
}

static SDL_AtomicInt running;

/* --------------------------------------------------------------------------- */
#if defined(__ANDROID__)
/* Android: Choreographer callbacks on a looper thread of their own (libandroid, looked up by
 * name as frame_rate.c's rate request is: AChoreographer_postFrameCallback64 is API 29). */
#include <dlfcn.h>
#include <time.h>

typedef struct AChoreographer AChoreographer;
typedef struct ALooper ALooper;
typedef void (*FrameCallback64)(int64_t frame_time_ns, void *data);
typedef void (*FrameCallback)(long frame_time_ns, void *data);
typedef struct AChoreographerFrameCallbackData AChoreographerFrameCallbackData;
typedef void (*VsyncCallback)(const AChoreographerFrameCallbackData *data, void *user);

static AChoreographer *(*choreographer_get)(void);
static void (*choreographer_post64)(AChoreographer *, FrameCallback64, void *);
static void (*choreographer_post)(AChoreographer *, FrameCallback, void *);
static ALooper *(*looper_prepare)(int);
static int (*looper_poll)(int, int *, int *, void **);
static AChoreographer *choreographer;
/* API 33: the vsync callback, with the frame timelines' deadlines. */
static int (*choreographer_post_vsync)(AChoreographer *, VsyncCallback, void *);
static int64_t (*data_frame_time)(const AChoreographerFrameCallbackData *);
static int64_t (*data_deadline)(const AChoreographerFrameCallbackData *, size_t);
static int64_t (*data_present)(const AChoreographerFrameCallbackData *, size_t);

static Uint64 monotonic_ns(void) {
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (Uint64)now.tv_sec * 1000000000ull + (Uint64)now.tv_nsec;
}

static void frame_seen(int64_t frame_time_ns);

static void on_frame64(int64_t frame_time_ns, void *data) {
    (void)data;
    frame_seen(frame_time_ns);
}

static void on_frame(long frame_time_ns, void *data) {
    (void)data;
    frame_seen((int64_t)frame_time_ns);
}

/* The earliest timeline's deadline and present, after the refresh, smoothed (an eighth a
 * refresh: SurfaceFlinger moves them only with its own phase offsets). */
static void on_vsync(const AChoreographerFrameCallbackData *data, void *user) {
    int64_t frame_time = data_frame_time(data);
    double deadline = (double)(data_deadline(data, 0) - frame_time);
    double present = (double)(data_present(data, 0) - frame_time);
    (void)user;
    SDL_LockSpinlock(&lock);
    deadline_after_ns = deadline_after_ns == 0.0 ? deadline : deadline_after_ns + (deadline - deadline_after_ns) / 8.0;
    present_after_ns = present_after_ns == 0.0 ? present : present_after_ns + (present - present_after_ns) / 8.0;
    SDL_UnlockSpinlock(&lock);
    frame_seen(frame_time);
}

static void post_frame(void) {
    if (choreographer_post_vsync != NULL) {
        choreographer_post_vsync(choreographer, on_vsync, NULL);
    } else if (choreographer_post64 != NULL) {
        choreographer_post64(choreographer, on_frame64, NULL);
    } else {
        choreographer_post(choreographer, on_frame, NULL);
    }
}

static void frame_seen(int64_t frame_time_ns) {
    /* Choreographer's times are CLOCK_MONOTONIC: moved onto SDL's clock by the two read together. */
    Uint64 sdl = SDL_GetTicksNS();
    Uint64 mono = monotonic_ns();
    clock_pair(sdl, mono);
    refresh_seen((Uint64)((int64_t)sdl - ((int64_t)mono - frame_time_ns)));
    if (SDL_GetAtomicInt(&running)) {
        post_frame();
    }
}

static int SDLCALL source_thread(void *data) {
    int fd, events;
    void *out;
    (void)data;
    looper_prepare(0);
    choreographer = choreographer_get();
    if (choreographer == NULL) {
        skies_log(SKIES_LOG_WARNING, MODULE, "no Choreographer: display sync is off");
        return 0;
    }
    post_frame();
    while (SDL_GetAtomicInt(&running)) {
        looper_poll(1000, &fd, &events, &out);
    }
    return 0;
}

static int source_start(void) {
    void *android = dlopen("libandroid.so", RTLD_NOW);
    if (android == NULL) {
        return 0;
    }
    choreographer_get = (AChoreographer * (*)(void)) dlsym(android, "AChoreographer_getInstance");
    choreographer_post64 =
        (void (*)(AChoreographer *, FrameCallback64, void *))dlsym(android, "AChoreographer_postFrameCallback64");
    choreographer_post = (void (*)(AChoreographer *, FrameCallback, void *))dlsym(android, "AChoreographer_postFrameCallback");
    looper_prepare = (ALooper * (*)(int)) dlsym(android, "ALooper_prepare");
    looper_poll = (int (*)(int, int *, int *, void **))dlsym(android, "ALooper_pollOnce");
    choreographer_post_vsync =
        (int (*)(AChoreographer *, VsyncCallback, void *))dlsym(android, "AChoreographer_postVsyncCallback");
    data_frame_time = (int64_t(*)(const AChoreographerFrameCallbackData *))dlsym(
        android, "AChoreographerFrameCallbackData_getFrameTimeNanos");
    data_deadline = (int64_t(*)(const AChoreographerFrameCallbackData *, size_t))dlsym(
        android, "AChoreographerFrameCallbackData_getFrameTimelineDeadlineNanos");
    data_present = (int64_t(*)(const AChoreographerFrameCallbackData *, size_t))dlsym(
        android, "AChoreographerFrameCallbackData_getFrameTimelineExpectedPresentationTimeNanos");
    if (data_frame_time == NULL || data_deadline == NULL || data_present == NULL) {
        choreographer_post_vsync = NULL;
    }
    if (choreographer_get == NULL || (choreographer_post64 == NULL && choreographer_post == NULL) ||
        looper_prepare == NULL || looper_poll == NULL) {
        return 0;
    }
    SDL_SetAtomicInt(&running, 1);
    if (SDL_CreateThread(source_thread, "refresh clock", NULL) == NULL) {
        SDL_SetAtomicInt(&running, 0);
        return 0;
    }
    return 1;
}

static void source_follow_window(void) {}

#define SOURCE_NAME "Choreographer"

/* --------------------------------------------------------------------------- */
#elif defined(__APPLE__) && !defined(SKIES_NO_DISPLAY_LINK)
/* macOS: a CVDisplayLink on the window's display (deprecated in macOS 15 for CAMetalDisplayLink,
 * which needs Objective-C and a layer; the C one still runs). */
#include <TargetConditionals.h>
#if TARGET_OS_OSX
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
#include <CoreGraphics/CoreGraphics.h>
#include <CoreVideo/CoreVideo.h>
#include <mach/mach_time.h>

static CVDisplayLinkRef display_link;
static CGDirectDisplayID link_display;
static mach_timebase_info_data_t timebase;

static Uint64 host_ns(uint64_t host) {
    return host / timebase.denom * timebase.numer + host % timebase.denom * timebase.numer / timebase.denom;
}

static CVReturn link_output(CVDisplayLinkRef link, const CVTimeStamp *now, const CVTimeStamp *output,
                            CVOptionFlags flags_in, CVOptionFlags *flags_out, void *data) {
    (void)link;
    (void)now;
    (void)flags_in;
    (void)flags_out;
    (void)data;
    if ((output->flags & kCVTimeStampHostTimeValid) != 0) {
        Uint64 sdl = SDL_GetTicksNS();
        Uint64 mach = host_ns(mach_absolute_time());
        clock_pair(sdl, mach);
        refresh_seen((Uint64)((int64_t)sdl - ((int64_t)mach - (int64_t)host_ns(output->hostTime))));
    }
    return kCVReturnSuccess;
}

/* The display under the middle of the game's window (SDL's coordinates are CoreGraphics's). */
static CGDirectDisplayID window_display(void) {
    SDL_Window *window = aurora_get_window();
    int x = 0, y = 0, w = 0, h = 0;
    CGDirectDisplayID display = CGMainDisplayID();
    uint32_t count = 0;
    if (window != NULL && SDL_GetWindowPosition(window, &x, &y) && SDL_GetWindowSize(window, &w, &h)) {
        CGDirectDisplayID found;
        if (CGGetDisplaysWithPoint(CGPointMake(x + w / 2.0, y + h / 2.0), 1, &found, &count) == kCGErrorSuccess &&
            count == 1) {
            display = found;
        }
    }
    return display;
}

static int source_start(void) {
    mach_timebase_info(&timebase);
    link_display = window_display();
    if (CVDisplayLinkCreateWithCGDisplay(link_display, &display_link) != kCVReturnSuccess ||
        CVDisplayLinkSetOutputCallback(display_link, link_output, NULL) != kCVReturnSuccess ||
        CVDisplayLinkStart(display_link) != kCVReturnSuccess) {
        return 0;
    }
    SDL_SetAtomicInt(&running, 1);
    return 1;
}

/* The window moved to another display: the link follows it, and the estimator starts again. */
static void source_follow_window(void) {
    CGDirectDisplayID display = window_display();
    if (display_link == NULL || display == link_display) {
        return;
    }
    link_display = display;
    CVDisplayLinkStop(display_link);
    SDL_LockSpinlock(&lock);
    reset_locked(0);
    SDL_UnlockSpinlock(&lock);
    CVDisplayLinkSetCurrentCGDisplay(display_link, display);
    CVDisplayLinkStart(display_link);
    skies_log(SKIES_LOG_INFO, MODULE, "the window moved to display %u: timing its refreshes again", (unsigned)display);
}

#pragma clang diagnostic pop
#define SOURCE_NAME "CVDisplayLink"
#else
static int source_start(void) { return 0; }
static void source_follow_window(void) {}
#define SOURCE_NAME "none"
#endif

/* --------------------------------------------------------------------------- */
#elif defined(_WIN32)
/* Windows: the DWM's last vertical blank, read after each composition (DwmFlush). The DWM
 * composes for the primary display's refresh (DwmGetCompositionTimingInfo takes no window from
 * Windows 8.1 on), so vi.c's check against the window's display's stated rate keeps sync off on
 * another display at another rate. */
#include <windows.h>
#include <dwmapi.h>

static LARGE_INTEGER qpc_rate;

static Uint64 qpc_ns(LONGLONG qpc) {
    Uint64 ticks = (Uint64)qpc, rate = (Uint64)qpc_rate.QuadPart;
    return ticks / rate * 1000000000ull + ticks % rate * 1000000000ull / rate;
}

static int SDLCALL source_thread(void *data) {
    unsigned int quick = 0;
    (void)data;
    while (SDL_GetAtomicInt(&running)) {
        DWM_TIMING_INFO info;
        LARGE_INTEGER now;
        Uint64 sdl;
        Uint64 start = SDL_GetTicksNS();
        if (FAILED(DwmFlush())) {
            SDL_Delay(250); /* no composition (exclusive full screen): try again later */
            continue;
        }
        /* DwmFlush can return at once when nothing composes: don't spin on it. */
        if (SDL_GetTicksNS() - start < 1000000ull) {
            if (++quick >= 4) {
                SDL_Delay(2);
            }
        } else {
            quick = 0;
        }
        memset(&info, 0, sizeof info);
        info.cbSize = sizeof info;
        if (FAILED(DwmGetCompositionTimingInfo(NULL, &info)) || info.qpcVBlank == 0) {
            continue;
        }
        sdl = SDL_GetTicksNS();
        QueryPerformanceCounter(&now);
        clock_pair(sdl, qpc_ns(now.QuadPart));
        refresh_seen((Uint64)((int64_t)sdl - ((int64_t)qpc_ns(now.QuadPart) - (int64_t)qpc_ns((LONGLONG)info.qpcVBlank))));
    }
    return 0;
}

static int source_start(void) {
    QueryPerformanceFrequency(&qpc_rate);
    SDL_SetAtomicInt(&running, 1);
    if (SDL_CreateThread(source_thread, "refresh clock", NULL) == NULL) {
        SDL_SetAtomicInt(&running, 0);
        return 0;
    }
    return 1;
}

static void source_follow_window(void) {}

#define SOURCE_NAME "DWM"

/* --------------------------------------------------------------------------- */
#else
static int source_start(void) {
    (void)refresh_seen; /* no source feeds it here */
    (void)clock_pair;
    (void)running;
    return 0;
}
static void source_follow_window(void) {}
#define SOURCE_NAME "none"
#endif

static int started;

/*
 * skies_display_clock_start (port; display sync, docs/display-sync.md).
 * Game: none.
 * In: none. Reads the game's window (macOS: the display under it).
 * Out: 1 when the platform has a record of its refreshes and it started, else 0.
 * Side effects: starts the platform's source (a Choreographer looper thread on Android, a
 *   CVDisplayLink on macOS, a DwmFlush thread on Windows), which times every refresh from then
 *   on; logs which, or that there is none.
 * Confirmed: not yet run on a device.
 */
int skies_display_clock_start(void) {
    if (started) {
        return started > 0;
    }
    started = source_start() ? 1 : -1;
    if (started > 0) {
        skies_log(SKIES_LOG_INFO, MODULE, "timing the display's refreshes (%s)", SOURCE_NAME);
    } else {
        skies_log(SKIES_LOG_INFO, MODULE, "no record of the display's refreshes here: display sync is off");
    }
    return started > 0;
}

/*
 * skies_display_clock (port; display sync).
 * Game: none.
 * In: period_ns, vsync_ns: where to put the refresh period and a refresh time (SDL ns).
 * Out: 1 when the fit is trusted (at least TRUSTED refreshes on one numbering, the last seen in
 *   the last half second), else 0 and nothing written.
 * Side effects: on macOS, once a second, moves the display link to the window's display when
 *   it has moved (the fit then starts again).
 * Confirmed: not yet run on a device.
 */
int skies_display_clock(double *period_ns, unsigned long long *vsync_ns) {
    static Uint64 followed;
    static int was_valid;
    static double lapse_age_ms;
    static unsigned int lapse_count;
    Uint64 now = SDL_GetTicksNS();
    int valid;
    if (started <= 0) {
        return 0;
    }
    if (now - followed > 1000000000ull) {
        followed = now;
        source_follow_window();
    }
    SDL_LockSpinlock(&lock);
    /* Signed: a CVDisplayLink's output time is a refresh still to come, after now. */
    valid = fit_valid && (Sint64)(now - fit_seen) < 500000000ll;
    if (valid) {
        *period_ns = fit_period;
        *vsync_ns = fit_vsync;
    } else if (was_valid) {
        /* Why the clock lapsed, for the log: a stale fit (no refresh seen lately) or a fit
         * that started again and has not yet seen TRUSTED refreshes. */
        lapse_age_ms = fit_valid ? (double)(Sint64)(now - fit_seen) / 1e6 : -1.0;
        lapse_count = ring_count;
    }
    SDL_UnlockSpinlock(&lock);
    if (!valid && was_valid) {
        if (lapse_age_ms >= 0.0) {
            skies_log(SKIES_LOG_INFO, MODULE, "no refresh timed for %.0f ms: the refresh clock is not trusted now",
                      lapse_age_ms);
        } else {
            skies_log(SKIES_LOG_INFO, MODULE, "the refresh clock started again (%u restarts): %u of %d refreshes timed",
                      restarts, lapse_count, TRUSTED);
        }
    }
    was_valid = valid;
    return valid;
}

/*
 * skies_display_clock_deadline (port; display sync).
 * Game: none.
 * In: deadline_ns, present_ns: where to put how long after a refresh a frame must be queued to
 *   be shown at the soonest, and when that is (ns after the refresh).
 * Out: 1 where the platform says (Choreographer's frame timelines, Android 13 on), else 0.
 * Side effects: none.
 * Confirmed: Odin 3 runs 2026-12-21 (docs/display-sync.md, "Where a picture is shown").
 */
int skies_display_clock_deadline(double *deadline_ns, double *present_ns) {
    int known;
    SDL_LockSpinlock(&lock);
    known = deadline_after_ns != 0.0;
    *deadline_ns = deadline_after_ns;
    *present_ns = present_after_ns;
    SDL_UnlockSpinlock(&lock);
    return known;
}

/* How often the estimator has started again (a new rate, a moved window), for the trace. */
unsigned int skies_display_clock_restarts(void) { return restarts; }

/* For the trace: what the refreshes looked like since the last call (steps of one, two and
 * more refreshes, those off the numbering, repeats, the shortest and longest single step in
 * ms) and how fast SDL's clock ran against the source's (ppm); then starts counting again. */
void skies_display_clock_stats(char *text, size_t size) {
    double ppm = 0.0;
    SDL_LockSpinlock(&lock);
    if (pair_count >= 2 && pair_source[1] > pair_source[0]) {
        ppm = ((double)(Sint64)(pair_sdl[1] - pair_sdl[0]) - (double)(Sint64)(pair_source[1] - pair_source[0])) /
              (double)(pair_source[1] - pair_source[0]) * 1e6;
    }
    SDL_snprintf(text, size,
                 "refreshes by step 1/2/3+: %u/%u/%u, %u off the numbering, %u repeats; a single step %.3f to %.3f "
                 "ms; the fit's RMS %.1f us; SDL's clock %+.1f ppm against the source's",
                 stat_steps[1], stat_steps[2], stat_steps[3], stat_misfits, stat_repeats, (double)stat_single_min / 1e6,
                 (double)stat_single_max / 1e6, fit_rms / 1e3, ppm);
    memset(stat_steps, 0, sizeof stat_steps);
    stat_misfits = stat_repeats = 0;
    stat_single_min = stat_single_max = 0;
    pair_count = 0;
    SDL_UnlockSpinlock(&lock);
}
