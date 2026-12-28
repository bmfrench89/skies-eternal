/*
 * --easy-battles: keeps the party at full HP and every enemy at 1 HP while a battle
 * runs, so a playthrough that checks scenes rather than fights can get through bosses
 * in a turn. --invincible keeps only the party at full HP, so a battle runs as long as
 * it takes the enemies to show every attack and spell they have (a stress test).
 * --sparring-from <frame> is --easy-battles until that frame, then keeps the party at
 * 9999 HP (current and maximum, so no single hit knocks a member out) and the enemies
 * at full HP, so a battle never ends and the party can cast every spell and
 * S-move on the same enemies. --sturdy-from <frame> holds the party
 * at 9999 HP the same way but leaves the enemies alone, so a boss loses HP through its
 * phases while nobody in the party is ever knocked out: the knock-out hooks below then
 * never fire, and Dolphin's matching hold (oracle.py --sturdy-from), which can only
 * write HP, plays the same battle (session 43-44 full-phase fights, 2026-11-20). It changes the game's state, so a run with it is not comparable with a
 * Dolphin run without the matching writes (docs/cheats.md).
 *
 * The battle members are the 0x114-byte records battle_members[12] points to (decision
 * 0010; battle_data.h): slots 0 to 3 the party, 4 to 11 the enemies. The array keeps
 * the last battle's pointers after it ends, so the writes are made only from the
 * frame the battle's set-up (battle_setup_members_and_formation) has filled the array, while the main mode
 * (main_mode) is battle (7), until it leaves battle.
 *
 * Holding HP each frame can't stop a hit bigger than a member's whole HP: the game
 * decides a knock-out when it rolls the hit (battle_action_damage,
 * battle_action_begin_on_target: the HP at that moment against the damage) and makes it
 * when the hit lands (battle_member_retire_defeated, run after every HP loss and by the
 * two instant knock-out statuses), all inside one frame. So Fina, whose HP bar is the
 * party's shortest, could still fall to one blow (Endymion, 2026-11-17). The battle code
 * therefore asks two things of this file: skies_easy_battles_holds (is this slot a party
 * member the cheat holds up? then no roll predicts a knock-out and no landing plays the
 * fall) and skies_easy_battles_spare (at a knock-out, put the member back at full HP and
 * skip it).
 *
 * Ship battles keep their two hulls elsewhere: the ship-battle table ship_battle_table
 * (ship_table.h), made by ship_battle_create_table when a ship-battle route starts, points at the
 * party's ship at +0x20 and the enemy's at +0x24, and ship_apply_slot_score moves each hull's
 * current value (+0x18) toward 0 against its maximum (+0x14). The writes are made from
 * the frame ship_battle_create_table has filled the table while the route id (party_route +4) is a
 * ship-battle route (500 and up, ship_battle_scene_reset), until the route ends. The HP the screen
 * shows, and the one that sinks a ship, is its crew entry's value (ship_crew_entries,
 * crew_entry.h; ship_crew_subtract_hit subtracts each hit from it, and at 0 clears the hull and
 * sinks the ship), so the party's entry (id party_ship_id) is held at its maximum and
 * the enemy's (id enemy_ship_id) at 1, as the hulls are. The enemy then sinks at the
 * first hit that lands; the party's ship stays full. The crew's spirit
 * (the party record shared_party_record: s16 current at +0x08, maximum at +0x06, which
 * ship_apply_slot_score clamps the same way) is kept full too, since every cannon costs spirit
 * and a crew that has to Focus first can't land the hit.
 */

#include "../savestate/save_state.h"
#include "platform.h"

#include "../../game/include/battle_data.h"
#include "../../game/include/ship_table.h"
#include "../../game/include/crew_entry.h"

#include <stdint.h>

extern SkiesBattleMember *battle_members[];
extern int32_t main_mode; /* main mode: 6 field, 7 battle */
extern void *ship_battle_table; /* the ship-battle table */
extern unsigned char party_route[]; /* +4: the route id */
extern unsigned char shared_party_record[]; /* the party record: s16 spirit at +0x08, maximum at +0x06 */
extern CrewEntry ship_crew_entries[]; /* the ships' crew entries (crew_entry.h) */
extern int32_t ship_crew_entry_count;      /* how many */
extern int32_t party_ship_id;      /* the party ship's id */
extern int32_t enemy_ship_id;      /* the enemy ship's id */

/* The id of a crew entry's ship: its task's actor (slot 0, host +0x28) at +0x17A. */
static int crew_id(const CrewEntry *entry) {
    unsigned char *actor;

    if (entry->task_00 == 0) {
        return -1;
    }
    actor = *(unsigned char **)((unsigned char *)entry->task_00 + 0x28);
    return actor != 0 ? *(uint16_t *)(actor + 0x17A) : -1;
}

typedef struct ShipHull {
    unsigned char pad_00[0x14];
    int32_t max_14;
    int32_t current_18;
} ShipHull;

static int enabled;
static int enemies_too = 1; /* --easy-battles; --invincible leaves the enemies alone */
static unsigned int invincible_from; /* --invincible-from: --easy-battles until then */
static int sparring;                 /* --sparring-from: then enemies full as well */
static int sturdy;                   /* --sturdy-from: then the party at 9999, enemies alone */
static unsigned int easy_until;      /* --easy-until: no cheat in battles set up from then */
#define SPARRING_HP 9999             /* --sparring-from: the party's HP and maximum */
static int armed;
static int in_battle; /* the main mode has been 7 since the set-up */
static int ship_armed;

void skies_easy_battles_enable(int on) {
    enabled = on;
    enemies_too = 1;
    if (on) {
        skies_log(SKIES_LOG_INFO, "skies::cheat", "--easy-battles: party at full HP, enemies at 1 HP");
    } else {
        armed = 0; /* a battle under way goes on without it */
        ship_armed = 0;
    }
}

/* Replays a session played with --easy-battles up to `frame`, then stress-tests the
 * battles after it with --invincible. */
void skies_invincible_from(unsigned int frame) {
    enabled = 1;
    invincible_from = frame;
    skies_log(SKIES_LOG_INFO, "skies::cheat", "--invincible-from %u: --easy-battles until then", frame);
}

void skies_sparring_from(unsigned int frame) {
    enabled = 1;
    invincible_from = frame;
    sparring = 1;
    skies_log(SKIES_LOG_INFO, "skies::cheat",
              "--sparring-from %u: --easy-battles until then, then party and enemies at full HP", frame);
}

void skies_sturdy_from(unsigned int frame) {
    enabled = 1;
    invincible_from = frame;
    sturdy = 1;
    skies_log(SKIES_LOG_INFO, "skies::cheat",
              "--sturdy-from %u: --easy-battles until then, then the party at 9999 HP, the enemies alone", frame);
}

/*
 * skies_easy_until (port; --easy-until <frame>).
 * Game: none; a test cheat. Replays a session played with --easy-battles up to `frame`,
 *   then plays the battles after it as the game does, so HP drops show (the party's and
 *   the enemies').
 * In: the frame.
 * Out: nothing.
 * Side effects: turns the cheat on; skies_easy_battles_battle_set_up and
 *   skies_easy_battles_ship_set_up leave a battle set up at or after `frame` unarmed.
 * Confirmed: the s35-sail random battle with --live-battles and SKIES_LIVE=hud=1
 *   (2026-12-07): the deck battle at 12115 replays won, the random battle after 13500
 *   lowers the party's HP (docs/live-battles.md, "Keeping the HUD up").
 */
void skies_easy_until(unsigned int frame) {
    enabled = 1;
    easy_until = frame;
    skies_log(SKIES_LOG_INFO, "skies::cheat", "--easy-until %u: --easy-battles until then, then no cheat", frame);
}

void skies_invincible_enable(void) {
    skies_easy_battles_enable(0);
    enabled = 1;
    enemies_too = 0;
    skies_log(SKIES_LOG_INFO, "skies::cheat", "--invincible: party at full HP");
}

/*
 * skies_easy_battles_holds: whether the cheat holds battle member `slot` up.
 *
 * In: a battle slot (0 to 11).
 * Out: 1 for a party slot (0 to 3) with a member while a battle the cheat armed runs
 *   (main mode 7), under --easy-battles, --invincible or --sparring-from; else 0.
 * Side effects: none.
 * Called by: battle_action_damage and battle_action_begin_on_target (no knock-out is
 *   rolled), battle_actor_apply_action_event (no fall is played).
 */
int skies_easy_battles_holds(int slot) {
    return armed && main_mode == 7 && slot >= 0 && slot < 4 && battle_members[slot] != 0;
}

/*
 * skies_easy_battles_spare: undo a party member's knock-out.
 *
 * In: the battle slot battle_member_retire_defeated is about to retire.
 * Out: 1 when the cheat holds the slot up and its HP is 0 or less: HP is then back at
 *   its maximum and the caller must not knock the member out; else 0, and nothing changes.
 * Side effects: the member's HP (+0x14); a log line.
 */
int skies_easy_battles_spare(int slot) {
    SkiesBattleMember *member;

    if (!skies_easy_battles_holds(slot)) {
        return 0;
    }
    member = battle_members[slot];
    if (member->hp > 0) {
        return 0;
    }
    member->hp = member->hp_max > 0 ? member->hp_max : 1;
    skies_log(SKIES_LOG_INFO, "skies::cheat", "frame %u: kept party slot %d up (HP back to %d)", skies_vi_frames(),
              slot, member->hp);
    return 1;
}

/* battle_setup_members_and_formation has filled the battle members. */
void skies_easy_battles_battle_set_up(void) {
    skies_log(SKIES_LOG_INFO, "skies::battle", "frame %u: battle set up", skies_vi_frames());
    armed = enabled && (easy_until == 0 || skies_vi_frames() < easy_until);
    in_battle = 0;
}

/* ship_battle_create_table has made the ship-battle table. */
void skies_easy_battles_ship_set_up(void) {
    skies_log(SKIES_LOG_INFO, "skies::battle", "frame %u: ship battle set up (route %d)", skies_vi_frames(),
              *(int32_t *)(party_route + 4));
    ship_armed = enabled && (easy_until == 0 || skies_vi_frames() < easy_until);
}

static void ship_frame(void) {
    ShipHull *party;
    ShipHull *enemy;

    if (!ship_armed) {
        return;
    }
    if (*(int32_t *)(party_route + 4) < 500 || ship_battle_table == 0) {
        ship_armed = 0;
        return;
    }
    party = SHIP_TABLE_SIDE_20(ship_battle_table);
    enemy = SHIP_TABLE_SIDE_24(ship_battle_table);
    if (party != 0 && party->current_18 > 0 && party->current_18 < party->max_14) {
        party->current_18 = party->max_14;
    }
    if (enemies_too && enemy != 0 && enemy->current_18 > 1) {
        enemy->current_18 = 1;
    }
    for (int i = 0; i < ship_crew_entry_count && i < 8; i++) {
        CrewEntry *entry = &ship_crew_entries[i];
        int id = crew_id(entry);

        if (id == party_ship_id && entry->value_08 > 0 && entry->value_08 < entry->maximum_0C) {
            entry->value_08 = entry->maximum_0C;
        } else if (enemies_too && id == enemy_ship_id && entry->value_08 > 1) {
            entry->value_08 = 1;
        }
    }
    {
        int16_t *spirit = (int16_t *)(shared_party_record + 0x08);
        int16_t maximum = *(int16_t *)(shared_party_record + 0x06);

        if (*spirit < maximum) {
            *spirit = maximum;
        }
    }
}

void skies_easy_battles_frame(void) {
    int i;

    if (invincible_from != 0 && skies_vi_frames() >= invincible_from) {
        enemies_too = 0;
    }
    ship_frame();
    if (!armed) {
        return;
    }
    if (main_mode != 7) {
        if (in_battle) { /* the battle is over: its pointers go stale */
            armed = 0;
        }
        return;
    }
    in_battle = 1;
    for (i = 0; i < 12; i++) {
        SkiesBattleMember *member = battle_members[i];

        int before;

        if (member == 0) {
            continue;
        }
        before = member->hp;
        if (i < 4 && !enemies_too && (sparring || sturdy) && member->hp > 0) {
            /* A boss's hit can take more than a member's whole HP in one frame, and a
             * knocked-out member stops casting (Fina, deck battle, 2026-11-14). */
            member->hp_max = SPARRING_HP;
            member->hp = SPARRING_HP;
        } else if (i < 4) {
            if (member->hp > 0 && member->hp < member->hp_max) {
                member->hp = member->hp_max;
            }
        } else if (enemies_too && member->hp > 1) {
            member->hp = 1;
        } else if (!enemies_too && sparring && member->hp > 0 && member->hp < member->hp_max) {
            member->hp = member->hp_max;
        }
        skies_trace_area_hp(i, before, member->hp); /* --trace-area (src/devtools/trace.c) */
    }
}

/* Save states (src/features/savestate): whether the battle under way was set up for the cheat. */
void skies_state_easy_battles(SkiesState *state) {
    SKIES_STATE_VALUE(state, armed);
    SKIES_STATE_VALUE(state, in_battle);
    SKIES_STATE_VALUE(state, ship_armed);
}
