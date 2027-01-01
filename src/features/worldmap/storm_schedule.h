/*
 * When the storms of `--weather=drift` come and how hard each rains (docs/weather.md, "How often, and how hard").
 *
 * All of it follows from the port's clock, in seconds, and nothing is drawn at random: a recording played again, or the same
 * tick in two builds, has the same weather. tests/host/storm_schedule_tests.c has the shares.
 */
#ifndef SKIES_STORM_SCHEDULE_H
#define SKIES_STORM_SCHEDULE_H

#include <math.h>

/* A number from 0 to 1 that depends only on its arguments. */
static inline float chance(unsigned a, unsigned b, unsigned c) {
    unsigned h = (a * 0x9E3779B1u) ^ (b * 0x85EBCA77u) ^ (c * 0xC2B2AE3Du);
    h = (h ^ (h >> 15)) * 0x2C1B3C6Du;
    h = (h ^ (h >> 12)) * 0x297A2D39u;
    h ^= h >> 15;
    return (float)(h & 0xFFFFFFu) / 16777216.0f;
}

static inline float smoothly(float low, float high, float v) {
    float u = (v - low) / (high - low);
    u = u < 0.0f ? 0.0f : u > 1.0f ? 1.0f : u;
    return u * u * (3.0f - 2.0f * u);
}

/* --storms: how many times as long it is from one storm to the next as with `often`. */
#define STORMS_OFTEN 1
#define STORMS_SOMETIMES 2
#define STORMS_RARELY 4

#define SHOWER_SECONDS 540.0 /* on foot, a shower and the dry sky after it, with `often` */
#define STORM_SECONDS 900.0  /* on the world map, how long a storm stays as it is */
#define STORM_TURNS 120.0f   /* and how long it takes to come, to go or to change */

/* How hard the `turn`th shower (or storm) of `of` rains, 0 to 1: under half are light, a third are steady rain and a fifth are
 * downpours. */
static inline float shower_force(long turn, unsigned of) {
    const float roll = chance((unsigned)turn, of, 21u), within = chance((unsigned)turn, of, 22u);
    return roll < 0.45f ? 0.12f * within : roll < 0.8f ? 0.25f + 0.1f * within : 1.0f;
}

/* The storm over one on foot, 0 to 1. A shower lasts as long however rarely they come. A light one stays under a grey sky, and
 * only a downpour goes past 0.8, where the lightning begins. */
static inline float shower_on_foot(double now, int apart) {
    const double cycle = SHOWER_SECONDS * apart, since = now + 0.25 * cycle;
    const long turn = (long)floor(since / cycle);
    const double from_middle = since - (turn + 0.5) * cycle;
    if (fabs(from_middle) >= 0.5 * SHOWER_SECONDS) {
        return 0.0f;
    }
    return (0.52f + 0.48f * shower_force(turn, 9u)) *
           smoothly(0.15f, 0.75f, 0.5f + 0.5f * (float)cos(from_middle * 2.0 * 3.14159265358979323846 / SHOWER_SECONDS));
}

/* How much there is of the `which`th of `count` storms adrift, 0 to 1, and in *force how hard it rains (as shower_force). They
 * take turns, so that with `sometimes` half of them are there at a time. */
static inline float storm_adrift(double now, int apart, unsigned which, unsigned count, float *force) {
    const double cycle = STORM_SECONDS * apart, since = now + cycle * which / count;
    const long turn = (long)floor(since / cycle);
    const float into = (float)(since - turn * cycle);
    *force = shower_force(turn, which);
    if (apart <= 1) { /* always there: it only changes */
        const float before = shower_force(turn - 1, which);
        *force = before + (*force - before) * smoothly(0.0f, STORM_TURNS, into);
        return 1.0f;
    }
    return smoothly(0.0f, STORM_TURNS, into) * (1.0f - smoothly((float)STORM_SECONDS - STORM_TURNS, (float)STORM_SECONDS, into));
}

#endif
