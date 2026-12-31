/*
 * The mouse camera (--mouse-camera[=inverted], --mouse-sensitivity <percent>,
 * docs/camera-control.md "The mouse"): on foot, the mouse turns the follow camera round Vyse and
 * tilts it, and on the world map it looks round the ship. Off by default, so the pointer is the
 * system's and the camera the console's.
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
 *
 * The ship's camera (worldmap_flying_camera, src/game/field/camera_kinds.c) has no turn to add to: it heads
 * for an angle from the ship's heading. So the mouse's look is an angle of its own on top of that one
 * (skies_mouse_camera_fly), which goes back to nothing while the ship flies on and the hand rests.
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

/* The surfaces nearest a point, as ground_heights_above_below (src/game/field/collision_tests.c) gives them. */
typedef struct Surfaces {
    Point at;
    float above, below;
    int16_t above_found, below_found;
    uint16_t above_flags, below_flags;
    uint8_t rest[8];
} Surfaces;
_Static_assert(sizeof(Surfaces) == 0x24, "the ground query's results are 0x24 bytes");
#define CEILING 0x400
extern int32_t ground_heights_above_below(uint32_t selector, Surfaces *result, int32_t count);

/* The surface below a point, as ground_heights_below gives it. */
typedef struct Under {
    Point at;
    float height;
    int16_t found;
    uint16_t flags;
    uint8_t rest[4];
} Under;
_Static_assert(sizeof(Under) == 0x18, "the floor query's results are 0x18 bytes");
extern int32_t ground_heights_below(int32_t selector, Under *result, int32_t count);

#define FIELD_MODE 6
#define FOLLOW_CAMERA 1 /* camera_kind_current while the follow camera runs */
#define FLYING_CAMERA 13 /* and while the world map's does, behind the ship */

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
/* The walls may pull the point in on the step after a turn's own, when the hand has just stopped or moves
 * slowly enough to skip a read: they are answered there as in the turn's own. */
#define STEPS_OF_TURN 2
#define EASED_LEFT 0.8f /* what a tick of the step's easing leaves of the eye's way */
/* The eye may trail by this when a turn comes; the step ignores one from 0x1000. */
#define TRAIL_MOST 0x0E00
#define STICK_RESET 0x10000 /* the stick's "behind him" (L + R), which is no angle */
/* The controller's reads without a step of the follow camera before the pointer goes back. */
#define READS_WITHOUT_STEP 3
/* The eye is never carried higher or lower than this: 75 degrees. */
#define STEEPEST 0x3555

/* The probes let the camera touch a ceiling, and the beams under a roof's edge hang lower than that: it stays
 * this far below. It asks this far round to each side too (10 degrees), to be down before it gets there. */
#define UNDER_CEILING 5.0f
#define ROUND 0x071C
#define OVER_FLOOR 9.0f /* as camera_probe_sample_heights keeps it */

/* Behind the ship a tick turns less, 15 degrees, since the ship's own turn comes on top of it (cutTurn, above). */
#define FLYING_PER_TICK 0x0AAA
/* How far up and down it looks round the ship, in all: 60 degrees; and how far over the ground the eye stays. */
#define FLYING_STEEPEST 0x2AAA
#define OVER_GROUND 3.0f
/* The reads (30 a second) the hand rests before the look goes back behind a ship under way, and those it takes
 * to be going back at its full rate, GOING_BACK of what is left a read. */
#define RESTS 45
#define SETS_OFF 30
#define GOING_BACK 0.08f
#define GIVEN_UP 0.15f /* the same when a scene or a script has the ship */

#define RADIANS(units) ((float)(units) * (3.14159265f / 32768.0f))

static int enabled;
static int pointer; /* --click-to-interact: the pointer stays, and the right button held turns the view */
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

/* The look round the ship, on top of its camera's own angles, in the game's units. */
static float look_yaw, look_pitch;
static float look_low, look_high; /* what the pitch may be, as of the last step */
static int rested;                       /* reads since the mouse last turned it */
static int under_way, flown_by_hand;     /* as of the last step: the ship moved; the player steers it */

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
        skies_log(SKIES_LOG_INFO, MODULE, "the mouse turns the camera on foot and round the ship%s, at %d%%",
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

void skies_click_to_interact_set(int on) {
    pointer = on;
    if (on) {
        skies_log(SKIES_LOG_INFO, MODULE, "a click interacts; the right button held turns the camera, at %d%%", sensitivity);
    }
}

int skies_click_to_interact(void) { return pointer; }

int skies_mouse_camera(void) { return enabled || pointer || replayed; }

static int flying(void) { return main_mode == FIELD_MODE && camera_kind_current() == FLYING_CAMERA; }

/* Whether the camera is the player's to turn, on foot or behind the ship: no message, menu, scene, battle or
 * fixed view. A shop's fixed view is the follow camera too, but its step reads no input. */
static int turnable(void) {
    return main_mode == FIELD_MODE && player_control_locked == 0 &&
           (camera_kind_current() == FOLLOW_CAMERA || camera_kind_current() == FLYING_CAMERA) &&
           field_menu_open == 0 && reads_since_step < READS_WITHOUT_STEP;
}

/* Whether the hand turns it now. With --click-to-interact the pointer is free, to click with, until the right
 * button is held. */
static int hand_turns(void) { return turnable() && (pointer ? skies_mouse_right_held() : enabled); }

static int whole(float *waiting) {
    const int most = flying() ? FLYING_PER_TICK : TURN_PER_TICK;
    int units;

    if (*waiting > (float)TURN_WAITING) {
        *waiting = (float)TURN_WAITING;
    } else if (*waiting < -(float)TURN_WAITING) {
        *waiting = -(float)TURN_WAITING;
    }
    units = (int)*waiting;
    if (units > most) {
        units = most;
    } else if (units < -most) {
        units = -most;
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
 * Side effects: holds the pointer while the player walks with the follow camera or flies the ship,
 *   and lets it go for everything else. With --click-to-interact, only while the right button is down.
 * Confirmed: tests/host/mouse_camera_tests.c.
 */
int skies_mouse_camera_read(int players, int *yaw, int *pitch) {
    const float scale = UNITS_PER_COUNT * (float)sensitivity / 100.0f;
    float x, y;

    if (reads_since_step < READS_WITHOUT_STEP) {
        reads_since_step++;
    }
    if (!enabled && !pointer) {
        return 0;
    }
    if (!skies_mouse_hold(players && hand_turns())) {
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

/* The look round the ship goes back behind it: once the hand has rested and the ship flies on, or at once when
 * the player no longer has it. Asked at every read of the controller. */
static void look_rests(int turned) {
    float back = 0.0f;

    rested = turned ? 0 : rested + 1;
    if (!flying()) {
        look_yaw = look_pitch = 0.0f; /* another camera since */
        return;
    }
    if (!flown_by_hand) {
        back = GIVEN_UP;
    } else if (rested <= RESTS) {
        return;
    } else if (!under_way) {
        rested = RESTS; /* it hovers: the view stays, and sets off gently once the ship does */
        return;
    } else {
        back = GOING_BACK * fminf((float)(rested - RESTS) / (float)SETS_OFF, 1.0f);
    }
    look_yaw -= look_yaw * back;
    look_pitch -= look_pitch * back;
    if (fabsf(look_yaw) < 1.0f && fabsf(look_pitch) < 1.0f) {
        look_yaw = look_pitch = 0.0f;
    }
}

void skies_mouse_camera_turn(int yaw, int pitch, int from_replay) {
    look_rests(yaw != 0 || pitch != 0);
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

/* The surfaces nearest `at`, above it and below, asked from `down` under it. */
static Surfaces surfaces(const Point *at, float down) {
    Surfaces found = {.at = {at->x, at->y - down, at->z}};
    ground_heights_above_below(0, &found, 1);
    return found;
}

/* How low the camera may go over the floor there. A sloping ceiling can be the surface below, and is none. */
static float floor_room(const Surfaces *found) {
    const int floor = found->below_found != 0 && (found->below_flags & CEILING) == 0;
    return floor ? found->below + OVER_FLOOR : -INFINITY;
}

/*
 * skies_mouse_camera_height (port; --mouse-camera).
 * Game: called by camera_follow_step once its probes have placed the point the camera heads for.
 * In: the points as for _begin.
 * Out: the height the eye goes to: the point's own or, while the mouse has the camera where it is, no higher
 *   than UNDER_CEILING below the ceilings over the point and to each side of it. Never under what it looks
 *   at, nor nearer to a floor there than the probes go. The console's probes stop at the ceiling itself, so the
 *   stick's camera can rest in the beams of a roof's edge.
 * Side effects: none. The point stays where the probes put it: the next step's start from it, and from a
 *   lower one they went under a boardwalk (Mac run, 2026-12-31).
 * Confirmed: tests/host/mouse_camera_tests.c; the fault by Mac runs, 2026-12-31 (Pirate Isle's village).
 */
float skies_mouse_camera_height(const void *base, const void *focus) {
    const Point *const from = base, *const to = focus;
    float high = to->y, low = from->y, heading, height, length;

    if (!placed || to->y <= from->y) {
        return to->y;
    }
    way(from, to, &heading, &height, &length);
    for (int side = -1; side <= 1; side++) {
        Point there = *to;
        Surfaces found;
        if (side != 0) {
            turn_about(from, &there, RADIANS(side * ROUND), 0.0f, length);
        }
        found = surfaces(&there, UNDER_CEILING);
        low = fmaxf(low, floor_room(&found));
        if (found.above_found != 0 && (found.above_flags & CEILING) != 0) {
            high = fminf(high, found.above - UNDER_CEILING);
        }
        found = surfaces(&there, 0.0f);
        low = fmaxf(low, floor_room(&found));
    }
    return fminf(fmaxf(high, low), to->y);
}

/*
 * skies_mouse_camera_over (port; --mouse-camera).
 * Game: called by camera_follow_step once the eye has gone its fifth of the way.
 * In: the point the camera heads for and the eye.
 * Out: the eye's height: its own, or over a floor that lies between it and the point's height (a
 *   boardwalk), as far as the probes keep it but no higher than the point.
 * Side effects: none. The step puts an eye that is over a ceiling back down to it, and the underside of
 *   the boards is one: easing up through them it was put back each step, for ten frames.
 * Confirmed: tests/host/mouse_camera_tests.c; Mac runs, 2026-12-31 (Pirate Isle's village).
 */
float skies_mouse_camera_over(const void *focus, const void *eye) {
    const Point *const to = focus, *const at = eye;
    Under found = {.at = {at->x, to->y, at->z}};

    if (!skies_mouse_camera() || !placed) {
        return at->y;
    }
    ground_heights_below(0, &found, 1);
    if (found.found == 0 || (found.flags & CEILING) != 0 || found.height <= at->y || found.height >= to->y) {
        return at->y;
    }
    return fminf(found.height + OVER_FLOOR, to->y);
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

static float within(float value, float low, float high) { return value < low ? low : value > high ? high : value; }

/*
 * skies_mouse_camera_fly (port; --mouse-camera).
 * Game: called by worldmap_flying_camera once it has the angles its camera heads for.
 * In: the ship's place (+0x0C), the eye the picture is seen from (+0x7C, moved), the angles the camera
 *   heads for (+0x40 pitch, +0x44 yaw, changed), its distance (+0xCC), the ground's height below the
 *   ship, whether the ship moved, whether the player steers it, and the D-pad's bits of this tick.
 * Out: this step's turn, for the camera's own angles (+0x70 pitch, +0x74 yaw), so that it is there at
 *   once and the step's easing is left with what it had.
 * Side effects: takes this tick's turn. Adds the look to the angles. The D-pad's choice of a view, which is
 *   the console's, puts the look back.
 * Confirmed: tests/host/mouse_camera_tests.c.
 */
void skies_mouse_camera_fly(const void *ship, void *eye, int *wanted, float distance, float ground, int moves,
                            int input_allowed, int dpad, int *turn) {
    const Point *at = ship;
    float heading, height, length, high = (float)FLYING_STEEPEST, room, was;

    turn[0] = turn[1] = 0;
    if (!skies_mouse_camera()) {
        return;
    }
    under_way = moves;
    flown_by_hand = input_allowed && player_control_locked == 0;
    if (flown_by_hand) {
        reads_since_step = 0;
        if (dpad != 0) {
            look_yaw = look_pitch = 0.0f;
        }
    }
    /* To look up the eye goes down, but not into the ground. */
    room = distance > 0.0f ? (at->y - ground - OVER_GROUND) / distance : 1.0f;
    if (room < 1.0f) {
        high = fminf(high, asinf(fmaxf(room, 0.0f)) * (32768.0f / 3.14159265f));
    }
    look_low = fminf(-(float)FLYING_STEEPEST - (float)wanted[0], 0.0f);
    look_high = fmaxf(high - (float)wanted[0], 0.0f); /* the console's own views go where they like */
    if (flown_by_hand && (turn_yaw != 0 || turn_pitch != 0)) {
        was = within(look_pitch, look_low, look_high);
        look_pitch = within(was + (float)turn_pitch, look_low, look_high);
        turn[0] = (int)(look_pitch - was);
        turn[1] = turn_yaw;
        look_yaw += (float)turn_yaw;
        look_yaw = look_yaw > 32768.0f ? look_yaw - 65536.0f : look_yaw < -32768.0f ? look_yaw + 65536.0f : look_yaw;
        way(at, eye, &heading, &height, &length);
        turn_about(at, eye, RADIANS(turn[1]), -RADIANS(turn[0]), length);
    }
    turn_yaw = turn_pitch = 0;
    wanted[0] += (int)within(look_pitch, look_low, look_high);
    wanted[1] += (int)look_yaw;
}

/*
 * skies_mouse_camera_between (port; --quick-controls, src/features/graphics/live_step.c).
 * Game: none; before a picture made between two ticks.
 * In: with `hand`, nothing: the turn is what the hand has moved since the game's last read. Without, the turn
 *   a replay is about to give.
 * Out: 1 with the turn round the ship, in the game's angle units, limited as the next step will limit it.
 * Side effects: none.
 * Confirmed: tests/host/mouse_camera_tests.c.
 */
int skies_mouse_camera_between(int hand, float *yaw, float *pitch) {
    if (!skies_mouse_camera() || !flying() || !flown_by_hand) {
        return 0;
    }
    if (hand) {
        const float scale = UNITS_PER_COUNT * (float)sensitivity / 100.0f;
        float x, y;
        if (!enabled) {
            return 0;
        }
        skies_mouse_peek(&x, &y);
        *yaw = waiting_yaw - x * scale;
        *pitch = waiting_pitch + (inverted ? y : -y) * scale;
    }
    *yaw = within(*yaw, -(float)FLYING_PER_TICK, (float)FLYING_PER_TICK);
    *pitch = within(*pitch, -(float)FLYING_PER_TICK, (float)FLYING_PER_TICK);
    *pitch = within(look_pitch + *pitch, look_low, look_high) - within(look_pitch, look_low, look_high);
    return *yaw != 0.0f || *pitch != 0.0f;
}

/*
 * skies_mouse_camera_ahead (port; --quick-controls, src/features/graphics/live_step.c).
 * Game: none; round the live step's own run of worldmap_flying_camera, which asks where the next tick puts it.
 * In: 1 before it, 0 after.
 * Out: none.
 * Side effects: before, the look goes back by what the next read of the controller takes off it; after,
 *   everything is as it was.
 * Confirmed: tests/host/mouse_camera_tests.c.
 */
void skies_mouse_camera_ahead(int on) {
    static struct {
        float yaw, pitch, low, high;
        int rested, under_way, by_hand, reads;
    } kept;

    if (on) {
        kept.yaw = look_yaw, kept.pitch = look_pitch, kept.low = look_low, kept.high = look_high;
        kept.rested = rested, kept.under_way = under_way, kept.by_hand = flown_by_hand, kept.reads = reads_since_step;
        look_rests(0);
    } else {
        look_yaw = kept.yaw, look_pitch = kept.pitch, look_low = kept.low, look_high = kept.high;
        rested = kept.rested, under_way = kept.under_way, flown_by_hand = kept.by_hand, reads_since_step = kept.reads;
    }
}

void skies_state_mouse_camera(SkiesState *state) {
    SKIES_STATE_VALUE(state, placed);
    SKIES_STATE_VALUE(state, replayed);
    SKIES_STATE_VALUE(state, to_come_in);
    SKIES_STATE_VALUE(state, last_length);
    SKIES_STATE_VALUE(state, turn_steps);
    SKIES_STATE_VALUE(state, turn_speed);
    SKIES_STATE_VALUE(state, look_yaw);
    SKIES_STATE_VALUE(state, look_pitch);
    SKIES_STATE_VALUE(state, rested);
    SKIES_STATE_VALUE(state, under_way);
    SKIES_STATE_VALUE(state, flown_by_hand);
}
