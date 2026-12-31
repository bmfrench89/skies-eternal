/*
 * The battle bar's mouse, fingers and keys (docs/controls.md, "The battle bar"): turns the window's
 * events into places on the game's screen for battle_bar.c, and tells it when a controller is used
 * instead.
 */

#include "battle_bar.h"
#include "controls.h"
#include "platform.h"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_touch.h>
#include <SDL3/SDL_video.h>
#include <aurora/aurora.h>

#include <math.h>
#include <stdlib.h>

static SDL_FingerID finger; /* the one that has the bar */
static int fingers;

/* A place in the window (or, for a finger, a share of it) in the game's units: the largest 4:3 in its
 * middle is the console's screen. */
static int to_units(float x, float y, int share, float *out_x, float *out_y) {
    SDL_Window *window = aurora_get_window();
    int w = 0, h = 0;
    float scale;
    if (window == NULL || !SDL_GetWindowSize(window, &w, &h) || w <= 0 || h <= 0) {
        return 0;
    }
    if (share) {
        x *= (float)w;
        y *= (float)h;
    }
    scale = fminf((float)w / 640.0f, (float)h / 480.0f);
    *out_x = (x - ((float)w - 640.0f * scale) * 0.5f) / scale;
    *out_y = (y - ((float)h - 480.0f * scale) * 0.5f) / scale;
    return 1;
}

void skies_bar_safe_sides(float *left, float *right) {
    SDL_Window *window = aurora_get_window();
    SDL_Rect safe;
    int w = 0, h = 0;
    *left = *right = 0.0f;
    if (window != NULL && SDL_GetWindowSize(window, &w, &h) && w > 0 && h > 0 && SDL_GetWindowSafeArea(window, &safe)) {
        const float scale = fminf((float)w / 640.0f, (float)h / 480.0f);
        *left = fminf(fmaxf((float)safe.x / scale, 0.0f), 60.0f);
        *right = fminf(fmaxf((float)(w - safe.x - safe.w) / scale, 0.0f), 60.0f);
    }
}

/* The key stands for one of the pad's controls. */
static int is_control_key(int scancode) {
    int control;
    for (control = 0; control < SKIES_CONTROL_COUNT; control++) {
        if (skies_controls_key(control) == scancode) {
            return 1;
        }
    }
    return 0;
}

/*
 * skies_battle_bar_event (port; --battle-bar, called by vi.c for each window event).
 * Game: none.
 * In: the event.
 * Out: 1 when it was the bar's: a finger while the bar shows is not the touch controls'. A finger
 *   lifted is always theirs too, for one that was down before the bar came.
 * Side effects: hands battle_bar.c the pointer, clicks, taps, wheel and keys, and whether a
 *   controller was used.
 */
int skies_battle_bar_event(const union SDL_Event *event) {
    const int up = skies_battle_bar_active();
    float x, y;
    if (!skies_battle_bar()) {
        return 0;
    }
    switch (event->type) {
    case SDL_EVENT_MOUSE_MOTION:
        if (event->motion.which != SDL_TOUCH_MOUSEID && to_units(event->motion.x, event->motion.y, 0, &x, &y)) {
            skies_bar_mouse_moved(x, y, fabsf(event->motion.xrel) + fabsf(event->motion.yrel));
        }
        return 0;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (event->button.which != SDL_TOUCH_MOUSEID && to_units(event->button.x, event->button.y, 0, &x, &y) &&
            (event->button.button == SDL_BUTTON_LEFT || event->button.button == SDL_BUTTON_RIGHT)) {
            skies_bar_mouse_pressed(x, y, event->button.button == SDL_BUTTON_RIGHT);
        }
        return 0;
    case SDL_EVENT_MOUSE_BUTTON_UP:
        if (event->button.which != SDL_TOUCH_MOUSEID && event->button.button == SDL_BUTTON_LEFT &&
            to_units(event->button.x, event->button.y, 0, &x, &y)) {
            skies_bar_mouse_released(x, y);
        }
        return 0;
    case SDL_EVENT_MOUSE_WHEEL:
        skies_bar_wheel(event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? event->wheel.y : -event->wheel.y);
        return 0;
    case SDL_EVENT_FINGER_DOWN:
        if (SDL_GetTouchDeviceType(event->tfinger.touchID) != SDL_TOUCH_DEVICE_DIRECT ||
            !to_units(event->tfinger.x, event->tfinger.y, 1, &x, &y)) {
            return 0; /* a trackpad */
        }
        if (!fingers && skies_bar_finger_down(x, y)) {
            fingers = 1;
            finger = event->tfinger.fingerID;
        }
        if (up) {
            return 1;
        }
        /* While the turn plays, the first touch only brings the pad back. A pad that is off (a
         * controller is connected) is brought by skies_touch_event, which needs that touch. */
        return skies_bar_wake_pad() && skies_touch_shown();
    case SDL_EVENT_FINGER_MOTION:
        if (fingers && event->tfinger.fingerID == finger && to_units(event->tfinger.x, event->tfinger.y, 1, &x, &y)) {
            skies_bar_finger_moved(x, y);
        }
        return up;
    case SDL_EVENT_FINGER_UP:
    case SDL_EVENT_FINGER_CANCELED:
        if (fingers && event->tfinger.fingerID == finger) {
            fingers = 0;
            skies_bar_finger_up(event->type == SDL_EVENT_FINGER_UP);
        }
        return 0;
    case SDL_EVENT_KEY_DOWN:
        if (event->key.repeat) {
            return 0;
        }
        if (up && event->key.scancode >= SDL_SCANCODE_1 && event->key.scancode <= SDL_SCANCODE_0) {
            skies_bar_number((int)event->key.scancode - (int)SDL_SCANCODE_1);
        } else if (up && event->key.scancode == SDL_SCANCODE_ESCAPE) {
            skies_bar_back();
        } else if (is_control_key((int)event->key.scancode)) {
            skies_bar_controller();
        }
        return 0;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        skies_bar_controller();
        return 0;
    case SDL_EVENT_GAMEPAD_AXIS_MOTION:
        if (abs((int)event->gaxis.value) > 16000) {
            skies_bar_controller();
        }
        return 0;
    default:
        return 0;
    }
}
