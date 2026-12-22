/*
 * --battle-buttons (src/features/controls/battle_buttons.c): which command each button picks on
 * the battle's wheel, what stays the stick's and A's, and when a press must do nothing.
 */

#include "../../src/features/controls/battle_buttons.c"

#include <stdio.h>

void skies_log(SkiesLogLevel level, const char *module, const char *format, ...) {
    (void)level, (void)module, (void)format;
}

static int failures;

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            printf("line %d: %s\n", __LINE__, #condition);                                                             \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

static unsigned int previous, held_word, pressed_word, repeat_word;

/* One tick: the pad is read, and the wheel asks if it is up. `stick`: the direction bits the
 * game folds the stick into. */
static int tick(unsigned int buttons, unsigned int stick, int wheel_up, int ready) {
    PADStatus pad = {0};
    unsigned int now = buttons | stick;
    pad.button = (unsigned short)buttons;
    skies_battle_buttons_pad(&pad);
    held_word = now;
    pressed_word = repeat_word = now & ~previous;
    previous = now;
    return wheel_up ? skies_battle_buttons_command(ready, &held_word, &pressed_word, &repeat_word) : -1;
}

static void away(int ticks) {
    while (ticks-- > 0) {
        tick(0, 0, 0, 1);
    }
}

static void open_wheel(void) {
    away(20);
    tick(0, 0, 1, 1);
}

int main(void) {
    static const struct {
        unsigned int bit;
        int command;
        unsigned int original;
    } expected[] = {
        {PAD_BUTTON_B, 4, 0},    {PAD_BUTTON_X, 5, 0},    {PAD_BUTTON_Y, 1, 0},
        {PAD_TRIGGER_Z, 2, 0},   {PAD_BUTTON_UP, 0, 0},   {PAD_BUTTON_DOWN, 6, 0},
        {PAD_BUTTON_LEFT, -1, PAD_BUTTON_B}, {PAD_BUTTON_RIGHT, -1, PAD_BUTTON_Y}, {PAD_BUTTON_START, -1, PAD_BUTTON_X},
    };
    size_t i;

    /* Off, nothing is touched. */
    CHECK(tick(PAD_BUTTON_B | PAD_BUTTON_LEFT, 0, 1, 1) == -1);
    CHECK(pressed_word == (PAD_BUTTON_B | PAD_BUTTON_LEFT) && repeat_word == pressed_word && held_word == pressed_word);

    skies_battle_buttons_enable();
    for (i = 0; i < sizeof(expected) / sizeof(expected[0]); i++) {
        open_wheel();
        CHECK(tick(expected[i].bit, 0, 1, 1) == expected[i].command);
        CHECK(pressed_word == expected[i].original);
        CHECK((held_word & 0xF) == 0 && (repeat_word & 0xF) == 0); /* the D-pad doesn't turn the wheel */
        CHECK(tick(expected[i].bit, 0, 1, 1) == -1);               /* held: once */
        CHECK(pressed_word == 0);
    }

    /* The stick turns the wheel, and A is the console's. */
    open_wheel();
    CHECK(tick(0, PAD_BUTTON_LEFT, 1, 1) == -1);
    CHECK(repeat_word == PAD_BUTTON_LEFT && held_word == PAD_BUTTON_LEFT);
    CHECK(tick(PAD_BUTTON_A, 0, 1, 1) == -1);
    CHECK(pressed_word == PAD_BUTTON_A);

    /* L or R held: the port's own combinations. */
    open_wheel();
    CHECK(tick(PAD_TRIGGER_L | PAD_TRIGGER_R | PAD_BUTTON_Y, 0, 1, 1) == -1);
    CHECK(pressed_word == 0);

    /* Pressed as the wheel turns: taken when it stops. */
    open_wheel();
    CHECK(tick(PAD_BUTTON_X, 0, 1, 0) == -1);
    CHECK(tick(0, 0, 1, 0) == -1);
    CHECK(tick(0, 0, 1, 1) == 5);
    CHECK(tick(0, 0, 1, 1) == -1);

    /* What was held as the wheel came up was for the menu before it. */
    away(20);
    tick(PAD_BUTTON_Y, 0, 0, 1);
    CHECK(tick(PAD_BUTTON_Y, 0, 1, 1) == -1);
    CHECK(tick(PAD_BUTTON_Y, 0, 1, 1) == -1);

    /* A second B out of a menu isn't Guard; a B a moment later is. */
    away(20);
    tick(PAD_BUTTON_B, 0, 0, 1);
    away(3);
    tick(0, 0, 1, 1);
    CHECK(tick(PAD_BUTTON_B, 0, 1, 1) == -1);
    for (i = 0; i < GUARD_GRACE; i++) {
        tick(0, 0, 1, 1);
    }
    CHECK(tick(PAD_BUTTON_B, 0, 1, 1) == 4);

    /* A turn of n places is n steps in each of a place's three frames. */
    skies_battle_buttons_spin(-2);
    CHECK(skies_battle_buttons_spin_frame() == -2 && skies_battle_buttons_spin_frame() == -2 &&
          skies_battle_buttons_spin_frame() == -2 && skies_battle_buttons_spin_frame() == 0);

    /* The names show while the wheel asks, and go as soon as a press leaves it. */
    {
        static const float at[7];
        static const signed char can[7] = {1, 1, 1, 1, 1, 1, 0};
        static const struct {
            unsigned int bit;
            int shown;
        } presses[] = {
            {0, 1},
            {PAD_BUTTON_A, 0},
            {PAD_BUTTON_B, 0},
            {PAD_BUTTON_DOWN, 1}, /* Run can't be chosen: a buzz */
            {PAD_BUTTON_LEFT, 1}, /* nobody to go back to */
            {PAD_BUTTON_RIGHT, 1},
            {PAD_BUTTON_START, 0},
        };
        for (i = 0; i < sizeof(presses) / sizeof(presses[0]); i++) {
            skies_battle_buttons_extras(0, 1);
            open_wheel();
            skies_battle_buttons_wheel(at, at, can, 3, 0.0f);
            tick(presses[i].bit, 0, 1, 1);
            CHECK((skies_battle_buttons_shown() != NULL) == presses[i].shown);
            open_wheel(); /* back again */
            skies_battle_buttons_wheel(at, at, can, 3, 0.0f);
            CHECK(skies_battle_buttons_shown() != NULL);
        }
    }

    if (failures == 0) {
        printf("battle buttons: all checks passed\n");
    }
    return failures != 0;
}
