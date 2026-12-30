#ifndef SKIES_SAVE_STATE_SLOTS_H
#define SKIES_SAVE_STATE_SLOTS_H

/*
 * Save states: what the slots (save_state_slots.cpp) use of the states themselves (save_state.c),
 * and the other way round.
 */

#include "save_state_file.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The running game's state: fills in the header and returns the state, a block the caller frees,
 * or NULL. At the top of the main loop only. */
uint8_t *skies_state_take(SkiesStateHeader *header);
/* Puts a state back (left as it is). At the top of the main loop only. Returns 0, with the game
 * untouched, when skies_state_refusal has a reason. */
int skies_state_put_back(const SkiesStateHeader *header, const uint8_t *state);
/* Why this program can't go on from the state, as a line for the player, or NULL when it can. */
const char *skies_state_refusal(const SkiesStateHeader *header);
/* Why no state can be saved or loaded at this moment, as such a line, or NULL. */
const char *skies_state_blocked(void);

/* Top of the main loop: does what the keys, the controller or the screen of slots asked for.
 * Returns whether a state was loaded. */
int skies_state_slots_poll(void);
/* Reads the slots' files, the first time it is asked. */
void skies_state_slots_read(void);
/* One will be asked for in a few seconds: gets the memory for it ready meanwhile. */
void skies_state_slots_automatic_soon(void);
/* Asks for a state in the oldest of the automatic slots (src/features/saves/auto_save.h). */
int skies_state_slots_automatic(void);
/* For a run without hands: opens the screen of slots and plays `moves` in it (save_state_slots.cpp). */
void skies_state_slots_script(const char *moves);

#ifdef __cplusplus
}
#endif

#endif
