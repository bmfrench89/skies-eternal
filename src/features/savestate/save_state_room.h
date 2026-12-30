#ifndef SKIES_SAVE_STATE_ROOM_H
#define SKIES_SAVE_STATE_ROOM_H

/*
 * The room a state is copied into, and the copying: what the game stands still for while a state is
 * taken (docs/save-states.md, "The time it takes").
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* A state is coming: gets its room ready on a thread, so that the system's first touch of 160 MB of
 * new memory doesn't fall into the save. Nothing while room is ready. Any time, game thread only. */
void skies_state_room_prepare(void);
/* The room for a state, for the caller to free, and its size: the one made ready, or a new one.
 * NULL without memory. */
uint8_t *skies_state_room(size_t *size);
/* How much the last state needed, for the next one's room. */
void skies_state_room_used(size_t size);
/* memcpy, on several threads when it is large. */
void skies_state_copy(void *to, const void *from, size_t size);

#ifdef __cplusplus
}
#endif

#endif
