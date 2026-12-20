/*
 * GrowthTables: what growth_tables points at.
 * Points at the growth tables in growth_file, in host order
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto growth_tables itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_GROWTH_TABLES_H
#define SKIES_GROWTH_TABLES_H

typedef struct GrowthTables {
    int exp[6][99];
    short skill_exp[6][6][6];
    /* (member, Moonberries) a magic id; the disc's file covers ids 0 to 61, and the growth
     * file's copy holds two more pairs after them (ids 62 and 63, member -1 unless a mod
     * gives one: growth_tables_load; docs/new-moves.md part 2). */
    signed char pairs[64][2];
} GrowthTables;

_Static_assert(__builtin_offsetof(GrowthTables, exp) == 0x0, "growth_tables +0x0");
_Static_assert(__builtin_offsetof(GrowthTables, skill_exp) == 0x948, "growth_tables +0x948");
_Static_assert(__builtin_offsetof(GrowthTables, pairs) == 0xAF8, "growth_tables +0xAF8");

#endif
