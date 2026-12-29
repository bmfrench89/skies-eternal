/*
 * One press at a time, each confirmed: what the bot's menu drivers share (ship_driver.c,
 * save_driver.c, heal_driver.c; docs/bot.md, "How a menu is driven"). A driver reads its menu each frame,
 * makes a signature of everything a press can change, and asks here what to hold. A press is
 * held until the signature moves, for at most PRESS_HOLD frames, then let go; one the menu
 * has not answered in PRESS_LIMIT frames is a miss, and the driver looks again and tries
 * again. There are no counted key sequences.
 */

#ifndef SKIES_DEVTOOLS_PRESS_H
#define SKIES_DEVTOOLS_PRESS_H

#define SKIES_PRESS_MISS_LIMIT 20 /* misses in a row that fail a run */

typedef struct {
    int pressing;                 /* a press waits for its answer */
    unsigned short button;
    unsigned int since, released; /* the frames it began, and the last was let go */
    unsigned int mark;            /* the menu's signature when it began */
    unsigned int presses, misses, in_a_row;
} SkiesPress;

typedef enum {
    SKIES_PRESS_FREE,   /* nothing is held: the driver may press */
    SKIES_PRESS_HELD,   /* `button` answers for this frame (0 while it is let go) */
    SKIES_PRESS_MISSED  /* the last press got no answer; nothing is held this frame */
} SkiesPressState;

SkiesPressState skies_press_step(SkiesPress *press, unsigned int frame, unsigned int mark, unsigned short *button);
unsigned short skies_press_begin(SkiesPress *press, unsigned int frame, unsigned int mark, unsigned short button);
unsigned int skies_press_mark(const int *parts, int count);

#endif
