/*
 * Rate settings (docs/cheats.md, "Rates"): how often random battles come, on foot and on
 * the world map, and how much experience, gold and magic experience a won battle gives,
 * each from off (or a quarter, for battles) to four times the console's. --hold-b-skips-battles
 * also stops the encounter clock while B is held on controller 1.
 *
 * Each rate is kept in quarters (4 is the console's), set by a flag before the game starts
 * (--encounter-rate, --exp-rate, --gold-rate, --magic-exp-rate) and changed during play on
 * the cheats menu's second page (cheat_menu.cpp). The game asks this file at the three places
 * it uses them, each call marked with a "skies: rates" comment; with every rate at 1x and the
 * button off, each hook returns the value the game would have used, so a recorded session
 * replays exactly.
 *
 * Encounters (encounter_scheduler_step, docs/game/random-encounters.md). Each moving frame
 * in an encounter zone adds 1 to a counter, and the frame starts a battle when a draw from
 * 0 to 100 comes under (counter - 30) x rate / 28800 (and from 480 moving frames the draw is
 * divided by counter x 6 / 480). The chance grows with the counter, so scaling the rate alone
 * scales the distance between battles only by its square root (4x the rate, half the
 * distance). To make k times the rate mean k times as many battles, the counter steps by k
 * each moving frame (a quarter step carried to the next frame) and the threshold is
 * multiplied by k: the chance after n moving frames is then the console's after k x n, so the
 * distance to each battle, the 30-frame grace and the step at 480 included, is the console's
 * divided by k. A held B steps the counter by 0 and multiplies by 0: no battle starts, and
 * the clock picks up where it stopped when B is let go.
 *
 * Rewards (battle_phase_victory_results on foot, ship_battle_apply_result for a ship
 * battle): the experience each member gets, the gold, and the magic experience (the
 * battle's level, which each member gains in the element of each active member's Moon
 * Stone, and twice in their own), each scaled before the results screen shows it. Rounded
 * to the nearest whole point; the game's own caps (99,999,999 experience and gold) still
 * apply.
 */

#include "../savestate/save_state.h"
#include "platform.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::rates"

extern unsigned char party_route[]; /* +0x04: the route id */

#define WORLD_MAP_ROUTE 99
#define ONE 4 /* quarters */

static int rates[SKIES_RATE_COUNT] = {ONE, ONE, ONE, ONE, ONE};
static int hold_b;   /* --hold-b-skips-battles */
static int b_held;   /* B on controller 1 as the game last read it */
static int carry[2]; /* the quarter steps not yet counted, on foot and on the world map */

/* The presets the menu steps through: battles from a quarter, rewards from off. */
static const int encounter_steps[] = {1, 2, 4, 8, 12, 16};
static const int reward_steps[] = {0, 2, 4, 8, 12, 16};

static const char *const names[SKIES_RATE_COUNT] = {
    "encounter rate on foot", "encounter rate on the world map", "EXP rate", "gold rate", "magic EXP rate",
};

static int is_encounter(int kind) { return kind == SKIES_RATE_ENCOUNTERS || kind == SKIES_RATE_WORLD_MAP; }

const char *skies_rate_name(int kind) { return kind >= 0 && kind < SKIES_RATE_COUNT ? names[kind] : "?"; }

int skies_rate_get(int kind) { return kind >= 0 && kind < SKIES_RATE_COUNT ? rates[kind] : ONE; }

/* "Off", "1/4x", "1/2x", "1x", "1.5x", "2x"..., for the menu and the log. */
const char *skies_rate_label(int quarters) {
    static char text[16];

    switch (quarters) {
    case 0:
        return "Off";
    case 1:
        return "1/4x";
    case 2:
        return "1/2x";
    case 3:
        return "3/4x";
    default:
        break;
    }
    if (quarters % ONE == 0) {
        snprintf(text, sizeof(text), "%dx", quarters / ONE);
    } else {
        snprintf(text, sizeof(text), "%d.%02dx", quarters / ONE, quarters % ONE * 25);
    }
    return text;
}

void skies_rate_set(int kind, int quarters) {
    int least = is_encounter(kind) ? 1 : 0;

    if (kind < 0 || kind >= SKIES_RATE_COUNT) {
        return;
    }
    if (quarters < least) {
        quarters = least;
    } else if (quarters > 4 * ONE) {
        quarters = 4 * ONE;
    }
    rates[kind] = quarters;
}

/* The next preset up (direction 1) or down (-1) from the current value, staying at the ends. */
void skies_rate_step(int kind, int direction) {
    const int *steps = is_encounter(kind) ? encounter_steps : reward_steps;
    int count = 6;
    int current = skies_rate_get(kind);
    int i;

    if (direction > 0) {
        for (i = 0; i < count; i++) {
            if (steps[i] > current) {
                skies_rate_set(kind, steps[i]);
                return;
            }
        }
    } else {
        for (i = count - 1; i >= 0; i--) {
            if (steps[i] < current) {
                skies_rate_set(kind, steps[i]);
                return;
            }
        }
    }
}

/* A rate from the command line: "off", or a multiple of a quarter from 0 to 4, with or
 * without a trailing x ("0.5", "2x"). Returns -1 when it is neither, or under `least`. */
static int parse(const char *text, int least) {
    char *end;
    double value;
    long quarters;

    if (strcmp(text, "off") == 0) {
        return least == 0 ? 0 : -1;
    }
    value = strtod(text, &end);
    if (end == text || (*end != '\0' && strcmp(end, "x") != 0)) {
        return -1;
    }
    quarters = lround(value * ONE);
    if ((double)quarters != value * ONE || quarters < least || quarters > 4 * ONE) {
        return -1;
    }
    return (int)quarters;
}

/* --encounter-rate <rate>[,<world map rate>], --exp-rate, --gold-rate, --magic-exp-rate. */
int skies_rates_configure(int kind, const char *text) {
    int least = is_encounter(kind) ? 1 : 0;
    const char *comma = kind == SKIES_RATE_ENCOUNTERS ? strchr(text, ',') : NULL;
    char first[32];
    int value;

    if (comma != NULL) {
        size_t length = (size_t)(comma - text);
        int sky;

        if (length >= sizeof(first)) {
            length = sizeof(first) - 1;
        }
        memcpy(first, text, length);
        first[length] = '\0';
        value = parse(first, least);
        sky = parse(comma + 1, least);
        if (value < 0 || sky < 0) {
            value = -1;
        } else {
            rates[SKIES_RATE_WORLD_MAP] = sky;
        }
    } else {
        value = parse(text, least);
        if (value >= 0 && kind == SKIES_RATE_ENCOUNTERS) {
            rates[SKIES_RATE_WORLD_MAP] = value;
        }
    }
    if (value < 0) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: \"%s\" is not a rate: give %s0.25 to 4 in quarters (0.5, 1, 2)",
                  names[kind], text, least == 0 ? "off or " : "");
        return 0;
    }
    rates[kind] = value;
    if (kind == SKIES_RATE_ENCOUNTERS) {
        char foot[16];

        snprintf(foot, sizeof(foot), "%s", skies_rate_label(rates[SKIES_RATE_ENCOUNTERS]));
        skies_log(SKIES_LOG_INFO, MODULE, "random battles %s on foot, %s on the world map", foot,
                  skies_rate_label(rates[SKIES_RATE_WORLD_MAP]));
    } else {
        skies_log(SKIES_LOG_INFO, MODULE, "%s %s", names[kind], skies_rate_label(value));
    }
    return 1;
}

void skies_rates_hold_b_enable(int on) {
    hold_b = on;
    if (on) {
        skies_log(SKIES_LOG_INFO, MODULE, "--hold-b-skips-battles: no random battle while B is held");
    }
}

/* Controller 1 as the game reads it (the cheats menu's pad hook passes it on while the
 * menu is closed, and 0 while the menu has the controller). */
void skies_rates_pad(unsigned int buttons) { b_held = hold_b && (buttons & 0x0200) != 0; /* PAD_BUTTON_B */ }

static int encounter_quarters(int *which) {
    int world_map = *(int32_t *)(party_route + 4) == WORLD_MAP_ROUTE;

    *which = world_map;
    if (b_held) {
        return 0;
    }
    return rates[world_map ? SKIES_RATE_WORLD_MAP : SKIES_RATE_ENCOUNTERS];
}

/* encounter_scheduler_step: how far one moving frame steps the counter (1 at 1x). */
unsigned int skies_rates_encounter_steps(void) {
    int which;
    int quarters = encounter_quarters(&which);

    if (quarters == ONE) {
        return 1;
    }
    carry[which] += quarters;
    quarters = carry[which] / ONE;
    carry[which] %= ONE;
    return (unsigned int)quarters;
}

/* encounter_scheduler_step: what the threshold is multiplied by (1 at 1x). */
float skies_rates_encounter_weight(void) {
    int which;

    return (float)encounter_quarters(&which) / (float)ONE;
}

/* A reward scaled by its rate, to the nearest whole point (the value itself at 1x). */
static int32_t scaled(int kind, int32_t value) {
    int64_t result;

    if (rates[kind] == ONE) {
        return value;
    }
    result = ((int64_t)value * rates[kind] + ONE / 2) / ONE;
    if (result > INT32_MAX) {
        result = INT32_MAX;
    }
    return (int32_t)result;
}

int32_t skies_rates_exp(int32_t value) { return scaled(SKIES_RATE_EXP, value); }
int32_t skies_rates_gold(int32_t value) { return scaled(SKIES_RATE_GOLD, value); }
int32_t skies_rates_magic_exp(int32_t value) { return scaled(SKIES_RATE_MAGIC_EXP, value); }

/* Save states (src/features/savestate): the encounter steps not yet counted. */
void skies_state_rates(SkiesState *state) {
    SKIES_STATE_VALUE(state, b_held);
    SKIES_STATE_VALUE(state, carry);
}
