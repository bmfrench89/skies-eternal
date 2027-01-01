#ifndef SKIES_AUTO_ADVANCE_H
#define SKIES_AUTO_ADVANCE_H

#ifdef __cplusplus
extern "C" {
#endif

/* Port-owned state. The one field message window keeps its original layout. */
int skies_auto_dialogue_set(const char *speed);
int skies_auto_dialogue_enabled(void);
void skies_auto_dialogue_reset(void);
void skies_auto_dialogue_input(int blocked, int down);
int skies_auto_dialogue_wait(unsigned int flags, unsigned int characters);
/* 0 outside a countdown, -1 while paused, otherwise the fraction of time left. */
float skies_auto_dialogue_progress(void);

/* The touch screen's button (touch_controls.cpp): a tap pauses or resumes at the next read, as the
 * shortcut does. It shows while a message is up, whether or not its page is finished. */
void skies_auto_dialogue_tap(void);
int skies_auto_dialogue_reading(void);
int skies_auto_dialogue_paused(void);
/* Whether a finger at (x, y), each 0 to 1 across the window, is on that button (dialogue_log.cpp). */
int skies_auto_dialogue_button_at(float x, float y);

/* Unmapped shortcuts (dialogue_log.cpp) and frame-exact confirmations (pad.c). */
int skies_auto_dialogue_shortcut(void);
int skies_pad_dialogue_confirm(int due);

#ifdef __cplusplus
}
#endif
#endif
