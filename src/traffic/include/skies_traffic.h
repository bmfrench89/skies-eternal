/*
 * Ship traffic: where the ships that sail between ports are (src/traffic, Rust;
 * the development notes). It knows lanes and a clock, not the game or how a ship is
 * drawn. Where every ship is follows from the clock alone, so there is nothing to save but
 * the clock, and a ship out of sight costs nothing to keep.
 */
#ifndef SKIES_TRAFFIC_H
#define SKIES_TRAFFIC_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Whose ship it is. The lane file names them in this order. */
enum {
    SKIES_TRAFFIC_TRADER, /* the Mid Ocean's merchants */
    SKIES_TRAFFIC_VALUAN,
    SKIES_TRAFFIC_NASR,
    SKIES_TRAFFIC_NASR_GUARD,
    SKIES_TRAFFIC_IXATAKA,
    SKIES_TRAFFIC_YAFUTOMA,
    SKIES_TRAFFIC_KINDS
};

typedef struct SkiesTrafficShip {
    uint32_t part;   /* 1 to 65535, the ship's own while it is in sight (skies_frame_rate_part) */
    uint32_t kind;   /* SKIES_TRAFFIC_* */
    uint32_t vessel; /* the ship's own number, always the same: to choose between a kind's looks */
    float x, y, z;   /* the copy of it nearest the centre asked about: the world wraps */
    int32_t pitch;   /* 65536 to a turn, as the game's ships keep theirs; climbing is negative */
    int32_t heading;
    int32_t bank;
    float presence;  /* 0 to 1: it comes and goes at a port's edge */
} SkiesTrafficShip;

/* Reads the lanes: `text` of `length` bytes, or the built-in ones for NULL. `density` scales
 * the ships on each lane (1 is as the file says). Returns the number of ships, or -1 with why
 * in `error`, keeping the lanes it had. */
int32_t skies_traffic_load(const char *text, uint32_t length, float density, char *error, uint32_t error_size);

/* The ships within `range` of `centre` (x and z, the short way round the world) at `ticks` of
 * the traffic's clock, nearest first, at most `max`. `hidden` says how far an event flag that a
 * lane names has its ships gone, from 0 (not at all, as for NULL) to 1. Returns how many. */
uint32_t skies_traffic_near(double ticks, float (*hidden)(uint32_t flag), const float *centre, float range,
                            SkiesTrafficShip *ships, uint32_t max);

#ifdef __cplusplus
}
#endif

#endif
