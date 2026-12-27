/*
 * The explorer (docs/bot.md, phase 2): the pilot's `explore FRAMES` goal. Each time the
 * player has free control and no target in hand, it picks the next target from what the
 * loaded map's own data lists, and the pilot (pilot.c, explore_target) goes there and
 * starts it. Nothing is recorded beforehand: a start is any save.
 *
 * Targets, per map (the route number and letter):
 *
 *   talk   an entry M03000 to M04999 of the area script (a person, a chest, a door, a
 *          switch: the volume with that key, started with A). Finished when the entry
 *          starts.
 *   exit   an entry M06000 to M06999 (an exit volume the player walks into, the way out
 *          through a door). Finished when the entry starts.
 *   climb  an end of a ladder, a rope or monkey bars. Finished when the player gets off.
 *
 * Whether the game would start a target, and from where, is asked of the game itself
 * (navigate.c, skies_nav_reach): the script says whether its entry is open
 * (script_entry_test_number, the entry's condition), and the game's own touch test, tried at
 * every place the player can walk to, says where A or a touch takes it. An entry whose
 * record is loaded but which has no live volume is "absent": the person isn't there at this
 * point of the story, and nothing the player can do starts it. A closed or absent one is
 * asked again whenever the explorer picks, since flags change.
 *
 * Places: a map can be several places joined by doors, ladders and scripts that move the
 * player. Each time the player was moved (a map change, a warp, a door walked through, a
 * climb) or something was started, the walkable floor is flooded again. What moved the
 * player within the map is a passage, and what could be reached beyond it is remembered.
 *
 * The choice, among the targets reached, the nearest of the first sort there is any of:
 *   1. an open talk target not done, other than a door;
 *   2. one of those, or a climb, whose walk failed here, once more, from another spot;
 *   3. a climb not taken, then a door not taken: they lead elsewhere;
 *   4. an exit not taken that has a door of its own (M060nn with M040nn): the way out of a
 *      house, within the map;
 *   5. a passage taken before that leads, over any number of passages, to work other than exits;
 *   6. an exit not taken: it may leave the map;
 *   7. a passage taken before that leads to an exit not taken or to where someone missing was
 *      last near, then an exit taken before that
 *      leads, over any number of known maps, to one with work;
 *   8. the "yes" of a thing's yes-or-no question (below), here, then beyond a passage, then on
 *      another known map;
 *   9. boarding the ship (M04444), which ends the run: flying is a later phase.
 * Else the map is done. An entry that starts on the way to another target counts as done. A
 * choice the game asks is answered with its first option not yet given, by the question's
 * hash (the event trace's); a talk target whose question still has options left is done
 * again, up to four times, to give them. But a question with two options that a thing asks (an
 * entry from M04000: a dock, a lift, a counter; not a person) gets its last option first, for
 * its first may take the player away for good ("Return to the ship?"); the first is given in
 * its turn, sort 8. Boarding's own question (M04444), picked last anyway, gets its first at once.
 *
 * It only reads the game (the script's conditions draw no random numbers; the touch test
 * puts back what it moves) and keeps no generator of its own, so a run repeats exactly under
 * --fast. Each pick and outcome is a line in --explore-log (default explore-log.txt):
 *
 *   FRAME map N L: T targets: talk A open, B closed; exits C open, D closed; K absent; J without an object; script PATH
 *   FRAME reach from X Z (map N L): P points; A of the B to do can be started from here
 *   FRAME pick KIND ID at X Z from X Z (map N L, D units away)
 *   FRAME KIND ID: done | started on the way | not reached from here: WHY | gave up: WHY |
 *                  interrupted: WHY | A at its spot started M<other> instead
 *   FRAME KIND ID is a passage: ...
 *   FRAME KIND ID of map N L led to map M L
 *   FRAME ask HASH (N options): answered K
 *   FRAME map N L: nothing left
 *   FRAME end: ...
 *   FRAME target map N L KIND ID STATE open|closed at X Z height Y [near D [from X Z]] [to N L] [passage]
 *
 * and STATE is done, gave-up, todo, failed (the walk there failed), no-way (no place it can
 * be started from was ever reached; near D is how close the floor came
 * in the last flood, from X Z where it was last startable from), absent or no-object.
 */

#include "bot.h"
#include "bridge.h"
#include "platform.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::explore"
#define MAX_TARGETS 4096
#define MAX_MAPS 512
#define MAX_ASKS 1024
#define REVISITS 4          /* a talk target done again for its question's other options */
#define RETAKES 40          /* a passage or exit taken again to reach work beyond it */
#define BARREN 2            /* and this often without anything new started in between: it leads nowhere */
#define RETAKES_TALK 3      /* the same for a person whose scene moved the player */
#define SEARCHES 2          /* visits to the place a target never reached seems to be in */
#define NEIGHBOUR 30.0f     /* it seems to be where something this near was reached */
#define DIVERTS 2           /* A at a talk target's spot started another entry: tries before giving up */
#define INTERRUPTS 3        /* carried off on the way this often: counts as a failed walk */
#define FAILS 8             /* failed walks before it is no longer work */
#define TRIES 2             /* of them in one place, where another may reach it (a wall in between) */
#define MISSES 3            /* arrivals on its map that found no way before it is no longer work */
#define TELEPORT 8.0f       /* the player moved this far in one frame: a new place (they run 1.7) */
#define CARRIED 6.0f        /* or this far while they had no control: a door walked through */
#define SETTLE 12           /* free frames in a row before a pick: an entry takes control some frames after it starts */
#define CARRY_LIMIT 900     /* frames the player may be moved before a pick is made all the same */
#define FLOOD_MOVED 4.0f    /* units from where the flood began before "nothing left" is asked again */
#define SETTLE_ARRIVED 40   /* and on a new map: the player is put in place some frames after control comes */
#define ENCLOSED 10         /* fewer points than this: still in a doorway, look again */
#define BOARD 4444          /* the entry that boards the ship (Pirate Isle's dock): last, it leaves the ground */
#define THING 4000          /* talk entries from here on are things, below it people */
#define MAX_DESTS 512       /* passages whose far side is remembered */

enum { STATE_TODO, STATE_DONE, STATE_GAVE_UP };

typedef struct {
    int number, letter;   /* its map */
    SkiesNavSpot spot;    /* its kind, key and volume (navigate.c) */
    unsigned char state, open, object;
    unsigned char revisits, retakes, diverted, interrupts;
    unsigned char fails;      /* walks that did not get there */
    unsigned char misses;     /* arrivals on the map whose flood found no way */
    unsigned char ever;       /* a flood has reached it */
    unsigned char searches;   /* visits to its neighbours' place that did not reach it */
    unsigned char passage;    /* starting it moved the player within the map */
    int dest;                 /* passage: the row of dests, -1 until seen */
    unsigned char tries;      /* walks that failed in the place of skip_epoch */
    unsigned char barren;     /* times taken again at `taken_at` */
    unsigned int taken_at;    /* `tried_count` when it was last taken again (+ 1; 0 never) */
    unsigned int skip_epoch;  /* a walk failed in this place (epoch + 1; 0 none) */
    int to_number, to_letter; /* the map it led to (to_number -1 until known) */
    unsigned int ask;         /* talk: the hash of the question it asked (0 none) */
} Target;

typedef struct {
    int number, letter;
} Map;

typedef struct {
    unsigned int hash;
    int count;
    unsigned int given; /* a bit per option answered */
    int refused_first;  /* a thing's yes-or-no question: its first option waits (sort 8) */
} Ask;

extern unsigned char field_script_state[];   /* the area script: entry table at +0x820, count +0x824 */
void *field_record_find_from_file(unsigned int key, unsigned int *file); /* field_data.c: a record by key */
extern unsigned char field_stage_path[];      /* the area script's path, field/me<route word><letter>.sct */
extern void *climb_end_volume;                /* the end volume a climb last got off at (field_scripts.c) */
int script_entry_test_number(unsigned int value);
unsigned int skies_events_asks(unsigned int *hash);
unsigned int skies_events_story_digest(void);
unsigned int skies_events_entries(unsigned int *number, unsigned int *frame);
unsigned int skies_events_jumps(void);
int skies_events_on_ship(void);
FILE *skies_open_session_file(const char *path); /* trace.c */

static Target targets[MAX_TARGETS];
static int target_count;
static Map maps[MAX_MAPS];
static int map_count;
static Ask asks[MAX_ASKS];
static int ask_count;
static FILE *log_file;
static const char *log_path = "explore-log.txt";
static int current = -1;        /* the target in hand */
static int last_done = -1;      /* the talk target most recently started (its question) */
static int number_now = -1, letter_now = -1;
static unsigned int asks_seen;
static int said_nothing;        /* "nothing left" is logged once a stretch */
static unsigned int tried_count; /* targets started, or set out for and interrupted */
static unsigned int picks, interrupted_count, on_the_way_count;
static unsigned int started_count; /* targets started for the first time, and answers given */
static unsigned int epoch;      /* the place: counts map changes, warps, doors and climbs */
static unsigned int reach_epoch = ~0u; /* the epoch the targets' reachable flags are from */
static float reach_x, reach_z;         /* where that flood began */
static int reach_through = -1;         /* and the passage it was the far side of */
static unsigned int reach_holds;       /* the stretches without control before them */
static unsigned int holds;             /* stretches without control so far */
static int arrived = 1;                /* the map changed since the last flood */
static unsigned int entries_seen, jumps_seen;
static unsigned int entry_last, entry_frame; /* the entry last started, and when */
static int last_started = -1;   /* the target whose entry started last */
static int last_started_hold;   /* what it started may still be going on */
static int free_run;            /* free frames in a row */
static int carried;             /* of them, those the player has been moving in */
static int through = -1;        /* the passage just taken: the next flood is its far side */
static int was_free;
static int for_yes;             /* the pick in hand is for the first option of a question refused before */
static int waiting_counts;      /* choose: whether what waits for sort 8 is work in this pass */
static int have_last_xz, have_free_xz;
static float last_x, last_z;    /* the player last frame */
static float free_x, free_z;    /* and when they last had control */
static unsigned char dests[MAX_DESTS][MAX_TARGETS / 8]; /* what could be started beyond a passage */
static int dest_count;

static void out(const char *format, ...) SKIES_PRINTF(1, 2);

static void out(const char *format, ...) {
    va_list args;
    if (log_file == NULL) {
        return;
    }
    fprintf(log_file, "%u ", skies_vi_frames());
    va_start(args, format);
    vfprintf(log_file, format, args);
    va_end(args);
    fputc('\n', log_file);
    fflush(log_file);
}

static char letter_char(int letter) {
    return letter > ' ' && letter < 0x7F ? (char)letter : '-';
}

static const char *kind_name(const Target *t) {
    return t->spot.kind == SKIES_NAV_TALK ? "talk" : t->spot.kind == SKIES_NAV_EXIT ? "exit" : "climb";
}

static int is_kind(const Target *t, int kind) {
    return t->spot.kind == kind;
}

void skies_explore_set_log(const char *path) {
    if (path != NULL) {
        log_path = path;
    }
}

static int map_known(int number, int letter) {
    int i;
    for (i = 0; i < map_count; i++) {
        if (maps[i].number == number && maps[i].letter == letter) {
            return 1;
        }
    }
    return 0;
}

/* Whether an object with key `id` is among the loaded field's records, and where. The
 * game's own lookup walks every registered field file's records (field_record_index, the
 * index by key, exists only in ship battles: field_index_allocate's one caller). */
static int object_loaded(unsigned int id, float at[3]) {
    unsigned char *record = field_record_find_from_file(id, NULL);
    unsigned int key;
    if (record == NULL) {
        return 0;
    }
    memcpy(&key, record + 0x04, sizeof(key));
    if (key != id) {
        return 0;
    }
    memcpy(at, record + 0x44, 3 * sizeof(float));
    return 1;
}

static int is_open(unsigned int id) {
    return script_entry_test_number(id) == 1;
}

/* A target's object, volume and condition as they are now. */
static void look(Target *t) {
    if (t->spot.kind == SKIES_NAV_CLIMB) {
        t->object = t->open = 1;
        skies_nav_locate(&t->spot);
        return;
    }
    if (skies_nav_locate(&t->spot)) {
        t->object = 1;
    } else if (object_loaded(t->spot.key, t->spot.at)) {
        t->object = 1;
    }
    t->open = (unsigned char)is_open(t->spot.key);
}

static Target *add_target(int number, int letter, const SkiesNavSpot *spot) {
    Target *t;
    if (target_count == MAX_TARGETS) {
        return NULL;
    }
    t = &targets[target_count++];
    memset(t, 0, sizeof(*t));
    t->number = number;
    t->letter = letter;
    t->spot = *spot;
    t->to_number = -1;
    t->dest = -1;
    return t;
}

/* Lists the loaded map's targets from its script's entry table, once per map. */
static void build_map(int number, int letter) {
    unsigned int entries, count, i;
    unsigned char *table;
    int talk_open = 0, talk_closed = 0, exit_open = 0, exit_closed = 0, without = 0, absent = 0, total = 0;
    if (map_known(number, letter) || map_count == MAX_MAPS) {
        return;
    }
    maps[map_count].number = number;
    maps[map_count].letter = letter;
    map_count++;
    memcpy(&entries, field_script_state + 0x820, sizeof(entries));
    memcpy(&count, field_script_state + 0x824, sizeof(count));
    table = entries != 0 ? skies_host_address(entries) : NULL;
    for (i = 0; table != NULL && i < count && i < 0x10000; i++) {
        const char *name = (const char *)table + i * 0x14 + 4;
        SkiesNavSpot spot;
        Target *target;
        unsigned int id;
        if (name[0] != 'M' || strlen(name) != 6 || strspn(name + 1, "0123456789") != 5) {
            continue;
        }
        id = (unsigned int)atoi(name + 1);
        if (!((id >= 3000 && id <= 4999) || (id >= 6000 && id <= 6999))) {
            continue;
        }
        memset(&spot, 0, sizeof(spot));
        spot.kind = id >= 6000 ? SKIES_NAV_EXIT : SKIES_NAV_TALK;
        spot.key = id;
        target = add_target(number, letter, &spot);
        if (target == NULL) {
            break;
        }
        look(target);
        total++;
        if (!target->object) {
            without++;
        } else if (!target->spot.live) {
            absent++;
        } else if (spot.kind == SKIES_NAV_TALK) {
            target->open ? talk_open++ : talk_closed++;
        } else {
            target->open ? exit_open++ : exit_closed++;
        }
    }
    out("map %d %c: %d targets: talk %d open, %d closed; exits %d open, %d closed; %d absent; %d without an object; "
        "script %.40s", number, letter_char(letter), total, talk_open, talk_closed, exit_open, exit_closed, absent,
        without, (const char *)field_stage_path);
    skies_log(SKIES_LOG_INFO, MODULE, "map %d %c: %d targets: talk %d open, %d closed; exits %d open, %d closed; %d "
              "absent; %d without an object", number, letter_char(letter), total, talk_open, talk_closed, exit_open,
              exit_closed, absent, without);
}

static Ask *find_ask(unsigned int hash) {
    int i;
    for (i = 0; i < ask_count; i++) {
        if (asks[i].hash == hash) {
            return &asks[i];
        }
    }
    return NULL;
}

/* Whether a done talk target still has a question with options to give. */
static int question_left(const Target *target) {
    const Ask *ask;
    if (!is_kind(target, SKIES_NAV_TALK) || target->passage || target->to_number >= 0 || target->ask == 0 || target->revisits >= REVISITS) {
        return 0;
    }
    ask = find_ask(target->ask);
    return ask != NULL && ask->count > 0 && ask->given != (ask->count >= 32 ? 0xFFFFFFFFu : (1u << ask->count) - 1);
}

/* Whether all that is left of a target is the first option of a question refused before. */
static int waits(const Target *t) {
    const Ask *ask;
    if (t->state != STATE_DONE || !question_left(t)) {
        return 0;
    }
    ask = find_ask(t->ask);
    return ask->refused_first && !(ask->given & 1u);
}

/* Whether a target is work left: open when last seen, not given up, not failed too often,
 * and not started (or a talk target whose question has options left). */
static int unfinished(const Target *t) {
    if (!t->open || t->state == STATE_GAVE_UP || t->fails >= FAILS || (waits(t) && !waiting_counts)) {
        return 0;
    }
    return t->state == STATE_TODO || (t->state == STATE_DONE && question_left(t));
}

/* And there now. What is inside a house is only there while the player is. */
static int to_do(const Target *t) {
    return t->spot.live && unfinished(t);
}

static int on_map(const Target *t, int number, int letter) {
    return t->number == number && t->letter == letter;
}

static int in_dest(const Target *passage, int i) {
    return passage->dest >= 0 && (dests[passage->dest][i / 8] & (1u << (i % 8)));
}

/* Whether a target reached before is still somewhere to go to: it has a volume, or it was
 * seen beyond a passage the last time that was taken. (People leave as the story goes on.) */
static int still_there(int at) {
    int i;
    if (targets[at].spot.live) {
        return 1;
    }
    for (i = 0; i < target_count; i++) {
        if (targets[i].passage && on_map(&targets[i], targets[at].number, targets[at].letter) && in_dest(&targets[i], at)) {
            return 1;
        }
    }
    return 0;
}

/* Whether `missing`, there now but never reached, seems to be in the place `t` was reached in:
 * someone who came into a house after the explorer had been there. */
static int neighbours(const Target *missing, const Target *t) {
    return missing != t && !missing->ever && missing->searches < SEARCHES && to_do(missing) &&
           on_map(t, missing->number, missing->letter) &&
           hypotf(t->spot.at[0] - missing->spot.at[0], t->spot.at[2] - missing->spot.at[2]) < NEIGHBOUR &&
           fabsf(t->spot.at[1] - missing->spot.at[1]) < 20.0f;
}

static int has_missing_neighbour(const Target *t) {
    int i;
    for (i = 0; i < target_count; i++) {
        if (neighbours(&targets[i], t)) {
            return 1;
        }
    }
    return 0;
}

/* Whether a map is worth going back to: it was never entered, or has a target to do that a
 * flood has reached, or that too few arrivals have looked for. */
static int map_has_work(int number, int letter) {
    int i;
    if (!map_known(number, letter)) {
        return 1;
    }
    for (i = 0; i < target_count; i++) {
        const Target *t = &targets[i];
        if (on_map(t, number, letter) && (t->ever ? unfinished(t) && still_there(i) : to_do(t) && t->misses < MISSES)) {
            return 1;
        }
    }
    return 0;
}

static int map_index(int number, int letter) {
    int i;
    for (i = 0; i < map_count; i++) {
        if (maps[i].number == number && maps[i].letter == letter) {
            return i;
        }
    }
    return -1;
}

/* How many exits from map number, letter to the nearest map with work, through exits taken
 * before (whose far sides are known), not back through map `here`: 0 when that map itself
 * has work, -1 when none is reachable that way. */
static int maps_to_work(int number, int letter, int here) {
    static int queue[MAX_MAPS], depth[MAX_MAPS];
    unsigned char seen[MAX_MAPS];
    int head = 0, tail = 0, start = map_index(number, letter), i;
    if (start < 0) {
        return 0;
    }
    memset(seen, 0, sizeof(seen));
    seen[start] = 1;
    if (here >= 0) {
        seen[here] = 1;
    }
    queue[tail] = start;
    depth[tail++] = 0;
    while (head < tail) {
        int m = queue[head], d = depth[head++];
        if (map_has_work(maps[m].number, maps[m].letter)) {
            return d;
        }
        for (i = 0; i < target_count; i++) {
            const Target *t = &targets[i];
            int next;
            if (t->state != STATE_DONE || t->to_number < 0 ||
                !on_map(t, maps[m].number, maps[m].letter)) {
                continue;
            }
            next = map_index(t->to_number, t->to_letter);
            if (next < 0) {
                return d + 1;
            }
            if (!seen[next] && tail < MAX_MAPS) {
                seen[next] = 1;
                queue[tail] = next;
                depth[tail++] = d + 1;
            }
        }
    }
    return -1;
}

static int find_target(int number, int letter, unsigned int id) {
    int i;
    for (i = 0; i < target_count; i++) {
        if (targets[i].spot.key == id && !is_kind(&targets[i], SKIES_NAV_CLIMB) && on_map(&targets[i], number, letter)) {
            return i;
        }
    }
    return -1;
}

/* A door: the script pairs the talk entry that goes in, M040nn, with the exit that comes
 * out, M060nn; M04200 of Pirate Isle's village goes down to the hideout; one that led
 * elsewhere before is one too. */
static int is_door(const Target *t) {
    return is_kind(t, SKIES_NAV_TALK) && ((t->spot.key >= 4000 && t->spot.key < 4100) || (t->spot.key >= 4200 && t->spot.key < 4300) || t->passage || t->to_number >= 0);
}

static float distance_from(float x, float z, const Target *t) {
    return hypotf(t->spot.stand[0] - x, t->spot.stand[1] - z);
}

/* The player is somewhere else on the map; `by` (-1 none) took them there. */
static void new_place(int by, const char *how) {
    epoch++;
    through = -1;
    if (by >= 0) {
        Target *t = &targets[by];
        through = by;
        if (!t->passage) {
            t->passage = 1;
            out("%s %u is a passage: %s", kind_name(t), t->spot.key, how);
        }
    }
}

unsigned int skies_explore_place(void) {
    return epoch;
}

/* Whether something moves the player with control free: asked between targets, when the
 * pilot holds no stick. A passage can give control back and walk them on (6007 of map 123 b,
 * at 0.6 a frame for over 90 frames); a target picked then is picked from the wrong place. */
int skies_explore_carried(void) {
    return carried > 0 && carried < CARRY_LIMIT;
}

/* Each frame (pilot.c, before the goal): notices the map changing, warps, entries started
 * and questions asked. */
void skies_explore_frame(unsigned int frame) {
    int number = skies_sense_route_number(), letter = skies_sense_route_letter();
    unsigned int hash, count = skies_events_asks(&hash), entry, started, jumps;
    int free_now = skies_sense_free_control(), on_foot = skies_sense_action_class() <= 0;
    float x, z;
    if (log_file == NULL) {
        return;
    }
    started = skies_events_entries(&entry, NULL);
    if (started != entries_seen) {
        int i = find_target(number_now, letter_now, entry);
        /* An exit that takes no control starts again every frame the player stands in it
         * (6501, on the way up to Pirate Isle's lookout): that is one start, or no pick
         * would ever be made there. */
        int still = entry == entry_last && frame - entry_frame <= 2;
        entries_seen = started;
        entry_last = entry;
        entry_frame = frame;
        if (i >= 0 && !still) {
            Target *t = &targets[i];
            last_started = i;
            last_started_hold = 1;
            free_run = 0;
            if (i != current && t->state == STATE_TODO) {
                t->state = STATE_DONE;
                started_count++;
                tried_count++;
                on_the_way_count++;
                out("%s %u: started on the way", kind_name(t), t->spot.key);
            }
            if (is_kind(t, SKIES_NAV_TALK)) {
                last_done = i;
            }
        }
    }
    if (number != number_now || letter != letter_now) {
        if (last_started >= 0 && last_started_hold) {
            Target *t = &targets[last_started];
            if (t->to_number != number || t->to_letter != letter) {
                out("%s %u of map %d %c led to map %d %c", kind_name(t), t->spot.key, t->number, letter_char(t->letter),
                    number, letter_char(letter));
            }
            t->to_number = number;
            t->to_letter = letter;
            last_started = -1;
        }
        number_now = number;
        letter_now = letter;
        arrived = 1;
        have_free_xz = 0;
        new_place(-1, NULL);
    }
    jumps = skies_events_jumps();
    if (jumps != jumps_seen) {
        jumps_seen = jumps;
        new_place(last_started_hold ? last_started : -1, "it warped the player within the map");
        have_free_xz = 0;
    }
    if (skies_sense_player_xz(&x, &z)) {
        if (free_now && !was_free) {
            holds++;
            if (have_free_xz && on_foot && hypotf(x - free_x, z - free_z) > CARRIED) {
                new_place(last_started_hold ? last_started : -1, "it carried the player elsewhere");
            }
        } else if (free_now && on_foot && have_last_xz && hypotf(x - last_x, z - last_z) > TELEPORT) {
            new_place(-1, NULL);
        }
        carried = free_now && have_last_xz && hypotf(x - last_x, z - last_z) > 0.05f ? carried + 1 : 0;
        last_x = x;
        last_z = z;
        have_last_xz = 1;
        if (free_now) {
            if (free_run > 10) {
                last_started_hold = 0; /* what it started is over, or took no control at all */
            }
            free_x = x;
            free_z = z;
            have_free_xz = 1;
        }
    }
    was_free = free_now;
    free_run = free_now ? free_run + 1 : 0;
    if (count != asks_seen) {
        Ask *ask = find_ask(hash);
        asks_seen = count;
        if (ask == NULL && ask_count < MAX_ASKS) {
            ask = &asks[ask_count++];
            ask->hash = hash;
            ask->count = 0;
            ask->given = 0;
            ask->refused_first = 0;
        }
        if (last_done >= 0 && last_started == last_done && last_started_hold) {
            /* its own question, not one of a scene that began later */
            targets[last_done].ask = hash;
        }
    }
}

/* The answer to the choice on screen (`count` options): the first not given yet; the last, for a
 * thing's yes-or-no question, until the pick is for the other. */
int skies_explore_answer(int count) {
    unsigned int hash;
    Ask *ask;
    int k;
    skies_events_asks(&hash);
    ask = find_ask(hash);
    if (ask == NULL || count <= 0) {
        return 0;
    }
    ask->count = count;
    if (count == 2 && !for_yes && last_started >= 0 && last_started_hold &&
        is_kind(&targets[last_started], SKIES_NAV_TALK) && targets[last_started].spot.key >= THING &&
        targets[last_started].spot.key != BOARD) { /* boarding is picked last as it is */
        if (ask->given == 0) {
            ask->refused_first = 1;
        }
        if (!(ask->given & 2u)) {
            started_count++;
            tried_count++;
        }
        ask->given |= 2u;
        out("ask %08x (2 options): answered 1, the other waits", hash);
        return 1;
    }
    for (k = 0; k < count && k < 32; k++) {
        if (!(ask->given & (1u << k))) {
            ask->given |= 1u << k;
            started_count++;
            tried_count++;
            out("ask %08x (%d options): answered %d", hash, count, k);
            return k;
        }
    }
    out("ask %08x (%d options): all given; answered %d", hash, count, count - 1);
    return count - 1;
}

void skies_explore_begin(unsigned int frame) {
    if (log_file == NULL) {
        log_file = skies_open_session_file(log_path);
        if (log_file == NULL) {
            skies_log(SKIES_LOG_ERROR, MODULE, "--explore-log: cannot write %s", log_path);
            return;
        }
        fprintf(log_file, "# the explorer's picks and outcomes (src/devtools/explore.c, docs/bot.md)\n");
    }
    number_now = skies_sense_route_number();
    letter_now = skies_sense_route_letter();
    asks_seen = skies_events_asks(NULL);
    entries_seen = skies_events_entries(NULL, NULL);
    jumps_seen = skies_events_jumps();
    was_free = 1;
    epoch++;
    out("begin at frame %u on map %d %c", frame, number_now, letter_char(letter_now));
}

/* Which of the map's targets the player can start from somewhere they can walk to
 * (navigate.c). The far side of the passage just taken is remembered. */
static void work_out_reach(int number, int letter) {
    static SkiesNavSpot spots[MAX_TARGETS];
    static int index[MAX_TARGETS];
    int i, k, n = 0, points, work = 0, work_reached = 0, far_side = 0;
    float x = 0.0f, z = 0.0f;
    unsigned char *dest = NULL;
    for (i = 0; i < target_count; i++) {
        if (on_map(&targets[i], number, letter)) {
            targets[i].spot.reachable = 0;
            if (targets[i].spot.live) {
                index[n] = i;
                spots[n++] = targets[i].spot;
            }
        }
    }
    points = skies_nav_reach(spots, n, 2.0f);
    if (points < ENCLOSED) {
        reach_epoch = ~0u; /* neither worth a line nor a passage's far side */
        return;
    }
    if (through >= 0 && on_map(&targets[through], number, letter)) {
        far_side = 1;
        if (targets[through].dest < 0 && dest_count < MAX_DESTS) {
            targets[through].dest = dest_count++;
        }
        if (targets[through].dest >= 0) {
            dest = dests[targets[through].dest];
            memset(dest, 0, sizeof(dests[0]));
        }
    }
    for (i = 0; i < n; i++) {
        Target *t = &targets[index[i]];
        t->spot = spots[i];
        if (to_do(t)) {
            work++;
            work_reached += t->spot.reachable;
            if (arrived && !t->spot.reachable && t->misses < 255) {
                t->misses++;
            }
        }
        if (t->spot.reachable) {
            t->ever = 1;
            if (dest != NULL) {
                dest[index[i] / 8] |= (unsigned char)(1u << (index[i] % 8));
            }
        }
    }
    for (i = 0; far_side && i < n; i++) {
        Target *missing = &targets[index[i]];
        for (k = 0; k < n && !missing->spot.reachable; k++) {
            if (targets[index[k]].spot.reachable && neighbours(missing, &targets[index[k]])) {
                missing->searches++;
                break;
            }
        }
    }
    reach_epoch = epoch;
    reach_holds = holds;
    arrived = 0;
    reach_through = through;
    through = -1;
    skies_sense_player_xz(&x, &z);
    reach_x = x;
    reach_z = z;
    out("reach from %.0f %.0f (map %d %c): %d points; %d of the %d to do can be started from here", x, z, number,
        letter_char(letter), points, work_reached, work);
}

static int skipped(const Target *t) {
    return t->skip_epoch == epoch + 1;
}

/* Whether a passage or exit may be taken again to reach work beyond it. */
static int retakable(const Target *t) {
    int person = is_kind(t, SKIES_NAV_TALK) && t->spot.key < THING;
    return t->state == STATE_DONE && t->retakes < (person ? RETAKES_TALK : RETAKES) && t->fails < FAILS &&
           (t->taken_at != tried_count + 1 || t->barren < BARREN);
}

/* An exit (or a door) known to lead, over any number of known maps, to one with work. */
static int leads_to_work(const Target *t, int here, int *depth) {
    if (!retakable(t) || t->to_number < 0 || on_map(t, t->to_number, t->to_letter)) {
        return 0;
    }
    *depth = maps_to_work(t->to_number, t->to_letter, here);
    return *depth >= 0;
}

/* How many passages from the far side of passage `from` to a place with work: 0 when that
 * side has some, or was never seen; -1 when none is known. An exit to take, or a place to look
 * for someone missing, counts only with `exits`. */
static int passages_to_work(int from, int here, int exits) {
    static int queue[MAX_TARGETS], depth[MAX_TARGETS];
    static unsigned char seen[MAX_TARGETS];
    int head = 0, tail = 0, i;
    memset(seen, 0, sizeof(seen));
    seen[from] = 1;
    queue[tail] = from;
    depth[tail++] = 0;
    while (head < tail) {
        const Target *passage = &targets[queue[head]];
        int d = depth[head++];
        const unsigned char *dest;
        if (passage->dest < 0) {
            if (exits) {
                return d;
            }
            continue; /* taken before, its far side not looked at: no known work, so exits first */
        }
        dest = dests[passage->dest];
        for (i = 0; i < target_count; i++) {
            const Target *t = &targets[i];
            int unused;
            if (!(dest[i / 8] & (1u << (i % 8))) || !on_map(t, passage->number, passage->letter)) {
                continue;
            }
            /* what can be started from here is no reason to go through a passage */
            if (!t->spot.reachable && ((unfinished(t) && t->spot.key != BOARD && (exits || !is_kind(t, SKIES_NAV_EXIT))) || (exits && leads_to_work(t, here, &unused)) ||
                                       (exits && has_missing_neighbour(t)))) {
                return d;
            }
        }
        for (i = 0; i < target_count; i++) {
            const Target *t = &targets[i];
            if ((dest[i / 8] & (1u << (i % 8))) && !seen[i] && t->passage && retakable(t)) {
                seen[i] = 1;
                queue[tail] = i;
                depth[tail++] = d + 1;
            }
        }
    }
    return -1;
}

enum { PICK_TALK, PICK_AGAIN, PICK_CLIMB, PICK_DOOR, PICK_WAY_OUT, PICK_PASSAGE, PICK_EXIT, PICK_PASSAGE_EXIT, PICK_BACK,
       PICK_YES, PICK_PASSAGE_YES, PICK_BACK_YES, PICK_BOARD, PICKS };

/* The pick among the map's targets (see the top of the file); -1 when none. */
static int choose(int number, int letter, float x, float z, float *best_distance, int *how) {
    int i, best = -1, pass, here = map_index(number, letter), best_depth = 0x7FFFFFFF;
    *best_distance = INFINITY;
    for (pass = 0; pass < PICKS && best < 0; pass++) {
        waiting_counts = pass >= PICK_YES && pass <= PICK_BACK_YES;
        for (i = 0; i < target_count; i++) {
            Target *t = &targets[i];
            float d;
            int depth = 0, fits = 0;
            if (!on_map(t, number, letter) || !t->spot.reachable || !t->spot.live || !t->open ||
                skipped(t) != (pass == PICK_AGAIN) || t->state == STATE_GAVE_UP) {
                continue;
            }
            switch (pass) {
            case PICK_TALK:
                fits = is_kind(t, SKIES_NAV_TALK) && t->spot.key != BOARD && !is_door(t) && to_do(t);
                break;
            case PICK_DOOR:
                fits = is_door(t) && to_do(t);
                break;
            case PICK_AGAIN:
                fits = !is_kind(t, SKIES_NAV_EXIT) && t->spot.key != BOARD && t->tries < TRIES && to_do(t);
                break;
            case PICK_WAY_OUT:
                fits = is_kind(t, SKIES_NAV_EXIT) && to_do(t) && find_target(number, letter, t->spot.key - 2000) >= 0;
                break;
            case PICK_CLIMB:
                fits = is_kind(t, SKIES_NAV_CLIMB) && to_do(t);
                break;
            case PICK_PASSAGE:
            case PICK_PASSAGE_EXIT:
            case PICK_PASSAGE_YES:
                if (t->passage && retakable(t)) {
                    depth = passages_to_work(i, here, pass != PICK_PASSAGE);
                    fits = depth >= 0;
                }
                break;
            case PICK_EXIT:
                fits = is_kind(t, SKIES_NAV_EXIT) && to_do(t);
                break;
            case PICK_BACK:
            case PICK_BACK_YES:
                fits = t->spot.key != BOARD && leads_to_work(t, here, &depth);
                break;
            case PICK_YES:
                fits = t->spot.key != BOARD && to_do(t) && waits(t);
                break;
            default:
                fits = t->spot.key == BOARD && to_do(t);
                break;
            }
            if (!fits) {
                continue;
            }
            d = distance_from(x, z, t);
            if (depth < best_depth || (depth == best_depth && d < *best_distance)) {
                best_depth = depth;
                *best_distance = d;
                best = i;
                *how = pass;
            }
        }
    }
    waiting_counts = 0;
    return best;
}

/* The ladders, ropes and bars on the map that are not listed yet. */
static void add_climbs(int number, int letter) {
    static SkiesNavSpot climbs[256];
    int count = skies_nav_climbs(climbs, 256), i, k;
    for (i = 0; i < count; i++) {
        for (k = 0; k < target_count; k++) {
            const SkiesNavSpot *s = &targets[k].spot;
            if (on_map(&targets[k], number, letter) && s->kind == SKIES_NAV_CLIMB && s->key == climbs[i].key &&
                s->type == climbs[i].type && fabsf(s->at[0] - climbs[i].at[0]) < 3.0f &&
                fabsf(s->at[1] - climbs[i].at[1]) < 3.0f && fabsf(s->at[2] - climbs[i].at[2]) < 3.0f) {
                break;
            }
        }
        if (k == target_count) {
            Target *t = add_target(number, letter, &climbs[i]);
            if (t == NULL) {
                return;
            }
            t->object = t->open = 1;
            out("map %d %c: climb %u (type %02x) at %.1f %.1f %.1f", number, letter_char(letter), t->spot.key,
                t->spot.type, t->spot.at[0], t->spot.at[1], t->spot.at[2]);
        }
    }
}

/* The next target, with free control on the current map: 1 with its spot; 0 when the map
 * has nothing left. */
int skies_explore_next(unsigned int frame, SkiesNavSpot *spot) {
    static const char *const hows[PICKS] = {"", "again, ", "", "", "", "passage ", "", "passage ", "way to work ",
                                              "for its yes, ", "passage to a yes ", "way to a yes ", "last, "};
    int number = skies_sense_route_number(), letter = skies_sense_route_letter();
    int i, best, how = 0;
    float x, z, best_distance;
    Target *t;
    (void)frame;
    if (free_run < (arrived ? SETTLE_ARRIVED : SETTLE) || !skies_sense_player_xz(&x, &z)) {
        return 0;
    }
    if (skies_events_on_ship()) {
        if (!said_nothing) {
            out("map %d %c: on the ship", number, letter_char(letter));
            said_nothing = 1;
        }
        return 0;
    }
    build_map(number, letter);
    add_climbs(number, letter);
    for (i = 0; i < target_count; i++) {
        t = &targets[i];
        if (on_map(t, number, letter)) {
            int live = t->spot.live;
            look(t);
            if (t->spot.live && !live && !t->spot.reachable) {
                reach_epoch = ~0u; /* it came on the map after the last flood */
            }
        }
    }
    if (reach_epoch != epoch || reach_holds != holds) {
        work_out_reach(number, letter);
    }
    best = choose(number, letter, x, z, &best_distance, &how);
    if (best < 0) {
        /* what a walk failed to reach from here, once more (FAILS times in all) */
        for (i = 0; i < target_count; i++) {
            if (on_map(&targets[i], number, letter) && skipped(&targets[i])) {
                targets[i].skip_epoch = 0;
            }
        }
        best = choose(number, letter, x, z, &best_distance, &how);
    }
    if (best < 0 && reach_epoch == epoch && hypotf(x - reach_x, z - reach_z) > FLOOD_MOVED) {
        /* the flood was made while a passage was still walking the player to their place */
        reach_epoch = ~0u;
        through = reach_through;
        return 0;
    }
    if (best < 0) {
        if (!said_nothing) {
            out("map %d %c: nothing left", number, letter_char(letter));
            said_nothing = 1;
        }
        return 0;
    }
    said_nothing = 0;
    current = best;
    picks++;
    t = &targets[best];
    for_yes = how == PICK_YES;
    if (how == PICK_PASSAGE || how == PICK_PASSAGE_EXIT || how == PICK_BACK || how == PICK_PASSAGE_YES ||
        how == PICK_BACK_YES) {
        t->retakes++;
        t->barren = t->taken_at == tried_count + 1 ? t->barren + 1 : 1;
        t->taken_at = tried_count + 1;
    } else if (t->state == STATE_DONE) {
        t->revisits++;
    }
    *spot = t->spot;
    out("pick %s%s %u at %.1f %.1f from %.1f %.1f (map %d %c, %.1f units away)%s", hows[how], kind_name(t), t->spot.key,
        t->spot.at[0], t->spot.at[2], t->spot.stand[0], t->spot.stand[1], number, letter_char(letter), best_distance,
        t->spot.crowded ? ", another is nearer A" : "");
    return 1;
}

/* A climb is over: its two ends are a passage each way. */
static void climbed(int at) {
    const unsigned char *end = climb_end_volume;
    int i;
    new_place(at, "a climb");
    if (end == NULL) {
        return;
    }
    for (i = 0; i < target_count; i++) {
        Target *t = &targets[i];
        const float *position;
        unsigned int key, guest;
        memcpy(&key, end + 0x08, sizeof(key));
        memcpy(&guest, end + 0x18, sizeof(guest));
        if (i == at || guest == 0 || !is_kind(t, SKIES_NAV_CLIMB) || t->spot.key != key ||
            t->state != STATE_TODO || !on_map(t, targets[at].number, targets[at].letter)) {
            continue;
        }
        position = skies_host_address(guest);
        if (fabsf(t->spot.at[0] - position[0]) < 3.0f && fabsf(t->spot.at[1] - position[1]) < 3.0f &&
            fabsf(t->spot.at[2] - position[2]) < 3.0f) {
            /* its far side is where the climb began: found when it is taken */
            t->state = STATE_DONE;
            t->passage = 1;
            out("climb %u: the other end of climb %u", t->spot.key, targets[at].spot.key);
        }
    }
}

/* The outcome of the target in hand: "done", "unreached" (the walk failed: tried again from
 * another place), "gave up" or "interrupted", with why. */
void skies_explore_result(unsigned int frame, const char *result, const char *why) {
    int at = current;
    Target *t;
    if (at < 0) {
        return;
    }
    current = -1;
    t = &targets[at];
    if (strcmp(result, "done") == 0) {
        started_count += t->state != STATE_DONE;
        tried_count += t->state != STATE_DONE;
        t->state = STATE_DONE;
        out("%s %u: done", kind_name(t), t->spot.key);
        if (is_kind(t, SKIES_NAV_CLIMB)) {
            climbed(at);
        } else if (is_kind(t, SKIES_NAV_TALK)) {
            last_done = at;
        }
    } else if (strcmp(result, "unreached") == 0) {
        t->tries = skipped(t) ? t->tries + 1 : 1;
        t->skip_epoch = epoch + 1;
        /* from another spot the next time, if there is one */
        memcpy(t->spot.shun[t->spot.shunned++ % SKIES_NAV_SHUNS], t->spot.stand, sizeof(t->spot.stand));
        reach_epoch = ~0u;
        t->fails += t->fails < 255;
        out("%s %u: not reached from here: %s", kind_name(t), t->spot.key, why != NULL ? why : "?");
        skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: %s %u of map %d %c: not reached: %s", frame, kind_name(t),
                  t->spot.key, t->number, letter_char(t->letter), why != NULL ? why : "?");
    } else if (strcmp(result, "gave up") == 0) {
        t->state = STATE_GAVE_UP;
        out("%s %u: gave up: %s", kind_name(t), t->spot.key, why != NULL ? why : "?");
        skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: %s %u of map %d %c: gave up: %s", frame, kind_name(t),
                  t->spot.key, t->number, letter_char(t->letter), why != NULL ? why : "?");
    } else {
        interrupted_count++;
        tried_count += t->state == STATE_TODO; /* the way here led to work after all */
        if (++t->interrupts % INTERRUPTS == 0) {
            t->fails += t->fails < 255;
        }
        out("%s %u: interrupted: %s", kind_name(t), t->spot.key, why != NULL ? why : "?");
    }
}

/* A at the target's spot started another entry (`other`): the person there is someone
 * else, or the object's entry hands over. Picked again later, up to DIVERTS times. */
void skies_explore_diverted(unsigned int frame, unsigned int other) {
    Target *t;
    if (current < 0) {
        return;
    }
    t = &targets[current];
    t->diverted++;
    reach_epoch = ~0u; /* look for a better place to stand from where they are now */
    if (t->diverted >= DIVERTS) {
        t->state = STATE_GAVE_UP;
        out("%s %u: gave up: A at its spot started M%05u instead", kind_name(t), t->spot.key, other);
        skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: %s %u of map %d %c: gave up: A at its spot started M%05u",
                  frame, kind_name(t), t->spot.key, t->number, letter_char(t->letter), other);
    } else {
        out("%s %u: A at its spot started M%05u instead", kind_name(t), t->spot.key, other);
    }
    current = -1;
}

/* The explore goal ends (why NULL: nothing more to pick): a summary in the log and the game's log. */
void skies_explore_end(unsigned int frame, const char *why) {
    static const char *const names[] = {"done", "gave-up", "todo", "failed", "no-way", "closed", "absent", "no-object"};
    enum { DONE, GAVE_UP, TODO, FAILED, NO_WAY, CLOSED, ABSENT, NO_OBJECT, STATES };
    int counts[SKIES_NAV_CLIMB + 1][STATES] = {{0}}, all[STATES] = {0}, i, k;
    static unsigned char states[MAX_TARGETS];
    char text[3][160];
    if (why == NULL) {
        why = skies_events_on_ship() ? "on the ship, which it does not fly" : "nothing left on the map";
    }
    for (i = 0; i < target_count; i++) {
        const Target *t = &targets[i];
        states[i] = (unsigned char)(t->state == STATE_DONE ? DONE : t->state == STATE_GAVE_UP ? GAVE_UP :
                                    !t->object ? NO_OBJECT : !t->spot.live ? ABSENT : !t->open ? CLOSED :
                                    t->fails != 0 ? FAILED : t->ever ? TODO : NO_WAY);
        counts[t->spot.kind][states[i]]++;
        all[states[i]]++;
    }
    for (k = 0; k <= SKIES_NAV_CLIMB; k++) {
        const int *c = counts[k];
        snprintf(text[k], sizeof(text[k]), "%d done, %d gave up, %d failed, %d no way, %d todo, %d closed, %d absent, "
                 "%d no object", c[DONE], c[GAVE_UP], c[FAILED], c[NO_WAY], c[TODO], c[CLOSED], c[ABSENT], c[NO_OBJECT]);
    }
    out("end: %s; %d maps, %d picks, %u started on the way, %u interrupted, %d questions; story digest %08x", why,
        map_count, picks, on_the_way_count, interrupted_count, ask_count, skies_events_story_digest());
    out("end: talk: %s", text[SKIES_NAV_TALK]);
    out("end: exits: %s", text[SKIES_NAV_EXIT]);
    out("end: climbs: %s", text[SKIES_NAV_CLIMB]);
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: explore ends (%s): %d maps, %d done, %d gave up, %d failed, %d no way, "
              "%d todo", frame, why, map_count, all[DONE], all[GAVE_UP], all[FAILED], all[NO_WAY], all[TODO]);
    for (i = 0; i < target_count; i++) {
        const Target *t = &targets[i];
        char to[32] = "", near_it[64] = "";
        if (t->to_number >= 0) {
            snprintf(to, sizeof(to), " to %d %c", t->to_number, letter_char(t->to_letter));
        }
        if (states[i] == NO_WAY && t->spot.nearest < 1e6f) {
            snprintf(near_it, sizeof(near_it), " near %.1f", t->spot.nearest);
        } else if (states[i] == TODO || states[i] == FAILED) {
            snprintf(near_it, sizeof(near_it), " near %.1f from %.1f %.1f", t->spot.nearest, t->spot.stand[0], t->spot.stand[1]);
        }
        out("target map %d %c %s %u %s %s at %.1f %.1f height %.1f%s%s%s", t->number, letter_char(t->letter), kind_name(t),
            t->spot.key, names[states[i]], t->open ? "open" : "closed", t->spot.at[0], t->spot.at[2], t->spot.at[1], near_it, to,
            t->passage ? " passage" : "");
    }
}
