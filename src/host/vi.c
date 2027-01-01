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

#include "../features/controls/mouse.h"
#include "../features/options/options.h"
#include "../features/savestate/save_state.h"
#include "platform.h"
#include "../features/live_battle/slow_time.h"

#include <aurora/aurora.h>
#include <aurora/event.h>
#include <aurora/gfx.h>
#include <dolphin/gx.h>
#include <dolphin/gx/GXAurora.h>
#include <dolphin/os.h>

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_video.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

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

/* A field at the game's own speed on the host's clock (and, under --pace, a field of virtual
 * time in real time): FIELD_NS, or under display sync a share of the display's refresh
 * (display_sync_update). */
static Uint64 base_field_ns = FIELD_NS;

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
static Uint64 lead_wait_ns; /* --fps-lead: how long after its frame opened the tick's first picture was made */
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

/* Handles the window events aurora has gathered: quitting (by the window or the cheats menu),
 * minimizing, F11, and photo mode's keys (src/features/photo/photo_mode.cpp). Returns 1 unless
 * the window is minimized. Photo mode's hold calls it each display frame. */
int skies_vi_poll_events(void) {
    const AuroraEvent *event = aurora_update();
    if (skies_cheat_menu_quits()) {
        skies_exit(0); /* Quit game in the cheats menu, as closing the window */
    }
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
            if (skies_options_event(&event->sdl)) {
                break; /* the options are open over the game, and the keys are theirs */
            }
            /* F11 swaps between a window and borderless full screen. */
            if (event->sdl.type == SDL_EVENT_KEY_DOWN && !event->sdl.key.repeat &&
                event->sdl.key.scancode == SDL_SCANCODE_F11) {
                SDL_Window *window = aurora_get_window();
                SDL_SetWindowFullscreen(window, (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) == 0);
            }
            skies_save_state_event(&event->sdl);
            skies_photo_event(&event->sdl);
            skies_mouse_event(&event->sdl);
            if (!skies_battle_bar_event(&event->sdl)) {
                skies_touch_event(&event->sdl); /* not while the finger is on the battle's bar */
            }
            skies_battle_buttons_event(&event->sdl);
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
            /* A live battle's ring is open: this tick's fight is kept, or shown again further on. */
            int slow = skies_slow_time_frame_opens(photo);
            skies_stretch_frame_opens(); /* SKIES_STRETCH: this tick's pictures may take longer to come */
            frame_open = TRUE;
            skies_look_pipelines_prepare();
            latency_tick_open(SDL_GetTicksNS());
            skies_scene_frame_begin(frames_presented + 1); /* the 2.0 scene path, off by default */
            if (slow != SLOW_REST && (skies_frame_rate_pictures() != 0 || photo || slow == SLOW_STEP)) {
                skies_frame_rate_tick_begin();
                tick_start_ns = SDL_GetTicksNS();
                tick_pictures = 0;
            } else {
                skies_frame_rate_plain_tick(SDL_GetTicksNS());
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

/* Ticks left to settle without --fast (skies_vi_settle), and how much longer they may wait in all:
 * a shader that never gets ready held each of them up for the whole limit, 12 s together. */
static int settle_ticks;
static Uint64 settle_left;
#define SETTLE_LONGEST 3000000000ull

static BOOL settling(void) { return skies_fast() || (settle_ticks > 0 && settle_left > 0); }

/*
 * skies_vi_settle (port).
 * Game: none.
 * In: how many of the next ticks, the open one included, wait at their end for the shaders their draws need.
 * Out: none.
 * Side effects: as settle_pipelines, for at most 3 s over all of them.
 *   For a change that has the whole scene drawn with other shaders at once, as a look switched on
 *   in the options (the scene's normals, cel shading's light): aurora leaves out a draw whose shader
 *   isn't built, and the scene was black for 1.3 s from an empty cache.
 * Confirmed: Mac 2026-12-25, four looks switched on in the options at the title (docs/graphics-options.md).
 */
void skies_vi_settle(int ticks) {
    settle_ticks = ticks + 1; /* a deferred frame is read during the tick after it */
    settle_left = SETTLE_LONGEST;
}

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
    while (aurora_get_stats()->requestedPipelines != 0 &&
           (skies_fast() || SDL_GetTicksNS() - start < settle_left)) {
        SDL_DelayNS(50000);
    }
    waited = SDL_GetTicksNS() - start;
    settle_left -= waited < settle_left ? waited : settle_left;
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

/* --pace: virtual timer ticks as real time at the current pace: a field of ticks lasts a field
 * of the host's clock (base_field_ns), divided by the pace's rate. Split, so that hours of
 * ticks times a field's ns do not overflow; the result is the same as ticks * field / FIELD_TICKS. */
static Uint64 pace_ticks_ns(unsigned long long ticks) {
    return (ticks / FIELD_TICKS * base_field_ns + ticks % FIELD_TICKS * base_field_ns / FIELD_TICKS) / pace_rate();
}

/* Re-anchors --pace at the real time the current virtual instant was due, before its rate
 * changes, so the clock neither jumps nor catches up at the change. */
static void pace_reanchor(void) {
    if (pace && pace_start_ns != 0) {
        unsigned long long now = skies_fast_time();
        pace_start_ns += pace_ticks_ns(now - pace_start_ticks);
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
        if (next_field > now + base_field_ns / speed) {
            next_field = now + base_field_ns / speed;
        }
    }
    game_speed = speed;
    field_ns = base_field_ns / speed;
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

/*
 * pace_until_at (port; --fast --pace).
 * Game: none.
 * In: where, the wait that asks (for SKIES_PACE_TRACE). Reads the virtual clock against the
 *   anchor (pace_start_ns, pace_start_ticks).
 * Out: the host time (SDL_GetTicksNS) to wait for before going on, or 0 when the game is
 *   behind real time and need not wait.
 * Side effects: sets pace_lag_ns; more than 250 ms behind (a load, a stall), moves the anchor
 *   so the game catches up rather than running fast afterwards. Real time since the anchor is
 *   signed: a re-anchor while ahead puts the anchor after now.
 * Confirmed: the Odin 3, s30 under display sync (2026-12-21): unsigned, the game ran 9% fast
 *   and the sound dropped 2,947 frames; signed, 0.9994-0.9997 of the console's speed as
 *   meant, no drop (docs/display-sync.md).
 */
static Uint64 pace_until_at(const char *where) {
    unsigned long long virtual_ns;
    long long real_ns, lead_ns;
    Uint64 now;

    if (!pace) {
        return 0;
    }
    if (pace_start_ns == 0) {
        pace_start_ns = SDL_GetTicksNS();
        pace_start_ticks = skies_fast_time();
        return 0;
    }
    /* The OS timer runs at 40.5 MHz (FIELD_TICKS per FIELD_NS); a field lasts base_field_ns. */
    virtual_ns = pace_ticks_ns(skies_fast_time() - pace_start_ticks);
    /* Signed: a re-anchor while the virtual clock is ahead of real time (pace_reanchor, which
     * display sync calls every few ticks) puts the anchor after now. Unsigned, real time
     * wrapped to a huge lag, the far-behind catch-up below moved the anchor back to now, and
     * the game ran ahead by its lead: 12% fast on the Odin 3 with sync on, the sound queue
     * full and dropping frames. */
    now = SDL_GetTicksNS();
    real_ns = (long long)(now - pace_start_ns);
    lead_ns = (long long)virtual_ns - real_ns;
    pace_trace(where, lead_ns);
    pace_lag_ns = lead_ns < 0 ? (Uint64)-lead_ns : 0;
    if (lead_ns > 0) {
        return pace_start_ns + virtual_ns;
    }
    if (-lead_ns > 250000000ll) {
        /* Far behind (a load, a stall): catch up rather than run fast afterwards. */
        pace_start_ns = now - virtual_ns;
    }
    return 0;
}

static Uint64 pace_until(void) { return pace_until_at("frame end"); }

/* Waits for real time to reach the virtual clock; returns the time waited until, or 0. */
static Uint64 pace_frame(void) {
    Uint64 until = pace_until();
    Uint64 now = SDL_GetTicksNS();
    if (until > now) {
        SDL_DelayNS(until - now);
        return until;
    }
    return 0;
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

/*
 * Display sync (docs/display-sync.md). The console's field is 1001/60000 s, and a 60 Hz
 * display refreshes a little more often than that (the Odin 2 Portal's panel, calibrated, at
 * 120.07 Hz: 60.04 pairs of refreshes a second against 59.94 fields), so the game's pictures
 * slide against the refreshes and about every ten seconds one is held a refresh longer: a
 * judder. When the display's refresh, timed by display_clock.c, puts a whole number of
 * refreshes in a tick within 0.5% (0.6% to stay synced), display sync makes a field half of
 * that many refreshes (0.17% shorter on a 60 Hz screen), the AI's buffers shorter by as much
 * (skies_ai_host_period) and the output faster by as much (skies_audio_output_rate), and holds
 * each tick's start a fixed time after a refresh (sync_lock). Under --pace it is the pace that
 * runs at the display's rate: the virtual clock, and everything a replay compares, is
 * untouched. Under --fast without --pace nothing changes. --no-display-sync keeps the
 * console's field. SKIES_DISPLAY_SYNC="offset=<ms>,trace=<ticks>" sets how long after a
 * refresh a tick starts (0.5 ms) and logs the lock every that many ticks.
 */
static int sync_wanted = 1;
static int sync_refreshes;       /* refreshes a tick while synced; 0 when not */
static double sync_period;       /* the refresh period, ns */
static unsigned long long sync_vsync; /* a refresh time, SDL ns */
static double sync_offset_ns = 500000.0;
static unsigned int sync_trace;  /* ticks between trace lines; 0 for none */
static u32 sync_lock_count;      /* the retrace count at the last lock */
static unsigned int sync_ticks, sync_locks;
static double sync_error_sum, sync_error_max;
static unsigned int sync_applies; /* field changes since the last trace line */
static double sync_shift_sum;     /* the lock's steps since the last trace line, ns */
static int sync_lock_off;         /* SKIES_DISPLAY_SYNC=nolock: the rate only, no phase lock */
static int sync_place_off;        /* SKIES_DISPLAY_SYNC=fixed: the offset stays put (sync_presented) */
static int sync_present_log;      /* SKIES_DISPLAY_SYNC=presents: a log line for each present */
static double sync_lead_ns = 1500000.0; /* SKIES_DISPLAY_SYNC=lead=<ms>: see sync_presented */
static double sync_start_error;   /* how late the last lock found the tick's start, ns */
/* sync_presented's tally: the last presents' times after their tick's start (mod a refresh);
 * for the trace, since its last line, the presents' phases (sums of sines and cosines) and the
 * steers. */
#define SYNC_PLACE_RING 16
static double sync_place_w[SYNC_PLACE_RING];
static unsigned int sync_place_count;
static double sync_trace_sin, sync_trace_cos, sync_trace_sin0, sync_trace_cos0;
static unsigned int sync_trace_presents, sync_steers;
static Uint64 sync_lapse_ns;      /* when the clock lapsed while synced, or 0 */

void skies_display_sync_set(int on) { sync_wanted = on != 0; }

/* Makes a field last `base` ns (FIELD_NS for the console's), with the AI's buffers and the
 * output's rate to match. */
static void sync_apply(Uint64 base) {
    if (base == base_field_ns) {
        return;
    }
    if (skies_fast()) {
        pace_reanchor(); /* before the rate changes, at the old one */
    }
    sync_applies++;
    base_field_ns = base;
    field_ns = base / game_speed;
    skies_ai_host_period((unsigned int)(5000000ull * base / FIELD_NS));
    skies_audio_output_rate((float)((double)FIELD_NS / (double)base));
}

/* The display's stated rate where the platform's timed one should match it (not Android, whose
 * stated rate is the one before frame_rate.c's request), or 0. */
static float stated_refresh(void) {
#ifdef __ANDROID__
    return 0.0f;
#else
    SDL_Window *window = aurora_get_window();
    const SDL_DisplayMode *mode = window != NULL ? SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window)) : NULL;
    return mode != NULL ? mode->refresh_rate : 0.0f;
#endif
}

/*
 * skies_vi_pace_held (port; photo mode and the pages shown over the stopped game).
 * Game: none; their loops present on their own while the game waits.
 * In: when the loop's last turn began (SDL_GetTicksNS). Reads the display's refresh rate.
 * Out: none.
 * Side effects: sleeps out the rest of a refresh, less half a millisecond, so that a present that
 *   waits for the display (V-Sync) is still what sets the pace.
 * Confirmed: without V-Sync a present doesn't wait, and at some 180 pictures a second on a display of
 *   32 Hz the screen of slots flashed black under Direct3D.
 */
void skies_vi_pace_held(unsigned long long begun) {
    const float refresh = stated_refresh();
    const Uint64 turn = (Uint64)(1e9 / (refresh >= 24.0f ? refresh : 60.0f)) - 500000ull;
    const Uint64 spent = SDL_GetTicksNS() - begun;
    if (spent < turn) {
        SDL_DelayPrecise(turn - spent);
    }
}

/*
 * display_sync_update (port; display sync).
 * Game: none.
 * In: none. Reads the display clock (skies_display_clock), --no-display-sync, --fast and --pace.
 * Out: nothing.
 * Side effects: once a tick, before its wait: when the display's timed refresh puts k refreshes
 *   in the console's tick, k from 1 to 8, within 0.5%, or 0.6% while already synced at k (so a
 *   panel at the edge, the Odin 2's at 120.24 Hz, 0.30% off, does not flap), and, but on
 *   Android, agrees with its stated rate within 0.2% (a bogus fit of the Mac's display link
 *   came out at 120.38 Hz), makes a field k/2 refreshes (sync_apply) and notes the refresh
 *   time for sync_lock; otherwise, or when the clock stops (a paused app), puts the console's
 *   field back. Logs each change of k and SKIES_DISPLAY_SYNC's trace.
 * Confirmed: Mac (120 Hz, 4 refreshes a tick, held through the display link's restarts) and
 *   Odin 3 (119.9 Hz at the game's rate and at --fps 60) runs 2026-12-21 (docs/display-sync.md).
 */
/* For the trace: the virtual clock's console time over real time since the last call
 * (1 is the console's speed), under --fast; 0 without it or on the first call. */
static double sync_trace_speed(void) {
    static unsigned long long last_ticks;
    static Uint64 last_ns;
    unsigned long long ticks = skies_fast() ? skies_fast_time() : 0;
    Uint64 now = SDL_GetTicksNS();
    double speed = 0.0;
    if (last_ns != 0 && now > last_ns && ticks > last_ticks) {
        speed = (double)(ticks - last_ticks) * (double)FIELD_NS / (double)FIELD_TICKS / (double)(now - last_ns);
    }
    last_ticks = ticks;
    last_ns = now;
    return speed;
}

static void display_sync_update(void) {
    static int configured;
    double period;
    unsigned long long vsync;
    int refreshes = 0;
    int clock_ok;
    float stated = 0.0f;
    if (!configured) {
        const char *env = getenv("SKIES_DISPLAY_SYNC");
        configured = 1;
        while (env != NULL && *env != '\0') {
            if (strncmp(env, "offset=", 7) == 0) {
                sync_offset_ns = strtod(env + 7, NULL) * 1e6;
            } else if (strncmp(env, "trace=", 6) == 0) {
                sync_trace = (unsigned int)strtoul(env + 6, NULL, 10);
            } else if (strncmp(env, "nolock", 6) == 0) {
                sync_lock_off = 1;
            } else if (strncmp(env, "presents", 8) == 0) {
                sync_present_log = 1;
            } else if (strncmp(env, "fixed", 5) == 0) {
                sync_place_off = 1;
            } else if (strncmp(env, "lead=", 5) == 0) {
                sync_lead_ns = strtod(env + 5, NULL) * 1e6;
            } else if (strcmp(env, "0") == 0 || strncmp(env, "off", 3) == 0) {
                sync_wanted = 0;
            }
            env = strchr(env, ',');
            env = env != NULL ? env + 1 : NULL;
        }
    }
    if (sync_trace != 0 && !sync_wanted && ++sync_ticks >= sync_trace) {
        /* Off: the sound and the pace only, to set beside a synced run's. */
        float queued_ms, ratio;
        skies_audio_output_state(&queued_ms, &ratio);
        skies_log(SKIES_LOG_INFO, "skies::vi",
                  "display sync off: the game at %.5f of the console's speed; the sound queue %.1f ms, played at %.5f; "
                  "the pace %.2f ms behind",
                  sync_trace_speed(), queued_ms, ratio, (double)pace_lag_ns / 1e6);
        sync_ticks = 0;
    }
    if (!sync_wanted || (skies_fast() && !pace)) {
        if (sync_refreshes != 0) {
            sync_refreshes = 0;
            sync_apply(FIELD_NS);
        }
        return;
    }
    clock_ok = skies_display_clock(&period, &vsync);
    /* A lapse of the clock while synced (a glitch the clock starts again after, on the Mac's
     * ProMotion display) keeps the last refresh for up to 2 s, extrapolated, rather than
     * moving the field back to the console's and then forward again. */
    if (clock_ok) {
        sync_lapse_ns = 0;
    } else if (sync_refreshes != 0) {
        Uint64 now = SDL_GetTicksNS();
        if (sync_lapse_ns == 0) {
            sync_lapse_ns = now;
        }
        if (now - sync_lapse_ns < 2000000000ull) {
            period = sync_period;
            vsync = sync_vsync;
            clock_ok = 1;
        }
    }
    if (clock_ok) {
        double per_tick = 2.0 * (double)FIELD_NS / period;
        int k = (int)(per_tick + 0.5);
        stated = stated_refresh();
        double within = k == sync_refreshes ? 0.006 : 0.005;
        if (k >= 1 && k <= 8 && fabs(per_tick - k) <= within * k &&
            (stated <= 0.0f || fabs(1e9 / period - stated) <= 0.002 * stated)) {
            refreshes = k;
        }
    }
    if (refreshes != sync_refreshes) {
        if (refreshes != 0) {
            skies_log(SKIES_LOG_INFO, "skies::vi",
                      "display sync: the display refreshes %.3f times a second, so the game ticks every %d "
                      "refreshes, %.3f%% faster than the console, the sound with it",
                      1e9 / period, refreshes, (2.0 * FIELD_NS / (refreshes * period) - 1.0) * 100.0);
        } else {
            if (clock_ok) {
                skies_log(SKIES_LOG_INFO, "skies::vi",
                          "display sync off: the display refreshes %.3f times a second (it says %.2f), no whole "
                          "number of refreshes in a tick",
                          1e9 / period, stated);
            } else {
                skies_log(SKIES_LOG_INFO, "skies::vi", "display sync off: the display's refresh is not timed now");
            }
            sync_apply(FIELD_NS);
        }
        sync_refreshes = refreshes;
    }
    if (refreshes == 0) {
        return;
    }
    sync_period = period;
    sync_vsync = vsync;
    {
        Uint64 base = (Uint64)llround(refreshes * period / 2.0);
        if (base > base_field_ns + 20 || base + 20 < base_field_ns) {
            sync_apply(base); /* the fit moves by a few ns; a field moves when it is 20 ns off */
        }
    }
    if (sync_trace != 0 && ++sync_ticks >= sync_trace) {
        char clock_stats[256];
        skies_display_clock_stats(clock_stats, sizeof clock_stats);
        float queued_ms, ratio;
        skies_audio_output_state(&queued_ms, &ratio);
        skies_log(SKIES_LOG_INFO, "skies::display", "%s", clock_stats);
        skies_log(SKIES_LOG_INFO, "skies::vi",
                  "display sync: %u field changes; the lock moved the clock %+.3f ms; the game at %.5f of the "
                  "console's speed (%.5f meant); the sound queue %.1f ms, played at %.5f; the pace %.2f ms behind",
                  sync_applies, sync_shift_sum / 1e6, sync_trace_speed(), (double)FIELD_NS / (double)base_field_ns,
                  queued_ms, ratio, (double)pace_lag_ns / 1e6);
        sync_applies = 0;
        sync_shift_sum = 0.0;
        skies_log(SKIES_LOG_INFO, "skies::vi",
                  "display sync over %u ticks: %.4f Hz, %d refreshes a tick, a field %.4f ms; a tick started "
                  "%.3f ms from its place on average, at most %.3f, over %u locks; %u clock restarts",
                  sync_ticks, 1e9 / period, refreshes, (double)base_field_ns / 1e6,
                  sync_locks != 0 ? sync_error_sum / sync_locks / 1e6 : 0.0, sync_error_max / 1e6, sync_locks,
                  skies_display_clock_restarts());
        sync_ticks = sync_locks = 0;
        sync_error_sum = sync_error_max = 0.0;
        {
            double deadline = 0.0, shown = 0.0;
            int known = skies_display_clock_deadline(&deadline, &shown);
            double turn = 6.283185307179586 / period;
            double after = sync_trace_presents != 0 ? fmod(atan2(sync_trace_sin, sync_trace_cos) / turn + period, period) : 0.0;
            double before = sync_trace_presents != 0 ? fmod(atan2(sync_trace_sin0, sync_trace_cos0) / turn + period, period) : 0.0;
            skies_log(SKIES_LOG_INFO, "skies::vi",
                      "display sync presents: %u, begun %.3f and done %.3f ms after a refresh (mean), steered %u "
                      "times; a tick starts %.3f ms after one; the deadline %s%.3f ms after one, shown %.3f ms on",
                      sync_trace_presents, before / 1e6, after / 1e6, sync_steers, sync_offset_ns / 1e6,
                      known ? "" : "(not known) ", deadline / 1e6, shown / 1e6);
            sync_trace_sin = sync_trace_cos = sync_trace_sin0 = sync_trace_cos0 = 0.0;
            sync_trace_presents = sync_steers = 0;
        }
    }
}

/*
 * sync_lock (port; display sync).
 * Game: none.
 * In: boundary, the host time (SDL ns) a tick starts: the field boundary the game's retrace
 *   wait ended on, or the time --pace waited until.
 * Out: how far to move the clock (ns, to add to next_field or pace_start_ns): an eighth of
 *   how far the start is from offset after its nearest refresh, at most 0.25 ms; 0 when not
 *   synced, under fast-forward or the spell skip, or (an odd number of refreshes a tick, where
 *   every other field falls between refreshes) an odd number of fields after the last lock.
 * Side effects: counts the error for the trace.
 * Confirmed: Odin 3 and Mac runs 2026-12-21: ticks within 0.01-0.08 ms of their place once
 *   settled.
 */
static long long sync_lock(Uint64 boundary) {
    double d, e, step;
    if (sync_refreshes == 0 || game_speed > 1 || pace_speed > 1) {
        return 0;
    }
    if ((sync_refreshes & 1) != 0 && ((retrace_count - sync_lock_count) & 1) != 0) {
        return 0;
    }
    sync_lock_count = retrace_count;
    d = (double)(long long)(boundary - sync_vsync) - sync_offset_ns;
    e = d - sync_period * floor(d / sync_period + 0.5);
    sync_locks++;
    sync_start_error = e;
    sync_error_sum += fabs(e);
    sync_error_max = fabs(e) > sync_error_max ? fabs(e) : sync_error_max;
    step = -e / 8.0;
    step = step > 250000.0 ? 250000.0 : step < -250000.0 ? -250000.0 : step;
    if (sync_lock_off) {
        return 0;
    }
    sync_shift_sum += step;
    return (long long)step;
}

/* x in [-period/2, period/2). */
static double sync_wrap(double x, double period) { return x - period * floor(x / period + 0.5); }

static int compare_double(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return x < y ? -1 : x > y;
}

/*
 * sync_presented (port; display sync, docs/display-sync.md "Where a picture is shown").
 * Game: none.
 * In: begun, done: the host times (SDL ns) a tick's present was called and returned, at the
 *   game's own rate of pictures (no --fps, whose pictures are shown at times of their own).
 * Out: nothing.
 * Side effects: where the platform says when a frame must be queued to be shown at a refresh
 *   (skies_display_clock_deadline), steers the tick's place after a refresh (sync_offset_ns)
 *   so that the presents are done, at the median of the last 16 (each measured from its tick's
 *   start, so a steer still settling does not count twice), half a refresh and sync_lead_ns
 *   before that deadline, as far from it as a present can be: a present near it is shown at
 *   one refresh or the next by how long the tick took, and the pictures judder. The lead (1.5
 *   ms) is the present's queue time after it returns (0.5 to 1.5 ms on the Odin 3) and the
 *   GPU's (about 1 ms). Looks every 4 presents; steers when the place moves over half a
 *   millisecond. Counts the presents' phases for the trace.
 * Confirmed: Odin 3 runs 2026-12-21: with a fixed 0.5 ms the presents sat at the deadline in
 *   s30's route 299 field, 7-12% of pictures off the step against main's 3-5%; steered, the
 *   full s30 run 0.70% against main's 1.52% (docs/display-sync.md, "Results").
 */
static void sync_presented(Uint64 begun, Uint64 done) {
    double period = sync_period, deadline, shown, place, w;
    if (sync_refreshes == 0 || skies_frame_rate_pictures() != 0 || game_speed > 1 || pace_speed > 1) {
        return;
    }
    {
        double turn = 6.283185307179586 / period;
        double a = (double)(long long)(done - sync_vsync) * turn;
        double b = (double)(long long)(begun - sync_vsync) * turn;
        sync_trace_sin += sin(a);
        sync_trace_cos += cos(a);
        sync_trace_sin0 += sin(b);
        sync_trace_cos0 += cos(b);
        sync_trace_presents++;
    }
    if (sync_present_log) {
        /* Each present's end on the platform's own clock (CLOCK_MONOTONIC on Android, as
         * SurfaceFlinger's times are), and after which refresh, to set beside its queue time. */
        long long mono = -1;
#if defined(__ANDROID__) || defined(__linux__)
        struct timespec now;
        clock_gettime(CLOCK_MONOTONIC, &now);
        mono = (long long)now.tv_sec * 1000000000ll + now.tv_nsec - (long long)(SDL_GetTicksNS() - done);
#endif
        skies_log(SKIES_LOG_INFO, "skies::vi", "present %lld %.0f %.0f %.0f", mono,
                  fmod((double)(long long)(done - sync_vsync), period) + (done < sync_vsync ? period : 0.0),
                  period, sync_offset_ns);
    }
    if (sync_place_off || sync_lock_off || !skies_display_clock_deadline(&deadline, &shown)) {
        return;
    }
    /* The present's time after its tick's place: the tick started sync_start_error after it. */
    sync_place_w[sync_place_count++ % SYNC_PLACE_RING] =
        sync_wrap((double)(long long)(done - sync_vsync) - sync_offset_ns - sync_start_error, period);
    if (sync_place_count < SYNC_PLACE_RING || sync_place_count % 4 != 0) {
        return;
    }
    {
        /* The median, about the newest (the times sit within a refresh of each other). */
        double around = sync_place_w[(sync_place_count - 1) % SYNC_PLACE_RING], sorted[SYNC_PLACE_RING];
        for (unsigned int i = 0; i < SYNC_PLACE_RING; ++i) {
            sorted[i] = sync_wrap(sync_place_w[i] - around, period);
        }
        qsort(sorted, SYNC_PLACE_RING, sizeof sorted[0], compare_double);
        w = around + (sorted[SYNC_PLACE_RING / 2 - 1] + sorted[SYNC_PLACE_RING / 2]) / 2.0;
    }
    place = sync_wrap(deadline - sync_lead_ns - period / 2.0 - w, period);
    if (place < 0.0) {
        place += period;
    }
    if (fabs(sync_wrap(place - sync_offset_ns, period)) > 500000.0) {
        sync_offset_ns = place;
        sync_steers++;
    }
}

void skies_vi_start(unsigned int frames) {
    frame_limit = frames;
    fast_next_field = skies_fast_time() + FIELD_TICKS;
    if (sync_wanted && (!skies_fast() || pace || pace_from != 0)) {
        skies_display_clock_start();
    }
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
        if (settling()) {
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
    if (!overlap || tick_hidden || skies_frame_rate_pictures() != 0 || skies_slow_time_kind() != SLOW_NONE) {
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
    skies_scene_frame_end(); /* the 2.0 scene path: what it still holds is drawn */
    skies_gx_end(); /* the frame's last primitive (src/sdk/gx_draw.c) */
    tick_hidden = FALSE;
    if (skies_photo_capturing()) {
        /* Photo mode's tick: kept whenever it can be, for the hold (fn_8023E460). */
        tick_hidden = skies_frame_rate_tick_close();
        tick_frame = frames_presented + 1;
    } else if (skies_slow_time_kind() != SLOW_NONE) {
        /* Slow time: a step is shown by its replay (show_slow_step); a rest is its own picture. */
        tick_hidden = skies_slow_time_kind() == SLOW_STEP && skies_frame_rate_tick_close();
        tick_frame = frames_presented + 1;
    } else if (skies_stretch_active()) {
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
    if (settling() && !defer) {
        settle_pipelines();
    }
    if (!tick_hidden) {
        skies_soften_picture(); /* --soften: the picture about to be shown */
    }
    if (!tick_hidden || skies_slow_time_kind() == SLOW_NONE) {
        skies_capture_frame(frames_presented + 1); /* a slow step's picture is its replay's */
    }
    if (!tick_hidden) {
        skies_photo_screenshot_point(); /* F12: the frame about to be shown */
        skies_hold_picture_point();
    }
    skies_battle_buttons_draw();
    if (!skies_battle_bar_hides_pad()) {
        skies_touch_draw(); /* its pad would lie over the bar's buttons, and the turn it plays */
    }
    skies_dialogue_log_draw();
    skies_cheat_menu_draw();
    skies_live_battle_draw();
    skies_shader_notice_draw();
    skies_fps_counter_draw();
    skies_fast_forward_draw();
    skies_spell_skip_draw();
    skies_save_state_draw();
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
        Uint64 begun = SDL_GetTicksNS();
        aurora_end_frame();
        sync_presented(begun, SDL_GetTicksNS());
        skies_frame_rate_presented(frames_presented + 1, 0);
        latency_shown(0.0f);
        skies_barrier_frame_end(0);
    }
    if (!tick_hidden && !defer) {
        skies_capture_words(frames_presented + 1); /* a deferred frame is still being read: SKIES_DECODE_OVERLAP=0 */
    }
    if (probe) {
        skies_barrier_probe_end_done(frames_presented + 1);
    }
    tick_replays = tick_hidden;
    frame_open = FALSE;
    frame_drawn = TRUE;
    if (settle_ticks > 0) {
        settle_ticks--;
    }
}

/* How long in-between pictures are held back in a row for shaders still being built. A shader that
 * never gets ready would otherwise keep them off the screen for good. */
#define HOLD_LIMIT_NS 10000000000ull

/*
 * hold_picture (port; --fps and --fps-lead).
 * Game: none.
 * In: the picture just drawn: its place in the tick, and whether a draw of it wanted a shader that is
 *   still being built (aurora_frame_lacks_pipelines).
 * Out: whether to keep the picture before it on the screen instead.
 * Side effects: logs how many were held once a whole one comes, or at the limit.
 * Confirmed: Mac, 2026-12-24, an empty shader cache: the in-between pictures of a first meeting with a
 *   cloud layer lacked it, for the blended coordinates need shaders of their own, and the sky flickered
 *   (docs/fps.md, "Some ticks are shown at 30"). Only a picture the tick can do without is held: never
 *   the tick's own, nor the first of a tick under --fps-lead, so the game's 30 pictures a second always
 *   come. Not under --fast without --pace, whose captures want every picture.
 */
static BOOL hold_picture(float motion) {
    static Uint64 since;       /* when the first of the pictures now held in a row was, 0 for none */
    static unsigned int held;  /* how many */
    static BOOL gave_up;       /* the limit passed: shown as they are until one is whole */
    const BOOL spare = skies_frame_rate_lead() >= 0.0f ? tick_pictures > 1 : motion < 1.0f;
    Uint64 now;
    if (!spare || skies_slow_time_kind() != SLOW_NONE || skies_stretch_active() || (skies_fast() && !skies_paced())) {
        return FALSE;
    }
    now = SDL_GetTicksNS();
    if (!aurora_frame_lacks_pipelines()) {
        if (since != 0 && !gave_up) {
            skies_log(SKIES_LOG_INFO, "skies::vi", "tick %u: %u in-between pictures held back over %.2f s for shaders",
                      tick_frame, held, (double)(now - since) / 1e9);
        }
        since = 0;
        held = 0;
        gave_up = FALSE;
        return FALSE;
    }
    if (gave_up) {
        return FALSE;
    }
    if (since == 0) {
        since = now;
    } else if (now - since >= HOLD_LIMIT_NS) {
        gave_up = TRUE;
        skies_log(SKIES_LOG_WARNING, "skies::vi",
                  "tick %u: %u in-between pictures held back over %.0f s and a shader is still not ready; showing them without it",
                  tick_frame, held, (double)(now - since) / 1e9);
        return FALSE;
    }
    held++;
    return TRUE;
}

/* --fps: shows a replay of the tick, its motion placed by `motion` from the tick before
 * (0) to this one (1) and on ahead of it (--fps-lead, above 1), its colours by `looks`
 * (0 to 1). A replay that fails is not shown, and the tick's other replays are dropped; one
 * that lacks something is held back (hold_picture), and the tick's others still come.
 * Returns the host time the picture was made (before its present), or 0 when none was shown. */
static Uint64 show_picture(float motion, float looks) {
    BOOL shown;
    BOOL held;
    Uint64 start = SDL_GetTicksNS();
    Uint64 made;
    if (!skies_frame_rate_replayable()) {
        tick_replays = FALSE; /* the game freed more than is kept (frees=check: reused a block the tick drew from) */
        return 0;
    }
    if ((skies_live_step && !skies_vi_poll_events()) || !aurora_begin_frame()) {
        /* The live step answers the controller as it is now, so its events are read first. */
        tick_replays = FALSE; /* minimized or paused */
        return 0;
    }
    if (skies_slow_time_kind() == SLOW_NONE) {
        skies_frame_rate_before_picture(tick_pictures - 1, skies_frame_rate_pictures(), motion);
    }
    shown = aurora_replay_draw_at(motion, looks);
    held = shown && hold_picture(motion);
    if (shown && !held) {
        skies_soften_picture(); /* --soften */
        if (skies_slow_time_kind() == SLOW_NONE) {
            skies_capture_picture(tick_frame, tick_pictures); /* frame_<tick>_<k>.png */
        } else {
            skies_capture_frame(tick_frame);
        }
        skies_photo_screenshot_point(); /* F12 */
        skies_hold_picture_point();
    }
    skies_battle_buttons_draw();
    if (!skies_battle_bar_hides_pad()) {
        skies_touch_draw(); /* its pad would lie over the bar's buttons, and the turn it plays */
    }
    skies_dialogue_log_draw();
    skies_cheat_menu_draw();
    skies_live_battle_draw();
    skies_shader_notice_draw();
    skies_fps_counter_draw();
    skies_fast_forward_draw(); /* the battle toggle's notice: at speed 1 every picture shown is one of these */
    skies_spell_skip_draw();
    skies_save_state_draw();
    skies_photo_draw();
    made = SDL_GetTicksNS();
    aurora_end_frame_present(shown && !held);
    skies_frame_rate_picture(shown, made - start);
    if (!shown) {
        tick_replays = FALSE;
        return 0;
    }
    if (held) {
        return made; /* made in time, so the governor takes it for one */
    }
    skies_frame_rate_presented(tick_frame, tick_pictures);
    latency_shown(motion - 1.0f);
    return made;
}

/*
 * show_slow_step (port; --live-battles).
 * Game: none; a tick on which the fight stepped in slow time (src/features/live_battle/slow_time.c)
 *   has ended its frame hidden.
 * In: nothing.
 * Out: nothing.
 * Side effects: shows the tick's one picture, blended from the step before it under the tick's own
 *   camera, and keeps the tick for the ones after it. --fps adds no pictures here: at a tenth of
 *   the speed a tick's picture moves by a tenth of a step.
 * Confirmed: with slow_time.c.
 */
static void show_slow_step(void) {
    const float place = skies_slow_time_picture();
    float view[12];
    float far;
    if (skies_frame_rate_last_view(view, &far)) {
        aurora_replay_set_camera(view);
    }
    skies_slow_time_step_shown(show_picture(place, place) != 0);
    aurora_replay_set_camera(NULL);
    skies_frame_rate_rest();
    tick_hidden = FALSE;
    tick_replays = FALSE;
}

/* --fps: the nominal tick, two fields. */
#define TICK_NS (2 * base_field_ns)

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
 *   past its slot, and at the retrace how many never came. The slots count from the tick's
 *   first picture: the game has to run and draw the tick before that one, so from the frame's
 *   opening it is late in every tick once a slot is shorter than that work, while the
 *   pictures still come evenly.
 * Confirmed: Odin 2 Portal, 2026-12-17 (issue 1, build/thor-stutter/after; the --fps runs
 *   there, which share the slots). The slots from the first picture: Odin 3 Portal,
 *   2026-12-23, the world map at --fps 120 --quick-controls: from the frame's opening the
 *   governor went down to 2 a tick, though with govern=0 all 4,760 pictures of 40 s were one
 *   refresh apart.
 */
static void show_due_lead_picture(BOOL final) {
    int pictures = skies_frame_rate_pictures();
    float lead = skies_frame_rate_lead();
    float most = (float)(pictures - 1) / (float)pictures;
    Uint64 elapsed;
    float since;
    int due;
    Uint64 made;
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
        if (final && tick_pictures < pictures) {
            skies_frame_rate_picture_slot(0, pictures - tick_pictures); /* the rest never came */
        }
        return;
    }
    /* One at a time: a picture made late (the present before it waited for the retrace) is
     * still shown, rather than skipped, so a tick keeps its n pictures. */
    tick_pictures++;
    since = skies_frame_rate_slots() ? (float)(tick_pictures - 1) / (float)pictures : (float)elapsed / (float)TICK_NS;
    if (since > most) {
        since = most;
    }
    made = show_picture(lead + since, since);
    if (tick_pictures == 1) {
        lead_wait_ns = made > tick_start_ns ? made - tick_start_ns : 0;
    }
    if (made != 0) {
        Uint64 slot = tick_start_ns + lead_wait_ns + (Uint64)(tick_pictures - 1) * TICK_NS / (Uint64)pictures;
        skies_frame_rate_picture_slot(made > slot ? made - slot : 0, final ? pictures - tick_pictures : 0);
    }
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
    if (skies_stretch_active()) {
        return; /* its pictures are skies_stretch_show's */
    }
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
 * skies_window_shape (port; --widescreen turned on or off while playing).
 * Game: none.
 * In: wide, 16:9 or else 4:3.
 * Out: none.
 * Side effects: sizes the window, at the same height, and keeps it within its display.
 * Confirmed: see docs/launcher.md, "In the game".
 */
void skies_window_shape(int wide) {
    SDL_Window *window = aurora_get_window();
    int width, height;
    if (window == NULL || (SDL_GetWindowFlags(window) & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED)) != 0 ||
        !SDL_GetWindowSize(window, &width, &height) || (2 * width > 3 * height) == (wide != 0)) {
        return;
    }
    SDL_SetWindowSize(window, wide ? height * 16 / 9 : height * 4 / 3, height);
    SDL_SyncWindow(window);
    skies_window_fit_display();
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
    if (tick_hidden && skies_slow_time_kind() == SLOW_STEP) {
        show_slow_step();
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
        skies_trace_actors_frame(frames_presented);
        skies_events_frame(); /* --trace-events and the pilot's sensing (src/devtools/events.c) */
        skies_quick_doors_frame();
        skies_fast_forward_frame(); /* the next ticks' speed */
        trace_frame_time(frames_presented);
        skies_cheats_apply(frames_presented); /* before the retrace and the next frame run */
        skies_cheat_menu_frame();
        skies_easy_battles_frame();
        skies_scene_frame(); /* --scene: ends the run when the scene does */
        skies_save_anywhere_poll(frames_presented);
        skies_load_where_saved_poll(frames_presented);
        skies_unplaced_load_poll(frames_presented);
        skies_day_night_frame(); /* the world map's sky for the next frame */
        skies_ship_traffic_frame();
        skies_far_land_frame();
        skies_widescreen_frame(); /* the next frame's width */
        skies_sound_test_poll(frames_presented);
        skies_companion_frame(); /* the second screen's snapshot (src/features/companion) */
    }
    if (skies_photo_capturing()) {
        /* Photo mode (src/features/photo/photo_mode.cpp): the game stays here, its tick replayed
         * under the photo camera, until the player closes it. */
        skies_photo_hold(tick_hidden);
        skies_companion_drop_commands();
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
    {
        int stretched = skies_stretch_active();
        skies_stretch_show(tick_hidden);
        if (stretched) {
            tick_replays = FALSE;             /* its pictures have been shown */
            next_field = SDL_GetTicksNS(); /* and the time they took was the tick's */
        }
    }
    if (frame_limit != 0 && frames_presented >= frame_limit) {
        skies_log(SKIES_LOG_INFO, "skies::vi", "ran %u frames; stopping as --frames asked", frames_presented);
        skies_exit(0);
    }
    if (skies_audio_dump_finished()) {
        skies_log(SKIES_LOG_INFO, "skies::vi", "the audio dump is complete; stopping");
        skies_exit(0);
    }

    display_sync_update();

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
            if (until > SDL_GetTicksNS()) {
                pace_start_ns += (Uint64)sync_lock(until); /* from the next tick on */
            }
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
            next_field += (Uint64)sync_lock(next_field - field_ns);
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
        {
            Uint64 until = pace_frame();
            if (until != 0) {
                pace_start_ns += (Uint64)sync_lock(until);
            }
        }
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
    next_field += (Uint64)sync_lock(next_field - field_ns);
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
        if (skies_stretch_active()) {
            next_field = SDL_GetTicksNS(); /* the tick's wait is in skies_stretch_show */
            deliver_retraces();
        }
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

/* Save states (src/features/savestate): the retraces and the frame count. The host's clock
 * starts again from now. */
void skies_state_vi(SkiesState *state) {
    SKIES_STATE_VALUE(state, pre_retrace);
    SKIES_STATE_VALUE(state, post_retrace);
    SKIES_STATE_VALUE(state, retrace_count);
    SKIES_STATE_VALUE(state, polled_count);
    SKIES_STATE_VALUE(state, next_frame_buffer);
    SKIES_STATE_VALUE(state, current_frame_buffer);
    SKIES_STATE_VALUE(state, frames_presented);
    SKIES_STATE_VALUE(state, fast_next_field);
    SKIES_STATE_VALUE(state, polled_due);
    if (skies_state_loading(state)) {
        next_field = 0;
        pace_start_ns = 0;
    }
}

/*
 * skies_vi_restart_tick (port; save states, src/features/savestate).
 * Game: none; a state has just been loaded at the top of the main loop, where the next tick's frame is
 *   already open and nothing is drawn in it.
 * In: none.
 * Out: none.
 * Side effects: begins that tick again from the loaded state, for the 2.0 scene path, --fps and a live
 *   battle's slow time, with no tick before it: its pictures are blended with nothing of before the load. The display's clock
 *   (how a picture was last shown) goes on.
 * Confirmed: the development notes.
 */
void skies_vi_restart_tick(void) {
    int slow;
    if (!frame_open) {
        return;
    }
    skies_frame_rate_restart();
    slow = skies_slow_time_restart();
    skies_scene_frame_begin(frames_presented + 1);
    tick_replays = FALSE;
    next_field = 0; /* the retrace clock starts again from now */
    pace_start_ns = 0;
    if (skies_frame_rate_pictures() != 0 || slow == SLOW_STEP) { /* as pump_events has it */
        skies_frame_rate_tick_begin();
        tick_start_ns = SDL_GetTicksNS();
        tick_pictures = 0;
    }
}
