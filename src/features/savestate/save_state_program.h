#ifndef SKIES_SAVE_STATE_PROGRAM_H
#define SKIES_SAVE_STATE_PROGRAM_H

/*
 * Save states: where the running program lies in memory, which build it is, and where its game
 * statics are (the development notes, "The program").
 */

#include <stddef.h>
#include <stdint.h>

typedef struct SkiesProgram {
    uint64_t base; /* its first byte in memory */
    uint64_t size;
    uint8_t id[16]; /* the linker's id: another build has its functions elsewhere */
    int fixed; /* a state is only put back in a program at the same address (save_state_program.c) */
} SkiesProgram;

const SkiesProgram *skies_state_program(void);

/* Whether the program may write there: a table a source declares const lies in a read-only part. */
int skies_state_writable(const void *data);

/* The statics of the game's sources and what kept_begin.h adds (0 the zeroed ones, 1 the rest). */
void skies_state_statics(int which, void **begin, size_t *size);

#endif
