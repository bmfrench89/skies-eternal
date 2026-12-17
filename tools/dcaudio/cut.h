/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Where a render ends, and where a song that never ends loops (cut.c, README.md "What it
 * writes").
 */
#pragma once

#include "render.h"

typedef struct {
    long frames;     /* the file's length */
    long end_frames; /* where the music ends: the game's restart point */
    int loops;       /* repeats by itself, from loop_start */
    long loop_start;
    int held;        /* parked on a long rest instead of ending */
    int loop_found;  /* for a song that loops: whether its loop was found */
} DcCut;

/* Cuts one render and describes it for the manifest. With driver_loop, a looping song whose
 * loop the envelope can't find takes its length from the driver's pass count (--tempo). */
DcCut dc_cut(const DcRender *render, int driver_loop);
