/*
 * --route <file>: the pilot. Plays a route of goals (docs/routes.md) by reading the
 * game's state every frame, so a run is not tied to the frames a session was played at:
 * dialogue, scenes, loads and battles are reflexes the pilot handles by itself, and the
 * route holds only what the player decided (where to walk, what to talk to, which exit
 * to take, which answer to give). tools/routes/extract.py writes a route from a
 * recorded session.
 *
 * Three layers, each frame (skies_pilot_pad, from the pad read):
 *
 *   sensing    the main mode, the no-control flag, the scheduler's limit, the dialog
 *              window's state, the battle phase, the player's position and action
 *              state, and the script entries the player started (events.c)
 *   reflexes   a battle: the battle driver's presses once a `battles` line gave it one,
 *              else A every 20 frames (the party attacks; run with --easy-battles),
 *              and a game over (phase 8) fails the run; a choice: the route's next
 *              `choose`; a page waiting for the confirm button, or the game waiting for
 *              it outside the dialog (the discovery card): A; after a battle, until
 *              control comes back: A every 20 frames (the results); a ship battle: its
 *              driver's presses (ship_driver.c), and the party's ship sunk fails the run;
 *              the save menu: its driver's (save_driver.c), to the next `save` line's
 *              file, or out of it with no such line; the field menu, which only the healing
 *              driver opens (heal_driver.c): its presses; a shop, when a `buy` or
 *              `sell` line is next: its driver's (shop_driver.c); anything else
 *              without free control (a scene, a fade, a load): nothing
 *   goals      the route's lines, one at a time, only while the player has free control
 *
 * The goals (one a line, '#' starts a comment):
 *
 *   pad FILE              the session's --record-pad file, for clip
 *   clip A B              play the pad file's frames A to B from now, reflexes off
 *   map N L               wait until the route is number N with letter L (- for none);
 *                         after a sail, a ship come to rest flies on (map_fly_on)
 *   walk X Z [R [Y]]      walk within R (default 8) of X, Z; with Y, on the floor at that
 *                         height, for a map with floors above each other: a point under or
 *                         over it does not count, and the planned way goes to that floor
 *   interact ID X Z H     walk to X, Z, face heading H, press A while walking in; done
 *                         when the player starts entry ID
 *   exit ID X Z H         walk to X, Z, then on the way H faces, until entry ID starts, the
 *                         map changes or the player warps inside it (flown when the player
 *                         is the ship)
 *   reach X Z H [FRAMES]  walk to X, Z, then on the way H faces, until the game takes
 *                         control (a trigger with no entry); if nothing happens in 60
 *                         frames there, done anyway. With FRAMES it goes on pushing at the
 *                         edge that long, for a moving platform that comes round again
 *   climb SX SY H         face H and press A while walking in, unless already climbing;
 *                         then hold the stick at SX, SY until the player is back on the
 *                         ground
 *   choose N              the answer (0 the first) to the next choice; the choice
 *                         reflex takes it, so it never waits
 *   sail X Z [Y]          fly the ship to X, Z (radius 40), at altitude Y
 *   land ID X Z Y H       fly to X, Z at altitude Y, turn to heading H and press A until
 *                         entry ID starts or the map changes
 *   stop [shipbattle]     the route is done (with shipbattle, once a ship battle starts:
 *                         the route word 500 or more); the run ends with status 0
 *   explore FRAMES [FROM] the explorer (explore.c, docs/bot.md): for FRAMES frames, or until
 *                         the map has nothing left, take targets from the map's own data,
 *                         go to each and start it (explore_target); one that fails is
 *                         given up (logged in --explore-log), not the run. Choices
 *                         get each option once; a menu with no window gets B. Until frame
 *                         FROM and the field on a map other than the title, the pad is
 *                         --press's (a load route)
 *   from FRAME            until frame FRAME and the field on a map other than the title, the
 *                         pad is --press's (a load route)
 *   battles POLICY        from here on the battle driver (battle_driver.c) gives the party's
 *                         commands: win, cover, endure, queue or care
 *   heavy EVENT ENEMY FIRST GAP PERCENT   what a lost try taught `battles care`: in event battle EVENT
 *                         that kind of enemy hits for PERCENT of full HP in round FIRST, and every GAP after (0: no more)
 *   storm EVENT ENEMY PERCENT [FIRST AGAIN]   and that it has one that hits several members at once, which may come
 *                         in any round but those between FIRST and AGAIN
 *   tell EVENT MOVE PERCENT   and that an enemy's own move MOVE, which strikes nobody, announces a hit over
 *                         several members that takes PERCENT of full HP in its next turn
 *   calls EVENT           and that the boss of event battle EVENT calls for help: it is the target from the start
 *   order SLOT KIND [ID [TARGET]]   a turn for a member under `battles queue`: focus, magic,
 *                         smove, attack, guard, item or special, with its id (0x for hex) and
 *                         the slot to aim at. Read with the file, so it takes no turn here
 *   fight N STAGE [event] ask the game for formation N of the map (with `event`, event battle N
 *                         of battle/epevent.evp) at a stage, as a script would, and fight it
 *   encounters [ZONE]     fight every formation of an encounter zone of the map, or of all
 *                         eight, one after another
 *   ships POLICY          how the ship battle driver plays from here on: win (without a line), cover or care
 *   ship N [L]            start ship battle N (its script field/meNNNL.sct, L `a` without one) as a
 *                         script's own warp does, and play it until its script is through. A choice
 *                         with no choose line ahead gets each answer in turn
 *   save FILE             save to a file of the save menu's page (0 the first), whether the line before
 *                         opened the menu (a save point) or, with none open, L + R + Z
 *                         (--save-anywhere). Done once the save is written and the menu closed
 *   heal [PERCENT]        heal the party from the field menu, magic and items, until nobody is under
 *                         PERCENT (default 90) of full HP or nothing is left to heal with
 *   healing PERCENT       from here on, do that whenever control is free and somebody is under PERCENT,
 *                         before going on with the route; 0 stops it
 *   repair [PERCENT]      use ship items on the ship from the field menu, until it is not under PERCENT
 *                         (default 90) of its full HP or none is left; before a ship battle
 *   fit ITEM PLACE        put a cannon (PLACE 1 to 4) or ship accessory (1 to 3) the party owns in that place
 *                         of the ship, from the field menu; what was there goes back in the bag
 *   equip                 dress the party from the field menu: a weapon or armor stronger than the one
 *                         worn, and an accessory for whoever has none, until the bag holds none better
 *   equip ITEM            and first that accessory on whoever can wear it, whatever they wore, from here
 *                         on: the ring against the colour of the enemy ahead; equip 0 lets it go
 *   equipping 1           from here on, do that too whenever control is free; 0 stops it
 *   feed                  feed the Moonberries in the bag from the field menu, to whoever gets the
 *                         strongest attacking S-move for them, until they buy none
 *   feed CHARACTER MOVE   and first to that character (0 Vyse, 1 Aika, 2 Fina) for that S-move (its magic
 *                         table number), attack or not; until the bag holds enough they are kept for it, from
 *                         here on; feed 0 0 lets it go
 *   feeding 1             from here on, do that too whenever control is free; 0 stops it
 *   moves N STAGE         fight formation N again and again until every spell and S-move the
 *                         lineup knows has been done (with `battles cover`)
 *
 * A goal that gets no closer for STUCK_FRAMES frames of free control tries again by a
 * fixed ladder: a walk plans its way on the game's collision (navigate.c), an interact
 * or an exit first backs off a step and comes again; a walk point that still cannot be
 * reached is skipped when the next goal is a walk too (logged), and anything else fails.
 * A planned way that first leads away from the point is given up after STUCK_FRAMES, unless
 * the walk names its floor's height.
 * A failure logs the frame, the goal, the line and the position, captures the next frame
 * (into --capture-dir) and ends the run with status 3. Nothing is skipped silently.
 *
 * --route-log <file> (default route-log.txt) gets a line per goal: "frame index line
 * kind result x z digest", the digest being the story state's (events.c), so two runs
 * compare goal by goal. The frame and position are the goal's end; the digest is taken
 * once control has been free for DIGEST_SETTLE frames in a row since then (the count
 * starts again whenever control is taken), or as the player starts the next script entry
 * (before it runs), or as the run ends. The game sets an entry's flags a frame after it
 * starts and toggles 0x43f, 0x740 and 0x742 for about 38 frames after a battle hands
 * control back: taken at once, or after free frames a battle interrupted, or after the
 * next entry had begun, the same goal's digest differed between runs with and without
 * random battles. The pilot does not wait for it.
 */

#include "../game/include/battle_access.h"
#include "../game/include/field_menu_access.h"
#include "bot.h"
#include "bridge.h"
#include "platform.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::pilot"
#define PI_F 3.14159265f
#define CIRCLE_NEAR 15.0f    /* a walk this near its point... */
#define CIRCLE_WALKED 40.0f  /* ...that has gone this far without getting nearer goes round it (go_straight) */
#define CIRCLE_AIM 60        /* and then learns the camera again by taps, for this many free frames at most */
#define STUCK_FRAMES 90      /* free frames with no progress before the next rung of the ladder */
#define HELD_LIMIT 40000     /* frames with no free control before the run is called stuck */
#define MAP_LIMIT 12000      /* frames a map line waits */
#define WALK_RADIUS 8.0f
#define SPOT_RADIUS 3.0f     /* interact, exit, reach, land: how close to the recorded spot */
#define PUSH_FRAMES 120      /* exit, reach: how long to walk on past the spot */
#define WRONG_ENTRIES 3      /* interact: how often another entry than the one asked for starts the turn again */
#define PRESS_SETTLE 32 /* free frames after the last A at a spot for what it starts to show */
#define REACH_PAST 25.0f     /* reach with a time: how far past the spot it pushes towards */
#define REACH_HELD 20        /* reach with a time: frames without control that are no battle beginning */
#define REACH_SETTLE 60      /* reach: free frames at the spot with nothing happening */
#define DIGEST_SETTLE 45     /* the log's digest: free frames in a row after the goal's end */
#define LOOKAHEAD 8          /* walk: later walk points to rejoin at */
#define NAV_MAX 8192
#define NAV_AHEAD 5.0f
#define WALK_LEVEL 8.0f      /* walk with a height: this near it is on that floor (navigate.c's LEVEL) */
#define WALK_PLANS 3         /* walk with a height: ways planned before it is given up */
#define SHIP_STANDS 150      /* sail: free frames in one place; turning right round there takes about 100 */
#define MAP_PUSHES 3         /* map after a sail: how often a ship at rest flies on */
#define SAIL_LIFT 15.0f      /* sail: how much higher to try when the ship stands against the ground */
#define SAIL_LIFT_MAX 60.0f
#define SAIL_BLOCKED 3600    /* sail, land: free frames no closer, battles between them or not, before giving up */
#define CIRCLE_FRAMES 600    /* sail: the most a circle to the altitude takes */
#define UNASKED_FIRST 3      /* a choice with no choose line: times 0 is the answer, before the last one is
                              * (a merchant asks again until told to leave) */
#define CHOICE_GRACE 60      /* choose: free frames with no choice before it is unused */
#define EXPLORE_MENU 600     /* explore, and after a choice: frames held with nothing to press before B backs out */
#define EXPLORE_HELD 9000    /* explore: frames without free control before the run fails */
#define EXPLORE_IDLE 90      /* explore: free frames with nothing left before the goal ends */
#define TITLE_ROUTE 299      /* the title screen's route word (map 299 a, in the field mode) */
#define EXPLORE_SUB 2400     /* explore: free frames for one target, and one more for each unit of its first path, before it
                              * counts as not reached */
#define EXPLORE_STUCK 45     /* explore: free frames without progress along a path before another plan */
#define EXPLORE_PLANS 6      /* explore: plans for one target before the way counts as blocked */
#define EXPLORE_AIM 90       /* explore: frames of taps to learn a new place's camera before walking all the same */
#define EXPLORE_WALKED 10    /* explore: points along a path (2 units apart) that make its end another place */
#define EXPLORE_BLOCKED 3    /* explore: and this many when no path was found at all */
#define EXPLORE_PRESSES 6    /* explore: A presses the game's own test says should start it */
#define EXPLORE_CLIMB 3000   /* explore: free frames on a ladder, rope or bars before the run fails */
#define TOUCHED 6            /* explore: free frames in a row the game's test takes it before stopping for A */
#define PRESS_EVERY 16
#define FIGHT_SETTLE 60      /* fight, encounters, moves: free frames before a battle is asked for */
#define FIGHT_LIMIT 300      /* and the free frames it may take to begin */
#define MOVES_FIGHTS 100     /* moves: battles before it gives up */
#define MAX_FORMATIONS 256
#define SHIP_BEGINS 9000     /* ship: frames for the battle to be set up */
#define SHIP_AFTER 3600      /* and after one ends, before no other phase is taken to follow */
#define SAVE_EVERY 60        /* save: free frames before L + R + Z, and between two tries */
#define SAVE_TRIES 5
#define BUY_WAIT 600         /* buy: free frames for the merchant to open the shop */
#define HEAL_TO 90           /* heal: percent of full HP nobody is left under */
#define REFILL_UNDER 60       /* healing: percent of their MP under which a member is given MP items, */
#define REFILL_TO 80          /* and the percent they are given them to */
#define HEAL_WAIT 600        /* heal: free frames the menu may take before it can open */
#define HEAL_SETTLE 30       /* healing: free frames in a row before the menu is opened */

typedef enum {
    GOAL_PAD, GOAL_CLIP, GOAL_MAP, GOAL_WALK, GOAL_INTERACT, GOAL_EXIT, GOAL_REACH, GOAL_CLIMB,
    GOAL_CHOOSE, GOAL_SAIL, GOAL_LAND, GOAL_STOP, GOAL_EXPLORE, GOAL_FROM, GOAL_BATTLES, GOAL_FIGHT,
    GOAL_ENCOUNTERS, GOAL_MOVES, GOAL_SHIPS, GOAL_SHIP, GOAL_SAVE,
    GOAL_HEAL, GOAL_HEALING, GOAL_EQUIP, GOAL_EQUIPPING, GOAL_BUY,
    GOAL_FEED, GOAL_FEEDING, GOAL_SELL, GOAL_REPAIR, GOAL_FIT
} GoalKind;

static const char *const kind_names[] = {"pad", "clip", "map", "walk", "interact", "exit", "reach",
                                         "climb", "choose", "sail", "land", "stop", "explore", "from",
                                         "battles", "fight", "encounters", "moves", "ships", "ship", "save", "heal", "healing",
                                         "equip", "equipping", "buy", "feed", "feeding", "sell", "repair", "fit"};

typedef struct {
    GoalKind kind;
    unsigned int line;
    unsigned int id;     /* interact, exit, land: the entry; map: the route number; clip: A;
                          * from: the frame; battles: the policy; fight, moves: the formation;
                          * encounters: the zone, 0 for all; ships: the policy; ship: the
                          * route word; save: the file; heal, healing, repair: the percent;
                          * equipping, feeding: 1 on, 0 off; buy, sell, fit: the item */
    unsigned int until;  /* clip: B; map, ship: the letter; stop: 1 for shipbattle; fight, moves: the stage;
                          * reach: how many free frames to go on pushing, 0 the usual;
                          * buy, sell: how many the bag should hold; fit: the ship's place, from 1 */
    float x, z, y, radius;
    float heading;       /* a world angle, NAN when none */
    int stick_x, stick_y; /* climb */
    int answer;          /* choose; fight: 1 for an event battle; buy: the ship's place, from 1, or 0 */
    int used;            /* choose: taken by the reflex (or passed); save: written; buy, sell: done */
} Goal;

typedef struct {
    unsigned int frame;
    PADStatus pad;
} PadLine;

extern int main_mode;            /* main mode: 3 title, 6 field, 7 battle */
extern unsigned char *player_actor; /* the player actor */
extern int current_battle_phase;            /* the battle phase: 8 the game over */

void skies_events_note(const char *format, ...) SKIES_PRINTF(1, 2);
float skies_autopilot_steer(float target);
void skies_autopilot_stick(PADStatus *pad, float stick);
float skies_autopilot_facing(void);
float skies_autopilot_turn(void);
float skies_autopilot_toward(float angle);
void skies_autopilot_learn(float stick);
int skies_autopilot_fly(PADStatus *pad, unsigned int frame, float tx, float tz, float radius, float y);
void skies_autopilot_leg(unsigned int frame);

static Goal *goals;
static size_t goal_count, goal_next;
static int active;
static FILE *log_file;
static PadLine *pad_lines;
static size_t pad_count;

/* The goal in hand. */
static unsigned int goal_start;       /* the frame it began */
static unsigned int free_frames;      /* free frames since it began */
static unsigned int best_free;        /* free_frames at the last progress */
static float best_distance;
static int phase;                     /* where in the goal: see each goal */
static int tries;                     /* interact, land: A presses; the ladder's rung */
static unsigned int phase_free;       /* free_frames when the phase began */
static unsigned int entries_at_start; /* events.c's count of entries started, at the start */
static unsigned int jumps_at_start;   /* and of warps inside a route */
static int number_at_start, letter_at_start;
static int unasked;                   /* choices since it began that no choose line was for */
static int control_taken;             /* reach: the game took control since the goal began */
static int was_free;
static int climbing_seen;
static int healing_under;              /* healing: heal when somebody is under this percent; 0 never */
static int equipping;                  /* equipping: dress the party when there is better gear */
static int feeding;                    /* feeding: feed the Moonberries that buy an S-move */
static unsigned int healing_free;     /* free frames in a row since control came back */
static size_t clip_at;
static float back_x, back_z;          /* the step back the ladder walks to */
static float sail_lift;               /* sail: flying this much above the point's altitude, over what stood in the way */
static float still_x, still_z;        /* and where the ship last was when it had moved */
static unsigned int still_free;
static float map_way;                /* the way a map line flies on after a sail (map_fly_on) */
static int altitude_watch;            /* sail, land: at the point, watching the altitude */
static float altitude_error;          /* its error at the last progress */
static unsigned int altitude_free;    /* free_frames then */
static float path[2 * NAV_MAX];
static int path_count = -1, path_at;
static unsigned int skips_in_a_row;
static unsigned int walk_jumps;       /* walk: warps inside a route when it last looked */

/* The reflexes. */
static unsigned int held_frames;      /* frames in a row without free control */
static int after_battle;              /* left a battle, control not back yet */
static int after_choice;              /* a choice was answered, control not back yet: it can open a menu */
static unsigned int pulse_frame;      /* a reflex's button pulse: started at, and which */
static u16 pulse_buttons;
static int failed;
static unsigned int exit_at;
static Goal *answering;               /* the choose the choice on screen takes */

/* The battles asked for. */
int encounter_zone_formations(int zone, int *formations, int maximum, int *stage); /* effect_children.c */
void encounter_request_battle(int setup_event, int event, int battle_index, int transition);
static int formations[MAX_FORMATIONS], stages[MAX_FORMATIONS]; /* encounters: the zones' lists */
static int formation_count, formation_at;
static unsigned int fights_before;    /* skies_battle_watch_fights when the last was asked for */
static unsigned int fights_asked;     /* moves: battles so far */
void warp_request_stage_unparsed(char *name); /* field_runtime.c: a script's own warp */
static unsigned int ship_asked, ship_over;    /* ship: the frames it was asked for, and the last phase ended */
static unsigned int ship_fight;       /* the ship battle whose end has been seen */
static int ship_choices;              /* ship: choices answered in turn */

/* The explorer. */
static int exploring;                 /* the explore goal has begun */
static unsigned int explore_start;    /* the frame it began */
static SkiesNavSpot target;           /* the target in hand */
static int have_target;
static unsigned int target_place;     /* the explorer's place when it was picked */
static unsigned int blocked_until;    /* no path was found: the free frame to look again */
static unsigned int allowance;           /* free frames for it (EXPLORE_SUB) */
static unsigned int aimed_place = ~0u, aiming; /* the place whose camera the stick is learned for; frames spent on it */
static unsigned int entries_at_spot, wrong_entries; /* interact: entries started when it got there; others A took */
static float circled, circled_x, circled_z; /* a walk: how far it has gone since it last got nearer, and where it was */
static unsigned int circle_from;            /* free_frames when it began to aim afresh; 0 when it does not */
static int circles;                         /* how often it has */
static unsigned int walk_plans; /* a walk with a height: the ways planned to it */
static unsigned int plans, plan_free; /* paths planned for it; the free frame of the last */
static float plan_x, plan_z;          /* where that one goes */
static float path_left;               /* the least distance left to the path's last point */
static unsigned int presses;          /* A presses (climb: mounts tried) made at it */
static unsigned int touching;         /* free frames in a row it was touched */
static unsigned int approaches;       /* times at its place without the game's test touching it */
static float climb_to[3], climb_y;    /* the climb's far end; the height at the last look */
static float climb_from;              /* and where it began */
static int climb_known, climb_push;   /* whether that end is known; the way the stick is held */
static unsigned int climb_look;       /* the free frame of the last look */
static unsigned int explore_idle;     /* free frames in a row the explorer had nothing to pick */
static Goal explore_choice;           /* the answer the explorer gives the choice on screen */

static float world_angle(unsigned int heading) {
    return PI_F / 2.0f - (float)(heading & 0xFFFF) * (2.0f * PI_F / 65536.0f);
}

static float wrap(float angle) {
    while (angle > PI_F) {
        angle -= 2.0f * PI_F;
    }
    while (angle < -PI_F) {
        angle += 2.0f * PI_F;
    }
    return angle;
}

static int load_pad(const char *path) {
    FILE *file = fopen(path, "r");
    char line[256];
    size_t capacity = 0;
    if (file == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--route: cannot read the pad file %s", path);
        return 0;
    }
    while (fgets(line, sizeof(line), file) != NULL) {
        unsigned int frame, button;
        int v[8];
        PadLine entry;
        if (sscanf(line, "%u %x %d %d %d %d %d %d %d %d", &frame, &button, &v[0], &v[1], &v[2], &v[3], &v[4],
                   &v[5], &v[6], &v[7]) != 10) {
            continue;
        }
        memset(&entry, 0, sizeof(entry));
        entry.frame = frame;
        entry.pad.button = (u16)button;
        entry.pad.stickX = (s8)v[0];
        entry.pad.stickY = (s8)v[1];
        entry.pad.substickX = (s8)v[2];
        entry.pad.substickY = (s8)v[3];
        entry.pad.triggerLeft = (u8)v[4];
        entry.pad.triggerRight = (u8)v[5];
        entry.pad.analogA = (u8)v[6];
        entry.pad.analogB = (u8)v[7];
        entry.pad.err = PAD_ERR_NONE;
        if (pad_count == capacity) {
            capacity = capacity ? capacity * 2 : 4096;
            pad_lines = realloc(pad_lines, capacity * sizeof(*pad_lines));
        }
        pad_lines[pad_count++] = entry;
    }
    fclose(file);
    return 1;
}

/* `heavy EVENT ENEMY FIRST GAP PERCENT`: the battle watch's (battle_watch.c). */
static int read_heavy(const char *line) {
    int event, enemy, first, gap, percent;
    return sscanf(line, "%*s %d %d %d %d %d", &event, &enemy, &first, &gap, &percent) == 5 &&
           skies_battle_watch_warn(event, enemy, first, gap, percent);
}

/* `storm EVENT ENEMY PERCENT [FIRST AGAIN]`: the same. */
static int read_storm(const char *line) {
    int event, enemy, percent, first = 0, again = 0;
    return sscanf(line, "%*s %d %d %d %d %d", &event, &enemy, &percent, &first, &again) >= 3 &&
           skies_battle_watch_warn_storm(event, enemy, percent, first, again);
}

/* `broadside ROUTE PERCENT BELOW`: the same, for a ship battle. */
static int read_broadside(const char *line) {
    int route, percent, below;
    return sscanf(line, "%*s %d %d %d", &route, &percent, &below) == 3 && skies_ship_driver_warn(route, percent, below);
}

/* `tell EVENT MOVE PERCENT`: the same. */
static int read_tell(const char *line) {
    int event, id, percent;
    return sscanf(line, "%*s %d %d %d", &event, &id, &percent) == 3 && skies_battle_watch_warn_tell(event, id, percent);
}

/* `order SLOT KIND [ID [TARGET]]`: the battle driver's (battle_driver.c). */
static int read_order(const char *line) {
    char kind[16];
    int slot, id = -1, target = -1;
    int fields = sscanf(line, "%*s %d %15s %i %d", &slot, kind, &id, &target);
    return fields >= 2 && skies_driver_order(slot, kind, id, target);
}

int skies_pilot_open(const char *path, const char *log_path) {
    FILE *file = fopen(path, "r");
    char line[512];
    unsigned int number = 0;
    size_t capacity = 0;
    if (file == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--route: cannot read %s", path);
        return 0;
    }
    while (fgets(line, sizeof(line), file) != NULL) {
        char command[16], text[256];
        float a, b, c, d;
        unsigned int n, m;
        int fields;
        Goal goal;
        char *hash = strchr(line, '#');
        number++;
        if (hash != NULL) {
            *hash = '\0';
        }
        if (sscanf(line, "%15s", command) != 1) {
            continue;
        }
        memset(&goal, 0, sizeof(goal));
        goal.line = number;
        goal.heading = NAN;
        goal.y = NAN;
        goal.radius = WALK_RADIUS;
        if (strcmp(command, "pad") == 0 && sscanf(line, "%*s %255s", text) == 1) {
            if (!load_pad(text)) {
                fclose(file);
                return 0;
            }
            continue;
        } else if (strcmp(command, "clip") == 0 && sscanf(line, "%*s %u %u", &n, &m) == 2 && m >= n) {
            goal.kind = GOAL_CLIP;
            goal.id = n;
            goal.until = m;
        } else if (strcmp(command, "map") == 0 && sscanf(line, "%*s %u %255s", &n, text) == 2) {
            goal.kind = GOAL_MAP;
            goal.id = n;
            goal.until = text[0] == '-' ? 0 : (unsigned char)text[0];
        } else if (strcmp(command, "walk") == 0 && (fields = sscanf(line, "%*s %f %f %f %f", &a, &b, &c, &d)) >= 2) {
            goal.kind = GOAL_WALK;
            goal.x = a;
            goal.z = b;
            goal.radius = fields >= 3 ? c : WALK_RADIUS;
            goal.y = fields == 4 ? d : NAN;
        } else if ((strcmp(command, "interact") == 0 || strcmp(command, "exit") == 0) &&
                   sscanf(line, "%*s %u %f %f %u", &n, &a, &b, &m) == 4) {
            goal.kind = command[0] == 'i' ? GOAL_INTERACT : GOAL_EXIT;
            goal.id = n;
            goal.x = a;
            goal.z = b;
            goal.heading = world_angle(m);
            goal.radius = SPOT_RADIUS;
        } else if (strcmp(command, "reach") == 0 && (fields = sscanf(line, "%*s %f %f %u %u", &a, &b, &m, &n)) >= 3) {
            goal.kind = GOAL_REACH;
            goal.until = fields == 4 ? n : 0;
            goal.x = a;
            goal.z = b;
            goal.heading = world_angle(m);
            goal.radius = SPOT_RADIUS;
        } else if (strcmp(command, "climb") == 0 && sscanf(line, "%*s %f %f %u", &a, &b, &m) == 3) {
            goal.kind = GOAL_CLIMB;
            goal.stick_x = (int)a;
            goal.stick_y = (int)b;
            goal.heading = world_angle(m);
        } else if (strcmp(command, "choose") == 0 && sscanf(line, "%*s %u", &n) == 1) {
            goal.kind = GOAL_CHOOSE;
            goal.answer = (int)n;
        } else if (strcmp(command, "sail") == 0 && (fields = sscanf(line, "%*s %f %f %f", &a, &b, &c)) >= 2) {
            goal.kind = GOAL_SAIL;
            goal.x = a;
            goal.z = b;
            goal.y = fields == 3 ? c : NAN;
            goal.radius = 40.0f;
        } else if (strcmp(command, "land") == 0 && sscanf(line, "%*s %u %f %f %f %f", &n, &a, &b, &c, &d) == 5) {
            goal.kind = GOAL_LAND;
            goal.id = n;
            goal.x = a;
            goal.z = b;
            goal.y = c;
            goal.heading = world_angle((unsigned int)d);
            goal.radius = 20.0f;
        } else if (strcmp(command, "explore") == 0 && (fields = sscanf(line, "%*s %u %u", &n, &m)) >= 1) {
            goal.kind = GOAL_EXPLORE;
            goal.id = n;
            goal.until = fields == 2 ? m : 0;
        } else if (strcmp(command, "from") == 0 && sscanf(line, "%*s %u", &n) == 1) {
            goal.kind = GOAL_FROM;
            goal.id = n;
        } else if (strcmp(command, "battles") == 0 && sscanf(line, "%*s %255s", text) == 1 &&
                   skies_driver_policy(text) != 0) {
            goal.kind = GOAL_BATTLES;
            goal.id = (unsigned int)skies_driver_policy(text);
        } else if (strcmp(command, "calls") == 0 && sscanf(line, "%*s %u", &n) == 1 && skies_battle_watch_warn_calls((int)n)) {
            continue;
        } else if (strcmp(command, "heavy") == 0 && read_heavy(line)) {
            continue;
        } else if (strcmp(command, "storm") == 0 && read_storm(line)) {
            continue;
        } else if (strcmp(command, "tell") == 0 && read_tell(line)) {
            continue;
        } else if (strcmp(command, "broadside") == 0 && read_broadside(line)) {
            continue;
        } else if (strcmp(command, "order") == 0 && read_order(line)) {
            continue;
        } else if (strcmp(command, "fight") == 0 && (fields = sscanf(line, "%*s %u %u %255s", &n, &m, text)) >= 2 &&
                   (fields == 2 || strcmp(text, "event") == 0)) {
            goal.kind = GOAL_FIGHT;
            goal.id = n;
            goal.until = m;
            goal.answer = fields == 3;
        } else if (strcmp(command, "encounters") == 0) {
            goal.kind = GOAL_ENCOUNTERS;
            goal.id = sscanf(line, "%*s %u", &n) == 1 ? n : 0;
        } else if (strcmp(command, "ships") == 0 && sscanf(line, "%*s %255s", text) == 1 &&
                   skies_ship_driver_policy(text) != 0) {
            goal.kind = GOAL_SHIPS;
            goal.id = (unsigned int)skies_ship_driver_policy(text);
        } else if (strcmp(command, "ship") == 0 && (fields = sscanf(line, "%*s %u %255s", &n, text)) >= 1 && n >= 500 &&
                   n <= 999) {
            goal.kind = GOAL_SHIP;
            goal.id = n;
            goal.until = fields == 2 ? (unsigned char)text[0] : 'a';
        } else if (strcmp(command, "save") == 0 && sscanf(line, "%*s %u", &n) == 1 && n < 7) {
            goal.kind = GOAL_SAVE;
            goal.id = n;
        } else if (strcmp(command, "heal") == 0) {
            goal.kind = GOAL_HEAL;
            goal.id = sscanf(line, "%*s %u", &n) == 1 && n <= 100 ? n : HEAL_TO;
        } else if (strcmp(command, "repair") == 0) {
            goal.kind = GOAL_REPAIR;
            goal.id = sscanf(line, "%*s %u", &n) == 1 && n <= 100 ? n : HEAL_TO;
        } else if (strcmp(command, "fit") == 0 && sscanf(line, "%*s %u %u", &n, &m) == 2 && n > 0 && m >= 1 && m <= 4) {
            goal.kind = GOAL_FIT;
            goal.id = n;
            goal.until = m;
        } else if (strcmp(command, "healing") == 0 && sscanf(line, "%*s %u", &n) == 1 && n <= 100) {
            goal.kind = GOAL_HEALING;
            goal.id = n;
        } else if (strcmp(command, "buy") == 0 && (fields = sscanf(line, "%*s %u %u %d", &n, &m, &goal.answer)) >= 2 && n > 0 &&
                   (fields == 2 || (goal.answer >= 1 && goal.answer <= 4))) {
            goal.kind = GOAL_BUY;
            goal.id = n;
            goal.until = m;
        } else if (strcmp(command, "sell") == 0 && sscanf(line, "%*s %u %u", &n, &m) == 2 && n > 0) {
            goal.kind = GOAL_SELL;
            goal.id = n;
            goal.until = m;
        } else if (strcmp(command, "equip") == 0) {
            goal.kind = GOAL_EQUIP;
            goal.used = sscanf(line, "%*s %u", &goal.id) == 1; /* an accessory named, 0 to let it go */
        } else if (strcmp(command, "equipping") == 0 && sscanf(line, "%*s %u", &n) == 1 && n <= 1) {
            goal.kind = GOAL_EQUIPPING;
            goal.id = n;
        } else if (strcmp(command, "feed") == 0) {
            goal.kind = GOAL_FEED;
            goal.used = sscanf(line, "%*s %u %u", &goal.id, &goal.until) == 2; /* whose S-move, and which; 0 0 lets it go */
        } else if (strcmp(command, "feeding") == 0 && sscanf(line, "%*s %u", &n) == 1 && n <= 1) {
            goal.kind = GOAL_FEEDING;
            goal.id = n;
        } else if (strcmp(command, "moves") == 0 && sscanf(line, "%*s %u %u", &n, &m) == 2) {
            goal.kind = GOAL_MOVES;
            goal.id = n;
            goal.until = m;
        } else if (strcmp(command, "stop") == 0) {
            goal.kind = GOAL_STOP;
            goal.until = strstr(line, "shipbattle") != NULL;
        } else {
            skies_log(SKIES_LOG_ERROR, MODULE, "--route: %s line %u: cannot read \"%s\"", path, number, command);
            fclose(file);
            return 0;
        }
        if (goal_count == capacity) {
            capacity = capacity ? capacity * 2 : 256;
            goals = realloc(goals, capacity * sizeof(*goals));
        }
        goals[goal_count++] = goal;
    }
    fclose(file);
    if (log_path == NULL) {
        log_path = "route-log.txt";
    }
    log_file = fopen(log_path, "w");
    if (log_file == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--route-log: cannot write %s", log_path);
        return 0;
    }
    fprintf(log_file, "# frame index line kind result x z digest (--route %s)\n", path);
    fflush(log_file);
    active = goal_count != 0;
    skies_log(SKIES_LOG_INFO, MODULE, "--route: %zu goals from %s, %zu pad lines", goal_count, path, pad_count);
    return 1;
}

/* --- the log --- */

/* Log lines waiting for their digest: the goal's end, and the free-frame count then. */
typedef struct {
    unsigned int frame, free_mark;
    size_t index;
    const char *result;
    float x, z;
    int have;
} PendingLine;

static PendingLine *pending;
static size_t pending_count, pending_capacity;
static unsigned int free_total; /* frames with free control since the run began */

/* The free frames a waiting line has counted start again: control was taken. */
static void restart_settle(void) {
    size_t i;
    for (i = 0; i < pending_count; i++) {
        pending[i].free_mark = free_total;
    }
}

/* Writes the waiting lines with the digest as it is now: those DIGEST_SETTLE free frames
 * old, or all of them when `all` (the run is ending, or an entry starts). */
static void flush_log(int all) {
    size_t done = 0;
    unsigned int digest = skies_events_story_digest();
    while (done < pending_count && (all || free_total - pending[done].free_mark >= DIGEST_SETTLE)) {
        const PendingLine *line = &pending[done++];
        const Goal *goal = &goals[line->index];
        if (log_file == NULL) {
            continue;
        }
        if (line->have) {
            fprintf(log_file, "%u %zu %u %s %s %.1f %.1f %08x\n", line->frame, line->index, goal->line,
                    kind_names[goal->kind], line->result, line->x, line->z, digest);
        } else {
            fprintf(log_file, "%u %zu %u %s %s - - %08x\n", line->frame, line->index, goal->line,
                    kind_names[goal->kind], line->result, digest);
        }
    }
    if (done != 0) {
        memmove(pending, pending + done, (pending_count - done) * sizeof(*pending));
        pending_count -= done;
        if (log_file != NULL) {
            fflush(log_file);
        }
    }
}

void skies_pilot_entry_starts(void) {
    if (pending_count != 0) {
        flush_log(1);
    }
}

static void log_goal(unsigned int frame, size_t index, const char *result) {
    PendingLine line;
    line.frame = frame;
    line.free_mark = free_total;
    line.index = index;
    line.result = result;
    line.x = line.z = 0;
    line.have = skies_sense_player_xz(&line.x, &line.z);
    if (pending_count == pending_capacity) {
        pending_capacity = pending_capacity ? pending_capacity * 2 : 64;
        pending = realloc(pending, pending_capacity * sizeof(*pending));
    }
    pending[pending_count++] = line;
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u %s %s at %.1f %.1f", frame, goals[index].line,
              kind_names[goals[index].kind], result, line.x, line.z);
}

static void begin_goal(unsigned int frame) {
    goal_start = frame;
    free_frames = best_free = phase_free = 0;
    best_distance = INFINITY;
    phase = 0;
    tries = 0;
    back_x = back_z = NAN;
    entries_at_start = skies_events_entries(NULL, NULL);
    jumps_at_start = skies_events_jumps();
    number_at_start = skies_sense_route_number();
    letter_at_start = skies_sense_route_letter();
    control_taken = 0;
    unasked = 0;
    climbing_seen = 0;
    altitude_watch = 0;
    sail_lift = 0.0f;
    still_x = still_z = INFINITY;
    clip_at = 0;
    path_count = -1;
    walk_plans = 0;
    circled = 0.0f;
    circled_x = circled_z = NAN;
    circle_from = 0;
    circles = 0;
    wrong_entries = 0;
    fights_asked = 0;
    ship_choices = 0;
    skies_autopilot_leg(frame);
}

static void finish_goal(unsigned int frame, const char *result) {
    log_goal(frame, goal_next, result);
    goal_next++;
    begin_goal(frame);
    if (goal_next == goal_count) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the route is done", frame);
        skies_driver_report();
        skies_ship_driver_report();
        flush_log(1);
        active = 0;
    }
}

static void fail(unsigned int frame, const char *why) {
    float x = 0, z = 0;
    skies_driver_report();
    skies_ship_driver_report();
    skies_sense_player_xz(&x, &z);
    skies_log(SKIES_LOG_ERROR, MODULE, "frame %u: FAILED at line %u (%s): %s; at %.1f %.1f, map %d %c", frame,
              goals[goal_next].line, kind_names[goals[goal_next].kind], why, x, z, skies_sense_route_number(),
              skies_sense_route_letter() > ' ' ? skies_sense_route_letter() : '-');
    log_goal(frame, goal_next, "FAILED");
    flush_log(1);
    if (log_file != NULL) {
        fprintf(log_file, "# failed: %s\n", why);
        fflush(log_file);
    }
    skies_capture_request(frame + 1);
    failed = 1;
    exit_at = frame + 10;
}

/* --- the reflexes' presses --- */

/* A press of `buttons` for 3 frames, then 3 released, once `every` frames have passed
 * since the last: the game takes the confirm button on its press, not while held. */
static void pulse(PADStatus *pad, unsigned int frame, u16 buttons, unsigned int every) {
    if (pulse_buttons != buttons || frame - pulse_frame >= every) {
        pulse_frame = frame;
        pulse_buttons = buttons;
    }
    if (frame - pulse_frame < 3) {
        pad->button |= buttons;
    }
}

static int trades(size_t i) {
    return i < goal_count && (goals[i].kind == GOAL_BUY || goals[i].kind == GOAL_SELL);
}

/* The next choose the choice reflex answers: the first not yet used, up to three goals ahead, buys and sales
 * apart (a merchant asks again after any number of them). */
static Goal *pending_choice(void) {
    size_t i, last = goal_next + 3;
    for (i = 0; i < goal_count && i <= last; i++) {
        if (goals[i].kind == GOAL_CHOOSE && !goals[i].used) {
            return &goals[i];
        }
        last += i >= goal_next && trades(i);
    }
    return NULL;
}

/* A choice on screen: DOWN until the cursor rests on the answer, then A. The choose it
 * takes is used once the window leaves the choice (skies_pilot_pad). */
static void choice_reflex(PADStatus *pad, unsigned int frame) {
    short cursor, count, delay;
    int answer;
    unsigned char *block = skies_events_window();
    if (block == NULL) {
        return;
    }
    if (answering == NULL && goals[goal_next].kind == GOAL_EXPLORE) {
        memcpy(&count, block + 0x20, sizeof(count));
        memset(&explore_choice, 0, sizeof(explore_choice));
        explore_choice.kind = GOAL_CHOOSE;
        explore_choice.answer = skies_explore_answer(count);
        answering = &explore_choice;
    }
    if (answering == NULL) {
        answering = pending_choice();
        if (answering == NULL && goals[goal_next].kind == GOAL_SHIP) {
            static Goal in_turn;
            memcpy(&count, block + 0x20, sizeof(count));
            in_turn.kind = GOAL_CHOOSE;
            in_turn.answer = count > 0 ? ship_choices++ % count : 0;
            answering = &in_turn;
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: a ship battle's choice of %d; answering %d", frame, count,
                      in_turn.answer);
        } else if (answering == NULL) {
            static Goal none;
            memcpy(&count, block + 0x20, sizeof(count));
            none.kind = GOAL_CHOOSE;
            none.answer = unasked++ < UNASKED_FIRST ? 0 : count - 1;
            skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: a choice with no choose line ahead; answering %d", frame,
                      none.answer);
            answering = &none;
        } else {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u answers %d", frame, answering->line,
                      answering->answer);
        }
    }
    answer = answering->answer;
    memcpy(&cursor, block + 0x1C, sizeof(cursor));
    memcpy(&count, block + 0x20, sizeof(count));
    memcpy(&delay, block + 0x22, sizeof(delay));
    if (delay > 0) {
        return;
    }
    if (answer >= count) {
        answer = count - 1;
    }
    if (cursor != answer) {
        pulse(pad, frame, PAD_BUTTON_DOWN, 8);
        return;
    }
    pulse(pad, frame, PAD_BUTTON_A, 8);
}

/* --- walking --- */

static float distance_to(float tx, float tz) {
    float x, z;
    if (!skies_sense_player_xz(&x, &z)) {
        return INFINITY;
    }
    return sqrtf((tx - x) * (tx - x) + (tz - z) * (tz - z));
}

static void steer_to(PADStatus *pad, float tx, float tz) {
    float x, z;
    if (!skies_sense_player_xz(&x, &z)) {
        return;
    }
    skies_autopilot_stick(pad, skies_autopilot_steer(atan2f(tz - z, tx - x)));
}

static void steer_along(PADStatus *pad, float angle) {
    skies_autopilot_stick(pad, skies_autopilot_steer(angle));
}

/* Progress towards a target: 1 if the player got 2 units closer since the last time, so
 * the ladder's clock starts again. */
static void note_progress(float distance) {
    if (distance < best_distance - 2.0f) {
        best_distance = distance;
        best_free = free_frames;
        circled = 0.0f;
    }
}

static int stuck(void) {
    return free_frames - best_free > STUCK_FRAMES;
}

/* Whether the player stands on the floor at height ty (NAN: any will do). */
static int on_level(float ty) {
    return isnan(ty) || fabsf(skies_sense_player_y() - ty) <= WALK_LEVEL;
}

static int turn_to(PADStatus *pad, unsigned int frame, float angle);

/* The turn between stick and world is learned while the stick and the player hold a line (autopilot.c's
 * steer). When the camera has swung, after a battle say, and the point is near, the player can go round
 * and round it with neither ever settling, and nothing is learned. So a walk that goes on moving near
 * its point and gets no nearer stops, faces the point by taps, which teach the turn, and sets off again.
 * 1 while it does that. */
static int go_straight(PADStatus *pad, unsigned int frame, float x, float z, float tx, float tz, float distance) {
    if (circle_from != 0) {
        if (free_frames - circle_from < CIRCLE_AIM && !turn_to(pad, frame, atan2f(tz - z, tx - x))) {
            return 1;
        }
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u: went round the point; aimed afresh from %.1f %.1f", frame,
                  goals[goal_next].line, x, z);
        circle_from = 0;
        circled = 0.0f;
        circled_x = circled_z = NAN;
        best_distance = distance;
        best_free = free_frames;
        skies_autopilot_leg(frame);
        return 0;
    }
    if (!isnan(circled_x)) {
        circled += fminf(hypotf(x - circled_x, z - circled_z), 4.0f); /* a warp is no walk */
    }
    circled_x = x;
    circled_z = z;
    if (distance > CIRCLE_NEAR) {
        circled = 0.0f;
    } else if (circled > CIRCLE_WALKED && circles < 2) {
        circles++;
        circle_from = free_frames;
        return 1;
    }
    return 0;
}

/* Walks to tx, tz: straight, or along a path planned on the collision once straight got
 * stuck. Returns 1 once within radius, -1 when the plan also got stuck, else 0.
 * With a height ty (else NAN) only the floor there counts, the path leads to it, and progress
 * is counted along the path too, which may lead away from the target first: in Rixis (map 112,
 * three floors) the way back up to a point from the floor under it is about 370 units long. Without one a path that
 * leads away is given up after STUCK_FRAMES, since it may lead to a floor under the target, away
 * from a platform that is on its way. */
static int walk_to(PADStatus *pad, unsigned int frame, float tx, float ty, float tz, float radius) {
    float x, z, distance = distance_to(tx, tz);
    if (distance <= radius && on_level(ty)) {
        return 1;
    }
    if (!skies_sense_player_xz(&x, &z)) {
        return 0;
    }
    note_progress(distance);
    if (path_count <= 3 && go_straight(pad, frame, x, z, tx, tz, distance)) {
        return 0;
    }
    if (path_count >= 0 && stuck() && !isnan(ty) && walk_plans < WALK_PLANS) {
        path_count = -1; /* another way, from where the player stands now */
    }
    if (path_count < 0 && stuck()) {
        walk_plans++;
        path_count = isnan(ty) ? skies_nav_plan(tx, tz, radius, 2.0f, path, NAV_MAX)
                               : skies_nav_plan_level(tx, ty, tz, radius, 2.0f, path, NAV_MAX);
        path_at = 0;
        best_distance = INFINITY;
        best_free = free_frames;
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u no closer from %.1f %.1f; planned %d points", frame,
                  goals[goal_next].line, x, z, path_count);
        if (path_count <= 0) {
            return -1;
        }
    } else if (path_count >= 0 && stuck()) {
        return -1;
    }
    if (path_count > 0) {
        int k, nearest = path_at;
        float best = INFINITY;
        for (k = path_at; k < path_count && k < path_at + 12; k++) {
            float px = path[2 * k] - x, pz = path[2 * k + 1] - z, d = px * px + pz * pz;
            if (d < best) {
                best = d;
                nearest = k;
            }
        }
        if (nearest > path_at && !isnan(ty)) {
            best_free = free_frames;
        }
        path_at = nearest;
        for (k = path_at; k < path_count - 1; k++) {
            float px = path[2 * k] - x, pz = path[2 * k + 1] - z;
            if (px * px + pz * pz >= NAV_AHEAD * NAV_AHEAD) {
                break;
            }
        }
        if (k < path_count - 1) {
            steer_to(pad, path[2 * k], path[2 * k + 1]);
            return 0;
        }
    }
    steer_to(pad, tx, tz);
    return 0;
}

/* Moves to tx, tz as the player moves: flown when the player is the ship (a sky dungeon's
 * exit, a step back), else walked. As walk_to: 1 there, -1 stuck, else 0. */
static int move_to(PADStatus *pad, unsigned int frame, float tx, float tz, float radius) {
    if (skies_events_on_ship()) {
        return skies_autopilot_fly(pad, frame, tx, tz, radius < 20.0f ? 20.0f : radius, NAN);
    }
    return walk_to(pad, frame, tx, NAN, tz, radius);
}

/* Goes on the way `angle` faces: the ship turns with the stick's x and flies on with its y
 * once it points that way (autopilot.c, fly_toward); on foot, the stick that way. */
static void go_along(PADStatus *pad, float angle) {
    if (skies_events_on_ship()) {
        float error = wrap(angle - skies_autopilot_facing());
        float amount = fminf(1.0f, fabsf(error) / 0.5f);
        pad->stickX = (s8)lrintf(127.0f * amount * (error > 0 ? 1.0f : -1.0f));
        pad->stickY = fabsf(error) < 0.3f ? 127 : 0;
        return;
    }
    steer_along(pad, angle);
}

/* Turns the player on the spot to a world angle with one-frame taps of the stick.
 * Returns 1 once facing it. */
static int face(PADStatus *pad, unsigned int frame, float angle) {
    float turn = skies_autopilot_turn();
    float error = wrap(angle - skies_autopilot_facing());
    if (fabsf(error) < 0.15f || isnan(turn)) {
        return 1;
    }
    if (frame % 4 == 0) {
        float stick = skies_autopilot_toward(angle);
        pad->stickX = (s8)lrintf(127.0f * cosf(stick));
        pad->stickY = (s8)lrintf(127.0f * sinf(stick));
    }
    return 0;
}

/* face(), for the explorer: learns from each tap how the stick turns the player, as the
 * autopilot's face step does. What walking taught is wrong once a camera has cut or swung,
 * and then every tap faces the same wrong way (recorded routes keep face() as it was). */
static int turn_to(PADStatus *pad, unsigned int frame, float angle) {
    static float tap = NAN;
    static unsigned int tap_frame;
    if (!isnan(tap) && frame - tap_frame == 2) {
        skies_autopilot_learn(tap);
    }
    if (fabsf(wrap(angle - skies_autopilot_facing())) < 0.15f) {
        return 1;
    }
    if (frame - tap_frame >= 4) {
        float turn = skies_autopilot_turn();
        tap = isnan(turn) ? PI_F / 2.0f : skies_autopilot_toward(angle);
        tap_frame = frame;
        pad->stickX = (s8)lrintf(127.0f * cosf(tap));
        pad->stickY = (s8)lrintf(127.0f * sinf(tap));
    }
    return 0;
}

static int entry_started(unsigned int id) {
    unsigned int number;
    unsigned int count = skies_events_entries(&number, NULL);
    return count != entries_at_start && number == id;
}

static int map_changed(void) {
    return skies_sense_route_number() != number_at_start || skies_sense_route_letter() != letter_at_start;
}

/* --- the goals --- */

/* How far the ship is off a sail point's altitude (0 when the point has none). */
static float altitude_off(const Goal *goal) {
    float position[3];
    if (isnan(goal->y) || player_actor == NULL) {
        return 0.0f;
    }
    memcpy(position, player_actor + 0x38, sizeof(position));
    return fabsf(position[1] - goal->y);
}

/* Flies a tight circle with R (up) or L (down) held, towards a sail point's altitude. */
static void climb_circle(PADStatus *pad, const Goal *goal) {
    float position[3];
    memcpy(position, player_actor + 0x38, sizeof(position));
    pad->stickX = 127;
    pad->stickY = 127;
    if (position[1] < goal->y) {
        pad->button |= PAD_TRIGGER_R;
        pad->triggerRight = 0xFF;
    } else {
        pad->button |= PAD_TRIGGER_L;
        pad->triggerLeft = 0xFF;
    }
}

/* A sail or land point reached in x and z whose altitude has made no progress for 30 free
 * frames: the Dark Rift's ship changes altitude only while it flies on, so hovering at the
 * point with L or R held never gets there. 1 when so (logged). */
static int altitude_stalled(const Goal *goal, unsigned int frame) {
    float position[3], error;
    if (isnan(goal->y) || distance_to(goal->x, goal->z) > goal->radius) {
        altitude_watch = 0;
        return 0;
    }
    memcpy(position, player_actor + 0x38, sizeof(position));
    error = fabsf(position[1] - goal->y);
    if (error < 4.0f) {
        return 0; /* fly_toward will call it there */
    }
    if (!altitude_watch || error < altitude_error - 0.5f) {
        altitude_watch = 1;
        altitude_error = error;
        altitude_free = free_frames;
        return 0;
    }
    if (free_frames - altitude_free <= 30) {
        return 0;
    }
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u: at the point, altitude %.1f for %.1f", frame, goal->line,
              position[1], goal->y);
    altitude_watch = 0;
    return 1;
}

/* Whether the ship has stood still for SHIP_STANDS free frames: against the ground or a rock, not
 * held back by a wind, which moves it. */
static int ship_stands(void) {
    float x, z;
    if (!skies_sense_player_xz(&x, &z)) {
        return 0;
    }
    if (hypotf(x - still_x, z - still_z) > 2.0f) {
        still_x = x;
        still_z = z;
        still_free = free_frames;
    }
    return free_frames - still_free > SHIP_STANDS;
}

/* A map line straight after a sail, for an exit the session coasted into (map 125 a's lies 97 units
 * past the last point): a ship that a battle slowed comes to rest short of it. Once it stands still
 * with free control, fly on the way the last two points lead, PUSH_FRAMES at a time, MAP_PUSHES times. */
static void map_fly_on(PADStatus *pad, unsigned int frame) {
    const Goal *last, *before;
    if (goal_next == 0 || goals[goal_next - 1].kind != GOAL_SAIL || !skies_events_on_ship()) {
        return;
    }
    last = &goals[goal_next - 1];
    if (phase == 0) {
        if (tries >= MAP_PUSHES || !ship_stands()) {
            return;
        }
        before = goal_next >= 2 && goals[goal_next - 2].kind == GOAL_SAIL ? &goals[goal_next - 2] : NULL;
        map_way = before != NULL && hypotf(last->x - before->x, last->z - before->z) > 1.0f
                      ? atan2f(last->z - before->z, last->x - before->x)
                      : skies_autopilot_facing();
        tries++;
        phase = 1;
        phase_free = free_frames;
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u: the ship stands short of the map change; flying on", frame,
                  goals[goal_next].line);
    }
    if (free_frames - phase_free >= PUSH_FRAMES) {
        phase = 0;
        still_free = free_frames;
        return;
    }
    go_along(pad, map_way);
}

/* The ship on its way to a sail or land point, as skies_autopilot_fly: 1 there, -1 blocked, else 0.
 * fly_toward's clock starts again after every battle, so a blocked ship among random battles never
 * ran it out (2026-12-29: 27 battles at one rock); the free frames without progress count on. */
static int sail_to(PADStatus *pad, unsigned int frame, const Goal *goal, const char **why) {
    int result;
    note_progress(distance_to(goal->x, goal->z));
    result = skies_autopilot_fly(pad, frame, goal->x, goal->z, goal->radius, goal->y + sail_lift);
    if (result == -1) {
        *why = "the ship got no closer in 1800 frames";
    } else if (result == 0 && free_frames - best_free > SAIL_BLOCKED) {
        *why = "the ship got no closer in 3600 free frames";
        return -1;
    }
    return result;
}

/* A walk: rejoin at a later walk point already reached (a battle or the game carried the
 * player there); 1 when done. */
static int walk_rejoin(unsigned int frame) {
    size_t ahead;
    float x, z;
    if (!skies_sense_player_xz(&x, &z)) {
        return 0;
    }
    for (ahead = goal_next + 1; ahead < goal_count && ahead <= goal_next + LOOKAHEAD && goals[ahead].kind == GOAL_WALK;
         ahead++) {
        float dx = goals[ahead].x - x, dz = goals[ahead].z - z;
        if (sqrtf(dx * dx + dz * dz) <= goals[ahead].radius && on_level(goals[ahead].y)) {
            while (goal_next < ahead) {
                log_goal(frame, goal_next, "passed");
                goal_next++;
            }
            begin_goal(frame);
            return 1;
        }
    }
    return 0;
}

/* Done-tests that hold even without free control (an entry starts as control goes). */
static int goal_done_anytime(Goal *goal, unsigned int frame) {
    switch (goal->kind) {
    case GOAL_INTERACT:
        return entry_started(goal->id);
    case GOAL_EXIT:
        /* a warp to another part of the same map ends an exit too */
        return entry_started(goal->id) || map_changed() || skies_events_jumps() != jumps_at_start;
    case GOAL_LAND:
        return entry_started(goal->id) || map_changed();
    case GOAL_REACH:
        /* A long wait for a platform may meet a random battle, which takes control too: it is on
         * within a few frames, and clears the mark (skies_pilot_pad). */
        return control_taken && (goal->until == 0 || held_frames > REACH_HELD || skies_sense_free_control());
    case GOAL_CLIMB:
        return climbing_seen && skies_sense_action_class() == 0;
    case GOAL_MAP:
        return skies_sense_route_number() == (int)goal->id && (goal->until == 0 || skies_sense_route_letter() == (int)goal->until);
    case GOAL_STOP:
        return !goal->until || skies_sense_route_word() >= 500;
    case GOAL_EXPLORE:
        return exploring && frame - explore_start >= goal->id;
    case GOAL_FROM:
        return 1; /* skies_pilot_pad waited for it */
    case GOAL_BATTLES:
        skies_driver_begin((int)goal->id);
        return 1;
    case GOAL_SHIPS:
        skies_ship_driver_begin((int)goal->id);
        return 1;
    case GOAL_SHIP: /* a script can set up another phase: over when the field is back, or none comes */
        return phase == 1 && skies_ship_watch_fights() != fights_before && !skies_ship_watch_running() &&
               ship_fight == skies_ship_watch_fights() &&
               ((skies_sense_free_control() && skies_sense_route_word() < 500) || frame - ship_over > SHIP_AFTER);
    case GOAL_SAVE:
        return goal->used && !skies_save_driver_open();
    case GOAL_BUY: /* the last of a run of them ends with the shop closed */
    case GOAL_SELL:
        return goal->used && (trades(goal_next + 1) || !skies_shop_driver_open());
    case GOAL_HEALING:
        healing_under = (int)goal->id;
        return 1;
    case GOAL_EQUIPPING:
        equipping = (int)goal->id;
        return 1;
    case GOAL_FEEDING:
        feeding = (int)goal->id;
        return 1;
    case GOAL_MOVES: /* in the battle too, once the round with the last move has played out */
        return skies_driver_moves_left() == 0 &&
               !(main_mode == 7 && battle_running() && battle_phase() >= BATTLE_PHASE_START_ACTION &&
                 battle_phase() <= BATTLE_PHASE_AFTER_ACTION);
    default:
        return 0;
    }
}

/* --- the explorer's target (explore.c, docs/bot.md) --- */

/* Walks to tx, tz on the floor at height ty along a path planned at once on the collision, keeping out of open exits
 * other than the target. Progress is counted along the path, which may lead away from the
 * target first; without any it is planned again from where the player stands, up to
 * EXPLORE_PLANS times. Returns 1 there, -1 when there is no way, else 0. */
static int follow_path(PADStatus *pad, unsigned int frame, float tx, float ty, float tz, float radius) {
    float x, z, best = INFINITY, ahead, left, dx, dz;
    int k, nearest;
    if (!skies_sense_player_xz(&x, &z)) {
        return 0;
    }
    if (distance_to(tx, tz) <= radius && fabsf(skies_sense_player_y() - ty) <= 8.0f) {
        return 1;
    }
    if (path_count < 0 && free_frames < blocked_until) {
        return 0;
    }
    if (path_count >= 0 && free_frames - best_free > EXPLORE_STUCK) {
        path_count = -1;
        if (path_at >= EXPLORE_WALKED) {
            plans = 1; /* stuck somewhere new (the allowance ends a walk that goes round) */
        }
    }
    /* a person walks: plan again once they are well away from where the path goes */
    if (path_count >= 0 && hypotf(tx - plan_x, tz - plan_z) > 6.0f && free_frames - plan_free > 30) {
        path_count = -1;
        plans--; /* not a blocked way */
    }
    if (path_count < 0) {
        if (plans++ >= EXPLORE_PLANS) {
            return -1;
        }
        /* The place was found on a lattice laid from somewhere else, and a person's moves
         * with them: when no point of this one is that near, the nearest will do. */
        path_count = skies_nav_plan_past_exits(target.key, tx, ty, tz, radius, 2.0f, path, NAV_MAX);
        if (path_count <= 0) {
            path_count = skies_nav_plan_past_exits(target.key, tx, ty, tz, 5.0f, 2.0f, path, NAV_MAX);
        }
        if (path_count <= 0) {
            path_count = skies_nav_plan_past_exits(target.key, tx, ty, tz, 3.0f, 1.0f, path, NAV_MAX);
        }
        if (path_count <= 0) {
            path_count = skies_nav_plan_past_exits(target.key, target.at[0], ty, target.at[2], 12.0f, 2.0f, path,
                                                   NAV_MAX);
        }
        path_at = 0;
        plan_x = tx;
        plan_z = tz;
        plan_free = best_free = free_frames;
        path_left = INFINITY;
        if (path_count <= 0) {
            /* someone may be standing in the way: they walk on */
            path_count = -1;
            blocked_until = free_frames + 45;
            return plans >= EXPLORE_BLOCKED ? -1 : 0;
        }
        if (allowance == EXPLORE_SUB) {
            allowance += 2 * (unsigned int)path_count; /* 2 units a point; the player makes over 1 a frame */
        }
        if (plans > 1) {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: explore: plan %u, from %.1f %.1f", frame, plans, x, z);
        }
    }
    nearest = path_at;
    for (k = path_at; k < path_count && k < path_at + 12; k++) {
        dx = path[2 * k] - x;
        dz = path[2 * k + 1] - z;
        if (dx * dx + dz * dz < best) {
            best = dx * dx + dz * dz;
            nearest = k;
        }
    }
    if (nearest > path_at) {
        path_at = nearest;
        best_free = free_frames;
    }
    left = hypotf(path[2 * (path_count - 1)] - x, path[2 * (path_count - 1) + 1] - z);
    if (path_at >= path_count - 3 && left < path_left - 0.5f) {
        path_left = left;
        best_free = free_frames;
    }
    if (path_at >= path_count - 2 && left < 1.8f) {
        return 1;
    }
    /* a tighter hold on the path once a plan has failed: looking far ahead cuts corners */
    ahead = plans > 1 ? NAV_AHEAD * 0.5f : NAV_AHEAD;
    for (k = path_at; k < path_count - 1; k++) {
        dx = path[2 * k] - x;
        dz = path[2 * k + 1] - z;
        if (dx * dx + dz * dz >= ahead * ahead) {
            break;
        }
    }
    /* In a new place the camera has cut, and the turn learned under the last one can walk the
     * player straight back into the passage beside them: face along the path first, by taps. */
    if (aimed_place != skies_explore_place()) {
        if (aiming++ < EXPLORE_AIM && !turn_to(pad, frame, atan2f(path[2 * k + 1] - z, path[2 * k] - x))) {
            best_free = free_frames;
            return 0;
        }
        aimed_place = skies_explore_place();
        aiming = 0;
    }
    steer_to(pad, path[2 * k], path[2 * k + 1]);
    return 0;
}

/* On a ladder, rope or bars: to the other end; turned round if the height goes the wrong
 * way. 1 when off at the other end, -1 when off at the same one. */
static int climb_on(PADStatus *pad, unsigned int frame) {
    float x, z, y = skies_sense_player_y();
    if (skies_sense_action_class() <= 0) {
        return !climb_known || fabsf(climb_to[1] - climb_from) < 10.0f || fabsf(y - climb_from) > 5.0f ? 1 : -1;
    }
    if (free_frames - phase_free > EXPLORE_CLIMB) {
        fail(frame, "explore: still climbing after 3000 free frames");
        return 0;
    }
    if (skies_sense_action_class() == 3) {
        if (climb_known && skies_sense_player_xz(&x, &z)) {
            steer_to(pad, climb_to[0], climb_to[2]);
        } else {
            steer_along(pad, skies_autopilot_facing());
        }
        return 0;
    }
    if (free_frames - climb_look >= 90) {
        float moved = y - climb_y, wanted = climb_known ? climb_to[1] - y : 0.0f;
        if (fabsf(moved) < 0.5f || moved * wanted < 0.0f) {
            climb_push = -climb_push;
        }
        climb_look = free_frames;
        climb_y = y;
    }
    pad->stickY = (s8)climb_push;
    return 0;
}

/* One free frame of the target in hand: to the place skies_nav_reach found, then, once the
 * game's own test says so (skies_nav_touch), A or a touch. Returns 0 to go on, 1 when done
 * (a climb: the others are done when their entry starts), -1 when the way failed, -2 when
 * the game did not start it although its test says it would (with *why set).
 * phase 0: on the way; 1: facing it and pressing A; 2: climbing. */
static int explore_target(PADStatus *pad, unsigned int frame, const char **why) {
    float x, z, heading, gone;
    int near_it, result;
    float was_x = target.at[0], was_z = target.at[2];
    if (phase == 2) {
        *why = "got off at the end it got on at";
        return climb_on(pad, frame);
    }
    if (target.kind == SKIES_NAV_CLIMB && skies_sense_action_class() > 0) {
        phase = 2;
        phase_free = climb_look = free_frames;
        climb_y = skies_sense_player_y();
        climb_known = skies_nav_far_end(&target, climb_to);
        climb_from = climb_y;
        /* The wrong way gets off at once at the end the player got on at. (The game's own
         * record holds the stick's y negated: below zero is up, on ropes and ladders both.) */
        climb_push = climb_known && climb_to[1] < climb_y ? -127 : 127;
        return 0;
    }
    if (!skies_sense_player_xz(&x, &z)) {
        return 0;
    }
    if (!skies_nav_locate(&target)) {
        *why = "it left the map";
        return -1;
    }
    /* the stand moves with the person until they have gone too far for it to mean anything */
    gone = hypotf(target.at[0] - was_x, target.at[2] - was_z);
    if (gone > 0.0f && target.kind == SKIES_NAV_TALK) {
        target.stand[0] += target.at[0] - was_x;
        target.stand[1] += target.at[2] - was_z;
    }
    near_it = distance_to(target.at[0], target.at[2]) < 80.0f;
    if (target.kind == SKIES_NAV_EXIT) {
        if (near_it && skies_nav_touch(&target, 0) == 2) {
            if (++touching > 60) {
                *why = "touched for 60 frames, nothing started";
                return -2;
            }
            return 0;
        }
        touching = 0;
        result = follow_path(pad, frame, target.stand[0], target.stand_y, target.stand[1], 1.0f);
        if (result == 1) {
            if (++presses > 60) {
                *why = "at its place, the game's test does not touch it";
                return -1;
            }
            steer_to(pad, target.at[0], target.at[2]);
            return 0;
        }
        *why = "no way there";
        return result;
    }
    heading = atan2f(target.at[2] - z, target.at[0] - x);
    if (phase == 1) {
        /* At the place: turn to it, press A while the game's test, asked the way the player
         * really faces, takes it; without that, a step closer now and then. */
        unsigned int in_phase = free_frames - phase_free;
        int takes = skies_nav_touch(&target, 1);
        if (takes == 2 || (takes == 1 && target.crowded)) {
            if (frame - pulse_frame >= PRESS_EVERY || pulse_buttons != PAD_BUTTON_A) {
                if (presses++ >= EXPLORE_PRESSES) {
                    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: explore: %u pressed at from %.1f %.1f, facing %.2f of "
                              "%.2f to %.1f %.1f", frame, target.key, x, z, skies_autopilot_facing(), heading,
                              target.at[0], target.at[2]);
                    *why = "A started nothing, though the game's test touches it";
                    return -2;
                }
            }
            pulse(pad, frame, PAD_BUTTON_A, PRESS_EVERY);
            return 0;
        }
        if (in_phase > 90) {
            if (++approaches >= 3) {
                skies_log(SKIES_LOG_INFO, MODULE, "frame %u: explore: %u not touched from %.1f %.1f %.1f, facing %.2f of "
                          "%.2f to %.1f %.1f %.1f; its place %.1f %.1f; as faced %d, facing it %d", frame, target.key, x,
                          skies_sense_player_y(), z, skies_autopilot_facing(), heading, target.at[0], target.at[1],
                          target.at[2], target.stand[0], target.stand[1], takes, skies_nav_touch(&target, 0));
                *why = "at its place, the game's test does not touch it";
                return -1;
            }
            phase = 0;
            path_count = -1;
            return 0;
        }
        if (turn_to(pad, frame, heading) && in_phase % 8 < 2) {
            steer_to(pad, target.at[0], target.at[2]);
        }
        return 0;
    }
    /* The place itself is where it is touched best, but not always where the player can get
     * to (people push back): touched for some frames on the way will do. */
    touching = near_it && skies_nav_touch(&target, 0) == 2 ? touching + 1 : 0;
    result = touching >= TOUCHED ? 1 : follow_path(pad, frame, target.stand[0], target.stand_y, target.stand[1], 1.5f);
    if (result == 1) {
        phase = 1;
        phase_free = free_frames;
        touching = 0;
        return 0;
    }
    *why = "no way there";
    return result;
}

/* Asks the game for a battle, as a script does (script_cmd_request_battle) through the same function: the encounter
 * scheduler takes the request on its next step, random battles off or not. */
static void ask_for(unsigned int frame, int event, int number, int stage) {
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: asking for %s %d at stage %d", frame, event ? "event battle" : "formation",
              number, stage);
    fights_before = skies_battle_watch_fights();
    fights_asked++;
    encounter_request_battle(event, number, stage, -1);
    phase = 1;
    phase_free = free_frames;
}

/* fight, encounters and moves: phase 0 the next battle is due, 1 it was asked for. Runs only
 * with free control, so a battle that has begun is over when phase 1 is seen here. */
static int fight_goal(const Goal *goal, unsigned int frame, const char **why) {
    if (phase == 1) {
        if (skies_battle_watch_fights() == fights_before) {
            if (free_frames - phase_free > FIGHT_LIMIT) {
                *why = "the battle asked for never began";
                return -1;
            }
            return 0;
        }
        if (goal->kind == GOAL_FIGHT) {
            return 1;
        }
        phase = 0;
        phase_free = free_frames;
        formation_at++;
    }
    if (free_frames - phase_free < FIGHT_SETTLE) {
        return 0;
    }
    if (goal->kind == GOAL_FIGHT) {
        ask_for(frame, goal->answer, (int)goal->id, (int)goal->until);
        return 0;
    }
    if (goal->kind == GOAL_MOVES) {
        if (fights_asked >= MOVES_FIGHTS) {
            *why = "100 battles and moves left undone";
            return -1;
        }
        ask_for(frame, 0, (int)goal->id, (int)goal->until);
        return 0;
    }
    if (tries == 0) { /* encounters: the lists, once */
        int zone, i, k, count, stage = 0, found[32];
        tries = 1;
        formation_count = formation_at = 0;
        for (zone = goal->id ? (int)goal->id : 1; zone <= (goal->id ? (int)goal->id : 8); zone++) {
            count = encounter_zone_formations(zone, found, 32, &stage);
            for (i = 0; i < count; i++) {
                for (k = 0; k < formation_count && (formations[k] != found[i] || stages[k] != stage); k++) {
                }
                if (k == formation_count && k < MAX_FORMATIONS) {
                    formations[k] = found[i];
                    stages[k] = stage;
                    formation_count++;
                }
            }
            skies_events_note("zone %d stage %d formations %d", zone, stage, count);
        }
        if (formation_count == 0) {
            *why = "the map has no random battles";
            return -1;
        }
    }
    if (formation_at == formation_count) {
        return 1;
    }
    ask_for(frame, 0, formations[formation_at], stages[formation_at]);
    return 0;
}


/* ship: asks for the battle's map as a script does (script_cmd_warp); the rest is the reflex's
 * and goal_done_anytime's. */
static int ship_goal(const Goal *goal, unsigned int frame) {
    char name[16];
    if (phase != 0 || free_frames < FIGHT_SETTLE) {
        return 0;
    }
    snprintf(name, sizeof(name), "me%u%c.sct", goal->id, (int)goal->until);
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: asking for ship battle %s", frame, name);
    skies_events_note("ship asked %s", name);
    fights_before = skies_ship_watch_fights();
    ship_asked = frame;
    phase = 1;
    warp_request_stage_unparsed(name);
    return 0;
}

/* save, with no menu open: the save menu wherever the player stands (--save-anywhere). */
static int save_goal(PADStatus *pad, const char **why) {
    unsigned int in_try = free_frames % SAVE_EVERY;
    if (free_frames < SAVE_EVERY) {
        return 0;
    }
    if (free_frames >= SAVE_EVERY * (SAVE_TRIES + 1)) {
        *why = "no save menu opened (nothing before the line opens one, or --save-anywhere is off)";
        return -1;
    }
    if (in_try < 4) {
        pad->button = PAD_TRIGGER_L | PAD_TRIGGER_R | PAD_TRIGGER_Z;
        pad->triggerLeft = pad->triggerRight = 255;
    }
    return 0;
}

/* The save line the save menu on screen is for: the first not yet done, just ahead. */
static Goal *pending_save(void) {
    size_t i;
    for (i = goal_next; i < goal_count && i <= goal_next + 2; i++) {
        if (goals[i].kind == GOAL_SAVE && !goals[i].used) {
            return &goals[i];
        }
    }
    return NULL;
}

/* The buy or sell line the shop on screen is for: the one in hand, or one just ahead while the merchant's
 * `interact` and `choose` end; one already done only when no other follows, for the way out. NULL
 * when the shop is not the driver's (an explore walk, say). */
static Goal *pending_trade(void) {
    Goal *traded = NULL;
    size_t i;
    for (i = goal_next; i < goal_count && (traded != NULL || i <= goal_next + 2); i++) {
        if (!trades(i)) {
            if (traded != NULL) {
                break; /* the end of this visit's lines */
            }
            continue;
        }
        if (!goals[i].used) {
            return &goals[i];
        }
        traded = &goals[i];
    }
    return traded;
}

/* What there is to do in the field menu: `starting` asks what opens it, else how far to go once it
 * is open. */
static SkiesMenuWork menu_work(int starting) {
    SkiesMenuWork work = {0, 0, equipping, feeding, 0, 0, 0};
    const Goal *goal = &goals[goal_next];
    FieldMenuPart part;
    size_t i;
    if (goal->kind == GOAL_HEAL) {
        work.percent = (int)goal->id;
    } else if (healing_under > 0) {
        work.percent = starting || healing_under > HEAL_TO ? healing_under : HEAL_TO;
    }
    if (work.percent > 0) {
        work.mp = starting && goal->kind != GOAL_HEAL ? REFILL_UNDER : REFILL_TO;
    }
    if (goal->kind == GOAL_EQUIP || goal->kind == GOAL_FEED) {
        work.gear |= goal->kind == GOAL_EQUIP;
        work.feed |= goal->kind == GOAL_FEED;
        work.mp = starting ? 0 : work.mp;
        work.percent = starting ? 0 : work.percent;
    }
    if (goal->kind == GOAL_REPAIR) {
        work.ship = (int)goal->id;
        work.mp = starting ? 0 : work.mp;
        work.percent = starting ? 0 : work.percent;
    }
    for (i = goal_next; work.part == 0 && i < goal_count && goals[i].kind == GOAL_FIT; i++) { /* a run of them in one visit */
        if (field_menu_fit((int)goals[i].id, (int)goals[i].until - 1, &part)) {
            work.part = (int)goals[i].id;
            work.place = (int)goals[i].until - 1;
        }
    }
    return work;
}

/* The save menu, the field menu, and a ship battle: 1 when the frame was theirs. */
static int menu_reflexes(PADStatus *pad, unsigned int frame) {
    const char *why = NULL;
    if (skies_save_driver_open()) {
        Goal *save = pending_save();
        unsigned int before = skies_save_driver_saves();
        held_frames = 0;
        pad->button |= skies_save_driver_buttons(frame, save != NULL ? (int)save->id : -1, &why);
        if (save != NULL && skies_save_driver_saves() != before) {
            save->used = 1;
        }
    } else if (skies_shop_driver_open() && pending_trade() != NULL) {
        Goal *trade = pending_trade();
        const SkiesShopLine line = {(int)trade->id, (int)trade->until, trade->kind == GOAL_SELL, trade->answer};
        int done = 0;
        held_frames = 0;
        pad->button |= skies_shop_driver_buttons(frame, trade->used ? NULL : &line, &done, &why);
        trade->used |= done;
    } else if (skies_heal_driver_open()) {
        held_frames = 0;
        pad->button |= skies_heal_driver_buttons(frame, menu_work(0), &why);
    } else if (skies_ship_watch_running()) {
        after_battle = 1; /* until control is back: the results take A */
        held_frames = 0;
        if (goals[goal_next].kind == GOAL_MAP) {
            goal_start++; /* a map line's wait does not count the battle */
        }
        if (skies_sense_window_state() == 6) {
            choice_reflex(pad, frame);
        } else if (skies_sense_window_waits()) {
            pulse(pad, frame, PAD_BUTTON_A, 8);
        } else {
            pad->button |= skies_ship_driver_buttons(frame, &why);
        }
    } else {
        return 0;
    }
    if (why != NULL) {
        fail(frame, why);
    }
    return 1;
}

/* One frame of the goal in hand with free control. Returns 0 to go on, 1 when done, -1
 * to fail (with *why set). */
static int run_goal(Goal *goal, PADStatus *pad, unsigned int frame, const char **why) {
    switch (goal->kind) {
    case GOAL_WALK: {
        int result;
        if (goal_next + 1 < goal_count && goals[goal_next + 1].kind == GOAL_CLIMB && skies_sense_action_class() > 0) {
            return 1; /* on the ladder it leads to already */
        }
        if (walk_jumps != skies_events_jumps()) {
            /* A scene put the player elsewhere (map 17 does after every battle that leaves 15 meat
             * in the bag): the way planned from the old place is no use, nor are the skips it cost. */
            walk_jumps = skies_events_jumps();
            skips_in_a_row = 0;
            walk_plans = 0;
            path_count = -1;
            best_distance = INFINITY;
            best_free = free_frames;
        }
        if (walk_rejoin(frame)) {
            return 0;
        }
        result = walk_to(pad, frame, goal->x, goal->y, goal->z, goal->radius);
        if (result == -1) {
            if (goal_next + 1 < goal_count && goals[goal_next + 1].kind == GOAL_WALK && skips_in_a_row < 2) {
                skips_in_a_row++;
                log_goal(frame, goal_next, "skipped");
                goal_next++;
                begin_goal(frame);
                return 0;
            }
            *why = "the walk point cannot be reached, even by a planned path";
            return -1;
        }
        if (result == 1) {
            skips_in_a_row = 0;
        }
        return result;
    }
    case GOAL_INTERACT:
    case GOAL_EXIT:
    case GOAL_REACH: {
        /* phase 0: to the spot; 1: face and press A (interact) or walk on (exit, reach);
         * 2: back off a step, then 0 again */
        if (phase == 0) {
            int result = move_to(pad, frame, goal->x, goal->z, goal->radius);
            if (result == 1) {
                phase = 1;
                phase_free = free_frames;
                entries_at_spot = skies_events_entries(NULL, NULL);
                skies_autopilot_leg(frame);
                return 0;
            }
            if (result == -1) {
                *why = "the spot cannot be reached";
                return -1;
            }
            return 0;
        }
        if (phase == 1) {
            unsigned int in_phase = free_frames - phase_free;
            if (goal->kind == GOAL_INTERACT) {
                /* What walking taught of the stick can be wrong after the camera swung (climb,
                 * below), and then A takes whatever the player faces, the bed next to the diary: from
                 * then on each tap teaches it again, and the presses begin again after the turn. */
                unsigned int number, count = skies_events_entries(&number, NULL);
                if (count != entries_at_spot && number >= 3000 && number <= 4999 && wrong_entries < WRONG_ENTRIES) {
                    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u: A started entry %u; turning again", frame,
                              goal->line, number);
                    entries_at_spot = count;
                    wrong_entries++;
                    phase_free = free_frames;
                    in_phase = 0;
                }
                if (in_phase < 30 && !(tries + wrong_entries == 0 ? face(pad, frame, goal->heading) : turn_to(pad, frame, goal->heading))) {
                    return 0;
                }
                if (in_phase >= 16 * 4 && in_phase < 16 * 4 + PRESS_SETTLE && tries >= 2) {
                    return 0; /* the last press may land yet: a door opened in the frame that gave up (map 115) */
                }
                if (in_phase % 16 < 4) {
                    float turn = skies_autopilot_turn();
                    pad->button = PAD_BUTTON_A;
                    if (!isnan(turn)) {
                        float stick = skies_autopilot_toward(skies_autopilot_facing());
                        pad->stickX = (s8)lrintf(64.0f * cosf(stick));
                        pad->stickY = (s8)lrintf(64.0f * sinf(stick));
                    }
                }
                if (in_phase < 16 * 4) {
                    return 0;
                }
            } else {
                if (goal->until > 0 && in_phase < goal->until && !skies_events_on_ship()) {
                    /* At a point past the edge, not just along H: the edge would let the player slide
                     * off to one side, out of the platform's way, over a whole lap of it. */
                    steer_to(pad, goal->x + REACH_PAST * cosf(goal->heading), goal->z + REACH_PAST * sinf(goal->heading));
                    return 0;
                }
                if (in_phase < PUSH_FRAMES) {
                    go_along(pad, goal->heading);
                    return 0;
                }
                if (goal->kind == GOAL_REACH && !control_taken) {
                    if (in_phase < PUSH_FRAMES + REACH_SETTLE) {
                        return 0;
                    }
                    skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: line %u: nothing took control at the spot", frame,
                              goal->line);
                    return 1;
                }
            }
            /* Nothing started: back off a step and come again, twice. */
            if (++tries > 2) {
                *why = goal->kind == GOAL_INTERACT ? "A at the spot started nothing" : "walking on started nothing";
                return -1;
            }
            back_x = goal->x - 12.0f * cosf(isnan(goal->heading) ? 0.0f : goal->heading);
            back_z = goal->z - 12.0f * sinf(isnan(goal->heading) ? 0.0f : goal->heading);
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u: nothing started; backing off to %.1f %.1f", frame,
                      goal->line, back_x, back_z);
            phase = 2;
            phase_free = free_frames;
            best_distance = INFINITY;
            best_free = free_frames;
            path_count = -1;
            return 0;
        }
        /* phase 2 */
        if (move_to(pad, frame, back_x, back_z, 4.0f) != 0 || free_frames - phase_free > 150) {
            phase = 0;
            best_distance = INFINITY;
            best_free = free_frames;
            path_count = -1;
        }
        return 0;
    }
    case GOAL_CLIMB: {
        int klass = skies_sense_action_class();
        if (klass > 0) {
            climbing_seen = 1;
        }
        if (!climbing_seen) {
            unsigned int in_phase = free_frames - phase_free;
            float turn = skies_autopilot_turn();
            /* Each press walks the party about 3 units on, so once they are past the ladder the rest
             * miss it too: back to where the climb began, then to 8 units before it, and again. */
            if (phase == 2) {
                if (move_to(pad, frame, back_x - (tries - 1) * 8.0f * cosf(goal->heading),
                            back_z - (tries - 1) * 8.0f * sinf(goal->heading), 2.0f) != 0 || in_phase > 150) {
                    phase = 0;
                    phase_free = free_frames;
                    best_distance = INFINITY;
                    best_free = free_frames;
                    path_count = -1;
                    skies_autopilot_leg(frame);
                }
                return 0;
            }
            if (isnan(back_x)) {
                skies_sense_player_xz(&back_x, &back_z);
            }
            /* A camera that swung on the way here (an entry at the ladder's foot) leaves what
             * walking taught wrong, and face() then taps the same wrong way: after two taps,
             * and between tries that did not get on, turn_to() learns it again. */
            if (in_phase < 30 && !(in_phase < 8 ? face(pad, frame, goal->heading) : turn_to(pad, frame, goal->heading))) {
                return 0;
            }
            if (in_phase % 16 < 4) {
                pad->button = PAD_BUTTON_A;
                if (!isnan(turn)) {
                    float stick = skies_autopilot_toward(skies_autopilot_facing());
                    pad->stickX = (s8)lrintf(64.0f * cosf(stick));
                    pad->stickY = (s8)lrintf(64.0f * sinf(stick));
                }
            } else if (in_phase >= 30 && in_phase % 16 >= 6) {
                turn_to(pad, frame, goal->heading);
            }
            if (in_phase > 16 * 8 && tries < 2) {
                tries++;
                phase = 2;
                phase_free = free_frames;
                best_distance = INFINITY;
                best_free = free_frames;
                path_count = -1;
                skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u: not on it; going back", frame, goal->line);
                return 0;
            }
            if (in_phase > 16 * 8) {
                *why = "A while walking in did not get on";
                return -1;
            }
            return 0;
        }
        pad->stickX = (s8)goal->stick_x;
        pad->stickY = (s8)goal->stick_y;
        if (free_frames - phase_free > 3000) {
            *why = "still climbing after 3000 frames";
            return -1;
        }
        return 0;
    }
    case GOAL_SAIL: {
        float error = altitude_off(goal);
        /* phase 1: circling to the altitude (climb_circle) */
        if (phase == 1) {
            if (error < 4.0f || free_frames - phase_free > CIRCLE_FRAMES) {
                skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u: circled to %.1f off the altitude", frame,
                          goal->line, error);
                phase = 2;
                best_distance = INFINITY;
                best_free = free_frames;
                skies_autopilot_leg(frame);
            } else {
                climb_circle(pad, goal);
                return 0;
            }
        }
        note_progress(distance_to(goal->x, goal->z));
        /* Near the altitude and standing still: the ground rises between the points of a session that
         * flew close over it. Pull up and fly on, as a player would. */
        if (!isnan(goal->y) && (error < 8.0f || sail_lift > 0.0f) && ship_stands() && sail_lift < SAIL_LIFT_MAX) {
            sail_lift += SAIL_LIFT;
            still_free = free_frames;
            best_distance = INFINITY;
            best_free = free_frames;
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u: the ship stands still; %.0f higher", frame, goal->line,
                      sail_lift);
            skies_autopilot_leg(frame);
        }
        /* Far off the altitude and there in x and z, or blocked short of the point (a rock
         * the session flew over): the Rift's ship changes altitude only while it flies,
         * so circle up or down to it first, once. */
        if (phase == 0 && sail_lift == 0.0f && error >= 8.0f &&
            (altitude_stalled(goal, frame) || free_frames - best_free > STUCK_FRAMES)) {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u: %.1f off the altitude; circling", frame,
                      goal->line, error);
            phase = 1;
            phase_free = free_frames;
            climb_circle(pad, goal);
            return 0;
        }
        if (altitude_stalled(goal, frame)) {
            return 1;
        }
        return sail_to(pad, frame, goal, why);
    }
    case GOAL_LAND:
        if (phase == 0) {
            int result = altitude_stalled(goal, frame) ? 1 : sail_to(pad, frame, goal, why);
            if (result == -1) {
                return -1;
            }
            if (result == 1) {
                phase = 1;
                phase_free = free_frames;
            }
            return 0;
        } else {
            unsigned int in_phase = free_frames - phase_free;
            float error = wrap(goal->heading - skies_autopilot_facing());
            if (fabsf(error) > 0.1f && in_phase < 300) {
                /* stick right turns the ship's world angle up (autopilot.c, fly_toward) */
                float amount = fminf(1.0f, fabsf(error) / 0.5f);
                pad->stickX = (s8)lrintf(127.0f * amount * (error > 0 ? 1.0f : -1.0f));
                return 0;
            }
            if (in_phase % 20 < 4) {
                pad->button = PAD_BUTTON_A;
            }
            /* and creep on the way H faces, every other try: some of what the session
             * "landed" at with A is a volume the ship flies into (the Rift's way out,
             * entry 6001), which A in place never starts */
            if (tries % 2 == 1 && fabsf(error) < 0.3f) {
                pad->stickY = 48;
            }
            if (in_phase > 300 + 20 * 10) {
                /* Nothing started: come again closer, at half the radius down to 5, three
                 * times (the Rift's deck boss answers A only within about 10 units). */
                if (++tries > 3) {
                    *why = "A at the island started nothing";
                    return -1;
                }
                goal->radius = fmaxf(5.0f, goal->radius * 0.5f);
                skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u: nothing started; coming within %.0f", frame,
                          goal->line, goal->radius);
                phase = 0;
                best_distance = INFINITY;
                best_free = free_frames;
                skies_autopilot_leg(frame);
            }
            return 0;
        }
    case GOAL_CHOOSE:
        /* An entry's script can leave a frame or two of free control before its dialog
         * takes it, so a choose waits a moment before calling itself unused: that long in a row,
         * since a battle can come before the question (event fight 34, map 17 i). */
        if (!goal->used && (free_frames < CHOICE_GRACE || healing_free < CHOICE_GRACE)) {
            return 0;
        }
        if (!goal->used) {
            skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: line %u: no choice came", frame, goal->line);
            goal->used = 1;
            log_goal(frame, goal_next, "unused");
            goal_next++;
            begin_goal(frame);
            return 0;
        }
        return 1;
    case GOAL_MAP:
        if (frame - goal_start > MAP_LIMIT) {
            *why = "the map never came";
            return -1;
        }
        map_fly_on(pad, frame);
        return 0;
    case GOAL_FIGHT:
    case GOAL_ENCOUNTERS:
    case GOAL_MOVES:
        return fight_goal(goal, frame, why);
    case GOAL_SHIP:
        return ship_goal(goal, frame);
    case GOAL_SAVE:
        return save_goal(pad, why);
    case GOAL_BUY:
    case GOAL_SELL:
        if (free_frames >= BUY_WAIT) {
            *why = "no shop opened (the lines before a buy or sell open one: interact, then choose)";
            return -1;
        }
        return 0;
    case GOAL_HEAL:
    case GOAL_EQUIP:
    case GOAL_FEED:
    case GOAL_REPAIR:
    case GOAL_FIT:
        if (goal->kind == GOAL_EQUIP && goal->used) {
            field_menu_favour((int)goal->id);
        }
        if (goal->kind == GOAL_FEED && goal->used) {
            field_menu_feed_for((int)goal->id, (int)goal->until);
        }
        if (!skies_heal_driver_wants(menu_work(1))) {
            if (goal->kind == GOAL_FIT && field_menu_fitted((int)goal->id, (int)goal->until - 1) != (int)goal->id) {
                if (free_frames >= HEAL_WAIT) {
                    *why = "the field menu does not offer that part for that place (not owned, every copy in another place, or no ship to fit)";
                    return -1;
                }
                return 0;
            }
            return free_frames >= (skies_heal_driver_waits(menu_work(1)) ? HEAL_WAIT : HEAL_SETTLE);
        }
        if (free_frames >= HEAL_SETTLE) {
            pad->button |= skies_heal_driver_buttons(frame, menu_work(0), why);
        }
        return 0;
    case GOAL_STOP:
    default:
        return 0;
    }
}

int skies_pilot_pad(PADStatus *pad) {
    unsigned int frame = skies_vi_frames();
    Goal *goal;
    int free_now;
    if (failed) {
        if (frame >= exit_at) {
            skies_exit(3);
        }
        return 0;
    }
    if (!active) {
        if (exit_at != 0 && frame >= exit_at) {
            skies_exit(0);
        }
        return 0;
    }
    /* The explore goal starts from a save: until its frame (the load route's last press)
     * and then until the field comes on a map other than the title's (299, in the field
     * mode too), the pad is --press's or the controller's. */
    if (((goals[goal_next].kind == GOAL_EXPLORE && !exploring) || goals[goal_next].kind == GOAL_FROM) &&
        (frame < (goals[goal_next].kind == GOAL_FROM ? goals[goal_next].id : goals[goal_next].until) ||
         (main_mode != 6 && main_mode != 7) ||
         skies_sense_route_word() == TITLE_ROUTE || skies_sense_route_number() == TITLE_ROUTE)) {
        return 0;
    }
    memset(pad, 0, sizeof(*pad));
    pad->err = PAD_ERR_NONE;
    goal = &goals[goal_next];

    /* A clip plays the session's own input, with the reflexes off. */
    if (goal->kind == GOAL_CLIP) {
        unsigned int at = goal->id + (frame - goal_start);
        while (clip_at + 1 < pad_count && pad_lines[clip_at + 1].frame <= at) {
            clip_at++;
        }
        if (pad_count != 0 && pad_lines[clip_at].frame <= at) {
            *pad = pad_lines[clip_at].pad;
        }
        if (at >= goal->until) {
            finish_goal(frame, "done");
        }
        return 1;
    }
    if (goal->kind == GOAL_PAD) {
        finish_goal(frame, "done");
        return 1;
    }

    free_now = skies_sense_free_control();
    /* Back from a battle or a long scene: the ship's progress clock (autopilot.c's
     * fly_toward counts frames, not free ones) starts again, or a random battle in the
     * Rift fails the sail it interrupted at once. */
    if (free_now && !was_free && (after_battle || held_frames > 300)) {
        skies_autopilot_leg(frame);
    }
    if (was_free && !free_now && goal->kind == GOAL_REACH && !skies_heal_driver_open() &&
        (phase >= 1 || distance_to(goal->x, goal->z) < 30.0f)) {
        control_taken = 1; /* at the trigger, not anywhere on the way */
    }
    was_free = free_now;
    if (free_now) {
        free_total++;
    } else {
        restart_settle();
        healing_free = 0;
    }
    flush_log(0);
    if (answering != NULL && skies_sense_window_state() != 6) {
        answering->used = 1;
        answering = NULL;
        after_choice = 1;
    }
    if (skies_sense_action_class() > 0 && goal->kind == GOAL_CLIMB) {
        climbing_seen = 1;
    }
    if (goal->kind == GOAL_EXPLORE) {
        if (!exploring) {
            exploring = 1;
            explore_start = frame;
            have_target = 0;
            skies_explore_begin(frame);
        }
        skies_explore_frame(frame);
        if (have_target) {
            unsigned int number, count = skies_events_entries(&number, NULL);
            if (target.kind != SKIES_NAV_CLIMB && entry_started(target.key)) {
                skies_explore_result(frame, "done", NULL);
                have_target = 0;
            } else if (map_changed()) {
                skies_explore_result(frame, "interrupted", "the map changed on the way");
                have_target = 0;
            } else if (skies_explore_place() != target_place && skies_sense_action_class() <= 0 && phase != 2) {
                skies_explore_result(frame, "interrupted", "carried to another place on the way");
                have_target = 0;
            } else if (count != entries_at_start) {
                if (phase == 1 && number >= 3000 && number <= 4999) {
                    skies_explore_diverted(frame, number); /* A started someone else */
                    have_target = 0;
                } else {
                    entries_at_start = count; /* started on the way (explore.c credits it) */
                }
            }
        }
    }

    if (!skies_ship_watch_running() && ship_fight != skies_ship_watch_fights()) {
        ship_fight = skies_ship_watch_fights();
        ship_over = frame;
        if (skies_ship_watch_outcome() == SKIES_SHIP_LOST) {
            fail(frame, "the party's ship sank");
            return 1;
        }
    }
    if (goal->kind == GOAL_SHIP && phase == 1 && skies_ship_watch_fights() == fights_before &&
        frame - ship_asked > SHIP_BEGINS) {
        fail(frame, "the ship battle asked for was never set up");
        return 1;
    }

    /* Done-tests that hold in any state. */
    while (active && goal_done_anytime(goal, frame)) {
        if (goal->kind == GOAL_STOP) {
            log_goal(frame, goal_next, "done");
            flush_log(1);
            skies_driver_report();
            skies_ship_driver_report();
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the route is done (story digest %08x)", frame,
                      skies_events_story_digest());
            active = 0;
            exit_at = frame + 30;
            return 0;
        }
        if (goal->kind == GOAL_EXPLORE) {
            if (have_target) {
                skies_explore_result(frame, "interrupted", "the explore goal's frames ran out");
                have_target = 0;
            }
            skies_explore_end(frame, "its frames ran out");
            exploring = 0;
        }
        finish_goal(frame, "done");
        if (!active) {
            exit_at = frame + 30;
            return 0;
        }
        goal = &goals[goal_next];
    }

    /* The reflexes. */
    if (main_mode == 7) {
        after_battle = 1;
        held_frames = 0;
        if (goal->kind == GOAL_MAP) {
            goal_start++; /* a map line's wait does not count the battle */
        }
        if (goal->kind == GOAL_REACH && goal->until > 0) {
            control_taken = 0; /* by the battle, not by what the goal waits for */
        }
        if (current_battle_phase == 8) {
            fail(frame, "a game over");
            return 1;
        }
        if (skies_sense_window_state() == 6) {
            choice_reflex(pad, frame);
        } else if (skies_driver_active() && battle_running() && battle_phase() < BATTLE_PHASE_VICTORY) {
            const char *why = NULL;
            pad->button |= skies_driver_buttons(frame, &why);
            if (why != NULL) {
                fail(frame, why);
            }
        } else {
            pulse(pad, frame, PAD_BUTTON_A, 20);
        }
        return 1;
    }
    if (menu_reflexes(pad, frame)) {
        return 1;
    }
    if (skies_sense_window_state() == 6) {
        choice_reflex(pad, frame);
        return 1;
    }
    if (skies_sense_window_waits()) {
        pulse(pad, frame, PAD_BUTTON_A, 8);
        return 1;
    }
    if (!free_now && skies_events_waits_press()) {
        pulse(pad, frame, PAD_BUTTON_A, 8); /* the discovery card */
        held_frames = 0;
        return 1;
    }
    if (!free_now) {
        explore_idle = 0;
        if (after_battle) {
            pulse(pad, frame, PAD_BUTTON_A, 20); /* the results */
        } else if ((goal->kind == GOAL_EXPLORE || after_choice) && held_frames > EXPLORE_MENU) {
            pulse(pad, frame, PAD_BUTTON_B, 30); /* a menu with no driver (a shop, a save point): back out, whatever window the shop left up */
        }
        if (++held_frames > HELD_LIMIT) {
            fail(frame, "no free control for 40000 frames");
        } else if (goal->kind == GOAL_EXPLORE && held_frames > EXPLORE_HELD) {
            fail(frame, "explore: no free control for 9000 frames");
        }
        if (goal->kind == GOAL_MAP && frame - goal_start > MAP_LIMIT) {
            fail(frame, "the map never came");
        }
        return 1;
    }
    if (after_battle && goal->kind == GOAL_EXPLORE) {
        best_free = free_frames; /* the walk goes on from here: the field is only just back */
    }
    after_battle = after_choice = 0;
    held_frames = 0;
    healing_free++;
    if ((healing_under > 0 || equipping || feeding) && healing_free > HEAL_SETTLE && phase == 0 && goal->kind != GOAL_EXPLORE &&
        goal->kind != GOAL_HEAL && goal->kind != GOAL_EQUIP && goal->kind != GOAL_FEED && goal->kind != GOAL_REPAIR &&
        goal->kind != GOAL_FIT &&
        skies_sense_action_class() == 0 &&
        skies_heal_driver_wants(menu_work(1))) {
        const char *why = NULL;
        pad->button |= skies_heal_driver_buttons(frame, menu_work(0), &why);
        return 1; /* the goal's own clocks stand still */
    }
    free_frames++;

    if (goal->kind == GOAL_EXPLORE) {
        const char *why = "?";
        int result;
        if (!have_target && skies_explore_carried()) {
            return 1;
        }
        if (!have_target) {
            if (!skies_explore_next(frame, &target)) {
                /* A map's records can come a few frames after control does: wait a moment. */
                if (++explore_idle < EXPLORE_IDLE) {
                    return 1;
                }
                skies_explore_end(frame, NULL);
                exploring = 0;
                finish_goal(frame, "done");
                if (!active) {
                    exit_at = frame + 30;
                }
                return 1;
            }
            explore_idle = 0;
            have_target = 1;
            target_place = skies_explore_place();
            allowance = EXPLORE_SUB;
            plans = presses = touching = approaches = blocked_until = 0;
            begin_goal(frame);
        }
        if (free_frames > allowance && phase != 2) {
            skies_explore_result(frame, "unreached", "not there in the free frames its path allows");
            have_target = 0;
            return 1;
        }
        result = explore_target(pad, frame, &why);
        if (!active || failed) {
            return 1;
        }
        if (result == 1) {
            skies_explore_result(frame, "done", NULL);
            have_target = 0;
        } else if (result == -1) {
            skies_explore_result(frame, "unreached", why); /* tried again from another place */
            skies_capture_request(frame + 1);
            have_target = 0;
        } else if (result == -2) {
            skies_explore_result(frame, "gave up", why);
            skies_capture_request(frame + 1);
            have_target = 0;
        }
        return 1;
    }

    {
        const char *why = "?";
        int result = run_goal(goal, pad, frame, &why);
        if (result == 1) {
            finish_goal(frame, "done");
            if (!active) {
                exit_at = frame + 30;
            }
        } else if (result == -1) {
            fail(frame, why);
        }
    }
    return 1;
}
