/*
 * Quick moves (docs/quick-move.md): --quick-ladders, --quick-doors, --quick-diving and
 * --quick-moonfish, each off by default, so with none of them the game plays as retail does and a
 * recorded session replays exactly.
 *
 * The game calls these from the places it would otherwise run at retail speed, each
 * call marked with a "skies: --quick-..." comment. Every hook returns the retail value
 * when its option is off.
 */

#include "platform.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MODULE "skies::quick"

static int ladders;
static int doors;
static int diving;
static int moonfish;

/* How many retail frames of a ladder's rung motion one frame plays (--quick-ladders). */
#define LADDER_FACTOR 2

void skies_quick_ladders_enable(int on) { ladders = on; }
/* How many of the game's frames a door plays per frame of real time (--quick-doors[=N]). */
static unsigned int door_speed = 2;

int skies_quick_doors_enable(unsigned int speed) {
    if (speed != 0 && (speed < 2 || speed > 4)) {
        return 0;
    }
    doors = speed != 0;
    door_speed = speed != 0 ? speed : 2;
    return 1;
}
void skies_quick_diving_enable(int on) { diving = on; }
void skies_quick_moonfish_enable(int on) { moonfish = on; }

/* SKIES_QUICK_FROM=<frame>: for testing, the options take effect only from that presented
 * frame, so a recorded session replays as played up to the stretch under test. */
static unsigned int from_frame;
static int from_read;

static int active(int option) {
    if (!option) {
        return 0;
    }
    if (!from_read) {
        const char *from = getenv("SKIES_QUICK_FROM");
        from_read = 1;
        from_frame = from != NULL ? (unsigned int)strtoul(from, NULL, 10) : 0;
        if (from_frame != 0) {
            skies_log(SKIES_LOG_INFO, MODULE, "quick moves from frame %u (SKIES_QUICK_FROM)", from_frame);
        }
    }
    return skies_vi_frames() >= from_frame;
}

int skies_quick_ladders(void) { return active(ladders); }
/* Whether SKIES_QUICK_FROM is set: a test of the options on a recorded session, during whose
 * replay a door runs fast (skies_quick_door_entry), as the options' own changes do. */
static int quick_from_set(void) {
    (void)active(1);
    return from_frame != 0;
}
int skies_quick_doors(void) { return active(doors); }
int skies_quick_diving(void) { return active(diving); }
/* --quick-moonfish changes Doc's feeding scene as it loads (src/features/scripting/moonfish.c). */
int skies_quick_moonfish(void) { return active(moonfish); }

/*
 * --quick-ladders: after the player's draw has stepped a ladder motion's frame (+0x18C)
 * by its step (+0x190), steps it on by LADDER_FACTOR - 1 more steps, as retail would on
 * the following frames, but never past the last frame retail samples before the motion
 * wraps (the last f with f + step <= frame count - 1). The ladder code rebases the pose
 * on the offset it sampled last, so every rung then moves exactly retail's distance:
 * only the frames between are skipped. frame_before is +0x18C before the draw; when the
 * draw did not step it by exactly the step (it wrapped, or the motion is held), nothing
 * changes.
 */
void skies_quick_ladder_skip(void *actor, float frame_before) {
    uint8_t *bytes = actor;
    uint32_t motion_guest;
    const uint8_t *motion;
    uint32_t count;
    float frame;
    float step;
    float last;
    int i;

    if (!skies_quick_ladders()) {
        return;
    }
    memcpy(&frame, bytes + 0x18C, sizeof(frame));
    memcpy(&step, bytes + 0x190, sizeof(step));
    if (!(step > 0.0f) || frame != frame_before + step) {
        return;
    }
    memcpy(&motion_guest, bytes + 0xE8, sizeof(motion_guest));
    if (motion_guest == 0) {
        return;
    }
    motion = skies_host_address(motion_guest);
    memcpy(&count, motion + 4, sizeof(count)); /* the retail word, host order once loaded */
    last = (float)count - 1.0f;
    for (i = 1; i < LADDER_FACTOR; i++) {
        float next = frame + step;
        if (next > last) {
            break;
        }
        frame = next;
    }
    memcpy(bytes + 0x18C, &frame, sizeof(frame));
}

/*
 * --quick-ladders on a rope: the climb loops move the player by lbl_80349DD0 (0.1) a
 * sub-step while the distance moved this frame is at most limit; this returns the limit
 * that moves LADDER_FACTOR times as far in a frame. Each sub-step still checks the rope's
 * end (collision_list_follow_actor, state 0x0E), so the player stops where retail does.
 */
float skies_quick_rope_limit(float limit, float sub_step) {
    if (!skies_quick_ladders()) {
        return limit;
    }
    return (limit + sub_step) * (float)LADDER_FACTOR - sub_step;
}

/* --quick-ladders on a rope: the climbing motion's rate, LADDER_FACTOR times retail's. */
float skies_quick_rope_rate(float rate) {
    return skies_quick_ladders() ? rate * (float)LADDER_FACTOR : rate;
}

/* The player's movement globals, set from the variant's entry in player_variant_records
 * (player_change_execute and player_route_object_setup). */
extern float player_walk_motion_rate; /* +0xA0: the walking motions' rate */
extern float player_stick_speed_scale; /* +0x94: the stick's speed scale */
extern float player_stick_speed_copy; /* +0x94 again */
extern float player_run_speed; /* +0x98: the speed from which the player runs */
extern float player_walk_speed; /* +0x9C: the speed from which the player walks */

/* The diving suit's variant (id 50500, player_change_id; player_variant_index 4). */
#define DIVING_VARIANT 4
/* Its entry is index 0's halved (0.85, 0.6, 0.3, 0.5 against 1.7, 1.2, 0.6, 1.0), so
 * twice its values are the ones Vyse walks with everywhere else. */
#define DIVING_FACTOR 2.0f

/*
 * --quick-diving: once the game has set the movement globals from the variant's entry,
 * scales them together for the diving suit: the speed, the walk and run thresholds
 * (which compare against the scaled speed, so the same push of the stick picks the
 * same gait) and the walking motions' rate (so the feet keep pace with the ground).
 */
void skies_quick_diving_variant(int index) {
    if (!skies_quick_diving() || index != DIVING_VARIANT) {
        return;
    }
    player_walk_motion_rate *= DIVING_FACTOR;
    player_stick_speed_scale *= DIVING_FACTOR;
    player_stick_speed_copy *= DIVING_FACTOR;
    player_run_speed *= DIVING_FACTOR;
    player_walk_speed *= DIVING_FACTOR;
    skies_log(SKIES_LOG_INFO, MODULE, "diving suit: speed scale %.2f, motion rate %.2f", (double)player_stick_speed_scale,
              (double)player_walk_motion_rate);
}

/* --------------------------------------------------------------------------- */
/* --quick-doors */

#include "../../game/include/script_data.h"

extern int player_control_locked;  /* 1 while the player has no free control (a script drives him, a scene loads) */
extern int field_menu_allowed;  /* 0 from field_mode_setup until the area has loaded, then 1 */
extern int screen_fading;  /* 1 while the screen fades */
extern int main_mode;  /* the main mode (field, battle, ...) */
extern unsigned char field_script_state[]; /* the field script state; +0x1874 is 1 while an entry runs */
extern int message_window_is_showing(void);

/* A door that has not taken the player's control by then is not running: stop. */
#define DOOR_START_FRAMES 30
/* The longest a fast-forward may last, whatever happens (an exit's load included). */
#define DOOR_MAX_FRAMES 600

enum { DOOR_IDLE, DOOR_ARMED, DOOR_RUNNING };
enum { WARP_NONE, WARP_ASKED, WARP_LOADING, WARP_READY };

static const char *const command_names[] = {"the door's swing", "the fade", "the warp"};

#include "../savestate/kept_begin.h" /* save states keep the door under way */
static int door_state;
static int door_kind;   /* SKIES_SCRIPT_ENTRY_* bits of the entry */
static unsigned int door_number;
static unsigned int door_start;
static int door_mode;
static int door_lost;   /* the player's control has gone since the fast-forward started */
static int door_warp;   /* WARP_*: how far the stage change has got */
static unsigned int door_ready; /* the frame the next area was ready */
static int door_arrival_fade;   /* a fade has run since the next area was ready */
static double door_start_ms;
static unsigned long long door_start_ticks; /* the game's clock (--fast: virtual, 40.5 MHz) */
#include "../savestate/kept_end.h"

static double host_ms(void) {
    struct timespec now;
#ifdef __ANDROID__
    clock_gettime(CLOCK_MONOTONIC, &now); /* bionic has timespec_get only from API 29 */
#else
    timespec_get(&now, TIME_UTC);
#endif
    return (double)now.tv_sec * 1000.0 + (double)now.tv_nsec / 1e6;
}

/* Whether the field script is running an entry (field_script_state+0x1874, script_entry_select_number's
 * guard, which the script clears when it ends). */
static int script_running(void) {
    int running;
    memcpy(&running, field_script_state + 0x1874, sizeof(running));
    return running == 1;
}

static const char *door_what(void) {
    return (door_kind & SKIES_SCRIPT_ENTRY_EXIT) ? "exit" : "door";
}

static void door_go(const char *why) {
    door_state = DOOR_RUNNING;
    door_start = skies_vi_frames();
    door_start_ms = host_ms();
    door_start_ticks = skies_fast_time();
    door_mode = main_mode;
    door_lost = player_control_locked != 0;
    door_warp = WARP_NONE;
    door_arrival_fade = 0;
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s M%05u: fast-forward x%u from %s", door_start, door_what(),
              door_number, door_speed, why);
}

static void door_stop(const char *why) {
    unsigned int frames = skies_vi_frames() - door_start;
    /* The game's time: --fast's virtual clock, which also moves on while the game waits on
     * the disc; without --fast, the frames at the console's 1001/30000 s each. */
    double game_ms = skies_fast() ? (double)(skies_fast_time() - door_start_ticks) / 40500.0
                                  : (double)frames * 1001.0 / 30.0;
    door_state = DOOR_IDLE;
    skies_log(SKIES_LOG_INFO, MODULE,
              "frame %u: %s M%05u done (%s): %u frames in %.0f ms, %.0f ms of the game's time",
              skies_vi_frames(), door_what(), door_number, why, frames, host_ms() - door_start_ms, game_ms);
}

/*
 * skies_quick_door_entry (port; --quick-doors).
 * Game: called by script_entry_select_number (0x80210550) once it has started the
 *   numbered entry `number`: the entry an object's A press, an exit volume or a route
 *   marker runs, which is only ever the player's doing (a scene's own code starts its
 *   entries by name). script_entry_select_number starts nothing while an entry is
 *   running, so no event is under way.
 * In: number, the entry's number ("M%05d").
 * Out: none.
 * Side effects: when the option is on, the game keeps real time (not --fast without
 *   --pace), no replay plays (one plays its recorded speeds, unless SKIES_QUICK_FROM tries
 *   the option on it), no message is showing and the script says the entry can
 *   swing a door or change the stage (skies_script_entry_kind): if no branch of it can
 *   show a message, starts the fast-forward now (skies_quick_doors_speed, which
 *   skies_fast_forward_frame turns into the game's speed from the next frame); otherwise
 *   arms it for the moment the entry swings the door, fades or warps
 *   (skies_quick_door_command), which the branch that says "locked" never does.
 *   skies_quick_doors_frame ends it. The game's own frames are untouched.
 * Confirmed: --quick-doors runs (docs/quick-move.md).
 */
void skies_quick_door_entry(unsigned int number) {
    int kind;

    if (!skies_quick_doors()) {
        return;
    }
    kind = skies_script_entry_kind(number);
    if ((kind & (SKIES_SCRIPT_ENTRY_DOOR | SKIES_SCRIPT_ENTRY_EXIT)) == 0) {
        return; /* a conversation, a chest, a lever; some exits' empty entries start every frame */
    }
    skies_log(SKIES_LOG_DEBUG, MODULE, "frame %u: the player started M%05u (%s%s%s)", skies_vi_frames(), number,
              (kind & SKIES_SCRIPT_ENTRY_DOOR) ? "door " : "", (kind & SKIES_SCRIPT_ENTRY_EXIT) ? "exit " : "",
              (kind & SKIES_SCRIPT_ENTRY_MESSAGE) ? "message" : "");
    unsigned int recorded;
    if ((skies_fast() && !skies_paced()) || (skies_pad_replay_fast_forward(&recorded) && !quick_from_set()) ||
        door_state != DOOR_IDLE || message_window_is_showing() == 1) {
        return;
    }
    door_kind = kind;
    door_number = number;
    if (kind & SKIES_SCRIPT_ENTRY_MESSAGE) {
        door_state = DOOR_ARMED;
        return;
    }
    door_go("its start");
}

/*
 * skies_quick_door_command (port; --quick-doors).
 * Game: called by the script commands that swing a door (script_cmd_post_type6_tag14,
 *   0x801FBD9C), fade the screen (script_cmd_fade_to_black) and change the stage
 *   (script_cmd_warp_request_stage) when they start.
 * In: command, SKIES_QUICK_DOOR_SWING, _FADE or _WARP.
 * Out: none.
 * Side effects: starts the fast-forward skies_quick_door_entry armed, unless a message
 *   is showing; notes a warp, after which the fast-forward ends with the next area's load.
 * Confirmed: --quick-doors runs (docs/quick-move.md).
 */
void skies_quick_door_command(int command) {
    if (door_state == DOOR_ARMED && message_window_is_showing() != 1) {
        door_go(command_names[command]);
    }
    if (door_state == DOOR_RUNNING && command == SKIES_QUICK_DOOR_WARP && door_warp == WARP_NONE) {
        door_warp = WARP_ASKED;
    }
}

/*
 * skies_quick_doors_frame (port; --quick-doors).
 * Game: none; reads the game's control flag (player_control_locked), field-ready flag
 *   (field_menu_allowed), fade flag (screen_fading), main mode (main_mode), message window
 *   (message_window_is_showing) and whether the field script runs an entry
 *   (field_script_state+0x1874).
 * In: none.
 * Out: none.
 * Side effects: disarms an armed entry once the script has ended without swinging a door,
 *   fading or warping, or once it shows a message first (a scene with lines, or a choice
 *   before leaving, plays at the console's speed throughout). Ends a fast-forward at the first of: a
 *   message showing; the main mode changing (a battle); after a warp, the next area being
 *   ready (field_mode_setup done) with no fade running, or the end of a fade that runs
 *   then, so what the next area does once Vyse is there plays at the console's speed;
 *   with no warp, the entry having ended and the player having control; the door not
 *   taking his control within DOOR_START_FRAMES; DOOR_MAX_FRAMES in all.
 * Confirmed: --quick-doors runs (docs/quick-move.md).
 */
void skies_quick_doors_frame(void) {
    unsigned int elapsed;
    int fading;

    if (door_state == DOOR_ARMED) {
        if (!script_running() || message_window_is_showing() == 1) {
            door_state = DOOR_IDLE; /* it ended, or it talks first: a scene, not a door */
        }
        return;
    }
    if (door_state != DOOR_RUNNING) {
        return;
    }
    elapsed = skies_vi_frames() - door_start;
    fading = screen_fading != 0;
    if (player_control_locked != 0) {
        door_lost = 1;
    }
    if (door_warp == WARP_ASKED && field_menu_allowed == 0) {
        door_warp = WARP_LOADING;
    } else if (door_warp == WARP_LOADING && field_menu_allowed == 1) {
        door_warp = WARP_READY;
        door_ready = skies_vi_frames();
    }
    if (door_warp == WARP_READY && fading) {
        door_arrival_fade = 1;
    }
    if (message_window_is_showing() == 1) {
        door_stop("a message");
    } else if (main_mode != door_mode) {
        door_stop("the main mode changed");
    } else if (door_warp == WARP_READY && !fading && (door_arrival_fade || skies_vi_frames() - door_ready >= 2)) {
        door_stop(door_arrival_fade ? "the next area faded in" : "the next area is ready");
    } else if (door_warp == WARP_NONE && door_lost && player_control_locked == 0 && !fading && !script_running()) {
        door_stop("control back");
    } else if (door_warp == WARP_NONE && !door_lost && elapsed >= DOOR_START_FRAMES) {
        door_stop("never took control");
    } else if (elapsed >= DOOR_MAX_FRAMES) {
        door_stop("too long");
    }
}

/*
 * skies_quick_doors_speed (port; --quick-doors).
 * Game: none.
 * In: none.
 * Out: the door speed (--quick-doors[=N], 2 to 4) while a door fast-forwards (from skies_quick_door_entry or
 *   skies_quick_door_command to skies_quick_doors_frame's end of it), otherwise 1.
 * Side effects: none. skies_fast_forward_frame reads it once per presented frame, after
 *   skies_quick_doors_frame, and runs the game's ticks at the faster of it and the player's
 *   own fast-forward (skies_game_speed), the sound at real time as for fast-forward, and
 *   --record-pad notes the change.
 * Confirmed: Mac runs at 2x and 4x, 2026-12-16 (docs/quick-move.md).
 */
unsigned int skies_quick_doors_speed(void) { return door_state == DOOR_RUNNING ? door_speed : 1; }
