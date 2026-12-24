/*
 * --autopilot <file>: walks the player along waypoints and presses buttons, so stretches
 * of the game between hand-played sessions can be covered unattended (docs/autopilot.md).
 *
 * One command per line ('#' starts a comment):
 *
 *   at FRAME            leave the controller (or --replay-pad) in charge until this
 *                       presented frame
 *   goto X Z [RADIUS]   walk until within RADIUS (default 8) of X, Z on the ground plane
 *   face HEADING        turn the player to this heading (65536 to a turn, as --trace-pos
 *                       writes it), for a door or a person that A only reaches head-on
 *   press BUTTONS [N] [walk]
 *                       hold BUTTONS (A, B+X, START...) for N frames (default 4), then
 *                       release them for as long; with walk, push the stick the way the
 *                       player faces while they are held (a ladder takes A only so)
 *   mash BUTTONS N      press BUTTONS every 20 frames for N frames (dialogue)
 *   wait N              release everything for N frames
 *   roam N              for N frames, wander with free control (the stick turns an
 *                       eighth every 90 frames, no buttons); without it, press A every
 *                       40 frames; in battle (main mode 7), press A every 20, so the
 *                       party attacks. A soak test for random encounters
 *   walkto X Z [RADIUS] walk to X, Z by a path planned on the game's collision
 *                       (navigate.c), for ground no session walked; it replans when it
 *                       stops getting closer
 *   navmap FILE [REACH] write every point the player can walk to within REACH (default
 *                       400) of where it stands, as "x z y" lines (tools/routes/navmap.py
 *                       draws them)
 *   skyto X Z [RADIUS [Y]]
 *                       as sailto, by a path planned on the ship's own sky test
 *                       (skynav.c), around islands and the barrier walls the ship's
 *                       class can't pass; it replans when it stops getting closer
 *   skymap FILE [REACH [SPACING [Y]]]
 *                       on the world map, write the ship's own sky test (skynav.c) over
 *                       a square of points REACH (default 1500) to each side, SPACING
 *                       (default 20) apart, at altitude Y (default the ship's), as
 *                       "x z ok surface surface_y flags" lines
 *   sailto X Z [RADIUS [Y]]
 *                       fly the ship on the world map until within RADIUS (default 40) of
 *                       X, Z, climbing (R) or descending (L) to altitude Y when given (an
 *                       island takes A only at its own height): the stick's x turns the
 *                       ship in place and its y flies it forward, so the step turns to
 *                       the target, then flies
 *   sail N              roam on the world map: with free control, the stick turns the
 *                       ship and flies it, and R or L keeps it at the altitude it had
 *                       when the step began. Holding R instead climbed into the upper
 *                       sky, where the world map's zone grid has no encounters
 *                       (session 40, 2026-11-18: 20,000 frames, no battle)
 *   roam N guard, sail N guard
 *                       in battle, choose Guard each turn instead of attacking, so
 *                       (with --invincible) the enemies show everything they do
 *   tour WAIT N         the map tour's step (tools/bot/maptour.py, docs/bot.md): wait up
 *                       to WAIT frames for free control, then roam N frames from it, on
 *                       foot or, when the player is the ship, as sail does. Before
 *                       control it presses nothing at the title (a load that failed
 *                       stays there rather than starting a new game) and A as roam does
 *                       elsewhere. It logs "tour:" lines: control and where, each map
 *                       entered, and its watchdogs: no control in WAIT frames (the step
 *                       ends the autopilot), 900 free frames within 10 units of one
 *                       spot (no progress), 1800 frames without control outside a battle
 *   turn KEY...         in battle, wait for the next party member's command ring to open
 *                       (the ring task command_ring_task at its input state, 3, after any
 *                       other state: a submenu is 4 or 5, the next member's ring 1, 2),
 *                       then press each KEY (a button name, or B+X) for 4 frames, 24
 *                       frames apart; a number waits that many frames
 *                       instead. One line a turn: Magic is RIGHT RIGHT A, an S-move
 *                       RIGHT A, then DOWN to the entry, A, and A on the target
 *                       (the development notes). Logs the frame and member of each turn.
 *                       When the next member's ring comes up before the keys run out (a
 *                       move with no target), the turn ends there, unpressed keys dropped.
 *   queue SLOT KEY...   add a turn to party slot SLOT's queue (0 to 3, the battle order),
 *                       for cast; not a step itself
 *   cast N              for N frames in battle, play each member's queued turns as turn
 *                       does, the next of that member's queue each time its ring comes
 *                       up, and Guard once it is empty (LEFT once the ring's cursor
 *                       rests, then A, each pressed again if dropped). A member who is knocked
 *                       out, asleep or stunned loses a turn but not its queued casts
 *   cast N loop         (fork) as cast, but each member's queue starts over once played
 *                       through, and outside battle A is pressed every 40 frames while
 *                       the player has no control (a message, a choice: its first
 *                       option), so one step plays a run of battles with the messages
 *                       between them, such as an arena's rounds
 *   revive SLOT KEY...  (fork) for cast: when party slot SLOT's turn comes and another party
 *                       member is knocked out (HP 0; the lowest slot if several, and not one
 *                       another revive turn of the same round chose), that turn
 *                       plays KEY... as queue does (the keys that open the Item menu and pick
 *                       the revive item, such as LEFT LEFT A 30 DOWN DOWN DOWN A 40 for the
 *                       third item: the battle's item list opens with no item lit, and the
 *                       first press only lights the first one, so it takes one press more
 *                       than the item's place; seen on the Thor, 2026-12-20), then moves the
 *                       ally cursor to the knocked-out member (UP or DOWN, read from the cursor
 *                       itself; for a revive item the game opens it there already) and
 *                       presses A. Otherwise the turn goes as before, and a revive
 *                       turn leaves SLOT's queue where it was; not a step itself
 *   attack-until F      for cast: before frame F, a member with an empty queue attacks
 *                       (A on the ring once its cursor rests, then A on the target menu
 *                       until it closes) instead of guarding, as oracle.py replay
 *                       --cast reads the same line, so a boss loses HP through its
 *                       phases in both games; not a step itself
 *   hold BUTTONS|- X Y N  hold BUTTONS (or none) and the main stick at X, Y (-127 to
 *                       127, as --record-pad writes it) for N frames: a session's own
 *                       input where the game, not the walk, moves the player (a ladder)
 *
 * The player actor's position is read from player_actor, as --trace-pos reads it. The
 * stick moves the player relative to the camera, which turns as the player walks
 * (a session in Pirate Isle's hideout saw stick-up move the player anywhere from 0 to
 * 270 degrees off, scene to scene and step to step). So the autopilot doesn't need the
 * camera: it learns the angle between the stick's direction and the direction the
 * player actually moves while it walks, and steers through it. The stick's frame is
 * mirrored against the ground plane's x/z (stick angles run clockwise in world angles),
 * so the world direction is that angle minus the stick's. A goto that gets no closer for
 * 90 frames is skipped; three in a row stop the autopilot, and it logs where, so a person
 * or a new waypoint can take over from there.
 */

#include "bridge.h"
#include "platform.h"
#include "../game/include/battle_data.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::autopilot"
#define STUCK_FRAMES 90
#define STUCK_LIMIT 3 /* waypoints in a row given up on before the autopilot stops */
#define MASH_EVERY 20
#define FACE_FRAMES 30
#define LOOKAHEAD 8
#define PI_F 3.14159265f /* M_PI needs _USE_MATH_DEFINES under MSVC */

typedef enum { STEP_AT, STEP_GOTO, STEP_FACE, STEP_PRESS, STEP_MASH, STEP_WAIT, STEP_HOLD, STEP_ROAM, STEP_SAILTO, STEP_WALKTO, STEP_NAVMAP, STEP_NAVPROBE, STEP_SKYMAP, STEP_SKYTO, STEP_TURN, STEP_CAST, STEP_TOUR } StepKind;

typedef struct {
    StepKind kind;
    unsigned int line;
    unsigned int frames; /* at: the frame; press: hold; mash, wait: duration; tour: the wait */
    unsigned int roam;   /* tour: frames to roam from control */
    u16 buttons;
    int walk;           /* press: push the stick the way the player faces meanwhile;
                           roam: sail (hold R) */
    s8 stick_x, stick_y; /* hold */
    int guard;           /* roam, sail: in battle, Guard rather than attack */
    int loop;            /* cast: the queues start over, and A moves messages on outside battle */
    float x, z, radius; /* face: x is the world angle */
    float y;            /* sailto: the altitude to hold, or NAN; walkto, navmap: the
                           lattice spacing */
    char *path;         /* navmap: the file; turn: the keys */
} Step;

extern unsigned char *player_actor; /* the player actor (a host pointer to its payload) */
extern int main_mode;            /* main mode: 6 field, 7 battle */
extern int player_control_locked;            /* 1 while the player has no free control */
extern unsigned char *command_ring_task; /* the battle command ring's task (battle_command_menu_task), state at +0x19 */
extern int battle_turn_slot;            /* the party slot whose turn it is */
extern SkiesBattleMember *battle_members[]; /* the battle's 12 members, the party first (battle_data.h) */
extern signed char battle_item_targets[4];  /* the ally cursor's list: the party slots present, in order */
extern int task_index_limit;            /* the scheduler's limit: 0x7FFFFFFF when free */
extern short dialog_window_state;       /* the dialog window's state: 2 to 7 while it shows */
extern unsigned char party_route[];     /* the route: number +0, word +4, letter +8 */
int skies_events_on_ship(void);         /* events.c: the player is the ship */
int skies_sense_free_control(void);     /* sense.c */

/* The ring task's view (slot_state.c's Task_8007CAB0 and Menu, host layout): the menu's
 * cursor is -1 while the ring turns, and the entry it rests on after. */
typedef struct {
    s8 *availability;
    u8 count;
    s8 selected;
} RingMenu;
typedef struct {
    u8 unknown_00[0x18];
    u8 flags, state;
    u8 unknown_1A[0xA];
    RingMenu *menu;
} RingTask;

/* The ally cursor's view (slot_state.c's battle_item_menu_task, host layout): the task has the
 * same header as the ring's, and its menu data begins with the list's count and the cursor's
 * place in it. */
typedef struct {
    s8 count;
    u8 unknown_01[2];
    s8 cursor;
} AllyMenu;
typedef struct {
    u8 unknown_00[0x18];
    u8 flags, state;
    u8 unknown_1A[0xA];
    AllyMenu *menu;
} AllyTask;
extern AllyTask *battle_item_menu; /* the ally cursor's task (battle_item_menu_task), or NULL */

#define TURN_SPACING 24
static int ring_reset = 1;          /* the ring has been (re)made since the last turn began */
static int turn_started;            /* turn: the ring opened and the keys are playing */
static int turn_left_ring;          /* turn: the ring has left its input state since */
static unsigned int turn_start;     /* turn: the frame its keys began */
typedef struct {
    char *keys;
    unsigned int line;
} QueuedTurn;
static QueuedTurn queues[4][64];    /* queue: each party slot's turns, for cast */
static int queue_count[4], queue_next[4];
/* cast: an empty queue's Guard, pressed by the ring's state and cursor (guard_buttons) */
static int guard_stage, guard_first;
static unsigned int guard_next_try, guard_press_end;
static u16 guard_held;
static int cast_slot = -1, cast_queued; /* cast: the turn's member, and whether it is a queued turn */
static unsigned int attack_until;   /* attack-until: before this frame an empty queue attacks */
static int cast_attack;             /* cast: this empty-queue turn attacks rather than guards */
static char *revive_keys[4];        /* revive: each party slot's keys to the revive item, or NULL */
static int cast_revive = -1;        /* cast: the knocked-out member this turn revives, or -1 */
static int revive_stuck;            /* cast: presses in a row that did not move the ally cursor */
static int revive_flip;             /* cast: DOWN and UP swapped (the cursor went the other way) */

static Step *steps;
static size_t step_count, step_next;
static int active;
static unsigned int step_start;    /* frame the current step began */
static float best_distance;        /* goto: closest so far, and when */
static unsigned int best_frame;
static unsigned int stuck_count;   /* waypoints given up on in a row */
static float turn = NAN;           /* turn - stick angle = world angle the player moves */
static float last_stick = NAN;     /* the stick angle sent last frame, and the one before */
static float last_last_stick = NAN;
static float last_heading = NAN;

#define NAV_SPACING 2.0f /* lattice spacing of a planned walk, by default */
#define NAV_AHEAD 5.0f   /* how far ahead on the path the walk steers */
#define NAV_REPLANS 3    /* replans in a row that get nowhere before giving up */
#define NAV_MAX 8192
static float route[2 * NAV_MAX]; /* walkto: the planned path, a point every spacing, and
                                    how far along it the player is */
static int route_count = -1, route_at;
static unsigned int replans;
int skies_nav_plan(float tx, float tz, float radius, float spacing, float *points, int max_points);
int skies_nav_dump(const char *path, float reach, float spacing);
void skies_nav_probe(float x, float z, float y);
void skies_nav_line(float x, float z);
int skies_sky_dump(const char *path, float reach, float spacing, float y); /* skynav.c */
int skies_sky_plan(float tx, float tz, float radius, float y, float spacing, float *points, int max_points);
#define SKY_SPACING 20.0f /* lattice spacing of a planned flight */
#define SKY_CORNER 25.0f  /* how close the ship flies to a corner before turning to the next */

static const struct {
    const char *name;
    u16 bit;
} button_names[] = {
    {"A", PAD_BUTTON_A},         {"B", PAD_BUTTON_B},       {"X", PAD_BUTTON_X},
    {"Y", PAD_BUTTON_Y},         {"Z", PAD_TRIGGER_Z},      {"L", PAD_TRIGGER_L},
    {"R", PAD_TRIGGER_R},        {"START", PAD_BUTTON_START}, {"UP", PAD_BUTTON_UP},
    {"DOWN", PAD_BUTTON_DOWN},   {"LEFT", PAD_BUTTON_LEFT}, {"RIGHT", PAD_BUTTON_RIGHT},
};

static int parse_buttons(const char *text, u16 *out) {
    const char *cursor = text;
    *out = 0;
    while (*cursor != '\0') {
        size_t length = strcspn(cursor, "+"), i;
        for (i = 0; i < sizeof(button_names) / sizeof(button_names[0]); i++) {
            if (strlen(button_names[i].name) == length && strncmp(cursor, button_names[i].name, length) == 0) {
                *out |= button_names[i].bit;
                break;
            }
        }
        if (i == sizeof(button_names) / sizeof(button_names[0])) {
            return 0;
        }
        cursor += length + (cursor[length] == '+');
    }
    return *out != 0;
}

int skies_autopilot_open(const char *path) {
    FILE *file = fopen(path, "r");
    char line[512];
    unsigned int number = 0;
    size_t capacity = 0;
    if (file == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--autopilot: cannot read %s", path);
        return 0;
    }
    while (fgets(line, sizeof(line), file) != NULL) {
        char command[16], first[256];
        float a, b, c, d;
        unsigned int n;
        int fields;
        Step step;
        char *hash = strchr(line, '#');
        number++;
        if (hash != NULL) {
            *hash = '\0';
        }
        if (sscanf(line, "%15s", command) != 1) {
            continue;
        }
        memset(&step, 0, sizeof(step));
        step.line = number;
        if (strcmp(command, "at") == 0 && sscanf(line, "%*s %u", &n) == 1) {
            step.kind = STEP_AT;
            step.frames = n;
        } else if (strcmp(command, "sailto") == 0 && (fields = sscanf(line, "%*s %f %f %f %f", &a, &b, &c, &d)) >= 2) {
            step.kind = STEP_SAILTO;
            step.x = a;
            step.z = b;
            step.radius = fields >= 3 ? c : 40.0f;
            step.y = fields == 4 ? d : NAN;
        } else if (strcmp(command, "walkto") == 0 && (fields = sscanf(line, "%*s %f %f %f %f", &a, &b, &c, &d)) >= 2) {
            step.kind = STEP_WALKTO;
            step.x = a;
            step.z = b;
            step.radius = fields >= 3 ? c : 8.0f;
            step.y = fields == 4 ? d : NAV_SPACING;
        } else if (strcmp(command, "navprobe") == 0 && sscanf(line, "%*s %f %f %f", &a, &b, &c) == 3) {
            step.kind = STEP_NAVPROBE;
            step.x = a;
            step.z = b;
            step.y = c;
        } else if (strcmp(command, "navmap") == 0 && (fields = sscanf(line, "%*s %255s %f %f", first, &a, &b)) >= 1) {
            step.kind = STEP_NAVMAP;
            step.path = malloc(strlen(first) + 1);
            if (step.path != NULL) {
                memcpy(step.path, first, strlen(first) + 1);
            }
            step.radius = fields >= 2 ? a : 400.0f;
            step.y = fields == 3 ? b : NAV_SPACING;
        } else if (strcmp(command, "skyto") == 0 && (fields = sscanf(line, "%*s %f %f %f %f", &a, &b, &c, &d)) >= 2) {
            step.kind = STEP_SKYTO;
            step.x = a;
            step.z = b;
            step.radius = fields >= 3 ? c : 40.0f;
            step.y = fields == 4 ? d : NAN;
        } else if (strcmp(command, "skymap") == 0 &&
                   (fields = sscanf(line, "%*s %255s %f %f %f", first, &a, &b, &c)) >= 1) {
            step.kind = STEP_SKYMAP;
            step.path = malloc(strlen(first) + 1);
            if (step.path != NULL) {
                memcpy(step.path, first, strlen(first) + 1);
            }
            step.radius = fields >= 2 ? a : 1500.0f;
            step.x = fields >= 3 ? b : 20.0f;
            step.y = fields >= 4 ? c : NAN;
        } else if (strcmp(command, "goto") == 0 && (fields = sscanf(line, "%*s %f %f %f", &a, &b, &c)) >= 2) {
            step.kind = STEP_GOTO;
            step.x = a;
            step.z = b;
            step.radius = fields == 3 ? c : 8.0f;
        } else if (strcmp(command, "face") == 0 && sscanf(line, "%*s %u", &n) == 1) {
            step.kind = STEP_FACE;
            step.x = PI_F / 2.0f - (float)(n & 0xFFFF) * (2.0f * PI_F / 65536.0f);
        } else if (strcmp(command, "press") == 0 && (fields = sscanf(line, "%*s %63s %u", first, &n)) >= 1 &&
                   parse_buttons(first, &step.buttons)) {
            step.kind = STEP_PRESS;
            step.frames = fields == 2 ? n : 4;
            step.walk = strstr(line, " walk") != NULL;
        } else if (strcmp(command, "mash") == 0 && sscanf(line, "%*s %63s %u", first, &n) == 2 &&
                   parse_buttons(first, &step.buttons)) {
            step.kind = STEP_MASH;
            step.frames = n;
        } else if (strcmp(command, "hold") == 0 && sscanf(line, "%*s %63s %f %f %u", first, &a, &b, &n) == 4 &&
                   (strcmp(first, "-") == 0 || parse_buttons(first, &step.buttons))) {
            step.kind = STEP_HOLD;
            step.stick_x = (s8)a;
            step.stick_y = (s8)b;
            step.frames = n;
        } else if ((strcmp(command, "roam") == 0 || strcmp(command, "sail") == 0) &&
                   sscanf(line, "%*s %u", &n) == 1) {
            step.kind = STEP_ROAM;
            step.frames = n;
            step.walk = command[0] == 's';
            step.guard = strstr(line, " guard") != NULL;
            step.y = NAN; /* sail: the altitude to keep, taken when control first comes */
        } else if (strcmp(command, "tour") == 0 && sscanf(line, "%*s %u %u", &n, &step.roam) == 2) {
            step.kind = STEP_TOUR;
            step.frames = n;
            step.y = NAN;
        } else if (strcmp(command, "turn") == 0 && sscanf(line, "%*s %255[^\n]", first) == 1) {
            step.kind = STEP_TURN;
            step.path = malloc(strlen(first) + 1);
            if (step.path != NULL) {
                memcpy(step.path, first, strlen(first) + 1);
            }
        } else if (strcmp(command, "queue") == 0 && sscanf(line, "%*s %u %255[^\n]", &n, first) == 2 && n < 4 &&
                   queue_count[n] < 64) {
            QueuedTurn *queued = &queues[n][queue_count[n]++];
            queued->keys = malloc(strlen(first) + 1);
            if (queued->keys != NULL) {
                memcpy(queued->keys, first, strlen(first) + 1);
            }
            queued->line = number;
            continue; /* not a step: cast plays it */
        } else if (strcmp(command, "revive") == 0 && sscanf(line, "%*s %u %255[^\n]", &n, first) == 2 && n < 4) {
            free(revive_keys[n]);
            revive_keys[n] = malloc(strlen(first) + 1);
            if (revive_keys[n] != NULL) {
                memcpy(revive_keys[n], first, strlen(first) + 1);
            }
            continue; /* not a step: cast plays it */
        } else if (strcmp(command, "attack-until") == 0 && sscanf(line, "%*s %u", &n) == 1) {
            attack_until = n;
            continue; /* not a step: cast reads it */
        } else if (strcmp(command, "cast") == 0 && sscanf(line, "%*s %u", &n) == 1) {
            step.kind = STEP_CAST;
            step.frames = n;
            step.loop = strstr(line, " loop") != NULL;
        } else if (strcmp(command, "wait") == 0 && sscanf(line, "%*s %u", &n) == 1) {
            step.kind = STEP_WAIT;
            step.frames = n;
        } else {
            skies_log(SKIES_LOG_ERROR, MODULE, "--autopilot: %s line %u: cannot read \"%s\"", path, number, command);
            fclose(file);
            return 0;
        }
        if (step_count == capacity) {
            capacity = capacity ? capacity * 2 : 64;
            steps = realloc(steps, capacity * sizeof(*steps));
        }
        steps[step_count++] = step;
    }
    fclose(file);
    active = step_count != 0;
    skies_log(SKIES_LOG_INFO, MODULE, "--autopilot: %zu steps from %s", step_count, path);
    return 1;
}

static int player_position(float *x, float *z) {
    float position[3];
    if (player_actor == NULL) {
        return 0;
    }
    memcpy(position, player_actor + 0x38, sizeof(position));
    *x = position[0];
    *z = position[2];
    return 1;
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

static void next_step(unsigned int frame) {
    step_next++;
    step_start = frame;
    best_distance = INFINITY;
    best_frame = frame;
    last_stick = last_last_stick = last_heading = NAN;
    route_count = -1;
    replans = 0;
    if (step_next == step_count) {
        float x = 0, z = 0;
        player_position(&x, &z);
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: done at %.1f %.1f", frame, x, z);
        active = 0;
    }
}

/* The way the player faces, as a world angle on the x/z plane: heading 0 faces +z,
 * and the heading grows clockwise (65536 to a turn; --trace-pos, Pirate Isle). */
static float player_facing(void) {
    int heading;
    memcpy(&heading, player_actor + 0x48, sizeof(heading));
    return wrap(PI_F / 2.0f - (float)(heading & 0xFFFF) * (2.0f * PI_F / 65536.0f));
}

/* Learns the stick-to-world turn from the way the player faces under a steady stick
 * (the facing answers the stick within a few frames, and the position lags it), then
 * returns the stick angle that faces the player towards the target. */
static float steer(float target) {
    float facing = player_facing();
    if (!isnan(last_stick) && !isnan(last_last_stick) && !isnan(last_heading) &&
        fabsf(wrap(last_stick - last_last_stick)) < 0.2f && fabsf(wrap(facing - last_heading)) < 0.03f) {
        float observed = wrap(facing + last_stick);
        turn = isnan(turn) ? observed : wrap(turn + 0.5f * wrap(observed - turn));
    }
    last_heading = facing;
    /* Until the turn is known, push the stick up and watch where the player faces. */
    return isnan(turn) ? PI_F / 2.0f : wrap(turn - target);
}

static void send_stick(PADStatus *pad, float stick) {
    last_last_stick = last_stick;
    last_stick = stick;
    pad->stickX = (s8)lrintf(127.0f * cosf(stick));
    pad->stickY = (s8)lrintf(127.0f * sinf(stick));
}

/* sailto's flying, towards tx, tz (and altitude y unless NAN): R or L to the altitude,
 * the stick's x to turn the ship in place, its y to fly once it points at the target.
 * Returns 1 when within radius at the altitude, -1 when it got no closer in 1800
 * frames, else 0. */
static int fly_toward(PADStatus *pad, unsigned int frame, float tx, float tz, float radius, float y) {
    float x, z, dx, dz, distance, error, position[3];
    int altitude_ok;
    if (!player_position(&x, &z)) {
        return 0;
    }
    dx = tx - x;
    dz = tz - z;
    distance = sqrtf(dx * dx + dz * dz);
    memcpy(position, player_actor + 0x38, sizeof(position));
    altitude_ok = isnan(y) || fabsf(position[1] - y) < 4.0f;
    if (!altitude_ok) {
        if (position[1] < y) {
            pad->button |= PAD_TRIGGER_R;
            pad->triggerRight = 0xFF;
        } else {
            pad->button |= PAD_TRIGGER_L;
            pad->triggerLeft = 0xFF;
        }
    }
    if (distance <= radius && altitude_ok) {
        return 1;
    }
    if (player_control_locked != 0) { /* a message or scene: let it play */
        return 0;
    }
    error = wrap(atan2f(dz, dx) - player_facing());
    {
        /* Stick right turns the ship in place, its world angle growing (heading
         * falling) about 1.8 degrees a frame (Pirate Isle, 2026-10-09); forward
         * only once it points at the target. */
        float amount = fminf(1.0f, fabsf(error) / 0.5f);
        pad->stickX = (s8)lrintf(127.0f * amount * (error > 0 ? 1.0f : -1.0f));
        pad->stickY = fabsf(error) < 0.3f && distance > radius ? 127 : 0;
    }
    if (frame - best_frame > 1800 && distance > best_distance - 2.0f) {
        return -1;
    }
    if (distance < best_distance - 2.0f) {
        best_distance = distance;
        best_frame = frame;
    }
    return 0;
}

/* turn: the button the keys hold `elapsed` frames into the turn, or 0; sets *done past
 * the last key. */
static u16 turn_buttons(const char *keys, unsigned int elapsed, int *done) {
    char token[64];
    unsigned int at = 0;
    int used;
    *done = 0;
    while (sscanf(keys, "%63s%n", token, &used) == 1) {
        u16 buttons;
        keys += used;
        if (token[0] >= '0' && token[0] <= '9') {
            at += (unsigned int)strtoul(token, NULL, 10);
            continue;
        }
        if (!parse_buttons(token, &buttons)) {
            continue;
        }
        if (elapsed >= at && elapsed < at + 4) {
            return buttons;
        }
        at += TURN_SPACING;
    }
    *done = elapsed >= at;
    return 0;
}

/* A party member's command ring has come up for input since the last turn began. */
static int turn_ready(void) {
    return main_mode == 7 && ring_reset && command_ring_task != NULL && command_ring_task[0x19] == 3;
}

static void begin_turn(unsigned int frame) {
    turn_started = 1;
    turn_left_ring = 0;
    ring_reset = 0;
    turn_start = frame;
}

/* Plays a turn's keys: 0 while they play, 1 once they ran out, 2 when the next
 * member's ring came up first (an S-move or spell that takes no target needs no last
 * A, and that A would choose Attack for the next member). */
static int play_turn(unsigned int frame, const char *keys, PADStatus *pad) {
    int done;
    int ring_state = command_ring_task != NULL ? command_ring_task[0x19] : -1;
    if (ring_state != 3) {
        turn_left_ring = 1;
    } else if (turn_left_ring) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: turn ended %u frames in: the next ring is up", frame,
                  frame - turn_start);
        turn_started = 0;
        ring_reset = 1;
        return 2;
    }
    pad->button = turn_buttons(keys, frame - turn_start, &done);
    if (done) {
        turn_started = 0;
        return 1;
    }
    return 0;
}

/* The ring's cursor while it rests at its input state, or -1 (turning, or no ring). */
static int ring_cursor(void) {
    const RingTask *ring = (const RingTask *)command_ring_task;
    if (ring == NULL || ring->state != 3 || ring->menu == NULL) {
        return -1;
    }
    return ring->menu->selected;
}

static u16 guard_press(unsigned int frame, u16 button, unsigned int retry) {
    guard_held = button;
    guard_press_end = frame + 4;
    guard_next_try = frame + retry;
    return button;
}

/* An empty queue's Guard: LEFT once the ring's cursor rests (the ring opens on Attack),
 * then A once the cursor has moved off where it started; a dropped press is pressed
 * again. Fixed frames lost the press: in the Mt. Kazai boss battle (session 36, frame
 * 52949) Vyse's ring was still swinging in when LEFT and A came, both were dropped, the
 * ring never left its input state, and cast waited on it for 10,000 frames. The Dolphin
 * caster (tools/oracle/oracle.py, Caster.auto_buttons) presses the same way. */
static u16 guard_buttons(unsigned int frame) {
    int cursor = ring_cursor();
    if (frame < guard_press_end) {
        return guard_held;
    }
    if (frame < guard_next_try || cursor < 0) {
        return 0;
    }
    if (guard_stage == 0) {
        guard_first = cursor;
        guard_stage = 1;
        return guard_press(frame, PAD_BUTTON_LEFT, 20);
    }
    if (guard_stage == 1 && cursor == guard_first) {
        guard_stage = 0; /* the LEFT was dropped */
        return 0;
    }
    guard_stage = 2; /* on Guard: A, again if it was dropped */
    return guard_press(frame, PAD_BUTTON_A, 30);
}

/* An empty queue's Attack (attack-until): A once the ring's cursor rests (it opens on
 * Attack), then A on each target menu (ring state 4) until it closes; a dropped press is
 * pressed again. The Dolphin caster's attack (oracle.py, Caster.auto_buttons) presses
 * the same way, so the two games' turns go alike. */
static u16 attack_buttons(unsigned int frame) {
    int ring_state = command_ring_task != NULL ? command_ring_task[0x19] : -1;
    if (frame < guard_press_end) {
        return guard_held;
    }
    if (frame < guard_next_try) {
        return 0;
    }
    if (guard_stage == 0 && (ring_state == 4 || ring_state == 5)) {
        guard_stage = 1;
    }
    if (guard_stage == 0 && ring_cursor() >= 0) {
        return guard_press(frame, PAD_BUTTON_A, 20);
    }
    if (guard_stage == 1 && ring_state == 4) {
        return guard_press(frame, PAD_BUTTON_A, 20);
    }
    return 0;
}

/* The lowest party slot other than `slot` that is knocked out (HP 0) and not already being
 * revived, or -1; claims the one it returns. The party chooses every command of a round before
 * any is played, so a member another revive turn claimed in the last REVIVE_CLAIM frames (one
 * round's choosing) is left alone. A member's maximum above 999999 is the last battle's pointer
 * still showing (events.c's snapshot_members). */
#define REVIVE_CLAIM 900
static unsigned int revive_claimed[4]; /* the frame a revive turn chose each member, plus 1 */
static int knocked_out_ally(int slot, unsigned int frame) {
    for (int i = 0; i < 4; i++) {
        const SkiesBattleMember *member = battle_members[i];
        if (i != slot && member != NULL && member->hp_max > 0 && member->hp_max <= 999999 && member->hp <= 0 &&
            (revive_claimed[i] == 0 || frame - (revive_claimed[i] - 1) >= REVIVE_CLAIM)) {
            revive_claimed[i] = frame + 1;
            return i;
        }
    }
    return -1;
}

/* Which key moves the ally cursor from list place `cursor` toward place `target` the short way
 * round. battle_item_menu_task (slot_state.c, state 2) steps the cursor down the list on DOWN
 * (pad bit 4) and up on UP (bit 8), wrapping at both ends, when the list holds more than one
 * member. If a build moved it the other way, revive_flip (set below when presses do nothing) or
 * this function is the one place to change. */
static u16 revive_direction(int cursor, int target, int count) {
    int forward = (target - cursor + count) % count; /* DOWN presses to get there */
    int down = forward <= count - forward;
    if (revive_flip) {
        down = !down;
    }
    return down ? PAD_BUTTON_DOWN : PAD_BUTTON_UP;
}

/* A revive turn once its keys ran out: if the ally cursor is up, move it onto the knocked-out
 * member (cast_revive, a party slot; the list is battle_item_targets, the party slots present)
 * and press A; a press that is dropped is made again. 0 while the cursor is not up. */
static u16 revive_aim(unsigned int frame) {
    static int last_cursor = -1;
    const AllyMenu *menu = battle_item_menu->menu;
    int target = -1, cursor = menu->cursor;
    if (frame < guard_press_end) {
        return guard_held;
    }
    if (frame < guard_next_try) {
        return 0;
    }
    for (int i = 0; i < menu->count && i < 4; i++) {
        if (battle_item_targets[i] == cast_revive) {
            target = i;
        }
    }
    if (target < 0 || menu->count < 1) {
        return 0; /* the member is not on the list: nothing to aim at */
    }
    if (cursor == target) {
        last_cursor = -1;
        revive_stuck = 0;
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: cast: slot %d revives slot %d: A on list place %d", frame,
                  cast_slot, cast_revive, target);
        return guard_press(frame, PAD_BUTTON_A, 30);
    }
    if (cursor == last_cursor && ++revive_stuck >= 3) {
        revive_flip = !revive_flip; /* three presses and the cursor stayed: try the other way */
        revive_stuck = 0;
    } else if (cursor != last_cursor) {
        revive_stuck = 0;
    }
    last_cursor = cursor;
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: cast: slot %d revives slot %d: cursor on %d of %d, wants %d", frame,
              cast_slot, cast_revive, cursor, menu->count, target);
    return guard_press(frame, revive_direction(cursor, target, menu->count), 12);
}

/* A revive turn's keys, then the aim. The turn ends, as play_turn's does, when the next
 * member's ring is up; keys that were all dropped play again. */
static u16 revive_buttons(unsigned int frame, const char *keys) {
    int ring_state = command_ring_task != NULL ? command_ring_task[0x19] : -1;
    int done;
    u16 buttons;
    if (ring_state != 3) {
        turn_left_ring = 1;
    }
    buttons = turn_buttons(keys, frame - turn_start, &done);
    if (!done) {
        return buttons;
    }
    if (battle_item_menu != NULL && battle_item_menu->state == 2 && battle_item_menu->menu != NULL) {
        return revive_aim(frame);
    }
    if (ring_state == 3) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: cast: slot %d's revive %s", frame, cast_slot,
                  turn_left_ring ? "turn ended: the next ring is up" : "keys were dropped; again");
        turn_started = 0;
        ring_reset = 1;
    }
    return 0;
}

/* roam's pad for the frame `elapsed` frames into it: Guard or attack in a battle, A
 * every 40 frames without free control, else walk, the stick turning an eighth every 90
 * frames; with `ship`, R or L keep the altitude the ship had when control came (sail). */
static void roam_pad(Step *step, unsigned int elapsed, int ship, PADStatus *pad) {
    if (main_mode == 7 && step->guard) {
        /* The command ring opens on Attack; one step left is Guard (Shrine Island's
         * boss, 2026-10-09). LEFT, then A, 20 frames apart: a LEFT with no ring up
         * does nothing, and an A that lands first just attacks. */
        if (elapsed % 40 < 4) {
            pad->button = PAD_BUTTON_LEFT;
        } else if (elapsed % 40 >= 20 && elapsed % 40 < 24) {
            pad->button = PAD_BUTTON_A;
        }
    } else if (main_mode == 7) {
        if (elapsed % 20 < 4) {
            pad->button = PAD_BUTTON_A;
        }
    } else if (player_control_locked != 0) {
        /* no free control: a scene or a message; A moves it on */
        if (elapsed % 40 < 4) {
            pad->button = PAD_BUTTON_A;
        }
    } else {
        /* free control: walk, without A, so no save point or person is used */
        float angle = (float)((elapsed / 90) % 8) * (PI_F / 4.0f);
        pad->stickX = (s8)lrintf(127.0f * cosf(angle));
        pad->stickY = (s8)lrintf(127.0f * sinf(angle));
        if (ship && player_actor != NULL) {
            float position[3];
            memcpy(position, player_actor + 0x38, sizeof(position));
            if (isnan(step->y)) {
                step->y = position[1];
            }
            if (position[1] < step->y - 4.0f) {
                pad->button = PAD_TRIGGER_R;
                pad->triggerRight = 0xFF;
            } else if (position[1] > step->y + 4.0f) {
                pad->button = PAD_TRIGGER_L;
                pad->triggerLeft = 0xFF;
            }
        }
    }
}

/* --- tour: the map tour's step (tools/bot/maptour.py, docs/bot.md) --- */

#define TOUR_WINDOW 900       /* free frames a no-progress window spans */
#define TOUR_STILL 10.0f      /* within this of the window's first spot is no progress */
#define TOUR_HELD 1800        /* frames without control (outside a battle) worth a line */
#define TOUR_JUMP 50.0f       /* a move this long in a frame is a warp, not a step */

static unsigned int tour_control;        /* the frame free control first came, 0 before */
static unsigned int tour_free;           /* free frames since */
static unsigned int tour_window_free;    /* free frames in the current window */
static float tour_origin[2], tour_last[2];
static float tour_window_far;            /* farthest from the window's first spot */
static int tour_have_last;
static double tour_moved;                /* units walked or flown, warps left out */
static unsigned int tour_stills, tour_maps, tour_helds;
static unsigned int tour_held_from;      /* the frame the current stretch without control began */
static int tour_held_logged;
static int tour_number = -1, tour_word = -1, tour_letter = -1;

/* Free control off the title screen, which is map 299 in the field mode with a player
 * at 0, 0 (the explorer's first run began there, 2026-12-21). */
static int tour_free_control(void) {
    int number;
    memcpy(&number, party_route, sizeof(number));
    return skies_sense_free_control() && number != 299;
}

static void tour_where(float position[3]) {
    position[0] = position[1] = position[2] = 0.0f;
    if (player_actor != NULL) {
        memcpy(position, player_actor + 0x38, 3 * sizeof(float));
    }
}

static void tour_summary(unsigned int frame) {
    skies_log(SKIES_LOG_INFO, MODULE,
              "tour: done at frame %u: %u free frames of %u, moved %.0f units, %u maps after the first, "
              "%u no-progress windows, %u stretches without control",
              frame, tour_free, frame - tour_control, tour_moved, tour_maps, tour_stills, tour_helds);
}

/* One frame of the tour; 1 when the step is over. */
static int tour_pad(Step *step, unsigned int frame, unsigned int elapsed, PADStatus *pad) {
    int number, word, letter, free_now = tour_free_control();
    float position[3];
    if (tour_control == 0) {
        if (free_now) {
            tour_control = frame;
            tour_where(position);
            memcpy(&number, party_route, sizeof(number));
            memcpy(&word, party_route + 4, sizeof(word));
            letter = (signed char)party_route[8];
            tour_number = number;
            tour_word = word;
            tour_letter = letter;
            skies_log(SKIES_LOG_INFO, MODULE, "tour: free control at frame %u (%u frames after the step began), "
                      "map %d %d %c, %s at %.1f %.1f %.1f", frame, elapsed, number, word,
                      letter > ' ' && letter < 0x7F ? letter : '-', skies_events_on_ship() ? "the ship" : "on foot",
                      position[0], position[1], position[2]);
        } else if (elapsed >= step->frames) {
            int number_now;
            memcpy(&number_now, party_route, sizeof(number_now));
            skies_log(SKIES_LOG_WARNING, MODULE,
                      "tour: watchdog: no free control in %u frames (frame %u: main mode %d, control flag %d, "
                      "scheduler %s, dialog window %d, map %d, %s player)",
                      step->frames, frame, main_mode, player_control_locked,
                      task_index_limit == 0x7FFFFFFF ? "free" : "frozen", dialog_window_state, number_now,
                      player_actor != NULL ? "a" : "no");
            return 1;
        } else if (main_mode != 3 && main_mode != 9) {
            /* a scene or a message after the load: A as roam presses it. Not at the title,
             * where A would start a new game from a load that failed. */
            roam_pad(step, elapsed, 0, pad);
        }
        return 0;
    }

    elapsed = frame - tour_control;
    if (elapsed >= step->roam) {
        tour_summary(frame);
        return 1;
    }
    memcpy(&number, party_route, sizeof(number));
    memcpy(&word, party_route + 4, sizeof(word));
    letter = (signed char)party_route[8];
    if (number != tour_number || word != tour_word || letter != tour_letter) {
        tour_maps++;
        tour_number = number;
        tour_word = word;
        tour_letter = letter;
        tour_have_last = 0;
        skies_log(SKIES_LOG_INFO, MODULE, "tour: frame %u: map %d %d %c", frame, number, word,
                  letter > ' ' && letter < 0x7F ? letter : '-');
    }
    if (free_now) {
        if (tour_held_logged) {
            skies_log(SKIES_LOG_INFO, MODULE, "tour: frame %u: free control again", frame);
        }
        tour_held_from = 0;
        tour_held_logged = 0;
        tour_free++;
        tour_where(position);
        if (tour_have_last) {
            float dx = position[0] - tour_last[0], dz = position[2] - tour_last[1];
            float step_length = sqrtf(dx * dx + dz * dz);
            if (step_length < TOUR_JUMP) {
                tour_moved += step_length;
            }
        }
        tour_last[0] = position[0];
        tour_last[1] = position[2];
        tour_have_last = 1;
        if (tour_window_free == 0) {
            tour_origin[0] = position[0];
            tour_origin[1] = position[2];
            tour_window_far = 0.0f;
        } else {
            float dx = position[0] - tour_origin[0], dz = position[2] - tour_origin[1];
            float distance = sqrtf(dx * dx + dz * dz);
            if (distance > tour_window_far) {
                tour_window_far = distance;
            }
        }
        if (++tour_window_free == TOUR_WINDOW) {
            if (tour_window_far < TOUR_STILL) {
                tour_stills++;
                skies_log(SKIES_LOG_WARNING, MODULE,
                          "tour: watchdog: no progress: %u free frames to frame %u within %.1f units of %.1f %.1f",
                          TOUR_WINDOW, frame, tour_window_far, tour_origin[0], tour_origin[1]);
            }
            tour_window_free = 0;
        }
    } else {
        tour_have_last = 0;
        if (main_mode == 7) {
            tour_held_from = 0; /* a battle has its own pace */
        } else if (tour_held_from == 0) {
            tour_held_from = frame;
        } else if (!tour_held_logged && frame - tour_held_from >= TOUR_HELD) {
            tour_helds++;
            tour_held_logged = 1;
            skies_log(SKIES_LOG_WARNING, MODULE,
                      "tour: watchdog: no free control for %u frames from frame %u (main mode %d, control flag %d, "
                      "scheduler %s, dialog window %d)",
                      TOUR_HELD, tour_held_from, main_mode, player_control_locked,
                      task_index_limit == 0x7FFFFFFF ? "free" : "frozen", dialog_window_state);
        }
    }
    roam_pad(step, elapsed, skies_events_on_ship(), pad);
    return 0;
}

int skies_autopilot_pad(PADStatus *pad) {
    unsigned int frame = skies_vi_frames();
    {
        int ring_state = command_ring_task != NULL ? command_ring_task[0x19] : -1;
        if (main_mode != 7 || ring_state != 3) { /* the next member's ring passes 1, 2 */
            ring_reset = 1;
        }
    }
    for (;;) {
        Step *step;
        unsigned int elapsed;
        if (!active) {
            return 0;
        }
        step = &steps[step_next];
        elapsed = frame - step_start;
        if (step->kind != STEP_AT) {
            memset(pad, 0, sizeof(*pad));
            pad->err = PAD_ERR_NONE;
        }
        switch (step->kind) {
        case STEP_AT: /* until then, the controller (or --replay-pad) plays */
            if (frame >= step->frames) {
                next_step(frame);
                continue;
            }
            return 0;
        case STEP_WAIT:
            if (elapsed >= step->frames) {
                next_step(frame);
                continue;
            }
            return 1;
        case STEP_PRESS:
            if (elapsed >= 2 * step->frames) {
                next_step(frame);
                continue;
            }
            if (elapsed < step->frames) {
                pad->button = step->buttons;
                if (step->walk && player_actor != NULL && !isnan(turn)) {
                    float stick = wrap(turn - player_facing());
                    pad->stickX = (s8)lrintf(127.0f * cosf(stick));
                    pad->stickY = (s8)lrintf(127.0f * sinf(stick));
                }
            }
            return 1;
        case STEP_TURN: {
            const char *keys = step->path != NULL ? step->path : "";
            int result;
            if (!turn_started) {
                if (turn_ready()) {
                    begin_turn(frame);
                    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: turn (line %u) for slot %d: %s", frame, step->line,
                              battle_turn_slot, keys);
                }
                return 1;
            }
            result = play_turn(frame, keys, pad);
            if (result != 0) {
                next_step(frame);
                continue;
            }
            return 1;
        }
        case STEP_CAST: {
            static const char *keys;
            if (step->loop && main_mode != 7) {
                /* Between battles: a turn the battle's end cut short is over, and A moves a
                 * message or a choice on (its first option). */
                if (elapsed >= step->frames) {
                    next_step(frame);
                    continue;
                }
                turn_started = 0;
                ring_reset = 1;
                if (player_control_locked != 0 && elapsed % 40 < 4) {
                    pad->button = PAD_BUTTON_A;
                }
                return 1;
            }
            if (!turn_started) {
                if (elapsed >= step->frames) {
                    next_step(frame);
                    continue;
                }
                if (turn_ready()) {
                    int slot = battle_turn_slot;
                    begin_turn(frame);
                    cast_slot = slot;
                    cast_revive = slot >= 0 && slot < 4 && revive_keys[slot] != NULL ? knocked_out_ally(slot, frame) : -1;
                    if (step->loop && slot >= 0 && slot < 4 && queue_next[slot] >= queue_count[slot]) {
                        queue_next[slot] = 0;
                    }
                    cast_queued = cast_revive < 0 && slot >= 0 && slot < 4 && queue_next[slot] < queue_count[slot];
                    if (cast_revive >= 0) { /* a revive turn leaves the queue where it was */
                        keys = revive_keys[slot];
                        guard_next_try = guard_press_end = frame;
                        revive_stuck = 0;
                        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: cast: slot %d revives slot %d: %s", frame, slot,
                                  cast_revive, keys);
                    } else if (cast_queued) {
                        keys = queues[slot][queue_next[slot]].keys;
                        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: cast (line %u) for slot %d: %s", frame,
                                  queues[slot][queue_next[slot]].line, slot, keys);
                        queue_next[slot]++;
                    } else {
                        keys = NULL;
                        guard_stage = 0;
                        guard_next_try = guard_press_end = frame;
                        cast_attack = frame < attack_until;
                        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: cast: slot %d's queue is empty: %s", frame, slot,
                                  cast_attack ? "attack" : "guard");
                    }
                }
                return 1;
            }
            if (keys == NULL) { /* Guard (or Attack), until the next ring is up */
                int ring_state = command_ring_task != NULL ? command_ring_task[0x19] : -1;
                if (ring_state != 3) {
                    turn_left_ring = 1;
                } else if (turn_left_ring) {
                    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: turn ended %u frames in: the next ring is up",
                              frame, frame - turn_start);
                    turn_started = 0;
                    ring_reset = 1;
                    return 1;
                }
                pad->button = cast_attack ? attack_buttons(frame) : guard_buttons(frame);
                return 1;
            }
            if (cast_revive >= 0) { /* the keys, then the ally cursor */
                pad->button = revive_buttons(frame, keys);
                return 1;
            }
            if (play_turn(frame, keys, pad) == 1 && !turn_left_ring && command_ring_task != NULL &&
                command_ring_task[0x19] == 3) {
                /* Every key ran out with the ring still at input: they were all dropped
                 * (the ring was still turning). Play the same turn again. */
                skies_log(SKIES_LOG_INFO, MODULE, "frame %u: cast: slot %d's keys were dropped; again", frame,
                          cast_slot);
                if (cast_queued && cast_slot >= 0 && cast_slot < 4) {
                    queue_next[cast_slot]--;
                }
                ring_reset = 1;
            }
            return 1;
        }
        case STEP_ROAM:
            if (elapsed >= step->frames) {
                next_step(frame);
                continue;
            }
            roam_pad(step, elapsed, step->walk, pad);
            return 1;
        case STEP_TOUR:
            if (tour_pad(step, frame, elapsed, pad)) {
                next_step(frame);
                continue;
            }
            return 1;
        case STEP_HOLD:
            if (elapsed >= step->frames) {
                next_step(frame);
                continue;
            }
            pad->button = step->buttons;
            pad->stickX = step->stick_x;
            pad->stickY = step->stick_y;
            return 1;
        case STEP_MASH:
            if (elapsed >= step->frames) {
                next_step(frame);
                continue;
            }
            if (elapsed % MASH_EVERY < 4) {
                pad->button = step->buttons;
            }
            return 1;
        case STEP_NAVPROBE:
            if (player_actor == NULL) {
                return 1;
            }
            skies_nav_probe(step->x, step->z, step->y);
            next_step(frame);
            continue;
        case STEP_SKYMAP:
            if (player_actor == NULL) {
                return 1;
            }
            skies_sky_dump(step->path, step->radius, step->x, step->y);
            next_step(frame);
            continue;
        case STEP_NAVMAP:
            if (player_actor == NULL) {
                return 1;
            }
            skies_nav_dump(step->path, step->radius, step->y);
            next_step(frame);
            continue;
        case STEP_WALKTO: {
            float x, z, dx, dz, distance, tx, tz;
            if (!player_position(&x, &z)) {
                return 1;
            }
            dx = step->x - x;
            dz = step->z - z;
            distance = sqrtf(dx * dx + dz * dz);
            if (distance <= step->radius) {
                skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u reached %.1f %.1f", frame, step->line, x, z);
                next_step(frame);
                continue;
            }
            if (player_control_locked != 0) { /* a message or scene: let it play */
                return 1;
            }
            if (route_count < 0) {
                route_count = skies_nav_plan(step->x, step->z, step->radius, step->y, route, NAV_MAX);
                route_at = 0;
                best_distance = INFINITY;
                best_frame = frame;
                if (route_count <= 0) {
                    skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: line %u has no path from %.1f %.1f; autopilot off",
                              frame, step->line, x, z);
                    active = 0;
                    return 0;
                }
            }
            /* Progress is the nearest path point a little way on from the last; steer
             * at the first point NAV_AHEAD further on, so the walk follows the path's
             * middle without stopping at each point. */
            {
                int k, nearest = route_at;
                float best = INFINITY;
                for (k = route_at; k < route_count && k < route_at + 12; k++) {
                    float px = route[2 * k] - x, pz = route[2 * k + 1] - z, d = px * px + pz * pz;
                    if (d < best) {
                        best = d;
                        nearest = k;
                    }
                }
                if (nearest > route_at) {
                    route_at = nearest;
                    best_frame = frame;
                    if (route_at > 10) {
                        replans = 0; /* the replans that count are those in a row */
                    }
                }
                for (k = route_at; k < route_count - 1; k++) {
                    float px = route[2 * k] - x, pz = route[2 * k + 1] - z;
                    if (px * px + pz * pz >= NAV_AHEAD * NAV_AHEAD) {
                        break;
                    }
                }
                tx = k == route_count - 1 ? step->x : route[2 * k];
                tz = k == route_count - 1 ? step->z : route[2 * k + 1];
            }
            dx = tx - x;
            dz = tz - z;
            if (frame - best_frame > STUCK_FRAMES) {
                /* something the tests don't see, or the player slid off the path: plan
                 * again from here */
                if (++replans > NAV_REPLANS) {
                    skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: line %u stuck at %.1f %.1f; autopilot off", frame,
                              step->line, x, z);
                    active = 0;
                    return 0;
                }
                skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u stuck at %.1f %.1f; planning again", frame,
                          step->line, x, z);
                skies_nav_line(tx, tz);
                route_count = -1;
                return 1;
            }
            send_stick(pad, steer(atan2f(dz, dx)));
            return 1;
        }
        case STEP_SAILTO:
            switch (fly_toward(pad, frame, step->x, step->z, step->radius, step->y)) {
            case 1: {
                float x = 0, z = 0;
                player_position(&x, &z);
                skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u reached %.1f %.1f", frame, step->line, x, z);
                next_step(frame);
                continue;
            }
            case -1:
                skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: line %u no closer in 1800 frames; autopilot off", frame,
                          step->line);
                active = 0;
                return 0;
            default:
                return 1;
            }
        case STEP_SKYTO: {
            int last;
            if (player_actor == NULL) {
                return 1;
            }
            if (route_count < 0) {
                if (player_control_locked != 0) {
                    return 1;
                }
                route_count = skies_sky_plan(step->x, step->z, step->radius, step->y, SKY_SPACING, route, NAV_MAX);
                route_at = 0;
                best_distance = INFINITY;
                best_frame = frame;
                if (route_count <= 0) {
                    skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: line %u has no sky path; autopilot off", frame,
                              step->line);
                    active = 0;
                    return 0;
                }
            }
            last = route_at == route_count - 1;
            switch (fly_toward(pad, frame, route[2 * route_at], route[2 * route_at + 1],
                               last ? step->radius : SKY_CORNER, step->y)) {
            case 1:
                if (last) {
                    float x = 0, z = 0;
                    player_position(&x, &z);
                    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u reached %.1f %.1f", frame, step->line, x, z);
                    next_step(frame);
                    continue;
                }
                route_at++;
                best_distance = INFINITY;
                best_frame = frame;
                return 1;
            case -1:
                /* blocked by something the plan didn't see: plan again from here */
                if (++replans > NAV_REPLANS) {
                    skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: line %u stuck; autopilot off", frame, step->line);
                    active = 0;
                    return 0;
                }
                route_count = -1;
                return 1;
            default:
                return 1;
            }
        }
        case STEP_FACE:
            if (player_actor == NULL) {
                return 1;
            }
            if (elapsed >= FACE_FRAMES || fabsf(wrap(player_facing() - step->x)) < 0.15f) {
                if (elapsed >= FACE_FRAMES) {
                    skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: line %u faces %.0f degrees off", frame,
                              step->line, wrap(player_facing() - step->x) * 180.0f / PI_F);
                }
                next_step(frame);
                continue;
            }
            /* One-frame taps: the facing follows the stick at once, and a held stick
             * would walk the player off the spot the press needs. */
            if (elapsed % 3 == 2 && !isnan(last_stick)) {
                /* the tap two frames ago has turned the player: learn from it */
                float observed = wrap(player_facing() + last_stick);
                turn = isnan(turn) ? observed : wrap(turn + 0.5f * wrap(observed - turn));
            }
            if (elapsed % 3 == 0) {
                float stick = isnan(turn) ? PI_F / 2.0f : wrap(turn - step->x);
                pad->stickX = (s8)lrintf(127.0f * cosf(stick));
                pad->stickY = (s8)lrintf(127.0f * sinf(stick));
                last_stick = stick;
            }
            return 1;
        case STEP_GOTO: {
            float x, z, dx, dz, distance, stick;
            if (!player_position(&x, &z)) {
                return 1;
            }
            dx = step->x - x;
            dz = step->z - z;
            distance = sqrtf(dx * dx + dz * dz);
            if (distance <= step->radius) {
                skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u reached %.1f %.1f", frame, step->line, x, z);
                stuck_count = 0;
                next_step(frame);
                continue;
            }
            /* The game may have carried the player past this waypoint (a door's walk-in
             * and walk-out, recorded as the player's own steps): skip to a later
             * waypoint of the same run that is already reached. */
            {
                size_t ahead;
                for (ahead = step_next + 1; ahead < step_count && ahead <= step_next + LOOKAHEAD &&
                                            steps[ahead].kind == STEP_GOTO;
                     ahead++) {
                    float ax = steps[ahead].x - x, az = steps[ahead].z - z;
                    if (sqrtf(ax * ax + az * az) <= steps[ahead].radius) {
                        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: line %u already passed, at line %u", frame,
                                  step->line, steps[ahead].line);
                        step_next = ahead - 1;
                        next_step(frame);
                        break;
                    }
                }
                if (step_next != (size_t)(step - steps)) {
                    continue;
                }
            }
            if (distance < best_distance - 2.0f) {
                best_distance = distance;
                best_frame = frame;
            } else if (frame - best_frame > STUCK_FRAMES) {
                /* The game may have moved the player somewhere the session's own steps
                 * no longer lead (a door's walk-out ends elsewhere): try the next one. */
                if (++stuck_count >= STUCK_LIMIT) {
                    skies_log(SKIES_LOG_WARNING, MODULE,
                              "frame %u: line %u stuck at %.1f %.1f, %.1f from %.1f %.1f; autopilot off", frame,
                              step->line, x, z, distance, step->x, step->z);
                    active = 0;
                    return 0;
                }
                skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: line %u stuck at %.1f %.1f, %.1f from %.1f %.1f; skipped",
                          frame, step->line, x, z, distance, step->x, step->z);
                next_step(frame);
                continue;
            }
            stick = steer(atan2f(dz, dx));
            send_stick(pad, stick);
            return 1;
        }
        }
        return 0;
    }
}

/* --- The pilot's view (pilot.c): the autopilot's steering, shared so both learn the
 * camera the same way. Only one of them drives in a run. --- */

/* The stick angle that walks the player towards the world angle `target`. */
float skies_autopilot_steer(float target) {
    return steer(target);
}

void skies_autopilot_stick(PADStatus *pad, float stick) {
    send_stick(pad, stick);
}

/* The way the player faces, as a world angle. */
float skies_autopilot_facing(void) {
    return player_facing();
}

/* Learns that turn from a one-frame tap at `stick`, two frames on: the facing answers it. */
void skies_autopilot_learn(float stick) {
    float observed = wrap(player_facing() + stick);
    turn = isnan(turn) ? observed : wrap(turn + 0.5f * wrap(observed - turn));
}

/* The learned stick-to-world turn (NAN until the player has walked under a steady stick). */
float skies_autopilot_turn(void) {
    return turn;
}

/* sailto's flying (fly_toward): 1 within radius at altitude y (NAN: any), -1 no closer in
 * 1800 frames, else 0. */
int skies_autopilot_fly(PADStatus *pad, unsigned int frame, float tx, float tz, float radius, float y) {
    return fly_toward(pad, frame, tx, tz, radius, y);
}

/* Starts a new leg: forgets the progress fly_toward measures and the stick history. */
void skies_autopilot_leg(unsigned int frame) {
    best_distance = INFINITY;
    best_frame = frame;
    last_stick = last_last_stick = last_heading = NAN;
}
