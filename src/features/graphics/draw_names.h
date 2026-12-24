#ifndef SKIES_DRAW_NAMES_H
#define SKIES_DRAW_NAMES_H

/* Names for the things --fps blends between ticks (frame_rate.c; the development notes, "Names"),
 * apart from it so that they can be tested without the game (tests/host/draw_names_tests.c).
 *
 * A name is the task a thing belongs to, that task's life and the model it draws. The life is what makes an
 * address a name: a puff of smoke that ends frees its task, and the next puff, of another emitter too, is given
 * the same memory a few ticks later. */

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define DRAW_LIVES 8192 /* slots at first, a power of two */

/* Every address a task was seen born at, and its life there. It only grows: clearing it would give everything
 * alive another name for a tick (Lambda Burst's fire in shreds for a picture, 2026-12-23), and the tasks' heap
 * has only so many addresses. */
typedef struct {
    struct DrawLife {
        uintptr_t at;
        uint32_t life;
    } *slots; /* NULL until the first birth */
    uint32_t size;
    uint32_t used;
    uint32_t born; /* lives given out so far; never runs back, so no two lives share a number */
} DrawLives;

static inline uint64_t draw_names_mix(uint64_t h, uint64_t word) {
    h = (h ^ word) * 0x9E3779B97F4A7C15ull;
    return h ^ (h >> 32);
}

static inline uint32_t draw_lives_slot(const struct DrawLife *slots, uint32_t size, uintptr_t at) {
    uint32_t i = (uint32_t)draw_names_mix(0x5167ull, at) & (size - 1);
    while (slots[i].at != 0 && slots[i].at != at) {
        i = (i + 1) & (size - 1);
    }
    return i;
}

/* A new life begins at `at`. The table doubles when half full; without the memory for that it is cleared, and
 * what still lives then has life 0, another name for one tick. */
static inline void draw_lives_begin(DrawLives *lives, const void *at) {
    uint32_t i;
    if (at == NULL) {
        return;
    }
    if (lives->used >= lives->size / 2) {
        uint32_t size = lives->size != 0 ? lives->size * 2 : DRAW_LIVES;
        struct DrawLife *slots = (struct DrawLife *)calloc(size, sizeof(*slots));
        if (slots != NULL) {
            for (i = 0; i < lives->size; i++) {
                if (lives->slots[i].at != 0) {
                    slots[draw_lives_slot(slots, size, lives->slots[i].at)] = lives->slots[i];
                }
            }
            free(lives->slots);
            lives->slots = slots;
            lives->size = size;
        } else if (lives->slots == NULL) {
            return;
        } else {
            memset(lives->slots, 0, lives->size * sizeof(*slots));
            lives->used = 0;
        }
    }
    i = draw_lives_slot(lives->slots, lives->size, (uintptr_t)at);
    lives->used += lives->slots[i].at == 0;
    lives->slots[i].at = (uintptr_t)at;
    lives->slots[i].life = ++lives->born;
}

static inline uint32_t draw_lives_of(const DrawLives *lives, const void *at) {
    return lives->slots != NULL ? lives->slots[draw_lives_slot(lives->slots, lives->size, (uintptr_t)at)].life : 0;
}

/* Never 0, which is no name. */
static inline uint64_t draw_name(const DrawLives *lives, const void *owner, const void *object) {
    uint64_t h = draw_names_mix(0xCBF29CE484222325ull, (uintptr_t)owner);
    h = draw_names_mix(h, draw_lives_of(lives, owner));
    h = draw_names_mix(h, (uintptr_t)object);
    return h != 0 ? h : 1;
}

#endif
