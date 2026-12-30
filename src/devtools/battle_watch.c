/*
 * What happens in a battle, watched from outside once a frame (docs/bot.md, "Phase 3"):
 * the battle section of the --trace-events file, and the counts the battle driver
 * (battle_driver.c) decides by.
 *
 * The lines (docs/routes.md has them with the rest of the trace):
 *
 *   fight EVENT FORMATION STAGE start MODE   a battle's phases began; MODE 0 the enemies
 *                                            strike first, 1 normal, 2 the party does
 *   member SLOT KIND HP NAME, enemy ...      a combatant is there, from the start or called in
 *   moves SLOT N...                          the commands its program can assign, by the
 *                                            program's numbers (battle_enemy_moves)
 *   round N                                  the round's order is set; then a line a slot:
 *   command SLOT KIND ID TARGET              what it was given (battle_access.h's kinds)
 *   turn SLOT KIND ID TARGET NAME            it acts
 *   hp SLOT HP                               its HP after an action that changed it
 *   down SLOT                                knocked out, or gone
 *   unseen KIND N...                         at the end: what an enemy kind's program can
 *                                            assign and no enemy of the kind was given
 *   fight won|lost|ran N                     how it ended, in round N ("left" when the
 *                                            battle mode ended without saying)
 *
 * It reads through battle_access.h, writes nothing of the game's and draws no random number.
 */

#include "../game/include/battle_access.h"
#include "bot.h"
#include "bridge.h"
#include "platform.h"

#include <stdio.h>
#include <string.h>

#define MAX_MOVES 64
#define MAX_KINDS 16
#define MAX_USES 32
#define HEAVY 45      /* percent of a member's full HP from which one action of an enemy is a heavy hit */
#define BEATS 2         /* times the same gap must come again before a command counts as regular */
#define TOLD 2          /* times a heavy hit must have been announced, and never not, to be expected only then */
#define MAX_WARNINGS 32
#define KEYS 0x140 /* spell and S-move ids, and item ids to 0x13F */

extern int main_mode;            /* 7 battle */
void skies_events_note(const char *format, ...) SKIES_PRINTF(1, 2); /* events.c: a line of the trace */

/* An enemy kind of the battle in hand: what its program can assign, and what it has. */
typedef struct {
    int character;
    int count;
    int commands[MAX_MOVES];
    unsigned char seen[MAX_MOVES];
} EnemyKind;

static int running;                 /* a battle's phases are being watched */
static unsigned int fights;         /* battles begun */
static int result;                  /* the last one's phase 7, 8 or 9; 0 while it runs, -1 left */
static int last_phase, last_turn;
static int ordered;                 /* the round's commands have been written */
static int there[BATTLE_SLOTS];
static int last_hp[BATTLE_SLOTS];
static EnemyKind kinds[MAX_KINDS];
static int kind_count;
static unsigned int progress;       /* goes up with anything that happens */
/* What a party member's last use of each command took from the enemies together, in this battle:
 * the attack at key 0 of its row, spells and S-moves by id. */
static struct { int amount, best, round, known, total; } dealt[BATTLE_PARTY_SLOTS][3][0x40];
/* What the enemies have done in this battle: each command of each kind of enemy, and once it has hit
 * a member heavily, how much it took from each, the round it last came in, the rounds since the time
 * before, and how often that gap has come again. `percent`: a hit foretold by the route, not yet seen. */
static struct {
    int character, kind, id, is_heavy, heavy[BATTLE_PARTY_SLOTS];
    int last, gap, again, percent;
    int told, bare, tell; /* how often it hit several heavily right after a tell, and without one */
    int struck, several; /* the members it has hit in the turn being played, a bit each; whether it ever hit two in one */
} uses[MAX_USES];
/* What an earlier try taught (the route's `heavy` lines): in event battle `event`, that kind hits for
 * `percent` of a member's full HP in round `first`, and every `gap` after it unless that is 0. */
static struct { int event, character, first, gap, percent; } warnings[MAX_WARNINGS];
static int warning_count;
/* and those that hit several, in any round (`storm`), but not between `first` and `again`, the earliest rounds
 * of a try in which such a hit came for the first and the second time: 0 when no try saw it twice */
static struct { int event, character, percent, first, again; } storms[MAX_WARNINGS];
static int event_now = -1;
static int attack_then[BATTLE_SLOTS]; /* each slot's attack in percent of its plain one, at the last look */
static int storm_count;
/* What each enemy did last, 0 `round` before its first turn, and whether that struck anybody. */
static struct { int kind, id, round, struck; } before[BATTLE_SLOTS];
/* The harmless commands that a heavy hit over several has come right after, by the same enemy: how often it did,
 * how often something else came, and the most such a hit took, in percent of a member's full HP. */
static struct { int kind, id, hits, misses, percent; } tells[MAX_WARNINGS];
static int tell_count, tell_now = -1, tell_kept; /* the one before the turn being played, -1 none; the turn has kept its word */
static int standing_then; /* the members up as the turn being played began */
static struct { int event, id, percent; } taught[MAX_WARNINGS]; /* and the moves that announce one (`tell`) */
static int taught_count;
static int callers[MAX_WARNINGS], caller_count; /* and the event battles whose boss calls for help (`calls`) */
/* What each member lost to all the enemies' actions of one round, on guard counted twice and a bit: this round
 * and the worst of the battle. */
static int lost_now[BATTLE_PARTY_SLOTS], lost_most[BATTLE_PARTY_SLOTS], lost_round;
static int lost_then[BATTLE_PARTY_SLOTS]; /* the worst as the turn being played began */
static int enemies_down, enemies_back; /* the enemies that fell in this battle, and those that came after one had */
static int use_count, use_now = -1; /* the one whose turn is being played */
static int turn_slot = -1, turn_kind, turn_id, turn_enemies; /* the turn being played, and their HP before it */
static unsigned int acted[3][KEYS]; /* the party's: spells, S-moves, items done, by id */

unsigned int skies_battle_watch_fights(void) {
    return fights;
}

int skies_battle_watch_result(void) {
    return result;
}

unsigned int skies_battle_watch_progress(void) {
    return progress;
}

static unsigned int *acted_at(int kind, int id) {
    int row = kind == BATTLE_COMMAND_MAGIC ? 0 : kind == BATTLE_COMMAND_SMOVE ? 1 : kind == BATTLE_COMMAND_ITEM ? 2 : -1;
    return row >= 0 && id >= 0 && id < KEYS ? &acted[row][id] : NULL;
}

/* How often the party has done a spell, S-move or item in this run. */
unsigned int skies_battle_watch_acted(int kind, int id) {
    unsigned int *at = acted_at(kind, id);
    return at != NULL ? *at : 0;
}

int skies_battle_watch_enemies_hp(void) {
    int slot, total = 0;
    for (slot = BATTLE_PARTY_SLOTS; slot < BATTLE_SLOTS; slot++) {
        total += battle_slot_present(slot) ? battle_slot_hp(slot, NULL) : 0;
    }
    return total;
}

/* Whether an enemy came into this battle after its first round, or after another had fallen: a boss that calls for help. */
int skies_battle_watch_calls_help(void) {
    return enemies_back != 0;
}

static int dealt_row(int kind) {
    return kind == BATTLE_COMMAND_ATTACK ? 0 : kind == BATTLE_COMMAND_MAGIC ? 1 : kind == BATTLE_COMMAND_SMOVE ? 2 : -1;
}

/* The HP the enemies lost to a member's last attack, spell or S-move of that id in this battle,
 * with the round it was in; -1 when they have not done it. */
int skies_battle_watch_dealt(int slot, int kind, int id, int *round) {
    int row = dealt_row(kind), at = row == 0 ? 0 : id;
    if (row < 0 || slot < 0 || slot >= BATTLE_PARTY_SLOTS || at < 0 || at >= 0x40 ||
        !dealt[slot][row][at].known) {
        return -1;
    }
    *round = dealt[slot][row][at].round;
    return dealt[slot][row][at].amount;
}

/* The most such a move of theirs has taken in this battle; -1 when they have not done it. */
int skies_battle_watch_best(int slot, int kind, int id) {
    int round;
    return skies_battle_watch_dealt(slot, kind, id, &round) < 0 ? -1 : dealt[slot][dealt_row(kind)][dealt_row(kind) == 0 ? 0 : id].best;
}

/* What it took on average, once they have done it twice, misses and all; -1 before that. */
int skies_battle_watch_mean(int slot, int kind, int id) {
    int round, row = dealt_row(kind), at = row == 0 ? 0 : id;
    return skies_battle_watch_dealt(slot, kind, id, &round) < 0 || dealt[slot][row][at].known < 2
               ? -1 : dealt[slot][row][at].total / dealt[slot][row][at].known;
}

static void settle_turn(void) {
    int row = dealt_row(turn_kind);
    if (turn_slot >= BATTLE_PARTY_SLOTS && turn_slot < BATTLE_SLOTS && use_now >= 0) {
        if (tell_now >= 0 && !tell_kept && !(standing_then == 1 && uses[use_now].struck != 0)) { /* one alone can't show it */
            tells[tell_now].misses++;
        }
        before[turn_slot].kind = turn_kind;
        before[turn_slot].id = turn_id;
        before[turn_slot].round = battle_round_number();
        before[turn_slot].struck = uses[use_now].struck != 0;
    }
    if (turn_slot >= 0 && turn_slot < BATTLE_PARTY_SLOTS && row >= 0 && (row == 0 || (turn_id >= 0 && turn_id < 0x40))) {
        int lost = turn_enemies - skies_battle_watch_enemies_hp(), at = row == 0 ? 0 : turn_id;
        dealt[turn_slot][row][at].amount = lost > 0 ? lost : 0;
        dealt[turn_slot][row][at].round = battle_round_number();
        dealt[turn_slot][row][at].known++;
        dealt[turn_slot][row][at].total += lost > 0 ? lost : 0;
        if (lost > dealt[turn_slot][row][at].best) {
            dealt[turn_slot][row][at].best = lost;
        }
    }
    turn_slot = -1;
}

/* The moves the enemies' programs can assign that none of the kind has been given yet, over
 * the kinds still standing. */
int skies_battle_watch_unseen(void) {
    int total = 0, i, k, slot;
    for (k = 0; k < kind_count; k++) {
        for (slot = BATTLE_PARTY_SLOTS; slot < BATTLE_SLOTS; slot++) {
            if (there[slot] && battle_slot_character(slot) == kinds[k].character) {
                break;
            }
        }
        for (i = 0; slot < BATTLE_SLOTS && i < kinds[k].count; i++) {
            total += !kinds[k].seen[i];
        }
    }
    return total;
}

static EnemyKind *kind_of(int slot) {
    int character = battle_slot_character(slot), i;
    for (i = 0; i < kind_count; i++) {
        if (kinds[i].character == character) {
            return &kinds[i];
        }
    }
    if (kind_count == MAX_KINDS) {
        return NULL;
    }
    kinds[kind_count].character = character;
    kinds[kind_count].count = battle_enemy_moves(slot, kinds[kind_count].commands, MAX_MOVES);
    memset(kinds[kind_count].seen, 0, sizeof(kinds[kind_count].seen));
    return &kinds[kind_count++];
}

/* A name as one word of a line. */
static const char *word(const char *name, char *out, size_t size) {
    size_t i;
    for (i = 0; name[i] != '\0' && i + 1 < size; i++) {
        out[i] = name[i] == ' ' ? '_' : name[i];
    }
    out[i] = '\0';
    return i != 0 ? out : "-";
}

static void list(char *out, size_t size, const EnemyKind *kind, int unseen_only) {
    size_t used = 0;
    int i;
    out[0] = '\0';
    for (i = 0; i < kind->count && used + 8 < size; i++) {
        if (!unseen_only || !kind->seen[i]) {
            used += (size_t)snprintf(out + used, size - used, " %d", kind->commands[i]);
        }
    }
}

/* The most HP one action has taken from a member in this battle, of those that took no more than
 * `limit`; a blow that felled them counts as what they had. One over several is left to looming. */
int skies_battle_watch_worst_hit(int slot, int limit) {
    int i, most = 0;
    for (i = 0; i < use_count && slot >= 0 && slot < BATTLE_PARTY_SLOTS; i++) {
        if (!uses[i].several && uses[i].heavy[slot] <= limit && uses[i].heavy[slot] > most) {
            most = uses[i].heavy[slot];
        }
    }
    return most;
}

/* The most HP a member lost in one round of this battle, had they not been on guard. */
int skies_battle_watch_worst_round(int slot) {
    return slot >= 0 && slot < BATTLE_PARTY_SLOTS ? lost_most[slot] : 0;
}

/* A heavy command came, in one more round. */
static void note_beat(int use) {
    int round = battle_round_number(), gap = round - uses[use].last;
    if (uses[use].last > 0 && gap > 0) {
        uses[use].again = gap == uses[use].gap ? uses[use].again + 1 : 0;
        uses[use].gap = gap;
    }
    uses[use].last = round;
}

int skies_battle_watch_warn(int event, int character, int first, int gap, int percent) {
    if (warning_count == MAX_WARNINGS || first < 1 || gap < 0 || percent < 1 || percent > 100) {
        return 0;
    }
    warnings[warning_count].event = event;
    warnings[warning_count].character = character;
    warnings[warning_count].first = first;
    warnings[warning_count].gap = gap;
    warnings[warning_count++].percent = percent;
    return 1;
}

int skies_battle_watch_warn_storm(int event, int character, int percent, int first, int again) {
    if (storm_count == MAX_WARNINGS || percent < 1 || percent > 100) {
        return 0;
    }
    storms[storm_count].event = event;
    storms[storm_count].character = character;
    storms[storm_count].first = first;
    storms[storm_count].again = again;
    storms[storm_count++].percent = percent;
    return 1;
}

int skies_battle_watch_warn_tell(int event, int id, int percent) {
    if (taught_count == MAX_WARNINGS || percent < 1 || percent > 100) {
        return 0;
    }
    taught[taught_count].event = event;
    taught[taught_count].id = id;
    taught[taught_count++].percent = percent;
    return 1;
}

int skies_battle_watch_warn_calls(int event) {
    if (caller_count == MAX_WARNINGS) {
        return 0;
    }
    callers[caller_count++] = event;
    return 1;
}

/* A battle that begins knowing some of its heavy hits, and that its boss calls for help. */
static void recall(int event) {
    int i;
    event_now = event;
    for (i = 0; i < caller_count; i++) {
        enemies_back += callers[i] == event;
    }
    for (i = 0; i < taught_count && tell_count < MAX_WARNINGS; i++) {
        if (taught[i].event == event) {
            tells[tell_count].kind = BATTLE_COMMAND_ENEMY_ACTION;
            tells[tell_count].id = taught[i].id;
            tells[tell_count].hits = TOLD;
            tells[tell_count].misses = 0;
            tells[tell_count++].percent = taught[i].percent;
        }
    }
    for (i = 0; i < warning_count; i++) {
        if (warnings[i].event == event && use_count < MAX_USES) {
            memset(&uses[use_count], 0, sizeof(uses[use_count]));
            uses[use_count].character = warnings[i].character;
            uses[use_count].kind = uses[use_count].id = -1;
            uses[use_count].is_heavy = 1;
            uses[use_count].last = warnings[i].first;
            uses[use_count].gap = warnings[i].gap;
            uses[use_count++].percent = warnings[i].percent;
        }
    }
    for (i = 0; i < storm_count; i++) {
        if (storms[i].event == event && use_count < MAX_USES) {
            memset(&uses[use_count], 0, sizeof(uses[use_count])); /* no round: heavy_in leaves it out */
            uses[use_count].character = storms[i].character;
            uses[use_count].kind = uses[use_count].id = -1;
            uses[use_count].is_heavy = uses[use_count].several = 1;
            uses[use_count++].percent = storms[i].percent;
        }
    }
}

/* The tell an enemy's last action was, if it was one; -1 for none. */
static int tell_of(int slot) {
    int i;
    for (i = 0; i < tell_count && before[slot].round > 0 && !before[slot].struck; i++) {
        if (tells[i].kind == before[slot].kind && tells[i].id == before[slot].id) {
            return i;
        }
    }
    return -1;
}

/* The turn being played is a heavy hit over several. What the same enemy did just before announced it, when that was
 * a move of its own that struck nobody: in event battle 17 Engage came before all 18 Death Waltzes, 2,000 to 2,900
 * HP from each of the four. What it takes then doesn't count for a usual round's losses. A hit that also comes
 * unannounced (Ramirez's, after a boost or not) has no tell. */
static void note_told(int percent) {
    if (!tell_kept) {
        tell_kept = 1;
        if (tell_now < 0 && uses[use_now].bare == 0 && before[turn_slot].round > 0 && !before[turn_slot].struck &&
            before[turn_slot].kind == BATTLE_COMMAND_ENEMY_ACTION && tell_count < MAX_WARNINGS) {
            memset(&tells[tell_count], 0, sizeof(tells[tell_count]));
            tells[tell_count].kind = before[turn_slot].kind;
            tells[tell_count].id = before[turn_slot].id;
            tell_now = tell_count++;
            memcpy(lost_most, lost_then, sizeof(lost_most));
        }
        if (tell_now >= 0) {
            tells[tell_now].hits++;
            uses[use_now].told++;
            uses[use_now].tell = tell_now;
            skies_events_note("told %d %d %d %d", uses[use_now].character, uses[use_now].id, tells[tell_now].id, tells[tell_now].hits);
        } else {
            uses[use_now].bare++;
            if (uses[use_now].told > 0) {
                tells[uses[use_now].tell].misses = tells[uses[use_now].tell].hits;
            }
        }
    }
    if (tell_now >= 0 && percent > tells[tell_now].percent) {
        tells[tell_now].percent = percent > 100 ? 100 : percent;
    }
}

static void note_heavy(int use, int percent) {
    skies_events_note("heavy %d %d %d %d %d", uses[use].character, battle_round_number(), percent > 100 ? 100 : percent, uses[use].kind,
                      uses[use].id);
}

/* What an enemy's blow takes with their attack as it is now, in percent of a plain one. 293 took 1.22 to 1.37 of its
 * first once 295 had raised the attack to 124%; Vyse's 38 0.45 with a quarter less and 1.4 with a quarter more. */
static int blow_percent(int slot) {
    int percent = 100 + (battle_attack_percent(slot) - 100) * 5 / 4;
    return percent < 20 ? 20 : percent;
}

/* What a member lost to an enemy's action. On guard it counts a little over twice, near enough what it takes
 * from one who is not: event battle 162's 293 took 1,123 from Vyse on guard and 2,282 without, and noted as 1,123 it looked like nothing to be healed or to guard for. */
static void note_hit(int slot, int lost) {
    int maximum = 0;
    if (slot >= BATTLE_PARTY_SLOTS) {
        return;
    }
    battle_slot_hp(slot, &maximum);
    lost = battle_command_kind(slot) == BATTLE_COMMAND_GUARD ? lost * 21 / 10 : lost;
    lost = turn_slot >= BATTLE_PARTY_SLOTS ? lost * 100 / blow_percent(turn_slot) : lost;
    if (use_now >= 0 && lost > 0 && tell_now < 0) {
        if (lost_round != battle_round_number()) {
            lost_round = battle_round_number();
            memset(lost_now, 0, sizeof(lost_now));
        }
        lost_now[slot] += lost;
        lost_most[slot] = lost_now[slot] > lost_most[slot] ? lost_now[slot] : lost_most[slot];
    }
    if (use_now >= 0 && maximum > 0) {
        if (lost * 100 >= maximum * HEAVY) {
            note_heavy(use_now, lost * 100 / maximum);
            if (!uses[use_now].is_heavy) {
                uses[use_now].is_heavy = 1;
                note_beat(use_now);
            }
        }
        if (lost > uses[use_now].heavy[slot]) {
            uses[use_now].heavy[slot] = lost;
        }
        uses[use_now].several |= (uses[use_now].struck & ~(1 << slot)) != 0 && lost > 0;
        uses[use_now].struck |= lost > 0 ? 1 << slot : 0;
        if (lost * 100 >= maximum * HEAVY && (tell_now >= 0 || (uses[use_now].struck & (uses[use_now].struck - 1)) != 0)) {
            note_told(lost * 100 / maximum);
        }
    }
}

static void note_use(int slot, int kind, int id) {
    int character = battle_slot_character(slot), i;
    for (i = 0; i < use_count && (uses[i].character != character || uses[i].kind != kind || uses[i].id != id); i++) {
    }
    if (i == MAX_USES) {
        return;
    }
    if (i == use_count) {
        use_count++;
        memset(&uses[i], 0, sizeof(uses[i]));
        uses[i].character = character;
        uses[i].kind = kind;
        uses[i].id = id;
    } else if (uses[i].is_heavy) {
        note_beat(i); /* on guard it takes less, and counts all the same */
        note_heavy(i, 0);
    }
    uses[i].struck = 0;
    use_now = i;
    tell_now = tell_of(slot);
    tell_kept = 0;
    memcpy(lost_then, lost_most, sizeof(lost_then));
    standing_then = 0;
    for (i = 0; i < BATTLE_PARTY_SLOTS; i++) {
        standing_then += battle_slot_present(i) && battle_slot_hp(i, NULL) > 0;
    }
}

/* What the heavy hits announced for this round would take from a member between them, 0 for none. */
int skies_battle_watch_announced(int member) {
    int i, slot, total = 0, maximum = 0;
    battle_slot_hp(member, &maximum);
    for (slot = BATTLE_PARTY_SLOTS; slot < BATTLE_SLOTS; slot++) {
        int tell = battle_slot_present(slot) && battle_slot_hp(slot, NULL) > 0 ? tell_of(slot) : -1, amount = 0;
        if (tell < 0 || tells[tell].hits < TOLD || tells[tell].misses > 0) {
            continue;
        }
        for (i = 0; i < use_count; i++) {
            if (uses[i].told > 0 && uses[i].character == battle_slot_character(slot) && uses[i].heavy[member] > amount) {
                amount = uses[i].heavy[member];
            }
        }
        amount = amount > 0 ? amount : maximum * tells[tell].percent / 100;
        total += amount * blow_percent(slot) / 100;
    }
    return total;
}

/* Whether the enemies of this battle have a heavy hit that they announce. */
int skies_battle_watch_tells(void) {
    int i;
    for (i = 0; i < tell_count; i++) {
        if (tells[i].hits >= TOLD && tells[i].misses == 0) {
            return 1;
        }
    }
    return 0;
}

/* The heavy hit a member has to expect in a round, 0 for none: one the route foretold, or a command
 * that keeps coming after the same number of rounds, BEATS times again. Most bosses pick at random and
 * have no such rhythm: the Coliseum's second one did Tackle in rounds 2, 7, 9, 12, 17 and 26, and Sonic
 * Wave in 4, 6, 7, 9 and 11, where one repeated gap was chance. The amount is the most the command has
 * taken from the member, or from anybody when it has not hit them yet. */
int skies_battle_watch_heavy_in(int round, int member) {
    int i, k, slot, most = 0, maximum = 0;
    battle_slot_hp(member, &maximum);
    if (round == battle_round_number()) {
        most = skies_battle_watch_announced(member);
    }
    for (i = 0; i < use_count; i++) {
        int since = round - uses[i].last, amount = maximum * uses[i].percent / 100;
        for (slot = BATTLE_PARTY_SLOTS; slot < BATTLE_SLOTS; slot++) {
            if (battle_slot_present(slot) && battle_slot_character(slot) == uses[i].character) {
                break;
            }
        }
        if (slot == BATTLE_SLOTS || !uses[i].is_heavy || since < 0 || (since == 0 && uses[i].percent == 0) ||
            (since > 0 && (uses[i].gap < 2 || since % uses[i].gap != 0 || (uses[i].percent == 0 && uses[i].again < BEATS)))) {
            continue;
        }
        if (uses[i].percent == 0) {
            amount = uses[i].heavy[member];
            for (k = 0; k < BATTLE_PARTY_SLOTS && uses[i].heavy[member] == 0; k++) {
                amount = uses[i].heavy[k] > amount ? uses[i].heavy[k] : amount;
            }
        }
        most = amount > most ? amount : most;
    }
    return most;
}

/* Whether no try has seen an enemy's hit over several in a round, after its first and before its second. */
static int quiet(int character, int round) {
    int i;
    for (i = 0; i < storm_count; i++) {
        if (storms[i].event == event_now && storms[i].character == character && round > storms[i].first && round < storms[i].again) {
            return 1;
        }
    }
    return 0;
}

/* The most a heavy command that hits several at once has taken from a member, while whoever has it stands:
 * unlike heavy_in's, it may come in any round. Event battle 162's boss did 293 in rounds 1 and 17 of one try,
 * and in 1, 7 and 8, 1, 6 and 7, and 1 and 4 of the next. One with a rhythm is left to heavy_in. What an
 * earlier try saw (`storm`) is a part of somebody's HP, and that somebody most likely had the fewest. What a
 * boosted or a lowered enemy would take is worked out from a plain blow. */
int skies_battle_watch_looming(int member, int round) {
    int i, slot, most = 0, fewest = 0;
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        int maximum = 0;
        battle_slot_hp(slot, &maximum);
        fewest = maximum > 0 && (fewest == 0 || maximum < fewest) ? maximum : fewest;
    }
    for (i = 0; i < use_count && member >= 0 && member < BATTLE_PARTY_SLOTS; i++) {
        int foretold = uses[i].last == 0 ? fewest * uses[i].percent / 100 : 0;
        int amount = uses[i].heavy[member] > foretold ? uses[i].heavy[member] : foretold;
        if (!uses[i].is_heavy || !uses[i].several || quiet(uses[i].character, round) || (uses[i].gap >= 2 && uses[i].again >= BEATS) ||
            (uses[i].told >= TOLD && uses[i].bare == 0)) { /* it never comes without its announcement */
            continue;
        }
        for (slot = BATTLE_PARTY_SLOTS; slot < BATTLE_SLOTS; slot++) {
            if (battle_slot_present(slot) && battle_slot_hp(slot, NULL) > 0 && battle_slot_character(slot) == uses[i].character &&
                amount * blow_percent(slot) / 100 > most) {
                most = amount * blow_percent(slot) / 100;
            }
        }
    }
    return most;
}

/* Who is there now, against the last look: arrivals, knock-outs, and HP when `with_hp`. */
static void look_at_slots(int with_hp) {
    char text[MAX_MOVES * 6 + 8], name[32];
    int slot;
    for (slot = 0; slot < BATTLE_SLOTS; slot++) {
        int now = battle_slot_present(slot), hp = battle_slot_hp(slot, NULL), attack = battle_attack_percent(slot);
        if (now && attack != attack_then[slot]) {
            skies_events_note("attack %d %d", slot, attack);
            attack_then[slot] = attack;
        }
        if (now && !there[slot]) {
            progress++;
            if (slot >= BATTLE_PARTY_SLOTS) {
                EnemyKind *kind = kind_of(slot);
                enemies_back += enemies_down > 0 || battle_round_number() > 1;
                skies_events_note("enemy %d %d %d %s", slot, battle_slot_character(slot), hp,
                                  word(battle_slot_name(slot), name, sizeof(name)));
                if (kind != NULL) {
                    list(text, sizeof(text), kind, 0);
                    skies_events_note("moves %d%s", slot, text);
                }
            } else {
                skies_events_note("member %d %d %d %s", slot, battle_slot_character(slot), hp,
                                  word(battle_slot_name(slot), name, sizeof(name)));
            }
            last_hp[slot] = hp;
        } else if (!now && there[slot]) {
            progress++;
            note_hit(slot, last_hp[slot]);
            enemies_down += slot >= BATTLE_PARTY_SLOTS;
            skies_events_note("down %d", slot);
        } else if (now && with_hp && hp != last_hp[slot]) {
            progress++;
            skies_events_note("hp %d %d", slot, hp);
            note_hit(slot, last_hp[slot] - hp);
            last_hp[slot] = hp;
        }
        there[slot] = now;
    }
}

static void begin(void) {
    int event, stage, formation = battle_formation_ids(&event, &stage);
    running = 1;
    fights++;
    result = 0;
    last_phase = BATTLE_PHASE_INIT;
    last_turn = -1;
    ordered = 0;
    kind_count = 0;
    memset(there, 0, sizeof(there));
    memset(dealt, 0, sizeof(dealt));
    memset(lost_most, 0, sizeof(lost_most));
    lost_round = -1;
    enemies_down = enemies_back = 0;
    use_count = 0;
    use_now = -1;
    turn_slot = -1;
    tell_count = 0;
    tell_now = -1;
    memset(before, 0, sizeof(before));
    recall(event);
    skies_events_note("fight %d %d %d start %d", event, formation, stage, battle_start_mode());
}

static void end(const char *how, int phase) {
    char text[MAX_MOVES * 6 + 8];
    int k;
    for (k = 0; k < kind_count; k++) {
        list(text, sizeof(text), &kinds[k], 1);
        if (text[0] != '\0') {
            skies_events_note("unseen %d%s", kinds[k].character, text);
        }
    }
    skies_events_note("fight %s %d", how, battle_round_number());
    result = phase;
    running = 0;
    progress++;
}

/* The round's order is set: what every slot was given. An enemy that guards is not in the
 * order, so what an enemy was given counts from here, not from its turn. */
static void write_commands(void) {
    int slot, i;
    progress++;
    skies_events_note("round %d", battle_round_number());
    skies_events_note("means %d %d %d %d %d", battle_party_spirit(), battle_slot_mp(0), battle_slot_mp(1),
                      battle_slot_mp(2), battle_slot_mp(3));
    for (slot = 0; slot < BATTLE_SLOTS; slot++) {
        int kind = battle_command_kind(slot);
        if (!battle_slot_present(slot) || kind < 0 || kind == BATTLE_COMMAND_CANNOT_ACT) {
            continue;
        }
        if (slot >= BATTLE_PARTY_SLOTS && battle_start_mode() == BATTLE_START_FIRST_STRIKE) {
            continue; /* a round the enemies sit out: their programs were not asked */
        }
        skies_events_note("command %d %d %d %d", slot, kind, battle_command_value(slot), battle_command_target(slot));
        /* 0x800 confused, 0x6500 cannot act: the program did not choose */
        if (slot >= BATTLE_PARTY_SLOTS && (battle_slot_flags(slot) & 0x6D00) == 0) {
            EnemyKind *entry = kind_of(slot);
            int number = battle_enemy_command_number(slot);
            for (i = 0; entry != NULL && i < entry->count; i++) {
                entry->seen[i] |= entry->commands[i] == number;
            }
        }
    }
}

void skies_battle_watch_frame(void) {
    int phase, turn;
    if (main_mode != 7 || !battle_running()) {
        if (running) {
            end("left", -1);
        }
        return;
    }
    phase = battle_phase();
    if (!running) {
        if (phase == BATTLE_PHASE_INIT || phase >= BATTLE_PHASE_VICTORY) {
            return; /* not set up yet, or already over */
        }
        begin();
    }
    look_at_slots(phase != last_phase);
    if (turn_slot >= 0 && phase != BATTLE_PHASE_START_ACTION && phase != BATTLE_PHASE_WAIT_ACTION &&
        phase != BATTLE_PHASE_AFTER_ACTION) {
        settle_turn();
    }
    if (phase == BATTLE_PHASE_CHOOSE || phase == BATTLE_PHASE_ORDER || phase == BATTLE_PHASE_UPKEEP) {
        ordered = 0;
        last_turn = -1;
    } else if (phase <= BATTLE_PHASE_AFTER_ACTION && !ordered) {
        ordered = 1;
        write_commands();
    }
    turn = battle_turn_position();
    if ((phase == BATTLE_PHASE_WAIT_ACTION || (phase == BATTLE_PHASE_START_ACTION && battle_phase_step() >= 1)) &&
        turn != last_turn) {
        int slot = battle_acting_slot(), kind = battle_command_kind(slot), id = battle_command_value(slot);
        unsigned int *count = slot < BATTLE_PARTY_SLOTS ? acted_at(kind, id) : NULL;
        char name[32];
        settle_turn();
        turn_slot = slot;
        turn_kind = kind;
        turn_id = id;
        turn_enemies = skies_battle_watch_enemies_hp();
        last_turn = turn;
        use_now = -1;
        if (slot >= BATTLE_PARTY_SLOTS) {
            note_use(slot, kind, id);
        }
        progress++;
        if (count != NULL) {
            ++*count;
        }
        skies_events_note("turn %d %d %d %d %s", slot, kind, id, battle_command_target(slot),
                          word(battle_enemy_move_name(slot), name, sizeof(name)));
    }
    if (phase != last_phase) {
        progress++;
        last_phase = phase;
    }
    if (phase == BATTLE_PHASE_VICTORY || phase == BATTLE_PHASE_LOST || phase == BATTLE_PHASE_RAN) {
        end(phase == BATTLE_PHASE_VICTORY ? "won" : phase == BATTLE_PHASE_LOST ? "lost" : "ran", phase);
    }
}
