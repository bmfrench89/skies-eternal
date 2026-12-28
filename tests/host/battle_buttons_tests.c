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

/* The same for a ship battle's wheel, and for its turn grid. */
static int ship_tick(unsigned int buttons, unsigned int stick, int ready) {
    tick(buttons, stick, 0, 1);
    return skies_battle_buttons_ship_command(ready, &pressed_word, &repeat_word);
}

static int turn_rounds = 4;
static unsigned int open_rounds = 0xF;

static int grid_tick(unsigned int buttons, unsigned int stick) {
    tick(buttons, stick, 0, 1);
    return skies_battle_buttons_round(&pressed_word, turn_rounds, open_rounds);
}

/* Which round each of left, down, up and right places a command in. */
static void check_rounds(int turn, unsigned int open, int l, int d, int u, int r) {
    static const unsigned int bits[4] = {PAD_BUTTON_LEFT, PAD_BUTTON_DOWN, PAD_BUTTON_UP, PAD_BUTTON_RIGHT};
    const int expected[4] = {l, d, u, r};
    int i, round;
    turn_rounds = turn;
    open_rounds = open;
    for (i = 0; i < 4; i++) {
        tick(0, 0, 0, 1);
        round = grid_tick(bits[i], 0);
        if (round != expected[i]) {
            printf("turn of %d, open %02X, button %d: round %d, not %d\n", turn, open, i, round, expected[i]);
            failures++;
        }
        skies_battle_buttons_rounds(0, 0, 0, turn, open);
        if (round >= 0) {
            CHECK(grid.buttons[round] != NULL && grid.buttons[round]->bit == bits[i]); /* what is drawn */
        }
    }
    turn_rounds = 4;
    open_rounds = 0xF;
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

static void ship_tests(void) {
    static const struct {
        unsigned int bit;
        int command;
        unsigned int original;
    } expected[] = {
        {PAD_BUTTON_B, 2, 0},  {PAD_BUTTON_X, 1, 0},    {PAD_BUTTON_Y, 4, 0},     {PAD_TRIGGER_Z, 6, 0},
        {PAD_BUTTON_UP, 5, 0}, {PAD_BUTTON_DOWN, 0, 0}, {PAD_BUTTON_RIGHT, 7, 0}, {PAD_BUTTON_LEFT, -1, PAD_BUTTON_B},
        {PAD_BUTTON_START, -1, 0},
    };
    static const float at[8];
    static const signed char there[8] = {1, 1, 1, 1, 1, 1, 1, 0}, ready[8] = {0, 1, 1, 1, 1, 1, 0, 1};
    size_t i;

    for (i = 0; i < sizeof(expected) / sizeof(expected[0]); i++) {
        away(20);
        ship_tick(0, 0, 1);
        CHECK(ship_tick(expected[i].bit, 0, 1) == expected[i].command);
        CHECK(pressed_word == expected[i].original);
        CHECK((repeat_word & 0xF) == 0);
        CHECK(ship_tick(expected[i].bit, 0, 1) == -1);
    }
    away(20);
    ship_tick(0, 0, 1);
    CHECK(ship_tick(0, PAD_BUTTON_LEFT, 1) == -1 && repeat_word == PAD_BUTTON_LEFT);

    /* Run isn't this member's, the special cannon isn't ready, and there is no crew yet. */
    skies_battle_buttons_ship_wheel(at, at, there, ready, 3, 0.0f);
    CHECK(skies_battle_buttons_shown() != NULL && skies_battle_buttons_shown()->ship);
    CHECK(skies_battle_buttons_ship_gear(0) == 1 && skies_battle_buttons_ship_gear(3) == 2);
    CHECK(skies_battle_buttons_ship_gear(6) == 1 && skies_battle_buttons_ship_gear(7) == 0);
    CHECK(skies_battle_buttons_ship_gear(8) == 0 && skies_battle_buttons_ship_gear(-1) == 0);
}

static void grid_tests(void) {
    static const unsigned int rounds[4] = {PAD_BUTTON_LEFT, PAD_BUTTON_DOWN, PAD_BUTTON_UP, PAD_BUTTON_RIGHT};
    int i;

    for (i = 0; i < 4; i++) {
        away(5);
        CHECK(grid_tick(rounds[i], 0) == i);
        CHECK((pressed_word & 0xF) == 0);
        CHECK(grid_tick(rounds[i], 0) == -1); /* held: once */
        CHECK(grid_tick(0, 0) == -1);
    }

    /* The last round of the turn is right's, in a party of any size. */
    check_rounds(4, 0x0F, 0, 1, 2, 3);
    check_rounds(3, 0x07, 0, 1, SKIES_ROUND_REFUSED, 2);
    check_rounds(2, 0x03, 0, SKIES_ROUND_REFUSED, SKIES_ROUND_REFUSED, 1);
    /* A taken round's button is refused, and no other round has it. */
    check_rounds(4, 0x0B, 0, 1, SKIES_ROUND_REFUSED, 3);
    check_rounds(3, 0x05, 0, SKIES_ROUND_REFUSED, SKIES_ROUND_REFUSED, 2);
    /* Into the next turn: the same buttons, and a party of three's spare one for a fourth round. */
    check_rounds(4, 0xFC, 4, 5, 2, 3);
    check_rounds(4, 0xFF, 0, 1, 2, 3);
    check_rounds(3, 0x3F, 0, 1, 3, 2);
    check_rounds(3, 0x3E, 3, 1, 4, 2);

    /* The stick is the console's. */
    away(5);
    CHECK(grid_tick(0, PAD_BUTTON_RIGHT) == -1 && pressed_word == PAD_BUTTON_RIGHT);

    /* A press that scrolled the list before the grid isn't the grid's; one made after the A that
     * opened it is, though the grid wasn't asking yet. */
    away(5);
    tick(PAD_BUTTON_DOWN, 0, 0, 1);
    tick(PAD_BUTTON_A, 0, 0, 1);
    CHECK(grid_tick(0, 0) == -1);
    away(5);
    tick(PAD_BUTTON_A, 0, 0, 1);
    tick(PAD_BUTTON_UP, 0, 0, 1);
    CHECK(grid_tick(0, 0) == 2);

    /* The D-pad's up on the wheel is Focus, not Focus in round 3. */
    away(20);
    ship_tick(0, 0, 1);
    CHECK(ship_tick(PAD_BUTTON_UP, 0, 1) == 5);
    CHECK(grid_tick(PAD_BUTTON_UP, 0) == -1);
    CHECK(grid_tick(0, 0) == -1);
    CHECK(grid_tick(PAD_BUTTON_UP, 0) == 2);

    /* L or R held: nothing. */
    away(5);
    tick(PAD_TRIGGER_L, 0, 0, 1);
    CHECK(grid_tick(PAD_TRIGGER_L | PAD_BUTTON_LEFT, 0) == -1);
    CHECK(grid_tick(0, 0) == -1);

    /* The pictures show while the grid asks, and go with the press that places the command. */
    grid_tick(0, 0);
    skies_battle_buttons_rounds(2, 0, 1, 4, 0xF);
    CHECK(skies_battle_buttons_grid() != NULL && skies_battle_buttons_grid()->member == 2);
    grid_tick(PAD_BUTTON_LEFT, 0);
    CHECK(skies_battle_buttons_grid() == NULL);
    skies_battle_buttons_rounds(2, 0, 1, 4, 0xF);
    away(3);
    CHECK(skies_battle_buttons_grid() == NULL);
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

    skies_battle_buttons_enable(1);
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

    ship_tests();
    grid_tests();

    if (failures == 0) {
        printf("battle buttons: all checks passed\n");
    }
    return failures != 0;
}
