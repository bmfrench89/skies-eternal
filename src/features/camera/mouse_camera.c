/*
 * The mouse camera (--mouse-camera[=inverted], --mouse-sensitivity <percent>,
 * docs/camera-control.md "The mouse"): on foot, the mouse turns the follow camera round Vyse and
 * tilts it. Off by default, so the pointer is the system's and the camera the console's.
 *
 * Two halves. At each of the game's reads of the controller (src/sdk/pad.c) the mouse's motion
 * since the last one becomes a turn in the game's angle units, which --record-pad notes and
 * --replay-pad hands back. Then the follow camera's step (camera_follow_step,
 * src/game/field/field_camera.c) takes the turn: _begin adds it to the stick's, the console's
 * probes turn the point the camera heads for and pull it in at walls and ceilings as they do for
 * the stick, and _end takes the eye along by what they let through.
 *
 * The stick's way in alone would not do: the step ignores a turn while the eye is more than 22.5
 * degrees behind where it is going, and the eye closes a fifth of the way a tick, so a quick mouse
 * would lose most of its motion and the rest would trail behind the hand. Taken along, the eye is
 * no further behind than before.
 */

#include "../controls/mouse.h"
#include "../savestate/save_state.h"
#include "platform.h"

#include <math.h>
#include <stdint.h>

#define MODULE "skies::camera"

typedef struct Point {
    float x, y, z;
} Point;

extern int32_t player_control_locked; /* 1 while the player has no free control */
extern int32_t main_mode;             /* main mode: 6 field, 7 battle */
extern int32_t camera_kind_current(void);
extern int32_t field_menu_open;       /* the field menu is up: it does not lock the player's control */

#define FIELD_MODE 6
#define FOLLOW_CAMERA 1 /* camera_kind_current while the follow camera runs */

/* A tenth of a degree a count at 100%, in the game's units (0x10000 a turn). */
#define UNITS_PER_COUNT (65536.0f / 3600.0f)
/* The most one tick turns, 18 degrees: --fps takes a turn of over 20 from a standing camera for a
 * cut (extern/aurora/lib/gx/replay.cpp, cutTurn). What is over waits for the next ticks, up to a
 * quarter turn. */
#define TURN_PER_TICK 0x0CCC
#define TURN_WAITING 0x4000
/* The stick's full throw in a tick. Up to it a wall brings the eye in as it does for the stick, a fifth of the
 * way a tick, and SLOW_SHARE of the rest; a faster turn brings it in sooner, and at once from QUICK_TURN
 * (9 degrees). */
#define STICK_TURN 0x02B2
#define QUICK_TURN 0x0666
#define SLOW_SHARE 0.5f
/* While it comes in it stays behind on the turn, as the stick's always is, or it would be carried round into
 * the wall: by all of the turn while more than this part of its distance is left to come in. */
#define HELD_BACK 0.3f
/* The camera steps every frame and the controller is read every second one, so a turn has a step after it
 * in which the walls may still pull the point in: they are answered as in the turn's own. */
#define STEPS_OF_TURN 2
#define EASED_LEFT 0.8f /* what a tick of the step's easing leaves of the eye's way */
/* The eye may trail by this when a turn comes; the step ignores one from 0x1000. */
#define TRAIL_MOST 0x0E00
#define STICK_RESET 0x10000 /* the stick's "behind him" (L + R), which is no angle */
/* The controller's reads without a step of the follow camera before the pointer goes back. */
#define READS_WITHOUT_STEP 3
/* The eye is never carried higher or lower than this: 75 degrees. */
#define STEEPEST 0x3555

#define RADIANS(units) ((float)(units) * (3.14159265f / 32768.0f))

static int enabled;
static int inverted;
static int sensitivity = 100;
static float waiting_yaw, waiting_pitch; /* the hand's, not yet given to the game */
static int turn_yaw, turn_pitch;         /* the game's: this tick's, for the camera's step */
static int moved;                        /* a turn since skies_mouse_camera_moved was last asked */
static int replayed;                     /* a recording has turned it: the camera is the mouse's too */

static int placed;                       /* the mouse has put the camera where it is, and he has stood since */
static float to_come_in;                /* how far the eye still is outside where walls pulled the point */
static float last_length;               /* from Vyse to where the camera headed, after the last step */
static int turn_steps, turn_speed;      /* steps left of the last turn, and how fast it was */
static int reads_since_step = READS_WITHOUT_STEP; /* since a step that reads the player's input */

/* Between _begin and _end. */
static struct {
    int on;
    int yaw, pitch;
    float heading, height, length; /* of the way from Vyse to where the camera heads, in radians and units */
} step;

void skies_mouse_camera_set(int on, int invert) {
    enabled = on;
    inverted = invert;
    if (on) {
        skies_log(SKIES_LOG_INFO, MODULE, "the mouse turns the camera on foot%s, at %d%%",
                  invert ? " (up and down inverted)" : "", sensitivity);
    } else {
        skies_mouse_hold(0);
        waiting_yaw = waiting_pitch = 0.0f;
    }
}

int skies_mouse_sensitivity_set(int percent) {
    if (percent < 10 || percent > 500) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--mouse-sensitivity %d: expected a percent, 10 to 500", percent);
        return 0;
    }
    sensitivity = percent;
    return 1;
}

int skies_mouse_camera(void) { return enabled || replayed; }

/* Whether the camera on foot is the player's to turn: no message, menu, scene, battle or fixed view.
 * A shop's fixed view is the follow camera too, but its step reads no input. */
static int on_foot(void) {
    return main_mode == FIELD_MODE && player_control_locked == 0 && camera_kind_current() == FOLLOW_CAMERA &&
           field_menu_open == 0 && reads_since_step < READS_WITHOUT_STEP;
}

static int whole(float *waiting) {
    int units;

    if (*waiting > (float)TURN_WAITING) {
        *waiting = (float)TURN_WAITING;
    } else if (*waiting < -(float)TURN_WAITING) {
        *waiting = -(float)TURN_WAITING;
    }
    units = (int)*waiting;
    if (units > TURN_PER_TICK) {
        units = TURN_PER_TICK;
    } else if (units < -TURN_PER_TICK) {
        units = -TURN_PER_TICK;
    }
    *waiting -= (float)units; /* and the part of a unit, so a slow hand isn't lost */
    return units;
}

/*
 * skies_mouse_camera_read (port; --mouse-camera).
 * Game: none; the game's read of the controller (PADRead, src/sdk/pad.c).
 * In: whether the player's hand has the game (no replay, script or menu of the port's has it).
 * Out: 1 with this tick's turn, in the game's angle units: yaw as its headings (left is above 0),
 *   pitch above 0 to look up. 0 when the mouse did not turn it.
 * Side effects: holds the pointer while the player walks with the follow camera, and lets it go
 *   for everything else.
 * Confirmed: tests/host/mouse_camera_tests.c.
 */
int skies_mouse_camera_read(int players, int *yaw, int *pitch) {
    const float scale = UNITS_PER_COUNT * (float)sensitivity / 100.0f;
    float x, y;

    if (reads_since_step < READS_WITHOUT_STEP) {
        reads_since_step++;
    }
    if (!enabled) {
        return 0;
    }
    if (!skies_mouse_hold(players && on_foot())) {
        waiting_yaw = waiting_pitch = 0.0f;
        return 0;
    }
    skies_mouse_take(&x, &y);
    waiting_yaw -= x * scale;
    waiting_pitch += (inverted ? y : -y) * scale;
    *yaw = whole(&waiting_yaw);
    *pitch = whole(&waiting_pitch);
    return *yaw != 0 || *pitch != 0;
}

void skies_mouse_camera_turn(int yaw, int pitch, int from_replay) {
    turn_yaw = yaw;
    turn_pitch = pitch;
    moved |= yaw != 0 || pitch != 0;
    replayed |= from_replay && (yaw != 0 || pitch != 0);
}

/* Whether the mouse, or a replay's, has turned the camera since this was last asked: the pad's records don't
 * show it (auto_save.c). */
int skies_mouse_camera_moved(void) {
    const int was = moved;
    moved = 0;
    return was;
}

static float between(float value, float limit) {
    const float low = limit < 0.0f ? limit : 0.0f;
    const float high = limit > 0.0f ? limit : 0.0f;
    return value < low ? low : value > high ? high : value;
}

static float wrapped(float radians) {
    while (radians > 3.14159265f) {
        radians -= 6.2831853f;
    }
    while (radians < -3.14159265f) {
        radians += 6.2831853f;
    }
    return radians;
}

/* The way from `base` to `at`: its heading (as the game's yaw grows), height angle and length. */
static void way(const Point *base, const Point *at, float *heading, float *height, float *length) {
    const float x = at->x - base->x, y = at->y - base->y, z = at->z - base->z;
    const float level = sqrtf(x * x + z * z);
    *heading = atan2f(x, z);
    *height = atan2f(y, level);
    *length = sqrtf(level * level + y * y);
}

/* Turns `at` round `base` by a yaw and up by `raise`, both in radians, to `length`. */
static void turn_about(const Point *base, Point *at, float yaw, float raise, float length) {
    const float steepest = RADIANS(STEEPEST);
    float heading, height, was;

    way(base, at, &heading, &height, &was);
    if (raise != 0.0f) {
        /* No further over the top than it is already. */
        if (raise > 0.0f) {
            raise = height + raise > steepest ? fmaxf(steepest - height, 0.0f) : raise;
        } else {
            raise = height + raise < -steepest ? fminf(-steepest - height, 0.0f) : raise;
        }
        height += raise;
    }
    heading += yaw; /* as the game's matrices turn about y (render_matrix_rotate_y) */
    at->x = base->x + sinf(heading) * cosf(height) * length;
    at->y = base->y + sinf(height) * length;
    at->z = base->z + cosf(heading) * cosf(height) * length;
}

/*
 * skies_mouse_camera_begin (port; --mouse-camera).
 * Game: called by camera_follow_step before its probes run.
 * In: the point the camera looks from Vyse at (+0xF0), the point it heads for (+0x64, moved), the
 *   eye (+0x4C, moved), the angle its pitch eases toward (+0x104, the area's), whether the step
 *   reads the player's input, and the turn the stick asks for (+0x10C).
 * Out: the turn to ask for: the stick's and the mouse's.
 * Side effects: takes this tick's turn. The point it heads for goes up or down by the pitch, and
 *   the player's tilt (camera_control.c) with it. An eye that trails too far for the step to take
 *   a turn is brought up.
 * Confirmed: tests/host/mouse_camera_tests.c.
 */
int skies_mouse_camera_begin(const void *base, void *focus, void *eye, int wanted, int input_allowed, int request) {
    const int yaw = request == STICK_RESET ? 0 : turn_yaw, pitch = turn_pitch;
    float heading, height, length, trail;

    step.on = 0;
    turn_yaw = turn_pitch = 0;
    if (input_allowed) {
        reads_since_step = 0;
    }
    if ((yaw == 0 && pitch == 0) || !input_allowed || player_control_locked != 0) {
        if (request != 0) {
            placed = 0; /* the stick has it */
        }
        return request;
    }
    step.on = 1;
    placed = 1;
    step.yaw = yaw;
    step.pitch = skies_camera_control_tilt(pitch, wanted);
    turn_steps = STEPS_OF_TURN;
    turn_speed = yaw < 0 ? -yaw : yaw;
    way(base, focus, &step.heading, &step.height, &step.length);
    /* To look up, the eye goes down. */
    turn_about(base, focus, 0.0f, -RADIANS(step.pitch), step.length);
    way(base, eye, &heading, &height, &length);
    trail = wrapped(heading - step.heading);
    if (yaw != 0 && fabsf(trail) > RADIANS(TRAIL_MOST)) {
        turn_about(base, eye, (trail > 0.0f ? RADIANS(TRAIL_MOST) : -RADIANS(TRAIL_MOST)) - trail, 0.0f, length);
    }
    return request + yaw;
}

/*
 * skies_mouse_camera_placed (port; --mouse-camera).
 * Game: called by camera_follow_step.
 * In: whether he walks.
 * Out: whether the mouse put the camera where it is and he has stood since: the step then leaves out
 *   the side probes' own turn (camera_probe_path_sides), which would push it back from an obstacle.
 * Side effects: walking gives the camera back to them.
 * Confirmed: tests/host/mouse_camera_tests.c.
 */
int skies_mouse_camera_placed(int walks) {
    if (walks) {
        placed = 0;
    }
    return placed;
}

/*
 * skies_mouse_camera_end (port; --mouse-camera).
 * Game: called by camera_follow_step once its probes have placed the point the camera heads for
 *   and before the eye goes a fifth of the way there.
 * In: the two points as for _begin, and the eye (+0x4C, moved).
 * Out: none.
 * Side effects: after a _begin that turned, takes the eye round by what the probes left of the
 *   turn. When a wall pulled the point in, the eye comes in with it, the sooner the faster the turn,
 *   and falls behind on the turn until it has, so it doesn't sweep through the wall. The step after a
 *   turn's own does that too.
 * Confirmed: tests/host/mouse_camera_tests.c.
 */
void skies_mouse_camera_end(const void *base, const void *focus, void *eye) {
    float heading, height, length, eye_heading, eye_height, eye_length;
    float yaw = 0.0f, raise = 0.0f, was, quick, held = 0.0f;

    if (!skies_mouse_camera()) {
        return;
    }
    to_come_in *= EASED_LEFT; /* the last step's easing */
    way(base, focus, &heading, &height, &length);
    was = step.on ? step.length : last_length;
    last_length = length;
    if (turn_steps == 0) {
        return;
    }
    turn_steps--;
    if (step.on) {
        yaw = between(wrapped(heading - step.heading), RADIANS(step.yaw));
        raise = between(height - step.height, -RADIANS(step.pitch));
    }
    step.on = 0;
    way(base, eye, &eye_heading, &eye_height, &eye_length);
    if (length < was) {
        to_come_in += was - length;
    }
    if (eye_length > length) {
        quick = ((float)turn_speed - (float)STICK_TURN) / (float)(QUICK_TURN - STICK_TURN);
        quick = fminf(fmaxf(quick, SLOW_SHARE), 1.0f);
        eye_length = fmaxf(eye_length - quick * to_come_in, length);
        to_come_in *= 1.0f - quick;
        held = fminf(to_come_in / (HELD_BACK * eye_length), 1.0f);
    } else {
        to_come_in = 0.0f;
    }
    turn_about(base, eye, yaw * (1.0f - held), raise, eye_length);
}

void skies_state_mouse_camera(SkiesState *state) {
    SKIES_STATE_VALUE(state, placed);
    SKIES_STATE_VALUE(state, replayed);
    SKIES_STATE_VALUE(state, to_come_in);
    SKIES_STATE_VALUE(state, last_length);
    SKIES_STATE_VALUE(state, turn_steps);
    SKIES_STATE_VALUE(state, turn_speed);
}
