/*
 * The mouse in the menus (src/features/controls/menu_click.c): the walk to a line that was clicked, against a
 * list that behaves as the game's do, the right button, the wheel, and what calls a click off.
 */

#include "../../src/features/controls/menu_click.c"

#include <stdio.h>
#include <string.h>

/* The menu: a list of six lines of 24 units from y 200, whose fourth can't be lit. */
static int menu = MENU_FIELD, ready = 1, cursor, taken = -1, backs, lost;
static float factor = 1.0f;
static MenuPoint seen;

int menu_points_open(void) { return menu; }
int menu_points_ready(void) { return ready; }
int menu_points_at(const MenuPoint *at, MenuSpot *to) {
    seen = *at;
    if (!ready || at->y < 200.0f || at->y >= 344.0f) {
        return 0;
    }
    to->index = (int)((at->y - 200.0f) / 24.0f);
    return to->index != 3;
}
int menu_points_toward(const MenuSpot *to) {
    if (lost) {
        return MENU_SPOT_LOST;
    }
    if (!ready) {
        return 0;
    }
    return cursor < to->index ? PAD_BUTTON_DOWN : cursor > to->index ? PAD_BUTTON_UP : PAD_BUTTON_A | MENU_SPOT_LAST;
}
int skies_widescreen_pin(int side) { return (void)side, 0; }
float skies_widescreen_factor(void) { return factor; }
float skies_widescreen_pin_shift(float low, float high) { return (void)low, (void)high, 320.0f * (factor - 1.0f); }

int skies_mouse_scripted(void) { return 0; }
void skies_log(SkiesLogLevel level, const char *module, const char *format, ...) { (void)level, (void)module, (void)format; }

static int failures;
#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            printf("line %d: %s\n", __LINE__, #condition);                                                             \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

static int before;

/* One read of the controller, and what the menu does with a button newly down. */
static int read_pad(int own, int which, float line, int notches) {
    PADStatus pad;
    int now, pressed;

    memset(&pad, 0, sizeof(pad));
    pad.button = (uint16_t)own;
    now = skies_menu_click_pad(&pad, 1, which, 0.75f, line / 480.0f, notches);
    CHECK(now >= 0 && pad.button == (own | now));
    pressed = now & ~before;
    before = now;
    if (pressed & (PAD_BUTTON_DOWN | PAD_BUTTON_UP)) {
        do {
            cursor = (cursor + (pressed & PAD_BUTTON_DOWN ? 1 : 5)) % 6;
        } while (cursor == 3);
    }
    if (pressed & PAD_BUTTON_A) {
        taken = cursor;
    }
    backs += (pressed & PAD_BUTTON_B) != 0;
    return now;
}

static void rest(void) {
    int i;
    for (i = 0; i < 40; i++) {
        read_pad(0, 0, 0.0f, 0);
    }
    CHECK(read_pad(0, 0, 0.0f, 0) == 0);
}

static int click(float line) {
    taken = -1;
    read_pad(0, SKIES_CLICK_LEFT, line, 0);
    rest();
    return taken;
}

int main(void) {
    int i;

    /* The line under the pointer, from above, from below, past the one that is skipped, and where it is. */
    cursor = 0;
    CHECK(click(260.0f) == 2);
    CHECK(click(330.0f) == 5);
    CHECK(click(210.0f) == 0);
    CHECK(click(210.0f) == 0);
    /* Off the list, and on the line that can't be lit: nothing. */
    CHECK(click(100.0f) == -1 && click(280.0f) == -1 && cursor == 0);
    /* While the menu slides, a click is dropped; once taken, it waits for the menu. */
    ready = 0;
    CHECK(click(260.0f) == -1);
    ready = 1;
    CHECK(click(210.0f) == 0);
    taken = -1;
    read_pad(0, SKIES_CLICK_LEFT, 260.0f, 0);
    ready = 0;
    for (i = 0; i < 20; i++) {
        read_pad(0, 0, 0.0f, 0);
    }
    CHECK(taken == -1);
    ready = 1;
    rest();
    CHECK(taken == 2);
    /* A click on another line takes the way there instead. */
    cursor = 0;
    taken = -1;
    read_pad(0, SKIES_CLICK_LEFT, 330.0f, 0);
    read_pad(0, 0, 0.0f, 0);
    read_pad(0, SKIES_CLICK_LEFT, 235.0f, 0);
    rest();
    CHECK(taken == 1);
    /* The player's button, or the menu going elsewhere, calls it off. */
    cursor = 0;
    taken = -1;
    read_pad(0, SKIES_CLICK_LEFT, 330.0f, 0);
    read_pad(PAD_BUTTON_LEFT, 0, 0.0f, 0);
    rest();
    CHECK(taken == -1 && cursor == 1);
    lost = 1;
    CHECK(click(330.0f) == -1 && cursor == 1);
    lost = 0;

    /* The right button is one B, and calls a way off. */
    read_pad(0, SKIES_CLICK_RIGHT, 0.0f, 0);
    rest();
    CHECK(backs == 1);
    taken = -1;
    read_pad(0, SKIES_CLICK_LEFT, 330.0f, 0);
    read_pad(0, SKIES_CLICK_RIGHT, 0.0f, 0);
    rest();
    CHECK(backs == 2 && taken == -1);

    /* The wheel: a line a notch, away from the hand up, and no more than ten to come. */
    cursor = 0;
    read_pad(0, 0, 0.0f, -2);
    rest();
    CHECK(cursor == 2);
    read_pad(0, 0, 0.0f, 1);
    rest();
    CHECK(cursor == 1);
    cursor = 0;
    read_pad(0, 0, 0.0f, -500);
    rest();
    CHECK(cursor == 0); /* ten notches over five lines */

    /* A double click in a shop: its second doesn't agree to the count that the first one opened. */
    menu = MENU_SHOP;
    cursor = 2;
    taken = -1;
    read_pad(0, SKIES_CLICK_LEFT, 260.0f, 0);
    CHECK(taken == 2);
    taken = -1;
    for (i = 0; i < 6; i++) {
        read_pad(0, 0, 0.0f, 0);
    }
    read_pad(0, SKIES_CLICK_LEFT, 260.0f, 0);
    rest();
    CHECK(taken == -1);
    CHECK(click(260.0f) == 2);
    menu = MENU_FIELD;

    /* A wide frame goes past the 640 at both sides. */
    click(260.0f);
    CHECK(seen.x == 480.0f && seen.out == 0.0f && seen.y > 259.9f && seen.y < 260.1f);
    factor = 1.5f;
    click(260.0f);
    CHECK(seen.x == 560.0f && seen.out == 160.0f);
    factor = 1.0f;

    { /* no menu, or the mouse isn't the game's */
        PADStatus pad;
        memset(&pad, 0, sizeof(pad));
        CHECK(skies_menu_click_pad(&pad, 0, SKIES_CLICK_LEFT, 0.5f, 0.5f, 0) == -1 && pad.button == 0);
        menu = MENU_NONE;
        CHECK(skies_menu_click_pad(&pad, 1, SKIES_CLICK_LEFT, 0.5f, 0.5f, 3) == -1 && pad.button == 0);
    }

    if (failures == 0) {
        printf("menu click: all passed\n");
    }
    return failures != 0;
}
