/*
 * Tests of when storms come and how hard they rain (src/features/worldmap/storm_schedule.h).
 * tools/checks.sh builds and runs them under the units-only preset:
 *
 *     cmake --build --preset units-only --target storm_schedule_tests
 *     build/units-only/storm_schedule_tests
 */

#include "storm_schedule.h"

#include <stdio.h>

static int failures;

#define CHECK(condition, what)                                                                                         \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            printf("%s:%d: %s\n", __FILE__, __LINE__, what);                                                           \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

#define HOURS(n) ((n) * 3600)

/* skies_weather_sky's: how hard it rains under that much storm. */
static float rain(float storm) { return smoothly(0.3f, 0.95f, storm); }

typedef struct Share {
    float wet, light, downpour, most_step;
} Share;

static Share on_foot(int apart) {
    Share share = {0};
    float last = shower_on_foot(0.0, apart);
    const int seconds = HOURS(400);
    for (int s = 1; s <= seconds; s++) {
        const float storm = shower_on_foot(s, apart), falls = rain(storm);
        share.wet += falls > 0.02f;
        share.light += falls > 0.02f && falls < 0.45f;
        share.downpour += falls > 0.9f;
        share.most_step = fmaxf(share.most_step, fabsf(storm - last));
        last = storm;
    }
    share.light /= share.wet;
    share.downpour /= share.wet;
    share.wet /= (float)seconds;
    return share;
}

/* How many of three storms there are at a time, and the most one changes in a second. */
static float adrift(int apart, float *most_step) {
    double sum = 0.0;
    *most_step = 0.0f;
    for (unsigned which = 0; which < 3; which++) {
        float last = -1.0f;
        for (int s = 0; s < HOURS(40); s++) {
            float force;
            const float there = storm_adrift(s, apart, which, 3, &force), all = there * (0.7f + 0.3f * force);
            CHECK(there >= 0.0f && there <= 1.0f && force >= 0.0f && force <= 1.0f, "a storm's shares are 0 to 1");
            sum += there;
            if (last >= 0.0f) {
                *most_step = fmaxf(*most_step, fabsf(all - last));
            }
            last = all;
        }
    }
    return (float)(sum / HOURS(40));
}

int main(void) {
    const Share often = on_foot(STORMS_OFTEN), sometimes = on_foot(STORMS_SOMETIMES), rarely = on_foot(STORMS_RARELY);
    float step_often, step_sometimes, step_rarely;
    const float all = adrift(STORMS_OFTEN, &step_often), half = adrift(STORMS_SOMETIMES, &step_sometimes),
                few = adrift(STORMS_RARELY, &step_rarely);

    printf("on foot, wet: often %.0f%%, sometimes %.0f%%, rarely %.0f%%; of the wet time %.0f%% is light and %.0f%% a downpour\n",
           often.wet * 100, sometimes.wet * 100, rarely.wet * 100, often.light * 100, often.downpour * 100);
    printf("storms on the map: often %.2f, sometimes %.2f, rarely %.2f\n", all, half, few);
    printf("the first showers:");
    for (long turn = 0; turn < 8; turn++) {
        printf(" %.2f", rain(0.52f + 0.48f * shower_force(turn, 9u)));
    }
    printf("\n");

    CHECK(often.wet > 0.45f && often.wet < 0.65f, "often: it rains about half the time");
    CHECK(fabsf(sometimes.wet / often.wet - 0.5f) < 0.05f, "sometimes: half as much");
    CHECK(fabsf(rarely.wet / often.wet - 0.25f) < 0.05f, "rarely: a quarter as much");
    CHECK(often.light > 0.35f, "more than a third of the wet time is light");
    CHECK(often.downpour > 0.05f && often.downpour < 0.25f, "downpours come, and are the fewest");
    CHECK(often.most_step < 0.02f && sometimes.most_step < 0.02f && rarely.most_step < 0.02f, "a shower never jumps");
    CHECK(all == 3.0f, "often: the three storms are always there");
    CHECK(half > 1.2f && half < 1.5f, "sometimes: about half of them");
    CHECK(few > 0.6f && few < 0.75f, "rarely: about a quarter");
    CHECK(step_often < 0.02f && step_sometimes < 0.02f && step_rarely < 0.02f, "a storm never jumps");
    CHECK(shower_on_foot(0.0, STORMS_RARELY) == 0.0f, "rarely: a game starts dry");
    CHECK(shower_on_foot(1234.5, STORMS_OFTEN) == shower_on_foot(1234.5, STORMS_OFTEN), "the same clock, the same shower");

    printf(failures == 0 ? "storm schedule tests passed\n" : "%d storm schedule tests failed\n", failures);
    return failures != 0;
}
