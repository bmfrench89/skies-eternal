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
#define TURN_PRESSES 800    /* presses one turn's grid takes before the run fails; a long one is under 200 */

typedef enum { POLICY_NONE, POLICY_WIN, POLICY_COVER } Policy;
static const char *const policy_names[] = {"-", "win", "cover"};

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

/* The member's order; 0 when no round is left that has not been tried. */
static int decide(int member) {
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
        if (skies_ship_watch_fights() != seen_fight) {
            saving_turns = 0;
        }
        seen_fight = skies_ship_watch_fights();
        seen_turn = ship_turn();
        order_member = -1;
        planned_count = 0;
        redone = 0;
        saving_turns++;
        turn_presses = press.presses;
        memset(tried, 0, sizeof(tried));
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
    if (!decide(view->member)) {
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
