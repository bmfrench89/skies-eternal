/*
 * --live-battles: the prototype of live battles, the real-time battle mode
 * (the development notes, "The prototype"; docs/live-battles.md says how to
 * play it and what it found).
 *
 * The classic battle plays a round as: everyone chooses (phase 1), the order is built
 * and the enemies choose (phase 2), then each slot in the order acts (phases 3 to 5),
 * then the upkeep (phase 6). Live battles keep every action's own code and change only
 * when actions happen:
 *
 * - Battle time is counted in the battle's steps (30 a second), never the clock, so a
 *   recorded session replays exactly. A round is `round` seconds of it; at its end the
 *   bell rings at the next moment no action is playing, and the classic upkeep runs as
 *   it is (Spirit, regeneration, statuses and countdowns age a round).
 * - Every combatant has a readiness meter that fills once a round at average Quick,
 *   faster or slower by its Quick against the fight's average (held to 0.6 to 1.6).
 *   A full meter is an enemy's turn: its script chooses (battle_enemy_choose), it winds
 *   up for a moment (a banner says what and at whom), then acts. An ally's is a classic
 *   Attack on the leader's target or the nearest enemy. The leader's is one command
 *   charge, which the command ring spends.
 * - The live scheduler takes the place of phases 1 and 2: it is phase 2 for as long as
 *   nothing is acting. An action is an order of one (battle_action_start) played by the
 *   classic phases 3 to 5; the upkeep that phase 5 then asks for is turned back unless
 *   the bell is due. Actions play one at a time: the classic code has one acting slot
 *   (acting_battle_slot, which the hit chain reads) and a hand-shake in phase 3 that readies
 *   everyone else to be hit, so one action at a time is what it can do without an
 *   action context (the design's question 2).
 * - Weapon attacks (the leader's strikes, the allies' attacks, the enemies' basic
 *   attacks) are live: battle time runs while they play, the follow camera stays, and
 *   the leader keeps moving unless the action is theirs or aimed at them. Everything
 *   else (magic, S-moves, items, enemy specials) is a scene action: battle time stops
 *   and the game's own cameras play it.
 * - The leader moves freely with the stick on the board's area, blocked by the walls, the
 *   stage's blocked cells and the other pieces' bodies, and their piece follows them
 *   cell by cell underneath, so the enemies' pathing and every move with an area find
 *   them where they stand. A strikes the locked target when it is in reach: a classic
 *   Attack that swings from where the leader stands (battle_strike_in_place), its damage scaled
 *   to the share of a round a strike takes (skies_live_battle_hit). R guards (the guard
 *   bit, so the game halves the hit); pressed just before a hit lands, it is a timed
 *   guard and the leader counters (skies_live_battle_counter). X opens the classic ring
 *   for the leader while battle time crawls; the D-pad changes the leader; L moves the
 *   lock.
 *
 * Nothing here runs without --live-battles: every hook returns at once and the battle
 * plays as retail does. With it, the hooks are the only way in: the battle's state is
 * reached through battle_access.h, and the random numbers here are the mode's own, so
 * the battle's RNG is drawn only by the game's own code.
 *
 * SKIES_LIVE holds the tunables, `name=value` separated by commas (docs/live-battles.md).
 */

#include "live_battle.h"
#include "slow_time.h"

#include "platform.h"

#include "../../game/include/battle_access.h"

#include <dolphin/pad.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::live"
#define STEPS_PER_SECOND 30.0f
#define PI 3.14159265f
#define TURN 65536.0f

/* --- tunables (SKIES_LIVE) --- */

static struct {
    float round;            /* seconds of battle time a round lasts */
    float ring_scale;       /* battle speed while the ring is open */
    int slow;               /* the fight itself slows too (slow_time.c); 0 only its clock does, as the first cuts did */
    int ring_mid_swing;     /* the ring opens over other fighters' swings; 0 waits for them to end */
    int ring_over_effects;  /* and while their blows' effect files are still loaded; 0 waits for those to be let go */
    float leader_bonus;     /* a leader striking without pause does this many classic attacks a round */
    float strike_seconds;   /* what a strike takes, until the first one is measured */
    float run_speed;        /* units a step at full stick */
    float guard_speed;      /* units a step while guarding */
    float body;             /* the leader's radius, units */
    float guard_window;     /* steps before a hit a guard press counts as timed, at no counter chance */
    float guard_window_per_chance; /* more steps per point of counter chance */
    float windup_attack;    /* seconds an enemy's basic attack winds up */
    float windup_special;   /* and anything else */
    float quick_min;
    float quick_max;
    float start_spread;     /* readiness at the start of a normal battle: 0 to this */
    float cam_distance;
    float cam_height;
    float cam_look_height;
    float cam_target_weight; /* how far towards the target the camera looks */
    float cam_turn;          /* how fast the camera turns behind the leader, 0 to 1 a step */
    float cam_ease;          /* how fast the eye follows, 0 to 1 a step */
    float cam_orbit;         /* radians a step at full C stick */
    int ring_camera;         /* while the ring is open: 0 the game's close-up of the leader, 1 pulled back behind them */
    float ring_cam_near;     /* how far behind the leader that is at least, units */
    float ring_cam_far;      /* and at most, however far apart the fighters stand */
    float ring_cam_side;     /* how far round from straight behind, radians, so the leader doesn't hide the target */
    float ring_cam_rise;     /* its height for each unit it stands back */
    float ring_cam_shift;    /* how far to the left it stands, units, so the ring covers nobody; more or less when someone would be cut off */
    float aspect;
    int flip_x;              /* stick right moves the other way on screen */
    int yaw_sign;            /* -1 turns the models the other way */
    int yaw_offset;          /* added to the models' facing, in 16-bit turns */
    int walk_motion;         /* drive the walk motion while moving */
    int move_during_actions; /* the leader moves while others act */
    int ring_needs_charge;
    int auto_lock;           /* the lock moves to the nearest enemy when its target falls */
    int log;                 /* log every action, bell and hit */
    int autoplay;            /* the leader plays themself: walks to the lock and strikes (for unattended runs) */
    int autoplay_ring;       /* and opens the ring when charged, once every this many rounds (0 never; the autopilot's cast plays it) */
    int autoplay_guard;      /* and guards hits aimed at them: 1 holds R, 2 presses it again and again (timed) */
    int light_hits;          /* weapon blows are light hits (stage A2); 0 plays them as classic attacks */
    float strike_recovery;   /* steps after a light hit's hit frame before the attacker is free */
    float light_timeout;     /* frames a swing may take before the mode stops waiting for it */
    int light_fallback;      /* land a light hit whose swing played through its hit frame with no hit event */
    float light_steps;       /* a light hit's length in steps, until one is measured */
    int ally_fight;          /* allies close with their target and strike continuously */
    int enemy_walk;          /* an enemy's plain attack walks into reach */
    float enemy_reach_seconds; /* and plays the classic attack if it is not in reach by then */
    float ai_speed;          /* units a step an ally or enemy walks */
    int from;                /* battles set up before this frame stay classic (to replay a session to a later battle) */
    float flinch_gap;        /* steps after a flinch before a light blow flinches that target again */
    float stagger_steps;     /* steps a flinching or staggered fighter neither walks nor swings */
    float hit_frame;         /* frames into motion 5 its blow lands, until a hit event measures it */
    float hit_frame_2;       /* and into motion 6 */
    float hit_margin;        /* frames past the hit frame the mode waits for the hit event before landing it */
    int tail_cut;            /* a party member's next swing cuts the rest of its last (the character switched to its idle event) */
    int quiet_hits;          /* a light blow on a busy target skips the game's reaction */
    float hold_cap;          /* frames a hit reaction may wait for its striker's action to end */
    float settle_frames;     /* frames an idle character may keep its ready byte clear in phase 5 */
    int hud;                 /* the SP gauge and status boxes stay up during actions: 1 the leader's box, 2 all four */
    float hud_scale;         /* the kept boxes' size (with --widescreen): 1 as the ring draws them, 0.5 half */
} tune = {
    8.0f, 0.1f, 1, 1, 0, 1.5f, 1.2f, 1.6f, 0.7f, 7.0f, 5.0f, 0.1f, 0.6f, 1.4f, 0.6f, 1.6f, 0.6f,
    48.0f, 26.0f, 10.0f, 0.4f, 0.06f, 0.18f, 0.05f, 1, 62.0f, 150.0f, 0.35f, 0.7f, 8.0f, 4.0f / 3.0f,
    0, 1, 0, 1, 1, 1, 1, 1, 0, 0, 2,
    1, 8.0f, 90.0f, 1, 20.0f, 1, 1, 4.0f, 1.2f, 0,
    45.0f, 15.0f, 23.0f, 43.0f, 6.0f, 1, 1, 60.0f, 12.0f,
    0, 0.5f,
};

static int set_tunable(const char *name, const char *value) {
    static const struct {
        const char *name;
        float *f;
        int *i;
    } table[] = {
        {"round", &tune.round, 0},
        {"ring_scale", &tune.ring_scale, 0},
        {"slow", 0, &tune.slow},
        {"ring_mid_swing", 0, &tune.ring_mid_swing},
        {"ring_over_effects", 0, &tune.ring_over_effects},
        {"leader_bonus", &tune.leader_bonus, 0},
        {"strike_seconds", &tune.strike_seconds, 0},
        {"run_speed", &tune.run_speed, 0},
        {"guard_speed", &tune.guard_speed, 0},
        {"body", &tune.body, 0},
        {"guard_window", &tune.guard_window, 0},
        {"guard_window_per_chance", &tune.guard_window_per_chance, 0},
        {"windup_attack", &tune.windup_attack, 0},
        {"windup_special", &tune.windup_special, 0},
        {"quick_min", &tune.quick_min, 0},
        {"quick_max", &tune.quick_max, 0},
        {"start_spread", &tune.start_spread, 0},
        {"cam_distance", &tune.cam_distance, 0},
        {"cam_height", &tune.cam_height, 0},
        {"cam_look_height", &tune.cam_look_height, 0},
        {"cam_target_weight", &tune.cam_target_weight, 0},
        {"cam_turn", &tune.cam_turn, 0},
        {"cam_ease", &tune.cam_ease, 0},
        {"cam_orbit", &tune.cam_orbit, 0},
        {"ring_camera", 0, &tune.ring_camera},
        {"ring_cam_near", &tune.ring_cam_near, 0},
        {"ring_cam_far", &tune.ring_cam_far, 0},
        {"ring_cam_side", &tune.ring_cam_side, 0},
        {"ring_cam_rise", &tune.ring_cam_rise, 0},
        {"ring_cam_shift", &tune.ring_cam_shift, 0},
        {"aspect", &tune.aspect, 0},
        {"flip_x", 0, &tune.flip_x},
        {"yaw_sign", 0, &tune.yaw_sign},
        {"yaw_offset", 0, &tune.yaw_offset},
        {"walk_motion", 0, &tune.walk_motion},
        {"move_during_actions", 0, &tune.move_during_actions},
        {"ring_needs_charge", 0, &tune.ring_needs_charge},
        {"auto_lock", 0, &tune.auto_lock},
        {"log", 0, &tune.log},
        {"autoplay", 0, &tune.autoplay},
        {"autoplay_ring", 0, &tune.autoplay_ring},
        {"autoplay_guard", 0, &tune.autoplay_guard},
        {"light_hits", 0, &tune.light_hits},
        {"strike_recovery", &tune.strike_recovery, 0},
        {"light_timeout", &tune.light_timeout, 0},
        {"light_fallback", 0, &tune.light_fallback},
        {"light_steps", &tune.light_steps, 0},
        {"ally_fight", 0, &tune.ally_fight},
        {"enemy_walk", 0, &tune.enemy_walk},
        {"enemy_reach_seconds", &tune.enemy_reach_seconds, 0},
        {"ai_speed", &tune.ai_speed, 0},
        {"from", 0, &tune.from},
        {"flinch_gap", &tune.flinch_gap, 0},
        {"stagger_steps", &tune.stagger_steps, 0},
        {"hit_frame", &tune.hit_frame, 0},
        {"hit_frame_2", &tune.hit_frame_2, 0},
        {"hit_margin", &tune.hit_margin, 0},
        {"tail_cut", 0, &tune.tail_cut},
        {"quiet_hits", 0, &tune.quiet_hits},
        {"hold_cap", &tune.hold_cap, 0},
        {"settle_frames", &tune.settle_frames, 0},
        {"hud", 0, &tune.hud},
        {"hud_scale", &tune.hud_scale, 0},
    };
    size_t i;

    for (i = 0; i < sizeof(table) / sizeof(table[0]); i++) {
        if (strcmp(table[i].name, name) == 0) {
            if (table[i].f != 0) {
                *table[i].f = (float)atof(value);
            } else {
                *table[i].i = atoi(value);
            }
            return 1;
        }
    }
    return 0;
}

static void read_tunables(void) {
    const char *env = getenv("SKIES_LIVE");
    const char *start = env;
    char item[128];

    if (env == NULL) {
        return;
    }
    while (*start != '\0') {
        const char *end = strchr(start, ',');
        size_t length = end != NULL ? (size_t)(end - start) : strlen(start);
        char *equals;

        if (length >= sizeof(item)) {
            length = sizeof(item) - 1;
        }
        memcpy(item, start, length);
        item[length] = '\0';
        equals = strchr(item, '=');
        if (equals == NULL || (*equals = '\0', !set_tunable(item, equals + 1))) {
            skies_log(SKIES_LOG_WARNING, MODULE, "SKIES_LIVE: ignored %s", item);
        }
        if (end == NULL) {
            break;
        }
        start = end + 1;
    }
}

/* --- state --- */

typedef struct Action {
    int slot;
    int cls;
} Action;

#define QUEUE_SIZE 16

static int enabled;
static int wanted; /* from the next battle set up */

#include "../savestate/kept_begin.h" /* save states keep the fight */
static int armed;       /* a battle has been set up since --live-battles was given */
static int started;     /* the scheduler has taken over this battle */
static float clock_steps;
static float round_steps_done;
static int bells;
static int in_bell;     /* the classic upkeep is running as the bell */
static int head_start;  /* until the first bell: 0 none, 1 the party's, 2 the enemies' */
static float readiness[BATTLE_SLOTS];
static int charge[BATTLE_PARTY_SLOTS];
static int queued[BATTLE_SLOTS];
static float windup_left[BATTLE_SLOTS];
static float windup_total[BATTLE_SLOTS];
static Action queue[QUEUE_SIZE];
static int queue_length;
static Action running;
static float running_since;
static int running_target;
static float strike_steps;
static float strike_steps_total; /* the strikes measured this battle, for their mean */
static int strikes_measured;

static int leader;
static int lock = -1;
/* Where each combatant the mode moves stands: the leader, and with light hits the allies
 * and enemies walking into reach. `synced` is 0 when the model may have moved without us
 * (a classic action places models on their cells), so the next step starts from the
 * model. */
typedef struct Walker {
    float x;
    float z;
    int yaw;
    int walking;
    int synced;
} Walker;

static Walker walk[BATTLE_SLOTS];

/* A light hit (the development notes, "Light hits"): one swing played outside
 * the classic phases, rolled when its hit event reaches the target. */
typedef struct Light {
    int phase;       /* 0 free, 1 swinging (until strike_recovery after its hit), 2 free while the
                      * rest of the motion plays (the next swing replaces it, and continues the chain) */
    int target;
    int motion;      /* 5, or 6 for the chain's finisher */
    int combo;       /* its place in the chain: 0 and 1 the first swing, 2 the finisher */
    int landed;      /* its blow has landed (by its hit event, or by the mode on its hit frame) */
    int by_mode;     /* landed by the mode: a late hit event of the same swing is swallowed */
    int cut;         /* a whole blow cut it */
    int reset;       /* the record was put back to idle so the same motion can start again */
    float reset_at;
    float played;    /* when the character began playing it (stage 2), -1 not yet */
    float begun_steps; /* the clock step it began, for the hit's measured length */
    float free_at;   /* the clock step the attacker is free: strike_recovery after the hit */
    int counter;     /* a counter: its result is already waiting on the target */
    int chain;       /* A pressed during the swing: the second swing follows */
    int status;      /* a weapon status kept for this hit, applied when the swing is up */
    int stage;       /* 0 waiting for the character to be free, 1 asked for, 2 playing */
    float begun;     /* when the light hit began (since is when its swing was last asked for) */
    float since;
    float until;     /* the end of the recovery */
} Light;

static Light light[BATTLE_SLOTS];
static int intent[BATTLE_SLOTS];        /* an enemy's plain attack walking into reach: its target, or -1 */
static float intent_since[BATTLE_SLOTS];
static int owes_counter[BATTLE_SLOTS];  /* a slot that countered: who it swings back at, or -1 */
static int falling[BATTLE_SLOTS];       /* 1 the fall is asked for, 2 it is playing */
static float counter_carry[BATTLE_SLOTS];
static float light_total;               /* the party's light hits measured this battle */
static int light_measured;
static int light_hits_landed;
static int light_whiffs;
static int light_fallbacks;
static int light_counters;
static int light_drops;
static int light_flinches;
static int light_quiet;
static int light_staggers;
static int light_unwaits;    /* hit reactions released from waiting for their striker */
static float hit_learned[BATTLE_SLOTS][2]; /* frames into motion 5 (6) an enemy slot's hit event came, 0 unmeasured */
static float party_learned[6][2];          /* and a party member's, by character, kept from battle to battle */
#include "../savestate/kept_end.h"
/* Where each party member's blow lands in motion 5 and 6, in frames from when the
 * character starts playing the swing, as the second pass's deck runs measured them from
 * hit events (Enrique from the A2 runs); 0 unmeasured, hit_frame (hit_frame_2) then. */
static const float party_hit_frames[6][2] = {
    {22.0f, 42.0f}, /* Vyse */
    {21.0f, 51.0f}, /* Aika */
    {43.0f, 51.0f}, /* Fina */
    {0.0f, 0.0f},   /* Drachma */
    {17.0f, 67.0f}, /* Enrique (motion 6: its late hit event in the second pass's s35-sail runs) */
    {0.0f, 0.0f},   /* Gilder */
};
#include "../savestate/kept_begin.h"
static float last_flinch[BATTLE_SLOTS];    /* the clock step of a slot's last flinch or stagger */
static float stagger_until[BATTLE_SLOTS];
static unsigned int quiet_pending[BATTLE_SLOTS]; /* the frame (plus one) of a blow whose reaction is skipped */
static int victory_check;               /* a side may be gone: run phase 5 once when idle */

/* The landing in progress inside the game's hit event (skies_live_battle_event_begin). */
static struct {
    int active;
    int attacker;
    int target;
    float share;      /* the hit's share of a classic blow, 1 unscaled */
    int chance_before;
    int quiet;        /* the target carries on: the game's reaction is skipped */
} landing;
static int guard_set_by_us;
static float guard_pressed_at = -1000.0f;
static int timed_guard_attacker = -1;
static int timed_guards;
static int ring_open;
static int ring_top_frames;
static int ring_requested; /* X was pressed with a charge: the ring opens between actions */

static PADStatus pad_now;
static unsigned short buttons_previous;
static int drain;       /* wait for every button to be let go before reading presses */

static int camera_on;
static int camera_fresh = 1;
static float stage_eye[3];    /* the game's camera on the follow camera's last frame */
static unsigned camera_frame; /* ... and that frame */
#define CAMERA_HOLD 6u        /* frames the follow camera waits for the ring's */
static float cam_yaw;
static float cam_manual;
static float cam_raise;
static float cam_eye[3];
static float cam_look[3];
static int leader_free; /* the stick has the leader this step */

static int spirit_seen = -1;

/* The upkeep resets every command record (kind -1, target itself, move -1), so the
 * commands of those waiting to act are kept across the bell. */
static struct {
    int kind;
    int value;
    int target;
} kept[BATTLE_SLOTS];

static unsigned int rng_state = 0x5EED1E57u;

static LiveHud hud;

static unsigned waiting_since[BATTLE_SLOTS]; /* light_unwait: when a slot's reaction began to wait */
static unsigned unready_since[BATTLE_SLOTS]; /* light_settle: when a slot was first found unready */
#include "../savestate/kept_end.h"

static float rand01(void) {
    rng_state = rng_state * 1664525u + 1013904223u;
    return (float)((rng_state >> 8) & 0xFFFF) / 65536.0f;
}

static float round_steps(void) {
    return tune.round * STEPS_PER_SECOND;
}

/* Frames of the fight: those it sat out while the ring was open (slow_time.c) don't count. */
static unsigned int fight_frames(void) { return skies_vi_frames() - skies_slow_time_rested(); }

static void note(const char *message) {
    hud.message = message;
    hud.message_until = skies_vi_frames() + 45;
}

/* --- the public switch --- */

/* Save states (src/features/savestate): a state of a live battle is refused with the mode off. */
int skies_live_battle_enabled(void) { return enabled; }
int skies_live_battle_running(void) { return enabled && started && battle_running(); }

/*
 * skies_live_battle_enable (port; --live-battles, src/app/main.c).
 * Game: none.
 * In: SKIES_LIVE's tunables.
 * Out: none.
 * Side effects: turns the mode on or off for every battle from the next one set up; one under way
 *   goes on as it is.
 * Confirmed: prototype, 2026-11-16 (docs/live-battles.md).
 */
void skies_live_battle_enable(int on) {
    wanted = on;
    if (!on) {
        enabled = skies_live_battle_running(); /* until the next is set up */
        return;
    }
    enabled = 1;
    read_tunables();
    skies_log(SKIES_LOG_INFO, MODULE,
              "--live-battles: rounds of %.1f s, the ring at %.2f speed, strikes worth %.2f classic attacks a round",
              tune.round, tune.ring_scale, tune.leader_bonus);
}

/* The battle has been set up (battle_mode_state_machine state 3): the next phase loop is
 * a live one. */
void skies_live_battle_set_up(void) {
    enabled = wanted;
    if (!enabled) {
        armed = 0;
        started = 0;
        return;
    }
    if (skies_vi_frames() < (unsigned)tune.from) {
        armed = 0;
        started = 0;
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: a battle before from=%d stays classic", skies_vi_frames(),
                  tune.from);
        return;
    }
    armed = 1;
    started = 0;
    rng_state ^= skies_vi_frames() * 2654435761u; /* replays reach the battle on the same frame */
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: a live battle is set up", skies_vi_frames());
}

/* --- helpers --- */

static int is_enemy(int slot) {
    return slot >= BATTLE_PARTY_SLOTS;
}

static float distance_between(int a, int b) {
    float ax;
    float az;
    float bx;
    float bz;

    if (!battle_slot_position(a, &ax, &az) || !battle_slot_position(b, &bx, &bz)) {
        return 1e9f;
    }
    return sqrtf((ax - bx) * (ax - bx) + (az - bz) * (az - bz));
}

static int nearest_enemy(int from) {
    int best = -1;
    float best_distance = 1e9f;
    int slot;

    for (slot = BATTLE_PARTY_SLOTS; slot < BATTLE_SLOTS; slot++) {
        float d;

        if (!battle_slot_present(slot)) {
            continue;
        }
        d = distance_between(from, slot);
        if (d < best_distance) {
            best_distance = d;
            best = slot;
        }
    }
    return best;
}

static int able_party_member(int after, int direction) {
    int i;

    for (i = 1; i <= BATTLE_PARTY_SLOTS; i++) {
        int slot = (after + direction * i + BATTLE_PARTY_SLOTS * 2) % BATTLE_PARTY_SLOTS;

        if (battle_slot_able(slot)) {
            return slot;
        }
    }
    return -1;
}

static int yaw_towards(float dx, float dz) {
    float turn = atan2f(dx, dz) * (TURN / (2.0f * PI));

    return ((int)(turn * (float)tune.yaw_sign) + tune.yaw_offset) & 0xFFFF;
}

static void take_leader(int slot) {
    if (walk[leader].walking) {
        battle_slot_walk(leader, 0);
        walk[leader].walking = 0;
    }
    if (guard_set_by_us) {
        battle_slot_set_guard(leader, 0);
        guard_set_by_us = 0;
    }
    leader = slot;
    walk[leader].synced = 0;
    if (!battle_slot_position(slot, &walk[leader].x, &walk[leader].z)) {
        walk[leader].x = 0.0f;
        walk[leader].z = 30.0f;
    } else {
        walk[leader].synced = 1;
    }
    if (tune.log) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s leads", skies_vi_frames(), battle_slot_name(slot));
    }
}

/* --- the queue --- */

static void enqueue(int slot, int cls, int front) {
    int i;

    if (queued[slot] || queue_length >= QUEUE_SIZE) {
        return;
    }
    if (front) {
        for (i = queue_length; i > 0; i--) {
            queue[i] = queue[i - 1];
        }
        queue[0].slot = slot;
        queue[0].cls = cls;
    } else {
        queue[queue_length].slot = slot;
        queue[queue_length].cls = cls;
    }
    queue_length++;
    queued[slot] = 1;
}

/* Takes a slot's waiting action out of the queue. */
static void unqueue(int slot) {
    int i;
    int j = 0;

    for (i = 0; i < queue_length; i++) {
        if (queue[i].slot != slot) {
            queue[j++] = queue[i];
        }
    }
    queue_length = j;
    queued[slot] = 0;
}

static Action dequeue(void) {
    Action action = queue[0];
    int i;

    for (i = 1; i < queue_length; i++) {
        queue[i - 1] = queue[i];
    }
    queue_length--;
    queued[action.slot] = 0;
    return action;
}

/* Whether a slot has an action queued or playing other than a strike. A strike is free:
 * with strikes waiting their turn the leader nearly always has one queued, and the
 * leader's readiness, skipped while it was, stopped at 0.62 and never charged the ring
 * (the deck run, 2026-11-16). */
static int busy_with_turn(int slot) {
    int i;

    if (running.slot == slot && running.cls != LIVE_CLASS_STRIKE) {
        return 1;
    }
    for (i = 0; i < queue_length; i++) {
        if (queue[i].slot == slot && queue[i].cls != LIVE_CLASS_STRIKE) {
            return 1;
        }
    }
    return 0;
}

static const char *class_name(int cls) {
    switch (cls) {
    case LIVE_CLASS_STRIKE:
        return "strike";
    case LIVE_CLASS_ATTACK:
        return "attack";
    case LIVE_CLASS_SCENE:
        return "scene";
    }
    return "";
}

/* Starts the next queued action as an order of one, through the classic phases 3 to 5. */
static int start_next_action(void) {
    while (queue_length > 0) {
        Action action = dequeue();
        int slot = action.slot;
        int kind;

        if (!battle_slot_present(slot)) {
            continue;
        }
        if (slot < BATTLE_PARTY_SLOTS && !battle_slot_able(slot)) {
            continue;
        }
        if (action.cls == LIVE_CLASS_STRIKE || (slot < BATTLE_PARTY_SLOTS && slot != leader &&
                                                action.cls == LIVE_CLASS_ATTACK)) {
            /* A strike, or an ally on Fight: the classic Attack, at the leader's target or
             * the nearest enemy. */
            int target = action.cls == LIVE_CLASS_STRIKE ? lock : -1;

            if (target < 0 || !battle_slot_present(target)) {
                target = lock >= 0 && battle_slot_present(lock) ? lock : nearest_enemy(slot);
            }
            if (target < 0) {
                continue;
            }
            battle_command_set(slot, BATTLE_COMMAND_ATTACK, battle_command_value(slot), target);
            if (action.cls == LIVE_CLASS_STRIKE) {
                float x;
                float z;

                if (battle_slot_position(target, &x, &z)) {
                    walk[leader].yaw = yaw_towards(x - walk[leader].x, z - walk[leader].z);
                    battle_slot_place(leader, walk[leader].x, walk[leader].z, walk[leader].yaw);
                }
            }
        }
        kind = battle_command_kind(slot);
        if (tune.light_hits) {
            int other;

            /* What the light hits may leave behind that a classic action waits on: a
             * reaction that ended by itself (battle_slot_enable_actions), and swings whose
             * ends the idle event took over (battle_slot_settle_idle). */
            if (battle_slot_enable_actions(slot) && tune.log) {
                skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s may act again (its reaction had ended by itself)",
                          skies_vi_frames(), battle_slot_name(slot));
            }
            for (other = 0; other < BATTLE_SLOTS; other++) {
                if (battle_slot_present(other) && battle_slot_settle_idle(other) && tune.log >= 2) {
                    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s settled idle for the action",
                              skies_vi_frames(), battle_slot_name(other));
                }
            }
        }
        battle_action_prepare(slot);
        battle_action_start(slot);
        running = action;
        running_since = clock_steps;
        running_target = battle_command_target(slot);
        if (walk[leader].walking) {
            battle_slot_walk(leader, 0);
            walk[leader].walking = 0;
        }
        if (tune.log) {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s %s (kind %d, move %d) at %d", skies_vi_frames(),
                      battle_slot_name(slot), class_name(action.cls), kind, battle_command_value(slot),
                      running_target);
        }
        return 1;
    }
    return 0;
}

static void action_finished(void) {
    float took = clock_steps - running_since;

    if (running.cls == LIVE_CLASS_STRIKE && took > 6.0f) {
        /* The mean of this battle's strikes: one strike's own time swings with its target's
         * reaction (the weapon attack's state 14 waits out a longer one: 109 or 186 steps
         * on the deck), and a strike's worth should not swing with it. */
        strike_steps_total += took;
        strikes_measured++;
        strike_steps = strike_steps_total / (float)strikes_measured;
    }
    if (tune.log) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s's %s done after %.0f steps", skies_vi_frames(),
                  battle_slot_name(running.slot), class_name(running.cls), took);
    }
    running.cls = LIVE_CLASS_NONE;
    running.slot = -1;
    /* The models are where the action left them (it puts each on its cell's centre): carry
     * on from there. */
    {
        int slot;

        for (slot = 0; slot < BATTLE_SLOTS; slot++) {
            walk[slot].synced = 0;
            walk[slot].walking = 0;
        }
    }
}

/* --- readiness --- */

static float quick_rate(int slot, float average) {
    float rate;

    if (average <= 0.0f) {
        return 1.0f;
    }
    rate = (float)battle_slot_quick(slot) / average;
    if (rate < tune.quick_min) {
        rate = tune.quick_min;
    }
    if (rate > tune.quick_max) {
        rate = tune.quick_max;
    }
    return rate;
}

static void enemy_ready(int slot) {
    int kind = battle_enemy_choose(slot);

    readiness[slot] = 0.0f;
    switch (kind) {
    case BATTLE_COMMAND_NONE:
        return;
    case BATTLE_COMMAND_GUARD:
        /* As the order builder does for a guard: the bit, and no turn. */
        battle_slot_set_guard(slot, 1);
        return;
    case BATTLE_COMMAND_ATTACK:
        windup_total[slot] = tune.windup_attack * STEPS_PER_SECOND;
        break;
    default:
        windup_total[slot] = tune.windup_special * STEPS_PER_SECOND;
        break;
    }
    windup_left[slot] = windup_total[slot];
    if (tune.log) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s winds up %s (kind %d) at %d", skies_vi_frames(),
                  battle_slot_name(slot), battle_enemy_move_name(slot), kind, battle_command_target(slot));
    }
}

static void fill_readiness(float scale) {
    float total = 0.0f;
    int count = 0;
    float average;
    int slot;

    for (slot = 0; slot < BATTLE_SLOTS; slot++) {
        if (battle_slot_present(slot)) {
            total += (float)battle_slot_quick(slot);
            count++;
        }
    }
    average = count > 0 ? total / (float)count : 0.0f;
    for (slot = 0; slot < BATTLE_SLOTS; slot++) {
        float rate;

        if (!battle_slot_present(slot)) {
            readiness[slot] = 0.0f;
            windup_left[slot] = 0.0f;
            continue;
        }
        if (windup_left[slot] > 0.0f) {
            windup_left[slot] -= scale;
            if (windup_left[slot] <= 0.0f) {
                windup_left[slot] = 0.0f;
                if (battle_enemy_able(slot)) {
                    if (tune.light_hits && battle_command_kind(slot) == BATTLE_COMMAND_ATTACK) {
                        /* A plain attack is a light hit: the enemy walks into reach and swings. */
                        intent[slot] = battle_command_target(slot);
                        intent_since[slot] = clock_steps;
                    } else {
                        enqueue(slot, battle_command_kind(slot) == BATTLE_COMMAND_ATTACK ? LIVE_CLASS_ATTACK
                                                                                         : LIVE_CLASS_SCENE,
                                0);
                    }
                }
            }
            continue;
        }
        if (busy_with_turn(slot) || intent[slot] >= 0) {
            continue;
        }
        if (slot < BATTLE_PARTY_SLOTS ? !battle_slot_able(slot) : !battle_enemy_able(slot)) {
            continue;
        }
        rate = quick_rate(slot, average);
        if ((head_start == 1 && is_enemy(slot)) || (head_start == 2 && !is_enemy(slot))) {
            rate *= 0.5f;
        }
        if (readiness[slot] < 1.0f) {
            readiness[slot] += scale * rate / round_steps();
        }
        if (readiness[slot] < 1.0f) {
            continue;
        }
        readiness[slot] = 1.0f;
        if (is_enemy(slot)) {
            enemy_ready(slot);
        } else if (slot == leader) {
            charge[slot] = 1; /* held for the ring */
        } else if (tune.light_hits && tune.ally_fight) {
            charge[slot] = 1; /* an ally fights on its own; readiness only gates commands */
        } else {
            readiness[slot] = 0.0f;
            charge[slot] = 0;
            enqueue(slot, LIVE_CLASS_ATTACK, 0);
        }
    }
}

/* --- input --- */

static unsigned short buttons_now(void) {
    unsigned short buttons = pad_now.button;

    if (pad_now.triggerRight > 0x60) {
        buttons |= PAD_TRIGGER_R;
    }
    if (pad_now.triggerLeft > 0x60) {
        buttons |= PAD_TRIGGER_L;
    }
    return buttons;
}

static unsigned short pressed_now;
static unsigned short held_now;
static unsigned short pressed_resting; /* pressed while the fight sat ticks out, for its next step */
#include "../savestate/kept_begin.h"
static int auto_steer;  /* autoplay steers the leader along auto_dx, auto_dz this frame */
static float auto_dx;
static float auto_dz;
#include "../savestate/kept_end.h"

static void read_input(void) {
    held_now = buttons_now();
    if (drain) {
        if (held_now == 0) {
            drain = 0;
        }
        pressed_now = 0;
        buttons_previous = held_now;
        return;
    }
    pressed_now = held_now & ~buttons_previous;
    buttons_previous = held_now;
}

/* --- the leader --- */

static float stick(signed char value) {
    float v = (float)value / 72.0f;

    if (v > 1.0f) {
        v = 1.0f;
    }
    if (v < -1.0f) {
        v = -1.0f;
    }
    return v;
}

static int leader_engaged(void) {
    if (light[leader].phase != 0 || falling[leader] != 0) {
        return 1;
    }
    if (running.cls == LIVE_CLASS_NONE) {
        return 0;
    }
    if (running.cls == LIVE_CLASS_SCENE || !tune.move_during_actions) {
        return 1;
    }
    return running.slot == leader || running_target == leader;
}

static float body_of(int slot) {
    int size = battle_slot_size(slot);

    return tune.body * (float)(size > 1 ? size : 1);
}

/* Pushes the point out of every other piece's body. */
static void keep_apart(int mover, float *x, float *z) {
    int slot;

    for (slot = 0; slot < BATTLE_SLOTS; slot++) {
        float ox;
        float oz;
        float dx;
        float dz;
        float d;
        float reach;

        if (slot == mover || !battle_slot_present(slot) || !battle_slot_position(slot, &ox, &oz)) {
            continue;
        }
        reach = body_of(mover) + 6.0f * (float)battle_slot_size(slot);
        dx = *x - ox;
        dz = *z - oz;
        d = sqrtf(dx * dx + dz * dz);
        if (d >= reach) {
            continue;
        }
        if (d < 0.01f) {
            dx = 0.0f;
            dz = 1.0f;
            d = 1.0f;
        }
        *x = ox + dx / d * reach;
        *z = oz + dz / d * reach;
    }
}

static int cell_of(float coordinate) {
    return (int)floorf((coordinate + 82.5f) / 15.0f);
}

/* The corner cell of a slot's footprint with its centre at `coordinate`. */
static int corner_of(int slot, float coordinate) {
    int size = battle_slot_size(slot);

    return cell_of(coordinate - 7.5f * (float)(size > 1 ? size - 1 : 0));
}

static int walkable(int slot, float x, float z) {
    const float edge = 67.5f - body_of(slot);

    if (x < -edge || x > edge || z < -edge || z > edge) {
        return 0;
    }
    return !battle_board_cell_blocked(cell_of(x), cell_of(z));
}

static void stop_walking(int slot) {
    if (walk[slot].walking) {
        battle_slot_walk(slot, 0);
        walk[slot].walking = 0;
    }
}

/* Starts a slot's walk from where its model stands, when something else may have moved it. */
static void sync_walker(int slot) {
    if (!walk[slot].synced) {
        if (battle_slot_position(slot, &walk[slot].x, &walk[slot].z)) {
            walk[slot].synced = 1;
        }
    }
}

/* Where a step by (dx, dz) units takes a slot: the walls, the stage's blocked cells and the
 * other bodies stop it (sliding along an edge). Returns 0 when it cannot move at all. Only reads. */
static int step_place(int slot, float dx, float dz, float *to_x, float *to_z) {
    const Walker *w = &walk[slot];
    float nx;
    float nz;

    nx = w->x + dx;
    nz = w->z + dz;
    if (!walkable(slot, nx, nz)) {
        /* Slide along the edge: keep whichever half of the step is free. */
        if (walkable(slot, nx, w->z)) {
            nz = w->z;
        } else if (walkable(slot, w->x, nz)) {
            nx = w->x;
        } else {
            nx = w->x;
            nz = w->z;
        }
    }
    keep_apart(slot, &nx, &nz);
    if (!walkable(slot, nx, nz) || (fabsf(nx - w->x) < 0.01f && fabsf(nz - w->z) < 0.01f)) {
        return 0;
    }
    *to_x = nx;
    *to_z = nz;
    return 1;
}

/* One step of a walk (step_place): the piece follows the model cell by cell, so
 * the board, the enemies' paths and reach see the slot where it stands, and the walk
 * motion plays. Returns 0 when it could not move at all. */
static int step_slot(int slot, float dx, float dz) {
    Walker *w = &walk[slot];
    float nx;
    float nz;

    sync_walker(slot);
    if (!step_place(slot, dx, dz, &nx, &nz)) {
        return 0;
    }
    w->x = nx;
    w->z = nz;
    w->yaw = yaw_towards(dx, dz);
    battle_board_move_piece(slot, corner_of(slot, w->x), corner_of(slot, w->z)); /* a cell another body covers waits */
    battle_slot_place(slot, w->x, w->z, w->yaw);
    if (tune.walk_motion && !w->walking) {
        battle_slot_walk(slot, 1);
        w->walking = 1;
    }
    return 1;
}

/* Turns a slot to face another, where it stands. */
static void face(int slot, int other) {
    float x;
    float z;

    sync_walker(slot);
    if (battle_slot_position(other, &x, &z)) {
        walk[slot].yaw = yaw_towards(x - walk[slot].x, z - walk[slot].z);
        battle_slot_place(slot, walk[slot].x, walk[slot].z, walk[slot].yaw);
    }
}

/* A step towards another slot at `speed`, for the allies and enemies walking into reach. */
static int step_towards(int slot, int other, float speed) {
    float x;
    float z;
    float dx;
    float dz;
    float d;

    sync_walker(slot);
    if (!battle_slot_position(other, &x, &z)) {
        return 0;
    }
    dx = x - walk[slot].x;
    dz = z - walk[slot].z;
    d = sqrtf(dx * dx + dz * dz);
    if (d < 0.01f) {
        return 0;
    }
    return step_slot(slot, dx / d * speed, dz / d * speed);
}

/* The step the stick at (stick_x, stick_y) asks of the leader, seen from the follow camera.
 * Returns 0 when it is let go, or the leader is staggered. Only reads. */
static int leader_step(signed char stick_x, signed char stick_y, float *dx, float *dz) {
    float sx = stick(stick_x);
    float sy = stick(stick_y);
    float magnitude;
    float fx = sinf(cam_yaw);
    float fz = cosf(cam_yaw);
    /* The camera's right: with the camera looking down -z (yaw 180 degrees) screen right is
     * +x. (fz, -fx), the first guess, was the mirror: stick right walked the leader to the
     * left of the screen in the deck run (2026-11-16). flip_x mirrors it back. */
    float rx = tune.flip_x ? fz : -fz;
    float rz = tune.flip_x ? -fx : fx;
    float speed = (held_now & PAD_TRIGGER_R) ? tune.guard_speed : tune.run_speed;

    if (auto_steer) {
        /* Autoplay steers in the world: fold its heading back into the stick. */
        sx = auto_dx * rx + auto_dz * rz;
        sy = auto_dx * fx + auto_dz * fz;
    } else if (tune.autoplay) {
        sx = 0.0f;
        sy = 0.0f;
    }
    magnitude = sqrtf(sx * sx + sy * sy);
    if (magnitude < 0.2f || clock_steps < stagger_until[leader]) {
        return 0;
    }
    if (magnitude > 1.0f) {
        sx /= magnitude;
        sy /= magnitude;
    }
    *dx = (rx * sx + fx * sy) * speed;
    *dz = (rz * sx + fz * sy) * speed;
    return 1;
}

static void move_leader(void) {
    float dx;
    float dz;

    leader_free = 1;
    if (!leader_step(pad_now.stickX, pad_now.stickY, &dx, &dz)) {
        stop_walking(leader);
        return;
    }
    step_slot(leader, dx, dz);
    if (tune.log >= 2 && skies_vi_frames() % 10 == 0) {
        float mx = 0.0f;
        float mz = 0.0f;

        battle_slot_position(leader, &mx, &mz);
        skies_log(SKIES_LOG_INFO, MODULE,
                  "frame %u: %s moves to %.1f, %.1f (model %.1f, %.1f) facing 0x%04x, stick %.2f, %.2f, camera yaw %.0f deg",
                  skies_vi_frames(), battle_slot_name(leader), walk[leader].x, walk[leader].z, mx, mz,
                  walk[leader].yaw & 0xFFFF, stick(pad_now.stickX), stick(pad_now.stickY), cam_yaw * 180.0f / PI);
    }
}

/*
 * skies_live_battle_ahead (port; --live-battles with SKIES_FPS=live=1, src/features/graphics/live_step.c).
 * Game: none; between two ticks.
 * In: the controller as it stands now (NULL: as the battle last read it).
 * Out: 2 and where the next step would put the leader and which way they would face, by the
 *   test the step itself makes; 1 when they stand; 0 when the stick did not have them this
 *   tick (they swing, are hit, the bell rings).
 * Side effects: none.
 * Confirmed: read from code.
 */
int skies_live_battle_ahead(const SkiesPadNow *now, float *x, float *z, int *yaw) {
    float dx;
    float dz;

    if (!leader_free) {
        return 0;
    }
    if (!walk[leader].synced ||
        !leader_step(now != NULL ? (signed char)now->raw_x : pad_now.stickX,
                     now != NULL ? (signed char)now->raw_y : pad_now.stickY, &dx, &dz) ||
        !step_place(leader, dx, dz, x, z)) {
        return 1;
    }
    *yaw = yaw_towards(dx, dz);
    return 2;
}

/* --- light hits --- */

static float light_length(void) {
    return light_measured > 0 ? light_total / (float)light_measured : tune.light_steps;
}

/* One light hit's share of a classic blow: a round of the leader's hits is leader_bonus
 * classic attacks and a round of an ally's is one; an enemy's plain attack is a whole
 * blow, as it comes once a turn in the classic game too. */
static float light_share(int attacker) {
    float share;

    if (is_enemy(attacker)) {
        return 1.0f;
    }
    share = light_length() / round_steps();
    if (attacker == leader) {
        share *= tune.leader_bonus;
    }
    return share > 1.0f ? 1.0f : share;
}

/* Whether a slot is the actor or the target of the classic action playing now. */
static int in_classic_action(int slot) {
    return running.cls != LIVE_CLASS_NONE && (running.slot == slot || running_target == slot);
}

/* A swing in the air, or the rest of one still playing: a classic action, the ring and
 * the bell wait for both. A scene started over three allies' tails in the second pass's
 * deck run (the deck enemy's Burst, frame 12800) and hung in phase 4 waiting on the party. */
static int any_swinging(void) {
    int slot;

    for (slot = 0; slot < BATTLE_SLOTS; slot++) {
        if (light[slot].phase != 0) {
            return 1;
        }
    }
    return 0;
}

/* An enemy is swinging at the slot, or walking in to. */
static int threatened(int slot) {
    int i;

    for (i = BATTLE_PARTY_SLOTS; i < BATTLE_SLOTS; i++) {
        if ((light[i].phase == 1 && light[i].target == slot && !light[i].landed) || intent[i] == slot) {
            return 1;
        }
    }
    return 0;
}

/* New light hits start only while battle time runs at full speed, no classic action is
 * playing (its phase 5 puts every able slot's motion back to idle) or waiting to play, and
 * no bell is due. A waiting action plays once no swing is in the air, so the swings stop
 * for it: with the allies swinging back to back the air never cleared, the deck enemy's
 * Burst waited for good and its counters (which wait for its own action) never came (the
 * A2 runs). A slot whose last swing is past its recovery (phase 2, the rest of its motion
 * playing) may start the next one, and a flinching or staggered slot may not. */
static int light_can_start(int slot) {
    return tune.light_hits && light[slot].phase != 1 && falling[slot] == 0 && battle_slot_present(slot) &&
           clock_steps >= stagger_until[slot] && running.cls == LIVE_CLASS_NONE && !ring_open && !in_bell &&
           round_steps_done < round_steps() && queue_length == 0 && battle_phase() == BATTLE_PHASE_ORDER &&
           !(tune.ring_mid_swing && ring_requested && slot == leader); /* the leader stops for the ring */
}

/* The character state a swing motion plays in (the states battle_slot_readiness_filter
 * accepts for motions 5 and 6, as the A2 traces showed them: 4 the first swing, 8 the
 * second), and state 11, the event battle_character_apply_mode_by_id switches a struck
 * character to (event 0x0B, the hit reaction), which a character also holds after a
 * motion, and in which a swing asked for is not taken up until the ready byte is set
 * again. */
#define CHARACTER_SWING_1 4
#define CHARACTER_SWING_2 8
#define CHARACTER_HOLDING 11

/* The hit reactions battle_slot_readiness_filter accepts for motion 18, less 12: 11, 13 (the
 * dodge of a miss) and 32 (the second reaction, event 0x20). */
#define CHARACTER_DODGE 13
#define CHARACTER_REACTION_2 32

static int character_reacts(int state) {
    return state == CHARACTER_HOLDING || state == CHARACTER_DODGE || state == CHARACTER_REACTION_2;
}

static int swing_state(const Light *l) {
    return l->motion == 6 ? CHARACTER_SWING_2 : CHARACTER_SWING_1;
}

/* The frame of a swing (counted from when the character starts playing it) at which its
 * blow lands: what the slot's own hit events measured, else the tunable for the motion. */
static float *hit_learned_cell(int slot, int motion) {
    int character = battle_slot_character(slot);

    if (slot < BATTLE_PARTY_SLOTS && character >= 0 && character < 6) {
        return &party_learned[character][motion == 6];
    }
    return &hit_learned[slot][motion == 6];
}

static float hit_frame(int slot, int motion) {
    int character = battle_slot_character(slot);
    float learned = *hit_learned_cell(slot, motion);

    if (learned > 0.0f) {
        return learned;
    }
    if (slot < BATTLE_PARTY_SLOTS && character >= 0 && character < 6 && party_hit_frames[character][motion == 6] > 0.0f) {
        return party_hit_frames[character][motion == 6];
    }
    return motion == 6 ? tune.hit_frame_2 : tune.hit_frame;
}

/* Asks for the swing once the character can play it. One asked for while the character
 * still plays a swing, or with that motion still in its record, does not restart it
 * (battle_slot_state_change restarts only a different motion: motion 6 asked for again
 * after motion 6 hung until the timeout in the A2 runs), so the record is put back to
 * idle first and the swing asked for once the character has seen that for a frame. One
 * asked for in state 11 waits there (asking clears the ready byte, which that state
 * waits on), so the mode asks only once the character has left it. Setting the byte for
 * it instead tripled the swings landed by the mode (32 of 111 in the deck run, against
 * 10 of 90). Without a character to read, it is asked for at once. */
static void light_request(int slot) {
    Light *l = &light[slot];
    float now = (float)fight_frames();
    int motion;
    int ready;
    int state;

    if (l->stage != 0 || running.cls != LIVE_CLASS_NONE) {
        return;
    }
    battle_slot_motion_trace(slot, &motion, &ready, &state);
    if (state == CHARACTER_HOLDING) {
        /* State 11 is the hit reaction (event 0x0B) and the hold after some motions; it
         * goes back to the idle event by itself once its motion ends, with the record
         * idle. A swing is not asked for there (it is not taken up, and a request left in
         * the record can hold the character there), so a request left over goes back to
         * idle and the swing waits. Cutting the character out of state 11 to its idle
         * event instead left it taking no request up ever again (the deck enemy from frame
         * 13559 of the second pass's deck runs, whose next Burst then hung), so the mode
         * only puts a swing left in the record back to idle, as a reaction's end would
         * (battle_slot_cancel_request). */
        if (motion == 5 || motion == 6) {
            battle_slot_cancel_request(slot);
        }
        return;
    }
    if ((!tune.tail_cut || slot >= BATTLE_PARTY_SLOTS) && (state == CHARACTER_SWING_1 || state == CHARACTER_SWING_2)) {
        /* Without the cut, and for an enemy (which does not chain, and which a cut out of
         * a reaction left stranded), the next swing waits for the last one's motion to
         * end. */
        return;
    }
    if (state == CHARACTER_SWING_1 || state == CHARACTER_SWING_2 || motion == l->motion) {
        if (!l->reset) {
            /* The record back to idle, and a character still playing a swing cut to its
             * idle event: it reads its record only once a motion ends. */
            battle_slot_walk(slot, 0);
            if (state == CHARACTER_SWING_1 || state == CHARACTER_SWING_2) {
                battle_slot_cut_motion(slot);
            }
            l->reset = 1;
            l->reset_at = now;
            return;
        }
        if (now - l->reset_at < 2.0f) {
            return;
        }
    }
    /* A character whose hit reaction ended by itself, and which has only walked since,
     * may take no action (battle_slot_enable_actions): Enrique and Vyse after enemy 6's
     * Magic in the second pass's s35-sail runs walked and never swung again. */
    battle_slot_enable_actions(slot);
    battle_light_swing(slot, l->target, l->motion == 6);
    l->stage = 1;
    l->since = now;
}

/* Starts a light hit: combo 0 or 1 swings motion 5, 2 the finisher, motion 6. */
static void light_start(int slot, int target, int combo, int counter) {
    Light *l = &light[slot];

    stop_walking(slot);
    face(slot, target);
    l->phase = 1;
    l->target = target;
    l->combo = combo;
    l->motion = combo >= 2 ? 6 : 5;
    l->landed = 0;
    l->by_mode = 0;
    l->cut = 0;
    l->reset = 0;
    l->counter = counter;
    l->chain = 0;
    l->status = -1;
    l->stage = 0;
    l->played = -1.0f;
    l->since = (float)fight_frames();
    l->begun = l->since;
    l->begun_steps = clock_steps;
    light_request(slot);
    if (tune.log) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s swings at %s (motion %d, chain %d%s)", skies_vi_frames(),
                  battle_slot_name(slot), battle_slot_name(target), l->motion, combo, counter ? ", a counter" : "");
    }
}

/* A swing that never reached its hit frame lands nothing. An enemy's plain attack keeps
 * half its readiness. */
/* The swing is over (`landed`: its blow came round): its effects that wait for the
 * target's reaction, which a quiet or dropped blow never starts, are ended
 * (battle_slot_end_swing_effects), or they hold their MLD files and every classic action
 * and bell after them waits for good. */
static void light_end_effects(int slot, int landed) {
    int ended = battle_slot_end_swing_effects(slot, landed);

    if (ended > 0 && tune.log >= 2) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s's swing ends %d effect%s waiting for a reaction",
                  skies_vi_frames(), battle_slot_name(slot), ended, ended == 1 ? "" : "s");
    }
}

static void light_drop(int slot, const char *why) {
    Light *l = &light[slot];

    int motion;
    int ready;
    int state;

    battle_slot_motion_trace(slot, &motion, &ready, &state);
    if (motion == l->motion && running.cls == LIVE_CLASS_NONE) {
        /* Its request left in the record would be played once a reaction ends, even in
         * the middle of a classic action. */
        if (state == CHARACTER_HOLDING) {
            battle_slot_cancel_request(slot);
        } else {
            battle_slot_walk(slot, 0);
        }
    }
    light_end_effects(slot, 0);
    l->phase = 0;
    l->combo = 0;
    l->chain = 0;
    light_drops++;
    if (is_enemy(slot) && !l->counter && battle_slot_present(slot)) {
        readiness[slot] = 0.5f;
    }
    if (tune.log) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s's swing (motion %d) dropped: %s", skies_vi_frames(),
                  battle_slot_name(slot), l->motion, why);
    }
}

static void start_fall(int slot) {
    int i;

    falling[slot] = 1;
    light[slot].phase = 0;
    intent[slot] = -1;
    windup_left[slot] = 0.0f;
    owes_counter[slot] = -1;
    unqueue(slot);
    stop_walking(slot);
    for (i = 0; i < BATTLE_SLOTS; i++) {
        if (owes_counter[i] == slot) {
            owes_counter[i] = -1;
        }
    }
    if (tune.log) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s is knocked out", skies_vi_frames(), battle_slot_name(slot));
    }
}

/* What a landing blow does to its target besides the damage (the development notes,
 * "What the light hits test found, and what it settles"). A whole blow (an enemy's plain
 * attack, or any counter) that hits staggers the target whatever it is doing, and cuts a
 * swing of the target's that has not landed yet. A light blow (a share: the leader's and the
 * allies' strikes) starts the reaction only on an idle target, and not within flinch_gap
 * steps of its last one; any other target takes the damage and the number and carries on,
 * the game's reaction to the blow skipped (skies_live_battle_quiet_hit). A target playing a
 * classic action (a scene), or waiting to, is never interrupted. */
static void light_blow_lands_on(int target, int whole, int kind) {
    int hit = kind == 1 || kind == 2;
    int idle;

    if (in_classic_action(target) || queued[target]) {
        /* Playing a classic action, or waiting to: a reaction under a queued scene hung
         * it in phase 4 (the deck enemy flinched while its Burst waited, frame 14137 of the
         * second pass's deck runs). */
        landing.quiet = 1;
        return;
    }
    if (whole) {
        if (!hit) {
            return;
        }
        stagger_until[target] = clock_steps + tune.stagger_steps;
        last_flinch[target] = clock_steps;
        light_staggers++;
        if (light[target].phase == 1 && !light[target].landed) {
            light[target].cut = 1;
            battle_slot_target_as_struck(target);
        } else if (light[target].phase == 2) {
            /* The tail stays this swing's until the reaction takes the character, so the
             * tail's end takes the swing out of the record: dropped here, Aika's finisher
             * was played again when her reaction ended, in enemy 5's Call Allies, and its
             * blow started the game's own counter on enemy 6, which held phase 5 for good
             * (frame 17231 of the second pass's s35-sail runs). */
            light[target].combo = 0;
        }
        stop_walking(target);
        if (tune.log) {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s is staggered%s", skies_vi_frames(),
                      battle_slot_name(target), light[target].cut ? ", its swing cut" : "");
        }
        return;
    }
    {
        int motion;
        int ready;
        int state;

        /* Idle: doing nothing the mode knows of, and its character in the idle event (2).
         * A blow on a character already in event 0x0B (state 11) restarts nothing. */
        battle_slot_motion_trace(target, &motion, &ready, &state);
        idle = light[target].phase != 1 && windup_left[target] <= 0.0f && intent[target] < 0 &&
               !walk[target].walking && target != leader && (state < 0 || state == 2);
    }
    if (hit && idle && clock_steps - last_flinch[target] >= tune.flinch_gap) {
        battle_light_flinch(target);
        battle_slot_walk(target, 0);
        light[target].phase = 0;
        light[target].combo = 0;
        last_flinch[target] = clock_steps;
        stagger_until[target] = clock_steps + tune.stagger_steps;
        light_flinches++;
        if (tune.log >= 2) {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s flinches", skies_vi_frames(), battle_slot_name(target));
        }
    } else if (!(idle && clock_steps - last_flinch[target] >= tune.flinch_gap)) {
        landing.quiet = 1;
    }
}

/* Rolls a light hit as it lands (inside the game's hit event, or on the swing's hit frame
 * when the event never came): the attacker becomes the acting slot, the blow is tested for
 * reach and rolled by the game's own resolver, its weapon status is kept at the hit's
 * share of the chance, and a counter becomes the target's own swing back. Returns 1 with
 * the acting slot borrowed until light_land_end. */
static int light_land_begin(int attacker, int target) {
    Light *l = &light[attacker];
    int whole = l->counter || is_enemy(attacker);
    int kind;
    int status;

    if (landing.active) {
        return 0;
    }
    l->landed = 1;
    l->free_at = clock_steps + tune.strike_recovery;
    landing.active = 1;
    landing.attacker = attacker;
    landing.target = target;
    landing.share = l->counter ? 1.0f : light_share(attacker);
    landing.chance_before = -1;
    landing.quiet = 0;
    battle_light_borrow(attacker, target);
    if (l->counter) {
        /* The counter's blow was rolled with the hit it answers; it lands now. */
        light_counters++;
        kind = battle_slot_hit_kind(target);
        if (tune.log >= 2) {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s's counter lands on %s (kind %d)", skies_vi_frames(),
                      battle_slot_name(attacker), battle_slot_name(target), kind);
        }
        /* Rolled with the hit it answers, so the record may hold another blow's kind:
         * anything but a miss staggers. */
        light_blow_lands_on(target, 1, kind == 0 ? 0 : 1);
        return 1;
    }
    if (!battle_slot_touches(attacker, target) || (battle_slot_flags(target) & 0x10) != 0) {
        /* Out of reach when the swing came round (or the target takes nothing this
         * round, which the classic game tests only in phase 4): a miss, which the target
         * does not dodge. */
        battle_light_whiff(target);
        light_whiffs++;
        landing.quiet = 1;
        if (tune.log) {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s's swing misses %s (%s)", skies_vi_frames(),
                      battle_slot_name(attacker), battle_slot_name(target),
                      battle_slot_touches(attacker, target) ? "takes nothing" : "out of reach");
        }
        return 1;
    }
    battle_light_resolve(target);
    light_hits_landed++;
    kind = battle_slot_hit_kind(target);
    status = battle_command_status(target);
    if (status >= 0) {
        /* The weapon's status is rolled at its full chance on every blow: a light hit
         * keeps it at its share. */
        l->status = landing.share >= 1.0f || rand01() < landing.share ? status : -1;
        battle_command_clear_status(target);
        if (tune.log) {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: status %d rolled on %s, %s", skies_vi_frames(), status,
                      battle_slot_name(target), l->status >= 0 ? "kept" : "dropped");
        }
    }
    if (battle_command_countered(target)) {
        battle_command_clear_counter(target);
        owes_counter[target] = attacker;
        if (tune.log) {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s will counter %s", skies_vi_frames(),
                      battle_slot_name(target), battle_slot_name(attacker));
        }
    }
    landing.chance_before = battle_slot_counter_chance(target);
    light_blow_lands_on(target, whole, kind);
    return 1;
}

static void light_land_end(void) {
    int target = landing.target;

    if (!landing.active) {
        return;
    }
    if (landing.chance_before >= 0 && landing.share < 1.0f) {
        /* The counter chance rises by the target's counter value on every damaging blow:
         * a light hit gives back all but its share of the rise. */
        int rise = battle_slot_counter_chance(target) - landing.chance_before;

        if (rise > 0) {
            int keep;

            counter_carry[target] += (float)rise * landing.share;
            keep = (int)counter_carry[target];
            counter_carry[target] -= (float)keep;
            battle_slot_set_counter_chance(target, landing.chance_before + keep);
        }
    }
    battle_light_return();
    landing.active = 0;
    if (!battle_slot_present(target) && falling[target] == 0) {
        start_fall(target);
    } else if (landing.quiet && tune.quiet_hits) {
        /* Knocked out, the target falls; otherwise it carries on. */
        quiet_pending[target] = fight_frames() + 1u;
        light_quiet++;
    }
}

/* The swing's blow lands by the mode: it played through its hit frame and no hit event
 * came. */
static void light_land_by_mode(int slot, float into, const char *how) {
    Light *l = &light[slot];

    if (!tune.light_fallback || !battle_slot_present(l->target)) {
        light_drop(slot, "no hit event, and the mode does not land it");
        return;
    }
    if (light_land_begin(slot, l->target)) {
        battle_light_land(l->target);
        light_land_end();
        quiet_pending[l->target] = 0; /* no game reaction follows a landing outside its event */
        l->by_mode = 1;
        light_fallbacks++;
    }
    if (tune.log) {
        skies_log(SKIES_LOG_INFO, MODULE,
                  "frame %u: %s's swing (motion %d) had no hit event %.0f frames in (hit frame %.0f, %s): landed by the mode",
                  skies_vi_frames(), battle_slot_name(slot), l->motion, into, hit_frame(slot, l->motion), how);
    }
}

/* The attacker is free: its weapon status applied, the hit measured, and the chain's next
 * swing started when A was pressed during this one; otherwise the rest of its motion plays
 * (phase 2) until it ends or a new swing replaces it. */
static void light_free(int slot) {
    Light *l = &light[slot];

    if (l->status >= 0 && battle_slot_present(l->target)) {
        battle_light_borrow(slot, l->target);
        battle_light_apply_status(l->target, l->status);
        battle_light_return();
        if (!battle_slot_present(l->target) && falling[l->target] == 0) {
            start_fall(l->target);
        }
        l->status = -1;
    }
    if (!is_enemy(slot) && !l->counter) {
        light_total += clock_steps - l->begun_steps;
        light_measured++;
    }
    if (tune.log) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s is free %.0f steps after its swing (motion %d) began",
                  skies_vi_frames(), battle_slot_name(slot), clock_steps - l->begun_steps, l->motion);
    }
    light_end_effects(slot, 1);
    l->phase = 2;
    l->since = (float)fight_frames();
    if (l->chain && l->combo < 2 && battle_slot_present(l->target) && light_can_start(slot)) {
        light_start(slot, l->target, l->combo + 1, 0);
    }
}

/* Ends a hit reaction's wait for its striker (battle_slot_reaction_waits_for) where live
 * play would leave it waiting for good: when the striker is itself waiting in a reaction
 * for this one (each waits for the other's action to end, and neither ends), when the
 * striker is gone, or after `hold_cap` frames (a chaining striker's action never ends).
 * While a classic action runs, whose scenes keep their reactions as they play, only the first,
 * once the slot has waited `settle_frames`: two that wait for each other can't end by themselves,
 * and one may be the actor, whose move then never starts (the deck: Zivilyn Bane in event 0x20
 * and Aika each waited for the other from 16684, and its Burst waited from 16938 on). */
static void light_unwait(int slot) {
    unsigned now = fight_frames();
    int other = battle_slot_reaction_waits_for(slot);
    int mutual = other >= 0 && other < BATTLE_SLOTS && battle_slot_reaction_waits_for(other) == slot;
    const char *why = 0;

    if (other < 0) {
        waiting_since[slot] = 0;
        battle_slot_hold_released(slot); /* a word it never heard (a blow cut it off) is not for its next */
        return;
    }
    if (waiting_since[slot] == 0) {
        waiting_since[slot] = now;
    }
    if (running.cls != LIVE_CLASS_NONE && !(mutual && now - waiting_since[slot] >= (unsigned)tune.settle_frames)) {
        return;
    }
    if (other >= BATTLE_SLOTS || !battle_slot_present(other)) {
        why = "its striker is gone";
    } else if (mutual) {
        why = "its striker waits for it";
    } else if (now - waiting_since[slot] > (unsigned)tune.hold_cap) {
        why = "its striker's action has not ended";
    }
    if (why != 0 && battle_slot_release_hold(slot)) {
        light_unwaits++;
        waiting_since[slot] = 0;
        if (tune.log >= 2) {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s's hit reaction stops waiting for %s: %s", now,
                      battle_slot_name(slot), other < BATTLE_SLOTS ? battle_slot_name(other) : "?", why);
        }
    }
}

/* While a classic action plays (phase 4) or phase 5 closes it, an idle character (event 2, or 7 in its weak
 * stance, which held phase 5 for 640 frames: enemy 5 at low HP, frame 18251) whose motion record
 * asks for an idle state with its ready byte clear is settled after `settle_frames`
 * (battle_slot_settle_idle): phase 5 waits for every slot's ready byte, an idle character
 * that was put back to idle while already idle never sets it, and the game's own fallback
 * (battle_slot_readiness_filter) sets it only after 240 frames. Vyse and enemy 6 after
 * enemy 5's scene in the second pass's s35-sail runs held phase 5 for 480 frames so. In phase 4
 * that fallback never comes at all (the filter tests for the phase), so an actor in the same
 * state holds the battle for good: Zivilyn Bane's Burst, waiting in battle_action_object_advance's
 * state 12 (the deck, frame 17974). Only the acting character then: its targets' ready bytes are
 * clear because they wait for the blow (battle_slot_task_interaction's state 3), and one set
 * early is taken for a blow that is over, so whoever the blow then knocks out never falls and
 * phase 5 waits for good (Aika under Zivilyn Bane's Burst: settled at 14998, hit at 15084). */
static void light_settle(int slot) {
    unsigned now = fight_frames();

    int phase = battle_phase();

    if (running.cls == LIVE_CLASS_NONE || (phase != BATTLE_PHASE_WAIT_ACTION && phase != BATTLE_PHASE_AFTER_ACTION) ||
        (phase == BATTLE_PHASE_WAIT_ACTION && slot != running.slot) || !battle_slot_idle_unready(slot)) {
        unready_since[slot] = 0;
        return;
    }
    if (unready_since[slot] == 0) {
        unready_since[slot] = now;
    }
    if (now - unready_since[slot] >= (unsigned)tune.settle_frames && battle_slot_settle_idle(slot)) {
        unready_since[slot] = 0;
        if (tune.log >= 2) {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s settled idle for phase %d", now, battle_slot_name(slot), phase);
        }
    }
}

/*
 * light_frame (port; --live-battles): each step, swings that are up, recoveries that are over, falls.
 * Game: none.
 * In: every slot's Light, motion record and character.
 * Out: none.
 * Side effects: starts, lands, drops and ends swings. A swing that ends takes itself out of the
 *   slot's motion record (idle, and aimed at the slot itself if a blow left it so, as retail
 *   leaves every idle slot); command records are not touched.
 * Confirmed: the end of a swing cut by a dodge (13) or the second reaction (32) in two traced
 *   deck fights (2026-12-23): the attack left in the record was played again as each ended.
 */
static void light_frame(void) {
    int slot;

    for (slot = 0; slot < BATTLE_SLOTS; slot++) {
        Light *l = &light[slot];
        float now = (float)fight_frames();
        int motion;
        int ready;
        int state;

        if (falling[slot] == 1 && running.cls == LIVE_CLASS_NONE) {
            battle_slot_fall(slot);
            falling[slot] = 2;
        } else if (falling[slot] == 2 && battle_slot_retire(slot)) {
            falling[slot] = 0;
            victory_check = 1;
            if (tune.log) {
                skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s retired", skies_vi_frames(), battle_slot_name(slot));
            }
        }
        if (tune.log >= 3 && battle_slot_present(slot)) {
            static int seen[BATTLE_SLOTS];
            static int seen_detail[BATTLE_SLOTS];
            int flags_ec;
            int flags_f0;
            int progress;
            int step;
            int waits_for;
            int detail;

            battle_slot_motion_trace(slot, &motion, &ready, &state);
            battle_slot_character_trace(slot, &flags_ec, &flags_f0, &progress, &step, &waits_for);
            detail = 1 + ((motion & 0xFF) | (ready & 1) << 8 | (flags_ec & 1) << 9 | (progress != 0) << 10);
            if (state + 2 != seen[slot]) {
                skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s character %d -> %d (record %d ready %d, swing phase %d)",
                          skies_vi_frames(), battle_slot_name(slot), seen[slot] - 2, state, motion, ready, l->phase);
                seen[slot] = state + 2;
            }
            if (detail != seen_detail[slot]) {
                skies_log(SKIES_LOG_INFO, MODULE,
                          "frame %u: %s detail: character %d record %d ready %d EC 0x%x F0 0x%x progress %d step %d "
                          "waits for %d",
                          skies_vi_frames(), battle_slot_name(slot), state, motion, ready, flags_ec, flags_f0, progress,
                          step, waits_for);
                seen_detail[slot] = detail;
            }
        }
        light_unwait(slot);
        if (battle_slot_release_busy(slot) && tune.log >= 2) {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s let go of a cut-off hit reaction's busy flag",
                      skies_vi_frames(), battle_slot_name(slot));
        }
        light_settle(slot);
        if (l->phase == 0) {
            continue;
        }
        if (!battle_slot_present(slot)) {
            l->phase = 0;
            continue;
        }
        battle_slot_motion_trace(slot, &motion, &ready, &state);
        if (l->phase == 2) {
            /* The tail: over when the motion sets its ready byte (back to idle), when the
             * character leaves the swing, or after the timeout. */
            int left = state >= 0 ? state != swing_state(l) : battle_slot_motion_done(slot, l->motion);

            if (ready > 0 || left || now - l->since > tune.light_timeout) {
                /* Back to idle only while the record is still this swing's and no classic
                 * action owns the motions; a character that went from the swing into a
                 * reaction (11, 13 a dodge, or 32) has the swing taken out of its record
                 * unless a classic action is its own. Left there after 13 or 32, it was played
                 * again when the reaction ended, aimed at the character itself
                 * (the development notes, "A swing left in the motion record"). A command
                 * still to be carried out is in the command record, which this leaves alone. */
                if (motion == l->motion) {
                    if (character_reacts(state)) {
                        if (!in_classic_action(slot)) {
                            battle_slot_cancel_request(slot);
                        }
                    } else if (!left && running.cls == LIVE_CLASS_NONE) {
                        /* Not one that has gone from the swing into anything else, a fall above
                         * all: that has its own motion. Four traced fights had none in a swing. */
                        battle_slot_walk(slot, 0);
                    }
                }
                light_end_effects(slot, 1);
                l->phase = 0;
                l->combo = 0;
            }
            continue;
        }
        if (tune.log >= 3) {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s swing %d stage %d, %.0f frames: record %d ready %d character %d",
                      skies_vi_frames(), battle_slot_name(slot), l->motion, l->stage,
                      l->played >= 0.0f ? now - l->played : now - l->since, motion, ready, state);
        }
        if (l->landed) {
            if (clock_steps >= l->free_at) {
                light_free(slot);
            }
            continue;
        }
        if (l->cut) {
            light_drop(slot, "cut by a blow before its hit frame");
            continue;
        }
        if (l->stage < 2) {
            /* A swing that cannot be asked for yet, or is not taken up, waits up to the
             * timeout (twice that from its start), so a flurry of blows cannot hold it in
             * the air for good; then it never started, and lands nothing. */
            if (now - l->since > tune.light_timeout || now - l->begun > 2.0f * tune.light_timeout) {
                light_drop(slot, l->stage == 0 ? "the character never took it up" : "it never started playing");
                continue;
            }
            if (l->stage == 0) {
                light_request(slot);
            } else if (state < 0) {
                /* No character to read: playing as asked. */
                l->stage = 2;
                l->played = l->since;
            } else if (state == CHARACTER_HOLDING) {
                /* Not taken up (a blow put the character in state 11): ask again once it
                 * is back to idle. */
                l->stage = 0;
            } else if (state == swing_state(l)) {
                /* Playing. A swing asked for from a walk finds the ready byte already set
                 * by the walk's end; clear it, or the swing reads as over as it starts (the
                 * five-frame swings of the A2 runs). */
                l->stage = 2;
                l->played = now;
                if (ready) {
                    battle_slot_clear_motion_ready(slot);
                }
            }
            continue;
        }
        {
            /* Playing, its blow not landed: lands by the mode once past its hit frame
             * with no hit event; a swing that ends there by itself (its ready byte) played
             * through it; one cut before it (the character left the swing, into a
             * reaction or its hold) lands nothing. */
            float into = now - l->played;
            float hit = hit_frame(slot, l->motion);
            int left = state >= 0 ? state != swing_state(l) : (into > 4.0f && battle_slot_motion_done(slot, l->motion));
            int ended = (state >= 0 && ready > 0) || (state < 0 && left);

            if (into > tune.light_timeout) {
                light_land_by_mode(slot, into, "timed out");
            } else if (ended) {
                light_land_by_mode(slot, into, "the motion ended");
            } else if (left && into < hit) {
                char why[96];

                snprintf(why, sizeof(why), "the character left it %.0f frames in, before its hit frame %.0f", into,
                         hit);
                light_drop(slot, why);
            } else if (left || into >= hit + tune.hit_margin) {
                light_land_by_mode(slot, into, left ? "the character left it" : "on its hit frame");
            }
        }
    }
}

static int nearest_party(int from) {
    int best = -1;
    float best_distance = 1e9f;
    int slot;

    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        float d;

        if (!battle_slot_able(slot)) {
            continue;
        }
        d = distance_between(from, slot);
        if (d < best_distance) {
            best_distance = d;
            best = slot;
        }
    }
    return best;
}

/* The allies on Fight close with their target and strike, the enemies with a plain attack
 * walk into reach and swing, and anyone who countered swings back. */
static void fighters_frame(void) {
    int slot;

    for (slot = 0; slot < BATTLE_SLOTS; slot++) {
        if (owes_counter[slot] >= 0 && light_can_start(slot)) {
            int target = owes_counter[slot];

            owes_counter[slot] = -1;
            if (battle_slot_present(target)) {
                light_start(slot, target, 0, 1);
            }
        }
    }
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        int target;

        if (slot == leader || !tune.ally_fight) {
            continue;
        }
        if (!battle_slot_able(slot) || !light_can_start(slot)) {
            if (light[slot].phase == 0) {
                stop_walking(slot);
            }
            continue;
        }
        target = lock >= 0 && battle_slot_present(lock) ? lock : nearest_enemy(slot);
        if (target < 0) {
            stop_walking(slot);
            continue;
        }
        if (battle_slot_touches(slot, target)) {
            /* An ally strikes the chain too: the next swing replaces the rest of the last. */
            light_start(slot, target, light[slot].phase == 2 && light[slot].combo < 2 ? light[slot].combo + 1 : 0, 0);
        } else if (!step_towards(slot, target, tune.ai_speed)) {
            stop_walking(slot);
        }
    }
    for (slot = BATTLE_PARTY_SLOTS; slot < BATTLE_SLOTS; slot++) {
        int target = intent[slot];

        if (target < 0) {
            continue;
        }
        if (!battle_enemy_able(slot)) {
            intent[slot] = -1;
            stop_walking(slot);
            continue;
        }
        if (!battle_slot_present(target)) {
            target = nearest_party(slot);
            intent[slot] = target;
            if (target < 0) {
                stop_walking(slot);
                continue;
            }
        }
        if (!light_can_start(slot)) {
            if (light[slot].phase == 0) {
                stop_walking(slot);
            }
            continue;
        }
        if (battle_slot_touches(slot, target)) {
            intent[slot] = -1;
            light_start(slot, target, 0, 0);
        } else if (!tune.enemy_walk || clock_steps - intent_since[slot] > tune.enemy_reach_seconds * STEPS_PER_SECOND ||
                   !step_towards(slot, target, tune.ai_speed)) {
            /* Not in reach in time (or it cannot walk): the classic attack, which paths. */
            stop_walking(slot);
            intent[slot] = -1;
            battle_command_set(slot, BATTLE_COMMAND_ATTACK, battle_command_value(slot), target);
            enqueue(slot, LIVE_CLASS_ATTACK, 0);
            if (tune.log) {
                skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s cannot reach %s: a classic attack", skies_vi_frames(),
                          battle_slot_name(slot), battle_slot_name(target));
            }
        }
    }
}

/* The lock: the nearest enemy to start with; L moves it to the next one round. */
static void update_lock(void) {
    if (lock >= 0 && !battle_slot_present(lock)) {
        lock = tune.auto_lock ? nearest_enemy(leader) : -1;
    }
    if (lock < 0) {
        lock = nearest_enemy(leader);
    }
    if (pressed_now & PAD_TRIGGER_L) {
        int i;

        for (i = 1; i <= BATTLE_SLOTS; i++) {
            int slot = BATTLE_PARTY_SLOTS + ((lock < 0 ? 0 : lock - BATTLE_PARTY_SLOTS) + i) %
                                                (BATTLE_SLOTS - BATTLE_PARTY_SLOTS);

            if (battle_slot_present(slot)) {
                lock = slot;
                break;
            }
        }
    }
}

/* A strike: the locked enemy if it is in reach, else any enemy that is. */
static void try_strike(void) {
    int target = -1;
    int slot;

    if (tune.light_hits) {
        /* A light hit: swung at once, at the lock (or the nearest enemy); reach is tested
         * when the swing comes round. Pressed during a swing, the chain's next swing
         * follows once this one is past its recovery; pressed while the rest of the last
         * one plays, it starts now and replaces it. The chain is the first swing twice,
         * then motion 6 as its finisher. */
        Light *l = &light[leader];
        int combo = l->phase == 2 && l->combo < 2 ? l->combo + 1 : 0;

        if (l->phase == 1) {
            l->chain = 1;
            return;
        }
        if (!light_can_start(leader) || (held_now & PAD_TRIGGER_R)) {
            return;
        }
        target = lock >= 0 && battle_slot_present(lock) ? lock : nearest_enemy(leader);
        if (target >= 0) {
            lock = target;
            light_start(leader, target, combo, 0);
        }
        return;
    }
    if (queued[leader] || running.slot == leader) {
        return;
    }
    if (lock >= 0 && battle_slot_touches(leader, lock)) {
        target = lock;
    } else {
        for (slot = BATTLE_PARTY_SLOTS; slot < BATTLE_SLOTS; slot++) {
            if (battle_slot_touches(leader, slot)) {
                target = slot;
                break;
            }
        }
    }
    if (target < 0) {
        note("out of reach");
        return;
    }
    lock = target;
    /* At the back: a strike at the front let a leader pressing A as each strike ended
     * keep every enemy and ally waiting for good (the deck run, 2026-11-16). */
    enqueue(leader, LIVE_CLASS_STRIKE, 0);
}

/* --- autoplay (SKIES_LIVE autoplay=1) --- */

#include "../savestate/kept_begin.h"
static unsigned short auto_held_previous;
static int auto_want_ring;
static int auto_ring_bell = -1000; /* the bell count when autoplay last opened the ring */
#include "../savestate/kept_end.h"

/* Stands in for the player in an unattended run: the leader walks to the locked enemy
 * and strikes it, guards a weapon attack aimed at them, and opens the ring with a charge
 * once every autoplay_ring rounds for the autopilot's `cast` to play. (The leader holds
 * one charge until the ring spends it, so counting charges would stop at the first.) Its presses go through the
 * same reading as the controller's, so it tests the same paths. */
static void autoplay_input(void) {
    unsigned short held = 0;
    float tx;
    float tz;

    auto_steer = 0;
    if (!tune.autoplay || ring_open) {
        auto_held_previous = 0;
        return;
    }
    if (charge[leader] && !auto_want_ring && tune.autoplay_ring > 0 && bells - auto_ring_bell >= tune.autoplay_ring) {
        auto_want_ring = 1;
        if (tune.log) {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: autoplay: %s wants the ring (bell %d)", skies_vi_frames(),
                      battle_slot_name(leader), bells);
        }
    }
    if (tune.autoplay_guard != 0 && ((running.cls != LIVE_CLASS_NONE && is_enemy(running.slot) &&
                                      running_target == leader) ||
                                     threatened(leader))) {
        if (tune.autoplay_guard == 1 || skies_vi_frames() % 4 != 3) {
            held |= PAD_TRIGGER_R;
        }
    } else if (auto_want_ring && !ring_requested) {
        if (!(auto_held_previous & PAD_BUTTON_X)) {
            held |= PAD_BUTTON_X;
        }
    } else if (lock >= 0 && battle_slot_touches(leader, lock)) {
        if (!(auto_held_previous & PAD_BUTTON_A)) {
            held |= PAD_BUTTON_A;
        }
    } else if (lock >= 0 && battle_slot_position(lock, &tx, &tz)) {
        float dx = tx - walk[leader].x;
        float dz = tz - walk[leader].z;
        float d = sqrtf(dx * dx + dz * dz);

        if (d > 0.01f) {
            auto_steer = 1;
            auto_dx = dx / d;
            auto_dz = dz / d;
        }
    }
    pressed_now |= held & (unsigned short)~auto_held_previous;
    held_now |= held;
    auto_held_previous = held;
}

/* --- the ring --- */

static void close_ring(void) {
    battle_ring_close();
    ring_open = 0;
    drain = 1;
    battle_phase_set(BATTLE_PHASE_ORDER, 0);
}

/* While the ring is open the classic phase 1 runs it; a menu reports a choice by phase 1
 * step 3, a step back by step 4. */
static int ring_frame(void) {
    int step = battle_phase_step();

    if (battle_phase() != BATTLE_PHASE_CHOOSE) {
        ring_open = 0;
        return 0;
    }
    if (step == 3 || step == 5) {
        int kind = battle_command_kind(leader);

        close_ring();
        charge[leader] = 0;
        readiness[leader] = 0.0f;
        if (kind == BATTLE_COMMAND_GUARD) {
            battle_slot_set_guard(leader, 1); /* as the order builder does: the bit, no turn */
        } else if (kind != BATTLE_COMMAND_NONE) {
            /* The ring's choice takes the place of a strike the leader had waiting: the
             * queue holds one action a slot, and the choice was dropped behind the strike,
             * which then played with the command set back to Attack (the deck run). */
            unqueue(leader);
            enqueue(leader, kind == BATTLE_COMMAND_ATTACK ? LIVE_CLASS_ATTACK : LIVE_CLASS_SCENE, 1);
        }
        if (tune.log) {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the ring gives %s kind %d move %d at %d", skies_vi_frames(),
                      battle_slot_name(leader), kind, battle_command_value(leader), battle_command_target(leader));
        }
        return 1;
    }
    if (step == 4) {
        close_ring();
        return 1;
    }
    /* B on the ring itself (its task in its top state, no menu under it) closes it; with
     * --battle-buttons B is Guard there, and the D-pad's left goes back. */
    ring_top_frames = battle_ring_task_state() == 3 ? ring_top_frames + 1 : 0;
    if ((pressed_now & (skies_battle_buttons() ? PAD_BUTTON_LEFT : PAD_BUTTON_B)) && ring_top_frames > 2) {
        close_ring();
        return 1;
    }
    return 0;
}

static void open_ring(void) {
    if (tune.ring_needs_charge && !charge[leader]) {
        note("not ready");
        return;
    }
    if (walk[leader].walking) {
        battle_slot_walk(leader, 0);
        walk[leader].walking = 0;
    }
    ring_open = 1;
    ring_requested = 0;
    ring_top_frames = 0;
    drain = 1;
    battle_ring_open(leader);
    if (tune.log) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the ring opens for %s (ring task state %d)", skies_vi_frames(),
                  battle_slot_name(leader), battle_ring_task_state());
    }
    auto_want_ring = 0;
    auto_ring_bell = bells;
}

/* --- Spirit --- */

static void track_spirit(void) {
    int limit;
    int spirit = battle_spirit(&limit);

    if (spirit_seen >= 0 && spirit != spirit_seen) {
        int delta = spirit - spirit_seen;

        if (delta < 0) {
            hud.spirit_spent -= delta;
        } else if (in_bell) {
            hud.spirit_bell += delta;
        } else if (running.cls != LIVE_CLASS_NONE && battle_command_kind(running.slot) == BATTLE_COMMAND_FOCUS) {
            hud.spirit_focus += delta;
        } else {
            hud.spirit_other += delta;
        }
    }
    spirit_seen = spirit;
    hud.spirit = spirit;
    hud.spirit_limit = limit;
}

/* --- the scheduler --- */

static void start(void) {
    int slot;
    int mode = battle_start_mode();

    started = 1;
    clock_steps = 0.0f;
    round_steps_done = 0.0f;
    bells = 0;
    in_bell = 0;
    auto_want_ring = 0;
    auto_ring_bell = -1000;
    queue_length = 0;
    running.cls = LIVE_CLASS_NONE;
    running.slot = -1;
    strike_steps = tune.strike_seconds * STEPS_PER_SECOND;
    strike_steps_total = 0.0f;
    strikes_measured = 0;
    ring_open = 0;
    ring_requested = 0;
    pressed_resting = 0;
    drain = 1;
    lock = -1;
    walk[leader].walking = 0;
    guard_set_by_us = 0;
    timed_guard_attacker = -1;
    timed_guards = 0;
    camera_fresh = 1;
    cam_manual = 0.0f;
    cam_raise = 0.0f;
    spirit_seen = -1;
    memset(&hud, 0, sizeof(hud));
    head_start = mode == BATTLE_START_FIRST_STRIKE ? 1 : mode == BATTLE_START_AMBUSH ? 2 : 0;
    for (slot = 0; slot < BATTLE_SLOTS; slot++) {
        queued[slot] = 0;
        windup_left[slot] = 0.0f;
        if (head_start == 1) {
            readiness[slot] = is_enemy(slot) ? 0.0f : 1.0f;
        } else if (head_start == 2) {
            readiness[slot] = is_enemy(slot) ? 1.0f : 0.0f;
        } else {
            readiness[slot] = rand01() * tune.start_spread;
        }
    }
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        charge[slot] = 0;
    }
    memset(light, 0, sizeof(light));
    memset(walk, 0, sizeof(walk));
    memset(falling, 0, sizeof(falling));
    memset(counter_carry, 0, sizeof(counter_carry));
    for (slot = 0; slot < BATTLE_SLOTS; slot++) {
        intent[slot] = -1;
        owes_counter[slot] = -1;
    }
    landing.active = 0;
    light_total = 0.0f;
    light_measured = 0;
    light_hits_landed = 0;
    light_whiffs = 0;
    light_fallbacks = 0;
    light_counters = 0;
    light_drops = 0;
    light_flinches = 0;
    light_quiet = 0;
    light_staggers = 0;
    light_unwaits = 0;
    memset(hit_learned, 0, sizeof(hit_learned));
    memset(quiet_pending, 0, sizeof(quiet_pending));
    for (slot = 0; slot < BATTLE_SLOTS; slot++) {
        last_flinch[slot] = -1000.0f;
        stagger_until[slot] = 0.0f;
    }
    victory_check = 0;
    take_leader(able_party_member(-1, 1) >= 0 ? able_party_member(-1, 1) : 0);
    cam_yaw = PI; /* the party faces the enemies' side, -z */
    battle_round_begin();
    if (tune.hud) {
        battle_party_panel_open(tune.hud_scale);
    }
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: live battle starts (start mode %d), %s leads", skies_vi_frames(),
              mode, battle_slot_name(leader));
}

static void finish(void) {
    if (!started) {
        return;
    }
    if (guard_set_by_us) {
        battle_slot_set_guard(leader, 0);
        guard_set_by_us = 0;
    }
    skies_log(SKIES_LOG_INFO, MODULE,
              "frame %u: live battle over after %.1f s of battle time, %d bells; Spirit %d from bells, %d from Focus, "
              "%d otherwise, %d spent; %d timed guards",
              skies_vi_frames(), clock_steps / STEPS_PER_SECOND, bells, hud.spirit_bell, hud.spirit_focus,
              hud.spirit_other, hud.spirit_spent, timed_guards);
    if (tune.light_hits) {
        skies_log(SKIES_LOG_INFO, MODULE,
                  "light hits: %d landed, %d missed, %d counters, %d landed by the mode on the hit frame (no hit "
                  "event), %d swings dropped; %d flinches, %d quiet blows, %d staggers, %d reactions released; a party hit "
                  "took %.1f steps on average (%d measured)",
                  light_hits_landed, light_whiffs, light_counters, light_fallbacks, light_drops, light_flinches,
                  light_quiet, light_staggers, light_unwaits, light_length(), light_measured);
    }
    battle_party_panel_close();
    started = 0;
    armed = 0;
    camera_on = 0;
    hud.active = 0;
}

static void idle_frame(void) {
    const int idle = battle_loaders_idle();

    if (!idle && !(tune.ring_over_effects && battle_loader_unclaimed())) {
        return;
    }
    if (ring_requested && tune.ring_mid_swing && !landing.active && light[leader].phase == 0 &&
        battle_slot_able(leader) && (any_swinging() || !idle)) {
        /* Over the others' swings, which play on slowly behind it. An effect holds its files from
         * a swing's start until its blow has faded, so waiting for them too (ring_over_effects=0)
         * opens the ring in a lull nearly every time. */
        open_ring();
        if (ring_open) {
            return;
        }
        ring_requested = 0;
    }
    if (!idle || any_swinging() || landing.active) {
        return; /* a classic action, the ring or the bell waits for the swings in the air */
    }
    if (victory_check) {
        int party = 0;
        int enemies = 0;
        int slot;

        victory_check = 0;
        for (slot = 0; slot < BATTLE_SLOTS; slot++) {
            if (battle_slot_able(slot)) {
                if (is_enemy(slot)) {
                    enemies++;
                } else {
                    party++;
                }
            }
        }
        if (party == 0 || enemies == 0) {
            /* Phase 5 is the game's own test for victory or defeat. */
            if (tune.log) {
                skies_log(SKIES_LOG_INFO, MODULE, "frame %u: a side is gone (party %d, enemies %d): phase 5 decides",
                          skies_vi_frames(), party, enemies);
            }
            battle_phase_set(BATTLE_PHASE_AFTER_ACTION, 0);
            return;
        }
    }
    if (ring_requested && battle_slot_able(leader)) {
        open_ring();
        if (ring_open) {
            return;
        }
        ring_requested = 0;
    }
    if (round_steps_done >= round_steps()) {
        /* The bell: the classic upkeep, as it is. */
        int slot;

        for (slot = 0; slot < BATTLE_SLOTS; slot++) {
            kept[slot].kind = battle_command_kind(slot);
            kept[slot].value = battle_command_value(slot);
            kept[slot].target = battle_command_target(slot);
        }
        in_bell = 1;
        if (walk[leader].walking) {
            battle_slot_walk(leader, 0);
            walk[leader].walking = 0;
        }
        battle_phase_set(BATTLE_PHASE_UPKEEP, 0);
        return;
    }
    start_next_action();
}

static void bell_rung(void) {
    int slot;

    for (slot = 0; slot < BATTLE_SLOTS; slot++) {
        if (queued[slot] || windup_left[slot] > 0.0f) {
            battle_command_set(slot, kept[slot].kind, kept[slot].value, kept[slot].target);
        }
    }
    in_bell = 0;
    bells++;
    /* The bell waits for the action playing at the end of a round, and that time counts
     * towards the next round, but no more than half a round of it: an enemy attack once
     * played 626 steps, and the bells for the rounds it covered then rang back to back. */
    round_steps_done -= round_steps();
    if (round_steps_done > round_steps() * 0.5f) {
        round_steps_done = round_steps() * 0.5f;
    }
    if (round_steps_done < 0.0f) {
        round_steps_done = 0.0f;
    }
    head_start = 0;
    guard_set_by_us = 0; /* the upkeep cleared every guard bit */
    battle_round_begin();
    if (tune.log) {
        int limit;
        int spirit = battle_spirit(&limit);

        skies_log(SKIES_LOG_INFO, MODULE,
                  "frame %u: bell %d (round %d), Spirit %d/%d, %.1f s of battle time; %s readiness %.2f, charge %d",
                  skies_vi_frames(), bells, battle_round_number(), spirit, limit, clock_steps / STEPS_PER_SECOND,
                  battle_slot_name(leader), readiness[leader], charge[leader]);
    }
}

static void update_hud(void) {
    int slot;

    hud.active = started;
    hud.ring_open = ring_open;
    hud.leader = leader;
    hud.lock = lock;
    hud.round = round_steps_done / round_steps();
    hud.bells = bells;
    hud.phase = battle_phase();
    hud.running_slot = running.slot;
    hud.running_class = running.cls;
    hud.running_what = running.cls != LIVE_CLASS_NONE ? class_name(running.cls) : "";
    hud.queue_length = queue_length;
    hud.strike_scale = strike_steps / round_steps() * tune.leader_bonus;
    hud.guarding = (held_now & PAD_TRIGGER_R) != 0;
    hud.frame = skies_vi_frames();
    hud.camera_active = camera_on;
    battle_picture_slopes(&hud.across, &hud.up);
    hud.aspect = tune.aspect;
    memcpy(hud.eye, cam_eye, sizeof(cam_eye));
    memcpy(hud.look, cam_look, sizeof(cam_look));
    for (slot = 0; slot < BATTLE_SLOTS; slot++) {
        LiveHudSlot *s = &hud.slots[slot];

        s->present = battle_slot_present(slot);
        s->able = slot < BATTLE_PARTY_SLOTS ? battle_slot_able(slot) : battle_enemy_able(slot);
        s->name = battle_slot_name(slot);
        s->readiness = readiness[slot];
        s->charge = slot < BATTLE_PARTY_SLOTS ? charge[slot] : 0;
        s->queued = queued[slot];
        s->swinging = light[slot].phase == 1 ? 1 : light[slot].phase == 2 ? 2 : walk[slot].walking ? 3 : 0;
        s->winding = windup_left[slot] > 0.0f;
        s->windup = windup_total[slot] > 0.0f ? windup_left[slot] / windup_total[slot] : 0.0f;
        s->move = s->winding ? battle_enemy_move_name(slot) : "";
        s->target = s->winding ? battle_command_target(slot) : -1;
        s->hp = battle_slot_hp(slot, &s->hp_max);
        s->has_position = battle_slot_position(slot, &s->x, &s->z);
    }
}

/*
 * skies_live_battle_phase (port; --live-battles, called by battle_mode_state_machine's state 5
 * before the phase handler).
 * Game: none of its own; it decides which of the battle's phases run.
 * In: the battle's phase and step, controller 1 (skies_live_battle_pad), the battle's slots.
 * Out: 1 when it ran the phase itself and the classic handler is skipped this frame, else 0.
 * Side effects: the live scheduler's state; the battle's phase and step, its order of one,
 *   the leader's model, placement and piece, the command ring, guard bits.
 * Confirmed: prototype, 2026-11-16 (docs/live-battles.md).
 */
/* log=2: one line each time the battle's phase, step, acting slot, the acting piece's
 * task state or result flags, or the phase waits change; and one every 300 frames
 * while none does, so a hang says where it stopped. */
static void trace_phase(void) {
    static int seen[8] = {-99, -99, -99, -99, -99, -99, -99, -99};
    static unsigned int last_change;
    int now[8];
    void *callback;
    unsigned int frame = skies_vi_frames();
    int changed;

    now[0] = battle_phase();
    now[1] = battle_phase_step();
    now[2] = battle_acting_slot();
    now[3] = battle_piece_task_state(now[2], &callback);
    battle_waits(&now[4], &now[5], &now[6], &now[7]);
    changed = memcmp(now, seen, sizeof(now)) != 0;
    if (changed || frame - last_change >= 300) {
        skies_log(SKIES_LOG_INFO, MODULE,
                  "frame %u: phase %d step %d, acting %d (task state %d, %s, flags 0x%x), waits 0x%x %d %d%s",
                  frame, now[0], now[1], now[2], now[3], battle_task_callback_name(callback), now[7], now[4], now[5], now[6],
                  changed ? "" : " (unchanged)");
        if (!changed) {
            int slot;

            int busy;
            int resources_ready;
            int game_phase;

            battle_loaders_trace(&busy, &resources_ready, &game_phase);
            skies_log(SKIES_LOG_INFO, MODULE,
                      "  loaders: busy 0x%x (1 the claim, 2 << slot a status window, 0x10000 an MLD file), resources "
                      "ready %d, phase %d",
                      busy, resources_ready, game_phase);
            skies_log(SKIES_LOG_INFO, MODULE,
                      "  scheduler: loaders idle %d, swinging %d, landing %d, queue %d, running %d, ring %d, bell %d, "
                      "round %.0f of %.0f steps",
                      battle_loaders_idle(), any_swinging(), landing.active, queue_length, running.cls, ring_open, in_bell,
                      round_steps_done, round_steps());

            for (slot = 0; slot < BATTLE_SLOTS; slot++) {
                int hp_max;
                int hp = battle_slot_hp(slot, &hp_max);
                int state = battle_piece_task_state(slot, &callback);

                if (state < 0 && hp_max == 0) {
                    continue;
                }
                skies_log(SKIES_LOG_INFO, MODULE,
                          "  slot %d %s: present %d, hp %d/%d, flags 0x%x, ready %d (owner 0x%lx), task state %d %s, command %d move %d at %d",
                          slot, battle_slot_name(slot), battle_slot_present(slot), hp, hp_max, battle_slot_flags(slot),
                          battle_slot_motion_ready(slot), battle_slot_owner_task(slot), state, battle_task_callback_name(callback), battle_command_kind(slot),
                          battle_command_value(slot), battle_command_target(slot));
            }
        }
        memcpy(seen, now, sizeof(now));
        last_change = frame;
    }
}

/* Whether anyone is left to fight on the other side. */
static int enemies_left(void) {
    int slot;

    for (slot = BATTLE_PARTY_SLOTS; slot < BATTLE_SLOTS; slot++) {
        if (battle_slot_able(slot)) {
            return 1;
        }
    }
    return 0;
}

/*
 * skies_live_battle_speed (port; --live-battles, from skies_slow_time_frame_opens).
 * Game: none.
 * In: whether the ring is open.
 * Out: the speed the fight should run at: ring_scale while the ring is open, else 1; -1 with no
 *   live battle in its rounds.
 * Side effects: none.
 * Confirmed: with slow_time.c.
 */
float skies_live_battle_speed(void) {
    if (!enabled || !started || !tune.slow || !battle_running() || battle_phase() >= BATTLE_PHASE_VICTORY) {
        return -1.0f;
    }
    return !ring_open || tune.ring_scale > 1.0f ? 1.0f : tune.ring_scale < 0.0f ? 0.0f : tune.ring_scale;
}

/* A tick the fight sits out (slow_time.c): the ring and the HUD go on, and what the player
 * presses with the ring closed waits for the fight's next step. */
static int rest_phase(int phase) {
    int handled = 1; /* no phase of the classic battle runs but the ring's */

    read_input();
    if (ring_open && phase == BATTLE_PHASE_CHOOSE) {
        handled = ring_frame();
    } else {
        pressed_resting |= pressed_now;
    }
    track_spirit();
    update_hud();
    if (tune.hud) {
        battle_party_panel_show(tune.hud == 2 ? -1 : leader);
    }
    return handled;
}

int skies_live_battle_phase(void) {
    int phase;
    float scale;
    int handled = 0;

    if (!enabled || !armed) {
        return 0;
    }
    leader_free = 0;
    phase = battle_phase();
    if (phase >= BATTLE_PHASE_VICTORY) {
        finish();
        return 0;
    }
    if (started && skies_slow_time_kind() == SLOW_REST) {
        return rest_phase(phase);
    }
    if (!started) {
        if (phase != BATTLE_PHASE_CHOOSE && phase != BATTLE_PHASE_ORDER) {
            return 0; /* the classic phase 0 sets the battle up */
        }
        start();
    }
    if (tune.log >= 2) {
        static int loaders_seen = -1;
        int busy;
        int resources_ready;
        int game_phase;

        trace_phase();
        /* What holds the classic actions and the bell back (battle_loaders_idle). */
        battle_loaders_trace(&busy, &resources_ready, &game_phase);
        if (busy != loaders_seen) {
            char references[160];

            battle_mld_references_trace(references, sizeof references);
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: loaders busy 0x%x, resources ready %d, MLD files held%s",
                      skies_vi_frames(), busy, resources_ready, references);
            loaders_seen = busy;
        }
    }
    read_input();
    pressed_now |= pressed_resting;
    pressed_resting = 0;
    autoplay_input();

    /* What happened since the last frame. */
    if (running.cls != LIVE_CLASS_NONE && phase != BATTLE_PHASE_START_ACTION && phase != BATTLE_PHASE_WAIT_ACTION &&
        phase != BATTLE_PHASE_AFTER_ACTION) {
        action_finished();
    }
    if (in_bell && phase != BATTLE_PHASE_UPKEEP) {
        bell_rung();
    }
    if (ring_open && phase == BATTLE_PHASE_CHOOSE && (!battle_slot_able(leader) || !enemies_left())) {
        close_ring(); /* a blow landed behind the ring */
        phase = battle_phase();
    }
    if (!battle_slot_able(leader)) {
        int next = able_party_member(leader, 1);

        if (next >= 0) {
            take_leader(next);
        }
    }

    /* Battle time. */
    if (ring_open) {
        scale = tune.slow ? 1.0f : tune.ring_scale; /* with slow, the steps themselves come a tenth as often */
    } else if (in_bell || running.cls == LIVE_CLASS_SCENE) {
        scale = 0.0f;
    } else {
        scale = 1.0f;
    }
    clock_steps += scale;
    round_steps_done += scale;
    fill_readiness(scale);
    track_spirit();
    light_frame();

    if (!ring_open && !in_bell) {
        update_lock();
        if (pressed_now & (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT)) {
            int next = able_party_member(leader, (pressed_now & PAD_BUTTON_RIGHT) ? 1 : -1);

            if (next >= 0 && next != leader && !leader_engaged()) {
                take_leader(next);
            }
        }
        if (pressed_now & PAD_TRIGGER_R) {
            guard_pressed_at = clock_steps;
        }
        if (pressed_now & PAD_BUTTON_A) {
            try_strike();
        }
        /* X is kept until the next moment no action is playing: actions follow each other
         * with one idle frame between them, and a press on any other frame was lost (the
         * deck run never opened the ring). */
        if (pressed_now & PAD_BUTTON_X) {
            if (tune.ring_needs_charge && !charge[leader]) {
                note("not ready");
            } else {
                ring_requested = 1;
                note("ring next");
            }
            if (tune.log) {
                skies_log(SKIES_LOG_INFO, MODULE, "frame %u: X with %s charge%s", skies_vi_frames(),
                          charge[leader] ? "a" : "no", ring_requested ? ": the ring opens between actions" : "");
            }
        }
        if (!leader_engaged() && battle_slot_able(leader)) {
            move_leader();
        } else if (walk[leader].walking) {
            battle_slot_walk(leader, 0);
            walk[leader].walking = 0;
        }
    }
    fighters_frame();

    switch (phase) {
    case BATTLE_PHASE_CHOOSE:
        if (ring_open) {
            handled = ring_frame();
        } else {
            /* The classic choosing would open the ring for each member in turn; the
             * upkeep has already opened it for the first (battle_command_menu_open). */
            if (battle_ring_task_state() >= 0 && battle_ring_task_state() != 7) {
                battle_ring_close();
            }
            battle_phase_set(BATTLE_PHASE_ORDER, 0);
            handled = 1;
        }
        break;
    case BATTLE_PHASE_ORDER:
        idle_frame();
        handled = 1;
        break;
    case BATTLE_PHASE_START_ACTION:
    case BATTLE_PHASE_WAIT_ACTION:
        if (running.cls == LIVE_CLASS_STRIKE) {
            battle_strike_in_place(leader);
        }
        break;
    case BATTLE_PHASE_UPKEEP:
        if (!in_bell && battle_phase_step() == 0) {
            /* Phase 5 asks for the upkeep after every order of one; only the bell runs it. */
            battle_phase_set(BATTLE_PHASE_ORDER, 0);
            handled = 1;
        }
        break;
    default:
        break;
    }
    update_hud();
    if (tune.hud) {
        /* The leader's box, or all four; the ring's own box stays undrawn meanwhile. */
        battle_party_panel_show(tune.hud == 2 ? -1 : leader);
    }
    return handled;
}

/*
 * skies_live_battle_gauge_phase (port; --live-battles, called by battle_gauge_hud_task,
 * src/game/battle/party_hud.c).
 * Game: whether the SP gauge across the top of a battle shows this frame.
 * In: phase, what battle_frame_counter_phase returned: 0 the gauge (choosing commands),
 *   1 nothing (between actions and in most of one), 2 and 4 the gauge, 3 the action's
 *   name banner in its place.
 * Out: the phase the gauge task goes by: with the hud tunable on in a live battle, 0
 *   where the game would show nothing, so the gauge stays up (its value animated as
 *   while choosing); otherwise phase as it was. The banner is left alone.
 * Side effects: none.
 * Confirmed: the deck battle of session 35 with SKIES_LIVE=hud=1 (2026-12-07,
 *   docs/live-battles.md "Keeping the HUD up"); classic battles and hud=0 unchanged.
 */
int skies_live_battle_gauge_phase(int phase) {
    if (enabled && started && tune.hud && phase == 1) {
        return 0;
    }
    return phase;
}

/*
 * skies_live_battle_pad (port; --live-battles, called by PADRead, src/sdk/pad.c).
 * Game: none.
 * In: controller 1 as the game would read it.
 * Out: 1 while the live battle reads the controller itself (the caller then gives the
 *   game a released controller), 0 when the game should read it: no live battle, the
 *   ring open, the results.
 * Side effects: keeps the controller for the next step.
 * Confirmed: prototype, 2026-11-16 (docs/live-battles.md).
 */
int skies_live_battle_pad(const struct PADStatus *pad) {
    int phase;

    if (!enabled || !started) {
        return 0;
    }
    pad_now = *pad;
    phase = battle_phase();
    if (!battle_running() || phase >= BATTLE_PHASE_VICTORY) {
        return 0;
    }
    if (ring_open) {
        return drain; /* the button that opened it is let go first */
    }
    return 1;
}

/* --- the hit chain --- */

static float guard_window(int slot) {
    return tune.guard_window + tune.guard_window_per_chance * (float)battle_slot_counter_chance(slot);
}

/*
 * skies_live_battle_swing_target (port; --live-battles, called by battle_board_attack_resolve as it
 * sets the struck slot's records).
 * Game: none.
 * In: the slot that was struck.
 * Out: whom its own light swing is aimed at, while that swing is asked for or playing and has not
 *   landed; -1 otherwise. Retail aims a struck slot at itself (or, when it counters, at its
 *   attacker), and the character takes the target from there as its motion starts: an enemy struck
 *   just after it began its swing hit itself.
 * Side effects: none.
 * Confirmed: read from code, with 45 of 46 such hits in the logs struck during the swing
 *   (2026-12-23); the fix not yet run.
 */
int skies_live_battle_swing_target(int slot) {
    if (!enabled || !started || slot < 0 || slot >= BATTLE_SLOTS || light[slot].phase != 1 || light[slot].stage < 1 ||
        light[slot].landed || light[slot].cut) {
        return -1;
    }
    return light[slot].target;
}

/*
 * skies_live_battle_before_hit (port; --live-battles, called by battle_board_attack_resolve before the hit roll).
 * Game: none.
 * In: the attacking slot and the target slot.
 * Out: none.
 * Side effects: on a hit at the leader, sets the guard bit while R is held (clearing one it
 *   set), and marks a press of R within the guard window as a timed guard against this
 *   attacker.
 * Confirmed: prototype, 2026-11-16 (docs/live-battles.md).
 */
void skies_live_battle_before_hit(int attacker, int target) {
    int guarding;

    if (!enabled || !started || target != leader) {
        return;
    }
    guarding = (held_now & PAD_TRIGGER_R) != 0;
    if (guarding && (battle_slot_flags(target) & 1) == 0) {
        battle_slot_set_guard(target, 1);
        guard_set_by_us = 1;
    } else if (!guarding && guard_set_by_us) {
        battle_slot_set_guard(target, 0);
        guard_set_by_us = 0;
    }
    if (guarding && clock_steps - guard_pressed_at <= guard_window(target)) {
        timed_guard_attacker = attacker;
        timed_guards++;
        hud.timed_guard_until = skies_vi_frames() + 30;
        if (tune.log) {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: timed guard against %s (%.0f steps)", skies_vi_frames(),
                      battle_slot_name(attacker), clock_steps - guard_pressed_at);
        }
    } else {
        timed_guard_attacker = -1;
    }
}

/*
 * skies_live_battle_hit (port; --live-battles, called by battle_board_attack_resolve with the hit's damage).
 * Game: none.
 * In: the attacking and target slots, the hit's kind (0 miss, 1 hit, 2 critical, 3
 *   guarded, 4 nothing) and its damage.
 * Out: the damage to apply: a leader's strike's share of a classic attack, the strike's
 *   time over the round's times the leader bonus, at least 1; anything else unchanged.
 * Side effects: none.
 * Confirmed: prototype, 2026-11-16 (docs/live-battles.md).
 */
int skies_live_battle_hit(int attacker, int target, int kind, int value) {
    int scaled = value;

    if (!enabled || !started) {
        return value;
    }
    if (landing.active && landing.attacker == attacker && landing.share < 1.0f && value > 0) {
        /* A light hit: its share of a classic blow. */
        scaled = (int)((float)value * landing.share + 0.5f);
        if (scaled < 1) {
            scaled = 1;
        }
    } else if (attacker == leader && running.cls == LIVE_CLASS_STRIKE && value > 0) {
        scaled = (int)((float)value * strike_steps / round_steps() * tune.leader_bonus + 0.5f);
        if (scaled < 1) {
            scaled = 1;
        }
    }
    if (tune.log) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s hits %s: kind %d, %d damage (classic %d)", skies_vi_frames(),
                  battle_slot_name(attacker), battle_slot_name(target), kind, scaled, value);
    }
    return scaled;
}

/*
 * skies_live_battle_counter (port; --live-battles, called by battle_slot_try_status_on_target before the counter roll).
 * Game: none.
 * In: the attacking slot and the slot that was hit.
 * Out: 1 when the hit was met with a timed guard by the leader, which counters for sure
 *   (no roll is drawn); else 0, and the game rolls as it does.
 * Side effects: uses the timed guard up.
 * Confirmed: prototype, 2026-11-16 (docs/live-battles.md).
 */
int skies_live_battle_counter(int attacker, int target) {
    if (!enabled || !started || target != leader || timed_guard_attacker != attacker) {
        return 0;
    }
    timed_guard_attacker = -1;
    if (tune.log) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s counters %s (timed guard)", skies_vi_frames(),
                  battle_slot_name(target), battle_slot_name(attacker));
    }
    return 1;
}

/*
 * skies_live_battle_event_begin (port; --live-battles, called by battle_actor_apply_action_event
 * as a character's hit event reaches its target, before it lands the waiting result).
 * Game: none.
 * In: the attacking character's slot and the target slot.
 * Out: 1 when the event belongs to a light hit, which is then rolled here (reach, the
 *   game's resolver, the status kept at the hit's share, a counter turned into a swing
 *   back) with the attacker borrowed as the acting slot, so the event's own code lands
 *   it; skies_live_battle_event_end must follow. 0 for any other event, which plays as
 *   the classic game plays it. -1 for a blow that lands nothing: one the mode has landed
 *   already, one that would be taken for a live swing not playing yet, and one of an attacker
 *   on itself. The last two are dropped only from a weapon swing (event 4 or 8) of a character
 *   that is neither the actor nor the target of a classic action, so healing, items and support
 *   moves on oneself or an ally (event 29, always a classic action) go through.
 * Side effects: the acting slot and the attacker's command record until the end call;
 *   the target's piece, command and motion records through the resolver.
 * Confirmed: light hits (stage A2), 2026-11-16 (docs/live-battles.md); that a stray swing's blow
 *   was taken for a counter waiting at stage 0, in two traced deck fights (2026-12-23).
 */
int skies_live_battle_event_begin(int attacker, int target) {
    Light *l;
    float into;
    int motion;
    int ready;
    int state;

    if (!enabled || !started || !tune.light_hits || attacker < 0 || attacker >= BATTLE_SLOTS || target < 0 ||
        target >= BATTLE_SLOTS) {
        return 0;
    }
    l = &light[attacker];
    into = (float)fight_frames() - (l->played >= 0.0f ? l->played : l->since);
    if (l->by_mode && (l->phase == 1 || l->phase == 2) && !(running.cls != LIVE_CLASS_NONE && running.slot == attacker)) {
        /* The swing's blow was landed by the mode on its hit frame and the event came
         * late: swallowed (nothing lands twice, the target carries on), and measured. */
        l->by_mode = 0;
        if (into >= 6.0f && into < tune.light_timeout) {
            *hit_learned_cell(attacker, l->motion) = into;
        }
        quiet_pending[target] = fight_frames() + 1u;
        if (tune.log) {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s's hit event came late, %.0f frames into the swing: swallowed",
                      skies_vi_frames(), battle_slot_name(attacker), into);
        }
        return -1;
    }
    battle_slot_motion_trace(attacker, &motion, &ready, &state);
    if ((state == CHARACTER_SWING_1 || state == CHARACTER_SWING_2) && !in_classic_action(attacker)) {
        /* A weapon swing outside a classic action. Healing, items and support moves on oneself or
         * an ally play in other events (29), and with their user as running.slot. `state` is the
         * event the blow belongs to, even once the character has left it: the game puts it back
         * while the blow lands (battle_object_prepare_update). So a swing cut by a stagger still
         * sends its blow at its usual frame, which must not be taken for the next swing's. */
        const char *why = 0;

        if (attacker == target) {
            why = "it would land on itself";
        } else if (l->phase == 1 && !l->landed && l->stage < 2) {
            why = "its live swing is not playing yet";
        }
        if (why != 0) {
            quiet_pending[target] = fight_frames() + 1u;
            if (tune.log) {
                skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s's blow on %s dropped: %s", skies_vi_frames(),
                          battle_slot_name(attacker), battle_slot_name(target), why);
            }
            return -1;
        }
    }
    if (l->phase != 1 || l->landed) {
        return 0;
    }
    if (target != l->target && tune.log) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s's hit event reached %s, not %s", skies_vi_frames(),
                  battle_slot_name(attacker), battle_slot_name(target), battle_slot_name(l->target));
    }
    if (l->stage == 2 && into >= 6.0f) {
        *hit_learned_cell(attacker, l->motion) = into;
    }
    if (tune.log) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s's hit event reaches %s, %.0f frames into the swing (motion %d)",
                  skies_vi_frames(), battle_slot_name(attacker), battle_slot_name(target), into, l->motion);
    }
    return light_land_begin(attacker, target);
}

/*
 * skies_live_battle_quiet_hit (port; --live-battles, called by battle_actor_run_action_step
 * once a hit event has landed, before the target's reaction is started).
 * Game: none.
 * In: the target slot.
 * Out: 1 when the blow that just landed on it is quiet: a light blow on a target that is
 *   busy (winding up, walking in, swinging, playing a classic action) or flinched within
 *   flinch_gap steps, a light swing's miss, or a late hit event the mode swallowed. The
 *   caller then skips the reaction (the dodge, the counter events, event 0x0B), so the
 *   target takes the damage and the number and carries on. 0 otherwise.
 * Side effects: clears the target's pending mark.
 * Confirmed: light hits second pass, 2026-11-16 (docs/live-battles.md).
 */
int skies_live_battle_quiet_hit(int target) {
    unsigned int mark;

    if (!enabled || !started || target < 0 || target >= BATTLE_SLOTS) {
        return 0;
    }
    /* Only the blow landing this frame: a mark the caller never read (an event that
     * returned before the reaction) must not silence a later blow. */
    mark = quiet_pending[target];
    quiet_pending[target] = 0;
    return mark == fight_frames() + 1u;
}

/* The landing is over: the counter build-up scaled, the acting slot given back, a
 * knock-out's fall asked for. */
void skies_live_battle_event_end(void) {
    light_land_end();
}

/* --- the follow camera --- */

static int follow_camera_wanted(void) {
    int phase;

    if (!enabled || !started || !battle_running() || ring_open) {
        return 0;
    }
    phase = battle_phase();
    if (phase >= BATTLE_PHASE_VICTORY) {
        return 0;
    }
    if (phase >= BATTLE_PHASE_START_ACTION && phase <= BATTLE_PHASE_AFTER_ACTION) {
        return running.cls == LIVE_CLASS_STRIKE || running.cls == LIVE_CLASS_ATTACK;
    }
    return 1;
}

static float wrap(float angle) {
    while (angle > PI) {
        angle -= 2.0f * PI;
    }
    while (angle < -PI) {
        angle += 2.0f * PI;
    }
    return angle;
}

/* How far back the ring's camera stands, and how far to its left, to have every fighter in the
 * picture from their feet up with a margin at the sides. The least distance that does it, from
 * ring_cam_near to ring_cam_far; at the most, the middle of the group. `at` has each fighter's
 * place from the leader: to the left, and ahead. */
static void ring_camera_frame(float (*at)[2], int count, float ahead, float *back, float *left) {
    float across; /* half the picture's width, a unit ahead, less a margin */
    float up;     /* and half its height */
    float distance = tune.ring_cam_near;

    battle_picture_slopes(&across, &up);
    across *= 0.9f;
    up *= 0.9f;
    for (;;) {
        float height = distance * tune.ring_cam_rise;
        float tilt = atan2f(height - tune.cam_look_height, distance + ahead);
        float low = -1.0e6f; /* the camera may stand from here */
        float high = 1.0e6f; /* to here, to the left */
        int feet = 1;
        int i;

        for (i = 0; i < count; i++) {
            float depth = (distance + at[i][1]) * cosf(tilt) + height * sinf(tilt);
            float below = height * cosf(tilt) - (distance + at[i][1]) * sinf(tilt);
            float half = across * depth - 6.0f; /* and their own width */

            low = fmaxf(low, at[i][0] - half);
            high = fminf(high, at[i][0] + half);
            feet &= below <= up * depth;
        }
        if ((feet && low <= high) || distance >= tune.ring_cam_far) {
            *back = distance;
            *left = low > high ? (low + high) * 0.5f : fminf(fmaxf(tune.ring_cam_shift, low), high);
            return;
        }
        distance = fminf(distance + 1.0f, tune.ring_cam_far);
    }
}

static void ring_camera_trace(float back, float left);

/* The camera while the ring is open (SKIES_LIVE=ring_camera=1), in place of the game's close-up of
 * the leader, which hides the slowed fight behind them: it stays behind the leader's back, where the
 * follow camera is, and pulls back until everyone fits in the picture (ring_camera_frame), moving
 * sideways only as far as that takes. It eases there from the follow camera, which eases back from it as the ring closes; from a scene it starts in place.
 * The ring's own cameras run on underneath, so the menus that wait for them still go on. The C stick
 * turns it. */
static void ring_back_camera(float *eye, float *look) {
    float from[2] = {walk[leader].x, walk[leader].z};
    float at[BATTLE_SLOTS][2]; /* each fighter from the leader: to the camera's left, and ahead */
    int count = 0;
    float back;
    float left;
    float ahead = 0.0f; /* the furthest fighter in front of the leader */
    float to_eye[3];
    float to_look[3];
    float ease = tune.cam_ease * 0.6f;
    float sx = stick(pad_now.substickX);
    float yaw;
    int slot;
    int i;

    battle_slot_position(leader, &from[0], &from[1]);
    if (fabsf(sx) > 0.2f) {
        cam_manual = wrap(cam_manual + sx * tune.cam_orbit);
        cam_yaw = wrap(cam_yaw + sx * tune.cam_orbit);
    }
    if (camera_fresh && lock >= 0) {
        float x;
        float z;

        if (battle_slot_position(lock, &x, &z)) { /* a scene came between: behind the leader as they stand now */
            cam_yaw = wrap(atan2f(x - from[0], z - from[1]) + cam_manual);
        }
    }
    yaw = cam_yaw + tune.ring_cam_side;
    for (slot = 0; slot < BATTLE_SLOTS; slot++) {
        float x;
        float z;

        if (!battle_slot_present(slot) || !battle_slot_position(slot, &x, &z)) {
            continue;
        }
        x -= from[0];
        z -= from[1];
        at[count][0] = x * cosf(yaw) - z * sinf(yaw);
        at[count][1] = x * sinf(yaw) + z * cosf(yaw);
        ahead = fmaxf(ahead, at[count++][1]);
    }
    ahead = fminf(ahead * 0.5f, 25.0f);
    ring_camera_frame(at, count, ahead, &back, &left);
    to_eye[0] = from[0] - sinf(yaw) * back;
    to_eye[1] = back * tune.ring_cam_rise;
    to_eye[2] = from[1] - cosf(yaw) * back;
    to_look[0] = from[0] + sinf(yaw) * ahead;
    to_look[1] = tune.cam_look_height;
    to_look[2] = from[1] + cosf(yaw) * ahead;
    to_eye[0] += cosf(yaw) * left;
    to_eye[2] -= sinf(yaw) * left;
    to_look[0] += cosf(yaw) * left;
    to_look[2] -= sinf(yaw) * left;
    for (i = 0; i < 3; i++) {
        cam_eye[i] = camera_fresh ? to_eye[i] : cam_eye[i] + (to_eye[i] - cam_eye[i]) * ease;
        cam_look[i] = camera_fresh ? to_look[i] : cam_look[i] + (to_look[i] - cam_look[i]) * ease;
    }
    camera_fresh = 0;
    camera_on = 1;
    memcpy(eye, cam_eye, sizeof(cam_eye));
    memcpy(look, cam_look, sizeof(cam_look));
    if (tune.log > 1 && skies_vi_frames() % 10 == 0) {
        ring_camera_trace(back, left);
    }
}

/* For traces: where the ring's camera wants to stand and where it has got to, and where in the
 * picture each fighter's feet are: 0 the middle, 1 the right or the top edge of the 4:3 picture. */
static void ring_camera_trace(float back, float left) {
    char text[400];
    float ahead[3];
    float across;
    float up;
    float length;
    float flat;
    int used;
    int slot;
    int i;

    battle_picture_slopes(&across, &up);
    for (i = 0; i < 3; i++) {
        ahead[i] = cam_look[i] - cam_eye[i];
    }
    flat = sqrtf(ahead[0] * ahead[0] + ahead[2] * ahead[2]);
    length = sqrtf(flat * flat + ahead[1] * ahead[1]);
    used = snprintf(text, sizeof(text), "back %.0f left %.0f, height %.0f;", back, left, cam_eye[1]);
    for (slot = 0; slot < BATTLE_SLOTS && used < (int)sizeof(text) - 40; slot++) {
        float x;
        float z;
        float along;
        float right;
        float depth;
        float high;

        if (!battle_slot_present(slot) || !battle_slot_position(slot, &x, &z)) {
            continue;
        }
        x -= cam_eye[0];
        z -= cam_eye[2];
        along = (x * ahead[0] + z * ahead[2]) / flat;
        right = (z * ahead[0] - x * ahead[2]) / flat;
        depth = (along * flat - cam_eye[1] * ahead[1]) / length;
        high = (-along * ahead[1] - cam_eye[1] * flat) / length;
        used += snprintf(text + used, sizeof(text) - used, " %d(%.2f,%.2f)", slot, right / (depth * across),
                         high / (depth * up));
    }
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: ring camera %s", skies_vi_frames(), text);
}

int skies_live_battle_followed(void) { return camera_on && follow_camera_wanted() ? leader : -1; }

/*
 * skies_live_battle_camera (port; --live-battles, called by battle_camera_apply_view_with_shake as the battle camera
 * is put into the view).
 * Game: none.
 * In: the eye and look-at the battle's camera chose.
 * Out: 1 when it replaced them with the follow camera's (behind and above the leader,
 *   turned so the leader and the locked target are both in frame; the C stick orbits
 *   and raises it); 0, leaving them alone, while a scene action or the results
 *   have the game's cameras. Taking over or handing back eases from where the game's
 *   camera was. While the ring is open it is pulled back behind the leader (ring_back_camera); with
 *   SKIES_LIVE=ring_camera=0 the ring has the game's.
 *   As the ring opens the follow camera stays where it is until the ring's own camera moves the
 *   game's, two frames later: the game's was left where the last scene had it, and showed the
 *   fight from the other side for those two (the deck, frames 17357 and 17358).
 * Side effects: the follow camera's state.
 * Confirmed: prototype, 2026-11-16 (docs/live-battles.md).
 */
int skies_live_battle_camera(float *eye, float *look) {
    float tx;
    float tz;
    float desired;
    float eye_target[3];
    float look_target[3];
    float sx;
    float sy;
    int i;

    if (tune.ring_camera && enabled && started && battle_running() && ring_open &&
        battle_phase() == BATTLE_PHASE_CHOOSE) {
        ring_back_camera(eye, look);
        return 1;
    }
    if (!follow_camera_wanted()) {
        if (camera_on && enabled && started && ring_open && skies_vi_frames() - camera_frame <= CAMERA_HOLD &&
            fabsf(eye[0] - stage_eye[0]) + fabsf(eye[1] - stage_eye[1]) + fabsf(eye[2] - stage_eye[2]) < 1.0f) {
            memcpy(eye, cam_eye, sizeof(cam_eye));
            memcpy(look, cam_look, sizeof(cam_look));
            return 1;
        }
        camera_on = 0;
        camera_fresh = 1;
        return 0;
    }
    if (camera_fresh) {
        memcpy(cam_eye, eye, sizeof(cam_eye));
        memcpy(cam_look, look, sizeof(cam_look));
        camera_fresh = 0;
    }
    memcpy(stage_eye, eye, sizeof(stage_eye));
    camera_frame = skies_vi_frames();
    camera_on = 1;
    if (lock >= 0 && battle_slot_position(lock, &tx, &tz)) {
        desired = atan2f(tx - walk[leader].x, tz - walk[leader].z);
    } else {
        desired = cam_yaw;
        tx = walk[leader].x + sinf(cam_yaw) * 30.0f;
        tz = walk[leader].z + cosf(cam_yaw) * 30.0f;
    }
    sx = stick(pad_now.substickX);
    sy = stick(pad_now.substickY);
    if (fabsf(sx) > 0.2f) {
        cam_manual = wrap(cam_manual + sx * tune.cam_orbit);
    }
    if (fabsf(sy) > 0.2f) {
        cam_raise += sy * 0.6f;
        if (cam_raise < -tune.cam_height + 6.0f) {
            cam_raise = -tune.cam_height + 6.0f;
        }
        if (cam_raise > 40.0f) {
            cam_raise = 40.0f;
        }
    }
    cam_yaw = wrap(cam_yaw + wrap(desired + cam_manual - cam_yaw) * tune.cam_turn);
    eye_target[0] = walk[leader].x - sinf(cam_yaw) * tune.cam_distance;
    eye_target[1] = tune.cam_height + cam_raise;
    eye_target[2] = walk[leader].z - cosf(cam_yaw) * tune.cam_distance;
    look_target[0] = walk[leader].x + (tx - walk[leader].x) * tune.cam_target_weight;
    look_target[1] = tune.cam_look_height;
    look_target[2] = walk[leader].z + (tz - walk[leader].z) * tune.cam_target_weight;
    for (i = 0; i < 3; i++) {
        cam_eye[i] += (eye_target[i] - cam_eye[i]) * tune.cam_ease;
        cam_look[i] += (look_target[i] - cam_look[i]) * tune.cam_ease;
    }
    memcpy(eye, cam_eye, sizeof(cam_eye));
    memcpy(look, cam_look, sizeof(cam_look));
    return 1;
}

const LiveHud *skies_live_battle_hud(void) {
    return &hud;
}
