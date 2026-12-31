/*
 * A left click for A (src/features/controls/mouse_click.c): when it presses, how long, which line of
 * a choice it picks, and where it stays out.
 */

#include "../../src/features/controls/mouse_click.c"

#include <stdio.h>

int32_t main_mode = 6, player_control_locked, player_input_diverted, field_menu_open, save_requested;
int32_t task_index_limit = 0x7FFFFFFF;
int16_t dialog_window_state;
void *shop_screen_task;
void *battle_results_state;
static int32_t ship_battle;
int ship_battle_running(void) { return ship_battle; }

static int camera = 1, cheats, card, click, hand;
static float click_down;
static unsigned char window[0x60];

static int bar;
int skies_mouse_camera(void) { return camera; }
int skies_battle_bar(void) { return bar; }
int skies_cheat_menu_open(void) { return cheats; }
int skies_events_waits_press(void) { return card; }
unsigned char *skies_events_window(void) {
    return dialog_window_state >= 2 && dialog_window_state < 8 ? window : NULL;
}
int skies_mouse_take_wheel(void) { return 0; }
/* A menu's clicks are menu_click_tests.c's: here one is up or not. */
static int menu, menu_which, menu_on;
int skies_menu_click_pad(PADStatus *pad, int on, int which, float across, float down, int notches) {
    (void)across;
    (void)down;
    (void)notches;
    menu_which = which;
    menu_on = on;
    pad->button |= (uint16_t)(on && menu ? PAD_BUTTON_DOWN : 0);
    return !on || !menu ? -1 : PAD_BUTTON_DOWN;
}
int skies_mouse_take_click(float *across, float *down) {
    const int was = click;
    *across = 0.5f;
    *down = click_down;
    click = 0;
    return was;
}
int skies_mouse_left_held(void) { return hand; }

static int failures;
#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            printf("line %d: %s\n", __LINE__, #condition);                                                             \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

static int read_pad(int own) {
    PADStatus pad;
    int added;
    memset(&pad, 0, sizeof(pad));
    pad.button = (uint16_t)own;
    added = skies_mouse_click_pad(&pad, 1);
    CHECK(pad.button == (own | added));
    return added;
}

static void rest(void) {
    int i;
    click = hand = 0;
    for (i = 0; i < 5; i++) {
        read_pad(0);
    }
    CHECK(read_pad(0) == 0);
}

static void set_half(int at, int value) {
    const int16_t half = (int16_t)value;
    memcpy(window + at, &half, sizeof(half));
}

/* A choice of `lines`, played as the game plays it: a new press moves the bar or takes the line.
 * Returns the line taken, or -1. */
static int choose(int lines, int lit, float at, int delay) {
    int i, before = 0, taken = -1;

    set_half(0x12, 330);
    set_half(0x32, -24);
    set_half(0x1C, lit);
    set_half(0x20, lines);
    dialog_window_state = 6;
    click = 1;
    click_down = at / 480.0f;
    for (i = 0; i < 80 && taken < 0; i++) {
        const int now = read_pad(0), pressed = now & ~before;
        before = now;
        if (delay > 0) {
            delay--;
        } else if (pressed & PAD_BUTTON_A) {
            taken = half_word(window, 0x1C);
            dialog_window_state = 4;
        } else if (pressed & PAD_BUTTON_UP) {
            set_half(0x1C, half_word(window, 0x1C) - 1);
        } else if (pressed & PAD_BUTTON_DOWN) {
            set_half(0x1C, half_word(window, 0x1C) + 1);
        }
    }
    dialog_window_state = 0;
    rest();
    return taken;
}

static void stays_out(int32_t *what, int32_t value) {
    const int32_t was = *what;
    *what = value;
    click = 1;
    CHECK(read_pad(0) == 0);
    *what = was;
    CHECK(read_pad(0) == 0); /* and the click is gone, not kept for later */
    rest();
}

int main(void) {
    /* A click is A for two reads, however short; a held one is held. */
    CHECK(read_pad(0) == 0);
    click = 1;
    CHECK(read_pad(0) == PAD_BUTTON_A && read_pad(0) == PAD_BUTTON_A && read_pad(0) == 0 && read_pad(0) == 0);
    click = hand = 1;
    CHECK(read_pad(0) && read_pad(0) && read_pad(0) && read_pad(0));
    hand = 0;
    CHECK(read_pad(0) == 0);
    /* A second click while the first is down is a press of its own. */
    click = 1;
    CHECK(read_pad(0) == PAD_BUTTON_A);
    click = hand = 1;
    CHECK(read_pad(0) == PAD_BUTTON_A && read_pad(0) == 0 && read_pad(0) == PAD_BUTTON_A);
    rest();
    CHECK(read_pad(PAD_BUTTON_B) == 0);

    /* In a conversation and at a discovery's card, though the player has no control. */
    player_control_locked = 1;
    click = 1;
    CHECK(read_pad(0) == 0);
    dialog_window_state = 4;
    click = 1;
    CHECK(read_pad(0) == PAD_BUTTON_A);
    dialog_window_state = 0;
    rest();
    card = 1;
    click = 1;
    CHECK(read_pad(0) == PAD_BUTTON_A);
    card = 0;
    rest();

    /* A choice: the line clicked, from any other, and nothing beside the lines. The first is at 306. */
    CHECK(choose(2, 0, 310.0f, 0) == 0);
    CHECK(choose(2, 0, 340.0f, 0) == 1);
    CHECK(choose(4, 3, 335.0f, 0) == 1);
    CHECK(choose(3, 0, 370.0f, 20) == 2); /* before the game takes an answer */
    CHECK(choose(2, 0, 300.0f, 0) == -1);
    CHECK(choose(2, 0, 356.0f, 0) == -1);
    /* A click held from the text before does not answer the question. */
    dialog_window_state = 3;
    click = hand = 1;
    CHECK(read_pad(0) == PAD_BUTTON_A && read_pad(0) == PAD_BUTTON_A && read_pad(0) == PAD_BUTTON_A);
    dialog_window_state = 6;
    CHECK(read_pad(0) == 0 && read_pad(0) == 0 && read_pad(0) == 0);
    /* The player's own button calls it off. */
    set_half(0x1C, 0);
    set_half(0x20, 3);
    click = 1;
    click_down = 360.0f / 480.0f;
    CHECK(read_pad(0) == PAD_BUTTON_DOWN);
    read_pad(PAD_BUTTON_UP);
    read_pad(0);
    CHECK(read_pad(0) == 0 && read_pad(0) == 0);
    dialog_window_state = 0;
    rest();
    player_control_locked = 0;

    /* Where it stays out. */
    stays_out(&main_mode, 7);
    stays_out(&player_control_locked, 1);
    stays_out(&player_input_diverted, 1);
    stays_out(&field_menu_open, 1);
    stays_out(&save_requested, 1);
    stays_out(&task_index_limit, 5);
    stays_out((int32_t *)&cheats, 1);
    stays_out((int32_t *)&camera, 0);
    camera = 0; /* the battle bar alone is enough: what comes up on the map after a battle takes a click */
    bar = click = 1;
    dialog_window_state = 4;
    CHECK(read_pad(0) == PAD_BUTTON_A);
    camera = 1;
    bar = 0;
    dialog_window_state = 0;
    rest();
    shop_screen_task = window;
    dialog_window_state = 4;
    click = 1;
    CHECK(read_pad(0) == 0);
    shop_screen_task = NULL;
    dialog_window_state = 0;
    rest();
    battle_results_state = window;
    click = 1;
    CHECK(read_pad(0) == 0);
    battle_results_state = NULL;
    rest();
    stays_out(&ship_battle, 1);
    { /* a script, a replay or a page of the port's has the pad */
        PADStatus pad;
        memset(&pad, 0, sizeof(pad));
        click = 1;
        CHECK(skies_mouse_click_pad(&pad, 0) == 0 && pad.button == 0);
        CHECK(read_pad(0) == 0);
    }

    /* In a menu the click is the menu's, and nothing is left of it for the field. */
    menu = field_menu_open = click = 1;
    CHECK(read_pad(0) == PAD_BUTTON_DOWN && menu_which == 1 && menu_on);
    menu = field_menu_open = 0;
    CHECK(read_pad(0) == 0);
    cheats = 1;
    read_pad(0);
    CHECK(!menu_on);
    cheats = 0;
    rest();

    if (failures == 0) {
        printf("mouse click: all passed\n");
    }
    return failures != 0;
}
