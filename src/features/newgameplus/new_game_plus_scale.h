/*
 * New Game+'s numbers (docs/new-game-plus.md): how strong the enemies of a place are in the
 * game as it was made, and how strong they are for the party that walks in. Nothing here
 * reads the game, so tests/host/new_game_plus_tests.c can check it alone.
 */
#ifndef SKIES_NEW_GAME_PLUS_SCALE_H
#define SKIES_NEW_GAME_PLUS_SCALE_H

#include <math.h>
#include <stdint.h>

typedef struct {
    float at;
    float value;
} SkiesNgpPoint;

/* The value at `at` on straight lines between points in rising order; the ends hold. */
static inline float skies_ngp_line(const SkiesNgpPoint *points, int count, float at) {
    int i;

    if (at <= points[0].at) {
        return points[0].value;
    }
    for (i = 1; i < count; i++) {
        if (at <= points[i].at) {
            const float part = (at - points[i - 1].at) / (points[i].at - points[i - 1].at);

            return points[i - 1].value + part * (points[i].value - points[i - 1].value);
        }
    }
    return points[count - 1].value;
}

/* The level a party has at a point of the story when it is played for the first time, by the
 * highest story flag set (below 0x240). Read from 67 saves of one playthrough. */
#define SKIES_NGP_STORY_FLAGS 0x240

static inline float skies_ngp_story_level(int flag) {
    static const SkiesNgpPoint points[] = {
        {0x000, 1.0f},  {0x007, 3.0f},  {0x019, 5.0f},  {0x037, 6.0f},  {0x067, 7.0f},  {0x09C, 13.0f}, {0x0A2, 14.0f},
        {0x0E1, 15.0f}, {0x0E4, 17.0f}, {0x104, 18.0f}, {0x154, 20.5f}, {0x17A, 23.0f}, {0x17C, 25.0f}, {0x19D, 26.5f},
        {0x19E, 27.5f}, {0x1D9, 29.0f}, {0x20D, 30.5f}, {0x22B, 31.0f}, {0x231, 32.0f}, {0x236, 33.0f}};

    return skies_ngp_line(points, (int)(sizeof(points) / sizeof(points[0])), (float)flag);
}

/* The level the enemies should have: the party's, a little behind it early in the story, and two
 * more for every time the game was finished. Never below what the place has anyway. */
static inline float skies_ngp_target_level(float story, float party, int cycle) {
    const float level = party + (story - 33.0f) * 0.05f + 2.0f * (float)cycle;
    const float capped = level > 120.0f ? 120.0f : level;

    return capped > story ? capped : story;
}

/* How far a party has come at a level, as a multiple of what it was at level 1. The enemies
 * grow by the party's own growth, so a fight stays the fight it was. Measured on 80 saves of the
 * whole story, Vyse and Aika with the gear they wore. Past 33 a party gains far less a level
 * (its weapons are the game's last): 0.07 a level, for both. */
#define SKIES_NGP_LAST_LEVEL 33.0f

static inline float skies_ngp_past_last(float level) {
    return level > SKIES_NGP_LAST_LEVEL ? (level - SKIES_NGP_LAST_LEVEL) * 0.07f : 0.0f;
}

/* Attack and the defenses: slow at first, then as the shops sell better gear. */
static inline float skies_ngp_strength(float level) {
    static const SkiesNgpPoint points[] = {{1.0f, 1.0f},  {6.0f, 1.5f},  {8.0f, 2.3f},
                                           {20.0f, 4.3f}, {24.0f, 6.1f}, {33.0f, 7.1f}};

    return skies_ngp_line(points, (int)(sizeof(points) / sizeof(points[0])), level) + skies_ngp_past_last(level);
}

/* Will and quick, which gear hardly touches: one straight line, 7.3 times by level 33. */
static inline float skies_ngp_wits(float level) {
    const float within = level < 1.0f ? 1.0f : level > SKIES_NGP_LAST_LEVEL ? SKIES_NGP_LAST_LEVEL : level;

    return (within + 4.1f) / 5.1f + skies_ngp_past_last(level);
}

static inline float skies_ngp_stat_ratio(float story, float target) {
    return skies_ngp_strength(target) / skies_ngp_strength(story);
}

static inline float skies_ngp_wits_ratio(float story, float target) {
    return skies_ngp_wits(target) / skies_ngp_wits(story);
}

/* The party's blows grow as its attack does; HP a little more, so a fight lasts longer. */
static inline float skies_ngp_hp_ratio(float story, float target) {
    return powf(skies_ngp_stat_ratio(story, target), 1.3f);
}

/* A number of an enemy's times a ratio, never lower than it was and never above `most` (a
 * number already above it stays). Zero and negative numbers mean something: they stay. */
static inline int32_t skies_ngp_scaled(int32_t value, float ratio, int32_t most) {
    double scaled;

    if (value <= 0 || value >= most || ratio <= 1.0f) {
        return value;
    }
    scaled = (double)value * (double)ratio + 0.5;
    return scaled >= (double)most ? most : (int32_t)scaled;
}

/* How much more experience a level takes at `target` than at `story`, from one character's 99
 * totals in the growth table. */
static inline float skies_ngp_exp_ratio(const int32_t *totals, float story, float target) {
    int from = (int)story;
    int to = (int)target;
    int32_t before;
    int32_t after;

    from = from < 1 ? 1 : from > 98 ? 98 : from;
    to = to < 1 ? 1 : to > 98 ? 98 : to;
    before = totals[from] - totals[from - 1];
    after = totals[to] - totals[to - 1];
    return before > 0 && after > before ? (float)after / (float)before : 1.0f;
}

/* The most one battle gives: a tenth of the level after `level`. The first battles of a plain
 * game are worth most of a level each, which would be ten thousand points here. */
static inline int32_t skies_ngp_exp_most(const int32_t *totals, float level) {
    int at = (int)level;

    at = at < 1 ? 1 : at > 98 ? 98 : at;
    return (totals[at] - totals[at - 1]) / 10;
}

/* An enemy's experience in a New Game+, when the battle has given `so_far`: `exp` times the
 * ratio, within the battle's most, and never less than the enemy gives anyway. */
static inline int32_t skies_ngp_exp(int32_t exp, float ratio, int32_t so_far, int32_t most) {
    const int32_t left = most > so_far ? most - so_far : 0;
    const int32_t scaled = skies_ngp_scaled(exp, ratio, 9999999);

    return scaled <= left ? scaled : left > exp ? left : exp;
}

#endif
