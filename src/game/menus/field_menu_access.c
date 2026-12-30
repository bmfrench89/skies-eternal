/*
 * field_menu_access: the field menu's view for the regression bot (field_menu_access.h), as
 * card_access.c is the save menu's. Not a retail function; it reads the menu's records
 * (menu_page.h), its state words (menu_payload.h) and the party, and writes nothing of the
 * game's.
 */

#include "field_menu_access.h"
#include "game_progress.h"
#include "growth_tables.h"
#include "item_record.h"
#include "magic_record.h"
#include "menu_page.h"
#include "menu_payload.h"
#include "task.h"

#define OPENER_CLOSED 1        /* field_menu_opener_task's states: waiting for the menu button, */
#define OPENER_OPEN 5          /* and the menu up and taking input */
#define SCREEN_INPUT 3         /* a screen's state while it takes input */
#define PAGE_TURNING 6         /* a record's mode while the screen changes member */
#define SMOVES_LIST 2          /* the S-move screen's modes that take input: the list, */
#define SMOVES_ASKS 5          /* and "feed them?" */
#define SPELLS 36
#define MOVES 60               /* the spells and the S-moves after them */
#define SMOVE_ATTACK 1         /* a magic record's kind */
#define ROUND_SPIRIT 12        /* what a party of four gathers in a round, about */
#define DRACHMA 3              /* leaves the story for good */
#define STAYING 3              /* the characters under it (Vyse, Aika, Fina) are there to the end */
#define ITEM_IDS 0xF0
#define ITEM_COUNT 80
#define ROWS_A_PAGE 6
#define USABLE_IN_MENU 4       /* a spell's or item's `usable` bit */
#define EFFECT_HP 31           /* `power` HP */
#define EFFECT_HP_FULL 32
#define EFFECT_MP 48           /* `power` MP */
#define EFFECT_HP_MP 50        /* HP and MP: the item codes party_member_record knows */
#define EFFECT_HP_MP_FULL 51
#define TARGET_ALL 2
#define SHIP_ITEM_IDS 0x1E0
#define SHIP_ITEM_COUNT 30
#define EFFECT_REPAIR 0x64     /* a ship item's: ten times `power` HP, */
#define EFFECT_REPAIR_FULL 0x65 /* and all of it (ship_item_apply_effect) */
#define SHIP_TARGET 4          /* the target screen's row for the ship */
#define SHIP_CANNON 5          /* item_category */
#define SHIP_ACCESSORY 6
#define CANNON_PLACES 4        /* the fifth is the ship's own gun, which stays */
#define ACCESSORY_PLACES 3
#define DEATHLESS 0x4000        /* gear_worth: above any accessory's defenses */
#define USABLE_FREE 2          /* equipment_check_usable: this member's to wear, and a copy to spare */
#define BONUS_ATTACK 0x10      /* inventory_item_value_by_kind's keys */
#define BONUS_DEFENSE 0x11
#define BONUS_MAGIC_DEFENSE 0x12
#define FAVOURED 0x7FFF         /* and the accessory asked for above them all */
#define BONUS_FALLING 0x31     /* to the resistance against instant death, 10 for plain: less protects */
#define FALL_SAFE (-5)         /* and what it takes off from here on makes the roll hopeless */

extern void *field_menu_opener;
extern int field_menu_screen;
extern int field_menu_allowed;
extern int screen_fading;
extern int player_control_locked;
extern unsigned int event_flag_bits[];
extern int camera_kind_current(void);
extern unsigned char menu_page_records[];
extern int equipment_check_usable(int member, int id);
extern short inventory_item_value_by_kind(int item_id, int kind);
extern GrowthTables *growth_tables;
extern unsigned char party_derived_stats[]; /* 0x78 bytes a character: +0x4A Will, +0x52 Attack */
extern int moonberry_owned_count(void);
extern ItemRecord ship_item_records[]; /* from id 0x1E0 */
extern int item_category(int id);
extern int field_menu_ship_max_hp(void);
extern int field_menu_ship_target_available(void);

/* What inventory_query_run fills in for a member's S-moves (moonberry_screen.c). */
typedef struct SmoveQuery {
    unsigned char pad_00[0x0B];
    signed char cost_0B;       /* the Moonberries the next one still takes, 99 for none */
    int next_0C;               /* its row */
    unsigned char rows_10[6 * 0x14];
} SmoveQuery;

_Static_assert(sizeof(SmoveQuery) == 0x88, "a query's answer is 0x88 bytes");

extern void inventory_query_run(SmoveQuery *query, int member, int category, int selected, int mode);

int field_menu_view(FieldMenuView *view) {
    const MenuPageRecord *pages = (const MenuPageRecord *)(const void *)menu_page_records;
    const SkiesTask *opener = field_menu_opener;
    int screen = field_menu_screen;

    if (opener == 0) {
        return 0;
    }
    view->open = opener->state > OPENER_CLOSED && opener->state != 0xFE && opener->state != 0xFF;
    view->screen = screen;
    view->ready = opener->state == OPENER_OPEN && screen_fading != 1 && screen >= FIELD_MENU_PARTY &&
                  *(const int *)(const void *)(menu_screen_table.state_2F4 + 4 * screen) == SCREEN_INPUT &&
                  !((screen == FIELD_MENU_MEMBER || screen == FIELD_MENU_MAGIC || screen == FIELD_MENU_GEAR ||
                     screen == FIELD_MENU_GEAR_LIST) &&
                    pages[screen].mode == PAGE_TURNING) &&
                  !(screen == FIELD_MENU_SMOVES && pages[screen].mode != SMOVES_LIST && pages[screen].mode != SMOVES_ASKS);
    view->member = pages[FIELD_MENU_PARTY].lists[0].selected;
    view->kind = pages[FIELD_MENU_MEMBER].lists[0].selected;
    view->element = pages[FIELD_MENU_MAGIC].lists[1].selected;
    view->spell_row = pages[FIELD_MENU_MAGIC].lists[0].selected;
    view->item_tab = pages[FIELD_MENU_ITEMS].lists[1].selected;
    view->item_page = pages[FIELD_MENU_ITEMS].lists[4].selected;
    view->item_row = pages[FIELD_MENU_ITEMS].lists[0].selected;
    view->in_rows = pages[FIELD_MENU_ITEMS].mode == 1;
    view->target = pages[FIELD_MENU_TARGET].lists[0].selected;
    view->gear = pages[FIELD_MENU_GEAR].lists[0].selected;
    view->gear_page = pages[FIELD_MENU_GEAR_LIST].lists[4].selected;
    view->gear_row = pages[FIELD_MENU_GEAR_LIST].lists[0].selected;
    view->in_element = pages[FIELD_MENU_GEAR_LIST].mode == 0;
    view->smove_row = pages[FIELD_MENU_SMOVES].lists[0].selected;
    view->feeding = pages[FIELD_MENU_SMOVES].mode == SMOVES_ASKS;
    view->feed_no = view->feeding && pages[FIELD_MENU_SMOVES].lists[1].selected != 0;
    view->ship_tab = pages[FIELD_MENU_SHIP].lists[2].selected;
    view->ship_place = pages[FIELD_MENU_SHIP].lists[0].selected;
    view->part_page = pages[FIELD_MENU_PARTS].lists[4].selected;
    view->part_row = pages[FIELD_MENU_PARTS].lists[0].selected;
    return 1;
}

int field_menu_can_open(void) {
    const SkiesTask *opener = field_menu_opener;
    /* The opener's own tests; flag 0x43F is up for a while after a scene or a battle. */
    return opener != 0 && opener->state == OPENER_CLOSED && player_control_locked != 1 &&
           !(event_flag_bits[0x84 / 4] & 0x80000000u) &&
           (signed char)camera_kind_current() != 0x0C && screen_fading != 1 && field_menu_allowed == 1;
}

/* The member in a party slot, or 0. */
static const CharacterRecord *member_in(int slot) {
    int character = game_progress.party[slot];
    return character >= 0 && character < 6 ? &game_progress.characters[character] : 0;
}

int field_menu_lowest_hp(void) {
    int slot, lowest = 100;
    for (slot = 0; slot < 4; slot++) {
        const CharacterRecord *member = member_in(slot);
        if (member != 0 && member->max_hp > 0 && member->hp * 100 / member->max_hp < lowest) {
            lowest = member->hp * 100 / member->max_hp;
        }
    }
    return lowest;
}

int field_menu_party_digest(void) {
    unsigned int digest = 0;
    int i;
    for (i = 0; i < 4; i++) {
        const CharacterRecord *member = member_in(i);
        if (member != 0) {
            digest = digest * 31 + (unsigned int)member->hp;
            digest = digest * 31 + (unsigned int)member->mp;
        }
    }
    for (i = 0; i < ITEM_COUNT; i++) {
        digest = digest * 31 + (unsigned int)(game_progress.cells_714[i].id * 128 + game_progress.cells_714[i].count);
    }
    digest = digest * 31 + (unsigned int)game_progress.ship_hp;
    return (int)digest;
}

/* The HP a cure would give back to a slot. */
static int restores(int slot, int full, int power) {
    const CharacterRecord *member = member_in(slot);
    int missing = member != 0 ? member->max_hp - member->hp : 0;
    return missing <= 0 ? 0 : full || power > missing ? missing : power;
}

/* Fills in the target that gets the most from a cure; the amount it gives back. */
static int aim(FieldMenuCure *cure, int all, int full, int power) {
    int slot;
    cure->all = all;
    cure->amount = 0;
    cure->target = 0;
    for (slot = 0; slot < 4; slot++) {
        int amount = restores(slot, full, power);
        if (all) {
            cure->amount += amount;
        } else if (amount > cure->amount) {
            cure->amount = amount;
            cure->target = slot;
        }
    }
    return cure->amount;
}

static int knows(const CharacterRecord *member, int spell) {
    return (member->learned[spell / 8] >> (spell % 8)) & 1;
}

/* Every spell costs its caster 1 MP (party_use_from_menu), so the one that gives back the
 * most is the best, from the caster with the most MP left. `spare` keeps half of it. */
static void best_spell(FieldMenuCure *best, int spare) {
    int slot, spell, other, best_mp = 0;
    for (slot = 0; slot < 4; slot++) {
        const CharacterRecord *member = member_in(slot);
        if (member == 0 || member->mp <= (spare ? member->max_mp / 2 : 0)) {
            continue;
        }
        for (spell = 0; spell < SPELLS; spell++) {
            const MagicRecord *magic = &magic_records[spell];
            FieldMenuCure cure = {0};
            if (!knows(member, spell) || !(magic->usable & USABLE_IN_MENU) ||
                (magic->effect != EFFECT_HP && magic->effect != EFFECT_HP_FULL)) {
                continue;
            }
            aim(&cure, magic->target == TARGET_ALL, magic->effect == EFFECT_HP_FULL, magic->power);
            if (cure.amount < best->amount || (cure.amount == best->amount && member->mp <= best_mp) || cure.amount == 0) {
                continue;
            }
            cure.kind = FIELD_MENU_KIND_MAGIC;
            cure.id = spell;
            cure.caster = slot;
            cure.element = magic->element;
            for (other = 0; other < SPELLS; other++) { /* the list's order (inventory_query_compare_priority) */
                cure.row += knows(member, other) && magic_records[other].element == magic->element &&
                            magic_records[other].value_12 < magic->value_12;
            }
            *best = cure;
            best_mp = member->mp;
        }
    }
}

static void best_item(FieldMenuCure *best) {
    int i, seen = 0;
    for (i = 0; i < ITEM_COUNT; i++) {
        const InventoryCell *cell = &game_progress.cells_714[i];
        const ItemRecord *item;
        FieldMenuCure cure = {0};
        if (cell->id == -1) {
            continue;
        }
        cure.page = seen / ROWS_A_PAGE;
        cure.row = seen % ROWS_A_PAGE;
        seen++;
        if (cell->id < ITEM_IDS || cell->id >= ITEM_IDS + ITEM_COUNT || cell->count <= 0) {
            continue;
        }
        item = &item_records[cell->id - ITEM_IDS];
        if (!(item->usable & USABLE_IN_MENU) || (item->effect != EFFECT_HP && item->effect != EFFECT_HP_FULL &&
                                                 item->effect != EFFECT_HP_MP && item->effect != EFFECT_HP_MP_FULL)) {
            continue;
        }
        cure.kind = FIELD_MENU_KIND_ITEM;
        cure.id = cell->id;
        if (aim(&cure, item->target == TARGET_ALL, item->effect == EFFECT_HP_FULL || item->effect == EFFECT_HP_MP_FULL,
                item->power) > best->amount) {
            *best = cure;
        }
    }
}

int field_menu_best_cure(int percent, FieldMenuCure *cure) {
    FieldMenuCure best = {0};
    if (field_menu_lowest_hp() >= percent) {
        return 0;
    }
    best_spell(&best, 1);
    if (best.amount == 0) {
        best_item(&best);
    }
    if (best.amount == 0) {
        best_spell(&best, 0);
    }
    *cure = best;
    return best.amount > 0;
}

/* For the member with the least of their MP, the item that wastes nothing and gives the most, else
 * the one that wastes least. The items that give all of it, or HP too, are left for the battles. */
int field_menu_best_refill(int percent, FieldMenuCure *cure) {
    int i, slot, seen = 0, least = percent, missing = 0, found = 0;
    for (slot = 0; slot < 4; slot++) {
        const CharacterRecord *member = member_in(slot);
        if (member != 0 && member->max_mp > 0 && member->mp * 100 / member->max_mp < least) {
            least = member->mp * 100 / member->max_mp;
            missing = member->max_mp - member->mp;
            cure->target = slot;
        }
    }
    for (i = 0; i < ITEM_COUNT && missing > 0; i++) {
        const InventoryCell *cell = &game_progress.cells_714[i];
        const ItemRecord *item;
        if (cell->id == -1) {
            continue;
        }
        seen++;
        if (cell->id < ITEM_IDS || cell->id >= ITEM_IDS + ITEM_COUNT || cell->count <= 0) {
            continue;
        }
        item = &item_records[cell->id - ITEM_IDS];
        if (!(item->usable & USABLE_IN_MENU) || item->effect != EFFECT_MP || item->target == TARGET_ALL ||
            (found && (item->power > missing ? item->power >= cure->amount : cure->amount <= missing && item->power <= cure->amount))) {
            continue;
        }
        found = 1;
        cure->kind = FIELD_MENU_KIND_ITEM;
        cure->id = cell->id;
        cure->all = 0;
        cure->page = (seen - 1) / ROWS_A_PAGE;
        cure->row = (seen - 1) % ROWS_A_PAGE;
        cure->amount = item->power;
    }
    return found;
}

int field_menu_ship_hp(void) {
    int maximum = field_menu_ship_target_available() ? field_menu_ship_max_hp() : 0;
    return maximum > 0 ? (int)((long long)game_progress.ship_hp * 100 / maximum) : 100;
}

/* The ship item that wastes nothing and gives the most, else the one that wastes least. */
int field_menu_best_repair(int percent, FieldMenuCure *cure) {
    int i, seen = 0, missing, found = 0;
    if (field_menu_ship_hp() >= percent) {
        return 0;
    }
    missing = field_menu_ship_max_hp() - game_progress.ship_hp;
    for (i = 0; i < SHIP_ITEM_COUNT; i++) {
        const InventoryCell *cell = &game_progress.cells_994[i];
        const ItemRecord *item;
        int gives;
        if (cell->id == -1) {
            continue;
        }
        seen++;
        if (cell->id < SHIP_ITEM_IDS || cell->id >= SHIP_ITEM_IDS + SHIP_ITEM_COUNT || cell->count <= 0) {
            continue;
        }
        item = &ship_item_records[cell->id - SHIP_ITEM_IDS];
        if (!(item->usable & USABLE_IN_MENU) || (item->effect != EFFECT_REPAIR && item->effect != EFFECT_REPAIR_FULL)) {
            continue;
        }
        gives = item->effect == EFFECT_REPAIR_FULL ? field_menu_ship_max_hp() : item->power * 10;
        if (found && (gives > missing ? gives >= cure->amount : cure->amount <= missing && gives <= cure->amount)) {
            continue;
        }
        found = 1;
        cure->kind = FIELD_MENU_KIND_ITEM;
        cure->tab = FIELD_MENU_TAB_SHIP;
        cure->id = cell->id;
        cure->all = 0;
        cure->target = SHIP_TARGET;
        cure->page = (seen - 1) / ROWS_A_PAGE;
        cure->row = (seen - 1) % ROWS_A_PAGE;
        cure->amount = gives;
    }
    return found;
}

/* What a member wears in one of the three places, or -1. */
static int worn(const CharacterRecord *member, int gear) {
    return gear == FIELD_MENU_WEAPON ? member->weapon : gear == FIELD_MENU_ARMOR ? member->armor : member->accessory;
}

int field_menu_gear_digest(void) {
    unsigned int digest = 0;
    int slot, gear;
    for (slot = 0; slot < 4; slot++) {
        const CharacterRecord *member = member_in(slot);
        for (gear = FIELD_MENU_WEAPON; member != 0 && gear <= FIELD_MENU_ACCESSORY; gear++) {
            digest = digest * 641 + (unsigned int)(worn(member, gear) + 2);
        }
    }
    for (slot = 0; slot < CANNON_PLACES; slot++) {
        digest = digest * 641 + (unsigned int)(game_progress.ship_parts[slot] + 2);
    }
    for (slot = 0; slot < ACCESSORY_PLACES; slot++) {
        digest = digest * 641 + (unsigned int)(game_progress.ship_items_158A[slot] + 2);
    }
    return (int)digest;
}

static int favoured; /* the accessory asked for (`equip ITEM`), 0 for none */

void field_menu_favour(int id) {
    favoured = id;
}

static int guards_from_death(int id) {
    return inventory_item_value_by_kind(id, BONUS_FALLING) <= FALL_SAFE;
}

/* What a piece is good for: a weapon its attack, the rest both defenses, an accessory first whether it
 * protects from instant death. */
static int gear_worth(int gear, int id) {
    if (gear == FIELD_MENU_ACCESSORY && favoured != 0 && id == favoured) {
        return FAVOURED;
    }
    return (gear == FIELD_MENU_ACCESSORY && guards_from_death(id) ? DEATHLESS : 0) + (gear == FIELD_MENU_WEAPON ? inventory_item_value_by_kind(id, BONUS_ATTACK)
                                     : inventory_item_value_by_kind(id, BONUS_DEFENSE) +
                                           inventory_item_value_by_kind(id, BONUS_MAGIC_DEFENSE));
}

/* A stronger weapon or armor takes the place of a weaker one. An accessory only fills an empty
 * place, since many are worn for something other than defense, or takes that of one that does not protect
 * from instant death when it does: Ramirez's Eternum felled Gilder and Fina from full HP nine times. The one
 * asked for (field_menu_favour) goes on whoever can wear it, whatever they wore. The list shows what a member can
 * wear in the bag's order, six a page (inventory_query_equipment_rows). */
int field_menu_better_gear(FieldMenuGear *out) {
    const InventoryCell *const lists[] = {game_progress.cells_354, game_progress.cells_494, game_progress.cells_5D4};
    int slot, gear, i;
    for (slot = 0; slot < 4; slot++) {
        const CharacterRecord *member = member_in(slot);
        for (gear = FIELD_MENU_WEAPON; member != 0 && gear <= FIELD_MENU_ACCESSORY; gear++) {
            int old = worn(member, gear), seen = 0, best = -1;
            if (old != -1) {
                best = gear != FIELD_MENU_ACCESSORY ? gear_worth(gear, old) : old == favoured ? FAVOURED : guards_from_death(old) ? FAVOURED - 1 : DEATHLESS - 1;
            }
            out->id = -1;
            for (i = 0; i < (int)(sizeof(game_progress.cells_354) / sizeof(game_progress.cells_354[0])); i++) {
                int id = lists[gear][i].id;
                if (id == -1 || equipment_check_usable(game_progress.party[slot], id) != USABLE_FREE) {
                    continue;
                }
                if (id != old && gear_worth(gear, id) > best) {
                    best = gear_worth(gear, id);
                    out->id = id;
                    out->page = seen / ROWS_A_PAGE;
                    out->row = seen % ROWS_A_PAGE;
                }
                seen++;
            }
            if (out->id != -1) {
                out->member = slot;
                out->gear = gear;
                out->old = old;
                return 1;
            }
        }
    }
    return 0;
}

int field_menu_fitted(int item, int place) {
    int kind = item_category(item);
    return kind == SHIP_CANNON && place >= 0 && place < CANNON_PLACES         ? game_progress.ship_parts[place]
           : kind == SHIP_ACCESSORY && place >= 0 && place < ACCESSORY_PLACES ? game_progress.ship_items_158A[place]
                                                                              : -1;
}

/* The part list shows what the place can have in the bag's order, six a page, like the members' gear; a
 * part whose every copy is in another place is left out (equipment_check_usable). */
int field_menu_fit(int item, int place, FieldMenuPart *part) {
    int kind = item_category(item), cannon = kind == SHIP_CANNON, i, seen = 0;
    const InventoryCell *cells = cannon ? game_progress.cells_A0C : game_progress.cells_AAC;
    if ((!cannon && kind != SHIP_ACCESSORY) || place < 0 || place >= (cannon ? CANNON_PLACES : ACCESSORY_PLACES) ||
        !field_menu_ship_target_available() || field_menu_fitted(item, place) == item) {
        return 0;
    }
    for (i = 0; i < (int)(sizeof(game_progress.cells_A0C) / sizeof(game_progress.cells_A0C[0])); i++) {
        if (cells[i].id == -1 || equipment_check_usable(place, cells[i].id) != USABLE_FREE) {
            continue;
        }
        if (cells[i].id == item) {
            part->tab = !cannon;
            part->place = place;
            part->page = seen / ROWS_A_PAGE;
            part->row = seen % ROWS_A_PAGE;
            return 1;
        }
        seen++;
    }
    return 0;
}

int field_menu_fed(void) {
    int slot, fed = 0;
    for (slot = 0; slot < 4; slot++) {
        const CharacterRecord *member = member_in(slot);
        fed += member != 0 ? member->moonberries : 0;
    }
    return fed;
}

/* About what a member's S-move takes from an enemy whose defense is their attack, or -1 for Attack: the
 * sums of battle_action_damage, where Aika's and Fina's add to their Will and the others' multiply. */
static int smove_blow(int character, int id) {
    const unsigned char *derived = party_derived_stats + character * 0x78;
    int will = *(const short *)(const void *)(derived + 0x4A), attack = *(const short *)(const void *)(derived + 0x52);
    return id < 0 ? attack : character == 1 || character == 2 ? will + 2 * magic_records[id].power : attack * magic_records[id].power / 10;
}

/* What the S-moves a member has after `fed` Moonberries add to their Attack, by the best of them: one that
 * costs more than a round's Spirit goes off less often. `id` gets it, -1 for none. */
static int smoves_worth(const CharacterRecord *member, int character, int fed, int *id) {
    int move, most = 0;
    *id = -1;
    for (move = SPELLS; move < MOVES; move++) {
        int cost = magic_records[move].sp > ROUND_SPIRIT ? magic_records[move].sp : ROUND_SPIRIT, worth;
        if (magic_records[move].kind != SMOVE_ATTACK ||
            !(knows(member, move) || (growth_tables->pairs[move][0] == character && growth_tables->pairs[move][1] <= fed))) {
            continue;
        }
        worth = (smove_blow(character, move) - smove_blow(character, -1)) * ROUND_SPIRIT / cost;
        if (worth > most) {
            most = worth;
            *id = move;
        }
    }
    return most;
}

/* The best use of `held` Moonberries among the members from `slot` on, all of them weighed together: what
 * it adds, and in `feed` the first member it feeds. One at a time, the cheapest gain first, left Vyse with
 * none of 25. A member who stays to the end counts for half as much again as one who comes and goes. */
static int best_feeds(int slot, int held, FieldMenuFeed *feed) {
    const CharacterRecord *member;
    FieldMenuFeed rest;
    int character, id, now, most;
    feed->cost = 0;
    if (slot >= 4) {
        return 0;
    }
    most = best_feeds(slot + 1, held, feed);
    member = member_in(slot);
    character = game_progress.party[slot];
    if (member == 0 || character == DRACHMA) {
        return most;
    }
    now = smoves_worth(member, character, member->moonberries, &id);
    for (id = SPELLS; id < MOVES; id++) {
        int cost = growth_tables->pairs[id][1] - member->moonberries, gain, best;
        if (growth_tables->pairs[id][0] != character || cost <= 0 || cost > held) {
            continue;
        }
        gain = (smoves_worth(member, character, growth_tables->pairs[id][1], &best) - now) * (character < STAYING ? 3 : 2);
        if (gain > 0 && gain + best_feeds(slot + 1, held - cost, &rest) > most) {
            most = gain + best_feeds(slot + 1, held - cost, &rest);
            feed->member = slot;
            feed->cost = cost;
            feed->id = best;
        }
    }
    return most;
}

static int wanted_by, wanted_move; /* the S-move asked for (`feed CHARACTER MOVE`), 0 for none, and whose */

void field_menu_feed_for(int character, int move) {
    wanted_by = character;
    wanted_move = move;
}

/* The S-move asked for: 1 with what it still takes, -1 while the bag holds too few, which are then kept
 * for it, 0 when none is asked for or its owner knows it or is not in the party. */
static int wanted_feed(FieldMenuFeed *feed) {
    int slot;
    for (slot = 0; wanted_move >= SPELLS && wanted_move < MOVES && slot < 4; slot++) {
        const CharacterRecord *member = member_in(slot);
        if (member == 0 || game_progress.party[slot] != wanted_by || knows(member, wanted_move) ||
            growth_tables->pairs[wanted_move][0] != wanted_by) {
            continue;
        }
        feed->member = slot;
        feed->cost = growth_tables->pairs[wanted_move][1] - member->moonberries;
        feed->id = wanted_move;
        return feed->cost > 0 && feed->cost <= moonberry_owned_count() ? 1 : -1;
    }
    return 0;
}

int field_menu_next_feed(FieldMenuFeed *feed) {
    SmoveQuery query;
    int wanted = growth_tables != 0 ? wanted_feed(feed) : -1;
    if (wanted < 0 || (wanted == 0 && best_feeds(0, moonberry_owned_count(), feed) <= 0)) {
        return 0;
    }
    inventory_query_run(&query, game_progress.party[feed->member], 0, 0, 2); /* as the screen asks */
    if (query.next_0C < 0 || query.next_0C >= 6 || query.cost_0B <= 0 || query.cost_0B > feed->cost) {
        return 0;
    }
    feed->row = query.next_0C;
    feed->cost = query.cost_0B;
    return 1;
}
