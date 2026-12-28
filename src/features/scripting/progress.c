/*
 * How far the first start's conversion of the disc's scripts has come (enemy_hook.c's
 * extract_default), for a screen that says so: it takes 4 to 21 seconds on the main
 * thread, and the window stood blank and frozen through them. The launcher draws the
 * screen (skies_launcher_progress, docs/launcher.md); main.c hands it over when the
 * launcher ran, so an unattended run draws nothing here.
 *
 * The conversion walks the disc six times: the enemies', the field's and the effects'
 * scripts are written, then all three are read back and checked. Each walk has the share
 * of the bar that it had of the time on Endymion's Mac (4.9 s, 2026-12-23).
 */

#include "platform.h"
#include "scripting.h"

#define MODULE "skies::scripts"

enum { WALKS = 6 };
static const float walk_ends[WALKS + 1] = {0.0f, 0.04f, 0.47f, 0.61f, 0.63f, 0.92f, 1.0f};

static int (*screen)(float done);
static int walks_begun; /* 0: no conversion is showing */
static int left;

void skies_scripts_show_progress(int (*draw)(float done)) { screen = draw; }

int skies_scripts_left(void) { return left; }

static int show(float done) {
    if (!left && !screen(done)) {
        skies_log(SKIES_LOG_INFO, MODULE, "the window was closed: the disc's scripts wait for the next start");
        left = 1;
    }
    return !left;
}

void skies_progress_begin(void) {
    if (screen != NULL) {
        walks_begun = 1;
        show(0.0f);
    }
}

void skies_progress_end(void) { walks_begun = 0; }

void skies_progress_next_walk(void) {
    if (walks_begun != 0 && walks_begun < WALKS) {
        walks_begun++;
    }
}

int skies_progress(unsigned int entry, unsigned int entries) {
    float walk, begin;
    if (walks_begun == 0) {
        return 1;
    }
    walk = entries != 0 ? (float)entry / (float)entries : 0.0f;
    begin = walk_ends[walks_begun - 1];
    return show(begin + (walk_ends[walks_begun] - begin) * (walk < 1.0f ? walk : 1.0f));
}
