/*
 * Tests of the names --fps gives what it blends between ticks (src/features/graphics/draw_names.h),
 * and of the numbers a weapon trail's pieces have (trail_numbers.h).
 * tools/checks.sh builds and runs them under the units-only preset:
 *
 *     cmake --build --preset units-only --target draw_names_tests
 *     build/units-only/draw_names_tests
 */

#include "draw_names.h"
#include "trail_numbers.h"

#include <stdio.h>

static int failures;

#define CHECK(condition, what)                                                                                         \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            printf("%s:%d: %s\n", __FILE__, __LINE__, what);                                                           \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

static DrawLives lives;
static char tasks[DRAW_LIVES * 5][16];

/* A ribbon of 19 segments through ten places that move on by one a tick: two segments a move. */
static void trail_numbers(void) {
    enum { SEGMENTS = 19, STEP = 2 };
    for (int tick = 0; tick < 60; tick++) {
        for (int k = 0; k < SEGMENTS; k++) {
            const unsigned int now = trail_piece_number(tick, 1000, 1, 10, k);
            CHECK((now & TRAIL_PART_SLIDES) != 0 && (now & ~TRAIL_PART_SLIDES) >= TRAIL_FIRST_NUMBER, "a trail's number");
            /* The replay sorts them, and the scene looks for the new one just below the old (pair_items). */
            CHECK(k == 0 || now == trail_piece_number(tick, 1000, 1, 10, k - 1) + 1, "they rise by one along the ribbon");
            CHECK(tick == 0 || k < STEP || now == trail_piece_number(tick - 1, 1000, 1, 10, k - STEP),
                  "a segment keeps its number as the ribbon moves on, at the first move too");
        }
    }
    CHECK(trail_piece_number(9, 5, 1, 10, 0) == trail_piece_number(4, 5, 1, 10, 0), "none move once the swing ended");
    CHECK(trail_piece_number(3, 1000, 4, 10, 0) == trail_piece_number(0, 1000, 4, 10, 0), "nor between two moves");
    CHECK(trail_piece_number(5, 1000, 0, 1, 3) == trail_piece_number(0, 1000, 0, 1, 3), "a trail of one place stands");
}

int main(void) {
    const void *a = tasks[0];
    const void *b = tasks[1];
    uint64_t first;
    uint64_t again;

    trail_numbers();
    first = draw_name(&lives, a, b);
    CHECK(first != 0, "a name is never 0");
    CHECK(first == draw_name(&lives, a, b), "a task born before names began keeps one name");

    draw_lives_begin(&lives, a);
    first = draw_name(&lives, a, b);
    draw_lives_begin(&lives, b);
    CHECK(first == draw_name(&lives, a, b), "another's birth leaves a name");
    CHECK(first != draw_name(&lives, b, b), "two tasks have two names");
    CHECK(first != draw_name(&lives, a, a), "two models of a task have two names");

    /* Freed and given to another, or a finished child started again in place (state 6). */
    draw_lives_begin(&lives, a);
    again = draw_name(&lives, a, b);
    CHECK(first != again, "a new life in an old place has a new name");
    draw_lives_begin(&lives, a);
    CHECK(draw_name(&lives, a, b) != first && draw_name(&lives, a, b) != again, "and so has the next");

    /* More tasks than the table holds at first: it grows, and what lives keeps its name through it. */
    again = draw_name(&lives, a, b);
    for (int i = 2; i < DRAW_LIVES * 5; i++) {
        draw_lives_begin(&lives, tasks[i]);
        if (draw_name(&lives, a, b) != again) {
            CHECK(0, "a name holds while others are born");
            break;
        }
    }
    CHECK(lives.used <= lives.size / 2, "the table never fills");
    draw_lives_begin(&lives, a);
    CHECK(draw_name(&lives, a, b) != again && draw_name(&lives, a, b) != first, "no life's number comes back");

    if (failures == 0) {
        printf("draw names: all passed\n");
    }
    return failures != 0;
}
