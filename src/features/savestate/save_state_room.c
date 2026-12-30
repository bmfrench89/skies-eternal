/* The room a save state is copied into, and the copying (save_state_room.h). */

#include "save_state_room.h"

#include <SDL3/SDL_atomic.h>
#include <SDL3/SDL_cpuinfo.h>
#include <SDL3/SDL_thread.h>

#include <stdlib.h>
#include <string.h>

#define FIRST_ROOM ((size_t)176 * 1024 * 1024) /* a state is about 160 MB */
#define SPARE ((size_t)4 * 1024 * 1024)        /* from one state to the next */
#define PAGE 4096 /* or larger */
#define PIECE ((size_t)1024 * 1024)
#define LARGE (4 * PIECE)
#define HELPERS 3

static size_t wanted = FIRST_ROOM;
static uint8_t *ready;
static size_t ready_size;
static SDL_Thread *preparing;
static SDL_AtomicInt needed; /* the state is being taken: no more preparing */

static int SDLCALL prepare(void *unused) {
    (void)unused;
    ready = malloc(ready_size);
    /* A write to each page is what makes the system give it. Left where it is when the state comes first. */
    for (size_t at = 0; ready != NULL && at < ready_size && !SDL_GetAtomicInt(&needed); at += PAGE) {
        ((volatile uint8_t *)ready)[at] = 1;
    }
    return 0;
}

void skies_state_room_prepare(void) {
    if (preparing != NULL || ready != NULL) {
        return;
    }
    ready_size = wanted;
    SDL_SetAtomicInt(&needed, 0);
    preparing = SDL_CreateThread(prepare, "save state room", NULL);
}

uint8_t *skies_state_room(size_t *size) {
    uint8_t *room;

    SDL_SetAtomicInt(&needed, 1);
    SDL_WaitThread(preparing, NULL); /* nothing for NULL */
    preparing = NULL;
    room = ready;
    *size = ready_size;
    ready = NULL;
    if (room != NULL && *size < wanted) {
        free(room);
        room = NULL;
    }
    if (room == NULL) {
        *size = wanted;
        room = malloc(wanted);
    }
    return room;
}

void skies_state_room_used(size_t size) { wanted = size + SPARE > FIRST_ROOM ? size + SPARE : FIRST_ROOM; }

typedef struct Copying {
    uint8_t *to;
    const uint8_t *from;
    size_t size;
    SDL_AtomicInt next; /* the next piece nobody has taken */
} Copying;

/* Takes pieces until none is left, so a thread on a slow core does fewer. */
static int SDLCALL copy_pieces(void *data) {
    Copying *copying = data;

    for (;;) {
        const size_t at = (size_t)SDL_AddAtomicInt(&copying->next, 1) * PIECE;
        if (at >= copying->size) {
            return 0;
        }
        memcpy(copying->to + at, copying->from + at, copying->size - at < PIECE ? copying->size - at : PIECE);
    }
}

void skies_state_copy(void *to, const void *from, size_t size) {
    Copying copying = {to, from, size, {0}};
    SDL_Thread *helpers[HELPERS];
    int count = size < LARGE ? 0 : SDL_GetNumLogicalCPUCores() - 1;

    if (count <= 0) {
        memcpy(to, from, size);
        return;
    }
    count = count > HELPERS ? HELPERS : count;
    for (int i = 0; i < count; i++) {
        helpers[i] = SDL_CreateThread(copy_pieces, "save state copy", &copying);
    }
    copy_pieces(&copying);
    for (int i = 0; i < count; i++) {
        SDL_WaitThread(helpers[i], NULL);
    }
}
