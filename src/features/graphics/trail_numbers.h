#ifndef SKIES_TRAIL_NUMBERS_H
#define SKIES_TRAIL_NUMBERS_H

/* The numbers a weapon trail's pieces go by between ticks under --fps (battle_trail_ribbon_task,
 * src/game/battle/overlays_trails.c; the development notes), apart from it so that they can be tested
 * without the game (tests/host/draw_names_tests.c). */

enum {
    TRAIL_SAMPLES = 20,
    TRAIL_NUMBERS = 0x4000,
    TRAIL_FIRST_NUMBER = 32,      /* above the two pieces that stay at the blade, 20 and 21 */
    TRAIL_PART_SLIDES = 0x40000000 /* AURORA_REPLAY_PART_SLIDES (aurora/gfx.h) */
};

/*
 * trail_piece_number (port; --fps).
 * Game: none. The ribbon is a curve through the last places of the blade (`count` of them), drawn as 20 samples; each
 *   time the places move on by one (every `period` ticks until `end`), what was drawn at a sample lies 20 / (count - 1)
 *   samples further along.
 * In: the trail's tick, end, period and count, and the segment (0 at the blade).
 * Out: a number the segment keeps as it goes along the ribbon, so that a picture between two ticks blends it with
 *   itself: by its place it was blended with what lay two segments nearer the blade, and a fast swing's ribbon folded
 *   flat (session 37, tick 9005). The numbers rise by one a segment along the ribbon, which is how the new ones are
 *   told and sorted. They start from the middle and go down as the trail moves on: from 0 they wrapped at its first
 *   move, between the new segments and the old, and the new ones did not grow out of the ribbon. They wrap after
 *   4,096 moves of two segments; a swing has some tens.
 * Side effects: none.
 */
static inline unsigned int trail_piece_number(int tick, int end, int period, int count, int segment) {
    const int last = tick < end ? tick : end - 1;
    const int moves = period > 0 && last > 0 ? last / period : 0;
    const int places = count - 1;
    const int step = places > 0 ? (2 * TRAIL_SAMPLES + places) / (2 * places) : 0;
    return TRAIL_PART_SLIDES |
           (TRAIL_FIRST_NUMBER + ((unsigned int)(TRAIL_NUMBERS / 2 + segment - moves * step) & (TRAIL_NUMBERS - 1)));
}

#endif
