/*
 * --mouse-camera (src/features/camera/mouse_camera.c, with camera_control.c's tilt): which way the
 * mouse turns the camera, when the pointer is held, how much a tick takes, and what a wall leaves.
 */

#include "../../src/features/camera/camera_control.c"
#undef MODULE
#undef FIELD_MODE
#undef FOLLOW_CAMERA
#define enabled mouse_enabled
#define inverted mouse_inverted
#include "../../src/features/camera/mouse_camera.c"
#undef enabled
#undef inverted

#include <stdio.h>

PadRecord *pad_record_table[6];
int32_t player_control_locked;
int32_t field_menu_open;
int32_t main_mode = 6;
static int32_t kind = 1;
int32_t camera_kind_current(void) { return kind; }
void skies_log(SkiesLogLevel level, const char *module, const char *format, ...) {
    (void)level, (void)module, (void)format;
}
void skies_state_bytes(SkiesState *state, const char *name, void *data, size_t size) {
    (void)state, (void)data, (void)size, (void)name;
}

/* The mouse's right button. */
static int right_down;
int skies_mouse_right_held(void) { return right_down; }

static int pointer_held;
static float hand_x, hand_y;
int skies_mouse_hold(int hold) { return pointer_held = hold; }
void skies_mouse_take(float *x, float *y) {
    *x = hand_x;
    *y = hand_y;
    hand_x = hand_y = 0.0f;
}

void skies_mouse_peek(float *x, float *y) {
    *x = hand_x;
    *y = hand_y;
}

/* A roof's edge at `roof_height` over everything on the -x side of `roof_edge`. */
static int roof;
static uint16_t floor_flags;
static float roof_height, roof_edge, floor_height;
int32_t ground_heights_above_below(uint32_t selector, Surfaces *result, int32_t count) {
    (void)selector, (void)count;
    result->above_found = roof != 0 && result->at.x < roof_edge && result->at.y < roof_height;
    result->above = roof_height;
    result->above_flags = (uint16_t)roof;
    result->below_flags = floor_flags;
    result->below_found = result->at.y > floor_height;
    result->below = floor_height;
    return 1;
}

int32_t ground_heights_below(int32_t selector, Under *result, int32_t count) {
    (void)selector, (void)count;
    result->found = result->at.y > floor_height;
    result->height = floor_height;
    result->flags = floor_flags;
    return 1;
}

static int failures;

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            printf("line %d: %s\n", __LINE__, #condition);                                                             \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

static int near(float a, float b) { return fabsf(a - b) < 0.02f; }

static Point base = {100.0f, 14.0f, -30.0f};
static Point focus, eye;

/* A step of the camera in the open: the probes turn the point it heads for by what is asked. */
static int camera_step(int input_allowed, int request) {
    request = skies_mouse_camera_begin(&base, &focus, &eye, -0x800, input_allowed, request);
    if (request != STICK_RESET) {
        turn_about(&base, &focus, RADIANS(request), 0.0f, 50.0f);
    }
    skies_mouse_camera_end(&base, &focus, &eye);
    return request;
}

static int yaw, pitch;
static int hand(float x, float y) {
    skies_mouse_camera_begin(&base, &focus, &eye, -0x800, 1, 0); /* the camera's step runs each tick */
    hand_x = x;
    hand_y = y;
    yaw = pitch = 0;
    return skies_mouse_camera_read(1, &yaw, &pitch);
}

/* The ship's camera's step, as worldmap_flying_camera's: the eye 15 units off, at the angles it heads for. */
static int look[2], wanted[2];
static float ground = -1000.0f;
static void fly(int moves, int input_allowed, int dpad) {
    wanted[0] = -0x800; /* the view's own: from above, and to the ship's heading, 0 */
    wanted[1] = 0;
    skies_mouse_camera_fly(&base, &eye, wanted, 15.0f, ground, moves, input_allowed, dpad, look);
}

/* With --click-to-interact the pointer is free until the right button is held, on foot and behind the ship. */
static void click_to_interact_tests(void) {
    main_mode = 6;
    skies_mouse_camera_set(0, 0);
    CHECK(!skies_mouse_camera());
    skies_click_to_interact_set(1);
    CHECK(skies_mouse_camera() && skies_click_to_interact());
    for (kind = 1;; kind = 13) {
        CHECK(!hand(10.0f, 0.0f) && !pointer_held);
        right_down = 1;
        CHECK(hand(10.0f, 0.0f) && pointer_held && yaw < 0);
        right_down = 0;
        CHECK(!hand(10.0f, 0.0f) && !pointer_held);
        if (kind == 13) {
            break;
        }
    }
    kind = 1;
    /* the mouse camera as well: the same; and alone, as it was */
    skies_mouse_camera_set(1, 0);
    CHECK(!hand(10.0f, 0.0f) && !pointer_held);
    skies_click_to_interact_set(0);
    CHECK(hand(10.0f, 0.0f) && pointer_held);
    hand(0.0f, 0.0f);
    skies_mouse_camera_set(0, 0);
}

static void flying_tests(void) {
    float heading, height, length, was, yaw_between, pitch_between;
    int i;

    kind = 13;
    main_mode = 6;
    skies_mouse_camera_set(0, 0);
    eye = (Point){base.x, base.y + 15.0f * sinf(RADIANS(0x800)), base.z + 15.0f * cosf(RADIANS(0x800))};
    skies_mouse_camera_turn(0, 0, 0);
    fly(1, 1, 0);
    CHECK(wanted[0] == -0x800 && wanted[1] == 0 && look[0] == 0 && look[1] == 0); /* off: the console's */

    /* The pointer is held behind the ship, and a tick turns 15 degrees at most. */
    skies_mouse_camera_set(1, 0);
    fly(1, 1, 0);
    CHECK(wanted[0] == -0x800 && wanted[1] == 0);
    hand_x = 400.0f;
    CHECK(skies_mouse_camera_read(1, &yaw, &pitch) && pointer_held && yaw == -FLYING_PER_TICK);
    waiting_yaw = 0.0f;

    /* A turn is there at once: in the angles it heads for, in its own, and the eye that is seen from. */
    skies_mouse_camera_turn(-0x800, 0x400, 0);
    fly(1, 1, 0);
    CHECK(wanted[1] == -0x800 && wanted[0] == -0x400 && look[1] == -0x800 && look[0] == 0x400);
    way(&base, &eye, &heading, &height, &length);
    CHECK(near(heading, RADIANS(-0x800)) && near(height, RADIANS(0x400)) && near(length, 15.0f));
    fly(1, 1, 0); /* one read's turn is one step's */
    CHECK(look[1] == 0 && look[0] == 0 && wanted[1] == -0x800);

    /* Up and down it stops at 60 degrees in all, and turning back answers at once. */
    for (i = 0; i < 10; i++) {
        skies_mouse_camera_turn(0, 0x800, 0);
        fly(1, 1, 0);
    }
    CHECK(wanted[0] == FLYING_STEEPEST);
    skies_mouse_camera_turn(0, -0x100, 0);
    fly(1, 1, 0);
    CHECK(wanted[0] == FLYING_STEEPEST - 0x100);
    /* Near the ground the eye stays over it; the console's own angle is left alone. */
    ground = base.y - 3.0f - 7.5f;
    fly(1, 1, 0);
    CHECK(near(RADIANS(wanted[0]), 3.14159265f / 6.0f));
    ground = base.y;
    fly(1, 1, 0);
    CHECK(wanted[0] <= 0 && wanted[0] >= -1);
    ground = -1000.0f;

    /* All the way round, and past it. */
    for (i = 0; i < 40; i++) {
        skies_mouse_camera_turn(0x800, 0, 0);
        fly(1, 1, 0);
        CHECK(wanted[1] >= -0x8000 && wanted[1] <= 0x8000);
    }

    /* The hand rests: the look stays a second and a half, then goes back while the ship flies on, gently. */
    fly(1, 1, 9); /* the D-pad picks a view: the look is gone */
    CHECK(wanted[1] == 0 && wanted[0] == -0x800);
    for (i = 0; i < 4; i++) {
        skies_mouse_camera_turn(0x800, 0, 0);
        fly(1, 1, 0);
    }
    for (i = 0; i < RESTS; i++) {
        skies_mouse_camera_turn(0, 0, 0);
        fly(1, 1, 0);
    }
    CHECK(wanted[1] == 0x2000);
    fly(0, 1, 0);
    for (i = 0; i < 300; i++) { /* it hovers: it stays */
        skies_mouse_camera_turn(0, 0, 0);
        fly(0, 1, 0);
    }
    CHECK(wanted[1] == 0x2000);
    fly(1, 1, 0);
    for (was = (float)wanted[1], i = 0; i < 150; i++) {
        /* The live step's look ahead is what the next read and step then do, and changes nothing. */
        int ahead_yaw;
        skies_mouse_camera_ahead(1);
        fly(1, 1, 0);
        ahead_yaw = wanted[1];
        skies_mouse_camera_ahead(0);
        skies_mouse_camera_turn(0, 0, 0);
        fly(1, 1, 0);
        CHECK(wanted[1] == ahead_yaw);
        CHECK((float)wanted[1] <= was && was - (float)wanted[1] < (float)0x200 && look[1] == 0);
        was = (float)wanted[1];
    }
    CHECK(wanted[1] == 0);

    /* Between two ticks, what the hand has moved so far, limited as the next step will limit it, and kept for it. */
    hand_x = -10.0f;
    hand_y = 0.0f;
    CHECK(skies_mouse_camera_between(1, &yaw_between, &pitch_between) && yaw_between > 181.0f && yaw_between < 183.0f &&
          pitch_between == 0.0f && hand_x == -10.0f);
    yaw_between = 0.0f;
    pitch_between = 0x9000;
    CHECK(skies_mouse_camera_between(0, &yaw_between, &pitch_between) && pitch_between == (float)FLYING_PER_TICK);

    /* A scene has the ship: no turn, the look goes, and the pointer is let go. */
    skies_mouse_camera_turn(0x800, 0, 0);
    fly(1, 1, 0);
    for (i = 0; i < 60; i++) {
        skies_mouse_camera_read(1, &yaw, &pitch);
        skies_mouse_camera_turn(0x100, 0, 0);
        fly(1, 0, 0);
        CHECK(look[1] == 0);
    }
    CHECK(wanted[1] == 0 && !pointer_held && !skies_mouse_camera_between(1, &yaw_between, &pitch_between));

    /* On foot again: nothing of it is left. */
    fly(1, 1, 0);
    skies_mouse_camera_turn(0x800, 0, 0);
    fly(1, 1, 0);
    kind = 1;
    skies_mouse_camera_turn(0, 0, 0);
    CHECK(look_yaw == 0.0f && look_pitch == 0.0f);
    skies_mouse_camera_set(0, 0);
}

/* A turn by `turn` a read, with the mouse or the stick, past the corner of a house, as measured in the game
 * (2026-12-29): a turn every second step, and the walls pull the point in from 44 units to 18.5, in the
 * turn's own step or (`late`) the one after. The way to where the camera heads meets the corner `phase` into a
 * read. The stick's eye is 8 degrees behind there. Gives the eye's heading behind the corner, in degrees, and
 * its distance from him after each step. */
#define STEPS 40
#define FAR_OUT 44.0f
#define AT_WALL 18.5f
typedef struct Path {
    float behind[STEPS], out[STEPS];
} Path;
static Path past_corner(int turn, int with_mouse, float phase, int late) {
    const float corner = ((with_mouse ? 0.0f : 2.0f) + phase) * RADIANS(turn) + (with_mouse ? 1.2f : 0.0f);
    float at = 0.0f, reach = FAR_OUT, heading, height;
    int count = 0, now;
    Path path;

    focus = eye = (Point){base.x, base.y, base.z + FAR_OUT};
    to_come_in = 0.0f;
    last_length = FAR_OUT;
    for (now = 0; count < STEPS; now++) {
        const int turns = now % 2 == 0;

        if (turns) {
            at += RADIANS(turn);
            skies_mouse_camera_turn(with_mouse ? turn : 0, 0, 0);
        }
        if (turns != late && at >= corner) {
            reach = AT_WALL;
        }
        skies_mouse_camera_begin(&base, &focus, &eye, 0, 1, with_mouse || !turns ? 0 : turn);
        focus = (Point){base.x + reach * sinf(at), base.y, base.z + reach * cosf(at)};
        skies_mouse_camera_end(&base, &focus, &eye);
        eye.x += (focus.x - eye.x) * 0.2f;
        eye.z += (focus.z - eye.z) * 0.2f;
        if (reach == AT_WALL) {
            way(&base, &eye, &heading, &height, &path.out[count]);
            path.behind[count++] = wrapped(heading - corner) * (180.0f / 3.14159265f);
        }
    }
    return path;
}

/* The stick's distance at that heading, between its steps. */
static float stick_out(const Path *stick, float behind) {
    int tick = 1;

    while (tick < STEPS - 1 && stick->behind[tick] < behind) {
        tick++;
    }
    return stick->out[tick - 1] + (stick->out[tick] - stick->out[tick - 1]) * (behind - stick->behind[tick - 1]) /
                                      (stick->behind[tick] - stick->behind[tick - 1]);
}

/* Under the edge of a roof (Pirate Isle's, 2026-12-31: the point the camera heads for just under its ceiling). */
static void ceiling_tests(void) {
    const Point high = {base.x, base.y + 10.0f, base.z + 49.0f};
    Point low = high;

    roof = 0x1400;
    roof_height = high.y + 0.4f;
    roof_edge = 1000.0f;
    /* The stick's camera, or one he walks with, is the console's. */
    placed = 0;
    CHECK(skies_mouse_camera_height(&base, &high) == high.y);
    /* The mouse's stays under it. */
    placed = 1;
    CHECK(near(skies_mouse_camera_height(&base, &high), roof_height - UNDER_CEILING));
    /* Not nearer to a floor than the probes go: a boardwalk under it. */
    floor_height = high.y - 11.0f;
    CHECK(near(skies_mouse_camera_height(&base, &high), high.y - 2.0f));
    floor_height = high.y - 7.0f;
    CHECK(skies_mouse_camera_height(&base, &high) == high.y);
    /* The roof's own slope below it is no floor. */
    floor_flags = CEILING;
    CHECK(near(skies_mouse_camera_height(&base, &high), roof_height - UNDER_CEILING));
    floor_flags = 0;
    floor_height = 0.0f;
    /* Never under the point it looks at, and nothing from a floor above or a ceiling far up. */
    roof_height = base.y + 2.0f;
    low.y = base.y + 1.9f;
    CHECK(near(skies_mouse_camera_height(&base, &low), base.y));
    roof_height = high.y + UNDER_CEILING + 0.1f;
    CHECK(skies_mouse_camera_height(&base, &high) == high.y);
    roof_height = high.y + 0.4f;
    roof = 0x1000;
    CHECK(skies_mouse_camera_height(&base, &high) == high.y);
    /* It heads down before it is under the edge: 10 degrees are 8.5 units here. */
    roof = 0x1400;
    roof_edge = high.x - 8.0f;
    CHECK(near(skies_mouse_camera_height(&base, &high), roof_height - UNDER_CEILING));
    roof_edge = high.x - 9.0f;
    CHECK(skies_mouse_camera_height(&base, &high) == high.y);
    /* A boardwalk between the eye and where it heads: over it in one step, and no higher than there. */
    skies_mouse_camera_set(1, 0);
    low.y = high.y - 15.0f;
    floor_height = high.y - 10.0f;
    CHECK(near(skies_mouse_camera_over(&high, &low), high.y - 1.0f));
    floor_height = high.y - 5.0f;
    CHECK(skies_mouse_camera_over(&high, &low) == high.y);
    floor_flags = CEILING;
    CHECK(skies_mouse_camera_over(&high, &low) == low.y);
    floor_flags = 0;
    placed = 0;
    CHECK(skies_mouse_camera_over(&high, &low) == low.y);
    placed = 1;
    floor_height = 0.0f;
    CHECK(skies_mouse_camera_over(&high, &low) == low.y);
    skies_mouse_camera_set(0, 0);
    roof = 0;
    placed = 0;
}

int main(void) {
    /* Behind him, looking along -z, 11.25 degrees up. */
    const Point start = {100.0f, 14.0f + 50.0f * sinf(RADIANS(0x800)), -30.0f + 50.0f * cosf(RADIANS(0x800))};
    float heading, height, length;
    int angle, i;
    float distance;

    ceiling_tests();
    focus = eye = start;

    /* Off: nothing is held, read or turned. */
    CHECK(!hand(50, 50) && !pointer_held && !skies_camera_control());

    skies_mouse_camera_set(1, 0);
    CHECK(skies_camera_control());
    CHECK(skies_camera_control_dpad(BUTTON_UP) == 0); /* the D-pad stays the console's */

    /* A tenth of a degree a count: right turns the heading down, as the C-stick's right does. */
    CHECK(hand(100, 0) && pointer_held && yaw == -1820 && pitch == 0);
    CHECK(hand(0, -100) && pitch >= 1820 && pitch <= 1821); /* up looks up */
    skies_mouse_camera_set(1, 1);
    CHECK(hand(0, -100) && pitch < 0);
    skies_mouse_camera_set(1, 0);
    CHECK(skies_mouse_sensitivity_set(200) && hand(10, 0) && yaw >= -365 && yaw <= -363);
    CHECK(!skies_mouse_sensitivity_set(5) && skies_mouse_sensitivity_set(10));
    /* A slow hand's parts of a unit add up. */
    for (i = 0, angle = 0; i < 10; i++) {
        hand(1, 0);
        angle += yaw;
    }
    CHECK(angle <= -17 && angle >= -20);
    skies_mouse_sensitivity_set(100);

    /* A flick goes over several ticks, none over 18 degrees; and never more than a quarter turn. */
    hand(400, 0);
    CHECK(yaw == -TURN_PER_TICK);
    CHECK(hand(0, 0) && yaw == -TURN_PER_TICK);
    for (i = 0; i < 20; i++) {
        hand(0, 0);
    }
    CHECK(yaw == 0);
    for (hand(100000, 0), angle = yaw, i = 0; i < 20; i++) {
        hand(0, 0);
        angle += yaw;
    }
    CHECK(angle <= -TURN_WAITING + 1 && angle >= -TURN_WAITING - 1);

    /* The pointer goes back for menus, battles, fixed views and the port's own pages, and what was
     * waiting goes with it. */
    hand(400, 0);
    player_control_locked = 1;
    CHECK(!hand(50, 0) && !pointer_held);
    player_control_locked = 0;
    CHECK(!hand(0, 0) && pointer_held);
    main_mode = 7;
    CHECK(!hand(50, 0) && !pointer_held);
    main_mode = 6;
    kind = 5;
    CHECK(!hand(50, 0) && !pointer_held);
    kind = 1;
    field_menu_open = 1;
    CHECK(!hand(50, 0) && !pointer_held);
    field_menu_open = 0;
    /* A fixed view: the camera's step reads no input. A read or two without a step is no such thing. */
    CHECK(!hand(0, 0) && pointer_held);
    skies_mouse_camera_read(1, &yaw, &pitch);
    CHECK(pointer_held);
    for (i = 0; i < READS_WITHOUT_STEP; i++) {
        skies_mouse_camera_begin(&base, &focus, &eye, -0x800, 0, 0);
        skies_mouse_camera_read(1, &yaw, &pitch);
    }
    CHECK(!pointer_held);
    CHECK(!skies_mouse_camera_read(0, &yaw, &pitch) && !pointer_held);

    /* A turn to the right, a quarter of the way in five ticks: the camera ends on his left (-x), so
     * that it looks along +x, at the same distance and height, with the eye on the point it heads for. */
    for (i = 0; i < 8; i++) {
        skies_mouse_camera_turn(-0x800, 0, 0);
        camera_step(1, 0);
    }
    CHECK(near(focus.x, 100.0f - 50.0f * cosf(RADIANS(0x800))) && near(focus.z, base.z) && near(focus.y, start.y));
    CHECK(near(eye.x, focus.x) && near(eye.y, focus.y) && near(eye.z, focus.z));

    /* One read's turn is one step's. */
    camera_step(1, 0);
    CHECK(near(focus.z, base.z));

    /* Up looks up: the eye goes down, the wanted angle with it, and it stops 11.25 degrees below
     * the area's (level, here). */
    skies_mouse_camera_turn(0, 0x400, 0);
    camera_step(1, 0);
    way(&base, &eye, &heading, &height, &length);
    CHECK(near(height, RADIANS(0x400)) && near(length, 50.0f));
    distance = 50.0f;
    angle = -0x800;
    CHECK(skies_camera_control_apply(&distance, &angle, 1) == 1 && angle == -0x400 && distance == 50.0f);
    skies_mouse_camera_turn(0, 0x7000, 0);
    camera_step(1, 0);
    way(&base, &eye, &heading, &height, &length);
    CHECK(near(height, 0.0f));

    /* A wall: the probes put the point 20 away and stopped half the turn. The eye comes with it. */
    focus = eye = start;
    skies_mouse_camera_turn(-TURN_PER_TICK, 0, 0);
    CHECK(skies_mouse_camera_begin(&base, &focus, &eye, -0x800, 1, 0) == -TURN_PER_TICK);
    turn_about(&base, &focus, RADIANS(-0x400), 0.0f, 20.0f);
    skies_mouse_camera_end(&base, &focus, &eye);
    CHECK(near(eye.x, focus.x) && near(eye.y, focus.y) && near(eye.z, focus.z));

    /* At the stick's speed the eye comes in over a few ticks, and stays behind on the turn meanwhile. */
    focus = eye = start;
    skies_mouse_camera_turn(-STICK_TURN, 0, 0);
    skies_mouse_camera_begin(&base, &focus, &eye, -0x800, 1, 0);
    turn_about(&base, &focus, RADIANS(-STICK_TURN), 0.0f, 20.0f);
    skies_mouse_camera_end(&base, &focus, &eye);
    way(&base, &eye, &heading, &height, &length);
    CHECK(near(heading, 0.0f) && near(length, 35.0f));
    /* Then faster: what is left of the way in, after the step's own easing, goes at once. */
    turn_about(&base, &eye, 0.0f, 0.0f, 20.0f + 15.0f * EASED_LEFT);
    skies_mouse_camera_turn(-QUICK_TURN, 0, 0);
    skies_mouse_camera_begin(&base, &focus, &eye, -0x800, 1, 0);
    turn_about(&base, &focus, RADIANS(-QUICK_TURN), 0.0f, 20.0f);
    skies_mouse_camera_end(&base, &focus, &eye);
    way(&base, &eye, &heading, &height, &length);
    CHECK(near(length, 20.0f) && near(heading, RADIANS(-QUICK_TURN)));

    /* Past the corner of a house, at any speed and whichever step the wall pulls in: from 2 degrees behind it,
     * the eye is no more than a step's way further out than the stick's is there, whose view the house doesn't
     * cover, and after one more step it is as far in. */
    {
        const Path stick = past_corner(STICK_TURN, 0, 0.5f, 1);
        float worst[2] = {0.0f, 0.0f};
        int phase, late;

        for (angle = 0x80; angle <= TURN_PER_TICK; angle += 0x40) {
            for (phase = 0; phase < 16; phase++) {
                const Path mouse = past_corner(angle, 1, (float)(phase / 2) / 8.0f, phase % 2);
                for (i = 0; i < STEPS && mouse.behind[i] < stick.behind[STEPS - 1]; i++) {
                    late = i > 0;
                    if (mouse.behind[i] >= 2.0f) {
                        worst[late] = fmaxf(worst[late], mouse.out[i] - stick_out(&stick, mouse.behind[i]));
                    }
                }
            }
        }
        printf("past a corner, further out than the stick at worst: %.1f in the first step, %.1f after\n", worst[0], worst[1]);
        CHECK(worst[0] < 6.0f && worst[1] < 1.0f);
    }

    /* An eye that trails (he runs) keeps trailing by as much. */
    focus = start;
    eye = start;
    turn_about(&base, &eye, RADIANS(0x300), 0.0f, 56.0f);
    skies_mouse_camera_turn(-0x800, 0, 0);
    camera_step(1, 0);
    way(&base, &eye, &heading, &height, &length);
    CHECK(near(heading, RADIANS(-0x500)) && near(length, 56.0f));

    /* No input while a script has him: the turn is dropped, not kept. */
    focus = start;
    skies_mouse_camera_turn(-0x800, 0, 0);
    CHECK(camera_step(0, 0) == 0 && camera_step(1, 0) == 0);
    CHECK(near(focus.x, start.x) && near(focus.z, start.z));

    /* With the stick, both; with L + R, the stick's alone. */
    focus = eye = start;
    skies_mouse_camera_turn(-0x100, 0, 0);
    CHECK(camera_step(1, -0x200) == -0x300);
    skies_mouse_camera_turn(-0x100, 0, 0);
    CHECK(camera_step(1, STICK_RESET) == STICK_RESET);

    /* The step takes no turn from an eye that trails by 22.5 degrees: it is brought within that. */
    focus = eye = start;
    turn_about(&base, &eye, RADIANS(0x2000), 0.0f, 50.0f);
    skies_mouse_camera_turn(-0x100, 0, 0);
    skies_mouse_camera_begin(&base, &focus, &eye, -0x800, 1, 0);
    way(&base, &eye, &heading, &height, &length);
    CHECK(near(heading, RADIANS(TRAIL_MOST)) && near(length, 50.0f));

    /* The camera stays where the mouse put it until he walks or the stick turns it. */
    CHECK(skies_mouse_camera_placed(0) && camera_step(1, 0) == 0 && skies_mouse_camera_placed(0));
    CHECK(!skies_mouse_camera_placed(1) && !skies_mouse_camera_placed(0));
    skies_mouse_camera_turn(-0x100, 0, 0);
    camera_step(1, 0);
    CHECK(skies_mouse_camera_placed(0) && camera_step(1, 0x200) == 0x200 && !skies_mouse_camera_placed(0));

    /* Automatic saves ask whether the hand moved it: once for each time it did. */
    CHECK(skies_mouse_camera_moved() && !skies_mouse_camera_moved());
    skies_mouse_camera_turn(0, 0, 0);
    CHECK(!skies_mouse_camera_moved());
    skies_mouse_camera_turn(0, -1, 0);
    skies_mouse_camera_turn(0, 0, 0);
    CHECK(skies_mouse_camera_moved());

    /* Off again: the tilt goes, unless a replay is turning the camera. */
    skies_mouse_camera_set(0, 0);
    CHECK(!skies_camera_control() && !pointer_held);
    skies_mouse_camera_turn(5, 0, 1);
    CHECK(skies_camera_control());

    replayed = 0;
    click_to_interact_tests();
    flying_tests();

    if (failures == 0) {
        printf("mouse camera: all tests passed\n");
    }
    return failures != 0;
}
