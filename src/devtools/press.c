/* One press at a time, each confirmed (press.h). */

#include "press.h"

#define PRESS_LIMIT 20 /* frames for the menu to answer */
#define PRESS_HOLD 6   /* the most of them the button is held */
#define PRESS_GAP 3    /* frames with nothing held between two presses */

/* Where the press in hand stands, with the menu's signature as it is now. */
SkiesPressState skies_press_step(SkiesPress *press, unsigned int frame, unsigned int mark, unsigned short *button) {
    *button = 0;
    if (!press->pressing) {
        return frame - press->released < PRESS_GAP ? SKIES_PRESS_HELD : SKIES_PRESS_FREE;
    }
    if (mark != press->mark) {
        press->pressing = 0;
        press->in_a_row = 0;
        press->released = frame;
        return SKIES_PRESS_HELD;
    }
    if (frame - press->since < PRESS_LIMIT) {
        *button = frame - press->since < PRESS_HOLD ? press->button : 0;
        return SKIES_PRESS_HELD;
    }
    press->pressing = 0;
    press->released = frame;
    press->misses++;
    press->in_a_row++;
    return SKIES_PRESS_MISSED;
}

unsigned short skies_press_begin(SkiesPress *press, unsigned int frame, unsigned int mark, unsigned short button) {
    if (button != 0) {
        press->pressing = 1;
        press->button = button;
        press->since = frame;
        press->mark = mark;
        press->presses++;
    }
    return button;
}

/* FNV-1a over the values a press can change. */
unsigned int skies_press_mark(const int *parts, int count) {
    unsigned int hash = 2166136261u;
    int i;
    for (i = 0; i < count; i++) {
        hash = (hash ^ (unsigned int)parts[i]) * 16777619u;
    }
    return hash;
}
