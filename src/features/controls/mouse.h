/*
 * The mouse for the game (docs/controls.md, "The mouse"): whether the port holds the pointer,
 * how far the mouse moved while it did, its two buttons and the wheel. What they mean belongs to the feature that asked
 * (the camera on foot and behind the ship: src/features/camera/mouse_camera.c; a click for A:
 * mouse_click.c, and in the menus menu_click.c); nothing here knows about the game.
 *
 * Held, the pointer is hidden and stays in the window (SDL's relative mode), and the motion
 * gathers until it is taken. Let go, it is the system's pointer again, back where it was.
 */
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

union SDL_Event;

/* vi.c hands it every window event. Losing the window lets the pointer go. */
void skies_mouse_event(const union SDL_Event *event);
/* Hold the pointer or let it go; asked every tick, it does nothing when nothing changes. The
 * window must have the keyboard for it to be held. Returns 1 while it is held. */
int skies_mouse_hold(int hold);
/* What the mouse moved since the last call, in its own counts (right and down are above 0). */
void skies_mouse_take(float *x, float *y);
/* The same, left to be taken. */
void skies_mouse_peek(float *x, float *y);
/* Which button went down since the last call, 0 for none, and how far across and down the picture the
 * pointer was (0 its left and top, 1 its right and foot, outside those in a black bar). A click made while
 * one of the port's pages stopped the game is forgotten (skies_mouse_forget_click) and isn't the game's. */
enum { SKIES_CLICK_LEFT = 1, SKIES_CLICK_RIGHT };
int skies_mouse_take_click(float *across, float *down);
void skies_mouse_forget_click(void);
/* The wheel's notches since the last call: above 0 turned up, away from the hand. */
int skies_mouse_take_wheel(void);
/* SKIES_CLICKS="FRAME:LINE,FRAME:LINE:ACROSS,FRAME:r,FRAME:wNOTCHES,..." clicks with nobody at the mouse, at a
 * place in the window as 640x480 (the middle across when it isn't given), right-clicks, and turns the wheel:
 * whether it is set, and at each read of the controller what is due. */
int skies_mouse_scripted(void);
void skies_mouse_script(unsigned int frame);
/* Whether the left button is down now. */
int skies_mouse_left_held(void);
/* And the right. */
int skies_mouse_right_held(void);

#ifdef __cplusplus
}
#endif
