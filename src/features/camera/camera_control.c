/*
 * Camera control (--camera-control, docs/camera-control.md): on foot, the right stick's
 * up and down tilts the follow camera and the D-pad's up and down zooms it, from the
 * area's own angle and distance; the D-pad no longer walks Vyse on foot (the stick does).
 * L + R, which swings the camera back behind him on the console, also puts the tilt and
 * zoom back. Off by default, so the camera is the console's and a recorded session
 * replays as played.
 *
 * The follow camera (kind 1, camera_follow_step in src/game/field/field_camera.c) places
 * its eye with two collision probes (camera_probe_step_toward, camera_probe_resolve) that
 * ease the pitch toward the wanted angle at +0x104 (the area's angle +0x100, plus the
 * ground's slope) and reach out to the distance at +0xD0 (50 units, or the area's own).
 * The step hands those two to skies_camera_control_apply before its probes run and puts
 * them back after, so the record keeps the area's values and the player's tilt and zoom
 * live here, carried from area to area. The probes then pull the eye in at walls and
 * ceilings as they do for the console's angle and distance, and their easing smooths
 * the change.
 *
 * Input is read only when the console's step reads its turn input (no camera flag 0x10,
 * no script holding the player) and the player has free control (player_control_locked clear),
 * so cutscenes, messages and menus never move it. The right stick's left and right
 * still turn the camera as the console does; nothing on foot reads its up and down. Z,
 * the first zoom button, is START on foot and toggles the minimap.
 */

#include "../savestate/save_state.h"
#include "platform.h"

#include <math.h>
#include <stdint.h>

#define MODULE "skies::camera"

/* The game's pad records (host table of six pointers, config/retail_data.json), at their
 * retail layout (controller_read_pads). */
typedef struct PadRecord {
    uint32_t held_00;
    uint32_t not_held_04;
    uint32_t pressed_08;
    uint32_t released_0C;
    uint16_t trigger_right;
    uint16_t trigger_left;
    int16_t stick_x;
    int16_t stick_y;
    int16_t substick_x;
    int16_t substick_y;
} PadRecord;
extern PadRecord *pad_record_table[6];

extern int32_t player_control_locked; /* 1 while the player has no free control */
extern int32_t main_mode; /* main mode: 6 field, 7 battle */
extern int32_t camera_kind_current(void);

#define BUTTON_DOWN 0x04
#define BUTTON_UP 0x08
#define BUTTON_R 0x20
#define BUTTON_L 0x40

#define FIELD_MODE 6     /* main_mode: the field (7 is a battle) */
#define FOLLOW_CAMERA 1  /* camera_kind_current while the follow camera runs */

/* camera_input_step divides the C-stick by 44 (lbl_80348B5C): its full throw. */
#define STICK_FULL 44.0f
/* Below this the stick is at rest (a worn stick drifts a few units). */
#define STICK_REST 6

/* Angles are the game's 16-bit units (0x10000 a turn). Less is higher: the console's
 * -0x800 puts the eye about 11 degrees above Vyse's head height, looking down. */
#define TILT_PER_TICK 0x100      /* at full throw: about 42 degrees a second at 30 ticks */
#define TILT_HIGHEST (-0x1C00)   /* about 39 degrees above the area's angle */
#define TILT_LOWEST 0x0800       /* about 11 degrees below it */
#define ANGLE_HIGHEST (-0x3000)  /* never steeper than 67.5 degrees down */
#define ANGLE_LOWEST 0x0400      /* nor more than 5.6 degrees below level */

#define ZOOM_PER_TICK 0.025f     /* while the D-pad is held */
#define ZOOM_NEAREST 0.5f
#define ZOOM_FARTHEST 1.6f

/* Ticks the follow camera runs its full resolve for after a change (see _apply). */
#define SETTLE_TICKS 45

static int enabled;
static int inverted;

/* The player's tilt (added to the wanted angle) and zoom (times the distance). */
static int32_t tilt;
static float zoom = 1.0f;
static int settle;
static unsigned int dpad;   /* D-pad up and down this frame, on foot (_dpad) */
static int reset_was_held;

void skies_camera_control_enable(int on, int invert_tilt) {
    enabled = on;
    inverted = invert_tilt;
    if (on) {
        skies_log(SKIES_LOG_INFO, MODULE, "camera control on: right stick up and down tilts%s, D-pad up and down zooms",
                  invert_tilt ? " (inverted)" : "");
    } else {
        zoom = 1.0f;
        if (!skies_mouse_camera()) {
            tilt = 0;
        }
    }
}

/* Whether the player tilts or zooms the camera at all: with the stick, or the mouse (mouse_camera.c). */
int skies_camera_control(void) { return enabled || skies_mouse_camera(); }

static int32_t tilted(int angle) {
    /* The wanted angle as a signed 16-bit angle, tilted and kept in range. */
    const int32_t wanted = (int32_t)(int16_t)(uint16_t)angle + tilt;
    return tilt == 0 ? wanted : wanted < ANGLE_HIGHEST ? ANGLE_HIGHEST : wanted > ANGLE_LOWEST ? ANGLE_LOWEST : wanted;
}

static void tilt_by(int32_t units) {
    tilt += units;
    if (tilt < TILT_HIGHEST) {
        tilt = TILT_HIGHEST;
    } else if (tilt > TILT_LOWEST) {
        tilt = TILT_LOWEST;
    }
    settle = SETTLE_TICKS;
}

/* The mouse's tilt (mouse_camera.c), above 0 to look up, on the area's angle: returns how far the
 * wanted angle went, less than asked at the limits. The follow camera's step then runs its full
 * resolve for a while, as after the stick's (_apply), which a turn alone needs too. */
int skies_camera_control_tilt(int units, int angle) {
    const int32_t before = tilted(angle);
    tilt_by(units);
    return tilted(angle) - before;
}

static float stick(int16_t value) {
    float v;

    if (value > -STICK_REST && value < STICK_REST) {
        return 0.0f;
    }
    v = (float)value / STICK_FULL;
    if (v > 1.0f) {
        v = 1.0f;
    } else if (v < -1.0f) {
        v = -1.0f;
    }
    return v;
}

static void read_input(void) {
    const PadRecord *pad = pad_record_table[0];
    float v;

    if (pad == NULL) {
        return;
    }
    /* L + R: the console's swing back behind him (camera_input_step); put ours back too. */
    if ((pad->held_00 & (BUTTON_L | BUTTON_R)) == (BUTTON_L | BUTTON_R)) {
        if (!reset_was_held && (tilt != 0 || zoom != 1.0f)) {
            skies_log(SKIES_LOG_INFO, MODULE, "tilt and zoom reset");
            tilt = 0;
            zoom = 1.0f;
            settle = SETTLE_TICKS;
        }
        reset_was_held = 1;
        return;
    }
    reset_was_held = 0;

    /* D-pad up comes closer, down goes back (skies_camera_control_dpad). */
    if (dpad == BUTTON_UP || dpad == BUTTON_DOWN) {
        zoom *= dpad == BUTTON_UP ? 1.0f - ZOOM_PER_TICK : 1.0f + ZOOM_PER_TICK;
        if (zoom < ZOOM_NEAREST) {
            zoom = ZOOM_NEAREST;
        } else if (zoom > ZOOM_FARTHEST) {
            zoom = ZOOM_FARTHEST;
        }
        settle = SETTLE_TICKS;
    }

    v = enabled ? stick(pad->substick_y) : 0.0f; /* the mouse alone leaves the stick as it was */
    if (v != 0.0f) {
        /* Up looks up: the eye goes lower (a larger angle). Inverted, up raises it. */
        tilt_by((int32_t)((float)TILT_PER_TICK * (inverted ? -v : v)));
    }
}

/*
 * Called by controller_update_directions with the active pad's buttons before it turns
 * a deflected stick into D-pad bits. On the console a held D-pad, with the stick at
 * rest, is made the stick, so it walks Vyse; with camera control, on foot with free
 * control and the follow camera, its up and down zoom instead and the D-pad no longer
 * walks him. Menus, battles and the world map keep it (they are not the follow camera or
 * not the field mode, or the player has no free control). Returns 1 when the caller should
 * leave the D-pad out of the stick.
 */
int skies_camera_control_dpad(unsigned int held) {
    dpad = 0;
    if (!enabled || main_mode != FIELD_MODE || player_control_locked != 0 || camera_kind_current() != FOLLOW_CAMERA) {
        return 0;
    }
    dpad = held & (BUTTON_UP | BUTTON_DOWN);
    return 1;
}

/*
 * Returns 1 while the tilt or zoom has lately changed. Standing still, the console's step
 * takes its mode 2 (camera_follow_heading_step), which writes the pitch only when the
 * heading changes and lets the distance only shrink, so a new tilt or zoom would wait
 * until Vyse moved (and a low tilt pulled the eye in for good). The step answers 1 by
 * running the full resolve there (camera_follow_heading_resolve), as camera_follow_dispatch
 * does while he walks. (Forcing its mode 3 instead skipped the player tracking, and the
 * camera stayed behind while he walked away: Mac run, 2026-11-24.)
 */
int skies_camera_control_apply(float *distance, int *angle, int input_allowed) {
    if (!skies_camera_control()) {
        return 0;
    }
    if (input_allowed && player_control_locked == 0) {
        read_input();
    }
    if (tilt != 0) {
        *angle = tilted(*angle);
    }
    *distance *= zoom;
    if (settle > 0) {
        settle--;
        return 1;
    }
    return 0;
}

/*
 * Field of view (--field-of-view <percent>, docs/camera-control.md "Field of view"; the cheats
 * menu's Tools page changes it during play). Every 3D camera's view angle passes through
 * skies_camera_field_of_view on its way to view_set_field_of_view (render_camera_look_through,
 * src/engine/render/camera.c), which widens the view by the percent: the width the screen
 * shows at a given distance, so 120 shows a fifth more on each axis. The game's own records
 * keep its angle, and its culling and its 3D-to-screen positions follow the projection it
 * builds from the result. 100 (the default) passes the angle through untouched.
 */
static int field_of_view = 100;

int skies_field_of_view_set(int percent) {
    if (percent < 50 || percent > 200) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--field-of-view %d: expected a percent, 50 to 200", percent);
        return 0;
    }
    if (percent != field_of_view) {
        skies_log(SKIES_LOG_INFO, MODULE, "field of view %d%%", percent);
    }
    field_of_view = percent;
    return 1;
}

int skies_field_of_view_get(void) { return field_of_view; }

/*
 * skies_camera_field_of_view (port; --field-of-view).
 * Game: called by render_camera_look_through with the camera's view angle.
 * In: the angle, in the game's units (0x10000 a turn).
 * Out: the angle whose half-angle tangent is the percent of the given one's, below a half
 *   turn; the angle itself at 100.
 * Side effects: none.
 * Confirmed: not yet run.
 */
int32_t skies_camera_field_of_view(int32_t angle) {
    double half;
    double wider;
    if (field_of_view == 100 || angle <= 0 || angle >= 0x8000) {
        return angle;
    }
    half = (double)angle / 65536.0 * 3.14159265358979; /* half the angle, in radians */
    wider = atan(tan(half) * (double)field_of_view / 100.0);
    angle = (int32_t)(wider / 3.14159265358979 * 65536.0 + 0.5);
    return angle < 0x7800 ? angle : 0x7800;
}

/* Save states (src/features/savestate): where the player has turned the camera. */
void skies_state_camera_control(SkiesState *state) {
    SKIES_STATE_VALUE(state, tilt);
    SKIES_STATE_VALUE(state, zoom);
    SKIES_STATE_VALUE(state, settle);
    SKIES_STATE_VALUE(state, reset_was_held);
}
