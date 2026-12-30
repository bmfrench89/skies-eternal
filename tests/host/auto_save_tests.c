/* When an automatic save is made (src/features/saves/auto_save_when.h), on made-up play. */
#include "auto_save_when.h"

#include <stdio.h>

static int failures;

#define CHECK(what)                                                                                                    \
    do {                                                                                                               \
        if (!(what)) {                                                                                                 \
            printf("%s:%d: %s\n", __FILE__, __LINE__, #what);                                                          \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

#define NEW 100
#define SAME 300

/* `ticks` of the same play; the tick a save was made on, from 1, or 0. Stops there. */
static int play(AutoSaveClock *clock, int ticks, int free, int used, int place) {
    for (int i = 1; i <= ticks; i++) {
        if (auto_save_tick(clock, free, used, place)) {
            return i;
        }
    }
    return 0;
}

int main(void) {
    AutoSaveClock clock = {NEW, SAME, 0, 0, 0, 0, 0};

    /* Nothing at first, however calm it is, and nothing while the player walks on. */
    CHECK(play(&clock, NEW - 1, 1, 0, 1) == 0);
    clock = (AutoSaveClock){NEW, SAME, 0, 0, 0, 0, 0};
    CHECK(play(&clock, 10 * SAME, 1, 1, 1) == 0);

    /* As the controls come back after a battle, steered or not. */
    CHECK(play(&clock, 50, 0, 1, 1) == 0);
    CHECK(play(&clock, 50, 1, 1, 1) == AUTO_SAVE_CALM);

    /* The same place waits the longer time, through one battle after another. */
    CHECK(play(&clock, NEW, 1, 1, 1) == 0);
    CHECK(play(&clock, 50, 0, 1, 1) == 0);
    CHECK(play(&clock, 20, 1, 1, 1) == 0);
    CHECK(play(&clock, SAME, 0, 1, 1) == 0);
    CHECK(play(&clock, 20, 1, 1, 1) == AUTO_SAVE_CALM);

    /* Another place needs the shorter one. */
    CHECK(play(&clock, NEW - 10, 0, 1, 2) == 0);
    CHECK(play(&clock, 9, 1, 1, 2) == 0);
    CHECK(play(&clock, 10, 0, 1, 2) == 0);
    CHECK(play(&clock, 9, 1, 1, 2) == AUTO_SAVE_CALM);

    /* No break in sight: when nothing is touched for a while. */
    CHECK(play(&clock, SAME + 10, 1, 1, 2) == 0);
    CHECK(play(&clock, AUTO_SAVE_IDLE - 1, 1, 0, 2) == 0);
    CHECK(play(&clock, 1, 1, 1, 2) == 0);
    CHECK(play(&clock, 200, 1, 0, 2) == AUTO_SAVE_IDLE);

    /* The player's own save, or a load, puts it off. */
    CHECK(play(&clock, 1, 1, 1, 2) == 0);
    CHECK(play(&clock, SAME - 2, 1, 0, 2) == 0);
    auto_save_restart(&clock);
    CHECK(play(&clock, 1, 1, 1, 2) == 0);
    CHECK(play(&clock, SAME - 2, 1, 0, 2) == 0);
    CHECK(play(&clock, 1, 1, 0, 2) == 1);

    /* Left alone overnight it keeps what it has, until something is pressed again. */
    CHECK(play(&clock, 100 * SAME, 1, 0, 2) == 0);
    CHECK(play(&clock, 1, 1, 1, 2) == 0);
    CHECK(play(&clock, 200, 1, 0, 2) == AUTO_SAVE_IDLE);
    /* A press in a battle or a menu counts. */
    CHECK(play(&clock, SAME, 0, 1, 2) == 0);
    CHECK(play(&clock, 20, 1, 0, 2) == AUTO_SAVE_CALM);

    /* Told when to get ready: nearly due, with the controls, as they come back or once they rest. */
    clock = (AutoSaveClock){NEW, SAME, 0, 0, 0, 0, 0};
    CHECK(play(&clock, NEW - 1, 1, 0, 1) == 0 && !auto_save_soon(&clock, 1, 1)); /* nothing touched */
    clock = (AutoSaveClock){NEW, SAME, 0, 0, 0, 0, 0};
    CHECK(play(&clock, NEW, 0, 1, 1) == 0 && !auto_save_soon(&clock, 0, 1) && auto_save_soon(&clock, 1, 1));
    CHECK(play(&clock, 20, 1, 1, 1) == AUTO_SAVE_CALM && !auto_save_soon(&clock, 1, 1));
    CHECK(play(&clock, SAME - AUTO_SAVE_SOON - AUTO_SAVE_REST - 1, 1, 1, 1) == 0);
    CHECK(play(&clock, AUTO_SAVE_REST, 1, 0, 1) == 0 && !auto_save_soon(&clock, 1, 1));
    CHECK(play(&clock, 1, 1, 0, 1) == 0 && auto_save_soon(&clock, 1, 1));
    CHECK(play(&clock, SAME, 1, 1, 1) == 0 && !auto_save_soon(&clock, 1, 1)); /* he walks on */

    printf("auto_save_tests: %s\n", failures == 0 ? "ok" : "FAILED");
    return failures != 0;
}
