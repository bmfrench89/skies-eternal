/*
 * High frame rate (--fps and --fps-lead, docs/fps.md). Off
 * by default; a port enhancement with no console counterpart.
 *
 * The game ticks 29.97 times a second (one frame per two fields). With --fps=<n>, each
 * tick is drawn as usual but not shown; while the game waits for its next tick, aurora
 * decodes the tick's GX stream again n/30 times (the itsendymion/aurora fork's
 * aurora_replay_*), each time with every draw's matrices blended between the tick before
 * and this one, and those pictures are shown. The game itself runs exactly as without
 * the option. src/host/vi.c drives the pictures; this file holds the option, the
 * tunables and the counts.
 *
 * --fps shows the pictures behind the tick: from the tick before up to this one, so each
 * tick is seen in full a tick after it was drawn. --fps-lead shows them ahead
 * (docs/fps.md, option B): the tick itself as soon as it is drawn, then
 * the camera, models and scrolling textures carried on at the rate they moved between the
 * last two ticks (aurora_replay_draw_at), while colours and fades keep --fps's timing (a fade
 * is never guessed ahead).
 *
 * SKIES_FPS="name=value,..." sets the tunables: aurora's maxturn, jumprel, jumpabs,
 * cutmin, cutfraction, nearestmax, blend (0 shows the replays unblended, which must
 * look exactly like --fps off at 30), vertices (0 blends only matrices, not the
 * positions of CPU-transformed draws), rotation (0 blends matrices element by element,
 * so a turning thing shrinks halfway), rigid (how far from a rigid turn a position draw
 * may be and still turn along its arc; 0 never), rigidmin (degrees), colors (0 leaves
 * colours, fog and texture matrices unblended), colormax (a colour change bigger than
 * this, 1 being full intensity, is a switch and is not blended), texjump (a texture
 * matrix or stream texture coordinate that moves further than this, in texture widths,
 * jumped), uvs (0 leaves texture coordinates in the stream unblended), crossfade (1 draws
 * an additive flipbook's previous cell fading out under its new one; off by default),
 * items (0 pairs the 2.0 scene's draws by looks too, not by which item they are of),
 * paircamera (0 weighs pairs on screen only, not also as if the previous draw had stood still
 * while the camera moved), pairorder (1 pairs what the alignment leaves in draw order, not
 * nearest pairs first), resync (0 ends a run of paired draws at the first inserted draw; with
 * paircamera=0 and pairorder=1, the pairing before 2026-12-07), stillworld, stillworldtol,
 * samematerial, screenpairs, screenjump, worldjump, worldjumpradius, snapturn, snapjoin,
 * texswap, runmotion, runfromstill, farcamera, seams, camerascrew, cutturn, cutturnratio and
 * cutturnmax (stillworld, samematerial, screenpairs, worldjump, snapturn, snapjoin, texswap,
 * runmotion, runfromstill, farcamera, seams, camerascrew and cutturn at 0 turn their rule off;
 * the development notes, "Pairs that agree on how they look", and "Camera cuts"),
 * byname (0 pairs what the game names as if it had no name), crossed (1 logs each tick how many
 * named draws are paired with another thing's: the replay suite's check)
 * and debug (1 logs a summary,
 * 2 or more also each record and its partner every debug-1 ticks, 3 or more each position
 * draw and its partner every tick; the port's debugfrom=<tick> and debugto=<tick> keep it to
 * those ticks),
 * and the port's own:
 *   frees=copy|check|skip|replay
 *                      a game heap block freed while the tick can still be replayed
 *                      (during its GX stream, or while its pictures are shown) is copied
 *                      when the stream may have read it (arrays, textures, TLUTs), and the
 *                      replays read the copy where the tick's own decode read the block
 *                      (copy, the default: aurora_replay_set_freed). check, the default before
 *                      2026-12-22, makes a picture only while every such block still holds
 *                      the bytes it held when freed. skip shows any tick that freed
 *                      memory as it is; replay never looks (a replay may read reused memory)
 *   govern=0           keeps the asked pictures a tick even when they slow the game
 *                      (govern_tick, on by default: drops pictures a GPU can't make in time)
 *   stats=<ticks>      log the counts every this many ticks (default 600, 0 never)
 *   fixed=1            every picture is made, at blend k/n, whatever the time: for
 *                      --capture runs, whose captures make ticks late
 *   names=0|1|2        the see-through things the game names for the pairing (named_owner): none,
 *                      the listed effects (the default), or all, to compare
 *   askrate=0          Android is not asked for the rate (ask_android_rate): a test of a
 *                      panel that keeps its own rate, as some handhelds may
 *   slots=0|1          1 blends each picture by the display slot it fills (picture k of n
 *                      at k/n), 0 by the time it was made; default 1 where Android took
 *                      the rate request (the panel then shows one picture a refresh, evenly,
 *                      however unevenly they were made: skies_frame_rate_slots), else 0
 *   lead=<0..1>        --fps-lead only: how far ahead of the tick, in ticks (default 1:
 *                      the tick is shown as soon as it is drawn; 0 is --fps's timing)
 *   live=1             --fps-lead only: the world map's ship and the camera behind it are
 *                      shown where the next tick would put them with the stick as it is now
 *                      (src/features/graphics/live_step.c, which also has liveahead= and
 *                      livecheck=); turns aurora's camera=1 on
 *   viewtest=<degrees> draws every picture's 3D scene from the tick's camera turned this
 *                      far about its up axis (0: the tick's own camera, which must leave the
 *                      pictures exactly as they are): a check of aurora_replay_set_camera
 *   hidetask=<callback> leaves out of every picture the draws of the tasks with this
 *                      callback, by name (motscpt_route_task) or host address (0x..., as tasks=
 *                      logs it; good for one run only): a check of the task marks
 *   tasks=<ticks>      every this many ticks, logs the last tick's tasks that drew: callback
 *                      address (and name, where the platform can say), draws, and with aurora's
 *                      facecheck=1 how many small flat ones stood square to the camera with no
 *                      mark that says they were turned (docs/photo-mode.md)
 *   facing=0           photo mode leaves the flat pictures the game turned toward its camera as
 *                      they were drawn (src/features/graphics/facing.c), for comparing; 2 logs
 *                      the tasks that turn some, and where the nearest is
 *   slow=<ms>          logs each tick whose work for its pictures took longer than this: the
 *                      rest of its stream decoded at its close, its hidden frame ended (where
 *                      aurora pairs its draws with the tick before's), and its pictures made,
 *                      each before its present (off by default; tools/regress/regress.py --fps
 *                      sets it, the development notes, "High frame rate")
 *   slowtick=<ms>      (fork) logs each tick that lasted longer than this from its frame's
 *                      opening to the next's: the game's own part (to its stream's close), the
 *                      close, the hidden frame, the pictures before their presents, and the
 *                      rest (waits for the retrace and the pictures' times, and the presents)
 *   presents=1         logs the host time each picture was presented (its tick, which of the
 *                      tick's pictures, or 0 for a tick shown as it is), to count uneven ones
 *   from=<tick>        no pictures before this tick (counted as --frames and --capture count):
 *                      the ticks before are shown as they are, and none keeps its stream but
 *                      the one before it, so a scan reaches a late stretch at full speed
 *
 * Views and tasks (docs/fps.md, step 2) are marked in each tick's stream
 * whenever the option is on: the camera where render_camera_look_through loads it, and the task whose
 * callback is running (task_run_scheduler_pass, task_run_deferred_queue), or whose display list is called
 * (translucent lists, recorded by a task and called after the task pass). Nothing uses
 * them by default; aurora's camera=1 (the camera blended on its own, the scene in world
 * space) and the tunables above do.
 */

/* dladdr (tasks=) needs it on glibc; before any system header. */
#if !defined(_WIN32) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif

#include "../savestate/save_state.h"
#include "draw_names.h"
#include "../../host/platform.h"
#include "../../game/include/render_state.h"
#include "../../game/include/scene_hooks.h"

#include <stdbool.h>

#include <aurora/aurora.h>
#include <aurora/gfx.h>

#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_video.h>

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#if !defined(_WIN32)
#include <dlfcn.h>
#endif

#define MODULE "skies::fps"

static int pictures; /* pictures a tick; 0 when the option is off */
static int photo_tick; /* photo mode's tick (skies_frame_rate_photo_tick): kept with or without the option */
static int facing_off; /* SKIES_FPS=facing=0: photo mode leaves what faced the game's camera as it was */
static int photo_replay; /* replay turned on for photo mode alone (the option is off) */
static int tunables_read;
enum { FREES_COPY, FREES_CHECK, FREES_SKIP, FREES_REPLAY };
static int frees_policy = FREES_COPY;
static unsigned int stats_every = 600;
static int fixed; /* every picture at blend k/n, whatever the time (for captures) */
static int ahead;  /* --fps-lead */
static float lead = 1.0f; /* SKIES_FPS=lead: how far ahead, in ticks, under --fps-lead */
/* --quick-controls: whether it was asked for, whether it is on and is to be from the next tick on, and
 * what --fps or --fps-lead asked for, shown while it is off. */
static int quick, quick_on, quick_wanted;
static int ahead_without;
static float lead_without;

/* The governor (skies_frame_rate_tick_begin): the pictures a tick asked for, and how the
 * ticks have kept time at the current count. */
static int asked;          /* the option's pictures a tick; `pictures` is what is made now */
static int match_display;  /* --fps display: the count is set from the display's refresh */
static int govern = 1;     /* SKIES_FPS=govern=0 keeps the asked count however slow */
static int slots_tunable = -1; /* SKIES_FPS=slots, -1 when not given */
static int rate_asked;         /* Android took ask_android_rate's request */
static int ask_rate = 1;       /* SKIES_FPS=askrate=0: Android is not asked for the rate (a test of a panel that ignores it) */
static int pictures_came_late; /* the tick's in-between pictures missed their refresh */
static unsigned int pictures_late; /* in-between pictures made too late, or skipped (counts) */
static double blend_sum;           /* --fps: the in-between pictures' blends (counts) */
static float blend_min = 1.0f, blend_max;
static unsigned int blend_count;
#define TICK_NS 33366700ull /* a tick: two fields, 1/29.97 s */
#define GOVERN_WINDOW 30   /* ticks a verdict looks back over */
static unsigned long long govern_last_open;
static unsigned char govern_late[GOVERN_WINDOW];
static unsigned char govern_late_pictures[GOVERN_WINDOW];
static unsigned long long govern_ns[GOVERN_WINDOW];
static unsigned int govern_ticks;    /* ticks at the current count */
#define GOVERN_WAIT 300    /* ticks to wait before trying one more picture, at first */
#define GOVERN_WAIT_HELD 60 /* and when the count had held for longer than that: a view that passes */
static unsigned int govern_wait = GOVERN_WAIT;
static int govern_raised;            /* the last change was a raise */

/* Views and tasks. */
static float last_view[12]; /* the tick's last camera marked */
static float last_far;      /* the far plane's distance when it was marked */
static int have_view;
static int view_test;       /* SKIES_FPS=viewtest given */
static float view_test_degrees;
static unsigned long long hide_callback; /* SKIES_FPS=hidetask */
static unsigned int tasks_every;         /* SKIES_FPS=tasks */
static float debug_level;                /* SKIES_FPS=debug, for debugfrom/debugto */
static unsigned int debug_from, debug_to; /* SKIES_FPS=debugfrom/debugto: the ticks debug logs */
static void *current_task;
#define TASKS_MAX 1024
static struct {
    void *task;
    void *callback;
} tasks_seen[TASKS_MAX]; /* the tick's tasks, in the order first run */
static int tasks_seen_count;
/* Display lists recorded in the tick, by the task that recorded them. */
#define LISTS_MAX 1024
static struct {
    const void *list;
    void *task;
    uint32_t item;
    uint32_t order; /* and its place in what the item draws */
    const void *body; /* the body it was recorded in (skies_frame_rate_body), NULL none */
    void *owner;   /* the task, or the child it was running (effect_particles_run) */
    uint64_t name; /* of what the list draws, 0 none (draw_names.h) */
    unsigned int part; /* ... and which part of it (skies_frame_rate_part) */
} lists[LISTS_MAX];
static const void *current_body;
static int lists_count;
static uint32_t current_item;  /* the scene item being drawn (skies_frame_rate_item), 0 none */
static const void *current_part; /* the model of it being drawn (skies_scene_part), NULL none */
static uint32_t current_order;   /* that model's place among what the item draws */
static uint32_t orders;          /* places given out in the item so far */
int skies_scene_parts;           /* an item of a kept tick is being drawn */
extern void skies_gx_end(void);  /* src/sdk/gx_draw.c */
static void *item_outer_task;  /* and the task to put back after it */
static int list_open = -1; /* the list being recorded, the last begun */
static DrawLives lives;
static void *current_child;
static unsigned int named_part;
static int names_mode = 1; /* SKIES_FPS=names: 0 none, 1 the effects listed at named_owner, 2 everything (to compare) */
static SkiesStepClock step_clock;

/* Counts since the last log. */
static unsigned int ticks;
static unsigned int ticks_replayed;
static unsigned int ticks_freed;
static unsigned int ticks_cut;
static unsigned int ticks_freed_unchanged; /* freed blocks, all unchanged: replayed */
static unsigned int ticks_freed_copied;   /* freed blocks it may have read, reused by its close; a replay need not have read a copy */
static unsigned int ticks_overflowed;     /* freed more than FREED_MAX blocks or FREED_BYTES_MAX bytes */
static unsigned int pictures_reused;      /* pictures dropped: a freed block was reused */
static unsigned int freed_total;          /* blocks aurora was handed, freed during ticks' streams */
static unsigned int freed_read;           /* of those, ones the stream read */
static unsigned int pictures_shown;
static unsigned int pictures_failed;
static unsigned long long picture_ns_total; /* host time making the shown pictures */
static unsigned long long picture_ns_max;
static unsigned int work_ticks;            /* ticks that kept their stream */
static unsigned long long work_ns_total;    /* their work for pictures (tick_work_ns) */
static unsigned long long work_ns_max;
static int log_presents;                   /* SKIES_FPS=presents */
static unsigned int slow_ms;               /* SKIES_FPS=slow: log a tick whose work took longer */
static unsigned int slow_tick_ms;          /* SKIES_FPS=slowtick: log a tick that lasted longer */
static unsigned long long tick_open_ns;    /* host time the tick's frame opened */
static unsigned long long tick_game_ns;    /* ... to its stream's close */
static unsigned int from_tick;             /* SKIES_FPS=from: no pictures before this tick */

/* The tick's work for its pictures (SKIES_FPS=slow), host time: closing its stream, ending its
 * hidden frame, and making its pictures before each present. */
static unsigned int tick_number;
static unsigned long long tick_close_ns;
static unsigned long long tick_hidden_ns;
static unsigned long long tick_pictures_ns;
static int tick_pictures_made;
static int tick_kept; /* the tick kept its stream (skies_frame_rate_tick_begin) */

/* The tick being drawn. */
static int copied;
static int tick_live; /* from the tick's frame opening until its last picture */
static int tick_open; /* from the tick's frame opening until its stream is closed */
static unsigned int skipped_before; /* aurora's count of ticks it can't replay, as this one opened */

/* Blocks freed while tick_live that aurora was handed since the tick opened (or had bound
 * then), with a copy of their bytes as freed. A tick that frees more than this many such
 * blocks or bytes is shown as it is (a scene change). */
#define FREED_MAX 512
#define FREED_BYTES_MAX (16u << 20)
static struct {
    const unsigned char *block;
    unsigned int size;
    size_t offset;
    size_t position; /* where the tick's stream stood (aurora_replay_position) */
    int read; /* the tick's GX stream read it (aurora_replay_reads), once the tick closes */
} freed[FREED_MAX];
static int freed_count;
static int freed_overflow;
static unsigned char *freed_bytes;
static size_t freed_used;
static size_t freed_capacity;
static unsigned int freed_mark; /* skies_gx_hand_mark as the tick opened */

#if defined(__has_feature)
#if __has_feature(address_sanitizer)
#define UNSANITIZED __attribute__((no_sanitize("address"), no_builtin))
#endif
#endif
#ifndef UNSANITIZED
#define UNSANITIZED
#endif

/* Byte copies and compares of freed blocks, which AddressSanitizer builds poison
 * (src/game/include/heap.h); no library calls, whose interceptors would report them. */
UNSANITIZED static void copy_bytes(unsigned char *to, const unsigned char *from, size_t size) {
    for (size_t i = 0; i < size; i++) {
        to[i] = from[i];
    }
}

UNSANITIZED static int same_bytes(const unsigned char *a, const unsigned char *b, size_t size) {
    size_t i = 0;
    for (; i + 8 <= size; i += 8) {
        unsigned long long x, y;
        __builtin_memcpy(&x, a + i, 8);
        __builtin_memcpy(&y, b + i, 8);
        if (x != y) {
            return 0;
        }
    }
    for (; i < size; i++) {
        if (a[i] != b[i]) {
            return 0;
        }
    }
    return 1;
}

static int set_tunable(const char *name, const char *value) {
    if (strcmp(name, "frees") == 0) {
        if (strcmp(value, "copy") == 0) {
            frees_policy = FREES_COPY;
        } else if (strcmp(value, "check") == 0) {
            frees_policy = FREES_CHECK;
        } else if (strcmp(value, "skip") == 0) {
            frees_policy = FREES_SKIP;
        } else if (strcmp(value, "replay") == 0) {
            frees_policy = FREES_REPLAY;
        } else {
            return 0;
        }
        return 1;
    }
    if (strcmp(name, "fixed") == 0) {
        fixed = atoi(value) != 0;
        return 1;
    }
    if (strcmp(name, "govern") == 0) {
        govern = atoi(value) != 0;
        return 1;
    }
    if (strcmp(name, "askrate") == 0) {
        ask_rate = atoi(value) != 0;
        return 1;
    }
    if (strcmp(name, "slots") == 0) {
        slots_tunable = atoi(value) != 0;
        return 1;
    }
    if (strcmp(name, "stats") == 0) {
        stats_every = (unsigned int)strtoul(value, NULL, 10);
        return 1;
    }
    if (strcmp(name, "slow") == 0) {
        slow_ms = (unsigned int)strtoul(value, NULL, 10);
        return 1;
    }
    if (strcmp(name, "slowtick") == 0) {
        slow_tick_ms = (unsigned int)strtoul(value, NULL, 10);
        return 1;
    }
    if (strcmp(name, "presents") == 0) {
        log_presents = atoi(value) != 0;
        return 1;
    }
    if (strcmp(name, "from") == 0) {
        from_tick = (unsigned int)strtoul(value, NULL, 10);
        return 1;
    }
    if (strcmp(name, "lead") == 0) {
        lead = (float)atof(value);
        lead = lead < 0.0f ? 0.0f : lead > 1.0f ? 1.0f : lead;
        return 1;
    }
    if (strcmp(name, "viewtest") == 0) {
        view_test = 1;
        view_test_degrees = (float)atof(value);
        return 1;
    }
    if (strcmp(name, "hidetask") == 0) {
        /* By name (motscpt_route_task) or by 0x address; an address holds only within one run
         * (macOS moves the program each launch). */
        if (value[0] == '0' && (value[1] == 'x' || value[1] == 'X')) {
            hide_callback = strtoull(value, NULL, 16);
            return 1;
        }
#if !defined(_WIN32)
        hide_callback = (unsigned long long)(uintptr_t)dlsym(RTLD_DEFAULT, value);
#endif
        if (hide_callback == 0) {
            skies_log(SKIES_LOG_ERROR, MODULE, "hidetask=%s: no such function (give a name or 0x<address>)", value);
        }
        return 1;
    }
    if (strcmp(name, "facing") == 0) {
        facing_off = atoi(value) == 0;
        skies_facing_log = atoi(value) > 1;
        return 1;
    }
    if (strcmp(name, "names") == 0) {
        names_mode = atoi(value);
        return 1;
    }
    if (strcmp(name, "tasks") == 0) {
        tasks_every = (unsigned int)strtoul(value, NULL, 10);
        return 1;
    }
    if (strcmp(name, "debugfrom") == 0 || strcmp(name, "debugto") == 0) {
        *(name[5] == 'f' ? &debug_from : &debug_to) = (unsigned int)strtoul(value, NULL, 10);
        return 1;
    }
    if (strcmp(name, "debug") == 0) {
        debug_level = (float)atof(value);
    }
    return skies_live_tunable(name, (float)atof(value)) || aurora_replay_set_tunable(name, (float)atof(value));
}

static void read_tunables(void) {
    const char *env = getenv("SKIES_FPS");
    char item[128];
    const char *start = env;
    tunables_read = 1;
    if (env == NULL) {
        return;
    }
    while (*start != '\0') {
        const char *end = strchr(start, ',');
        size_t length = end != NULL ? (size_t)(end - start) : strlen(start);
        char *equals;
        if (length >= sizeof(item)) {
            length = sizeof(item) - 1;
        }
        memcpy(item, start, length);
        item[length] = '\0';
        equals = strchr(item, '=');
        if (equals == NULL || (*equals = '\0', !set_tunable(item, equals + 1))) {
            skies_log(SKIES_LOG_WARNING, MODULE, "SKIES_FPS: ignored %s", item);
        }
        if (end == NULL) {
            break;
        }
        start = end + 1;
    }
}

/*
 * skies_quick_controls_enable, _get, _set (port; --quick-controls: src/app/main.c and the cheats
 *   menu's Tools page).
 * Game: none.
 * In: enable: none, before skies_frame_rate_configure. set: whether to have it on.
 * Out: get: whether it is on, or is about to be; -1 when it was not asked for or there are no
 *   pictures between ticks.
 * Side effects: on, the pictures are ahead of the tick (--fps-lead) and what the player steers
 *   answers the stick between ticks (SKIES_FPS=live=1, live_step.c); off, they are as --fps or
 *   --fps-lead alone shows them. A change waits for the next tick to begin, so that no tick is
 *   shown both ways.
 * Confirmed: Mac, 2026-12-23, at --fps 120, switched off and on from the menu on the world map
 *   and on foot: the random stream, positions and cards as without the option. Odin 3 Portal,
 *   the same day: 120 pictures a second and 30 ticks at sea and in a town, on and off.
 */
void skies_quick_controls_enable(int on) { quick = on; }
int skies_quick_controls_get(void) { return quick && pictures != 0 ? quick_wanted : -1; }
void skies_quick_controls_set(int on) { quick_wanted = on != 0; }

static void quick_controls_apply(void) {
    if (!quick || quick_on == quick_wanted) {
        return;
    }
    quick_on = quick_wanted;
    ahead = quick_on ? 1 : ahead_without;
    lead = quick_on ? 1.0f : lead_without;
    skies_live_tunable("live", quick_on ? 1.0f : 0.0f);
    if (!quick_on) {
        aurora_replay_set_camera(NULL); /* the last live picture's */
    }
    skies_log(SKIES_LOG_INFO, MODULE, "quicker controls %s", quick_on ? "on" : "off");
}

/*
 * skies_frame_rate_configure (port; --fps and --fps-lead, src/app/main.c).
 * Game: none.
 * In: the pictures per second asked for, as text ("120"); whether the run is --fast
 *   without --pace or --pace-after-replay; whether the option is --fps-lead (pictures
 *   ahead of the tick) rather than --fps (behind it).
 * Out: 1, or 0 having logged why the value is not a rate.
 * Side effects: turns aurora's replay on with a whole number of pictures a tick (the
 *   rate over 29.97, rounded, at least 2), or leaves it off, logged, where it cannot
 *   work: under --fast without --pace (no real time to fill) unless SKIES_FPS has
 *   fixed=1 (every picture made at blend k/n, so a full-speed scan replays every tick).
 *   --cel-shade's outlines and --bloom, drawn outside the GX stream, mark their place in
 *   it (aurora_replay_mark), so each replay draws them again over its own picture.
 *   Reads SKIES_FPS first. --capture still
 *   saves each tick's own frame, and with --fps each of its pictures too
 *   (frame_<n>_<k>.png).
 * Confirmed: Mac runs 2026-11-15 (docs/fps.md, prototype results;
 *   fixed=1 under --fast: the texture-coordinate scans of the opening and s35).
 */
int skies_frame_rate_configure(const char *value, int fast, int lead_option) {
    const char *option = lead_option ? "--fps-lead" : "--fps";
    char *end;
    double rate;
    /* display: as many as the display refreshes, set once the window is on one
     * (skies_frame_rate_fit_display); 60 until then. */
    match_display = strcmp(value, "display") == 0;
    rate = match_display ? 60.0 : strtod(value, &end);
    if (!match_display && (end == value || *end != '\0' || rate < 30.0 || rate > 480.0)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s=%s: expected pictures per second, 30 to 480", option, value);
        return 0;
    }
    pictures = (int)(rate / 29.97 + 0.5);
    if (pictures < 2) {
        skies_log(SKIES_LOG_INFO, MODULE, "%s=%s is the game's own rate; nothing to add", option, value);
        pictures = 0;
        return 1;
    }
    ahead = lead_option;
    asked = pictures;
    govern_last_open = 0; /* skies_frame_rate_plain_tick counted until now */
    govern_ticks = 0;
    read_tunables();
    /* SKIES_FPS=fixed=1 makes every picture whatever the time, so it can run at full speed
     * (a scan of a route's replays). */
    if (fast && !fixed) {
        skies_log(SKIES_LOG_WARNING, MODULE, "%s is off under --fast without --pace, which runs as fast as it can",
                  option);
        pictures = 0;
        return 1;
    }
    aurora_replay_enable(true);
    if (quick) {
        ahead_without = ahead;
        lead_without = lead;
        quick_wanted = 1;
        quick_controls_apply();
    }
    if (skies_live_step && !ahead) {
        skies_log(SKIES_LOG_WARNING, MODULE, "SKIES_FPS: live=1 needs --fps-lead; ignored");
        skies_live_tunable("live", 0.0f);
    }
    if (skies_live_step) {
        lead = 1.0f; /* the pictures start from the tick itself */
        skies_log(SKIES_LOG_INFO, MODULE, "the live step is on: the world map's ship and camera answer between ticks");
    }
    if (ahead) {
        skies_log(SKIES_LOG_INFO, MODULE, "--fps-lead: pictures %.2f of a tick ahead of where --fps shows them", lead);
    }
    skies_log(SKIES_LOG_INFO, MODULE, "%d pictures a game tick (%.0f a second); ticks that free memory are %s",
              pictures, pictures * 29.97,
              frees_policy == FREES_REPLAY ? "replayed"
              : frees_policy == FREES_SKIP ? "shown as they are"
              : frees_policy == FREES_CHECK ? "replayed while the freed blocks are unchanged"
                                           : "replayed from copies of the freed blocks");
    return 1;
}

/*
 * skies_frame_rate_off (port; the launcher's options in the game).
 * Game: none; between two ticks.
 * In: none.
 * Out: none.
 * Side effects: no more pictures between ticks: aurora stops keeping the ticks' streams, and the
 *   quicker controls and what they changed go too. skies_frame_rate_configure turns it on again.
 */
void skies_frame_rate_off(void) {
    if (quick_on) {
        quick_wanted = 0;
        quick_controls_apply();
    }
    skies_live_restart();
    if (pictures != 0 && !photo_replay) {
        aurora_replay_enable(false);
    }
    pictures = asked = 0;
    ahead = match_display = rate_asked = 0;
    lead = 1.0f;
    tick_kept = tick_live = tick_open = 0;
    govern_last_open = 0;
    govern_ticks = 0;
}

#ifdef __ANDROID__
static void *asked_window; /* (fork) the Android window the rate was last asked for */

static void *android_window(SDL_Window *window) {
    return SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_ANDROID_WINDOW_POINTER, NULL);
}

/* Android shows an app at the rate it picks for it (often 60 on a 120 Hz panel, such as the
 * Odin 2 Portal's) unless the app's surface asks for one: ANativeWindow_setFrameRate (API
 * 30, looked up since the app runs from API 28). Returns whether the request was made. */
static int ask_android_rate(SDL_Window *window, float rate) {
    typedef int32_t (*SetFrameRate)(void *window, float rate, int8_t compatibility);
    void *native = android_window(window);
    /* libandroid.so is not in the default lookup scope of an app's library (the Odin, Android
     * 13, found no symbol through RTLD_DEFAULT), so open it by name. */
    void *android = dlopen("libandroid.so", RTLD_NOW);
    SetFrameRate set = (SetFrameRate)dlsym(android != NULL ? android : RTLD_DEFAULT, "ANativeWindow_setFrameRate");
    int32_t result;
    asked_window = native;
    if (native == NULL || set == NULL) {
        skies_log(SKIES_LOG_WARNING, MODULE, "could not ask Android for %.0f pictures a second (%s)", rate,
                  native == NULL ? "no surface" : "needs Android 11");
        return 0;
    }
    result = set(native, rate, 0 /* ANATIVEWINDOW_FRAME_RATE_COMPATIBILITY_DEFAULT */);
    skies_log(result == 0 ? SKIES_LOG_INFO : SKIES_LOG_WARNING, MODULE, "asked Android for %.0f pictures a second%s",
              rate, result == 0 ? "" : ": refused");
    return result == 0;
}
#endif

/* --fps display: the pictures a tick that a display refreshing `refresh` times a second shows,
 * in whole pictures (aurora's replay makes a whole number a tick), within about 5% of it: 2 at
 * 60 Hz, 4 at 120, 5 at 144 or 165, 8 at 240. 2 when the display does not say. */
static void set_display_count(float refresh) {
    int count = refresh > 0.0f ? (int)(refresh * 1.05f / 29.97f) : 2;
    if (count < 2) {
        count = 2;
    }
    if (count > 16) {
        count = 16;
    }
    pictures = asked = count;
    skies_log(SKIES_LOG_INFO, MODULE, "--fps display: the display refreshes %.0f times a second: %d pictures a tick "
              "(%.0f a second)", refresh, pictures, pictures * 29.97);
}

/*
 * skies_frame_rate_fit_display (port; --fps and --fps-lead).
 * Game: none.
 * In: none. Reads the display the game's window is on (SDL's current mode).
 * Out: nothing.
 * Side effects: on Android, asks the system to show the window at the option's rate
 *   (ask_android_rate), and notes whether it took the request (skies_frame_rate_slots then
 *   blends the in-between pictures by slot). Elsewhere, lowers the pictures a tick to what the display can show,
 *   when the asked rate is more than about 5% above its refresh, and logs it: every
 *   picture's present waits for the display, so on a 60 Hz screen --fps 120's four
 *   pictures a tick take four refreshes, 67 ms for a 33 ms tick, and the game runs at about
 *   half speed. (On Android SDL's refresh is the rate the system picked before the request,
 *   so it is not a limit there.) Nothing under SKIES_FPS=fixed=1 (captures make every
 *   picture whatever the time), when the option is off, or when the display does not say
 *   its refresh.
 *   Under --fps display, sets the count from the refresh instead (set_display_count; on
 *   Android from the fastest mode the display has, which it then asks for).
 * Confirmed: Odin 2 Portal, Android 13, 2026-11-23: logs "asked Android for 120 pictures a
 *   second". Before libandroid.so was opened by name the lookup through RTLD_DEFAULT found
 *   nothing and the game logged "needs Android 11"; the panel stayed at 120 Hz only because
 *   the system had it there already. --fps display on the Mac's 120 Hz display, 2026-12-20:
 *   logs "the display refreshes 120 times a second: 4 pictures a tick (120 a second)".
 */
void skies_frame_rate_fit_display(void) {
    SDL_Window *window;
    const SDL_DisplayMode *mode;
    float refresh;
    int fit;
    if (pictures == 0 || fixed) {
        return;
    }
    window = aurora_get_window();
    if (window == NULL) {
        return;
    }
#ifdef __ANDROID__
    if (match_display) {
        /* SDL's current mode is the rate Android picked for the app (often 60 on a 120 Hz
         * panel), so take the fastest the display offers, which the request below asks for. */
        int count = 0;
        float fastest = 0.0f;
        SDL_DisplayMode **modes = SDL_GetFullscreenDisplayModes(SDL_GetDisplayForWindow(window), &count);
        for (int i = 0; modes != NULL && i < count; ++i) {
            if (modes[i]->refresh_rate > fastest) {
                fastest = modes[i]->refresh_rate;
            }
        }
        SDL_free(modes);
        set_display_count(fastest);
    }
    rate_asked = ask_rate ? ask_android_rate(window, (float)pictures * 30.0f) : 0;
    if (skies_frame_rate_slots()) {
        skies_log(SKIES_LOG_INFO, MODULE, "in-between pictures blended by the refresh they are shown in");
    }
    return;
#endif
    mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
    refresh = mode != NULL ? mode->refresh_rate : 0.0f;
    if (match_display) {
        set_display_count(refresh);
        return;
    }
    if (refresh <= 0.0f || pictures * 29.97f <= refresh * 1.05f) {
        return;
    }
    fit = (int)(refresh * 1.05f / 29.97f);
    skies_log(SKIES_LOG_WARNING, MODULE,
              "the display refreshes %.0f times a second, so %.0f pictures a second would slow the game (each "
              "waits for a refresh): %s",
              refresh, pictures * 29.97, fit >= 2 ? "showing fewer" : "smooth motion is off");
    pictures = fit >= 2 ? fit : 0;
    asked = pictures;
    if (pictures == 0) {
        aurora_replay_enable(false);
    } else {
        skies_log(SKIES_LOG_INFO, MODULE, "%d pictures a game tick (%.0f a second)", pictures, pictures * 29.97);
    }
}

/* A tick's frame opens (fork; src/host/vi.c). Android gives the app another window each time it
 * is opened again, and at times as the screen turns, and nobody has asked that one for a rate,
 * so this asks again. `back` says that the app was away since the last tick's frame; the window
 * itself is compared too, as Android can change it between two frames without a word. (A new one
 * can have an old one's address, so comparing alone would not do.) The frame that has just
 * opened keeps the window: aurora's surface holds it, so it cannot go while it is asked. */
void skies_frame_rate_window(int back) {
#ifdef __ANDROID__
    SDL_Window *window = aurora_get_window();
    if (pictures != 0 && !fixed && ask_rate && window != NULL && (back || android_window(window) != asked_window)) {
        rate_asked = ask_android_rate(window, (float)asked * 30.0f);
    }
#else
    (void)back;
#endif
}

int skies_frame_rate_pictures(void) { return pictures; }

/* Whether this tick's views, tasks and frees are noted: under the option, or photo mode's tick. */
int skies_frame_rate_marking(void) { return pictures != 0 || photo_tick; }

/*
 * skies_frame_rate_photo_tick (port; photo mode, src/features/photo/photo_mode.cpp).
 * Game: none.
 * In: on, whether the tick about to open is photo mode's (1), or photo mode is done with it (0).
 * Out: nothing.
 * Side effects: on, the tick is kept for replays as --fps keeps one (skies_frame_rate_tick_begin
 *   to skies_frame_rate_tick_close), with its views, tasks and frees noted, and replayable at
 *   its close whatever the option's pictures; without --fps, turns aurora's replay on for it
 *   and reads SKIES_FPS (tasks= logs the tick's tasks). Off, and without --fps, turns aurora's
 *   replay off again, freeing what it kept.
 * Confirmed: not yet run.
 */
void skies_frame_rate_photo_tick(int on) {
    photo_tick = on;
    if (on && pictures == 0 && !photo_replay) {
        if (!tunables_read) {
            read_tunables();
        }
        aurora_replay_enable(true);
        photo_replay = 1;
    } else if (!on && photo_replay) {
        aurora_replay_enable(false);
        photo_replay = 0;
    }
}

/*
 * skies_frame_rate_slots (port; --fps and --fps-lead, src/host/vi.c).
 * Game: none.
 * In: none. Reads SKIES_FPS=slots and whether Android took the rate request.
 * Out: 1 when each in-between picture is blended by the display slot it fills (picture k of
 *   n at k/n of the tick), 0 when by the time it was made.
 * Side effects: none.
 * Confirmed: Odin 2 Portal, --fps 60, Alfonso's bridge (issue 1, an AYN Thor Pro, 2026-12-17,
 *   build/thor-stutter). The tick's own work (closing its stream, pairing its draws) took
 *   17 ms before the in-between picture could be made, so it was blended at 0.56 on average
 *   (up to 0.76) while Android, once asked, showed every picture 16.8 ms apart (every other
 *   refresh of the 120 Hz panel). By slot it is blended at 0.5. On by default
 *   only where the rate request was taken (a panel left at another rate shows pictures when
 *   they are made, so the time made is where they are seen).
 */
int skies_frame_rate_slots(void) { return slots_tunable >= 0 ? slots_tunable : rate_asked; }

/*
 * skies_frame_rate_picture_slot (port; --fps and --fps-lead, src/host/vi.c).
 * Game: none.
 * In: how long after its slot (picture k of n: k/n of a tick after the tick's frame opened)
 *   an in-between picture was made, in ns (0 when on time or early); how many slots before
 *   it the tick skipped (made no picture for).
 * Out: nothing.
 * Side effects: marks the tick's pictures late for govern_tick when the picture was made
 *   more than a slot (a tick over the pictures a tick) after its slot, so it could not be
 *   shown in its own refresh, or when slots were skipped; counts them for the stats line.
 * Confirmed: Odin 2 Portal, 2026-12-17 (build/thor-stutter/after): on Alfonso's bridge at
 *   --fps 60 the in-between picture is made about 8 ms after its 16.7 ms slot, which is on
 *   time for its refresh, so the governor keeps 2 a tick.
 */
void skies_frame_rate_picture_slot(unsigned long long late_ns, int skipped) {
    if (pictures < 2) {
        return;
    }
    if (skipped > 0 || late_ns > TICK_NS / (unsigned long long)pictures) {
        pictures_came_late = 1;
        pictures_late += (unsigned int)(skipped > 0 ? skipped : 0) + (late_ns > TICK_NS / (unsigned long long)pictures);
    }
}

/* Fast-forward (docs/fast-forward.md) is running the game faster than real time. */
static int fast_forward;

/*
 * skies_frame_rate_fast_forward (port; --fps with fast-forward).
 * Game: none.
 * In: on, whether the game now runs faster than real time (skies_game_speed).
 * Out: none.
 * Side effects: while on, every tick is shown as it is (skies_frame_rate_tick_close returns
 *   0): a tick lasts less than the pictures between ticks would, and vi.c shows a tick only
 *   when a picture is due at the option's rate. The governor neither counts those ticks nor
 *   the first after, so their short intervals never raise the pictures.
 * Confirmed: Mac runs, 2026-11-26 (docs/fast-forward.md).
 */
void skies_frame_rate_fast_forward(int on) {
    fast_forward = on;
    govern_last_open = 0;
}

int skies_frame_rate_fixed(void) { return fixed; }

float skies_frame_rate_lead(void) { return ahead ? lead : -1.0f; }

/*
 * skies_frame_rate_note_free (port; --fps).
 * Game: called by the game heap's free (heap_free, src/engine/memory/heap.c) for every
 *   block, after its GX drain and before the block is poisoned or unlinked.
 * In: the block and its size in bytes (the cell's, less its 0x20-byte header).
 * Out: nothing.
 * Side effects: while a tick can still be replayed and its stream may have read the block
 *   (skies_gx_handed_from: a tick frees hundreds, of which its stream read 0 to 10), keeps a
 *   copy of the block's bytes and where the stream stood (or, past FREED_MAX blocks or
 *   FREED_BYTES_MAX bytes, marks the tick as not replayable), for
 *   skies_frame_rate_replayable. Nothing when --fps is off.
 * Confirmed: Mac runs 2026-11-15 (world map, battles: docs/fps.md).
 */
void skies_frame_rate_note_free(const void *block, unsigned int size) {
    if (!skies_frame_rate_marking() || !tick_live || freed_overflow || frees_policy == FREES_REPLAY) {
        return;
    }
    if (frees_policy != FREES_SKIP && !skies_gx_handed_from(block, size, freed_mark)) {
        return; /* the tick's stream did not read it */
    }
    if (frees_policy == FREES_SKIP || freed_count == FREED_MAX || size > FREED_BYTES_MAX - freed_used) {
        freed_overflow = 1;
        return;
    }
    if (freed_used + size > freed_capacity) {
        size_t capacity = freed_capacity != 0 ? freed_capacity : 64 * 1024;
        unsigned char *grown;
        while (capacity < freed_used + size) {
            capacity *= 2;
        }
        grown = realloc(freed_bytes, capacity);
        if (grown == NULL) {
            freed_overflow = 1;
            return;
        }
        freed_bytes = grown;
        freed_capacity = capacity;
    }
    freed[freed_count].block = block;
    freed[freed_count].size = size;
    freed[freed_count].offset = freed_used;
    freed[freed_count].position = aurora_replay_position();
    /* A block freed after the tick's stream closed is checked against what it read;
     * one freed before, once it closes (skies_frame_rate_tick_close). */
    freed[freed_count].read = tick_open ? 0 : aurora_replay_reads(block, size);
    copy_bytes(freed_bytes + freed_used, block, size);
    freed_used += size;
    freed_count++;
}

/* Whether every freed block the tick's stream read still holds the bytes it held when freed. */
static int frees_unchanged(void) {
    for (int i = 0; i < freed_count; i++) {
        if (freed[i].read && !same_bytes(freed[i].block, freed_bytes + freed[i].offset, freed[i].size)) {
            return 0;
        }
    }
    return 1;
}

/*
 * skies_frame_rate_replayable (port; --fps, photo mode).
 * Game: none; src/host/vi.c and photo_mode.cpp call it before each replay of the kept tick.
 * In: the blocks freed since the tick's frame opened (skies_frame_rate_note_free).
 * Out: whether a picture of the tick may be made: always but after too many frees
 *   (frees=copy), only while the freed blocks it read are unchanged (check), only when none
 *   was freed (skip), or always (replay).
 * Side effects: under frees=copy, hands aurora the copies of the freed blocks the tick's
 *   stream read (aurora_replay_set_freed), which the replay reads in their place.
 * Confirmed: Mac and Odin 2 Portal runs, 2026-12-22 (the development notes, "Look for
 *   skipped work before slow work"): the Odin 2's judder after frees is gone; and with all the
 *   memory a replay reads treated as freed and overwritten, 98 of 98 pictures at blend=0 are
 *   the ticks' own frames, where 0 of 98 are without the copies. No replay read a
 *   freed block by itself in the stretches of s21, s25, s35-sail and s37 measured, so there
 *   the copies are only a guard.
 */
int skies_frame_rate_replayable(void) {
    static AuroraReplayFreed blocks[FREED_MAX];
    size_t count = 0;
    if (frees_policy == FREES_REPLAY) {
        return 1;
    }
    if (freed_overflow) {
        return 0;
    }
    if (frees_policy == FREES_CHECK) {
        if (!frees_unchanged()) {
            pictures_reused++;
            return 0;
        }
        return 1;
    }
    for (int i = 0; i < freed_count; i++) {
        if (freed[i].read) {
            blocks[count++] = (AuroraReplayFreed){.data = freed[i].block,
                                                  .copy = freed_bytes + freed[i].offset,
                                                  .size = freed[i].size,
                                                  .position = freed[i].position};
        }
    }
    aurora_replay_set_freed(blocks, count);
    return 1;
}

/* GXCopyDisp (src/features/graphics/cel_shade.cpp): the tick has drawn its picture. */
void skies_frame_rate_note_copy_disp(void) { copied = 1; }

/*
 * Slow time (src/features/live_battle/slow_time.c): a tick kept as photo mode's is, shown on the
 * ticks after it, which the fight sits out.
 *
 * skies_frame_rate_rest: the kept tick has been shown; keeps it for skies_frame_rate_rest_draw
 *   until the next tick kept, the blocks its stream read noted as the game frees them.
 * skies_frame_rate_rest_begin: the frame of a tick that keeps no stream opens.
 * skies_frame_rate_rest_draw: in that frame, once the game has looked through the tick's camera
 *   and before it draws anything: the kept tick `at` of the way from the one before it, under
 *   that camera. Returns 0 when it can't be drawn.
 */
static void govern_tick(unsigned long long now);
static int resting;          /* this tick keeps no stream and shows the last kept one */
static int rest_have_view;   /* ... and has looked through a camera: */
static float rest_view[12];

void skies_frame_rate_rest(void) {
    aurora_replay_rest_tick();
    skies_frame_rate_tick_end(0);
    tick_live = 1;
}

void skies_frame_rate_rest_begin(void) {
    if (pictures != 0) {
        govern_tick(SDL_GetTicksNS());
    }
    copied = 0;
    resting = 1;
    rest_have_view = 0;
}

int skies_frame_rate_rest_draw(float at) {
    int drawn;
    if (!skies_frame_rate_replayable()) {
        return 0;
    }
    skies_gx_end();
    aurora_replay_set_camera(rest_have_view ? rest_view : NULL);
    drawn = aurora_replay_draw_under(at, at);
    aurora_replay_set_camera(NULL);
    return drawn;
}

int skies_frame_rate_copied(void) { return pictures != 0 && copied; }

/* A tick's frame opened: starts keeping its stream. */
/*
 * ease_clouds (port; for the real clouds and the weather: from govern_tick with --fps and --fps-lead, and from
 *   skies_frame_rate_plain_tick without).
 * Game: none.
 * In: how many of the last GOVERN_WINDOW ticks came late or had late pictures.
 * Out: 1 when the clouds' march has just changed its size.
 * Side effects: once EASE_LATE of them did, asks the real clouds for a coarser march
 *   (skies_real_clouds_ease, which says when it has no step left), well before
 *   govern_tick would drop a picture: soft clouds a little softer show less than half the
 *   pictures. After ease_wait ticks that kept time at the full count, asks for the finer one again;
 *   when that fails within EASE_WAIT ticks, the wait doubles, to at most a minute.
 */
#define EASE_LATE 8
#define EASE_WAIT 150
static int ease_clouds(int late) {
    static unsigned int ticks, wait = EASE_WAIT;
    static int refined; /* the last change was to a finer march */
    ticks++;
    if (late >= EASE_LATE && skies_real_clouds_ease(1)) {
        if (ticks > EASE_WAIT) {
            wait = EASE_WAIT;
        } else if (refined) {
            wait = wait * 2 > 1800 ? 1800 : wait * 2;
        }
        refined = 0;
    } else if (late <= 1 && ticks >= wait && pictures == asked && skies_real_clouds_ease(-1)) {
        refined = 1;
    } else {
        return 0;
    }
    ticks = 0;
    return 1;
}

/*
 * govern_tick (port; --fps and --fps-lead).
 * Game: none.
 * In: the host time the tick's frame opened.
 * Out: nothing.
 * Side effects: keeps the game at its own speed when the pictures cost more than the time a
 *   tick has. A tick's pictures are made while the game waits for its next tick, and each
 *   waits for the GPU, so a GPU that can't make them in a thirtieth of a second holds the
 *   game back, and its sound with it (made in step with the game, it runs dry and stutters).
 *   When 20 of the last 30 ticks came more than 6% late, or made their in-between pictures
 *   too late for their own refresh (skies_frame_rate_picture_slot: more than a slot after it,
 *   or a slot skipped), or a mix of the two, makes one picture a tick fewer (at one, the
 *   ticks are shown as they are, as without the option); the log says how many of each.
 *   A tick whose pictures miss their refresh keeps time but shows fewer pictures than asked,
 *   unevenly. After govern_wait ticks
 *   that kept time, tries one more; a raise that fails within 150 ticks doubles the wait (to
 *   at most 2 minutes). A count that had held for more than GOVERN_WAIT ticks was right but for
 *   the view of the moment, and is tried again after GOVERN_WAIT_HELD: on the Odin 3 a turn over
 *   the world map with every look on, a little too slow for a second, cost 300 ticks at half
 *   the pictures (2026-12-26). Before any picture goes, the weather is marched coarser
 *   (ease_clouds). Logs each change with the game's speed. Off with SKIES_FPS=govern=0
 *   and under SKIES_FPS=fixed=1.
 * Confirmed: Odin 2 Portal, 2026-11-23 (tools/android/bench.py). Without it, --fps 120 with
 *   cel shading, bump maps and the pack ran the village at 53% speed (17.7 ms of GPU a
 *   picture) and the sound ran dry while AudioFlinger never underran. With it: the village
 *   settles at 1 picture a tick at full speed; Soltis with cel shading at 3 a tick (79% speed
 *   at 4), 2 a tick with the pack; --fps 60 in Soltis keeps 2 a tick at full speed. Late
 *   pictures: issue 1 (an AYN Thor Pro, 2026-12-17, build/thor-stutter/after), on the Odin 2
 *   Portal, Alfonso's bridge.
 */
static void govern_tick(unsigned long long now) {
    unsigned long long interval;
    unsigned int slot;
    int late = 0;
    int late_ticks = 0;
    int late_pictures = 0;
    int pictures_were_late = pictures_came_late;
    unsigned long long total = 0;
    pictures_came_late = 0; /* the tick just ended's, read above */
    if (!govern || fixed || asked < 2 || fast_forward) {
        return;
    }
    if (govern_last_open == 0) {
        govern_last_open = now;
        return;
    }
    interval = now - govern_last_open;
    govern_last_open = now;
    slot = govern_ticks % GOVERN_WINDOW;
    govern_late[slot] = interval > TICK_NS * 106 / 100;
    govern_late_pictures[slot] = pictures > 1 && pictures_were_late;
    govern_ns[slot] = interval;
    govern_ticks++;
    for (int i = 0; i < GOVERN_WINDOW; i++) {
        late += govern_late[i] || govern_late_pictures[i];
        late_ticks += govern_late[i];
        late_pictures += govern_late_pictures[i];
        total += govern_ns[i];
    }
    if (ease_clouds(late)) {
        /* What came late did so at the old size. */
        memset(govern_late, 0, sizeof(govern_late));
        memset(govern_late_pictures, 0, sizeof(govern_late_pictures));
        return;
    }
    if (govern_ticks < GOVERN_WINDOW) {
        return;
    }
    if (late >= 20 && pictures > 1) {
        if (govern_raised && govern_ticks < 150) {
            govern_wait = govern_wait < GOVERN_WAIT ? GOVERN_WAIT : govern_wait * 2 > 3600 ? 3600 : govern_wait * 2;
        } else if (govern_ticks > GOVERN_WAIT) {
            govern_wait = GOVERN_WAIT_HELD;
        } else if (govern_wait < GOVERN_WAIT) {
            govern_wait = GOVERN_WAIT;
        }
        pictures--;
        govern_raised = 0;
        skies_log(SKIES_LOG_WARNING, MODULE,
                  "of the last %d ticks %d came late (the game at %.0f%% speed) and %d made their in-between pictures "
                  "too late for their own refresh (the pictures cost more than a tick has): %d a tick now%s",
                  GOVERN_WINDOW, late_ticks, 100.0 * (double)TICK_NS * GOVERN_WINDOW / (double)total, late_pictures,
                  pictures, pictures == 1 ? ", the ticks shown as they are" : "");
    } else if (pictures < asked && govern_ticks >= govern_wait && late <= 3) {
        pictures++;
        govern_raised = 1;
        skies_log(SKIES_LOG_INFO, MODULE, "ticks kept time for %u: trying %d pictures a tick", govern_ticks, pictures);
    } else {
        return;
    }
    govern_ticks = 0;
    memset(govern_late, 0, sizeof(govern_late));
    memset(govern_late_pictures, 0, sizeof(govern_late_pictures));
}

/*
 * skies_frame_rate_plain_tick (port; as a tick's frame opens, src/host/vi.c).
 * Game: none.
 * In: the host time.
 * Out: nothing.
 * Side effects: without pictures between ticks, has the real clouds marched coarser when the game itself runs slow
 *   (ease_clouds), and finer again once it keeps time. It goes by the time the last GOVERN_WINDOW ticks took
 *   together, more than 5% too long or less than 2%: a display of 75 or 165 Hz shows ticks a refresh early or late
 *   in turn. One long tick, such as a load, counts as two. Not while the game is made to run fast, nor with govern=0.
 * Confirmed: Odin 2, 2026-12-27, 8e1c52c3: with the real clouds alone and smooth motion off the game ran at 71%
 *   speed on the storm's route and kept all 360 lines, since only govern_tick eased them, which needs --fps.
 */
void skies_frame_rate_plain_tick(unsigned long long now) {
    const unsigned long long full = TICK_NS * GOVERN_WINDOW;
    unsigned long long interval;
    unsigned long long total = 0;
    if (pictures != 0) {
        return;
    }
    if (!tunables_read) {
        read_tunables(); /* govern=0 */
    }
    if (!govern || fast_forward || (skies_fast() && !skies_paced())) {
        govern_last_open = 0;
        govern_ticks = 0;
        return;
    }
    interval = now - govern_last_open;
    if (govern_last_open == 0) {
        interval = TICK_NS;
    } else if (interval > TICK_NS * 2) {
        interval = TICK_NS * 2;
    }
    govern_last_open = now;
    govern_ns[govern_ticks % GOVERN_WINDOW] = interval;
    if (++govern_ticks < GOVERN_WINDOW) {
        return;
    }
    for (int i = 0; i < GOVERN_WINDOW; i++) {
        total += govern_ns[i];
    }
    if (ease_clouds(total > full * 105 / 100 ? GOVERN_WINDOW : total > full * 102 / 100 ? EASE_LATE - 1 : 0)) {
        govern_ticks = 0; /* these ticks were at the old size */
    }
}

void skies_frame_rate_tick_begin(void) {
    const unsigned long long now = SDL_GetTicksNS();
    if (slow_tick_ms != 0 && tick_open_ns != 0 && now - tick_open_ns > (unsigned long long)slow_tick_ms * 1000000ull) {
        const unsigned long long lasted = now - tick_open_ns;
        const unsigned long long parts = tick_game_ns + tick_close_ns + tick_hidden_ns + tick_pictures_ns;
        skies_log(SKIES_LOG_WARNING, MODULE,
                  "tick %u lasted %.1f ms: game %.1f, stream closed %.1f, hidden frame ended %.1f, %d pictures %.1f, "
                  "rest %.1f",
                  tick_number, (double)lasted / 1e6, (double)tick_game_ns / 1e6, (double)tick_close_ns / 1e6,
                  (double)tick_hidden_ns / 1e6, tick_pictures_made, (double)tick_pictures_ns / 1e6,
                  (double)(lasted > parts ? lasted - parts : 0) / 1e6);
    }
    tick_open_ns = now;
    tick_game_ns = 0;
    resting = 0;
    quick_controls_apply();
    govern_tick(now);
    have_view = 0;
    tasks_seen_count = 0;
    lists_count = 0;
    copied = 0;
    freed_count = 0;
    freed_overflow = 0;
    freed_used = 0;
    freed_mark = skies_gx_hand_mark();
    tick_number = skies_vi_frames() + 1; /* the next frame presented, as --capture counts it */
    tick_close_ns = tick_hidden_ns = tick_pictures_ns = 0;
    tick_pictures_made = 0;
    /* SKIES_FPS=from: keep no stream before the tick before the first with pictures, which
     * that one pairs its draws with. */
    tick_kept = tick_number + 1 >= from_tick || photo_tick;
    tick_live = tick_kept;
    tick_open = tick_kept;
    if (!tick_kept) {
        return;
    }
    skipped_before = aurora_replay_stats()->ticksSkipped;
    if (debug_from != 0 || debug_to != 0) {
        /* debugfrom/debugto: aurora's debug log only for the ticks between (a debug=3 log of
         * every tick from boot runs to gigabytes). The tick about to be drawn is the next
         * frame presented, as --capture counts it. */
        unsigned int tick = skies_vi_frames() + 1;
        int on = tick >= debug_from && (debug_to == 0 || tick <= debug_to);
        aurora_replay_set_tunable("debug", on ? debug_level : 0.0f);
    }
    aurora_replay_begin_tick();
    if (photo_tick && !facing_off) {
        skies_facing_tick(1);
    }
}

/*
 * skies_frame_rate_restart (port; save states, src/features/savestate).
 * Game: none; a state has just been loaded, between a tick's frame opening and its first command.
 * In: none.
 * Out: none.
 * Side effects: forgets the tick before and the open one's stream (aurora's replay drops all it
 *   kept), so the first tick after the load blends with nothing of before it. The caller begins the
 *   open tick again (skies_frame_rate_tick_begin). The time the load took is no late tick of the
 *   governor's.
 * Confirmed: the development notes.
 */
void skies_frame_rate_restart(void) {
    skies_live_restart();
    current_task = NULL;
    current_child = NULL;
    current_item = 0;
    tick_kept = tick_live = tick_open = 0;
    if (!skies_frame_rate_marking()) {
        return;
    }
    aurora_replay_enable(false);
    aurora_replay_enable(true);
    govern_last_open = 0;
}

/* The tick's last GX command is written: stops keeping it. Returns whether to replay
 * it (else it is shown as it is). */
int skies_frame_rate_tick_close(void) {
    int replay;
    Uint64 start = SDL_GetTicksNS();
    tick_game_ns = tick_open_ns != 0 ? start - tick_open_ns : 0;
    if (!tick_kept) {
        return 0; /* before SKIES_FPS=from: shown as it is */
    }
    skies_facing_tick(0);
    aurora_replay_close_tick(); /* decodes the rest of the stream, so its reads are known */
    tick_open = 0;
    for (int i = 0; i < freed_count; i++) {
        freed[i].read = aurora_replay_reads(freed[i].block, freed[i].size);
        freed_read += freed[i].read;
    }
    freed_total += (unsigned int)freed_count;
    replay = skies_frame_rate_replayable();
    ticks++;
    ticks_overflowed += freed_overflow && frees_policy != FREES_SKIP;
    if (!replay) {
        ticks_freed++;
    } else if (freed_count != 0) {
        if (frees_unchanged()) {
            ticks_freed_unchanged++;
        } else {
            ticks_freed_copied++;
        }
    }
    if (aurora_replay_stats()->ticksSkipped != skipped_before) {
        replay = 0; /* aurora_replay_skip_tick: no picture of it can be made, so its own frame is shown */
    }
    if ((pictures < 2 || fast_forward) && !photo_tick) {
        replay = 0; /* govern_tick is down to one picture, or fast-forward: the tick as it is */
    }
    if (tick_number < from_tick && !photo_tick) {
        replay = 0; /* the tick before SKIES_FPS=from's first: kept only to pair with */
    }
    if (!replay) {
        tick_live = 0;
    }
    skies_live_tick_close();
    tick_close_ns = SDL_GetTicksNS() - start;
    return replay;
}

/* src/host/vi.c: the host time aurora_end_frame_hidden took for the tick (it pairs the tick's
 * draws with the tick before's). */
void skies_frame_rate_hidden_frame(unsigned long long ns) { tick_hidden_ns += ns; }

void skies_frame_rate_picture(int shown, unsigned long long ns) {
    tick_pictures_ns += ns;
    tick_pictures_made++;
    if (shown) {
        pictures_shown++;
        picture_ns_total += ns;
        if (ns > picture_ns_max) {
            picture_ns_max = ns;
        }
    } else {
        pictures_failed++;
    }
}

/* src/host/vi.c: a present returned: of the tick's picture (from 1), or 0 for the tick as it is. */
void skies_frame_rate_presented(unsigned int frame, int picture) {
    if (log_presents && frame >= from_tick) {
        skies_log(SKIES_LOG_INFO, MODULE, "presented tick %u picture %d at %.3f ms", frame, picture,
                  (double)SDL_GetTicksNS() / 1e6);
    }
}

/* The name of a task's callback, for logs and scripts: empty where the program doesn't keep its
 * functions' names (Windows) or the function is its file's own. */
const char *skies_frame_rate_callback_name(void *callback) {
#if !defined(_WIN32)
    Dl_info info;
    if (dladdr(callback, &info) != 0 && info.dli_sname != NULL) {
        return info.dli_sname;
    }
#else
    (void)callback;
#endif
    return "";
}

/* tasks=<ticks>: the last tick's tasks that drew, by callback. */
static void log_tasks(void) {
    static unsigned int ticks_since;
    int logged = 0;
    if (tasks_every == 0 || ++ticks_since < tasks_every) {
        return;
    }
    ticks_since = 0;
    for (int i = 0; i < tasks_seen_count; i++) {
        unsigned int draws = aurora_replay_task_draws((uint64_t)(uintptr_t)tasks_seen[i].task);
        const char *name = skies_frame_rate_callback_name(tasks_seen[i].callback);
        if (draws == 0) {
            continue;
        }
        skies_log(SKIES_LOG_INFO, MODULE, "task %p callback %p %s: %u draws, %u face the camera unmarked",
                  tasks_seen[i].task, tasks_seen[i].callback, name, draws,
                  aurora_replay_task_unmarked((uint64_t)(uintptr_t)tasks_seen[i].task));
        logged++;
    }
    skies_log(SKIES_LOG_INFO, MODULE, "last tick: %d tasks ran, %d drew; %u views, %u draws in a task, %u under a view",
              tasks_seen_count, logged, aurora_replay_stats()->views, aurora_replay_stats()->drawsInTask,
              aurora_replay_stats()->drawsUnderView);
}

/* The tick's pictures are done. Logs the counts every stats_every ticks. */
void skies_frame_rate_tick_end(int replayed) {
    const AuroraReplayStats *stats = aurora_replay_stats();
    tick_live = 0;
    if (tick_kept) {
        unsigned long long work = tick_close_ns + tick_hidden_ns + tick_pictures_ns;
        work_ticks++;
        work_ns_total += work;
        if (work > work_ns_max) {
            work_ns_max = work;
        }
        skies_fast_cores_tick(work);
        if (slow_ms != 0 && work > (unsigned long long)slow_ms * 1000000ull) {
            skies_log(SKIES_LOG_WARNING, MODULE,
                      "tick %u: its pictures' work took %.1f ms (stream closed %.1f, hidden frame ended %.1f, "
                      "%d pictures %.1f)",
                      tick_number, (double)work / 1e6, (double)tick_close_ns / 1e6, (double)tick_hidden_ns / 1e6,
                      tick_pictures_made, (double)tick_pictures_ns / 1e6);
        }
        tick_kept = 0;
    }
    log_tasks();
    if (replayed) {
        ticks_replayed++;
        if (stats->cut) {
            ticks_cut++;
        }
    }
    if (stats_every == 0 || ticks < stats_every) {
        return;
    }
    skies_log(SKIES_LOG_INFO, MODULE,
              "%u ticks: %u replayed (%u camera cuts, %u after frees left unchanged, %u with a freed block reused), "
              "%u shown as they are after a free (%u of them after too many); %u pictures, %u failed (%u ticks so far "
              "drew outside the stream), %u dropped for a reused block; last tick: %u matrix sets, %u matched, %u too far, %u KB of stream; %u draws blended, "
              "%u unknown; %u blocks freed, %u of them read; "
              "last tick: %u draws with positions, %u matched, %u too far, %u turned rigidly; %u position draws "
              "blended, %u with their colours; %u colour states blended; last tick: %u draws' coordinates "
              "moved, %u stepped a cell, %u swapped texture (%u of those additive), %u unpaired; %u "
              "coordinate sets blended, %u coordinate arrays blended, %u flipbook draws cross-faded, %u "
              "bloom or ink passes redrawn; last tick: %u views, %u tasks drew, %u draws in a task, %u under a "
              "view; %u uniform builds placed; "
              "a picture took %.2f ms on average, %.2f at most (before its present); a tick's work for its "
              "pictures took %.2f ms on average, %.2f at most",
              ticks, ticks_replayed, ticks_cut, ticks_freed_unchanged, ticks_freed_copied, ticks_freed, ticks_overflowed,
              pictures_shown, pictures_failed,
              stats->ticksSkipped, pictures_reused, stats->records, stats->matched, stats->rejected,
              stats->bytes / 1024, stats->blended, stats->unknown, freed_total, freed_read, stats->draws,
              stats->drawsMatched, stats->drawsRejected, stats->drawsRigid, stats->drawsBlended,
              stats->colorsBlended, stats->looksBlended, stats->drawsUvMoved, stats->drawsUvStepped,
              stats->drawsTexSwapped, stats->drawsStepAdditive, stats->drawsUvUnpaired, stats->uvsBlended,
              stats->uvArraysBlended, stats->crossfaded, stats->marksReplayed, stats->views, stats->tasks,
              stats->drawsInTask, stats->drawsUnderView, stats->drawsPlaced,
              pictures_shown != 0 ? (double)picture_ns_total / pictures_shown / 1e6 : 0.0,
              (double)picture_ns_max / 1e6, work_ticks != 0 ? (double)work_ns_total / work_ticks / 1e6 : 0.0,
              (double)work_ns_max / 1e6);
    /* Its own line: logcat cuts the one above at about 4,000 characters. */
    skies_log(SKIES_LOG_INFO, MODULE,
              "%u ticks' in-between pictures: %u blended at %.3f on average (%.3f to %.3f), %u made too late for "
              "their own refresh or skipped",
              ticks, blend_count, blend_count != 0 ? blend_sum / blend_count : 0.0,
              blend_count != 0 ? (double)blend_min : 0.0, (double)blend_max, pictures_late);
    picture_ns_total = picture_ns_max = 0;
    pictures_late = 0;
    blend_sum = 0.0;
    blend_count = 0;
    blend_min = 1.0f;
    blend_max = 0.0f;
    work_ticks = 0;
    work_ns_total = work_ns_max = 0;
    ticks = ticks_replayed = ticks_freed = ticks_cut = pictures_shown = pictures_failed = 0;
    ticks_freed_unchanged = ticks_freed_copied = ticks_overflowed = pictures_reused = freed_total = freed_read = 0;
}

/*
 * Sends out the strip still open before a mark goes into the tick's GX stream. The game never
 * ends a strip itself: the next graphics call does (skies_gx_end, src/sdk/gx_draw.c), so a mark
 * written first would claim the strip for the task, view or item that follows it.
 */
static void close_strip(void) {
    skies_gx_end();
}

/*
 * skies_frame_rate_view (port; --fps and --fps-lead).
 * Game: called by render_camera_look_through (src/engine/render/camera.c) each time the game looks through
 *   a camera, with the view it built (world to view, 3x4 row major: the matrix every model
 *   of the 3D scene is multiplied by on the matrix stack).
 * In: the view.
 * Out: nothing.
 * Side effects: marks it in the tick's GX stream (aurora_replay_view) and keeps it as the
 *   tick's last camera, for SKIES_FPS=viewtest and photo mode, with the far plane it is drawn
 *   to (view_frustum, which view_set_near_far sets before the game looks through a camera).
 *   Nothing when the option is off or no tick is being kept.
 * Confirmed: read from code (render_camera_build_view_matrix builds the view and stores it as the current
 *   matrix, render_camera_roll_view rolls it there); the Mac runs are in docs/fps.md.
 */
void skies_frame_rate_view(const float *view) {
    if (resting && !rest_have_view) {
        memcpy(rest_view, view, sizeof(rest_view)); /* the scene's, looked through before any task draws */
        rest_have_view = 1;
    }
    if (!skies_frame_rate_marking() || !tick_open) {
        return;
    }
    memcpy(last_view, view, sizeof(last_view));
    last_far = view_frustum.far_distance;
    have_view = 1;
    close_strip();
    aurora_replay_view(view);
}

/*
 * skies_frame_rate_task (port; --fps and --fps-lead).
 * Game: called around each task callback the scheduler runs (task_run_scheduler_pass's pass and
 *   task_run_deferred_queue's queue, src/engine/task/task.c): the task before the call, and what this
 *   returned after it.
 * In: the task (a SkiesTask), or what an earlier call returned.
 * Out: the task it replaces (NULL when none).
 * Side effects: marks the task in the tick's GX stream (aurora_replay_task, the task's
 *   address as its id); notes it for tasks= and hides its draws for hidetask= when its
 *   callback is the one named.
 * Confirmed: read from code; the Mac runs are in docs/fps.md.
 */
void *skies_frame_rate_task(void *task) {
    void *previous = current_task;
    skies_scene_task(task); /* the 2.0 scene path's task (src/features/graphics/scene.c) */
    current_task = task; /* kept with the option off too: the scene path has it put back */
    if (!skies_frame_rate_marking() || !tick_open) {
        return previous;
    }
    close_strip();
    aurora_replay_task((uint64_t)(uintptr_t)task);
    if (task != NULL && task != previous) {
        void *callback = *(void *const *)task; /* SkiesTask's first word, callback (src/game/include/task.h) */
        int seen = 0;
        for (int i = tasks_seen_count - 1; i >= 0 && !seen; i--) {
            seen = tasks_seen[i].task == task;
        }
        if (!seen && tasks_seen_count < TASKS_MAX) {
            tasks_seen[tasks_seen_count].task = task;
            tasks_seen[tasks_seen_count].callback = callback;
            tasks_seen_count++;
            if (hide_callback != 0 && (unsigned long long)(uintptr_t)callback == hide_callback) {
                aurora_replay_hide_task((uint64_t)(uintptr_t)task, true);
            }
        }
    }
    return previous;
}

/*
 * skies_frame_rate_item, skies_frame_rate_item_done (port; --fps and --fps-lead).
 * Game: the 2.0 scene path (draw_item, src/features/graphics/scene.c) before and after it draws
 *   an item of its scene, which may be long after the call it recorded.
 * In: the item's number in the tick (1 and up), the task that made the call (by address: it
 *   may be freed by now, and is not read), the view it was made under (NULL: none known), and
 *   the matrix it is drawn through (model to view).
 * Out: nothing.
 * Side effects: marks the item, its task and its view in the tick's GX stream, and afterwards
 *   puts back no item, the task running and the last view the game looked through.
 * Confirmed: read from code.
 */
void skies_frame_rate_item(unsigned int item, void *task, const float *view, const float *matrix) {
    if (!skies_frame_rate_marking() || !tick_open) {
        return;
    }
    item_outer_task = current_task;
    current_task = task;
    current_item = item;
    current_part = NULL;
    current_order = orders = 0;
    skies_scene_parts = 1;
    close_strip();
    aurora_replay_item(item, matrix);
    aurora_replay_task((uint64_t)(uintptr_t)task);
    if (view != NULL) {
        aurora_replay_view(view);
    }
}

void skies_frame_rate_item_done(void) {
    if (current_item == 0) {
        return;
    }
    current_task = item_outer_task;
    current_item = 0;
    current_part = NULL;
    current_order = orders = 0;
    skies_scene_parts = 0;
    close_strip();
    aurora_replay_item(0, NULL);
    aurora_replay_task((uint64_t)(uintptr_t)current_task);
    if (have_view) {
        aurora_replay_view(last_view);
    }
}

/*
 * skies_frame_rate_pose, skies_frame_rate_pose_list (port; --fps with the scene path).
 * Game: the 2.0 scene path (draw_item, src/features/graphics/scene.c) round an item it draws
 *   posed half way between the last tick and this one, before it draws it as the tick has it;
 *   and round a deferred list that draw recorded, which is called at once.
 * In: on (1) or off (0).
 * Out: skies_frame_rate_pose: whether the pose is wanted: pictures are made between the ticks
 *   and the tick is kept for them.
 * Side effects: marks the tick's GX stream (aurora_replay_pose): the draws between are not made.
 * Confirmed: ja-battle, ticks 8800 to 10449 (2026-12-24), poses on against off
 *   (the development notes, "True poses").
 */
int skies_frame_rate_pose(int on) {
    if (pictures <= 1 || !skies_frame_rate_marking() || !tick_open) {
        return 0;
    }
    return aurora_replay_pose(on ? AURORA_REPLAY_POSE_BEGIN : AURORA_REPLAY_POSE_END);
}

/* The item (its number in the tick) that carries the one being posed, or, outside a pose, the one marked last: a
 * character, for the sword in its hand. */
void skies_frame_rate_pose_with(unsigned int item) {
    aurora_replay_pose_with(item);
}

void skies_frame_rate_pose_list(int on) {
    aurora_replay_pose(on ? AURORA_REPLAY_POSE_LIST : AURORA_REPLAY_POSE_LIST_END);
}

/* Each model has room for the lists it records (note_list_item), which a left-out one does not record. */
static uint32_t next_part(void) {
    orders = (orders | 255u) + 1u;
    return orders;
}

/*
 * skies_scene_part, skies_scene_part_unseen (port; --fps with the scene path).
 * Game: the model drawers (chunk_gpu.c, chunk_cpu.c, chunk_draw.c) past their visibility test,
 *   once for each model of an object tree, while the scene draws an item.
 * In: the model (its address stays the same from tick to tick).
 * Out: nothing.
 * Side effects: marks the part in the tick's GX stream (aurora_replay_part), or beside the
 *   display list being recorded. A tree leaves out the models out of sight, so only this says
 *   whose strips are whose.
 *   skies_scene_part_unseen: the same model left out by that test. It takes a number too: with poses, an
 *   item is drawn twice (posed half way, and as the tick has it), and a draw finds its pose by its model's
 *   number. A part at the picture's edge may be left out of one and not of the other.
 * Confirmed: Aika at the right edge (zone 2 of the late game, tick 45502, 2026-12-25): numbered past the test, 332 of
 *   her 364 strips had no pose, and her glove stayed behind the boomerang it held.
 */
void skies_scene_part_unseen(void) {
    next_part();
}

void skies_scene_part(const void *model) {
    close_strip();
    current_part = model;
    current_order = next_part();
    aurora_replay_part((uint64_t)(uintptr_t)current_part, current_order);
}

/* The scene's tick has closed: which item of tick `tick` - 1 each of its items is, by number
 * (0: new), for pairing the draws of the two (aurora_replay_item_pairs). */
void skies_frame_rate_item_pairs(unsigned int tick, const unsigned int *previous, unsigned int count) {
    if (skies_frame_rate_marking() && tick_open) {
        aurora_replay_item_pairs(tick, previous, count);
    }
}

/* The item a list is recorded in, and its place among what the item draws: the deferred lists
 * are called in depth order, which changes from tick to tick. */
static void note_list_item(int i) {
    lists[i].item = current_item;
    lists[i].order = current_item != 0 ? ++orders : 0;
}

/* GXBeginDisplayList (src/sdk/gx_draw.c): a list recorded inside a task is that task's, and
 * one recorded while a scene item draws is that item's. */
void skies_frame_rate_list_begin(const void *list) {
    list_open = -1;
    if (!skies_frame_rate_marking() || !tick_open || (current_task == NULL && current_item == 0)) {
        return;
    }
    for (int i = 0; i < lists_count; i++) {
        if (lists[i].list == list) {
            lists[i].task = current_task;
            lists[i].body = current_body;
            note_list_item(i);
            lists[i].owner = current_child != NULL ? current_child : current_task;
            lists[i].name = 0;
            list_open = i;
            return;
        }
    }
    if (lists_count < LISTS_MAX) {
        lists[lists_count].list = list;
        lists[lists_count].task = current_task;
        lists[lists_count].body = current_body;
        note_list_item(lists_count);
        lists[lists_count].owner = current_child != NULL ? current_child : current_task;
        lists[lists_count].name = 0;
        list_open = lists_count;
        lists_count++;
    }
}

/* GXCallDisplayList (src/sdk/gx_draw.c): a list a task recorded this tick draws as that task
 * (the translucent lists are called after the task pass, in depth order), or as the body it
 * was recorded in, and as its scene item. Returns the task to put back after the call (skies_frame_rate_list_end). */
void *skies_frame_rate_list_call(const void *list) {
    if (!skies_frame_rate_marking() || !tick_open) {
        return current_task;
    }
    for (int i = lists_count - 1; i >= 0; i--) {
        if (lists[i].list == list) {
            close_strip();
            aurora_replay_item(lists[i].item, NULL);
            aurora_replay_part(0, lists[i].order); /* its models' marks are kept with the list */
            void *outer = skies_frame_rate_task(lists[i].task);
            if (lists[i].body != NULL) {
                aurora_replay_task((uint64_t)(uintptr_t)lists[i].body);
            }
            if (lists[i].name != 0) {
                aurora_replay_name(lists[i].name, lists[i].part);
            }
            return outer;
        }
    }
    return current_task;
}

/* After the list: what follows is no part of it, and is drawn by the task skies_frame_rate_list_call returned,
 * in the scene item that called it. */
void skies_frame_rate_list_end(void *outer) {
    if (skies_frame_rate_marking()) {
        aurora_replay_name(0, 0);
    }
    skies_frame_rate_task(outer);
    if (skies_frame_rate_marking() && tick_open) {
        aurora_replay_item(current_item, NULL);
        aurora_replay_part((uint64_t)(uintptr_t)current_part, current_order);
    }
}

/* Whether what this task draws is named (names=1): the effects whose pieces were seen to keep their task and
 * model from tick to tick, and whose pairs by order or distance went wrong. */
extern void motscpt_route_task(void *task); /* a map's moving objects: the sirens' beams on Alfonso's ship */
extern void route_parameter_get(void *task); /* ... and its fixed ones: their lamps */
extern void battle_trail_ribbon_task(void *task); /* the trail of a swung weapon */
extern void battle_trail_copy_task(void *task); /* the after-images of a thrown one */
extern void battle_attached_effect_tweaked_task(void *task); /* a spell's layers: Pyri's fireball */
extern void battle_configured_effect_model_task(void *task); /* ... and the caster's rings */
extern void battle_command_rising_particles_task(void *task); /* one flame of a blaze: Antonio's fire */
extern void snapshot_child_task(void *task); /* the MoonStone Cannon's glow, a rift's stones */
extern void child_particle_task(void *task); /* an emitter's particles: the ships' smoke, the cannon's rings */
extern void child_particle_task_culled(void *task);
extern void ship_smoke_particle_task(void *task);
extern void arc_effect_task(void *task); /* a new life each time it is laid out, so it pairs with nothing */

static int named_owner(const void *owner) {
    static void (*const named[])(void *) = {
        motscpt_route_task, route_parameter_get, battle_trail_ribbon_task, battle_trail_copy_task,
        battle_attached_effect_tweaked_task, battle_configured_effect_model_task,
        battle_command_rising_particles_task, snapshot_child_task, child_particle_task, child_particle_task_culled,
        ship_smoke_particle_task, arc_effect_task,
    };
    void (*callback)(void *) = *(void (*const *)(void *))owner; /* SkiesTask's first word (task.h) */
    for (size_t i = 0; i < sizeof(named) / sizeof(named[0]); i++) {
        if (callback == named[i]) {
            return 1;
        }
    }
    return 0;
}

/*
 * skies_frame_rate_born, _child, _part, _list_filed (port; --fps).
 * Game: a task made (task.c's task_create functions) or a finished child started again in its place
 *   (effect_particles_run); the child an effect's task runs itself, round its call; the piece of the task's the
 *   next list draws, where it draws several (battle_trail_ribbon_task); a translucent list filed for the depth
 *   sort (deferred_register_list).
 * In: the task; the child (NULL none); the piece, from 1 (0 none); the object the list draws (NULL none).
 * Out: skies_frame_rate_child returns the child it replaces, to put back.
 * Side effects: the list's draws are given a name when it is called (aurora_replay_name), by which a picture
 *   between ticks pairs them with the last tick's. Nothing is kept while no views or tasks are noted.
 * Confirmed: every picture of five sessions scored with names and without (2026-12-23,
 *   the development notes); tests/host/draw_names_tests.c.
 */
void skies_frame_rate_born(const void *task) {
    if (skies_frame_rate_marking()) {
        draw_lives_begin(&lives, task);
    }
}

void *skies_frame_rate_child(void *child) {
    void *outer = current_child;
    current_child = child;
    return outer;
}

void skies_frame_rate_part(unsigned int part) { named_part = part; }

/* The child and the piece as they stand, for the scene's items (take, scene.c). */
const void *skies_frame_rate_current_child(void) { return current_child; }
unsigned int skies_frame_rate_current_part(void) { return named_part; }

/*
 * skies_frame_rate_piece (port; --fps).
 * Game: before each quad of an arc (route_ribbon_draw), which files it for the depth sort or draws it at once as
 *   its flags say; 0 after the last.
 * In: the piece, from 1 (0 none).
 * Out: nothing.
 * Side effects: skies_frame_rate_part's, and the same name for a quad drawn at once, which no list's name reaches
 *   (aurora takes no name while a list is recorded). The name holds although the quads write depth
 *   (AURORA_REPLAY_PART_ANY_DEPTH): without that aurora takes them for a solid thing's and drops it.
 * Confirmed: session 37, tick 49851.
 */
void skies_frame_rate_piece(unsigned int piece) {
    const void *owner = current_child != NULL ? current_child : current_task;
    named_part = piece != 0 ? piece | AURORA_REPLAY_PART_ANY_DEPTH : 0;
    if (names_mode == 0 || !skies_frame_rate_marking() || !tick_open || owner == NULL) {
        return;
    }
    if (piece != 0 && (names_mode > 1 || named_owner(owner))) {
        aurora_replay_name(draw_name(&lives, owner, NULL), named_part);
    } else {
        aurora_replay_name(0, 0);
    }
}

void skies_frame_rate_list_filed(const void *object) {
    if (list_open < 0 || names_mode == 0 || !skies_frame_rate_marking() || !tick_open) {
        return;
    }
    if (current_item != 0 && !skies_scene_draws_now()) {
        /* The scene says which thing this is, and may draw it after its task was freed. (Where it draws it
         * within the call the name is given all the same: crossed=1 then checks the scene's pairs by it.) */
        list_open = -1;
        return;
    }
    if (lists[list_open].owner == NULL) {
        /* A scene item drawn within its call (SKIES_SCENE=flush=item) with no task running: the battle's deferred
         * queue is run by battle_mode_state_machine, not by a task. No task, no name (as skies_frame_rate_piece). */
        list_open = -1;
        return;
    }
    if (names_mode > 1 || named_owner(lists[list_open].owner)) {
        /* A part's own model would be another thing: a thing in parts is one by its task alone. */
        lists[list_open].name = draw_name(&lives, lists[list_open].owner, named_part != 0 ? NULL : object);
        lists[list_open].part = named_part;
    }
    list_open = -1;
}

const SkiesStepClock *skies_frame_rate_step_clock(void) { return &step_clock; }

/*
 * skies_frame_rate_picture_at (port; stretched time and photo mode, which draw the kept tick's pictures
 *   themselves).
 * Game: none.
 * In: where the picture about to be drawn shows the game (0 the tick before, 1 the tick).
 * Out: nothing.
 * Side effects: sets the step clock's motion, which the clouds and the rain go by. Without it they kept the
 *   last --fps picture's, and a storm stood still between ticks in every stretched shot.
 * Confirmed: the fault, by the trailer's shot (Mac, 2026-12-25, 84b26c2b); gone with this (416d92c3).
 */
void skies_frame_rate_picture_at(float motion) { step_clock.motion = motion; }

void *skies_frame_rate_current_task(void) { return current_task; }

/* What is drawn or recorded from here on counts for the replay as the draws of `body`, an
 * address of the port's own that no task has, and with NULL as the running task's again. */
void skies_frame_rate_body(const void *body) {
    current_body = body;
    if (skies_frame_rate_marking() && tick_open) {
        close_strip();
        aurora_replay_task((uint64_t)(uintptr_t)(body != NULL ? body : current_task));
    }
}

/* The last view the kept tick marked (world to view, 3x4 row major) into `view`, and the
 * distance of the far plane it was drawn to into `far`; 0 when it marked none (photo mode,
 * src/features/photo/photo_mode.cpp). */
int skies_frame_rate_last_view(float *view, float *far) {
    if (!have_view) {
        return 0;
    }
    memcpy(view, last_view, sizeof(last_view));
    *far = last_far;
    return 1;
}

/* The `index`th task the last kept tick ran (in the order first run), the task and its
 * callback; 0 past the last (photo mode hides tasks by their callback). */
int skies_frame_rate_tick_task(int index, void **task, void **callback) {
    if (index < 0 || index >= tasks_seen_count) {
        return 0;
    }
    *task = tasks_seen[index].task;
    *callback = tasks_seen[index].callback;
    return 1;
}

/*
 * skies_frame_rate_not_yet (port; --fps with the scene path).
 * Game: the 2.0 scene path as a tick closes (pair_items, src/features/graphics/scene.c), for each new after-image of a
 *   weapon or a flame (battle_trail_copy_task).
 * In: its task.
 * Out: nothing.
 * Side effects: the pictures before the tick leave out what the task draws (aurora_replay_hide_task). It was made at
 *   the tick, where the thing it copies is then; nothing of it is there to blend from, so the pictures between
 *   showed it in its place ahead of that thing.
 * Confirmed: Mac, 2026-12-25, battles.py moves card40 7 83 --lineup 0,1,4,5: the guard of Enrique's sword by his hand a
 *   picture early (tick 34417) is gone, and the copies of Aika's flaming arms come with their tick (28181 to 28205).
 */
static void *not_yet[128];
static int not_yet_count;
static unsigned not_yet_tick;

void skies_frame_rate_not_yet(void *task) {
    if (not_yet_tick != tick_number) {
        not_yet_tick = tick_number;
        not_yet_count = 0;
    }
    if (not_yet_count < (int)(sizeof(not_yet) / sizeof(not_yet[0]))) {
        not_yet[not_yet_count++] = task;
    }
}

static void show_not_yet(float motion) {
    for (int i = 0; i < not_yet_count && not_yet_tick == tick_number; i++) {
        aurora_replay_hide_task((uint64_t)(uintptr_t)not_yet[i], motion < 1.0f);
    }
}

/*
 * skies_frame_rate_before_picture (port; --fps and --fps-lead).
 * Game: none; called by src/host/vi.c before each picture made between ticks.
 * In: the picture's step (from 0) of the tick's steps; where it shows the game (motion).
 * Out: nothing.
 * Side effects: sets the step clock. With SKIES_FPS=viewtest=<degrees>, supplies the
 *   picture's camera (aurora_replay_set_camera): the tick's last view turned that far about
 *   its own up axis, so the 3D scene turns and the HUD does not; at 0 the view itself, which
 *   must leave every picture as it was.
 * Confirmed: Mac runs, docs/fps.md.
 */
void skies_frame_rate_before_picture(int step, int steps, float motion) {
    show_not_yet(motion);
    step_clock.step = step;
    step_clock.steps = steps;
    step_clock.motion = motion;
    if (!ahead && motion < 0.9999f) {
        blend_sum += motion; /* --fps's in-between pictures, for the stats line */
        blend_count++;
        blend_min = motion < blend_min ? motion : blend_min;
        blend_max = motion > blend_max ? motion : blend_max;
    }
    if (!view_test) {
        skies_live_picture(motion - 1.0f);
        return;
    }
    if (!have_view) {
        aurora_replay_set_camera(NULL);
        return;
    }
    {
        /* The view turned about view space's y axis: R_y(angle) x view. */
        float camera[12];
        float c = cosf(view_test_degrees * 3.14159265f / 180.0f);
        float s = sinf(view_test_degrees * 3.14159265f / 180.0f);
        if (view_test_degrees == 0.0f) {
            memcpy(camera, last_view, sizeof(camera));
        } else {
            for (int column = 0; column < 4; column++) {
                camera[0 * 4 + column] = c * last_view[0 * 4 + column] + s * last_view[2 * 4 + column];
                camera[1 * 4 + column] = last_view[1 * 4 + column];
                camera[2 * 4 + column] = -s * last_view[0 * 4 + column] + c * last_view[2 * 4 + column];
            }
        }
        aurora_replay_set_camera(camera);
    }
}
