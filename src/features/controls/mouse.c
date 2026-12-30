/*
 * The mouse for the game (mouse.h, docs/controls.md "The mouse").
 *
 * Aurora's cursor (extern/aurora/lib/input/sdl_input.cpp) changes the window's relative mode only
 * when a layer asks it to, and the game registers none, so the two never pull at it together.
 * Photo mode takes the mode itself while the right button is held, with the game stopped and the
 * pointer let go here first (skies_photo_hold).
 */

#include "mouse.h"

#include "platform.h"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_touch.h>
#include <SDL3/SDL_video.h>
#include <aurora/aurora.h>

#define MODULE "skies::mouse"

static int held;
static int refused; /* the system would not give the pointer: said once */
static float moved_x, moved_y;
static float pointer_x, pointer_y; /* where it was when it was taken, in the window */
/* The first motion after taking the pointer can hold SDL's own jump to the window's middle: it is dropped. */
static int first;

void skies_mouse_event(const union SDL_Event *event) {
    if (event->type == SDL_EVENT_WINDOW_FOCUS_LOST) {
        skies_mouse_hold(0);
    } else if (held && event->type == SDL_EVENT_MOUSE_MOTION && event->motion.which != SDL_TOUCH_MOUSEID) {
        if (first) {
            first = 0;
            return;
        }
        moved_x += event->motion.xrel;
        moved_y += event->motion.yrel;
    }
}

int skies_mouse_hold(int hold) {
    SDL_Window *window;

    if (!hold && !held) {
        return 0;
    }
    window = aurora_get_window();
    if (window == NULL) {
        return 0;
    }
    if (hold && (SDL_GetWindowFlags(window) & SDL_WINDOW_INPUT_FOCUS) == 0) {
        hold = 0;
    }
    if (hold != held) {
        if (hold) {
            SDL_GetMouseState(&pointer_x, &pointer_y);
        }
        if (!SDL_SetWindowRelativeMouseMode(window, hold != 0) && hold) {
            if (!refused) {
                refused = 1;
                skies_log(SKIES_LOG_WARNING, MODULE, "the pointer could not be held: %s", SDL_GetError());
            }
            return 0;
        }
        held = hold;
        first = hold;
        if (!hold && (SDL_GetWindowFlags(window) & SDL_WINDOW_INPUT_FOCUS) != 0) {
            SDL_WarpMouseInWindow(window, pointer_x, pointer_y); /* back where it was */
        }
        moved_x = moved_y = 0.0f; /* what it moved before is not the game's */
    }
    return held;
}

void skies_mouse_take(float *x, float *y) {
    *x = moved_x;
    *y = moved_y;
    moved_x = moved_y = 0.0f;
}
