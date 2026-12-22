/*
 * Tests of when a heavy scene's threads go to a phone's fast cores (src/host/fast_cores.h).
 * tools/checks.sh builds and runs them under the units-only preset:
 *
 *     cmake --build --preset units-only --target fast_cores_tests
 *     build/units-only/fast_cores_tests
 */

#include "fast_cores.h"

#include <stdio.h>

#define MS 1000000ull

static int failures;

#define CHECK(condition, what)                                                                                         \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            printf("%s:%d: %s\n", __FILE__, __LINE__, what);                                                           \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

/* Ticks of the same work until the answer is `fast`, at most `most`. */
static unsigned int ticks_until(SkiesFastCores *state, unsigned long long work, int fast, unsigned int most) {
    for (unsigned int tick = 1; tick <= most; tick++) {
        if (fast_cores_step(state, work) == fast) {
            return tick;
        }
    }
    return 0;
}

int main(void) {
    {
        SkiesFastCores state = {0};
        CHECK(ticks_until(&state, 10 * MS, 1, 1000) == 0, "a calm scene stays off the fast cores");
        CHECK(fast_cores_step(&state, 40 * MS) == 0 && fast_cores_step(&state, 10 * MS) == 0 &&
                  fast_cores_step(&state, 40 * MS) == 0,
              "a lone heavy tick (a load) moves nothing");
        CHECK(fast_cores_step(&state, 29 * MS) == 1, "the second heavy tick running moves the threads");
        CHECK(ticks_until(&state, 16 * MS, 0, 1000) == 0, "work between the two limits keeps them there");
        CHECK(ticks_until(&state, 12 * MS, 0, 1000) == FAST_CORES_HOLD, "calm for the hold lets them go");
    }
    {
        /* Heavy on the slower cores, calm on the fast ones: each quick return doubles the hold. */
        SkiesFastCores state = {0};
        unsigned int hold = FAST_CORES_HOLD;
        for (int round = 0; round < 8; round++) {
            CHECK(ticks_until(&state, 20 * MS, 1, 10) == FAST_CORES_HEAVY_TICKS, "heavy again: back at once");
            CHECK(ticks_until(&state, 12 * MS, 0, 4000) == hold, "the hold doubles, up to its most");
            hold = hold * 2 > FAST_CORES_HOLD_MAX ? FAST_CORES_HOLD_MAX : hold * 2;
        }
        CHECK(ticks_until(&state, 10 * MS, 1, FAST_CORES_RETURN + 1) == 0, "calm on the slower cores too");
        CHECK(ticks_until(&state, 20 * MS, 1, 10) == FAST_CORES_HEAVY_TICKS, "a later heavy scene");
        CHECK(ticks_until(&state, 12 * MS, 0, 4000) == FAST_CORES_HOLD, "starts from the first hold again");
    }
    if (failures != 0) {
        printf("%d fast core checks failed\n", failures);
        return 1;
    }
    printf("fast core tests passed\n");
    return 0;
}
