/* New Game+'s numbers (src/features/newgameplus/new_game_plus_scale.h), on made-up ones. */
#include "new_game_plus_scale.h"

#include <stdio.h>

static int failures;

#define CHECK(what)                                                                                                    \
    do {                                                                                                               \
        if (!(what)) {                                                                                                 \
            printf("%s:%d: %s\n", __FILE__, __LINE__, #what);                                                          \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

int main(void) {
    int32_t totals[99];
    int flag;
    int i;

    /* The story's level starts at 1, never falls and ends at 33. */
    CHECK(skies_ngp_story_level(0) == 1.0f);
    CHECK(skies_ngp_story_level(0x9C) == 13.0f);
    CHECK(skies_ngp_story_level(0x23F) == 33.0f);
    for (flag = 1; flag < SKIES_NGP_STORY_FLAGS; flag++) {
        CHECK(skies_ngp_story_level(flag) >= skies_ngp_story_level(flag - 1));
    }

    /* A level 33 party meets enemies near its level at both ends of the story, and stronger
     * ones each time round. A weak party never makes a place easier. */
    CHECK(fabsf(skies_ngp_target_level(1.0f, 33.0f, 1) - 33.4f) < 0.001f);
    CHECK(skies_ngp_target_level(33.0f, 45.0f, 1) == 47.0f);
    CHECK(skies_ngp_target_level(20.0f, 33.0f, 2) > skies_ngp_target_level(20.0f, 33.0f, 1));
    CHECK(skies_ngp_target_level(33.0f, 10.0f, 1) == 33.0f);
    CHECK(skies_ngp_stat_ratio(33.0f, 33.0f) == 1.0f);
    CHECK(skies_ngp_hp_ratio(5.0f, 30.0f) > skies_ngp_stat_ratio(5.0f, 30.0f));

    /* Strength starts at 1, always rises, and is about what a party gained by level 33. */
    CHECK(skies_ngp_strength(1.0f) == 1.0f && fabsf(skies_ngp_wits(1.0f) - 1.0f) < 0.001f);
    CHECK(fabsf(skies_ngp_strength(33.0f) - 7.1f) < 0.001f && fabsf(skies_ngp_wits(33.0f) - 7.27f) < 0.01f);
    for (i = 2; i <= 120; i++) {
        CHECK(skies_ngp_strength((float)i) > skies_ngp_strength((float)(i - 1)));
        CHECK(skies_ngp_wits((float)i) > skies_ngp_wits((float)(i - 1)));
    }
    CHECK(skies_ngp_strength(43.0f) - skies_ngp_strength(33.0f) < 1.0f);

    /* A number never falls, never passes the most, and one that means something stays. */
    CHECK(skies_ngp_scaled(100, 2.5f, 9999) == 250);
    CHECK(skies_ngp_scaled(100, 0.5f, 9999) == 100);
    CHECK(skies_ngp_scaled(5000, 9.0f, 9999) == 9999);
    CHECK(skies_ngp_scaled(12000, 9.0f, 9999) == 12000);
    CHECK(skies_ngp_scaled(0, 9.0f, 9999) == 0);
    CHECK(skies_ngp_scaled(-1, 9.0f, 9999) == -1);

    /* Experience: the total for level n is 10 * n * n here, so level 5 takes 90 and 30 takes 590. */
    for (i = 0; i < 99; i++) {
        totals[i] = 10 * i * i;
    }
    CHECK(fabsf(skies_ngp_exp_ratio(totals, 5.0f, 30.0f) - 590.0f / 90.0f) < 0.001f);
    CHECK(skies_ngp_exp_ratio(totals, 30.0f, 5.0f) == 1.0f);
    CHECK(skies_ngp_exp_ratio(totals, 33.0f, 120.0f) > 1.0f);

    /* A battle gives a tenth of a level at most, but no enemy less than it gives anyway. */
    CHECK(skies_ngp_exp_most(totals, 30.0f) == 59);
    CHECK(skies_ngp_exp(2, 10.0f, 0, 59) == 20);
    CHECK(skies_ngp_exp(2, 10.0f, 50, 59) == 9);
    CHECK(skies_ngp_exp(2, 10.0f, 59, 59) == 2);
    CHECK(skies_ngp_exp(80, 2.0f, 0, 59) == 80);
    CHECK(skies_ngp_exp(0, 2.0f, 0, 59) == 0);

    printf("new_game_plus_tests: %s\n", failures == 0 ? "ok" : "FAILED");
    return failures != 0;
}
