/*
 * ship_access: the ship battle's game-state interface (ship_access.h).
 *
 * Typed reads over a ship battle's command menu, its grid of rounds and its two ships, for
 * the regression bot (src/devtools/ship_driver.c, ship_watch.c), as battle_access.c is for
 * battles. None of them is a retail function, nothing in the game calls them, and none
 * writes to the game's state. Where one repeats a test that a menu handler makes, it says
 * which.
 *
 * The records are the ship battle's own, at their retail layouts:
 *   ship_battle_menu     the command menu's record (ship_menu.h)
 *   ship_command_window  from +0x14, a 5-byte entry a round: kind, member, value, extra, last
 *   ship_battle_table    the rounds' cards and the two ships (ship_table.h)
 *   shared_party_record  the party as the battle uses it, and its ship from +0x238 (below)
 *   ship_crew_entries    the ships' HP bars (crew_entry.h)
 */

#include "ship_access.h"
#include "ship_menu.h"
#include "ship_table.h"
#include "crew_entry.h"
#include "crew_record.h"
#include "guest.h"
#include "item_record.h"
#include "magic_record.h"
#include "ship_route.h"
#include "task.h"

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef signed int s32;
typedef unsigned int u32;

/* A ship's cannon, retail 0x22 bytes. */
typedef struct AccessCannon {
    char name[0x11];
    u8 pad_11;
    s16 id;              /* the part, from 0x190 */
    s8 kind;             /* SHIP_CANNON_*, negative with none fitted */
    s8 element;          /* the enemy's modifier that scales it (ship_deal_next_card's byte_09) */
    s16 attack;          /* ship_card_effect_accumulate_damage's power */
    u8 pad_18[2];
    s16 hit;             /* ship_roll_card_miss's rate; -1 never misses */
    u8 pad_1C[2];
    s8 reach;            /* the last round it can run to or land in, from its first */
    s8 cost[2];          /* the Spirit it costs: the two added */
    u8 pad_21;
} AccessCannon;

/* A ship's record: the party's at shared_party_record +0x238, the enemies' in
 * ship_side_records. */
typedef struct AccessShip {
    char name[0x11];
    s8 rank;
    u8 pad_12[2];
    s32 hull_max;
    s32 hull;
    s16 defense;
    u8 pad_1E[0x0A];
    s16 modifiers[6];    /* by element, in tenths */
    u8 pad_34[0x0C];
    s16 evade;           /* ship_roll_card_miss's defence */
    u8 pad_42[0x0E];
    s16 boost_turns;     /* a boost (ship_card_apply_spirit_cost) runs while positive */
    u8 pad_52[2];
    s16 weaken_turns;    /* and a weakening, which keeps a boost off */
    u8 pad_56[2];
    u32 crew_aboard;     /* a bit a crew member */
    u32 crew_used;       /* and those whose command this battle has had */
    AccessCannon cannons[SHIP_CANNONS];
} AccessShip;

typedef struct AccessItem {
    s16 id;
    s8 count;
    u8 pad_03;
} AccessItem;

typedef struct AccessMember {
    u8 pad_00[0x0E];
    s8 mp;
    u8 learned[5];       /* a bit a spell */
    u8 pad_14[8];
} AccessMember;

typedef struct AccessParty {
    s8 order[4];         /* the members, -1 after the last */
    u8 pad_04[2];
    s16 spirit_max;
    s16 spirit;
    u8 pad_0A[4];
    AccessItem items[80];
    AccessItem ship_items[30];
    AccessMember members[4];
    u8 pad_236[2];
    AccessShip ship;
} AccessParty;

_Static_assert(sizeof(AccessCannon) == 0x22, "a cannon is 0x22 retail bytes");
_Static_assert(__builtin_offsetof(AccessCannon, attack) == 0x16, "a cannon's attack is retail +0x16");
_Static_assert(__builtin_offsetof(AccessCannon, hit) == 0x1A, "its hit rate is retail +0x1A");
_Static_assert(__builtin_offsetof(AccessCannon, reach) == 0x1E, "its reach is retail +0x1E");
_Static_assert(__builtin_offsetof(AccessShip, modifiers) == 0x28, "the element modifiers are retail +0x28");
_Static_assert(__builtin_offsetof(AccessShip, evade) == 0x40, "the evasion is retail +0x40");
_Static_assert(__builtin_offsetof(AccessShip, boost_turns) == 0x50, "the boost's timer is retail +0x50");
_Static_assert(__builtin_offsetof(AccessShip, weaken_turns) == 0x54, "the weakening's timer is retail +0x54");
_Static_assert(__builtin_offsetof(AccessShip, crew_aboard) == 0x58, "the crew's mask is retail +0x58");
_Static_assert(__builtin_offsetof(AccessShip, cannons) == 0x60, "the cannons start at retail +0x60");
_Static_assert(__builtin_offsetof(AccessParty, items) == 0x0E, "the items start at retail +0x0E");
_Static_assert(__builtin_offsetof(AccessParty, ship_items) == 0x14E, "the ship items start at retail +0x14E");
_Static_assert(__builtin_offsetof(AccessParty, members) == 0x1C6, "the members start at retail +0x1C6");
_Static_assert(__builtin_offsetof(AccessParty, ship) == 0x238, "the ship is retail +0x238");

typedef struct AccessRouteWords {
    s32 number_00;
    s32 word_04;
} AccessRouteWords;

extern ShipBattleMenu ship_battle_menu;
extern ShipBattleTable *ship_battle_table;
extern CrewEntry ship_crew_entries[];
extern s32 ship_crew_entry_count;
extern s32 party_ship_id;
extern s32 enemy_ship_id;
extern s32 ship_turn_counter;
extern s32 ship_round_counter;
extern s8 ship_command_window[];
extern void *ship_party_menu_caller;
extern AccessRouteWords party_route;
extern ShipRouteRecord *ship_route_entry;
extern ShipRoute *ship_selected_route;
extern ItemRecord ship_item_records[];
extern char *ship_part_descriptions[];
extern char *ship_item_descriptions[];
extern char *item_descriptions[];
extern char *item_category4_help_texts[]; /* the spells' */
extern void *crew_help_texts[];
extern u8 game_progress[];       /* +0x328 the characters at the guns, a byte each */
extern u8 party_derived_stats[]; /* 0x78 bytes a character; +0x48 the bonus to a main gun's attack */
extern void (*card_effect_handlers[])(s8 *record, s32 index);

extern void ship_selector_table_destination(s8 *selector, s32 index);
extern void ship_card_effect_store_deficit(s8 *selector, s32 index);
extern void ship_record_add_selector_amount(s8 *selector, s32 index, s32 amount);
extern void ship_record_apply_extent_delta(void *unused, int index);
extern void ship_card_apply_spirit_cost(s8 *card);
extern void ship_card_effect_side_flag_02(s8 *card);

extern u8 *ship_party_record(void);
extern int ship_command_wheel_is_in_mode(void);
extern s32 ship_member4_second_kind_available(void);
extern s32 ship_command_row_available(s32 target, s32 row, s32 kind, s32 member, s32 count);
extern s32 ship_item_usable_index(s32 mode, AccessItem *items, s32 index);
extern s32 ship_value_meets_threshold(s32 value);
extern s32 ship_command_bound_selection(s32 slot, s32 start, s32 value, s32 adjustment, s32 budget);

static AccessParty *party(void) {
    return (AccessParty *)ship_party_record();
}

static int first_open_round(int member, int kind, int id) {
    int round;

    for (round = 0; round < ship_rounds(); round++) {
        if (ship_round_open(member, kind, id, round)) {
            return round;
        }
    }
    return -1;
}

int ship_battle_running(void) {
    return party_route.word_04 >= 500 && ship_battle_table != 0;
}

/* --- the menu --- */

/* The step of the page in hand (ship_battle_menu +1) that takes input, by the wheel's place:
 * the handlers ship_command_menu_item, _pick_slot_kind3, _special_move, _skill,
 * _pick_slot_kind6, _special_target and _option. */
static int page_menu(const ShipBattleMenu *record, int step) {
    switch (record->command) {
    case SHIP_WHEEL_ITEMS:
        return step == 2 ? SHIP_MENU_ITEMS : step == 5 ? SHIP_MENU_ROUND : step == 3 ? SHIP_MENU_MESSAGE : SHIP_MENU_NONE;
    case SHIP_WHEEL_MAGIC:
        return step == 2 ? SHIP_MENU_MAGIC : step == 5 ? SHIP_MENU_ROUND : step == 3 ? SHIP_MENU_MESSAGE : SHIP_MENU_NONE;
    case SHIP_WHEEL_CREW:
        return step == 2 ? SHIP_MENU_CREW : step == 5 ? SHIP_MENU_ROUND : step == 3 ? SHIP_MENU_MESSAGE : SHIP_MENU_NONE;
    case SHIP_WHEEL_ATTACK:
        switch (step) {
        case 2:
            return SHIP_MENU_CANNONS;
        case 3:
        case 4:
            return SHIP_MENU_MESSAGE;
        case 6:
        case 8:
        case 11:
        case 14:
            return SHIP_MENU_ROUND;
        case 9:
        case 12:
            return SHIP_MENU_LAST_ROUND;
        }
        return SHIP_MENU_NONE;
    case SHIP_WHEEL_GUARD:
    case SHIP_WHEEL_FOCUS:
        return step == 1 ? SHIP_MENU_ROUND : SHIP_MENU_NONE;
    case SHIP_WHEEL_SPECIAL:
        return step == 2 ? SHIP_MENU_ROUND : SHIP_MENU_NONE;
    }
    return SHIP_MENU_NONE;
}

/* A list entry as an id: the items' lists hold places in the party's list. */
static int entry_id(int menu, int tab, int entry) {
    if (entry < 0) {
        return -1;
    }
    switch (menu) {
    case SHIP_MENU_ITEMS:
        return tab == 0 ? (entry < 30 ? party()->ship_items[entry].id : -1)
                        : (entry < 80 ? party()->items[entry].id : -1);
    case SHIP_MENU_MAGIC:
        return entry < 0x24 ? entry : -1;
    case SHIP_MENU_CREW:
        return entry < SHIP_CREW_COUNT ? entry : -1;
    }
    return -1;
}

int ship_menu_view(ShipMenuView *view) {
    const ShipBattleMenu *record = &ship_battle_menu;
    int i;

    view->menu = SHIP_MENU_NONE;
    view->state = record->state;
    view->step = (s8)record->pad_01;
    view->ready = 0;
    view->member = record->member;
    view->command = record->command;
    view->cursor = record->page_07;
    view->tab = record->page_05;
    view->page = record->page_06;
    view->round = record->page_08;
    view->last = record->page_09;
    view->no_rounds = record->state == 11;
    view->spirit = record->points;
    for (i = 0; i < 6; i++) {
        view->ids[i] = -1;
    }
    if (!ship_battle_running() || ship_party_menu_caller == 0) {
        return 0;
    }
    switch (record->state) {
    case 6:
        view->menu = SHIP_MENU_WHEEL;
        view->ready = ship_command_wheel_is_in_mode() == 0;
        break;
    case 9:
        view->menu = page_menu(record, view->step);
        view->ready = view->menu != SHIP_MENU_NONE;
        break;
    case 11:
    case 13:
    case 15:
        view->menu = SHIP_MENU_MESSAGE;
        view->ready = 1;
        break;
    }
    if (view->menu == SHIP_MENU_CANNONS) {
        view->cursor = record->page_04;
    }
    for (i = 0; i < 6; i++) {
        view->ids[i] = entry_id(view->menu, view->tab, (s8)record->pad_10[i]);
    }
    return 1;
}

int ship_rounds(void) {
    int count;

    for (count = 0; count < SHIP_MEMBERS && party()->order[count] >= 0; count++) {
    }
    return count;
}

int ship_round_open(int member, int kind, int id, int round) {
    return ship_command_row_available(round, member, kind, id, ship_rounds()) != 0;
}

/* --- what a member can choose --- */

int ship_cannon_kind(int cannon) {
    return cannon >= 0 && cannon < SHIP_CANNONS && party()->ship.cannons[cannon].kind >= 0
               ? party()->ship.cannons[cannon].kind
               : -1;
}

/* The cost, when the member can fire it now: a gun that no command of this turn has, with a
 * round for it and the points for one round of it (ship_command_menu_special_move's
 * can_use). The special cannon's C! round is ship_command_row_available's own test. */
int ship_can_cannon(int member, int cannon) {
    int cost;

    if (ship_cannon_kind(cannon) < 0 || first_open_round(member, SHIP_CARD_CANNON, cannon) < 0) {
        return -1;
    }
    if (cannon == SHIP_CANNON_SPECIAL && !ship_value_meets_threshold(ship_battle_menu.points)) {
        return -1;
    }
    cost = party()->ship.cannons[cannon].cost[0] + party()->ship.cannons[cannon].cost[1];
    return ship_battle_menu.points >= cost ? cost : -1;
}

/* ship_command_entry_menu only buzzes for the special cannon before it is available (no C! round in the
 * turn); after that it asks for the round, or says why not. */
int ship_special_answers(void) {
    return ship_member4_second_kind_available() != 0;
}

/* As the menu moves a gun's last round: a secondary cannon's while ship_command_bound_selection
 * allows the next (its reach and the points), a torpedo's by its reach
 * (ship_command_selection_adjust_endpoint). Rounds of this turn and the next. */
int ship_last_round(int cannon, int first) {
    int limit = ship_rounds() * 2 - 1, last = first;

    switch (ship_cannon_kind(cannon)) {
    case SHIP_CANNON_SECONDARY:
        while (last < limit &&
               ship_command_bound_selection(cannon, first, last + 1, 0, ship_battle_menu.points) == last + 1) {
            last++;
        }
        return last;
    case SHIP_CANNON_TORPEDO:
        last = first + party()->ship.cannons[cannon].reach;
        return last < limit ? last : limit;
    }
    return first;
}

int ship_magic_element(int spell) {
    return magic_records[spell].element;
}

int ship_magic_cost(int spell) {
    return magic_records[spell].ship_sp;
}

/* Whether the ship carries item 0x1FD, which lets the spells of effects 0, 0x0C and 0x1A be
 * cast (ship_command_menu_skill's has_field_item and restricted_kind). */
static int carries_1fd(void) {
    int i;

    for (i = 0; i < 30; i++) {
        if (party()->ship_items[i].id == 0x1FD && party()->ship_items[i].count > 0) {
            return 1;
        }
    }
    return 0;
}

int ship_magic_known(int member, int spell) {
    const MagicRecord *record;

    if (member < 0 || member >= ship_rounds() || spell < 0 || spell >= 0x24 ||
        (party()->members[member].learned[spell / 8] & (1 << (spell % 8))) == 0) {
        return 0;
    }
    record = &magic_records[spell];
    if ((record->usable & 1) == 0) {
        return 0;
    }
    return (record->effect != 0 && record->effect != 0x0C && record->effect != 0x1A) || carries_1fd();
}

int ship_can_magic(int member, int spell) {
    if (!ship_magic_known(member, spell) || party()->members[member].mp < 1 ||
        first_open_round(member, SHIP_CARD_MAGIC, -1) < 0 || ship_battle_menu.points < ship_magic_cost(spell)) {
        return -1;
    }
    return ship_magic_cost(spell);
}

int ship_item_ids(int kind, int *ids, int maximum) {
    int mode = kind == SHIP_CARD_SHIP_ITEM ? 0 : 1, i, count = 0;
    AccessItem *items = mode == 0 ? party()->ship_items : party()->items;

    for (i = 0; i < (mode == 0 ? 30 : 80) && count < maximum; i++) {
        int id = ship_item_usable_index(mode, items, i);
        if (id >= 0) {
            ids[count++] = id;
        }
    }
    return count;
}

int ship_item_held(int id) {
    int i;

    for (i = 0; i < 30; i++) {
        if (party()->ship_items[i].id == id) {
            return party()->ship_items[i].count;
        }
    }
    return 0;
}

int ship_can_item(int kind, int id) {
    int ids[80], count = ship_item_ids(kind, ids, 80), i;

    for (i = 0; i < count; i++) {
        if (ids[i] == id) {
            return 1;
        }
    }
    return 0;
}

int ship_crew_known(int id) {
    return id >= 0 && id < SHIP_CREW_COUNT && (party()->ship.crew_aboard & (1u << id)) != 0 &&
           (party()->ship.crew_used & (1u << id)) == 0 && crew_records[id].ship_effect >= 0;
}

int ship_crew_cost(int id) {
    return crew_records[id].ship_sp;
}

/* As ship_option_can_choose: aboard, not used this battle nor on the grid already, and
 * affordable. */
int ship_can_crew(int id) {
    int round;

    if (!ship_crew_known(id) || ship_battle_menu.points < ship_crew_cost(id)) {
        return -1;
    }
    for (round = 0; round < ship_rounds(); round++) {
        const s8 *entry = &ship_command_window[0x14 + round * 5];
        if (entry[0] == SHIP_CARD_CREW && entry[2] == id) {
            return -1;
        }
    }
    return ship_crew_cost(id);
}

/* --- what the menus show of them --- */

const char *ship_command_name(int kind, int id) {
    switch (kind) {
    case SHIP_CARD_CANNON:
        return ship_cannon_kind(id) >= 0 ? party()->ship.cannons[id].name : 0;
    case SHIP_CARD_MAGIC:
        return id >= 0 && id < 0x24 ? magic_records[id].name : 0;
    case SHIP_CARD_SHIP_ITEM:
        return id >= 0x1E0 && id < 0x1FE ? ship_item_records[id - 0x1E0].name : 0;
    case SHIP_CARD_ITEM:
        return id >= 0xF0 && id < 0x140 ? item_records[id - 0xF0].name : 0;
    case SHIP_CARD_CREW:
        return id >= 0 && id < SHIP_CREW_COUNT ? crew_records[id].name : 0;
    }
    return 0;
}

/* As the menus' own help (X): ship_party_member_show_name, show_skill_name and the items' and the
 * crew's in ship_command_menu_item and ship_command_menu_option. */
const char *ship_command_help(int kind, int id) {
    if (ship_command_name(kind, id) == 0) {
        return 0;
    }
    switch (kind) {
    case SHIP_CARD_CANNON:
        return party()->ship.cannons[id].id >= 0x190 ? ship_part_descriptions[party()->ship.cannons[id].id - 0x190] : 0;
    case SHIP_CARD_MAGIC:
        return item_category4_help_texts[id];
    case SHIP_CARD_SHIP_ITEM:
        return ship_item_descriptions[id - 0x1E0];
    case SHIP_CARD_ITEM:
        return item_descriptions[id - 0xF0];
    case SHIP_CARD_CREW:
        return crew_help_texts[id];
    }
    return 0;
}

int ship_cannon_cost(int cannon) {
    return ship_cannon_kind(cannon) < 0 ? -1 : party()->ship.cannons[cannon].cost[0] + party()->ship.cannons[cannon].cost[1];
}

/* As ship_item_menu_build_rows counts them: the window's entries hold places in the party's list. */
int ship_item_left(int kind, int id) {
    const AccessItem *items = kind == SHIP_CARD_SHIP_ITEM ? party()->ship_items : party()->items;
    int i, round;

    for (i = 0; i < (kind == SHIP_CARD_SHIP_ITEM ? 30 : 80); i++) {
        if (items[i].id == id) {
            int left = items[i].count;
            for (round = 0; round < ship_rounds(); round++) {
                const s8 *entry = &ship_command_window[0x14 + round * 5];
                left -= entry[0] == kind && entry[2] == i;
            }
            return left;
        }
    }
    return 0;
}

/* --- the two ships --- */

static AccessShip *side_ship(int side) {
    if (ship_battle_table == 0) {
        return 0;
    }
    return (AccessShip *)HOST(side == 0 ? ship_battle_table->party_ship : ship_battle_table->enemy_ship);
}

int ship_side_id(int side) {
    return side == 0 ? party_ship_id : enemy_ship_id;
}

int ship_side_hp(int side, int *maximum) {
    int i;

    for (i = 0; i < ship_crew_entry_count && i < 8; i++) {
        const CrewEntry *entry = &ship_crew_entries[i];
        const CrewShipActor *actor = entry->task_00 != 0 ? ((SkiesTask *)entry->task_00)->slots[0] : 0;
        if (actor != 0 && actor->id_17A == ship_side_id(side)) {
            if (maximum != 0) {
                *maximum = entry->maximum_0C;
            }
            return entry->value_08;
        }
    }
    if (maximum != 0) {
        *maximum = 0;
    }
    return -1;
}

const char *ship_side_name(int side) {
    const AccessShip *ship = side_ship(side);

    return ship != 0 ? ship->name : "";
}

int ship_spirit(int *maximum) {
    if (maximum != 0) {
        *maximum = party()->spirit_max;
    }
    return party()->spirit;
}

int ship_turn(void) {
    return ship_turn_counter;
}

int ship_round(void) {
    return ship_round_counter;
}

int ship_card_view(int side, int round, ShipCardView *view) {
    const ShipTableCard *card;

    if (ship_battle_table == 0 || round < 0 || round >= SHIP_MEMBERS || round >= ship_battle_table->count_28) {
        return 0;
    }
    card = &ship_battle_table->rows[round].sides[side != 0];
    if (card->kind_00 < 0) {
        return 0;
    }
    view->kind = card->kind_00;
    view->who = side == 0 ? card->slot_02 : 0;
    view->unit = card->index_06;
    view->id = card->kind_00 == SHIP_CARD_CANNON ? card->index_06 : card->value_0C;
    view->last = card->target_08;
    return 1;
}

/* --- what the turn has in store, and what a command is worth --- */

/* The turn's records start at the one in hand while the menu is up: the deal copies them from
 * there into the table's rows (ship_side_entries_to_table). */
static const ShipRouteRecord *round_record(int round) {
    int first;

    if (ship_selected_route == 0 || ship_route_entry == 0 || round < 0 || round >= ship_rounds()) {
        return 0;
    }
    first = (int)(ship_route_entry - ship_selected_route->records);
    return first >= 0 && first + round < ship_selected_route->count ? ship_route_entry + round : 0;
}

int ship_round_view(int round, ShipRoundView *view) {
    const ShipRouteRecord *record = round_record(round);
    const AccessShip *enemy = side_ship(1);
    int i;

    if (record == 0) {
        return 0;
    }
    view->ours = record->value_30;
    view->theirs = record->value_28;
    view->ours_barred = (s32)record->value_34 & (s32)record->value_38 & 3;
    view->theirs_barred = (s32)record->value_3C & (s32)record->value_40 & 3;
    view->theirs_safe = enemy != 0;
    for (i = 0; enemy != 0 && i < SHIP_CANNONS; i++) {
        int kind = enemy->cannons[i].kind;
        if (kind == SHIP_CANNON_TORPEDO || kind == SHIP_CANNON_KIND_SPECIAL ||
            (kind == SHIP_CANNON_MAIN && (view->theirs_barred & 2) == 0) ||
            (kind == SHIP_CANNON_SECONDARY && (view->theirs_barred & 1) == 0)) {
            view->theirs_safe = 0;
        }
    }
    return 1;
}

/* ship_card_effect_accumulate_damage and ship_card_damage_roll for the party's cannon, and the
 * miss that ship_roll_card_miss rolls. */
int ship_cannon_damage(int member, int cannon, int round) {
    const ShipRouteRecord *record = round_record(round);
    const AccessShip *enemy = side_ship(1);
    const AccessCannon *gun;
    int kind = ship_cannon_kind(cannon), power, damage, miss, bar;

    if (record == 0 || enemy == 0 || kind < 0 || member < 0 || member >= ship_rounds()) {
        return 0;
    }
    bar = kind == SHIP_CANNON_MAIN ? 2 : kind == SHIP_CANNON_SECONDARY ? 1 : 0;
    if ((s32)record->value_34 & (s32)record->value_38 & bar) {
        return 0;
    }
    gun = &party()->ship.cannons[cannon];
    power = gun->attack;
    if (kind == SHIP_CANNON_MAIN || kind == SHIP_CANNON_KIND_SPECIAL) {
        power += *(s16 *)(party_derived_stats + game_progress[0x328 + member] * 0x78 + 0x48);
    }
    damage = power * 2 - enemy->defense;
    if (damage <= 0) {
        return 0;
    }
    damage *= record->value_30; /* tenths, and the roll's ten HP a point */
    if (gun->element >= 0 && gun->element < 6) {
        damage = damage * enemy->modifiers[gun->element] / 10;
    }
    if (((s32)record->value_34 | (s32)record->value_38) & bar) {
        damage /= 2; /* it reaches only if the party acts first, or only if it does not */
    }
    if (kind == SHIP_CANNON_KIND_SPECIAL || gun->hit == -1) {
        return damage;
    }
    miss = record->value_2C * ((100 - gun->hit + enemy->evade) / 2) / 10;
    miss = miss < 0 ? 0 : miss > 100 ? 100 : miss;
    return damage / 100 * (100 - miss);
}

int ship_effect(int kind, int id, int *amount) {
    void (*handler)(s8 *record, s32 index);
    int code, power;

    *amount = 0;
    switch (kind) {
    case SHIP_CARD_MAGIC:
        code = magic_records[id].ship_effect;
        power = magic_records[id].ship_power;
        break;
    case SHIP_CARD_SHIP_ITEM:
        code = ship_item_records[id - 0x1E0].effect;
        power = ship_item_records[id - 0x1E0].power;
        break;
    case SHIP_CARD_CREW:
        code = crew_records[id].ship_effect;
        power = crew_records[id].power;
        break;
    default:
        return SHIP_EFFECT_OTHER;
    }
    if (code < 0x64 || code >= 0x76) {
        return SHIP_EFFECT_OTHER;
    }
    handler = card_effect_handlers[code - 0x64];
    if (handler == ship_selector_table_destination) {
        *amount = power * 10;
        return SHIP_EFFECT_REPAIR;
    }
    if (handler == ship_card_effect_store_deficit) {
        *amount = party()->ship.hull_max;
        return SHIP_EFFECT_REPAIR;
    }
    if ((void *)handler == (void *)ship_record_add_selector_amount) {
        *amount = power;
        return SHIP_EFFECT_SPIRIT;
    }
    if ((void *)handler == (void *)ship_record_apply_extent_delta) {
        *amount = party()->spirit_max;
        return SHIP_EFFECT_SPIRIT;
    }
    if (handler == ship_card_apply_spirit_cost) {
        return SHIP_EFFECT_BOOST;
    }
    if (handler == ship_card_effect_side_flag_02) {
        return SHIP_EFFECT_SHIELD;
    }
    return SHIP_EFFECT_OTHER;
}

/*
 * ship_silenced: whether the party's magic fails, as after the enemy's Sylenis (ship effect 0x74).
 *
 * Game: none; the test ship_party_play_card makes of a spell's card. The menu still offers the spells.
 * In: none.
 * Out: 1 while status bit 3 is set on the party's side.
 * Side effects: none.
 * Confirmed: read from code; a bot's battle 541 cast four spells into it for nothing (2026-12-26).
 */
int ship_silenced(void) {
    return ship_battle_table != 0 && (ship_battle_table->party_status & 8) != 0;
}

int ship_boost_can_take(void) {
    return party()->ship.boost_turns <= 0 && party()->ship.weaken_turns <= 0;
}
