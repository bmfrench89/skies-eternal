/*
 * The mouse for the game (docs/controls.md, "The mouse"): whether the port holds the pointer, and
 * how far the mouse moved while it did. What the motion means belongs to the feature that asked
 * (the camera on foot: src/features/camera/mouse_camera.c); nothing here knows about the game.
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

#ifdef __cplusplus
}
#endif
