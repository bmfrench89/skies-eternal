#ifndef SKIES_AUTO_SAVE_WHEN_H
#define SKIES_AUTO_SAVE_WHEN_H

/*
 * When an automatic save is made (auto_save.c, decision 0063), apart from the game so that a test
 * can run it (tests/host/auto_save_tests.c). Times are game ticks, 30 a second.
 *
 * Taking a state holds the game for a few hundredths of a second, so it is done where nobody is
 * steering: just as the player gets the controls back (after a battle, a menu, a scene or a talk),
 * or when they have touched nothing for a while. And not again until they have touched something: a
 * game left alone would fill every automatic slot with the same moment.
 */

#include <stdint.h>

#define AUTO_SAVE_CALM 5 /* ticks with the controls before the player has settled */
#define AUTO_SAVE_SOON 90 /* ticks before one may be due, to get ready for it */
#define AUTO_SAVE_REST 15 /* without a button or a stick, and one is likely */
#define AUTO_SAVE_IDLE 60 /* ticks without a button, a stick or the mouse */

typedef struct AutoSaveClock {
    int new_place; /* the setting: how long after the last one in another place */
    int same_place; /* and in the same one */
    int since; /* the last automatic save, the player's own, or a load */
    int calm; /* the player has had the controls */
    int idle; /* and has not used them */
    int touched; /* the player has used them since the last save */
    int place; /* where the last one was made; 0 for nowhere yet */
} AutoSaveClock;

/* Counts from zero again: the player saved, or the game went back to a save. */
static inline void auto_save_restart(AutoSaveClock *clock) {
    clock->since = clock->touched = 0;
}

static inline int auto_save_wait(const AutoSaveClock *clock, int place) {
    return place != clock->place ? clock->new_place : clock->same_place;
}

/* Whether to get ready for one: it is due, or nearly, and its moment is coming. Not sooner, for what is
 * got ready is 176 MB, and a battle or a scene may go on for long. */
static inline int auto_save_soon(const AutoSaveClock *clock, int free, int place) {
    return free && clock->touched && clock->since >= auto_save_wait(clock, place) - AUTO_SAVE_SOON &&
           (clock->calm < AUTO_SAVE_CALM || clock->idle >= AUTO_SAVE_REST);
}

/* One tick, with whether the player has the controls and is using them, and the place (not 0).
 * Returns whether to save now. */
static inline int auto_save_tick(AutoSaveClock *clock, int free, int used, int place) {
    if (clock->since < INT32_MAX) {
        clock->since++;
    }
    clock->touched |= used;
    if (!free) {
        clock->calm = clock->idle = 0;
        return 0;
    }
    if (clock->calm <= AUTO_SAVE_CALM) {
        clock->calm++;
    }
    clock->idle = used ? 0 : clock->idle < AUTO_SAVE_IDLE ? clock->idle + 1 : clock->idle;
    if (!clock->touched || clock->since < auto_save_wait(clock, place) ||
        (clock->calm != AUTO_SAVE_CALM && clock->idle < AUTO_SAVE_IDLE)) {
        return 0;
    }
    auto_save_restart(clock);
    clock->place = place;
    return 1;
}

#endif
