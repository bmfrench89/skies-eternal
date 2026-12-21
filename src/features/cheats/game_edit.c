/*
 * The game state the cheats menu's Items and Party pages change (cheat_editor.cpp,
 * docs/cheats.md "Items and party"). Every change goes through the game's own functions
 * where it has one, so the lists, flags and totals the game keeps beside a value stay in
 * step with it:
 *
 * - An item's count: inventory_add_count and inventory_remove_count, the shop's (an item
 *   joins the first free cell of its kind's list, counts stop at 99, a cell is freed at 0).
 *   The count is never taken below what is in use: the weapon, armor or accessory a party
 *   member wears (the inventory counts those too, inventory_spare_count) and the cannons
 *   and accessories fitted to the ship (game_progress +0x1580 and +0x158A, as
 *   item_equip_state reads them).
 * - The party: party_member_join and party_member_leave, the script commands that put a
 *   character in the party and take one out. Joining sets the character's "in the party"
 *   and "has been in the party" flags (0x408 and 0x402 + member), adds what they wear to
 *   the inventory, sorts the party and recounts it; a first join takes the character's
 *   starting equipment. A character who leaves keeps their weapon and leaves their armor
 *   and accessory in the inventory, as when the story takes one away. party_member_join
 *   sets its flags even when the party (four places) is full, so the page never asks it
 *   then; nor does it take out the last member.
 * - A level: party_member_set_experience with the experience the next level needs (the
 *   member's row of the growth tables, 99 words of experience per level), which rolls the
 *   new stats, HP and MP as a battle's level-up does.
 *
 * None of this is safe while something else holds the values: a battle copies the party
 * into its own records (main mode 7), a ship battle (route 500 and up) its crew, the
 * game's menu (field_menu_open) and a shop (shop_screen_task) their lists. skies_edit_blocked
 * names what is in the way, and the page changes nothing until it is gone.
 */

#include "platform.h"

#include "../../game/include/game_progress.h"

#include <stddef.h>
#include <stdint.h>

extern int32_t main_mode;           /* 6 the field (and the world map), 7 a battle */
extern int32_t field_menu_open;     /* 1 while the game's menu is up (field_menu_opener_task) */
extern void *shop_screen_task;      /* the shop screen's task, or null */
extern unsigned char party_route[]; /* +4: the route */
extern void *growth_tables;         /* the growth file: 99 s32 of experience per member first */

extern void *item_data_row(int value);
extern int inventory_owned_count(int id);
extern void inventory_add_count(int id, int count);
extern void inventory_remove_count(int id, int count);
extern void party_member_join(int index);
extern void party_member_leave(int index);
extern int party_member_set_experience(int member, int exp);
extern void party_refresh_summary(void);

#define MAIN_MODE_FIELD 6
#define MAIN_MODE_BATTLE 7
#define SHIP_BATTLE_ROUTES 500
#define PARTY_PLACES 4
#define MEMBERS 6
#define TOP_LEVEL 99
#define MOST_HELD 99
#define MOST_GOLD 99999999

/* The kinds of item and their id ranges (item_category, item_category_first_id,
 * item_category_list_length), with the records config/game_tables.json finds unused. */
static const struct {
    const char *name;
    int first;
    int count;
    int unused_first; /* a run of unused records, or -1 */
    int unused_last;
} kinds[SKIES_EDIT_KINDS] = {
    {"Weapons", 0x000, 80, 0x04A, 0x04F},
    {"Armor", 0x050, 80, 0x08B, 0x09F},
    {"Accessories", 0x0A0, 80, 0x0DF, 0x0EF},
    {"Items", 0x0F0, 80, 0x12E, 0x130},
    {"Key items", 0x140, 80, 0x16D, 0x18F},
    {"Ship cannons", 0x190, 40, -1, -1},
    {"Ship accessories", 0x1B8, 40, -1, -1},
    {"Ship items", 0x1E0, 30, -1, -1},
};

const char *skies_edit_blocked(void) {
    if (main_mode == MAIN_MODE_BATTLE) {
        return "Not during a battle";
    }
    if (main_mode != MAIN_MODE_FIELD) {
        return "Only once a game is under way";
    }
    if (*(int32_t *)(party_route + 4) >= SHIP_BATTLE_ROUTES) {
        return "Not during a ship battle";
    }
    if (field_menu_open == 1) {
        return "Close the game's menu first";
    }
    if (shop_screen_task != NULL) {
        return "Leave the shop first";
    }
    return NULL;
}

const char *skies_edit_kind_name(int kind) { return kinds[kind].name; }
int skies_edit_kind_first(int kind) { return kinds[kind].first; }
int skies_edit_kind_count(int kind) { return kinds[kind].count; }

/* The item's name as the game holds it (the language's), or NULL for an unused record. */
const char *skies_edit_item_name(int kind, int id) {
    const char *name;

    if (id >= kinds[kind].unused_first && id <= kinds[kind].unused_last) {
        return NULL;
    }
    name = (const char *)item_data_row(id);
    return name != NULL && name[0] != 0 ? name : NULL;
}

int skies_edit_item_held(int id) { return inventory_owned_count(id); }

/* How many of the item the party wears or the ship has fitted. */
int skies_edit_item_in_use(int kind, int id) {
    int used = 0;
    int i;

    for (i = 0; kind <= 2 && i < PARTY_PLACES; i++) {
        const CharacterRecord *record;
        int member = game_progress.party[i];

        if (member < 0) {
            continue;
        }
        record = &game_progress.characters[member];
        used += (kind == 0 ? record->weapon : kind == 1 ? record->armor : record->accessory) == id;
    }
    for (i = 0; kind == 5 && i < 5; i++) {
        used += game_progress.ship_parts[i] == id;
    }
    for (i = 0; kind == 6 && i < 3; i++) {
        used += game_progress.ship_items_158A[i] == id;
    }
    return used;
}

/* Sets the count held, between what is in use and 99. Returns the count the game then
 * holds, which is less than asked when the kind's list has no free cell. */
int skies_edit_item_set(int kind, int id, int count) {
    int held = inventory_owned_count(id);
    int least = skies_edit_item_in_use(kind, id);

    count = count < least ? least : count > MOST_HELD ? MOST_HELD : count;
    if (count > held) {
        inventory_add_count(id, count - held);
    } else if (count < held) {
        inventory_remove_count(id, held - count);
    }
    return inventory_owned_count(id);
}

int skies_edit_gold(void) { return game_progress.gold; }

void skies_edit_gold_set(int gold) {
    game_progress.gold = gold < 0 ? 0 : gold > MOST_GOLD ? MOST_GOLD : gold;
}

int skies_edit_party_size(void) {
    int size = 0;
    int i;

    for (i = 0; i < PARTY_PLACES; i++) {
        size += game_progress.party[i] >= 0;
    }
    return size;
}

int skies_edit_member_in_party(int member) {
    int i;

    for (i = 0; i < PARTY_PLACES; i++) {
        if (game_progress.party[i] == member) {
            return 1;
        }
    }
    return 0;
}

/* The character's name as the game holds it; empty before the game has set it up. */
const char *skies_edit_member_name(int member) { return game_progress.characters[member].name; }

int skies_edit_member_level(int member) { return game_progress.characters[member].level; }

int skies_edit_member_join(int member) {
    if (member < 0 || member >= MEMBERS || skies_edit_member_in_party(member) ||
        skies_edit_party_size() >= PARTY_PLACES) {
        return 0;
    }
    party_member_join(member);
    return skies_edit_member_in_party(member);
}

int skies_edit_member_leave(int member) {
    if (member < 0 || member >= MEMBERS || !skies_edit_member_in_party(member) || skies_edit_party_size() <= 1) {
        return 0;
    }
    party_member_leave(member);
    return !skies_edit_member_in_party(member);
}

/* Gives the member the experience their next level needs. Returns the new level. */
int skies_edit_member_level_up(int member) {
    const int32_t *needed = (const int32_t *)growth_tables + member * TOP_LEVEL;
    CharacterRecord *record = &game_progress.characters[member];
    int level;

    /* The level is how many of the member's thresholds the experience has reached, so
     * the next level's is the first one past it. */
    for (level = 0; level < TOP_LEVEL && needed[level] <= record->exp; level++) {
    }
    if (level >= TOP_LEVEL) {
        return record->level;
    }
    party_member_set_experience(member, needed[level]);
    party_refresh_summary();
    return record->level;
}

/* Every party member's HP and MP back to full, as an inn gives. */
void skies_edit_party_heal(void) {
    int i;

    for (i = 0; i < PARTY_PLACES; i++) {
        int member = game_progress.party[i];

        if (member >= 0) {
            game_progress.characters[member].hp = game_progress.characters[member].max_hp;
            game_progress.characters[member].mp = game_progress.characters[member].max_mp;
        }
    }
    party_refresh_summary();
}
