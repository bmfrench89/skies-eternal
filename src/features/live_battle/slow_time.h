/*
 * Slow time (slow_time.c): the kinds of tick, shared with src/host/vi.c and live_battle.c.
 */

#ifndef SKIES_SLOW_TIME_H
#define SKIES_SLOW_TIME_H

enum {
    SLOW_NONE, /* full speed */
    SLOW_STEP, /* the fight steps, its draws kept */
    SLOW_REST  /* the fight sits the tick out, the last step shown further on */
};

int skies_slow_time_kind(void);
/* The ticks the fight has sat out so far: the port's frame count less this is the fight's own. */
unsigned int skies_slow_time_rested(void);
int skies_slow_time_frame_opens(int photo);
int skies_slow_time_restart(void); /* after a save state is loaded */
float skies_slow_time_picture(void);
void skies_slow_time_step_shown(int shown);

/* live_battle.c: the speed the fight should run at, 0 to 1; below 0 with no live battle. */
float skies_live_battle_speed(void);

#endif
