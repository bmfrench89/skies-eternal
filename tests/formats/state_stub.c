/*
 * Save states (src/features/savestate) for a test that links the converters without them: nothing is
 * saved, so what the converters hand over is dropped.
 */
#include <stddef.h>

#include "../../src/features/savestate/save_state.h"

void skies_state_bytes(SkiesState *state, const char *name, void *data, size_t size) {
    (void)state;
    (void)name;
    (void)data;
    (void)size;
}
