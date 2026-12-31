/*
 * The mouse in the game's own menus (--click-to-interact, --mouse-camera or --battle-bar, docs/controls.md "A click"): the field menu, shops, the
 * save menu and the title's lines. A left click picks the line, the tab or the arrow it is on; a right click
 * goes back, as B does; the wheel moves the cursor a line at a time, or changes how many to buy.
 *
 * Like the click on foot (mouse_click.c) it becomes presses of controller 1 at the game's own reads. The way to
 * a line is walked: at each read that nothing is down, the menu is asked where its cursor is and which button
 * is next (menu_points_toward), so a line that is skipped or a list that wraps puts nothing wrong. A click that
 * hits nothing does nothing.
 */

#include "menu_click.h"
#include "mouse.h"
#include "platform.h"

#include "../../game/include/menu_points.h"
#include "../../game/include/widescreen_pin.h"

#include <dolphin/pad.h>

#include <stdint.h>

#define HELD_READS 2    /* a press, as in mouse_click.c */
#define WALK_READS 90   /* three seconds: a spot that isn't reached by then is given up */
#define WHEEL_MOST 10   /* notches waiting their turn */
#define AGAIN_READS 10  /* in a shop, a click this soon after one that took a line is the double click's second */

static int button; /* what is down now, or 0 */
static int reads;  /* how long it has been */
static int rests;  /* the read after a press, with nothing down */
static int walking;
static int walked; /* reads since the click */
static int since;  /* reads since a walk ended, up to AGAIN_READS */
static int back;   /* a right click on its way */
static int turns;  /* the wheel's notches to come, up above 0 */
static MenuSpot spot;

static void forget(void) {
    button = rests = walking = back = turns = 0;
    since = AGAIN_READS;
}

/* The place of a click in the game's 640x480, which a wide frame goes past at both sides. */
static MenuPoint place(float across, float down) {
    MenuPoint at;
    const int side = skies_widescreen_pin(SKIES_PIN_RIGHT);

    at.out = skies_widescreen_pin_shift(600.0f, 640.0f);
    skies_widescreen_pin(side);
    at.x = 320.0f + (across - 0.5f) * 640.0f * skies_widescreen_factor();
    at.y = down * 480.0f;
    return at;
}

/* The next press, 0 for none. */
static int next_press(void) {
    int step;

    if (back) {
        back = 0;
        return PAD_BUTTON_B;
    }
    if (walking) {
        step = menu_points_toward(&spot);
        if (step == MENU_SPOT_LOST || (step & MENU_SPOT_LAST)) {
            walking = 0;
            since = 0;
        }
        return step == MENU_SPOT_LOST ? 0 : step & ~MENU_SPOT_LAST;
    }
    if (turns != 0 && menu_points_ready()) {
        const int up = turns > 0;
        turns += up ? -1 : 1;
        return up ? PAD_BUTTON_UP : PAD_BUTTON_DOWN;
    }
    return 0;
}

/*
 * skies_menu_click_pad (port; --click-to-interact, --mouse-camera or --battle-bar).
 * Game: none; the game's read of the controller (PADRead, src/sdk/pad.c), through skies_mouse_click_pad.
 * In: controller 1 as it stands; whether the mouse is the game's now; the click, if any, and the wheel's
 *   notches since the last read.
 * Out: the buttons added to the pad, 0 for none; -1 when none of the menus is up.
 * Side effects: keeps the click until the menu's cursor has been walked to it. A button of the player's own, or
 *   another click, calls the way off.
 * Confirmed: tests/host/menu_click_tests.c.
 */
int skies_menu_click_pad(struct PADStatus *pad, int on, int which, float across, float down, int notches) {
    if (!on || menu_points_open() == MENU_NONE) {
        forget();
        return -1;
    }
    since += since < AGAIN_READS;
    if (pad->button != 0 || (walking && ++walked > WALK_READS)) {
        walking = back = turns = 0;
    }
    if (which == SKIES_CLICK_RIGHT && menu_points_ready()) {
        back = 1;
        walking = turns = 0;
    } else if (which == SKIES_CLICK_LEFT && !(menu_points_open() == MENU_SHOP && since < AGAIN_READS)) {
        const MenuPoint at = place(across, down);
        MenuSpot now;
        const int hit = menu_points_at(&at, &now);
        if (skies_mouse_scripted()) { /* SKIES_CLICKS: what it hit, for the test's log */
            skies_log(SKIES_LOG_INFO, "skies::mouse", "menu %d, ready %d: (%.0f, %.0f) is %s (screen %d, part %d, %d)",
                      menu_points_open(), menu_points_ready(), at.x, at.y, hit ? "taken" : "nothing", hit ? now.screen : -1,
                      hit ? now.part : 0, hit ? now.index : 0);
        }
        if (hit) {
            spot = now;
            walking = 1;
            walked = turns = 0;
        }
    }
    if (notches != 0) {
        walking = 0;
        turns += notches;
        turns = turns > WHEEL_MOST ? WHEEL_MOST : turns < -WHEEL_MOST ? -WHEEL_MOST : turns;
    }
    if (button != 0) {
        if (++reads < HELD_READS) {
            pad->button |= (uint16_t)button;
            return button;
        }
        button = 0;
        rests = 1;
    }
    if (rests) {
        rests = 0;
        return 0;
    }
    button = next_press();
    reads = 0;
    pad->button |= (uint16_t)button;
    return button;
}
