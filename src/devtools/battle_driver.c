/*
 * The battle driver (docs/bot.md, "Phase 3"): gives the party its commands by name. The
 * pilot's `battles POLICY` line (pilot.c) puts it in charge of every battle after it;
 * without one the pilot attacks with A, as recorded routes expect.
 *
 * Each frame it reads the menu that has the input (battle_menu_view), works out the one
 * press that brings it nearer the member's order, holds that button until the menu
 * answers, lets go, and looks again. There are no counted key sequences: where a cursor
 * stands, what page is up and which entry is the spell are read before each press. A press
 * the menu did not answer in 20 frames is a miss (press.h): logged ("missed" in the event
 * trace), counted, and tried again; more than 20 of them in a row fail the run.
 *
 * The policies:
 *
 *   win      Attack, whoever the cursor rests on
 *   cover    what nobody has done in this run and the member can pay for:
 *            spells, S-moves, items, Focus, Guard and Attack, each once. With nothing new to
 *            do, Focus while anyone's new move waits for Spirit, which the party shares,
 *            else Attack. The moves that kill outright go last
 *   endure   Guard while the enemies are given moves new to them; after ENDURE_ROUNDS rounds
 *            with none, Attack for a round, since many programs ask for the enemy's HP; once
 *            every move of every kind standing has been seen, or after ENDURE_LIMIT rounds, win
 *   queue    the route's `order` lines, each member's in turn, then Guard
 *   care     to win without cheats: revive the fallen, heal whoever is low (by the member with MP
 *            to spare, else with an item; the smallest that does it), cure what stops a member;
 *            against a boss the strongest S-move the Spirit pays for, against a crowd the
 *            strongest that reaches several (from four enemies on a spell will do); else attack,
 *            first an enemy that can kill outright, then the one nearest to falling, and last one
 *            in a stance that answers every blow (Counter Stance). What a member's move took is
 *            remembered for the battle: one that took nothing rests for DUD_ROUNDS rounds, and
 *            against a boss they do whichever of attack and spell takes more, and drink for the MP.
 *            Against a boss the weapon is turned to the colour that hurts most (Y on the wheel), and
 *            a move not done yet is worth what the game's own sum gives.
 *            Against a boss whoever has an S-move strikes while someone after them can help,
 *            or when FINISH such strikes would end it; one that takes more Spirit than a round
 *            brings waits while its owner may fall before their turn. Whoever would do less with
 *            an Attack or a spell than their Spirit does in the best S-move does Focus.
 *            A command of a boss that takes HEAVY percent of a member's HP or more, and comes
 *            by a rhythm (every third round, say) or was foretold by the route, is met on guard,
 *            and before it they are healed to what a guarded hit leaves standing, when they can
 *            be. Each is given Increm once, whoever has an S-move first. They also heal whoever
 *            the worst hit so far would fell, unless nobody could stand that one, and the
 *            Spirit is kept from filling up (brimming). After HOPELESS_ROUNDS rounds in
 *            which the enemies lost nothing the run fails.
 *            With one weak enemy left, the party heals up before the last blow, since the
 *            next battle begins with the HP this one ends with
 *
 * An order the menu refuses (greyed, or not listed) is logged ("refused") and becomes
 * Attack. It reads the game and presses buttons; it writes nothing and draws nothing from
 * the game's random stream, and has no generator of its own, so a run repeats exactly.
 */

#include "../game/include/battle_access.h"
#include "../game/include/shop_access.h"
#include "bot.h"
#include "bridge.h"
#include "platform.h"
#include "press.h"

#include <stdio.h>
#include <string.h>

#define MODULE "skies::battle"
#define LOST_LIMIT 600       /* frames of the command phase with no menu taking input */
#define QUIET_LIMIT 1200     /* frames of a round with nothing happening before A is tried (Aika's
                              * S-move 0x27 takes 1,029, the longest seen) */
#define STALL_LIMIT 9000     /* and before the run fails */
#define SAVING_LIMIT 24      /* rounds to save Spirit for before a move is taken to be out of reach */
#define ENDURE_ROUNDS 6
#define ENDURE_LIMIT 120
#define MAX_ORDERS 256
#define ITEM_FIRST 0xF0
#define DRILN 4              /* the spell of effect 0x1A */
#define MOVE_COUNT 0x3C      /* the spells (0 to 0x23) and the S-moves */
#define PAGES_LIMIT 16
#define STRENGTHENED 0x100000 /* the bit Increm sets (battle_effect_handler_kind_21) */
#define REGENERATING 0x40000 /* the bit of whoever gets HP back at the end of each round (battle_effect_set_status_40000) */
#define LOWERED 0x80000      /* and the one Driln sets as it takes a quarter of the attack and ends Increm (kind_26):
                              * until it is cured Increm does nothing (battle_action_effect_codes_from_12) */
#define FALLEN 0x2100        /* the status bits battle_action_revive_full_hp asks for */
#define AILING 0x05E80       /* those battle_slot_party_screen_index looks for to cure, without 0x80000: a lowered
                              * attack stops nobody, and care cured it again every few rounds */
#define LOW 50               /* care: percent of a member's HP under which they are healed */
#define TOPPED 75            /* care: and which everyone should have when a battle ends */
#define WEAK 40              /* care: percent of its HP under which the last enemy is kept for later */
#define TOPPING_LIMIT 8      /* care: rounds a battle may be drawn out for that */
#define CURE_EVERY 3         /* care: rounds before a member's cure is tried again */
#define URGENT 25            /* care: and under which whoever chooses first heals them */
#define MP_TO_SPARE 6        /* care: the MP from which a member heals by magic rather than with an item */
#define STANCE 0x800002      /* the bits that answer every weapon hit (battle_slot_try_status_on_target) */
#define STANCE_ROUNDS 3      /* care: rounds to wait for one that all enemies left hold */
#define HIT_LOW 80           /* care: against a boss, the most a member's LOW rises to when one hit takes that much */
#define BOSS_HEALERS 3       /* care: and who heals in one round while a hit would fell someone */
#define HEALERS 2            /* care: who heals in one round, unless someone is under URGENT */
#define MASS 4               /* care: and from which a spell of a weaker arm that reaches them all is */
#define CROWD 3              /* care: enemies from which an S-move that reaches several is worth its Spirit */
#define DUD_ROUNDS 3         /* care: rounds before a move that took nothing is tried again (Steelskin wears off) */
#define HOPELESS_ROUNDS 40   /* care: rounds in which the enemies lose nothing before the battle counts as lost */
#define WORTH_GUARDING 60    /* care: percent of a member's HP from which a hit that is due is taken on guard */
#define CURES_ENOUGH 12      /* care: healing items in the bag under which a healer keeps their MP against a boss */
#define WORTH_HEALING 25     /* care: against a boss, percent of a member's HP a cure must give back to be worth a turn */
#define RHYTHM_AHEAD 12      /* care: rounds ahead in which a boss's heavy hits count as foreseen */
#define FINISH 3             /* care: S-moves from the end of a boss, whoever has one strikes whatever else is needed */
#define WEAKEN_TRIES 3       /* care: Drilns on a boss without effect before it is given up */
#define BLESS_EVERY 5        /* care: rounds before Lunar Blessing is cast again */
#define WELL 65              /* care: and percent of HP under which a member is healed alone in that plan */
#define ALONE 2              /* care: members up at which whoever leads raises too */
#define STILL_STRIKES 25     /* care: and percent of that hit's HP whoever leads must have to strike in its way, strengthened */
#define WORTH_RENEWING 35    /* care: percent of the whole party's HP that must be gone for Lunar Light */
#define SHARPEN_EVERY 4      /* care: rounds before a costly S-move waits for Increm again */
#define SAVE_ROUNDS 3         /* care: rounds a better S-move is saved for */
#define WORTH_SAVING 120      /* care: and percent of what the Spirit would do now that it must do */
#define RISAN_NEEDS 5        /* care: a resistance to falling up to which Risan's roll can't reach its 50 */
#define BOSS_TIMES 2         /* care: an enemy with this many times the strongest member's HP is a boss, and in
                              * an event battle one with this many times the next enemy's, or alone */

typedef enum { POLICY_NONE, POLICY_WIN, POLICY_COVER, POLICY_ENDURE, POLICY_QUEUE, POLICY_CARE } Policy;
static const char *const policy_names[] = {"-", "win", "cover", "endure", "queue", "care"};

typedef struct {
    int kind;   /* BATTLE_COMMAND_* */
    int id;     /* a spell, S-move, special or item, -1 for none */
    int target; /* a slot, -1 whoever the cursor rests on */
} Order;

void skies_events_note(const char *format, ...) SKIES_PRINTF(1, 2);
int skies_events_waits_press(void);

static Policy policy;
static Order queued[BATTLE_PARTY_SLOTS][MAX_ORDERS];
static int queued_count[BATTLE_PARTY_SLOTS], queued_next[BATTLE_PARTY_SLOTS];

static Order order;                      /* the member's in hand */
static int order_member = -1;            /* whose, -1 when none has been decided */
static unsigned int seen_fight;          /* the fight and round it was decided in */
static int seen_round;
static Order planned[BATTLE_PARTY_SLOTS]; /* this round's so far */
static int planned_by[BATTLE_PARTY_SLOTS]; /* and whose each is */
static int planned_count;
static int pages_turned;

static SkiesPress press;
static unsigned int refusals;

static unsigned int menu_frame;          /* the last frame a menu took input */
static unsigned int quiet_mark, quiet_frame, last_frame;
static int quiet_logged;

static int endure_unseen, endure_since, endure_attack;
static int saving_rounds;                /* rounds in a row that ordered nothing new */
static int event_boss;                   /* care: the fight is an event battle that began with one */
static int only_boss = -1;               /* care: the slot of a boss that calls new helpers, -1 for none */
static int against_boss;                 /* care: whether this round's enemies have one */
static int stance_rounds;                /* care: rounds waited for a stance to end */
static int lowest_enemies, hopeful_round; /* care: the least HP the enemies have had together, and since when */
static int enemies_then;                 /* and how many they were */
static int spending;                     /* care: the gauge would be full again next round (brimming) */
static int walled;                       /* care: the gauge is full and the last round took nothing from the boss */
static int hp_before = -1;               /* and what the enemies had when that round began */
static int stopped_last;                 /* they lost nothing in it */
static int heavy_now, heavy_round;       /* care: a heavy hit is due this round; the round the next is due in, 0 none */
static int items_open;                   /* care: the wheel has Item for whoever chooses */
static int topping_rounds;               /* care: rounds spent healing up before the last blow */
static int cured_round[BATTLE_PARTY_SLOTS]; /* care: the round a cure was last ordered for each */
static int sharpened_round[BATTLE_PARTY_SLOTS]; /* care: and Increm, for each before a costly S-move */
static int blessed_round;                /* care: the round Lunar Blessing was last ordered in */
static int weakened_tries;               /* care: the Drilns ordered on the boss since it last had none in it */

int skies_driver_policy(const char *name) {
    int i;
    for (i = 1; i < (int)(sizeof(policy_names) / sizeof(policy_names[0])); i++) {
        if (strcmp(name, policy_names[i]) == 0) {
            return i;
        }
    }
    return 0;
}

void skies_driver_begin(int which) {
    policy = (Policy)which;
    skies_events_note("policy %s", policy_names[policy]);
}

int skies_driver_active(void) {
    return policy != POLICY_NONE;
}

/* `order SLOT KIND [ID [TARGET]]`: one more turn for a member. 0 when it makes no sense. */
int skies_driver_order(int slot, const char *kind, int id, int target) {
    static const struct { const char *name; int kind; int first, last; } names[] = {
        {"focus", BATTLE_COMMAND_FOCUS, -1, -1},     {"magic", BATTLE_COMMAND_MAGIC, 0, 0x23},
        {"smove", BATTLE_COMMAND_SMOVE, 0x24, 0x3B}, {"attack", BATTLE_COMMAND_ATTACK, -1, -1},
        {"guard", BATTLE_COMMAND_GUARD, -1, -1},     {"item", BATTLE_COMMAND_ITEM, ITEM_FIRST, 0x13F},
        {"special", BATTLE_COMMAND_SPECIAL, 0x3C, 0x3D},
    };
    size_t i;
    if (slot < 0 || slot >= BATTLE_PARTY_SLOTS || queued_count[slot] == MAX_ORDERS) {
        return 0;
    }
    for (i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        if (strcmp(kind, names[i].name) == 0 && id >= names[i].first && id <= names[i].last) {
            Order *next = &queued[slot][queued_count[slot]++];
            next->kind = names[i].kind;
            next->id = id;
            next->target = target;
            return 1;
        }
    }
    return 0;
}

/* The orders still to be given, over the members. */
int skies_driver_orders_left(void) {
    int slot, left = 0;
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        left += queued_count[slot] - queued_next[slot];
    }
    return left;
}

/* The spells and S-moves someone in the lineup knows and nobody has done in this run. */
int skies_driver_moves_left(void) {
    int id, position, left = 0;
    for (id = 0; id < MOVE_COUNT; id++) {
        if (skies_battle_watch_acted(id < 0x24 ? BATTLE_COMMAND_MAGIC : BATTLE_COMMAND_SMOVE, id) != 0) {
            continue;
        }
        for (position = 0; position < BATTLE_PARTY_SLOTS; position++) {
            if (battle_move_known(battle_party_character(position), id)) {
                left++;
                break;
            }
        }
    }
    return left;
}

unsigned int skies_driver_misses(void) {
    return press.misses;
}

void skies_driver_report(void) {
    if (policy != POLICY_NONE) {
        skies_events_note("driver presses %u missed %u refused %u", press.presses, press.misses, refusals);
        skies_log(SKIES_LOG_INFO, MODULE, "the driver: %u battles, %u presses, %u missed, %u orders refused",
                  skies_battle_watch_fights(), press.presses, press.misses, refusals);
    }
}

/* --- the policies --- */

/* These kill outright and can end the battle at once: Eterni, Eternes and Eternum (17 to 19 by the
 * magic table's names) and Drachma's Hand of Fate (0x2D by the banner of a run). It had 33 to 35,
 * which are the yellow Electres to Electrulen, until a boss with Electres drew every blow while its
 * helpers healed it (the Coliseum, 2026-12-26). */
static int kills(int id) {
    return (id >= 17 && id <= 19) || id == 0x2D;
}

static int planned_already(int kind, int id) {
    int i, count = 0;
    for (i = 0; i < planned_count; i++) {
        count += planned[i].kind == kind && planned[i].id == id;
    }
    return count;
}

/* Whether another member who can act has a move nobody has done that the party's Spirit
 * should be kept for: 2 for one that kills nothing, 1 when all that wait do. The gauge is the
 * party's, not the member's: in the first `moves` run three members with nothing left to do
 * spent it on repeats for 240,000 frames while Drachma gathered it for his last two moves. A
 * move the gauge already pays for counts too, until its member has ordered it: Vyse chooses
 * first, and would spend on a repeat what a later member was about to use. */
static int spirit_wanted(int chooser) {
    int slot, id, wanted = 0;
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        for (id = 0; battle_slot_able(slot) && id < MOVE_COUNT; id++) {
            int kind = id < 0x24 ? BATTLE_COMMAND_MAGIC : BATTLE_COMMAND_SMOVE;
            int payable = battle_move_payable(slot, id);
            if ((payable == -1 || (payable == 1 && slot != chooser)) && skies_battle_watch_acted(kind, id) == 0 &&
                planned_already(kind, id) == 0) {
                if (!kills(id)) {
                    return 2;
                }
                wanted = 1;
            }
        }
    }
    return wanted;
}

static Order make(int kind, int id) {
    Order made;
    made.kind = kind;
    made.id = id;
    made.target = -1;
    return made;
}

static Order cover(const BattleMenuView *ring) {
    static const int plain[] = {BATTLE_COMMAND_FOCUS, BATTLE_COMMAND_GUARD, BATTLE_COMMAND_ATTACK};
    static int plain_done[3];
    int member = ring->member, character = battle_party_character(member);
    int items[80], item_count, id, i, wanted = spirit_wanted(member);
    unsigned int best_score = ~0u;
    Order best = make(BATTLE_COMMAND_ATTACK, -1);
    if (planned_count == 0) {
        saving_rounds++;
    }
    if (saving_rounds > SAVING_LIMIT) {
        wanted = 0;
    }
    for (id = 0; id < MOVE_COUNT; id++) {
        int kind = id < 0x24 ? BATTLE_COMMAND_MAGIC : BATTLE_COMMAND_SMOVE;
        unsigned int done, score;
        if (!battle_move_known(character, id)) {
            continue;
        }
        done = skies_battle_watch_acted(kind, id) + (unsigned int)planned_already(kind, id);
        if ((ring->available & (1 << kind)) == 0 || battle_move_payable(member, id) != 1) {
            continue;
        }
        /* the least done; then the ones that end battles last; then by id */
        score = (done * 2 + (unsigned int)kills(id)) * 1000 + (unsigned int)id;
        if (score < best_score) {
            best_score = score;
            best = make(kind, id);
        }
    }
    item_count = (ring->available & (1 << BATTLE_COMMAND_ITEM)) != 0 ? battle_item_ids(items, 80) : 0;
    for (i = 0; i < item_count; i++) {
        unsigned int done = skies_battle_watch_acted(BATTLE_COMMAND_ITEM, items[i]) +
                            (unsigned int)planned_already(BATTLE_COMMAND_ITEM, items[i]);
        unsigned int score = done * 2 * 1000 + (unsigned int)items[i];
        if (score < best_score) {
            best_score = score;
            best = make(BATTLE_COMMAND_ITEM, items[i]);
        }
    }
    /* under 1000 something new that kills nothing, under 2000 something new that does */
    if (best_score < (wanted == 2 ? 1000u : 2000u)) {
        saving_rounds = 0;
    }
    if (best_score >= (wanted == 2 ? 1000u : 2000u) && wanted != 0 && (ring->available & (1 << BATTLE_COMMAND_FOCUS)) != 0) {
        return make(BATTLE_COMMAND_FOCUS, -1);
    }
    if (best_score < 2000) {
        return best;
    }
    for (i = 0; i < 3; i++) {
        if ((ring->available & (1 << plain[i])) != 0 && !plain_done[i]) {
            plain_done[i] = 1;
            return make(plain[i], -1);
        }
    }
    /* nothing new: what was done before is no reason to draw the battle out */
    return make(BATTLE_COMMAND_ATTACK, -1);
}

static Order endure(void) {
    int unseen = skies_battle_watch_unseen(), round = battle_round_number();
    if (unseen == 0 || round > ENDURE_LIMIT) {
        return make(BATTLE_COMMAND_ATTACK, -1);
    }
    if (planned_count == 0) { /* once a round, for the whole party */
        if (unseen != endure_unseen || endure_attack) {
            endure_unseen = unseen;
            endure_since = round;
            endure_attack = 0;
        }
        endure_attack = round - endure_since >= ENDURE_ROUNDS;
    }
    return make(endure_attack ? BATTLE_COMMAND_ATTACK : BATTLE_COMMAND_GUARD, -1);
}

/* --- care --- */

/* The effect codes (item_use_screen.c, battle_slot_party_screen_index): 0x1F and 0x32 heal by
 * their power, 0x20 and 0x33 all of it; 0x1B, 0x1C and 0x2F revive; 0x1D and 0x1E cure.
 * Checked against the disc's records (2026-12-25): 0x1B brings back half the HP and can fail, 0x1C all
 * of it, 0x2F the whole party's. That one, Fina's Lunar Light, fills up
 * whoever is still standing too: its handler, battle_action_restore_all_hp (entry 47 of battle_action_handlers,
 * read from the DOL on 2026-12-29), does not ask who has fallen. */
static int renews(int effect) {
    return effect == 0x2F;
}

static int heals_fully(int effect) {
    return effect == 0x20 || effect == 0x33 || renews(effect);
}

static int heals(int effect) {
    return effect == 0x1F || effect == 0x32 || heals_fully(effect);
}

static int revives(int effect) {
    return effect == 0x1B || effect == 0x1C || effect == 0x2F;
}

static int restores_mp(int effect) { /* 0x30 by their power, 0x31 all of it */
    return effect == 0x30 || effect == 0x31;
}

static int cures(int effect) {
    return effect == 0x1D || effect == 0x1E;
}

static int weakens(int effect) { /* Driln: a quarter less attack and defense, and no more Increm */
    return effect == 0x1A;
}

static int regenerates(int effect) { /* Lunar Blessing */
    return effect == 0x21;
}

static int strengthens(int effect) { /* Increm and Incremus: a quarter more attack and defense, until they fall */
    return effect == 0x15;
}

static Order make_at(int kind, int id, int target) {
    Order made = make(kind, id);
    made.target = target;
    return made;
}

/* A member's HP once what is planned this round has been done, 0 for a fallen one nobody is
 * reviving, -1 for an empty place. */
static int hp_to_be(int slot, int *maximum) {
    int hp = battle_slot_hp(slot, maximum), i;
    int fallen = (battle_slot_flags(slot) & FALLEN) != 0 || hp <= 0;
    if (*maximum <= 0) {
        return -1;
    }
    for (i = 0; i < planned_count; i++) {
        BattleMoveAbout about;
        if (planned[i].id < 0 || !battle_move_about(planned[i].id, &about) ||
            (about.target != 2 && planned[i].target != slot)) {
            continue;
        }
        if (fallen && revives(about.effect)) {
            fallen = 0;
            hp = about.effect == 0x1B ? *maximum / 2 : *maximum;
        } else if (!fallen && heals(about.effect)) {
            hp = heals_fully(about.effect) ? *maximum : hp + about.power;
        }
    }
    return fallen ? 0 : hp > *maximum ? *maximum : hp;
}

/* One candidate against the best so far. What does enough comes first; then a spell of a member
 * with MP to spare, against a boss an item, since a spell takes Spirit too; then the smallest that
 * is enough, or the largest there is. Reviving counts as 1 at half HP and 2 at all of it. */
static int better(int enough, int preferred, int power, int id, const int best[4]) {
    if (enough != best[0]) {
        return enough > best[0];
    }
    if (enough && preferred != best[1]) {
        return preferred > best[1];
    }
    if (power != best[2]) {
        return enough ? power < best[2] : power > best[2];
    }
    return id > best[3];
}

/* The item, spell or S-move (Fina's reach the whole party) of `slot` that does what `wanted` asks: for healing, `amount` of it. 0 when
 * there is neither. `items` 0 looks at the spells alone. */
static int find_help(int slot, int items, int (*wanted)(int), int amount, int all, int target, Order *out) {
    int ids[80 + MOVE_COUNT], count = items ? battle_item_ids(ids, 80) : 0, spells = count, i, found = 0;
    int best[4] = {-1, 0, 0, 0};
    for (i = 0; i < MOVE_COUNT; i++) {
        if (battle_move_payable(slot, i) == 1) {
            ids[count++] = i;
        }
    }
    for (i = 0; i < count; i++) {
        BattleMoveAbout about;
        int power, enough, spell = i >= spells, preferred;
        if (!battle_move_about(ids[i], &about) || !wanted(about.effect) || (about.target == 2) != all) {
            continue;
        }
        if (about.effect == 0x1B && target >= 0 && battle_status_resistance(target, ids[i]) <= RISAN_NEEDS) {
            continue; /* never works on whoever wears a Valuan Medallion */
        }
        power = heals_fully(about.effect) ? 9999 : about.effect == 0x1B ? 1 : revives(about.effect) ? 2 : about.power;
        enough = power >= amount;
        preferred = spell == ((!against_boss || spending) && battle_slot_mp(slot) >= MP_TO_SPARE);
        if (!found || better(enough, preferred, power, ids[i], best)) {
            found = 1;
            best[0] = enough;
            best[1] = preferred;
            best[2] = power;
            best[3] = ids[i];
            *out = make_at(!spell ? BATTLE_COMMAND_ITEM : ids[i] < 0x24 ? BATTLE_COMMAND_MAGIC : BATTLE_COMMAND_SMOVE, ids[i],
                           all ? -1 : target);
        }
    }
    return found;
}

/* Whether a member yet to choose has the MP and the spell for it: the healing is then theirs, and
 * whoever chooses first keeps fighting. */
static int someone_later(int member, int amount, int all, int target) {
    int slot;
    for (slot = member + 1; slot < BATTLE_PARTY_SLOTS; slot++) {
        BattleMoveAbout about;
        Order order_then;
        if (battle_slot_able(slot) && battle_slot_mp(slot) >= MP_TO_SPARE &&
            find_help(slot, 0, heals, amount, all, target, &order_then) && battle_move_about(order_then.id, &about) &&
            (heals_fully(about.effect) || about.power >= amount)) {
            return 1;
        }
    }
    return 0;
}

/* The HP a member needs to be left standing by the heavy hit that is due, taken on guard (which
 * halves it), and a little to spare: what they must be healed to by the round it comes in. */
static int to_stand(int slot) {
    int hit = heavy_round > 0 ? skies_battle_watch_heavy_in(heavy_round, slot) : 0;
    return hit / 2 + hit / 10;
}

/* Whether the boss's heavy hits have shown a rhythm: then they are met when they are due, and healing
 * in every other round against the worst of them would leave no time to strike. */
static int rhythm_known(int slot) {
    int round = battle_round_number(), ahead;
    for (ahead = 0; ahead < RHYTHM_AHEAD; ahead++) {
        if (skies_battle_watch_heavy_in(round + ahead, slot) > 0) {
            return 1;
        }
    }
    return 0;
}

/* What a heavy hit over the whole party that may come in any round would take from a member in this one; 0 for none. */
static int looming(int slot) {
    return against_boss ? skies_battle_watch_looming(slot, battle_round_number()) : 0;
}

/* And in this one or the next, for which the healing of this round comes in time. */
static int looming_soon(int slot) {
    int now = looming(slot), next = against_boss ? skies_battle_watch_looming(slot, battle_round_number() + 1) : 0;
    return now > next ? now : next;
}

/* Whether that hit would fell a member who is not on guard, going by the HP they have now: a cure may come late. */
static int exposed(int slot) {
    int maximum, hp = battle_slot_hp(slot, &maximum);
    return battle_slot_present(slot) && hp > 0 && hp <= looming(slot);
}

/* Whether guarding saves a member from that hit who would fall to it otherwise. */
static int guard_saves(int slot) {
    return exposed(slot) && battle_slot_hp(slot, NULL) > looming(slot) / 2;
}

/* What the member nearest to it lacks to stand the hit, 0 when everybody up would. */
static int to_save(void) {
    int slot, maximum, least = 0;
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        int hp = hp_to_be(slot, &maximum), lacks = to_stand(slot) - hp;
        if (battle_slot_hp(slot, NULL) > 0 && hp > 0 && lacks > 0 && hp * 100 < maximum * HIT_LOW && (least == 0 || lacks < least)) {
            least = lacks;
        }
    }
    return least;
}

/* Whether the members from `first` on can heal that much between them this round: 500 HP of healing for
 * one who needs 2,000 only spends a turn. */
static int can_save(int first) {
    int slot, healing = 0, lacks = to_save();
    Order each;
    for (slot = first; slot < BATTLE_PARTY_SLOTS; slot++) {
        BattleMoveAbout about;
        if (battle_slot_able(slot) && find_help(slot, items_open, heals, 9999, 0, slot, &each) && battle_move_about(each.id, &about)) {
            healing += heals_fully(about.effect) ? 9999 : about.power;
        }
    }
    return lacks > 0 && healing >= lacks;
}

/* Against a boss a turn spent on 500 HP for someone with 3,467 is one the boss wins: what raises them to
 * full HP once they fall gives seven times that. */
static int worth_a_turn(const Order *cure, int target) {
    BattleMoveAbout about;
    int maximum;
    battle_slot_hp(target, &maximum);
    return !against_boss || !battle_move_about(cure->id, &about) || heals_fully(about.effect) ||
           about.power * 100 >= maximum * WORTH_HEALING;
}

static int leads(int member);

/* What a cure of `power` for the whole party would give back between them; and to the one worst off, in `alone`, a full one. */
static int gives_back(int power, int worst, int *alone) {
    int slot, maximum, total = 0;
    *alone = 0;
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        int hp = hp_to_be(slot, &maximum), lacks = maximum - hp;
        if (hp > 0 && battle_slot_hp(slot, NULL) > 0) {
            total += lacks < power ? lacks : power;
            *alone = slot == worst ? lacks : *alone;
        }
    }
    return total;
}

/* Healing the party, when that gives back more HP between them than healing the one worst off in full
 * (without one, -1, anything at all): 1,000 HP for each of four hurt by the same hit is worth more than 2,700
 * for one of them (event battle 162). */
static int heals_party(int member, int worst, Order *out) {
    BattleMoveAbout about;
    Order party;
    int alone, total;
    if (!find_help(member, items_open, heals, 1, 1, -1, &party) || !battle_move_about(party.id, &about) || heals_fully(about.effect)) {
        return 0;
    }
    total = gives_back(about.power, worst, &alone);
    if (total <= alone || total <= 0) {
        return 0;
    }
    *out = party;
    return 1;
}

/* Heals the member who needs it most, when anyone is under `under` percent; the whole party
 * when two are and something does it. */
static int heal(int member, int under, Order *out) {
    int slot, low = 0, worst = -1, nearest = -1, worst_part = 101, worst_need = 0, amount = 0, all, healing = 0, falls = 0, saving = can_save(member), standing = 0;
    for (slot = BATTLE_PARTY_SLOTS; slot < BATTLE_SLOTS; slot++) {
        standing += battle_slot_present(slot) && battle_slot_hp(slot, NULL) > 0;
    }
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        int maximum, hp = hp_to_be(slot, &maximum);
        int part = maximum > 0 ? hp * 100 / maximum : 100;
        int hit = against_boss && !rhythm_known(slot) ? skies_battle_watch_worst_hit(slot, maximum * HIT_LOW / 100) : 0;
        int stand = to_stand(slot), together = skies_battle_watch_worst_round(slot);
        if (hit > 0 && standing > 1 && together > hit && together <= maximum) {
            hit = together; /* event battle 17: a blow over the whole party from each of the two, every round */
        }
        int looms = looming_soon(slot);
        /* whose S-move waits for it, then whoever that hit would fell even on guard */
        int need = looms == 0 || hp > looms || part >= HIT_LOW ? 0 : leads(slot) ? 2 : hp <= looms / 2 ? 1 : 0;
        hit = looms > hit ? looms : hit; /* one who would fall even at full HP lives through it on guard, with enough */
        int next_fells = need > 0 || (part < HIT_LOW && (stand > 0 ? hp < stand && saving : hit > 0 && hit >= hp));
        /* Whoever is only being raised this round is not healed in it: a cure that comes first does
         * nothing, and cost event battle 27 two turns that Vyse went without Increm. */
        if (hp <= 0 || battle_slot_hp(slot, NULL) <= 0 || (part >= under && !next_fells)) {
            continue;
        }
        low++;
        falls |= next_fells;
        if (next_fells && stand > 0) {
            /* Not everyone can be made ready for the hit: the one nearest to standing it comes first. */
            int short_of = stand - hp;
            if (nearest < 0 || short_of < nearest) {
                nearest = short_of;
                worst_part = part;
                worst = slot;
                amount = short_of;
            }
        } else if (nearest < 0 && (need > worst_need || (need == worst_need && part < worst_part))) {
            worst_need = need;
            worst_part = part;
            worst = slot;
            amount = (maximum - hp) * 2 / 3;
            amount = next_fells && standing > 1 && hit + hit / 10 - hp > amount ? hit + hit / 10 - hp : amount;
        }
    }
    if (low == 0) {
        return 0;
    }
    if (worst >= 0 && looming_soon(worst) > 0) { /* what just covers one blow is gone with the next */
        int maximum, hp = hp_to_be(worst, &maximum);
        amount = maximum - hp;
    }
    for (slot = 0; slot < planned_count; slot++) {
        BattleMoveAbout about;
        healing += planned[slot].id >= 0 && battle_move_about(planned[slot].id, &about) && heals(about.effect);
    }
    if (healing >= (falls ? BOSS_HEALERS : HEALERS) && worst_part >= URGENT) {
        return 0; /* a party that only heals never gets ahead (Grand Fortress, a battle of 12 rounds) */
    }
    all = low >= 2;
    if (worst_part >= URGENT && !against_boss &&
        (someone_later(member, amount, all, worst) || (all && someone_later(member, amount, 0, worst)))) {
        return 0;
    }
    return (all && find_help(member, items_open, heals, amount, 1, -1, out)) ||
           (all && against_boss && heals_party(member, worst, out)) ||
           (find_help(member, items_open, heals, amount, 0, worst, out) && worth_a_turn(out, worst)) ||
           find_help(member, items_open, heals, amount, 1, -1, out);
}

/* Whether the party's Spirit would stand at its limit next round with what is ordered so far. An
 * enemy's program can ask for that: Mt. Kazai's boss answers a full gauge with Steelskin, which
 * nothing gets through, so against a boss Spirit is spent, even on a move that will do nothing.
 * The gauge the program reads drops only as a move is done, so what is spent counts a round later. */
static int brimming(void) {
    int limit, now = battle_party_spirit();
    battle_spirit(&limit);
    return now + battle_spirit_refill() >= limit;
}

/* What a member's move took when last done in this battle; -1 when not known, or when it took
 * nothing so long ago that it is worth another try. */
static int took(int member, int kind, int id) {
    int when = 0, amount = skies_battle_watch_dealt(member, kind, id, &when);
    return amount == 0 && battle_round_number() - when > DUD_ROUNDS ? -1 : amount;
}

/* The colour that hurts an enemy most of those the party has the Moon Stones for: the one in the
 * member's weapon when it does as well. Event battle 17 lost to a Vyse whose colour the enemies shrugged off. */
static int best_colour(int member, int target) {
    int colour, best = battle_weapon_colour(member), owned = battle_colours_owned();
    for (colour = 0; colour < 6; colour++) {
        if ((owned & (1 << colour)) != 0 && battle_colour_taken(target, colour) > battle_colour_taken(target, best)) {
            best = colour;
        }
    }
    return best;
}

/* What a move not done yet in this battle should take, by the game's own sum and the best colour, from
 * all it reaches; id -1 is Attack. */
static int foreseen(int member, int id) {
    BattleMoveAbout about = {0};
    int slot, total = 0, most = 0;
    if (id >= 0) {
        battle_move_about(id, &about);
    }
    for (slot = BATTLE_PARTY_SLOTS; slot < BATTLE_SLOTS; slot++) {
        if (battle_slot_present(slot) && battle_slot_hp(slot, NULL) > 0 && (only_boss < 0 || slot == only_boss)) {
            int blow = battle_move_damage(member, id, slot, best_colour(member, slot));
            total += blow;
            most = blow > most ? blow : most;
        }
    }
    return about.target == 4 ? total : most;
}

/* What a member's Attack or S-move is worth against a boss: the most it took, else what it should. */
static int blow_worth(int member, int id) {
    int most = skies_battle_watch_best(member, id < 0 ? BATTLE_COMMAND_ATTACK : BATTLE_COMMAND_SMOVE, id);
    return most > 0 ? most : foreseen(member, id);
}

/* The most a spell has taken from the enemies in this battle, whoever cast it; -1 before anybody did. */
static int spell_seen(int id) {
    int slot, most = -1;
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        int blow = skies_battle_watch_best(slot, BATTLE_COMMAND_MAGIC, id);
        most = blow > most ? blow : most;
    }
    return most;
}

/* An attack spell, by what it is and whom it reaches. */
static int attack_spell(const BattleMoveAbout *about, int id) {
    return !kills(id) && !heals(about->effect) && !revives(about->effect) && !cures(about->effect) &&
           (about->target == 3 || about->target == 4 || (about->target >= 0x20 && about->target < 0x60));
}

/* What a spell is worth to the member: the most it took in this battle, by them or else by another, or
 * what it should take when nobody has cast it. */
static int spell_worth(int member, int id) {
    int most = skies_battle_watch_best(member, BATTLE_COMMAND_MAGIC, id);
    most = most > 0 ? most : spell_seen(id);
    return most > 0 ? most : foreseen(member, id);
}

/* Whether a member's MP is what is left to heal with against a boss: they know a cure, and the bag holds
 * few. At the plain game's Coliseum Aika had spent it on Pyri when the last item was gone. */
static int keeps_mp(int member) {
    int ids[80], count = items_open ? battle_item_ids(ids, 80) : 0, i, held = 0;
    BattleMoveAbout about;
    Order cure;
    if (!against_boss || spending || !find_help(member, 0, heals, 0, 0, member, &cure)) {
        return 0;
    }
    for (i = 0; i < count; i++) {
        held += battle_move_about(ids[i], &about) && heals(about.effect) ? shop_view_owned(ids[i]) : 0;
    }
    return held < CURES_ENOUGH;
}

/* Whether an S-move is a waste of Spirit here: no better than the member's Attack, or worth less than
 * half of what a spell of theirs takes, or less than one that costs no more Spirit, with MP to spare for it.
 * Event battle 10's boss lost 141 to Vyse's and 401 to Crystales; 162's 355 to Fina's for 6, 489 to a spell for 2. */
static int poor_smove(int member, int id) {
    int worth = blow_worth(member, id), spell;
    BattleMoveAbout about, blow;
    if (!against_boss || spending) {
        return 0;
    }
    for (spell = 0; spell < 0x24; spell++) {
        if (battle_move_payable(member, spell) == 1 && battle_move_about(spell, &about) && attack_spell(&about, spell) &&
            (spell_worth(member, spell) >= worth * 2 ||
             (battle_move_about(id, &blow) && about.spirit <= blow.spirit && spell_worth(member, spell) > worth && !keeps_mp(member)))) {
            return 1;
        }
    }
    return worth <= blow_worth(member, -1);
}

/* What a member's Attack or S-move should take from now on: the game's own sum, since the most it took
 * may have been a critical hit, or that when the sum promises more than twice as much. */
static int blow_due(int member, int id) {
    int most = skies_battle_watch_best(member, id < 0 ? BATTLE_COMMAND_ATTACK : BATTLE_COMMAND_SMOVE, id), sum = foreseen(member, id);
    return most > 0 && (sum <= 0 || most * 2 < sum) ? most : sum;
}

/* The rounds until the gauge pays for a move: 0 for this one, when its owner is still to choose. */
static int rounds_to_pay(int gauge, int cost, int now) {
    int rounds = 1, refill = battle_spirit_refill();
    if (now && gauge >= cost) {
        return 0;
    }
    while (rounds <= SAVE_ROUNDS && gauge + refill * rounds < cost) {
        rounds++;
    }
    return rounds;
}

/* Whether what a member would spend puts off an S-move, another's or their own, that does more with the
 * Spirit and could be paid for within three rounds. `gain` is what the command takes over a free Attack.
 * Event battle 51 was lost twice with 8 Spirit a round spent on Crystales (285 for 2) and Increm, while
 * Vyse's S-move (1,500 to 2,300 for 7) went off six times in 15 rounds; 162 with Vyse's 772 for 7 every
 * round, so that his 2,317 for 21 never reached the boss. */
static int starves_strike(int member, int id, int gain) {
    int slot, move, gauge = battle_party_spirit();
    BattleMoveAbout about, blow;
    if (!against_boss || spending || !battle_move_about(id, &about) || about.spirit <= 0 || about.spirit > gauge) {
        return 0;
    }
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        int maximum, now = slot >= member && battle_slot_able(slot);
        if (battle_slot_hp(slot, &maximum) <= 0 || maximum <= 0) {
            continue;
        }
        for (move = 0x24; move < MOVE_COUNT; move++) {
            int before;
            if ((slot == member && move == id) || !battle_move_known(battle_party_character(slot), move) ||
                !battle_move_about(move, &blow) || !blow.attack || kills(move) || poor_smove(slot, move)) {
                continue;
            }
            before = rounds_to_pay(gauge, blow.spirit, now);
            if (before <= SAVE_ROUNDS && rounds_to_pay(gauge - about.spirit, blow.spirit, now && slot != member) > before &&
                gain * blow.spirit * WORTH_SAVING < (blow_due(slot, move) - blow_due(slot, -1)) * about.spirit * 100) {
                return 1;
            }
        }
    }
    return 0;
}

/* Whether an S-move of the member's should wait for a better one, unless a few like it end the battle. */
static int saves_for_better(int member, int id) {
    int blow = blow_due(member, id);
    return against_boss && blow * FINISH < skies_battle_watch_enemies_hp() && starves_strike(member, id, blow - blow_due(member, -1));
}

/* The strongest attacking S-move the Spirit pays for `times` over, only one that reaches several
 * with `area`; `poor` takes even a wasteful one. */
static int best_smove_of(int member, int area, int times, int poor) {
    int id, best = -1, best_power = 0;
    for (id = 0x24; id < MOVE_COUNT; id++) {
        BattleMoveAbout about;
        int worth = !battle_move_about(id, &about) || !about.attack ? 0 : against_boss ? blow_worth(member, id) + 1 : about.power;
        if (worth > best_power && !kills(id) &&
            (spending || took(member, BATTLE_COMMAND_SMOVE, id) != 0) && (poor || !poor_smove(member, id)) &&
            battle_party_spirit() >= about.spirit * times && (!area || about.target == 4 || (about.target >= 0x20 && about.target < 0x60)) &&
            battle_move_payable(member, id) == 1 && /* the gauge drops as each member chooses */
            !saves_for_better(member, id)) {
            best = id;
            best_power = worth;
        }
    }
    return best;
}

static int best_smove(int member, int area, int times) {
    return best_smove_of(member, area, times, 0);
}

/* What a command of a member's can be counted on for: its average once done twice, else the game's own sum. */
static int counted_on(int member, int kind, int id) {
    int mean = skies_battle_watch_mean(member, kind, id);
    return mean >= 0 ? mean : foreseen(member, id);
}

/* What a hundred points of Spirit do in the party's best S-move beyond its owner's Attack, whose cost and
 * blow it gives; 0 when nobody up has one worth it. */
static int spirit_worth(int *cost, int *blow) {
    int slot, id, limit, most = 0;
    battle_spirit(&limit);
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        for (id = 0x24; id < MOVE_COUNT && battle_slot_hp(slot, NULL) > 0; id++) {
            BattleMoveAbout about;
            int strike, worth;
            if (!battle_move_known(battle_party_character(slot), id) || !battle_move_about(id, &about) || !about.attack || kills(id) ||
                about.spirit <= 0 || about.spirit > limit) {
                continue;
            }
            strike = counted_on(slot, BATTLE_COMMAND_SMOVE, id);
            worth = (strike - counted_on(slot, BATTLE_COMMAND_ATTACK, -1)) * 100 / about.spirit;
            if (worth > most) {
                most = worth;
                *cost = about.spirit;
                *blow = strike;
            }
        }
    }
    return most;
}

/* Whether a member does more for the battle with Focus than with a spell, or Attack for -1: each adds as
 * much Spirit as they bring in a round. Ramirez won back 600 HP a round, all that three members took from
 * them by Attack and small spells; as much Spirit in Vyse's 38 (2,389 for 21) is worth more. */
static int worth_focusing(int member, int spell) {
    int i, limit, cost = 0, blow = 0, gain = battle_focus_gain(member), gauge = battle_party_spirit() + battle_spirit_refill();
    int worth = spirit_worth(&cost, &blow), instead = counted_on(member, spell < 0 ? BATTLE_COMMAND_ATTACK : BATTLE_COMMAND_MAGIC, spell);
    BattleMoveAbout about;
    if (!against_boss || spending || gain <= 0 || worth <= 0) {
        return 0;
    }
    battle_spirit(&limit);
    for (i = 0; i < planned_count; i++) {
        gauge += planned[i].kind == BATTLE_COMMAND_FOCUS ? gain : 0;
    }
    if (gauge + gain >= limit || gauge >= cost * 2 || (gauge >= cost && blow >= skies_battle_watch_enemies_hp())) {
        return 0; /* the gauge is not to fill up, two strikes are paid for, or the next is the last */
    }
    return (gain + (spell >= 0 && battle_move_about(spell, &about) ? about.spirit : 0)) * worth > instead * 100;
}

/* Whether a member may fall before their turn: the worst hit so far that someone at 80% would stand takes all
 * they have. Vyse went for 21 Spirit's worth with 563 HP in event battle 162 and never came to it. */
static int may_fall(int member) {
    int maximum, hp = battle_slot_hp(member, &maximum);
    return hp <= skies_battle_watch_worst_hit(member, maximum * HIT_LOW / 100) || (exposed(member) && (looming(member) < maximum || hp * 100 < maximum * HIT_LOW));
}

/* Whether an S-move takes more Spirit than a round brings: lost with its owner, it is not soon made up. */
static int costly(int id) {
    BattleMoveAbout about;
    return battle_move_about(id, &about) && about.spirit > battle_spirit_refill();
}

/* The strongest attack spell, only one that reaches several with `mass`; a spell costs 1 MP
 * whichever it is. */
static int best_spell(int member, int mass) {
    int id, best = -1, best_power = 0;
    if (battle_slot_mp(member) < (against_boss ? 1 : MP_TO_SPARE)) { /* there are items for the healing */
        return -1;
    }
    if (keeps_mp(member)) {
        return -1;
    }
    for (id = 0; id < 0x24; id++) {
        BattleMoveAbout about;
        int worth = against_boss ? spell_worth(member, id) : battle_move_about(id, &about) ? about.power : 0;
        if (battle_move_about(id, &about) && worth > best_power && attack_spell(&about, id) &&
            (spending || took(member, BATTLE_COMMAND_MAGIC, id) != 0) && (!mass || about.target != 3) &&
            battle_move_payable(member, id) == 1 && !starves_strike(member, id, worth - blow_worth(member, -1))) {
            best = id;
            best_power = worth;
        }
    }
    return best;
}

/* Whether an enemy's program holds a spell that kills outright: it falls first. One felled three members at once in the Dark Rift. */
static int deadly(int slot) {
    int moves[64], count = battle_enemy_moves(slot, moves, 64), i;
    for (i = 0; i < count; i++) {
        if (moves[i] >= 500 && moves[i] < 500 + 0x24 && kills(moves[i] - 500)) {
            return 1;
        }
    }
    return 0;
}

/* Whether an enemy that is up has such a spell: Increm is soon lost to it. */
static int deadly_foe(void) {
    int slot;
    for (slot = BATTLE_PARTY_SLOTS; slot < BATTLE_SLOTS; slot++) {
        if (battle_slot_present(slot) && battle_slot_hp(slot, NULL) > 0 && deadly(slot)) {
            return 1;
        }
    }
    return 0;
}

/* Whether some spell of the member's, paid for or not, is worth more than their attack. */
static int casts_better(int member) {
    int id, blow = blow_worth(member, -1);
    for (id = 0; id < 0x24; id++) {
        BattleMoveAbout about;
        if (battle_move_known(battle_party_character(member), id) && battle_move_about(id, &about) &&
            attack_spell(&about, id) && spell_worth(member, id) > blow) {
            return 1;
        }
    }
    return 0;
}

/* The dearest spell or S-move the member can pay for, to be rid of Spirit: whom it reaches is no
 * matter, while nothing gets through to the boss. */
static int dearest(int member, int target, Order *out) {
    int id, most = 0, power = 0;
    for (id = 0; id < MOVE_COUNT; id++) {
        BattleMoveAbout about;
        if (battle_move_payable(member, id) == 1 && battle_move_about(id, &about) && !kills(id) && !revives(about.effect) &&
            (about.spirit > most || (about.spirit == most && most > 0 && about.power > power))) {
            most = about.spirit;
            power = about.power;
            *out = make_at(id < 0x24 ? BATTLE_COMMAND_MAGIC : BATTLE_COMMAND_SMOVE, id,
                           about.target == 1 ? member : about.target == 2 ? -1 : target);
        }
    }
    return most > 0;
}

/* Whether a member who can act chooses after this one. */
static int helper_later(int member) {
    int slot;
    for (slot = member + 1; slot < BATTLE_PARTY_SLOTS; slot++) {
        if (battle_slot_able(slot)) {
            return 1;
        }
    }
    return 0;
}

/* Whether a member knows an attacking S-move. */
static int strikes(int slot) {
    int id;
    for (id = 0x24; id < MOVE_COUNT; id++) {
        BattleMoveAbout about;
        if (battle_move_about(id, &about) && about.attack && battle_move_known(battle_party_character(slot), id)) {
            return 1;
        }
    }
    return 0;
}

/* The most one blow of a member's has taken in this battle, by Attack or S-move; -1 before any. */
static int hardest_blow(int slot) {
    int id, most = skies_battle_watch_best(slot, BATTLE_COMMAND_ATTACK, -1);
    for (id = 0x24; id < MOVE_COUNT; id++) {
        int blow = skies_battle_watch_best(slot, BATTLE_COMMAND_SMOVE, id);
        most = blow > most ? blow : most;
    }
    return most;
}

/* Against a boss: Increm for whoever fights without it, first those with S-moves, and of them whoever
 * hits hardest: by Attack alone, whoever only uses the S-move would have nothing to compare. */
static int strengthen(int member, Order *out) {
    int slot, i, best = -1, best_worth = -1;
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        int maximum, worth, given = 0;
        for (i = 0; i < planned_count; i++) {
            BattleMoveAbout about;
            given |= planned[i].id >= 0 && battle_move_about(planned[i].id, &about) && strengthens(about.effect) &&
                     (about.target == 2 || planned[i].target == slot);
        }
        if (given || !battle_slot_present(slot) || battle_slot_hp(slot, &maximum) <= 0 ||
            (battle_slot_flags(slot) & (STRENGTHENED | LOWERED)) != 0) {
            continue;
        }
        worth = (strikes(slot) ? 100000 : 0) + hardest_blow(slot) + 1;
        if (worth > best_worth) {
            best_worth = worth;
            best = slot;
        }
    }
    return best >= 0 && find_help(member, 0, strengthens, 0, 0, best, out) &&
           !(deadly_foe() && starves_strike(member, out->id, 0));
}

/* What a member's best S-move that takes more Spirit than a round brings can be counted on for, and its
 * cost; 0 when they know none. */
static int dear_blow(int slot, int *cost) {
    int id, blow = 0;
    for (id = 0x24; id < MOVE_COUNT; id++) {
        BattleMoveAbout about;
        if (battle_move_known(battle_party_character(slot), id) && battle_move_about(id, &about) && about.attack && !kills(id) &&
            costly(id) && counted_on(slot, BATTLE_COMMAND_SMOVE, id) > blow) {
            blow = counted_on(slot, BATTLE_COMMAND_SMOVE, id);
            *cost = about.spirit;
        }
    }
    return blow;
}

/* And which S-move that is, -1 for none. */
static int dear_move(int slot) {
    int id, best = -1, blow = 0;
    for (id = 0x24; id < MOVE_COUNT; id++) {
        BattleMoveAbout about;
        if (battle_move_known(battle_party_character(slot), id) && battle_move_about(id, &about) && about.attack && !kills(id) &&
            costly(id) && counted_on(slot, BATTLE_COMMAND_SMOVE, id) > blow) {
            blow = counted_on(slot, BATTLE_COMMAND_SMOVE, id);
            best = id;
        }
    }
    return best;
}

/* Whether somebody was ordered this round to cure a member, or to strengthen them. */
static int given(int slot, int cure) {
    int i;
    for (i = 0; i < planned_count; i++) {
        BattleMoveAbout about;
        if (planned[i].id >= 0 && battle_move_about(planned[i].id, &about) && (cure ? cures : strengthens)(about.effect) &&
            (about.target == 2 || planned[i].target == slot)) {
            return 1;
        }
    }
    return 0;
}

/* The same without what has been done to their attack: the game's sum for Vyse's 38 fell under Aika's best as
 * soon as Vyse was lowered (event battle 162, tenth try), and Aika was given the Increm. */
static int plain_blow(int slot) {
    int cost, percent = battle_attack_percent(slot), blow = dear_blow(slot, &cost);
    return percent > 0 && percent < 100 ? blow * 100 / percent * 100 / percent : blow;
}

/* Whether a member is the one whose costly S-move does most, of those who are up. */
static int leads(int member) {
    int slot, mine = plain_blow(member);
    for (slot = 0; slot < BATTLE_PARTY_SLOTS && mine > 0; slot++) {
        if (slot != member && battle_slot_able(slot) && plain_blow(slot) > mine) {
            return 0;
        }
    }
    return mine > 0;
}

/* Driln on the boss, by whoever would keep the most HP from a hit over the whole party: it takes the boss's
 * boosts and a quarter of attack and defense, so that blows hurt about half as much. Over all the enemies when a
 * spell does that. A boss it can't touch, or that shrugged it off three times, is left alone. */
static int weaken(int member, int target, Order *out) {
    int slot, id, best = -1, most = 0, enemies = 0;
    BattleMoveAbout about;
    if (!against_boss || target < 0) {
        return 0;
    }
    if ((battle_slot_flags(target) & LOWERED) != 0) {
        weakened_tries = 0;
        return 0;
    }
    for (slot = 0; slot < planned_count; slot++) {
        if (planned[slot].id >= 0 && battle_move_about(planned[slot].id, &about) && weakens(about.effect)) {
            return 0;
        }
    }
    for (slot = BATTLE_PARTY_SLOTS; slot < BATTLE_SLOTS; slot++) {
        enemies += battle_slot_present(slot) && battle_slot_hp(slot, NULL) > 0;
    }
    for (slot = 0; slot < BATTLE_PARTY_SLOTS && weakened_tries < WEAKEN_TRIES; slot++) {
        int spare = battle_slot_hp(slot, NULL) - looming(slot);
        for (id = 0; id < 0x24 && spare > most && battle_slot_able(slot); id++) {
            if (battle_move_payable(slot, id) == 1 && battle_move_about(id, &about) && weakens(about.effect) &&
                battle_status_resistance(target, id) > 0) {
                best = slot;
                most = spare;
                *out = make_at(BATTLE_COMMAND_MAGIC, id, target);
            }
        }
    }
    if (best != member) {
        return 0;
    }
    for (id = 0; id < 0x24 && enemies > 1; id++) {
        if (battle_move_payable(member, id) == 1 && battle_move_about(id, &about) && weakens(about.effect) && about.target != 3) {
            *out = make_at(BATTLE_COMMAND_MAGIC, id, target);
        }
    }
    skies_events_note("weakens %d with %d, resistance %d", target, out->id, battle_status_resistance(target, out->id));
    weakened_tries++;
    return 1;
}

/* Lunar Blessing, when two and more who are up go without: HP back for everyone at the end of each round until
 * they fall or it wears off, 200 HP each for about three rounds, for one turn and 12 Spirit: less than one
 * full cure, so only with Spirit to spare. */
static int bless(int member, Order *out) {
    int slot, without = 0, round = battle_round_number(), cost = 0, blow = 0;
    BattleMoveAbout spell;
    if (!against_boss || spending || (blessed_round > 0 && round - blessed_round < BLESS_EVERY)) {
        return 0;
    }
    for (slot = 0; slot < planned_count; slot++) {
        BattleMoveAbout about;
        if (planned[slot].id >= 0 && battle_move_about(planned[slot].id, &about) && regenerates(about.effect)) {
            return 0;
        }
    }
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        without += battle_slot_present(slot) && battle_slot_hp(slot, NULL) > 0 && (battle_slot_flags(slot) & REGENERATING) == 0;
    }
    if (without < 2 || !find_help(member, 0, regenerates, 0, 1, -1, out)) {
        return 0;
    }
    spirit_worth(&cost, &blow);
    if (!battle_move_about(out->id, &spell) || battle_party_spirit() < spell.spirit + cost) {
        return 0; /* it must not put off the party's best S-move */
    }
    skies_events_note("blesses %d without", without);
    blessed_round = round;
    return 1;
}

/* A cure for Driln, else Increm, for `slot`, who leads with a costly S-move, once the Spirit for it is there or
 * comes with the next round. Under Ramirez's Driln Vyse's 38 (21 Spirit) took 0.45 of its 2,400, and with
 * Increm 3,370; the last battle's first try spent ten rounds on Increm that Driln kept from working. A strike
 * that could go off now waits at most once in SHARPEN_EVERY rounds, since Driln may come again. */
static int sharpen(int member, int slot, Order *out) {
    int i, blow, cost = 0, round = battle_round_number(), lowered = (battle_slot_flags(slot) & LOWERED) != 0;
    int (*wanted)(int) = lowered ? cures : strengthens;
    if (!against_boss || spending || !battle_slot_able(slot) || !leads(slot) || may_fall(slot) ||
        (!lowered && (battle_slot_flags(slot) & STRENGTHENED) != 0)) {
        return 0;
    }
    for (i = 0; i < planned_count; i++) {
        BattleMoveAbout about;
        if (planned[i].id >= 0 && battle_move_about(planned[i].id, &about) && wanted(about.effect) &&
            (about.target == 2 || planned[i].target == slot)) {
            return 0;
        }
    }
    blow = dear_blow(slot, &cost);
    if (blow * FINISH >= skies_battle_watch_enemies_hp() || battle_party_spirit() + battle_spirit_refill() <= cost ||
        (battle_party_spirit() >= cost && sharpened_round[slot] > 0 && round - sharpened_round[slot] < SHARPEN_EVERY) ||
        (!find_help(member, lowered && items_open, wanted, 0, 0, slot, out) &&
         !(lowered && find_help(member, items_open, wanted, 0, 1, -1, out)))) {
        return 0;
    }
    skies_events_note("sharpens %d for %d of %d spirit%s", slot, battle_party_spirit(), cost, lowered ? ", lowered" : "");
    sharpened_round[slot] = round;
    return 1;
}

/* Whether a fallen member with an S-move, who does most of the damage, has only one raise coming
 * and it may fail: Risan (effect 0x1B) worked 11 times in 39 against bosses. Its roll out of 100,
 * times the target's own resistance to falling over 10, has to beat 50, so whoever wears something
 * against instant death is the harder to raise (battle_action_status_roll). */
static int one_more_raise(int slot) {
    int i, raises = 0;
    if (battle_slot_present(slot) || battle_slot_hp(slot, NULL) > 0) {
        return 0;
    }
    for (i = 0; i < planned_count; i++) {
        BattleMoveAbout about;
        if (planned[i].id >= 0 && battle_move_about(planned[i].id, &about) && revives(about.effect) &&
            (about.target == 2 || planned[i].target == slot)) {
            if (about.effect != 0x1B) {
                return 0;
            }
            raises++;
        }
    }
    return raises == 1 && strikes(slot);
}

/* Whether a member's S-move should wait: they fight a boss without Increm, someone choosing later can
 * give it, and the Spirit does not pay for both. A round's S-move is soon made up (it took 1,100 from
 * the Coliseum's first boss without Increm, and 1,600 with). */
static int wait_for_strength(int member, int move) {
    BattleMoveAbout blow, about;
    int slot, id;
    if (!against_boss || move < 0 || deadly_foe() || (battle_slot_flags(member) & (STRENGTHENED | LOWERED)) != 0 || !battle_move_about(move, &blow) ||
        skies_battle_watch_best(member, BATTLE_COMMAND_SMOVE, move) * FINISH >= skies_battle_watch_enemies_hp()) {
        return 0;
    }
    for (slot = member + 1; slot < BATTLE_PARTY_SLOTS; slot++) {
        for (id = 0; id < 0x24 && battle_slot_able(slot); id++) {
            if (battle_move_about(id, &about) && strengthens(about.effect) && battle_move_payable(slot, id) == 1 &&
                battle_party_spirit() < blow.spirit + about.spirit) {
                return 1;
            }
        }
    }
    return 0;
}

/* Whether the enemies this battle begins with are a boss, alone, with helpers or as equals. HP against
 * the party's alone does not tell it: the Coliseum's second one has 8,721 to Drachma's 5,127 in New
 * Game+, and 1,709 to 1,981 in a plain game. Nor does one enemy standing out: event battle 21 has two
 * of 4,417 to Vyse's 3,441, and taken for an ordinary battle it was lost with the Spirit unspent; so was
 * 66, three of 1,899, who take 2,000 a round: what they have together counts as well. */
static int begins_with_boss(void) {
    int slot, event, stage, most = 0, next = 0, strongest = 0, together = 0;
    battle_formation_ids(&event, &stage);
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        int maximum;
        battle_slot_hp(slot, &maximum);
        strongest = battle_slot_present(slot) && maximum > strongest ? maximum : strongest;
    }
    for (slot = BATTLE_PARTY_SLOTS; slot < BATTLE_SLOTS; slot++) {
        int maximum;
        battle_slot_hp(slot, &maximum);
        if (!battle_slot_present(slot)) {
            continue;
        }
        together += maximum;
        if (maximum > most) {
            next = most;
            most = maximum;
        } else if (maximum > next) {
            next = maximum;
        }
    }
    return event != -1 && (most >= next * BOSS_TIMES || most >= strongest || together >= strongest);
}

/* The trace's account of a battle's sums: what each enemy takes of each colour, in tenths, and what each
 * member's Attack and moves should take from the first of them. */
static void note_colours(void) {
    int slot, id, first = -1;
    if (policy != POLICY_CARE || !event_boss) {
        return;
    }
    for (slot = BATTLE_PARTY_SLOTS; slot < BATTLE_SLOTS; slot++) {
        if (battle_slot_present(slot)) {
            first = first < 0 ? slot : first;
            skies_events_note("colours %d takes %d %d %d %d %d %d owned %02x", slot, battle_colour_taken(slot, 0),
                              battle_colour_taken(slot, 1), battle_colour_taken(slot, 2), battle_colour_taken(slot, 3),
                              battle_colour_taken(slot, 4), battle_colour_taken(slot, 5), battle_colours_owned());
            skies_events_note("weakening %d resistance %d", slot, battle_status_resistance(slot, DRILN)); /* 0 is proof */
        }
    }
    for (slot = 0; slot < BATTLE_PARTY_SLOTS && first >= 0; slot++) {
        skies_events_note("falling %d resistance %d", slot, battle_status_resistance(slot, 18)); /* to Eternes */
        for (id = -1; id < MOVE_COUNT; id++) {
            int blow = id < 0 || battle_move_known(battle_party_character(slot), id) ? battle_move_damage(slot, id, first, best_colour(slot, first)) : 0;
            BattleMoveAbout about = {0};
            if (id >= 0x24 && battle_move_known(battle_party_character(slot), id) && battle_move_about(id, &about) && !about.attack) {
                skies_events_note("knows %d move %d effect %d target %d spirit %d", slot, id, about.effect, about.target, about.spirit);
            }
            if (blow > 0 && (id < 0 || (battle_move_about(id, &about) && (about.attack || attack_spell(&about, id))))) {
                skies_events_note("foresees %d move %d spirit %d takes %d colour %d of %d", slot, id, about.spirit, blow,
                                  best_colour(slot, first), battle_weapon_colour(slot));
            }
        }
    }
}

/* The boss of an event battle that has called a new helper, in this try or an earlier one, else -1. Event battle 162
 * was lost with three helpers of 2,697 HP felled and two more hurt, and 580 of the boss's 11,621 HP gone. */
static int helped_boss(void) {
    int slot, best = -1, most = 0;
    for (slot = BATTLE_PARTY_SLOTS; slot < BATTLE_SLOTS && event_boss && skies_battle_watch_calls_help(); slot++) {
        int maximum;
        if (battle_slot_hp(slot, &maximum) > 0 && battle_slot_present(slot) && maximum > most) {
            most = maximum;
            best = slot;
        }
    }
    return best;
}

/* A cure for somebody who is stopped (stone, sleep): it gives the party a turn back, so it comes before any
 * healing. Aika healed a Vyse of stone at 45%, was turned to stone too, and three enemies of 1,512 HP had
 * the battle, with Curia known to all three and paid for (New Game+, session 20). Whoever leads leaves it to
 * somebody choosing later: Vyse freed the others in three of nine rounds, and their S-move was what hurt the boss. */
static int free_stopped(int member, Order *out) {
    int slot;
    for (slot = member + 1; slot < BATTLE_PARTY_SLOTS && against_boss && leads(member); slot++) {
        Order later;
        if (battle_slot_able(slot) && (find_help(slot, items_open, cures, 0, 0, slot, &later) || find_help(slot, items_open, cures, 0, 1, -1, &later))) {
            return 0;
        }
    }
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        if (slot != member && battle_slot_present(slot) && battle_slot_hp(slot, NULL) > 0 && !battle_slot_able(slot) &&
            (battle_slot_flags(slot) & AILING) != 0 && !given(slot, 1) &&
            (find_help(member, items_open, cures, 0, 0, slot, out) || find_help(member, items_open, cures, 0, 1, -1, out))) {
            cured_round[slot] = battle_round_number();
            return 1;
        }
    }
    return 0;
}

/* The plan against an enemy whose hit over the whole party may come in any round. Nothing foretells the round,
 * so nobody waits for it: whoever leads does nothing but bring their dear S-move off, strengthened, and heal
 * themself when nearly down; the others raise, heal the party together as soon as it lacks something, keep the
 * leader strengthened, and fill the gauge. In small models of event battles 52 and 162 with the enemy's real odds
 * this won
 * 65% of the first and 85% of the second, where healing by need won a twentieth and half. */
static int weather(int member, int available, int target, Order *out) {
    int slot, cost = 0, percent = battle_attack_percent(member), hp = battle_slot_hp(member, NULL), lead = -1, blow, spirit = battle_party_spirit();
    int able = available & (1 << BATTLE_COMMAND_SMOVE), move, up = 0, party = 0, maximum;
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        lead = battle_slot_able(slot) && leads(slot) ? slot : lead;
        up += battle_slot_able(slot) != 0;
        battle_slot_hp(slot, &maximum);
        party += maximum > 0;
    }
    /* A party of two has nobody to spare for it: both would raise and heal, and nobody strike. Event battle 3 was
     * lost so in round 65 with 7,532 of the boss's 9,989 HP left (the mini PC, 2026-12-29); without the plan it was won in 11. */
    if (party <= ALONE || lead < 0 || dear_blow(lead, &cost) <= 0) {
        return 0;
    }
    move = able ? best_smove(member, 0, 1) : -1;
    if (move >= 0 && skies_battle_watch_best(member, BATTLE_COMMAND_SMOVE, move) >= skies_battle_watch_enemies_hp()) {
        *out = make_at(BATTLE_COMMAND_SMOVE, move, target);
        return 1;
    }
    if (member == lead && up > ALONE) { /* of the last two up, both raise: Gilder stood alone for five rounds and never did */
        blow = dear_blow(member, &cost);
        move = dear_move(member);
        if (able && move >= 0 && battle_move_payable(member, move) == 1 && percent >= 100 &&
            hp * 100 >= looming_soon(member) * STILL_STRIKES &&
            (percent > 100 || brimming() || !find_help(member, 0, strengthens, 0, 0, member, out) || blow >= skies_battle_watch_enemies_hp())) {
            *out = make_at(BATTLE_COMMAND_SMOVE, move, target);
            return 1;
        }
        if (hp * 100 < looming_soon(member) * STILL_STRIKES && find_help(member, items_open, heals, 9999, 0, member, out)) {
            return 1;
        }
        if (percent <= 100 && spirit + battle_spirit_refill() > cost && !given(member, percent < 100) &&
            find_help(member, percent < 100 && items_open, percent < 100 ? cures : strengthens, 0, 0, member, out)) {
            return 1;
        }
        *out = make((available & (1 << BATTLE_COMMAND_FOCUS)) != 0 ? BATTLE_COMMAND_FOCUS : BATTLE_COMMAND_GUARD, -1);
        return 1;
    }
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        if (hp_to_be(slot, &maximum) == 0 && find_help(member, items_open, revives, 2, 0, slot, out)) {
            return 1;
        }
    }
    if (heals_party(member, -1, out) || heal(member, WELL, out)) {
        return 1;
    }
    percent = battle_attack_percent(lead);
    if (percent <= 100 && !given(lead, percent < 100) &&
        find_help(member, percent < 100 && items_open, percent < 100 ? cures : strengthens, 0, 0, lead, out)) {
        return 1;
    }
    if (move >= 0 && battle_attack_percent(member) >= 100) {
        BattleMoveAbout about;
        if (battle_move_about(move, &about) && spirit - about.spirit > cost) {
            *out = make_at(BATTLE_COMMAND_SMOVE, move, target); /* what is left still pays for the leader's */
            return 1;
        }
    }
    *out = make((available & (1 << BATTLE_COMMAND_FOCUS)) == 0 || brimming() || guard_saves(member) ? BATTLE_COMMAND_GUARD : BATTLE_COMMAND_FOCUS, -1);
    return 1;
}

/* Lunar Light, once enough of the party's HP is gone with what is planned so far, the fallen counted whole: it does in one
 * turn what four would, and the turns are what the Banes' Explosive Powder (event battle 166, 3,300 from each
 * of the four) leaves too few of. It goes before the raising and healing of one member at a time. */
static int renew(int member, Order *out) {
    int slot, gone = 0, whole = 0;
    if (!against_boss || !find_help(member, 0, renews, 0, 1, -1, out)) {
        return 0;
    }
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        int maximum, hp = hp_to_be(slot, &maximum);
        if (hp >= 0) {
            gone += maximum - hp;
            whole += maximum;
        }
    }
    if (gone * 100 < whole * WORTH_RENEWING) {
        return 0;
    }
    skies_events_note("renews %d of %d gone", gone, whole);
    return 1;
}

/* Whoever's S-move does most, of those who are up; -1 when nobody has one. */
static int chief(void) {
    int slot, id, best = -1, most = 0;
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        for (id = 0x24; id < MOVE_COUNT && battle_slot_able(slot); id++) {
            BattleMoveAbout about;
            if (battle_move_known(battle_party_character(slot), id) && battle_move_about(id, &about) && about.attack && !kills(id) &&
                blow_worth(slot, id) > most) {
                most = blow_worth(slot, id);
                best = slot;
            }
        }
    }
    return best;
}

/* The plan against enemies that announce their heavy hits (event battle 17: Engage, then Death Waltz in the enemy's
 * next turn, 2,000 to 2,900 HP from each of the four, and each of the two enemies has it). Whoever an announced hit
 * would fell, with a usual round's losses on top, guards, which halves it. Whoever strikes hardest strikes, and heals
 * the whole party first when low, since nobody choosing before the others can know what they will do. The others
 * raise, heal the party as soon as that gives back a little more than one member's worth, give Increm to all, and use
 * the Spirit. In a model of that battle, told of the tell, it won 68 in 100, and the plan for other bosses 19 (2026-12-29). */
static int brace(int member, int available, int target, Order *out) {
    int maximum, hp = hp_to_be(member, &maximum), lead = chief(), slot, i, alone, power, spell;
    int told = skies_battle_watch_announced(member), usual = skies_battle_watch_worst_round(member);
    int move = (available & (1 << BATTLE_COMMAND_SMOVE)) != 0 ? best_smove(member, 0, 1) : -1;
    int guards = told > 0 && hp > told / 2 && (available & (1 << BATTLE_COMMAND_GUARD)) != 0;
    BattleMoveAbout about;
    Order party;
    if (!against_boss || !skies_battle_watch_tells() || lead < 0) {
        return 0;
    }
    if (guards && hp <= told + told / 10 + (member == lead ? 0 : usual)) {
        *out = make(BATTLE_COMMAND_GUARD, -1);
        return 1;
    }
    if (member == lead) {
        if (hp * 100 < maximum * HIT_LOW && heals_party(member, -1, out)) {
            return 1;
        }
        *out = move >= 0 ? make_at(BATTLE_COMMAND_SMOVE, move, target)
                         : make((available & (1 << BATTLE_COMMAND_FOCUS)) != 0 ? BATTLE_COMMAND_FOCUS : BATTLE_COMMAND_GUARD, -1);
        return 1;
    }
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        if (hp_to_be(slot, &maximum) == 0 && find_help(member, items_open, revives, 2, 0, slot, out)) {
            return 1;
        }
    }
    if (find_help(member, items_open, heals, 1, 1, -1, &party) && battle_move_about(party.id, &about)) {
        power = heals_fully(about.effect) ? 9999 : about.power;
        if (gives_back(power, -1, &alone) > (power > 1000 ? 1000 : power)) {
            *out = party;
            return 1;
        }
    }
    for (i = 0; i < BATTLE_PARTY_SLOTS; i++) {
        slot = (lead + i) % BATTLE_PARTY_SLOTS;
        if (battle_slot_able(slot) && battle_attack_percent(slot) == 100 && !given(slot, 0) &&
            find_help(member, 0, strengthens, 0, 0, slot, out)) {
            return 1;
        }
    }
    if (move >= 0) {
        *out = make_at(BATTLE_COMMAND_SMOVE, move, target);
        return 1;
    }
    if (guards && hp <= told * 2) {
        *out = make(BATTLE_COMMAND_GUARD, -1);
        return 1;
    }
    spell = brimming() && (available & (1 << BATTLE_COMMAND_MAGIC)) != 0 ? best_spell(member, 0) : -1;
    *out = spell >= 0 ? make_at(BATTLE_COMMAND_MAGIC, spell, target)
           : !brimming() && (available & (1 << BATTLE_COMMAND_FOCUS)) != 0 ? make(BATTLE_COMMAND_FOCUS, -1)
                                                                          : make_at(BATTLE_COMMAND_ATTACK, -1, target);
    return 1;
}

static Order care(const BattleMenuView *ring) {
    int slot, enemies = 0, weakest = -1, weakest_hp = 0, weakest_max = 0, worst = -9, stances = 0, strongest = 0, round = battle_round_number();
    int member = ring->member, biggest = -1, biggest_max = 0, fallen = 0, move, limit, waits;
    Order help;
    against_boss = event_boss;
    only_boss = helped_boss();
    items_open = (ring->available & (1 << BATTLE_COMMAND_ITEM)) != 0;
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        int maximum;
        battle_slot_hp(slot, &maximum);
        strongest = maximum > strongest ? maximum : strongest;
    }
    for (slot = BATTLE_PARTY_SLOTS; slot < BATTLE_SLOTS; slot++) {
        int maximum, danger, hp = battle_slot_hp(slot, &maximum);
        if (!battle_slot_present(slot) || hp <= 0) {
            continue;
        }
        enemies++;
        biggest = maximum > biggest_max ? slot : biggest;
        biggest_max = maximum > biggest_max ? maximum : biggest_max;
        stances += (battle_slot_flags(slot) & STANCE) != 0;
        danger = deadly(slot) - ((battle_slot_flags(slot) & STANCE) != 0 ? 2 : 0); /* one that would hit back is left */
        against_boss |= maximum >= strongest * BOSS_TIMES;
        if (only_boss >= 0) { /* the helpers come back for nothing, unless the boss would hit back */
            danger = (slot == only_boss) - ((battle_slot_flags(slot) & STANCE) != 0 ? 2 : 0);
        }
        if (weakest < 0 || danger > worst || (danger == worst && hp < weakest_hp)) {
            worst = danger;
            weakest = slot;
            weakest_hp = hp;
            weakest_max = maximum;
        }
    }
    spending = against_boss && brimming();
    walled = against_boss && stopped_last && battle_spirit(&limit) >= limit;
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        int maximum;
        fallen += hp_to_be(slot, &maximum) == 0;
    }
    heavy_now = against_boss && skies_battle_watch_heavy_in(round, member) > 0;
    heavy_round = heavy_now ? round : against_boss && skies_battle_watch_heavy_in(round + 1, member) > 0 ? round + 1 : 0;
    if (free_stopped(member, &help)) {
        return help;
    }
    if ((ring->available & (1 << BATTLE_COMMAND_SMOVE)) != 0 && renew(member, &help)) {
        return help;
    }
    if ((ring->available & (1 << BATTLE_COMMAND_MAGIC)) != 0 && fallen < 2 && weaken(member, only_boss >= 0 ? only_boss : biggest, &help)) {
        return help;
    }
    if (brace(member, ring->available, weakest, &help)) {
        return help;
    }
    if (heavy_now) {
        /* The round of the heavy hit: whoever it would fell, or take most of their HP, guards when that
         * leaves them standing. One it would fell even so heals somebody who can still be saved, or
         * fights on. */
        int maximum, hp = hp_to_be(member, &maximum), hit = skies_battle_watch_heavy_in(round, member);
        if (hp >= to_stand(member) && (hp <= hit + hit / 10 || hit * 100 >= maximum * WORTH_GUARDING) &&
            (ring->available & (1 << BATTLE_COMMAND_GUARD)) != 0 &&
            skies_battle_watch_enemies_hp() > skies_battle_watch_best(member, BATTLE_COMMAND_ATTACK, -1)) {
            return make(BATTLE_COMMAND_GUARD, -1);
        }
    }
    if (looming_soon(member) > 0 && weather(member, ring->available, weakest, &help)) {
        return help;
    }
    if (fallen < 2 && (ring->available & (1 << BATTLE_COMMAND_SMOVE)) != 0 && bless(member, &help)) {
        return help;
    }
    if (fallen < 2 && can_save(member) && !can_save(member + 1) && heal(member, 0, &help)) { /* two down: raising comes first */
        return help;
    }
    /* Against a boss whoever has an S-move strikes while someone after them can help: else a party
     * raising and healing each round does no more damage, with the Spirit unspent (event fight 24). */
    if (sharpen(member, member, &help)) {
        return help;
    }
    move = against_boss ? best_smove(member, 0, 1) : -1;
    waits = wait_for_strength(member, move);
    move = waits ? -1 : move;
    if (move >= 0 && (ring->available & (1 << BATTLE_COMMAND_SMOVE)) != 0 &&
        ((helper_later(member) && !((may_fall(member) || battle_attack_percent(member) < 100) && costly(move))) ||
         skies_battle_watch_best(member, BATTLE_COMMAND_SMOVE, move) * FINISH >= skies_battle_watch_enemies_hp())) {
        return make_at(BATTLE_COMMAND_SMOVE, move, weakest);
    }
    /* So does one whose S-move is a waste here, with a spell or Attack, when nobody has struck yet this
     * round: event battle 17 was lost with the enemies hardly scratched, all turns spent on raising. */
    if (against_boss && move < 0 && !waits && fallen < 2 && planned_count == 0 && helper_later(member) && !may_fall(member) &&
        best_smove_of(member, 0, 1, 1) >= 0) {
        move = best_spell(member, 0);
        if ((ring->available & (1 << BATTLE_COMMAND_FOCUS)) != 0 && worth_focusing(member, move)) {
            return make(BATTLE_COMMAND_FOCUS, -1);
        }
        if (move >= 0 && spell_worth(member, move) > blow_worth(member, -1) && (ring->available & (1 << BATTLE_COMMAND_MAGIC)) != 0) {
            return make_at(BATTLE_COMMAND_MAGIC, move, weakest);
        }
        if (took(member, BATTLE_COMMAND_ATTACK, -1) != 0) {
            return make_at(BATTLE_COMMAND_ATTACK, -1, weakest);
        }
    }
    if (fallen >= 2 && find_help(member, items_open, revives, against_boss ? 2 : 0, 1, -1, &help)) {
        return help;
    }
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        int maximum;
        if ((hp_to_be(slot, &maximum) == 0 || (against_boss && one_more_raise(slot))) &&
            (find_help(member, items_open, revives, against_boss ? 2 : 0, 0, slot, &help) || find_help(member, items_open, revives, against_boss ? 2 : 0, 1, -1, &help))) {
            return help;
        }
    }
    if (heal(member, LOW, &help)) {
        return help;
    }
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        if (battle_slot_present(slot) && (battle_slot_flags(slot) & AILING) != 0 &&
            (cured_round[slot] == 0 || round - cured_round[slot] >= CURE_EVERY) &&
            (find_help(member, items_open, cures, 0, 0, slot, &help) || find_help(member, items_open, cures, 0, 1, -1, &help))) {
            cured_round[slot] = round;
            return help;
        }
    }
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        if (sharpen(member, slot, &help)) {
            return help;
        }
    }
    if (looming_soon(member) > 0 && (ring->available & (1 << BATTLE_COMMAND_FOCUS)) != 0 && worth_focusing(member, best_spell(member, 0))) {
        return make(BATTLE_COMMAND_FOCUS, -1); /* where one hit takes everyone's Increm with it, the Spirit for the leader's comes first */
    }
    if (against_boss && skies_battle_watch_enemies_hp() > strongest && strengthen(member, &help)) {
        return help;
    }
    if (enemies == 1 && weakest_hp * 100 < weakest_max * WEAK && topping_rounds < TOPPING_LIMIT) {
        int healing = someone_later(member, 0, 0, 0);
        for (slot = 0; slot < planned_count; slot++) {
            BattleMoveAbout about;
            healing |= planned[slot].id >= 0 && battle_move_about(planned[slot].id, &about) && heals(about.effect);
        }
        if (heal(member, TOPPED, &help)) {
            topping_rounds += !healing;
            return help;
        }
        for (slot = 0; slot < BATTLE_PARTY_SLOTS && healing; slot++) {
            int maximum, hp = battle_slot_hp(slot, &maximum);
            if (hp > 0 && hp * 100 < maximum * TOPPED) {
                topping_rounds += planned_count == 0;
                return make(BATTLE_COMMAND_GUARD, -1); /* the last blow waits for the healing */
            }
        }
    }
    if (spending && walled && dearest(member, weakest, &help) && (ring->available & (1 << help.kind)) != 0) {
        return help;
    }
    move = against_boss ? best_smove(member, 0, 1) : enemies >= CROWD ? best_smove(member, 1, 1) : -1;
    move = waits ? -1 : move;
    if (move < 0 && !waits) {
        move = best_smove(member, 0, stances == enemies ? 1 : 2); /* Spirit to spare is no use after the battle */
    }
    if (move >= 0 && (ring->available & (1 << BATTLE_COMMAND_SMOVE)) != 0 &&
        (spending || !against_boss || !costly(move) || battle_attack_percent(member) >= 100)) {
        return make_at(BATTLE_COMMAND_SMOVE, move, weakest); /* 38 took 34 at 75%, and its 21 Spirit all the same */
    }
    /* Vyse and Drachma hit harder than they cast */
    move = stances == enemies ? best_spell(member, 0)
           : enemies >= MASS && !against_boss && battle_party_character(member) != 0 && battle_party_character(member) != 3
               ? best_spell(member, 1) : -1;
    if (against_boss && move < 0) {
        int spell = best_spell(member, 0);
        if (spell >= 0 && spell_worth(member, spell) > blow_worth(member, -1)) {
            move = spell;
        }
    }
    if (spending && move < 0) {
        move = best_spell(member, 0);
    }
    if ((ring->available & (1 << BATTLE_COMMAND_FOCUS)) != 0 && worth_focusing(member, move)) {
        return make(BATTLE_COMMAND_FOCUS, -1);
    }
    if (against_boss && move < 0 && battle_slot_mp(member) < 1 && casts_better(member) &&
        find_help(member, items_open, restores_mp, MP_TO_SPARE, 0, member, &help)) {
        return help;
    }
    if (move >= 0 && (ring->available & (1 << BATTLE_COMMAND_MAGIC)) != 0) {
        return make_at(BATTLE_COMMAND_MAGIC, move, weakest);
    }
    if (stances == enemies && enemies > 0 && stance_rounds < STANCE_ROUNDS) {
        stance_rounds += planned_count == 0;
        return make(BATTLE_COMMAND_GUARD, -1);
    }
    /* An attack that took nothing last time costs HP when it is answered: Focus pays for an S-move. */
    if (against_boss && !spending && took(member, BATTLE_COMMAND_ATTACK, -1) == 0 &&
        (ring->available & (1 << BATTLE_COMMAND_FOCUS)) != 0) {
        return make(BATTLE_COMMAND_FOCUS, -1);
    }
    return make_at(BATTLE_COMMAND_ATTACK, -1, weakest);
}

/* Care: whether the enemies have lost nothing for too long, asked once a round. */
static int hopeless(void) {
    int hp = skies_battle_watch_enemies_hp(), slot, count = 0;
    stopped_last = hp_before >= 0 && hp >= hp_before;
    hp_before = hp;
    for (slot = BATTLE_PARTY_SLOTS; slot < BATTLE_SLOTS; slot++) {
        count += battle_slot_present(slot);
    }
    if (hopeful_round < 0 || count != enemies_then || hp < lowest_enemies) {
        lowest_enemies = hp;
        enemies_then = count;
        hopeful_round = battle_round_number();
    }
    return battle_round_number() - hopeful_round >= HOPELESS_ROUNDS;
}

static Order decide(const BattleMenuView *ring) {
    switch (policy) {
    case POLICY_COVER:
        return cover(ring);
    case POLICY_ENDURE:
        return endure();
    case POLICY_QUEUE:
        if (queued_next[ring->member] < queued_count[ring->member]) {
            return queued[ring->member][queued_next[ring->member]++];
        }
        return make(BATTLE_COMMAND_GUARD, -1);
    case POLICY_CARE:
        return care(ring);
    default:
        return make(BATTLE_COMMAND_ATTACK, -1);
    }
}

/* --- one press towards the order --- */

static u16 refuse(const char *why, const BattleMenuView *view) {
    refusals++;
    skies_events_note("refused %d %d %d %s", order_member, order.kind, order.id, why);
    skies_log(SKIES_LOG_WARNING, MODULE, "slot %d's order %d %d refused: %s; attacking", order_member, order.kind,
              order.id, why);
    order = make(BATTLE_COMMAND_ATTACK, -1);
    return view->menu == BATTLE_MENU_RING ? 0 : PAD_BUTTON_B;
}

static int entry_of(const BattleMenuView *view, int id) {
    int i;
    for (i = 0; i < view->count && i < 8; i++) {
        if (view->ids[i] == id) {
            return i;
        }
    }
    return -1;
}

static u16 to_entry(const BattleMenuView *view, int at) {
    return at > view->cursor ? PAD_BUTTON_DOWN : at < view->cursor ? PAD_BUTTON_UP : PAD_BUTTON_A;
}

static u16 next_press(const BattleMenuView *view) {
    int at, slice;
    switch (view->menu) {
    case BATTLE_MENU_RING:
        slice = order.kind == BATTLE_COMMAND_SPECIAL ? 6 : order.kind;
        if ((view->available & (1 << slice)) == 0) {
            return refuse("not on the wheel", view);
        }
        pages_turned = 0;
        /* a player's first look at a boss: the weapon takes the colour that hurts it most */
        if (policy == POLICY_CARE && against_boss && (order.kind == BATTLE_COMMAND_ATTACK || order.kind == BATTLE_COMMAND_SMOVE) &&
            order.target >= BATTLE_PARTY_SLOTS && best_colour(view->member, order.target) != battle_weapon_colour(view->member)) {
            return PAD_BUTTON_Y;
        }
        /* LEFT turns towards 6 (Run), RIGHT towards 0 (Focus) */
        return view->cursor < slice ? PAD_BUTTON_LEFT : view->cursor > slice ? PAD_BUTTON_RIGHT : PAD_BUTTON_A;
    case BATTLE_MENU_MAGIC:
        if (order.kind != BATTLE_COMMAND_MAGIC) {
            return PAD_BUTTON_B;
        }
        if (view->category != battle_move_element(order.id)) {
            return (view->available & (1 << battle_move_element(order.id))) == 0 ? refuse("no such element", view)
                                                                                 : PAD_BUTTON_RIGHT;
        }
        break;
    case BATTLE_MENU_SMOVE:
        if (order.kind != BATTLE_COMMAND_SMOVE) {
            return PAD_BUTTON_B;
        }
        break;
    case BATTLE_MENU_SPECIAL:
        if (order.kind != BATTLE_COMMAND_SPECIAL) {
            return PAD_BUTTON_B;
        }
        break;
    case BATTLE_MENU_ITEMS:
        if (order.kind != BATTLE_COMMAND_ITEM) {
            return PAD_BUTTON_B;
        }
        if (view->category != 9) {
            /* in the list, B goes up to the category row first */
            return (view->available & 1) == 0 ? refuse("no items", view) : view->state == 3 ? PAD_BUTTON_B : PAD_BUTTON_RIGHT;
        }
        if (view->state == 2) {
            return PAD_BUTTON_A;
        }
        if (entry_of(view, order.id) < 0) {
            return view->pages > 1 && ++pages_turned < PAGES_LIMIT ? PAD_BUTTON_RIGHT : refuse("not listed", view);
        }
        break;
    case BATTLE_MENU_ENEMY:
    case BATTLE_MENU_PARTY:
        if (order.kind != battle_command_kind(view->member)) {
            return PAD_BUTTON_B;
        }
        at = order.target >= 0 ? entry_of(view, order.target) : view->cursor;
        return to_entry(view, at < 0 ? view->cursor : at);
    default:
        return PAD_BUTTON_B; /* the weapon's colour: never asked for */
    }
    at = entry_of(view, order.id);
    if (at < 0) {
        return refuse("not listed", view);
    }
    if (at == view->cursor && !view->active[at]) {
        return refuse("greyed", view);
    }
    return to_entry(view, at);
}

/* What a press changes: any of it moving is the menu's answer. */
static unsigned int signature(const BattleMenuView *view) {
    const int parts[] = {view->menu,  view->state, view->member,          view->cursor,          view->category,
                         view->page,  battle_phase(), battle_phase_step(), battle_round_number(),
                         battle_weapon_colour(view->member)};
    return skies_press_mark(parts, (int)(sizeof(parts) / sizeof(parts[0])));
}

static u16 choose(unsigned int frame, const char **why) {
    BattleMenuView view;
    unsigned int mark;
    u16 button;
    battle_menu_view(&view);
    mark = signature(&view);
    if (view.ready) {
        menu_frame = frame;
    } else if (frame - menu_frame > LOST_LIMIT) {
        *why = "no battle menu took input for 600 frames";
        return 0;
    }
    switch (skies_press_step(&press, frame, mark, &button)) {
    case SKIES_PRESS_HELD:
        return button;
    case SKIES_PRESS_MISSED:
        skies_events_note("missed %d %d %04x", view.menu, view.state, press.button);
        skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: menu %d (state %d, cursor %d) did not take button %04x", frame,
                  view.menu, view.state, view.cursor, press.button);
        if (press.in_a_row > SKIES_PRESS_MISS_LIMIT) {
            *why = "a battle menu took no press";
        }
        return 0;
    case SKIES_PRESS_FREE:
        break;
    }
    if (!view.ready) {
        return 0;
    }
    if (skies_battle_watch_fights() != seen_fight || battle_round_number() != seen_round) {
        if (skies_battle_watch_fights() != seen_fight) {
            endure_unseen = -1;
            endure_attack = 0;
            saving_rounds = 0;
            topping_rounds = 0;
            stance_rounds = 0;
            hopeful_round = -1;
            hp_before = -1;
            event_boss = begins_with_boss();
            note_colours();
            memset(cured_round, 0, sizeof(cured_round));
            memset(sharpened_round, 0, sizeof(sharpened_round));
            weakened_tries = 0;
            blessed_round = 0;
        }
        seen_fight = skies_battle_watch_fights();
        seen_round = battle_round_number();
        order_member = -1;
        planned_count = 0;
        if (policy == POLICY_CARE && hopeless()) {
            skies_events_note("hopeless %d", lowest_enemies);
            *why = "the enemies lost no HP for 40 rounds";
            return 0;
        }
    }
    if (order_member != view.member) {
        if (view.menu != BATTLE_MENU_RING) {
            return 0;
        }
        order_member = view.member;
        order = decide(&view);
        if (planned_count < BATTLE_PARTY_SLOTS) {
            planned_by[planned_count] = order_member;
            planned[planned_count++] = order;
        }
    }
    return skies_press_begin(&press, frame, mark, next_press(&view));
}

/* The battle's buttons for this frame, while its phases run; `why` is set when the run
 * should fail. */
unsigned short skies_driver_buttons(unsigned int frame, const char **why) {
    unsigned int progress = skies_battle_watch_progress();
    if (progress != quiet_mark || frame - last_frame > 60) { /* or a new battle */
        quiet_mark = progress;
        quiet_frame = frame;
        quiet_logged = 0;
    }
    last_frame = frame;
    if (battle_phase() == BATTLE_PHASE_CHOOSE) {
        quiet_frame = frame;
        return choose(frame, why);
    }
    menu_frame = frame;
    press.pressing = 0;
    if (skies_sense_window_waits() || skies_events_waits_press()) { /* the battle's story talks */
        return frame % 8 < 3 ? PAD_BUTTON_A : 0;
    }
    if (frame - quiet_frame > STALL_LIMIT) {
        *why = "nothing happened in the battle for 9000 frames";
        return 0;
    }
    if (frame - quiet_frame > QUIET_LIMIT) {
        if (!quiet_logged) {
            quiet_logged = 1;
            skies_events_note("quiet phase %d step %d slot %d", battle_phase(), battle_phase_step(), battle_acting_slot());
            skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: phase %d step %d, nothing for %d frames; pressing A", frame,
                      battle_phase(), battle_phase_step(), QUIET_LIMIT);
        }
        return frame % 20 < 3 ? PAD_BUTTON_A : 0;
    }
    return 0;
}
