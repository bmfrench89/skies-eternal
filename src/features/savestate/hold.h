#ifndef SKIES_HOLD_H
#define SKIES_HOLD_H

/*
 * A page shown over the stopped game (hold.cpp): the slots of the save states and the launcher's
 * options in the game. The page draws and reads its input; this keeps the game waiting under it.
 */

#include <imgui.h>

#include <cstdint>
#include <functional>
#include <vector>

struct HoldPage {
    /* Draws the page in the open frame. */
    std::function<void()> draw;
    /* Reads the input and acts on it, once a display frame. Returns whether the page stays. */
    std::function<bool()> step;
    /* Something to do before each of the frames begins. */
    std::function<void()> feed = [] {};
    /* The page reads the touch controls' buttons; one that is touched itself has them put away. */
    bool touch_buttons = true;
    /* The page has the keyboard to itself, so its keys press none of the pad's buttons. */
    bool keyboard = true;
};

/*
 * hold_game (port; save states and the options in the game).
 * Game: none; the top of the main loop, with the next tick's frame open and nothing drawn in it.
 * In: the page; the picture of the game, when there is one.
 * Out: none.
 * Side effects: holds the game while every display frame shows the page, until it says it is done.
 *   A frame is left open, for hold_resume or a state that is loaded. The game's sound plays on.
 * Confirmed: the development notes, "The screen of slots".
 */
void hold_game(const HoldPage &page);
/* The game goes on where it was: begins the open tick again, with the retrace clock from now. */
void hold_resume();

/* The picture of the game that the page shows behind itself: the next one shown is copied from the
 * GPU, which takes a tick or two. Ask, and look again each tick until it isn't waited for. */
constexpr int kHoldPictureWait = 30; /* ticks to wait before going on without */
void hold_picture_ask();
bool hold_picture_waiting();
/* A small copy (SKIES_STATE_PICTURE_BYTES) and the size of the whole one. Returns whether there is one. */
bool hold_picture_small(std::vector<uint8_t> &rgb, uint32_t &width, uint32_t &height);
/* The picture over the whole screen, black round it and `shade` over it. */
void hold_picture_draw(ImDrawList *list, ImVec2 size, ImU32 shade);
void hold_picture_done();

/* The box a picture of this shape fills in the middle of another box. */
void hold_fit(ImVec2 &from, ImVec2 &to, float shape);

#endif
