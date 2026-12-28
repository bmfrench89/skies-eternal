/*
 * Slow time (--live-battles; docs/live-battles.md, "Slow time"): while the command ring is
 * open the fight runs at a tenth of its speed (SKIES_LIVE=ring_scale) behind a ring, a HUD and
 * a camera that run at full speed.
 *
 * The game steps and draws in the same callbacks, so a fight stepped one tick in ten would be
 * drawn one tick in ten. The fight's draws are therefore kept: a tick on which it steps keeps
 * its GX stream (aurora's frame replay, the one --fps and photo mode use, with either or
 * neither on), and every tick shows the two last steps blended. A tick is one of three kinds:
 *
 *   SLOW_STEP  every task runs and the stream is kept. The picture shown is the tick replayed
 *              `place` of the way from the step before it, with the ring and HUD as drawn.
 *   SLOW_REST  the fight's tasks are skipped (skies_slow_time_skips). The kept step is drawn
 *              again, further on, under this tick's camera and without its ring and HUD, and
 *              the tick's own ring and HUD draw over it.
 *   SLOW_NONE  full speed: nothing here runs.
 *
 * `place` moves on by the speed each tick; past 1 the fight steps again. The speed eases from 1
 * to ring_scale as the ring opens and back as it closes, so nothing jumps, and a blow about to
 * land as the ring closes gives the player a moment. No whole step is ever divided: the fight's
 * timing and its random draws are those of full speed, spread out.
 *
 * The fight is every task made under task_layer4 (the battle's) but those listed below: the ring
 * and its menus, the HUD, the target box, the cameras that move to a target, the music and the
 * file loaders (which draw nothing, and which the menus wait for). The step kept is drawn
 * whole, as photo mode's tick is, since the camera can turn from it. The camera runs on at full
 * speed, so aurora keeps its move out of the blend of two steps (aurora_replay_camera_apart).
 * Where it cuts (an S-move's choice goes from Vyse's close-up to the wide view), the step kept
 * won't do: the game leaves out what the old camera didn't see. The fight then steps at once,
 * drawn as it is, and the slowed time goes on from there.
 */

#include "../../host/platform.h"
#include "../../game/include/task.h"

#include "slow_time.h"

#include <stdbool.h>

#include <aurora/gfx.h>

#include <math.h>
#include <stdint.h>
#include <string.h>

#define MODULE "skies::live"

extern void *task_layer4;            /* the parent of the battle's tasks */
extern SkiesTask *command_ring_task; /* the command ring; its menus hang from it */
extern int skies_photo_show_everything;
extern void *matrix_stack_base; /* the Ninja matrix stack's base: the view (3 x 4 floats, world to view) */

extern void battle_command_menu_task(void *);
extern void battle_wheel_menu_task(void *);
extern void battle_menu_icon_task(void *);
extern void battle_menu_display_task(void *);
extern void battle_status_panel_task(void *);
extern void battle_status_window_task(void *);
extern void battle_gauge_hud_task(void *);
extern void battle_portrait_task(void *);
extern void battle_camera_target_task(void *);
extern void battle_camera_mode11_task(void *);
extern void battle_music_mood_task(void *);
extern void battle_character_loader_task(void *);
extern void battle_loader_fetch_character_files_task(void *);
extern void battle_loader_fetch_model_archives_task(void *);
extern void battle_loader_read_registry_files_task(void *);
extern void battle_character_read_files_ahead(void *);
extern int battle_party_panel_is(const void *task); /* the kept HUD's boxes (battle_access.c) */

static void *const at_full_speed[] = {
    (void *)&battle_command_menu_task,
    (void *)&battle_wheel_menu_task,
    (void *)&battle_menu_icon_task,
    (void *)&battle_menu_display_task, /* the Magic and S-move lists, which hang from the battle, not the ring */
    (void *)&battle_status_panel_task,
    (void *)&battle_status_window_task,
    (void *)&battle_gauge_hud_task,
    (void *)&battle_portrait_task,
    (void *)&battle_camera_target_task,
    (void *)&battle_camera_mode11_task,
    (void *)&battle_music_mood_task,
    (void *)&battle_character_loader_task,
    (void *)&battle_loader_fetch_character_files_task,
    (void *)&battle_loader_fetch_model_archives_task,
    (void *)&battle_loader_read_registry_files_task,
    (void *)&battle_character_read_files_ahead,
};

#define EASE_IN 0.35f  /* of the way to the ring's speed, a tick */
#define EASE_OUT 1.35f /* times faster, a tick */
#define OVERLAYS_MAX 64
/* A camera that moves further than this (units) in one tick, and further than CUT_RATIO times the
 * tick before, has cut. How far it turns says nothing: a swing that passes close by the leader
 * turns 9, 35 and 95 degrees in successive ticks at 7 units each, and one starts from rest with 27
 * and 117 at 13 and 10 (the deck, frames 12662 and 15807). The swings seen there move 18 units a
 * tick at most, the cuts 33 or more. */
#define CUT_MOVE 25.0f
#define CUT_RATIO 3.0f

static int kind = SLOW_NONE;
static int keeping;    /* from the first slow tick to the last */
static int primed;     /* a step is kept, so the next has one to be blended from */
static float place = 1.0f; /* the picture's, between the step before the last and the last */
static uint64_t overlays[OVERLAYS_MAX]; /* the step's tasks that run at full speed */
static int overlay_count;
#include "../savestate/kept_begin.h"
static float speed = 1.0f;
static unsigned int resting_ticks; /* ticks the fight has sat out, since the start */
#include "../savestate/kept_end.h"
static unsigned int steps, failures, cuts;
static unsigned int began;
static int cut_over;   /* the camera cut on the last tick: slow time goes on at the speed it had */
static int have_seen;  /* the last tick's camera: */
static float seen[12];
static float seen_move; /* ... and how far it had come in that tick */

int skies_slow_time_kind(void) { return kind; }

unsigned int skies_slow_time_rested(void) { return resting_ticks; }

static void stop(void) {
    kind = SLOW_NONE;
    if (!keeping) {
        return;
    }
    skies_log(SKIES_LOG_INFO, MODULE, "slow time from frame %u to %u: %u steps of the fight, %u pictures that could not be "
              "made, %u camera cuts",
              began, skies_vi_frames(), steps, failures, cuts);
    keeping = primed = cut_over = have_seen = 0;
    skies_photo_show_everything = 0;
    aurora_replay_camera_apart(false);
    skies_frame_rate_photo_tick(0);
}

/*
 * skies_slow_time_restart (port; save states, src/features/savestate).
 * Game: none; a state has just been loaded, and the tick about to run was opened before it.
 * In: none.
 * Out: the kind of tick that is about to run.
 * Side effects: the step kept is of another fight, so slow time stops, and starts again with this
 *   tick when the loaded fight's ring is open: at the speed it had, as after a camera cut.
 * Confirmed: the development notes.
 */
int skies_slow_time_restart(void) {
    const float had = speed; /* the loaded fight's */
    stop();
    speed = had;
    place = 1.0f;
    cut_over = had < 1.0f;
    if (skies_slow_time_frame_opens(0) == SLOW_NONE) {
        speed = 1.0f;
        cut_over = 0;
    }
    return kind;
}

/* Whether a task belongs to the fight, and so sits a rest out. */
static int of_the_fight(const SkiesTask *task) {
    int in_battle = 0;
    size_t i;
    if (battle_party_panel_is(task)) {
        return 0;
    }
    for (i = 0; i < sizeof(at_full_speed) / sizeof(at_full_speed[0]); i++) {
        if (task->callback == at_full_speed[i]) {
            return 0;
        }
    }
    for (; task != NULL; task = task->parent) {
        if (command_ring_task != NULL && task == command_ring_task) {
            return 0;
        }
        in_battle |= task->parent != NULL && (void *)task->parent == task_layer4;
    }
    return in_battle;
}

/*
 * skies_slow_time_frame_opens (port; --live-battles, from pump_events, src/host/vi.c).
 * Game: none; as a tick's frame opens.
 * In: the speed the live battle asks for (skies_live_battle_speed); whether photo mode has the
 *   tick, which then runs whole at full speed.
 * Out: the kind of tick that is about to run.
 * Side effects: the tick's kind, the speed and the place of its picture. Keeps ticks' streams
 *   (skies_frame_rate_photo_tick) from the first slow tick to the last.
 * Confirmed: Mac, 2026-12-22, the session 35 deck battle and s35-sail's (docs/live-battles.md,
 *   "Slow time").
 */
int skies_slow_time_frame_opens(int photo) {
    const float wanted = photo ? 1.0f : skies_live_battle_speed();

    if (photo || wanted < 0.0f || (wanted >= 1.0f && (!keeping || speed >= 1.0f))) {
        stop();
        return kind;
    }
    if (!primed) {
        /* The first slow tick runs at full speed and is kept, for the next to start from. */
        if (!keeping) {
            began = skies_vi_frames() + 1;
            steps = failures = cuts = 0;
        }
        keeping = 1;
        aurora_replay_camera_apart(true); /* ten ticks of the camera pass between two steps */
        if (!cut_over) {
            speed = 1.0f;
        }
        cut_over = 0;
        place = 1.0f;
        kind = SLOW_STEP;
    } else {
        if (wanted < speed) {
            speed += (wanted - speed) * EASE_IN;
        } else {
            speed = speed < 0.05f ? 0.05f : speed * EASE_OUT;
            speed = speed > wanted ? wanted : speed;
        }
        place += speed;
        kind = SLOW_REST;
        if (place > 1.0f) {
            place -= 1.0f;
            kind = SLOW_STEP;
        }
    }
    if (kind == SLOW_STEP) {
        primed = 1;
        overlay_count = 0;
        steps++;
        skies_frame_rate_photo_tick(1);
        skies_photo_show_everything = 1;
    } else {
        resting_ticks++;
        skies_frame_rate_rest_begin();
    }
    return kind;
}

/* Whether this tick's camera, in the view as the tasks are about to run, has cut from the last
 * tick's. Keeps it for the next. */
static int camera_cut(void) {
    const float *view = matrix_stack_base;
    float move = 0.0f;
    float turn = 0.0f;
    int cut = 0;
    if (view == NULL) {
        have_seen = 0;
        return 0;
    }
    if (have_seen) {
        float trace = 0.0f;
        int r;
        int c;
        for (c = 0; c < 3; c++) {
            float eye = 0.0f; /* along each world axis, minus the turn's transpose times the offset */
            for (r = 0; r < 3; r++) {
                eye += seen[r * 4 + c] * seen[r * 4 + 3] - view[r * 4 + c] * view[r * 4 + 3];
                trace += seen[r * 4 + c] * view[r * 4 + c];
            }
            move += eye * eye;
        }
        move = sqrtf(move);
        turn = acosf(fminf(1.0f, fmaxf(-1.0f, (trace - 1.0f) * 0.5f))) * 57.29578f;
        cut = move > CUT_MOVE && move > CUT_RATIO * seen_move;
    }
    memcpy(seen, view, sizeof(seen));
    seen_move = move;
    have_seen = 1;
    if (cut) {
        skies_log(SKIES_LOG_DEBUG, MODULE, "frame %u: the camera cut in slow time (%.1f units, %.1f degrees)",
                  skies_vi_frames() + 1, (double)move, (double)turn);
    }
    return cut;
}

/*
 * skies_slow_time_before_tasks (port; --live-battles, from battle_frame_run_tasks,
 * src/game/battle/status_window.c).
 * Game: none; the battle's camera is in the view and no task has run yet.
 * In: nothing.
 * Out: nothing.
 * Side effects: on a rest, draws the kept step into the frame, `place` of the way from the one
 *   before it. When it can't be drawn the fight steps on this tick after all, drawn as it is,
 *   and slow time starts again from the next; when the camera cut, the same, at the speed it had.
 * Confirmed: Mac, 2026-12-22, the session 35 deck battle and s35-sail's (docs/live-battles.md,
 *   "Slow time").
 */
void skies_slow_time_before_tasks(void) {
    int i;
    int cut;
    if (kind == SLOW_NONE) {
        return;
    }
    cut = camera_cut();
    if (kind != SLOW_REST) {
        return;
    }
    if (cut) {
        cuts++;
        resting_ticks--;
        kind = SLOW_NONE;
        primed = 0;
        cut_over = 1;
        return;
    }
    for (i = 0; i < overlay_count; i++) {
        aurora_replay_hide_task(overlays[i], true);
    }
    aurora_replay_hide_2d(true); /* the text: this tick draws its own */
    if (!skies_frame_rate_rest_draw(place)) {
        failures++;
        resting_ticks--;
        kind = SLOW_NONE;
        primed = 0;
    }
    aurora_replay_hide_2d(false);
}

/* The scheduler (src/engine/task/task.c), before it runs a task: whether to leave it out. */
int skies_slow_time_skips(void *task) {
    if (kind == SLOW_NONE || of_the_fight(task)) {
        return kind == SLOW_REST;
    }
    if (kind == SLOW_STEP && overlay_count < OVERLAYS_MAX) {
        overlays[overlay_count++] = (uint64_t)(uintptr_t)task;
    }
    return 0;
}

/* A step's picture is about to be made (src/host/vi.c): where it goes, 0 to 1, with the ring
 * and the HUD shown as this tick drew them and not blended with the last step's. */
float skies_slow_time_picture(void) {
    int i;
    for (i = 0; i < overlay_count; i++) {
        aurora_replay_still_task(overlays[i]);
    }
    aurora_replay_still_task(0);
    return place;
}

/* The step's picture could not be made (`shown` 0) or is up: the step is kept for the rests. */
void skies_slow_time_step_shown(int shown) {
    skies_photo_show_everything = 0;
    if (!shown) {
        failures++;
    }
}
