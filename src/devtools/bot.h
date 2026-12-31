/*
 * What the regression bot's parts share (docs/bot.md): the sensing (sense.c), the explorer's
 * questions to the game's collision (navigate.c) and its picks (explore.c), the battle
 * driver (battle_watch.c, battle_driver.c), the ship battle driver (ship_watch.c,
 * ship_driver.c) the save menu's (save_driver.c), the shop's (shop_driver.c) and the field menu's (heal_driver.c), which the pilot (pilot.c) carries out.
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
int skies_nav_plan_level(float tx, float ty, float tz, float radius, float spacing, float *points, int max_points);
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
int skies_battle_watch_dealt(int slot, int kind, int id, int *round); /* what a member's move last took, -1 unknown */
int skies_battle_watch_best(int slot, int kind, int id); /* and the most it has taken in this battle */
int skies_battle_watch_mean(int slot, int kind, int id); /* and on average, -1 before the second time */
int skies_battle_watch_worst_hit(int slot, int limit); /* the most HP one action took from a member, up to `limit` */
int skies_battle_watch_calls_help(void);       /* whether an enemy came after another had fallen */
int skies_battle_watch_worst_round(int slot);   /* the most all of them took from a member in one round */
int skies_battle_watch_heavy_in(int round, int member); /* the heavy hit a member has to expect in a round, 0 none */
int skies_battle_watch_looming(int member, int round); /* and the most one over several of them took, that may come in any */
int skies_battle_watch_tells(void);             /* whether the enemies have a heavy hit over several that they announce */
int skies_battle_watch_announced(int member);   /* what those announced for this round would take from a member, 0 none */
int skies_battle_watch_warn(int event, int character, int first, int gap, int percent); /* one learned in an earlier try */
int skies_battle_watch_warn_storm(int event, int character, int percent, int first, int again); /* and one over several, in any round */
int skies_battle_watch_warn_tell(int event, int id, int percent); /* and that this move announces one */
int skies_battle_watch_warn_calls(int event);   /* and that the boss of an event battle calls for help */
int skies_battle_watch_enemies_hp(void);        /* of all of them together */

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

/* --- ship_watch.c: what happens in a ship battle (the trace's ship lines) --- */

enum { SKIES_SHIP_WON = 1, SKIES_SHIP_RAN = 2, SKIES_SHIP_LOST = 3, SKIES_SHIP_ENDED = 4, SKIES_SHIP_LEFT = 5 };

void skies_ship_watch_frame(void);
int skies_ship_watch_running(void);
unsigned int skies_ship_watch_fights(void);     /* ship battles set up */
int skies_ship_watch_outcome(void);             /* the last one's SKIES_SHIP_*; 0 while it runs */
unsigned int skies_ship_watch_progress(void);
unsigned int skies_ship_watch_played(int kind, int id);

/* --- ship_driver.c: the crew's commands by name --- */

int skies_ship_driver_policy(const char *name); /* 0 for no such policy */
int skies_ship_driver_warn(int route, int percent, int below); /* a `broadside` line; 0 when it cannot be kept */
void skies_ship_driver_begin(int policy);
void skies_ship_driver_report(void);
unsigned short skies_ship_driver_buttons(unsigned int frame, const char **why);

/* --- save_driver.c: the save menu --- */

int skies_save_driver_open(void);               /* the save menu is up */
unsigned int skies_save_driver_saves(void);     /* saves written */
unsigned short skies_save_driver_buttons(unsigned int frame, int file, const char **why);

/* --- heal_driver.c: healing and dressing the party from the field menu --- */

typedef struct {
    int percent; /* heal whoever is under it; 0 for nobody */
    int mp;      /* and give MP items to whoever has less than this percent of theirs */
    int gear;    /* 1: put on the better gear in the bag */
    int feed;    /* 1: feed the Moonberries that buy a stronger S-move */
    int ship;    /* repair the ship when it is under this percent of its HP; 0 never */
    int part;    /* the part to fit in the ship, 0 for none, and its place, from 0 */
    int place;
} SkiesMenuWork;

int skies_heal_driver_open(void);               /* the field menu is up */
int skies_heal_driver_wants(SkiesMenuWork work); /* there is some to do, and the menu can open */
int skies_heal_driver_waits(SkiesMenuWork work); /* there is some, and only the menu cannot open now */
unsigned short skies_heal_driver_buttons(unsigned int frame, SkiesMenuWork work, const char **why);

/* --- shop_driver.c: buying from a merchant, and selling --- */

typedef struct {
    int item;
    int until; /* how many the bag should hold afterwards */
    int sell;
    int place; /* buy: the ship's place it is fitted in, from 1; 0 leaves it in the bag */
} SkiesShopLine;

int skies_shop_driver_open(void);               /* an item, weapon or ship shop is up */
unsigned short skies_shop_driver_buttons(unsigned int frame, const SkiesShopLine *line, int *done, const char **why); /* NULL leaves */

#endif
