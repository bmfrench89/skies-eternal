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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::mouse"

static int held;
static int refused; /* the system would not give the pointer: said once */
static float moved_x, moved_y;
static float pointer_x, pointer_y; /* where it was when it was taken, in the window */
/* The first motion after taking the pointer can hold SDL's own jump to the window's middle: it is dropped. */
static int first;
static int clicked; /* SKIES_CLICK_*, or 0 */
static float clicked_down; /* how far down the picture, 0 to 1; outside it in the bars over or under it */
static float clicked_across; /* and across it, from its left */
static float wheel; /* notches, up above 0 */
static int script_button; /* SKIES_DRAGS holds it now: SKIES_CLICK_*, or 0 */
static float script_x, script_y; /* and the pointer there, in the window */

/* How far down the game's picture a place in the window is. A window taller than 4:3 has bars above and
 * below the picture without --widescreen, which fills it (skies_widescreen_frame). */
static float down_picture(float y, int w, int h) {
    float tall = (float)h;
    if (!skies_widescreen_enabled() && (float)w * 0.75f < tall) {
        tall = (float)w * 0.75f;
    }
    return (y - ((float)h - tall) * 0.5f) / tall;
}

/* The same across. A window wider than 4:3 has its bars at the sides. */
static float across_picture(float x, int w, int h) {
    float wide = (float)w;
    if (!skies_widescreen_enabled() && (float)h * 4.0f / 3.0f < wide) {
        wide = (float)h * 4.0f / 3.0f;
    }
    return (x - ((float)w - wide) * 0.5f) / wide;
}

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
    } else if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN && event->button.which != SDL_TOUCH_MOUSEID &&
               (event->button.button == SDL_BUTTON_LEFT || event->button.button == SDL_BUTTON_RIGHT)) {
        SDL_Window *window = aurora_get_window();
        int w = 0, h = 0;
        if (window != NULL && SDL_GetWindowSize(window, &w, &h) && w > 0 && h > 0) {
            clicked = event->button.button == SDL_BUTTON_LEFT ? SKIES_CLICK_LEFT : SKIES_CLICK_RIGHT;
            clicked_down = down_picture(event->button.y, w, h);
            clicked_across = across_picture(event->button.x, w, h);
        }
    } else if (event->type == SDL_EVENT_MOUSE_WHEEL && event->wheel.which != SDL_TOUCH_MOUSEID) {
        wheel += event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -event->wheel.y : event->wheel.y;
    }
}

int skies_mouse_take_click(float *across, float *down) {
    const int was = clicked;
    *across = clicked_across;
    *down = clicked_down;
    clicked = 0;
    return was;
}

int skies_mouse_take_wheel(void) {
    const int notches = (int)wheel; /* a trackpad's fractions add up */
    wheel -= (float)notches;
    return notches;
}

int skies_mouse_scripted(void) {
    static int set = -1;
    if (set < 0) {
        set = getenv("SKIES_CLICKS") != NULL || getenv("SKIES_DRAGS") != NULL;
    }
    return set;
}

/* The window's own event, so that a test goes the way a hand's click goes. */
static void push_click(float across, float line, int right) {
    SDL_Window *window = aurora_get_window();
    SDL_Event event;
    int w = 0, h = 0;

    if (window == NULL || !SDL_GetWindowSize(window, &w, &h)) {
        return;
    }
    SDL_zero(event);
    event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    event.button.windowID = SDL_GetWindowID(window);
    event.button.button = right ? SDL_BUTTON_RIGHT : SDL_BUTTON_LEFT;
    event.button.down = true;
    event.button.clicks = 1;
    event.button.x = (float)w * across / 640.0f;
    event.button.y = (float)h * line / 480.0f;
    SDL_PushEvent(&event);
    event.type = SDL_EVENT_MOUSE_BUTTON_UP;
    event.button.down = false;
    SDL_PushEvent(&event);
}

static void push_wheel(float notches) {
    SDL_Window *window = aurora_get_window();
    SDL_Event event;

    if (window == NULL) {
        return;
    }
    SDL_zero(event);
    event.type = SDL_EVENT_MOUSE_WHEEL;
    event.wheel.windowID = SDL_GetWindowID(window);
    event.wheel.y = notches;
    SDL_PushEvent(&event);
}

/* SKIES_DRAGS="FROM-TO:l:LINE:ACROSS:LINE:ACROSS,...": the left button (or r, the right one) held from one frame
 * to another while the pointer goes from the first place to the second. */
static void script_drag(unsigned int frame) {
    const char *next = getenv("SKIES_DRAGS");
    SDL_Window *window = aurora_get_window();
    const int was = script_button;
    int w = 0, h = 0;

    script_button = 0;
    if (next == NULL || window == NULL || !SDL_GetWindowSize(window, &w, &h)) {
        return;
    }
    while (next != NULL) {
        unsigned int from, to;
        char which;
        float line[2], across[2];
        if (sscanf(next, "%u-%u:%c:%f:%f:%f:%f", &from, &to, &which, &line[0], &across[0], &line[1], &across[1]) != 7) {
            skies_log(SKIES_LOG_WARNING, MODULE, "SKIES_DRAGS: expected FROM-TO:l:LINE:ACROSS:LINE:ACROSS, or r");
            return;
        }
        if (frame >= from && frame < to) {
            const float part = (float)(frame - from) / (float)(to - from);
            const float x = (float)w * (across[0] + (across[1] - across[0]) * part) / 640.0f;
            const float y = (float)h * (line[0] + (line[1] - line[0]) * part) / 480.0f;
            script_button = which == 'r' ? SKIES_CLICK_RIGHT : SKIES_CLICK_LEFT;
            if (!was) {
                skies_log(SKIES_LOG_INFO, MODULE, "frame %u: SKIES_DRAGS holds the %s button", frame,
                          which == 'r' ? "right" : "left");
                push_click(across[0], line[0], which == 'r');
            } else if (which == 'r') {
                moved_x += x - script_x;
                moved_y += y - script_y;
            }
            script_x = x;
            script_y = y;
            return;
        }
        next = strchr(next, ',');
        next += next != NULL;
    }
    if (was) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: SKIES_DRAGS lets go", frame);
    }
}

void skies_mouse_script(unsigned int frame) {
    static const char *next;
    static int begun;
    unsigned int at;
    int length;

    if (!begun) {
        begun = 1;
        next = getenv("SKIES_CLICKS");
    }
    script_drag(frame);
    while (next != NULL && sscanf(next, "%u:%n", &at, &length) == 1 && at <= frame) {
        float line = 0.0f, across = 320.0f;
        const int turns = next[length] == 'w', right = next[length] == 'r';
        int more = 0;

        next += length + (turns || right);
        if (sscanf(next, "%f%n", &line, &more) != 1) {
            if (!right) skies_log(SKIES_LOG_WARNING, MODULE, "SKIES_CLICKS: expected FRAME:LINE, FRAME:LINE:ACROSS, FRAME:r or FRAME:wNOTCHES");
            line = 240.0f;
            more = 0;
        }
        next += more;
        if (*next == ':' && sscanf(next, ":%f%n", &across, &more) == 1) {
            next += more;
        }
        if (turns) {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: SKIES_CLICKS turns the wheel by %.0f", frame, line);
            push_wheel(line);
        } else {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: SKIES_CLICKS %sclicks at line %.0f, %.0f across", frame,
                      right ? "right-" : "", line, across);
            push_click(across, line, right);
        }
        next = strchr(next, ',');
        next += next != NULL;
    }
}

void skies_mouse_forget_click(void) {
    clicked = 0;
    wheel = 0.0f;
}

int skies_mouse_left_held(void) {
    return script_button == SKIES_CLICK_LEFT || (SDL_GetMouseState(NULL, NULL) & SDL_BUTTON_LMASK) != 0;
}

int skies_mouse_right_held(void) {
    return script_button == SKIES_CLICK_RIGHT || (SDL_GetMouseState(NULL, NULL) & SDL_BUTTON_RMASK) != 0;
}

int skies_mouse_hold(int hold) {
    SDL_Window *window;

    if (script_button == SKIES_CLICK_RIGHT) {
        return hold; /* a script moves it, in a window without the focus too */
    }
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

void skies_mouse_peek(float *x, float *y) {
    *x = moved_x;
    *y = moved_y;
}
