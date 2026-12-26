/*
 * Tests of the fade of a mod's battle stage (src/game/include/corner_fade.h), whose corners have
 * colours of their own. tools/checks.sh builds and runs them under the units-only preset:
 *
 *     cmake --build --preset units-only --target corner_fade_tests
 *     build/units-only/corner_fade_tests
 */

#include "corner_fade.h"

#include <stdio.h>

static int failures;

#define CHECK(condition, what)                                                                                         \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            printf("%s:%d: %s\n", __FILE__, __LINE__, what);                                                           \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

/* What a fade by `offset` leaves of a colour, in corners of `words` words; and whether it touched
 * nothing but the colours of the two corners it was given. */
static unsigned int left_of(unsigned int colour, unsigned int words, float offset) {
    unsigned int corners[3 * 7], k;

    for (k = 0; k < 3 * 7; k++) {
        corners[k] = 0x3F800000u + k;
    }
    corners[words - 1] = corners[2 * words - 1] = corners[3 * words - 1] = colour;
    corner_fade(corners, 2, words, offset);
    for (k = 0; k < 3 * words; k++) {
        if (k % words != words - 1) {
            CHECK(corners[k] == 0x3F800000u + k, "a place or a normal is as it was");
        }
    }
    CHECK(corners[words - 1] == corners[2 * words - 1], "both corners fade alike");
    CHECK(corners[3 * words - 1] == colour, "the next corner is not touched");
    return corners[words - 1];
}

int main(void) {
    static const unsigned int kinds[] = {4, 7}; /* a place and a colour (0x23), and with a normal (0x2A) */
    float last;
    unsigned int k, was;

    for (k = 0; k < 2; k++) {
        unsigned int words = kinds[k];

        CHECK(left_of(0x112233FFu, words, 0.0f) == 0x112233FFu, "whole without a fade");
        CHECK(left_of(0x112233FFu, words, 255.0f) == 0x112233FFu, "the game's own starting value changes nothing");
        CHECK(left_of(0x112233FFu, words, 0.5f) == 0x112233FFu, "nor does anything above 0");
        CHECK(left_of(0x112233FFu, words, -0.5f) == 0x1122337Fu, "half way, half of the alpha and all of the colour");
        CHECK(left_of(0xFFFFFF80u, words, -0.5f) == 0xFFFFFF40u, "what is see-through fades by its share");
        CHECK(left_of(0x112233FFu, words, -1.0f) == 0x11223300u, "gone at -1");
        CHECK(left_of(0x112233FFu, words, -3.0f) == 0x11223300u, "and beyond it");
        for (was = 256, last = 0.0f; last > -1.0f; last -= 0.05f) {
            unsigned int now = left_of(0x112233FFu, words, last) & 0xFF;
            CHECK(now < was, "every step leaves less");
            was = now;
        }
    }
    if (failures) {
        printf("%d checks failed\n", failures);
        return 1;
    }
    printf("corner fade: all checks passed\n");
    return 0;
}
