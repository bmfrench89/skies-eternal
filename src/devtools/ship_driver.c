/*
 * The ship battle driver (docs/bot.md, "Phase 4"): fills the turn's grid by name. The pilot
 * (pilot.c) hands it every ship battle; a route's `ships POLICY` line says how to play them.
 *
 * As the battle driver does, it reads the menu that has the input (ship_menu_view), works
 * out the one press that brings it nearer the member's order, and confirms each press by
 * what it changed (press.h). A list's cursor, tab and page and the round picked are read
 * before each press, and an order is only given when the game's own rules allow it: the gun
 * is free, the Spirit is there and a round is open for it (ship_access.h).
 *
 * The policies:
 *
 *   win    the special cannon when its C! round comes, else the strongest gun the Spirit
 *          pays for, else Focus, else Guard. What a route gets that says nothing
 *   cover  each thing nobody has done in this run: every gun, spell, crew command, item,
 *          Guard and Focus, each once, saving Spirit with Focus for what it does not pay for
 *          yet; then `win`. Guns that run on go as far as they can, and every other turn a
 *          command takes the last round open to it, not the first
 *   care   without cheats: repairs the ship before a turn as bad as the worst so far could sink
 *          it, shields or guards the round the enemy hits hardest in, keeps a boost running, and
 *          fires each gun where it does the most damage (`shiprow` in the trace has the figures,
 *          `shipgun` and `shipcrew` what the crew had to use)
 *
 * A member can be left with no round ("Please redo the other character's commands"): the
 * one before then chooses again, and takes a round it has not had this turn; with none
 * left, B goes back to the member before that.
 *
 * It reads the game and presses buttons; it writes nothing and draws nothing from the
 * game's random stream, so a run repeats exactly.
 */

#include "../game/include/ship_access.h"
#include "bot.h"
#include "bridge.h"
#include "platform.h"
#include "press.h"

#include <string.h>

#define MODULE "skies::ship"
#define LOST_LIMIT 900      /* frames of the command menu with nothing taking input */
#define QUIET_LIMIT 1800    /* frames with nothing happening before A is tried */
#define STALL_LIMIT 12000   /* and before the run fails */
#define SAVING_LIMIT 12     /* turns to save Spirit for before a command is out of reach */
#define REDO_LIMIT 24       /* times a turn sends a member back before the run fails */
#define PAGES_LIMIT 16
#define HOPELESS_LIMIT 25   /* turns without the enemy's ship losing HP before the run fails */
#define TURN_PRESSES 800    /* presses one turn's grid takes before the run fails; a long one is under 200 */

typedef enum { POLICY_NONE, POLICY_WIN, POLICY_COVER, POLICY_CARE } Policy;
static const char *const policy_names[] = {"-", "win", "cover", "care"};

typedef struct {
    int kind;  /* SHIP_CARD_* */
    int id;    /* a gun, spell, item or crew member, 0 for none */
    int round; /* the round to play it in */
    int last;  /* a gun that runs on: the last one */
} Order;

void skies_events_note(const char *format, ...) SKIES_PRINTF(1, 2);

static Policy policy = POLICY_WIN;
static SkiesPress press;
static unsigned int refusals;

static Order order;                  /* the member's in hand */
static int order_member = -1;        /* whose, -1 when none has been decided */
static unsigned int seen_fight;      /* the battle and turn it was decided in */
static int seen_turn;
static Order planned[SHIP_MEMBERS];  /* this turn's, by member */
static int planned_count;            /* the members who have chosen */
static unsigned int tried[SHIP_MEMBERS]; /* rounds a member took that left another with none */
static int redone;
static int going_back;               /* B on the wheel: every round of the member's was tried */
static int pages_turned;
static unsigned int turn_presses;    /* press.presses when the turn began */
static int saving_turns;             /* turns in a row that ordered nothing new */

/* What `care` has seen of the battle: the enemy's hits, by the round they fell in. */
static int round_seen = -1;          /* ship_round at the last look */
static int round_hp;                 /* the party's HP when that round began */
static int round_theirs[SHIP_MEMBERS]; /* the enemy's damage figure of each round of the turn, 0 when no gun of its could reach */
static int turn_loss;                /* HP lost to the enemy so far this turn */
static int silencer;                 /* the enemy has silenced the crew in this battle */
static int worst_turn, worst_round;  /* the most lost in a turn, and in a round of figure 10 */

/* `broadside` lines: what lost tries taught of a ship battle's hits. */
#define LESSONS 8
static struct {
    int route;   /* the battle's route word */
    int percent; /* of the ship's HP that one hit takes */
    int below;   /* in turns that begin with the enemy at or under this per cent of its HP */
} broadsides[LESSONS];
static int broadside_count;

static int kits_plenty;              /* the hold has CARE_KITS and more */
static int mending;                  /* this turn's last round is kept for the last member's kit */
static int topping_now, topping_turns; /* the last shot waits for repairs this turn; the turns it has waited */

static int enemy_first;              /* the enemy's HP when the battle began */
static int enemy_hp;                 /* the enemy's HP at the last turn that began with less than before */
static int idle_turns;               /* and the turns since */
static int turns_begun;              /* the turns ordered in this battle, this one too */

static unsigned int menu_frame;      /* the last frame the menu took input */
static unsigned int quiet_mark, quiet_frame, last_frame;
static int quiet_logged;

int skies_ship_driver_policy(const char *name) {
    int i;
    for (i = 1; i < (int)(sizeof(policy_names) / sizeof(policy_names[0])); i++) {
        if (strcmp(name, policy_names[i]) == 0) {
            return i;
        }
    }
    return 0;
}

int skies_ship_driver_warn(int route, int percent, int below) {
    if (broadside_count == LESSONS || percent < 1 || percent > 100 || below < 1 || below > 100) {
        return 0;
    }
    broadsides[broadside_count].route = route;
    broadsides[broadside_count].percent = percent;
    broadsides[broadside_count++].below = below;
    return 1;
}

void skies_ship_driver_begin(int which) {
    policy = (Policy)which;
    skies_events_note("ships %s", policy_names[policy]);
}

void skies_ship_driver_report(void) {
    if (skies_ship_watch_fights() != 0) {
        skies_events_note("ship driver presses %u missed %u refused %u", press.presses, press.misses, refusals);
        skies_log(SKIES_LOG_INFO, MODULE, "the ship driver: %u battles, %u presses, %u missed, %u orders refused",
                  skies_ship_watch_fights(), press.presses, press.misses, refusals);
    }
}

/* --- the policies --- */

/* A round for the command that has not left another member with none, or -1. */
static int pick_round(int member, int kind, int id) {
    int count = ship_rounds(), i, late = policy == POLICY_COVER && ship_turn() % 2 == 1;
    for (i = 0; i < count; i++) {
        int round = late ? count - 1 - i : i;
        if ((tried[member] & (1u << round)) == 0 && ship_round_open(member, kind, id, round)) {
            return round;
        }
    }
    return -1;
}

/* The order, when a round is left for it. */
static int place(Order *out, int member, int kind, int id) {
    int round = pick_round(member, kind, kind == SHIP_CARD_CANNON ? id : -1);
    if (round < 0) {
        return 0;
    }
    out->kind = kind;
    out->id = id;
    out->round = round;
    out->last = -1;
    if (kind == SHIP_CARD_CANNON) {
        int gun = ship_cannon_kind(id);
        if (gun == SHIP_CANNON_SECONDARY) {
            out->last = policy == POLICY_COVER ? ship_last_round(id, round) : round;
        } else if (gun == SHIP_CANNON_TORPEDO) {
            out->last = policy == POLICY_COVER ? ship_last_round(id, round) : round + 1;
        }
    }
    return 1;
}

static int win(Order *out, int member) {
    static const int by_kind[] = {SHIP_CANNON_KIND_SPECIAL, SHIP_CANNON_MAIN, SHIP_CANNON_TORPEDO, SHIP_CANNON_SECONDARY};
    int i, cannon;
    for (i = 0; i < 4; i++) {
        int best = -1, best_cost = -1;
        for (cannon = 0; cannon < SHIP_CANNONS; cannon++) {
            int cost = ship_cannon_kind(cannon) == by_kind[i] ? ship_can_cannon(member, cannon) : -1;
            if (cost > best_cost) {
                best = cannon;
                best_cost = cost;
            }
        }
        if (best >= 0 && place(out, member, SHIP_CARD_CANNON, best)) {
            return 1;
        }
    }
    return place(out, member, SHIP_CARD_FOCUS, 0) || place(out, member, SHIP_CARD_GUARD, 0);
}

/* Whether nobody has done it: not in this run, nor by a member before this one this turn. */
static int is_new(int member, int kind, int id) {
    int i;
    for (i = 0; i < member && i < planned_count; i++) {
        if (planned[i].kind == kind && planned[i].id == id) {
            return 0;
        }
    }
    return skies_ship_watch_played(kind, id) == 0;
}

static int cover(Order *out, int member) {
    int maximum, id, kind, waiting = 0;
    ship_spirit(&maximum);
    for (id = SHIP_CANNONS - 1; id >= 0; id--) {
        if (ship_cannon_kind(id) >= 0 && is_new(member, SHIP_CARD_CANNON, id)) {
            if (ship_can_cannon(member, id) >= 0 && place(out, member, SHIP_CARD_CANNON, id)) {
                return 1;
            }
            waiting += id != SHIP_CANNON_SPECIAL; /* a C! round comes when it comes */
        }
    }
    for (id = 0; id < SHIP_CREW_COUNT; id++) {
        if (ship_crew_known(id) && is_new(member, SHIP_CARD_CREW, id)) {
            if (ship_can_crew(id) >= 0 && place(out, member, SHIP_CARD_CREW, id)) {
                return 1;
            }
            waiting += ship_crew_cost(id) <= maximum;
        }
    }
    for (id = 0; id < 0x24; id++) {
        if (ship_magic_known(member, id) && is_new(member, SHIP_CARD_MAGIC, id)) {
            if (ship_can_magic(member, id) >= 0 && place(out, member, SHIP_CARD_MAGIC, id)) {
                return 1;
            }
            waiting += ship_magic_cost(id) <= maximum;
        }
    }
    for (kind = SHIP_CARD_SHIP_ITEM; kind <= SHIP_CARD_ITEM; kind++) {
        int ids[80], count = ship_item_ids(kind, ids, 80), i;
        for (i = 0; i < count; i++) {
            if (is_new(member, kind, ids[i]) && place(out, member, kind, ids[i])) {
                return 1;
            }
        }
    }
    if (is_new(member, SHIP_CARD_GUARD, 0) && place(out, member, SHIP_CARD_GUARD, 0)) {
        return 1;
    }
    if (is_new(member, SHIP_CARD_FOCUS, 0) && place(out, member, SHIP_CARD_FOCUS, 0)) {
        return 1;
    }
    if (waiting != 0 && saving_turns < SAVING_LIMIT) {
        return -place(out, member, SHIP_CARD_FOCUS, 0); /* something new, but nothing yet */
    }
    return 0;
}

/* --- care: to win without cheats --- */

#define CARE_LOW 50       /* per cent of the ship's HP under which it repairs in any case */
#define CARE_WORTH 12     /* per cent of the ship's HP a repair must give back to be worth a round */
#define CARE_AGAIN 15     /* and must be missing for a second repair in one turn above CARE_TOP */
#define CARE_TOP 75       /* per cent of the ship's HP a turn is taken to cost at most, for the first repair */
#define CARE_TOP_AGAIN 90 /* and for the second: the ship battle on route 509 took 8,270 of 11,000 in its fourth turn */
#define CARE_SILENCED 8   /* and while the crew's magic fails, when small kits may be all there is */
#define CARE_HEAVY 40     /* per cent of the ship's HP one turn has taken, from which it is kept near full: route 545's
                             enemy (200,000 HP) takes 16,000 of 38,000 a turn on average and up to 23,400, which two
                             Sacres a turn make up for, and whoever waits for half has every member repairing */
#define CARE_KEEP 20      /* and per cent that must be missing for that, with half the worst turn still to come */
#define CARE_LONG 4       /* turns of our fire the enemy must be good for: a shorter battle is won by shooting (541) */
#define CARE_KITS 10      /* repair kits in the hold from which they go before spells and Focus: they cost no Spirit */
#define CARE_TOPPING 3    /* turns the last shot may wait for them, since the next ship battle can follow with the HP
                             this one ends with (531 straight after 530, begun with 6,360 of 38,000 and lost) */
#define CARE_SURE 95      /* per cent of a shot's expected damage it is sure to do (26,270 expected took 26,220 on route 530) */
#define CARE_FIRST_HIT 12 /* per cent of the ship's HP a round is taken to cost before one was seen */
#define CARE_SHIELD 25    /* per cent of the ship's HP a round must threaten for a shield */

/* Each frame of a ship battle: what each round has cost the ship. A repair in the round hides
 * part of the hit, so a turn counts its falls, frame by frame. */
static void care_watch(void) {
    int maximum, hp = ship_side_hp(0, &maximum), round = ship_round(), i;
    if (hp < 0) {
        return;
    }
    if (skies_ship_watch_fights() != seen_fight) {
        worst_turn = worst_round = turn_loss = silencer = topping_now = topping_turns = 0;
        round_seen = -1;
    }
    if (round_seen >= 0 && hp < round_hp) {
        turn_loss += round_hp - hp;
        i = ship_rounds() > 0 ? round_seen % ship_rounds() : 0;
        if (i < SHIP_MEMBERS && round_theirs[i] > 0) {
            int hit = (round_hp - hp) * 10 / round_theirs[i];
            worst_round = hit > worst_round ? hit : worst_round;
        }
    }
    worst_turn = turn_loss > worst_turn ? turn_loss : worst_turn;
    round_hp = hp;
    round_seen = round;
    silencer |= ship_silenced();
}

/* The hits a lost try taught count as seen, two a turn, from the turn they may come in. Route 547 was lost
 * twice in the first turn that brought them, about 20,000 of 36,000 HP in its first round and in its last. */
static void care_lessons(void) {
    int maximum, i, theirs = ship_side_hp(1, NULL);
    ship_side_hp(0, &maximum);
    for (i = 0; i < broadside_count; i++) {
        if (broadsides[i].route == skies_sense_route_word() && theirs <= enemy_first / 100 * broadsides[i].below) {
            int hit = maximum / 100 * broadsides[i].percent;
            worst_round = hit > worst_round ? hit : worst_round;
            worst_turn = hit * 2 > worst_turn ? hit * 2 : worst_turn;
        }
    }
}

/* Whether the turn should end with a kit: another turn like the worst after this one could sink the ship,
 * and with an enemy that has more than twice its HP, two could. A kit ordered once the ship is low comes
 * too late when the enemy acts first in the round: route 545 was lost so in turn 7, 33 kits in the hold. */
static int mend_due(void) {
    int maximum, hp = ship_side_hp(0, &maximum), theirs = ship_side_hp(1, NULL), turns = turns_begun - 1;
    if (!kits_plenty || turns <= 0 || worst_turn == 0 || theirs <= (enemy_first - theirs) / turns) {
        return 0;
    }
    hp = hp < maximum / 100 * CARE_LOW ? maximum : hp; /* it is repaired in any case */
    return hp - worst_turn < worst_turn * (theirs > maximum * 2 ? 2 : 1);
}

/* The turn's rounds, as the grid shows them, noted once a turn. */
static void care_turn(void) {
    int ids[30], count = ship_item_ids(SHIP_CARD_SHIP_ITEM, ids, 30), kits = 0, amount, i;
    turn_loss = topping_now = 0;
    for (i = 0; i < count; i++) {
        kits += ship_effect(SHIP_CARD_SHIP_ITEM, ids[i], &amount) == SHIP_EFFECT_REPAIR ? ship_item_held(ids[i]) : 0;
    }
    kits_plenty = kits >= CARE_KITS;
    care_lessons();
    mending = mend_due();
    skies_events_note("shipkits %d mending %d", kits, mending);
    for (i = 0; i < SHIP_MEMBERS; i++) {
        ShipRoundView view;
        round_theirs[i] = 0;
        if (ship_round_view(i, &view)) {
            round_theirs[i] = view.theirs_safe ? 0 : view.theirs;
            skies_events_note("shiprow %d %d %d %d %d", i, view.ours, view.theirs, view.ours_barred, view.theirs_barred);
        }
    }
}

/* What the crew could do this turn, for whoever reads a lost battle: each gun with its kind, cost and
 * damage in each round, and each crew command left with its effect, amount and cost. */
static void care_means(void) {
    int id, i, amount;
    for (id = 0; id < SHIP_CANNONS; id++) {
        int damage[SHIP_MEMBERS] = {0}, reach[SHIP_MEMBERS] = {0};
        for (i = 0; i < ship_rounds() && ship_cannon_kind(id) >= 0; i++) {
            damage[i] = ship_cannon_damage(0, id, i);
            reach[i] = ship_round_open(0, SHIP_CARD_CANNON, id, i);
        }
        if (ship_cannon_kind(id) >= 0) {
            skies_events_note("shipgun %d kind %d cost %d damage %d %d %d %d open %d%d%d%d", id, ship_cannon_kind(id),
                              ship_can_cannon(0, id), damage[0], damage[1], damage[2], damage[3], reach[0], reach[1],
                              reach[2], reach[3]);
        }
    }
    for (id = 0; id < SHIP_CREW_COUNT; id++) {
        if (ship_crew_known(id)) {
            int effect = ship_effect(SHIP_CARD_CREW, id, &amount);
            skies_events_note("shipcrew %d effect %d amount %d cost %d", id, effect, amount, ship_crew_cost(id));
        }
    }
}

/* What the round may cost, by the worst seen. */
static int threat(int round, int maximum) {
    return (worst_round != 0 ? worst_round : maximum * CARE_FIRST_HIT / 100) * round_theirs[round] / 10;
}

static int place_in(Order *out, int member, int kind, int id, int round) {
    if ((tried[member] & (1u << round)) != 0 || !ship_round_open(member, kind, kind == SHIP_CARD_CANNON ? id : -1, round)) {
        return 0;
    }
    out->kind = kind;
    out->id = id;
    out->round = round;
    out->last = -1;
    return 1;
}

/* The command in the open round that threatens the ship most. */
static int place_in_worst(Order *out, int member, int kind, int id, int maximum, int least) {
    int round, best = -1;
    for (round = 0; round < ship_rounds(); round++) {
        if (threat(round, maximum) >= least && (best < 0 || round_theirs[round] > round_theirs[best]) &&
            (tried[member] & (1u << round)) == 0 && ship_round_open(member, kind, -1, round)) {
            best = round;
        }
    }
    return best >= 0 && place_in(out, member, kind, id, best);
}

/* What the members before this one do of an effect this turn: the amounts added, or -1 for a
 * command that has none. 0 for nothing. */
static int planned_effect(int member, int effect) {
    int i, amount, total = 0;
    for (i = 0; i < member && i < planned_count; i++) {
        if (ship_effect(planned[i].kind, planned[i].id, &amount) == effect) {
            total = amount > 0 ? total + amount : -1;
        }
    }
    return total;
}

/* Whether the special cannon could fire in the round now: a C! round with the Spirit for it. */
static int special_round(int member, int round) {
    return ship_can_cannon(member, SHIP_CANNON_SPECIAL) >= 0 &&
           ship_round_open(member, SHIP_CARD_CANNON, SHIP_CANNON_SPECIAL, round) &&
           ship_cannon_damage(member, SHIP_CANNON_SPECIAL, round) > 0;
}

/* The most a gun still free could do in the round. A torpedo leaves as well in any other. */
static int round_worth(int member, int round) {
    int gun, most = 0;
    for (gun = 0; gun < SHIP_CANNONS; gun++) {
        if (ship_cannon_kind(gun) != SHIP_CANNON_TORPEDO && ship_can_cannon(member, gun) >= 0 &&
            ship_round_open(member, SHIP_CARD_CANNON, gun, round)) {
            int damage = ship_cannon_damage(member, gun, round);
            most = damage > most ? damage : most;
        }
    }
    return most;
}

/* A command that fires nothing, out of the guns' way: in the first round that is no C! round when it
 * is wanted `early`, else in the round the guns could use least. On route 545 repairs took the only C!
 * rounds and left the last member a round no gun reached in, turn after turn. */
static int place_aside(Order *out, int member, int kind, int id, int early) {
    int round, best = -1, best_worth = 0;
    for (round = 0; round < ship_rounds(); round++) {
        int worth;
        if ((tried[member] & (1u << round)) != 0 || !ship_round_open(member, kind, -1, round)) {
            continue;
        }
        worth = early ? special_round(member, round) : round_worth(member, round);
        if (best < 0 || worth < best_worth) {
            best = round;
            best_worth = worth;
        }
    }
    return best >= 0 && place_in(out, member, kind, id, best);
}

/* A repair for a hit still to come: between the first round the enemy can hit in and the turn's last, where
 * the guns could use the round least. In the first it is wasted whenever the party's card plays before the
 * enemy's (ship_card_score_clash), and in the last the enemy's mostly plays first. Route 547 was lost in turn 6
 * with a kit in both: 20,520 taken after the first at full HP, and the next hit before the second. */
static int place_between(Order *out, int member, int kind, int id) {
    int round, first = 0, best = -1, best_worth = 0;
    while (first < ship_rounds() && round_theirs[first] <= 0) {
        first++;
    }
    for (round = first + 1; round < ship_rounds() - 1; round++) {
        int worth;
        if ((tried[member] & (1u << round)) != 0 || !ship_round_open(member, kind, -1, round)) {
            continue;
        }
        worth = round_worth(member, round);
        if (best < 0 || worth < best_worth) {
            best = round;
            best_worth = worth;
        }
    }
    return best >= 0 && place_in(out, member, kind, id, best);
}

/* Whether a member before this one repairs in a round that is neither the turn's first nor its last. */
static int mends_between(int member) {
    int i, amount;
    for (i = 0; i < member && i < planned_count; i++) {
        if (planned[i].round > 0 && planned[i].round < ship_rounds() - 1 &&
            ship_effect(planned[i].kind, planned[i].id, &amount) == SHIP_EFFECT_REPAIR) {
            return 1;
        }
    }
    return 0;
}

/* How many commands of an effect the members before this one give this turn. */
static int planned_times(int member, int effect) {
    int i, amount, times = 0;
    for (i = 0; i < member && i < planned_count; i++) {
        times += ship_effect(planned[i].kind, planned[i].id, &amount) == effect;
    }
    return times;
}

#define ITEMS_ONLY 2 /* no spells, which the enemy could silence before they are cast */

/* The member's best command of an effect they can give now: the largest amount up to `wanted`,
 * and of those the cheapest in Spirit. An item costs none, but it is used up, so a spell of the
 * same worth that leaves half the Spirit goes first. `floor` is the least it must give.
 * Without `items` those stay in the hold; a silenced crew casts nothing. */
static int best_effect(Order *out, int member, int effect, int wanted, int floor, int items) {
    int magic = items != ITEMS_ONLY && !ship_silenced();
    int kind, i, best_amount = -1, best_cost = 0, spirit = ship_spirit(NULL);
    for (kind = items ? SHIP_CARD_SHIP_ITEM : SHIP_CARD_MAGIC; kind <= SHIP_CARD_CREW; kind++) {
        int ids[SHIP_CREW_COUNT + 0x24], count = 0;
        if (kind == SHIP_CARD_SHIP_ITEM) {
            count = ship_item_ids(kind, ids, SHIP_CREW_COUNT + 0x24);
        } else if (kind == SHIP_CARD_MAGIC || kind == SHIP_CARD_CREW) {
            for (i = 0; i < (kind == SHIP_CARD_MAGIC ? 0x24 : SHIP_CREW_COUNT); i++) {
                ids[count++] = i;
            }
        }
        for (i = 0; i < count; i++) {
            int amount, cost = kind == SHIP_CARD_MAGIC ? (magic ? ship_can_magic(member, ids[i]) : -1)
                               : kind == SHIP_CARD_CREW ? ship_can_crew(ids[i])
                                                        : kits_plenty ? 0 : spirit / 2;
            if (cost < 0 || ship_effect(kind, ids[i], &amount) != effect || amount < floor) {
                continue;
            }
            amount = amount > wanted ? wanted : amount;
            if (amount > best_amount || (amount == best_amount && cost < best_cost)) {
                best_amount = amount;
                best_cost = cost;
                out->kind = kind;
                out->id = ids[i];
            }
        }
    }
    return best_amount >= 0;
}

/* The gun and round that do the most damage for the Spirit there is, `reserve` of it kept. */
static int best_shot(Order *out, int member, int spirit, int reserve) {
    int gun, first, best = 0;
    for (gun = 0; gun < SHIP_CANNONS; gun++) {
        int cost = ship_can_cannon(member, gun), kind = ship_cannon_kind(gun);
        if (cost < 0 || (cost > 0 && spirit - cost < reserve && kind != SHIP_CANNON_KIND_SPECIAL)) {
            continue;
        }
        for (first = 0; first < ship_rounds(); first++) {
            int damage, last = -1, round;
            if ((tried[member] & (1u << first)) != 0 || !ship_round_open(member, SHIP_CARD_CANNON, gun, first)) {
                continue;
            }
            if (kind == SHIP_CANNON_TORPEDO) {
                /* it lands later: the best round of this turn it can reach, or the next turn's first */
                int reach = ship_last_round(gun, first);
                last = first + 1;
                damage = 0;
                for (round = first + 1; round <= reach && round < ship_rounds(); round++) {
                    int there = ship_cannon_damage(member, gun, round);
                    if (there > damage) {
                        damage = there;
                        last = round;
                    }
                }
            } else if (kind == SHIP_CANNON_SECONDARY) {
                int reach = ship_last_round(gun, first);
                last = first;
                damage = ship_cannon_damage(member, gun, first);
                for (round = first + 1; round <= reach && round < ship_rounds() && spirit - cost * (round - first + 1) >= reserve;
                     round++) {
                    int there = ship_cannon_damage(member, gun, round);
                    if (there == 0) {
                        break;
                    }
                    damage += there;
                    last = round;
                }
            } else {
                damage = ship_cannon_damage(member, gun, first);
            }
            if (damage > best && place_in(out, member, SHIP_CARD_CANNON, gun, first)) {
                best = damage;
                out->last = last;
            }
        }
    }
    return best;
}

/* A shot that sinks the enemy now, in the earliest round there is one. When the next hit could sink the
 * ship (not `safe`) only the turn's first round will do, and only the special cannon, which never misses:
 * whoever acts first in that round, it does no worse than a repair there. Route 530 was lost in turn 3 with
 * the enemy at 13,720 HP, 18,270 of the special cannon open in the first round, and a kit in its place. */
static int finishing(Order *out, int member, int safe) {
    int hp = ship_side_hp(1, NULL), gun, round;
    for (round = 0; round < (safe ? ship_rounds() : 1) && hp > 0; round++) {
        for (gun = 0; gun < SHIP_CANNONS; gun++) {
            int kind = ship_cannon_kind(gun);
            if ((kind == SHIP_CANNON_KIND_SPECIAL || (safe && kind == SHIP_CANNON_MAIN)) && ship_can_cannon(member, gun) >= 0 &&
                ship_cannon_damage(member, gun, round) / 100 * CARE_SURE >= hp && place_in(out, member, SHIP_CARD_CANNON, gun, round)) {
                return 1;
            }
        }
    }
    return 0;
}

/* Whether the enemy stands more turns than a race of guns would last, by what we did to it so far. */
static int long_battle(void) {
    int hp = ship_side_hp(1, NULL), turns = turns_begun - 1;
    return turns > 0 && hp > (enemy_first - hp) / turns * CARE_LONG;
}

static int care(Order *out, int member, int spirit) {
    int maximum, spirit_max, hp = ship_side_hp(0, &maximum), missing, danger, healed, reserve = 0, amount, i, full, top;
    int longer = long_battle(), heavy = longer && worst_turn >= maximum / 100 * CARE_HEAVY, silenced = ship_silenced();
    int least = maximum / 100 * (silenced ? CARE_SILENCED : heavy ? CARE_KEEP : CARE_WORTH);
    Order found = {0, 0, -1, -1};
    ship_spirit(&spirit_max);
    healed = planned_effect(member, SHIP_EFFECT_REPAIR);
    healed = healed < 0 ? 0 : healed;
    missing = maximum - hp - healed;
    /* Against a heavy hitter a member with only a small repair shoots, and leaves it to the others. */
    danger = worst_turn + worst_turn / 4;
    for (i = full = 0; i < ship_rounds(); i++) {
        full = threat(i, maximum) > full ? threat(i, maximum) : full;
    }
    danger = danger > full * 2 ? danger : full * 2; /* it fires in about two rounds of four */
    top = planned_times(member, SHIP_EFFECT_REPAIR) == 1 && missing >= maximum / 100 * CARE_AGAIN ? CARE_TOP_AGAIN : CARE_TOP;
    danger = danger > maximum / 100 * top ? maximum / 100 * top : danger;
    if (mending && member == ship_rounds() - 1 && (hp + healed > full || healed > 0) &&
        best_effect(&found, member, SHIP_EFFECT_REPAIR, maximum, 1, ITEMS_ONLY) &&
        (place_in(out, member, found.kind, found.id, ship_rounds() - 1) || place(out, member, found.kind, found.id))) {
        return 1;
    }
    /* The special cannon comes before all but saving the ship: two Sacres and Increm left it 3 Spirit short
     * in a C! round of route 545, and it does more than the other guns together. */
    if (finishing(&found, member, hp + healed > full)) {
        if (planned_count == 0) {
            topping_now = kits_plenty && hp > full * 2 && hp < maximum / 100 * CARE_TOP && topping_turns < CARE_TOPPING;
            topping_turns += topping_now;
        }
        if (!topping_now) {
            *out = found;
            return 1;
        }
        if ((missing >= least && best_effect(&found, member, SHIP_EFFECT_REPAIR, missing, least, ITEMS_ONLY) &&
             place(out, member, found.kind, found.id)) ||
            place_in_worst(out, member, SHIP_CARD_GUARD, 0, maximum, 1)) {
            return 1;
        }
    }
    for (i = 0; i < ship_rounds() && hp + healed > full; i++) {
        if (special_round(member, i) && place_in(out, member, SHIP_CARD_CANNON, SHIP_CANNON_SPECIAL, i)) {
            return 1;
        }
    }
    if ((hp + healed <= danger || hp + healed < maximum / 100 * CARE_LOW) &&
        ((silencer && planned_times(member, SHIP_EFFECT_REPAIR) == 0 &&
          best_effect(&found, member, SHIP_EFFECT_REPAIR, missing, least, ITEMS_ONLY)) ||
         best_effect(&found, member, SHIP_EFFECT_REPAIR, missing, least,
                     kits_plenty || !heavy || silenced || hp + healed < maximum / 100 * CARE_LOW)) &&
        (hp + healed <= full ? place(out, member, found.kind, found.id) /* one hit could sink it: at once, C! or not */
         : longer             ? place_aside(out, member, found.kind, found.id, hp + healed <= full * 2)
                              : place(out, member, found.kind, found.id))) {
        return 1;
    }
    if (planned_effect(member, SHIP_EFFECT_SHIELD) == 0 && best_effect(&found, member, SHIP_EFFECT_SHIELD, 0, 0, 1) &&
        place_in_worst(out, member, found.kind, found.id, maximum, maximum / 100 * CARE_SHIELD)) {
        return 1;
    }
    if (ship_boost_can_take() && planned_effect(member, SHIP_EFFECT_BOOST) == 0 &&
        best_effect(&found, member, SHIP_EFFECT_BOOST, 0, 0, 1) &&
        (found.kind == SHIP_CARD_SHIP_ITEM || (found.kind == SHIP_CARD_MAGIC ? ship_magic_cost(found.id) : ship_crew_cost(found.id)) <= spirit / 2) &&
        place_aside(out, member, found.kind, found.id, hp + healed > full)) { /* else the first round is a repair's */
        return 1;
    }
    /* A turn like the worst takes a full ship: whatever else is planned, one repair falls between its hits. */
    if (worst_turn >= maximum && !mends_between(member) &&
        best_effect(&found, member, SHIP_EFFECT_REPAIR, maximum, least, kits_plenty ? ITEMS_ONLY : 1) &&
        place_between(out, member, found.kind, found.id)) {
        return 1;
    }
    if (heavy && planned_times(member, SHIP_EFFECT_REPAIR) < 2 && missing + worst_turn / 2 >= maximum / 100 * CARE_KEEP &&
        best_effect(&found, member, SHIP_EFFECT_REPAIR, missing + worst_turn / 2, least, kits_plenty) &&
        ((missing < maximum / 100 * CARE_KEEP && place_between(out, member, found.kind, found.id)) ||
         place_aside(out, member, found.kind, found.id, 0))) {
        return 1;
    }
    if (spirit * 4 < spirit_max && planned_effect(member, SHIP_EFFECT_SPIRIT) == 0 &&
        best_effect(&found, member, SHIP_EFFECT_SPIRIT, spirit_max - spirit, spirit_max / 4, 1) &&
        place_aside(out, member, found.kind, found.id, 0)) {
        return 1;
    }
    if (!kits_plenty && (missing * 100 / maximum >= 100 - CARE_LOW - 15 ||
        (heavy && missing + worst_turn / 2 >= maximum / 100 * CARE_KEEP && planned_times(member, SHIP_EFFECT_REPAIR) < 2))) { /* a repair is due next turn: its Spirit stays */
        for (i = 0; i < 0x24; i++) {
            int who;
            for (who = 0; who < ship_rounds(); who++) {
                if (ship_magic_known(who, i) && ship_effect(SHIP_CARD_MAGIC, i, &amount) == SHIP_EFFECT_REPAIR &&
                    amount >= maximum / 100 * CARE_WORTH && ship_magic_cost(i) > reserve && ship_magic_cost(i) <= spirit_max / 2) {
                    reserve = ship_magic_cost(i);
                }
            }
        }
    }
    if (best_shot(out, member, spirit, reserve) > 0) {
        return 1;
    }
    /* Nothing left to fire: a kit does more than Focus when two turns like the worst could sink the ship.
     * Route 544 was lost with the hold full, at 56% and two members on Focus. */
    if ((hp + healed <= worst_turn * 2 || (kits_plenty && missing >= maximum / 100 * (100 - CARE_TOP))) &&
        best_effect(&found, member, SHIP_EFFECT_REPAIR, missing + worst_turn / 2, maximum / 100 * CARE_SILENCED, kits_plenty ? ITEMS_ONLY : 1) &&
        place_aside(out, member, found.kind, found.id, 1)) {
        return 1;
    }
    if (hp + healed <= danger && place_in_worst(out, member, SHIP_CARD_GUARD, 0, maximum, 1)) {
        return 1;
    }
    return place_aside(out, member, SHIP_CARD_FOCUS, 0, 0) || place_aside(out, member, SHIP_CARD_GUARD, 0, 0);
}

/* The member's order; 0 when no round is left that has not been tried. */
static int decide(int member, int spirit) {
    if (policy == POLICY_CARE) {
        unsigned int last = mending && member < ship_rounds() - 1 ? 1u << (ship_rounds() - 1) : 0, before = tried[member];
        int found;
        tried[member] |= last; /* the others leave it open while they have another */
        found = care(&order, member, spirit);
        tried[member] = before;
        return found || (last != 0 && care(&order, member, spirit));
    }
    if (policy == POLICY_COVER) {
        int found = cover(&order, member);
        if (found > 0) {
            saving_turns = 0;
        }
        if (found != 0) {
            return 1;
        }
    }
    return win(&order, member);
}

/* --- one press towards the order --- */

static int wheel_place(int kind) {
    static const int places[] = {SHIP_WHEEL_RUN,    SHIP_WHEEL_ITEMS, SHIP_WHEEL_ITEMS, SHIP_WHEEL_GUARD,
                                 SHIP_WHEEL_ATTACK, SHIP_WHEEL_MAGIC, SHIP_WHEEL_FOCUS, SHIP_WHEEL_CREW};
    return kind == SHIP_CARD_CANNON && order.id == SHIP_CANNON_SPECIAL ? SHIP_WHEEL_SPECIAL : places[kind];
}

static u16 refuse(const char *why, const ShipMenuView *view) {
    refusals++;
    skies_events_note("ship refused %d %d %d %s", view->member, order.kind, order.id, why);
    skies_log(SKIES_LOG_WARNING, MODULE, "member %d's order %d %d refused: %s; focusing", view->member, order.kind,
              order.id, why);
    if (!place(&order, view->member, SHIP_CARD_FOCUS, 0)) {
        going_back = 1;
    }
    planned[view->member] = order;
    return view->menu == SHIP_MENU_WHEEL ? 0 : PAD_BUTTON_B;
}

static u16 towards(int at, int cursor, u16 less, u16 more) {
    return at < cursor ? less : at > cursor ? more : PAD_BUTTON_A;
}

static u16 to_id(const ShipMenuView *view) {
    int i;
    for (i = 0; i < 6; i++) {
        if (view->ids[i] == order.id) {
            return towards(i, view->cursor, PAD_BUTTON_UP, PAD_BUTTON_DOWN);
        }
    }
    if (++pages_turned >= PAGES_LIMIT) {
        return refuse("not listed", view);
    }
    return view->cursor < 0 ? PAD_BUTTON_DOWN : PAD_BUTTON_RIGHT;
}

static u16 next_press(const ShipMenuView *view) {
    int tab;
    if (view->menu == SHIP_MENU_MESSAGE) {
        return PAD_BUTTON_A;
    }
    if (going_back) {
        return PAD_BUTTON_B;
    }
    if (view->menu == SHIP_MENU_WHEEL) {
        pages_turned = 0;
        return towards(wheel_place(order.kind), view->command, PAD_BUTTON_UP, PAD_BUTTON_DOWN);
    }
    if (view->command != wheel_place(order.kind)) {
        return PAD_BUTTON_B;
    }
    switch (view->menu) {
    case SHIP_MENU_CANNONS:
        return towards(order.id, view->cursor, PAD_BUTTON_UP, PAD_BUTTON_DOWN);
    case SHIP_MENU_MAGIC:
        if (view->tab != ship_magic_element(order.id)) {
            return ++pages_turned >= PAGES_LIMIT ? refuse("no such element", view) : PAD_BUTTON_RIGHT;
        }
        return to_id(view);
    case SHIP_MENU_ITEMS:
        tab = order.kind == SHIP_CARD_SHIP_ITEM ? 0 : 1;
        if (view->tab != tab) { /* the header row, over the list, changes it */
            return view->cursor >= 0 ? PAD_BUTTON_UP : ++pages_turned >= PAGES_LIMIT ? refuse("no such list", view) : PAD_BUTTON_RIGHT;
        }
        return to_id(view);
    case SHIP_MENU_CREW:
        return to_id(view);
    case SHIP_MENU_ROUND:
        return towards(order.round, view->round, PAD_BUTTON_LEFT, PAD_BUTTON_RIGHT);
    case SHIP_MENU_LAST_ROUND:
        return towards(order.last, view->last, PAD_BUTTON_LEFT, PAD_BUTTON_RIGHT);
    }
    return PAD_BUTTON_B;
}

/* A new battle or turn, or another member's go. Returns 0 to wait a frame, else 1. */
static int take_turn(const ShipMenuView *view, const char **why) {
    if (skies_ship_watch_fights() != seen_fight || ship_turn() != seen_turn) {
        int hp = ship_side_hp(1, NULL);
        if (skies_ship_watch_fights() != seen_fight) {
            saving_turns = 0;
            idle_turns = 0;
            enemy_hp = enemy_first = hp;
            turns_begun = 0;
        }
        idle_turns = hp < enemy_hp ? 0 : idle_turns + 1;
        enemy_hp = hp;
        turns_begun++;
        seen_fight = skies_ship_watch_fights();
        seen_turn = ship_turn();
        order_member = -1;
        planned_count = 0;
        redone = 0;
        saving_turns++;
        turn_presses = press.presses;
        memset(tried, 0, sizeof(tried));
        care_turn();
        care_means();
        if (idle_turns > HOPELESS_LIMIT) { /* a ship with no guns only Focuses, for ever */
            *why = "the enemy's ship lost no HP for 25 turns";
            return 0;
        }
    }
    if (view->menu == SHIP_MENU_MESSAGE && view->no_rounds) {
        order_member = -1; /* A sends the one before back to the wheel */
    }
    if (view->member == order_member || view->menu != SHIP_MENU_WHEEL || view->member < 0 || view->member >= SHIP_MEMBERS) {
        return 1;
    }
    going_back = 0;
    if (view->member < planned_count) { /* sent back: what it took left a later member no round */
        if (planned[view->member].round >= 0) {
            tried[view->member] |= 1u << planned[view->member].round;
        }
        planned_count = view->member;
        redone++;
        skies_events_note("ship redo %d", view->member);
        if (redone > REDO_LIMIT) {
            *why = "the ship battle's grid cannot be filled";
            return 0;
        }
    }
    order_member = view->member;
    if (view->member + 1 < SHIP_MEMBERS) {
        memset(&tried[view->member + 1], 0, sizeof(tried[0]) * (size_t)(SHIP_MEMBERS - view->member - 1));
    }
    if (!decide(view->member, view->spirit)) {
        going_back = view->member > 0;
        if (!going_back) {
            *why = "the first member has no round left to take in the ship battle";
            return 0;
        }
        order.round = -1;
    }
    planned[view->member] = order;
    planned_count = view->member + 1;
    return 1;
}

static u16 choose(unsigned int frame, const ShipMenuView *view, const char **why) {
    const int parts[] = {view->menu, view->state,  view->step, view->member, view->command, view->cursor,
                         view->tab,  view->page,   view->round, view->last,  view->spirit,  ship_turn()};
    unsigned int mark = skies_press_mark(parts, (int)(sizeof(parts) / sizeof(parts[0])));
    u16 button;
    if (view->ready) {
        menu_frame = frame;
    } else if (frame - menu_frame > LOST_LIMIT) {
        *why = "the ship battle's menu took no input for 900 frames";
        return 0;
    }
    switch (skies_press_step(&press, frame, mark, &button)) {
    case SKIES_PRESS_HELD:
        return button;
    case SKIES_PRESS_MISSED:
        skies_events_note("ship missed %d %d %d %04x", view->menu, view->state, view->step, press.button);
        skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: menu %d (state %d step %d cursor %d round %d) did not take button %04x",
                  frame, view->menu, view->state, view->step, view->cursor, view->round, press.button);
        if (press.in_a_row > SKIES_PRESS_MISS_LIMIT) {
            *why = "the ship battle's menu took no press";
        }
        return 0;
    case SKIES_PRESS_FREE:
        break;
    }
    if (!view->ready || !take_turn(view, why)) {
        return 0;
    }
    if (press.presses - turn_presses > TURN_PRESSES) {
        *why = "one turn of the ship battle took 800 presses";
        return 0;
    }
    return skies_press_begin(&press, frame, mark, next_press(view));
}

/* The ship battle's buttons for this frame; `why` is set when the run should fail. */
unsigned short skies_ship_driver_buttons(unsigned int frame, const char **why) {
    ShipMenuView view;
    unsigned int progress = skies_ship_watch_progress();
    care_watch();
    if (progress != quiet_mark || frame - last_frame > 60) { /* or a scene, or a new battle */
        quiet_mark = progress;
        quiet_frame = frame;
        quiet_logged = 0;
    }
    last_frame = frame;
    if (ship_menu_view(&view)) {
        quiet_frame = frame;
        return choose(frame, &view, why);
    }
    menu_frame = frame;
    press.pressing = 0;
    if (frame - quiet_frame > STALL_LIMIT) {
        *why = "nothing happened in the ship battle for 12000 frames";
        return 0;
    }
    if (frame - quiet_frame > QUIET_LIMIT) {
        if (!quiet_logged) {
            quiet_logged = 1;
            skies_events_note("ship quiet turn %d round %d", ship_turn(), ship_round());
            skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: turn %d round %d, nothing for %d frames; pressing A", frame,
                      ship_turn(), ship_round(), QUIET_LIMIT);
        }
        return frame % 20 < 3 ? PAD_BUTTON_A : 0;
    }
    return 0;
}
