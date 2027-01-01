/*
 * --auto-dialogue (docs/auto-dialogue.md): a finished page of the dialogue window turns by itself
 * once it has been up long enough to read. Only the ticks the finished page waits are counted.
 * The window itself still chooses whether to scroll or close, and plays its sound.
 * Contributed by SterkrMW (itsendymion/skies-eternal#9).
 */
#include "auto_advance.h"

#include <string.h>

enum Speed { OFF, SLOW, NORMAL, FAST, FIXED };
static enum Speed speed;
static int paused, blocked, was_down;
static int reading; /* a message is up and the game has the controller */
static int tapped;  /* the touch screen's button, since the last read */
static unsigned int elapsed, duration;

void skies_auto_dialogue_reset(void) {
    elapsed = duration = 0;
}

/*
 * skies_auto_dialogue_set (port; --auto-dialogue).
 * Game: none.
 * In: value, "slow", "normal", "fast", "fixed" or "off" (NULL is off).
 * Out: 1, or 0 for another value, which changes nothing.
 * Side effects: starts the page's time again and lifts a pause.
 * Confirmed: auto_dialogue_tests.
 */
int skies_auto_dialogue_set(const char *value) {
    if (value == NULL || strcmp(value, "off") == 0) {
        speed = OFF;
    } else if (strcmp(value, "slow") == 0) {
        speed = SLOW;
    } else if (strcmp(value, "normal") == 0) {
        speed = NORMAL;
    } else if (strcmp(value, "fast") == 0) {
        speed = FAST;
    } else if (strcmp(value, "fixed") == 0) {
        speed = FIXED;
    } else {
        return 0;
    }
    skies_auto_dialogue_reset();
    paused = blocked = was_down = reading = tapped = 0;
    return 1;
}

int skies_auto_dialogue_enabled(void) { return speed != OFF; }

/*
 * skies_auto_dialogue_input (port; from PADRead, while the option is on).
 * Game: none.
 * In: taken, whether the game doesn't have the controller or no message is up; down, whether the
 *   shortcut is held.
 * Out: none.
 * Side effects: the shortcut going down, or a tap on the touch screen's button, pauses or resumes.
 *   The time stands still while taken.
 * Confirmed: auto_dialogue_tests.
 */
void skies_auto_dialogue_input(int taken, int down) {
    blocked = taken;
    reading = !taken;
    if (speed != OFF && !blocked && ((down && !was_down) || tapped)) {
        paused = !paused;
        skies_auto_dialogue_reset(); /* give the reader the whole delay on resuming */
    }
    was_down = down;
    tapped = 0; /* one made while something else had the controller is dropped */
}

void skies_auto_dialogue_tap(void) { tapped = 1; }

int skies_auto_dialogue_reading(void) { return speed != OFF && reading; }

int skies_auto_dialogue_paused(void) { return paused; }

/* The game runs at 30 ticks per second. A character is a glyph, not a byte.
 * At normal speed allow one second plus one tick per character, up to five seconds. */
static unsigned int reading_ticks(unsigned int characters) {
    unsigned int normal = 30 + (characters < 120 ? characters : 120);
    switch (speed) {
    case SLOW: return (normal * 3 + 1) / 2;
    case FAST: return (normal * 2 + 2) / 3;
    case FIXED: return 90;
    default: return normal;
    }
}

/*
 * skies_auto_dialogue_wait (port; --auto-dialogue, from message_window_state_wait 0x8010D12C).
 * Game: none of its own; the window asks it where the console only asks for A.
 * In: flags, the window's (+0x00): 8 the continue marker, 0x80 close, 0x200 page break, 0x10 a timer
 *   or a choice, 0x40 a pause; characters, those on the page.
 * Out: 1 when the page turns now, as if A had been pressed.
 * Side effects: counts a tick; notes the turn in a --record-pad recording.
 * Confirmed: auto_dialogue_tests.
 */
int skies_auto_dialogue_wait(unsigned int flags, unsigned int characters) {
    /* Only the continue marker on a page break or close. Leave timed messages, scripted pauses and
     * empty control sequences to the game. A no-skip line (0x1000) only types at its own speed: once
     * it is up, the console takes A there as anywhere, so it turns too. */
    if (!(flags & 8) || !(flags & 0x280) || (flags & 0x50) || !characters) {
        skies_auto_dialogue_reset();
        return 0;
    }
    if (speed != OFF && !blocked) {
        if (!duration) {
            duration = reading_ticks(characters);
        }
        if (!paused) {
            ++elapsed;
        }
    }
    return skies_pad_dialogue_confirm(duration && elapsed >= duration);
}

float skies_auto_dialogue_progress(void) {
    if (!duration || blocked) {
        return 0.0f;
    }
    return paused ? -1.0f : (float)(duration - elapsed) / (float)duration;
}
