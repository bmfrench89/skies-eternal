#ifndef SKIES_HOST_FAST_CORES_H
#define SKIES_HOST_FAST_CORES_H

/* When the game's busiest threads belong on the fast cores (src/host/fast_cores.c): decided from
 * each tick's work alone, so that it can be tested without a phone (tests/host/fast_cores_tests.c). */

#define FAST_CORES_HEAVY_NS 18000000ull /* a tick's work that is heavy on the slower cores */
#define FAST_CORES_CALM_NS 14000000ull  /* one that is calm on the fast ones */
#define FAST_CORES_HEAVY_TICKS 2        /* heavy ticks running before the threads move there */
#define FAST_CORES_HOLD 60              /* calm ticks running before they are let go (2 s) */
#define FAST_CORES_HOLD_MAX 1920        /* the most that grows to (64 s) */
#define FAST_CORES_RETURN 150           /* heavy again within this many ticks: let go too soon */

typedef struct SkiesFastCores {
    int fast;           /* the threads are on the fast cores */
    unsigned int run;   /* heavy ticks running while not, calm ones while they are */
    unsigned int hold;  /* calm ticks running to wait for (0: FAST_CORES_HOLD) */
    unsigned int since; /* ticks since they were let go; 0 when they never were */
} SkiesFastCores;

/* One tick, and its work for its pictures. Returns whether the threads belong on the fast cores. */
static inline int fast_cores_step(SkiesFastCores *state, unsigned long long work_ns) {
    if (state->hold == 0) {
        state->hold = FAST_CORES_HOLD;
    }
    if (!state->fast) {
        if (state->since != 0 && state->since <= FAST_CORES_RETURN) {
            state->since++;
        }
        state->run = work_ns >= FAST_CORES_HEAVY_NS ? state->run + 1 : 0;
        if (state->run >= FAST_CORES_HEAVY_TICKS) {
            if (state->since != 0) {
                /* The scene is heavy only on the slower cores: going back and forth every two
                 * seconds would show, so each return this soon doubles the wait. */
                if (state->since <= FAST_CORES_RETURN) {
                    state->hold = state->hold * 2 > FAST_CORES_HOLD_MAX ? FAST_CORES_HOLD_MAX : state->hold * 2;
                } else {
                    state->hold = FAST_CORES_HOLD;
                }
            }
            state->fast = 1;
            state->run = 0;
        }
    } else {
        state->run = work_ns <= FAST_CORES_CALM_NS ? state->run + 1 : 0;
        if (state->run >= state->hold) {
            state->fast = 0;
            state->run = 0;
            state->since = 1;
        }
    }
    return state->fast;
}

#endif
