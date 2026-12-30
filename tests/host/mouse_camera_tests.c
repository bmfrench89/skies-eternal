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

static int pointer_held;
static float hand_x, hand_y;
int skies_mouse_hold(int hold) { return pointer_held = hold; }
void skies_mouse_take(float *x, float *y) {
    *x = hand_x;
    *y = hand_y;
    hand_x = hand_y = 0.0f;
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

/* A turn by `turn` a read, with the mouse or the stick, past the corner of a house, as measured in the game
 * (2026-12-29): the camera steps twice a read, and the walls pull the point in from 44 units to 18.5, in the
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

int main(void) {
    /* Behind him, looking along -z, 11.25 degrees up. */
    const Point start = {100.0f, 14.0f + 50.0f * sinf(RADIANS(0x800)), -30.0f + 50.0f * cosf(RADIANS(0x800))};
    float heading, height, length;
    int angle, i;
    float distance;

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

    if (failures == 0) {
        printf("mouse camera: all tests passed\n");
    }
    return failures != 0;
}
