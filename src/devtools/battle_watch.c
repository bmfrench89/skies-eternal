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
 *   stands SLOT TURN FRAMES ...              a turn has gone on for STANDS frames: what the battle
 *   waits SLOT ...                           waits for, a line, and a line a slot (write_stand)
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
#define STANDS 900 /* frames of one turn, the longest scenes' and more, before it says what it waits for */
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
static unsigned int turn_frames;    /* the turn in hand has gone on for */
static int ordered;                 /* the round's commands have been written */
static int there[BATTLE_SLOTS];
static int last_hp[BATTLE_SLOTS];
static EnemyKind kinds[MAX_KINDS];
static int kind_count;
static unsigned int progress;       /* goes up with anything that happens */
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

/* Who is there now, against the last look: arrivals, knock-outs, and HP when `with_hp`. */
static void look_at_slots(int with_hp) {
    char text[MAX_MOVES * 6 + 8], name[32];
    int slot;
    for (slot = 0; slot < BATTLE_SLOTS; slot++) {
        int now = battle_slot_present(slot), hp = battle_slot_hp(slot, NULL);
        if (now && !there[slot]) {
            progress++;
            if (slot >= BATTLE_PARTY_SLOTS) {
                EnemyKind *kind = kind_of(slot);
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
            skies_events_note("down %d", slot);
        } else if (now && with_hp && hp != last_hp[slot]) {
            progress++;
            skies_events_note("hp %d %d", slot, hp);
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

/* A turn that does not end: the task the acting slot's piece runs and its state, the battle's waits
 * and loaders; then each slot's piece task, its motion record (the motion asked for, whether it is
 * done), its character's event, that event's step and flags, whom a reaction waits for, and its place. */
static void write_stand(void) {
    int acting = battle_acting_slot(), waiting, wait_76, wait_78, flags, busy, resources, phase, slot;
    void *callback;
    battle_waits(&waiting, &wait_76, &wait_78, &flags);
    battle_loaders_trace(&busy, &resources, &phase);
    skies_events_note("stands %d %d %u phase %d step %d waits 0x%x %d %d flags 0x%x busy 0x%x resources %d", acting, last_turn,
                      turn_frames, battle_phase(), battle_phase_step(), waiting, wait_76, wait_78, flags, busy, resources);
    for (slot = 0; slot < BATTLE_SLOTS; slot++) {
        int motion, ready, event, flags_ec, flags_f0, ended, step, waits_for, state;
        float x = 0.0f, z = 0.0f;
        if (!there[slot]) {
            continue;
        }
        state = battle_piece_task_state(slot, &callback);
        battle_slot_motion_trace(slot, &motion, &ready, &event);
        battle_slot_character_trace(slot, &flags_ec, &flags_f0, &ended, &step, &waits_for);
        battle_slot_position(slot, &x, &z);
        skies_events_note("waits %d task %d %s motion %d ready %d event %d step %d ended %d flags 0x%x 0x%x for %d at %.1f %.1f",
                          slot, state, battle_task_callback_name(callback), motion, ready, event, step, ended,
                          (unsigned int)flags_ec, (unsigned int)flags_f0, waits_for, (double)x, (double)z);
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
        last_turn = turn;
        turn_frames = 0;
        progress++;
        if (count != NULL) {
            ++*count;
        }
        skies_events_note("turn %d %d %d %d %s", slot, kind, id, battle_command_target(slot),
                          word(battle_enemy_move_name(slot), name, sizeof(name)));
    }
    if ((phase == BATTLE_PHASE_WAIT_ACTION || phase == BATTLE_PHASE_AFTER_ACTION) && ++turn_frames % STANDS == 0) {
        write_stand();
    }
    if (phase != last_phase) {
        progress++;
        last_phase = phase;
    }
    if (phase == BATTLE_PHASE_VICTORY || phase == BATTLE_PHASE_LOST || phase == BATTLE_PHASE_RAN) {
        end(phase == BATTLE_PHASE_VICTORY ? "won" : phase == BATTLE_PHASE_LOST ? "lost" : "ran", phase);
    }
}
