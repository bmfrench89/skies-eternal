/*
 * What the regression bot's parts share (docs/bot.md): the sensing (sense.c), the explorer's
 * questions to the game's collision (navigate.c) and its picks (explore.c), and the battle
 * driver (battle_watch.c, battle_driver.c), which the pilot (pilot.c) carries out.
 */

#ifndef SKIES_DEVTOOLS_BOT_H
#define SKIES_DEVTOOLS_BOT_H

/* --- sense.c --- */

int skies_sense_route_number(void);
int skies_sense_route_word(void);
int skies_sense_route_letter(void);
int skies_sense_player_xz(float *x, float *z);
float skies_sense_player_y(void);
int skies_sense_action_class(void);
int skies_sense_window_state(void);
int skies_sense_window_waits(void);
int skies_sense_free_control(void);

/* --- navigate.c: where the game would let the player start something --- */

enum {
    SKIES_NAV_TALK, /* a volume keyed 3000 to 4999: started with A */
    SKIES_NAV_EXIT, /* a volume keyed 6000 to 6999: started by touching it */
    SKIES_NAV_CLIMB /* a ladder's, rope's or monkey bars' end: got on with A */
};

#define SKIES_NAV_SHUNS 8

typedef struct {
    int kind;
    unsigned int key; /* the volume's key (+0x08), an entry's number for talk and exit */
    int type;         /* climb: the volume's type (+0x12) */
    float at[3];      /* the volume's position; for a climb, also which volume it is */
    int live;         /* a volume with the key is on the map now */
    int shunned;      /* walks that failed, the last of them to the places in `shun`: skies_nav_reach
                       * takes any other place first, and after two failures none near those */
    float shun[SKIES_NAV_SHUNS][2];
    /* skies_nav_reach's answer */
    int reachable;    /* somewhere the player can walk to, the game's own test starts it */
    int crowded;      /* from every such place, A would start a nearer volume instead */
    float stand[2];   /* the best such place (x, z) */
    float stand_y;    /* its floor: another level can lie under it */
    float nearest;    /* how near the walkable floor comes to the volume */
} SkiesNavSpot;

int skies_nav_locate(SkiesNavSpot *spot);
int skies_nav_climbs(SkiesNavSpot *out, int max);
int skies_nav_reach(SkiesNavSpot *spots, int count, float spacing);
int skies_nav_touch(const SkiesNavSpot *spot, int as_faced);
int skies_nav_far_end(const SkiesNavSpot *spot, float out[3]);
int skies_nav_plan(float tx, float tz, float radius, float spacing, float *points, int max_points);
int skies_nav_plan_past_exits(unsigned int key, float tx, float ty, float tz, float radius, float spacing, float *points,
                              int max_points);

/* --- explore.c --- */

void skies_explore_begin(unsigned int frame);
void skies_explore_frame(unsigned int frame);
int skies_explore_next(unsigned int frame, SkiesNavSpot *spot);
void skies_explore_result(unsigned int frame, const char *result, const char *why);
void skies_explore_diverted(unsigned int frame, unsigned int other);
unsigned int skies_explore_place(void);
int skies_explore_carried(void);
int skies_explore_answer(int count);
void skies_explore_end(unsigned int frame, const char *why);

/* --- battle_watch.c: what happens in a battle (the trace's battle lines) --- */

void skies_battle_watch_frame(void);
unsigned int skies_battle_watch_fights(void);   /* battles begun */
int skies_battle_watch_result(void);            /* the last one's phase 7 won, 8 lost, 9 ran; 0 while it runs */
unsigned int skies_battle_watch_progress(void);
unsigned int skies_battle_watch_acted(int kind, int id);
int skies_battle_watch_unseen(void);

/* --- battle_driver.c: the party's commands by name --- */

int skies_driver_policy(const char *name);      /* 0 for no such policy */
void skies_driver_begin(int policy);
int skies_driver_active(void);
int skies_driver_order(int slot, const char *kind, int id, int target);
int skies_driver_orders_left(void);
int skies_driver_moves_left(void);
unsigned int skies_driver_misses(void);
void skies_driver_report(void);
unsigned short skies_driver_buttons(unsigned int frame, const char **why);

#endif
