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
 *   mend     Attack, but one member a round raises a fallen one with an item, and another heals
 *            once somebody is below half or the party misses a lot: a plain party that looks
 *            after itself, to weigh a fight with (it uses no spell and no S-move). Who attacks
 *            reads the chips: the enemy and the stone that go together worst for the enemy
 *   queue    the route's `order` lines, each member's in turn, then Guard
 *
 * An order the menu refuses (greyed, or not listed) is logged ("refused") and becomes
 * Attack. It reads the game and presses buttons; it writes nothing and draws nothing from
 * the game's random stream, and has no generator of its own, so a run repeats exactly.
 */

#include "../game/include/battle_access.h"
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
#define MEND_MISSING 3000    /* the HP the party lacks before `mend` heals, as fight_model.lua's heal2 */
#define EFFECT_RAISE_HALF 0x1B /* effect codes of the item records: Risan Crystal's, */
#define EFFECT_RAISE 0x1C    /* Riselem Crystal's */
#define EFFECT_HEAL 0x1F     /* and the other healing crystals' */
#define TARGET_ONE 1         /* target codes of the same: one ally */
#define TARGET_ALL 2         /* and all of them */
#define ITEM_FIRST 0xF0
#define MOVE_COUNT 0x40      /* the spells (0 to 0x23), the S-moves, the combos (0x3C, 0x3D: never known) and a mod's two */
#define PAGES_LIMIT 16

typedef enum { POLICY_NONE, POLICY_WIN, POLICY_COVER, POLICY_ENDURE, POLICY_MEND, POLICY_QUEUE } Policy;
static const char *const policy_names[] = {"-", "win", "cover", "endure", "mend", "queue"};

typedef struct {
    int kind;   /* BATTLE_COMMAND_* */
    int id;     /* a spell, S-move, special or item, -1 for none */
    int target; /* a slot, -1 whoever the cursor rests on */
    int color;  /* the stone to have in the weapon first, -1 whichever is there */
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
static int planned_count;
static int pages_turned;

static SkiesPress press;
static unsigned int refusals;

static unsigned int menu_frame;          /* the last frame a menu took input */
static unsigned int quiet_mark, quiet_frame, last_frame;
static int quiet_logged;

static int endure_unseen, endure_since, endure_attack;
static int saving_rounds;                /* rounds in a row that ordered nothing new */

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
        {"smove", BATTLE_COMMAND_SMOVE, 0x3E, 0x3F}, /* a mod's (docs/new-moves.md) */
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
            next->color = -1;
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

/* These kill outright and can end the battle at once: the last three
 * silver spells and Drachma's Hand of Fate (0x2D by the banner of a run). Eternum (19) does
 * too, in the first `moves` run. */
static int kills(int id) {
    return id == 19 || (id >= 33 && id <= 35) || id == 0x2D;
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
    made.color = -1;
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

/* The item in the bag with this effect and target and the most power, -1 for none. */
static int item_that(int effect, int target) {
    int items[80], count = battle_item_ids(items, 80), i, best = -1, most = -1;
    for (i = 0; i < count; i++) {
        int power, whom;
        if (battle_item_effect(items[i], &power, &whom) == effect && whom == target && power > most) {
            most = power;
            best = items[i];
        }
    }
    return best;
}

/* Attack the enemy that takes one of the party's stones worst, with that stone in the weapon. */
static Order attack_weakest(int member) {
    Order made = make(BATTLE_COMMAND_ATTACK, -1);
    int slot, i, best = -1, now = battle_weapon_color(member);
    for (slot = BATTLE_PARTY_SLOTS; slot < BATTLE_SLOTS; slot++) {
        for (i = 0; battle_slot_present(slot) && i < 6; i++) {
            int color = (now + i) % 6; /* the one in the weapon first: a tie changes nothing */
            if ((color == now || (battle_stones_owned() & (1 << color)) != 0) && battle_slot_rating(slot, color) > best) {
                best = battle_slot_rating(slot, color);
                made.target = slot;
                made.color = color;
            }
        }
    }
    return made;
}

static Order mend(const BattleMenuView *ring) {
    static int raised, healed; /* this round */
    Order made;
    int slot, fallen = -1, weakest = -1, missing = 0, low = 0, share, least = 101, item;
    if (planned_count == 0) {
        raised = healed = 0;
    }
    if ((ring->available & (1 << BATTLE_COMMAND_ITEM)) == 0) {
        return attack_weakest(ring->member);
    }
    for (slot = 0; slot < BATTLE_PARTY_SLOTS; slot++) {
        int maximum, hp = battle_slot_hp(slot, &maximum);
        if (maximum <= 0) { /* nobody: one who has fallen keeps their maximum */
            continue;
        }
        if (hp <= 0) {
            fallen = fallen < 0 ? slot : fallen;
            continue;
        }
        share = hp * 100 / maximum;
        missing += maximum - hp;
        low |= share < 50;
        if (share < least) {
            least = share;
            weakest = slot;
        }
    }
    if (fallen >= 0 && !raised) {
        item = item_that(EFFECT_RAISE, TARGET_ONE);
        item = item < 0 ? item_that(EFFECT_RAISE_HALF, TARGET_ONE) : item;
        if (item >= 0) {
            raised = 1;
            made = make(BATTLE_COMMAND_ITEM, item);
            made.target = fallen;
            return made;
        }
    }
    if ((low || missing > MEND_MISSING) && !healed) {
        int whom = -1;
        item = item_that(EFFECT_HEAL, TARGET_ALL);
        if (item < 0) {
            item = item_that(EFFECT_HEAL, TARGET_ONE);
            whom = weakest;
        }
        if (item >= 0) {
            healed = 1;
            made = make(BATTLE_COMMAND_ITEM, item);
            made.target = whom;
            return made;
        }
    }
    return attack_weakest(ring->member);
}

static Order decide(const BattleMenuView *ring) {
    switch (policy) {
    case POLICY_COVER:
        return cover(ring);
    case POLICY_ENDURE:
        return endure();
    case POLICY_MEND:
        return mend(ring);
    case POLICY_QUEUE:
        if (queued_next[ring->member] < queued_count[ring->member]) {
            return queued[ring->member][queued_next[ring->member]++];
        }
        return make(BATTLE_COMMAND_GUARD, -1);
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
        if (order.color >= 0 && order.color != battle_weapon_color(view->member)) {
            return PAD_BUTTON_Y; /* the next stone */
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
                         battle_weapon_color(view->member)};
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
        }
        seen_fight = skies_battle_watch_fights();
        seen_round = battle_round_number();
        order_member = -1;
        planned_count = 0;
    }
    if (order_member != view.member) {
        if (view.menu != BATTLE_MENU_RING) {
            return 0;
        }
        order_member = view.member;
        order = decide(&view);
        if (planned_count < BATTLE_PARTY_SLOTS) {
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
