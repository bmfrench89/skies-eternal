/*
 * What happens in a ship battle, watched from outside (docs/bot.md, "Phase 4"): the ship
 * battle section of the --trace-events file, and the counts the ship battle driver
 * (ship_driver.c) decides by. battle_watch.c is the same for battles.
 *
 * The lines (docs/routes.md has them with the rest of the trace):
 *
 *   shipfight ROUTE LETTER               a ship battle was set up
 *   ship SIDE ID HP MAX NAME             a ship is there: side 0 the party's, 1 the enemy's
 *   shipturn N SPIRIT MAX                turn N (from 1) was dealt, with the crew's Spirit; then a
 *                                        line a card:
 *   shipcard SIDE ROUND KIND WHO UNIT ID LAST   KIND and the rest as ship_access.h has them
 *   shipround N                          round N of the turn has played
 *   shiphp SIDE HP                       a ship's HP changed
 *   shipfight won|lost|ran|ended TURNS   how it ended: the enemy sank, the party's ship did,
 *                                        the party ran, or its script ended it; "left" when
 *                                        the scene went without a result
 *
 * It reads through ship_access.h, writes nothing of the game's and draws no random number.
 * The three hooks are called by the game (ship_turns.c, "skies:"), because the table a
 * battle's result is in is freed the moment it is read.
 */

#include "../game/include/ship_access.h"
#include "bot.h"
#include "platform.h"

#include <stdio.h>
#include <string.h>

#define KINDS 8
#define IDS 0x50

void skies_events_note(const char *format, ...) SKIES_PRINTF(1, 2); /* events.c: a line of the trace */

static int running;
static unsigned int fights;              /* ship battles set up */
static int result;                       /* the last one's SKIES_SHIP_*; 0 while it runs */
static unsigned int progress;            /* goes up with anything that happens */
static unsigned int played[KINDS][IDS];  /* the party's cards that have played, by kind and id */
static int turns, last_round;            /* turns dealt; ship_round at the last look */
static int last_hp[2], last_maximum[2], last_id[2];

int skies_ship_watch_running(void) {
    return running;
}

unsigned int skies_ship_watch_fights(void) {
    return fights;
}

int skies_ship_watch_outcome(void) {
    return result;
}

unsigned int skies_ship_watch_progress(void) {
    return progress;
}

/* Where a command is counted: a spell, gun or crew member by its number, an item from its
 * kind's first id. */
static unsigned int *played_at(int kind, int id) {
    int at = kind == SHIP_CARD_SHIP_ITEM ? id - 0x1E0 : kind == SHIP_CARD_ITEM ? id - 0xF0 : id < 0 ? 0 : id;
    return kind >= 0 && kind < KINDS && at >= 0 && at < IDS ? &played[kind][at] : NULL;
}

/* How often the party has done a command in this run. */
unsigned int skies_ship_watch_played(int kind, int id) {
    unsigned int *at = played_at(kind, id);
    return at != NULL ? *at : 0;
}

/* A round has played, with the party's card. */
static void credit(int round) {
    ShipCardView card;
    skies_events_note("shipround %d", round);
    if (ship_card_view(0, round, &card)) {
        unsigned int *at = played_at(card.kind, card.kind == SHIP_CARD_GUARD || card.kind == SHIP_CARD_FOCUS ? 0 : card.id);
        if (at != NULL) {
            ++*at;
        }
    }
}

static const char *word(const char *name, char *out, size_t size) {
    size_t i;
    for (i = 0; name[i] != '\0' && i + 1 < size; i++) {
        out[i] = name[i] == ' ' ? '_' : name[i];
    }
    out[i] = '\0';
    return i != 0 ? out : "-";
}

static void end(int how) {
    static const char *const names[] = {"-", "won", "ran", "lost", "ended", "left"};
    skies_events_note("shipfight %s %d", names[how], turns);
    result = how;
    running = 0;
    progress++;
}

/* ship_battle_create_table has made the battle's table (skies: ship_turns.c). */
void skies_ship_watch_set_up(void) {
    if (running) {
        end(SKIES_SHIP_LEFT);
    }
    running = 1;
    fights++;
    result = 0;
    turns = 0;
    last_round = -1;
    last_id[0] = last_id[1] = -1;
    last_hp[0] = last_hp[1] = last_maximum[0] = last_maximum[1] = -1;
    progress++;
    skies_events_note("shipfight %d %c", skies_sense_route_word(), skies_sense_route_letter() > ' ' ? skies_sense_route_letter() : '-');
}

/* ship_round_pull_pending_records has dealt both sides' cards for the turn (skies). */
void skies_ship_watch_dealt(void) {
    int side, round, maximum, spirit = ship_spirit(&maximum);
    progress++;
    last_round = ship_round();
    skies_events_note("shipturn %d %d %d", ++turns, spirit, maximum);
    for (round = 0; round < SHIP_MEMBERS; round++) {
        for (side = 0; side < 2; side++) {
            ShipCardView card;
            if (ship_card_view(side, round, &card)) {
                skies_events_note("shipcard %d %d %d %d %d %d %d", side, round, card.kind, card.who, card.unit, card.id,
                                  card.last);
            }
        }
    }
}

/* ship_battle_apply_result is about to read the table's result and free it (skies): `phase`
 * is the table's: 1 the enemy sank, 2 the party ran, 3 its ship sank, 0 neither. */
void skies_ship_watch_result(int phase) {
    if (!running) {
        return;
    }
    if (last_round >= 0 && phase != 0 && ship_rounds() > 0 && ship_round() == last_round) {
        credit(last_round % ship_rounds()); /* the round that ended it */
    }
    end(phase >= 1 && phase <= 3 ? phase : SKIES_SHIP_ENDED);
}

/* Each frame (events.c). */
void skies_ship_watch_frame(void) {
    int side, round;
    if (!running) {
        return;
    }
    if (!ship_battle_running()) {
        end(SKIES_SHIP_LEFT);
        return;
    }
    for (side = 0; side < 2; side++) {
        int maximum, hp = ship_side_hp(side, &maximum), id = ship_side_id(side);
        char name[24];
        if (hp < 0) {
            continue;
        }
        if (id != last_id[side] || maximum != last_maximum[side]) {
            progress++;
            skies_events_note("ship %d %d %d %d %s", side, id, hp, maximum, word(ship_side_name(side), name, sizeof(name)));
        } else if (hp != last_hp[side]) {
            progress++;
            skies_events_note("shiphp %d %d", side, hp);
        }
        last_id[side] = id;
        last_maximum[side] = maximum;
        last_hp[side] = hp;
    }
    round = ship_round();
    if (last_round >= 0 && round != last_round && ship_rounds() > 0) {
        progress++;
        credit(last_round % ship_rounds());
        last_round = round;
    }
}
