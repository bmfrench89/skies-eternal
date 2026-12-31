/*
 * A left click for A (--click-to-interact, --mouse-camera or --battle-bar, docs/controls.md "A click"): walking or sailing, a click does
 * what A does (talk, open, use a door, land); in a conversation it moves the text on; at a choice it
 * picks the line it was on. Off with both of them, and nothing in the console's game.
 *
 * It becomes presses of controller 1 at the game's own reads (PADRead, src/sdk/pad.c), so the game
 * decides everything as it does for the button, and --record-pad keeps them.
 *
 * The field menu, shops, the save menu and the title have lists of their own, and there a click is
 * menu_click.c's. It stays out of the world map's panel, where a click would take whatever is lit. Battles
 * are the battle bar's (a battle's results screens too), and what comes up once one is over is the click's again.
 */

#include "menu_click.h"
#include "mouse.h"
#include "platform.h"

#include <dolphin/pad.h>

#include <stddef.h>
#include <stdint.h>
#include <string.h>

extern int32_t main_mode;             /* main mode: 6 field, 7 battle */
extern int32_t player_control_locked; /* 1 while the player has no free control */
extern int32_t player_input_diverted; /* 1 while the world map's panel has the buttons */
extern int32_t field_menu_open;       /* 1 while the field menu is up */
extern int32_t save_requested;        /* the save menu is asked for, or up */
extern int32_t task_index_limit;      /* the scheduler's limit: 0x7FFFFFFF when nothing holds the game */
extern int16_t dialog_window_state;   /* the dialog window's state: 2 to 7 while it shows, 6 a choice */
extern void *shop_screen_task;        /* the shop screen's task, or null */
extern void *battle_results_state;    /* a battle's results screens, which outlast its main mode, or null */
int ship_battle_running(void); /* ship_access.c: not the scene on its route once it is over */
unsigned char *skies_events_window(void); /* events.c: the dialog window's block while it shows */

#define FIELD_MODE 6
#define NO_LIMIT 0x7FFFFFFF
#define CHOOSING 6

/* The dialog window's block (MessageWindow, src/engine/text/message_window.c), whose selection bar
 * draws line n 24 units high at y_12 + y_offset_32 + 24 n of the screen's 480. */
#define WINDOW_Y 0x12
#define WINDOW_SELECTION 0x1C
#define WINDOW_SELECTIONS 0x20
#define WINDOW_Y_OFFSET 0x32
#define LINE_HEIGHT 24.0f

/* The game reads the pad 30 times a second. A press is held for two reads, as --press holds one,
 * and let go for one before the next. */
#define HELD_READS 2
#define CHOICE_READS 90 /* a choice that hasn't been made by then is given up */

enum { NOTHING, PRESSES_A, CHOICE };

static int button; /* what is down now, or 0 */
static int reads;  /* how long it has been */
static int follows_hand; /* it is held for as long as the mouse's button is */
static int rests;  /* the read after a press, with nothing down */
static int waiting; /* a click on its way: PRESSES_A or CHOICE */
static int line;    /* the choice's */
static int choice_reads;

static int half_word(const unsigned char *block, int at) {
    int16_t value;
    memcpy(&value, block + at, sizeof(value));
    return value;
}

/* What a click means now. */
static int meaning(void) {
    if (main_mode != FIELD_MODE || battle_results_state != NULL || ship_battle_running() || field_menu_open != 0 || shop_screen_task != NULL ||
        save_requested != 0 || skies_cheat_menu_open()) {
        return NOTHING;
    }
    if (dialog_window_state == CHOOSING) {
        return CHOICE;
    }
    if ((dialog_window_state >= 2 && dialog_window_state < 8) || skies_events_waits_press()) {
        return PRESSES_A; /* a conversation, or a discovery's card */
    }
    return player_control_locked == 0 && player_input_diverted == 0 && task_index_limit == NO_LIMIT ? PRESSES_A
                                                                                                    : NOTHING;
}

/* The choice's line at a place in the picture (0 its top, 1 its foot), or -1. */
static int line_at(float down) {
    const unsigned char *block = skies_events_window();
    float into;

    if (block == NULL) {
        return -1;
    }
    into = down * 480.0f - (float)(half_word(block, WINDOW_Y) + half_word(block, WINDOW_Y_OFFSET));
    if (into < 0.0f || into >= LINE_HEIGHT * (float)half_word(block, WINDOW_SELECTIONS)) {
        return -1;
    }
    return (int)(into / LINE_HEIGHT);
}

/* The next press toward the line that was clicked: up or down to it, then A. */
static int toward_line(void) {
    const unsigned char *block = skies_events_window();
    const int now = block != NULL ? half_word(block, WINDOW_SELECTION) : line;
    return now < line ? PAD_BUTTON_DOWN : now > line ? PAD_BUTTON_UP : PAD_BUTTON_A;
}

static void press(int which, int hand) {
    button = which;
    reads = 0;
    follows_hand = hand;
}

/*
 * skies_mouse_click_pad (port; --click-to-interact, --mouse-camera or --battle-bar).
 * Game: none; the game's read of the controller (PADRead, src/sdk/pad.c).
 * In: controller 1 as it stands, and whether it is the player's own (no replay, script or page of
 *   the port's has it).
 * Out: the buttons added to the pad, 0 for none.
 * Side effects: takes the click. A for a click on foot, on the ship, in a conversation or at a
 *   discovery's card, held as long as the mouse's button is; at a choice, the D-pad to the line clicked and
 *   then A, one press at a time. A button of the player's own calls a choice's presses off. In a menu, menu_click.c's.
 * Confirmed: tests/host/mouse_click_tests.c.
 */
int skies_mouse_click_pad(struct PADStatus *pad, int players) {
    float across, down;
    const int which = skies_mouse_take_click(&across, &down), notches = skies_mouse_take_wheel();
    const int clicked = which == SKIES_CLICK_LEFT, on = players && (skies_mouse_camera() || skies_battle_bar());
    const int in_menu = skies_menu_click_pad(pad, on && !skies_cheat_menu_open(), which, across, down, notches);
    const int now = on && in_menu < 0 ? meaning() : NOTHING;

    if (now == NOTHING) {
        button = rests = 0;
        waiting = NOTHING;
        return in_menu > 0 ? in_menu : 0;
    }
    if (waiting != now || (waiting == CHOICE && (pad->button != 0 || ++choice_reads > CHOICE_READS))) {
        waiting = NOTHING; /* the conversation went on, or the player did */
    }
    if (clicked && now == PRESSES_A) {
        waiting = PRESSES_A;
    } else if (clicked && waiting != CHOICE && (line = line_at(down)) >= 0) {
        waiting = CHOICE;
        choice_reads = 0;
    }
    if (button != 0) {
        reads++;
        if (reads < HELD_READS || (follows_hand && waiting == NOTHING && now == PRESSES_A && skies_mouse_left_held())) {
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
    if (waiting == PRESSES_A) {
        waiting = NOTHING;
        press(PAD_BUTTON_A, 1);
    } else if (waiting == CHOICE) {
        press(toward_line(), 0);
    } else {
        return 0;
    }
    pad->button |= (uint16_t)button;
    return button;
}
