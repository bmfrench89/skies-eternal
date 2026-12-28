/*
 * --scripts and --check-scripts in ship battles: the enemy ship plays its rounds through
 * its route's Lua script (docs/enemy-scripts.md, decision 0023).
 *
 * ship_enemy_fill_play_record (src/game/shipbattle/ship_turns.c) asks
 * skies_ship_script_play for the round's play before it asks the disc's rules
 * (ship_ai_evaluate_rule). With --scripts the hook takes the fingerprint of the loaded
 * rule file (ship_ai_rules, in host order; ship_rules.h), finds its script, and runs the
 * entry for this turn and round. A question is answered by the retail rule test itself:
 * the hook writes a rule with that test and value into a rule list of its own, points
 * ship_ai_rules at it for the call, and calls ship_ai_evaluate_rule, so the answer reads
 * the same state and draws the same random number the disc's rule would. Without a
 * script for the file, or for that turn and round, it returns NULL and the disc's rule
 * plays.
 *
 * When a script fails, the hook puts back the random-number state, reports the failure
 * once, and the disc's rules play that file for the rest of the session.
 *
 * --check-scripts runs the Lua in the shadow of the disc's rule: the hook saves the
 * random-number state, runs the Lua, puts the state back and returns NULL; when the
 * disc's rule has given its play, skies_ship_script_disc_chose compares the plays and
 * the random-number state, and a difference stops the run (FATAL). The game plays the
 * disc's play either way.
 */

#include "platform.h"
#include "../../formats/ship_rules.h"
#include "ship_api.h"
#include "script_api_generated.h"
#include "scripting.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MODULE "skies::scripts"

/* The loaded rule file (ship_route_file_load), in host order. */
extern void *ship_ai_rules;
/* game_rand's state (src/engine/platform/stdlib.c). */
extern int game_rand_state;
extern short *ship_ai_evaluate_rule(int turn, int round);

static lua_State *state;
static int checking;

#define FAILED_SLOTS 16
#include "../savestate/kept_begin.h" /* save states keep what stands for the battle's records */
static uint64_t failed[FAILED_SLOTS];
static int failed_count;
#include "../savestate/kept_end.h"
static unsigned long checked;

/* The rule list the questions are asked through: rule [turn][round] holds the question. */
#define ASK_TURNS 64
static short asking_rules[ASK_TURNS][SKIES_SHIP_ROUNDS][SKIES_SHIP_RULE_VALUES];

int skies_ship_scripts_open(const char *dir, int check) {
    checking = check;
    state = skies_script_open(NULL);
    if (state == NULL) {
        return 0;
    }
    skies_ship_api_install(state);
    if (skies_ship_scripts_load_with_mods(state, dir) == 0) {
        skies_log(SKIES_LOG_WARNING, MODULE,
                  "no ship-battle scripts in %s/retail/ships (converted by an older --extract-scripts?); the disc's rules "
                  "play every ship battle",
                  dir);
    }
    return 1;
}

static int has_failed(uint64_t fingerprint) {
    for (int i = 0; i < failed_count; i++) {
        if (failed[i] == fingerprint) {
            return 1;
        }
    }
    return 0;
}

typedef struct Asking {
    int turn, round;
    int count;
    short test[8], value[8];
    unsigned char answer[8];
} Asking;

static int ask_game(void *context, int test, int value) {
    Asking *asking = context;
    short *rule = asking_rules[asking->turn][asking->round];
    void *rules = ship_ai_rules;
    short *play;
    int answer;

    memset(rule, 0, sizeof(asking_rules[0][0]));
    rule[0] = (short)test;
    rule[1] = (short)value;
    rule[2] = 1; /* the pass play's kind; the fail play's is 0 */
    /* ship_ai_evaluate_rule takes row 0 for every turn when the list starts with -2. */
    if (asking->turn != 0 || asking->round != 0) {
        asking_rules[0][0][0] = -1;
    }
    ship_ai_rules = asking_rules;
    play = ship_ai_evaluate_rule(asking->turn, asking->round);
    ship_ai_rules = rules;
    answer = play[0] == 1;
    if (asking->count < 8) {
        asking->test[asking->count] = (short)test;
        asking->value[asking->count] = (short)value;
        asking->answer[asking->count] = (unsigned char)answer;
    }
    asking->count++;
    return answer;
}

static void write_questions(const Asking *asking, char *out, size_t size) {
    size_t n = 0;
    out[0] = 0;
    for (int i = 0; i < asking->count && i < 8 && n + 48 < size; i++) {
        n += (size_t)snprintf(out + n, size - n, "%stest %d (value %d)=%s", i ? ", " : "", asking->test[i],
                              asking->value[i], asking->answer[i] ? "yes" : "no");
    }
    if (asking->count == 0) {
        snprintf(out, size, "no questions");
    }
}

static struct {
    int pending;
    int turn, round;
    int result;
    short play[4];
    int random_after;
    uint64_t fingerprint;
    Asking asking;
    char error[512];
} shadow;

static short chosen[4];

/*
 * Called by ship_enemy_fill_play_record for the round's play. Returns the Lua's play
 * ({kind, unit, skill, rounds ahead}, as ship_ai_evaluate_rule returns one), or NULL
 * to let the disc's rule play.
 */
short *skies_ship_script_play(int turn, int round) {
    int count, result;
    uint64_t fingerprint;
    int random_before = game_rand_state;
    char error[512] = "";
    Asking asking;
    SkiesShipBackend backend = {ask_game, &asking};
    const short *loaded = ship_ai_rules;

    shadow.pending = 0;
    if (state == NULL || loaded == NULL || turn < 0 || turn >= ASK_TURNS) {
        return NULL;
    }
    count = skies_ship_rules_count(loaded, SKIES_SHIP_RULES_MAX);
    if (count <= 0) {
        return NULL;
    }
    fingerprint = skies_ship_rules_fingerprint((const SkiesShipRule *)loaded, count);
    if (has_failed(fingerprint) || !skies_ship_ai_has(state, fingerprint)) {
        return NULL;
    }
    memset(&asking, 0, sizeof(asking));
    asking.turn = turn;
    asking.round = round;
    result = skies_ship_ai_decide(state, fingerprint, turn, round, &backend, chosen, error, sizeof(error));
    if (result == SKIES_SHIP_NONE) {
        game_rand_state = random_before;
        return NULL;
    }
    if (checking) {
        shadow.pending = 1;
        shadow.turn = turn;
        shadow.round = round;
        shadow.result = result;
        memcpy(shadow.play, chosen, sizeof(chosen));
        shadow.random_after = game_rand_state;
        shadow.fingerprint = fingerprint;
        shadow.asking = asking;
        snprintf(shadow.error, sizeof(shadow.error), "%s", error);
        game_rand_state = random_before;
        return NULL;
    }
    if (result == SKIES_SHIP_DECIDED) {
        return chosen;
    }
    game_rand_state = random_before;
    if (failed_count < FAILED_SLOTS) {
        failed[failed_count++] = fingerprint;
    }
    skies_log(SKIES_LOG_ERROR, MODULE, "%s; the disc's rules play this ship battle from now on", error);
    return NULL;
}

/*
 * Called by ship_enemy_fill_play_record with the disc's play when the hook returned
 * NULL. With --check-scripts, compares it with the shadow run's.
 */
void skies_ship_script_disc_chose(int turn, int round, const short *play) {
    char questions[512];

    if (!shadow.pending || shadow.turn != turn || shadow.round != round) {
        return;
    }
    shadow.pending = 0;
    checked++;
    if (shadow.result == SKIES_SHIP_DECIDED && memcmp(shadow.play, play, sizeof(shadow.play)) == 0 &&
        shadow.random_after == game_rand_state) {
        if (checked == 1 || checked % 10 == 0) {
            skies_log(SKIES_LOG_INFO, MODULE, "--check-scripts: %lu enemy ship plays, all as the disc's", checked);
        }
        return;
    }
    write_questions(&shadow.asking, questions, sizeof(questions));
    skies_log(SKIES_LOG_FATAL, MODULE,
              "--check-scripts: rules %016llx, turn %d, round %d: the disc's rule played {%d, %d, %d, %d} (random "
              "state %08x); the Lua %s {%d, %d, %d, %d} (random state %08x) after asking %s%s%s",
              (unsigned long long)shadow.fingerprint, turn + 1, round + 1, play[0], play[1], play[2], play[3],
              (unsigned int)game_rand_state, shadow.result == SKIES_SHIP_DECIDED ? "played" : "failed; it had",
              shadow.play[0], shadow.play[1], shadow.play[2], shadow.play[3], (unsigned int)shadow.random_after,
              questions, shadow.error[0] ? ": " : "", shadow.error);
    skies_exit(1);
}
