/*
 * The VI frame boundary and the retrace interrupt (plan section 5.1).
 *
 * The game owns its loop. frame_pacing_wait copies the frame, pumps the loader until the
 * retrace count has moved on since the frame began, sets the next frame buffer and
 * calls VIWaitForRetrace, which waits for the following retrace; Skies of Arcadia
 * therefore runs at one frame per two fields. Aurora has no retrace, so the port
 * keeps a field clock at the NTSC rate and runs what the retrace interrupt runs on
 * the console (the pre-retrace callback, the frame buffer swap, the post-retrace
 * callback) whenever a field boundary has passed: when the game polls the retrace
 * count, and while VIWaitForRetrace waits. VIWaitForRetrace is also where one host
 * frame ends and the next begins: it presents the frame and handles window events.
 * While the window is minimized or paused it waits instead of dropping frames, and
 * no retraces happen.
 *
 * Under --fast there is no host clock: the next field boundary is "now" whenever the
 * game waits for one (VIWaitForRetrace, or a poll of the retrace count that finds it
 * unchanged and no disc read due before it). Reaching it advances the virtual clock (src/host/os.c) to the
 * boundary, queues the AI buffers that ended by then, and runs the retrace; nothing
 * sleeps. A game spinning on something else (the DVD drive) moves the clock on too
 * (skies_fast_idle); the retraces whose boundaries that passes run at the next VI
 * call, all of them, as the host clock's do. Each
 * frame also waits for aurora to compile the pipelines its draws need, since aurora
 * skips a draw whose pipeline is still compiling and a capture would then depend on
 * the host's speed.
 *
 * With --fps (src/features/graphics/frame_rate.c, docs/fps.md) a
 * tick's frame is drawn but not shown: it ends at the first retrace poll after the
 * game's GXCopyDisp (or at VIWaitForRetrace), and the pictures shown are replays of
 * its GX stream with matrices blended from the tick before, made while the game polls
 * and waits for the retrace: one each 1/n of the tick's two fields, the last, the tick
 * itself, just before VIWaitForRetrace returns. The next tick's frame then opens after
 * the wait instead of before it. The game runs as without the option.
 *
 * With --fps-lead the pictures are ahead of the tick instead: the first as soon as the
 * tick's frame ends (the tick itself, at SKIES_FPS=lead=1), then one each 1/n of the two
 * fields, carried on past the tick at the rate things moved between the last two ticks,
 * the last of them 1/n before the retrace; there is no final picture, since the next tick's
 * first is the next one shown. SKIES_LATENCY=<ticks> logs, every that many ticks, how long
 * after a tick's frame opened (where it reads the pads) a picture first showed something of
 * it and the whole of it, with or without either option.
 *
 * Fast-forward (src/features/fastforward, docs/fast-forward.md) runs the game's ticks
 * faster than the console's (a wait on the sound, which keeps real time, takes fewer of
 * them): the host's field clock (or, under
 * --fast --pace, the pace) runs `speed` times real time, while the AI keeps real time
 * (skies_ai_speed). Every tick still runs and draws; a tick is shown only when a picture
 * is due at the display's rate (present_due), the rest are drawn and not shown.
 */

#include "platform.h"

#include <aurora/aurora.h>
#include <aurora/event.h>
#include <aurora/gfx.h>
#include <dolphin/gx.h>
#include <dolphin/gx/GXAurora.h>
#include <dolphin/os.h>

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_video.h>

#include <stdlib.h>
#include <string.h>

void skies_gx_end(void);   /* src/sdk/gx_draw.c */
void skies_gx_drain(void); /* src/sdk/gx_sync.cpp */

/* NTSC: 60000/1001 fields per second. */
#define FIELD_NS 16683350ull
/* The same field in timer ticks (40.5 MHz x 1001 / 60000), exactly, for --fast. */
#define FIELD_TICKS 675675ull
/* How long a poll of the retrace count sleeps while no field boundary is due, so the
 * game's busy-wait does not spin a core. */
#define POLL_NS 500000ull

typedef void (*RetraceCallback)(u32 retrace_count);

static RetraceCallback pre_retrace;
static RetraceCallback post_retrace;
static u32 retrace_count;
static u32 polled_count;
static void *next_frame_buffer;
static void *current_frame_buffer;
static BOOL frame_open;
static BOOL paused;
static Uint64 next_field;
static u32 frames_presented;
static u32 frame_limit;

/* Fast-forward: game fields per field of real time (1 is the console's), the host field
 * clock's field at that speed, and when a tick was last shown while it ran. */
static unsigned int game_speed = 1;
static Uint64 field_ns = FIELD_NS;
static Uint64 last_shown_ns;
/* --pace: how far the virtual clock was behind real time when last asked (0 when ahead). */
static Uint64 pace_lag_ns;


/* --fps: the tick's frame has ended (frame_open is FALSE) but its port hooks have not
 * run yet; it ended hidden; its replays can still be shown; when it began; pictures
 * shown of it. */
static BOOL frame_drawn;
static BOOL tick_hidden;
static BOOL tick_replays;
static Uint64 tick_start_ns;
static int tick_pictures;
static unsigned int tick_frame; /* the tick's frame number, as --capture counts */

/* SKIES_LATENCY=<ticks>: how long after a tick's frame opens a picture shows it. Each shown
 * picture shows the game at a place in ticks (the tick counted from the frames opened, plus
 * how far the picture is from it: -1 for the tick before, above 0 ahead); a tick is "begun"
 * once a picture shows more than the tick before it and "whole" once a picture shows at
 * least it. Logged every latency_every ticks. Off (0) by default. */
static unsigned int latency_every;
static unsigned int latency_ticks; /* ticks opened */
#define LATENCY_RING 8
static Uint64 latency_open_ns[LATENCY_RING]; /* when tick k's frame opened, by k % LATENCY_RING */
static unsigned int latency_begun;           /* ticks before this one have all been begun ... */
static unsigned int latency_whole;           /* ... and shown whole */
static double latency_begun_sum;
static double latency_whole_sum;
static double latency_whole_max;
static unsigned int latency_count;

/* A tick's frame opened (the game reads the pads at the start of its tick). */
static void latency_tick_open(Uint64 now) {
    static BOOL configured;
    if (!configured) {
        const char *env = getenv("SKIES_LATENCY");
        configured = TRUE;
        latency_every = env != NULL ? (unsigned int)strtoul(env, NULL, 10) : 0;
    }
    if (latency_every == 0) {
        return;
    }
    latency_ticks++;
    latency_open_ns[latency_ticks % LATENCY_RING] = now;
    /* A tick never shown (a slow host dropped it) is passed over, not waited for. */
    if (latency_ticks - latency_begun > LATENCY_RING / 2) {
        latency_begun = latency_ticks - LATENCY_RING / 2;
    }
    if (latency_ticks - latency_whole > LATENCY_RING / 2) {
        latency_whole = latency_ticks - LATENCY_RING / 2;
    }
}

/* A picture was presented showing the game at `offset` ticks from the latest tick opened
 * (0 the tick itself, -1 the tick before, above 0 ahead of it). */
static void latency_shown(float offset) {
    Uint64 now;
    double place;
    if (latency_every == 0 || latency_ticks == 0) {
        return;
    }
    now = SDL_GetTicksNS();
    place = (double)latency_ticks + offset;
    while (latency_begun < latency_ticks && (double)(latency_begun + 1) - 1.0 < place) {
        latency_begun++;
        latency_begun_sum += (double)(now - latency_open_ns[latency_begun % LATENCY_RING]) / 1e6;
    }
    while (latency_whole < latency_ticks && (double)(latency_whole + 1) <= place + 1e-4) {
        double ms;
        latency_whole++;
        ms = (double)(now - latency_open_ns[latency_whole % LATENCY_RING]) / 1e6;
        latency_whole_sum += ms;
        latency_whole_max = ms > latency_whole_max ? ms : latency_whole_max;
        latency_count++;
    }
    if (latency_count >= latency_every) {
        skies_log(SKIES_LOG_INFO, "skies::vi",
                  "latency over %u ticks: a tick's frame opening (its pad read) to the first picture showing "
                  "some of it %.1f ms on average, to the first showing all of it %.1f ms (at most %.1f)",
                  latency_count, latency_begun_sum / latency_count, latency_whole_sum / latency_count,
                  latency_whole_max);
        latency_begun_sum = latency_whole_sum = latency_whole_max = 0.0;
        latency_count = 0;
    }
}

/* Handles the window events aurora has gathered: quitting, minimizing, F11, and photo mode's
 * keys (src/features/photo/photo_mode.cpp). Returns 1 unless the window is minimized. Photo
 * mode's hold calls it each display frame. */
int skies_vi_poll_events(void) {
    const AuroraEvent *event = aurora_update();
    for (; event != NULL && event->type != AURORA_NONE; ++event) {
        switch (event->type) {
        case AURORA_EXIT:
            skies_exit(0);
        case AURORA_PAUSED:
            paused = TRUE;
            break;
        case AURORA_UNPAUSED:
            paused = FALSE;
            break;
        case AURORA_SDL_EVENT:
            /* F11 swaps between a window and borderless full screen. */
            if (event->sdl.type == SDL_EVENT_KEY_DOWN && !event->sdl.key.repeat &&
                event->sdl.key.scancode == SDL_SCANCODE_F11) {
                SDL_Window *window = aurora_get_window();
                SDL_SetWindowFullscreen(window, (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) == 0);
            }
            skies_photo_event(&event->sdl);
            skies_touch_event(&event->sdl);
            break;
        default:
            break;
        }
    }
    return !paused;
}

/* Handles window events. Returns once the window can take a frame. */
static void pump_events(void) {
    for (;;) {
        skies_vi_poll_events();
        if (!paused && aurora_begin_frame()) {
            /* Photo mode asked for (L + R + Y or P): the tick about to run is drawn whole and kept. */
            int photo = skies_photo_frame_opens();
            frame_open = TRUE;
            latency_tick_open(SDL_GetTicksNS());
            if (skies_frame_rate_pictures() != 0 || photo) {
                skies_frame_rate_tick_begin();
                tick_start_ns = SDL_GetTicksNS();
                tick_pictures = 0;
            }
            return;
        }
        SDL_Delay(10);
        next_field = 0; /* no retraces while paused; restart the clock after */
    }
}

/* The retrace interrupt. */
static void retrace_interrupt(void) {
    BOOL level = OSDisableInterrupts();
    retrace_count++;
    if (pre_retrace != NULL) {
        pre_retrace(retrace_count);
    }
    current_frame_buffer = next_frame_buffer;
    if (post_retrace != NULL) {
        post_retrace(retrace_count);
    }
    OSRestoreInterrupts(level);
}

/* Runs the retrace interrupts whose field boundary has passed. After a long stall
 * (a hitch, the debugger) it runs one and restarts the clock rather than a burst. */
static void deliver_retraces(void) {
    Uint64 now = SDL_GetTicksNS();
    if (next_field == 0) {
        next_field = now + field_ns;
        return;
    }
    if (now > next_field + 4 * field_ns) {
        retrace_interrupt();
        next_field = now + field_ns;
        return;
    }
    while (now >= next_field) {
        retrace_interrupt();
        next_field += field_ns;
    }
}

/* --pace: holds the virtual clock near real time inside a frame (below). */
static void pace_hold(const char *where);

/* --fast: the virtual time of the next field boundary. */
static unsigned long long fast_next_field;
/* --fast: the read end a poll of the retrace count last stopped at. */
static long long polled_due = -1;

/* --fast: runs the retraces whose field boundary the virtual clock has passed. */
static void deliver_fast_retraces(void) {
    while (fast_next_field <= skies_fast_time()) {
        fast_next_field += FIELD_TICKS;
        retrace_interrupt();
    }
}

/* --fast: reaches the next field boundary at once. */
static void advance_field(void) {
    skies_fast_advance(fast_next_field - skies_fast_time());
    skies_ai_advance();
    deliver_fast_retraces();
}

/*
 * skies_fast_idle (port; --fast).
 * Game: none. What a game spinning on the disc drive does to the clock: the loaders'
 *   busy-waits (DVDGetCommandBlockStatus, DVDGetDriveStatus) and a poll of the retrace
 *   count with a read due before the next field come here instead of sleeping.
 * In: until, the virtual time of the next read's completion, or -1 for none.
 * Out: none.
 * Side effects: under --pace, first holds the clock near real time (pace_hold). Then moves
 *   the virtual clock on to the next field boundary or to until, whichever is first, and
 *   queues the AI buffers that ended by then (skies_ai_advance); the retraces it passes
 *   run at the next VI call.
 * Confirmed: every --fast run; under --pace, the battle start of Endymion's session 37
 *   (frame 1436: 35 holds, 500.8 ms, pos/seeds/DVD traces byte-identical to the build
 *   without the hold; the development notes).
 */
void skies_fast_idle(long long until) {
    unsigned long long now;
    unsigned long long target = fast_next_field;
    pace_hold("disc wait");
    now = skies_fast_time();
    while (target <= now) { /* boundaries passed while the game spun */
        target += FIELD_TICKS;
    }
    if (until >= 0 && (unsigned long long)until < target) {
        target = (unsigned long long)until;
    }
    if (target > now) {
        /* SKIES_IDLE_TRACE: each move of the --fast clock by a disc wait, as "idle frame N
         * adv <ms> phase <ms past the last delivered field> deliv <in a handler> ra <three
         * return addresses>" (symbolise with atos -l, the slide taken from a known function). */
        static int idle_trace = -1;
        if (idle_trace < 0) {
            idle_trace = getenv("SKIES_IDLE_TRACE") != NULL;
        }
        if (idle_trace) {
            skies_log(SKIES_LOG_INFO, "skies::idle", "idle frame %u adv %.2f ms phase %.2f ms deliv %d ra %p %p %p",
                      frames_presented + 1, (double)(target - now) * FIELD_NS / FIELD_TICKS / 1e6,
                      (double)(now - (fast_next_field - FIELD_TICKS)) * FIELD_NS / FIELD_TICKS / 1e6,
                      skies_interrupt_delivering(), __builtin_return_address(0), __builtin_return_address(1),
                      __builtin_return_address(2));
        }
        skies_fast_advance(target - now);
        skies_ai_advance();
    }
}

/* --fast: records the frame's remaining commands, then waits until aurora has
 * compiled every pipeline they asked for, so none of the frame's draws is skipped.
 * A wait of a quarter second or more is logged.
 *
 * Game: none (host pacing for --fast).
 * In: the frame's recorded draws; aurora's requestedPipelines.
 * Out: returns once no pipeline a draw asked for is still compiling.
 * Side effects: flushes the GX command stream to aurora.
 * Confirmed: it waits on requestedPipelines, not queuedPipelines. queuedPipelines also
 *   counts aurora's startup warmup of every pipeline in its cache (2,681 configs on
 *   Endymion's Mac by 2026-11-11, 2,542 pipelines across the two render-target layouts),
 *   so the first frame waited for all of them. With Metal's shader cache warm that is
 *   1.1 s; cold (a macOS update, session 32) it was a black window for over a minute:
 *   400 frames took 93.6 s against 21.8 s with this wait, frames identical
 *   (the development notes, "Under --fast, wait only for the pipelines a frame
 *   draws with"). */
static void wait_pipelines(void);

static void settle_pipelines(void) {
    skies_gx_drain();
    wait_pipelines();
}

/* settle_pipelines' wait, once aurora has read the frame. */
static void wait_pipelines(void) {
    Uint64 start;
    Uint64 waited;
    uint32_t requested;

    requested = aurora_get_stats()->requestedPipelines;
    if (requested == 0) {
        return;
    }
    start = SDL_GetTicksNS();
    while (aurora_get_stats()->requestedPipelines != 0) {
        SDL_DelayNS(50000);
    }
    waited = SDL_GetTicksNS() - start;
    if (waited >= 250000000ull) {
        skies_log(SKIES_LOG_INFO, "skies::vi", "frame %u waited %.1f s for %u shader pipelines to compile",
                  frames_presented + 1, (double)waited / 1e9, requested);
    }
}

unsigned int skies_vi_frames(void) { return frames_presented; }

/* --pace: under --fast, presenting waits until real time catches up with the virtual
 * clock, so a person can play a deterministic session (--record-pad). */
static BOOL pace;
static unsigned long long pace_start_ticks;
static Uint64 pace_start_ns;

void skies_pace_enable(void) { pace = TRUE; }

/* --pace-from <frame>: --pace from that frame on, so a --fast run reaches a scene at full
 * speed and is then watched (or --fps tested) in real time. */
static unsigned int pace_from;

void skies_pace_from(unsigned int frame) { pace_from = frame; }

int skies_paced(void) { return pace; }

/* How many fields of virtual time --pace plays per field of real time: 1, or more while
 * the spell skip runs (src/features/fastforward/spell_skip.cpp). */
static unsigned int pace_speed = 1;

/* Fields of virtual time --pace plays per field of real time: the spell skip's speed times
 * the game's (fast-forward, and --quick-doors' doors). */
static unsigned int pace_rate(void) { return pace_speed * game_speed; }

/* Re-anchors --pace at the real time the current virtual instant was due, before its rate
 * changes, so the clock neither jumps nor catches up at the change. */
static void pace_reanchor(void) {
    if (pace && pace_start_ns != 0) {
        unsigned long long now = skies_fast_time();
        pace_start_ns += (now - pace_start_ticks) * FIELD_NS / FIELD_TICKS / pace_rate();
        pace_start_ticks = now;
    }
}

/*
 * skies_pace_speed (port; --fast --pace).
 * Game: none. Lets the spell skip play a spell's frames faster than real time, the sound
 *   with them (it is silenced). --quick-doors used it until 2026-12-16; its doors now run
 *   at a game speed (skies_game_speed), the sound at real time.
 * In: speed, fields of virtual time per field of real time (1 is real time).
 * Out: none.
 * Side effects: re-anchors the pacing at the real time the current virtual instant was
 *   due, so the clock neither jumps nor catches up at the change, and sets the audio
 *   output's playback speed to match (skies_audio_output_speed). The virtual clock, and
 *   so every game tick, is untouched: only how long the host sleeps between them changes.
 * Confirmed: --quick-doors runs (docs/quick-move.md), and the spell skip's.
 */
void skies_pace_speed(unsigned int speed) {
    if (speed == 0) {
        speed = 1;
    }
    if (speed == pace_speed) {
        return;
    }
    pace_reanchor();
    pace_speed = speed;
    last_shown_ns = 0;
    skies_frame_rate_fast_forward(speed > 1 || game_speed > 1); /* --fps: no replays while it runs fast */
    skies_audio_output_speed(speed);
}

/*
 * skies_game_speed (port; fast-forward).
 * Game: none. Runs the game's ticks `speed` times as fast as the console's, the sound at
 *   real time.
 * In: speed, game fields per field of real time (1 is the console's).
 * Out: none.
 * Side effects: on the host's clock, makes each field last 1/speed of a field from the next
 *   one on; under --fast --pace, re-anchors the pacing and holds the virtual clock to speed
 *   times real time (with the spell skip's pace on top); under --fast either way, has the AI
 *   end its buffers on the virtual clock divided by speed (skies_ai_speed), so the sound
 *   keeps real time and the run replays the same paced or not. The virtual clock's fields
 *   and the game's OSGetTime per tick are untouched; the sound frames per tick are 1/speed
 *   of the console's, so a wait on the sound ends on an earlier tick.
 * Confirmed: Mac runs, 2026-11-26 (docs/fast-forward.md).
 */
void skies_game_speed(unsigned int speed) {
    if (speed == 0) {
        speed = 1;
    }
    if (speed == game_speed) {
        return;
    }
    if (skies_fast()) {
        pace_reanchor();
        pace_lag_ns = 0;
        skies_ai_speed(speed);
    } else if (next_field != 0) {
        /* The field under way ends no later than a field at the new speed from now. */
        Uint64 now = SDL_GetTicksNS();
        if (next_field > now + FIELD_NS / speed) {
            next_field = now + FIELD_NS / speed;
        }
    }
    game_speed = speed;
    field_ns = FIELD_NS / speed;
    last_shown_ns = 0;
    skies_frame_rate_fast_forward(speed > 1 || pace_speed > 1);
}

unsigned int skies_game_speed_now(void) { return game_speed; }

/* Fast-forward: whether this tick's frame is shown. While the game runs faster than real
 * time (fast-forward or a door, or --pace held faster by a spell skip: skies_pace_speed),
 * a tick is shown once a picture is due at the rate pictures are shown without it
 * (30 a second, or --fps's rate), less a tenth for the host's jitter; the others are drawn
 * and submitted (their copies and captures happen) but not shown, so the presents never wait
 * on the display. Under --fast without --pace every tick is shown, as at speed 1. */
static BOOL present_due(void) {
    Uint64 now;
    Uint64 interval;
    int pictures;
    if ((game_speed <= 1 && pace_speed <= 1) || (skies_fast() && !skies_paced())) {
        return TRUE;
    }
    pictures = skies_frame_rate_pictures();
    interval = 2 * FIELD_NS / (Uint64)(pictures > 1 ? pictures : 1) * 9 / 10;
    now = SDL_GetTicksNS();
    if (last_shown_ns != 0 && now - last_shown_ns < interval) {
        return FALSE;
    }
    last_shown_ns = now;
    return TRUE;
}

/* SKIES_PACE_TRACE: each time --pace finds the virtual clock more than 100 ms ahead of
 * real time (the game spun the clock on, waiting for the disc, faster than real time)
 * or more than 50 ms behind it (the host stalled), as "pace frame N ahead|behind ms
 * where". The sound card plays what the AI buffers made in virtual time at real
 * time, with about 60 ms queued and at most 250 ms (audio_output.c): running behind
 * by more than the queue, or ahead by more than the queue's room, is a gap in the
 * sound. */
static void pace_trace(const char *where, long long lead_ns) {
    static int traced = -1;
    if (traced < 0) {
        traced = getenv("SKIES_PACE_TRACE") != NULL;
    }
    if (traced && (lead_ns > 100000000ll || lead_ns < -50000000ll)) {
        skies_log(SKIES_LOG_INFO, "skies::vi", "pace frame %u %s %.1f ms %s", frames_presented + 1,
                  lead_ns > 0 ? "ahead" : "behind", (double)(lead_ns > 0 ? lead_ns : -lead_ns) / 1e6, where);
    }
}

unsigned int skies_pace_lag_ms(void) { return pace ? (unsigned int)(pace_lag_ns / 1000000u) : 0; }

/* The host time (SDL_GetTicksNS) --pace waits for before the next tick, or 0 when it
 * need not wait. */
static Uint64 pace_until_at(const char *where) {
    unsigned long long virtual_ns;
    Uint64 real_ns;

    if (!pace) {
        return 0;
    }
    if (pace_start_ns == 0) {
        pace_start_ns = SDL_GetTicksNS();
        pace_start_ticks = skies_fast_time();
        return 0;
    }
    /* The OS timer runs at 40.5 MHz (FIELD_TICKS per FIELD_NS). */
    virtual_ns = (skies_fast_time() - pace_start_ticks) * FIELD_NS / FIELD_TICKS / pace_rate();
    real_ns = SDL_GetTicksNS() - pace_start_ns;
    pace_trace(where, (long long)virtual_ns - (long long)real_ns);
    pace_lag_ns = real_ns > virtual_ns ? real_ns - virtual_ns : 0;
    if (real_ns < virtual_ns) {
        return pace_start_ns + virtual_ns;
    }
    if (real_ns > virtual_ns + 250000000ull) {
        /* Far behind (a load, a stall): catch up rather than run fast afterwards. */
        pace_start_ns = SDL_GetTicksNS() - virtual_ns;
    }
    return 0;
}

static Uint64 pace_until(void) { return pace_until_at("frame end"); }

static void pace_frame(void) {
    Uint64 until = pace_until();
    Uint64 now = SDL_GetTicksNS();
    if (until > now) {
        SDL_DelayNS(until - now);
    }
}

/* How far a frame's virtual clock may run ahead of real time before a wait inside the
 * frame holds it back: two fields, more than an ordinary frame gets ahead before its
 * end, so ordinary frames still wait only at their end (where --fps shows its pictures). */
#define PACE_HOLD_NS (2 * FIELD_NS)

/*
 * pace_hold (port; --fast --pace).
 * Game: none. Keeps the music playing through loads: a scene or battle load that waits on
 *   the disc inside one frame (the battle transition opens and reads four /battle/ files)
 *   used to move the virtual clock on by 0.6 to 0.8 s at host speed (in about 45 ms), then
 *   wait it out at the frame's end. The AI buffers of that time were made at once (all but
 *   the output's 250 ms room dropped) and nothing was made during the wait, so the sound
 *   card ran dry: the battle music stopped about a third of a second into the transition
 *   and came back about as much further into the song. Retail's music runs from the AI
 *   interrupt and plays straight through (Dolphin's DSP dump).
 * In: where, the wait that asks (for SKIES_PACE_TRACE).
 * Out: none.
 * Side effects: under --pace, sleeps until the virtual clock is no more than PACE_HOLD_NS
 *   ahead of real time, before a wait inside the frame moves it on (skies_fast_idle, a poll
 *   of the retrace count). The virtual clock, and so everything the game does, is the
 *   same; only where the host sleeps moves.
 * Confirmed: session 37's first random battle (frame 1436), replayed with the play flags:
 *   without the hold SKIES_PACE_TRACE logged 590.9 ms ahead at the frame's end, and the
 *   output dropped 355 ms and starved 334 ms; with it, no lead over 66 ms after boot, no
 *   drop or starvation in the whole run, and pos, seeds and DVD traces byte-identical
 *   (the development notes).
 */
static void pace_hold(const char *where) {
    Uint64 until = pace_until_at(where);
    Uint64 now;
    if (until <= PACE_HOLD_NS) {
        return;
    }
    until -= PACE_HOLD_NS;
    now = SDL_GetTicksNS();
    if (until > now) {
        SDL_DelayNS(until - now);
    }
}

void skies_vi_start(unsigned int frames) {
    frame_limit = frames;
    fast_next_field = skies_fast_time() + FIELD_TICKS;
    skies_cheats_apply(0);
    pump_events();
}

static FILE *frame_time_file;
static Uint64 frame_time_last_ns;
static unsigned long long frame_time_last_virtual;

/* --trace-frame-time <file>: each presented frame that took the host longer than a
 * field (16.7 ms) to run, or under --fast more than two fields of virtual time, as
 * "frame host_ms virtual_ms" (virtual 0 without --fast): host-side stalls a --fast
 * run's virtual clock hides, and the virtual time a --pace session waits out. */
int skies_trace_frame_time_open(const char *path) {
    frame_time_file = fopen(path, "w");
    if (frame_time_file == NULL) {
        skies_log(SKIES_LOG_ERROR, "skies::vi", "--trace-frame-time: cannot write %s", path);
        return 0;
    }
    return 1;
}

static void trace_frame_time(unsigned int frame) {
    Uint64 now;
    unsigned long long virtual_now;
    if (frame_time_file == NULL) {
        return;
    }
    now = SDL_GetTicksNS();
    virtual_now = skies_fast() ? skies_fast_time() : 0;
    if (frame_time_last_ns != 0 &&
        (now - frame_time_last_ns > 16700000u ||
         (skies_fast() && (virtual_now - frame_time_last_virtual) * FIELD_NS / FIELD_TICKS > 2 * FIELD_NS))) {
        fprintf(frame_time_file, "%u %.1f %.1f\n", frame, (double)(now - frame_time_last_ns) / 1e6,
                skies_fast() ? (double)((virtual_now - frame_time_last_virtual) * FIELD_NS / FIELD_TICKS) / 1e6 : 0.0);
        fflush(frame_time_file);
    }
    frame_time_last_ns = now;
    frame_time_last_virtual = virtual_now;
}

/*
 * Decoder overlap (docs/perf.md, "Decoder overlap"). Aurora reads a frame's arrays and
 * textures in place after the frame's end (SKIES_ARRAY_READ=drain, src/sdk/gx_draw.c). When the
 * game runs faster than real time (--fast, fast-forward) nothing waits for the retrace, so the
 * frame's end hands aurora the frame without waiting (aurora_end_frame_deferred) and the game
 * runs the next frame while aurora reads it. The write barrier (src/host/write_barrier.c)
 * protects the pages the frame handed aurora until it has read them: the next frame's first
 * write there waits for aurora. Aurora finishes the frame at the next frame's end or the first
 * drain before it, and the frame hook (frame_read) then lifts the barrier, waits for
 * --fast's pipelines and writes the frame's --trace-gx line. SKIES_DECODE_OVERLAP=0 ends
 * every frame serially, as before; so does any SKIES_ARRAY_READ but drain. It is on by default
 * on macOS and Linux only; elsewhere SKIES_DECODE_OVERLAP=1 turns it on.
 */
static int overlap = -1;      /* -1 until chosen */
static unsigned int read_frame; /* the frame aurora is reading during this one, 0 for none */
static BOOL frame_deferred;   /* the frame just ended was deferred: its trace line comes later */

static void overlap_wait(void) { GXAuroraWaitPublishedPolling(); }

static int overlap_read(void) { return GXAuroraPublishedRead() != GX_FALSE; }

static int overlap_reader(void) { return GXAuroraOnFifoThread() != GX_FALSE; }

/* Aurora's frame hook, as it finishes a deferred frame (game thread). */
static void frame_read(int phase) {
    if (phase == AURORA_FRAME_DECODED) {
        skies_barrier_lift();
        if (skies_fast()) {
            wait_pipelines();
        }
        return;
    }
    if (read_frame != 0) {
        skies_trace_gx_frame(read_frame);
        read_frame = 0;
    }
}

/* Whether the frame ending now is handed to aurora without waiting for it. */
static BOOL defer_frame(void) {
    if (overlap < 0) {
        const char *setting = getenv("SKIES_DECODE_OVERLAP");
        const char *array_read = getenv("SKIES_ARRAY_READ");
        /* On by default where it has been proven (macOS, and Linux on the Steam Deck); Windows'
         * exception handler and Android are untested, so there it takes SKIES_DECODE_OVERLAP=1. */
#if (defined(__APPLE__) || defined(__linux__)) && !defined(__ANDROID__)
        const int by_default = 1;
#else
        const int by_default = 0;
#endif
        overlap = (setting == NULL || *setting == '\0' ? by_default : strcmp(setting, "0") != 0) &&
                  (array_read == NULL || *array_read == '\0' || strcmp(array_read, "drain") == 0) &&
                  skies_barrier_enable(overlap_wait, overlap_read, overlap_reader);
        if (overlap) {
            aurora_set_frame_hook(frame_read);
        }
        skies_log(SKIES_LOG_INFO, "skies::vi", "decoder overlap %s", overlap ? "on" : "off");
    }
    if (!overlap || tick_hidden || skies_frame_rate_pictures() != 0) {
        return FALSE;
    }
    if (!((skies_fast() && !skies_paced()) || game_speed > 1 || pace_speed > 1)) {
        return FALSE; /* the game waits for the retrace anyway */
    }
    return skies_barrier_can_defer();
}

/*
 * end_tick_frame (port; the end of each game tick's frame).
 * Game: none.
 * In: --fps (skies_frame_rate_pictures), --fast, --pace, SKIES_FPS=fixed=1.
 * Out: none.
 * Side effects: captures the frame and draws the port's overlays over it, then presents
 *   it, or, under --fps, closes the tick's GX stream and ends the frame hidden for its
 *   replays. Under --fast the frame is hidden only while --pace holds the run to real
 *   time or fixed=1 makes every picture anyway.
 * Confirmed: Mac runs 2026-11-15 (docs/fps.md; the fixed=1 scans of
 *   the opening and s35 replayed every tick).
 */
static void end_tick_frame(void) {
    static int probe = -1;
    BOOL defer;
    if (probe < 0) {
        const char *path = getenv("SKIES_OVERLAP_PROBE");
        probe = path != NULL && *path != '\0' && skies_barrier_probe_open(path);
    }
    if (probe) {
        skies_barrier_probe_end_begin();
    }
    skies_gx_end(); /* the frame's last primitive (src/sdk/gx_draw.c) */
    tick_hidden = FALSE;
    if (skies_photo_capturing()) {
        /* Photo mode's tick: kept whenever it can be, for the hold (fn_8023E460). */
        tick_hidden = skies_frame_rate_tick_close();
        tick_frame = frames_presented + 1;
    } else if (skies_frame_rate_pictures() != 0) {
        /* Before settle_pipelines, whose drain is not a heap free. Under --fast, only
         * while --pace holds it to real time (--pace-after-replay's replay runs at full
         * speed, a picture a tick), or when SKIES_FPS=fixed=1 makes every picture anyway
         * (captures and scans of a whole route at full speed). */
        tick_hidden = skies_frame_rate_tick_close() &&
                      (!skies_fast() || skies_paced() || skies_frame_rate_fixed());
        tick_frame = frames_presented + 1;
    }
    defer = defer_frame();
    if (skies_fast() && !defer) {
        settle_pipelines();
    }
    skies_capture_frame(frames_presented + 1);
    if (!tick_hidden) {
        skies_photo_screenshot_point(); /* F12: the frame about to be shown */
    }
    skies_touch_draw();
    skies_dialogue_log_draw();
    skies_cheat_menu_draw();
    skies_live_battle_draw();
    skies_shader_notice_draw();
    skies_fps_counter_draw();
    skies_fast_forward_draw();
    skies_spell_skip_draw();
    skies_photo_draw();
    frame_deferred = defer;
    if (tick_hidden) {
        Uint64 start = SDL_GetTicksNS();
        aurora_end_frame_hidden(); /* pairs the tick's draws with the tick before's */
        skies_frame_rate_hidden_frame(SDL_GetTicksNS() - start);
        skies_barrier_frame_end(0);
    } else if (defer) {
        /* Shown, if due, once aurora has read it (at the next frame's end). */
        aurora_end_frame_deferred(present_due());
        read_frame = frames_presented + 1;
        /* What the frame handed aurora is guarded until aurora has read it. Then the next
         * frame's commands are held from its start; holding hands aurora again what is bound
         * now, so the next frame's guard covers what its draws read without binding it. */
        skies_barrier_frame_end(1);
        skies_gx_hold_frame();
    } else if (!present_due()) {
        aurora_end_frame_present(false); /* fast-forward: drawn, not shown */
        skies_barrier_frame_end(0);
    } else {
        aurora_end_frame();
        latency_shown(0.0f);
        skies_barrier_frame_end(0);
    }
    if (probe) {
        skies_barrier_probe_end_done(frames_presented + 1);
    }
    tick_replays = tick_hidden;
    frame_open = FALSE;
    frame_drawn = TRUE;
}

/* --fps: shows a replay of the tick, its motion placed by `motion` from the tick before
 * (0) to this one (1) and on ahead of it (--fps-lead, above 1), its colours by `looks`
 * (0 to 1). A replay that fails is not shown, and the tick's other replays are dropped.
 * Returns the host time the picture was made (before its present), or 0 when none was shown. */
static Uint64 show_picture(float motion, float looks) {
    BOOL shown;
    Uint64 start = SDL_GetTicksNS();
    Uint64 made;
    if (!skies_frame_rate_frees_unchanged()) {
        tick_replays = FALSE; /* the game reused a block the tick drew from */
        return 0;
    }
    if (!aurora_begin_frame()) {
        tick_replays = FALSE; /* minimized or paused */
        return 0;
    }
    skies_frame_rate_before_picture(tick_pictures - 1, skies_frame_rate_pictures(), motion);
    shown = aurora_replay_draw_at(motion, looks);
    if (shown) {
        skies_capture_picture(tick_frame, tick_pictures); /* frame_<tick>_<k>.png */
        skies_photo_screenshot_point(); /* F12 */
    }
    skies_touch_draw();
    skies_dialogue_log_draw();
    skies_cheat_menu_draw();
    skies_live_battle_draw();
    skies_shader_notice_draw();
    skies_fps_counter_draw();
    skies_fast_forward_draw(); /* the battle toggle's notice: at speed 1 every picture shown is one of these */
    skies_spell_skip_draw();
    skies_photo_draw();
    made = SDL_GetTicksNS();
    aurora_end_frame_present(shown);
    skies_frame_rate_picture(shown, made - start);
    if (!shown) {
        tick_replays = FALSE;
        return 0;
    }
    latency_shown(motion - 1.0f);
    return made;
}

/* --fps: the nominal tick, two fields. */
#define TICK_NS (2 * FIELD_NS)

/* --fps and --fps-lead: an in-between picture for slot k (of the tick's pictures) was made
 * at `made` (0: not shown), after `skipped` slots with none: tells the governor how late it
 * was past its slot (skies_frame_rate_picture_slot). */
static void note_picture_slot(int k, int pictures, Uint64 made, int skipped) {
    Uint64 slot = tick_start_ns + (Uint64)k * TICK_NS / (Uint64)pictures;
    if (made != 0) {
        skies_frame_rate_picture_slot(made > slot ? made - slot : 0, skipped);
    }
}

/* --fps: when the tick's next picture before the last is due (0 when none is). Under
 * --fps-lead, picture k (from 0) of n is due k/n of the tick after its frame opened, and
 * none is kept for the retrace. */
static Uint64 next_picture_ns(void) {
    int pictures = skies_frame_rate_pictures();
    if (skies_frame_rate_lead() >= 0.0f) {
        if (!tick_replays || tick_pictures >= pictures) {
            return 0;
        }
        return tick_start_ns + (Uint64)tick_pictures * TICK_NS / (Uint64)pictures;
    }
    if (!tick_replays || tick_pictures >= pictures - 1) {
        return 0;
    }
    return tick_start_ns + (Uint64)(tick_pictures + 1) * TICK_NS / (Uint64)pictures;
}

/*
 * show_due_lead_picture (port; --fps-lead).
 * Game: none.
 * In: whether this is the retrace (final). Reads the tick's start, its pictures so far,
 *   SKIES_FPS=fixed and skies_frame_rate_slots.
 * Out: nothing.
 * Side effects: shows the picture now due, if one is: lead ticks ahead of where --fps would
 *   show it, that is, the tick (at lead 1) carried on by its slot (picture k of n at k/n,
 *   under skies_frame_rate_slots) or else by the time since its frame opened, at most
 *   (n - 1)/n of a tick; the colours where --fps would show them. When final (the retrace),
 *   only a tick with no picture yet gets one. Tells the governor how late each picture was
 *   past its slot.
 * Confirmed: Odin 2 Portal, 2026-12-17 (issue 1, build/thor-stutter/after; the --fps runs
 *   there, which share the slots).
 */
static void show_due_lead_picture(BOOL final) {
    int pictures = skies_frame_rate_pictures();
    float lead = skies_frame_rate_lead();
    float most = (float)(pictures - 1) / (float)pictures;
    Uint64 elapsed;
    float since;
    int due;
    if (!tick_replays) {
        return;
    }
    if (skies_frame_rate_fixed()) {
        /* SKIES_FPS=fixed=1 (captures): every picture, at k/n, as soon as it can be made. */
        while (tick_replays && tick_pictures < pictures) {
            since = (float)tick_pictures / (float)pictures;
            tick_pictures++;
            show_picture(lead + since, since);
        }
        return;
    }
    elapsed = SDL_GetTicksNS() - tick_start_ns;
    due = (int)(elapsed * (Uint64)pictures / TICK_NS) + 1;
    if (due > pictures) {
        due = pictures;
    }
    if (final && tick_pictures == 0) {
        due = 1;
    }
    if (due <= tick_pictures) {
        return;
    }
    /* One at a time: a picture made late (the present before it waited for the retrace) is
     * still shown, rather than skipped, so a tick keeps its n pictures. */
    tick_pictures++;
    since = skies_frame_rate_slots() ? (float)(tick_pictures - 1) / (float)pictures : (float)elapsed / (float)TICK_NS;
    if (since > most) {
        since = most;
    }
    note_picture_slot(tick_pictures - 1, pictures, show_picture(lead + since, since), 0);
}

/*
 * show_due_picture (port; --fps).
 * Game: none.
 * In: whether this is the retrace (final). Reads the tick's start, its pictures so far,
 *   SKIES_FPS=fixed and skies_frame_rate_slots.
 * Out: nothing.
 * Side effects: shows the picture now due, if one is (skipped ones are not made up); when
 *   final, the tick itself. The in-between picture of slot k of n is blended at k/n under
 *   skies_frame_rate_slots (where the display shows one picture a refresh, evenly, however
 *   late within its refresh it was made), else by the time since the tick began (a late one
 *   shows where things are by then). Tells the governor how late it was past its slot and
 *   how many slots it skipped.
 * Confirmed: Odin 2 Portal, 2026-12-17 (issue 1, an AYN Thor Pro: stutter at --fps 60 on
 *   Alfonso's bridge; build/thor-stutter and build/thor-stutter/after). By time, the bridge's
 *   in-between pictures were blended at 0.56 on average and up to 0.76 while Android showed
 *   them 16.8 ms apart; by slot they are blended at 0.5.
 */
static void show_due_picture(BOOL final) {
    int pictures = skies_frame_rate_pictures();
    Uint64 elapsed;
    int due;
    int skipped;
    if (skies_frame_rate_lead() >= 0.0f) {
        show_due_lead_picture(final);
        return;
    }
    if (!tick_replays) {
        return;
    }
    if (skies_frame_rate_fixed()) {
        /* SKIES_FPS=fixed=1 (captures): every picture, at blend k/n, as soon as it can be
         * made, whatever the time. */
        while (tick_replays && tick_pictures < pictures - 1) {
            tick_pictures++;
            show_picture((float)tick_pictures / (float)pictures, (float)tick_pictures / (float)pictures);
        }
        if (final && tick_replays) {
            tick_pictures = pictures;
            show_picture(1.0f, 1.0f);
        }
        return;
    }
    elapsed = SDL_GetTicksNS() - tick_start_ns;
    due = final ? pictures : (int)(elapsed * (Uint64)pictures / TICK_NS);
    if (!final && due > pictures - 1) {
        due = pictures - 1; /* the last picture is the tick itself, at the retrace */
    }
    if (due <= tick_pictures) {
        return;
    }
    skipped = due - tick_pictures - 1;
    tick_pictures = due;
    if (final) {
        if (skipped > 0) {
            skies_frame_rate_picture_slot(0, skipped); /* the tick's in-between pictures never came */
        }
        show_picture(1.0f, 1.0f);
    } else {
        float blend = skies_frame_rate_slots() ? (float)due / (float)pictures
                      : elapsed >= TICK_NS    ? 1.0f
                                              : (float)elapsed / (float)TICK_NS;
        note_picture_slot(due, pictures, show_picture(blend, blend), skipped);
    }
}

/*
 * frame_rate_poll (port; --fps).
 * Game: none. The retrace poll's part (VIGetRetraceCount, fn_8023F704): once the game has
 *   copied its picture out (GXCopyDisp), ends the tick's frame; then shows the pictures that
 *   come due while the game polls.
 * In: frame_open, skies_frame_rate_copied, the pictures due (show_due_picture).
 * Out: none.
 * Side effects: end_tick_frame, then the interrupts queued meanwhile (skies_interrupt_poll),
 *   then the in-between picture now due. Ending the frame closes the tick's stream and ends
 *   it hidden for its replays, 13 ms on Alfonso's bridge on an Odin 2 Portal, and the
 *   in-between picture is due straight after, so without that delivery the game thread went
 *   22 ms a tick without one; the AI's catch-up limit (deliver_ai, audio.c) then dropped
 *   about one sound frame in five, 9% of them, and the sound crackled at --fps 60 while the
 *   game kept time. The delivery is in the same context as the one this poll ends with, and
 *   a free a handler makes is caught as any free between ticks is (show_picture).
 * Confirmed: Odin 2 Portal, the bridge at --fps 60, 2026-12-18 (build/thor-stutter/143): 9%
 *   of sound frames lost and the output near empty 18 times a second before, none after;
 *   the development notes "Hand out sound work across any long stretch".
 */
static void frame_rate_poll(void) {
    if (frame_open && skies_frame_rate_copied()) {
        end_tick_frame();
        skies_interrupt_poll(); /* the sound frames due while the frame ended */
    }
    show_due_picture(FALSE);
}

/*
 * skies_window_fit_display (port).
 * Game: none.
 * In: none. Reads the game's window and the usable area of the display it is on.
 * Out: nothing.
 * Side effects: when the window (not full screen) is larger than that area less its
 *   borders, shrinks it to fit at the same shape and centres it, and logs the size. Aurora
 *   opens a 1280x960 window; Windows scales a window by the display's scaling, so at 150% it
 *   is 1920x1440 and taller than a 1080p screen, and a remote desktop at a lower
 *   resolution cut it off too (Endymion's Plex PC over Remote Desktop, 2026-12-11).
 * Confirmed: not yet run on Windows; reasoned from SDL3's window and display bounds.
 */
void skies_window_fit_display(void) {
    SDL_Window *window = aurora_get_window();
    SDL_DisplayID display;
    SDL_Rect usable;
    int top = 0, left = 0, bottom = 0, right = 0;
    int width, height, room_width, room_height;
    double scale;
    if (window == NULL || (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0) {
        return;
    }
    display = SDL_GetDisplayForWindow(window);
    if (display == 0 || !SDL_GetDisplayUsableBounds(display, &usable) || !SDL_GetWindowSize(window, &width, &height) ||
        width <= 0 || height <= 0) {
        return;
    }
    if (!SDL_GetWindowBordersSize(window, &top, &left, &bottom, &right) || top == 0) {
        top = 40; /* a hidden window has no borders yet: allow for a title bar */
    }
    room_width = usable.w - left - right;
    room_height = usable.h - top - bottom;
    if (width <= room_width && height <= room_height) {
        return;
    }
    scale = (double)room_width / width < (double)room_height / height ? (double)room_width / width
                                                                        : (double)room_height / height;
    width = (int)(width * scale) < 640 ? 640 : (int)(width * scale);
    height = (int)(height * scale) < 480 ? 480 : (int)(height * scale);
    SDL_SetWindowSize(window, width, height);
    SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED_DISPLAY(display), SDL_WINDOWPOS_CENTERED_DISPLAY(display));
    skies_log(SKIES_LOG_INFO, "skies::vi", "window shrunk to %dx%d to fit the display's %dx%d", width, height,
              usable.w, usable.h);
}

/*
 * fn_8023E460: VIWaitForRetrace: the end of the game's frame and the wait for the next field.
 *
 * Game: called once per frame by the game's main loop after it has drawn; on the console it
 *   blocks until the next vertical retrace, which paces the game at the field rate.
 * In: none. Reads frame_open, the retrace count, --frames' limit and --fast.
 * Out: nothing.
 * Side effects: on the host, counts the call for the Windows stall watchdog (crash_report.c); when a frame is open: ends GX, presents the frame
 *   (aurora_end_frame) with the cheats menu and the shader notice over it, counts
 *   frames_presented (logging when the first one is presented), and runs the per-frame
 *   port hooks (captures,
 *   RNG and position traces, frame times, cheats, easy battles, save-anywhere, day and night, widescreen,
 *   sound test);
 *   stops at --frames' limit or a finished audio dump; pumps SDL events; then waits for the next
 *   retrace (delivering retrace callbacks) or, under --fast, advances the virtual field clock,
 *   and with --dump-audio notes where the dump is at that retrace, the tick's picture's place
 *   on its timeline (skies_audio_dump_tick).
 *   Under --fps the tick's frame was ended hidden; while the game waits (the retrace wait,
 *   or under --fast --pace the wait --pace makes) the tick's GX stream is replayed as
 *   extra pictures blended from the previous tick, then the tick itself is shown.
 * Confirmed: every port run; it is the once-a-frame breakpoint the lldb sessions use, with
 *   `breakpoint modify -i N` to reach a frame natively (the development notes "Skip early
 *   hits natively"; the development notes;
 *   the development notes). The --fps part: runs of the opening,
 *   the hideout shop and the s35 sail and battles at --fps 120 (blend=0 pictures identical
 *   to the tick; RNG traces identical to the replay suite; 4 pictures a tick at real
 *   time; an ASan run clean), the development notes "Prototype results".
 */
void fn_8023E460(void) {
    u32 target;

    skies_crash_heartbeat(); /* the Windows stall watchdog (crash_report.c) */
    if (frame_open) {
        end_tick_frame();
    }
    if (frame_drawn) {
        frame_drawn = FALSE;
        frames_presented++;
        if (pace_from != 0 && frames_presented == pace_from) {
            pace = TRUE;
        }
        if (frames_presented == 30) {
            skies_renderer_started(); /* the chosen renderer shows frames (render_options.cpp) */
        }
        if (frames_presented == 1) {
            skies_log(SKIES_LOG_INFO, "skies::vi", "first frame presented %.1f s after SDL started",
                      (double)SDL_GetTicksNS() / 1e9);
        }
        skies_trace_rng_frame(frames_presented);
        if (!frame_deferred) {
            skies_trace_gx_frame(frames_presented); /* a deferred frame's is written as aurora finishes it */
        }
        skies_coverage_frame(frames_presented);
        skies_trace_pos_frame(frames_presented);
        skies_trace_action_frame(frames_presented);
        skies_events_frame(); /* --trace-events and the pilot's sensing (src/devtools/events.c) */
        skies_quick_doors_frame();
        skies_fast_forward_frame(); /* the next ticks' speed */
        trace_frame_time(frames_presented);
        skies_cheats_apply(frames_presented); /* before the retrace and the next frame run */
        skies_cheat_menu_frame();
        skies_easy_battles_frame();
        skies_save_anywhere_poll(frames_presented);
        skies_load_where_saved_poll(frames_presented);
        skies_day_night_frame(); /* the world map's sky for the next frame */
        skies_widescreen_frame(); /* the next frame's width */
        skies_sound_test_poll(frames_presented);
        skies_companion_frame(); /* the second screen's snapshot (src/features/companion) */
    }
    if (skies_photo_capturing()) {
        /* Photo mode (src/features/photo/photo_mode.cpp): the game stays here, its tick replayed
         * under the photo camera, until the player closes it. */
        skies_photo_hold(tick_hidden);
        if (skies_frame_rate_pictures() == 0) {
            if (tick_hidden) {
                aurora_replay_end_tick();
            }
            skies_frame_rate_tick_end(0);
            tick_hidden = FALSE;
            tick_replays = FALSE;
        }
        skies_frame_rate_photo_tick(0);
        next_field = 0; /* the retrace clock starts again from now */
    }
    if (frame_limit != 0 && frames_presented >= frame_limit) {
        skies_log(SKIES_LOG_INFO, "skies::vi", "ran %u frames; stopping as --frames asked", frames_presented);
        skies_exit(0);
    }
    if (skies_audio_dump_finished()) {
        skies_log(SKIES_LOG_INFO, "skies::vi", "the audio dump is complete; stopping");
        skies_exit(0);
    }

    if (skies_frame_rate_pictures() != 0) {
        /* --fps (with --fast only under --pace): the tick's pictures during the wait, the
         * tick itself last, then the next tick's frame. */
        target = retrace_count + 1;
        if (skies_fast()) {
            /* --fast --pace: the game's clock is virtual, and the pictures fill the time
             * --pace waits for real time to catch up. */
            Uint64 until;
            deliver_fast_retraces();
            if ((s32)(retrace_count - target) < 0) {
                advance_field();
            }
            until = pace_until();
            for (;;) {
                Uint64 now;
                Uint64 wake;
                Uint64 picture;
                show_due_picture(FALSE);
                now = SDL_GetTicksNS();
                if (until <= now) {
                    break;
                }
                wake = until;
                picture = next_picture_ns();
                if (picture != 0 && picture < wake) {
                    wake = picture;
                }
                SDL_DelayPrecise(wake - now);
            }
        } else {
            for (;;) {
                Uint64 now;
                Uint64 wake;
                Uint64 picture;
                deliver_retraces();
                if ((s32)(retrace_count - target) >= 0) {
                    break;
                }
                show_due_picture(FALSE);
                now = SDL_GetTicksNS();
                wake = next_field;
                picture = next_picture_ns();
                if (picture != 0 && picture < wake) {
                    wake = picture;
                }
                if (wake > now) {
                    SDL_DelayPrecise(wake - now);
                }
            }
        }
        show_due_picture(TRUE);
        if (tick_hidden) {
            aurora_replay_end_tick();
        }
        skies_frame_rate_tick_end(tick_hidden && tick_replays);
        tick_hidden = FALSE;
        tick_replays = FALSE;
        pump_events();
        skies_interrupt_poll();
        skies_audio_dump_tick(frames_presented); /* the tick shows from this retrace */
        return;
    }

    pump_events();

    target = retrace_count + 1;
    if (skies_fast()) {
        deliver_fast_retraces();
        if ((s32)(retrace_count - target) < 0) {
            advance_field();
        }
        skies_interrupt_poll();
        skies_audio_dump_tick(frames_presented);
        pace_frame();
        return;
    }

    for (;;) {
        Uint64 now;
        deliver_retraces();
        if ((s32)(retrace_count - target) >= 0) {
            break;
        }
        now = SDL_GetTicksNS();
        if (next_field > now) {
            SDL_DelayPrecise(next_field - now);
        }
    }
    skies_interrupt_poll();
    skies_audio_dump_tick(frames_presented);
}

/* VISetPreRetraceCallback */
void *fn_8023DC88(void *callback) {
    RetraceCallback previous = pre_retrace;
    pre_retrace = (RetraceCallback)callback;
    return (void *)previous;
}

/* VISetPostRetraceCallback */
void *fn_8023DCCC(void *callback) {
    RetraceCallback previous = post_retrace;
    post_retrace = (RetraceCallback)callback;
    return (void *)previous;
}

/* VIGetRetraceCount. A poll that finds the count where the last one left it waits a
 * little for the next field boundary; under --fast, it reaches the boundary, or the
 * end of a disc read due before it. The loader polls the count while it streams a
 * file, and on the console a read that ends mid-field is taken by the same frame, as
 * the host clock's polls take it. */
u32 fn_8023F704(void) {
    if (skies_fast()) {
        deliver_fast_retraces();
        if (retrace_count == polled_count) {
            long long due = skies_dvd_next_due();
            if (due >= 0 && due != polled_due && (unsigned long long)due < fast_next_field) {
                polled_due = due; /* once: a poll with interrupts disabled moves on */
                skies_fast_idle(due);
            } else {
                pace_hold("retrace poll");
                advance_field();
            }
        }
    } else {
        if (skies_frame_rate_pictures() != 0) {
            frame_rate_poll();
        }
        deliver_retraces();
        if (retrace_count == polled_count) {
            Uint64 now = SDL_GetTicksNS();
            if (next_field > now) {
                Uint64 wait = next_field - now;
                SDL_DelayNS(wait < POLL_NS ? wait : POLL_NS);
            }
            deliver_retraces();
        }
    }
    polled_count = retrace_count;
    skies_interrupt_poll();
    return retrace_count;
}

/* VISetNextFrameBuffer: takes effect at the next retrace. Aurora presents its own
 * framebuffer, so the address only matters to the game. */
void fn_8023F614(void *frame_buffer) { next_frame_buffer = frame_buffer; }

/* VIGetCurrentFrameBuffer */
void *fn_8023F680(void) { return current_frame_buffer; }

/* VISetBlack. Aurora has no video-out stage to blank, and the game draws its own
 * fades, so this is ignored for now. */
void fn_8023F688(s32 value) { (void)value; }

/* VIGetNextField: aurora renders progressive frames and its GXSetViewport passes
 * field 1 (no jitter), so the game's GXSetViewportJitter calls match it. */
u32 fn_8023F774(void) { return 1; }
