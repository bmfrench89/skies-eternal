/*
 * The save menu driver (docs/bot.md, "Phase 4"): saves to a file by its number. The save
 * menu opens from a save point's script, the world map's menu or --save-anywhere; the pilot
 * (pilot.c) hands it over whenever it is open, and the route's next `save FILE` line says
 * which file. With no such line it backs out without saving, and says so.
 *
 * It reads the menu (card_menu_view) and confirms each press by what it changed (press.h):
 * slot A, the file, Yes, then B out once "Saving completed" has come. The game reports a
 * save and a cancel alike when the menu closes (card_menu_result is 1 for both), so what
 * counts is the menu's own state after the write: a save is logged as "saved FILE", and a
 * card that is missing, damaged or full, or a write that fails, fails the run.
 */

#include "../game/include/card_access.h"
#include "bot.h"
#include "bridge.h"
#include "platform.h"
#include "press.h"

#define MODULE "skies::save"
#define LOST_LIMIT 1800 /* frames of the menu with nothing taking input: a write takes a few hundred at most */

void skies_events_note(const char *format, ...) SKIES_PRINTF(1, 2);

static SkiesPress press;
static int saved;             /* this menu has written the file */
static unsigned int saves;    /* saves written, over the run */
static unsigned int ready_frame, last_frame;

int skies_save_driver_open(void) {
    CardMenuView view;
    return card_menu_view(&view);
}

unsigned int skies_save_driver_saves(void) {
    return saves;
}

unsigned int skies_save_driver_misses(void) {
    return press.misses;
}

static u16 next_press(const CardMenuView *view, int file, const char **why) {
    int done = saved || file < 0;
    switch (view->state) {
    case CARD_STATE_CHOOSE_CARD:
        return done ? PAD_BUTTON_B : view->card == 0 ? PAD_BUTTON_A : PAD_BUTTON_UP;
    case CARD_STATE_FILES:
        return done ? PAD_BUTTON_B
               : view->file < file ? PAD_BUTTON_DOWN
               : view->file > file ? PAD_BUTTON_UP
                                   : PAD_BUTTON_A;
    case CARD_STATE_YES_NO:
        return done || view->file != file ? PAD_BUTTON_B : view->yes ? PAD_BUTTON_A : PAD_BUTTON_UP;
    case CARD_STATE_CARD_MESSAGE:
    case CARD_STATE_MESSAGE:
        if (done) {
            return PAD_BUTTON_A;
        }
        *why = "the save menu cannot use the card";
        return 0;
    case CARD_STATE_WRITE_FAILED:
        *why = "the save was not written";
        return 0;
    case CARD_STATE_FORMAT_YES_NO:
        if (done) {
            return view->yes ? PAD_BUTTON_DOWN : PAD_BUTTON_A;
        }
        *why = "the save menu asks to format the card";
        return 0;
    }
    return 0;
}

/* The save menu's buttons for this frame, towards `file` (0 the first; -1 to leave without
 * saving). `why` is set when the run should fail. */
unsigned short skies_save_driver_buttons(unsigned int frame, int file, const char **why) {
    CardMenuView view;
    unsigned int mark;
    u16 button;
    int takes;
    if (!card_menu_view(&view)) {
        return 0;
    }
    if (frame - last_frame > 1) { /* the menu has only now opened */
        saved = 0;
        ready_frame = frame;
        press.pressing = 0;
        if (file < 0) {
            skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: a save menu with no save line ahead; leaving it", frame);
        }
    }
    last_frame = frame;
    if (view.state == CARD_STATE_SAVED && !saved) {
        saved = 1;
        saves++;
        skies_events_note("saved %d", view.file);
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: saved to file #%d", frame, view.file + 1);
    }
    takes = view.ready && (view.state == CARD_STATE_CHOOSE_CARD || view.state == CARD_STATE_FILES ||
                           view.state == CARD_STATE_YES_NO || view.state == CARD_STATE_CARD_MESSAGE ||
                           view.state == CARD_STATE_MESSAGE || view.state == CARD_STATE_WRITE_FAILED ||
                           view.state == CARD_STATE_FORMAT_YES_NO);
    if (takes) {
        ready_frame = frame;
    } else if (frame - ready_frame > LOST_LIMIT) {
        *why = "the save menu took no input for 1800 frames";
        return 0;
    }
    {
        const int parts[] = {view.state, view.card, view.file, view.yes, takes};
        mark = skies_press_mark(parts, (int)(sizeof(parts) / sizeof(parts[0])));
    }
    switch (skies_press_step(&press, frame, mark, &button)) {
    case SKIES_PRESS_HELD:
        return button;
    case SKIES_PRESS_MISSED:
        skies_events_note("save missed %02x %04x", view.state, press.button);
        skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: the save menu (state 0x%02X, file %d) did not take button %04x", frame,
                  view.state, view.file, press.button);
        if (press.in_a_row > SKIES_PRESS_MISS_LIMIT) {
            *why = "the save menu took no press";
        }
        return 0;
    case SKIES_PRESS_FREE:
        break;
    }
    return takes ? skies_press_begin(&press, frame, mark, next_press(&view, file, why)) : 0;
}
